// CipherGB_GBC CP36: DMG background tile FIFO and sprite-fetch arbitration.
// These are CPU-visible HBlank boundaries from synthetic cartridge state;
// external Mooneye ROMs are tested separately and are not bundled.
#include "cipher_core_api.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

#define REQUIRE(test) do { if(!(test)) { std::fprintf(stderr,"CP36 DMG BG/OBJ arbitration failed at %d: %s\n",__LINE__,#test); return 1; } } while(0)

static int hblank_boundary(const std::vector<int>& xs){
 std::array<uint8_t,32768> rom{};
 CipherCore* core=ciphergb_create();
 if(!core || ciphergb_load_rom(core,rom.data(),rom.size())!=0) return -1;
 auto wr=[&](uint16_t address,uint8_t value){ciphergb_debug_write(core,address,value);};
 wr(0xff40,0);
 for(unsigned i=0;i<xs.size();++i){
  const uint16_t p=uint16_t(0xfe00+i*4);
  wr(p,16);wr(p+1,uint8_t(xs[i]+8));wr(p+2,1);wr(p+3,0);
 }
 wr(0xff40,0x93);
 int result=-1;
 bool transfer_seen=false;
 for(int t=4;t<=440;t+=4){
  ciphergb_run_cycles(core,4);
  const unsigned mode=ciphergb_debug_read(core,0xff41)&3;
  if(mode==3) transfer_seen=true;
  if(transfer_seen && mode==0){result=t;break;}
 }
 ciphergb_destroy(core);
 return result;
}

int main(){
 const std::vector<int> spread_0={-8,0,8,16,24,32,40,48,56,64};
 const std::vector<int> spread_1={-7,1,9,17,25,33,41,49,57,65};
 const std::vector<int> spread_4={-4,4,12,20,28,36,44,52,60,68};
 const std::vector<int> reverse_0={64,56,48,40,32,24,16,8,0,-8};
 REQUIRE(hblank_boundary({})==252);
 // Ten separated OBJ fetches cross many background tiles, so their
 // alignment cost differs from ten overlapping OBJs in the same tile.
 REQUIRE(hblank_boundary(spread_0)==364);
 REQUIRE(hblank_boundary(spread_1)==352);
 REQUIRE(hblank_boundary(spread_4)==324);
 REQUIRE(hblank_boundary(reverse_0)==hblank_boundary(spread_0));
 REQUIRE(hblank_boundary(spread_0)>hblank_boundary(std::vector<int>(10,-8)));
 REQUIRE(hblank_boundary(spread_1)>hblank_boundary(std::vector<int>(10,-7)));
 // The pixel pipeline gives partially off-left and visible sprites
 // distinct fetch phases even though both may reach LCD X=0.
 REQUIRE(hblank_boundary({-8,0})>hblank_boundary({0,0}));
 std::puts("DMG BG/OBJ fetch arbitration and tiled sprite placement: PASS");
 return 0;
}
