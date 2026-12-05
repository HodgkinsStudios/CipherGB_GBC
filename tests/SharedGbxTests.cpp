// Synthetic GBX 1.0 tests, no commercial ROM data.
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
#include <cstring>
#define CHECK(x) do {if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using Bytes=std::vector<uint8_t>;
static void be(Bytes& r,size_t p,uint32_t v){for(unsigned i=0;i<4;++i)r[p+i]=uint8_t(v>>(24-8*i));}
static Bytes image(const char* tag,unsigned banks,unsigned ram=0,bool bat=false,bool rumble=false,bool timer=false){
 size_t n=banks*0x4000;Bytes r(n+64);for(unsigned i=0;i<banks;++i)std::fill_n(r.begin()+i*0x4000,0x4000,uint8_t(i));
 r[0x147]=0xb0;r[0x148]=8;r[0x149]=4;std::memcpy(r.data()+n,tag,4);r[n+4]=bat;r[n+5]=rumble;r[n+6]=timer;
 be(r,n+8,n);be(r,n+12,ram);be(r,n+48,64);be(r,n+52,1);std::memcpy(r.data()+n+60,"GBX!",4);return r;
}
int main(){auto*c=API(create)();CHECK(c);auto load=[&](const Bytes&r){return API(load_rom)(c,r.data(),r.size());};auto rd=[&](unsigned a){return API(debug_read)(c,a);};auto wr=[&](unsigned a,unsigned v){API(debug_write)(c,a,v);};CipherRomInfo info{};
 auto r=image("MBC1",8,32768,true);CHECK(load(r)==0);CHECK(API(rom_info)(c,&info)==0&&info.rom_bytes==0x20000&&info.rom_size_code==2&&info.cartridge_type==3&&info.ram_bytes==32768);
 CHECK(rd(0x147)==0xb0&&rd(0x148)==8&&rd(0x149)==4);wr(0x2000,7);CHECK(rd(0x4000)==7);wr(0x2000,0);CHECK(rd(0x4000)==1);wr(0x2000,8);CHECK(rd(0x4000)==0);CHECK(rd(0x7fff)==0); // footer never enters addressable ROM
 wr(0,0xa);wr(0x6000,1);wr(0x4000,2);wr(0xa000,0x65);wr(0x4000,1);CHECK(rd(0xa000)==0);wr(0x4000,2);CHECK(rd(0xa000)==0x65);CHECK(API(battery_size)(c)==32768);
 auto bad=r;bad[bad.size()-9]=2;CHECK(load(bad)==-2);CHECK(rd(0xa000)==0x65);bad=r;bad[bad.size()-54]^=1;CHECK(load(bad)==-2);bad=r;bad[bad.size()-64]='X';CHECK(load(bad)==-5);bad=r;bad[bad.size()-48]=1;CHECK(load(bad)==-5);bad=r;bad.pop_back();CHECK(load(bad)==-2);
 r=image("MB1M",64);CHECK(load(r)==0);wr(0x4000,2);wr(0x2000,0x10);CHECK(rd(0x4000)==32);wr(0x6000,1);CHECK(rd(0)==32);
 r=image("MBC2",16,512,true);CHECK(load(r)==0);wr(0x2100,9);CHECK(rd(0x4000)==9);wr(0,0xa);wr(0xa000,0xab);CHECK(rd(0xa200)==0xfb);CHECK(API(battery_size)(c)==512);
 r=image("MBC3",8,8192,true,false,true);CHECK(load(r)==0);wr(0,0xa);wr(0x4000,8);wr(0xa000,37);CHECK(rd(0xa000)==37);CHECK(API(battery_size)(c)>8192);
 r=image("MBC5",512,65536,true,true);CHECK(load(r)==0);wr(0x2000,0);wr(0x3000,1);CHECK(rd(0x4000)==0);wr(0x4000,8);CHECK(API(rumble_active)(c)==1);CHECK(API(battery_size)(c)==65536);
 r=image("ROM\0",2);CHECK(load(r)==0);CHECK(rd(0x4000)==1);wr(0x2000,0);CHECK(rd(0x4000)==1);
 r.resize(0x8000);r[0x147]=0;r[0x148]=0;std::memcpy(r.data()+r.size()-4,"GBX!",4);CHECK(load(r)==0);CHECK(rd(0x7fff)=='!'); // valid bank-aligned raw image
 r=image("MBC1",8);r[0x143]=0xc0;
#ifdef CROSS_CGB
 CHECK(load(r)==0);
#else
 CHECK(load(r)==-3);
#endif
 API(destroy)(c);std::cout<<"GBX metadata routing and validation PASS\n";}
