#pragma once
#include "ovmi/memory/memory.hpp"
#include <array>
#include <cstdint>
namespace ovmi {
enum class CpuState { Ready, Running, Halted, Faulted };
struct CpuRegisters {
    std::array<std::uint32_t, 8> r{};
    std::uint64_t rip = 0;
    bool zero_flag = false;
};
class Cpu {
public:
    explicit Cpu(Memory& memory);
    void reset(std::uint64_t entry_point = 0) noexcept;
    void step();
    void run(std::uint64_t instruction_limit);
    CpuState state() const noexcept;
    const CpuRegisters& registers() const noexcept;
    const char* last_error() const noexcept;
private:
    std::uint8_t fetch8();
    std::uint32_t fetch32();
    Memory& memory_;
    CpuRegisters registers_{};
    CpuState state_ = CpuState::Ready;
    const char* last_error_ = "";
};
}
