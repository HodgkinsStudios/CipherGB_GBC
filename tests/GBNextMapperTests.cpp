// CipherGB — shared Wisdom Tree and HuC1 hardware regressions.
#ifdef CROSS_CGB
#include "cipher_gbc_core_api.h"
#define API(x) ciphergbc_##x
#else
#include "cipher_core_api.h"
#define API(x) ciphergb_##x
#endif
#include <vector>
#include <algorithm>
#include <iostream>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
int main(){
 auto*c=API(create)();CHECK(c);
 std::vector<uint8_t> rom(128*1024);
 for(unsigned i=0;i<8;i++)std::fill_n(rom.begin()+i*0x4000,0x4000,uint8_t(i));
 std::fill(rom.begin()+0x134,rom.begin()+0x150,0);
 const char sig[]="WISDOM TREE";std::copy_n(sig,11,rom.begin()+0x300);
 CHECK(API(load_rom)(c,rom.data(),rom.size())==0);
 CHECK(API(debug_read)(c,0)==0 && API(debug_read)(c,0x4000)==1);
 API(debug_write)(c,0x7202,0xaa);
 CHECK(API(debug_read)(c,0)==4 && API(debug_read)(c,0x4000)==5);
 API(debug_write)(c,0x123,0);CHECK(API(debug_read)(c,0)==6);
 API(debug_write)(c,0x8000,1);CHECK(API(debug_read)(c,0)==6);
 API(reset)(c);CHECK(API(debug_read)(c,0)==0);
 rom[0x306]=0;CHECK(API(load_rom)(c,rom.data(),rom.size())==0);
 API(debug_write)(c,0x3001,0xff);CHECK(API(debug_read)(c,0)==2);
 std::fill_n(rom.begin()+0x300,11,0);rom[0x147]=0xc0;rom[0x14a]=0xd1;
 CHECK(API(load_rom)(c,rom.data(),rom.size())==0);
 API(debug_write)(c,0x101,0);CHECK(API(debug_read)(c,0x4000)==3);
 rom[0x147]=0;rom[0x14a]=0;CHECK(API(load_rom)(c,rom.data(),rom.size())==0);
 API(debug_write)(c,0x101,0);CHECK(API(debug_read)(c,0x4000)==1);
 rom.resize(64*0x4000);for(unsigned i=0;i<64;i++)std::fill_n(rom.begin()+i*0x4000,0x4000,uint8_t(i));
 std::fill(rom.begin()+0x134,rom.begin()+0x150,0);rom[0x147]=0xff;rom[0x148]=5;rom[0x149]=3;
 CHECK(API(load_rom)(c,rom.data(),rom.size())==0);
 API(debug_write)(c,0x2000,0x25);CHECK(API(debug_read)(c,0x4000)==37);
 API(debug_write)(c,0x2000,0);CHECK(API(debug_read)(c,0x4000)==0);
 API(debug_write)(c,0xa000,0x11);API(debug_write)(c,0x4000,3);API(debug_write)(c,0xa000,0x33);
 API(debug_write)(c,0x6000,1);CHECK(API(debug_read)(c,0)==0 && API(debug_read)(c,0xa000)==0x33);
 API(debug_write)(c,0,0x0e);CHECK(API(debug_read)(c,0xa000)==0xc0);
 API(infrared_set_input)(c,1);CHECK(API(debug_read)(c,0xbfff)==0xc1);
 API(debug_write)(c,0xa000,1);CHECK(API(infrared_led)(c)==1);
 API(debug_write)(c,0xa000,0);CHECK(API(infrared_led)(c)==0);
 API(debug_write)(c,0,0);CHECK(API(debug_read)(c,0xa000)==0x33);
 API(debug_write)(c,0x4000,0);CHECK(API(debug_read)(c,0xa000)==0x11);
 API(reset)(c);CHECK(API(debug_read)(c,0x4000)==1 && API(debug_read)(c,0xa000)==0x11);
 CHECK(API(battery_size)(c)==32768);
 std::vector<uint8_t> save(32768);CHECK(API(export_battery)(c,save.data(),save.size())==0);
 CHECK(save[0]==0x11 && save[3*8192]==0x33);
 CHECK(API(load_rom)(c,rom.data(),rom.size())==0);
 CHECK(API(import_battery)(c,save.data(),save.size())==0);
 CHECK(API(debug_read)(c,0xa000)==0x11);
 API(debug_write)(c,0x4000,3);CHECK(API(debug_read)(c,0xa000)==0x33);
 rom[0x148]=0xff;CHECK(API(load_rom)(c,rom.data(),rom.size())==-5);
 API(destroy)(c);std::cout<<"Wisdom Tree / HuC1 shared hardware: PASS\n";
}
