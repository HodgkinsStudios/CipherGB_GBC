// CipherGB CP04 — Created by Jacob Hodgkins
// DMG-specific APU, LCD timing and compatibility tests.
#include "cipher_core_api.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#define REQUIRE(x) do{if(!(x)){std::fprintf(stderr,"CP04 assertion at line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static std::vector<uint8_t> rom(uint8_t hardware=0){
 std::vector<uint8_t> r(32768,0);
 r[0x100]=0x76; // HALT; run_cycle advances exactly 4 T-cycles per iteration
 r[0x143]=hardware;
 return r;
}
static void dmg_only(){
 auto r=rom();CipherCore* c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,r.data(),r.size())==0);
 for(uint16_t a:{0xff4du,0xff4fu,0xff51u,0xff52u,0xff53u,0xff54u,0xff55u,0xff68u,0xff69u,0xff6au,0xff6bu,0xff70u}){
  ciphergb_debug_write(c,a,0);
  REQUIRE(ciphergb_debug_read(c,a)==0xff);
 }
 REQUIRE(ciphergb_api_version()>=4);
 ciphergb_destroy(c);
 auto dual=rom(0x80);c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,dual.data(),dual.size())==0);
 ciphergb_destroy(c);
 auto exclusive=rom(0xc0);c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,exclusive.data(),exclusive.size())==-3);
 ciphergb_destroy(c);
}
static void audio(){
 auto r=rom();CipherCore* c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,r.data(),r.size())==0);
 REQUIRE(ciphergb_audio_sample_rate()==32768);
 // Wave RAM remains writable when NR52 powers audio off.
 ciphergb_debug_write(c,0xff26,0);
 REQUIRE((ciphergb_debug_read(c,0xff26)&0x80)==0);
 ciphergb_debug_write(c,0xff12,0xf3);
 REQUIRE(ciphergb_debug_read(c,0xff12)==0); // powered-off register ignores writes
 ciphergb_debug_write(c,0xff30,0xab);
 REQUIRE(ciphergb_debug_read(c,0xff30)==0xab);
 ciphergb_debug_write(c,0xff26,0x80);
 REQUIRE(ciphergb_debug_read(c,0xff30)==0xab);
 REQUIRE((ciphergb_debug_read(c,0xff26)&0x80)!=0);
 // Audible square wave on CH1.
 ciphergb_debug_write(c,0xff24,0x77);ciphergb_debug_write(c,0xff25,0x11);
 ciphergb_debug_write(c,0xff11,0x80); // duty 50%
 ciphergb_debug_write(c,0xff12,0xf0); // volume 15, constant
 ciphergb_debug_write(c,0xff13,0x80);ciphergb_debug_write(c,0xff14,0x87);
 REQUIRE((ciphergb_debug_read(c,0xff26)&1)!=0);
 ciphergb_run_cycles(c,32768);
 REQUIRE(ciphergb_audio_available(c)>=250);
 std::array<int16_t,512> audio{};
 size_t got=ciphergb_audio_read(c,audio.data(),audio.size());REQUIRE(got>=250);
 bool nonzero=false;int16_t lo=32767,hi=-32768;
 for(size_t i=0;i<got;i++){if(audio[i])nonzero=true;if(audio[i]<lo)lo=audio[i];if(audio[i]>hi)hi=audio[i];}
 REQUIRE(nonzero && hi>lo);
 ciphergb_debug_write(c,0xff26,0);
 REQUIRE((ciphergb_debug_read(c,0xff26)&0x0f)==0);
 ciphergb_reset(c);REQUIRE(ciphergb_audio_available(c)==0);
 ciphergb_destroy(c);
}
static void ppu_timing(){
 auto r=rom();CipherCore* c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_debug_write(c,0xff40,0);ciphergb_debug_write(c,0xff43,7);
 ciphergb_debug_write(c,0xff40,0x91);
 ciphergb_run_cycles(c,80);REQUIRE((ciphergb_debug_read(c,0xff41)&3)==3);
 ciphergb_run_cycles(c,172);REQUIRE((ciphergb_debug_read(c,0xff41)&3)==3); // SCX fine scroll stalls
 ciphergb_run_cycles(c,8);REQUIRE((ciphergb_debug_read(c,0xff41)&3)==0);
 ciphergb_debug_write(c,0xff40,0);ciphergb_debug_write(c,0xff43,0);
 ciphergb_debug_write(c,0xff40,0x91);
 ciphergb_run_cycles(c,153*456);
 REQUIRE(ciphergb_debug_read(c,0xff44)==153);
 ciphergb_run_cycles(c,4);
 REQUIRE(ciphergb_debug_read(c,0xff44)==0); // hardware LY=153 dot4 glitch
 ciphergb_debug_write(c,0xff40,0);
 REQUIRE(ciphergb_debug_read(c,0xff44)==0);
 ciphergb_destroy(c);
}
int main(){dmg_only();audio();ppu_timing();std::puts("CP04: monochrome-only I/O, ROM rejection, APU/PCM and LCD timing PASS");}
