// CP17: exhaustive decoder coverage and first-instruction clock checks.
// A deterministic ROM with the default post-boot DMG flags (Z=1,C=1).
#include "cipher_core_api.h"
#include <array>
#include <vector>
#include <cstdio>
#include <cstdlib>
static void check(bool pass,int opcode,unsigned expected,unsigned actual){
 if(!pass){std::fprintf(stderr,"CP17 opcode %02x expected %u clocks got %u\n",opcode,expected,actual);std::exit(1);}
}
int main(){
 constexpr std::array<unsigned,64> first={
  4,12,8,8,4,4,8,4,20,8,8,8,4,4,8,4,
  4,12,8,8,4,4,8,4,12,8,8,8,4,4,8,4,
  8,12,8,8,4,4,8,4,12,8,8,8,4,4,8,4,
  8,12,8,8,12,12,12,4,12,8,8,8,4,4,8,4};
 constexpr std::array<unsigned,64> last={
  8,12,12,16,12,16,8,16,20,16,16,8,24,24,8,16,
  8,12,12,0,12,16,8,16,20,16,16,0,24,0,8,16,
  12,12,8,0,0,16,8,16,16,4,16,0,0,0,8,16,
  12,12,8,4,0,16,8,16,12,8,16,4,0,0,8,16};
 std::vector<uint8_t> r(32768,0);
 CipherCore* c=ciphergb_create();check(c!=nullptr,0,1,0);
 unsigned legal=0;
 for(int op=0;op<256;op++){
  if(op==0xcb)continue; // Covered separately for all 256 sub-opcodes.
  unsigned expected=0;
  if(op==0x76)expected=4;
  else if(op<64)expected=first[unsigned(op)];
  else if(op<128)expected=((op&7)==6 || ((op>>3)&7)==6)?8:4;
  else if(op<192)expected=((op&7)==6)?8:4;
  else expected=last[unsigned(op-192)];
  if(!expected)continue; // 11 documented invalid/unused instructions.
  r[0x100]=uint8_t(op);r[0x101]=0;r[0x102]=0;
  check(ciphergb_load_rom(c,r.data(),r.size())==0,op,1,0);
  ciphergb_run_cycles(c,4);
  CipherCpuRegisters cpu{};ciphergb_debug_cpu(c,&cpu);
  check(ciphergb_invalid_opcodes(c)==0,op,0,ciphergb_invalid_opcodes(c));
  check(cpu.tcycles==expected,op,expected,unsigned(cpu.tcycles));
  ++legal;
 }
 for(int sub=0;sub<256;sub++){
  r[0x100]=0xcb;r[0x101]=uint8_t(sub);
  check(ciphergb_load_rom(c,r.data(),r.size())==0,0xcb,1,0);
  ciphergb_run_cycles(c,4);
  CipherCpuRegisters cpu{};ciphergb_debug_cpu(c,&cpu);
  const unsigned expected=(sub&7)!=6?8:((sub>>6)==1?12:16);
  check(ciphergb_invalid_opcodes(c)==0,sub,0,ciphergb_invalid_opcodes(c));
  check(cpu.tcycles==expected,sub,expected,unsigned(cpu.tcycles));
 }
 ciphergb_destroy(c);
 std::printf("CP17 base decoder: %u legal opcodes; CB: 256; clocks: PASS\n",legal);
}
