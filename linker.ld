ENTRY(_start)
SECTIONS {
    . = 0x1000;
    .text : { *(.text*) }
    .rodata : { *(.rodata*) }
    .cmds : {
        __cmds_start = .;
        KEEP(*(.cmds))
        __cmds_end = .;
    }
    .data : { *(.data*) }
    .bss : { *(.bss*) *(COMMON) }
}