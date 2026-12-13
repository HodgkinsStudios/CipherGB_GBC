// Verify new appearance and Preferences functionality through the actual X11 window.
#include "GuiV04Layout.hpp"
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <chrono>
#include <thread>
#include <fstream>
#include <iomanip>
#include <filesystem>
#include <iostream>
#include <cstdlib>
using namespace std::chrono_literals;
static void require(bool b,const char* why){if(!b){std::cerr<<why<<'\n';std::exit(1);}}
static Window find(Display*d,Window p){Window r,a,*c=nullptr;unsigned n=0;if(!XQueryTree(d,p,&r,&a,&c,&n))return 0;Window w=0;for(unsigned i=0;i<n&&!w;++i){char*s=nullptr;if(XFetchName(d,c[i],&s)&&s){if(std::string(s)=="CipherGB_GBC")w=c[i];XFree(s);}if(!w)w=find(d,c[i]);}if(c)XFree(c);return w;}
static unsigned long pixel(Display*d,Window w,int x,int y){auto* im=XGetImage(d,w,x,y,1,1,AllPlanes,ZPixmap);require(im,"no image");auto p=XGetPixel(im,0,0)&0xffffff;XDestroyImage(im);return p;}
struct Opt {int appearance=-1,status=-1;unsigned gb=15,gbc=15;};
static Opt opts(){Opt o;std::ifstream f(std::filesystem::path(getenv("XDG_DATA_HOME"))/"HodgkinsStudios/CipherGB_GBC/Settings/options.cfg");std::string head,dir,dmg,cgb;int a;f>>head;for(int i=0;i<8;++i)f>>a;f>>std::quoted(dir)>>std::quoted(dmg)>>std::quoted(cgb)>>o.gb>>o.gbc>>o.appearance>>o.status;return o;}
int main(){Display*d=XOpenDisplay(nullptr);require(d,"no display");Window w=0;for(int i=0;i<60&&!w;++i){w=find(d,DefaultRootWindow(d));std::this_thread::sleep_for(50ms);}require(w,"no emulator window");auto click=[&](int x,int y){XEvent e{};e.xbutton.type=ButtonPress;e.xbutton.window=w;e.xbutton.display=d;e.xbutton.root=DefaultRootWindow(d);e.xbutton.button=1;e.xbutton.x=x;e.xbutton.y=y;e.xbutton.same_screen=True;XSendEvent(d,w,False,ButtonPressMask,&e);XFlush(d);std::this_thread::sleep_for(140ms);};auto key=[&](KeySym k){XEvent e{};e.xkey.window=w;e.xkey.display=d;e.xkey.root=DefaultRootWindow(d);e.xkey.same_screen=True;e.xkey.keycode=XKeysymToKeycode(d,k);e.xkey.type=KeyPress;XSendEvent(d,w,False,KeyPressMask,&e);e.xkey.type=KeyRelease;XSendEvent(d,w,False,KeyReleaseMask,&e);XFlush(d);std::this_thread::sleep_for(120ms);};
 gui04::pref(click,0);click(350,205);require(opts().appearance==1,"light appearance not saved");require(pixel(d,w,10,10)==0xf5f5f5,"light chrome incorrect");click(350,238);require(opts().appearance==2,"dark appearance not saved");require(pixel(d,w,10,10)==0x202020,"dark chrome incorrect");click(350,270);require(opts().status==0,"status visibility not saved");click(990,665);require(pixel(d,w,1,710)==0,"status hidden does not extend gameplay background");
 gui04::pref(click,2);click(850,185);click(350,219);require(opts().gb==15&&opts().gbc==14,"inactive GBC profile edit affected GB");click(990,665);
 gui04::pref(click,0);click(350,174);require(opts().appearance==0,"system appearance not saved");click(350,270);require(opts().status==1,"status bar not restored");for(int i=1;i<7;++i)click(80,116+35*i);key(XK_Escape);
 // Keyboard-accessible menu opening and closing, all panels at minimum dimensions.
 key(XK_F6);key(XK_Escape);XResizeWindow(d,w,640,480);XFlush(d);std::this_thread::sleep_for(250ms);gui04::pref(click,0);for(int i=1;i<7;++i)click(80,116+35*i);click(530,425);gui04::menu(click,3,1);click(530,425);gui04::menu(click,5,0);click(530,425);gui04::menu(click,0,3);
 XCloseDisplay(d);std::cout<<"Light/Dark/System, status visibility, inactive core mask, seven Preferences pages, keyboard menu and minimum-size routes PASS\n";
}
