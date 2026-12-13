#include "ovmi/core/machine.hpp"
#include <stdexcept>
namespace ovmi {
Machine::Machine(std::size_t bytes) : memory_(bytes), cpu_(memory_) {}
Memory& Machine::memory() noexcept { return memory_; }
Cpu& Machine::cpu() noexcept { return cpu_; }
MachineState Machine::state() const noexcept { return state_; }
void Machine::load_program(const std::uint8_t* data, std::size_t size, std::uint64_t address) {
    if (data == nullptr && size != 0) throw std::invalid_argument("Program data is null");
    if (!memory_.contains(address, size)) throw std::out_of_range("Program does not fit in RAM");
    for (std::size_t i = 0; i < size; ++i) memory_.write8(address + i, data[i]);
    cpu_.reset(address);
    state_ = MachineState::Created;
}
void Machine::run(std::uint64_t limit) {
    state_ = MachineState::Running;
    cpu_.run(limit);
    if (cpu_.state() == CpuState::Halted) state_ = MachineState::Halted;
    else if (cpu_.state() == CpuState::Faulted) state_ = MachineState::Faulted;
}
}
