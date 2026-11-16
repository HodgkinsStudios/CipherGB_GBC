// CipherGB — Created by Jacob Hodgkins
// Standalone X11 integration test; runs against actual frontend in xvfb.
#include <X11/Xlib.h>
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
int main() {
    Display* d=XOpenDisplay(nullptr);
    if(!d) {std::cerr<<"No X11 DISPLAY\n";return 1;}
    Window root=DefaultRootWindow(d);
    Window main=wait_window(d,root,"CipherGB_GBC",true);
    if(!main) {std::cerr<<"Main window missing\n";return 2;}
    click(d,main,88,20); // Config
    click(d,main,92,56); // Controller
    Window settings=wait_window(d,root,"CipherGB_GBC",true,true);
    if(!settings) {std::cerr<<"Controller window missing\n";return 3;}
    click(d,settings,349,445); // Save
    if(wait_window(d,root,"CipherGB_GBC",false,true)!=0 ||
       find_window(d,root,"CipherGB_GBC",true)) {
       std::cerr<<"Save did not close controller\n";return 4;
    }
    click(d,main,88,20); // Config again
    click(d,main,92,56); // Controller again
    settings=wait_window(d,root,"CipherGB_GBC",true,true);
    if(!settings){std::cerr<<"Could not reopen controller\n";return 5;}
    click(d,settings,530,445); // Return without save
    if(find_window(d,root,"CipherGB_GBC",true)) {
       std::cerr<<"Return did not close controller\n";return 6;
    }
    click(d,main,22,20); // File
    click(d,main,26,121); // Exit
    std::cout<<"CP04 GUI Save/Return controller modal smoke test: PASS\n";
    XCloseDisplay(d);
    return 0;
}
