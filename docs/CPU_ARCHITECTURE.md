# CPU architecture status

Ovmi contains a legacy 32-bit demonstration interpreter and a separate initial 16-bit x86 real-mode interpreter (RealModeCpu). The real-mode core models 16-bit general and segment registers, IP, individual FLAGS state, 20-bit physical address translation with A20 disabled, 16-bit ModR/M effective-address forms, arithmetic flags, conditional branches, stack operations, IRET/PUSHF/POPF, and an injectable software-interrupt callback.

Supported instruction subset: NOP, HLT, CLI, STI, CLD, STD, MOV immediate to 8/16-bit registers, INC/DEC 16-bit registers, PUSH/POP general registers, short conditional jumps, short/near/far JMP, INT callback, IRET, PUSHF/POPF, accumulator immediate ADD/SUB/CMP, and selected 16-bit MOV/XOR/ADD/CMP register-memory forms, byte MOV/XOR forms, segment-register PUSH/POP and MOV, and REP MOVSB/MOVSW.

This is not a complete 8086/80186/80286/80386 implementation. Prefix support currently covers segment overrides only. Operand/address-size overrides, REP/string instructions, complete opcode groups, hardware interrupts, privilege transitions, protected mode, paging, and long mode remain unsupported. Many boot sectors will still fail on unsupported instructions or missing BIOS services.

Unsupported instructions fault explicitly. The memory object must cover translated physical addresses. BIOS services are supplied by a future firmware implementation; the callback is only an integration point.
