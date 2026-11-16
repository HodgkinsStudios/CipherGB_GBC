// HodgkinsStudios CipherGB_GBC — CP28: DMG mode 2 selects X/Y/OAM index;
// tile index + attributes are used when the selected OBJ reaches mode-3 fetch.
// Debug-only OAM mutation below emulates bus changes (e.g. DMA); a real CPU
// cannot write OAM directly during modes 2/3.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#define REQUIRE(x) do{if(!(x)){std::fprintf(stderr,"CP28 OBJ fetch line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
namespace {
constexpr uint32_t kBg=0xffe0f8d0u, kCol1=0xff88c070u, kCol3=0xff081820u;
void wr(CipherCore*c,int a,int v){ciphergb_debug_write(c,uint16_t(a),uint8_t(v));}
CipherCore* make(bool two){
 std::array<uint8_t,32768> rom{};auto*c=ciphergb_create();REQUIRE(c);
 REQUIRE(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 wr(c,0xff40,0);wr(c,0xff47,0xe4);wr(c,0xff48,0xe4);
 // tile #1: color 1 at x=0..3; tile #2: color 3 at x=4..7.
 wr(c,0x8010,0xf0);wr(c,0x8011,0);
 wr(c,0x8020,0x0f);wr(c,0x8021,0x0f);
 wr(c,0xfe00,16);wr(c,0xfe01,8);wr(c,0xfe02,1);wr(c,0xfe03,0);
 if(two){wr(c,0xfe04,16);wr(c,0xfe05,48);wr(c,0xfe06,1);wr(c,0xfe07,0);}
 wr(c,0xff40,0x93);
 return c;
}
void after_oam_scan(){
 auto*c=make(false);ciphergb_run_cycles(c,80);
 // Change raw OAM X/Y and tile/attribute after mode-2 selection.
 wr(c,0xfe00,80);wr(c,0xfe01,88);
 wr(c,0xfe02,2);wr(c,0xfe03,0x20); // X flip
 ciphergb_run_cycles(c,376);
 const auto* pixels=ciphergb_framebuffer(c);REQUIRE(pixels);
 REQUIRE(pixels[0]==kCol3);REQUIRE(pixels[3]==kCol3);
 REQUIRE(pixels[4]==kBg);REQUIRE(pixels[40]==kBg);
 ciphergb_destroy(c);
}
void after_early_fetch(){
 auto*c=make(false);ciphergb_run_cycles(c,112);
 // The early OBJ has already finished fetching its tile row.
 wr(c,0xfe02,2);wr(c,0xfe03,0x20);
 ciphergb_run_cycles(c,344);
 const auto* pixels=ciphergb_framebuffer(c);REQUIRE(pixels);
 REQUIRE(pixels[0]==kCol1);REQUIRE(pixels[3]==kCol1);
 REQUIRE(pixels[4]==kBg);
 ciphergb_destroy(c);
}
void separately_fetched(){
 auto*c=make(true);ciphergb_run_cycles(c,112);
 // First OBJ has finished; second at X=40 has not started fetching.
 wr(c,0xfe02,2);wr(c,0xfe03,0x20);
 wr(c,0xfe06,2);wr(c,0xfe07,0x20);
 wr(c,0xfe05,100); // late mutation does not alter X selected in mode 2
 ciphergb_run_cycles(c,344);
 const auto* pixels=ciphergb_framebuffer(c);REQUIRE(pixels);
 REQUIRE(pixels[0]==kCol1);REQUIRE(pixels[3]==kCol1);
 REQUIRE(pixels[40]==kCol3);REQUIRE(pixels[43]==kCol3);
 REQUIRE(pixels[44]==kBg);REQUIRE(pixels[92]==kBg);
 ciphergb_destroy(c);
}
}
int main(){after_oam_scan();after_early_fetch();separately_fetched();
 std::puts("CP28 DMG mode2 OAM selection / mode3 OBJ tile+attribute phase: PASS");}
