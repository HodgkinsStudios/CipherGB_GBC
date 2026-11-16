// CipherGB — Created by Jacob Hodgkins
#pragma once
#include <array>
#include <cstdint>
#include <string>
namespace cipher {
class Gamepad {
public:
    Gamepad();
    ~Gamepad();
    Gamepad(const Gamepad&) = delete;
    Gamepad& operator=(const Gamepad&) = delete;
    void poll();
    bool connected() const { return controller_ != nullptr; }
    std::string device_name() const;
    bool button(int index) const;
    int newly_pressed_button() const;
    bool axis_direction(int pad_button) const;
private:
    void* lib_ = nullptr;
    void* controller_ = nullptr;
    bool ready_ = false;
    std::array<bool, 15> now_{};
    std::array<bool, 15> before_{};
    unsigned int reconnect_counter_ = 0;
    int (*init_)(uint32_t) = nullptr;
    void (*quit_)(uint32_t) = nullptr;
    int (*num_)(void) = nullptr;
    int (*is_controller_)(int) = nullptr;
    void* (*open_)(int) = nullptr;
    void (*close_)(void*) = nullptr;
    int (*attached_)(void*) = nullptr;
    uint8_t (*get_button_)(void*,int) = nullptr;
    int16_t (*get_axis_)(void*,int) = nullptr;
    const char* (*name_)(void*) = nullptr;
    void (*pump_)(void) = nullptr;
};
}
