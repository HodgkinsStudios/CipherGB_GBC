#pragma once
#include <filesystem>
#include <cstdlib>
#include <string>
#include <system_error>
#include <pwd.h>
#include <unistd.h>
namespace cipher::frontend::paths {
namespace fs=std::filesystem;
inline fs::path home(){
 if(const char* p=std::getenv("HOME");p&&fs::path(p).is_absolute())return p;
 if(const auto* pw=getpwuid(getuid());pw&&pw->pw_dir&&fs::path(pw->pw_dir).is_absolute())return pw->pw_dir;
 return {};
}
inline fs::path xdg(const char* name,const char* fallback){
 if(const char* p=std::getenv(name);p&&fs::path(p).is_absolute())return p;
 auto h=home();return h.empty()?fs::path{}:h/fallback;
}
inline fs::path root(){auto p=xdg("XDG_DATA_HOME",".local/share");return p.empty()?p:p/"HodgkinsStudios/CipherGB_GBC";}
inline fs::path folder(const char* name){auto p=root();return p.empty()?p:p/name;}
inline fs::path setting(const char* name){auto p=folder("Settings");return p.empty()?p:p/name;}
inline fs::path legacy_setting(const char* name,bool old=false){auto p=xdg("XDG_CONFIG_HOME",".config");return p.empty()?p:p/(old?"CipherGB":"CipherGB_GBC")/name;}
inline fs::path read_path(const fs::path& current,const fs::path& legacy){
 std::error_code ec;if(!current.empty()&&(fs::exists(current,ec)||ec))return current;return legacy;
}
inline bool prepare(const fs::path& file){if(file.empty())return false;std::error_code ec;fs::create_directories(file.parent_path(),ec);return !ec;}
// Keep distinct cartridge paths and explicit mapper override identities separate.
// Encode the full normalized path, not just a filename or a lossy hash.
inline fs::path battery(const std::string& identity,const char* extension){
 auto p=folder("Saves");if(p.empty()||identity.empty())return {};
 std::error_code ec;auto absolute=fs::absolute(identity,ec);if(ec)return {};
 auto canonical=absolute.lexically_normal();
 constexpr char digits[]="0123456789abcdef";std::string chunk;
 for(unsigned char c:canonical.string()){chunk+=digits[c>>4];chunk+=digits[c&15];if(chunk.size()==120){p/=("p-"+chunk);chunk.clear();}}
 if(!chunk.empty())p/=("p-"+chunk);
 auto name=canonical.filename().string();if(name.size()>180)name.resize(180);
 return p/"cartridge"/(name+extension);
}
}
