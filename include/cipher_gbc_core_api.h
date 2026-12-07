/* Independent CipherGBC_Core C ABI; shares C-compatible value types only.
   The core library itself has no link-time or runtime dependency on GB. */
#ifndef CIPHER_GBC_CORE_API_H
#define CIPHER_GBC_CORE_API_H
#include "cipher_core_api.h"
#ifdef __cplusplus
extern "C" {
#endif
CIPHER_API uint32_t ciphergbc_api_version(void);
CIPHER_API CipherCore* ciphergbc_create(void);
CIPHER_API void ciphergbc_destroy(CipherCore*);
CIPHER_API int ciphergbc_load_rom(CipherCore*, const uint8_t* rom, size_t bytes);
/* Optional CGB boot ROM (2048-byte compact or 2304-byte address-mapped image). Passing zero bytes removes
   the boot ROM. A successful change resets the current game. No boot ROM bundled. */
CIPHER_API int ciphergbc_set_boot_rom(CipherCore*,const uint8_t* bytes,size_t size);
CIPHER_API void ciphergbc_reset(CipherCore*);
/* Select one of 12 GBC boot-button compatibility palettes (0: Up/Brown).
   Valid only for a non-CGB ROM loaded in the GBC core. Affects BG/OBJ palette
   colors, not CPU timing or CGB-native cartridge palettes. Returns 0 on success.
   The selected palette survives reset and is applied after a supplied BIOS exits. */
CIPHER_API int ciphergbc_select_dmg_palette(CipherCore*, unsigned palette_index);
/* MBC7 host sensor values; neutral is 0x81D0 on each axis. */
CIPHER_API void ciphergbc_set_tilt(CipherCore*,uint16_t x,uint16_t y);
CIPHER_API void ciphergbc_set_buttons(CipherCore*, uint8_t pressed_mask);
CIPHER_API void ciphergbc_run_frame(CipherCore*);
CIPHER_API const uint32_t* ciphergbc_framebuffer(const CipherCore*); /* RGBA 0xAARRGGBB */
CIPHER_API int ciphergbc_rom_info(const CipherCore*, CipherRomInfo*);
CIPHER_API uint64_t ciphergbc_frame_count(const CipherCore*);
CIPHER_API int ciphergbc_is_execution_implemented(void); /* CPU and scanline renderer active */
CIPHER_API uint8_t ciphergbc_debug_read(const CipherCore*, uint16_t);
CIPHER_API void ciphergbc_debug_write(CipherCore*, uint16_t, uint8_t);
CIPHER_API int ciphergbc_debug_cpu(const CipherCore*, CipherCpuRegisters*);
CIPHER_API void ciphergbc_run_cycles(CipherCore*, uint32_t);
CIPHER_API uint32_t ciphergbc_invalid_opcodes(const CipherCore*);
CIPHER_API const char* ciphergbc_serial_output(const CipherCore*);
/* CP20 link-port physical data signals (not an automatic emulated cable).
   The serial output line is the current MSB or last emitted bit. The caller may set
   the incoming data line before each internal clock edge; absent a peer it
   defaults HIGH. For SC.0=0 a host can clock one bit with external_edge;
   return 1 on an accepted edge, 0 when transfer/clock mode disallows it.
   External edges complete the byte and raise IF.3 after exactly eight pulses.
   A caller connecting two core instances must coordinate both clocks/bits. */
/* Return MBC5 rumble motor control bit (zero for non-rumble carts). */
CIPHER_API int ciphergbc_rumble_active(const CipherCore*);
/* Infrared LED drive and externally supplied optical input. A receiver
   samples on core clocks and RP.7:6 must both be set to read the signal.
   No optical fading or automatic device pairing is implied. */
CIPHER_API int ciphergbc_infrared_led(const CipherCore*);
CIPHER_API void ciphergbc_infrared_set_input(CipherCore*, int light_present);
CIPHER_API int ciphergbc_serial_data_out(const CipherCore*);
CIPHER_API void ciphergbc_serial_set_input(CipherCore*, int high);
CIPHER_API int ciphergbc_serial_external_edge(CipherCore*, int incoming_bit);
/* Audio: signed 16-bit native-endian mono PCM, 32768 Hz. The read consumes samples.
   Buffered audio is not part of the core frame state and is cleared on reset. */
/* Host-only mixer mask: bit 0..3 = pulse 1, pulse 2, wave, noise.
   Does not change APU registers or oscillator state. Defaults to all enabled. */
CIPHER_API void ciphergbc_set_audio_mask(CipherCore*, uint8_t mask);
/* Independent in-process snapshot; shares immutable ROM, copies mutable state.
   Destroy with the same core's destroy function. Not a disk save-state format. */
CIPHER_API CipherCore* ciphergbc_clone(const CipherCore*);
CIPHER_API uint32_t ciphergbc_audio_sample_rate(void);
CIPHER_API size_t ciphergbc_audio_available(const CipherCore*);
CIPHER_API size_t ciphergbc_audio_read(CipherCore*,int16_t* output,size_t capacity);
/* Battery-backed SRAM. Call size first. The buffer is raw SRAM bytes. */
/* Override UTC Unix time for deterministic RTC catch-up tests (default: host
   system clock). Emulated clock progression still uses simulated LCD dots. */
CIPHER_API void ciphergbc_set_rtc_unix_time(CipherCore*, uint64_t seconds);
/* Advance a running MBC3 RTC by real time elapsed since a saved timestamp.
   Halted clocks do not advance; backward host-clock jumps are ignored. */
CIPHER_API void ciphergbc_rtc_catch_up_since(CipherCore*, uint64_t saved_at);
CIPHER_API size_t ciphergbc_battery_size(const CipherCore*);
CIPHER_API int ciphergbc_export_battery(const CipherCore*, uint8_t* out, size_t size);
CIPHER_API int ciphergbc_import_battery(CipherCore*,const uint8_t* bytes,size_t size);

#ifdef __cplusplus
}
#endif
#endif
