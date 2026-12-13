#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace ovmi {
class VgaTextBuffer {
public:
    static constexpr std::size_t columns = 80;
    static constexpr std::size_t rows = 25;
    static constexpr std::size_t cell_count = columns * rows;
    VgaTextBuffer();
    void clear(std::uint8_t attribute = 0x07);
    void put(std::size_t x, std::size_t y, char character, std::uint8_t attribute = 0x07);
    void write(std::size_t x, std::size_t y, const std::string& text, std::uint8_t attribute = 0x07);
    std::uint8_t character(std::size_t x, std::size_t y) const;
    std::uint8_t attribute(std::size_t x, std::size_t y) const;
    const std::vector<std::uint8_t>& bytes() const noexcept;
private:
    std::vector<std::uint8_t> data_;
};
}
