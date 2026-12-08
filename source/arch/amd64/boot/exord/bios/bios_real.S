/* bios_real.S: E820 en 0x5000 + búsqueda de modo VESA VBE de 32bpp reales */
        .code16
        .globl  collect_e820
collect_e820:
        xorw    %ax, %ax
        movw    %ax, %es
        xorl    %ebx, %ebx
        xorw    %si, %si
        movw    $0x5004, %di
1:      movl    $0x0000E820, %eax
        movl    $0x534D4150, %edx
        movl    $24, %ecx
        int     $0x15
        jc      2f
        cmpl    $0x534D4150, %eax
        jne     2f
        movl    $20, -4(%di)
        addw    $24, %di
        incw    %si
        testl   %ebx, %ebx
        jz      2f
        cmpw    $64, %si
        jb      1b
2:      movw    %si, 0x4F00
        ret

        .globl  setup_vesa_vbe
setup_vesa_vbe:
        xorw    %ax, %ax
        movw    %ax, %es

        /* Probar primero modo 0x0144 (1024x768x32bpp en Bochs/QEMU VBE) */
        movw    $0x0144, %cx
        call    .try_vbe_mode
        jnc     .vbe_ok

        /* Fallback: modo 0x0118 (verificando si entrega 32bpp o 24bpp) */
        movw    $0x0118, %cx
        call    .try_vbe_mode
        jnc     .vbe_ok
        jmp     .vbe_fail

.try_vbe_mode:
        pushw   %cx
        movw    $0x4F01, %ax
        movw    $0x3200, %di
        int     $0x10
        popw    %cx
        cmpw    $0x004F, %ax
        jne     .mode_err

        /* Verificar que tenga Linear Framebuffer (bit 7 de ModeAttributes en 0x3200) */
        testb   $0x80, 0x3200
        jz      .mode_err

        /* Verificar que BitsPerPixel (0x3219) sea exactamente 32 */
        cmpb    $32, 0x3219
        jne     .mode_err

        clc
        ret
.mode_err:
        stc
        ret

.vbe_ok:
        /* Guardar el número de modo válido en BX con bit LFB (0x4000) */
        movw    %cx, %bx
        orw     $0x4000, %bx

        /* Llenar BiosBootParams en 0x3100 */
        movl    0x3228, %eax        /* PhysBasePtr -> fb_addr */
        movl    %eax, 0x3100
        movl    $0, 0x3104

        movzwl  0x3212, %eax        /* XResolution -> fb_width */
        movl    %eax, 0x3108

        movzwl  0x3214, %eax        /* YResolution -> fb_height */
        movl    %eax, 0x310C

        movzwl  0x3210, %eax        /* BytesPerScanLine -> fb_pitch */
        movl    %eax, 0x3110

        movb    0x3219, %al         /* BitsPerPixel -> fb_bpp */
        movb    %al, 0x3114

        /* Activar el modo gráfico VBE */
        movw    $0x4F02, %ax
        int     $0x10
        ret

.vbe_fail:
        xorl    %eax, %eax
        movl    %eax, 0x3100
        movl    %eax, 0x3104
        movl    %eax, 0x3108
        movl    %eax, 0x310C
        movl    %eax, 0x3110
        movb    %al, 0x3114
        ret
