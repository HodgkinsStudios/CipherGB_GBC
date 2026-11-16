#include "FrontendOptions.hpp"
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
 const auto location=std::filesystem::path(cipher::frontend::options_path());
 const auto initial=cipher::frontend::load_options();
 assert(!initial.boot_gb_in_gbc && initial.palette==0);
 assert(cipher::gbc_palette::presets.size()==12);
 assert(cipher::gbc_palette::sanitize(-1)==0);
 assert(cipher::gbc_palette::sanitize(12)==0);
 for(unsigned i=0;i<12;++i)assert(cipher::gbc_palette::sanitize(int(i))==i);
 for(int width: {300,760,1200})for(int height: {150,630,1000}){
  const auto view=cipher::frontend::game_viewport(width,height);
  assert(view.x==0 && view.y==38 && view.width==width);
  assert(view.height==height-38-28);
  assert((0*160/view.width)==0);
  assert(((view.width-1)*160/view.width)==159);
  assert(((view.height-1)*144/view.height)==143);
 }
 std::filesystem::create_directories(location.parent_path());
 {std::ofstream file(location);file<<"CipherGB_GBC_options_v1\n1\n";}
 const auto legacy=cipher::frontend::load_options();
 assert(legacy.boot_gb_in_gbc && legacy.palette==0);
 assert(cipher::frontend::save_options({true,11}));
 auto read=cipher::frontend::load_options();assert(read.boot_gb_in_gbc && read.palette==11);
 assert(cipher::frontend::save_options({false,120}));
 read=cipher::frontend::load_options();assert(!read.boot_gb_in_gbc && read.palette==0);
 {std::ofstream file(location);file<<"CipherGB_GBC_options_v2\n1\n-900\n";}
 read=cipher::frontend::load_options();assert(read.boot_gb_in_gbc && read.palette==0);
 std::filesystem::remove_all(tmp);
 std::cout<<"CP32 frontend settings/default/exclusivity/viewport PASS\n";
}
