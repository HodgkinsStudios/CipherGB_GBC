// CP30: General DMG EI/HALT pending-interrupt edge-case regression.
// Synthetic, independently generated ROM data: no commercial cartridge bundled.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>

static void expect(bool ok,const char* why){if(!ok){std::fprintf(stderr,"GB EI/HALT regression failed: %s\n",why);std::exit(1);}}

static uint8_t run_scenario(bool enable_immediately_before_halt) {
 std::array<uint8_t,32768> rom{};
 rom[0x147]=0;rom[0x148]=0;rom[0x149]=0;
 // VBlank ISR -> RETI. This should not introduce any additional HALT bug.
 rom[0x0040]=0xd9;
 size_t pc=0x100;
 auto put=[&](uint8_t v){rom[pc++]=v;};
 put(0x3e);put(0x01);                 // LD A,1
 put(0xea);put(0xff);put(0xff);       // LD ($FFFF),A   IE=1
 put(0xe0);put(0x0f);                 // LDH ($FF0F),A  IF=1
 put(enable_immediately_before_halt?0xfb:0xf3); // EI or DI
 put(0x76);                           // HALT
 put(0x3e);put(0x77);                 // LD A,$77: HALT bug would read $3E as operand
 put(0xea);put(0x00);put(0xc0);       // LD ($C000),A
 put(0x18);put(0xfe);                 // JR -2 forever
 CipherCore* core=ciphergb_create();expect(core!=nullptr,"create");
 expect(ciphergb_load_rom(core,rom.data(),rom.size())==0,"ROM load");
 ciphergb_run_cycles(core,3000);
 const uint8_t result=ciphergb_debug_read(core,0xc000);
 expect(ciphergb_invalid_opcodes(core)==0,"invalid opcodes");
 ciphergb_destroy(core);
 return result;
}
int main(){
 expect(run_scenario(true)==0x77,"EI; HALT with pending interrupt must not duplicate next byte");
 expect(run_scenario(false)==0x3e,"DI; HALT with pending interrupt must retain classic HALT bug");
 std::puts("CP30 DMG EI/HALT pending-interrupt cases PASS");
 return 0;
}
