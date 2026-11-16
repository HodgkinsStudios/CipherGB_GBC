// HodgkinsStudios CipherGB_GBC — CP27 original-DMG OBJ arbitration regression.
// Two sprites at the same X are fetched sequentially, not as one VRAM read
// at the end of their combined mode-3 stall. No commercial ROM is embedded.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(expr) do { if(!(expr)){std::fprintf(stderr,"CP27 DMG OBJ line %d: %s\n",__LINE__,#expr);std::exit(1);} }while(0)
namespace {
constexpr uint32_t SHADES[4]={0xffe0f8d0u,0xff88c070u,0xff346856u,0xff081820u};
CipherCore* make(){
 std::array<uint8_t,32768> rom{};
 CipherCore* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 ciphergb_debug_write(c,0xff40,0);
 ciphergb_debug_write(c,0xff47,0xe4);
 ciphergb_debug_write(c,0xff48,0xe4);
 return c;
}
void wr(CipherCore* c,int addr,int value){ciphergb_debug_write(c,uint16_t(addr),uint8_t(value));}
void sprite(CipherCore* c,int i,int screen_x,int tile){
 wr(c,0xfe00+4*i,16);wr(c,0xfe01+4*i+0,screen_x+8);
 wr(c,0xfe02+4*i,tile);wr(c,0xfe03+4*i,0);
}
void latching(int write_dot){
 CipherCore* c=make();
 wr(c,0x8010,0x0f);wr(c,0x8011,0x0f); // OBJ0 transparent first 4, color3 last4
 wr(c,0x8020,0xff);wr(c,0x8021,0);    // OBJ1 color1 initially
 sprite(c,0,0,1);sprite(c,1,0,2);
 wr(c,0xff40,0x93);ciphergb_run_cycles(c,unsigned(write_dot));
 // Mid-burst change: OBJ0 changes to color1, OBJ1 to color2.
 wr(c,0x8010,0xff);wr(c,0x8011,0);
 wr(c,0x8020,0);wr(c,0x8021,0xff);
 ciphergb_run_cycles(c,unsigned(456-write_dot));
 const uint32_t* pixels=ciphergb_framebuffer(c);CHECK(pixels);
 if(write_dot==104){
  // OBJ0's row was already latched; OBJ1's row is fetched later.
  for(int x=0;x<4;x++)CHECK(pixels[x]==SHADES[2]);
  for(int x=4;x<8;x++)CHECK(pixels[x]==SHADES[3]);
 } else if(write_dot==112){
  // Both rows had been fetched before these writes.
  for(int x=0;x<4;x++)CHECK(pixels[x]==SHADES[1]);
  for(int x=4;x<8;x++)CHECK(pixels[x]==SHADES[3]);
 }
 ciphergb_destroy(c);
}
void priority(){
 CipherCore* c=make();
 wr(c,0x8010,0xff);wr(c,0x8011,0);    // OBJ0 color1
 wr(c,0x8020,0xff);wr(c,0x8021,0xff); // OBJ1 color3
 sprite(c,0,12,1);sprite(c,1,8,2);
 wr(c,0xff40,0x93);ciphergb_run_cycles(c,456);
 auto* px=ciphergb_framebuffer(c);CHECK(px);
 // DMG compares X first, OAM order only for equal X.
 CHECK(px[8]==SHADES[3]);CHECK(px[12]==SHADES[3]);
 CHECK(px[15]==SHADES[3]);CHECK(px[16]==SHADES[1]);
 CHECK(px[19]==SHADES[1]);CHECK(px[20]==SHADES[0]);
 ciphergb_destroy(c);
}
}
int main(){latching(104);latching(112);priority();
 std::puts("CP27 DMG per-OBJ tile-row latch and overlapping X-priority: PASS");}
