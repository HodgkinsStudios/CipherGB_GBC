// Model-specific ROM execution while WRAM-to-OAM DMA owns a bus.
// Synthetic code only; tests a general hardware constraint, not a ROM title.
#ifdef CROSS_CGB
#include "cipher_gbc_core_api.h"
#define API(x) ciphergbc_##x
#else
#include "cipher_core_api.h"
#define API(x) ciphergb_##x
#endif
#include <array>
#include <cstdio>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"DMA CALL bus check line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 std::array<uint8_t,32768> rom{};
 rom[0x100]=0xc3;rom[0x101]=0x80;rom[0x102]=0xff; // JP HRAM
 rom[0x150]=0x06;rom[0x151]=0x42;rom[0x152]=0xc9; // LD B,$42 ; RET
 const uint8_t code[]={0x3e,0xc0,0xe0,0x46,0xcd,0x50,0x01,0x78,0xe0,0xe0,0x76};
 auto*c=API(create)();CHECK(c);CHECK(API(load_rom)(c,rom.data(),rom.size())==0);
 API(debug_write)(c,0xff40,0); // LCD off does not remove DMA contention.
 for(unsigned i=0;i<sizeof code;++i)API(debug_write)(c,0xff80+i,code[i]);
 API(run_cycles)(c,200); // DMA remains active for ~640 clocks.
#ifdef CROSS_CGB
 CHECK(API(debug_read)(c,0xffe0)==0x42); // Separate cartridge and WRAM buses.
#else
 CHECK(API(debug_read)(c,0xffe0)!=0x42); // Contended external cartridge fetch.
#endif
 API(destroy)(c);puts("Model-specific DMA CALL bus constraint PASS");
}
