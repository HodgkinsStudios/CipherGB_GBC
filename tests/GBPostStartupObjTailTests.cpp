// HodgkinsStudios CipherGB_GBC: synthetic ROM regression for post-LCD-enable
// DMG OBJ-to-HBlank edge. No external game or test-ROM bytecode is included.
// The independent GBMicrotest sprite4_0_a ROM establishes the measured
// steady-state 4-OBJ / STAT-read phase; these synthesized CPU accesses also
// exercise SCX fine-scroll variations and first-line preservation.
#include "cipher_core_api.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#define CHECK(x) do { if(!(x)) {std::fprintf(stderr,"DMG steady OBJ / HBlank line %d: %s\n",__LINE__,#x);std::exit(1);} }while(0)

static unsigned stat_sample_after_nops(unsigned n, unsigned scx) {
 std::array<uint8_t,32768> rom{};
 // Explicitly timed CPU-side FF41 read; it samples during T3 of the
 // LDH A,($41) read M-cycle and stores the sampled value into FF80.
 // No emulator-internal debug register snapshots or trace hooks required.
 const size_t offset=0x100+n;
 rom[offset]=0xf0;rom[offset+1]=0x41;  // LDH A,($41)
 rom[offset+2]=0xe0;rom[offset+3]=0x80;// LDH ($80),A
 rom[offset+4]=0x18;rom[offset+5]=0xfe;// JR -2
 CipherCore* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t address,uint8_t value){ciphergb_debug_write(core,address,value);};
 wr(0xff40,0);wr(0xff43,uint8_t(scx));
 for(unsigned i=0;i<4;i++){
  uint16_t a=uint16_t(0xfe00+4*i);
  wr(a,16); wr(a+1,uint8_t(8+8*i)); wr(a+2,1); wr(a+3,0);
 }
 wr(0xff40,0x93);
 ciphergb_run_cycles(core,uint32_t(n*4+16));
 const uint8_t sampled=ciphergb_debug_read(core,0xff80);
 CHECK(ciphergb_debug_read(core,0xff44)==1); // steady-state second LCD line
 ciphergb_destroy(core);
 return sampled;
}

int main() {
 // The first scanline after LCD enable has a distinct initialization
 // phase, already covered by GB sprite timing / BG FIFO tests.
 // A CPU FF41 read at the edge must see mode 3 on the regular line,
 // then mode 0 after the following NOP, not one T-clock prematurely.
 CHECK(stat_sample_after_nops(185,0)==0x83);
 CHECK(stat_sample_after_nops(186,0)==0x80);
 CHECK(stat_sample_after_nops(183,3)==0x83);
 CHECK(stat_sample_after_nops(184,3)==0x80);
 CHECK(stat_sample_after_nops(182,7)==0x83);
 CHECK(stat_sample_after_nops(183,7)==0x80);
 CHECK(stat_sample_after_nops(185,8)==0x83);
 CHECK(stat_sample_after_nops(186,8)==0x80);
 std::puts("DMG steady-state OBJ/HBlank STAT sampling: PASS");
}
