// CipherGB_GBC CP35: DMG LCD-enable/LY/STAT/OAM/VRAM bus phase regression.
// Synthetic test instructions; no commercial or diagnostic ROM is embedded.
// Expected boundary values derived from the hardware-tested public
// Mooneye acceptance/ppu/lcdon_timing-GS and lcdon_write_timing-GS sources.
#include "cipher_core_api.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
namespace {
constexpr int read_nops[24]={0,17,60,110,130,174,224,244,
                              1,18,61,111,131,175,225,245,
                              2,19,62,112,132,176,226,246};
constexpr uint8_t ly_expected[24]={0,0,0,0,1,1,1,2,
                                   0,0,0,1,1,1,2,2,
                                   0,0,0,1,1,1,2,2};
constexpr uint8_t stat_eq0[24]={0x84,0x84,0x87,0x84,0x82,0x83,0x80,0x82,
                                 0x84,0x87,0x84,0x80,0x82,0x80,0x80,0x82,
                                 0x84,0x87,0x84,0x82,0x83,0x80,0x82,0x83};
constexpr uint8_t stat_eq1[24]={0x80,0x80,0x83,0x80,0x86,0x87,0x84,0x82,
                                 0x80,0x83,0x80,0x80,0x86,0x84,0x80,0x82,
                                 0x80,0x83,0x80,0x86,0x87,0x84,0x82,0x83};
constexpr uint8_t oam_read_expected[24]={0,0,0xff,0,0xff,0xff,0,0xff,
                                          0,0xff,0,0xff,0xff,0,0xff,0xff,
                                          0,0xff,0,0xff,0xff,0,0xff,0xff};
constexpr uint8_t vram_read_expected[24]={0,0,0xff,0,0,0xff,0,0,
                                           0,0xff,0,0,0xff,0,0,0xff,
                                           0,0xff,0,0,0xff,0,0,0xff};
constexpr int write_nops[19]={0,17,18,60,61,110,111,112,130,131,132,174,175,224,225,226,244,245,246};
constexpr uint8_t oam_write_expected[19]={0x81,0x81,0,0,0x81,0x81,0x81,0,0,0x81,0,0,0x81,0x81,0x81,0,0,0x81,0};
constexpr uint8_t vram_write_expected[19]={0x81,0x81,0,0,0x81,0x81,0x81,0x81,0x81,0x81,0,0,0x81,0x81,0x81,0x81,0x81,0x81,0};

uint8_t simulate(uint16_t address,int nops,bool do_write,bool lyc1){
 std::array<uint8_t,32768> rom{};
 unsigned p=0x100;
 rom[p++]=0x11;rom[p++]=uint8_t(address);rom[p++]=uint8_t(address>>8); // LD DE,addr
 rom[p++]=0x3e;rom[p++]=0x81; // LD A,$81
 rom[p++]=0xe0;rom[p++]=0x40; // LDH ($FF40),A - LCD on
 for(int i=0;i<nops;i++)rom[p++]=0x00;
 rom[p++]=do_write?0x12:0x1a; // LD (DE),A vs LD A,(DE)
 rom[p++]=0x76;
 CipherCore* core=ciphergb_create();
 if(!core || ciphergb_load_rom(core,rom.data(),rom.size())!=0)std::abort();
 ciphergb_debug_write(core,0xff40,0);
 if(lyc1)ciphergb_debug_write(core,0xff45,1);
 if(do_write)ciphergb_debug_write(core,address,0);
 ciphergb_run_cycles(core,uint32_t(12+8+12+nops*4+8));
 uint8_t value=0;
 if(do_write){ciphergb_debug_write(core,0xff40,0);value=ciphergb_debug_read(core,address);}
 else{CipherCpuRegisters cpu{};ciphergb_debug_cpu(core,&cpu);value=cpu.a;}
 ciphergb_destroy(core);
 return value;
}
void check(const char* group,int n,uint8_t expected,uint8_t actual){
 if(expected!=actual){std::fprintf(stderr,"CP35 %s at NOP=%d: expected %02x got %02x\n",group,n,expected,actual);std::exit(1);}
}
}
int main(){
 for(int i=0;i<24;i++){
  int n=read_nops[i];
  check("LY",n,ly_expected[i],simulate(0xff44,n,false,false));
  check("STAT LYC=0",n,stat_eq0[i],simulate(0xff41,n,false,false));
  check("STAT LYC=1",n,stat_eq1[i],simulate(0xff41,n,false,true));
  check("OAM read",n,oam_read_expected[i],simulate(0xfe00,n,false,false));
  check("VRAM read",n,vram_read_expected[i],simulate(0x8000,n,false,false));
 }
 for(int i=0;i<19;i++){
  int n=write_nops[i];
  check("OAM write",n,oam_write_expected[i],simulate(0xfe00,n,true,false));
  check("VRAM write",n,vram_write_expected[i],simulate(0x8000,n,true,false));
 }
 std::puts("DMG LCD enable: 120 read boundaries + 38 write boundaries PASS");
}
