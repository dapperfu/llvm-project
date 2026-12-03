/* Linker script for the e200_image_check.py example; GNU ld and ld.lld both
   read it. Flash and RAM are placeholders: use the device's memory map. */
ENTRY(_start)
MEMORY
{
  flash (rx)  : ORIGIN = 0x00FC0000, LENGTH = 256K
  ram   (rwx) : ORIGIN = 0x40000000, LENGTH = 64K
}
SECTIONS
{
  .rchw : { KEEP(*(.rchw)) } > flash
  .startup : { KEEP(*(.startup)) } > flash
  .text : { *(.text .text.*) } > flash
  .rodata : { *(.rodata .rodata.*) } > flash
  .sdata2 : { *(.sdata2 .sdata2.*) } > flash
  .data : ALIGN(4)
  {
    __data_start = .;
    *(.data .data.*)
    *(.sdata .sdata.*)
    . = ALIGN(4);
    __data_end = .;
  } > ram AT > flash
  __data_load = LOADADDR(.data);
  .bss (NOLOAD) :
  {
    __bss_start = .;
    *(.sbss .sbss.*)
    *(.bss .bss.*)
    *(COMMON)
    . = ALIGN(4);
    __bss_end = .;
  } > ram
  __stack_top = ORIGIN(ram) + LENGTH(ram);
}
