/* rl_internal.h: shared by the runtime's own .c files, not by generated code. */
#ifndef RL_INTERNAL_H
#define RL_INTERNAL_H
#include "relic.h"

typedef struct { const char *name; int arity; rl_code code; } rl_builtin_def;

const rl_builtin_def *rl_host_defs(void);   /* rl_host.c */
const rl_builtin_def *rl_gfx_defs(void);    /* rl_gfx_stub.c or rl_gfx_sdl.c */
void rl_gfx_release(void);                  /* at exit: close the window, free the clipboard */
size_t rl_builtin_count(void);
const rl_builtin_def *rl_builtin_at(size_t i);
void rl_builtins_release(void);

int rl_fail_wrap(rl_ctx *cx, const char *before, const char *mid, size_t mid_len, const char *after);
int rl_arg_num(rl_ctx *cx, rl_value v, const char *what, double *d);
int rl_arg_whole(rl_ctx *cx, rl_value v, const char *what, long long *r);
int rl_arg_str(rl_ctx *cx, rl_value v, const char *what);

/* rl_process.c: host_program and host_run. Same messages as src/builtins/process.cpp. */
int rl_bi_program(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out);
int rl_bi_run(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out);
int rl_bi_udp_bind(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out);
int rl_bi_udp_port(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out);
int rl_bi_udp_close(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out);
int rl_bi_udp_send(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out);
int rl_bi_udp_receive(rl_ctx *cx, rl_fun *self, int argc, const rl_value *a, rl_value *out);
#endif
