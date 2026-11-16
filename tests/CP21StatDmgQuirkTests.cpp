// CipherGB_GBC CP21: original DMG STAT write glitch and CGB exclusion.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
#define CHECK(v) do {if(!(v)){std::fprintf(stderr,"CP21 STAT line %d: %s\n",__LINE__,#v);std::exit(1);}}while(0)
using Read=uint8_t(*)(const CipherCore*,uint16_t);
using Write=void(*)(CipherCore*,uint16_t,uint8_t);
using Tick=void(*)(CipherCore*,uint32_t);
static std::vector<uint8_t> cart(bool cgb){
 std::vector<uint8_t> r(32768);r[0x143]=cgb?0xc0:0;
 // Endless JP $0100: no intentional STAT activity while clocks advance.
 r[0x100]=0xc3;r[0x101]=0;r[0x102]=1;
 return r;
}
static void test_dmg(){
 auto r=cart(false);auto* c=ciphergb_create();CHECK(c&&ciphergb_load_rom(c,r.data(),r.size())==0);
 Read rd=ciphergb_debug_read;Write wr=ciphergb_debug_write;Tick tick=ciphergb_run_cycles;
 wr(c,0xff40,0);wr(c,0xff45,7);wr(c,0xff41,0);
 wr(c,0xff40,0x91);CHECK((rd(c,0xff41)&3)==0); // DMG first LCD-on line reports mode 0 while scanning OAM.
 wr(c,0xff0f,0);wr(c,0xff41,0);CHECK((rd(c,0xff0f)&2)!=0); // Mode 2 glitch even when all enables off
 wr(c,0xff0f,0);tick(c,100);CHECK((rd(c,0xff41)&3)==3);
 wr(c,0xff41,0);CHECK((rd(c,0xff0f)&2)==0); // No OAM/HBlank/VBlank/LYC signal in mode 3
 wr(c,0xff45,0);wr(c,0xff41,0);CHECK((rd(c,0xff0f)&2)!=0); // Coincidence can glitch in mode 3
 wr(c,0xff45,7);wr(c,0xff0f,0);tick(c,260);CHECK((rd(c,0xff41)&3)==0);
 wr(c,0xff41,0);CHECK((rd(c,0xff0f)&2)!=0); // HBlank glitch
 wr(c,0xff41,0);wr(c,0xff0f,0); // Source temporarily high for a write, not latched after one write
 wr(c,0xff41,0x08);wr(c,0xff0f,0);
 wr(c,0xff41,0x08);CHECK((rd(c,0xff0f)&2)==0); // Already asserted STAT line does not repeat
 wr(c,0xff41,0);wr(c,0xff0f,0);
 // VBlank: mode 1 glitch, independent of enable bits.
 tick(c,456*144);CHECK((rd(c,0xff41)&3)==1);
 wr(c,0xff41,0);wr(c,0xff0f,0);
 wr(c,0xff41,0);CHECK((rd(c,0xff0f)&2)!=0);
 ciphergb_destroy(c);
}
static void test_cgb_excluded(bool color){
 auto r=cart(color);auto* c=ciphergbc_create();CHECK(c&&ciphergbc_load_rom(c,r.data(),r.size())==0);
 Read rd=ciphergbc_debug_read;Write wr=ciphergbc_debug_write;
 wr(c,0xff40,0);wr(c,0xff45,7);wr(c,0xff41,0);wr(c,0xff40,0x91);
 CHECK((rd(c,0xff41)&3)==2);
 wr(c,0xff0f,0);wr(c,0xff41,0);
 CHECK((rd(c,0xff0f)&2)==0); // CGB (even in DMG compatibility mode) has no glitch.
 wr(c,0xff41,0x20);
 CHECK((rd(c,0xff0f)&2)!=0); // Normal mode-2 STAT interrupt still works.
 ciphergbc_destroy(c);
}
int main(){test_dmg();test_cgb_excluded(true);test_cgb_excluded(false);
 std::puts("CP21 DMG STAT write quirk / CGB exclusion: PASS");}
