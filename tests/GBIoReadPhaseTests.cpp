// CP33: DMG internal I/O data bus samples at the last T-clock of the read.
// Important at the LY rollover between LCD line 0 (dot 455) and line 1.
// A synthetic LDH A,(LY) after 111 NOPs reads at T=456 exactly;
// CP32 sampled the stale T=455 value and returned LY=0.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"CP33 DMG I/O read phase line %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
static uint8_t ly_read_after_nops(unsigned count){
 std::array<uint8_t,32768> rom{};
 CHECK(0x100+count+3<rom.size());
 rom[0x100+count]=0xf0; // LDH A,(a8) [12 T cycles]
 rom[0x101+count]=0x44; // LY
 rom[0x102+count]=0x76; // HALT
 CipherCore* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 ciphergb_debug_write(core,0xff40,0);
 ciphergb_debug_write(core,0xff40,0x91);
 // Run through the LDH instruction and HALT but not the next LCD line.
 ciphergb_run_cycles(core,uint32_t(count*4+12));
 CipherCpuRegisters cpu{};CHECK(ciphergb_debug_cpu(core,&cpu)==0);
 const uint8_t ly=cpu.a;
 ciphergb_destroy(core);
 return ly;
}
int main(){
 CHECK(ly_read_after_nops(110)==0); // I/O read before LY rollover
 CHECK(ly_read_after_nops(111)==1); // I/O read at rollover
 CHECK(ly_read_after_nops(112)==1); // I/O read after rollover
 std::puts("CP33 DMG internal I/O last-T-cycle read and LY boundary: PASS");
}
