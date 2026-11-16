// CipherGB CP11 — Created by Jacob Hodgkins
// Self-contained DMG timer gating and unusable I/O decoder regressions.
// No copyrighted third-party ROM or BIOS data.
#include "cipher_core_api.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"CP11:%d: %s\n",__LINE__,#x);std::abort();}} while(0)
namespace {
std::vector<uint8_t> blank_rom(){
 std::vector<uint8_t> r(32768,0);r[0x100]=0x76; // HALT, four clocks per step
 r[0x143]=0; r[0x147]=0;return r;
}
CipherCore* core(){auto r=blank_rom();auto* c=ciphergb_create();CHECK(c);CHECK(ciphergb_load_rom(c,r.data(),r.size())==0);return c;}
void unmapped_registers(){
 auto* c=core();
 constexpr uint8_t unmapped[]={0x03,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,
    0x15,0x1f,0x27,0x28,0x29,0x4c,0x4d,0x4f,0x51,0x55,0x68,0x70,0x7f};
 for(uint8_t reg:unmapped){
  auto addr=uint16_t(0xff00u+reg);
  ciphergb_debug_write(c,addr,0x00);CHECK(ciphergb_debug_read(c,addr)==0xff);
  ciphergb_debug_write(c,addr,0x55);CHECK(ciphergb_debug_read(c,addr)==0xff);
 }
 ciphergb_debug_write(c,0xff07,0x00);CHECK((ciphergb_debug_read(c,0xff07)&0xf8)==0xf8);
 ciphergb_debug_write(c,0xff0f,0x00);CHECK((ciphergb_debug_read(c,0xff0f)&0xe0)==0xe0);
 ciphergb_debug_write(c,0xff41,0x00);CHECK((ciphergb_debug_read(c,0xff41)&0x80)==0x80);
 ciphergb_destroy(c);
}
void timer_gate_no_counter_restart(){
 auto* c=core();
 ciphergb_debug_write(c,0xff40,0x00); // LCD disabled for deterministic fixture
 ciphergb_run_cycles(c,4);
 ciphergb_debug_write(c,0xff04,0); // reset the shared 16-bit DIV counter
 ciphergb_debug_write(c,0xff05,0);
 ciphergb_debug_write(c,0xff07,0x05); // enable TIMA from DIV bit 3
 ciphergb_run_cycles(c,8);CHECK(ciphergb_debug_read(c,0xff05)==0);
 ciphergb_debug_write(c,0xff07,0x01); // disable: falling edge increments TIMA
 CHECK(ciphergb_debug_read(c,0xff05)==1);
 ciphergb_run_cycles(c,4); // divider keeps running when timer disabled
 ciphergb_debug_write(c,0xff07,0x05); // re-enable: no immediate increment
 CHECK(ciphergb_debug_read(c,0xff05)==1);
 ciphergb_run_cycles(c,4); // next DIV bit 3 falling edge
 CHECK(ciphergb_debug_read(c,0xff05)==2);
 ciphergb_destroy(c);
}
void boot_latch_still_writable(){
 auto r=blank_rom();r[0]=0x5a;
 uint8_t bios[256]{};bios[0]=0x3e;bios[1]=0x01;bios[2]=0xe0;bios[3]=0x50;
 auto* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_set_boot_rom(c,bios,sizeof(bios))==0);
 CHECK(ciphergb_load_rom(c,r.data(),r.size())==0);
 CHECK(ciphergb_debug_read(c,0)==0x3e);
 ciphergb_run_cycles(c,16);
 CHECK(ciphergb_debug_read(c,0)==0x5a); // FF50 is readable as FF but accepts writes
 CHECK(ciphergb_debug_read(c,0xff50)==0xff);
 ciphergb_destroy(c);
}
}
int main(){unmapped_registers();timer_gate_no_counter_restart();boot_latch_still_writable();std::puts("CP11 DMG timer/IO decoding and boot latch: PASS");}
