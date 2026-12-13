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
// GBX 1.0 cartridge metadata (https://hhug.me/gbx/1.0).
// Only controllers/feature combinations implemented by both cores are accepted.
struct GbxMetadata { uint8_t cart=0, rom_code=0, ram_code=0; uint32_t ram=0; bool multi=false; };
uint32_t be32(const uint8_t* p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
int parse_gbx(const uint8_t* p,size_t n,GbxMetadata& g){
 if(n<4||!std::equal(p+n-4,p+n,"GBX!"))return 0;
 // A bank-aligned raw image may legitimately end in those four bytes.
 if(n%0x4000==0)return 0;
 if(n<0x8000+64||be32(p+n-16)!=64||be32(p+n-12)!=1||be32(p+n-8)!=0)return -2;
 const uint8_t* f=p+n-64; const uint32_t rom=be32(f+8),ram=be32(f+12);
 if(rom!=n-64||rom<0x8000||rom%0x4000||rom>0x800000||f[4]>1||f[5]>1||f[6]>1||f[7])return -2;
 if(std::any_of(f+16,f+48,[](uint8_t v){return v!=0;}))return -5;
 bool rom_ok=false;for(unsigned i=0;i<=8;++i)if(rom_size(uint8_t(i))==rom){g.rom_code=uint8_t(i);rom_ok=true;break;}
 if(!rom_ok)for(unsigned i=0x52;i<=0x54;++i)if(rom_size(uint8_t(i))==rom){g.rom_code=uint8_t(i);rom_ok=true;break;}
 if(!rom_ok)return -2;
 const bool bat=f[4],rumble=f[5],timer=f[6];
 auto tag=[&](const char* id){return std::equal(f,f+4,id);};
 auto standard_ram=[&](){if(!ram)return true;for(unsigned i=1;i<=5;++i)if(ram_size(uint8_t(i))==ram){g.ram_code=uint8_t(i);return true;}return false;};
 if(tag("ROM\0")){
  if(rom!=0x8000||ram>8192||!standard_ram()||rumble||timer||(bat&&!ram))return -5;
  g.cart=ram?(bat?9:8):0;
 }else if(tag("MBC1")||tag("MB1M")){
  g.multi=tag("MB1M");if(rom>0x200000||(g.multi&&rom!=0x100000)||ram>32768||!standard_ram()||rumble||timer||(bat&&!ram))return -5;
  g.cart=ram?(bat?3:2):1;
 }else if(tag("MBC2")){
  if(rom>0x40000||ram!=512||rumble||timer)return -5;
  g.cart=bat?6:5;
 }else if(tag("MBC3")){
  if(rom>0x200000||ram>32768||!standard_ram()||rumble||(timer&&!bat)||(bat&&!ram&&!timer))return -5;
  g.cart=timer?(ram?0x10:0x0f):(ram?(bat?0x13:0x12):0x11);
 }else if(tag("MBC5")){
  if(ram>(rumble?65536u:131072u)||!standard_ram()||timer||(bat&&!ram))return -5;
  g.cart=uint8_t((rumble?0x1c:0x19)+(ram?(bat?2:1):0));
 }else return -5;
 g.ram=ram;return 1;
}
// Wisdom Tree: full 32 KiB address-latched ROM mapping. Published
// detection convention uses an in-ROM manufacturer marker (space or NUL).
constexpr uint8_t kWisdomTree=0x80, kHuC1=0x81, kSachen1=0x82, kNtOld1=0x83;
// NT old type 1 swaps bank-select lines B1/B2 and B3/B4.
uint8_t nt_old1_bank(uint8_t v){return uint8_t((v&0xe1)|((v&2)<<1)|((v&4)>>1)|((v&8)<<1)|((v&16)>>1));}
// Documented raw single-cart identification, not a patch to game code.
// hhugboy CartDetection.cpp distinguishes an older patched dump at $8001.
// Limit this metadata fallback to the observed 256 KiB, no-RAM cartridge.
bool nt_old1(const uint8_t* p,size_t n){
 static constexpr uint8_t title[]={'R','O','C','K','M','A','N',' ','9','9',0,0,0,0,0,0};
 if(n!=0x40000||!std::equal(std::begin(title),std::end(title),p+0x134)||p[0x147]!=1||p[0x148]!=3||p[0x149]!=0||p[0x8001]==0xb7||(p[0x144]=='M'&&p[0x145]=='K'))return false;
 uint8_t check=0;for(unsigned a=0x134;a<0x14d;++a)check=uint8_t(check-p[a]-1);
 return check==p[0x14d];
}
// Some unlicensed MBC1 cartridges place a bank-selection routine inside
// the header. In this documented layout $147-$149 is LD ($2000),A, not
// a cartridge type, ROM size and RAM size. Never modify those ROM bytes.
bool mbc1_code_header(const uint8_t* p,size_t n){
 static constexpr uint8_t marker[]={'S','O','N','I','C','5'};
 if(n!=0x40000||!std::equal(std::begin(marker),std::end(marker),p+0x134))return false;
 if(p[0x147]!=0xea||p[0x148]!=0||p[0x149]!=0x20||p[0x14a]!=0xd1||p[0x14b]!=0xf1||p[0x14c]!=0xc9)return false;
 unsigned logo=0;for(unsigned a=0x104;a<0x134;++a)logo+=p[a];
 uint8_t check=0;for(unsigned a=0x134;a<0x14d;++a)check=uint8_t(check-p[a]-1);
 return logo==5446&&check==p[0x14d];
}
// Sachen MMC1 swaps A0/A6 and A1/A4 in the header page.
uint16_t sachen_address(uint16_t a){
 if((a&0xff00)!=0x0100)return a;
 return uint16_t((a&~0x53u)|((a&1)<<6)|((a&2)<<3)|((a&0x10)>>3)|((a&0x40)>>6));
}
// Identify the scrambled Nintendo header plus the alternate Sachen logo.
// Require a valid decoded header checksum to avoid ordinary ROM false positives.
bool sachen1(const uint8_t* p,size_t n){
 if(n<0x8000||n>0x400000||n%0x4000)return false;
 unsigned raw=0,normal=0,alternate=0;
 for(unsigned a=0x104;a<0x134;++a){raw+=p[a];normal+=p[sachen_address(a)];alternate+=p[sachen_address(a+0x80)];}
 if(raw==5446||normal!=5446||(alternate!=5542&&alternate!=7484))return false;
 uint8_t check=0;for(unsigned a=0x134;a<0x14d;++a)check=uint8_t(check-p[sachen_address(a)]-1);
 return check==p[sachen_address(0x14d)];
}
bool wisdom_tree(const uint8_t* p,size_t n){
 if(n<0x8000 || n%0x8000 || n>0x800000)return false;
 if(p[0x147]==0xc0 && p[0x14a]==0xd1)return true;
 if(n<=0x8000 || p[0x147]!=0 || p[0x148]!=0)return false;
 const uint8_t marker[]={'W','I','S','D','O','M',' ','T','R','E','E'};
 const uint8_t zero_marker[]={'W','I','S','D','O','M',0,'T','R','E','E'};
 return std::search(p,p+n,marker,marker+sizeof(marker))!=p+n ||
        std::search(p,p+n,zero_marker,zero_marker+sizeof(zero_marker))!=p+n;
}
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
 GbxMetadata gbx;const int gbx_status=parse_gbx(p,n,gbx);if(gbx_status<0)return gbx_status;
 const bool explicit_cart=gbx_status==1;if(explicit_cart)n-=64;
 if(n<0x8000||n>64u*1024u*1024u||n%0x4000)return -2;
 const bool sam=!explicit_cart&&sachen1(p,n);
 const bool code_header=!explicit_cart&&!sam&&mbc1_code_header(p,n);
 auto header=[&](uint16_t a){return p[sam?sachen_address(a):a];};
 uint8_t cflag=code_header?0:header(0x143);
 if(cflag==0xc0 && !kColorBuild)return -3;
 uint8_t mbc=detect_mbc(explicit_cart?gbx.cart:p[0x147]);
 if(explicit_cart){}
 else if(sam)mbc=kSachen1;
 else if(code_header)mbc=1;
 else if(wisdom_tree(p,n))mbc=kWisdomTree;
 else if(nt_old1(p,n))mbc=kNtOld1;
 // FF is also abused by unlicensed dumps: require a plausible ROM/RAM header.
 else if(p[0x147]==0xff && rom_size(p[0x148]) && rom_size(p[0x148])<=n && p[0x149]<=3)mbc=kHuC1;
#ifdef CIPHER_ENABLE_CGB
 if(!explicit_cart&&!sam&&p[0x147]==0x22)mbc=7;
#endif
 if(!explicit_cart&&!sam&&p[0x147]==0xfe)mbc=0xfe;
 if(mbc==0xff)return -5;
 uint32_t size=rom_size(header(0x148));if(!explicit_cart&&!sam&&!code_header&&size&&n<size)return -2;
 // Cartridge hardware determines whether a RAM chip exists. Header $0149 alone
 // must not create SRAM on ROM-only or RTC-only cartridge variants.
 const uint8_t cart=explicit_cart?gbx.cart:(code_header?1:header(0x147));
 const bool has_external_ram=(cart==0x02||cart==0x03||cart==0x08||cart==0x09||
   cart==0x10||cart==0x12||cart==0x13||cart==0x1a||cart==0x1b||cart==0x1d||cart==0x1e
   ||mbc==kHuC1||mbc==0xfe
 );
 uint32_t ram=explicit_cart?gbx.ram:(mbc==2?512:(has_external_ram&&!sam?ram_size(header(0x149)):0));
#ifdef CIPHER_ENABLE_CGB
 if(mbc==7)ram=256;
#endif
 std::shared_ptr<const std::vector<uint8_t>> nextrom;std::vector<uint8_t> nextram;
 try {nextrom=std::make_shared<const std::vector<uint8_t>>(p,p+n);nextram.resize(ram,0);}catch(...){return -4;}
 CipherRomInfo info{};unsigned count=code_header?6:((cflag==0x80||cflag==0xc0)?11:16);
 for(unsigned i=0;i<count;i++){unsigned char c=header(0x134+i);if(!c)break;info.title[i]=c>=32&&c<=126?char(c):'_';}
 info.cartridge_type=cart;info.rom_size_code=explicit_cart?gbx.rom_code:(code_header?3:header(0x148));info.ram_size_code=explicit_cart?gbx.ram_code:(code_header?0:header(0x149));info.rom_bytes=uint32_t(n);info.ram_bytes=ram;
 // MBC1M (four-in-one) cartridges contain four repeated 48-byte logo
 // blocks at the start of their 256 KiB sub-cartridges. They wire the
 // lower ROM bank register as four bits, rather than standard MBC1's five.
 // Compare header data, rather than bundling copyrighted logo bytes.
 bool multicart=explicit_cart&&gbx.multi;
 if(!explicit_cart&&mbc==1 && n==64u*0x4000u){
  unsigned nonzero=0;
  for(size_t i=0;i<48;i++)if(p[0x104+i])++nonzero;
  multicart=nonzero>=10;
  for(unsigned i=1;multicart && i<4;i++){
   for(size_t j=0;j<48;j++)if(p[i*16u*0x4000u+0x104+j]!=p[0x104+j]){multicart=false;break;}
  }
 }
 rom_.swap(nextrom);sram_.swap(nextram);info_=info;mbc_=mbc;
#ifdef CIPHER_ENABLE_CGB
 if(mbc_==7)std::fill(sram_.begin(),sram_.end(),0xff);

#endif
 huc3_=HuC3Device{};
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
#ifdef CIPHER_ENABLE_CGB
 extra_oam_.fill(0);
#endif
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
 ram_enabled_=false;mbc1_mode_=false;sachen_mux_=0;sachen_boot_reads_=boot_installed_?0:49;
 nt_base_=0;nt_bank_mask_=31;nt_swap_=false;
 if(mbc_==kWisdomTree)rom_bank_lo_=0;
 if(mbc_==kHuC1)ram_enabled_=true;
#ifdef CIPHER_ENABLE_CGB
 mbc7_.reset();
#endif
 huc3_.reset();
 rumble_active_=false;
 // Boot-bypass divider phase: CGB uses a distinct native/compatibility
 // handoff. Compatibility $2678 accounts for this interpreter's read
 // sampling phase; real supplied boot ROMs start from zero below.
 div_counter_=kColorBuild?(color_mode_?0x1ea0:0x2678):0xabcc;tima_reload_=-1;tima_just_reloaded_=false;
 dma_access_=false;oam_dma_active_=false;oam_dma_src_=0;oam_dma_pending_src_=0;oam_dma_offset_=0;oam_dma_phase_=0;oam_dma_start_delay_=0;
#ifndef CIPHER_ENABLE_CGB
 dmg_oam_dma_end_hold_=false;dmg_oam_dma_source_read_=false;
 dmg_oam_dma_cpu_write_pending_=false;dmg_oam_dma_cpu_write_data_=0;
#else
 cgb_oam_dma_cpu_write_pending_=false;cgb_oam_dma_cpu_write_data_=0;
 cgb_dma_bank_pending_=0;cgb_dma_bank_value_=0;
#endif
 serial_countdown_=-1;
#ifdef CIPHER_ENABLE_CGB
 serial_clock_high_=false;
#endif
 serial_bits_=0;serial_shift_=0;serial_transmitted_=0;serial_input_high_=true;serial_output_high_=true;
#ifndef CIPHER_ENABLE_CGB
 // The boot-bypassed DMG CPU starts with DIV=$ABCC; its independent serial
 // clock has the same initial oscillator phase. An actual boot ROM starts
 // both clocks from power-on phase zero, without tying serial to DIV writes.
 dmg_serial_phase_=boot_installed_?0u:0x01ccu;
#endif

 // Manual reset preserves battery-backed MBC3 clock contents; load() initializes a new clock.
#ifdef CIPHER_ENABLE_CGB
 cgb_palette_release_dot_=cgb_oam_release_dot_=0;
#endif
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
 if(kColorBuild && loaded_ && !color_mode_ && !boot_installed_){
  // CGB boot ROM finishes in a different register state in DMG mode.
  auto header=[&](uint16_t a){return (*rom_)[mbc_==kSachen1?sachen_address(a):a];};
  const bool nintendo=header(0x14b)==1 || (header(0x14b)==0x33 && header(0x144)==0x30 && header(0x145)==0x31);
  uint8_t sum=0;if(nintendo)for(unsigned i=0x134;i<=0x143;++i)sum+=header(i);
  cpu_.b=sum;cpu_.d=0;cpu_.e=8;cpu_.h=(sum==0x43||sum==0x58)?0x99:0;cpu_.l=(sum==0x43||sum==0x58)?0x1a:0x7c;
 }
 boot_mapped_=boot_installed_;
 // The Sachen MMC1 boot logo is presented from the alternate address page.
 // Preserve the expanded tile bytes that a monochrome bootstrap leaves in VRAM.
 // Generate them from cartridge data, never from a title-specific check table.
 if(loaded_ && mbc_==kSachen1 && !boot_mapped_){
  unsigned dst=0x10;
  for(uint16_t a=0x184;a<0x1b4;++a){
   const uint8_t glyph=(*rom_)[sachen_address(a)];
   for(unsigned shift:{4u,0u}){
    const uint8_t nib=(glyph>>shift)&15;uint8_t expanded=0;
    for(unsigned bit=0;bit<4;++bit)if(nib&(1u<<bit))expanded|=uint8_t(3u<<(2*bit));
    vram_[dst++]=expanded;vram_[dst++]=0;vram_[dst++]=expanded;vram_[dst++]=0;
   }
  }
 }
 io_[0]=0xcf;io_[0x0f]=0x01;io_[0x04]=uint8_t(div_counter_>>8);io_[0x40]=0x91;io_[0x41]=0x85;io_[0x46]=0xff;
 io_[0x4d]=0;io_[0x4f]=0;io_[0x55]=0xff;io_[0x68]=io_[0x6a]=0;io_[0x70]=1;
 io_[0x42]=0;io_[0x43]=0;io_[0x44]=0;io_[0x45]=0;io_[0x47]=0xfc;io_[0x48]=0xff;io_[0x49]=0xff;
 sound_[0]=0x80;sound_[1]=0xbf;sound_[2]=0xf3;sound_[4]=0xbf;
 sound_[6]=0x3f;sound_[9]=0xbf;sound_[0x0a]=0x7f;sound_[0x0b]=0xff;sound_[0x0c]=0x9f;
 sound_[0x0e]=0xbf;sound_[0x10]=0xff;sound_[0x13]=0xbf;
 sound_[0x14]=0x77;sound_[0x15]=0xf3;sound_[0x16]=0x80;
 // The boot tone has already faded at cartridge handoff on DMG and CGB.
 // Preserve NR52's enabled bit without replaying a fresh pulse. Real BIOS
 // execution below still starts from powered-off APU state.
 voices_[0].on=true;voices_[0].volume=0;
#ifdef CIPHER_ENABLE_CGB
 // Mainline CGB boot hands off in VBlank (LY=$90). Model its coarse
 // LCD phase when bypassing BIOS; exact sub-line/divider phase remains
 // unverified. A real BIOS must still execute from LCD-off power-on.
 if(!boot_mapped_){
  ppu_line_=144;ppu_dot_=0;io_[0x44]=144;io_[0x41]=0x81;
  // CGB boot ROM leaves neither joypad group selected; palette index
  // registers remain accessible even after switching to compatibility mode.
  io_[0]=0xff;io_[0x68]=0x88;io_[0x6a]=0x90;
  io_[0x48]=io_[0x49]=0;
 }
#endif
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
 return rom_&&i<rom_->size()?(*rom_)[i]:0xff;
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
#ifdef CIPHER_ENABLE_CGB
bool Machine::cgb_dma_uses_cartridge_bus() const {
 // Invalid high source pages select the external bus, but no readable
 // source device drives a byte. OAM therefore receives open bus (FF).
 return oam_dma_src_<0x80 || (oam_dma_src_>=0xa0 && oam_dma_src_<0xc0) || oam_dma_src_>=0xe0;
}
uint16_t Machine::cgb_cpu_wram_address(uint16_t a) const {
 // CGB-C: the CPU retains WRAM's low twelve address lines while the
 // DMA cartridge address drives the fixed/switchable WRAM bank select.
 // Applies equally to the echo range. VRAM-source DMA has its own bus.
 if(oam_dma_active_ && !dma_access_ && cgb_dma_uses_cartridge_bus())
  return uint16_t(0xc000 | ((oam_dma_src_&0x10)<<8) | (a&0xfff));
 return a>=0xe000?uint16_t(a-0x2000):a;
}
#endif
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
 // IE at FFFF is internally decoded as well (DMG08 stack-wrap fixtures).
 if(a>=0xff00)return false;
 // DMG video RAM and external ROM/WRAM are on distinct buses.
 // Only the selected source bus is occupied. The other bus remains
 // accessible subject to ordinary PPU restrictions. OAM stays owned
 // by DMA; internal I/O, HRAM and IE retain their separate rules.
 // DMG08 Gambatte oamdma_src{F0,FE,FF}00_busyread8000 cases.
 const bool source_vram=oam_dma_src_>=0x80 && oam_dma_src_<0xa0;
 const bool request_vram=a>=0x8000 && a<0xa000;
 if(a<0xfe00 && source_vram!=request_vram)return false;
#else
 // CGB has separate cartridge, VRAM, WRAM and internal I/O paths.
 // OAM DMA owns the selected source bus and OAM, not every CPU address.
 // Native I/O timing remains provisional: a blanket allowance caused
 // regressions in late-sprite and bank-switch fixtures.
 if(!color_mode_ && a>=0xff00 && a<0xff80)return false;
 if(a>=0xff80)return false;
 if(a>=0xfe00 && a<0xfea0)return true;
 // Extra OAM SRAM shares the OAM CPU-access gate during DMA.
 if(a>=0xfea0 && a<0xff00)return true;
 // CPU-local joypad/timer/interrupt/audio I/O does not share the
 // external DMA source bus. Video and bank control arbitration remains
 // provisional until the PPU-side timing is resolved.
 if(a>=0xff00 && a<0xff40)return false;
 // VBK/SVBK are CPU-local control latches. Their effect on the
 // DMA read path is delayed through the byte currently in flight.
 if(a>=0xff00)return a!=0xff46 && a!=0xff4f && a!=0xff70;
 // Invalid source pages leave WRAM and VRAM free, but the external bus remains selected.
 if(cgb_dma_uses_cartridge_bus())return a<0x8000 || (a>=0xa000 && a<0xc000);
 const auto bus=[](uint16_t address){
  if(address>=0x8000 && address<0xa000)return 1;
  if(address>=0xc000)return 2;
  return 0;
 };
 return bus(a)==bus(uint16_t(oam_dma_src_)<<8);
#endif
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
#ifndef CIPHER_ENABLE_CGB
 // CPU boot-ROM reads use the dedicated internal boot-ROM path, not
 // the external cartridge bus selected by OAM DMA. Actual DMA source
 // reads bypass this overlay. Writes retain ordinary DMA arbitration.
 if(boot_mapped_&&a<0x100&&!dmg_oam_dma_source_read_)return boot_rom_[a];
#endif
 if(dma_blocks_cpu(a)){
#ifndef CIPHER_ENABLE_CGB
  // The CPU-side address decoder sees the DMA source address, not
  // its WRAM-echo translation used by the DMA engine. In the FF page
  // this selects internal I/O/HRAM. Keep other source contention on
  // the previous model until the full transfer phase is validated.
  // On DMG, the selected source bus presents the upcoming transfer byte
  // on the last T-cycle before the OAM destination write. Contended CPU
  // reads sample that bus, not the preceding OAM byte. Pages FE/FF retain
  // their separately decoded behavior; earlier phases remain unchanged.
  if(oam_dma_active_ && oam_dma_src_<0xfe &&
     oam_dma_phase_==3 && a<0xfe00){
   // Read the selected source at T3 with the same arbitration bypass
   // and boot-overlay selection as the DMA engine.
   auto* m=const_cast<Machine*>(this);
   const bool old_access=m->dma_access_,old_source=m->dmg_oam_dma_source_read_;
   m->dma_access_=true;m->dmg_oam_dma_source_read_=true;
   const uint16_t from=uint16_t((uint16_t(oam_dma_src_)<<8)+oam_dma_offset_);
   const uint8_t byte=read(from);
   m->dmg_oam_dma_source_read_=old_source;m->dma_access_=old_access;
   return byte;
  }
  if(oam_dma_active_ && oam_dma_src_==0xff && oam_dma_offset_ && a<0xfe00){
   const uint16_t source=uint16_t(0xff00u+oam_dma_offset_-1);
   return read(source); // Always internal FF00..FF9F, so no recursion.
  }
#endif
#ifdef CIPHER_ENABLE_CGB
  // At the CPU sampling edge, a contended cartridge/WRAM read sees
  // the upcoming transfer byte. The CGB-C VRAM conflict samples zero.
  // Earlier phases and invalid high source pages retain open bus.
  if(a<0xfe00 && oam_dma_phase_==3 && oam_dma_src_<0xe0){
   if(oam_dma_src_>=0x80 && oam_dma_src_<0xa0)return 0;
   auto* m=const_cast<Machine*>(this);
   const bool old_access=m->dma_access_;m->dma_access_=true;
   const uint8_t data=read(uint16_t((uint16_t(oam_dma_src_)<<8)+oam_dma_offset_));
   m->dma_access_=old_access;
   return data;
  }
#endif
  return 0xff;
 }
#ifndef CIPHER_ENABLE_CGB
 if(!dma_access_ && a>=0xfe00 && a<0xff00)
  const_cast<Machine*>(this)->dmg_oam_corruption(false);
#endif
 if(!dma_access_ && (io_[0x40]&0x80)){
#ifndef CIPHER_ENABLE_CGB
  const bool dmg_mode3_release_hold=dmg_boot_phase_active_ && dmg_stat_read_delay_ && dmg_stat_last_mode_==3 && (io_[0x41]&3)==0;
#else
  const bool dmg_mode3_release_hold=false;
  const bool cgb_oam_release_hold=(io_[0x41]&3)==0 && ppu_dot_<cgb_oam_release_dot_;
#endif
  if(a>=0x8000&&a<0xa000&&((io_[0x41]&3)==3 || dmg_mode3_release_hold ||
       (!kColorBuild && (io_[0x41]&3)==2 && ppu_dot_>=79)))return 0xff;
  // DMG OAM reads stay blocked throughout mode 2, including its last four
  // dots, even though OAM writes have a distinct late-mode-2 unlock phase.
  // DMG OAM reads also see the final line-rollover dot as inaccessible.
  // CGB OAM also retains a separate release edge after mode 3.
  if(a>=0xfe00&&a<0xfea0&&(
      ((io_[0x41]&3)>=2 && kColorBuild) ||
#ifdef CIPHER_ENABLE_CGB
      cgb_oam_release_hold ||
#endif
      (!kColorBuild && (io_[0x41]&3)>=2) || dmg_mode3_release_hold ||
      (!kColorBuild && ppu_dot_==455 && ppu_line_<144)))return 0xff;
 }
#ifdef CIPHER_ENABLE_CGB
 if(boot_mapped_&&a<0x100)return boot_rom_[a];
#endif
 if(kColorBuild && boot_mapped_ && a>=0x200 && a<0x900)return cgb_boot_extra_[a-0x200];
 if(a<0x8000 && mbc_==kSachen1){
  // During physical bootstrap, the cartridge initially holds A7 high.
  // Approximate the 49 A15 edges using external ROM reads (as in MAME).
  if(boot_mapped_ && !dma_access_ && sachen_boot_reads_<49)++sachen_boot_reads_;
  const uint16_t offset=sachen_address(uint16_t(a|((boot_mapped_&&sachen_boot_reads_<49)?0x80:0)));
  const uint8_t outer=rom_bank_hi_&sachen_mux_;
  const uint8_t bank=(a&0x4000)?uint8_t(outer|(rom_bank_lo_&~sachen_mux_)):outer;
  return rom_byte(bank,offset&0x3fff);
 }
 if(a<0x8000 && mbc_==kNtOld1){
  const unsigned inner=nt_swap_?nt_old1_bank(rom_bank_lo_):rom_bank_lo_;
  return rom_byte(nt_base_+((a&0x4000)?(inner&nt_bank_mask_):0),a&0x3fff);
 }
 if(a<0x8000 && mbc_==kWisdomTree)return rom_byte(uint32_t(rom_bank_lo_)*2+(a>>14),a&0x3fff);
 if(a<0x4000){uint32_t bank=mbc_==1&&mbc1_mode_?(uint32_t(rom_bank_hi_&3)<<(mbc1_multicart_?4:5)):0;return rom_byte(bank,a);}
 if(a<0x8000){uint32_t bank=1;
  if(mbc_==1){
   const unsigned low_bits=mbc1_multicart_?4u:5u;
   const unsigned low_mask=(1u<<low_bits)-1;
   // BANK2 drives the upper ROM address lines in both modes. Mode only
   // gates BANK2 in the lower window. BANK1 zero decoding occurs before
   // MBC1M disconnects bit 4 (a write of $10 can select sub-bank zero).
   const unsigned low=rom_bank_lo_&31;
   bank=(uint32_t(rom_bank_hi_&3)<<low_bits)|((low?low:1)&low_mask);

  }
  if(mbc_==kHuC1)bank=rom_bank_lo_&63;
  if(mbc_==2)bank=rom_bank_lo_&15;
  if(mbc_==3)bank=rom_bank_lo_&127;
#ifdef CIPHER_ENABLE_CGB
  if(mbc_==7)bank=rom_bank_lo_&127;
#endif
  if(mbc_==0xfe)bank=rom_bank_lo_&127;
  if(mbc_==5)bank=(uint32_t(rom_bank_hi_&1)<<8)|rom_bank_lo_;
  return rom_byte(bank,a-0x4000);
 }
 if(a<0xa000)return color_mode_ && vram_bank_?cgb_vram_extra_[a-0x8000]:vram_[a-0x8000];
 if(a<0xc000){
  if(mbc_==kHuC1 && !ram_enabled_)return uint8_t(0xc0|unsigned(infrared_input_light_));
#ifdef CIPHER_ENABLE_CGB
  if(mbc_==7)return ram_enabled_&&mbc7_.gate?mbc7_.read(a):0xff;
#endif
  if(mbc_==0xfe){if(huc3_.select==0||huc3_.select==10)return sram_.empty()?0xff:sram_[(size_t(ram_bank_)*0x2000+a-0xa000)%sram_.size()];return huc3_.read(infrared_input_light_);}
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
#ifdef CIPHER_ENABLE_CGB
 if(a<0xfe00)return const_cast<Machine*>(this)->wram_byte(cgb_cpu_wram_address(a));
#else
 if(a<0xe000)return const_cast<Machine*>(this)->wram_byte(a);
 if(a<0xfe00)return const_cast<Machine*>(this)->wram_byte(a-0x2000);
#endif
 if(a<0xfea0)return oam_[a-0xfe00];
 if(a<0xff00){
#ifndef CIPHER_ENABLE_CGB
  // DMG unused OAM decoder returns zero while the OAM bus is free.
  // During DMA or modes 2/3 the bus is blocked; corruption is handled above.
  return ((io_[0x40]&0x80) && (io_[0x41]&3)>=2)?0xff:0;
#else
  // CGB-C extra OAM: A3/A4 are not decoded. LCD access timing
  // and other CGB revisions remain to be characterized.
  return extra_oam_[(a&~0x18)-0xfea0];
#endif
 }
 if(a==0xffff)return ie_;
 if(a>=0xff80)return hram_[a-0xff80];
 uint8_t r=a-0xff00;
 // DMG unconnected I/O lines float high. These ranges are write-ignored,
 // rather than retaining the last value in the register shadow array.
 if(r==0x03||(r>=0x08&&r<=0x0e))return 0xff;
 if(kColorBuild){
  if(r==0x4c)return 0xff; // KEY0: boot ROM writes only
  if(r==0x4d)return color_mode_?uint8_t(0x7e|(double_speed_?0x80:0)|(speed_prepare_?1:0)):0xff;
  if(r==0x4f)return uint8_t(0xfe|vram_bank_);
  if(r>=0x51&&r<=0x54)return 0xff;
  if(r==0x55)return color_mode_?(hdma_remaining_?uint8_t((hdma_remaining_-1)&0x7f):uint8_t(io_[0x55])):0xff;
  if(r==0x56){
   if(!color_mode_)return 0xff;
   // Read enable is RP.7:6 = 11; the input line is active LOW.
   // Bits 2..5 are unconnected and read high. RP.0 mirrors the LED drive.
   const bool detect=(infrared_&0xc0)==0xc0 && infrared_sampled_light_;
   return uint8_t(0x3c|infrared_|(detect?0:2));
  }
  if(r==0x68||r==0x6a)return uint8_t(io_[r]|0x40);
  if(r==0x69||r==0x6b){
   if(!color_mode_)return 0xff;
#ifdef CIPHER_ENABLE_CGB
   if(cgb_palette_cpu_blocked())return 0xff;
#else
   if((io_[0x40]&0x80) && (io_[0x41]&3)==3)return 0xff;
#endif
   const uint8_t index=io_[r-1]&63;
   return (r==0x69?cgb_bg_pal_:cgb_obj_pal_)[index];
  }
  if(r==0x6c)return color_mode_?uint8_t(0xfe|obj_priority_):0xff;
  if(r==0x70)return color_mode_?uint8_t(0xf8|(io_[0x70]&7)):0xff;
  if(r==0x72 || r==0x73)return io_[r];
  if(r==0x74)return color_mode_?io_[r]:0xff;
  if(r==0x75)return uint8_t(0x8f|(io_[0x75]&0x70));
  // CGB read-only PCM monitor: low/high nibbles are the instantaneous
  // digital outputs of APU channels 1/2 and 3/4 respectively.
  if(r==0x76)return uint8_t(apu_pcm(0)|(apu_pcm(1)<<4));
  if(r==0x77)return uint8_t(apu_pcm(2)|(apu_pcm(3)<<4));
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
 if(r==0x44){
#ifdef CIPHER_ENABLE_CGB
  // At VBlank entry the LY readback becomes visible before the STAT
  // comparator/mode/IRQ edge. Keep the internal LY latch unchanged so
  // writes to LYC/STAT cannot prematurely sample the new readback value.
  // Two dots is the minimal validated relative separation in this core;
  // the absolute CGB oscillator phase still needs hardware verification.
  if(ppu_line_==143 && ppu_dot_>=454)return 144;
#endif
  return io_[r];
 }
 if((r>=0x4d&&r<=0x4f)||(r>=0x51&&r<=0x56)||(r>=0x68&&r<=0x6c)||r==0x70)return 0xff;
 if(r==0x07)return uint8_t(io_[r]|0xf8);
 if(r==0x50)return 0xff;
 if(r==0x0f)return uint8_t(io_[r]|0xe0);
 return io_[r];
}
void Machine::write(uint16_t a,uint8_t v){
 if(dma_blocks_cpu(a)){
#ifndef CIPHER_ENABLE_CGB
  // Experimental DMG bus drive: the CPU write data can affect the DMA
  // destination at T3 without writing the blocked CPU target address.
  if(oam_dma_active_ && oam_dma_phase_==3 && a<0xfe00){
   dmg_oam_dma_cpu_write_pending_=true;
   dmg_oam_dma_cpu_write_data_=v;
  }
#else
  // CGB-C: cartridge and VRAM contention can corrupt the OAM byte,
  // without writing the requested CPU address. WRAM remains driven by
  // its DMA read path; keep its existing no-write behavior.
  if(oam_dma_phase_==3 && a<0xfe00 && (oam_dma_src_<0xc0 || oam_dma_src_>=0xe0)){
   cgb_oam_dma_cpu_write_pending_=true;
   cgb_oam_dma_cpu_write_data_=v;
  }
#endif
  return;
 }
#ifndef CIPHER_ENABLE_CGB
 if(!dma_access_ && a>=0xfe00 && a<0xff00)dmg_oam_corruption(true);
#endif
 if(!dma_access_ && (io_[0x40]&0x80)){
#ifndef CIPHER_ENABLE_CGB
  const bool dmg_mode3_release_hold=dmg_boot_phase_active_ && dmg_stat_read_delay_ && dmg_stat_last_mode_==3 && (io_[0x41]&3)==0;
#else
  const bool dmg_mode3_release_hold=false;
  const bool cgb_oam_release_hold=(io_[0x41]&3)==0 && ppu_dot_<cgb_oam_release_dot_;
#endif
  if(a>=0x8000&&a<0xa000&&((io_[0x41]&3)==3 || dmg_mode3_release_hold))return;
  // The same late-mode-2 OAM bus opening applies to CPU writes.
  if(a>=0xfe00&&a<0xfea0&&((io_[0x41]&3)>=2 || dmg_mode3_release_hold
#ifdef CIPHER_ENABLE_CGB
      || cgb_oam_release_hold
#endif
      ) &&
     !(!kColorBuild && (io_[0x41]&3)==2 && ppu_dot_>=76))return;
 }
 if(a<0x8000){
  if(mbc_==kSachen1){
   // Outer bank and mux only latch while inner bank bits 4/5 are set.
   if(a<0x2000){if((rom_bank_lo_&0x30)==0x30)rom_bank_hi_=v;}
   else if(a<0x4000)rom_bank_lo_=v?v:1;
   else if(a<0x6000){if((rom_bank_lo_&0x30)==0x30)sachen_mux_=v;}
   return;
  }
  if(mbc_==kNtOld1){
   if(a<0x2000){ram_enabled_=(v&15)==10;return;}
   if(a<0x4000){rom_bank_lo_=v&31;if(!rom_bank_lo_)rom_bank_lo_=1;return;}
   if((a&0xf000)==0x5000){
    switch(a&3){
     case 1: nt_base_=uint8_t((v&63)*2);rom_bank_lo_=1;break;
     case 2: switch(v&15){case 8:nt_bank_mask_=15;break;case 12:nt_bank_mask_=7;break;case 14:nt_bank_mask_=3;break;case 15:nt_bank_mask_=1;break;default:nt_bank_mask_=31;break;}break;
     case 3: nt_swap_=(v&16)!=0;break;
     default:break; // unknown register, not modelled
    }
   }
   return;
  }
  if(mbc_==kWisdomTree){rom_bank_lo_=uint8_t(a);return;}
  if(mbc_==kHuC1){
   if(a<0x2000)ram_enabled_=(v!=0x0e);
   else if(a<0x4000)rom_bank_lo_=v&63;
   else if(a<0x6000)ram_bank_=v&3;
   return;
  }
#ifdef CIPHER_ENABLE_CGB
  if(mbc_==7){if(a<0x2000)ram_enabled_=(v&15)==10;else if(a<0x4000)rom_bank_lo_=v&127;else if(a<0x6000)mbc7_.gate=v==0x40;return;}
#endif
  if(mbc_==0xfe){if(a<0x2000)huc3_.select=v&15;else if(a<0x4000)rom_bank_lo_=v&127;else if(a<0x6000)ram_bank_=v&3;return;}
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
 if(a<0xc000){
   if(mbc_==kHuC1 && !ram_enabled_){infrared_=v&1;return;}
#ifdef CIPHER_ENABLE_CGB
   if(mbc_==7){if(ram_enabled_&&mbc7_.gate)mbc7_.write(a,v,sram_);return;}
#endif
   if(mbc_==0xfe){if(huc3_.select==10 && !sram_.empty())sram_[(size_t(ram_bank_)*0x2000+a-0xa000)%sram_.size()]=v;else huc3_.write(v);return;}
   if(ram_enabled_ || mbc_==0){
    if(mbc_==3&&ram_bank_>=8&&ram_bank_<=12){if(info_.cartridge_type==0x0f||info_.cartridge_type==0x10)rtc_write(ram_bank_,v);return;}
    if(mbc_==3&&ram_bank_>=8)return;
    if(sram_.empty())return;
    if(mbc_==2){sram_[(a-0xa000)&511]=v&15;return;}
    uint32_t bank=mbc_==1?uint32_t(mbc1_mode_?rom_bank_hi_:0):uint32_t(ram_bank_);
    size_t i=size_t(bank)*0x2000+a-0xa000;
    sram_[i%sram_.size()]=v;
   }return;}
#ifdef CIPHER_ENABLE_CGB
 if(a<0xfe00){wram_byte(cgb_cpu_wram_address(a))=v;return;}
#else
 if(a<0xe000){wram_byte(a)=v;return;}
 if(a<0xfe00){wram_byte(a-0x2000)=v;return;}
#endif
 if(a<0xfea0){oam_[a-0xfe00]=v;return;}
 if(a<0xff00){
#ifdef CIPHER_ENABLE_CGB
  extra_oam_[(a&~0x18)-0xfea0]=v;
#endif
  return;
 }
 if(a==0xffff){ie_=v;return;}
 if(a>=0xff80){hram_[a-0xff80]=v;return;}
 uint8_t r=a-0xff00;
 if(r==0x03||(r>=0x08&&r<=0x0e))return;
 if(kColorBuild){
  if(r==0x4c){if(!key0_locked_){key0_=v;color_mode_=(v&4)==0;obj_priority_=color_mode_?0:1;}return;}
  if(r==0x4d){if(color_mode_)speed_prepare_=(v&1)!=0;return;}
  if(r==0x4f){if(color_mode_){
#ifdef CIPHER_ENABLE_CGB
 if(oam_dma_active_&&!dma_access_){cgb_dma_bank_pending_=1;cgb_dma_bank_value_=v;return;}
#endif
 vram_bank_=v&1;}return;}
  if(r==0x50){if(v){boot_mapped_=false;key0_locked_=true;
#ifdef CIPHER_ENABLE_CGB
   if(dmg_compat_palette_>=0 && !color_mode_)apply_dmg_compat_palette();
#endif
  }io_[r]=v;return;}
  if(r==0x51){if(color_mode_)hdma_source_=(hdma_source_&0x00f0)|(uint16_t(v)<<8);return;}
  if(r==0x52){if(color_mode_)hdma_source_=(hdma_source_&0xff00)|(v&0xf0);return;}
  // Retain all destination counter bits; only the VRAM bus masks them.
  if(r==0x53){if(color_mode_)hdma_destination_=uint16_t((uint16_t(v)<<8)|(hdma_destination_&0xf0));return;}
  if(r==0x54){if(color_mode_)hdma_destination_=uint16_t((hdma_destination_&0xff00)|(v&0xf0));return;}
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
   if(!hdma_hblank_){
    hdma_block();
    // Initial GDMA command costs one additional CPU machine cycle.
    // The 32-dot data burst remains independently clocked; chained
    // blocks do not repay the initial command overhead.
    if(kColorBuild)hdma_cpu_stall_+=4;
   }
   return;
  }
  if(r==0x56){if(color_mode_)infrared_=v&0xc1;return;}
  if(r==0x68||r==0x6a){io_[r]=v&0xbf;return;}
  if(r==0x69||r==0x6b){
   if(!color_mode_)return;
   const uint8_t index=io_[r-1]&63;
#ifdef CIPHER_ENABLE_CGB
   if(!cgb_palette_cpu_blocked())
#else
   if(!((io_[0x40]&0x80)&&((io_[0x41]&3)==3)))
#endif
    (r==0x69?cgb_bg_pal_:cgb_obj_pal_)[index]=v;
   if(io_[r-1]&0x80)io_[r-1]=uint8_t(0x80|((index+1)&63));
   return;
  }
  if(r==0x6c){if(color_mode_ && !key0_locked_)obj_priority_=v&1;return;}
  if(r==0x70){if(color_mode_){
#ifdef CIPHER_ENABLE_CGB
 if(oam_dma_active_&&!dma_access_){cgb_dma_bank_pending_=2;cgb_dma_bank_value_=v;return;}
#endif
 io_[r]=v&7;wram_bank_=(v&7)?(v&7):1;}return;}
  if(r==0x72 || r==0x73){io_[r]=v;return;}
  if(r==0x74){if(color_mode_)io_[r]=v;return;}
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
#ifdef CIPHER_ENABLE_CGB
 // SB is the live shift register, including between link clock edges.
 if(r==0x01){
  io_[r]=v;
  if(io_[2]&0x80){serial_shift_=v;serial_output_high_=(v&0x80)!=0;}
  return;
 }
#endif
 if(r==0x02){
  // CGB SC.1 selects the 262144 Hz internal serial clock (16 CPU T-cycles
  // per bit); monochrome hardware does not expose this selection bit.
  io_[r]=v&(color_mode_?0x83:0x81);
#ifdef CIPHER_ENABLE_CGB
  serial_clock_high_=false;
#endif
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
  if(was!=bool(v&0x80))cgb_palette_release_dot_=cgb_oam_release_dot_=0;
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
#ifdef CIPHER_ENABLE_CGB
bool Machine::cgb_palette_cpu_blocked() const {
 if(!(io_[0x40]&0x80))return false;
 const unsigned mode=io_[0x41]&3;
 // Palette RAM retains its own lock after STAT reports mode 0.
 return mode==3 || (mode==0 && ppu_dot_<cgb_palette_release_dot_);
}
#endif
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
 #ifdef CIPHER_ENABLE_CGB
 const unsigned serial_mask=color_mode_&&(io_[2]&2)?4:128;
 if(div_counter_&serial_mask){
  serial_clock_high_=!serial_clock_high_;
  if(!serial_clock_high_ && (io_[2]&0x81)==0x81)serial_shift_bit(serial_input_high_);
 }
#endif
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
 if(mbc_==0xfe){huc3_.advance(1);return;}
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
#ifdef CIPHER_ENABLE_CGB
 io_[1]=serial_shift_;
#endif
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
 const unsigned half=color_mode_&&(io_[2]&2)?8:256;
 if(div_counter_&(half-1))return;
 serial_clock_high_=!serial_clock_high_;
 if(!serial_clock_high_ && (io_[2]&0x81)==0x81)serial_shift_bit(serial_input_high_);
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
#ifdef CIPHER_ENABLE_CGB
  // CGB OAM DMA cannot source echo RAM, OAM or I/O pages.
  uint8_t data=from>=0xe000?0xff:read(from);
  if(cgb_oam_dma_cpu_write_pending_){
   data=(oam_dma_src_>=0x80 && oam_dma_src_<0xa0)?0:cgb_oam_dma_cpu_write_data_;
   cgb_oam_dma_cpu_write_pending_=false;
  }
  oam_[oam_dma_offset_]=data;
  // Bank selection changes after the current DMA byte is sampled.
  if(cgb_dma_bank_pending_==1)vram_bank_=cgb_dma_bank_value_&1;
  if(cgb_dma_bank_pending_==2){io_[0x70]=cgb_dma_bank_value_&7;wram_bank_=(cgb_dma_bank_value_&7)?(cgb_dma_bank_value_&7):1;}
  cgb_dma_bank_pending_=0;
#else
  dmg_oam_dma_source_read_=true;
  uint8_t data=read(from);
  if(dmg_oam_dma_cpu_write_pending_){
   // Hypothesis: WRAM keeps driving during a write; cartridge/VRAM
   // read driver releases, allowing the CPU data to reach OAM.
   data=oam_dma_src_>=0xc0?uint8_t(data&dmg_oam_dma_cpu_write_data_):dmg_oam_dma_cpu_write_data_;
   dmg_oam_dma_cpu_write_pending_=false;
  }
  oam_[oam_dma_offset_]=data;
  dmg_oam_dma_source_read_=false;
#endif
  dma_access_=previous;
  if(++oam_dma_offset_>=160){
   oam_dma_active_=false;
#ifndef CIPHER_ENABLE_CGB
   dmg_oam_dma_end_hold_=true;
#endif
  }
 }
 if(start_pending && --oam_dma_start_delay_==0){
  #ifndef CIPHER_ENABLE_CGB
  dmg_oam_dma_cpu_write_pending_=false;
#else
  cgb_oam_dma_cpu_write_pending_=false;
#endif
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
 if(loaded_&&mbc_==0xfe){uint64_t now=rtc_unix_now();if(saved_at&&now>saved_at)huc3_.advance(now-saved_at);return;}
 if(!loaded_ || (info_.cartridge_type!=0x0f && info_.cartridge_type!=0x10))return;
 const uint64_t now=rtc_unix_now();
 if(saved_at && now>saved_at)rtc_advance_seconds(now-saved_at);
}
size_t Machine::battery_size()const{
 if(!loaded_)return 0;
 if(mbc_==kHuC1)return sram_.size();
#ifdef CIPHER_ENABLE_CGB
 if(mbc_==7)return sram_.size();
#endif
 if(mbc_==0xfe)return sram_.size()+257;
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
 if(mbc_==0xfe){std::copy(huc3_.mem.begin(),huc3_.mem.end(),out+sram_.size());out[n-1]=huc3_.seconds;return true;}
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
 if(mbc_==0xfe){if(!in || (n!=expected&&n!=sram_.size()))return false;std::copy(in,in+sram_.size(),sram_.begin());if(n==expected){for(unsigned i=0;i<256;i++)huc3_.mem[i]=in[sram_.size()+i]&15;huc3_.seconds=in[n-1]%60;}return true;}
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
  // OAM and CPU-local I/O/HRAM cannot drive the VRAM DMA source bus.
  const uint8_t byte=((a>=0x8000 && a<0xa000) || (kColorBuild && a>=0xfe00))?0xff:read(a);
  dma_access_=prior;
  (vram_bank_?cgb_vram_extra_:vram_)[hdma_destination_&0x1fff]=byte;
  hdma_source_=uint16_t(hdma_source_+1);
  hdma_destination_=kColorBuild ? uint16_t(hdma_destination_+1) : uint16_t(0x8000|((hdma_destination_+1)&0x1fff));
 }
 hdma_bytes_in_block_-=2;
 if(!hdma_bytes_in_block_){
  if(hdma_remaining_)--hdma_remaining_;
  // The full 16-bit counter overflows independently of the physical
  // VRAM address, ending the transfer with the remaining count latched.
  if((kColorBuild && hdma_destination_==0) || hdma_cancel_requested_){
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
