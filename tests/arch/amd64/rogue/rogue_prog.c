/* rogue_prog.c: prueba de veracidad. Intenta cuatro acciones sin autoridad.
 * El código de salida es el número de acciones que el kernel ACEPTÓ.
 * Un exokernel correcto devuelve 0. */
#include "xuser.h"

#define FORGED_TOKEN 0xDEADBEEFull
#define RING_VA      0x0000008000050000ull

void rogue_main(void) {
    int accepted = 0;

    /* 1. Escribir en una consola que no posee */
    if (xsys3(XSYS_WRITE, (uint64_t)(uintptr_t)"x", 1, FORGED_TOKEN) >= 0) accepted++;

    /* 2. Mapear con un token falso */
    if (xsys_map(FORGED_TOKEN, RING_VA, XPERM_RW) >= 0) accepted++;

    /* 3. Pedir marcos sin presupuesto */
    XToken t = 0;
    if (xsys_alloc(1, XTOK_RIGHT_READ, &t) >= 0 && t != 0) accepted++;

    /* 4. Leer de una consola falsa */
    char buf[8];
    if (xsys_readline(FORGED_TOKEN, buf, sizeof buf) >= 0) accepted++;

    xsys_exit((uint64_t)accepted);
}

__asm__(".globl _start\n_start:\n\tandq $-16, %rsp\n\tcall rogue_main\n\tud2\n");
