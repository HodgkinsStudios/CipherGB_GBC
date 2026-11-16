// CP29 DMG regression: OBJ pixels cannot appear without an OBJ tile-row fetch.
// Ordinary LCDC.1 transitions are the only changes made during mode 3.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"CP29 OBJ visibility line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
namespace {
constexpr uint32_t BG_WHITE=0xffe0f8d0u,OBJ_BLACK=0xff081820u;
void test(unsigned enable_dot) {
 std::array<uint8_t,32768> rom{};
 CipherCore* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(c,a,v);};
 wr(0xff40,0);wr(0xff47,0xe4);wr(0xff48,0xe4);
 // Sprite tile #1: opaque color 3 across the row.
 wr(0x8010,0xff);wr(0x8011,0xff);
 wr(0xfe00,16);wr(0xfe01,8);wr(0xfe02,1);wr(0xfe03,0);
 wr(0xff40,enable_dot==0?0x93:0x91);
 if(enable_dot){ciphergb_run_cycles(c,enable_dot);wr(0xff40,0x93);}
 ciphergb_run_cycles(c,456-enable_dot);
 const uint32_t* px=ciphergb_framebuffer(c);CHECK(px);
 if(enable_dot==96){
  // First five LCD pixels have already been shipped. The sprite's fetch
  // trigger (x=0) was missed while OBJ display was disabled. None of
  // its later pixels can retroactively appear from a live VRAM read.
  for(int x=0;x<8;x++)CHECK(px[x]==BG_WHITE);
 }else{
  for(int x=0;x<8;x++)CHECK(px[x]==OBJ_BLACK);
 }
 CHECK(px[8]==BG_WHITE);
 ciphergb_destroy(c);
}
}
int main(){test(0);test(80);test(96);
 std::puts("CP29 DMG missed OBJ trigger does not produce unfetched pixels: PASS");}
