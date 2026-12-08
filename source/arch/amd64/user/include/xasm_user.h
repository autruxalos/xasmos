#ifndef XASM_USER_H
#define XASM_USER_H
/* Interfaz de usuario: la ABI viene de xabi.h (kernel). Aquí solo hay
 * wrappers de syscall y el formato del buzón de servicios. */
#include <stdint.h>
#include "xabi.h"
#include "syscall_abi.h"

typedef uint64_t XToken;
#define XTOKEN_INVALID ((XToken)0)
#define SVC_MAGIC 0x5841534Du

typedef struct {
    uint32_t magic, target, status;
    int32_t  rc;
    XToken   cap0, cap1;
    char     cmd[32], arg[160], out[256];
} XasmServiceMailbox;

static inline int64_t xsys3(uint64_t nr, uint64_t a0, uint64_t a1, uint64_t a2) {
    return xarch_sys3(nr, a0, a1, a2);
}
static inline int64_t xsys_map(XToken tok, uint64_t virt, uint64_t perms) {
    return xsys3(XSYS_MAP, tok, virt, perms);
}
static inline int64_t xsys_unmap(uint64_t virt) {
    return xsys3(XSYS_UNMAP, virt, 0, 0);
}
static inline int64_t xsys_offer(XToken tok, XToken ep_send) {
    return xsys3(XSYS_OFFER, tok, ep_send, 0);
}
static inline int64_t xsys_accept(XToken ep_recv, XToken *tok_out) {
    return xarch_sys3_out1(XSYS_ACCEPT, ep_recv, 0, 0, (uint64_t *)tok_out);
}
#endif
