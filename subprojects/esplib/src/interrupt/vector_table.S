
.global __vector_table
.p2align 8
__vector_table:
  .option push
  .option norvc
  j __forward_to_rom_exception 
  j __common_isr
  .option pop


__forward_to_rom_exception:
    la   t6, rom_exception_entry
    lw   t6, 0(t6)
    jr   t6

__common_isr:
    /* 1. Allocate stack space & save caller-saved registers + mepc */
    addi sp, sp, -80  /* 68 bytes of saved state plus alignment padding */
    sw   ra,  0(sp)
    sw   t0,  4(sp)
    sw   t1,  8(sp)
    sw   t2, 12(sp)
    sw   a0, 16(sp)
    sw   a1, 20(sp)
    sw   a2, 24(sp)
    sw   a3, 28(sp)
    sw   a4, 32(sp)
    sw   a5, 36(sp)
    sw   a6, 40(sp)
    sw   a7, 44(sp)
    sw   t3, 48(sp)
    sw   t4, 52(sp)
    sw   t5, 56(sp)
    sw   t6, 60(sp)
    csrr t0, mepc
    sw   t0, 64(sp)

    
    csrr a0, mcause
    andi a0, a0, 0x1F
    /* 3. call common c handler */
    call common_c_int_handler 

    /* 3. Restore mepc & caller-saved registers */
    lw   t0, 64(sp)
    csrw mepc, t0
    lw   ra,  0(sp)
    lw   t0,  4(sp)
    lw   t1,  8(sp)
    lw   t2, 12(sp)
    lw   a0, 16(sp)
    lw   a1, 20(sp)
    lw   a2, 24(sp)
    lw   a3, 28(sp)
    lw   a4, 32(sp)
    lw   a5, 36(sp)
    lw   a6, 40(sp)
    lw   a7, 44(sp)
    lw   t3, 48(sp)
    lw   t4, 52(sp)
    lw   t5, 56(sp)
    lw   t6, 60(sp)
    addi sp, sp, 80

    /* 4. Return from machine-mode interrupt */
    mret



