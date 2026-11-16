// CipherGB_GBC — standalone Game Boy Color core. Independent .so build.
#include "cipher_gbc_core_api.h"
#define CIPHER_PREFIX ciphergbc
#include "../common/CBridge.inc"

extern "C" CIPHER_API int ciphergbc_select_dmg_palette(CipherCore* core, unsigned index) {
    return core ? core->machine.select_dmg_palette(index) : -1;
}
