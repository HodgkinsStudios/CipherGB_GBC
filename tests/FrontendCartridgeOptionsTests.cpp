#include "CartridgeOptions.hpp"
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <cstdio>
#include <cstdlib>
using namespace cipher::frontend;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"Explicit cartridge metadata line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 LaunchOptions args;std::string err;
 const char* av[]={"app","--mapper","MBC1","--ram-bytes","8192","--battery","a.gb"};
 CHECK(parse_launch(7,const_cast<char**>(av),args,err));CHECK(args.file=="a.gb"&&args.cart.mapper=="MBC1"&&args.cart.ram==8192&&args.cart.battery);
 auto raw=std::vector<uint8_t>(0x10000);raw[0x147]=0xb0;raw[0x8000]=0x52;
 auto bytes=raw;CHECK(apply_cartridge_options(bytes,args.cart,err));CHECK(bytes.size()==raw.size()+64&&std::equal(raw.begin(),raw.end(),bytes.begin()));
 auto gb=ciphergb_create();auto gbc=ciphergbc_create();CHECK(gb&&gbc);
 CHECK(ciphergb_load_rom(gb,raw.data(),raw.size())==-5);CHECK(ciphergbc_load_rom(gbc,raw.data(),raw.size())==-5);
 CHECK(ciphergb_load_rom(gb,bytes.data(),bytes.size())==0);CHECK(ciphergbc_load_rom(gbc,bytes.data(),bytes.size())==0);
 ciphergb_debug_write(gb,0x2000,2);ciphergbc_debug_write(gbc,0x2000,2);
 CHECK(ciphergb_debug_read(gb,0x4000)==0x52&&ciphergbc_debug_read(gbc,0x4000)==0x52);
 CHECK(ciphergb_debug_read(gb,0x147)==0xb0&&ciphergbc_debug_read(gbc,0x147)==0xb0);
 CHECK(ciphergb_battery_size(gb)==8192&&ciphergbc_battery_size(gbc)==8192);
 CHECK(!apply_cartridge_options(bytes,args.cart,err));CHECK(bytes.size()==raw.size()+64);
 auto invalid=raw;auto opt=args.cart;opt.rumble=true;CHECK(!apply_cartridge_options(invalid,opt,err)&&invalid==raw);
 opt=args.cart;opt.mapper="unknown";CHECK(!apply_cartridge_options(invalid,opt,err)&&invalid==raw);
 CHECK(args.cart.save_suffix()!=opt.save_suffix());
 const char* bad[]={"app","--ram-bytes","8192","a.gb"};CHECK(!parse_launch(4,const_cast<char**>(bad),args,err));
 const char* good[]={"app","--","-foo.gb"};CHECK(parse_launch(3,const_cast<char**>(good),args,err)&&args.file=="-foo.gb"&&!args.cart.active());
 ciphergb_destroy(gb);ciphergbc_destroy(gbc);puts("Explicit cartridge options and both core routes PASS");
}
