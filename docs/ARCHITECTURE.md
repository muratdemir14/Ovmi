# Ovmi Architecture

## Implemented foundation
- **Core / Machine:** owns guest RAM and coordinates execution.
- **CPU:** small software instruction interpreter.
- **Memory:** bounded byte-addressable guest memory.

## Planned modules
- **Manager:** desktop machine management interface.
- **Devices:** virtual display, keyboard, pointer and device bus.
- **Storage:** virtual disk and controller abstractions.
- **Firmware:** boot interface and firmware research.

## Current CPU subset
NOP, HLT, MOV r32/immediate, ADD EAX/immediate, SUB EAX/immediate, short JMP, JZ and JNZ.

This is not a complete x86-64 emulator, hypervisor, or bootable virtual machine. Unsupported opcodes fault explicitly.
