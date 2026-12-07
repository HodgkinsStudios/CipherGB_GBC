// Verify the Config toggle only changes GB -> GBC on Reset, then reverts.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <chrono>
#include <thread>
#include <iostream>
#include <string>
Window find(Display* d,Window parent){
 Window root=0,above=0,*children=nullptr;unsigned n=0;
 if(!XQueryTree(d,parent,&root,&above,&children,&n))return 0;
 Window found=0;
 for(unsigned i=0;i<n&&!found;++i){
  char* name=nullptr;
  if(XFetchName(d,children[i],&name)&&name){
   if(std::string(name).find("CipherGB_GBC")!=std::string::npos)found=children[i];
   XFree(name);
  }
  if(!found)found=find(d,children[i]);
 }
 if(children)XFree(children);
 return found;
}
void click(Display* d,Window w,int x,int y){
 XEvent e{};e.xbutton.type=ButtonPress;e.xbutton.display=d;e.xbutton.window=w;
 e.xbutton.root=DefaultRootWindow(d);e.xbutton.button=Button1;
 e.xbutton.same_screen=True;e.xbutton.x=x;e.xbutton.y=y;
 XSendEvent(d,w,False,ButtonPressMask,&e);XFlush(d);
 std::this_thread::sleep_for(std::chrono::milliseconds(120));
}
unsigned long pixel(Display* d,Window w){
 std::this_thread::sleep_for(std::chrono::milliseconds(350));
 XImage* im=XGetImage(d,w,375,300,1,1,AllPlanes,ZPixmap);
 if(!im)return 0;
 auto color=XGetPixel(im,0,0);XDestroyImage(im);return color&0xffffff;
}
int main(){
 Display* d=XOpenDisplay(nullptr);if(!d)return 1;
 Window w=0;for(int i=0;i<70&&!w;++i){w=find(d,DefaultRootWindow(d));std::this_thread::sleep_for(std::chrono::milliseconds(50));}
 if(!w)return 2;
 unsigned long gb=pixel(d,w);
 click(d,w,340,20);click(d,w,340,89); // Config checkbox
 unsigned long unchanged=pixel(d,w);
 if(unchanged!=gb){std::cerr<<"Changed core before reset!\n";return 3;}
 click(d,w,22,20);click(d,w,25,87); // File / Reset
 unsigned long gbc=pixel(d,w);
 if(gbc==gb){std::cerr<<"Reset did not switch core (pixel="<<std::hex<<gb<<")\n";return 4;}
 click(d,w,340,20);click(d,w,340,89);
 click(d,w,22,20);click(d,w,25,87);
 unsigned long gb2=pixel(d,w);
 if(gb2!=gb){std::cerr<<"Reset did not switch back ("<<std::hex<<gb2<<" != "<<gb<<")\n";return 5;}
 click(d,w,22,20);click(d,w,25,182); // Exit
 std::cout<<"GB -> GBC -> GB core switching GUI PASS ("<<std::hex<<gb<<" -> "<<gbc<<" -> "<<gb2<<")\n";
 XCloseDisplay(d);
}
