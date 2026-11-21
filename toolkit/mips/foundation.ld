OUTPUT_ARCH(mips)
ENTRY(_start)

SECTIONS
{
    . = 0xbfc00000;
    .start : { KEEP(*(.text.start)) }
    ASSERT(. <= 0xbfc00100, "Startup exceeds its reserved area")

    . = 0xbfc00100;
    .data : { *(.data .data.* .sdata .sdata.*) }
    ASSERT(SIZEOF(.data) <= 16, "Foundation data area exceeds four words")
    .bss (NOLOAD) : { *(.bss .bss.* .sbss .sbss.*) *(COMMON) }
    ASSERT(SIZEOF(.bss) == 0, "Globals must be included in the initial image")
    __coursework_done = 0xbfc0010c;

    . = 0xbfc00110;
    .text : { KEEP(*(.text.__coursework_entry)) *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    ASSERT(. <= 0xbfc00800, "Program exceeds the code area")

    /DISCARD/ : { *(.reginfo .MIPS.abiflags .pdr .comment .note* .gnu.attributes) }
}
