MEMORY
{
  RAM_CODE (rwx) : ORIGIN = 0x20000760, LENGTH = 0x00000840
  STACK    (rwx) : ORIGIN = 0x20000fa0, LENGTH = 0x00000060
}
ENTRY(Reset_Handler)
SECTIONS
{
  .text : {
    KEEP(*(.text.Reset_Handler)) *(.text*) *(.rodata*)
    . = ALIGN(4);
  } > RAM_CODE
  .data : {
    __data_start__ = .; *(.data*) . = ALIGN(4); __data_end__ = .;
  } > RAM_CODE
  __data_load__ = LOADADDR(.data);
  .bss (NOLOAD) : {
    __bss_start__ = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_end__ = .;
  } > RAM_CODE
  .stack (NOLOAD) : { __stack_top__ = ORIGIN(STACK) + LENGTH(STACK); } > STACK
  /DISCARD/ : { *(.comment*) *(.note*) *(.ARM.exidx*) *(.ARM.extab*) }
  ASSERT(__bss_end__ <= ORIGIN(RAM_CODE) + LENGTH(RAM_CODE), "payload exceeds safe window")
}
