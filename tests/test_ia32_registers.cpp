#include "ovmi/cpu/ia32_registers.hpp"
#include "ovmi/memory/memory.hpp"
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

void test_ia32_gdt_memory_lookup(){
 ovmi::Memory memory(0x4000);const std::uint8_t raw[8]={0xFF,0xFF,0x00,0x50,0x34,0x9A,0xCF,0x12};
 for(unsigned i=0;i<8U;++i)memory.write8(0x1010U+i,raw[i]);
 const ovmi::DescriptorTableRegister gdtr{0x17U,0x1000U};
 const auto found=ovmi::read_ia32_gdt_descriptor(memory,gdtr,ovmi::Ia32Selector{0x10U});
 if(!found||found->base!=0x12345000U||found->limit!=0xFFFFFFFFU)throw std::runtime_error("GDT guest-memory lookup failed");
 if(ovmi::read_ia32_gdt_descriptor(memory,gdtr,ovmi::Ia32Selector{0}).has_value())throw std::runtime_error("Null GDT selector must not resolve to a descriptor");
 bool rejected=false;try{(void)ovmi::read_ia32_gdt_descriptor(memory,gdtr,ovmi::Ia32Selector{0x18U});}catch(const std::out_of_range&){rejected=true;}
 if(!rejected)throw std::runtime_error("GDT limit violation was not rejected");
}

void test_ia32_protected_mode_segment_loading(){
 ovmi::Memory memory(0x4000);
 const std::uint8_t code[8]={0xFF,0xFF,0x00,0x00,0x00,0x9A,0xCF,0x00};
 const std::uint8_t data[8]={0xFF,0xFF,0x00,0x00,0x00,0x92,0xCF,0x00};
 for(unsigned i=0;i<8U;++i){memory.write8(0x1008U+i,code[i]);memory.write8(0x1010U+i,data[i]);}
 ovmi::Ia32RegisterFile regs; regs.set_gdtr({0x17U,0x1000U});
 ovmi::Ia32ProtectedMode pm(regs,memory);
 if(pm.load_segment(ovmi::Ia32Segment::CS,0x08U,0U))throw std::runtime_error("Protected-mode segment load succeeded before PE");
 pm.set_cr0(1U); if(!pm.enabled())throw std::runtime_error("CR0.PE did not enable protected mode");
 if(!pm.load_segment(ovmi::Ia32Segment::CS,0x08U,0U))throw std::runtime_error(std::string("CS load failed: ")+pm.last_error());
 if(!pm.load_segment(ovmi::Ia32Segment::DS,0x10U,0U)||!pm.load_segment(ovmi::Ia32Segment::SS,0x10U,0U))throw std::runtime_error(std::string("data/stack segment load failed: ")+pm.last_error());
 if(!pm.cache(ovmi::Ia32Segment::CS).valid||pm.cache(ovmi::Ia32Segment::CS).base!=0U||pm.cache(ovmi::Ia32Segment::CS).limit!=0xFFFFFFFFU||regs.segment(ovmi::Ia32Segment::CS)!=0x08U)throw std::runtime_error("CS hidden cache state incorrect");
 if(!pm.load_segment(ovmi::Ia32Segment::ES,0U,0U)||pm.cache(ovmi::Ia32Segment::ES).valid)throw std::runtime_error("Null data selector handling failed");
 if(pm.load_segment(ovmi::Ia32Segment::SS,0U,0U))throw std::runtime_error("Null SS selector must be rejected");
}