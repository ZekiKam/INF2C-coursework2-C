.set noreorder
.set noat
.section .text.vector, "ax", @progbits
    # CPU enters at uncached BFC00380; switch explicitly to cached code.
    # k0 is reserved as the exception trampoline scratch register.
    lui $k0, %hi(interrupt_entry)
    addiu $k0, $k0, %lo(interrupt_entry)
    jr $k0
    nop
.section .text.interrupt_entry, "ax", @progbits
interrupt_entry:
    # 16 bytes of outgoing C arguments, all GPRs except zero/sp, HI/LO/EPC.
    # EXL remains set: this first example does not enable nesting.
    addiu $sp, $sp, -160
    sw $1, 16($sp)
    sw $2, 20($sp)
    sw $3, 24($sp)
    sw $4, 28($sp)
    sw $5, 32($sp)
    sw $6, 36($sp)
    sw $7, 40($sp)
    sw $8, 44($sp)
    sw $9, 48($sp)
    sw $10, 52($sp)
    sw $11, 56($sp)
    sw $12, 60($sp)
    sw $13, 64($sp)
    sw $14, 68($sp)
    sw $15, 72($sp)
    sw $16, 76($sp)
    sw $17, 80($sp)
    sw $18, 84($sp)
    sw $19, 88($sp)
    sw $20, 92($sp)
    sw $21, 96($sp)
    sw $22, 100($sp)
    sw $23, 104($sp)
    sw $24, 108($sp)
    sw $25, 112($sp)
    sw $26, 116($sp)
    sw $27, 120($sp)
    sw $28, 124($sp)
    sw $30, 128($sp)
    sw $31, 132($sp)
    mfhi $k0
    sw $k0, 136($sp)
    mflo $k0
    sw $k0, 140($sp)
    mfc0 $k0, $14
    nop
    sw $k0, 144($sp)
    jal __coursework_interrupt_dispatch
    nop
    lw $k0, 144($sp)
    mtc0 $k0, $14
    nop
    nop
    nop
    # OpenMIPS load-to-MTHI/MTLO forwarding needs two independent slots.
    # Keep these NOPs: back-to-back LW/MTHI restores a stale register value.
    lw $k0, 136($sp)
    nop
    nop
    mthi $k0
    lw $k0, 140($sp)
    nop
    nop
    mtlo $k0
    lw $1, 16($sp)
    lw $2, 20($sp)
    lw $3, 24($sp)
    lw $4, 28($sp)
    lw $5, 32($sp)
    lw $6, 36($sp)
    lw $7, 40($sp)
    lw $8, 44($sp)
    lw $9, 48($sp)
    lw $10, 52($sp)
    lw $11, 56($sp)
    lw $12, 60($sp)
    lw $13, 64($sp)
    lw $14, 68($sp)
    lw $15, 72($sp)
    lw $16, 76($sp)
    lw $17, 80($sp)
    lw $18, 84($sp)
    lw $19, 88($sp)
    lw $20, 92($sp)
    lw $21, 96($sp)
    lw $22, 100($sp)
    lw $23, 104($sp)
    lw $24, 108($sp)
    lw $25, 112($sp)
    lw $26, 116($sp)
    lw $27, 120($sp)
    lw $28, 124($sp)
    lw $30, 128($sp)
    lw $31, 132($sp)
    addiu $sp, $sp, 160
    eret
    nop
