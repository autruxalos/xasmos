/* boot.S: sector MBR. Guarda DL (unidad de arranque) en 0x0500 antes de usar
 * cualquier registro, lee la etapa 2 (64 sectores desde LBA 1) en 0x0000:0x8000
 * y salta a ella. Marcas COM1: 'B' entrada, 'R' lectura correcta, 'E' error. */
        .code16
        .section .text
        .globl  _start
_start:
        cli
        xorw    %ax, %ax
        movw    %ax, %ds
        movw    %ax, %es
        movw    %ax, %ss
        movw    $0x7C00, %sp
        movb    %dl, 0x0500
        movb    $'B', %al
        movw    $0x3F8, %dx
        outb    %al, %dx
        movb    0x0500, %dl
        movw    $dap, %si
        movb    $0x42, %ah
        int     $0x13
        jc      fail
        movb    $'R', %al
        movw    $0x3F8, %dx
        outb    %al, %dx
        ljmp    $0x0000, $0x8000
fail:
        movb    $'E', %al
        movw    $0x3F8, %dx
        outb    %al, %dx
1:      hlt
        jmp     1b

dap:    .byte   0x10, 0
        .word   64
        .word   0x8000, 0x0000
        .quad   1

        .org    446
        .fill   64, 1, 0
        .org    510
        .word   0xAA55
