// HodgkinsStudios CipherGB — CP37 DMG DMA source/CPU bus-domain regression.
// Cartridge is synthesized in memory; no copyrighted or test ROMs bundled.
#include "cipher_core_api.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#define CHECK(expr) do {if(!(expr)){std::fprintf(stderr,"CP37 DMG DMA source bus failed at line %d: %s\n",__LINE__,#expr);std::exit(1);}}while(0)

static CipherCore* fresh(uint8_t dma_page) {
 static std::array<uint8_t,32768> rom{};
 rom.fill(0);
 // LD A,dma_page ; LDH (DMA),A ; LD B,$20 ; INC B ; NOP forever
 rom[0x100]=0x3e;rom[0x101]=dma_page;
 rom[0x102]=0xe0;rom[0x103]=0x46;
 rom[0x104]=0x06;rom[0x105]=0x20;
 rom[0x106]=0x04;
 auto* p=ciphergb_create();CHECK(p);
 CHECK(ciphergb_load_rom(p,rom.data(),rom.size())==0);
 return p;
}
static CipherCpuRegisters regs(CipherCore* p){CipherCpuRegisters r{};CHECK(ciphergb_debug_cpu(p,&r)==0);return r;}
// Execute entirely from HRAM, so the observed reads are data accesses
// rather than instruction fetches from a contested external bus.
static void external_dma_vram_access(){
 std::array<uint8_t,32768> rom{};
 rom[0x100]=0xc3;rom[0x101]=0x80;rom[0x102]=0xff;
 auto* p=ciphergb_create();CHECK(p);
 CHECK(ciphergb_load_rom(p,rom.data(),rom.size())==0);
 ciphergb_debug_write(p,0xff40,0); // LCD off: no PPU VRAM restriction.
 ciphergb_debug_write(p,0x8000,0x5a);
 ciphergb_debug_write(p,0x8001,0x42);
 for(unsigned i=0;i<160;++i)ciphergb_debug_write(p,uint16_t(0xc000+i),0x33);
 ciphergb_debug_write(p,0xc001,0x66);
 const uint8_t routine[]={
  0x3e,0xc0,0xe0,0x46, // Start DMA from external WRAM.
  0xfa,0x00,0x80,0xe0,0xd0, // Read independent VRAM.
  0x3e,0xa5,0xea,0x01,0x80, // Write independent VRAM.
  0xfa,0x00,0xc0,0xe0,0xd1, // Contested WRAM read (transferred bus byte).
  0xfa,0x00,0xfe,0xe0,0xd2, // OAM remains inaccessible.
  0x3e,0x77,0xea,0x01,0xc0,0xea,0x01,0xfe, // Blocked writes.
  0x76};
 for(unsigned i=0;i<sizeof routine;++i)ciphergb_debug_write(p,uint16_t(0xff80+i),routine[i]);
 ciphergb_run_cycles(p,240);
 CHECK(ciphergb_debug_read(p,0xffd0)==0x5a);
 CHECK(ciphergb_debug_read(p,0x8001)==0xa5);
 CHECK(ciphergb_debug_read(p,0xffd1)==0x33);
 CHECK(ciphergb_debug_read(p,0xffd2)==0xff);
 CHECK(ciphergb_debug_read(p,0xc001)==0x66);
 CHECK(ciphergb_debug_read(p,0xfe01)==0x66);
 CHECK(ciphergb_invalid_opcodes(p)==0);
 ciphergb_destroy(p);
}
int main(){
 external_dma_vram_access();
 // On the original GB, VRAM-sourced DMA occupies the video bus and OAM,
 // while CPU fetches on the separate ROM/WRAM bus continue to work.
 auto* p=fresh(0x80);
 ciphergb_run_cycles(p,120);
 auto r=regs(p);
 CHECK(r.b==0x21);
 CHECK(r.pc>=0x110);
 ciphergb_destroy(p);

 // External WRAM-sourced DMA *does* contend with CPU ROM fetches.
 p=fresh(0xc0);
 ciphergb_run_cycles(p,120);
 r=regs(p);
 CHECK(r.b!=0x21); // CPU never completed the post-DMA-start LD B / INC B
 ciphergb_destroy(p);
 std::puts("CP37 DMG OAM DMA video/external bus separation: PASS");
}
