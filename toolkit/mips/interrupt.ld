OUTPUT_ARCH(mips)
ENTRY(_start)

SECTIONS
{
    . = 0x9fc00000;
    .start : { KEEP(*(.text.start)) }
    ASSERT(. <= 0x9fc00100, "Startup exceeds its reserved area")

    . = 0x9fc00100;
    .data : { *(.data.depth) *(.data .data.* .sdata .sdata.*) }
    ASSERT(. <= 0x9fc0010c, "Globals overlap the completion flag")
    .bss (NOLOAD) : { *(.bss .bss.* .sbss .sbss.*) *(COMMON) }
    ASSERT(SIZEOF(.bss) == 0, "Globals must be included in the initial image")

    . = 0x9fc00380;
    .vector : { KEEP(*(.text.vector)) }
    ASSERT(. <= 0x9fc00400, "Exception vector is too large")

    . = 0x9fc00400;
    .text : { *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    ASSERT(. <= 0x9fc00c00, "Program overlaps the stack area")

    /DISCARD/ : { *(.reginfo .MIPS.abiflags .pdr .comment .note* .gnu.attributes) }
}
