/* bios_real.S: recoge el mapa E820 en 0x5000 y configura VESA VBE LFB en 0x3100 */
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
        movw    $0x4F01, %ax
        movw    $0x0118, %cx        /* 1024x768x24/32bpp estándar VESA */
        movw    $0x3200, %di        /* Buffer temporal ModeInfoBlock en 0x3200 */
        int     $0x10
        cmpw    $0x004F, %ax
        jne     .vbe_fail

        /* Offsets exactos de BiosBootParams en 0x3100 */
        movl    0x3228, %eax        /* PhysBasePtr -> fb_addr (offset 0) */
        movl    %eax, 0x3100
        movl    $0, 0x3104

        movzwl  0x3212, %eax        /* XResolution -> fb_width (offset 8) */
        movl    %eax, 0x3108

        movzwl  0x3214, %eax        /* YResolution -> fb_height (offset 12) */
        movl    %eax, 0x310C

        movzwl  0x3210, %eax        /* BytesPerScanLine -> fb_pitch (offset 16) */
        movl    %eax, 0x3110

        movb    0x3219, %al         /* BitsPerPixel -> fb_bpp (offset 20) */
        movb    %al, 0x3114

        /* Activar modo VBE 0x0118 + bit 14 (0x4000 = Linear Framebuffer) */
        movw    $0x4F02, %ax
        movw    $0x4118, %bx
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
