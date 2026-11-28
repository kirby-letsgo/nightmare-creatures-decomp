#include "decomp/guest_ops.h"
#include "decomp/psx2_game.h"

/* PSX2.EXE game routines written by worker G4, instruction for instruction like
 * src/decomp/psx2_game.c: every register a routine writes is left as the original leaves it
 * and every instruction is charged where the interpreter charges it. These are long, branchy
 * routines, so they keep the original's control flow as one label per branch target
 * (L_<address>) rather than structured loops; a branch evaluates its condition, performs its
 * delay slot directly and then retires the pair. */

enum {
    ZERO,
    AT,
    V0,
    V1,
    A0,
    A1,
    A2,
    A3,
    T0,
    T1,
    T2,
    T3,
    T4,
    T5,
    T6,
    T7,
    S0,
    S1,
    S2,
    S3,
    S4,
    S5,
    S6,
    S7,
    T8,
    T9,
    GP = 28,
    SP = 29,
    FP = 30,
    RA = 31
};

static u32 sra(u32 value, unsigned shift) {
    return (u32)((s32)value >> shift);
}

/* --- level set-up ------------------------------------------------------------------------ */

/* Set up the level from the loaded level data at a0 (its sections at fixed offsets, 0x10b70,
 * 0x13f70, 0x14040, 0x14088 and on) for a1: grids, actors, sounds and the camera, calling the
 * set-up routines in the game's order. */
bool nc_psx2_80064F28(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x100);
    set_reg(c, V0, 0x10000);
    set_reg(c, V0, R(V0) | 0xb70);
    set_reg(c, V0, R(A0) + R(V0));
    store_word(c, R(SP) + 0x18, R(A1));
    set_reg(c, A1, 0x10000);
    set_reg(c, A1, R(A1) | 0x4040);
    set_reg(c, V1, 0x10000);
    set_reg(c, V1, R(V1) | 0x4088);
    store_word(c, R(SP) + 0x40, R(V0));
    set_reg(c, V0, 0x10000);
    set_reg(c, V0, R(V0) | 0x3f70);
    store_word(c, R(SP) + 0xf8, R(FP));
    set_reg(c, FP, R(A0) + R(V0));
    set_reg(c, T6, 0x10000);
    store_word(c, R(SP) + 0x90, R(T6));
    load_word(c, T6, R(SP) + 0x18);
    set_reg(c, T7, 0x10000);
    store_word(c, R(SP) + 0x88, R(T7));
    load_word(c, T7, R(SP) + 0x18);
    set_reg(c, A1, R(A0) + R(A1));
    store_word(c, R(SP) + 0xfc, R(RA));
    store_word(c, R(SP) + 0xf4, R(S7));
    store_word(c, R(SP) + 0xf0, R(S6));
    store_word(c, R(SP) + 0xec, R(S5));
    store_word(c, R(SP) + 0xe8, R(S4));
    store_word(c, R(SP) + 0xe4, R(S3));
    store_word(c, R(SP) + 0xe0, R(S2));
    store_word(c, R(SP) + 0xdc, R(S1));
    store_word(c, R(SP) + 0xd8, R(S0));
    store_word(c, R(SP) + 0xa0, 0);
    store_word(c, R(SP) + 0x98, 0);
    store_word(c, R(SP) + 0x28, 0);
    store_word(c, R(SP) + 0x20, 0);
    load_word(c, T6, R(T6));
    set_reg(c, A0, R(A0) + R(V1));
    store_word(c, R(SP) + 0x50, R(A1));
    store_word(c, R(SP) + 0x58, R(A0));
    store_word(c, R(SP) + 0x70, R(T6));
    load_signed_half(c, T7, R(T7) + 0x4);
    set_reg(c, T6, 0x80090000);
    load_word(c, T6, R(T6) - 0xf4c);
    store_word(c, R(SP) + 0x68, R(T7));
    {
        const bool taken = (s32)R(T7) <= 0;
        MEM_W32(R(SP) + 0x48, R(T6));
        if (guest_branch(c, taken))
            goto L_80065890;
    }
    load_word(c, T7, R(SP) + 0x70);
    set_reg(c, T5, 0x80);
    set_reg(c, S4, R(T7) + 0x14);
L_80064FE8:
    set_reg(c, V1, 0x2000000);
    load_word(c, V0, R(S4) - 0x10);
    set_reg(c, V1, R(V1) | 0x20);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_80065868;
    }
    load_word(c, T6, R(SP) + 0x70);
    load_half(c, S6, R(S4) - 0xa);
    load_half(c, T7, R(S4) - 0xc);
    load_word(c, T4, R(T6));
    MEM_W32(R(SP) + 0x30, R(T7));
    guest_branch(c, true);
    goto L_8006501C;
L_80065018:
    set_reg(c, A1, R(A1) + 0x1);
L_8006501C:
    load_byte(c, V0, R(T4));
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(T4) = R(T4) + 0x1;
        if (guest_branch(c, taken))
            goto L_80065018;
    }
    load_word(c, T6, R(SP) + 0x30);
    set_reg(c, S6, R(S6) - R(A1));
    set_reg(c, T6, R(T6) - 0x1);
    {
        const bool taken = R(A1) == 0;
        MEM_W32(R(SP) + 0x30, R(T6));
        if (guest_branch(c, taken))
            goto L_80065098;
    }
    load_word(c, T7, R(SP) + 0x88);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S6) < (s32)R(T7));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(S6);
        if (guest_branch(c, taken))
            goto L_80065058;
    }
    load_word(c, V1, R(SP) + 0x88);
L_80065058:
    guest_nop(c);
    store_word(c, R(SP) + 0x88, R(V1));
    load_word(c, V1, R(SP) + 0x30);
    load_word(c, T6, R(SP) + 0x90);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(T6));
    if (guest_branch(c, R(V0) != 0))
        goto L_8006507C;
    load_word(c, V1, R(SP) + 0x90);
L_8006507C:
    load_word(c, T7, R(SP) + 0x30);
    load_word(c, T6, R(SP) + 0xa0);
    set_reg(c, A0, R(T7) + 0x13);
    set_reg(c, V0, (s32)R(T6) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x90, R(V1));
        if (guest_branch(c, taken))
            goto L_80065098;
    }
    store_word(c, R(SP) + 0xa0, R(A0));
L_80065098:
    load_word(c, T7, R(SP) + 0x70);
    guest_nop(c);
    load_word(c, T4, R(T7));
    guest_nop(c);
    load_byte(c, S7, R(T4));
    guest_nop(c);
    {
        const bool taken = R(S7) == 0;
        R(T4) = R(T4) + 0x1;
        if (guest_branch(c, taken))
            goto L_8006512C;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, T6, 0x20000000);
    set_reg(c, A0, R(V0) & R(T6));
L_800650CC:
    set_reg(c, V0, R(S7) - 0x20);
    store_byte(c, R(SP) + 0x10, R(V0));
    load_byte(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, V0, R(AT) + 0x6720);
    set_reg(c, V1, R(S6) + 0x2);
    set_reg(c, V0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(S6) = R(V1) + R(V0);
        if (guest_branch(c, taken))
            goto L_8006511C;
    }
    load_byte(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, V0, R(AT) + 0x6720);
    guest_nop(c);
    set_reg(c, S6, R(S6) + R(V0));
L_8006511C:
    load_byte(c, S7, R(T4));
    guest_nop(c);
    {
        const bool taken = R(S7) != 0;
        R(T4) = R(T4) + 0x1;
        if (guest_branch(c, taken))
            goto L_800650CC;
    }
L_8006512C:
    if (guest_branch(c, R(A1) == 0))
        goto L_8006514C;
    load_word(c, T7, R(SP) + 0x98);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T7) < (s32)R(S6));
    if (guest_branch(c, R(V0) == 0))
        goto L_8006514C;
    store_word(c, R(SP) + 0x98, R(S6));
L_8006514C:
    load_word(c, T6, R(SP) + 0x70);
    load_half(c, S6, R(S4) - 0xa);
    load_word(c, V1, R(S4) - 0x10);
    load_half(c, T7, R(S4) - 0xc);
    load_word(c, T4, R(T6));
    set_reg(c, V0, R(V1) & 0x1);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x30, R(T7));
        if (guest_branch(c, taken))
            goto L_80065190;
    }
    set_reg(c, T6, 0x1);
    set_reg(c, S6, R(S6) - R(A1));
    set_reg(c, T7, R(T7) - 0x1);
    store_word(c, R(SP) + 0x30, R(T7));
    set_reg(c, T7, 0x40);
    set_reg(c, T3, 0x90);
    store_word(c, R(SP) + 0x78, R(T6));
    MEM_W32(R(SP) + 0x80, R(T7));
    guest_branch(c, true);
    goto L_800651C0;
L_80065190:
    set_reg(c, T6, 0x20000000);
    set_reg(c, V0, R(V1) & R(T6));
    {
        const bool taken = R(V0) == 0;
        R(T7) = 0x40;
        if (guest_branch(c, taken))
            goto L_800651B0;
    }
    set_reg(c, T3, 0x90);
    store_word(c, R(SP) + 0x78, 0);
    MEM_W32(R(SP) + 0x80, R(T7));
    guest_branch(c, true);
    goto L_800651C0;
L_800651B0:
    set_reg(c, T6, 0x50);
    set_reg(c, T3, 0x50);
    store_word(c, R(SP) + 0x80, R(T6));
    store_word(c, R(SP) + 0x78, 0);
L_800651C0:
    load_word(c, V0, R(S4) - 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) == 0))
        goto L_800651E0;
    set_reg(c, T7, 0x10);
    store_word(c, R(SP) + 0x80, R(T7));
    set_reg(c, T3, 0x25);
L_800651E0:
    load_half(c, V0, R(S4));
    guest_nop(c);
    store_word(c, R(S4), R(V0));
    load_byte(c, S7, R(T4));
    set_reg(c, T4, R(T4) + 0x1);
    {
        const bool taken = R(S7) == 0;
        MEM_W32(R(SP) + 0x60, R(V0));
        if (guest_branch(c, taken))
            goto L_80065820;
    }
    load_word(c, T6, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, S2, R(T6) + 0x7);
L_80065208:
    set_reg(c, V0, R(S7) - 0x20);
    store_byte(c, R(SP) + 0x10, R(V0));
    load_byte(c, V0, R(SP) + 0x10);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(T7) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_800657D8;
    }
    load_byte(c, V1, R(SP) + 0x10);
    load_byte(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, S5, R(AT) + 0x6720);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, R(V1) & 0xff);
    store_word(c, R(SP) + 0x38, R(S5));
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V1));
    load_byte(c, T2, R(AT) + 0x678c);
    set_reg(c, V0, R(V0) & R(T7));
    {
        const bool taken = R(V0) == 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_8006526C;
    }
    set_reg(c, S5, R(S5) << 1);
L_8006526C:
    load_byte(c, V0, R(SP) + 0x10);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_800652C8;
    }
    set_reg(c, A1, R(T2) & 0xff);
    set_reg(c, V1, R(A0) & 0xff);
L_80065284:
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V1));
    load_byte(c, V0, R(AT) + 0x678c);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(A1)))
        goto L_800652B0;
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V1));
    load_byte(c, V0, R(AT) + 0x6720);
    guest_nop(c);
    set_reg(c, S3, R(S3) + R(V0));
L_800652B0:
    set_reg(c, A0, R(A0) + 0x1);
    load_byte(c, V1, R(SP) + 0x10);
    set_reg(c, V0, R(A0) & 0xff);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(A0) & 0xff;
        if (guest_branch(c, taken))
            goto L_80065284;
    }
L_800652C8:
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c48);
    guest_nop(c);
    store_half(c, R(S2) + 0x7, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c34);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(S2) + 0x13, R(V0));
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7c20);
    set_reg(c, V0, 0x14);
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x51eb0000;
        if (guest_branch(c, taken))
            goto L_80065398;
    }
    set_reg(c, V1, R(V1) | 0x851f);
    load_word(c, A1, R(S4) + 0x4);
    set_reg(c, S1, 0x64);
    store_word(c, R(SP) + 0xc8, R(T2));
    set_reg(c, V0, R(A1) << 7);
    nc_multu(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0xd0, R(T4));
    store_word(c, R(SP) + 0xd4, R(T5));
    load_byte(c, V0, R(SP) + 0x10);
    set_reg(c, S1, R(S1) - R(A1));
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, S0, R(V0) << 3);
    set_reg(c, S0, R(S0) - R(V0));
    set_reg(c, V0, R(S0) << 6);
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, S0, R(S0) << 1);
    set_reg(c, A0, R(S0));
    set_reg(c, T6, c->hi);
    set_reg(c, T3, R(T6) >> 5);
    MEM_W32(R(SP) + 0xcc, R(T3));
    guest_call(c, 0x80035338, 0x80065354);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, sra(R(V0), 16));
    nc_mult(c, R(V0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S0));
    set_reg(c, T7, c->lo);
    R(S0) = sra(R(T7), 14);
    guest_call(c, 0x8003531c, 0x80065370);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, sra(R(V0), 16));
    nc_mult(c, R(V0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T2, R(SP) + 0xc8);
    load_word(c, T3, R(SP) + 0xcc);
    load_word(c, T4, R(SP) + 0xd0);
    load_word(c, T5, R(SP) + 0xd4);
    set_reg(c, T6, c->lo);
    R(V0) = sra(R(T6), 14);
    guest_branch(c, true);
    goto L_800653A0;
L_80065398:
    set_reg(c, S0, 0);
    set_reg(c, V0, 0);
L_800653A0:
    set_reg(c, A1, R(S6) + R(S5));
    set_reg(c, T1, R(T2) - 0x80);
    set_reg(c, T2, R(T2) - 0x6e);
    load_word(c, T7, R(SP) + 0x78);
    load_word(c, T6, R(SP) + 0x30);
    set_reg(c, A3, R(S6) - R(T7));
    set_reg(c, A3, R(A3) + R(S0));
    set_reg(c, A1, R(A1) + R(T7));
    set_reg(c, A1, R(A1) + R(S0));
    set_reg(c, A2, R(T6) - R(T7));
    set_reg(c, A2, R(A2) + R(V0));
    set_reg(c, A0, R(T7) + 0x12);
    set_reg(c, A0, R(T6) + R(A0));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(S5));
    load_word(c, T7, R(SP) + 0x38);
    load_word(c, T6, R(SP) + 0x78);
    set_reg(c, T0, R(S3) + R(T7));
    set_reg(c, V1, R(T6) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, S6, R(S6) + R(V0));
    load_half(c, V0, R(S2) + 0x13);
    set_reg(c, T0, R(T0) - 0x1);
    store_half(c, R(S2) + 0x19, R(A3));
    store_half(c, R(S2) + 0x1, R(A3));
    store_half(c, R(S2) + 0x25, R(A1));
    store_half(c, R(S2) + 0xd, R(A1));
    store_half(c, R(S2) + 0xf, R(A2));
    store_half(c, R(S2) + 0x3, R(A2));
    store_half(c, R(S2) + 0x27, R(A0));
    store_half(c, R(S2) + 0x1b, R(A0));
    store_byte(c, R(S2) + 0x1d, R(S3));
    store_byte(c, R(S2) + 0x5, R(S3));
    store_byte(c, R(S2) + 0x29, R(T0));
    store_byte(c, R(S2) + 0x11, R(T0));
    store_byte(c, R(S2) + 0x12, R(T1));
    store_byte(c, R(S2) + 0x6, R(T1));
    store_byte(c, R(S2) + 0x2a, R(T2));
    store_byte(c, R(S2) + 0x1e, R(T2));
    load_byte(c, V1, R(SP) + 0x10);
    set_reg(c, V0, R(V0) | 0x20);
    set_reg(c, V1, R(V1) < 0x5bu);
    {
        const bool taken = R(V1) != 0;
        MEM_W16(R(S2) + 0x13, (u16)R(V0));
        if (guest_branch(c, taken))
            goto L_8006545C;
    }
    load_byte(c, V0, R(S2));
    R(V0) = R(V0) & 0xfd;
    guest_branch(c, true);
    goto L_80065468;
L_8006545C:
    load_byte(c, V0, R(S2));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2);
L_80065468:
    store_byte(c, R(S2), R(V0));
    load_word(c, A0, R(S4));
    store_word(c, R(SP) + 0xcc, R(T3));
    store_word(c, R(SP) + 0xd0, R(T4));
    MEM_W32(R(SP) + 0xd4, R(T5));
    guest_call(c, 0x80035338, 0x80065480);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, T7, R(SP) + 0x80);
    set_reg(c, V0, sra(R(V0), 16));
    nc_mult(c, R(V0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A0, R(S4));
    guest_nop(c);
    set_reg(c, A0, R(A0) + 0x4000);
    set_reg(c, T6, c->lo);
    R(S3) = sra(R(T6), 14);
    guest_call(c, 0x80035338, 0x800654a8);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, T7, R(SP) + 0x80);
    set_reg(c, V0, sra(R(V0), 16));
    nc_mult(c, R(V0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S4));
    set_reg(c, A0, 0xc000);
    set_reg(c, A0, R(V0) + R(A0));
    set_reg(c, T6, c->lo);
    R(S1) = sra(R(T6), 14);
    guest_call(c, 0x80035338, 0x800654d0);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, T7, R(SP) + 0x80);
    set_reg(c, V0, sra(R(V0), 16));
    nc_mult(c, R(V0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S4));
    set_reg(c, A0, 0x8000);
    set_reg(c, A0, R(V0) + R(A0));
    set_reg(c, T6, c->lo);
    R(S0) = sra(R(T6), 14);
    guest_call(c, 0x80035338, 0x800654f8);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, T7, R(SP) + 0x80);
    set_reg(c, V0, sra(R(V0), 16));
    nc_mult(c, R(V0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T3, R(SP) + 0xcc);
    load_word(c, T4, R(SP) + 0xd0);
    load_byte(c, V0, R(SP) + 0x10);
    load_word(c, T5, R(SP) + 0xd4);
    set_reg(c, V0, R(V0) < 0x5bu);
    set_reg(c, T6, c->lo);
    {
        const bool taken = R(V0) == 0;
        R(A0) = sra(R(T6), 14);
        if (guest_branch(c, taken))
            goto L_80065540;
    }
    set_reg(c, V1, 0x80000000);
    load_word(c, V0, R(S4) - 0x10);
    set_reg(c, V1, R(V1) | 0x1);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80065584;
L_80065540:
    set_reg(c, V0, R(T3) + R(S3));
    store_byte(c, R(S2) - 0x3, R(V0));
    store_byte(c, R(S2) - 0x2, R(V0));
    store_byte(c, R(S2) - 0x1, R(V0));
    set_reg(c, V0, R(T3) + R(S1));
    store_byte(c, R(S2) + 0x9, R(V0));
    store_byte(c, R(S2) + 0xa, R(V0));
    store_byte(c, R(S2) + 0xb, R(V0));
    set_reg(c, V0, R(T3) + R(S0));
    store_byte(c, R(S2) + 0x15, R(V0));
    store_byte(c, R(S2) + 0x16, R(V0));
    store_byte(c, R(S2) + 0x17, R(V0));
    set_reg(c, V0, R(T3) + R(A0));
    store_byte(c, R(S2) + 0x21, R(V0));
    store_byte(c, R(S2) + 0x22, R(V0));
    MEM_W8(R(S2) + 0x23, (u8)R(V0));
    guest_branch(c, true);
    goto L_800655B4;
L_80065584:
    store_byte(c, R(S2) - 0x3, R(T3));
    store_byte(c, R(S2) - 0x2, R(T3));
    store_byte(c, R(S2) - 0x1, R(T3));
    store_byte(c, R(S2) + 0x9, R(T3));
    store_byte(c, R(S2) + 0xa, R(T3));
    store_byte(c, R(S2) + 0xb, R(T3));
    store_byte(c, R(S2) + 0x15, R(T3));
    store_byte(c, R(S2) + 0x16, R(T3));
    store_byte(c, R(S2) + 0x17, R(T3));
    store_byte(c, R(S2) + 0x21, R(T3));
    store_byte(c, R(S2) + 0x22, R(T3));
    store_byte(c, R(S2) + 0x23, R(T3));
L_800655B4:
    set_reg(c, S2, R(S2) + 0x34);
    set_reg(c, V0, 0x100);
    load_word(c, S0, R(SP) + 0x40);
    load_word(c, T6, R(SP) + 0x28);
    set_reg(c, T7, R(S0));
    set_reg(c, T7, R(T7) + 0x34);
    set_reg(c, T6, R(T6) + 0x1);
    store_word(c, R(SP) + 0x40, R(T7));
    {
        const bool taken = R(T6) == R(V0);
        MEM_W32(R(SP) + 0x28, R(T6));
        if (guest_branch(c, taken))
            goto L_80065890;
    }
    set_reg(c, V1, 0x80000000);
    load_word(c, V0, R(S4) - 0x10);
    set_reg(c, V1, R(V1) | 0x1);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8006573C;
    load_word(c, V0, R(S0) + 0x8);
    guest_nop(c);
    store_word(c, R(S2) + 0x1, R(V0));
    load_word(c, V0, R(S0) + 0x14);
    guest_nop(c);
    store_word(c, R(S2) + 0xd, R(V0));
    load_word(c, V0, R(S0) + 0x20);
    guest_nop(c);
    store_word(c, R(S2) + 0x19, R(V0));
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    store_word(c, R(S2) + 0x25, R(V0));
    load_half(c, V0, R(S2) + 0x1b);
    load_half(c, V1, R(S2) + 0x27);
    set_reg(c, V0, R(V0) - 0x3);
    set_reg(c, V1, R(V1) - 0x3);
    store_half(c, R(S2) + 0x1b, R(V0));
    set_reg(c, V0, R(S7) - 0x61);
    set_reg(c, V0, R(V0) < 0x1au);
    {
        const bool taken = R(V0) == 0;
        MEM_W16(R(S2) + 0x27, (u16)R(V1));
        if (guest_branch(c, taken))
            goto L_80065690;
    }
    set_reg(c, A0, 0x80090000);
    set_reg(c, A0, R(A0) - 0x107c);
    set_reg(c, A1, R(S7));
    store_word(c, R(SP) + 0xcc, R(T3));
    store_word(c, R(SP) + 0xd0, R(T4));
    MEM_W32(R(SP) + 0xd4, R(T5));
    guest_call(c, 0x80072a24, 0x80065664);
    load_word(c, T3, R(SP) + 0xcc);
    load_word(c, T4, R(SP) + 0xd0);
    load_word(c, T5, R(SP) + 0xd4);
    if (guest_branch(c, R(V0) != 0))
        goto L_80065690;
    load_half(c, V0, R(S2) + 0x3);
    load_half(c, V1, R(S2) + 0xf);
    set_reg(c, V0, R(V0) + 0x6);
    set_reg(c, V1, R(V1) + 0x6);
    store_half(c, R(S2) + 0x3, R(V0));
    store_half(c, R(S2) + 0xf, R(V1));
L_80065690:
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) - 0x7d6);
    guest_nop(c);
    store_half(c, R(S2) + 0x7, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c32);
    store_byte(c, R(S2) - 0x3, R(T5));
    store_byte(c, R(S2) - 0x2, R(T5));
    store_byte(c, R(S2) - 0x1, R(T5));
    store_byte(c, R(S2) + 0x9, R(T5));
    store_byte(c, R(S2) + 0xa, R(T5));
    store_byte(c, R(S2) + 0xb, R(T5));
    store_byte(c, R(S2) + 0x15, R(T5));
    store_byte(c, R(S2) + 0x16, R(T5));
    store_byte(c, R(S2) + 0x17, R(T5));
    store_byte(c, R(S2) + 0x21, R(T5));
    store_byte(c, R(S2) + 0x22, R(T5));
    store_byte(c, R(S2) + 0x23, R(T5));
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, V0, R(V0) | 0x20);
    store_half(c, R(S2) + 0x13, R(V0));
    load_byte(c, V0, R(S2));
    load_word(c, V1, R(S4));
    set_reg(c, V0, R(V0) | 0x2);
    set_reg(c, V1, R(V1) >> 11);
    set_reg(c, V1, R(V1) & 0x7);
    store_byte(c, R(S2), R(V0));
    set_reg(c, V0, R(V1) & 0x3);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A1, R(V0) | 0x40);
    set_reg(c, V0, R(V0) | 0x4f);
    set_reg(c, V1, R(V1) & 0x4);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, A0, R(V1) | 0xc0);
    set_reg(c, V1, R(V1) | 0xdf);
    store_byte(c, R(S2) + 0x29, R(V0));
    store_byte(c, R(S2) + 0x11, R(V0));
    store_byte(c, R(S2) + 0x1d, R(A1));
    store_byte(c, R(S2) + 0x5, R(A1));
    store_byte(c, R(S2) + 0x12, R(A0));
    store_byte(c, R(S2) + 0x6, R(A0));
    store_byte(c, R(S2) + 0x2a, R(V1));
    store_byte(c, R(S2) + 0x1e, R(V1));
L_8006573C:
    load_word(c, A0, R(SP) + 0x48);
    set_reg(c, A1, R(S0));
    store_word(c, R(SP) + 0xcc, R(T3));
    store_word(c, R(SP) + 0xd0, R(T4));
    MEM_W32(R(SP) + 0xd4, R(T5));
    guest_call(c, 0x800752e0, 0x80065754);
    set_reg(c, V1, 0x80000000);
    set_reg(c, V1, R(V1) | 0x1);
    load_word(c, V0, R(S4) - 0x10);
    load_word(c, T3, R(SP) + 0xcc);
    load_word(c, T4, R(SP) + 0xd0);
    load_word(c, T5, R(SP) + 0xd4);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800657C0;
    load_word(c, A0, R(SP) + 0x48);
    load_word(c, A1, R(SP) + 0x40);
    store_word(c, R(SP) + 0xcc, R(T3));
    store_word(c, R(SP) + 0xd0, R(T4));
    MEM_W32(R(SP) + 0xd4, R(T5));
    guest_call(c, 0x800752e0, 0x80065790);
    set_reg(c, S2, R(S2) + 0x34);
    set_reg(c, V0, 0x100);
    load_word(c, T7, R(SP) + 0x40);
    load_word(c, T6, R(SP) + 0x28);
    load_word(c, T3, R(SP) + 0xcc);
    load_word(c, T4, R(SP) + 0xd0);
    load_word(c, T5, R(SP) + 0xd4);
    set_reg(c, T7, R(T7) + 0x34);
    set_reg(c, T6, R(T6) + 0x1);
    store_word(c, R(SP) + 0x40, R(T7));
    {
        const bool taken = R(T6) == R(V0);
        MEM_W32(R(SP) + 0x28, R(T6));
        if (guest_branch(c, taken))
            goto L_80065890;
    }
L_800657C0:
    load_word(c, V0, R(S4));
    set_reg(c, V1, R(S7) << 10);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) & 0xffff);
    MEM_W32(R(S4), R(V0));
    guest_branch(c, true);
    goto L_80065810;
L_800657D8:
    set_reg(c, T6, 0x20000000);
    set_reg(c, A1, 0x80080000);
    load_byte(c, A1, R(A1) + 0x6720);
    load_word(c, T7, R(SP) + 0x78);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V1, R(A1));
    set_reg(c, V0, R(T7) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(T6));
    {
        const bool taken = R(V0) == 0;
        R(S6) = R(S6) + R(V1);
        if (guest_branch(c, taken))
            goto L_80065810;
    }
    set_reg(c, S6, R(S6) + R(A1));
L_80065810:
    load_byte(c, S7, R(T4));
    guest_nop(c);
    {
        const bool taken = R(S7) != 0;
        R(T4) = R(T4) + 0x1;
        if (guest_branch(c, taken))
            goto L_80065208;
    }
L_80065820:
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7c20);
    set_reg(c, V0, 0x14);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80065854;
    load_word(c, V0, R(S4) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x2);
    store_word(c, R(S4) + 0x4, R(V0));
    set_reg(c, V0, R(V0) < 0x65u);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x64;
        if (guest_branch(c, taken))
            goto L_80065854;
    }
    store_word(c, R(S4) + 0x4, R(V0));
L_80065854:
    load_word(c, T7, R(SP) + 0x60);
    guest_nop(c);
    set_reg(c, V0, R(T7) + 0x400);
    set_reg(c, V0, R(V0) & 0xffff);
    store_word(c, R(S4), R(V0));
L_80065868:
    set_reg(c, S4, R(S4) + 0x1c);
    load_word(c, T7, R(SP) + 0x70);
    load_word(c, T6, R(SP) + 0x20);
    set_reg(c, T7, R(T7) + 0x1c);
    store_word(c, R(SP) + 0x70, R(T7));
    load_word(c, T7, R(SP) + 0x68);
    set_reg(c, T6, R(T6) + 0x1);
    set_reg(c, V0, (s32)R(T6) < (s32)R(T7));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x20, R(T6));
        if (guest_branch(c, taken))
            goto L_80064FE8;
    }
L_80065890:
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, A0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80065D2C;
    }
    load_word(c, T6, R(SP) + 0x18);
    guest_nop(c);
    load_word(c, V0, R(T6));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80065D2C;
    load_word(c, T7, R(SP) + 0x98);
    guest_nop(c);
    if (guest_branch(c, R(T7) == 0))
        goto L_80065D2C;
    load_word(c, T6, R(SP) + 0xa0);
    guest_nop(c);
    {
        const bool taken = R(T6) == 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_80065D2C;
    }
    load_word(c, T7, R(SP) + 0x88);
    guest_nop(c);
    if (guest_branch(c, R(T7) == R(V0)))
        goto L_80065D2C;
    load_word(c, T6, R(SP) + 0x90);
    guest_nop(c);
    {
        const bool taken = R(T6) == R(V0);
        R(V0) = R(A0) & 0x30;
        if (guest_branch(c, taken))
            goto L_80065D2C;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = (u32)-10;
        if (guest_branch(c, taken))
            goto L_80065940;
    }
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) + 0x7c04);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(A1) = 0x2fff;
        if (guest_branch(c, taken))
            goto L_80065940;
    }
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c74);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80065940);
L_80065940:
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) + 0x7c04);
    load_word(c, V0, R(GP) + 0x244);
    load_word(c, T7, R(V1));
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x78, R(T7));
        if (guest_branch(c, taken))
            goto L_80065974;
    }
    set_reg(c, V0, -R(T7));
    set_reg(c, V0, sra(R(V0), 1));
    R(V0) = R(T7) + R(V0);
    guest_branch(c, true);
    goto L_80065988;
L_80065974:
    load_word(c, T6, R(SP) + 0x78);
    set_reg(c, V0, 0x32);
    set_reg(c, V0, R(V0) - R(T6));
    set_reg(c, V0, sra(R(V0), 1));
    set_reg(c, V0, R(T6) + R(V0));
L_80065988:
    store_word(c, R(V1), R(V0));
    load_word(c, T7, R(SP) + 0x88);
    load_word(c, T6, R(SP) + 0x78);
    guest_nop(c);
    set_reg(c, S7, R(T7) - R(T6));
    store_half(c, R(SP) + 0xa8, R(S7));
    store_half(c, R(FP) + 0x20, R(S7));
    load_half(c, T7, R(SP) + 0xa8);
    guest_nop(c);
    store_half(c, R(FP) + 0x8, R(T7));
    load_word(c, T6, R(SP) + 0x98);
    load_word(c, T7, R(SP) + 0x88);
    guest_nop(c);
    set_reg(c, V1, R(T6) - R(T7));
    load_word(c, T6, R(SP) + 0x78);
    set_reg(c, T3, 0x40);
    set_reg(c, A0, R(T6) << 1);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V0, R(V1) >> 31);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, sra(R(V1), 1));
    set_reg(c, S7, R(S7) + R(V1));
    set_reg(c, S5, R(S7));
    store_half(c, R(FP) + 0x2c, R(S5));
    store_half(c, R(FP) + 0x14, R(S5));
    load_word(c, T7, R(SP) + 0x90);
    set_reg(c, S3, 0xc0);
    set_reg(c, S6, R(T7) - R(T6));
    set_reg(c, S0, R(S6));
    store_half(c, R(FP) + 0x16, R(S0));
    store_half(c, R(FP) + 0xa, R(S0));
    load_word(c, T6, R(SP) + 0xa0);
    set_reg(c, S2, 0xff);
    set_reg(c, S1, R(T6) - R(T7));
    set_reg(c, S1, R(S1) + R(A0));
    set_reg(c, V0, R(S1) >> 31);
    set_reg(c, S1, R(S1) + R(V0));
    set_reg(c, S1, sra(R(S1), 1));
    set_reg(c, S6, R(S6) + R(S1));
    set_reg(c, S4, R(S6));
    set_reg(c, T7, 0xc);
    set_reg(c, T6, 0x3c);
    set_reg(c, V0, 0x3f);
    store_half(c, R(FP) + 0x2e, R(S4));
    store_half(c, R(FP) + 0x22, R(S4));
    store_byte(c, R(FP) + 0x3, R(T7));
    store_byte(c, R(FP) + 0x7, R(T6));
    store_byte(c, R(FP) + 0x4, R(T3));
    store_byte(c, R(FP) + 0x5, R(T3));
    store_byte(c, R(FP) + 0x6, R(T3));
    store_byte(c, R(FP) + 0x10, R(T3));
    store_byte(c, R(FP) + 0x11, R(T3));
    store_byte(c, R(FP) + 0x12, R(T3));
    store_byte(c, R(FP) + 0x1c, R(T3));
    store_byte(c, R(FP) + 0x1d, R(T3));
    store_byte(c, R(FP) + 0x1e, R(T3));
    store_byte(c, R(FP) + 0x28, R(T3));
    store_byte(c, R(FP) + 0x29, R(T3));
    store_byte(c, R(FP) + 0x2a, R(T3));
    store_byte(c, R(FP) + 0x24, 0);
    store_byte(c, R(FP) + 0xc, 0);
    store_byte(c, R(FP) + 0x30, R(V0));
    store_byte(c, R(FP) + 0x18, R(V0));
    store_byte(c, R(FP) + 0x19, R(S3));
    store_byte(c, R(FP) + 0xd, R(S3));
    store_byte(c, R(FP) + 0x31, R(S2));
    store_byte(c, R(FP) + 0x25, R(S2));
    load_word(c, T7, R(SP) + 0x48);
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c36);
    set_reg(c, T7, R(T7) + 0x4);
    store_word(c, R(SP) + 0xb0, R(T7));
    load_word(c, A0, R(SP) + 0xb0);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(FP) + 0x1a, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c54);
    set_reg(c, A1, R(FP));
    store_half(c, R(FP) + 0xe, R(V0));
    load_byte(c, V0, R(FP) + 0x7);
    set_reg(c, S7, R(S7) + R(V1));
    set_reg(c, V0, R(V0) & 0xfd);
    store_byte(c, R(FP) + 0x7, R(V0));
    MEM_W32(R(SP) + 0xcc, R(T3));
    guest_call(c, 0x800752e0, 0x80065adc);
    set_reg(c, FP, R(FP) + 0x34);
    set_reg(c, T6, 0xc);
    set_reg(c, T7, 0x3c);
    store_half(c, R(FP) + 0x16, R(S0));
    store_half(c, R(FP) + 0xa, R(S0));
    set_reg(c, S0, 0x40);
    store_half(c, R(FP) + 0x20, R(S5));
    store_half(c, R(FP) + 0x8, R(S5));
    store_half(c, R(FP) + 0x2c, R(S7));
    store_half(c, R(FP) + 0x14, R(S7));
    store_half(c, R(FP) + 0x2e, R(S4));
    store_half(c, R(FP) + 0x22, R(S4));
    store_byte(c, R(FP) + 0x3, R(T6));
    store_byte(c, R(FP) + 0x7, R(T7));
    load_word(c, T3, R(SP) + 0xcc);
    set_reg(c, V0, 0x7f);
    store_byte(c, R(FP) + 0x24, R(S0));
    store_byte(c, R(FP) + 0xc, R(S0));
    store_byte(c, R(FP) + 0x30, R(V0));
    store_byte(c, R(FP) + 0x18, R(V0));
    store_byte(c, R(FP) + 0x19, R(S3));
    store_byte(c, R(FP) + 0xd, R(S3));
    store_byte(c, R(FP) + 0x31, R(S2));
    store_byte(c, R(FP) + 0x25, R(S2));
    store_byte(c, R(FP) + 0x4, R(T3));
    store_byte(c, R(FP) + 0x5, R(T3));
    store_byte(c, R(FP) + 0x6, R(T3));
    store_byte(c, R(FP) + 0x10, R(T3));
    store_byte(c, R(FP) + 0x11, R(T3));
    store_byte(c, R(FP) + 0x12, R(T3));
    store_byte(c, R(FP) + 0x1c, R(T3));
    store_byte(c, R(FP) + 0x1d, R(T3));
    store_byte(c, R(FP) + 0x1e, R(T3));
    store_byte(c, R(FP) + 0x28, R(T3));
    store_byte(c, R(FP) + 0x29, R(T3));
    store_byte(c, R(FP) + 0x2a, R(T3));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c36);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(FP) + 0x1a, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c54);
    load_word(c, A0, R(SP) + 0xb0);
    set_reg(c, S6, R(S6) + R(S1));
    store_half(c, R(FP) + 0xe, R(V0));
    load_byte(c, V0, R(FP) + 0x7);
    set_reg(c, A1, R(FP));
    set_reg(c, V0, R(V0) & 0xfd);
    MEM_W8(R(FP) + 0x7, (u8)R(V0));
    guest_call(c, 0x800752e0, 0x80065ba8);
    set_reg(c, FP, R(FP) + 0x34);
    set_reg(c, T7, 0xc);
    load_half(c, T6, R(SP) + 0xa8);
    set_reg(c, V0, 0x80);
    store_half(c, R(FP) + 0x20, R(T6));
    store_half(c, R(FP) + 0x8, R(T6));
    set_reg(c, T6, 0x3c);
    store_byte(c, R(FP) + 0x24, R(V0));
    store_byte(c, R(FP) + 0xc, R(V0));
    set_reg(c, V0, 0xbf);
    store_half(c, R(FP) + 0x2c, R(S5));
    store_half(c, R(FP) + 0x14, R(S5));
    store_half(c, R(FP) + 0x16, R(S4));
    store_half(c, R(FP) + 0xa, R(S4));
    store_half(c, R(FP) + 0x2e, R(S6));
    store_half(c, R(FP) + 0x22, R(S6));
    store_byte(c, R(FP) + 0x3, R(T7));
    store_byte(c, R(FP) + 0x7, R(T6));
    store_byte(c, R(FP) + 0x4, R(S0));
    store_byte(c, R(FP) + 0x5, R(S0));
    store_byte(c, R(FP) + 0x6, R(S0));
    store_byte(c, R(FP) + 0x10, R(S0));
    store_byte(c, R(FP) + 0x11, R(S0));
    store_byte(c, R(FP) + 0x12, R(S0));
    store_byte(c, R(FP) + 0x1c, R(S0));
    store_byte(c, R(FP) + 0x1d, R(S0));
    store_byte(c, R(FP) + 0x1e, R(S0));
    store_byte(c, R(FP) + 0x28, R(S0));
    store_byte(c, R(FP) + 0x29, R(S0));
    store_byte(c, R(FP) + 0x2a, R(S0));
    store_byte(c, R(FP) + 0x30, R(V0));
    store_byte(c, R(FP) + 0x18, R(V0));
    store_byte(c, R(FP) + 0x19, R(S3));
    store_byte(c, R(FP) + 0xd, R(S3));
    store_byte(c, R(FP) + 0x31, R(S2));
    store_byte(c, R(FP) + 0x25, R(S2));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c36);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(FP) + 0x1a, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c54);
    load_word(c, A0, R(SP) + 0xb0);
    store_half(c, R(FP) + 0xe, R(V0));
    load_byte(c, V0, R(FP) + 0x7);
    set_reg(c, A1, R(FP));
    set_reg(c, V0, R(V0) & 0xfd);
    MEM_W8(R(FP) + 0x7, (u8)R(V0));
    guest_call(c, 0x800752e0, 0x80065c70);
    set_reg(c, FP, R(FP) + 0x34);
    set_reg(c, T7, 0xc);
    set_reg(c, T6, 0x3c);
    store_half(c, R(FP) + 0x20, R(S5));
    store_half(c, R(FP) + 0x8, R(S5));
    store_half(c, R(FP) + 0x2c, R(S7));
    store_half(c, R(FP) + 0x14, R(S7));
    store_half(c, R(FP) + 0x16, R(S4));
    store_half(c, R(FP) + 0xa, R(S4));
    store_half(c, R(FP) + 0x2e, R(S6));
    store_half(c, R(FP) + 0x22, R(S6));
    store_byte(c, R(FP) + 0x3, R(T7));
    store_byte(c, R(FP) + 0x7, R(T6));
    store_byte(c, R(FP) + 0x4, R(S0));
    store_byte(c, R(FP) + 0x5, R(S0));
    store_byte(c, R(FP) + 0x6, R(S0));
    store_byte(c, R(FP) + 0x10, R(S0));
    store_byte(c, R(FP) + 0x11, R(S0));
    store_byte(c, R(FP) + 0x12, R(S0));
    store_byte(c, R(FP) + 0x1c, R(S0));
    store_byte(c, R(FP) + 0x1d, R(S0));
    store_byte(c, R(FP) + 0x1e, R(S0));
    store_byte(c, R(FP) + 0x28, R(S0));
    store_byte(c, R(FP) + 0x29, R(S0));
    store_byte(c, R(FP) + 0x2a, R(S0));
    store_byte(c, R(FP) + 0x24, R(S3));
    store_byte(c, R(FP) + 0xc, R(S3));
    store_byte(c, R(FP) + 0x30, R(S2));
    store_byte(c, R(FP) + 0x18, R(S2));
    store_byte(c, R(FP) + 0x19, R(S3));
    store_byte(c, R(FP) + 0xd, R(S3));
    store_byte(c, R(FP) + 0x31, R(S2));
    store_byte(c, R(FP) + 0x25, R(S2));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c36);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(FP) + 0x1a, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c54);
    load_word(c, A0, R(SP) + 0xb0);
    store_half(c, R(FP) + 0xe, R(V0));
    load_byte(c, V0, R(FP) + 0x7);
    set_reg(c, A1, R(FP));
    set_reg(c, V0, R(V0) & 0xfd);
    MEM_W8(R(A1) + 0x7, (u8)R(V0));
    guest_call(c, 0x800752e0, 0x80065d2c);
L_80065D2C:
    load_word(c, T7, R(SP) + 0x18);
    load_word(c, T6, R(SP) + 0x68);
    load_word(c, T7, R(T7));
    store_word(c, R(SP) + 0x20, 0);
    {
        const bool taken = (s32)R(T6) <= 0;
        MEM_W32(R(SP) + 0x70, R(T7));
        if (guest_branch(c, taken))
            goto L_80065E78;
    }
    set_reg(c, S4, 0x800d0000);
    set_reg(c, S4, R(S4) + 0x4c32);
    set_reg(c, S2, R(T7) + 0x8);
    load_word(c, S1, R(SP) + 0x58);
    load_word(c, S0, R(SP) + 0x50);
L_80065D58:
    load_word(c, V0, R(S2) - 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_80065E5C;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    load_signed_half(c, A2, R(S2) + 0x8);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(S3) = 0x84;
        if (guest_branch(c, taken))
            goto L_80065D90;
    }
    set_reg(c, A2, R(A2) << 1);
    set_reg(c, S3, 0x108);
L_80065D90:
    set_reg(c, V0, (s32)R(A2) < 2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x80;
        if (guest_branch(c, taken))
            goto L_80065DFC;
    }
    load_word(c, A0, R(SP) + 0x48);
    store_byte(c, R(S0) + 0x4, R(V0));
    store_byte(c, R(S0) + 0x5, 0);
    store_byte(c, R(S0) + 0x6, 0);
    load_half(c, V0, R(S2) + 0x2);
    set_reg(c, A1, R(S0));
    set_reg(c, V0, R(V0) + 0x2);
    store_half(c, R(S0) + 0x10, R(V0));
    store_half(c, R(S0) + 0x8, R(V0));
    load_half(c, V1, R(S2));
    load_half(c, V0, R(S0) + 0x8);
    set_reg(c, V1, R(V1) + 0x2);
    set_reg(c, V0, R(V0) + R(A2));
    store_half(c, R(S0) + 0xa, R(V1));
    load_half(c, A2, R(S0) + 0xa);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(S0) + 0xe, R(V1));
    store_half(c, R(S0) + 0x14, R(V0));
    store_half(c, R(S0) + 0xc, R(V0));
    set_reg(c, A2, R(A2) + 0x5);
    store_half(c, R(S0) + 0x12, R(A2));
    store_half(c, R(S0) + 0x16, R(A2));
    R(S0) = R(S0) + 0x18;
    guest_call(c, 0x800752e0, 0x80065dfc);
L_80065DFC:
    load_half(c, V0, R(S2) + 0x2);
    guest_nop(c);
    store_half(c, R(S1) + 0x18, R(V0));
    store_half(c, R(S1) + 0x8, R(V0));
    load_half(c, A0, R(S2));
    load_half(c, V0, R(S1) + 0x8);
    store_half(c, R(S1) + 0xa, R(A0));
    load_half(c, V1, R(S1) + 0xa);
    set_reg(c, V0, R(V0) + R(S3));
    store_half(c, R(S1) + 0x12, R(A0));
    store_half(c, R(S1) + 0x20, R(V0));
    store_half(c, R(S1) + 0x10, R(V0));
    set_reg(c, V1, R(V1) + 0xa);
    store_half(c, R(S1) + 0x1a, R(V1));
    store_half(c, R(S1) + 0x22, R(V1));
    load_half(c, V0, R(S4));
    load_word(c, A0, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + 0x1f);
    store_half(c, R(S1) + 0x16, R(V0));
    load_half(c, V0, R(S4) + 0x8);
    set_reg(c, A1, R(S1));
    store_half(c, R(S1) + 0xe, R(V0));
    R(S1) = R(S1) + 0x28;
    guest_call(c, 0x800752e0, 0x80065e5c);
L_80065E5C:
    set_reg(c, S2, R(S2) + 0x1c);
    load_word(c, T7, R(SP) + 0x20);
    load_word(c, T6, R(SP) + 0x68);
    set_reg(c, T7, R(T7) + 0x1);
    set_reg(c, V0, (s32)R(T7) < (s32)R(T6));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x20, R(T7));
        if (guest_branch(c, taken))
            goto L_80065D58;
    }
L_80065E78:
    load_word(c, RA, R(SP) + 0xfc);
    load_word(c, FP, R(SP) + 0xf8);
    load_word(c, S7, R(SP) + 0xf4);
    load_word(c, S6, R(SP) + 0xf0);
    load_word(c, S5, R(SP) + 0xec);
    load_word(c, S4, R(SP) + 0xe8);
    load_word(c, S3, R(SP) + 0xe4);
    load_word(c, S2, R(SP) + 0xe0);
    load_word(c, S1, R(SP) + 0xdc);
    load_word(c, S0, R(SP) + 0xd8);
    set_reg(c, SP, R(SP) + 0x100);
    guest_branch(c, true);
    return true;
}


/* --- a screen's frame loop --------------------------------------------------------------- */

/* Load file 0x15 through 8006D11C and run its screen frame by frame until its fade state
 * ends; only then does it return (the generic test skips it as never_returns; shadow mode
 * checks it). */
bool nc_psx2_8006D2CC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x34, R(S5));
    set_reg(c, S5, (u32)-1);
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, 0);
    store_word(c, R(SP) + 0x2c, R(S3));
    set_reg(c, S3, 0x2ee);
    set_reg(c, T1, 0xfff70000);
    set_reg(c, T1, R(T1) | 0x7ff8);
    set_reg(c, T3, 0xfcff0000);
    set_reg(c, T3, R(T3) | 0xffff);
    set_reg(c, T4, 0xe7ff0000);
    set_reg(c, T4, R(T4) | 0xffff);
    set_reg(c, T2, 0x40000000);
    set_reg(c, T2, R(T2) | 0x2);
    set_reg(c, A0, 0x140);
    set_reg(c, A1, 0xf0);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0xfa);
    load_word(c, T0, R(GP) + 0x244);
    set_reg(c, V1, 0x20000000);
    store_word(c, R(SP) + 0x44, R(RA));
    store_word(c, R(SP) + 0x40, R(FP));
    store_word(c, R(SP) + 0x3c, R(S7));
    store_word(c, R(SP) + 0x38, R(S6));
    store_word(c, R(SP) + 0x30, R(S4));
    store_word(c, R(SP) + 0x24, R(S1));
    store_word(c, R(SP) + 0x20, R(S0));
    load_word(c, V0, R(T0));
    set_reg(c, S0, 0x800a0000);
    set_reg(c, S0, R(S0) + 0x1004);
    set_reg(c, V0, R(V0) | R(V1));
    set_reg(c, V0, R(V0) & R(T1));
    store_word(c, R(T0), R(V0));
    load_word(c, V0, R(T0) + 0x4);
    load_word(c, V1, R(T0));
    set_reg(c, V0, R(V0) & R(T3));
    set_reg(c, V1, R(V1) & R(T4));
    set_reg(c, V1, R(V1) | R(T2));
    store_word(c, R(T0) + 0x4, R(V0));
    store_word(c, R(T0), R(V1));
    store_word(c, R(SP) + 0x10, 0);
    store_word(c, R(SP) + 0x14, 0);
    store_word(c, R(SP) + 0x18, 0);
    MEM_W32(R(SP) + 0x1c, R(S0));
    guest_call(c, 0x80062118, 0x8006d384);
    R(A0) = 0x15;
    guest_call(c, 0x8006d11c, 0x8006d38c);
    {
        const bool taken = R(V0) == 0;
        R(A2) = 0xdfff0000;
        if (guest_branch(c, taken))
            goto L_8006D3BC;
    }
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, A1, 0xbfff0000);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, A1, R(A1) | 0xffff);
    load_word(c, V1, R(A0));
    set_reg(c, V0, 0x1);
    set_reg(c, V1, R(V1) & R(A2));
    set_reg(c, V1, R(V1) & R(A1));
    MEM_W32(R(A0), R(V1));
    guest_branch(c, true);
    goto L_8006DA0C;
L_8006D3BC:
    set_reg(c, A0, 0x140);
    set_reg(c, A1, 0xf0);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0xfa);
    store_word(c, R(SP) + 0x10, 0);
    store_word(c, R(SP) + 0x14, 0);
    store_word(c, R(SP) + 0x18, 0);
    MEM_W32(R(SP) + 0x1c, R(S0));
    guest_call(c, 0x80062118, 0x8006d3e0);
    R(A0) = R(S0);
    guest_call(c, 0x8001f648, 0x8006d3e8);
    set_reg(c, A0, 0x800b0000);
    set_reg(c, A0, R(A0) + 0x5134);
    guest_call(c, 0x8001f648, 0x8006d3f8);
    guest_call(c, 0x8006e240, 0x8006d400);
    set_reg(c, S0, 0x80090000);
    set_reg(c, S0, R(S0) - 0x7c40);
    set_reg(c, A0, R(S0) + 0x84);
    set_reg(c, V0, 0xb);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0x10d0, R(V0));
    R(A1) = 0x10;
    guest_call(c, 0x80063058, 0x8006d420);
    set_reg(c, A0, 0);
    set_reg(c, A1, 0x800);
    set_reg(c, A2, 0);
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) + 0x7630);
    set_reg(c, S4, R(V0));
    load_word(c, T0, R(GP) + 0x244);
    set_reg(c, V1, 0x1000000);
    load_word(c, V0, R(T0) + 0x4);
    set_reg(c, A3, 0x80090000);
    load_signed_half(c, A3, R(A3) - 0xf44);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(T0) + 0x4, R(V0));
    set_reg(c, V0, 0x80090000);
    load_half(c, V0, R(V0) - 0xf40);
    set_reg(c, V1, 0x12c);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7c30, 0);
    store_word(c, R(SP) + 0x10, R(V1));
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, sra(R(V0), 16));
    MEM_W32(R(SP) + 0x14, R(V0));
    guest_call(c, 0x8002ad3c, 0x8006d480);
    set_reg(c, A1, 0x80020000);
    set_reg(c, A1, R(A1) - 0x6c94);
    set_reg(c, A2, 0x80090000);
    set_reg(c, A2, R(A2) - 0x103c);
    set_reg(c, V0, 0x3);
    set_reg(c, A3, 0x40e0);
    set_reg(c, A0, 0x80080000);
    load_word(c, A0, R(A0) + 0x6e34);
    set_reg(c, V1, 0x190);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7c28, R(V0));
    set_reg(c, V0, (u32)-11632);
    store_half(c, R(S4), R(A3));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7632, R(V1));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x764a, R(V1));
    set_reg(c, V1, 0x80);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7634, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x764c, R(V0));
    set_reg(c, V0, 0x800);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7648, R(A3));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7638, R(V1));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x763a, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x763c, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7640, R(V1));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7642, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7644, 0);
    guest_call(c, 0x80073454, 0x8006d51c);
    R(A0) = R(S0) + 0x90;
    guest_call(c, 0x80063548, 0x8006d524);
    set_reg(c, S7, 0x800d0000);
    set_reg(c, S7, R(S7) - 0x163c);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    set_reg(c, S6, R(S7) + 0xdc);
    set_reg(c, FP, R(V0) + 0x7d0);
    set_reg(c, A0, 0);
L_8006D540:
    R(A1) = 0x1;
    guest_call(c, 0x80070050, 0x8006d548);
    if (guest_branch(c, R(V0) == 0))
        goto L_8006D554;
    set_reg(c, S3, 0x4e2);
L_8006D554:
    {
        const bool taken = R(S3) == 0;
        R(V0) = 0xb;
        if (guest_branch(c, taken))
            goto L_8006D57C;
    }
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10d0);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8006D574;
    set_reg(c, S3, R(S3) - 0x1);
L_8006D574:
    if (guest_branch(c, R(S3) != 0))
        goto L_8006D5A8;
L_8006D57C:
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(A0) + 0x4);
    set_reg(c, T5, 0x2000000);
    set_reg(c, V0, R(V1) & R(T5));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | R(T5);
        if (guest_branch(c, taken))
            goto L_8006D5A8;
    }
    store_word(c, R(A0) + 0x4, R(V0));
    set_reg(c, V0, 0x1e);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7c30, R(V0));
L_8006D5A8:
    set_reg(c, A0, 0x800a0000);
    set_reg(c, A0, R(A0) + 0x1004);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xf78);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf90);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V0, R(V0) & 0x1);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xf78, R(V0));
    {
        const bool taken = R(V1) != R(A0);
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_8006D5E0;
    }
    set_reg(c, V0, R(V0) | 0x4130);
    set_reg(c, A0, R(A0) + R(V0));
L_8006D5E0:
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xf90, R(A0));
    set_reg(c, A0, R(A0) + 0x70);
    R(A1) = 0x8eb;
    guest_call(c, 0x80076358, 0x8006d5f4);
    guest_call(c, 0x8006dc1c, 0x8006d5fc);
    {
        const bool taken = R(V0) != 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_8006D8BC;
    }
    load_word(c, S1, R(S7));
    guest_nop(c);
    if (guest_branch(c, R(S1) == 0))
        goto L_8006D634;
    R(A0) = R(S1);
    guest_call(c, 0x80042f68, 0x8006d61c);
    R(A0) = R(S1);
    guest_call(c, 0x80038f3c, 0x8006d624);
    R(A0) = R(S1);
    guest_call(c, 0x80040be4, 0x8006d62c);
    R(A0) = R(S1);
    guest_call(c, 0x8003c37c, 0x8006d634);
L_8006D634:
    R(A0) = R(S4);
    guest_call(c, 0x8002b3d0, 0x8006d63c);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf90);
    guest_call(c, 0x800271b8, 0x8006d64c);
    R(A0) = R(S4);
    guest_call(c, 0x80028ecc, 0x8006d654);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf90);
    guest_call(c, 0x8006ddf0, 0x8006d664);
    guest_call(c, 0x8001f298, 0x8006d66c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8006D67C;
    guest_call(c, 0x8001f31c, 0x8006d67c);
L_8006D67C:
    R(A0) = R(S4);
    guest_call(c, 0x8003b2c0, 0x8006d684);
    R(A0) = R(S4);
    guest_call(c, 0x80046008, 0x8006d68c);
    R(A0) = R(S4);
    guest_call(c, 0x8004680c, 0x8006d694);
    R(A0) = R(S4);
    guest_call(c, 0x80046b1c, 0x8006d69c);
    set_reg(c, V0, 0x1e);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, 0xf);
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, 0xc0);
    store_word(c, R(SP) + 0x18, R(V0));
    set_reg(c, V0, 0x40);
    store_word(c, R(SP) + 0x1c, R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xf90);
    load_half(c, A2, R(S7) + 0x6264);
    load_half(c, A3, R(S7) + 0x6260);
    load_word(c, A0, R(V0) + 0x241c);
    R(A1) = R(V0) + 0x70;
    guest_call(c, 0x8006cf68, 0x8006d6d8);
    set_reg(c, A0, 0);
    R(A1) = 0x1;
    guest_call(c, 0x80070050, 0x8006d6e4);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf90);
    R(A1) = R(V0);
    guest_call(c, 0x80065eac, 0x8006d6f4);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    guest_nop(c);
    set_reg(c, V0, (s32)R(FP) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8006D794;
    R(A0) = 0x2710;
    guest_call(c, 0x8001a6c8, 0x8006d714);
    set_reg(c, A0, 0x100);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10f0);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8006D72C;
    set_reg(c, V0, -R(V0));
L_8006D72C:
    R(FP) = R(V1) + R(V0);
    guest_call(c, 0x8001a6c8, 0x8006d734);
    {
        const bool taken = (s32)R(V0) >= 0;
        R(S0) = R(V0);
        if (guest_branch(c, taken))
            goto L_8006D740;
    }
    set_reg(c, S0, -R(S0));
L_8006D740:
    {
        const bool taken = R(S2) != R(S5);
        R(V0) = R(S0) << 1;
        if (guest_branch(c, taken))
            goto L_8006D75C;
    }
L_8006D748:
    guest_call(c, 0x8002b5fc, 0x8006d750);
    set_reg(c, S2, R(V0) & 0x3);
    {
        const bool taken = R(S2) == R(S5);
        R(V0) = R(S0) << 1;
        if (guest_branch(c, taken))
            goto L_8006D748;
    }
L_8006D75C:
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 12);
    set_reg(c, A1, R(V0) - R(S0));
    set_reg(c, V0, R(S2) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + 0x7c80);
    {
        const bool taken = (s32)R(A1) >= 0;
        R(S5) = R(S2);
        if (guest_branch(c, taken))
            goto L_8006D784;
    }
    set_reg(c, A1, R(A1) + 0xff);
L_8006D784:
    set_reg(c, A1, sra(R(A1), 8));
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8006d794);
L_8006D794:
    guest_call(c, 0x8006ccdc, 0x8006d79c);
    load_word(c, V0, R(S6));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(T5) = 0x2000000;
        if (guest_branch(c, taken))
            goto L_8006D854;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(T5));
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x3;
        if (guest_branch(c, taken))
            goto L_8006D854;
    }
    load_byte(c, V0, R(S1) + 0x398);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_8006D854;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x1560);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x398);
    guest_nop(c);
    {
        const bool taken = R(V0) == R(V1);
        R(V0) = 0xc;
        if (guest_branch(c, taken))
            goto L_8006D854;
    }
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10d0);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8006D838;
    }
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x7c22);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8006D824;
    R(A1) = 0x2;
    guest_branch(c, true);
    goto L_8006D83C;
L_8006D824:
    R(A1) = 0x1;
    guest_call(c, 0x8006d190, 0x8006d82c);
    load_word(c, A0, R(S6));
    R(A1) = 0x2;
    guest_branch(c, true);
    goto L_8006D84C;
L_8006D838:
    set_reg(c, A1, 0x1);
L_8006D83C:
    guest_call(c, 0x8006d190, 0x8006d844);
    load_word(c, A0, R(S6));
    set_reg(c, A1, 0x1);
L_8006D84C:
    guest_call(c, 0x8006d190, 0x8006d854);
L_8006D854:
    R(A0) = 0;
    guest_call(c, 0x80075e50, 0x8006d85c);
    R(A0) = 0x2;
    guest_call(c, 0x80073fd4, 0x8006d864);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, A2, 0x80000);
    set_reg(c, A0, R(V0) & 0x10);
    set_reg(c, A1, R(V0) & 0x20);
    R(A2) = R(V0) & R(A2);
    guest_call(c, 0x800615d0, 0x8006d884);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf90);
    guest_call(c, 0x800764c4, 0x8006d894);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf90);
    R(A0) = R(A0) + 0x5c;
    guest_call(c, 0x8007669c, 0x8006d8a4);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf90);
    R(A0) = R(A0) + 0x206c;
    guest_call(c, 0x80076450, 0x8006d8b4);
    R(A0) = 0;
    guest_branch(c, true);
    goto L_8006D540;
L_8006D8BC:
    set_reg(c, A1, 0xff0000);
    R(A1) = R(A1) | 0xffff;
    guest_call(c, 0x8007ce88, 0x8006d8c8);
    set_reg(c, AT, 0x80080000);
    store_byte(c, R(AT) + 0x1a64, 0);
    guest_call(c, 0x8006daf4, 0x8006d8d8);
    guest_call(c, 0x80062224, 0x8006d8e0);
    set_reg(c, T0, 0xdfff0000);
    set_reg(c, T0, R(T0) | 0xffff);
    set_reg(c, A3, 0xbfff0000);
    set_reg(c, A3, R(A3) | 0xffff);
    set_reg(c, A0, 0x140);
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, A1, 0xf0);
    load_word(c, V0, R(V1));
    set_reg(c, A2, 0xfa);
    set_reg(c, V0, R(V0) & R(T0));
    set_reg(c, V0, R(V0) & R(A3));
    MEM_W32(R(V1), R(V0));
    guest_call(c, 0x80061ff0, 0x8006d914);
    set_reg(c, A0, 0x800b0000);
    set_reg(c, A0, R(A0) + 0x5190);
    guest_call(c, 0x8007669c, 0x8006d924);
    {
        const bool taken = R(S3) != 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_8006D988;
    }
    load_word(c, V1, R(GP) + 0x220);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(V1) << 1;
        if (guest_branch(c, taken))
            goto L_8006D954;
    }
    set_reg(c, A0, 0x80020000);
    set_reg(c, A0, R(A0) - 0x6c88);
    guest_call(c, 0x8006ee70, 0x8006d94c);
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8006DA0C;
L_8006D954:
    set_reg(c, AT, 0x80090000);
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) - 0x116c);
    set_reg(c, V0, R(V1) + 0x1);
    store_word(c, R(GP) + 0x220, R(V0));
    guest_call(c, 0x8006d1c8, 0x8006d970);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, R(V1) << 16);
    set_reg(c, AT, 0x80090000);
    store_half(c, R(AT) - 0x1164, R(V1));
    R(V0) = sra(R(V0), 16);
    guest_branch(c, true);
    goto L_8006DA0C;
L_8006D988:
    load_word(c, A3, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, A0, R(A3) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x8200);
    {
        const bool taken = R(V0) == 0;
        R(A2) = 0xffdf0000;
        if (guest_branch(c, taken))
            goto L_8006D9F0;
    }
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, A0, (u32)-17);
    set_reg(c, A1, (u32)-9);
    load_word(c, V1, R(A3));
    set_reg(c, V0, 0x80090000);
    load_signed_half(c, V0, R(V0) - 0x1164);
    set_reg(c, V1, R(V1) & R(A0));
    set_reg(c, A0, (u32)-33);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(A3), R(V1));
    load_word(c, V1, R(A3) + 0x4);
    set_reg(c, A0, (u32)-2);
    set_reg(c, V1, R(V1) & R(A0));
    load_word(c, A0, R(A3));
    set_reg(c, V1, R(V1) & R(A1));
    store_word(c, R(A3) + 0x4, R(V1));
    set_reg(c, A0, R(A0) & R(A2));
    MEM_W32(R(A3), R(A0));
    guest_branch(c, true);
    goto L_8006DA0C;
L_8006D9F0:
    set_reg(c, V1, 0x10000);
    set_reg(c, V1, R(V1) | 0x2000);
    set_reg(c, V0, R(A0) & R(V1));
    {
        const bool taken = R(V0) != R(V1);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8006DA0C;
    }
    set_reg(c, V0, 0x80090000);
    load_signed_half(c, V0, R(V0) - 0x7d9c);
L_8006DA0C:
    load_word(c, RA, R(SP) + 0x44);
    load_word(c, FP, R(SP) + 0x40);
    load_word(c, S7, R(SP) + 0x3c);
    load_word(c, S6, R(SP) + 0x38);
    load_word(c, S5, R(SP) + 0x34);
    load_word(c, S4, R(SP) + 0x30);
    load_word(c, S3, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x48);
    guest_branch(c, true);
    return true;
}

