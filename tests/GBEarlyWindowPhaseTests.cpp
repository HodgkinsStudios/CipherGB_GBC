// Original Game Boy: windows beginning before visible LCD X=0 share
// the initial BG fetch/discard phase rather than restarting at pixel 0.
// Synthetic CPU program (NOP-only ROM); no external cartridge required.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"DMG early-window phase failed at %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)

static unsigned mode_at(unsigned wx,unsigned scx,unsigned clocks) {
 std::array<uint8_t,32768> rom{};
 CipherCore* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 ciphergb_debug_write(c,0xff40,0); // Reset LCD phase.
 ciphergb_debug_write(c,0xff4a,0); // Window is triggered for this line.
 ciphergb_debug_write(c,0xff4b,uint8_t(wx));
 ciphergb_debug_write(c,0xff43,uint8_t(scx));
 ciphergb_debug_write(c,0xff40,0xb1); // LCD + window + BG.
 ciphergb_run_cycles(c,clocks);
 const unsigned mode=ciphergb_debug_read(c,0xff41)&3u;
 ciphergb_destroy(c);
 return mode;
}
int main(){
 // The early-window startup consumes the SCX low-bit discard phase. With
 // SCX=0 the LCD is already in HBlank at dot 260. With SCX=3, the same
 // window remains in mode 3 through that dot, exiting four dots later.
 CHECK(mode_at(0,0,256)==3);
 CHECK(mode_at(0,0,260)==0);
 CHECK(mode_at(0,3,260)==3);
 CHECK(mode_at(0,3,264)==0);
 // Moving WX into the first tile affects the priming budget without
 // creating a second BG-to-window restart at visible pixel zero.
 CHECK(mode_at(4,0,256)==3);
 CHECK(mode_at(4,0,260)==0);
 std::puts("DMG early window fetch/SCX phase: PASS");
}
