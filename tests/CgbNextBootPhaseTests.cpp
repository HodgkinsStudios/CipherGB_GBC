#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
static void check(bool v,const char* s){if(!v){std::fprintf(stderr,"CGB boot phase FAIL: %s\n",s);std::exit(1);}}
// LY readback and the STAT comparator are different phases at the
// visible-to-VBlank boundary. HALT provides exact machine-cycle stepping.
static void test_vblank_read_boundary(bool fast){
 auto*c=ciphergbc_create();std::vector<uint8_t> rom(32768);rom[0x143]=0xc0;
 rom[0x100]=fast?0x10:0x76;rom[0x101]=0;rom[0x102]=0x76;
 auto r=[&](unsigned a){return ciphergbc_debug_read(c,a);};auto w=[&](unsigned a,unsigned v){ciphergbc_debug_write(c,a,v);};
 check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"boundary load");
 w(0xff40,0);w(0xffff,0);w(0xff0f,0);
 if(fast){w(0xff4d,1);ciphergbc_run_cycles(c,8204);check((r(0xff4d)&0x80)!=0,"double speed");}
 w(0xff45,144);w(0xff41,0x40);w(0xff40,0x91);
 unsigned scale=fast?2:1;
 ciphergbc_run_cycles(c,(144*456-4)*scale);
 check(r(0xff44)==143 && (r(0xff41)&7)==0 && !(r(0xff0f)&3),"before VBlank read window");
 if(fast){
  ciphergbc_run_cycles(c,4);
  check(r(0xff44)==144 && (r(0xff41)&7)==0 && !(r(0xff0f)&3),"early LY without early mode, comparator, or interrupt");
  w(0xff45,144);check(!(r(0xff41)&4) && !(r(0xff0f)&2),"LYC write observes comparator, not early readback");
  ciphergbc_run_cycles(c,4);
 }else ciphergbc_run_cycles(c,4);
 check(r(0xff44)==144 && (r(0xff41)&7)==5 && (r(0xff0f)&3)==3,"rollover asserts VBlank and coincidence");
 w(0xff0f,0);ciphergbc_run_cycles(c,32);check(!(r(0xff0f)&3),"no duplicate edges");
 w(0xff40,0);check(r(0xff44)==0,"LCD disable cancels phase");
 ciphergbc_destroy(c);
}
// CGB hardware runs monochrome cartridges with a distinct boot-ROM
// handoff, including a licensed-title checksum in B and special HL cases.
static void test_dmg_boot_registers(){
 auto*c=ciphergbc_create();std::vector<uint8_t> rom(32768);
 rom[0x100]=0x76;CipherCpuRegisters r{};
 auto check_regs=[&](unsigned b,unsigned h,unsigned l){
  check(ciphergbc_debug_cpu(c,&r)==0 && r.pc==0x100 && r.sp==0xfffe && r.a==0x11 && r.f==0x80 && r.b==b && r.c==0 && r.d==0 && r.e==8 && r.h==h && r.l==l,"CGB monochrome boot registers");
 };
 rom[0x134]=0x43; // unlicensed title sum must not be exposed
 check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"unlicensed monochrome load");check_regs(0,0,0x7c);
 rom[0x14b]=1;check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"old Nintendo license");check_regs(0x43,0x99,0x1a);
 rom[0x14b]=0x33;rom[0x144]='0';rom[0x145]='1';rom[0x134]=0x58;
 check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"new Nintendo license");check_regs(0x58,0x99,0x1a);
 rom[0x134]=0xff;rom[0x135]=2;check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"checksum wrap");check_regs(1,0,0x7c);
 ciphergbc_reset(c);check_regs(1,0,0x7c);
 rom[0x145]='2';check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"other new license");check_regs(0,0,0x7c);
 rom[0x143]=0x80;check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"native CGB load");ciphergbc_debug_cpu(c,&r);check(r.b==0 && r.c==0 && r.d==0xff && r.e==0x56 && r.h==0 && r.l==0x0d,"native CGB preset unchanged");
 rom[0x143]=0;check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"reload monochrome");
 std::vector<uint8_t> bios(2048);check(ciphergbc_set_boot_rom(c,bios.data(),bios.size())==0,"install BIOS in monochrome");ciphergbc_debug_cpu(c,&r);check(r.pc==0 && r.sp==0 && r.a==0 && r.b==0 && r.d==0 && r.e==0 && r.h==0 && r.l==0,"real BIOS initial registers");
 check(ciphergbc_set_boot_rom(c,nullptr,0)==0,"remove BIOS");check_regs(0,0,0x7c);ciphergbc_destroy(c);
}
// Execute real CPU bus accesses, not debug reads/writes that bypass DMA.
// The DMA source remains blocked while the LCD registers are writable.
static void test_dmg_dma_io(){
 auto*c=ciphergbc_create();std::vector<uint8_t> rom(32768);rom[0x100]=0xc3;rom[0x101]=0x80;rom[0x102]=0xff;
 check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"DMA monochrome load");
 const uint8_t code[]={0x3e,0xc0,0xe0,0x46,0x3e,0xe4,0xe0,0x47,0x3e,0x90,0xe0,0x4a,0x3e,0xa8,0xe0,0x4b,0xf0,0x47,0xe0,0xd0,0xfa,0x00,0xd0,0xe0,0xd1,0x76};
 for(unsigned i=0;i<sizeof(code);++i)ciphergbc_debug_write(c,0xff80+i,code[i]);
 for(unsigned i=0;i<160;++i)ciphergbc_debug_write(c,uint16_t(0xc000+i),0x65);
 ciphergbc_debug_write(c,0xd000,0xab);ciphergbc_run_cycles(c,240);
 check(ciphergbc_debug_read(c,0xff47)==0xe4 && ciphergbc_debug_read(c,0xff4a)==0x90 && ciphergbc_debug_read(c,0xff4b)==0xa8,"LCD writes during OAM DMA");
 check(ciphergbc_debug_read(c,0xffd0)==0xe4,"LCD read during OAM DMA");check(ciphergbc_debug_read(c,0xffd1)==0x65 && ciphergbc_debug_read(c,0xd000)==0xab,"contended WRAM read samples DMA source, not requested address");check(ciphergbc_debug_read(c,0xfe00)==0x65,"DMA still transfers");check(ciphergbc_invalid_opcodes(c)==0,"DMA routine has no invalid opcodes");ciphergbc_destroy(c);
}
int main(){
 test_dmg_boot_registers();test_dmg_dma_io();
 test_vblank_read_boundary(false);test_vblank_read_boundary(true);
 auto*c=ciphergbc_create();std::vector<uint8_t> rom(32768);rom[0x143]=0xc0;rom[0x100]=0x18;rom[0x101]=0xfe;
 auto r=[&](unsigned a){return ciphergbc_debug_read(c,a);};auto w=[&](unsigned a,unsigned v){ciphergbc_debug_write(c,a,v);};
 check(ciphergbc_load_rom(c,rom.data(),rom.size())==0,"load");
 check(r(0xff44)==144 && (r(0xff41)&7)==1,"post-boot LY and STAT");
 w(0xff4f,0);w(0x8000,0x12);w(0xff4f,1);w(0x8000,0x34);check(r(0x8000)==0x34,"bank 1 accessible in VBlank");w(0xff4f,0);check(r(0x8000)==0x12,"bank 0 independent");
 w(0xff0f,0);ciphergbc_run_cycles(c,456);check(r(0xff44)==145 && (r(0xff41)&3)==1,"VBlank progresses");check(!(r(0xff0f)&1),"no duplicate VBlank interrupt");
 ciphergbc_run_cycles(c,9*456);check(r(0xff44)==0 && (r(0xff41)&3)==2,"VBlank wraps into mode 2");
 ciphergbc_reset(c);check(r(0xff44)==144 && (r(0xff41)&7)==1,"reset reproduces bypass");
 std::vector<uint8_t> bios(2048);check(ciphergbc_set_boot_rom(c,bios.data(),bios.size())==0,"install synthetic BIOS");CipherCpuRegisters cpu{};ciphergbc_debug_cpu(c,&cpu);check(cpu.pc==0 && r(0xff44)==0 && !(r(0xff40)&0x80),"real BIOS path remains LCD-off at PC zero");
 check(ciphergbc_set_boot_rom(c,nullptr,0)==0,"remove BIOS");check(r(0xff44)==144,"restore bypass");ciphergbc_destroy(c);std::puts("CGB boot phase: PASS");
}
