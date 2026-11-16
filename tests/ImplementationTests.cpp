// CipherGB — Created by Jacob Hodgkins
#include "cipher_core_api.h"
#include <cstdint>
#include <iostream>
#include <vector>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::cerr << "FAILED " << __FILE__ << ':' << __LINE__ << " " << #x << '\n';std::exit(1);}}while(0)
namespace {
std::vector<uint8_t> make_rom(uint8_t flag=0,size_t banks=2,uint8_t type=0){
 std::vector<uint8_t> r(banks*0x4000,0);r[0x143]=flag;r[0x147]=type;
 unsigned code=0;for(size_t k=2;k<banks;k*=2)++code;r[0x148]=uint8_t(code);
 return r;
}
void put(std::vector<uint8_t>& r,size_t p,std::initializer_list<uint8_t> bytes){for(auto b:bytes)r[p++]=b;}
void cpu_test(){
 auto r=make_rom();
 put(r,0x100,{
  0x31,0x00,0xd0,       // LD SP,$D000
  0x3e,0x12,0xea,0x00,0xc0, // LD A,$12; LD ($C000),A
  0x06,0x34,0x80,0xea,0x01,0xc0, // LD B,$34; ADD A,B; store
  0x3e,0x99,0xc6,0x01,0x27,0xea,0x02,0xc0, // decimal adjust
  0x21,0x00,0xc1,0x36,0x0f,0xcb,0x36, // SWAP (HL)
  0xcd,0x30,0x01, // CALL subroutine
  0x18,0xfe}); // forever loop
 put(r,0x130,{0x3e,0x42,0xea,0x03,0xc0,0xc9});
 CipherCore* c=ciphergb_create();CHECK(ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_run_cycles(c,2000);
 CHECK(ciphergb_debug_read(c,0xc000)==0x12);
 CHECK(ciphergb_debug_read(c,0xc001)==0x46);
 CHECK(ciphergb_debug_read(c,0xc002)==0x00);
 CHECK(ciphergb_debug_read(c,0xc003)==0x42);
 CHECK(ciphergb_debug_read(c,0xc100)==0xf0);
 CHECK(ciphergb_invalid_opcodes(c)==0);
 CipherCpuRegisters regs{};CHECK(ciphergb_debug_cpu(c,&regs)==0);
 CHECK(regs.a==0x42);CHECK(regs.sp==0xd000);CHECK(regs.tcycles>=2000);
 ciphergb_destroy(c);
}
void interrupts(){
 auto r=make_rom();
 put(r,0x100,{0x3e,0x01,0xea,0xff,0xff,0xfb,0x76,0x18,0xfe});
 put(r,0x40,{0x3e,0x55,0xea,0x10,0xc0,0xd9});
 CipherCore* c=ciphergb_create();CHECK(ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_run_cycles(c,71000);
 CHECK(ciphergb_debug_read(c,0xc010)==0x55);
 CHECK(ciphergb_invalid_opcodes(c)==0);
 ciphergb_destroy(c);
}
void timer_joyp_dma(){
 auto r=make_rom();CipherCore* c=ciphergb_create();CHECK(ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_debug_write(c,0xff40,0); // disable LCD
 ciphergb_debug_write(c,0xff05,0);ciphergb_debug_write(c,0xff07,0x05);
 ciphergb_run_cycles(c,160);
 CHECK(ciphergb_debug_read(c,0xff05)>0);
 ciphergb_debug_write(c,0xff00,0x10);ciphergb_set_buttons(c,CIPHER_BUTTON_A);
 CHECK((ciphergb_debug_read(c,0xff00)&1)==0);
 CHECK((ciphergb_debug_read(c,0xff0f)&0x10)!=0);
 for(unsigned i=0;i<160;i++)ciphergb_debug_write(c,uint16_t(0xc000+i),uint8_t(i));
 ciphergb_debug_write(c,0xff46,0xc0);
 CHECK(ciphergb_debug_read(c,0xfe10)!=0x10); // DMA is no longer instantaneous
 ciphergb_run_cycles(c,652); // 160 x 4 T-cycles, plus instruction boundary
 for(unsigned i=0;i<160;i++)CHECK(ciphergb_debug_read(c,uint16_t(0xfe00+i))==uint8_t(i));
 ciphergb_destroy(c);
}
void banking(){
 auto r=make_rom(0,64,3);r[0x149]=3;
 for(size_t i=0;i<64;i++)r[i*0x4000]=uint8_t(i);
 CipherCore* c=ciphergb_create();CHECK(ciphergb_load_rom(c,r.data(),r.size())==0);
 CHECK(ciphergb_debug_read(c,0x4000)==1);
 ciphergb_debug_write(c,0x2000,2);CHECK(ciphergb_debug_read(c,0x4000)==2);
 ciphergb_debug_write(c,0x4000,1);CHECK(ciphergb_debug_read(c,0x4000)==34);
 ciphergb_debug_write(c,0x6000,1);CHECK(ciphergb_debug_read(c,0)==32);
 ciphergb_debug_write(c,0x0000,0x0a);
 ciphergb_debug_write(c,0xa000,0x72);
 CHECK(ciphergb_debug_read(c,0xa000)==0x72);
 ciphergb_destroy(c);
}
void renderer(){
 auto r=make_rom(0);CipherCore* c=ciphergb_create();CHECK(ciphergb_load_rom(c,r.data(),r.size())==0);
 // Monochrome first tile: raw color 1 with configurable BGP grayscale mapping.
 ciphergb_debug_write(c,0xff40,0);
 for(int i=0;i<16;i+=2){ciphergb_debug_write(c,uint16_t(0x8000+i),0xff);ciphergb_debug_write(c,uint16_t(0x8000+i+1),0);}
 ciphergb_debug_write(c,0xff47,0xe4); // palette 0,1,2,3
 ciphergb_debug_write(c,0xff40,0x91);
 ciphergb_run_frame(c);
 CHECK(ciphergb_framebuffer(c)[0]==0xff88c070u);
 CHECK(ciphergb_debug_read(c,0xff44)<154);
 ciphergb_destroy(c);
}
void serial(){
 auto r=make_rom();put(r,0x100,{0x3e,'X',0xe0,0x01,0x3e,0x81,0xe0,0x02,0x18,0xfe});
 CipherCore* c=ciphergb_create();CHECK(ciphergb_load_rom(c,r.data(),r.size())==0);
 ciphergb_run_cycles(c,4400);
 CHECK(std::string(ciphergb_serial_output(c))=="X");ciphergb_destroy(c);
}
}
int main(){cpu_test();interrupts();timer_joyp_dma();banking();renderer();serial();std::cout<<"CP04 implementation: CPU/interrupts/timer/joypad/DMA/MBC/DMG PPU/serial PASS\n";}
