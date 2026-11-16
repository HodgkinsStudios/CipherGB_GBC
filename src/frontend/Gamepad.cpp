// CipherGB — Created by Jacob Hodgkins
#include "Gamepad.hpp"
#include <dlfcn.h>
#include <utility>
namespace cipher {
namespace { constexpr uint32_t SDL_INIT_JOYSTICK = 0x00000200u;
constexpr uint32_t SDL_INIT_GAMECONTROLLER = 0x00002000u; }
Gamepad::Gamepad() {
    lib_ = dlopen("libSDL2-2.0.so.0", RTLD_NOW | RTLD_LOCAL);
    if(!lib_) lib_ = dlopen("libSDL2.so", RTLD_NOW | RTLD_LOCAL);
    if(!lib_) return;
#define LOAD(field, symbol) field = reinterpret_cast<decltype(field)>(dlsym(lib_, symbol)); if(!field) return
    LOAD(init_, "SDL_InitSubSystem"); LOAD(quit_, "SDL_QuitSubSystem");
    LOAD(num_, "SDL_NumJoysticks"); LOAD(is_controller_, "SDL_IsGameController");
    LOAD(open_, "SDL_GameControllerOpen"); LOAD(close_, "SDL_GameControllerClose");
    LOAD(attached_, "SDL_GameControllerGetAttached");
    LOAD(get_button_, "SDL_GameControllerGetButton");
    LOAD(get_axis_, "SDL_GameControllerGetAxis");
    LOAD(name_, "SDL_GameControllerName"); LOAD(pump_, "SDL_PumpEvents");
#undef LOAD
    // SDL desktop runtime dynamically loaded: no SDL2-dev required.
    ready_ = init_(SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK) == 0;
    if(ready_) poll();
}
Gamepad::~Gamepad() {
    if(controller_ && close_) close_(controller_);
    if(ready_ && quit_) quit_(SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK);
    if(lib_) dlclose(lib_);
}
void Gamepad::poll() {
    if(!ready_) return;
    pump_();
    if(controller_ && !attached_(controller_)) {
        close_(controller_); controller_ = nullptr;
        before_.fill(false); now_.fill(false);
    }
    // Automatically detect first available compatible gamepad, including hot-plug.
    if(!controller_ && (++reconnect_counter_ % 6u) == 0) {
        for(int i = 0, n = num_(); i < n; ++i) {
            if(is_controller_(i) && (controller_ = open_(i))) break;
        }
        before_.fill(false);
        now_.fill(false);
    }
    before_ = now_;
    if(controller_) for(int b = 0; b < 15; ++b) now_[b] = get_button_(controller_, b) != 0;
    else now_.fill(false);
}
bool Gamepad::button(int index) const { return controller_ && index>=0 && index<15 && now_[index]; }
int Gamepad::newly_pressed_button() const {
    if(!controller_) return -1;
    for(int b=0;b<15;++b) if(now_[b] && !before_[b]) return b;
    return -1;
}
bool Gamepad::axis_direction(int b) const {
    if(!controller_) return false;
    const int16_t x = get_axis_(controller_, 0), y = get_axis_(controller_,1);
    // Default D-pad bindings can also be activated by the left analog stick.
    return (b==14 && x>15000) || (b==13 && x<-15000) ||
           (b==11 && y<-15000) || (b==12 && y>15000);
}
std::string Gamepad::device_name() const {
    if(!controller_) return "No gamepad connected (keyboard active)";
    const char* n = name_(controller_);
    return std::string("Gamepad active: ") + (n ? n : "Controller");
}
}
