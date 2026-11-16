// CipherGB CP07 — Created by Jacob Hodgkins
// Live per-dot PPU rendering, DMG ten-OBJ scan, APU sweep overflow, RTC gating.
#include "cipher_core_api.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"CP07 line %d: %s\n",__LINE__,#c);std::abort();}}while(0)
static std::vector<uint8_t> rom(uint8_t mbc=0){std::vector<uint8_t> b(32768,0);b[0x100]=0x76;b[0x147]=mbc;return b;}
static void live_palette(){
 auto b=rom();auto*c=ciphergb_create();CHECK(ciphergb_load_rom(c,b.data(),b.size())==0);
 ciphergb_debug_write(c,0xff40,0);
 for(int y=0;y<8;y++)ciphergb_debug_write(c,uint16_t(0x8010+y*2),0xff);
 for(int x=0;x<32;x++)ciphergb_debug_write(c,uint16_t(0x9800+x),1);
 ciphergb_debug_write(c,0xff47,0xe4);ciphergb_debug_write(c,0xff40,0x91);
 ciphergb_run_cycles(c,132); // 80-dot OAM, 12-dot startup, first 40 pixels
 auto* pixels=ciphergb_framebuffer(c);
 CHECK(pixels[10]==0xff88c070u);
 CHECK(pixels[100]==0xffffffffu); // pixel 100 has not been emitted yet
 ciphergb_debug_write(c,0xff47,0xfc);
 ciphergb_run_cycles(c,140);
 CHECK(pixels[10]==0xff88c070u); // old palette still applies to first pixels
 CHECK(pixels[100]==0xff081820u); // new palette applies to later pixels
 ciphergb_destroy(c);
}
static void ten_obj_oam_scan(){
 auto b=rom();auto*c=ciphergb_create();CHECK(ciphergb_load_rom(c,b.data(),b.size())==0);
 ciphergb_debug_write(c,0xff40,0);
 ciphergb_debug_write(c,0xff47,0xe4);ciphergb_debug_write(c,0xff48,0xe4);
 for(int y=0;y<8;y++)ciphergb_debug_write(c,uint16_t(0x8010+y*2),0xff);
 // Ten Y-matching entries at X=0 occupy all ten OBJ search slots.
 for(int s=0;s<10;s++){
  ciphergb_debug_write(c,uint16_t(0xfe00+s*4),16);
  ciphergb_debug_write(c,uint16_t(0xfe01+s*4),0);
 }
 ciphergb_debug_write(c,0xfe28,16);ciphergb_debug_write(c,0xfe29,30);
 ciphergb_debug_write(c,0xfe2a,1);ciphergb_debug_write(c,0xfe2b,0);
 ciphergb_debug_write(c,0xff40,0x93);
 ciphergb_run_cycles(c,290);
 // Eleventh sprite is not considered: first ten had Y match though X=0.
 CHECK(ciphergb_framebuffer(c)[22]==0xffe0f8d0u);
 ciphergb_destroy(c);
}
static void apu_sweep_overflow(){
 auto b=rom();auto*c=ciphergb_create();CHECK(ciphergb_load_rom(c,b.data(),b.size())==0);
 ciphergb_debug_write(c,0xff26,0x80);
 ciphergb_debug_write(c,0xff10,0x11); // Sweep add, period=1, shift=1
 ciphergb_debug_write(c,0xff12,0xf0); // DAC on
 ciphergb_debug_write(c,0xff13,0xff);
 ciphergb_debug_write(c,0xff14,0x87); // frequency=2047, trigger
 CHECK((ciphergb_debug_read(c,0xff26)&1)==0); // immediate overflow
 ciphergb_debug_write(c,0xff13,0xfc); // frequency=1020
 ciphergb_debug_write(c,0xff14,0x83);
 CHECK((ciphergb_debug_read(c,0xff26)&1)!=0); // first check passes (1530)
 ciphergb_run_cycles(c,65536);
 CHECK((ciphergb_debug_read(c,0xff26)&1)==0); // second sweep overflow
 ciphergb_destroy(c);
}
static void rtc_only_on_rtc_carts(){
 auto b=rom(0x13);b[0x149]=3;auto*c=ciphergb_create();CHECK(ciphergb_load_rom(c,b.data(),b.size())==0);
 ciphergb_debug_write(c,0x0000,0x0a);ciphergb_debug_write(c,0x4000,8);
 ciphergb_debug_write(c,0xa000,42);
 CHECK(ciphergb_debug_read(c,0xa000)==0xff);
 ciphergb_destroy(c);
}
int main(){live_palette();ten_obj_oam_scan();apu_sweep_overflow();rtc_only_on_rtc_carts();std::puts("CP07 incremental PPU, ten sprites, APU sweep, RTC gating PASS");}
