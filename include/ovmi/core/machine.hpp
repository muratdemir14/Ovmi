#pragma once
#include "ovmi/cpu/cpu.hpp"
#include "ovmi/memory/memory.hpp"
#include <cstddef>
#include <cstdint>
namespace ovmi {
enum class MachineState { Created, Running, Halted, Faulted };
class Machine {
public:
    explicit Machine(std::size_t ram_size_bytes);
    Memory& memory() noexcept;
    Cpu& cpu() noexcept;
    MachineState state() const noexcept;
    void load_program(const std::uint8_t* data, std::size_t size, std::uint64_t address = 0);
    void run(std::uint64_t instruction_limit);
private:
    Memory memory_;
    Cpu cpu_;
    MachineState state_ = MachineState::Created;
};
}
