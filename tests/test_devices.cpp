#include "ovmi/devices/port_bus.hpp"
#include "ovmi/devices/vga_text.hpp"
#include <stdexcept>
void test_port_bus() {
    ovmi::PortBus bus;
    std::uint32_t stored = 0;
    if (!bus.map(0x3F8, 0x3F8, [&](std::uint16_t, unsigned) { return stored; },
                 [&](std::uint16_t, unsigned, std::uint32_t value) { stored = value; }))
        throw std::runtime_error("Port mapping failed");
    if (!bus.write(0x3F8, 1, 0x41) || bus.read(0x3F8, 1) != 0x41)
        throw std::runtime_error("Port read/write failed");
    if (bus.map(0x3F8, 0x3F8, {}, {})) throw std::runtime_error("Overlapping port mapping accepted");
}
void test_vga_text() {
    ovmi::VgaTextBuffer screen;
    screen.write(0, 0, "OVMI", 0x1F);
    if (screen.character(0, 0) != 'O' || screen.character(3, 0) != 'I' ||
        screen.attribute(0, 0) != 0x1F || screen.bytes().size() != 4000)
        throw std::runtime_error("VGA text buffer test failed");
}
