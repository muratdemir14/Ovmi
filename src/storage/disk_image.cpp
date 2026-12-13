#include "ovmi/storage/disk_image.hpp"
#include <limits>
#include <utility>
namespace ovmi {
DiskImage::~DiskImage() { close(); }
DiskImage::DiskImage(DiskImage&& other) noexcept
    : stream_(std::move(other.stream_)), path_(std::move(other.path_)),
      size_bytes_(other.size_bytes_), writable_(other.writable_) {
    other.size_bytes_ = 0; other.writable_ = false;
}
DiskImage& DiskImage::operator=(DiskImage&& other) noexcept {
    if (this != &other) {
        close(); stream_ = std::move(other.stream_); path_ = std::move(other.path_);
        size_bytes_ = other.size_bytes_; writable_ = other.writable_;
        other.size_bytes_ = 0; other.writable_ = false;
    }
    return *this;
}
bool DiskImage::create(const std::string& path, std::uint64_t size_bytes) {
    if (path.empty() || size_bytes == 0 || size_bytes % sector_size != 0 ||
        size_bytes > static_cast<std::uint64_t>((std::numeric_limits<std::streamoff>::max)()))
        return false;
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file.seekp(static_cast<std::streamoff>(size_bytes - 1));
    const char zero = 0;
    file.write(&zero, 1);
    return static_cast<bool>(file);
}
bool DiskImage::open(const std::string& path, bool writable) {
    close();
    if (path.empty()) return false;
    auto mode = std::ios::binary | std::ios::in;
    if (writable) mode |= std::ios::out;
    stream_.open(path, mode);
    if (!stream_) return false;
    stream_.seekg(0, std::ios::end);
    const auto end = stream_.tellg();
    if (end <= 0 || static_cast<std::uint64_t>(end) % sector_size != 0) {
        close(); return false;
    }
    size_bytes_ = static_cast<std::uint64_t>(end);
    path_ = path; writable_ = writable;
    return true;
}
void DiskImage::close() noexcept {
    if (stream_.is_open()) stream_.close();
    path_.clear(); size_bytes_ = 0; writable_ = false;
}
bool DiskImage::is_open() const noexcept { return stream_.is_open(); }
std::uint64_t DiskImage::size_bytes() const noexcept { return size_bytes_; }
std::uint64_t DiskImage::sector_count() const noexcept { return size_bytes_ / sector_size; }
bool DiskImage::read_sector(std::uint64_t lba, std::array<std::uint8_t, sector_size>& out) {
    if (!is_open() || lba >= sector_count()) return false;
    stream_.clear();
    stream_.seekg(static_cast<std::streamoff>(lba * sector_size), std::ios::beg);
    stream_.read(reinterpret_cast<char*>(out.data()), sector_size);
    return stream_.gcount() == static_cast<std::streamsize>(sector_size);
}
bool DiskImage::write_sector(std::uint64_t lba, const std::array<std::uint8_t, sector_size>& data) {
    if (!is_open() || !writable_ || lba >= sector_count()) return false;
    stream_.clear();
    stream_.seekp(static_cast<std::streamoff>(lba * sector_size), std::ios::beg);
    stream_.write(reinterpret_cast<const char*>(data.data()), sector_size);
    stream_.flush();
    return static_cast<bool>(stream_);
}
}
