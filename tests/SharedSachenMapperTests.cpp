// Synthetic tests for the Sachen MMC1 cartridge wiring, both cores.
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
#define CHECK(x) do {if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static unsigned wire(unsigned a){
 return (a&~0x53u)|((a&1)<<6)|((a&2)<<3)|((a&16)>>3)|((a&64)>>6);
}
int main(){
 auto*c=API(create)();CHECK(c);
 std::vector<uint8_t> rom(64*0x4000);
 for(unsigned i=0;i<64;++i)std::fill_n(rom.begin()+i*0x4000,0x4000,uint8_t(i));
 auto put=[&](unsigned a,uint8_t v){rom[wire(a)]=v;};
 // Synthetic logo patterns with the two expected additive signatures.
 for(unsigned i=0;i<48;++i){put(0x104+i,i<22?114:113);put(0x184+i,i<22?116:115);}
 // 22*114+26*113=5446; 22*116+26*115=5542.
 for(unsigned i=0x134;i<0x150;++i)put(i,0);
 put(0x147,1);put(0x148,5);put(0x14d,uint8_t(-25-1-5));
 put(0x100,0x12);put(0x101,0x34);put(0x102,0x56);put(0x103,0x78);
 CHECK(API(load_rom)(c,rom.data(),rom.size())==0);
 CHECK(API(debug_read)(c,0x100)==0x12 && API(debug_read)(c,0x101)==0x34);
 CHECK(API(debug_read)(c,0x102)==0x56 && API(debug_read)(c,0x103)==0x78);
 CHECK(API(debug_read)(c,0)==0 && API(debug_read)(c,0x4000)==1);
 CHECK(API(debug_read)(c,0x8010)==0x3f && API(debug_read)(c,0x8011)==0);
 CHECK(API(debug_read)(c,0x8012)==0x3f && API(debug_read)(c,0x8014)==0x30);
 API(debug_write)(c,0x0000,0x20);API(debug_write)(c,0x4000,0x30);
 CHECK(API(debug_read)(c,0)==0 && API(debug_read)(c,0x4000)==1);
 API(debug_write)(c,0x2000,0x30);API(debug_write)(c,0x0000,0x20);API(debug_write)(c,0x4000,0x30);
 CHECK(API(debug_read)(c,0)==32 && API(debug_read)(c,0x4000)==32);
 API(debug_write)(c,0x2000,7);CHECK(API(debug_read)(c,0x4000)==39);
 API(debug_write)(c,0x0000,0x10);API(debug_write)(c,0x4000,0);
 CHECK(API(debug_read)(c,0)==32 && API(debug_read)(c,0x4000)==39);
 API(debug_write)(c,0x2000,0);CHECK(API(debug_read)(c,0x4000)==33);
 API(debug_write)(c,0x6000,0xff);CHECK(API(debug_read)(c,0x4000)==33);
 CHECK(API(debug_read)(c,0xa000)==0xff);
 API(reset)(c);CHECK(API(debug_read)(c,0)==0 && API(debug_read)(c,0x4000)==1);
 CHECK(API(debug_read)(c,0x8010)==0x3f);
 // A synthetic external BIOS reads the cartridge header byte 49 times.
 // Confirm the logo-address hold and release; debug reads must not advance it.
#ifdef CROSS_CGB
 std::vector<uint8_t> bios(2304,0);
#else
 std::vector<uint8_t> bios(256,0);
#endif
 const uint8_t boot_program[]={0x21,0x04,0x01,0x11,0x00,0xc0,0x06,49,0x7e,0x12,0x13,0x05,0x20,0xfa,0x76};
 std::copy(std::begin(boot_program),std::end(boot_program),bios.begin());
 CHECK(API(set_boot_rom)(c,bios.data(),bios.size())==0);
 CHECK(API(debug_read)(c,0x104)==116 && API(debug_read)(c,0x104)==116);
 CHECK(API(debug_read)(c,0x8010)==0); // real BIOS must generate tiles itself
 API(run_cycles)(c,4000);
 for(unsigned i=0;i<48;++i)CHECK(API(debug_read)(c,0xc000+i)==116);
 CHECK(API(debug_read)(c,0xc030)==114);
 CHECK(API(debug_read)(c,0x104)==114);
 CHECK(API(set_boot_rom)(c,nullptr,0)==0);
 // Reject the automatic mapper signature if the decoded header checksum is invalid.
 put(0x14d,0);int rc=API(load_rom)(c,rom.data(),rom.size());
 CHECK(rc!=0 || API(debug_read)(c,0x101)!=0x34);
 API(destroy)(c);std::cout<<"Sachen MMC1 shared cartridge mapping: PASS\n";
}
