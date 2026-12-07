ENTRY(stage2_main)
SECTIONS {
    . = 0x8000;
    .text : { *(.text.entry) *(.text*) *(.rodata*) *(.data*) }
    /DISCARD/ : { *(.bss*) *(COMMON) *(.eh_frame*) *(.note*) *(.comment*) }
}
