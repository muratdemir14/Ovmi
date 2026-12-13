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

## Phase 2 — CPU architecture
- [ ] Accurate 16-bit real-address mode
- [ ] 16-bit register and segment model
- [ ] Full ModRM/SIB decoding and arithmetic flags
- [ ] Interrupts, exceptions, and privilege levels
- [ ] Protected mode and paging
- [ ] x86-64 long mode

## Phase 3 — Firmware and boot
- [ ] BIOS-compatible firmware
- [ ] Boot sector loading and execution
- [ ] ATA PIO disk controller
- [ ] Keyboard controller and timer
- [ ] UEFI and ACPI

## Phase 4 — Guest OS support
- [ ] Bootable Linux test target
- [ ] Modern Linux distribution validation
- [ ] Windows guest boot research and validation
- [ ] ISO image support and virtual optical drive

## Phase 5 — Desktop manager
- [ ] Machine creation and configuration UI
- [ ] Start, pause, reset, and stop controls
- [ ] Display window, keyboard and pointer capture
- [ ] Snapshots and logs

## Phase 6 — Performance and compatibility
- [ ] Profiling and benchmarks
- [ ] Optional Intel VT-x / AMD-V acceleration
- [ ] Host compatibility matrix including older Windows releases

Roadmap entries are plans, not completed features. Guest OS support must be verified by boot tests.
