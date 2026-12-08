/******************************************************************************
 * XASMOS - contrato de arranque (portable)
 * Path: source/kerncall/include/boot_info.h
 *
 * Lo escribe el cargador (UEFI o BIOS) y lo lee el kernel. El kernel no sabe
 * qué cargador lo ha llamado: solo mira el campo origin para el banner.
 * Los valores de tipo de memoria son los de UEFI para no cambiar el formato
 * de los descriptores que ya funcionan.
 ******************************************************************************/
#ifndef XASMOS_BOOT_INFO_H
#define XASMOS_BOOT_INFO_H

#include "xtypes.h"

#define XBOOT_MAGIC          0x5845524554484E44ULL   /* "XERETHND" */

#define XBOOT_ORIGIN_UEFI    1u
#define XBOOT_ORIGIN_BIOS    2u

/* Tipos de memoria del mapa de arranque. Valores idénticos a UEFI. */
#define XBOOT_MEM_BS_CODE    3u
#define XBOOT_MEM_BS_DATA    4u
#define XBOOT_MEM_CONVENTIONAL 7u

typedef struct {
    UINT32 type;
    UINT32 pad;
    UINT64 phys_start;
    UINT64 virt_start;
    UINT64 pages;          /* páginas de 4 KiB */
    UINT64 attr;
} XBootMemDesc;            /* 40 bytes */

typedef struct {
    UINT64 base;
    UINT32 width;
    UINT32 height;
    UINT32 pixels_per_scanline;
    UINT32 pixel_format;
} XBootFramebuffer;

typedef struct {
    UINT64           magic;
    XBootFramebuffer fb;
    UINT64           mmap_addr;
    UINT64           mmap_size;
    UINT64           mmap_desc_size;
    UINT32           mmap_desc_version;
    UINT32           origin;        /* antes _pad: XBOOT_ORIGIN_* */
    UINT64           phys_end;
    UINT64           image_base;
    UINT64           image_size;
} XeretHandoff;

#endif
