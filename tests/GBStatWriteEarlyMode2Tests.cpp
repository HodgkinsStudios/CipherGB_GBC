// DMG STAT-write behavior at the OAM-scan scanline boundary.
// Self-contained synthetic ROM: no commercial ROM or external test asset.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"GB STAT dot-phase regression %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)

static void test_oam_stat_write(unsigned nop_count,bool expect_interrupt) {
 std::array<uint8_t,32768> rom{};
 // Each NOP costs 4 T-cycles. The last T-cycle of LDH [$FF41],A
 // writes STAT at 11 clocks after the start of the instruction.
 // Synchronize with an explicit LCD disable/re-enable, so this test
 // checks the same line-1 dots independently of the DMG power-on phase.
 // On LCD restart the second line starts at clock 456:
 // 112 NOPs => write at 459 = line 1/dot 3 (no spurious IRQ);
 // 113 NOPs => write at 463 = line 1/dot 7 (spurious IRQ).
 const auto pc=0x100u+nop_count;
 rom[pc]=0xe0;rom[pc+1]=0x41;
 CipherCore* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 ciphergb_debug_write(c,0xff40,0);
 ciphergb_debug_write(c,0xff40,0x91);
 ciphergb_run_cycles(c,4*nop_count);
 CHECK((ciphergb_debug_read(c,0xff41)&3)==0);
 // dot0 on the second line is OAM; dot448 on line0 remains HBlank.
 // Clear pending flags so only the FF41 write can set IF.1.
 ciphergb_debug_write(c,0xff0f,0);
 ciphergb_run_cycles(c,12);
 CHECK((ciphergb_debug_read(c,0xff41)&3)==2);
 CHECK(((ciphergb_debug_read(c,0xff0f)&2)!=0)==expect_interrupt);
 ciphergb_destroy(c);
}
int main(){
 test_oam_stat_write(112,false);
 test_oam_stat_write(113,true);
 std::puts("DMG STAT write: mode-2 dot 3 suppresses, dot 7 triggers: PASS");
}
