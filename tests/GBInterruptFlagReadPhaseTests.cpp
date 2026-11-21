// DMG CPU read bus phase for IF at FF0F; protect precise HBlank IRQ onset.
// Hardware event is selected by PPU timing, not by ROM names.
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "GB IF sampling line %d: %s\n", __LINE__, #expr); std::exit(1); } } while (0)

int main() {
  using cipher::Machine;
  auto init=[]() {
    Machine m;
    m.debug_write(0xff40,0); // Remove power-on phase; test a regular scanline.
    m.debug_write(0xff45,7); // Unmatched LYC source.
    m.debug_write(0xff41,0);
    m.debug_write(0xff40,0x91);
    m.tick(456+100); // Visible line 1, in pixel transfer.
    m.debug_write(0xff41,0x08); // HBlank STAT source only.
    m.debug_write(0xff0f,0);
    return m;
  };
  Machine probe=init();
  CHECK((probe.io_[0x0f]&2)==0);
  const unsigned start_dot=unsigned(probe.ppu_dot_);
  while (!(probe.io_[0x0f]&2) && probe.ppu_dot_<455)probe.tick(1);
  CHECK((probe.io_[0x0f]&2)!=0);
  CHECK(probe.ppu_line_==1);
  const unsigned edge_dot=unsigned(probe.ppu_dot_);
  CHECK(edge_dot>start_dot+4);

  // The CPU samples IF on the second T-cycle, then completes its remaining
  // two clocks. A STAT edge on the third clock must not be returned early.
  Machine early=init();
  early.tick(edge_dot-start_dot-3);
  CHECK((early.io_[0x0f]&2)==0);
  uint8_t if_before_edge=early.cpu_read(0xff0f);
  CHECK((if_before_edge&2)==0);
  CHECK((early.io_[0x0f]&2)!=0); // Event did happen during the read M-cycle.
  CHECK(early.ppu_dot_==int(edge_dot+1));

  // If STAT became pending by the second T-cycle, FF0F reports it.
  Machine on_edge=init();
  on_edge.tick(edge_dot-start_dot-2);
  CHECK((on_edge.io_[0x0f]&2)==0);
  uint8_t if_at_edge=on_edge.cpu_read(0xff0f);
  CHECK((if_at_edge&2)!=0);

  // A preceding IF write clears the latch as usual; CPU read timing does not
  // delay the actual interrupt source or alter normal FF0F semantics.
  on_edge.debug_write(0xff0f,0);
  CHECK((on_edge.debug_read(0xff0f)&2)==0);
  std::puts("DMG FF0F CPU bus sampling phase: PASS");
}
