/* CipherGB — Created by Jacob Hodgkins.
   Stable C ABI for standalone monochrome Game Boy core.
   API version: 5. The caller owns the opaque instance and supplied ROM buffer.
*/
#ifndef CIPHER_CORE_API_H
#define CIPHER_CORE_API_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#if defined(_WIN32)
  #if defined(CIPHER_CORE_BUILD)
    #define CIPHER_API __declspec(dllexport)
  #else
    #define CIPHER_API __declspec(dllimport)
  #endif
#else
  #define CIPHER_API __attribute__((visibility("default")))
#endif
#define CIPHER_API_VERSION 5u
#define CIPHER_LCD_WIDTH 160u
#define CIPHER_LCD_HEIGHT 144u
#define CIPHER_BUTTON_RIGHT  (1u << 0)
#define CIPHER_BUTTON_LEFT   (1u << 1)
#define CIPHER_BUTTON_UP     (1u << 2)
#define CIPHER_BUTTON_DOWN   (1u << 3)
#define CIPHER_BUTTON_A      (1u << 4)
#define CIPHER_BUTTON_B      (1u << 5)
#define CIPHER_BUTTON_SELECT (1u << 6)
#define CIPHER_BUTTON_START  (1u << 7)
typedef struct CipherCore CipherCore;
typedef struct CipherCpuRegisters {
    uint16_t pc, sp;
    uint8_t a, f, b, c, d, e, h, l;
    uint8_t ime, halted;
    uint64_t tcycles;
} CipherCpuRegisters;

typedef struct CipherRomInfo {
    char title[17];              /* NUL-terminated, sanitized ASCII */
    uint8_t cartridge_type;
    uint8_t rom_size_code;
    uint8_t ram_size_code;
    uint32_t rom_bytes;
    uint32_t ram_bytes;
} CipherRomInfo;
/* Return values: 0 success; -1 invalid args; -2 invalid ROM; -3 unsupported mode;
   -4 allocation failed; -5 unsupported cartridge controller. */
CIPHER_API uint32_t ciphergb_api_version(void);
CIPHER_API CipherCore* ciphergb_create(void);
CIPHER_API void ciphergb_destroy(CipherCore*);
CIPHER_API int ciphergb_load_rom(CipherCore*, const uint8_t* rom, size_t bytes);
/* Optional original DMG 256-byte boot ROM (user-provided). Passing zero bytes removes
   the boot ROM. A successful change resets the current game. No boot ROM bundled. */
CIPHER_API int ciphergb_set_boot_rom(CipherCore*,const uint8_t* bytes,size_t size);
CIPHER_API void ciphergb_reset(CipherCore*);
CIPHER_API void ciphergb_set_buttons(CipherCore*, uint8_t pressed_mask);
CIPHER_API void ciphergb_run_frame(CipherCore*);
CIPHER_API const uint32_t* ciphergb_framebuffer(const CipherCore*); /* RGBA 0xAARRGGBB */
CIPHER_API int ciphergb_rom_info(const CipherCore*, CipherRomInfo*);
CIPHER_API uint64_t ciphergb_frame_count(const CipherCore*);
CIPHER_API int ciphergb_is_execution_implemented(void); /* CPU and scanline renderer active */
CIPHER_API uint8_t ciphergb_debug_read(const CipherCore*, uint16_t);
CIPHER_API void ciphergb_debug_write(CipherCore*, uint16_t, uint8_t);
CIPHER_API int ciphergb_debug_cpu(const CipherCore*, CipherCpuRegisters*);
CIPHER_API void ciphergb_run_cycles(CipherCore*, uint32_t);
CIPHER_API uint32_t ciphergb_invalid_opcodes(const CipherCore*);
CIPHER_API const char* ciphergb_serial_output(const CipherCore*);
/* CP20 link-port physical data signals (not an automatic emulated cable).
   The serial output line is the current MSB or last emitted bit. The caller may set
   the incoming data line before each internal clock edge; absent a peer it
   defaults HIGH. For SC.0=0 a host can clock one bit with external_edge;
   return 1 on an accepted edge, 0 when transfer/clock mode disallows it.
   External edges complete the byte and raise IF.3 after exactly eight pulses.
   A caller connecting two core instances must coordinate both clocks/bits. */
/* Return MBC5 rumble motor control bit (zero for non-rumble carts). */
CIPHER_API int ciphergb_rumble_active(const CipherCore*);
/* Infrared LED drive and externally supplied optical input. A receiver
   samples on core clocks and RP.7:6 must both be set to read the signal.
   No optical fading or automatic device pairing is implied. */
CIPHER_API int ciphergb_infrared_led(const CipherCore*);
CIPHER_API void ciphergb_infrared_set_input(CipherCore*, int light_present);
CIPHER_API int ciphergb_serial_data_out(const CipherCore*);
CIPHER_API void ciphergb_serial_set_input(CipherCore*, int high);
CIPHER_API int ciphergb_serial_external_edge(CipherCore*, int incoming_bit);
/* Audio: signed 16-bit native-endian mono PCM, 32768 Hz. The read consumes samples.
   Buffered audio is not part of the core frame state and is cleared on reset. */
/* Host-only mixer mask: bit 0..3 = pulse 1, pulse 2, wave, noise.
   Does not change APU registers or oscillator state. Defaults to all enabled. */
CIPHER_API void ciphergb_set_audio_mask(CipherCore*, uint8_t mask);
/* Independent in-process snapshot; shares immutable ROM, copies mutable state.
   Destroy with the same core's destroy function. Not a disk save-state format. */
CIPHER_API CipherCore* ciphergb_clone(const CipherCore*);
CIPHER_API uint32_t ciphergb_audio_sample_rate(void);
CIPHER_API size_t ciphergb_audio_available(const CipherCore*);
CIPHER_API size_t ciphergb_audio_read(CipherCore*,int16_t* output,size_t capacity);
/* Battery-backed SRAM. Call size first. The buffer is raw SRAM bytes. */
/* Override UTC Unix time for deterministic RTC catch-up tests (default: host
   system clock). Emulated clock progression still uses simulated LCD dots. */
CIPHER_API void ciphergb_set_rtc_unix_time(CipherCore*, uint64_t seconds);
/* Advance a running MBC3 RTC by real time elapsed since a saved timestamp.
   Halted clocks do not advance; backward host-clock jumps are ignored. */
CIPHER_API void ciphergb_rtc_catch_up_since(CipherCore*, uint64_t saved_at);
CIPHER_API size_t ciphergb_battery_size(const CipherCore*);
CIPHER_API int ciphergb_export_battery(const CipherCore*, uint8_t* out, size_t size);
CIPHER_API int ciphergb_import_battery(CipherCore*,const uint8_t* bytes,size_t size);

#ifdef __cplusplus
}
#endif
#endif
