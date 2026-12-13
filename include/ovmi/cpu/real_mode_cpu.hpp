#pragma once
#include "ovmi/memory/memory.hpp"
#include <cstdint>
namespace ovmi {
enum class RealModeState { Ready, Running, Halted, Faulted };
struct RealModeRegisters {
 std::uint16_t ax=0,cx=0,dx=0,bx=0,sp=0,bp=0,si=0,di=0;
 std::uint16_t cs=0,ds=0,es=0,ss=0,ip=0;
 bool carry=false,parity=false,auxiliary=false,zero=false,sign=false,trap=false,interrupt=false,direction=false,overflow=false;
};
class RealModeCpu {
public:
 explicit RealModeCpu(Memory& memory);
 void reset(std::uint16_t cs=0,std::uint16_t ip=0x7C00) noexcept;
 void step(); void run(std::uint64_t instruction_limit);
 RealModeState state() const noexcept; const RealModeRegisters& registers() const noexcept;
 const char* last_error() const noexcept; Memory& memory() noexcept;
 void set_interrupt_handler(void (*handler)(RealModeCpu&,std::uint8_t,void*),void* context=nullptr) noexcept;
 std::uint32_t physical_address(std::uint16_t segment,std::uint16_t offset) const noexcept;
private:
 std::uint8_t fetch8(); std::uint16_t fetch16();
 std::uint8_t read8(std::uint32_t) const; std::uint16_t read16(std::uint32_t) const;
 void write8(std::uint32_t,std::uint8_t); void write16(std::uint32_t,std::uint16_t);
 std::uint16_t& reg16(unsigned); std::uint8_t reg8(unsigned) const; void set_reg8(unsigned,std::uint8_t);
 std::uint16_t effective_offset(unsigned,unsigned);
 void set_logic_flags(std::uint16_t,unsigned); void set_add_flags(std::uint16_t,std::uint16_t,std::uint32_t,unsigned);
 void set_sub_flags(std::uint16_t,std::uint16_t,std::uint32_t,unsigned);
 bool condition(unsigned) const noexcept; void push(std::uint16_t); std::uint16_t pop();
 void fail(const char*) noexcept;
 Memory& memory_; RealModeRegisters r_{}; RealModeState state_=RealModeState::Ready; const char* error_="";
 void (*interrupt_handler_)(RealModeCpu&,std::uint8_t,void*)=nullptr; void* interrupt_context_=nullptr;
};
}
