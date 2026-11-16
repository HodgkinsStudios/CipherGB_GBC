// CipherGB_GBC CP19 -- original, distributable CPU / STOP / clock tests.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"CP19 clock FAIL at line %d: %s\n",__LINE__,#x);std::exit(1);}} while(0)
static std::vector<uint8_t> cart(bool cgb=true){
 std::vector<uint8_t> r(32768,0);r[0x143]=cgb?0xc0:0;r[0x147]=0;return r;
}
static CipherCpuRegisters cgbregs(CipherCore* c){CipherCpuRegisters r{};CHECK(ciphergbc_debug_cpu(c,&r)==0);return r;}
static CipherCpuRegisters gbregs(CipherCore* c){CipherCpuRegisters r{};CHECK(ciphergb_debug_cpu(c,&r)==0);return r;}
static void switch_to_fast(){
 auto r=cart();r[0x100]=0x10; r[0x101]=0; // STOP (padding byte)
 r[0x102]=0x04; // INC B, only after CGB oscillator pause
 r[0x103]=0x18; r[0x104]=0xfe; // JR -2
 auto* c=ciphergbc_create();CHECK(c&&ciphergbc_load_rom(c,r.data(),r.size())==0);
 ciphergbc_debug_write(c,0xff40,0x00); // LCD off for consistent clock isolation
 ciphergbc_debug_write(c,0xff07,0x05); // TIMA on DIV.3
 ciphergbc_debug_write(c,0xff05,0x29);
 ciphergbc_debug_write(c,0xff4d,1);
 ciphergbc_run_cycles(c,4);
 auto before=cgbregs(c);
 CHECK(before.pc==0x102 && before.b==0 && before.tcycles==4);
 CHECK((ciphergbc_debug_read(c,0xff4d)&0x81)==0x80);
 const uint8_t div=ciphergbc_debug_read(c,0xff04),tima=ciphergbc_debug_read(c,0xff05);
 ciphergbc_run_cycles(c,2050*4-4);
 auto paused=cgbregs(c);
 CHECK(paused.pc==0x102 && paused.b==0);
 CHECK(ciphergbc_debug_read(c,0xff04)==div);
 CHECK(ciphergbc_debug_read(c,0xff05)==tima);
 ciphergbc_run_cycles(c,4);
 CHECK(cgbregs(c).pc==0x102); // exactly the 2050th machine cycle
 ciphergbc_run_cycles(c,4);
 CHECK(cgbregs(c).pc==0x103 && cgbregs(c).b==1);
 // Once running, DIV and TIMA must start advancing in *double speed*.
 ciphergbc_run_cycles(c,32);
 CHECK(ciphergbc_debug_read(c,0xff05)>tima);
 ciphergbc_destroy(c);
}
static void switch_back_to_normal(){
 auto r=cart();
 const uint8_t code[]={0x10,0x00,0x3e,0x01,0xe0,0x4d,0x10,0x00,0x04,0x76};
 for(size_t i=0;i<sizeof(code);i++)r[0x100+i]=code[i];
 auto* c=ciphergbc_create();CHECK(c&&ciphergbc_load_rom(c,r.data(),r.size())==0);
 ciphergbc_debug_write(c,0xff4d,1);
 ciphergbc_run_cycles(c,4+8200);
 CHECK(cgbregs(c).pc==0x102);
 ciphergbc_run_cycles(c,24); // LD A,1; LDH KEY1,A; STOP
 CHECK(cgbregs(c).pc==0x108);
 CHECK((ciphergbc_debug_read(c,0xff4d)&0x81)==0);
 const auto frozen=ciphergbc_debug_read(c,0xff04);
 ciphergbc_run_cycles(c,8200);
 CHECK(cgbregs(c).pc==0x108 && ciphergbc_debug_read(c,0xff04)==frozen);
 ciphergbc_run_cycles(c,4);
 CHECK(cgbregs(c).pc==0x109 && cgbregs(c).b==1);
 ciphergbc_destroy(c);
}
static void stop_freezes_divider_and_joypad_wakes(){
 auto r=cart(false);r[0x100]=0x10;r[0x101]=0;r[0x102]=0x04;
 auto* c=ciphergb_create();CHECK(c&&ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_debug_write(c,0xff00,0x20); // select d-pad keys
 ciphergb_debug_write(c,0xff07,5);
 ciphergb_run_cycles(c,4);
 CHECK(gbregs(c).pc==0x102);
 CHECK(ciphergb_debug_read(c,0xff04)==0);
 const auto value=ciphergb_debug_read(c,0xff05);
 ciphergb_run_cycles(c,4096);
 CHECK(gbregs(c).pc==0x102);
 CHECK(ciphergb_debug_read(c,0xff04)==0 && ciphergb_debug_read(c,0xff05)==value);
 ciphergb_set_buttons(c,CIPHER_BUTTON_RIGHT);
 CHECK((ciphergb_debug_read(c,0xff0f)&0x10)!=0);
 ciphergb_run_cycles(c,4);
 CHECK(gbregs(c).pc==0x103 && gbregs(c).b==1);
 ciphergb_destroy(c);
}
static void timer_divider_falling_edge_on_normal_stop(){
 // Initial CPU divider after boot bypass is ABCC, bit 3 is high.
 // Ordinary STOP resets DIV too, generating one TIMA falling edge.
 auto r=cart(false);r[0x100]=0x10;r[0x101]=0;
 auto* c=ciphergb_create();CHECK(c&&ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_debug_write(c,0xff05,17);
 ciphergb_debug_write(c,0xff07,5);
 ciphergb_run_cycles(c,4);
 CHECK(ciphergb_debug_read(c,0xff05)==18);
 ciphergb_destroy(c);
}
static void serial_is_frozen_during_switch(){
 auto r=cart();r[0x100]=0x10;r[0x101]=0;r[0x102]=0x76;
 auto* c=ciphergbc_create();CHECK(c&&ciphergbc_load_rom(c,r.data(),r.size())==0);
 ciphergbc_debug_write(c,0xff01,0x55);
 ciphergbc_debug_write(c,0xff02,0x83);
 ciphergbc_debug_write(c,0xff4d,1);
 ciphergbc_run_cycles(c,4);
 ciphergbc_run_cycles(c,8200);
 CHECK((ciphergbc_debug_read(c,0xff02)&0x80)!=0);
 ciphergbc_run_cycles(c,128);
 CHECK((ciphergbc_debug_read(c,0xff02)&0x80)==0);
 CHECK((ciphergbc_debug_read(c,0xff0f)&8)!=0);
 ciphergbc_destroy(c);
}
int main(){switch_to_fast();switch_back_to_normal();stop_freezes_divider_and_joypad_wakes();timer_divider_falling_edge_on_normal_stop();serial_is_frozen_during_switch();std::puts("CP19 CPU STOP/clock: PASS");}
