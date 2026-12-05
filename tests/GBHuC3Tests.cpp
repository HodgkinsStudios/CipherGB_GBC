#include "cipher_core_api.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"GB HuC3 mapper line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static std::vector<uint8_t> cart(uint8_t type){std::vector<uint8_t> r(8*16384);for(unsigned b=0;b<8;b++)r[b*16384]=uint8_t(b);r[0x143]=0x80;r[0x147]=type;r[0x148]=2;r[0x149]=type==0xfe?3:0;return r;}
int main(){auto*c=ciphergb_create();CHECK(c);auto w=[&](uint16_t a,uint8_t v){ciphergb_debug_write(c,a,v);};auto r=[&](uint16_t a){return ciphergb_debug_read(c,a);};
 auto rom=cart(0xfe);CHECK(!ciphergb_load_rom(c,rom.data(),rom.size()));w(0x2000,0);CHECK(r(0x4000)==0);w(0x2000,6);CHECK(r(0x4000)==6);w(0,10);w(0x4000,3);w(0xa000,0x6d);w(0,0);CHECK(r(0xa000)==0x6d);w(0xa000,0x88);CHECK(r(0xa000)==0x6d);w(0x4000,0);CHECK(r(0xa000)==0);
 auto hc=[&](unsigned v){w(0,0xb);w(0xa000,v);w(0,0xd);CHECK(r(0xa000)&1);w(0xa000,0xfe);w(0,0xc);return r(0xa000)&15;};CHECK(hc(0x62)==1);hc(0x40);hc(0x52);hc(0x3a);hc(0x40);hc(0x52);CHECK(hc(0x10)==0xa);w(0,0xe);w(0xa000,1);CHECK(ciphergb_infrared_led(c)==1);ciphergb_infrared_set_input(c,1);CHECK(r(0xa000)&1);w(0xa000,0);CHECK(ciphergb_infrared_led(c)==0);std::vector<uint8_t> save(ciphergb_battery_size(c));CHECK(save.size()==32768+257);CHECK(!ciphergb_export_battery(c,save.data(),save.size()));CHECK(!ciphergb_load_rom(c,rom.data(),rom.size()));CHECK(!ciphergb_import_battery(c,save.data(),save.size()));hc(0x40);hc(0x52);CHECK(hc(0x10)==0xa);ciphergb_set_rtc_unix_time(c,120);ciphergb_rtc_catch_up_since(c,60);hc(0x60);hc(0x40);hc(0x50);CHECK(hc(0x10)==1);w(0,0);w(0x4000,3);CHECK(r(0xa000)==0x6d);ciphergb_destroy(c);std::puts("GB HuC3 digital mapper tests PASS");}
