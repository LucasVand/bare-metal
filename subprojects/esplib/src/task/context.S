
#define TRAP_FRAME_SIZE 128
#define TRAP_MEPC       120
#define TRAP_MSTATUS    124
#define TASK_SP_OFFSET  12

.global __common_isr
.align 4
.section .text
__common_isr:
    /* Use the cooperative frame's register offsets, with gp in slot zero. */
    addi sp, sp, -TRAP_FRAME_SIZE
    sw   gp,   0(sp)
    sw   ra,   4(sp)
    sw   tp,   8(sp)
    sw   t0,  12(sp)
    sw   t1,  16(sp)
    sw   t2,  20(sp)
    sw   s0,  24(sp)
    sw   s1,  28(sp)
    sw   a0,  32(sp)
    sw   a1,  36(sp)
    sw   a2,  40(sp)
    sw   a3,  44(sp)
    sw   a4,  48(sp)
    sw   a5,  52(sp)
    sw   a6,  56(sp)
    sw   a7,  60(sp)
    sw   s2,  64(sp)
    sw   s3,  68(sp)
    sw   s4,  72(sp)
    sw   s5,  76(sp)
    sw   s6,  80(sp)
    sw   s7,  84(sp)
    sw   s8,  88(sp)
    sw   s9,  92(sp)
    sw   s10, 96(sp)
    sw   s11,100(sp)
    sw   t3, 104(sp)
    sw   t4, 108(sp)
    sw   t5, 112(sp)
    sw   t6, 116(sp)
    csrr t0, mepc
    sw   t0, TRAP_MEPC(sp)
    csrr t0, mstatus
    sw   t0, TRAP_MSTATUS(sp)

    la   t0, task_int_current
    lw   t0, 0(t0)
    beqz t0, 1f
    sw   sp, TASK_SP_OFFSET(t0)
    j    2f
1:
    // ensure that this ecall has not happened before the scheduler has started
    csrr t0, mcause
    li   t1, 11  
    bne  t0, t1, 2f
    la   t0, scheduler_entry_sp
    sw   sp, 0(t0)
2:

    // bool is_synchronous
    csrr a1, mcause
    neg a1, a1
    srli a1, a1, 31

    // cause
    csrr a0, mcause
    andi a0, a0, 0x1F
    call common_c_int_handler

    // if not in the scheduler then skipp the next task getting
    la t0, scheduler_entry_sp
    lw t0, 0(t0)
    beqz t0, 1f

    // find the next task to run
    mv sp, t0
    call scheduler_interrupt_next_task
    mv sp, a0
1:

    lw   t0, TRAP_MEPC(sp)
    csrw mepc, t0
    lw   t0, TRAP_MSTATUS(sp)
    andi t0, t0, -9  /* Clear MIE until mret restores it from MPIE. */
    csrw mstatus, t0
    lw   gp,   0(sp)
    lw   ra,   4(sp)
    lw   tp,   8(sp)
    lw   t0,  12(sp)
    lw   t1,  16(sp)
    lw   t2,  20(sp)
    lw   s0,  24(sp)
    lw   s1,  28(sp)
    lw   a0,  32(sp)
    lw   a1,  36(sp)
    lw   a2,  40(sp)
    lw   a3,  44(sp)
    lw   a4,  48(sp)
    lw   a5,  52(sp)
    lw   a6,  56(sp)
    lw   a7,  60(sp)
    lw   s2,  64(sp)
    lw   s3,  68(sp)
    lw   s4,  72(sp)
    lw   s5,  76(sp)
    lw   s6,  80(sp)
    lw   s7,  84(sp)
    lw   s8,  88(sp)
    lw   s9,  92(sp)
    lw   s10, 96(sp)
    lw   s11,100(sp)
    lw   t3, 104(sp)
    lw   t4, 108(sp)
    lw   t5, 112(sp)
    lw   t6, 116(sp)
    addi sp, sp, TRAP_FRAME_SIZE
    mret



  
.global __bootstrap_task 
.align 4
.section .text
// void __bootstrap_task(void *arg, void (*entry)(void *))
__bootstrap_task:
  
  jalr ra, a1, 0              // Run the task entry function

  jal  ra, task_current_get   // Put the current task handle in a0
  jal  ra, task_cancel        // Cancel the task
  j    task_yield             // Yield 
   

