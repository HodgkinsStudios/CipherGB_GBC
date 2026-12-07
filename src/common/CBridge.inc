// Intentionally included from each standalone library with distinct symbol prefixes.
#include "CoreState.hpp"
#include <new>
#include <memory>
struct CipherCore { cipher::Machine machine; };
#define CIPHER_JOIN2(a,b) a##b
#define CIPHER_JOIN(a,b) CIPHER_JOIN2(a,b)
#define API(name) CIPHER_JOIN(CIPHER_PREFIX, name)
extern "C" {
void API(_set_audio_mask)(CipherCore* p,uint8_t mask){if(p)p->machine.set_audio_mask(mask);}
CipherCore* API(_clone)(const CipherCore* p){if(!p)return nullptr;try{return new CipherCore(*p);}catch(...){return nullptr;}}
uint32_t API(_audio_sample_rate)(void) {return cipher::Machine::audio_rate();}
size_t API(_audio_available)(const CipherCore* p) {return p?p->machine.audio_available():0;}
size_t API(_audio_read)(CipherCore* p,int16_t* out,size_t count) {return p?p->machine.audio_read(out,count):0;}
void API(_rtc_catch_up_since)(CipherCore* p,uint64_t saved_at){if(p)p->machine.rtc_catch_up_since(saved_at);}
void API(_set_rtc_unix_time)(CipherCore* p,uint64_t seconds){if(p)p->machine.set_rtc_unix_time(seconds);}
size_t API(_battery_size)(const CipherCore* p) {return p?p->machine.battery_size():0;}
int API(_export_battery)(const CipherCore* p,uint8_t* out,size_t n) {return p&&p->machine.battery_export(out,n)?0:-1;}
int API(_import_battery)(CipherCore* p,const uint8_t* bytes,size_t n) {return p&&p->machine.battery_import(bytes,n)?0:-1;}
int API(_infrared_led)(const CipherCore* p){return p?p->machine.infrared_led():0;}
void API(_infrared_set_input)(CipherCore* p,int light){if(p)p->machine.infrared_set_input(light);}
int API(_rumble_active)(const CipherCore* p){return p?p->machine.rumble_active():0;}
int API(_serial_data_out)(const CipherCore* p){return p?p->machine.serial_data_out():1;}
void API(_serial_set_input)(CipherCore* p,int high){if(p)p->machine.serial_set_input(high);}
int API(_serial_external_edge)(CipherCore* p,int incoming){return p?p->machine.serial_external_edge(incoming):0;}
uint32_t API(_api_version)(void) { return CIPHER_API_VERSION; }
CipherCore* API(_create)(void) { return new(std::nothrow) CipherCore(); }
void API(_destroy)(CipherCore* p) { delete p; }
int API(_load_rom)(CipherCore* p, const uint8_t* d, size_t n) { return p ? p->machine.load(d, n) : -1; }
int API(_set_boot_rom)(CipherCore* p,const uint8_t* data,size_t n){return p?p->machine.configure_boot_rom(data,n):-1;}
void API(_reset)(CipherCore* p) { if(p) p->machine.reset(); }
void API(_set_buttons)(CipherCore* p, uint8_t m) { if(p) p->machine.set_buttons(m); }
void API(_run_frame)(CipherCore* p) { if(p) p->machine.run_frame(); }
const uint32_t* API(_framebuffer)(const CipherCore* p) { return p ? p->machine.framebuffer() : nullptr; }
int API(_rom_info)(const CipherCore* p, CipherRomInfo* o) { return p && o && p->machine.rom_info(*o) ? 0 : -1; }
uint64_t API(_frame_count)(const CipherCore* p) { return p ? p->machine.frames() : 0; }
int API(_is_execution_implemented)(void) { return 1; }
uint8_t API(_debug_read)(const CipherCore* p,uint16_t a) {return p?p->machine.debug_read(a):0xff;}
void API(_debug_write)(CipherCore* p,uint16_t a,uint8_t v) {if(p)p->machine.debug_write(a,v);}
int API(_debug_cpu)(const CipherCore* p,CipherCpuRegisters* r) {if(!p||!r)return -1;p->machine.debug_cpu(*r);return 0;}
void API(_run_cycles)(CipherCore* p,uint32_t n) {if(p)p->machine.run_cycles(n);}
uint32_t API(_invalid_opcodes)(const CipherCore* p) {return p?p->machine.invalid_opcodes():0;}
const char* API(_serial_output)(const CipherCore* p) {return p?p->machine.serial_output():"";}
}
#undef API
#undef CIPHER_JOIN
#undef CIPHER_JOIN2
