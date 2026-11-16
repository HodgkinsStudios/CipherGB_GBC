// CipherGB CP10 — Created by Jacob Hodgkins
// Copyright-free, machine-cycle DMA and interrupt priority regression cases.
#include "cipher_core_api.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#define CHECK(expr) do { if(!(expr)){std::fprintf(stderr,"CP10 line %d: %s\n",__LINE__,#expr);std::abort();} } while(0)
namespace {
std::vector<uint8_t> rom(){
 std::vector<uint8_t> r(32768,0);r[0x143]=0;r[0x147]=0;return r;
}
CipherCore* load(const std::vector<uint8_t>& r){
 auto* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_load_rom(c,r.data(),r.size())==0);return c;
}
void dma_start_and_duration(){
 auto r=rom();r[0x100]=0x76; // HALT: exact 4-T stepping, no instruction overshoot.
 auto* c=load(r);ciphergb_debug_write(c,0xff40,0);
 ciphergb_run_cycles(c,4);
 for(unsigned i=0;i<160;i++)ciphergb_debug_write(c,uint16_t(0xc000+i),uint8_t(i+1));
 ciphergb_debug_write(c,0xff46,0xc0);
 CHECK(ciphergb_debug_read(c,0xff46)==0xc0);
 ciphergb_run_cycles(c,4);
 CHECK(ciphergb_debug_read(c,0xfe00)==0); // startup, DMA not transferring
 ciphergb_run_cycles(c,4);
 CHECK(ciphergb_debug_read(c,0xfe00)==0);
 ciphergb_run_cycles(c,4);
 CHECK(ciphergb_debug_read(c,0xfe00)==1); // first transfer at next M-cycle
 CHECK(ciphergb_debug_read(c,0xfe01)==0);
 ciphergb_run_cycles(c,632); // 644 total, 159 copied
 CHECK(ciphergb_debug_read(c,0xfe9e)==159);
 CHECK(ciphergb_debug_read(c,0xfe9f)==0);
 ciphergb_run_cycles(c,4);
 CHECK(ciphergb_debug_read(c,0xfe9f)==160);
 ciphergb_destroy(c);
}
void dma_restart_preserves_old_transfer_during_setup(){
 auto r=rom();r[0x100]=0x76;
 auto* c=load(r);ciphergb_debug_write(c,0xff40,0);ciphergb_run_cycles(c,4);
 for(int i=0;i<160;i++){
  ciphergb_debug_write(c,uint16_t(0xc000+i),0x22);
  ciphergb_debug_write(c,uint16_t(0xd000+i),0x77);
 }
 ciphergb_debug_write(c,0xff46,0xc0);
 ciphergb_run_cycles(c,32);
 CHECK(ciphergb_debug_read(c,0xfe00)==0x22);
 ciphergb_debug_write(c,0xff46,0xd0);
 ciphergb_run_cycles(c,4);
 CHECK(ciphergb_debug_read(c,0xfe00)==0x22); // old transfer still active
 ciphergb_run_cycles(c,8);
 CHECK(ciphergb_debug_read(c,0xfe00)==0x77); // new source latched and copied
 CHECK(ciphergb_debug_read(c,0xff46)==0xd0);
 ciphergb_destroy(c);
}
void interrupt_high_byte_push_cancels(){
 auto r=rom();
 const uint8_t code[]={0x31,0x00,0x00,0xfb,0x00,0x00}; // SP=0000; EI; NOP
 for(unsigned i=0;i<sizeof(code);i++)r[0x100+i]=code[i];
 auto* c=load(r);
 ciphergb_debug_write(c,0xffff,0x04); // timer enabled
 ciphergb_debug_write(c,0xff0f,0x04); // timer pending
 ciphergb_run_cycles(c,20); // SP load + EI + NOP
 CipherCpuRegisters cpu{};
 CHECK(ciphergb_debug_cpu(c,&cpu)==0&&cpu.ime==1&&cpu.pc==0x105);
 ciphergb_run_cycles(c,20);
 CHECK(ciphergb_debug_cpu(c,&cpu)==0&&cpu.pc==0&&cpu.sp==0xfffe&&cpu.ime==0);
 CHECK(ciphergb_debug_read(c,0xffff)==0x01); // pushed PC high to IE
 CHECK((ciphergb_debug_read(c,0xff0f)&4)==4); // cancellation preserves IF
 ciphergb_destroy(c);
}
void interrupt_low_byte_push_does_not_cancel(){
 auto r=rom();
 const uint8_t code[]={0x31,0x01,0x00,0xfb,0x00,0x00}; // SP=0001; EI; NOP
 for(unsigned i=0;i<sizeof(code);i++)r[0x100+i]=code[i];
 auto* c=load(r);
 ciphergb_debug_write(c,0xffff,0x04);
 ciphergb_debug_write(c,0xff0f,0x04);
 ciphergb_run_cycles(c,20);
 ciphergb_run_cycles(c,20);
 CipherCpuRegisters cpu{};
 CHECK(ciphergb_debug_cpu(c,&cpu)==0&&cpu.pc==0x50&&cpu.sp==0xffff);
 CHECK(ciphergb_debug_read(c,0xffff)==0x05); // pushed PC low to IE
 CHECK((ciphergb_debug_read(c,0xff0f)&4)==0); // committed vector clears IF
 ciphergb_destroy(c);
}
void interrupt_high_push_reselects_vector(){
 auto r=rom();r[0x100]=0xc3;r[0x101]=0x00;r[0x102]=0x02; // JP 0200
 const uint8_t code[]={0x31,0x00,0x00,0xfb,0x00,0x00};
 for(unsigned i=0;i<sizeof(code);i++)r[0x200+i]=code[i];
 auto* c=load(r);
 ciphergb_debug_write(c,0xffff,0x03); // VBlank and STAT
 ciphergb_debug_write(c,0xff0f,0x03);
 ciphergb_run_cycles(c,36); // JP 16 + SP 12 + EI 4 + NOP 4
 ciphergb_run_cycles(c,20);
 CipherCpuRegisters cpu{};
 CHECK(ciphergb_debug_cpu(c,&cpu)==0 && cpu.pc==0x48);
 CHECK(ciphergb_debug_read(c,0xffff)==0x02);
 CHECK((ciphergb_debug_read(c,0xff0f)&3)==1); // VBlank pending, STAT serviced
 ciphergb_destroy(c);
}
}
int main(){
 dma_start_and_duration();dma_restart_preserves_old_transfer_during_setup();
 interrupt_high_byte_push_cancels();interrupt_low_byte_push_does_not_cancel();
 interrupt_high_push_reselects_vector();
 std::puts("CP10 OAM DMA setup/restart/completion and interrupt IE stack arbitration: PASS");
}
