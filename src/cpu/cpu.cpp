#include "ovmi/cpu/cpu.hpp"
#include <exception>
namespace ovmi {
Cpu::Cpu(Memory& memory) : memory_(memory) {}
void Cpu::reset(std::uint64_t entry_point) noexcept {
    registers_ = CpuRegisters{};
    registers_.rip = entry_point;
    state_ = CpuState::Ready;
    last_error_ = "";
}
std::uint8_t Cpu::fetch8() {
    const auto value = memory_.read8(registers_.rip);
    ++registers_.rip;
    return value;
}
std::uint32_t Cpu::fetch32() {
    const auto value = memory_.read32(registers_.rip);
    registers_.rip += 4;
    return value;
}
void Cpu::step() {
    if (state_ == CpuState::Halted || state_ == CpuState::Faulted) return;
    state_ = CpuState::Running;
    try {
        const auto op = fetch8();
        if (op == 0x90U) return; // NOP
        if (op == 0xF4U) { state_ = CpuState::Halted; return; } // HLT
        if (op >= 0xB8U && op <= 0xBFU) {
            const auto index = static_cast<std::size_t>(op - 0xB8U);
            registers_.r[index] = fetch32();
            registers_.zero_flag = registers_.r[index] == 0;
            return;
        }
        if (op == 0x05U) {
            registers_.r[0] += fetch32();
            registers_.zero_flag = registers_.r[0] == 0;
            return;
        }
        if (op == 0x2DU) {
            registers_.r[0] -= fetch32();
            registers_.zero_flag = registers_.r[0] == 0;
            return;
        }
        if (op == 0xEBU || op == 0x74U || op == 0x75U) {
            const auto displacement = static_cast<std::int8_t>(fetch8());
            const bool jump = op == 0xEBU || (op == 0x74U && registers_.zero_flag) ||
                              (op == 0x75U && !registers_.zero_flag);
            if (jump) registers_.rip = static_cast<std::uint64_t>(
                static_cast<std::int64_t>(registers_.rip) + displacement);
            return;
        }
        state_ = CpuState::Faulted;
        last_error_ = "Unsupported opcode";
    } catch (const std::exception&) {
        state_ = CpuState::Faulted;
        last_error_ = "Memory access outside configured RAM";
    }
}
void Cpu::run(std::uint64_t limit) {
    for (std::uint64_t i = 0; i < limit; ++i) {
        if (state_ == CpuState::Halted || state_ == CpuState::Faulted) return;
        step();
    }
}
CpuState Cpu::state() const noexcept { return state_; }
const CpuRegisters& Cpu::registers() const noexcept { return registers_; }
const char* Cpu::last_error() const noexcept { return last_error_; }
}
