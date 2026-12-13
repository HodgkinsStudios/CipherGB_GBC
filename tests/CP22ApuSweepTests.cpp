// CipherGB_GBC CP22 — sweep negate-use latch on DMG and CGB silicon.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#define VERIFY(expr) do {if(!(expr)){std::fprintf(stderr,"CP22 APU sweep failure at %d: %s\n",__LINE__,#expr);std::exit(1);}}while(0)
using Write = void(*)(CipherCore*,uint16_t,uint8_t);
using Read = uint8_t(*)(const CipherCore*,uint16_t);
using Run = void(*)(CipherCore*,uint32_t);
static void test(CipherCore*c,Write wr,Read rd,Run run){
 VERIFY(c!=nullptr);
 wr(c,0xff26,0x80);
 wr(c,0xff10,0x18); // period=1, negate=1, shift=0: no trigger calculation
 wr(c,0xff12,0xf0); // CH1 DAC on
 wr(c,0xff13,0xe8); // 1000 = 0x3e8
 wr(c,0xff14,0x83); // CH1 trigger
 VERIFY(rd(c,0xff26)&1);
 // Changing subtraction to addition before the first calculation is legal.
 wr(c,0xff10,0x11);
 VERIFY(rd(c,0xff26)&1);
 wr(c,0xff10,0x19);
 run(c,65536); // At least one sweep calculation; must not overflow.
 VERIFY(rd(c,0xff26)&1);
 wr(c,0xff10,0x11); // Once subtraction was used, this instantly kills CH1.
 VERIFY(!(rd(c,0xff26)&1));
 // Trigger clears the used-negation latch.
 wr(c,0xff10,0x18);
 wr(c,0xff13,0xe8);
 wr(c,0xff14,0x83);
 VERIFY(rd(c,0xff26)&1);
 wr(c,0xff10,0x11);
 VERIFY(rd(c,0xff26)&1);
 // With a nonzero shift, the immediate negate calculation also sets the latch.
 wr(c,0xff10,0x19);wr(c,0xff13,0xe8);wr(c,0xff14,0x83);
 VERIFY(rd(c,0xff26)&1);wr(c,0xff10,0x11);VERIFY(!(rd(c,0xff26)&1));
}
int main(){
 std::vector<uint8_t> rom(32768,0);rom[0x143]=0x80;
 CipherCore* dmg=ciphergb_create();VERIFY(ciphergb_load_rom(dmg,rom.data(),rom.size())==0);
 test(dmg,ciphergb_debug_write,ciphergb_debug_read,ciphergb_run_cycles);
 ciphergb_destroy(dmg);
 CipherCore* cgb=ciphergbc_create();VERIFY(ciphergbc_load_rom(cgb,rom.data(),rom.size())==0);
 test(cgb,ciphergbc_debug_write,ciphergbc_debug_read,ciphergbc_run_cycles);
 ciphergbc_destroy(cgb);
 std::puts("CP22 DMG/CGB APU sweep negate latch: PASS");
}
