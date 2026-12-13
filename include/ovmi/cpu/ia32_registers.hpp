#pragma once
#include <array>
#include <cstdint>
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
} // namespace ovmi