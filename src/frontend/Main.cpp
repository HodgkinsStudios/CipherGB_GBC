// CipherGB_GBC v0.3 — Created by Jacob Hodgkins
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <filesystem>
#include "Controls.hpp"
#include "FileDialog.hpp"
#include "RomArchive.hpp"
#include "Gamepad.hpp"
#include "AudioOutput.hpp"
#include "FrontendOptions.hpp"
#include "CartridgeOptions.hpp"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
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

namespace {
using Clock = std::chrono::steady_clock;
constexpr uint32_t kMenuH=38;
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
    const char* model;
};
const Api gb{ciphergb_create,ciphergb_destroy,ciphergb_load_rom,ciphergb_set_boot_rom,ciphergb_reset,
    ciphergb_set_buttons,ciphergb_run_frame,ciphergb_framebuffer,ciphergb_rom_info,
    ciphergb_battery_size,ciphergb_export_battery,ciphergb_import_battery,ciphergb_rtc_catch_up_since,
    ciphergb_audio_available,ciphergb_audio_read,"GB"};
const Api gbc{ciphergbc_create,ciphergbc_destroy,ciphergbc_load_rom,ciphergbc_set_boot_rom,ciphergbc_reset,
    ciphergbc_set_buttons,ciphergbc_run_frame,ciphergbc_framebuffer,ciphergbc_rom_info,
    ciphergbc_battery_size,ciphergbc_export_battery,ciphergbc_import_battery,ciphergbc_rtc_catch_up_since,
    ciphergbc_audio_available,ciphergbc_audio_read,"GBC"};
class App {
public:
    int run(const cipher::frontend::LaunchOptions& launch);
private:
    Display* d_ = nullptr;
    int screen_ = 0;
    Window main_=0, config_=0;
    Atom wm_close_=None;
    GC gc_{};
    Pixmap backbuffer_=0;
    unsigned buffer_w_=0,buffer_h_=0;
    XImage* image_=nullptr;
    unsigned image_w_=0,image_h_=0;
    std::vector<int> image_x_map_;
    XFontStruct* font_=nullptr;
    unsigned main_w_=760, main_h_=630;
    const Api* api_=nullptr;
    CipherCore* core_=nullptr;
    std::string rom_title_,rom_path_;
    std::string status_="Ready - File > Open GB/GBC ROM";
    std::vector<uint8_t> rom_bytes_;
    cipher::frontend::Options options_=cipher::frontend::load_options();
    bool boot_gb_in_gbc_=options_.boot_gb_in_gbc;
    unsigned palette_index_=options_.palette;
    bool palette_submenu_=false;
    cipher::ControlSettings controls_=cipher::ControlSettings::load();
    cipher::Gamepad pad_;
    cipher::AudioOutput sound_;
    std::set<unsigned long> pressed_;
    bool running_=true;
    bool config_open_=false;
    int menu_=0; // 0 closed, 1 File, 2 Config (including palette flyout)
    int capture_row_=-1, capture_device_=0; // 0=keyboard, 1=gamepad
    int last_pad_button_=-1;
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
    void render_config();
    void set_fill(unsigned long rgb);
    void main_click(int x,int y);
    void config_click(int x,int y);
    void show_config();
    void close_config();
    void open_rom(const std::string& filename="",const cipher::frontend::CartridgeOptions& cart={});
    void reset_rom();
    bool save_ui_options();
    void save_battery();
    void load_battery(const Api* api,CipherCore* core,const std::string& rom_path);
    bool create_core_for_rom(const std::vector<uint8_t>& data,const std::string& file);
    void handle(XEvent& e);
    void drain_audio();
    void read_inputs();
    void reset_pacing();
    void update_speed(Clock::time_point now);
};
void App::set_fill(unsigned long rgb) { XSetForeground(d_,gc_,rgb); }
// Draw target helpers: select via member variable by setting X drawable explicitly.
void App::init() {
    d_ = XOpenDisplay(nullptr);
    if(!d_) throw std::runtime_error("Cannot open X11 display. Run from an Ubuntu graphical session.");
    screen_=DefaultScreen(d_);
    const auto black=BlackPixel(d_,screen_);
    main_=XCreateSimpleWindow(d_,RootWindow(d_,screen_),100,100,main_w_,main_h_,0,black,black);
    XStoreName(d_,main_,"CipherGB_GBC");
    // Keep all twelve radio entries reachable in the flyout on normal WMs.
    XSizeHints hints{};
    hints.flags=PMinSize;hints.min_width=680;hints.min_height=405;
    XSetWMNormalHints(d_,main_,&hints);
    XSelectInput(d_,main_,ExposureMask|ButtonPressMask|PointerMotionMask|KeyPressMask|KeyReleaseMask|StructureNotifyMask);
    wm_close_=XInternAtom(d_,"WM_DELETE_WINDOW",False);
    XSetWMProtocols(d_,main_,&wm_close_,1);
    gc_=XCreateGC(d_,main_,0,nullptr);
    font_=XLoadQueryFont(d_,"-misc-fixed-medium-r-normal--14-*-*-*-*-*-iso8859-1");
    if(!font_) font_=XLoadQueryFont(d_,"fixed");
    if(font_) XSetFont(d_,gc_,font_->fid);
    XMapWindow(d_,main_);
}
void App::shutdown() {
    save_battery();
    if(api_&&core_) api_->destroy(core_);
    sound_.clear();
    if(!d_) return;
    if(config_) XDestroyWindow(d_,config_);
    if(image_) XDestroyImage(image_);
    if(backbuffer_) XFreePixmap(d_,backbuffer_);
    if(font_) XFreeFont(d_,font_);
    if(gc_) XFreeGC(d_,gc_);
    if(main_) XDestroyWindow(d_,main_);
    XCloseDisplay(d_); d_=nullptr;
}
void App::render_main() {
    const unsigned w=main_w_,h=main_h_;
    if(!backbuffer_ || w!=buffer_w_ || h!=buffer_h_){
        if(backbuffer_)XFreePixmap(d_,backbuffer_);
        backbuffer_=XCreatePixmap(d_,main_,w,h,DefaultDepth(d_,screen_));
        buffer_w_=w;buffer_h_=h;
    }
    const Drawable target=backbuffer_?Drawable(backbuffer_):Drawable(main_);
    XSetForeground(d_,gc_,0x000000); XFillRectangle(d_,target,gc_,0,0,w,h);
    render_game();
    XSetForeground(d_,gc_,0xECECEC); XFillRectangle(d_,target,gc_,0,0,w,kMenuH);
    XSetForeground(d_,gc_,0xD5D5D5); XDrawLine(d_,target,gc_,0,37,w,37);
    if(menu_==1 || menu_==2) {
        XSetForeground(d_,gc_,0xC8DBEF);
        XFillRectangle(d_,target,gc_,menu_==1?8:71,4,menu_==1?53:77,30);
    }
    auto label=[&](int x,int y,const std::string& msg,unsigned long col=0x222222){
        set_fill(col);XDrawString(d_,target,gc_,x,y,msg.c_str(),static_cast<int>(msg.size()));
    };
    label(20,25,"File"); label(81,25,"Config");
    if(menu_) {
        const int x=(menu_==1?8:71), y=38, width=(menu_==1?240:290), count=3;
        XSetForeground(d_,gc_,0xF4F4F4); XFillRectangle(d_,target,gc_,x,y,width,count*32);
        XSetForeground(d_,gc_,0xAAAAAA); XDrawRectangle(d_,target,gc_,x,y,width,count*32);
        if(menu_==1) { label(x+12,y+21,"Open GB/GBC ROM..."); label(x+12,y+53,"Reset"); label(x+12,y+85,"Exit"); }
        else {
            label(x+12,y+21,"Controller...");
            label(x+12,y+53,std::string(boot_gb_in_gbc_?"[x] ":"[ ] ")+"Boot GB Rom in GBC");
            label(x+12,y+85,"GBC Palette >",boot_gb_in_gbc_?0x222222:0x999999);
            if(palette_submenu_ && boot_gb_in_gbc_){
                constexpr int row_h=24;
                const int sub_width=295;
                const int sub_x=(int(w)>=x+width+sub_width)?x+width:std::max(0,x-sub_width);
                const int sub_y=102;
                XSetForeground(d_,gc_,0xF4F4F4);
                XFillRectangle(d_,target,gc_,sub_x,sub_y,sub_width,int(cipher::gbc_palette::presets.size())*row_h);
                XSetForeground(d_,gc_,0xAAAAAA);
                XDrawRectangle(d_,target,gc_,sub_x,sub_y,sub_width,int(cipher::gbc_palette::presets.size())*row_h);
                for(unsigned i=0;i<cipher::gbc_palette::presets.size();++i){
                    const int ry=sub_y+int(i)*row_h;
                    if(i==palette_index_){
                        XSetForeground(d_,gc_,0xD9E7F8);
                        XFillRectangle(d_,target,gc_,sub_x+1,ry+1,sub_width-1,row_h-1);
                    }
                    label(sub_x+12,ry+17,std::string(i==palette_index_?"(o) ":"( ) ")+
                        cipher::gbc_palette::presets[i].label);
                }
            }
        }
    }
    // Title bar of the application remains unchanged; information lives in a bottom status strip.
    XSetForeground(d_,gc_,0x1C1C1C); XFillRectangle(d_,target,gc_,0,h-28,w,28);
    label(10,int(h)-10,status_,0xDDDDDD);
    if(core_ && !config_open_ && speed_valid_){
        char speed[64];
        std::snprintf(speed,sizeof(speed),"Speed %.1f%%  /  %.1f FPS",measured_percent_,measured_fps_);
        const int width=font_?XTextWidth(font_,speed,int(std::strlen(speed))):int(std::strlen(speed))*8;
        label(std::max(10,int(w)-width-10),int(h)-10,speed,0x8CE89B);
    }
    if(backbuffer_)XCopyArea(d_,backbuffer_,main_,gc_,0,0,w,h,0,0);
    XFlush(d_);
}
void App::render_game() {
    if(!core_ || !api_) return;
    const auto viewport=cipher::frontend::game_viewport(int(main_w_),int(main_h_));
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
void App::render_config() {
    if(!config_) return;
    const int w=730;
    XSetForeground(d_,gc_,0xF3F4F7); XFillRectangle(d_,config_,gc_,0,0,w,490);
    auto label=[&](int x,int y,const std::string& s,unsigned long color=0x202020) {
        XSetForeground(d_,gc_,color); XDrawString(d_,config_,gc_,x,y,s.c_str(),static_cast<int>(s.size()));
    };
    auto block=[&](int x,int y,int width,int height,unsigned long color) {
        XSetForeground(d_,gc_,color); XFillRectangle(d_,config_,gc_,x,y,width,height);
    };
    label(24,35,"Controller Configuration",0x152034);
    label(24,61,"Click a mapping, then press a keyboard key or gamepad button.",0x414550);
    label(24,82,pad_.device_name(),0x345070);
    label(215,113,"Keyboard"); label(446,113,"Gamepad");
    for(int i=0;i<cipher::kButtonCount;++i) {
        int y=126+i*34;
        block(20,y,690,32,(i%2)?0xE7E9EC:0xFFFFFF);
        label(36,y+21,cipher::kButtonLabels[i]);
        for(int device=0;device<2;++device) {
            int x=device==0?191:424;
            bool selected=(capture_row_==i && capture_device_==device);
            block(x,y+2,205,28,selected?0xD1EAFB:0xDCE0E6);
            std::string value=selected?"Press input...":
                (device==0?cipher::key_name(controls_.keys[i]):cipher::gamepad_name(controls_.gamepad[i]));
            label(x+10,y+20,value);
        }
    }
    struct Btn {int x; const char* title;};
    for(auto b : {Btn{120,"Reset"},Btn{303,"Save"},Btn{486,"Return"}}) {
        block(b.x,425,130,40,0xCCD6E4); label(b.x+30,450,b.title);
    }
    XFlush(d_);
}
void App::show_config() {
    if(config_) return;
    sound_.clear();
    config_open_=true; menu_=0;
    config_=XCreateSimpleWindow(d_,RootWindow(d_,screen_),220,170,730,490,1,0x999999,0xFFFFFF);
    XStoreName(d_,config_,"CipherGB_GBC");
    XSetWMProtocols(d_,config_,&wm_close_,1);
    XSelectInput(d_,config_,ExposureMask|ButtonPressMask|KeyPressMask|StructureNotifyMask);
    XMapRaised(d_,config_); XSetInputFocus(d_,config_,RevertToPointerRoot,CurrentTime);
    render_main(); render_config();
}
void App::close_config() {
    if(!config_) return;
    XDestroyWindow(d_,config_); config_=0; config_open_=false;
    capture_row_=-1; pressed_.clear();
    XSetInputFocus(d_,main_,RevertToPointerRoot,CurrentTime); reset_pacing(); render_main();
}
void App::save_battery() {
    if(!api_||!core_||rom_path_.empty())return;
    const size_t n=api_->battery_size(core_);
    if(!n)return;
    std::vector<uint8_t> ram(n);
    if(api_->battery_export(core_,ram.data(),ram.size()))return;
    const std::string tmp=rom_path_+".sav.tmp",dest=rom_path_+".sav";
    std::ofstream f(tmp,std::ios::binary|std::ios::trunc);
    if(!f)return;
    f.write(reinterpret_cast<const char*>(ram.data()),static_cast<std::streamsize>(ram.size()));
    f.close();
    if(f) {if(std::rename(tmp.c_str(),dest.c_str())!=0) std::remove(tmp.c_str());}
    else std::remove(tmp.c_str());
    CipherRomInfo info{};
    if(api_->info(core_,&info)==0 && (info.cartridge_type==0x0f || info.cartridge_type==0x10)){
        const auto now=std::time(nullptr);
        const uint64_t seconds=now>0 ? uint64_t(now) : 0;
        // Separate timestamp keeps the 16-byte CGRT v1 footer unchanged,
        // preserving all existing save files and core API battery sizes.
        const std::string rtc_tmp=rom_path_+".rtc.tmp",rtc_dest=rom_path_+".rtc";
        std::ofstream t(rtc_tmp,std::ios::binary|std::ios::trunc);
        if(t){
            const uint8_t magic[4]={'C','G','T','S'};
            t.write(reinterpret_cast<const char*>(magic),4);
            for(unsigned i=0;i<8;i++)t.put(char(seconds>>(i*8)));
            t.close();
            if(t) {if(std::rename(rtc_tmp.c_str(),rtc_dest.c_str())!=0)std::remove(rtc_tmp.c_str());}
            else std::remove(rtc_tmp.c_str());
        }
    }
}
void App::load_battery(const Api* api,CipherCore* core,const std::string& rom_path) {
    const size_t n=api->battery_size(core);
    if(!n)return;
    std::ifstream f(rom_path+".sav",std::ios::binary|std::ios::ate);
    if(!f)return;
    const auto len=f.tellg();
    // Old raw SRAM-only saves still load on MBC3 RTC cartridges.
    if(len!=std::streamoff(n) && !(n>=16 && len==std::streamoff(n-16)))return;
    f.seekg(0);std::vector<uint8_t> ram(static_cast<size_t>(len));
    if(f.read(reinterpret_cast<char*>(ram.data()),len) &&
       api->battery_import(core,ram.data(),ram.size())==0){
        CipherRomInfo info{};
        if(api->info(core,&info)==0 && (info.cartridge_type==0x0f || info.cartridge_type==0x10)){
            std::ifstream rtc(rom_path+".rtc",std::ios::binary|std::ios::ate);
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
    const std::string file=filename.empty()?cipher::choose_rom_file():filename;
    if(file.empty()) { render_main(); return; }
    cipher::RomFile loaded;
    std::string error;
    if (!cipher::read_rom_file(file, loaded, error)) {
        status_ = error;
        if (std::getenv("CIPHERGB_ROM_LOG")) std::cerr << "ROM load failed: " << status_ << '\n';
        render_main(); return;
    }
    if (!cipher::frontend::apply_cartridge_options(loaded.bytes,cart,error)) {
        status_=error;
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
        reset_pacing(); render_main();
    } else {
        if (std::getenv("CIPHERGB_ROM_LOG")) std::cerr << "ROM load failed: " << status_ << '\n';
        render_main();
    }
}
bool App::create_core_for_rom(const std::vector<uint8_t>& data,const std::string& file){
    if(data.size()<0x150)return false;
    const bool is_gbc=(data[0x143]&0xc0)==0xc0 || data[0x143]==0x80;
    const Api* chosen=(is_gbc||boot_gb_in_gbc_)?&gbc:&gb;
    CipherCore* instance=chosen->create();
    if(!instance) { status_="Unable to allocate emulator core"; return false; }
    // Optional, user-supplied boot ROMs; never bundle copyrighted boot images.
    const char* boot_env=chosen==&gb?"CIPHERGB_DMG_BOOT_ROM":"CIPHERGBC_BOOT_ROM";
    if(const char* bios_path=std::getenv(boot_env)) {
        std::ifstream boot_stream(bios_path,std::ios::binary|std::ios::ate);
        const std::streamoff length=boot_stream?std::streamoff(boot_stream.tellg()):std::streamoff(-1);
        if(length!=std::streamoff(256) && !(chosen==&gbc && (length==std::streamoff(2048) || length==std::streamoff(2304)))) {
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
    save_battery();
    load_battery(chosen,instance,file);
    sound_.clear();
    if(api_ && core_) api_->destroy(core_);
    api_=chosen;core_=instance;rom_path_=file;rom_bytes_=data;
    rom_title_=info.title;
    status_=std::string(chosen->model)+" | "+rom_title_;
    reset_pacing();
    return true;
}
void App::reset_rom() {
    menu_=0;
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
    render_main();
}
bool App::save_ui_options(){
    options_.boot_gb_in_gbc=boot_gb_in_gbc_;
    options_.palette=palette_index_;
    return cipher::frontend::save_options(options_);
}
void App::main_click(int x,int y) {
    if(y<38){
        const int next=(x>=8&&x<66)?1:((x>=71&&x<155)?2:0);
        menu_=(menu_==next)?0:next;
        palette_submenu_=false;
        render_main();return;
    }
    if(menu_==2 && palette_submenu_ && boot_gb_in_gbc_){
        constexpr int sub_width=295,sub_height=int(cipher::gbc_palette::presets.size())*24;
        const int sub_x=(int(main_w_)>=71+290+sub_width)?361:std::max(0,71-sub_width);
        if(x>=sub_x && x<sub_x+sub_width && y>=102 && y<102+sub_height){
            const unsigned chosen=unsigned((y-102)/24);
            palette_index_=cipher::gbc_palette::sanitize(int(chosen));
            if(core_ && api_==&gbc && !(rom_bytes_[0x143]&0x80))
                ciphergbc_select_dmg_palette(core_,palette_index_);
            const bool saved=save_ui_options();
            status_=std::string("GBC Palette: ")+cipher::gbc_palette::presets[palette_index_].label+
                     (saved?"":" (setting not saved)");
            menu_=0;palette_submenu_=false;render_main();return;
        }
    }
    if(menu_){
        const int bx=(menu_==1?8:71), width=(menu_==1?240:290);
        if(x>=bx&&x<bx+width&&y>=38&&y<38+3*32){
            const int choice=(y-38)/32;
            if(menu_==2){
                if(choice==0){menu_=0;palette_submenu_=false;show_config();return;}
                if(choice==1){
                    boot_gb_in_gbc_=!boot_gb_in_gbc_;
                    const bool saved=save_ui_options();
                    status_=std::string("Boot GB Rom in GBC: ")+(boot_gb_in_gbc_?"ON":"OFF")+
                     (core_?" - Reset to switch core":"")+(saved?"":" (setting not saved)");
                    menu_=0;palette_submenu_=false;render_main();return;
                }
                if(choice==2 && boot_gb_in_gbc_){palette_submenu_=!palette_submenu_;render_main();return;}
                menu_=0;palette_submenu_=false;render_main();return;
            }
            menu_=0;palette_submenu_=false;
            if(choice==0){open_rom();return;}
            if(choice==1){reset_rom();return;}
            if(choice==2){running_=false;return;}
        }
    }
    menu_=0;palette_submenu_=false;render_main();
}
void App::config_click(int x,int y) {
    if(y>=126&&y<126+34*cipher::kButtonCount) {
        int row=(y-126)/34;
        int dev=(x>=191&&x<396)?0:((x>=424&&x<629)?1:-1);
        if(dev!=-1) { capture_row_=row;capture_device_=dev; }
    }
    if(y>=425&&y<467) {
        if(x>=120&&x<250) { controls_=cipher::ControlSettings::defaults();capture_row_=-1; }
        if(x>=303&&x<433) {
            bool saved=controls_.save();
            status_=saved?"Controller bindings saved":"Failed to save controller bindings";
            capture_row_=-1;
            if(saved){close_config();return;}
        }
        if(x>=486&&x<616) { close_config(); return; }
    }
    render_config();
}
void App::handle(XEvent& e) {
    if(e.type==ClientMessage && static_cast<Atom>(e.xclient.data.l[0])==wm_close_) {
        if(e.xclient.window==config_) close_config();
        else if(e.xclient.window==main_) running_=false;
        return;
    }
    if(e.type==ConfigureNotify && e.xconfigure.window==main_) {
        main_w_=std::max(300,e.xconfigure.width);
        main_h_=std::max(150,e.xconfigure.height);
        render_main();return;
    }
    if(e.type==Expose && e.xexpose.count==0) {
        if(e.xexpose.window==main_) render_main();
        if(e.xexpose.window==config_) render_config();
    }
    if(e.type==MotionNotify && e.xmotion.window==main_ && menu_==2 &&
       boot_gb_in_gbc_ && !palette_submenu_ &&
       e.xmotion.x>=71 && e.xmotion.x<361 &&
       e.xmotion.y>=102 && e.xmotion.y<134){
        palette_submenu_=true;render_main();
    }
    if(e.type==ButtonPress && e.xbutton.button==Button1) {
        if(e.xbutton.window==main_&&!config_open_) main_click(e.xbutton.x,e.xbutton.y);
        else if(e.xbutton.window==config_) config_click(e.xbutton.x,e.xbutton.y);
    }
    if(e.type==KeyPress) {
        unsigned long k=XLookupKeysym(&e.xkey,0);
        if(e.xkey.window==config_ && capture_row_>=0 && capture_device_==0 && k!=NoSymbol) {
            controls_.keys[capture_row_]=k;capture_row_=-1;render_config();
        } else if(e.xkey.window==config_ && k==XK_Escape) {
            if(capture_row_>=0) {capture_row_=-1;render_config();}
            else close_config();
        } else if(e.xkey.window==main_ && !config_open_) pressed_.insert(k);
    }
    if(e.type==KeyRelease && e.xkey.window==main_) {
        pressed_.erase(XLookupKeysym(&e.xkey,0));
    }
}
void App::read_inputs() {
    pad_.poll();
    if(config_open_) {
        if(capture_row_>=0 && capture_device_==1) {
            int b=pad_.newly_pressed_button();
            if(b>=0) { controls_.gamepad[capture_row_]=b;capture_row_=-1;render_config(); }
        }
        return;
    }
    if(!core_) return;
    uint8_t mask=0;
    // Hot-plug policy: connected SDL-compatible gamepad takes priority over keyboard;
    // on disconnect the keyboard is used automatically, without restarting emulation.
    for(int i=0;i<cipher::kButtonCount;++i) {
        bool pressed=pad_.connected()?
            (pad_.button(controls_.gamepad[i]) || pad_.axis_direction(controls_.gamepad[i])):
            (pressed_.count(controls_.keys[i])!=0);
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
        sound_.push(samples,n);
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
        if(core_ && !config_open_){
            if(now>=next_frame_){
                // Fixed-deadline scheduling prevents accumulating 1-4ms of
                // delay per frame. If temporarily late, emulate up to three
                // frames but present only the newest framebuffer once.
                unsigned catchup=0;
                do {
                    api_->frame(core_);
                    ++speed_frames_;
                    next_frame_+=kFramePeriod;
                    ++catchup;
                    now=Clock::now();
                } while(now>=next_frame_ && catchup<3);
                // Do not fast-forward indefinitely after a window drag,
                // suspension or slow host frame. Audio stays bounded.
                if(now>next_frame_+3*kFramePeriod)next_frame_=now+kFramePeriod;
                update_speed(now);
                drain_audio();
                render_main();
            }
        }else{
            // Paused or idle: never accumulate emulation work.
            next_frame_=now;
            speed_epoch_=now;
            speed_frames_=0;
            speed_valid_=false;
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
    cipher::frontend::LaunchOptions launch;std::string error;
    if(!cipher::frontend::parse_launch(argc,argv,launch,error)){std::cerr<<error<<'\n';return 2;}
    if(launch.help){std::cout<<"Usage: CipherGB_GBC [--mapper ROM|MBC1|MB1M|MBC2|MBC3|MBC5] [--ram-bytes N] [--battery] [--rumble] [--timer] [ROM or ZIP]\n"
        <<"Explicit metadata applies only to the initial ROM; no input files are modified.\n";return 0;}
    App app;return app.run(launch);
}
