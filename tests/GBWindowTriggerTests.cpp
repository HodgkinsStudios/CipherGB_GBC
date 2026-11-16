// HodgkinsStudios CipherGB_GBC — DMG-only WY=LY latch regressions.
// Pan Docs, Window: the Y condition triggers at scanline start and remains
// latched until VBlank, regardless of mid-frame WY or LCDC.5 changes on DMG.
#include "cipher_core_api.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#define CHECK(expr) do { if (!(expr)) { \
  std::fprintf(stderr, "CP26 DMG window trigger line %d: %s\n", __LINE__, #expr); \
  std::exit(1); } } while (0)
namespace {
constexpr uint32_t kWhite = 0xffe0f8d0u;
constexpr uint32_t kBlack = 0xff081820u;
struct Scenario {
 CipherCore* core=nullptr;
 explicit Scenario(uint8_t wy, bool window_enabled=true) {
  std::array<uint8_t,32768> rom{};
  core=ciphergb_create();CHECK(core);
  CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
  write(0xff40,0);write(0xff47,0xe4); // BGP identity (0 white, 3 black)
  write(0xff4a,wy);write(0xff4b,7);
  // BG map tile 0 is blank; window map uses opaque tile 1 throughout.
  for(unsigned i=0;i<32*32;i++)write(uint16_t(0x9c00+i),1);
  for(unsigned i=0;i<16;i++)write(uint16_t(0x8010+i),0xff);
  write(0xff40,uint8_t(window_enabled?0xf1:0xd1));
 }
 ~Scenario(){ciphergb_destroy(core);}
 Scenario(const Scenario&)=delete;Scenario& operator=(const Scenario&)=delete;
 void write(uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);}
 void lines(unsigned count){ciphergb_run_cycles(core,count*456);}
 uint32_t pixel(int y,int x=0)const{
  const auto* p=ciphergb_framebuffer(core);CHECK(p);
  return p[y*160+x];
 }
};
void changing_wy_past_line_does_not_retroactively_trigger(){
 Scenario s(80);
 s.lines(40);s.write(0xff4a,10);s.lines(2);
 CHECK(s.pixel(41)==kWhite); // WY=10 never matched the current LY.
 // VBlank clears condition; newly selected WY=10 triggers next frame.
 s.lines(124); // total 166 lines: next frame has reached LY=12
 CHECK(s.pixel(11)==kBlack);
}
void changing_wy_after_trigger_does_not_cancel_it(){
 Scenario s(0);
 s.lines(16);s.write(0xff4a,120);s.lines(2);
 CHECK(s.pixel(17)==kBlack);
}
void changing_wy_before_matching_line_arms_on_time(){
 Scenario s(80);
 s.lines(25);s.write(0xff4a,30);s.lines(7);
 CHECK(s.pixel(29)==kWhite);
 CHECK(s.pixel(30)==kBlack);
 CHECK(s.pixel(31)==kBlack);
}
void dmg_window_disable_does_not_clear_y_condition(){
 Scenario s(0,false);
 s.lines(16);s.write(0xff40,0xf1);s.lines(2);
 CHECK(s.pixel(15)==kWhite);
 CHECK(s.pixel(17)==kBlack);
}
void wx_changed_behind_pixel_does_not_trigger_late(){
 Scenario s(0);
 // Initially WX=166 (window begins at output x=159, at the far edge).
 s.write(0xff40,0);s.write(0xff4b,166);s.write(0xff40,0xf1);
 ciphergb_run_cycles(s.core,148); // mode 3 has already passed x=20
 s.write(0xff4b,27); // comparator x=20 was missed on this line
 s.lines(2);
 CHECK(s.pixel(0,100)==kWhite); // must NOT start immediately at current X
 CHECK(s.pixel(1,100)==kBlack); // new WX is honored on the next line
}
void enabling_window_after_wx_comparator_is_too_late(){
 Scenario s(0,false);
 s.write(0xff4b,27); // pixel-X trigger is x=20
 ciphergb_run_cycles(s.core,148); // line 0 has already passed x=20
 s.write(0xff40,0xf1); // enable window too late for this scanline
 s.lines(2);
 CHECK(s.pixel(0,100)==kWhite);
 CHECK(s.pixel(1,100)==kBlack);
}
void wx_changed_ahead_of_comparator_triggers_later(){
 Scenario s(0);
 s.write(0xff40,0);s.write(0xff4b,166);s.write(0xff40,0xf1);
 ciphergb_run_cycles(s.core,148); // around LCD pixel 55
 s.write(0xff4b,127); // new comparison at LCD pixel 120
 s.lines(2);
 CHECK(s.pixel(0,100)==kWhite);
 CHECK(s.pixel(0,130)==kBlack);
}
void vblank_clears_y_condition(){
 Scenario s(0);
 s.lines(40);s.write(0xff4a,200);s.lines(126); // next frame, LY=12
 CHECK(s.pixel(11)==kWhite); // no legal WY=LY event this frame
}
void lcd_disable_clears_y_condition(){
 Scenario s(0);
 s.lines(12);s.write(0xff4a,50);
 s.write(0xff40,0x71); // disable LCD, retains window enable
 s.write(0xff40,0xf1);
 s.lines(12);
 CHECK(s.pixel(11)==kWhite); // WY=50 has not yet been reached
 s.lines(41); // line 52 must have completed before framebuffer inspection
 CHECK(s.pixel(52)==kBlack);
}
}
int main(){
 changing_wy_past_line_does_not_retroactively_trigger();
 changing_wy_after_trigger_does_not_cancel_it();
 changing_wy_before_matching_line_arms_on_time();
 dmg_window_disable_does_not_clear_y_condition();
 wx_changed_behind_pixel_does_not_trigger_late();
 enabling_window_after_wx_comparator_is_too_late();
 wx_changed_ahead_of_comparator_triggers_later();
 vblank_clears_y_condition();
 lcd_disable_clears_y_condition();
 std::puts("CP26 original GB WY/LY window-trigger regressions: PASS");
}
