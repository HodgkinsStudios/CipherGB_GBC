// CipherGB_GBC CP17: deterministic CPU timing and CGB FIFO regression tests.
// Synthetic test cartridges only, authored for this project.
#include "cipher_gbc_core_api.h"
#include "cipher_core_api.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
static void require(bool pass,const char* why){if(!pass){std::fprintf(stderr,"CP17 FAIL: %s\n",why);std::exit(1);}}
static std::vector<uint8_t> rom(bool cgb){
 std::vector<uint8_t> data(0x8000,0);
 data[0x143]=cgb?0xc0:0;
 data[0x100]=0x18;data[0x101]=0xfe;
 return data;
}
static void cpu_test(){
 auto r=rom(false);
 const unsigned char code[]={
  0x31,0x00,0xd0,  // LD SP,$D000 : 12 T
  0x21,0x00,0xc0,  // LD HL,$C000 : 12 T
  0x36,0x55,       // LD (HL),$55 : 12 T
  0xcb,0x46,       // BIT 0,(HL)  : 12 T
  0xcb,0x06,       // RLC (HL)    : 16 T
  0x7e,            // LD A,(HL)   : 8 T
  0x20,0x02,       // JR NZ,+2    : 12 T
  0xd3,0xd3,       // illegal bytes, must be jumped over
  0xfb,0x00,       // EI / NOP, pending IRQ activates after NOP
  0x00};
 for(size_t i=0;i<sizeof(code);i++)r[0x100+i]=code[i];
 CipherCore* c=ciphergb_create();require(c && ciphergb_load_rom(c,r.data(),r.size())==0,"load DMG CPU test");
 const uint16_t pc[]={0x103,0x106,0x108,0x10a,0x10c,0x10d,0x111,0x112,0x113};
 const unsigned duration[]={12,12,12,12,16,8,12,4,4};
 uint64_t elapsed=0;
 for(unsigned i=0;i<9;i++){
  ciphergb_run_cycles(c,duration[i]);elapsed+=duration[i];
  CipherCpuRegisters registers{};
  require(ciphergb_debug_cpu(c,&registers)==0,"CPU register API");
  require(registers.pc==pc[i] && registers.tcycles==elapsed,"CPU instruction boundary and T-cycle total");
 }
 CipherCpuRegisters out{};ciphergb_debug_cpu(c,&out);
 require(out.a==0xaa && ciphergb_debug_read(c,0xc000)==0xaa,"CB RLC (HL) and subsequent load");
 require(out.ime==1 && ciphergb_invalid_opcodes(c)==0,"delayed EI and skipped illegal opcodes");
 ciphergb_debug_write(c,0xffff,1);ciphergb_debug_write(c,0xff0f,1);
 ciphergb_run_cycles(c,20);
 ciphergb_debug_cpu(c,&out);
 require(out.pc==0x40 && out.sp==0xcffe && out.tcycles==elapsed+20,"20-clock interrupt acknowledge and stack push");
 require(ciphergb_debug_read(c,0xcffe)==0x13 && ciphergb_debug_read(c,0xcfff)==0x01,"interrupt stores return PC");
 ciphergb_destroy(c);
 // The CGB STOP speed switch resets DIV and can clock TIMA on the
 // selected divider input's falling edge. The old implementation lost it.
 auto cr=rom(true);cr[0x100]=0x10;cr[0x101]=0;
 CipherCore* cg=ciphergbc_create();
 require(cg && ciphergbc_load_rom(cg,cr.data(),cr.size())==0,"load CGB STOP test");
 ciphergbc_debug_write(cg,0xff05,5);
 ciphergbc_debug_write(cg,0xff07,4); // TAC: enabled, use DIV bit 9
 ciphergbc_debug_write(cg,0xff4d,1); // prepare speed switch
 ciphergbc_run_cycles(cg,4);
 require((ciphergbc_debug_read(cg,0xff4d)&0x81)==0x80,"CGB STOP toggles KEY1 speed");
 require(ciphergbc_debug_read(cg,0xff05)==6,"CGB STOP divider reset clocks TIMA falling edge");
 ciphergbc_destroy(cg);
}
static void color(CipherCore* c,int index,int red,int green,int blue){
 ciphergbc_debug_write(c,0xff68,uint8_t(0x80+index*2));
 uint16_t rgb=uint16_t((red&31)|((green&31)<<5)|((blue&31)<<10));
 ciphergbc_debug_write(c,0xff69,uint8_t(rgb));ciphergbc_debug_write(c,0xff69,uint8_t(rgb>>8));
}
static void vwrite(CipherCore* c,uint16_t a,uint8_t v){ciphergbc_debug_write(c,a,v);}
static void setup_tiles(CipherCore* c){
 vwrite(c,0xff40,0);vwrite(c,0xff4f,0);
 // Tile 0 is solid color 1, tile 1 solid color 2, tile 2 solid color 3.
 for(int row=0;row<8;row++){
  vwrite(c,uint16_t(0x8000+row*2),0xff);vwrite(c,uint16_t(0x8001+row*2),0);
  vwrite(c,uint16_t(0x8010+row*2),0);vwrite(c,uint16_t(0x8011+row*2),0xff);
  vwrite(c,uint16_t(0x8020+row*2),0xff);vwrite(c,uint16_t(0x8021+row*2),0xff);
 }
 for(int i=0;i<32;i++){
  vwrite(c,uint16_t(0x9800+i),uint8_t(i&1));
  vwrite(c,uint16_t(0x9c00+i),2);
 }
 color(c,0,31,31,31);color(c,1,31,0,0);color(c,2,0,0,31);color(c,3,0,31,0);
}
static void ppu_test(){
 auto r=rom(true);CipherCore* c=ciphergbc_create();
 require(c && ciphergbc_load_rom(c,r.data(),r.size())==0,"load CGB FIFO test");
 setup_tiles(c);vwrite(c,0xff43,3);vwrite(c,0xff40,0x91);
 ciphergbc_run_cycles(c,456);
 const uint32_t* pixels=ciphergbc_framebuffer(c);
 require(pixels[0]==0xffff0000u && pixels[4]==0xffff0000u,"BG FIFO handles sub-tile SCX discard");
 require(pixels[5]==0xff0000ffu && pixels[12]==0xff0000ffu,"BG fetch crosses a tile boundary");
 // Window starts at x=7 (WX=14), resets tile fetch and uses window tile map.
 require(ciphergbc_load_rom(c,r.data(),r.size())==0,"reload color ROM");
 setup_tiles(c);vwrite(c,0xff43,0);vwrite(c,0xff4a,0);vwrite(c,0xff4b,14);
 vwrite(c,0xff40,0xf1);
 ciphergbc_run_cycles(c,456);
 pixels=ciphergbc_framebuffer(c);
 require(pixels[0]==0xffff0000u && pixels[6]==0xffff0000u,"background preceding window remains intact");
 require(pixels[7]==0xff00ff00u && pixels[12]==0xff00ff00u,"WX window FIFO restart emits window pixels");
 // Sprite tile row is captured when it first reaches the OBJ fetch point.
 require(ciphergbc_load_rom(c,r.data(),r.size())==0,"reset CGB OBJ row test");
 vwrite(c,0xff40,0);vwrite(c,0xff4f,0);
 for(int y=0;y<8;y++){
  vwrite(c,uint16_t(0x8030+y*2),0xff);vwrite(c,uint16_t(0x8031+y*2),0);
 }
 vwrite(c,0xfe00,16);vwrite(c,0xfe01,28); // sprite at screen x=20, y=0
 vwrite(c,0xfe02,3);vwrite(c,0xfe03,0);
 vwrite(c,0xff6a,0x82);vwrite(c,0xff6b,0x1f);vwrite(c,0xff6b,0);
 vwrite(c,0xff6a,0x84);vwrite(c,0xff6b,0);vwrite(c,0xff6b,0x7c);
 vwrite(c,0xff40,0x93);
 ciphergbc_run_cycles(c,124);
 for(int y=0;y<8;y++){
  vwrite(c,uint16_t(0x8030+y*2),0);vwrite(c,uint16_t(0x8031+y*2),0xff);
 }
 ciphergbc_run_cycles(c,800);
 pixels=ciphergbc_framebuffer(c);
 require(pixels[20]==0xffff0000u && pixels[27]==0xffff0000u,
  "CGB OBJ row remains latched after VRAM edit");
 require(pixels[160+20]==0xff0000ffu,
  "next scanline fetch sees updated OBJ tile data");
 ciphergbc_destroy(c);
}
int main(){cpu_test();ppu_test();std::puts("CP17 CPU timing / GBC staged pixel FIFO: PASS");}
