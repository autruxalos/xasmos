/******************************************************************************
 * XASMOS - volumen de arranque como marcos del asignador (contrato)
 * Path: source/kerncall/include/boot_frames.h
 ******************************************************************************/
#ifndef XASMOS_BOOT_FRAMES_H
#define XASMOS_BOOT_FRAMES_H

#include "xtypes.h"
#include "blk.h"

#define BOOT_FRAMES_MAX 16384u   /* 64 MiB en marcos de 4 KiB */

typedef struct {
    UINT64 frames[BOOT_FRAMES_MAX];
    UINT64 n;
} BootFrames;

int  boot_frames_alloc(BootFrames *bf, UINT64 n);
void boot_frames_device(BootFrames *bf, BlkDev *d, BlkOps *ops);

#endif
