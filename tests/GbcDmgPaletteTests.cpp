#include "cipher_gbc_core_api.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
#include <algorithm>
int main(){
 // A non-CGB ROM executing JP $0100 continuously, with a default blank BG.
 std::vector<uint8_t> rom(0x8000,0);
 rom[0x100]=0xc3;rom[0x101]=0x00;rom[0x102]=0x01;
 CipherCore* core=ciphergbc_create();assert(core);
 assert(ciphergbc_select_dmg_palette(nullptr,0)!=0);
 assert(ciphergbc_load_rom(core,rom.data(),rom.size())==0);
 assert(ciphergbc_select_dmg_palette(core,12)!=0);
 assert(ciphergbc_select_dmg_palette(core,3)==0);
 ciphergbc_run_frame(core);
 const uint32_t* frame=ciphergbc_framebuffer(core);
 assert(frame);
 const auto pastel=frame[24*160+20]&0xffffffu;
 // Pastel (Down) background shade 0 = #ffffa5 quantized to CGB RGB555.
 assert((pastel>>16)==255u && ((pastel>>8)&255u)==255u);
 assert((pastel&255u)>=150u && (pastel&255u)<=190u);
 assert(ciphergbc_select_dmg_palette(core,11)==0);
 ciphergbc_run_frame(core);
 assert((ciphergbc_framebuffer(core)[24*160+20]&0xffffffu)==0x000000u);
 ciphergbc_reset(core);
 ciphergbc_run_frame(core);
 assert((ciphergbc_framebuffer(core)[24*160+20]&0xffffffu)==0x000000u);
 // CGB-native ROMs are never recolored by the compatibility palette API.
 rom[0x143]=0x80;
 assert(ciphergbc_load_rom(core,rom.data(),rom.size())==0);
 assert(ciphergbc_select_dmg_palette(core,0)!=0);
 ciphergbc_destroy(core);
 std::cout<<"CP32 CGB compatibility palette ROM/native guard/reset PASS\n";
}
