// DMG STAT write source qualification during the initial LCD-enable OAM scan.
// Synthetic hardware regression: no game/ROM-specific decisions.
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "DMG startup LYC write line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

int main() {
  using cipher::Machine;
  // Enabling an unmatched LYC source during the first LCD-on OAM scan does
  // not generate an artificial mode-0 STAT write edge.
  Machine gb;
  auto wr=[&](uint16_t a,uint8_t v){gb.debug_write(a,v);};
  auto rd=[&](uint16_t a){return gb.debug_read(a);};
  wr(0xff40,0);
  wr(0xff41,0);
  wr(0xff45,1); // The upcoming line will match, current LY does not.
  wr(0xff0f,0);
  wr(0xff40,0x91);
  CHECK(gb.dmg_first_lcd_scanline_ && gb.ppu_dot_==0);
  CHECK((rd(0xff41)&3)==0);
  gb.tick(40);
  CHECK(gb.ppu_dot_==40);
  wr(0xff41,0x40); // LYC-only interrupt enabled, comparator unmatched.
  CHECK((rd(0xff0f)&2)==0);
  CHECK((rd(0xff41)&0x40)!=0);
  gb.tick(416); // Line 1 coincidence must still assert normally.
  CHECK(gb.ppu_line_==1);
  CHECK((rd(0xff41)&4)!=0);
  CHECK((rd(0xff0f)&2)!=0);

  // The DMG STAT-write quirk must remain active with a different STAT
  // selection during the same first scan; this is not a blanket suppression.
  Machine other;
  auto write2=[&](uint16_t a,uint8_t v){other.debug_write(a,v);};
  auto read2=[&](uint16_t a){return other.debug_read(a);};
  write2(0xff40,0);
  write2(0xff41,0);
  write2(0xff45,7);
  write2(0xff40,0x91);
  write2(0xff0f,0);
  write2(0xff41,0); // General STAT write glitch still produces an edge.
  CHECK((read2(0xff0f)&2)!=0);
  // At a normal (not first-line) mode-2 scan, writing HBlank-only STAT
  // cannot produce a HBlank interrupt until the real mode-3 -> 0 edge.
  Machine scan;
  auto write3=[&](uint16_t a,uint8_t v){scan.debug_write(a,v);};
  auto read3=[&](uint16_t a){return scan.debug_read(a);};
  write3(0xff40,0);
  write3(0xff45,7);
  write3(0xff41,0);
  write3(0xff40,0x91);
  scan.tick(456+20);
  CHECK(scan.ppu_line_==1 && scan.ppu_dot_==20);
  CHECK((read3(0xff41)&3)==2);
  write3(0xff0f,0);
  write3(0xff41,0x08); // Enable only HBlank while Mode 2 is active.
  CHECK((read3(0xff0f)&2)==0);
  scan.tick(280);
  CHECK((read3(0xff41)&3)==0);
  CHECK((read3(0xff0f)&2)!=0);

  // The same principle applies to LYC-only writes in regular Mode 2:
  // unmatched comparator input must not itself request an interrupt.
  Machine coincidence;
  auto write4=[&](uint16_t a,uint8_t v){coincidence.debug_write(a,v);};
  auto read4=[&](uint16_t a){return coincidence.debug_read(a);};
  write4(0xff40,0);
  write4(0xff45,4);
  write4(0xff41,0);
  write4(0xff40,0x91);
  coincidence.tick(456+20);
  CHECK((read4(0xff41)&3)==2);
  write4(0xff0f,0);
  write4(0xff41,0x40);
  CHECK((read4(0xff0f)&2)==0);

  std::puts("DMG STAT source-selection write edges: PASS");
}
