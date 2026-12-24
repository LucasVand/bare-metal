// ESP32-C6 LP uses vectored mtvec, with all external IRQs on slot 30.
.section .lp_vectors,"ax",@progbits
.global lp_scheduler_vectors
lp_scheduler_vectors:
    .option push
    .option norvc
    j .Lexception
    .rept 29
    j lp_scheduler_fault
    .endr
    j __common_isr
    j lp_scheduler_fault
    .option pop

.section .text
.Lexception:
    // Only machine ECALL enters the scheduler. Resume after its 4-byte opcode.
    addi sp, sp, -16
    sw t0, 0(sp)
    sw t1, 4(sp)
    csrr t0, mcause
    li t1, 11
    bne t0, t1, lp_scheduler_fault
    csrr t0, mepc
    addi t0, t0, 4
    csrw mepc, t0
    lw t0, 0(sp)
    lw t1, 4(sp)
    addi sp, sp, 16
    j __common_isr

// A board enabling other LP interrupt sources must supply an acknowledgement
// handler. Stop on unexpected sources instead of entering an interrupt storm.
.weak lp_scheduler_external_irq
lp_scheduler_external_irq:
    j lp_scheduler_fault

.weak lp_scheduler_fault
lp_scheduler_fault:
    csrci mstatus, 8
1:  wfi
    j 1b
