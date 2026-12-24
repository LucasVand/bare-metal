OUTPUT_ARCH(riscv)
ENTRY(lp_start)

MEMORY {
  vectors (rx) : ORIGIN = 0x50000000, LENGTH = 0x80
  lp_iram (rx) : ORIGIN = 0x50000080, LENGTH = 8K - 0x80
  lp_dram (rw) : ORIGIN = 0x50002000, LENGTH = 8K - 1K - 256 - 12
  lp_boot (rw) : ORIGIN = 0x50003AF4, LENGTH = 4
  queue_state (rw) : ORIGIN = 0x50003AF8, LENGTH = 8
  commands (rw) : ORIGIN = 0x4086E290, LENGTH = 896
  shared  (rw) : ORIGIN = 0x50003B00, LENGTH = 256
  stack   (rw) : ORIGIN = 0x50003C00, LENGTH = 1K
}

SECTIONS {
  /* Supply at least one instruction in .section .lp_vectors,"ax" so
   * objcopy preserves the base address even with no interrupts enabled. */
  .lp_vectors ORIGIN(vectors) : {
    __lp_image_start = .;
    KEEP(*(.lp_vectors .lp_vectors.*))
  } > vectors
  ASSERT(SIZEOF(.lp_vectors) > 0, "Missing LP vector code at image base")

  .text ORIGIN(lp_iram) : {
    KEEP(*(.lp_entry))
    *(.text .text.* .gnu.linkonce.t.*)
    . = ALIGN(4);
  } > lp_iram
  ASSERT(lp_start == ORIGIN(lp_iram), "Place lp_start first in .lp_entry")

  /* HP can reference these functions even if LP code never calls them. */
  .lp_exports : {
    KEEP(*(.lp_exports))
  } > lp_iram

  .rodata : {
    *(.rodata .rodata.* .gnu.linkonce.r.*)
    . = ALIGN(4);
  } > lp_dram

  .data : {
    __data_start = .;
    *(.data .data.* .gnu.linkonce.d.*)
    . = ALIGN(4);
    __global_pointer$ = . + 0x800;
    *(.srodata .srodata.* .sdata .sdata.*)
    . = ALIGN(4);
    __data_end = .;
  } > lp_dram

  .bss (NOLOAD) : {
    __bss_start = .;
    *(.sbss .sbss.* .scommon)
    *(.bss .bss.* COMMON)
    . = ALIGN(4);
    __bss_end = .;
  } > lp_dram
  __bss_size = __bss_end - __bss_start;

  /* The same heap.c is linked independently into each image. */
  __heap_start = ALIGN(__bss_end, 16);
  __heap_end = ORIGIN(lp_dram) + LENGTH(lp_dram);
  ASSERT(__heap_start + 16 <= __heap_end, "No room for LP heap")

  .hp_commands ORIGIN(commands) (NOLOAD) : {
    KEEP(*(.hp_commands))
  } > commands

  /* Use one shared struct with the same layout on both CPUs. */
  __lp_boot_status = ORIGIN(lp_boot);
  .queue_state ORIGIN(queue_state) (NOLOAD) : {
    KEEP(*(.queue_state))
  } > queue_state

  .lp_shared ORIGIN(shared) (NOLOAD) : {
    __lp_shared_start = .;
    KEEP(*(.lp_shared .lp_shared.*))
    . = ALIGN(4);
    __lp_shared_end = .;
  } > shared

  __lp_stack_bottom = ORIGIN(stack);
  __lp_stack_top = ORIGIN(stack) + LENGTH(stack);

  /DISCARD/ : { *(.eh_frame .eh_frame.* .comment) }
}
