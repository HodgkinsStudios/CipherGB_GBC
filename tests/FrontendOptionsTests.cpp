#include "FrontendOptions.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>
int main(){
 char template_name[]="/tmp/cipher-opts-XXXXXX";
 char* tmp=mkdtemp(template_name);assert(tmp);
 assert(setenv("XDG_CONFIG_HOME",tmp,1)==0);
 assert(setenv("XDG_DATA_HOME",tmp,1)==0);
 namespace paths=cipher::frontend::paths;
 const auto location=std::filesystem::path(cipher::frontend::options_path());
 const auto initial=cipher::frontend::load_options();
 assert(!initial.boot_gb_in_gbc && initial.palette==0);
 assert(cipher::gbc_palette::presets.size()==12);
 assert(cipher::gbc_palette::sanitize(-1)==0);
 assert(cipher::gbc_palette::sanitize(12)==0);
 for(unsigned i=0;i<12;++i)assert(cipher::gbc_palette::sanitize(int(i))==i);
 for(int width: {300,760,1200})for(int height: {150,630,1000}){
  auto view=cipher::frontend::game_viewport(width,height);
  assert(view.x>=0&&view.y>=38&&view.x+view.width<=width&&view.y+view.height<=height-30);
  assert(std::abs(view.width*144-view.height*160)<160);
  if(view.width>=160&&view.height>=144)assert(view.width%160==0&&view.height%144==0);
  view=cipher::frontend::game_viewport(width,height,38,30,2);assert(view.x==0&&view.y==0&&view.width==width&&view.height==height);
  view=cipher::frontend::game_viewport(width,height,38,30,1);assert(view.y>=0&&view.y+view.height<=height);
 }
 assert(location==std::filesystem::path(tmp)/"HodgkinsStudios/CipherGB_GBC/Settings/options.cfg");
 auto legacy_location=paths::legacy_setting("options.cfg");
 assert(paths::prepare(legacy_location));
 {std::ofstream file(legacy_location);file<<"CipherGB_GBC_options_v1\n1\n";}
 const auto legacy=cipher::frontend::load_options();
 assert(legacy.boot_gb_in_gbc && legacy.palette==0);
 assert(cipher::frontend::save_options({true,11}));
 auto read=cipher::frontend::load_options();assert(read.boot_gb_in_gbc && read.palette==11);
 assert(std::filesystem::exists(legacy_location));
 assert(paths::battery("a/game.gb",".sav")!=paths::battery("b/game.gb",".sav"));
 assert(paths::battery("a/game.gb",".sav")==paths::battery("a/../a/game.gb",".sav"));
 assert(paths::battery("a/game.gb",".sav").parent_path()==paths::battery("a/game.gb",".rtc").parent_path());
 assert(paths::battery("a/game.gb.cart-MBC1-8192-1",".sav")!=paths::battery("a/game.gb",".sav"));
 assert(setenv("HOME",tmp,1)==0);unsetenv("XDG_DATA_HOME");
 assert(paths::root()==std::filesystem::path(tmp)/".local/share/HodgkinsStudios/CipherGB_GBC");
 assert(setenv("XDG_DATA_HOME","relative-not-valid",1)==0);assert(paths::root()==std::filesystem::path(tmp)/".local/share/HodgkinsStudios/CipherGB_GBC");
 assert(setenv("XDG_DATA_HOME",tmp,1)==0);
 assert(cipher::frontend::save_options({false,120}));
 read=cipher::frontend::load_options();assert(!read.boot_gb_in_gbc && read.palette==0);
 {std::ofstream file(location);file<<"CipherGB_GBC_options_v2\n1\n-900\n";}
 read=cipher::frontend::load_options();assert(read.boot_gb_in_gbc && read.palette==0);
 cipher::frontend::Options o;o.boot_gb_in_gbc=true;o.palette=3;o.speed=25;o.muted=true;o.record_timer=true;o.record_toast=false;o.keyboard_only=true;o.appearance=2;o.status_bar=false;o.gb_audio=3;o.gbc_audio=12;o.video_dir="/tmp/videos with spaces";o.dmg_bios="/tmp/DMG BIOS.bin";o.cgb_bios="/tmp/CGB BIOS.bin";
 assert(cipher::frontend::save_options(o));read=cipher::frontend::load_options();assert(read.appearance==2&&!read.status_bar&&read.speed==25&&read.muted&&read.record_timer&&!read.record_toast&&read.keyboard_only&&read.gb_audio==3&&read.gbc_audio==12&&read.video_dir==o.video_dir&&read.dmg_bios==o.dmg_bios&&read.cgb_bios==o.cgb_bios);
 {std::ofstream f(location);f<<"CipherGB_GBC_options_v4\n1\n3\n50 1 0 1 0 0\n\"v\"\n\"d\"\n\"c\"\n4 9\n";}
 read=cipher::frontend::load_options();assert(read.appearance==0&&read.status_bar&&read.gb_audio==4&&read.gbc_audio==9&&read.speed==50);
 std::filesystem::remove_all(tmp);
 std::cout<<"CP32 frontend settings/default/exclusivity/viewport PASS\n";
}
