#include "ovmi/cpu/ia32_execution_core.hpp"
#include <stdexcept>

void test_ia32_real_to_protected_transition_and_32bit_execution() {
    ovmi::Memory memory(0x10000);
    const std::uint8_t code[8] = {0xFF,0xFF,0x00,0x00,0x00,0x9A,0xCF,0x00};
    const std::uint8_t data[8] = {0xFF,0xFF,0x00,0x00,0x00,0x92,0xCF,0x00};
    for (unsigned i=0;i<8;++i) { memory.write8(0x1008+i,code[i]); memory.write8(0x1010+i,data[i]); }
    memory.write8(0x800,0x17); memory.write8(0x801,0x00);
    memory.write8(0x802,0x00); memory.write8(0x803,0x10); memory.write8(0x804,0x00); memory.write8(0x805,0x00);
    // LGDT [0800]; MOV EAX,CR0; OR AX,1; MOV CR0,EAX; JMP FAR 0008:00007C20.
    const std::uint8_t setup[] = {
        0x0F,0x01,0x16,0x00,0x08,
        0x0F,0x20,0xC0,
        0x0D,0x01,0x00,
        0x0F,0x22,0xC0,
        0x66,0xEA,0x20,0x7C,0x00,0x00,0x08,0x00
    };
    for (unsigned i=0;i<sizeof(setup);++i) memory.write8(0x7C00+i,setup[i]);
    const std::uint8_t payload[] = {0xB8,0x78,0x56,0x34,0x12,0x05,0x01,0x00,0x00,0x00,0xF4};
    for (unsigned i=0;i<sizeof(payload);++i) memory.write8(0x7C20+i,payload[i]);

    ovmi::Ia32ExecutionCore cpu(memory);
    cpu.reset_real_mode(0,0x7C00);
    cpu.run(16);
    if (!cpu.protected_mode()) throw std::runtime_error("CR0.PE transition failed");
    if (cpu.registers().gdtr().base != 0x1000 || cpu.registers().gdtr().limit != 0x17)
        throw std::runtime_error("LGDT did not load GDTR");
    if (cpu.registers().segment(ovmi::Ia32Segment::CS) != 0x08 || !cpu.segment_cache(ovmi::Ia32Segment::CS).valid)
        throw std::runtime_error("Far JMP did not load protected-mode CS cache");
    if (!cpu.halted() || cpu.registers().gpr(0) != 0x12345679U)
        throw std::runtime_error("32-bit protected-mode instruction execution failed");
    if (!cpu.last_error().empty()) throw std::runtime_error(cpu.last_error());
}

void test_ia32_idt_interrupt_and_iret_roundtrip() {
    ovmi::Memory memory(0x5000);
    const std::uint8_t code[8]={0xFF,0xFF,0,0,0,0x9A,0xCF,0};
    const std::uint8_t data[8]={0xFF,0xFF,0,0,0,0x92,0xCF,0};
    for(unsigned i=0;i<8;++i){memory.write8(0x1008+i,code[i]);memory.write8(0x1010+i,data[i]);}
    ovmi::Ia32ExecutionCore cpu(memory);
    cpu.registers().set_gdtr({0x17,0x1000});
    cpu.registers().set_control(0,1);
    if(!cpu.load_protected_segment(ovmi::Ia32Segment::CS,0x08)||!cpu.load_protected_segment(ovmi::Ia32Segment::SS,0x10)) throw std::runtime_error(cpu.last_error());
    cpu.registers().set_gpr(4,0x3000); cpu.registers().set_eip(0x222); cpu.registers().set_eflags(0x202);
    // Vector 0x20: present 32-bit interrupt gate, selector 0x08, offset 0x300.
    const std::uint32_t gate=0x2000+0x20*8;
    memory.write8(gate+0,0x00); memory.write8(gate+1,0x03);
    memory.write8(gate+2,0x08); memory.write8(gate+3,0x00);
    memory.write8(gate+4,0); memory.write8(gate+5,0x8E);
    memory.write8(gate+6,0); memory.write8(gate+7,0);
    cpu.registers().set_idtr({0x20*8+7,0x2000});
    if(!cpu.deliver_interrupt(0x20)) throw std::runtime_error(cpu.last_error());
    if(cpu.registers().eip()!=0x300 || (cpu.registers().eflags()&(1U<<9U))!=0) throw std::runtime_error("Interrupt gate did not transfer control/clear IF");
    if(cpu.registers().gpr(4)!=0x2FF4) throw std::runtime_error("Interrupt frame stack size is incorrect");
    if(!cpu.return_from_interrupt()) throw std::runtime_error(cpu.last_error());
    if(cpu.registers().eip()!=0x222 || cpu.registers().segment(ovmi::Ia32Segment::CS)!=0x08 || cpu.registers().eflags()!=0x202 || cpu.registers().gpr(4)!=0x3000)
        throw std::runtime_error("IRET did not restore EIP/CS/EFLAGS/ESP");
}
void test_ia32_exception_error_code_delivery() {
    ovmi::Memory memory(0x6000);
    const std::uint8_t code[8]={0xFF,0xFF,0,0,0,0x9A,0xCF,0};
    const std::uint8_t data[8]={0xFF,0xFF,0,0,0,0x92,0xCF,0};
    for(unsigned i=0;i<8;++i){memory.write8(0x1008+i,code[i]);memory.write8(0x1010+i,data[i]);}
    ovmi::Ia32ExecutionCore cpu(memory);
    cpu.registers().set_gdtr({0x17,0x1000}); cpu.registers().set_control(0,1);
    if(!cpu.load_protected_segment(ovmi::Ia32Segment::CS,0x08)||!cpu.load_protected_segment(ovmi::Ia32Segment::SS,0x10)) throw std::runtime_error(cpu.last_error());
    cpu.registers().set_gpr(4,0x3000); cpu.registers().set_eip(0x456); cpu.registers().set_eflags(0x202);
    const std::uint32_t gate=0x2000+13*8;
    memory.write8(gate+0,0x00); memory.write8(gate+1,0x03);
    memory.write8(gate+2,0x08); memory.write8(gate+3,0x00);
    memory.write8(gate+4,0); memory.write8(gate+5,0x8E);
    memory.write8(gate+6,0); memory.write8(gate+7,0);
    cpu.registers().set_idtr({13*8+7,0x2000});
    if(!cpu.deliver_exception(13,0x00001234)) throw std::runtime_error(cpu.last_error());
    if(cpu.registers().gpr(4)!=0x2FF0 || memory.read32(0x2FF0)!=0x00001234)
        throw std::runtime_error("Exception error code was not placed at the top of the interrupt frame");
    cpu.registers().set_gpr(4,cpu.registers().gpr(4)+4U);
    if(!cpu.return_from_interrupt()) throw std::runtime_error(cpu.last_error());
    if(cpu.registers().eip()!=0x456 || cpu.registers().gpr(4)!=0x3000 || cpu.registers().eflags()!=0x202)
        throw std::runtime_error("IRET did not restore state after error-code cleanup");
}
void test_ia32_task_register_loads_32bit_tss() {
    ovmi::Memory memory(0x8000);
    ovmi::Ia32ExecutionCore cpu(memory);
    cpu.registers().set_gdtr({0x1F,0x1000});
    cpu.registers().set_control(0,1);

    // GDT entry 3: available 32-bit TSS, base=0x3000, limit=0x67.
    const std::uint32_t descriptor = 0x1018;
    memory.write8(descriptor+0,0x67); memory.write8(descriptor+1,0x00);
    memory.write8(descriptor+2,0x00); memory.write8(descriptor+3,0x30);
    memory.write8(descriptor+4,0x00); memory.write8(descriptor+5,0x89);
    memory.write8(descriptor+6,0x00); memory.write8(descriptor+7,0x00);

    // 32-bit TSS ring-0 stack fields: ESP0 at +4, SS0 at +8.
    memory.write32(0x3004,0x7000);
    memory.write32(0x3008,0x0010);

    if (!cpu.load_task_register(0x18)) throw std::runtime_error(cpu.last_error());
    if (cpu.task_register_selector()!=0x18) throw std::runtime_error("TR selector was not retained");
    if (cpu.ring0_stack_pointer()!=0x7000 || cpu.ring0_stack_segment()!=0x10)
        throw std::runtime_error("TSS SS0:ESP0 fields were not read correctly");
    if (memory.read8(descriptor+5)!=0x8B)
        throw std::runtime_error("LTR did not mark the TSS descriptor busy");
}

void test_ia32_ring3_interrupt_stack_switch_and_iret() {
    ovmi::Memory memory(0x10000);
    ovmi::Ia32ExecutionCore cpu(memory);
    cpu.registers().set_gdtr({0x2F,0x1000}); cpu.registers().set_control(0,1);
    auto desc=[&](unsigned i,std::uint32_t base,std::uint32_t limit,std::uint8_t access,std::uint8_t flags=4) {
        const auto a=0x1000U+i*8U;
        memory.write8(a,static_cast<std::uint8_t>(limit)); memory.write8(a+1,static_cast<std::uint8_t>(limit>>8U));
        memory.write8(a+2,static_cast<std::uint8_t>(base)); memory.write8(a+3,static_cast<std::uint8_t>(base>>8U));
        memory.write8(a+4,static_cast<std::uint8_t>(base>>16U)); memory.write8(a+5,access);
        memory.write8(a+6,static_cast<std::uint8_t>(((limit>>16U)&15U)|(flags<<4U))); memory.write8(a+7,static_cast<std::uint8_t>(base>>24U));
    };
    desc(1,0,0xFFFFF,0x9A); desc(2,0,0xFFFFF,0x92);
    desc(3,0,0xFFFFF,0xFA); desc(4,0,0xFFFFF,0xF2); desc(5,0x3000,0x67,0x89,0);
    memory.write32(0x3004,0x7000); memory.write32(0x3008,0x10);
    if(!cpu.load_protected_segment(ovmi::Ia32Segment::CS,0x1B,3)||!cpu.load_protected_segment(ovmi::Ia32Segment::SS,0x23,3)) throw std::runtime_error(cpu.last_error());
    if(!cpu.load_task_register(0x28)) throw std::runtime_error(cpu.last_error());
    cpu.registers().set_gpr(4,0x9000); cpu.registers().set_eip(0x456); cpu.registers().set_eflags(0x202);
    const std::uint32_t gate=0x2000+0x20*8;
    memory.write8(gate,0); memory.write8(gate+1,3); memory.write8(gate+2,8); memory.write8(gate+3,0);
    memory.write8(gate+4,0); memory.write8(gate+5,0xEE); memory.write8(gate+6,0); memory.write8(gate+7,0);
    cpu.registers().set_idtr({0x20*8+7,0x2000});
    if(!cpu.deliver_interrupt(0x20)) throw std::runtime_error(cpu.last_error());
    if((cpu.registers().segment(ovmi::Ia32Segment::CS)&3U)!=0||cpu.registers().gpr(4)!=0x6FEC||cpu.registers().eip()!=0x300) throw std::runtime_error("Ring 3 to Ring 0 stack switch failed");
    if(memory.read32(0x6FEC)!=0x456||memory.read32(0x6FF0)!=0x1B||memory.read32(0x6FF4)!=0x202||memory.read32(0x6FF8)!=0x9000||memory.read32(0x6FFC)!=0x23) throw std::runtime_error("Privilege transition frame layout incorrect");
    if(!cpu.return_from_interrupt()) throw std::runtime_error(cpu.last_error());
    if((cpu.registers().segment(ovmi::Ia32Segment::CS)&3U)!=3||cpu.registers().segment(ovmi::Ia32Segment::SS)!=0x23||cpu.registers().gpr(4)!=0x9000||cpu.registers().eip()!=0x456) throw std::runtime_error("IRET did not restore Ring 3 state");
}

void test_ia32_ring3_software_int_respects_gate_dpl() {
    ovmi::Memory memory(0x8000); ovmi::Ia32ExecutionCore cpu(memory);
    cpu.registers().set_gdtr({0x27,0x1000}); cpu.registers().set_control(0,1);
    auto desc=[&](unsigned i,std::uint8_t access) { const auto a=0x1000U+i*8U; memory.write8(a,0xFF); memory.write8(a+1,0xFF); memory.write8(a+2,0); memory.write8(a+3,0); memory.write8(a+4,0); memory.write8(a+5,access); memory.write8(a+6,0xCF); memory.write8(a+7,0); };
    desc(1,0x9A); desc(2,0x92); desc(3,0xFA); desc(4,0xF2);
    if(!cpu.load_protected_segment(ovmi::Ia32Segment::CS,0x1B,3)||!cpu.load_protected_segment(ovmi::Ia32Segment::SS,0x23,3)) throw std::runtime_error(cpu.last_error());
    memory.write8(0x100,0xCD); memory.write8(0x101,0x20);
    const std::uint32_t gate=0x2000+0x20*8;
    memory.write8(gate,0); memory.write8(gate+1,3); memory.write8(gate+2,8); memory.write8(gate+3,0);
    memory.write8(gate+4,0); memory.write8(gate+5,0x8E); memory.write8(gate+6,0); memory.write8(gate+7,0);
    cpu.registers().set_idtr({0x20*8+7,0x2000}); cpu.registers().set_eip(0x100);
    cpu.step();
    if(cpu.last_error().find("Software INT denied by IDT gate DPL")==std::string::npos) throw std::runtime_error("Ring 3 software INT was not rejected by a DPL 0 gate");
}
void test_ia32_ring3_software_int_dpl3_gate_roundtrip() {
    ovmi::Memory memory(0x10000);
    ovmi::Ia32ExecutionCore cpu(memory);
    cpu.registers().set_gdtr({0x27,0x1000});
    cpu.registers().set_control(0,1);
    auto desc=[&](unsigned i,std::uint8_t access) {
        const auto a=0x1000U+i*8U;
        memory.write8(a,0xFF); memory.write8(a+1,0xFF);
        memory.write8(a+2,0); memory.write8(a+3,0);
        memory.write8(a+4,0); memory.write8(a+5,access);
        memory.write8(a+6,0xCF); memory.write8(a+7,0);
    };
    desc(1,0x9A); desc(2,0x92); desc(3,0xFA); desc(4,0xF2);
    if(!cpu.load_protected_segment(ovmi::Ia32Segment::CS,0x1B,3) ||
       !cpu.load_protected_segment(ovmi::Ia32Segment::SS,0x23,3))
        throw std::runtime_error(cpu.last_error());
    cpu.registers().set_gpr(4,0x9000);
    cpu.registers().set_eip(0x100);
    cpu.registers().set_eflags(0x202);
    memory.write8(0x100,0xCD); memory.write8(0x101,0x20);
    const std::uint32_t gate=0x2000+0x20*8;
    memory.write8(gate,0); memory.write8(gate+1,3);
    memory.write8(gate+2,0x1B); memory.write8(gate+3,0);
    memory.write8(gate+4,0); memory.write8(gate+5,0xEE);
    memory.write8(gate+6,0); memory.write8(gate+7,0);
    cpu.registers().set_idtr({0x20*8+7,0x2000});
    cpu.step();
    if(!cpu.last_error().empty()) throw std::runtime_error(cpu.last_error());
    if(cpu.registers().eip()!=0x300 ||
       (cpu.registers().segment(ovmi::Ia32Segment::CS)&3U)!=3 ||
       cpu.registers().gpr(4)!=0x8FF4)
        throw std::runtime_error("Ring 3 INT to DPL 3 gate did not enter handler correctly");
    if(!cpu.return_from_interrupt()) throw std::runtime_error(cpu.last_error());
    if(cpu.registers().eip()!=0x102 ||
       cpu.registers().segment(ovmi::Ia32Segment::CS)!=0x1B ||
       cpu.registers().segment(ovmi::Ia32Segment::SS)!=0x23 ||
       cpu.registers().gpr(4)!=0x9000 ||
       cpu.registers().eflags()!=0x202)
        throw std::runtime_error("Ring 3 IRET did not restore same-privilege state");
}

void test_ia32_ring3_cannot_execute_mov_cr() {
    ovmi::Memory memory(0x4000); ovmi::Ia32ExecutionCore cpu(memory);
    cpu.registers().set_gdtr({0x27,0x1000}); cpu.registers().set_control(0,1);
    auto desc=[&](unsigned i,std::uint8_t access) { const auto a=0x1000U+i*8U; memory.write8(a,0xFF); memory.write8(a+1,0xFF); memory.write8(a+2,0); memory.write8(a+3,0); memory.write8(a+4,0); memory.write8(a+5,access); memory.write8(a+6,0xCF); memory.write8(a+7,0); };
    desc(1,0x9A); desc(2,0x92); desc(3,0xFA); desc(4,0xF2);
    if(!cpu.load_protected_segment(ovmi::Ia32Segment::CS,0x1B,3)||!cpu.load_protected_segment(ovmi::Ia32Segment::SS,0x23,3)) throw std::runtime_error(cpu.last_error());
    memory.write8(0x100,0x0F); memory.write8(0x101,0x22); memory.write8(0x102,0xC0); cpu.registers().set_eip(0x100);
    cpu.step();
    if(cpu.last_error().find("MOV CR requires CPL 0")==std::string::npos) throw std::runtime_error("Ring 3 MOV CR was not rejected");
}

void test_ia32_mov_byte_word_memory_operands() {
    ovmi::Memory memory(0x10000);
    ovmi::Ia32ExecutionCore cpu(memory);
    cpu.registers().set_gdtr({0x17,0x1000});
    auto desc=[&](unsigned i,std::uint8_t access) {
        const auto a=0x1000U+i*8U;
        memory.write8(a,0xFF); memory.write8(a+1,0xFF);
        memory.write8(a+2,0); memory.write8(a+3,0); memory.write8(a+4,0);
        memory.write8(a+5,access); memory.write8(a+6,0xCF); memory.write8(a+7,0);
    };
    desc(1,0x9A); desc(2,0x92);
    cpu.registers().set_control(0,1);
    if(!cpu.load_protected_segment(ovmi::Ia32Segment::CS,0x08) ||
       !cpu.load_protected_segment(ovmi::Ia32Segment::DS,0x10) ||
       !cpu.load_protected_segment(ovmi::Ia32Segment::SS,0x10))
        throw std::runtime_error(cpu.last_error());
    cpu.registers().set_gpr(0,0x3000);
    cpu.registers().set_gpr(1,0xA1B2C3D4);
    // MOV [EAX],BL; MOV BH,[EAX]; MOV [EAX],BX (operand-size 16); MOV CX,[EAX] (16).
    const std::uint8_t code[]={0x88,0x18,0x8A,0x38,0x66,0x89,0x18,0x66,0x8B,0x08,0xF4};
    for(unsigned i=0;i<sizeof(code);++i) memory.write8(0x200+i,code[i]);
    cpu.registers().set_eip(0x200);
    cpu.step();
    if(memory.read8(0x3000)!=0xD4) throw std::runtime_error("MOV r/m8,r8 failed");
    cpu.registers().set_gpr8(7,0);
    cpu.step();
    if(cpu.registers().gpr8(7)!=0xD4) throw std::runtime_error("MOV r8,r/m8 failed");
    cpu.registers().set_gpr8(7,0xC3);
    cpu.step();
    if(memory.read8(0x3000)!=0xD4 || memory.read8(0x3001)!=0xC3) throw std::runtime_error("MOV r/m16,r16 failed");
    cpu.registers().set_gpr16(1,0);
    cpu.step();
    if(cpu.registers().gpr16(1)!=0xC3D4) throw std::runtime_error("MOV r16,r/m16 failed");
    if(!cpu.last_error().empty()) throw std::runtime_error(cpu.last_error());
}
