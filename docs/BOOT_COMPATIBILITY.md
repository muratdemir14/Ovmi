# Boot compatibility

## Current status

Ovmi includes a raw sector disk-image layer and an initial MBR-style boot-sector loader. The loader reads LBA 0, checks the 0x55AA signature, and copies the 512-byte sector to guest physical address 0x7C00.

**This is not yet an operating-system boot implementation.** The current CPU interpreter is a small 32-bit educational subset, not an x86 real-mode or x86-64 implementation. Boot code cannot yet be reliably executed. BIOS interrupt services, interrupt controllers, timers, ATA controller programming, PCI enumeration, and UEFI services are not implemented.

## Compatibility policy

- Accepting a boot-sector image means only that its first sector passed validation and was copied into guest RAM.
- It does not mean that the boot code can execute.
- No Windows or Linux guest version is currently certified.
- Windows 7 SP1–Windows 11 are host compatibility targets, not verified support claims.

## Required milestones

1. Implement a tested 16-bit x86 real-mode core: register widths, segment:offset addressing, flags, prefixes, ModR/M decoding, stack, and control flow.
2. Add BIOS services required by bootloaders: video, disk, memory map, and keyboard.
3. Implement interrupt controllers, PIT, DMA where required, and an ATA/ATAPI disk controller.
4. Add protected mode, paging, descriptor tables, and exception delivery.
5. Add x86-64 long mode and modern guest device interfaces.
6. Add ISO9660/El Torito and UEFI boot paths.
7. Run reproducible guest boot tests and publish a compatibility matrix only after successful tests.

Ovmi will not claim full OS support until real guest installers and installed systems boot and run in repeatable tests.
