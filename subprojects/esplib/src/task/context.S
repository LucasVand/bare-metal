
#define CTX_FRAME_SIZE 128
#define CTX_REG(offset) (4 + (offset))(sp)
#define CTX_ENTRY 120
#define CTX_ARG 124

.global __context_switch
.align 4
.section .text
// void __context_switch(void **old_sp, void **new_sp)
__context_switch:
  // The register block starts four bytes into the aligned frame, matching
  // the initial frame built by task_stack_setup().
  addi sp, sp, -CTX_FRAME_SIZE

  sw x1, CTX_REG(0)
  sw x4, CTX_REG(4)
  sw x5, CTX_REG(8)
  sw x6, CTX_REG(12)
  sw x7, CTX_REG(16)
  sw x8, CTX_REG(20)
  sw x9, CTX_REG(24)
  sw x10, CTX_REG(28)
  sw x11, CTX_REG(32)
  sw x12, CTX_REG(36)
  sw x13, CTX_REG(40)
  sw x14, CTX_REG(44)
  sw x15, CTX_REG(48)
  sw x16, CTX_REG(52)
  sw x17, CTX_REG(56)
  sw x18, CTX_REG(60)
  sw x19, CTX_REG(64)
  sw x20, CTX_REG(68)
  sw x21, CTX_REG(72)
  sw x22, CTX_REG(76)
  sw x23, CTX_REG(80)
  sw x24, CTX_REG(84)
  sw x25, CTX_REG(88)
  sw x26, CTX_REG(92)
  sw x27, CTX_REG(96)
  sw x28, CTX_REG(100)
  sw x29, CTX_REG(104)
  sw x30, CTX_REG(108)
  sw x31, CTX_REG(112)
  
  sw sp, 0(a0)
  lw t0, 0(a1)
  // A new task's pointer refers to its first saved register. A suspended
  // task's pointer refers to the aligned frame base.
  andi sp, t0, -16
  andi t0, t0, 15

  lw x1, CTX_REG(0)
  lw x4, CTX_REG(4)
  lw x6, CTX_REG(12)
  lw x7, CTX_REG(16)
  lw x8, CTX_REG(20)
  lw x9, CTX_REG(24)
  lw x10, CTX_REG(28)
  lw x11, CTX_REG(32)
  lw x12, CTX_REG(36)
  lw x13, CTX_REG(40)
  lw x14, CTX_REG(44)
  lw x15, CTX_REG(48)
  lw x16, CTX_REG(52)
  lw x17, CTX_REG(56)
  lw x18, CTX_REG(60)
  lw x19, CTX_REG(64)
  lw x20, CTX_REG(68)
  lw x21, CTX_REG(72)
  lw x22, CTX_REG(76)
  lw x23, CTX_REG(80)
  lw x24, CTX_REG(84)
  lw x25, CTX_REG(88)
  lw x26, CTX_REG(92)
  lw x27, CTX_REG(96)
  lw x28, CTX_REG(100)
  lw x29, CTX_REG(104)
  lw x30, CTX_REG(108)
  lw x31, CTX_REG(112)

  bnez t0, .Lbootstrap_frame
  lw t0, CTX_REG(8)
  addi sp, sp, CTX_FRAME_SIZE
  jr ra

.Lbootstrap_frame:
  // Keep the entry point and argument on the stack until bootstrap reads them.
  lw t0, CTX_REG(8)
  jr ra
  
.global __bootstrap_task 
.align 4
.section .text
// void __bootstrap_task()
__bootstrap_task:
  lw t0, CTX_ENTRY(sp)
  lw a0, CTX_ARG(sp)

  addi sp, sp, CTX_FRAME_SIZE
  // jump unto the task
  jalr ra, t0, 0
  
  // set the current status to cancelled
  li a0, 0
  jal ra, task_current_status_set

  // yield the task
  j task_yield
   

