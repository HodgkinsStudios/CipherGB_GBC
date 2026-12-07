// CipherGB — Created by Jacob Hodgkins
// LCD scanline renderer. CP17 adds staged CGB BG/window pixel FIFO.
#include "CoreState.hpp"
#include <algorithm>
#include <array>
namespace cipher {
namespace {
uint32_t dmg_shade(uint8_t palette,uint8_t color){
 static constexpr uint32_t c[4]={0xffe0f8d0,0xff88c070,0xff346856,0xff081820};
 return c[(palette>>(color*2))&3];
}
}
void Machine::update_stat(){
 uint8_t& stat=io_[0x41];
 bool eq=io_[0x44]==io_[0x45];
#ifndef CIPHER_ENABLE_CGB
 // LY reaches zero at dot 4 of line 153, but the STAT coincidence
 // output is blanked for dots 4..7 and resumes LY=0 sampling at dot 8.
 if(ppu_line_==153 && ppu_dot_>=4 && ppu_dot_<8)eq=false;
#endif
#ifndef CIPHER_ENABLE_CGB
 // At the final dot of a visible line the DMG coincidence input observes
 // the next scanline while CPU-visible LY still reports the current line.
 // Keep this separate from the LY register and the mode-2 transition.
 if(ppu_dot_==455 && ppu_line_<143)eq=uint8_t(ppu_line_+1)==io_[0x45];
#endif
#ifndef CIPHER_ENABLE_CGB
 // On a DMG the coincidence comparator does not receive its clock when
 // LCDC.7 is off. STAT.2 retains its last sampled value across LYC writes
 // until the LCD is switched on again.
 if(io_[0x40]&0x80)
#endif
  stat=uint8_t((stat&~4u)|(eq?4:0));
 uint8_t mode=stat&3;
 // On the original DMG, mode-2 STAT selection also participates in the
 // IRQ edge at the instant line 144 begins. VBlank remains CPU-visible
 // mode 1; this is an internal source pulse, not a fake mode-2 transition.
 // Do not extend the pulse through later VBlank lines, and do not assert
 // a second IRQ when another selected STAT source already holds the line.
#ifndef CIPHER_ENABLE_CGB
 const bool dmg_vblank_oam_edge=(mode==1 && ppu_line_==144 && ppu_dot_==0 && (stat&32));
 // On DMG, the OAM interrupt source begins four dots ahead of the
 // CPU-visible mode-2 transition (dot 452, while mode 0 is still shown).
 // At that boundary STAT's OAM source
 // can already assert. Keep the combined line high across line rollover
 // so the same event is never requested twice.
 const bool dmg_before_oam_edge=(mode==0 && ppu_line_<143 && ppu_dot_>=452 && (stat&32));
#else
 const bool dmg_vblank_oam_edge=false;
 const bool dmg_before_oam_edge=false;
#endif
 // LCDC enable on DMG reports mode 0 during the initial 80-dot OAM
 // scan, but that display-status encoding is not a *HBlank* IRQ source.
 // Only the subsequent mode-3 -> mode-0 transition can assert HBlank.
 // Keep coincidence and VBlank/OAM source selection independent.
#ifndef CIPHER_ENABLE_CGB
 const bool dmg_startup_oam_phase=dmg_first_lcd_scanline_ && ppu_line_==0 && ppu_dot_<80;
#else
 const bool dmg_startup_oam_phase=false;
#endif
 bool line=(io_[0x40]&0x80) && (((mode==0)&&(stat&8)&&!dmg_startup_oam_phase)||((mode==1)&&(stat&16))||((mode==2)&&(stat&32))||(eq&&(stat&64))||dmg_vblank_oam_edge||dmg_before_oam_edge);
 if(line&&!stat_line_){
  request_interrupt(1);
#ifndef CIPHER_ENABLE_CGB
  // Capture the assertion T-cycle for the halted CPU interrupt sampler.
  // The IF bit asserts immediately; HALT wake observes the edge on the
  // next qualifying machine-cycle sample (not necessarily on this dot).
  if(dmg_before_oam_edge && ppu_dot_==452)
   dmg_oam_preedge_tcycle_=cycles_;
#endif
 }
 stat_line_=line;
}
int Machine::mode3_length(int ly) const {
 // DMG transfer varies with fine scroll, window start and sprite fetch stalls.
 // This is a scanline timing approximation, not a dot-perfect pixel FIFO.
 int length=172+int(io_[0x43]&7);
 if((io_[0x40]&0x21)==0x21 && ly>=io_[0x4a] && io_[0x4b]<=166)length+=6;
 if(io_[0x40]&2){
  const int height=(io_[0x40]&4)?16:8;
  int matched=0;
  for(int i=0;i<40&&matched<10;i++){
   int y=int(oam_[i*4])-16;
   if(ly>=y&&ly<y+height){
    ++matched;
    int x=int(oam_[i*4+1])-8;
    if(x<160 && x+8>0)length+=6;
   }
  }
 }
 return std::min(289,length);
}
void Machine::ppu_latch_sprites(int ly){
 ppu_sprite_count_=0;
 if(!(io_[0x40]&2))return;
 const int height=(io_[0x40]&4)?16:8;
 // OAM mode-2 scan selects the first ten entries in OAM order, including
 // off-screen X positions. Their coordinates/tiles/attributes are latched.
 for(int i=0;i<40 && ppu_sprite_count_<10;i++){
  const int sy=int(oam_[i*4])-16;
  if(ly>=sy && ly<sy+height){
   ppu_sprites_[ppu_sprite_count_++]={int(oam_[i*4+1])-8,sy,i,oam_[i*4+2],oam_[i*4+3]};
  }
 }
 // DMG OBJ priority: smaller X wins; for equal X, smaller OAM index wins.
 if(!color_mode_ || obj_priority_)std::stable_sort(ppu_sprites_.begin(),ppu_sprites_.begin()+ppu_sprite_count_,
   [](const PpuSprite& a,const PpuSprite& b){return a.x<b.x;});
}
void Machine::ppu_invalidate_cgb_fetch(){
 cgb_fetched_map_=-1;
 cgb_fetched_y_=-1;
 cgb_fetched_window_=false;
 cgb_fetched_attr_=0;
}
void Machine::cgb_fetch_reset(bool window,int x,int ly){
 cgb_fifo_head_=cgb_fifo_count_=0;
 cgb_fetch_phase_=cgb_fetch_stage_=0;
#ifndef CIPHER_ENABLE_CGB
 dmg_bg_push_blocked_=false;
#endif
 cgb_fifo_window_=window;
 const int sx=window?(x+7-int(io_[0x4b])):(x+int(io_[0x43]));
 cgb_fetch_tile_x_=unsigned((sx&255)>>3);
 cgb_fetch_discard_=unsigned(sx&7);
 cgb_fetch_y_=unsigned((window?window_line_:(ly+int(io_[0x42])))&255);
}
void Machine::cgb_fetch_dot(){
#ifndef CIPHER_ENABLE_CGB
 // Tile-map and bitplane reads occupy two dots each; a blocked FIFO push
 // retries each dot until the queue is drained.
 if(!(cgb_fetch_stage_==3 && dmg_bg_push_blocked_)){
#endif
 if(++cgb_fetch_phase_<2)return;
 cgb_fetch_phase_=0;
#ifndef CIPHER_ENABLE_CGB
 }
#endif
 const uint8_t lcdc=io_[0x40];
 switch(cgb_fetch_stage_){
 case 0:{
  const unsigned map_base=cgb_fifo_window_?((lcdc&0x40)?0x1c00:0x1800):((lcdc&8)?0x1c00:0x1800);
  const unsigned index=map_base+((cgb_fetch_y_>>3)*32)+(cgb_fetch_tile_x_&31);
  cgb_tile_=vram_[index];cgb_tile_attr_=cgb_vram_extra_[index];
  cgb_fetch_stage_=1;break;
 }
 case 1:{
  const unsigned tile_y=(cgb_tile_attr_&0x40)?(7-(cgb_fetch_y_&7)):(cgb_fetch_y_&7);
  const int base=(lcdc&0x10)?(int(cgb_tile_)*16):(0x1000+int(int8_t(cgb_tile_))*16);
  cgb_tile_low_=vram_pixel_byte((cgb_tile_attr_>>3)&1,unsigned(base+int(tile_y)*2));
  cgb_fetch_stage_=2;break;
 }
 case 2:{
  const unsigned tile_y=(cgb_tile_attr_&0x40)?(7-(cgb_fetch_y_&7)):(cgb_fetch_y_&7);
  const int base=(lcdc&0x10)?(int(cgb_tile_)*16):(0x1000+int(int8_t(cgb_tile_))*16);
  cgb_tile_high_=vram_pixel_byte((cgb_tile_attr_>>3)&1,unsigned(base+int(tile_y)*2+1));
  cgb_fetch_stage_=3;break;
 }
 default:
  // Fetcher cannot overwrite unread pixels: it waits until FIFO <= 8.
#ifndef CIPHER_ENABLE_CGB
  // The original DMG BG fetcher cannot push a tile while unread BG pixels
  // remain; it waits until the eight-pixel FIFO has drained.
  if(cgb_fifo_count_!=0){dmg_bg_push_blocked_=true;return;}
  dmg_bg_push_blocked_=false;
#else
  if(cgb_fifo_count_>8)return;
#endif
  for(int i=0;i<8;i++){
   const int bit=(cgb_tile_attr_&0x20)?i:7-i;
   const uint8_t raw=uint8_t(((cgb_tile_high_>>bit&1)<<1)|(cgb_tile_low_>>bit&1));
   const unsigned tail=unsigned((cgb_fifo_head_+cgb_fifo_count_)&15);
   cgb_fifo_[tail]={raw,cgb_tile_attr_};++cgb_fifo_count_;
  }
  ++cgb_fetch_tile_x_;cgb_fetch_stage_=0;
  break;
 }
}
void Machine::cgb_obj_fetch_commit(){
 // A fetch consumes a sprite's tile row at the end of its dot-scheduled
 // transfer; subsequent VRAM writes cannot change already-queued pixels.
 if(cgb_obj_fetch_target_<0)return;
 auto& s=ppu_sprites_[unsigned(cgb_obj_fetch_target_)];
 const unsigned height=(io_[0x40]&4)?16:8;
 unsigned row=unsigned(ppu_line_-s.y);
 if(s.attr&0x40)row=height-1-row;
 const unsigned tile=(height==16?(s.tile&0xfe):s.tile)+(row>=8?1:0);
 const unsigned addr=tile*16+(row&7)*2;
 const unsigned bank=(s.attr>>3)&1;
 const uint8_t low=vram_pixel_byte(bank,addr),high=vram_pixel_byte(bank,addr+1);
 for(unsigned j=0;j<8;j++){
  const unsigned bit=(s.attr&0x20)?j:7-j;
  const uint8_t value=uint8_t((((high>>bit)&1)<<1)|((low>>bit)&1));
  s.pixels[j]=value;
  const int x=s.x+int(j);
  if(!value || x<ppu_pixel_x_ || x>=160)continue;
  auto& obj=cgb_obj_fifo_[unsigned(x)&7];
  // With OPRI=0 the lower OAM index wins even when its X is larger;
  // with OPRI=1 the lower X wins, then lower OAM index.
  const int rank=obj_priority_?(s.x+8)*40+s.index:s.index;
  if(obj.position!=x || rank<obj.rank)obj={value,s.attr,x,rank};
 }
 s.fetched=true;
 cgb_obj_fetch_target_=-1;
}
bool Machine::cgb_fifo_next(uint8_t& color,uint8_t& attributes){
 if(cgb_fifo_count_<=0)return false;
 auto pixel=cgb_fifo_[unsigned(cgb_fifo_head_&15)];
 cgb_fifo_head_=(cgb_fifo_head_+1)&15;--cgb_fifo_count_;
 color=pixel.color;attributes=pixel.attr;
 return true;
}
#ifndef CIPHER_ENABLE_CGB
void Machine::dmg_obj_fetch_commit(){
 // A back-to-back OBJ burst still fetches each tile row individually.
 // Latching the entire burst at its final dot lets VRAM writes during
 // an earlier sprite's fetch retroactively change that sprite's pixels.
 // Sprites are ordered by X and then OAM position in the DMG PPU.
 for(int i=0;i<ppu_sprite_count_;++i){
  if(!(dmg_obj_fetch_pending_&(1u<<i)))continue;
  auto& sprite=ppu_sprites_[i];
  // Mode 2 selects the OBJ by its Y/X and OAM index. Tile number and
  // attributes are read later, by the OBJ fetcher in mode 3. This also
  // lets intervening OAM DMA affect a not-yet-fetched OBJ without
  // retroactively moving the scanline's X/Y selection.
  const unsigned oam_index=unsigned(sprite.index)*4;
  sprite.tile=oam_[oam_index+2];
  sprite.attr=oam_[oam_index+3];
  const int height=(io_[0x40]&4)?16:8;
  int py=ppu_line_-sprite.y;
  if(sprite.attr&0x40)py=height-1-py;
  int tile=(height==16)?(sprite.tile&0xfe):sprite.tile;
  if(py>=8){++tile;py-=8;}
  const int index=tile*16+py*2;
  const uint8_t low=vram_[index],high=vram_[index+1];
  for(int px=0;px<8;px++){
   const int bit=(sprite.attr&0x20)?px:7-px;
   sprite.pixels[px]=uint8_t((((high>>bit)&1)<<1)|((low>>bit)&1));
  }
  sprite.fetched=true;
  dmg_obj_fetch_pending_ &= uint16_t(~(1u<<i));
  break;
 }
}
#endif
void Machine::ppu_render_pixel(int y,int x){
 // The 2050-M-cycle CGB speed switch preserves the PPU bus lock from
 // STOP entry. Starting in modes 0/1 deprives the fetcher of VRAM for the
 // entire pause, producing black pixels even while LCD timing continues.
 if(color_mode_ && (speed_switch_lcd_lock_mode_==0 || speed_switch_lcd_lock_mode_==1)){
  screen_[size_t(y)*160+x]=0xff000000u;
  return;
 }
 const uint8_t lcdc=io_[0x40];
 const bool bg_enabled=(lcdc&1)!=0;
#ifndef CIPHER_ENABLE_CGB
 const bool win=bg_enabled && (lcdc&0x20) &&
  dmg_window_y_triggered_ && cgb_fifo_window_;
#else
 const bool win=(color_mode_ || bg_enabled) && (lcdc&0x20) && (color_mode_?cgb_window_y_triggered_:y>=io_[0x4a]) && io_[0x4b]<=166 && x>=int(io_[0x4b])-7;
#endif
 if(win)ppu_window_used_=true;
 const int sx=win?(x+7-int(io_[0x4b])):((x+io_[0x43])&255);
 const int sy=win?window_line_:((y+io_[0x42])&255);
 const uint16_t tilemap=win?((lcdc&0x40)?0x1c00:0x1800):((lcdc&8)?0x1c00:0x1800);
 const unsigned mapindex=tilemap+((sy>>3)*32)+(sx>>3);
 uint8_t attr=0,raw=0;
 if(color_mode_){
  // CGB FIFO pixels were fetched on previous dots, not sampled at output.
  // The FIFO is consumed only when the pixel actually reaches the LCD.
  if(!cgb_fifo_next(raw,attr))return;
 }else{
#ifndef CIPHER_ENABLE_CGB
  // Original GB tiles/bitplanes are sampled on fetch dots, not LCD output.
  if(!cgb_fifo_next(raw,attr))return;
  if(!bg_enabled)raw=0;
#else
  const uint8_t tile=vram_[mapindex];
  const int tilebase=(lcdc&0x10)?(int(tile)*16):(0x1000+int(int8_t(tile))*16);
  const int tilepos=tilebase+int(sy&7)*2;
  const int bit=7-(sx&7);
  raw=bg_enabled?uint8_t((((vram_[tilepos+1]>>bit)&1)<<1)|((vram_[tilepos]>>bit)&1)):0;
#endif
 }
 uint32_t pixel=color_mode_?cgb_color(cgb_bg_pal_,attr&7,raw):
    (kColorBuild?cgb_color(cgb_bg_pal_,0,(io_[0x47]>>(raw*2))&3):dmg_shade(io_[0x47],raw));
 if(color_mode_){
  const auto& obj=cgb_obj_fifo_[unsigned(x)&7];
  if((lcdc&2) && obj.position==x && obj.color){
   const bool bg_priority_enabled=(lcdc&1)!=0;
   if(!bg_priority_enabled || raw==0 || (!(attr&0x80)&&!(obj.attr&0x80)))
    pixel=cgb_color(cgb_obj_pal_,obj.attr&7,obj.color);
  }
 }else {
 if(lcdc&2){
#ifdef CIPHER_ENABLE_CGB
  const int height=(lcdc&4)?16:8;
#endif
  for(int i=0;i<ppu_sprite_count_;i++){
   auto& s=ppu_sprites_[i];
   if(x<s.x||x>=s.x+8)continue;
#ifdef CIPHER_ENABLE_CGB
   int py=y-s.y;
   if(s.attr&0x40)py=height-1-py;
   int sprite_tile=(height==16)?(s.tile&0xfe):s.tile;
   if(py>=8){++sprite_tile;py-=8;}
   const int tileindex=sprite_tile*16+py*2;
   const int px=x-s.x;
   const int sb=(s.attr&0x20)?px:7-px;
   const uint8_t col=uint8_t((((vram_pixel_byte(0,tileindex+1)>>sb)&1)<<1)|((vram_pixel_byte(0,tileindex)>>sb)&1));
#else
   // The DMG fetcher is the only source of OBJ pixels. If LCDC.1 was
   // enabled after the OBJ's left-edge trigger was missed, its row was
   // never fetched: reading VRAM live here would conjure sprite pixels.
   if(!s.fetched)continue;
   const int px=x-s.x;
   const uint8_t col=s.pixels[px];
#endif
   if(!col)continue;
   if(!(s.attr&0x80)||raw==0){
    const uint8_t shade=io_[(s.attr&0x10)?0x49:0x48];
    pixel=kColorBuild?cgb_color(cgb_obj_pal_,(s.attr&0x10)?1:0,(shade>>(col*2))&3):dmg_shade(shade,col);
   }
   break;
  }
 }
 }
 screen_[size_t(y)*160+x]=pixel;
}
void Machine::ppu_tick(){
 if(!(io_[0x40]&0x80))return;
#ifndef CIPHER_ENABLE_CGB
 if(dmg_stat_read_delay_>0)--dmg_stat_read_delay_;
 const uint8_t previous_ppu_mode=io_[0x41]&3;
#endif

#ifndef CIPHER_ENABLE_CGB
 // DMG boot-ROM bypass starts in the post-boot LCD oscillator phase.
 // The first 56 clocks expose mode 1, then 2 clocks of mode 0, before
 // normal mode-2 OAM scanning begins at T=58. Later LCDC restarts use
 // their separate first-scanline path; CGB timing is not modified.
 if(dmg_poweron_delay_>0){
  --dmg_poweron_delay_;
  if(dmg_poweron_delay_==2){io_[0x41]&=uint8_t(~3u);update_stat();}
  else if(dmg_poweron_delay_==0){io_[0x41]=(io_[0x41]&0xfc)|2;update_stat();}
  if((io_[0x41]&3)!=previous_ppu_mode){dmg_stat_last_mode_=previous_ppu_mode;dmg_stat_read_delay_=2;}
  return;
 }
#endif
#ifndef CIPHER_ENABLE_CGB
 const int pixel_x_before_tick=ppu_pixel_x_;
#endif
 ++ppu_dot_;
#ifndef CIPHER_ENABLE_CGB
 // Clock the independent OAM IRQ source at the pre-mode-2 phase.
 // The CPU-visible mode changes only when the scanline rolls over.
 if(ppu_dot_==452 && ppu_line_<143 && (io_[0x41]&3)==0) update_stat();
#endif
#ifndef CIPHER_ENABLE_CGB
 // Release the one-dot DMG mode-2-at-VBlank IRQ source, so a later
 // STAT enable write during VBlank cannot appear to be an OAM event.
 if(ppu_line_==144 && ppu_dot_==1)update_stat();
 // DMG window Y condition latches at the beginning of each visible
 // scanline. The selected row then advances only when window pixels ship.
 if(ppu_dot_==1 && ppu_line_<144 && ppu_line_==io_[0x4a])
  dmg_window_y_triggered_=true;
 // DMG OAM scan visits one entry every two dots, regardless of LCDC.1:
 // disabling OBJ rendering does not disable mode-2 OAM search. This
 // remains true when LCDC.1 is enabled only after mode 2 has ended.
 // A concurrent OAM DMA currently masks the scan bus (approximation).
 if(ppu_line_<144){
  if(ppu_dot_==1)ppu_sprite_count_=0;
  if(((io_[0x41]&3)==2 || dmg_first_lcd_scanline_) && ppu_dot_>=2 &&
     ppu_dot_<=80 && (ppu_dot_&1)==0 && ppu_sprite_count_<10){
   const int i=ppu_dot_/2-1;
   const uint8_t sy=oam_dma_active_?0xff:oam_[i*4];
   const int y=int(sy)-16;
   const int height=(io_[0x40]&4)?16:8;
   if(ppu_line_>=y && ppu_line_<y+height){
    ppu_sprites_[ppu_sprite_count_++]={int(oam_dma_active_?0xff:oam_[i*4+1])-8,
      y,i,uint8_t(oam_dma_active_?0xff:oam_[i*4+2]),
      uint8_t(oam_dma_active_?0xff:oam_[i*4+3])};
   }
  }
 }
#endif
 // In CGB mode OAM scan is interleaved across the 80 mode-2 dots:
 // one entry every two dots, limited to ten matching Y entries. OAM DMA
 // owns the OAM bus during the transfer, yielding $FF to the PPU scan.
 // This avoids the old all-at-dot-80 sprite selection, which could read
 // sprites from DMA bytes that were not available at the scan point.
 if(color_mode_ && ppu_line_<144){
  if(ppu_dot_==1)ppu_sprite_count_=0;
  if(ppu_dot_>=2 && ppu_dot_<=80 && (ppu_dot_&1)==0 &&
     (io_[0x41]&3)==2 && ppu_sprite_count_<10){
   const int i=(ppu_dot_/2)-1;
   const uint8_t sy=(oam_dma_active_ || speed_switch_lcd_lock_mode_==2)?0xff:oam_[i*4];
   const int y=int(sy)-16;
   const int height=(io_[0x40]&4)?16:8;
   if(ppu_line_>=y && ppu_line_<y+height){
    const uint8_t x=oam_dma_active_?0xff:oam_[i*4+1];
    const uint8_t tile=oam_dma_active_?0xff:oam_[i*4+2];
    const uint8_t attr=oam_dma_active_?0xff:oam_[i*4+3];
    ppu_sprites_[ppu_sprite_count_++]={int(x)-8,y,i,tile,attr};
   }
  }
 }
 if(color_mode_ && ppu_dot_==1 && ppu_line_<144 && ppu_line_==io_[0x4a])
  cgb_window_y_triggered_=true;
#ifndef CIPHER_ENABLE_CGB
 // The DMG LY=LYC comparator drops its coincidence output during the
 // scanline rollover phase, before the CPU-visible LY counter increments.
 if(ppu_dot_==455 && ppu_line_<143)io_[0x41]&=uint8_t(~4u);
#endif
 // DMG line 153: LY becomes zero at dot 4 even though mode is still VBlank.
 if(ppu_line_==153&&ppu_dot_==4){io_[0x44]=0;update_stat();}
#ifndef CIPHER_ENABLE_CGB
 if(ppu_line_==153&&ppu_dot_==8)update_stat();
 // The final dot of line 153 exposes mode 0 ahead of line-0 OAM scan.
 if(ppu_line_==153&&ppu_dot_==455){io_[0x41]&=0xfc;update_stat();}
#endif
 if(ppu_line_<144){
  if(ppu_dot_==80){
#ifndef CIPHER_ENABLE_CGB
   // Object eligibility was latched incrementally during mode 2.
   std::stable_sort(ppu_sprites_.begin(),ppu_sprites_.begin()+ppu_sprite_count_,
      [](const PpuSprite& a,const PpuSprite& b){return a.x<b.x;});
#else
   if(!color_mode_)ppu_latch_sprites(ppu_line_);
   else if(obj_priority_){
    std::stable_sort(ppu_sprites_.begin(),ppu_sprites_.begin()+ppu_sprite_count_,
     [](const PpuSprite& a,const PpuSprite& b){return a.x<b.x;});
   }
#endif
   ppu_invalidate_cgb_fetch();
   ppu_pixel_x_=0;
   ppu_window_used_=false;
   ppu_window_stalled_=false;
   ppu_stalled_sprites_=0;
   ppu_stall_ticks_=0;
#ifndef CIPHER_ENABLE_CGB
   dmg_last_obj_tile_=-1;dmg_obj_fetch_pending_=0;
#endif
   if(color_mode_){cgb_obj_fifo_.fill({});cgb_obj_fetch_ticks_=0;cgb_obj_fetch_target_=-1;}
   ppu_transfer_start_=color_mode_?92:(kColorBuild?92+int(io_[0x43]&7):92);
   // For DMG, the live pixel pipeline now directly accounts for OBJ/window
   // stalls. Do not apply a second, speculative sprite budget based on OAM
   // contents at dot 80: the mode-2 latch may have seen earlier values.
   ppu_transfer_end_=kColorBuild?80+mode3_length(ppu_line_):
       252+int(io_[0x43]&7);
   if(color_mode_ || !kColorBuild)cgb_fetch_reset(false,0,ppu_line_);
#ifndef CIPHER_ENABLE_CGB
   // A window with WX<7 starts before the visible left edge, while the
   // background fetcher is still priming. Start its fetch at mode-3 entry
   // rather than restarting an already active fetcher at LCD pixel 0.
   if((io_[0x40]&0x21)==0x21 && dmg_window_y_triggered_ && io_[0x4b]<7){
    cgb_fetch_reset(true,0,ppu_line_);
    ppu_window_stalled_=true;
    // Fetch warmup overlaps the initial BG discard. The remaining
    // delay depends on both the off-left window position and SCX phase.
    ppu_stall_ticks_=std::min(6,1+int(io_[0x4b])+int(io_[0x43]&7));
   }
#endif
   io_[0x41]=(io_[0x41]&0xfc)|3;
   update_stat();
  }
  // The CGB fetcher and OBJ fetcher arbitrate access to the same VRAM
  // pipeline. The CPU-visible mode remains 3 while either is stalled.
  if(color_mode_ && (io_[0x41]&3)==3){
   if(cgb_obj_fetch_ticks_){
    if(!--cgb_obj_fetch_ticks_)cgb_obj_fetch_commit();
   }else{
    cgb_fetch_dot();
    if(ppu_dot_>=ppu_transfer_start_ && ppu_pixel_x_<160){
     if(ppu_stall_ticks_){--ppu_stall_ticks_;}
     else{
      const int x=ppu_pixel_x_;
      const bool win=!cgb_fifo_window_ && (io_[0x40]&0x20) &&
       cgb_window_y_triggered_ && io_[0x4b]<=166 &&
       x>=std::max(0,int(io_[0x4b])-7);
      if(win){
       cgb_fetch_reset(true,x,ppu_line_);
       ppu_window_stalled_=true;
       ppu_stall_ticks_=5; // six-dot restart including trigger dot
      }else{
       if(cgb_fifo_window_ && !(io_[0x40]&0x20))cgb_fetch_reset(false,x,ppu_line_);
       if(cgb_fetch_discard_){
        uint8_t discard=0,attr=0;
        if(cgb_fifo_next(discard,attr))--cgb_fetch_discard_;
       }else if(cgb_fifo_count_){
        int obj_index=-1;
        if(io_[0x40]&2)for(int i=0;i<ppu_sprite_count_;i++){
         const auto& obj=ppu_sprites_[i];
         if(!(ppu_stalled_sprites_&(1u<<i)) && obj.x<160 &&
            (obj.x+8>0 || obj.x==-8) && x==std::max(0,obj.x)){
          obj_index=i;break;
         }
        }
        if(obj_index>=0){
         ppu_stalled_sprites_|=uint16_t(1u<<obj_index);
         cgb_obj_fetch_target_=obj_index;
         const auto& obj=ppu_sprites_[unsigned(obj_index)];
         // Each OBJ costs six dots for its tile transfer plus up to five
         // for background-tile alignment. OAM X=0 has an 11-dot penalty.
#ifdef CIPHER_ENABLE_CGB
         // Off-left objects meet the LCD at x=0, but their fetch phase
         // comes from their physical (unclipped) horizontal coordinate.
         const unsigned sx=cgb_fifo_window_?unsigned(obj.x+7-int(io_[0x4b])):
           unsigned(obj.x+int(io_[0x43]));
#else
         const unsigned sx=cgb_fifo_window_?unsigned(x+7-int(io_[0x4b])):
           unsigned(x+int(io_[0x43]));
#endif
         cgb_obj_fetch_ticks_=obj.x==-8?11:6+std::min(5,std::max(0,6-int(sx&7)));
        }else ppu_render_pixel(ppu_line_,ppu_pixel_x_++);
       }
      }
     }
    }
   }
  }
  // A separate DMG build clocks staged BG tile/bitplane fetches.
#ifndef CIPHER_ENABLE_CGB
  if((io_[0x41]&3)==3 && ppu_dot_>=85 && !dmg_obj_fetch_pending_)
   cgb_fetch_dot();
#endif
  if(!color_mode_){
  if((io_[0x41]&3)==3 && ppu_dot_>=ppu_transfer_start_ && ppu_pixel_x_<160){
   if(ppu_stall_ticks_>0){
    --ppu_stall_ticks_;
#ifndef CIPHER_ENABLE_CGB
    if(dmg_obj_fetch_pending_){
     unsigned pending=0;
     for(unsigned i=0;i<unsigned(ppu_sprite_count_);++i)
      if(dmg_obj_fetch_pending_&(1u<<i))++pending;
     // The final six dots of each OBJ fetch belong to that OBJ alone.
     // Alignment is paid before the first one; complete a row whenever
     // only six dots remain per queued subsequent sprite.
     if(ppu_stall_ticks_==int(6*(pending-1)))dmg_obj_fetch_commit();
    }
#endif
   }
   else {
    int penalty=0;
    const int x=ppu_pixel_x_;
    // Window activation restarts the BG fetcher and discards the old FIFO.
    // WY is a line-triggered latch on CGB, not a simple LY >= WY test.
    const bool start_window=color_mode_ && !cgb_fifo_window_ &&
     (io_[0x40]&0x20) && cgb_window_y_triggered_ && io_[0x4b]<=166 &&
     x>=std::max(0,int(io_[0x4b])-7);
    if(start_window){cgb_fetch_reset(true,x,ppu_line_);ppu_window_stalled_=true;
     ppu_stall_ticks_=5;}
    else if(color_mode_ && cgb_fifo_window_ && !(io_[0x40]&0x20)){
     cgb_fetch_reset(false,x,ppu_line_);
    }
    // A stalled or empty FIFO must not bypass LY/dot bookkeeping below.
    // Otherwise an extreme mid-scanline window change can freeze the LCD.
    bool hold_output=false;
    if(ppu_stall_ticks_>0){--ppu_stall_ticks_;hold_output=true;}
    // The low SCX bits are discarded from the queue before LCD output.
    if(!hold_output && (color_mode_ || !kColorBuild) && cgb_fetch_discard_){
     uint8_t discard=0,attr=0;
     if(cgb_fifo_next(discard,attr))--cgb_fetch_discard_;
     hold_output=true;
    }
    if(!hold_output && (color_mode_ || !kColorBuild) && cgb_fifo_count_==0)hold_output=true;
    if(!hold_output){
    // Sprite tile fetch costs six dots, plus up to five dots while
    // completing the BG fetch for the tile containing its leftmost pixel.
    // Two OBJs in one BG tile only pay the BG wait once. OAM X=0 is an
    // exceptional eleven-dot fetch even though the OBJ is fully off-left.
    // This is DMG-only: the independent CGB core retains its CP24 path.
    if(io_[0x40]&2)for(int i=0;i<ppu_sprite_count_;i++){
     const auto& obj=ppu_sprites_[i];
     if(!(ppu_stalled_sprites_&(1u<<i)) && obj.x<160 && obj.x+8>=0 &&
        x==std::max(0,obj.x)){
      ppu_stalled_sprites_|=uint16_t(1u<<i);
      penalty+=6;
#ifndef CIPHER_ENABLE_CGB
      dmg_obj_fetch_pending_|=uint16_t(1u<<i);
      // Charge BG alignment per *fetched BG tile*, not per overlapping
      // sprite. The first fetch after the line's initial BG pipeline has
      // an additional priming dot, capped at five alignment dots total.
      // Use the un-clipped OBJ X for sub-tile alignment. Off-left OBJs
      // all meet LCD X=0, but enter the fetcher at different phases.
      const bool in_window=(io_[0x40]&0x21)==0x21 && cgb_fifo_window_;
      const int scroll_x=in_window?(obj.x+7-int(io_[0x4b])):
        (obj.x+int(io_[0x43]));
      const int tile=(in_window?0x100:0) |
        ((scroll_x&255)>>3);
      if(tile!=dmg_last_obj_tile_){
       const bool first_obj_tile=dmg_last_obj_tile_==-1;
       dmg_last_obj_tile_=tile;
       // Six OBJ-transfer dots plus a tile-relative BG wait of 0..5.
       // First BG/OBJ arbitration adds one priming dot; later tile
       // fetches use their physical X phases. Total is <=11 dots.
       const int align_wait=obj.x==-8?5:std::max(0,5-(scroll_x&7));
       penalty+=std::min(5,align_wait+(first_obj_tile?1:0));
      }
#endif
     }
    }
#ifndef CIPHER_ENABLE_CGB
    const bool win=(io_[0x40]&0x21)==0x21 && dmg_window_y_triggered_ &&
      io_[0x4b]<=166 && x==std::max(0,int(io_[0x4b])-7);
#else
    const bool win=(io_[0x40]&0x21)==0x21 && (color_mode_?cgb_window_y_triggered_:ppu_line_>=io_[0x4a]) && io_[0x4b]<=166 && x>=std::max(0,int(io_[0x4b])-7);
#endif
    if(win && !ppu_window_stalled_){
     ppu_window_stalled_=true;penalty+=6;
#ifndef CIPHER_ENABLE_CGB
     cgb_fetch_reset(true,x,ppu_line_);
     const unsigned y=unsigned(window_line_)&255;
     const unsigned map_base=(io_[0x40]&0x40)?0x1c00:0x1800;
     cgb_tile_=vram_[map_base+((y>>3)*32)+(cgb_fetch_tile_x_&31)];
     cgb_fetch_stage_=1; // tile-map read occurred at the window trigger
#endif
    }
    if(penalty)ppu_stall_ticks_=penalty-1;
    else ppu_render_pixel(ppu_line_,ppu_pixel_x_++);
    }
   }
  }
  }
#ifndef CIPHER_ENABLE_CGB
  // Steady-state DMG OBJ/BG arbitration retires the last pixel before
  // the mode-0 status output is released. The LCD-enable first line
  // starts in a different oscillator/FIFO phase. A same-dot release
  // reads mode 0 one T-clock early in source-verdict sprite4_0_a;
  // window-only lines and CGB use their own established timing.
  const bool dmg_wait_for_tail=!dmg_first_lcd_scanline_ && ppu_stalled_sprites_ &&
      ppu_pixel_x_>pixel_x_before_tick;
#else
  const bool dmg_wait_for_tail=false;
#endif
  // In CGB mode use the actual last-pixel delivery to enter HBlank,
  // instead of a second estimate of the same sprite/window stall budget.
  if((io_[0x41]&3)==3 && (color_mode_ ? (ppu_dot_>=252 && ppu_pixel_x_>=160)
                  : (ppu_dot_>=ppu_transfer_end_ && ppu_pixel_x_>=160 &&
                     (!dmg_wait_for_tail)))){
#ifdef CIPHER_ENABLE_CGB
   // Independent CPU-access release edges, measured against the existing
   // PPU transfer-end phase. One CPU M-cycle for OAM; two for palette RAM.
   // These are provisional CGB-C timing offsets, not extra rendering dots.
   // The native CGB pixel pipeline ends at a different phase than
   // the legacy monochrome compatibility path. Keep compatibility
   // arbitration unchanged until its own bus edge is measured.
   cgb_oam_release_dot_=color_mode_ ? ppu_dot_+(double_speed_?2:4) : 0;
   cgb_palette_release_dot_=ppu_dot_+(double_speed_?4:8);
#endif
   if(ppu_window_used_)++window_line_;
   io_[0x41]&=0xfc;
   update_stat();
   if(color_mode_ && hdma_hblank_ && hdma_remaining_)hdma_block();
  }
 }
 if(ppu_dot_>=456){
  ppu_dot_=0;
#ifdef CIPHER_ENABLE_CGB
  cgb_palette_release_dot_=cgb_oam_release_dot_=0;
#endif
  ppu_line_=(ppu_line_+1)%154;
  io_[0x44]=uint8_t(ppu_line_);
#ifndef CIPHER_ENABLE_CGB
  if(ppu_line_==144)dmg_window_y_triggered_=false;
  if(ppu_line_!=0)dmg_first_lcd_scanline_=false;
#endif
  if(ppu_line_==144){cgb_window_y_triggered_=false;request_interrupt(0);io_[0x41]=(io_[0x41]&0xfc)|1;}
  else if(ppu_line_==0){window_line_=0;io_[0x41]=(io_[0x41]&0xfc)|2;}
  else if(ppu_line_<144)io_[0x41]=(io_[0x41]&0xfc)|2;
  update_stat();
 }
#ifndef CIPHER_ENABLE_CGB
 if((io_[0x41]&3)!=previous_ppu_mode){dmg_stat_last_mode_=previous_ppu_mode;dmg_stat_read_delay_=2;}
#endif
}
} // namespace cipher
