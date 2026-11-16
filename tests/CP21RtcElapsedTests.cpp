// CipherGB_GBC CP21: deterministic MBC3 wall-clock catch-up and legacy battery API.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
#define CHECK(v) do {if(!(v)){std::fprintf(stderr,"CP21 RTC line %d: %s\n",__LINE__,#v);std::exit(1);}}while(0)
using Read=uint8_t(*)(const CipherCore*,uint16_t);
using Write=void(*)(CipherCore*,uint16_t,uint8_t);
static std::vector<uint8_t> make_rom(bool cgb){
 std::vector<uint8_t> rom(32768);rom[0x143]=cgb?0xc0:0;rom[0x147]=0x10;rom[0x149]=3;return rom;
}
static uint8_t rtc_get(CipherCore* c,Read rd,Write wr,uint8_t bank){wr(c,0x4000,bank);return rd(c,0xa000);}
static void rtc_set(CipherCore* c,Write wr,uint8_t bank,uint8_t value){wr(c,0x4000,bank);wr(c,0xa000,value);}
static void run(bool gbc){
 auto rom=make_rom(gbc);
 auto create=gbc?ciphergbc_create:ciphergb_create;
 auto destroy=gbc?ciphergbc_destroy:ciphergb_destroy;
 auto load=gbc?ciphergbc_load_rom:ciphergb_load_rom;
 Read read=gbc?ciphergbc_debug_read:ciphergb_debug_read;
 Write write=gbc?ciphergbc_debug_write:ciphergb_debug_write;
 auto time=gbc?ciphergbc_set_rtc_unix_time:ciphergb_set_rtc_unix_time;
 auto catch_up=gbc?ciphergbc_rtc_catch_up_since:ciphergb_rtc_catch_up_since;
 auto size=gbc?ciphergbc_battery_size:ciphergb_battery_size;
 auto export_save=gbc?ciphergbc_export_battery:ciphergb_export_battery;
 auto import_save=gbc?ciphergbc_import_battery:ciphergb_import_battery;
 auto* c=create();CHECK(c&&load(c,rom.data(),rom.size())==0);
 write(c,0,0x0a); // MBC3 RAM/RTC enabled
 rtc_set(c,write,8,58);rtc_set(c,write,9,59);rtc_set(c,write,10,23);
 rtc_set(c,write,11,255);rtc_set(c,write,12,1); // Day 511
 // Native battery size and legacy footer format remain unchanged.
 CHECK(size(c)==32768+16);
 std::vector<uint8_t> save(size(c));CHECK(export_save(c,save.data(),save.size())==0);
 CHECK(save[32768+4]==1);
 // Re-import into a freshly loaded machine as a real saved game.
 auto* fresh=create();CHECK(fresh&&load(fresh,rom.data(),rom.size())==0);
 CHECK(import_save(fresh,save.data(),save.size())==0);
 write(fresh,0,0x0a);
 time(fresh,1005);catch_up(fresh,1000); // 5 elapsed seconds, day rollover
 CHECK(rtc_get(fresh,read,write,8)==3);
 CHECK(rtc_get(fresh,read,write,9)==0);
 CHECK(rtc_get(fresh,read,write,10)==0);
 CHECK(rtc_get(fresh,read,write,11)==0);
 CHECK((rtc_get(fresh,read,write,12)&0x81)==0x80);
 // An adjusted-backwards host clock never runs RTC backwards.
 time(fresh,1000);catch_up(fresh,1005);
 CHECK(rtc_get(fresh,read,write,8)==3);
 // HALT bit blocks catch-up even across years; carry remains sticky.
 rtc_set(fresh,write,12,0xc0); // day 0, halted, carry set
 time(fresh,100000000);catch_up(fresh,1005);
 CHECK(rtc_get(fresh,read,write,8)==3);
 CHECK((rtc_get(fresh,read,write,12)&0xc0)==0xc0);
 rtc_set(fresh,write,12,0); // resume and clear carry
 time(fresh,100000000);catch_up(fresh,100000000-(512ULL*86400+86400+8));
 CHECK(rtc_get(fresh,read,write,11)==1);
 CHECK(rtc_get(fresh,read,write,8)==11);
 CHECK((rtc_get(fresh,read,write,12)&0x80)!=0);
 destroy(fresh);destroy(c);
}
int main(){run(false);run(true);std::puts("CP21 MBC3 RTC elapsed UTC, halt, carry and legacy saves: PASS");}
