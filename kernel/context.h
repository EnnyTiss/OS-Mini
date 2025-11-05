#ifndef CONTEXT_H
#define CONTEXT_H
#include <stdint.h>

typedef struct {
    uint32_t ebx;
    uint32_t esp;
    uint32_t ebp;
    uint32_t esi;
    uint32_t edi;
} context_t;

extern void ctx_sw(context_t *old_ctx, context_t *new_ctx);
#endif
