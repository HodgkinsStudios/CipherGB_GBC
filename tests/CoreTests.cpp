// CipherGB — Created by Jacob Hodgkins
#include "cipher_core_api.h"
#include <algorithm>
#include <cstdlib>
#define assert(expr) do { if(!(expr)) { std::cerr << "ASSERTION FAILED " << __FILE__ << ":" << __LINE__ << ": " << #expr << "\n"; std::exit(1); } } while(0)
#include <cstdint>
#include <iostream>
#include <vector>

std::vector<uint8_t> rom(uint8_t rom_mode,uint8_t mbc=0) {
    std::vector<uint8_t> a(32768,0);
    const char* title = "CIPHERTEST";
    for(size_t i=0; title[i]; ++i) a[0x134+i]=title[i];
    a[0x143]=rom_mode;
    a[0x147]=mbc; a[0x148]=0; a[0x149]=0;
    return a;
}
int main() {
    assert(ciphergb_api_version()==CIPHER_API_VERSION);
    assert(ciphergb_is_execution_implemented()==1);
    CipherCore* gb = ciphergb_create();
    assert(gb);
    auto mono=rom(0);
    assert(ciphergb_load_rom(gb,mono.data(),mono.size())==0);
    CipherRomInfo info{};
    assert(ciphergb_rom_info(gb,&info)==0);
    assert(std::string(info.title)=="CIPHERTEST");
    assert(info.rom_bytes==32768);
    assert(ciphergb_frame_count(gb)==0);
    ciphergb_set_buttons(gb,CIPHER_BUTTON_A|CIPHER_BUTTON_START);
    ciphergb_run_frame(gb);
    assert(ciphergb_frame_count(gb)==1);
    assert(ciphergb_framebuffer(gb)!=nullptr);
    assert(ciphergb_debug_read(gb,0xFF44)<=153);
    ciphergb_reset(gb);
    assert(ciphergb_frame_count(gb)==0);
    auto dual=rom(0x80);
    auto incompatible=rom(0xC0);
    assert(ciphergb_load_rom(gb,dual.data(),dual.size())==0);
    assert(ciphergb_load_rom(gb,incompatible.data(),incompatible.size())==-3);
    assert(ciphergb_load_rom(gb,mono.data(),128)==-2);
    auto unknown=rom(0,0x22);
    assert(ciphergb_load_rom(gb,unknown.data(),unknown.size())==-5);
    auto truncated=rom(0);
    truncated[0x148]=4; // ROM header promises 512KiB but file has 32KiB
    assert(ciphergb_load_rom(gb,truncated.data(),truncated.size())==-2);
    auto mbc1=rom(0,0x03);
    mbc1[0x149]=3;
    assert(ciphergb_load_rom(gb,mbc1.data(),mbc1.size())==0);
    assert(ciphergb_rom_info(gb,&info)==0 && info.ram_bytes==32768);
    assert(ciphergb_frame_count(gb)==0);
    // Failed load must not overwrite valid loaded state.
    assert(ciphergb_load_rom(gb,unknown.data(),unknown.size())==-5);
    assert(ciphergb_rom_info(gb,&info)==0 && info.cartridge_type==3);
    assert(ciphergb_load_rom(nullptr,mono.data(),mono.size())==-1);
    assert(ciphergb_load_rom(gb,nullptr,mono.size())==-1);
    ciphergb_destroy(gb);
    std::cout<<"CP01 core smoke tests: PASS (API, ROM metadata, reset, model, validation, buffer)\n";
}
