// CipherGB CP04 — Created by Jacob Hodgkins
// Initial DMG 4-channel APU: length, envelopes, ch1 sweep, pulse/wave/noise,
// NR50/NR51 mixing, NR52 power and buffered 32768Hz PCM output.
#include "CoreState.hpp"
#include <algorithm>
#include <cmath>
namespace cipher {
namespace {
constexpr uint8_t kReadMasks[0x17]={
 0x80,0x3f,0x00,0xff,0xbf,0xff,0x3f,0x00,0xff,0xbf,
 0x7f,0xff,0x9f,0xff,0xbf,0xff,0xff,0x00,0x00,0xbf,
 0x00,0x00,0x70};
constexpr uint8_t kDuty[4][8]={
 {0,0,0,0,0,0,0,1}, {1,0,0,0,0,0,0,1},
 {1,0,0,0,0,1,1,1}, {0,1,1,1,1,1,1,0}};
}
size_t Machine::audio_read(int16_t* out,size_t n){
 if(!out||!n)return 0;
 size_t take=std::min(n,audio_available());
 for(size_t i=0;i<take;i++){out[i]=pcm_[pcm_tail_];pcm_tail_=(pcm_tail_+1)%kAudioBuffer;}
 return take;
}
uint8_t Machine::apu_read(uint8_t r) const {
 if(r>=0x30){
  // Active CH3 owns the wave RAM address bus. DMG exposes the fetched
  // byte only in its two-T-clock access window; CGB allows access to
  // the current playback byte regardless of the requested address.
  if(voices_[2].on){
   if(!kColorBuild && !wave_ram_access_window_)return 0xff;
   return sound_[0x20+(voices_[2].waveform_step>>1)];
  }
  return sound_[r-0x10];
 }
 if(r==0x26){uint8_t active=0;for(unsigned i=0;i<4;i++)if(voices_[i].on)active|=uint8_t(1<<i);
  return uint8_t(0x70|(sound_[0x16]&0x80)|active);}
 if(r>0x26)return 0xff;
 return uint8_t(sound_[r-0x10]|kReadMasks[r-0x10]);
}
bool Machine::apu_dac_on(unsigned ch)const{
 if(ch==2)return (sound_[0x0a]&0x80)!=0;
 return (sound_[ch==0?2:ch==1?7:0x11]&0xf8)!=0;
}
uint16_t Machine::apu_period(unsigned ch)const{
 unsigned lo=ch==0?3:ch==1?8:0x0d;
 unsigned hi=ch==0?4:ch==1?9:0x0e;
 return uint16_t(sound_[lo]|((sound_[hi]&7)<<8));
}
void Machine::apu_trigger(unsigned ch){
 if(!(sound_[0x16]&0x80))return;
 Voice& v=voices_[ch];
 if(v.length==0){
  v.length=ch==2?256:64;
  const unsigned nrx4=ch==0?4:ch==1?9:ch==2?0x0e:0x13;
  if((sound_[nrx4]&0x40)&&(apu_sequence_&1))--v.length;
 }
 v.on=apu_dac_on(ch);
 // Pulse duty phase survives retriggers on real DMG; wave channel resets its
 // position and noise channel resets its LFSR on a trigger.
 if(ch==2){v.waveform_step=0;wave_ram_access_window_=0;}
 v.oscillator_timer=apu_timer_period(ch);
 // CGB wave playback first advances after an additional six APU clocks.
 if(kColorBuild && ch==2)v.oscillator_timer+=6;
 if(ch!=2){int reg=ch==0?2:ch==1?7:0x11;v.volume=uint8_t(sound_[reg]>>4);v.envelope_timer=uint8_t((sound_[reg]&7)?(sound_[reg]&7):8);}
 if(ch==3)v.lfsr=0x7fff;
 if(ch==0){v.sweep_negate_used=false;v.sweep_shadow=apu_period(0);v.sweep_timer=uint8_t(((sound_[0]>>4)&7)?((sound_[0]>>4)&7):8);
  v.sweep_enabled=bool((sound_[0]&0x77));
  // Even when the sweep period is zero, a nonzero shift performs an
  // immediate overflow probe at trigger (no frequency writeback).
  const unsigned shift=sound_[0]&7;
  if(shift){
   if(sound_[0]&8)v.sweep_negate_used=true;
   else if(unsigned(v.sweep_shadow)+(v.sweep_shadow>>shift)>2047u)v.on=false;
  }}
}
void Machine::apu_write(uint8_t r,uint8_t value){
 if(r>=0x30){
  if(voices_[2].on){
   if(kColorBuild || wave_ram_access_window_)
    sound_[0x20+(voices_[2].waveform_step>>1)]=value;
   return;
  }
  sound_[r-0x10]=value;
  return;
 }
 if(r==0x26){
  if(!(value&0x80)){
   bool was_on=bool(sound_[0x16]&0x80);
   for(auto& v:voices_)v.on=false;
   wave_ram_access_window_=0;
   if(was_on){
    for(unsigned i=0;i<0x16;i++)sound_[i]=0;
    // CGB power-off clears channel state, including the length counters.
    // DMG retains its existing length-counter behavior. Wave RAM is separate.
    if(kColorBuild)voices_={};
   }
   sound_[0x16]=0;
   } else if(!(sound_[0x16]&0x80)) {
   sound_[0x16]=0x80;apu_sequence_=0;
#ifndef CIPHER_ENABLE_CGB
   dmg_wave_sample_latch_=0; // Power-on clears the CH3 sample buffer.
#endif
  }
  return;
 }
 if(r>0x25)return;
 if(!(sound_[0x16]&0x80)){
  // DMG length registers remain writable with NR52 powered off; duty
  // bits do not. CGB ignores these writes and clears length on power-off.
  if(!kColorBuild){
   if(r==0x11)voices_[0].length=uint16_t(64-(value&63));
   if(r==0x16)voices_[1].length=uint16_t(64-(value&63));
   if(r==0x1b)voices_[2].length=uint16_t(256-value);
   if(r==0x20)voices_[3].length=uint16_t(64-(value&63));
  }
  return;
 }
 // CH1's sweep negation is stateful. Once a subtract calculation has run,
 // clearing NR10's negate bit immediately disables the channel. A retrigger
 // clears this latch (both the monochrome and CGB APU exhibit this quirk).
 if(r==0x10 && (sound_[0]&0x08) && !(value&0x08) &&
    voices_[0].sweep_negate_used)voices_[0].on=false;
 const bool length_was_enabled=(sound_[r-0x10]&0x40)!=0;
 sound_[r-0x10]=value;
 if(r==0x11)voices_[0].length=uint16_t(64-(value&63));
 if(r==0x16)voices_[1].length=uint16_t(64-(value&63));
 if(r==0x1b)voices_[2].length=uint16_t(256-value);
 if(r==0x20)voices_[3].length=uint16_t(64-(value&63));
 if((r==0x12||r==0x17||r==0x1a||r==0x21)){
  unsigned ch=r==0x12?0:r==0x17?1:r==0x1a?2:3;
  if(!apu_dac_on(ch))voices_[ch].on=false;
 }
 if(r==0x14||r==0x19||r==0x1e||r==0x23){
  const unsigned ch=r==0x14?0:r==0x19?1:r==0x1e?2:3;
  auto& v=voices_[ch];
  if(!length_was_enabled&&(value&0x40)&&(apu_sequence_&1)&&v.length && --v.length==0)v.on=false;
  if(value&0x80)apu_trigger(ch);
 }
}
void Machine::apu_clock_length(){
 for(unsigned i=0;i<4;i++){
  unsigned r=i==0?4:i==1?9:i==2?0x0e:0x13;
  auto& v=voices_[i];
  if((sound_[r]&0x40)&&v.length && --v.length==0)v.on=false;
 }
}
void Machine::apu_clock_envelopes(){
 for(unsigned i:{0u,1u,3u}){
  auto& v=voices_[i];if(!v.on)continue;
  uint8_t reg=sound_[i==0?2:i==1?7:0x11];
  if(!v.envelope_timer)v.envelope_timer=(reg&7)?(reg&7):8;
  if(--v.envelope_timer!=0)continue;
  v.envelope_timer=(reg&7)?(reg&7):8;
  // Period 0 is internally eight sequencer envelope clocks on DMG.
  if((reg&8) && v.volume<15)++v.volume;
  else if(!(reg&8)&&v.volume>0)--v.volume;
 }
}
void Machine::apu_clock_sweep(){
 auto& v=voices_[0];
 if(!v.sweep_enabled || !v.on)return;
 if(v.sweep_timer>0)--v.sweep_timer;
 if(v.sweep_timer)return;
 unsigned period=(sound_[0]>>4)&7;
 v.sweep_timer=uint8_t(period?period:8);
 if(!period)return;
 unsigned shift=sound_[0]&7;
 unsigned delta=v.sweep_shadow>>shift;
 if(sound_[0]&8)v.sweep_negate_used=true;
 int result=int(v.sweep_shadow)+((sound_[0]&8)?-int(delta):int(delta));
 if(result>2047||result<0){v.on=false;return;}
 if(!shift)return; // calculate for overflow/negate latch; no writeback
 v.sweep_shadow=uint16_t(result);
 sound_[3]=uint8_t(result);sound_[4]=uint8_t((sound_[4]&0xf8)|(result>>8));
 // A second overflow check is made on the newly written shadow period;
 // the result of this check is not committed to NR13/NR14.
 const unsigned second_delta=v.sweep_shadow>>shift;
 if(!(sound_[0]&8) && unsigned(v.sweep_shadow)+second_delta>2047u)v.on=false;
}
void Machine::apu_sequence_step(){
 if(!(sound_[0x16]&0x80))return;
 if((apu_sequence_&1)==0)apu_clock_length();
 if(apu_sequence_==2||apu_sequence_==6)apu_clock_sweep();
 if(apu_sequence_==7)apu_clock_envelopes();
 apu_sequence_=(apu_sequence_+1)&7;
}
uint32_t Machine::apu_timer_period(unsigned ch) const {
 if(ch<=2){
  const unsigned frequency=apu_period(ch);
  return std::max(1u,2048u-frequency)*(ch==2?2u:4u);
 }
 const unsigned nr43=sound_[0x12];
 const unsigned divisor=(nr43&7)?(uint32_t(nr43&7)*16u):8u;
 return divisor << (nr43>>4);
}
void Machine::apu_oscillator_tick(){
 if(wave_ram_access_window_)--wave_ram_access_window_;
 if(!(sound_[0x16]&0x80))return;
 for(unsigned ch=0;ch<4;ch++){
  auto& v=voices_[ch];
  if(!v.oscillator_timer)v.oscillator_timer=apu_timer_period(ch);
  if(--v.oscillator_timer)continue;
  v.oscillator_timer=apu_timer_period(ch);
  if(ch<=1)v.waveform_step=uint8_t((v.waveform_step+1)&7);
  else if(ch==2){
   v.waveform_step=uint8_t((v.waveform_step+1)&31);
   if(v.on){
    wave_ram_access_window_=2;
#ifndef CIPHER_ENABLE_CGB
    // On DMG the waveform step increments before loading its sample.
    // The first tick after a trigger fetches sample index 1 (low nibble
    // of wave byte 0); the old sample latch is output until then.
    const uint8_t byte=sound_[0x20+(v.waveform_step>>1)];
    dmg_wave_sample_latch_=(v.waveform_step&1)?(byte&15):(byte>>4);
#endif
   }
  }
  else {
   const uint16_t feedback=(v.lfsr^(v.lfsr>>1))&1;
   v.lfsr=uint16_t((v.lfsr>>1)|(feedback<<14));
   if(sound_[0x12]&8)v.lfsr=uint16_t((v.lfsr&~0x40u)|(feedback<<6));
  }
 }
}
void Machine::apu_tick(uint16_t old_div){
 // DIV bit 12 falling edge produces the hardware 512 Hz sequencer clock.
 if((old_div&(double_speed_?0x2000:0x1000))&&!(div_counter_&(double_speed_?0x2000:0x1000)))apu_sequence_step();
 apu_oscillator_tick();
 if(++sample_clock_>=128){sample_clock_=0;apu_sample();}
}
uint8_t Machine::apu_pcm(unsigned channel) const {
 // FF76/FF77 show DAC input BEFORE NR50/NR51 routing and analog filtering.
 // An off channel's digital signal is zero, not its last envelope volume.
 if(channel>=4 || !(sound_[0x16]&0x80) || !voices_[channel].on ||
    !apu_dac_on(channel))return 0;
 const Voice& v=voices_[channel];
 if(channel<2){
  const unsigned duty=(sound_[channel==0?1:6]>>6)&3;
  return kDuty[duty][v.waveform_step]?v.volume:0;
 }
 if(channel==2){
  const unsigned pos=v.waveform_step;
  const uint8_t b=sound_[0x20+pos/2];
  const uint8_t nibble=(pos&1)?(b&15):(b>>4);
  const unsigned level=(sound_[0x0c]>>5)&3;
  return level?nibble>>(level-1):0;
 }
 return (v.lfsr&1)?0:v.volume;
}
void Machine::apu_sample(){
 double outputs[4]={};
 if(sound_[0x16]&0x80){
  for(unsigned ch=0;ch<4;ch++){
   auto& v=voices_[ch];if(!v.on)continue;
   if(ch<2){
    unsigned duty=(sound_[ch==0?1:6]>>6)&3;
    outputs[ch]=kDuty[duty][v.waveform_step]?v.volume:-double(v.volume);
   } else if(ch==2){
    unsigned pos=v.waveform_step;
    uint8_t v4=sound_[0x20+pos/2];
#ifndef CIPHER_ENABLE_CGB
    double sample=double(dmg_wave_sample_latch_)-7.5;
#else
    double sample=double((pos&1)?(v4&15):(v4>>4))-7.5;
#endif
    unsigned level=(sound_[0x0c]>>5)&3;
    outputs[ch]=level==0?0:sample/(1u<<(level-1));
   }else{
    outputs[ch]=(v.lfsr&1)?-double(v.volume):v.volume;
   }
  }
 }
 double left=0,right=0;
 for(unsigned i=0;i<4;i++){
  if(!(audio_mask_&(1u<<i)))continue;
  if(sound_[0x15]&(1<<(i+4)))left+=outputs[i];
  if(sound_[0x15]&(1<<i))right+=outputs[i];
 }
 double signal=(left*double(((sound_[0x14]>>4)&7)+1)+right*double((sound_[0x14]&7)+1))/128.0;
 // DC blocking (first-order high pass), avoids sustained offset / clicks.
 double filtered=signal-hp_previous_input_+0.996*hp_previous_output_;
 hp_previous_input_=signal;hp_previous_output_=filtered;
 int out=std::clamp(int(filtered*900),-32768,32767);
 pcm_[pcm_head_]=static_cast<int16_t>(out);
 size_t next=(pcm_head_+1)%kAudioBuffer;
 if(next==pcm_tail_)pcm_tail_=(pcm_tail_+1)%kAudioBuffer;
 pcm_head_=next;
}
}
