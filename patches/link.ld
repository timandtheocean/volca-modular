/* Patch code lives in the unused tail of the app sector (PATCH) and, when
 * link_swarm is included, in the reclaimed factory-test flash inside app.bin
 * (PATCH2/PATCH3/PATCH4 — bootloader remains 100% byte-identical).
 * Patch variables live in unused SRAM above firmware statics (highest stock
 * variable 0x2000E4D8, stack grows down from 0x20010000). The reset handler
 * zeroes all SRAM, so .bss needs no init code. Initialised .data is not
 * supported. */
MEMORY
{
  PATCH   (rx) : ORIGIN = 0x0801E0A0, LENGTH = 0x0801FFF0 - 0x0801E0A0
  PATCH2  (rx) : ORIGIN = 0x08018120, LENGTH = 0x08019340 - 0x08018120
  PATCH3  (rx) : ORIGIN = 0x080193CC, LENGTH = 0x08019B64 - 0x080193CC
  PATCH4  (rx) : ORIGIN = 0x08019B68, LENGTH = 0x0801A1A4 - 0x08019B68
  PATCH5  (rx) : ORIGIN = 0x08017504, LENGTH = 0x080176BC - 0x08017504
  PATCH6  (rx) : ORIGIN = 0x0801A1A4, LENGTH = 0x0801A75C - 0x0801A1A4
  PATCH7  (rx) : ORIGIN = 0x0801BA9C, LENGTH = 0x0801E030 - 0x0801BA9C
  PREVERB (rx) : ORIGIN = 0x08015CF4, LENGTH = 0x080167F4 - 0x08015CF4
  PRAM    (rw) : ORIGIN = 0x2000E800, LENGTH = 0x600
}
SECTIONS
{
  .text_reverb : {
    *(.text.reverb*) *(.rodata.reverb*)
  } > PREVERB
  .text_ext2 : {
    *(.text.ext2*) *(.rodata.ext2*)
    *link_swarm.o(.rodata*)
  } > PATCH3
  .text_ext3 : {
    *(.text.ext3*) *(.rodata.ext3*)
  } > PATCH4
  .text_ext4 : {
    *(.text.ext4*) *(.rodata.ext4*)
  } > PATCH5
  .text_ext5 : {
    *(.text.ext5*) *(.rodata.ext5*)
  } > PATCH6
  .text_ext6 : {
    *(.text.ext6*) *(.rodata.ext6*)
  } > PATCH7
  .text_ext : {
    *(.text.ext.*) *(.text.ext)
    *link_swarm.o(.text*)
  } > PATCH2
  .text : {
    KEEP(*(.text.*)) *(.text) *(.rodata*)
  } > PATCH
  .bss (NOLOAD) : { *(.bss*) *(COMMON) } > PRAM
  .data : { *(.data*) } > PRAM
  /DISCARD/ : { *(.ARM.*) *(.comment) }
}
ASSERT(SIZEOF(.data) == 0, "initialised data not supported in patches")
