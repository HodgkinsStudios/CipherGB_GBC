// CipherGB_GBC v0.4 — Created by Jacob Hodgkins
#include "cipher_core_api.h"
#include "cipher_version.h"
#include "cipher_gbc_core_api.h"
#include <filesystem>
#include "Controls.hpp"
#include "FileDialog.hpp"
#include "RomArchive.hpp"
#include "Gamepad.hpp"
#include "AudioOutput.hpp"
#include "FrontendOptions.hpp"
#include "CartridgeOptions.hpp"
#include "DesktopStyle.hpp"
#include "Capture.hpp"
#include "NativeChooser.hpp"
#include "LogoData.hpp"
#include <zlib.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/XKBlib.h>
#include <cstdlib>
#include <X11/keysym.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <ctime>
#include <cctype>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <deque>

namespace {
using Clock = std::chrono::steady_clock;
constexpr int kMenuH=28,kStatusH=24,kItemH=26;
namespace paths=cipher::frontend::paths;
using cipher::desktop::Rect; using cipher::desktop::Painter;namespace fs=std::filesystem;
enum Command {Open=1,Reset,Quit,LoadDmgBios,LoadCgbBios,Controller=20,Full,Stretch,Windowed,Pause,Mute,SpeedGroup,Speed100,Speed50,Speed25,AutoDevice,KeyboardDevice,Record=50,Shot,StopRecord,RecordToast,RecordTimer,CustomVideo,DefaultVideo,About,Back,ResetBindings,Unassign,SaveBindings,BootGB,PaletteGroup,Preferences=70,Shortcuts,StatusBar,ThemeSystem,ThemeLight,ThemeDark,RecordGroup,TabGB,TabGBC,AudioGB,AudioGBC,Palette0=100,Menu0=200,Pref0=300,AudioGroup=400,Audio0=410,ProfileAudio0=420,Binding0=500};
enum class Panel {Game,Controller,About,Preferences,Shortcuts};
struct Hit{Rect r;int command;};struct Menu{std::string label;std::vector<std::pair<int,std::string>> items;};
const std::vector<Menu> menus={
 {"File",{{Open,"Open ROM..."},{LoadDmgBios,"Import GB BIOS..."},{LoadCgbBios,"Import GBC BIOS..."},{Quit,"Quit"}}},
 {"Emulation",{{Pause,"Pause / resume"},{Reset,"Reset"},{SpeedGroup,"Speed"}}},
 {"View",{{Windowed,"Windowed"},{Full,"Fullscreen"},{Stretch,"Fullscreen (stretched)"},{StatusBar,"Show status bar"},{Shot,"Screenshot (F12)"}}},
 {"Settings",{{Preferences,"Preferences..."},{Controller,"Controller configuration..."},{Mute,"Mute"},{AudioGroup,"APU channels"}}},
 {"Tools",{{RecordGroup,"Video recording"}}},
 {"Help",{{Shortcuts,"Keyboard shortcuts"},{About,"About CipherGB_GBC"}}}};
const std::array<const char*,7> prefLabels{{"General","Video","Audio","Input","Emulation","Recording","Advanced"}};

// 70224 DMG t-cycles per video frame at 4,194,304 Hz (59.7275 FPS).
constexpr auto kFramePeriod=std::chrono::nanoseconds((70224LL*1000000000LL)/4194304LL);
struct Api {
    CipherCore* (*create)();
    void (*destroy)(CipherCore*);
    int (*load)(CipherCore*,const uint8_t*,size_t);
    int (*boot)(CipherCore*,const uint8_t*,size_t);
    void (*reset)(CipherCore*);
    void (*buttons)(CipherCore*,uint8_t);
    void (*frame)(CipherCore*);
    const uint32_t* (*image)(const CipherCore*);
    int (*info)(const CipherCore*,CipherRomInfo*);
    size_t (*battery_size)(const CipherCore*);
    int (*battery_export)(const CipherCore*,uint8_t*,size_t);
    int (*battery_import)(CipherCore*,const uint8_t*,size_t);
    void (*rtc_catch_up)(CipherCore*,uint64_t);
    size_t (*audio_available)(const CipherCore*);
    size_t (*audio_read)(CipherCore*,int16_t*,size_t);
    void (*audio_mask)(CipherCore*,uint8_t);
    CipherCore* (*clone)(const CipherCore*);
    uint64_t (*frame_count)(const CipherCore*);
    const char* model;
};
const Api gb{ciphergb_create,ciphergb_destroy,ciphergb_load_rom,ciphergb_set_boot_rom,ciphergb_reset,
    ciphergb_set_buttons,ciphergb_run_frame,ciphergb_framebuffer,ciphergb_rom_info,
    ciphergb_battery_size,ciphergb_export_battery,ciphergb_import_battery,ciphergb_rtc_catch_up_since,
    ciphergb_audio_available,ciphergb_audio_read,ciphergb_set_audio_mask,ciphergb_clone,ciphergb_frame_count,"GB"};
const Api gbc{ciphergbc_create,ciphergbc_destroy,ciphergbc_load_rom,ciphergbc_set_boot_rom,ciphergbc_reset,
    ciphergbc_set_buttons,ciphergbc_run_frame,ciphergbc_framebuffer,ciphergbc_rom_info,
    ciphergbc_battery_size,ciphergbc_export_battery,ciphergbc_import_battery,ciphergbc_rtc_catch_up_since,
    ciphergbc_audio_available,ciphergbc_audio_read,ciphergbc_set_audio_mask,ciphergbc_clone,ciphergbc_frame_count,"GBC"};
class App {
public:
    int run(const cipher::frontend::LaunchOptions& launch);
private:
    Display* d_ = nullptr;
    int screen_ = 0;
    Window main_=0;
    Atom wm_close_=None;
    GC gc_{};
    Pixmap backbuffer_=0;
    unsigned buffer_w_=0,buffer_h_=0;
    XImage* image_=nullptr;
    unsigned image_w_=0,image_h_=0;
    std::vector<int> image_x_map_;
    unsigned main_w_=1100, main_h_=720;
    const Api* api_=nullptr;
    CipherCore* core_=nullptr;
    std::string rom_title_,rom_path_;
    std::string status_="Ready - File > Open ROM";
    std::vector<uint8_t> rom_bytes_;
    cipher::frontend::Options options_=cipher::frontend::load_options();
    bool boot_gb_in_gbc_=options_.boot_gb_in_gbc;
    unsigned palette_index_=options_.palette;
    int submenu_=0,display_mode_=0,mouse_x_=-1,mouse_y_=-1;
    int window_x_=100,window_y_=100;unsigned window_w_=1100,window_h_=720;
    bool paused_=false,focused_=true,show_menus_=false,had_wm_=false;
    Panel panel_=Panel::Game; Panel return_panel_=Panel::Game; int pref_=0,controller_tab_=0,audio_tab_=0,focus_hit_=-1;std::vector<Hit> hits_;size_t menu_hit_start_=0;
    std::array<cipher::ControlSettings,2> working_{};cipher::desktop::NativeChooser chooser_;
    cipher::capture::AviWriter avi_;fs::path recording_path_;Clock::time_point record_start_=Clock::now(),notice_until_{};
    std::string notice_;std::vector<uint32_t> logo_pixels_;
    void toast(std::string text);void set_panel(Panel);void dispatch(int);void set_display(int);void draw_panel(Painter&);void draw_menus(Painter&);
    void change_boot_rom(bool cgb);std::string choose_path(const char* title,bool folder,const std::vector<const char*>& patterns);
    void capture_screen();void start_record();void stop_record();fs::path output_path(bool video);
    bool checked(int) const;bool enabled(int) const;bool active() const{return core_&&panel_==Panel::Game&&!paused_&&!menu_&&focused_;}
    std::vector<std::pair<int,std::string>> subitems(int) const;

    std::array<cipher::ControlSettings,2> controls_{cipher::ControlSettings::load(false),cipher::ControlSettings::load(true)};
    unsigned profile() const{return api_==&gbc?1:0;}
    unsigned& audio_mask(){return profile()?options_.gbc_audio:options_.gb_audio;}
    unsigned audio_mask()const{return profile()?options_.gbc_audio:options_.gb_audio;}
    std::deque<CipherCore*> history_;unsigned history_phase_=0;bool rewinding_=false;
    void clear_history();void remember();void rewind_step();
    bool action_down(int i) const;
    cipher::Gamepad pad_;
    cipher::AudioOutput sound_;
    std::set<unsigned long> pressed_, held_shortcuts_;
    int running_speed_=100; unsigned audio_phase_=0;
    bool bound_key(unsigned long k) const{return std::find(controls_[profile()].keys.begin(),controls_[profile()].keys.end(),k)!=controls_[profile()].keys.end();}
    int effective_speed() const{return avi_.isOpen()?100:action_down(9)?150:options_.speed;}
    bool running_=true;
    bool config_open_=false;
    int menu_=0; // 0 closed, 1 File, 2 Config (including palette flyout)
    int capture_row_=-1, capture_device_=0,capture_core_=0; // 0=keyboard, 1=gamepad
    Clock::time_point next_frame_=Clock::now();
    Clock::time_point speed_epoch_=Clock::now();
    unsigned speed_frames_=0;
    double measured_fps_=0,measured_percent_=0;
    bool speed_valid_=false;
    bool log_speed_=std::getenv("CIPHERGB_SPEED_LOG")!=nullptr;
    void init();
    void shutdown();
    void render_main();
    void render_game();
    void render_config(){render_main();}
    void main_click(int x,int y);
    
    void open_rom(const std::string& filename="",const cipher::frontend::CartridgeOptions& cart={});
    void reset_rom();
    bool save_ui_options();
    void save_battery();
    void load_battery(const Api* api,CipherCore* core,const std::string& rom_path);
    bool create_core_for_rom(const std::vector<uint8_t>& data,const std::string& file,const Api* override_api=nullptr);
    void handle(XEvent& e);
    void drain_audio();
    void read_inputs();
    void reset_pacing();
    void update_speed(Clock::time_point now);
};
// Draw target helpers: select via member variable by setting X drawable explicitly.
void App::init() {
    d_ = XOpenDisplay(nullptr);
    if(!d_) throw std::runtime_error("Cannot open X11 display. Run from an Ubuntu graphical session.");
    screen_=DefaultScreen(d_);cipher::desktop::appearance=options_.appearance;
    Bool supported=False;XkbSetDetectableAutoRepeat(d_,True,&supported);
    const auto black=BlackPixel(d_,screen_);
    main_=XCreateSimpleWindow(d_,RootWindow(d_,screen_),100,100,main_w_,main_h_,0,black,black);
    XStoreName(d_,main_,"CipherGB_GBC");
    // Keep all twelve radio entries reachable in the flyout on normal WMs.
    XSizeHints hints{};
    hints.flags=PMinSize;hints.min_width=640;hints.min_height=480;
    XSetWMNormalHints(d_,main_,&hints);
    XSelectInput(d_,main_,ExposureMask|ButtonPressMask|PointerMotionMask|KeyPressMask|KeyReleaseMask|StructureNotifyMask|FocusChangeMask);
    wm_close_=XInternAtom(d_,"WM_DELETE_WINDOW",False);
    XSetWMProtocols(d_,main_,&wm_close_,1);
    gc_=XCreateGC(d_,main_,0,nullptr);
    XMapWindow(d_,main_);
    Atom actual{};int format=0;unsigned long count=0,after=0;unsigned char* wm=nullptr;
    if(XGetWindowProperty(d_,RootWindow(d_,screen_),XInternAtom(d_,"_NET_SUPPORTING_WM_CHECK",False),0,1,False,XA_WINDOW,&actual,&format,&count,&after,&wm)==Success)had_wm_=count>0;
    if(wm)XFree(wm);
    logo_pixels_.resize(cipher::logo::width*cipher::logo::height);uLongf bytes=logo_pixels_.size()*4;
    if(uncompress(reinterpret_cast<unsigned char*>(logo_pixels_.data()),&bytes,cipher::logo::data,sizeof cipher::logo::data)!=Z_OK)logo_pixels_.clear();
    if(!logo_pixels_.empty()){std::vector<unsigned long> icon={cipher::logo::width,cipher::logo::height};for(auto px:logo_pixels_)icon.push_back(px);XChangeProperty(d_,main_,XInternAtom(d_,"_NET_WM_ICON",False),XA_CARDINAL,32,PropModeReplace,reinterpret_cast<const unsigned char*>(icon.data()),int(icon.size()));}

}
void App::shutdown() {
    stop_record();
    clear_history();
    save_battery();
    if(api_&&core_) api_->destroy(core_);
    sound_.clear();
    if(!d_) return;
    if(image_) XDestroyImage(image_);
    if(backbuffer_) XFreePixmap(d_,backbuffer_);
    if(gc_) XFreeGC(d_,gc_);
    if(main_) XDestroyWindow(d_,main_);
    XCloseDisplay(d_); d_=nullptr;
}
void App::toast(std::string text){status_=text;notice_=std::move(text);notice_until_=Clock::now()+std::chrono::seconds(3);std::cerr<<notice_<<'\n';}
void App::set_panel(Panel p){panel_=p;focus_hit_=-1;config_open_=p==Panel::Controller;menu_=submenu_=0;capture_row_=-1;pressed_.clear();if(config_open_){working_=controls_;controller_tab_=profile();}if(core_)api_->buttons(core_,0);sound_.clear();reset_pacing();render_main();}
std::vector<std::pair<int,std::string>> App::subitems(int id) const{
 if(id==RecordGroup)return {{Record,"Start recording (F9)"},{StopRecord,"Stop recording (F10)"},{RecordToast,"Recording indicator"},{RecordTimer,"Recording timer"},{CustomVideo,"Choose output folder..."},{DefaultVideo,"Use default folder"}};
 if(id==AudioGroup)return {{Audio0,"Pulse 1 (Sweep)"},{Audio0+1,"Pulse 2"},{Audio0+2,"Wave"},{Audio0+3,"Noise"}};
 if(id==SpeedGroup)return {{Speed100,"100%"},{Speed50,"50%"},{Speed25,"25%"}};
 if(id==PaletteGroup&&boot_gb_in_gbc_){std::vector<std::pair<int,std::string>> out;for(unsigned i=0;i<cipher::gbc_palette::presets.size();++i)out.emplace_back(Palette0+int(i),cipher::gbc_palette::presets[i].label);return out;}return {};
}
bool App::enabled(int id)const{
 if(id==PaletteGroup||(id>=Palette0&&id<Palette0+12))return boot_gb_in_gbc_;
 if(id==AudioGroup|| (id>=Audio0&&id<Audio0+4))return core_!=nullptr;
 if(id==StopRecord)return avi_.isOpen();
 if(id==Record)return core_&&!avi_.isOpen();
 if(id==RecordToast||id==RecordTimer||id==CustomVideo||id==DefaultVideo)return !avi_.isOpen();
 return true;
}
bool App::checked(int id)const{
 if(id>=Audio0&&id<Audio0+4)return (audio_mask()>>(id-Audio0))&1;
 if(id>=ProfileAudio0&&id<ProfileAudio0+4)return ((audio_tab_?options_.gbc_audio:options_.gb_audio)>>(id-ProfileAudio0))&1;
 if(id>=Palette0&&id<Palette0+12)return unsigned(id-Palette0)==palette_index_;
 switch(id){case StatusBar:return options_.status_bar;case ThemeSystem:case ThemeLight:case ThemeDark:return options_.appearance==id-ThemeSystem;case Full:return display_mode_==1;case Stretch:return display_mode_==2;case Windowed:return !display_mode_;case Pause:return paused_;case Mute:return options_.muted;case BootGB:return boot_gb_in_gbc_;case AutoDevice:return !options_.keyboard_only;case KeyboardDevice:return options_.keyboard_only;case Speed100:return options_.speed==100;case Speed50:return options_.speed==50;case Speed25:return options_.speed==25;case RecordToast:return options_.record_toast;case RecordTimer:return options_.record_timer;case DefaultVideo:return options_.video_dir.empty();default:return false;}
}
void App::draw_panel(Painter& p){
 const auto& t=cipher::desktop::theme();const int w=main_w_,h=main_h_;p.fill({0,kMenuH,w,h-kMenuH},t.surface);
 const int bottomY=h-kStatusH-42;
 auto button=[&](Rect r,const std::string& label,int id,bool selected=false){p.button(r,label,r.contains(mouse_x_,mouse_y_),enabled(id),selected);hits_.push_back({r,id});};
 auto heading=[&](std::string title,std::string sub){p.text(24,kMenuH+12,title,3);p.text(24,kMenuH+42,sub,2,t.secondary,w-48);};
 auto bottom=[&](std::vector<std::pair<int,std::string>> bs){int bw=std::min(180,(w-40-int(bs.size()-1)*8)/int(bs.size()));int x=w-20-int(bs.size())*bw-int(bs.size()-1)*8;for(size_t i=0;i<bs.size();++i)button({x+int(i)*(bw+8),bottomY,bw,30},bs[i].second,bs[i].first);};
 if(panel_==Panel::Controller){
  heading("Controller configuration","Select a cell, then press a key or gamepad control. Esc cancels capture.");
  int c=controller_tab_;button({24,90,150,30},"Game Boy",TabGB,c==0);button({180,90,170,30},"Game Boy Color",TabGBC,c==1);
  p.text(365,96,std::string("Device: ")+(options_.keyboard_only?"Keyboard":pad_.connected()?pad_.device_name():"Auto / Keyboard"),2,t.secondary,w-390);
  int left=24,right=w-24,rh=std::max(23,std::min(36,(bottomY-164)/cipher::kActionCount));int kx=left+(right-left)*34/100,px=left+(right-left)*67/100;
  p.panel({left,127,right-left,bottomY-135});p.text(left+10,134,"Action",2,t.secondary);p.text(kx+8,134,"Keyboard",2,t.secondary);p.text(px+8,134,"Gamepad",2,t.secondary);
  for(int i=0;i<cipher::kActionCount;++i){int y=158+i*rh,base=Binding0+c*100+i*2;p.text(left+10,y+3,cipher::kButtonLabels[i],2,t.text,kx-left-18);
   button({kx,y,px-kx-6,rh-3},capture_core_==c&&capture_row_==i&&capture_device_==0?"Press key...":cipher::key_name(working_[c].keys[i]),base,capture_core_==c&&capture_row_==i&&capture_device_==0);
   button({px,y,right-px-8,rh-3},capture_core_==c&&capture_row_==i&&capture_device_==1?"Press pad...":cipher::gamepad_name(working_[c].gamepad[i]),base+1,capture_core_==c&&capture_row_==i&&capture_device_==1);}
  bottom({{ResetBindings,"Reset defaults"},{Unassign,"Unassign"},{SaveBindings,"Save"},{Back,"Return"}});
 }else if(panel_==Panel::Preferences){
  // Centered, flat preference sheet with left navigation, matching CipherNES.
  const int margin=std::max(12,(w-1040)/2),nav=164,x=margin+nav+28,y0=105,cw=w-margin-x-16;int y=y0;
  p.panel({margin,52,w-2*margin,bottomY-12});p.text(margin+16,62,"Preferences",3);
  p.fill({margin+8,94,nav,bottomY-105},t.surface);
  for(int i=0;i<7;++i){Rect r{margin+12,100+i*35,nav-8,32};if(pref_==i||r.contains(mouse_x_,mouse_y_))p.fill(r,pref_==i?t.selected:t.hover);p.text(r.x+12,r.y+7,prefLabels[i],2);hits_.push_back({r,Pref0+i});}
  p.text(x,62,prefLabels[pref_],3);p.text(x,90,"Changes are applied and saved immediately.",2,t.secondary,cw);y+=34;
  auto line=[&](const std::string& text){p.text(x,y,text,2,t.secondary,cw);y+=24;};
  auto opt=[&](int id,const std::string& label){Rect r{x,y,cw,28};bool on=enabled(id),selected=checked(id),radio=id==ThemeSystem||id==ThemeLight||id==ThemeDark||id==Windowed||id==Full||id==Stretch||id==AutoDevice||id==KeyboardDevice;
   if(r.contains(mouse_x_,mouse_y_)&&on)p.fill(r,t.hover);else if((y/32)%2==0)p.fill(r,t.field);
   p.text(r.x+10,r.y+5,label,2,on?t.text:t.disabled,r.w-48);int bx=r.x+r.w-25,by=r.y+6;XSetForeground(d_,gc_,on?t.accent:t.disabled);
   if(radio){XDrawArc(d_,p.target,gc_,bx,by,15,15,0,360*64);if(selected)XFillArc(d_,p.target,gc_,bx+4,by+4,8,8,0,360*64);}
   else{if(selected){p.fill({bx,by,16,16},on?t.accent:t.disabled);XSetForeground(d_,gc_,0xffffff);XDrawLine(d_,p.target,gc_,bx+3,by+8,bx+7,by+12);XDrawLine(d_,p.target,gc_,bx+7,by+12,bx+13,by+4);}else XDrawRectangle(d_,p.target,gc_,bx,by,15,15);}
   hits_.push_back({r,id});y+=32;};
  auto action=[&](int id,const std::string& label){button({x,y,cw,28},label,id);y+=32;};
  switch(pref_){
  case 0:line("Appearance");opt(ThemeSystem,"System");opt(ThemeLight,"Light");opt(ThemeDark,"Dark");opt(StatusBar,"Show status bar");break;
  case 1:opt(Windowed,"Windowed");opt(Full,"Fullscreen");opt(Stretch,"Fullscreen (stretched)");line("Native resolution: 160 x 144 (10:9)");line("Integer scaling when possible; stretched fills the screen.");break;
  case 2:opt(Mute,"Mute output");button({x,y,cw/2-4,28},"Game Boy",AudioGB,audio_tab_==0);button({x+cw/2+4,y,cw/2-4,28},"Game Boy Color",AudioGBC,audio_tab_==1);y+=34;for(int i=0;i<4;++i)opt(ProfileAudio0+i,subitems(AudioGroup)[i].second);break;
  case 3:opt(AutoDevice,"Automatic / Gamepad");opt(KeyboardDevice,"Keyboard only");line(pad_.connected()?pad_.device_name():"No gamepad connected");action(Controller,"Controller configuration...");break;
  case 4:button({x,y,cw/3-4,28},"100%",Speed100,checked(Speed100));button({x+cw/3,y,cw/3-4,28},"50%",Speed50,checked(Speed50));button({x+2*cw/3,y,cw/3-4,28},"25%",Speed25,checked(Speed25));y+=35;opt(BootGB,"Boot GB ROM in GBC (reset to apply)");line("GBC compatibility palette");for(int i=0;i<12;++i){int bw=(cw-8)/3;button({x+(i%3)*(bw+4),y+(i/3)*27,bw,25},cipher::gbc_palette::presets[i].label,Palette0+i,checked(Palette0+i));}break;
  case 5:action(Record,"Start recording (F9)");action(StopRecord,"Stop recording (F10)");opt(RecordToast,"Recording indicator");opt(RecordTimer,"Recording timer");action(CustomVideo,"Choose output folder...");action(DefaultVideo,"Use default folder");line(options_.video_dir.empty()?"Default: Videos":options_.video_dir);break;
  case 6:line("Game Boy BIOS: "+(options_.dmg_bios.empty()?std::string("Automatic / none"):options_.dmg_bios));action(LoadDmgBios,"Import GB BIOS...");line("Game Boy Color BIOS: "+(options_.cgb_bios.empty()?std::string("Automatic / none"):options_.cgb_bios));action(LoadCgbBios,"Import GBC BIOS...");line("Battery saves and RTC: Saves/");line("Data: "+paths::root().string());break;
  }button({w-margin-190,bottomY,180,30},"Close",Back);
 }else if(panel_==Panel::Shortcuts){heading("Keyboard shortcuts","Game controls are configurable in Settings.");int y=105;for(auto text:{"Ctrl+O    Open ROM","Esc    Close panel / cycle display modes","F11    Toggle fullscreen","F5    Reset","F8    Pause / resume","F9 / F10    Start / stop recording","F12    Screenshot","Tab (hold)    Fast-forward","Grave (hold)    Rewind","Alt / F6    Menu navigation; arrows / Enter select"}){p.text(32,y,text,2);y+=30;}bottom({{Back,"Return"}});
 }else if(panel_==Panel::About){
  heading("About CipherGB_GBC","");int pw=std::min(820,w-40),ph=std::min(300,h-kMenuH-kStatusH-100);Rect r{(w-pw)/2,(h-ph)/2,pw,ph};p.panel(r);int sz=std::min(ph-32,pw/2-20);
  if(!logo_pixels_.empty()){int lw=cipher::logo::width,lh=cipher::logo::height;double sc=std::min(double(sz)/lw,double(sz)/lh);int iw=std::max(1,int(lw*sc)),ih=std::max(1,int(lh*sc));char* buf=static_cast<char*>(calloc(size_t(iw)*ih,4));if(buf){auto* im=XCreateImage(d_,DefaultVisual(d_,screen_),DefaultDepth(d_,screen_),ZPixmap,0,buf,iw,ih,32,0);if(im){for(int y=0;y<ih;++y)for(int x=0;x<iw;++x){uint32_t c=logo_pixels_[size_t(y*lh/ih)*lw+x*lw/iw];unsigned a=c>>24;auto blend=[&](int sh,unsigned bg){return (((c>>sh)&255)*a+bg*(255-a))/255;};XPutPixel(im,x,y,(blend(16,(t.panel>>16)&255)<<16)|(blend(8,(t.panel>>8)&255)<<8)|blend(0,t.panel&255));}XPutImage(d_,p.target,gc_,im,0,0,r.x+18,r.y+(ph-ih)/2,iw,ih);XDestroyImage(im);}else free(buf);}}
  int x=r.x+sz+28;p.text(x,r.y+38,"CipherGB_GBC",3,t.text,r.x+pw-x-12);p.text(x,r.y+78,"HodgkinsStudios",2);p.text(x,r.y+106,"Game Boy / Game Boy Color",2,t.secondary,r.x+pw-x-12);p.text(x,r.y+138,"Version " CIPHER_PRODUCT_VERSION,2,t.accent);p.text(x,r.y+168,"Ubuntu / Linux",2,t.secondary);bottom({{Back,"Return"}});
 }
}
void App::draw_menus(Painter& p){
 const auto& t=cipher::desktop::theme();int w=main_w_,h=main_h_;menu_hit_start_=hits_.size();p.panel({0,0,w,kMenuH},t.surface,t.border);int x=5,xx=0;
 for(size_t i=0;i<menus.size();++i){int ww=cipher::desktop::textWidth(menus[i].label,2)+24;Rect r{x,1,ww,kMenuH-2};if(menu_==int(i)+1||r.contains(mouse_x_,mouse_y_))p.fill(r,t.selected);p.text(x+12,5,menus[i].label);hits_.push_back({r,Menu0+int(i)+1});if(menu_==int(i)+1)xx=x;x+=ww;}
 if(menu_<=0)return;
 auto& m=menus[menu_-1];int ww=220;for(auto& i:m.items)ww=std::max(ww,cipher::desktop::textWidth(i.second,2)+50);ww=std::min(ww,w);xx=std::clamp(xx,0,w-ww);
 p.panel({xx,kMenuH,ww,int(m.items.size())*kItemH+2});Rect anchor{};
 auto item=[&](Rect r,int id,const std::string& label,bool group){bool on=enabled(id);if(on&&r.contains(mouse_x_,mouse_y_))p.fill(r,t.hover);p.text(r.x+8,r.y+4,label,2,on?t.text:t.disabled,r.w-36);if(group)p.text(r.x+r.w-19,r.y+4,">",2,on?t.text:t.disabled);else if(checked(id))p.text(r.x+r.w-23,r.y+4,"[x]",1,t.accent);hits_.push_back({r,id});};
 for(size_t j=0;j<m.items.size();++j){int id=m.items[j].first;Rect r{xx,kMenuH+1+int(j)*kItemH,ww,kItemH};item(r,id,id==AudioGroup?std::string(api_?api_->model:"GB / GBC")+" APU channels":m.items[j].second,id==SpeedGroup||id==AudioGroup||id==RecordGroup);if(submenu_==id)anchor=r;}
 if(submenu_&&anchor.w){auto sub=subitems(submenu_);if(!sub.empty()){int sw=218;for(auto& i:sub)sw=std::max(sw,cipher::desktop::textWidth(i.second,2)+48);sw=std::min(sw,w);int sx=xx+ww;if(sx+sw>w)sx=std::max(0,xx-sw);int sy=std::clamp(anchor.y,kMenuH,std::max(kMenuH,h-int(sub.size())*kItemH-2));p.panel({sx,sy,sw,int(sub.size())*kItemH+2});for(size_t k=0;k<sub.size();++k)item({sx,sy+1+int(k)*kItemH,sw,kItemH},sub[k].first,sub[k].second,false);}}
}
void App::render_main(){
 unsigned w=main_w_,h=main_h_;if(!backbuffer_||w!=buffer_w_||h!=buffer_h_){if(backbuffer_)XFreePixmap(d_,backbuffer_);backbuffer_=XCreatePixmap(d_,main_,w,h,DefaultDepth(d_,screen_));buffer_w_=w;buffer_h_=h;}
 Painter p{d_,backbuffer_,gc_,int(w),int(h)};const auto& t=cipher::desktop::theme();hits_.clear();p.fill({0,0,int(w),int(h)},0x000000);
 if(panel_==Panel::Game){if(core_)render_game();else{
  p.fill({0,0,int(w),int(h)},t.surface);int cx=int(w)/2,cy=int(h)/2;
  auto center=[&](const std::string& text,int y,int sc,unsigned long color){p.text(std::max(6,cx-cipher::desktop::textWidth(text,sc)/2),y,text,sc,color,int(w)-12);};
  center("CipherGB_GBC",cy-64,4,t.text);center("Game Boy / Game Boy Color emulator",cy-24,2,t.secondary);
  Rect open{cx-90,cy+12,180,36};p.button(open,"Open ROM...",open.contains(mouse_x_,mouse_y_));hits_.push_back({open,Open});center("Ctrl+O to open a file",cy+58,2,t.secondary);
 }}else draw_panel(p);
 if((!display_mode_||panel_!=Panel::Game)&&options_.status_bar){p.panel({0,int(h)-kStatusH,int(w),kStatusH},t.surface,t.border);std::string st=core_?rom_title_+"  "+api_->model:"Ready";st+="  "+std::to_string(effective_speed())+"%";if(options_.muted)st+="  MUTED";if(paused_||(core_&&(panel_!=Panel::Game||menu_||!focused_)))st+="  PAUSED";if(rewinding_)st+="  REWIND";else if(effective_speed()==150)st+="  FAST FORWARD";if(speed_valid_&&panel_==Panel::Game){char text[80];snprintf(text,sizeof text,"  %.1f FPS / %.0f%%",measured_fps_,measured_percent_);st+=text;}p.text(10,int(h)-kStatusH+3,st,2,t.text,int(w)-20);}
 if(avi_.isOpen()&&(options_.record_timer||options_.record_toast)){auto sec=std::chrono::duration_cast<std::chrono::seconds>(Clock::now()-record_start_).count();p.text(15,(display_mode_?0:kMenuH)+10,options_.record_timer?"REC "+std::to_string(sec)+" SEC":"REC",2,0xff6e64);}
 if(Clock::now()<notice_until_){int tw=std::min(int(w)-16,cipher::desktop::textWidth(notice_,2)+30);Rect r{(int(w)-tw)/2,panel_==Panel::Game?int(h)-(display_mode_?58:kStatusH+58):int(h)-kStatusH-92,tw,42};p.panel(r,0x04080e,0xffcd46);p.text(r.x+15,r.y+13,notice_,2,0xffeb96,r.w-30);}
 if(!display_mode_||panel_!=Panel::Game||show_menus_||menu_)draw_menus(p);else menu_hit_start_=hits_.size();if(focus_hit_>=0&&focus_hit_<int(hits_.size())){auto r=hits_[focus_hit_].r;XSetForeground(d_,gc_,t.accent);XDrawRectangle(d_,backbuffer_,gc_,r.x+1,r.y+1,std::max(0,r.w-3),std::max(0,r.h-3));}XCopyArea(d_,backbuffer_,main_,gc_,0,0,w,h,0,0);XFlush(d_);
}
void App::render_game() {
    if(!core_ || !api_) return;
    const auto viewport=cipher::frontend::game_viewport(int(main_w_),int(main_h_),kMenuH,options_.status_bar?kStatusH:0,display_mode_);
    const int w=viewport.width,h=viewport.height;
    if(!image_ || image_w_!=unsigned(w) || image_h_!=unsigned(h)){
        if(image_)XDestroyImage(image_);
        image_=nullptr;image_w_=unsigned(w);image_h_=unsigned(h);
        image_x_map_.resize(w);
        for(int x=0;x<w;++x)image_x_map_[x]=(x*160)/w;
        // XImage owns its allocated buffer and is freed with XDestroyImage.
        char* data=static_cast<char*>(std::calloc(size_t(w)*size_t(h),4));
        if(!data)return;
        image_=XCreateImage(d_,DefaultVisual(d_,screen_),DefaultDepth(d_,screen_),
                            ZPixmap,0,data,w,h,32,0);
        if(!image_){std::free(data);return;}
    }
    const uint32_t* source=api_->image(core_);
    if(!source || !image_)return;
    if(image_->bits_per_pixel==32 && image_->byte_order==LSBFirst &&
       image_->red_mask==0xff0000 && image_->green_mask==0xff00 && image_->blue_mask==0xff){
        auto* data=reinterpret_cast<uint32_t*>(image_->data);
        const int stride=image_->bytes_per_line/4;
        for(int y=0;y<h;++y){
            const uint32_t* src_row=source+((y*144)/h)*160;
            uint32_t* dst_row=data+y*stride;
            for(int x=0;x<w;++x)dst_row[x]=src_row[image_x_map_[x]]&0x00ffffff;
        }
    }else{
        auto scale=[](unsigned mask,int component){
            if(!mask)return 0ul;
            unsigned shift=0;while(!(mask&1u)){mask>>=1;++shift;}
            return static_cast<unsigned long>((component*mask/255)<<shift);
        };
        for(int y=0;y<h;++y){
            const uint32_t* src_row=source+((y*144)/h)*160;
            for(int x=0;x<w;++x){
                const uint32_t c=src_row[image_x_map_[x]];
                unsigned long pixel=scale(image_->red_mask,(c>>16)&255)|
                    scale(image_->green_mask,(c>>8)&255)|scale(image_->blue_mask,c&255);
                XPutPixel(image_,x,y,pixel);
            }
        }
    }
    XPutImage(d_,backbuffer_?Drawable(backbuffer_):Drawable(main_),gc_,image_,
              0,0,viewport.x,viewport.y,w,h);
}
void App::save_battery() {
    if(!api_||!core_||rom_path_.empty())return;
    const size_t n=api_->battery_size(core_);
    if(!n)return;
    std::vector<uint8_t> ram(n);
    if(api_->battery_export(core_,ram.data(),ram.size()))return;
    const auto dest=paths::battery(rom_path_,".sav").string();
    if(!paths::prepare(dest)){std::cerr<<"Unable to create battery save directory\n";return;}
    const std::string tmp=dest+".tmp";
    std::ofstream f(tmp,std::ios::binary|std::ios::trunc);
    if(!f){std::cerr<<"Unable to open battery save\n";return;}
    f.write(reinterpret_cast<const char*>(ram.data()),static_cast<std::streamsize>(ram.size()));
    f.close();
    if(!f || std::rename(tmp.c_str(),dest.c_str())!=0){std::remove(tmp.c_str());std::cerr<<"Battery save write failed\n";return;}
    CipherRomInfo info{};
    if(api_->info(core_,&info)==0 && (info.cartridge_type==0x0f || info.cartridge_type==0x10)){
        const auto now=std::time(nullptr);
        const uint64_t seconds=now>0 ? uint64_t(now) : 0;
        // Separate timestamp keeps the 16-byte CGRT v1 footer unchanged,
        // preserving all existing save files and core API battery sizes.
        const std::string rtc_dest=paths::battery(rom_path_,".rtc").string(),rtc_tmp=rtc_dest+".tmp";
        std::ofstream t(rtc_tmp,std::ios::binary|std::ios::trunc);
        if(t){
            const uint8_t magic[4]={'C','G','T','S'};
            t.write(reinterpret_cast<const char*>(magic),4);
            for(unsigned i=0;i<8;i++)t.put(char(seconds>>(i*8)));
            t.close();
            if(!t || std::rename(rtc_tmp.c_str(),rtc_dest.c_str())!=0){std::remove(rtc_tmp.c_str());std::cerr<<"RTC timestamp write failed\n";}
        }
    }
}
void App::load_battery(const Api* api,CipherCore* core,const std::string& rom_path) {
    const size_t n=api->battery_size(core);
    if(!n)return;
    const auto central=paths::battery(rom_path,".sav");
    const auto source=paths::read_path(central,rom_path+".sav");
    std::ifstream f(source,std::ios::binary|std::ios::ate);
    if(!f)return;
    const auto len=f.tellg();
    // Old raw SRAM-only saves still load on MBC3 RTC cartridges.
    if(len!=std::streamoff(n) && !(n>=16 && len==std::streamoff(n-16)))return;
    f.seekg(0);std::vector<uint8_t> ram(static_cast<size_t>(len));
    if(f.read(reinterpret_cast<char*>(ram.data()),len) &&
       api->battery_import(core,ram.data(),ram.size())==0){
        CipherRomInfo info{};
        if(api->info(core,&info)==0 && (info.cartridge_type==0x0f || info.cartridge_type==0x10)){
            std::ifstream rtc(source==central?paths::battery(rom_path,".rtc"):fs::path(rom_path+".rtc"),std::ios::binary|std::ios::ate);
            if(rtc && rtc.tellg()==std::streamoff(12)){
                rtc.seekg(0);uint8_t data[12]{};
                if(rtc.read(reinterpret_cast<char*>(data),12) &&
                   data[0]=='C'&&data[1]=='G'&&data[2]=='T'&&data[3]=='S'){
                    uint64_t stamp=0;
                    for(unsigned i=0;i<8;i++)stamp|=uint64_t(data[i+4])<<(i*8);
                    api->rtc_catch_up(core,stamp);
                }
            }
        }
    }
}
void App::open_rom(const std::string& filename,const cipher::frontend::CartridgeOptions& cart) {
    menu_=0;
    const std::string file=filename.empty()?choose_path("Load Game Boy / Game Boy Color ROM",false,{"*.gb","*.GB","*.gbc","*.GBC","*.gbx","*.GBX","*.zip","*.ZIP"}):filename;
    if(file.empty()) { render_main(); return; }
    cipher::RomFile loaded;
    std::string error;
    if (!cipher::read_rom_file(file, loaded, error)) {
        toast(error);
        if (std::getenv("CIPHERGB_ROM_LOG")) std::cerr << "ROM load failed: " << status_ << '\n';
        render_main(); return;
    }
    if (!cipher::frontend::apply_cartridge_options(loaded.bytes,cart,error)) {
        toast(error);
        std::cerr << "ROM metadata rejected: " << status_ << '\n';
        render_main();return;
    }
    // Explicit configurations have separate save identities, so an incorrect
    // mapper or RAM selection cannot overwrite an ordinary raw-ROM save.
    const std::string save_identity=cart.active()?file+cart.save_suffix():file;
    if (create_core_for_rom(loaded.bytes, save_identity)) {
        if(cart.active())status_ += " [explicit " + cart.mapper + "]";
        if (!loaded.archive_entry.empty())
            status_ += " [ZIP: " + loaded.archive_entry + "]";
        if (std::getenv("CIPHERGB_ROM_LOG"))
            std::cerr << "ROM loaded: core=" << api_->model << " title=" << rom_title_
                      << " source=" << (loaded.archive_entry.empty()?"raw":"ZIP")
                      << " entry=" << loaded.archive_entry << '\n';
        paused_=false;panel_=Panel::Game;config_open_=false;toast("ROM LOADED: "+rom_title_+" ("+api_->model+")"+(cart.active()?" ["+cart.mapper+"]":""));reset_pacing(); render_main();
    } else {
        toast(status_);
        if (std::getenv("CIPHERGB_ROM_LOG")) std::cerr << "ROM load failed: " << status_ << '\n';
        render_main();
    }
}
bool App::create_core_for_rom(const std::vector<uint8_t>& data,const std::string& file,const Api* override_api){
    if(data.size()<0x150)return false;
    const bool is_gbc=(data[0x143]&0xc0)==0xc0 || data[0x143]==0x80;
    const Api* chosen=override_api?override_api:((is_gbc||boot_gb_in_gbc_)?&gbc:&gb);
    CipherCore* instance=chosen->create();
    if(!instance) { status_="Unable to allocate emulator core"; return false; }
    // Optional, user-supplied boot ROMs; never bundle copyrighted boot images.
    const char* boot_env=chosen==&gb?"CIPHERGB_DMG_BOOT_ROM":"CIPHERGBC_BOOT_ROM";
    const std::string configured=chosen==&gb?options_.dmg_bios:options_.cgb_bios;
    const char* bios_path=configured.empty()?std::getenv(boot_env):configured.c_str();
    if(bios_path&&*bios_path) {
        std::ifstream boot_stream(bios_path,std::ios::binary|std::ios::ate);
        const std::streamoff length=boot_stream?std::streamoff(boot_stream.tellg()):std::streamoff(-1);
        if((chosen==&gb && length!=256) || (chosen==&gbc && length!=2048 && length!=2304)) {
            chosen->destroy(instance);
            status_="Invalid boot ROM size for selected core";
            return false;
        }
        std::vector<uint8_t> boot(static_cast<size_t>(length));
        boot_stream.seekg(0);
        if(!boot_stream.read(reinterpret_cast<char*>(boot.data()),length) ||
           chosen->boot(instance,boot.data(),boot.size())!=0) {
            chosen->destroy(instance);status_="Failed to configure boot ROM";
            return false;
        }
    }
    int error=chosen->load(instance,data.data(),data.size());
    if(error) {
        chosen->destroy(instance);
        status_="ROM rejected by "+std::string(chosen->model)+" core (code "+std::to_string(error)+")";
        return false;
    }
    CipherRomInfo info{};
    chosen->info(instance,&info);
    if(chosen==&gbc && !is_gbc){
        if(ciphergbc_select_dmg_palette(instance,palette_index_)!=0){
            chosen->destroy(instance);status_="Could not set GBC compatibility palette";return false;
        }
    }
    // Commit current SRAM before loading a replacement core so a same-ROM
    // GB <-> GBC switch cannot import an out-of-date .sav snapshot.
    stop_record();clear_history();save_battery();
    load_battery(chosen,instance,file);
    sound_.clear();
    if(api_ && core_) api_->destroy(core_);
    api_=chosen;core_=instance;api_->audio_mask(core_,audio_mask());rom_path_=file;rom_bytes_=data;
    rom_title_=info.title;if(rom_title_.empty())rom_title_=fs::path(file).filename().string();
    status_=std::string(chosen->model)+" | "+rom_title_;
    reset_pacing();
    return true;
}
void App::reset_rom() {
    menu_=submenu_=0;stop_record();clear_history();
    if(api_&&core_) {
        const bool cgb_flag=rom_bytes_.size()>0x143 && (rom_bytes_[0x143]&0x80);
        const Api* requested=(cgb_flag||boot_gb_in_gbc_)?&gbc:&gb;
        if(api_!=requested){
            // Persist battery contents before replacing the core. A new core
            // is only adopted after ROM loading succeeds.
            if(!create_core_for_rom(rom_bytes_,rom_path_))status_="Core switch failed: "+status_;
        }else{
            sound_.clear();api_->reset(core_);
            if(api_==&gbc && !(rom_bytes_[0x143]&0x80))
                ciphergbc_select_dmg_palette(core_,palette_index_);
            reset_pacing();
            status_=std::string(api_->model)+" reset: "+rom_title_;
        }
    }
    else status_="No ROM loaded";
    toast(status_);render_main();
}
bool App::save_ui_options(){
    options_.boot_gb_in_gbc=boot_gb_in_gbc_;
    options_.palette=palette_index_;
    return cipher::frontend::save_options(options_);
}
void App::set_display(int mode){
 if(mode==display_mode_)return;
 if(!display_mode_&&mode){Window child;XTranslateCoordinates(d_,main_,RootWindow(d_,screen_),0,0,&window_x_,&window_y_,&child);window_w_=main_w_;window_h_=main_h_;}
 if(bool(mode)!=bool(display_mode_)){
  if(had_wm_){XEvent e{};e.xclient.type=ClientMessage;e.xclient.window=main_;e.xclient.message_type=XInternAtom(d_,"_NET_WM_STATE",False);e.xclient.format=32;e.xclient.data.l[0]=mode?1:0;e.xclient.data.l[1]=XInternAtom(d_,"_NET_WM_STATE_FULLSCREEN",False);e.xclient.data.l[3]=1;XSendEvent(d_,RootWindow(d_,screen_),False,SubstructureRedirectMask|SubstructureNotifyMask,&e);}
  else if(mode)XMoveResizeWindow(d_,main_,0,0,DisplayWidth(d_,screen_),DisplayHeight(d_,screen_));else XMoveResizeWindow(d_,main_,window_x_,window_y_,window_w_,window_h_);
 }
 display_mode_=mode;menu_=submenu_=0;show_menus_=false;reset_pacing();render_main();
}
std::string App::choose_path(const char* title,bool folder,const std::vector<const char*>& patterns){
 menu_=submenu_=0;pressed_.clear();if(core_)api_->buttons(core_,0);sound_.clear();int mode=display_mode_;if(mode)set_display(0);render_main();
 fs::path initial=folder?(options_.video_dir.empty()?paths::folder("Videos"):fs::path(options_.video_dir)):!rom_path_.empty()?fs::path(rom_path_).parent_path():fs::path(getenv("HOME")?getenv("HOME"):"/");std::error_code ec;if(!fs::is_directory(initial,ec))initial=getenv("HOME")?getenv("HOME"):"/";
 auto result=chooser_.choose(title,initial,folder,patterns);if(mode)set_display(mode);XRaiseWindow(d_,main_);XSetInputFocus(d_,main_,RevertToPointerRoot,CurrentTime);XSync(d_,False);XEvent e;while(XCheckMaskEvent(d_,KeyPressMask|KeyReleaseMask|ButtonPressMask|ButtonReleaseMask,&e)){}pressed_.clear();held_shortcuts_.clear();reset_pacing();if(result.result==cipher::desktop::NativeChoice::Unavailable)toast("NATIVE CHOOSER FAILED - CHECK GTK3 RUNTIME");return result.result==cipher::desktop::NativeChoice::Selected?result.path.string():std::string{};
}
void App::change_boot_rom(bool cgb){
 auto& target=cgb?options_.cgb_bios:options_.dmg_bios;std::string old=target;std::string path=choose_path(cgb?"Load Game Boy Color BIOS":"Load Game Boy BIOS",false,{"*.bin","*.BIN","*.rom","*.bios"});if(path.empty())return;
 {std::error_code ec;auto n=fs::file_size(path,ec);if(ec||(!cgb&&n!=256)||(cgb&&n!=2048&&n!=2304)){toast("INVALID BIOS SIZE FOR SELECTED CORE");return;}}
 target=path;
 if(core_&&((api_==&gbc)==cgb)){if(!create_core_for_rom(rom_bytes_,rom_path_,api_)){target=old;toast("BIOS CHANGE FAILED: "+status_);return;}}
 toast(std::string(cgb?"GBC":"GB")+" BIOS LOADED");if(!save_ui_options())toast("SETTINGS SAVE FAILED");
}
fs::path App::output_path(bool video){
 fs::path dir=video&&!options_.video_dir.empty()?fs::path(options_.video_dir):paths::folder(video?"Videos":"Screenshots");if(dir.empty())return {};std::error_code ec;fs::create_directories(dir,ec);if(ec)return {};
 std::string base=rom_title_.empty()?"GB":rom_title_;for(char& c:base)if(!std::isalnum(static_cast<unsigned char>(c))&&c!='-'&&c!='_')c='_';base+="-"+std::to_string(std::time(nullptr));auto path=dir/(base+(video?".avi":".png"));for(int i=1;fs::exists(path,ec)&&!ec;++i)path=dir/(base+"-"+std::to_string(i)+(video?".avi":".png"));return ec?fs::path{}:path;
}
void App::capture_screen(){if(!core_){toast("LOAD A GAME FIRST");return;}auto p=output_path(false);toast(!p.empty()&&cipher::capture::writePng(p.string(),api_->image(core_),160,144)?"SCREENSHOT SAVED: "+p.filename().string():"SCREENSHOT FAILED");}
void App::start_record(){if(!core_||avi_.isOpen()){toast("RECORDING REQUIRES A GAME AND IDLE RECORDER");return;}recording_path_=output_path(true);if(recording_path_.empty()||!avi_.open(recording_path_.string(),160,144,4194304,32768,70224)){toast("VIDEO OPEN FAILED");return;}clear_history();record_start_=Clock::now();if(options_.record_toast)toast("RECORDING VIDEO");}
void App::stop_record(){if(!avi_.isOpen())return;bool good=avi_.healthy();bool closed=avi_.close();toast(good&&closed?"VIDEO SAVED: "+recording_path_.filename().string():"VIDEO CLOSED - SIZE OR I/O LIMIT");}
void App::dispatch(int id){
 if(id>=Menu0+1&&id<=Menu0+int(menus.size())){focus_hit_=-1;int next=id-Menu0;menu_=menu_==next?0:next;submenu_=0;pressed_.clear();if(core_)api_->buttons(core_,0);sound_.clear();render_main();return;}
 if(!enabled(id))return;
 if(id==SpeedGroup||id==PaletteGroup||id==AudioGroup||id==RecordGroup){submenu_=id;render_main();return;}
 menu_=submenu_=0;focus_hit_=-1;bool save=false;
 if(id>=Pref0&&id<Pref0+7){pref_=id-Pref0;}
 else if(id>=ProfileAudio0&&id<ProfileAudio0+4){auto& mask=audio_tab_?options_.gbc_audio:options_.gb_audio;mask^=1u<<(id-ProfileAudio0);if(core_&&audio_tab_==int(profile())){api_->audio_mask(core_,audio_mask());sound_.clear();clear_history();}save=true;}
 else if(id>=Audio0&&id<Audio0+4){audio_mask()^=1u<<(id-Audio0);api_->audio_mask(core_,audio_mask());sound_.clear();clear_history();save=true;}
 else if(id>=Binding0&&id<Binding0+120){int q=id-Binding0;capture_core_=q/100;capture_row_=(q%100)/2;capture_device_=q%2;if(capture_row_>=cipher::kActionCount)capture_row_=-1;}
 else if(id>=Palette0&&id<Palette0+12){if(boot_gb_in_gbc_){clear_history();palette_index_=id-Palette0;if(core_&&api_==&gbc&&!(rom_bytes_[0x143]&0x80))ciphergbc_select_dmg_palette(core_,palette_index_);save=true;toast(std::string("GBC PALETTE: ")+cipher::gbc_palette::presets[palette_index_].label);}}
 else switch(id){
 case Open:open_rom();break;case Reset:reset_rom();break;case Quit:running_=false;return;
 case LoadDmgBios:change_boot_rom(false);break;case LoadCgbBios:change_boot_rom(true);break;
 case Preferences:audio_tab_=profile();set_panel(Panel::Preferences);return;case Shortcuts:set_panel(Panel::Shortcuts);return;case Controller:return_panel_=panel_==Panel::Preferences?Panel::Preferences:Panel::Game;set_panel(Panel::Controller);return;case About:set_panel(Panel::About);return;case Back:set_panel(panel_==Panel::Controller?return_panel_:Panel::Game);return;
 case TabGB:case TabGBC:controller_tab_=id==TabGBC;capture_row_=-1;break;case AudioGB:case AudioGBC:audio_tab_=id==AudioGBC;break;case StatusBar:options_.status_bar=!options_.status_bar;save=true;break;case ThemeSystem:case ThemeLight:case ThemeDark:options_.appearance=id-ThemeSystem;cipher::desktop::appearance=options_.appearance;save=true;break;
 case Full:set_display(1);return;case Stretch:set_display(2);return;case Windowed:set_display(0);return;
 case BootGB:boot_gb_in_gbc_=!boot_gb_in_gbc_;save=true;toast(std::string("BOOT GB ROM IN GBC: ")+(boot_gb_in_gbc_?"ON":"OFF")+" - RESET TO APPLY");break;
 case Pause:paused_=!paused_;sound_.clear();if(core_)api_->buttons(core_,0);break;
 case Mute:options_.muted=!options_.muted;save=true;sound_.clear();break;
 case Speed100:case Speed50:case Speed25:options_.speed=id==Speed100?100:id==Speed50?50:25;save=true;sound_.clear();break;
 case AutoDevice:case KeyboardDevice:options_.keyboard_only=id==KeyboardDevice;save=true;pressed_.clear();break;
 case Record:start_record();if(avi_.isOpen()&&panel_!=Panel::Game){set_panel(Panel::Game);return;}break;case Shot:capture_screen();break;case StopRecord:stop_record();break;
 case RecordToast:options_.record_toast=!options_.record_toast;save=true;break;case RecordTimer:options_.record_timer=!options_.record_timer;save=true;break;
 case CustomVideo:{auto path=choose_path("Configure Video Output Location",true,{});if(!path.empty()){options_.video_dir=path;save=true;toast("VIDEO OUTPUT LOCATION SET");}break;}
 case DefaultVideo:options_.video_dir.clear();save=true;toast("DEFAULT VIDEO OUTPUT LOCATION");break;
 case ResetBindings:working_[controller_tab_]=cipher::ControlSettings::defaults();capture_row_=-1;break;
 case Unassign:if(capture_row_>=0){if(capture_device_==0)working_[capture_core_].keys[capture_row_]=0;else working_[capture_core_].gamepad[capture_row_]=-1;capture_row_=-1;}else toast("SELECT A BINDING TO UNASSIGN");break;
 case SaveBindings:if(working_[0].save(false)&&working_[1].save(true)){controls_=working_;toast("CONTROLLER BINDINGS SAVED");set_panel(return_panel_);return;}toast("CONTROLLER SAVE FAILED");break;
 default:break;}
 if(save&&!save_ui_options())toast("SETTINGS SAVE FAILED");
 reset_pacing();render_main();
}
void App::main_click(int x,int y){mouse_x_=x;mouse_y_=y;focus_hit_=-1;for(size_t n=hits_.size();n>0;--n){if(menu_&&n-1<menu_hit_start_)break;auto hit=hits_[n-1];if(hit.r.contains(x,y)){dispatch(hit.command);return;}}if(menu_){menu_=submenu_=0;reset_pacing();render_main();}}
void App::handle(XEvent& e){
 if(e.type==ClientMessage&&static_cast<Atom>(e.xclient.data.l[0])==wm_close_){running_=false;return;}
 if(e.type==ConfigureNotify&&e.xconfigure.window==main_){main_w_=std::max(1,e.xconfigure.width);main_h_=std::max(1,e.xconfigure.height);render_main();return;}
 if(e.type==Expose&&e.xexpose.count==0)render_main();
 if(e.type==FocusOut){focused_=false;pressed_.clear();held_shortcuts_.clear();if(core_)api_->buttons(core_,0);sound_.clear();reset_pacing();}
 if(e.type==FocusIn){focused_=true;reset_pacing();}
 if(e.type==MotionNotify){bool previous=show_menus_;int old_y=mouse_y_;mouse_x_=e.xmotion.x;mouse_y_=e.xmotion.y;show_menus_=display_mode_&&mouse_y_<kMenuH; if(menu_){for(size_t n=menu_hit_start_;n<hits_.size();++n){auto hit=hits_[n];if(hit.r.contains(mouse_x_,mouse_y_)&&(hit.command==RecordGroup||hit.command==SpeedGroup||(hit.command==AudioGroup&&core_)||(hit.command==PaletteGroup&&boot_gb_in_gbc_))){submenu_=hit.command;break;}}}if(menu_||!core_||panel_!=Panel::Game||old_y<kMenuH||mouse_y_<kMenuH||previous!=show_menus_)render_main();}
 if(e.type==ButtonPress&&e.xbutton.button==Button1)main_click(e.xbutton.x,e.xbutton.y);
 if(e.type==KeyPress){unsigned long k=XLookupKeysym(&e.xkey,0);if(k==XK_Escape){if(!held_shortcuts_.insert(k).second)return;if(capture_row_>=0)capture_row_=-1;else if(menu_){menu_=submenu_=0;focus_hit_=-1;}else if(panel_!=Panel::Game){dispatch(Back);return;}else {set_display((display_mode_+1)%3);return;}render_main();return;}
  if(config_open_&&capture_row_>=0&&capture_device_==0&&k!=NoSymbol){working_[capture_core_].keys[capture_row_]=k;capture_row_=-1;render_main();return;}
  if((panel_!=Panel::Game||!bound_key(k))&&(k==XK_F6||k==XK_Alt_L||k==XK_Alt_R)){if(!menu_)dispatch(Menu0+1);focus_hit_=int(menu_hit_start_+menus.size());render_main();return;}
  if(!core_&&!menu_&&panel_==Panel::Game&&k==XK_Return){dispatch(Open);return;}
  if(panel_!=Panel::Game||menu_){int first=menu_?int(menu_hit_start_):0,last=int(hits_.size())-1;if(last<first)return;if(k==XK_Tab||k==XK_Down||k==XK_Up||k==XK_Left||k==XK_Right){int delta=(k==XK_Up||k==XK_Left||(k==XK_Tab&&(e.xkey.state&ShiftMask)))?-1:1;int n=focus_hit_;for(int i=0;i<=last-first;++i){n=n<first||n>last?(delta>0?first:last):first+(n-first+delta+last-first+1)%(last-first+1);if(enabled(hits_[n].command))break;}focus_hit_=n;render_main();}else if((k==XK_Return||k==XK_space)&&focus_hit_>=first&&focus_hit_<=last){int id=hits_[focus_hit_].command;focus_hit_=-1;dispatch(id);}return;}
  if((e.xkey.state&ControlMask)&&(k==XK_o||k==XK_O)){if(held_shortcuts_.insert(k).second)open_rom();return;}
  if(!bound_key(k)&&(k==XK_F11||k==XK_F5||k==XK_F12||k==XK_F8||k==XK_F9||k==XK_F10)){
    if(!held_shortcuts_.insert(k).second)return;
    if(k==XK_F11)set_display(display_mode_?0:1);else if(k==XK_F5)reset_rom();else if(k==XK_F12){capture_screen();render_main();}else if(k==XK_F8)dispatch(Pause);else if(k==XK_F9)dispatch(Record);else dispatch(StopRecord);return;
  }
  pressed_.insert(k);
 }
 if(e.type==KeyRelease){auto k=XLookupKeysym(&e.xkey,0);pressed_.erase(k);held_shortcuts_.erase(k);}
}
bool App::action_down(int i)const{
 const auto& bind=controls_[profile()];
 const bool key=bind.keys[i]!=0&&pressed_.count(bind.keys[i]);
 // Gameplay stays exclusive; host-only transport shortcuts also accept keys with a pad attached.
 if(pad_.connected()&&!options_.keyboard_only)return pad_.button(bind.gamepad[i])||pad_.axis_direction(bind.gamepad[i])||(i>=cipher::kButtonCount&&key);
 return key;
}
void App::clear_history(){if(api_)for(auto* state:history_)api_->destroy(state);history_.clear();history_phase_=0;rewinding_=false;}
void App::remember(){
 if(avi_.isOpen()||history_phase_++%2)return;
 auto* state=api_->clone(core_);if(!state)return;
 try{history_.push_back(state);}catch(...){api_->destroy(state);return;}
 // 180 two-frame snapshots ~= six seconds. Immutable ROM shared; bounded mutable history.
 if(history_.size()>180){api_->destroy(history_.front());history_.pop_front();}
}
void App::rewind_step(){
 if(history_.empty())return;
 auto* state=history_.back();history_.pop_back();api_->destroy(core_);core_=state;
 api_->audio_mask(core_,audio_mask());api_->buttons(core_,0);
 int16_t discard[1024];while(api_->audio_read(core_,discard,1024)){}
}
void App::read_inputs() {
    bool was_connected=pad_.connected();pad_.poll();
    if(config_open_) {
        if(was_connected!=pad_.connected())render_main();
        if(capture_row_>=0 && capture_device_==1) {
            int b=pad_.newly_pressed_button();
            if(b>=0) { working_[capture_core_].gamepad[capture_row_]=b;capture_row_=-1;render_config(); }
        }
        return;
    }
    if(panel_==Panel::Preferences&&pref_==3&&was_connected!=pad_.connected())render_main();
    if(!core_) return;
    if(!active()){api_->buttons(core_,0);return;}
    uint8_t mask=0;
    // Hot-plug policy: connected SDL-compatible gamepad takes priority over keyboard;
    // on disconnect the keyboard is used automatically, without restarting emulation.
    for(int i=0;i<cipher::kButtonCount;++i) {
        bool pressed=action_down(i);
        if(pressed) mask |= static_cast<uint8_t>(1u << i);
    }
    api_->buttons(core_,mask);
}
void App::drain_audio(){
    if(!core_)return;
    int16_t samples[1024];
    size_t ready=api_->audio_available(core_);
    while(ready){
        size_t n=api_->audio_read(core_,samples,std::min<size_t>(ready,1024));
        if(!n)break;
        if(avi_.isOpen())avi_.addAudio(samples,int(n));
        if(!options_.muted){
            if(running_speed_==100)sound_.push(samples,n);
            else{int16_t paced[4096];size_t count=0;for(size_t i=0;i<n;++i){audio_phase_+=100;while(audio_phase_>=unsigned(running_speed_)){paced[count++]=samples[i];audio_phase_-=unsigned(running_speed_);}}if(count)sound_.push(paced,count);}
        }
        ready-=n;
    }
}
void App::reset_pacing(){
    next_frame_=Clock::now();
    speed_epoch_=next_frame_;
    speed_frames_=0;
    measured_fps_=measured_percent_=0;
    speed_valid_=false;
}
void App::update_speed(Clock::time_point now){
    const auto elapsed=std::chrono::duration<double>(now-speed_epoch_).count();
    if(elapsed<1.0)return;
    measured_fps_=double(speed_frames_)/elapsed;
    measured_percent_=measured_fps_*100.0*70224.0/4194304.0;
    speed_epoch_=now;
    speed_frames_=0;
    speed_valid_=true;
    if(log_speed_)std::cerr<<"CipherGB_GBC runtime speed "<<measured_percent_
                           <<"% ("<<measured_fps_<<" FPS)"<<std::endl;
}
int App::run(const cipher::frontend::LaunchOptions& launch) {
    try { init(); if(!launch.file.empty())open_rom(launch.file,launch.cart); }
    catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; shutdown(); return 1; }
    reset_pacing();
    auto next_input_poll=Clock::now();
    while(running_){
        while(XPending(d_)){ XEvent e{};XNextEvent(d_,&e);handle(e); }
        auto now=Clock::now();
        // 250 Hz sampling avoids repeatedly pumping SDL in a sub-ms wait.
        if(now>=next_input_poll){
            read_inputs();
            next_input_poll=now+std::chrono::milliseconds(4);
        }
        if(active()){
            bool rw=!avi_.isOpen()&&action_down(8);
            int speed=rw?100:effective_speed();if(rw!=rewinding_){if(log_speed_)std::cerr<<"Rewind "<<(rw?"start":"end")<<" core="<<api_->model<<" frame="<<api_->frame_count(core_)<<std::endl;rewinding_=rw;audio_phase_=0;sound_.clear();reset_pacing();}if(speed!=running_speed_){running_speed_=speed;audio_phase_=0;sound_.clear();reset_pacing();}
            auto frame_period=kFramePeriod*100/running_speed_;
            if(now>=next_frame_){
                // Fixed-deadline scheduling prevents accumulating 1-4ms of
                // delay per frame. If temporarily late, emulate up to three
                // frames but present only the newest framebuffer once.
                unsigned catchup=0;
                do {
                    if(rewinding_){rewind_step();}
                    else{remember();api_->frame(core_);++speed_frames_;
                    if(avi_.isOpen()){avi_.addFrame(api_->image(core_));if(!avi_.healthy())stop_record();}
                    drain_audio();}
                    next_frame_+=frame_period;
                    ++catchup;
                    now=Clock::now();
                } while(now>=next_frame_ && catchup<3);
                // Do not fast-forward indefinitely after a window drag,
                // suspension or slow host frame. Audio stays bounded.
                if(now>next_frame_+3*frame_period)next_frame_=now+frame_period;
                if(!rewinding_)update_speed(now);
                render_main();
            }
        }else{
            // Paused or idle: never accumulate emulation work.
            rewinding_=false;
            next_frame_=now;
            speed_epoch_=now;
            speed_frames_=0;
            speed_valid_=false;
            if(notice_until_!=Clock::time_point{}&&now>=notice_until_){notice_until_={};render_main();}
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
        const auto remaining=next_frame_-Clock::now();
        if(remaining>std::chrono::microseconds(1500)){
            // Short bounded sleeps preserve menu/gamepad responsiveness.
            std::this_thread::sleep_for(std::min(remaining,std::chrono::duration_cast<Clock::duration>(std::chrono::milliseconds(2))));
        }else if(remaining>Clock::duration::zero()){
            std::this_thread::sleep_until(next_frame_);
        }else std::this_thread::yield();
    }
    shutdown();return 0;
}
}
int main(int argc,char** argv) {
    if(argc>1&&std::string(argv[1])=="--native-chooser-helper"){try{_exit(cipher::desktop::runNativeChooserHelper(argc,argv));}catch(...){_exit(1);}}
    if(argc==2 && std::string(argv[1])=="--version"){std::cout<<"CipherGB_GBC " CIPHER_PRODUCT_VERSION "\n";return 0;}
    cipher::frontend::LaunchOptions launch;std::string error;
    if(!cipher::frontend::parse_launch(argc,argv,launch,error)){std::cerr<<error<<'\n';return 2;}
    if(launch.help){std::cout<<"CipherGB_GBC " CIPHER_PRODUCT_VERSION "\nUsage: CipherGB_GBC [--mapper ROM|MBC1|MB1M|MBC2|MBC3|MBC5] [--ram-bytes N] [--battery] [--rumble] [--timer] [ROM or ZIP]\n"
        <<"Explicit metadata applies only to the initial ROM; no input files are modified.\n";return 0;}
    App app;return app.run(launch);
}
