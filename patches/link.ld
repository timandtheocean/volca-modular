/* Patch code lives in the unused tail of the app sector, patch variables in
 * unused SRAM above the firmware's statics (highest stock variable 0x2000E4D8,
 * stack grows down from 0x20010000). The reset handler zeroes all SRAM, so
 * .bss needs no init code. Initialised .data is not supported. */
MEMORY
{
  PATCH (rx)  : ORIGIN = 0x0801E0A0, LENGTH = 0x0801FFF0 - 0x0801E0A0
  PRAM  (rw)  : ORIGIN = 0x2000E800, LENGTH = 0x400
}
SECTIONS
{
  .text : {
    KEEP(*(.text.*)) *(.text) *(.rodata*)
  } > PATCH
  .bss (NOLOAD) : { *(.bss*) *(COMMON) } > PRAM
  .data : { *(.data*) } > PRAM
  /DISCARD/ : { *(.ARM.*) *(.comment) }
}
ASSERT(SIZEOF(.data) == 0, "initialised data not supported in patches")
