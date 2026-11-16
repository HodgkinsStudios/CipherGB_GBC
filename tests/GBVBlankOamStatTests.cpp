// DMG hardware: mode-2 STAT source also pulses when VBlank begins at LY=144.
// Standalone GB-only regression, using synthetic cartridge bytes.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(v) do { if(!(v)){std::fprintf(stderr,"CP31 DMG VBlank STAT line %d: %s\n",__LINE__,#v);std::exit(1);} } while(0)
int main(){
 std::array<uint8_t,32768> rom{};
 CipherCore* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(core,a);};
 wr(0xff40,0);
 wr(0xff45,200); // Keep LY coincidence source disabled.
 wr(0xff41,0x20); // Mode-2 IRQ enable alone, without mode-1 IRQ.
 wr(0xff40,0x80);
 ciphergb_run_cycles(core,143*456);
 CHECK(rd(0xff44)==143);
 wr(0xff0f,0);
 ciphergb_run_cycles(core,456);
 CHECK(rd(0xff44)==144);
 CHECK((rd(0xff41)&3)==1); // VBlank remains mode 1.
 CHECK((rd(0xff0f)&3)==3); // Both VBlank and STAT IRQs at the boundary.
 // Mode-2 selection cannot cause a new interrupt every VBlank scanline.
 wr(0xff0f,0);
 ciphergb_run_cycles(core,456*2);
 CHECK(rd(0xff44)==146);
 CHECK((rd(0xff0f)&2)==0);
 ciphergb_destroy(core);
 std::puts("DMG mode-2 STAT interrupt on entering VBlank: PASS");
}
