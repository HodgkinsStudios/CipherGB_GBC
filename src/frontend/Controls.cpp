// CipherGB — Created by Jacob Hodgkins
#include "Controls.hpp"
#include <X11/Xlib.h>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <string>
#include <sstream>
#include <iomanip>
namespace cipher {
ControlSettings ControlSettings::defaults() {
    ControlSettings x{};
    x.keys = {XK_Right, XK_Left, XK_Up, XK_Down, XK_x, XK_z, XK_BackSpace, XK_Return};
    // SDL_GameControllerButton: DPadR=14,L=13,U=11,D=12; B=1,A=0,Back=4,Start=6.
    x.gamepad = {14,13,11,12,1,0,4,6};
    return x;
}
std::string ControlSettings::settings_path() {
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    std::string base;
    if(xdg && *xdg) base = xdg;
    else { const char* home = std::getenv("HOME"); base = home ? std::string(home) + "/.config" : "."; }
    return base + "/CipherGB_GBC/controls.cfg";
}
bool ControlSettings::save() const {
    std::filesystem::path p = settings_path();
    std::error_code ec;
    std::filesystem::create_directories(p.parent_path(), ec);
    if(ec) return false;
    std::ofstream f(p, std::ios::trunc);
    if(!f) return false;
    f << "CipherGB_controls_v1\n";
    for(int i=0;i<kButtonCount;++i) f << keys[i] << ' ' << gamepad[i] << '\n';
    return bool(f);
}
ControlSettings ControlSettings::load() {
    auto out = defaults();
    std::ifstream f(settings_path());
    if(!f){
        const std::string current=settings_path();
        const auto old=current.rfind("/CipherGB_GBC/");
        if(old!=std::string::npos)f.open(current.substr(0,old)+"/CipherGB/controls.cfg");
    }
    std::string header;
    if(!std::getline(f, header) || header != "CipherGB_controls_v1") return out;
    auto test = out;
    for(int i=0;i<kButtonCount;++i) {
        unsigned long k=0; int p=-1;
        if(!(f >> k >> p) || k == 0 || p < -1 || p > 14) return out;
        test.keys[i] = k;
        test.gamepad[i] = p;
    }
    return test;
}
std::string key_name(unsigned long k) {
    const char* raw = XKeysymToString(k);
    return raw ? raw : ("Key #" + std::to_string(k));
}
std::string gamepad_name(int n) {
    constexpr const char* names[] = {"A","B","X","Y","Back","Guide","Start","L-Stick","R-Stick","LB","RB","DPad Up","DPad Down","DPad Left","DPad Right"};
    return n>=0 && n<15 ? names[n] : "Unbound";
}
}
