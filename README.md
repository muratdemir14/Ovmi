# Ovmi

**Ovmi** is an independent desktop virtual machine project built around its own software execution engine. It does not use QEMU, VirtualBox, or VMware as a backend.

> **Status:** Early development. The repository now contains a C++17/CMake foundation, bounded guest memory, a small CPU instruction interpreter, a demo, and initial tests. It is not yet a complete x86-64 emulator, hypervisor, or bootable virtual machine. ISO boot and guest OS support are not implemented.

## Current prototype

- C++17 core with CMake build configuration.
- Byte-addressable guest RAM with bounds checking.
- Initial instruction interpreter: NOP, HLT, MOV r32/immediate, ADD EAX/immediate, SUB EAX/immediate, short JMP, JZ, and JNZ.
- Minimal machine lifecycle wrapper.
- Command-line demo and dependency-free tests.
- GitHub Actions build/test workflow for Windows and Ubuntu.

## Build

Requirements: CMake 3.16+ and a C++17 compiler.

```sh
cmake -S . -B build -DOVMI_BUILD_TESTS=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Run `ovmi --help`, `ovmi --version`, or `ovmi --demo`.

See [docs/BUILDING.md](docs/BUILDING.md) for details.

## Project structure

- `include/ovmi/` — public headers for core, CPU, memory, and planned modules.
- `src/` — implementation of the engine.
- `tests/` — CPU and memory tests.
- `config/` — sample machine configuration.
- `docs/` — architecture, build instructions, and roadmap.
- `scripts/` — helper build scripts.
- `.github/workflows/` — continuous integration.

## Planned direction

Ovmi aims to grow into an independent x86-64 virtual machine platform with its own CPU execution, memory, storage, device, firmware, and desktop manager components. Hardware virtualization (Intel VT-x / AMD-V) may be researched later; the initial development path is software-based.

Windows 7 SP1 (64-bit) through Windows 11 (64-bit) is a compatibility target, not a claim of verified support. Each host version and hardware configuration must be tested separately.

## Development principles

1. No external hypervisor application as a backend.
2. Keep the engine independent from the desktop UI.
3. Make unsupported instructions and invalid memory accesses explicit.
4. Add tests with every new instruction or subsystem.
5. Never present roadmap items as completed features.

## License

MIT. See [LICENSE](LICENSE).
