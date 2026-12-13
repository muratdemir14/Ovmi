# Boot and guest OS compatibility

## Current state
Ovmi is not yet capable of booting an ISO, a boot sector, Windows, Linux, or another guest operating system. The current CPU interpreter is a small instruction subset used for early unit tests only.

## Required subsystems before guest OS boot
1. Accurate x86 real-address mode execution and segmentation.
2. BIOS-compatible firmware services and boot-device selection.
3. Interrupt controller, timer, keyboard controller, and DMA behavior where required.
4. ATA/ATAPI or another documented virtual storage controller.
5. VGA-compatible display path and keyboard input.
6. Protected mode, paging, descriptor tables, and a broad x86 instruction implementation.
7. Long mode and the x86-64 architectural state for 64-bit guests.
8. UEFI firmware and ACPI/device tables for modern operating systems.
9. Deterministic integration tests using legally redistributable boot test images.

## Compatibility policy
A guest OS is supported only after it boots and passes repeatable tests on the named Ovmi release. A successful host build is not evidence of guest compatibility.
