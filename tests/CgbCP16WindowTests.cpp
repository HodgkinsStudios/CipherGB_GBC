// CP16 WIP: CGB window Y-condition is latched on LY == WY; resets when
// LCDC.5 goes 1->0. Synthetic public-domain diagnostics.
#include "cipher_gbc_core_api.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
static void ok(bool v,const char* m){if(!v){std::fprintf(stderr,"CP16 window FAIL: %s\n",m);std::exit(1);}}
static void set(CipherCore* c,int a,int v){ciphergbc_debug_write(c,uint16_t(a),uint8_t(v));}
int main(){
 std::vector<uint8_t> r(32768);r[0x143]=0xc0;
 r[0x100]=0x00;r[0x101]=0x18;r[0x102]=0xfd;
 CipherCore* c=ciphergbc_create();ok(c!=nullptr,"create");
 ok(ciphergbc_load_rom(c,r.data(),r.size())==0,"load");
 set(c,0xff40,0);set(c,0xff4f,0);
 // Solid BG color 0 (red), window color 1 (blue).
 for(int i=0;i<32;i++){set(c,0x9800+i,0);set(c,0x9c00+i,1);}
 for(int y=0;y<8;y++){set(c,0x8010+y*2,0xff);set(c,0x8011+y*2,0);}
 set(c,0xff68,0x80);set(c,0xff69,0x1f);set(c,0xff69,0);
 set(c,0xff68,0x82);set(c,0xff69,0);set(c,0xff69,0x7c);
 set(c,0xff4a,100);set(c,0xff4b,7);set(c,0xff40,0xf1);
 ciphergbc_run_cycles(c,456*11);
 // WY was not equal to LY at the start of any line. Rewriting WY to a
 // past line must not enable the window merely because LY > WY.
 set(c,0xff4a,2);
 ciphergbc_run_cycles(c,456);
 const uint32_t* px=ciphergbc_framebuffer(c);
 ok(px[11*160]==0xffff0000u,"past-WY rewrite did not spuriously show window");
 // Matching WY to the upcoming scanline latches the Y condition.
 set(c,0xff4a,13);
 ciphergbc_run_cycles(c,756);
 px=ciphergbc_framebuffer(c);
 ok(px[13*160]==0xff0000ffu,"LY==WY enabled window on subsequent line");
 // CGB LCDC.5 disable clears that trigger. Reenable without LY==WY
 // must not resume the window until a fresh match occurs.
 set(c,0xff40,0xd1);set(c,0xff40,0xf1);
 ciphergbc_run_cycles(c,456);
 px=ciphergbc_framebuffer(c);
 ok(px[14*160]==0xffff0000u,"CGB window disable resets Y condition");
 ciphergbc_destroy(c);
 std::puts("CP16 GBC latched WY trigger: PASS");
}
