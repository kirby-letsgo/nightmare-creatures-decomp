#ifndef NC_DECOMP_GTE_PATCH_H
#define NC_DECOMP_GTE_PATCH_H

/* libgte _patch_gte: copy the GTE-aware exception prologue over the start of the BIOS
 * exception handler (the C0 table's handler), with interrupts disabled. PSX.EXE and PSX2.EXE
 * link the same code at their own addresses. */

#include "decomp/guest_ops.h"

typedef struct {
    u32 entry;    /* _patch_gte */
    u32 saved_ra; /* where it keeps its return address */
    u32 code;     /* the prologue it copies, ending at code_end */
    u32 code_end;
    u32 enter_critical, exit_critical, flush_cache;
} GtePatchLayout;

static inline bool gte_patch(CPUState *c, const GtePatchLayout *L) {
    if (c->budget <= 4)
        return false;
    set_reg(c, 1, guest_hi(L->saved_ra));
    MEM_W32(L->saved_ra, R(31));
    NC_POLL(c, NC_INSN_CYCLES);
    R(31) = L->entry + 0x10;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, L->enter_critical); /* EnterCriticalSection */
    set_reg(c, 10, 0xb0);
    R(31) = L->entry + 0x1c;
    R(9) = 0x56;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, R(10)); /* GetC0Table */

    set_reg(c, 10, guest_hi(L->code));
    set_reg(c, 9, guest_hi(L->code_end));
    load_word(c, 2, R(2) + 0x18);
    set_reg(c, 10, L->code);
    set_reg(c, 9, L->code_end);
    bool more;
    do {
        load_word(c, 3, R(10));
        set_reg(c, 10, R(10) + 4);
        set_reg(c, 2, R(2) + 4);
        more = R(10) != R(9);
        MEM_W32(R(2) - 4, R(3));
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } while (more);
    R(31) = L->entry + 0x4c;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, L->flush_cache); /* FlushCache */
    R(31) = L->entry + 0x54;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, L->exit_critical); /* ExitCriticalSection */
    set_reg(c, 31, guest_hi(L->saved_ra));
    load_word(c, 31, L->saved_ra);
    NC_POLL(c, 3 * NC_INSN_CYCLES);
    return true;
}

#endif
