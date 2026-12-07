// CipherGB — Created by Jacob Hodgkins
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace cipher {
// Existing mapped buttons 0..14 remain unchanged; negative is unbound.
// Additional codes distinguish raw joystick buttons, axes and hats.
inline bool valid_pad_binding(int n){return n==-1||(n>=0&&n<15)||(n>=100&&n<356)||(n>=500&&n<512)||(n>=600&&n<664)||(n>=700&&n<764);}
class Gamepad {
public:
 Gamepad();~Gamepad();Gamepad(const Gamepad&)=delete;Gamepad& operator=(const Gamepad&)=delete;
 void poll();void next_device();bool connected()const{return joystick_!=nullptr;}
 std::string device_name()const;bool button(int index)const;int newly_pressed_button()const;bool axis_direction(int pad_button)const;
private:
 void* lib_=nullptr,*controller_=nullptr,*joystick_=nullptr;bool ready_=false;int device_index_=-1;
 std::vector<int> now_,before_;unsigned reconnect_counter_=0;
 bool open_device(int index);void close_device();void sample();
 int (*init_)(uint32_t)=nullptr;void (*quit_)(uint32_t)=nullptr;int (*num_)()=nullptr;int (*is_controller_)(int)=nullptr;
 void* (*open_)(int)=nullptr;void (*close_)(void*)=nullptr;uint8_t (*get_button_)(void*,int)=nullptr;int16_t (*get_axis_)(void*,int)=nullptr;const char* (*name_)(void*)=nullptr;
 void* (*get_joystick_)(void*)=nullptr;void* (*joy_open_)(int)=nullptr;void (*joy_close_)(void*)=nullptr;int (*joy_attached_)(void*)=nullptr;
 int (*joy_buttons_)(void*)=nullptr;int (*joy_axes_)(void*)=nullptr;int (*joy_hats_)(void*)=nullptr;uint8_t (*joy_button_)(void*,int)=nullptr;int16_t (*joy_axis_)(void*,int)=nullptr;uint8_t (*joy_hat_)(void*,int)=nullptr;const char* (*joy_name_)(void*)=nullptr;
 int32_t (*instance_)(void*)=nullptr;int32_t (*device_instance_)(int)=nullptr;void (*pump_)()=nullptr;
};
}
