// CipherGB_GBC CP13 — synthetic, distributable CGB hardware verification.
#include "cipher_gbc_core_api.h"
#include <array>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
static void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static std::vector<uint8_t> cart(uint8_t mode=0xc0){
 std::vector<uint8_t> rom(32768,0);
 rom[0x143]=mode;rom[0x147]=0;rom[0x148]=0;
 rom[0x100]=0x00;rom[0x101]=0x18;rom[0x102]=0xfd;
 return rom;
}
static void poke(CipherCore* p,uint16_t a,uint8_t b){ciphergbc_debug_write(p,a,b);}
static uint8_t peek(CipherCore* p,uint16_t a){return ciphergbc_debug_read(p,a);}
int main(){
 require(ciphergbc_api_version()==ciphergb_api_version(),"ABI version shared");
 CipherCore* gbc=ciphergbc_create();require(gbc!=nullptr,"GBC creation");
 auto r=cart();
 CipherCore* gb=ciphergb_create();require(gb!=nullptr,"GB creation");
 require(ciphergb_load_rom(gb,r.data(),r.size())==-3,"GB must reject CGB-exclusive ROM");
 ciphergb_destroy(gb);
 require(ciphergbc_load_rom(gbc,r.data(),r.size())==0,"GBC accepts exclusive ROM");
 // Independent VRAM banks; bank register returns high bits as ones.
 poke(gbc,0xff4f,0);poke(gbc,0x8000,0x12);
 poke(gbc,0xff4f,1);poke(gbc,0x8000,0x34);
 require(peek(gbc,0xff4f)==0xff && peek(gbc,0x8000)==0x34,"VBK select bank 1");
 poke(gbc,0xff4f,0);require(peek(gbc,0x8000)==0x12,"VRAM bank 0 retained");
 // WRAM bank register 0 must alias bank 1, banks 2-7 independent.
 poke(gbc,0xd000,0x66);poke(gbc,0xff70,2);poke(gbc,0xd000,0x77);
 require(peek(gbc,0xd000)==0x77 && peek(gbc,0xf000)==0x77,"bank 2 echo mirroring");
 poke(gbc,0xff70,0);require(peek(gbc,0xd000)==0x66,"bank zero aliases bank one");
 poke(gbc,0xff70,7);poke(gbc,0xd000,0x99);poke(gbc,0xff70,2);
 require(peek(gbc,0xd000)==0x77,"WRAM banks isolated");
 // Color palette RAM indexed write/read with hardware auto-increment.
 poke(gbc,0xff68,0x80);poke(gbc,0xff69,0x1f);poke(gbc,0xff69,0x00);
 require(peek(gbc,0xff68)==0xc2,"BGPI autoincrement");
 poke(gbc,0xff68,0);require(peek(gbc,0xff69)==0x1f,"BGP palette RAM byte zero");
 poke(gbc,0xff6a,0x80);poke(gbc,0xff6b,0xe0);poke(gbc,0xff6b,0x03);
 poke(gbc,0xff6a,0);require(peek(gbc,0xff6b)==0xe0,"OBJ palette storage");
 // General-purpose VRAM DMA must transfer 16 bytes and finish.
 for(unsigned i=0;i<32;i++)poke(gbc,uint16_t(0xc000+i),uint8_t(i+50));
 poke(gbc,0xff4f,1);
 poke(gbc,0xff51,0xc0);poke(gbc,0xff52,0);poke(gbc,0xff53,0);poke(gbc,0xff54,0);
 poke(gbc,0xff55,0);
 require(peek(gbc,0xff55)==0,"general DMA begins with one block pending");
 ciphergbc_run_cycles(gbc,48);
 require(peek(gbc,0xff55)==0xff,"general DMA completed after eight LCD dots");
 require(peek(gbc,0x8000)==50 && peek(gbc,0x800f)==65,"general DMA copied into selected VRAM bank");
 // HBlank VRAM DMA: 2 blocks, not all bytes at the initial FF55 write.
 // Explicit LCD restart establishes the visible-line phase under test.
 poke(gbc,0xff40,0);poke(gbc,0xff40,0x91);
 poke(gbc,0xff51,0xc0);poke(gbc,0xff52,0);poke(gbc,0xff53,0);poke(gbc,0xff54,0x20);
 poke(gbc,0xff55,0x81);
 require(peek(gbc,0xff55)==1 && peek(gbc,0x8020)==0,"HDMA waits for HBlank");
 ciphergbc_run_cycles(gbc,1000);
 require(peek(gbc,0xff55)==0xff && peek(gbc,0x8020)==50 && peek(gbc,0x803f)==81,"HBlank transfer two blocks");
 // CGB can also run ordinary DMG cartridges in compatibility mode.
 auto dmg=cart(0x00);require(ciphergbc_load_rom(gbc,dmg.data(),dmg.size())==0,"CGB compatibility accepts GB ROM");
 require(peek(gbc,0xff4f)==0xff && peek(gbc,0xff70)==0xff,"DMG compatibility locks CGB banking registers");
 // SRAM survives a swap between the independent ABIs for GB-mode carts.
 auto battery=cart(0);
 battery[0x147]=0x03;battery[0x149]=0x02;
 CipherCore* gb_saved=ciphergb_create();
 require(ciphergb_load_rom(gb_saved,battery.data(),battery.size())==0,"GB SRAM cart");
 ciphergb_debug_write(gb_saved,0x0000,0x0a);
 ciphergb_debug_write(gb_saved,0xa000,0x5d);
 const size_t save_size=ciphergb_battery_size(gb_saved);
 require(save_size==8192,"SRAM save size");
 std::vector<uint8_t> saved(save_size);
 require(ciphergb_export_battery(gb_saved,saved.data(),saved.size())==0,"GB SRAM export");
 require(ciphergbc_load_rom(gbc,battery.data(),battery.size())==0,"GBC compatibility SRAM cart");
 require(ciphergbc_import_battery(gbc,saved.data(),saved.size())==0,"GBC SRAM import");
 poke(gbc,0x0000,0x0a);
 require(peek(gbc,0xa000)==0x5d,"GB to GBC SRAM preserved");
 ciphergb_destroy(gb_saved);
 require(ciphergbc_load_rom(gbc,r.data(),r.size())==0,"GBC reload");
 // KEY1 preparation + STOP toggles speed in true color mode.
 r[0x100]=0x3e;r[0x101]=0x01;r[0x102]=0xe0;r[0x103]=0x4d;
 r[0x104]=0x10;r[0x105]=0x00;r[0x106]=0x18;r[0x107]=0xfe;
 require(ciphergbc_load_rom(gbc,r.data(),r.size())==0,"speed switch ROM");
 ciphergbc_run_cycles(gbc,64);
 require((peek(gbc,0xff4d)&0x81)==0x80,"STOP changes to double speed and clears prepare");
 CipherCpuRegisters cpu{};require(ciphergbc_debug_cpu(gbc,&cpu)==0 && !cpu.halted,"CPU survives speed switch");
 ciphergbc_run_frame(gbc);require(ciphergbc_frame_count(gbc)>0,"GBC frame runs after speed switch");
 // Standalone boot ROM accepts compact and mapped CGB variants (no BIOS bytes bundled).
 std::vector<uint8_t> boot(2048,0);require(ciphergbc_set_boot_rom(gbc,boot.data(),boot.size())==0,"compact CGB BIOS accepted");
 boot.resize(2304);require(ciphergbc_set_boot_rom(gbc,boot.data(),boot.size())==0,"address-mapped CGB BIOS accepted");
 require(ciphergbc_set_boot_rom(gbc,nullptr,0)==0,"GBC boot ROM removal");
 ciphergbc_destroy(gbc);
 std::puts("CGB initial hardware: PASS");
}
