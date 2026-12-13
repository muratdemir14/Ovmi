#pragma once
#include "ovmi/storage/disk_image.hpp"
#include <cstdint>
namespace ovmi {
class Memory;
class Cpu;
// Loads and validates an MBR-style 512-byte boot sector at physical 0x7C00.
// This is a loader primitive; it does not imply full x86 real-mode compatibility.
class BootSectorLoader {
public:
    static constexpr std::uint64_t load_address = 0x7C00;
    static constexpr std::uint8_t signature_low = 0x55;
    static constexpr std::uint8_t signature_high = 0xAA;
    static bool load(DiskImage& disk, Memory& memory);
};
}
