#include "GuiV04Layout.hpp"
// Integration: independent audio masks, recording interlocks, actual frame rewind and fast-forward.
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <chrono>
#include <thread>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <cstdlib>
#include <regex>
#include <string>
#include <vector>
namespace fs=std::filesystem;
using namespace std::chrono_literals;
static void check(bool ok,const char* why){if(!ok){std::cerr<<why<<'\n';std::exit(1);}}
static Window find(Display*d,Window p){Window r,a,*c=nullptr;unsigned n=0;if(!XQueryTree(d,p,&r,&a,&c,&n))return 0;Window w=0;for(unsigned i=0;i<n&&!w;++i){char*s=nullptr;if(XFetchName(d,c[i],&s)&&s){if(std::string(s)=="CipherGB_GBC")w=c[i];XFree(s);}if(!w)w=find(d,c[i]);}if(c)XFree(c);return w;}
struct Opt{int boot=0,pal=0,speed=100,mute=0,toast=1,timer=0,keyboard=0,legacy=0;unsigned gb=15,gbc=15;std::string dir,dmg,cgb;};
static Opt opts(){Opt o;std::ifstream f(fs::path(getenv("XDG_DATA_HOME"))/"HodgkinsStudios/CipherGB_GBC/Settings/options.cfg");std::string version;f>>version>>o.boot>>o.pal>>o.speed>>o.mute>>o.toast>>o.timer>>o.keyboard>>o.legacy>>std::quoted(o.dir)>>std::quoted(o.dmg)>>std::quoted(o.cgb)>>o.gb>>o.gbc;return o;}
int main(){Display*d=XOpenDisplay(nullptr);check(d,"no display");Window w=0;for(int i=0;i<60&&!w;++i){w=find(d,DefaultRootWindow(d));std::this_thread::sleep_for(50ms);}check(w,"no emulator window");auto click=[&](int x,int y){XEvent e{};e.xbutton.type=ButtonPress;e.xbutton.window=w;e.xbutton.display=d;e.xbutton.root=DefaultRootWindow(d);e.xbutton.button=1;e.xbutton.x=x;e.xbutton.y=y;e.xbutton.same_screen=True;XSendEvent(d,w,False,ButtonPressMask,&e);XFlush(d);std::this_thread::sleep_for(120ms);};auto key=[&](KeySym k,int type){XEvent e{};e.xkey.display=d;e.xkey.window=w;e.xkey.root=DefaultRootWindow(d);e.xkey.same_screen=True;e.xkey.keycode=XKeysymToKeycode(d,k);e.xkey.type=type;XSendEvent(d,w,False,type==KeyPress?KeyPressMask:KeyReleaseMask,&e);XFlush(d);};auto tap=[&](KeySym k){key(k,KeyPress);key(k,KeyRelease);std::this_thread::sleep_for(160ms);};auto audio=[&](int ch){gui04::pref(click,2);click(350,215+32*ch);click(990,665);};
 // Active GB menu uses its own mask; switching to CGB does not copy it.
 audio(0);check(opts().gb==14&&opts().gbc==15,"GB audio mask not independently persisted");
 gui04::boot(click);tap(XK_F5);audio(2);check(opts().gb==14&&opts().gbc==11,"GBC audio mask not independently persisted");
 gui04::boot(click);tap(XK_F5);audio(0);check(opts().gb==15&&opts().gbc==11,"GB audio mask restore wrong");
 // Enable timer, start record; all five recording commands are inert until stop.
 gui04::record(click,3);check(opts().timer==1,"timer not enabled");
 gui04::record(click,0);std::this_thread::sleep_for(300ms);
 gui04::record(click,0);{int x=gui04::menuX(4)-12+220+12;for(int i=2;i<6;++i)click(x,gui04::rowY(i)+1); }check(opts().timer==1&&opts().toast==1&&opts().dir.empty(),"recording lock changed settings");
 click(gui04::menuX(4)-12+220+12,gui04::rowY(1)+1);std::this_thread::sleep_for(100ms);
 gui04::record(click,1); // stopped: inert, menu stays open
 click(gui04::menuX(4)-12+220+12,gui04::rowY(3)+1);check(opts().timer==0,"timer not re-enabled after recording");
 auto videos=fs::path(getenv("XDG_DATA_HOME"))/"HodgkinsStudios/CipherGB_GBC/Videos";int count=0;for(auto& p:fs::directory_iterator(videos))if(p.path().extension()==".avi"){++count;std::ifstream f(p.path(),std::ios::binary);std::string bytes((std::istreambuf_iterator<char>(f)),{});check(bytes.find("idx1")!=std::string::npos,"recording not finalized");}check(count==1,"recording interlock allowed extra video");
 // Hold transport controls on both models. Log reports actual core frame counters.
 std::this_thread::sleep_for(1300ms);key(XK_Tab,KeyPress);std::this_thread::sleep_for(1250ms);key(XK_Tab,KeyRelease);std::this_thread::sleep_for(300ms);key(XK_grave,KeyPress);std::this_thread::sleep_for(380ms);key(XK_grave,KeyRelease);std::this_thread::sleep_for(200ms);
 gui04::boot(click);tap(XK_F5);std::this_thread::sleep_for(1250ms);key(XK_grave,KeyPress);std::this_thread::sleep_for(350ms);key(XK_grave,KeyRelease);std::this_thread::sleep_for(200ms);
 std::ifstream f(fs::path(getenv("CIPHER_CP32_TEMP"))/"GuiHostFeatures.app.log");std::string text((std::istreambuf_iterator<char>(f)),{});for(auto core:{"GB","GBC"}){std::smatch a,b;check(std::regex_search(text,a,std::regex(std::string("Rewind start core=")+core+" frame=([0-9]+)")),"rewind start absent");check(std::regex_search(text,b,std::regex(std::string("Rewind end core=")+core+" frame=([0-9]+)")),"rewind end absent");check(std::stoi(a[1])>std::stoi(b[1])+5,"rewind failed to restore older state");std::cout<<core<<" rewind frame "<<a[1]<<" -> "<<b[1]<<'\n';}std::regex rate("runtime speed ([0-9.]+)%");bool fast=false;for(std::sregex_iterator i(text.begin(),text.end(),rate),end;i!=end;++i){double x=std::stod((*i)[1]);if(x>=130&&x<=170)fast=true;}check(fast,"fast-forward speed not measured");
 gui04::menu(click,0,3);XCloseDisplay(d);std::cout<<"Per-core channel settings, record interlocks, GB/GBC rewind, 150% fast-forward PASS\n";}
