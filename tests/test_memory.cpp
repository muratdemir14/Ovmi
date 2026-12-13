#include "ovmi/memory/memory.hpp"
#include <stdexcept>
void test_memory_read_write() {
    ovmi::Memory mem(16); mem.write32(4,0x12345678U);
    if (mem.read32(4)!=0x12345678U) throw std::runtime_error("Memory read/write failed");
}
void test_memory_bounds() {
    ovmi::Memory mem(4);
    if (mem.contains(3,2) || mem.contains(4,1)) throw std::runtime_error("Memory bounds failed");
}
