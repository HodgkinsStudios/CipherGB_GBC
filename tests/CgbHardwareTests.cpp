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
 require(peek(gbc,0xff04)==0x1e && peek(gbc,0xff00)==0xff,"native CGB boot DIV and JOYP");
 require(peek(gbc,0xff68)==0xc8 && peek(gbc,0xff6a)==0xd0,"CGB boot palette indices");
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
 require(peek(gbc,0xff4f)==0xfe && peek(gbc,0xff70)==0xff,"DMG compatibility locks CGB banking registers");
 require(peek(gbc,0xff04)==0x26 && peek(gbc,0xff00)==0xff,"compatibility CGB boot DIV and JOYP");
 require(peek(gbc,0xff48)==0 && peek(gbc,0xff49)==0,"CGB boot OBJ palette registers");
 poke(gbc,0xff4f,1);require(peek(gbc,0xff4f)==0xfe,"compatibility VBK writes locked");
 poke(gbc,0xff72,0x56);poke(gbc,0xff73,0xab);poke(gbc,0xff74,0x34);
 require(peek(gbc,0xff72)==0x56 && peek(gbc,0xff73)==0xab && peek(gbc,0xff74)==0xff,"CGB physical scratch registers in compatibility mode");
 poke(gbc,0xff68,0x83);poke(gbc,0xff6a,0x12);
 require(peek(gbc,0xff68)==0xc3 && peek(gbc,0xff6a)==0x52 && peek(gbc,0xff69)==0xff && peek(gbc,0xff6b)==0xff,"palette index visible, data locked in compatibility mode");
 poke(gbc,0xff26,0);require(peek(gbc,0xff76)==0 && peek(gbc,0xff77)==0,"physical PCM registers visible in compatibility mode");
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
 // ACC001: CPU reads during VRAM-source OAM DMA must still reach WRAM,
 // cartridge ROM and IE. The active source bus remains contended.
 auto dma=cart();dma[0x100]=0xc3;dma[0x101]=0x80;dma[0x102]=0xff;dma[0x200]=0x5a;
 require(ciphergbc_load_rom(gbc,dma.data(),dma.size())==0,"DMA bus test ROM");
 poke(gbc,0xff40,0);poke(gbc,0xc000,0x69);poke(gbc,0x8000,0x12);poke(gbc,0xffff,0x15);
 const uint8_t program[]={0x3e,0x80,0xe0,0x46,0xfa,0x00,0xc0,0xe0,0xe0,0xfa,0x00,0x02,0xe0,0xe1,0xfa,0xff,0xff,0xe0,0xe2,0x18,0xfe};
 for(unsigned i=0;i<sizeof(program);++i)poke(gbc,uint16_t(0xff80+i),program[i]);
 ciphergbc_run_cycles(gbc,160);
 require(peek(gbc,0xffe0)==0x69 && peek(gbc,0xffe1)==0x5a && peek(gbc,0xffe2)==0x15,"VRAM-source DMA preserves WRAM, ROM and IE access");
 // ACC002: real CPU accesses on an occupied cartridge/VRAM/WRAM bus.
 // Constant source data makes the sample independent of transfer offset.
 for(const uint8_t source : {0x02,0x80,0xc0}){
  auto conflict=cart();conflict[0x100]=0xc3;conflict[0x101]=0x80;conflict[0x102]=0xff;
  for(unsigned i=0;i<160;++i)conflict[0x200+i]=0x65;
  conflict[0x4000]=0xab;
  require(ciphergbc_load_rom(gbc,conflict.data(),conflict.size())==0,"DMA conflict ROM");
  poke(gbc,0xff40,0);
  for(unsigned i=0;i<160;++i){poke(gbc,uint16_t(0x8000+i),0x65);poke(gbc,uint16_t(0xc000+i),0x65);}
  poke(gbc,0x9000,0xab);poke(gbc,0xd000,0xab);
  const uint8_t target=source==0x02?0x40:source==0x80?0x90:0xd0;
  const uint8_t code[]={0x3e,source,0xe0,0x46,0xfa,0x00,target,0xe0,0xe0,
     0x3e,0x55,0xea,0x00,target,0x3e,0x31,0xe0,0x06,0xf0,0x06,0xe0,0xe1,0x18,0xfe};
  for(unsigned i=0;i<sizeof(code);++i)poke(gbc,uint16_t(0xff80+i),code[i]);
  ciphergbc_run_cycles(gbc,800);
  require(peek(gbc,0xffe0)==(source==0x80?0:0x65),"CGB contended CPU read samples occupied bus");
  require(peek(gbc,uint16_t(target)<<8)==0xab,"CGB contended write does not reach CPU target");
  require(peek(gbc,0xffe1)==0x31 && peek(gbc,0xff06)==0x31,"CPU-local timer I/O during OAM DMA");
  unsigned changed=0;for(unsigned i=0;i<160;++i){const uint8_t val=peek(gbc,uint16_t(0xfe00+i));if(val!=0x65){++changed;require(val==(source==0x80?0:0x55),"CGB write conflict value");}}
  require(changed==(source==0xc0?0u:1u),"CGB DMA corrupts only one transfer byte on cart/VRAM, not WRAM");
 }
 // ACC003: cartridge-source DMA drives WRAM A12, while the CPU still
 // drives its low address bits; invalid high pages use the same bus.
 for(const uint8_t source : {0x02,0x7f,0x80,0xe0,0xf0,0xff}){
  auto banked=cart();banked[0x100]=0xc3;banked[0x101]=0x80;banked[0x102]=0xff;
  banked[0x4000]=0x5a;
  require(ciphergbc_load_rom(gbc,banked.data(),banked.size())==0,"DMA bank line ROM");
  poke(gbc,0xff40,0);poke(gbc,0xff70,2);
  poke(gbc,0xc123,0x19);poke(gbc,0xd123,0x72);poke(gbc,0x9000,0x6b);
  const uint8_t code[]={0x3e,source,0xe0,0x46,0xfa,0x23,0xc1,0xe0,0xe0,
    0xfa,0x23,0xf1,0xe0,0xe1,0x3e,0x4d,0xea,0x23,0xe1,
    0xfa,0x00,0x40,0xe0,0xe2,0xfa,0x00,0x90,0xe0,0xe3,0x18,0xfe};
  for(unsigned i=0;i<sizeof(code);++i)poke(gbc,uint16_t(0xff80+i),code[i]);
  ciphergbc_run_cycles(gbc,800);
  const bool vram=source==0x80, bank1=(source&0x10)!=0;
  require(peek(gbc,0xffe0)==(vram||!bank1?0x19:0x72),"CGB DMA bank-select read");
  require(peek(gbc,0xffe1)==(vram||bank1?0x72:0x19),"CGB DMA echo read");
  require(peek(gbc,0xc123)==(vram||!bank1?0x4d:0x19),"CGB DMA fixed-bank write isolation");
  require(peek(gbc,0xd123)==(!vram&&bank1?0x4d:0x72),"CGB DMA selected-bank write isolation");
  require(peek(gbc,0xffe2)==(source>=0xe0?0xff:vram?0x5a:0),"CGB invalid-page cartridge bus selection");
  require(peek(gbc,0xffe3)==(vram?0:0x6b),"CGB DMA leaves independent VRAM accessible");
  if(source>=0xe0)for(unsigned i=0;i<160;++i)require(peek(gbc,uint16_t(0xfe00+i))==0xff,"CGB invalid source transfers FF");
 }
 // ACC004: extra OAM storage must survive blocked CPU stack access.
 auto extra=cart();extra[0x100]=0xc3;extra[0x101]=0x80;extra[0x102]=0xff;
 require(ciphergbc_load_rom(gbc,extra.data(),extra.size())==0,"extra OAM ROM");
 poke(gbc,0xff40,0);poke(gbc,0xfea0,0x34);poke(gbc,0xfeff,0x12);
 const uint8_t extra_code[]={0x3e,0xc0,0xe0,0x46,0x3e,0x55,0xea,0xa0,0xfe,
   0xea,0xff,0xfe,0xfa,0xa0,0xfe,0xe0,0xe0,0xfa,0xff,0xfe,0xe0,0xe1,0x18,0xfe};
 for(unsigned i=0;i<sizeof(extra_code);++i)poke(gbc,uint16_t(0xff80+i),extra_code[i]);
 ciphergbc_run_cycles(gbc,800);
 require(peek(gbc,0xffe0)==0xff && peek(gbc,0xffe1)==0xff,"extra OAM CPU reads blocked during DMA");
 require(peek(gbc,0xfea0)==0x34 && peek(gbc,0xfeff)==0x12,"extra OAM writes blocked during DMA");
 ciphergbc_reset(gbc);require(peek(gbc,0xfea0)==0 && peek(gbc,0xfeff)==0,"extra OAM reset");
 // ACC010: CGB-C extra OAM decoder ignores address bits A3/A4.
 for(unsigned base : {0xfea0u,0xfec0u,0xfee0u}){
  poke(gbc,uint16_t(base+3),uint8_t(base>>4));
  for(unsigned mask : {0u,8u,16u,24u})require(peek(gbc,uint16_t(base+3+mask))==uint8_t(base>>4),"extra OAM A3/A4 read alias");
  poke(gbc,uint16_t(base+0x1b),0x69);
  require(peek(gbc,uint16_t(base+3))==0x69,"extra OAM alias write");
 }
 // ACC005: changing a CPU-local bank latch during OAM DMA must not
 // retroactively change the byte in flight. Run the write from HRAM.
 for(uint8_t source : {0x80,0xd0}){
  auto banks=cart();banks[0x100]=0xc3;banks[0x101]=0x80;banks[0x102]=0xff;
  require(ciphergbc_load_rom(gbc,banks.data(),banks.size())==0,"DMA bank latch ROM");
  poke(gbc,0xff40,0);
  const uint8_t reg=source==0x80?0x4f:0x70;
  const uint8_t old_bank=source==0x80?0:1, new_bank=source==0x80?1:2;
  poke(gbc,0xff00+reg,old_bank);
  for(unsigned i=0;i<160;++i)poke(gbc,(uint16_t(source)<<8)+i,0x44);
  poke(gbc,0xff00+reg,new_bank);
  for(unsigned i=0;i<160;++i)poke(gbc,(uint16_t(source)<<8)+i,0x77);
  poke(gbc,0xff00+reg,old_bank);
  const uint8_t code[]={0x3e,source,0xe0,0x46,0x3e,new_bank,0xe0,reg,0x18,0xfe};
  for(unsigned i=0;i<sizeof(code);++i)poke(gbc,uint16_t(0xff80+i),code[i]);
  ciphergbc_run_cycles(gbc,800);
  for(unsigned i=0;i<160;++i)require(peek(gbc,uint16_t(0xfe00+i))==(i<4?0x44:0x77),"DMA bank changes after in-flight byte");
  require((peek(gbc,0xff00+reg)&(source==0x80?1:7))==new_bank,"DMA bank latch persists");
 }
 // ACC011: independent CPU memory-bus release after visible HBlank.
 // Run from ROM, not through the debug OAM bypass. Start an OAM bus
 // transaction at dot 248: its T3 sample is dot 255, still held by PPU.
 for(bool write_oam : {false,true}){
  auto bus=cart();
  bus[0x100]=0x21;bus[0x101]=0x00;bus[0x102]=0xfe; // LD HL,FE00 (12)
  bus[0x103]=0xc3;bus[0x104]=0x00;bus[0x105]=0x02; // JP 0200 (16)
  bus[0x200+55]=write_oam?0x77:0x7e; // LD (HL),A or LD A,(HL), 8 clocks
  bus[0x200+56]=write_oam?0x77:0x7e;
  require(ciphergbc_load_rom(gbc,bus.data(),bus.size())==0,"CGB release-edge test load");
  poke(gbc,0xff40,0);poke(gbc,0xfe00,0x5a);
  poke(gbc,0xff68,0x80);poke(gbc,0xff69,0x33);
  poke(gbc,0xff68,0x80);poke(gbc,0xff40,0x91);
  ciphergbc_run_cycles(gbc,248);
  require((peek(gbc,0xff41)&3)==3,"mode 3 before HBlank");
  ciphergbc_run_cycles(gbc,8);
  require((peek(gbc,0xff41)&3)==0,"STAT HBlank precedes palette release");
  require(peek(gbc,0xff69)==0xff,"palette read remains blocked in HBlank tail");
  poke(gbc,0xff69,0x99);
  require((peek(gbc,0xff68)&63)==1,"blocked palette write still increments index");
  poke(gbc,0xff68,0x80);
  if(write_oam)require(peek(gbc,0xfe00)==0x5a,"OAM write blocked in HBlank tail");
  else {CipherCpuRegisters regs{};ciphergbc_debug_cpu(gbc,&regs);require(regs.a==0xff,"OAM read blocked in HBlank tail");}
  ciphergbc_run_cycles(gbc,8);
  require(peek(gbc,0xff69)==0x33,"palette unlocks and blocked write is discarded");
  if(write_oam)require(peek(gbc,0xfe00)==0x11,"OAM write succeeds after release");
  else {CipherCpuRegisters regs{};ciphergbc_debug_cpu(gbc,&regs);require(regs.a==0x5a,"OAM read succeeds after release");}
 }
 // Standalone boot ROM accepts compact and mapped CGB variants (no BIOS bytes bundled).
 std::vector<uint8_t> boot(2048,0);require(ciphergbc_set_boot_rom(gbc,boot.data(),boot.size())==0,"compact CGB BIOS accepted");
 boot.resize(2304);require(ciphergbc_set_boot_rom(gbc,boot.data(),boot.size())==0,"address-mapped CGB BIOS accepted");
 require(ciphergbc_set_boot_rom(gbc,nullptr,0)==0,"GBC boot ROM removal");
 ciphergbc_destroy(gbc);
 std::puts("CGB initial hardware: PASS");
}
