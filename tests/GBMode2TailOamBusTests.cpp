// CP34 DMG CPU/OAM mode-2 bus arbitration regression.
// An ordinary CPU write occurs at its third T-cycle. Mode 2 remains
// CPU-visible for 80 dots, but OAM ownership opens briefly at its tail.
// These NOP placements reproduce the transition probed by Mooneye's
// public lcdon_write_timing-GS acceptance ROM, without embedding that ROM.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"DMG OAM mode2 tail line %d: %s\n",__LINE__,#x);std::exit(1);}} while(0)
static void scenario(unsigned nops,bool expect_write){
 std::array<uint8_t,32768> rom{};
 unsigned i=0x100;
 rom[i++]=0x21;rom[i++]=0x00;rom[i++]=0xfe; // LD HL, $FE00
 rom[i++]=0x3e;rom[i++]=0x81; // LD A, $81
 rom[i++]=0xe0;rom[i++]=0x40; // LDH ($FF40), A; start LCD
 for(unsigned j=0;j<nops;j++)rom[i++]=0x00; // NOP (4 T each)
 rom[i++]=0x77; // LD (HL), A; OAM bus write
 rom[i++]=0x76; // HALT
 CipherCore* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 ciphergb_debug_write(core,0xff40,0);
 ciphergb_debug_write(core,0xfe00,0x31);
 ciphergb_run_cycles(core,12+8+12+4*nops+8);
 // Debug accesses bypass PPU bus guards: stop LCD and read physical OAM.
 ciphergb_debug_write(core,0xff40,0);
 const uint8_t data=ciphergb_debug_read(core,0xfe00);
 if(data!=(expect_write?0x81:0x31)){
  std::fprintf(stderr,"DMG mode2 tail nops=%u actual=%02x expected=%02x\n",
   nops,unsigned(data),expect_write?0x81:0x31);std::exit(1);
 }
 ciphergb_destroy(core);
}
int main(){
 scenario(130,false); // mode 2 owns OAM
 scenario(131,true);  // late mode 2 releases OAM while STAT stays 2
 scenario(132,false); // mode 3 owns OAM again
 scenario(110,true);  // line 0 HBlank grants OAM
 scenario(112,false); // start of line 1 mode 2 blocks OAM
 std::puts("DMG late mode2 OAM bus CPU write boundary: PASS");
}
