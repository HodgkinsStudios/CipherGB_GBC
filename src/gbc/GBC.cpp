// CipherGB_GBC — standalone Game Boy Color core. Independent .so build.
#include "cipher_gbc_core_api.h"
#define CIPHER_PREFIX ciphergbc
#include "../common/CBridge.inc"

extern "C" CIPHER_API int ciphergbc_select_dmg_palette(CipherCore* core, unsigned index) {
    return core ? core->machine.select_dmg_palette(index) : -1;
}

extern "C" CIPHER_API void ciphergbc_set_tilt(CipherCore* core,uint16_t x,uint16_t y){if(core)core->machine.set_tilt(x,y);}
