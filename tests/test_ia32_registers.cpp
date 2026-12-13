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