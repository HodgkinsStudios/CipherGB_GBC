// Explicit cartridge metadata for raw ROMs and single-ROM archives.
// Build a standard GBX 1.0 footer in memory; never alter the input file.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace cipher::frontend {
struct CartridgeOptions {
 std::string mapper;
 uint32_t ram=0;
 bool battery=false,rumble=false,timer=false;
 bool active()const{return !mapper.empty();}
 std::string save_suffix()const{
  return ".cart-"+mapper+"-"+std::to_string(ram)+"-"+std::to_string(battery)+std::to_string(rumble)+std::to_string(timer);
 }
};
struct LaunchOptions { std::string file; CartridgeOptions cart; bool help=false; };
inline bool parse_launch(int argc,char** argv,LaunchOptions& out,std::string& error){
 LaunchOptions next;bool ram_set=false,option_end=false;
 for(int i=1;i<argc;++i){const std::string a=argv[i];
  if(!option_end&&a=="--"){option_end=true;continue;}
  if(!option_end&&(a=="--help"||a=="-h")){next.help=true;continue;}
  if(!option_end&&a=="--mapper"){
   if(next.cart.active()||i+1==argc){error="--mapper requires one value";return false;}
   next.cart.mapper=argv[++i];
  }else if(!option_end&&a=="--ram-bytes"){
   if(ram_set||i+1==argc){error="--ram-bytes requires one value";return false;}
   ram_set=true;const std::string v=argv[++i];uint32_t n=0;
   if(v.empty()||v.size()>6){error="Invalid RAM byte count";return false;}
   for(char c:v){if(c<'0'||c>'9'){error="Invalid RAM byte count";return false;}n=n*10+uint32_t(c-'0');}
   next.cart.ram=n;
  }else if(!option_end&&a=="--battery")next.cart.battery=true;
  else if(!option_end&&a=="--rumble")next.cart.rumble=true;
  else if(!option_end&&a=="--timer")next.cart.timer=true;
  else if(!option_end&&!a.empty()&&a[0]=='-'){error="Unknown option: "+a;return false;}
  else{if(!next.file.empty()){error="Specify only one ROM path";return false;}next.file=a;}
 }
 if(!next.cart.active()&&(ram_set||next.cart.battery||next.cart.rumble||next.cart.timer)){error="Cartridge feature options require --mapper";return false;}
 if(next.cart.active()&&next.file.empty()){error="--mapper requires a ROM path";return false;}
 out=next;return true;
}
inline bool apply_cartridge_options(std::vector<uint8_t>& raw,const CartridgeOptions& c,std::string& error){
 if(!c.active())return true;
 const size_t n=raw.size();const auto bad=[&](const char* e){error=e;return false;};
 if(n<32768||n>0x800000||n%16384)return bad("Explicit metadata requires a raw bank-aligned ROM (not an existing GBX image)");
 bool size_ok=n==72*16384u||n==80*16384u||n==96*16384u;
 for(unsigned i=0;i<=8;++i)size_ok=size_ok||n==(32768u<<i);
 if(!size_ok)return bad("Unsupported ROM geometry");
 const auto& m=c.mapper;const auto ram=c.ram;
 if(m!="ROM"&&m!="MBC1"&&m!="MB1M"&&m!="MBC2"&&m!="MBC3"&&m!="MBC5")return bad("Unknown explicit mapper");
 const std::array<uint32_t,6> sizes={0,2048,8192,32768,65536,131072};
 if(m=="MBC2"){
  if(n>0x40000||ram!=512||c.rumble||c.timer)return bad("Unsupported MBC2 configuration");
 }else{
  if(std::find(sizes.begin(),sizes.end(),ram)==sizes.end())return bad("Unsupported RAM geometry");
  if(c.battery&&!ram&&!c.timer)return bad("Battery requires RAM or RTC");
  if(m=="ROM"&&(n!=32768||ram>8192))return bad("Unsupported ROM-only configuration");
  if((m=="MBC1"||m=="MB1M"||m=="MBC3")&&(n>0x200000||ram>32768))return bad("Unsupported mapper geometry");
  if(m=="MB1M"&&n!=0x100000)return bad("MB1M requires 1 MiB");
  if(c.rumble&&(m!="MBC5"||ram>65536))return bad("Unsupported rumble configuration");
  if(c.timer&&(m!="MBC3"||!c.battery))return bad("RTC requires battery-backed MBC3");
 }
 std::array<uint8_t,64> f{};std::copy(m.begin(),m.end(),f.begin());
 f[4]=c.battery;f[5]=c.rumble;f[6]=c.timer;
 auto be=[&](unsigned p,uint32_t v){for(unsigned i=0;i<4;++i)f[p+i]=uint8_t(v>>(24-8*i));};
 be(8,uint32_t(n));be(12,ram);be(48,64);be(52,1);
 f[60]='G';f[61]='B';f[62]='X';f[63]='!';
 raw.insert(raw.end(),f.begin(),f.end());return true;
}
}
