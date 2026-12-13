#include "ovmi/common/version.hpp"
#include "ovmi/core/machine.hpp"
#include <cstdint>
#include <iostream>
#include <string>
namespace {
int demo() {
    const std::uint8_t program[] = {0xB8,0x28,0,0,0,0x05,0x02,0,0,0,0xF4};
    ovmi::Machine machine(1024U * 1024U);
    machine.load_program(program, sizeof(program));
    machine.run(100);
    if (machine.state() != ovmi::MachineState::Halted) {
        std::cerr << "Demo fault: " << machine.cpu().last_error() << '\n';
        return 1;
    }
    std::cout << "Ovmi interpreter demo: EAX = " << machine.cpu().registers().r[0] << '\n';
    return 0;
}
}
int main(int argc, char** argv) {
    const std::string arg = argc > 1 ? argv[1] : "--help";
    if (arg == "--version") { std::cout << "Ovmi " << ovmi::version_string() << '\n'; return 0; }
    if (arg == "--demo") return demo();
    std::cout << "Ovmi " << ovmi::version_string() << "\n"
              << "Usage: ovmi --help | --version | --demo\n";
    return 0;
}
