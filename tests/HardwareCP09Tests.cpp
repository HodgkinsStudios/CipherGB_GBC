// CipherGB CP09 — Created by Jacob Hodgkins
// Executable, copyright-free DMG CPU/timer/MBC regression tests.
#include "cipher_core_api.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"CP09 line %d: %s\n",__LINE__,#x);std::abort();}} while(0)
namespace {
std::vector<uint8_t> rom(unsigned banks=2,uint8_t type=0,uint8_t ram_code=0){
 std::vector<uint8_t> bytes(banks*0x4000,0);
 bytes[0x143]=0;bytes[0x147]=type;bytes[0x149]=ram_code;
 for(unsigned b=0;b<banks;b++)bytes[b*0x4000]=uint8_t(b);
 bytes[0x100]=0x00; // NOP — all timing runs execute legal code.
 return bytes;
}
CipherCore* load(const std::vector<uint8_t>& bytes){
 CipherCore*c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_load_rom(c,bytes.data(),bytes.size())==0);return c;
}
void mbc2_full_a8_decoding(){
 auto*c=load(rom(16,0x06));
 CHECK(ciphergb_debug_read(c,0x4000)==1);
 ciphergb_debug_write(c,0x0100,0x07);  // A8=1, despite $0000-1FFF.
 CHECK(ciphergb_debug_read(c,0x4000)==7);
 ciphergb_debug_write(c,0x2000,0x0a);  // A8=0, despite $2000-3FFF.
 ciphergb_debug_write(c,0xa007,0xde);
 CHECK(ciphergb_debug_read(c,0xa207)==0xfe);
 ciphergb_debug_write(c,0x2300,0);   // A8=1, bank 0 aliases bank 1.
 CHECK(ciphergb_debug_read(c,0x4000)==1);
 ciphergb_debug_write(c,0x0200,0);   // A8=0, disable RAM.
 CHECK(ciphergb_debug_read(c,0xa007)==0xff);
 ciphergb_destroy(c);
}
void mbc1_multicart_wiring(){
 // Synthetic four-game cartridge: every 256 KiB sub-cart has a matching
 // nonzero boot logo. No real Nintendo logo, BIOS or game bytes are used.
 auto bytes=rom(64,0x03,3);
 for(unsigned game=0;game<4;game++){
  for(unsigned b=0;b<48;b++)bytes[game*16u*0x4000u+0x104+b]=uint8_t(0x40+b);
 }
 auto*c=load(bytes);
 ciphergb_debug_write(c,0x4000,2); // upper bits 2 -> sub-cart #2
 CHECK(ciphergb_debug_read(c,0x4000)==33); // ($20 + bank 1)
 ciphergb_debug_write(c,0x2000,0x10); // bit 4 is disconnected after the five-bit zero decoder
 CHECK(ciphergb_debug_read(c,0x4000)==32);
 ciphergb_debug_write(c,0x2000,0x0f);
 CHECK(ciphergb_debug_read(c,0x4000)==47);
 ciphergb_debug_write(c,0x6000,1); // mode 1: lower region follows sub-cart
 CHECK(ciphergb_debug_read(c,0x0000)==32);
 CHECK(ciphergb_debug_read(c,0x4000)==47);
 ciphergb_destroy(c);
}
// Exhaust every BANK1 input, BANK2 latch and mode on both board wirings.
void mbc1_complete_bank_matrix(){
 for(bool multi:{false,true}){
  auto bytes=rom(multi?64:128,0x01);
  if(multi)for(unsigned game=0;game<4;++game)
   for(unsigned b=0;b<48;++b)bytes[game*16u*0x4000u+0x104+b]=uint8_t(0x40+b);
  auto*c=load(bytes);
  for(unsigned mode=0;mode<2;++mode){
   ciphergb_debug_write(c,0x6000,mode);
   for(unsigned hi=0;hi<4;++hi){
    ciphergb_debug_write(c,0x4000,hi);
    const unsigned base=hi*(multi?16:32);
    CHECK(ciphergb_debug_read(c,0x0000)==(mode?base:0));
    for(unsigned v=0;v<256;++v){
     ciphergb_debug_write(c,0x2000,v);
     unsigned low=v%32;
     if(low==0)low=1;
     if(multi)low%=16;
     CHECK(ciphergb_debug_read(c,0x4000)==base+low);
    }
   }
  }
  ciphergb_destroy(c);
 }
}
void ram_capabilities(){
 auto*c=load(rom(2,0x00,0x03)); // a misleading RAM header cannot add a chip.
 CHECK(ciphergb_debug_read(c,0xa000)==0xff);
 ciphergb_debug_write(c,0xa000,0x52);
 CHECK(ciphergb_debug_read(c,0xa000)==0xff);
 ciphergb_destroy(c);
 c=load(rom(2,0x09,0x02)); // ROM+RAM+BATTERY, no MBC.
 CHECK(ciphergb_battery_size(c)==8192);
 ciphergb_debug_write(c,0xa000,0x52);
 CHECK(ciphergb_debug_read(c,0xa000)==0x52);
 ciphergb_destroy(c);
 c=load(rom(2,0x0f,0x03)); // RTC-only MBC3 lacks SRAM.
 CHECK(ciphergb_battery_size(c)==16);
 ciphergb_debug_write(c,0,10);
 ciphergb_debug_write(c,0x4000,8);
 ciphergb_debug_write(c,0xa000,27);
 CHECK(ciphergb_debug_read(c,0xa000)==27);
 ciphergb_debug_write(c,0x4000,0);
 CHECK(ciphergb_debug_read(c,0xa000)==0xff);
 ciphergb_destroy(c);
}
void prepare_overflow(CipherCore*c){
 ciphergb_debug_write(c,0xff04,0); // DIV=0
 ciphergb_debug_write(c,0xff07,0x05); // TAC: falling DIV bit 3
 ciphergb_debug_write(c,0xff05,0xff);
 ciphergb_debug_write(c,0xff06,0x42);
 ciphergb_run_cycles(c,8); // DIV bit 3 high
 ciphergb_debug_write(c,0xff04,0); // falling edge -> TIMA overflow
 CHECK(ciphergb_debug_read(c,0xff05)==0);
 CHECK((ciphergb_debug_read(c,0xff0f)&4)==0);
}
void dmg_post_boot_registers(){
 auto*c=load(rom());
 CHECK(ciphergb_debug_read(c,0xff0f)==0xe1); // IF with upper bits high
 CHECK(ciphergb_debug_read(c,0xff41)==0x85); // STAT (DMG, post-boot)
 CHECK(ciphergb_debug_read(c,0xff46)==0xff); // DMA last value set by BIOS
 ciphergb_destroy(c);
}
void timer_reload_interactions(){
 auto*c=load(rom());
 // A write in the overflow delay cancels the reload and interrupt.
 prepare_overflow(c);
 ciphergb_debug_write(c,0xff05,0x99);
 ciphergb_run_cycles(c,4);
 CHECK(ciphergb_debug_read(c,0xff05)==0x99);
 CHECK((ciphergb_debug_read(c,0xff0f)&4)==0);
 // Reload occurs 4 T-cycles after overflow. Writes on that cycle have priority rules.
 ciphergb_reset(c);
 prepare_overflow(c);
 ciphergb_run_cycles(c,4);
 CHECK(ciphergb_debug_read(c,0xff05)==0x42);
 CHECK((ciphergb_debug_read(c,0xff0f)&4)!=0);
 ciphergb_debug_write(c,0xff05,0x99);
 CHECK(ciphergb_debug_read(c,0xff05)==0x42); // ignored during reload cycle
 ciphergb_debug_write(c,0xff06,0x55);
 CHECK(ciphergb_debug_read(c,0xff05)==0x55); // TMA also supplies TIMA
 ciphergb_run_cycles(c,4);
 ciphergb_debug_write(c,0xff05,0x33);
 CHECK(ciphergb_debug_read(c,0xff05)==0x33); // accepted next M-cycle
 ciphergb_destroy(c);
}
}
int main(){mbc2_full_a8_decoding();mbc1_multicart_wiring();mbc1_complete_bank_matrix();ram_capabilities();dmg_post_boot_registers();timer_reload_interactions();
 std::puts("CP09 MBC2 A8 decode, SRAM capability, TIMA/TMA reload phases: PASS");}
