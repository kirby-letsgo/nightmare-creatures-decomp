/* Helpers for readable game routines (src/decomp/game).
 *
 * A readable routine gives the same results as the original function, not the same steps: it
 * leaves the same memory, return value, callee-saved registers, sp and ra, and charges the same
 * total cycles, but it may poll the scheduler at fewer points and need not leave the scratch
 * registers (at, v1, a0-a3, t0-t9, hi, lo) as the original does. Time is charged per original
 * basic block with COST(address) (tools/block_costs.py measures each block in the disassembly),
 * and the scheduler catches up before every call and on return. tests/psx2_game.c checks each
 * one against the original. */
#ifndef NC_DECOMP_GAME_READABLE_H
#define NC_DECOMP_GAME_READABLE_H

#include "decomp/game/block_costs.h"
#include "port/recomp.h"

static inline void charge(CPUState *c, int cycles) {
    c->budget -= cycles;
}

/* Charge the original basic block that starts at `address` (8 hex digits, no 0x). Tests set
 * nc_cost_hook to see which blocks ran: tests/psx2_game.c requires every block a readable
 * routine charges to be reached. */
extern void (*nc_cost_hook)(u32 address);
#define COST(address) charge_block(c, 0x##address##u, COST_##address)

static inline void charge_block(CPUState *c, u32 address, int cycles) {
    if (nc_cost_hook)
        nc_cost_hook(address);
    charge(c, cycles);
}

/* A block passed to a helper that charges it with charge_at(). */
typedef struct Block {
    u32 address;
    int cycles;
} Block;
#define BLOCK(address) ((Block){0x##address##u, COST_##address})

static inline void charge_at(CPUState *c, Block block) {
    charge_block(c, block.address, block.cycles);
}

/* Deliver whatever came due while cycles were charged (VBlank, CD, interrupts). */
static inline void settle(CPUState *c) {
    if (c->budget <= 0)
        nc_poll(c);
}

/* A host view of guest RAM or the scratchpad. Game structures never live in I/O space. */
_Noreturn void nc_guest_unmapped(u32 address);
static inline void *guest(u32 address) {
    void *p = nc_fast_ptr(address);
    if (p == NULL)
        nc_guest_unmapped(address);
    return p;
}

/* Call a guest function whose jal block was already charged. The argument registers are set
 * as the original sets them; `resume` is the original return address (callees save it). */
static inline u32 call(CPUState *c, u32 target, u32 resume) {
    settle(c);
    R(31) = resume;
    nc_call(c, target);
    return R(2);
}

/* The original's stack frame: callees find stack arguments and save registers in it. */
typedef struct Frame {
    u32 ra;
    u32 size;
} Frame;

static inline Frame enter(CPUState *c, u32 size) {
    R(29) -= size;
    return (Frame){R(31), size};
}

static inline bool leave(CPUState *c, Frame frame) {
    R(29) += frame.size;
    R(31) = frame.ra;
    settle(c);
    return true;
}

/* Signed division as the compiler emits it: `div` in a block that ends in `bnez divisor`, then
 * `break 7` (divisor zero; not fatal), and a check for -1 that reaches `break 6` on overflow.
 * The caller charges the block holding the div; this charges the checks after it. `trap` is
 * the address of the break 7. */
static inline s32 checked_div(CPUState *c, s32 n, s32 d, u32 trap) {
    nc_div(c, (u32)n, (u32)d);
    if (d == 0) {
        nc_break(c, trap, 7);
        charge(c, 1);
    }
    charge(c, 3); /* addiu at,-1; bne divisor,at; lui at,0x8000 */
    if (d == -1) {
        charge(c, 2); /* bne dividend,at; nop */
        if (n == INT32_MIN) {
            nc_break(c, trap + 0x18, 6);
            charge(c, 1);
        }
    }
    return (s32)c->lo;
}

#endif
