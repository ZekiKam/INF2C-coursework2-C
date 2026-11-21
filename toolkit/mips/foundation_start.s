.set noreorder
.set noat
.section .text.start, "ax", @progbits
.globl _start
.globl __coursework_stop
_start:
    # Foundation programs run from the uncached reset alias. Initialise only
    # the ABI state that the compiled entry uses, then enter its C code.
    addu $ra, $zero, $zero
    lui $sp, 0xbfc0
    addiu $sp, $sp, 0x1000
    j __coursework_entry
    addu $zero, $zero, $zero

__coursework_stop:
    # The completion store has already ended the software simulation.
    # Keep the real CPU in mapped memory while the hardware harness drains.
    beq $zero, $zero, __coursework_stop
    addu $zero, $zero, $zero
