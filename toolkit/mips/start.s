.set noreorder
.set noat
.section .text.start, "ax", @progbits
.globl _start
.ent _start
_start:
    # Reset fetches the uncached BFC alias. Configure KSEG0, then enter the
    # linked 9FC cached alias through a register jump (J keeps PC high bits).
    addiu $t0, $zero, 3
    mtc0 $t0, $16
    nop
    nop
    nop
    lui $t0, %hi(cached_start)
    addiu $t0, $t0, %lo(cached_start)
    jr $t0
    nop
cached_start:
    lui   $sp, 0x9fc0
    ori   $sp, $sp, 0x1000
    jal   main
    nop
    lui   $t0, 0x9fc0
    ori   $t0, $t0, 0x0100
    addiu $t1, $zero, 1
    sw    $t1, 12($t0)      # testbench completion marker after main returns
stop:
    beq   $zero, $zero, stop
    nop
.end _start
