/******************************************************************************
 * XASMOS - xeret entry point under UEFI (GOP framebuffer + memory handoff)
 * Path: source|arch|amd64|kernel|xeret|main.c
 ******************************************************************************/
#include "xtypes.h"
#include "boot_info.h"
#include "kmemory.h"
#include "capability.h"
#include "paging.h"
#include "xproc.h"
#include "lapic.h"
#include "diag.h"

extern void fb_console_init(XBootFramebuffer *fb);
extern void xk_println(const char *str);
extern void xk_print(const char *str);
extern void xk_init_keyboard(void);
extern void exit_main_executor(void);
extern void serial_puts(const char *s);

/* Mirrors a hex value onto the framebuffer console, not just serial --
 * diag.h's serial_hex only writes to COM1, and these numbers matter even
 * without a serial cable attached. */
static void fb_hex(UINT64 v) {
    static const char digits[] = "0123456789ABCDEF";
    char buf[19];
    buf[0] = '0'; buf[1] = 'x';
    for (int i = 0; i < 16; i++) buf[2 + i] = digits[(v >> (60 - 4 * i)) & 0xF];
    buf[18] = '\0';
    xk_print(buf);
}

void kernel_main(XeretHandoff *hand) {
    fb_console_init(&hand->fb);
    diag_init();
    xk_init_keyboard();

    xk_println("XASMOS MAINFRAME EXOKERNEL -- xeret");
    if (hand->origin == XBOOT_ORIGIN_BIOS) {
        xk_println(hand->fb.base ? "Legacy BIOS handoff accepted (VESA)."
                                 : "Legacy BIOS handoff accepted (serial console).");
    } else {
        xk_println("Boot Services exited. Handoff accepted. (UEFI/GOP)");
    }

    if (hand->magic != XBOOT_MAGIC) {
        xk_println("EXBADBOOT: handoff magic mismatch. Halting.");
        serial_puts("EXBADBOOT: handoff magic mismatch\n");
        for (;;) { __asm__ volatile ("cli; hlt"); }
    }

    if (phys_init_from_handoff(hand) != 0) {
        xk_println("EXBADBOOT: physical memory init failed. Halting.");
        serial_puts("EXBADBOOT: phys_init_from_handoff failed\n");
        for (;;) { __asm__ volatile ("cli; hlt"); }
    }
    xtok_init();

    /* Replace the firmware's page tables. Framebuffer and MMIO are mapped
     * explicitly; a failure here leaves no safe state, so halt visibly. */
    UINT64 fb_bytes = (UINT64)hand->fb.pixels_per_scanline * 4ULL * hand->fb.height;
    if (xpt_init_identity(hand->phys_end, hand->fb.base, fb_bytes) != 0) {
        xk_println("EXBADBOOT: page table install failed. Halting.");
        serial_puts("EXBADBOOT: xpt_init_identity failed\n");
        for (;;) { __asm__ volatile ("cli; hlt"); }
    }

    /* GDT with ring-3 segments + TSS, IDT reload, syscall gate, #DF on its own stack. */
    xproc_init();

    /* CPU time as a resource: PIC masked, LAPIC timer calibrated. Optional:
     * without it programs simply run until they exit, yield or fault. */
    if (lapic_timer_init() == 0) {
        xk_print("timer: LAPIC ticks/ms="); fb_hex(lapic_ticks_per_ms());
        xk_println(lapic_x2apic() ? " (x2APIC)" : " (xAPIC)");
    } else {
        xk_println("timer: unavailable, no preemption");
    }

    xk_print("prot:");
    if (xpt_protections() & XPROT_NX)   xk_print(" NX");
    if (xpt_protections() & XPROT_WP)   xk_print(" WP");
    if (xpt_protections() & XPROT_SMEP) xk_print(" SMEP");
    xk_println("");

    xk_print("fb "); fb_hex(hand->fb.width); xk_print("x"); fb_hex(hand->fb.height);
    xk_print(" phys_end="); fb_hex(hand->phys_end); xk_println("");

    xk_print("frames free="); fb_hex(phys_free_count());
    xk_print("/"); fb_hex(phys_total_count()); xk_println("");

    exit_main_executor();

    for (;;) { __asm__ volatile ("hlt"); }
}
