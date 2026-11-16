// CipherGB_GBC — original Game Boy staged BG/window tile fetch regressions.
#include "cipher_core_api.h"
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if(!(x)) {std::fprintf(stderr,"GB BG FIFO line %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)

static CipherCore* make(){
 static std::array<uint8_t,32768> rom{}; // free-running NOPs
 auto* c=ciphergb_create();CHECK(c);CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 ciphergb_debug_write(c,0xff40,0);ciphergb_debug_write(c,0xff47,0xe4);
 return c;
}
static void wr(CipherCore* c,uint16_t a,uint8_t v){ciphergb_debug_write(c,a,v);}
static void tick(CipherCore* c,uint32_t n){ciphergb_run_cycles(c,n);}
static const uint32_t* pixels(CipherCore* c){const auto* p=ciphergb_framebuffer(c);CHECK(p);return p;}
static void tile_latching(){
 auto* c=make();
 wr(c,0x9800,1);wr(c,0x9801,1);
 wr(c,0x8010,0xff);wr(c,0x8011,0xff); // dark tile row
 wr(c,0xff40,0x91);
 tick(c,96);
 wr(c,0x8010,0);wr(c,0x8011,0); // later VRAM write within row
 tick(c,360);
 const auto* p=pixels(c);
 // Both bitplanes were fetched before the post-fetch write: tile 0 retains
 // its full eight dark pixels. Later tiles are allowed to sample new VRAM.
 for(int i=1;i<8;i++)CHECK(p[i]==p[0]);
 CHECK(p[0]!=p[12]);
 ciphergb_destroy(c);
}
static void fine_scroll(){
 auto* c=make();
 wr(c,0x9800,1);wr(c,0x9801,0);
 wr(c,0x8010,0xff);wr(c,0x8011,0xff);
 wr(c,0xff43,3);wr(c,0xff40,0x91);
 tick(c,456);
 const auto* p=pixels(c);
 for(int x=0;x<5;x++)CHECK(p[x]==p[0]);
 for(int x=5;x<12;x++)CHECK(p[x]==p[5]);
 CHECK(p[0]!=p[5]);
 ciphergb_destroy(c);
}
static void window_restart(int wx,int visible_x){
 auto* c=make();
 wr(c,0xff4a,0);wr(c,0xff4b,uint8_t(wx));
 wr(c,0x9c00,2);wr(c,0x9c01,2);wr(c,0x9c0a,2);
 wr(c,0x8020,0xff);wr(c,0x8021,0xff);
 wr(c,0xff40,0xf1); // window on; separate map at $9C00
 tick(c,456);
 const auto* p=pixels(c);
 CHECK(p[visible_x]!=p[std::max(0,visible_x-1)] || visible_x==0);
 if(visible_x==0)CHECK(p[0]==p[7]);
 else CHECK(p[visible_x]==p[visible_x+7]);
 ciphergb_destroy(c);
}
int main(){tile_latching();fine_scroll();window_restart(7,0);window_restart(87,80);
 std::puts("GB staged background/window FIFO, fine scroll, tile latch: PASS");}
