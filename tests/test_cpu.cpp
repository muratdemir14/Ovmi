#include "ovmi/cpu/cpu.hpp"
#include <cstdint>
#include <stdexcept>
void test_cpu_mov_add_hlt() {
    ovmi::Memory mem(64);
    const std::uint8_t code[] = {0xB8,0x28,0,0,0,0x05,0x02,0,0,0,0xF4};
    for (std::size_t i=0; i<sizeof(code); ++i) mem.write8(i, code[i]);
    ovmi::Cpu cpu(mem); cpu.reset(); cpu.run(10);
    if (cpu.state()!=ovmi::CpuState::Halted || cpu.registers().r[0]!=42U)
        throw std::runtime_error("MOV/ADD/HLT test failed");
}
void test_cpu_unknown_opcode() {
    ovmi::Memory mem(8); mem.write8(0,0x00);
    ovmi::Cpu cpu(mem); cpu.reset(); cpu.step();
    if (cpu.state()!=ovmi::CpuState::Faulted) throw std::runtime_error("Unknown opcode did not fault");
}
