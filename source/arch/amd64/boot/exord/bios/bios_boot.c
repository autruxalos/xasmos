/* bios_boot.c: arma el XeretHandoff en 0x3000 a partir del mapa E820 y VESA VBE */
#include <stdint.h>
#include "bios_handoff.h"

#define HANDOFF_ADDR  0x3000u
#define PARAMS_ADDR   0x3100u
#define MB_COUNT_ADDR 0x4F00u
#define MB_MMAP_ADDR  0x5000u
#define EFI_OUT_ADDR  0x6000u
#define EFI_OUT_CAP   0x2000u

#define RESERVED_BASE 0x3000ull

extern char _end[];

void exord_bios_prepare(void) {
    BiosBootParams *bp = (BiosBootParams *)(uintptr_t)PARAMS_ADDR;
    uint64_t end = (uint64_t)(uintptr_t)_end;
    uint32_t n = *(volatile uint32_t *)(uintptr_t)MB_COUNT_ADDR;

    /* Asegurar que image_size cubra desde RESERVED_BASE hasta el final de .bss (incluyendo rd0) */
    if (end <= RESERVED_BASE) {
        end = 0x05000000ull; /* Fallback seguro de 80 MiB si __bss_end no es lineal */
    }
    bp->image_base = RESERVED_BASE;
    bp->image_size = (end - RESERVED_BASE + 0xFFFull) & ~0xFFFull;

    int rc = exord_bios_build_handoff(MULTIBOOT_BOOTLOADER_MAGIC,
                                      (const uint8_t *)(uintptr_t)MB_MMAP_ADDR, n * 24u,
                                      bp,
                                      (uint8_t *)(uintptr_t)EFI_OUT_ADDR, EFI_OUT_CAP,
                                      (XeretHandoff *)(uintptr_t)HANDOFF_ADDR);
    if (rc != 0) {
        for (;;) __asm__ volatile("cli; hlt");
    }
}
