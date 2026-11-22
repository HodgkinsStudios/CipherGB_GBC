// CipherGB_GBC v0.2.1 — native Windows desktop frontend.
// Uses the existing DMG/CGB C ABIs and ROM/ZIP reader without hardware changes.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <xinput.h>
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include "RomArchive.hpp"
#include "FrontendOptions.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace {
namespace fs = std::filesystem;
using Clock=std::chrono::steady_clock;
constexpr auto kFramePeriod=std::chrono::nanoseconds((70224LL*1000000000LL)/4194304LL);
constexpr UINT ID_OPEN=100, ID_RESET=101, ID_EXIT=102, ID_CONTROLLER=103, ID_BOOT_CGB=104;
constexpr UINT ID_PALETTE=120, ID_KEY_BASE=200, ID_PAD_BASE=220;
constexpr UINT ID_SAVE_CONTROLS=260, ID_RESET_CONTROLS=261, ID_CLOSE_CONTROLS=262;
constexpr wchar_t kAppClass[]=L"CipherGBGBCNativeWindow", kControlsClass[]=L"CipherGBGBCControlsWindow";
constexpr int kButtonCount=8;
const wchar_t* const kButtonNames[kButtonCount]={L"Right",L"Left",L"Up",L"Down",L"A",L"B",L"Select",L"Start"};
const UINT kDefaultKeys[kButtonCount]={VK_RIGHT,VK_LEFT,VK_UP,VK_DOWN,'X','Z',VK_BACK,VK_RETURN};
const int kDefaultPads[kButtonCount]={14,13,11,12,1,0,4,6};
using GetState=DWORD (WINAPI*)(DWORD,XINPUT_STATE*);
std::wstring wide(const std::string& s) {
    if(s.empty())return {};
    int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
    if(!n)return L"(invalid UTF-8)";
    std::wstring out(size_t(n),L'\0');
    MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,out.data(),n);
    out.pop_back();
    return out;
}
std::string utf8(const std::wstring& s) {
    if(s.empty())return {};
    int n=WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,nullptr,0,nullptr,nullptr);
    if(!n)return {};
    std::string out(size_t(n),'\0');
    WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,out.data(),n,nullptr,nullptr);
    out.pop_back();return out;
}
fs::path config_dir() {
    wchar_t path[32768]{};
    DWORD n=GetEnvironmentVariableW(L"APPDATA",path,32768);
    if(n && n<32768)return fs::path(path)/L"CipherGB_GBC";
    wchar_t temp[MAX_PATH]{};
    if(GetTempPathW(MAX_PATH,temp))return fs::path(temp)/L"CipherGB_GBC";
    return fs::path(L".")/L"CipherGB_GBC";
}
bool atomic_save(const fs::path& dest,const uint8_t* data,size_t n) {
    fs::path tmp=dest;tmp+=L".tmp";
    {std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
     if(!out)return false;
     out.write(reinterpret_cast<const char*>(data),std::streamsize(n));
     if(!out)return false;}
    if(!MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        std::error_code ec;fs::remove(tmp,ec);return false;
    }
    return true;
}
bool read_bytes(const fs::path& path,std::vector<uint8_t>& v,size_t max) {
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if(!f)return false;
    const std::streamoff n=f.tellg();
    if(n<0||uint64_t(n)>max)return false;
    v.resize(size_t(n));f.seekg(0);
    return n==0 || bool(f.read(reinterpret_cast<char*>(v.data()),n));
}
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

// Queue frame-sized PCM buffers with WinMM. Never rewrite an in-flight WAVEHDR.
class WaveAudio {
    HWAVEOUT handle_{};
    std::array<WAVEHDR,16> headers_{};
    std::array<std::array<int16_t,1024>,16> buffers_{};
    size_t next_{};
public:
    WaveAudio() {
        WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;
        fmt.nChannels=1;fmt.nSamplesPerSec=32768;fmt.wBitsPerSample=16;
        fmt.nBlockAlign=2;fmt.nAvgBytesPerSec=65536;
        if(waveOutOpen(&handle_,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR)handle_=nullptr;
    }
    ~WaveAudio(){if(handle_){clear();waveOutClose(handle_);}}
    void clear(){
        if(!handle_)return;
        waveOutReset(handle_);
        for(auto& h:headers_){
            if(h.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(handle_,&h,sizeof(h));
            h={};
        }
        next_=0;
    }
    void push(const int16_t* samples,size_t count){
        if(!handle_||!count)return;
        auto& h=headers_[next_];
        if(h.dwFlags&WHDR_PREPARED) {
            if(!(h.dwFlags&WHDR_DONE))return; // Drop rather than grow latency.
            if(waveOutUnprepareHeader(handle_,&h,sizeof(h))!=MMSYSERR_NOERROR)return;
        }
        h={};
        auto& buffer=buffers_[next_];
        count=std::min(count,buffer.size());
        std::copy_n(samples,count,buffer.begin());
        h.lpData=reinterpret_cast<LPSTR>(buffer.data());
        h.dwBufferLength=DWORD(count*2);
        if(waveOutPrepareHeader(handle_,&h,sizeof(h))==MMSYSERR_NOERROR){
            if(waveOutWrite(handle_,&h,sizeof(h))!=MMSYSERR_NOERROR)
                waveOutUnprepareHeader(handle_,&h,sizeof(h));
        }
        next_=(next_+1)%headers_.size();
    }
};
class Pad {
    HMODULE dll_{};
    GetState get_{};
    bool connected_=false;
    uint16_t buttons_=0,previous_=0;
    SHORT lx_=0,ly_=0;
    static uint16_t bit_for(int b){
        static constexpr uint16_t m[15]={
            XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_Y,
            XINPUT_GAMEPAD_BACK,0,XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_LEFT_THUMB,
            XINPUT_GAMEPAD_RIGHT_THUMB,XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,
            XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT};
        return b>=0&&b<15?m[b]:0;
    }
public:
    Pad(){
        for(const wchar_t* name:{L"xinput1_4.dll",L"xinput1_3.dll",L"xinput9_1_0.dll"}){
            dll_=LoadLibraryW(name);
            if(dll_){get_=reinterpret_cast<GetState>(GetProcAddress(dll_,"XInputGetState"));if(get_)break;FreeLibrary(dll_);dll_=nullptr;}
        }
    }
    ~Pad(){if(dll_)FreeLibrary(dll_);}
    bool connected()const{return connected_;}
    void poll(){
        previous_=buttons_;
        XINPUT_STATE state{};
        connected_=get_ && get_(0,&state)==ERROR_SUCCESS;
        buttons_=connected_?state.Gamepad.wButtons:0;
        lx_=connected_?state.Gamepad.sThumbLX:0;
        ly_=connected_?state.Gamepad.sThumbLY:0;
    }
    bool pressed(int n)const{
        const bool digital=(buttons_&bit_for(n))!=0;
        return connected_&&(digital||(n==14&&lx_>15000)||(n==13&&lx_<-15000)||
            (n==11&&ly_>15000)||(n==12&&ly_<-15000));
    }
    int newly_pressed()const{
        if(!connected_)return -1;
        for(int i=0;i<15;++i)if((buttons_&bit_for(i))&&!(previous_&bit_for(i)))return i;
        return -1;
    }
};
std::wstring key_label(UINT v){
    if(v==VK_LEFT)return L"Left";if(v==VK_RIGHT)return L"Right";
    if(v==VK_UP)return L"Up";if(v==VK_DOWN)return L"Down";
    if(v==VK_RETURN)return L"Enter";if(v==VK_BACK)return L"Backspace";
    if(v==VK_ESCAPE)return L"Escape";if(!v)return L"Unassigned";
    wchar_t s[32]{};
    UINT scan=MapVirtualKeyW(v,MAPVK_VK_TO_VSC)<<16;
    if(GetKeyNameTextW(LONG(scan),s,32)>0)return s;
    return L"VK "+std::to_wstring(v);
}
std::wstring pad_label(int n){
    static const wchar_t* names[]={L"A",L"B",L"X",L"Y",L"Back",L"Guide",L"Start",
        L"L-Stick",L"R-Stick",L"LB",L"RB",L"DPad Up",L"DPad Down",L"DPad Left",L"DPad Right"};
    return n>=0&&n<15?names[n]:L"Unassigned";
}
struct Controls {
    std::array<UINT,8> keys{};
    std::array<int,8> pads{};
    Controls(){std::copy_n(kDefaultKeys,8,keys.begin());std::copy_n(kDefaultPads,8,pads.begin());}
    fs::path path()const{return config_dir()/L"controls.cfg";}
    void load(){
        std::ifstream f(path());
        std::string sig;
        if(!(f>>sig)||sig!="CipherGB_controls_win_v1")return;
        Controls other;
        for(int i=0;i<8;++i){
            unsigned k;int p;
            if(!(f>>k>>p)||k>255||p< -1||p>14)return;
            other.keys[i]=k;other.pads[i]=p;
        }
        *this=other;
    }
    bool save()const{
        std::error_code ec;fs::create_directories(config_dir(),ec);if(ec)return false;
        std::ofstream f(path(),std::ios::trunc);if(!f)return false;
        f<<"CipherGB_controls_win_v1\n";
        for(int i=0;i<8;++i)f<<keys[i]<<' '<<pads[i]<<'\n';
        return bool(f);
    }
};
class App {
    HINSTANCE instance_{};
    HWND main_{},config_{};
    HMENU menu_{},boot_menu_{},palettes_{};
    const Api* api_{};
    CipherCore* core_{};
    cipher::RomFile rom_{};
    std::string rom_path_,title_,status_="Ready - File > Open GB/GBC ROM";
    bool boot_gb_in_gbc_=false, running_=true, config_open_=false;
    unsigned palette_=0;
    Controls controls_{},editing_{};
    Pad pad_{};
    WaveAudio audio_{};
    int capture_row_=-1,capture_device_=-1;
    std::set<UINT> keys_down_;
    Clock::time_point next_frame_=Clock::now(),speed_epoch_=Clock::now();
    unsigned frames_=0;double fps_=0;
    std::array<HWND,16> bind_buttons_{};
    HWND info_label_{};
    static LRESULT CALLBACK dispatch(HWND h,UINT m,WPARAM w,LPARAM l) {
        App* a=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(m==WM_NCCREATE){
            a=static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(a));
        }
        if(a)return a->message(h,m,w,l);
        return DefWindowProcW(h,m,w,l);
    }
    LRESULT message(HWND h,UINT m,WPARAM w,LPARAM l);
    void setup_menu();
    void paint(HDC dc);
    void open_file(const std::string& direct="");
    bool create_core(const std::vector<uint8_t>& bytes,const std::string& path);
    void reset();
    void save_battery();
    void load_battery(const Api* a,CipherCore* c,const std::string& path);
    void load_options();
    bool save_options();
    void open_controls();
    void close_controls();
    void update_controls();
    void command(UINT id);
    void pace_reset(){
        next_frame_=speed_epoch_=Clock::now();frames_=0;fps_=0;
    }
    void audio_drain(){
        if(!core_)return;
        int16_t pcm[1024];
        size_t n=api_->audio_available(core_);
        while(n){
            const size_t got=api_->audio_read(core_,pcm,std::min(n,size_t(1024)));
            if(!got)break;
            audio_.push(pcm,got);n-=got;
        }
    }
public:
    int run(HINSTANCE instance,const std::string& initial);
    ~App(){save_battery();if(core_&&api_)api_->destroy(core_);}
};
void App::setup_menu(){
    menu_=CreateMenu();
    HMENU file=CreatePopupMenu(),config=CreatePopupMenu();
    palettes_=CreatePopupMenu();
    AppendMenuW(file,MF_STRING,ID_OPEN,L"Open GB/GBC ROM...\tCtrl+O");
    AppendMenuW(file,MF_STRING,ID_RESET,L"Reset\tCtrl+R");
    AppendMenuW(file,MF_SEPARATOR,0,nullptr);
    AppendMenuW(file,MF_STRING,ID_EXIT,L"Exit");
    AppendMenuW(config,MF_STRING,ID_CONTROLLER,L"Controller...");
    AppendMenuW(config,MF_STRING,ID_BOOT_CGB,L"Boot GB ROM in GBC");
    for(UINT i=0;i<cipher::gbc_palette::presets.size();++i)
        AppendMenuW(palettes_,MF_STRING,ID_PALETTE+i,wide(cipher::gbc_palette::presets[i].label).c_str());
    AppendMenuW(config,MF_POPUP,reinterpret_cast<UINT_PTR>(palettes_),L"GBC Palette");
    AppendMenuW(menu_,MF_POPUP,reinterpret_cast<UINT_PTR>(file),L"File");
    AppendMenuW(menu_,MF_POPUP,reinterpret_cast<UINT_PTR>(config),L"Config");
    boot_menu_=config;
    SetMenu(main_,menu_);
    CheckMenuItem(config,ID_BOOT_CGB,MF_BYCOMMAND|(boot_gb_in_gbc_?MF_CHECKED:MF_UNCHECKED));
    CheckMenuItem(palettes_,ID_PALETTE+palette_,MF_BYCOMMAND|MF_CHECKED);
    EnableMenuItem(config,2,MF_BYPOSITION|(boot_gb_in_gbc_?MF_ENABLED:MF_GRAYED));
}
void App::load_options(){
    std::ifstream f(config_dir()/L"options.cfg");std::string v;int boot=0,idx=0;
    if(f>>v>>boot>>idx && v=="CipherGB_GBC_options_v2"){
        boot_gb_in_gbc_=boot!=0;palette_=cipher::gbc_palette::sanitize(idx);
    }
}
bool App::save_options(){
    std::error_code ec;fs::create_directories(config_dir(),ec);if(ec)return false;
    std::ofstream f(config_dir()/L"options.cfg",std::ios::trunc);
    f<<"CipherGB_GBC_options_v2\n"<<int(boot_gb_in_gbc_)<<"\n"<<palette_<<"\n";
    return bool(f);
}
void App::save_battery(){
    if(!api_||!core_||rom_path_.empty())return;
    size_t n=api_->battery_size(core_);if(!n||n>1024*1024)return;
    std::vector<uint8_t> b(n);
    if(api_->battery_export(core_,b.data(),n)!=0)return;
    fs::path dest=fs::u8path(rom_path_);dest+=L".sav";
    if(!atomic_save(dest,b.data(),b.size()))return;
    CipherRomInfo info{};
    if(api_->info(core_,&info)==0&&(info.cartridge_type==0x0f||info.cartridge_type==0x10)){
        uint8_t rtc[12]={'C','G','T','S'};
        auto now=std::time(nullptr);const uint64_t sec=now>0?uint64_t(now):0;
        for(unsigned i=0;i<8;++i)rtc[i+4]=uint8_t(sec>>(i*8));
        fs::path p=fs::u8path(rom_path_);p+=L".rtc";
        atomic_save(p,rtc,sizeof(rtc));
    }
}
void App::load_battery(const Api* a,CipherCore* c,const std::string& path){
    const size_t n=a->battery_size(c);if(!n||n>1024*1024)return;
    fs::path p=fs::u8path(path);p+=L".sav";
    std::vector<uint8_t> b;
    if(!read_bytes(p,b,n))return;
    if(b.size()!=n && !(n>=16&&b.size()==n-16))return;
    if(a->battery_import(c,b.data(),b.size())!=0)return;
    CipherRomInfo info{};
    if(a->info(c,&info)==0&&(info.cartridge_type==0x0f||info.cartridge_type==0x10)){
        p=fs::u8path(path);p+=L".rtc";
        std::vector<uint8_t> rtc;
        if(read_bytes(p,rtc,12)&&rtc.size()==12&&
           rtc[0]=='C'&&rtc[1]=='G'&&rtc[2]=='T'&&rtc[3]=='S'){
            uint64_t sec=0;for(unsigned i=0;i<8;++i)sec|=uint64_t(rtc[i+4])<<(i*8);
            a->rtc_catch_up(c,sec);
        }
    }
}
bool App::create_core(const std::vector<uint8_t>& bytes,const std::string& path){
    if(bytes.size()<0x150){status_="Invalid cartridge header";return false;}
    const bool cgb_cart=(bytes[0x143]&0x80)!=0;
    const Api* a=(cgb_cart||boot_gb_in_gbc_)?&gbc:&gb;
    CipherCore* c=a->create();
    if(!c){status_="Unable to allocate core";return false;}
    const char* env=std::getenv(a==&gb?"CIPHERGB_DMG_BOOT_ROM":"CIPHERGBC_BOOT_ROM");
    if(env&&*env){
        std::vector<uint8_t> boot;
        if(!read_bytes(fs::u8path(env),boot,2304)||
           (boot.size()!=256 && !(a==&gbc&&(boot.size()==2048||boot.size()==2304)))||
           a->boot(c,boot.data(),boot.size())!=0){
            a->destroy(c);status_="Invalid or unreadable user boot ROM";return false;
        }
    }
    int result=a->load(c,bytes.data(),bytes.size());
    if(result){a->destroy(c);status_=std::string(a->model)+" cartridge error "+std::to_string(result);return false;}
    if(a==&gbc&&!cgb_cart && ciphergbc_select_dmg_palette(c,palette_)!=0){
        a->destroy(c);status_="Failed to set CGB compatibility palette";return false;
    }
    CipherRomInfo info{};a->info(c,&info);
    save_battery();
    load_battery(a,c,path);
    audio_.clear();
    if(api_&&core_)api_->destroy(core_);
    api_=a;core_=c;rom_path_=path;title_=info.title;
    status_=std::string(a->model)+" | "+title_;
    pace_reset();
    return true;
}
void App::open_file(const std::string& direct){
    std::string path=direct;
    if(path.empty()){
        wchar_t chosen[32768]{};
        OPENFILENAMEW ofn{};ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=main_;
        ofn.lpstrFile=chosen;ofn.nMaxFile=32768;
        ofn.lpstrFilter=L"Game Boy ROMs (*.gb;*.gbc;*.zip)\0*.gb;*.gbc;*.zip\0All files (*.*)\0*.*\0\0";
        ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_EXPLORER;
        if(!GetOpenFileNameW(&ofn))return;
        path=utf8(chosen);
    }
    cipher::RomFile loaded;std::string error;
    if(!cipher::read_rom_file(path,loaded,error)){status_=error;InvalidateRect(main_,nullptr,FALSE);return;}
    if(create_core(loaded.bytes,path)){
        rom_=std::move(loaded);
        if(!rom_.archive_entry.empty())status_+=" [ZIP: "+rom_.archive_entry+"]";
    }
    InvalidateRect(main_,nullptr,FALSE);
}
void App::reset(){
    if(!core_){status_="No ROM loaded";return;}
    const bool cgb_cart=rom_.bytes.size()>0x143 && (rom_.bytes[0x143]&0x80);
    const Api* chosen=(cgb_cart||boot_gb_in_gbc_)?&gbc:&gb;
    if(chosen!=api_){create_core(rom_.bytes,rom_path_);}
    else{
        audio_.clear();api_->reset(core_);
        if(api_==&gbc&&!cgb_cart)ciphergbc_select_dmg_palette(core_,palette_);
        status_=std::string(api_->model)+" reset: "+title_;pace_reset();
    }
}
void App::paint(HDC dc){
    RECT rc{};GetClientRect(main_,&rc);
    const int w=std::max(1,int(rc.right)),h=std::max(1,int(rc.bottom));
    RECT game{0,0,w,std::max(1,h-28)};
    HBRUSH black=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));FillRect(dc,&game,black);
    if(api_&&core_){
        const uint32_t* fb=api_->image(core_);
        if(fb){
            BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth=160;bmi.bmiHeader.biHeight=-144;
            bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
            SetStretchBltMode(dc,COLORONCOLOR);
            StretchDIBits(dc,0,0,w,std::max(1,h-28),0,0,160,144,
                          fb,&bmi,DIB_RGB_COLORS,SRCCOPY);
        }
    }
    RECT strip{0,std::max(0,h-28),w,h};HBRUSH bg=CreateSolidBrush(RGB(28,28,28));
    FillRect(dc,&strip,bg);DeleteObject(bg);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(220,220,220));
    auto message=wide(status_);
    RECT status{10,h-24,w-10,h};
    DrawTextW(dc,message.c_str(),-1,&status,DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    if(api_&&core_&&fps_>0){
        wchar_t buffer[100]{};
        swprintf(buffer,100,L"Speed %.1f%% / %.1f FPS",fps_*100.0*70224.0/4194304.0,fps_);
        SetTextColor(dc,RGB(140,232,155));
        RECT speed{w-225,h-24,w-8,h};
        DrawTextW(dc,buffer,-1,&speed,DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
    }
}
void App::open_controls(){
    if(config_)return;
    audio_.clear();config_open_=true;editing_=controls_;
    capture_row_=-1;capture_device_=-1;keys_down_.clear();
    config_=CreateWindowExW(WS_EX_DLGMODALFRAME,kControlsClass,L"CipherGB_GBC - Controller",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU, CW_USEDEFAULT,CW_USEDEFAULT,740,515,main_,nullptr,instance_,this);
    if(!config_){config_open_=false;return;}
    CreateWindowW(L"STATIC",L"Click a binding, then press a key or controller button.",
        WS_CHILD|WS_VISIBLE,20,20,650,25,config_,nullptr,instance_,nullptr);
    info_label_=CreateWindowW(L"STATIC",L"",WS_CHILD|WS_VISIBLE,20,48,690,20,config_,nullptr,instance_,nullptr);
    CreateWindowW(L"STATIC",L"Keyboard",WS_CHILD|WS_VISIBLE,182,83,200,25,config_,nullptr,instance_,nullptr);
    CreateWindowW(L"STATIC",L"Gamepad",WS_CHILD|WS_VISIBLE,428,83,200,25,config_,nullptr,instance_,nullptr);
    for(int i=0;i<kButtonCount;++i){
        CreateWindowW(L"STATIC",kButtonNames[i],WS_CHILD|WS_VISIBLE,30,111+i*35,135,27,config_,nullptr,instance_,nullptr);
        bind_buttons_[i]=CreateWindowW(L"BUTTON",L"",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,
            175,108+i*35,190,29,config_,reinterpret_cast<HMENU>(UINT_PTR(ID_KEY_BASE+i)),instance_,nullptr);
        bind_buttons_[i+8]=CreateWindowW(L"BUTTON",L"",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,
            420,108+i*35,190,29,config_,reinterpret_cast<HMENU>(UINT_PTR(ID_PAD_BASE+i)),instance_,nullptr);
    }
    for(const auto& b:{std::pair<int,int>{ID_RESET_CONTROLS,100},{ID_SAVE_CONTROLS,295},{ID_CLOSE_CONTROLS,490}}){
        const wchar_t* label=b.first==ID_RESET_CONTROLS?L"Reset":b.first==ID_SAVE_CONTROLS?L"Save":L"Return";
        CreateWindowW(L"BUTTON",label,WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,
            b.second,422,130,35,config_,reinterpret_cast<HMENU>(UINT_PTR(b.first)),instance_,nullptr);
    }
    update_controls();ShowWindow(config_,SW_SHOW);UpdateWindow(config_);
}
void App::update_controls(){
    if(!config_)return;
    SetWindowTextW(info_label_,pad_.connected()?L"Gamepad active (keyboard fallback on disconnect)":
                         L"No XInput gamepad connected (keyboard active)");
    for(int i=0;i<8;++i){
        const auto k=(capture_row_==i&&capture_device_==0)?L"Press a key...":key_label(editing_.keys[i]);
        const auto p=(capture_row_==i&&capture_device_==1)?L"Press gamepad...":pad_label(editing_.pads[i]);
        SetWindowTextW(bind_buttons_[i],k.c_str());
        SetWindowTextW(bind_buttons_[i+8],p.c_str());
    }
}
void App::close_controls(){
    if(!config_)return;
    HWND closing=config_;config_=nullptr;config_open_=false;
    DestroyWindow(closing);capture_row_=-1;capture_device_=-1;
    keys_down_.clear();pace_reset();SetForegroundWindow(main_);InvalidateRect(main_,nullptr,FALSE);
}
void App::command(UINT id){
    if(id>=ID_KEY_BASE&&id<ID_KEY_BASE+8){
        capture_row_=int(id-ID_KEY_BASE);capture_device_=0;SetFocus(config_);update_controls();return;
    }
    if(id>=ID_PAD_BASE&&id<ID_PAD_BASE+8){
        capture_row_=int(id-ID_PAD_BASE);capture_device_=1;SetFocus(config_);update_controls();return;
    }
    if(id>=ID_PALETTE&&id<ID_PALETTE+cipher::gbc_palette::presets.size()){
        palette_=cipher::gbc_palette::sanitize(int(id-ID_PALETTE));
        for(UINT i=0;i<cipher::gbc_palette::presets.size();++i)
            CheckMenuItem(palettes_,ID_PALETTE+i,MF_BYCOMMAND|(i==palette_?MF_CHECKED:MF_UNCHECKED));
        if(core_&&api_==&gbc && !(rom_.bytes[0x143]&0x80))
            ciphergbc_select_dmg_palette(core_,palette_);
        save_options();status_="GBC palette: "+std::string(cipher::gbc_palette::presets[palette_].label);
        InvalidateRect(main_,nullptr,FALSE);return;
    }
    switch(id){
    case ID_OPEN:open_file();break;
    case ID_RESET:reset();break;
    case ID_EXIT:running_=false;break;
    case ID_CONTROLLER:open_controls();break;
    case ID_BOOT_CGB:
        boot_gb_in_gbc_=!boot_gb_in_gbc_;
        CheckMenuItem(boot_menu_,ID_BOOT_CGB,MF_BYCOMMAND|(boot_gb_in_gbc_?MF_CHECKED:MF_UNCHECKED));
        EnableMenuItem(boot_menu_,2,MF_BYPOSITION|(boot_gb_in_gbc_?MF_ENABLED:MF_GRAYED));
        save_options();
        status_=std::string("Boot GB ROM in GBC: ")+(boot_gb_in_gbc_?"ON":"OFF")+
                (core_?" - Reset to switch core":"");break;
    case ID_SAVE_CONTROLS:
        if(editing_.save()){controls_=editing_;close_controls();}
        else MessageBoxW(config_,L"Could not save controller bindings.",L"CipherGB_GBC",MB_ICONERROR);
        break;
    case ID_RESET_CONTROLS:editing_=Controls{};capture_row_=-1;update_controls();break;
    case ID_CLOSE_CONTROLS:close_controls();break;
    default:break;
    }
    if(main_)InvalidateRect(main_,nullptr,FALSE);
}
LRESULT App::message(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_COMMAND){command(LOWORD(w));return 0;}
    if(m==WM_CLOSE){
        if(h==config_)close_controls();else running_=false;
        return 0;
    }
    if(m==WM_PAINT){
        PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);
        if(h==main_)paint(dc);
        EndPaint(h,&ps);return 0;
    }
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_KEYDOWN||m==WM_SYSKEYDOWN){
        const UINT key=UINT(w);
        if(h==config_){
            if(capture_row_>=0&&capture_device_==0){
                if(key==VK_ESCAPE){capture_row_=-1;capture_device_=-1;}
                else{editing_.keys[capture_row_]=key;capture_row_=-1;capture_device_=-1;}
                update_controls();
            }else if(key==VK_ESCAPE)close_controls();
        }else if(h==main_&&!config_open_){
            if((GetKeyState(VK_CONTROL)&0x8000)!=0){
                if(key=='O')open_file();
                if(key=='R')reset();
            }else keys_down_.insert(key);
        }
        return 0;
    }
    if((m==WM_KEYUP||m==WM_SYSKEYUP)&&h==main_){keys_down_.erase(UINT(w));return 0;}
    if(m==WM_KILLFOCUS&&h==main_){keys_down_.clear();return 0;}
    if(m==WM_DESTROY&&h==main_){running_=false;return 0;}
    return DefWindowProcW(h,m,w,l);
}
int App::run(HINSTANCE instance,const std::string& initial){
    instance_=instance;load_options();controls_.load();editing_=controls_;
    WNDCLASSW wc{};wc.hInstance=instance_;wc.lpfnWndProc=dispatch;
    wc.lpszClassName=kAppClass;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    if(!RegisterClassW(&wc))return 1;
    wc.lpszClassName=kControlsClass;
    wc.hbrBackground=static_cast<HBRUSH>(GetStockObject(LTGRAY_BRUSH));
    if(!RegisterClassW(&wc))return 1;
    main_=CreateWindowExW(0,kAppClass,L"CipherGB_GBC",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,768,654,nullptr,nullptr,instance_,this);
    if(!main_)return 1;
    setup_menu();ShowWindow(main_,SW_SHOWNORMAL);UpdateWindow(main_);
    if(!initial.empty())open_file(initial);
    pace_reset();auto next_poll=Clock::now();
    while(running_){
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT){running_=false;break;}
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        if(!running_)break;
        auto now=Clock::now();
        if(now>=next_poll){
            pad_.poll();next_poll=now+std::chrono::milliseconds(4);
            if(config_open_){
                if(capture_row_>=0&&capture_device_==1){
                    int b=pad_.newly_pressed();
                    if(b>=0){editing_.pads[capture_row_]=b;capture_row_=-1;capture_device_=-1;}
                }
                update_controls();
            }else if(core_){
                uint8_t buttons=0;
                for(int i=0;i<8;++i){
                    bool p=pad_.connected()?pad_.pressed(controls_.pads[i]):
                        keys_down_.count(controls_.keys[i])!=0;
                    if(p)buttons|=uint8_t(1u<<i);
                }
                api_->buttons(core_,buttons);
            }
        }
        if(core_&&!config_open_&&now>=next_frame_){
            unsigned batch=0;
            do{api_->frame(core_);++frames_;next_frame_+=kFramePeriod;
               now=Clock::now();++batch;}
            while(now>=next_frame_&&batch<3);
            if(now>next_frame_+3*kFramePeriod)next_frame_=now+kFramePeriod;
            const double elapsed=std::chrono::duration<double>(now-speed_epoch_).count();
            if(elapsed>=1.0){fps_=double(frames_)/elapsed;frames_=0;speed_epoch_=now;}
            audio_drain();
            InvalidateRect(main_,nullptr,FALSE);
        }else if(!core_||config_open_){
            next_frame_=now;speed_epoch_=now;frames_=0;fps_=0;
        }
        auto remaining=next_frame_-Clock::now();
        if(remaining>std::chrono::milliseconds(2))Sleep(1);
        else if(remaining>Clock::duration::zero())std::this_thread::sleep_until(next_frame_);
        else Sleep(0);
    }
    if(config_)close_controls();
    save_battery();
    if(main_)DestroyWindow(main_);
    return 0;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    int argc=0;
    LPWSTR* args=CommandLineToArgvW(GetCommandLineW(),&argc);
    std::string initial=(args&&argc>1)?utf8(args[1]):std::string();
    if(args)LocalFree(args);
    App app;return app.run(instance,initial);
}
