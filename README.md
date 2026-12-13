# Ovmi

Ovmi is an independent virtual-machine engine project targeting Windows hosts. Its design goal is to develop its own CPU execution, memory, storage, firmware, and device subsystems without using QEMU, VirtualBox, or VMware as a backend.

**Development status:** Early prototype. Ovmi is not currently a complete x86 emulator and cannot boot Windows, Linux, ISO files, or boot sectors.

## Implemented foundations
- C++17 engine and CMake build.
- Bounded guest RAM.
- Small educational instruction interpreter (not full x86/x86-64).
- Raw sector disk image creation and read/write API.
- I/O port mapping abstraction.
- 80x25 VGA text buffer abstraction.
- Unit tests and Windows/Ubuntu GitHub Actions CI.

## Build
Requires CMake 3.16+ and a C++17 compiler.

    cmake -S . -B build -DOVMI_BUILD_TESTS=ON
    cmake --build build --config Release --parallel 2
    ctest --test-dir build -C Release --output-on-failure

Run the executable with --help, --version, or --demo.

## Compatibility
Windows 7 SP1 through Windows 11 are host compatibility targets, not verified support claims. Guest operating system support will be announced only after actual boot testing. See docs/BOOT_COMPATIBILITY.md.

## Project layout
- include/ovmi: public engine headers.
- src: engine implementation.
- tests: automated tests.
- config: sample configuration.
- docs: architecture, build, boot requirements, and roadmap.
- scripts: build helpers.
- .github/workflows: CI.

## License
MIT. See LICENSE.
