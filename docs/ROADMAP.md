# Ovmi Roadmap

Ovmi is being developed as an independent virtual-machine engine. The roadmap below describes the intended implementation order; a checked item means implemented and covered by tests, not merely planned.

## Phase 0 — Repository and execution foundations
- [x] C++17 and CMake project foundation
- [x] Bounded guest RAM
- [x] Initial CPU interpreter foundations
- [x] Windows and Ubuntu GitHub Actions CI

## Phase 1 — Core devices and storage foundations
- [x] Raw sector disk-image container and read/write API
- [x] Basic I/O port mapping abstraction
- [x] 80x25 VGA text-buffer abstraction
- [ ] Device timing and bus-level integration

## Phase 2 — 8086 real mode and firmware bootstrap
- [x] Initial 16-bit real-mode CPU subset
- [x] Segment:offset address translation and 16-bit ModR/M forms
- [x] Stack, conditional branches, software interrupt vector dispatch and IRET
- [ ] Broader 8086 instruction coverage (complete base opcode map and opcode groups)
- [ ] 80186 instruction additions and documented CPU-generation profile
- [ ] 80386 instructions in real mode, 32-bit operand/address-size prefixes, 32-bit registers
- [ ] Full ModR/M and SIB decoding, segment overrides, REP/REPE/REPNE string operations
- [ ] Accurate exceptions, flags, divide behavior, and invalid-opcode handling
- [ ] BIOS interrupt service layer (including INT 10h video, INT 13h disk, INT 15h system services, INT 16h keyboard, and INT 1Ah clock)
- [ ] BIOS data area, equipment/configuration data, memory map reporting, and boot handoff
- [ ] BIOS disk services backed by virtual disk devices
- [ ] Execute and validate real boot-sector code in the emulator

## Phase 3 — PC interrupt, timer, and storage hardware
- [ ] 8259A-compatible master/slave PIC: initialization, masks, priority, EOI, IRQ routing
- [ ] 8253/8254-compatible PIT: channel modes, divisor, input/output state, periodic tick source
- [ ] Hardware interrupt delivery integrated with CPU IF/INTR behavior
- [ ] ATA PIO controller: task-file registers, IDENTIFY, READ/WRITE SECTORS, status/error handling
- [ ] Primary/secondary ATA channels, master/slave device selection, IRQ14/IRQ15
- [ ] ATAPI packet-device support and virtual CD/DVD image attachment
- [ ] Deterministic device scheduling and guest-visible timing

## Phase 4 — 32-bit IA-32 Protected Mode
- [ ] 32-bit general-purpose registers and EIP/EFLAGS execution state
- [ ] 32-bit operand/address-size decoding, ModR/M and SIB addressing
- [ ] Expand 80386 instruction coverage (integer, control-transfer, bit, string, system and descriptor-table instructions)
- [ ] Control registers CR0/CR2/CR3/CR4 and model-specific register foundations
- [ ] GDT and segment descriptors: base, limit, access rights, granularity, present and privilege checks
- [ ] Segment selectors, CPL/DPL/RPL checks, code/data/system segments
- [ ] Protected-mode far control transfers and privilege transitions
- [ ] IDT interrupt/trap gates, hardware/software interrupts and CPU exceptions
- [ ] TSS, task-state support foundations, and stack switching
- [ ] Protected-mode IRET and exception error-code semantics
- [ ] Real-mode to protected-mode transition tests and fault regression tests

## Phase 5 — Paging and virtual memory
- [ ] 32-bit two-level paging (page directory and page tables)
- [ ] 4 KiB pages, present/read-write/user permissions, accessed/dirty bits
- [ ] CR0.PG, CR3 reload behavior, CR2 fault address, and page-fault (#PF) delivery
- [ ] 4 MiB pages where supported (PSE)
- [ ] PAE paging and 2 MiB pages
- [ ] TLB model and invalidation instructions (INVLPG)
- [ ] Tests for protection violations, page faults, and address translation

## Phase 6 — x86-64 Long Mode
- [ ] Long-mode capability and enablement model (CPUID, EFER, CR0/CR4)
- [ ] 64-bit GPRs, RIP, RFLAGS, R8–R15 and 64-bit instruction decoding
- [ ] Four-level paging (PML4) and canonical-address checks
- [ ] 1 GiB / 2 MiB large-page support as applicable
- [ ] Long-mode segmentation rules and compatibility submode
- [ ] SYSCALL/SYSRET and required MSR behavior
- [ ] CPUID feature leaves and a documented virtual CPU feature profile
- [ ] 32-bit protected-mode to long-mode transition tests

## Phase 7 — Firmware: UEFI and ACPI
- [ ] Keep legacy BIOS and UEFI as distinct firmware boot paths
- [ ] UEFI system table, boot services, handles, protocols and memory map
- [ ] UEFI PE/COFF image loading and boot-services handoff
- [ ] UEFI runtime-services foundations and variable storage
- [ ] GPT partition discovery and EFI System Partition access
- [ ] ACPI RSDP, RSDT/XSDT and table discovery/checksum validation
- [ ] MADT interrupt-controller topology and processor descriptions
- [ ] FADT, reset-register and power-management descriptions
- [ ] HPET/other timer table discovery and guest-visible integration
- [ ] AML interpreter subset required by selected guest operating systems
- [ ] ACPI shutdown, reboot and power-state behavior

## Phase 8 — Guest boot validation
- [ ] Minimal custom boot test image
- [ ] DOS-compatible real-mode test image
- [ ] 32-bit protected-mode test kernel
- [ ] 32-bit Linux boot target
- [ ] x86-64 Linux boot target
- [ ] UEFI/GPT Linux boot target
- [ ] Windows guest boot research and staged compatibility validation
- [ ] ISO attachment and virtual optical-drive boot flow

## Phase 9 — Virtual-machine manager and performance
- [ ] Machine configuration and lifecycle management
- [ ] Start, pause, resume, reset and stop controls
- [ ] Display, keyboard and pointer input integration
- [ ] Snapshots, logs and diagnostics
- [ ] Profiling, deterministic regression benchmarks and performance work
- [ ] Optional hardware-acceleration backend research (Intel VT-x / AMD-V), separate from the software CPU engine

## Architectural rules
- The software CPU interpreter and virtual hardware devices remain independent modules.
- BIOS and UEFI are separate firmware implementations; UEFI does not replace the legacy BIOS path.
- The 32-bit Protected Mode milestone is mandatory and precedes paging and Long Mode.
- Paging is implemented and tested first for 32-bit IA-32, then extended for PAE and x86-64.
- A device or CPU feature is not considered complete until its behavior is covered by automated tests.
- Guest compatibility claims require repeatable boot tests with recorded images and configurations.
- No QEMU, VirtualBox, or VMware backend is used.

Roadmap entries marked [ ] are planned work and are not currently implemented.
