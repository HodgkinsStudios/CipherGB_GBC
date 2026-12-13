// CP002: boot-bypass audio must be silent before a cartridge triggers sound.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"Audio startup line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
struct Api{CipherCore*(*create)();void(*destroy)(CipherCore*);int(*load)(CipherCore*,const uint8_t*,size_t);void(*reset)(CipherCore*);void(*run)(CipherCore*,uint32_t);uint8_t(*read)(const CipherCore*,uint16_t);void(*write)(CipherCore*,uint16_t,uint8_t);size_t(*pcm)(CipherCore*,int16_t*,size_t);};
#define API(p) {p##_create,p##_destroy,p##_load_rom,p##_reset,p##_run_cycles,p##_debug_read,p##_debug_write,p##_audio_read}
void test(Api a,bool cgb){
 std::array<uint8_t,32768> rom{};rom[0x100]=0xc3;rom[0x101]=0;rom[0x102]=1;rom[0x143]=cgb?0x80:0;
 auto*c=a.create();CHECK(c&&a.load(c,rom.data(),rom.size())==0);
 std::array<int16_t,4096> b{};
 auto silence=[&]{CHECK(a.read(c,0xff26)==0xf1);a.run(c,419430);auto n=a.pcm(c,b.data(),b.size());CHECK(n>=3276&&n<=3278);CHECK(std::all_of(b.begin(),b.begin()+n,[](int16_t x){return x==0;}));};
 silence();a.reset(c);silence();
 // A real cartridge trigger is not muted, suppressed, or delayed.
 a.write(c,0xff11,0x80);a.write(c,0xff12,0xf0);a.write(c,0xff13,0x40);a.write(c,0xff14,0x87);a.run(c,65536);auto n=a.pcm(c,b.data(),b.size());CHECK(n==512);CHECK(std::any_of(b.begin(),b.begin()+n,[](int16_t x){return x!=0;}));
 a.destroy(c);
}
int main(){test(API(ciphergb),false);test(API(ciphergbc),true);std::puts("DMG/CGB boot-bypass and reset silent; triggered audio present");}
