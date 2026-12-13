#include "ovmi/devices/port_bus.hpp"
namespace ovmi {
bool PortBus::map(std::uint16_t first, std::uint16_t last, ReadHandler read, WriteHandler write) {
    if (first > last || (!read && !write)) return false;
    for (std::uint32_t p = first; p <= last; ++p)
        if (ranges_.find(static_cast<std::uint16_t>(p)) != ranges_.end()) return false;
    for (std::uint32_t p = first; p <= last; ++p)
        ranges_.emplace(static_cast<std::uint16_t>(p), Range{last, read, write});
    return true;
}
void PortBus::unmap(std::uint16_t first, std::uint16_t last) {
    if (first > last) return;
    for (std::uint32_t p = first; p <= last; ++p) ranges_.erase(static_cast<std::uint16_t>(p));
}
std::uint32_t PortBus::read(std::uint16_t port, unsigned width) {
    const auto it = ranges_.find(port);
    if (it == ranges_.end() || !it->second.read) return 0xFFFFFFFFU;
    if (width != 1 && width != 2 && width != 4) return 0xFFFFFFFFU;
    return it->second.read(port, width);
}
bool PortBus::write(std::uint16_t port, unsigned width, std::uint32_t value) {
    const auto it = ranges_.find(port);
    if (it == ranges_.end() || !it->second.write) return false;
    if (width != 1 && width != 2 && width != 4) return false;
    it->second.write(port, width, value);
    return true;
}
}
