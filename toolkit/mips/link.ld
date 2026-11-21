OUTPUT_ARCH(mips)
ENTRY(_start)

SECTIONS
{
    . = 0x9fc00000;
    .start : { KEEP(*(.text.start)) }
    ASSERT(. <= 0x9fc00100, "Program exceeds the smoke-test code area")

    . = 0x9fc00100;
    .data : { *(.data .data.* .sdata .sdata.*) }
    ASSERT(SIZEOF(.data) <= 16, "Smoke-test data area exceeds four words")
    .bss (NOLOAD) : { *(.bss .bss.* .sbss .sbss.*) *(COMMON) }
    ASSERT(SIZEOF(.bss) == 0,
           "Additional globals need a larger memory/reset contract")

    . = 0x9fc00110;
    .text : { *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    ASSERT(. <= 0x9fc00800, "Program exceeds the code area")

    /DISCARD/ : { *(.reginfo .MIPS.abiflags .pdr .comment .note* .gnu.attributes) }
}
