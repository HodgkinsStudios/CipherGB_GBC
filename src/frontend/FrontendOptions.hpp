#pragma once
#include "../gbc/DmgCompatPalettes.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <cstdlib>
#include <system_error>
#include <cstdio>
namespace cipher::frontend {
struct Options {bool boot_gb_in_gbc=false;unsigned palette=0;};
inline std::string options_path(){
 const char* xdg=std::getenv("XDG_CONFIG_HOME");
 const char* home=std::getenv("HOME");
 const std::string root=(xdg&&*xdg)?xdg:(home?std::string(home)+"/.config":".");
 return root+"/CipherGB_GBC/options.cfg";
}
inline Options load_options(){
 Options options;
 std::ifstream f(options_path());
 std::string heading;int boot=0,index=0;
 if(!std::getline(f,heading))return options;
 if(heading!="CipherGB_GBC_options_v1" && heading!="CipherGB_GBC_options_v2")return options;
 if(!(f>>boot))return options;
 options.boot_gb_in_gbc=boot==1;
 if(heading=="CipherGB_GBC_options_v2" && f>>index)
  options.palette=gbc_palette::sanitize(index);
 return options;
}
inline bool save_options(const Options& options){
 std::error_code ec;
 auto path=std::filesystem::path(options_path());
 std::filesystem::create_directories(path.parent_path(),ec);
 if(ec)return false;
 auto temp=path;temp+=".tmp";
 {
  std::ofstream f(temp,std::ios::trunc);
  if(!f)return false;
  f<<"CipherGB_GBC_options_v2\n"<<(options.boot_gb_in_gbc?1:0)<<"\n"
   <<gbc_palette::sanitize(int(options.palette))<<"\n";
  f.close();if(!f){std::filesystem::remove(temp,ec);return false;}
 }
 if(std::rename(temp.string().c_str(),path.string().c_str())!=0){
  std::filesystem::remove(temp,ec);return false;
 }
 return true;
}
struct GameViewport {int x,y,width,height;};
// Fill the entire available black game area, between menubar and status strip.
// Nearest-neighbour sampling keeps pixels crisp; x/y scale independently so
// the game exactly fills the screen, including after resizing.
inline GameViewport game_viewport(int width,int height,int menu_height=38,int status_height=28){
 return {0,menu_height,std::max(1,width),std::max(1,height-menu_height-status_height)};
}
}
