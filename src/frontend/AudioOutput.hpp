// CipherGB — Created by Jacob Hodgkins
#pragma once
#include <cstddef>
#include <cstdint>
namespace cipher {
class AudioOutput {
public:
 AudioOutput(); ~AudioOutput();
 AudioOutput(const AudioOutput&)=delete;
 AudioOutput& operator=(const AudioOutput&)=delete;
 bool ready()const{return device_!=0;}
 void push(const int16_t* data,size_t samples);
 void clear();
 // Host-only queue state; exposed for deterministic integration checks.
 bool primed()const{return primed_;}
 size_t queued_samples()const{return device_?queued_(device_)/sizeof(int16_t):0;}
private:
 void* lib_=nullptr;
 uint32_t device_=0;
 bool subsystem_=false;
 bool primed_=false;
 uint32_t prefill_bytes_=4096;
 int (*init_)(uint32_t)=nullptr;
 void (*quit_)(uint32_t)=nullptr;
 uint32_t (*open_)(const char*,int,const void*,void*,int)=nullptr;
 void (*close_)(uint32_t)=nullptr;
 void (*pause_)(uint32_t,int)=nullptr;
 int (*queue_)(uint32_t,const void*,uint32_t)=nullptr;
 uint32_t (*queued_)(uint32_t)=nullptr;
 void (*clear_)(uint32_t)=nullptr;
};
}
