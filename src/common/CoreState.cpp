// CipherGB — Created by Jacob Hodgkins
#include "CoreState.hpp"
#ifdef CIPHER_DMG_TICK_TRACE
#include <cstdio>
#include <cstdlib>
#endif
#ifdef CIPHER_ENABLE_CGB
#include "../gbc/DmgCompatPalettes.hpp"
#endif
#include <algorithm>
#include <ctime>
namespace cipher {
namespace {
uint32_t ram_size(uint8_t c) {switch(c){case 1:return 2048;case 2:return 8192;case 3:return 32768;case 4:return 131072;case 5:return 65536;default:return 0;}}
uint32_t rom_size(uint8_t c){if(c<=8)return 32768u<<c; if(c==0x52)return 72u*16384; if(c==0x53)return 80u*16384;if(c==0x54)return 96u*16384;return 0;}
uint8_t detect_mbc(uint8_t c){if(c==0||c==8||c==9)return 0;if(c>=1&&c<=3)return 1;if(c==5||c==6)return 2;if(c>=0x0f&&c<=0x13)return 3;if(c>=0x19&&c<=0x1e)return 5;return 0xff;}
}
Machine::Machine(){reset();}
int Machine::configure_boot_rom(const uint8_t* p,size_t n){
 if(n!=0 && (kColorBuild ? (n!=2048 && n!=2304) : n!=256))return -2;
 if(n && !p)return -1;
 if(n){
  if(kColorBuild && n==2048){ // compact CGB BIOS image: 0000-00FF then 0200-08FF
   std::copy(p,p+0x100,boot_rom_.begin());
   std::copy(p+0x100,p+0x800,cgb_boot_extra_.begin());
  }else{
   std::copy(p,p+0x100,boot_rom_.begin());
   if(kColorBuild)std::copy(p+0x200,p+0x900,cgb_boot_extra_.begin());
  }
 }
 boot_installed_=(n!=0);
 reset();
 return 0;
}
int Machine::load(const uint8_t* p,size_t n){
 if(!p)return -1;
 if(n<0x8000||n>64u*1024u*1024u||n%0x4000)return -2;
 uint8_t cflag=p[0x143];
 if(cflag==0xc0 && !kColorBuild)return -3;
 uint8_t mbc=detect_mbc(p[0x147]);if(mbc==0xff)return -5;
 uint32_t size=rom_size(p[0x148]);if(size&&n<size)return -2;
 // Cartridge hardware determines whether a RAM chip exists. Header $0149 alone
 // must not create SRAM on ROM-only or RTC-only cartridge variants.
 const uint8_t cart=p[0x147];
 const bool has_external_ram=(cart==0x02||cart==0x03||cart==0x08||cart==0x09||
   cart==0x10||cart==0x12||cart==0x13||cart==0x1a||cart==0x1b||cart==0x1d||cart==0x1e);
 uint32_t ram=mbc==2?512:(has_external_ram?ram_size(p[0x149]):0);
 std::vector<uint8_t> nextrom,nextram;
 try {nextrom.assign(p,p+n);nextram.resize(ram,0);}catch(...){return -4;}
 CipherRomInfo info{};unsigned count=(cflag==0x80||cflag==0xc0)?11:16;
 for(unsigned i=0;i<count;i++){unsigned char c=p[0x134+i];if(!c)break;info.title[i]=c>=32&&c<=126?char(c):'_';}
 info.cartridge_type=p[0x147];info.rom_size_code=p[0x148];info.ram_size_code=p[0x149];info.rom_bytes=uint32_t(n);info.ram_bytes=ram;
 // MBC1M (four-in-one) cartridges contain four repeated 48-byte logo
 // blocks at the start of their 256 KiB sub-cartridges. They wire the
 // lower ROM bank register as four bits, rather than standard MBC1's five.
 // Compare header data, rather than bundling copyrighted logo bytes.
 bool multicart=false;
 if(mbc==1 && n==64u*0x4000u){
  unsigned nonzero=0;
  for(size_t i=0;i<48;i++)if(p[0x104+i])++nonzero;
  multicart=nonzero>=10;
  for(unsigned i=1;multicart && i<4;i++){
   for(size_t j=0;j<48;j++)if(p[i*16u*0x4000u+0x104+j]!=p[0x104+j]){multicart=false;break;}
  }
 }
 rom_.swap(nextrom);sram_.swap(nextram);info_=info;mbc_=mbc;
 mbc1_multicart_=multicart;rom_banks_=uint32_t(n/0x4000);
 rom_banks_power_two_=(rom_banks_ && !(rom_banks_&(rom_banks_-1)));
 rom_bank_mask_=rom_banks_-1;
 loaded_=true;
 color_mode_=kColorBuild && (cflag==0x80 || cflag==0xc0);
 rtc_s_=rtc_m_=rtc_h_=0;rtc_days_=0;rtc_halt_=rtc_carry_=rtc_latched_=false;rtc_latch_previous_=0;rtc_subticks_=0;rtc_snapshot_.fill(0);
 reset();return 0;
}
void Machine::reset(){
 voices_={};sound_.fill(0);pcm_head_=pcm_tail_=0;sample_clock_=apu_sequence_=0;wave_ram_access_window_=0;hp_previous_input_=hp_previous_output_=0;
#ifndef CIPHER_ENABLE_CGB
 dmg_wave_sample_latch_=0;
#endif
 wram_.fill(0);vram_.fill(0);oam_.fill(0);io_.fill(0);hram_.fill(0);
 cgb_wram_extra_.fill(0);cgb_vram_extra_.fill(0);
 cgb_bg_pal_.fill(0xff);cgb_obj_pal_.fill(0xff);
 vram_bank_=0;wram_bank_=1;key0_=color_mode_?0:4;
 key0_locked_=!boot_installed_;obj_priority_=color_mode_?0:1;infrared_=0;infrared_input_light_=infrared_sampled_light_=false;
 double_speed_=false;speed_prepare_=false;speed_switch_pause_=0;speed_switch_lcd_lock_mode_=-1;lcd_clock_divider_=0;
 hdma_source_=0;hdma_destination_=0x8000;hdma_remaining_=0;hdma_cpu_stall_=0;hdma_hblank_=false;hdma_cancel_requested_=false;hdma_bytes_in_block_=0;hdma_dot_phase_=0;
 // Deterministic CGB boot-bypass palettes; a real CGB BIOS chooses its own
 // DMG compatibility palettes, which are used instead if supplied.
 const uint16_t shades[4]={0x7fff,0x56b5,0x294a,0x0000};
 for(int pal=0;pal<8;pal++)for(int col=0;col<4;col++){
  const unsigned i=pal*8+col*2;
  cgb_bg_pal_[i]=uint8_t(shades[col]);cgb_bg_pal_[i+1]=uint8_t(shades[col]>>8);
  cgb_obj_pal_[i]=uint8_t(shades[col]);cgb_obj_pal_[i+1]=uint8_t(shades[col]>>8);
 }
 screen_.fill(0xff000000u);
 frames_=0;cycles_=0;ppu_cycles_=0;invalid_opcodes_=0;buttons_=0;prev_joyp_=15;serial_.clear();
 ie_=0;rom_bank_lo_=1;rom_bank_hi_=0;ram_bank_=0;
 ram_enabled_=false;mbc1_mode_=false;rumble_active_=false;div_counter_=0xabcc;tima_reload_=-1;tima_just_reloaded_=false;
 dma_access_=false;oam_dma_active_=false;oam_dma_src_=0;oam_dma_pending_src_=0;oam_dma_offset_=0;oam_dma_phase_=0;oam_dma_start_delay_=0;
#ifndef CIPHER_ENABLE_CGB
 dmg_oam_dma_end_hold_=false;
#endif
 serial_countdown_=-1;serial_bits_=0;serial_shift_=0;serial_transmitted_=0;serial_input_high_=true;serial_output_high_=true;
#ifndef CIPHER_ENABLE_CGB
 // The boot-bypassed DMG CPU starts with DIV=$ABCC; its independent serial
 // clock has the same initial oscillator phase. An actual boot ROM starts
 // both clocks from power-on phase zero, without tying serial to DIV writes.
 dmg_serial_phase_=boot_installed_?0u:0x01ccu;
#endif

 // Manual reset preserves battery-backed MBC3 clock contents; load() initializes a new clock.
 ppu_dot_=0;ppu_line_=0;window_line_=0;ppu_pixel_x_=0;ppu_sprite_count_=0;ppu_transfer_start_=92;ppu_transfer_end_=252;ppu_stall_ticks_=0;ppu_stalled_sprites_=0;ppu_window_stalled_=false;ppu_window_used_=false;cgb_window_y_triggered_=false;
#ifndef CIPHER_ENABLE_CGB
 dmg_last_obj_tile_=-1;dmg_obj_fetch_pending_=0;dmg_window_y_triggered_=false;dmg_first_lcd_scanline_=false;
 dmg_oam_preedge_tcycle_=UINT64_MAX;
 dmg_poweron_delay_=(loaded_ && !boot_installed_)?58:0;
 dmg_stat_read_delay_=0;dmg_stat_last_mode_=0;dmg_boot_phase_active_=(loaded_&&!boot_installed_);
#endif
 ppu_invalidate_cgb_fetch();cgb_fifo_head_=cgb_fifo_count_=0;cgb_fetch_stage_=cgb_fetch_phase_=0;cgb_fifo_window_=false;cgb_obj_fifo_.fill({});cgb_obj_fetch_ticks_=0;cgb_obj_fetch_target_=-1;stat_line_=false;lcd_prev_=true;
 cpu_=CpuState{};
 if(kColorBuild) {cpu_.a=0x11;cpu_.f=0x80;cpu_.b=0;cpu_.c=0;cpu_.d=0xff;cpu_.e=0x56;cpu_.h=0;cpu_.l=0x0d;}
 boot_mapped_=boot_installed_;
 io_[0]=0xcf;io_[0x0f]=0x01;io_[0x04]=uint8_t(div_counter_>>8);io_[0x40]=0x91;io_[0x41]=0x85;io_[0x46]=0xff;
 io_[0x4d]=0;io_[0x4f]=0;io_[0x55]=0xff;io_[0x68]=io_[0x6a]=0;io_[0x70]=1;
 io_[0x42]=0;io_[0x43]=0;io_[0x44]=0;io_[0x45]=0;io_[0x47]=0xfc;io_[0x48]=0xff;io_[0x49]=0xff;
 sound_[0]=0x80;sound_[1]=0xbf;sound_[2]=0xf3;sound_[4]=0xbf;
 sound_[6]=0x3f;sound_[9]=0xbf;sound_[0x0a]=0x7f;sound_[0x0b]=0xff;sound_[0x0c]=0x9f;
 sound_[0x0e]=0xbf;sound_[0x10]=0xff;sound_[0x13]=0xbf;
 sound_[0x14]=0x77;sound_[0x15]=0xf3;sound_[0x16]=0x80;
 voices_[0].on=true;voices_[0].volume=15;
 if(boot_mapped_){
  // Power-on register preset for executing a real user-supplied monochrome BIOS.
  // Without one, the conventional post-boot DMG register preset remains intact.
  cpu_=CpuState{};
  cpu_.pc=cpu_.sp=0;
  cpu_.a=cpu_.f=cpu_.b=cpu_.c=cpu_.d=cpu_.e=cpu_.h=cpu_.l=0;
  div_counter_=0; io_.fill(0); io_[0]=0xcf; io_[0x41]=0;
  io_[0x50]=0; lcd_prev_=false;
  sound_.fill(0); voices_={};
 }
#ifdef CIPHER_ENABLE_CGB
 if(!boot_mapped_ && dmg_compat_palette_>=0 && !color_mode_)apply_dmg_compat_palette();
#endif
}
#ifdef CIPHER_ENABLE_CGB
void Machine::apply_dmg_compat_palette(){
 if(color_mode_ || dmg_compat_palette_<0 || !loaded_)return;
 const auto& p=gbc_palette::presets[gbc_palette::sanitize(dmg_compat_palette_)];
 auto write_group=[](std::array<uint8_t,64>& target,unsigned group,const std::array<uint32_t,4>& colors){
  for(unsigned col=0;col<4;++col){
   uint32_t rgb=colors[col];
   auto five=[](unsigned channel){return (channel*31u+127u)/255u;};
   uint16_t value=uint16_t(five((rgb>>16)&255u) | (five((rgb>>8)&255u)<<5) | (five(rgb&255u)<<10));
   unsigned slot=group*8+col*2;
   target[slot]=uint8_t(value);target[slot+1]=uint8_t(value>>8);
  }
 };
 write_group(cgb_bg_pal_,0,p.colors[0]);
 write_group(cgb_obj_pal_,0,p.colors[1]);
 write_group(cgb_obj_pal_,1,p.colors[2]);
}
int Machine::select_dmg_palette(unsigned index){
 if(index>=gbc_palette::presets.size() || color_mode_ || !loaded_)return -1;
 dmg_compat_palette_=int(index);
 if(!boot_mapped_)apply_dmg_compat_palette();
 return 0;
}
#endif
void Machine::set_buttons(uint8_t m){uint8_t previous=raw_joyp();buttons_=m;uint8_t current=raw_joyp();if((previous&uint8_t(~current))&0xf){request_interrupt(4);cpu_.stopped=false;}prev_joyp_=current;}
bool Machine::rom_info(CipherRomInfo& r) const {if(!loaded_)return false;r=info_;return true;}
uint8_t Machine::rom_byte(uint32_t bank,uint16_t offset)const{
 // Cartridge address-line aliasing: an unconnected upper ROM address line
 // cannot select a physically absent bank. For standard binary-size ROMs,
 // this is equivalent to modulo by the installed bank count. The uncommon
 // 72/80/96-bank header sizes retain the same conservative bound.
 if(!rom_banks_)return 0xff;
 bank=rom_banks_power_two_?(bank&rom_bank_mask_):(bank%rom_banks_);
 const size_t i=size_t(bank)*0x4000+offset;
 return i<rom_.size()?rom_[i]:0xff;
}
uint8_t& Machine::wram_byte(uint16_t a){
 const unsigned bank=(a&0x1000)?(color_mode_?wram_bank_:1u):0u;
 return bank>=2?cgb_wram_extra_[(bank-2)*0x1000+(a&0xfff)]:wram_[bank*0x1000+(a&0xfff)];
}
const uint8_t& Machine::vram_pixel_byte(unsigned bank,unsigned offset) const {
 return bank?cgb_vram_extra_[offset&0x1fff]:vram_[offset&0x1fff];
}
uint32_t Machine::cgb_color(const std::array<uint8_t,64>& mem,unsigned palette,unsigned color)const {
 const unsigned i=((palette&7)*4+(color&3))*2;
 const uint16_t value=uint16_t(mem[i]|(uint16_t(mem[i+1])<<8));
 const uint8_t r=uint8_t((value&31)*255/31);
 const uint8_t g=uint8_t(((value>>5)&31)*255/31);
 const uint8_t b=uint8_t(((value>>10)&31)*255/31);
 return 0xff000000u|(uint32_t(r)<<16)|(uint32_t(g)<<8)|b;
}
uint8_t Machine::raw_joyp()const{
 uint8_t v=uint8_t((io_[0]&0x30)|0xc0|15);
 if(!(v&0x10)){
  if(buttons_&CIPHER_BUTTON_RIGHT)v&=~1u;
  if(buttons_&CIPHER_BUTTON_LEFT)v&=~2u;
  if(buttons_&CIPHER_BUTTON_UP)v&=~4u;
  if(buttons_&CIPHER_BUTTON_DOWN)v&=~8u;
 }
 if(!(v&0x20)){
  if(buttons_&CIPHER_BUTTON_A)v&=~1u;
  if(buttons_&CIPHER_BUTTON_B)v&=~2u;
  if(buttons_&CIPHER_BUTTON_SELECT)v&=~4u;
  if(buttons_&CIPHER_BUTTON_START)v&=~8u;
 }
 return v;
}
bool Machine::dma_blocks_cpu(uint16_t a) const {
#ifndef CIPHER_ENABLE_CGB
 if(dmg_oam_dma_end_hold_ && a>=0xfe00 && a<0xfea0 && !dma_access_)return true;
#endif
 if(!oam_dma_active_ || dma_access_) return false;
 // DMA arbitration depends on which hardware bus is being used. DMG
 // internal I/O registers remain CPU-accessible while DMA runs. VRAM-source
 // transfers do not also occupy the external cartridge/WRAM bus, while
 // cartridge/WRAM-source DMA contends with the CPU's external accesses.
 // This is bus-domain modelling, not a per-game exemption.
#ifndef CIPHER_ENABLE_CGB
 if(a>=0xff00 && a<0xffff)return false;
 // The DMG has a separate video-RAM bus and external ROM/WRAM bus.
 // A VRAM-sourced OAM DMA arbitrates the video bus, leaving external
 // memory accessible. OAM itself remains owned by DMA in every case.
 if(oam_dma_src_>=0x80 && oam_dma_src_<0xa0 &&
    (a<0x8000 || (a>=0xa000 && a<0xfe00)))return false;
#else
 if(a>=0xff80 && a<0xffff)return false;
#endif
 // CGB OAM DMA owns the source bus; the other internal bus may be accessed.
 if(kColorBuild){
  if(a>=0xfe00 && a<0xfea0)return true;
  const bool source_cart=oam_dma_src_<0x80 || (oam_dma_src_>=0xa0 && oam_dma_src_<0xc0);
  const bool request_cart=a<0x8000 || (a>=0xa000 && a<0xc000);
  const bool request_internal=(a>=0x8000 && a<0xa000)||(a>=0xc000 && a<0xfe00);
  if((source_cart && request_internal) || (!source_cart && request_cart))return false;
 }
 // FF46 is a dedicated DMA control latch: a running transfer may be
 // restarted from an HRAM routine even though normal I/O is blocked.
 if(a==0xff46)return false;
 return true;
}
#ifndef CIPHER_ENABLE_CGB
// The DMG OAM SRAM is shared with the PPU's 20-row, 8-byte OAM scanner.
// CPU OAM access during mode 2 disrupts the row selected by the PPU,
// independent of the CPU's FE00..FEFF address or the written byte.
// Rows consist of four 16-bit words (Pan Docs OAM corruption research).
void Machine::dmg_oam_corruption(bool cpu_write){
 if(dma_access_ || !(io_[0x40]&0x80) || ppu_line_>=144 ||
    (io_[0x41]&3)!=2 || ppu_dot_<2 || ppu_dot_>=80)return;
 // The PPU preselects the next pair of OBJ entries after each two-dot
 // entry read. Row n is on the bus from dot (4*n-2) through (4*n+1).
 const unsigned row=(unsigned(ppu_dot_)+2u)/4u;
 if(row==0 || row>=20)return;
 const unsigned offset=row*8u;
 const auto word=[&](unsigned at){return uint16_t(oam_[at]|(unsigned(oam_[at+1])<<8));};
 const auto put=[&](unsigned at,uint16_t w){oam_[at]=uint8_t(w);oam_[at+1]=uint8_t(w>>8);};
 const uint16_t a=word(offset),b=word(offset-8),c=word(offset-4);
 const uint16_t first=cpu_write ? uint16_t(((a^c)&(b^c))^c) : uint16_t(b|(a&c));
 std::array<uint8_t,6> prev{};
 for(unsigned i=0;i<6;i++)prev[i]=oam_[offset-6+i];
 put(offset,first);
 for(unsigned i=0;i<6;i++)oam_[offset+2+i]=prev[i];
}
#endif
uint8_t Machine::read(uint16_t a)const{
 if(dma_blocks_cpu(a))return 0xff;
#ifndef CIPHER_ENABLE_CGB
 if(!dma_access_ && a>=0xfe00 && a<0xff00)
  const_cast<Machine*>(this)->dmg_oam_corruption(false);
#endif
 if(!dma_access_ && (io_[0x40]&0x80)){
#ifndef CIPHER_ENABLE_CGB
  const bool dmg_mode3_release_hold=dmg_boot_phase_active_ && dmg_stat_read_delay_ && dmg_stat_last_mode_==3 && (io_[0x41]&3)==0;
#else
  const bool dmg_mode3_release_hold=false;
#endif
  if(a>=0x8000&&a<0xa000&&((io_[0x41]&3)==3 || dmg_mode3_release_hold ||
       (!kColorBuild && (io_[0x41]&3)==2 && ppu_dot_>=79)))return 0xff;
  // DMG OAM reads stay blocked throughout mode 2, including its last four
  // dots, even though OAM writes have a distinct late-mode-2 unlock phase.
  // DMG OAM reads also see the final line-rollover dot as inaccessible.
  // The CGB bus ownership path is unchanged.
  if(a>=0xfe00&&a<0xfea0&&(
      ((io_[0x41]&3)>=2 && kColorBuild) ||
      (!kColorBuild && (io_[0x41]&3)>=2) || dmg_mode3_release_hold ||
      (!kColorBuild && ppu_dot_==455 && ppu_line_<144)))return 0xff;
 }
 if(boot_mapped_&&a<0x100)return boot_rom_[a];
 if(kColorBuild && boot_mapped_ && a>=0x200 && a<0x900)return cgb_boot_extra_[a-0x200];
 if(a<0x4000){uint32_t bank=mbc_==1&&mbc1_mode_?(uint32_t(rom_bank_hi_&3)<<(mbc1_multicart_?4:5)):0;return rom_byte(bank,a);}
 if(a<0x8000){uint32_t bank=1;
  if(mbc_==1){
   const unsigned low_bits=mbc1_multicart_?4u:5u;
   const unsigned low_mask=(1u<<low_bits)-1;
   bank=(uint32_t(mbc1_mode_?0:rom_bank_hi_&3)<<low_bits)|(rom_bank_lo_&low_mask);
   if(!(bank&low_mask))++bank;
  }
  if(mbc_==2)bank=rom_bank_lo_&15;
  if(mbc_==3)bank=rom_bank_lo_&127;
  if(mbc_==5)bank=(uint32_t(rom_bank_hi_&1)<<8)|rom_bank_lo_;
  return rom_byte(bank,a-0x4000);
 }
 if(a<0xa000)return color_mode_ && vram_bank_?cgb_vram_extra_[a-0x8000]:vram_[a-0x8000];
 if(a<0xc000){
  if(!ram_enabled_ && mbc_!=0)return 0xff;
  // Cartridge type 0x0F has a real-time clock but no SRAM at all.
  if(mbc_==3&&ram_bank_>=8&&ram_bank_<=12)return (info_.cartridge_type==0x0f||info_.cartridge_type==0x10)?rtc_register(ram_bank_):0xff;
  if(sram_.empty())return 0xff;
  if(mbc_==3&&ram_bank_>=8)return 0xff;
  uint32_t bank=mbc_==1?uint32_t(mbc1_mode_?rom_bank_hi_:0):uint32_t(ram_bank_);
  size_t i=size_t(bank)*0x2000+(a-0xa000);
  if(mbc_==2)return uint8_t(0xf0|sram_[(a-0xa000)&511]);
  // Unconnected SRAM bank/address bits alias the installed memory rather
  // than exposing nonexistent banks as $FF. Also handles 2 KiB SRAM mirroring.
  i%=sram_.size();
  return sram_[i];
 }
 if(a<0xe000)return const_cast<Machine*>(this)->wram_byte(a);
 if(a<0xfe00)return const_cast<Machine*>(this)->wram_byte(a-0x2000);
 if(a<0xfea0)return oam_[a-0xfe00];
 if(a<0xff00)return 0xff;
 if(a==0xffff)return ie_;
 if(a>=0xff80)return hram_[a-0xff80];
 uint8_t r=a-0xff00;
 // DMG unconnected I/O lines float high. These ranges are write-ignored,
 // rather than retaining the last value in the register shadow array.
 if(r==0x03||(r>=0x08&&r<=0x0e))return 0xff;
 if(kColorBuild){
  if(r==0x4c)return 0xff; // KEY0: boot ROM writes only
  if(r==0x4d)return color_mode_?uint8_t(0x7e|(double_speed_?0x80:0)|(speed_prepare_?1:0)):0xff;
  if(r==0x4f)return color_mode_?uint8_t(0xfe|vram_bank_):0xff;
  if(r>=0x51&&r<=0x54)return 0xff;
  if(r==0x55)return color_mode_?(hdma_remaining_?uint8_t((hdma_remaining_-1)&0x7f):uint8_t(io_[0x55])):0xff;
  if(r==0x56){
   if(!color_mode_)return 0xff;
   // Read enable is RP.7:6 = 11; the input line is active LOW.
   // Bits 2..5 are unconnected and read high. RP.0 mirrors the LED drive.
   const bool detect=(infrared_&0xc0)==0xc0 && infrared_sampled_light_;
   return uint8_t(0x3c|infrared_|(detect?0:2));
  }
  if(r==0x68||r==0x6a)return color_mode_?uint8_t(io_[r]|0x40):0xff;
  if(r==0x69||r==0x6b){
   if(!color_mode_)return 0xff;
   if((io_[0x40]&0x80) && (io_[0x41]&3)==3)return 0xff;
   const uint8_t index=io_[r-1]&63;
   return (r==0x69?cgb_bg_pal_:cgb_obj_pal_)[index];
  }
  if(r==0x6c)return color_mode_?uint8_t(0xfe|obj_priority_):0xff;
  if(r==0x70)return color_mode_?uint8_t(0xf8|(io_[0x70]&7)):0xff;
  if(r>=0x72 && r<=0x74)return color_mode_?io_[r]:0xff;
  if(r==0x75)return uint8_t(0x8f|(io_[0x75]&0x70));
  // CGB read-only PCM monitor: low/high nibbles are the instantaneous
  // digital outputs of APU channels 1/2 and 3/4 respectively.
  if(r==0x76)return color_mode_?uint8_t(apu_pcm(0)|(apu_pcm(1)<<4)):0xff;
  if(r==0x77)return color_mode_?uint8_t(apu_pcm(2)|(apu_pcm(3)<<4)):0xff;
 }
 if(r>=0x4c&&r<=0x7f)return 0xff;
 if(r>=0x10&&r<=0x3f)return apu_read(r);
 if(r==0)return raw_joyp();
 if(r==0x02)return color_mode_?uint8_t(0x7c|(io_[r]&0x83)):uint8_t(0x7e|(io_[r]&0x81));
 if(r==4)return uint8_t(div_counter_>>8);
 #ifndef CIPHER_ENABLE_CGB
 if(r==0x41)return uint8_t((io_[r]&~3u)|0x80u|((dmg_boot_phase_active_&&dmg_stat_read_delay_)?dmg_stat_last_mode_:(io_[r]&3)));
#else
 if(r==0x41)return uint8_t(io_[r]|0x80);
#endif
 if(r==0x44)return io_[r];
 if((r>=0x4d&&r<=0x4f)||(r>=0x51&&r<=0x56)||(r>=0x68&&r<=0x6c)||r==0x70)return 0xff;
 if(r==0x07)return uint8_t(io_[r]|0xf8);
 if(r==0x50)return 0xff;
 if(r==0x0f)return uint8_t(io_[r]|0xe0);
 return io_[r];
}
void Machine::write(uint16_t a,uint8_t v){
 if(dma_blocks_cpu(a))return;
#ifndef CIPHER_ENABLE_CGB
 if(!dma_access_ && a>=0xfe00 && a<0xff00)dmg_oam_corruption(true);
#endif
 if(!dma_access_ && (io_[0x40]&0x80)){
#ifndef CIPHER_ENABLE_CGB
  const bool dmg_mode3_release_hold=dmg_boot_phase_active_ && dmg_stat_read_delay_ && dmg_stat_last_mode_==3 && (io_[0x41]&3)==0;
#else
  const bool dmg_mode3_release_hold=false;
#endif
  if(a>=0x8000&&a<0xa000&&((io_[0x41]&3)==3 || dmg_mode3_release_hold))return;
  // The same late-mode-2 OAM bus opening applies to CPU writes.
  if(a>=0xfe00&&a<0xfea0&&((io_[0x41]&3)>=2 || dmg_mode3_release_hold) &&
     !(!kColorBuild && (io_[0x41]&3)==2 && ppu_dot_>=76))return;
 }
 if(a<0x8000){
  if(!mbc_)return;
  // MBC2 decodes address bit A8 *throughout* $0000-$3FFF, not just
  // one $2000 subrange. A8=0 enables RAM; A8=1 selects ROM bank.
  if(mbc_==2 && a<0x4000){
   if(a&0x0100){uint8_t bank=v&15;rom_bank_lo_=bank?bank:1;}
   else ram_enabled_=(v&15)==10;
   return;
  }
  if(a<0x2000){ram_enabled_=((v&15)==10);return;}
  if(a<0x4000){if(mbc_==5){if(a<0x3000)rom_bank_lo_=v;else rom_bank_hi_=v&1;}
    else if(mbc_==2){if(a&0x100)rom_bank_lo_=uint8_t((v&15)?(v&15):1);}
    else rom_bank_lo_=uint8_t((v&(mbc_==1?31:127))? (v&(mbc_==1?31:127)):1);
    return;
  }
  if(a<0x6000){if(mbc_==1)rom_bank_hi_=v&3;else if(mbc_==5){
   const bool rumble_cart=info_.cartridge_type>=0x1c && info_.cartridge_type<=0x1e;
   rumble_active_=rumble_cart && (v&8)!=0;
   ram_bank_=rumble_cart?(v&7):(v&15);
  }else if(mbc_==3)ram_bank_=v&15;return;}
  if(mbc_==1)mbc1_mode_=bool(v&1);
  if(mbc_==3){if(!rtc_latch_previous_&&(v&1)){rtc_snapshot_={rtc_s_,rtc_m_,rtc_h_,uint8_t(rtc_days_),uint8_t(((rtc_days_>>8)&1)|(rtc_halt_?0x40:0)|(rtc_carry_?0x80:0))};rtc_latched_=true;}rtc_latch_previous_=v&1;}
  return;
 }
 if(a<0xa000){(color_mode_ && vram_bank_?cgb_vram_extra_:vram_)[a-0x8000]=v;return;}
 if(a<0xc000){if(ram_enabled_ || mbc_==0){
    if(mbc_==3&&ram_bank_>=8&&ram_bank_<=12){if(info_.cartridge_type==0x0f||info_.cartridge_type==0x10)rtc_write(ram_bank_,v);return;}
    if(mbc_==3&&ram_bank_>=8)return;
    if(sram_.empty())return;
    if(mbc_==2){sram_[(a-0xa000)&511]=v&15;return;}
    uint32_t bank=mbc_==1?uint32_t(mbc1_mode_?rom_bank_hi_:0):uint32_t(ram_bank_);
    size_t i=size_t(bank)*0x2000+a-0xa000;
    sram_[i%sram_.size()]=v;
   }return;}
 if(a<0xe000){wram_byte(a)=v;return;}
 if(a<0xfe00){wram_byte(a-0x2000)=v;return;}
 if(a<0xfea0){oam_[a-0xfe00]=v;return;}
 if(a<0xff00)return;
 if(a==0xffff){ie_=v;return;}
 if(a>=0xff80){hram_[a-0xff80]=v;return;}
 uint8_t r=a-0xff00;
 if(r==0x03||(r>=0x08&&r<=0x0e))return;
 if(kColorBuild){
  if(r==0x4c){if(!key0_locked_){key0_=v;color_mode_=(v&4)==0;obj_priority_=color_mode_?0:1;}return;}
  if(r==0x4d){if(color_mode_)speed_prepare_=(v&1)!=0;return;}
  if(r==0x4f){if(color_mode_)vram_bank_=v&1;return;}
  if(r==0x50){if(v){boot_mapped_=false;key0_locked_=true;
#ifdef CIPHER_ENABLE_CGB
   if(dmg_compat_palette_>=0 && !color_mode_)apply_dmg_compat_palette();
#endif
  }io_[r]=v;return;}
  if(r==0x51){if(color_mode_)hdma_source_=(hdma_source_&0x00f0)|(uint16_t(v)<<8);return;}
  if(r==0x52){if(color_mode_)hdma_source_=(hdma_source_&0xff00)|(v&0xf0);return;}
  if(r==0x53){if(color_mode_)hdma_destination_=uint16_t(0x8000|((uint16_t(v)&0x1f)<<8)|(hdma_destination_&0xf0));return;}
  if(r==0x54){if(color_mode_)hdma_destination_=uint16_t(0x8000|(hdma_destination_&0x1f00)|(v&0xf0));return;}
  if(r==0x55){
   if(!color_mode_)return;
   if(hdma_hblank_ && hdma_remaining_){
    if(!(v&0x80)){
     // A CPU cannot normally write during an active 32-dot block; a
     // cancellation request observed mid-block stops AFTER the block.
     if(hdma_bytes_in_block_)hdma_cancel_requested_=true;
     else {io_[0x55]=uint8_t(0x80|((hdma_remaining_-1)&0x7f));hdma_hblank_=false;hdma_remaining_=0;}
    }
    return;
   }
   hdma_remaining_=(v&0x7f)+1;
   hdma_cancel_requested_=false;
   hdma_hblank_=(v&0x80)!=0 && (io_[0x40]&0x80);
   io_[0x55]=uint8_t((hdma_remaining_-1)&0x7f);
   if(!hdma_hblank_)hdma_block();
   return;
  }
  if(r==0x56){if(color_mode_)infrared_=v&0xc1;return;}
  if(r==0x68||r==0x6a){if(color_mode_)io_[r]=v&0xbf;return;}
  if(r==0x69||r==0x6b){
   if(!color_mode_)return;
   const uint8_t index=io_[r-1]&63;
   if(!((io_[0x40]&0x80)&&((io_[0x41]&3)==3)))
    (r==0x69?cgb_bg_pal_:cgb_obj_pal_)[index]=v;
   if(io_[r-1]&0x80)io_[r-1]=uint8_t(0x80|((index+1)&63));
   return;
  }
  if(r==0x6c){if(color_mode_ && !key0_locked_)obj_priority_=v&1;return;}
  if(r==0x70){if(color_mode_){io_[r]=v&7;wram_bank_=(v&7)?(v&7):1;}return;}
  if(r>=0x72 && r<=0x74){if(color_mode_)io_[r]=v;return;}
  if(r==0x75){io_[r]=v&0x70;return;}
 }
 if((r>=0x4c&&r<=0x7f)&&r!=0x50)return;
 if(r>=0x10&&r<=0x3f){apu_write(r,v);return;}
 if(r==0){uint8_t old=raw_joyp();io_[0]=uint8_t((io_[0]&0xcf)|(v&0x30));uint8_t now=raw_joyp();if((old&uint8_t(~now))&15)request_interrupt(4);return;}
 if(r==4){divider_reset();return;}
 if(r==5){
  // Writes on the *reload* T-cycle are ignored; writes during the four
  // preceding overflow-delay clocks cancel the pending reload/IRQ.
  if(tima_just_reloaded_)return;
  io_[r]=v;tima_reload_=-1;return;
 }
 if(r==6){
  io_[r]=v;
  // The TMA latch also drives TIMA during the actual reload cycle.
  if(tima_just_reloaded_)io_[5]=v;
  return;
 }
 if(r==7){bool old=timer_input();io_[r]=v&7;if(old&&!timer_input())timer_falling_edge();return;}
 if(r==0x0f){io_[r]=v&31;return;}
 if(r==0x02){
  // CGB SC.1 selects the 262144 Hz internal serial clock (16 CPU T-cycles
  // per bit); monochrome hardware does not expose this selection bit.
  io_[r]=v&(color_mode_?0x83:0x81);
  if(v&0x80){
   serial_transmitted_=io_[0x01];serial_shift_=io_[0x01];serial_bits_=0;
   serial_output_high_=(serial_shift_&0x80)!=0;
   serial_countdown_=(v&1)?(color_mode_&&(v&2)?16:512):-1;
  }else serial_countdown_=-1;
  return;
 }
 if(r==0x40){
  bool was=bool(io_[r]&0x80);
  // On CGB, disabling the window itself resets the frame's latched
  // WY=LY condition, even while LCD output remains enabled.
  if(color_mode_ && (io_[r]&0x20) && !(v&0x20))cgb_window_y_triggered_=false;
  io_[r]=v;
#ifndef CIPHER_ENABLE_CGB
  // DMG window trigger is cleared on an LCD power transition, but not
  // when merely toggling the window-enable bit.
  if(was!=bool(v&0x80))dmg_window_y_triggered_=false;
  if(was!=bool(v&0x80))dmg_boot_phase_active_=false;
#endif
  // HBlank DMA cannot await a new HBlank once LCD output is disabled.
  // Complete the remaining blocks as continuous VRAM DMA.
  if(kColorBuild && was && !(v&0x80) && hdma_hblank_ && hdma_remaining_){
   hdma_hblank_=false;
   if(!hdma_bytes_in_block_)hdma_block();
  }
#ifdef CIPHER_ENABLE_CGB
  // Preserve the complete CP28 CGB LCD power-transition path verbatim.
  if(was&&!(v&0x80)){ppu_dot_=0;ppu_line_=0;ppu_pixel_x_=0;ppu_sprite_count_=0;ppu_window_used_=false;cgb_window_y_triggered_=false;ppu_invalidate_cgb_fetch();io_[0x44]=0;io_[0x41]&=0xfc;window_line_=0;stat_line_=false;screen_.fill(0xffffffffu);}else if(!was&&(v&0x80)){ppu_dot_=0;ppu_line_=0;ppu_pixel_x_=0;ppu_sprite_count_=0;ppu_window_used_=false;cgb_window_y_triggered_=false;ppu_invalidate_cgb_fetch();io_[0x44]=0;io_[0x41]=(io_[0x41]&0xfc)|2;update_stat();}return;
#else
  if(was&&!(v&0x80)){
   dmg_poweron_delay_=0;
   dmg_first_lcd_scanline_=false;
   ppu_dot_=0;ppu_line_=0;ppu_pixel_x_=0;ppu_sprite_count_=0;ppu_window_used_=false;cgb_window_y_triggered_=false;ppu_invalidate_cgb_fetch();io_[0x44]=0;io_[0x41]&=0xfc;window_line_=0;stat_line_=false;screen_.fill(0xffffffffu);
  }else if(!was&&(v&0x80)){
   dmg_poweron_delay_=0;
   // The LY=LYC bit was retained while the comparator clock was stopped.
   // If it is still true when the LCD restarts, no new rising comparator
   // edge occurred; do not invent a fresh STAT interrupt on LCDC enable.
   const bool retained_match=(io_[0x41]&4)!=0;
   const bool new_match=io_[0x45]==0;
   if(retained_match && new_match && (io_[0x41]&0x40))stat_line_=true;
   ppu_dot_=0;ppu_line_=0;ppu_pixel_x_=0;ppu_sprite_count_=0;ppu_window_used_=false;cgb_window_y_triggered_=false;ppu_invalidate_cgb_fetch();io_[0x44]=0;
   dmg_first_lcd_scanline_=true;
   io_[0x41]&=0xfc; // DMG first OAM scan reports mode 0.
   update_stat();
  }
  return;
#endif
 }
 if(r==0x41){
  // DMG STAT write-edge qualification. Clearing every STAT interrupt-select
  // bit can still produce a momentary interrupt pulse (the STAT-write quirk).
  // When a write selects a real source, however, use that source's actual
  // mode/coincidence state via update_stat(), not a second fabricated
  // all-sources pulse. Otherwise enabling HBlank/OAM/LYC while the source
  // is inactive leaves IF pending too early (GBMicrotest hardware probes).
  // This models the observed source-level edge; asynchronous pin glitches
  // still need independent electrical-level investigation.
#ifndef CIPHER_ENABLE_CGB
  const unsigned stat_mode = io_[0x41] & 3;
  const bool stat_write_source = (stat_mode == 0 || stat_mode == 1 ||
      (stat_mode == 2 && ppu_dot_ >= 4) || io_[0x44] == io_[0x45]);
  const bool no_sources_selected = (v & 0x78) == 0;
  if ((io_[0x40] & 0x80) && !stat_line_ && no_sources_selected && stat_write_source)
    request_interrupt(1);
#endif
#ifndef CIPHER_ENABLE_CGB
  // The DMG mode-2 STAT interrupt source is clocked by the PPU mode edge.
  // Enabling OAM-only IRQ selection in the middle of mode 2 must not
  // manufacture a new mode-entry edge. Other sources still update.
  const bool defer_oam_select=(io_[r]&0x20)==0 && (v&0x78)==0x20 && (io_[r]&3)==2;
#else
  const bool defer_oam_select=false;
#endif
  io_[r]=(io_[r]&7)|(v&0x78);
  if(defer_oam_select){
    io_[r]&=uint8_t(~0x20u);
    update_stat();
    io_[r]|=0x20;
  }else update_stat();
  return;
 }
 if(r==0x44)return;
 if(r==0x50){if(v)boot_mapped_=false;io_[r]=v;return;}
 if(r==0x45){io_[r]=v;update_stat();return;}
 if(r==0x46){
  io_[r]=v;
  // CPU writes occur at T=3 of the writing machine cycle. Counting its
  // final T plus the *next four* T-clocks keeps M=1 accessible; the new
  // transfer owns the bus from M=2, as in Mooneye oam_dma_start.
  // The already-running transfer continues during restart setup.
  oam_dma_pending_src_=v;
  oam_dma_start_delay_=5;
  return;
 }
 if((r>=0x4d&&r<=0x4f)||(r>=0x51&&r<=0x56)||(r>=0x68&&r<=0x6c)||r==0x70)return;
 io_[r]=v;
}
void Machine::request_interrupt(uint8_t bit){io_[0x0f]|=uint8_t(1u<<bit);}
uint8_t Machine::debug_read(uint16_t a)const{auto* m=const_cast<Machine*>(this);bool previous=m->dma_access_;m->dma_access_=true;uint8_t result=read(a);m->dma_access_=previous;return result;}
void Machine::debug_write(uint16_t a,uint8_t v){bool previous=dma_access_;dma_access_=true;write(a,v);dma_access_=previous;}
void Machine::debug_cpu(CipherCpuRegisters& r)const{r={cpu_.pc,cpu_.sp,cpu_.a,cpu_.f,cpu_.b,cpu_.c,cpu_.d,cpu_.e,cpu_.h,cpu_.l,uint8_t(cpu_.ime),uint8_t(cpu_.halted),cycles_};}
bool Machine::timer_input() const {
 static constexpr int bits[4]={9,3,5,7};
 return (io_[7]&4)&&((div_counter_>>bits[io_[7]&3])&1);
}
// DIV resets also clock TIMA on a falling selected timer bit; CGB STOP
// speed-switches reset the same divider (not only FF04 writes).
void Machine::divider_reset(){
 const bool old_timer=timer_input();
 const bool old_apu=(div_counter_&(double_speed_?0x2000:0x1000))!=0;
 div_counter_=0;io_[4]=0;
 if(old_timer&&!timer_input())timer_falling_edge();
 if(old_apu)apu_sequence_step();
}
void Machine::timer_falling_edge(){
 if(tima_reload_>=0 || tima_just_reloaded_)return;
 if(++io_[5]==0)tima_reload_=4;
}
void Machine::timer_tick(){
 // The reload phase is a single T-cycle, distinct from the delay itself.
 tima_just_reloaded_=false;
 if(tima_reload_>=0&&--tima_reload_==0){
  io_[5]=io_[6];request_interrupt(2);tima_reload_=-1;
  tima_just_reloaded_=true;
 }
 bool before=timer_input();
 ++div_counter_;
 if(before&&!timer_input())timer_falling_edge();
}
uint8_t Machine::rtc_register(uint8_t bank)const {
 if(bank<8||bank>12)return 0xff;
 if(rtc_latched_)return rtc_snapshot_[bank-8];
 switch(bank){case 8:return rtc_s_;case 9:return rtc_m_;case 10:return rtc_h_;case 11:return uint8_t(rtc_days_);default:return uint8_t(((rtc_days_>>8)&1)|(rtc_halt_?0x40:0)|(rtc_carry_?0x80:0));}
}
void Machine::rtc_write(uint8_t bank,uint8_t v){
 switch(bank){case 8:rtc_s_=v%60;break;case 9:rtc_m_=v%60;break;case 10:rtc_h_=v%24;break;case 11:rtc_days_=(rtc_days_&0x100)|v;break;case 12:rtc_days_=(rtc_days_&0xff)|((v&1)<<8);rtc_halt_=v&0x40;rtc_carry_=v&0x80;break;default:break;}
}
void Machine::rtc_second(){
 if(rtc_halt_)return;
 if(++rtc_s_>=60){rtc_s_=0;if(++rtc_m_>=60){rtc_m_=0;if(++rtc_h_>=24){rtc_h_=0;++rtc_days_;if(rtc_days_>511){rtc_days_=0;rtc_carry_=true;}}}}
}
int Machine::serial_data_out() const {
 // The link output follows each shifted bit; it retains the last transmitted
 // bit when the transfer finishes, as on the physical serial output pin.
 return serial_output_high_?1:0;
}
void Machine::serial_shift_bit(int incoming_bit){
 if(!(io_[2]&0x80) || serial_bits_>=8)return;
 const bool sent=(serial_shift_&0x80)!=0;
 serial_shift_=uint8_t((serial_shift_<<1)|(incoming_bit?1:0));
 if(++serial_bits_==8){
  serial_output_high_=sent;
  io_[1]=serial_shift_;
  io_[2]&=uint8_t(~0x80u);
  serial_countdown_=-1;
  request_interrupt(3);
  if(serial_.size()<8192)serial_.push_back(char(serial_transmitted_));
 }else serial_output_high_=(serial_shift_&0x80)!=0;
}
int Machine::serial_external_edge(int incoming_bit){
 // SC.7 begins a transfer; SC.0=0 requests externally supplied clock.
 // A pulse cannot advance an internally clocked transfer or an idle port.
 if(!(io_[2]&0x80) || (io_[2]&1))return 0;
 serial_shift_bit(incoming_bit);
 return 1;
}
void Machine::serial_tick(){
#ifndef CIPHER_ENABLE_CGB
 // Unlike the transfer-relative countdown, the DMG serial clock has a
 // free-running 512-T oscillator, aligned to power-on and not to SC writes.
 // This clock is independent of DIV resets. In STOP, tick() does not call
 // serial_tick(), so the oscillator correctly remains frozen.
 dmg_serial_phase_=uint16_t((dmg_serial_phase_+1u)&511u);
 if(dmg_serial_phase_==0 && (io_[2]&0x81)==0x81)
  serial_shift_bit(serial_input_high_);
#else
 if(serial_countdown_<0 || --serial_countdown_>0)return;
 serial_shift_bit(serial_input_high_);
 if(serial_countdown_>=0)
  serial_countdown_=color_mode_&&(io_[2]&2)?16:512;
#endif
}
void Machine::dma_tick(){
#ifndef CIPHER_ENABLE_CGB
 dmg_oam_dma_end_hold_=false;
#endif
 // A write to FF46 does not copy OAM byte zero immediately. Its next four
 // T-cycles form the startup/restart interval (1 DMG machine cycle). If a
 // transfer was already in progress it continues until the new latch wins.
 const bool start_pending=oam_dma_start_delay_>0;
 if(oam_dma_active_ && ++oam_dma_phase_==4){
  oam_dma_phase_=0;
  bool previous=dma_access_;dma_access_=true;
  uint16_t from=uint16_t((uint16_t(oam_dma_src_)<<8)+oam_dma_offset_);
#ifndef CIPHER_ENABLE_CGB
  // The DMG OAM-DMA source multiplexer does not select the CPU's OAM/IO
  // page when FF46 is set to FE or FF. Those two source pages continue
  // the work-RAM echo, sourcing DE00 and DF00 instead. CPU reads at
  // FE00 and FF00 retain their normal OAM/I/O meanings.
  if(from>=0xfe00)from=uint16_t(from-0x2000);
#endif
  oam_[oam_dma_offset_]=read(from);
  dma_access_=previous;
  if(++oam_dma_offset_>=160){
   oam_dma_active_=false;
#ifndef CIPHER_ENABLE_CGB
   dmg_oam_dma_end_hold_=true;
#endif
  }
 }
 if(start_pending && --oam_dma_start_delay_==0){
  oam_dma_src_=oam_dma_pending_src_;
  oam_dma_offset_=0;
  oam_dma_phase_=0;
  oam_dma_active_=true;
 }
}

namespace {
constexpr size_t kRtcSaveBytes=16;
constexpr uint64_t kRtcDaySeconds=86400;
constexpr uint64_t kRtcPeriodSeconds=512*kRtcDaySeconds;
}
uint64_t Machine::rtc_unix_now() const {
 if(rtc_time_override_)return rtc_override_time_;
 const std::time_t now=std::time(nullptr);
 return now>0 ? static_cast<uint64_t>(now) : 0;
}
void Machine::rtc_advance_seconds(uint64_t elapsed){
 if(rtc_halt_ || !elapsed)return;
 const uint64_t previous=uint64_t(rtc_days_)*kRtcDaySeconds+
       uint64_t(rtc_h_)*3600u+uint64_t(rtc_m_)*60u+rtc_s_;
 if(elapsed>=kRtcPeriodSeconds)rtc_carry_=true;
 const uint64_t total=previous+(elapsed%kRtcPeriodSeconds);
 if(total>=kRtcPeriodSeconds)rtc_carry_=true;
 const uint64_t wrapped=total%kRtcPeriodSeconds;
 rtc_days_=uint16_t(wrapped/kRtcDaySeconds);
 const unsigned clock=unsigned(wrapped%kRtcDaySeconds);
 rtc_h_=uint8_t(clock/3600u);rtc_m_=uint8_t((clock/60u)%60u);
 rtc_s_=uint8_t(clock%60u);
}
void Machine::rtc_catch_up_since(uint64_t saved_at){
 if(!loaded_ || (info_.cartridge_type!=0x0f && info_.cartridge_type!=0x10))return;
 const uint64_t now=rtc_unix_now();
 if(saved_at && now>saved_at)rtc_advance_seconds(now-saved_at);
}
size_t Machine::battery_size()const{
 if(!loaded_)return 0;
 switch(info_.cartridge_type){
  case 0x03:case 0x06:case 0x09:case 0x0d:case 0x13:case 0x1b:case 0x1e:return sram_.size();
  case 0x0f:case 0x10:return sram_.size()+kRtcSaveBytes;
  default:return 0;
 }
}
bool Machine::battery_export(uint8_t* out,size_t n)const{
 if(n!=battery_size()||(!out&&n))return false;
 if(!n)return true;
 if(!sram_.empty())std::copy(sram_.begin(),sram_.end(),out);
 if(n>sram_.size()){
  uint8_t* p=out+sram_.size();
  p[0]='C';p[1]='G';p[2]='R';p[3]='T';p[4]=1;
  p[5]=rtc_s_;p[6]=rtc_m_;p[7]=rtc_h_;p[8]=uint8_t(rtc_days_);
  p[9]=uint8_t(((rtc_days_>>8)&1)|(rtc_halt_?0x40:0)|(rtc_carry_?0x80:0));
  p[10]=uint8_t(rtc_subticks_);p[11]=uint8_t(rtc_subticks_>>8);
  p[12]=uint8_t(rtc_subticks_>>16);p[13]=uint8_t(rtc_subticks_>>24);
  p[14]=0;p[15]=0;
 }
 return true;
}
bool Machine::battery_import(const uint8_t* in,size_t n){
 const size_t expected=battery_size();
 const bool raw_rtc=(expected>sram_.size() && n==sram_.size()); // legacy RAM-only .sav
 if((n!=expected&&!raw_rtc)||(!in&&n))return false;
 if(n>sram_.size()){
  const uint8_t* p=in+sram_.size();
  if(p[0]!='C'||p[1]!='G'||p[2]!='R'||p[3]!='T'||p[4]!=1)return false;
 }
 if(!sram_.empty())std::copy(in,in+sram_.size(),sram_.begin());
 if(n>sram_.size()){
  const uint8_t* p=in+sram_.size();
  rtc_s_=p[5]%60;rtc_m_=p[6]%60;rtc_h_=p[7]%24;rtc_days_=uint16_t(p[8]|((p[9]&1)<<8));
  rtc_halt_=(p[9]&0x40)!=0;rtc_carry_=(p[9]&0x80)!=0;
  rtc_subticks_=uint32_t(p[10])|(uint32_t(p[11])<<8)|(uint32_t(p[12])<<16)|(uint32_t(p[13])<<24);
  rtc_subticks_%=4194304u;rtc_latched_=false;
 }
 return true;
}
void Machine::hdma_block(){
 // One VRAM DMA burst is 16 bytes across 32 LCD dots (8 M-cycles).  Scheduling a
 // block does not instantly expose all 16 bytes of its contents.
 if(!hdma_remaining_ || hdma_bytes_in_block_)return;
 hdma_bytes_in_block_=16;
 hdma_dot_phase_=0;
 hdma_cpu_stall_+=(double_speed_?16u:8u)*4u;
}
void Machine::hdma_dot_tick(){
 if(!hdma_bytes_in_block_)return;
 if(++hdma_dot_phase_<4)return;
 hdma_dot_phase_=0;
 for(unsigned i=0;i<2;i++){
  const uint16_t a=hdma_source_;
  const bool prior=dma_access_;dma_access_=true;
  const uint8_t byte=(a>=0x8000 && a<0xa000)?0xff:read(a);
  dma_access_=prior;
  (vram_bank_?cgb_vram_extra_:vram_)[hdma_destination_&0x1fff]=byte;
  hdma_source_=uint16_t(hdma_source_+1);
  hdma_destination_=uint16_t(0x8000|((hdma_destination_+1)&0x1fff));
 }
 hdma_bytes_in_block_-=2;
 if(!hdma_bytes_in_block_){
  if(hdma_remaining_)--hdma_remaining_;
  if(hdma_cancel_requested_){
   io_[0x55]=hdma_remaining_?uint8_t(0x80|((hdma_remaining_-1)&0x7f)):0xff;
   hdma_remaining_=0;hdma_hblank_=false;hdma_cancel_requested_=false;
  }else{
   io_[0x55]=hdma_remaining_?uint8_t((hdma_remaining_-1)&0x7f):0xff;
   if(hdma_remaining_ && !hdma_hblank_)hdma_block();
  }
 }
}
void Machine::tick(unsigned n,bool clock_frozen){
 for(unsigned i=0;i<n;i++){
  uint16_t old_div=div_counter_;
  // CGB RP receiver latches the optical input on the internal clock edge.
  // A host implementation supplies whether external IR light is present.
  if(color_mode_)infrared_sampled_light_=infrared_input_light_;
  // In STOP (including CGB speed switch settling), DIV and the CPU-clocked
  // serial shifter are stopped. The physical LCD dot clock continues.
  if(!clock_frozen && !cpu_.stopped){timer_tick();serial_tick();}
  if(double_speed_)dma_tick();
  // The CGB CPU divider and serial port speed up, but LCD and APU clock
  // remain at their original physical frequency.
  if(!double_speed_ || (++lcd_clock_divider_&1)==0){
   // On CGB double speed, OAM DMA follows CPU machine cycles (twice the
   // byte rate per LCD dot), unlike the PPU and APU, which keep LCD time.
   if(!double_speed_)dma_tick();
   apu_tick(old_div);hdma_dot_tick();ppu_tick();++ppu_cycles_;
   if(++rtc_subticks_==4194304){rtc_subticks_=0;rtc_second();}
  }
  ++cycles_;
#ifdef CIPHER_DMG_TICK_TRACE
  // Track T1..T4 of the CPU transaction driving this clock. During STOP
  // and DMA-generated clocks these fields describe the most recent bus
  // transaction; no fabricated CPU bus read is implied.
  if(dmg_trace_bus_phase_<4)++dmg_trace_bus_phase_;
  // Diagnostic-only 1-T-clock observation. No writes to emulated state, and
  // this code does not exist in production GB/GBC builds. The CSV captures
  // post-dot signal levels; tcycle is the number of elapsed CPU clocks.
  struct TraceOutput {
    std::FILE* file=nullptr;
    uint64_t begin=0,end=0;
    TraceOutput(){
      const char* path=std::getenv("CIPHER_DMG_TTRACE_FILE");
      if(!path || !*path)return;
      if(const char* start=std::getenv("CIPHER_DMG_TTRACE_START"))begin=std::strtoull(start,nullptr,0);
      if(const char* stop=std::getenv("CIPHER_DMG_TTRACE_END"))end=std::strtoull(stop,nullptr,0);
      file=std::fopen(path,"w");
      if(file)std::fputs("tcycle,pc,a,ime,halted,ly,ppu_line,dot,stat_mode,stat_irq_line,if,ie,pixel_x,transfer_end,bus_kind,bus_addr,bus_phase,bus_sampled,bus_value,irq_at_instruction_poll\n",file);
    }
    ~TraceOutput(){if(file)std::fclose(file);}
  };
  static TraceOutput out;
  if(out.file && cycles_>=out.begin && (out.end==0 || cycles_<=out.end)){
    std::fprintf(out.file,"%llu,%04x,%02x,%d,%d,%u,%d,%d,%u,%d,%02x,%02x,%d,%d,%c,%04x,%u,%d,%02x,%02x\n",
      static_cast<unsigned long long>(cycles_),cpu_.pc,cpu_.a,int(cpu_.ime),int(cpu_.halted),
      unsigned(io_[0x44]),ppu_line_,ppu_dot_,unsigned(io_[0x41]&3),int(stat_line_),
      unsigned(io_[0x0f]&31),unsigned(ie_&31),ppu_pixel_x_,ppu_transfer_end_,
      dmg_trace_bus_op_,dmg_trace_bus_addr_,dmg_trace_bus_phase_,
      int(dmg_trace_bus_sampled_),unsigned(dmg_trace_bus_value_),
      unsigned(dmg_trace_irq_at_poll_));
    if(cycles_==out.end)std::fflush(out.file);
  }
#endif
 }
}
void Machine::run_cycles(uint32_t n){if(!loaded_)return;uint64_t target=cycles_+n;while(cycles_<target){if(speed_switch_pause_){const unsigned work=unsigned(std::min<uint64_t>(speed_switch_pause_,target-cycles_));speed_switch_pause_-=work;tick(work,true);
    if(!speed_switch_pause_)speed_switch_lcd_lock_mode_=-1;
    continue;}if(hdma_cpu_stall_){const auto work=std::min<uint64_t>(hdma_cpu_stall_,target-cycles_);hdma_cpu_stall_-=unsigned(work);tick(unsigned(work));continue;}cpu_bus_tcycles_=0;unsigned consumed=execute();if(cpu_bus_tcycles_<consumed)tick(consumed-cpu_bus_tcycles_);}}
void Machine::run_frame(){if(!loaded_)return;uint64_t target=ppu_cycles_+70224;while(ppu_cycles_<target){if(speed_switch_pause_){const unsigned work=std::min(speed_switch_pause_,256u);speed_switch_pause_-=work;tick(work,true);
    if(!speed_switch_pause_)speed_switch_lcd_lock_mode_=-1;
    continue;}if(hdma_cpu_stall_){const unsigned work=std::min(hdma_cpu_stall_,64u);hdma_cpu_stall_-=work;tick(work);continue;}cpu_bus_tcycles_=0;unsigned consumed=execute();if(cpu_bus_tcycles_<consumed)tick(consumed-cpu_bus_tcycles_);}++frames_;}
}
