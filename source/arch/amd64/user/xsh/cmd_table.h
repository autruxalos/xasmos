/* source/user/xsh/cmd_table.h
 * Tabla única de directivos. El despacho y el banner de `ver` salen de aquí. */
#ifndef XSH_CMD_TABLE_H
#define XSH_CMD_TABLE_H

typedef int (*XshFn)(int argc, char **argv);

typedef struct {
    const char *name;
    const char *alias;   /* 0 si no tiene */
    XshFn       fn;
    const char *usage;   /* para `ver` */
} XshCmd;

extern const XshCmd xsh_cmds[];
extern const unsigned xsh_ncmds;

#endif

