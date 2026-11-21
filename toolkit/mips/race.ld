OUTPUT_ARCH(mips)
ENTRY(_start)

/* Level99 race layout: a 64 KB image. Boot code at 0x0000, the completion
 * flag at 0x010c, then code, constants and globals (any size), and a 16 KB
 * stack whose top is the end of the image (0x10000). */
SECTIONS
{
    . = 0x9fc00000;
    .start : { KEEP(*(.text.start)) }
    ASSERT(. <= 0x9fc00100, "Startup exceeds its reserved area")

    . = 0x9fc00110;
    .text : { *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    /* Zero-initialised globals are stored as zeros in the image too. */
    .data : { *(.data .data.* .sdata .sdata.*) *(.bss .bss.* .sbss .sbss.*) *(COMMON) }
    ASSERT(. <= 0x9fc0c000, "Program and data overlap the 16 KB stack area")

    /DISCARD/ : { *(.reginfo .MIPS.abiflags .pdr .comment .note* .gnu.attributes) }
}
