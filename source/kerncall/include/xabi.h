#ifndef XASMOS_XABI_H
#define XASMOS_XABI_H
/* ABI compartida kernel <-> usuario. Generada desde capability.h y xproc.h:
 * no se edita a mano. Los programas la incluyen tal cual. */
#define XINFO_FRAMES_FREE 1u
#define XINFO_FRAMES_TOTAL 4u
#define XINFO_FRAMES_USED 0u
#define XINFO_OWNER_ID 3u
#define XINFO_TOKENS_USED 2u
#define XSYS_ACCEPT 17u
#define XSYS_ALLOC 4u
#define XSYS_ALLOC_FROM 14u
#define XSYS_BUDGET_DERIVE 15u
#define XSYS_CLEAR 20u
#define XSYS_DERIVE 13u
#define XSYS_EXIT 1u
#define XSYS_FREE 7u
#define XSYS_INFO 8u
#define XSYS_LOG 2u
#define XSYS_MAP 5u
#define XSYS_OFFER 16u
#define XSYS_QUEUE_CLOSE 12u
#define XSYS_QUEUE_CREATE 10u
#define XSYS_QUEUE_RING 11u
#define XSYS_READLINE 19u
#define XSYS_TABLE_SIZE 32u
#define XSYS_UNMAP 6u
#define XSYS_WRITE 18u
#define XSYS_YIELD 3u
#define XTOK_RIGHT_DMA (1u << 4)
#define XTOK_RIGHT_EXECUTE (1u << 2)
#define XTOK_RIGHT_GIVE (1u << 6)
#define XTOK_RIGHT_MAP (1u << 3)
#define XTOK_RIGHT_READ (1u << 0)
#define XTOK_RIGHT_RECV (1u << 7)
#define XTOK_RIGHT_RELEASE (1u << 5)
#define XTOK_RIGHT_SEND (1u << 8)
#define XTOK_RIGHT_WRITE (1u << 1)
#endif
