#include "ovmi/memory/memory.hpp"
#include <stdexcept>
namespace ovmi {
Memory::Memory(std::size_t size_bytes) : bytes_(size_bytes, 0) {}
std::size_t Memory::size() const noexcept { return bytes_.size(); }
bool Memory::contains(std::uint64_t address, std::size_t length) const noexcept {
    if (address > bytes_.size()) return false;
    return length <= bytes_.size() - static_cast<std::size_t>(address);
}
std::uint8_t Memory::read8(std::uint64_t address) const {
    if (!contains(address)) throw std::out_of_range("Memory read out of range");
    return bytes_[static_cast<std::size_t>(address)];
}
std::uint32_t Memory::read32(std::uint64_t address) const {
    if (!contains(address, 4)) throw std::out_of_range("Memory read32 out of range");
    const auto i = static_cast<std::size_t>(address);
    return static_cast<std::uint32_t>(bytes_[i]) |
        (static_cast<std::uint32_t>(bytes_[i+1]) << 8U) |
        (static_cast<std::uint32_t>(bytes_[i+2]) << 16U) |
        (static_cast<std::uint32_t>(bytes_[i+3]) << 24U);
}
void Memory::write8(std::uint64_t address, std::uint8_t value) {
    if (!contains(address)) throw std::out_of_range("Memory write out of range");
    bytes_[static_cast<std::size_t>(address)] = value;
}
void Memory::write32(std::uint64_t address, std::uint32_t value) {
    if (!contains(address, 4)) throw std::out_of_range("Memory write32 out of range");
    const auto i = static_cast<std::size_t>(address);
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes_[i + shift/8] = static_cast<std::uint8_t>((value >> shift) & 0xffU);
}
}
