#include "ovmi/cpu/ia32_registers.hpp"
#include <stdexcept>
void test_ia32_register_aliasing_and_control_state(){
 ovmi::Ia32RegisterFile r; r.set_gpr(0,0x12345678U);
 if(r.gpr16(0)!=0x5678U||r.gpr8(0)!=0x78U||r.gpr8(4)!=0x56U)throw std::runtime_error("IA-32 register alias read failed");
 r.set_gpr8(4,0xABU); if(r.gpr(0)!=0x1234AB78U)throw std::runtime_error("IA-32 high-byte register write failed");
 r.set_gpr16(0,0xCDEFU); if(r.gpr(0)!=0x1234CDEFU)throw std::runtime_error("IA-32 16-bit register write failed");
 r.set_eip(0x12345678U);r.set_eflags(0x202U);r.set_segment(ovmi::Ia32Segment::FS,0x30U);
 r.set_control(0,0x80000001U);r.set_control(3,0x00123000U);
 r.set_gdtr({0x003FU,0x00100000U});r.set_idtr({0x07FFU,0x00200000U});
 if(r.eip()!=0x12345678U||r.eflags()!=0x202U||r.segment(ovmi::Ia32Segment::FS)!=0x30U||r.control(3)!=0x00123000U||r.gdtr().base!=0x00100000U||r.idtr().limit!=0x07FFU)throw std::runtime_error("IA-32 system register state failed");
}
void test_ia32_gdt_descriptor_decode(){
 const std::array<std::uint8_t,8> raw{{0xFF,0xFF,0x00,0x50,0x34,0x9A,0xCF,0x12}};
 const auto d=ovmi::decode_ia32_segment_descriptor(raw);
 if(d.base!=0x12345000U||d.limit!=0xFFFFFFFFU||d.access!=0x9AU||!d.present()||!d.executable()||!d.readable_or_writable()||d.system()||d.dpl()!=0U||!d.granularity_4k()||!d.default_32bit())
  throw std::runtime_error("IA-32 GDT descriptor decode failed");
 const ovmi::Ia32Selector code{0x10U};
 if(code.index()!=2U||code.uses_ldt()||code.rpl()!=0U||!ovmi::ia32_selector_within_table(code,0x17U)||ovmi::ia32_selector_within_table(code,0x0FU))
  throw std::runtime_error("IA-32 selector decoding or GDT bounds check failed");
 const ovmi::Ia32Selector ldt_user{0x0FU};
 if(!ldt_user.uses_ldt()||ldt_user.rpl()!=3U||!ovmi::ia32_selector_within_table(ovmi::Ia32Selector{0},0U))
  throw std::runtime_error("IA-32 LDT selector or null selector check failed");
}
