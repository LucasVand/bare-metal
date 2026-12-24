
ENTRY(call_start_cpu0)

MEMORY {
  lp_boot (rw) : ORIGIN = 0x50003AF4, LENGTH = 4
  queue_state (rw) : ORIGIN = 0x50003AF8, LENGTH = 8
  commands (rw) : ORIGIN = 0x4086E290, LENGTH = 896
  shared (rw) : ORIGIN = 0x50003B00, LENGTH = 256
  sram_1 (RX) : ORIGIN = 0x40800000, LENGTH = 0x30000
  sram_2 (RW) : ORIGIN = 0x40830000, LENGTH = 0x4086E290 - 0x40830000
}

SECTIONS {
  /DISCARD/ : { *(.lp_discard) }

  .text : {
    *(.literal .text .literal.* .text.*)
    . = ALIGN(4);
  } > sram_1

  /* Force the location counter to align to the next available spot in sram_2 */
  .rodata : {
    . = ALIGN(4);
    __lp_image_start = .;
    KEEP(*(.rodata.lp_image))
    __lp_image_end = .;
    *(.rodata .rodata.*)
    . = ALIGN(4);
  } > sram_2

  .data : {
    . = ALIGN(4);
    *(.data .data.*)
    *(.sdata .sdata.*)
    . = ALIGN(4);
  } > sram_2

  /* Explicitly position .bss right after .data in sram_2 */
  .bss (NOLOAD) : {
    . = ALIGN(4);
    __vbss_start = .;
    *(.bss .bss.*)
    *(.sbss .sbss.*)
    *(COMMON)
    . = ALIGN(4);
    __vbss_end = .;
  } > sram_2
  __bss_start = __vbss_start; 
  __bss_size = __vbss_end - __vbss_start;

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

  __heap_start = ALIGN(__vbss_end, 16);
  __heap_end = ORIGIN(commands);
  ASSERT(__heap_start < __heap_end, "No RAM left for heap")
}

