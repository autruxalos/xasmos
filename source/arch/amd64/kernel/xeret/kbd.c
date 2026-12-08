/* XASMOS - PS/2 keyboard driver (i8042, polled, scancode set 1). */
typedef unsigned char  u8;
typedef unsigned short u16;

extern void xk_putchar(char c);          /* fb_console.c */

/* Diagnostic: when 1, every raw status/scancode pair is written to COM1.
 * Set to 0 once the keyboard path is confirmed. */
#define KBD_DEBUG 0

#if KBD_DEBUG
extern void serial_puts(const char *s);
static void kdbg_hex(u8 v) {
    static const char h[] = "0123456789ABCDEF";
    char b[4] = { h[v >> 4], h[v & 15], ' ', '\0' };
    serial_puts(b);
}
#endif

#define KBD_DATA    0x60
#define KBD_STATUS  0x64
#define ST_OUT_FULL 0x01
#define ST_AUX      0x20

#define SC_LCTRL    0x1D
#define SC_LSHIFT   0x2A
#define SC_RSHIFT   0x36
#define SC_CAPS     0x3A
#define SC_TABLE_N  0x3A

static inline u8 inb(u16 port) {
    u8 v;
    __asm__ volatile ("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static const char map_plain[SC_TABLE_N] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,  '\\','z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' '
};

static const char map_shift[SC_TABLE_N] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,  'A','S','D','F','G','H','J','K','L',':','"','~',
    0,  '|','Z','X','C','V','B','N','M','<','>','?', 0, '*', 0, ' '
};

static u8 st_shift, st_caps, st_ctrl;
static u8 st_ext;
static u8 st_skip;

static inline void outb_kbd(u16 port, u8 v) {
    __asm__ volatile ("outb %0, %1" : : "a"(v), "Nd"(port));
}

static void kbd_wait_write(void) {
    for (int i = 0; i < 100000 && (inb(KBD_STATUS) & 0x02); i++) { }
}

static void kbd_wait_read(void) {
    for (int i = 0; i < 100000 && !(inb(KBD_STATUS) & ST_OUT_FULL); i++) { }
}

void xk_init_keyboard(void) {
    /* 8042: deshabilitar puertos, vaciar buffer, habilitar el primero. */
    kbd_wait_write(); outb_kbd(KBD_STATUS, 0xAD);
    kbd_wait_write(); outb_kbd(KBD_STATUS, 0xA7);
    for (int i = 0; i < 32 && (inb(KBD_STATUS) & ST_OUT_FULL); i++) (void)inb(KBD_DATA);
    kbd_wait_write(); outb_kbd(KBD_STATUS, 0x20);
    kbd_wait_read();  u8 cfg = inb(KBD_DATA);
    cfg |= 0x01;                 /* IRQ1 habilitada (no la usamos, no hace daño) */
    cfg &= (u8)~0x10;            /* reloj del puerto 1 habilitado */
    kbd_wait_write(); outb_kbd(KBD_STATUS, 0x60);
    kbd_wait_write(); outb_kbd(KBD_DATA, cfg);
    kbd_wait_write(); outb_kbd(KBD_STATUS, 0xAE);
    kbd_wait_write(); outb_kbd(KBD_DATA, 0xFF);   /* reset del teclado */
    kbd_wait_read();  (void)inb(KBD_DATA);        /* ACK 0xFA */
    kbd_wait_read();  (void)inb(KBD_DATA);        /* BAT 0xAA */
    st_shift = st_caps = st_ctrl = st_ext = st_skip = 0;
}

/* Non-blocking. Returns an ASCII code, or -1 if no key is available. */
int xk_pollkey(void) {
    for (int guard = 0; guard < 64; guard++) {
        u8 status = inb(KBD_STATUS);
        if (!(status & ST_OUT_FULL)) return -1;

        u8 sc = inb(KBD_DATA);
#if KBD_DEBUG
        kdbg_hex(status);
        kdbg_hex(sc);
        serial_puts("\n");
#endif
        if (status & ST_AUX) continue;

        if (st_skip) { st_skip--; continue; }
        if (sc == 0xE1) { st_skip = 5; continue; }
        if (sc == 0xE0) { st_ext = 1; continue; }

        int released = sc & 0x80;
        sc &= 0x7F;

        if (st_ext) {
            st_ext = 0;
            if (sc == SC_LCTRL) st_ctrl = !released;
            continue;
        }

        if (sc == SC_LSHIFT || sc == SC_RSHIFT) { st_shift = !released; continue; }
        if (sc == SC_LCTRL)                     { st_ctrl  = !released; continue; }
        if (sc == SC_CAPS)                      { if (!released) st_caps ^= 1; continue; }
        if (released || sc >= SC_TABLE_N)       continue;

        char plain = map_plain[sc];
        char c;
        if (plain >= 'a' && plain <= 'z') {
            c = (st_shift ^ st_caps) ? map_shift[sc] : plain;
            if (st_ctrl) c = plain & 0x1F;
        } else {
            c = st_shift ? map_shift[sc] : plain;
        }
        if (c != 0) return (unsigned char)c;
    }
    return -1;
}

static int serial_poll_char(void) {
    unsigned char lsr;
    __asm__ volatile ("inb %1, %0" : "=a"(lsr) : "Nd"((unsigned short)0x3FD));
    if (lsr & 1u) {
        unsigned char ch;
        __asm__ volatile ("inb %1, %0" : "=a"(ch) : "Nd"((unsigned short)0x3F8));
        if (ch == '\r') return '\n';
        if (ch == 0x7Fu) return '\b';
        return (int)ch;
    }
    return -1;
}

extern int usb_hid_poll_char(char *ch_out);
int xk_getkey(void) {
    int c;
    char uch = 0;
    for (;;) {
        if ((c = xk_pollkey()) >= 0) return c;
        if ((c = serial_poll_char()) >= 0) return c;
        if (usb_hid_poll_char(&uch)) return (unsigned char)uch;
        __asm__ volatile ("pause");
    }
}

int xk_readline(char *buffer, int max_chars) {
    int idx = 0;
    while (1) {
        int c = xk_getkey();
        if (c == '\r') c = '\n';
        if (c == 127) c = '\b';
        if (c == '\n') {
            buffer[idx] = '\0';
            xk_putchar('\n');
            return idx;
        }
        if (c == '\b') {
            if (idx > 0) {
                idx--;
                xk_putchar('\b');
            }
            continue;
        }
        if (c >= 32 && c <= 126 && idx < max_chars - 1) {
            buffer[idx++] = (char)c;
            xk_putchar((char)c);
        }
    }
}
