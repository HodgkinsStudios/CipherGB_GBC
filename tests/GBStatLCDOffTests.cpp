// CP29 original DMG STAT/LYC comparator latch across LCD-disable intervals.
// Derived from documented Mooneye stat_lyc_onoff hardware behavior; no ROM embedded.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"CP29 STAT LCD-off line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
namespace {
void test(int old_match,int new_match) {
 std::array<uint8_t,32768> rom{};
 CipherCore* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(c,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(c,a);};
 wr(0xff40,0);wr(0xff45,old_match?0:1);
 wr(0xff41,0x40);wr(0xff40,0x80);
 CHECK(((rd(0xff41)&4)!=0)==bool(old_match));
 // LCD-off immediately captures the current match bit; writes to LYC do
 // not clock it while video is stopped. Mode bits stay 0.
 wr(0xff40,0);wr(0xff0f,0);wr(0xff45,new_match?0:1);
 CHECK((rd(0xff41)&3)==0);
 CHECK(((rd(0xff41)&4)!=0)==bool(old_match));
 CHECK((rd(0xff0f)&2)==0);
 // Re-enable starts comparison clock. If the matching state was already
 // latched, there is no rising LYC interrupt; a newly true one raises IF.1.
 wr(0xff40,0x80);
 CHECK((rd(0xff41)&3)==0); // LCD-on startup scan of DMG line 0.
 CHECK(((rd(0xff41)&4)!=0)==bool(new_match));
 CHECK(((rd(0xff0f)&2)!=0)==(!old_match && new_match));
 ciphergb_destroy(c);
}
}
int main(){
 test(1,0);test(1,1);test(0,0);test(0,1);
 std::puts("CP29 DMG STAT coincidence clock disabled/restarted: PASS");
}
