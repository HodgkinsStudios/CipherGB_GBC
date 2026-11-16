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
int main(){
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
