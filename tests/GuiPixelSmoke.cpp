// CipherGB — Created by Jacob Hodgkins
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <string>
#include <iostream>
#include <thread>
#include <chrono>
Window search(Display*d,Window w){
 Window root=0,parent=0,*kids=nullptr;unsigned count=0;
 if(!XQueryTree(d,w,&root,&parent,&kids,&count))return 0;
 Window found=0;
 for(unsigned i=0;i<count&&!found;i++){
  char* name=nullptr;
  if(XFetchName(d,kids[i],&name)&&name){if(std::string(name).find("CipherGB_GBC")!=std::string::npos)found=kids[i];XFree(name);}
  if(!found)found=search(d,kids[i]);
 }
 if(kids)XFree(kids);
 return found;
}
int main(){
 Display*d=XOpenDisplay(nullptr);if(!d)return 1;
 Window w=0;for(int i=0;i<40&&!w;i++){w=search(d,DefaultRootWindow(d));std::this_thread::sleep_for(std::chrono::milliseconds(50));}
 if(!w){std::cerr<<"Window absent\n";return 2;}
 std::this_thread::sleep_for(std::chrono::milliseconds(500));
 XImage* img=XGetImage(d,w,375,300,1,1,AllPlanes,ZPixmap);
 if(!img){std::cerr<<"XGetImage failed\n";return 3;}
 unsigned long pixel=XGetPixel(img,0,0);XDestroyImage(img);
 XCloseDisplay(d);
 if((pixel&0xffffff)==0){std::cerr<<"Framebuffer remained black\n";return 4;}
 std::cout<<"CP02 frontend framebuffer smoke: PASS pixel=0x"<<std::hex<<pixel<<"\n";
}
