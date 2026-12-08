ENTRY(_kentry)
SECTIONS {
    . = 0x100000;
    .text : { KEEP(*(.text.entry)) *(.text*) *(.rodata*) }
    .data : { *(.data*) }
    .bss (NOLOAD) : {
        __bss_start = .;
        *(.bss*) *(COMMON)
        . = ALIGN(16);
        __bss_end = .;
    }
    . = ALIGN(4096);
    _end = .;
    /DISCARD/ : { *(.note*) *(.comment*) *(.eh_frame*) }
}
