[bits 16]
[org 0x7c00]

KERNEL_OFFSET equ 0x1000
MEM_INFO_ADDR equ 0x0500

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    sti

    mov [BOOT_DRIVE], dl

    call detect_memory

    ; Baca 32 sektor kernel dari LBA 1
    mov si, disk_packet
    mov ah, 0x42
    mov dl, [BOOT_DRIVE]
    int 0x13
    jc disk_error

    call switch_to_pm
    jmp $

detect_memory:
    mov dword [MEM_INFO_ADDR], 0
    xor ebx, ebx
    mov di, 0x0510

.e820_loop:
    mov eax, 0xE820
    mov edx, 0x534D4150
    mov ecx, 24
    int 0x15
    jc .e820_done
    cmp eax, 0x534D4150
    jne .e820_done

    cmp dword [di + 16], 1
    jne .e820_next

    mov eax, [di + 8]
    mov edx, [di + 12]
    shrd eax, edx, 10
    add [MEM_INFO_ADDR], eax

.e820_next:
    test ebx, ebx
    jnz .e820_loop

.e820_done:
    ret

disk_error:
    mov ah, 0x0e
    mov al, 'E'
    int 0x10
    jmp $

gdt_start:
    dq 0

gdt_code:
    dw 0xffff, 0
    db 0, 10011010b, 11001111b, 0

gdt_data:
    dw 0xffff, 0
    db 0, 10010010b, 11001111b, 0

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

switch_to_pm:
    cli
    lgdt [gdt_descriptor]

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp CODE_SEG:init_pm

[bits 32]
init_pm:
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    mov ebp, 0x90000
    mov esp, ebp

    call KERNEL_OFFSET
    jmp $

[bits 16]
BOOT_DRIVE:
    db 0

disk_packet:
    db 0x10, 0
    dw 48
    dw KERNEL_OFFSET
    dw 0
    dq 1

times 510-($-$$) db 0
dw 0xaa55