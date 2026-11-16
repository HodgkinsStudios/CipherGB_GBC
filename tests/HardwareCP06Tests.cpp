// CipherGB CP06 — Created by Jacob Hodgkins
// GB boot ROM mapping, DMG cartridge mapping, and battery import safety.
#include "cipher_core_api.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"CP06 line %d: %s\n",__LINE__,#x);std::abort();}} while(0)
static std::vector<uint8_t> rom(uint8_t mapper=0, uint8_t ram=0){
 std::vector<uint8_t> data(32768);data[0x143]=0;data[0x147]=mapper;data[0x149]=ram;return data;
}
static void boot_mapping(){
 auto data=rom();data[0]=0x55;data[0x100]=0x3e;data[0x101]=0xa9;data[0x102]=0x76;
 std::array<uint8_t,256> bios{};
 bios[0]=0xc3; bios[1]=0xfc; bios[2]=0;
 bios[0xfc]=0x3e;bios[0xfd]=1;bios[0xfe]=0xe0;bios[0xff]=0x50;
 auto* c=ciphergb_create();CHECK(c);
 CHECK(ciphergb_api_version()==5);
 CHECK(ciphergb_set_boot_rom(c,bios.data(),255)!=0);
 CHECK(ciphergb_set_boot_rom(c,nullptr,256)!=0);
 CHECK(ciphergb_set_boot_rom(c,bios.data(),256)==0);
 CHECK(ciphergb_load_rom(c,data.data(),data.size())==0);
 CipherCpuRegisters cpu{};CHECK(ciphergb_debug_cpu(c,&cpu)==0 && cpu.pc==0);
 CHECK(ciphergb_debug_read(c,0)==0xc3);
 ciphergb_run_cycles(c,64);
 CHECK(ciphergb_debug_cpu(c,&cpu)==0 && cpu.halted && cpu.a==0xa9);
 CHECK(ciphergb_debug_read(c,0)==0x55);
 ciphergb_reset(c);
 CHECK(ciphergb_debug_cpu(c,&cpu)==0 && cpu.pc==0);
 CHECK(ciphergb_debug_read(c,0)==0xc3);
 CHECK(ciphergb_set_boot_rom(c,nullptr,0)==0);
 CHECK(ciphergb_debug_cpu(c,&cpu)==0 && cpu.pc==0x100);
 CHECK(ciphergb_debug_read(c,0)==0x55);
 ciphergb_destroy(c);
}
static void sram_mirroring(){
 auto data=rom(0x09,1);auto* c=ciphergb_create();CHECK(ciphergb_load_rom(c,data.data(),data.size())==0);
 ciphergb_debug_write(c,0xA123,0x86);
 CHECK(ciphergb_debug_read(c,0xA923)==0x86);
 CHECK(ciphergb_debug_read(c,0xB923)==0x86);
 ciphergb_debug_write(c,0xBFFF,0x5A);
 CHECK(ciphergb_debug_read(c,0xA7FF)==0x5A);
 ciphergb_destroy(c);
}
static void rtc_atomic_import(){
 auto data=rom(0x10,3);auto* c=ciphergb_create();CHECK(ciphergb_load_rom(c,data.data(),data.size())==0);
 ciphergb_debug_write(c,0,0x0a);ciphergb_debug_write(c,0xA010,0x5a);
 size_t n=ciphergb_battery_size(c);CHECK(n==32784);
 std::vector<uint8_t> save(n,0);CHECK(ciphergb_export_battery(c,save.data(),n)==0);
 save[0x10]=0xc3;save[32768]=0;
 CHECK(ciphergb_import_battery(c,save.data(),n)!=0);
 CHECK(ciphergb_debug_read(c,0xA010)==0x5a);
 ciphergb_destroy(c);
}
static void serial_sc_mask(){
 auto data=rom();auto* c=ciphergb_create();CHECK(ciphergb_load_rom(c,data.data(),data.size())==0);
 ciphergb_debug_write(c,0xff02,0);CHECK(ciphergb_debug_read(c,0xff02)==0x7e);
 ciphergb_debug_write(c,0xff02,0x81);CHECK(ciphergb_debug_read(c,0xff02)==0xff);
 ciphergb_destroy(c);
}
int main(){boot_mapping();sram_mirroring();rtc_atomic_import();serial_sc_mask();std::puts("CP06 boot, 2 KiB SRAM, RTC saves, DMG serial IO PASS");}
