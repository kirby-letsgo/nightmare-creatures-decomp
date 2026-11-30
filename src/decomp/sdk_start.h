/* The Psy-Q __start of each overlay (CREDITS.EXE 800232F4, PSX.EXE 80025C70, ...): publish the
 * heap bounds, set gp and jump to main. */
#ifndef NC_DECOMP_SDK_START_H
#define NC_DECOMP_SDK_START_H

#include "port/recomp.h"

typedef struct {
    u32 bss_start;               /* first BSS address, loaded and then overwritten */
    u32 memory_size, stack_size; /* configured sizes (_ramsize, _stacksize) */
    u32 heap_start;              /* first byte after BSS */
    u32 heap_size, heap_base;    /* where the heap bounds are published */
    u32 gp, main;
} StartLayout;

static inline u32 start_hi(u32 address) {
    return (address + 0x8000u) & 0xffff0000u;
}

static inline void start_set(CPUState *c, unsigned reg, u32 value) {
    R(reg) = value;
    NC_POLL(c, NC_INSN_CYCLES);
}

/* Exec enters __start with whatever budget is left, possibly none. Every instruction polls as
 * the interpreter does, so this runs at any budget. */
static inline bool sdk_start(CPUState *c, const StartLayout *l) {
    start_set(c, 8, start_hi(l->bss_start));
    start_set(c, 8, l->bss_start);
    start_set(c, 9, start_hi(l->heap_start));
    start_set(c, 9, l->heap_start);
    start_set(c, 8, start_hi(l->memory_size));
    R(8) = MEM_R32(l->memory_size); /* configured memory size */
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, NC_INSN_CYCLES);
    start_set(c, 10, start_hi(l->heap_start));
    start_set(c, 10, l->heap_start);
    start_set(c, 10, R(10) << 3);
    start_set(c, 10, R(10) >> 3);
    start_set(c, 9, start_hi(l->stack_size));
    R(9) = MEM_R32(l->stack_size); /* reserved stack size */
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, NC_INSN_CYCLES);
    start_set(c, 12, 0x80000000);
    start_set(c, 11, R(8) - R(9));
    start_set(c, 11, R(11) - R(10));
    start_set(c, 1, start_hi(l->heap_size));
    MEM_W32(l->heap_size, R(11));
    NC_POLL(c, NC_INSN_CYCLES);
    start_set(c, 10, R(10) | R(12));
    start_set(c, 1, start_hi(l->heap_base));
    MEM_W32(l->heap_base, R(10));
    NC_POLL(c, NC_INSN_CYCLES);
    start_set(c, 28, start_hi(l->gp));
    start_set(c, 28, l->gp);
    NC_POLL(c, 2 * NC_INSN_CYCLES); /* j main and its nop */
    nc_jump(c, l->main);
    return true;
}

#endif
