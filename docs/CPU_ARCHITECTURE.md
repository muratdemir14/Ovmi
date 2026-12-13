# CPU architecture status and implementation plan

## Current implementation

Ovmi currently contains:
- A legacy 32-bit demonstration interpreter.
- A separate initial 16-bit x86 real-mode interpreter named `RealModeCpu`.

The real-mode core models 16-bit general and segment registers, IP, individual FLAGS state, 20-bit physical address translation with A20 disabled, 16-bit ModR/M effective-address forms, arithmetic flags, conditional branches, stack operations, IRET/PUSHF/POPF, and an injectable software-interrupt callback.

The currently implemented real-mode instruction subset includes NOP, HLT, CLI, STI, CLD, STD, MOV immediate to 8/16-bit registers, INC/DEC 16-bit registers, PUSH/POP general registers, short conditional jumps, short/near/far JMP, INT callback/vector dispatch, IRET, PUSHF/POPF, accumulator immediate ADD/SUB/CMP, selected 16-bit MOV/XOR/ADD/CMP register-memory forms, byte MOV/XOR forms, segment-register PUSH/POP and MOV, and REP MOVSB/MOVSW.

This is an early subset, not a complete 8086 implementation. It does not yet provide full 80186/80386 coverage, complete BIOS services, hardware PIC/PIT/ATA/ATAPI devices, protected mode, paging, or x86-64 long mode. The current CPU cannot boot general-purpose operating-system images.

## Required CPU architecture progression

### 1. Broader 8086 and 80386 instruction support
- Complete the 8086 base instruction set and opcode groups.
- Add 80186 additions as a separately tested compatibility profile.
- Add 80386 32-bit registers and 32-bit operand/address-size prefixes.
- Implement complete ModR/M and SIB decoding, string instructions, repeat prefixes, and architectural exception behavior.
- Keep unsupported instructions explicit; never silently treat an unknown opcode as a NOP.

### 2. 32-bit IA-32 Protected Mode
Protected Mode is a required, standalone milestone between real mode and paging/Long Mode. It must not be skipped.

Required architectural state and behavior:
- EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP, EIP and EFLAGS.
- CR0, CR2, CR3 and the required CR4 state.
- GDTR, IDTR, LDTR and TR.
- GDT/LDT descriptors, selectors, segment caches and descriptor validation.
- CPL/DPL/RPL privilege checks and protected control transfers.
- IDT interrupt/trap gates, CPU exceptions, error codes and IRET.
- TSS-based privilege stack switching and task-state foundations.
- Correct real-mode to protected-mode transition behavior.

### 3. Paging
Implement 32-bit non-PAE paging first, including page-directory/page-table walks, permissions, accessed/dirty bits, CR2 updates, and #PF delivery. Add PSE and PAE only after the base implementation is tested. Then extend the memory translation layer for x86-64 page tables.

### 4. x86-64 Long Mode
Add long-mode enablement, 64-bit registers and decoding, canonical-address validation, four-level page tables, compatibility mode, CPUID/MSR behavior, and the required system instructions. Long Mode depends on working protected mode and paging.

## Separation of concerns

- CPU execution owns instruction decoding, architectural registers, flags, exceptions and privilege transitions.
- The memory subsystem owns guest physical memory and address translation interfaces.
- The interrupt controllers own IRQ prioritization and delivery requests; the CPU decides whether and how to accept them.
- Firmware owns BIOS/UEFI interfaces and boot handoff.
- ATA/ATAPI devices expose hardware register/packet behavior through the I/O bus and access disk-image storage through a separate interface.

See [ROADMAP.md](ROADMAP.md) for the full CPU, firmware, device and guest-boot sequence.

## Latest implementation increment

- Added an IA-32 architectural register-state foundation in `include/ovmi/cpu/ia32_registers.hpp`: 32-bit GPR storage with 16-bit and legacy 8-bit aliases, EIP/EFLAGS, segment selectors, CR0-CR4 storage, GDTR and IDTR state.
- Extended the real-mode interpreter with immediate arithmetic group opcodes 80h/81h/83h (ADD, OR, ADC, SBB, AND, SUB, XOR, CMP) and accumulator moffs loads/stores A0h-A3h.
- Added regression tests for register aliasing/system-state storage and the new real-mode instructions.

This is architectural groundwork only: the IA-32 register file is not yet connected to instruction execution, descriptor checks, protected-mode transitions, paging, or hardware exception delivery.

## Protected-mode groundwork increment

- Added `Ia32Selector` helpers for selector index, TI (GDT/LDT selection), and RPL extraction.
- Added an 8-byte IA-32 segment descriptor decoder for base, effective limit, access byte, DPL, present, executable/readable-writable type bits, granularity, and default operand-size flag.
- Added a GDT/LDT table-limit bounds helper and regression tests for descriptor decoding, selector fields, and bounds.

This is descriptor-format groundwork only. Descriptor lookup from guest memory, privilege validation, hidden segment caches, LGDT/LIDT execution, far control transfers, IDT gates, exception delivery, and the CR0.PE mode transition remain future work. Protected Mode is not yet implemented.


- Added guest-memory GDT lookup using GDTR base/limit, including null-selector handling, rejection of LDT selectors until LDTR exists, and guest-memory bounds checks.
- Added tests for descriptor lookup from guest RAM and invalid selector/table-limit handling.

## Initial IA-32 Protected Mode implementation increment

- Added a standalone protected-mode segment loader backed by guest-memory GDT descriptors.
- CR0.PE controls whether protected-mode segment loads are permitted.
- Added hidden segment-cache state (selector, base, effective limit, access and flags).
- Added initial CS, SS and data-segment type/present/privilege checks, plus null-selector handling for data segments.
- Added regression coverage for pre-PE rejection, code/data/stack segment loads, cache population, and null selector behavior.

Scope limitation: this is the first protected-mode segment-loading slice, not a complete 32-bit protected-mode CPU. The existing real-mode interpreter is not yet transitioned into this IA-32 execution state. LGDT instruction decoding, far JMP/CALL transition, 32-bit instruction execution, IDT gates, exceptions, TSS and IRET privilege transitions remain outstanding.

## IA-32 transition and execution increment

- Added `Ia32ExecutionCore` as a separate execution path so the existing 16-bit `RealModeCpu` remains unchanged.
- Implemented real-mode `LGDT m` (`0F 01 /2`) for the 16-bit direct-memory addressing form.
- Implemented `MOV r32, CR0` and `MOV CR0, r32` for register-form CR0 transfers, plus accumulator OR-immediate for setting PE.
- Implemented the far JMP transition path (`EA`) that resolves and loads the protected-mode CS descriptor/cache after CR0.PE is set.
- Added a small 32-bit protected-mode instruction subset: `MOV r32, imm32`, `INC r32`, `ADD EAX, imm32`, register-register `MOV`, `NOP`, and `HLT`.
- Added an end-to-end regression test that executes LGDT, sets CR0.PE, performs a far jump into a flat 32-bit code segment, executes 32-bit instructions, and halts.

This is a real, executable transition slice, not full IA-32 compatibility. The protected code-segment default-size check is derived from the cached descriptor flags. The current core intentionally faults on unsupported opcodes and addressing forms. Remaining major work includes full ModR/M/SIB memory addressing, protected-mode data/stack segment setup and checks, IDT gates and exception delivery, IRET, privilege transitions/TSS, and then paging.

## IA-32 IDT, interrupt delivery and IRET increment

- Added IDTR-backed 8-byte IDT gate lookup with table-limit and guest-memory bounds checks.
- Added present/type validation for 32-bit interrupt gates (type 0xE) and trap gates (type 0xF).
- Added protected-mode interrupt entry: push EFLAGS, CS and EIP to the current SS:ESP stack, load handler CS:EIP, and clear IF for interrupt gates.
- Added 32-bit IRET restoration of EIP, CS and EFLAGS from the current stack.
- Added a round-trip regression test that checks gate dispatch, interrupt-frame layout, IF handling and IRET restoration.

Scope limits: this increment does not implement privilege-level changes, TSS/alternate stacks, task gates, hardware PIC delivery, nested-fault escalation, or full architecturally precise exception/error-code behavior. IRET currently handles same-privilege returns only. The execution core remains a limited IA-32 instruction subset.
## IA-32 exception error-code delivery increment

- Added an explicit exception-delivery API that can attach a CPU-supplied 32-bit error code to the current-privilege interrupt frame.
- Kept ordinary interrupt and software INT entry on the no-error-code path.
- Added a regression test for #GP-style error-code frame placement and handler cleanup before IRET.

Scope limits: exception vectors are currently delivered explicitly by the caller; the instruction decoder does not yet generate architecturally precise #DE/#UD/#GP/#PF exceptions automatically. Double-fault escalation, exception-specific error-code construction, privilege transitions, TSS stack switching, and hardware PIC IRQ delivery remain future work.
## IA-32 Task Register and 32-bit TSS foundation

- Added LTR-style task-register loading for an available 32-bit TSS descriptor from the GDT.
- Validates non-null GDT selector, system descriptor type, present bit, minimum architectural TSS limit, and guest-memory bounds.
- Marks the descriptor busy after a successful load and retains TR selector/base/limit.
- Exposes the 32-bit TSS SS0 and ESP0 fields for the upcoming privilege-level stack-switch implementation.
- Added a regression test for descriptor validation, busy-bit update, and SS0:ESP0 reads.

Scope limits: this increment does not yet perform CPL transitions, interrupt-gate privilege checks, stack switching, or IRET outer-privilege returns. It is TSS/TR groundwork, not complete Ring 0–3 support.

## Initial Ring 3 to Ring 0 privilege-transition slice

- Interrupt delivery now inspects the target code descriptor privilege level.
- On an inward privilege transition, the execution core obtains SS0:ESP0 from the loaded 32-bit TSS, loads the ring-0 stack segment, and saves the previous SS:ESP together with EFLAGS, CS and EIP.
- IRET now recognizes an outer-privilege return and restores the saved ESP:SS after restoring EIP:CS:EFLAGS.
- Added a regression test for a Ring 3 to Ring 0 interrupt entry and Ring 0 to Ring 3 IRET round trip.

Limitations: this is an initial same-task privilege-transition slice, not complete x86 protection. Software INT gate DPL checks, conforming-code edge cases, full descriptor accessed-bit semantics, fault-atomic delivery, privilege-aware instruction checks, SYSENTER/SYSEXIT, task gates, and full exception escalation remain unimplemented. Do not treat this as a secure isolation boundary yet.

## Software INT gate privilege checks

- Software INT instruction delivery now checks the IDT gate DPL against the current CPL before entering the handler.
- Hardware/external interrupt delivery and explicitly injected exception delivery remain separate paths and do not use the software-INT gate DPL check.
- Added a Ring 3 regression test proving that INT to a DPL 0 gate is rejected.

Limitations: successful Ring 3 software INT to DPL 3 gates, full conforming-segment rules, and comprehensive descriptor privilege validation remain to be implemented.
## Ring 3 software INT to DPL 3 gate

- Added a successful Ring 3 software INT path through a DPL 3 IDT interrupt gate.
- Added a same-privilege IRET round-trip regression test covering EIP, CS, SS, ESP, and EFLAGS restoration.
- Retained the negative test proving that Ring 3 cannot invoke a DPL 0 gate with software INT.

Scope limits: this does not complete conforming-code-segment semantics or comprehensive CPL/DPL/RPL checks for all instructions and descriptor types.

## Ring 3 privileged-instruction checks

- HLT now rejects execution when Protected Mode is active and CPL is not zero.
- LGDT now requires CPL 0 in Protected Mode.
- MOV to/from control registers now requires CPL 0 in Protected Mode.
- Added a regression test proving Ring 3 cannot execute MOV CR0.

Scope: this closes only the privileged instructions currently implemented by the execution core. The decoder still implements a limited instruction subset; full x86 privilege and exception semantics are not yet complete.

## Initial 32-bit non-PAE paging foundation

- Added `Ia32Paging32` with CR3 page-directory selection and two-level 4 KB page translation.
- Enforces Present, User/Supervisor and Read/Write permissions, including supervisor write-protect behavior when CR0.WP is modeled as enabled.
- Updates PDE/PTE Accessed bits and PTE Dirty bit.
- Raises a typed page-fault exception containing the linear address and x86 page-fault error-code bits; the paging unit exposes the CR2-equivalent fault address.
- Added tests for address translation, A/D bits, user access denial, write protection and fault state.

Scope: this is a standalone translation unit. It is not yet wired into IA-32 instruction fetch, stack, or data-memory accesses; CPU-generated #PF delivery, CR0.PG/CR0.WP and CR3 instruction integration, TLB behavior, PSE/PAE and full reserved-bit rules remain future work.

## Paging connected to IA-32 execution core (initial slice)

- The IA-32 execution core now owns an `Ia32Paging32` instance and exposes it for machine setup/testing.
- Instruction fetches pass through linear-to-physical translation when CR0.PG is enabled.
- Stack reads and writes pass through paging with the current CPL and read/write intent, so user/supervisor and write permissions are checked for these accesses.
- MOV CR support now includes CR3 writes and CR2/CR3 reads; CR0.PG is rejected unless CR0.PE is set, and CR0.WP updates the paging write-protect setting.
- Translation faults raised during instruction fetch/stack access are routed to IDT vector 14 with the page-fault error code.

Limitations: ordinary data-memory ModR/M instructions are not implemented in this execution subset, so there is no general data load/store path to translate yet. The current exception delivery path is an initial integration and does not yet model all fault-atomicity, nested-fault/double-fault, TLB, global-page, PSE, PAE or reserved-bit behaviors. CR2 is exposed by the paging unit; full architectural MOV-to-CR2 behavior is not implemented.

## General IA-32 data-memory paging path (initial MOV subset)

- Added 32-bit ModR/M effective-address decoding for register-indirect, displacement, and SIB forms used by MOV r/m32,r32 and MOV r32,r/m32.
- Memory operands now use DS or SS according to the effective-address base and validate the segment limit.
- 32-bit data reads/writes translate each byte through the paging unit, so page-boundary accesses are checked independently and writes request write permission.
- Register-to-register MOV behavior remains unchanged.

Scope: this is an initial 32-bit MOV memory-operand subset. Address-size overrides, segment overrides, string operations and the broader x86 load/store instruction family remain unimplemented. Multi-byte stores are not transactional if a later byte faults; architectural restart/fault atomicity remains future work.

## IA-32 byte/word MOV memory operands

- Added MOV r/m8,r8 and MOV r8,r/m8 (opcodes 88/8A), including legacy high-byte register aliases AH/CH/DH/BH.
- Added operand-size-aware MOV r/m16,r16 and MOV r16,r/m16 via 66h, while retaining the 32-bit forms.
- Effective-address segment-limit validation now uses the selected operand width.
- All memory bytes continue through paging translation individually, preserving per-page permission checks across boundaries.
- Added a regression test covering byte stores/loads, high-byte registers, and 16-bit stores/loads.
