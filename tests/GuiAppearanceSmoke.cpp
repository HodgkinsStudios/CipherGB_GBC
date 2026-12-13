#include "GuiV04Layout.hpp"
// CP32 X11 integration probe. Spawn under Xvfb with the real frontend running.
// Expects a temporary synthetic DMG ROM (JP $0100) and empty XDG_DATA_HOME.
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
 const char* xdg=getenv("XDG_DATA_HOME");assert(xdg);
 std::ifstream f(std::string(xdg)+"/HodgkinsStudios/CipherGB_GBC/Settings/options.cfg");
 std::string version;int boot=-1,pal=-1;
 f>>version>>boot>>pal;
 if(version!="CipherGB_GBC_options_v5")return {-1,-1};
 return {boot,pal};
}
static void expect(bool ok,const char* what){
 if(!ok){std::cerr<<"FAIL: "<<what<<"\n";std::exit(10);}
}
int main(){
 Display* d=XOpenDisplay(nullptr);expect(d!=nullptr,"X display");Window w=None;
 for(int i=0;i<80&&!w;++i){w=find_named(d,DefaultRootWindow(d),1100);std::this_thread::sleep_for(std::chrono::milliseconds(50));}
 expect(w!=None,"exact application title");std::this_thread::sleep_for(std::chrono::milliseconds(400));
 auto at=[&](int x,int y){click(d,w,x,y);};
 gui04::pref(at,4);at(350,239);expect(prefs()==std::pair<int,int>(-1,-1),"disabled palette is inert");
 at(350,188);expect(prefs()==std::pair<int,int>(1,0),"first palette selected by default");
 at(350,266);expect(prefs()==std::pair<int,int>(1,3),"palette selected and saved");
 at(990,665);gui04::menu(at,1,1);std::this_thread::sleep_for(std::chrono::milliseconds(500));
 const unsigned long pastel=pixel(d,w,550,330);std::cerr<<"Pastel pixel: "<<std::hex<<pastel<<std::dec<<"\n";expect((pastel&0xffff00ul)==0xffff00ul&&(pastel&255ul)>130ul,"Pastel framebuffer recolored");
 XResizeWindow(d,w,1103,777);XFlush(d);std::this_thread::sleep_for(std::chrono::milliseconds(350));
 // 4x 160x144 image centered in 1103 x 725 available area.
 const int left=(1103-640)/2,top=28+(725-576)/2;
 for(const auto& pt:std::vector<std::pair<int,int>>{{left,top},{left+639,top},{left,top+575},{left+639,top+575}})expect(pixel(d,w,pt.first,pt.second)==pastel,"nearest-neighbor image edges");
 expect(pixel(d,w,1,400)==0x000000,"centered default preserves aspect ratio");
 gui04::pref(at,4);at(1000,320);expect(prefs()==std::pair<int,int>(1,11),"last palette persists");at(1000,722);
 std::this_thread::sleep_for(std::chrono::milliseconds(400));expect(pixel(d,w,550,400)==0,"inverted palette applied live");
 gui04::menu(at,1,1);std::this_thread::sleep_for(std::chrono::milliseconds(300));expect(pixel(d,w,550,400)==0,"palette survives reset");
 gui04::pref(at,4);at(350,188);expect(prefs()==std::pair<int,int>(0,11),"disabled boot mode retains palette");at(350,239);expect(prefs()==std::pair<int,int>(0,11),"disabled palette cannot change selection");at(1000,722);gui04::menu(at,0,3);std::cout<<"X11 title, palette gating, exclusivity, live palette, aspect ratio and resize PASS\n";XCloseDisplay(d);
}
