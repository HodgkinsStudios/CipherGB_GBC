// CipherGB — Created by Jacob Hodgkins
#include "Controls.hpp"
#include <cstdlib>
#define assert(expr) do { if(!(expr)) { std::cerr << "ASSERTION FAILED " << __FILE__ << ":" << __LINE__ << ": " << #expr << "\n"; std::exit(1); } } while(0)
#include <cstdlib>
#include <filesystem>
#include <iostream>
int main() {
    std::filesystem::path tmp = std::filesystem::temp_directory_path()/"cipher_gb_cp04_controls_test";
    std::filesystem::remove_all(tmp);
    assert(setenv("XDG_CONFIG_HOME",tmp.c_str(),1)==0);
    auto x=cipher::ControlSettings::load();
    assert(x.keys[4]==XK_x && x.keys[5]==XK_z);
    assert(x.gamepad[4]==1 && x.gamepad[5]==0);
    x.keys[4]=XK_q;x.gamepad[4]=2;x.keys[5]=0;x.gamepad[5]=601;x.gamepad[6]=703;x.gamepad[7]=100;
    assert(x.save());
    auto y=cipher::ControlSettings::load();
    assert(y.keys[4]==XK_q && y.gamepad[4]==2);assert(y.keys[5]==0 && y.gamepad[5]==601 && y.gamepad[6]==703 && y.gamepad[7]==100);
    assert(std::filesystem::is_regular_file(cipher::ControlSettings::settings_path()));
    std::filesystem::remove_all(tmp);
    std::cout<<"CP01 controls persistence test: PASS\n";
}
