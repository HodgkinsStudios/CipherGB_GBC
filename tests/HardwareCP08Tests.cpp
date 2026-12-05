// CipherGB CP08 — Created by Jacob Hodgkins
// Original DMG CPU/memory controller regression tests; no copyrighted ROMs.
#include "cipher_core_api.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <initializer_list>
#define CHECK(expr) do { if(!(expr)) {std::fprintf(stderr,"CP08 line %d: %s\n",__LINE__,#expr);std::abort();} }while(0)
namespace {
std::vector<uint8_t> cartridge(unsigned banks=2,uint8_t type=0,uint8_t ramsize=0){
 std::vector<uint8_t> rom(banks*16384,0);
 rom[0x143]=0;rom[0x147]=type;rom[0x149]=ramsize;
 for(unsigned b=0;b<banks;++b){rom[b*16384]=uint8_t(b);rom[b*16384+1]=uint8_t(b>>8);}
 rom[0x100]=0x76;
 return rom;
}
CipherCore* load(const std::vector<uint8_t>& rom){
 auto* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);return core;
}
void cpu_program(std::initializer_list<uint8_t> code,std::vector<uint8_t>& rom){
 unsigned address=0x100;for(auto b:code)rom[address++]=b;
}
void mbc1_wiring(){
 auto rom=cartridge(64,3,3);auto* c=load(rom);
 CHECK(ciphergb_debug_read(c,0x4000)==1);
 ciphergb_debug_write(c,0x2000,2);
 ciphergb_debug_write(c,0x4000,1);
 CHECK(ciphergb_debug_read(c,0x4000)==34);
 CHECK(ciphergb_debug_read(c,0x0000)==0);
 ciphergb_debug_write(c,0x6000,1);
 CHECK(ciphergb_debug_read(c,0x0000)==32);
 CHECK(ciphergb_debug_read(c,0x4000)==34);
 ciphergb_debug_write(c,0x0000,0x0a);
 ciphergb_debug_write(c,0xa020,0x7c); // bank 1
 ciphergb_debug_write(c,0x4000,0);
 ciphergb_debug_write(c,0xa020,0x3d); // bank 0
 ciphergb_debug_write(c,0x4000,1);
 CHECK(ciphergb_debug_read(c,0xa020)==0x7c);
 ciphergb_debug_write(c,0x6000,0);
 CHECK(ciphergb_debug_read(c,0xa020)==0x3d);
 ciphergb_destroy(c);
}
void mbc2_address_gate(){
 auto rom=cartridge(16,6);auto*c=load(rom);
 ciphergb_debug_write(c,0x2000,4); // ignored (A8=0)
 CHECK(ciphergb_debug_read(c,0x4000)==1);
 ciphergb_debug_write(c,0x2100,3);
 CHECK(ciphergb_debug_read(c,0x4000)==3);
 ciphergb_debug_write(c,0x2100,0); // bank zero remaps to bank one
 CHECK(ciphergb_debug_read(c,0x4000)==1);
 ciphergb_debug_write(c,0x0100,0x0a); // ignored (A8=1)
 CHECK(ciphergb_debug_read(c,0xa000)==0xff);
 ciphergb_debug_write(c,0,0x0a);
 ciphergb_debug_write(c,0xa055,0xab);
 CHECK(ciphergb_debug_read(c,0xa255)==0xfb); // 512x4 internal SRAM
 CHECK(ciphergb_battery_size(c)==512);
 ciphergb_destroy(c);
}
void physical_bank_aliases(){
 {
  auto rom=cartridge(4,1);auto*c=load(rom);
  ciphergb_debug_write(c,0x2000,0x1f);
  CHECK(ciphergb_debug_read(c,0x4000)==3);
  ciphergb_debug_write(c,0x4000,3);
  CHECK(ciphergb_debug_read(c,0x4000)==3);
  ciphergb_destroy(c);
 }
 {
  auto rom=cartridge(4,0x13,2);auto*c=load(rom);
  ciphergb_debug_write(c,0x2000,0x7f);
  CHECK(ciphergb_debug_read(c,0x4000)==3);
  ciphergb_debug_write(c,0x2000,0);
  CHECK(ciphergb_debug_read(c,0x4000)==1);
  ciphergb_debug_write(c,0x0000,0x0a);
  ciphergb_debug_write(c,0x4000,3); // one physical SRAM bank
  ciphergb_debug_write(c,0xa234,0x6a);
  ciphergb_debug_write(c,0x4000,0);
  CHECK(ciphergb_debug_read(c,0xa234)==0x6a);
  ciphergb_destroy(c);
 }
 {
  auto rom=cartridge(512,0x1b,2);auto*c=load(rom);
  ciphergb_debug_write(c,0x2000,0); // MBC5 may select ROM bank 0
  CHECK(ciphergb_debug_read(c,0x4000)==0);
  ciphergb_debug_write(c,0x3000,1); // ninth bank bit
  CHECK(ciphergb_debug_read(c,0x4000)==0);
  CHECK(ciphergb_debug_read(c,0x4001)==1);
  ciphergb_debug_write(c,0x3000,0);
  ciphergb_debug_write(c,0x2000,0xff);
  CHECK(ciphergb_debug_read(c,0x4000)==255);
  ciphergb_debug_write(c,0,0x0a);
  ciphergb_debug_write(c,0x4000,15);
  ciphergb_debug_write(c,0xa123,0xa7);
  ciphergb_debug_write(c,0x4000,0);
  CHECK(ciphergb_debug_read(c,0xa123)==0xa7);
  ciphergb_destroy(c);
 }
}
void dmgbus_and_echo(){
 auto rom=cartridge();auto*c=load(rom);
 ciphergb_debug_write(c,0xcdef,0x7e);
 CHECK(ciphergb_debug_read(c,0xedef)==0x7e);
 ciphergb_debug_write(c,0xfdfe,0x38);
 CHECK(ciphergb_debug_read(c,0xddfe)==0x38);
 ciphergb_debug_write(c,0xfea0,0x91);
 // DMG unusable OAM space reads zero outside OAM ownership; writes ignored.
 ciphergb_debug_write(c,0xff40,0);
 for(uint16_t a:{uint16_t(0xfea0),uint16_t(0xfec7),uint16_t(0xfeff)}){
  ciphergb_debug_write(c,a,0x91);
  CHECK(ciphergb_debug_read(c,a)==0);
 }
 ciphergb_debug_write(c,0xff4f,0x1);
 CHECK(ciphergb_debug_read(c,0xff4f)==0xff); // no GBC VRAM banking
 ciphergb_destroy(c);
}
void cpu_halt_bug_and_stack(){
 auto rom=cartridge();
 // DI; arm a pending VBlank interrupt; HALT with IME=0 must duplicate
 // the first opcode byte (INC B) instead of moving PC on the first fetch.
 cpu_program({0xf3,0x3e,0x01,0xea,0xff,0xff,0xe0,0x0f,
              0x76,0x04,0x00,0x00},rom);
 auto*c=load(rom);
 ciphergb_run_cycles(c,60);
 CipherCpuRegisters state{};CHECK(ciphergb_debug_cpu(c,&state)==0);
 CHECK(state.b==2);
 CHECK(state.ime==0);
 ciphergb_destroy(c);
 auto stack=cartridge();
 cpu_program({0x31,0x00,0xd0,0x01,0x34,0x12,0xc5,0xd1,0x76},stack);
 c=load(stack);ciphergb_run_cycles(c,84);CHECK(ciphergb_debug_cpu(c,&state)==0);
 CHECK(state.d==0x12&&state.e==0x34&&state.sp==0xd000);
 CHECK(ciphergb_debug_read(c,0xcffe)==0x34);
 CHECK(ciphergb_debug_read(c,0xcfff)==0x12);
 ciphergb_destroy(c);
}
void consecutive_ei_and_reti(){
 auto rom=cartridge();
 cpu_program({0xf3,0xfb,0xfb,0x00,0x76},rom);
 auto*c=load(rom);
 CipherCpuRegisters r{};
 ciphergb_run_cycles(c,8); // DI, first EI: not enabled yet
 CHECK(ciphergb_debug_cpu(c,&r)==0 && r.ime==0 && r.pc==0x102);
 ciphergb_run_cycles(c,4); // second EI: first pending enable completes
 CHECK(ciphergb_debug_cpu(c,&r)==0 && r.ime==1 && r.pc==0x103);
 ciphergb_destroy(c);
 // RETI must pop the return PC, restore IME, and consume four M cycles.
 auto irq=cartridge();
 cpu_program({0x31,0x00,0xd0,0xcd,0x10,0x01,0x76},irq);
 irq[0x110]=0xd9;
 c=load(irq);ciphergb_run_cycles(c,52);
 CHECK(ciphergb_debug_cpu(c,&r)==0 && r.pc==0x106 && r.ime==1);
 ciphergb_destroy(c);
}
void dma_hram_ie_access(){
 auto rom=cartridge();
 cpu_program({0xc3,0x80,0xff},rom); // jump to HRAM procedure
 auto*c=load(rom);
 const uint8_t routine[]={
  0x3e,0x1f,          // LD A,$1F
  0xea,0xff,0xff,     // LD ($FFFF),A
  0x3e,0xc0,          // LD A,$C0
  0xe0,0x46,          // LDH ($46),A (start OAM DMA)
  0xfa,0xff,0xff,     // LD A,($FFFF) (internal IE during OAM DMA)
  0xe0,0xb0,          // LDH ($B0),A (HRAM remains accessible)
  0x3e,0x0a,          // LD A,$0A
  0xea,0xff,0xff,     // LD ($FFFF),A during DMA
  0x76};             // HALT
 for(size_t i=0;i<sizeof(routine);++i)ciphergb_debug_write(c,uint16_t(0xff80+i),routine[i]);
 ciphergb_debug_write(c,0xc000,0x9a);
 ciphergb_run_cycles(c,160);
 CHECK(ciphergb_debug_read(c,0xffff)==0x0a);
 CHECK(ciphergb_debug_read(c,0xffb0)==0x1f);
 CHECK(ciphergb_debug_read(c,0xfe00)==0x9a);
 CHECK(ciphergb_debug_read(c,0xfea0)==0xff); // DMA still owns OAM
 CHECK(ciphergb_debug_read(c,0xfeff)==0xff);
 ciphergb_run_cycles(c,700);
 ciphergb_debug_write(c,0xff40,0);
 CHECK(ciphergb_debug_read(c,0xfea0)==0x00); // ownership released
 CHECK(ciphergb_debug_read(c,0xfeff)==0x00);
 ciphergb_destroy(c);
}
}
int main(){
 mbc1_wiring();mbc2_address_gate();physical_bank_aliases();dmgbus_and_echo();
 cpu_halt_bug_and_stack();consecutive_ei_and_reti();dma_hram_ie_access();
 std::puts("CP08 CPU, DMG bus/DMA, MBC1/2/3/5 aliases PASS");
}
