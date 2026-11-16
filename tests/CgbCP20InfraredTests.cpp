#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <cstdio>
#include <vector>
#include <cstdlib>
#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"CP20 IR failed at %d: %s\n",__LINE__,#c);std::exit(1);}}while(0)
int main(){
 std::vector<uint8_t> rom(32768);rom[0x143]=0xc0;
 auto* c=ciphergbc_create();CHECK(c && ciphergbc_load_rom(c,rom.data(),rom.size())==0);
 CHECK(ciphergbc_debug_read(c,0xff56)==0x3e);
 CHECK(ciphergbc_infrared_led(c)==0);
 ciphergbc_debug_write(c,0xff56,0xc1);
 CHECK(ciphergbc_infrared_led(c)==1);
 CHECK(ciphergbc_debug_read(c,0xff56)==0xff);
 ciphergbc_infrared_set_input(c,1);
 ciphergbc_run_cycles(c,4);
 CHECK(ciphergbc_debug_read(c,0xff56)==0xfd); // incoming IR detected, bit1=0
 ciphergbc_debug_write(c,0xff56,0x01); // disable receiver, LED still enabled
 CHECK(ciphergbc_debug_read(c,0xff56)==0x3f);
 ciphergbc_debug_write(c,0xff56,0xc0); // enable RX but turn LED off
 CHECK(ciphergbc_infrared_led(c)==0);
 CHECK(ciphergbc_debug_read(c,0xff56)==0xfc);
 ciphergbc_infrared_set_input(c,0);
 ciphergbc_run_cycles(c,4);
 CHECK(ciphergbc_debug_read(c,0xff56)==0xfe);
 ciphergbc_reset(c);CHECK(ciphergbc_infrared_led(c)==0);
 ciphergbc_destroy(c);
 rom[0x143]=0;
 auto* g=ciphergb_create();CHECK(g && ciphergb_load_rom(g,rom.data(),rom.size())==0);
 ciphergb_debug_write(g,0xff56,0xc1);
 CHECK(ciphergb_debug_read(g,0xff56)==0xff);
 CHECK(ciphergb_infrared_led(g)==0);
 ciphergb_destroy(g);
 std::puts("CP20 CGB optical RP readback and LED: PASS");
}
