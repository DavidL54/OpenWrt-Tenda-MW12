.set noreorder
.set noat
.set mips32r2
.section .text,"ax",@progbits
.globl _start
_start:
    lui $26, 0xb801
    sw $0, 0x3434($26)
    sw $0, 0x3438($26)
    sync
    lw $27, 0x3434($26)
    bne $27, $0, failed
    nop
    lw $27, 0x3438($26)
    bne $27, $0, failed
    nop
    ori $27, $0, 0x4000
settle:
    addiu $27, $27, -1
    bne $27, $0, settle
    nop
    lui $26, 0x8010
    jr $26
    nop
failed:
    b failed
    nop
