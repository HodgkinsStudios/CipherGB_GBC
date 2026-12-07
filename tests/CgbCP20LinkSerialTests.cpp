// CP20 original synthetic serial-link and external-clock edge tests.
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"CP20 link serial failed at %d: %s\n",__LINE__,#c);std::exit(1);}}while(0)
static std::vector<uint8_t> cart(bool color){
 std::vector<uint8_t> data(32768,0);data[0x143]=color?0xc0:0;return data;
}
int main(){
 auto color=cart(true),mono=cart(false);
 CipherCore* slave=ciphergb_create();
 CipherCore* master=ciphergbc_create();
 CHECK(slave && master);
 CHECK(ciphergb_load_rom(slave,mono.data(),mono.size())==0);
 CHECK(ciphergbc_load_rom(master,color.data(),color.size())==0);
 // External SC.0=0 must not progress on CPU cycles, or on ignored edges.
 ciphergb_debug_write(slave,0xff01,0x5a);
 ciphergb_debug_write(slave,0xff02,0x80);
 CHECK(ciphergb_serial_data_out(slave)==0);
 ciphergb_run_cycles(slave,8192);
 CHECK(ciphergb_debug_read(slave,0xff01)==0x5a);
 CHECK((ciphergb_debug_read(slave,0xff02)&0x80)!=0);
 CHECK((ciphergb_debug_read(slave,0xff0f)&8)==0);
 // Link CGB fast internal master to the external-clock monochrome slave.
 // Each host exchange samples BOTH outgoing data bits before the clock edge.
 ciphergbc_debug_write(master,0xff01,0xc3);
 ciphergbc_debug_write(master,0xff02,0x83); // 16 CPU T per bit
 for(int bit=0;bit<8;bit++){
  const int slave_out=ciphergb_serial_data_out(slave);
  const int master_out=ciphergbc_serial_data_out(master);
  ciphergbc_serial_set_input(master,slave_out);
  CHECK(ciphergb_serial_external_edge(slave,master_out)==1);
  ciphergbc_run_cycles(master,16);
  if(bit<7){
   CHECK((ciphergb_debug_read(slave,0xff02)&0x80)!=0);
   CHECK((ciphergbc_debug_read(master,0xff02)&0x80)!=0);
  }
 }
 CHECK(ciphergb_debug_read(slave,0xff01)==0xc3);
 CHECK(ciphergbc_debug_read(master,0xff01)==0x5a);
 CHECK((ciphergb_debug_read(slave,0xff0f)&8)!=0);
 CHECK((ciphergbc_debug_read(master,0xff0f)&8)!=0);
 CHECK((ciphergb_debug_read(slave,0xff02)&0x80)==0);
 CHECK((ciphergbc_debug_read(master,0xff02)&0x80)==0);
 CHECK(ciphergb_serial_external_edge(slave,1)==0);
 CHECK(ciphergb_serial_data_out(slave)==0); // 0x5a ends with a zero bit
 // A transfer set for internal clock rejects host-supplied edges.
 ciphergb_debug_write(slave,0xff01,0xe7);
 ciphergb_debug_write(slave,0xff02,0x81);
 CHECK(ciphergb_serial_external_edge(slave,0)==0);
 CHECK(ciphergb_debug_read(slave,0xff01)==0xe7);
 // SC write/restart resets bit counter and shifts a new byte.
 ciphergb_debug_write(slave,0xff02,0x80);
 CHECK(ciphergb_serial_external_edge(slave,0)==1);
 ciphergb_debug_write(slave,0xff01,0xff);
 ciphergb_debug_write(slave,0xff02,0x80);
 for(int i=0;i<8;i++)CHECK(ciphergb_serial_external_edge(slave,0)==1);
 CHECK(ciphergb_debug_read(slave,0xff01)==0);
 // Unconnected link input is pulled HIGH on a stand-alone internal clock.
 ciphergbc_debug_write(master,0xff01,0x00);
 ciphergbc_debug_write(master,0xff02,0x83);
 ciphergbc_serial_set_input(master,1);
 ciphergbc_run_cycles(master,124);
 CHECK((ciphergbc_debug_read(master,0xff02)&0x80)!=0);
 ciphergbc_run_cycles(master,4);
 CHECK(ciphergbc_debug_read(master,0xff01)==0xff);
 CHECK((ciphergbc_debug_read(master,0xff02)&0x80)==0);
 // CGB serial shifts on divider-aligned edges, not elapsed time from SC.
 CHECK(ciphergbc_load_rom(master,color.data(),color.size())==0);
 ciphergbc_debug_write(master,0xff04,0);
 ciphergbc_run_cycles(master,128);
 ciphergbc_debug_write(master,0xff01,0);
 ciphergbc_debug_write(master,0xff02,0x81);
 ciphergbc_run_cycles(master,380);
 CHECK(ciphergbc_debug_read(master,0xff01)==0);
 ciphergbc_run_cycles(master,4);
 CHECK(ciphergbc_debug_read(master,0xff01)==1);
 // A falling selected DIV bit clocks the internal half-period latch.
 CHECK(ciphergbc_load_rom(master,color.data(),color.size())==0);
 ciphergbc_debug_write(master,0xff04,0);
 ciphergbc_debug_write(master,0xff01,0);
 ciphergbc_debug_write(master,0xff02,0x81);
 ciphergbc_run_cycles(master,384);
 CHECK(ciphergbc_debug_read(master,0xff01)==0);
 ciphergbc_debug_write(master,0xff04,0);
 CHECK(ciphergbc_debug_read(master,0xff01)==1);
 CHECK((ciphergbc_debug_read(master,0xff02)&0x80)!=0);
 ciphergb_destroy(slave);ciphergbc_destroy(master);
 std::puts("CP20 serial link external/internal clock: PASS");
}
