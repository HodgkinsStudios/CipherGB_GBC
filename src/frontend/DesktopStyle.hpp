// Adapted from CipherSMS DesktopUi.hpp (CipherNES UI, MIT, Jacob Hodgkins 2026).
#pragma once
#include <X11/Xlib.h>
#include <dlfcn.h>
#include <cstdlib>
#include <cmath>
#include <map>
#include <utility>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>
namespace cipher::desktop {
const uint8_t FONT_DIGITS[10][7] = {
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},
    {31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}
};
const uint8_t FONT_LETTERS[26][7] = {
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
};

inline const uint8_t* glyph(char c) {
    static const uint8_t blank[7] = {0,0,0,0,0,0,0};
    static const uint8_t dash[7] = {0,0,0,31,0,0,0};
    static const uint8_t colon[7] = {0,4,4,0,4,4,0};
    static const uint8_t dot[7] = {0,0,0,0,0,4,4};
    static const uint8_t slash[7] = {1,2,2,4,8,8,16};
    static const uint8_t lt[7] = {2,4,8,16,8,4,2};
    static const uint8_t gt[7] = {8,4,2,1,2,4,8};
    static const uint8_t plus[7] = {0,4,4,31,4,4,0};
    static const uint8_t bang[7] = {4,4,4,4,4,0,4};
    static const uint8_t question[7] = {14,17,1,2,4,0,4};
    static const uint8_t lparen[7] = {2,4,8,8,8,4,2};
    static const uint8_t rparen[7] = {8,4,2,2,2,4,8};
    static const uint8_t equals[7] = {0,0,31,0,31,0,0};
    static const uint8_t percent[7] = {17,2,4,8,17,0,0};
    static const uint8_t underscore[7] = {0,0,0,0,0,0,31};
    static const uint8_t quote[7] = {4,4,0,0,0,0,0};
    static const uint8_t lbracket[7] = {14,8,8,8,8,8,14};
    static const uint8_t rbracket[7] = {14,2,2,2,2,2,14};
    static const uint8_t comma[7] = {0,0,0,0,0,4,8};
    c = char(std::toupper(static_cast<unsigned char>(c)));
    if (c >= 'A' && c <= 'Z') return FONT_LETTERS[c - 'A'];
    if (c >= '0' && c <= '9') return FONT_DIGITS[c - '0'];
    switch (c) { case '-': return dash; case ':': return colon; case '.': return dot; case '/': return slash;
        case '<': return lt; case '>': return gt; case '+': return plus; case '!': return bang; case '?': return question;
        case '(': return lparen; case ')': return rparen; case '=': return equals; case '%': return percent;
        case '_': return underscore; case '\'': return quote; case '[': return lbracket; case ']': return rbracket; case ',': return comma; }
    return blank;
}

// Semantic palette follows CipherNES v1.3. Optional Cairo Xlib text; no new link dependency.
struct Theme { unsigned long surface,panel,field,border,text,secondary,disabled,accent,selected,hover; };
inline const Theme light{0xf5f5f5,0xffffff,0xfafafa,0xd1d3d6,0x252525,0x555a60,0x73767a,0x356cad,0xdce8f5,0xe9edf2};
inline const Theme dark{0x202020,0x292929,0x232323,0x414141,0xeeeeee,0xb2b7bd,0x91969b,0x7ca9de,0x314458,0x343434};
inline int appearance=0;
inline bool systemDark(){
 for(auto name:{"GTK_THEME","QT_STYLE_OVERRIDE","COLOR_SCHEME"})if(const char* v=std::getenv(name);v&&*v){std::string s(v);std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return char(std::tolower(c));});return s.find("dark")!=std::string::npos;}
 void* gio=dlopen("libgio-2.0.so.0",RTLD_LAZY|RTLD_LOCAL);if(!gio)return false;
 auto def=reinterpret_cast<void*(*)()>(dlsym(gio,"g_settings_schema_source_get_default"));auto lookup=reinterpret_cast<void*(*)(void*,const char*,int)>(dlsym(gio,"g_settings_schema_source_lookup"));auto has=reinterpret_cast<int(*)(void*,const char*)>(dlsym(gio,"g_settings_schema_has_key"));auto make=reinterpret_cast<void*(*)(void*,void*,const char*)>(dlsym(gio,"g_settings_new_full"));auto read=reinterpret_cast<char*(*)(void*,const char*)>(dlsym(gio,"g_settings_get_string"));auto unref=reinterpret_cast<void(*)(void*)>(dlsym(gio,"g_object_unref"));auto freev=reinterpret_cast<void(*)(void*)>(dlsym(gio,"g_free"));auto release=reinterpret_cast<void(*)(void*)>(dlsym(gio,"g_settings_schema_unref"));
 bool result=false;if(def&&lookup&&has&&make&&read&&unref&&freev&&release)if(auto src=def())if(auto schema=lookup(src,"org.gnome.desktop.interface",1)){if(has(schema,"color-scheme"))if(auto settings=make(schema,nullptr,nullptr)){if(auto v=read(settings,"color-scheme")){result=std::string(v)=="prefer-dark";freev(v);}unref(settings);}release(schema);}return result;
}
inline const Theme& theme(){static const bool system=systemDark();return appearance==2||(appearance==0&&system)?dark:light;}
inline int fontSize(int s){return s<=1?11:s==2?14:s==3?21:28;}
struct Cairo {
 struct Extents{double xb,yb,w,h,xa,ya;};
 void* lib=nullptr;void* (*xsurface)(Display*,Drawable,Visual*,int,int)=nullptr;void* (*image)(int,int,int)=nullptr;void* (*create)(void*)=nullptr;void (*destroy)(void*)=nullptr;void (*sdestroy)(void*)=nullptr;void (*flush)(void*)=nullptr;void (*dirty)(void*)=nullptr;void (*font)(void*,const char*,int,int)=nullptr;void (*size)(void*,double)=nullptr;void (*extents)(void*,const char*,Extents*)=nullptr;void (*rgb)(void*,double,double,double)=nullptr;void (*move)(void*,double,double)=nullptr;void (*show)(void*,const char*)=nullptr;int (*status)(void*)=nullptr;
 void* measureSurface=nullptr;void* measure=nullptr;std::map<std::pair<std::string,int>,int> widths;
 Cairo(){if(std::getenv("CIPHERGB_NO_CAIRO"))return;lib=dlopen("libcairo.so.2",RTLD_LAZY|RTLD_LOCAL);if(!lib)return;
#define CGB_LOAD(m,n) m=reinterpret_cast<decltype(m)>(dlsym(lib,n));if(!m){dlclose(lib);lib=nullptr;return;}
 CGB_LOAD(xsurface,"cairo_xlib_surface_create");CGB_LOAD(image,"cairo_image_surface_create");CGB_LOAD(create,"cairo_create");CGB_LOAD(destroy,"cairo_destroy");CGB_LOAD(sdestroy,"cairo_surface_destroy");CGB_LOAD(flush,"cairo_surface_flush");CGB_LOAD(dirty,"cairo_surface_mark_dirty");CGB_LOAD(font,"cairo_select_font_face");CGB_LOAD(size,"cairo_set_font_size");CGB_LOAD(extents,"cairo_text_extents");CGB_LOAD(rgb,"cairo_set_source_rgb");CGB_LOAD(move,"cairo_move_to");CGB_LOAD(show,"cairo_show_text");CGB_LOAD(status,"cairo_status");
#undef CGB_LOAD
 measureSurface=image(0,1,1);measure=create(measureSurface);}
 ~Cairo(){if(lib){destroy(measure);sdestroy(measureSurface);dlclose(lib);}}
 void setFont(void* cr,int s){font(cr,"sans-serif",0,s>=3?1:0);size(cr,fontSize(s));}
 int width(const std::string& t,int s){if(!lib)return int(t.size())*6*s;auto k=std::make_pair(t,s);auto it=widths.find(k);if(it!=widths.end())return it->second;setFont(measure,s);Extents e{};extents(measure,t.c_str(),&e);int w=std::max(0,int(std::ceil(std::max(e.xa,e.xb+e.w))));if(widths.size()>=512)widths.clear();widths.emplace(std::move(k),w);return w;}
};
inline Cairo& cairo(){static Cairo c;return c;}
inline std::string safeText(std::string t){for(char& c:t)if(static_cast<unsigned char>(c)>=128||static_cast<unsigned char>(c)<32)c='?';return t;}
inline int textWidth(const std::string& text,int scale=2){return cairo().width(safeText(text),scale);}
struct Rect {int x,y,w,h; bool contains(int a,int b)const{return a>=x&&a<x+w&&b>=y&&b<y+h;}};
struct Painter {
 Display* d;Drawable target;GC gc;void* surface=nullptr;void* cr=nullptr;
 Painter(Display* display,Drawable drawable,GC context,int w,int h):d(display),target(drawable),gc(context){auto& c=cairo();if(c.lib){surface=c.xsurface(d,target,DefaultVisual(d,DefaultScreen(d)),w,h);cr=c.create(surface);}}
 ~Painter(){if(cr){auto& c=cairo();c.destroy(cr);c.sdestroy(surface);}}
 void fill(Rect r,unsigned long color){if(r.w<=0||r.h<=0)return;XSetForeground(d,gc,color);XFillRectangle(d,target,gc,r.x,r.y,r.w,r.h);}
 void panel(Rect r,unsigned long color,unsigned long edge){if(r.w<=0||r.h<=0)return;fill(r,color);XSetForeground(d,gc,edge);XDrawRectangle(d,target,gc,r.x,r.y,r.w-1,r.h-1);}
 void panel(Rect r){panel(r,theme().panel,theme().border);}
 void text(int x,int y,std::string t,int scale=2,unsigned long color=0xffffffff,int maxW=0){
  if(color==0xffffffff)color=theme().text;
  t=safeText(std::move(t));while(maxW>0&&!t.empty()&&textWidth(t,scale)>maxW)t.pop_back();if(t.empty())return;
  auto& c=cairo();if(cr){c.dirty(surface);c.setFont(cr,scale);c.rgb(cr,((color>>16)&255)/255.,((color>>8)&255)/255.,(color&255)/255.);c.move(cr,x,y+fontSize(scale));c.show(cr,t.c_str());c.flush(surface);return;}
  std::vector<XRectangle> rs;for(char ch:t){auto p=glyph(ch);for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(p[row]&(1u<<(4-col)))rs.push_back({short(x+col*scale),short(y+row*scale),(unsigned short)scale,(unsigned short)scale});x+=6*scale;}XSetForeground(d,gc,color);if(!rs.empty())XFillRectangles(d,target,gc,rs.data(),int(rs.size()));
 }
 void button(Rect r,const std::string& t,bool hot=false,bool on=true,bool selected=false){const auto& a=theme();panel(r,selected?a.selected:hot&&on?a.hover:a.field,selected?a.accent:a.border);int sc=r.w>=textWidth(t,2)+12?2:1;text(r.x+std::max(5,(r.w-textWidth(t,sc))/2),r.y+std::max(0,(r.h-fontSize(sc)-3)/2),t,sc,on?a.text:a.disabled,std::max(1,r.w-10));}
};
}
