#include "ovmi/storage/disk_image.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>
void test_disk_image() {
    const char* path = "ovmi-test-disk.img";
    if (!ovmi::DiskImage::create(path, 4 * 512)) throw std::runtime_error("Disk image creation failed");
    ovmi::DiskImage disk;
    if (!disk.open(path) || disk.sector_count() != 4) {
        std::remove(path); throw std::runtime_error("Disk image open failed");
    }
    std::array<std::uint8_t, 512> sector{};
    sector[0] = 0x55; sector[1] = 0xAA;
    if (!disk.write_sector(0, sector)) {
        disk.close(); std::remove(path); throw std::runtime_error("Disk sector write failed");
    }
    std::array<std::uint8_t, 512> readback{};
    if (!disk.read_sector(0, readback) || readback[0] != 0x55 || readback[1] != 0xAA) {
        disk.close(); std::remove(path); throw std::runtime_error("Disk sector read failed");
    }
    if (disk.read_sector(4, readback)) {
        disk.close(); std::remove(path); throw std::runtime_error("Out-of-range LBA accepted");
    }
    disk.close();
    std::remove(path);
}
