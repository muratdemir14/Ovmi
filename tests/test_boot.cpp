#include "ovmi/firmware/boot_sector.hpp"
#include "ovmi/memory/memory.hpp"
#include "ovmi/storage/disk_image.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>
void test_boot_sector_loader() {
    const char* path = "ovmi-test-boot.img";
    if (!ovmi::DiskImage::create(path, 1024)) throw std::runtime_error("Boot disk creation failed");
    ovmi::DiskImage disk;
    if (!disk.open(path)) { std::remove(path); throw std::runtime_error("Boot disk open failed"); }
    std::array<std::uint8_t, 512> sector{};
    sector[0] = 0xFA; sector[1] = 0xF4;
    sector[510] = 0x55; sector[511] = 0xAA;
    if (!disk.write_sector(0, sector)) { disk.close(); std::remove(path); throw std::runtime_error("Boot sector write failed"); }
    ovmi::Memory memory(1024 * 1024);
    if (!ovmi::BootSectorLoader::load(disk, memory) ||
        memory.read8(ovmi::BootSectorLoader::load_address) != 0xFA ||
        memory.read8(ovmi::BootSectorLoader::load_address + 511) != 0xAA) {
        disk.close(); std::remove(path); throw std::runtime_error("Boot sector load failed");
    }
    sector[511] = 0;
    if (!disk.write_sector(0, sector) || ovmi::BootSectorLoader::load(disk, memory)) {
        disk.close(); std::remove(path); throw std::runtime_error("Invalid boot signature accepted");
    }
    disk.close(); std::remove(path);
}
