// CipherGB — Created by Jacob Hodgkins
#pragma once
#include "cipher_core_api.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <memory>
#include <string>
#include "../gbc/ExtraMappers.hpp"
namespace cipher {
#ifdef CIPHER_ENABLE_CGB
constexpr bool kColorBuild = true;
#else
constexpr bool kColorBuild = false;
#endif
struct CpuState { uint16_t pc=0x100, sp=0xfffe; uint8_t a=1,f=0xb0,b=0,c=0x13,d=0,e=0xd8,h=1,l=0x4d; bool ime=false,halted=false,stopped=false,halt_bug=false; int ime_delay=0; };
class Machine {
public:
 Machine();
 int load(const uint8_t* bytes,size_t count);
 int configure_boot_rom(const uint8_t* bytes,size_t count);
 void reset();
#ifdef CIPHER_ENABLE_CGB
 // UI-selected CGB compatibility palettes for non-CGB cartridge images only.
 int select_dmg_palette(unsigned index);
 void set_tilt(uint16_t x,uint16_t y){mbc7_.host_x=x;mbc7_.host_y=y;}
#endif
 void set_buttons(uint8_t mask);
 void run_frame();
 void run_cycles(uint32_t cycles);
 const uint32_t* framebuffer() const { return screen_.data(); }
 uint64_t frames() const { return frames_; }
 uint64_t cycles() const { return cycles_; }
 bool rom_info(CipherRomInfo& info) const;
 uint8_t debug_read(uint16_t address) const;
 void debug_write(uint16_t address,uint8_t value);
 void debug_cpu(CipherCpuRegisters& out) const;
 uint32_t invalid_opcodes() const { return invalid_opcodes_; }
 size_t battery_size() const;
 bool battery_export(uint8_t* out, size_t bytes) const;
 bool battery_import(const uint8_t* in, size_t bytes);
 // Override the wall-clock used only for MBC3 battery snapshots/catch-up.
 // By default, the host UTC Unix time is used. No time passes while HALT is set.
 void set_rtc_unix_time(uint64_t seconds) { rtc_time_override_=true;rtc_override_time_=seconds; }
 void rtc_catch_up_since(uint64_t saved_at);
 const char* serial_output() const { return serial_.c_str(); }
 // Link-port signals: the host owns the cable and drives the external clock.
 // Both original GB and GBC libraries expose identical, independent signals.
 int rumble_active() const { return rumble_active_?1:0; }
 int infrared_led() const {
  if(mbc_==0x81)return int(infrared_&1);
  if(mbc_==0xfe)return int(huc3_.led);
  return color_mode_ ? int(infrared_&1) : 0;
 }
 void infrared_set_input(int light) { infrared_input_light_=light!=0; }
 int serial_data_out() const;
 void serial_set_input(int high) { serial_input_high_=(high!=0); }
 int serial_external_edge(int incoming_bit);
 size_t audio_available() const { return (pcm_head_+kAudioBuffer-pcm_tail_)%kAudioBuffer; }
 size_t audio_read(int16_t* out,size_t max_samples);
 void set_audio_mask(uint8_t mask){audio_mask_=mask&15;}
 static uint32_t audio_rate() { return kAudioRate; }
private:
 std::shared_ptr<const std::vector<uint8_t>> rom_;
 std::vector<uint8_t> sram_;
#ifdef CIPHER_ENABLE_CGB
 Mbc7Device mbc7_;
#endif
 HuC3Device huc3_;
 std::array<uint8_t,256> boot_rom_{};
 std::array<uint8_t,0x700> cgb_boot_extra_{};
 bool boot_installed_=false,boot_mapped_=false;
 CipherRomInfo info_{};
 bool loaded_=false;
 uint8_t buttons_=0, prev_joyp_=0x0f;
 uint64_t frames_=0,cycles_=0,ppu_cycles_=0;
#ifdef CIPHER_DMG_TICK_TRACE
 // Recorder-only CPU bus metadata, never present in production core layouts.
 char dmg_trace_bus_op_='-'; // F fetch, R read, W write, I internal cycle
 uint16_t dmg_trace_bus_addr_=0;
 uint8_t dmg_trace_bus_value_=0, dmg_trace_irq_at_poll_=0;
 unsigned dmg_trace_bus_phase_=0;
 bool dmg_trace_bus_sampled_=false, dmg_trace_fetch_=false;
 void dmg_trace_bus_begin(char op,uint16_t addr);
 void dmg_trace_bus_sample(uint8_t value);
#endif
 uint32_t invalid_opcodes_=0;
 static constexpr unsigned kAudioRate=32768;
 static constexpr size_t kAudioBuffer=32768;
 struct Voice {
  bool on=false;
  uint16_t length=0, frequency=0, sweep_shadow=0;
  uint8_t volume=0, envelope_timer=0, sweep_timer=0;
  bool sweep_enabled=false, sweep_negate_used=false;
  // Oscillator clocks run in 4,194,304 Hz DMG T-cycles, not PCM samples.
  uint32_t oscillator_timer=0;
  uint8_t waveform_step=0;
  uint16_t lfsr=0x7fff;
 };
 uint8_t audio_mask_=15; // host mixer only, persists across reset
 std::array<Voice,4> voices_{};
 std::array<uint8_t,0x30> sound_{}; // FF10–FF3F; wave RAM stays after NR52 off
 std::array<int16_t,kAudioBuffer> pcm_{};
 size_t pcm_head_=0,pcm_tail_=0;
 unsigned sample_clock_=0, apu_sequence_=0;
#ifndef CIPHER_ENABLE_CGB
 // The DMG wave channel emits the last nibble fetched into an internal
 // sample latch. Retriggering CH3 does not immediately reload this latch.
 uint8_t dmg_wave_sample_latch_=0;
#endif
 uint8_t wave_ram_access_window_=0; // DMG: CH3 exposes its accessed byte for two APU T-clocks
 double hp_previous_input_=0,hp_previous_output_=0;

 std::array<uint32_t,CIPHER_LCD_WIDTH*CIPHER_LCD_HEIGHT> screen_{};
 std::array<uint8_t,0x2000> wram_{};
 std::array<uint8_t,0x2000> vram_{};
 // The new color core is self-contained; its extra banks do not exist in the GB build.
 std::array<uint8_t,0x6000> cgb_wram_extra_{}; // banks 2-7
 std::array<uint8_t,0x2000> cgb_vram_extra_{}; // bank 1: tile attrs + tile data
 std::array<uint8_t,64> cgb_bg_pal_{},cgb_obj_pal_{};
#ifdef CIPHER_ENABLE_CGB
 // The visible STAT mode changes before the CPU memory buses are released.
 // Latch independent release deadlines at the transfer-to-HBlank edge.
 int cgb_palette_release_dot_=0, cgb_oam_release_dot_=0;
 bool cgb_palette_cpu_blocked() const;
 int dmg_compat_palette_=-1;
 void apply_dmg_compat_palette();
#endif
 bool color_mode_=false, double_speed_=false, speed_prepare_=false, key0_locked_=false;
 // CGB STOP speed switch: the instruction retires immediately, then execution
 // pauses for 2050 M-cycles while DIV/serial clocks remain frozen.
 unsigned speed_switch_pause_=0;
 // CGB speed-switch STOP freezes the video-memory ownership state present
 // when STOP started. -1 means no lock (or LCD was disabled). The LCD dot
 // generator keeps running while the CPU oscillator is settling.
 int speed_switch_lcd_lock_mode_=-1;
 uint8_t vram_bank_=0, wram_bank_=1, key0_=0, obj_priority_=0, infrared_=0;
 bool infrared_input_light_=false,infrared_sampled_light_=false;
 unsigned lcd_clock_divider_=0;
 uint16_t hdma_source_=0,hdma_destination_=0x8000;
 unsigned hdma_remaining_=0,hdma_cpu_stall_=0;
 bool hdma_hblank_=false,hdma_cancel_requested_=false;
 // A CGB VRAM-DMA block takes eight normal-speed machine cycles
 // (32 LCD dots); copy two bytes per four LCD dots.
 // The CPU is blocked while this counter is nonzero.  A HBlank request
 // schedules at most one block each visible line.
 unsigned hdma_bytes_in_block_=0,hdma_dot_phase_=0;
 void hdma_block();
 void hdma_dot_tick();
 uint32_t cgb_color(const std::array<uint8_t,64>& pal,unsigned palette,unsigned color) const;
 const uint8_t& vram_pixel_byte(unsigned bank,unsigned offset) const;

 std::array<uint8_t,0xa0> oam_{};
#ifdef CIPHER_ENABLE_CGB
 std::array<uint8_t,0x60> extra_oam_{};
#endif
 std::array<uint8_t,0x80> io_{};
 std::array<uint8_t,0x7f> hram_{};
 uint8_t ie_=0,mbc_=0,rom_bank_lo_=1,rom_bank_hi_=0,ram_bank_=0;
 uint8_t nt_base_=0,nt_bank_mask_=31;bool nt_swap_=false;
 uint8_t sachen_mux_=0; mutable uint8_t sachen_boot_reads_=49;
 bool ram_enabled_=false,mbc1_mode_=false,mbc1_multicart_=false,rumble_active_=false;
 uint32_t rom_banks_=0,rom_bank_mask_=0;
 bool rom_banks_power_two_=false;
 uint16_t div_counter_=0;
 bool dma_access_=false, oam_dma_active_=false;
 uint8_t oam_dma_src_=0, oam_dma_pending_src_=0;
 int oam_dma_offset_=0, oam_dma_phase_=0, oam_dma_start_delay_=0;
#ifndef CIPHER_ENABLE_CGB
 bool dmg_oam_dma_end_hold_=false;
 bool dmg_oam_dma_source_read_=false;
 bool dmg_oam_dma_cpu_write_pending_=false;
 uint8_t dmg_oam_dma_cpu_write_data_=0;
#else
 bool cgb_oam_dma_cpu_write_pending_=false;
 uint8_t cgb_oam_dma_cpu_write_data_=0;
 uint8_t cgb_dma_bank_pending_=0,cgb_dma_bank_value_=0;
#endif
 int serial_countdown_=-1;
#ifdef CIPHER_ENABLE_CGB
 bool serial_clock_high_=false;
#endif
#ifndef CIPHER_ENABLE_CGB
 // The DMG serial oscillator runs freely, independent of SC transfer start.
 // Divisor: 512 CPU clocks per bit.  DIV writes do not realign this phase.
 uint16_t dmg_serial_phase_=0;
#endif
 uint8_t serial_bits_=0, serial_shift_=0, serial_transmitted_=0;
 bool serial_input_high_=true; // undriven link data input idles high
 bool serial_output_high_=true; // pin holds the last shifted-out data bit
 uint32_t rtc_subticks_=0;
 bool rtc_time_override_=false;
 uint64_t rtc_override_time_=0;
 uint64_t rtc_unix_now() const;
 void rtc_advance_seconds(uint64_t elapsed);
 uint8_t rtc_s_=0, rtc_m_=0, rtc_h_=0;
 uint16_t rtc_days_=0;
 bool rtc_halt_=false, rtc_carry_=false, rtc_latched_=false;
 std::array<uint8_t,5> rtc_snapshot_{};
 uint8_t rtc_latch_previous_=0;
 int tima_reload_=-1,ppu_dot_=0,ppu_line_=0,window_line_=0;
 bool tima_just_reloaded_=false;
 // CP07: live DMG transfer state. Pixels are emitted on dots rather than
 // reconstructing the whole scanline at HBlank entry.
 int ppu_pixel_x_=0, ppu_sprite_count_=0, ppu_transfer_start_=92, ppu_transfer_end_=252, ppu_stall_ticks_=0;
 uint16_t ppu_stalled_sprites_=0;
 bool ppu_window_stalled_=false;
 bool ppu_window_used_=false;
#ifndef CIPHER_ENABLE_CGB
 // DMG: the BG fetch wait is only charged once for each BG/window tile
 // crossed by the X-ordered sprite fetches on a scanline.
 bool dmg_bg_push_blocked_=false;
 int dmg_last_obj_tile_=-1;
 uint16_t dmg_obj_fetch_pending_=0;
 // DMG: WY=LY at the start of a scanline arms the window for this frame.
 // Changing WY to an already-passed line cannot retroactively arm it.
 bool dmg_window_y_triggered_=false;
 // First line following LCDC.7 OFF->ON reports STAT mode 0 during the
 // 80-dot OAM search; later lines report mode 2 normally.
 bool dmg_first_lcd_scanline_=false;
 // On a boot-ROM-bypassed DMG, STAT initially reports VBlank until
 // the first LCD oscillator phase reaches its OAM scan.
 int dmg_poweron_delay_=0;
 int dmg_stat_read_delay_=0;
 bool dmg_boot_phase_active_=false;
 uint8_t dmg_stat_last_mode_=0;
 void dmg_obj_fetch_commit();
#endif
 bool cgb_window_y_triggered_=false;
 // GBC background fetch latch: tile-map attributes and both bitplanes are
 // sampled together per eight-pixel tile row, not every output pixel.
 std::array<uint8_t,8> cgb_fetched_pixels_{};
 uint8_t cgb_fetched_attr_=0;
 int cgb_fetched_map_=-1, cgb_fetched_y_=-1;
 bool cgb_fetched_window_=false;
 // CP17: dot-clocked CGB BG/window fetcher and 16-pixel FIFO. Tile map,
 // attributes and bitplanes are captured on successive two-dot stages.
 // This state belongs to CipherGBC_Core only; the monochrome renderer is unchanged.
 struct CgbFifoPixel { uint8_t color=0, attr=0; };
 std::array<CgbFifoPixel,16> cgb_fifo_{};
 int cgb_fifo_head_=0,cgb_fifo_count_=0;
 unsigned cgb_fetch_phase_=0,cgb_fetch_stage_=0;
 unsigned cgb_fetch_tile_x_=0,cgb_fetch_y_=0,cgb_fetch_discard_=0;
 uint8_t cgb_tile_=0,cgb_tile_attr_=0,cgb_tile_low_=0,cgb_tile_high_=0;
 bool cgb_fifo_window_=false;
 // CP18: the CGB object fetcher pauses the BG fetcher for a dot-scheduled
 // transfer. Eight output positions are retained in a ring of OBJ pixels,
 // separate from the BG FIFO. Opaque OBJ-OBJ priority is resolved BEFORE
 // the BG priority test at the LCD mixer.
 struct CgbObjPixel { uint8_t color=0,attr=0; int position=-1,rank=999; };
 std::array<CgbObjPixel,8> cgb_obj_fifo_{};
 int cgb_obj_fetch_ticks_=0,cgb_obj_fetch_target_=-1;
 void cgb_fetch_reset(bool window,int x,int ly);
 void cgb_fetch_dot();
 void cgb_obj_fetch_commit();
 bool cgb_fifo_next(uint8_t& color,uint8_t& attributes);
 void ppu_invalidate_cgb_fetch();
 struct PpuSprite { int x=0,y=0,index=0; uint8_t tile=0,attr=0; std::array<uint8_t,8> pixels{}; bool fetched=false; };
 std::array<PpuSprite,10> ppu_sprites_{};
#ifndef CIPHER_ENABLE_CGB
 uint64_t dmg_oam_preedge_tcycle_=UINT64_MAX;
#endif
 bool stat_line_=false,lcd_prev_=false;
 CpuState cpu_;
 // CP05: charge CPU bus cycles at the actual read/write access, rather than
 // deferring every hardware event until the end of an instruction.
 unsigned cpu_bus_tcycles_=0;
#ifndef CIPHER_ENABLE_CGB
 void dmg_oam_corruption(bool cpu_write);
#endif
 uint8_t cpu_read(uint16_t address);
 void cpu_write(uint16_t address,uint8_t value);
 void cpu_idle(unsigned tcycles=4);
 std::string serial_;
 uint8_t rom_byte(uint32_t bank,uint16_t offset) const;
 uint8_t& wram_byte(uint16_t address);
 uint8_t raw_joyp() const;
 uint8_t read(uint16_t addr) const;
 void write(uint16_t addr,uint8_t val);
 void request_interrupt(uint8_t bit);
 void update_stat();
 void tick(unsigned tcycles, bool clock_frozen=false);
 void timer_tick();
 void divider_reset();
 bool timer_input() const;
 void timer_falling_edge();
 bool dma_blocks_cpu(uint16_t address) const;
#ifdef CIPHER_ENABLE_CGB
 bool cgb_dma_uses_cartridge_bus() const;
 uint16_t cgb_cpu_wram_address(uint16_t address) const;
#endif
 void dma_tick();
 void rtc_second();
 uint8_t rtc_register(uint8_t index) const;
 void rtc_write(uint8_t index,uint8_t value);
 void serial_tick();
 void serial_shift_bit(int incoming_bit);
 void apu_tick(uint16_t old_div);
 void apu_sequence_step();
 uint8_t apu_read(uint8_t reg) const;
 uint8_t apu_pcm(unsigned channel) const;
 void apu_write(uint8_t reg,uint8_t value);
 void apu_sample();
 void apu_oscillator_tick();
 uint32_t apu_timer_period(unsigned channel) const;
 void apu_trigger(unsigned channel);
 void apu_clock_length();
 void apu_clock_envelopes();
 void apu_clock_sweep();
 uint16_t apu_period(unsigned channel) const;
 bool apu_dac_on(unsigned channel) const;
 void ppu_tick();
 void ppu_latch_sprites(int ly);
 void ppu_render_pixel(int ly,int x);
 int mode3_length(int ly) const;
 // CPU
 uint8_t fetch8(); uint16_t fetch16();
 uint8_t get_r(int index); void set_r(int index,uint8_t value);
 uint16_t get_rr(int idx) const; void set_rr(int idx,uint16_t value);
 uint16_t hl() const {return uint16_t(cpu_.h)<<8|cpu_.l;}
 void set_hl(uint16_t v){cpu_.h=uint8_t(v>>8);cpu_.l=uint8_t(v);}
 void push(uint16_t v); uint16_t pop();
 uint8_t alu(int op,uint8_t val);
 void inc8(int r); void dec8(int r);
 bool condition(int which) const;
 void execute_cb(uint8_t opcode,unsigned& cycles);
 unsigned execute();
};
}
