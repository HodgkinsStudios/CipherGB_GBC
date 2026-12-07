// CipherGB — Created by Jacob Hodgkins
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <X11/keysym.h>
namespace cipher {
constexpr int kButtonCount = 8;
constexpr int kActionCount = 10;
constexpr const char* kButtonLabels[kActionCount] = {"Right", "Left", "Up", "Down", "A", "B", "Select", "Start", "Rewind", "Fast Forward"};
struct ControlSettings {
    std::array<unsigned long, kActionCount> keys{};
    std::array<int, kActionCount> gamepad{}; // mapped buttons, axes or raw joystick binding codes
    static ControlSettings defaults();
    static std::string settings_path(bool gbc=false);
    bool save(bool gbc=false) const;
    static ControlSettings load(bool gbc=false);
};
std::string key_name(unsigned long k);
std::string gamepad_name(int n);
}
