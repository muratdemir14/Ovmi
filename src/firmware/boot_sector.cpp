#include "ovmi/firmware/boot_sector.hpp"
#include "ovmi/memory/memory.hpp"
#include <array>
namespace ovmi {
bool BootSectorLoader::load(DiskImage& disk, Memory& memory) {
    if (!disk.is_open() || disk.sector_count() == 0 ||
        !memory.contains(load_address, DiskImage::sector_size)) return false;
    std::array<std::uint8_t, DiskImage::sector_size> sector{};
    if (!disk.read_sector(0, sector)) return false;
    if (sector[510] != signature_low || sector[511] != signature_high) return false;
    for (std::size_t i = 0; i < sector.size(); ++i)
        memory.write8(load_address + i, sector[i]);
    return true;
}
}
