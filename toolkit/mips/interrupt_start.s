.set noreorder
.set noat
.section .text.start, "ax", @progbits
.globl _start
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
    addu $1, $zero, $zero
    addu $2, $zero, $zero
    addu $3, $zero, $zero
    addu $4, $zero, $zero
    addu $5, $zero, $zero
    addu $6, $zero, $zero
    addu $7, $zero, $zero
    addu $8, $zero, $zero
    addu $9, $zero, $zero
    addu $10, $zero, $zero
    addu $11, $zero, $zero
    addu $12, $zero, $zero
    addu $13, $zero, $zero
    addu $14, $zero, $zero
    addu $15, $zero, $zero
    addu $16, $zero, $zero
    addu $17, $zero, $zero
    addu $18, $zero, $zero
    addu $19, $zero, $zero
    addu $20, $zero, $zero
    addu $21, $zero, $zero
    addu $22, $zero, $zero
    addu $23, $zero, $zero
    addu $24, $zero, $zero
    addu $25, $zero, $zero
    addu $26, $zero, $zero
    addu $27, $zero, $zero
    addu $28, $zero, $zero
    addu $29, $zero, $zero
    addu $30, $zero, $zero
    addu $31, $zero, $zero
    mthi $zero
    mtlo $zero
    lui $sp, 0x9fc0
    ori $sp, $sp, 0x1000
    mtc0 $zero, $13 # Cause.IV=0; clear software interrupt bits
    lui $t0, 0x0040
    ori $t0, $t0, 0x0401 # BEV=1, IM2=1, IE=1, EXL=ERL=0
    mtc0 $t0, $12
    nop
    nop
    nop
    jal main
    nop
    lui $t0, 0x9fc0
    ori $t0, $t0, 0x0100
    addiu $t1, $zero, 1
    sw $t1, 12($t0)
stop:
    beq $zero, $zero, stop
    nop
