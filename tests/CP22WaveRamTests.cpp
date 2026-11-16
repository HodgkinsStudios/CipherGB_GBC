// CipherGB_GBC CP22 — DMG active CH3 wave-RAM contention, CGB independent RAM.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"CP22 wave-RAM test failed at %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
int main(){
 std::vector<uint8_t> rom(32768,0);rom[0x143]=0x80;
 auto*dmg=ciphergb_create();auto*cgb=ciphergbc_create();CHECK(dmg&&cgb);
 CHECK(ciphergb_load_rom(dmg,rom.data(),rom.size())==0);
 CHECK(ciphergbc_load_rom(cgb,rom.data(),rom.size())==0);
 for(int i=0;i<16;++i){
  ciphergb_debug_write(dmg,0xff30+i,uint8_t(i+1));
  ciphergbc_debug_write(cgb,0xff30+i,uint8_t(i+1));
 }
 ciphergb_debug_write(dmg,0xff26,0x80);ciphergbc_debug_write(cgb,0xff26,0x80);
 ciphergb_debug_write(dmg,0xff1a,0x80);ciphergbc_debug_write(cgb,0xff1a,0x80);
 ciphergb_debug_write(dmg,0xff1d,0xf8);ciphergbc_debug_write(cgb,0xff1d,0xf8);
 ciphergb_debug_write(dmg,0xff1e,0x87);ciphergbc_debug_write(cgb,0xff1e,0x87);
 // Immediate access after trigger: DMG blocks it, CGB permits direct access.
 CHECK(ciphergb_debug_read(dmg,0xff30)==0xff);
 CHECK(ciphergbc_debug_read(cgb,0xff30)==1);
 ciphergb_debug_write(dmg,0xff31,0x6a);
 CHECK(ciphergb_debug_read(dmg,0xff31)==0xff);
 ciphergbc_debug_write(cgb,0xff31,0x6b);
 CHECK(ciphergbc_debug_read(cgb,0xff31)==0x6b);
 // Advance to a CH3 wave-byte fetch; the just-fetched byte is visible on
 // DMG even when the CPU addresses a different wave-RAM location.
 bool found=false;
 for(int t=0;t<150;++t){
  ciphergb_run_cycles(dmg,1);
  const auto v=ciphergb_debug_read(dmg,0xff3f);
  if(v!=0xff){found=true;break;}
 }
 CHECK(found);
 // DAC off makes DMG RAM fully accessible again; the prior blocked write
 // must have left the original value untouched.
 ciphergb_debug_write(dmg,0xff1a,0);
 CHECK(ciphergb_debug_read(dmg,0xff31)==2);
 ciphergb_debug_write(dmg,0xff31,0x44);
 CHECK(ciphergb_debug_read(dmg,0xff31)==0x44);
 ciphergb_destroy(dmg);ciphergbc_destroy(cgb);
 std::puts("CP22 DMG wave RAM contention and CGB direct access: PASS");
}
