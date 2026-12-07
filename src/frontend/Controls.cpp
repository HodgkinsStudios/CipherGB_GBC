// CipherGB — Created by Jacob Hodgkins
#include "Controls.hpp"
#include "Gamepad.hpp"
#include <X11/Xlib.h>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
namespace cipher {
ControlSettings ControlSettings::defaults() {
    ControlSettings x{};
    x.keys = {XK_Right, XK_Left, XK_Up, XK_Down, XK_x, XK_z, XK_BackSpace, XK_Return, XK_grave, XK_Tab};
    // SDL_GameControllerButton: DPadR=14,L=13,U=11,D=12; B=1,A=0,Back=4,Start=6.
    x.gamepad = {14,13,11,12,1,0,4,6,-1,-1};
    return x;
}
std::string ControlSettings::settings_path(bool gbc) {
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    std::string base;
    if(xdg && *xdg) base = xdg;
    else { const char* home = std::getenv("HOME"); base = home ? std::string(home) + "/.config" : "."; }
    return base + (gbc?"/CipherGB_GBC/controls_gbc.cfg":"/CipherGB_GBC/controls.cfg");
}
bool ControlSettings::save(bool gbc) const {
    std::filesystem::path p = settings_path(gbc);
    std::error_code ec;
    std::filesystem::create_directories(p.parent_path(), ec);
    if(ec) return false;
    auto temp=p;temp+=".tmp";
    std::ofstream f(temp, std::ios::trunc);
    if(!f) return false;
    f << "CipherGB_controls_v3\n";
    for(int i=0;i<kActionCount;++i) f << keys[i] << ' ' << gamepad[i] << '\n';
    f.close();if(!f){std::filesystem::remove(temp,ec);return false;}
    std::filesystem::rename(temp,p,ec);if(ec){std::filesystem::remove(temp,ec);return false;}return true;
}
ControlSettings ControlSettings::load(bool gbc) {
    auto out = defaults();
    std::ifstream f(settings_path(gbc));
    if(!f && gbc)return load(false);
    if(!f){
        const std::string current=settings_path();
        const auto old=current.rfind("/CipherGB_GBC/");
        if(old!=std::string::npos)f.open(current.substr(0,old)+"/CipherGB/controls.cfg");
    }
    std::string header;
    if(!std::getline(f, header) || (header != "CipherGB_controls_v1" && header != "CipherGB_controls_v2" && header != "CipherGB_controls_v3")) return out;
    auto test = out;
    for(int i=0;i<(header=="CipherGB_controls_v3"?kActionCount:kButtonCount);++i) {
        unsigned long k=0; int p=-1;
        if(!(f >> k >> p) || !valid_pad_binding(p)) return out;
        test.keys[i] = k;
        test.gamepad[i] = p;
    }
    if(header!="CipherGB_controls_v3")for(int i=kButtonCount;i<kActionCount;++i)if(std::find(test.keys.begin(),test.keys.begin()+kButtonCount,test.keys[i])!=test.keys.begin()+kButtonCount)test.keys[i]=0;
    return test;
}
std::string key_name(unsigned long k) {
    if(k==0)return "Unbound";
    const char* raw = XKeysymToString(k);
    return raw ? raw : ("Key #" + std::to_string(k));
}
std::string gamepad_name(int n) {
    constexpr const char* names[] = {"A","B","X","Y","Back","Guide","Start","L-Stick","R-Stick","LB","RB","DPad Up","DPad Down","DPad Left","DPad Right"};
    if(n>=0&&n<15)return names[n];if(n>=100&&n<356)return "Joy Button "+std::to_string(n-100);if(n>=500&&n<512)return "Pad Axis "+std::to_string((n-500)/2)+((n&1)?"+":"-");if(n>=600&&n<664)return "Joy Axis "+std::to_string((n-600)/2)+((n&1)?"+":"-");if(n>=700&&n<764){const char* dirs[]={"Up","Right","Down","Left"};return "Hat "+std::to_string((n-700)/4)+" "+dirs[(n-700)%4];}return "Unbound";
}
}
