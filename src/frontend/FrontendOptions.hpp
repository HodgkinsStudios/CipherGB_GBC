#pragma once
#include "../gbc/DmgCompatPalettes.hpp"
#include "RuntimePaths.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <cstdlib>
#include <system_error>
#include <cstdio>
#include <iomanip>
namespace cipher::frontend {
struct Options {bool boot_gb_in_gbc=false;unsigned palette=0; int speed=100; bool muted=false,record_toast=true,record_timer=false,keyboard_only=false; std::string video_dir, dmg_bios,cgb_bios; unsigned gb_audio=15,gbc_audio=15; int appearance=0; bool status_bar=true;};
inline std::string options_path(){
 return paths::setting("options.cfg").string();
}
inline Options load_options(){
 Options options;std::ifstream f(paths::read_path(options_path(),paths::legacy_setting("options.cfg")));std::string heading;int boot=0,index=0;
 if(!std::getline(f,heading))return options;
 if(heading!="CipherGB_GBC_options_v1"&&heading!="CipherGB_GBC_options_v2"&&heading!="CipherGB_GBC_options_v3"&&heading!="CipherGB_GBC_options_v4"&&heading!="CipherGB_GBC_options_v5")return options;
 if(!(f>>boot))return options;
 options.boot_gb_in_gbc=boot==1;
 if(heading!="CipherGB_GBC_options_v1"&&f>>index)options.palette=gbc_palette::sanitize(index);
 if(heading=="CipherGB_GBC_options_v3"||heading=="CipherGB_GBC_options_v4"||heading=="CipherGB_GBC_options_v5"){
  int speed=100,m=0,t=1,r=0,k=0,stretch=0;std::string dir,dmg,cgb;
  if(f>>speed>>m>>t>>r>>k>>stretch>>std::quoted(dir)>>std::quoted(dmg)>>std::quoted(cgb)){
   options.speed=(speed==25||speed==50)?speed:100;options.muted=m==1;options.record_toast=t==1;options.record_timer=r==1;options.keyboard_only=k==1;
   options.video_dir=dir;options.dmg_bios=dmg;options.cgb_bios=cgb;
  }
  if(heading=="CipherGB_GBC_options_v4"||heading=="CipherGB_GBC_options_v5"){unsigned a,b;if(f>>a>>b){options.gb_audio=a&15;options.gbc_audio=b&15;}}
  if(heading=="CipherGB_GBC_options_v5"){int a,b;if(f>>a>>b){options.appearance=std::clamp(a,0,2);options.status_bar=b!=0;}}
 }return options;
}
inline bool save_options(const Options& options){
 std::error_code ec;auto path=std::filesystem::path(options_path());if(!paths::prepare(path))return false;
 auto temp=path;temp+=".tmp";{std::ofstream f(temp,std::ios::trunc);if(!f)return false;
 f<<"CipherGB_GBC_options_v5\n"<<options.boot_gb_in_gbc<<"\n"<<gbc_palette::sanitize(int(options.palette))<<"\n"<<options.speed<<' '<<options.muted<<' '<<options.record_toast<<' '<<options.record_timer<<' '<<options.keyboard_only<<' '<<0<<'\n'<<std::quoted(options.video_dir)<<'\n'<<std::quoted(options.dmg_bios)<<'\n'<<std::quoted(options.cgb_bios)<<'\n'<<options.gb_audio<<' '<<options.gbc_audio<<'\n'<<options.appearance<<' '<<options.status_bar<<'\n';f.close();if(!f){std::filesystem::remove(temp,ec);return false;}}
 if(std::rename(temp.string().c_str(),path.string().c_str())!=0){std::filesystem::remove(temp,ec);return false;}return true;
}
struct GameViewport {int x,y,width,height;};
// Like CipherSMS: centered integer scale when it fits; fractional downscale otherwise.
// mode 0=windowed, 1=fullscreen, 2=stretched fullscreen.
inline GameViewport game_viewport(int width,int height,int menu_height=38,int status_height=30,int mode=0){
 const int top=mode?0:menu_height,hh=std::max(1,height-top-(mode?0:status_height)),ww=std::max(1,width);
 if(mode==2)return {0,top,ww,hh};
 const int integer=std::min(ww/160,hh/144);int w,h;
 if(integer>=1){w=160*integer;h=144*integer;}else if(ww*144<=hh*160){w=ww;h=std::max(1,ww*144/160);}else{h=hh;w=std::max(1,hh*160/144);}
 return {(ww-w)/2,top+(hh-h)/2,w,h};
}
}
