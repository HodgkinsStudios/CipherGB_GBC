#pragma once
#include "../src/frontend/DesktopStyle.hpp"
#include <array>
namespace gui04 {
inline int menuX(int index){const std::array<const char*,6> labels{{"File","Emulation","View","Settings","Tools","Help"}};int x=5;for(int i=0;i<index;++i)x+=cipher::desktop::textWidth(labels[i],2)+24;return x+12;}
inline int rowY(int i){return 29+26*i+13;}
// Menu actions and Preferences controls use independent real X11 click paths.
template<class Click> void menu(Click click,int index,int row){click(menuX(index),14);click(menuX(index),rowY(row));}
template<class Click> void pref(Click click,int category){menu(click,3,0);click(80,116+35*category);}
template<class Click> void boot(Click click){pref(click,4);click(350,188);click(990,665);}
template<class Click> void record(Click click,int row){menu(click,4,0);int x=menuX(4)-12+220+12;click(x,rowY(row)+1);}
}
