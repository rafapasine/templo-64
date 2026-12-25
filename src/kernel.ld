OUTPUT_FORMAT(pei-x86-64)
ENTRY(_start)
SECTIONS
{
  . = 0x100000;
  .text : { KEEP(*(.entry)) *(.text) *(.text.*) *(.rdata) *(.rdata*) *(.rodata*) }
  . = ALIGN(4096);
  .data : { *(.data) *(.data.*) }
  . = ALIGN(4096);
  .bss : { __bss_start = .; *(.bss) *(.bss.*) *(COMMON) . = ALIGN(16); __bss_end = .; }
  /DISCARD/ : { *(.pdata) *(.xdata*) *(.comment) *(.debug*) *(.drectve) *(.idata*) }
}
