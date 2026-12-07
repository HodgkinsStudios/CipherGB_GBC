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
 if(version!="CipherGB_GBC_options_v4")return {-1,-1};
 return {boot,pal};
}
static void expect(bool ok,const char* what){
 if(!ok){std::cerr<<"FAIL: "<<what<<"\n";std::exit(10);}
}
int main(){
 Display* d=XOpenDisplay(nullptr);expect(d!=nullptr,"X display");Window w=None;
 for(int i=0;i<80&&!w;++i){w=find_named(d,DefaultRootWindow(d),1100);std::this_thread::sleep_for(std::chrono::milliseconds(50));}
 expect(w!=None,"exact application title");std::this_thread::sleep_for(std::chrono::milliseconds(400));
 // The palette submenu is disabled until boot-GB-in-GBC is selected.
 click(d,w,340,20);click(d,w,340,118);expect(prefs()==std::pair<int,int>(-1,-1),"disabled palette is inert");
 click(d,w,340,89);expect(prefs()==std::pair<int,int>(1,0),"first palette selected by default");
 // Select through Hardware panel (same underlying 12 exclusive presets).
 click(d,w,340,20);click(d,w,340,118);click(d,w,760,38+2*32+3*32+16);expect(prefs()==std::pair<int,int>(1,3),"palette selected and saved");
 click(d,w,22,20);click(d,w,24,88);std::this_thread::sleep_for(std::chrono::milliseconds(500));
 const unsigned long pastel=pixel(d,w,550,330);std::cerr<<"Pastel pixel: "<<std::hex<<pastel<<std::dec<<"\n";expect((pastel&0xffff00ul)==0xffff00ul&&(pastel&255ul)>130ul,"Pastel framebuffer recolored");
 XResizeWindow(d,w,1103,777);XFlush(d);std::this_thread::sleep_for(std::chrono::milliseconds(350));
 // 4x 160x144 image centered in 1103 x 709 available area.
 const int left=(1103-640)/2,top=38+(709-576)/2;
 for(const auto& pt:std::vector<std::pair<int,int>>{{left,top},{left+639,top},{left,top+575},{left+639,top+575}})expect(pixel(d,w,pt.first,pt.second)==pastel,"nearest-neighbor image edges");
 expect(pixel(d,w,1,400)==0x0a0e16,"centered default preserves aspect ratio");
 click(d,w,340,20);click(d,w,340,118);click(d,w,760,38+2*32+11*32+16);expect(prefs()==std::pair<int,int>(1,11),"last palette persists");
 std::this_thread::sleep_for(std::chrono::milliseconds(400));expect(pixel(d,w,550,400)==0,"inverted palette applied live");
 click(d,w,22,20);click(d,w,25,88);std::this_thread::sleep_for(std::chrono::milliseconds(300));expect(pixel(d,w,550,400)==0,"palette survives reset");
 click(d,w,340,20);click(d,w,340,89);expect(prefs()==std::pair<int,int>(0,11),"disabled boot mode retains palette");
 click(d,w,340,20);click(d,w,340,118);expect(prefs()==std::pair<int,int>(0,11),"disabled palette cannot change selection");
 click(d,w,22,20);click(d,w,24,182);std::cout<<"X11 title, palette gating, exclusivity, live palette, aspect ratio and resize PASS\n";XCloseDisplay(d);
}
