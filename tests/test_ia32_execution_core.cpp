#include "ovmi/cpu/ia32_execution_core.hpp"
#include <stdexcept>

void test_ia32_real_to_protected_transition_and_32bit_execution() {
    ovmi::Memory memory(0x5000);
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
