// CipherGB — Created by Jacob Hodgkins
#include "cipher_gbc_core_api.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>
int main(int argc,char** argv){
 if(argc<2){std::cerr<<"Usage: cipher_headless ROM.gb [frames=120]\n";return 2;}
 std::ifstream f(argv[1],std::ios::binary|std::ios::ate);
 if(!f){std::cerr<<"Error: cannot open ROM\n";return 2;}
 auto n=f.tellg();if(n<0||n>64*1024*1024){std::cerr<<"Invalid ROM size\n";return 2;}
 std::vector<uint8_t> r(size_t(n),0);f.seekg(0);f.read(reinterpret_cast<char*>(r.data()),n);
 if(!f||r.size()<0x150){std::cerr<<"Invalid ROM bytes\n";return 2;}
 int frames=argc>2?std::max(1,std::min(10000,std::atoi(argv[2]))):120;
 CipherCore* c=ciphergbc_create();
 int err=ciphergbc_load_rom(c,r.data(),r.size());
 if(err){std::cerr<<"Rejected ROM: "<<err<<'\n';ciphergbc_destroy(c);return 3;}
 for(int i=0;i<frames;i++)ciphergbc_run_frame(c);
 CipherCpuRegisters s{};
 ciphergbc_debug_cpu(c,&s);
 auto serial=ciphergbc_serial_output(c);
 auto invalid=ciphergbc_invalid_opcodes(c);
 auto* pixels=ciphergbc_framebuffer(c);
 unsigned long long checksum=1469598103934665603ULL;
 unsigned long different=0;unsigned first=pixels[0];
 for(int i=0;i<160*144;i++){checksum^=pixels[i];checksum*=1099511628211ULL;if(pixels[i]!=first)++different;}
 std::cout<<"mode="<<"CGB"<<" frames="<<frames<<" pc="<<std::hex<<s.pc<<" sp="<<s.sp<<std::dec<<" invalid_opcodes="<<invalid<<"\n";
 std::cout<<"screen_hash="<<std::hex<<checksum<<std::dec<<" pixels_different_from_top_left="<<different<<"\n";
 std::cout<<"mooneye_signature="<<((s.b==3&&s.c==5&&s.d==8&&s.e==13&&s.h==21&&s.l==34)?"YES":"NO")<<'\n';
 std::cout<<"serial="<<serial<<'\n';
 std::cout<<"cpu A="<<std::hex<<unsigned(s.a)<<" F="<<unsigned(s.f)<<" BC="<<unsigned(s.b)*256+unsigned(s.c)<<" DE="<<unsigned(s.d)*256+unsigned(s.e)<<" HL="<<unsigned(s.h)*256+unsigned(s.l)<<" IME="<<unsigned(s.ime)<<" HALT="<<unsigned(s.halted)<<" IF="<<unsigned(ciphergbc_debug_read(c,0xff0f))<<" IE="<<unsigned(ciphergbc_debug_read(c,0xffff))<<" op:";
 for(int k=0;k<12;k++)std::cout<<" "<<unsigned(ciphergbc_debug_read(c,uint16_t(s.pc+k)));
 std::cout<<std::dec<<"\n";
 ciphergbc_destroy(c);
}
