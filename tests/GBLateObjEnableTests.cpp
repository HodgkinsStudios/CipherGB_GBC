// HodgkinsStudios CipherGB_GBC — CP28 DMG mode-2 OAM search while OBJ display is off.
// OAM search always scans and selects ten Y-matching sprites, independently of
// the LCDC OBJ rendering enable bit. Tests use synthetic tile data, not ROMs.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#define REQUIRE(x) do{if(!(x)){std::fprintf(stderr,"CP28 OAM scan line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
namespace {
constexpr uint32_t kLight=0xffe0f8d0u;
constexpr uint32_t kDark=0xff081820u;
void wr(CipherCore*c,int a,int v){ciphergb_debug_write(c,uint16_t(a),uint8_t(v));}
struct Outcome {uint32_t pixel=0;int hblank=-1;};
Outcome run(int initial_lcdc,bool enable_at_mode3,bool saturate_oam){
 std::array<uint8_t,32768> rom{};
 CipherCore*c=ciphergb_create();REQUIRE(c);
 REQUIRE(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 wr(c,0xff40,0);wr(c,0xff47,0xe4);wr(c,0xff48,0xe4);
 // A single opaque sprite uses palette color 3, whereas the BG is color 0.
 wr(c,0x8010,0xff);wr(c,0x8011,0xff);
 if(saturate_oam){
  // First ten sprites match Y but have fully off-right X. Sprite #11
  // must not enter the ten-entry OAM shortlist even if enabled at mode 3.
  for(int i=0;i<10;i++){wr(c,0xfe00+4*i,16);wr(c,0xfe01+4*i,168);wr(c,0xfe02+4*i,1);}
 }
 const int selected=saturate_oam?10:0;
 wr(c,0xfe00+4*selected,16);wr(c,0xfe01+4*selected,8);wr(c,0xfe02+4*selected,1);
 wr(c,0xff40,initial_lcdc);
 ciphergb_run_cycles(c,80);
 if(enable_at_mode3)wr(c,0xff40,initial_lcdc|2);
 int t=80;
 while(t<450){ciphergb_run_cycles(c,4);t+=4;
  if((ciphergb_debug_read(c,0xff41)&3)==0)break;
 }
 Outcome out{};out.hblank=t;out.pixel=ciphergb_framebuffer(c)[0];
 ciphergb_destroy(c);return out;
}
}
int main(){
 const auto always_on=run(0x93,false,false);
 const auto late_on=run(0x91,true,false);
 const auto always_off=run(0x91,false,false);
 REQUIRE(always_on.pixel==kDark);
 REQUIRE(always_off.pixel==kLight);
 REQUIRE(late_on.pixel==always_on.pixel);
 REQUIRE(late_on.hblank==always_on.hblank);
 const auto no_eleventh=run(0x91,true,true);
 REQUIRE(no_eleventh.pixel==kLight);
 REQUIRE(no_eleventh.hblank==always_off.hblank);
 std::puts("CP28 DMG OAM scan independent of OBJ enable and ten-sprite limit: PASS");
}
