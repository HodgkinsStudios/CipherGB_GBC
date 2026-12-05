#pragma once
#include <array>
#include <vector>
#include <cstdint>
namespace cipher {
// Serial 93LC56 in 16-bit organization. Digital pin model; programming
// completion is instantaneous (analog write timing is not yet measured).
struct Mbc7Device {
 bool gate=false,latched=false,armed=false,write_enable=false,cs=false,clk=false,do_bit=true;
 uint16_t x=0x8000,y=0x8000,host_x=0x81d0,host_y=0x81d0,shift=0;
 unsigned bits=0,addr=0,remaining=0; enum Phase {Start,Command,Read,Write,WriteAll,Done} phase=Start;
 uint8_t pins=0;
 void reset(){gate=latched=armed=write_enable=cs=clk=false;do_bit=true;x=y=0x8000;phase=Start;bits=addr=remaining=shift=pins=0;}
 static uint16_t word(const std::vector<uint8_t>& e,unsigned a){a=(a&127)*2;return uint16_t((e[a]<<8)|e[a+1]);}
 static void store(std::vector<uint8_t>& e,unsigned a,uint16_t w){a=(a&127)*2;e[a]=uint8_t(w>>8);e[a+1]=uint8_t(w);}
 uint8_t read(uint16_t a)const{
  if(a>=0xb000)return 0xff;
  switch(a&0xf0){case 0x20:return uint8_t(x);case 0x30:return uint8_t(x>>8);case 0x40:return uint8_t(y);case 0x50:return uint8_t(y>>8);case 0x60:return 0;case 0x80:return uint8_t((pins&0xc2)|do_bit);default:return 0xff;}
 }
 void write(uint16_t a,uint8_t v,std::vector<uint8_t>& e){
  if(a>=0xb000)return;
  if((a&0xf0)==0 && v==0x55){x=y=0x8000;armed=true;latched=false;}
  else if((a&0xf0)==0x10 && v==0xaa && armed){x=host_x;y=host_y;armed=false;latched=true;}
  else if((a&0xf0)==0x80)serial(v,e);
 }
 void serial(uint8_t v,std::vector<uint8_t>& e){
  const bool new_cs=v&0x80,new_clk=v&0x40,di=v&2;
  pins=v;
  if(!new_cs || !cs){phase=Start;bits=0;shift=0;do_bit=true;}
  if(new_cs && !clk && new_clk){
   switch(phase){
    case Start:if(di){phase=Command;shift=0;bits=0;}break;
    case Command:
     shift=uint16_t((shift<<1)|di);
     if(++bits==10){unsigned op=shift>>8;addr=shift&127;bits=0;
      switch(op){
       case 2:phase=Read;remaining=16;shift=word(e,addr);do_bit=false;break;
       case 1:phase=Write;shift=0;break;
       case 3:if(write_enable)store(e,addr,0xffff);phase=Done;break;
       case 0:switch((shift>>6)&3){case 0:write_enable=false;phase=Done;break;case 3:write_enable=true;phase=Done;break;case 2:if(write_enable)for(auto& b:e)b=0xff;phase=Done;break;case 1:phase=WriteAll;shift=0;break;}break;
      }
     }break;
    case Read:do_bit=(shift&0x8000)!=0;shift=uint16_t(shift<<1);if(--remaining==0){addr=(addr+1)&127;shift=word(e,addr);remaining=16;}break;
    case Write:case WriteAll:shift=uint16_t((shift<<1)|di);if(++bits==16){if(write_enable){if(phase==Write)store(e,addr,shift);else for(unsigned i=0;i<128;i++)store(e,i,shift);}phase=Done;do_bit=true;}break;
    case Done:do_bit=true;break;
   }
  }
  cs=new_cs;clk=new_clk;
 }
};
// HuC3's nibble-addressed MCU mailbox. Unknown firmware commands and tone
// generation are not fabricated. RTC uses emulated seconds and minute/day
// counters; mailbox processing is synchronous until physical timing is known.
struct HuC3Device {
 std::array<uint8_t,256> mem{};uint8_t select=0,command=0,index=0,response=0,seconds=0;bool led=false;
 void reset(){select=command=index=response=0;led=false;}
 unsigned get(unsigned a,unsigned n)const{unsigned v=0;for(unsigned i=0;i<n;i++)v|=unsigned(mem[a+i]&15)<<(4*i);return v;}
 void put(unsigned a,unsigned n,unsigned v){for(unsigned i=0;i<n;i++)mem[a+i]=uint8_t((v>>(4*i))&15);}
 void advance(uint64_t elapsed){uint64_t s=elapsed+seconds;seconds=uint8_t(s%60);uint64_t m=get(0x10,3)+s/60;put(0x10,3,unsigned(m%1440));put(0x13,3,unsigned((get(0x13,3)+m/1440)&4095));}
 void execute(){unsigned arg=command&15;response=arg;switch(command>>4){
 case 1:response=mem[index++]&15;break;
 case 3:mem[index++]=uint8_t(arg);break;
 case 4:index=uint8_t((index&0xf0)|arg);break;
 case 5:index=uint8_t((index&15)|(arg<<4));break;
 case 6:if(arg==0){for(unsigned i=0;i<6;i++)mem[i]=mem[0x10+i];mem[6]=0;}
  else if(arg==1){unsigned old=get(0x13,3)*1440+get(0x10,3),event=get(0x5b,3)*1440+get(0x58,3);unsigned now=get(3,3)*1440+get(0,3);constexpr unsigned period=4096*1440;unsigned shifted=(event+period-old+now)%period;put(0x10,3,now%1440);put(0x13,3,now/1440);put(0x58,3,shifted%1440);put(0x5b,3,shifted/1440);seconds=0;}
  else if(arg==2){response=1;}
  break;
 default:break;}}
 uint8_t read(bool input)const{switch(select){case 0xc:return uint8_t(0x80|(command&0x70)|response);case 0xd:return 0xff;case 0xe:return uint8_t(0xc0|input);default:return 0xff;}}
 void write(uint8_t v){if(select==0xb)command=v&0x7f;else if(select==0xd && !(v&1))execute();else if(select==0xe)led=v&1;}
};
}
