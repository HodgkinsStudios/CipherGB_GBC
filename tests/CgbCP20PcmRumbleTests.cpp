// CP20 synthetic original CGB PCM12/PCM34 and MBC5 rumble control tests.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"CP20 PCM/rumble failed at line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static std::vector<uint8_t> cart(uint8_t type,bool cgb=true){
 std::vector<uint8_t> r(32768,0x00);
 r[0x143]=cgb?0xc0:0;r[0x147]=type;r[0x148]=0;r[0x149]=(type==0x1d||type==0x1e)?3:0;
 return r;
}
int main(){
 CipherCore* c=ciphergbc_create();CHECK(c);
 auto r=cart(0x1e);CHECK(ciphergbc_load_rom(c,r.data(),r.size())==0);
 CHECK(ciphergbc_rumble_active(c)==0);
 // Rumble cart bank bit 3 controls the motor, bits 0..2 SRAM bank.
 ciphergbc_debug_write(c,0x4000,0x0b);
 CHECK(ciphergbc_rumble_active(c)==1);
 ciphergbc_debug_write(c,0x0000,0x0a);
 ciphergbc_debug_write(c,0xa000,0x55);
 ciphergbc_debug_write(c,0x4000,0x03);
 CHECK(ciphergbc_rumble_active(c)==0);
 CHECK(ciphergbc_debug_read(c,0xa000)==0x55);
 ciphergbc_debug_write(c,0x4000,0x08);
 CHECK(ciphergbc_rumble_active(c)==1);
 ciphergbc_reset(c);CHECK(ciphergbc_rumble_active(c)==0);
 auto r2=cart(0x1b);CHECK(ciphergbc_load_rom(c,r2.data(),r2.size())==0);
 ciphergbc_debug_write(c,0x4000,0x08);
 CHECK(ciphergbc_rumble_active(c)==0); // bank 8 rather than rumble.
 // PCM readback is exclusive to CGB and reflects digital channel values.
 r=cart(0);CHECK(ciphergbc_load_rom(c,r.data(),r.size())==0);
 ciphergbc_debug_write(c,0xff26,0); // clear post-boot active CH1
 CHECK(ciphergbc_debug_read(c,0xff76)==0);
 CHECK(ciphergbc_debug_read(c,0xff77)==0);
 ciphergbc_debug_write(c,0xff26,0x80); // APU enabled
 ciphergbc_debug_write(c,0xff30,0xa1); // Wave first sample A, next 1
 ciphergbc_debug_write(c,0xff1a,0x80); // CH3 DAC
 ciphergbc_debug_write(c,0xff1c,0x20); // CH3 full output
 ciphergbc_debug_write(c,0xff1e,0x80); // CH3 trigger
 CHECK((ciphergbc_debug_read(c,0xff77)&0x0f)==0x0a);
 ciphergbc_debug_write(c,0xff1c,0x40); // 50% attenuation
 CHECK((ciphergbc_debug_read(c,0xff77)&0x0f)==0x05);
 ciphergbc_debug_write(c,0xff1c,0x60); // 25% attenuation
 CHECK((ciphergbc_debug_read(c,0xff77)&0x0f)==0x02);
 ciphergbc_debug_write(c,0xff1c,0x00); // mute
 CHECK((ciphergbc_debug_read(c,0xff77)&0x0f)==0);
 ciphergbc_debug_write(c,0xff12,0xf0); // CH1 envelope volume F
 ciphergbc_debug_write(c,0xff11,0xc0); // 75% duty (step 0 = low)
 ciphergbc_debug_write(c,0xff13,0xff);
 ciphergbc_debug_write(c,0xff14,0x87); // 2047 freq, trigger
 CHECK((ciphergbc_debug_read(c,0xff76)&0x0f)==0);
 ciphergbc_run_cycles(c,4); // oscillator advances to high at +4 T-cycles
 CHECK((ciphergbc_debug_read(c,0xff76)&0x0f)==0x0f);
 ciphergbc_debug_write(c,0xff26,0); // NR52 power off silences channels
 CHECK(ciphergbc_debug_read(c,0xff76)==0);
 CHECK(ciphergbc_debug_read(c,0xff77)==0);
 // ACC007: active CGB wave RAM aliases the current playback byte;
 // after the trigger delay it advances to the next byte, independently
 // of the CPU address. Disabling the DAC restores direct addressing.
 ciphergbc_debug_write(c,0xff26,0x80);
 ciphergbc_debug_write(c,0xff30,0x10);
 ciphergbc_debug_write(c,0xff31,0x32);
 ciphergbc_debug_write(c,0xff32,0x54);
 ciphergbc_debug_write(c,0xff3f,0xab);
 ciphergbc_debug_write(c,0xff1a,0x80);
 ciphergbc_debug_write(c,0xff1d,0xff);
 ciphergbc_debug_write(c,0xff1e,0x87);
 CHECK(ciphergbc_debug_read(c,0xff3f)==0x10);
 ciphergbc_run_cycles(c,4);
 CHECK(ciphergbc_debug_read(c,0xff3f)==0x10);
 ciphergbc_run_cycles(c,4);
 CHECK(ciphergbc_debug_read(c,0xff3f)==0x10);
 ciphergbc_run_cycles(c,4);
 CHECK(ciphergbc_debug_read(c,0xff3f)==0x32);
 ciphergbc_debug_write(c,0xff3f,0x99);
 ciphergbc_debug_write(c,0xff1a,0);
 CHECK(ciphergbc_debug_read(c,0xff31)==0x99);
 CHECK(ciphergbc_debug_read(c,0xff3f)==0xab);
 // ACC008: NR52 power cycling clears the CGB channel length latch
 // but must not clear wave RAM. Retrigger CH2 without writing NR21:
 // a fresh counter lasts 64 length clocks, not the old single clock.
 ciphergbc_debug_write(c,0xff16,0x3f);
 ciphergbc_debug_write(c,0xff26,0);
 ciphergbc_debug_write(c,0xff26,0x80);
 CHECK(ciphergbc_debug_read(c,0xff31)==0x99);
 ciphergbc_debug_write(c,0xff17,0xf0);
 ciphergbc_debug_write(c,0xff19,0xc0);
 CHECK((ciphergbc_debug_read(c,0xff26)&2)!=0);
 ciphergbc_run_cycles(c,16384);
 CHECK((ciphergbc_debug_read(c,0xff26)&2)!=0);
 ciphergbc_destroy(c);
 // Native monochrome library does not expose these color-only registers.
 auto mono=cart(0,false);CipherCore* g=ciphergb_create();CHECK(g);
 CHECK(ciphergb_load_rom(g,mono.data(),mono.size())==0);
 CHECK(ciphergb_debug_read(g,0xff76)==0xff && ciphergb_debug_read(g,0xff77)==0xff);
 CHECK(ciphergb_rumble_active(g)==0);
 ciphergb_destroy(g);
 std::puts("CP20 CGB PCM12/PCM34 and MBC5 rumble: PASS");
}
