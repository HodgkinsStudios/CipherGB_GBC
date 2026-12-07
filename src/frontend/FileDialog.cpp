#include "FileDialog.hpp"
#include "NativeChooser.hpp"
namespace cipher {
std::string choose_rom_file(){desktop::NativeChooser chooser;auto r=chooser.choose("Load Game Boy / Game Boy Color ROM",std::getenv("HOME")?std::getenv("HOME"):"/",false,{"*.gb","*.GB","*.gbc","*.GBC","*.gbx","*.GBX","*.zip","*.ZIP"});return r.result==desktop::NativeChoice::Selected?r.path.string():std::string{};}
}
