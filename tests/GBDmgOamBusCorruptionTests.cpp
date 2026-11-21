// Independent hardware-oriented regression: physical DMG OAM SRAM row
// corruption during a CPU/PPU mode-2 access. No game or test-ROM dependency.
// Each 8-byte OAM row is four 16-bit words; PPU preselects the next row
// before the next pair of sprites is scanned. See Pan Docs OAM Corruption Bug.
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(expr) do { if(!(expr)){std::fprintf(stderr,"OAM bus regression line %d: %s\n",__LINE__,#expr);std::exit(1);} } while(0)

static uint16_t word(const cipher::Machine& gb, unsigned byte){
 return uint16_t(gb.oam_[byte]|(unsigned(gb.oam_[byte+1])<<8));
}
static std::array<uint8_t,160> snapshot(const cipher::Machine& gb){return gb.oam_;}
static void seed(cipher::Machine& gb){
 gb.debug_write(0xff40,0);
 for(unsigned i=0;i<160;i++)gb.debug_write(uint16_t(0xfe00+i),uint8_t(i*13+17));
 gb.debug_write(0xff40,0x93);
}
static void mode2_dot(cipher::Machine& gb, unsigned dot){
 // First line after LCD-enable is mode-0 encoded; line one is normal mode 2.
 gb.tick(456+dot);
 CHECK(gb.ppu_line_==1);
 CHECK(unsigned(gb.ppu_dot_)==dot);
 CHECK((gb.io_[0x41]&3)==2);
}
static void expected_row(std::array<uint8_t,160>& oam, unsigned row, bool write){
 const unsigned off=row*8;
 const auto get=[&](unsigned x){return uint16_t(oam[x]|(unsigned(oam[x+1])<<8));};
 const uint16_t a=get(off),b=get(off-8),c=get(off-4);
 const uint16_t first=write?uint16_t(((a^c)&(b^c))^c):uint16_t(b|(a&c));
 for(unsigned i=2;i<8;i++)oam[off+i]=oam[off-8+i];
 oam[off]=uint8_t(first);oam[off+1]=uint8_t(first>>8);
}
int main(){
 using cipher::Machine;
 // CPU write at dot 75 conflicts with row 19 even though a blocked CPU
 // write addresses OAM row 0. The PPU has already selected row 19.
 {
  Machine gb;seed(gb);mode2_dot(gb,75);
  auto expected=snapshot(gb);expected_row(expected,19,true);
  const auto before=snapshot(gb);
  gb.write(0xfe00,0x46);
  CHECK(gb.oam_==expected);
  CHECK(gb.oam_[0]==before[0]);
  CHECK(word(gb,152)!=word(gb,152-8)); // first word uses Boolean glitch
 }
 // CPU OAM read uses a different first-word Boolean function; otherwise
 // the same previous-row copying. It returns FF when blocked.
 {
  Machine gb;seed(gb);mode2_dot(gb,75);
  auto expected=snapshot(gb);expected_row(expected,19,false);
  CHECK(gb.read(0xfe00)==0xff);
  CHECK(gb.oam_==expected);
 }
 // At dot 73 the PPU still has row 18 selected, so an access must not
 // mysteriously target row 19 merely because its CPU address is FE98.
 {
  Machine gb;seed(gb);mode2_dot(gb,73);
  auto expected=snapshot(gb);expected_row(expected,18,true);
  gb.write(0xfe98,0xab);
  CHECK(gb.oam_==expected);
 }
 // CPU OAM access when LCD is off is legal, and should not corrupt another
 // physical OAM row (ordinary CPU address decoding still works).
 {
  Machine gb;seed(gb);gb.debug_write(0xff40,0);
  auto expected=snapshot(gb);expected[0]=0x46;
  gb.write(0xfe00,0x46);
  CHECK(gb.oam_==expected);
 }
 // CPU writes blocked in mode 3 must not generate the mode-2 SRAM bug.
 {
  Machine gb;seed(gb);mode2_dot(gb,75);gb.tick(10);
  CHECK((gb.io_[0x41]&3)==3);
  auto expected=snapshot(gb);
  gb.write(0xfe00,0x46);
  CHECK(gb.oam_==expected);
 }
 std::puts("DMG OAM bus corruption and prefetch row selection: PASS");
}
