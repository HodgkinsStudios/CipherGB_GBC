// CipherGB CP03 — Created by Jacob Hodgkins
// In-memory hardware tests: real CPU cycles, DMG core API and cartridge persistence.
#include "cipher_core_api.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#define REQUIRE(expr) do {if(!(expr)){std::cerr << "FAIL line " << __LINE__ << ": " << #expr << '\n';std::exit(1);}}while(false)
static std::vector<uint8_t> rom(bool reserved=false,uint8_t mapper=0,uint8_t ram=0){
 (void)reserved;
 std::vector<uint8_t> r(32768,0x00);r[0x143]=0;r[0x147]=mapper;r[0x149]=ram;return r;
}
static void wait(CipherCore* c,uint32_t clocks){ ciphergb_run_cycles(c,clocks); }
static void dma_timed(){
 auto r=rom();r[0x100]=0x76; // HALT keeps run_cycles at exact 4-T boundaries
 auto* c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,r.data(),r.size())==0);
 wait(c,4); // enter HALT before scheduling DMA
 ciphergb_debug_write(c,0xff40,0); // independent of LCD
 for(unsigned i=0;i<160;i++)ciphergb_debug_write(c,uint16_t(0xc000+i),uint8_t(i+23));
 ciphergb_debug_write(c,0xff46,0xc0);
 REQUIRE(ciphergb_debug_read(c,0xfe00)!=23);
 wait(c,80);
 REQUIRE(ciphergb_debug_read(c,0xfe00)==23);
 REQUIRE(ciphergb_debug_read(c,0xfe11)==40); // first 18 bytes by 80 clocks
 REQUIRE(ciphergb_debug_read(c,0xfe12)!=41);
 wait(c,4);
 REQUIRE(ciphergb_debug_read(c,0xfe12)==41); // 19th byte on next M-cycle
 REQUIRE(ciphergb_debug_read(c,0xfe13)!=42);
 wait(c,600);
 for(unsigned i=0;i<160;i++)REQUIRE(ciphergb_debug_read(c,uint16_t(0xfe00+i))==uint8_t(i+23));
 ciphergb_destroy(c);
}
static void timer_edges(){
 auto r=rom();auto* c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_debug_write(c,0xff40,0);
 // Reset DIV; then tick to a high bit 3, and reset DIV, producing one TIMA increment.
 ciphergb_debug_write(c,0xff07,0);
 ciphergb_debug_write(c,0xff04,0);
 ciphergb_debug_write(c,0xff05,42);
 ciphergb_debug_write(c,0xff07,5); // enable/bit3
 wait(c,8);
 REQUIRE(ciphergb_debug_read(c,0xff05)==42);
 ciphergb_debug_write(c,0xff04,0);
 REQUIRE(ciphergb_debug_read(c,0xff05)==43);
 // TAC change from bit3=1 to bit9=0 produces the same falling edge.
 wait(c,8);
 ciphergb_debug_write(c,0xff07,4);
 REQUIRE(ciphergb_debug_read(c,0xff05)==44);
 // TIMA overflow reload after four clocks with IF2 set.
 ciphergb_debug_write(c,0xff07,0);
 ciphergb_debug_write(c,0xff04,0);
 ciphergb_debug_write(c,0xff05,0xff);
 ciphergb_debug_write(c,0xff06,0x72);
 ciphergb_debug_write(c,0xff0f,0);
 ciphergb_debug_write(c,0xff07,5);
 wait(c,16);
 REQUIRE(ciphergb_debug_read(c,0xff05)==0);
 REQUIRE((ciphergb_debug_read(c,0xff0f)&4)==0);
 wait(c,4);
 REQUIRE(ciphergb_debug_read(c,0xff05)==0x72);
 REQUIRE((ciphergb_debug_read(c,0xff0f)&4)!=0);
 ciphergb_destroy(c);
}
static void saved_battery(){
 auto r=rom(false,0x03,0x03);auto* c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,r.data(),r.size())==0);
 const size_t n=ciphergb_battery_size(c);REQUIRE(n==32768);
 ciphergb_debug_write(c,0x0000,0x0a);
 ciphergb_debug_write(c,0xa023,0x7e);
 std::vector<uint8_t> save(n,0);
 REQUIRE(ciphergb_export_battery(c,save.data(),n)==0);
 REQUIRE(save[0x23]==0x7e);
 REQUIRE(ciphergb_export_battery(c,save.data(),n-1)!=0);
 ciphergb_reset(c);
 REQUIRE(ciphergb_debug_read(c,0xa023)==0xff); // RAM disabled by reset
 ciphergb_debug_write(c,0x0000,0x0a);
 REQUIRE(ciphergb_debug_read(c,0xa023)==0x7e); // reset does not wipe cartridge RAM
 ciphergb_destroy(c);
 auto* fresh=ciphergb_create();REQUIRE(ciphergb_load_rom(fresh,r.data(),r.size())==0);
 REQUIRE(ciphergb_import_battery(fresh,save.data(),n)==0);
 ciphergb_debug_write(fresh,0,0x0a);
 REQUIRE(ciphergb_debug_read(fresh,0xa023)==0x7e);
 ciphergb_destroy(fresh);
 auto plain=rom();auto* no_battery=ciphergb_create();REQUIRE(ciphergb_load_rom(no_battery,plain.data(),plain.size())==0);REQUIRE(ciphergb_battery_size(no_battery)==0);ciphergb_destroy(no_battery);
}
static void serial_timing(){
 auto r=rom();auto* c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_debug_write(c,0xff01,0x58);ciphergb_debug_write(c,0xff02,0x81);
 REQUIRE((ciphergb_debug_read(c,0xff02)&0x80)!=0);
 // DMG serial oscillator is free-running: boot-bypass phase is $ABCC & $1FF
 // so bit 8 clocks at T=3636, not 4096 T after the SC write.
 wait(c,3632);
 REQUIRE((ciphergb_debug_read(c,0xff02)&0x80)!=0);
 wait(c,4);
 REQUIRE((ciphergb_debug_read(c,0xff02)&0x80)==0);
 REQUIRE(std::string(ciphergb_serial_output(c))=="X");
 REQUIRE(ciphergb_debug_read(c,0xff01)==0xff);
 ciphergb_destroy(c);
}
static void rtc(){
 auto r=rom(false,0x10,3);auto* c=ciphergb_create();REQUIRE(ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_debug_write(c,0x0000,0x0a);
 ciphergb_debug_write(c,0x4000,8);
 ciphergb_debug_write(c,0xa000,59);
 ciphergb_debug_write(c,0x4000,9);
 ciphergb_debug_write(c,0xa000,58);
 ciphergb_debug_write(c,0x6000,0);ciphergb_debug_write(c,0x6000,1);
 ciphergb_debug_write(c,0x4000,8);
 REQUIRE(ciphergb_debug_read(c,0xa000)==59);
 ciphergb_debug_write(c,0x4000,9);
 REQUIRE(ciphergb_debug_read(c,0xa000)==58);
 // Latched snapshot stable even if RTC modified (next latch refreshes).
 ciphergb_debug_write(c,0x4000,8);ciphergb_debug_write(c,0xa000,12);
 REQUIRE(ciphergb_debug_read(c,0xa000)==59);
 ciphergb_debug_write(c,0x6000,0);ciphergb_debug_write(c,0x6000,1);
 REQUIRE(ciphergb_debug_read(c,0xa000)==12);
 const size_t n=ciphergb_battery_size(c);
 REQUIRE(n==32768+16);
 std::vector<uint8_t> saved(n);
 REQUIRE(ciphergb_export_battery(c,saved.data(),n)==0);
 REQUIRE(saved[32768]=='C'&&saved[32769]=='G');
 ciphergb_reset(c);
 ciphergb_debug_write(c,0x0000,0x0a);
 ciphergb_debug_write(c,0x4000,8);
 ciphergb_debug_write(c,0x6000,0);ciphergb_debug_write(c,0x6000,1);
 REQUIRE(ciphergb_debug_read(c,0xa000)==12); // reset preserves clock
 ciphergb_destroy(c);
 auto* fresh=ciphergb_create();REQUIRE(ciphergb_load_rom(fresh,r.data(),r.size())==0);
 REQUIRE(ciphergb_import_battery(fresh,saved.data(),saved.size())==0);
 ciphergb_debug_write(fresh,0x0000,0x0a);ciphergb_debug_write(fresh,0x4000,9);
 REQUIRE(ciphergb_debug_read(fresh,0xa000)==58);
 ciphergb_destroy(fresh);
}
int main(){dma_timed();timer_edges();saved_battery();serial_timing();rtc();
 std::cout << "CP03 hardware: DMA timer battery serial RTC PASS\n";}
