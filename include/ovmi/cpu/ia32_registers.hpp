#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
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
\n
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
\n} // namespace ovmi