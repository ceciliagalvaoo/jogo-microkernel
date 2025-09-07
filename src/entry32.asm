; src/entry32.asm — primeiro código da .text em 32-bit
[bits 32]
global _start
extern kernel_main

_start:
    ; aqui já estamos em modo protegido, com segmentos flat
    call kernel_main
.hang:
    cli
    hlt
    jmp .hang
