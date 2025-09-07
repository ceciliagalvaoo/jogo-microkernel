; src/isr.asm
; Montagem: nasm -f elf32 -o build/isr.o src/isr.asm

[bits 32]
global irq1_stub
extern keyboard_isr

irq1_stub:
    pusha
    call keyboard_isr
    popa
    ; EOI para o PIC master
    mov al, 0x20
    out 0x20, al
    iretd
