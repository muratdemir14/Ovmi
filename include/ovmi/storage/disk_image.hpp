#pragma once
#include <array>
#include <cstdint>
#include <fstream>
#include <string>
namespace ovmi {
class DiskImage {
public:
    static constexpr std::uint32_t sector_size = 512;
    DiskImage() = default;
    ~DiskImage();
    DiskImage(const DiskImage&) = delete;
    DiskImage& operator=(const DiskImage&) = delete;
    DiskImage(DiskImage&& other) noexcept;
    DiskImage& operator=(DiskImage&& other) noexcept;
    static bool create(const std::string& path, std::uint64_t size_bytes);
    bool open(const std::string& path, bool writable = true);
    void close() noexcept;
    bool is_open() const noexcept;
    std::uint64_t size_bytes() const noexcept;
    std::uint64_t sector_count() const noexcept;
    bool read_sector(std::uint64_t lba, std::array<std::uint8_t, sector_size>& out);
    bool write_sector(std::uint64_t lba, const std::array<std::uint8_t, sector_size>& data);
private:
    std::fstream stream_;
    std::string path_;
    std::uint64_t size_bytes_ = 0;
    bool writable_ = false;
};
}
