#pragma once
#include "ovmi/memory/memory.hpp"
#include <cstdint>
#include <stdexcept>
namespace ovmi {
struct Ia32PageFault final : std::runtime_error {
 std::uint32_t linear_address,error_code;
 Ia32PageFault(std::uint32_t a,std::uint32_t c):std::runtime_error("IA-32 page fault"),linear_address(a),error_code(c){}
};
class Ia32Paging32 {
public:
 explicit Ia32Paging32(Memory& m):memory_(m){}
 void set_cr3(std::uint32_t v) noexcept {cr3_=v&0xFFFFF000U;}
 std::uint32_t cr3() const noexcept{return cr3_;}
 void set_enabled(bool v) noexcept{enabled_=v;}
 bool enabled() const noexcept{return enabled_;}
 void set_write_protect(bool v) noexcept{write_protect_=v;}
 std::uint32_t cr2() const noexcept{return cr2_;}
 std::uint32_t translate(std::uint32_t linear,bool write=false,bool user=false){
  if(!enabled_)return linear;
  const std::uint32_t pdea=cr3_+(((linear>>22U)&0x3FFU)*4U);
  if(!memory_.contains(pdea,4))fault(linear,false,write,user);
  const auto pde=memory_.read32(pdea);
  if(!(pde&1U))fault(linear,false,write,user);
  if(pde&(1U<<7U))fault(linear,true,write,user,true);
  const std::uint32_t ptea=(pde&0xFFFFF000U)+(((linear>>12U)&0x3FFU)*4U);
  if(!memory_.contains(ptea,4))fault(linear,false,write,user);
  const auto pte=memory_.read32(ptea);
  if(!(pte&1U))fault(linear,false,write,user);
  const bool u=(pde&pte&4U)!=0, w=(pde&pte&2U)!=0;
  if(user&&!u)fault(linear,true,write,true);
  if(write&&!w&&(user||write_protect_))fault(linear,true,true,user);
  memory_.write32(pdea,pde|(1U<<5U));
  memory_.write32(ptea,pte|(1U<<5U)|(write?(1U<<6U):0U));
  return (pte&0xFFFFF000U)|(linear&0xFFFU);
 }
private:
 [[noreturn]] void fault(std::uint32_t a,bool present,bool write,bool user,bool reserved=false){
  cr2_=a; throw Ia32PageFault(a,(present?1U:0U)|(write?2U:0U)|(user?4U:0U)|(reserved?8U:0U));
 }
 Memory& memory_; std::uint32_t cr3_=0,cr2_=0; bool enabled_=false,write_protect_=false;
};
} // namespace ovmi
