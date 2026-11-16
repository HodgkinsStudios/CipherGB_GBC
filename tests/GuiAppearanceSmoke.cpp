// CP32 X11 integration probe. Spawn under Xvfb with the real frontend running.
// Expects a temporary synthetic DMG ROM (JP $0100) and empty XDG_CONFIG_HOME.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <chrono>
#include <thread>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cassert>
#include <cstdlib>
#include <vector>

static Window find_named(Display* d,Window root,int wanted_width){
 Window rr=0,parent=0,*children=nullptr;unsigned n=0;
 if(!XQueryTree(d,root,&rr,&parent,&children,&n))return None;
 Window result=None;
 for(unsigned i=0;i<n&&!result;++i){
  char* text=nullptr;
  if(XFetchName(d,children[i],&text) && text){
   if(std::string(text)=="CipherGB_GBC"){
    XWindowAttributes attr{};
    if(XGetWindowAttributes(d,children[i],&attr) &&
       (wanted_width<0 || attr.width==wanted_width))result=children[i];
   }
   XFree(text);
  }
  if(!result)result=find_named(d,children[i],wanted_width);
 }
 if(children)XFree(children);
 return result;
}
static void click(Display* d,Window w,int x,int y){
 XEvent e{};e.xbutton.type=ButtonPress;e.xbutton.display=d;e.xbutton.window=w;
 e.xbutton.root=DefaultRootWindow(d);e.xbutton.same_screen=True;
 e.xbutton.button=Button1;e.xbutton.x=x;e.xbutton.y=y;
 assert(XSendEvent(d,w,False,ButtonPressMask,&e));XFlush(d);
 std::this_thread::sleep_for(std::chrono::milliseconds(130));
}
static unsigned long pixel(Display* d,Window w,int x,int y){
 XImage* image=XGetImage(d,w,x,y,1,1,AllPlanes,ZPixmap);
 if(!image)return 0xfffffffful;
 const unsigned long result=XGetPixel(image,0,0)&0xfffffful;
 XDestroyImage(image);return result;
}
static std::pair<int,int> prefs(){
 const char* xdg=getenv("XDG_CONFIG_HOME");assert(xdg);
 std::ifstream f(std::string(xdg)+"/CipherGB_GBC/options.cfg");
 std::string version;int boot=-1,pal=-1;
 f>>version>>boot>>pal;
 if(version!="CipherGB_GBC_options_v2")return {-1,-1};
 return {boot,pal};
}
static void expect(bool ok,const char* what){
 if(!ok){std::cerr<<"FAIL: "<<what<<"\n";std::exit(10);}
}
int main(){
 Display* d=XOpenDisplay(nullptr);expect(d!=nullptr,"X display");
 Window w=None;
 for(int i=0;i<80&&!w;++i){w=find_named(d,DefaultRootWindow(d),760);std::this_thread::sleep_for(std::chrono::milliseconds(50));}
 expect(w!=None,"exact application title");
 std::this_thread::sleep_for(std::chrono::milliseconds(350));
 // Must not enter a disabled palette submenu.
 click(d,w,89,20);click(d,w,105,118);
 expect(prefs()==std::pair<int,int>(-1,-1),"disabled palette is inert");
 // Enable boot-GB-in-GBC, then select palette #3 (Down/Pastel).
 click(d,w,89,20);click(d,w,100,89);
 expect(prefs()==std::pair<int,int>(1,0),"first palette selected by default");
 click(d,w,89,20);click(d,w,100,118);click(d,w,392,102+3*24+12);
 expect(prefs()==std::pair<int,int>(1,3),"exactly one palette selected and saved");
 // Switch the running DMG ROM to GBC compatibility on reset.
 click(d,w,22,20);click(d,w,24,88);
 std::this_thread::sleep_for(std::chrono::milliseconds(500));
 const unsigned long pastel=pixel(d,w,1,180);
 expect((pastel&0xffff00ul)==0xffff00ul && (pastel&255ul)>130ul,"Pastel framebuffer recolored");
 // Exercise resize and every edge of the black content area.
 XResizeWindow(d,w,1103,777);XFlush(d);
 std::this_thread::sleep_for(std::chrono::milliseconds(350));
 for(const auto& pt: std::vector<std::pair<int,int>>{{1,39},{1101,39},{1,400},{1101,400},{1,747},{1101,747}})
  expect(pixel(d,w,pt.first,pt.second)==pastel,"game image fills resized viewport edge");
 // Inverted palette #11 must be selectable and immediately affect live video.
 click(d,w,89,20);click(d,w,105,118);click(d,w,392,102+11*24+12);
 expect(prefs()==std::pair<int,int>(1,11),"last palette persists");
 std::this_thread::sleep_for(std::chrono::milliseconds(400));
 expect(pixel(d,w,1,400)==0x000000ul,"inverted palette applied without reset");
 click(d,w,22,20);click(d,w,25,88);
 std::this_thread::sleep_for(std::chrono::milliseconds(300));
 expect(pixel(d,w,1,400)==0x000000ul,"palette survives reset");
 // Disabling the boot option hides the submenu and retains selection.
 click(d,w,89,20);click(d,w,110,89);
 expect(prefs()==std::pair<int,int>(0,11),"disabled boot mode retains palette");
 click(d,w,89,20);click(d,w,110,118);
 expect(prefs()==std::pair<int,int>(0,11),"disabled palette cannot change selection");
 // Controller window must also have precisely the ASCII application title.
 click(d,w,89,20);click(d,w,97,55);
 Window controller=None;
 for(int i=0;i<40&&!controller;++i){controller=find_named(d,DefaultRootWindow(d),730);std::this_thread::sleep_for(std::chrono::milliseconds(50));}
 expect(controller!=None,"exact controller window title");
 click(d,controller,540,445);
 click(d,w,22,20);click(d,w,24,120);
 std::cout<<"CP32 X11 exact titles, menu gating, exclusive palette, live palette, resizing PASS\n";
 XCloseDisplay(d);
}
