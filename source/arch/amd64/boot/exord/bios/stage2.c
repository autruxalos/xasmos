/* stage2.c: etapa 2 en modo real. Activa A20, lee el kernel por bloques (INT 13h
 * 42h), lo copia a 1 MiB (INT 15h 87h), construye tablas identidad de 1 GiB y
 * entra en modo protegido y largo con enter_pm() (trampoline.S). */
__asm__(".code16gcc");
#include <stdint.h>

#define DRIVE_ADDR  0x0500u
#define BOUNCE      0x30000u
#define HANDOFF     0x3000u
#define PML4        0x20000u
#define KERN_DEST   0x100000u
#define KERN_LBA    65u

#ifndef KERN_BYTES
#error "KERN_BYTES lo pasa el Makefile"
#endif

struct dap  { uint8_t size, zero; uint16_t count, off, seg; uint32_t lo, hi; } __attribute__((packed));
struct gdte { uint16_t lim0, base0; uint8_t base1, acc, gran, base2; } __attribute__((packed));
struct mgdt { struct gdte e[8]; } __attribute__((packed));

extern void enter_pm(void);

static inline void outb16(uint16_t p, uint8_t v) { __asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(p)); }
static inline uint8_t inb16(uint16_t p) { uint8_t v; __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(p)); return v; }

static void ser_init(void) {
    outb16(0x3F9, 0x00); outb16(0x3FB, 0x80); outb16(0x3F8, 0x01); outb16(0x3F9, 0x00);
    outb16(0x3FB, 0x03); outb16(0x3FC, 0x03);
}
static void putc16(char c) { while (!(inb16(0x3FD) & 0x20)) {} outb16(0x3F8, (uint8_t)c); }
static void ser_puts(const char *s) { while (*s) { if (*s == '\n') putc16('\r'); putc16(*s++); } }
static void halt(void) { for (;;) __asm__ volatile("cli; hlt"); }
static void fail(const char *m) { ser_puts(m); halt(); }

static void a20(void) { outb16(0x92, inb16(0x92) | 2); }

static void clear_handoff(void) {
    volatile uint8_t *h = (volatile uint8_t *)HANDOFF;
    for (uint32_t i = 0; i < 0x1000; i++) h[i] = 0;
}

/* PML4[0] -> PDPT (0x21000); PDPT[0] -> PD (0x22000); PD: 512 páginas de 2 MiB. */
static void build_tables(void) {
    volatile uint32_t *t = (volatile uint32_t *)PML4;
    for (uint32_t i = 0; i < 3 * 1024; i++) t[i] = 0;
    t[0]    = 0x21000u | 3u;
    t[1024] = 0x22000u | 3u;
    for (uint32_t i = 0; i < 512; i++) {
        t[2048 + 2 * i]     = (i << 21) | 0x83u;
        t[2048 + 2 * i + 1] = 0;
    }
}

/* INT 13h AH=42h. Lee 'n' sectores desde 'lba' al búfer BOUNCE. */
static int disk_read(uint32_t lba, uint16_t n) {
    struct dap d;
    uint16_t ok;
    uint8_t drive = *(volatile uint8_t *)DRIVE_ADDR;
    d.size = 16; d.zero = 0; d.count = n; d.off = 0; d.seg = 0x3000;
    d.lo = lba;  d.hi = 0;
    __asm__ volatile("int $0x13\n\tsetnc %%al\n\tmovzbw %%al, %%ax"
        : "=a"(ok)
        : "0"((uint16_t)0x4200), "d"((uint16_t)drive), "S"(&d)
        : "ebx", "ecx", "edi", "memory", "cc");
    return ok ? 0 : -1;
}

static void gdt_set(struct gdte *d, uint32_t base, uint8_t acc) {
    d->lim0 = 0xFFFF; d->base0 = base & 0xFFFF; d->base1 = (base >> 16) & 0xFF;
    d->acc = acc; d->gran = 0; d->base2 = (base >> 24) & 0xFF;
}

/* INT 15h AH=87h: copia 'words' palabras de src a dst (físicos). ES debe valer 0. */
static int copy_high(uint32_t src, uint32_t dst, uint16_t words) {
    struct mgdt g;
    uint8_t *p = (uint8_t *)&g;
    uint16_t i, ok;
    for (i = 0; i < sizeof g; i++) p[i] = 0;
    gdt_set(&g.e[1], (uint32_t)&g, 0x93);   /* GDT */
    gdt_set(&g.e[2], src, 0x93);            /* origen */
    gdt_set(&g.e[3], dst, 0x93);            /* destino */
    gdt_set(&g.e[4], 0, 0x9B);              /* CS del BIOS */
    gdt_set(&g.e[5], 0, 0x93);              /* SS del BIOS */
    __asm__ volatile("int $0x15\n\tsetnc %%al\n\tmovzbw %%al, %%ax"
        : "=a"(ok), "+c"(words)
        : "0"((uint16_t)0x8700), "S"(&g)
        : "ebx", "edx", "edi", "memory", "cc");
    return ok ? 0 : -1;
}

static void puthex32(uint32_t v) {
    for (int sh = 28; sh >= 0; sh -= 4) {
        uint8_t d = (v >> sh) & 0xF;
        putc16(d < 10 ? '0' + d : 'A' + d - 10);
    }
}

static void dump_tables(void) {
    volatile uint32_t *t = (volatile uint32_t *)PML4;
    ser_puts("PML4 "); puthex32(t[0]);    ser_puts("\n");
    ser_puts("PDPT "); puthex32(t[1024]); ser_puts("\n");
    ser_puts("PD0 ");  puthex32(t[2048]); ser_puts("\n");
}

void __attribute__((section(".text.entry"), noreturn)) stage2_main(void) {
    outb16(0x3F8, 'S');
    uint32_t done = 0, lba = KERN_LBA;

    ser_init();
    ser_puts("S2\n");
    a20();

    build_tables();

    while (done < KERN_BYTES) {
        uint32_t left = KERN_BYTES - done;
        uint32_t secs = (left + 511) / 512;
        uint16_t n = (secs > 8) ? 8 : (uint16_t)secs;
        if (disk_read(lba, n) != 0) fail("DISK\n");
        if (copy_high(BOUNCE, KERN_DEST + done, (uint16_t)(n * 256)) != 0) fail("MEM\n");
        done += (uint32_t)n * 512u;
        lba  += n;
    }

extern void collect_e820(void);
/* ... dentro de stage2_main, antes de enter_pm() ... */
collect_e820();
extern void setup_vesa_vbe(void);
setup_vesa_vbe();
extern void setup_vesa_vbe(void);
setup_vesa_vbe();
extern void setup_vesa_vbe(void);
setup_vesa_vbe();
ser_puts("E\n");   /* marca: mapa recogido */

    dump_tables();
    ser_puts("LM\n");
    enter_pm();
    halt();
}
