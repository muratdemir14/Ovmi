# Ovmi

Ovmi is an independent virtual-machine engine project targeting Windows hosts. Its goal is to build its own CPU execution, memory, firmware, storage, and device subsystems without using QEMU, VirtualBox, or VMware as a backend.

**Development status: early engineering prototype.** Ovmi is not yet a complete x86 emulator and cannot currently boot Windows, Linux, or general-purpose ISO images.

## Implemented foundations
- C++17 engine and CMake build.
- Bounded guest RAM.
- Separate initial 16-bit x86 real-mode interpreter with segment:offset translation, 16-bit register/flag state, ModR/M memory forms, stack, conditional branches, software interrupt vector dispatch/IRET, segment-register moves, byte operations, and REP MOVS support for the currently implemented subset.
- The original small 32-bit demonstration interpreter remains separate; neither core is a complete x86/x86-64 CPU.
- Raw sector disk image creation and read/write API.
- I/O port mapping abstraction.
- 80x25 VGA text-buffer abstraction.
- MBR-style boot-sector signature validation and loading to guest address 0x7C00.
- Automated tests and Windows/Ubuntu GitHub Actions CI.

The boot-sector loader is only a firmware bootstrap primitive. The current CPU does not yet execute general x86 real-mode boot code.

## Build
Requires CMake 3.16+ and a C++17 compiler.

    cmake -S . -B build -DOVMI_BUILD_TESTS=ON
    cmake --build build --config Release --parallel 2
    ctest --test-dir build -C Release --output-on-failure

Run the executable with --help, --version, or --demo.

## Compatibility
Windows 7 SP1 through Windows 11 are host compatibility targets, not verified support claims. No guest operating-system compatibility is currently certified. See docs/BOOT_COMPATIBILITY.md and docs/ROADMAP.md.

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
