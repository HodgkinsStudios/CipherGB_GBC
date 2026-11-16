// DMG CH3 sample-buffer/fetch phase: the first nibble is skipped after
// trigger; the previous sample is held until the first oscillator tick.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"CP31 wave latch line %d: %s\n",__LINE__,#v);std::exit(1);}}while(0)
int main(){
 std::array<uint8_t,32768> rom{};CipherCore* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(c,a,v);};
 wr(0xff26,0x00);wr(0xff26,0x80);
 wr(0xff24,0x77);wr(0xff25,0x44); // Route CH3 to both analog sides.
 wr(0xff30,0x8f); // First nibble 8, second nibble 15.
 wr(0xff1a,0x80);wr(0xff1c,0x20); // Wave DAC + full output level.
 wr(0xff1d,0x00);wr(0xff1e,0x80); // Trigger at period 4096 T-cycles.
 ciphergb_run_cycles(c,128);
 int16_t first=0;
 CHECK(ciphergb_audio_read(c,&first,1)==1);
 CHECK(first<0); // Power-on sample latch is digital zero.
 ciphergb_run_cycles(c,4096);
 const size_t n=ciphergb_audio_available(c);
 CHECK(n>0 && n<64);
 std::array<int16_t,64> samples{};
 CHECK(ciphergb_audio_read(c,samples.data(),n)==n);
 CHECK(samples[n-1]>0); // First wave read is the LOW nibble of byte 0.
 ciphergb_destroy(c);
 std::puts("DMG wave channel buffered sample, first nibble skipped: PASS");
}
