// Adapted from CipherSMS DesktopUi.hpp (CipherNES UI, MIT, Jacob Hodgkins 2026).
#pragma once
#include <X11/Xlib.h>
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

inline int textWidth(const std::string& text, int scale = 2) { return static_cast<int>(text.size()) * 6 * scale; }


struct Rect {int x,y,w,h; bool contains(int a,int b)const{return a>=x&&a<x+w&&b>=y&&b<y+h;}};
struct Painter {
 Display* d; Drawable target; GC gc;
 void fill(Rect r,unsigned long color){if(r.w<=0||r.h<=0)return;XSetForeground(d,gc,color);XFillRectangle(d,target,gc,r.x,r.y,r.w,r.h);}
 void panel(Rect r,unsigned long color=0x0c1420,unsigned long edge=0x4e8bc4){if(r.w<=0||r.h<=0)return;fill(r,color);XSetForeground(d,gc,edge);XDrawRectangle(d,target,gc,r.x,r.y,r.w-1,r.h-1);}
 void text(int x,int y,std::string t,int scale=2,unsigned long color=0xe8eff5,int maxW=0){
   if(maxW>0&&textWidth(t,scale)>maxW)t.resize(std::max(0,maxW/(6*scale)));
   // Batch rectangles, rather than issuing an X11 request per font pixel.
   std::vector<XRectangle> rs;rs.reserve(t.size()*20);
   for(char c:t){auto p=glyph(c);for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(p[row]&(1u<<(4-col)))rs.push_back({short(x+col*scale),short(y+row*scale),(unsigned short)scale,(unsigned short)scale});x+=6*scale;}
   XSetForeground(d,gc,color);if(!rs.empty())XFillRectangles(d,target,gc,rs.data(),int(rs.size()));
 }
 void button(Rect r,const std::string& t,bool hot=false){panel(r,hot?0x2d6696:0x1c3a56,hot?0xaadcff:0x609eff);int sc=r.w>=textWidth(t,2)+16?2:1;text(r.x+std::max(6,(r.w-textWidth(t,sc))/2),r.y+(r.h-7*sc)/2,t,sc,0xeef4fa,std::max(1,r.w-12));}
};
}
