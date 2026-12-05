// Synthetic NT old type 1 bank-routing tests, shared by GB and GBC.
#ifdef CROSS_CGB
#include "cipher_gbc_core_api.h"
#define API(x) ciphergbc_##x
#else
#include "cipher_core_api.h"
#define API(x) ciphergb_##x
#endif
#include <algorithm>
#include <vector>
#include <iostream>
#define CHECK(x) do {if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static void checksum(std::vector<uint8_t>& r){uint8_t v=0;for(unsigned i=0x134;i<0x14d;i++)v=uint8_t(v-r[i]-1);r[0x14d]=v;}
int main(){
 auto*c=API(create)();CHECK(c);
 std::vector<uint8_t> r(16*0x4000);
 for(unsigned i=0;i<16;++i)std::fill_n(r.begin()+i*0x4000,0x4000,uint8_t(i));
 const char title[]="ROCKMAN 99";std::copy(title,title+sizeof(title),r.begin()+0x134);
 r[0x147]=1;r[0x148]=3;checksum(r);
 auto read=[&](uint16_t a){return API(debug_read)(c,a);};
 auto write=[&](uint16_t a,uint8_t v){API(debug_write)(c,a,v);};
 CHECK(API(load_rom)(c,r.data(),r.size())==0);
 CHECK(read(0)==0&&read(0x4000)==1);
 write(0x2000,2);CHECK(read(0x4000)==2);
 write(0x5003,0x10);CHECK(read(0x4000)==4);
 write(0x2000,4);CHECK(read(0x4000)==2);
 write(0x2000,8);CHECK(read(0x4000)==0); // B3 -> B4, absent physical line aliases
 write(0x2000,16);CHECK(read(0x4000)==8);
 write(0x2000,0);CHECK(read(0x4000)==1);
 write(0x2000,3);CHECK(read(0x4000)==5);
 write(0x5007,0);CHECK(read(0x4000)==3); // low 2 register select lines
 write(0x5001,2);CHECK(read(0)==4&&read(0x4000)==5);
 write(0x5002,14);write(0x2000,7);CHECK(read(0x4000)==7);
 write(0x4000,3);write(0x6000,1);CHECK(read(0)==4&&read(0x4000)==7);
 write(0x0000,0x0a);write(0xa000,0x12);CHECK(read(0xa000)==0xff); // no RAM on single-cart
 API(reset)(c);CHECK(read(0)==0&&read(0x4000)==1);
 // The documented old patched dump must remain ordinary MBC1.
 r[0x8001]=0xb7;CHECK(API(load_rom)(c,r.data(),r.size())==0);
 write(0x2000,2);write(0x5003,16);CHECK(read(0x4000)==2);
 // MK licensee is a different controller variant, not this one.
 r[0x8001]=2;r[0x144]='M';r[0x145]='K';checksum(r);CHECK(API(load_rom)(c,r.data(),r.size())==0);
 write(0x2000,2);write(0x5003,16);CHECK(read(0x4000)==2);
 // Valid ordinary MBC1 and invalid-checksum variants cannot enter NT mapping.
 r[0x144]=r[0x145]=0;checksum(r);r[0x14d]^=1;CHECK(API(load_rom)(c,r.data(),r.size())==0);
 write(0x2000,2);write(0x5003,16);CHECK(read(0x4000)==2);
 r[0x134]='X';checksum(r);CHECK(API(load_rom)(c,r.data(),r.size())==0);
 write(0x2000,2);write(0x5003,16);CHECK(read(0x4000)==2);
 // Code-overlaid MBC1 header: ROM bytes must never be rewritten by detection.
 std::fill_n(r.begin(),0x4000,0);
 for(unsigned i=0;i<48;++i)r[0x104+i]=i<22?114:113;
 const char sonic[]="SONIC5";std::copy(sonic,sonic+6,r.begin()+0x134);
 r[0x147]=0xea;r[0x148]=0;r[0x149]=0x20;r[0x14a]=0xd1;r[0x14b]=0xf1;r[0x14c]=0xc9;checksum(r);
 CHECK(API(load_rom)(c,r.data(),r.size())==0);
 CipherRomInfo info{};CHECK(API(rom_info)(c,&info)==0);CHECK(info.cartridge_type==1&&info.rom_size_code==3&&info.ram_bytes==0);
 CHECK(read(0x147)==0xea&&read(0x148)==0&&read(0x149)==0x20&&read(0x14c)==0xc9);
 write(0x2000,7);CHECK(read(0x4000)==7);write(0x2000,0);CHECK(read(0x4000)==1);
 write(0,0x0a);write(0xa000,0x12);CHECK(read(0xa000)==0xff);
 r[0x14c]=0;checksum(r);CHECK(API(load_rom)(c,r.data(),r.size())==-5);
 r[0x14c]=0xc9;checksum(r);r[0x14d]^=1;CHECK(API(load_rom)(c,r.data(),r.size())==-5);
 API(destroy)(c);std::cout<<"NT old type 1 and code-overlaid MBC1 header: PASS\n";
}
