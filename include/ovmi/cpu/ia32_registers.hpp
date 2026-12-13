#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include "ovmi/memory/memory.hpp"
namespace ovmi {
enum class Ia32Segment : unsigned { ES=0, CS=1, SS=2, DS=3, FS=4, GS=5 };
struct DescriptorTableRegister { std::uint16_t limit=0; std::uint32_t base=0; };
class Ia32RegisterFile {
public:
 std::uint32_t gpr(unsigned i) const noexcept { return gpr_[i&7U]; }
 void set_gpr(unsigned i,std::uint32_t v) noexcept { gpr_[i&7U]=v; }
 std::uint16_t gpr16(unsigned i) const noexcept { return static_cast<std::uint16_t>(gpr_[i&7U]); }
 void set_gpr16(unsigned i,std::uint16_t v) noexcept { auto& r=gpr_[i&7U]; r=(r&0xFFFF0000U)|v; }
 std::uint8_t gpr8(unsigned i) const noexcept { const auto n=i&7U; if(n<4U)return static_cast<std::uint8_t>(gpr_[n]); return static_cast<std::uint8_t>(gpr_[n-4U]>>8U); }
 void set_gpr8(unsigned i,std::uint8_t v) noexcept { const auto n=i&7U; auto& r=gpr_[n<4U?n:n-4U]; if(n<4U)r=(r&0xFFFFFF00U)|v;else r=(r&0xFFFF00FFU)|(static_cast<std::uint32_t>(v)<<8U); }
 std::uint32_t eip() const noexcept { return eip_; }
 void set_eip(std::uint32_t v) noexcept { eip_=v; }
 std::uint32_t eflags() const noexcept { return eflags_; }
 void set_eflags(std::uint32_t v) noexcept { eflags_=v|2U; }
 std::uint16_t segment(Ia32Segment s) const noexcept { return segments_[static_cast<unsigned>(s)]; }
 void set_segment(Ia32Segment s,std::uint16_t v) noexcept { segments_[static_cast<unsigned>(s)]=v; }
 std::uint32_t control(unsigned i) const noexcept { return i<5U?control_[i]:0U; }
 void set_control(unsigned i,std::uint32_t v) noexcept { if(i<5U)control_[i]=v; }
 const DescriptorTableRegister& gdtr() const noexcept { return gdtr_; }
 const DescriptorTableRegister& idtr() const noexcept { return idtr_; }
 void set_gdtr(DescriptorTableRegister v) noexcept { gdtr_=v; }
 void set_idtr(DescriptorTableRegister v) noexcept { idtr_=v; }
 void reset() noexcept { gpr_.fill(0); segments_.fill(0); control_.fill(0); eip_=0; eflags_=2; gdtr_={}; idtr_={}; }
private:
 std::array<std::uint32_t,8> gpr_{};
 std::array<std::uint16_t,6> segments_{};
 std::array<std::uint32_t,5> control_{}; // CR0..CR4; CR1 is reserved
 std::uint32_t eip_=0, eflags_=2;
 DescriptorTableRegister gdtr_{}, idtr_{};
};

struct Ia32Selector {
 std::uint16_t value=0;
 unsigned index() const noexcept { return value >> 3U; }
 bool uses_ldt() const noexcept { return (value & 4U)!=0; }
 unsigned rpl() const noexcept { return value & 3U; }
};
struct Ia32SegmentDescriptor {
 std::uint32_t base=0, limit=0;
 std::uint8_t access=0, flags=0;
 bool system() const noexcept { return (access & 0x10U)==0; }
 unsigned type() const noexcept { return access & 0x0FU; }
 unsigned dpl() const noexcept { return (access >> 5U)&3U; }
 bool present() const noexcept { return (access & 0x80U)!=0; }
 bool executable() const noexcept { return (type() & 8U)!=0; }
 bool readable_or_writable() const noexcept { return (type() & 2U)!=0; }
 bool granularity_4k() const noexcept { return (flags & 8U)!=0; }
 bool default_32bit() const noexcept { return (flags & 4U)!=0; }
};
inline Ia32SegmentDescriptor decode_ia32_segment_descriptor(const std::array<std::uint8_t,8>& b) noexcept {
 Ia32SegmentDescriptor d;
 d.limit=static_cast<std::uint32_t>(b[0])|(static_cast<std::uint32_t>(b[1])<<8U)|((static_cast<std::uint32_t>(b[6])&0x0FU)<<16U);
 d.base=static_cast<std::uint32_t>(b[2])|(static_cast<std::uint32_t>(b[3])<<8U)|(static_cast<std::uint32_t>(b[4])<<16U)|(static_cast<std::uint32_t>(b[7])<<24U);
 d.access=b[5]; d.flags=static_cast<std::uint8_t>(b[6]>>4U);
 if(d.granularity_4k()) d.limit=(d.limit<<12U)|0xFFFU;
 return d;
}
inline bool ia32_selector_within_table(Ia32Selector s,std::uint16_t table_limit) noexcept {
 if(s.index()==0U) return true;
 return (s.index()*8U+7U)<=table_limit;
}

inline std::optional<Ia32SegmentDescriptor> read_ia32_gdt_descriptor(const Memory& memory,DescriptorTableRegister gdtr,Ia32Selector selector) {
 if(selector.index()==0U) return std::nullopt;
 if(selector.uses_ldt()) throw std::invalid_argument("LDT selector requires a loaded LDTR");
 if(!ia32_selector_within_table(selector,gdtr.limit)) throw std::out_of_range("GDT selector exceeds GDTR limit");
 const std::uint64_t address=static_cast<std::uint64_t>(gdtr.base)+static_cast<std::uint64_t>(selector.index())*8U;
 if(!memory.contains(address,8U)) throw std::out_of_range("GDT descriptor lies outside guest memory");
 std::array<std::uint8_t,8> raw{};
 for(unsigned i=0;i<8U;++i) raw[i]=memory.read8(address+i);
 return decode_ia32_segment_descriptor(raw);
}
\nstruct Ia32SegmentCache {
 std::uint16_t selector=0; std::uint32_t base=0,limit=0; std::uint8_t access=0,flags=0; bool valid=false;
};
class Ia32ProtectedMode {
public:
 explicit Ia32ProtectedMode(Ia32RegisterFile& regs,const Memory& memory):regs_(regs),memory_(memory){}
 bool enabled() const noexcept { return (regs_.control(0)&1U)!=0; }
 void set_cr0(std::uint32_t value) noexcept { regs_.set_control(0,value); }
 void load_gdtr(DescriptorTableRegister value) noexcept { regs_.set_gdtr(value); }
 const Ia32SegmentCache& cache(Ia32Segment s) const noexcept { return caches_[static_cast<unsigned>(s)]; }
 bool load_segment(Ia32Segment target,std::uint16_t selector,unsigned cpl) {
  if(!enabled()) return fail("Protected Mode is not enabled");
  Ia32Selector sel{selector};
  if(sel.index()==0U){ if(target==Ia32Segment::CS||target==Ia32Segment::SS)return fail("Null selector is invalid for CS/SS"); caches_[static_cast<unsigned>(target)]={selector,0,0,0,0,false}; regs_.set_segment(target,selector); return true; }
  if(sel.uses_ldt()) return fail("LDT selector requires LDTR support");
  Ia32SegmentDescriptor d;
  try { auto found=read_ia32_gdt_descriptor(memory_,regs_.gdtr(),sel); if(!found)return fail("Null GDT descriptor"); d=*found; } catch(const std::exception& e){ return fail(e.what()); }
  if(d.system()) return fail("System descriptor cannot be loaded as a data/code segment");
  if(!d.present()) return fail(target==Ia32Segment::SS?"Stack segment not present (#SS)":"Segment not present (#NP)");
  const unsigned rpl=sel.rpl(), effective= cpl>rpl?cpl:rpl;
  if(target==Ia32Segment::CS){ if(!d.executable())return fail("CS requires executable descriptor"); if(d.type()&4U){ if(d.dpl()>cpl)return fail("Conforming code privilege violation"); } else if(d.dpl()!=cpl||rpl>cpl)return fail("Non-conforming code privilege violation"); }
  else if(target==Ia32Segment::SS){ if(d.executable()||!(d.type()&2U)||d.dpl()!=cpl||rpl!=cpl)return fail("Stack segment privilege/type violation"); }
  else { if(d.executable()&&!(d.type()&2U))return fail("Execute-only code segment cannot be loaded as data"); if(!(d.type()&4U)&&d.dpl()<effective)return fail("Data segment privilege violation"); }
  caches_[static_cast<unsigned>(target)]={selector,d.base,d.limit,d.access,d.flags,true}; regs_.set_segment(target,selector); error_.clear(); return true;
 }
 const std::string& last_error() const noexcept { return error_; }
private:
 bool fail(const char* message){error_=message;return false;} bool fail(const std::string& message){error_=message;return false;}
 Ia32RegisterFile& regs_; const Memory& memory_; std::array<Ia32SegmentCache,6> caches_{}; std::string error_;
};
} // namespace ovmi