// CipherGB — Created by Jacob Hodgkins
#include "Gamepad.hpp"
#include <dlfcn.h>
#include <algorithm>
namespace cipher {
namespace {constexpr uint32_t SDL_INIT_JOYSTICK=0x200,SDL_INIT_GAMECONTROLLER=0x2000;constexpr int axis_threshold=15000;}
Gamepad::Gamepad(){
 lib_=dlopen("libSDL2-2.0.so.0",RTLD_NOW|RTLD_LOCAL);if(!lib_)lib_=dlopen("libSDL2.so",RTLD_NOW|RTLD_LOCAL);if(!lib_)return;
#define LOAD(field,symbol) field=reinterpret_cast<decltype(field)>(dlsym(lib_,symbol));if(!field)return
 LOAD(init_,"SDL_InitSubSystem");LOAD(quit_,"SDL_QuitSubSystem");LOAD(num_,"SDL_NumJoysticks");LOAD(is_controller_,"SDL_IsGameController");LOAD(open_,"SDL_GameControllerOpen");LOAD(close_,"SDL_GameControllerClose");LOAD(get_button_,"SDL_GameControllerGetButton");LOAD(get_axis_,"SDL_GameControllerGetAxis");LOAD(name_,"SDL_GameControllerName");LOAD(get_joystick_,"SDL_GameControllerGetJoystick");
 LOAD(joy_open_,"SDL_JoystickOpen");LOAD(joy_close_,"SDL_JoystickClose");LOAD(joy_attached_,"SDL_JoystickGetAttached");LOAD(joy_buttons_,"SDL_JoystickNumButtons");LOAD(joy_axes_,"SDL_JoystickNumAxes");LOAD(joy_hats_,"SDL_JoystickNumHats");LOAD(joy_button_,"SDL_JoystickGetButton");LOAD(joy_axis_,"SDL_JoystickGetAxis");LOAD(joy_hat_,"SDL_JoystickGetHat");LOAD(joy_name_,"SDL_JoystickName");LOAD(instance_,"SDL_JoystickInstanceID");LOAD(device_instance_,"SDL_JoystickGetDeviceInstanceID");LOAD(pump_,"SDL_PumpEvents");
#undef LOAD
 ready_=init_(SDL_INIT_GAMECONTROLLER|SDL_INIT_JOYSTICK)==0;if(ready_)poll();
}
Gamepad::~Gamepad(){close_device();if(ready_&&quit_)quit_(SDL_INIT_GAMECONTROLLER|SDL_INIT_JOYSTICK);if(lib_)dlclose(lib_);}
void Gamepad::close_device(){if(controller_&&close_)close_(controller_);else if(joystick_&&joy_close_)joy_close_(joystick_);controller_=joystick_=nullptr;device_index_=-1;now_.clear();before_.clear();}
bool Gamepad::open_device(int index){
 if(index<0||index>=num_())return false;
 void* c=is_controller_(index)?open_(index):nullptr;void* j=c?get_joystick_(c):joy_open_(index);if(!j){if(c)close_(c);return false;}
 close_device();controller_=c;joystick_=j;device_index_=index;sample();before_=now_;return true;
}
void Gamepad::sample(){
 now_.clear();if(!joystick_)return;
 if(controller_){for(int i=0;i<15;++i)if(get_button_(controller_,i))now_.push_back(i);for(int i=0;i<6;++i){auto v=get_axis_(controller_,i);if(v<-axis_threshold)now_.push_back(500+i*2);else if(v>axis_threshold)now_.push_back(501+i*2);}}
 else {for(int i=0;i<std::min(256,joy_buttons_(joystick_));++i)if(joy_button_(joystick_,i))now_.push_back(100+i);for(int i=0;i<std::min(32,joy_axes_(joystick_));++i){auto v=joy_axis_(joystick_,i);if(v<-axis_threshold)now_.push_back(600+i*2);else if(v>axis_threshold)now_.push_back(601+i*2);}for(int i=0;i<std::min(16,joy_hats_(joystick_));++i){auto v=joy_hat_(joystick_,i);for(int b=0;b<4;++b)if(v&(1<<b))now_.push_back(700+i*4+b);}}
}
void Gamepad::poll(){
 if(!ready_)return;pump_();if(joystick_&&!joy_attached_(joystick_))close_device();
 if(!joystick_&&(++reconnect_counter_%6==0)){for(int i=0,n=num_();i<n;++i)if(is_controller_(i)&&open_device(i))return;for(int i=0,n=num_();i<n;++i)if(open_device(i))return;}
 before_=now_;sample();
}
void Gamepad::next_device(){if(!ready_)return;pump_();const int n=num_();if(n<=0)return;int index=-1;if(joystick_)for(int i=0;i<n;++i)if(device_instance_(i)==instance_(joystick_)){index=i;break;}for(int step=1;step<=n;++step)if(open_device((index+step)%n))return;}
bool Gamepad::button(int index)const{
 if(!joystick_||index<0)return false;
 if(!controller_&&index>=0&&index<15){ // sensible defaults on unmapped joysticks: hat 0 and first buttons
  if(index>=11){int b=index==11?0:index==12?2:index==13?3:1;return joy_hats_(joystick_)>0&&(joy_hat_(joystick_,0)&(1<<b));}
  return index<joy_buttons_(joystick_)&&joy_button_(joystick_,index);
 }
 return std::find(now_.begin(),now_.end(),index)!=now_.end();
}
int Gamepad::newly_pressed_button()const{for(int id:now_)if(std::find(before_.begin(),before_.end(),id)==before_.end())return id;return -1;}
bool Gamepad::axis_direction(int b)const{
 if(!joystick_)return false;int16_t x=0,y=0;if(controller_){x=get_axis_(controller_,0);y=get_axis_(controller_,1);}else if(joy_axes_(joystick_)>=2){x=joy_axis_(joystick_,0);y=joy_axis_(joystick_,1);}
 return (b==14&&x>axis_threshold)||(b==13&&x<-axis_threshold)||(b==11&&y<-axis_threshold)||(b==12&&y>axis_threshold);
}
std::string Gamepad::device_name()const{if(!joystick_)return "No gamepad (keyboard active)";const char* n=controller_?name_(controller_):joy_name_(joystick_);return std::string(n?n:"Controller")+(controller_?" (Mapped)":" (Joystick)");}
}
