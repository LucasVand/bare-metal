
.global __vector_table
.p2align 8
__vector_table:
  .option push
  .option norvc
  j __forward_to_rom_exception 
  .rept 31
  j __common_isr
  .endr
  .option pop


__forward_to_rom_exception:
    add sp, sp, -16
    sw t4, 0(sp)
    sw t5, 4(sp)
    sw t6, 8(sp)

    // if ecall then do not forward
    csrr t6, mcause
    li t4, 8
    beq t6, t4, __forward_to_rom_exception_skip_ecall
    li t5, 11
    beq t6, t5, __forward_to_rom_exception_skip_ecall
    
    lw t4, 0(sp)
    lw t5, 4(sp)
    add sp, sp, 16

    la   t6, rom_exception_entry
    lw   t6, 0(t6)
    jr   t6

__forward_to_rom_exception_skip_ecall:
    csrr t4, mepc
    addi t4, t4, 4
    csrw mepc, t4

    lw t4, 0(sp)
    lw t5, 4(sp)
    lw t6, 8(sp)
    add sp, sp, 16
    j __common_isr 


