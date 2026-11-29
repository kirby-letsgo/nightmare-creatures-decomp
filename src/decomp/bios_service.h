#ifndef NC_DECOMP_BIOS_SERVICE_H
#define NC_DECOMP_BIOS_SERVICE_H

#include "port/recomp.h"

/* The guest selects the BIOS service in the tail jump's delay slot. */
static inline bool bios_service(CPUState *c, u32 table, u32 service) {
    if (c->budget <= 0)
        return false;
    R(10) = table;
    NC_POLL(c, NC_INSN_CYCLES);
    R(9) = service;
    NC_POLL(c, 2 * NC_INSN_CYCLES); /* jr t2 with the service number */
    nc_jump(c, R(10));
    return true;
}

/* The SDK selects the BIOS critical-section syscall in a0. */
static inline bool critical_section_syscall(CPUState *c, u32 selector) {
    if (c->budget <= 0)
        return false;
    R(4) = selector;
    NC_POLL(c, NC_INSN_CYCLES);
    nc_syscall(c);
    NC_POLL(c, NC_INSN_CYCLES);
    NC_POLL(c, 2 * NC_INSN_CYCLES); /* jr ra and its nop */
    return true;
}

#endif
