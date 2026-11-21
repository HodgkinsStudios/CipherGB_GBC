// DMG OAM STAT source activation is an OAM-scan edge, not an interrupt
// generated solely by selecting mode-2 while already inside that mode.
// This test is hardware-facing and does not depend on any ROM identity.
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(expr) do { if(!(expr)){std::fprintf(stderr,"GB OAM STAT select test line %d: %s\n",__LINE__,#expr);std::exit(1);} } while(0)
int main(){
 using cipher::Machine;
 Machine gb;
 gb.debug_write(0xff40,0);
 gb.debug_write(0xff41,0);
 gb.debug_write(0xff45,7); // avoid coincidence asserting the combined STAT line
 gb.debug_write(0xff40,0x91);
 gb.tick(456+20);
 CHECK(gb.ppu_line_==1 && gb.ppu_dot_==20 && (gb.io_[0x41]&3)==2);
 gb.debug_write(0xff0f,0);
 gb.debug_write(0xff41,0x20); // enable OAM-only IRQ while already in OAM scan
 CHECK((gb.debug_read(0xff41)&0x20)!=0); // selection must still read as enabled
 CHECK((gb.debug_read(0xff0f)&2)==0); // selecting source is not a new mode edge
 CHECK(!gb.stat_line_);
 gb.tick(100);
 CHECK((gb.debug_read(0xff0f)&2)==0);
 // OAM IRQ rises on dot 452, ahead of CPU-visible mode-2 entry.
 gb.tick(451-120);
 CHECK(gb.ppu_line_==1 && gb.ppu_dot_==451);
 CHECK((gb.debug_read(0xff0f)&2)==0);
 gb.tick(1);
 CHECK(gb.ppu_dot_==452);
 CHECK((gb.debug_read(0xff0f)&2)!=0);
 gb.debug_write(0xff0f,0);
 gb.tick(4);
 CHECK(gb.ppu_line_==2 && gb.ppu_dot_==0);
 CHECK((gb.debug_read(0xff0f)&2)==0); // no duplicate edge on rollover
 // If a previously selected comparator source was high, changing STAT to
 // OAM-only must deassert that old source rather than leave stale status.
 Machine old_source;
 old_source.debug_write(0xff40,0);
 old_source.debug_write(0xff45,1);
 old_source.debug_write(0xff41,0x40);
 old_source.debug_write(0xff40,0x91);
 old_source.tick(456+20);
 CHECK(old_source.stat_line_);
 old_source.debug_write(0xff0f,0);
 old_source.debug_write(0xff41,0x20);
 CHECK(!old_source.stat_line_);
 CHECK((old_source.debug_read(0xff0f)&2)==0);
 std::puts("DMG OAM STAT source selection edge: PASS");
}
