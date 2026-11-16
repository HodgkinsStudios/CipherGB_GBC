// CipherGB — Created by Jacob Hodgkins
#include "AudioOutput.hpp"
#include <dlfcn.h>
#include <algorithm>
namespace cipher {
namespace {
struct AudioSpec {
 int freq; uint16_t format;uint8_t channels,silence;uint16_t samples,padding;
 uint32_t size;void(*callback)(void*,uint8_t*,int);void*userdata;
};
}
AudioOutput::AudioOutput(){
 lib_=dlopen("libSDL2-2.0.so.0",RTLD_NOW|RTLD_LOCAL);
 if(!lib_)lib_=dlopen("libSDL2.so",RTLD_NOW|RTLD_LOCAL);
 if(!lib_)return;
#define RESOLVE(field,name) field=reinterpret_cast<decltype(field)>(dlsym(lib_,name)); if(!field)return
 RESOLVE(init_,"SDL_InitSubSystem"); RESOLVE(quit_,"SDL_QuitSubSystem");
 RESOLVE(open_,"SDL_OpenAudioDevice"); RESOLVE(close_,"SDL_CloseAudioDevice");
 RESOLVE(pause_,"SDL_PauseAudioDevice"); RESOLVE(queue_,"SDL_QueueAudio");
 RESOLVE(queued_,"SDL_GetQueuedAudioSize"); RESOLVE(clear_,"SDL_ClearQueuedAudio");
#undef RESOLVE
 constexpr uint32_t SDL_INIT_AUDIO=0x10u;
 if(init_(SDL_INIT_AUDIO)!=0)return;
 subsystem_=true;
 AudioSpec want{};want.freq=32768;want.channels=1;want.format=0x8010;want.samples=1024;
 AudioSpec got{};
 device_=open_(nullptr,0,&want,&got,0);
 if(device_!=0)pause_(device_,0);
}
AudioOutput::~AudioOutput(){
 if(device_&&close_)close_(device_);
 if(subsystem_&&quit_)quit_(0x10u);
 if(lib_)dlclose(lib_);
}
void AudioOutput::push(const int16_t* data,size_t n){
 if(!device_||!data||!n)return;
 // Cap playback latency at ~250ms when the window loses scheduling time.
 if(queued_(device_)>32768u/2u){clear_(device_);}
 queue_(device_,data,uint32_t(std::min<size_t>(n,8192)*sizeof(int16_t)));
}
void AudioOutput::clear(){if(device_)clear_(device_);}
}
