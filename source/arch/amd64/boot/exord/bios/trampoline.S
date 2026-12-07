/* trampoline.S: real -> protegido -> largo -> _kentry (0x100000).
 * COM1: P = modo protegido, L = modo largo, X + vector = excepción.
 * La IDT se carga en modo largo, donde sus puertas de 16 bytes son válidas. */
        .code16
        .globl  enter_pm
enter_pm:
        cli
        xorw    %ax, %ax
        movw    %ax, %ds
        data32 lgdt gdt_ptr
        movl    %cr0, %eax
        orl     $1, %eax
        movl    %eax, %cr0
        data32 ljmp $0x08, $pm32

        .code32
pm32:
        movw    $0x10, %ax
        movw    %ax, %ds
        movw    %ax, %es
        movw    %ax, %ss
        movl    $0x7C00, %esp

        /* PML4 en 0x20000 y PDPT en 0x21000, escritas aquí, justo antes de CR3 */
        movl    $0x20000, %edi
        movl    $0x00021003, (%edi)
        movl    $0, 4(%edi)
        movl    $0x21000, %edi
        movl    $0x00022003, (%edi)
        movl    $0, 4(%edi)
        /* comprobación: PML4[0] debe valer 0x21003, si no, 'N' */
        movl    0x20000, %eax
        cmpl    $0x00021003, %eax
        movw    $0x3F8, %dx
        movb    $0x59, %al
        je      4f
        movb    $0x4E, %al
4:      outb    %al, %dx
        /* PD en 0x22000: 512 entradas de 2 MiB, identidad sobre 1 GiB */
        movl    $0x22000, %edi
        movl    $0x83, %eax
        movl    $512, %ecx
1:      movl    %eax, (%edi)
        movl    $0, 4(%edi)
        addl    $8, %edi
        addl    $0x200000, %eax
        loop    1b

        movw    $0x3F8, %dx
        movb    $0x50, %al          /* 'P' */
        outb    %al, %dx

        /* PDPT[3] -> PD en 0x23000: identidad de 0xC0000000 a 0xFFFFFFFF (LFB) */
        movl    $0x21018, %edi
        movl    $0x00023003, (%edi)
        movl    $0, 4(%edi)
        movl    $0x23000, %edi
        movl    $0xC0000083, %eax
        movl    $512, %ecx
5:      movl    %eax, (%edi)
        movl    $0, 4(%edi)
        addl    $8, %edi
        addl    $0x200000, %eax
        loop    5b
        movl    $0x20000, %eax
        movl    %eax, %cr3
        movl    %cr4, %eax
        orl     $0x20, %eax         /* PAE */
        movl    %eax, %cr4
        movl    $0xC0000080, %ecx   /* IA32_EFER */
        rdmsr
        orl     $0x900, %eax        /* LME + NXE */
        wrmsr
        movl    %cr0, %eax
        orl     $0x80000000, %eax   /* PG */
        movl    %eax, %cr0
        ljmpl   $0x18, $lm64

        .code64
lm64:
        lidt    idt_ptr64(%rip)
        movw    $0x10, %ax
        movw    %ax, %ds
        movw    %ax, %es
        movw    %ax, %ss
        movw    $0x3F8, %dx
        movb    $0x4C, %al          /* 'L' */
        outb    %al, %dx
        movl    $0x100000, %eax
        jmp     *%rax

/* Manejadores de excepción, en 64 bits. Entran con el vector en EAX. */
isr_common:
        movl    %eax, %ebx
        movw    $0x3F8, %dx
        movb    $0x58, %al          /* 'X' */
        outb    %al, %dx
        leaq    hextab(%rip), %rsi
        movl    %ebx, %eax
        shrl    $4, %eax
        movb    (%rsi,%rax), %al
        outb    %al, %dx
        movl    %ebx, %eax
        andl    $0xF, %eax
        movb    (%rsi,%rax), %al
        outb    %al, %dx
2:      hlt
        jmp     2b

hextab:
        .ascii  "0123456789ABCDEF"

.macro ISRSTUB n
isr\n:
        movl    $\n, %eax
        jmp     isr_common
.endm
.irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
ISRSTUB \n
.endr

        .align  8
idt:
.irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
        .short  isr\n       /* offset 0..15 */
        .short  0x18        /* selector: código de 64 bits */
        .byte   0           /* IST */
        .byte   0x8E        /* puerta de interrupción, presente */
        .short  0           /* offset 16..31 */
        .long   0           /* offset 32..63 */
        .long   0           /* reservado */
.endr
idt_end:

idt_ptr64:
        .word   idt_end - idt - 1   /* límite */
        .long   idt                 /* base, parte baja (la IDT está < 4 GiB) */
        .long   0                   /* base, parte alta */

        .align  8
gdt:
        .quad   0x0000000000000000
        .quad   0x00CF9A000000FFFF  /* 0x08: código 32 bits */
        .quad   0x00CF92000000FFFF  /* 0x10: datos */
        .quad   0x00AF9A000000FFFF  /* 0x18: código 64 bits */
gdt_end:
gdt_ptr:
        .word   gdt_end - gdt - 1
        .long   gdt
