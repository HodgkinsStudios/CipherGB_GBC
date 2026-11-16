// HodgkinsStudios CipherGB — CP37 DMG free-running serial clock regression.
// Uses synthetic cartridges only; no external test ROMs are shipped.
#include "cipher_core_api.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#define CHECK(cond) do { if(!(cond)) {std::fprintf(stderr,"CP37 serial boot phase failed at line %d: %s\n",__LINE__,#cond);std::exit(1);} } while(0)

static CipherCore* fresh() {
 static std::array<uint8_t,32768> rom{}; // NOP-filled synthetic DMG ROM
 auto* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 return core;
}
static void run(CipherCore* p,unsigned cycles) { ciphergb_run_cycles(p,cycles); }
static bool active(CipherCore* p){return (ciphergb_debug_read(p,0xff02)&0x80)!=0;}
static void start(CipherCore* p){
 ciphergb_debug_write(p,0xff0f,0);
 ciphergb_debug_write(p,0xff01,0x00);
 ciphergb_debug_write(p,0xff02,0x81);
 CHECK(active(p));
}
int main(){
 // At the DMG post-boot state, the independently running serial divider has
 // phase $ABCC & $01FF = $1CC. Eight bits will finish at T=3636 if started
 // before the first oscillator edge. An SC-relative 4096-T clock would fail.
 auto* p=fresh();
 start(p);run(p,3632);CHECK(active(p));
 run(p,4);CHECK(!active(p));
 CHECK(ciphergb_debug_read(p,0xff01)==0xff);
 CHECK((ciphergb_debug_read(p,0xff0f)&0x08)!=0);
 ciphergb_destroy(p);

 // Starting just after T=104 misses the first (T=52) oscillator edge and
 // completes at T=4148 (not T=4200). Changing DIV must not reset serial.
 p=fresh();run(p,104);
 ciphergb_debug_write(p,0xff04,0xff);
 start(p);run(p,4040);CHECK(active(p));
 run(p,4);CHECK(!active(p));
 CHECK((ciphergb_debug_read(p,0xff0f)&0x08)!=0);
 ciphergb_destroy(p);

 // Cancel and restart transfer without changing the oscillator phase.
 p=fresh();run(p,100);start(p);
 run(p,400);ciphergb_debug_write(p,0xff02,0);
 run(p,80);start(p); // restart after the T=564 bit edge
 run(p,4080-4);CHECK(active(p));
 run(p,4);CHECK(!active(p));
 ciphergb_destroy(p);
 std::puts("CP37 DMG serial boot-aligned oscillator: PASS");
}
