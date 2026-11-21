// Independent synthetic phase probe: no GBMicrotest code/data dependencies.
// DMG OAM STAT IF assertion occurs before visible mode 2, and a HALT
// CPU samples the final-T-state edge on the following machine cycle.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"DMG OAM HALT phase line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)

static void prepare(cipher::Machine& gb, bool halted) {
 gb.debug_write(0xff40,0);
 gb.debug_write(0xff45,7); // coincidence does not obscure STAT edge
 gb.debug_write(0xff41,0x20); // select mode-2 source, not HBlank/LYC
 gb.debug_write(0xff40,0x91);
 gb.tick(456+451); // stable mode 0 on the next visible line
 CHECK(gb.ppu_line_==1 && gb.ppu_dot_==451);
 CHECK((gb.io_[0x41]&3)==0);
 gb.debug_write(0xff0f,0);
 gb.ie_=2;
 gb.cpu_.ime=true;
 gb.cpu_.halted=halted;
 gb.cpu_.pc=0x200;
 gb.cpu_.sp=0xfffe;
 CHECK((gb.io_[0x0f]&2)==0);
 gb.tick(1);
 CHECK(gb.ppu_dot_==452);
 CHECK((gb.io_[0x41]&3)==0); // mode 2 has not become visible
 CHECK((gb.io_[0x0f]&2)!=0); // IF is asserted without waiting for CPU
 CHECK(gb.dmg_oam_preedge_tcycle_+1==gb.cycles_);
}

static uint64_t service(bool halted) {
 cipher::Machine gb;
 prepare(gb,halted);
 const uint64_t start=gb.cycles_;
 gb.cpu_bus_tcycles_=0;
 const unsigned retired=gb.execute();
 if(gb.cpu_bus_tcycles_<retired) gb.tick(retired-gb.cpu_bus_tcycles_);
 CHECK(gb.cpu_.pc==0x48);
 CHECK(gb.cpu_.sp==0xfffc);
 CHECK(!gb.cpu_.ime && !gb.cpu_.halted);
 CHECK((gb.io_[0x0f]&2)==0);
 return gb.cycles_-start;
}

int main(){
 CHECK(service(false)==20); // ordinary interrupt dispatch is not deferred
 CHECK(service(true)==24);  // late OAM source detected on next HALT sample
 cipher::Machine reset_test;
 prepare(reset_test,true);
 reset_test.reset();
 CHECK(reset_test.dmg_oam_preedge_tcycle_==UINT64_MAX);
 std::puts("DMG OAM IF / HALT sample phase: PASS");
}
