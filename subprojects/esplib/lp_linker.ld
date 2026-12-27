OUTPUT_ARCH(riscv)
ENTRY(lp_start)

MEMORY {
  vectors (rx) : ORIGIN = 0x50000000, LENGTH = 0x80
  lp_ram (rwx) : ORIGIN = 0x50000080, LENGTH = 16K - 0x80
  commands (rw) : ORIGIN = 0x40800000, LENGTH = 512K
}

SECTIONS {
  /* Supply at least one instruction in .section .lp_vectors,"ax" so
   * objcopy preserves the base address even with no interrupts enabled. */
  .lp_vectors ORIGIN(vectors) : {
    __lp_image_start = .;
    KEEP(*(.lp_vectors .lp_vectors.*))
  } > vectors
  ASSERT(SIZEOF(.lp_vectors) > 0, "Missing LP vector code at image base")

  .text ORIGIN(lp_ram) : {
    KEEP(*(.lp_entry))
    *(.text .text.* .gnu.linkonce.t.*)
    . = ALIGN(4);
  } > lp_ram
  ASSERT(lp_start == ORIGIN(lp_ram), "Place lp_start first in .lp_entry")

  /* HP can reference these functions even if LP code never calls them. */
  .lp_exports : {
    KEEP(*(.lp_exports))
  } > lp_ram

  .rodata : {
    *(.rodata .rodata.* .gnu.linkonce.r.*)
    . = ALIGN(4);
  } > lp_ram

  .data : {
    __data_start = .;
    *(.data .data.* .gnu.linkonce.d.*)
    . = ALIGN(4);
    __global_pointer$ = . + 0x800;
    *(.srodata .srodata.* .sdata .sdata.*)
    . = ALIGN(4);
    __data_end = .;
  } > lp_ram

  .bss (NOLOAD) : {
    __bss_start = .;
    *(.sbss .sbss.* .scommon)
    *(.bss .bss.* COMMON)
    . = ALIGN(4);
    __bss_end = .;
  } > lp_ram
  __bss_size = __bss_end - __bss_start;

  /* Retained words follow BSS, outside the copied image and BSS clear. */
  .lp_boot (NOLOAD) : {
    __lp_sleep_request = .;
    . += 4;
    __lp_stop_request = .;
    . += 4;
    __lp_boot_ack = .;
    . += 4;
  } > lp_ram

  .queue_state (NOLOAD) : {
    KEEP(*(.queue_state))
    KEEP(*(.hp_control))
    KEEP(*(.wake_lock))
  } > lp_ram

  .lp_shared (NOLOAD) : {
    __lp_shared_start = .;
    KEEP(*(.lp_shared .lp_shared.*))
    . = ALIGN(4);
    __lp_shared_end = .;
  } > lp_ram

  /* First-fit allocates upward. The scheduler stack descends from RAM end.
   * Keep its minimum space out of the allocator's backing store. */
  __lp_stack_top = ORIGIN(lp_ram) + LENGTH(lp_ram);
  __lp_stack_bottom = __lp_stack_top - 1K;
  __heap_start = ALIGN(__lp_shared_end, 16);
  __heap_end = __lp_stack_bottom;
  ASSERT(__heap_start + 16 <= __heap_end, "LP statics leave no room for heap and stack")

  .hp_commands ORIGIN(commands) (NOLOAD) : {
    KEEP(*(.hp_commands))
  } > commands
  __lp_commands_size = SIZEOF(.hp_commands);

  .hp_shared (NOLOAD) : {
    . = ALIGN(4);
    __lp_hp_shared_start = .;
    KEEP(*(.hp_shared .hp_shared.*))
    . = ALIGN(4);
    __lp_hp_shared_end = .;
  } > commands
  __lp_hp_shared_size = SIZEOF(.hp_shared);

  /DISCARD/ : { *(.eh_frame .eh_frame.* .comment) }
}
