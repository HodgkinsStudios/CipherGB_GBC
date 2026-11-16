// CipherGB — Created by Jacob Hodgkins
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <X11/keysym.h>
namespace cipher {
constexpr int kButtonCount = 8;
constexpr const char* kButtonLabels[kButtonCount] = {"Right", "Left", "Up", "Down", "A", "B", "Select", "Start"};
struct ControlSettings {
    std::array<unsigned long, kButtonCount> keys{};
    std::array<int, kButtonCount> gamepad{}; // SDL controller button indices 0-14
    static ControlSettings defaults();
    static std::string settings_path();
    bool save() const;
    static ControlSettings load();
};
std::string key_name(unsigned long k);
std::string gamepad_name(int n);
}
