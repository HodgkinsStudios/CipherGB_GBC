// CipherGB — Created by Jacob Hodgkins
// LR35902 interpreter (base + CB tables, branches and interrupt dispatch).
#include "CoreState.hpp"
namespace cipher {
namespace {
constexpr uint8_t Z=0x80,N=0x40,H=0x20,C=0x10;
}
#ifdef CIPHER_DMG_TICK_TRACE
void Machine::dmg_trace_bus_begin(char op,uint16_t addr){
 dmg_trace_bus_op_=op;dmg_trace_bus_addr_=addr;dmg_trace_bus_phase_=0;
 dmg_trace_bus_sampled_=false;dmg_trace_bus_value_=0;
}
void Machine::dmg_trace_bus_sample(uint8_t value){
 dmg_trace_bus_value_=value;dmg_trace_bus_sampled_=true;
}
#endif
#ifndef CIPHER_DMG_TICK_TRACE
uint8_t Machine::cpu_read(uint16_t address){
 // A machine-cycle read becomes visible at its last T-cycle. DMA/PPU/timers
 // progress before the bus access. This is still an interpreter, not a
 // sub-T-cycle transistor model.
 // The DMG LY counter read is resolved after the last T-clock so that
 // CPU and PPU agree on the exact 456-dot scanline rollover. The other
 // registers retain their existing sampling phase (STAT/DMA regression).
 uint8_t value;
#ifndef CIPHER_ENABLE_CGB
 if(address==0xff44){tick(4);value=read(address);}
 else if(address==0xff0f){tick(2);value=read(address);tick(2);}
 else {tick(3);value=read(address);tick(1);}
#else
 tick(3);value=read(address);tick(1);
#endif
 cpu_bus_tcycles_+=4;return value;
}
void Machine::cpu_write(uint16_t address,uint8_t value){
 if(address>=0xff04 && address<=0xff07){write(address,value);tick(4);}
#ifndef CIPHER_ENABLE_CGB
 // The DMG LCD-enable latch is clocked on the leading edge of the write
 // machine cycle; ordinary I/O writes retain the original T=3 phase.
 else if(address==0xff40 && !(io_[0x40]&0x80) && (value&0x80)){write(address,value);tick(4);}
#endif
 else{tick(3);write(address,value);tick(1);}cpu_bus_tcycles_+=4;
}
void Machine::cpu_idle(unsigned n){tick(n);cpu_bus_tcycles_+=n;}
uint8_t Machine::fetch8(){uint8_t v=cpu_read(cpu_.pc);if(cpu_.halt_bug)cpu_.halt_bug=false;else ++cpu_.pc;return v;}
#else
uint8_t Machine::cpu_read(uint16_t address){
 // Bus sampling phases deliberately unchanged by recorder-only instrumentation.
#ifdef CIPHER_DMG_TICK_TRACE
 dmg_trace_bus_begin(dmg_trace_fetch_?'F':'R',address);
#endif
 auto sample=[&](){
  const uint8_t value=read(address);
#ifdef CIPHER_DMG_TICK_TRACE
  dmg_trace_bus_sample(value);
#endif
  return value;
 };
 uint8_t value;
#ifndef CIPHER_ENABLE_CGB
 if(address==0xff44){tick(4);value=sample();}
 else if(address==0xff0f){tick(2);value=sample();tick(2);}
 else {tick(3);value=sample();tick(1);}
#else
 tick(3);value=sample();tick(1);
#endif
 cpu_bus_tcycles_+=4;return value;
}
void Machine::cpu_write(uint16_t address,uint8_t value){
#ifdef CIPHER_DMG_TICK_TRACE
 dmg_trace_bus_begin('W',address);
 dmg_trace_bus_value_=value;
#endif
 auto store=[&](){
  write(address,value);
#ifdef CIPHER_DMG_TICK_TRACE
  dmg_trace_bus_sample(value);
#endif
 };
 if(address>=0xff04 && address<=0xff07){store();tick(4);}
#ifndef CIPHER_ENABLE_CGB
 else if(address==0xff40 && !(io_[0x40]&0x80) && (value&0x80)){store();tick(4);}
#endif
 else{tick(3);store();tick(1);}cpu_bus_tcycles_+=4;
}
void Machine::cpu_idle(unsigned n){
#ifdef CIPHER_DMG_TICK_TRACE
 dmg_trace_bus_begin('I',0);
#endif
 tick(n);cpu_bus_tcycles_+=n;
}
uint8_t Machine::fetch8(){
#ifdef CIPHER_DMG_TICK_TRACE
 dmg_trace_fetch_=true;
#endif
 const uint8_t v=cpu_read(cpu_.pc);
#ifdef CIPHER_DMG_TICK_TRACE
 dmg_trace_fetch_=false;
#endif
 if(cpu_.halt_bug)cpu_.halt_bug=false;else ++cpu_.pc;
 return v;
}
#endif
uint16_t Machine::fetch16(){uint8_t l=fetch8(),h=fetch8();return uint16_t(h)<<8|l;}
uint8_t Machine::get_r(int r){switch(r&7){case 0:return cpu_.b;case 1:return cpu_.c;case 2:return cpu_.d;case 3:return cpu_.e;case 4:return cpu_.h;case 5:return cpu_.l;case 6:return cpu_read(hl());default:return cpu_.a;}}
void Machine::set_r(int r,uint8_t v){switch(r&7){case 0:cpu_.b=v;break;case 1:cpu_.c=v;break;case 2:cpu_.d=v;break;case 3:cpu_.e=v;break;case 4:cpu_.h=v;break;case 5:cpu_.l=v;break;case 6:cpu_write(hl(),v);break;default:cpu_.a=v;break;}}
uint16_t Machine::get_rr(int r)const{switch(r&3){case 0:return uint16_t(cpu_.b)<<8|cpu_.c;case 1:return uint16_t(cpu_.d)<<8|cpu_.e;case 2:return hl();default:return cpu_.sp;}}
void Machine::set_rr(int r,uint16_t v){switch(r&3){case 0:cpu_.b=uint8_t(v>>8);cpu_.c=uint8_t(v);break;case 1:cpu_.d=uint8_t(v>>8);cpu_.e=uint8_t(v);break;case 2:set_hl(v);break;default:cpu_.sp=v;break;}}
void Machine::push(uint16_t v){cpu_write(--cpu_.sp,uint8_t(v>>8));cpu_write(--cpu_.sp,uint8_t(v));}
uint16_t Machine::pop(){uint8_t l=cpu_read(cpu_.sp++),h=cpu_read(cpu_.sp++);return uint16_t(h)<<8|l;}
bool Machine::condition(int c)const{switch(c&3){case 0:return !(cpu_.f&Z);case 1:return bool(cpu_.f&Z);case 2:return !(cpu_.f&C);default:return bool(cpu_.f&C);}}
uint8_t Machine::alu(int op,uint8_t v){
 uint8_t a=cpu_.a;uint8_t ci=(cpu_.f&C)?1:0;unsigned result;
 switch(op){
 case 0:result=unsigned(a)+v;cpu_.f=(uint8_t(result)==0?Z:0)|((unsigned(a&15)+(v&15)>15)?H:0)|(result>255?C:0);cpu_.a=uint8_t(result);break;
 case 1:result=unsigned(a)+v+ci;cpu_.f=(uint8_t(result)==0?Z:0)|((unsigned(a&15)+(v&15)+ci>15)?H:0)|(result>255?C:0);cpu_.a=uint8_t(result);break;
 case 2:result=unsigned(a)-v;cpu_.f=(uint8_t(result)==0?Z:0)|N|((a&15)<(v&15)?H:0)|(a<v?C:0);cpu_.a=uint8_t(result);break;
 case 3:result=unsigned(a)-v-ci;cpu_.f=(uint8_t(result)==0?Z:0)|N|((a&15)<unsigned(v&15)+ci?H:0)|(unsigned(a)<unsigned(v)+ci?C:0);cpu_.a=uint8_t(result);break;
 case 4:cpu_.a&=v;cpu_.f=(cpu_.a?0:Z)|H;break;
 case 5:cpu_.a^=v;cpu_.f=(cpu_.a?0:Z);break;
 case 6:cpu_.a|=v;cpu_.f=(cpu_.a?0:Z);break;
 case 7:result=unsigned(a)-v;cpu_.f=(uint8_t(result)==0?Z:0)|N|((a&15)<(v&15)?H:0)|(a<v?C:0);break;
 }
 return cpu_.a;
}
void Machine::inc8(int r){uint8_t v=get_r(r);uint8_t after=uint8_t(v+1);cpu_.f=(cpu_.f&C)|(after==0?Z:0)|((v&15)==15?H:0);set_r(r,after);}
void Machine::dec8(int r){uint8_t v=get_r(r);uint8_t after=uint8_t(v-1);cpu_.f=(cpu_.f&C)|N|(after==0?Z:0)|((v&15)==0?H:0);set_r(r,after);}
void Machine::execute_cb(uint8_t op,unsigned& cycles){
 int r=op&7,grp=op>>6,act=(op>>3)&7;
 uint8_t v=get_r(r),out=v;
 cycles=r==6?16:8;
 if(grp==0){
   uint8_t carry=0;
   switch(act){
    case 0:carry=v>>7;out=uint8_t((v<<1)|carry);break;
    case 1:carry=v&1;out=uint8_t((v>>1)|(carry<<7));break;
    case 2:carry=v>>7;out=uint8_t((v<<1)|((cpu_.f&C)?1:0));break;
    case 3:carry=v&1;out=uint8_t((v>>1)|((cpu_.f&C)?0x80:0));break;
    case 4:carry=v>>7;out=uint8_t(v<<1);break;
    case 5:carry=v&1;out=uint8_t((v>>1)|(v&0x80));break;
    case 6:out=uint8_t((v<<4)|(v>>4));break;
    case 7:carry=v&1;out=uint8_t(v>>1);break;
   }
   cpu_.f=(out?0:Z)|(carry?C:0);set_r(r,out);
 }else if(grp==1){cpu_.f=(cpu_.f&C)|H|((v&(1<<act))?0:Z);if(r==6)cycles=12;}
 else {out=uint8_t(grp==2?v&~(1u<<act):v|(1u<<act));set_r(r,out);}
}
unsigned Machine::execute(){
 uint8_t pending=uint8_t(ie_&io_[0x0f]&31);
#ifdef CIPHER_DMG_TICK_TRACE
 // This is the interpreter's instruction-boundary poll, not an assertion
 // about the physical SM83 gate's sampling edge.
 dmg_trace_irq_at_poll_=pending;
#endif
#ifndef CIPHER_ENABLE_CGB
 // The CPU-clocked timer IF latch is sampled on the HALT wake path one
 // machine cycle after it becomes pending. Keep this distinct from the
 // PPU-origin IRQ edges, whose own source phases are already modeled in
 // Ppu.cpp. A higher-priority simultaneous VBlank/STAT IRQ takes the
 // normal path; it must not inherit timer-only wake latency.
 // The DMG mode-2 STAT source can rise on the final T-state of a HALT
 // machine cycle. IF is already set, but the halted interrupt sampler
 // missed that edge; it starts service one machine cycle later.
 // Only this phase-qualified source is deferred: VBlank/LYC/HBlank and
 // non-halted execution retain their original event ordering.
 if(cpu_.halted && cpu_.ime && (pending&2) && !(pending&1) &&
    dmg_oam_preedge_tcycle_ != UINT64_MAX && dmg_oam_preedge_tcycle_+1==cycles_)cpu_idle(4);
 if(cpu_.halted && cpu_.ime && (pending&4) && !(pending&3))cpu_idle(4);
#endif
 if(pending)cpu_.halted=false;
 // Unarmed STOP requires a selected JOYP falling edge to wake. A pending
 // VBlank/STAT/TIMA/serial IRQ may not dispatch until the STOP latch clears.
 if(!cpu_.stopped && cpu_.ime&&pending){
  // Interrupt acknowledge spans 5 M-cycles. The priority encoder makes
  // its final selection after the HIGH return-PC byte reaches the bus.
  // If that write hits $FFFF (IE), it can cancel or change the dispatch;
  // a LOW-byte write to $FFFF is too late to do so (Mooneye ie_push).
  cpu_.ime=false;
  cpu_.ime_delay=0;
  cpu_idle(8);
  cpu_write(--cpu_.sp,uint8_t(cpu_.pc>>8));
  const uint8_t selected=uint8_t(ie_&io_[0x0f]&31);
  int vector=-1;
  for(int i=0;i<5;i++)if(selected&(1u<<i)){vector=i;break;}
#ifdef CIPHER_ENABLE_CGB
  // The serial request latch remains in the acknowledge path until the
  // final dispatch M-cycle; other interrupt sources keep their current
  // acknowledge timing pending independent hardware verification.
  if(vector>=0 && vector!=3)io_[0x0f]&=uint8_t(~(1u<<vector));
#else
  if(vector>=0)io_[0x0f]&=uint8_t(~(1u<<vector));
#endif
  cpu_write(--cpu_.sp,uint8_t(cpu_.pc));
  cpu_idle();
#ifdef CIPHER_ENABLE_CGB
  if(vector==3)io_[0x0f]&=uint8_t(~8u);
#endif
  cpu_.pc=vector>=0?uint16_t(0x40+vector*8):0;
  return 20;
 }

 if(cpu_.halted||cpu_.stopped)return 4;
 uint8_t op=fetch8();
 unsigned cycles=4;
 if(op>=0x40&&op<=0x7f){
  if(op==0x76){
   // EI takes effect after the following instruction. If that instruction
   // is HALT, the just-enabled IME takes precedence over HALT's bug path:
   // the pending interrupt is serviced normally on the next M-cycle.
   // DI;HALT with a pending interrupt still takes the classic halt-bug path.
   const bool ime_effective_after_halt=cpu_.ime || cpu_.ime_delay==1;
 #ifdef CIPHER_ENABLE_CGB
   // A pending IRQ with EI still delayed returns to HALT itself: suppress
   // the increment of the interrupted PC, not the vector's opcode fetch.
   if(!cpu_.ime && cpu_.ime_delay==1 && (ie_&io_[0x0f]&31))--cpu_.pc;
   else
#endif
   if(!ime_effective_after_halt && (ie_&io_[0x0f]&31))cpu_.halt_bug=true;
   else cpu_.halted=true;
  }
  else{int dst=(op>>3)&7,src=op&7;set_r(dst,get_r(src));cycles=(dst==6||src==6)?8:4;}
 }
 else if(op>=0x80&&op<=0xbf){alu((op>>3)&7,get_r(op&7));cycles=(op&7)==6?8:4;}
 else if(op<0x40){
  if((op&0xcf)==0x01){set_rr((op>>4)&3,fetch16());cycles=12;}
  else if((op&0xcf)==0x03){int r=(op>>4)&3;set_rr(r,uint16_t(get_rr(r)+1));cpu_idle();cycles=8;}
  else if((op&0xcf)==0x0b){int r=(op>>4)&3;set_rr(r,uint16_t(get_rr(r)-1));cpu_idle();cycles=8;}
  else if((op&0xcf)==0x09){uint16_t h=hl(),v=get_rr((op>>4)&3);unsigned sum=unsigned(h)+v;cpu_.f=(cpu_.f&Z)|((unsigned(h&0xfff)+unsigned(v&0xfff)>0xfff)?H:0)|(sum>0xffff?C:0);set_hl(uint16_t(sum));cpu_idle();cycles=8;}
  else if((op&0xc7)==0x04){int r=(op>>3)&7;inc8(r);cycles=r==6?12:4;}
  else if((op&0xc7)==0x05){int r=(op>>3)&7;dec8(r);cycles=r==6?12:4;}
  else if((op&0xc7)==0x06){int r=(op>>3)&7;set_r(r,fetch8());cycles=r==6?12:8;}
  else switch(op){
  case 0x00:break;
  case 0x02:cpu_write(get_rr(0),cpu_.a);cycles=8;break;
  case 0x0a:cpu_.a=cpu_read(get_rr(0));cycles=8;break;
  case 0x12:cpu_write(get_rr(1),cpu_.a);cycles=8;break;
  case 0x1a:cpu_.a=cpu_read(get_rr(1));cycles=8;break;
  case 0x22:cpu_write(hl(),cpu_.a);set_hl(uint16_t(hl()+1));cycles=8;break;
  case 0x2a:cpu_.a=cpu_read(hl());set_hl(uint16_t(hl()+1));cycles=8;break;
  case 0x32:cpu_write(hl(),cpu_.a);set_hl(uint16_t(hl()-1));cycles=8;break;
  case 0x3a:cpu_.a=cpu_read(hl());set_hl(uint16_t(hl()-1));cycles=8;break;
  case 0x08:{uint16_t a=fetch16();cpu_write(a,uint8_t(cpu_.sp));cpu_write(uint16_t(a+1),uint8_t(cpu_.sp>>8));cycles=20;break;}
  case 0x10:{
   // STOP consumes a padding byte without an additional memory bus cycle.
   ++cpu_.pc;
   // Both ordinary STOP and CGB speed switching reset the internal divider.
   // If the selected TIMA input was high, this may generate a falling edge.
   divider_reset();
   if(color_mode_ && speed_prepare_){
    speed_prepare_=false;
    double_speed_=!double_speed_;
    lcd_clock_divider_=0;
    // Pan Docs: 2050 M-cycles of CPU halt before instruction execution
    // resumes, with DIV not incrementing. Keep PPU/RTC time advancing.
    speed_switch_pause_=2050u*4u;
    // During the oscillator settling period, the LCD continues scanning
    // but its bus arbiter remains latched in the mode at STOP entry.
    speed_switch_lcd_lock_mode_=(io_[0x40]&0x80)?int(io_[0x41]&3):-1;
   }else cpu_.stopped=true;
   cycles=4;break;
  }
  case 0x18:{int8_t d=int8_t(fetch8());cpu_.pc=uint16_t(cpu_.pc+d);cpu_idle();cycles=12;break;}
  case 0x20:case 0x28:case 0x30:case 0x38:{int8_t d=int8_t(fetch8());if(condition((op>>3)&3)){cpu_.pc=uint16_t(cpu_.pc+d);cpu_idle();cycles=12;}else cycles=8;break;}
  case 0x07:case 0x0f:case 0x17:case 0x1f:{uint8_t a=cpu_.a,cy=0;if(op==0x07){cy=a>>7;cpu_.a=uint8_t((a<<1)|cy);}if(op==0x0f){cy=a&1;cpu_.a=uint8_t((a>>1)|(cy<<7));}if(op==0x17){cy=a>>7;cpu_.a=uint8_t((a<<1)|((cpu_.f&C)?1:0));}if(op==0x1f){cy=a&1;cpu_.a=uint8_t((a>>1)|((cpu_.f&C)?0x80:0));}cpu_.f=cy?C:0;break;}
  case 0x27:{int adjust=0;bool carry=(cpu_.f&C)!=0;if(!(cpu_.f&N)){if((cpu_.f&H)||(cpu_.a&0xf)>9)adjust|=6;if(carry||cpu_.a>0x99){adjust|=0x60;carry=true;}cpu_.a=uint8_t(cpu_.a+adjust);}else{if(cpu_.f&H)adjust|=6;if(carry)adjust|=0x60;cpu_.a=uint8_t(cpu_.a-adjust);}cpu_.f=(cpu_.f&N)|(cpu_.a?0:Z)|(carry?C:0);break;}
  case 0x2f:cpu_.a^=0xff;cpu_.f|=N|H;break;
  case 0x37:cpu_.f=(cpu_.f&Z)|C;break;
  case 0x3f:cpu_.f=(cpu_.f&Z)|((cpu_.f&C)?0:C);break;
  default:++invalid_opcodes_;break;
  }
 }else{
  if((op&0xc7)==0xc7){cpu_idle();push(cpu_.pc);cpu_.pc=uint16_t(op&0x38);cycles=16;}
  else if((op&0xcf)==0xc1){int r=(op>>4)&3;uint16_t v=pop();if(r==3){cpu_.a=uint8_t(v>>8);cpu_.f=uint8_t(v&0xf0);}else set_rr(r,v);cycles=12;}
  else if((op&0xcf)==0xc5){int r=(op>>4)&3;uint16_t v=r==3?uint16_t(cpu_.a)<<8|cpu_.f:get_rr(r);cpu_idle();push(v);cycles=16;}
  else if((op&0xe7)==0xc0){if(condition((op>>3)&3)){cpu_idle();uint16_t target=pop();cpu_idle();cpu_.pc=target;cycles=20;}else{cpu_idle();cycles=8;}}
  else if((op&0xe7)==0xc2){uint16_t addr=fetch16();if(condition((op>>3)&3)){cpu_idle();cpu_.pc=addr;cycles=16;}else cycles=12;}
  else if((op&0xe7)==0xc4){uint16_t addr=fetch16();if(condition((op>>3)&3)){cpu_idle();push(cpu_.pc);cpu_.pc=addr;cycles=24;}else cycles=12;}
  else if((op&0xc7)==0xc6){alu((op>>3)&7,fetch8());cycles=8;}
  else switch(op){
   case 0xc3:cpu_.pc=fetch16();cpu_idle();cycles=16;break;
   case 0xc9:cpu_.pc=pop();cpu_idle();cycles=16;break;
   case 0xcd:{uint16_t addr=fetch16();cpu_idle();push(cpu_.pc);cpu_.pc=addr;cycles=24;break;}
   case 0xcb:{uint8_t cb=fetch8();execute_cb(cb,cycles);break;}
   case 0xd9:cpu_.pc=pop();cpu_idle();cpu_.ime=true;cpu_.ime_delay=0;cycles=16;break;
   case 0xe0:{uint8_t a=fetch8();cpu_write(uint16_t(0xff00+a),cpu_.a);cycles=12;break;}
   case 0xf0:{uint8_t a=fetch8();cpu_.a=cpu_read(uint16_t(0xff00+a));cycles=12;break;}
   case 0xe2:cpu_write(uint16_t(0xff00+cpu_.c),cpu_.a);cycles=8;break;
   case 0xf2:cpu_.a=cpu_read(uint16_t(0xff00+cpu_.c));cycles=8;break;
   case 0xea:cpu_write(fetch16(),cpu_.a);cycles=16;break;
   case 0xfa:cpu_.a=cpu_read(fetch16());cycles=16;break;
   case 0xe8:{int8_t n=int8_t(fetch8());uint16_t old=cpu_.sp;uint16_t u=uint8_t(n);cpu_.sp=uint16_t(cpu_.sp+n);cpu_idle(8);cpu_.f=((old&15)+(u&15)>15?H:0)|((old&255)+(u&255)>255?C:0);cycles=16;break;}
   case 0xf8:{int8_t n=int8_t(fetch8());uint16_t old=cpu_.sp;uint16_t u=uint8_t(n);set_hl(uint16_t(old+n));cpu_idle();cpu_.f=((old&15)+(u&15)>15?H:0)|((old&255)+(u&255)>255?C:0);cycles=12;break;}
   case 0xf9:cpu_.sp=hl();cpu_idle();cycles=8;break;
   case 0xe9:cpu_.pc=hl();break;
   case 0xf3:cpu_.ime=false;cpu_.ime_delay=0;break;
   case 0xfb:
    // EI becomes effective after the *following* instruction. A second EI
    // does not postpone the first EI's already pending enable by another
    // instruction (Mooneye ei_sequence / interrupt scheduling).
    if(!cpu_.ime && cpu_.ime_delay==0)cpu_.ime_delay=2;
    break;
   default:++invalid_opcodes_;break;
  }
 }
 if(cpu_.ime_delay>0 && --cpu_.ime_delay==0)cpu_.ime=true;
 return cycles;
}
}
