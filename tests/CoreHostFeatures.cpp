// Test host-only channel filtering and complete independent in-memory snapshots.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <algorithm>
#include <array>
#include <vector>
#include <iostream>
#include <cstdlib>
#include <cstring>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<"\n";std::exit(1);}}while(0)
struct API {CipherCore*(*create)();void(*destroy)(CipherCore*);CipherCore*(*clone)(const CipherCore*);int(*load)(CipherCore*,const uint8_t*,size_t);void(*write)(CipherCore*,uint16_t,uint8_t);uint8_t(*read)(const CipherCore*,uint16_t);void(*cycles)(CipherCore*,uint32_t);void(*frame)(CipherCore*);const uint32_t*(*pixels)(const CipherCore*);uint64_t(*frames)(const CipherCore*);int(*cpu)(const CipherCore*,CipherCpuRegisters*);size_t(*audio)(CipherCore*,int16_t*,size_t);void(*mask)(CipherCore*,uint8_t);void(*reset)(CipherCore*);};
#define API_FOR(p) {p##_create,p##_destroy,p##_clone,p##_load_rom,p##_debug_write,p##_debug_read,p##_run_cycles,p##_run_frame,p##_framebuffer,p##_frame_count,p##_debug_cpu,p##_audio_read,p##_set_audio_mask,p##_reset}
static std::vector<int16_t> pcm(const API&a,CipherCore*p){std::vector<int16_t>b(32768);b.resize(a.audio(p,b.data(),b.size()));return b;}
static void voice(const API&a,CipherCore*p,int ch){a.write(p,0xff26,0);a.write(p,0xff26,0x80);a.write(p,0xff24,0x77);a.write(p,0xff25,0xff);if(ch<2){int r=ch?0xff16:0xff11;a.write(p,r,0x80);a.write(p,r+1,0xf0);a.write(p,r+2,0x40);a.write(p,r+3,0x87);}else if(ch==2){for(int i=0;i<16;i++)a.write(p,0xff30+i,0xf0);a.write(p,0xff1a,0x80);a.write(p,0xff1c,0x20);a.write(p,0xff1d,0x40);a.write(p,0xff1e,0x87);}else{a.write(p,0xff21,0xf0);a.write(p,0xff22,0x03);a.write(p,0xff23,0x80);}}
static void test(API a,bool cgb){std::vector<uint8_t> rom(32768);rom[0x100]=0xc3;rom[0x101]=0;rom[0x102]=1;rom[0x143]=cgb?0x80:0;rom[0x147]=3;rom[0x149]=2;auto*p=a.create();CHECK(p&&a.load(p,rom.data(),rom.size())==0);a.write(p,0,0x0a);a.write(p,0xa000,0x55);a.write(p,0xc123,0x42);a.frame(p);auto* s=a.clone(p);CHECK(s&&a.frames(s)==a.frames(p));auto* q=a.clone(s);CHECK(q);a.write(p,0xc123,0x99);a.write(p,0xa000,0x99);a.frame(p);CHECK(a.read(s,0xc123)==0x42&&a.read(s,0xa000)==0x55);a.destroy(p);a.frame(s);a.frame(q);CHECK(a.frames(s)==a.frames(q));CHECK(std::equal(a.pixels(s),a.pixels(s)+23040,a.pixels(q)));CHECK(pcm(a,s)==pcm(a,q));CipherCpuRegisters x{},y{};a.cpu(s,&x);a.cpu(q,&y);CHECK(x.pc==y.pc&&x.tcycles==y.tcycles&&x.a==y.a&&x.f==y.f);a.destroy(s);a.destroy(q);
 for(int ch=0;ch<4;ch++){p=a.create();CHECK(a.load(p,rom.data(),rom.size())==0);voice(a,p,ch);pcm(a,p);s=a.clone(p);q=a.clone(p);CHECK(s&&q);a.mask(s,15u^(1u<<ch));a.mask(q,1u<<ch);a.cycles(p,65536);a.cycles(s,65536);a.cycles(q,65536);auto all=pcm(a,p),off=pcm(a,s),solo=pcm(a,q);CHECK(!all.empty()&&all==solo&&all.size()==off.size());CHECK(std::any_of(all.begin(),all.end(),[](int16_t n){return n!=0;}));CHECK(std::all_of(off.begin(),off.end(),[](int16_t n){return n==0;}));CHECK(a.read(p,0xff26)==a.read(s,0xff26));a.cpu(p,&x);a.cpu(s,&y);CHECK(x.tcycles==y.tcycles&&x.pc==y.pc);a.destroy(p);a.destroy(s);a.destroy(q);}
}
int main(){test(API_FOR(ciphergb),false);test(API_FOR(ciphergbc),true);std::cout<<"GB/GBC snapshot independence, deterministic replay, all four mixer channels PASS\n";}
