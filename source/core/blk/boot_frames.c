/******************************************************************************
 * XASMOS - bloques sobre marcos del asignador (portable)
 * Path: source/core/blk/boot_frames.c
 *
 * Sector -> marco: byte = lba*512, marco = byte/4096, desplazamiento = byte%4096.
 * Deuda declarada: cuando EXFS sea serviceexfs.exb, este adaptador sale del kernel.
 ******************************************************************************/
#include "boot_frames.h"
#include "kmemory.h"

#define BF_FRAME 4096u
#define BF_SECT   512u

static void bf_zero(UINT64 phys) {
    volatile UINT8 *p = (volatile UINT8 *)(UINTN)phys;
    for (UINT32 i = 0; i < BF_FRAME; i++) p[i] = 0;
}

int boot_frames_alloc(BootFrames *bf, UINT64 n) {
    if (!bf || n == 0 || n > BOOT_FRAMES_MAX) return -1;
    for (UINT64 i = 0; i < n; i++) {
        UINT64 p = phys_alloc_frames(1);
        if (p == 0) return -1;
        bf_zero(p);
        bf->frames[i] = p;
    }
    bf->n = n;
    return 0;
}

static int bf_io(BootFrames *bf, UINT64 lba, UINT32 count, UINT8 *b, int wr) {
    for (UINT32 s = 0; s < count; s++) {
        UINT64 byte = (lba + s) * BF_SECT;
        UINT64 idx  = byte / BF_FRAME;
        if (idx >= bf->n) return BLK_E_ARG;
        volatile UINT8 *f = (volatile UINT8 *)(UINTN)(bf->frames[idx] + (byte % BF_FRAME));
        for (UINT32 i = 0; i < BF_SECT; i++) {
            if (wr) f[i] = b[s * BF_SECT + i];
            else    b[s * BF_SECT + i] = f[i];
        }
    }
    return BLK_OK;
}

static int bf_read(void *c, uint64_t lba, uint32_t n, void *buf) {
    return bf_io((BootFrames *)c, lba, n, (UINT8 *)buf, 0);
}
static int bf_write(void *c, uint64_t lba, uint32_t n, const void *buf) {
    return bf_io((BootFrames *)c, lba, n, (UINT8 *)(UINTN)buf, 1);
}
static int bf_flush(void *c) { (void)c; return BLK_OK; }

void boot_frames_device(BootFrames *bf, BlkDev *d, BlkOps *ops) {
    ops->read   = bf_read;
    ops->write  = bf_write;
    ops->flush  = bf_flush;
    ops->submit = 0;              /* síncrono */
    d->ctx = bf;
    d->ops = ops;
    d->sector_size  = BF_SECT;
    d->sector_count = bf->n * (BF_FRAME / BF_SECT);
}
