; src/boot.asm — Bootloader 16-bit (CHS) -> modo protegido -> chama kernel em 0x00010000

bits 16
org 0x7C00

%ifndef KERNEL_SECTORS
%define KERNEL_SECTORS 40
%endif

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x9000

    ; salva unidade de boot passada pelo BIOS em DL
    mov [boot_drive], dl

    ; mensagem
    mov si, msg_loading
.print_char:
    lodsb
    or  al, al
    jz  .after_msg
    mov ah, 0x0E
    int 0x10
    jmp .print_char
.after_msg:

    ; -------------------------------
    ; Ler kernel via CHS (INT 13h, AH=02h)
    ; Lê a partir do SETOR 2, mesma trilha/cabeça (floppy)
    ; Requer: KERNEL_SECTORS <= 18 (por trilha de 18 setores padrão)
    ; Destino: 0x1000:0 -> 0x00010000
    ; -------------------------------
    mov ax, 0x1000       ; ES = 0x1000
    mov es, ax
    xor bx, bx           ; ES:BX = 0x1000:0

    mov ah, 0x02         ; função "Ler setores"
    mov al, KERNEL_SECTORS
    xor ch, ch           ; trilha 0
    xor dh, dh           ; cabeça 0
    mov cl, 2            ; setor inicial 2 (setor 1 = bootloader)
    mov dl, [boot_drive] ; unidade (0x00=A:)
    int 0x13
    jc  disk_error

    ; -------------------------------
    ; GDT e transição para modo protegido
    ; -------------------------------
    lgdt [gdt_descriptor]

    mov eax, cr0
    or  eax, 1
    mov cr0, eax

    ; salta para 32-bit (selector 0x08)
    jmp 0x08:protected_entry

; ---------------- 32-bit ----------------
bits 32
protected_entry:
    mov ax, 0x10        ; data selector
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax
    mov esp, 0x9FC00

    ; chama kernel em 0x00010000
    mov eax, 0x00010000
    call eax

.hang:
    hlt
    jmp .hang

; ---------------- 16-bit: erros e estruturas ---------------
bits 16
disk_error:
    mov si, msg_disk
.print_disk:
    lodsb
    or  al, al
    jz  $
    mov ah, 0x0E
    int 0x10
    jmp .print_disk

msg_loading db "Booting... loading kernel (CHS) to 0x10000", 13,10,0
msg_disk    db "Disk read error!", 13,10,0

boot_drive db 0

; ---------------- GDT ----------------
; GDT: null, code 0x08, data 0x10
gdt_start:
    dq 0x0000000000000000
    dq 0x00CF9A000000FFFF     ; code: base=0, limit=4GB, RX
    dq 0x00CF92000000FFFF     ; data: base=0, limit=4GB, RW
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

; ---------------- Assinatura do boot ----------------
times 510-($-$$) db 0
dw 0xAA55
