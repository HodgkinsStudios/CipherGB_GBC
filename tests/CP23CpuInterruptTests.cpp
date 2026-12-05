// CipherGB_GBC — HodgkinsStudios CP19
// Synthetic, redistributable instruction and interrupt timing checks.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
namespace {
void check(bool value,const char* message){if(!value){std::fprintf(stderr,"CP23 CPU/IRQ FAIL: %s\n",message);std::exit(1);}}
struct Api {
 bool gbc;
 CipherCore* create()const{return gbc?ciphergbc_create():ciphergb_create();}
 void destroy(CipherCore* c)const{if(gbc)ciphergbc_destroy(c);else ciphergb_destroy(c);}
 int load(CipherCore* c,const std::vector<uint8_t>& r)const{return gbc?ciphergbc_load_rom(c,r.data(),r.size()):ciphergb_load_rom(c,r.data(),r.size());}
 void run(CipherCore* c,uint32_t n)const{if(gbc)ciphergbc_run_cycles(c,n);else ciphergb_run_cycles(c,n);}
 void set(CipherCore* c,uint16_t a,uint8_t v)const{if(gbc)ciphergbc_debug_write(c,a,v);else ciphergb_debug_write(c,a,v);}
 uint8_t get(CipherCore* c,uint16_t a)const{return gbc?ciphergbc_debug_read(c,a):ciphergb_debug_read(c,a);}
 CipherCpuRegisters cpu(CipherCore* c)const{CipherCpuRegisters r{};check((gbc?ciphergbc_debug_cpu(c,&r):ciphergb_debug_cpu(c,&r))==0,"debug registers");return r;}
};
std::vector<uint8_t> rom(const Api& a,std::initializer_list<uint8_t> code){
 std::vector<uint8_t> r(32768,0);r[0x143]=a.gbc?0xc0:0;
 unsigned p=0x100;for(auto v:code)r[p++]=v;return r;
}
void test_di_cancels_ei(const Api& a){
 auto r=rom(a,{0xfb,0xf3,0x00,0x76});auto* c=a.create();check(a.load(c,r)==0,"DI/EI ROM load");
 a.set(c,0xffff,1);a.set(c,0xff0f,1);
 a.run(c,8);auto s=a.cpu(c);check(s.pc==0x102 && s.ime==0,"EI;DI prevents dispatch");
 a.run(c,4);s=a.cpu(c);check(s.pc==0x103 && s.ime==0,"DI cancels delayed enable");a.destroy(c);
}
void test_ei_ei_not_rearmed(const Api& a){
 auto r=rom(a,{0xfb,0xfb,0x00});auto* c=a.create();check(a.load(c,r)==0,"EI/EI ROM load");
 a.set(c,0xffff,1);a.set(c,0xff0f,1);
 a.run(c,8);auto s=a.cpu(c);check(s.pc==0x102 && s.ime==1,"EI;EI enables after second instruction");
 a.run(c,20);s=a.cpu(c);check(s.pc==0x40 && s.sp==0xfffc && s.ime==0,"EI;EI dispatches before NOP");
 check(a.get(c,0xfffc)==2 && a.get(c,0xfffd)==1,"EI/EI pushes PC=0102");a.destroy(c);
}
void test_halt_pending_bug(const Api& a){
 // HALT with IME=0 and pending IE&IF suppresses the next PC increment.
 auto r=rom(a,{0xf3,0x76,0x3e,0x42,0x00});auto* c=a.create();check(a.load(c,r)==0,"HALT-bug ROM load");
 a.set(c,0xffff,1);a.set(c,0xff0f,1);
 a.run(c,8);auto s=a.cpu(c);check(s.pc==0x102 && s.halted==0,"HALT bug does not enter sleep");
 a.run(c,8);s=a.cpu(c);check(s.a==0x3e && s.pc==0x103,"HALT bug repeats opcode byte as immediate");a.destroy(c);
}
void test_ei_halt_pending_vector(const Api& a){
 // EI's delayed enable coincides with HALT; the interrupt vector must
 // fetch its own opcode and operands normally, not duplicate the JP opcode.
 for(bool fast : {false,true}){
  if(fast && !a.gbc)continue;
  auto r=rom(a,{0xfb,0x76,0x3e,0x71,0x76});
  if(fast){r[0x100]=0x10;r[0x101]=0;r[0x102]=0xfb;r[0x103]=0x76;r[0x104]=0x3e;r[0x105]=0x71;}
  r[0x50]=0xc3;r[0x51]=0x80;r[0x52]=0x01;r[0x180]=0xd9;
  auto* c=a.create();check(a.load(c,r)==0,"EI/HALT pending ROM load");
  a.set(c,0xff40,0);a.set(c,0xff07,0);
  if(fast){a.set(c,0xff4d,1);a.run(c,8204);}
  a.set(c,0xffff,4);a.set(c,0xff0f,4);
  a.run(c,8);check(a.cpu(c).ime==1,"EI matures at HALT boundary");
  a.run(c,20);check(a.cpu(c).pc==0x50,"timer vector selected");
  a.run(c,16);check(a.cpu(c).pc==0x180,"interrupt vector JP fetch is not corrupted by stale HALT bug");
  if(a.gbc){
   check(a.get(c,0xfffc)==(fast?3:1) && a.get(c,0xfffd)==1,"EI/HALT pending IRQ pushes HALT address");
   a.run(c,16);check(a.cpu(c).pc==(fast?0x103:0x101),"RETI resumes at HALT");
   a.run(c,4);check(a.cpu(c).halted!=0 && a.cpu(c).pc==(fast?0x104:0x102),"HALT executes again and sleeps");
   a.set(c,0xff0f,4);a.run(c,20);a.run(c,16);a.run(c,16);
  }else a.run(c,16);
  check(a.cpu(c).pc==(fast?0x104:0x102),"RETI after wake resumes after HALT");
  a.run(c,8);check(a.cpu(c).a==0x71,"next instruction receives its correct operand");a.destroy(c);
 }
}
void test_halt_resume_no_bug(const Api& a){
 auto r=rom(a,{0xf3,0x76,0x3e,0x71,0x00});auto* c=a.create();check(a.load(c,r)==0,"HALT resume ROM load");
 a.set(c,0xffff,1);a.set(c,0xff0f,0);
 a.run(c,8);check(a.cpu(c).halted!=0,"HALT sleeps without pending request");
 a.run(c,16);check(a.cpu(c).pc==0x102,"sleep retains PC");
 a.set(c,0xff0f,1);a.run(c,8);
 auto s=a.cpu(c);check(s.pc==0x104 && s.a==0x71 && s.halted==0,"IME=0 wakeup fetches normally");a.destroy(c);
}
void test_interrupt_priority(const Api& a){
 auto r=rom(a,{0xfb,0x00,0x00});auto* c=a.create();check(a.load(c,r)==0,"priority ROM load");
 a.run(c,8);a.set(c,0xffff,0x1f);a.set(c,0xff0f,0x1f);
 a.run(c,20);auto s=a.cpu(c);check(s.pc==0x40 && s.ime==0,"lowest interrupt index wins");
 check((a.get(c,0xff0f)&31)==0x1e,"only VBlank IF cleared");a.destroy(c);
}
void test_reti_immediate(const Api& a){
 auto r=rom(a,{0xd9,0x00});auto* c=a.create();check(a.load(c,r)==0,"RETI ROM load");
 // Stack default FFFE, prepare return PC C000 and vector for next IRQ.
 // Use a stack inside WRAM by executing LD SP,C000 before RETI.
 r=rom(a,{0x31,0x00,0xc0,0xd9,0x00});check(a.load(c,r)==0,"RETI stack ROM load");
 a.set(c,0xc000,0x05);a.set(c,0xc001,0x01);
 a.set(c,0xffff,1);a.set(c,0xff0f,1);
 a.run(c,12);a.run(c,16);auto s=a.cpu(c);
 check(s.pc==0x105 && s.ime==1 && s.sp==0xc002,"RETI restores PC and IME at instruction end");
 a.run(c,20);s=a.cpu(c);check(s.pc==0x40 && s.ime==0,"RETI permits immediate next boundary interrupt");a.destroy(c);
}
void test_stop_idle_and_joypad_wake(const Api& a){
 auto r=rom(a,{0x10,0x00,0x3e,0x52,0x76});
 auto* c=a.create();check(a.load(c,r)==0,"STOP sleep ROM load");
 a.set(c,0xff40,0);a.set(c,0xff00,0x10); // select action buttons
 a.set(c,0xff07,0); // no timer edges during STOP setup
 a.run(c,4);
 check(a.cpu(c).pc==0x102 && a.get(c,0xff04)==0,"STOP advances over padding and resets DIV");
 a.set(c,0xffff,4);a.set(c,0xff0f,4); // pending timer must NOT wake STOP
 a.run(c,256);
 check(a.cpu(c).pc==0x102 && a.get(c,0xff04)==0,"STOP holds PC/DIV even with unrelated IRQ");
 if(a.gbc)ciphergbc_set_buttons(c,CIPHER_BUTTON_A);
 else ciphergb_set_buttons(c,CIPHER_BUTTON_A);
 // Timer is pending but IME=0; even an enabled interrupt only wakes HALT,
 // and STOP requires a JOYP line transition. The key press now wakes it.
 a.run(c,8);auto state=a.cpu(c);
 check(state.pc==0x104 && state.a==0x52,"joypad line wakes STOP at next instruction");
 a.destroy(c);
}
void test_stop_ignores_unrelated_pending_irq(const Api& a){
 // STOP only leaves standby after a matching joypad input transition,
 // even when IME and IE would otherwise permit a timer interrupt.
 auto r=rom(a,{0xfb,0x00,0x10,0x00,0x3e,0x77});
 auto* c=a.create();check(a.load(c,r)==0,"STOP/IRQ masking ROM load");
 a.set(c,0xff40,0);a.set(c,0xff00,0x10);
 a.set(c,0xffff,4);a.set(c,0xff0f,0);
 a.run(c,12);check(a.cpu(c).pc==0x104 && a.cpu(c).ime==1,"STOP begins with IME enabled");
 a.set(c,0xff0f,4);a.run(c,80);
 check(a.cpu(c).pc==0x104 && a.cpu(c).ime==1,"timer IRQ alone does not wake STOP");
 if(a.gbc)ciphergbc_set_buttons(c,CIPHER_BUTTON_A);
 else ciphergb_set_buttons(c,CIPHER_BUTTON_A);
 a.run(c,20);
 auto state=a.cpu(c);check(state.pc==0x50 && state.sp==0xfffc,"joypad wakes STOP; pending timer serviced normally");
 check(a.get(c,0xfffc)==0x04 && a.get(c,0xfffd)==0x01,"return PC following STOP is pushed");
 a.destroy(c);
}
void test_speed_pause(){
 const Api a{true};auto r=rom(a,{0x10,0x00,0x3e,0x67,0x00});auto* c=a.create();
 check(a.load(c,r)==0,"CGB speed-pause ROM load");
 a.set(c,0xff40,0); // keep deterministic LCD disabled for this test
 a.set(c,0xff05,7);a.set(c,0xff06,0x90);a.set(c,0xff07,5);
 a.set(c,0xff01,0x96);a.set(c,0xff02,0x83);
 a.set(c,0xff4d,1);a.run(c,4);
 check((a.get(c,0xff4d)&0x81)==0x80,"KEY1 switches and clears prepare");
 auto s=a.cpu(c);check(s.pc==0x102 && s.a==0x11,"STOP consumes padding byte and pauses dispatch");
 const uint8_t div=a.get(c,0xff04),tim=a.get(c,0xff05),ser=a.get(c,0xff01),sc=a.get(c,0xff02);
 a.run(c,8196);s=a.cpu(c);
 check(s.pc==0x102 && s.a==0x11,"CPU remains paused through 8196 T clocks");
 check(a.get(c,0xff04)==div && a.get(c,0xff05)==tim,"DIV/TIMA frozen throughout speed transition");
 check(a.get(c,0xff01)==ser && a.get(c,0xff02)==sc,"serial frozen throughout speed transition");
 a.run(c,4);check(a.cpu(c).pc==0x102,"8200th T clock finishes pause without executing instruction");
 a.run(c,8);s=a.cpu(c);check(s.pc==0x104 && s.a==0x67,"CPU resumes at correct PC after 2050 M cycles");
 check(a.get(c,0xff04)==div,"DIV resumes at zero and accumulates only eight CPU clocks");
 a.destroy(c);
}
void test_speed_reverse(){
 const Api a{true};auto r=rom(a,{0x10,0x00,0x3e,0x01,0xe0,0x4d,0x10,0x00,0x3e,0x88});
 auto* c=a.create();check(a.load(c,r)==0,"CGB switch back ROM load");a.set(c,0xff4d,1);
 a.run(c,4+8200+8+12+4);
 check((a.get(c,0xff4d)&0x81)==0x00,"second STOP switches back to normal speed");
 check(a.cpu(c).pc==0x108,"second STOP skips its padding byte");
 a.run(c,8199);check(a.cpu(c).pc==0x108,"reverse speed pause holds PC");
 a.run(c,1);a.run(c,8);check(a.cpu(c).a==0x88 && a.cpu(c).pc==0x10a,"reverse switch resumes instructions");a.destroy(c);
}
} // namespace
int main(){
 for(const Api a:{Api{false},Api{true}}){test_di_cancels_ei(a);test_ei_ei_not_rearmed(a);test_halt_pending_bug(a);test_ei_halt_pending_vector(a);test_halt_resume_no_bug(a);test_interrupt_priority(a);test_reti_immediate(a);test_stop_idle_and_joypad_wake(a);test_stop_ignores_unrelated_pending_irq(a);}
 test_speed_pause();test_speed_reverse();std::puts("CP19 CPU / EI-DI / HALT / IRQ / RETI / CGB speed-pause: PASS");
}
