// CP30: DMG OAM DMA bus ownership versus internally decoded I/O registers.
// Synthetic cartridge only; no commercial ROM bytes used.
#include "cipher_core_api.h"
#include <array>
#include <cstdio>
#include <cstdlib>

static void expect(bool value,const char* why){
 if(!value){std::fprintf(stderr,"CP30 DMA/I/O regression failed: %s\n",why);std::exit(1);}
}
int main(){
 std::array<uint8_t,32768> rom{};
 rom[0x100]=0xc3;rom[0x101]=0x80;rom[0x102]=0xff; // JP FF80
 CipherCore* core=ciphergb_create();expect(core!=nullptr,"create");
 expect(ciphergb_load_rom(core,rom.data(),rom.size())==0,"ROM load");
 const uint8_t code[]={
  0x3e,0xc0,             // LD A,C0 (source C000)
  0xe0,0x46,             // LDH (FF46),A (DMA starts)
  0x3e,0xe4,             // LD A,E4
  0xe0,0x47,             // LDH (FF47),A during DMA: BGP is internal I/O
  0xfa,0x00,0xc0,        // LD A,(C000): blocked external WRAM read
  0xe0,0xd0,             // LDH (FFD0),A: save blocked result to HRAM
  0xf0,0x47,             // LDH A,(FF47): internal I/O read during DMA
  0xe0,0xd1,             // LDH (FFD1),A
  0xfa,0xff,0xff,        // LD A,(FFFF): IE is internal
  0xe0,0xd2,             // LDH (FFD2),A
  0x76                   // HALT
 };
 for(unsigned i=0;i<sizeof(code);i++)ciphergb_debug_write(core,0xff80+i,code[i]);
 for(unsigned i=0;i<160;++i)ciphergb_debug_write(core,uint16_t(0xc000+i),0x65);
 ciphergb_run_cycles(core,172);
 std::fprintf(stderr,"DMA vals: BGP=%02x FFD0=%02x FFD1=%02x FFD2=%02x invalid=%u\n",ciphergb_debug_read(core,0xff47),ciphergb_debug_read(core,0xffd0),ciphergb_debug_read(core,0xffd1),ciphergb_debug_read(core,0xffd2),ciphergb_invalid_opcodes(core));
 expect(ciphergb_debug_read(core,0xff47)==0xe4,"DMA must not block internal BGP write");
 expect(ciphergb_debug_read(core,0xffd0)==0x65,"contended external WRAM read observes source bus byte");
 expect(ciphergb_debug_read(core,0xffd1)==0xe4,"internal BGP read accessible during DMA");
 expect(ciphergb_debug_read(core,0xffd2)==0x00,"IE read remains accessible during DMA");
 expect(ciphergb_invalid_opcodes(core)==0,"no invalid opcode");
 ciphergb_destroy(core);
 std::puts("CP30 DMG DMA internal I/O bus access PASS");
}
