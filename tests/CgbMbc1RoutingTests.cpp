#include "cipher_gbc_core_api.h"
#include <vector>
#include <algorithm>
#include <cstdio>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){auto*c=ciphergbc_create();CHECK(c);std::vector<uint8_t> rom(128*16384);for(unsigned b=0;b<128;b++)std::fill_n(rom.begin()+b*16384,16384,uint8_t(b));rom[0x143]=0x80;rom[0x147]=3;rom[0x148]=6;rom[0x149]=3;CHECK(!ciphergbc_load_rom(c,rom.data(),rom.size()));auto w=[&](unsigned a,unsigned v){ciphergbc_debug_write(c,a,v);};auto r=[&](unsigned a){return ciphergbc_debug_read(c,a);};w(0x2000,3);w(0x4000,2);CHECK(r(0)==0&&r(0x4000)==67);w(0x6000,1);CHECK(r(0)==64&&r(0x4000)==67);w(0x2000,0);CHECK(r(0x4000)==65);rom.resize(64*16384);rom[0x148]=5;for(unsigned i=0;i<4;i++)for(unsigned j=0;j<48;j++)rom[i*16*16384+0x104+j]=uint8_t(j+1);CHECK(!ciphergbc_load_rom(c,rom.data(),rom.size()));w(0x4000,2);w(0x2000,0x10);CHECK(r(0x4000)==32);w(0x6000,1);CHECK(r(0)==32&&r(0x4000)==32);w(0x2000,0);CHECK(r(0x4000)==33);ciphergbc_destroy(c);return 0;}
