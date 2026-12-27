
ENTRY(call_start_cpu0)

MEMORY {
  lp_ram (rw) : ORIGIN = 0x50000000, LENGTH = 16K
  hp_ram (rwx) : ORIGIN = 0x40800000, LENGTH = 512K
}

SECTIONS {
  /DISCARD/ : { *(.lp_discard) }

  /* LP links first, so anchor the shared inbox at the HP SRAM base. */
  .hp_commands ORIGIN(hp_ram) (NOLOAD) : {
    KEEP(*(.hp_commands))
  } > hp_ram
  ASSERT(SIZEOF(.hp_commands) == __lp_commands_size, "HP and LP inbox sizes differ")

  .hp_shared __lp_hp_shared_start (NOLOAD) : {
    . = ALIGN(4);
    KEEP(*(.hp_shared .hp_shared.*))
    . = ALIGN(4);
  } > hp_ram
  ASSERT(SIZEOF(.hp_shared) == __lp_hp_shared_size,
         "HP and LP shared HP RAM sizes differ")

  .text : {
    *(.literal .text .literal.* .text.*)
    . = ALIGN(4);
  } > hp_ram

  .rodata : {
    . = ALIGN(4);
    __lp_image_start = .;
    KEEP(*(.rodata.lp_image))
    __lp_image_end = .;
    *(.rodata .rodata.*)
    . = ALIGN(4);
  } > hp_ram

  .data : {
    . = ALIGN(4);
    *(.data .data.*)
    *(.sdata .sdata.*)
    . = ALIGN(4);
  } > hp_ram

  /* Explicitly position .bss right after .data in hp_ram */
  .bss (NOLOAD) : {
    . = ALIGN(4);
    __vbss_start = .;
    *(.bss .bss.*)
    *(.sbss .sbss.*)
    *(COMMON)
    . = ALIGN(4);
    __vbss_end = .;
  } > hp_ram
  __bss_start = __vbss_start; 
  __bss_size = __vbss_end - __vbss_start;

  /* The embedded LP object supplies the addresses from the final LP link. */
  .queue_state (__lp_stop_request + 4) (NOLOAD) : {
    KEEP(*(.queue_state))
    KEEP(*(.hp_control))
    KEEP(*(.wake_lock))
  } > lp_ram

  .lp_shared __lp_shared_start (NOLOAD) : {
    KEEP(*(.lp_shared .lp_shared.*))
    . = ALIGN(4);
  } > lp_ram
  ASSERT(SIZEOF(.lp_shared) == __lp_shared_end - __lp_shared_start,
         "HP and LP shared data sizes differ")

  __heap_start = ALIGN(__vbss_end, 16);
  /* Direct ROM boot: keep the C6 ROM globals above SOC_ROM_STACK_START.
   * Reuse its 8 KiB stack for startup and the scheduler. */
  __hp_ram_end = ORIGIN(hp_ram) + LENGTH(hp_ram);
  __hp_stack_top = 0x4087E610;
  __hp_stack_bottom = __hp_stack_top - 8K;
  __heap_end = __hp_stack_bottom;
  ASSERT(ADDR(.data) + SIZEOF(.data) <= __hp_stack_bottom, "Image overlaps ROM stack")
  ASSERT(__heap_start + 16 <= __heap_end, "No RAM left for heap")
}

