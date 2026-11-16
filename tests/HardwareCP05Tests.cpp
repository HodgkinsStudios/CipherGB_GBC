// CipherGB CP05 — Created by Jacob Hodgkins
// DMG bus scheduling, RTC-only cartridges, PPU sprite priority and window gating.
#include "cipher_core_api.h"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"CP05 line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
static std::vector<uint8_t> make_rom(uint8_t kind=0,uint8_t ramsize=0){
 std::vector<uint8_t> rom(32768,0);rom[0x100]=0x76;
 rom[0x147]=kind;rom[0x149]=ramsize;return rom;
}
static void bus_dma_start(){
 auto rom=make_rom();
 // LD A,C0; LDH (FF46),A; HALT: DMA must not begin until LDH writes the register.
 rom[0x100]=0x3e;rom[0x101]=0xc0;rom[0x102]=0xe0;rom[0x103]=0x46;
 auto* c=ciphergb_create();CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 ciphergb_debug_write(c,0xff40,0);
 ciphergb_debug_write(c,0xc000,0x5a);
 ciphergb_run_cycles(c,20);
 CHECK(ciphergb_debug_read(c,0xfe00)==0);
 CHECK(ciphergb_debug_read(c,0xff46)==0xc0);
 ciphergb_run_cycles(c,4);
 CHECK(ciphergb_debug_read(c,0xfe00)==0); // 1-M-cycle startup after FF46 write
 ciphergb_run_cycles(c,8);
 CHECK(ciphergb_debug_read(c,0xfe00)==0x5a);
 ciphergb_destroy(c);
}
static void rtc_without_sram(){
 auto rom=make_rom(0x0f,0);auto* c=ciphergb_create();
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 CHECK(ciphergb_battery_size(c)==16);
 ciphergb_debug_write(c,0x0000,0x0a);ciphergb_debug_write(c,0x4000,8);
 ciphergb_debug_write(c,0xa000,48);
 CHECK(ciphergb_debug_read(c,0xa000)==48);
 ciphergb_debug_write(c,0x4000,9);ciphergb_debug_write(c,0xa000,29);
 CHECK(ciphergb_debug_read(c,0xa000)==29);
 std::vector<uint8_t> data(16);
 CHECK(ciphergb_export_battery(c,data.data(),data.size())==0);
 ciphergb_destroy(c);
 c=ciphergb_create();CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 CHECK(ciphergb_import_battery(c,data.data(),data.size())==0);
 ciphergb_debug_write(c,0,0x0a);ciphergb_debug_write(c,0x4000,8);
 CHECK(ciphergb_debug_read(c,0xa000)==48);
 ciphergb_destroy(c);
}
static void sprite_priority(){
 auto rom=make_rom();auto* c=ciphergb_create();
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 ciphergb_debug_write(c,0xff40,0);
 ciphergb_debug_write(c,0xff47,0xe4);ciphergb_debug_write(c,0xff48,0xe4);
 // Tile #1: BG color1. Tile #2: OBJ color2. Tile #3: OBJ color3.
 for(int row=0;row<8;row++){
  ciphergb_debug_write(c,uint16_t(0x8010+row*2),0xff);
  ciphergb_debug_write(c,uint16_t(0x8020+row*2+1),0xff);
  ciphergb_debug_write(c,uint16_t(0x8030+row*2),0xff);
  ciphergb_debug_write(c,uint16_t(0x8030+row*2+1),0xff);
 }
 ciphergb_debug_write(c,0x9800,1);ciphergb_debug_write(c,0x9801,1);
 ciphergb_debug_write(c,0xfe00,16);ciphergb_debug_write(c,0xfe01,16);
 ciphergb_debug_write(c,0xfe02,2);ciphergb_debug_write(c,0xfe03,0x80);
 ciphergb_debug_write(c,0xfe04,16);ciphergb_debug_write(c,0xfe05,16);
 ciphergb_debug_write(c,0xfe06,3);ciphergb_debug_write(c,0xfe07,0);
 ciphergb_debug_write(c,0xff40,0x93); // BG + OBJ + LCD
 ciphergb_run_cycles(c,320);
 auto* pixels=ciphergb_framebuffer(c);
 CHECK(pixels[8]==0xff88c070u); // top sprite is hidden -> BG, not lower OBJ
 ciphergb_destroy(c);
}
static void window_requires_bg_enable(){
 auto rom=make_rom();auto* c=ciphergb_create();
 CHECK(ciphergb_load_rom(c,rom.data(),rom.size())==0);
 ciphergb_debug_write(c,0xff40,0);
 ciphergb_debug_write(c,0xff47,0xe4);
 for(int row=0;row<8;row++){ciphergb_debug_write(c,uint16_t(0x8010+2*row),0xff);}
 ciphergb_debug_write(c,0x9800,1);
 ciphergb_debug_write(c,0xff4a,0);ciphergb_debug_write(c,0xff4b,7);
 ciphergb_debug_write(c,0xff40,0xb0); // LCD + window, BG master enable=0
 ciphergb_run_cycles(c,320);
 CHECK(ciphergb_framebuffer(c)[0]==0xffe0f8d0u);
 ciphergb_destroy(c);
}
int main(){bus_dma_start();rtc_without_sram();sprite_priority();window_requires_bg_enable();
 std::puts("CP05 DMG: machine-cycle DMA, RTC-only, sprite priority, window gating PASS");}
