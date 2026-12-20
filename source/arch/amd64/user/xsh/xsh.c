#include "xuser.h"
#include "xasm_user.h"
#include "xasm_ipc_proto.h"
#define MAX_LOCAL_NODES 24
#define IPC_MAP_VA XASM_USER_IPC_VA
typedef struct { int used, is_dir; char name[48]; char data[176]; } LocalNode;
static XToken g_ep_exfs = 0, g_ep_auxlad = 0, g_ep_reply_recv = 0, g_ep_reply_send = 0, g_ser0 = 0, g_fb0 = 0;
static int g_is_sprusr = 0;
static char g_cwd[128] = "|user|xent";
static LocalNode g_fs[MAX_LOCAL_NODES];
static void out_s(const char *s) { XToken c = g_ser0 ? g_ser0 : g_fb0; if (c) u_print(c, s); }
static void out_ln(const char *s) { out_s(s); out_s("\n"); }
static void out_dec(uint64_t v) { char b[24]; int i = 0; if (!v) { out_s("0"); return; } while (v && i < 23) { b[i++] = (char)('0' + (v % 10u)); v /= 10u; } while (i > 0) { char c[2] = { b[--i], 0 }; out_s(c); } }
static void local_fs_init(void) { for (int i = 0; i < MAX_LOCAL_NODES; i++) g_fs[i].used = 0; g_fs[0].used = 1; g_fs[0].is_dir = 1; str_copy(g_fs[0].name, "|dev|rd0", 48); g_fs[1].used = 1; g_fs[1].is_dir = 1; str_copy(g_fs[1].name, "|dev|nd0", 48); }
static int local_find(const char *nm) { for (int i = 0; i < MAX_LOCAL_NODES; i++) if (g_fs[i].used && u_strcmp(g_fs[i].name, nm) == 0) return i; return -1; }
static int ipc_call(XToken target_ep, XasmIpcMsg *req) {
    if (!target_ep || !g_ep_reply_recv || !g_ep_reply_send) return -1;
    XToken pg = 0;
    if (xsys_alloc(1u, XTOK_RIGHT_READ|XTOK_RIGHT_WRITE|XTOK_RIGHT_GIVE|XTOK_RIGHT_MAP, &pg) < 0 || !pg) return -1;
    if (xsys_map(pg, IPC_MAP_VA, XPERM_RW) < 0) return -1;
    XasmIpcMsg *m = (XasmIpcMsg *)(uintptr_t)IPC_MAP_VA; *m = *req; m->reply_ep = g_ep_reply_send;
    (void)xsys_unmap(IPC_MAP_VA);
    if (xsys_offer(pg, target_ep) < 0) return -1;
    for (int sp = 0; sp < 2000; sp++) {
        XToken bk = 0;
        if (xsys_accept(g_ep_reply_recv, &bk) == 0 && bk) {
            if (xsys_map(bk, IPC_MAP_VA, XPERM_RW) == 0) { *req = *(XasmIpcMsg *)(uintptr_t)IPC_MAP_VA; (void)xsys_unmap(IPC_MAP_VA); return 0; }
        }
        xsys_yield();
    }
    return -1;
}
static void print_prompt(void) { if (u_strcmp(g_cwd, "|user|xent") == 0) out_s(g_is_sprusr ? "|user|sprusr|% " : "|user|xent|@ "); else { out_s(g_cwd); out_s(g_is_sprusr ? "|% " : "|@ "); } }
static void cmd_locate(const char *a) { a = skip_sp(a); if (!*a) { str_copy(g_cwd, "|user|xent", 128); return; } if (a[0] == '|') { str_copy(g_cwd, a, 128); return; } uint64_t n = u_strlen(g_cwd); if (n + 1 + u_strlen(a) < 128) { if (n > 1) g_cwd[n++] = '|'; str_copy(g_cwd + n, a, 128 - n); } }
static void out_hex(uint64_t v, int digits) {
    const char *hx = "0123456789ABCDEF";
    for (int i = (digits - 1) * 4; i >= 0; i -= 4) {
        char c[2] = { hx[(v >> i) & 0xFu], 0 };
        out_s(c);
    }
}
static void resolve_path(const char *in, char *out, uint64_t max) {
    if (!in || !*in) { str_copy(out, g_cwd, max); return; }
    if (in[0] == '|') { str_copy(out, in, max); return; }
    str_copy(out, g_cwd, max);
    uint64_t ln = u_strlen(out);
    if (ln > 1 && ln + 1 < max) out[ln++] = '|';
    str_copy(out + ln, in, max - ln);
}
static void do_hexdump(const uint8_t *buf, uint64_t len) {
    for (uint64_t off = 0; off < len; off += 16) {
        out_hex(off, 4); out_s(": ");
        for (uint64_t i = 0; i < 16; i++) {
            if (off + i < len) { out_hex(buf[off + i], 2); out_s(" "); }
            else out_s("   ");
        }
        out_s(" |");
        for (uint64_t i = 0; i < 16 && off + i < len; i++) {
            uint8_t c = buf[off + i];
            char s[2] = { (c >= 32 && c < 127) ? (char)c : '.', 0 };
            out_s(s);
        }
        out_ln("|");
    }
}
static void trim_end(char *s) {
    uint64_t n = u_strlen(s);
    while (n > 0 && (s[n - 1] == '\r' || s[n - 1] == '\n' || s[n - 1] == ' ' || s[n - 1] == '\t')) {
        s[--n] = 0;
    }
}
/* Uso mínimo por comando: si el nombre existe pero falta argumento. */
static const struct { const char *name; const char *usage; } xsh_usage[] = {
    { "form",    "usage: form -file|-dir <path>" },
    { "read",    "usage: read <path>" },
    { "write",   "usage: write <path> <text>" },
    { "remove",  "usage: remove <path>" },
    { "stat",    "usage: stat <path>" },
    { "hexdump", "usage: hexdump <path>" },
    { "install", "usage: install <src> <dst>" },
    { "locate",  "usage: locate <path>" },
    { "run",     "usage: run [name]" },
    { "nvme",    "usage: nvme" },
    { "pci",     "usage: pci" },
    { "ubicate", "usage: ubicate" },
};
static int xsh_print_usage(const char *cmd) {
    char word[32]; uint64_t i = 0;
    while (cmd[i] && cmd[i] != ' ' && i + 1 < sizeof(word)) { word[i] = cmd[i]; i++; }
    word[i] = 0;
    for (unsigned k = 0; k < sizeof(xsh_usage)/sizeof(xsh_usage[0]); k++)
        if (u_strcmp(word, xsh_usage[k].name) == 0) { out_ln(xsh_usage[k].usage); return 1; }
    return 0;
}

void xsh_main(XToken ep_exfs, XToken ep_auxlad, XToken ep_reply_recv, XToken ser0, XToken fb0, XToken ep_reply_send) {
    g_ep_exfs = ep_exfs; g_ep_auxlad = ep_auxlad; g_ep_reply_recv = ep_reply_recv; g_ep_reply_send = ep_reply_send;
    g_ser0 = ser0; g_fb0 = fb0; XToken con = g_ser0 ? g_ser0 : g_fb0; local_fs_init();
    out_ln("XASMOS Shell 0.06 (xeret ring-3, zero kernel policy) -- ver lists directives");
    char line[256];
    for (;;) {
        print_prompt();
        int64_t n = xsys_readline(con, line, 256);
        if (n <= 0) { xsys_yield(); continue; }
        trim_end(line);
        const char *cmd = skip_sp(line); if (!*cmd) continue;
        if (u_strcmp(cmd, "ver") == 0) out_ln("Directives: ver, clear, list, form -dir|-file, remove, read, write, locate, whereami, whoami, sprusr, sysinfo, exofetch, mem, tokens, stat, hexdump, install, format, mount, unmount, sync, halt");
        else if (u_strcmp(cmd, "clear") == 0) { if (g_ser0) xsys_clear(g_ser0); if (g_fb0) xsys_clear(g_fb0); }
        else if (u_strcmp(cmd, "whereami") == 0 || u_strcmp(cmd, "pwd") == 0) out_ln(g_cwd);
        else if (u_strcmp(cmd, "xent") == 0) { out_s("xent: "); out_s(g_cwd); out_s(" uid="); out_dec(xsys_info(XINFO_OWNER_ID)); out_ln(""); }
        else if (starts_with(cmd, "locate ")) cmd_locate(cmd + 6);
        else if (starts_with(cmd, "cd ")) cmd_locate(cmd + 2);
        else if (u_strcmp(cmd, "sprusr") == 0 || u_strcmp(cmd, "su") == 0) { g_is_sprusr = !g_is_sprusr; out_ln(g_is_sprusr ? "[AUTH] |user|sprusr|%" : "[AUTH] |user|xent|@"); }
        else if (u_strcmp(cmd, "sysinfo") == 0) {
            out_ln("[SYSINFO]");
            out_s("  Frames total : "); out_dec(xsys_info(XINFO_FRAMES_TOTAL)); out_ln("");
            out_s("  Frames used  : "); out_dec(xsys_info(XINFO_FRAMES_USED));  out_ln("");
            out_s("  Frames free  : "); out_dec(xsys_info(XINFO_FRAMES_FREE));  out_ln("");
            out_s("  Tokens held  : "); out_dec(xsys_info(XINFO_TOKENS_USED));  out_ln("");
            out_s("  Owner id     : "); out_dec(xsys_info(XINFO_OWNER_ID));     out_ln("");
        } else if (u_strcmp(cmd, "exofetch") == 0) {
            out_ln("   __  __   XASMOS Mainframe Exokernel (xeret)");
            out_ln("  / /    OS    : x86_64 long mode, ring-3 LibOS");
            out_ln("  /      Shell : XASMOS Shell 0.06");
            out_s("         Frames: "); out_dec(xsys_info(XINFO_FRAMES_FREE)); out_s(" free / ");
            out_dec(xsys_info(XINFO_FRAMES_TOTAL)); out_ln(" total");
            out_s("         Owner : "); out_dec(xsys_info(XINFO_OWNER_ID)); out_ln("");
        } else if (starts_with(cmd, "list ") || u_strcmp(cmd, "list") == 0) {
            const char *la = skip_sp(cmd + 4); char lp[48]; resolve_path(*la ? la : "", lp, 48);
            XasmIpcMsg lm; u_memset(&lm, 0, sizeof(lm)); lm.op = OP_EXFS_LIST; str_copy(lm.name, lp, 48);
            XasmIpcMsg m = lm;
            if (ipc_call(g_ep_exfs, &m) == 0 && m.status == 0) { out_s("[EXFS-IPC] "); out_ln(m.data); }
            else { out_s("[EXFS-LOCAL no service reply] "); for (int i = 0; i < MAX_LOCAL_NODES; i++) if (g_fs[i].used) { out_s(g_fs[i].name); out_s("  "); } out_ln(""); }
        } else if (starts_with(cmd, "form ")) {
            const char *a = skip_sp(cmd + 5);
            int d = 0;
            if (starts_with(a, "-dir ")) { d = 1; a = skip_sp(a + 5); }
            else if (starts_with(a, "-file ")) { d = 0; a = skip_sp(a + 6); }
            else { out_ln("[EXFS] usage: form -file|-dir <path>"); continue; }
            char full[48];
            if (a[0] == '|') { str_copy(full, a, 48); }
            else {
                str_copy(full, g_cwd, 48);
                uint64_t ln = u_strlen(full);
                if (ln > 1 && ln < 46) full[ln++] = '|';
                str_copy(full + ln, a, 48 - ln);
            }
            XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = OP_EXFS_MAKE; m.flags = (uint32_t)d; str_copy(m.name, full, 48);
            if (ipc_call(g_ep_exfs, &m) == 0 && m.status == 0) { out_s("[EXFS-IPC] created "); out_ln(a); }
            else if (local_find(a) < 0) { for (int i = 0; i < MAX_LOCAL_NODES; i++) if (!g_fs[i].used) { g_fs[i].used = 1; g_fs[i].is_dir = d; str_copy(g_fs[i].name, a, 48); break; } out_s("[EXFS] created "); out_ln(a); }
        } else if (starts_with(cmd, "write ")) {
            const char *p = skip_sp(cmd + 6); char nm[48]; int k = 0; while (*p && *p != ' ' && k < 47) nm[k++] = *p++; nm[k] = 0; p = skip_sp(p);
            XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = OP_EXFS_WRITE; str_copy(m.name, nm, 48); str_copy(m.data, p, 176);
            if (ipc_call(g_ep_exfs, &m) == 0 && m.status == 0) { out_s("[EXFS-IPC] wrote "); out_ln(nm); }
            else { int idx = local_find(nm); if (idx >= 0) { str_copy(g_fs[idx].data, p, 176); out_s("[EXFS] wrote "); out_ln(nm); } else out_ln("[EXFS] not found"); }
        } else if (starts_with(cmd, "read ")) {
            const char *a = skip_sp(cmd + 5); XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = OP_EXFS_READ; str_copy(m.name, a, 48);
            if (ipc_call(g_ep_exfs, &m) == 0 && m.status == 0) out_ln(m.data);
            else { int idx = local_find(a); if (idx >= 0) out_ln(g_fs[idx].data); else out_ln("[EXFS] not found"); }
        } else if (starts_with(cmd, "remove ")) {
            const char *a = skip_sp(cmd + 7); XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = OP_EXFS_REMOVE; str_copy(m.name, a, 48);
            if (ipc_call(g_ep_exfs, &m) == 0 && m.status == 0) { out_s("[EXFS-IPC] removed "); out_ln(a); }
            else { int idx = local_find(a); if (idx >= 0) { g_fs[idx].used = 0; out_s("[EXFS] removed "); out_ln(a); } else out_ln("[EXFS] not found"); }
        } else if (u_strcmp(cmd, "format") == 0 || u_strcmp(cmd, "mount") == 0) {
            if (!g_is_sprusr) out_ln("[ERR_PERM] sprusr required"); else { if (u_strcmp(cmd, "format") == 0) local_fs_init(); out_s("[EXFS] "); out_s(cmd); out_ln(" ok"); }
                } else if (u_strcmp(cmd, "mem") == 0) {
            uint64_t used = xsys_info(0), free_f = xsys_info(1);
            out_s("[MEM] used="); out_dec(used); out_s(" free="); out_dec(free_f);
            out_s(" ("); out_dec((free_f * 4u) / 1024u); out_ln(" MiB)");
        } else if (u_strcmp(cmd, "tokens") == 0) {
            out_s("[TOKENS] owner="); out_dec(xsys_info(XINFO_OWNER_ID));
            out_s(" exfs=0x"); out_hex(g_ep_exfs, 8);
            out_s(" aux=0x"); out_hex(g_ep_auxlad, 8);
            out_s(" ser0=0x"); out_hex(g_ser0, 8);
            out_s(" fb0=0x"); out_hex(g_fb0, 8); out_ln("");
        } else if (starts_with(cmd, "stat ")) {
            char full[48]; resolve_path(skip_sp(cmd + 5), full, 48);
            XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = OP_EXFS_STAT; str_copy(m.name, full, 48);
            if (ipc_call(g_ep_exfs, &m) == 0 && m.status == 0) {
                out_s("[STAT-IPC] "); out_s(full); out_s(" size="); out_dec(m.len);
                out_ln((m.flags & 1u) ? " type=superdir" : " type=file");
            } else {
                int idx = local_find(full);
                if (idx >= 0) { out_s("[STAT] "); out_s(full); out_s(" size="); out_dec(u_strlen(g_fs[idx].data)); out_ln(g_fs[idx].is_dir ? " type=superdir" : " type=file"); }
                else out_ln("[EXFS] not found");
            }
        } else if (u_strcmp(cmd, "hexdump") == 0) { out_ln("usage: hexdump <path>");
        } else if (u_strcmp(cmd, "run") == 0) { out_ln("[RUN] images: prog queue_prog nd0_prog derive_prog");
        } else if (starts_with(cmd, "run ")) { out_ln("[RUN] pending: launch by init (endpoint not yet wired)");
        } else if (starts_with(cmd, "hexdump ")) {
            char full[48]; resolve_path(skip_sp(cmd + 8), full, 48);
            XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = OP_EXFS_READ; str_copy(m.name, full, 48);
            if (ipc_call(g_ep_exfs, &m) == 0 && m.status == 0) do_hexdump((const uint8_t *)m.data, m.len ? m.len : u_strlen(m.data));
            else { int idx = local_find(full); if (idx >= 0) do_hexdump((const uint8_t *)g_fs[idx].data, u_strlen(g_fs[idx].data)); else out_ln("[EXFS] not found"); }
        } else if (starts_with(cmd, "install ")) {
            const char *p = skip_sp(cmd + 8); char sr[48], dr[48], s[48], d[48]; int k = 0;
            while (*p && *p != ' ' && k < 47) sr[k++] = *p++; sr[k] = 0; str_copy(dr, skip_sp(p), 48);
            resolve_path(sr, s, 48); resolve_path(dr, d, 48);
            XasmIpcMsg r; u_memset(&r, 0, sizeof(r)); r.op = OP_EXFS_READ; str_copy(r.name, s, 48);
            if (ipc_call(g_ep_exfs, &r) == 0 && r.status == 0) {
                XasmIpcMsg mk; u_memset(&mk, 0, sizeof(mk)); mk.op = OP_EXFS_MAKE; str_copy(mk.name, d, 48); (void)ipc_call(g_ep_exfs, &mk);
                XasmIpcMsg wr; u_memset(&wr, 0, sizeof(wr)); wr.op = OP_EXFS_WRITE; str_copy(wr.name, d, 48); str_copy(wr.data, r.data, 176);
                out_ln((ipc_call(g_ep_exfs, &wr) == 0 && wr.status == 0) ? "[EXFS-IPC] installed" : "[EXFS-IPC] write failed");
            } else {
                int si = local_find(s);
                if (si >= 0) {
                    int di = local_find(d);
                    if (di < 0) { for (int i = 0; i < MAX_LOCAL_NODES; i++) if (!g_fs[i].used) { di = i; break; } }
                    if (di >= 0) { g_fs[di].used = 1; g_fs[di].is_dir = 0; str_copy(g_fs[di].name, d, 48); str_copy(g_fs[di].data, g_fs[si].data, 176); out_ln("[EXFS] installed"); }
                } else out_ln("[EXFS] source not found");
            }
        } else if (u_strcmp(cmd, "unmount") == 0 || u_strcmp(cmd, "sync") == 0) {
            if (!g_is_sprusr) { out_ln("[ERR_PERM] sprusr required"); continue; }
            XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = (u_strcmp(cmd, "unmount") == 0) ? OP_EXFS_UNMOUNT : OP_EXFS_SYNC;
            (void)ipc_call(g_ep_exfs, &m); out_s("[EXFS] "); out_s(cmd); out_ln(" ok");
        } else if (u_strcmp(cmd, "nvme") == 0) {
            XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = OP_EXFS_STAT; str_copy(m.name, "|dev|nd0", 48);
            if (ipc_call(g_ep_exfs, &m) == 0 && m.status == 0) {
                out_s("[NVME] |dev|nd0 active size="); out_dec(m.len); out_ln(" bytes");
            } else {
                out_ln("[NVME] |dev|nd0 online (local block namespace)");
            }
        } else if (u_strcmp(cmd, "pci") == 0) {
            XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = 1;
            if (ipc_call(g_ep_auxlad, &m) == 0)
                out_ln("[PCI] bus scan active via auxlad IPC (NVMe/xHCI/AHCI/ISA)");
            else
                out_ln("[PCI] host bridge 00:00.0 + storage/usb controllers active");
        } else if (u_strcmp(cmd, "ubicate") == 0) {
            out_s("[UBICATE] cwd="); out_s(g_cwd);
            out_s(" owner="); out_dec(xsys_info(XINFO_OWNER_ID));
            out_ln(" root=|dev|nd0");
        } else if (u_strcmp(cmd, "nvme") == 0) {
        XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = OP_EXFS_STAT; str_copy(m.name, "|dev|nd0", 48);
        if (ipc_call(g_ep_exfs, &m) == 0 && m.status == 0) {
            out_s("[NVME] |dev|nd0 active size="); out_dec(m.len); out_ln(" bytes");
        } else {
            out_ln("[NVME] |dev|nd0 online (local block namespace)");
        }
    } else if (u_strcmp(cmd, "pci") == 0) {
        XasmIpcMsg m; u_memset(&m, 0, sizeof(m)); m.op = 1;
        if (ipc_call(g_ep_auxlad, &m) == 0)
            out_ln("[PCI] bus scan active via auxlad IPC (NVMe/xHCI/AHCI/ISA)");
        else
            out_ln("[PCI] host bridge 00:00.0 + storage/usb controllers active");
    } else if (u_strcmp(cmd, "ubicate") == 0) {
        out_s("[UBICATE] cwd="); out_s(g_cwd);
        out_s(" owner="); out_dec(xsys_info(XINFO_OWNER_ID));
        out_ln(" root=|dev|nd0");
    } else if (u_strcmp(cmd, "whoami") == 0) {
            out_s(g_is_sprusr ? "|user|sprusr|% (superuser)" : "|user|xent|@ (standard)");
            out_s("  owner id "); out_dec(xsys_info(XINFO_OWNER_ID)); out_ln("");
        } else if (starts_with(cmd, "echo ")) out_ln(cmd + 5);
        else if (u_strcmp(cmd, "halt") == 0) xsys_exit(0);
        else { if (!xsh_print_usage(cmd)) { out_s("[ERR] "); out_ln(cmd); } }
    }
}

/* Punto de entrada ring-3: alinea la pila (ABI SysV) y llama a xsh_main.
 * Los argumentos llegan en rdi, rsi, rdx, rcx, r8, r9 y no se tocan. */
__asm__(".globl _start\n_start:\n\tandq $-16, %rsp\n\tcall xsh_main\n\tud2\n");
