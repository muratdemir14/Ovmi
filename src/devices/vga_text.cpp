#include "ovmi/devices/vga_text.hpp"
#include <stdexcept>
namespace ovmi {
VgaTextBuffer::VgaTextBuffer() : data_(cell_count * 2, 0) { clear(); }
void VgaTextBuffer::clear(std::uint8_t attr) {
    for (std::size_t i = 0; i < cell_count; ++i) {
        data_[i * 2] = static_cast<std::uint8_t>(' ');
        data_[i * 2 + 1] = attr;
    }
}
void VgaTextBuffer::put(std::size_t x, std::size_t y, char ch, std::uint8_t attr) {
    if (x >= columns || y >= rows) throw std::out_of_range("VGA text coordinate out of range");
    const auto index = (y * columns + x) * 2;
    data_[index] = static_cast<std::uint8_t>(ch);
    data_[index + 1] = attr;
}
void VgaTextBuffer::write(std::size_t x, std::size_t y, const std::string& text, std::uint8_t attr) {
    if (x >= columns || y >= rows || text.size() > columns - x)
        throw std::out_of_range("VGA text write out of range");
    for (std::size_t i = 0; i < text.size(); ++i) put(x + i, y, text[i], attr);
}
std::uint8_t VgaTextBuffer::character(std::size_t x, std::size_t y) const {
    if (x >= columns || y >= rows) throw std::out_of_range("VGA text coordinate out of range");
    return data_[(y * columns + x) * 2];
}
std::uint8_t VgaTextBuffer::attribute(std::size_t x, std::size_t y) const {
    if (x >= columns || y >= rows) throw std::out_of_range("VGA text coordinate out of range");
    return data_[(y * columns + x) * 2 + 1];
}
const std::vector<std::uint8_t>& VgaTextBuffer::bytes() const noexcept { return data_; }
}
