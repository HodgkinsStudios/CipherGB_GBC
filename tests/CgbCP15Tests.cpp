// CipherGB_GBC CP15 — independently runnable GBC tile-fetch / HDMA timing tests.
// Synthetic ROMs only; no game or BIOS bytes are distributed.
#include "cipher_gbc_core_api.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
static void need(bool v,const char* why){if(!v){std::fprintf(stderr,"CP15: FAIL: %s\n",why);std::exit(1);}}
static std::vector<uint8_t> make_rom(){
 std::vector<uint8_t> r(0x8000);
 r[0x143]=0xc0;
 r[0x100]=0x00;r[0x101]=0x18;r[0x102]=0xfd;
 return r;
}
static uint8_t rd(CipherCore* c,uint16_t a){return ciphergbc_debug_read(c,a);}
static void wr(CipherCore* c,uint16_t a,uint8_t v){ciphergbc_debug_write(c,a,v);}
static void set_dma(CipherCore* c,uint16_t src,uint16_t dst,uint8_t len){
 wr(c,0xff51,uint8_t(src>>8));wr(c,0xff52,uint8_t(src));
 wr(c,0xff53,uint8_t(dst>>8));wr(c,0xff54,uint8_t(dst));
 wr(c,0xff55,len);
}
int main(){
 CipherCore* c=ciphergbc_create();need(c!=nullptr,"create color core");
 auto rom=make_rom();need(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"load synthetic ROM");
 // General DMA advances two bytes per four LCD dots, not instantaneously.
 for(int i=0;i<32;i++)wr(c,uint16_t(0xc000+i),uint8_t(0x30+i));
 wr(c,0xff40,0); // No PPU arbitration for a general transfer.
 set_dma(c,0xc000,0x8000,0);
 need(rd(c,0xff55)==0,"active general DMA still reports remaining block");
 need(rd(c,0x8000)!=0x30,"DMA does not instantly copy the first byte");
 CipherCpuRegisters pc_before{},pc_during{};
 need(ciphergbc_debug_cpu(c,&pc_before)==0,"read CPU");
 ciphergbc_run_cycles(c,12);
 need(rd(c,0x8000)==0x30 && rd(c,0x8005)==0x35,"first six bytes visible after twelve dots");
 need(rd(c,0x8006)!=0x36,"next two bytes not copied yet");
 need(ciphergbc_debug_cpu(c,&pc_during)==0 && pc_during.pc==pc_before.pc,"CPU held during DMA");
 ciphergbc_run_cycles(c,20);
 need(rd(c,0xff55)==0xff && rd(c,0x800f)==0x3f,"block finished after 32 normal-speed CPU clocks");
 // ACC010: the CPU remains held for the one-time GDMA command overhead.
 ciphergbc_run_cycles(c,4);
 need(ciphergbc_debug_cpu(c,&pc_during)==0 && pc_during.pc==pc_before.pc,"CPU held through GDMA command overhead");
 ciphergbc_run_cycles(c,4);
 need(ciphergbc_debug_cpu(c,&pc_during)==0 && pc_during.pc!=pc_before.pc,"CPU resumes after GDMA overhead");
 // The VRAM address bus masks the upper bits, but the internal DMA
 // destination counter stops only on full 16-bit rollover.
 for(const uint16_t dst : {uint16_t(0xdff0),uint16_t(0xfff0)}) {
  need(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"reset destination overflow test");
  wr(c,0xff40,0);
  for(unsigned i=0;i<32;i++)wr(c,uint16_t(0xc000+i),uint8_t(0x40+i));
  wr(c,0x8000,0x19);
  set_dma(c,0xc000,dst,1);ciphergbc_run_cycles(c,80);
  need(rd(c,0x9fff)==0x4f,"first block reaches end of physical VRAM");
  if(dst==0xdff0){
   need(rd(c,0x8000)==0x50 && rd(c,0xff55)==0xff,"physical VRAM wrap without counter overflow");
  }else{
   need(rd(c,0x8000)==0x19 && rd(c,0xff55)==0x80,"full counter overflow stops and retains remaining count");
  }
 }
 // VRAM DMA cannot read from either OAM or CPU-local HRAM.
 for(const uint16_t src : {uint16_t(0xfe00),uint16_t(0xff80)}) {
  need(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"reset invalid DMA source test");
  wr(c,0xff40,0);
  for(unsigned i=0;i<16;i++)wr(c,uint16_t(src+i),uint8_t(0x20+i));
  set_dma(c,src,0x8000,0);ciphergbc_run_cycles(c,40);
  for(unsigned i=0;i<16;i++)need(rd(c,uint16_t(0x8000+i))==0xff,"invalid source yields open bus, not CPU-local storage");
 }
 // HBlank VRAM DMA must transfer only one block per visible scanline.
 need(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"reset HBlank test");
 // Start the LCD at a known visible scanline for the HBlank timing test.
 wr(c,0xff40,0);wr(c,0xff40,0x91);
 for(int i=0;i<32;i++)wr(c,uint16_t(0xc000+i),uint8_t(0x60+i));
 set_dma(c,0xc000,0x8000,0x81);
 need(rd(c,0xff55)==1,"two blocks pending");
 ciphergbc_run_cycles(c,320);
 need(rd(c,0xff55)==0 && rd(c,0x800f)==0x6f,"first HBlank block completed");
 need(rd(c,0x8010)!=0x70,"second HBlank block not early");
 ciphergbc_run_cycles(c,450);
 need(rd(c,0xff55)==0xff && rd(c,0x801f)==0x7f,"second HBlank block next scanline");
 // CGB tile row latch: modifying a tile mid-render can only affect a
 // subsequent tile fetch.  The palette remains a separate output stage.
 need(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"reset tile test");
 wr(c,0xff40,0);
 wr(c,0xff4f,0);
 for(int i=0;i<32;i++)wr(c,uint16_t(0x9800+i),0);
 wr(c,0xff4f,1);
 for(int i=0;i<32;i++)wr(c,uint16_t(0x9800+i),8); // VRAM bank-1 tile attributes
 for(int y=0;y<8;y++){
  wr(c,uint16_t(0x8000+y*2),0xff); // color 1, low bit
  wr(c,uint16_t(0x8001+y*2),0x00);
 }
 wr(c,0xff68,0x82); // color 1 = RGB555 red (0x001f)
 wr(c,0xff69,0x1f);wr(c,0xff69,0);
 wr(c,0xff68,0x84); // color 2 = RGB555 blue (0x7c00)
 wr(c,0xff69,0);wr(c,0xff69,0x7c);
 wr(c,0xff4f,0);
 wr(c,0xff40,0x91);
 ciphergbc_run_cycles(c,96); // The FIFO can already contain pixels for the following tile.
 wr(c,0xff4f,1);
 for(int y=0;y<8;y++){
  wr(c,uint16_t(0x8000+y*2),0);
  wr(c,uint16_t(0x8001+y*2),0xff); // color 2 instead
 }
 wr(c,0xff4f,0);
 ciphergbc_run_cycles(c,300);
 const auto* pixels=ciphergbc_framebuffer(c);
 need(pixels && pixels[0]==0xffff0000u && pixels[7]==0xffff0000u,"old tile row pixels retained");
 need(pixels[16]==0xff0000ffu,"later tile fetch samples changed data");
 ciphergbc_destroy(c);
 std::puts("CP15 GBC DMA and tile fetch: PASS");
}
