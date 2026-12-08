/* kentry.S: entrada del kernel plano en 0x100000. Pone a cero .bss, crea la pila
 * y llama a kernel_main con el handoff (0x3000) en rdi. */
        .section .text.entry, "ax"
        .globl  _kentry
_kentry:
        cli
        movabsq $__bss_start, %rdi
        movabsq $__bss_end, %rcx
        subq    %rdi, %rcx
        xorl    %eax, %eax
        cld
        rep stosb
        movabsq $kstack_top, %rsp
        movl    $0x3000, %ecx
        movw    $0x3F8, %dx
        movb    $0x4B, %al          /* 'K': entrada del kernel */
        outb    %al, %dx
        call    exord_bios_prepare
        movl    $0x3000, %ecx
        call    kernel_main
1:      hlt
        jmp     1b

        .section .bss
        .align  16
kstack:
        .skip   65536
kstack_top:
