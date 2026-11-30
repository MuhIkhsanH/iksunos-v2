[bits 32]
global idt_setup_and_load
global irq0_handler
global isr_default
extern timer_handler

section .text

; GDT bersih di dalam kernel (tidak bergantung pada memori boot sector 0x7c00)
align 8
gdt_start:
    dq 0x0000000000000000       ; 0x00: Null descriptor
    dq 0x00CF9A000000FFFF       ; 0x08: Code 32-bit (base=0, limit=4GB, RX)
    dq 0x00CF92000000FFFF       ; 0x10: Data 32-bit (base=0, limit=4GB, RW)
gdt_end:

gdtp:
    dw gdt_end - gdt_start - 1
    dd gdt_start

idtp:
    dw (256 * 8) - 1
    dd 0x00000500               ; Alamat tetap IDT (0x0500 - 0x0CFF)

idt_setup_and_load:
    ; 1. Muat ulang GDT bersih & refresh semua segment register
    lgdt [gdtp]
    jmp 0x08:.reload_cs
.reload_cs:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; 2. Isi 256 gate di 0x00000500 dengan isr_default
    mov edi, 0x00000500
    mov ecx, 256
    mov eax, isr_default
    mov edx, eax
    shr edx, 16
.fill_loop:
    mov word [edi], ax          ; base_low
    mov word [edi + 2], 0x0008  ; selector CS = 0x08
    mov byte [edi + 4], 0x00    ; zero
    mov byte [edi + 5], 0x8E    ; P=1, DPL=0, 32-bit Interrupt Gate
    mov word [edi + 6], dx      ; base_high
    add edi, 8
    loop .fill_loop

    ; 3. Pasang IRQ0 (vektor 32 = 0x0500 + 256 = 0x0600) ke irq0_handler
    mov edi, 0x00000600
    mov eax, irq0_handler
    mov edx, eax
    shr edx, 16
    mov word [edi], ax
    mov word [edi + 2], 0x0008
    mov byte [edi + 4], 0x00
    mov byte [edi + 5], 0x8E
    mov word [edi + 6], dx

    ; 4. Load IDT
    lidt [idtp]
    ret

irq0_handler:
    pusha
    cld
    call timer_handler
    popa
    iret

isr_default:
    cli
.hang:
    hlt
    jmp .hang