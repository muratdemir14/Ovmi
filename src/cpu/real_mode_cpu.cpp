#include "ovmi/cpu/real_mode_cpu.hpp"
#include <cstdint>
#include <stdexcept>
namespace ovmi {
namespace {
constexpr std::uint16_t CF=1U,PF=4U,AF=16U,ZF=64U,SF=128U,TF=256U,IF=512U,DF=1024U,OF=2048U;
bool even_parity(std::uint8_t v){v^=v>>4;v&=15;return ((0x6996U>>v)&1U)==0;}
}
RealModeCpu::RealModeCpu(Memory&m):memory_(m){}
void RealModeCpu::reset(std::uint16_t cs,std::uint16_t ip)noexcept{r_={};r_.cs=cs;r_.ip=ip;r_.sp=0xFFFE;state_=RealModeState::Ready;error_="";}
RealModeState RealModeCpu::state()const noexcept{return state_;}
const RealModeRegisters& RealModeCpu::registers()const noexcept{return r_;}
const char* RealModeCpu::last_error()const noexcept{return error_;}
Memory& RealModeCpu::memory()noexcept{return memory_;}
void RealModeCpu::set_interrupt_handler(void(*h)(RealModeCpu&,std::uint8_t,void*),void*c)noexcept{interrupt_handler_=h;interrupt_context_=c;}
std::uint32_t RealModeCpu::physical_address(std::uint16_t s,std::uint16_t o)const noexcept{return ((static_cast<std::uint32_t>(s)<<4U)+o)&0xFFFFFU;}
std::uint8_t RealModeCpu::read8(std::uint32_t a)const{return memory_.read8(a&0xFFFFFU);}
std::uint16_t RealModeCpu::read16(std::uint32_t a)const{return static_cast<std::uint16_t>(read8(a)|(static_cast<std::uint16_t>(read8(a+1))<<8U));}
void RealModeCpu::write8(std::uint32_t a,std::uint8_t v){memory_.write8(a&0xFFFFFU,v);}
void RealModeCpu::write16(std::uint32_t a,std::uint16_t v){write8(a,static_cast<std::uint8_t>(v));write8(a+1,static_cast<std::uint8_t>(v>>8U));}
std::uint8_t RealModeCpu::fetch8(){auto v=read8(physical_address(r_.cs,r_.ip));++r_.ip;return v;}
std::uint16_t RealModeCpu::fetch16(){auto lo=fetch8();return static_cast<std::uint16_t>(lo|(static_cast<std::uint16_t>(fetch8())<<8U));}
std::uint16_t& RealModeCpu::reg16(unsigned i){switch(i&7U){case 0:return r_.ax;case 1:return r_.cx;case 2:return r_.dx;case 3:return r_.bx;case 4:return r_.sp;case 5:return r_.bp;case 6:return r_.si;default:return r_.di;}}
std::uint8_t RealModeCpu::reg8(unsigned i)const{
 std::uint16_t v=0;
 switch(i&3U){case 0:v=r_.ax;break;case 1:v=r_.cx;break;case 2:v=r_.dx;break;default:v=r_.bx;break;}
 return static_cast<std::uint8_t>((i&4U)?v>>8U:v);
}
void RealModeCpu::set_reg8(unsigned i,std::uint8_t v){auto&t=reg16(i&3U);t=static_cast<std::uint16_t>((i&4U)?((t&0xFFU)|(static_cast<std::uint16_t>(v)<<8U)):((t&0xFF00U)|v));}
std::uint16_t RealModeCpu::effective_offset(unsigned mod,unsigned rm){
 if(mod==3)throw std::runtime_error("No memory effective address");
 std::uint16_t b=0;switch(rm&7U){case 0:b=static_cast<std::uint16_t>(r_.bx+r_.si);break;case 1:b=static_cast<std::uint16_t>(r_.bx+r_.di);break;case 2:b=static_cast<std::uint16_t>(r_.bp+r_.si);break;case 3:b=static_cast<std::uint16_t>(r_.bp+r_.di);break;case 4:b=r_.si;break;case 5:b=r_.di;break;case 6:if(mod==0)return fetch16();b=r_.bp;break;default:b=r_.bx;break;}
 if(mod==1)b=static_cast<std::uint16_t>(b+static_cast<std::int8_t>(fetch8()));else if(mod==2)b=static_cast<std::uint16_t>(b+static_cast<std::int16_t>(fetch16()));return b;
}
void RealModeCpu::set_logic_flags(std::uint16_t v,unsigned w){v=static_cast<std::uint16_t>(v&(w==8?0xFFU:0xFFFFU));r_.zero=v==0;r_.sign=(v&(w==8?0x80U:0x8000U))!=0;r_.parity=even_parity(static_cast<std::uint8_t>(v));r_.carry=false;r_.overflow=false;r_.auxiliary=false;}
void RealModeCpu::set_add_flags(std::uint16_t a,std::uint16_t b,std::uint32_t z,unsigned w){const std::uint32_t m=w==8?255U:65535U;const auto v=static_cast<std::uint16_t>(z&m);r_.carry=z>m;r_.auxiliary=((a&15U)+(b&15U))>15U;r_.overflow=((~(a^b)&(a^v)&(w==8?128U:32768U))!=0);r_.zero=v==0;r_.sign=(v&(w==8?128U:32768U))!=0;r_.parity=even_parity(static_cast<std::uint8_t>(v));}
void RealModeCpu::set_sub_flags(std::uint16_t a,std::uint16_t b,std::uint32_t z,unsigned w){const std::uint32_t m=w==8?255U:65535U;const auto v=static_cast<std::uint16_t>(z&m);r_.carry=a<b;r_.auxiliary=(a&15U)<(b&15U);r_.overflow=(((a^b)&(a^v)&(w==8?128U:32768U))!=0);r_.zero=v==0;r_.sign=(v&(w==8?128U:32768U))!=0;r_.parity=even_parity(static_cast<std::uint8_t>(v));}
bool RealModeCpu::condition(unsigned c)const noexcept{switch(c&15U){case 0:return r_.overflow;case 1:return !r_.overflow;case 2:return r_.carry;case 3:return !r_.carry;case 4:return r_.zero;case 5:return !r_.zero;case 6:return r_.carry||r_.zero;case 7:return !r_.carry&&!r_.zero;case 8:return r_.sign;case 9:return !r_.sign;case 10:return r_.parity;case 11:return !r_.parity;case 12:return r_.sign!=r_.overflow;case 13:return r_.sign==r_.overflow;case 14:return r_.zero||(r_.sign!=r_.overflow);default:return !r_.zero&&(r_.sign==r_.overflow);}}
void RealModeCpu::push(std::uint16_t v){r_.sp=static_cast<std::uint16_t>(r_.sp-2);write16(physical_address(r_.ss,r_.sp),v);}
std::uint16_t RealModeCpu::pop(){auto v=read16(physical_address(r_.ss,r_.sp));r_.sp=static_cast<std::uint16_t>(r_.sp+2);return v;}
void RealModeCpu::fail(const char*m)noexcept{state_=RealModeState::Faulted;error_=m;}
void RealModeCpu::step(){
 if(state_==RealModeState::Halted||state_==RealModeState::Faulted)return;state_=RealModeState::Running;
 try{
  auto op=fetch8();std::uint16_t*seg_override=nullptr;bool repeat=false;
  for(unsigned n=0;n<8;++n){if(op==0xF2||op==0xF3){repeat=true;op=fetch8();}else if(op==0x26){seg_override=&r_.es;op=fetch8();}else if(op==0x2E){seg_override=&r_.cs;op=fetch8();}else if(op==0x36){seg_override=&r_.ss;op=fetch8();}else if(op==0x3E){seg_override=&r_.ds;op=fetch8();}else break;}
  if(op==0x90)return;if(op==0xF4){state_=RealModeState::Halted;return;}
  if(op==0xA4||op==0xA5){const unsigned width=op==0xA4?1U:2U;std::uint32_t count=repeat?r_.cx:1U;const auto delta=static_cast<std::int16_t>(r_.direction?-static_cast<int>(width):static_cast<int>(width));while(count--){auto src=physical_address(seg_override?*seg_override:r_.ds,r_.si);auto dst=physical_address(r_.es,r_.di);if(width==1)write8(dst,read8(src));else write16(dst,read16(src));r_.si=static_cast<std::uint16_t>(r_.si+delta);r_.di=static_cast<std::uint16_t>(r_.di+delta);if(repeat)--r_.cx;}return;}
  if(op==0xFA){r_.interrupt=false;return;}if(op==0xFB){r_.interrupt=true;return;}if(op==0xFC){r_.direction=false;return;}if(op==0xFD){r_.direction=true;return;}
  if(op>=0xB8&&op<=0xBF){reg16(op-0xB8)=fetch16();return;}if(op>=0xB0&&op<=0xB7){set_reg8(op-0xB0,fetch8());return;}
  if(op>=0x40&&op<=0x47){auto&v=reg16(op-0x40);bool c=r_.carry;auto a=v;v=static_cast<std::uint16_t>(v+1);set_add_flags(a,1,v,16);r_.carry=c;return;}
  if(op>=0x48&&op<=0x4F){auto&v=reg16(op-0x48);bool c=r_.carry;auto a=v;v=static_cast<std::uint16_t>(v-1);set_sub_flags(a,1,v,16);r_.carry=c;return;}
  if(op>=0x50&&op<=0x57){push(reg16(op-0x50));return;}if(op>=0x58&&op<=0x5F){reg16(op-0x58)=pop();return;}
  if(op>=0x70&&op<=0x7F){auto d=static_cast<std::int8_t>(fetch8());if(condition(op&15U))r_.ip=static_cast<std::uint16_t>(r_.ip+d);return;}
  if(op==0xEB){r_.ip=static_cast<std::uint16_t>(r_.ip+static_cast<std::int8_t>(fetch8()));return;}if(op==0xE9){r_.ip=static_cast<std::uint16_t>(r_.ip+static_cast<std::int16_t>(fetch16()));return;}if(op==0xEA){r_.ip=fetch16();r_.cs=fetch16();return;}
  if(op==0xCD){auto n=fetch8();if(interrupt_handler_){interrupt_handler_(*this,n,interrupt_context_);}else{const auto vector=static_cast<std::uint32_t>(n)*4U;const auto target_ip=read16(vector);const auto target_cs=read16(vector+2U);const std::uint16_t flags=(r_.carry?CF:0)|(r_.parity?PF:0)|(r_.auxiliary?AF:0)|(r_.zero?ZF:0)|(r_.sign?SF:0)|(r_.trap?TF:0)|(r_.interrupt?IF:0)|(r_.direction?DF:0)|(r_.overflow?OF:0);push(flags);push(r_.cs);push(r_.ip);r_.interrupt=false;r_.trap=false;r_.cs=target_cs;r_.ip=target_ip;}return;}
  if(op==0xCF){r_.ip=pop();r_.cs=pop();auto f=pop();r_.carry=f&CF;r_.parity=f&PF;r_.auxiliary=f&AF;r_.zero=f&ZF;r_.sign=f&SF;r_.trap=f&TF;r_.interrupt=f&IF;r_.direction=f&DF;r_.overflow=f&OF;return;}
  if(op==0x9C){std::uint16_t f=(r_.carry?CF:0)|(r_.parity?PF:0)|(r_.auxiliary?AF:0)|(r_.zero?ZF:0)|(r_.sign?SF:0)|(r_.trap?TF:0)|(r_.interrupt?IF:0)|(r_.direction?DF:0)|(r_.overflow?OF:0);push(f);return;}
  if(op==0x9D){auto f=pop();r_.carry=f&CF;r_.parity=f&PF;r_.auxiliary=f&AF;r_.zero=f&ZF;r_.sign=f&SF;r_.trap=f&TF;r_.interrupt=f&IF;r_.direction=f&DF;r_.overflow=f&OF;return;}
  if(op>=0xA0&&op<=0xA3){const auto off=fetch16();const auto*sg=seg_override?seg_override:&r_.ds;const auto p=physical_address(*sg,off);if(op==0xA0)set_reg8(0,read8(p));else if(op==0xA1)r_.ax=read16(p);else if(op==0xA2)write8(p,reg8(0));else write16(p,r_.ax);return;}
  if(op==0x80||op==0x81||op==0x83){const unsigned width=op==0x80?8U:16U;auto m=fetch8();const unsigned mod=m>>6U,ext=(m>>3U)&7U,rm=m&7U;std::uint32_t p=0;if(mod!=3){auto off=effective_offset(mod,rm);auto*sg=seg_override?seg_override:((rm==2||rm==3||(rm==6&&mod!=0))?&r_.ss:&r_.ds);p=physical_address(*sg,off);}const std::uint16_t a=width==8?(mod==3?reg8(rm):read8(p)):(mod==3?reg16(rm):read16(p));std::uint16_t b=0;if(op==0x80)b=fetch8();else if(op==0x81)b=fetch16();else b=static_cast<std::uint16_t>(static_cast<std::int8_t>(fetch8()));const std::uint32_t mask=width==8?0xFFU:0xFFFFU;const std::uint32_t carry=(ext==2&&r_.carry)?1U:((ext==3&&r_.carry)?1U:0U);std::uint32_t z=0;bool write=true;switch(ext){case 0:z=static_cast<std::uint32_t>(a)+b;set_add_flags(a,b,z,width);break;case 1:z=a|b;set_logic_flags(static_cast<std::uint16_t>(z),width);break;case 2:z=static_cast<std::uint32_t>(a)+b+carry;set_add_flags(a,static_cast<std::uint16_t>(b+carry),z,width);break;case 3:z=static_cast<std::uint32_t>(a)-b-carry;set_sub_flags(a,static_cast<std::uint16_t>(b+carry),z,width);break;case 4:z=a&b;set_logic_flags(static_cast<std::uint16_t>(z),width);break;case 5:z=static_cast<std::uint32_t>(a)-b;set_sub_flags(a,b,z,width);break;case 6:z=a^b;set_logic_flags(static_cast<std::uint16_t>(z),width);break;default:z=static_cast<std::uint32_t>(a)-b;set_sub_flags(a,b,z,width);write=false;break;}if(write){const auto v=static_cast<std::uint16_t>(z&mask);if(width==8){if(mod==3)set_reg8(rm,static_cast<std::uint8_t>(v));else write8(p,static_cast<std::uint8_t>(v));}else{if(mod==3)reg16(rm)=v;else write16(p,v);}}return;}
  if(op==0x05||op==0x2D||op==0x3D){auto b=fetch16(),a=r_.ax;auto z=op==0x05?static_cast<std::uint32_t>(a)+b:static_cast<std::uint32_t>(a)-b;if(op==0x05){r_.ax=static_cast<std::uint16_t>(z);set_add_flags(a,b,z,16);}else{set_sub_flags(a,b,z,16);if(op==0x2D)r_.ax=static_cast<std::uint16_t>(z);}return;}
  if(op==0x04||op==0x2C||op==0x3C){auto b=fetch8(),a=reg8(0);auto z=op==0x04?static_cast<std::uint32_t>(a)+b:static_cast<std::uint32_t>(a)-b;if(op==0x04){set_reg8(0,static_cast<std::uint8_t>(z));set_add_flags(a,b,z,8);}else{set_sub_flags(a,b,z,8);if(op==0x2C)set_reg8(0,static_cast<std::uint8_t>(z));}return;}
  if(op==0x31||op==0x33||op==0x89||op==0x8B||op==0x39||op==0x3B||op==0x01||op==0x03){
   auto m=fetch8();unsigned mod=m>>6U,reg=(m>>3U)&7U,rm=m&7U;std::uint32_t p=0;std::uint16_t*seg=seg_override?seg_override:&r_.ds;
   if(mod!=3){auto off=effective_offset(mod,rm);if(!seg_override&&(rm==2||rm==3||(rm==6&&mod!=0)))seg=&r_.ss;p=physical_address(*seg,off);}
   auto get=[&](){return mod==3?reg16(rm):read16(p);};auto put=[&](std::uint16_t v){if(mod==3)reg16(rm)=v;else write16(p,v);};
   auto a=get(),b=reg16(reg);std::uint16_t z=0;
   switch(op){case 0x89:put(b);break;case 0x8B:reg16(reg)=a;break;case 0x31:z=a^b;put(z);set_logic_flags(z,16);break;case 0x33:z=b^a;reg16(reg)=z;set_logic_flags(z,16);break;case 0x39:set_sub_flags(a,b,static_cast<std::uint32_t>(a)-b,16);break;case 0x3B:set_sub_flags(b,a,static_cast<std::uint32_t>(b)-a,16);break;case 0x01:z=static_cast<std::uint16_t>(a+b);put(z);set_add_flags(a,b,static_cast<std::uint32_t>(a)+b,16);break;case 0x03:z=static_cast<std::uint16_t>(b+a);reg16(reg)=z;set_add_flags(b,a,static_cast<std::uint32_t>(b)+a,16);break;}return;
  }
  if(op==0x06){push(r_.es);return;}if(op==0x0E){push(r_.cs);return;}if(op==0x16){push(r_.ss);return;}if(op==0x1E){push(r_.ds);return;}
  if(op==0x07){r_.es=pop();return;}if(op==0x17){r_.ss=pop();return;}if(op==0x1F){r_.ds=pop();return;}
  if(op==0x8C||op==0x8E){auto m=fetch8();unsigned mod=m>>6U,sr=(m>>3U)&7U,rm=m&7U;if(sr>3)throw std::runtime_error("Invalid segment register");std::uint16_t*sptr=sr==0?&r_.es:(sr==1?&r_.cs:(sr==2?&r_.ss:&r_.ds));if(op==0x8E&&sr==1)throw std::runtime_error("MOV cannot load CS");if(mod==3){if(op==0x8E)*sptr=reg16(rm);else reg16(rm)=*sptr;}else{auto off=effective_offset(mod,rm);auto*sg=seg_override?seg_override:((rm==2||rm==3||(rm==6&&mod!=0))?&r_.ss:&r_.ds);auto p=physical_address(*sg,off);if(op==0x8E)*sptr=read16(p);else write16(p,*sptr);}return;}
  if(op==0x88||op==0x8A||op==0x30||op==0x32){auto m=fetch8();unsigned mod=m>>6U,reg=(m>>3U)&7U,rm=m&7U;std::uint32_t p=0;if(mod!=3){auto off=effective_offset(mod,rm);auto*sg=seg_override?seg_override:((rm==2||rm==3||(rm==6&&mod!=0))?&r_.ss:&r_.ds);p=physical_address(*sg,off);}auto get=[&](){return mod==3?reg8(rm):read8(p);};auto put=[&](std::uint8_t v){if(mod==3)set_reg8(rm,v);else write8(p,v);};auto a=get(),b=reg8(reg);if(op==0x88)put(b);else if(op==0x8A)set_reg8(reg,a);else if(op==0x30){auto z=static_cast<std::uint8_t>(a^b);put(z);set_logic_flags(z,8);}else{auto z=static_cast<std::uint8_t>(b^a);set_reg8(reg,z);set_logic_flags(z,8);}return;}
  if(op==0xC7||op==0xC6){auto m=fetch8();unsigned mod=m>>6U,ext=(m>>3U)&7U,rm=m&7U;if(ext)throw std::runtime_error("Unsupported MOV extension");if(mod==3){if(op==0xC7)reg16(rm)=fetch16();else set_reg8(rm,fetch8());}else{auto off=effective_offset(mod,rm);auto*seg=seg_override?seg_override:((rm==2||rm==3||(rm==6&&mod!=0))?&r_.ss:&r_.ds);auto p=physical_address(*seg,off);if(op==0xC7)write16(p,fetch16());else write8(p,fetch8());}return;}
  fail("Unsupported real-mode opcode");
 }catch(const std::exception&){fail("Memory access or instruction decode fault");}
}
void RealModeCpu::run(std::uint64_t n){for(std::uint64_t i=0;i<n&&state_!=RealModeState::Halted&&state_!=RealModeState::Faulted;++i)step();}
}
