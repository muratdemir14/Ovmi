#pragma once
#include <cstdint>
#include <functional>
#include <unordered_map>
namespace ovmi {
class PortBus {
public:
    using ReadHandler = std::function<std::uint32_t(std::uint16_t, unsigned)>;
    using WriteHandler = std::function<void(std::uint16_t, unsigned, std::uint32_t)>;
    bool map(std::uint16_t first, std::uint16_t last, ReadHandler read, WriteHandler write);
    void unmap(std::uint16_t first, std::uint16_t last);
    std::uint32_t read(std::uint16_t port, unsigned width);
    bool write(std::uint16_t port, unsigned width, std::uint32_t value);
private:
    struct Range { std::uint16_t last; ReadHandler read; WriteHandler write; };
    std::unordered_map<std::uint16_t, Range> ranges_;
};
}
