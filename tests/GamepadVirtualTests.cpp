// Real SDL2 virtual joystick, no physical controller required. Runtime optional.
#include "Gamepad.hpp"
#include <dlfcn.h>
#include <iostream>
#include <cstdlib>
#include <cstdint>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<'\n';std::exit(1);}}
int main(){auto lib=dlopen("libSDL2-2.0.so.0",RTLD_NOW|RTLD_LOCAL);if(!lib)return 77;
#define SYM(name,type) auto name=reinterpret_cast<type>(dlsym(lib,"SDL_" #name));if(!name)return 77
 SYM(InitSubSystem,int(*)(uint32_t));SYM(QuitSubSystem,void(*)(uint32_t));SYM(JoystickAttachVirtual,int(*)(int,int,int,int));SYM(JoystickDetachVirtual,int(*)(int));SYM(JoystickOpen,void*(*)(int));SYM(JoystickClose,void(*)(void*));SYM(JoystickSetVirtualButton,int(*)(void*,int,uint8_t));SYM(JoystickSetVirtualAxis,int(*)(void*,int,int16_t));SYM(JoystickSetVirtualHat,int(*)(void*,int,uint8_t));SYM(NumJoysticks,int(*)());
#undef SYM
 if(InitSubSystem(0x2200)||NumJoysticks()!=0)return 77;int i=JoystickAttachVirtual(0,2,8,1);check(i>=0,"attach failed");void*j=JoystickOpen(i);check(j,"open failed");{
 cipher::Gamepad pad;for(int n=0;n<12;++n)pad.poll();check(pad.connected(),"no virtual joystick");check(JoystickSetVirtualButton(j,2,1)==0,"button setup");pad.poll();check(pad.button(102)&&pad.newly_pressed_button()==102,"raw button missing");pad.poll();check(pad.newly_pressed_button()==-1,"held button repeated");check(JoystickSetVirtualAxis(j,0,-20000)==0,"axis setup");pad.poll();check(pad.button(600)&&pad.newly_pressed_button()==600&&pad.axis_direction(13),"raw axis missing");check(JoystickSetVirtualHat(j,0,2)==0,"hat setup");pad.poll();check(pad.button(701)&&pad.button(14)&&pad.newly_pressed_button()==701,"raw hat missing");int k=JoystickAttachVirtual(0,2,8,1);check(k>=0,"second attach");pad.next_device();check(pad.connected()&&!pad.button(102),"device switch failed");check(JoystickDetachVirtual(k)==0,"second detach");for(int n=0;n<12;++n)pad.poll();check(pad.connected()&&pad.button(102),"reconnect failed");check(JoystickDetachVirtual(i)==0,"detach failed");for(int n=0;n<12;++n)pad.poll();check(!pad.connected(),"disconnect failed");}
 JoystickClose(j);QuitSubSystem(0x2200);dlclose(lib);std::cout<<"SDL2 virtual joystick button/axis/hat, selection and hotplug PASS\n";
}
