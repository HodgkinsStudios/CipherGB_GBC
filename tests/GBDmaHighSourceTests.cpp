// Original DMG DMA source decode: FE00/FF00 select DE00/DF00 on the
// DMA bus, not OAM and CPU I/O. GB-only synthetic timing regression.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"CP31 DMG DMA source line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static void boot_overlay_source(){
 std::array<uint8_t,32768> rom{};
 std::array<uint8_t,256> boot{};
 for(unsigned i=0;i<160;++i)rom[i]=uint8_t(i^0x5a);
 boot.fill(0x99);boot[0]=0xc3;boot[1]=0x80;boot[2]=0xff;
 auto* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 CHECK(ciphergb_set_boot_rom(core,boot.data(),boot.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(core,a);};
 wr(0xff80,0x76);ciphergb_run_cycles(core,20); // Jump into HRAM and halt.
 CipherCpuRegisters r{};CHECK(ciphergb_debug_cpu(core,&r)==0&&r.halted);
 CHECK(rd(0)==0xc3&&rd(0x9f)==0x99);
 wr(0xff46,0);ciphergb_run_cycles(core,660);
 for(unsigned i=0;i<160;++i)CHECK(rd(uint16_t(0xfe00+i))==uint8_t(i^0x5a));
 CHECK(rd(0)==0xc3&&rd(0x9f)==0x99); // CPU-visible overlay stays mapped.
 ciphergb_destroy(core);
}
static void boot_cpu_bus(){
 std::array<uint8_t,32768> rom{};
 std::array<uint8_t,256> boot{};
 // LD A,C0; LDH (DMA),A; LD B,21; INC B; JR -2. All code stays
 // within the internal boot ROM rather than the contended external bus.
 const uint8_t code[]={0x3e,0xc0,0xe0,0x46,0x06,0x21,0x04,0x18,0xfe};
 for(unsigned i=0;i<sizeof(code);++i)boot[i]=code[i];
 auto* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 CHECK(ciphergb_set_boot_rom(core,boot.data(),boot.size())==0);
 ciphergb_debug_write(core,0xc000,0x42);
 ciphergb_run_cycles(core,120);
 CipherCpuRegisters r{};CHECK(ciphergb_debug_cpu(core,&r)==0);
 CHECK(r.b==0x22&&r.pc==7);
 CHECK(ciphergb_debug_read(core,0xfe00)==0x42);
 CHECK(ciphergb_invalid_opcodes(core)==0);
 ciphergb_destroy(core);
}
// A CPU read on the contended external bus resolves through the
// CPU-visible address decoder; a high-page DMA copy itself still reads
// WRAM echo. HRAM code waits until the DMA index is in 80..9F.
static void high_page_cpu_source_decode(uint8_t page,uint8_t expected){
 std::array<uint8_t,32768> rom{};
 rom[0x100]=0xc3;rom[0x101]=0xc0;rom[0x102]=0xff;
 auto* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(core,a);};
 wr(0xff40,0);
 for(unsigned i=0;i<160;++i){wr(uint16_t(0xdf00+i),0xa6);wr(uint16_t(0xde00+i),0xa6);}
 for(unsigned i=0;i<32;++i)wr(uint16_t(0xff80+i),0x5a);
 // Start DMA, wait 137 machine cycles in HRAM, then read WRAM.
 const uint8_t code[]={0x3e,page,0xe0,0x46,0x06,34,0x05,0x20,0xfd,
                       0xfa,0x00,0xc0,0xe0,0xe0,0x76};
 for(unsigned i=0;i<sizeof code;++i)wr(uint16_t(0xffc0+i),code[i]);
 ciphergb_run_cycles(core,720);
 CHECK(rd(0xffe0)==expected);
 CHECK(rd(0xfe88)==0xa6); // Actual OAM transfer sourced from WRAM echo.
 CHECK(ciphergb_invalid_opcodes(core)==0);
 ciphergb_destroy(core);
}
// The selected DMA source drives the upcoming transfer byte during T3.
// Read through the CPU bus from HRAM; consecutive source bytes differ so
// a stale OAM byte cannot accidentally satisfy the assertion.
static void source_cpu_transfer_phase(uint8_t page,uint16_t request){
 std::array<uint8_t,32768> rom{};
 rom[0x100]=0xc3;rom[0x101]=0xc0;rom[0x102]=0xff;
 if(page<0x80)for(unsigned i=0;i<160;++i)rom[(unsigned(page)<<8)+i]=uint8_t(i);
 if(page>=0xa0&&page<0xc0){rom[0x147]=0x02;rom[0x149]=0x02;}
 auto* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(core,a);};
 wr(0xff40,0);
 const uint16_t base=uint16_t((page>=0xe0?page-0x20u:page)<<8);
 if(page>=0xa0&&page<0xc0)wr(0,0x0a); // enable cartridge RAM
 if(page>=0x80)for(unsigned i=0;i<160;++i)wr(uint16_t(base+i),uint8_t(i));
 // Match the measured DMG08 end-of-transfer read phase. The wait loop
 // is 39 iterations (155 M-cycles), followed by XOR A and LD A,(a16).
 const uint8_t code[]={0x0e,39,0x3e,page,0xe0,0x46,0x0d,0x20,0xfd,0xaf,
                       0xfa,uint8_t(request),uint8_t(request>>8),0xe0,0xe0,0x76};
 for(unsigned i=0;i<sizeof code;++i)wr(uint16_t(0xffc0+i),code[i]);
 ciphergb_run_cycles(core,720);
 CHECK(rd(0xffe0)==0x9e);
 CHECK(rd(0xfe9d)==0x9d && rd(0xfe9e)==0x9e && rd(0xfe9f)==0x9f);
 CHECK(ciphergb_invalid_opcodes(core)==0);
 ciphergb_destroy(core);
}
// A CPU data write on the occupied source bus can change the byte reaching
// OAM without committing to the CPU's blocked address. OAM target access
// itself does not drive the DMA source bus. Same T3 timing as the read test.
static void source_cpu_write_phase(uint8_t page,uint16_t request,uint8_t expected,bool target_written){
 std::array<uint8_t,32768> rom{};
 rom[0x100]=0xc3;rom[0x101]=0xc0;rom[0x102]=0xff;
 if(page<0x80)for(unsigned i=0;i<160;++i)rom[(unsigned(page)<<8)+i]=uint8_t(i);
 if(page>=0xa0&&page<0xc0){rom[0x147]=0x02;rom[0x149]=0x02;}
 auto* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(core,a);};
 wr(0xff40,0);
 const uint16_t base=uint16_t((page>=0xe0?page-0x20u:page)<<8);
 if(page>=0xa0&&page<0xc0)wr(0,0x0a);
 if(page>=0x80)for(unsigned i=0;i<160;++i)wr(uint16_t(base+i),uint8_t(i));
 if(request<0xfe00)wr(request,0x33);
 const uint8_t code[]={0x06,0x55,0x0e,39,0x3e,page,0xe0,0x46,0x0d,0x20,0xfd,0x78,
                       0xea,uint8_t(request),uint8_t(request>>8),0x76};
 for(unsigned i=0;i<sizeof code;++i)wr(uint16_t(0xffc0+i),code[i]);
 ciphergb_run_cycles(core,740);
 CHECK(rd(0xfe9d)==0x9d && rd(0xfe9e)==expected && rd(0xfe9f)==0x9f);
 if(request<0xfe00)CHECK(rd(request)==(target_written?0x55:0x33));
 CHECK(ciphergb_invalid_opcodes(core)==0);
 ciphergb_destroy(core);
}
int main(){
 boot_overlay_source();boot_cpu_bus();
 source_cpu_write_phase(0xc0,0xc100,0x14,false); // 9E & 55
 source_cpu_write_phase(0xe0,0xc100,0x14,false); // WRAM echo
 source_cpu_write_phase(0xff,0xc100,0x14,false); // high-page WRAM echo
 source_cpu_write_phase(0x20,0xc100,0x55,false); // cartridge read driver
 source_cpu_write_phase(0xa0,0xc100,0x55,false); // cartridge RAM
 source_cpu_write_phase(0x80,0x8100,0x55,false); // video bus
 source_cpu_write_phase(0x80,0xc100,0x9e,true); // independent CPU write
 source_cpu_write_phase(0xc0,0xfe00,0x9e,false); // OAM is not source bus
 source_cpu_write_phase(0x80,0xfe00,0x9e,false);
 source_cpu_transfer_phase(0xe0,0xa000);
 source_cpu_transfer_phase(0xf0,0xc000);
 source_cpu_transfer_phase(0xfd,0x0000);
 source_cpu_transfer_phase(0x20,0xc000); // cartridge ROM
 source_cpu_transfer_phase(0x80,0x8100); // video bus
 source_cpu_transfer_phase(0xa0,0x4000); // enabled cartridge RAM
 source_cpu_transfer_phase(0xc0,0xa000); // ordinary WRAM
 high_page_cpu_source_decode(0xff,0x5a);
 high_page_cpu_source_decode(0xfe,0xff);
 std::array<uint8_t,32768> rom{};
 CipherCore* core=ciphergb_create(); CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(core,a);};
 wr(0xff40,0); // Avoid LCD-driven OAM lock during the DMA check.
 for(int i=0;i<160;i++){
  wr(uint16_t(0xde00+i),uint8_t(i^0x5a));
  wr(uint16_t(0xdf00+i),uint8_t(i^0xa6));
  wr(uint16_t(0xfe00+i),0);
 }
 wr(0xff46,0xfe);ciphergb_run_cycles(core,660);
 for(int i=0;i<160;i++)CHECK(rd(uint16_t(0xfe00+i))==uint8_t(i^0x5a));
 wr(0xff46,0xff);ciphergb_run_cycles(core,660);
 for(int i=0;i<160;i++)CHECK(rd(uint16_t(0xfe00+i))==uint8_t(i^0xa6));
 ciphergb_destroy(core);
 std::puts("DMG DMA FE/FF source work-RAM echo: PASS");
}
