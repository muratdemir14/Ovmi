# Ovmi Roadmap

## Phase 0 — Repository foundation
- [x] C++17 and CMake foundation
- [x] Bounded guest RAM
- [x] Initial instruction interpreter
- [x] Windows and Ubuntu CI

## Phase 1 — Device and storage foundation
- [x] Raw sector disk image container
- [x] Basic I/O port mapping abstraction
- [x] 80x25 VGA text buffer abstraction
- [x] Unit tests for storage and device abstractions

## Phase 2 — Firmware bootstrap foundation
- [x] MBR-style 512-byte sector signature validation
- [x] Load sector zero to physical address 0x7C00
- [x] Unit tests for valid and invalid boot-sector signatures
- [ ] Execute boot code in accurate x86 real mode

## Phase 3 — CPU architecture
- [ ] 16-bit register and segment model
- [ ] ModR/M and SIB decoding
- [ ] Arithmetic flags and stack semantics
- [ ] Interrupts, exceptions, and privilege levels
- [ ] Protected mode and paging
- [ ] x86-64 long mode

## Phase 4 — Firmware and devices
- [ ] BIOS-compatible firmware services
- [ ] ATA PIO disk controller
- [ ] PIC, PIT, keyboard controller
- [ ] UEFI and ACPI

## Phase 5 — Guest OS support
- [ ] Bootable Linux test target
- [ ] Modern Linux distribution validation
- [ ] Windows guest boot research and validation
- [ ] ISO image support and virtual optical drive

## Phase 6 — Desktop manager
- [ ] Machine creation and configuration UI
- [ ] Start, pause, reset, and stop controls
- [ ] Display window, keyboard and pointer capture
- [ ] Snapshots and logs

## Phase 7 — Performance and compatibility
- [ ] Profiling and benchmarks
- [ ] Optional Intel VT-x / AMD-V acceleration
- [ ] Host compatibility matrix including older Windows releases

Roadmap entries are plans, not completed features. Guest OS support must be verified by boot tests.
