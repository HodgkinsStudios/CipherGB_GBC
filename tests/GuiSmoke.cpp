#include "GuiV04Layout.hpp"
// CipherGB — Created by Jacob Hodgkins
// Standalone X11 integration test; runs against actual frontend in xvfb.
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <fstream>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
Window find_window(Display* d, Window root, const std::string& token, bool controller=false) {
    Window rr=0,parent=0,*children=nullptr;
    unsigned n=0;
    if(!XQueryTree(d,root,&rr,&parent,&children,&n)) return 0;
    Window result=0;
    for(unsigned i=0;i<n;++i) {
        char* name=nullptr;
        if(XFetchName(d,children[i],&name)&&name) {
            if(std::string(name)==token){
                XWindowAttributes attr{};
                if(XGetWindowAttributes(d,children[i],&attr) &&
                   (controller ? (attr.width==730 && attr.height==490) :
                                 (attr.width!=730 || attr.height!=490)))result=children[i];
            }
            XFree(name);
        }
        if(!result) result=find_window(d,children[i],token,controller);
        if(result) break;
    }
    if(children) XFree(children);
    return result;
}
Window wait_window(Display* d,Window root,const std::string& token,bool present,bool controller=false) {
    for(int i=0;i<50;++i) {
        auto w=find_window(d,root,token,controller);
        if(bool(w)==present) return w;
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
    }
    return 0;
}
void click(Display* d,Window w,int x,int y) {
    XEvent event{};
    event.xbutton.type=ButtonPress;
    event.xbutton.display=d;
    event.xbutton.window=w;
    event.xbutton.root=DefaultRootWindow(d);
    event.xbutton.button=Button1;
    event.xbutton.same_screen=True;
    event.xbutton.x=x;
    event.xbutton.y=y;
    XSendEvent(d,w,False,ButtonPressMask,&event);
    XFlush(d);
    std::this_thread::sleep_for(std::chrono::milliseconds(80));
}
void key(Display* d,Window w,KeySym sym){XEvent e{};e.xkey.type=KeyPress;e.xkey.display=d;e.xkey.window=w;e.xkey.root=DefaultRootWindow(d);e.xkey.same_screen=True;e.xkey.keycode=XKeysymToKeycode(d,sym);XSendEvent(d,w,False,KeyPressMask,&e);XFlush(d);std::this_thread::sleep_for(std::chrono::milliseconds(100));}
std::pair<unsigned long,int> first_binding(bool gbc=false){std::ifstream f(std::string(getenv("XDG_DATA_HOME"))+(gbc?"/HodgkinsStudios/CipherGB_GBC/Settings/controls_gbc.cfg":"/HodgkinsStudios/CipherGB_GBC/Settings/controls.cfg"));std::string header;unsigned long k=999;int pad=-99;f>>header>>k>>pad;return {k,pad};}
int main(){
 Display* d=XOpenDisplay(nullptr);if(!d)return 1;Window root=DefaultRootWindow(d),w=wait_window(d,root,"CipherGB_GBC",true);if(!w)return 2;
 auto at=[&](int x,int y){click(d,w,x,y);};auto controller=[&](){gui04::menu(at,3,1);};
 controller();at(450,170);key(d,w,XK_q);at(230,104);at(450,170);key(d,w,XK_w);at(800,665);
 if(first_binding().first!=XK_q||first_binding(true).first!=XK_w){std::cerr<<"Save failed\n";return 3;}
 controller();at(450,170);at(620,665);at(800,665);
 if(first_binding().first!=0){std::cerr<<"Unassign failed\n";return 4;}
 controller();at(430,665);at(990,665);
 if(first_binding().first!=0){std::cerr<<"Return unexpectedly saved\n";return 5;}
 controller();at(430,665);at(800,665);
 if(first_binding().first!=XK_Right){std::cerr<<"Reset defaults failed\n";return 6;}
 gui04::menu(at,0,3);std::cout<<"Controller tab remap / unassign / save / discard / reset PASS\n";XCloseDisplay(d);return 0;
}
