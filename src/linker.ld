ENTRY(_start)

SECTIONS
{
  . = 0x00010000;

  .text : {
    /* garante que _start venha primeiro no binário */
    KEEP(*(.text._start))  /* se usássemos uma seção dedicada */
    *(.text*)              /* inclui todo o resto (.text de entry32, kernel, isr, etc.) */
  }
  .rodata : { *(.rodata*) }
  .data   : { *(.data*) }
  .bss    : { *(.bss*) *(COMMON) }
}
