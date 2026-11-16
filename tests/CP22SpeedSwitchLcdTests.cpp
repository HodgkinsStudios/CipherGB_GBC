// CipherGB_GBC CP22 — original synthetic CPU STOP/LCD bus-lock regression.
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#define VERIFY(expr) do {if(!(expr)){std::fprintf(stderr,"CP22 STOP/LCD failure at line %d: %s\n",__LINE__,#expr);std::exit(1);}}while(0)
static void wr(CipherCore* c,uint16_t a,uint8_t v){ciphergbc_debug_write(c,a,v);}
static uint8_t rd(CipherCore* c,uint16_t a){return ciphergbc_debug_read(c,a);}
static CipherCore* setup(unsigned nop_count,bool speed_switch=true){
 std::vector<uint8_t> r(0x8000,0);r[0x143]=0xc0;
 if(speed_switch){r[0x100+nop_count]=0x10;r[0x101+nop_count]=0;}
 else r[0x100+nop_count]=0x18, r[0x101+nop_count]=0xfe;
 CipherCore* c=ciphergbc_create();VERIFY(c);
 VERIFY(ciphergbc_load_rom(c,r.data(),r.size())==0);
 wr(c,0xff40,0);
 // White BG 0, red OBJ 1. LCD off permits unrestricted VRAM/OAM access.
 wr(c,0xff68,0x00);wr(c,0xff69,0xff);
 wr(c,0xff68,0x01);wr(c,0xff69,0x7f);
 wr(c,0xff6a,0x02);wr(c,0xff6b,0x1f);
 wr(c,0xff6a,0x03);wr(c,0xff6b,0x00);
 for(unsigned row=0;row<8;row++){
  wr(c,uint16_t(0x8010+row*2),0xff);wr(c,uint16_t(0x8011+row*2),0);
 }
 // Late OAM index 30 means mode-2 scan hasn't reached it at line 1 dot 24.
 wr(c,uint16_t(0xfe00+30*4),17);
 wr(c,uint16_t(0xfe01+30*4),28);
 wr(c,uint16_t(0xfe02+30*4),1);
 wr(c,uint16_t(0xfe03+30*4),0);
 wr(c,0xff40,0x93);
 if(speed_switch)wr(c,0xff4d,1);
 return c;
}
int main(){
 // 75 NOPs: STOP begins at physical dot 300, during mode 0/HBlank.
 auto* frozen=setup(75);
 auto* normal=setup(75,false);
 ciphergbc_run_cycles(frozen,1300);
 ciphergbc_run_cycles(normal,1300);
 VERIFY((rd(frozen,0xff4d)&0x80)!=0);
 VERIFY(ciphergbc_framebuffer(frozen)[160+50]==0xff000000u);
 VERIFY(ciphergbc_framebuffer(normal)[160+50]==0xffffffffu);
 // CPU clock suspension must expire; later lines use VRAM normally.
 ciphergbc_run_cycles(frozen,10000);
 VERIFY(ciphergbc_framebuffer(frozen)[20*160+50]==0xffffffffu);
 ciphergbc_destroy(frozen);ciphergbc_destroy(normal);
 // 120 NOPs: STOP begins in mode 2 on the next line. BG fetch
 // survives but unread OAM entries must be hidden for the pause.
 frozen=setup(120);normal=setup(120,false);
 ciphergbc_run_cycles(frozen,1000);
 ciphergbc_run_cycles(normal,1000);
 VERIFY(ciphergbc_framebuffer(frozen)[160+20]==0xffffffffu);
 VERIFY(ciphergbc_framebuffer(normal)[160+20]==0xffff0000u);
 ciphergbc_destroy(frozen);ciphergbc_destroy(normal);
 std::puts("CP22 speed-switch PPU bus locks: PASS");
}
