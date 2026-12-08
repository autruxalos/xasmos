#ifndef XASM_XUSER_H
#define XASM_XUSER_H
/* Helpers mínimos de usuario. memcpy y memset vienen de xerlibc (enlazada
 * por make/shell.mk); aquí solo se declaran. */
#include <stdint.h>
#include "xabi.h"
#include "xasm_user.h"

void *memcpy(void *d, const void *s, unsigned long n);
void *memset(void *d, int c, unsigned long n);

#ifndef XPERM_RW
#define XPERM_RW 3u
#endif

static inline void u_memset(void *d, int c, uint64_t n) { memset(d, c, n); }

static inline int u_strcmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}
static inline uint64_t u_strlen(const char *s) { uint64_t n = 0; while (s[n]) n++; return n; }
static inline void str_copy(char *d, const char *s, uint64_t max) {
    uint64_t i = 0;
    if (max == 0) return;
    for (; i + 1 < max && s[i]; i++) d[i] = s[i];
    d[i] = 0;
}
static inline const char *skip_sp(const char *s) { while (*s == ' ') s++; return s; }
static inline int starts_with(const char *s, const char *p) {
    while (*p) { if (*s++ != *p++) return 0; }
    return 1;
}

static inline void u_print(XToken con, const char *s) {
    if (!con) return;
    xsys3(XSYS_WRITE, (uint64_t)(uintptr_t)s, u_strlen(s), (uint64_t)con);
}
static inline int64_t xsys_alloc(uint64_t frames, uint64_t rights, XToken *out) {
    uint64_t tok = 0;
    int64_t rc = xarch_sys3_out1(XSYS_ALLOC, frames, rights, 0, &tok);
    if (out) *out = (XToken)tok;
    return rc;
}
static inline void xsys_yield(void) { xsys3(XSYS_YIELD, 0, 0, 0); }
static inline int64_t xsys_readline(XToken con, char *buf, uint64_t max) {
    return xsys3(XSYS_READLINE, (uint64_t)(uintptr_t)buf, max, (uint64_t)con);
}
static inline int64_t xsys_exit(uint64_t code)   { return xsys3(XSYS_EXIT, code, 0, 0); }
static inline uint64_t xsys_info(uint64_t field) { return (uint64_t)xsys3(XSYS_INFO, field, 0, 0); }
static inline int64_t xsys_clear(uint64_t tok)   { return xsys3(XSYS_CLEAR, tok, 0, 0); }
#endif
