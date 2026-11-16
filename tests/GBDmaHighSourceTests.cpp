// Original DMG DMA source decode: FE00/FF00 select DE00/DF00 on the
// DMA bus, not OAM and CPU I/O. GB-only synthetic timing regression.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"CP31 DMG DMA source line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
int main(){
 std::array<uint8_t,32768> rom{};
 CipherCore* core=ciphergb_create(); CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(core,a);};
 wr(0xff40,0); // Avoid LCD-driven OAM lock during the DMA check.
 for(int i=0;i<160;i++){
  wr(uint16_t(0xde00+i),uint8_t(i^0x5a));
  wr(uint16_t(0xdf00+i),uint8_t(i^0xa6));
  wr(uint16_t(0xfe00+i),0);
 }
 wr(0xff46,0xfe);ciphergb_run_cycles(core,660);
 for(int i=0;i<160;i++)CHECK(rd(uint16_t(0xfe00+i))==uint8_t(i^0x5a));
 wr(0xff46,0xff);ciphergb_run_cycles(core,660);
 for(int i=0;i<160;i++)CHECK(rd(uint16_t(0xfe00+i))==uint8_t(i^0xa6));
 ciphergb_destroy(core);
 std::puts("DMG DMA FE/FF source work-RAM echo: PASS");
}
