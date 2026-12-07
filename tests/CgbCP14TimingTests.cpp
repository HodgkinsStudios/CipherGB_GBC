// CipherGB_GBC CP14 — deterministic and distributable color-hardware regression tests.
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
static void check(bool b,const char* msg){if(!b){std::fprintf(stderr,"CP14 GBC FAIL: %s\n",msg);std::exit(1);}}
static std::vector<uint8_t> rom(){
 std::vector<uint8_t> r(32768);
 r[0x143]=0xc0;
 r[0x100]=0x00; r[0x101]=0x18; r[0x102]=0xfd;
 return r;
}
static uint8_t get(CipherCore* p,uint16_t a){return ciphergbc_debug_read(p,a);}
static void set(CipherCore* p,uint16_t a,uint8_t v){ciphergbc_debug_write(p,a,v);}
int main(){
 auto r=rom();CipherCore* c=ciphergbc_create();check(c!=nullptr,"core creation");
 check(ciphergbc_load_rom(c,r.data(),r.size())==0,"CGB ROM load");
 // Fast internal serial shifts 8 bits at 16 T-cycles per bit.
 set(c,0xff01,0xa5);set(c,0xff02,0x83);
 check(get(c,0xff02)==0xff,"fast clock selectable and visible in SC.1");
 ciphergbc_run_cycles(c,80);
 check((get(c,0xff02)&0x80)!=0,"fast serial still in progress after five bits");
 check(get(c,0xff01)==0xbf,"SB exposes the five shifted bits during transfer");
 ciphergbc_run_cycles(c,64);
 check((get(c,0xff02)&0x80)==0 && get(c,0xff01)==0xff,"fast serial completes and receives open-bus bits");
 check((get(c,0xff0f)&8)!=0,"fast serial requests interrupt");
 check(ciphergbc_load_rom(c,r.data(),r.size())==0,"reset via load");
 set(c,0xff01,0xa5);set(c,0xff02,0x81);
 ciphergbc_run_cycles(c,144);
 check((get(c,0xff02)&0x80)!=0,"normal serial does not finish at fast-clock time");
 // The CGB link port exposes the live shift register on external edges too.
 check(ciphergbc_load_rom(c,r.data(),r.size())==0,"reset for external serial");
 set(c,0xff01,0xa0);set(c,0xff02,0x80);
 check(ciphergbc_serial_external_edge(c,1)==1 && get(c,0xff01)==0x41,"external bit shifts live SB");
 set(c,0xff01,0x80);
 check(ciphergbc_serial_data_out(c)==1,"write to active SB updates output");
 check(ciphergbc_serial_external_edge(c,0)==1 && get(c,0xff01)==0,"active SB write affects next bit");
 // CGB OAM DMA follows CPU clocks, not PPU clocks when double-speed is on.
 check(ciphergbc_load_rom(c,r.data(),r.size())==0,"load before speed tests");
 for(unsigned i=0;i<160;i++)set(c,uint16_t(0xc000+i),uint8_t(i+3));
 set(c,0xff46,0xc0);
 ciphergbc_run_cycles(c,352);
 check(get(c,0xfe00)==3 && get(c,0xfe9f)!=162,"normal speed OAM DMA partially transferred");
 ciphergbc_run_cycles(c,360);
 check(get(c,0xfe9f)==162,"normal speed OAM DMA completed");
 // The CGB source decoder rejects all E0-FF pages. They still select
 // the cartridge bus, so isolate the open-bus transfer from CPU writes
 // or blocked opcode fetches by executing a loop in HRAM.
 auto high_source_rom=rom();high_source_rom[0x100]=0xc3;high_source_rom[0x101]=0x80;high_source_rom[0x102]=0xff;
 check(ciphergbc_load_rom(c,high_source_rom.data(),high_source_rom.size())==0,"load high source test");
 set(c,0xff40,0);set(c,0xff80,0x18);set(c,0xff81,0xfe);ciphergbc_run_cycles(c,32);
 for(unsigned page=0xe0;page<=0xff;page++){
  // Keep the CPU on the independent HRAM bus and seed a non-FF OAM image.
  set(c,0xfe00,0x55);set(c,0xfe9f,0x77);
  set(c,0xff46,uint8_t(page));ciphergbc_run_cycles(c,680);
  for(unsigned i=0;i<160;i++)check(get(c,uint16_t(0xfe00+i))==0xff,"invalid DMA source reads high");
 }
 // Switch to double speed using KEY1/STOP in an isolated ROM.
 r[0x100]=0x3e;r[0x101]=0x01;r[0x102]=0xe0;r[0x103]=0x4d;
 r[0x104]=0x10;r[0x105]=0x00;r[0x106]=0x18;r[0x107]=0xfe;
 check(ciphergbc_load_rom(c,r.data(),r.size())==0,"speed ROM load");
 // Establish line zero independently of the BIOS handoff phase.
 set(c,0xff40,0);set(c,0xff40,0x91);
 ciphergbc_run_cycles(c,48);
 check((get(c,0xff4d)&0x80)!=0,"double speed enabled");
 for(unsigned i=0;i<160;i++)set(c,uint16_t(0xc000+i),uint8_t(i+11));
 set(c,0xff46,0xc0);
 ciphergbc_run_cycles(c,352);
 check(get(c,0xfe00)==11 && get(c,0xfe9f)!=170,"double-speed OAM DMA partially transferred");
 ciphergbc_run_cycles(c,360);
 check(get(c,0xfe9f)==170,"double-speed OAM DMA completed after 640 CPU clocks");
 check(get(c,0xff44)<=2,"double-speed OAM transfer uses fewer LCD dots");
 // Abort HBlank waiting when LCD is disabled; finish blocks as general DMA.
 check(ciphergbc_load_rom(c,rom().data(),32768)==0,"reset for HDMA");
 for(unsigned i=0;i<48;i++)set(c,uint16_t(0xc000+i),uint8_t(i+0x20));
 set(c,0xff51,0xc0);set(c,0xff52,0);set(c,0xff53,0);set(c,0xff54,0);
 set(c,0xff55,0x82);
 check(get(c,0xff55)==2,"HDMA starts with three pending blocks");
 set(c,0xff40,0);
 ciphergbc_run_cycles(c,128);
 check(get(c,0xff55)==0xff,"LCD off completes pending HBlank blocks");
 check(get(c,0x8000)==0x20 && get(c,0x802f)==0x4f,"LCD-off DMA copied all bytes");
 // Pixel-level check: tile-map attributes select bank-1 tile data,
 // while BG palette RAM converts RGB555 values into displayed RGB.
 auto image_cart=rom();
 check(ciphergbc_load_rom(c,image_cart.data(),image_cart.size())==0,"rendering ROM load");
 set(c,0xff40,0); // configure while display is disabled
 set(c,0xff4f,0);set(c,0x9800,0); // BG tile zero
 set(c,0xff4f,1);set(c,0x9800,0x08); // tile data bank 1
 for(int y=0;y<8;y++){
  set(c,uint16_t(0x8000+y*2),0xff);
  set(c,uint16_t(0x8001+y*2),0xff);
 }
 set(c,0xff68,0x86); // BG color 3 = RGB555 blue
 set(c,0xff69,0x00);set(c,0xff69,0x7c);
 set(c,0xff4f,0);
 set(c,0xff40,0x91);
 ciphergbc_run_frame(c);
 const uint32_t* pixels=ciphergbc_framebuffer(c);
 check(pixels && pixels[0]==0xff0000ffu,"BG attribute bank-1 tile with CGB blue palette");
 // Change attribute to select bank-0 tile data, which is blank.
 set(c,0xff40,0);set(c,0xff4f,1);set(c,0x9800,0);
 set(c,0xff40,0x91);ciphergbc_run_frame(c);
 pixels=ciphergbc_framebuffer(c);
 check(pixels[0]!=0xff0000ffu,"BG bank-zero tile data is separate from bank one");
 ciphergbc_destroy(c);
 std::puts("CGB CP14 clock/DMA: PASS");
}
