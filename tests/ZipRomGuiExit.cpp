#include "GuiV04Layout.hpp"
// CipherGB_GBC — HodgkinsStudios. Terminate a real X11 frontend cleanly.
#include <X11/Xlib.h>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
Window find_game_window(Display* d, Window parent){
    Window root=0,above=0,*children=nullptr;unsigned count=0;
    if(!XQueryTree(d,parent,&root,&above,&children,&count))return 0;
    Window chosen=0;
    for(unsigned i=0;i<count;++i){
        char* name=nullptr;
        if(XFetchName(d,children[i],&name)&&name){
            if(std::string(name).find("CipherGB_GBC")!=std::string::npos)chosen=children[i];
            XFree(name);
        }
        if(!chosen)chosen=find_game_window(d,children[i]);
        if(chosen)break;
    }
    if(children)XFree(children);
    return chosen;
}
void click(Display* d,Window w,int x,int y){
    XEvent e{};e.xbutton.type=ButtonPress;e.xbutton.display=d;e.xbutton.window=w;
    e.xbutton.root=DefaultRootWindow(d);e.xbutton.button=Button1;e.xbutton.same_screen=True;
    e.xbutton.x=x;e.xbutton.y=y;
    XSendEvent(d,w,False,ButtonPressMask,&e);XFlush(d);
}
int main(){
    Display* d=XOpenDisplay(nullptr);
    if(!d){std::cerr<<"No X11 DISPLAY\n";return 2;}
    Window w=0;
    for(int i=0;i<80&&!w;++i){w=find_game_window(d,DefaultRootWindow(d));
        if(!w)std::this_thread::sleep_for(std::chrono::milliseconds(25));}
    if(!w){std::cerr<<"Game frontend not found\n";XCloseDisplay(d);return 3;}
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    click(d,w,gui04::menuX(0),14);std::this_thread::sleep_for(std::chrono::milliseconds(80));
    click(d,w,gui04::menuX(0),gui04::rowY(3));std::this_thread::sleep_for(std::chrono::milliseconds(50));
    XCloseDisplay(d);return 0;
}
