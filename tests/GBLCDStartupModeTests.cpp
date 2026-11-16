// CP29 DMG initial STAT mode and internal OAM scan after LCD enable.
// OAM search still runs during the 80-dot line-0 startup mode 0.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"CP29 DMG startup line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
int main(){
 std::array<uint8_t,32768> rom{};
 CipherCore* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(c,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(c,a);};
 wr(0xff40,0);wr(0xff47,0xe4);wr(0xff48,0xe4);
 wr(0x8010,0xff);wr(0x8011,0xff);
 wr(0xfe00,16);wr(0xfe01,8);wr(0xfe02,1);wr(0xfe03,0);
 wr(0xff40,0x93);
 CHECK((rd(0xff41)&3)==0);
 ciphergb_run_cycles(c,76);CHECK((rd(0xff41)&3)==0);
 ciphergb_run_cycles(c,4);CHECK((rd(0xff41)&3)==3);
 ciphergb_run_cycles(c,376);
 CHECK(rd(0xff44)==1);
 CHECK((rd(0xff41)&3)==2);
 const uint32_t* px=ciphergb_framebuffer(c);
 CHECK(px[0]==0xff081820u); // Sprite was still selected on line 0.
 CHECK(px[8]==0xffe0f8d0u);
 ciphergb_destroy(c);
 std::puts("CP29 DMG first scanline mode 0 / OAM selection / later mode 2: PASS");
}
