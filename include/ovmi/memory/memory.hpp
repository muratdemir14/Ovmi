#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
namespace ovmi {
class Memory {
public:
    explicit Memory(std::size_t size_bytes);
    std::size_t size() const noexcept;
    bool contains(std::uint64_t address, std::size_t length = 1) const noexcept;
    std::uint8_t read8(std::uint64_t address) const;
    std::uint32_t read32(std::uint64_t address) const;
    void write8(std::uint64_t address, std::uint8_t value);
    void write32(std::uint64_t address, std::uint32_t value);
private:
    std::vector<std::uint8_t> bytes_;
};
}
