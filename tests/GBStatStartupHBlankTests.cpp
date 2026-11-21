// DMG LCD startup: STAT's visible mode-0 encoding during the first OAM
// scan must not generate a *HBlank* interrupt before the pixel transfer.
// Self-contained synthetic ROM, with no external test assets.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"DMG startup-HBlank test line %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
int main(){
 std::array<uint8_t,32768> rom{}; // NOPs in an unbanked ROM-only cartridge.
 CipherCore* core=ciphergb_create(); CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t value){ciphergb_debug_write(core,a,value);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(core,a);};
 wr(0xff40,0);           // LCD off; reset line/dot state.
 wr(0xff45,1);           // Prevent unrelated LY=LYC interrupt sources.
 wr(0xff41,0x08);        // Enable HBlank STAT interrupt, no other STAT source.
 wr(0xff0f,0);          // Clear previous IF flags.
 wr(0xff40,0x91);        // LCD on: first line reports mode 0 during OAM scan.
 CHECK((rd(0xff41)&3)==0);
 CHECK((rd(0xff0f)&2)==0); // Not yet a real HBlank event.
 ciphergb_run_cycles(core,76);
 CHECK((rd(0xff41)&3)==0);
 CHECK((rd(0xff0f)&2)==0);
 ciphergb_run_cycles(core,4);
 CHECK((rd(0xff41)&3)==3);
 CHECK((rd(0xff0f)&2)==0);
 // A real HBlank transition after transfer (dot about 252) raises IF.1.
 ciphergb_run_cycles(core,220);
 CHECK((rd(0xff41)&3)==0);
 CHECK((rd(0xff0f)&2)!=0);
 ciphergb_destroy(core);
 std::puts("DMG first-line mode-0 encoding is not a spurious HBlank IRQ: PASS");
}
