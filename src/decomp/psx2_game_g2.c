#include "decomp/guest_ops.h"
#include "decomp/psx2_game.h"

/* PSX2.EXE game routines between 0x80038F40 and 0x800557CC, written instruction for
 * instruction like those in psx2_game.c: every register a routine writes is left as the
 * original leaves it and every instruction is charged where the interpreter charges it.
 * Labels are the guest addresses they stand for. A branch or jump retires with its delay
 * slot; the slot's effect is performed directly before the pair is charged. */

enum { ZERO, AT, V0, V1, A0, A1, A2, A3, T0, T1, T2, T3, T4, T5, T6, T7 };
enum { S0 = 16, S1, S2, S3, S4, S5, S6, S7, T8, T9, K0, K1, GP, SP, FP, RA };

/* A branch whose delay slot is a load: the pair costs a branch and a load. */
static inline bool branch_load(CPUState *c, bool taken) {
    NC_POLL(c, NC_INSN_CYCLES + NC_LOAD_CYCLES);
    return taken;
}

bool nc_psx2_800397F4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10f0);
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x2c, R(RA));
    load_word(c, V0, R(S0) + 0x310);
    guest_nop(c);
    set_reg(c, V0, R(V1) - R(V0));
    set_reg(c, V0, (s32)R(V0) < 2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_800398FC;
    load_word(c, V0, R(S0) + 0x40);
    guest_nop(c);
    MEM_W32(R(S0) + 0x310, R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800398FC;
    load_word(c, A2, R(S0) + 0x48);
    guest_nop(c);
    if (guest_branch(c, R(A2) == 0))
        goto L_800398FC;
    load_byte(c, V0, R(A2));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800398FC;
    R(V0) = nc_lwl(c, R(A2) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A2), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A2) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A2) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x13, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x10, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x17, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x14, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    store_byte(c, R(SP) + 0x18, 0);
    R(A0) = R(SP) + 0x10;
    guest_call(c, 0x80043dd0, 0x80039880);
    set_reg(c, A1, R(V0));
    if (guest_branch(c, R(A1) == 0))
        goto L_800398FC;
    load_byte(c, V0, R(A1) + 0xa);
    guest_nop(c);
    R(A0) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800398FC;
    set_reg(c, A3, 0x1);
    set_reg(c, A2, 0x9);
L_800398A4:;
    load_word(c, V1, R(A1) + 0x1c);
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(A3)))
        goto L_800398C8;
    if (guest_branch(c, R(V1) != R(A2)))
        goto L_800398E8;
L_800398C8:;
    load_signed_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_800398FC;
    R(A1) = R(V0) - 0x1;
    guest_call(c, 0x80035258, 0x800398e0);
    guest_branch(c, true);
    goto L_800398FC;
L_800398E8:;
    load_byte(c, V0, R(A1) + 0xa);
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_800398A4;
L_800398FC:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_800399CC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A3, R(A0));
    R(A2) = 0x66660000;
    if (guest_branch(c, R(A3) == 0))
        goto L_80039AA8;
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0x10f0);
    load_word(c, V0, R(A3) + 0x318);
    load_word(c, V1, R(A3) + 0x300);
    load_word(c, A1, R(A3) + 0x318);
    set_reg(c, V0, R(A0) - R(V0));
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(A3) + 0x318);
    store_word(c, R(A3) + 0x300, R(V1));
    load_word(c, V1, R(A3) + 0x304);
    set_reg(c, V0, R(A0) - R(V0));
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(A3) + 0x318);
    set_reg(c, A2, R(A2) | 0x6667);
    store_word(c, R(A3) + 0x304, R(V1));
    load_word(c, V1, R(A3) + 0x334);
    set_reg(c, V0, R(A0) - R(V0));
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(A3) + 0x318);
    set_reg(c, A1, R(A0) - R(A1));
    store_word(c, R(A3) + 0x334, R(V1));
    load_word(c, V1, R(A3) + 0x338);
    set_reg(c, V0, R(A0) - R(V0));
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(A3) + 0x318);
    nc_mult(c, R(A1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(A3) + 0x338, R(V1));
    load_word(c, V1, R(A3) + 0x320);
    set_reg(c, V0, R(A0) - R(V0));
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(A3) + 0x320, R(V1));
    load_word(c, V1, R(A3) + 0x318);
    load_word(c, V0, R(A3) + 0x2fc);
    set_reg(c, V1, R(A0) - R(V1));
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(A3) + 0x318);
    set_reg(c, A1, (u32)((s32)R(A1) >> 31));
    store_word(c, R(A3) + 0x2fc, R(V0));
    load_word(c, V0, R(A3) + 0x31c);
    set_reg(c, A0, R(A0) - R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    store_word(c, R(A3) + 0x31c, R(V0));
    load_word(c, V0, R(A3) + 0x2c8);
    set_reg(c, V1, 0xfffffff7);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A3) + 0x2c8, R(V0));
    load_word(c, V0, R(A3) + 0x2f4);
    set_reg(c, T0, c->hi);
    set_reg(c, V1, (u32)((s32)R(T0) >> 3));
    set_reg(c, V1, R(V1) - R(A1));
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(A3) + 0x2f4, R(V0));
L_80039AA8:;
    guest_return(c);
    return true;
}

bool nc_psx2_80039AF0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A3, R(A0));
    load_word(c, V0, R(A3) + 0x30);
    guest_nop(c);
    R(A2) = 0x7fff0000;
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80039B50;
    load_word(c, A0, R(A3));
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0x10f0);
    load_word(c, V0, R(A0) + 0x24);
    load_word(c, V1, R(A0) + 0x18);
    set_reg(c, V0, R(A1) - R(V0));
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(A0) + 0x18, R(V1));
    load_word(c, V1, R(A3));
    guest_nop(c);
    load_word(c, A0, R(V1) + 0x24);
    load_word(c, V0, R(V1) + 0x20);
    set_reg(c, A1, R(A1) - R(A0));
    set_reg(c, V0, R(V0) + R(A1));
    store_word(c, R(V1) + 0x20, R(V0));
    load_word(c, V0, R(A3) + 0x30);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, V0, R(V0) & R(A2));
    store_word(c, R(A3) + 0x30, R(V0));
L_80039B50:;
    guest_return(c);
    return true;
}

bool nc_psx2_80039B58(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x28, R(RA));
    load_word(c, V1, R(A0) + 0x48);
    guest_nop(c);
    R(V0) = R(A1) << 3;
    if (guest_branch(c, R(V1) != 0))
        goto L_80039BA8;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_80039C30;
L_80039B78:;
    set_reg(c, A0, 0x51eb0000);
    load_half(c, V1, R(V1) + 0x2);
    set_reg(c, A0, R(A0) | 0x851f);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 4);
    nc_mult(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, A3, c->hi);
    set_reg(c, V1, (u32)((s32)R(A3) >> 5));
    R(V0) = R(V1) - R(V0);
    guest_branch(c, true);
    goto L_80039C30;
L_80039BA8:;
    set_reg(c, A2, R(V1) + R(V0));
    load_byte(c, V0, R(A2));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80039C30;
    }
    R(V0) = nc_lwl(c, R(A2) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A2), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A2) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A2) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x13, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x10, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x17, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x14, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    store_byte(c, R(SP) + 0x18, 0);
    R(A0) = R(SP) + 0x10;
    guest_call(c, 0x80043dd0, 0x80039be8);
    if (guest_branch(c, R(V0) == 0))
        goto L_80039C2C;
    load_byte(c, V1, R(V0) + 0xa);
    guest_nop(c);
    R(A0) = 0;
    if (guest_branch(c, (s32)R(V1) <= 0))
        goto L_80039C2C;
    set_reg(c, A2, 0xb);
    set_reg(c, A1, R(V1));
    load_word(c, V1, R(V0) + 0x1c);
L_80039C0C:;
    guest_nop(c);
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    R(A0) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == R(A2)))
        goto L_80039B78;
    set_reg(c, V0, (s32)R(A0) < (s32)R(A1));
    R(V1) = R(V1) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80039C0C;
L_80039C2C:;
    set_reg(c, V0, 0);
L_80039C30:;
    load_word(c, RA, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80039C40(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x30, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, A1, R(A1) << 2);
    store_word(c, R(SP) + 0x34, R(S1));
    set_reg(c, S1, R(A1) + R(S0));
    store_word(c, R(SP) + 0x40, R(RA));
    store_word(c, R(SP) + 0x3c, R(S3));
    store_word(c, R(SP) + 0x38, R(S2));
    load_word(c, V0, R(S1) + 0x4c);
    guest_nop(c);
    R(S2) = R(A3);
    if (guest_branch(c, R(V0) == 0))
        goto L_80039D44;
    set_reg(c, V0, R(A2) << 2);
    set_reg(c, S3, R(V0) + R(S0));
    load_word(c, A1, R(S3) + 0x4c);
    guest_nop(c);
    R(V0) = 0;
    if (guest_branch(c, R(A1) == 0))
        goto L_80039D48;
    load_word(c, A0, R(S0) + 0x20);
    R(A2) = R(SP) + 0x10;
    guest_call(c, 0x8003433c, 0x80039c98);
    load_word(c, A0, R(S0) + 0x20);
    load_word(c, A1, R(S1) + 0x4c);
    R(A2) = R(SP) + 0x20;
    guest_call(c, 0x8003433c, 0x80039ca8);
    R(A0) = R(S0);
    guest_call(c, 0x800472d8, 0x80039cb0);
    set_reg(c, S0, R(V0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    set_reg(c, S0, R(S0) + R(S2));
    R(A0) = R(S0);
    guest_call(c, 0x80035338, 0x80039cc4);
    set_reg(c, A0, R(S0));
    set_reg(c, S0, R(V0) << 16);
    R(S0) = (u32)((s32)R(S0) >> 16);
    guest_call(c, 0x8003531c, 0x80039cd4);
    load_word(c, V1, R(SP) + 0x10);
    guest_nop(c);
    nc_mult(c, R(V1), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, A2, c->lo);
    load_word(c, V1, R(SP) + 0x18);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, c->lo);
    load_word(c, V1, R(SP) + 0x20);
    guest_nop(c);
    nc_mult(c, R(V1), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    load_word(c, V1, R(SP) + 0x28);
    guest_nop(c);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(A2) - R(A1));
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80039D38;
    load_word(c, V0, R(S3) + 0x4c);
    guest_branch(c, true);
    goto L_80039D48;
L_80039D38:;
    load_word(c, V0, R(S1) + 0x4c);
    guest_branch(c, true);
    goto L_80039D48;
L_80039D44:;
    set_reg(c, V0, 0);
L_80039D48:;
    load_word(c, RA, R(SP) + 0x40);
    load_word(c, S3, R(SP) + 0x3c);
    load_word(c, S2, R(SP) + 0x38);
    load_word(c, S1, R(SP) + 0x34);
    load_word(c, S0, R(SP) + 0x30);
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}

bool nc_psx2_8003A21C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, T6, R(A0));
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) - 0x1628);
    set_reg(c, T5, R(V1) + R(A0));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V1, R(A0) + 0x30);
    set_reg(c, T8, R(V0) + R(V1));
    store_word(c, R(SP) + 0x18, R(RA));
    load_word(c, V0, R(T5));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A3D0;
    load_word(c, V0, R(A0));
    guest_nop(c);
    R(A1) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A3D0;
    set_reg(c, V1, R(A0));
L_8003A270:;
    load_word(c, V0, R(V1));
    guest_nop(c);
    R(T2) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A294;
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < 3);
    R(V1) = R(V1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A270;
    set_reg(c, T2, 0);
L_8003A294:;
    set_reg(c, V1, R(T5));
L_8003A298:;
    load_word(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A2B8;
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, (s32)R(T2) < 3);
    R(V1) = R(V1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A298;
L_8003A2B8:;
    if (guest_branch(c, R(A1) != R(T2)))
        goto L_8003A3D0;
    R(T3) = R(A0);
    if (guest_branch(c, (s32)R(T2) <= 0))
        goto L_8003A3C8;
    set_reg(c, V0, R(T2) << 2);
    set_reg(c, T7, R(V0) + R(T3));
L_8003A2D0:;
    load_word(c, V0, R(T3));
    guest_nop(c);
    load_byte(c, A1, R(V0) + 0x7);
    R(A0) = 0;
    if (guest_branch(c, (s32)R(T2) <= 0))
        goto L_8003A3B8;
    set_reg(c, V0, R(A1) << 2);
    set_reg(c, T4, R(T6) + R(V0));
    set_reg(c, T1, R(T3));
    set_reg(c, T0, R(T8));
    set_reg(c, V1, R(T5));
L_8003A2F8:;
    load_word(c, A2, R(V1));
    guest_nop(c);
    load_byte(c, V0, R(A2) + 0x7);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(A1)))
        goto L_8003A3A4;
    load_word(c, A3, R(T4) + 0x48);
    guest_nop(c);
    if (guest_branch(c, R(A3) == 0))
        goto L_8003A3A4;
    R(V0) = nc_lwl(c, R(T0) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(T0), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(T0) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(T0) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(A3) + 0x13, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A3) + 0x10, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(A3) + 0x17, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A3) + 0x14, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T1));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x10);
    guest_nop(c);
    store_word(c, R(A2) + 0x10, R(V0));
    load_word(c, V0, R(T1));
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    store_byte(c, R(A2) + 0x6, R(V0));
    store_word(c, R(A3) + 0x38, R(A2));
    load_byte(c, V0, R(A2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A390;
    load_byte(c, V0, R(A2) + 0x5);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2);
    MEM_W8(R(A2) + 0x5, (u8)R(V0));
    guest_branch(c, true);
    goto L_8003A3B8;
L_8003A390:;
    load_byte(c, V0, R(A2) + 0x5);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xfd);
    MEM_W8(R(A2) + 0x5, (u8)R(V0));
    guest_branch(c, true);
    goto L_8003A3B8;
L_8003A3A4:;
    set_reg(c, T0, R(T0) + 0x8);
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < (s32)R(T2));
    R(V1) = R(V1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A2F8;
L_8003A3B8:;
    set_reg(c, T3, R(T3) + 0x4);
    set_reg(c, V0, (s32)R(T3) < (s32)R(T7));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A2D0;
L_8003A3C8:;
    R(A0) = R(T6);
    guest_call(c, 0x8003a400, 0x8003a3d0);
L_8003A3D0:;
    load_word(c, RA, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8003A400(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A2, 0);
    set_reg(c, T0, 0x80);
    set_reg(c, A3, 0xffffff7f);
    set_reg(c, V1, R(A0));
    set_reg(c, A1, R(A0));
L_8003A414:;
    load_word(c, V0, R(A1) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A454;
    load_word(c, V0, R(V0) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A444;
    MEM_W16(R(V1) + 0x10c, (u16)R(T0));
    guest_branch(c, true);
    goto L_8003A454;
L_8003A444:;
    load_half(c, V0, R(V1) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(A3));
    store_half(c, R(V1) + 0x10c, R(V0));
L_8003A454:;
    set_reg(c, V1, R(V1) + 0x2);
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, V0, (s32)R(A2) < 48);
    R(A1) = R(A1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A414;
    load_byte(c, V0, R(A0) + 0x388);
    guest_nop(c);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A49C;
    load_word(c, V0, R(A0) + 0xdc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A49C;
    load_half(c, V0, R(A0) + 0x154);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xff7f);
    store_half(c, R(A0) + 0x154, R(V0));
L_8003A49C:;
    load_byte(c, V0, R(A0) + 0x388);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A4CC;
    load_word(c, V0, R(A0) + 0x100);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A4CC;
    load_half(c, V0, R(A0) + 0x166);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xff7f);
    store_half(c, R(A0) + 0x166, R(V0));
L_8003A4CC:;
    guest_return(c);
    return true;
}

bool nc_psx2_8003A4D4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, S1, R(A1));
    set_reg(c, V0, R(S1) << 2);
    store_word(c, R(SP) + 0x2c, R(S3));
    set_reg(c, S3, R(V0) + R(S0));
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x28, R(S2));
    load_word(c, A1, R(S3) + 0x4c);
    guest_nop(c);
    R(S2) = R(A2);
    if (guest_branch(c, R(A1) == 0))
        goto L_8003A5B4;
    load_word(c, A0, R(S0) + 0x20);
    R(A2) = R(SP) + 0x10;
    guest_call(c, 0x8003433c, 0x8003a518);
    if (guest_branch(c, R(S1) != R(S2)))
        goto L_8003A568;
    load_word(c, V0, R(S0) + 0x280);
    load_word(c, V1, R(SP) + 0x14);
    load_word(c, A0, R(S0) + 0x2dc);
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003A5B8;
    }
    load_word(c, V0, R(S3) + 0x4c);
    guest_nop(c);
    R(A0) = R(S2) << 1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A5B4;
    set_reg(c, A0, R(A0) + R(S0));
    load_half(c, V1, R(A0) + 0x10c);
    set_reg(c, V0, 0x1);
    set_reg(c, V1, R(V1) & 0xfffe);
    MEM_W16(R(A0) + 0x10c, (u16)R(V1));
    guest_branch(c, true);
    goto L_8003A5B8;
L_8003A568:;
    load_word(c, V0, R(S0) + 0x280);
    load_word(c, A0, R(SP) + 0x14);
    load_word(c, V1, R(S0) + 0x2dc);
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V1, R(V1) + 0x20);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) << 2;
        if (guest_branch(c, taken))
            goto L_8003A5B4;
    }
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    R(V1) = R(S2) << 1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A5B4;
    set_reg(c, V1, R(V1) + R(S0));
    load_half(c, V0, R(V1) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xfffe);
    store_half(c, R(V1) + 0x10c, R(V0));
L_8003A5B4:;
    set_reg(c, V0, 0);
L_8003A5B8:;
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S3, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8003A5D8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x2c, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, 0);
    store_word(c, R(SP) + 0x3c, R(S5));
    set_reg(c, S5, 0);
    set_reg(c, A1, R(S1));
    store_word(c, R(SP) + 0x40, R(RA));
    store_word(c, R(SP) + 0x38, R(S4));
    store_word(c, R(SP) + 0x34, R(S3));
    store_word(c, R(SP) + 0x30, R(S2));
L_8003A608:;
    load_word(c, V0, R(A1) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A634;
    load_half(c, V1, R(A0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1f20);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | 0x1;
        if (guest_branch(c, taken))
            goto L_8003A634;
    }
    store_half(c, R(A0) + 0x10c, R(V0));
    set_reg(c, S5, R(S5) + 0x1);
L_8003A634:;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < 48);
    R(A1) = R(A1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A608;
    load_word(c, V1, R(S1) + 0x2c8);
    set_reg(c, V0, 0x200000);
    set_reg(c, V0, R(V1) & R(V0));
    R(A1) = 0x2aaa0000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A7C8;
    set_reg(c, A1, R(A1) | 0xaaab);
    load_word(c, A0, R(S1) + 0x280);
    load_word(c, V1, R(S1) + 0x2dc);
    set_reg(c, V0, R(A0) - 0x200);
    set_reg(c, V1, R(V1) + R(V0));
    nc_mult(c, R(V1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S0, 0);
    set_reg(c, S4, 0);
    set_reg(c, S3, R(S1));
    set_reg(c, S2, R(S1));
    store_half(c, R(S1) + 0x2a0, 0);
    store_half(c, R(S1) + 0x29c, 0);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, A3, c->hi);
    set_reg(c, V0, (u32)((s32)R(A3) >> 2));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) - R(V0));
    store_word(c, R(S1) + 0x280, R(A0));
L_8003A6A4:;
    load_word(c, V0, R(S2) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A6E0;
    load_half(c, V0, R(S3) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A6E0;
    set_reg(c, A1, R(S0));
    R(A2) = R(S0);
    guest_call(c, 0x8003a4d4, 0x8003a6d4);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A6E0;
    set_reg(c, S4, R(S4) + 0x1);
L_8003A6E0:;
    set_reg(c, S3, R(S3) + 0x2);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < 48);
    R(S2) = R(S2) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A6A4;
    R(A2) = 0x800000;
    if (guest_branch(c, R(S4) == 0))
        goto L_8003A774;
    load_word(c, V1, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(A2));
    R(A1) = R(SP) + 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A774;
    load_signed_half(c, A0, R(S1) + 0x360);
    set_reg(c, V0, R(V1) | R(A2));
    MEM_W32(R(S1) + 0x2c8, R(V0));
    guest_call(c, 0x8001fbc8, 0x8003a720);
    load_word(c, V0, R(S1) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, -R(V0));
    store_half(c, R(SP) + 0x20, R(V0));
    load_half(c, V0, R(SP) + 0x18);
    load_word(c, V1, R(S1) + 0x284);
    set_reg(c, V0, -R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    store_half(c, R(SP) + 0x22, R(V0));
    store_half(c, R(SP) + 0x24, R(V1));
    load_byte(c, V0, R(S1) + 0x388);
    set_reg(c, A1, 0x800d0000);
    load_signed_half(c, A1, R(A1) + 0x7c54);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) + 0x4a84);
    set_reg(c, A0, R(SP) + 0x20);
    MEM_W16(R(SP) + 0x26, (u16)R(V0));
    guest_call(c, 0x800349c4, 0x8003a774);
L_8003A774:;
    load_word(c, V0, R(S1) + 0x280);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) > 0))
        goto L_8003A78C;
    if (guest_branch(c, R(S4) != R(S5)))
        goto L_8003A7FC;
L_8003A78C:;
    load_word(c, V1, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1);
    MEM_W32(R(S1) + 0x280, 0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A7A8;
    R(V0) = 0x80000;
    guest_branch(c, true);
    goto L_8003A7BC;
L_8003A7A8:;
    set_reg(c, A0, R(S1));
    R(A1) = 0xffffffff;
    guest_call(c, 0x80052b80, 0x8003a7b4);
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, 0x10000000);
L_8003A7BC:;
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S1) + 0x2c8, R(V0));
    guest_branch(c, true);
    goto L_8003A7FC;
L_8003A7C8:;
    set_reg(c, V0, 0x20000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4000;
        if (guest_branch(c, taken))
            goto L_8003A7FC;
    }
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A7FC;
    set_reg(c, A1, 0x13);
    R(A2) = 0xf;
    guest_call(c, 0x8003a4d4, 0x8003a7ec);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0x12);
    R(A2) = 0xe;
    guest_call(c, 0x8003a4d4, 0x8003a7fc);
L_8003A7FC:;
    load_word(c, RA, R(SP) + 0x40);
    load_word(c, S5, R(SP) + 0x3c);
    load_word(c, S4, R(SP) + 0x38);
    load_word(c, S3, R(SP) + 0x34);
    load_word(c, S2, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}

bool nc_psx2_8003A8C0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, S1, R(A1));
    set_reg(c, A1, R(A2));
    set_reg(c, A2, R(A3));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S3));
    store_word(c, R(SP) + 0x20, R(S2));
    load_signed_half(c, S3, R(S0) + 0x350);
    load_signed_half(c, V0, R(S0) + 0x35e);
    load_half(c, V1, R(S1) + 0x4);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S3));
    MEM_W16(R(S0) + 0x360, (u16)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003ABF8;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AC3C;
    load_signed_half(c, V0, R(S0) + 0x344);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A934;
    load_signed_half(c, V0, R(S0) + 0x350);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AC3C;
L_8003A934:;
    set_reg(c, A0, R(S0));
    R(A3) = R(S3);
    guest_call(c, 0x8003ef58, 0x8003a940);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A964;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x400);
    MEM_W32(R(S0) + 0x2c8, R(V0));
    guest_call(c, 0x80039910, 0x8003a95c);
    MEM_W16(R(S0) + 0x35e, (u16)R(S3));
    guest_branch(c, true);
    goto L_8003AC40;
L_8003A964:;
    load_word(c, V1, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(V1) < 0;
        if (guest_branch(c, taken))
            goto L_8003AA70;
    }
    set_reg(c, A0, R(V0) << 5);
    load_signed_half(c, V0, R(S1) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V0, (s32)R(V0) < (s32)R(S3));
    R(S2) = 0x80000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AA24;
    set_reg(c, A0, 0xfffd0000);
    set_reg(c, A0, R(A0) | 0xffff);
    set_reg(c, V1, 0xfffe0000);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, R(V1) | 0xffff);
    store_half(c, R(S0) + 0x340, 0);
    set_reg(c, V0, R(V0) & R(A0));
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V0, R(V0) | 0x400);
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
    load_signed_half(c, V0, R(S1) + 0x8);
    set_reg(c, A0, R(S0));
    MEM_W32(R(S0) + 0x2dc, R(V0));
    guest_call(c, 0x80039910, 0x8003a9d8);
    load_word(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S2));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x20;
        if (guest_branch(c, taken))
            goto L_8003AC40;
    }
    store_half(c, R(S0) + 0x340, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x20000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_word(c, V0, R(S1));
    set_reg(c, V1, 0x40000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AC40;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x8003aa1c);
    guest_branch(c, true);
    goto L_8003AC40;
L_8003AA24:;
    set_reg(c, A0, 0xfffd0000);
    set_reg(c, A0, R(A0) | 0xffff);
    load_half(c, V0, R(S1) + 0xc);
    load_word(c, V1, R(S0) + 0x2c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) + 0x4168);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(S0) + 0x2c8, R(V1));
    store_word(c, R(S0) + 0x2e0, R(V0));
    load_word(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S2));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x20000;
        if (guest_branch(c, taken))
            goto L_8003AA6C;
    }
    set_reg(c, V0, R(V1) | R(V0));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_8003AA6C:;
    load_word(c, V1, R(S1));
L_8003AA70:;
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1000);
    R(S2) = 0x10000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AC3C;
    set_reg(c, V0, R(V1) & R(S2));
    set_reg(c, V0, R(V0) != 0);
    load_signed_half(c, V1, R(S1) + 0xa);
    set_reg(c, A0, R(V0) << 5);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(S3));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AB20;
    load_signed_half(c, V0, R(S0) + 0x35e);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(V1) = 0xfffd0000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AB20;
    set_reg(c, V1, R(V1) | 0xffff);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, A0, 0x10000);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, A0, R(A0) | 0x400);
    store_half(c, R(S0) + 0x340, 0);
    set_reg(c, V0, R(V0) | R(A0));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
    load_signed_half(c, V0, R(S1) + 0xa);
    set_reg(c, A0, R(S0));
    MEM_W32(R(S0) + 0x2dc, R(V0));
    guest_call(c, 0x80039910, 0x8003aaf8);
    load_word(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S2));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x20;
        if (guest_branch(c, taken))
            goto L_8003AC3C;
    }
    store_half(c, R(S0) + 0x340, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x20000);
    R(V0) = R(V0) | R(V1);
    guest_branch(c, true);
    goto L_8003AB78;
L_8003AB20:;
    load_signed_half(c, V1, R(S0) + 0x35e);
    load_signed_half(c, V0, R(S1) + 0xa);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A0) = 0xfffd0000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003ABA0;
    set_reg(c, A0, R(A0) | 0xffff);
    load_half(c, V0, R(S1) + 0xe);
    load_word(c, V1, R(S0) + 0x2c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) + 0x4168);
    set_reg(c, A0, R(V1) & R(A0));
    store_word(c, R(S0) + 0x2c8, R(A0));
    store_word(c, R(S0) + 0x2e0, R(V0));
    load_word(c, V0, R(S1));
    set_reg(c, V1, 0x10000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x20000;
        if (guest_branch(c, taken))
            goto L_8003AC3C;
    }
    set_reg(c, V0, R(A0) | R(V0));
L_8003AB78:;
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_word(c, V0, R(S1));
    set_reg(c, V1, 0x8000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AC3C;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x8003ab98);
    MEM_W16(R(S0) + 0x35e, (u16)R(S3));
    guest_branch(c, true);
    goto L_8003AC40;
L_8003ABA0:;
    set_reg(c, V1, 0xfffd0000);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
    load_word(c, V0, R(S1));
    set_reg(c, V1, 0x10000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x20000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003ABEC;
    set_reg(c, V0, 0x20);
    store_half(c, R(S0) + 0x340, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_8003ABEC:;
    load_word(c, V0, R(S0) + 0x2c8);
    R(V0) = R(V0) | 0x400;
    guest_branch(c, true);
    goto L_8003AC38;
L_8003ABF8:;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AC3C;
    load_signed_half(c, V0, R(S0) + 0x344);
    guest_nop(c);
    R(V1) = 0xfffd0000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AC2C;
    load_signed_half(c, V0, R(S0) + 0x350);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AC3C;
L_8003AC2C:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
L_8003AC38:;
    store_word(c, R(S0) + 0x2c8, R(V0));
L_8003AC3C:;
    store_half(c, R(S0) + 0x35e, R(S3));
L_8003AC40:;
    load_word(c, RA, R(SP) + 0x28);
    load_word(c, S3, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_8003AED0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S1));
    load_word(c, V0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003B1BC;
    load_signed_half(c, S1, R(S0) + 0x3aa);
    guest_nop(c);
    R(V0) = R(S1) << 1;
    if (guest_branch(c, R(S1) != 0))
        goto L_8003B000;
    set_reg(c, A0, 0x800000);
    load_word(c, V1, R(S0) + 0x27c);
    set_reg(c, V0, 0x4000);
    store_half(c, R(S0) + 0x3ac, R(V0));
    store_half(c, R(S0) + 0x3ae, R(V0));
    set_reg(c, V0, 0xffff8000);
    store_half(c, R(S0) + 0x3b0, R(V0));
    load_word(c, V0, R(S0) + 0x284);
    set_reg(c, A0, R(A0) | 0x8080);
    store_half(c, R(S0) + 0x3b2, 0);
    store_word(c, R(S0) + 0x3b4, R(A0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    store_half(c, R(S0) + 0x3a4, R(V1));
    load_word(c, V1, R(S0) + 0x2dc);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_half(c, R(S0) + 0x3a8, R(V0));
    load_word(c, V0, R(S0) + 0x2d0);
    set_reg(c, V1, -R(V1));
    store_half(c, R(S0) + 0x3a6, R(V1));
    set_reg(c, V1, 0x20000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xe;
        if (guest_branch(c, taken))
            goto L_8003AF6C;
    }
    MEM_W16(R(S0) + 0x3aa, (u16)R(V0));
    guest_branch(c, true);
    goto L_8003AFE0;
L_8003AF6C:;
    set_reg(c, V0, 0xd);
    store_half(c, R(S0) + 0x3aa, R(V0));
    R(A0) = 0x7f;
    guest_call(c, 0x8001a6c8, 0x8003af7c);
    set_reg(c, A1, 0);
    R(A2) = R(V0);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003AF8C;
    set_reg(c, A2, -R(A2));
L_8003AF8C:;
    set_reg(c, V0, (s32)R(S1) < (s32)R(A2));
    R(A0) = 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AFE0;
    set_reg(c, T0, 0xe);
    set_reg(c, A3, 0x800d0000);
    set_reg(c, A3, R(A3) - 0x3f64);
    set_reg(c, V1, R(A3) + 0x2);
L_8003AFA8:;
    load_half(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AFBC;
    store_half(c, R(S0) + 0x3aa, R(A0));
L_8003AFBC:;
    set_reg(c, A0, R(A0) + 0x1);
    R(V1) = R(V1) + 0x2;
    if (guest_branch(c, R(A0) != R(T0)))
        goto L_8003AFD0;
    set_reg(c, V1, R(A3) + 0x2);
    set_reg(c, A0, 0x1);
L_8003AFD0:;
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < (s32)R(A2));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AFA8;
L_8003AFE0:;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c74);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8003aff8);
    guest_branch(c, true);
    goto L_8003B1BC;
L_8003B000:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) - 0x3efe);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S1, R(AT) - 0xe7c);
    guest_nop(c);
    R(V1) = 0x40000000;
    if (guest_branch(c, R(S1) == 0))
        goto L_8003B1BC;
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003B054;
    load_signed_half(c, V0, R(S0) + 0x3a6);
    load_word(c, A0, R(S0) + 0x2dc);
    set_reg(c, V1, -R(V0));
    R(V1) = R(V1) - 0x50;
    guest_branch(c, true);
    goto L_8003B064;
L_8003B054:;
    load_signed_half(c, V0, R(S0) + 0x3a6);
    load_word(c, A0, R(S0) + 0x2dc);
    set_reg(c, V1, -R(V0));
    set_reg(c, V1, R(V1) - 0xa0);
L_8003B064:;
    set_reg(c, V1, R(V1) - R(A0));
    R(A0) = R(V0);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003B074;
    set_reg(c, V1, R(V1) + 0x3);
L_8003B074:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(A0) + R(V0));
    store_half(c, R(S0) + 0x3a6, R(V0));
    load_word(c, V0, R(S0) + 0x3b4);
    guest_nop(c);
    store_word(c, R(S1) + 0x28, R(V0));
    load_half(c, V0, R(S0) + 0x3a4);
    load_word(c, V1, R(S1) + 0x4);
    set_reg(c, V0, -R(V0));
    store_half(c, R(V1) + 0x10, R(V0));
    load_word(c, V1, R(S1) + 0x4);
    load_half(c, V0, R(S0) + 0x3a6);
    guest_nop(c);
    store_half(c, R(V1) + 0x12, R(V0));
    load_word(c, V1, R(S1) + 0x4);
    load_half(c, V0, R(S0) + 0x3a8);
    guest_nop(c);
    store_half(c, R(V1) + 0x14, R(V0));
    load_word(c, V1, R(S1) + 0x4);
    load_signed_half(c, V0, R(S0) + 0x3ac);
    guest_nop(c);
    store_word(c, R(V1) + 0x40, R(V0));
    load_word(c, V1, R(S1) + 0x4);
    load_signed_half(c, V0, R(S0) + 0x3ae);
    set_reg(c, A0, R(S1));
    store_word(c, R(V1) + 0x44, R(V0));
    load_word(c, V1, R(S1) + 0x4);
    load_signed_half(c, V0, R(S0) + 0x3b0);
    set_reg(c, A1, R(S0) + 0x3ac);
    store_word(c, R(V1) + 0x48, R(V0));
    load_signed_half(c, A3, R(S0) + 0x3b2);
    R(A2) = R(S0) + 0x3b4;
    guest_call(c, 0x80029498, 0x8003b0f8);
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) + 0x7668);
    store_half(c, R(S0) + 0x3b2, R(V0));
    load_word(c, A0, R(S1) + 0x4);
    R(A2) = R(A1) + 0x40;
    guest_call(c, 0x800266f4, 0x8003b110);
    set_reg(c, A0, R(S1));
    load_word(c, A1, R(A0) + 0x4);
    load_word(c, A2, R(S0) + 0x2c4);
    R(A3) = 0x1;
    guest_call(c, 0x80028a70, 0x8003b124);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    guest_nop(c);
    R(V1) = 0x40000;
    if (guest_branch(c, R(A0) == 0))
        goto L_8003B1BC;
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003B1BC;
    load_word(c, V0, R(A0) + 0x27c);
    load_signed_half(c, V1, R(S0) + 0x3a4);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(A0) + 0x284);
    load_signed_half(c, V1, R(S0) + 0x3a8);
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(A1) + R(V1));
    set_reg(c, V0, (s32)R(V0) < 16384);
    R(A1) = 0x2fff;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003B1BC;
    set_reg(c, A2, 0x2);
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c76);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8003b1a0);
    R(A0) = R(S0);
    guest_call(c, 0x8003ddbc, 0x8003b1a8);
    set_reg(c, V1, 0xffff0000);
    load_word(c, V0, R(S0) + 0x2d0);
    set_reg(c, V1, R(V1) | 0x7fff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2d0, R(V0));
L_8003B1BC:;
    load_word(c, RA, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_8003B1D4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) + 0x7630);
    load_word(c, V0, R(A0));
    load_signed_half(c, T1, R(A1));
    set_reg(c, T0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(T1) - R(T0));
    R(A2) = R(V0);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003B1F8;
    set_reg(c, A2, -R(A2));
L_8003B1F8:;
    load_word(c, V0, R(A0) + 0x8);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7634);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, A3, R(V0) + R(V1));
    R(V1) = R(A3);
    if (guest_branch(c, (s32)R(A3) >= 0))
        goto L_8003B218;
    set_reg(c, V1, -R(V1));
L_8003B218:;
    set_reg(c, V0, (s32)R(A2) < 65);
    R(A1) = R(A1) + 0xb8;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003B230;
    set_reg(c, V0, (s32)R(V1) < 65);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003B2B8;
    }
L_8003B230:;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x76e0);
    set_reg(c, A2, R(T0) - R(T1));
    nc_mult(c, R(A2), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x76d8);
    set_reg(c, V1, R(A3));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    set_reg(c, V0, R(A0) - R(A3));
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V0) = (u32)((s32)R(V0) >> 8);
        if (guest_branch(c, taken))
            goto L_8003B274;
    }
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, (s32)R(V0) < 513);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8003B2B8;
    }
L_8003B274:;
    load_word(c, V0, R(A1) + 0x8);
    guest_nop(c);
    nc_mult(c, R(A2), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    load_word(c, V0, R(A1));
    guest_nop(c);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(A0) - R(V1));
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = (u32)((s32)R(V0) >> 8);
        if (guest_branch(c, taken))
            goto L_8003B2B4;
    }
    set_reg(c, V0, (s32)R(V0) < 513);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003B2B8;
    }
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8003B2B8;
L_8003B2B4:;
    set_reg(c, V0, 0);
L_8003B2B8:;
    guest_return(c);
    return true;
}

bool nc_psx2_8003B5D8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0xa0);
    store_word(c, R(SP) + 0x98, R(RA));
    store_word(c, R(SP) + 0x94, R(S3));
    store_word(c, R(SP) + 0x90, R(S2));
    store_word(c, R(SP) + 0x8c, R(S1));
    store_word(c, R(SP) + 0x88, R(S0));
    load_word(c, V0, R(A0) + 0x2e0);
    load_word(c, V1, R(SP) + 0xb0);
    load_word(c, S3, R(SP) + 0xb4);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x93c);
    guest_nop(c);
    MEM_W32(R(SP) + 0x74, R(V0));
    if (guest_branch(c, R(A0) == 0))
        goto L_8003B918;
    load_word(c, S0, R(A0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_8003B918;
    load_word(c, V0, R(S0) + 0x38);
    guest_nop(c);
    load_word(c, S2, R(V0) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(S2) == 0))
        goto L_8003B918;
    load_word(c, V0, R(V0) + 0x8);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 16;
        if (guest_branch(c, taken))
            goto L_8003B918;
    }
    store_half(c, R(SP) + 0x50, 0);
    store_half(c, R(SP) + 0x58, 0);
    store_half(c, R(SP) + 0x60, 0);
    store_half(c, R(SP) + 0x68, 0);
    load_signed_half(c, V1, R(A3));
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) - R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003B670;
    set_reg(c, V0, R(V0) + 0xf);
L_8003B670:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V0, R(V1) + R(V0));
    set_reg(c, V1, R(V0) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 21));
    store_half(c, R(A3), R(V0));
    store_half(c, R(SP) + 0x64, R(V1));
    store_half(c, R(SP) + 0x54, R(V1));
    store_half(c, R(SP) + 0x5a, R(V1));
    store_half(c, R(SP) + 0x52, R(V1));
    load_half(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 21));
    set_reg(c, V0, -R(V0));
    store_half(c, R(SP) + 0x6c, R(V0));
    store_half(c, R(SP) + 0x5c, R(V0));
    store_half(c, R(SP) + 0x6a, R(V0));
    store_half(c, R(SP) + 0x62, R(V0));
    load_word(c, V0, R(A1));
    set_reg(c, A0, R(A0) + 0x20);
    store_half(c, R(S0) + 0x12, R(A2));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, -R(V0));
    store_half(c, R(S0) + 0x10, R(V0));
    load_word(c, V0, R(A1) + 0x8);
    set_reg(c, A1, R(SP) + 0x30);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    MEM_W16(R(S0) + 0x14, (u16)R(V0));
    guest_call(c, 0x8007a7a0, 0x8003b6e4);
    set_reg(c, T1, 0x800d0000);
    set_reg(c, T1, R(T1) + 0x76a8);
    load_word(c, T4, R(T1));
    load_word(c, T5, R(T1) + 0x4);
    gte_write_ctrl(c, 8, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 9, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T1) + 0x8);
    load_word(c, T5, R(T1) + 0xc);
    load_word(c, T6, R(T1) + 0x10);
    gte_write_ctrl(c, 10, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 11, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 12, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, 0x800d0000);
    set_reg(c, T1, R(T1) + 0x7668);
    load_word(c, T4, R(T1));
    load_word(c, T5, R(T1) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T1) + 0x8);
    load_word(c, T5, R(T1) + 0xc);
    load_word(c, T6, R(T1) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T1) + 0x14);
    load_word(c, T5, R(T1) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(T1) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S0) + 0x10);
    gte_write_data(c, 0, MEM_R32(R(A0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(A0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S1, R(SP) + 0x70);
    MEM_W32(R(S1), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A1, R(SP) + 0x70);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xef8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A1) - R(V1);
        if (guest_branch(c, taken))
            goto L_8003B7C4;
    }
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x70, R(V0));
    set_reg(c, V0, R(SP) + 0x74);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T1, R(SP) + 0x70);
    guest_nop(c);
    gte_write_data(c, 8, R(T1));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
L_8003B7C4:;
    set_reg(c, A1, R(S0) + 0x2c);
    R(A2) = R(S1);
    guest_call(c, 0x8007a530, 0x8003b7d0);
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) + 0x7668);
    set_reg(c, A1, R(SP) + 0x30);
    set_reg(c, S0, R(S0) + 0x18);
    R(A2) = R(S0);
    guest_call(c, 0x8007a0e0, 0x8003b7e8);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x8003b7f0);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8003b7f8);
    set_reg(c, A0, R(SP) + 0x58);
    set_reg(c, A1, R(SP) + 0x68);
    set_reg(c, A2, R(SP) + 0x50);
    set_reg(c, V0, R(SP) + 0x78);
    store_word(c, R(SP) + 0x24, R(V0));
    set_reg(c, V0, R(SP) + 0x7c);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, A3, R(SP) + 0x60);
    store_word(c, R(SP) + 0x20, R(S1));
    store_word(c, R(SP) + 0x28, R(V0));
    set_reg(c, V0, R(V1) + 0x8);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, R(V1) + 0x10);
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(V1) + 0x18);
    set_reg(c, V1, R(V1) + 0x20);
    store_word(c, R(SP) + 0x18, R(V0));
    MEM_W32(R(SP) + 0x1c, R(V1));
    guest_call(c, 0x8007a6a0, 0x8003b848);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x200;
        if (guest_branch(c, taken))
            goto L_8003B918;
    }
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xfc0);
    guest_nop(c);
    R(A3) = 0xff0000;
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8003B918;
    load_word(c, V0, R(SP) + 0x78);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xee0);
    load_word(c, V1, R(SP) + 0x74);
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x78, R(V0));
    store_word(c, R(A0) + 0x4, R(V1));
    load_byte(c, V0, R(S2) + 0x3);
    guest_nop(c);
    store_byte(c, R(A0) + 0x7, R(V0));
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    load_word(c, V0, R(S2) + 0x4);
    guest_nop(c);
    store_word(c, R(A1) + 0xc, R(V0));
    load_word(c, V0, R(S2) + 0x8);
    set_reg(c, A3, R(A3) | 0xffff);
    store_word(c, R(A1) + 0x14, R(V0));
    load_half(c, V0, R(S2) + 0xc);
    set_reg(c, T0, 0xff000000);
    store_half(c, R(A1) + 0x1c, R(V0));
    load_half(c, V0, R(S2) + 0x10);
    set_reg(c, V1, R(A1) + 0x28);
    store_half(c, R(A1) + 0x24, R(V0));
    load_word(c, A0, R(SP) + 0x78);
    load_word(c, A2, R(A1));
    set_reg(c, A0, R(A0) << 2);
    set_reg(c, A0, R(A0) + R(S3));
    load_word(c, V0, R(A0));
    set_reg(c, A2, R(A2) & R(T0));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xee0, R(V1));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, A2, R(A2) | R(V0));
    store_word(c, R(A1), R(A2));
    set_reg(c, A1, R(A1) & R(A3));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xfc0);
    load_word(c, V1, R(A0));
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V1, R(V1) & R(T0));
    set_reg(c, V1, R(V1) | R(A1));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xfc0, R(V0));
    store_word(c, R(A0), R(V1));
L_8003B918:;
    load_word(c, RA, R(SP) + 0x98);
    load_word(c, S3, R(SP) + 0x94);
    load_word(c, S2, R(SP) + 0x90);
    load_word(c, S1, R(SP) + 0x8c);
    load_word(c, S0, R(SP) + 0x88);
    set_reg(c, SP, R(SP) + 0xa0);
    guest_return(c);
    return true;
}

bool nc_psx2_8003B938(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x70);
    store_word(c, R(SP) + 0x64, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x6c, R(RA));
    store_word(c, R(SP) + 0x68, R(S2));
    store_word(c, R(SP) + 0x60, R(S0));
    load_half(c, V0, R(S1) + 0x10e);
    load_word(c, V1, R(S1) + 0x40);
    load_word(c, S0, R(S1) + 0x50);
    set_reg(c, V0, R(V0) & 0xfff7);
    store_half(c, R(S1) + 0x10e, R(V0));
    load_word(c, V0, R(V1) + 0x10);
    set_reg(c, V1, 0x80000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BAF8;
    load_word(c, V1, R(S1));
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_8003BAF8;
    load_word(c, V0, R(V1) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BAF8;
    load_word(c, V0, R(V1) + 0x50);
    guest_nop(c);
    R(A0) = R(SP) + 0x20;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BAF8;
    load_word(c, V0, R(S1) + 0x280);
    guest_nop(c);
    store_word(c, R(SP) + 0x24, R(V0));
    load_word(c, V0, R(S1) + 0x280);
    guest_nop(c);
    store_word(c, R(SP) + 0x34, R(V0));
    load_word(c, V0, R(S1) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, -R(V0));
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(S1) + 0x284);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, -R(V0));
    store_word(c, R(SP) + 0x30, R(V0));
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x284);
    set_reg(c, A1, 0x4);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    MEM_W32(R(SP) + 0x38, R(V0));
    guest_call(c, 0x800250b0, 0x8003ba1c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003BAF8;
    R(A1) = R(SP) + 0x10;
    guest_call(c, 0x80034828, 0x8003ba2c);
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_word(c, A0, R(V0) + 0x50);
    R(A1) = R(SP) + 0x18;
    guest_call(c, 0x80034828, 0x8003ba40);
    load_signed_half(c, V1, R(SP) + 0x18);
    load_signed_half(c, A0, R(SP) + 0x10);
    load_signed_half(c, V0, R(SP) + 0x1c);
    load_signed_half(c, A1, R(SP) + 0x14);
    set_reg(c, A0, R(A0) - R(V1));
    R(A1) = R(V0) - R(A1);
    guest_call(c, 0x80047684, 0x8003ba5c);
    set_reg(c, S2, R(V0) << 4);
    R(A0) = R(S1);
    guest_call(c, 0x800472d8, 0x8003ba68);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S0, R(S2) - R(V0));
    set_reg(c, S0, R(S0) & 0xffff);
    set_reg(c, V0, (s32)R(S0) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_8003BA90;
    }
    set_reg(c, V0, (s32)R(S0) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_8003BA94;
    }
L_8003BA90:;
    set_reg(c, S0, R(S0) + R(V0));
L_8003BA94:;
    set_reg(c, S0, R(S0) & 0xffff);
    set_reg(c, V0, R(S0) - 0x4001);
    set_reg(c, V0, R(V0) < 0x7fff);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x8000;
        if (guest_branch(c, taken))
            goto L_8003BACC;
    }
    set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
    R(S0) = 0x4000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BAB8;
    set_reg(c, S0, 0xc000);
L_8003BAB8:;
    R(A0) = R(S1);
    guest_call(c, 0x800472d8, 0x8003bac0);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S2, R(S0) + R(V0));
L_8003BACC:;
    set_reg(c, V0, 0x4000);
    set_reg(c, AT, 0x800a0000);
    store_word(c, R(AT) - 0x4d58, R(V0));
    set_reg(c, AT, 0x800a0000);
    store_word(c, R(AT) - 0x4d54, R(V0));
    set_reg(c, AT, 0x800a0000);
    store_word(c, R(AT) - 0x4d50, R(S2));
    load_half(c, V0, R(S1) + 0x10e);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x8);
    store_half(c, R(S1) + 0x10e, R(V0));
L_8003BAF8:;
    load_word(c, RA, R(SP) + 0x6c);
    load_word(c, S2, R(SP) + 0x68);
    load_word(c, S1, R(SP) + 0x64);
    load_word(c, S0, R(SP) + 0x60);
    set_reg(c, SP, R(SP) + 0x70);
    guest_return(c);
    return true;
}

bool nc_psx2_8003BB14(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x110);
    store_word(c, R(SP) + 0x100, R(S6));
    set_reg(c, S6, 0x800d0000);
    load_word(c, S6, R(S6) - 0x92c);
    store_word(c, R(SP) + 0xf4, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0xec, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x104, R(S7));
    set_reg(c, S7, R(A2));
    store_word(c, R(SP) + 0x108, R(RA));
    store_word(c, R(SP) + 0xfc, R(S5));
    store_word(c, R(SP) + 0xf8, R(S4));
    store_word(c, R(SP) + 0xf0, R(S2));
    MEM_W32(R(SP) + 0xe8, R(S0));
    if (guest_branch(c, R(S6) == 0))
        goto L_8003C094;
    load_byte(c, A1, R(S3) + 0x393);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_8003C094;
    load_byte(c, V0, R(S3) + 0x394);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C094;
    load_byte(c, A2, R(S3) + 0x395);
    guest_nop(c);
    if (guest_branch(c, R(A2) == 0))
        goto L_8003C094;
    load_byte(c, V0, R(S3) + 0x396);
    guest_nop(c);
    R(A1) = R(A1) - 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C094;
    set_reg(c, A2, R(A2) - 0x1);
    R(A3) = 0;
    guest_call(c, 0x80039c40, 0x8003bba0);
    set_reg(c, A1, R(V0));
    if (guest_branch(c, R(A1) == 0))
        goto L_8003C094;
    load_byte(c, V0, R(S3) + 0x393);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(S3) + R(V0));
    load_word(c, V0, R(V0) + 0x48);
    guest_nop(c);
    if (guest_branch(c, R(A1) != R(V0)))
        goto L_8003BBE4;
    load_word(c, A0, R(S3) + 0x20);
    R(A2) = R(SP) + 0x50;
    guest_call(c, 0x8003433c, 0x8003bbd8);
    load_byte(c, V0, R(S3) + 0x396);
    guest_branch(c, true);
    goto L_8003BC04;
L_8003BBE4:;
    load_byte(c, V0, R(S3) + 0x395);
    load_word(c, A0, R(S3) + 0x20);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(S3) + R(V0));
    load_word(c, A1, R(V0) + 0x48);
    R(A2) = R(SP) + 0x50;
    guest_call(c, 0x8003433c, 0x8003bc00);
    load_byte(c, V0, R(S3) + 0x394);
L_8003BC04:;
    load_word(c, A0, R(S3) + 0x20);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(S3) + R(V0));
    load_word(c, A1, R(V0) + 0x48);
    R(A2) = R(SP) + 0x60;
    guest_call(c, 0x8003433c, 0x8003bc1c);
    R(A0) = R(S3);
    guest_call(c, 0x800472d8, 0x8003bc24);
    set_reg(c, S0, R(V0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    R(A0) = R(S0);
    guest_call(c, 0x8003531c, 0x8003bc34);
    set_reg(c, A0, R(S0));
    set_reg(c, S0, R(V0) << 16);
    R(S0) = (u32)((s32)R(S0) >> 16);
    guest_call(c, 0x80035338, 0x8003bc44);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, A1, R(SP) + 0x60);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(A1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T2, c->lo);
    load_word(c, A2, R(SP) + 0x68);
    guest_nop(c);
    nc_mult(c, R(A2), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    load_word(c, A0, R(SP) + 0x50);
    guest_nop(c);
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    load_word(c, V1, R(SP) + 0x58);
    guest_nop(c);
    nc_mult(c, R(V1), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T4, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A1), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, c->lo);
    store_half(c, R(SP) + 0x30, 0);
    store_half(c, R(SP) + 0x38, 0);
    nc_mult(c, R(A2), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(SP) + 0x40, 0);
    store_half(c, R(SP) + 0x48, 0);
    set_reg(c, V0, R(T2) - R(A3));
    set_reg(c, V0, (u32)((s32)R(V0) >> 14));
    store_word(c, R(SP) + 0x88, R(V0));
    set_reg(c, V0, R(T0) - R(T4));
    set_reg(c, V0, (u32)((s32)R(V0) >> 14));
    store_word(c, R(SP) + 0x78, R(V0));
    set_reg(c, V0, R(T1) + R(A0));
    set_reg(c, A0, (u32)((s32)R(V0) >> 14));
    store_word(c, R(SP) + 0x70, R(A0));
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(A1) + R(V1));
    set_reg(c, V1, (u32)((s32)R(V0) >> 14));
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    MEM_W32(R(SP) + 0x80, R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BD28;
    load_half(c, V0, R(S3) + 0x36a);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(A0));
    store_half(c, R(SP) + 0x44, R(V0));
    store_half(c, R(SP) + 0x34, R(V0));
    load_half(c, V0, R(S3) + 0x36a);
    R(V0) = R(V1) - R(V0);
    guest_branch(c, true);
    goto L_8003BD48;
L_8003BD28:;
    load_half(c, V0, R(S3) + 0x36a);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(SP) + 0x44, R(V0));
    store_half(c, R(SP) + 0x34, R(V0));
    load_half(c, V0, R(S3) + 0x36a);
    guest_nop(c);
    set_reg(c, V0, R(A0) - R(V0));
L_8003BD48:;
    store_half(c, R(SP) + 0x4c, R(V0));
    store_half(c, R(SP) + 0x3c, R(V0));
    load_word(c, A0, R(SP) + 0x78);
    load_word(c, V1, R(SP) + 0x88);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BD88;
    load_half(c, V0, R(S3) + 0x368);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(A0));
    store_half(c, R(SP) + 0x3a, R(V0));
    store_half(c, R(SP) + 0x32, R(V0));
    load_half(c, V0, R(S3) + 0x368);
    R(V0) = R(V1) - R(V0);
    guest_branch(c, true);
    goto L_8003BDA8;
L_8003BD88:;
    load_half(c, V0, R(S3) + 0x368);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(SP) + 0x3a, R(V0));
    store_half(c, R(SP) + 0x32, R(V0));
    load_half(c, V0, R(S3) + 0x368);
    guest_nop(c);
    set_reg(c, V0, R(A0) - R(V0));
L_8003BDA8:;
    store_half(c, R(SP) + 0x4a, R(V0));
    store_half(c, R(SP) + 0x42, R(V0));
    load_word(c, S4, R(S6) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S4) == 0))
        goto L_8003C094;
    load_word(c, V0, R(S4) + 0x38);
    guest_nop(c);
    load_word(c, S5, R(V0) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(S5) == 0))
        goto L_8003C094;
    load_word(c, V0, R(S3) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, -R(V0));
    store_half(c, R(S4) + 0x10, R(V0));
    load_word(c, V0, R(S3) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    store_half(c, R(S4) + 0x12, R(V0));
    load_word(c, V0, R(S3) + 0x284);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_half(c, R(S4) + 0x14, R(V0));
    load_word(c, V0, R(S3) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BE78;
    load_word(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BE54;
    load_signed_half(c, V1, R(S1) + 0x8);
    load_signed_half(c, V0, R(S3) + 0x350);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A0) = R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003BE54;
    set_reg(c, V0, -R(A0));
    store_half(c, R(S4) + 0x12, R(V0));
L_8003BE54:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    R(A0) = R(S3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BEE4;
    load_signed_half(c, V1, R(S1) + 0xa);
    load_signed_half(c, V0, R(S3) + 0x350);
    R(V0) = (s32)R(V0) < (s32)R(V1);
    guest_branch(c, true);
    goto L_8003BED0;
L_8003BE78:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BEAC;
    load_signed_half(c, V1, R(S1) + 0x8);
    load_word(c, V0, R(S3) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A0) = R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003BEAC;
    set_reg(c, V0, -R(A0));
    store_half(c, R(S4) + 0x12, R(V0));
L_8003BEAC:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003BEE0;
    load_signed_half(c, V1, R(S1) + 0xa);
    load_word(c, V0, R(S3) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
L_8003BED0:;
    R(A0) = R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003BEE0;
    set_reg(c, V0, -R(A0));
    store_half(c, R(S4) + 0x12, R(V0));
L_8003BEE0:;
    set_reg(c, A0, R(S3));
L_8003BEE4:;
    set_reg(c, V0, 0x400);
    MEM_W16(R(S6) + 0x22, (u16)R(V0));
    guest_call(c, 0x800472d8, 0x8003bef0);
    set_reg(c, A0, R(S6) + 0x20);
    set_reg(c, S2, R(SP) + 0x98);
    set_reg(c, A1, R(S2));
    set_reg(c, V0, R(V0) << 16);
    load_half(c, V1, R(S6) + 0x22);
    set_reg(c, V0, (u32)((s32)R(V0) >> 20));
    set_reg(c, V1, R(V1) - R(V0));
    MEM_W16(R(S6) + 0x22, (u16)R(V1));
    guest_call(c, 0x8007a7a0, 0x8003bf14);
    set_reg(c, S0, 0x800d0000);
    set_reg(c, S0, R(S0) + 0x7668);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x8003bf24);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8003bf2c);
    set_reg(c, A0, R(S4) + 0x10);
    set_reg(c, A1, R(S4) + 0x2c);
    set_reg(c, S1, R(SP) + 0xb8);
    R(A2) = R(S1);
    guest_call(c, 0x8007a530, 0x8003bf40);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S2));
    set_reg(c, S0, R(S4) + 0x18);
    R(A2) = R(S0);
    guest_call(c, 0x8007a0e0, 0x8003bf54);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x8003bf5c);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8003bf64);
    set_reg(c, A0, R(SP) + 0x38);
    set_reg(c, A1, R(SP) + 0x48);
    set_reg(c, A2, R(SP) + 0x30);
    set_reg(c, A3, R(SP) + 0x40);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, V0, R(SP) + 0xbc);
    store_word(c, R(SP) + 0x24, R(V0));
    set_reg(c, V0, R(SP) + 0xc0);
    store_word(c, R(SP) + 0x20, R(S1));
    store_word(c, R(SP) + 0x28, R(V0));
    set_reg(c, V0, R(V1) + 0x8);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, R(V1) + 0x10);
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(V1) + 0x18);
    set_reg(c, V1, R(V1) + 0x20);
    store_word(c, R(SP) + 0x18, R(V0));
    MEM_W32(R(SP) + 0x1c, R(V1));
    guest_call(c, 0x8007a6a0, 0x8003bfb4);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x200;
        if (guest_branch(c, taken))
            goto L_8003C094;
    }
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xfc0);
    guest_nop(c);
    R(A3) = 0xff0000;
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8003C094;
    load_half(c, V0, R(S5) + 0xa);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xee0);
    set_reg(c, V0, R(V0) & 0x1f);
    set_reg(c, V0, R(V0) | 0x40);
    store_half(c, R(S5) + 0xa, R(V0));
    load_word(c, V0, R(SP) + 0xbc);
    load_word(c, V1, R(S3) + 0x2e4);
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0xbc, R(V0));
    store_word(c, R(A0) + 0x4, R(V1));
    load_byte(c, V0, R(S5) + 0x3);
    guest_nop(c);
    store_byte(c, R(A0) + 0x7, R(V0));
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    load_word(c, V0, R(S5) + 0x4);
    guest_nop(c);
    store_word(c, R(A1) + 0xc, R(V0));
    load_word(c, V0, R(S5) + 0x8);
    set_reg(c, A3, R(A3) | 0xffff);
    store_word(c, R(A1) + 0x14, R(V0));
    load_half(c, V0, R(S5) + 0xc);
    set_reg(c, T0, 0xff000000);
    store_half(c, R(A1) + 0x1c, R(V0));
    load_half(c, V0, R(S5) + 0x10);
    set_reg(c, V1, R(A1) + 0x28);
    store_half(c, R(A1) + 0x24, R(V0));
    load_word(c, A0, R(SP) + 0xbc);
    load_word(c, A2, R(A1));
    set_reg(c, A0, R(A0) << 2);
    set_reg(c, A0, R(A0) + R(S7));
    load_word(c, V0, R(A0));
    set_reg(c, A2, R(A2) & R(T0));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xee0, R(V1));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, A2, R(A2) | R(V0));
    store_word(c, R(A1), R(A2));
    set_reg(c, A1, R(A1) & R(A3));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xfc0);
    load_word(c, V1, R(A0));
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V1, R(V1) & R(T0));
    set_reg(c, V1, R(V1) | R(A1));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xfc0, R(V0));
    store_word(c, R(A0), R(V1));
L_8003C094:;
    load_word(c, RA, R(SP) + 0x108);
    load_word(c, S7, R(SP) + 0x104);
    load_word(c, S6, R(SP) + 0x100);
    load_word(c, S5, R(SP) + 0xfc);
    load_word(c, S4, R(SP) + 0xf8);
    load_word(c, S3, R(SP) + 0xf4);
    load_word(c, S2, R(SP) + 0xf0);
    load_word(c, S1, R(SP) + 0xec);
    load_word(c, S0, R(SP) + 0xe8);
    set_reg(c, SP, R(SP) + 0x110);
    guest_return(c);
    return true;
}

bool nc_psx2_8003C2B8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    R(V1) = 0x10000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C330;
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C330;
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x30);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C330;
    load_byte(c, V0, R(S0) + 0x3a1);
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3fa8);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) - 0x1);
    store_half(c, R(V0), R(V1));
L_8003C330:;
    load_byte(c, A3, R(S0) + 0x3a1);
    set_reg(c, V0, 0xd);
    {
        const bool taken = R(A3) == R(V0);
        R(V0) = 0x8;
        if (guest_branch(c, taken))
            goto L_8003C354;
    }
    R(A0) = R(S0);
    if (guest_branch(c, R(A3) == R(V0)))
        goto L_8003C354;
    load_word(c, A2, R(S0) + 0x2e0);
    R(A1) = R(S0) + 0x2ac;
    guest_call(c, 0x80032998, 0x8003c354);
L_8003C354:;
    set_reg(c, V1, 0xf7ff0000);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, R(V1) | 0xfff9);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8003C37C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x98);
    store_word(c, R(SP) + 0x90, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x94, R(RA));
    load_word(c, A1, R(S0) + 0x2c8);
    set_reg(c, V0, 0x40000);
    set_reg(c, V0, R(A1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1780000;
        if (guest_branch(c, taken))
            goto L_8003C6D8;
    }
    set_reg(c, V0, R(A1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x17;
        if (guest_branch(c, taken))
            goto L_8003C6D8;
    }
    load_byte(c, A0, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, V1, R(A0) & 0xff);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0xf;
        if (guest_branch(c, taken))
            goto L_8003C6D8;
    }
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x280000;
        if (guest_branch(c, taken))
            goto L_8003C6D8;
    }
    set_reg(c, V0, R(A1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x8000000;
        if (guest_branch(c, taken))
            goto L_8003C6D8;
    }
    set_reg(c, V0, R(V0) | 0x6);
    set_reg(c, V0, R(A1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C6D0;
    load_word(c, A0, R(S0) + 0x274);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8003C6D0;
    load_byte(c, V0, R(S0) + 0x391);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C6D0;
    R(A1) = R(S0) + 0x2ac;
    guest_call(c, 0x80034828, 0x8003c420);
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x1;
        if (guest_branch(c, taken))
            goto L_8003C4DC;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C470;
    guest_call(c, 0x800426ac, 0x8003c444);
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C4DC;
    R(A0) = R(S0);
    guest_call(c, 0x8003c0c4, 0x8003c460);
    R(V1) = 0xf7ff0000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C4DC;
    guest_branch(c, true);
    goto L_8003C480;
L_8003C470:;
    R(A0) = R(S0);
    guest_call(c, 0x8003c0c4, 0x8003c478);
    R(V1) = 0xf7ff0000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C494;
L_8003C480:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, R(V1) | 0xfff9);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2c8, R(V0));
    guest_branch(c, true);
    goto L_8003C4DC;
L_8003C494:;
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x163c);
    guest_nop(c);
    load_signed_half(c, V0, R(V1) + 0x362);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C4DC;
    load_byte(c, V1, R(V1) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = R(V1) & 0xff;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C4DC;
    set_reg(c, V0, 0x18);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8003C4DC;
    R(A0) = R(S0);
    guest_call(c, 0x80041ed4, 0x8003c4dc);
L_8003C4DC:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8003C6B4;
    }
    load_byte(c, V1, R(S0) + 0x38a);
    guest_nop(c);
    MEM_W16(R(S0) + 0x2b2, (u16)R(V0));
    if (guest_branch(c, R(V1) == 0))
        goto L_8003C6B4;
    set_reg(c, V0, (s32)R(V1) < 3);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x20;
        if (guest_branch(c, taken))
            goto L_8003C51C;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8003C5C4;
    guest_branch(c, true);
    goto L_8003C6B4;
L_8003C51C:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    R(V1) = 0x10000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C584;
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C584;
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x30);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C584;
    load_byte(c, V0, R(S0) + 0x3a1);
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3fa8);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) - 0x1);
    store_half(c, R(V0), R(V1));
L_8003C584:;
    R(A0) = R(S0);
    guest_call(c, 0x800472d8, 0x8003c58c);
    set_reg(c, A0, R(S0) + 0x2ac);
    set_reg(c, A1, 0x8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    load_word(c, A2, R(S0) + 0x2e0);
    R(A3) = R(V0) + 0x4000;
    guest_call(c, 0x80058b9c, 0x8003c5a8);
    set_reg(c, V1, 0xf7ff0000);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, R(V1) | 0xfff9);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V0, R(V0) | 0x20);
    MEM_W32(R(S0) + 0x2c8, R(V0));
    guest_branch(c, true);
    goto L_8003C6B4;
L_8003C5C4:;
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x10;
        if (guest_branch(c, taken))
            goto L_8003C634;
    }
    R(V1) = 0x10000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C634;
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C634;
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x30);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C634;
    load_byte(c, V0, R(S0) + 0x3a1);
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3fa8);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) - 0x1);
    store_half(c, R(V0), R(V1));
L_8003C634:;
    R(A0) = R(S0);
    guest_call(c, 0x800472d8, 0x8003c63c);
    set_reg(c, A0, R(S0) + 0x2ac);
    set_reg(c, A1, 0x8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    load_word(c, A2, R(S0) + 0x2e0);
    R(A3) = R(V0) + 0x4000;
    guest_call(c, 0x80058b9c, 0x8003c658);
    set_reg(c, A2, 0xf7ff0000);
    set_reg(c, A2, R(A2) | 0xfff9);
    load_word(c, A0, R(S0) + 0x27c);
    load_signed_half(c, V0, R(S0) + 0x2ac);
    load_word(c, A1, R(S0) + 0x284);
    load_signed_half(c, V1, R(S0) + 0x2b0);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    set_reg(c, A1, R(A1) - R(V1));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0xffffffef);
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2c8, R(V0));
    guest_call(c, 0x80047684, 0x8003c698);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V1, 0xffff8000);
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(S0) + 0x2d8, R(V0));
    guest_call(c, 0x8004f1cc, 0x8003c6b4);
L_8003C6B4:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x8000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C6D0;
    R(A0) = R(S0);
    guest_call(c, 0x8003c2b8, 0x8003c6d0);
L_8003C6D0:;
    R(A0) = R(S0);
    guest_call(c, 0x80041a50, 0x8003c6d8);
L_8003C6D8:;
    load_word(c, RA, R(SP) + 0x94);
    load_word(c, S0, R(SP) + 0x90);
    set_reg(c, SP, R(SP) + 0x98);
    guest_return(c);
    return true;
}

bool nc_psx2_8003C9A0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, V1, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A2));
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, A0, R(V1) + 0x27c);
    load_word(c, A1, R(V1) + 0x284);
    load_word(c, V0, R(SP) + 0x30);
    load_word(c, S0, R(V1) + 0x2d8);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    set_reg(c, A0, R(A0) - R(A3));
    R(A1) = R(A1) - R(V0);
    guest_call(c, 0x80047684, 0x8003c9e4);
    set_reg(c, A0, R(V0) << 4);
    set_reg(c, V0, 0xffff8000);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(S0));
    R(V1) = R(A0) - R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003CA14;
    set_reg(c, V0, 0x8000);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_8003CA24;
    }
    R(V1) = R(V1) + R(V0);
    guest_branch(c, true);
    goto L_8003CA24;
L_8003CA14:;
    set_reg(c, V0, (s32)R(V1) < -32768);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003CA24;
    set_reg(c, V1, -R(V1));
L_8003CA24:;
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003CA30;
    set_reg(c, V1, -R(V1));
L_8003CA30:;
    set_reg(c, V0, (s32)R(V1) < (s32)R(S2));
    MEM_W32(R(S1), R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003CA50;
    set_reg(c, V0, R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003CA54;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8003CA54;
L_8003CA50:;
    set_reg(c, V0, 0);
L_8003CA54:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8003CA70(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x763a);
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7630);
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(V0) << 4);
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x7634);
    set_reg(c, A0, R(A0) - R(A1));
    set_reg(c, V0, -R(V0));
    R(A1) = R(V0) - R(A2);
    guest_call(c, 0x80047684, 0x8003cab0);
    set_reg(c, A0, R(V0) << 4);
    set_reg(c, V0, 0xffff8000);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(S0));
    R(V1) = R(A0) - R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003CAE0;
    set_reg(c, V0, 0x8000);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_8003CAF0;
    }
    R(V1) = R(V1) + R(V0);
    guest_branch(c, true);
    goto L_8003CAF0;
L_8003CAE0:;
    set_reg(c, V0, (s32)R(V1) < -32768);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003CAF0;
    set_reg(c, V1, -R(V1));
L_8003CAF0:;
    store_word(c, R(S1), R(A0));
    R(V0) = R(V1);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003CB00;
    set_reg(c, V0, -R(V0));
L_8003CB00:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8003CCF8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(S0) + 0x20);
    load_word(c, A0, R(S0) + 0x2d4);
    set_reg(c, A2, 0x1);
    store_byte(c, R(S0) + 0x39a, 0);
    store_byte(c, R(S0) + 0x399, 0);
    load_word(c, A1, R(V0) + 0x48);
    set_reg(c, A0, (u32)((s32)R(A0) >> 4));
    R(A1) = (u32)((s32)R(A1) >> 4);
    guest_call(c, 0x8002af7c, 0x8003cd2c);
    load_word(c, V1, R(S0) + 0x20);
    set_reg(c, V0, R(V0) << 4);
    store_word(c, R(V1) + 0x48, R(V0));
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8003CFC4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, 0);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, 0x800d0000);
    set_reg(c, S2, R(S2) - 0x1560);
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
L_8003CFE8:;
    load_word(c, S1, R(S2));
    guest_nop(c);
    R(V0) = 0x20000000;
    if (guest_branch(c, R(S1) == 0))
        goto L_8003D03C;
    load_word(c, V1, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x40;
        if (guest_branch(c, taken))
            goto L_8003D03C;
    }
    R(A0) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D03C;
    set_reg(c, S0, 0x800d0000);
    load_signed_half(c, S0, R(S0) - 0x400a);
    R(A1) = R(S1);
    guest_call(c, 0x8003cf68, 0x8003d024);
    R(V1) = 0x10000000;
    if (guest_branch(c, R(S0) != R(V0)))
        goto L_8003D03C;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x2c8, R(V0));
L_8003D03C:;
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, (s32)R(S3) < 40);
    R(S2) = R(S2) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003CFE8;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8003D06C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    R(A2) = 0x10000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D124;
    load_word(c, A1, R(S1) + 0x4);
    guest_nop(c);
    load_word(c, V1, R(A1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | R(A2);
        if (guest_branch(c, taken))
            goto L_8003D110;
    }
    set_reg(c, S2, 0x800d0000);
    set_reg(c, S2, R(S2) - 0x400a);
    store_word(c, R(A1) + 0x2c8, R(V0));
    load_word(c, A1, R(S1) + 0x4);
    load_signed_half(c, S0, R(S2));
    guest_call(c, 0x8003cf68, 0x8003d0d0);
    store_half(c, R(S2), R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    if (guest_branch(c, R(V0) == R(S0)))
        goto L_8003D104;
    R(A0) = 0x20;
    guest_call(c, 0x800632e0, 0x8003d0ec);
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c76);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8003d104);
L_8003D104:;
    load_signed_half(c, A1, R(S2));
    R(A0) = R(S1);
    guest_call(c, 0x8003a21c, 0x8003d110);
L_8003D110:;
    set_reg(c, V1, 0xefff0000);
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x2cc, R(V0));
L_8003D124:;
    R(A0) = R(S1);
    guest_call(c, 0x8003ccf8, 0x8003d12c);
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8003D148(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, A0, R(S0) + 0x1c);
    guest_nop(c);
    load_word(c, V1, R(A0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfffffffb;
        if (guest_branch(c, taken))
            goto L_8003D1F8;
    }
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(A0) + 0x2c, R(V0));
    load_word(c, A0, R(S0) + 0x1c);
    guest_call(c, 0x80061644, 0x8003d188);
    load_word(c, V1, R(S0) + 0x1c);
    load_word(c, A0, R(S0) + 0x1c);
    load_half(c, V1, R(V1) + 0x18);
    guest_nop(c);
    store_half(c, R(S0) + 0x3a4, R(V1));
    load_half(c, V1, R(A0) + 0x1a);
    load_word(c, A0, R(S0) + 0x1c);
    store_half(c, R(S0) + 0x3a6, R(V1));
    load_half(c, V1, R(A0) + 0x1c);
    load_word(c, A0, R(S0) + 0x1c);
    store_half(c, R(S0) + 0x3a8, R(V1));
    load_half(c, V1, R(A0) + 0x20);
    load_word(c, A0, R(S0) + 0x1c);
    store_half(c, R(S0) + 0x3ac, R(V1));
    load_half(c, V1, R(A0) + 0x22);
    load_word(c, A0, R(S0) + 0x1c);
    set_reg(c, A1, 0x2fff);
    store_half(c, R(S0) + 0x3ae, R(V1));
    load_half(c, V1, R(A0) + 0x24);
    set_reg(c, A2, 0x2);
    store_half(c, R(S0) + 0x3aa, R(V0));
    store_half(c, R(S0) + 0x3b0, R(V1));
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c76);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8003d1f0);
    R(A0) = R(S0);
    guest_call(c, 0x8003ddbc, 0x8003d1f8);
L_8003D1F8:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8003D20C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D248;
    guest_call(c, 0x8003d148, 0x8003d238);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0xffffff3f);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_8003D248:;
    R(A0) = R(S0);
    guest_call(c, 0x8003ccf8, 0x8003d250);
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8003D264(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x30, R(S2));
    set_reg(c, S2, 0);
    store_word(c, R(SP) + 0x38, R(RA));
    store_word(c, R(SP) + 0x34, R(S3));
    MEM_W32(R(SP) + 0x2c, R(S1));
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_8003D35C;
    set_reg(c, S3, 0x800a0000);
    set_reg(c, S3, R(S3) - 0x50bc);
L_8003D298:;
    load_word(c, S1, R(S3));
    guest_nop(c);
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, 0x20000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D344;
    R(A1) = R(S1);
    guest_call(c, 0x8004ce18, 0x8003d2bc);
    set_reg(c, V0, (s32)R(V0) < 128);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D344;
    set_reg(c, A1, R(SP) + 0x18);
    set_reg(c, A2, 0x2aaa);
    load_word(c, V0, R(S1) + 0x284);
    load_word(c, A3, R(S1) + 0x27c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, A3, (u32)((s32)R(A3) >> 8));
    MEM_W32(R(SP) + 0x10, R(V0));
    guest_call(c, 0x8003c9a0, 0x8003d2e8);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xc;
        if (guest_branch(c, taken))
            goto L_8003D344;
    }
    set_reg(c, V1, 0xffffffe7);
    store_byte(c, R(S0) + 0x39b, R(V0));
    load_word(c, V0, R(S0) + 0x330);
    load_word(c, A0, R(S0) + 0x20);
    set_reg(c, A1, 0x10000000);
    store_byte(c, R(S0) + 0x39c, 0);
    store_byte(c, R(S0) + 0x38a, 0);
    store_byte(c, R(S0) + 0x38e, 0);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x330, R(V0));
    load_word(c, V0, R(A0) + 0x4);
    load_word(c, V1, R(S0) + 0x2cc);
    load_word(c, A2, R(V0) + 0x40);
    set_reg(c, V0, 0x1);
    store_word(c, R(S0) + 0x4, R(S1));
    load_word(c, A0, R(SP) + 0x18);
    set_reg(c, V1, R(V1) | R(A1));
    store_word(c, R(S0) + 0x2cc, R(V1));
    set_reg(c, A0, R(A0) - R(A2));
    MEM_W32(R(S0) + 0x2d4, R(A0));
    guest_branch(c, true);
    goto L_8003D360;
L_8003D344:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V0));
    R(S3) = R(S3) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D298;
L_8003D35C:;
    set_reg(c, V0, 0);
L_8003D360:;
    load_word(c, RA, R(SP) + 0x38);
    load_word(c, S3, R(SP) + 0x34);
    load_word(c, S2, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_8003D380(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x30, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x40, R(S4));
    set_reg(c, S4, 0);
    store_word(c, R(SP) + 0x48, R(S6));
    set_reg(c, S6, 0x980000);
    set_reg(c, S6, R(S6) | 0x9680);
    store_word(c, R(SP) + 0x54, R(RA));
    store_word(c, R(SP) + 0x50, R(FP));
    store_word(c, R(SP) + 0x4c, R(S7));
    store_word(c, R(SP) + 0x44, R(S5));
    store_word(c, R(SP) + 0x3c, R(S3));
    store_word(c, R(SP) + 0x38, R(S2));
    store_word(c, R(SP) + 0x34, R(S1));
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    R(FP) = 0x6400;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D3D8;
    set_reg(c, FP, 0x10000);
    set_reg(c, FP, R(FP) | 0x9000);
L_8003D3D8:;
    set_reg(c, S2, 0);
    set_reg(c, T4, 0x40000000);
    set_reg(c, S7, 0x10000);
    set_reg(c, S7, R(S7) | 0x8000);
    set_reg(c, S3, 0x800d0000);
    set_reg(c, S3, R(S3) + 0x7c18);
    set_reg(c, T3, 0x1e);
    set_reg(c, S5, 0x800d0000);
    set_reg(c, S5, R(S5) - 0xe7c);
L_8003D3FC:;
    load_word(c, S1, R(S5));
    guest_nop(c);
    if (guest_branch(c, R(S1) == 0))
        goto L_8003D718;
    load_word(c, V1, R(S1) + 0x2c);
    guest_nop(c);
    R(V0) = R(V1) & R(T4);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003D718;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4;
        if (guest_branch(c, taken))
            goto L_8003D718;
    }
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D718;
    set_reg(c, A1, R(SP) + 0x18);
    load_signed_half(c, V0, R(S1) + 0x1c);
    load_signed_half(c, A3, R(S1) + 0x18);
    set_reg(c, A2, 0x2aaa);
    store_word(c, R(SP) + 0x28, R(T3));
    store_word(c, R(SP) + 0x2c, R(T4));
    MEM_W32(R(SP) + 0x10, R(V0));
    guest_call(c, 0x8003c9a0, 0x8003d44c);
    load_word(c, T3, R(SP) + 0x28);
    load_word(c, T4, R(SP) + 0x2c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D718;
    load_word(c, V0, R(S0) + 0x27c);
    load_signed_half(c, V1, R(S1) + 0x18);
    set_reg(c, A1, (u32)((s32)R(V0) >> 8));
    set_reg(c, A1, R(A1) - R(V1));
    nc_mult(c, R(A1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S0) + 0x284);
    load_signed_half(c, V1, R(S1) + 0x1c);
    set_reg(c, A0, c->lo);
    set_reg(c, A3, (u32)((s32)R(V0) >> 8));
    set_reg(c, A3, R(A3) - R(V1));
    nc_mult(c, R(A3), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A0) + R(V1));
    set_reg(c, V0, (s32)R(V1) < (s32)R(FP));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(V1) < (s32)R(S6);
        if (guest_branch(c, taken))
            goto L_8003D70C;
    }
    R(A2) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D70C;
    set_reg(c, S6, R(V1));
    set_reg(c, T0, 0xa);
    set_reg(c, A3, 0x800d0000);
    set_reg(c, A3, R(A3) - 0xe7c);
L_8003D4B4:;
    if (guest_branch(c, R(S2) == R(A2)))
        goto L_8003D54C;
    load_word(c, A1, R(A3));
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_8003D54C;
    load_word(c, A0, R(A1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) & R(T4);
        if (guest_branch(c, taken))
            goto L_8003D54C;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D54C;
    load_half(c, V1, R(S1) + 0x3a);
    load_half(c, V0, R(A1) + 0x3a);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(A0) & R(S7);
        if (guest_branch(c, taken))
            goto L_8003D54C;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) & 0x400;
        if (guest_branch(c, taken))
            goto L_8003D54C;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) & 0x800;
        if (guest_branch(c, taken))
            goto L_8003D520;
    }
    load_word(c, V0, R(A1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & 0x800;
        if (guest_branch(c, taken))
            goto L_8003D54C;
    }
L_8003D520:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003D53C;
    }
    load_word(c, V0, R(A1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003D54C;
    }
L_8003D53C:;
    store_word(c, R(S3), R(T3));
    store_word(c, R(S3) - 0xc, R(A2));
    MEM_W32(R(S3) + 0x4, R(T0));
    guest_branch(c, true);
    goto L_8003D72C;
L_8003D54C:;
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, V0, (s32)R(A2) < 320);
    R(A3) = R(A3) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D4B4;
    set_reg(c, A0, 0x88880000);
    load_half(c, V1, R(S1) + 0x3a);
    set_reg(c, A0, R(A0) | 0x8888);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(V0) + 0x4);
    load_word(c, A1, R(V0) + 0x18);
    guest_nop(c);
    set_reg(c, A0, R(A1) & R(A0));
    R(A3) = R(V1) & 0xf;
    if (guest_branch(c, R(A0) == 0))
        goto L_8003D670;
    R(A2) = 0;
    if (guest_branch(c, R(A3) == 0))
        goto L_8003D718;
    set_reg(c, T2, 0xc);
    set_reg(c, T1, 0xb);
    set_reg(c, T0, 0xffffffe7);
    set_reg(c, A0, 0xffffffbf);
L_8003D5B0:;
    set_reg(c, V0, R(A1) & 0x8);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A1) & 0x2;
        if (guest_branch(c, taken))
            goto L_8003D658;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D658;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    MEM_W32(R(S0) + 0x1c, R(S1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D654;
    load_word(c, V0, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x4);
    load_word(c, V0, R(SP) + 0x18);
    load_word(c, V1, R(V1) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(S0) + 0x2d4, R(V0));
    load_signed_half(c, V1, R(S1) + 0x1a);
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003D614;
    set_reg(c, V0, -R(V0));
L_8003D614:;
    set_reg(c, V0, (s32)R(V0) < 128);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D628;
    MEM_W8(R(S0) + 0x39b, (u8)R(T2));
    guest_branch(c, true);
    goto L_8003D62C;
L_8003D628:;
    store_byte(c, R(S0) + 0x39b, R(T1));
L_8003D62C:;
    load_word(c, V1, R(S0) + 0x330);
    load_word(c, V0, R(S0) + 0x2c8);
    store_byte(c, R(S0) + 0x38a, 0);
    store_byte(c, R(S0) + 0x38e, 0);
    store_byte(c, R(S0) + 0x39c, 0);
    set_reg(c, V1, R(V1) & R(T0));
    set_reg(c, V0, R(V0) & R(A0));
    set_reg(c, V0, R(V0) | 0x80);
    store_word(c, R(S0) + 0x330, R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_8003D654:;
    set_reg(c, S4, 0x1);
L_8003D658:;
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, V0, (s32)R(A2) < (s32)R(A3));
    R(A1) = (u32)((s32)R(A1) >> 4);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D5B0;
    R(S2) = R(S2) + 0x1;
    guest_branch(c, true);
    goto L_8003D71C;
L_8003D670:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    MEM_W32(R(S0) + 0x1c, R(S1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D704;
    load_word(c, V0, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x4);
    load_word(c, V0, R(SP) + 0x18);
    load_word(c, V1, R(V1) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(S0) + 0x2d4, R(V0));
    load_signed_half(c, V1, R(S1) + 0x1a);
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003D6C0;
    set_reg(c, V0, -R(V0));
L_8003D6C0:;
    set_reg(c, V0, (s32)R(V0) < 128);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xc;
        if (guest_branch(c, taken))
            goto L_8003D6D0;
    }
    set_reg(c, V0, 0xb);
L_8003D6D0:;
    store_byte(c, R(S0) + 0x39b, R(V0));
    load_word(c, V0, R(S0) + 0x330);
    set_reg(c, V1, 0xffffffe7);
    store_byte(c, R(S0) + 0x38a, 0);
    store_byte(c, R(S0) + 0x38e, 0);
    store_byte(c, R(S0) + 0x39c, 0);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x330, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0xffffffbf);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V0, R(V0) | 0x80);
    store_word(c, R(S0) + 0x2c8, R(V0));
L_8003D704:;
    R(S4) = 0x1;
    guest_branch(c, true);
    goto L_8003D718;
L_8003D70C:;
    set_reg(c, V0, 0x9);
    store_word(c, R(S3), R(T3));
    store_word(c, R(S3) + 0x4, R(V0));
L_8003D718:;
    set_reg(c, S2, R(S2) + 0x1);
L_8003D71C:;
    set_reg(c, V0, (s32)R(S2) < 320);
    R(S5) = R(S5) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D3FC;
    set_reg(c, V0, R(S4));
L_8003D72C:;
    load_word(c, RA, R(SP) + 0x54);
    load_word(c, FP, R(SP) + 0x50);
    load_word(c, S7, R(SP) + 0x4c);
    load_word(c, S6, R(SP) + 0x48);
    load_word(c, S5, R(SP) + 0x44);
    load_word(c, S4, R(SP) + 0x40);
    load_word(c, S3, R(SP) + 0x3c);
    load_word(c, S2, R(SP) + 0x38);
    load_word(c, S1, R(SP) + 0x34);
    load_word(c, S0, R(SP) + 0x30);
    set_reg(c, SP, R(SP) + 0x58);
    guest_return(c);
    return true;
}

bool nc_psx2_8003D760(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V1, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x400);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x200000;
        if (guest_branch(c, taken))
            goto L_8003D8A4;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D8A4;
    load_word(c, V0, R(A0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_8003D8A4;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D7CC;
    load_signed_half(c, V1, R(A0) + 0x360);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    R(V1) = 0x8000000;
    guest_branch(c, true);
    goto L_8003D7F4;
L_8003D7CC:;
    load_signed_half(c, V1, R(A0) + 0x360);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x40000000);
L_8003D7F4:;
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003D8A4;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x1630);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 1;
        if (guest_branch(c, taken))
            goto L_8003D82C;
    }
    load_signed_half(c, V1, R(A0) + 0x360);
    set_reg(c, AT, 0x80090000);
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, V0, R(AT) + 0x191a);
    guest_branch(c, true);
    goto L_8003D838;
L_8003D82C:;
    load_signed_half(c, V1, R(A0) + 0x360);
    set_reg(c, V0, 0x80090000);
    load_signed_half(c, V0, R(V0) + 0x1942);
L_8003D838:;
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8003D8A4;
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) - 0x1630);
    load_signed_half(c, V0, R(A1));
    load_half(c, V1, R(A0) + 0x360);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, 0x80090000);
    set_reg(c, AT, R(AT) + R(V0));
    store_half(c, R(AT) + 0x191c, R(V1));
    load_half(c, V1, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V1) + 0x1);
    set_reg(c, V1, R(V1) << 16);
    store_half(c, R(A1), R(V0));
    load_half(c, V0, R(A0) + 0x2ca);
    set_reg(c, V1, (u32)((s32)R(V1) >> 15));
    set_reg(c, V0, R(V0) & 0x1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    store_half(c, R(AT) - 0x57b8, R(V0));
    load_signed_half(c, V1, R(A1));
    set_reg(c, V0, 0x14);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8003D8A4;
    store_half(c, R(A1), 0);
L_8003D8A4:;
    guest_return(c);
    return true;
}

bool nc_psx2_8003DA44(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x3c, R(RA));
    store_word(c, R(SP) + 0x38, R(S6));
    store_word(c, R(SP) + 0x34, R(S5));
    store_word(c, R(SP) + 0x30, R(S4));
    store_word(c, R(SP) + 0x2c, R(S3));
    store_word(c, R(SP) + 0x28, R(S2));
    store_word(c, R(SP) + 0x20, R(S0));
    load_half(c, V0, R(S1));
    load_word(c, S5, R(S1) + 0x4);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(S1), R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, S4, (u32)((s32)R(V0) >> 16));
    if (guest_branch(c, R(S4) != 0))
        goto L_8003DAA0;
    load_signed_half(c, A0, R(S5) + 0x3aa);
    guest_call(c, 0x80052674, 0x8003da98);
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8003DC88;
L_8003DAA0:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x7632);
    set_reg(c, S3, 0x800d0000);
    load_signed_half(c, S3, R(S3) + 0x7630);
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x763a);
    set_reg(c, S2, -R(V0));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x7634);
    set_reg(c, A0, R(A0) << 4);
    R(S6) = -R(V0);
    guest_call(c, 0x8003531c, 0x8003dad0);
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x763a);
    set_reg(c, S0, R(V0));
    R(A0) = R(A0) << 4;
    guest_call(c, 0x80035338, 0x8003dae4);
    set_reg(c, S0, R(S0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) - R(S0));
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 13));
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x763a);
    set_reg(c, S3, R(S3) + R(V1));
    R(A0) = R(A0) << 4;
    guest_call(c, 0x80035338, 0x8003db20);
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x763a);
    set_reg(c, S0, R(V0));
    R(A0) = R(A0) << 4;
    guest_call(c, 0x8003531c, 0x8003db34);
    set_reg(c, S0, R(S0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 13));
    set_reg(c, S6, R(S6) + R(V0));
    load_signed_half(c, V1, R(S1) + 0x2);
    set_reg(c, V0, 0xe);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8003DB78;
    R(S2) = R(S2) - 0x32;
    guest_branch(c, true);
    goto L_8003DB7C;
L_8003DB78:;
    set_reg(c, S2, R(S2) + 0x46);
L_8003DB7C:;
    set_reg(c, A1, 0x14);
    set_reg(c, A1, R(A1) - R(S4));
    nc_mult(c, R(S3), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    load_signed_half(c, V0, R(S5) + 0x3a4);
    guest_nop(c);
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, 0x66660000);
    set_reg(c, A3, c->lo);
    set_reg(c, A2, R(A2) | 0x6667);
    set_reg(c, V0, R(V1) + R(A3));
    nc_mult(c, R(V0), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->hi);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, A0, (u32)((s32)R(V1) >> 3));
    set_reg(c, A0, R(A0) - R(V0));
    store_word(c, R(SP) + 0x10, R(A0));
    set_reg(c, A3, c->lo);
    load_signed_half(c, V0, R(S5) + 0x3a6);
    guest_nop(c);
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A3) + R(V1));
    guest_nop(c);
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->hi);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S6), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, V0, (u32)((s32)R(V0) >> 3));
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, A1, c->lo);
    load_signed_half(c, V0, R(S5) + 0x3a8);
    guest_nop(c);
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A1) + R(V1));
    guest_nop(c);
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, A1, c->hi);
    set_reg(c, V0, (u32)((s32)R(A1) >> 3));
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(SP) + 0x18, R(V0));
    load_word(c, V0, R(S1) + 0x8);
    load_word(c, V1, R(S1) + 0xc);
    set_reg(c, A0, R(A0) - R(V0));
    set_reg(c, A0, (u32)((s32)R(A0) >> 1));
    set_reg(c, V0, R(V0) + R(A0));
    store_word(c, R(S1) + 0x8, R(V0));
    load_word(c, V0, R(SP) + 0x14);
    load_word(c, A0, R(S1) + 0x10);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(S1) + 0xc, R(V1));
    load_word(c, V1, R(SP) + 0x18);
    set_reg(c, V0, 0x1);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, A0, R(A0) + R(V1));
    store_word(c, R(S1) + 0x10, R(A0));
L_8003DC88:;
    load_word(c, RA, R(SP) + 0x3c);
    load_word(c, S6, R(SP) + 0x38);
    load_word(c, S5, R(SP) + 0x34);
    load_word(c, S4, R(SP) + 0x30);
    load_word(c, S3, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_8003DDBC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_reg(c, A2, 0);
    set_reg(c, A3, 0x14);
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) + 0x4be0);
    set_reg(c, A1, 0);
L_8003DDD8:;
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    R(A2) = R(A2) + 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003DE40;
    store_half(c, R(V1), R(A3));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A1));
    store_word(c, R(AT) + 0x4be4, R(A0));
    load_signed_half(c, V0, R(A0) + 0x3a4);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A1));
    store_word(c, R(AT) + 0x4be8, R(V0));
    load_signed_half(c, V0, R(A0) + 0x3a6);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A1));
    store_word(c, R(AT) + 0x4bec, R(V0));
    load_signed_half(c, V0, R(A0) + 0x3a8);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A1));
    store_word(c, R(AT) + 0x4bf0, R(V0));
    load_half(c, V0, R(A0) + 0x3aa);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A1));
    store_half(c, R(AT) + 0x4be2, R(V0));
    guest_branch(c, true);
    goto L_8003DE5C;
L_8003DE40:;
    set_reg(c, V1, R(V1) + 0x18);
    set_reg(c, V0, (s32)R(A2) < 2);
    R(A1) = R(A1) + 0x18;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003DDD8;
    load_signed_half(c, A0, R(A0) + 0x3aa);
    guest_call(c, 0x80052674, 0x8003de5c);
L_8003DE5C:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8003DF14(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, T3, 0);
    load_word(c, T4, R(SP) + 0x10);
    set_reg(c, T2, R(A1));
    set_reg(c, T5, R(T4) + 0xcf);
L_8003DF24:;
    load_word(c, T0, R(T2) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T5) < (s32)R(T0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) + 0xcf;
        if (guest_branch(c, taken))
            goto L_8003DF60;
    }
    set_reg(c, V0, (s32)R(V0) < (s32)R(T0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003E05C;
    load_word(c, V0, R(T2) + 0x14);
    guest_nop(c);
    if (guest_branch(c, R(T0) == R(V0)))
        goto L_8003E05C;
    load_word(c, V0, R(A0) + 0x2c8);
    MEM_W16(R(A0) + 0x29e, (u16)0);
    guest_branch(c, true);
    goto L_8003DFC4;
L_8003DF60:;
    load_word(c, V1, R(T2) + 0x10);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(T4));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A3) < (s32)R(V1);
        if (guest_branch(c, taken))
            goto L_8003DF88;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E05C;
    load_word(c, V0, R(A0) + 0x2c8);
    MEM_W16(R(A0) + 0x29e, (u16)0);
    guest_branch(c, true);
    goto L_8003DFC4;
L_8003DF88:;
    set_reg(c, V0, (s32)R(T4) < (s32)R(V1));
    R(T1) = R(V1) - R(T0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003DFD4;
    set_reg(c, V0, (s32)R(A3) < (s32)R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003DFB0;
    load_word(c, V0, R(A0) + 0x2c8);
    store_half(c, R(A0) + 0x29e, 0);
    set_reg(c, V0, R(V0) | 0x400);
    store_word(c, R(A0) + 0x2c8, R(V0));
L_8003DFB0:;
    R(V0) = (s32)R(A2) < (s32)R(T1);
    if (guest_branch(c, R(T4) != R(V1)))
        goto L_8003E05C;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003DFEC;
    load_word(c, V0, R(A0) + 0x2c8);
L_8003DFC4:;
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x400);
    MEM_W32(R(A0) + 0x2c8, R(V0));
    guest_branch(c, true);
    goto L_8003E05C;
L_8003DFD4:;
    set_reg(c, V0, (s32)R(T4) < (s32)R(T0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(V1) < (s32)R(T5);
        if (guest_branch(c, taken))
            goto L_8003E000;
    }
    set_reg(c, V0, (s32)R(A2) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8003E070;
    }
L_8003DFEC:;
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x800);
    MEM_W32(R(A0) + 0x2c8, R(V0));
    guest_branch(c, true);
    goto L_8003E05C;
L_8003E000:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E054;
    R(V0) = R(V1) - R(T0);
    if (guest_branch(c, R(T3) != 0))
        goto L_8003E038;
    set_reg(c, V0, R(T0) - R(T4));
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) - R(T0);
        if (guest_branch(c, taken))
            goto L_8003E038;
    }
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x200);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8003E070;
    }
    set_reg(c, V0, R(V1) - R(T0));
L_8003E038:;
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8003E070;
    }
    set_reg(c, V0, R(T0) - R(T4));
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E05C;
L_8003E054:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8003E070;
L_8003E05C:;
    set_reg(c, T3, R(T3) + 0x1);
    set_reg(c, V0, (s32)R(T3) < 3);
    R(T2) = R(T2) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003DF24;
    set_reg(c, V0, 0);
L_8003E070:;
    guest_return(c);
    return true;
}

bool nc_psx2_8003E078(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x90);
    set_reg(c, T4, R(A1));
    set_reg(c, T1, R(A2));
    set_reg(c, T2, R(A3));
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    store_word(c, R(SP) + 0x78, R(S4));
    load_word(c, S4, R(SP) + 0xa0);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x8c, R(RA));
    store_word(c, R(SP) + 0x88, R(FP));
    store_word(c, R(SP) + 0x84, R(S7));
    store_word(c, R(SP) + 0x80, R(S6));
    store_word(c, R(SP) + 0x7c, R(S5));
    store_word(c, R(SP) + 0x74, R(S3));
    store_word(c, R(SP) + 0x70, R(S2));
    store_word(c, R(SP) + 0x6c, R(S1));
    store_word(c, R(SP) + 0x68, R(S0));
    load_signed_half(c, A1, R(S4) + 0x35c);
    load_word(c, V1, R(S4) + 0x2dc);
    set_reg(c, FP, R(A0) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    store_word(c, R(SP) + 0x40, R(V1));
    load_signed_half(c, V1, R(S4) + 0x29e);
    load_signed_half(c, V0, R(FP) + 0xe);
    load_word(c, T5, R(SP) + 0x40);
    load_signed_half(c, A0, R(S4) + 0x366);
    set_reg(c, V1, R(T5) + R(V1));
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V0, (s32)R(T1) < (s32)R(V0));
    MEM_W32(R(SP) + 0x48, R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003E79C;
    load_signed_half(c, V0, R(FP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003E7A0;
    }
    load_signed_half(c, V0, R(FP) + 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V0, (s32)R(T2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003E7A0;
    }
    load_signed_half(c, V0, R(FP) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T2));
    R(T3) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E158;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8003E7A0;
L_8003E150:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8003E7A0;
L_8003E158:;
    load_word(c, S1, R(FP) + 0x18);
    load_word(c, V0, R(FP));
    guest_nop(c);
    store_word(c, R(SP) + 0x18, R(V0));
    load_word(c, S0, R(FP) + 0x1c);
    load_word(c, V0, R(FP) + 0x4);
    load_signed_half(c, A2, R(S0) + 0x2);
    load_signed_half(c, V1, R(S0));
    set_reg(c, S0, R(S0) + 0x4);
    set_reg(c, V0, R(V0) & 0xf);
    store_word(c, R(SP) + 0x38, R(V0));
    R(A0) = -R(V1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E79C;
    set_reg(c, S7, 0x10000);
    set_reg(c, S7, R(S7) | 0x86a0);
L_8003E194:;
    load_signed_half(c, V1, R(S0));
    load_word(c, V0, R(FP));
    load_signed_half(c, S3, R(S0) + 0x2);
    set_reg(c, V0, R(V0) & R(T4));
    R(S2) = -R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003E1CC;
    set_reg(c, V0, R(S1) & 0x7);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(S2) < (s32)R(A0);
        if (guest_branch(c, taken))
            goto L_8003E1D0;
    }
    set_reg(c, V0, R(S1) & 0x8);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003E764;
    R(S0) = R(S0) + 0xa;
    guest_branch(c, true);
    goto L_8003E780;
L_8003E1CC:;
    set_reg(c, V0, (s32)R(S2) < (s32)R(A0));
L_8003E1D0:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E1EC;
    load_signed_half(c, V0, R(S4) + 0x366);
    guest_nop(c);
    set_reg(c, A3, R(S2) - R(V0));
    R(T0) = R(A0) + R(V0);
    guest_branch(c, true);
    goto L_8003E1FC;
L_8003E1EC:;
    load_signed_half(c, V0, R(S4) + 0x366);
    guest_nop(c);
    set_reg(c, T0, R(S2) + R(V0));
    set_reg(c, A3, R(A0) - R(V0));
L_8003E1FC:;
    set_reg(c, V0, (s32)R(S3) < (s32)R(A2));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E21C;
    load_signed_half(c, V0, R(S4) + 0x366);
    guest_nop(c);
    set_reg(c, V1, R(S3) - R(V0));
    R(A1) = R(A2) + R(V0);
    guest_branch(c, true);
    goto L_8003E22C;
L_8003E21C:;
    load_signed_half(c, V0, R(S4) + 0x366);
    guest_nop(c);
    set_reg(c, A1, R(S3) + R(V0));
    set_reg(c, V1, R(A2) - R(V0));
L_8003E22C:;
    set_reg(c, V0, (s32)R(T1) < (s32)R(A3));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003E75C;
    }
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003E75C;
    }
    set_reg(c, V0, (s32)R(T2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003E75C;
    }
    set_reg(c, V0, (s32)R(A1) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003E75C;
    }
    load_signed_half(c, V0, R(S0) + 0x4);
    set_reg(c, A1, R(T1) - R(A0));
    set_reg(c, S6, -R(V0));
    nc_mult(c, R(A1), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    load_signed_half(c, S5, R(S0) + 0x6);
    set_reg(c, A0, R(T2) - R(A2));
    nc_mult(c, R(A0), R(S5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) - R(V1));
    load_word(c, V1, R(S4) + 0x2ec);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003E294;
    set_reg(c, V0, -R(V0));
L_8003E294:;
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003E75C;
    }
    nc_mult(c, R(A1), R(S5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) + R(V1));
    R(V1) = (u32)((s32)R(V0) >> 12);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003E2CC;
    set_reg(c, V0, R(V0) + 0xfff);
    set_reg(c, V1, (u32)((s32)R(V0) >> 12));
L_8003E2CC:;
    nc_mult(c, R(A1), R(A1));
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003E30C;
    set_reg(c, V1, c->lo);
L_8003E2D8:;
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S4) + 0x2e8);
    set_reg(c, T0, c->lo);
    set_reg(c, V1, R(V1) + R(T0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003E330;
    }
L_8003E2FC:;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003E764;
    R(S0) = R(S0) + 0xa;
    guest_branch(c, true);
    goto L_8003E780;
L_8003E30C:;
    load_signed_half(c, V0, R(S0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A1) = R(T1) - R(S2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E330;
    nc_mult(c, R(A1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(T2) - R(S3);
    guest_branch(c, true);
    goto L_8003E2D8;
L_8003E330:;
    load_word(c, V1, R(FP));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x48000000;
        if (guest_branch(c, taken))
            goto L_8003E6A4;
    }
    set_reg(c, V0, R(T4) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x90000000;
        if (guest_branch(c, taken))
            goto L_8003E35C;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003E6A4;
L_8003E35C:;
    set_reg(c, V0, R(S1) & 0x1);
    R(A3) = 0x6;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E480;
    load_signed_half(c, V0, R(S0) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A3, R(V0) + 0xc);
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A1) >> 16));
    R(A0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8003E3F8;
    R(V1) = R(A3) + 0x2;
    if (guest_branch(c, R(A0) == 0))
        goto L_8003E3DC;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, A3, R(V1) + R(V0));
L_8003E3DC:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(A0) = R(A3) + 0x2;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E3F8;
    set_reg(c, V1, (u32)((s32)R(A1) >> 24));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A3, R(A0) + R(V0));
L_8003E3F8:;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A0, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A0) >> 16));
    R(V0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8003E440;
    R(V1) = R(A3) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E428;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(V1) + R(V0));
L_8003E428:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = R(A3) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E440;
    set_reg(c, V0, (u32)((s32)R(A0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(V1) + R(V0));
L_8003E440:;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, A3, R(A3) + 0x6);
L_8003E480:;
    set_reg(c, V0, R(S1) & 0xa);
    R(A0) = R(A3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E5B0;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V0, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A3) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(T0) >> 16));
    R(A1) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8003E528;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(A1) == 0))
        goto L_8003E50C;
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, A0, R(V1) + R(V0));
L_8003E50C:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = (u32)((s32)R(T0) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E528;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_8003E528:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A1) >> 16));
    R(V0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8003E570;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E558;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003E558:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E570;
    set_reg(c, V0, (u32)((s32)R(A1) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003E570:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_8003E5B0:;
    set_reg(c, V0, R(S1) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_8003E5E4;
    }
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V1, -R(V1));
    store_word(c, R(SP) + 0x1c, R(V1));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    MEM_W32(R(SP) + 0x28, R(V0));
    guest_branch(c, true);
    goto L_8003E5EC;
L_8003E5E4:;
    store_word(c, R(SP) + 0x28, R(S7));
    store_word(c, R(SP) + 0x1c, R(S7));
L_8003E5EC:;
    set_reg(c, V0, R(S1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) << 1;
        if (guest_branch(c, taken))
            goto L_8003E620;
    }
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V1, -R(V1));
    store_word(c, R(SP) + 0x20, R(V1));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    MEM_W32(R(SP) + 0x2c, R(V0));
    guest_branch(c, true);
    goto L_8003E628;
L_8003E620:;
    store_word(c, R(SP) + 0x2c, R(S7));
    store_word(c, R(SP) + 0x20, R(S7));
L_8003E628:;
    set_reg(c, V0, R(S1) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E658;
    load_signed_half(c, V0, R(S0) + 0x12);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    store_word(c, R(SP) + 0x24, R(V0));
    load_signed_half(c, V0, R(S0) + 0xe);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    MEM_W32(R(SP) + 0x30, R(V0));
    guest_branch(c, true);
    goto L_8003E660;
L_8003E658:;
    store_word(c, R(SP) + 0x30, R(S7));
    store_word(c, R(SP) + 0x24, R(S7));
L_8003E660:;
    set_reg(c, A0, R(S4));
    set_reg(c, A1, R(SP) + 0x18);
    load_word(c, T5, R(SP) + 0x40);
    load_word(c, A3, R(SP) + 0x48);
    set_reg(c, A2, 0x20);
    store_word(c, R(SP) + 0x58, R(T1));
    store_word(c, R(SP) + 0x5c, R(T2));
    store_word(c, R(SP) + 0x60, R(T3));
    store_word(c, R(SP) + 0x64, R(T4));
    MEM_W32(R(SP) + 0x10, R(T5));
    guest_call(c, 0x8003df14, 0x8003e68c);
    load_word(c, T1, R(SP) + 0x58);
    load_word(c, T2, R(SP) + 0x5c);
    load_word(c, T3, R(SP) + 0x60);
    load_word(c, T4, R(SP) + 0x64);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003E2FC;
    }
L_8003E6A4:;
    load_word(c, V0, R(GP) + 0x360);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E150;
    load_word(c, V0, R(S4) + 0x2c8);
    load_word(c, V1, R(GP) + 0x2e4);
    set_reg(c, V0, R(V0) | 0x1000);
    store_word(c, R(S4) + 0x2c8, R(V0));
    load_signed_half(c, A1, R(V1));
    guest_nop(c);
    set_reg(c, V0, -R(A1));
    nc_mult(c, R(V0), R(S5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(V1) + 0x4);
    set_reg(c, A1, c->lo);
    set_reg(c, A0, -R(V0));
    guest_nop(c);
    nc_mult(c, R(A0), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A1) - R(V1));
    R(V0) = R(V1);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003E6FC;
    set_reg(c, V0, R(V1) + 0x7ff);
L_8003E6FC:;
    set_reg(c, V1, (u32)((s32)R(V0) >> 11));
    set_reg(c, V0, -R(V1));
    nc_mult(c, R(V0), R(S5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A1, R(GP) + 0x398);
    set_reg(c, V0, c->lo);
    R(A0) = R(A1) << 4;
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003E71C;
    set_reg(c, V0, R(V0) + 0x1fff);
L_8003E71C:;
    nc_mult(c, R(V1), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 13));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A0));
    store_word(c, R(AT) - 0x5c9c, R(V0));
    set_reg(c, V1, c->lo);
    R(V0) = (u32)((s32)R(V1) >> 13);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003E744;
    set_reg(c, V1, R(V1) + 0x1fff);
    set_reg(c, V0, (u32)((s32)R(V1) >> 13));
L_8003E744:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A0));
    store_word(c, R(AT) - 0x5c94, R(V0));
    set_reg(c, V0, R(A1) + 0x1);
    store_word(c, R(GP) + 0x398, R(V0));
    set_reg(c, V0, R(S1) & 0xf);
L_8003E75C:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E77C;
L_8003E764:;
    load_signed_half(c, V0, R(S0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    R(S0) = R(S0) + R(V0);
    guest_branch(c, true);
    goto L_8003E780;
L_8003E77C:;
    set_reg(c, S0, R(S0) + 0xa);
L_8003E780:;
    set_reg(c, S1, (u32)((s32)R(S1) >> 4));
    set_reg(c, A0, R(S2));
    load_word(c, T5, R(SP) + 0x38);
    set_reg(c, T3, R(T3) + 0x1);
    set_reg(c, V0, (s32)R(T3) < (s32)R(T5));
    R(A2) = R(S3);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003E194;
L_8003E79C:;
    set_reg(c, V0, 0);
L_8003E7A0:;
    load_word(c, RA, R(SP) + 0x8c);
    load_word(c, FP, R(SP) + 0x88);
    load_word(c, S7, R(SP) + 0x84);
    load_word(c, S6, R(SP) + 0x80);
    load_word(c, S5, R(SP) + 0x7c);
    load_word(c, S4, R(SP) + 0x78);
    load_word(c, S3, R(SP) + 0x74);
    load_word(c, S2, R(SP) + 0x70);
    load_word(c, S1, R(SP) + 0x6c);
    load_word(c, S0, R(SP) + 0x68);
    set_reg(c, SP, R(SP) + 0x90);
    guest_return(c);
    return true;
}

bool nc_psx2_8003E7D4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x98);
    set_reg(c, T4, R(A1));
    set_reg(c, T1, R(A2));
    set_reg(c, T2, R(A3));
    set_reg(c, T5, 0x20);
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) + R(A0));
    store_word(c, R(SP) + 0x84, R(S5));
    load_word(c, S5, R(SP) + 0xa8);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x94, R(RA));
    store_word(c, R(SP) + 0x90, R(FP));
    store_word(c, R(SP) + 0x8c, R(S7));
    store_word(c, R(SP) + 0x88, R(S6));
    store_word(c, R(SP) + 0x80, R(S4));
    store_word(c, R(SP) + 0x7c, R(S3));
    store_word(c, R(SP) + 0x78, R(S2));
    store_word(c, R(SP) + 0x74, R(S1));
    store_word(c, R(SP) + 0x70, R(S0));
    store_word(c, R(SP) + 0x50, R(T5));
    load_word(c, T5, R(S5) + 0x2dc);
    set_reg(c, FP, R(V1) + R(V0));
    store_word(c, R(SP) + 0x40, R(T5));
    load_signed_half(c, V0, R(FP) + 0xe);
    load_signed_half(c, V1, R(S5) + 0x366);
    load_word(c, T5, R(SP) + 0x40);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(T1) < (s32)R(V0));
    MEM_W32(R(SP) + 0x48, R(T5));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003EF20;
    load_signed_half(c, V0, R(FP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003EF24;
    }
    load_signed_half(c, V0, R(FP) + 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(T2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003EF24;
    }
    load_signed_half(c, V0, R(FP) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8003EF24;
    }
    load_word(c, V0, R(S5) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E8B8;
    set_reg(c, T5, 0x80);
    store_word(c, R(SP) + 0x50, R(T5));
L_8003E8B8:;
    load_word(c, V0, R(FP));
    set_reg(c, V1, 0x10000);
    set_reg(c, V0, R(V0) & R(V1));
    R(T3) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E8E0;
    load_word(c, V0, R(GP) + 0x360);
    R(V0) = R(V0) < 0x1;
    guest_branch(c, true);
    goto L_8003EF24;
L_8003E8D8:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8003EF24;
L_8003E8E0:;
    load_word(c, S0, R(FP) + 0x1c);
    load_word(c, S1, R(FP) + 0x18);
    load_word(c, V0, R(FP) + 0x4);
    load_signed_half(c, A2, R(S0) + 0x2);
    load_signed_half(c, V1, R(S0));
    set_reg(c, S0, R(S0) + 0x4);
    set_reg(c, V0, R(V0) & 0xf);
    store_word(c, R(SP) + 0x38, R(V0));
    R(A0) = -R(V1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003EF20;
    set_reg(c, S7, 0x10000);
    set_reg(c, S7, R(S7) | 0x86a0);
L_8003E910:;
    load_signed_half(c, V1, R(S0));
    load_word(c, V0, R(FP));
    load_signed_half(c, S3, R(S0) + 0x2);
    set_reg(c, V0, R(V0) & R(T4));
    R(S2) = -R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003E948;
    set_reg(c, V0, R(S1) & 0x7);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(S2) < (s32)R(A0);
        if (guest_branch(c, taken))
            goto L_8003E94C;
    }
    set_reg(c, V0, R(S1) & 0x8);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003EEE8;
    R(S0) = R(S0) + 0xa;
    guest_branch(c, true);
    goto L_8003EF04;
L_8003E948:;
    set_reg(c, V0, (s32)R(S2) < (s32)R(A0));
L_8003E94C:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E968;
    load_signed_half(c, V0, R(S5) + 0x366);
    guest_nop(c);
    set_reg(c, A3, R(S2) - R(V0));
    R(T0) = R(A0) + R(V0);
    guest_branch(c, true);
    goto L_8003E978;
L_8003E968:;
    load_signed_half(c, V0, R(S5) + 0x366);
    guest_nop(c);
    set_reg(c, T0, R(S2) + R(V0));
    set_reg(c, A3, R(A0) - R(V0));
L_8003E978:;
    set_reg(c, V0, (s32)R(S3) < (s32)R(A2));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E998;
    load_signed_half(c, V0, R(S5) + 0x366);
    guest_nop(c);
    set_reg(c, V1, R(S3) - R(V0));
    R(A1) = R(A2) + R(V0);
    guest_branch(c, true);
    goto L_8003E9A8;
L_8003E998:;
    load_signed_half(c, V0, R(S5) + 0x366);
    guest_nop(c);
    set_reg(c, A1, R(S3) + R(V0));
    set_reg(c, V1, R(A2) - R(V0));
L_8003E9A8:;
    set_reg(c, V0, (s32)R(T1) < (s32)R(A3));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003EEE0;
    }
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003EEE0;
    }
    set_reg(c, V0, (s32)R(T2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003EEE0;
    }
    set_reg(c, V0, (s32)R(A1) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003EEE0;
    }
    load_signed_half(c, V0, R(S0) + 0x4);
    set_reg(c, A1, R(T1) - R(A0));
    set_reg(c, S6, -R(V0));
    nc_mult(c, R(A1), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    load_signed_half(c, S4, R(S0) + 0x6);
    set_reg(c, A0, R(T2) - R(A2));
    nc_mult(c, R(A0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) - R(V1));
    load_word(c, V1, R(S5) + 0x2ec);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003EA10;
    set_reg(c, V0, -R(V0));
L_8003EA10:;
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003EEE0;
    }
    nc_mult(c, R(A1), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) + R(V1));
    R(V1) = (u32)((s32)R(V0) >> 12);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003EA48;
    set_reg(c, V0, R(V0) + 0xfff);
    set_reg(c, V1, (u32)((s32)R(V0) >> 12));
L_8003EA48:;
    nc_mult(c, R(A1), R(A1));
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003EA8C;
    set_reg(c, V1, c->lo);
L_8003EA54:;
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S5) + 0x2e8);
    set_reg(c, T0, c->lo);
    set_reg(c, V1, R(V1) + R(T0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x80000;
        if (guest_branch(c, taken))
            goto L_8003EAB4;
    }
    set_reg(c, V0, R(S1) & 0xf);
L_8003EA7C:;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003EEE8;
    R(S0) = R(S0) + 0xa;
    guest_branch(c, true);
    goto L_8003EF04;
L_8003EA8C:;
    load_signed_half(c, V0, R(S0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A1) = R(T1) - R(S2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003EAB0;
    nc_mult(c, R(A1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(T2) - R(S3);
    guest_branch(c, true);
    goto L_8003EA54;
L_8003EAB0:;
    set_reg(c, V0, 0x80000);
L_8003EAB4:;
    load_word(c, V1, R(FP));
    set_reg(c, V0, R(V0) | 0x800);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x90000000;
        if (guest_branch(c, taken))
            goto L_8003EE28;
    }
    set_reg(c, V0, R(T4) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x48000000;
        if (guest_branch(c, taken))
            goto L_8003EAE0;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003EE28;
L_8003EAE0:;
    set_reg(c, V0, R(S1) & 0x1);
    R(A3) = 0x6;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003EC04;
    load_signed_half(c, V0, R(S0) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A3, R(V0) + 0xc);
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A1) >> 16));
    R(A0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8003EB7C;
    R(V1) = R(A3) + 0x2;
    if (guest_branch(c, R(A0) == 0))
        goto L_8003EB60;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, A3, R(V1) + R(V0));
L_8003EB60:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(A0) = R(A3) + 0x2;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003EB7C;
    set_reg(c, V1, (u32)((s32)R(A1) >> 24));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A3, R(A0) + R(V0));
L_8003EB7C:;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A0, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A0) >> 16));
    R(V0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8003EBC4;
    R(V1) = R(A3) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003EBAC;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(V1) + R(V0));
L_8003EBAC:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = R(A3) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003EBC4;
    set_reg(c, V0, (u32)((s32)R(A0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(V1) + R(V0));
L_8003EBC4:;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, A3, R(A3) + 0x6);
L_8003EC04:;
    set_reg(c, V0, R(S1) & 0xa);
    R(A0) = R(A3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003ED34;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V0, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A3) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(T0) >> 16));
    R(A1) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8003ECAC;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(A1) == 0))
        goto L_8003EC90;
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, A0, R(V1) + R(V0));
L_8003EC90:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = (u32)((s32)R(T0) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003ECAC;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_8003ECAC:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A1) >> 16));
    R(V0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8003ECF4;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003ECDC;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003ECDC:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003ECF4;
    set_reg(c, V0, (u32)((s32)R(A1) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003ECF4:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_8003ED34:;
    set_reg(c, V0, R(S1) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_8003ED68;
    }
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V1, -R(V1));
    store_word(c, R(SP) + 0x1c, R(V1));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    MEM_W32(R(SP) + 0x28, R(V0));
    guest_branch(c, true);
    goto L_8003ED70;
L_8003ED68:;
    store_word(c, R(SP) + 0x28, R(S7));
    store_word(c, R(SP) + 0x1c, R(S7));
L_8003ED70:;
    set_reg(c, V0, R(S1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) << 1;
        if (guest_branch(c, taken))
            goto L_8003EDA4;
    }
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, V1, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V1, -R(V1));
    store_word(c, R(SP) + 0x20, R(V1));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    MEM_W32(R(SP) + 0x2c, R(V0));
    guest_branch(c, true);
    goto L_8003EDAC;
L_8003EDA4:;
    store_word(c, R(SP) + 0x2c, R(S7));
    store_word(c, R(SP) + 0x20, R(S7));
L_8003EDAC:;
    set_reg(c, V0, R(S1) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003EDDC;
    load_signed_half(c, V0, R(S0) + 0x12);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    store_word(c, R(SP) + 0x24, R(V0));
    load_signed_half(c, V0, R(S0) + 0xe);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    MEM_W32(R(SP) + 0x30, R(V0));
    guest_branch(c, true);
    goto L_8003EDE4;
L_8003EDDC:;
    store_word(c, R(SP) + 0x30, R(S7));
    store_word(c, R(SP) + 0x24, R(S7));
L_8003EDE4:;
    set_reg(c, A0, R(S5));
    load_word(c, T5, R(SP) + 0x48);
    load_word(c, A2, R(SP) + 0x50);
    load_word(c, A3, R(SP) + 0x40);
    set_reg(c, A1, R(SP) + 0x18);
    store_word(c, R(SP) + 0x60, R(T1));
    store_word(c, R(SP) + 0x64, R(T2));
    store_word(c, R(SP) + 0x68, R(T3));
    store_word(c, R(SP) + 0x6c, R(T4));
    MEM_W32(R(SP) + 0x10, R(T5));
    guest_call(c, 0x8003df14, 0x8003ee10);
    load_word(c, T1, R(SP) + 0x60);
    load_word(c, T2, R(SP) + 0x64);
    load_word(c, T3, R(SP) + 0x68);
    load_word(c, T4, R(SP) + 0x6c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003EA7C;
    }
L_8003EE28:;
    load_word(c, V0, R(GP) + 0x360);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003E8D8;
    load_word(c, V0, R(S5) + 0x2c8);
    load_word(c, V1, R(GP) + 0x2e4);
    set_reg(c, V0, R(V0) | 0x1000);
    store_word(c, R(S5) + 0x2c8, R(V0));
    load_signed_half(c, A1, R(V1));
    guest_nop(c);
    set_reg(c, V0, -R(A1));
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(V1) + 0x4);
    set_reg(c, A1, c->lo);
    set_reg(c, A0, -R(V0));
    guest_nop(c);
    nc_mult(c, R(A0), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A1) - R(V1));
    R(V0) = R(V1);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003EE80;
    set_reg(c, V0, R(V1) + 0x7ff);
L_8003EE80:;
    set_reg(c, V1, (u32)((s32)R(V0) >> 11));
    set_reg(c, V0, -R(V1));
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A1, R(GP) + 0x398);
    set_reg(c, V0, c->lo);
    R(A0) = R(A1) << 4;
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003EEA0;
    set_reg(c, V0, R(V0) + 0x1fff);
L_8003EEA0:;
    nc_mult(c, R(V1), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 13));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A0));
    store_word(c, R(AT) - 0x5c9c, R(V0));
    set_reg(c, V1, c->lo);
    R(V0) = (u32)((s32)R(V1) >> 13);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003EEC8;
    set_reg(c, V1, R(V1) + 0x1fff);
    set_reg(c, V0, (u32)((s32)R(V1) >> 13));
L_8003EEC8:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A0));
    store_word(c, R(AT) - 0x5c94, R(V0));
    set_reg(c, V0, R(A1) + 0x1);
    store_word(c, R(GP) + 0x398, R(V0));
    set_reg(c, V0, R(S1) & 0xf);
L_8003EEE0:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003EF00;
L_8003EEE8:;
    load_signed_half(c, V0, R(S0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    R(S0) = R(S0) + R(V0);
    guest_branch(c, true);
    goto L_8003EF04;
L_8003EF00:;
    set_reg(c, S0, R(S0) + 0xa);
L_8003EF04:;
    set_reg(c, S1, (u32)((s32)R(S1) >> 4));
    set_reg(c, A0, R(S2));
    load_word(c, T5, R(SP) + 0x38);
    set_reg(c, T3, R(T3) + 0x1);
    set_reg(c, V0, (s32)R(T3) < (s32)R(T5));
    R(A2) = R(S3);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003E910;
L_8003EF20:;
    set_reg(c, V0, 0);
L_8003EF24:;
    load_word(c, RA, R(SP) + 0x94);
    load_word(c, FP, R(SP) + 0x90);
    load_word(c, S7, R(SP) + 0x8c);
    load_word(c, S6, R(SP) + 0x88);
    load_word(c, S5, R(SP) + 0x84);
    load_word(c, S4, R(SP) + 0x80);
    load_word(c, S3, R(SP) + 0x7c);
    load_word(c, S2, R(SP) + 0x78);
    load_word(c, S1, R(SP) + 0x74);
    load_word(c, S0, R(SP) + 0x70);
    set_reg(c, SP, R(SP) + 0x98);
    guest_return(c);
    return true;
}

bool nc_psx2_8003EF58(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, T8, R(A0));
    store_word(c, R(SP) + 0x18, R(S4));
    set_reg(c, S4, R(A3));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x74);
    set_reg(c, V1, R(A1));
    store_word(c, R(SP) + 0x1c, R(S5));
    store_word(c, R(SP) + 0x14, R(S3));
    store_word(c, R(SP) + 0x10, R(S2));
    store_word(c, R(SP) + 0xc, R(S1));
    store_word(c, R(SP) + 0x8, R(S0));
    load_signed_half(c, S3, R(T8) + 0x35e);
    R(S1) = R(V0) + 0x4;
    if (guest_branch(c, (s32)R(A1) >= 0))
        goto L_8003EF98;
    set_reg(c, V1, R(A1) + 0x1ff);
L_8003EF98:;
    set_reg(c, A3, (u32)((s32)R(V1) >> 9));
    R(V0) = R(A2);
    if (guest_branch(c, (s32)R(A2) >= 0))
        goto L_8003EFA8;
    set_reg(c, V0, R(A2) + 0x1ff);
L_8003EFA8:;
    set_reg(c, T1, (u32)((s32)R(V0) >> 9));
    set_reg(c, V0, R(T1) << 6);
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S1));
    load_half(c, V0, R(V0));
    R(S1) = R(S1) + R(V0);
    guest_branch(c, true);
    goto L_8003F524;
L_8003EFC8:;
    set_reg(c, V0, R(S0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, T9, R(V1) + R(V0));
    load_signed_half(c, V0, R(T9) + 0xe);
    load_signed_half(c, V1, R(T8) + 0x366);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F524;
    load_signed_half(c, V0, R(T9) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F524;
    load_signed_half(c, V0, R(T9) + 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F524;
    load_signed_half(c, V0, R(T9) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(A2));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F524;
    set_reg(c, A3, 0);
    load_word(c, T2, R(T9) + 0x1c);
    load_word(c, T5, R(T9) + 0x18);
    load_word(c, V0, R(T9) + 0x4);
    load_signed_half(c, T4, R(T2) + 0x2);
    load_signed_half(c, V1, R(T2));
    set_reg(c, T2, R(T2) + 0x4);
    set_reg(c, S2, R(V0) & 0xf);
    R(T0) = -R(V1);
    if (guest_branch(c, R(S2) == 0))
        goto L_8003F524;
L_8003F06C:;
    load_signed_half(c, V1, R(T2));
    load_word(c, V0, R(T9));
    load_signed_half(c, T7, R(T2) + 0x2);
    set_reg(c, V0, R(V0) & 0x800);
    R(T6) = -R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F0A4;
    set_reg(c, V0, R(T5) & 0x7);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(T6) < (s32)R(T0);
        if (guest_branch(c, taken))
            goto L_8003F0A8;
    }
    set_reg(c, V0, R(T5) & 0x8);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F4F0;
    R(T2) = R(T2) + 0xa;
    guest_branch(c, true);
    goto L_8003F50C;
L_8003F0A4:;
    set_reg(c, V0, (s32)R(T6) < (s32)R(T0));
L_8003F0A8:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F0C4;
    load_signed_half(c, V0, R(T8) + 0x366);
    guest_nop(c);
    set_reg(c, T1, R(T6) - R(V0));
    R(T3) = R(T0) + R(V0);
    guest_branch(c, true);
    goto L_8003F0D4;
L_8003F0C4:;
    load_signed_half(c, V0, R(T8) + 0x366);
    guest_nop(c);
    set_reg(c, T3, R(T6) + R(V0));
    set_reg(c, T1, R(T0) - R(V0));
L_8003F0D4:;
    set_reg(c, V0, (s32)R(T7) < (s32)R(T4));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F0F4;
    load_signed_half(c, V0, R(T8) + 0x366);
    guest_nop(c);
    set_reg(c, V1, R(T7) - R(V0));
    R(A0) = R(T4) + R(V0);
    guest_branch(c, true);
    goto L_8003F104;
L_8003F0F4:;
    load_signed_half(c, V0, R(T8) + 0x366);
    guest_nop(c);
    set_reg(c, A0, R(T7) + R(V0));
    set_reg(c, V1, R(T4) - R(V0));
L_8003F104:;
    set_reg(c, V0, (s32)R(A1) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F4E8;
    }
    set_reg(c, V0, (s32)R(T3) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F4E8;
    }
    set_reg(c, V0, (s32)R(A2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F4E8;
    }
    set_reg(c, V0, (s32)R(A0) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F4E8;
    }
    load_signed_half(c, V0, R(T2) + 0x4);
    set_reg(c, T0, R(A1) - R(T0));
    set_reg(c, T3, -R(V0));
    nc_mult(c, R(T0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    load_signed_half(c, T1, R(T2) + 0x6);
    set_reg(c, A0, R(A2) - R(T4));
    nc_mult(c, R(A0), R(T1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) - R(V1));
    load_word(c, V1, R(T8) + 0x2ec);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003F16C;
    set_reg(c, V0, -R(V0));
L_8003F16C:;
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    nc_mult(c, R(T0), R(T1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F4E4;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) + R(V1));
    R(V1) = (u32)((s32)R(V0) >> 12);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003F1A0;
    set_reg(c, V0, R(V0) + 0xfff);
    set_reg(c, V1, (u32)((s32)R(V0) >> 12));
L_8003F1A0:;
    nc_mult(c, R(T0), R(T0));
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003F1E0;
    set_reg(c, V1, c->lo);
L_8003F1AC:;
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T8) + 0x2e8);
    set_reg(c, T0, c->lo);
    set_reg(c, V1, R(V1) + R(T0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F204;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F4F0;
    R(T2) = R(T2) + 0xa;
    guest_branch(c, true);
    goto L_8003F50C;
L_8003F1E0:;
    load_signed_half(c, V0, R(T2) + 0x8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(T0) = R(A1) - R(T6);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F204;
    nc_mult(c, R(T0), R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A2) - R(T7);
    guest_branch(c, true);
    goto L_8003F1AC;
L_8003F204:;
    load_word(c, V0, R(T9));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F4E8;
    }
    set_reg(c, V0, R(T5) & 0x1);
    R(A0) = 0x6;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F33C;
    load_signed_half(c, V0, R(T2) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(V0) + 0xc);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T3, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T3) >> 16));
    R(T0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_8003F2B4;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(T0) == 0))
        goto L_8003F298;
    set_reg(c, V0, R(T0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    set_reg(c, A0, R(V1) + R(V0));
L_8003F298:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = (u32)((s32)R(T3) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F2B4;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_8003F2B4:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T0) >> 16));
    R(V0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_8003F2FC;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F2E4;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003F2E4:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F2FC;
    set_reg(c, V0, (u32)((s32)R(T0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003F2FC:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_8003F33C:;
    set_reg(c, V0, R(T5) & 0xa);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_8003F468;
    }
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V0, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T3, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T3) >> 16));
    R(T0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_8003F3E0;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(T0) == 0))
        goto L_8003F3C4;
    set_reg(c, V0, R(T0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    set_reg(c, A0, R(V1) + R(V0));
L_8003F3C4:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = (u32)((s32)R(T3) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F3E0;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_8003F3E0:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T0) >> 16));
    R(V0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_8003F428;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F410;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003F410:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F428;
    set_reg(c, V0, (u32)((s32)R(T0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003F428:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_8003F468:;
    set_reg(c, V0, R(T5) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_8003F49C;
    }
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V1, -R(V0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(S4));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0x2;
        if (guest_branch(c, taken))
            goto L_8003F4A0;
    }
    set_reg(c, V0, (s32)R(V1) < (s32)R(S3));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F4D8;
L_8003F49C:;
    set_reg(c, V0, R(T5) & 0x2);
L_8003F4A0:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F4E8;
    }
    set_reg(c, V0, R(T5) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F4E8;
    }
    load_signed_half(c, V0, R(T2) + 0xe);
    guest_nop(c);
    set_reg(c, V1, -R(V0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(S4));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F4E8;
    }
    set_reg(c, V0, (s32)R(V1) < (s32)R(S3));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003F4E8;
    }
L_8003F4D8:;
    store_word(c, R(T8) + 0x2dc, R(V1));
    R(V0) = R(S0) + 0x1;
    guest_branch(c, true);
    goto L_8003F538;
L_8003F4E4:;
    set_reg(c, V0, R(T5) & 0xf);
L_8003F4E8:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F508;
L_8003F4F0:;
    load_signed_half(c, V0, R(T2) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    R(T2) = R(T2) + R(V0);
    guest_branch(c, true);
    goto L_8003F50C;
L_8003F508:;
    set_reg(c, T2, R(T2) + 0xa);
L_8003F50C:;
    set_reg(c, T5, (u32)((s32)R(T5) >> 4));
    set_reg(c, T0, R(T6));
    set_reg(c, A3, R(A3) + 0x1);
    set_reg(c, V0, (s32)R(A3) < (s32)R(S2));
    R(T4) = R(T7);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F06C;
L_8003F524:;
    load_half(c, S0, R(S1));
    set_reg(c, V0, 0xffff);
    R(S1) = R(S1) + 0x2;
    if (guest_branch(c, R(S0) != R(V0)))
        goto L_8003EFC8;
    set_reg(c, V0, 0);
L_8003F538:;
    load_word(c, S5, R(SP) + 0x1c);
    load_word(c, S4, R(SP) + 0x18);
    load_word(c, S3, R(SP) + 0x14);
    load_word(c, S2, R(SP) + 0x10);
    load_word(c, S1, R(SP) + 0xc);
    load_word(c, S0, R(SP) + 0x8);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8003FAB8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x8, R(S0));
    set_reg(c, S0, R(A1));
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x14, R(S3));
    store_word(c, R(SP) + 0x10, R(S2));
    store_word(c, R(SP) + 0xc, R(S1));
    set_reg(c, A1, R(V1) + R(V0));
    load_signed_half(c, V0, R(A1) + 0xe);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x32);
    set_reg(c, V0, (s32)R(S0) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80040100;
    }
    load_signed_half(c, V0, R(A1) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x32);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80040100;
    }
    load_signed_half(c, V0, R(A1) + 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x32);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80040100;
    }
    load_signed_half(c, V0, R(A1) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x32);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A2));
    R(S1) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FB50;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_80040100;
L_8003FB50:;
    load_word(c, T3, R(A1) + 0x1c);
    load_word(c, T5, R(A1) + 0x18);
    load_word(c, V0, R(A1) + 0x4);
    load_signed_half(c, T0, R(T3) + 0x2);
    load_signed_half(c, V1, R(T3));
    set_reg(c, T3, R(T3) + 0x4);
    set_reg(c, S2, R(V0) & 0xf);
    R(A0) = -R(V1);
    if (guest_branch(c, R(S2) == 0))
        goto L_800400FC;
L_8003FB74:;
    load_signed_half(c, V1, R(T3));
    load_word(c, V0, R(A1));
    load_signed_half(c, T7, R(T3) + 0x2);
    set_reg(c, V0, R(V0) & 0x800);
    R(T6) = -R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003FBAC;
    set_reg(c, V0, R(T5) & 0x7);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(T6) < (s32)R(A0);
        if (guest_branch(c, taken))
            goto L_8003FBB0;
    }
    set_reg(c, V0, R(T5) & 0x8);
    if (guest_branch(c, R(V0) != 0))
        goto L_800400C8;
    R(T3) = R(T3) + 0xa;
    guest_branch(c, true);
    goto L_800400E4;
L_8003FBAC:;
    set_reg(c, V0, (s32)R(T6) < (s32)R(A0));
L_8003FBB0:;
    R(T2) = R(T6) - 0x32;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FBC0;
    R(T4) = R(A0) + 0x32;
    guest_branch(c, true);
    goto L_8003FBC8;
L_8003FBC0:;
    set_reg(c, T4, R(T6) + 0x32);
    set_reg(c, T2, R(A0) - 0x32);
L_8003FBC8:;
    set_reg(c, V0, (s32)R(T7) < (s32)R(T0));
    R(V1) = R(T7) - 0x32;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FBDC;
    R(T1) = R(T0) + 0x32;
    guest_branch(c, true);
    goto L_8003FBE4;
L_8003FBDC:;
    set_reg(c, T1, R(T7) + 0x32);
    set_reg(c, V1, R(T0) - 0x32);
L_8003FBE4:;
    set_reg(c, V0, (s32)R(S0) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_800400C0;
    }
    set_reg(c, V0, (s32)R(T4) < (s32)R(S0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_800400C0;
    }
    set_reg(c, V0, (s32)R(A2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_800400C0;
    }
    set_reg(c, V0, (s32)R(T1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_800400C0;
    }
    load_signed_half(c, V0, R(T3) + 0x4);
    set_reg(c, A0, R(S0) - R(A0));
    set_reg(c, T9, -R(V0));
    nc_mult(c, R(A0), R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    load_signed_half(c, T8, R(T3) + 0x6);
    set_reg(c, T0, R(A2) - R(T0));
    nc_mult(c, R(T0), R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, 0x20000);
    set_reg(c, V1, R(V1) | 0x7fff);
    set_reg(c, T1, c->lo);
    set_reg(c, V0, R(V0) - R(T1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003FC50;
    set_reg(c, V0, -R(V0));
L_8003FC50:;
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(T5) & 0xf;
    if (guest_branch(c, R(V1) != 0))
        goto L_800400C0;
    nc_mult(c, R(A0), R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T0), R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) + R(V1));
    R(V1) = (u32)((s32)R(V0) >> 12);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003FC88;
    set_reg(c, V0, R(V0) + 0xfff);
    set_reg(c, V1, (u32)((s32)R(V0) >> 12));
L_8003FC88:;
    nc_mult(c, R(A0), R(A0));
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003FCC4;
    set_reg(c, V0, c->lo);
L_8003FC94:;
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T0), R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(V0) + R(V1));
    set_reg(c, V0, (s32)R(V1) < 1600);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003FCE8;
    }
L_8003FCB4:;
    if (guest_branch(c, R(V0) != 0))
        goto L_800400C8;
    R(T3) = R(T3) + 0xa;
    guest_branch(c, true);
    goto L_800400E4;
L_8003FCC4:;
    load_signed_half(c, V0, R(T3) + 0x8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A0) = R(S0) - R(T6);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FCE8;
    nc_mult(c, R(A0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    R(T0) = R(A2) - R(T7);
    guest_branch(c, true);
    goto L_8003FC94;
L_8003FCE8:;
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0x1;
        if (guest_branch(c, taken))
            goto L_8003FFCC;
    }
    R(T2) = 0x6;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FE1C;
    load_signed_half(c, V0, R(T3) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T2, R(V0) + 0xc);
    set_reg(c, V0, R(T2) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T2, R(T2) + R(V0));
    set_reg(c, V0, R(T2) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, T2, R(T2) + R(V0));
    set_reg(c, V0, R(T2) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T0) >> 16));
    R(A0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_8003FD94;
    R(V1) = R(T2) + 0x2;
    if (guest_branch(c, R(A0) == 0))
        goto L_8003FD78;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, T2, R(V1) + R(V0));
L_8003FD78:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(A0) = R(T2) + 0x2;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FD94;
    set_reg(c, V1, (u32)((s32)R(T0) >> 24));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T2, R(A0) + R(V0));
L_8003FD94:;
    set_reg(c, V0, R(T2) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A0, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(A0) >> 16));
    R(V0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_8003FDDC;
    R(V1) = R(T2) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FDC4;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, T2, R(V1) + R(V0));
L_8003FDC4:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = R(T2) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FDDC;
    set_reg(c, V0, (u32)((s32)R(A0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, T2, R(V1) + R(V0));
L_8003FDDC:;
    set_reg(c, V0, R(T2) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, T2, R(T2) + R(V0));
    set_reg(c, V0, R(T2) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T2, R(T2) + R(V0));
    set_reg(c, T2, R(T2) + 0x6);
L_8003FE1C:;
    set_reg(c, V0, R(T5) & 0xa);
    R(A0) = R(T2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FF4C;
    set_reg(c, V0, R(T2) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V0, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(T2) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T4, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T4) >> 16));
    R(T0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_8003FEC4;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(T0) == 0))
        goto L_8003FEA8;
    set_reg(c, V0, R(T0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    set_reg(c, A0, R(V1) + R(V0));
L_8003FEA8:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = (u32)((s32)R(T4) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FEC4;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_8003FEC4:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T0) >> 16));
    R(V0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_8003FF0C;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FEF4;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003FEF4:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FF0C;
    set_reg(c, V0, (u32)((s32)R(T0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8003FF0C:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_8003FF4C:;
    set_reg(c, V0, R(T5) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_8003FF7C;
    }
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V1, R(V0) + 0x2);
    load_signed_half(c, A0, R(V0) + 0x6);
    set_reg(c, V0, (s32)R(A3) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0x2;
        if (guest_branch(c, taken))
            goto L_8003FF80;
    }
    set_reg(c, V0, (s32)R(A0) < (s32)R(A3));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FFCC;
L_8003FF7C:;
    set_reg(c, V0, R(T5) & 0x2);
L_8003FF80:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T2) << 1;
        if (guest_branch(c, taken))
            goto L_8003FFAC;
    }
    set_reg(c, V0, R(V0) + R(T3));
    load_signed_half(c, V1, R(V0) + 0x2);
    load_signed_half(c, A0, R(V0) + 0x6);
    set_reg(c, V0, (s32)R(A3) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0x1;
        if (guest_branch(c, taken))
            goto L_8003FFB0;
    }
    set_reg(c, V0, (s32)R(A0) < (s32)R(A3));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003FFCC;
L_8003FFAC:;
    set_reg(c, V0, R(T5) & 0x1);
L_8003FFB0:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003FCB4;
    }
    load_signed_half(c, V1, R(T3) + 0xe);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A3) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0xf;
        if (guest_branch(c, taken))
            goto L_8003FCB4;
    }
L_8003FFCC:;
    load_word(c, V0, R(GP) + 0x360);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040100;
    }
    load_word(c, V0, R(GP) + 0x2e4);
    guest_nop(c);
    load_signed_half(c, A0, R(V0));
    guest_nop(c);
    nc_mult(c, R(A0), R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T0), R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(V1), R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T1, R(GP) + 0x398);
    load_signed_half(c, T0, R(V0) + 0x4);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A0) - R(V1));
    R(T2) = R(T1) << 4;
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_80040044;
    set_reg(c, V0, 0xff0000);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V1, R(V1) + R(V0));
L_80040044:;
    nc_mult(c, R(T0), R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T4, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T0), R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T4), R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(V0), R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V1) >> 24));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(T2));
    store_word(c, R(AT) - 0x5c9c, R(V0));
    set_reg(c, V0, R(T1) + 0x1);
    store_word(c, R(GP) + 0x398, R(V0));
    set_reg(c, T0, c->lo);
    set_reg(c, V1, R(A0) - R(T0));
    R(V0) = (u32)((s32)R(V1) >> 24);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_800400B0;
    set_reg(c, V0, 0xff0000);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, (u32)((s32)R(V1) >> 24));
L_800400B0:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(T2));
    store_word(c, R(AT) - 0x5c94, R(V0));
    set_reg(c, V0, R(T5) & 0xf);
L_800400C0:;
    if (guest_branch(c, R(V0) == 0))
        goto L_800400E0;
L_800400C8:;
    load_signed_half(c, V0, R(T3) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    R(T3) = R(T3) + R(V0);
    guest_branch(c, true);
    goto L_800400E4;
L_800400E0:;
    set_reg(c, T3, R(T3) + 0xa);
L_800400E4:;
    set_reg(c, T5, (u32)((s32)R(T5) >> 4));
    set_reg(c, A0, R(T6));
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < (s32)R(S2));
    R(T0) = R(T7);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003FB74;
L_800400FC:;
    set_reg(c, V0, 0);
L_80040100:;
    load_word(c, S3, R(SP) + 0x14);
    load_word(c, S2, R(SP) + 0x10);
    load_word(c, S1, R(SP) + 0xc);
    load_word(c, S0, R(SP) + 0x8);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80040768(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, T7, R(V1) + R(V0));
    load_signed_half(c, V0, R(T7) + 0xe);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x30);
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    R(SP) = R(SP) - 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80040BD4;
    load_signed_half(c, V0, R(T7) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x30);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    load_signed_half(c, V0, R(T7) + 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x30);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    load_signed_half(c, V0, R(T7) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x30);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    set_reg(c, T8, 0);
    load_word(c, T2, R(T7) + 0x1c);
    load_word(c, T4, R(T7) + 0x18);
    load_word(c, V0, R(T7) + 0x4);
    load_signed_half(c, T1, R(T2) + 0x2);
    load_signed_half(c, V1, R(T2));
    set_reg(c, T2, R(T2) + 0x4);
    set_reg(c, T9, R(V0) & 0xf);
    R(A0) = -R(V1);
    if (guest_branch(c, R(T9) == 0))
        goto L_80040BD4;
L_80040808:;
    load_signed_half(c, V1, R(T2));
    load_word(c, V0, R(T7));
    load_signed_half(c, T6, R(T2) + 0x2);
    set_reg(c, V0, R(V0) & 0x800);
    R(T5) = -R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_80040840;
    set_reg(c, V0, R(T4) & 0x7);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(T5) < (s32)R(A0);
        if (guest_branch(c, taken))
            goto L_80040844;
    }
    set_reg(c, V0, R(T4) & 0x8);
    if (guest_branch(c, R(V0) != 0))
        goto L_80040BA0;
    R(T2) = R(T2) + 0xa;
    guest_branch(c, true);
    goto L_80040BBC;
L_80040840:;
    set_reg(c, V0, (s32)R(T5) < (s32)R(A0));
L_80040844:;
    R(T0) = R(T5) - 0x40;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040854;
    R(T3) = R(A0) + 0x40;
    guest_branch(c, true);
    goto L_8004085C;
L_80040854:;
    set_reg(c, T3, R(T5) + 0x40);
    set_reg(c, T0, R(A0) - 0x40);
L_8004085C:;
    set_reg(c, V0, (s32)R(T6) < (s32)R(T1));
    R(V1) = R(T6) - 0x40;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040870;
    R(A0) = R(T1) + 0x40;
    guest_branch(c, true);
    goto L_80040878;
L_80040870:;
    set_reg(c, A0, R(T6) + 0x40);
    set_reg(c, V1, R(T1) - 0x40);
L_80040878:;
    set_reg(c, V0, (s32)R(A1) < (s32)R(T0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    set_reg(c, V0, (s32)R(T3) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    set_reg(c, V0, (s32)R(A2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    set_reg(c, V0, (s32)R(A0) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    load_word(c, V0, R(T7));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    set_reg(c, V0, R(T4) & 0x1);
    R(A0) = 0x6;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040A08;
    load_signed_half(c, V0, R(T2) + 0x12);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    {
        const bool taken = R(A3) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    load_signed_half(c, V0, R(T2) + 0xe);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    {
        const bool taken = R(A3) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    load_signed_half(c, V0, R(T2) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(V0) + 0xc);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T3, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T3) >> 16));
    R(T0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_80040980;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(T0) == 0))
        goto L_80040964;
    set_reg(c, V0, R(T0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    set_reg(c, A0, R(V1) + R(V0));
L_80040964:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = (u32)((s32)R(T3) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_80040980;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_80040980:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T0) >> 16));
    R(V0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_800409C8;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_800409B0;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_800409B0:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_800409C8;
    set_reg(c, V0, (u32)((s32)R(T0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_800409C8:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_80040A08:;
    set_reg(c, V0, R(T4) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_80040B5C;
    }
    set_reg(c, V1, R(V0) + R(T2));
    load_signed_half(c, V0, R(V1) + 0x6);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    {
        const bool taken = R(A3) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    load_signed_half(c, V0, R(V1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    {
        const bool taken = R(A3) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    load_signed_half(c, V0, R(V1) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T3, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T3) >> 16));
    R(T0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_80040AD4;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(T0) == 0))
        goto L_80040AB8;
    set_reg(c, V0, R(T0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    set_reg(c, A0, R(V1) + R(V0));
L_80040AB8:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = (u32)((s32)R(T3) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_80040AD4;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_80040AD4:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, T1, (u32)((s32)R(T0) >> 16));
    R(V0) = R(T1) & 0xff;
    if (guest_branch(c, R(T1) == 0))
        goto L_80040B1C;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040B04;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_80040B04:;
    set_reg(c, V0, R(T1) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040B1C;
    set_reg(c, V0, (u32)((s32)R(T0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_80040B1C:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_80040B5C:;
    set_reg(c, V0, R(T4) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_80040B94;
    }
    set_reg(c, V1, R(V0) + R(T2));
    load_signed_half(c, V0, R(V1) + 0x6);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    {
        const bool taken = R(A3) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
    load_signed_half(c, V0, R(V1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    {
        const bool taken = R(A3) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80040BD8;
    }
L_80040B94:;
    set_reg(c, V0, R(T4) & 0xf);
    if (guest_branch(c, R(V0) == 0))
        goto L_80040BB8;
L_80040BA0:;
    load_signed_half(c, V0, R(T2) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    R(T2) = R(T2) + R(V0);
    guest_branch(c, true);
    goto L_80040BBC;
L_80040BB8:;
    set_reg(c, T2, R(T2) + 0xa);
L_80040BBC:;
    set_reg(c, T4, (u32)((s32)R(T4) >> 4));
    set_reg(c, A0, R(T5));
    set_reg(c, T8, R(T8) + 0x1);
    set_reg(c, V0, (s32)R(T8) < (s32)R(T9));
    R(T1) = R(T6);
    if (guest_branch(c, R(V0) != 0))
        goto L_80040808;
L_80040BD4:;
    set_reg(c, V0, 0);
L_80040BD8:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_80041194(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x28, R(S6));
    set_reg(c, S6, R(A1));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x2c, R(RA));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    load_word(c, V0, R(S0) + 0x2d0);
    set_reg(c, V1, 0x90000);
    set_reg(c, V0, R(V0) & R(V1));
    R(S5) = R(A2);
    if (guest_branch(c, R(V0) == 0))
        goto L_800411DC;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_80041514;
L_800411DC:;
    load_byte(c, S4, R(S0) + 0x397);
    set_reg(c, S3, 0);
    set_reg(c, V0, R(S3) << 2);
L_800411E8:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, A2, R(AT) - 0x1560);
    guest_nop(c);
    R(V0) = 0x12000000;
    if (guest_branch(c, R(A2) == 0))
        goto L_80041500;
    load_word(c, A0, R(A2) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(A0) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041500;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80041230;
    if (guest_branch(c, (s32)R(A0) < 0))
        goto L_80041500;
L_80041230:;
    R(V1) = 0x90000;
    if (guest_branch(c, R(A2) == R(S0)))
        goto L_80041500;
    load_word(c, V0, R(A2) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & 0x8;
        if (guest_branch(c, taken))
            goto L_80041500;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_80041268;
    load_word(c, V0, R(A2) + 0x27c);
    load_word(c, V1, R(A2) + 0x284);
    set_reg(c, S2, (u32)((s32)R(V0) >> 8));
    R(S1) = (u32)((s32)R(V1) >> 8);
    guest_branch(c, true);
    goto L_80041288;
L_80041268:;
    load_signed_half(c, A1, R(A2) + 0x29c);
    load_word(c, V1, R(A2) + 0x27c);
    load_signed_half(c, A0, R(A2) + 0x2a0);
    load_word(c, V0, R(A2) + 0x284);
    set_reg(c, S2, R(V1) + R(A1));
    set_reg(c, S1, R(V0) - R(A0));
    set_reg(c, S2, (u32)((s32)R(S2) >> 8));
    set_reg(c, S1, (u32)((s32)R(S1) >> 8));
L_80041288:;
    load_word(c, V0, R(S0) + 0x2dc);
    load_word(c, V1, R(A2) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800412A4;
    set_reg(c, V0, -R(V0));
L_800412A4:;
    set_reg(c, V0, (s32)R(V0) < 208);
    R(A0) = R(S6) - R(S2);
    if (guest_branch(c, R(V0) == 0))
        goto L_80041500;
    load_byte(c, A1, R(A2) + 0x397);
    R(V0) = R(A0);
    if (guest_branch(c, (s32)R(A0) >= 0))
        goto L_800412C0;
    set_reg(c, V0, -R(V0));
L_800412C0:;
    set_reg(c, V1, R(S4) + R(A1));
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S5) - R(S1);
        if (guest_branch(c, taken))
            goto L_800412E8;
    }
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800412DC;
    set_reg(c, V0, -R(V0));
L_800412DC:;
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041500;
L_800412E8:;
    nc_mult(c, R(A0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(S5) - R(S1));
    guest_nop(c);
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    set_reg(c, A0, R(V1) + R(A3));
    nc_mult(c, R(S4), R(S4));
    if (guest_branch(c, R(A0) == 0))
        goto L_80041510;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041500;
    load_word(c, V0, R(GP) + 0x360);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80041514;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) != 0))
        goto L_80041378;
    load_word(c, V0, R(A2) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    R(V1) = 0x2000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_80041378;
    load_word(c, V0, R(S0) + 0x2cc);
    R(V0) = R(V0) | R(V1);
    guest_branch(c, true);
    goto L_80041384;
L_80041378:;
    load_word(c, V0, R(S0) + 0x2cc);
    set_reg(c, V1, 0x4000000);
    set_reg(c, V0, R(V0) | R(V1));
L_80041384:;
    MEM_W32(R(S0) + 0x2cc, R(V0));
    guest_call(c, 0x800475e4, 0x8004138c);
    load_word(c, A0, R(GP) + 0x2e4);
    guest_nop(c);
    load_signed_half(c, V1, R(A0));
    set_reg(c, A2, R(S1) - R(S5));
    set_reg(c, V1, R(V1) << 10);
    set_reg(c, V1, -R(V1));
    nc_mult(c, R(A2), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V1, R(A0) + 0x4);
    set_reg(c, T0, c->lo);
    set_reg(c, A3, R(S2) - R(S6));
    set_reg(c, V1, R(V1) << 10);
    nc_mult(c, R(A3), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, R(V0));
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(T0) + R(V1));
    R(A0) = R(A2) << 10;
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004146C;
    set_reg(c, V0, R(A2) << 10);
    set_reg(c, V0, -R(V0));
    nc_div(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(A1) != 0))
        goto L_800413E8;
    nc_break(c, 0x800413e4, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800413E8:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(A1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80041400;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80041400;
    nc_break(c, 0x800413fc, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80041400:;
    set_reg(c, V0, c->lo);
    set_reg(c, V1, R(A3) << 10);
    guest_nop(c);
    nc_div(c, R(V1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(A1) != 0))
        goto L_8004141C;
    nc_break(c, 0x80041418, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004141C:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(A1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80041434;
    }
    if (guest_branch(c, R(V1) != R(AT)))
        goto L_80041434;
    nc_break(c, 0x80041430, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80041434:;
    set_reg(c, V1, c->lo);
    load_word(c, A0, R(GP) + 0x398);
    guest_nop(c);
    set_reg(c, A0, R(A0) << 4);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A0));
    store_word(c, R(AT) - 0x5c9c, R(V0));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A0));
    store_word(c, R(AT) - 0x5c94, R(V1));
    guest_branch(c, true);
    goto L_800414F0;
L_8004146C:;
    nc_div(c, R(A0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(A1) != 0))
        goto L_8004147C;
    nc_break(c, 0x80041478, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004147C:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(A1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80041494;
    }
    if (guest_branch(c, R(A0) != R(AT)))
        goto L_80041494;
    nc_break(c, 0x80041490, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80041494:;
    set_reg(c, A0, c->lo);
    set_reg(c, V1, R(A3) << 10);
    set_reg(c, V1, -R(V1));
    nc_div(c, R(V1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(A1) != 0))
        goto L_800414B0;
    nc_break(c, 0x800414ac, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800414B0:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(A1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800414C8;
    }
    if (guest_branch(c, R(V1) != R(AT)))
        goto L_800414C8;
    nc_break(c, 0x800414c4, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800414C8:;
    set_reg(c, V1, c->lo);
    load_word(c, V0, R(GP) + 0x398);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    store_word(c, R(AT) - 0x5c9c, R(A0));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    store_word(c, R(AT) - 0x5c94, R(V1));
L_800414F0:;
    load_word(c, V0, R(GP) + 0x398);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_word(c, R(GP) + 0x398, R(V0));
L_80041500:;
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, (s32)R(S3) < 41);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S3) << 2;
        if (guest_branch(c, taken))
            goto L_800411E8;
    }
L_80041510:;
    set_reg(c, V0, 0);
L_80041514:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S6, R(SP) + 0x28);
    load_word(c, S5, R(SP) + 0x24);
    load_word(c, S4, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80041ED4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0xe8);
    store_word(c, R(SP) + 0xd4, R(S5));
    set_reg(c, S5, R(A0));
    store_word(c, R(SP) + 0xe0, R(FP));
    set_reg(c, FP, 0);
    store_word(c, R(SP) + 0xe4, R(RA));
    store_word(c, R(SP) + 0xdc, R(S7));
    store_word(c, R(SP) + 0xd8, R(S6));
    store_word(c, R(SP) + 0xd0, R(S4));
    store_word(c, R(SP) + 0xcc, R(S3));
    store_word(c, R(SP) + 0xc8, R(S2));
    store_word(c, R(SP) + 0xc4, R(S1));
    store_word(c, R(SP) + 0xc0, R(S0));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    R(S7) = 0;
    if (guest_branch(c, R(V0) != 0))
        goto L_800424EC;
    load_word(c, V0, R(V1) + 0x4);
    set_reg(c, V1, 0x2000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800424EC;
    load_word(c, S4, R(S5));
    guest_nop(c);
    if (guest_branch(c, R(S4) == 0))
        goto L_800424EC;
    load_word(c, A1, R(S4) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(A1) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80041FD4;
    load_byte(c, V1, R(S4) + 0x38a);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0x1);
    set_reg(c, V0, R(V0) < 0x2);
    R(A0) = R(V1) & 0xff;
    if (guest_branch(c, R(V0) != 0))
        goto L_800424EC;
    set_reg(c, V0, 0x4);
    if (guest_branch(c, R(A0) == R(V0)))
        goto L_800424EC;
    load_byte(c, V0, R(S4) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0xb);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xf;
        if (guest_branch(c, taken))
            goto L_800424EC;
    }
    {
        const bool taken = R(A0) == R(V0);
        R(V0) = R(V1) - 0x20;
        if (guest_branch(c, taken))
            goto L_800424EC;
    }
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x20000;
    if (guest_branch(c, R(V0) != 0))
        goto L_800424EC;
    load_word(c, V0, R(S4) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800424EC;
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x779c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x50);
    if (guest_branch(c, R(V0) != 0))
        goto L_800424EC;
L_80041FD4:;
    load_word(c, V0, R(S5) + 0x2dc);
    load_word(c, V1, R(S4) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80041FF0;
    set_reg(c, V0, -R(V0));
L_80041FF0:;
    set_reg(c, V0, (s32)R(V0) < 208);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x40000;
        if (guest_branch(c, taken))
            goto L_800424EC;
    }
    set_reg(c, V0, R(A1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_800424EC;
    load_byte(c, V1, R(S4) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = R(V1) & 0xff;
    if (guest_branch(c, R(V0) != 0))
        goto L_800424EC;
    set_reg(c, V0, 0x18);
    R(A0) = R(S4);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_800424EC;
    R(A1) = R(S5);
    guest_call(c, 0x8004ce18, 0x80042034);
    load_word(c, V1, R(S5) + 0x2f0);
    guest_nop(c);
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(T3) = 0x8;
    if (guest_branch(c, R(V1) != 0))
        goto L_800424EC;
    set_reg(c, T2, R(SP) + 0x20);
    set_reg(c, T1, R(SP) + 0x60);
    load_word(c, S3, R(S5) + 0x274);
    load_word(c, T0, R(S5) + 0x278);
L_80042058:;
    if (guest_branch(c, R(S3) == 0))
        goto L_80042148;
L_80042060:;
    load_byte(c, V0, R(S3) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(S5) + R(V0));
    load_half(c, V0, R(V0) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) != 0))
        goto L_80042148;
    load_word(c, V0, R(S3) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x6);
    load_word(c, A1, R(S3) + 0x3c);
    R(S2) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80042148;
    set_reg(c, V0, R(S7) << 3);
    set_reg(c, A3, R(V0) + R(T1));
    set_reg(c, A2, R(V0) + R(T2));
    set_reg(c, A0, R(A1) + 0xc);
L_800420AC:;
    if (guest_branch(c, R(S7) == R(T3)))
        goto L_80042148;
    load_word(c, V0, R(A1));
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A2), R(V0));
    load_word(c, V0, R(A0) - 0x8);
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A2) + 0x2, R(V0));
    load_word(c, V0, R(A0) - 0x4);
    load_half(c, V1, R(A0));
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A2) + 0x4, R(V0));
    load_word(c, V1, R(A1));
    load_half(c, V0, R(A0));
    set_reg(c, S7, R(S7) + 0x1);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A3), R(V0));
    load_word(c, V1, R(A0) - 0x8);
    load_half(c, V0, R(A0));
    set_reg(c, A1, R(A1) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A3) + 0x2, R(V0));
    load_word(c, V1, R(A0) - 0x4);
    load_half(c, V0, R(A0));
    set_reg(c, A2, R(A2) + 0x8);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A3) + 0x4, R(V0));
    load_word(c, V0, R(S3) + 0x38);
    set_reg(c, A0, R(A0) + 0x10);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V0));
    R(A3) = R(A3) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_800420AC;
L_80042148:;
    if (guest_branch(c, R(T0) == 0))
        goto L_80042238;
    load_byte(c, V0, R(T0) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(S5) + R(V0));
    load_half(c, V0, R(V0) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) != 0))
        goto L_80042238;
    load_word(c, V0, R(T0) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x6);
    load_word(c, A1, R(T0) + 0x3c);
    R(S2) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80042238;
    set_reg(c, V0, R(S7) << 3);
    set_reg(c, A3, R(V0) + R(T1));
    set_reg(c, A2, R(V0) + R(T2));
    set_reg(c, A0, R(A1) + 0xc);
L_8004219C:;
    if (guest_branch(c, R(S7) == R(T3)))
        goto L_80042238;
    load_word(c, V0, R(A1));
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A2), R(V0));
    load_word(c, V0, R(A0) - 0x8);
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A2) + 0x2, R(V0));
    load_word(c, V0, R(A0) - 0x4);
    load_half(c, V1, R(A0));
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A2) + 0x4, R(V0));
    load_word(c, V1, R(A1));
    load_half(c, V0, R(A0));
    set_reg(c, S7, R(S7) + 0x1);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A3), R(V0));
    load_word(c, V1, R(A0) - 0x8);
    load_half(c, V0, R(A0));
    set_reg(c, A1, R(A1) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A3) + 0x2, R(V0));
    load_word(c, V1, R(A0) - 0x4);
    load_half(c, V0, R(A0));
    set_reg(c, A2, R(A2) + 0x8);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A3) + 0x4, R(V0));
    load_word(c, V0, R(T0) + 0x38);
    set_reg(c, A0, R(A0) + 0x10);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V0));
    R(A3) = R(A3) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004219C;
L_80042238:;
    if (guest_branch(c, R(S3) == 0))
        goto L_80042244;
    load_word(c, S3, R(S3) + 0x4);
L_80042244:;
    if (guest_branch(c, R(T0) == 0))
        goto L_80042250;
    load_word(c, T0, R(T0) + 0x4);
L_80042250:;
    if (guest_branch(c, R(S3) != 0))
        goto L_80042060;
    R(S6) = 0;
    if (guest_branch(c, R(T0) != 0))
        goto L_80042058;
L_80042260:;
    load_word(c, V0, R(S4) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x20;
        if (guest_branch(c, taken))
            goto L_8004227C;
    }
    if (guest_branch(c, R(S6) == R(V0)))
        goto L_800424DC;
L_8004227C:;
    set_reg(c, V0, R(S6) << 2);
    set_reg(c, V0, R(V0) + R(S4));
    load_word(c, S3, R(V0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(S3) == 0))
        goto L_800424DC;
    load_word(c, S0, R(S3) + 0x3c);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_800424DC;
    load_word(c, V0, R(S3) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    R(S2) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800424DC;
    set_reg(c, S1, R(S0) + 0x8);
L_800422C0:;
    R(T0) = 0;
    if (guest_branch(c, (s32)R(S7) <= 0))
        goto L_800424BC;
    set_reg(c, A2, R(T0) << 3);
L_800422CC:;
    set_reg(c, V0, R(SP) + 0x60);
    set_reg(c, A3, R(V0) + R(A2));
    load_signed_half(c, A1, R(S1) + 0x4);
    load_word(c, A0, R(S0));
    load_signed_half(c, V1, R(A3));
    set_reg(c, V0, R(A0) - R(A1));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(SP) + 0x20;
    if (guest_branch(c, R(V1) != 0))
        goto L_800424AC;
    set_reg(c, A2, R(V0) + R(A2));
    load_signed_half(c, V1, R(A2));
    set_reg(c, V0, R(A0) + R(A1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800424AC;
    load_word(c, A0, R(S1) - 0x4);
    load_signed_half(c, V1, R(A3) + 0x2);
    set_reg(c, V0, R(A0) - R(A1));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(A0) + R(A1);
    if (guest_branch(c, R(V1) != 0))
        goto L_800424AC;
    load_signed_half(c, V1, R(A2) + 0x2);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800424AC;
    load_word(c, A0, R(S1));
    load_signed_half(c, V1, R(A3) + 0x4);
    set_reg(c, V0, R(A0) - R(A1));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(A0) + R(A1);
    if (guest_branch(c, R(V1) != 0))
        goto L_800424AC;
    load_signed_half(c, V1, R(A2) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_800424AC;
    }
    load_word(c, V1, R(S4) + 0x2cc);
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(V0));
    if (guest_branch(c, R(V1) == 0))
        goto L_80042384;
    R(A0) = R(S4);
    guest_call(c, 0x80051fa0, 0x8004237c);
    R(S2) = R(S2) + 0x1;
    guest_branch(c, true);
    goto L_800424C0;
L_80042384:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800423F0;
    load_word(c, V0, R(S5));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) != 0))
        goto L_800423F0;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x3fb4);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < 12001);
    R(A0) = R(S4);
    if (guest_branch(c, R(V0) != 0))
        goto L_800423F0;
    set_reg(c, A1, R(S0));
    set_reg(c, A2, R(S6));
    R(A3) = 0x1;
    guest_call(c, 0x80051c40, 0x800423ec);
    set_reg(c, FP, R(V0));
L_800423F0:;
    load_byte(c, V0, R(S5) + 0x38a);
    guest_nop(c);
    set_reg(c, V1, R(V0) - 0x5);
    set_reg(c, V0, R(V1) < 0xa);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 2;
        if (guest_branch(c, taken))
            goto L_80042480;
    }
    set_reg(c, AT, 0x80020000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) - 0x7a58);
    guest_nop(c);
    {
        const u32 target = R(V0);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        switch (target) {
        case 0x80042420:
            goto L_80042420;
        case 0x80042438:
            goto L_80042438;
        case 0x80042450:
            goto L_80042450;
        case 0x80042468:
            goto L_80042468;
        case 0x80042480:
            goto L_80042480;
        default:
            nc_jump(c, target);
            return true;
        }
    }
L_80042420:;
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S4));
    set_reg(c, A2, R(S5));
    set_reg(c, A3, R(S0));
    R(V0) = 0x23;
    guest_branch(c, true);
    goto L_80042494;
L_80042438:;
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S4));
    set_reg(c, A2, R(S5));
    set_reg(c, A3, R(S0));
    R(V0) = 0x24;
    guest_branch(c, true);
    goto L_80042494;
L_80042450:;
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S4));
    set_reg(c, A2, R(S5));
    set_reg(c, A3, R(S0));
    R(V0) = 0x25;
    guest_branch(c, true);
    goto L_80042494;
L_80042468:;
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S4));
    set_reg(c, A2, R(S5));
    set_reg(c, A3, R(S0));
    R(V0) = 0x26;
    guest_branch(c, true);
    goto L_80042494;
L_80042480:;
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S4));
    set_reg(c, A2, R(S5));
    set_reg(c, A3, R(S0));
    set_reg(c, V0, 0x22);
L_80042494:;
    store_word(c, R(SP) + 0x10, R(FP));
    store_word(c, R(SP) + 0x14, 0);
    MEM_W32(R(SP) + 0x18, R(V0));
    guest_call(c, 0x8004e2a0, 0x800424a4);
    guest_branch(c, true);
    goto L_800424EC;
L_800424AC:;
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, V0, (s32)R(T0) < (s32)R(S7));
    R(A2) = R(T0) << 3;
    if (guest_branch(c, R(V0) != 0))
        goto L_800422CC;
L_800424BC:;
    set_reg(c, S2, R(S2) + 0x1);
L_800424C0:;
    load_word(c, V0, R(S3) + 0x38);
    set_reg(c, S1, R(S1) + 0x10);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V0));
    R(S0) = R(S0) + 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_800422C0;
L_800424DC:;
    set_reg(c, S6, R(S6) + 0x1);
    set_reg(c, V0, (s32)R(S6) < 48);
    if (guest_branch(c, R(V0) != 0))
        goto L_80042260;
L_800424EC:;
    load_word(c, RA, R(SP) + 0xe4);
    load_word(c, FP, R(SP) + 0xe0);
    load_word(c, S7, R(SP) + 0xdc);
    load_word(c, S6, R(SP) + 0xd8);
    load_word(c, S5, R(SP) + 0xd4);
    load_word(c, S4, R(SP) + 0xd0);
    load_word(c, S3, R(SP) + 0xcc);
    load_word(c, S2, R(SP) + 0xc8);
    load_word(c, S1, R(SP) + 0xc4);
    load_word(c, S0, R(SP) + 0xc0);
    set_reg(c, SP, R(SP) + 0xe8);
    guest_return(c);
    return true;
}

bool nc_psx2_80042520(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x68);
    set_reg(c, T0, R(A0));
    set_reg(c, A2, 0x80020000);
    set_reg(c, A2, R(A2) - 0x7ab8);
    set_reg(c, V0, R(SP) | R(A2));
    set_reg(c, V0, R(V0) & 0x3);
    R(A3) = R(SP);
    if (guest_branch(c, R(V0) == 0))
        goto L_800425B4;
    set_reg(c, T1, R(A2) + 0x60);
L_80042544:;
    R(V0) = nc_lwl(c, R(A2) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A2), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A2) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A2) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwl(c, R(A2) + 0xb, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwr(c, R(A2) + 0x8, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A1) = nc_lwl(c, R(A2) + 0xf, R(A1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A1) = nc_lwr(c, R(A2) + 0xc, R(A1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(A3) + 0x3, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A3), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(A3) + 0x7, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A3) + 0x4, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(A3) + 0xb, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A3) + 0x8, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(A3) + 0xf, R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A3) + 0xc, R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, R(A2) + 0x10);
    R(A3) = R(A3) + 0x10;
    if (guest_branch(c, R(A2) != R(T1)))
        goto L_80042544;
    guest_branch(c, true);
    goto L_800425E4;
L_80042598:;
    load_signed_half(c, V0, R(A0) + 0x2);
    guest_branch(c, true);
    goto L_800426A0;
L_800425A4:;
    set_reg(c, V0, R(SP) + R(A1));
    load_signed_half(c, V0, R(V0) + 0x62);
    guest_branch(c, true);
    goto L_800426A0;
L_800425B4:;
    set_reg(c, T1, R(A2) + 0x60);
L_800425B8:;
    load_word(c, V0, R(A2));
    load_word(c, V1, R(A2) + 0x4);
    load_word(c, A0, R(A2) + 0x8);
    load_word(c, A1, R(A2) + 0xc);
    store_word(c, R(A3), R(V0));
    store_word(c, R(A3) + 0x4, R(V1));
    store_word(c, R(A3) + 0x8, R(A0));
    store_word(c, R(A3) + 0xc, R(A1));
    set_reg(c, A2, R(A2) + 0x10);
    R(A3) = R(A3) + 0x10;
    if (guest_branch(c, R(A2) != R(T1)))
        goto L_800425B8;
L_800425E4:;
    set_reg(c, A1, 0x80090000);
    set_reg(c, A1, R(A1) - 0x1124);
    R(V0) = nc_lwl(c, R(A1) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A1), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A1) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A1) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x63, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x60, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x67, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x64, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, 0);
    load_byte(c, A1, R(T0) + 0x38a);
    set_reg(c, A0, R(SP));
L_80042618:;
    load_signed_half(c, V0, R(A0));
    guest_nop(c);
    R(V1) = R(V1) + 0x2;
    if (guest_branch(c, R(A1) == R(V0)))
        goto L_80042598;
    set_reg(c, V0, (s32)R(V1) < 48);
    R(A0) = R(A0) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_80042618;
    load_word(c, V0, R(T0) + 0x44);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004267C;
    load_byte(c, A0, R(T0) + 0x38b);
    set_reg(c, V0, 0xff);
    R(V1) = 0;
    if (guest_branch(c, R(A0) == R(V0)))
        goto L_8004267C;
    set_reg(c, A2, R(A0));
    set_reg(c, A0, R(SP));
L_8004265C:;
    load_signed_half(c, V0, R(A0) + 0x60);
    guest_nop(c);
    R(A1) = R(V1) << 1;
    if (guest_branch(c, R(A2) == R(V0)))
        goto L_800425A4;
    set_reg(c, V1, R(V1) + 0x2);
    set_reg(c, V0, (s32)R(V1) < 4);
    R(A0) = R(A0) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004265C;
L_8004267C:;
    load_word(c, V1, R(T0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V1, R(V1) & 0x8000);
    R(V0) = 0;
    if (guest_branch(c, R(V1) == 0))
        goto L_800426A0;
    load_byte(c, V0, R(T0) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V0) ^ 0x13);
    set_reg(c, V0, R(V0) < 0x1);
L_800426A0:;
    set_reg(c, SP, R(SP) + 0x68);
    guest_return(c);
    return true;
}

bool nc_psx2_800426AC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, T3, 0x800d0000);
    load_word(c, T3, R(T3) - 0x163c);
    set_reg(c, SP, R(SP) - 0x128);
    store_word(c, R(SP) + 0x118, R(S6));
    set_reg(c, S6, 0);
    store_word(c, R(SP) + 0x124, R(RA));
    store_word(c, R(SP) + 0x120, R(FP));
    store_word(c, R(SP) + 0x11c, R(S7));
    store_word(c, R(SP) + 0x114, R(S5));
    store_word(c, R(SP) + 0x110, R(S4));
    store_word(c, R(SP) + 0x10c, R(S3));
    store_word(c, R(SP) + 0x108, R(S2));
    store_word(c, R(SP) + 0x104, R(S1));
    store_word(c, R(SP) + 0x100, R(S0));
    load_word(c, V0, R(V1));
    set_reg(c, T0, 0);
    set_reg(c, V0, R(V0) & 0x8000);
    MEM_W32(R(SP) + 0xc0, R(T3));
    if (guest_branch(c, R(V0) != 0))
        goto L_80042D68;
    load_word(c, V0, R(V1) + 0x4);
    set_reg(c, V1, 0x2000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80042D68;
    load_byte(c, V1, R(T3) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = R(V1) & 0xff;
    if (guest_branch(c, R(V0) != 0))
        goto L_80042D68;
    set_reg(c, V0, 0x18);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80042D68;
    load_word(c, A0, R(SP) + 0xc0);
    MEM_W32(R(SP) + 0xf8, R(T0));
    guest_call(c, 0x80042520, 0x80042740);
    load_word(c, T0, R(SP) + 0xf8);
    MEM_W32(R(SP) + 0xc8, R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80042D68;
    load_word(c, T3, R(SP) + 0xc0);
    load_word(c, A0, R(SP) + 0xc0);
    load_byte(c, A1, R(T3) + 0x391);
    MEM_W32(R(SP) + 0xf8, R(T0));
    guest_call(c, 0x80041540, 0x80042760);
    set_reg(c, FP, R(V0));
    load_word(c, T0, R(SP) + 0xf8);
    if (guest_branch(c, R(FP) != 0))
        goto L_800427A0;
    load_word(c, T3, R(SP) + 0xc0);
    guest_nop(c);
    load_byte(c, V0, R(T3) + 0x391);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x21);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004279C;
    load_word(c, FP, R(T3) + 0xcc);
    guest_branch(c, true);
    goto L_800427A0;
L_8004279C:;
    load_word(c, FP, R(T3) + 0x274);
L_800427A0:;
    load_word(c, T3, R(SP) + 0xc0);
    load_word(c, A0, R(SP) + 0xc0);
    load_byte(c, A1, R(T3) + 0x390);
    MEM_W32(R(SP) + 0xf8, R(T0));
    guest_call(c, 0x80041540, 0x800427b4);
    set_reg(c, T1, R(V0));
    load_word(c, T0, R(SP) + 0xf8);
    if (guest_branch(c, R(T1) != 0))
        goto L_800427D0;
    load_word(c, T3, R(SP) + 0xc0);
    guest_nop(c);
    load_word(c, T1, R(T3) + 0x278);
L_800427D0:;
    if (guest_branch(c, R(FP) == 0))
        goto L_800428B8;
    load_word(c, V0, R(FP) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x6);
    load_word(c, S7, R(FP) + 0x3c);
    R(S5) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800428B8;
    set_reg(c, T2, 0x8);
    set_reg(c, A0, R(SP) + 0x20);
    set_reg(c, V0, R(T0) << 2);
    set_reg(c, A3, R(V0) + R(A0));
    set_reg(c, V1, R(SP) + 0x60);
    set_reg(c, V0, R(T0) << 3);
    set_reg(c, A2, R(V0) + R(V1));
    set_reg(c, A1, R(V0) + R(A0));
    set_reg(c, A0, R(S7) + 0xc);
L_80042814:;
    if (guest_branch(c, R(T0) == R(T2)))
        goto L_800428B8;
    load_word(c, V0, R(S7));
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1), R(V0));
    load_word(c, V0, R(A0) - 0x8);
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x2, R(V0));
    load_word(c, V0, R(A0) - 0x4);
    load_half(c, V1, R(A0));
    set_reg(c, S5, R(S5) + 0x1);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x4, R(V0));
    load_word(c, V1, R(S7));
    load_half(c, V0, R(A0));
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A2), R(V0));
    load_word(c, V1, R(A0) - 0x8);
    load_half(c, V0, R(A0));
    set_reg(c, A1, R(A1) + 0x8);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A2) + 0x2, R(V0));
    load_word(c, V1, R(A0) - 0x4);
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A2) + 0x4, R(V0));
    store_word(c, R(A3) + 0x80, R(S7));
    set_reg(c, S7, R(S7) + 0x10);
    load_word(c, V0, R(FP) + 0x38);
    set_reg(c, A3, R(A3) + 0x4);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S5) < (s32)R(V0));
    R(A2) = R(A2) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80042814;
L_800428B8:;
    if (guest_branch(c, R(T1) == 0))
        goto L_800429A0;
    load_word(c, V0, R(T1) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x6);
    load_word(c, S7, R(T1) + 0x3c);
    R(S5) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800429A0;
    set_reg(c, T2, 0x8);
    set_reg(c, A0, R(SP) + 0x20);
    set_reg(c, V0, R(T0) << 2);
    set_reg(c, A3, R(V0) + R(A0));
    set_reg(c, V1, R(SP) + 0x60);
    set_reg(c, V0, R(T0) << 3);
    set_reg(c, A2, R(V0) + R(V1));
    set_reg(c, A1, R(V0) + R(A0));
    set_reg(c, A0, R(S7) + 0xc);
L_800428FC:;
    if (guest_branch(c, R(T0) == R(T2)))
        goto L_800429A0;
    load_word(c, V0, R(S7));
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1), R(V0));
    load_word(c, V0, R(A0) - 0x8);
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x2, R(V0));
    load_word(c, V0, R(A0) - 0x4);
    load_half(c, V1, R(A0));
    set_reg(c, S5, R(S5) + 0x1);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x4, R(V0));
    load_word(c, V1, R(S7));
    load_half(c, V0, R(A0));
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A2), R(V0));
    load_word(c, V1, R(A0) - 0x8);
    load_half(c, V0, R(A0));
    set_reg(c, A1, R(A1) + 0x8);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A2) + 0x2, R(V0));
    load_word(c, V1, R(A0) - 0x4);
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A2) + 0x4, R(V0));
    store_word(c, R(A3) + 0x80, R(S7));
    set_reg(c, S7, R(S7) + 0x10);
    load_word(c, V0, R(T1) + 0x38);
    set_reg(c, A3, R(A3) + 0x4);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S5) < (s32)R(V0));
    R(A2) = R(A2) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_800428FC;
L_800429A0:;
    R(S7) = 0;
    if (guest_branch(c, R(T0) == 0))
        goto L_80042D68;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    guest_nop(c);
    R(T1) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80042D68;
    set_reg(c, V0, R(T1) << 2);
L_800429C0:;
    set_reg(c, AT, 0x800a0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) - 0x50bc);
    load_word(c, A1, R(SP) + 0xc0);
    store_word(c, R(SP) + 0xf8, R(T0));
    store_word(c, R(SP) + 0xfc, R(T1));
    R(A0) = R(S0);
    guest_call(c, 0x8004ce18, 0x800429e0);
    load_word(c, T3, R(SP) + 0xc0);
    load_word(c, T0, R(SP) + 0xf8);
    load_word(c, V1, R(T3) + 0x2f0);
    load_word(c, T1, R(SP) + 0xfc);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(V1) = 0x10000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_80042D50;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80042D50;
    load_word(c, V0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80042D50;
    set_reg(c, S3, 0);
    set_reg(c, V0, R(S3) << 2);
L_80042A2C:;
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, FP, R(V0) + 0x4c);
    guest_nop(c);
    R(V0) = R(S3) << 1;
    if (guest_branch(c, R(FP) == 0))
        goto L_80042D40;
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) != 0))
        goto L_80042D40;
    load_word(c, S2, R(FP) + 0x3c);
    guest_nop(c);
    if (guest_branch(c, R(S2) == 0))
        goto L_80042D40;
    load_word(c, V0, R(FP) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    R(S5) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80042D40;
    set_reg(c, S1, R(S2) + 0x8);
L_80042A84:;
    R(S4) = 0;
    if (guest_branch(c, (s32)R(T0) <= 0))
        goto L_80042D20;
    set_reg(c, A2, R(S4) << 3);
L_80042A90:;
    set_reg(c, V0, R(SP) + 0x60);
    set_reg(c, A3, R(V0) + R(A2));
    load_signed_half(c, A1, R(S1) + 0x4);
    load_word(c, A0, R(S2));
    load_signed_half(c, V1, R(A3));
    set_reg(c, V0, R(A0) - R(A1));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(SP) + 0x20;
    if (guest_branch(c, R(V1) != 0))
        goto L_80042D10;
    set_reg(c, A2, R(V0) + R(A2));
    load_signed_half(c, V1, R(A2));
    set_reg(c, V0, R(A0) + R(A1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80042D10;
    load_word(c, A0, R(S1) - 0x4);
    load_signed_half(c, V1, R(A3) + 0x2);
    set_reg(c, V0, R(A0) - R(A1));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(A0) + R(A1);
    if (guest_branch(c, R(V1) != 0))
        goto L_80042D10;
    load_signed_half(c, V1, R(A2) + 0x2);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80042D10;
    load_word(c, A0, R(S1));
    load_signed_half(c, V1, R(A3) + 0x4);
    set_reg(c, V0, R(A0) - R(A1));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(A0) + R(A1);
    if (guest_branch(c, R(V1) != 0))
        goto L_80042D10;
    load_signed_half(c, V1, R(A2) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_80042D10;
    }
    load_word(c, V1, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(V1) == 0))
        goto L_80042B54;
    store_word(c, R(SP) + 0xf8, R(T0));
    MEM_W32(R(SP) + 0xfc, R(T1));
    guest_call(c, 0x80051fa0, 0x80042b44);
    load_word(c, T0, R(SP) + 0xf8);
    load_word(c, T1, R(SP) + 0xfc);
    R(S5) = R(S5) + 0x1;
    guest_branch(c, true);
    goto L_80042D24;
L_80042B54:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x4000000);
    set_reg(c, V1, R(V1) & R(V0));
    R(V0) = 0x12;
    if (guest_branch(c, R(V1) == 0))
        goto L_80042C14;
    load_byte(c, V1, R(S0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xe;
        if (guest_branch(c, taken))
            goto L_80042C14;
    }
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80042BF0;
    }
    if (guest_branch(c, R(S3) != R(V0)))
        goto L_80042BF0;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) == 0))
        goto L_80042BF0;
    load_word(c, T3, R(SP) + 0xc8);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(T3));
    load_byte(c, V0, R(AT) + 0x4670);
    guest_nop(c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80042BF0;
    set_reg(c, A1, R(S2));
    set_reg(c, A2, 0x1);
    R(A3) = 0x1;
    guest_call(c, 0x80051c40, 0x80042bd8);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10f0);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3fc4, R(V1));
    R(S6) = R(V0);
    guest_branch(c, true);
    goto L_80042C14;
L_80042BF0:;
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = R(V1) & 0xff;
    if (guest_branch(c, R(V0) != 0))
        goto L_80042D68;
    set_reg(c, V0, 0x18);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80042D68;
L_80042C14:;
    R(V0) = R(S4) << 2;
    if (guest_branch(c, R(S6) != 0))
        goto L_80042CDC;
    load_word(c, T3, R(SP) + 0xc0);
    guest_nop(c);
    load_word(c, V0, R(T3) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_80042CC0;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x8);
    set_reg(c, V1, R(V1) & 0x38);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x100000;
        if (guest_branch(c, taken))
            goto L_80042C68;
    }
    load_word(c, V1, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(V0));
    R(A1) = R(S2);
    if (guest_branch(c, R(V1) == 0))
        goto L_80042CC4;
L_80042C68:;
    load_byte(c, V1, R(S0) + 0x38a);
    set_reg(c, V0, 0x3);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x4000000;
        if (guest_branch(c, taken))
            goto L_80042CD4;
    }
    load_word(c, T3, R(SP) + 0xc0);
    guest_nop(c);
    load_word(c, V1, R(T3) + 0x330);
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(V1) != 0))
        goto L_80042CC0;
    R(A0) = R(S0);
    guest_call(c, 0x80051b8c, 0x80042c9c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_80042CD4;
    }
    load_word(c, T3, R(SP) + 0xc0);
    guest_nop(c);
    load_word(c, V1, R(T3) + 0x330);
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(V1) == 0))
        goto L_80042CD4;
L_80042CC0:;
    set_reg(c, A1, R(S2));
L_80042CC4:;
    set_reg(c, A2, R(S3));
    R(A3) = 0x1;
    guest_call(c, 0x80051c40, 0x80042cd0);
    set_reg(c, S6, R(V0));
L_80042CD4:;
    R(V0) = R(S4) << 2;
    if (guest_branch(c, R(S6) == 0))
        goto L_80042CE4;
L_80042CDC:;
    set_reg(c, V0, R(SP) + R(V0));
    load_word(c, S7, R(V0) + 0xa0);
L_80042CE4:;
    set_reg(c, A0, R(FP));
    set_reg(c, A1, R(S0));
    load_word(c, A2, R(SP) + 0xc0);
    load_word(c, T3, R(SP) + 0xc8);
    set_reg(c, A3, R(S2));
    store_word(c, R(SP) + 0x10, R(S6));
    store_word(c, R(SP) + 0x14, R(S7));
    MEM_W32(R(SP) + 0x18, R(T3));
    guest_call(c, 0x8004e2a0, 0x80042d08);
    guest_branch(c, true);
    goto L_80042D68;
L_80042D10:;
    set_reg(c, S4, R(S4) + 0x1);
    set_reg(c, V0, (s32)R(S4) < (s32)R(T0));
    R(A2) = R(S4) << 3;
    if (guest_branch(c, R(V0) != 0))
        goto L_80042A90;
L_80042D20:;
    set_reg(c, S5, R(S5) + 0x1);
L_80042D24:;
    load_word(c, V0, R(FP) + 0x38);
    set_reg(c, S1, R(S1) + 0x10);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S5) < (s32)R(V0));
    R(S2) = R(S2) + 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_80042A84;
L_80042D40:;
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, (s32)R(S3) < 48);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S3) << 2;
        if (guest_branch(c, taken))
            goto L_80042A2C;
    }
L_80042D50:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    set_reg(c, T1, R(T1) + 0x1);
    set_reg(c, V0, (s32)R(T1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T1) << 2;
        if (guest_branch(c, taken))
            goto L_800429C0;
    }
L_80042D68:;
    load_word(c, RA, R(SP) + 0x124);
    load_word(c, FP, R(SP) + 0x120);
    load_word(c, S7, R(SP) + 0x11c);
    load_word(c, S6, R(SP) + 0x118);
    load_word(c, S5, R(SP) + 0x114);
    load_word(c, S4, R(SP) + 0x110);
    load_word(c, S3, R(SP) + 0x10c);
    load_word(c, S2, R(SP) + 0x108);
    load_word(c, S1, R(SP) + 0x104);
    load_word(c, S0, R(SP) + 0x100);
    set_reg(c, SP, R(SP) + 0x128);
    guest_return(c);
    return true;
}

bool nc_psx2_80042F68(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V1, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x20);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x200;
        if (guest_branch(c, taken))
            goto L_80043018;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80043018;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    if (guest_branch(c, R(V0) == 0))
        goto L_80042FC0;
    load_byte(c, V0, R(S0) + 0x39a);
    load_byte(c, V1, R(S0) + 0x39c);
    load_byte(c, A0, R(S0) + 0x38e);
    store_byte(c, R(S0) + 0x399, R(V0));
    store_byte(c, R(S0) + 0x39b, R(V1));
    store_byte(c, R(S0) + 0x38a, R(A0));
L_80042FC0:;
    load_byte(c, V0, R(S0) + 0x38a);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80042FE0;
    R(A0) = R(S0);
    guest_call(c, 0x80043944, 0x80042fd8);
    guest_branch(c, true);
    goto L_80043008;
L_80042FE0:;
    load_byte(c, V0, R(S0) + 0x39b);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80043000;
    R(A0) = R(S0);
    guest_call(c, 0x80043090, 0x80042ff8);
    guest_branch(c, true);
    goto L_80043008;
L_80043000:;
    R(A0) = R(S0);
    guest_call(c, 0x8004302c, 0x80043008);
L_80043008:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10e8);
    guest_nop(c);
    store_word(c, R(S0) + 0x2f4, R(V0));
L_80043018:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004302C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_reg(c, V1, 0);
L_80043038:;
    load_byte(c, A1, R(A0) + 0x39b);
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V1));
    load_byte(c, V0, R(AT) + 0x5be4);
    guest_nop(c);
    if (guest_branch(c, R(A1) != R(V0)))
        goto L_80043070;
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V1));
    load_byte(c, A2, R(AT) + 0x5be5);
    R(A3) = 0x1;
    guest_call(c, 0x800434fc, 0x80043068);
    guest_branch(c, true);
    goto L_80043080;
L_80043070:;
    set_reg(c, V1, R(V1) + 0x2);
    set_reg(c, V0, (s32)R(V1) < 40);
    if (guest_branch(c, R(V0) != 0))
        goto L_80043038;
L_80043080:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80043090(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_byte(c, V0, R(S0) + 0x39c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80043148;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80043110;
    guest_call(c, 0x800444dc, 0x800430cc);
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_80043110;
    }
    load_byte(c, V1, R(S0) + 0x39c);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_800430FC;
    }
    set_reg(c, A0, R(S0));
    R(A1) = 0;
    guest_branch(c, true);
    goto L_80043108;
L_800430FC:;
    R(A0) = R(S0);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80043110;
    set_reg(c, A1, 0x1);
L_80043108:;
    guest_call(c, 0x80044468, 0x80043110);
L_80043110:;
    load_byte(c, V0, R(S0) + 0x39d);
    load_byte(c, V1, R(S0) + 0x39b);
    set_reg(c, A0, R(S0));
    store_byte(c, R(S0) + 0x39c, 0);
    store_byte(c, R(S0) + 0x39a, 0);
    store_byte(c, R(S0) + 0x399, 0);
    store_byte(c, R(S0) + 0x39a, 0);
    store_byte(c, R(S0) + 0x399, 0);
    store_byte(c, R(S0) + 0x39e, R(V0));
    MEM_W8(R(S0) + 0x39d, (u8)R(V1));
    guest_call(c, 0x80039d68, 0x8004313c);
    set_reg(c, A0, R(S0));
    R(A1) = 0;
    guest_branch(c, true);
    goto L_800434E0;
L_80043148:;
    load_word(c, A0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x8000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80043290;
    }
    load_byte(c, V1, R(S0) + 0x399);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_800431AC;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x80043174);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) + R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x2);
L_800431AC:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800431EC;
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x800431bc);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) - R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
L_800431EC:;
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x4);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x8;
        if (guest_branch(c, taken))
            goto L_80043244;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x80043204);
    set_reg(c, V1, R(V0) >> 31);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V0, R(V0) - R(A0));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) + R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x8);
L_80043244:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800434E8;
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x80043254);
    set_reg(c, V1, R(V0) >> 31);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V0, R(V0) - R(A0));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) - R(T0));
    MEM_W32(R(V1) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_800434E8;
L_80043290:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x40000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & 0x1;
        if (guest_branch(c, taken))
            goto L_800434E8;
    }
    R(A0) = 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_800434E8;
    load_byte(c, V1, R(S0) + 0x399);
    guest_nop(c);
    R(V0) = 0x2;
    if (guest_branch(c, R(V1) != R(A0)))
        goto L_800432EC;
    load_byte(c, V0, R(S0) + 0x39a);
    guest_nop(c);
    {
        const bool taken = R(V0) == R(A0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800434E8;
    }
    store_byte(c, R(S0) + 0x39a, R(V0));
    R(A0) = R(S0);
    guest_call(c, 0x80039d68, 0x800432e0);
    set_reg(c, A0, R(S0));
    R(A1) = 0x2;
    guest_branch(c, true);
    goto L_800434E0;
L_800432EC:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004331C;
    load_byte(c, V0, R(S0) + 0x39a);
    guest_nop(c);
    {
        const bool taken = R(V0) == R(V1);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_800434E8;
    }
    store_byte(c, R(S0) + 0x39a, R(V0));
    R(A0) = R(S0);
    guest_call(c, 0x80039d68, 0x80043310);
    set_reg(c, A0, R(S0));
    R(A1) = 0x3;
    guest_branch(c, true);
    goto L_800434E0;
L_8004331C:;
    if (guest_branch(c, R(V1) != 0))
        goto L_800434E8;
    load_byte(c, V1, R(S0) + 0x39a);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0x1);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004336C;
    {
        const bool taken = R(V1) != R(A0);
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80043358;
    }
    load_word(c, A1, R(S0) + 0x98);
    set_reg(c, A2, 0x800d0000);
    load_signed_half(c, A2, R(A2) + 0x7ce4);
    guest_branch(c, true);
    goto L_80043364;
L_80043358:;
    load_word(c, A1, R(S0) + 0x94);
    set_reg(c, A2, 0x800d0000);
    load_signed_half(c, A2, R(A2) + 0x7ce6);
L_80043364:;
    R(A3) = 0x17ff;
    guest_call(c, 0x80034d68, 0x8004336c);
L_8004336C:;
    load_byte(c, V0, R(S0) + 0x399);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_800434E8;
    load_byte(c, V0, R(S0) + 0x39a);
    guest_nop(c);
    R(V1) = 0x80000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800433A4;
    store_byte(c, R(S0) + 0x39a, 0);
    R(A0) = R(S0);
    guest_call(c, 0x80039d68, 0x80043398);
    set_reg(c, A0, R(S0));
    R(A1) = 0;
    guest_branch(c, true);
    goto L_800434E0;
L_800433A4:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x80800000;
    if (guest_branch(c, R(V0) != 0))
        goto L_800434E8;
    load_byte(c, V0, R(S0) + 0x388);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, A0, R(AT) + 0x4a80);
    set_reg(c, V1, R(V1) | 0x8081);
    set_reg(c, A0, R(A0) << 12);
    nc_mult(c, R(A0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, 0x51eb0000);
    set_reg(c, A2, R(A2) | 0x851f);
    set_reg(c, T0, c->hi);
    set_reg(c, A1, R(T0) + R(A0));
    set_reg(c, V1, (u32)((s32)R(A1) >> 7));
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 1);
    nc_mult(c, R(V0), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    set_reg(c, T0, c->hi);
    set_reg(c, V1, (u32)((s32)R(T0) >> 5));
    set_reg(c, A2, R(V1) - R(V0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10f0);
    load_word(c, V0, R(S0) + 0x300);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, (s32)R(V1) < 2000);
    R(A1) = R(A1) - R(A0);
    if (guest_branch(c, R(V0) != 0))
        goto L_800434E8;
    load_signed_half(c, A0, R(S0) + 0x35a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A0) < (s32)R(A2));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_80043474;
    }
    load_byte(c, V1, R(S0) + 0x398);
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_800434E8;
    R(A0) = R(S0);
    guest_call(c, 0x80039d68, 0x80043468);
    set_reg(c, A0, R(S0));
    R(A1) = 0xa;
    guest_branch(c, true);
    goto L_800434E0;
L_80043474:;
    set_reg(c, V0, (s32)R(A0) < (s32)R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x9;
        if (guest_branch(c, taken))
            goto L_800434A4;
    }
    load_byte(c, V1, R(S0) + 0x398);
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_800434E8;
    R(A0) = R(S0);
    guest_call(c, 0x80039d68, 0x80043498);
    set_reg(c, A0, R(S0));
    R(A1) = 0x9;
    guest_branch(c, true);
    goto L_800434E0;
L_800434A4:;
    set_reg(c, V0, (s32)R(V1) < 8000);
    if (guest_branch(c, R(V0) != 0))
        goto L_800434E8;
    load_word(c, V0, R(S0));
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xc;
        if (guest_branch(c, taken))
            goto L_800434E8;
    }
    load_byte(c, V1, R(S0) + 0x398);
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_800434E8;
    R(A0) = R(S0);
    guest_call(c, 0x80039d68, 0x800434d8);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0xc);
L_800434E0:;
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x800434e8);
L_800434E8:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_800434FC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x18, R(S2));
    load_byte(c, V0, R(S0) + 0x39c);
    guest_nop(c);
    R(S2) = R(A2);
    if (guest_branch(c, R(V0) == R(S1)))
        goto L_800435A8;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80043544;
    guest_call(c, 0x800444dc, 0x80043544);
L_80043544:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x6;
        if (guest_branch(c, taken))
            goto L_80043568;
    }
    if (guest_branch(c, R(S1) != R(V0)))
        goto L_80043568;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x1638, 0);
L_80043568:;
    load_byte(c, V0, R(S0) + 0x39d);
    load_byte(c, V1, R(S0) + 0x39b);
    set_reg(c, A0, R(S0));
    store_byte(c, R(S0) + 0x39c, R(S1));
    store_byte(c, R(S0) + 0x39a, 0);
    store_byte(c, R(S0) + 0x399, 0);
    store_byte(c, R(S0) + 0x39e, R(V0));
    MEM_W8(R(S0) + 0x39d, (u8)R(V1));
    guest_call(c, 0x80039d68, 0x8004358c);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S2) << 16);
    set_reg(c, A1, (u32)((s32)R(A1) >> 16));
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x800435a0);
    guest_branch(c, true);
    goto L_800437EC;
L_800435A8:;
    R(V0) = R(A3) & 0x1;
    if (guest_branch(c, R(A3) == 0))
        goto L_800437EC;
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800436A4;
    }
    load_byte(c, V1, R(S0) + 0x399);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_80043608;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x800435d0);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) + R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x2);
L_80043608:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80043648;
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x80043618);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) - R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
L_80043648:;
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x4);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004369C;
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x80043660);
    set_reg(c, V1, R(V0) >> 31);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V0, R(V0) - R(A0));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) + R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
    load_byte(c, V1, R(S0) + 0x399);
L_8004369C:;
    R(V0) = 0x8;
    guest_branch(c, true);
    goto L_8004378C;
L_800436A4:;
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x2);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800436F4;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x800436bc);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) + R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x1);
L_800436F4:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80043734;
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x80043704);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) - R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
L_80043734:;
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x8);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_8004378C;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x8004374c);
    set_reg(c, V1, R(V0) >> 31);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V0, R(V0) - R(A0));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) + R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x4);
L_8004378C:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800437D4;
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x8004379c);
    set_reg(c, V1, R(V0) >> 31);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V0, R(V0) - R(A0));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V0) - R(T0));
    store_word(c, R(V1) + 0x48, R(V0));
L_800437D4:;
    load_byte(c, V0, R(S0) + 0x399);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_800437EC;
    R(A0) = R(S0);
    guest_call(c, 0x80043808, 0x800437ec);
L_800437EC:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8004382C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1);
    R(S1) = 0x147;
    if (guest_branch(c, R(V0) == 0))
        goto L_800438C0;
    set_reg(c, V0, R(V1) & 0x8000);
    if (guest_branch(c, R(V0) == 0))
        goto L_80043864;
    set_reg(c, S1, 0x1ea);
L_80043864:;
    load_byte(c, V1, R(S0) + 0x388);
    set_reg(c, V0, 0x1);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80043878;
    set_reg(c, S1, R(S1) + 0x51);
L_80043878:;
    load_word(c, V0, R(S0));
    guest_nop(c);
    R(V1) = 0x12080000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800438C0;
    load_word(c, V0, R(V0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_800438B0;
    set_reg(c, A1, 0);
    R(A2) = 0x1;
    guest_call(c, 0x8004f644, 0x800438a8);
    guest_branch(c, true);
    goto L_800438C0;
L_800438B0:;
    load_word(c, V1, R(S0) + 0x328);
    set_reg(c, V0, R(S1) << 1);
    R(V0) = R(V1) - R(V0);
    guest_branch(c, true);
    goto L_800438CC;
L_800438C0:;
    load_word(c, V1, R(S0) + 0x328);
    guest_nop(c);
    set_reg(c, V0, R(V1) - R(S1));
L_800438CC:;
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800438D8;
    set_reg(c, V0, R(V0) + 0xf);
L_800438D8:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V0, R(V1) - R(V0));
    store_word(c, R(S0) + 0x328, R(V0));
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_800438FC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_byte(c, V1, R(A0) + 0x398);
    set_reg(c, V0, 0x2a);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x3b;
        if (guest_branch(c, taken))
            goto L_8004391C;
    }
    R(V0) = 0x20;
    guest_branch(c, true);
    goto L_80043928;
L_8004391C:;
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80043934;
    }
    set_reg(c, V0, 0x21);
L_80043928:;
    MEM_W8(R(A0) + 0x38a, (u8)R(V0));
    guest_call(c, 0x80043944, 0x80043930);
    set_reg(c, V0, 0x1);
L_80043934:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80043944(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_800439DC;
    }
    load_byte(c, V1, R(S0) + 0x38a);
    guest_nop(c);
    R(S1) = 0;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800439E0;
    load_byte(c, V0, R(S0) + 0x38e);
    guest_nop(c);
    {
        const bool taken = R(V0) == R(V1);
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_800439E0;
    }
    store_byte(c, R(S0) + 0x38e, R(V0));
    store_byte(c, R(S0) + 0x39a, 0);
    MEM_W8(R(S0) + 0x399, (u8)0);
    guest_call(c, 0x80039d68, 0x8004399c);
    load_byte(c, V0, R(S0) + 0x3a0);
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A1, R(AT) - 0x3f42);
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x800439bc);
    load_byte(c, V0, R(S0) + 0x3a0);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) - 0x3f20);
    guest_nop(c);
    store_byte(c, R(S0) + 0x38a, R(V0));
L_800439DC:;
    set_reg(c, S1, 0);
L_800439E0:;
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(S1));
    load_byte(c, A1, R(AT) + 0x5c0c);
    load_byte(c, V1, R(S0) + 0x38a);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(A1)))
        goto L_80043A3C;
    load_byte(c, V0, R(S0) + 0x38e);
    guest_nop(c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_80043A4C;
    store_byte(c, R(S0) + 0x38e, R(A1));
    store_byte(c, R(S0) + 0x39a, 0);
    MEM_W8(R(S0) + 0x399, (u8)0);
    guest_call(c, 0x80039d68, 0x80043a1c);
    set_reg(c, A0, R(S0));
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(S1));
    load_byte(c, A1, R(AT) + 0x5c0d);
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x80043a34);
    guest_branch(c, true);
    goto L_80043A4C;
L_80043A3C:;
    set_reg(c, S1, R(S1) + 0x2);
    set_reg(c, V0, (s32)R(S1) < 64);
    if (guest_branch(c, R(V0) != 0))
        goto L_800439E0;
L_80043A4C:;
    load_byte(c, V1, R(S0) + 0x399);
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_80043A98;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x80043a64);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, A3, c->lo);
    set_reg(c, V0, R(V0) + R(A3));
    MEM_W32(R(V1) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_80043AE4;
L_80043A98:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80043ADC;
    R(A0) = R(S0);
    guest_call(c, 0x8004382c, 0x80043aa8);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    load_word(c, A0, R(S0) + 0x2f4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    set_reg(c, A3, c->lo);
    set_reg(c, V0, R(V0) - R(A3));
    MEM_W32(R(V1) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_80043AE4;
L_80043ADC:;
    R(A0) = R(S0);
    guest_call(c, 0x80043808, 0x80043ae4);
L_80043AE4:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80043AFC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(S0) + 0x40);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80043BA0;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    if (guest_branch(c, R(V0) == 0))
        goto L_80043B48;
    load_byte(c, V0, R(S0) + 0x39a);
    load_byte(c, V1, R(S0) + 0x39c);
    load_byte(c, A0, R(S0) + 0x38e);
    store_byte(c, R(S0) + 0x399, R(V0));
    store_byte(c, R(S0) + 0x39b, R(V1));
    store_byte(c, R(S0) + 0x38a, R(A0));
L_80043B48:;
    load_byte(c, V0, R(S0) + 0x38a);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80043B68;
    R(A0) = R(S0);
    guest_call(c, 0x80043944, 0x80043b60);
    guest_branch(c, true);
    goto L_80043B90;
L_80043B68:;
    load_byte(c, V0, R(S0) + 0x39b);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80043B88;
    R(A0) = R(S0);
    guest_call(c, 0x80043090, 0x80043b80);
    guest_branch(c, true);
    goto L_80043B90;
L_80043B88:;
    R(A0) = R(S0);
    guest_call(c, 0x8004302c, 0x80043b90);
L_80043B90:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10e8);
    guest_nop(c);
    store_word(c, R(S0) + 0x2f4, R(V0));
L_80043BA0:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80043BB4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x24, R(S3));
    set_reg(c, S3, R(A1));
    store_word(c, R(SP) + 0x20, R(S2));
    set_reg(c, S2, 0);
    store_word(c, R(SP) + 0x2c, R(RA));
    store_word(c, R(SP) + 0x28, R(S4));
    MEM_W32(R(SP) + 0x18, R(S0));
    if (guest_branch(c, R(S3) == 0))
        goto L_80043BF0;
    load_word(c, V0, R(S1) + 0x44);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(S3)))
        goto L_80043C98;
L_80043BF0:;
    store_word(c, R(S1) + 0x44, 0);
    load_byte(c, V0, R(S3) + 0xa);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V0));
    R(S0) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_80043C70;
    set_reg(c, S4, 0x11);
L_80043C0C:;
    load_word(c, V0, R(S3) + 0x1c);
    set_reg(c, V1, R(S0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(S4)))
        goto L_80043C5C;
    load_signed_half(c, V0, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, A1, R(V0) + 0x4c);
    guest_nop(c);
    R(A0) = R(S1);
    if (guest_branch(c, R(A1) == 0))
        goto L_80043C5C;
    store_word(c, R(SP) + 0x10, 0);
    set_reg(c, A2, 0x2000);
    R(A3) = 0;
    guest_call(c, 0x8005162c, 0x80043c58);
    set_reg(c, S2, R(S2) + 0x1);
L_80043C5C:;
    load_byte(c, V0, R(S3) + 0xa);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80043C0C;
L_80043C70:;
    set_reg(c, S2, R(S2) + 0x1);
    if (guest_branch(c, R(S2) == 0))
        goto L_80043C98;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    store_word(c, R(S1) + 0x44, R(S3));
    store_half(c, R(S1) + 0x32e, 0);
    store_word(c, R(S1) + 0x334, R(V0));
    store_word(c, R(S1) + 0x338, R(V0));
    store_word(c, R(S1) + 0x33c, R(V0));
L_80043C98:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S4, R(SP) + 0x28);
    load_word(c, S3, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80043CBC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, R(A2));
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x2c, R(S3));
    load_word(c, V1, R(S0) + 0x48);
    guest_nop(c);
    R(S3) = R(S2);
    if (guest_branch(c, R(V1) == 0))
        goto L_80043DB0;
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 13));
    set_reg(c, A2, R(V1) + R(V0));
    load_byte(c, V0, R(A2));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80043D64;
    R(V0) = nc_lwl(c, R(A2) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A2), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A2) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A2) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x13, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x10, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x17, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x14, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    store_byte(c, R(SP) + 0x18, 0);
    R(A0) = R(SP) + 0x10;
    guest_call(c, 0x80043dd0, 0x80043d38);
    set_reg(c, A1, R(V0));
    R(V0) = R(S2) << 16;
    if (guest_branch(c, R(A1) == 0))
        goto L_80043D64;
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0x1);
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_80043D90;
    R(A0) = R(S0);
    guest_call(c, 0x80043e30, 0x80043d5c);
    MEM_W8(R(S0) + 0x398, (u8)R(S1));
    guest_branch(c, true);
    goto L_80043DB0;
L_80043D64:;
    set_reg(c, A0, 0x80020000);
    set_reg(c, A0, R(A0) - 0x7a30);
    guest_call(c, 0x80043dd0, 0x80043d74);
    set_reg(c, A1, R(V0));
    R(V0) = R(S3) << 16;
    if (guest_branch(c, R(A1) == 0))
        goto L_80043DA8;
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0x1);
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_80043DA0;
L_80043D90:;
    R(A0) = R(S0);
    guest_call(c, 0x80043bb4, 0x80043d98);
    MEM_W8(R(S0) + 0x38b, (u8)R(S1));
    guest_branch(c, true);
    goto L_80043DB0;
L_80043DA0:;
    R(A0) = R(S0);
    guest_call(c, 0x80043e30, 0x80043da8);
L_80043DA8:;
    set_reg(c, V0, 0xff);
    store_byte(c, R(S0) + 0x398, R(V0));
L_80043DB0:;
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S3, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_80044468(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    set_reg(c, A1, 0x15);
    set_reg(c, A2, 0x14);
    store_word(c, R(SP) + 0x18, R(RA));
    R(A3) = 0xc000;
    guest_call(c, 0x80039c40, 0x80044490);
    if (guest_branch(c, R(V0) == 0))
        goto L_800444C4;
    MEM_W32(R(S0) + 0x264, R(V0));
    if (guest_branch(c, R(S1) != 0))
        goto L_800444C0;
    load_word(c, V1, R(S0) + 0xa0);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_800444BC;
    load_word(c, V0, R(S0) + 0x9c);
    MEM_W32(R(S0) + 0x264, R(V0));
    guest_branch(c, true);
    goto L_800444C0;
L_800444BC:;
    store_word(c, R(S0) + 0x264, R(V1));
L_800444C0:;
    store_word(c, R(S0) + 0x268, 0);
L_800444C4:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_800444DC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, A1, 0x15);
    set_reg(c, A2, 0x14);
    store_word(c, R(SP) + 0x14, R(RA));
    R(A3) = 0;
    guest_call(c, 0x80039c40, 0x800444fc);
    set_reg(c, A0, R(V0));
    if (guest_branch(c, R(A0) == 0))
        goto L_80044568;
    load_word(c, V0, R(S0) + 0xa0);
    load_word(c, V1, R(S0) + 0xa0);
    store_word(c, R(S0) + 0x26c, R(A0));
    MEM_W32(R(S0) + 0x270, R(V0));
    if (guest_branch(c, R(A0) != R(V1)))
        goto L_80044528;
    load_word(c, V0, R(S0) + 0x9c);
    guest_nop(c);
    store_word(c, R(S0) + 0x270, R(V0));
L_80044528:;
    load_word(c, V0, R(S0) + 0x26c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004453C;
    store_word(c, R(S0) + 0x264, R(V0));
L_8004453C:;
    load_byte(c, V1, R(S0) + 0x398);
    set_reg(c, V0, 0x4);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0xb;
        if (guest_branch(c, taken))
            goto L_80044554;
    }
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80044568;
L_80044554:;
    load_word(c, V0, R(S0) + 0x270);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80044568;
    store_word(c, R(S0) + 0x264, R(V0));
L_80044568:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004460C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, A2, 0x200);
    store_word(c, R(SP) + 0x18, R(RA));
    MEM_W32(R(SP) + 0x14, R(S1));
    guest_call(c, 0x800445ac, 0x80044628);
    if (guest_branch(c, R(V0) == 0))
        goto L_80044674;
    set_reg(c, S1, 0x800d0000);
    set_reg(c, S1, R(S1) - 0x4006);
    store_half(c, R(S1), 0);
    R(A0) = R(S0);
    guest_call(c, 0x8005275c, 0x80044644);
    if (guest_branch(c, R(V0) == 0))
        goto L_80044674;
    load_byte(c, V0, R(S0) + 0x3a0);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(S1) + R(V0));
    load_half(c, V0, R(V0) + 0xe6);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80044674;
    R(A0) = R(S0);
    guest_call(c, 0x800528d8, 0x80044674);
L_80044674:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8004521C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A1, 0x800d0000);
    load_word(c, A1, R(A1) + 0x4d0c);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x14, R(RA));
    MEM_W32(R(SP) + 0x10, R(S0));
    if (guest_branch(c, R(A1) == 0))
        goto L_800453DC;
    load_word(c, V1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, A0, R(V1));
    set_reg(c, V0, 0x7800000);
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xc0000000;
        if (guest_branch(c, taken))
            goto L_800453DC;
    }
    set_reg(c, V0, R(V0) | 0x9840);
    set_reg(c, V0, R(A0) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_800453DC;
    load_word(c, V1, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x40);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x3000000;
        if (guest_branch(c, taken))
            goto L_800453DC;
    }
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x800000;
        if (guest_branch(c, taken))
            goto L_800453DC;
    }
    set_reg(c, V0, R(A0) & R(V0));
    R(V1) = 0x2000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800452A0;
    load_word(c, V0, R(A1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80045390;
L_800452A0:;
    set_reg(c, V0, 0x1000000);
    set_reg(c, V0, R(A0) & R(V0));
    R(V1) = 0x2000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800452E8;
    load_word(c, V0, R(A1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800452E8;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x3fc4);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < 2401);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045390;
L_800452E8:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x2000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004533C;
    load_half(c, V0, R(A1) + 0x11a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004533C;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x3fc4);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < 4801);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045390;
L_8004533C:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x4000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800453DC;
    load_half(c, V0, R(A1) + 0x10e);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) == 0))
        goto L_800453DC;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x3fc4);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < 4801);
    if (guest_branch(c, R(V0) != 0))
        goto L_800453DC;
L_80045390:;
    set_reg(c, S0, 0x80090000);
    set_reg(c, S0, R(S0) - 0x7c40);
    set_reg(c, V0, 0x24);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0x10d0, R(V0));
    R(A0) = R(S0) + 0x1b0;
    guest_call(c, 0x80063548, 0x800453ac);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10d0);
    set_reg(c, A1, 0x10);
    set_reg(c, A0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) << 2);
    R(A0) = R(A0) + R(S0);
    guest_call(c, 0x80063058, 0x800453cc);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    guest_call(c, 0x8004d1d0, 0x800453dc);
L_800453DC:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80045440(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    set_reg(c, T2, 0);
    R(T3) = R(SP);
    guest_branch(c, true);
    goto L_80045458;
L_80045450:;
    set_reg(c, T2, R(T2) - 0x1);
    load_word(c, A0, R(T3));
L_80045458:;
    set_reg(c, V0, R(T2) << 2);
    set_reg(c, T4, R(V0) + R(SP));
L_80045460:;
    load_half(c, V0, R(A0) + 0x10);
    load_half(c, V1, R(A0) + 0x12);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    set_reg(c, V1, R(V1) << 16);
    store_half(c, R(A0) + 0x10, R(V0));
    load_half(c, V0, R(A0) + 0x14);
    set_reg(c, V1, (u32)((s32)R(V1) >> 17));
    store_half(c, R(A0) + 0x12, R(V1));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    MEM_W16(R(A0) + 0x14, (u16)R(V0));
    if (guest_branch(c, R(A1) == 0))
        goto L_80045510;
    load_word(c, T1, R(A0) + 0x38);
    guest_nop(c);
    if (guest_branch(c, R(T1) == 0))
        goto L_80045510;
    load_byte(c, V0, R(T1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045510;
    load_word(c, A3, R(T1) + 0x8);
    R(T0) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_80045510;
    set_reg(c, A2, R(A3) + 0x4);
L_800454C4:;
    load_half(c, V0, R(A3));
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    store_half(c, R(A3), R(V0));
    set_reg(c, A3, R(A3) + 0x8);
    load_half(c, V0, R(A2) - 0x2);
    load_half(c, V1, R(A2));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 17));
    store_half(c, R(A2) - 0x2, R(V0));
    store_half(c, R(A2), R(V1));
    load_byte(c, V0, R(T1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T0) < (s32)R(V0));
    R(A2) = R(A2) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_800454C4;
L_80045510:;
    load_word(c, V0, R(A0) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045530;
    store_word(c, R(T4), R(V0));
    set_reg(c, T4, R(T4) + 0x4);
    set_reg(c, T3, R(T3) + 0x4);
    set_reg(c, T2, R(T2) + 0x1);
L_80045530:;
    load_word(c, A0, R(A0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(A0) != 0))
        goto L_80045460;
    R(T3) = R(T3) - 0x4;
    if (guest_branch(c, R(T2) != 0))
        goto L_80045450;
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80045814(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, 0);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(S2) << 5);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(S1));
    store_word(c, R(SP) + 0x20, R(RA));
    load_word(c, V1, R(V0));
    set_reg(c, A0, 0x80);
    store_half(c, R(V0) + 0x10, R(A0));
    set_reg(c, V1, R(V1) | 0x4000);
    store_word(c, R(V0), R(V1));
L_80045854:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(S1));
    load_word(c, A0, R(AT) - 0x14bc);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8004588C;
    R(A1) = 0;
    if (guest_branch(c, R(S0) != 0))
        goto L_80045884;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(S3));
    load_word(c, A0, R(AT) - 0x14bc);
    set_reg(c, A1, 0x1);
L_80045884:;
    guest_call(c, 0x80045554, 0x8004588c);
L_8004588C:;
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < 4);
    R(S1) = R(S1) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80045854;
    set_reg(c, S0, 0);
    set_reg(c, A1, 0x100000);
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) - 0x1560);
L_800458AC:;
    load_word(c, V1, R(A0));
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_800458DC;
    load_byte(c, V0, R(V1) + 0x388);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(S2)))
        goto L_800458DC;
    load_word(c, V0, R(V1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(A1));
    store_word(c, R(V1) + 0x2d0, R(V0));
L_800458DC:;
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < 40);
    R(A0) = R(A0) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_800458AC;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8004590C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_byte(c, V0, R(A0) + 0x388);
    set_reg(c, A2, 0);
    set_reg(c, V1, R(V0) << 5);
L_80045918:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x14bc);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80045954;
    if (guest_branch(c, R(A1) == 0))
        goto L_8004594C;
    load_word(c, V0, R(A0) + 0x20);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    store_word(c, R(AT) - 0x14bc, R(V0));
    store_word(c, R(A0) + 0x20, 0);
L_8004594C:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80045970;
L_80045954:;
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, V0, (s32)R(A2) < 4);
    R(V1) = R(V1) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80045918;
    R(V0) = 0;
    if (guest_branch(c, R(A1) == 0))
        goto L_80045970;
    store_word(c, R(A0) + 0x20, 0);
L_80045970:;
    guest_return(c);
    return true;
}

bool nc_psx2_80045C60(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    load_byte(c, S2, R(S0) + 0x388);
    load_word(c, S1, R(S0) + 0x20);
    guest_call(c, 0x8003c778, 0x80045c88);
    R(A0) = 0;
    if (guest_branch(c, R(S1) == 0))
        goto L_80045D0C;
    set_reg(c, V1, R(S2) << 5);
L_80045C94:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x14bc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045CFC;
    if (guest_branch(c, R(V0) != R(S1)))
        goto L_80045CFC;
    load_word(c, V0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) != 0))
        goto L_80045CEC;
    load_word(c, V0, R(S1) + 0x40);
    guest_nop(c);
    store_word(c, R(S0) + 0x28c, R(V0));
    load_word(c, V0, R(S1) + 0x44);
    guest_nop(c);
    store_word(c, R(S0) + 0x290, R(V0));
    load_word(c, V0, R(S1) + 0x48);
    guest_nop(c);
    store_word(c, R(S0) + 0x294, R(V0));
L_80045CEC:;
    store_word(c, R(S0) + 0x20, 0);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    store_word(c, R(AT) - 0x14b8, 0);
L_80045CFC:;
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < 4);
    R(V1) = R(V1) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80045C94;
L_80045D0C:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80045ECC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_byte(c, V0, R(S0) + 0x3b);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x800000;
        if (guest_branch(c, taken))
            goto L_80045F10;
    }
    load_word(c, V1, R(S0) + 0x2e0);
    set_reg(c, V0, R(V0) | 0x807f);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x40000;
        if (guest_branch(c, taken))
            goto L_80045F08;
    }
    MEM_W8(R(S0) + 0x3b, (u8)0);
    guest_branch(c, true);
    goto L_80045F40;
L_80045F08:;
    R(V0) = R(V0) | 0x404;
    guest_branch(c, true);
    goto L_80045F38;
L_80045F10:;
    set_reg(c, V0, 0x200000);
    load_word(c, V1, R(S0) + 0x2e0);
    set_reg(c, V0, R(V0) | 0x201f);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xfffb0000;
        if (guest_branch(c, taken))
            goto L_80045F34;
    }
    set_reg(c, V0, 0x1);
    MEM_W8(R(S0) + 0x3b, (u8)R(V0));
    guest_branch(c, true);
    goto L_80045F40;
L_80045F34:;
    set_reg(c, V0, R(V0) | 0xfbfc);
L_80045F38:;
    set_reg(c, V0, R(V1) + R(V0));
    store_word(c, R(S0) + 0x2e0, R(V0));
L_80045F40:;
    load_word(c, A0, R(S0) + 0x3b4);
    guest_nop(c);
    set_reg(c, A0, R(A0) + 0x400);
    MEM_W32(R(S0) + 0x3b4, R(A0));
    guest_call(c, 0x8003531c, 0x80045f54);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 26));
    set_reg(c, V1, 0x10);
    set_reg(c, V1, R(V1) - R(V0));
    load_signed_half(c, A1, R(S0) + 0x3a6);
    load_word(c, A0, R(S0) + 0x3b4);
    set_reg(c, A1, R(A1) - R(V1));
    MEM_W32(R(S0) + 0x280, R(A1));
    guest_call(c, 0x8003531c, 0x80045f78);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, A0, 0x5a);
    set_reg(c, A0, R(A0) - R(V0));
    load_signed_half(c, V1, R(S0) + 0x3ae);
    load_word(c, A1, R(S0) + 0x20);
    load_word(c, V0, R(S0) + 0x28c);
    set_reg(c, V1, R(V1) << 4);
    set_reg(c, V1, R(V1) + R(A0));
    store_word(c, R(S0) + 0x290, R(V1));
    store_word(c, R(A1) + 0x40, R(V0));
    load_word(c, V1, R(S0) + 0x20);
    load_word(c, V0, R(S0) + 0x290);
    guest_nop(c);
    store_word(c, R(V1) + 0x44, R(V0));
    load_word(c, V1, R(S0) + 0x20);
    load_word(c, V0, R(S0) + 0x294);
    guest_nop(c);
    store_word(c, R(V1) + 0x48, R(V0));
    set_reg(c, V1, 0x8000);
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x763a);
    load_word(c, A0, R(S0) + 0x20);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(A0) + 0x48, R(V0));
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004919C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    load_signed_half(c, S0, R(S1) + 0xa);
    guest_nop(c);
    set_reg(c, S0, R(S0) << 4);
    set_reg(c, S0, R(S0) & 0xffff);
    R(A0) = R(S0);
    guest_call(c, 0x80035338, 0x800491c8);
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(V0) << 16);
    R(S0) = (u32)((s32)R(V0) >> 16);
    guest_call(c, 0x8003531c, 0x800491d8);
    set_reg(c, A3, 0x800000);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, A0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, A2, (u32)((s32)R(V0) >> 13));
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) - R(S0));
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V0, R(V0) - R(S0));
    set_reg(c, A1, (u32)((s32)R(V0) >> 13));
    load_half(c, V1, R(S1));
    load_half(c, V0, R(S1) + 0x4);
    set_reg(c, V1, R(V1) + R(A2));
    store_half(c, R(S1) + 0x108, R(V1));
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, V0, R(V0) + R(A1));
    store_half(c, R(S1) + 0x10c, R(V0));
    load_word(c, V0, R(V1) + 0x4);
    set_reg(c, A3, R(A3) | 0x20);
    set_reg(c, V0, R(V0) & R(A3));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S0) << 5;
        if (guest_branch(c, taken))
            goto L_80049288;
    }
    set_reg(c, V0, R(V0) - R(S0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V1, R(S1) + 0x108);
    set_reg(c, V0, (u32)((s32)R(V0) >> 11));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(A0) << 5);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A0));
    store_half(c, R(S1) + 0x108, R(V1));
    load_half(c, V1, R(S1) + 0x10c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 11));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S1) + 0x10c, R(V1));
L_80049288:;
    load_half(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(A2));
    store_half(c, R(S1) + 0x110, R(V0));
    load_half(c, V0, R(S1) + 0x4);
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, V0, R(V0) - R(A1));
    store_half(c, R(S1) + 0x114, R(V0));
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(A3));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S0) << 5;
        if (guest_branch(c, taken))
            goto L_800492F8;
    }
    set_reg(c, V0, R(V0) - R(S0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V1, R(S1) + 0x110);
    set_reg(c, V0, (u32)((s32)R(V0) >> 11));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(A0) << 5);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A0));
    store_half(c, R(S1) + 0x110, R(V1));
    load_half(c, V1, R(S1) + 0x114);
    set_reg(c, V0, (u32)((s32)R(V0) >> 11));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S1) + 0x114, R(V1));
L_800492F8:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80049310(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, T0, R(A0));
    R(V1) = 0x12080000;
    if (guest_branch(c, R(T0) == 0))
        goto L_80049350;
    load_word(c, V0, R(T0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80049358;
    }
    load_word(c, V1, R(T0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80049468;
    }
    set_reg(c, V0, R(V1) & 0x10);
    if (guest_branch(c, R(V0) == 0))
        goto L_80049358;
L_80049350:;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_80049468;
L_80049358:;
    load_word(c, V0, R(T0) + 0x27c);
    guest_nop(c);
    store_word(c, R(A2), R(V0));
    load_word(c, A0, R(T0) + 0x284);
    load_word(c, V1, R(A2));
    store_word(c, R(A2) + 0x8, R(A0));
    load_word(c, V0, R(A1));
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    load_word(c, V0, R(A1) + 0x8);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(V0) - R(A0));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T2, c->lo);
    set_reg(c, A1, R(V1) + R(T2));
    load_byte(c, V1, R(T0) + 0x388);
    set_reg(c, V0, 0x12);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x25;
        if (guest_branch(c, taken))
            goto L_800493C4;
    }
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x8000000;
        if (guest_branch(c, taken))
            goto L_800493E0;
    }
    R(A0) = 0;
    guest_branch(c, true);
    goto L_800493F8;
L_800493C4:;
    load_word(c, V0, R(T0) + 0x2cc);
    set_reg(c, V1, 0x8000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = 0x12c;
    if (guest_branch(c, R(V0) == 0))
        goto L_800493F8;
    R(A0) = 0x5dc;
    guest_branch(c, true);
    goto L_800493F8;
L_800493E0:;
    load_word(c, V0, R(T0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = 0x12c;
    if (guest_branch(c, R(V0) == 0))
        goto L_800493F8;
    set_reg(c, A0, 0x28a);
L_800493F8:;
    nc_mult(c, R(A0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    set_reg(c, V0, (s32)R(T1) < (s32)R(A1));
    R(A0) = 0xf7ff0000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049454;
    load_word(c, V1, R(T0) + 0x2cc);
    set_reg(c, A0, 0x8000000);
    set_reg(c, V0, R(V1) & R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | R(A0);
        if (guest_branch(c, taken))
            goto L_80049444;
    }
    load_word(c, V0, R(T0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(A3));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80049438;
    set_reg(c, V0, -R(V0));
L_80049438:;
    set_reg(c, V0, (s32)R(V0) < 150);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) | R(A0);
        if (guest_branch(c, taken))
            goto L_80049450;
    }
L_80049444:;
    store_word(c, R(T0) + 0x2cc, R(V0));
    R(V0) = R(A1);
    guest_branch(c, true);
    goto L_80049468;
L_80049450:;
    set_reg(c, A0, 0xf7ff0000);
L_80049454:;
    set_reg(c, A0, R(A0) | 0xffff);
    load_word(c, V1, R(T0) + 0x2cc);
    set_reg(c, V0, 0);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(T0) + 0x2cc, R(V1));
L_80049468:;
    guest_return(c);
    return true;
}

bool nc_psx2_80049470(CPUState *c) {
    if (c->budget <= 1)
        return false;
    R(SP) = R(SP) - 0x8;
    if (guest_branch(c, R(A1) == 0))
        goto L_80049528;
    R(T0) = 0;
    if (guest_branch(c, (s32)R(A1) <= 0))
        goto L_80049528;
    set_reg(c, T3, R(A2));
L_80049484:;
    set_reg(c, V1, R(T0) + 0x1);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80049498;
    set_reg(c, V1, R(V1) - R(A1));
L_80049498:;
    load_word(c, T1, R(T3) + 0x4);
    guest_nop(c);
    set_reg(c, T2, (s32)R(A0) < (s32)R(T1));
    R(V0) = R(V1) << 1;
    if (guest_branch(c, R(T2) != 0))
        goto L_800494CC;
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 1;
        if (guest_branch(c, taken))
            goto L_800494FC;
    }
L_800494CC:;
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    load_word(c, A3, R(V0));
    guest_nop(c);
    set_reg(c, V0, (s32)R(A3) < (s32)R(T1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80049518;
    R(V0) = (s32)R(A3) < (s32)R(A0);
    if (guest_branch(c, R(T2) == 0))
        goto L_800494FC;
    R(T0) = R(T0) + 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004951C;
L_800494FC:;
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    load_word(c, V0, R(V0) + 0x4);
    guest_branch(c, true);
    goto L_8004952C;
L_80049518:;
    set_reg(c, T0, R(T0) + 0x1);
L_8004951C:;
    set_reg(c, V0, (s32)R(T0) < (s32)R(A1));
    R(T3) = R(T3) + 0xc;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049484;
L_80049528:;
    set_reg(c, V0, R(A0));
L_8004952C:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_80049538(CPUState *c) {
    if (c->budget <= 1)
        return false;
    R(SP) = R(SP) - 0x8;
    if (guest_branch(c, R(A1) == 0))
        goto L_8004961C;
    set_reg(c, T4, 0);
    set_reg(c, T2, 0xffff);
    set_reg(c, T1, 0);
    R(T3) = 0;
    if (guest_branch(c, (s32)R(A1) <= 0))
        goto L_800495EC;
    set_reg(c, T6, 0x10000);
    set_reg(c, T5, 0xffff0000);
    set_reg(c, T0, R(A2));
L_80049560:;
    set_reg(c, A3, R(T1) + 0x1);
    set_reg(c, V0, (s32)R(A3) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A3) << 1;
        if (guest_branch(c, taken))
            goto L_80049578;
    }
    set_reg(c, A3, R(A3) - R(A1));
    set_reg(c, V0, R(A3) << 1);
L_80049578:;
    set_reg(c, V0, R(V0) + R(A3));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    load_word(c, V1, R(V0));
    load_word(c, V0, R(T0) + 0x4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(V1) & 0xffff);
    set_reg(c, V0, (s32)R(V1) < -32767);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(V1) < 32767;
        if (guest_branch(c, taken))
            goto L_800495AC;
    }
    R(V1) = R(V1) + R(T6);
    guest_branch(c, true);
    goto L_800495B8;
L_800495AC:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(T4) < (s32)R(V1);
        if (guest_branch(c, taken))
            goto L_800495BC;
    }
    set_reg(c, V1, R(V1) + R(T5));
L_800495B8:;
    set_reg(c, V0, (s32)R(T4) < (s32)R(V1));
L_800495BC:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) << 1;
        if (guest_branch(c, taken))
            goto L_800495DC;
    }
    set_reg(c, T4, R(V1));
    set_reg(c, V0, R(V0) + R(A3));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    load_word(c, T3, R(T0) + 0x4);
    load_word(c, T2, R(V0));
L_800495DC:;
    set_reg(c, T1, R(T1) + 0x1);
    set_reg(c, V0, (s32)R(T1) < (s32)R(A1));
    R(T0) = R(T0) + 0xc;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049560;
L_800495EC:;
    set_reg(c, A1, (s32)R(A0) < (s32)R(T3));
    R(V1) = (s32)R(T2) < (s32)R(T3);
    if (guest_branch(c, R(A1) != 0))
        goto L_80049604;
    set_reg(c, V0, (s32)R(T2) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0);
        if (guest_branch(c, taken))
            goto L_80049648;
    }
L_80049604:;
    R(V0) = R(T2) + R(T3);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004962C;
    R(V0) = (s32)R(T2) < (s32)R(A0);
    if (guest_branch(c, R(A1) == 0))
        goto L_8004961C;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049624;
L_8004961C:;
    R(V0) = R(A0);
    guest_branch(c, true);
    goto L_80049648;
L_80049624:;
    R(V0) = R(T2) + R(T3);
    if (guest_branch(c, R(V1) != 0))
        goto L_80049634;
L_8004962C:;
    R(V0) = (u32)((s32)R(V0) >> 1);
    guest_branch(c, true);
    goto L_80049648;
L_80049634:;
    set_reg(c, V0, 0x10000);
    set_reg(c, V0, R(T3) + R(V0));
    set_reg(c, V0, R(T2) + R(V0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) & 0xffff);
L_80049648:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_800498BC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x779c);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, V0, R(V0) & 0x20);
    MEM_W32(R(SP) + 0x14, R(RA));
    if (guest_branch(c, R(V0) == 0))
        goto L_80049918;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x1000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(A1) = 0xd;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049900;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x28);
L_80049900:;
    guest_call(c, 0x80049978, 0x80049908);
    load_half(c, V1, R(S0) + 0x8);
    guest_nop(c);
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) + 0x8, R(V1));
L_80049918:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x1000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80049964;
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x779c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80049964;
    R(A1) = 0x12;
    guest_call(c, 0x80049978, 0x80049954);
    load_half(c, V1, R(S0) + 0xa);
    guest_nop(c);
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) + 0xa, R(V1));
L_80049964:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80049978(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, A2, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0x10f0);
    set_reg(c, A1, 0x10620000);
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V0, R(A2) + 0x168);
    set_reg(c, A1, R(A1) | 0x4dd3);
    set_reg(c, A0, R(A0) - R(V0));
    nc_mult(c, R(A0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(A0) >> 31));
    set_reg(c, V1, c->hi);
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(V1) << 5);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 5);
    set_reg(c, A0, R(A0) - R(V0));
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 17);
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->hi);
    set_reg(c, A0, R(A0) << 16);
    guest_nop(c);
    nc_mult(c, R(A0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, A1, c->hi);
    set_reg(c, V0, (u32)((s32)R(A1) >> 8));
    set_reg(c, A0, R(V0) - R(A0));
    set_reg(c, V0, (s32)R(A0) < 16384);
    R(S0) = R(V1) & 0xffff;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049A2C;
    load_half(c, V0, R(A2) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xffdf);
    store_half(c, R(A2) + 0x16c, R(V0));
L_80049A2C:;
    guest_call(c, 0x80035338, 0x80049a34);
    set_reg(c, A0, R(S0));
    R(S0) = R(V0);
    guest_call(c, 0x8003531c, 0x80049a40);
    set_reg(c, S0, R(S0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    set_reg(c, V1, 0x4000);
    set_reg(c, V1, R(V1) - R(S0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    set_reg(c, V0, (u32)((s32)R(A3) >> 10));
    guest_nop(c);
    nc_mult(c, R(S1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    set_reg(c, V0, (u32)((s32)R(A3) >> 18));
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80049C34(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A0, R(A0) - R(A3));
    R(V0) = 0x10000;
    if (guest_branch(c, (s32)R(A0) >= 0))
        goto L_80049C44;
    set_reg(c, A0, R(A0) + R(V0));
L_80049C44:;
    set_reg(c, A1, R(A1) + R(A3));
    set_reg(c, A0, R(A0) & 0xffff);
    set_reg(c, A1, R(A1) & 0xffff);
    set_reg(c, T4, 0x1);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e20);
    guest_nop(c);
    R(T3) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80049DCC;
    set_reg(c, T5, R(V0));
    set_reg(c, V1, R(T3) << 16);
L_80049C70:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, R(V0) + R(A2));
    load_word(c, A3, R(V1));
    guest_nop(c);
    set_reg(c, T0, (s32)R(A0) < (s32)R(A3));
    R(T2) = 0;
    if (guest_branch(c, R(T0) != 0))
        goto L_80049CAC;
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80049CD0;
L_80049CAC:;
    load_word(c, V1, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A3));
    if (guest_branch(c, R(V0) == 0))
        goto L_80049CD4;
    R(V0) = (s32)R(V1) < (s32)R(A0);
    if (guest_branch(c, R(T0) == 0))
        goto L_80049CD0;
    R(V1) = R(T3) << 16;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049CD8;
L_80049CD0:;
    set_reg(c, T2, 0x1);
L_80049CD4:;
    set_reg(c, V1, R(T3) << 16);
L_80049CD8:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, R(V0) + R(A2));
    load_word(c, A3, R(V1));
    guest_nop(c);
    set_reg(c, T0, (s32)R(A1) < (s32)R(A3));
    R(T1) = 0;
    if (guest_branch(c, R(T0) != 0))
        goto L_80049D14;
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80049D38;
L_80049D14:;
    load_word(c, V1, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A3));
    if (guest_branch(c, R(V0) == 0))
        goto L_80049D3C;
    R(V0) = (s32)R(V1) < (s32)R(A1);
    if (guest_branch(c, R(T0) == 0))
        goto L_80049D38;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T1);
        if (guest_branch(c, taken))
            goto L_80049D40;
    }
L_80049D38:;
    set_reg(c, T1, 0x1);
L_80049D3C:;
    set_reg(c, V0, R(T1));
L_80049D40:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T2);
        if (guest_branch(c, taken))
            goto L_80049D58;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T1);
        if (guest_branch(c, taken))
            goto L_80049D64;
    }
    R(T4) = 0;
    guest_branch(c, true);
    goto L_80049DCC;
L_80049D58:;
    R(V1) = R(T3) << 16;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049D78;
    set_reg(c, V0, R(T1));
L_80049D64:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T3) + 0x1;
        if (guest_branch(c, taken))
            goto L_80049DB4;
    }
    set_reg(c, V0, R(T2));
    R(V1) = R(T3) << 16;
    if (guest_branch(c, R(V0) == 0))
        goto L_80049D98;
L_80049D78:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    load_word(c, A0, R(V0));
    R(V0) = R(T3) + 0x1;
    guest_branch(c, true);
    goto L_80049DB4;
L_80049D98:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    load_word(c, A1, R(V0) + 0x4);
    set_reg(c, V0, R(T3) + 0x1);
L_80049DB4:;
    set_reg(c, T3, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T5));
    R(V1) = R(T3) << 16;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049C70;
L_80049DCC:;
    set_reg(c, V0, R(T4));
    if (guest_branch(c, R(V0) == 0))
        goto L_80049E4C;
    if (guest_branch(c, R(A0) == R(A1)))
        goto L_80049E4C;
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e20);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    store_word(c, R(V0) + 0x8, 0);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e20);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    store_word(c, R(V0), R(A0));
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) - 0x4e20);
    load_word(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) + 0x1);
    store_word(c, R(A0), R(V0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    store_word(c, R(V0) + 0x4, R(A1));
L_80049E4C:;
    guest_return(c);
    return true;
}

bool nc_psx2_80049E54(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x80);
    store_word(c, R(SP) + 0x70, R(S6));
    set_reg(c, S6, R(A0));
    set_reg(c, V0, R(A2) << 3);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x7c, R(RA));
    store_word(c, R(SP) + 0x78, R(FP));
    store_word(c, R(SP) + 0x74, R(S7));
    store_word(c, R(SP) + 0x6c, R(S5));
    store_word(c, R(SP) + 0x68, R(S4));
    store_word(c, R(SP) + 0x64, R(S3));
    store_word(c, R(SP) + 0x60, R(S2));
    store_word(c, R(SP) + 0x5c, R(S1));
    store_word(c, R(SP) + 0x58, R(S0));
    store_word(c, R(SP) + 0x10, R(A1));
    store_word(c, R(SP) + 0x18, R(A3));
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A0, R(V1));
    load_word(c, A1, R(SP) + 0x94);
    set_reg(c, V0, R(A0) & 0x20);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) | 0x20;
        if (guest_branch(c, taken))
            goto L_8004A744;
    }
    store_word(c, R(V1), R(V0));
    set_reg(c, V0, R(A1) << 16);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2000000;
        if (guest_branch(c, taken))
            goto L_80049ED0;
    }
    R(A0) = 0x400000;
    guest_branch(c, true);
    goto L_80049ED8;
L_80049ED0:;
    set_reg(c, V0, 0x10000);
    set_reg(c, A0, 0x48080000);
L_80049ED8:;
    load_word(c, A1, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(A1) & R(V0));
    R(A0) = R(A0) + 0x800;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004A744;
    set_reg(c, A0, R(A1) & R(A0));
    if (guest_branch(c, R(A0) != 0))
        goto L_80049F08;
    load_word(c, T2, R(V1) + 0x18);
    guest_nop(c);
    MEM_W32(R(SP) + 0x40, R(T2));
    if (guest_branch(c, R(T2) == 0))
        goto L_8004A744;
L_80049F08:;
    set_reg(c, V0, R(A2) << 3);
    set_reg(c, V0, R(V0) + R(A2));
    store_word(c, R(SP) + 0x20, 0);
    load_word(c, S5, R(V1) + 0x1c);
    load_word(c, V1, R(V1) + 0x18);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x40, R(V1));
    load_signed_half(c, S7, R(S5));
    set_reg(c, S5, R(S5) + 0x2);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    load_signed_half(c, FP, R(S5));
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, S5, R(S5) + 0x2);
    store_word(c, R(SP) + 0x48, R(A0));
    set_reg(c, V0, R(V0) & 0xf);
    MEM_W32(R(SP) + 0x28, R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A744;
L_80049F54:;
    load_signed_half(c, V0, R(S5) + 0x4);
    load_word(c, T3, R(SP) + 0x40);
    load_signed_half(c, T2, R(S5));
    set_reg(c, V1, -R(V0));
    set_reg(c, V0, R(T3) & 0xf);
    store_word(c, R(SP) + 0x30, R(T2));
    load_signed_half(c, T3, R(S5) + 0x2);
    guest_nop(c);
    store_word(c, R(SP) + 0x38, R(T3));
    load_signed_half(c, A0, R(S5) + 0x6);
    if (guest_branch(c, R(V0) != 0))
        goto L_80049F94;
    load_word(c, T2, R(SP) + 0x48);
    guest_nop(c);
    if (guest_branch(c, R(T2) == 0))
        goto L_8004A714;
L_80049F94:;
    load_word(c, V0, R(S6));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(S7));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S6) + 0x8);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) - R(FP));
    guest_nop(c);
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    set_reg(c, T1, R(V1) + R(T0));
    if (guest_branch(c, (s32)R(T1) < 0))
        goto L_8004A6F0;
    load_word(c, T2, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(T2) << 12);
    set_reg(c, V0, (s32)R(V0) < (s32)R(T1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004A6F0;
    load_word(c, T3, R(SP) + 0x48);
    guest_nop(c);
    if (guest_branch(c, R(T3) != 0))
        goto L_8004A2FC;
    load_word(c, T2, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T2) & 0x1);
    R(A3) = 0x6;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A11C;
    load_signed_half(c, V0, R(S5) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A3, R(V0) + 0xc);
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A1) >> 16));
    R(A0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8004A094;
    R(V1) = R(A3) + 0x2;
    if (guest_branch(c, R(A0) == 0))
        goto L_8004A078;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, A3, R(V1) + R(V0));
L_8004A078:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(A0) = R(A3) + 0x2;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A094;
    set_reg(c, V1, (u32)((s32)R(A1) >> 24));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A3, R(A0) + R(V0));
L_8004A094:;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A0, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A0) >> 16));
    R(V0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8004A0DC;
    R(V1) = R(A3) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A0C4;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(V1) + R(V0));
L_8004A0C4:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = R(A3) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A0DC;
    set_reg(c, V0, (u32)((s32)R(A0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(V1) + R(V0));
L_8004A0DC:;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, A3, R(A3) + 0x6);
L_8004A11C:;
    load_word(c, T3, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T3) & 0xa);
    R(A0) = R(A3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A254;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V0, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(T0) >> 16));
    R(A1) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8004A1CC;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(A1) == 0))
        goto L_8004A1B0;
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, A0, R(V1) + R(V0));
L_8004A1B0:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = (u32)((s32)R(T0) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A1CC;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_8004A1CC:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A1) >> 16));
    R(V0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8004A214;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A1FC;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8004A1FC:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A214;
    set_reg(c, V0, (u32)((s32)R(A1) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8004A214:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_8004A254:;
    load_word(c, T2, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T2) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A288;
    load_signed_half(c, V1, R(S5) + 0x12);
    load_word(c, A2, R(S6) + 0x4);
    load_signed_half(c, A1, R(S5) + 0xe);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(A2) < (s32)R(A1);
        if (guest_branch(c, taken))
            goto L_8004A288;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A2FC;
L_8004A288:;
    load_word(c, T3, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T3) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) << 1;
        if (guest_branch(c, taken))
            goto L_8004A2C0;
    }
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0x6);
    load_word(c, A2, R(S6) + 0x4);
    load_signed_half(c, A1, R(V0) + 0x2);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(A2) < (s32)R(A1);
        if (guest_branch(c, taken))
            goto L_8004A2C0;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A2FC;
L_8004A2C0:;
    load_word(c, T2, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T2) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_8004A6F4;
    }
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0x6);
    load_word(c, A0, R(S6) + 0x4);
    load_signed_half(c, A1, R(V0) + 0x2);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T2) & 0xf;
        if (guest_branch(c, taken))
            goto L_8004A6FC;
    }
    set_reg(c, V0, (s32)R(A0) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T2) & 0xf;
        if (guest_branch(c, taken))
            goto L_8004A6FC;
    }
L_8004A2FC:;
    load_word(c, T3, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, S3, R(T3) - R(S7));
    nc_mult(c, R(S3), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T2, R(SP) + 0x38);
    set_reg(c, A3, c->lo);
    set_reg(c, S4, R(T2) - R(FP));
    guest_nop(c);
    nc_mult(c, R(S4), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S6));
    set_reg(c, A2, c->lo);
    set_reg(c, V0, R(V0) - R(S7));
    guest_nop(c);
    nc_mult(c, R(V0), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T2, R(SP) + 0x10);
    set_reg(c, A1, c->lo);
    load_word(c, T3, R(SP) + 0x10);
    guest_nop(c);
    nc_mult(c, R(T2), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    set_reg(c, T1, (u32)((s32)R(T1) >> 12));
    guest_nop(c);
    nc_mult(c, R(T1), R(T1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S6) + 0x8);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) - R(FP));
    guest_nop(c);
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S2, R(A3) + R(A2));
    set_reg(c, A0, R(A0) - R(V1));
    set_reg(c, T0, c->lo);
    R(S1) = R(A1) + R(T0);
    guest_call(c, 0x800475e4, 0x8004a380);
    set_reg(c, A0, R(S2));
    R(S0) = R(V0);
    guest_call(c, 0x800475e4, 0x8004a38c);
    nc_mult(c, R(S0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S0, c->lo);
    set_reg(c, A1, R(S1) - R(S0));
    R(A2) = R(S1) + R(S0);
    if (guest_branch(c, (s32)R(A1) >= 0))
        goto L_8004A3A8;
    if (guest_branch(c, (s32)R(A2) < 0))
        goto L_8004A6F0;
L_8004A3A8:;
    set_reg(c, V1, (s32)R(S2) < (s32)R(A1));
    R(V0) = (s32)R(S2) < (s32)R(A2);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004A3BC;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004A6F0;
L_8004A3BC:;
    R(A0) = 0;
    if (guest_branch(c, (s32)R(A1) < 0))
        goto L_8004A3C8;
    set_reg(c, A0, R(V1) ^ 0x1);
L_8004A3C8:;
    R(V1) = 0;
    if (guest_branch(c, (s32)R(A2) < 0))
        goto L_8004A3D8;
    set_reg(c, V0, (s32)R(S2) < (s32)R(A2));
    set_reg(c, V1, R(V0) ^ 0x1);
L_8004A3D8:;
    set_reg(c, V0, R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1);
        if (guest_branch(c, taken))
            goto L_8004A4D0;
    }
    nc_mult(c, R(S3), R(A2));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004A420;
    load_word(c, A0, R(S6));
    load_word(c, A1, R(S6) + 0x8);
    load_word(c, T2, R(SP) + 0x30);
    load_word(c, T3, R(SP) + 0x38);
    set_reg(c, A0, R(T2) - R(A0));
    R(A1) = R(A1) - R(T3);
    guest_call(c, 0x80047684, 0x8004a408);
    set_reg(c, S3, R(V0) << 4);
    load_word(c, A0, R(S6));
    load_word(c, A1, R(S6) + 0x8);
    set_reg(c, A0, R(S7) - R(A0));
    R(A1) = R(A1) - R(FP);
    guest_branch(c, true);
    goto L_8004A58C;
L_8004A420:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004A43C;
    nc_break(c, 0x8004a438, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A43C:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004A454;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004A454;
    nc_break(c, 0x8004a450, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A454:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S4), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004A480;
    nc_break(c, 0x8004a47c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A480:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004A498;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004A498;
    nc_break(c, 0x8004a494, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A498:;
    set_reg(c, A2, c->lo);
    load_word(c, A0, R(S6));
    load_word(c, A1, R(S6) + 0x8);
    set_reg(c, A0, R(A0) - R(S7));
    set_reg(c, A1, R(A1) - R(FP));
    set_reg(c, A0, R(V1) - R(A0));
    R(A1) = R(A1) - R(A2);
    guest_call(c, 0x80047684, 0x8004a4b8);
    set_reg(c, S3, R(V0) << 4);
    load_word(c, A0, R(S6));
    load_word(c, A1, R(S6) + 0x8);
    set_reg(c, A0, R(S7) - R(A0));
    R(A1) = R(A1) - R(FP);
    guest_branch(c, true);
    goto L_8004A58C;
L_8004A4D0:;
    nc_mult(c, R(S3), R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004A59C;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004A4F4;
    nc_break(c, 0x8004a4f0, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A4F4:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004A50C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004A50C;
    nc_break(c, 0x8004a508, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A50C:;
    set_reg(c, A2, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S4), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004A538;
    nc_break(c, 0x8004a534, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A538:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004A550;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004A550;
    nc_break(c, 0x8004a54c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A550:;
    set_reg(c, A3, c->lo);
    load_word(c, V1, R(S6) + 0x8);
    load_word(c, T3, R(SP) + 0x38);
    load_word(c, T2, R(SP) + 0x30);
    set_reg(c, A1, R(V1) - R(T3));
    load_word(c, V0, R(S6));
    set_reg(c, V1, R(V1) - R(FP));
    set_reg(c, A0, R(T2) - R(V0));
    set_reg(c, V0, R(V0) - R(S7));
    set_reg(c, S1, R(A2) - R(V0));
    R(S0) = R(V1) - R(A3);
    guest_call(c, 0x80047684, 0x8004a580);
    set_reg(c, S3, R(V0) << 4);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S0));
L_8004A58C:;
    guest_call(c, 0x80047684, 0x8004a594);
    R(S2) = R(V0) << 4;
    guest_branch(c, true);
    goto L_8004A6DC;
L_8004A59C:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004A5B8;
    nc_break(c, 0x8004a5b4, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A5B8:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004A5D0;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004A5D0;
    nc_break(c, 0x8004a5cc, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A5D0:;
    set_reg(c, A0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S4), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004A5FC;
    nc_break(c, 0x8004a5f8, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A5FC:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004A614;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004A614;
    nc_break(c, 0x8004a610, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A614:;
    set_reg(c, A1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S3), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004A640;
    nc_break(c, 0x8004a63c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A640:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004A658;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004A658;
    nc_break(c, 0x8004a654, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A658:;
    set_reg(c, A3, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S4), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004A684;
    nc_break(c, 0x8004a680, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A684:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004A69C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004A69C;
    nc_break(c, 0x8004a698, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004A69C:;
    set_reg(c, A2, c->lo);
    load_word(c, V1, R(S6));
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(S7));
    load_word(c, V0, R(S6) + 0x8);
    set_reg(c, A0, R(A0) - R(V1));
    set_reg(c, V0, R(V0) - R(FP));
    set_reg(c, A1, R(V0) - R(A1));
    set_reg(c, S0, R(A3) - R(V1));
    R(S1) = R(V0) - R(A2);
    guest_call(c, 0x80047684, 0x8004a6c8);
    set_reg(c, S2, R(V0) << 4);
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x80047684, 0x8004a6d8);
    set_reg(c, S3, R(V0) << 4);
L_8004A6DC:;
    set_reg(c, A0, R(S3));
    load_word(c, A2, R(SP) + 0x18);
    load_word(c, A3, R(SP) + 0x90);
    R(A1) = R(S2);
    guest_call(c, 0x80049c34, 0x8004a6f0);
L_8004A6F0:;
    load_word(c, T2, R(SP) + 0x40);
L_8004A6F4:;
    guest_nop(c);
    set_reg(c, V0, R(T2) & 0xf);
L_8004A6FC:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A714;
    load_signed_half(c, V0, R(S5) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S5, R(S5) + R(V0));
L_8004A714:;
    set_reg(c, S5, R(S5) + 0xa);
    load_word(c, T3, R(SP) + 0x20);
    load_word(c, T2, R(SP) + 0x40);
    load_word(c, S7, R(SP) + 0x30);
    load_word(c, FP, R(SP) + 0x38);
    set_reg(c, T2, R(T2) >> 4);
    store_word(c, R(SP) + 0x40, R(T2));
    load_word(c, T2, R(SP) + 0x28);
    set_reg(c, T3, R(T3) + 0x1);
    set_reg(c, V0, (s32)R(T3) < (s32)R(T2));
    MEM_W32(R(SP) + 0x20, R(T3));
    if (guest_branch(c, R(V0) != 0))
        goto L_80049F54;
L_8004A744:;
    load_word(c, RA, R(SP) + 0x7c);
    load_word(c, FP, R(SP) + 0x78);
    load_word(c, S7, R(SP) + 0x74);
    load_word(c, S6, R(SP) + 0x70);
    load_word(c, S5, R(SP) + 0x6c);
    load_word(c, S4, R(SP) + 0x68);
    load_word(c, S3, R(SP) + 0x64);
    load_word(c, S2, R(SP) + 0x60);
    load_word(c, S1, R(SP) + 0x5c);
    load_word(c, S0, R(SP) + 0x58);
    set_reg(c, SP, R(SP) + 0x80);
    guest_return(c);
    return true;
}

bool nc_psx2_8004A778(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x80);
    store_word(c, R(SP) + 0x70, R(S6));
    set_reg(c, S6, R(A1));
    set_reg(c, V0, R(A3) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x7c, R(RA));
    store_word(c, R(SP) + 0x78, R(FP));
    store_word(c, R(SP) + 0x74, R(S7));
    store_word(c, R(SP) + 0x6c, R(S5));
    store_word(c, R(SP) + 0x68, R(S4));
    store_word(c, R(SP) + 0x64, R(S3));
    store_word(c, R(SP) + 0x60, R(S2));
    store_word(c, R(SP) + 0x5c, R(S1));
    store_word(c, R(SP) + 0x58, R(S0));
    store_word(c, R(SP) + 0x10, R(A0));
    store_word(c, R(SP) + 0x18, R(A2));
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A0, R(V1));
    load_word(c, A1, R(SP) + 0x98);
    set_reg(c, V0, R(A0) & 0x20);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) | 0x20;
        if (guest_branch(c, taken))
            goto L_8004B0B8;
    }
    store_word(c, R(V1), R(V0));
    set_reg(c, V0, R(A1) << 16);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2000000;
        if (guest_branch(c, taken))
            goto L_8004A7F4;
    }
    R(A0) = 0x400000;
    guest_branch(c, true);
    goto L_8004A7FC;
L_8004A7F4:;
    set_reg(c, V0, 0x10000);
    set_reg(c, A0, 0x48080000);
L_8004A7FC:;
    load_word(c, A1, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(A1) & R(V0));
    R(A0) = R(A0) + 0x800;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004B0B8;
    set_reg(c, A0, R(A1) & R(A0));
    if (guest_branch(c, R(A0) != 0))
        goto L_8004A82C;
    load_word(c, T2, R(V1) + 0x18);
    guest_nop(c);
    MEM_W32(R(SP) + 0x40, R(T2));
    if (guest_branch(c, R(T2) == 0))
        goto L_8004B0B8;
L_8004A82C:;
    set_reg(c, V0, R(A3) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    store_word(c, R(SP) + 0x20, 0);
    load_word(c, S5, R(V1) + 0x1c);
    load_word(c, V1, R(V1) + 0x18);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x40, R(V1));
    load_signed_half(c, S7, R(S5));
    set_reg(c, S5, R(S5) + 0x2);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    load_signed_half(c, FP, R(S5));
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, S5, R(S5) + 0x2);
    store_word(c, R(SP) + 0x48, R(A0));
    set_reg(c, V0, R(V0) & 0xf);
    MEM_W32(R(SP) + 0x28, R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004B0B8;
L_8004A878:;
    load_signed_half(c, V0, R(S5) + 0x4);
    load_word(c, T3, R(SP) + 0x40);
    load_signed_half(c, T2, R(S5));
    set_reg(c, A1, -R(V0));
    set_reg(c, V0, R(T3) & 0xf);
    store_word(c, R(SP) + 0x30, R(T2));
    load_signed_half(c, T3, R(S5) + 0x2);
    guest_nop(c);
    store_word(c, R(SP) + 0x38, R(T3));
    load_signed_half(c, A0, R(S5) + 0x6);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004A8B8;
    load_word(c, T2, R(SP) + 0x48);
    guest_nop(c);
    if (guest_branch(c, R(T2) == 0))
        goto L_8004B088;
L_8004A8B8:;
    load_word(c, V0, R(S6));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(S7));
    nc_mult(c, R(A1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S6) + 0x8);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) - R(FP));
    guest_nop(c);
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(V1) + R(T0));
    if (guest_branch(c, (s32)R(V0) < 0))
        goto L_8004B064;
    load_word(c, T2, R(SP) + 0x10);
    guest_nop(c);
    load_word(c, V0, R(T2));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(S7));
    nc_mult(c, R(A1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T2) + 0x8);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) - R(FP));
    guest_nop(c);
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T2, R(SP) + 0x18);
    set_reg(c, T0, c->lo);
    set_reg(c, T1, R(V1) + R(T0));
    set_reg(c, V1, R(T2) << 12);
    set_reg(c, V0, -R(V1));
    set_reg(c, V0, (s32)R(T1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(V1) < (s32)R(T1);
        if (guest_branch(c, taken))
            goto L_8004B064;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8004B064;
    load_word(c, T3, R(SP) + 0x48);
    guest_nop(c);
    if (guest_branch(c, R(T3) != 0))
        goto L_8004AC60;
    load_word(c, T2, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T2) & 0x1);
    R(A3) = 0x6;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004AA7C;
    load_signed_half(c, V0, R(S5) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A3, R(V0) + 0xc);
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A1) >> 16));
    R(A0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8004A9F4;
    R(V1) = R(A3) + 0x2;
    if (guest_branch(c, R(A0) == 0))
        goto L_8004A9D8;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, A3, R(V1) + R(V0));
L_8004A9D8:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(A0) = R(A3) + 0x2;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004A9F4;
    set_reg(c, V1, (u32)((s32)R(A1) >> 24));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A3, R(A0) + R(V0));
L_8004A9F4:;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A0, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A0) >> 16));
    R(V0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8004AA3C;
    R(V1) = R(A3) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004AA24;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(V1) + R(V0));
L_8004AA24:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = R(A3) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004AA3C;
    set_reg(c, V0, (u32)((s32)R(A0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(V1) + R(V0));
L_8004AA3C:;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A3, R(A3) + R(V0));
    set_reg(c, A3, R(A3) + 0x6);
L_8004AA7C:;
    load_word(c, T3, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T3) & 0xa);
    R(A0) = R(A3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004ABB4;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V0, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T0, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(T0) >> 16));
    R(A1) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8004AB2C;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(A1) == 0))
        goto L_8004AB10;
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, A0, R(V1) + R(V0));
L_8004AB10:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = (u32)((s32)R(T0) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004AB2C;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_8004AB2C:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(A1) >> 16));
    R(V0) = R(A2) & 0xff;
    if (guest_branch(c, R(A2) == 0))
        goto L_8004AB74;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004AB5C;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8004AB5C:;
    set_reg(c, V0, R(A2) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004AB74;
    set_reg(c, V0, (u32)((s32)R(A1) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_8004AB74:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_8004ABB4:;
    load_word(c, T2, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T2) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T2) & 0x2;
        if (guest_branch(c, taken))
            goto L_8004ABF0;
    }
    load_word(c, T3, R(SP) + 0x10);
    load_signed_half(c, V1, R(S5) + 0x12);
    load_word(c, A2, R(T3) + 0x4);
    load_signed_half(c, A1, R(S5) + 0xe);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T2) & 0x2;
        if (guest_branch(c, taken))
            goto L_8004ABF0;
    }
    set_reg(c, V0, (s32)R(A2) < (s32)R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T2) & 0x2;
        if (guest_branch(c, taken))
            goto L_8004AC60;
    }
L_8004ABF0:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) << 1;
        if (guest_branch(c, taken))
            goto L_8004AC20;
    }
    set_reg(c, V0, R(V0) + R(S5));
    load_word(c, T3, R(SP) + 0x10);
    load_signed_half(c, V1, R(V0) + 0x6);
    load_word(c, A2, R(T3) + 0x4);
    load_signed_half(c, A1, R(V0) + 0x2);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(A2) < (s32)R(A1);
        if (guest_branch(c, taken))
            goto L_8004AC20;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8004AC60;
L_8004AC20:;
    load_word(c, T2, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T2) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_8004B068;
    }
    set_reg(c, V0, R(V0) + R(S5));
    load_word(c, T3, R(SP) + 0x10);
    load_signed_half(c, V1, R(V0) + 0x6);
    load_word(c, A0, R(T3) + 0x4);
    load_signed_half(c, A1, R(V0) + 0x2);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T2) & 0xf;
        if (guest_branch(c, taken))
            goto L_8004B070;
    }
    set_reg(c, V0, (s32)R(A0) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T2) & 0xf;
        if (guest_branch(c, taken))
            goto L_8004B070;
    }
L_8004AC60:;
    load_word(c, T2, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, S3, R(T2) - R(S7));
    nc_mult(c, R(S3), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T2, R(SP) + 0x38);
    set_reg(c, A3, c->lo);
    set_reg(c, S4, R(T2) - R(FP));
    guest_nop(c);
    nc_mult(c, R(S4), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T2, R(SP) + 0x10);
    guest_nop(c);
    load_word(c, V0, R(T2));
    set_reg(c, A2, c->lo);
    set_reg(c, V0, R(V0) - R(S7));
    guest_nop(c);
    nc_mult(c, R(V0), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T3, R(SP) + 0x18);
    set_reg(c, A1, c->lo);
    load_word(c, T2, R(SP) + 0x18);
    guest_nop(c);
    nc_mult(c, R(T2), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    set_reg(c, T1, (u32)((s32)R(T1) >> 12));
    guest_nop(c);
    nc_mult(c, R(T1), R(T1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T2, R(SP) + 0x10);
    guest_nop(c);
    load_word(c, V0, R(T2) + 0x8);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) - R(FP));
    guest_nop(c);
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S2, R(A3) + R(A2));
    set_reg(c, A0, R(A0) - R(V1));
    set_reg(c, T0, c->lo);
    R(S1) = R(A1) + R(T0);
    guest_call(c, 0x800475e4, 0x8004acf4);
    set_reg(c, A0, R(S2));
    R(S0) = R(V0);
    guest_call(c, 0x800475e4, 0x8004ad00);
    nc_mult(c, R(S0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S0, c->lo);
    set_reg(c, A1, R(S1) - R(S0));
    R(A2) = R(S1) + R(S0);
    if (guest_branch(c, (s32)R(A1) >= 0))
        goto L_8004AD1C;
    if (guest_branch(c, (s32)R(A2) < 0))
        goto L_8004B064;
L_8004AD1C:;
    set_reg(c, V1, (s32)R(S2) < (s32)R(A1));
    R(V0) = (s32)R(S2) < (s32)R(A2);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004AD30;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004B064;
L_8004AD30:;
    R(A0) = 0;
    if (guest_branch(c, (s32)R(A1) < 0))
        goto L_8004AD3C;
    set_reg(c, A0, R(V1) ^ 0x1);
L_8004AD3C:;
    R(V1) = 0;
    if (guest_branch(c, (s32)R(A2) < 0))
        goto L_8004AD4C;
    set_reg(c, V0, (s32)R(S2) < (s32)R(A2));
    set_reg(c, V1, R(V0) ^ 0x1);
L_8004AD4C:;
    set_reg(c, V0, R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1);
        if (guest_branch(c, taken))
            goto L_8004AE44;
    }
    nc_mult(c, R(S3), R(A2));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004AD94;
    load_word(c, A0, R(S6));
    load_word(c, A1, R(S6) + 0x8);
    load_word(c, T2, R(SP) + 0x30);
    load_word(c, T3, R(SP) + 0x38);
    set_reg(c, A0, R(T2) - R(A0));
    R(A1) = R(A1) - R(T3);
    guest_call(c, 0x80047684, 0x8004ad7c);
    set_reg(c, S3, R(V0) << 4);
    load_word(c, A0, R(S6));
    load_word(c, A1, R(S6) + 0x8);
    set_reg(c, A0, R(S7) - R(A0));
    R(A1) = R(A1) - R(FP);
    guest_branch(c, true);
    goto L_8004AF00;
L_8004AD94:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004ADB0;
    nc_break(c, 0x8004adac, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004ADB0:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004ADC8;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004ADC8;
    nc_break(c, 0x8004adc4, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004ADC8:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S4), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004ADF4;
    nc_break(c, 0x8004adf0, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004ADF4:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004AE0C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004AE0C;
    nc_break(c, 0x8004ae08, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AE0C:;
    set_reg(c, A2, c->lo);
    load_word(c, A0, R(S6));
    load_word(c, A1, R(S6) + 0x8);
    set_reg(c, A0, R(A0) - R(S7));
    set_reg(c, A1, R(A1) - R(FP));
    set_reg(c, A0, R(V1) - R(A0));
    R(A1) = R(A1) - R(A2);
    guest_call(c, 0x80047684, 0x8004ae2c);
    set_reg(c, S3, R(V0) << 4);
    load_word(c, A0, R(S6));
    load_word(c, A1, R(S6) + 0x8);
    set_reg(c, A0, R(S7) - R(A0));
    R(A1) = R(A1) - R(FP);
    guest_branch(c, true);
    goto L_8004AF00;
L_8004AE44:;
    nc_mult(c, R(S3), R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004AF10;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004AE68;
    nc_break(c, 0x8004ae64, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AE68:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004AE80;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004AE80;
    nc_break(c, 0x8004ae7c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AE80:;
    set_reg(c, A2, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S4), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004AEAC;
    nc_break(c, 0x8004aea8, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AEAC:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004AEC4;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004AEC4;
    nc_break(c, 0x8004aec0, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AEC4:;
    set_reg(c, A3, c->lo);
    load_word(c, V1, R(S6) + 0x8);
    load_word(c, T3, R(SP) + 0x38);
    load_word(c, T2, R(SP) + 0x30);
    set_reg(c, A1, R(V1) - R(T3));
    load_word(c, V0, R(S6));
    set_reg(c, V1, R(V1) - R(FP));
    set_reg(c, A0, R(T2) - R(V0));
    set_reg(c, V0, R(V0) - R(S7));
    set_reg(c, S1, R(A2) - R(V0));
    R(S0) = R(V1) - R(A3);
    guest_call(c, 0x80047684, 0x8004aef4);
    set_reg(c, S3, R(V0) << 4);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S0));
L_8004AF00:;
    guest_call(c, 0x80047684, 0x8004af08);
    R(S2) = R(V0) << 4;
    guest_branch(c, true);
    goto L_8004B050;
L_8004AF10:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004AF2C;
    nc_break(c, 0x8004af28, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AF2C:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004AF44;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004AF44;
    nc_break(c, 0x8004af40, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AF44:;
    set_reg(c, A0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S4), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004AF70;
    nc_break(c, 0x8004af6c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AF70:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004AF88;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004AF88;
    nc_break(c, 0x8004af84, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AF88:;
    set_reg(c, A1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S3), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004AFB4;
    nc_break(c, 0x8004afb0, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AFB4:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004AFCC;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004AFCC;
    nc_break(c, 0x8004afc8, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AFCC:;
    set_reg(c, A3, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S4), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S2) != 0))
        goto L_8004AFF8;
    nc_break(c, 0x8004aff4, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004AFF8:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(S2) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004B010;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004B010;
    nc_break(c, 0x8004b00c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004B010:;
    set_reg(c, A2, c->lo);
    load_word(c, V1, R(S6));
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(S7));
    load_word(c, V0, R(S6) + 0x8);
    set_reg(c, A0, R(A0) - R(V1));
    set_reg(c, V0, R(V0) - R(FP));
    set_reg(c, A1, R(V0) - R(A1));
    set_reg(c, S0, R(A3) - R(V1));
    R(S1) = R(V0) - R(A2);
    guest_call(c, 0x80047684, 0x8004b03c);
    set_reg(c, S2, R(V0) << 4);
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x80047684, 0x8004b04c);
    set_reg(c, S3, R(V0) << 4);
L_8004B050:;
    set_reg(c, A0, R(S3));
    load_word(c, A2, R(SP) + 0x90);
    load_word(c, A3, R(SP) + 0x94);
    R(A1) = R(S2);
    guest_call(c, 0x80049c34, 0x8004b064);
L_8004B064:;
    load_word(c, T2, R(SP) + 0x40);
L_8004B068:;
    guest_nop(c);
    set_reg(c, V0, R(T2) & 0xf);
L_8004B070:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004B088;
    load_signed_half(c, V0, R(S5) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S5, R(S5) + R(V0));
L_8004B088:;
    set_reg(c, S5, R(S5) + 0xa);
    load_word(c, T3, R(SP) + 0x20);
    load_word(c, T2, R(SP) + 0x40);
    load_word(c, S7, R(SP) + 0x30);
    load_word(c, FP, R(SP) + 0x38);
    set_reg(c, T2, R(T2) >> 4);
    store_word(c, R(SP) + 0x40, R(T2));
    load_word(c, T2, R(SP) + 0x28);
    set_reg(c, T3, R(T3) + 0x1);
    set_reg(c, V0, (s32)R(T3) < (s32)R(T2));
    MEM_W32(R(SP) + 0x20, R(T3));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004A878;
L_8004B0B8:;
    load_word(c, RA, R(SP) + 0x7c);
    load_word(c, FP, R(SP) + 0x78);
    load_word(c, S7, R(SP) + 0x74);
    load_word(c, S6, R(SP) + 0x70);
    load_word(c, S5, R(SP) + 0x6c);
    load_word(c, S4, R(SP) + 0x68);
    load_word(c, S3, R(SP) + 0x64);
    load_word(c, S2, R(SP) + 0x60);
    load_word(c, S1, R(SP) + 0x5c);
    load_word(c, S0, R(SP) + 0x58);
    set_reg(c, SP, R(SP) + 0x80);
    guest_return(c);
    return true;
}

bool nc_psx2_8004B77C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x128);
    set_reg(c, T7, 0);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x74);
    set_reg(c, T9, 0);
    store_word(c, R(SP) + 0x118, R(S6));
    set_reg(c, S6, R(A0));
    store_word(c, R(SP) + 0x124, R(RA));
    store_word(c, R(SP) + 0x120, R(FP));
    store_word(c, R(SP) + 0x11c, R(S7));
    store_word(c, R(SP) + 0x114, R(S5));
    store_word(c, R(SP) + 0x110, R(S4));
    store_word(c, R(SP) + 0x10c, R(S3));
    store_word(c, R(SP) + 0x108, R(S2));
    store_word(c, R(SP) + 0x104, R(S1));
    store_word(c, R(SP) + 0x100, R(S0));
    load_word(c, V1, R(S6));
    set_reg(c, T1, R(V0) + 0x4);
    load_word(c, V0, R(S6) + 0x10);
    guest_nop(c);
    R(T6) = R(S6) + 0x10;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004B7E8;
    load_word(c, V1, R(S6) + 0x8);
    load_word(c, V0, R(S6) + 0x18);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8004BE08;
    }
L_8004B7E8:;
    load_word(c, A0, R(S6));
    load_word(c, V1, R(T6));
    guest_nop(c);
    set_reg(c, V0, (s32)R(A0) < (s32)R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004B814;
    set_reg(c, V1, -R(V1));
    set_reg(c, A0, -R(A0));
    store_word(c, R(SP) + 0xb0, R(V1));
    MEM_W32(R(SP) + 0xb8, R(A0));
    guest_branch(c, true);
    goto L_8004B824;
L_8004B814:;
    set_reg(c, A0, -R(A0));
    store_word(c, R(SP) + 0xb0, R(A0));
    set_reg(c, V1, -R(V1));
    store_word(c, R(SP) + 0xb8, R(V1));
L_8004B824:;
    load_word(c, A0, R(S6) + 0x8);
    load_word(c, V1, R(T6) + 0x8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004B848;
    store_word(c, R(SP) + 0xc0, R(V1));
    MEM_W32(R(SP) + 0xc8, R(A0));
    guest_branch(c, true);
    goto L_8004B850;
L_8004B848:;
    store_word(c, R(SP) + 0xc0, R(A0));
    store_word(c, R(SP) + 0xc8, R(V1));
L_8004B850:;
    load_word(c, V0, R(S6));
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004B864;
    set_reg(c, V0, R(V0) + 0x1ff);
L_8004B864:;
    load_word(c, V1, R(T6));
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    R(A3) = -R(V0);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8004B878;
    set_reg(c, V1, R(V1) + 0x1ff);
L_8004B878:;
    load_word(c, A0, R(S6) + 0x8);
    set_reg(c, V0, (u32)((s32)R(V1) >> 9));
    R(A1) = -R(V0);
    if (guest_branch(c, (s32)R(A0) >= 0))
        goto L_8004B88C;
    set_reg(c, A0, R(A0) + 0x1ff);
L_8004B88C:;
    load_word(c, V0, R(T6) + 0x8);
    guest_nop(c);
    R(V1) = (u32)((s32)R(A0) >> 9);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004B8A0;
    set_reg(c, V0, R(V0) + 0x1ff);
L_8004B8A0:;
    set_reg(c, A2, (u32)((s32)R(V0) >> 9));
    set_reg(c, V0, (s32)R(A1) < (s32)R(A3));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3);
        if (guest_branch(c, taken))
            goto L_8004B8B8;
    }
    set_reg(c, A3, R(A1));
    set_reg(c, A1, R(V0));
L_8004B8B8:;
    set_reg(c, V0, (s32)R(A2) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1);
        if (guest_branch(c, taken))
            goto L_8004B8CC;
    }
    set_reg(c, V1, R(A2));
    set_reg(c, A2, R(V0));
L_8004B8CC:;
    set_reg(c, FP, R(V1));
    set_reg(c, V0, (s32)R(A2) < (s32)R(FP));
    R(T2) = R(SP) + 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004B93C;
    set_reg(c, T0, 0x20);
L_8004B8E0:;
    set_reg(c, S1, R(A3));
    set_reg(c, V0, (s32)R(A1) < (s32)R(A3));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T7) << 2;
        if (guest_branch(c, taken))
            goto L_8004B92C;
    }
    set_reg(c, A0, R(FP) << 6);
    set_reg(c, V1, R(V0) + R(T2));
    set_reg(c, V0, R(S1) + R(A0));
L_8004B8FC:;
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    load_half(c, V0, R(V0));
    set_reg(c, T7, R(T7) + 0x1);
    set_reg(c, V0, R(T1) + R(V0));
    store_word(c, R(V1), R(V0));
    R(V1) = R(V1) + 0x4;
    if (guest_branch(c, R(T7) == R(T0)))
        goto L_8004B998;
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < (s32)R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) + R(A0);
        if (guest_branch(c, taken))
            goto L_8004B8FC;
    }
L_8004B92C:;
    set_reg(c, FP, R(FP) + 0x1);
    set_reg(c, V0, (s32)R(A2) < (s32)R(FP));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004B8E0;
L_8004B93C:;
    load_word(c, V0, R(S6));
    load_word(c, V1, R(T6));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S6) + 0x8);
    load_word(c, V1, R(T6) + 0x8);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, R(V0) - R(V1));
    guest_nop(c);
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0xec, R(T6));
    store_word(c, R(SP) + 0xf0, R(T7));
    store_word(c, R(SP) + 0xf8, R(T9));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x8004b980);
    set_reg(c, A1, R(V0));
    load_word(c, T6, R(SP) + 0xec);
    load_word(c, T7, R(SP) + 0xf0);
    load_word(c, T9, R(SP) + 0xf8);
    R(T8) = R(SP) + 0x10;
    if (guest_branch(c, R(A1) != 0))
        goto L_8004B9A0;
L_8004B998:;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8004BE08;
L_8004B9A0:;
    load_word(c, V0, R(S6));
    load_word(c, V1, R(T6));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 8);
    nc_div(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(A1) != 0))
        goto L_8004B9C4;
    nc_break(c, 0x8004b9c0, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004B9C4:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(A1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004B9DC;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004B9DC;
    nc_break(c, 0x8004b9d8, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004B9DC:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(SP) + 0x90, R(V1));
    load_word(c, V0, R(S6) + 0x8);
    load_word(c, V1, R(T6) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 8);
    nc_div(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(A1) != 0))
        goto L_8004BA10;
    nc_break(c, 0x8004ba0c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004BA10:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(A1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004BA28;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004BA28;
    nc_break(c, 0x8004ba24, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004BA28:;
    set_reg(c, V0, c->lo);
    set_reg(c, FP, 0);
    set_reg(c, V1, R(V1) + R(V0));
    MEM_W32(R(SP) + 0x98, R(V1));
    if (guest_branch(c, (s32)R(T7) <= 0))
        goto L_8004BD8C;
L_8004BA3C:;
    set_reg(c, V1, R(T9) << 16);
    R(V0) = 0xffff;
    if (guest_branch(c, R(V1) != 0))
        goto L_8004BD8C;
    load_word(c, S5, R(T8));
    guest_nop(c);
    load_half(c, S2, R(S5));
    guest_nop(c);
    R(S5) = R(S5) + 0x2;
    if (guest_branch(c, R(S2) == R(V0)))
        goto L_8004BD7C;
    R(V0) = R(S2) << 3;
    if (guest_branch(c, R(V1) != 0))
        goto L_8004BD7C;
L_8004BA68:;
    set_reg(c, V0, R(V0) + R(S2));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A1, R(V0) + R(V1));
    load_word(c, A0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x20);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) | 0x20;
        if (guest_branch(c, taken))
            goto L_8004BD60;
    }
    load_signed_half(c, V1, R(A1) + 0x10);
    store_word(c, R(A1), R(V0));
    load_word(c, T3, R(SP) + 0xb0);
    guest_nop(c);
    set_reg(c, V1, (s32)R(V1) < (s32)R(T3));
    if (guest_branch(c, R(V1) != 0))
        goto L_8004BD60;
    load_signed_half(c, V0, R(A1) + 0x14);
    load_word(c, T3, R(SP) + 0xc0);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(T3));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BD60;
    load_signed_half(c, V0, R(A1) + 0xe);
    load_word(c, T3, R(SP) + 0xb8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T3) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BD60;
    load_signed_half(c, V0, R(A1) + 0x12);
    load_word(c, T3, R(SP) + 0xc8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T3) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BD60;
    load_signed_half(c, V1, R(A1) + 0xa);
    load_word(c, V0, R(S6));
    load_word(c, T2, R(SP) + 0x90);
    load_word(c, A2, R(T6));
    set_reg(c, T4, R(V1) - R(V0));
    set_reg(c, T5, R(T2) - R(A2));
    nc_mult(c, R(T4), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, T1, R(A1) + 0xc);
    load_word(c, T0, R(SP) + 0x98);
    load_word(c, A0, R(T6) + 0x8);
    load_word(c, V0, R(S6) + 0x8);
    set_reg(c, A3, c->lo);
    set_reg(c, S0, R(T1) - R(V0));
    set_reg(c, V0, R(T0) - R(A0));
    nc_mult(c, R(S0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S1, c->lo);
    set_reg(c, V0, R(A3) + R(S1));
    load_signed_half(c, A3, R(A1) + 0x16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
    R(V1) = R(V1) - R(A2);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BD60;
    set_reg(c, V0, R(A2) - R(T2));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, c->lo);
    set_reg(c, V0, R(T1) - R(A0));
    set_reg(c, V1, R(A0) - R(T0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, R(A2) + R(T0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
    nc_mult(c, R(T4), R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BD60;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S0), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) + R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004BBA0;
    set_reg(c, V0, -R(V0));
L_8004BBA0:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BD60;
    set_reg(c, S1, 0);
    load_word(c, S0, R(A1) + 0x1c);
    load_word(c, S7, R(A1) + 0x18);
    load_word(c, V0, R(A1) + 0x4);
    load_signed_half(c, T0, R(S0));
    set_reg(c, S0, R(S0) + 0x2);
    load_signed_half(c, A3, R(S0));
    set_reg(c, T1, R(V0) & 0xf);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(T1) == 0))
        goto L_8004BD60;
L_8004BBD8:;
    load_signed_half(c, S4, R(S0));
    load_word(c, V0, R(S6) + 0x8);
    set_reg(c, A0, R(S4) - R(T0));
    set_reg(c, V0, R(V0) - R(A3));
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, S3, R(S0) + 0x2);
    load_word(c, V0, R(S6));
    set_reg(c, A2, c->lo);
    set_reg(c, V1, R(S3) - R(A3));
    set_reg(c, V0, R(V0) - R(T0));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T6) + 0x8);
    set_reg(c, A1, c->lo);
    set_reg(c, V0, R(V0) - R(A3));
    guest_nop(c);
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T6));
    set_reg(c, A0, c->lo);
    set_reg(c, V0, R(V0) - R(T0));
    guest_nop(c);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(A2) - R(A1));
    set_reg(c, V1, ~(0 | R(V1)));
    set_reg(c, T2, c->lo);
    set_reg(c, V0, R(A0) - R(T2));
    R(V1) = R(V1) >> 31;
    if (guest_branch(c, (s32)R(V0) < 0))
        goto L_8004BC58;
    set_reg(c, T3, 0x1);
    R(V0) = R(S7) & 0xf;
    if (guest_branch(c, R(V1) != R(T3)))
        goto L_8004BC60;
    guest_branch(c, true);
    goto L_8004BD2C;
L_8004BC58:;
    R(V0) = R(S7) & 0xf;
    if (guest_branch(c, R(V1) == 0))
        goto L_8004BD2C;
L_8004BC60:;
    load_word(c, A2, R(S6));
    load_word(c, A1, R(T6));
    load_word(c, A0, R(S6) + 0x8);
    set_reg(c, A1, R(A2) - R(A1));
    set_reg(c, V0, R(A0) - R(A3));
    nc_mult(c, R(A1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(T6) + 0x8);
    set_reg(c, A3, c->lo);
    set_reg(c, V1, R(A0) - R(V1));
    set_reg(c, V0, R(A2) - R(T0));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    set_reg(c, A0, R(A0) - R(S3));
    guest_nop(c);
    nc_mult(c, R(A1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    set_reg(c, A2, R(A2) - R(S4));
    guest_nop(c);
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(A3) - R(V0));
    set_reg(c, V1, ~(0 | R(V1)));
    set_reg(c, A2, c->lo);
    set_reg(c, V0, R(A0) - R(A2));
    R(V1) = R(V1) >> 31;
    if (guest_branch(c, (s32)R(V0) < 0))
        goto L_8004BCD8;
    set_reg(c, T3, 0x1);
    R(A0) = R(S2);
    if (guest_branch(c, R(V1) != R(T3)))
        goto L_8004BCE0;
    R(V0) = R(S7) & 0xf;
    guest_branch(c, true);
    goto L_8004BD2C;
L_8004BCD8:;
    R(A0) = R(S2);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004BD28;
L_8004BCE0:;
    set_reg(c, A1, R(SP) + 0xa0);
    store_word(c, R(SP) + 0xe8, R(T1));
    store_word(c, R(SP) + 0xec, R(T6));
    store_word(c, R(SP) + 0xf0, R(T7));
    store_word(c, R(SP) + 0xf4, R(T8));
    MEM_W32(R(SP) + 0xf8, R(T9));
    guest_call(c, 0x8001fbc8, 0x8004bcfc);
    load_word(c, V0, R(SP) + 0xa0);
    load_word(c, T1, R(SP) + 0xe8);
    load_word(c, T6, R(SP) + 0xec);
    load_word(c, T7, R(SP) + 0xf0);
    load_word(c, T8, R(SP) + 0xf4);
    load_word(c, T9, R(SP) + 0xf8);
    set_reg(c, V0, R(V0) & 0x2000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S7) & 0xf;
        if (guest_branch(c, taken))
            goto L_8004BD2C;
    }
    R(T9) = 0x1;
    guest_branch(c, true);
    goto L_8004BD60;
L_8004BD28:;
    set_reg(c, V0, R(S7) & 0xf);
L_8004BD2C:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004BD44;
    load_signed_half(c, V0, R(S0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S0, R(S0) + R(V0));
L_8004BD44:;
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, S7, R(S7) >> 4);
    set_reg(c, T0, R(S4));
    set_reg(c, A3, R(S3));
    set_reg(c, V0, (s32)R(S1) < (s32)R(T1));
    R(S0) = R(S0) + 0xa;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BBD8;
L_8004BD60:;
    load_half(c, S2, R(S5));
    set_reg(c, V0, 0xffff);
    R(S5) = R(S5) + 0x2;
    if (guest_branch(c, R(S2) == R(V0)))
        goto L_8004BD7C;
    set_reg(c, V0, R(T9));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) << 3;
        if (guest_branch(c, taken))
            goto L_8004BA68;
    }
L_8004BD7C:;
    set_reg(c, FP, R(FP) + 0x1);
    set_reg(c, V0, (s32)R(FP) < (s32)R(T7));
    R(T8) = R(T8) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BA3C;
L_8004BD8C:;
    set_reg(c, T8, R(SP) + 0x10);
    R(FP) = 0;
    if (guest_branch(c, (s32)R(T7) <= 0))
        goto L_8004BE04;
    set_reg(c, A3, 0xffff);
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xf38);
    set_reg(c, A2, 0xffffffdf);
L_8004BDA8:;
    load_word(c, S5, R(T8));
    guest_nop(c);
    load_half(c, S2, R(S5));
    guest_nop(c);
    R(S5) = R(S5) + 0x2;
    if (guest_branch(c, R(S2) == R(A3)))
        goto L_8004BDF4;
    set_reg(c, A0, 0xffff);
L_8004BDC4:;
    set_reg(c, V0, R(S2) << 3);
    set_reg(c, V0, R(V0) + R(S2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(A2));
    store_word(c, R(V0), R(V1));
    load_half(c, S2, R(S5));
    guest_nop(c);
    R(S5) = R(S5) + 0x2;
    if (guest_branch(c, R(S2) != R(A0)))
        goto L_8004BDC4;
L_8004BDF4:;
    set_reg(c, FP, R(FP) + 0x1);
    set_reg(c, V0, (s32)R(FP) < (s32)R(T7));
    R(T8) = R(T8) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BDA8;
L_8004BE04:;
    set_reg(c, V0, R(T9));
L_8004BE08:;
    load_word(c, RA, R(SP) + 0x124);
    load_word(c, FP, R(SP) + 0x120);
    load_word(c, S7, R(SP) + 0x11c);
    load_word(c, S6, R(SP) + 0x118);
    load_word(c, S5, R(SP) + 0x114);
    load_word(c, S4, R(SP) + 0x110);
    load_word(c, S3, R(SP) + 0x10c);
    load_word(c, S2, R(SP) + 0x108);
    load_word(c, S1, R(SP) + 0x104);
    load_word(c, S0, R(SP) + 0x100);
    set_reg(c, SP, R(SP) + 0x128);
    guest_return(c);
    return true;
}

bool nc_psx2_8004BEE8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x50);
    store_word(c, R(SP) + 0x3c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x48, R(S6));
    store_word(c, R(SP) + 0x4c, R(RA));
    store_word(c, R(SP) + 0x44, R(S5));
    store_word(c, R(SP) + 0x40, R(S4));
    store_word(c, R(SP) + 0x38, R(S2));
    store_word(c, R(SP) + 0x34, R(S1));
    store_word(c, R(SP) + 0x30, R(S0));
    load_half(c, V0, R(S3) + 0x16c);
    load_word(c, S2, R(S3) + 0x160);
    set_reg(c, V0, R(V0) & 0x80);
    R(S6) = R(A1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004BFFC;
    set_reg(c, V0, 0x200);
    store_word(c, R(S3) + 0x128, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    R(A1) = R(S3);
    guest_call(c, 0x800470dc, 0x8004bf3c);
    load_word(c, V0, R(S2) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ea0, R(V0));
    load_word(c, V0, R(S2) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x258);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e9c, R(V0));
    load_word(c, V0, R(S2) + 0x284);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e98, R(V0));
    load_word(c, A1, R(S2) + 0x27c);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e90, R(A1));
    load_word(c, V0, R(S2) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e8c, R(V0));
    load_word(c, V1, R(S2) + 0x284);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e60, R(A1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e5c, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e58, R(V1));
    R(A0) = R(S2);
    guest_call(c, 0x800472d8, 0x8004bfbc);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e48, R(V0));
    set_reg(c, V0, 0x4e2);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e4c, R(V0));
    set_reg(c, V0, 0x400);
    store_half(c, R(S3) + 0x8, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e48);
    load_half(c, V1, R(S3) + 0x16c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V1, R(V1) | 0x80);
    store_half(c, R(S3) + 0xa, R(V0));
    store_half(c, R(S3) + 0x16c, R(V1));
L_8004BFFC:;
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x4e24);
    set_reg(c, A3, R(V0));
    load_signed_half(c, A0, R(V0));
    load_byte(c, A1, R(S2) + 0x39b);
    set_reg(c, V0, 0x17);
    set_reg(c, V1, R(A1) & 0xff);
    R(A2) = 0;
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8004C05C;
    set_reg(c, V0, R(A1) - 0xf);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x280000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004C05C;
    load_word(c, V0, R(S2) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004C05C;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004C060;
L_8004C05C:;
    set_reg(c, A2, 0x1);
L_8004C060:;
    store_half(c, R(A3), R(A2));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004C0A8;
    R(A2) = 0x9c0000;
    if (guest_branch(c, R(A0) != 0))
        goto L_8004C0AC;
    set_reg(c, A1, 0xefff0000);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, A1, R(A1) | 0xffff);
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0x8000000);
    set_reg(c, V0, R(V0) | R(V1));
    set_reg(c, V0, R(V0) & R(A1));
    store_word(c, R(A0), R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7c32, 0);
L_8004C0A8:;
    set_reg(c, A2, 0x9c0000);
L_8004C0AC:;
    set_reg(c, A2, R(A2) | 0x4000);
    set_reg(c, A1, 0x1000000);
    set_reg(c, A1, R(A1) | 0x10);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, 0x1162);
    store_word(c, R(GP) + 0x368, R(V0));
    load_half(c, A0, R(V1) + 0x15d6);
    load_half(c, S5, R(V1) + 0x15d8);
    set_reg(c, V0, 0xc80);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c14, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c10, R(A2));
    load_word(c, V0, R(S2) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(A1));
    R(S4) = -R(A0);
    if (guest_branch(c, R(V0) != R(A1)))
        goto L_8004C120;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e60);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e5c);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e58);
    store_word(c, R(SP) + 0x20, R(V0));
    store_word(c, R(SP) + 0x24, R(V1));
    MEM_W32(R(SP) + 0x28, R(A0));
    guest_branch(c, true);
    goto L_8004C158;
L_8004C120:;
    load_word(c, V0, R(S2) + 0x27c);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V1, R(S2) + 0x284);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V1));
    load_word(c, A0, R(S2) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e60, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e58, R(V1));
    store_word(c, R(SP) + 0x24, R(A0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e5c, R(A0));
L_8004C158:;
    set_reg(c, A2, 0x800d0000);
    set_reg(c, A2, R(A2) - 0x4e90);
    load_word(c, V0, R(SP) + 0x20);
    load_word(c, A0, R(A2));
    load_word(c, V1, R(SP) + 0x28);
    set_reg(c, A1, 0x800d0000);
    load_word(c, A1, R(A1) - 0x4e88);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V1, R(V1) - R(A1));
    set_reg(c, V1, (u32)((s32)R(V1) >> 2));
    store_word(c, R(A2), R(A0));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    set_reg(c, A1, R(A1) + R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (u32)((s32)R(A0) >> 8);
        if (guest_branch(c, taken))
            goto L_8004C1C8;
    }
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e48);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0xc8);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e48, R(V0));
    guest_branch(c, true);
    goto L_8004C230;
L_8004C1C8:;
    set_reg(c, A0, R(S4) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, A0, R(V0) - R(A0));
    set_reg(c, V0, (u32)((s32)R(A1) >> 8));
    set_reg(c, A1, R(S5) << 16);
    set_reg(c, A1, (u32)((s32)R(A1) >> 16));
    R(A1) = R(V0) - R(A1);
    guest_call(c, 0x80047684, 0x8004c1e8);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e48);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) & 0xffff);
    set_reg(c, V0, (s32)R(A0) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_8004C214;
    }
    set_reg(c, V0, (s32)R(A0) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_8004C218;
    }
L_8004C214:;
    set_reg(c, A0, R(A0) + R(V0));
L_8004C218:;
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x4e48);
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(A0));
    store_word(c, R(V1), R(V0));
L_8004C230:;
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x4ca2);
    guest_nop(c);
    R(S0) = 0;
    if (guest_branch(c, R(V1) != 0))
        goto L_8004C258;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x4c98);
    guest_nop(c);
    set_reg(c, V0, R(V0) ^ 0x2);
    set_reg(c, S0, R(V0) < 0x1);
L_8004C258:;
    R(V0) = 0;
    if (guest_branch(c, R(V1) == 0))
        goto L_8004C274;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x4c98);
    guest_nop(c);
    set_reg(c, V0, R(V0) ^ 0x3);
    set_reg(c, V0, R(V0) < 0x1);
L_8004C274:;
    set_reg(c, S0, R(S0) | R(V0));
    R(S1) = 0x4e2;
    if (guest_branch(c, R(S0) == 0))
        goto L_8004C284;
    set_reg(c, S1, 0x578);
L_8004C284:;
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) - 0x4e4c);
    load_word(c, V1, R(A1));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e48);
    set_reg(c, V0, R(S1) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, S1, R(V1));
    MEM_W32(R(A1), R(S1));
    guest_call(c, 0x80035338, 0x8004c2b0);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S4) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e48);
    set_reg(c, T0, c->lo);
    set_reg(c, V1, (u32)((s32)R(T0) >> 14));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ea0, R(V0));
    guest_call(c, 0x8003531c, 0x8004c2e8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S5) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, T0, c->lo);
    set_reg(c, V1, (u32)((s32)R(T0) >> 14));
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(SP) + 0x24);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e98, R(V0));
    R(A3) = R(V1) + 0x2d0;
    if (guest_branch(c, R(S0) != 0))
        goto L_8004C320;
    set_reg(c, A3, R(V1) + 0x10e);
L_8004C320:;
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) - 0x4e8c);
    set_reg(c, V0, R(S6) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    load_word(c, A0, R(SP) + 0x24);
    set_reg(c, V1, 0x15);
    MEM_W32(R(A1), R(A0));
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_8004C354;
    set_reg(c, V0, R(S6) - 0x13);
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004C374;
L_8004C354:;
    load_half(c, V0, R(S2) + 0x35c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    set_reg(c, A3, R(A3) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    set_reg(c, V0, R(A0) + R(V0));
    store_word(c, R(A1), R(V0));
L_8004C374:;
    set_reg(c, A1, 0x51eb0000);
    set_reg(c, A2, 0x800d0000);
    set_reg(c, A2, R(A2) - 0x4e9c);
    load_word(c, A0, R(A2));
    set_reg(c, A1, R(A1) | 0x851f);
    set_reg(c, V1, R(A3) - R(A0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T0, c->hi);
    set_reg(c, V1, (u32)((s32)R(T0) >> 5));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    set_reg(c, A0, R(A0) + R(V1));
    MEM_W32(R(A2), R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004C3EC;
    set_reg(c, V0, R(S4) << 16);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4ea0);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, A2, R(V0) - R(V1));
    set_reg(c, V0, R(S5) << 16);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e98);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    R(A1) = R(V0) - R(V1);
    guest_branch(c, true);
    goto L_8004C41C;
L_8004C3EC:;
    set_reg(c, V0, R(S4) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e90);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e88);
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, A2, R(V0) - R(V1));
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, V0, R(S5) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, A1, R(V0) - R(A0));
L_8004C41C:;
    R(A0) = R(A2);
    guest_call(c, 0x80047684, 0x8004c424);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e9c);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e8c);
    set_reg(c, A1, R(S1));
    store_word(c, R(SP) + 0x14, R(V0));
    R(A0) = R(V1) - R(A0);
    guest_call(c, 0x80047684, 0x8004c444);
    store_word(c, R(SP) + 0x10, R(V0));
    store_half(c, R(S3) + 0x8, R(V0));
    load_word(c, V0, R(SP) + 0x14);
    set_reg(c, A0, R(S3));
    store_half(c, R(A0) + 0xc, 0);
    MEM_W16(R(A0) + 0xa, (u16)R(V0));
    guest_call(c, 0x80049838, 0x8004c460);
    load_word(c, RA, R(SP) + 0x4c);
    load_word(c, S6, R(SP) + 0x48);
    load_word(c, S5, R(SP) + 0x44);
    load_word(c, S4, R(SP) + 0x40);
    load_word(c, S3, R(SP) + 0x3c);
    load_word(c, S2, R(SP) + 0x38);
    load_word(c, S1, R(SP) + 0x34);
    load_word(c, S0, R(SP) + 0x30);
    set_reg(c, SP, R(SP) + 0x50);
    guest_return(c);
    return true;
}

bool nc_psx2_8004C48C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x4c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x50, R(RA));
    store_word(c, R(SP) + 0x48, R(S2));
    store_word(c, R(SP) + 0x44, R(S1));
    store_word(c, R(SP) + 0x40, R(S0));
    load_half(c, V0, R(S3) + 0x16c);
    load_word(c, S0, R(S3) + 0x160);
    set_reg(c, V0, R(V0) & 0x80);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x200;
        if (guest_branch(c, taken))
            goto L_8004C5B8;
    }
    store_word(c, R(S3) + 0x128, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    R(A1) = R(S3);
    guest_call(c, 0x800470dc, 0x8004c4d0);
    load_word(c, V0, R(S0) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ea0, R(V0));
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x258);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e9c, R(V0));
    load_word(c, V0, R(S0) + 0x284);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) + 0x4d0c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e98, R(V0));
    load_word(c, A3, R(S0) + 0x27c);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e90, R(A3));
    load_word(c, A2, R(S0) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e8c, R(A2));
    load_word(c, A1, R(S0) + 0x284);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(A1));
    load_word(c, V0, R(V1) + 0x27c);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e80, R(V0));
    load_word(c, V0, R(V1) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e7c, R(V0));
    load_word(c, V0, R(V1) + 0x284);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e60, R(A3));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e5c, R(A2));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e58, R(A1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e78, R(V0));
    R(A0) = R(S0);
    guest_call(c, 0x800472d8, 0x8004c578);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e48, R(V0));
    set_reg(c, V0, 0x4e2);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e4c, R(V0));
    set_reg(c, V0, 0x400);
    store_half(c, R(S3) + 0x8, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e48);
    load_half(c, V1, R(S3) + 0x16c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V1, R(V1) | 0x80);
    store_half(c, R(S3) + 0xa, R(V0));
    store_half(c, R(S3) + 0x16c, R(V1));
L_8004C5B8:;
    set_reg(c, S2, 0x800d0000);
    set_reg(c, S2, R(S2) + 0x7c08);
    set_reg(c, S1, 0x800d0000);
    set_reg(c, S1, R(S1) + 0x4c9e);
    load_signed_half(c, V1, R(S1));
    load_word(c, V0, R(S2));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004C5E4;
    set_reg(c, V0, -R(V0));
L_8004C5E4:;
    set_reg(c, V0, (s32)R(V0) < 5);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004C600;
    guest_call(c, 0x8002b5fc, 0x8004c5f8);
    set_reg(c, V0, R(V0) & 0x1f);
    store_half(c, R(S1), R(V0));
L_8004C600:;
    load_signed_half(c, V0, R(S1));
    load_word(c, V1, R(S2));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x4e24);
    set_reg(c, A3, R(V0));
    set_reg(c, V0, 0x17);
    store_word(c, R(S2), R(V1));
    load_byte(c, A0, R(S0) + 0x39b);
    load_signed_half(c, A2, R(A3));
    set_reg(c, V1, R(A0) & 0xff);
    R(A1) = 0;
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8004C67C;
    set_reg(c, V0, R(A0) - 0xf);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x280000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004C67C;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004C67C;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004C680;
L_8004C67C:;
    set_reg(c, A1, 0x1);
L_8004C680:;
    store_half(c, R(A3), R(A1));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    R(V1) = 0x380000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004C6CC;
    R(V1) = R(V1) | 0x4000;
    if (guest_branch(c, R(A2) != 0))
        goto L_8004C6D0;
    set_reg(c, A1, 0xefff0000);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, A1, R(A1) | 0xffff);
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0x8000000);
    set_reg(c, V0, R(V0) | R(V1));
    set_reg(c, V0, R(V0) & R(A1));
    store_word(c, R(A0), R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7c32, 0);
    set_reg(c, V1, 0x380000);
L_8004C6CC:;
    set_reg(c, V1, R(V1) | 0x4000);
L_8004C6D0:;
    set_reg(c, A0, 0x1000000);
    set_reg(c, A0, R(A0) | 0x10);
    set_reg(c, V0, 0x780);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c14, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c10, R(V1));
    load_word(c, V0, R(S0) + 0x330);
    set_reg(c, V1, 0x1162);
    store_word(c, R(GP) + 0x368, R(V1));
    set_reg(c, V0, R(V0) & R(A0));
    if (guest_branch(c, R(V0) != R(A0)))
        goto L_8004C72C;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e60);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e5c);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e58);
    store_word(c, R(SP) + 0x20, R(V0));
    store_word(c, R(SP) + 0x24, R(V1));
    MEM_W32(R(SP) + 0x28, R(A0));
    guest_branch(c, true);
    goto L_8004C764;
L_8004C72C:;
    load_word(c, V0, R(S0) + 0x27c);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V1, R(S0) + 0x284);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V1));
    load_word(c, A0, R(S0) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e60, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e58, R(V1));
    store_word(c, R(SP) + 0x24, R(A0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e5c, R(A0));
L_8004C764:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x340000;
        if (guest_branch(c, taken))
            goto L_8004C7F0;
    }
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e88);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e3c);
    set_reg(c, V0, R(V0) | 0x89ff);
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(A0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x370000;
        if (guest_branch(c, taken))
            goto L_8004C7AC;
    }
    R(V0) = 0x700;
    guest_branch(c, true);
    goto L_8004C7BC;
L_8004C7AC:;
    set_reg(c, V0, R(V0) | 0xdc00);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfffff900;
        if (guest_branch(c, taken))
            goto L_8004C7C4;
    }
L_8004C7BC:;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e38, R(V0));
L_8004C7C4:;
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x4e3c);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e38);
    load_word(c, A0, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 2));
    set_reg(c, A0, R(A0) + R(V1));
    MEM_W32(R(V0), R(A0));
    guest_branch(c, true);
    goto L_8004C83C;
L_8004C7F0:;
    load_word(c, A0, R(SP) + 0x20);
    set_reg(c, A1, 0x800d0000);
    load_word(c, A1, R(A1) - 0x4e90);
    set_reg(c, V0, 0x700);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e38, R(V0));
    load_word(c, V0, R(SP) + 0x28);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e88);
    set_reg(c, A0, R(A0) - R(A1));
    set_reg(c, A0, (u32)((s32)R(A0) >> 2));
    set_reg(c, A1, R(A1) + R(A0));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e90, R(A1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(V1));
L_8004C83C:;
    set_reg(c, A0, 0x4fec0000);
    set_reg(c, S1, 0x800d0000);
    load_word(c, S1, R(S1) - 0x4e88);
    set_reg(c, A0, R(A0) | 0x4ff);
    set_reg(c, A1, (u32)((s32)R(S1) >> 8));
    set_reg(c, S2, R(A1) - 0x3246);
    set_reg(c, V0, R(S2) << 4);
    set_reg(c, V0, R(V0) - R(S2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    set_reg(c, V0, R(V0) << 1);
    nc_mult(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(S2) << 1);
    set_reg(c, V1, R(V1) + R(S2));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, A2, c->hi);
    set_reg(c, V1, R(V1) + R(S2));
    set_reg(c, V1, R(V1) << 3);
    nc_mult(c, R(V1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S0, 0x800d0000);
    load_word(c, S0, R(S0) - 0x4e90);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, A0, (u32)((s32)R(A2) >> 8));
    set_reg(c, A0, R(A0) - R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e80);
    set_reg(c, A0, R(A0) + 0x46fa);
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, A3, c->hi);
    set_reg(c, S0, (u32)((s32)R(S0) >> 9));
    set_reg(c, S0, R(S0) - R(A0));
    nc_mult(c, R(S0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e78);
    set_reg(c, A1, R(A1) + 0x262);
    set_reg(c, S1, R(S1) + R(V0));
    set_reg(c, A2, c->lo);
    set_reg(c, S1, (u32)((s32)R(S1) >> 9));
    set_reg(c, S1, R(S1) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e98, R(A1));
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ea0, R(A0));
    set_reg(c, V0, (u32)((s32)R(A3) >> 8));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) + 0x1c2);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e9c, R(V0));
    set_reg(c, T1, c->lo);
    R(A0) = R(A2) + R(T1);
    guest_call(c, 0x800475e4, 0x8004c918);
    set_reg(c, S2, R(V0));
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x80047684, 0x8004c928);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e9c);
    set_reg(c, A1, R(S2));
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e7c);
    set_reg(c, A0, R(A0) - 0x96);
    R(A0) = R(A0) - R(V0);
    guest_call(c, 0x80047684, 0x8004c94c);
    store_word(c, R(SP) + 0x10, R(V0));
    store_half(c, R(S3) + 0x8, R(V0));
    load_word(c, V0, R(SP) + 0x14);
    set_reg(c, A0, R(S3));
    store_half(c, R(A0) + 0xc, 0);
    MEM_W16(R(A0) + 0xa, (u16)R(V0));
    guest_call(c, 0x80049838, 0x8004c968);
    load_word(c, RA, R(SP) + 0x50);
    load_word(c, S3, R(SP) + 0x4c);
    load_word(c, S2, R(SP) + 0x48);
    load_word(c, S1, R(SP) + 0x44);
    load_word(c, S0, R(SP) + 0x40);
    set_reg(c, SP, R(SP) + 0x58);
    guest_return(c);
    return true;
}

bool nc_psx2_8004C988(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x50);
    store_word(c, R(SP) + 0x48, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x4c, R(RA));
    store_word(c, R(SP) + 0x44, R(S1));
    store_word(c, R(SP) + 0x40, R(S0));
    load_half(c, V0, R(S2) + 0x16c);
    load_word(c, S0, R(S2) + 0x160);
    set_reg(c, V0, R(V0) & 0x80);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x200;
        if (guest_branch(c, taken))
            goto L_8004CAB0;
    }
    store_word(c, R(S2) + 0x128, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    R(A1) = R(S2);
    guest_call(c, 0x800470dc, 0x8004c9c8);
    load_word(c, V0, R(S0) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ea0, R(V0));
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x258);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e9c, R(V0));
    load_word(c, V0, R(S0) + 0x284);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) + 0x4d0c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e98, R(V0));
    load_word(c, A3, R(S0) + 0x27c);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e90, R(A3));
    load_word(c, A2, R(S0) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e8c, R(A2));
    load_word(c, A1, R(S0) + 0x284);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(A1));
    load_word(c, V0, R(V1) + 0x27c);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e80, R(V0));
    load_word(c, V0, R(V1) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e7c, R(V0));
    load_word(c, V0, R(V1) + 0x284);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e60, R(A3));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e5c, R(A2));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e58, R(A1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e78, R(V0));
    R(A0) = R(S0);
    guest_call(c, 0x800472d8, 0x8004ca70);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e48, R(V0));
    set_reg(c, V0, 0x4e2);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e4c, R(V0));
    set_reg(c, V0, 0x400);
    store_half(c, R(S2) + 0x8, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e48);
    load_half(c, V1, R(S2) + 0x16c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V1, R(V1) | 0x80);
    store_half(c, R(S2) + 0xa, R(V0));
    store_half(c, R(S2) + 0x16c, R(V1));
L_8004CAB0:;
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x4e24);
    set_reg(c, A3, R(V0));
    set_reg(c, V0, 0x17);
    load_byte(c, A0, R(S0) + 0x39b);
    load_signed_half(c, A2, R(A3));
    set_reg(c, V1, R(A0) & 0xff);
    R(A1) = 0;
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8004CB10;
    set_reg(c, V0, R(A0) - 0xf);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x280000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004CB10;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004CB10;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004CB14;
L_8004CB10:;
    set_reg(c, A1, 0x1);
L_8004CB14:;
    store_half(c, R(A3), R(A1));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    R(V1) = 0x9c0000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004CB60;
    R(V1) = R(V1) | 0x4000;
    if (guest_branch(c, R(A2) != 0))
        goto L_8004CB64;
    set_reg(c, A1, 0xefff0000);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, A1, R(A1) | 0xffff);
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0x8000000);
    set_reg(c, V0, R(V0) | R(V1));
    set_reg(c, V0, R(V0) & R(A1));
    store_word(c, R(A0), R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7c32, 0);
    set_reg(c, V1, 0x9c0000);
L_8004CB60:;
    set_reg(c, V1, R(V1) | 0x4000);
L_8004CB64:;
    set_reg(c, A0, 0x1000000);
    set_reg(c, A0, R(A0) | 0x10);
    set_reg(c, V0, 0xc80);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c14, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c10, R(V1));
    load_word(c, V0, R(S0) + 0x330);
    set_reg(c, V1, 0x1194);
    store_word(c, R(GP) + 0x368, R(V1));
    set_reg(c, V0, R(V0) & R(A0));
    if (guest_branch(c, R(V0) != R(A0)))
        goto L_8004CBC0;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e60);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e5c);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e58);
    store_word(c, R(SP) + 0x20, R(V0));
    store_word(c, R(SP) + 0x24, R(V1));
    MEM_W32(R(SP) + 0x28, R(A0));
    guest_branch(c, true);
    goto L_8004CBF8;
L_8004CBC0:;
    load_word(c, V0, R(S0) + 0x27c);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V1, R(S0) + 0x284);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V1));
    load_word(c, A0, R(S0) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e60, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e58, R(V1));
    store_word(c, R(SP) + 0x24, R(A0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e5c, R(A0));
L_8004CBF8:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x3b0000;
        if (guest_branch(c, taken))
            goto L_8004CC84;
    }
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e88);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e3c);
    set_reg(c, V0, R(V0) | 0x2dff);
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, V0, (s32)R(V0) < (s32)R(A0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x410000;
        if (guest_branch(c, taken))
            goto L_8004CC40;
    }
    R(V0) = 0xa00;
    guest_branch(c, true);
    goto L_8004CC50;
L_8004CC40:;
    set_reg(c, V0, R(V0) | 0x3c00);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfffff600;
        if (guest_branch(c, taken))
            goto L_8004CC58;
    }
L_8004CC50:;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e38, R(V0));
L_8004CC58:;
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x4e3c);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e38);
    load_word(c, A0, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 2));
    set_reg(c, A0, R(A0) + R(V1));
    MEM_W32(R(V0), R(A0));
    guest_branch(c, true);
    goto L_8004CCD0;
L_8004CC84:;
    load_word(c, A0, R(SP) + 0x20);
    set_reg(c, A1, 0x800d0000);
    load_word(c, A1, R(A1) - 0x4e90);
    set_reg(c, V0, 0xa00);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e38, R(V0));
    load_word(c, V0, R(SP) + 0x28);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e88);
    set_reg(c, A0, R(A0) - R(A1));
    set_reg(c, A0, (u32)((s32)R(A0) >> 2));
    set_reg(c, A1, R(A1) + R(A0));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e90, R(A1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(V1));
L_8004CCD0:;
    set_reg(c, S1, 0x800d0000);
    load_word(c, S1, R(S1) - 0x4e90);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e80);
    guest_nop(c);
    set_reg(c, S1, R(S1) + R(V0));
    set_reg(c, S1, (u32)((s32)R(S1) >> 9));
    set_reg(c, S1, R(S1) - 0x436c);
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S0, 0x800d0000);
    load_word(c, S0, R(S0) - 0x4e88);
    guest_nop(c);
    set_reg(c, V1, (u32)((s32)R(S0) >> 8));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e78);
    set_reg(c, V1, R(V1) + 0x208);
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, A0, c->lo);
    set_reg(c, S0, (u32)((s32)R(S0) >> 9));
    set_reg(c, S0, R(S0) - R(V1));
    nc_mult(c, R(S0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e98, R(V1));
    set_reg(c, V0, 0x1f4);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e9c, R(V0));
    set_reg(c, V0, 0x436c);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ea0, R(V0));
    set_reg(c, A2, c->lo);
    R(A0) = R(A0) + R(A2);
    guest_call(c, 0x800475e4, 0x8004cd50);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S0));
    R(S0) = R(V0);
    guest_call(c, 0x80047684, 0x8004cd60);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e9c);
    set_reg(c, A1, R(S0));
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e7c);
    set_reg(c, A0, R(A0) - 0x96);
    R(A0) = R(A0) - R(V0);
    guest_call(c, 0x80047684, 0x8004cd84);
    store_word(c, R(SP) + 0x10, R(V0));
    store_half(c, R(S2) + 0x8, R(V0));
    load_word(c, V0, R(SP) + 0x14);
    set_reg(c, A0, R(S2));
    store_half(c, R(A0) + 0xc, 0);
    MEM_W16(R(A0) + 0xa, (u16)R(V0));
    guest_call(c, 0x80049838, 0x8004cda0);
    load_word(c, RA, R(SP) + 0x4c);
    load_word(c, S2, R(SP) + 0x48);
    load_word(c, S1, R(SP) + 0x44);
    load_word(c, S0, R(SP) + 0x40);
    set_reg(c, SP, R(SP) + 0x50);
    guest_return(c);
    return true;
}

bool nc_psx2_8004CDBC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_word(c, V1, R(A0) + 0x27c);
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x7630);
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x7634);
    load_word(c, V1, R(A0) + 0x284);
    set_reg(c, V0, -R(V0));
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A1) + R(V1);
    guest_call(c, 0x800475e4, 0x8004ce08);
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004CE7C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x40, R(FP));
    set_reg(c, FP, R(A2));
    store_word(c, R(SP) + 0x44, R(RA));
    store_word(c, R(SP) + 0x3c, R(S7));
    store_word(c, R(SP) + 0x38, R(S6));
    store_word(c, R(SP) + 0x34, R(S5));
    store_word(c, R(SP) + 0x30, R(S4));
    store_word(c, R(SP) + 0x2c, R(S3));
    store_word(c, R(SP) + 0x28, R(S2));
    store_word(c, R(SP) + 0x20, R(S0));
    MEM_W32(R(SP) + 0x10, R(A1));
    guest_call(c, 0x800472d8, 0x8004ceb8);
    set_reg(c, S2, 0xf0000);
    set_reg(c, S2, R(S2) | 0x4240);
    set_reg(c, S3, 0);
    set_reg(c, S5, 0);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x1110);
    guest_nop(c);
    R(S7) = (u32)((s32)R(V0) >> 16);
    if (guest_branch(c, (s32)R(V1) <= 0))
        goto L_8004D068;
    set_reg(c, S6, 0x20000000);
    set_reg(c, V0, R(S3) << 2);
L_8004CEE8:;
    set_reg(c, AT, 0x800a0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) - 0x50bc);
    guest_nop(c);
    if (guest_branch(c, R(S0) == R(S1)))
        goto L_8004D050;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S6));
    R(S4) = R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004D050;
    load_word(c, A0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004D050;
    load_word(c, V1, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(S6));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_8004D050;
    }
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & 0x1000;
        if (guest_branch(c, taken))
            goto L_8004D050;
    }
    R(V1) = 0x40000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004D050;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004D050;
    load_word(c, V0, R(S1) + 0x2dc);
    load_word(c, V1, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004CF80;
    set_reg(c, V0, -R(V0));
L_8004CF80:;
    set_reg(c, V0, (s32)R(V0) < 208);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D050;
    R(A0) = R(S0);
    if (guest_branch(c, R(FP) == 0))
        goto L_8004D030;
    load_word(c, V0, R(S1) + 0x27c);
    load_word(c, A0, R(S0) + 0x27c);
    load_word(c, A1, R(S0) + 0x284);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A0, R(V0) - R(A0));
    load_word(c, V0, R(S1) + 0x284);
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    R(A1) = R(V0) - R(A1);
    guest_call(c, 0x80047684, 0x8004cfc0);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V1, 0xffff8000);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(V0) - R(S7));
    set_reg(c, A0, R(A0) & 0xffff);
    set_reg(c, V0, (s32)R(A0) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_8004CFEC;
    }
    set_reg(c, V0, (s32)R(A0) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_8004CFF0;
    }
L_8004CFEC:;
    set_reg(c, A0, R(A0) + R(V0));
L_8004CFF0:;
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7c2c);
    R(V0) = R(A0);
    if (guest_branch(c, (s32)R(A0) >= 0))
        goto L_8004D004;
    set_reg(c, V0, -R(V0));
L_8004D004:;
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A0) = R(S4);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D050;
    R(A1) = R(S1);
    guest_call(c, 0x8004ce18, 0x8004d018);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(S2));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D050;
    R(S5) = R(S4);
    guest_branch(c, true);
    goto L_8004D04C;
L_8004D030:;
    R(A1) = R(S1);
    guest_call(c, 0x8004ce18, 0x8004d038);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(S2));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D050;
    set_reg(c, S5, R(S0));
L_8004D04C:;
    set_reg(c, S2, R(V1));
L_8004D050:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, (s32)R(S3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S3) << 2;
        if (guest_branch(c, taken))
            goto L_8004CEE8;
    }
L_8004D068:;
    load_word(c, A3, R(SP) + 0x10);
    set_reg(c, V0, R(S5));
    store_word(c, R(A3), R(S2));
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
    guest_return(c);
    return true;
}

bool nc_psx2_8004D0A8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(RA));
    set_reg(c, A1, R(SP) + 0x10);
    R(A2) = 0x1;
    guest_call(c, 0x8004ce7c, 0x8004d0bc);
    load_word(c, RA, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8004D1D0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    R(A1) = 0;
    guest_call(c, 0x8004d1a0, 0x8004d1e8);
    set_reg(c, A0, R(S0));
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, A1, 0);
    load_word(c, V0, R(V1));
    set_reg(c, A2, 0);
    set_reg(c, V0, R(V0) | 0x8000);
    store_word(c, R(V1), R(V0));
    set_reg(c, V0, 0x7f);
    MEM_W8(R(A0) + 0x39c, (u8)R(V0));
    guest_call(c, 0x80043cbc, 0x8004d210);
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004D2D4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_byte(c, V1, R(S0) + 0x388);
    set_reg(c, V0, 0x4);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x12;
        if (guest_branch(c, taken))
            goto L_8004D340;
    }
    load_half(c, V0, R(S0) + 0x112);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8004D360;
    }
    R(A0) = R(S0);
    guest_call(c, 0x80051a74, 0x8004d310);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8004D360;
    }
    load_word(c, V0, R(S0) + 0x2cc);
    set_reg(c, V1, 0x21000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004D35C;
    load_byte(c, V0, R(S0) + 0x3a2);
    guest_nop(c);
    set_reg(c, V0, R(V0) ^ 0x4);
    R(V0) = R(V0) != 0;
    guest_branch(c, true);
    goto L_8004D360;
L_8004D340:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004D35C;
    load_half(c, V0, R(S0) + 0x10e);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    R(V0) = R(V0) < 0x1;
    guest_branch(c, true);
    goto L_8004D360;
L_8004D35C:;
    set_reg(c, V0, 0);
L_8004D360:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004D374(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    load_signed_half(c, V0, R(S0) + 0x35a);
    guest_nop(c);
    R(S1) = R(A1);
    if (guest_branch(c, (s32)R(V0) < 0))
        goto L_8004D3D4;
    set_reg(c, V0, R(S0) + 0x22c);
    {
        const bool taken = R(S1) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004D400;
    }
    R(A0) = R(S0);
    guest_call(c, 0x80051a74, 0x8004d3ac);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004D400;
    }
    load_byte(c, V1, R(S0) + 0x388);
    set_reg(c, V0, 0x4);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004D3DC;
    R(A0) = R(S0);
    guest_call(c, 0x8004d2d4, 0x8004d3cc);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8004D400;
    }
L_8004D3D4:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004D400;
L_8004D3DC:;
    load_half(c, V0, R(S0) + 0x10e);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004D400;
    }
    load_byte(c, V1, R(S1) + 0x2);
    set_reg(c, V0, 0x2);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8004D3D4;
    }
L_8004D400:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8004D4A4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x24, R(RA));
    load_byte(c, A0, R(S0) + 0x398);
    set_reg(c, A1, 0xf);
    R(V0) = 0x11;
    if (guest_branch(c, R(A0) == R(A1)))
        goto L_8004D4F8;
    if (guest_branch(c, R(A0) == R(V0)))
        goto L_8004D4F8;
    set_reg(c, A2, 0x18);
    R(V0) = 0xd;
    if (guest_branch(c, R(A0) == R(A2)))
        goto L_8004D4F8;
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x17;
        if (guest_branch(c, taken))
            goto L_8004D4F8;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8004D4F8;
    R(V0) = 0x10;
    if (guest_branch(c, R(V1) != R(A1)))
        goto L_8004D6B0;
L_8004D4F8:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D514;
    guest_call(c, 0x80052ee8, 0x8004d514);
L_8004D514:;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004D714;
    }
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x8000;
        if (guest_branch(c, taken))
            goto L_8004D570;
    }
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004D69C;
    set_reg(c, V0, 0x100000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004D714;
    }
    load_word(c, V0, R(S0) + 0x2f8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    R(A1) = 0x18;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D69C;
    guest_branch(c, true);
    goto L_8004D6A0;
L_8004D570:;
    set_reg(c, V0, 0x80000);
    set_reg(c, V0, R(V1) & R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D69C;
    R(A0) = R(S0);
    guest_call(c, 0x8004d2d4, 0x8004d588);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x64;
        if (guest_branch(c, taken))
            goto L_8004D600;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004d418, 0x8004d598);
    R(A2) = 0xfff70000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D5A8;
L_8004D5A0:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004D714;
L_8004D5A8:;
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0xe);
    load_byte(c, V1, R(S0) + 0x3a2);
    load_word(c, V0, R(S0) + 0x2d0);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, V0, R(V0) & R(A2));
    store_word(c, R(S0) + 0x2d0, R(V0));
    MEM_W8(R(S0) + 0x3a2, (u8)R(V1));
    guest_call(c, 0x8004d224, 0x8004d5d0);
    load_byte(c, V1, R(S0) + 0x388);
    set_reg(c, V0, 0x12);
    R(A0) = R(S0);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004D5F0;
    R(A1) = 0x555;
    guest_call(c, 0x80050294, 0x8004d5e8);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004D714;
L_8004D5F0:;
    R(A1) = 0x1000;
    guest_call(c, 0x80050294, 0x8004d5f8);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004D714;
L_8004D600:;
    load_word(c, V1, R(S0) + 0x27c);
    store_half(c, R(S0) + 0x362, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    store_half(c, R(S0) + 0x35c, 0);
    store_half(c, R(S0) + 0x2a0, 0);
    store_half(c, R(S0) + 0x29c, 0);
    set_reg(c, A0, (u32)((s32)R(V1) >> 8));
    set_reg(c, V1, 0x2000000);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S0) + 0x2c8, R(V0));
    if (guest_branch(c, (s32)R(A0) >= 0))
        goto L_8004D630;
    set_reg(c, A0, R(A0) + 0x1ff);
L_8004D630:;
    load_word(c, V1, R(S0) + 0x284);
    set_reg(c, V0, (u32)((s32)R(A0) >> 9));
    store_half(c, R(S0) + 0x3c, R(V0));
    set_reg(c, V0, (u32)((s32)R(V1) >> 8));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004D64C;
    set_reg(c, V0, R(V0) + 0x1ff);
L_8004D64C:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, 0xfffff7ff);
    load_word(c, A0, R(S0) + 0x27c);
    load_word(c, A1, R(S0) + 0x284);
    set_reg(c, A2, R(SP) + 0x10);
    store_half(c, R(S0) + 0x3e, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2c8, R(V0));
    guest_call(c, 0x80024b70, 0x8004d67c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D68C;
    R(A1) = R(SP) + 0x10;
    guest_call(c, 0x80037d20, 0x8004d68c);
L_8004D68C:;
    R(A0) = R(S0);
    guest_call(c, 0x80039994, 0x8004d694);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004D714;
L_8004D69C:;
    set_reg(c, A1, 0xe);
L_8004D6A0:;
    guest_call(c, 0x8004d224, 0x8004d6a8);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004D714;
L_8004D6B0:;
    {
        const bool taken = R(A0) == R(V0);
        R(V0) = 0x19;
        if (guest_branch(c, taken))
            goto L_8004D6D0;
    }
    {
        const bool taken = R(A0) == R(V0);
        R(V0) = 0xe;
        if (guest_branch(c, taken))
            goto L_8004D6D0;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8004D6D0;
    R(V0) = 0;
    if (guest_branch(c, R(V1) != R(A2)))
        goto L_8004D714;
L_8004D6D0:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D6EC;
    guest_call(c, 0x80052ee8, 0x8004d6ec);
L_8004D6EC:;
    load_word(c, A0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8004D5A0;
    }
    set_reg(c, V1, 0xffffffe7);
    set_reg(c, V1, R(A0) & R(V1));
    store_word(c, R(S0) + 0x330, R(V1));
    set_reg(c, V1, 0x5);
    store_half(c, R(S0) + 0x362, R(V1));
L_8004D714:;
    load_word(c, RA, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8004D728(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x2c, R(S3));
    store_word(c, R(SP) + 0x24, R(S1));
    load_word(c, V0, R(S2) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    R(S3) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DA30;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x10000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D89C;
    load_half(c, V0, R(S2) + 0x38);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S3) < (s32)R(V0));
    R(S1) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DA30;
    set_reg(c, V0, R(S1) << 1);
L_8004D788:;
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, A0, R(V0) + 0x3a);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x8000000;
        if (guest_branch(c, taken))
            goto L_8004D880;
    }
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_8004D880;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004D880;
    load_signed_half(c, V0, R(S0) + 0x360);
    guest_nop(c);
    R(S3) = 0x1;
    if (guest_branch(c, R(V0) != R(A0)))
        goto L_8004D880;
    R(A1) = R(SP) + 0x10;
    guest_call(c, 0x8001fbc8, 0x8004d7ec);
    load_signed_half(c, V1, R(SP) + 0x1a);
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_8004D880;
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x1;
        if (guest_branch(c, taken))
            goto L_8004D880;
    }
    R(A1) = 0x2fff;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DA14;
    set_reg(c, A2, 0);
    set_reg(c, V0, 0xa);
    store_half(c, R(S0) + 0x362, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c58);
    R(A3) = R(S0);
    guest_call(c, 0x8006c2e4, 0x8004d838);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x2000000);
    set_reg(c, V0, R(V1) & R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D864;
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    R(A3) = 0x31;
    guest_branch(c, true);
    goto L_8004D9B8;
L_8004D864:;
    set_reg(c, V0, 0x4000000);
    set_reg(c, V0, R(V1) & R(V0));
    R(A1) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D9A8;
    set_reg(c, A2, 0);
    R(A3) = 0x33;
    guest_branch(c, true);
    goto L_8004D9B8;
L_8004D880:;
    load_half(c, V0, R(S2) + 0x38);
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) << 1;
        if (guest_branch(c, taken))
            goto L_8004D788;
    }
    R(V0) = R(S3);
    guest_branch(c, true);
    goto L_8004DA34;
L_8004D89C:;
    load_half(c, V0, R(S2) + 0x38);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S3) < (s32)R(V0));
    R(S1) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DA30;
    set_reg(c, V0, R(S1) << 1);
L_8004D8B4:;
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, A0, R(V0) + 0x3a);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_8004DA1C;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DA1C;
    if (guest_branch(c, (s32)R(V1) < 0))
        goto L_8004DA1C;
    load_signed_half(c, V0, R(S0) + 0x360);
    guest_nop(c);
    R(S3) = 0x1;
    if (guest_branch(c, R(V0) != R(A0)))
        goto L_8004DA1C;
    R(A1) = R(SP) + 0x10;
    guest_call(c, 0x8001fbc8, 0x8004d914);
    load_signed_half(c, V1, R(SP) + 0x18);
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_8004DA1C;
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x1;
        if (guest_branch(c, taken))
            goto L_8004DA1C;
    }
    R(A1) = 0x2fff;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DA14;
    set_reg(c, A2, 0);
    set_reg(c, V0, 0xa);
    store_half(c, R(S0) + 0x362, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c58);
    R(A3) = R(S0);
    guest_call(c, 0x8006c2e4, 0x8004d960);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x2000000);
    set_reg(c, V0, R(V1) & R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D98C;
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    R(A3) = 0x31;
    guest_branch(c, true);
    goto L_8004D9B8;
L_8004D98C:;
    set_reg(c, V0, 0x4000000);
    set_reg(c, V0, R(V1) & R(V0));
    R(A1) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D9A8;
    set_reg(c, A2, 0);
    R(A3) = 0x33;
    guest_branch(c, true);
    goto L_8004D9B8;
L_8004D9A8:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0x2a);
L_8004D9B8:;
    guest_call(c, 0x8004e9ec, 0x8004d9c0);
    set_reg(c, A0, R(S0));
    load_byte(c, A1, R(S0) + 0x39f);
    set_reg(c, A2, 0xffff8000);
    R(A3) = 0xffff9f00;
    guest_call(c, 0x800517dc, 0x8004d9d4);
    set_reg(c, V1, R(V0));
    R(V0) = 0x1;
    if (guest_branch(c, R(V1) == 0))
        goto L_8004DA14;
    load_byte(c, A3, R(V1) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(A3) == R(V0);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8004DA34;
    }
    load_word(c, V0, R(V1) + 0x3c);
    guest_nop(c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DA14;
    set_reg(c, A1, 0x11);
    set_reg(c, A2, 0x800000);
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = R(A3) - 0x1;
    guest_call(c, 0x80058b9c, 0x8004da14);
L_8004DA14:;
    R(V0) = 0x2;
    guest_branch(c, true);
    goto L_8004DA34;
L_8004DA1C:;
    load_half(c, V0, R(S2) + 0x38);
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) << 1;
        if (guest_branch(c, taken))
            goto L_8004D8B4;
    }
L_8004DA30:;
    set_reg(c, V0, R(S3));
L_8004DA34:;
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S3, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8004DF8C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x20, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x28, R(S4));
    set_reg(c, S4, R(A2));
    store_word(c, R(SP) + 0x2c, R(S5));
    set_reg(c, S5, R(A3));
    set_reg(c, A1, 0x1);
    store_word(c, R(SP) + 0x18, R(S0));
    load_word(c, S0, R(SP) + 0x48);
    set_reg(c, A2, R(SP) + 0x10);
    store_word(c, R(SP) + 0x30, R(RA));
    MEM_W32(R(SP) + 0x24, R(S3));
    guest_call(c, 0x80051adc, 0x8004dfcc);
    set_reg(c, S3, R(V0));
    R(A0) = R(S1);
    if (guest_branch(c, R(S3) == 0))
        goto L_8004E188;
    set_reg(c, A1, R(S2));
    set_reg(c, A2, R(S0));
    load_byte(c, V0, R(S3));
    set_reg(c, A3, R(SP) + 0x14);
    set_reg(c, V0, R(V0) & 0xfe);
    MEM_W8(R(S3), (u8)R(V0));
    guest_call(c, 0x8004e6dc, 0x8004dff4);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, R(S0));
    load_word(c, A3, R(SP) + 0x14);
    R(S0) = R(V0);
    guest_call(c, 0x80069018, 0x8004e00c);
    set_reg(c, A0, R(S1));
    load_half(c, V0, R(S1) + 0x35a);
    set_reg(c, A1, R(S3));
    set_reg(c, V0, R(V0) - R(S0));
    MEM_W16(R(S1) + 0x35a, (u16)R(V0));
    guest_call(c, 0x8004d374, 0x8004e024);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004E044;
    set_reg(c, A1, 0x17);
    R(A2) = 0x80000;
    guest_call(c, 0x8004d0cc, 0x8004e038);
    set_reg(c, A0, R(S1));
    R(A1) = 0xffffffff;
    guest_call(c, 0x80052b80, 0x8004e044);
L_8004E044:;
    if (guest_branch(c, R(S4) == 0))
        goto L_8004E0D0;
    load_signed_half(c, V0, R(S1) + 0x35a);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004E094;
    load_word(c, A0, R(S1) + 0x27c);
    load_word(c, V0, R(S2) + 0x27c);
    load_word(c, A1, R(S1) + 0x284);
    set_reg(c, A0, R(A0) - R(V0));
    load_word(c, V0, R(S2) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, R(A1) - R(V0));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80047684, 0x8004e080);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S4));
    set_reg(c, A2, R(V0));
    R(A3) = 0x2;
    guest_branch(c, true);
    goto L_8004E0C8;
L_8004E094:;
    load_word(c, A0, R(S1) + 0x27c);
    load_word(c, V0, R(S2) + 0x27c);
    load_word(c, A1, R(S1) + 0x284);
    set_reg(c, A0, R(A0) - R(V0));
    load_word(c, V0, R(S2) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, R(A1) - R(V0));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80047684, 0x8004e0b8);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S4));
    set_reg(c, A2, R(V0));
    set_reg(c, A3, 0x8);
L_8004E0C8:;
    guest_call(c, 0x8005f2bc, 0x8004e0d0);
L_8004E0D0:;
    if (guest_branch(c, R(S5) == 0))
        goto L_8004E110;
    load_word(c, A0, R(S1) + 0x27c);
    load_word(c, V0, R(S2) + 0x27c);
    load_word(c, A1, R(S1) + 0x284);
    set_reg(c, A0, R(A0) - R(V0));
    load_word(c, V0, R(S2) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, R(A1) - R(V0));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80047684, 0x8004e0fc);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S5));
    set_reg(c, A2, R(V0));
    R(A3) = 0x1;
    guest_call(c, 0x8005f2bc, 0x8004e110);
L_8004E110:;
    R(V0) = 0x1;
    if (guest_branch(c, R(S2) == 0))
        goto L_8004E18C;
    load_byte(c, V0, R(S3) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(S1) + R(V0));
    load_word(c, A1, R(V0) + 0x48);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_8004E180;
    load_word(c, S0, R(A1) + 0x3c);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_8004E180;
    load_word(c, A0, R(S1) + 0x27c);
    load_word(c, V0, R(S2) + 0x27c);
    load_word(c, A1, R(S1) + 0x284);
    set_reg(c, A0, R(A0) - R(V0));
    load_word(c, V0, R(S2) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, R(A1) - R(V0));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80047684, 0x8004e16c);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S0));
    set_reg(c, A2, R(V0));
    R(A3) = 0x8;
    guest_call(c, 0x8005f2bc, 0x8004e180);
L_8004E180:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004E18C;
L_8004E188:;
    set_reg(c, V0, 0);
L_8004E18C:;
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S5, R(SP) + 0x2c);
    load_word(c, S4, R(SP) + 0x28);
    load_word(c, S3, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8004E1B4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x2c, R(S1));
    set_reg(c, S1, R(A0));
    set_reg(c, V1, R(A1));
    store_word(c, R(SP) + 0x30, R(S2));
    set_reg(c, S2, R(A2));
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, R(A3));
    MEM_W32(R(SP) + 0x34, R(RA));
    if (guest_branch(c, R(V1) == 0))
        goto L_8004E284;
    load_word(c, V0, R(V1));
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) + 0x7688);
    store_half(c, R(SP) + 0x10, R(V0));
    load_word(c, V0, R(V1) + 0x4);
    set_reg(c, A1, R(SP) + 0x10);
    store_half(c, R(SP) + 0x12, R(V0));
    load_word(c, V0, R(V1) + 0x8);
    set_reg(c, A2, R(SP) + 0x18);
    MEM_W16(R(SP) + 0x14, (u16)R(V0));
    guest_call(c, 0x8007a320, 0x8004e208);
    load_word(c, V0, R(SP) + 0x18);
    set_reg(c, V1, 0x800d0000);
    load_half(c, V1, R(V1) + 0x7630);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(SP) + 0x10, R(V0));
    load_word(c, V0, R(SP) + 0x1c);
    set_reg(c, V1, 0x800d0000);
    load_half(c, V1, R(V1) + 0x7632);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(SP) + 0x12, R(V0));
    load_word(c, V0, R(SP) + 0x20);
    set_reg(c, V1, 0x800d0000);
    load_half(c, V1, R(V1) + 0x7634);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(S0) >> 31);
    set_reg(c, V0, R(S0) + R(V0));
    R(A3) = (u32)((s32)R(V0) >> 1);
    if (guest_branch(c, R(S2) == 0))
        goto L_8004E270;
    set_reg(c, A0, R(SP) + 0x10);
    load_word(c, A2, R(S1) + 0x2e0);
    R(A1) = 0x10;
    guest_branch(c, true);
    goto L_8004E27C;
L_8004E270:;
    set_reg(c, A0, R(SP) + 0x10);
    load_word(c, A2, R(S1) + 0x2e0);
    set_reg(c, A1, 0xf);
L_8004E27C:;
    guest_call(c, 0x80058b9c, 0x8004e284);
L_8004E284:;
    load_word(c, RA, R(SP) + 0x34);
    load_word(c, S2, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8004F054(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x18, R(S2));
    load_byte(c, V1, R(S1) + 0x388);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0x8);
    set_reg(c, V0, R(V0) < 0x2);
    R(S2) = R(A2);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F098;
    set_reg(c, V1, R(V1) & 0xff);
    set_reg(c, V0, 0x10);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8004F09C;
    }
L_8004F098:;
    set_reg(c, V0, 0x1);
L_8004F09C:;
    store_byte(c, R(S0) + 0x38a, R(V0));
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, 0x20000);
    load_word(c, V0, R(V0));
    set_reg(c, V1, R(V1) | 0x30);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0x20000);
    {
        const bool taken = R(V0) != R(V1);
        R(V1) = 0x40000;
        if (guest_branch(c, taken))
            goto L_8004F0C8;
    }
    set_reg(c, V0, 0x1);
    store_byte(c, R(S0) + 0x38a, R(V0));
L_8004F0C8:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    load_word(c, V0, R(S1) + 0x2d0);
    set_reg(c, A2, 0x8);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S1) + 0x2d0, R(V0));
    guest_call(c, 0x8004f644, 0x8004f0e4);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0xffffffdf);
    store_word(c, R(S0) + 0x4, R(S1));
    set_reg(c, V0, R(V0) & R(V1));
    load_word(c, V1, R(S0) + 0x20);
    set_reg(c, V0, R(V0) | 0x300);
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(S2) - R(V0));
    store_word(c, R(S0) + 0x2d4, R(V0));
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8004F1CC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0xb0);
    store_word(c, R(SP) + 0x94, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0xa4, R(S7));
    set_reg(c, S7, R(A1));
    store_word(c, R(SP) + 0xa8, R(FP));
    store_word(c, R(SP) + 0xac, R(RA));
    store_word(c, R(SP) + 0xa0, R(S6));
    store_word(c, R(SP) + 0x9c, R(S5));
    store_word(c, R(SP) + 0x98, R(S4));
    store_word(c, R(SP) + 0x90, R(S2));
    store_word(c, R(SP) + 0x8c, R(S1));
    store_word(c, R(SP) + 0x88, R(S0));
    store_word(c, R(SP) + 0x68, 0);
    store_word(c, R(SP) + 0x78, 0);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x7800000);
    set_reg(c, V0, R(V0) & R(V1));
    R(FP) = 0;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F610;
    load_word(c, V0, R(S3) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, -R(V0));
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(S3) + 0x284);
    set_reg(c, S5, 0xf0000);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(S3) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    R(S5) = R(S5) | 0x4240;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F260;
    if (guest_branch(c, R(S7) == 0))
        goto L_8004F610;
L_8004F260:;
    set_reg(c, S6, 0xf0000);
    set_reg(c, S6, R(S6) | 0x4240);
    load_word(c, V0, R(S3) + 0x280);
    load_word(c, T1, R(SP) + 0x68);
    set_reg(c, S2, 0);
    store_word(c, R(SP) + 0x70, 0);
    store_word(c, R(SP) + 0x24, R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1138);
    load_word(c, V1, R(S3) + 0x280);
    set_reg(c, V0, R(T1) < R(V0));
    MEM_W32(R(SP) + 0x34, R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F3C4;
    set_reg(c, V0, R(S2) << 1);
L_8004F298:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, S0, R(AT) - 0x5590);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(S0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, S4, R(V0) << 2);
    set_reg(c, T0, R(S4) + R(V1));
    load_word(c, V1, R(T0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x800);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x80;
        if (guest_branch(c, taken))
            goto L_8004F3AC;
    }
    R(A0) = R(S3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F3AC;
    set_reg(c, A1, R(SP) + 0x60);
    set_reg(c, A2, 0x2aaa);
    load_signed_half(c, A3, R(T0) + 0xa);
    load_signed_half(c, V0, R(T0) + 0xc);
    set_reg(c, A3, -R(A3));
    MEM_W32(R(SP) + 0x10, R(V0));
    guest_call(c, 0x8003c9a0, 0x8004f2f4);
    set_reg(c, S1, R(V0));
    R(V0) = (s32)R(S1) < (s32)R(S6);
    if (guest_branch(c, R(S1) == 0))
        goto L_8004F3AC;
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F3AC;
    R(A1) = 0x8000;
    guest_call(c, 0x8002e534, 0x8004f310);
    set_reg(c, S0, R(V0));
    if (guest_branch(c, R(S0) == 0))
        goto L_8004F3AC;
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf38);
    guest_nop(c);
    set_reg(c, A0, R(S4) + R(A0));
    load_signed_half(c, V0, R(A0) + 0xa);
    guest_nop(c);
    store_word(c, R(SP) + 0x30, R(V0));
    load_signed_half(c, V0, R(A0) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x38, R(V0));
    load_word(c, V0, R(S3) + 0x27c);
    load_signed_half(c, V1, R(A0) + 0xa);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(V0) + R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S3) + 0x284);
    load_signed_half(c, V1, R(A0) + 0xc);
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A1) + R(V1);
    guest_call(c, 0x800475e4, 0x8004f37c);
    set_reg(c, S5, R(V0));
    set_reg(c, A0, R(SP) + 0x20);
    R(A1) = 0x4;
    guest_call(c, 0x800250b0, 0x8004f38c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F3AC;
    set_reg(c, S6, R(S1));
    load_word(c, V0, R(SP) + 0x60);
    set_reg(c, T1, 0x1);
    store_word(c, R(SP) + 0x70, R(T1));
    store_word(c, R(SP) + 0x78, R(S0));
    store_word(c, R(SP) + 0x64, R(V0));
L_8004F3AC:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1138);
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, R(S2) < R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S2) << 1;
        if (guest_branch(c, taken))
            goto L_8004F298;
    }
L_8004F3C4:;
    load_word(c, T1, R(SP) + 0x70);
    guest_nop(c);
    R(A0) = R(S3);
    if (guest_branch(c, R(T1) == 0))
        goto L_8004F3EC;
    load_word(c, A1, R(SP) + 0x78);
    load_word(c, A2, R(SP) + 0x64);
    R(A3) = R(S7);
    guest_call(c, 0x8004f134, 0x8004f3e4);
    guest_branch(c, true);
    goto L_8004F610;
L_8004F3EC:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    guest_nop(c);
    R(S2) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_8004F5B0;
    set_reg(c, V0, R(S2) << 2);
L_8004F404:;
    set_reg(c, AT, 0x800a0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) - 0x50bc);
    guest_nop(c);
    R(V0) = 0x12080000;
    if (guest_branch(c, R(S0) == 0))
        goto L_8004F598;
    load_word(c, A0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(A0) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F598;
    load_word(c, V1, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x2000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_8004F598;
    }
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x100000;
        if (guest_branch(c, taken))
            goto L_8004F598;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F598;
    load_word(c, V0, R(S3) + 0x2dc);
    load_word(c, V1, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004F478;
    set_reg(c, V0, -R(V0));
L_8004F478:;
    set_reg(c, V0, (s32)R(V0) < 208);
    R(A0) = R(S3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F598;
    set_reg(c, A1, R(SP) + 0x64);
    set_reg(c, A2, 0x2aaa);
    load_word(c, A3, R(S0) + 0x27c);
    load_word(c, V0, R(S0) + 0x284);
    set_reg(c, A3, (u32)((s32)R(A3) >> 8));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    MEM_W32(R(SP) + 0x10, R(V0));
    guest_call(c, 0x8003c9a0, 0x8004f4a4);
    set_reg(c, S1, R(V0));
    if (guest_branch(c, R(S1) == 0))
        goto L_8004F598;
    R(V0) = (s32)R(S6) < (s32)R(S1);
    if (guest_branch(c, R(S7) == 0))
        goto L_8004F4C0;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F598;
L_8004F4C0:;
    load_word(c, V0, R(S0) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, -R(V0));
    store_word(c, R(SP) + 0x30, R(V0));
    load_word(c, V0, R(S0) + 0x284);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_word(c, R(SP) + 0x38, R(V0));
    load_word(c, V0, R(S3) + 0x280);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x5a);
    store_word(c, R(SP) + 0x24, R(V0));
    MEM_W32(R(SP) + 0x34, R(V0));
    if (guest_branch(c, R(S7) == 0))
        goto L_8004F51C;
    set_reg(c, A0, R(SP) + 0x20);
    R(A1) = 0x4;
    guest_call(c, 0x800250b0, 0x8004f508);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F598;
    set_reg(c, S6, R(S1));
    R(FP) = R(S0);
    guest_branch(c, true);
    goto L_8004F598;
L_8004F51C:;
    set_reg(c, A0, R(SP) + 0x20);
    R(A1) = 0x4;
    guest_call(c, 0x800250b0, 0x8004f528);
    R(A0) = R(SP) + 0x20;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F554;
    load_word(c, V1, R(SP) + 0x50);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(S5));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F598;
    set_reg(c, S5, R(V1));
    load_word(c, T1, R(SP) + 0x64);
    R(FP) = R(S0);
    guest_branch(c, true);
    goto L_8004F590;
L_8004F554:;
    load_word(c, V0, R(S3) + 0x280);
    set_reg(c, A1, 0x4);
    store_word(c, R(SP) + 0x24, R(V0));
    MEM_W32(R(SP) + 0x34, R(V0));
    guest_call(c, 0x800250b0, 0x8004f568);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F598;
    load_word(c, V1, R(SP) + 0x50);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(S5));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F598;
    set_reg(c, S5, R(V1));
    set_reg(c, FP, R(S0));
    load_word(c, T1, R(SP) + 0x64);
L_8004F590:;
    guest_nop(c);
    store_word(c, R(SP) + 0x68, R(T1));
L_8004F598:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S2) << 2;
        if (guest_branch(c, taken))
            goto L_8004F404;
    }
L_8004F5B0:;
    set_reg(c, S0, R(FP));
    if (guest_branch(c, R(S0) == 0))
        goto L_8004F604;
    R(A0) = 0;
    if (guest_branch(c, R(S7) == 0))
        goto L_8004F5EC;
    set_reg(c, A1, R(S0));
    set_reg(c, A2, R(S3));
    set_reg(c, A3, 0);
    set_reg(c, V0, 0x20);
    store_word(c, R(SP) + 0x10, 0);
    store_word(c, R(SP) + 0x14, 0);
    MEM_W32(R(SP) + 0x18, R(V0));
    guest_call(c, 0x8004e2a0, 0x8004f5e4);
    guest_branch(c, true);
    goto L_8004F610;
L_8004F5EC:;
    set_reg(c, A0, R(S3));
    load_word(c, A2, R(SP) + 0x68);
    R(A1) = R(S0);
    guest_call(c, 0x8004f054, 0x8004f5fc);
    guest_branch(c, true);
    goto L_8004F610;
L_8004F604:;
    R(V0) = 0x2;
    if (guest_branch(c, R(S7) != 0))
        goto L_8004F610;
    store_byte(c, R(S3) + 0x38a, R(V0));
L_8004F610:;
    load_word(c, RA, R(SP) + 0xac);
    load_word(c, FP, R(SP) + 0xa8);
    load_word(c, S7, R(SP) + 0xa4);
    load_word(c, S6, R(SP) + 0xa0);
    load_word(c, S5, R(SP) + 0x9c);
    load_word(c, S4, R(SP) + 0x98);
    load_word(c, S3, R(SP) + 0x94);
    load_word(c, S2, R(SP) + 0x90);
    load_word(c, S1, R(SP) + 0x8c);
    load_word(c, S0, R(SP) + 0x88);
    set_reg(c, SP, R(SP) + 0xb0);
    guest_return(c);
    return true;
}

bool nc_psx2_8004F644(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(A1));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A2));
    set_reg(c, V0, 0x4);
    store_word(c, R(SP) + 0x20, R(RA));
    MEM_W32(R(SP) + 0x18, R(S2));
    if (guest_branch(c, R(S1) != R(V0)))
        goto L_8004F684;
    set_reg(c, V0, 0x2);
    store_word(c, R(S0), 0);
    store_word(c, R(GP) + 0x318, R(V0));
    guest_branch(c, true);
    goto L_8004F7B8;
L_8004F684:;
    set_reg(c, V0, 0x8);
    {
        const bool taken = R(S1) != R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004F698;
    }
    store_word(c, R(GP) + 0x318, R(S1));
    store_word(c, R(S0), R(S3));
L_8004F698:;
    if (guest_branch(c, R(S1) != R(V0)))
        goto L_8004F708;
    load_word(c, V1, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004F700;
    if (guest_branch(c, R(S3) == 0))
        goto L_8004F700;
    load_word(c, V0, R(GP) + 0x318);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(S1)))
        goto L_8004F700;
    load_word(c, V0, R(V1) + 0x2c8);
    set_reg(c, V1, 0x12080000);
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = R(S3);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F700;
    R(A1) = R(S0);
    guest_call(c, 0x8004ce18, 0x8004f6e4);
    set_reg(c, S2, R(V0));
    load_word(c, A0, R(S0));
    R(A1) = R(S0);
    guest_call(c, 0x8004ce18, 0x8004f6f4);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8004F70C;
    }
L_8004F700:;
    store_word(c, R(GP) + 0x318, R(S1));
    store_word(c, R(S0), R(S3));
L_8004F708:;
    set_reg(c, V0, 0x2);
L_8004F70C:;
    if (guest_branch(c, R(S1) != R(V0)))
        goto L_8004F7B8;
    load_word(c, A0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8004F7B0;
    R(V0) = 0x1;
    if (guest_branch(c, R(S3) == 0))
        goto L_8004F7B0;
    load_word(c, V1, R(GP) + 0x318);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004F7B0;
    R(V1) = 0x12080000;
    if (guest_branch(c, R(S3) != R(A0)))
        goto L_8004F750;
    store_word(c, R(GP) + 0x318, R(S1));
    guest_branch(c, true);
    goto L_8004F7B8;
L_8004F750:;
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F788;
    load_word(c, V0, R(A0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F7B8;
    store_word(c, R(S0), 0);
    store_word(c, R(GP) + 0x318, R(S1));
    guest_branch(c, true);
    goto L_8004F7B8;
L_8004F788:;
    set_reg(c, A0, R(S3));
    R(A1) = R(S0);
    guest_call(c, 0x8004ce18, 0x8004f794);
    set_reg(c, S2, R(V0));
    load_word(c, A0, R(S0));
    R(A1) = R(S0);
    guest_call(c, 0x8004ce18, 0x8004f7a4);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F7B8;
L_8004F7B0:;
    store_word(c, R(GP) + 0x318, R(S1));
    store_word(c, R(S0), R(S3));
L_8004F7B8:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8004F7D8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x3000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(S0) = R(A0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F814;
    set_reg(c, A1, 0);
    R(A2) = 0x4;
    guest_call(c, 0x8004f644, 0x8004f80c);
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8004F864;
L_8004F814:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(SP) + 0x10);
    R(A2) = 0x1;
    guest_call(c, 0x8004ce7c, 0x8004f824);
    set_reg(c, S1, R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(S1) == 0))
        goto L_8004F854;
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7c2a);
    load_word(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A1) = R(S1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F858;
    set_reg(c, S1, 0);
    set_reg(c, A0, R(S0));
L_8004F854:;
    set_reg(c, A1, 0);
L_8004F858:;
    R(A2) = 0x2;
    guest_call(c, 0x8004f644, 0x8004f860);
    set_reg(c, V0, R(S1));
L_8004F864:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8004F87C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    set_reg(c, V0, 0x1);
    MEM_W32(R(SP) + 0x18, R(RA));
    if (guest_branch(c, R(S1) != R(V0)))
        goto L_8004F8B4;
    load_byte(c, V0, R(S0) + 0x39b);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(S1)))
        goto L_8004F960;
    guest_branch(c, true);
    goto L_8004F944;
L_8004F8B4:;
    set_reg(c, V0, 0x9);
    {
        const bool taken = R(S1) != R(V0);
        R(V0) = R(S1) - 0x3;
        if (guest_branch(c, taken))
            goto L_8004F90C;
    }
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0xff);
    {
        const bool taken = R(V0) == R(S1);
        R(V0) = R(V1) - 0x15;
        if (guest_branch(c, taken))
            goto L_8004F960;
    }
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F944;
    load_word(c, V1, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x8000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xffffffe7;
        if (guest_branch(c, taken))
            goto L_8004F960;
    }
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(S0) + 0x330, R(V0));
    store_byte(c, R(S0) + 0x38a, 0);
    store_byte(c, R(S0) + 0x38e, 0);
    MEM_W8(R(S0) + 0x39b, (u8)R(S1));
    guest_branch(c, true);
    goto L_8004F960;
L_8004F90C:;
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) - 0x15;
        if (guest_branch(c, taken))
            goto L_8004F944;
    }
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004F960;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004F960;
    R(A0) = R(S0);
    guest_call(c, 0x8004f7d8, 0x8004f940);
    store_word(c, R(S0) + 0x8, R(V0));
L_8004F944:;
    load_word(c, V0, R(S0) + 0x330);
    set_reg(c, V1, 0xffffffe7);
    store_byte(c, R(S0) + 0x38a, 0);
    store_byte(c, R(S0) + 0x38e, 0);
    store_byte(c, R(S0) + 0x39b, R(S1));
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x330, R(V0));
L_8004F960:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8004F9C4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x18, R(RA));
    R(S1) = R(A1);
    guest_call(c, 0x8004457c, 0x8004f9e0);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) + 0x1;
        if (guest_branch(c, taken))
            goto L_8004F9F0;
    }
    MEM_W8(R(S0) + 0x38a, (u8)R(S1));
    guest_branch(c, true);
    goto L_8004F9F4;
L_8004F9F0:;
    store_byte(c, R(S0) + 0x38a, R(V0));
L_8004F9F4:;
    set_reg(c, A0, R(S0));
    set_reg(c, V0, 0x7f);
    store_byte(c, R(A0) + 0x38e, R(V0));
    load_word(c, V0, R(A0) + 0x330);
    set_reg(c, V1, 0xffffffe7);
    store_byte(c, R(A0) + 0x39b, 0);
    store_byte(c, R(A0) + 0x39c, 0);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(A0) + 0x330, R(V0));
    guest_call(c, 0x8004f7d8, 0x8004fa1c);
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8004FA34(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_word(c, V0, R(A0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x7f;
        if (guest_branch(c, taken))
            goto L_8004FA84;
    }
    store_byte(c, R(A0) + 0x38e, R(V0));
    load_word(c, V0, R(A0) + 0x330);
    set_reg(c, V1, 0xffffffe7);
    store_byte(c, R(A0) + 0x39b, 0);
    store_byte(c, R(A0) + 0x39c, 0);
    store_byte(c, R(A0) + 0x38a, R(A1));
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A0) + 0x330, R(V0));
    set_reg(c, V0, 0x23);
    if (guest_branch(c, R(A1) == R(V0)))
        goto L_8004FA84;
    guest_call(c, 0x8004f7d8, 0x8004fa84);
L_8004FA84:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004FA94(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x14, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x30);
    R(S0) = R(A0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004FB18;
    set_reg(c, A0, 0x80000);
    load_word(c, V1, R(S0) + 0x2cc);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, R(V1) | 0x1000);
    store_word(c, R(S0) + 0x2cc, R(V1));
    load_byte(c, V1, R(S0) + 0x398);
    set_reg(c, V0, R(V0) | R(A0));
    store_word(c, R(S0) + 0x2c8, R(V0));
    set_reg(c, V0, 0xa);
    R(A0) = R(S0);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8004FB18;
    load_word(c, V0, R(S0) + 0x330);
    set_reg(c, V1, 0xffffffe7);
    store_byte(c, R(S0) + 0x38a, 0);
    store_byte(c, R(S0) + 0x38e, 0);
    store_byte(c, R(S0) + 0x39b, 0);
    store_byte(c, R(S0) + 0x39c, 0);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x330, R(V0));
    guest_call(c, 0x80039d68, 0x8004fb08);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0xa);
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x8004fb18);
L_8004FB18:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004FB2C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, A1, 0xe7ff0000);
    set_reg(c, A1, R(A1) | 0xffff);
    set_reg(c, A3, 0xfff70000);
    set_reg(c, A3, R(A3) | 0xffff);
    set_reg(c, A2, 0xffef0000);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, T1, 0xff5f0000);
    set_reg(c, T1, R(T1) | 0xffff);
    set_reg(c, T0, 0xffbf0000);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, T0, R(T0) | 0xffff);
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0xffffdfff);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0xfffff7ff);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V1, 0x64);
    store_word(c, R(A0), R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, A0, 0xffffefff);
    store_half(c, R(S0) + 0x372, 0);
    store_half(c, R(S0) + 0x2a8, 0);
    store_half(c, R(S0) + 0x2a6, 0);
    store_half(c, R(S0) + 0x2a4, 0);
    store_half(c, R(S0) + 0x2a0, 0);
    store_half(c, R(S0) + 0x29e, 0);
    store_half(c, R(S0) + 0x29c, 0);
    store_byte(c, R(S0) + 0x38a, 0);
    store_byte(c, R(S0) + 0x38e, 0);
    store_byte(c, R(S0) + 0x39b, 0);
    store_byte(c, R(S0) + 0x39c, 0);
    store_byte(c, R(S0) + 0x39a, 0);
    store_byte(c, R(S0) + 0x399, 0);
    store_half(c, R(S0) + 0x362, R(V1));
    store_word(c, R(S0) + 0x264, 0);
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V0, R(V0) & R(A2));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_word(c, V0, R(S0) + 0x2cc);
    load_word(c, V1, R(S0) + 0x2c8);
    set_reg(c, V0, R(V0) & R(A0));
    set_reg(c, V1, R(V1) & R(T1));
    set_reg(c, A0, R(V1) & R(T0));
    store_word(c, R(S0) + 0x2cc, R(V0));
    set_reg(c, V0, 0xffffff3f);
    set_reg(c, V0, R(A0) & R(V0));
    set_reg(c, V1, 0xfffffeff);
    set_reg(c, A1, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2c8, R(A1));
    if (guest_branch(c, R(A1) == 0))
        goto L_8004FC34;
    set_reg(c, V0, R(A0) & 0x200);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfffffcdf;
        if (guest_branch(c, taken))
            goto L_8004FC34;
    }
    set_reg(c, A0, 0xfffb0000);
    load_word(c, V1, R(S0) + 0x4);
    set_reg(c, V0, R(A1) & R(V0));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_word(c, V0, R(V1) + 0x2d0);
    set_reg(c, A0, R(A0) | 0xffff);
    set_reg(c, V0, R(V0) & R(A0));
    store_word(c, R(V1) + 0x2d0, R(V0));
L_8004FC34:;
    set_reg(c, V0, 0xefff0000);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    load_word(c, V1, R(S0) + 0x2cc);
    set_reg(c, A2, 0);
    set_reg(c, V1, R(V1) & R(V0));
    set_reg(c, V0, 0x20000);
    set_reg(c, V1, R(V1) | R(V0));
    MEM_W32(R(S0) + 0x2cc, R(V1));
    guest_call(c, 0x80043cbc, 0x8004fc60);
    set_reg(c, A0, R(S0));
    R(A1) = 0x1000;
    guest_call(c, 0x80050294, 0x8004fc6c);
    R(A0) = R(S0);
    guest_call(c, 0x800362e4, 0x8004fc74);
    set_reg(c, A0, 0);
    R(A1) = 0xffffffff;
    guest_call(c, 0x80052b80, 0x8004fc80);
    set_reg(c, V1, 0);
    set_reg(c, A0, R(S0));
L_8004FC88:;
    load_half(c, V0, R(A0) + 0x10c);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, V0, R(V0) & 0x7fff);
    store_half(c, R(A0) + 0x10c, R(V0));
    set_reg(c, V0, (s32)R(V1) < 48);
    R(A0) = R(A0) + 0x2;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004FC88;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004FE88(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3ffa);
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x18, R(RA));
    MEM_W32(R(SP) + 0x14, R(S1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050024;
    load_word(c, A0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x100000;
        if (guest_branch(c, taken))
            goto L_8004FEF4;
    }
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x11;
        if (guest_branch(c, taken))
            goto L_8004FEF4;
    }
    load_byte(c, V1, R(S0) + 0x398);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004FEF4;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x80000;
        if (guest_branch(c, taken))
            goto L_8004FEF4;
    }
    set_reg(c, V0, R(A0) | R(V0));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_8004FEF4:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, A1, 0x80000);
    set_reg(c, V0, R(V0) & R(A1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004FF0C;
    store_half(c, R(S0) + 0x35a, 0);
L_8004FF0C:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, S1, 0x200000);
    set_reg(c, V0, R(V0) & R(S1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004FF28;
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffc, 0);
L_8004FF28:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x400000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004FF44;
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffc, 0);
L_8004FF44:;
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8005027C;
    }
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3ffc);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8005027C;
    }
    set_reg(c, V0, R(V1) & 0x30);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004FFAC;
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffa, 0);
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8005027C;
    }
    guest_call(c, 0x80062cb0, 0x8004ffa4);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8005027C;
L_8004FFAC:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8005027C;
    }
    guest_call(c, 0x80052ee8, 0x8004ffc8);
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) - 0x4008);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x8);
    set_reg(c, V0, R(V0) & 0xffef);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4008, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800500D8;
    load_word(c, V1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, A0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x2000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) & 0x1800;
        if (guest_branch(c, taken))
            goto L_8005002C;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004fcb8, 0x8005001c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800500D8;
L_80050024:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8005027C;
L_8005002C:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8005027C;
    }
    load_word(c, V0, R(V1) + 0x4);
    set_reg(c, V1, 0x10000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & 0x10;
        if (guest_branch(c, taken))
            goto L_80050070;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & 0x20;
        if (guest_branch(c, taken))
            goto L_80050070;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80050070;
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) - 0x3ffa);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffa, R(V0));
L_80050070:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3ffa);
    guest_nop(c);
    R(A1) = 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_800500AC;
    set_reg(c, A0, 0x80090000);
    set_reg(c, A0, R(A0) - 0x7c04);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, A2, 0x5);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0x10d0, R(A2));
    R(V1) = R(V1) | 0x1000;
    guest_branch(c, true);
    goto L_800500D0;
L_800500AC:;
    set_reg(c, A0, 0x80090000);
    set_reg(c, A0, R(A0) - 0x7c10);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, A2, 0x4);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0x10d0, R(A2));
    set_reg(c, V1, R(V1) | 0x800);
L_800500D0:;
    MEM_W32(R(V0), R(V1));
    guest_call(c, 0x80063058, 0x800500d8);
L_800500D8:;
    load_word(c, V1, R(S0) + 0x2c8);
    set_reg(c, V0, 0x100000);
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8005010C;
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x400000;
        if (guest_branch(c, taken))
            goto L_8005010C;
    }
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_8005026C;
    }
L_8005010C:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x2000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x1800;
        if (guest_branch(c, taken))
            goto L_80050188;
    }
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x100;
        if (guest_branch(c, taken))
            goto L_80050154;
    }
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3fee, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ff0, R(V0));
    guest_call(c, 0x800562a0, 0x80050154);
L_80050154:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x400000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050178;
    R(A0) = R(S0);
    guest_call(c, 0x8004fcb8, 0x80050170);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8005027C;
    }
L_80050178:;
    R(A0) = R(S0);
    guest_call(c, 0x8004fb2c, 0x80050180);
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8005027C;
L_80050188:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8005027C;
    }
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    if (guest_branch(c, R(V0) == 0))
        goto L_800501AC;
    R(A0) = R(S0);
    guest_call(c, 0x8004fa94, 0x800501ac);
L_800501AC:;
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0x4);
    set_reg(c, V1, 0x10000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800501FC;
    load_word(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x10);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x20;
        if (guest_branch(c, taken))
            goto L_800501FC;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_800501FC;
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3ffa);
    load_half(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(V1), R(V0));
L_800501FC:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3ffa);
    guest_nop(c);
    R(A1) = 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050238;
    set_reg(c, A0, 0x80090000);
    set_reg(c, A0, R(A0) - 0x7c04);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, A2, 0x5);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0x10d0, R(A2));
    R(V1) = R(V1) | 0x1000;
    guest_branch(c, true);
    goto L_8005025C;
L_80050238:;
    set_reg(c, A0, 0x80090000);
    set_reg(c, A0, R(A0) - 0x7c10);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, A2, 0x4);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0x10d0, R(A2));
    set_reg(c, V1, R(V1) | 0x800);
L_8005025C:;
    MEM_W32(R(V0), R(V1));
    guest_call(c, 0x80063058, 0x80050264);
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8005027C;
L_8005026C:;
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8005027C;
    }
    set_reg(c, V0, 0);
L_8005027C:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80050294(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, A2, R(A0));
    store_word(c, R(SP) + 0x18, R(RA));
    load_byte(c, V0, R(A2) + 0x388);
    load_word(c, V1, R(A2) + 0x2cc);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V1, R(V1) & 0x400);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, A3, R(AT) + 0x4a80);
    R(T2) = 0x80800000;
    if (guest_branch(c, R(V1) == 0))
        goto L_800502C8;
    set_reg(c, A3, (u32)((s32)R(A3) >> 1));
L_800502C8:;
    set_reg(c, T2, R(T2) | 0x8081);
    set_reg(c, V1, R(A3) << 12);
    nc_mult(c, R(V1), R(T2));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, A0, R(A2) + 0x35a);
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 7));
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T0, R(V0) - R(V1));
    R(T1) = R(A0);
    if (guest_branch(c, R(A0) != R(T0)))
        goto L_800502FC;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80050388;
L_800502FC:;
    nc_mult(c, R(A3), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(V1), R(T2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 7));
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(T1) + R(V0));
    store_half(c, R(A2) + 0x35a, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(T0) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050344;
    store_half(c, R(A2) + 0x35a, R(T0));
L_80050344:;
    load_word(c, V0, R(A2) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80050388;
    }
    load_half(c, V0, R(A2) + 0x35a);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffc, R(V0));
    load_byte(c, V0, R(A2) + 0x398);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x9);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80050388;
    }
    R(A0) = R(A2);
    guest_call(c, 0x80039964, 0x80050384);
    set_reg(c, V0, 0);
L_80050388:;
    load_word(c, RA, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80050398(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x1780000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800505A0;
    guest_call(c, 0x8004d4a4, 0x800503c4);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x17;
        if (guest_branch(c, taken))
            goto L_800505A0;
    }
    load_byte(c, A0, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, V1, R(A0) & 0xff);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0xf;
        if (guest_branch(c, taken))
            goto L_800505A0;
    }
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x280000;
    if (guest_branch(c, R(V0) != 0))
        goto L_800505A0;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800505A0;
    load_byte(c, V0, R(S0) + 0x38a);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) != 0))
        goto L_800505A0;
    R(A0) = R(S0);
    guest_call(c, 0x8004d27c, 0x80050420);
    if (guest_branch(c, R(V0) == 0))
        goto L_80050434;
    load_word(c, A1, R(S0));
    R(A0) = R(S0);
    guest_call(c, 0x800505b4, 0x80050434);
L_80050434:;
    load_byte(c, V1, R(S0) + 0x38a);
    set_reg(c, V0, 0x3);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80050458;
    R(A0) = R(S0);
    guest_call(c, 0x8004f7d8, 0x8005044c);
    load_word(c, A1, R(S0));
    R(A0) = R(S0);
    guest_call(c, 0x800505b4, 0x80050458);
L_80050458:;
    load_word(c, A1, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_800504BC;
    R(A0) = R(S0);
    guest_call(c, 0x8004ce18, 0x80050470);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7c2a);
    guest_nop(c);
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = 0x2;
    if (guest_branch(c, R(V1) == 0))
        goto L_80050490;
    store_word(c, R(S0), 0);
    store_word(c, R(GP) + 0x318, R(V0));
L_80050490:;
    load_word(c, V0, R(S0));
    guest_nop(c);
    R(V1) = 0x12000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800504BC;
    load_word(c, V0, R(V0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_800504BC;
    }
    store_word(c, R(S0), 0);
    store_word(c, R(GP) + 0x318, R(V0));
L_800504BC:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x800000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_800505A0;
    }
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x2000000;
        if (guest_branch(c, taken))
            goto L_800505A0;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_800505A0;
    load_word(c, A0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_80050510;
    guest_call(c, 0x8004d27c, 0x80050508);
    if (guest_branch(c, R(V0) != 0))
        goto L_800505A0;
L_80050510:;
    load_byte(c, V0, R(S0) + 0x38a);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x5);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_80050534;
    load_word(c, A1, R(S0));
    R(A0) = R(S0);
    guest_call(c, 0x800505b4, 0x80050534);
L_80050534:;
    load_byte(c, V0, R(S0) + 0x38a);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x7);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_80050558;
    load_word(c, A1, R(S0));
    R(A0) = R(S0);
    guest_call(c, 0x800505b4, 0x80050558);
L_80050558:;
    load_byte(c, V0, R(S0) + 0x38a);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_8005057C;
    load_word(c, A1, R(S0));
    R(A0) = R(S0);
    guest_call(c, 0x800505b4, 0x8005057c);
L_8005057C:;
    load_byte(c, V0, R(S0) + 0x38a);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x10);
    set_reg(c, V0, R(V0) < 0x10);
    if (guest_branch(c, R(V0) == 0))
        goto L_800505A0;
    load_word(c, A1, R(S0));
    R(A0) = R(S0);
    guest_call(c, 0x800505b4, 0x800505a0);
L_800505A0:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80050ECC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_signed_half(c, V0, R(A0) + 0x2a);
    load_half(c, V1, R(A0) + 0x28);
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, V1, R(V1) << 16);
    store_half(c, R(A0) + 0x2a, R(V0));
    load_half(c, V0, R(A0) + 0x2c);
    set_reg(c, V1, (u32)((s32)R(V1) >> 17));
    store_half(c, R(A0) + 0x28, R(V1));
    load_signed_half(c, V1, R(A0) + 0x2a);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    MEM_W16(R(A0) + 0x2c, (u16)R(V0));
    if (guest_branch(c, R(V1) != 0))
        goto L_80050F1C;
    load_byte(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2);
    store_byte(c, R(A0), R(V0));
L_80050F1C:;
    load_word(c, V0, R(A0) + 0x1c);
    load_signed_half(c, V1, R(A0) + 0x2a);
    set_reg(c, V0, R(V0) + 0x3e8);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V1, -R(V0));
    set_reg(c, V1, R(V1) - 0x10);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80050F54;
    load_byte(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2);
    store_byte(c, R(A0), R(V0));
L_80050F54:;
    if (guest_branch(c, R(V1) != R(A1)))
        goto L_80050F6C;
    load_byte(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2);
    store_byte(c, R(A0), R(V0));
L_80050F6C:;
    load_byte(c, V0, R(A0) + 0x1);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, R(V0) & 0x1);
    MEM_W8(R(A0) + 0x1, (u8)R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050FD0;
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, A1, 0x2fff);
    nc_div(c, R(A1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V0) != 0))
        goto L_80050FA0;
    nc_break(c, 0x80050f9c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80050FA0:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(V0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80050FB8;
    }
    if (guest_branch(c, R(A1) != R(AT)))
        goto L_80050FB8;
    nc_break(c, 0x80050fb4, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80050FB8:;
    set_reg(c, A1, c->lo);
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c52);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80050fd0);
L_80050FD0:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80050FE0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, A1, -R(A1));
    store_word(c, R(SP) + 0x18, R(RA));
    load_word(c, V0, R(A0) + 0x18);
    set_reg(c, V1, 0x5c);
    store_half(c, R(SP) + 0x12, R(A1));
    set_reg(c, A1, 0x800d0000);
    load_signed_half(c, A1, R(A1) + 0x7c56);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, -R(V0));
    store_half(c, R(SP) + 0x10, R(V0));
    load_word(c, V0, R(A0) + 0x20);
    set_reg(c, A0, R(SP) + 0x10);
    store_half(c, R(SP) + 0x16, R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    MEM_W16(R(SP) + 0x14, (u16)R(V0));
    guest_call(c, 0x800349c4, 0x80051024);
    load_word(c, RA, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_800513B4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(A0) + 0x2c0);
    guest_nop(c);
    R(SP) = R(SP) - 0x10;
    if (guest_branch(c, R(V0) == 0))
        goto L_800513E8;
    load_word(c, V1, R(A0) + 0x2bc);
    guest_nop(c);
    R(T2) = R(V0);
    if (guest_branch(c, R(V1) == 0))
        goto L_800513E8;
    set_reg(c, V0, 0x4000);
    R(T6) = 0x20;
    if (guest_branch(c, R(A1) != R(V0)))
        goto L_8005142C;
    R(T2) = R(V1);
    guest_branch(c, true);
    goto L_8005142C;
L_800513E8:;
    set_reg(c, V0, 0x4000);
    R(T6) = 0;
    if (guest_branch(c, R(A1) != R(V0)))
        goto L_80051414;
    load_byte(c, V0, R(A0) + 0x388);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, T2, R(AT) - 0xfac);
    R(T4) = 0;
    guest_branch(c, true);
    goto L_80051430;
L_80051414:;
    load_byte(c, V0, R(A0) + 0x388);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, T2, R(AT) - 0xf14);
L_8005142C:;
    set_reg(c, T4, 0);
L_80051430:;
    set_reg(c, T5, R(T6) & 0xff);
    set_reg(c, T3, R(A0));
L_80051438:;
    load_word(c, A3, R(A0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(A3) == 0))
        goto L_80051548;
    load_signed_half(c, V1, R(T3) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & R(A2);
        if (guest_branch(c, taken))
            goto L_80051548;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x4000;
        if (guest_branch(c, taken))
            goto L_80051548;
    }
    load_word(c, T0, R(A3) + 0x38);
    guest_nop(c);
    load_byte(c, V1, R(T0) + 0x5);
    {
        const bool taken = R(A1) != R(V0);
        R(V0) = R(V1) & 0x20;
        if (guest_branch(c, taken))
            goto L_80051494;
    }
    {
        const bool taken = R(V0) != R(T5);
        R(V0) = R(V1) | 0x8;
        if (guest_branch(c, taken))
            goto L_800514A8;
    }
    set_reg(c, V0, R(V1) & 0x8);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | 0x8;
        if (guest_branch(c, taken))
            goto L_80051548;
    }
    MEM_W8(R(T0) + 0x5, (u8)R(V0));
    guest_branch(c, true);
    goto L_800514AC;
L_80051494:;
    {
        const bool taken = R(V0) != R(T5);
        R(V0) = R(V1) & 0xf7;
        if (guest_branch(c, taken))
            goto L_800514A8;
    }
    set_reg(c, V0, R(V1) & 0x8);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0xf7;
        if (guest_branch(c, taken))
            goto L_80051548;
    }
L_800514A8:;
    store_byte(c, R(T0) + 0x5, R(V0));
L_800514AC:;
    load_byte(c, V0, R(T0) + 0x5);
    load_word(c, V1, R(T0) + 0x18);
    set_reg(c, V0, R(V0) & 0xdf);
    set_reg(c, V0, R(V0) | R(T6));
    store_byte(c, R(T0) + 0x5, R(V0));
    load_byte(c, V0, R(T0) + 0x1);
    load_word(c, T1, R(T0) + 0x20);
    R(A3) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80051504;
    set_reg(c, V1, R(V1) + 0x6);
L_800514D4:;
    load_half(c, V0, R(V1) + 0xe);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0));
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(V1), R(V0));
    load_byte(c, V0, R(T0) + 0x1);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
    R(V1) = R(V1) + 0x18;
    if (guest_branch(c, R(V0) != 0))
        goto L_800514D4;
L_80051504:;
    load_byte(c, V0, R(T0) + 0x3);
    guest_nop(c);
    R(A3) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80051548;
    set_reg(c, V1, R(T1) + 0x6);
L_80051518:;
    load_half(c, V0, R(V1) + 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0));
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(V1), R(V0));
    load_byte(c, V0, R(T0) + 0x3);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
    R(V1) = R(V1) + 0x1c;
    if (guest_branch(c, R(V0) != 0))
        goto L_80051518;
L_80051548:;
    set_reg(c, T3, R(T3) + 0x2);
    set_reg(c, T4, R(T4) + 0x1);
    set_reg(c, V0, (s32)R(T4) < 48);
    R(A0) = R(A0) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_80051438;
    set_reg(c, SP, R(SP) + 0x10);
    guest_return(c);
    return true;
}

bool nc_psx2_80051568(CPUState *c) {
    if (c->budget <= 1)
        return false;
    R(SP) = R(SP) - 0x10;
    if (guest_branch(c, R(A1) == 0))
        goto L_8005158C;
    load_word(c, V1, R(A0) + 0x2cc);
    set_reg(c, A2, 0x10000);
    set_reg(c, V0, R(V1) & R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | R(A2);
        if (guest_branch(c, taken))
            goto L_80051620;
    }
    MEM_W32(R(A0) + 0x2cc, R(V0));
    guest_branch(c, true);
    goto L_800515AC;
L_8005158C:;
    load_word(c, V1, R(A0) + 0x2cc);
    set_reg(c, V0, 0x10000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfffe0000;
        if (guest_branch(c, taken))
            goto L_80051620;
    }
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(A0) + 0x2cc, R(V0));
L_800515AC:;
    load_byte(c, A2, R(A0) + 0x38d);
    guest_nop(c);
    if (guest_branch(c, R(A2) == 0))
        goto L_80051620;
    load_word(c, V0, R(A0) + 0x2b4);
    if (guest_branch(c, R(A1) == 0))
        goto L_800515F8;
    R(V1) = 0;
    if (guest_branch(c, R(A2) == 0))
        goto L_80051620;
    set_reg(c, A0, R(V0) + 0x3);
L_800515D4:;
    load_byte(c, V0, R(A0));
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, V0, R(V0) | 0x2);
    store_byte(c, R(A0), R(V0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(A2));
    R(A0) = R(A0) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_800515D4;
    guest_branch(c, true);
    goto L_80051620;
L_800515F8:;
    R(V1) = 0;
    if (guest_branch(c, R(A2) == 0))
        goto L_80051620;
    set_reg(c, A0, R(V0) + 0x3);
L_80051604:;
    load_byte(c, V0, R(A0));
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, V0, R(V0) & 0xfd);
    store_byte(c, R(A0), R(V0));
    set_reg(c, V0, (s32)R(V1) < (s32)R(A2));
    R(A0) = R(A0) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80051604;
L_80051620:;
    set_reg(c, SP, R(SP) + 0x10);
    guest_return(c);
    return true;
}

bool nc_psx2_800517DC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    set_reg(c, T2, R(A0));
    set_reg(c, A1, R(A1) & 0xff);
    set_reg(c, V0, R(A1) << 2);
    set_reg(c, V0, R(V0) + R(T2));
    load_word(c, T0, R(V0) + 0x4c);
    load_half(c, V0, R(T2) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(A2));
    R(T4) = R(A2);
    if (guest_branch(c, R(V0) != 0))
        goto L_800519C0;
    set_reg(c, A0, 0);
    store_word(c, R(SP), R(T0));
    load_word(c, T0, R(T0));
    R(T1) = 0x1;
    guest_branch(c, true);
    goto L_80051834;
L_8005181C:;
    R(V0) = R(T1) << 2;
    if (guest_branch(c, R(T0) == 0))
        goto L_8005184C;
    set_reg(c, V0, R(V0) + R(SP));
    store_word(c, R(V0), R(T0));
    load_word(c, T0, R(T0));
    set_reg(c, T1, R(T1) + 0x1);
L_80051834:;
    R(V0) = R(A0) << 2;
    if (guest_branch(c, R(T0) == 0))
        goto L_80051850;
    load_byte(c, V0, R(T0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8005181C;
L_8005184C:;
    set_reg(c, V0, R(A0) << 2);
L_80051850:;
    set_reg(c, V0, R(V0) + R(SP));
    load_word(c, T0, R(V0));
    guest_nop(c);
    load_byte(c, V0, R(T0) + 0x4c);
    guest_nop(c);
    set_reg(c, A1, R(V0) - 0x1);
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, A2, R(V0) + 0x10c);
    set_reg(c, V0, R(T4) << 16);
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(A2) & R(V1));
    R(A0) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_800518CC;
    set_reg(c, T3, R(V1));
    set_reg(c, V0, R(A0) << 2);
    set_reg(c, V1, R(V0) + R(SP));
L_80051894:;
    if (guest_branch(c, R(T1) == R(A0)))
        goto L_800518CC;
    load_word(c, T0, R(V1));
    guest_nop(c);
    load_byte(c, V0, R(T0) + 0x4c);
    set_reg(c, V1, R(V1) + 0x4);
    set_reg(c, A1, R(V0) - 0x1);
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, A2, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(A2) & R(T3));
    R(A0) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80051894;
L_800518CC:;
    if (guest_branch(c, R(T0) == 0))
        goto L_80051A4C;
    load_word(c, A2, R(T0) + 0xc);
    guest_nop(c);
    R(V0) = R(A3) << 16;
    if (guest_branch(c, R(A2) == 0))
        goto L_80051924;
    set_reg(c, A0, (u32)((s32)R(V0) >> 16));
L_800518E8:;
    load_byte(c, V0, R(A2) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T1, R(V0) + R(T2));
    load_signed_half(c, V0, R(T1) + 0x10c);
    guest_nop(c);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, R(V0) & R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80051990;
    load_word(c, A2, R(A2) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(A2) != 0))
        goto L_800518E8;
L_80051924:;
    load_word(c, A2, R(T0) + 0x8);
    guest_nop(c);
    R(V0) = R(A3) << 16;
    if (guest_branch(c, R(A2) == 0))
        goto L_80051974;
    set_reg(c, A0, (u32)((s32)R(V0) >> 16));
L_80051938:;
    load_byte(c, V0, R(A2) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A3, R(V0) + R(T2));
    load_signed_half(c, V0, R(A3) + 0x10c);
    guest_nop(c);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, R(V0) & R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_800519A0;
    load_word(c, A2, R(A2) + 0x8);
    guest_nop(c);
    if (guest_branch(c, R(A2) != 0))
        goto L_80051938;
L_80051974:;
    set_reg(c, A0, R(A1) << 1);
    set_reg(c, A0, R(A0) + R(T2));
    load_half(c, V1, R(A0) + 0x10c);
    set_reg(c, V0, R(T0));
    set_reg(c, V1, R(V1) | R(T4));
    MEM_W16(R(A0) + 0x10c, (u16)R(V1));
    guest_branch(c, true);
    goto L_80051A4C;
L_80051990:;
    set_reg(c, V0, R(V1) | R(T4));
    store_half(c, R(T1) + 0x10c, R(V0));
    R(V0) = R(A2);
    guest_branch(c, true);
    goto L_80051A4C;
L_800519A0:;
    set_reg(c, V0, R(V1) | R(T4));
    store_half(c, R(A3) + 0x10c, R(V0));
    R(V0) = R(A2);
    guest_branch(c, true);
    goto L_80051A4C;
L_800519B0:;
    set_reg(c, V0, R(V1) | R(T4));
    store_half(c, R(A1) + 0x10c, R(V0));
    R(V0) = R(T0);
    guest_branch(c, true);
    goto L_80051A4C;
L_800519C0:;
    load_word(c, T0, R(T2) + 0x4c);
    set_reg(c, T1, 0);
    set_reg(c, A3, R(SP));
    set_reg(c, V0, R(A2) << 16);
    R(T3) = (u32)((s32)R(V0) >> 16);
    guest_branch(c, true);
    goto L_800519E4;
L_800519D8:;
    set_reg(c, A3, R(A3) - 0x4);
    set_reg(c, T1, R(T1) - 0x1);
    load_word(c, T0, R(A3));
L_800519E4:;
    set_reg(c, V0, R(T1) << 2);
    set_reg(c, A0, R(V0) + R(SP));
L_800519EC:;
    load_byte(c, V0, R(T0) + 0x4c);
    guest_nop(c);
    set_reg(c, A1, R(V0) - 0x1);
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, A1, R(V0) + R(T2));
    load_signed_half(c, A2, R(A1) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(A2) & R(T3));
    R(V1) = R(A2);
    if (guest_branch(c, R(V0) == 0))
        goto L_800519B0;
    load_word(c, V0, R(T0) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80051A34;
    store_word(c, R(A0), R(V0));
    set_reg(c, A0, R(A0) + 0x4);
    set_reg(c, A3, R(A3) + 0x4);
    set_reg(c, T1, R(T1) + 0x1);
L_80051A34:;
    load_word(c, T0, R(T0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(T0) != 0))
        goto L_800519EC;
    R(V0) = 0;
    if (guest_branch(c, R(T1) != 0))
        goto L_800519D8;
L_80051A4C:;
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_80051ADC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    R(T0) = 0x100;
    if (guest_branch(c, R(A1) == 0))
        goto L_80051B50;
    set_reg(c, A1, 0);
    set_reg(c, V1, R(A0));
    set_reg(c, T1, 0);
L_80051AF0:;
    load_byte(c, V0, R(V1) + 0x16e);
    guest_nop(c);
    R(A3) = R(T1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80051B14;
    load_byte(c, V0, R(V1) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T1) + 0x16c;
        if (guest_branch(c, taken))
            goto L_80051B34;
    }
L_80051B14:;
    set_reg(c, V1, R(V1) + 0x30);
    set_reg(c, T1, R(A3) + 0x30);
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < 5);
    R(T0) = R(T0) << 1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80051AF0;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_80051B84;
L_80051B34:;
    store_word(c, R(A2), R(T0));
    R(V0) = R(A0) + R(V0);
    guest_branch(c, true);
    goto L_80051B84;
L_80051B40:;
    store_word(c, R(A2), R(T0));
    set_reg(c, V0, R(A3) + 0x16c);
    R(V0) = R(A0) + R(V0);
    guest_branch(c, true);
    goto L_80051B84;
L_80051B50:;
    set_reg(c, A1, 0);
    set_reg(c, V1, R(A0));
    set_reg(c, A3, 0);
L_80051B5C:;
    load_byte(c, V0, R(V1) + 0x16e);
    guest_nop(c);
    R(V1) = R(V1) + 0x30;
    if (guest_branch(c, R(V0) == 0))
        goto L_80051B40;
    set_reg(c, A3, R(A3) + 0x30);
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < 5);
    R(T0) = R(T0) << 1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80051B5C;
    set_reg(c, V0, 0);
L_80051B84:;
    guest_return(c);
    return true;
}

bool nc_psx2_80051B8C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A1, 0x800d0000);
    load_signed_half(c, A1, R(A1) - 0x400a);
    load_byte(c, V1, R(A0) + 0x388);
    R(A2) = 0;
    if (guest_branch(c, (s32)R(A1) < 0))
        goto L_80051BCC;
    set_reg(c, V0, R(V1) ^ 0x4);
    R(A2) = R(V0) < 0x1;
    if (guest_branch(c, (s32)R(A1) <= 0))
        goto L_80051BCC;
    set_reg(c, V0, 0x14);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x16;
        if (guest_branch(c, taken))
            goto L_80051BC8;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x9;
        if (guest_branch(c, taken))
            goto L_80051BC8;
    }
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80051BCC;
L_80051BC8:;
    set_reg(c, A2, 0x1);
L_80051BCC:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x400a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xf;
        if (guest_branch(c, taken))
            goto L_80051C00;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x11;
        if (guest_branch(c, taken))
            goto L_80051BFC;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x8;
        if (guest_branch(c, taken))
            goto L_80051BFC;
    }
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80051C00;
L_80051BFC:;
    set_reg(c, A2, 0x1);
L_80051C00:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x400a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 3);
    if (guest_branch(c, R(V0) != 0))
        goto L_80051C38;
    set_reg(c, V0, R(V1) - 0xb);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) != 0))
        goto L_80051C34;
    set_reg(c, V0, 0xa);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80051C38;
L_80051C34:;
    set_reg(c, A2, 0x1);
L_80051C38:;
    R(V0) = R(A2);
    guest_return(c);
    return true;
}

bool nc_psx2_80051C40(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x50);
    store_word(c, R(SP) + 0x30, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x44, R(S7));
    set_reg(c, S7, R(A1));
    store_word(c, R(SP) + 0x38, R(S4));
    set_reg(c, S4, R(A2));
    store_word(c, R(SP) + 0x48, R(FP));
    set_reg(c, FP, R(A3));
    store_word(c, R(SP) + 0x3c, R(S5));
    set_reg(c, V1, 0x21000000);
    store_word(c, R(SP) + 0x4c, R(RA));
    store_word(c, R(SP) + 0x40, R(S6));
    store_word(c, R(SP) + 0x34, R(S3));
    store_word(c, R(SP) + 0x2c, R(S1));
    store_word(c, R(SP) + 0x28, R(S0));
    load_word(c, V0, R(S2) + 0x2cc);
    set_reg(c, S6, 0x800d0000);
    load_word(c, S6, R(S6) - 0x163c);
    set_reg(c, V0, R(V0) & R(V1));
    R(S5) = 0;
    if (guest_branch(c, R(V0) != 0))
        goto L_80051D68;
    load_byte(c, A0, R(S2) + 0x388);
    set_reg(c, V0, 0x6);
    {
        const bool taken = R(A0) == R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80051F6C;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x800000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_80051CCC;
    }
    {
        const bool taken = R(A0) != R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80051F6C;
    }
L_80051CCC:;
    set_reg(c, V0, 0x1000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80051F6C;
    }
    set_reg(c, V0, 0x4000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x12;
        if (guest_branch(c, taken))
            goto L_80051D20;
    }
    {
        const bool taken = R(A0) != R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80051D20;
    }
    {
        const bool taken = R(S4) != R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80051F6C;
    }
    load_byte(c, V1, R(S2) + 0x39b);
    set_reg(c, V0, 0xe);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80051F6C;
    }
    load_word(c, V0, R(S2) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80051F6C;
    }
L_80051D20:;
    R(V1) = 0x8;
    if (guest_branch(c, R(S4) == 0))
        goto L_80051D68;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x38);
    {
        const bool taken = R(V0) != R(V1);
        R(V0) = R(S4) << 1;
        if (guest_branch(c, taken))
            goto L_80051D50;
    }
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(S4) == R(V0);
        R(V0) = R(S4) << 1;
        if (guest_branch(c, taken))
            goto L_80051D68;
    }
L_80051D50:;
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S4) << 2;
        if (guest_branch(c, taken))
            goto L_80051D70;
    }
L_80051D68:;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_80051F6C;
L_80051D70:;
    set_reg(c, V0, R(V0) + R(S2));
    load_word(c, S3, R(V0) + 0x4c);
    guest_nop(c);
    R(A0) = R(S2);
    if (guest_branch(c, R(S3) == 0))
        goto L_80051F68;
    set_reg(c, A1, 0);
    R(A2) = R(SP) + 0x20;
    guest_call(c, 0x80051adc, 0x80051d90);
    set_reg(c, S1, R(V0));
    R(V0) = R(S5);
    if (guest_branch(c, R(S1) == 0))
        goto L_80051F6C;
    R(A0) = R(S3);
    guest_call(c, 0x80051a58, 0x80051da4);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(S2));
    set_reg(c, A1, R(S3));
    load_word(c, A2, R(SP) + 0x20);
    set_reg(c, A3, 0x1f00);
    set_reg(c, V0, R(A2) ^ 0x1f00);
    MEM_W32(R(SP) + 0x10, R(V0));
    guest_call(c, 0x8005162c, 0x80051dc4);
    store_byte(c, R(S1) + 0x3, 0);
    load_word(c, V1, R(S0) + 0x3c);
    guest_nop(c);
    R(S5) = R(S7);
    if (guest_branch(c, R(V1) != 0))
        goto L_80051DF8;
    load_word(c, S0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_80051E04;
    load_word(c, V1, R(S0) + 0x3c);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_80051E04;
L_80051DF8:;
    load_byte(c, V0, R(S0) + 0x4c);
    set_reg(c, S5, R(V1));
    store_byte(c, R(S1) + 0x3, R(V0));
L_80051E04:;
    R(A2) = 0;
    if (guest_branch(c, R(FP) == 0))
        goto L_80051E20;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c50);
    set_reg(c, A1, 0x2fff);
    R(A3) = R(S2);
    guest_call(c, 0x8006c2e4, 0x80051e20);
L_80051E20:;
    set_reg(c, A0, R(S3));
    R(A1) = R(SP) + 0x18;
    guest_call(c, 0x80034828, 0x80051e2c);
    load_word(c, A0, R(S6) + 0x27c);
    load_word(c, V0, R(S2) + 0x27c);
    load_word(c, A1, R(S6) + 0x284);
    set_reg(c, A0, R(A0) - R(V0));
    load_word(c, V0, R(S2) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, R(A1) - R(V0));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80047684, 0x80051e50);
    set_reg(c, V0, R(V0) - 0x800);
    R(S0) = R(V0) << 4;
    guest_call(c, 0x8002b5fc, 0x80051e5c);
    set_reg(c, V1, 0x24000000);
    set_reg(c, V1, R(V1) | 0xfc07);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S2));
    set_reg(c, V1, R(S4) + 0x1);
    store_byte(c, R(S1) + 0x2, R(V1));
    set_reg(c, V1, 0x4000);
    set_reg(c, A3, R(S0) - 0xe38);
    store_word(c, R(S1) + 0x8, R(V1));
    store_word(c, R(S1) + 0xc, R(V1));
    set_reg(c, V1, (u32)((s32)R(V0) >> 31));
    store_byte(c, R(S1) + 0x1, 0);
    set_reg(c, T0, c->hi);
    set_reg(c, A2, (u32)((s32)R(T0) >> 10));
    set_reg(c, A2, R(A2) - R(V1));
    set_reg(c, V1, R(A2) << 3);
    set_reg(c, V1, R(V1) - R(A2));
    set_reg(c, A1, R(V1) << 6);
    set_reg(c, V1, R(V1) + R(A1));
    set_reg(c, V1, R(V1) << 4);
    set_reg(c, V1, R(V1) + R(A2));
    set_reg(c, V0, R(V0) - R(V1));
    R(S0) = R(A3) + R(V0);
    guest_call(c, 0x800472d8, 0x80051ebc);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0x8000);
    set_reg(c, V1, R(V1) - R(V0));
    store_word(c, R(S1) + 0x10, R(V1));
    load_signed_half(c, V0, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, R(V0) << 8);
    store_word(c, R(S1) + 0x18, R(V0));
    load_signed_half(c, V0, R(SP) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 8);
    store_word(c, R(S1) + 0x1c, R(V0));
    load_signed_half(c, V0, R(SP) + 0x1c);
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(V0) << 8);
    MEM_W32(R(S1) + 0x20, R(V0));
    guest_call(c, 0x80035338, 0x80051f08);
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 4);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    set_reg(c, V1, -R(V1));
    set_reg(c, V0, 0x2000);
    store_half(c, R(S1) + 0x28, R(V1));
    MEM_W16(R(S1) + 0x2a, (u16)R(V0));
    guest_call(c, 0x8003531c, 0x80051f34);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 4);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    set_reg(c, V1, -R(V1));
    set_reg(c, V0, 0x1);
    store_half(c, R(S1) + 0x2c, R(V1));
    store_byte(c, R(S1), R(V0));
    load_word(c, V0, R(S2) + 0x2c8);
    set_reg(c, V1, 0x4000000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S2) + 0x2c8, R(V0));
L_80051F68:;
    set_reg(c, V0, R(S5));
L_80051F6C:;
    load_word(c, RA, R(SP) + 0x4c);
    load_word(c, FP, R(SP) + 0x48);
    load_word(c, S7, R(SP) + 0x44);
    load_word(c, S6, R(SP) + 0x40);
    load_word(c, S5, R(SP) + 0x3c);
    load_word(c, S4, R(SP) + 0x38);
    load_word(c, S3, R(SP) + 0x34);
    load_word(c, S2, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x50);
    guest_return(c);
    return true;
}

bool nc_psx2_80051FC4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x60);
    store_word(c, R(SP) + 0x3c, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x50, R(S6));
    set_reg(c, S6, 0);
    store_word(c, R(SP) + 0x5c, R(RA));
    store_word(c, R(SP) + 0x58, R(FP));
    store_word(c, R(SP) + 0x54, R(S7));
    store_word(c, R(SP) + 0x4c, R(S5));
    store_word(c, R(SP) + 0x48, R(S4));
    store_word(c, R(SP) + 0x44, R(S3));
    store_word(c, R(SP) + 0x40, R(S2));
    MEM_W32(R(SP) + 0x38, R(S0));
    guest_call(c, 0x80045a8c, 0x80051ffc);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_8005204C;
    }
    R(A0) = R(S1);
    guest_call(c, 0x8003c778, 0x8005200c);
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, 0x1000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(A1) = 0x2fff;
    if (guest_branch(c, R(V0) == 0))
        goto L_80052030;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c6a);
    guest_branch(c, true);
    goto L_80052038;
L_80052030:;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c66);
L_80052038:;
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80052044);
    R(A0) = R(S1);
    guest_branch(c, true);
    goto L_80052628;
L_8005204C:;
    load_word(c, V1, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x8000;
        if (guest_branch(c, taken))
            goto L_80052088;
    }
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    load_word(c, V1, R(S1) + 0x314);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < 4800);
    if (guest_branch(c, R(V0) == 0))
        goto L_800521DC;
    guest_branch(c, true);
    goto L_80052640;
L_80052088:;
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) != 0))
        goto L_80052108;
    load_byte(c, A1, R(S1) + 0x39f);
    set_reg(c, A2, 0xffff8000);
    R(A3) = 0xffff9f00;
    guest_call(c, 0x800517dc, 0x800520a0);
    set_reg(c, A1, R(V0));
    R(V0) = 0x1;
    if (guest_branch(c, R(A1) == 0))
        goto L_800520E8;
    load_byte(c, A3, R(A1) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(A3) == R(V0)))
        goto L_80052640;
    load_word(c, V0, R(A1) + 0x3c);
    guest_nop(c);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80052640;
    set_reg(c, A1, 0x11);
    set_reg(c, A2, 0x800000);
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = R(A3) - 0x1;
    guest_call(c, 0x80058b9c, 0x800520e0);
    guest_branch(c, true);
    goto L_80052640;
L_800520E8:;
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10f0);
    set_reg(c, V0, R(V0) | 0x8000);
    set_reg(c, V1, R(V1) + 0x960);
    store_word(c, R(S1) + 0x2cc, R(V0));
    MEM_W32(R(S1) + 0x314, R(V1));
    guest_branch(c, true);
    goto L_80052640;
L_80052108:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    load_word(c, V1, R(S1) + 0x314);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    if (guest_branch(c, (s32)R(V0) < 0))
        goto L_80052640;
    load_byte(c, V1, R(S1) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = R(V1) & 0xff;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052164;
    set_reg(c, V0, 0x18);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80052164;
    load_byte(c, V0, R(S1) + 0x398);
    guest_nop(c);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80052164;
    set_reg(c, A1, 0);
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x80052164);
L_80052164:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    load_word(c, V1, R(S1) + 0x314);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < 1200);
    R(V1) = 0x40000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052640;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(T2) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_800521DC;
    set_reg(c, V1, R(S1));
L_8005219C:;
    load_half(c, V0, R(V1) + 0x10c);
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, R(V0) & 0x7fff);
    store_half(c, R(V1) + 0x10c, R(V0));
    set_reg(c, V0, (s32)R(T2) < 48);
    R(V1) = R(V1) + 0x2;
    if (guest_branch(c, R(V0) != 0))
        goto L_8005219C;
    set_reg(c, A0, 0xfeff0000);
    set_reg(c, A0, R(A0) | 0xffff);
    set_reg(c, V1, 0xffff0000);
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, R(V1) | 0x7fff);
    set_reg(c, V0, R(V0) & R(A0));
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S1) + 0x2cc, R(V0));
    guest_branch(c, true);
    goto L_80052640;
L_800521DC:;
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, 0x2000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x200000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8005226C;
    load_byte(c, V1, R(S1) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = R(V1) & 0xff;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052230;
    set_reg(c, V0, 0x18);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80052230;
    load_byte(c, V0, R(S1) + 0x398);
    guest_nop(c);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80052230;
    set_reg(c, A1, 0);
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x80052230);
L_80052230:;
    load_word(c, V1, R(S1) + 0x2cc);
    set_reg(c, A0, 0x200000);
    set_reg(c, V0, R(V1) & R(A0));
    R(S4) = 0;
    if (guest_branch(c, R(V0) != 0))
        goto L_800522B8;
    set_reg(c, V0, R(V1) | R(A0));
    store_word(c, R(S1) + 0x2cc, R(V0));
    set_reg(c, V1, 0x1000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(A1) = 0x2fff;
    if (guest_branch(c, R(V0) == 0))
        goto L_8005229C;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c6a);
    guest_branch(c, true);
    goto L_800522A8;
L_8005226C:;
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    set_reg(c, V1, 0x1000000);
    store_word(c, R(S1) + 0x2cc, R(V0));
    set_reg(c, V0, R(V0) & R(V1));
    R(A1) = 0x2fff;
    if (guest_branch(c, R(V0) == 0))
        goto L_8005229C;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c6a);
    guest_branch(c, true);
    goto L_800522A8;
L_8005229C:;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c66);
    set_reg(c, A1, 0x2fff);
L_800522A8:;
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x800522b4);
    set_reg(c, S4, 0);
L_800522B8:;
    set_reg(c, S7, 0);
    set_reg(c, S5, 0x800a0000);
    set_reg(c, S5, R(S5) - 0x5904);
    set_reg(c, FP, R(S5) - 0x40);
    set_reg(c, S3, R(S1));
    set_reg(c, V0, 0x4000);
    store_half(c, R(SP) + 0x28, R(V0));
    store_half(c, R(SP) + 0x2a, R(V0));
    store_half(c, R(SP) + 0x2c, 0);
L_800522DC:;
    set_reg(c, V0, R(S4) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, A1, R(V0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_80052610;
    load_half(c, V1, R(S3) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x1f20;
        if (guest_branch(c, taken))
            goto L_80052610;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80052610;
    load_word(c, S2, R(A1) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(S2) + 0x5);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_80052610;
    load_byte(c, V0, R(S2) + 0x1);
    set_reg(c, V1, 0x800a0000);
    load_word(c, V1, R(V1) - 0x58c4);
    load_byte(c, A0, R(S2) + 0x3);
    set_reg(c, V0, R(V0) >> 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, A0, R(A0) >> 1);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V1, (s32)R(V1) < 513);
    R(S7) = 0x1;
    if (guest_branch(c, R(V1) == 0))
        goto L_80052610;
    set_reg(c, S0, 0);
    set_reg(c, V1, R(S5));
L_80052360:;
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x10;
        if (guest_branch(c, taken))
            goto L_80052384;
    }
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < 16);
    R(V1) = R(V1) + 0x2;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052360;
    set_reg(c, V0, 0x10);
L_80052384:;
    R(A0) = R(A1);
    if (guest_branch(c, R(S0) == R(V0)))
        goto L_80052640;
    R(A1) = R(SP) + 0x18;
    guest_call(c, 0x80034828, 0x80052394);
    set_reg(c, A1, R(S5) + 0x20);
    set_reg(c, V1, R(S0) << 1);
    set_reg(c, V1, R(V1) + R(A1));
    load_word(c, A0, R(S1) + 0x2dc);
    load_half(c, V0, R(SP) + 0x1a);
    set_reg(c, T2, 0x1);
    set_reg(c, V0, R(V0) + R(A0));
    store_half(c, R(V1), R(V0));
    set_reg(c, V0, R(S5) - 0x180);
    set_reg(c, V1, R(S0) << 3);
    set_reg(c, V0, R(V1) + R(V0));
    R(A0) = nc_lwl(c, R(SP) + 0x1b, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwr(c, R(SP) + 0x18, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A1) = nc_lwl(c, R(SP) + 0x1f, R(A1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A1) = nc_lwr(c, R(SP) + 0x1c, R(A1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(V0) + 0x3, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(V0) + 0x7, R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(V0) + 0x4, R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S5) - 0x100);
    set_reg(c, V1, R(V1) + R(V0));
    R(V0) = nc_lwl(c, R(SP) + 0x2b, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(SP) + 0x28, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwl(c, R(SP) + 0x2f, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwr(c, R(SP) + 0x2c, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(V1) + 0x3, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(V1) + 0x7, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(V1) + 0x4, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S5) - 0x80);
    set_reg(c, V1, R(S0) << 2);
    set_reg(c, V0, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(FP));
    store_word(c, R(V0), 0);
    store_word(c, R(V1), 0);
    load_byte(c, A2, R(S2) + 0x4);
    load_word(c, A3, R(S2) + 0x8);
    set_reg(c, V0, (s32)R(T2) < (s32)R(A2));
    load_signed_half(c, T3, R(A3));
    load_signed_half(c, T4, R(A3) + 0x2);
    load_signed_half(c, T5, R(A3) + 0x4);
    set_reg(c, A1, R(T3));
    set_reg(c, A0, R(T4));
    R(V1) = R(T5);
    if (guest_branch(c, R(V0) == 0))
        goto L_800524CC;
    set_reg(c, T6, R(A2));
    set_reg(c, T1, R(A3) + 0x8);
L_80052450:;
    load_signed_half(c, T0, R(T1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(T0) < (s32)R(T3));
    if (guest_branch(c, R(V0) == 0))
        goto L_80052468;
    set_reg(c, T3, R(T0));
L_80052468:;
    load_signed_half(c, A3, R(T1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A3) < (s32)R(T4));
    if (guest_branch(c, R(V0) == 0))
        goto L_80052480;
    set_reg(c, T4, R(A3));
L_80052480:;
    load_signed_half(c, A2, R(T1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A2) < (s32)R(T5));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A1) < (s32)R(T0);
        if (guest_branch(c, taken))
            goto L_80052498;
    }
    set_reg(c, T5, R(A2));
L_80052498:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A0) < (s32)R(A3);
        if (guest_branch(c, taken))
            goto L_800524A4;
    }
    set_reg(c, A1, R(T0));
L_800524A4:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(V1) < (s32)R(A2);
        if (guest_branch(c, taken))
            goto L_800524B0;
    }
    set_reg(c, A0, R(A3));
L_800524B0:;
    if (guest_branch(c, R(V0) == 0))
        goto L_800524BC;
    set_reg(c, V1, R(A2));
L_800524BC:;
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, (s32)R(T2) < (s32)R(T6));
    R(T1) = R(T1) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052450;
L_800524CC:;
    set_reg(c, T3, (u32)((s32)R(T3) >> 2));
    set_reg(c, A1, (u32)((s32)R(A1) >> 2));
    set_reg(c, A1, R(A1) + R(T3));
    set_reg(c, V0, R(A1) >> 31);
    set_reg(c, A1, R(A1) + R(V0));
    set_reg(c, A1, (u32)((s32)R(A1) >> 1));
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) - R(T3));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    set_reg(c, A0, (u32)((s32)R(A0) >> 2));
    set_reg(c, A0, R(A0) + R(T4));
    set_reg(c, V0, R(A0) >> 31);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, (u32)((s32)R(A0) >> 1));
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, A3, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) - R(T4));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T5, (u32)((s32)R(T5) >> 2));
    set_reg(c, V1, (u32)((s32)R(V1) >> 2));
    set_reg(c, V1, R(V1) + R(T5));
    set_reg(c, V0, R(V1) >> 31);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V0, R(V1) << 16);
    set_reg(c, A2, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) - R(T5));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(SP) + 0x20, R(A1));
    store_half(c, R(SP) + 0x22, R(A0));
    store_half(c, R(SP) + 0x24, R(V1));
    load_word(c, V0, R(S1) + 0x2e4);
    set_reg(c, A0, R(A3) + R(A2));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xe84, R(V0));
    set_reg(c, T0, c->lo);
    set_reg(c, A0, R(A0) + R(T0));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xe6c, R(A0));
    guest_call(c, 0x800475e4, 0x80052580);
    set_reg(c, A0, R(V0));
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, 0x40000);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xe6c, R(A0));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xed8, 0);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (u32)((s32)R(A0) >> 5);
        if (guest_branch(c, taken))
            goto L_800525B0;
    }
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xe6c, R(V0));
L_800525B0:;
    load_word(c, V0, R(S2) + 0x18);
    guest_nop(c);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_800525D8;
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, R(SP) + 0x20);
    R(A3) = R(S6);
    guest_call(c, 0x80030340, 0x800525d4);
    set_reg(c, S6, R(V0));
L_800525D8:;
    load_word(c, V0, R(S2) + 0x20);
    guest_nop(c);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80052600;
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, R(SP) + 0x20);
    R(A3) = R(S6);
    guest_call(c, 0x80030938, 0x800525fc);
    set_reg(c, S6, R(V0));
L_80052600:;
    load_half(c, V0, R(S3) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x20);
    store_half(c, R(S3) + 0x10c, R(V0));
L_80052610:;
    set_reg(c, S4, R(S4) + 0x1);
    set_reg(c, V0, (s32)R(S4) < 48);
    R(S3) = R(S3) + 0x2;
    if (guest_branch(c, R(V0) != 0))
        goto L_800522DC;
    R(A0) = R(S1);
    if (guest_branch(c, R(S7) != 0))
        goto L_80052640;
L_80052628:;
    set_reg(c, A1, 0xffffffff);
    load_word(c, V0, R(A0) + 0x2c8);
    set_reg(c, V1, 0x10000000);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(A0) + 0x2c8, R(V0));
    guest_call(c, 0x80052b80, 0x80052640);
L_80052640:;
    load_word(c, RA, R(SP) + 0x5c);
    load_word(c, FP, R(SP) + 0x58);
    load_word(c, S7, R(SP) + 0x54);
    load_word(c, S6, R(SP) + 0x50);
    load_word(c, S5, R(SP) + 0x4c);
    load_word(c, S4, R(SP) + 0x48);
    load_word(c, S3, R(SP) + 0x44);
    load_word(c, S2, R(SP) + 0x40);
    load_word(c, S1, R(SP) + 0x3c);
    load_word(c, S0, R(SP) + 0x38);
    set_reg(c, SP, R(SP) + 0x60);
    guest_return(c);
    return true;
}

bool nc_psx2_80052674(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) + 0x4c20);
    store_word(c, R(SP) + 0x18, R(RA));
    load_half(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(A1), R(V0));
    set_reg(c, V0, 0xe);
    R(V1) = R(A0) << 1;
    if (guest_branch(c, R(A0) != R(V0)))
        goto L_800526D4;
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x3ffa);
    load_half(c, V1, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_half(c, A0, R(A0) - 0x4008);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, A0, R(A0) | 0x8);
    set_reg(c, A0, R(A0) & 0xffef);
    store_half(c, R(V0), R(V1));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4008, R(A0));
    guest_branch(c, true);
    goto L_8005274C;
L_800526D4:;
    set_reg(c, V0, 0x1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    store_half(c, R(AT) - 0x3f64, R(V0));
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x3fa8);
    set_reg(c, V1, R(V1) + R(V0));
    load_half(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(V1), R(V0));
    load_signed_half(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8005274C;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x7c20);
    guest_nop(c);
    R(V1) = 0x8000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8005274C;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8005274C;
    R(A0) = 0xf;
    guest_call(c, 0x800632e0, 0x8005274c);
L_8005274C:;
    load_word(c, RA, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8005275C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) - 0x400c);
    load_signed_half(c, V0, R(A1));
    set_reg(c, SP, R(SP) - 0x28);
    R(V1) = R(V0);
    if (guest_branch(c, R(V0) == 0))
        goto L_800528C8;
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(A1) + R(V0));
    load_half(c, V0, R(V0) + 0x64);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_800528CC;
    }
    store_byte(c, R(A0) + 0x3a0, R(V1));
    set_reg(c, V1, 0x800d0000);
    load_half(c, V1, R(V1) - 0x4008);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4;
        if (guest_branch(c, taken))
            goto L_800528C0;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_80052840;
    load_signed_half(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V0, (s32)R(V0) < 14);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) + 0x1;
        if (guest_branch(c, taken))
            goto L_800527D0;
    }
    set_reg(c, V0, 0);
L_800527D0:;
    store_byte(c, R(A0) + 0x3a0, R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) - 0x3fa8);
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3fa8);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800528CC;
    }
    set_reg(c, A1, R(V1));
L_800527FC:;
    load_byte(c, V1, R(A0) + 0x3a0);
    guest_nop(c);
    set_reg(c, V0, R(V1) + 0x1);
    set_reg(c, V0, (s32)R(V0) < 14);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) + 0x1;
        if (guest_branch(c, taken))
            goto L_80052818;
    }
    set_reg(c, V0, 0);
L_80052818:;
    store_byte(c, R(A0) + 0x3a0, R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800527FC;
    }
    guest_branch(c, true);
    goto L_800528CC;
L_80052840:;
    load_signed_half(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, R(V0) - 0x1);
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V0) = R(V1) - 0x1;
        if (guest_branch(c, taken))
            goto L_8005285C;
    }
    set_reg(c, V0, 0xd);
L_8005285C:;
    store_byte(c, R(A0) + 0x3a0, R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) - 0x3fa8);
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3fa8);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800528CC;
    }
    set_reg(c, A1, R(V1));
L_80052888:;
    load_byte(c, V1, R(A0) + 0x3a0);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0x1);
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V0) = R(V1) - 0x1;
        if (guest_branch(c, taken))
            goto L_800528A0;
    }
    set_reg(c, V0, 0xd);
L_800528A0:;
    store_byte(c, R(A0) + 0x3a0, R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80052888;
L_800528C0:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_800528CC;
L_800528C8:;
    set_reg(c, V0, 0);
L_800528CC:;
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_800528D8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S1));
    load_byte(c, V1, R(S0) + 0x3a0);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) - 0x3f20);
    set_reg(c, S1, 0x800d0000);
    set_reg(c, S1, R(S1) - 0x3f20);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_80052A24;
    }
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xb;
        if (guest_branch(c, taken))
            goto L_80052930;
    }
    R(A1) = 0x1000;
    guest_call(c, 0x80050294, 0x80052924);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xb;
        if (guest_branch(c, taken))
            goto L_80052AF8;
    }
    load_byte(c, V1, R(S0) + 0x3a0);
L_80052930:;
    guest_nop(c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8005294C;
    R(A1) = 0x555;
    guest_call(c, 0x80050294, 0x80052944);
    if (guest_branch(c, R(V0) != 0))
        goto L_80052AF8;
L_8005294C:;
    load_byte(c, V1, R(S0) + 0x3a0);
    set_reg(c, V0, 0x9);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8005299C;
    load_word(c, V1, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x2000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | 0x2000;
        if (guest_branch(c, taken))
            goto L_80052AF8;
    }
    set_reg(c, V1, R(S1) - 0x66);
    store_word(c, R(S0) + 0x2cc, R(V0));
    load_byte(c, V0, R(S0) + 0x3a0);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0x10f0);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, 0x1);
    store_half(c, R(V0), R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3fbc, R(A0));
L_8005299C:;
    load_byte(c, V0, R(S0) + 0x3a0);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(S1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    R(A1) = 0x2fff;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052A24;
    set_reg(c, A2, 0x2);
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c76);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x800529d0);
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0x4);
    set_reg(c, V1, 0x10000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80052AF8;
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x30);
    R(V1) = R(S1) - 0x88;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052AF8;
    load_byte(c, V0, R(S0) + 0x3a0);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) - 0x1);
    MEM_W16(R(V0), (u16)R(V1));
    guest_branch(c, true);
    goto L_80052AF8;
L_80052A24:;
    load_byte(c, A1, R(S0) + 0x3a0);
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) - 0x3efe);
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V1, R(AT) - 0x3efe);
    set_reg(c, V0, 0x15e);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80052A68;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    if (guest_branch(c, R(V0) != 0))
        goto L_80052AF8;
L_80052A68:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    MEM_W8(R(S0) + 0x3a1, (u8)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80052AE4;
    load_byte(c, V0, R(S0) + 0x3a0);
    set_reg(c, A0, R(A0) - 0x22);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    load_half(c, V1, R(V0));
    load_byte(c, V0, R(S0) + 0x3a0);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    store_byte(c, R(S0) + 0x38a, R(V1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_80052AF8;
    R(A0) = R(S0);
    guest_call(c, 0x800472d8, 0x80052ac4);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    store_word(c, R(S0) + 0x2d8, R(V0));
    set_reg(c, A0, R(S0));
    R(A1) = 0;
    guest_call(c, 0x8004f1cc, 0x80052adc);
    guest_branch(c, true);
    goto L_80052AF8;
L_80052AE4:;
    load_word(c, A0, R(S0) + 0x50);
    R(A1) = R(S0) + 0x2ac;
    guest_call(c, 0x80034828, 0x80052af0);
    R(A0) = R(S0);
    guest_call(c, 0x8003c2b8, 0x80052af8);
L_80052AF8:;
    load_word(c, RA, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80052B10(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_byte(c, A0, R(S0) + 0x38a);
    set_reg(c, V0, 0x4);
    set_reg(c, V1, R(A0) & 0xff);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0x1;
        if (guest_branch(c, taken))
            goto L_80052B6C;
    }
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) != 0))
        goto L_80052B6C;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    if (guest_branch(c, R(V0) != 0))
        goto L_80052B6C;
    R(A0) = R(S0);
    guest_call(c, 0x8005275c, 0x80052b5c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80052B6C;
    R(A0) = R(S0);
    guest_call(c, 0x800528d8, 0x80052b6c);
L_80052B6C:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80052C40(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A3, 0);
    set_reg(c, A0, 0);
    set_reg(c, T0, 0x20000000);
    set_reg(c, A2, 0x6);
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) - 0x1560);
L_80052C58:;
    load_word(c, V1, R(A1));
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_80052CA4;
    load_word(c, V0, R(V1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80052CA4;
    load_word(c, V0, R(V1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(T0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80052CA4;
    load_byte(c, V0, R(V1) + 0x388);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(A2)))
        goto L_80052CA4;
    set_reg(c, A3, R(A3) + 0x1);
L_80052CA4:;
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < 40);
    R(A1) = R(A1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052C58;
    R(A1) = 0;
    if (guest_branch(c, R(A3) == 0))
        goto L_80052D6C;
    set_reg(c, A0, 0);
    set_reg(c, T2, 0x6);
    set_reg(c, T1, 0x20000000);
    set_reg(c, T0, 0x12080000);
    set_reg(c, A2, 0x800d0000);
    set_reg(c, A2, R(A2) - 0x1560);
L_80052CD4:;
    load_word(c, V1, R(A2));
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_80052D14;
    load_byte(c, V0, R(V1) + 0x388);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(T2)))
        goto L_80052D14;
    load_word(c, V1, R(V1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(T1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & R(T0);
        if (guest_branch(c, taken))
            goto L_80052D14;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_80052D14;
    set_reg(c, A1, R(A1) + 0x1);
L_80052D14:;
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < 40);
    R(A2) = R(A2) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052CD4;
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) << 2);
    nc_div(c, R(V0), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(A3) != 0))
        goto L_80052D48;
    nc_break(c, 0x80052d44, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80052D48:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(A3) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80052D60;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80052D60;
    nc_break(c, 0x80052d5c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80052D60:;
    set_reg(c, V0, c->lo);
    guest_branch(c, true);
    goto L_80052D70;
L_80052D6C:;
    set_reg(c, V0, 0x64);
L_80052D70:;
    guest_return(c);
    return true;
}

bool nc_psx2_80052EE8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A1, 0);
    set_reg(c, A0, 0);
    set_reg(c, V0, 0xfffffffe);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bca, R(V0));
    set_reg(c, V0, 0x1);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc6, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bce, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc4, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc2, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc8, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc0, 0);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3bd8, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bd0, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bd2, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bd4, R(V0));
L_80052F50:;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x163c);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x388);
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(A0) + R(V0));
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V0));
    store_half(c, R(AT) + 0x6462, 0);
    set_reg(c, V0, (s32)R(A1) < 18);
    R(A0) = R(A0) + 0x14;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052F50;
    guest_return(c);
    return true;
}

bool nc_psx2_80052F9C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_byte(c, V1, R(A0) + 0x388);
    set_reg(c, T0, 0x800d0000);
    set_reg(c, T0, R(T0) - 0x3bca);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(V0) << 4);
    set_reg(c, A0, R(A0) - R(V0));
    set_reg(c, A0, R(A0) << 3);
    set_reg(c, V0, R(A2) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, 0x80080000);
    set_reg(c, V1, R(V1) + 0x6450);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A3, R(A0) + R(V0));
    load_signed_half(c, V0, R(A3));
    load_signed_half(c, V1, R(T0));
    guest_nop(c);
    R(SP) = R(SP) - 0x8;
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_80052FFC;
    load_signed_half(c, V0, R(A3) + 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(V1);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80053078;
    }
L_80052FFC:;
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) - 0x3bc6);
    set_reg(c, A0, R(A1) & 0xffff);
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(A0) != R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80053078;
    }
    set_reg(c, A0, 0x1);
    set_reg(c, V0, R(V1) + 0x1);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc6, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 14));
    set_reg(c, V0, R(V0) + R(A3));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bce, R(A2));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc2, R(A0));
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80053074;
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc6, 0);
    load_half(c, V0, R(A3) + 0x10);
    guest_nop(c);
    store_half(c, R(T0), R(V0));
    store_half(c, R(A3) + 0x12, R(A0));
L_80053074:;
    set_reg(c, V0, 0x1);
L_80053078:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_800530F4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x20, R(S2));
    store_word(c, R(SP) + 0x24, R(RA));
    store_word(c, R(SP) + 0x18, R(S0));
    load_byte(c, V1, R(S1) + 0x38a);
    set_reg(c, V0, 0x3);
    R(S2) = R(A1);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8005317C;
    set_reg(c, V0, 0x9);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x22;
        if (guest_branch(c, taken))
            goto L_8005317C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_8005317C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80053478;
    }
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80053478;
    }
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0x4);
    set_reg(c, V1, 0x20000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80053184;
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x30);
    if (guest_branch(c, R(V0) != 0))
        goto L_80053184;
L_8005317C:;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_80053478;
L_80053184:;
    R(A0) = R(S2);
    guest_call(c, 0x80053084, 0x8005318c);
    set_reg(c, A0, R(V0));
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) - 0x3bd4);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800531D8;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3bd2);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800531E4;
    }
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3bd8, R(S2));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bd0, R(V0));
    R(S0) = 0;
    guest_branch(c, true);
    goto L_800531E4;
L_800531D8:;
    set_reg(c, S0, 0x1);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bd2, R(S0));
L_800531E4:;
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) - 0x3bd4);
    if (guest_branch(c, (s32)R(V0) > 0))
        goto L_80053200;
    set_reg(c, V0, 0x1);
L_80053200:;
    store_half(c, R(A1), R(V0));
    set_reg(c, V0, R(S0) << 16);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053314;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3bd0);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_80053314;
    }
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) - 0x3bc2);
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8005330C;
    if (guest_branch(c, R(V1) != 0))
        goto L_8005324C;
    load_byte(c, V0, R(S1) + 0x38a);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bca, R(V0));
L_8005324C:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3bc6);
    guest_nop(c);
    R(S0) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_800532A8;
    set_reg(c, A1, 0x800d0000);
    load_word(c, A1, R(A1) - 0x3bd8);
    set_reg(c, A2, 0x800d0000);
    load_signed_half(c, A2, R(A2) - 0x3bce);
    R(A0) = R(S1);
    guest_call(c, 0x80052f9c, 0x80053278);
    set_reg(c, V0, R(V0) << 16);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8005330C;
    }
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) - 0x3bc2);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8005330C;
    }
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc2, R(V0));
    guest_branch(c, true);
    goto L_8005330C;
L_800532A8:;
    set_reg(c, S2, R(A1) - 0x4);
    set_reg(c, A0, R(S1));
L_800532B0:;
    load_word(c, A1, R(S2));
    set_reg(c, A2, R(S0) << 16);
    R(A2) = (u32)((s32)R(A2) >> 16);
    guest_call(c, 0x80052f9c, 0x800532c0);
    set_reg(c, V0, R(V0) << 16);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) + 0x1;
        if (guest_branch(c, taken))
            goto L_800532E4;
    }
    set_reg(c, S0, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < 18);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) != 0))
        goto L_800532B0;
L_800532E4:;
    set_reg(c, V0, R(S0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0x12);
    {
        const bool taken = R(V0) != R(V1);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8005330C;
    }
    load_signed_half(c, V1, R(S2) + 0x16);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8005330C;
    }
    store_half(c, R(S2) + 0x16, R(V0));
L_8005330C:;
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bd0, 0);
L_80053314:;
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8010);
    if (guest_branch(c, R(V0) == 0))
        goto L_800533E8;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3bc8);
    guest_nop(c);
    R(V1) = R(V0);
    if (guest_branch(c, R(V0) == 0))
        goto L_800533E0;
    store_byte(c, R(S1) + 0x38a, R(V1));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3bcc);
    guest_nop(c);
    set_reg(c, A0, R(V0) << 2);
    set_reg(c, A0, R(A0) + R(V0));
    load_byte(c, V0, R(S1) + 0x388);
    set_reg(c, A0, R(A0) << 2);
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, 0x7f);
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(A0));
    store_half(c, R(AT) + 0x6462, 0);
    store_byte(c, R(S1) + 0x38e, R(V0));
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, 0xffffffe7);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x330, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) - 0x3bc0);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc0, R(V0));
    guest_branch(c, true);
    goto L_800533E8;
L_800533B8:;
    load_half(c, V1, R(V1) + 0x10);
    set_reg(c, V0, 0x1);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bcc, R(S0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc4, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc8, R(V1));
    guest_branch(c, true);
    goto L_8005346C;
L_800533E0:;
    guest_call(c, 0x80052ee8, 0x800533e8);
L_800533E8:;
    load_byte(c, V1, R(S1) + 0x388);
    set_reg(c, S0, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3bc8, 0);
    load_byte(c, A1, R(S1) + 0x38a);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) << 4);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V0, 0x80080000);
    set_reg(c, V0, R(V0) + 0x6450);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, A0, R(V1) + 0x12);
L_80053420:;
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(A1)))
        goto L_80053440;
    load_signed_half(c, V0, R(A0) - 0x10);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(A1);
        R(V0) = R(S0) + 0x1;
        if (guest_branch(c, taken))
            goto L_80053450;
    }
L_80053440:;
    load_signed_half(c, V0, R(A0));
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) + 0x1;
        if (guest_branch(c, taken))
            goto L_800533B8;
    }
L_80053450:;
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(A0) + 0x14);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < 18);
    R(V1) = R(V1) + 0x14;
    if (guest_branch(c, R(V0) != 0))
        goto L_80053420;
L_8005346C:;
    load_byte(c, V0, R(S1) + 0x38a);
    guest_nop(c);
    set_reg(c, V0, R(V0) != 0);
L_80053478:;
    load_word(c, RA, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80053494(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x3c, R(S3));
    set_reg(c, S3, 0x800d0000);
    load_word(c, S3, R(S3) - 0x163c);
    store_word(c, R(SP) + 0x34, R(S1));
    store_word(c, R(SP) + 0x44, R(RA));
    store_word(c, R(SP) + 0x40, R(S4));
    store_word(c, R(SP) + 0x38, R(S2));
    store_word(c, R(SP) + 0x30, R(S0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7c2e, 0);
    R(S1) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800536B4;
    set_reg(c, S4, 0x20000000);
    set_reg(c, S2, 0x800000);
    set_reg(c, V0, R(S1) << 2);
L_800534DC:;
    set_reg(c, AT, 0x800a0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) - 0x50bc);
    guest_nop(c);
    load_signed_half(c, V0, R(S0) + 0x362);
    guest_nop(c);
    R(V1) = R(V0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053504;
    set_reg(c, V0, R(V1) - 0x1);
    store_half(c, R(S0) + 0x362, R(V0));
L_80053504:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S4));
    if (guest_branch(c, R(V0) != 0))
        goto L_8005369C;
    load_word(c, V0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_8005369C;
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S4));
    if (guest_branch(c, R(V0) != 0))
        goto L_8005369C;
    R(A0) = R(S0);
    guest_call(c, 0x8006f750, 0x80053548);
    if (guest_branch(c, R(V0) != 0))
        goto L_8005369C;
    R(A0) = R(S0);
    guest_call(c, 0x8004d4a4, 0x80053558);
    if (guest_branch(c, R(V0) == 0))
        goto L_8005357C;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S2));
    if (guest_branch(c, R(V0) == 0))
        goto L_8005369C;
L_8005357C:;
    load_word(c, V0, R(S0) + 0x2cc);
    set_reg(c, V1, 0x1000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x40000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800535A4;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800535C8;
L_800535A4:;
    load_word(c, V1, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x20);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x200;
        if (guest_branch(c, taken))
            goto L_8005369C;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4000;
        if (guest_branch(c, taken))
            goto L_800535DC;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8005369C;
L_800535C8:;
    load_word(c, A1, R(S0));
    R(A0) = R(S0);
    guest_call(c, 0x800505b4, 0x800535d4);
    guest_branch(c, true);
    goto L_8005369C;
L_800535DC:;
    load_byte(c, V1, R(S0) + 0x38a);
    set_reg(c, V0, 0x9);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x22;
        if (guest_branch(c, taken))
            goto L_8005369C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_8005369C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x17;
        if (guest_branch(c, taken))
            goto L_8005369C;
    }
    load_byte(c, A0, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, V1, R(A0) & 0xff);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0xf;
        if (guest_branch(c, taken))
            goto L_8005369C;
    }
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x280000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8005369C;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8005369C;
    load_word(c, A1, R(S0));
    R(A0) = R(S0);
    guest_call(c, 0x800505b4, 0x8005363c);
    load_word(c, V1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, A0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x8000);
    if (guest_branch(c, R(V0) != 0))
        goto L_8005369C;
    load_word(c, V0, R(V1) + 0x4);
    set_reg(c, V1, 0x2000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x1780000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8005369C;
    load_word(c, V0, R(S3) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_8005368C;
    }
    set_reg(c, V0, R(A0) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8005369C;
L_8005368C:;
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(S2));
    store_word(c, R(S0) + 0x2cc, R(V0));
L_8005369C:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) << 2;
        if (guest_branch(c, taken))
            goto L_800534DC;
    }
L_800536B4:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    guest_nop(c);
    R(S1) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80053754;
    set_reg(c, S2, 0x800a0000);
    set_reg(c, S2, R(S2) - 0x50bc);
L_800536D0:;
    load_word(c, S0, R(S2));
    guest_nop(c);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x20000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x40000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8005373C;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x100000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8005371C;
    load_word(c, V0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8005373C;
L_8005371C:;
    load_word(c, V0, R(S0) + 0x2cc);
    set_reg(c, V1, 0x800000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8005373C;
    load_byte(c, A1, R(S0) + 0x388);
    R(A0) = R(S0);
    guest_call(c, 0x8001a958, 0x8005373c);
L_8005373C:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < (s32)R(V0));
    R(S2) = R(S2) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_800536D0;
L_80053754:;
    load_signed_half(c, V0, R(S3) + 0x362);
    guest_nop(c);
    R(V1) = R(V0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8005376C;
    set_reg(c, V0, R(V1) - 0x1);
    store_half(c, R(S3) + 0x362, R(V0));
L_8005376C:;
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, 0x4000000);
    load_word(c, V1, R(A0));
    set_reg(c, V0, R(V0) | 0x8000);
    set_reg(c, V1, R(V1) & R(V0));
    set_reg(c, V0, 0x4000000);
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x2000000;
        if (guest_branch(c, taken))
            goto L_80053870;
    }
    load_word(c, V0, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x1780000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80053870;
    load_word(c, V0, R(S3) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(S1) = 0;
    if (guest_branch(c, R(V0) != 0))
        goto L_80053870;
    set_reg(c, S2, 0x800d0000);
    set_reg(c, S2, R(S2) - 0x1560);
L_800537BC:;
    load_word(c, S0, R(S2));
    guest_nop(c);
    R(V0) = 0x25;
    if (guest_branch(c, R(S0) == 0))
        goto L_80053860;
    load_byte(c, V1, R(S0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x9;
        if (guest_branch(c, taken))
            goto L_80053860;
    }
    load_byte(c, V1, R(S0) + 0x38a);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x22;
        if (guest_branch(c, taken))
            goto L_80053860;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_80053860;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x17;
        if (guest_branch(c, taken))
            goto L_80053860;
    }
    load_byte(c, A0, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, V1, R(A0) & 0xff);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0xf;
        if (guest_branch(c, taken))
            goto L_80053860;
    }
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x280000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80053860;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80053860;
    R(A0) = R(S0);
    guest_call(c, 0x8004d4a4, 0x80053838);
    R(V1) = 0x800000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80053860;
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80053860;
    load_byte(c, A1, R(S0) + 0x388);
    R(A0) = R(S0);
    guest_call(c, 0x8001a958, 0x80053860);
L_80053860:;
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < 40);
    R(S2) = R(S2) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_800537BC;
L_80053870:;
    load_word(c, RA, R(SP) + 0x44);
    load_word(c, S4, R(SP) + 0x40);
    load_word(c, S3, R(SP) + 0x3c);
    load_word(c, S2, R(SP) + 0x38);
    load_word(c, S1, R(SP) + 0x34);
    load_word(c, S0, R(SP) + 0x30);
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}

bool nc_psx2_80053B74(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    set_reg(c, A1, 0);
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x1560);
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
L_80053B94:;
    load_word(c, S0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_80053BE8;
    load_word(c, V0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053BE8;
    load_signed_half(c, V0, R(S0) + 0x360);
    guest_nop(c);
    R(A1) = R(A1) + 0x1;
    if (guest_branch(c, R(V0) != R(A0)))
        goto L_80053BEC;
    R(A0) = R(S0);
    guest_call(c, 0x80045a8c, 0x80053bd0);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053BF8;
    R(A1) = R(S1);
    guest_call(c, 0x80053c10, 0x80053be0);
    guest_branch(c, true);
    goto L_80053BF8;
L_80053BE8:;
    set_reg(c, A1, R(A1) + 0x1);
L_80053BEC:;
    set_reg(c, V0, (s32)R(A1) < 40);
    R(V1) = R(V1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_80053B94;
L_80053BF8:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80053C10(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    load_word(c, V1, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x20);
    R(S1) = R(A1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053CE4;
    set_reg(c, V1, 0xfdff0000);
    set_reg(c, V1, R(V1) | 0xffff);
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x330, R(V0));
    load_word(c, V0, R(S0) + 0x2d0);
    set_reg(c, V1, 0xffffefff);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0xffffffdf);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0xfffffeff);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2d0, R(V0));
    guest_call(c, 0x80039994, 0x80053c74);
    R(A0) = R(S0);
    guest_call(c, 0x800399cc, 0x80053c7c);
    set_reg(c, A0, R(S0));
    set_reg(c, A2, 0x40);
    load_half(c, A1, R(S0) + 0x37c);
    load_half(c, A3, R(S0) + 0x380);
    set_reg(c, V0, 0x80);
    store_word(c, R(SP) + 0x10, R(V0));
    MEM_W32(R(SP) + 0x14, R(S1));
    guest_call(c, 0x800539e4, 0x80053c9c);
    load_word(c, V1, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x200);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053CC8;
    set_reg(c, V0, R(V1) >> 28);
    set_reg(c, AT, 0x80090000);
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, A1, R(AT) - 0x1118);
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x80053cc8);
L_80053CC8:;
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    set_reg(c, A1, R(S0));
    R(A2) = 0x1;
    guest_call(c, 0x8004f644, 0x80053cdc);
    guest_branch(c, true);
    goto L_80053D40;
L_80053CE4:;
    set_reg(c, V0, R(V1) & 0x200);
    R(V1) = 0xfdff0000;
    if (guest_branch(c, R(V0) == 0))
        goto L_80053D20;
    set_reg(c, V1, R(V1) | 0xffff);
    load_word(c, V0, R(S0) + 0x330);
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x330, R(V0));
    load_word(c, V0, R(S0) + 0x2d0);
    set_reg(c, V1, 0xfffffdff);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2d0, R(V0));
    guest_call(c, 0x80039994, 0x80053d18);
    R(A0) = R(S0);
    guest_call(c, 0x800399cc, 0x80053d20);
L_80053D20:;
    set_reg(c, A0, R(S0));
    set_reg(c, A2, 0x400);
    load_half(c, A1, R(A0) + 0x37e);
    load_half(c, A3, R(A0) + 0x382);
    set_reg(c, V0, 0x800);
    store_word(c, R(SP) + 0x10, R(V0));
    MEM_W32(R(SP) + 0x14, R(S1));
    guest_call(c, 0x800539e4, 0x80053d40);
L_80053D40:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80053D58(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x1c, R(RA));
    load_word(c, V0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x100);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053DE8;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x163c);
    guest_nop(c);
    load_signed_half(c, A1, R(V0) + 0x360);
    R(A2) = 0;
    guest_call(c, 0x80053964, 0x80053d94);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053DE8;
    load_word(c, V0, R(S0) + 0x2d0);
    set_reg(c, V1, 0xffffefff);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0xfffffeff);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2d0, R(V0));
    guest_call(c, 0x80045a8c, 0x80053db8);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053DE8;
    R(A1) = 0;
    guest_call(c, 0x80053c10, 0x80053dc8);
    set_reg(c, A0, R(S0));
    set_reg(c, A2, 0x40);
    load_half(c, A1, R(A0) + 0x37c);
    load_half(c, A3, R(A0) + 0x380);
    set_reg(c, V0, 0x80);
    store_word(c, R(SP) + 0x10, R(V0));
    MEM_W32(R(SP) + 0x14, 0);
    guest_call(c, 0x800539e4, 0x80053de8);
L_80053DE8:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80053DFC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x24, R(S5));
    set_reg(c, S5, R(A1));
    store_word(c, R(SP) + 0x20, R(S4));
    set_reg(c, S4, R(A2));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    load_word(c, V0, R(S0) + 0x27c);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7630);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, S3, R(V1) - R(V0));
    set_reg(c, A0, R(S3));
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7634);
    load_word(c, V0, R(S0) + 0x284);
    set_reg(c, V1, -R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, S2, R(V1) - R(V0));
    R(A1) = R(S2);
    guest_call(c, 0x80047684, 0x80053e60);
    set_reg(c, S1, R(V0) << 4);
    R(A0) = R(S0);
    guest_call(c, 0x800472d8, 0x80053e6c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, S0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(S1) < (s32)R(S0));
    R(V1) = R(S1) - R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_80053E98;
    set_reg(c, V0, 0x8000);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_80053EA8;
    }
    R(V1) = R(V1) + R(V0);
    guest_branch(c, true);
    goto L_80053EA8;
L_80053E98:;
    set_reg(c, V0, (s32)R(V1) < -32768);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_80053EA8;
    }
    set_reg(c, V1, R(V1) + R(V0));
L_80053EA8:;
    set_reg(c, A0, R(S3));
    store_word(c, R(S4), R(V1));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x763a);
    set_reg(c, A1, R(S2));
    set_reg(c, V0, R(V0) << 16);
    R(S0) = (u32)((s32)R(V0) >> 20);
    guest_call(c, 0x80047684, 0x80053ec8);
    set_reg(c, S1, R(V0) << 4);
    set_reg(c, V0, (s32)R(S1) < (s32)R(S0));
    R(V1) = R(S1) - R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_80053EF0;
    set_reg(c, V0, 0x8000);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_80053F00;
    }
    R(V1) = R(V1) + R(V0);
    guest_branch(c, true);
    goto L_80053F00;
L_80053EF0:;
    set_reg(c, V0, (s32)R(V1) < -32768);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053F00;
    set_reg(c, V1, -R(V1));
L_80053F00:;
    R(V0) = R(V1);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_80053F0C;
    set_reg(c, V0, -R(V0));
L_80053F0C:;
    store_word(c, R(S5), R(V0));
    load_word(c, RA, R(SP) + 0x28);
    load_word(c, S5, R(SP) + 0x24);
    load_word(c, S4, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80053FC0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A2, R(A0));
    load_byte(c, V1, R(A2) + 0x388);
    set_reg(c, V0, 0x16);
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x4000000;
        if (guest_branch(c, taken))
            goto L_80053FF0;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8005406C;
    }
L_80053FF0:;
    load_byte(c, V0, R(A2) + 0x38a);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80054010;
    load_byte(c, V0, R(A2) + 0x39b);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8005403C;
L_80054010:;
    load_word(c, V0, R(A2) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8005406C;
    }
    load_byte(c, V0, R(A2) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x3);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8005406C;
    }
L_8005403C:;
    load_word(c, A0, R(A2));
    set_reg(c, V1, 0x7f);
    store_byte(c, R(A2) + 0x39c, R(V1));
    store_byte(c, R(A2) + 0x38e, R(V1));
    load_word(c, V1, R(A2) + 0x330);
    set_reg(c, V0, 0x1);
    store_byte(c, R(A2) + 0x39b, R(A1));
    store_byte(c, R(A2) + 0x38a, 0);
    store_word(c, R(A2) + 0x8, R(A0));
    set_reg(c, A0, 0xffffffe7);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(A2) + 0x330, R(V1));
L_8005406C:;
    guest_return(c);
    return true;
}

bool nc_psx2_80054174(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A1, R(A0));
    load_byte(c, A0, R(A1) + 0x388);
    set_reg(c, V0, 0xd);
    set_reg(c, V1, R(A0) & 0xff);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0x15;
        if (guest_branch(c, taken))
            goto L_800541D0;
    }
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x11;
        if (guest_branch(c, taken))
            goto L_800541D0;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x1c;
        if (guest_branch(c, taken))
            goto L_800541D0;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_800541D0;
    load_half(c, V0, R(A1) + 0x118);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80054264;
    }
    load_half(c, V0, R(A1) + 0x11a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80054264;
    }
L_800541D0:;
    load_word(c, V0, R(A1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80054264;
    }
    load_byte(c, A0, R(A1) + 0x388);
    guest_nop(c);
    set_reg(c, A0, R(A0) << 3);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A0));
    load_byte(c, V0, R(AT) + 0x4a83);
    guest_nop(c);
    set_reg(c, V1, R(V0) & 0xff);
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V1));
    load_byte(c, A2, R(AT) + 0x1ae4);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(A0));
    store_byte(c, R(AT) + 0x4a83, R(V0));
    load_byte(c, V1, R(A1) + 0x388);
    set_reg(c, V0, 0x4);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80054244;
    load_half(c, V0, R(A1) + 0x10e);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80054264;
    }
L_80054244:;
    load_byte(c, V0, R(A1) + 0x388);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, V0, R(AT) + 0x4a86);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
L_80054264:;
    guest_return(c);
    return true;
}

bool nc_psx2_8005426C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_byte(c, V1, R(S0) + 0x38a);
    guest_nop(c);
    if (guest_branch(c, R(V1) != 0))
        goto L_8005429C;
    load_byte(c, V0, R(S0) + 0x39b);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800542B8;
L_8005429C:;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_8005432C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80054330;
    }
L_800542B8:;
    load_byte(c, V1, R(S0) + 0x388);
    set_reg(c, V0, 0x16);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0xd;
        if (guest_branch(c, taken))
            goto L_8005432C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x11;
        if (guest_branch(c, taken))
            goto L_8005432C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80054330;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80054300;
    }
    R(A0) = R(S0);
    guest_call(c, 0x80054174, 0x800542f4);
    set_reg(c, V0, R(V0) << 16);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8005432C;
    }
L_80054300:;
    set_reg(c, V1, 0x3);
    store_byte(c, R(S0) + 0x38a, R(V1));
    set_reg(c, V1, 0x7f);
    store_byte(c, R(S0) + 0x38e, R(V1));
    load_word(c, V1, R(S0) + 0x330);
    set_reg(c, A0, 0xffffffe7);
    store_byte(c, R(S0) + 0x39b, 0);
    store_byte(c, R(S0) + 0x39c, 0);
    set_reg(c, V1, R(V1) & R(A0));
    MEM_W32(R(S0) + 0x330, R(V1));
    guest_branch(c, true);
    goto L_80054330;
L_8005432C:;
    set_reg(c, V0, 0);
L_80054330:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80054358(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x8);
    set_reg(c, T3, R(A0));
    set_reg(c, T2, R(T3) & 0xff);
    set_reg(c, T1, R(T2) << 1);
    set_reg(c, T0, 0x800d0000);
    set_reg(c, T0, R(T0) - 0x3f86);
    set_reg(c, V0, R(T0) + 0x66);
    set_reg(c, V0, R(T1) + R(V0));
    set_reg(c, A2, R(A2) & 0xff);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(T1));
    store_half(c, R(AT) - 0x3f86, 0);
    store_half(c, R(V0), R(A2));
    set_reg(c, V0, R(T0) + 0x44);
    set_reg(c, V0, R(T1) + R(V0));
    set_reg(c, A3, R(A3) & 0xff);
    store_half(c, R(V0), R(A3));
    set_reg(c, V0, R(T0) + 0x88);
    set_reg(c, V0, R(T1) + R(V0));
    store_half(c, R(V0), R(A1));
    set_reg(c, V0, R(T0) + 0xaa);
    set_reg(c, V0, R(T1) + R(V0));
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V1, 0x100);
    store_half(c, R(V0), R(V1));
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0x10000);
    set_reg(c, V0, R(V0) & R(V1));
    load_half(c, V1, R(SP) + 0x18);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T0) - 0x22;
        if (guest_branch(c, taken))
            goto L_800543DC;
    }
    set_reg(c, V0, R(T1) + R(V0));
    store_half(c, R(V0), R(V1));
L_800543DC:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, 0x10000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80054414;
    }
    {
        const bool taken = R(T2) == R(V0);
        R(V0) = R(T0) - 0x22;
        if (guest_branch(c, taken))
            goto L_80054414;
    }
    set_reg(c, V0, R(T1) + R(V0));
    set_reg(c, V1, 0x1);
    store_half(c, R(V0), R(V1));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffa, R(V1));
L_80054414:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x10000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T3) & 0xff;
        if (guest_branch(c, taken))
            goto L_8005445C;
    }
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3f64);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(V0) + R(V1));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(A0), 0);
    load_half(c, V0, R(V1) - 0x44);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8005445C;
    }
    store_half(c, R(A0), R(V0));
L_8005445C:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_80054468(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    store_word(c, R(SP) + 0x18, R(S0));
    load_word(c, V0, R(V0));
    set_reg(c, A2, 0x80000);
    set_reg(c, A0, R(V0) & 0x10);
    set_reg(c, A1, R(V0) & 0x20);
    R(A2) = R(V0) & R(A2);
    guest_call(c, 0x800615d0, 0x80054494);
    set_reg(c, V0, 0x100);
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x4008);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4004, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ff4, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3fee, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ff0, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3fea, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3fec, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x4c20, 0);
    load_half(c, V0, R(V1));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0x10f0);
    load_word(c, A1, R(GP) + 0x244);
    set_reg(c, V0, R(V0) & 0xff67);
    store_half(c, R(V1), R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3fc8, R(A0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3fcc, R(A0));
    load_word(c, V0, R(A1));
    set_reg(c, S1, 0x10000);
    set_reg(c, V0, R(V0) & R(S1));
    R(A0) = 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80054528;
    set_reg(c, V0, 0x3);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffa, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x400a, 0);
L_80054528:;
    set_reg(c, A1, 0x15c);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x8005453c);
    set_reg(c, A0, 0x2);
    set_reg(c, A1, 0x15d);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1e);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054554);
    set_reg(c, A0, 0x3);
    set_reg(c, A1, 0x15e);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x8005456c);
    set_reg(c, A0, 0xd);
    set_reg(c, A1, 0x168);
    set_reg(c, A2, 0x1);
    set_reg(c, A3, 0x1b);
    set_reg(c, S0, 0x1);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x80054588);
    set_reg(c, A0, 0xa);
    set_reg(c, A1, 0x165);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x800545a0);
    set_reg(c, A0, 0xb);
    set_reg(c, A1, 0x166);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x800545b8);
    set_reg(c, A0, 0xc);
    set_reg(c, A1, 0x167);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x800545d0);
    set_reg(c, A0, 0x4);
    set_reg(c, A1, 0x15f);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x800545e8);
    set_reg(c, A0, 0x5);
    set_reg(c, A1, 0x160);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054600);
    set_reg(c, A0, 0x6);
    set_reg(c, A1, 0x161);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054618);
    set_reg(c, A0, 0x7);
    set_reg(c, A1, 0x162);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1e);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054630);
    set_reg(c, A0, 0x8);
    set_reg(c, A1, 0x163);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x2a);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054648);
    set_reg(c, A0, 0x9);
    set_reg(c, A1, 0x164);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054660);
    set_reg(c, A0, 0xe);
    set_reg(c, A1, 0x169);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054678);
    set_reg(c, A0, 0xf);
    set_reg(c, A1, 0x16a);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054690);
    set_reg(c, A0, 0x10);
    set_reg(c, A1, 0x169);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x800546a8);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x30);
    R(A0) = 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_80054860;
    set_reg(c, A1, 0x15c);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x800546d8);
    set_reg(c, A0, 0x2);
    set_reg(c, A1, 0x15d);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1e);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x800546f0);
    set_reg(c, A0, 0x3);
    set_reg(c, A1, 0x15e);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x80054708);
    set_reg(c, A0, 0xd);
    set_reg(c, A1, 0x168);
    set_reg(c, A2, 0x1);
    set_reg(c, A3, 0x1b);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x80054720);
    set_reg(c, A0, 0xa);
    set_reg(c, A1, 0x165);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x80054738);
    set_reg(c, A0, 0xb);
    set_reg(c, A1, 0x166);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x80054750);
    set_reg(c, A0, 0xc);
    set_reg(c, A1, 0x167);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x80054768);
    set_reg(c, A0, 0x4);
    set_reg(c, A1, 0x15f);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x80054780);
    set_reg(c, A0, 0x5);
    set_reg(c, A1, 0x160);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x80054798);
    set_reg(c, A0, 0x6);
    set_reg(c, A1, 0x161);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1f);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x800547b0);
    set_reg(c, A0, 0x7);
    set_reg(c, A1, 0x162);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x1e);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x800547c8);
    set_reg(c, A0, 0x8);
    set_reg(c, A1, 0x163);
    set_reg(c, A2, 0x4);
    set_reg(c, A3, 0x2a);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x800547e0);
    set_reg(c, A0, 0x9);
    set_reg(c, A1, 0x164);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80054358, 0x800547f8);
    set_reg(c, A0, 0xe);
    set_reg(c, A1, 0x169);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054810);
    set_reg(c, A0, 0xf);
    set_reg(c, A1, 0x16a);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054828);
    set_reg(c, A0, 0x10);
    set_reg(c, A1, 0x169);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80054358, 0x80054840);
    set_reg(c, V0, 0x3);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffa, R(V0));
    set_reg(c, V0, 0xd);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x400c, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x400a, 0);
L_80054860:;
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x163c);
    guest_nop(c);
    R(A1) = 0xffff0000;
    if (guest_branch(c, R(V1) == 0))
        goto L_8005497C;
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8200);
    if (guest_branch(c, R(V0) == 0))
        goto L_800548A0;
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) - 0x3ff8);
    MEM_W16(R(V1) + 0x35a, (u16)R(V0));
    guest_branch(c, true);
    goto L_800548C4;
L_800548A0:;
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800548C4;
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) - 0x3ffc);
    guest_nop(c);
    store_half(c, R(V1) + 0x35a, R(V0));
L_800548C4:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    R(A3) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_80054928;
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3f64);
    set_reg(c, A2, R(V1) - 0x44);
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x157c);
    set_reg(c, A1, R(V0) - 0x1c);
    set_reg(c, A0, R(V0));
L_800548FC:;
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(V1), R(V0));
    load_half(c, V0, R(A1));
    set_reg(c, A1, R(A1) + 0x2);
    set_reg(c, V1, R(V1) + 0x2);
    store_half(c, R(A2), R(V0));
    set_reg(c, V0, (s32)R(A3) < 14);
    R(A2) = R(A2) + 0x2;
    if (guest_branch(c, R(V0) != 0))
        goto L_800548FC;
L_80054928:;
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x163c);
    set_reg(c, A1, 0x800d0000);
    load_signed_half(c, A1, R(A1) - 0x400a);
    load_half(c, V0, R(V0) + 0x35a);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffc, R(V0));
    guest_call(c, 0x8003a21c, 0x80054954);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x1000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x5;
        if (guest_branch(c, taken))
            goto L_80054978;
    }
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x400c, R(V0));
L_80054978:;
    set_reg(c, A1, 0xffff0000);
L_8005497C:;
    set_reg(c, V0, 0x3c);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4000, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ffe, R(V0));
    set_reg(c, V0, 0x1000);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3eb8, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3eb0, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ea8, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) - 0x4008);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, A1, R(A1) | 0x7fff);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4002, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3ff6, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3eb6, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3eb4, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3eb2, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3eae, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3eac, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3eaa, 0);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3e9c, 0);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3ea0, 0);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3ea4, 0);
    set_reg(c, V0, R(V0) & 0xff9f);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4008, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x3fd4, R(V1));
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0x10000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
    load_word(c, V0, R(A0) + 0x4);
    set_reg(c, V1, 0xfffffdff);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V1, 0xffffffdf);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A0) + 0x4, R(V0));
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80054A74(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x20, R(S4));
    set_reg(c, S4, R(A0));
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, 0);
    store_word(c, R(SP) + 0x24, R(S5));
    set_reg(c, S5, 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, 0x10000);
    set_reg(c, S3, R(S3) | 0xad0);
    store_word(c, R(SP) + 0x2c, R(RA));
    store_word(c, R(SP) + 0x28, R(S6));
    store_word(c, R(SP) + 0x10, R(S0));
L_80054AB0:;
    set_reg(c, S0, R(S4) + R(S3));
    R(A0) = R(S0);
    guest_call(c, 0x800754ac, 0x80054abc);
    set_reg(c, A0, R(S0));
    R(A1) = 0x1;
    guest_call(c, 0x800753bc, 0x80054ac8);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_byte(c, R(AT) + 0xad4, 0);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_byte(c, R(AT) + 0xad5, 0);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_byte(c, R(AT) + 0xad6, 0);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_half(c, R(AT) + 0xae0, R(S5));
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_half(c, R(AT) + 0xae2, R(S5));
    set_reg(c, S1, R(S1) + 0x14);
    set_reg(c, S2, R(S2) + 0x1);
    R(S3) = R(S3) + 0x14;
    if (guest_branch(c, (s32)R(S2) <= 0))
        goto L_80054AB0;
    set_reg(c, S2, 0);
    set_reg(c, S6, 0x6);
    set_reg(c, S5, 0x8);
    set_reg(c, S1, R(S4));
    set_reg(c, S3, 0x10000);
    set_reg(c, S3, R(S3) | 0xaf0);
L_80054B2C:;
    set_reg(c, S0, R(S4) + R(S3));
    R(A0) = R(S0);
    guest_call(c, 0x800754ac, 0x80054b38);
    set_reg(c, A0, R(S0));
    R(A1) = 0x1;
    guest_call(c, 0x800753bc, 0x80054b44);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_byte(c, R(AT) + 0xaf4, 0);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_byte(c, R(AT) + 0xaf5, 0);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_byte(c, R(AT) + 0xaf6, 0);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_half(c, R(AT) + 0xb00, R(S6));
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S1) + R(AT));
    store_half(c, R(AT) + 0xb02, R(S5));
    set_reg(c, S1, R(S1) + 0x14);
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, (s32)R(S2) < 4);
    R(S3) = R(S3) + 0x14;
    if (guest_branch(c, R(V0) != 0))
        goto L_80054B2C;
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) - 0x4008);
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | 0x1;
        if (guest_branch(c, taken))
            goto L_80054BC0;
    }
    store_half(c, R(A0), R(V0));
    set_reg(c, V0, 0x1);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x3fa8, R(V0));
L_80054BC0:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S6, R(SP) + 0x28);
    load_word(c, S5, R(SP) + 0x24);
    load_word(c, S4, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80054FBC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x30, R(S4));
    set_reg(c, S4, R(A1));
    store_word(c, R(SP) + 0x40, R(FP));
    set_reg(c, FP, R(A2));
    set_reg(c, V0, 0x66660000);
    set_reg(c, V0, R(V0) | 0x6667);
    set_reg(c, A1, 0x10000);
    set_reg(c, A1, R(A1) | 0xaf0);
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S4) << 2);
    set_reg(c, V0, R(V0) + R(S4));
    store_word(c, R(SP) + 0x34, R(S5));
    set_reg(c, S5, R(V0) << 2);
    set_reg(c, V0, (u32)((s32)R(A0) >> 31));
    store_word(c, R(SP) + 0x2c, R(S3));
    load_word(c, S3, R(SP) + 0x58);
    set_reg(c, A1, R(S5) + R(A1));
    store_word(c, R(SP) + 0x44, R(RA));
    store_word(c, R(SP) + 0x3c, R(S7));
    store_word(c, R(SP) + 0x38, R(S6));
    store_word(c, R(SP) + 0x28, R(S2));
    store_word(c, R(SP) + 0x24, R(S1));
    store_word(c, R(SP) + 0x20, R(S0));
    store_word(c, R(SP) + 0x18, R(A3));
    set_reg(c, S2, R(S5) + R(S3));
    set_reg(c, T0, 0xe0);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S2) + R(AT));
    store_byte(c, R(AT) + 0xafd, R(T0));
    set_reg(c, T0, c->hi);
    set_reg(c, S1, (u32)((s32)R(T0) >> 2));
    set_reg(c, S1, R(S1) - R(V0));
    set_reg(c, V0, R(S1) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) - R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S2) + R(AT));
    store_byte(c, R(AT) + 0xafc, R(V0));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c2e);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S2) + R(AT));
    store_half(c, R(AT) + 0xaf8, R(FP));
    load_half(c, T0, R(SP) + 0x18);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S2) + R(AT));
    store_half(c, R(AT) + 0xafa, R(T0));
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S2) + R(AT));
    store_half(c, R(AT) + 0xafe, R(V0));
    R(A1) = R(S3) + R(A1);
    guest_call(c, 0x800752e0, 0x800550a8);
    set_reg(c, S0, 0x10000);
    set_reg(c, S0, R(S0) | 0xb40);
    set_reg(c, V0, R(S4) << 1);
    set_reg(c, V0, R(V0) + R(S4));
    set_reg(c, S7, R(V0) << 2);
    set_reg(c, S0, R(S7) + R(S0));
    set_reg(c, S0, R(S3) + R(S0));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c32);
    set_reg(c, S6, R(S3) + 0xc);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, A3, R(V0) & 0xffff);
    store_half(c, R(S3) + 0x14, R(V0));
    MEM_W32(R(SP) + 0x10, R(S6));
    guest_call(c, 0x80076ce4, 0x800550f0);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    R(A1) = R(S0);
    guest_call(c, 0x800752e0, 0x80055100);
    set_reg(c, V0, R(S1) << 1);
    set_reg(c, V0, R(V0) + R(S1));
    set_reg(c, V0, R(V0) << 1);
    R(A1) = 0x10000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800551D8;
    set_reg(c, A1, R(A1) | 0xb04);
    set_reg(c, A1, R(S5) + R(A1));
    set_reg(c, T0, 0xe0);
    set_reg(c, V1, R(S4) + 0x1);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S2) + R(AT));
    store_byte(c, R(AT) + 0xb10, R(V0));
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S2) + R(AT));
    store_byte(c, R(AT) + 0xb11, R(T0));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    set_reg(c, V1, 0x800d0000);
    load_half(c, V1, R(V1) + 0x4c2e);
    set_reg(c, V0, R(S3) + R(V0));
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(V0) + R(AT));
    store_half(c, R(AT) + 0xafe, R(V1));
    set_reg(c, V0, R(FP) - 0x7);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S2) + R(AT));
    store_half(c, R(AT) + 0xb0c, R(V0));
    load_half(c, T0, R(SP) + 0x18);
    set_reg(c, AT, 0x10000);
    set_reg(c, AT, R(S2) + R(AT));
    store_half(c, R(AT) + 0xb0e, R(T0));
    R(A1) = R(S3) + R(A1);
    guest_call(c, 0x800752e0, 0x80055190);
    set_reg(c, S0, 0x10000);
    set_reg(c, S0, R(S0) | 0xb4c);
    set_reg(c, S0, R(S7) + R(S0));
    set_reg(c, S0, R(S3) + R(S0));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c32);
    set_reg(c, A2, 0);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, A3, R(V0) & 0xffff);
    store_half(c, R(S3) + 0x14, R(V0));
    MEM_W32(R(SP) + 0x10, R(S6));
    guest_call(c, 0x80076ce4, 0x800551c8);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    R(A1) = R(S0);
    guest_call(c, 0x800752e0, 0x800551d8);
L_800551D8:;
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
    guest_return(c);
    return true;
}

bool nc_psx2_8005520C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x28, R(S4));
    set_reg(c, S4, 0x10);
    store_word(c, R(SP) + 0x2c, R(S5));
    set_reg(c, S5, 0x64);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7c20);
    set_reg(c, V0, 0x14);
    store_word(c, R(SP) + 0x3c, R(RA));
    store_word(c, R(SP) + 0x38, R(FP));
    store_word(c, R(SP) + 0x34, R(S7));
    store_word(c, R(SP) + 0x30, R(S6));
    store_word(c, R(SP) + 0x24, R(S3));
    store_word(c, R(SP) + 0x20, R(S2));
    store_word(c, R(SP) + 0x1c, R(S1));
    store_word(c, R(SP) + 0x18, R(S0));
    MEM_W32(R(SP) + 0x10, R(A0));
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80055798;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xfc0);
    set_reg(c, S6, 0x200);
    R(FP) = 0x2c;
    if (guest_branch(c, R(V0) == R(S6)))
        goto L_80055798;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, T3, 0x9);
    store_byte(c, R(V0) + 0x3, R(T3));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, S0, 0x80);
    store_byte(c, R(V0) + 0x7, R(FP));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, S3, 0xc4);
    store_byte(c, R(V0) + 0x6, R(S0));
    store_byte(c, R(V0) + 0x5, R(S0));
    store_byte(c, R(V0) + 0x4, R(S0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, S2, 0x18);
    store_half(c, R(V0) + 0x18, R(S4));
    store_half(c, R(V0) + 0x8, R(S4));
    store_half(c, R(V0) + 0x12, R(S5));
    store_half(c, R(V0) + 0xa, R(S5));
    store_half(c, R(V0) + 0x1a, R(S3));
    store_half(c, R(V0) + 0x22, R(S3));
    store_half(c, R(V0) + 0x20, R(S2));
    store_half(c, R(V0) + 0x10, R(S2));
    store_byte(c, R(V0) + 0xc, 0);
    store_byte(c, R(V0) + 0x14, 0);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, S1, 0x5f);
    store_byte(c, R(V0) + 0x24, R(S1));
    store_byte(c, R(V0) + 0x1c, R(S1));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, S7, 0x800d0000);
    set_reg(c, S7, R(S7) + 0x4c32);
    store_byte(c, R(V0) + 0x25, 0);
    store_byte(c, R(V0) + 0x15, 0);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, V0, 0x7);
    store_byte(c, R(V1) + 0x1d, R(V0));
    store_byte(c, R(V1) + 0xd, R(V0));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    load_half(c, V0, R(S7));
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(A1) + 0x16, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c3a);
    MEM_W16(R(A1) + 0xe, (u16)R(V0));
    guest_call(c, 0x800752e0, 0x80055340);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xfc0);
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    set_reg(c, A0, R(V1) + 0x1);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7c20);
    set_reg(c, V0, R(A1) + 0x28);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xee0, R(V0));
    set_reg(c, V0, 0x9);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xfc0, R(A0));
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80055494;
    R(T3) = 0x9;
    if (guest_branch(c, R(A0) == R(S6)))
        goto L_80055798;
    store_byte(c, R(A1) + 0x2b, R(T3));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    guest_nop(c);
    store_byte(c, R(V0) + 0x7, R(FP));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    guest_nop(c);
    load_byte(c, V0, R(V1) + 0x7);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2);
    store_byte(c, R(V1) + 0x7, R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    guest_nop(c);
    store_byte(c, R(V0) + 0x6, R(S0));
    store_byte(c, R(V0) + 0x5, R(S0));
    store_byte(c, R(V0) + 0x4, R(S0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    guest_nop(c);
    store_byte(c, R(V0) + 0xc, 0);
    store_byte(c, R(V0) + 0x14, 0);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    store_half(c, R(V0) + 0x18, R(S4));
    store_half(c, R(V0) + 0x8, R(S4));
    store_half(c, R(V0) + 0x12, R(S5));
    store_half(c, R(V0) + 0xa, R(S5));
    store_half(c, R(V0) + 0x1a, R(S3));
    store_half(c, R(V0) + 0x22, R(S3));
    store_half(c, R(V0) + 0x20, R(S2));
    store_half(c, R(V0) + 0x10, R(S2));
    store_byte(c, R(V1) + 0x24, R(S1));
    store_byte(c, R(V1) + 0x1c, R(S1));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, V0, 0x8);
    store_byte(c, R(V1) + 0x25, R(V0));
    store_byte(c, R(V1) + 0x15, R(V0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, V0, 0xf);
    store_byte(c, R(V1) + 0x1d, R(V0));
    store_byte(c, R(V1) + 0xd, R(V0));
    load_half(c, V0, R(S7));
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(A1) + 0x16, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c3a);
    guest_nop(c);
    store_half(c, R(A1) + 0xe, R(V0));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    guest_call(c, 0x800752e0, 0x8005546c);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xfc0);
    set_reg(c, V0, R(V0) + 0x28);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xee0, R(V0));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xfc0, R(V1));
L_80055494:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xfc0);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(S6)))
        goto L_80055798;
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3fd5);
    load_byte(c, V0, R(V1));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) + 0x1;
        if (guest_branch(c, taken))
            goto L_800554E0;
    }
    set_reg(c, V0, 0x800d0000);
    load_byte(c, V0, R(V0) - 0x3fd6);
    store_byte(c, R(V1), 0);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, AT, 0x800d0000);
    store_byte(c, R(AT) - 0x3fd6, R(V0));
    guest_branch(c, true);
    goto L_800554E4;
L_800554E0:;
    store_byte(c, R(V1), R(V0));
L_800554E4:;
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x3fd6);
    load_byte(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) < 0xa);
    R(A3) = R(S4) | 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80055504;
    store_byte(c, R(V1), 0);
L_80055504:;
    set_reg(c, T0, R(S5) + 0x5b);
    set_reg(c, T1, R(S4) | 0x7);
    set_reg(c, T2, 0x2e8b0000);
    set_reg(c, T2, R(T2) | 0xa2e9);
    set_reg(c, S3, 0x9);
    set_reg(c, S2, 0x2c);
    set_reg(c, S0, 0x80);
    set_reg(c, S1, 0x800d0000);
    set_reg(c, S1, R(S1) + 0x4c32);
    load_word(c, T3, R(SP) + 0x10);
    load_byte(c, V1, R(V1));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, A2, R(T3) - 0x5b);
    set_reg(c, A2, R(S5) - R(A2));
    set_reg(c, A0, R(V1) << 1);
    store_byte(c, R(V0) + 0x3, R(S3));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, A0, R(A0) + R(V1));
    store_byte(c, R(V0) + 0x7, R(S2));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, A0, R(A0) << 1);
    load_byte(c, V0, R(V1) + 0x7);
    set_reg(c, A1, R(A0) - 0x40);
    set_reg(c, V0, R(V0) | 0x2);
    store_byte(c, R(V1) + 0x7, R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, A0, R(A0) - 0x3a);
    store_byte(c, R(V0) + 0x6, R(S0));
    store_byte(c, R(V0) + 0x5, R(S0));
    store_byte(c, R(V0) + 0x4, R(S0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, V1, 0x58);
    store_half(c, R(V0) + 0x18, R(A3));
    store_half(c, R(V0) + 0x8, R(A3));
    store_half(c, R(V0) + 0x12, R(A2));
    store_byte(c, R(V0) + 0xc, R(A1));
    store_byte(c, R(V0) + 0x1c, R(A1));
    set_reg(c, V1, R(V1) - R(T3));
    set_reg(c, V1, R(V1) << 6);
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    nc_mult(c, R(V1), R(T2));
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V0) + 0xa, R(A2));
    store_half(c, R(V0) + 0x1a, R(T0));
    store_half(c, R(V0) + 0x22, R(T0));
    store_half(c, R(V0) + 0x20, R(T1));
    store_half(c, R(V0) + 0x10, R(T1));
    set_reg(c, V0, 0x40);
    store_byte(c, R(A1) + 0x24, R(A0));
    store_byte(c, R(A1) + 0x14, R(A0));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xee0);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    store_byte(c, R(A0) + 0x1d, R(V0));
    store_byte(c, R(A0) + 0x25, R(V0));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xee0);
    set_reg(c, T3, c->hi);
    set_reg(c, V0, (u32)((s32)R(T3) >> 4));
    set_reg(c, V0, R(V0) - R(V1));
    store_byte(c, R(A0) + 0x15, R(V0));
    store_byte(c, R(A0) + 0xd, R(V0));
    load_half(c, V0, R(S1));
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, V0, R(V0) | 0x20);
    store_half(c, R(A1) + 0x16, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c40);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    MEM_W16(R(A1) + 0xe, (u16)R(V0));
    guest_call(c, 0x800752e0, 0x80055640);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xfc0);
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    set_reg(c, A0, R(V1) + 0x1);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7c20);
    set_reg(c, V0, R(A1) + 0x28);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xee0, R(V0));
    set_reg(c, V0, 0x9);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xfc0, R(A0));
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x200;
        if (guest_branch(c, taken))
            goto L_80055798;
    }
    {
        const bool taken = R(A0) == R(V0);
        R(A0) = R(S5) + 0x60;
        if (guest_branch(c, taken))
            goto L_80055798;
    }
    store_byte(c, R(A1) + 0x2b, R(S3));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    guest_nop(c);
    store_byte(c, R(V0) + 0x7, R(S2));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    guest_nop(c);
    load_byte(c, V0, R(V1) + 0x7);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xfd);
    store_byte(c, R(V1) + 0x7, R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    guest_nop(c);
    store_byte(c, R(V0) + 0x6, R(S0));
    store_byte(c, R(V0) + 0x5, R(S0));
    store_byte(c, R(V0) + 0x4, R(S0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, V1, R(S4) | 0x8);
    store_half(c, R(V0) + 0x20, R(V1));
    store_half(c, R(V0) + 0x10, R(V1));
    store_byte(c, R(V0) + 0xc, 0);
    store_byte(c, R(V0) + 0x14, 0);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    store_half(c, R(V0) + 0x18, R(S4));
    store_half(c, R(V0) + 0x8, R(S4));
    store_half(c, R(V0) + 0x12, R(S5));
    store_half(c, R(V0) + 0xa, R(S5));
    store_half(c, R(V0) + 0x1a, R(A0));
    store_half(c, R(V0) + 0x22, R(A0));
    set_reg(c, V0, 0x5f);
    store_byte(c, R(V1) + 0x24, R(V0));
    store_byte(c, R(V1) + 0x1c, R(V0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, V0, 0x8);
    store_byte(c, R(V1) + 0x25, R(V0));
    store_byte(c, R(V1) + 0x15, R(V0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, V0, 0xf);
    store_byte(c, R(V1) + 0x1d, R(V0));
    store_byte(c, R(V1) + 0xd, R(V0));
    load_half(c, V0, R(S1));
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(A1) + 0x16, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c3a);
    guest_nop(c);
    store_half(c, R(A1) + 0xe, R(V0));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    guest_call(c, 0x800752e0, 0x80055770);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xfc0);
    set_reg(c, V0, R(V0) + 0x28);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xee0, R(V0));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xfc0, R(V1));
L_80055798:;
    load_word(c, RA, R(SP) + 0x3c);
    load_word(c, FP, R(SP) + 0x38);
    load_word(c, S7, R(SP) + 0x34);
    load_word(c, S6, R(SP) + 0x30);
    load_word(c, S5, R(SP) + 0x2c);
    load_word(c, S4, R(SP) + 0x28);
    load_word(c, S3, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_800557CC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x28, R(S6));
    set_reg(c, S6, R(A0));
    store_word(c, R(SP) + 0x2c, R(S7));
    set_reg(c, S7, R(A1));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A2));
    store_word(c, R(SP) + 0x30, R(FP));
    set_reg(c, FP, R(A3));
    set_reg(c, A0, 0x8);
    set_reg(c, A1, 0xc8);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7c20);
    set_reg(c, V0, 0x14);
    store_word(c, R(SP) + 0x34, R(RA));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    MEM_W32(R(SP) + 0x10, R(S0));
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80055AB4;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xfc0);
    set_reg(c, V0, 0x200);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x9;
        if (guest_branch(c, taken))
            goto L_80055AB4;
    }
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    guest_nop(c);
    store_byte(c, R(V1) + 0x3, R(V0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, V0, 0x2c);
    store_byte(c, R(V1) + 0x7, R(V0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    guest_nop(c);
    load_byte(c, V0, R(V1) + 0x7);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x1);
    store_byte(c, R(V1) + 0x7, R(V0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    guest_nop(c);
    load_byte(c, V0, R(V1) + 0x7);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xfd);
    store_byte(c, R(V1) + 0x7, R(V0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, V0, 0x80);
    store_byte(c, R(V1) + 0x6, R(V0));
    store_byte(c, R(V1) + 0x5, R(V0));
    store_byte(c, R(V1) + 0x4, R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, V1, 0xe0);
    store_half(c, R(V0) + 0x1a, R(V1));
    store_half(c, R(V0) + 0x22, R(V1));
    set_reg(c, V1, 0x7f);
    store_half(c, R(V0) + 0x18, R(A0));
    store_half(c, R(V0) + 0x8, R(A0));
    store_byte(c, R(V0) + 0xc, R(V1));
    store_byte(c, R(V0) + 0x1c, R(V1));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xee0);
    set_reg(c, V1, 0x88);
    store_half(c, R(V0) + 0x12, R(A1));
    store_half(c, R(V0) + 0xa, R(A1));
    store_half(c, R(V0) + 0x20, R(V1));
    store_half(c, R(V0) + 0x10, R(V1));
    store_byte(c, R(A0) + 0x24, 0);
    store_byte(c, R(A0) + 0x14, 0);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    guest_nop(c);
    store_byte(c, R(V0) + 0x15, 0);
    store_byte(c, R(V0) + 0xd, 0);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xee0);
    set_reg(c, V0, 0x17);
    store_byte(c, R(V1) + 0x25, R(V0));
    store_byte(c, R(V1) + 0x1d, R(V0));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c30);
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xee0);
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(A1) + 0x16, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x4c2c);
    MEM_W16(R(A1) + 0xe, (u16)R(V0));
    guest_call(c, 0x800752e0, 0x80055948);
    set_reg(c, S5, 0x80);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xee0);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xfc0);
    set_reg(c, V0, R(V0) + 0x28);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xee0, R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xe88);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xfc0, R(V1));
    R(S0) = R(S6) + 0x1e;
    if (guest_branch(c, R(V0) == R(S5)))
        goto L_80055AB4;
    set_reg(c, S4, 0x5);
    set_reg(c, S3, 0x28);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xf08);
    set_reg(c, S2, 0xd2);
    store_word(c, R(V0) + 0x4, R(S1));
    store_byte(c, R(V0) + 0x3, R(S4));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xf08);
    set_reg(c, S1, 0xd7);
    store_byte(c, R(V0) + 0x7, R(S3));
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xf08);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    set_reg(c, V0, 0x1e);
    store_half(c, R(A1) + 0x10, R(V0));
    store_half(c, R(A1) + 0x8, R(V0));
    store_half(c, R(A1) + 0x14, R(S0));
    store_half(c, R(A1) + 0xc, R(S0));
    store_half(c, R(A1) + 0xe, R(S2));
    store_half(c, R(A1) + 0xa, R(S2));
    store_half(c, R(A1) + 0x12, R(S1));
    MEM_W16(R(A1) + 0x16, (u16)R(S1));
    guest_call(c, 0x800752e0, 0x800559e8);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf08);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xe88);
    set_reg(c, V0, R(A0) + 0x18);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xf08, R(V0));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xe88, R(V1));
    if (guest_branch(c, R(S7) == 0))
        goto L_80055AB4;
    {
        const bool taken = R(V1) == R(S5);
        R(V1) = R(S6) + R(S7);
        if (guest_branch(c, taken))
            goto L_80055AB4;
    }
    store_word(c, R(A0) + 0x1c, R(FP));
    store_byte(c, R(A0) + 0x1b, R(S4));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xf08);
    guest_nop(c);
    store_byte(c, R(V0) + 0x7, R(S3));
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf08);
    guest_nop(c);
    load_byte(c, V0, R(A0) + 0x7);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xfd);
    store_byte(c, R(A0) + 0x7, R(V0));
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xf08);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf10);
    set_reg(c, V1, R(V1) + 0x1e);
    store_half(c, R(A1) + 0x10, R(S0));
    store_half(c, R(A1) + 0x8, R(S0));
    store_half(c, R(A1) + 0xe, R(S2));
    store_half(c, R(A1) + 0xa, R(S2));
    store_half(c, R(A1) + 0x12, R(S1));
    store_half(c, R(A1) + 0x16, R(S1));
    store_half(c, R(A1) + 0x14, R(V1));
    MEM_W16(R(A1) + 0xc, (u16)R(V1));
    guest_call(c, 0x800752e0, 0x80055a8c);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xf08);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xe88);
    set_reg(c, V0, R(V0) + 0x18);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xf08, R(V0));
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xe88, R(V1));
L_80055AB4:;
    load_word(c, RA, R(SP) + 0x34);
    load_word(c, FP, R(SP) + 0x30);
    load_word(c, S7, R(SP) + 0x2c);
    load_word(c, S6, R(SP) + 0x28);
    load_word(c, S5, R(SP) + 0x24);
    load_word(c, S4, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_80039DD0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(A0) + 0x20);
    set_reg(c, SP, R(SP) - 0x40);
    load_word(c, V1, R(V0) + 0x4);
    guest_nop(c);
    R(A2) = 0;
    if (guest_branch(c, R(V1) == 0))
        goto L_80039E58;
    R(A3) = R(SP);
    guest_branch(c, true);
    goto L_80039DF8;
L_80039DF0:;
    set_reg(c, A2, R(A2) - 0x1);
    load_word(c, V1, R(A3));
L_80039DF8:;
    set_reg(c, V0, R(A2) << 2);
    set_reg(c, A1, R(V0) + R(SP));
L_80039E00:;
    load_byte(c, V0, R(V1) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 2;
        if (guest_branch(c, taken))
            goto L_80039E18;
    }
    set_reg(c, V0, R(A0) + R(V0));
    store_word(c, R(V0) + 0x48, R(V1));
L_80039E18:;
    load_word(c, V0, R(V1) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80039E38;
    store_word(c, R(A1), R(V0));
    set_reg(c, A1, R(A1) + 0x4);
    set_reg(c, A3, R(A3) + 0x4);
    set_reg(c, A2, R(A2) + 0x1);
L_80039E38:;
    load_word(c, V1, R(V1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V1) != 0))
        goto L_80039E00;
    R(A3) = R(A3) - 0x4;
    if (guest_branch(c, R(A2) != 0))
        goto L_80039DF0;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80039E5C;
L_80039E58:;
    set_reg(c, V0, 0);
L_80039E5C:;
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_80039E68(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    R(A2) = 0;
    if (guest_branch(c, R(A1) == 0))
        goto L_80039EF0;
    R(A3) = R(SP);
    guest_branch(c, true);
    goto L_80039E88;
L_80039E7C:;
    set_reg(c, A3, R(A3) - 0x4);
    set_reg(c, A2, R(A2) - 0x1);
    load_word(c, A1, R(A3));
L_80039E88:;
    set_reg(c, V0, R(A2) << 2);
    set_reg(c, V1, R(V0) + R(SP));
L_80039E90:;
    load_word(c, V0, R(A1) + 0x38);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80039EB8;
    load_byte(c, V0, R(V0) + 0x7);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 2;
        if (guest_branch(c, taken))
            goto L_80039EB8;
    }
    set_reg(c, V0, R(V0) + R(A0));
    store_word(c, R(V0) - 0x4, R(A1));
L_80039EB8:;
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80039ED8;
    store_word(c, R(V1), R(V0));
    set_reg(c, V1, R(V1) + 0x4);
    set_reg(c, A3, R(A3) + 0x4);
    set_reg(c, A2, R(A2) + 0x1);
L_80039ED8:;
    load_word(c, A1, R(A1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(A1) != 0))
        goto L_80039E90;
    if (guest_branch(c, R(A2) != 0))
        goto L_80039E7C;
L_80039EF0:;
    set_reg(c, V0, 0);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_8003C778(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V1, R(A0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x20);
    R(SP) = R(SP) - 0x8;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C82C;
    set_reg(c, V0, 0xffffffdf);
    set_reg(c, V0, R(V1) & R(V0));
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) + 0x4bb0);
    store_word(c, R(A0) + 0x2cc, R(V0));
    load_word(c, V0, R(A1));
    guest_nop(c);
    R(V1) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_8003C82C;
    set_reg(c, T0, R(A1) + 0x8);
    set_reg(c, A3, R(A1) + 0x4);
    set_reg(c, A1, R(A3));
L_8003C7BC:;
    load_word(c, V0, R(A1));
    guest_nop(c);
    R(A2) = R(V1) << 2;
    if (guest_branch(c, R(V0) != R(A0)))
        goto L_8003C818;
    load_word(c, V0, R(A3) - 0x4);
    set_reg(c, A1, R(V1));
    set_reg(c, V0, R(V0) - 0x1);
    store_word(c, R(A3) - 0x4, R(V0));
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    R(A0) = R(A2) + R(A3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C82C;
    set_reg(c, V1, R(A2) + R(T0));
L_8003C7EC:;
    load_word(c, V0, R(V1));
    set_reg(c, V1, R(V1) + 0x4);
    set_reg(c, A1, R(A1) + 0x1);
    store_word(c, R(A0), R(V0));
    load_word(c, V0, R(A3) - 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    R(A0) = R(A0) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C7EC;
    guest_branch(c, true);
    goto L_8003C82C;
L_8003C818:;
    load_word(c, V0, R(A3) - 0x4);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    R(A1) = R(A1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C7BC;
L_8003C82C:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_8003C838(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x2c, R(RA));
    store_word(c, R(SP) + 0x28, R(S2));
    store_word(c, R(SP) + 0x24, R(S1));
    store_word(c, R(SP) + 0x20, R(S0));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x800000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C874;
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    guest_call(c, 0x8003c37c, 0x8003c874);
L_8003C874:;
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) + 0x4bb0);
    load_word(c, V0, R(V1));
    guest_nop(c);
    R(S0) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_8003C8B4;
    set_reg(c, S2, R(V1) + 0x4);
    set_reg(c, S1, R(S2));
L_8003C894:;
    load_word(c, A0, R(S1));
    R(S1) = R(S1) + 0x4;
    guest_call(c, 0x8003c37c, 0x8003c8a0);
    load_word(c, V0, R(S2) - 0x4);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C894;
L_8003C8B4:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    guest_nop(c);
    R(S0) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_8003C92C;
    set_reg(c, S2, 0x21000000);
    set_reg(c, S1, 0x800a0000);
    set_reg(c, S1, R(S1) - 0x50bc);
L_8003C8D4:;
    load_word(c, A0, R(S1));
    guest_nop(c);
    load_word(c, V1, R(A0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x20);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & R(S2);
        if (guest_branch(c, taken))
            goto L_8003C914;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C914;
    load_word(c, V0, R(A0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C914;
    guest_call(c, 0x8003c37c, 0x8003c914);
L_8003C914:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x1110);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < (s32)R(V0));
    R(S1) = R(S1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C8D4;
L_8003C92C:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x800000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C984;
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8003C984;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x163c);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003C984;
    guest_call(c, 0x8003c37c, 0x8003c984);
L_8003C984:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80045554(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x90);
    store_word(c, R(SP) + 0x74, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x88, R(FP));
    set_reg(c, FP, R(A1));
    store_word(c, R(SP) + 0x8c, R(RA));
    store_word(c, R(SP) + 0x84, R(S7));
    store_word(c, R(SP) + 0x80, R(S6));
    store_word(c, R(SP) + 0x7c, R(S5));
    store_word(c, R(SP) + 0x78, R(S4));
    store_word(c, R(SP) + 0x70, R(S2));
    store_word(c, R(SP) + 0x6c, R(S1));
    store_word(c, R(SP) + 0x68, R(S0));
    set_reg(c, A1, 0x80020000);
    set_reg(c, A1, R(A1) - 0x7a24);
    load_word(c, V0, R(A1));
    load_word(c, V1, R(A1) + 0x4);
    load_word(c, A0, R(A1) + 0x8);
    store_word(c, R(SP) + 0x30, R(V0));
    store_word(c, R(SP) + 0x34, R(V1));
    store_word(c, R(SP) + 0x38, R(A0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x3c, R(V0));
    set_reg(c, S7, 0);
    R(S6) = R(SP) + 0x10;
    guest_branch(c, true);
    goto L_800455C8;
L_800455C0:;
    set_reg(c, S7, R(S7) - 0x1);
    load_word(c, S3, R(S6) + 0x30);
L_800455C8:;
    guest_nop(c);
    load_half(c, V0, R(S3) + 0x10);
    guest_nop(c);
    store_half(c, R(SP) + 0x10, R(V0));
    load_half(c, V0, R(S3) + 0x12);
    set_reg(c, A0, R(SP) + 0x10);
    store_half(c, R(SP) + 0x12, R(V0));
    load_half(c, V0, R(S3) + 0x14);
    set_reg(c, A1, R(SP) + 0x30);
    MEM_W16(R(SP) + 0x14, (u16)R(V0));
    guest_call(c, 0x8007a1f0, 0x800455f4);
    load_half(c, V0, R(SP) + 0x10);
    guest_nop(c);
    store_half(c, R(S3) + 0x10, R(V0));
    load_half(c, V0, R(SP) + 0x12);
    guest_nop(c);
    store_half(c, R(S3) + 0x12, R(V0));
    load_half(c, V0, R(SP) + 0x14);
    MEM_W16(R(S3) + 0x14, (u16)R(V0));
    if (guest_branch(c, R(FP) == 0))
        goto L_800457AC;
    load_word(c, S5, R(S3) + 0x38);
    guest_nop(c);
    if (guest_branch(c, R(S5) == 0))
        goto L_800457AC;
    load_byte(c, V0, R(S5) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800457AC;
    set_reg(c, AT, 0x800a0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, S4, R(AT) - 0x1f28);
    load_word(c, S1, R(S5) + 0x8);
    R(S2) = 0;
    if (guest_branch(c, R(S4) == 0))
        goto L_8004573C;
    set_reg(c, S0, R(S1) + 0x14);
L_80045654:;
    load_half(c, V0, R(S1));
    guest_nop(c);
    store_half(c, R(SP) + 0x10, R(V0));
    load_half(c, V0, R(S0) - 0x12);
    guest_nop(c);
    store_half(c, R(SP) + 0x12, R(V0));
    load_half(c, V0, R(S0) - 0x10);
    guest_nop(c);
    store_half(c, R(SP) + 0x14, R(V0));
    load_half(c, V0, R(S0) - 0xc);
    guest_nop(c);
    store_half(c, R(SP) + 0x16, R(V0));
    load_half(c, V0, R(S0) - 0xa);
    guest_nop(c);
    store_half(c, R(SP) + 0x18, R(V0));
    load_half(c, V0, R(S0) - 0x8);
    guest_nop(c);
    store_half(c, R(SP) + 0x1a, R(V0));
    load_half(c, V0, R(S0) - 0x4);
    guest_nop(c);
    store_half(c, R(SP) + 0x1c, R(V0));
    load_half(c, V0, R(S0) - 0x2);
    set_reg(c, A0, R(SP) + 0x10);
    store_half(c, R(SP) + 0x1e, R(V0));
    load_half(c, V0, R(S0));
    set_reg(c, A1, R(SP) + 0x30);
    MEM_W16(R(SP) + 0x20, (u16)R(V0));
    guest_call(c, 0x8007a1f0, 0x800456c4);
    load_half(c, V0, R(SP) + 0x10);
    guest_nop(c);
    store_half(c, R(S1), R(V0));
    load_half(c, V0, R(SP) + 0x12);
    guest_nop(c);
    store_half(c, R(S0) - 0x12, R(V0));
    load_half(c, V0, R(SP) + 0x14);
    guest_nop(c);
    store_half(c, R(S0) - 0x10, R(V0));
    load_half(c, V0, R(SP) + 0x16);
    guest_nop(c);
    store_half(c, R(S0) - 0xc, R(V0));
    load_half(c, V0, R(SP) + 0x18);
    guest_nop(c);
    store_half(c, R(S0) - 0xa, R(V0));
    load_half(c, V0, R(SP) + 0x1a);
    guest_nop(c);
    store_half(c, R(S0) - 0x8, R(V0));
    load_half(c, V0, R(SP) + 0x1c);
    guest_nop(c);
    store_half(c, R(S0) - 0x4, R(V0));
    load_half(c, V0, R(SP) + 0x1e);
    set_reg(c, S2, R(S2) + 0x3);
    store_half(c, R(S0) - 0x2, R(V0));
    load_half(c, V0, R(SP) + 0x20);
    set_reg(c, S1, R(S1) + 0x18);
    store_half(c, R(S0), R(V0));
    set_reg(c, V0, (s32)R(S2) < (s32)R(S4));
    R(S0) = R(S0) + 0x18;
    if (guest_branch(c, R(V0) != 0))
        goto L_80045654;
L_8004573C:;
    load_byte(c, S4, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S2) < (s32)R(S4));
    if (guest_branch(c, R(V0) == 0))
        goto L_800457AC;
    set_reg(c, S0, R(S1) + 0x4);
L_80045754:;
    load_half(c, V0, R(S1));
    guest_nop(c);
    store_half(c, R(SP) + 0x10, R(V0));
    load_half(c, V0, R(S0) - 0x2);
    set_reg(c, A0, R(SP) + 0x10);
    store_half(c, R(SP) + 0x12, R(V0));
    load_half(c, V0, R(S0));
    set_reg(c, A1, R(SP) + 0x30);
    MEM_W16(R(SP) + 0x14, (u16)R(V0));
    guest_call(c, 0x8007a1f0, 0x8004577c);
    load_half(c, V0, R(S1));
    set_reg(c, S2, R(S2) + 0x1);
    store_half(c, R(SP) + 0x10, R(V0));
    load_half(c, V0, R(S0) - 0x2);
    set_reg(c, S1, R(S1) + 0x8);
    store_half(c, R(SP) + 0x12, R(V0));
    load_half(c, V0, R(S0));
    guest_nop(c);
    store_half(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, (s32)R(S2) < (s32)R(S4));
    R(S0) = R(S0) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80045754;
L_800457AC:;
    load_word(c, V0, R(S3) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800457C8;
    store_word(c, R(S6) + 0x30, R(V0));
    set_reg(c, S6, R(S6) + 0x4);
    set_reg(c, S7, R(S7) + 0x1);
L_800457C8:;
    load_word(c, S3, R(S3) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S3) != 0))
        goto L_800455C8;
    R(S6) = R(S6) - 0x4;
    if (guest_branch(c, R(S7) != 0))
        goto L_800455C0;
    load_word(c, RA, R(SP) + 0x8c);
    load_word(c, FP, R(SP) + 0x88);
    load_word(c, S7, R(SP) + 0x84);
    load_word(c, S6, R(SP) + 0x80);
    load_word(c, S5, R(SP) + 0x7c);
    load_word(c, S4, R(SP) + 0x78);
    load_word(c, S3, R(SP) + 0x74);
    load_word(c, S2, R(SP) + 0x70);
    load_word(c, S1, R(SP) + 0x6c);
    load_word(c, S0, R(SP) + 0x68);
    set_reg(c, SP, R(SP) + 0x90);
    guest_return(c);
    return true;
}

bool nc_psx2_80049654(CPUState *c) {
    if (c->budget <= 1)
        return false;
    R(SP) = R(SP) - 0x8;
    if (guest_branch(c, R(A1) != 0))
        goto L_80049664;
    R(V0) = R(A0);
    guest_branch(c, true);
    goto L_8004982C;
L_80049664:;
    set_reg(c, T4, 0x10000);
    set_reg(c, T3, 0);
    R(T1) = 0;
    if (guest_branch(c, (s32)R(A1) <= 0))
        goto L_80049750;
    set_reg(c, T7, 0x10000);
    set_reg(c, T6, 0xffff0000);
    set_reg(c, T5, 0);
    set_reg(c, T2, R(A3));
L_80049684:;
    load_word(c, V0, R(T2));
    guest_nop(c);
    set_reg(c, T0, R(V0) - R(A0));
    set_reg(c, T0, R(T0) & 0xffff);
    set_reg(c, V0, (s32)R(T0) < -32767);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(T0) < 32767;
        if (guest_branch(c, taken))
            goto L_800496A8;
    }
    R(T0) = R(T0) + R(T7);
    guest_branch(c, true);
    goto L_800496B4;
L_800496A8:;
    if (guest_branch(c, R(V0) != 0))
        goto L_800496B4;
    set_reg(c, T0, R(T0) + R(T6));
L_800496B4:;
    R(V0) = R(T0);
    if (guest_branch(c, (s32)R(T0) >= 0))
        goto L_800496C0;
    set_reg(c, V0, -R(V0));
L_800496C0:;
    R(V1) = R(T4);
    if (guest_branch(c, (s32)R(T4) >= 0))
        goto L_800496CC;
    set_reg(c, V1, -R(V1));
L_800496CC:;
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800496E0;
    set_reg(c, T4, R(T0));
    set_reg(c, T1, R(T3) << 1);
L_800496E0:;
    load_word(c, V0, R(T2) + 0x4);
    guest_nop(c);
    set_reg(c, T0, R(V0) - R(A0));
    set_reg(c, T0, R(T0) & 0xffff);
    set_reg(c, V0, (s32)R(T0) < -32767);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(T0) < 32767;
        if (guest_branch(c, taken))
            goto L_80049704;
    }
    R(T0) = R(T0) + R(T7);
    guest_branch(c, true);
    goto L_80049710;
L_80049704:;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049710;
    set_reg(c, T0, R(T0) + R(T6));
L_80049710:;
    R(V0) = R(T0);
    if (guest_branch(c, (s32)R(T0) >= 0))
        goto L_8004971C;
    set_reg(c, V0, -R(V0));
L_8004971C:;
    R(V1) = R(T4);
    if (guest_branch(c, (s32)R(T4) >= 0))
        goto L_80049728;
    set_reg(c, V1, -R(V1));
L_80049728:;
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004973C;
    set_reg(c, T4, R(T0));
    set_reg(c, T1, R(T5) + 0x1);
L_8004973C:;
    set_reg(c, T5, R(T5) + 0x2);
    set_reg(c, T3, R(T3) + 0x1);
    set_reg(c, V0, (s32)R(T3) < (s32)R(A1));
    R(T2) = R(T2) + 0xc;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049684;
L_80049750:;
    set_reg(c, V0, R(T1) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_800497AC;
    set_reg(c, T1, (u32)((s32)R(T1) >> 1));
    set_reg(c, V0, R(T1) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, V1, R(V0) + 0x4);
    set_reg(c, V0, R(A2) << 16);
    R(T1) = R(T1) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_80049824;
    set_reg(c, V0, (s32)R(T1) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T1) << 1;
        if (guest_branch(c, taken))
            goto L_80049794;
    }
    set_reg(c, T1, R(T1) - R(A1));
    set_reg(c, V0, R(T1) << 1);
L_80049794:;
    set_reg(c, V0, R(V0) + R(T1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, A0, R(V0));
    R(V0) = R(A2) << 16;
    guest_branch(c, true);
    goto L_800497F4;
L_800497AC:;
    set_reg(c, T1, (u32)((s32)R(T1) >> 1));
    set_reg(c, V0, R(T1) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, V1, R(V0));
    set_reg(c, V0, R(A2) << 16);
    R(T1) = R(T1) - 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_80049824;
    R(A0) = R(V1);
    if (guest_branch(c, (s32)R(T1) >= 0))
        goto L_800497DC;
    set_reg(c, T1, R(T1) + R(A1));
L_800497DC:;
    set_reg(c, V0, R(T1) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, V1, R(V0) + 0x4);
    set_reg(c, V0, R(A2) << 16);
L_800497F4:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A0) < (s32)R(V1);
        if (guest_branch(c, taken))
            goto L_80049824;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_80049818;
    }
    set_reg(c, V0, R(V1) + R(V0));
    set_reg(c, V0, R(A0) + R(V0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    R(T0) = R(V0) & 0xffff;
    guest_branch(c, true);
    goto L_80049828;
L_80049818:;
    set_reg(c, V0, R(A0) + R(V1));
    R(T0) = (u32)((s32)R(V0) >> 1);
    guest_branch(c, true);
    goto L_80049828;
L_80049824:;
    set_reg(c, T0, R(V1));
L_80049828:;
    set_reg(c, V0, R(T0));
L_8004982C:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_80049A8C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x8);
    set_reg(c, T2, R(A0));
    set_reg(c, T1, R(A1));
    R(T0) = 0;
    if (guest_branch(c, (s32)R(T1) <= 0))
        goto L_80049C24;
    set_reg(c, A3, R(T2));
L_80049AA4:;
    load_word(c, V0, R(A3) + 0x8);
    guest_nop(c);
    R(A0) = R(T0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_80049B34;
    set_reg(c, V0, (s32)R(A0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_80049AEC;
    }
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, R(V0) + R(T2));
L_80049ACC:;
    load_word(c, V0, R(V1) + 0x8);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80049AEC;
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < (s32)R(T1));
    R(V1) = R(V1) + 0xc;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049ACC;
L_80049AEC:;
    R(V0) = R(A0) << 1;
    if (guest_branch(c, R(A0) != R(T1)))
        goto L_80049AFC;
    R(V0) = R(T0);
    guest_branch(c, true);
    goto L_80049C28;
L_80049AFC:;
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(T2));
    load_word(c, V1, R(V0));
    guest_nop(c);
    store_word(c, R(A3), R(V1));
    load_word(c, V1, R(V0) + 0x4);
    guest_nop(c);
    store_word(c, R(A3) + 0x4, R(V1));
    load_word(c, V1, R(V0) + 0x8);
    guest_nop(c);
    store_word(c, R(A3) + 0x8, R(V1));
    set_reg(c, V1, 0x1);
    store_word(c, R(V0) + 0x8, R(V1));
L_80049B34:;
    set_reg(c, A0, R(T0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < (s32)R(T1));
    R(A2) = R(T0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80049B9C;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A1, R(V0) + R(T2));
L_80049B54:;
    load_word(c, V0, R(A1) + 0x8);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) << 1;
        if (guest_branch(c, taken))
            goto L_80049B8C;
    }
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(T2));
    load_word(c, V1, R(A1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80049B8C;
    set_reg(c, A2, R(A0));
L_80049B8C:;
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < (s32)R(T1));
    R(A1) = R(A1) + 0xc;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049B54;
L_80049B9C:;
    R(A1) = R(A2) << 1;
    if (guest_branch(c, R(A2) == R(T0)))
        goto L_80049C14;
    set_reg(c, A1, R(A1) + R(A2));
    set_reg(c, A1, R(A1) << 2);
    set_reg(c, A1, R(T2) + R(A1));
    load_word(c, A0, R(A1));
    load_word(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, A0, R(A0) ^ R(V0));
    store_word(c, R(A1), R(A0));
    load_word(c, V1, R(A3));
    guest_nop(c);
    set_reg(c, V1, R(V1) ^ R(A0));
    store_word(c, R(A3), R(V1));
    load_word(c, V0, R(A1));
    load_word(c, A0, R(A1) + 0x4);
    set_reg(c, V0, R(V0) ^ R(V1));
    store_word(c, R(A1), R(V0));
    load_word(c, V0, R(A3) + 0x4);
    guest_nop(c);
    set_reg(c, A0, R(A0) ^ R(V0));
    store_word(c, R(A1) + 0x4, R(A0));
    load_word(c, V1, R(A3) + 0x4);
    guest_nop(c);
    set_reg(c, V1, R(V1) ^ R(A0));
    store_word(c, R(A3) + 0x4, R(V1));
    load_word(c, V0, R(A1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) ^ R(V1));
    store_word(c, R(A1) + 0x4, R(V0));
L_80049C14:;
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    R(A3) = R(A3) + 0xc;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049AA4;
L_80049C24:;
    set_reg(c, V0, R(T1));
L_80049C28:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_8004F134(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(S0) + 0x20);
    store_word(c, R(S0) + 0x1c, R(A1));
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x40);
    guest_nop(c);
    set_reg(c, A2, R(A2) - R(V0));
    MEM_W32(R(S0) + 0x2d4, R(A2));
    if (guest_branch(c, R(A3) == 0))
        goto L_8004F19C;
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xfb0);
    guest_call(c, 0x80073dac, 0x8004f178);
    load_word(c, A0, R(S0) + 0x1c);
    set_reg(c, S0, R(V0));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8004f18c);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8004f194);
    guest_branch(c, true);
    goto L_8004F1B8;
L_8004F19C:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x1);
    store_byte(c, R(S0) + 0x38a, R(V1));
    set_reg(c, V1, 0xfffffddf);
    set_reg(c, V0, R(V0) | 0x100);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_8004F1B8:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8005162C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    set_reg(c, T2, R(A0));
    load_byte(c, V1, R(A1) + 0x4c);
    load_word(c, T4, R(SP) + 0x40);
    R(T0) = 0;
    if (guest_branch(c, R(V1) == 0))
        goto L_800516DC;
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800516DC;
    R(V0) = R(V1) << 1;
    if (guest_branch(c, R(A2) == 0))
        goto L_800516A4;
    set_reg(c, A0, R(T2) + R(V0));
    load_signed_half(c, V0, R(A0) + 0x10a);
    guest_nop(c);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, R(V0) & R(T4));
    {
        const bool taken = R(V0) != 0;
        R(V0) = ~(0 | R(A3));
        if (guest_branch(c, taken))
            goto L_800516D8;
    }
    set_reg(c, V0, R(V1) & R(V0));
    store_half(c, R(A0) + 0x10a, R(V0));
    load_byte(c, V1, R(A1) + 0x4c);
    guest_nop(c);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V1, R(T2) + R(V1));
    load_half(c, V0, R(V1) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(A2));
    MEM_W16(R(V1) + 0x10a, (u16)R(V0));
    guest_branch(c, true);
    goto L_800516D8;
L_800516A4:;
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V1, R(T2) + R(V1));
    load_half(c, V0, R(V1) + 0x10a);
    set_reg(c, A0, ~(0 | R(A3)));
    set_reg(c, V0, R(V0) & R(A0));
    store_half(c, R(V1) + 0x10a, R(V0));
    load_byte(c, V0, R(A1) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(T2) + R(V0));
    load_half(c, V1, R(V0) + 0x10a);
    guest_nop(c);
    store_half(c, R(V0) + 0x10a, R(V1));
L_800516D8:;
    load_word(c, A1, R(A1) + 0x4);
L_800516DC:;
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_800517D0;
    R(T3) = ~(0 | R(A3));
    if (guest_branch(c, R(T0) == 0))
        goto L_80051704;
    set_reg(c, T0, R(T0) - 0x1);
L_800516F4:;
    set_reg(c, V0, R(T0) << 2);
    set_reg(c, V0, R(V0) + R(SP));
    load_word(c, A1, R(V0));
    set_reg(c, T3, ~(0 | R(A3)));
L_80051704:;
    set_reg(c, V0, R(T0) << 2);
    set_reg(c, T1, R(V0) + R(SP));
L_8005170C:;
    load_byte(c, V0, R(A1) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8005179C;
    R(V1) = R(V0) << 1;
    if (guest_branch(c, R(A2) == 0))
        goto L_8005176C;
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(T2) + R(V0));
    load_signed_half(c, V0, R(A0) + 0x10a);
    guest_nop(c);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, R(V0) & R(T4));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & R(T3);
        if (guest_branch(c, taken))
            goto L_8005179C;
    }
    store_half(c, R(A0) + 0x10a, R(V0));
    load_byte(c, V1, R(A1) + 0x4c);
    guest_nop(c);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V1, R(T2) + R(V1));
    load_half(c, V0, R(V1) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(A2));
    MEM_W16(R(V1) + 0x10a, (u16)R(V0));
    guest_branch(c, true);
    goto L_8005179C;
L_8005176C:;
    set_reg(c, V1, R(T2) + R(V1));
    load_half(c, V0, R(V1) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(T3));
    store_half(c, R(V1) + 0x10a, R(V0));
    load_byte(c, V0, R(A1) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(T2) + R(V0));
    load_half(c, V1, R(V0) + 0x10a);
    guest_nop(c);
    store_half(c, R(V0) + 0x10a, R(V1));
L_8005179C:;
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800517B8;
    store_word(c, R(T1), R(V0));
    set_reg(c, T1, R(T1) + 0x4);
    set_reg(c, T0, R(T0) + 0x1);
L_800517B8:;
    load_word(c, A1, R(A1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(A1) != 0))
        goto L_8005170C;
    {
        const bool taken = R(T0) != 0;
        R(T0) = R(T0) - 0x1;
        if (guest_branch(c, taken))
            goto L_800516F4;
    }
L_800517D0:;
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80052D78(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, S1, R(A0));
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V1, 0xc0000000);
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S3));
    store_word(c, R(SP) + 0x20, R(S2));
    store_word(c, R(SP) + 0x18, R(S0));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) | 0x9840);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x3000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052EC8;
    load_word(c, V0, R(A0) + 0x4);
    set_reg(c, V1, R(V1) | 0x40);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x1780000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052EC8;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80052EC8;
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) + 0x4284);
    load_word(c, V0, R(V1));
    guest_nop(c);
    R(S0) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80052EC8;
    set_reg(c, S3, 0x80090000);
    set_reg(c, S3, R(S3) - 0x7c40);
    set_reg(c, S2, R(V1) + 0x4);
L_80052DFC:;
    load_signed_half(c, V1, R(S1) + 0x360);
    load_signed_half(c, V0, R(S2));
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80052EB0;
    load_word(c, A1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x14;
        if (guest_branch(c, taken))
            goto L_80052E70;
    }
    set_reg(c, V1, 0x80090000);
    load_signed_half(c, V1, R(V1) - 0x1164);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x6;
        if (guest_branch(c, taken))
            goto L_80052E74;
    }
    set_reg(c, V0, 0x7);
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0xe9c, R(V0));
    load_word(c, V0, R(A1) + 0x4);
    set_reg(c, V1, 0x2000000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A1) + 0x4, R(V0));
    set_reg(c, V0, 0x1e);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7c30, R(V0));
    R(A0) = R(S1);
    guest_branch(c, true);
    goto L_80052EA8;
L_80052E70:;
    set_reg(c, V0, 0x6);
L_80052E74:;
    set_reg(c, AT, 0x80090000);
    store_word(c, R(AT) - 0x10d0, R(V0));
    R(A0) = R(S3) + 0x48;
    guest_call(c, 0x80063548, 0x80052e84);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10d0);
    set_reg(c, A1, 0x10);
    set_reg(c, A0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) << 2);
    R(A0) = R(A0) + R(S3);
    guest_call(c, 0x80063058, 0x80052ea4);
    set_reg(c, A0, R(S1));
L_80052EA8:;
    guest_call(c, 0x8004d1d0, 0x80052eb0);
L_80052EB0:;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x4284);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < (s32)R(V0));
    R(S2) = R(S2) + 0x2;
    if (guest_branch(c, R(V0) != 0))
        goto L_80052DFC;
L_80052EC8:;
    load_word(c, RA, R(SP) + 0x28);
    load_word(c, S3, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_8003AC60(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x50);
    store_word(c, R(SP) + 0x38, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x48, R(RA));
    store_word(c, R(SP) + 0x44, R(S3));
    store_word(c, R(SP) + 0x40, R(S2));
    store_word(c, R(SP) + 0x3c, R(S1));
    load_word(c, V0, R(S0) + 0x2c);
    set_reg(c, S3, 0x40000000);
    set_reg(c, V0, R(V0) & R(S3));
    R(A2) = R(SP) + 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AEB0;
    load_half(c, V0, R(S0) + 0x1e);
    load_signed_half(c, V1, R(S0) + 0x1a);
    load_signed_half(c, A0, R(S0) + 0x18);
    load_signed_half(c, A1, R(S0) + 0x1c);
    set_reg(c, V0, R(V0) + 0x30);
    store_half(c, R(S0) + 0x1e, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 21));
    set_reg(c, V0, R(V1) + R(V0));
    set_reg(c, V1, -R(V1));
    set_reg(c, S2, R(V1) + 0x10);
    store_half(c, R(S0) + 0x1a, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, -R(V0));
    set_reg(c, S1, R(V0) + 0x10);
    R(A0) = -R(A0);
    guest_call(c, 0x80024b70, 0x8003acd8);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AEA0;
    load_word(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AD7C;
    load_signed_half(c, V1, R(SP) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V1));
    R(A0) = R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AD7C;
    set_reg(c, V0, (s32)R(V1) < (s32)R(S1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = -R(A0);
        if (guest_branch(c, taken))
            goto L_8003AD7C;
    }
    load_half(c, V1, R(S0) + 0x34);
    guest_nop(c);
    MEM_W16(R(S0) + 0x1a, (u16)R(V0));
    if (guest_branch(c, R(V1) != 0))
        goto L_8003AD38;
    load_half(c, V0, R(S0) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    R(V0) = (u32)((s32)R(V0) >> 17);
    guest_branch(c, true);
    goto L_8003AD48;
L_8003AD38:;
    load_half(c, V0, R(S0) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
L_8003AD48:;
    set_reg(c, V0, -R(V0));
    store_half(c, R(S0) + 0x1e, R(V0));
    load_half(c, V0, R(S0) + 0x34);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S0) + 0x34, R(V0));
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x40000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AEB0;
    load_word(c, V0, R(S0) + 0x2c);
    R(V0) = R(V0) | R(V1);
    guest_branch(c, true);
    goto L_8003AEAC;
L_8003AD7C:;
    load_word(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003AE18;
    load_signed_half(c, V1, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V1));
    R(A0) = R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AE18;
    set_reg(c, V0, (s32)R(V1) < (s32)R(S1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = -R(A0);
        if (guest_branch(c, taken))
            goto L_8003AE18;
    }
    load_half(c, V1, R(S0) + 0x34);
    guest_nop(c);
    MEM_W16(R(S0) + 0x1a, (u16)R(V0));
    if (guest_branch(c, R(V1) != 0))
        goto L_8003ADD4;
    load_half(c, V0, R(S0) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    R(V0) = (u32)((s32)R(V0) >> 17);
    guest_branch(c, true);
    goto L_8003ADE4;
L_8003ADD4:;
    load_half(c, V0, R(S0) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
L_8003ADE4:;
    set_reg(c, V0, -R(V0));
    store_half(c, R(S0) + 0x1e, R(V0));
    load_half(c, V0, R(S0) + 0x34);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S0) + 0x34, R(V0));
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x40000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AEB0;
    load_word(c, V0, R(S0) + 0x2c);
    R(V0) = R(V0) | R(V1);
    guest_branch(c, true);
    goto L_8003AEAC;
L_8003AE18:;
    load_half(c, A0, R(S0) + 0x36);
    guest_nop(c);
    set_reg(c, V1, R(A0) & 0xffff);
    set_reg(c, V0, (s32)R(S2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(V1) < (s32)R(S1);
        if (guest_branch(c, taken))
            goto L_8003AEB0;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = -R(A0);
        if (guest_branch(c, taken))
            goto L_8003AEB0;
    }
    load_half(c, V1, R(S0) + 0x34);
    guest_nop(c);
    MEM_W16(R(S0) + 0x1a, (u16)R(V0));
    if (guest_branch(c, R(V1) != 0))
        goto L_8003AE5C;
    load_half(c, V0, R(S0) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    R(V0) = (u32)((s32)R(V0) >> 17);
    guest_branch(c, true);
    goto L_8003AE6C;
L_8003AE5C:;
    load_half(c, V0, R(S0) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
L_8003AE6C:;
    set_reg(c, V0, -R(V0));
    store_half(c, R(S0) + 0x1e, R(V0));
    load_half(c, V0, R(S0) + 0x34);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S0) + 0x34, R(V0));
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x40000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003AEB0;
    load_word(c, V0, R(S0) + 0x2c);
    R(V0) = R(V0) | R(V1);
    guest_branch(c, true);
    goto L_8003AEAC;
L_8003AEA0:;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(S3));
L_8003AEAC:;
    store_word(c, R(S0) + 0x2c, R(V0));
L_8003AEB0:;
    load_word(c, RA, R(SP) + 0x48);
    load_word(c, S3, R(SP) + 0x44);
    load_word(c, S2, R(SP) + 0x40);
    load_word(c, S1, R(SP) + 0x3c);
    load_word(c, S0, R(SP) + 0x38);
    set_reg(c, SP, R(SP) + 0x50);
    guest_return(c);
    return true;
}

bool nc_psx2_8003D8AC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x1630);
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x40, R(S4));
    set_reg(c, S4, R(A0));
    store_word(c, R(SP) + 0x44, R(RA));
    store_word(c, R(SP) + 0x3c, R(S3));
    store_word(c, R(SP) + 0x38, R(S2));
    store_word(c, R(SP) + 0x34, R(S1));
    store_word(c, R(SP) + 0x30, R(S0));
    R(A0) = R(V0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D910;
    R(S2) = R(A0) - 0x1;
    guest_branch(c, true);
    goto L_8003D914;
L_8003D8E4:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 15));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V1, R(AT) - 0x57b8);
    guest_nop(c);
    store_half(c, R(S4), R(V1));
    set_reg(c, AT, 0x80090000);
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, V0, R(AT) + 0x191c);
    guest_branch(c, true);
    goto L_8003DA20;
L_8003D910:;
    set_reg(c, S2, 0x13);
L_8003D914:;
    set_reg(c, S0, R(S2) << 16);
    set_reg(c, V1, (u32)((s32)R(S0) >> 16));
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8003DA1C;
    set_reg(c, S3, R(V0));
L_8003D930:;
    set_reg(c, S0, (u32)((s32)R(S0) >> 15));
    set_reg(c, AT, 0x80090000);
    set_reg(c, AT, R(AT) + R(S0));
    load_signed_half(c, S1, R(AT) + 0x191c);
    set_reg(c, A1, R(SP) + 0x10);
    R(A0) = R(S1);
    guest_call(c, 0x8001fbc8, 0x8003d94c);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(S0));
    load_signed_half(c, V0, R(AT) - 0x57b8);
    guest_nop(c);
    R(S0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003D98C;
    set_reg(c, V0, R(S1) << 3);
    set_reg(c, V0, R(V0) + R(S1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    load_half(c, A3, R(SP) + 0x1a);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    R(V1) = 0x8000000;
    guest_branch(c, true);
    goto L_8003D9B0;
L_8003D98C:;
    set_reg(c, V0, R(S1) << 3);
    set_reg(c, V0, R(V0) + R(S1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    load_half(c, A3, R(SP) + 0x18);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x40000000);
L_8003D9B0:;
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) << 16;
        if (guest_branch(c, taken))
            goto L_8003DA0C;
    }
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, A3, R(A3) << 16);
    set_reg(c, A3, (u32)((s32)R(A3) >> 16));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xf38);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    set_reg(c, V1, R(V1) + R(V0));
    load_signed_half(c, A1, R(V1) + 0xa);
    load_signed_half(c, A2, R(V1) + 0xc);
    R(A1) = -R(A1);
    guest_call(c, 0x8004157c, 0x8003d9f8);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) << 16;
        if (guest_branch(c, taken))
            goto L_8003D8E4;
    }
    R(S2) = R(S2) - 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003DA0C;
    set_reg(c, S2, 0x13);
L_8003DA0C:;
    set_reg(c, S0, R(S2) << 16);
    set_reg(c, V0, (u32)((s32)R(S0) >> 16));
    if (guest_branch(c, R(V0) != R(S3)))
        goto L_8003D930;
L_8003DA1C:;
    set_reg(c, V0, 0xffffffff);
L_8003DA20:;
    load_word(c, RA, R(SP) + 0x44);
    load_word(c, S4, R(SP) + 0x40);
    load_word(c, S3, R(SP) + 0x3c);
    load_word(c, S2, R(SP) + 0x38);
    load_word(c, S1, R(SP) + 0x34);
    load_word(c, S0, R(SP) + 0x30);
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}

bool nc_psx2_8003F55C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x30, R(S6));
    set_reg(c, S6, R(A0));
    store_word(c, R(SP) + 0x3c, R(RA));
    store_word(c, R(SP) + 0x38, R(FP));
    store_word(c, R(SP) + 0x34, R(S7));
    store_word(c, R(SP) + 0x2c, R(S5));
    store_word(c, R(SP) + 0x28, R(S4));
    store_word(c, R(SP) + 0x24, R(S3));
    store_word(c, R(SP) + 0x20, R(S2));
    store_word(c, R(SP) + 0x1c, R(S1));
    store_word(c, R(SP) + 0x18, R(S0));
    store_word(c, R(SP) + 0x10, R(A1));
    load_signed_half(c, S5, R(S6));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x74);
    load_signed_half(c, S4, R(S6) + 0x4);
    set_reg(c, V1, R(S5));
    R(A0) = R(V0) + 0x4;
    if (guest_branch(c, (s32)R(S5) >= 0))
        goto L_8003F5B0;
    set_reg(c, V1, R(S5) + 0x1ff);
L_8003F5B0:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 9));
    R(V0) = R(S4);
    if (guest_branch(c, (s32)R(S4) >= 0))
        goto L_8003F5C0;
    set_reg(c, V0, R(S4) + 0x1ff);
L_8003F5C0:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V0, R(V0) << 6);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    load_half(c, V0, R(V0));
    store_word(c, R(GP) + 0x398, 0);
    store_word(c, R(GP) + 0x360, 0);
    set_reg(c, S1, R(A0) + R(V0));
    load_half(c, S0, R(S1));
    set_reg(c, V0, 0xffff);
    R(S3) = R(S1) + 0x2;
    if (guest_branch(c, R(S0) == R(V0)))
        goto L_8003F6E0;
    set_reg(c, S7, 0xffff);
    set_reg(c, FP, 0xffffffdf);
L_8003F5FC:;
    set_reg(c, A0, 0x20000);
    set_reg(c, V0, R(S0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, S2, R(V0) << 2);
    set_reg(c, V1, R(S2) + R(V1));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) | 0x20);
    set_reg(c, V0, R(V0) & R(A0));
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F6C8;
    set_reg(c, A1, R(S5));
    load_signed_half(c, A3, R(S6) + 0x2);
    R(A2) = R(S4);
    guest_call(c, 0x8003fab8, 0x8003f63c);
    set_reg(c, V0, R(V0) & 0xffff);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003F6A8;
    load_word(c, A1, R(SP) + 0x10);
    R(A0) = R(S0);
    guest_call(c, 0x8001fbc8, 0x8003f654);
    load_half(c, S0, R(S1));
    guest_nop(c);
    R(S1) = R(S1) + 0x2;
    if (guest_branch(c, R(S0) == R(S7)))
        goto L_8003F6A0;
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf38);
    set_reg(c, A1, 0xffff);
L_8003F670:;
    set_reg(c, V0, R(S0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A0));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(FP));
    store_word(c, R(V0), R(V1));
    load_half(c, S0, R(S1));
    guest_nop(c);
    R(S1) = R(S1) + 0x2;
    if (guest_branch(c, R(S0) != R(A1)))
        goto L_8003F670;
L_8003F6A0:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8003F72C;
L_8003F6A8:;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    guest_nop(c);
    set_reg(c, V1, R(S2) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x20);
    store_word(c, R(V1), R(V0));
L_8003F6C8:;
    load_half(c, S0, R(S3));
    guest_nop(c);
    R(S3) = R(S3) + 0x2;
    if (guest_branch(c, R(S0) != R(S7)))
        goto L_8003F5FC;
    load_half(c, S0, R(S1));
    set_reg(c, V0, 0xffff);
L_8003F6E0:;
    R(S1) = R(S1) + 0x2;
    if (guest_branch(c, R(S0) == R(V0)))
        goto L_8003F728;
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf38);
    set_reg(c, A2, 0xffffffdf);
    set_reg(c, A1, 0xffff);
L_8003F6F8:;
    set_reg(c, V0, R(S0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A0));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(A2));
    store_word(c, R(V0), R(V1));
    load_half(c, S0, R(S1));
    guest_nop(c);
    R(S1) = R(S1) + 0x2;
    if (guest_branch(c, R(S0) != R(A1)))
        goto L_8003F6F8;
L_8003F728:;
    set_reg(c, V0, 0);
L_8003F72C:;
    load_word(c, RA, R(SP) + 0x3c);
    load_word(c, FP, R(SP) + 0x38);
    load_word(c, S7, R(SP) + 0x34);
    load_word(c, S6, R(SP) + 0x30);
    load_word(c, S5, R(SP) + 0x2c);
    load_word(c, S4, R(SP) + 0x28);
    load_word(c, S3, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_8003F760(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x60);
    store_word(c, R(SP) + 0x58, R(FP));
    set_reg(c, FP, R(A0));
    store_word(c, R(SP) + 0x5c, R(RA));
    store_word(c, R(SP) + 0x54, R(S7));
    store_word(c, R(SP) + 0x50, R(S6));
    store_word(c, R(SP) + 0x4c, R(S5));
    store_word(c, R(SP) + 0x48, R(S4));
    store_word(c, R(SP) + 0x44, R(S3));
    store_word(c, R(SP) + 0x40, R(S2));
    store_word(c, R(SP) + 0x3c, R(S1));
    store_word(c, R(SP) + 0x38, R(S0));
    load_signed_half(c, A2, R(FP));
    load_signed_half(c, V1, R(A1));
    load_signed_half(c, A0, R(FP) + 0x4);
    set_reg(c, V0, 0x1);
    store_word(c, R(GP) + 0x360, R(V0));
    load_signed_half(c, V0, R(A1) + 0x4);
    store_word(c, R(GP) + 0x398, 0);
    store_word(c, R(GP) + 0x2e4, R(A1));
    set_reg(c, S3, R(A0) - R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x74);
    set_reg(c, S4, R(A2) - R(V1));
    set_reg(c, V0, R(V0) + 0x4);
    store_word(c, R(SP) + 0x18, R(V0));
    load_signed_half(c, T1, R(FP) + 0x2);
    set_reg(c, V1, R(S4));
    MEM_W32(R(SP) + 0x10, R(T1));
    if (guest_branch(c, (s32)R(S4) >= 0))
        goto L_8003F7DC;
    set_reg(c, V1, R(S4) + 0x1ff);
L_8003F7DC:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 9));
    R(V0) = R(S3);
    if (guest_branch(c, (s32)R(S3) >= 0))
        goto L_8003F7EC;
    set_reg(c, V0, R(S3) + 0x1ff);
L_8003F7EC:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V0, R(V0) << 6);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, T1, R(SP) + 0x18);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, S0, R(T1) + R(V0));
    load_half(c, A0, R(S0));
    set_reg(c, V0, 0xffff);
    R(S1) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(V0)))
        goto L_8003F89C;
    set_reg(c, S5, 0x20000);
    set_reg(c, S5, R(S5) | 0x20);
    set_reg(c, S6, 0xffff);
L_8003F82C:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, S2, R(V0) << 2);
    set_reg(c, V1, R(S2) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S5));
    R(A1) = R(S4);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F884;
    load_word(c, A3, R(SP) + 0x10);
    R(A2) = R(S3);
    guest_call(c, 0x8003fab8, 0x8003f864);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    guest_nop(c);
    set_reg(c, V1, R(S2) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x20);
    store_word(c, R(V1), R(V0));
L_8003F884:;
    load_half(c, A0, R(S1));
    guest_nop(c);
    R(S1) = R(S1) + 0x2;
    if (guest_branch(c, R(A0) != R(S6)))
        goto L_8003F82C;
    load_half(c, A0, R(S0));
    set_reg(c, V0, 0xffff);
L_8003F89C:;
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(V0)))
        goto L_8003F8E4;
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xf38);
    set_reg(c, A3, 0xffffffdf);
    set_reg(c, A2, 0xffff);
L_8003F8B4:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(A3));
    store_word(c, R(V0), R(V1));
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(A2)))
        goto L_8003F8B4;
L_8003F8E4:;
    load_word(c, V1, R(GP) + 0x398);
    guest_nop(c);
    R(S6) = 0;
    if (guest_branch(c, R(V1) == 0))
        goto L_8003FA80;
    load_word(c, V0, R(GP) + 0x2e4);
    store_word(c, R(GP) + 0x360, 0);
    store_half(c, R(V0) + 0x4, 0);
    MEM_W16(R(V0), (u16)0);
    if (guest_branch(c, (s32)R(V1) <= 0))
        goto L_8003FA78;
    set_reg(c, T0, 0xffff);
    set_reg(c, T1, 0x20000);
    set_reg(c, T1, R(T1) | 0x20);
    store_word(c, R(SP) + 0x20, R(T1));
    set_reg(c, S2, 0x800d0000);
    set_reg(c, S2, R(S2) - 0x5c94);
    set_reg(c, S5, R(S2) - 0x8);
L_8003F924:;
    load_signed_half(c, A1, R(FP));
    load_word(c, V1, R(S5));
    load_signed_half(c, A0, R(FP) + 0x4);
    load_word(c, V0, R(S2));
    set_reg(c, S4, R(A1) - R(V1));
    set_reg(c, S3, R(A0) - R(V0));
    R(V0) = R(S4);
    if (guest_branch(c, (s32)R(S4) >= 0))
        goto L_8003F948;
    set_reg(c, V0, R(S4) + 0x1ff);
L_8003F948:;
    set_reg(c, V1, (u32)((s32)R(V0) >> 9));
    R(V0) = R(S3);
    if (guest_branch(c, (s32)R(S3) >= 0))
        goto L_8003F958;
    set_reg(c, V0, R(S3) + 0x1ff);
L_8003F958:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V0, R(V0) << 6);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, T1, R(SP) + 0x18);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, S0, R(T1) + R(V0));
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S1) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T0)))
        goto L_8003F9F8;
    set_reg(c, S7, 0xffff);
L_8003F990:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    load_word(c, T1, R(SP) + 0x20);
    set_reg(c, A1, R(V0) + R(V1));
    load_word(c, V1, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(T1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | 0x20;
        if (guest_branch(c, taken))
            goto L_8003F9E8;
    }
    store_word(c, R(A1), R(V0));
    set_reg(c, A1, R(S4));
    load_word(c, A3, R(SP) + 0x10);
    set_reg(c, A2, R(S3));
    MEM_W32(R(SP) + 0x30, R(T0));
    guest_call(c, 0x8003fab8, 0x8003f9d8);
    set_reg(c, V0, R(V0) & 0xffff);
    load_word(c, T0, R(SP) + 0x30);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003FA14;
L_8003F9E8:;
    load_half(c, A0, R(S1));
    guest_nop(c);
    R(S1) = R(S1) + 0x2;
    if (guest_branch(c, R(A0) != R(S7)))
        goto L_8003F990;
L_8003F9F8:;
    load_word(c, V0, R(GP) + 0x2e4);
    load_word(c, V1, R(S5));
    guest_nop(c);
    store_half(c, R(V0), R(V1));
    load_word(c, V1, R(S2));
    guest_nop(c);
    store_half(c, R(V0) + 0x4, R(V1));
L_8003FA14:;
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T0)))
        goto L_8003FA60;
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xf38);
    set_reg(c, A2, 0xffff);
L_8003FA30:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    load_word(c, V1, R(V0));
    set_reg(c, T1, 0xffffffdf);
    set_reg(c, V1, R(V1) & R(T1));
    store_word(c, R(V0), R(V1));
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(A2)))
        goto L_8003FA30;
L_8003FA60:;
    set_reg(c, S2, R(S2) + 0x10);
    load_word(c, V0, R(GP) + 0x398);
    set_reg(c, S6, R(S6) + 0x1);
    set_reg(c, V0, (s32)R(S6) < (s32)R(V0));
    R(S5) = R(S5) + 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003F924;
L_8003FA78:;
    R(V0) = 0x2;
    guest_branch(c, true);
    goto L_8003FA84;
L_8003FA80:;
    set_reg(c, V0, 0);
L_8003FA84:;
    load_word(c, RA, R(SP) + 0x5c);
    load_word(c, FP, R(SP) + 0x58);
    load_word(c, S7, R(SP) + 0x54);
    load_word(c, S6, R(SP) + 0x50);
    load_word(c, S5, R(SP) + 0x4c);
    load_word(c, S4, R(SP) + 0x48);
    load_word(c, S3, R(SP) + 0x44);
    load_word(c, S2, R(SP) + 0x40);
    load_word(c, S1, R(SP) + 0x3c);
    load_word(c, S0, R(SP) + 0x38);
    set_reg(c, SP, R(SP) + 0x60);
    guest_return(c);
    return true;
}

bool nc_psx2_8004011C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x20, R(S4));
    set_reg(c, S4, R(A1));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A2));
    set_reg(c, V0, R(S2) << 16);
    store_word(c, R(SP) + 0x2c, R(S7));
    set_reg(c, S7, R(V0) + 0x2);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, 0x88880000);
    set_reg(c, A2, R(V0) + 0x4);
    set_reg(c, V0, R(S2) << 3);
    set_reg(c, V0, R(V0) + R(S2));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x28, R(S6));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, T8, R(V1) + R(V0));
    load_word(c, V0, R(T8) + 0x4);
    set_reg(c, S3, R(S3) | 0x8888);
    store_word(c, R(SP) + 0x8, R(V1));
    set_reg(c, S5, R(V0) & 0xf);
L_80040184:;
    load_word(c, A1, R(S1));
    load_word(c, T9, R(S1) + 0x8);
    load_word(c, T7, R(S1) + 0x4);
    load_signed_half(c, V0, R(T8) + 0xe);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x20);
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    R(S1) = R(S1) + 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_80040730;
    load_signed_half(c, V0, R(T8) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x20);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80040730;
    load_signed_half(c, V0, R(T8) + 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x20);
    set_reg(c, V0, (s32)R(T9) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80040730;
    load_signed_half(c, V0, R(T8) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x20);
    set_reg(c, V0, (s32)R(V0) < (s32)R(T9));
    if (guest_branch(c, R(V0) != 0))
        goto L_80040730;
    set_reg(c, S0, 0);
    load_word(c, T2, R(T8) + 0x1c);
    load_word(c, T4, R(T8) + 0x18);
    load_signed_half(c, T3, R(T2) + 0x2);
    load_signed_half(c, V0, R(T2));
    set_reg(c, T2, R(T2) + 0x4);
    R(T0) = -R(V0);
    if (guest_branch(c, R(S5) == 0))
        goto L_80040730;
L_80040210:;
    load_signed_half(c, V1, R(T2));
    load_word(c, V0, R(T8));
    load_signed_half(c, T6, R(T2) + 0x2);
    set_reg(c, V0, R(V0) & 0x800);
    R(T5) = -R(V1);
    if (guest_branch(c, R(V0) != 0))
        goto L_80040248;
    set_reg(c, V0, R(T4) & 0x7);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(T5) < (s32)R(T0);
        if (guest_branch(c, taken))
            goto L_8004024C;
    }
    set_reg(c, V0, R(T4) & 0x8);
    if (guest_branch(c, R(V0) != 0))
        goto L_800406FC;
    R(T2) = R(T2) + 0xa;
    guest_branch(c, true);
    goto L_80040718;
L_80040248:;
    set_reg(c, V0, (s32)R(T5) < (s32)R(T0));
L_8004024C:;
    R(A3) = R(T5) - 0x20;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004025C;
    R(T1) = R(T0) + 0x20;
    guest_branch(c, true);
    goto L_80040264;
L_8004025C:;
    set_reg(c, T1, R(T5) + 0x20);
    set_reg(c, A3, R(T0) - 0x20);
L_80040264:;
    set_reg(c, V0, (s32)R(T6) < (s32)R(T3));
    R(V1) = R(T6) - 0x20;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040278;
    R(A0) = R(T3) + 0x20;
    guest_branch(c, true);
    goto L_80040280;
L_80040278:;
    set_reg(c, A0, R(T6) + 0x20);
    set_reg(c, V1, R(T3) - 0x20);
L_80040280:;
    set_reg(c, V0, (s32)R(A1) < (s32)R(A3));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T4) & 0xf;
        if (guest_branch(c, taken))
            goto L_800406F4;
    }
    set_reg(c, V0, (s32)R(T1) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T4) & 0xf;
        if (guest_branch(c, taken))
            goto L_800406F4;
    }
    set_reg(c, V0, (s32)R(T9) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T4) & 0xf;
        if (guest_branch(c, taken))
            goto L_800406F4;
    }
    set_reg(c, V0, (s32)R(A0) < (s32)R(T9));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T4) & 0xf;
        if (guest_branch(c, taken))
            goto L_800406F4;
    }
    load_signed_half(c, V0, R(T2) + 0x4);
    set_reg(c, A3, R(A1) - R(T0));
    set_reg(c, T1, -R(V0));
    nc_mult(c, R(A3), R(T1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    load_signed_half(c, T0, R(T2) + 0x6);
    set_reg(c, A0, R(T9) - R(T3));
    nc_mult(c, R(A0), R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, 0x10000);
    set_reg(c, V1, R(V1) | 0x7fff);
    set_reg(c, T3, c->lo);
    set_reg(c, V0, R(V0) - R(T3));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800402EC;
    set_reg(c, V0, -R(V0));
L_800402EC:;
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(T4) & 0xf;
    if (guest_branch(c, R(V1) != 0))
        goto L_800406F4;
    nc_mult(c, R(A3), R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(T1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) + R(V1));
    R(V1) = (u32)((s32)R(V0) >> 12);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80040324;
    set_reg(c, V0, R(V0) + 0xfff);
    set_reg(c, V1, (u32)((s32)R(V0) >> 12));
L_80040324:;
    nc_mult(c, R(A3), R(A3));
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_80040360;
    set_reg(c, V0, c->lo);
L_80040330:;
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(V0) + R(V1));
    set_reg(c, V0, (s32)R(V1) < 576);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T4) & 0xf;
        if (guest_branch(c, taken))
            goto L_80040384;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_800406FC;
    R(T2) = R(T2) + 0xa;
    guest_branch(c, true);
    goto L_80040718;
L_80040360:;
    load_signed_half(c, V0, R(T2) + 0x8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A3) = R(A1) - R(T5);
    if (guest_branch(c, R(V0) == 0))
        goto L_80040384;
    nc_mult(c, R(A3), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    R(A0) = R(T9) - R(T6);
    guest_branch(c, true);
    goto L_80040330;
L_80040384:;
    load_word(c, V0, R(T8));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) << 3;
        if (guest_branch(c, taken))
            goto L_800403BC;
    }
    set_reg(c, V0, R(V0) + R(S2));
    load_word(c, S6, R(SP) + 0x8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S6));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S7);
        if (guest_branch(c, taken))
            goto L_8004073C;
    }
L_800403BC:;
    set_reg(c, V0, R(T4) & 0x1);
    R(T1) = 0x6;
    if (guest_branch(c, R(V0) == 0))
        goto L_800404E0;
    load_signed_half(c, V0, R(T2) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T1, R(V0) + 0xc);
    set_reg(c, V0, R(T1) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T1, R(T1) + R(V0));
    set_reg(c, V0, R(T1) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, T1, R(T1) + R(V0));
    set_reg(c, V0, R(T1) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, A3, R(V0) << 16);
    set_reg(c, T0, (u32)((s32)R(A3) >> 16));
    R(A0) = R(T0) & 0xff;
    if (guest_branch(c, R(T0) == 0))
        goto L_80040458;
    R(V1) = R(T1) + 0x2;
    if (guest_branch(c, R(A0) == 0))
        goto L_8004043C;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, T1, R(V1) + R(V0));
L_8004043C:;
    set_reg(c, V0, R(T0) & 0xff00);
    R(A0) = R(T1) + 0x2;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040458;
    set_reg(c, V1, (u32)((s32)R(A3) >> 24));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T1, R(A0) + R(V0));
L_80040458:;
    set_reg(c, V0, R(T1) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A0, R(V0) << 16);
    set_reg(c, T0, (u32)((s32)R(A0) >> 16));
    R(V0) = R(T0) & 0xff;
    if (guest_branch(c, R(T0) == 0))
        goto L_800404A0;
    R(V1) = R(T1) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040488;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, T1, R(V1) + R(V0));
L_80040488:;
    set_reg(c, V0, R(T0) & 0xff00);
    R(V1) = R(T1) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_800404A0;
    set_reg(c, V0, (u32)((s32)R(A0) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, T1, R(V1) + R(V0));
L_800404A0:;
    set_reg(c, V0, R(T1) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, T1, R(T1) + R(V0));
    set_reg(c, V0, R(T1) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T1, R(T1) + R(V0));
    set_reg(c, T1, R(T1) + 0x6);
L_800404E0:;
    set_reg(c, V0, R(T4) & 0xa);
    R(A0) = R(T1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80040610;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V0, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, T3, R(V0) << 16);
    set_reg(c, T0, (u32)((s32)R(T3) >> 16));
    R(A3) = R(T0) & 0xff;
    if (guest_branch(c, R(T0) == 0))
        goto L_80040588;
    R(V1) = R(A0) + 0x2;
    if (guest_branch(c, R(A3) == 0))
        goto L_8004056C;
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(V0) + R(A3));
    set_reg(c, A0, R(V1) + R(V0));
L_8004056C:;
    set_reg(c, V0, R(T0) & 0xff00);
    R(V1) = (u32)((s32)R(T3) >> 24);
    if (guest_branch(c, R(V0) == 0))
        goto L_80040588;
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_80040588:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A3, R(V0) << 16);
    set_reg(c, T0, (u32)((s32)R(A3) >> 16));
    R(V0) = R(T0) & 0xff;
    if (guest_branch(c, R(T0) == 0))
        goto L_800405D0;
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_800405B8;
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_800405B8:;
    set_reg(c, V0, R(T0) & 0xff00);
    R(V1) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) == 0))
        goto L_800405D0;
    set_reg(c, V0, (u32)((s32)R(A3) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_800405D0:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_80040610:;
    set_reg(c, V0, R(T4) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T4) & 0x2;
        if (guest_branch(c, taken))
            goto L_8004065C;
    }
    load_signed_half(c, V0, R(T2) + 0xe);
    load_signed_half(c, V1, R(T2) + 0x12);
    set_reg(c, A3, R(V0) + 0x30);
    set_reg(c, V0, (s32)R(A3) < (s32)R(T7));
    R(V1) = R(V1) - 0x30;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040658;
    set_reg(c, V0, (s32)R(T7) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T4) & R(S3);
        if (guest_branch(c, taken))
            goto L_80040658;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x22220000;
        if (guest_branch(c, taken))
            goto L_800406E8;
    }
    set_reg(c, V0, R(V0) | 0x2222);
    set_reg(c, V0, R(T4) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A2);
        if (guest_branch(c, taken))
            goto L_8004073C;
    }
L_80040658:;
    set_reg(c, V0, R(T4) & 0x2);
L_8004065C:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T1) << 1;
        if (guest_branch(c, taken))
            goto L_8004069C;
    }
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0x2);
    load_signed_half(c, V0, R(V0) + 0x6);
    set_reg(c, A3, R(V1) - 0x30);
    set_reg(c, V1, R(V0) + 0x30);
    set_reg(c, V0, (s32)R(A3) < (s32)R(T7));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(T7) < (s32)R(V1);
        if (guest_branch(c, taken))
            goto L_8004069C;
    }
    R(V1) = R(T4) & R(S3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004069C;
    R(V0) = R(A2);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004073C;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004073C;
L_8004069C:;
    set_reg(c, V0, R(T4) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_800406F0;
    }
    set_reg(c, V0, R(V0) + R(T2));
    load_signed_half(c, V1, R(V0) + 0x2);
    load_signed_half(c, V0, R(V0) + 0x6);
    set_reg(c, A3, R(V1) - 0x30);
    set_reg(c, V1, R(V0) + 0x30);
    set_reg(c, V0, (s32)R(A3) < (s32)R(T7));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(T7) < (s32)R(V1);
        if (guest_branch(c, taken))
            goto L_800406F0;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T4) & R(S3);
        if (guest_branch(c, taken))
            goto L_800406F0;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x22220000;
        if (guest_branch(c, taken))
            goto L_800406E8;
    }
    set_reg(c, V0, R(V0) | 0x2222);
    set_reg(c, V0, R(T4) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T4) & 0xf;
        if (guest_branch(c, taken))
            goto L_800406F4;
    }
L_800406E8:;
    R(V0) = R(A2);
    guest_branch(c, true);
    goto L_8004073C;
L_800406F0:;
    set_reg(c, V0, R(T4) & 0xf);
L_800406F4:;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040714;
L_800406FC:;
    load_signed_half(c, V0, R(T2) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    R(T2) = R(T2) + R(V0);
    guest_branch(c, true);
    goto L_80040718;
L_80040714:;
    set_reg(c, T2, R(T2) + 0xa);
L_80040718:;
    set_reg(c, T4, (u32)((s32)R(T4) >> 4));
    set_reg(c, T0, R(T5));
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < (s32)R(S5));
    R(T3) = R(T6);
    if (guest_branch(c, R(V0) != 0))
        goto L_80040210;
L_80040730:;
    set_reg(c, S4, R(S4) - 0x1);
    R(V0) = 0;
    if (guest_branch(c, R(S4) != 0))
        goto L_80040184;
L_8004073C:;
    load_word(c, S7, R(SP) + 0x2c);
    load_word(c, S6, R(SP) + 0x28);
    load_word(c, S5, R(SP) + 0x24);
    load_word(c, S4, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80040BE4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x78);
    store_word(c, R(SP) + 0x5c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x74, R(RA));
    store_word(c, R(SP) + 0x70, R(FP));
    store_word(c, R(SP) + 0x6c, R(S7));
    store_word(c, R(SP) + 0x68, R(S6));
    store_word(c, R(SP) + 0x64, R(S5));
    store_word(c, R(SP) + 0x60, R(S4));
    store_word(c, R(SP) + 0x58, R(S2));
    store_word(c, R(SP) + 0x54, R(S1));
    store_word(c, R(SP) + 0x50, R(S0));
    load_word(c, A0, R(S3) + 0x2c8);
    set_reg(c, V0, 0x20000000);
    set_reg(c, V0, R(A0) & R(V0));
    R(V1) = 0x90000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80041160;
    load_word(c, V0, R(S3) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & 0x1;
        if (guest_branch(c, taken))
            goto L_80041160;
    }
    R(T1) = 0x800;
    if (guest_branch(c, R(V0) == 0))
        goto L_80040C78;
    load_byte(c, V0, R(S3) + 0x38a);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x10);
    set_reg(c, V0, R(V0) < 0x10);
    MEM_W32(R(SP) + 0x30, R(T1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80040C68;
    set_reg(c, T1, 0x48000000);
    set_reg(c, T1, R(T1) | 0x800);
    store_word(c, R(SP) + 0x30, R(T1));
L_80040C68:;
    set_reg(c, T1, 0x80040000);
    set_reg(c, T1, R(T1) - 0x1f88);
    MEM_W32(R(SP) + 0x40, R(T1));
    guest_branch(c, true);
    goto L_80040CD8;
L_80040C78:;
    load_byte(c, V1, R(S3) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    R(T1) = 0x80000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80040CC4;
    set_reg(c, V1, R(V1) & 0xff);
    set_reg(c, V0, 0x18);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x9;
        if (guest_branch(c, taken))
            goto L_80040CC4;
    }
    load_byte(c, V1, R(S3) + 0x38a);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x22;
        if (guest_branch(c, taken))
            goto L_80040CC4;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_80040CC4;
    }
    R(T1) = 0x90080000;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80040CC4;
    set_reg(c, T1, 0x80000);
L_80040CC4:;
    set_reg(c, T1, R(T1) | 0x800);
    store_word(c, R(SP) + 0x30, R(T1));
    set_reg(c, T1, 0x80040000);
    set_reg(c, T1, R(T1) - 0x182c);
    store_word(c, R(SP) + 0x40, R(T1));
L_80040CD8:;
    set_reg(c, A2, 0xfbff0000);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, A1, 0xfdff0000);
    load_signed_half(c, A0, R(S3) + 0x29c);
    load_word(c, V1, R(S3) + 0x27c);
    set_reg(c, V0, 0x1);
    store_word(c, R(GP) + 0x360, R(V0));
    set_reg(c, V0, R(S3) + 0x29c);
    store_word(c, R(GP) + 0x2e4, R(V0));
    load_word(c, V0, R(S3) + 0x284);
    set_reg(c, A1, R(A1) | 0xffff);
    store_word(c, R(GP) + 0x398, 0);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, S5, (u32)((s32)R(V1) >> 8));
    load_signed_half(c, A0, R(S3) + 0x2a0);
    load_word(c, V1, R(S3) + 0x2c8);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, S4, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, 0xfffff7ff);
    set_reg(c, V1, R(V1) & R(V0));
    set_reg(c, V0, 0xfffffbff);
    set_reg(c, V1, R(V1) & R(V0));
    set_reg(c, A0, 0xffffefff);
    load_word(c, V0, R(S3) + 0x2cc);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(S3) + 0x2c8, R(V1));
    set_reg(c, V1, 0xfffffffd);
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S3) + 0x2cc, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x74);
    set_reg(c, V1, R(S5));
    set_reg(c, V0, R(V0) + 0x4);
    MEM_W32(R(SP) + 0x38, R(V0));
    if (guest_branch(c, (s32)R(S5) >= 0))
        goto L_80040D70;
    set_reg(c, V1, R(S5) + 0x1ff);
L_80040D70:;
    set_reg(c, S6, (u32)((s32)R(V1) >> 9));
    R(V0) = R(S4);
    if (guest_branch(c, (s32)R(S4) >= 0))
        goto L_80040D80;
    set_reg(c, V0, R(S4) + 0x1ff);
L_80040D80:;
    set_reg(c, S1, (u32)((s32)R(V0) >> 9));
    set_reg(c, V0, R(S1) << 6);
    set_reg(c, S2, R(S6) + R(V0));
    load_word(c, T1, R(SP) + 0x38);
    set_reg(c, V0, R(S2) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, S0, R(T1) + R(V0));
    load_half(c, A0, R(S0));
    set_reg(c, V0, 0xffff);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(V0)))
        goto L_80040E2C;
    set_reg(c, S6, 0xffff);
L_80040DB8:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, S1, R(V0) << 2);
    set_reg(c, V1, R(S1) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    R(A2) = R(S5);
    if (guest_branch(c, R(V0) != 0))
        goto L_80040E18;
    load_word(c, A1, R(SP) + 0x30);
    load_word(c, T1, R(SP) + 0x40);
    set_reg(c, A3, R(S4));
    {
        const u32 target = R(T1);
        R(RA) = 0x80040df8;
        MEM_W32(R(SP) + 0x10, R(S3));
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, target);
    }
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    guest_nop(c);
    set_reg(c, V1, R(S1) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x20);
    store_word(c, R(V1), R(V0));
L_80040E18:;
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(S6)))
        goto L_80040DB8;
    load_word(c, T1, R(SP) + 0x38);
L_80040E2C:;
    set_reg(c, V0, R(S2) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, S0, R(T1) + R(V0));
    load_half(c, A0, R(S0));
    set_reg(c, V0, 0xffff);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(V0)))
        goto L_80040E90;
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xf38);
    set_reg(c, A3, 0xffffffdf);
    set_reg(c, A2, 0xffff);
L_80040E60:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(A3));
    store_word(c, R(V0), R(V1));
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(A2)))
        goto L_80040E60;
L_80040E90:;
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S5));
    R(A2) = R(S4);
    guest_call(c, 0x80041194, 0x80040ea0);
    load_word(c, V1, R(GP) + 0x398);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004106C;
    load_word(c, V0, R(GP) + 0x2e4);
    store_word(c, R(SP) + 0x28, 0);
    store_word(c, R(GP) + 0x360, 0);
    store_half(c, R(V0), 0);
    MEM_W16(R(V0) + 0x4, (u16)0);
    if (guest_branch(c, (s32)R(V1) <= 0))
        goto L_8004106C;
    set_reg(c, S7, 0x800d0000);
    set_reg(c, S7, R(S7) - 0x5c94);
    set_reg(c, FP, R(S7) - 0x8);
L_80040ED4:;
    load_word(c, V1, R(S3) + 0x27c);
    load_word(c, V0, R(FP));
    load_word(c, A0, R(S7));
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(S3) + 0x284);
    set_reg(c, S5, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, S4, (u32)((s32)R(V0) >> 8));
    R(V0) = R(S5);
    if (guest_branch(c, (s32)R(S5) >= 0))
        goto L_80040F00;
    set_reg(c, V0, R(S5) + 0x1ff);
L_80040F00:;
    set_reg(c, S6, (u32)((s32)R(V0) >> 9));
    R(V0) = R(S4);
    if (guest_branch(c, (s32)R(S4) >= 0))
        goto L_80040F10;
    set_reg(c, V0, R(S4) + 0x1ff);
L_80040F10:;
    set_reg(c, S1, (u32)((s32)R(V0) >> 9));
    set_reg(c, V0, R(S1) << 6);
    set_reg(c, S2, R(S6) + R(V0));
    load_word(c, T1, R(SP) + 0x38);
    set_reg(c, V0, R(S2) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, S0, R(T1) + R(V0));
    load_half(c, A0, R(S0));
    set_reg(c, T1, 0xffff);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T1)))
        goto L_80040FAC;
    set_reg(c, S2, 0xffff);
L_80040F48:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, T0, R(V0) + R(V1));
    load_word(c, V1, R(T0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x20);
    R(A2) = R(S5);
    if (guest_branch(c, R(V0) != 0))
        goto L_80040F9C;
    load_word(c, A1, R(SP) + 0x30);
    set_reg(c, V0, R(V1) | 0x20);
    store_word(c, R(T0), R(V0));
    load_word(c, T1, R(SP) + 0x40);
    set_reg(c, A3, R(S4));
    {
        const u32 target = R(T1);
        R(RA) = 0x80040f90;
        MEM_W32(R(SP) + 0x10, R(S3));
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, target);
    }
    set_reg(c, V0, R(V0) & 0xffff);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) << 6;
        if (guest_branch(c, taken))
            goto L_80040FE4;
    }
L_80040F9C:;
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(S2)))
        goto L_80040F48;
L_80040FAC:;
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S5));
    R(A2) = R(S4);
    guest_call(c, 0x80041194, 0x80040fbc);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) << 6;
        if (guest_branch(c, taken))
            goto L_80040FE4;
    }
    load_word(c, V0, R(GP) + 0x2e4);
    load_word(c, V1, R(FP));
    guest_nop(c);
    store_half(c, R(V0), R(V1));
    load_word(c, V1, R(S7));
    guest_nop(c);
    store_half(c, R(V0) + 0x4, R(V1));
    set_reg(c, V0, R(S1) << 6);
L_80040FE4:;
    set_reg(c, S2, R(S6) + R(V0));
    load_word(c, T1, R(SP) + 0x38);
    set_reg(c, V0, R(S2) << 1);
    set_reg(c, V0, R(V0) + R(T1));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, S0, R(T1) + R(V0));
    load_half(c, A0, R(S0));
    set_reg(c, T1, 0xffff);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T1)))
        goto L_8004104C;
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xf38);
    set_reg(c, A2, 0xffff);
L_8004101C:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    load_word(c, V1, R(V0));
    set_reg(c, T1, 0xffffffdf);
    set_reg(c, V1, R(V1) & R(T1));
    store_word(c, R(V0), R(V1));
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(A2)))
        goto L_8004101C;
L_8004104C:;
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, FP, R(FP) + 0x10);
    load_word(c, T1, R(SP) + 0x28);
    load_word(c, V0, R(GP) + 0x398);
    set_reg(c, T1, R(T1) + 0x1);
    set_reg(c, V0, (s32)R(T1) < (s32)R(V0));
    MEM_W32(R(SP) + 0x28, R(T1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80040ED4;
L_8004106C:;
    load_signed_half(c, A0, R(S3) + 0x360);
    R(A1) = R(SP) + 0x18;
    guest_call(c, 0x8001fbc8, 0x80041078);
    load_word(c, V0, R(S3) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    if (guest_branch(c, R(V0) == 0))
        goto L_80041160;
    load_word(c, V0, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004111C;
    load_signed_half(c, V0, R(S3) + 0x35c);
    load_word(c, V1, R(S3) + 0x2dc);
    load_signed_half(c, A0, R(S3) + 0x29e);
    load_signed_half(c, A1, R(SP) + 0x1e);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, A0, R(V1) + R(A0));
    set_reg(c, V1, (s32)R(A1) < (s32)R(V1));
    R(A0) = R(A0) + 0xcf;
    if (guest_branch(c, R(V1) != 0))
        goto L_8004111C;
    set_reg(c, V0, (s32)R(A0) < (s32)R(A1));
    R(V1) = R(A0) - R(A1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004111C;
    load_word(c, V0, R(S3) + 0x280);
    store_half(c, R(S3) + 0x29e, 0);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(S3) + 0x280, R(V0));
    load_word(c, V0, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004111C;
    load_signed_half(c, V0, R(SP) + 0x20);
    load_word(c, V1, R(S3) + 0x2dc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_8004111C;
    load_signed_half(c, V0, R(SP) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(A0) - R(V0));
    set_reg(c, V0, R(V1) - R(V0));
    store_word(c, R(S3) + 0x2dc, R(V0));
L_8004111C:;
    load_half(c, V0, R(S3) + 0x35c);
    load_half(c, V1, R(S3) + 0x29e);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S3) + 0x35c, R(V0));
    set_reg(c, V0, R(V0) << 16);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80041144;
    store_half(c, R(S3) + 0x29e, 0);
    store_half(c, R(S3) + 0x35c, 0);
L_80041144:;
    load_signed_half(c, V0, R(S3) + 0x35c);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 137);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x88;
        if (guest_branch(c, taken))
            goto L_80041160;
    }
    store_half(c, R(S3) + 0x35c, R(V0));
    store_half(c, R(S3) + 0x29e, 0);
L_80041160:;
    load_word(c, RA, R(SP) + 0x74);
    load_word(c, FP, R(SP) + 0x70);
    load_word(c, S7, R(SP) + 0x6c);
    load_word(c, S6, R(SP) + 0x68);
    load_word(c, S5, R(SP) + 0x64);
    load_word(c, S4, R(SP) + 0x60);
    load_word(c, S3, R(SP) + 0x5c);
    load_word(c, S2, R(SP) + 0x58);
    load_word(c, S1, R(SP) + 0x54);
    load_word(c, S0, R(SP) + 0x50);
    set_reg(c, SP, R(SP) + 0x78);
    guest_return(c);
    return true;
}

bool nc_psx2_8004157C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x60);
    store_word(c, R(SP) + 0x44, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x50, R(S6));
    set_reg(c, S6, R(A1));
    store_word(c, R(SP) + 0x54, R(S7));
    set_reg(c, S7, R(A2));
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) + 0x74);
    set_reg(c, A2, 0);
    store_word(c, R(SP) + 0x5c, R(RA));
    store_word(c, R(SP) + 0x58, R(FP));
    store_word(c, R(SP) + 0x4c, R(S5));
    store_word(c, R(SP) + 0x48, R(S4));
    store_word(c, R(SP) + 0x40, R(S2));
    store_word(c, R(SP) + 0x3c, R(S1));
    store_word(c, R(SP) + 0x38, R(S0));
    load_word(c, V0, R(S3) + 0x2c8);
    set_reg(c, V1, R(V1) + 0x4);
    set_reg(c, V0, R(V0) & 0x1);
    MEM_W32(R(SP) + 0x28, R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800415E4;
    set_reg(c, S4, 0x80040000);
    set_reg(c, S4, R(S4) - 0x1f88);
    R(S5) = 0x800;
    guest_branch(c, true);
    goto L_800415F4;
L_800415E4:;
    set_reg(c, S5, 0x48080000);
    set_reg(c, S5, R(S5) | 0x800);
    set_reg(c, S4, 0x80040000);
    set_reg(c, S4, R(S4) - 0x182c);
L_800415F4:;
    store_half(c, R(S3) + 0x35c, 0);
    store_word(c, R(S3) + 0x2dc, R(A3));
    store_word(c, R(GP) + 0x360, 0);
    R(V0) = R(S6);
    if (guest_branch(c, (s32)R(S6) >= 0))
        goto L_8004160C;
    set_reg(c, V0, R(S6) + 0x1ff);
L_8004160C:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    store_word(c, R(SP) + 0x18, R(V0));
    R(V0) = R(S7);
    if (guest_branch(c, (s32)R(S7) >= 0))
        goto L_80041620;
    set_reg(c, V0, R(S7) + 0x1ff);
L_80041620:;
    load_word(c, T3, R(SP) + 0x18);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    store_word(c, R(SP) + 0x20, R(V0));
    set_reg(c, T3, R(T3) - 0x1);
    store_word(c, R(SP) + 0x18, R(T3));
    set_reg(c, T3, R(V0));
    set_reg(c, T3, R(T3) - 0x1);
    set_reg(c, V0, R(T3) << 6);
    store_word(c, R(SP) + 0x20, R(T3));
    load_word(c, T3, R(SP) + 0x18);
    set_reg(c, S2, 0);
    set_reg(c, V0, R(T3) + R(V0));
    load_word(c, T3, R(SP) + 0x28);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(T3));
    store_word(c, R(SP) + 0x30, R(V0));
L_80041660:;
    load_word(c, T3, R(SP) + 0x30);
    guest_nop(c);
    load_half(c, V0, R(T3));
    load_word(c, T3, R(SP) + 0x28);
    guest_nop(c);
    set_reg(c, S0, R(T3) + R(V0));
    load_half(c, A0, R(S0));
    set_reg(c, T3, 0xffff);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T3)))
        goto L_80041704;
    set_reg(c, FP, 0xffff);
L_8004168C:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, S1, R(V0) << 2);
    set_reg(c, V1, R(S1) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    R(A1) = R(S5);
    if (guest_branch(c, R(V0) != 0))
        goto L_800416F4;
    store_word(c, R(SP) + 0x10, R(S3));
    set_reg(c, A2, R(S6));
    {
        const u32 target = R(S4);
        R(RA) = 0x800416c8;
        R(A3) = R(S7);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, target);
    }
    set_reg(c, A2, R(V0) & 0xffff);
    if (guest_branch(c, R(A2) != 0))
        goto L_80041834;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    guest_nop(c);
    set_reg(c, V1, R(S1) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x20);
    store_word(c, R(V1), R(V0));
L_800416F4:;
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(FP)))
        goto L_8004168C;
L_80041704:;
    load_half(c, A0, R(S0));
    set_reg(c, T3, 0xffff);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T3)))
        goto L_80041790;
    set_reg(c, FP, 0xffff);
L_80041718:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, S1, R(V0) << 2);
    set_reg(c, V1, R(S1) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    R(A1) = R(S5);
    if (guest_branch(c, R(V0) != 0))
        goto L_80041780;
    store_word(c, R(SP) + 0x10, R(S3));
    set_reg(c, A2, R(S6));
    {
        const u32 target = R(S4);
        R(RA) = 0x80041754;
        R(A3) = R(S7);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, target);
    }
    set_reg(c, A2, R(V0) & 0xffff);
    if (guest_branch(c, R(A2) != 0))
        goto L_80041834;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    guest_nop(c);
    set_reg(c, V1, R(S1) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x20);
    store_word(c, R(V1), R(V0));
L_80041780:;
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(FP)))
        goto L_80041718;
L_80041790:;
    load_half(c, A0, R(S0));
    set_reg(c, T3, 0xffff);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T3)))
        goto L_8004181C;
    set_reg(c, FP, 0xffff);
L_800417A4:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, S1, R(V0) << 2);
    set_reg(c, V1, R(S1) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    R(A1) = R(S5);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004180C;
    store_word(c, R(SP) + 0x10, R(S3));
    set_reg(c, A2, R(S6));
    {
        const u32 target = R(S4);
        R(RA) = 0x800417e0;
        R(A3) = R(S7);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, target);
    }
    set_reg(c, A2, R(V0) & 0xffff);
    if (guest_branch(c, R(A2) != 0))
        goto L_80041834;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    guest_nop(c);
    set_reg(c, V1, R(S1) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x20);
    store_word(c, R(V1), R(V0));
L_8004180C:;
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(FP)))
        goto L_800417A4;
L_8004181C:;
    set_reg(c, S2, R(S2) + 0x1);
    load_word(c, T3, R(SP) + 0x30);
    set_reg(c, V0, (s32)R(S2) < 3);
    set_reg(c, T3, R(T3) + 0x80);
    MEM_W32(R(SP) + 0x30, R(T3));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041660;
L_80041834:;
    set_reg(c, S2, 0);
    set_reg(c, T2, 0xffff);
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, T0, 0xffffffdf);
    set_reg(c, V0, R(T3) << 6);
    load_word(c, T3, R(SP) + 0x18);
    set_reg(c, A1, 0x80090000);
    load_word(c, A1, R(A1) - 0xf38);
    set_reg(c, V0, R(T3) + R(V0));
    load_word(c, T3, R(SP) + 0x28);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T1, R(V0) + R(T3));
L_80041864:;
    load_half(c, V0, R(T1));
    load_word(c, T3, R(SP) + 0x28);
    guest_nop(c);
    set_reg(c, S0, R(T3) + R(V0));
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T2)))
        goto L_800418B8;
    set_reg(c, A3, 0xffff);
L_80041888:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(T0));
    store_word(c, R(V0), R(V1));
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(A3)))
        goto L_80041888;
L_800418B8:;
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T2)))
        goto L_800418FC;
    set_reg(c, A3, 0xffff);
L_800418CC:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(T0));
    store_word(c, R(V0), R(V1));
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(A3)))
        goto L_800418CC;
L_800418FC:;
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) == R(T2)))
        goto L_80041940;
    set_reg(c, A3, 0xffff);
L_80041910:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(T0));
    store_word(c, R(V0), R(V1));
    load_half(c, A0, R(S0));
    guest_nop(c);
    R(S0) = R(S0) + 0x2;
    if (guest_branch(c, R(A0) != R(A3)))
        goto L_80041910;
L_80041940:;
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, (s32)R(S2) < 3);
    R(T1) = R(T1) + 0x80;
    if (guest_branch(c, R(V0) != 0))
        goto L_80041864;
    R(A1) = R(S6);
    if (guest_branch(c, R(A2) == 0))
        goto L_80041960;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80041A1C;
L_80041960:;
    load_byte(c, A3, R(S3) + 0x397);
    set_reg(c, A2, R(S7));
    set_reg(c, S2, 0);
    set_reg(c, T2, 0x12000000);
    set_reg(c, T1, 0x80000);
    set_reg(c, T0, 0x800d0000);
    set_reg(c, T0, R(T0) - 0x1560);
L_8004197C:;
    load_word(c, A0, R(T0));
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_80041A08;
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(T2));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041A08;
    if (guest_branch(c, R(A0) == R(S3)))
        goto L_80041A08;
    load_word(c, V0, R(A0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(T1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041A08;
    load_word(c, V0, R(A0) + 0x27c);
    load_word(c, V1, R(A0) + 0x284);
    load_byte(c, A0, R(A0) + 0x397);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, A0, R(A3) + R(A0));
    set_reg(c, V0, R(A1) - R(V0));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800419E0;
    set_reg(c, V0, -R(V0));
L_800419E0:;
    set_reg(c, V0, (s32)R(A0) < (s32)R(V0));
    R(V1) = (u32)((s32)R(V1) >> 8);
    if (guest_branch(c, R(V0) != 0))
        goto L_80041A08;
    set_reg(c, V0, R(A2) - R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800419FC;
    set_reg(c, V0, -R(V0));
L_800419FC:;
    set_reg(c, V0, (s32)R(A0) < (s32)R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80041A1C;
    }
L_80041A08:;
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, (s32)R(S2) < 41);
    R(T0) = R(T0) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004197C;
    set_reg(c, V0, 0);
L_80041A1C:;
    load_word(c, RA, R(SP) + 0x5c);
    load_word(c, FP, R(SP) + 0x58);
    load_word(c, S7, R(SP) + 0x54);
    load_word(c, S6, R(SP) + 0x50);
    load_word(c, S5, R(SP) + 0x4c);
    load_word(c, S4, R(SP) + 0x48);
    load_word(c, S3, R(SP) + 0x44);
    load_word(c, S2, R(SP) + 0x40);
    load_word(c, S1, R(SP) + 0x3c);
    load_word(c, S0, R(SP) + 0x38);
    set_reg(c, SP, R(SP) + 0x60);
    guest_return(c);
    return true;
}

bool nc_psx2_8004D418(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(S0) + 0x2d0);
    set_reg(c, V1, 0x80000);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0xffffff00;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004D48C;
    load_word(c, V0, R(S0) + 0x27c);
    load_word(c, A2, R(S0) + 0x284);
    load_word(c, A3, R(S0) + 0x2dc);
    store_half(c, R(S0) + 0x2a0, 0);
    store_half(c, R(S0) + 0x29c, 0);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x27c, R(V0));
    load_word(c, A1, R(S0) + 0x27c);
    set_reg(c, A2, R(A2) & R(V1));
    store_word(c, R(S0) + 0x284, R(A2));
    set_reg(c, A2, (u32)((s32)R(A2) >> 8));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x8004157c, 0x8004d470);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004D48C;
    }
    load_word(c, V1, R(S0) + 0x330);
    set_reg(c, A0, 0x2000000);
    set_reg(c, V1, R(V1) | R(A0));
    MEM_W32(R(S0) + 0x330, R(V1));
    guest_branch(c, true);
    goto L_8004D490;
L_8004D48C:;
    set_reg(c, V0, 0);
L_8004D490:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8003CB18(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x763a);
    set_reg(c, SP, R(SP) - 0x88);
    store_word(c, R(SP) + 0x7c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x80, R(RA));
    store_word(c, R(SP) + 0x78, R(S2));
    store_word(c, R(SP) + 0x74, R(S1));
    store_word(c, R(SP) + 0x70, R(S0));
    load_signed_half(c, A0, R(S3) + 0x364);
    set_reg(c, V1, R(V1) + 0x400);
    set_reg(c, V1, R(V1) & 0xfff);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V1));
    load_signed_half(c, V0, R(AT) + 0x3be4);
    set_reg(c, A0, R(A0) - 0x18);
    nc_mult(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S3) + 0x27c);
    load_word(c, A1, R(S3) + 0x2dc);
    set_reg(c, S1, (u32)((s32)R(V0) >> 8));
    load_half(c, V0, R(S3) + 0x35c);
    set_reg(c, AT, 0x80080000);
    set_reg(c, AT, R(AT) + R(V1));
    load_signed_half(c, V1, R(AT) + 0x1be4);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, A2, c->lo);
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, R(V0) - 0x14);
    nc_mult(c, R(V1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S3) + 0x284);
    set_reg(c, A1, (u32)((s32)R(A2) >> 14));
    store_half(c, R(SP) + 0x1a, R(V0));
    store_half(c, R(SP) + 0x12, R(V0));
    load_word(c, A0, R(S3) + 0x280);
    set_reg(c, S2, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, R(A0));
    store_half(c, R(SP) + 0x2a, R(V0));
    store_half(c, R(SP) + 0x22, R(V0));
    set_reg(c, V0, 0xd);
    load_byte(c, V1, R(S3) + 0x388);
    set_reg(c, T0, c->lo);
    R(A2) = (u32)((s32)R(T0) >> 14);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8003CBD4;
    set_reg(c, V0, R(A0) - 0x15e);
    store_half(c, R(SP) + 0x22, R(V0));
    store_half(c, R(SP) + 0x2a, R(V0));
L_8003CBD4:;
    set_reg(c, V0, R(S1) + R(A1));
    set_reg(c, V0, -R(V0));
    set_reg(c, A0, R(S2) + R(A2));
    set_reg(c, A1, R(A1) - R(S1));
    set_reg(c, A2, R(S2) - R(A2));
    set_reg(c, S2, 0);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7630);
    set_reg(c, S1, 0);
    store_half(c, R(SP) + 0x20, R(V0));
    store_half(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x7632);
    set_reg(c, S0, R(SP) + 0x10);
    store_half(c, R(SP) + 0x24, R(A0));
    store_half(c, R(SP) + 0x14, R(A0));
    store_half(c, R(SP) + 0x28, R(A1));
    store_half(c, R(SP) + 0x18, R(A1));
    store_half(c, R(SP) + 0x2c, R(A2));
    store_half(c, R(SP) + 0x1c, R(A2));
    set_reg(c, V1, -R(V1));
    store_word(c, R(SP) + 0x30, R(V1));
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) + 0x7634);
    set_reg(c, V0, -R(V0));
    store_word(c, R(SP) + 0x34, R(V0));
    set_reg(c, V1, -R(V1));
    store_word(c, R(SP) + 0x38, R(V1));
L_8003CC44:;
    load_signed_half(c, V0, R(S0));
    guest_nop(c);
    store_word(c, R(SP) + 0x40, R(V0));
    load_signed_half(c, V0, R(S0) + 0x2);
    set_reg(c, A0, R(SP) + 0x30);
    store_word(c, R(SP) + 0x44, R(V0));
    load_signed_half(c, V0, R(S0) + 0x4);
    set_reg(c, A1, 0x10);
    MEM_W32(R(SP) + 0x48, R(V0));
    guest_call(c, 0x800250b0, 0x8003cc6c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003CC78;
    set_reg(c, S2, R(S2) + 0x1);
L_8003CC78:;
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < 4);
    R(S0) = R(S0) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003CC44;
    set_reg(c, V0, 0x4);
    R(V1) = 0xffef0000;
    if (guest_branch(c, R(S2) != R(V0)))
        goto L_8003CCA4;
    load_word(c, V0, R(S3) + 0x2cc);
    set_reg(c, V1, 0x100000);
    R(V0) = R(V0) | R(V1);
    guest_branch(c, true);
    goto L_8003CCB0;
L_8003CCA4:;
    load_word(c, V0, R(S3) + 0x2cc);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
L_8003CCB0:;
    MEM_W32(R(S3) + 0x2cc, R(V0));
    if (guest_branch(c, R(S2) != 0))
        goto L_8003CCC8;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xefc);
    guest_branch(c, true);
    goto L_8003CCD8;
L_8003CCC8:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xefc);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0xdc);
L_8003CCD8:;
    load_word(c, RA, R(SP) + 0x80);
    load_word(c, S3, R(SP) + 0x7c);
    load_word(c, S2, R(SP) + 0x78);
    load_word(c, S1, R(SP) + 0x74);
    load_word(c, S0, R(SP) + 0x70);
    set_reg(c, SP, R(SP) + 0x88);
    guest_return(c);
    return true;
}

bool nc_psx2_8003DCB4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    load_signed_half(c, V0, R(S1) + 0x3aa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) - 0x3efe);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) - 0xe7c);
    guest_nop(c);
    R(V0) = 0x800000;
    if (guest_branch(c, R(S0) == 0))
        goto L_8003DDA4;
    set_reg(c, V0, R(V0) | 0x8080);
    store_word(c, R(S0) + 0x28, R(V0));
    load_word(c, V0, R(A1));
    load_word(c, V1, R(S0) + 0x4);
    set_reg(c, V0, -R(V0));
    store_half(c, R(V1) + 0x10, R(V0));
    load_word(c, V1, R(S0) + 0x4);
    load_word(c, V0, R(A1) + 0x4);
    guest_nop(c);
    store_half(c, R(V1) + 0x12, R(V0));
    load_word(c, V1, R(S0) + 0x4);
    load_word(c, V0, R(A1) + 0x8);
    guest_nop(c);
    store_half(c, R(V1) + 0x14, R(V0));
    load_word(c, V1, R(S0) + 0x4);
    load_signed_half(c, V0, R(S1) + 0x3ac);
    guest_nop(c);
    store_word(c, R(V1) + 0x40, R(V0));
    load_word(c, V1, R(S0) + 0x4);
    load_signed_half(c, V0, R(S1) + 0x3ae);
    set_reg(c, A0, R(S0));
    store_word(c, R(V1) + 0x44, R(V0));
    load_word(c, V1, R(S0) + 0x4);
    load_signed_half(c, V0, R(S1) + 0x3b0);
    set_reg(c, A2, R(S1) + 0x3b4);
    store_word(c, R(V1) + 0x48, R(V0));
    load_signed_half(c, A3, R(S1) + 0x3b2);
    R(A1) = R(S1) + 0x3ac;
    guest_call(c, 0x80029498, 0x8003dd74);
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) + 0x7668);
    store_half(c, R(S1) + 0x3b2, R(V0));
    load_word(c, A0, R(S0) + 0x4);
    R(A2) = R(A1) + 0x40;
    guest_call(c, 0x800266f4, 0x8003dd8c);
    set_reg(c, A0, R(S0));
    load_word(c, A1, R(A0) + 0x4);
    set_reg(c, A2, 0x80090000);
    load_word(c, A2, R(A2) - 0xf10);
    R(A3) = 0x1;
    guest_call(c, 0x80028a70, 0x8003dda4);
L_8003DDA4:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8003DE6C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, 0);
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) + 0x4be0);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(V0) + 0x8);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(V0));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, 0);
    store_word(c, R(SP) + 0x20, R(RA));
L_8003DE9C:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(S0));
    load_signed_half(c, V0, R(AT) + 0x4be0);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003DEDC;
    R(A0) = R(S1);
    guest_call(c, 0x8003da44, 0x8003debc);
    set_reg(c, V0, R(V0) << 16);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003DEDC;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(S0));
    load_word(c, A0, R(AT) + 0x4be4);
    R(A1) = R(S2);
    guest_call(c, 0x8003dcb4, 0x8003dedc);
L_8003DEDC:;
    set_reg(c, S2, R(S2) + 0x18);
    set_reg(c, S1, R(S1) + 0x18);
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, (s32)R(S3) < 2);
    R(S0) = R(S0) + 0x18;
    if (guest_branch(c, R(V0) != 0))
        goto L_8003DE9C;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80045978(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x140);
    store_word(c, R(SP) + 0x138, R(S0));
    store_word(c, R(SP) + 0x13c, R(RA));
    R(S0) = R(A0);
    guest_call(c, 0x80039dd0, 0x8004598c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045A78;
    load_word(c, A1, R(S0) + 0x40);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_80045A78;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    R(A0) = R(A1);
    if (guest_branch(c, R(V0) == 0))
        goto L_800459EC;
    load_byte(c, A2, R(A0) + 0x9);
    set_reg(c, A1, R(SP) + 0x18);
    R(A2) = R(A2) - 0x1;
    guest_call(c, 0x80035400, 0x800459c8);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(SP) + 0x18);
    set_reg(c, V0, 0xffffffff);
    store_word(c, R(SP) + 0x10, R(V0));
    load_word(c, A2, R(A0) + 0x30c);
    R(A3) = 0;
    guest_call(c, 0x80035840, 0x800459e4);
    guest_branch(c, true);
    goto L_80045A78;
L_800459EC:;
    set_reg(c, A0, 0x51eb0000);
    load_word(c, V1, R(S0) + 0x304);
    load_word(c, V0, R(S0) + 0x300);
    set_reg(c, A0, R(A0) | 0x851f);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 4);
    nc_mult(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T0, c->hi);
    set_reg(c, V1, (u32)((s32)R(T0) >> 5));
    set_reg(c, A2, R(V1) - R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(A2) == 0))
        goto L_80045A6C;
    load_byte(c, V0, R(A1) + 0x9);
    load_word(c, V1, R(A1) + 0x14);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_half(c, V0, R(V0) - 0x2);
    guest_nop(c);
    nc_div(c, R(A2), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V0) != 0))
        goto L_80045A50;
    nc_break(c, 0x80045a4c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80045A50:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(V0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80045A68;
    }
    if (guest_branch(c, R(A2) != R(AT)))
        goto L_80045A68;
    nc_break(c, 0x80045a64, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80045A68:;
    set_reg(c, A2, c->hi);
L_80045A6C:;
    set_reg(c, A1, R(SP) + 0x18);
    R(A3) = 0x1f00;
    guest_call(c, 0x800383ac, 0x80045a78);
L_80045A78:;
    load_word(c, RA, R(SP) + 0x13c);
    load_word(c, S0, R(SP) + 0x138);
    set_reg(c, SP, R(SP) + 0x140);
    guest_return(c);
    return true;
}

bool nc_psx2_80045A8C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_byte(c, A1, R(S0) + 0x388);
    set_reg(c, A0, 0);
    set_reg(c, V1, R(A1) << 5);
L_80045AA8:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x14bc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045AE0;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x14b8);
    guest_nop(c);
    R(A0) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) != R(S0)))
        goto L_80045AE4;
L_80045AD8:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80045C4C;
L_80045AE0:;
    set_reg(c, A0, R(A0) + 0x1);
L_80045AE4:;
    set_reg(c, V0, (s32)R(A0) < 4);
    R(V1) = R(V1) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80045AA8;
    set_reg(c, A0, 0);
    set_reg(c, V0, R(A0) << 3);
L_80045AF8:;
    set_reg(c, V1, R(A1) << 5);
    set_reg(c, V1, R(V0) + R(V1));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x14bc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045C38;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x14b8);
    guest_nop(c);
    R(A0) = R(A0) + 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80045C3C;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x14bc);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    store_word(c, R(AT) - 0x14b8, R(S0));
    load_word(c, V1, R(S0) + 0x28c);
    store_word(c, R(S0) + 0x20, R(V0));
    store_word(c, R(V0) + 0x40, R(V1));
    load_word(c, V1, R(S0) + 0x20);
    load_word(c, V0, R(S0) + 0x290);
    guest_nop(c);
    store_word(c, R(V1) + 0x44, R(V0));
    load_word(c, V1, R(S0) + 0x20);
    load_word(c, V0, R(S0) + 0x294);
    set_reg(c, A0, R(S0));
    MEM_W32(R(V1) + 0x48, R(V0));
    guest_call(c, 0x80045978, 0x80045b78);
    load_word(c, V0, R(S0) + 0x274);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045BBC;
    load_byte(c, V1, R(S0) + 0x391);
    store_word(c, R(S0) + 0x274, 0);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) << 2;
        if (guest_branch(c, taken))
            goto L_80045BBC;
    }
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    store_word(c, R(S0) + 0x274, R(V0));
L_80045BBC:;
    load_word(c, V0, R(S0) + 0x278);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045C00;
    load_byte(c, V1, R(S0) + 0x390);
    store_word(c, R(S0) + 0x278, 0);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) << 2;
        if (guest_branch(c, taken))
            goto L_80045C00;
    }
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    store_word(c, R(S0) + 0x278, R(V0));
L_80045C00:;
    load_word(c, V0, R(S0) + 0x264);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80045C4C;
    }
    load_byte(c, V0, R(S0) + 0x38f);
    store_word(c, R(S0) + 0x264, 0);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045AD8;
    MEM_W32(R(S0) + 0x264, R(V0));
    guest_branch(c, true);
    goto L_80045AD8;
L_80045C38:;
    set_reg(c, A0, R(A0) + 0x1);
L_80045C3C:;
    set_reg(c, V0, (s32)R(A0) < 4);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) << 3;
        if (guest_branch(c, taken))
            goto L_80045AF8;
    }
    set_reg(c, V0, 0);
L_80045C4C:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80045D28(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, 0);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, 0x800d0000);
    set_reg(c, S1, R(S1) - 0x1560);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(S1));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
L_80045D50:;
    load_word(c, S0, R(S1));
    guest_nop(c);
    R(A0) = R(S0);
    if (guest_branch(c, R(S0) == 0))
        goto L_80045DB8;
    load_byte(c, V0, R(S0) + 0x388);
    load_word(c, V1, R(S3) - 0xdc);
    set_reg(c, V0, R(V0) << 5);
    store_word(c, R(S0), R(V1));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) - 0x14bc);
    MEM_W32(R(S0) + 0x20, R(V0));
    guest_call(c, 0x80045de8, 0x80045d84);
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10f0);
    set_reg(c, A0, R(S0));
    store_word(c, R(S0) + 0x2fc, R(V0));
    store_word(c, R(S0) + 0x300, R(V0));
    store_word(c, R(S0) + 0x308, R(V0));
    store_word(c, R(S0) + 0x304, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0xfffffff7);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2c8, R(V0));
    guest_call(c, 0x80039994, 0x80045db4);
    store_word(c, R(S0) + 0x20, 0);
L_80045DB8:;
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, (s32)R(S2) < 40);
    R(S1) = R(S1) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_80045D50;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_800539E4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x20, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x24, R(S3));
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x2c, R(S5));
    store_word(c, R(SP) + 0x28, R(S4));
    store_word(c, R(SP) + 0x1c, R(S1));
    load_word(c, V1, R(S2) + 0x2d0);
    load_word(c, S4, R(SP) + 0x48);
    load_word(c, S5, R(SP) + 0x4c);
    set_reg(c, V0, R(V1) & R(A2));
    R(S3) = R(A3);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053AAC;
    set_reg(c, V0, ~(0 | R(A2)));
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(S2) + 0x2d0, R(V0));
    set_reg(c, V0, 0x3e8);
    set_reg(c, AT, 0x800a0000);
    store_half(c, R(AT) + 0xfda, R(V0));
    set_reg(c, V0, R(S0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80053AA8;
    R(A0) = R(S0);
    if (guest_branch(c, R(S5) != 0))
        goto L_80053AA0;
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xfb0);
    guest_call(c, 0x80073dac, 0x80053a80);
    set_reg(c, S1, R(V0));
    set_reg(c, A0, R(S0));
    R(A1) = 0x1;
    guest_call(c, 0x8002b658, 0x80053a90);
    R(A0) = R(S1);
    guest_call(c, 0x80073dac, 0x80053a98);
    guest_branch(c, true);
    goto L_80053AA8;
L_80053AA0:;
    R(A1) = 0x1;
    guest_call(c, 0x8002b658, 0x80053aa8);
L_80053AA8:;
    load_word(c, V1, R(S2) + 0x2d0);
L_80053AAC:;
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(S4));
    {
        const bool taken = R(V0) == 0;
        R(V0) = ~(0 | R(S4));
        if (guest_branch(c, taken))
            goto L_80053B4C;
    }
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(S2) + 0x2d0, R(V0));
    set_reg(c, V0, R(S3) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) - 0xe7c);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_80053B4C;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053B4C;
    load_word(c, V0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80053B4C;
    R(A0) = R(S0);
    if (guest_branch(c, R(S5) != 0))
        goto L_80053B40;
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xfb0);
    guest_call(c, 0x80073dac, 0x80053b1c);
    set_reg(c, S1, R(V0));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x80053b30);
    R(A0) = R(S1);
    guest_call(c, 0x80073dac, 0x80053b38);
    guest_branch(c, true);
    goto L_80053B4C;
L_80053B40:;
    set_reg(c, A1, 0);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x80053b4c);
L_80053B4C:;
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S5, R(SP) + 0x2c);
    load_word(c, S4, R(SP) + 0x28);
    load_word(c, S3, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_80039F00(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x30, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x34, R(S1));
    set_reg(c, S1, R(A1));
    set_reg(c, A2, R(SP) + 0x10);
    store_word(c, R(SP) + 0x38, R(RA));
    load_word(c, A0, R(S0) + 0x27c);
    load_word(c, A1, R(S0) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80024b70, 0x80039f30);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_8003A204;
    }
    load_byte(c, V1, R(S0) + 0x388);
    guest_nop(c);
    MEM_W32(R(S0) + 0x2dc, 0);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8003A02C;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x2000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x800000;
        if (guest_branch(c, taken))
            goto L_80039FB4;
    }
    load_half(c, V0, R(SP) + 0x14);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
    load_signed_half(c, V1, R(SP) + 0x14);
    set_reg(c, V0, 0x48);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = (s32)R(V1) < 73;
        if (guest_branch(c, taken))
            goto L_80039FAC;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x47;
        if (guest_branch(c, taken))
            goto L_80039F98;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x56;
        if (guest_branch(c, taken))
            goto L_8003A01C;
    }
    guest_branch(c, true);
    goto L_8003A020;
L_80039F98:;
    set_reg(c, V0, 0x49);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xb;
        if (guest_branch(c, taken))
            goto L_8003A020;
    }
    MEM_W16(R(S0) + 0x360, (u16)R(V0));
    guest_branch(c, true);
    goto L_8003A020;
L_80039FAC:;
    R(V0) = 0x54;
    guest_branch(c, true);
    goto L_8003A01C;
L_80039FB4:;
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A02C;
    load_half(c, V0, R(SP) + 0x14);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
    load_signed_half(c, V1, R(SP) + 0x14);
    set_reg(c, V0, 0x7f);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = (s32)R(V1) < 128;
        if (guest_branch(c, taken))
            goto L_8003A010;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x71;
        if (guest_branch(c, taken))
            goto L_80039FF4;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x7b;
        if (guest_branch(c, taken))
            goto L_8003A01C;
    }
    guest_branch(c, true);
    goto L_8003A020;
L_80039FF4:;
    set_reg(c, V0, 0x80);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x81;
        if (guest_branch(c, taken))
            goto L_8003A018;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x66;
        if (guest_branch(c, taken))
            goto L_8003A01C;
    }
    guest_branch(c, true);
    goto L_8003A020;
L_8003A010:;
    R(V0) = 0x61;
    guest_branch(c, true);
    goto L_8003A01C;
L_8003A018:;
    set_reg(c, V0, 0x90);
L_8003A01C:;
    store_half(c, R(S0) + 0x360, R(V0));
L_8003A020:;
    load_signed_half(c, A0, R(S0) + 0x360);
    R(A1) = R(SP) + 0x10;
    guest_call(c, 0x8001fbc8, 0x8003a02c);
L_8003A02C:;
    if (guest_branch(c, R(S1) == 0))
        goto L_8003A050;
    load_word(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xfffe0000;
        if (guest_branch(c, taken))
            goto L_8003A08C;
    }
    guest_branch(c, true);
    goto L_8003A064;
L_8003A050:;
    load_word(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfffe0000;
        if (guest_branch(c, taken))
            goto L_8003A08C;
    }
L_8003A064:;
    load_word(c, V1, R(S0) + 0x2c8);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V1, R(V1) & R(V0));
    store_word(c, R(S0) + 0x2c8, R(V1));
    load_signed_half(c, V0, R(SP) + 0x18);
    guest_nop(c);
    store_word(c, R(S0) + 0x2dc, R(V0));
    load_half(c, V0, R(SP) + 0x1c);
    R(V0) = R(V0) << 2;
    guest_branch(c, true);
    goto L_8003A0B4;
L_8003A08C:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x10000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_signed_half(c, V0, R(SP) + 0x1a);
    guest_nop(c);
    store_word(c, R(S0) + 0x2dc, R(V0));
    load_half(c, V0, R(SP) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
L_8003A0B4:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V1, R(AT) + 0x4168);
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    store_word(c, R(S0) + 0x280, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    store_word(c, R(S0) + 0x2e0, R(V1));
    load_half(c, V1, R(SP) + 0x14);
    set_reg(c, V0, R(V0) & 0x1);
    MEM_W16(R(S0) + 0x360, (u16)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A118;
    load_word(c, V0, R(S0) + 0x20);
    guest_nop(c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003A118;
    load_byte(c, V0, R(S0) + 0x388);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 5);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) - 0x14bc);
    MEM_W32(R(S0) + 0x20, R(V0));
    guest_call(c, 0x80039dd0, 0x8003a118);
L_8003A118:;
    load_byte(c, V1, R(S0) + 0x388);
    set_reg(c, V0, 0x4);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x12;
        if (guest_branch(c, taken))
            goto L_8003A154;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x2800000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x12;
        if (guest_branch(c, taken))
            goto L_8003A150;
    }
    load_word(c, A1, R(S0) + 0x8c);
    MEM_W32(R(S0) + 0x264, R(A1));
    guest_branch(c, true);
    goto L_8003A16C;
L_8003A150:;
    load_byte(c, V1, R(S0) + 0x388);
L_8003A154:;
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8003A184;
    load_word(c, A1, R(S0) + 0xa0);
    guest_nop(c);
    store_word(c, R(S0) + 0x264, R(A1));
L_8003A16C:;
    store_word(c, R(S0) + 0x268, R(A1));
    load_byte(c, V0, R(A1) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    MEM_W8(R(S0) + 0x38f, (u8)R(V0));
    guest_branch(c, true);
    goto L_8003A188;
L_8003A184:;
    load_word(c, A1, R(S0) + 0x9c);
L_8003A188:;
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_8003A1B8;
    load_word(c, A0, R(S0) + 0x20);
    R(A2) = R(SP) + 0x20;
    guest_call(c, 0x8003433c, 0x8003a1a0);
    load_word(c, V0, R(S0) + 0x2dc);
    load_word(c, V1, R(SP) + 0x24);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, -R(V0));
    store_word(c, R(S0) + 0x280, R(V0));
L_8003A1B8:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x20000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003A204;
    load_word(c, A1, R(S0) + 0xd4);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_8003A204;
    load_word(c, A0, R(S0) + 0x20);
    R(A2) = R(SP) + 0x20;
    guest_call(c, 0x8003433c, 0x8003a1e8);
    load_word(c, V0, R(S0) + 0x2dc);
    load_word(c, V1, R(SP) + 0x24);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + 0x20);
    set_reg(c, V0, -R(V0));
    store_word(c, R(S0) + 0x280, R(V0));
L_8003A204:;
    load_word(c, RA, R(SP) + 0x38);
    load_word(c, S1, R(SP) + 0x34);
    load_word(c, S0, R(SP) + 0x30);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_8003C0C4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0xb0);
    store_word(c, R(SP) + 0xa0, R(S4));
    set_reg(c, S4, R(A0));
    store_word(c, R(SP) + 0xa8, R(RA));
    store_word(c, R(SP) + 0xa4, R(S5));
    store_word(c, R(SP) + 0x9c, R(S3));
    store_word(c, R(SP) + 0x98, R(S2));
    store_word(c, R(SP) + 0x94, R(S1));
    store_word(c, R(SP) + 0x90, R(S0));
    load_signed_half(c, V0, R(S4) + 0x2ac);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    R(S2) = 0;
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003C100;
    set_reg(c, V0, R(V0) + 0x1ff);
L_8003C100:;
    load_signed_half(c, V1, R(S4) + 0x2b0);
    guest_nop(c);
    R(S1) = (u32)((s32)R(V0) >> 9);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8003C114;
    set_reg(c, V1, R(V1) + 0x1ff);
L_8003C114:;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x74);
    set_reg(c, A0, R(S4));
    set_reg(c, S3, R(V0) + 0x4);
    set_reg(c, V0, (u32)((s32)R(V1) >> 9));
    set_reg(c, V0, R(V0) << 6);
    set_reg(c, V0, R(S1) + R(V0));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(S3));
    load_half(c, V0, R(V0));
    set_reg(c, A1, R(SP) + 0x10);
    R(S3) = R(S3) + R(V0);
    guest_call(c, 0x80061d68, 0x8003c148);
    set_reg(c, S5, R(V0));
    R(V0) = R(S2) & 0x1;
    if (guest_branch(c, R(S5) == 0))
        goto L_8003C244;
    guest_branch(c, true);
    goto L_8003C230;
L_8003C15C:;
    set_reg(c, V0, R(S0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    R(A1) = R(S5);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C230;
    set_reg(c, A0, R(S0));
    R(A2) = R(SP) + 0x10;
    guest_call(c, 0x8004011c, 0x8003c194);
    set_reg(c, S1, R(V0));
    R(V0) = R(S1) & 0x1;
    if (guest_branch(c, R(S1) == 0))
        goto L_8003C230;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C1F8;
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xfb0);
    R(S2) = R(S2) | 0x1;
    guest_call(c, 0x80073dac, 0x8003c1b8);
    set_reg(c, A2, 0x800a0000);
    set_reg(c, A2, R(A2) + 0xfd8);
    R(V1) = nc_lwl(c, R(S4) + 0x2af, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(S4) + 0x2ac, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwl(c, R(S4) + 0x2b3, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwr(c, R(S4) + 0x2b0, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(A2) + 0x3, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A2), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(A2) + 0x7, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A2) + 0x4, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    R(S0) = R(V0);
    guest_call(c, 0x8002b658, 0x8003c1f0);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8003c1f8);
L_8003C1F8:;
    load_word(c, V0, R(S4) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x2;
        if (guest_branch(c, taken))
            goto L_8003C230;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x4;
        if (guest_branch(c, taken))
            goto L_8003C224;
    }
    R(A0) = (u32)((s32)R(S1) >> 16);
    guest_call(c, 0x8002e5dc, 0x8003c21c);
    set_reg(c, S2, R(S2) | R(V0));
    set_reg(c, V0, R(S1) & 0x4);
L_8003C224:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003C230;
    set_reg(c, S2, R(S2) | 0x2);
L_8003C230:;
    load_half(c, S0, R(S3));
    set_reg(c, V0, 0xffff);
    R(S3) = R(S3) + 0x2;
    if (guest_branch(c, R(S0) != R(V0)))
        goto L_8003C15C;
    set_reg(c, V0, R(S2) & 0x1);
L_8003C244:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S2) & 0x1;
        if (guest_branch(c, taken))
            goto L_8003C290;
    }
    set_reg(c, V0, R(S2) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) & 0x1;
        if (guest_branch(c, taken))
            goto L_8003C290;
    }
    load_word(c, V1, R(S4) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x10);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S2) & 0x1;
        if (guest_branch(c, taken))
            goto L_8003C290;
    }
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    set_reg(c, V0, R(V1) | 0x10);
    store_word(c, R(S4) + 0x2c8, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c62);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8003c28c);
    set_reg(c, V0, R(S2) & 0x1);
L_8003C290:;
    load_word(c, RA, R(SP) + 0xa8);
    load_word(c, S5, R(SP) + 0xa4);
    load_word(c, S4, R(SP) + 0xa0);
    load_word(c, S3, R(SP) + 0x9c);
    load_word(c, S2, R(SP) + 0x98);
    load_word(c, S1, R(SP) + 0x94);
    load_word(c, S0, R(SP) + 0x90);
    set_reg(c, SP, R(SP) + 0xb0);
    guest_return(c);
    return true;
}

bool nc_psx2_80054BEC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, A2, R(A0));
    set_reg(c, A3, 0);
    set_reg(c, T0, 0x800d0000);
    set_reg(c, T0, R(T0) - 0x3eb8);
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, T4, R(T0));
    load_word(c, T5, R(T0) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T0) + 0x8);
    load_word(c, T5, R(T0) + 0xc);
    load_word(c, T6, R(T0) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T0) + 0x14);
    load_word(c, T5, R(T0) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(T0) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, V0, 0x9);
    {
        const bool taken = R(A0) != R(V0);
        R(V0) = 0xc;
        if (guest_branch(c, taken))
            goto L_80054C80;
    }
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x163c);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) >> 13);
    set_reg(c, A3, R(V0) & 0x1);
    set_reg(c, V0, 0xc);
L_80054C80:;
    {
        const bool taken = R(A0) != R(V0);
        R(V0) = R(A2) << 16;
        if (guest_branch(c, taken))
            goto L_80054CA8;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V0) = R(A2) << 16;
        if (guest_branch(c, taken))
            goto L_80054CA8;
    }
    set_reg(c, A2, 0xf);
    set_reg(c, V0, R(A2) << 16);
L_80054CA8:;
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) - 0x3efe);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S1, R(AT) - 0xe7c);
    guest_nop(c);
    if (guest_branch(c, R(S1) == 0))
        goto L_80054FA4;
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(V0) + 0x10, 0);
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(V0) + 0x12, 0);
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(V0) + 0x14, R(A1));
    set_reg(c, V0, 0x7);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(A3);
        if (guest_branch(c, taken))
            goto L_80054D60;
    }
    load_word(c, V0, R(S1) + 0x4);
    set_reg(c, V1, 0xffffc000);
    store_word(c, R(V0) + 0x40, R(V1));
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x44, R(V1));
    load_word(c, V1, R(S1) + 0x4);
    load_signed_half(c, V0, R(S1) + 0x24);
    guest_nop(c);
    store_word(c, R(V1) + 0x48, R(V0));
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    load_word(c, A0, R(V0) + 0x4);
    guest_nop(c);
    R(V1) = 0x8000;
    if (guest_branch(c, R(A0) == 0))
        goto L_80054E54;
    load_signed_half(c, V0, R(S1) + 0x24);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(A0) + 0x40, R(V0));
    guest_branch(c, true);
    goto L_80054E54;
L_80054D60:;
    if (guest_branch(c, R(V0) == 0))
        goto L_80054DC0;
    load_word(c, V0, R(S1) + 0x4);
    set_reg(c, V1, 0xffffc000);
    store_word(c, R(V0) + 0x40, R(V1));
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x44, R(V1));
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x48, 0);
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    load_word(c, A0, R(V0) + 0x4);
    guest_nop(c);
    R(V0) = R(A2) << 16;
    if (guest_branch(c, R(A0) == 0))
        goto L_80054E58;
    store_word(c, R(A0) + 0x48, 0);
    store_word(c, R(A0) + 0x40, 0);
    load_signed_half(c, V0, R(S1) + 0x24);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    MEM_W32(R(A0) + 0x44, R(V0));
    guest_branch(c, true);
    goto L_80054E54;
L_80054DC0:;
    load_word(c, A1, R(S1) + 0x4);
    guest_nop(c);
    load_word(c, A0, R(A1) + 0x4);
    guest_nop(c);
    R(V0) = 0x9;
    if (guest_branch(c, R(A0) == 0))
        goto L_80054E2C;
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x5;
        if (guest_branch(c, taken))
            goto L_80054E2C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V1) = 0xffffc000;
        if (guest_branch(c, taken))
            goto L_80054E2C;
    }
    store_word(c, R(A1) + 0x40, R(V1));
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x44, R(V1));
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x48, 0);
    load_signed_half(c, V0, R(S1) + 0x24);
    guest_nop(c);
    store_word(c, R(A0) + 0x40, R(V0));
    load_word(c, A0, R(A0) + 0xc);
    guest_nop(c);
    R(V0) = R(A2) << 16;
    if (guest_branch(c, R(A0) == 0))
        goto L_80054E58;
    load_signed_half(c, V0, R(S1) + 0x24);
    MEM_W32(R(A0) + 0x40, R(V0));
    guest_branch(c, true);
    goto L_80054E54;
L_80054E2C:;
    load_word(c, V0, R(S1) + 0x4);
    set_reg(c, V1, 0xffffc000);
    store_word(c, R(V0) + 0x40, R(V1));
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x44, R(V1));
    load_word(c, V1, R(S1) + 0x4);
    load_signed_half(c, V0, R(S1) + 0x24);
    guest_nop(c);
    store_word(c, R(V1) + 0x48, R(V0));
L_80054E54:;
    set_reg(c, V0, R(A2) << 16);
L_80054E58:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0xf);
    {
        const bool taken = R(V0) != R(V1);
        R(V0) = R(A3);
        if (guest_branch(c, taken))
            goto L_80054ED8;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V0) = R(A3);
        if (guest_branch(c, taken))
            goto L_80054ED8;
    }
    load_signed_half(c, V0, R(S1) + 0x24);
    set_reg(c, V1, 0x8000);
    set_reg(c, S0, R(V1) - R(V0));
    set_reg(c, S0, R(S0) & 0xffff);
    set_reg(c, V0, (s32)R(S0) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_80054EA8;
    }
    set_reg(c, V0, (s32)R(S0) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_80054EAC;
    }
L_80054EA8:;
    set_reg(c, S0, R(S0) + R(V0));
L_80054EAC:;
    load_half(c, V0, R(S1) + 0x24);
    set_reg(c, V1, (u32)((s32)R(S0) >> 4));
    set_reg(c, V1, R(V0) + R(V1));
    store_half(c, R(S1) + 0x24, R(V1));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0xe4c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80054F5C;
    MEM_W16(R(V0) + 0x24, (u16)R(V1));
    guest_branch(c, true);
    goto L_80054F5C;
L_80054ED8:;
    R(V1) = 0xa;
    if (guest_branch(c, R(V0) == 0))
        goto L_80054F00;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10e8);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x3fd4);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    R(V0) = R(V1) << 3;
    guest_branch(c, true);
    goto L_80054F44;
L_80054F00:;
    set_reg(c, V0, R(A2) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_80054F34;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10e8);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x3fd4);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    load_half(c, V1, R(S1) + 0x24);
    R(V0) = R(V0) << 9;
    guest_branch(c, true);
    goto L_80054F54;
L_80054F34:;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0x10e8);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x3fd4);
L_80054F44:;
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    load_half(c, V1, R(S1) + 0x24);
    set_reg(c, V0, R(V0) << 8);
L_80054F54:;
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S1) + 0x24, R(V1));
L_80054F5C:;
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) - 0x3eb8);
    load_word(c, A0, R(S1) + 0x4);
    set_reg(c, A2, 0x800d0000);
    set_reg(c, A2, R(A2) + 0x76a8);
    guest_call(c, 0x800266f4, 0x80054f78);
    set_reg(c, V0, 0x800000);
    set_reg(c, V0, R(V0) | 0x8080);
    set_reg(c, A0, R(S1));
    load_word(c, S0, R(S1) + 0x28);
    load_word(c, A1, R(S1) + 0x4);
    set_reg(c, A2, 0x80090000);
    load_word(c, A2, R(A2) - 0xf10);
    set_reg(c, A3, 0);
    MEM_W32(R(S1) + 0x28, R(V0));
    guest_call(c, 0x80028a70, 0x80054fa0);
    store_word(c, R(S1) + 0x28, R(S0));
L_80054FA4:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80043E30(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x178);
    store_word(c, R(SP) + 0x164, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x168, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x160, R(S0));
    set_reg(c, S0, 0);
    store_word(c, R(SP) + 0x170, R(RA));
    MEM_W32(R(SP) + 0x16c, R(S3));
    guest_call(c, 0x8003c778, 0x80043e58);
    set_reg(c, A0, R(S1));
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, 0xffffbfff);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S1) + 0x2cc, R(V0));
    guest_call(c, 0x8005e554, 0x80043e70);
    set_reg(c, A0, 0xf7ff0000);
    set_reg(c, A0, R(A0) | 0xffff);
    set_reg(c, A1, 0xffbf0000);
    set_reg(c, A1, R(A1) | 0xffff);
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, 0xffffffef);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0xffffdfff);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0xfffffffb);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0xfffffffd);
    set_reg(c, V0, R(V0) & R(V1));
    load_word(c, V1, R(S1) + 0x2cc);
    set_reg(c, V0, R(V0) & R(A0));
    store_word(c, R(S1) + 0x2c8, R(V0));
    set_reg(c, V0, 0xfffffffe);
    set_reg(c, V1, R(V1) & R(A1));
    set_reg(c, V1, R(V1) & R(V0));
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) + 0x779c);
    store_word(c, R(S1) + 0x2cc, R(V1));
    load_half(c, A0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x40);
    R(S3) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_80043F30;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x7794);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(S1);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_80043F30;
    }
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) + 0x77a0);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(A0) & 0xffbf;
        if (guest_branch(c, taken))
            goto L_80043F28;
    }
    set_reg(c, V0, R(V0) | 0x100);
    MEM_W16(R(A1), (u16)R(V0));
    guest_branch(c, true);
    goto L_80043F30;
L_80043F10:;
    load_half(c, V0, R(V1) + 0x4);
    MEM_W16(R(S1) + 0x346, (u16)R(V0));
    guest_branch(c, true);
    goto L_80044124;
L_80043F1C:;
    load_half(c, V0, R(V1) + 0x4);
    MEM_W16(R(S1) + 0x348, (u16)R(V0));
    guest_branch(c, true);
    goto L_80044124;
L_80043F28:;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x77a0, 0);
L_80043F30:;
    load_word(c, V0, R(S1) + 0x40);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80043F44;
    load_word(c, S3, R(V0) + 0x10);
L_80043F44:;
    store_byte(c, R(S1) + 0x392, 0);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0x10f0);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, 0x400);
    store_half(c, R(S1) + 0x35c, 0);
    store_half(c, R(S1) + 0x344, 0);
    store_half(c, R(S1) + 0x346, 0);
    store_half(c, R(S1) + 0x348, 0);
    store_half(c, R(S1) + 0x34a, 0);
    store_half(c, R(S1) + 0x34c, 0);
    store_half(c, R(S1) + 0x34e, 0);
    store_half(c, R(S1) + 0x350, 0);
    store_half(c, R(S1) + 0x352, 0);
    store_half(c, R(S1) + 0x354, 0);
    store_half(c, R(S1) + 0x36e, R(V0));
    store_word(c, R(S1) + 0x40, R(S2));
    store_half(c, R(S1) + 0x32c, 0);
    store_word(c, R(S1) + 0x2fc, R(V1));
    store_word(c, R(S1) + 0x300, R(V1));
    store_word(c, R(S1) + 0x304, R(V1));
    store_word(c, R(S1) + 0x308, R(V1));
    load_word(c, V1, R(S2) + 0x10);
    set_reg(c, V0, 0xc8);
    store_word(c, R(S1) + 0x30c, R(V0));
    store_word(c, R(S1) + 0x274, 0);
    store_word(c, R(S1) + 0x278, 0);
    store_word(c, R(S1) + 0x330, R(V1));
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0x800000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80043FFC;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x4ca2);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1c;
        if (guest_branch(c, taken))
            goto L_80043FFC;
    }
    load_byte(c, V1, R(S1) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_80043FFC;
    }
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, R(V1) | 0x8);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x330, R(V0));
L_80043FFC:;
    load_byte(c, V0, R(S2) + 0xa);
    guest_nop(c);
    R(A2) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800440A4;
    set_reg(c, T0, 0x10);
    set_reg(c, A3, 0x38);
    set_reg(c, A1, 0x3b);
L_80044018:;
    load_word(c, V0, R(S2) + 0x1c);
    set_reg(c, A0, R(A2) << 3);
    set_reg(c, V1, R(A0) + R(V0));
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(T0)))
        goto L_80044040;
    load_half(c, V0, R(V1) + 0x4);
    guest_nop(c);
    store_byte(c, R(S1) + 0x392, R(V0));
L_80044040:;
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, V1, R(A0) + R(V0));
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(A3)))
        goto L_80044068;
    load_signed_half(c, V0, R(V1) + 0x4);
    guest_nop(c);
    store_word(c, R(S1) + 0x30c, R(V0));
L_80044068:;
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, V1, R(A0) + R(V0));
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(A1)))
        goto L_80044090;
    load_half(c, V0, R(V1) + 0x4);
    guest_nop(c);
    store_half(c, R(S1) + 0x36c, R(V0));
L_80044090:;
    load_byte(c, V0, R(S2) + 0xa);
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80044018;
L_800440A4:;
    load_word(c, V0, R(S1) + 0x30c);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xc8;
        if (guest_branch(c, taken))
            goto L_800440B8;
    }
    store_word(c, R(S1) + 0x30c, R(V0));
L_800440B8:;
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) == 0))
        goto L_80044124;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2000);
    store_word(c, R(S1) + 0x2c8, R(V0));
    load_byte(c, V0, R(S2) + 0xa);
    guest_nop(c);
    R(A2) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80044124;
    set_reg(c, A3, 0x39);
    set_reg(c, A1, 0x3a);
    set_reg(c, A0, R(V0));
    load_word(c, V1, R(S2) + 0x1c);
L_800440FC:;
    guest_nop(c);
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(A3)))
        goto L_80043F10;
    R(A2) = R(A2) + 0x1;
    if (guest_branch(c, R(V0) == R(A1)))
        goto L_80043F1C;
    set_reg(c, V0, (s32)R(A2) < (s32)R(A0));
    R(V1) = R(V1) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_800440FC;
L_80044124:;
    load_byte(c, V0, R(S2) + 0x9);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) + 0x24;
        if (guest_branch(c, taken))
            goto L_80044188;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) & 0x2;
        if (guest_branch(c, taken))
            goto L_8004418C;
    }
    load_word(c, V0, R(S2) + 0x10);
    load_word(c, A0, R(S2) + 0x18);
    set_reg(c, V0, R(V0) & 0x80);
    if (guest_branch(c, R(V0) == 0))
        goto L_80044164;
    load_word(c, V0, R(S2) + 0x24);
    guest_nop(c);
    load_byte(c, V1, R(V0));
    R(V0) = R(V1) << 1;
    guest_branch(c, true);
    goto L_80044178;
L_80044164:;
    load_word(c, V0, R(S2) + 0x24);
    guest_nop(c);
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
L_80044178:;
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    load_signed_half(c, S0, R(V0));
L_80044188:;
    set_reg(c, V0, R(S3) & 0x2);
L_8004418C:;
    if (guest_branch(c, R(V0) == 0))
        goto L_800441C0;
    load_word(c, V1, R(S1) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(S0));
    store_word(c, R(V1) + 0x48, R(V0));
    load_word(c, V0, R(S1) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    MEM_W32(R(V0) + 0x40, R(S0));
    guest_branch(c, true);
    goto L_800441D8;
L_800441C0:;
    load_word(c, V0, R(S1) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x40, R(S0));
    store_byte(c, R(S1) + 0x3a3, 0);
L_800441D8:;
    load_word(c, V1, R(S1) + 0x40);
    guest_nop(c);
    load_byte(c, V0, R(V1) + 0x9);
    load_word(c, V1, R(V1) + 0x14);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_half(c, V0, R(V0) - 0x2);
    guest_nop(c);
    R(S0) = R(SP) + 0x28;
    if (guest_branch(c, R(V0) != 0))
        goto L_80044240;
    set_reg(c, A1, R(S0));
    set_reg(c, A2, 0);
    load_word(c, A0, R(S1) + 0x40);
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, 0x2000000);
    store_word(c, R(S1) + 0x30c, 0);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S1) + 0x330, R(V0));
    guest_call(c, 0x80035400, 0x80044224);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S0));
    set_reg(c, A2, 0);
    set_reg(c, V0, 0xffffffff);
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, R(V0));
    guest_call(c, 0x80035840, 0x80044240);
L_80044240:;
    load_word(c, V0, R(S2) + 0x10);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V0) = 0x10;
        if (guest_branch(c, taken))
            goto L_80044448;
    }
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x5370);
    store_word(c, R(V1), R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x5368, 0);
    load_byte(c, V0, R(S2) + 0xa);
    guest_nop(c);
    R(A2) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80044448;
    set_reg(c, A3, R(V1));
    set_reg(c, T0, R(A3) - 0x10);
    set_reg(c, T1, R(A3) + 0x8);
    set_reg(c, T2, R(A3) + 0xc);
L_80044284:;
    load_word(c, V0, R(S2) + 0x1c);
    set_reg(c, A1, R(A2) << 3);
    set_reg(c, V0, R(A1) + R(V0));
    load_signed_half(c, V1, R(V0));
    set_reg(c, V0, 0xdc);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800442B0;
    load_word(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x4000);
    store_word(c, R(A3), R(V0));
L_800442B0:;
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, A0, R(A1) + R(V0));
    load_signed_half(c, V1, R(A0));
    set_reg(c, V0, 0xde);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800442D8;
    load_half(c, V0, R(A0) + 0x4);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x5388, R(V0));
L_800442D8:;
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, A0, R(A1) + R(V0));
    load_signed_half(c, V1, R(A0));
    set_reg(c, V0, 0xdf);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80044300;
    load_half(c, V0, R(A0) + 0x4);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x5384, R(V0));
L_80044300:;
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, R(A1) + R(V0));
    load_signed_half(c, V1, R(V0));
    set_reg(c, V0, 0xe0);
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0xffffffef;
        if (guest_branch(c, taken))
            goto L_8004432C;
    }
    load_word(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A3), R(V0));
L_8004432C:;
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, R(A1) + R(V0));
    load_signed_half(c, V1, R(V0));
    set_reg(c, V0, 0xe1);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x4000;
        if (guest_branch(c, taken))
            goto L_80044384;
    }
    store_word(c, R(T0) + 0x4, R(V0));
    store_word(c, R(T0), R(V0));
    load_word(c, V0, R(S2) + 0x1c);
    set_reg(c, V1, 0xb60b0000);
    set_reg(c, V0, R(A1) + R(V0));
    load_signed_half(c, V0, R(V0) + 0x4);
    set_reg(c, V1, R(V1) | 0x60b7);
    set_reg(c, V0, R(V0) << 16);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, V1, R(V1) - R(V0));
    store_word(c, R(T0) + 0x8, R(V1));
L_80044384:;
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, A0, R(A1) + R(V0));
    load_signed_half(c, V1, R(A0));
    set_reg(c, V0, 0xe2);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800443AC;
    load_half(c, V0, R(A0) + 0x4);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x536c, R(V0));
L_800443AC:;
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, A0, R(A1) + R(V0));
    load_signed_half(c, V1, R(A0));
    set_reg(c, V0, 0xe3);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800443D4;
    load_half(c, V0, R(A0) + 0x4);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x536a, R(V0));
L_800443D4:;
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, A0, R(A1) + R(V0));
    load_signed_half(c, V1, R(A0));
    set_reg(c, V0, 0xe4);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80044434;
    load_word(c, V1, R(T1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < 16);
    if (guest_branch(c, R(V0) == 0))
        goto L_80044434;
    load_signed_half(c, V0, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 3072);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) + 0x1;
        if (guest_branch(c, taken))
            goto L_80044434;
    }
    store_word(c, R(T1), R(V0));
    load_word(c, V0, R(S2) + 0x1c);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V0, R(A1) + R(V0));
    load_half(c, V0, R(V0) + 0x4);
    set_reg(c, V1, R(V1) + R(T2));
    store_half(c, R(V1), R(V0));
L_80044434:;
    load_byte(c, V0, R(S2) + 0xa);
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80044284;
L_80044448:;
    load_word(c, RA, R(SP) + 0x170);
    load_word(c, S3, R(SP) + 0x16c);
    load_word(c, S2, R(SP) + 0x168);
    load_word(c, S1, R(SP) + 0x164);
    load_word(c, S0, R(SP) + 0x160);
    set_reg(c, SP, R(SP) + 0x178);
    guest_return(c);
    return true;
}

bool nc_psx2_80045DE8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(S0) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80045E10;
    set_reg(c, V0, R(V0) + 0x1ff);
L_80045E10:;
    load_word(c, V1, R(S0) + 0x284);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    store_half(c, R(S0) + 0x3c, R(V0));
    set_reg(c, V0, (u32)((s32)R(V1) >> 8));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80045E2C;
    set_reg(c, V0, R(V0) + 0x1ff);
L_80045E2C:;
    load_word(c, V1, R(S0) + 0x2d0);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    store_half(c, R(S0) + 0x3e, R(V0));
    store_byte(c, R(S0) + 0x38a, 0);
    store_byte(c, R(S0) + 0x38e, 0);
    store_byte(c, R(S0) + 0x399, 0);
    store_byte(c, R(S0) + 0x39a, 0);
    store_byte(c, R(S0) + 0x39b, 0);
    store_byte(c, R(S0) + 0x39c, 0);
    store_half(c, R(S0) + 0x2a8, 0);
    store_half(c, R(S0) + 0x2a6, 0);
    store_half(c, R(S0) + 0x2a4, 0);
    store_half(c, R(S0) + 0x2a0, 0);
    store_half(c, R(S0) + 0x29e, 0);
    store_half(c, R(S0) + 0x29c, 0);
    set_reg(c, V0, R(V1) & 0x20);
    MEM_W16(R(S0) + 0x35c, (u16)0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80045E90;
    set_reg(c, V0, R(V1) >> 24);
    set_reg(c, V0, R(V0) & 0xf);
    set_reg(c, AT, 0x80090000);
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, A1, R(AT) - 0x1118);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_80045E98;
L_80045E90:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
L_80045E98:;
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x80045ea0);
    load_word(c, A1, R(S0) + 0x2d0);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(A1) >> 4);
    set_reg(c, A1, R(A1) ^ 0x1);
    R(A1) = R(A1) & 0x1;
    guest_call(c, 0x80039f00, 0x80045eb8);
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80046B1C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x150);
    set_reg(c, SP, R(SP) - 0x50);
    store_word(c, R(SP) + 0x44, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x3c, R(S1));
    set_reg(c, S1, 0);
    store_word(c, R(SP) + 0x4c, R(RA));
    store_word(c, R(SP) + 0x48, R(S4));
    store_word(c, R(SP) + 0x40, R(S2));
    MEM_W32(R(SP) + 0x38, R(S0));
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80046C1C;
    set_reg(c, S4, 0x4);
    set_reg(c, S2, 0x800a0000);
    set_reg(c, S2, R(S2) - 0x50bc);
L_80046B54:;
    load_word(c, V0, R(GP) + 0x244);
    load_word(c, S0, R(S2));
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x800000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_80046B80;
    }
    load_byte(c, V0, R(S0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(S4);
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_80046C08;
    }
L_80046B80:;
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x2000000;
        if (guest_branch(c, taken))
            goto L_80046C08;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80046BA8;
    load_byte(c, V0, R(S0) + 0x388);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(S4)))
        goto L_80046C08;
L_80046BA8:;
    load_word(c, V0, R(S0) + 0x2cc);
    set_reg(c, V1, 0x20000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80046C08;
    load_word(c, V0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80046C08;
    R(A0) = R(S0);
    guest_call(c, 0x80040be4, 0x80046bd8);
    load_signed_half(c, V1, R(S0) + 0x29c);
    load_word(c, V0, R(S0) + 0x27c);
    load_signed_half(c, A0, R(S0) + 0x2a0);
    load_signed_half(c, A1, R(S0) + 0x29e);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(S0) + 0x27c, R(V0));
    load_word(c, V0, R(S0) + 0x284);
    load_word(c, V1, R(S0) + 0x280);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V1, R(V1) - R(A1));
    store_word(c, R(S0) + 0x284, R(V0));
    store_word(c, R(S0) + 0x280, R(V1));
L_80046C08:;
    load_word(c, V0, R(GP) + 0x150);
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < (s32)R(V0));
    R(S2) = R(S2) + 0x4;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046B54;
L_80046C1C:;
    load_word(c, V0, R(GP) + 0x150);
    guest_nop(c);
    R(S1) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80046CB0;
    set_reg(c, S2, 0x800a0000);
    set_reg(c, S2, R(S2) - 0x50bc);
L_80046C34:;
    load_word(c, S0, R(S2));
    guest_nop(c);
    load_word(c, V0, R(S0) + 0x27c);
    guest_nop(c);
    set_reg(c, A1, (u32)((s32)R(V0) >> 8));
    load_word(c, V0, R(S0) + 0x284);
    set_reg(c, V1, R(A1));
    R(A2) = (u32)((s32)R(V0) >> 8);
    if (guest_branch(c, (s32)R(A1) >= 0))
        goto L_80046C5C;
    set_reg(c, V1, R(A1) + 0x1ff);
L_80046C5C:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 9));
    store_half(c, R(S0) + 0x3c, R(V0));
    R(V0) = R(A2);
    if (guest_branch(c, (s32)R(A2) >= 0))
        goto L_80046C70;
    set_reg(c, V0, R(A2) + 0x1ff);
L_80046C70:;
    set_reg(c, A0, R(S0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    MEM_W16(R(S0) + 0x3e, (u16)R(V0));
    guest_call(c, 0x8003a824, 0x80046c80);
    set_reg(c, A0, R(S0));
    set_reg(c, A2, R(S3) + 0x38);
    set_reg(c, S2, R(S2) + 0x4);
    load_word(c, A1, R(A0) + 0x20);
    R(A3) = R(S3) + 0x78;
    guest_call(c, 0x80026828, 0x80046c98);
    load_word(c, V0, R(GP) + 0x150);
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80046C34;
    load_word(c, V0, R(GP) + 0x150);
L_80046CB0:;
    guest_nop(c);
    R(S1) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80046DF4;
    set_reg(c, S2, 0x20000000);
    set_reg(c, V0, R(S1) << 2);
L_80046CC4:;
    set_reg(c, AT, 0x800a0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) - 0x50bc);
    guest_nop(c);
    load_word(c, V1, R(S0) + 0x2cc);
    set_reg(c, V0, 0x21000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & R(S2);
        if (guest_branch(c, taken))
            goto L_80046D1C;
    }
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80046CFC;
    set_reg(c, A1, 0x4000);
    R(A2) = 0x1f00;
    guest_branch(c, true);
    goto L_80046D04;
L_80046CFC:;
    set_reg(c, A1, 0x80);
    set_reg(c, A2, 0x5f00);
L_80046D04:;
    guest_call(c, 0x800513b4, 0x80046d0c);
    R(A0) = R(S0);
    guest_call(c, 0x80051fc4, 0x80046d14);
    guest_branch(c, true);
    goto L_80046D2C;
L_80046D1C:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x80);
    R(A2) = 0x5f00;
    guest_call(c, 0x800513b4, 0x80046d2c);
L_80046D2C:;
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(S2));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x40;
        if (guest_branch(c, taken))
            goto L_80046D50;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_80046D50;
    R(A0) = R(S0);
    guest_call(c, 0x80045ecc, 0x80046d50);
L_80046D50:;
    load_word(c, A1, R(S0) + 0x20);
    load_word(c, A2, R(S0) + 0x2c4);
    R(A0) = R(S0);
    guest_call(c, 0x80028004, 0x80046d60);
    load_word(c, A1, R(S0) + 0x108);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_80046D90;
    load_half(c, V0, R(S0) + 0x16a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80046D90;
    load_word(c, A2, R(S0) + 0x2c4);
    R(A0) = R(S0);
    guest_call(c, 0x80028340, 0x80046d90);
L_80046D90:;
    load_word(c, V0, R(S0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    R(V1) = 0x220000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046DE0;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(A2) = R(SP) + 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046DE0;
    load_word(c, A0, R(S0) + 0x27c);
    load_word(c, A1, R(S0) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80024b70, 0x80046dcc);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80046DE0;
    load_word(c, A2, R(A0) + 0x2c4);
    R(A1) = R(SP) + 0x10;
    guest_call(c, 0x8003bb14, 0x80046de0);
L_80046DE0:;
    load_word(c, V0, R(GP) + 0x150);
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) << 2;
        if (guest_branch(c, taken))
            goto L_80046CC4;
    }
L_80046DF4:;
    load_word(c, RA, R(SP) + 0x4c);
    load_word(c, S4, R(SP) + 0x48);
    load_word(c, S3, R(SP) + 0x44);
    load_word(c, S2, R(SP) + 0x40);
    load_word(c, S1, R(SP) + 0x3c);
    load_word(c, S0, R(SP) + 0x38);
    set_reg(c, SP, R(SP) + 0x50);
    guest_return(c);
    return true;
}

bool nc_psx2_80046E18(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x2c, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x30, R(RA));
    set_reg(c, A1, 0x80090000);
    set_reg(c, A1, R(A1) - 0x1104);
    R(V0) = nc_lwl(c, R(A1) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A1), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A1) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A1) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x13, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x10, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x17, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x14, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S1) + 0x38);
    set_reg(c, A1, R(SP) + 0x10);
    R(A2) = R(SP) + 0x18;
    guest_call(c, 0x8007a320, 0x80046e68);
    set_reg(c, S0, R(S0) << 16);
    load_word(c, V0, R(SP) + 0x18);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    nc_mult(c, R(S0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_80046E88;
    set_reg(c, V1, R(V1) + 0x1ff);
L_80046E88:;
    load_half(c, V0, R(S1) + 0x18);
    set_reg(c, V1, (u32)((s32)R(V1) >> 9));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(S1) + 0x18, R(V0));
    load_word(c, V0, R(SP) + 0x20);
    guest_nop(c);
    nc_mult(c, R(S0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_80046EB4;
    set_reg(c, V1, R(V1) + 0x1ff);
L_80046EB4:;
    load_half(c, V0, R(S1) + 0x1c);
    set_reg(c, V1, (u32)((s32)R(V1) >> 9));
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) + 0x1c, R(V0));
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_80046EDC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x2c, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x30, R(RA));
    set_reg(c, A1, 0x80090000);
    set_reg(c, A1, R(A1) - 0x10fc);
    R(V0) = nc_lwl(c, R(A1) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A1), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A1) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A1) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x13, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x10, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x17, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x14, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S1) + 0x38);
    set_reg(c, A1, R(SP) + 0x10);
    R(A2) = R(SP) + 0x18;
    guest_call(c, 0x8007a320, 0x80046f2c);
    set_reg(c, S0, R(S0) << 16);
    load_word(c, V0, R(SP) + 0x18);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    nc_mult(c, R(S0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_80046F4C;
    set_reg(c, V1, R(V1) + 0x1ff);
L_80046F4C:;
    load_half(c, V0, R(S1) + 0x18);
    set_reg(c, V1, (u32)((s32)R(V1) >> 9));
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) + 0x18, R(V0));
    load_word(c, V0, R(SP) + 0x20);
    guest_nop(c);
    nc_mult(c, R(S0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_80046F78;
    set_reg(c, V1, R(V1) + 0x1ff);
L_80046F78:;
    load_half(c, V0, R(S1) + 0x1c);
    set_reg(c, V1, (u32)((s32)R(V1) >> 9));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(S1) + 0x1c, R(V0));
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_80046FA0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x20, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, S1, R(A1));
    set_reg(c, A2, R(A2) << 4);
    store_word(c, R(SP) + 0x3c, R(RA));
    store_word(c, R(SP) + 0x38, R(FP));
    store_word(c, R(SP) + 0x34, R(S7));
    store_word(c, R(SP) + 0x30, R(S6));
    store_word(c, R(SP) + 0x2c, R(S5));
    store_word(c, R(SP) + 0x28, R(S4));
    store_word(c, R(SP) + 0x24, R(S3));
    store_word(c, R(SP) + 0x18, R(S0));
    load_word(c, V0, R(S2) + 0x20);
    load_word(c, V1, R(S2) + 0x20);
    load_word(c, S3, R(SP) + 0x50);
    load_word(c, V0, R(V0) + 0x4);
    load_word(c, S6, R(V1) + 0x48);
    load_word(c, V0, R(V0) + 0x40);
    set_reg(c, S7, R(A3));
    store_word(c, R(SP) + 0x10, R(A2));
    load_word(c, S4, R(S2) + 0x27c);
    load_word(c, S0, R(S2) + 0x284);
    load_word(c, FP, R(S2) + 0x280);
    set_reg(c, S6, R(S6) + R(V0));
    set_reg(c, S5, R(S6) - R(A2));
    set_reg(c, A0, R(S5));
    set_reg(c, S4, (u32)((s32)R(S4) >> 8));
    R(S0) = (u32)((s32)R(S0) >> 8);
    guest_call(c, 0x8003531c, 0x8004701c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S7));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S5));
    set_reg(c, T0, c->lo);
    R(S5) = (u32)((s32)R(T0) >> 14);
    guest_call(c, 0x80035338, 0x80047038);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S7));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S0, R(S0) + R(S5));
    set_reg(c, S0, -R(S0));
    store_word(c, R(S1) + 0x160, R(S2));
    load_word(c, V1, R(S1) + 0x160);
    set_reg(c, S3, R(S3) - R(FP));
    store_half(c, R(S1) + 0x1c, R(S0));
    store_half(c, R(S1) + 0x4, R(S0));
    store_half(c, R(S1) + 0x1a, R(S3));
    store_half(c, R(S1) + 0x2, R(S3));
    set_reg(c, T0, c->lo);
    set_reg(c, V0, (u32)((s32)R(T0) >> 14));
    set_reg(c, S4, R(S4) + R(V0));
    store_half(c, R(S1) + 0x18, R(S4));
    store_half(c, R(S1), R(S4));
    load_word(c, V0, R(S2) + 0x27c);
    guest_nop(c);
    store_word(c, R(S1) + 0x150, R(V0));
    load_word(c, V0, R(V1) + 0x284);
    set_reg(c, A0, R(S7));
    store_word(c, R(S1) + 0x158, R(V0));
    load_word(c, T0, R(SP) + 0x10);
    set_reg(c, A2, R(S1));
    R(A1) = R(T0) - R(S6);
    guest_call(c, 0x80047128, 0x800470a4);
    store_half(c, R(S1) + 0xa, R(V0));
    load_word(c, RA, R(SP) + 0x3c);
    load_word(c, FP, R(SP) + 0x38);
    load_word(c, S7, R(SP) + 0x34);
    load_word(c, S6, R(SP) + 0x30);
    load_word(c, S5, R(SP) + 0x2c);
    load_word(c, S4, R(SP) + 0x28);
    load_word(c, S3, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_8004FCB8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x170);
    store_word(c, R(SP) + 0x164, R(S1));
    set_reg(c, S1, R(A0));
    set_reg(c, A0, R(SP) + 0x158);
    store_word(c, R(SP) + 0x16c, R(RA));
    store_word(c, R(SP) + 0x168, R(S2));
    MEM_W32(R(SP) + 0x160, R(S0));
    guest_call(c, 0x8003d8ac, 0x8004fcd8);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) - 0x3ffa);
    guest_nop(c);
    R(S2) = R(V0);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004FD00;
    set_reg(c, V0, R(S2) << 16);
    set_reg(c, S0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, 0xffffffff);
    if (guest_branch(c, R(S0) != R(V0)))
        goto L_8004FD08;
L_8004FD00:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004FE6C;
L_8004FD08:;
    R(A0) = R(S1);
    guest_call(c, 0x8004fb2c, 0x8004fd10);
    set_reg(c, V1, R(S0) << 3);
    set_reg(c, V1, R(V1) + R(S0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xf38);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_signed_half(c, V0, R(V1) + 0xa);
    set_reg(c, A0, R(S0));
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, R(V0) << 8);
    store_word(c, R(S1) + 0x27c, R(V0));
    load_signed_half(c, V0, R(V1) + 0xc);
    set_reg(c, A1, R(SP) + 0x18);
    store_half(c, R(S1) + 0x360, R(S2));
    set_reg(c, V0, R(V0) << 8);
    MEM_W32(R(S1) + 0x284, R(V0));
    guest_call(c, 0x8001fbc8, 0x8004fd54);
    load_signed_half(c, V0, R(SP) + 0x158);
    guest_nop(c);
    R(V1) = 0x10000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004FD8C;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x2c8, R(V0));
    load_signed_half(c, V0, R(SP) + 0x22);
    guest_nop(c);
    store_word(c, R(S1) + 0x2dc, R(V0));
    load_half(c, V0, R(SP) + 0x26);
    R(V0) = R(V0) << 2;
    guest_branch(c, true);
    goto L_8004FDB8;
L_8004FD8C:;
    set_reg(c, V1, 0xfffe0000);
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x2c8, R(V0));
    load_signed_half(c, V0, R(SP) + 0x20);
    guest_nop(c);
    store_word(c, R(S1) + 0x2dc, R(V0));
    load_half(c, V0, R(SP) + 0x24);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
L_8004FDB8:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) + 0x4168);
    guest_nop(c);
    store_word(c, R(S1) + 0x2e0, R(V0));
    load_word(c, V0, R(S1) + 0x2dc);
    load_word(c, V1, R(S1) + 0x9c);
    set_reg(c, V0, -R(V0));
    MEM_W32(R(S1) + 0x280, R(V0));
    if (guest_branch(c, R(V1) == 0))
        goto L_8004FE48;
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0);
    R(A2) = 0;
    guest_call(c, 0x80043cbc, 0x8004fdf0);
    set_reg(c, S0, R(SP) + 0x38);
    set_reg(c, A1, R(S0));
    load_word(c, A0, R(S1) + 0x40);
    R(A2) = 0;
    guest_call(c, 0x80035400, 0x8004fe04);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S0));
    set_reg(c, V0, 0xffffffff);
    store_word(c, R(SP) + 0x10, R(V0));
    load_word(c, A2, R(S1) + 0x30c);
    R(A3) = 0;
    guest_call(c, 0x80035840, 0x8004fe20);
    load_word(c, A0, R(S1) + 0x20);
    load_word(c, A1, R(S1) + 0x9c);
    R(A2) = R(SP) + 0x28;
    guest_call(c, 0x8003433c, 0x8004fe30);
    load_word(c, V0, R(S1) + 0x2dc);
    load_word(c, V1, R(SP) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, -R(V0));
    store_word(c, R(S1) + 0x280, R(V0));
L_8004FE48:;
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) + 0x779c);
    set_reg(c, V0, R(V0) | 0x400);
    store_word(c, R(S1) + 0x2c8, R(V0));
    load_half(c, V1, R(A0));
    set_reg(c, V0, 0);
    set_reg(c, V1, R(V1) & 0xff7f);
    store_half(c, R(A0), R(V1));
L_8004FE6C:;
    load_word(c, RA, R(SP) + 0x16c);
    load_word(c, S2, R(SP) + 0x168);
    load_word(c, S1, R(SP) + 0x164);
    load_word(c, S0, R(SP) + 0x160);
    set_reg(c, SP, R(SP) + 0x170);
    guest_return(c);
    return true;
}

bool nc_psx2_80051034(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x38, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x44, R(RA));
    store_word(c, R(SP) + 0x40, R(S2));
    store_word(c, R(SP) + 0x3c, R(S1));
    load_word(c, A0, R(S0) + 0x18);
    set_reg(c, A2, R(SP) + 0x20);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    store_half(c, R(SP) + 0x10, R(A0));
    set_reg(c, A0, R(A0) << 16);
    load_word(c, A1, R(S0) + 0x20);
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    store_half(c, R(SP) + 0x14, R(A1));
    set_reg(c, A1, R(A1) << 16);
    load_word(c, V0, R(S0) + 0x1c);
    set_reg(c, A1, (u32)((s32)R(A1) >> 16));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(V0) + 0x10);
    MEM_W16(R(SP) + 0x12, (u16)R(V0));
    guest_call(c, 0x80024b70, 0x8005108c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80051200;
    load_half(c, V0, R(SP) + 0x24);
    load_word(c, V1, R(S0) + 0x1c);
    load_signed_half(c, A0, R(S0) + 0x2a);
    store_half(c, R(S0) + 0x4, R(V0));
    set_reg(c, V0, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, -R(V0));
    set_reg(c, A2, R(V0) + 0x10);
    set_reg(c, A1, R(A0));
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, V1, -R(V1));
    set_reg(c, A0, R(V1) + 0x10);
    set_reg(c, S1, R(V0) - 0x10);
    load_word(c, V0, R(SP) + 0x20);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    R(S2) = R(V1) - 0x10;
    if (guest_branch(c, R(V0) == 0))
        goto L_80051100;
    load_signed_half(c, V1, R(SP) + 0x26);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(V1) < (s32)R(A2);
        if (guest_branch(c, taken))
            goto L_80051100;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = -R(A1);
        if (guest_branch(c, taken))
            goto L_80051100;
    }
    MEM_W16(R(S0) + 0x2a, (u16)R(V0));
    guest_branch(c, true);
    goto L_80051210;
L_80051100:;
    load_word(c, V1, R(SP) + 0x20);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4000;
        if (guest_branch(c, taken))
            goto L_80051178;
    }
    load_signed_half(c, A2, R(SP) + 0x2a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x4000;
        if (guest_branch(c, taken))
            goto L_80051178;
    }
    set_reg(c, V0, (s32)R(A2) < (s32)R(S2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x4000;
        if (guest_branch(c, taken))
            goto L_80051178;
    }
    set_reg(c, V0, 0x10000000);
    set_reg(c, V0, R(V1) & R(V0));
    R(V1) = 0x8000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_80051160;
    load_byte(c, V0, R(S0));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x6);
    store_byte(c, R(S0), R(V0));
    load_word(c, V0, R(SP) + 0x20);
    R(V0) = R(V0) & R(V1);
    guest_branch(c, true);
    goto L_800511C0;
L_80051160:;
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x80050ecc, 0x8005116c);
    load_word(c, V1, R(SP) + 0x20);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4000);
L_80051178:;
    if (guest_branch(c, R(V0) == 0))
        goto L_800511E0;
    load_signed_half(c, A2, R(SP) + 0x28);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(A2) < (s32)R(S2);
        if (guest_branch(c, taken))
            goto L_800511E0;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_800511E0;
    R(A0) = R(S0);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_800511D8;
    load_byte(c, V0, R(S0));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x6);
    store_byte(c, R(S0), R(V0));
    load_word(c, V0, R(SP) + 0x20);
    set_reg(c, V1, 0x40000000);
    set_reg(c, V0, R(V0) & R(V1));
L_800511C0:;
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80051398;
    R(A1) = R(S1);
    guest_call(c, 0x80050fe0, 0x800511d0);
    guest_branch(c, true);
    goto L_80051398;
L_800511D8:;
    R(A1) = R(S1);
    guest_call(c, 0x80050ecc, 0x800511e0);
L_800511E0:;
    load_word(c, V0, R(SP) + 0x20);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x5000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80051210;
    load_byte(c, V0, R(S0));
    R(V0) = R(V0) | 0x4;
    guest_branch(c, true);
    goto L_8005120C;
L_80051200:;
    load_byte(c, V0, R(S0));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x6);
L_8005120C:;
    store_byte(c, R(S0), R(V0));
L_80051210:;
    load_byte(c, V1, R(S0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x8;
        if (guest_branch(c, taken))
            goto L_80051398;
    }
    R(A0) = R(SP) + 0x10;
    if (guest_branch(c, R(V0) == 0))
        goto L_8005124C;
    load_signed_half(c, V0, R(S0) + 0x2a);
    load_word(c, V1, R(S0) + 0x1c);
    load_half(c, A0, R(S0) + 0x2a);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, A0, R(A0) - 0x3e8);
    store_word(c, R(S0) + 0x1c, R(V1));
    MEM_W16(R(S0) + 0x2a, (u16)R(A0));
    guest_branch(c, true);
    goto L_80051398;
L_8005124C:;
    load_signed_half(c, V1, R(S0) + 0x2a);
    load_word(c, V0, R(S0) + 0x8);
    load_signed_half(c, A1, R(S0) + 0x2a);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_80051264;
    set_reg(c, V1, -R(V1));
L_80051264:;
    set_reg(c, V0, R(V0) + R(V1));
    if (guest_branch(c, (s32)R(A1) >= 0))
        goto L_80051274;
    set_reg(c, A1, -R(A1));
L_80051274:;
    store_word(c, R(S0) + 0x8, R(V0));
    load_word(c, V0, R(S0) + 0x10);
    load_half(c, V1, R(S0) + 0x28);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 24));
    store_word(c, R(S0) + 0x10, R(V0));
    store_half(c, R(SP) + 0x18, R(V1));
    load_half(c, V0, R(S0) + 0x2c);
    set_reg(c, A1, R(SP) + 0x18);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    MEM_W16(R(SP) + 0x1c, (u16)R(V0));
    guest_call(c, 0x8003f760, 0x800512ac);
    R(A1) = 0x2fff;
    if (guest_branch(c, R(V0) == 0))
        goto L_8005135C;
    load_byte(c, V0, R(S0) + 0x1);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V1, R(V0) & 0xff);
    nc_div(c, R(A1), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V1) != 0))
        goto L_800512D4;
    nc_break(c, 0x800512d0, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800512D4:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(V1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800512EC;
    }
    if (guest_branch(c, R(A1) != R(AT)))
        goto L_800512EC;
    nc_break(c, 0x800512e8, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800512EC:;
    set_reg(c, A1, c->lo);
    set_reg(c, A2, 0x2);
    store_byte(c, R(S0) + 0x1, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c52);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80051308);
    load_half(c, V0, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 8);
    store_half(c, R(S0) + 0x28, R(V0));
    load_half(c, V0, R(SP) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 8);
    store_half(c, R(S0) + 0x2c, R(V0));
    load_signed_half(c, V0, R(SP) + 0x18);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80051398;
    load_signed_half(c, V0, R(SP) + 0x1c);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80051398;
    load_byte(c, V0, R(S0));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x8);
    MEM_W8(R(S0), (u8)R(V0));
    guest_branch(c, true);
    goto L_80051398;
L_8005135C:;
    load_signed_half(c, A0, R(S0) + 0x28);
    load_word(c, V0, R(S0) + 0x18);
    load_signed_half(c, A1, R(S0) + 0x2a);
    load_word(c, V1, R(S0) + 0x1c);
    set_reg(c, V0, R(V0) - R(A0));
    load_signed_half(c, A0, R(S0) + 0x2c);
    store_word(c, R(S0) + 0x18, R(V0));
    load_word(c, V0, R(S0) + 0x20);
    set_reg(c, V1, R(V1) - R(A1));
    store_word(c, R(S0) + 0x1c, R(V1));
    load_half(c, V1, R(S0) + 0x2a);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V1, R(V1) - 0x3e8);
    store_word(c, R(S0) + 0x20, R(V0));
    store_half(c, R(S0) + 0x2a, R(V1));
L_80051398:;
    load_word(c, RA, R(SP) + 0x44);
    load_word(c, S2, R(SP) + 0x40);
    load_word(c, S1, R(SP) + 0x3c);
    load_word(c, S0, R(SP) + 0x38);
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}

bool nc_psx2_8003B2C0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x40, R(S0));
    set_reg(c, S0, 0x800d0000);
    load_word(c, S0, R(S0) - 0x163c);
    store_word(c, R(SP) + 0x50, R(S4));
    set_reg(c, S4, R(A0));
    store_word(c, R(SP) + 0x54, R(RA));
    store_word(c, R(SP) + 0x4c, R(S3));
    store_word(c, R(SP) + 0x48, R(S2));
    MEM_W32(R(SP) + 0x44, R(S1));
    if (guest_branch(c, R(S0) == 0))
        goto L_8003B5B4;
    set_reg(c, V1, 0xfffb0000);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) + 0x779c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003B5B4;
    R(A0) = R(S0);
    guest_call(c, 0x8003a5d8, 0x8003b320);
    load_signed_half(c, A0, R(S0) + 0x29c);
    load_signed_half(c, A1, R(S0) + 0x2a0);
    load_word(c, V1, R(S0) + 0x284);
    load_word(c, V0, R(S0) + 0x27c);
    set_reg(c, V1, R(V1) - R(A1));
    store_word(c, R(S0) + 0x284, R(V1));
    load_signed_half(c, V1, R(S0) + 0x29e);
    set_reg(c, V0, R(V0) + R(A0));
    store_word(c, R(S0) + 0x27c, R(V0));
    load_word(c, V0, R(S0) + 0x280);
    load_word(c, A0, R(S0) + 0x27c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, S2, (u32)((s32)R(A0) >> 8));
    store_word(c, R(S0) + 0x280, R(V0));
    load_signed_half(c, V0, R(S4));
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) + 0x7748);
    set_reg(c, V0, R(V0) - R(S2));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(S0) + 0x284);
    load_signed_half(c, V0, R(S4) + 0x4);
    set_reg(c, S1, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, -R(V0));
    set_reg(c, A3, c->lo);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) + 0x7750);
    set_reg(c, V0, R(V0) - R(S1));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, R(SP) + 0x18);
    set_reg(c, A0, R(S2));
    set_reg(c, A1, R(S1));
    set_reg(c, V1, c->lo);
    R(S3) = R(A3) + R(V1);
    guest_call(c, 0x80024b70, 0x8003b3a8);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003B3C0;
    set_reg(c, A1, R(SP) + 0x18);
    set_reg(c, A2, R(S2));
    R(A3) = R(S1);
    guest_call(c, 0x8003a8c0, 0x8003b3c0);
L_8003B3C0:;
    R(V0) = R(S2);
    if (guest_branch(c, (s32)R(S2) >= 0))
        goto L_8003B3CC;
    set_reg(c, V0, R(S2) + 0x1ff);
L_8003B3CC:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    store_half(c, R(S0) + 0x3c, R(V0));
    R(V0) = R(S1);
    if (guest_branch(c, (s32)R(S1) >= 0))
        goto L_8003B3E0;
    set_reg(c, V0, R(S1) + 0x1ff);
L_8003B3E0:;
    load_word(c, V1, R(S0) + 0x20);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    MEM_W16(R(S0) + 0x3e, (u16)R(V0));
    if (guest_branch(c, R(V1) == 0))
        goto L_8003B5B4;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S2));
    R(A2) = R(S1);
    guest_call(c, 0x8003a824, 0x8003b400);
    if (guest_branch(c, (s32)R(S3) < 0))
        goto L_8003B424;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x7c14);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 9);
    set_reg(c, V0, (s32)R(S3) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003B440;
L_8003B424:;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, 0x800000);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, R(V1) | 0x20);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003B5A4;
L_8003B440:;
    R(A0) = R(S0);
    guest_call(c, 0x8003b938, 0x8003b448);
    set_reg(c, A0, R(S0));
    set_reg(c, A2, R(S4) + 0x38);
    load_word(c, A1, R(S0) + 0x20);
    R(A3) = R(S4) + 0x78;
    guest_call(c, 0x80026828, 0x8003b45c);
    set_reg(c, A0, R(S0));
    R(A1) = 0;
    guest_call(c, 0x8003cb18, 0x8003b468);
    set_reg(c, A0, R(S0));
    set_reg(c, S1, R(V0));
    load_word(c, A1, R(S0) + 0x20);
    R(A2) = R(S1);
    guest_call(c, 0x80028004, 0x8003b47c);
    load_word(c, A1, R(S0) + 0x108);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_8003B4A8;
    load_half(c, V0, R(S0) + 0x16a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003B4A8;
    R(A2) = R(S1);
    guest_call(c, 0x80028340, 0x8003b4a8);
L_8003B4A8:;
    load_word(c, V1, R(S0) + 0x2c8);
    set_reg(c, V0, 0x100000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x80000;
        if (guest_branch(c, taken))
            goto L_8003B4F0;
    }
    set_reg(c, V0, R(V1) & R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003B50C;
    set_reg(c, A1, R(S0) + 0x27c);
    load_word(c, A2, R(S0) + 0x2dc);
    load_signed_half(c, V0, R(S0) + 0x370);
    set_reg(c, A3, R(S0) + 0x372);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, A2, -R(A2));
    MEM_W32(R(SP) + 0x10, R(V0));
    guest_call(c, 0x8003b5d8, 0x8003b4e8);
    guest_branch(c, true);
    goto L_8003B50C;
L_8003B4F0:;
    set_reg(c, V0, 0x220000);
    set_reg(c, V0, R(V1) & R(V0));
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003B50C;
    set_reg(c, A1, R(SP) + 0x18);
    R(A2) = R(S1);
    guest_call(c, 0x8003bb14, 0x8003b50c);
L_8003B50C:;
    load_word(c, A0, R(S0) + 0x18);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8003B594;
    guest_call(c, 0x8003ac60, 0x8003b524);
    load_word(c, V0, R(S0) + 0x18);
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x4);
    load_half(c, V0, R(V0) + 0x18);
    guest_nop(c);
    store_half(c, R(V1) + 0x10, R(V0));
    load_word(c, V0, R(S0) + 0x18);
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x4);
    load_half(c, V0, R(V0) + 0x1a);
    guest_nop(c);
    store_half(c, R(V1) + 0x12, R(V0));
    load_word(c, V0, R(S0) + 0x18);
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x4);
    load_half(c, V0, R(V0) + 0x1c);
    set_reg(c, A0, R(S0));
    store_half(c, R(V1) + 0x14, R(V0));
    load_word(c, V0, R(S0) + 0x18);
    set_reg(c, A2, R(S4) + 0x38);
    load_word(c, A1, R(V0) + 0x4);
    R(A3) = R(S4) + 0x78;
    guest_call(c, 0x80026828, 0x8003b580);
    load_word(c, V0, R(S0) + 0x18);
    set_reg(c, A0, R(S0));
    load_word(c, A1, R(V0) + 0x4);
    R(A2) = R(S1);
    guest_call(c, 0x80028004, 0x8003b594);
L_8003B594:;
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x40000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_8003B5A4:;
    R(A0) = R(S0);
    guest_call(c, 0x8006f750, 0x8003b5ac);
    R(A0) = R(S0);
    guest_call(c, 0x80052d78, 0x8003b5b4);
L_8003B5B4:;
    load_word(c, RA, R(SP) + 0x54);
    load_word(c, S4, R(SP) + 0x50);
    load_word(c, S3, R(SP) + 0x4c);
    load_word(c, S2, R(SP) + 0x48);
    load_word(c, S1, R(SP) + 0x44);
    load_word(c, S0, R(SP) + 0x40);
    set_reg(c, SP, R(SP) + 0x58);
    guest_return(c);
    return true;
}

bool nc_psx2_8003CD4C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x2c, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x38, R(RA));
    store_word(c, R(SP) + 0x34, R(S3));
    store_word(c, R(SP) + 0x30, R(S2));
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, A1, 0x80090000);
    set_reg(c, A1, R(A1) - 0x1128);
    R(V0) = nc_lwl(c, R(A1) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A1), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    nc_swl(c, R(SP) + 0x23, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x20, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A1, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(A1) & 0x20);
    R(S3) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003CF40;
    set_reg(c, V0, R(A1) & 0x200);
    R(A0) = 0xfffb0000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8003CF04;
    set_reg(c, V0, 0xfffffcdf);
    load_word(c, V1, R(S1) + 0x4);
    set_reg(c, V0, R(A1) & R(V0));
    store_word(c, R(S1) + 0x2c8, R(V0));
    load_word(c, V0, R(V1) + 0x2d0);
    set_reg(c, A0, R(A0) | 0xffff);
    set_reg(c, V0, R(V0) & R(A0));
    store_word(c, R(V1) + 0x2d0, R(V0));
    load_word(c, A0, R(S1) + 0x4);
    load_word(c, V0, R(S1) + 0x27c);
    load_word(c, V1, R(A0) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S1) + 0x284);
    load_word(c, V1, R(A0) + 0x284);
    set_reg(c, A1, c->lo);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A1) + R(V1);
    guest_call(c, 0x800475e4, 0x8003ce04);
    set_reg(c, V0, (s32)R(V0) < 301);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xd;
        if (guest_branch(c, taken))
            goto L_8003CE84;
    }
    load_word(c, A0, R(S1) + 0x4);
    guest_nop(c);
    load_byte(c, V1, R(A0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V1) = R(SP) + 0x20;
        if (guest_branch(c, taken))
            goto L_8003CE84;
    }
    set_reg(c, A1, R(SP) + 0x24);
L_8003CE2C:;
    load_byte(c, S2, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(S2) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S2) << 2;
        if (guest_branch(c, taken))
            goto L_8003CE74;
    }
    set_reg(c, V0, R(V0) + R(A0));
    load_word(c, S0, R(V0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_8003CE74;
    load_word(c, V0, R(S0) + 0x3c);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003CEAC;
L_8003CE74:;
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003CE2C;
L_8003CE84:;
    set_reg(c, A0, 0);
    set_reg(c, A2, R(S1));
    store_word(c, R(SP) + 0x10, R(S3));
    store_word(c, R(SP) + 0x14, 0);
    store_word(c, R(SP) + 0x18, 0);
    load_word(c, A1, R(A2) + 0x4);
    R(A3) = 0;
    guest_call(c, 0x8004e2a0, 0x8003cea4);
    guest_branch(c, true);
    goto L_8003CF48;
L_8003CEAC:;
    load_word(c, V1, R(S1));
    load_word(c, V0, R(S1) + 0x27c);
    load_word(c, A0, R(V1) + 0x27c);
    load_word(c, A1, R(V1) + 0x284);
    set_reg(c, A0, R(A0) - R(V0));
    load_word(c, V0, R(S1) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, R(A1) - R(V0));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80047684, 0x8003ced4);
    set_reg(c, A2, R(V0));
    load_word(c, A0, R(S1) + 0x4);
    load_word(c, A1, R(S0) + 0x3c);
    R(A3) = 0x4;
    guest_call(c, 0x8005f2bc, 0x8003cee8);
    set_reg(c, A2, R(S2));
    load_word(c, A0, R(S1) + 0x4);
    load_word(c, A1, R(S0) + 0x3c);
    R(A3) = 0;
    guest_call(c, 0x80051c40, 0x8003cefc);
    R(S3) = R(V0);
    guest_branch(c, true);
    goto L_8003CE84;
L_8003CF04:;
    set_reg(c, V0, 0xfffffedf);
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xfb0);
    set_reg(c, V0, R(A1) & R(V0));
    MEM_W32(R(S1) + 0x2c8, R(V0));
    guest_call(c, 0x80073dac, 0x8003cf1c);
    set_reg(c, A1, 0x1);
    set_reg(c, A2, 0);
    load_word(c, A0, R(S1) + 0x1c);
    R(S0) = R(V0);
    guest_call(c, 0x8002d580, 0x8003cf30);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8003cf38);
    guest_branch(c, true);
    goto L_8003CF48;
L_8003CF40:;
    R(A0) = R(S1);
    guest_call(c, 0x8003ccf8, 0x8003cf48);
L_8003CF48:;
    load_word(c, RA, R(SP) + 0x38);
    load_word(c, S3, R(SP) + 0x34);
    load_word(c, S2, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_80041A50(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x170);
    store_word(c, R(SP) + 0x15c, R(S5));
    set_reg(c, S5, R(A0));
    store_word(c, R(SP) + 0x16c, R(RA));
    store_word(c, R(SP) + 0x168, R(FP));
    store_word(c, R(SP) + 0x164, R(S7));
    store_word(c, R(SP) + 0x160, R(S6));
    store_word(c, R(SP) + 0x158, R(S4));
    store_word(c, R(SP) + 0x154, R(S3));
    store_word(c, R(SP) + 0x150, R(S2));
    store_word(c, R(SP) + 0x14c, R(S1));
    store_word(c, R(SP) + 0x148, R(S0));
    load_word(c, A0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x8000);
    R(A2) = 0x2000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80041EA0;
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(A2));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041EA0;
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xf8c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x10;
        if (guest_branch(c, taken))
            goto L_80041EA0;
    }
    load_byte(c, A1, R(S5) + 0x388);
    guest_nop(c);
    if (guest_branch(c, R(A1) == R(V0)))
        goto L_80041EA0;
    load_word(c, V0, R(S5) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x9;
        if (guest_branch(c, taken))
            goto L_80041EA0;
    }
    load_byte(c, V1, R(S5) + 0x38a);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x22;
        if (guest_branch(c, taken))
            goto L_80041EA0;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_80041EA0;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80041EA0;
    load_byte(c, V1, R(S5) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = R(V1) & 0xff;
    if (guest_branch(c, R(V0) != 0))
        goto L_80041EA0;
    set_reg(c, V0, 0x18);
    {
        const bool taken = R(V1) == R(V0);
        R(V1) = 0x20000;
        if (guest_branch(c, taken))
            goto L_80041EA0;
    }
    load_word(c, V0, R(S5) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & R(A2);
        if (guest_branch(c, taken))
            goto L_80041EA0;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_80041B4C;
    }
    if (guest_branch(c, R(A1) == R(V0)))
        goto L_80041EA0;
L_80041B4C:;
    load_word(c, V0, R(S5) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_80041B84;
    }
    set_reg(c, V0, R(A0) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80041B84;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) + 0x4ca4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 4);
    if (guest_branch(c, R(V0) != 0))
        goto L_80041EA0;
L_80041B84:;
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf8c);
    guest_nop(c);
    R(T1) = 0;
    if (guest_branch(c, R(A0) == 0))
        goto L_80041EA0;
    set_reg(c, T2, R(SP) + 0x10);
    store_word(c, R(SP) + 0x118, R(T2));
    set_reg(c, T2, R(SP) + 0x90);
    store_word(c, R(SP) + 0x110, R(T2));
L_80041BA8:;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x4c6c);
    set_reg(c, V1, R(T1) << 4);
    set_reg(c, A3, R(V0) + R(V1));
    set_reg(c, V1, R(A0) - R(T1));
    set_reg(c, V0, R(V1) < 0x10);
    R(T0) = 0x10;
    if (guest_branch(c, R(V0) == 0))
        goto L_80041BCC;
    set_reg(c, T0, R(V1));
L_80041BCC:;
    R(FP) = 0;
    if (guest_branch(c, (s32)R(T0) <= 0))
        goto L_80041C64;
    set_reg(c, A0, R(A3) + 0xc);
    load_word(c, A2, R(SP) + 0x110);
    load_word(c, A1, R(SP) + 0x118);
L_80041BE0:;
    load_word(c, V0, R(A3));
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1), R(V0));
    load_word(c, V0, R(A0) - 0x8);
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x2, R(V0));
    load_word(c, V0, R(A0) - 0x4);
    load_half(c, V1, R(A0));
    set_reg(c, FP, R(FP) + 0x1);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x4, R(V0));
    load_word(c, V1, R(A3));
    load_half(c, V0, R(A0));
    set_reg(c, A1, R(A1) + 0x8);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A2), R(V0));
    load_word(c, V1, R(A0) - 0x8);
    load_half(c, V0, R(A0));
    set_reg(c, A3, R(A3) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A2) + 0x2, R(V0));
    load_word(c, V1, R(A0) - 0x4);
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(A2) + 0x4, R(V0));
    set_reg(c, V0, (s32)R(FP) < (s32)R(T0));
    R(A2) = R(A2) + 0x8;
    if (guest_branch(c, R(V0) != 0))
        goto L_80041BE0;
L_80041C64:;
    set_reg(c, S7, 0);
    set_reg(c, V0, 0x20);
L_80041C6C:;
    {
        const bool taken = R(S7) == R(V0);
        R(V0) = R(S7) << 2;
        if (guest_branch(c, taken))
            goto L_80041E78;
    }
    set_reg(c, V0, R(V0) + R(S5));
    load_word(c, S4, R(V0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(S4) == 0))
        goto L_80041E78;
    load_word(c, S3, R(S4) + 0x3c);
    guest_nop(c);
    if (guest_branch(c, R(S3) == 0))
        goto L_80041E78;
    load_word(c, V0, R(S4) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    R(S6) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80041E78;
    set_reg(c, S2, R(S3) + 0x8);
L_80041CB4:;
    R(S0) = 0;
    if (guest_branch(c, (s32)R(FP) <= 0))
        goto L_80041E58;
    set_reg(c, S1, R(T1));
L_80041CC0:;
    set_reg(c, A2, R(S0) << 3);
    load_word(c, T2, R(SP) + 0x110);
    load_signed_half(c, A0, R(S2) + 0x4);
    load_word(c, A1, R(S3));
    set_reg(c, A3, R(T2) + R(A2));
    load_signed_half(c, V1, R(A3));
    set_reg(c, V0, R(A1) - R(A0));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(A1) + R(A0);
    if (guest_branch(c, R(V1) != 0))
        goto L_80041E48;
    load_word(c, T2, R(SP) + 0x118);
    guest_nop(c);
    set_reg(c, A2, R(T2) + R(A2));
    load_signed_half(c, V1, R(A2));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041E48;
    load_word(c, A1, R(S2) - 0x4);
    load_signed_half(c, V1, R(A3) + 0x2);
    set_reg(c, V0, R(A1) - R(A0));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(A1) + R(A0);
    if (guest_branch(c, R(V1) != 0))
        goto L_80041E48;
    load_signed_half(c, V1, R(A2) + 0x2);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041E48;
    load_word(c, A1, R(S2));
    load_signed_half(c, V1, R(A3) + 0x4);
    set_reg(c, V0, R(A1) - R(A0));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    R(V0) = R(A1) + R(A0);
    if (guest_branch(c, R(V1) != 0))
        goto L_80041E48;
    load_signed_half(c, V1, R(A2) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_80041E48;
    }
    load_word(c, A1, R(S5) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(A1) & R(V0));
    R(A0) = R(S5);
    if (guest_branch(c, R(V0) == 0))
        goto L_80041D88;
    MEM_W32(R(SP) + 0x140, R(T1));
    guest_call(c, 0x80051fa0, 0x80041d7c);
    load_word(c, T1, R(SP) + 0x140);
    R(S6) = R(S6) + 0x1;
    guest_branch(c, true);
    goto L_80041E5C;
L_80041D88:;
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) + 0x4c74);
    set_reg(c, V0, R(S1) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, A0, R(V0));
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_80041E24;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x4000000);
    set_reg(c, V1, R(V1) & R(V0));
    if (guest_branch(c, R(V1) == 0))
        goto L_80041DE0;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x163c);
    load_byte(c, V1, R(A0) + 0x388);
    load_byte(c, V0, R(V0) + 0x388);
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80041E48;
L_80041DE0:;
    load_byte(c, V1, R(A0) + 0x389);
    load_byte(c, V0, R(S5) + 0x389);
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80041E48;
    load_byte(c, V1, R(A0) + 0x388);
    load_byte(c, V0, R(S5) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_80041E48;
    }
    set_reg(c, V0, R(A1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xfffffffd;
        if (guest_branch(c, taken))
            goto L_80041E48;
    }
    load_word(c, V1, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(V0));
    store_word(c, R(A0) + 0x2c8, R(V1));
L_80041E24:;
    set_reg(c, A0, R(S5));
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S3));
    set_reg(c, A3, R(S4));
    MEM_W32(R(SP) + 0x140, R(T1));
    guest_call(c, 0x8004da54, 0x80041e3c);
    load_word(c, T1, R(SP) + 0x140);
    if (guest_branch(c, R(V0) != 0))
        goto L_80041EA0;
L_80041E48:;
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < (s32)R(FP));
    R(S1) = R(S1) + 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80041CC0;
L_80041E58:;
    set_reg(c, S6, R(S6) + 0x1);
L_80041E5C:;
    load_word(c, V0, R(S4) + 0x38);
    set_reg(c, S2, R(S2) + 0x10);
    load_byte(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S6) < (s32)R(V0));
    R(S3) = R(S3) + 0x10;
    if (guest_branch(c, R(V0) != 0))
        goto L_80041CB4;
L_80041E78:;
    set_reg(c, S7, R(S7) + 0x1);
    set_reg(c, V0, (s32)R(S7) < 48);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x20;
        if (guest_branch(c, taken))
            goto L_80041C6C;
    }
    set_reg(c, A0, 0x80090000);
    load_word(c, A0, R(A0) - 0xf8c);
    set_reg(c, T1, R(T1) + 0x10);
    set_reg(c, V0, R(T1) < R(A0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80041BA8;
L_80041EA0:;
    load_word(c, RA, R(SP) + 0x16c);
    load_word(c, FP, R(SP) + 0x168);
    load_word(c, S7, R(SP) + 0x164);
    load_word(c, S6, R(SP) + 0x160);
    load_word(c, S5, R(SP) + 0x15c);
    load_word(c, S4, R(SP) + 0x158);
    load_word(c, S3, R(SP) + 0x154);
    load_word(c, S2, R(SP) + 0x150);
    load_word(c, S1, R(SP) + 0x14c);
    load_word(c, S0, R(SP) + 0x148);
    set_reg(c, SP, R(SP) + 0x170);
    guest_return(c);
    return true;
}

bool nc_psx2_80046008(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x78);
    store_word(c, R(SP) + 0x70, R(FP));
    set_reg(c, FP, 0xf7ff0000);
    set_reg(c, FP, R(FP) | 0xffff);
    store_word(c, R(SP) + 0x74, R(RA));
    store_word(c, R(SP) + 0x6c, R(S7));
    store_word(c, R(SP) + 0x68, R(S6));
    store_word(c, R(SP) + 0x64, R(S5));
    store_word(c, R(SP) + 0x60, R(S4));
    store_word(c, R(SP) + 0x5c, R(S3));
    store_word(c, R(SP) + 0x58, R(S2));
    store_word(c, R(SP) + 0x54, R(S1));
    store_word(c, R(SP) + 0x50, R(S0));
    store_word(c, R(SP) + 0x40, R(A0));
    store_word(c, R(SP) + 0x48, 0);
    store_word(c, R(GP) + 0x154, 0);
    store_word(c, R(GP) + 0x158, 0);
    store_word(c, R(GP) + 0x150, 0);
L_80046050:;
    load_word(c, T0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(T0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S1, R(AT) - 0x1560);
    guest_nop(c);
    if (guest_branch(c, R(S1) == 0))
        goto L_800467C4;
    load_word(c, V0, R(S1) + 0x27c);
    guest_nop(c);
    set_reg(c, V1, (u32)((s32)R(V0) >> 8));
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8004608C;
    set_reg(c, V1, R(V1) + 0x1ff);
L_8004608C:;
    load_word(c, V0, R(S1) + 0x284);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    R(S6) = (u32)((s32)R(V1) >> 9);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800460A4;
    set_reg(c, V0, R(V0) + 0x1ff);
L_800460A4:;
    set_reg(c, A0, 0xfffb0000);
    set_reg(c, A0, R(A0) | 0xffff);
    set_reg(c, A1, 0xff7f0000);
    set_reg(c, S5, (u32)((s32)R(V0) >> 9));
    load_word(c, V0, R(S1) + 0x2c8);
    load_word(c, V1, R(S1) + 0x2cc);
    set_reg(c, A1, R(A1) | 0xf7ff);
    store_half(c, R(S1) + 0x3c, R(S6));
    store_half(c, R(S1) + 0x3e, R(S5));
    set_reg(c, V0, R(V0) & R(A0));
    load_word(c, A0, R(S1) + 0x2d0);
    set_reg(c, V1, R(V1) & R(A1));
    store_word(c, R(S1) + 0x2c8, R(V0));
    load_word(c, S7, R(S1) + 0x2c8);
    set_reg(c, V0, 0xfffffffe);
    store_word(c, R(S1) + 0x2cc, R(V1));
    set_reg(c, V0, R(A0) & R(V0));
    store_word(c, R(S1) + 0x2d0, R(V0));
    set_reg(c, V0, 0x10000000);
    set_reg(c, V0, R(S7) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x4000000;
        if (guest_branch(c, taken))
            goto L_80046148;
    }
    load_word(c, V1, R(S1) + 0x2cc);
    set_reg(c, T0, 0x20000000);
    set_reg(c, V0, R(V1) & R(T0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x4000000;
        if (guest_branch(c, taken))
            goto L_80046148;
    }
    set_reg(c, V0, 0x1000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x4000000;
        if (guest_branch(c, taken))
            goto L_80046148;
    }
    set_reg(c, V0, R(A0) & 0x1020);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4000000;
        if (guest_branch(c, taken))
            goto L_80046148;
    }
    R(A0) = R(S1);
    guest_call(c, 0x80053d58, 0x80046134);
    load_word(c, V0, R(S1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x4000000;
        if (guest_branch(c, taken))
            goto L_80046358;
    }
L_80046148:;
    set_reg(c, V0, R(S7) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_8004634C;
    }
    R(A0) = R(S1);
    guest_call(c, 0x80045a8c, 0x8004615c);
    R(S3) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_800466F0;
    set_reg(c, S4, 0x16c);
L_80046168:;
    set_reg(c, S2, R(S1) + R(S4));
    load_byte(c, V0, R(S2) + 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 2;
        if (guest_branch(c, taken))
            goto L_80046338;
    }
    set_reg(c, V0, R(S1) + R(V0));
    load_byte(c, V1, R(S2));
    load_word(c, S0, R(V0) + 0x48);
    set_reg(c, V1, R(V1) & 0x2);
    if (guest_branch(c, R(V1) != 0))
        goto L_8004619C;
    R(A0) = R(S2);
    guest_call(c, 0x80051034, 0x8004619c);
L_8004619C:;
    load_byte(c, V0, R(S2));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    if (guest_branch(c, R(V0) != 0))
        goto L_80046338;
    load_signed_half(c, V1, R(S2) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80046338;
    load_signed_half(c, V0, R(S0) + 0x10);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_signed_half(c, V0, R(S0) + 0x12);
    guest_nop(c);
    store_word(c, R(SP) + 0x24, R(V0));
    load_signed_half(c, V0, R(S0) + 0x14);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(S0) + 0x40);
    guest_nop(c);
    store_word(c, R(SP) + 0x30, R(V0));
    load_word(c, V0, R(S0) + 0x44);
    guest_nop(c);
    store_word(c, R(SP) + 0x34, R(V0));
    load_word(c, V0, R(S0) + 0x48);
    guest_nop(c);
    store_word(c, R(SP) + 0x38, R(V0));
    load_word(c, V0, R(S2) + 0x18);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, -R(V0));
    store_half(c, R(S0) + 0x10, R(V0));
    load_word(c, V0, R(S2) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_half(c, R(S0) + 0x12, R(V0));
    load_word(c, V0, R(S2) + 0x20);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_half(c, R(S0) + 0x14, R(V0));
    load_word(c, V0, R(S2) + 0x8);
    set_reg(c, A1, 0x100);
    store_word(c, R(S0) + 0x40, R(V0));
    load_word(c, V0, R(S2) + 0xc);
    set_reg(c, A1, R(A1) << (R(S3) & 31));
    store_word(c, R(S0) + 0x44, R(V0));
    load_word(c, V0, R(S2) + 0x10);
    set_reg(c, A2, 0x4000);
    MEM_W32(R(S0) + 0x48, R(V0));
    guest_call(c, 0x800513b4, 0x80046288);
    set_reg(c, A0, R(S1));
    load_word(c, T0, R(SP) + 0x40);
    set_reg(c, A1, R(S0));
    set_reg(c, A2, R(T0) + 0x38);
    R(A3) = R(T0) + 0x78;
    guest_call(c, 0x80026828, 0x800462a0);
    set_reg(c, A0, R(S1));
    set_reg(c, A2, 0x80090000);
    load_word(c, A2, R(A2) - 0xefc);
    R(A1) = R(S0);
    guest_call(c, 0x80028004, 0x800462b4);
    load_byte(c, V0, R(S2));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_800462F0;
    set_reg(c, A1, R(S2) + 0x18);
    set_reg(c, A3, R(S2) + 0x6);
    load_word(c, A2, R(S2) + 0x1c);
    set_reg(c, V0, 0x640);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, 0x80090000);
    load_word(c, V0, R(V0) - 0xefc);
    set_reg(c, A2, (u32)((s32)R(A2) >> 8));
    MEM_W32(R(SP) + 0x14, R(V0));
    guest_call(c, 0x8003b5d8, 0x800462f0);
L_800462F0:;
    load_word(c, V0, R(SP) + 0x20);
    guest_nop(c);
    store_half(c, R(S0) + 0x10, R(V0));
    load_word(c, V0, R(SP) + 0x24);
    guest_nop(c);
    store_half(c, R(S0) + 0x12, R(V0));
    load_word(c, V0, R(SP) + 0x28);
    guest_nop(c);
    store_half(c, R(S0) + 0x14, R(V0));
    load_word(c, V0, R(SP) + 0x30);
    guest_nop(c);
    store_word(c, R(S0) + 0x40, R(V0));
    load_word(c, V0, R(SP) + 0x34);
    guest_nop(c);
    store_word(c, R(S0) + 0x44, R(V0));
    load_word(c, V0, R(SP) + 0x38);
    guest_nop(c);
    store_word(c, R(S0) + 0x48, R(V0));
L_80046338:;
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, (s32)R(S3) < 5);
    R(S4) = R(S4) + 0x30;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046168;
    set_reg(c, V0, 0x10000000);
L_8004634C:;
    set_reg(c, V0, R(S7) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80046374;
L_80046358:;
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, A0, R(S1));
    set_reg(c, V0, R(V0) & R(FP));
    MEM_W32(R(A0) + 0x2cc, R(V0));
    guest_call(c, 0x80045c60, 0x8004636c);
    guest_branch(c, true);
    goto L_800467C0;
L_80046374:;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xe8c);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0x5);
    set_reg(c, V0, (s32)R(S6) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) + 0x5;
        if (guest_branch(c, taken))
            goto L_800463C4;
    }
    set_reg(c, V0, (s32)R(V0) < (s32)R(S6));
    if (guest_branch(c, R(V0) != 0))
        goto L_800463C4;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xe80);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0x5);
    set_reg(c, V0, (s32)R(S5) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) + 0x5;
        if (guest_branch(c, taken))
            goto L_800463C4;
    }
    set_reg(c, V0, (s32)R(V0) < (s32)R(S5));
    R(T0) = 0x2000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_80046400;
L_800463C4:;
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, 0x21000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800463E0;
    R(A0) = R(S1);
    guest_call(c, 0x80051fc4, 0x800463e0);
L_800463E0:;
    R(A0) = R(S1);
    guest_call(c, 0x80039994, 0x800463e8);
    R(A0) = R(S1);
    guest_call(c, 0x80045c60, 0x800463f0);
    R(A0) = R(S1);
    guest_call(c, 0x80053894, 0x800463f8);
    guest_branch(c, true);
    goto L_80046628;
L_80046400:;
    load_word(c, A0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(A0) & R(T0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80046470;
    load_word(c, V1, R(S1) + 0x2cc);
    set_reg(c, T0, 0x20000000);
    set_reg(c, V0, R(V1) & R(T0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_80046470;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80046470;
    load_word(c, V0, R(S1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & R(T0);
        if (guest_branch(c, taken))
            goto L_80046470;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80046470;
    load_word(c, V1, R(GP) + 0x154);
    guest_nop(c);
    set_reg(c, V0, R(V1) + 0x1);
    set_reg(c, V1, R(V1) << 2);
    store_word(c, R(GP) + 0x154, R(V0));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    store_word(c, R(AT) + 0x4d90, R(S1));
L_80046470:;
    load_signed_half(c, V1, R(S1) + 0x360);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xf38);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    R(V1) = 0x800000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004657C;
    R(A0) = R(S1);
    guest_call(c, 0x80039994, 0x800464ac);
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xe8c);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0x3);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S6));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) + 0x3;
        if (guest_branch(c, taken))
            goto L_80046544;
    }
    set_reg(c, V0, (s32)R(S6) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80046544;
    set_reg(c, V1, 0x80090000);
    load_word(c, V1, R(V1) - 0xe80);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0x3);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S5));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) + 0x3;
        if (guest_branch(c, taken))
            goto L_80046544;
    }
    set_reg(c, V0, (s32)R(S5) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80046544;
    load_word(c, V0, R(S1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    R(T0) = 0x2000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046544;
    set_reg(c, V0, R(S7) & R(T0));
    R(T0) = 0x20000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046544;
    load_word(c, V1, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(T0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_80046544;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80046544;
    R(A0) = R(S1);
    guest_call(c, 0x800397f4, 0x80046544);
L_80046544:;
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, 0x21000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80046560;
    R(A0) = R(S1);
    guest_call(c, 0x80051fc4, 0x80046560);
L_80046560:;
    R(A0) = R(S1);
    guest_call(c, 0x80045c60, 0x80046568);
    R(A0) = R(S1);
    guest_call(c, 0x80053894, 0x80046570);
    load_word(c, V0, R(S1) + 0x2cc);
    R(V0) = R(V0) | 0x800;
    guest_branch(c, true);
    goto L_8004662C;
L_8004657C:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, R(V1) | 0x20);
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) != 0))
        goto L_800465E4;
    R(A0) = R(S1) + 0x27c;
    guest_call(c, 0x8003b1d4, 0x800465a0);
    R(V1) = 0x21000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800465E0;
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800465C4;
    R(A0) = R(S1);
    guest_call(c, 0x80051fc4, 0x800465c4);
L_800465C4:;
    R(A0) = R(S1);
    guest_call(c, 0x80045c60, 0x800465cc);
    R(A0) = R(S1);
    guest_call(c, 0x80053894, 0x800465d4);
    load_word(c, V0, R(S1) + 0x2cc);
    R(V0) = R(V0) | 0x800;
    guest_branch(c, true);
    goto L_8004662C;
L_800465E0:;
    set_reg(c, A0, R(S1));
L_800465E4:;
    R(A1) = 0x1;
    guest_call(c, 0x8003cb18, 0x800465ec);
    MEM_W32(R(S1) + 0x2c4, R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004663C;
    R(A0) = R(S1);
    guest_call(c, 0x80039994, 0x800465fc);
    R(A0) = R(S1);
    guest_call(c, 0x80045c60, 0x80046604);
    R(A0) = R(S1);
    guest_call(c, 0x80053894, 0x8004660c);
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, 0x21000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80046628;
    R(A0) = R(S1);
    guest_call(c, 0x80051fc4, 0x80046628);
L_80046628:;
    load_word(c, V0, R(S1) + 0x2cc);
L_8004662C:;
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(FP));
    MEM_W32(R(S1) + 0x2cc, R(V0));
    guest_branch(c, true);
    goto L_800467C0;
L_8004663C:;
    set_reg(c, T0, 0x2000000);
    set_reg(c, V0, R(S7) & R(T0));
    R(V1) = 0x40000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800466B0;
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(FP));
    store_word(c, R(S1) + 0x2cc, R(V0));
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80046698;
    load_word(c, V1, R(GP) + 0x158);
    guest_nop(c);
    set_reg(c, V0, R(V1) + 0x1);
    set_reg(c, V1, R(V1) << 2);
    store_word(c, R(GP) + 0x158, R(V0));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    store_word(c, R(AT) + 0x7b64, R(A0));
    guest_call(c, 0x8003c778, 0x80046690);
    guest_branch(c, true);
    goto L_800467C0;
L_80046698:;
    R(A0) = R(S1);
    guest_call(c, 0x80045a8c, 0x800466a0);
    if (guest_branch(c, R(V0) == 0))
        goto L_800466F0;
    guest_branch(c, true);
    goto L_80046724;
L_800466B0:;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    R(T0) = 0x2000000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800466E0;
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(T0));
    if (guest_branch(c, R(V0) != 0))
        goto L_800466E0;
    R(A0) = R(S1);
    guest_call(c, 0x800399cc, 0x800466e0);
L_800466E0:;
    R(A0) = R(S1);
    guest_call(c, 0x80045a8c, 0x800466e8);
    R(T0) = 0x2000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046700;
L_800466F0:;
    R(A0) = R(S1);
    guest_call(c, 0x8003c778, 0x800466f8);
    guest_branch(c, true);
    goto L_800467C0;
L_80046700:;
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(T0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8004671C;
    R(A0) = R(S1);
    guest_call(c, 0x80043afc, 0x8004671c);
L_8004671C:;
    R(A0) = R(S1);
    guest_call(c, 0x80038f3c, 0x80046724);
L_80046724:;
    load_word(c, V0, R(S1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80046748;
    R(A0) = R(S1);
    guest_call(c, 0x80045c60, 0x80046740);
    guest_branch(c, true);
    goto L_800467C0;
L_80046748:;
    R(A0) = R(S1);
    guest_call(c, 0x8003a5d8, 0x80046750);
    set_reg(c, T0, 0x2000000);
    set_reg(c, V0, R(S7) & R(T0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80046790;
    R(A0) = R(S1);
    guest_call(c, 0x8003c778, 0x80046768);
    load_word(c, V1, R(GP) + 0x158);
    guest_nop(c);
    set_reg(c, V0, R(V1) + 0x1);
    set_reg(c, V1, R(V1) << 2);
    store_word(c, R(GP) + 0x158, R(V0));
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    store_word(c, R(AT) + 0x7b64, R(S1));
    guest_branch(c, true);
    goto L_800467C0;
L_80046790:;
    load_word(c, V1, R(GP) + 0x150);
    guest_nop(c);
    set_reg(c, V0, R(V1) + 0x1);
    set_reg(c, V1, R(V1) << 2);
    store_word(c, R(GP) + 0x150, R(V0));
    set_reg(c, AT, 0x800a0000);
    set_reg(c, AT, R(AT) + R(V1));
    store_word(c, R(AT) - 0x50bc, R(S1));
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, 0x40000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x2c8, R(V0));
L_800467C0:;
    load_word(c, T0, R(SP) + 0x48);
L_800467C4:;
    guest_nop(c);
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, V0, (s32)R(T0) < 40);
    MEM_W32(R(SP) + 0x48, R(T0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80046050;
    load_word(c, RA, R(SP) + 0x74);
    load_word(c, FP, R(SP) + 0x70);
    load_word(c, S7, R(SP) + 0x6c);
    load_word(c, S6, R(SP) + 0x68);
    load_word(c, S5, R(SP) + 0x64);
    load_word(c, S4, R(SP) + 0x60);
    load_word(c, S3, R(SP) + 0x5c);
    load_word(c, S2, R(SP) + 0x58);
    load_word(c, S1, R(SP) + 0x54);
    load_word(c, S0, R(SP) + 0x50);
    set_reg(c, SP, R(SP) + 0x78);
    guest_return(c);
    return true;
}

bool nc_psx2_8004680C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x158);
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x48, R(S4));
    set_reg(c, S4, R(A0));
    store_word(c, R(SP) + 0x44, R(S3));
    set_reg(c, S3, 0);
    store_word(c, R(SP) + 0x50, R(RA));
    store_word(c, R(SP) + 0x4c, R(S5));
    store_word(c, R(SP) + 0x40, R(S2));
    store_word(c, R(SP) + 0x3c, R(S1));
    MEM_W32(R(SP) + 0x38, R(S0));
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80046AF4;
    set_reg(c, S5, 0x800d0000);
    set_reg(c, S5, R(S5) + 0x4c80);
    set_reg(c, V0, R(S3) << 2);
L_80046848:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S1, R(AT) + 0x7b64);
    guest_nop(c);
    load_word(c, A3, R(S1) + 0x2cc);
    set_reg(c, V0, 0x40000000);
    set_reg(c, V0, R(A3) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_8004696C;
    }
    set_reg(c, V0, R(A3) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_80046AE0;
    }
    set_reg(c, V0, R(A3) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80046A64;
    load_word(c, V0, R(S1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    R(T0) = 0x80000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046A64;
    set_reg(c, V0, R(A3) & R(T0));
    R(A1) = 0;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046A64;
    set_reg(c, A0, R(SP) + 0x18);
    set_reg(c, A2, 0x800000);
    load_word(c, V1, R(S1) + 0x27c);
    set_reg(c, V0, R(A3) | R(T0));
    store_word(c, R(S1) + 0x2cc, R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    store_half(c, R(SP) + 0x18, R(V1));
    load_word(c, V0, R(S1) + 0x284);
    set_reg(c, A2, R(A2) | 0x8080);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_half(c, R(SP) + 0x1c, R(V0));
    load_word(c, V0, R(S1) + 0x280);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    store_half(c, R(SP) + 0x1a, R(V0));
    load_word(c, S0, R(S5));
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x800468ec);
    set_reg(c, A0, R(SP) + 0x18);
    set_reg(c, A1, 0);
    set_reg(c, A2, 0x800000);
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x80046904);
    set_reg(c, A0, R(SP) + 0x18);
    set_reg(c, A1, 0);
    set_reg(c, A2, 0x800000);
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x8004691c);
    load_word(c, V0, R(S5));
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(S0)))
        goto L_80046A64;
    guest_call(c, 0x8002b5fc, 0x80046934);
    set_reg(c, V0, R(V0) & 0x1);
    R(A1) = 0x2fff;
    if (guest_branch(c, R(V0) == 0))
        goto L_80046950;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c5c);
    guest_branch(c, true);
    goto L_80046958;
L_80046950:;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c5e);
L_80046958:;
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80046964);
    guest_branch(c, true);
    goto L_80046A64;
L_8004696C:;
    load_word(c, V0, R(S1) + 0x27c);
    load_word(c, V1, R(S1) + 0x284);
    set_reg(c, S0, (u32)((s32)R(V0) >> 8));
    set_reg(c, S2, (u32)((s32)R(V1) >> 8));
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, 0x200000);
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) != 0))
        goto L_800469C8;
    load_word(c, A1, R(S1) + 0x264);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_800469C8;
    load_word(c, A0, R(S1) + 0x20);
    R(A2) = R(SP) + 0x20;
    guest_call(c, 0x8003433c, 0x800469ac);
    load_word(c, V0, R(S1) + 0x2dc);
    load_word(c, V1, R(SP) + 0x24);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, -R(V0));
    store_word(c, R(S1) + 0x280, R(V0));
    set_reg(c, A0, R(S1));
L_800469C8:;
    set_reg(c, A1, R(S0));
    R(A2) = R(S2);
    guest_call(c, 0x8003a824, 0x800469d4);
    set_reg(c, A0, R(S1));
    set_reg(c, A2, R(S4) + 0x38);
    load_word(c, A1, R(S1) + 0x20);
    R(A3) = R(S4) + 0x78;
    guest_call(c, 0x80026828, 0x800469e8);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0x80);
    R(A2) = 0x5f00;
    guest_call(c, 0x800513b4, 0x800469f8);
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, V1, 0x21000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80046A18;
    R(A0) = R(S1);
    guest_call(c, 0x80051fc4, 0x80046a14);
    set_reg(c, A0, R(S1));
L_80046A18:;
    set_reg(c, V1, 0x40000);
    load_word(c, A1, R(S1) + 0x20);
    load_word(c, V0, R(S1) + 0x2c8);
    load_word(c, A2, R(S1) + 0x2c4);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S1) + 0x2c8, R(V0));
    guest_call(c, 0x80028004, 0x80046a34);
    load_word(c, A1, R(S1) + 0x108);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_80046A64;
    load_half(c, V0, R(S1) + 0x16a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80046A64;
    load_word(c, A2, R(S1) + 0x2c4);
    R(A0) = R(S1);
    guest_call(c, 0x80028340, 0x80046a64);
L_80046A64:;
    load_word(c, V1, R(S1) + 0x2cc);
    set_reg(c, V0, 0x20000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_80046AE0;
    }
    set_reg(c, V0, R(V1) & R(V0));
    R(V1) = 0x200000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046AE0;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x800000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046AE0;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(A1) = R(S1) + 0x27c;
    if (guest_branch(c, R(V0) != 0))
        goto L_80046AE0;
    set_reg(c, A0, R(S1));
    load_word(c, A2, R(S1) + 0x2dc);
    load_signed_half(c, V0, R(S1) + 0x370);
    set_reg(c, A3, R(S1) + 0x372);
    store_word(c, R(SP) + 0x10, R(V0));
    load_word(c, V0, R(S1) + 0x2c4);
    set_reg(c, A2, -R(A2));
    MEM_W32(R(SP) + 0x14, R(V0));
    guest_call(c, 0x8003b5d8, 0x80046ad8);
    R(A0) = R(S1);
    guest_call(c, 0x8003aed0, 0x80046ae0);
L_80046AE0:;
    load_word(c, V0, R(GP) + 0x158);
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, (s32)R(S3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S3) << 2;
        if (guest_branch(c, taken))
            goto L_80046848;
    }
L_80046AF4:;
    load_word(c, RA, R(SP) + 0x50);
    load_word(c, S5, R(SP) + 0x4c);
    load_word(c, S4, R(SP) + 0x48);
    load_word(c, S3, R(SP) + 0x44);
    load_word(c, S2, R(SP) + 0x40);
    load_word(c, S1, R(SP) + 0x3c);
    load_word(c, S0, R(SP) + 0x38);
    set_reg(c, SP, R(SP) + 0x58);
    guest_return(c);
    return true;
}

bool nc_psx2_80047948(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0xc0);
    store_word(c, R(SP) + 0xb4, R(S7));
    set_reg(c, S7, R(A0));
    store_word(c, R(SP) + 0xb0, R(S6));
    store_word(c, R(SP) + 0xbc, R(RA));
    store_word(c, R(SP) + 0xb8, R(FP));
    store_word(c, R(SP) + 0xac, R(S5));
    store_word(c, R(SP) + 0xa8, R(S4));
    store_word(c, R(SP) + 0xa4, R(S3));
    store_word(c, R(SP) + 0xa0, R(S2));
    store_word(c, R(SP) + 0x9c, R(S1));
    store_word(c, R(SP) + 0x98, R(S0));
    load_word(c, S4, R(S7) + 0x160);
    load_word(c, A3, R(V0));
    set_reg(c, V0, 0x800000);
    set_reg(c, V0, R(A3) & R(V0));
    R(S6) = R(A1);
    if (guest_branch(c, R(V0) == 0))
        goto L_800479A8;
    set_reg(c, A1, R(A1) << 16);
    R(A1) = (u32)((s32)R(A1) >> 16);
    guest_call(c, 0x8004bee8, 0x800479a0);
    guest_branch(c, true);
    goto L_800490EC;
L_800479A8:;
    set_reg(c, V0, 0x1000000);
    set_reg(c, V0, R(A3) & R(V0));
    R(A0) = R(S7);
    if (guest_branch(c, R(V0) == 0))
        goto L_800479CC;
    set_reg(c, A1, R(A1) << 16);
    R(A1) = (u32)((s32)R(A1) >> 16);
    guest_call(c, 0x8004c988, 0x800479c4);
    guest_branch(c, true);
    goto L_800490EC;
L_800479CC:;
    set_reg(c, V0, 0x2000000);
    set_reg(c, V0, R(A3) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_800479F0;
    set_reg(c, A1, R(A1) << 16);
    R(A1) = (u32)((s32)R(A1) >> 16);
    guest_call(c, 0x8004c48c, 0x800479e8);
    guest_branch(c, true);
    goto L_800490EC;
L_800479F0:;
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x4e24);
    set_reg(c, T0, R(V0));
    load_signed_half(c, A2, R(V0));
    load_byte(c, A0, R(S4) + 0x39b);
    set_reg(c, V0, 0x17);
    set_reg(c, V1, R(A0) & 0xff);
    R(A1) = 0;
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80047A40;
    set_reg(c, V0, R(A0) - 0xf);
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x280000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80047A40;
    load_word(c, V0, R(S4) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80047A40;
    if (guest_branch(c, (s32)R(A3) >= 0))
        goto L_80047A44;
L_80047A40:;
    set_reg(c, A1, 0x1);
L_80047A44:;
    set_reg(c, A3, 0x800d0000);
    set_reg(c, A3, R(A3) - 0x4e24);
    store_half(c, R(T0), R(A1));
    load_signed_half(c, V0, R(A3));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80047AB8;
    R(A1) = 0xefff0000;
    if (guest_branch(c, R(A2) != 0))
        goto L_80047A9C;
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, A1, R(A1) | 0xffff);
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0x8000000);
    set_reg(c, V0, R(V0) | R(V1));
    set_reg(c, V0, R(V0) & R(A1));
    store_word(c, R(A0), R(V0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) + 0x7c32, 0);
    load_signed_half(c, V0, R(A3));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80047AB8;
L_80047A9C:;
    load_word(c, V1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x20);
    MEM_W32(R(V1) + 0x4, R(V0));
    guest_branch(c, true);
    goto L_80047AD0;
L_80047AB8:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x4);
    set_reg(c, A0, 0xffffffdf);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(V0) + 0x4, R(V1));
L_80047AD0:;
    set_reg(c, V0, R(S6) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0x15);
    R(A0) = 0;
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_80047AF8;
    set_reg(c, V0, R(S6) - 0x13);
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_80047AFC;
L_80047AF8:;
    set_reg(c, A0, 0x1);
L_80047AFC:;
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e22, R(A0));
    load_half(c, V0, R(S7) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x80);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S6) << 16;
        if (guest_branch(c, taken))
            goto L_80047D7C;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x4000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S6) << 16;
        if (guest_branch(c, taken))
            goto L_80047BBC;
    }
    set_reg(c, V1, 0x80090000);
    load_half(c, V1, R(V1) - 0xf88);
    set_reg(c, A0, 0x80090000);
    load_half(c, A0, R(A0) - 0xf44);
    set_reg(c, V0, 0x80090000);
    load_half(c, V0, R(V0) - 0xf84);
    set_reg(c, A1, 0x80090000);
    load_half(c, A1, R(A1) - 0xf40);
    set_reg(c, A0, R(V1) - R(A0));
    R(A1) = R(V0) - R(A1);
    guest_call(c, 0x80047684, 0x80047b60);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x163c);
    guest_nop(c);
    load_word(c, V1, R(V1) + 0x20);
    set_reg(c, V0, R(V0) << 4);
    store_word(c, R(V1) + 0x48, R(V0));
    set_reg(c, V0, 0x80090000);
    load_half(c, V0, R(V0) - 0xf88);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x163c);
    set_reg(c, V0, R(V0) << 8);
    store_word(c, R(V1) + 0x27c, R(V0));
    set_reg(c, V0, 0x80090000);
    load_half(c, V0, R(V0) - 0xf84);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x163c);
    set_reg(c, V0, R(V0) << 8);
    store_word(c, R(V1) + 0x284, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    R(A1) = 0;
    guest_call(c, 0x80039f00, 0x80047bb8);
    set_reg(c, V0, R(S6) << 16);
L_80047BBC:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) ^ 0x5);
    set_reg(c, V0, R(V0) < 0x1);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e2e, R(V0));
    set_reg(c, V0, 0x200);
    store_word(c, R(S7) + 0x128, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x163c);
    set_reg(c, V0, 0xbea);
    store_word(c, R(GP) + 0x368, R(V0));
    R(A1) = R(S7);
    guest_call(c, 0x800470dc, 0x80047bf0);
    load_word(c, V0, R(S4) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ea0, R(V0));
    load_word(c, V0, R(S4) + 0x284);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e98, R(V0));
    load_half(c, V1, R(S7) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x100);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0xfdff;
        if (guest_branch(c, taken))
            goto L_80047C38;
    }
    load_word(c, V0, R(S4) + 0x2dc);
    guest_branch(c, true);
    goto L_80047C48;
L_80047C38:;
    store_half(c, R(S7) + 0x16c, R(V0));
    load_word(c, V0, R(S4) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x258);
L_80047C48:;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e9c, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e9c);
    set_reg(c, S0, 0x800d0000);
    set_reg(c, S0, R(S0) - 0x4e50);
    store_word(c, R(S0), R(V0));
    load_word(c, A2, R(S4) + 0x27c);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e90, R(A2));
    load_word(c, A1, R(S4) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e8c, R(A1));
    load_word(c, V1, R(S4) + 0x284);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(V1));
    load_word(c, V0, R(S4) + 0x27c);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e80, R(V0));
    load_word(c, V0, R(S4) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e7c, R(V0));
    load_word(c, V0, R(S4) + 0x284);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e60, R(A2));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e5c, R(A1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e58, R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e70, R(A2));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e6c, R(A1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e68, R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e4c, 0);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e78, R(V0));
    R(A0) = R(S4);
    guest_call(c, 0x800472d8, 0x80047cec);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e48, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e34, R(V0));
    set_reg(c, V0, 0x1);
    store_word(c, R(S0) - 0x94, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e2a, R(V0));
    set_reg(c, V0, 0x400);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e24, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e22, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e2c, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e26, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e28, 0);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e30, 0);
    store_word(c, R(S0) - 0x94, 0);
    store_word(c, R(S0) + 0x14, 0);
    store_word(c, R(S0) + 0x18, 0);
    store_half(c, R(S7) + 0x8, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e48);
    load_half(c, V1, R(S7) + 0x16c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V1, R(V1) & 0xfcff);
    set_reg(c, V1, R(V1) | 0x80);
    store_half(c, R(S7) + 0xa, R(V0));
    store_half(c, R(S7) + 0x16c, R(V1));
    set_reg(c, V0, R(S6) << 16);
L_80047D7C:;
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V1) ^ 0xf);
    set_reg(c, A0, R(V0) < 0x1);
    set_reg(c, V0, 0x4);
    R(A1) = 0;
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80047DD4;
    set_reg(c, V0, 0xb);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0);
        if (guest_branch(c, taken))
            goto L_80047DD4;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80047DD4;
    load_word(c, V0, R(S4) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S6) - 0x24;
        if (guest_branch(c, taken))
            goto L_80047DD4;
    }
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x3d;
        if (guest_branch(c, taken))
            goto L_80047DD4;
    }
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80047DD8;
L_80047DD4:;
    set_reg(c, A1, 0x1);
L_80047DD8:;
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) - 0x4e2e);
    load_signed_half(c, V0, R(A0));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e2c, R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S6) << 16;
        if (guest_branch(c, taken))
            goto L_80047E08;
    }
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) ^ 0x5);
    set_reg(c, V0, R(V0) < 0x1);
    MEM_W16(R(A0), (u16)R(V0));
    guest_branch(c, true);
    goto L_80047E58;
L_80047E08:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0x5);
    MEM_W16(R(A0), (u16)0);
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_80047E4C;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e30);
    guest_nop(c);
    R(V1) = R(V0);
    if (guest_branch(c, R(V0) == 0))
        goto L_80047E58;
    set_reg(c, V0, R(V1) - 0x1);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e30, R(V0));
    set_reg(c, V0, R(V0) << 16);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80047E58;
    }
    MEM_W16(R(A0), (u16)R(V0));
    guest_branch(c, true);
    goto L_80047E58;
L_80047E4C:;
    set_reg(c, V0, 0x5);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e30, R(V0));
L_80047E58:;
    load_word(c, V0, R(S4) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    if (guest_branch(c, R(V0) == 0))
        goto L_80047E7C;
    set_reg(c, FP, 0x800d0000);
    load_word(c, FP, R(FP) - 0x4e34);
    guest_branch(c, true);
    goto L_80047E88;
L_80047E7C:;
    R(A0) = R(S4);
    guest_call(c, 0x800472d8, 0x80047e84);
    set_reg(c, FP, R(V0) & 0xffff);
L_80047E88:;
    R(A0) = R(FP);
    guest_call(c, 0x80035338, 0x80047e90);
    set_reg(c, A0, R(FP));
    set_reg(c, V0, R(V0) << 16);
    R(S2) = (u32)((s32)R(V0) >> 16);
    guest_call(c, 0x8003531c, 0x80047ea0);
    set_reg(c, A0, 0x1000000);
    set_reg(c, A0, R(A0) | 0x10);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e34, R(FP));
    load_word(c, V1, R(S4) + 0x330);
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(A0));
    R(S3) = (u32)((s32)R(V0) >> 16);
    if (guest_branch(c, R(V1) != R(A0)))
        goto L_80047F04;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2c);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80047F04;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e60);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e5c);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e58);
    store_word(c, R(SP) + 0x40, R(V0));
    store_word(c, R(SP) + 0x44, R(V1));
    MEM_W32(R(SP) + 0x48, R(A0));
    guest_branch(c, true);
    goto L_80047F3C;
L_80047F04:;
    load_word(c, V0, R(S4) + 0x27c);
    guest_nop(c);
    store_word(c, R(SP) + 0x40, R(V0));
    load_word(c, V1, R(S4) + 0x284);
    guest_nop(c);
    store_word(c, R(SP) + 0x48, R(V1));
    load_word(c, A0, R(S4) + 0x2dc);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e60, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e58, R(V1));
    store_word(c, R(SP) + 0x44, R(A0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e5c, R(A0));
L_80047F3C:;
    load_word(c, V0, R(SP) + 0x40);
    load_word(c, V1, R(SP) + 0x48);
    set_reg(c, A0, 0x800d0000);
    load_half(c, A0, R(A0) - 0x4e28);
    set_reg(c, A1, 0x800d0000);
    load_signed_half(c, A1, R(A1) - 0x4e24);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e28, 0);
    store_word(c, R(SP) + 0x60, R(V0));
    store_word(c, R(SP) + 0x68, R(V1));
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e26, R(A0));
    R(S1) = R(SP) + 0x40;
    if (guest_branch(c, R(A1) != 0))
        goto L_80047FE4;
    set_reg(c, A1, R(S1));
    set_reg(c, S0, R(SP) + 0x60);
    load_word(c, A0, R(S4));
    load_word(c, A3, R(S4) + 0x2dc);
    R(A2) = R(S0);
    guest_call(c, 0x80049310, 0x80047f8c);
    R(A1) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80047FA0;
    load_word(c, V1, R(S4));
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80047FC4;
L_80047FA0:;
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4ee4);
    load_word(c, A3, R(S4) + 0x2dc);
    R(A2) = R(S0);
    guest_call(c, 0x80049310, 0x80047fb4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80047FDC;
    }
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4ee4);
L_80047FC4:;
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e28, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ee4, R(V1));
    guest_branch(c, true);
    goto L_80047FE4;
L_80047FDC:;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ee4, 0);
L_80047FE4:;
    set_reg(c, A1, 0x800d0000);
    set_reg(c, A1, R(A1) - 0x4e90);
    load_word(c, A3, R(SP) + 0x40);
    load_word(c, V1, R(A1));
    load_word(c, T0, R(SP) + 0x48);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e88);
    set_reg(c, V0, R(A3) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 3));
    set_reg(c, A2, R(V1) + R(V0));
    set_reg(c, V0, R(T0) - R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 3));
    store_word(c, R(A1), R(A2));
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) - 0x4e28);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e88, R(A0));
    R(V0) = R(S6) - 0x2;
    if (guest_branch(c, R(V1) != 0))
        goto L_800480AC;
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) << 5;
        if (guest_branch(c, taken))
            goto L_80048078;
    }
    set_reg(c, V0, R(V0) - R(S2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    set_reg(c, V0, (u32)((s32)R(V0) >> 5));
    set_reg(c, V0, R(A2) + R(V0));
    store_word(c, R(SP) + 0x60, R(V0));
    set_reg(c, V0, R(S3) << 5);
    set_reg(c, V0, R(V0) - R(S3));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S3));
    set_reg(c, V0, (u32)((s32)R(V0) >> 5));
    R(V0) = R(A0) + R(V0);
    guest_branch(c, true);
    goto L_800480A8;
L_80048078:;
    set_reg(c, V0, R(V0) - R(S2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    set_reg(c, V0, (u32)((s32)R(V0) >> 5));
    set_reg(c, V0, R(A3) + R(V0));
    store_word(c, R(SP) + 0x60, R(V0));
    set_reg(c, V0, R(S3) << 5);
    set_reg(c, V0, R(V0) - R(S3));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S3));
    set_reg(c, V0, (u32)((s32)R(V0) >> 5));
    set_reg(c, V0, R(T0) + R(V0));
L_800480A8:;
    store_word(c, R(SP) + 0x68, R(V0));
L_800480AC:;
    set_reg(c, T1, 0x800d0000);
    set_reg(c, T1, R(T1) - 0x4e80);
    load_word(c, A3, R(SP) + 0x60);
    load_word(c, V0, R(SP) + 0x40);
    load_word(c, T0, R(SP) + 0x68);
    load_word(c, V1, R(SP) + 0x48);
    set_reg(c, A2, R(A3) + R(V0));
    set_reg(c, A2, (u32)((s32)R(A2) >> 1));
    set_reg(c, V0, R(A2) - R(V0));
    set_reg(c, S0, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(S0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e78);
    set_reg(c, A1, R(T0) + R(V1));
    set_reg(c, A1, (u32)((s32)R(A1) >> 1));
    set_reg(c, V1, R(A1) - R(V1));
    set_reg(c, S1, (u32)((s32)R(V1) >> 8));
    set_reg(c, T0, R(T0) - R(A0));
    load_word(c, V0, R(T1));
    set_reg(c, T0, (u32)((s32)R(T0) >> 3));
    set_reg(c, A3, R(A3) - R(V0));
    set_reg(c, A3, (u32)((s32)R(A3) >> 3));
    set_reg(c, V0, R(V0) + R(A3));
    set_reg(c, T2, c->lo);
    store_word(c, R(T1), R(V0));
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e70);
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e68);
    set_reg(c, A0, R(A0) + R(T0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e78, R(A0));
    set_reg(c, A2, R(A2) - R(V1));
    set_reg(c, A2, (u32)((s32)R(A2) >> 3));
    set_reg(c, V1, R(V1) + R(A2));
    set_reg(c, A1, R(A1) - R(V0));
    set_reg(c, A1, (u32)((s32)R(A1) >> 3));
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e70, R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e68, R(V0));
    set_reg(c, T1, c->lo);
    R(A0) = R(T2) + R(T1);
    guest_call(c, 0x800475e4, 0x80048164);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) - 0x4e28);
    guest_nop(c);
    R(S5) = R(V0);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004819C;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_800481E8;
    R(S5) = R(S5) + 0x1f4;
    guest_branch(c, true);
    goto L_800481EC;
L_8004819C:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2a);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800481CC;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2e);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_800481E0;
    R(S5) = R(S5) + 0x12c;
    guest_branch(c, true);
    goto L_800481EC;
L_800481CC:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2e);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800481E8;
L_800481E0:;
    R(S5) = R(S5) + 0x10e;
    guest_branch(c, true);
    goto L_800481EC;
L_800481E8:;
    set_reg(c, S5, R(S5) + 0x12c);
L_800481EC:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048204;
    set_reg(c, S5, R(S5) + 0xc8);
L_80048204:;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e4c);
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) - 0x4e28);
    set_reg(c, V1, R(S5) - R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 4));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e4c, R(V0));
    R(V1) = 0x4000000;
    if (guest_branch(c, R(A0) == 0))
        goto L_80048258;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xbea;
        if (guest_branch(c, taken))
            goto L_8004825C;
    }
    set_reg(c, V0, 0x6d6);
    R(A2) = 0x28;
    guest_branch(c, true);
    goto L_80048260;
L_80048258:;
    set_reg(c, V0, 0xbea);
L_8004825C:;
    set_reg(c, A2, 0);
L_80048260:;
    load_word(c, V1, R(GP) + 0x368);
    load_word(c, A0, R(GP) + 0x3c0);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(A2) - R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, A0, R(A0) + R(V0));
    store_word(c, R(GP) + 0x368, R(V1));
    set_reg(c, V1, (s32)R(V1) < 1761);
    store_word(c, R(GP) + 0x3c0, R(A0));
    R(V0) = 0x600;
    if (guest_branch(c, R(V1) != 0))
        goto L_800482B8;
    set_reg(c, V1, 0x4c0000);
    set_reg(c, V1, R(V1) | 0x9000);
    set_reg(c, V0, 0x8c0);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c14, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c10, R(V1));
    guest_branch(c, true);
    goto L_800482CC;
L_800482B8:;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c14, R(V0));
    set_reg(c, V0, 0x240000);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c10, R(V0));
L_800482CC:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, 0x800000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4c0000;
        if (guest_branch(c, taken))
            goto L_80048308;
    }
    set_reg(c, V0, R(V0) | 0x9000);
    set_reg(c, V1, 0x8c0);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c10, R(V0));
    set_reg(c, V0, 0xbea);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) + 0x7c14, R(V1));
    store_word(c, R(GP) + 0x368, R(V0));
L_80048308:;
    set_reg(c, A0, R(SP) + 0x20);
    set_reg(c, A1, R(SP) + 0x30);
    set_reg(c, A3, 0);
    set_reg(c, T1, 0x800d0000);
    set_reg(c, T1, R(T1) - 0x4e70);
    load_word(c, V0, R(T1));
    set_reg(c, T1, R(T1) + 0x54);
    set_reg(c, A2, 0x800d0000);
    load_word(c, A2, R(A2) - 0x4e4c);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e68);
    set_reg(c, T0, 0x800d0000);
    load_word(c, T0, R(T0) - 0x4e50);
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_word(c, R(SP) + 0x20, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e90);
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    store_word(c, R(SP) + 0x28, R(V1));
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e88);
    set_reg(c, T0, -R(T0));
    store_word(c, R(SP) + 0x24, R(T0));
    store_word(c, R(SP) + 0x34, R(T0));
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    store_word(c, R(SP) + 0x30, R(V0));
    set_reg(c, V0, 0xaaa);
    store_word(c, R(SP) + 0x38, R(V1));
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, 0xb);
    store_word(c, R(SP) + 0x10, R(T1));
    store_word(c, R(SP) + 0x18, R(FP));
    MEM_W32(R(SP) + 0x1c, R(V0));
    guest_call(c, 0x8004b0ec, 0x8004839c);
    set_reg(c, A0, R(FP));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) - 0x4e28);
    guest_nop(c);
    R(A1) = (u32)((s32)R(V0) >> 16);
    if (guest_branch(c, R(V1) == 0))
        goto L_800483C0;
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e48);
L_800483C0:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800483F8;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e40);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x258);
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e40, R(V0));
    R(A0) = R(A0) + R(V0);
    guest_branch(c, true);
    goto L_80048400;
L_800483F8:;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e40, 0);
L_80048400:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2e);
    guest_nop(c);
    R(A0) = R(A0) & 0xffff;
    if (guest_branch(c, R(V0) == 0))
        goto L_80048460;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2c);
    guest_nop(c);
    R(S1) = 0x2;
    if (guest_branch(c, R(V0) != 0))
        goto L_80048464;
    set_reg(c, V0, R(S6) << 16);
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    R(V0) = R(S6) - 0x2;
    if (guest_branch(c, R(V1) == 0))
        goto L_80048464;
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S6) - 0x7;
        if (guest_branch(c, taken))
            goto L_80048464;
    }
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(V1) < 27;
        if (guest_branch(c, taken))
            goto L_80048464;
    }
    R(S1) = 0;
    if (guest_branch(c, R(V0) != 0))
        goto L_80048464;
L_80048460:;
    set_reg(c, S1, 0x2);
L_80048464:;
    set_reg(c, V0, 0x1);
    R(FP) = 0;
    if (guest_branch(c, R(A1) != R(V0)))
        goto L_80048490;
    set_reg(c, V0, 0x800d0000);
    load_half(c, V0, R(V0) - 0x4e1c);
    set_reg(c, V1, 0x800d0000);
    load_half(c, V1, R(V1) - 0x4e18);
    guest_nop(c);
    set_reg(c, V0, R(V0) ^ R(V1));
    set_reg(c, V0, R(V0) < 0x1);
    set_reg(c, FP, R(V0));
L_80048490:;
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x4e24);
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    R(T3) = 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80048678;
    R(T0) = 0;
    if (guest_branch(c, (s32)R(A1) <= 0))
        goto L_80048528;
    set_reg(c, A3, R(V1) + 0xc);
    set_reg(c, T2, 0);
L_800484B8:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(T2));
    load_word(c, A2, R(AT) - 0x4e1c);
    guest_nop(c);
    set_reg(c, T1, (s32)R(A0) < (s32)R(A2));
    if (guest_branch(c, R(T1) != 0))
        goto L_800484E8;
    load_word(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004850C;
L_800484E8:;
    load_word(c, V1, R(A3));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A2));
    if (guest_branch(c, R(V0) == 0))
        goto L_80048514;
    R(V0) = (s32)R(V1) < (s32)R(A0);
    if (guest_branch(c, R(T1) == 0))
        goto L_8004850C;
    if (guest_branch(c, R(V0) != 0))
        goto L_80048514;
L_8004850C:;
    R(T3) = 0;
    guest_branch(c, true);
    goto L_80048528;
L_80048514:;
    set_reg(c, A3, R(A3) + 0xc);
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, V0, (s32)R(T0) < (s32)R(A1));
    R(T2) = R(T2) + 0xc;
    if (guest_branch(c, R(V0) != 0))
        goto L_800484B8;
L_80048528:;
    set_reg(c, V0, R(T3));
    R(A2) = 0;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004861C;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e48);
    guest_nop(c);
    set_reg(c, A2, R(A0) - R(V0));
    set_reg(c, A2, R(A2) & 0xffff);
    set_reg(c, V0, (s32)R(A2) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_80048564;
    }
    set_reg(c, V0, (s32)R(A2) < 32767);
    R(T4) = 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004856C;
    set_reg(c, V0, 0xffff0000);
L_80048564:;
    set_reg(c, A2, R(A2) + R(V0));
    set_reg(c, T4, 0x1);
L_8004856C:;
    set_reg(c, T0, 0);
    set_reg(c, A3, 0x800d0000);
    set_reg(c, A3, R(A3) - 0x4e48);
    load_word(c, V1, R(A3));
    set_reg(c, V0, (u32)((s32)R(A2) >> (R(S1) & 31)));
    set_reg(c, V1, R(V1) + R(V0));
    MEM_W32(R(A3), R(V1));
    if (guest_branch(c, (s32)R(A1) <= 0))
        goto L_80048608;
    set_reg(c, T3, R(V1));
    set_reg(c, V1, R(A3) + 0x30);
    set_reg(c, T2, 0);
L_80048598:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(T2));
    load_word(c, A3, R(AT) - 0x4e1c);
    guest_nop(c);
    set_reg(c, T1, (s32)R(T3) < (s32)R(A3));
    if (guest_branch(c, R(T1) != 0))
        goto L_800485C8;
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(T3));
    if (guest_branch(c, R(V0) == 0))
        goto L_800485EC;
L_800485C8:;
    load_word(c, A2, R(V1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(A2) < (s32)R(A3));
    if (guest_branch(c, R(V0) == 0))
        goto L_800485F4;
    R(V0) = (s32)R(A2) < (s32)R(T3);
    if (guest_branch(c, R(T1) == 0))
        goto L_800485EC;
    if (guest_branch(c, R(V0) != 0))
        goto L_800485F4;
L_800485EC:;
    R(T4) = 0;
    guest_branch(c, true);
    goto L_80048608;
L_800485F4:;
    set_reg(c, V1, R(V1) + 0xc);
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, V0, (s32)R(T0) < (s32)R(A1));
    R(T2) = R(T2) + 0xc;
    if (guest_branch(c, R(V0) != 0))
        goto L_80048598;
L_80048608:;
    set_reg(c, V0, R(T4));
    if (guest_branch(c, R(V0) == 0))
        goto L_80048678;
    guest_branch(c, true);
    goto L_80048680;
L_8004861C:;
    set_reg(c, S0, 0x800d0000);
    set_reg(c, S0, R(S0) - 0x4e48);
    load_word(c, A0, R(S0));
    R(A3) = R(S0) + 0x2c;
    guest_call(c, 0x80049654, 0x80048630);
    load_word(c, V1, R(S0));
    guest_nop(c);
    set_reg(c, A2, R(V0) - R(V1));
    set_reg(c, A2, R(A2) & 0xffff);
    set_reg(c, V0, (s32)R(A2) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_80048658;
    }
    set_reg(c, V0, (s32)R(A2) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_8004865C;
    }
L_80048658:;
    set_reg(c, A2, R(A2) + R(V0));
L_8004865C:;
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x4e48);
    load_word(c, V1, R(V0));
    set_reg(c, A0, (u32)((s32)R(A2) >> (R(S1) & 31)));
    set_reg(c, V1, R(V1) + R(A0));
    MEM_W32(R(V0), R(V1));
    guest_branch(c, true);
    goto L_80048680;
L_80048678:;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e48, R(A0));
L_80048680:;
    set_reg(c, S0, 0x800d0000);
    set_reg(c, S0, R(S0) - 0x4e48);
    load_half(c, A0, R(S0));
    MEM_W32(R(S0), R(A0));
    guest_call(c, 0x80035338, 0x80048694);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, A0, R(S0));
    R(S3) = (u32)((s32)R(V0) >> 16);
    guest_call(c, 0x8003531c, 0x800486a4);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V1, 0x800d0000);
    load_signed_half(c, V1, R(V1) - 0x4e24);
    guest_nop(c);
    R(S2) = (u32)((s32)R(V0) >> 16);
    if (guest_branch(c, R(V1) == 0))
        goto L_800486C4;
    R(S0) = 0;
    guest_branch(c, true);
    goto L_80048770;
L_800486C4:;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e70);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e90);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, S0, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(S0), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e68);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e88);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, S1, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(S1), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e4c);
    guest_nop(c);
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(A0) - R(T0));
    set_reg(c, V1, c->lo);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8004873C;
    set_reg(c, V0, -R(V0));
L_8004873C:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 14));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S1), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(V1) - R(V0));
    set_reg(c, T0, c->lo);
    set_reg(c, S0, R(A1) + R(T0));
    set_reg(c, S0, -R(S0));
    R(S0) = (u32)((s32)R(S0) >> 14);
    guest_call(c, 0x800475e4, 0x8004876c);
    set_reg(c, S0, R(S0) + R(V0));
L_80048770:;
    nc_mult(c, R(S3), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e90);
    guest_nop(c);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, V0, (u32)((s32)R(V1) >> 14));
    set_reg(c, A0, R(A0) - R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4ea0);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e88);
    set_reg(c, S0, R(A0) - R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 14));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e98);
    set_reg(c, A1, 0x800d0000);
    load_signed_half(c, A1, R(A1) - 0x4e24);
    store_word(c, R(SP) + 0x50, R(A0));
    store_word(c, R(SP) + 0x58, R(V1));
    R(S1) = R(V1) - R(V0);
    if (guest_branch(c, R(A1) == 0))
        goto L_800487F8;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e3c, R(S0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e38, R(S1));
    guest_branch(c, true);
    goto L_800489DC;
L_800487F8:;
    set_reg(c, V0, R(FP));
    nc_mult(c, R(S0), R(S0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004881C;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e3c, 0);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e38, 0);
    guest_branch(c, true);
    goto L_800489DC;
L_8004881C:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(V0) + R(V1);
    guest_call(c, 0x800475e4, 0x80048838);
    set_reg(c, A2, R(V0));
    set_reg(c, V0, (s32)R(A2) < 42);
    R(V1) = R(A2);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004884C;
    set_reg(c, A2, 0x29);
L_8004884C:;
    if (guest_branch(c, (s32)R(A2) >= 0))
        goto L_80048858;
    set_reg(c, A2, 0);
L_80048858:;
    nc_mult(c, R(S0), R(A2));
    if (guest_branch(c, R(V1) == 0))
        goto L_800488DC;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V1) != 0))
        goto L_8004887C;
    nc_break(c, 0x80048878, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004887C:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(V1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80048894;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80048894;
    nc_break(c, 0x80048890, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80048894:;
    set_reg(c, S0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V1) != 0))
        goto L_800488C0;
    nc_break(c, 0x800488bc, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800488C0:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(V1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800488D8;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_800488D8;
    nc_break(c, 0x800488d4, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800488D8:;
    set_reg(c, S1, c->lo);
L_800488DC:;
    set_reg(c, A1, 0x800d0000);
    load_word(c, A1, R(A1) - 0x4e3c);
    R(V0) = R(S0);
    if (guest_branch(c, (s32)R(S0) >= 0))
        goto L_800488F0;
    set_reg(c, V0, -R(V0));
L_800488F0:;
    R(V1) = R(A1);
    if (guest_branch(c, (s32)R(A1) >= 0))
        goto L_800488FC;
    set_reg(c, V1, -R(V1));
L_800488FC:;
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A0) = 0x51eb0000;
    if (guest_branch(c, R(V0) == 0))
        goto L_8004894C;
    set_reg(c, A0, R(A0) | 0x851f);
    set_reg(c, V0, R(S0) - R(A1));
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 1);
    nc_mult(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T5, c->hi);
    set_reg(c, V1, (u32)((s32)R(T5) >> 5));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(A1) + R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e3c, R(V1));
    guest_branch(c, true);
    goto L_80048960;
L_8004894C:;
    set_reg(c, V0, R(S0) - R(A1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(A1) + R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e3c, R(V0));
L_80048960:;
    set_reg(c, A2, 0x800d0000);
    set_reg(c, A2, R(A2) - 0x4e38);
    load_word(c, A1, R(A2));
    R(V0) = R(S1);
    if (guest_branch(c, (s32)R(S1) >= 0))
        goto L_80048978;
    set_reg(c, V0, -R(V0));
L_80048978:;
    R(V1) = R(A1);
    if (guest_branch(c, (s32)R(A1) >= 0))
        goto L_80048984;
    set_reg(c, V1, -R(V1));
L_80048984:;
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    R(A0) = 0x51eb0000;
    if (guest_branch(c, R(V0) == 0))
        goto L_800489CC;
    set_reg(c, A0, R(A0) | 0x851f);
    set_reg(c, V0, R(S1) - R(A1));
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 1);
    nc_mult(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T5, c->hi);
    set_reg(c, V1, (u32)((s32)R(T5) >> 5));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(A1) + R(V1));
    MEM_W32(R(A2), R(V1));
    guest_branch(c, true);
    goto L_800489DC;
L_800489CC:;
    set_reg(c, V0, R(S1) - R(A1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(A1) + R(V0));
    store_word(c, R(A2), R(V0));
L_800489DC:;
    set_reg(c, V1, 0x800d0000);
    set_reg(c, V1, R(V1) - 0x4ea0);
    load_word(c, A0, R(V1));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e3c);
    set_reg(c, A1, 0x800d0000);
    load_word(c, A1, R(A1) - 0x4e98);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e38);
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e2a, 0);
    store_word(c, R(V1), R(A0));
    set_reg(c, A1, R(A1) + R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e98, R(A1));
    R(A2) = R(SP) + 0x70;
    guest_call(c, 0x80024b70, 0x80048a24);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048A48;
    load_word(c, V0, R(SP) + 0x70);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80048A48;
    }
    set_reg(c, AT, 0x800d0000);
    store_half(c, R(AT) - 0x4e2a, R(V0));
L_80048A48:;
    set_reg(c, S0, 0x800d0000);
    set_reg(c, S0, R(S0) - 0x4e2a);
    load_signed_half(c, V0, R(S0));
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S6) << 16;
        if (guest_branch(c, taken))
            goto L_80048B0C;
    }
    set_reg(c, A2, R(SP) + 0x70);
    load_word(c, A0, R(SP) + 0x40);
    load_word(c, A1, R(SP) + 0x48);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80024b70, 0x80048a78);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048A98;
    load_word(c, V0, R(SP) + 0x70);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80048A98;
    }
    store_half(c, R(S0), R(V0));
L_80048A98:;
    set_reg(c, S0, 0x800d0000);
    set_reg(c, S0, R(S0) - 0x4e2a);
    load_signed_half(c, V0, R(S0));
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S6) << 16;
        if (guest_branch(c, taken))
            goto L_80048B0C;
    }
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e90);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e88);
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ed0, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4ea0);
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ec8, R(V1));
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e98);
    set_reg(c, V0, -R(V0));
    store_word(c, R(S0) - 0xb6, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4ed8, R(V1));
    R(A0) = R(S0) - 0xb6;
    guest_call(c, 0x8004b77c, 0x80048b04);
    store_half(c, R(S0), R(V0));
    set_reg(c, V0, R(S6) << 16);
L_80048B0C:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    load_word(c, A0, R(SP) + 0x44);
    set_reg(c, V1, 0x15);
    MEM_W32(R(SP) + 0x54, R(A0));
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_80048B34;
    set_reg(c, V0, R(S6) - 0x13);
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048B5C;
L_80048B34:;
    load_signed_half(c, V0, R(S4) + 0x35c);
    guest_nop(c);
    set_reg(c, V0, R(A0) + R(V0));
    store_word(c, R(SP) + 0x54, R(V0));
    load_half(c, V0, R(S4) + 0x35c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    set_reg(c, V0, R(A0) + R(V0));
    store_word(c, R(SP) + 0x44, R(V0));
L_80048B5C:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048BA0;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2a);
    load_word(c, V1, R(SP) + 0x54);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048B8C;
    R(V1) = R(V1) + 0x15e;
    guest_branch(c, true);
    goto L_80048B90;
L_80048B8C:;
    set_reg(c, V1, R(V1) + 0x258);
L_80048B90:;
    load_word(c, V0, R(SP) + 0x44);
    store_word(c, R(SP) + 0x54, R(V1));
    R(V0) = R(V0) + 0x82;
    guest_branch(c, true);
    goto L_80048D04;
L_80048BA0:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e28);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048BF0;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2a);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048BDC;
    load_word(c, V0, R(SP) + 0x54);
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, R(V0) + 0xc8);
    R(V1) = R(V1) + 0x91;
    guest_branch(c, true);
    goto L_80048C14;
L_80048BDC:;
    load_word(c, V0, R(SP) + 0x54);
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, R(V0) + 0xc8);
    R(V1) = R(V1) + 0x91;
    guest_branch(c, true);
    goto L_80048C14;
L_80048BF0:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2a);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048C28;
    load_word(c, V0, R(SP) + 0x54);
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, R(V0) + 0xbe);
    set_reg(c, V1, R(V1) + 0x82);
L_80048C14:;
    store_word(c, R(SP) + 0x54, R(V0));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e8c, R(V1));
    guest_branch(c, true);
    goto L_80048D0C;
L_80048C28:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2e);
    load_word(c, A0, R(SP) + 0x54);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) + 0x10e;
        if (guest_branch(c, taken))
            goto L_80048C94;
    }
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2c);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x10e;
        if (guest_branch(c, taken))
            goto L_80048C94;
    }
    set_reg(c, V0, R(S6) << 16);
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    R(V0) = R(S6) - 0x2;
    if (guest_branch(c, R(V1) == 0))
        goto L_80048C90;
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x10e;
        if (guest_branch(c, taken))
            goto L_80048C94;
    }
    set_reg(c, V0, R(S6) - 0x7);
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x10e;
        if (guest_branch(c, taken))
            goto L_80048C94;
    }
    set_reg(c, V0, (s32)R(V1) < 27);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x14a;
        if (guest_branch(c, taken))
            goto L_80048C94;
    }
L_80048C90:;
    set_reg(c, V0, R(A0) + 0x10e);
L_80048C94:;
    store_word(c, R(SP) + 0x54, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2e);
    load_word(c, A0, R(SP) + 0x44);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) + 0x78;
        if (guest_branch(c, taken))
            goto L_80048D04;
    }
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2c);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x78;
        if (guest_branch(c, taken))
            goto L_80048D04;
    }
    set_reg(c, V0, R(S6) << 16);
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    R(V0) = R(S6) - 0x2;
    if (guest_branch(c, R(V1) == 0))
        goto L_80048D00;
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x78;
        if (guest_branch(c, taken))
            goto L_80048D04;
    }
    set_reg(c, V0, R(S6) - 0x7);
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x78;
        if (guest_branch(c, taken))
            goto L_80048D04;
    }
    set_reg(c, V0, (s32)R(V1) < 27);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x96;
        if (guest_branch(c, taken))
            goto L_80048D04;
    }
L_80048D00:;
    set_reg(c, V0, R(A0) + 0x78);
L_80048D04:;
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e8c, R(V0));
L_80048D0C:;
    load_word(c, V0, R(SP) + 0x70);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048D40;
    load_signed_half(c, V0, R(SP) + 0x78);
    load_word(c, V1, R(SP) + 0x54);
    set_reg(c, A0, R(V0) + 0x82);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80048D3C;
    set_reg(c, V1, R(A0));
L_80048D3C:;
    store_word(c, R(SP) + 0x54, R(V1));
L_80048D40:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    R(A1) = 0x51eb0000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80048D9C;
    load_word(c, V1, R(SP) + 0x54);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e50);
    set_reg(c, A1, R(A1) | 0x851f);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T5, c->hi);
    set_reg(c, V1, (u32)((s32)R(T5) >> 5));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e50, R(A0));
    guest_branch(c, true);
    goto L_80048DA8;
L_80048D9C:;
    load_word(c, V0, R(SP) + 0x54);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e50, R(V0));
L_80048DA8:;
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e70);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4ea0);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, S0, R(V0) - R(V1));
    nc_mult(c, R(S0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e68);
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e98);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, S1, R(V0) - R(V1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x80048df0);
    set_reg(c, S0, R(V0));
    set_reg(c, V0, (s32)R(S0) < (s32)R(S5));
    if (guest_branch(c, R(V0) == 0))
        goto L_80048E68;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e2a);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80048E68;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e28);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80048E68;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    nc_mult(c, R(S5), R(S5));
    if (guest_branch(c, R(V0) != 0))
        goto L_80048EC4;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(V0) - R(V1);
    guest_call(c, 0x800475e4, 0x80048e58);
    load_word(c, V1, R(SP) + 0x54);
    guest_nop(c);
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(SP) + 0x54, R(V1));
L_80048E68:;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    R(A1) = 0x51eb0000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80048EC4;
    load_word(c, V1, R(SP) + 0x54);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e9c);
    set_reg(c, A1, R(A1) | 0x851f);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T5, c->hi);
    set_reg(c, V1, (u32)((s32)R(T5) >> 5));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e9c, R(A0));
    guest_branch(c, true);
    goto L_80048ED0;
L_80048EC4:;
    load_word(c, V0, R(SP) + 0x54);
    set_reg(c, AT, 0x800d0000);
    store_word(c, R(AT) - 0x4e9c, R(V0));
L_80048ED0:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, 0x800000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80048F08;
    load_word(c, A1, R(SP) + 0x44);
    R(A0) = R(S7);
    guest_call(c, 0x80049120, 0x80048ef8);
    R(A0) = 0xf0;
    guest_call(c, 0x8007a490, 0x80048f00);
    guest_branch(c, true);
    goto L_800490EC;
L_80048F08:;
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e90);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4ea0);
    set_reg(c, A1, 0x800d0000);
    load_word(c, A1, R(A1) - 0x4e88);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A0, R(A0) - R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e98);
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    R(A1) = R(A1) - R(V0);
    guest_call(c, 0x80047684, 0x80048f3c);
    load_word(c, V1, R(SP) + 0x60);
    load_word(c, A0, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4ea0);
    set_reg(c, V1, (u32)((s32)R(V1) >> 9));
    set_reg(c, S0, R(V1) - R(A0));
    nc_mult(c, R(S0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V1, R(SP) + 0x68);
    load_word(c, A0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e98);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 9));
    set_reg(c, S1, R(V1) - R(A0));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x24, R(V0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A1) + R(V1);
    guest_call(c, 0x800475e4, 0x80048f98);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e80);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4ea0);
    set_reg(c, A1, 0x800d0000);
    load_word(c, A1, R(A1) - 0x4e78);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A0, R(A0) - R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e98);
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    R(A1) = R(A1) - R(V0);
    guest_call(c, 0x80047684, 0x80048fd0);
    load_word(c, V1, R(SP) + 0x24);
    guest_nop(c);
    set_reg(c, A2, R(V0) - R(V1));
    set_reg(c, A2, R(A2) & 0xfff);
    set_reg(c, V0, (s32)R(A2) < -2047);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A2) < 2047;
        if (guest_branch(c, taken))
            goto L_80048FF4;
    }
    R(A2) = R(A2) + 0x1000;
    guest_branch(c, true);
    goto L_80049000;
L_80048FF4:;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049000;
    set_reg(c, A2, R(A2) - 0x1000);
L_80049000:;
    set_reg(c, A2, (u32)((s32)R(A2) >> 1));
    set_reg(c, A1, R(S0));
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) - 0x4e9c);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) - 0x4e8c);
    load_word(c, V0, R(SP) + 0x24);
    set_reg(c, A0, R(V1) - R(A0));
    set_reg(c, V0, R(V0) + R(A2));
    MEM_W32(R(SP) + 0x24, R(V0));
    guest_call(c, 0x80047684, 0x8004902c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_signed_half(c, V1, R(S7) + 0x8);
    guest_nop(c);
    set_reg(c, A2, R(V0) - R(V1));
    set_reg(c, A2, R(A2) & 0xfff);
    set_reg(c, V0, (s32)R(A2) < -2047);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A2) < 2047;
        if (guest_branch(c, taken))
            goto L_80049054;
    }
    R(A2) = R(A2) + 0x1000;
    guest_branch(c, true);
    goto L_80049060;
L_80049054:;
    if (guest_branch(c, R(V0) != 0))
        goto L_80049060;
    set_reg(c, A2, R(A2) - 0x1000);
L_80049060:;
    load_half(c, V0, R(S7) + 0x8);
    set_reg(c, V1, (u32)((s32)R(A2) >> 3));
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(S7) + 0xa);
    store_half(c, R(S7) + 0x8, R(V0));
    load_word(c, V0, R(SP) + 0x24);
    guest_nop(c);
    set_reg(c, A2, R(V0) - R(V1));
    set_reg(c, A2, R(A2) & 0xfff);
    set_reg(c, V0, (s32)R(A2) < -2047);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A2) < 2047;
        if (guest_branch(c, taken))
            goto L_80049098;
    }
    R(A2) = R(A2) + 0x1000;
    guest_branch(c, true);
    goto L_800490A4;
L_80049098:;
    if (guest_branch(c, R(V0) != 0))
        goto L_800490A4;
    set_reg(c, A2, R(A2) - 0x1000);
L_800490A4:;
    load_half(c, V0, R(S7) + 0xa);
    set_reg(c, V1, (u32)((s32)R(A2) >> 1));
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S7) + 0xa, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x4e24);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x400;
        if (guest_branch(c, taken))
            goto L_800490E0;
    }
    store_half(c, R(S7) + 0x8, R(V0));
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) - 0x4e48);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_half(c, R(S7) + 0xa, R(V0));
L_800490E0:;
    store_half(c, R(S7) + 0xc, 0);
    R(A0) = R(S7);
    guest_call(c, 0x80049838, 0x800490ec);
L_800490EC:;
    load_word(c, RA, R(SP) + 0xbc);
    load_word(c, FP, R(SP) + 0xb8);
    load_word(c, S7, R(SP) + 0xb4);
    load_word(c, S6, R(SP) + 0xb0);
    load_word(c, S5, R(SP) + 0xac);
    load_word(c, S4, R(SP) + 0xa8);
    load_word(c, S3, R(SP) + 0xa4);
    load_word(c, S2, R(SP) + 0xa0);
    load_word(c, S1, R(SP) + 0x9c);
    load_word(c, S0, R(SP) + 0x98);
    set_reg(c, SP, R(SP) + 0xc0);
    guest_return(c);
    return true;
}

bool nc_psx2_8004DA54(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x24, R(S5));
    set_reg(c, S5, R(A2));
    store_word(c, R(SP) + 0x20, R(S4));
    set_reg(c, V1, 0x800d0000);
    load_word(c, V1, R(V1) + 0x4c74);
    set_reg(c, V0, 0x800d0000);
    load_word(c, V0, R(V0) + 0x4c78);
    set_reg(c, A0, 0x800d0000);
    load_word(c, A0, R(A0) + 0x4c70);
    set_reg(c, A1, R(A1) << 2);
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, V1, R(A1) + R(V1));
    set_reg(c, V0, R(A1) + R(V0));
    set_reg(c, A1, R(A1) + R(A0));
    load_word(c, S3, R(V1));
    load_word(c, S2, R(V0));
    load_word(c, S0, R(A1));
    R(S4) = R(A3);
    if (guest_branch(c, R(S3) == 0))
        goto L_8004DAC8;
    load_word(c, V0, R(S3) + 0x20);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
L_8004DAC8:;
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, 0xffffff3f);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S1) + 0x2c8, R(V0));
    if (guest_branch(c, R(S0) == 0))
        goto L_8004DC4C;
    set_reg(c, V0, 0xbfff0000);
    load_word(c, V1, R(S0) + 0x30);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V1, R(V1) & R(V0));
    set_reg(c, V0, 0x200000);
    store_word(c, R(S0) + 0x30, R(V1));
    set_reg(c, V1, R(V1) & R(V0));
    R(A0) = R(S1);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004DBA0;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004DBA0;
    load_signed_half(c, V0, R(S1) + 0x362);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    set_reg(c, A0, R(S1));
    R(A1) = R(S0);
    guest_call(c, 0x8004d728, 0x8004db30);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V0) & 0x1;
        if (guest_branch(c, taken))
            goto L_8004DB94;
    }
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0);
    set_reg(c, V0, 0xa);
    store_half(c, R(S1) + 0x362, R(V0));
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c58);
    R(A3) = R(S1);
    guest_call(c, 0x8006c2e4, 0x8004db58);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x2000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DB84;
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    R(A3) = 0x31;
    guest_branch(c, true);
    goto L_8004DF58;
L_8004DB84:;
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    R(A3) = 0x28;
    guest_branch(c, true);
    goto L_8004DF58;
L_8004DB94:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    set_reg(c, A0, R(S1));
L_8004DBA0:;
    R(A1) = R(S0);
    guest_call(c, 0x8004d728, 0x8004dba8);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004DC38;
    if (guest_branch(c, R(S5) == 0))
        goto L_8004DBF0;
    load_word(c, A0, R(S1) + 0x27c);
    load_signed_half(c, V0, R(S0) + 0x18);
    load_word(c, A1, R(S1) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A0, R(A0) - R(V0));
    load_signed_half(c, V0, R(S0) + 0x1c);
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    R(A1) = R(A1) - R(V0);
    guest_call(c, 0x80047684, 0x8004dbdc);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S5));
    set_reg(c, A2, R(V0));
    R(A3) = 0x1;
    guest_call(c, 0x8005f2bc, 0x8004dbf0);
L_8004DBF0:;
    guest_call(c, 0x8002b5fc, 0x8004dbf8);
    set_reg(c, V0, R(V0) & 0x3);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + 0x7c3c);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0);
    R(A3) = R(S1);
    guest_call(c, 0x8006c2e4, 0x8004dc1c);
    R(A0) = R(S1);
    guest_call(c, 0x800362e4, 0x8004dc24);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    R(A3) = 0x29;
    guest_branch(c, true);
    goto L_8004DF58;
L_8004DC38:;
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
L_8004DC44:;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8004DF64;
L_8004DC4C:;
    if (guest_branch(c, R(S3) == 0))
        goto L_8004DF40;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x7800000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x800000;
        if (guest_branch(c, taken))
            goto L_8004DE34;
    }
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1000000;
        if (guest_branch(c, taken))
            goto L_8004DD24;
    }
    load_byte(c, V1, R(S1) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    set_reg(c, V1, R(V1) & 0xff);
    set_reg(c, V0, 0x18);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    load_byte(c, V1, R(S1) + 0x398);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xf);
    set_reg(c, V0, R(V0) < 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    set_reg(c, V1, R(V1) & 0xff);
    set_reg(c, V0, 0x19);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    load_signed_half(c, V0, R(S1) + 0x362);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S3));
    set_reg(c, A2, 0);
    R(A3) = 0x2c;
    guest_call(c, 0x8004e9ec, 0x8004dcf0);
    set_reg(c, S0, 0x2);
    set_reg(c, A0, R(S1));
L_8004DCF8:;
    set_reg(c, A1, 0x11);
    set_reg(c, A2, 0x800000);
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = R(S0);
    guest_call(c, 0x80058b9c, 0x8004dd0c);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < 48);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004DCF8;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004DF64;
L_8004DD24:;
    set_reg(c, V0, R(V1) & R(V0));
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DD40;
    set_reg(c, A1, R(S3));
    set_reg(c, A2, 0);
    R(A3) = 0x2e;
    guest_branch(c, true);
    goto L_8004DF58;
L_8004DD40:;
    set_reg(c, V0, 0x2000000);
    set_reg(c, V0, R(V1) & R(V0));
    R(A1) = R(S3);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DDE4;
    set_reg(c, A2, 0);
    R(A3) = 0x30;
    guest_call(c, 0x8004e9ec, 0x8004dd5c);
    R(V0) = 0x1;
    if (guest_branch(c, R(S5) == 0))
        goto L_8004DF64;
    if (guest_branch(c, R(S2) == 0))
        goto L_8004DF64;
    load_word(c, A0, R(S1) + 0x27c);
    load_signed_half(c, V0, R(S2) + 0x10);
    load_word(c, A1, R(S1) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A0, R(A0) + R(V0));
    load_signed_half(c, V0, R(S2) + 0x14);
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    R(A1) = R(A1) - R(V0);
    guest_call(c, 0x80047684, 0x8004dd90);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S5));
    set_reg(c, A2, R(V0));
    R(A3) = 0x8;
    guest_call(c, 0x8005f2bc, 0x8004dda4);
    guest_call(c, 0x8002b5fc, 0x8004ddac);
    set_reg(c, V0, R(V0) & 0xfff);
    MEM_W16(R(S2) + 0x18, (u16)R(V0));
    guest_call(c, 0x8002b5fc, 0x8004ddb8);
    set_reg(c, V0, R(V0) & 0xfff);
    MEM_W16(R(S2) + 0x1a, (u16)R(V0));
    guest_call(c, 0x8002b5fc, 0x8004ddc4);
    set_reg(c, V0, R(V0) & 0xfff);
    MEM_W16(R(S2) + 0x1c, (u16)R(V0));
    guest_call(c, 0x8002b5fc, 0x8004ddd0);
    load_half(c, V1, R(S2) + 0x22);
    store_half(c, R(S2) + 0x34, R(V0));
    set_reg(c, V1, -R(V1));
    MEM_W16(R(S2) + 0x22, (u16)R(V1));
    guest_branch(c, true);
    goto L_8004DF60;
L_8004DDE4:;
    set_reg(c, V0, 0x4000000);
    set_reg(c, V0, R(V1) & R(V0));
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DF60;
    set_reg(c, A1, R(S3));
    set_reg(c, A2, 0);
    R(A3) = 0x32;
    guest_call(c, 0x8004e9ec, 0x8004de04);
    load_word(c, V0, R(S1) + 0x50);
    guest_nop(c);
    {
        const bool taken = R(S4) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    load_word(c, V0, R(S4) + 0x3c);
    guest_nop(c);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DF60;
    set_reg(c, A1, 0x11);
    load_byte(c, A3, R(S4) + 0x4c);
    R(A2) = 0x800000;
    guest_branch(c, true);
    goto L_8004DF2C;
L_8004DE34:;
    load_byte(c, V1, R(S3) + 0x388);
    set_reg(c, V0, 0x16);
    R(A0) = 0x11;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004DEA8;
    load_word(c, V0, R(S1) + 0x50);
    guest_nop(c);
    {
        const bool taken = R(S4) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    load_word(c, V0, R(S4) + 0x3c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DF60;
    if (guest_branch(c, R(S2) == 0))
        goto L_8004DE70;
    store_half(c, R(S2), 0);
L_8004DE70:;
    R(A1) = R(S1);
    guest_call(c, 0x8005e214, 0x8004de78);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S3));
    set_reg(c, A2, 0);
    R(A3) = 0x2b;
    guest_call(c, 0x8004e9ec, 0x8004de94);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0x11);
    load_byte(c, A3, R(S4) + 0x4c);
    R(A2) = 0x800000;
    guest_branch(c, true);
    goto L_8004DF2C;
L_8004DEA8:;
    R(A1) = R(S1);
    guest_call(c, 0x8005e214, 0x8004deb0);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8004DEFC;
    }
    load_byte(c, V1, R(S4) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    load_word(c, V0, R(S4) + 0x3c);
    guest_nop(c);
    R(A0) = R(S1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004DC44;
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    R(A3) = 0x2a;
    guest_call(c, 0x8004e9ec, 0x8004dee8);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0x11);
    load_byte(c, A3, R(S4) + 0x4c);
    R(A2) = 0x800000;
    guest_branch(c, true);
    goto L_8004DF2C;
L_8004DEFC:;
    load_byte(c, A3, R(S4) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(A3) << 1);
    set_reg(c, V0, R(S1) + R(V0));
    load_half(c, V0, R(V0) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8004DF64;
    }
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0x11);
    set_reg(c, A2, 0x800000);
L_8004DF2C:;
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = R(A3) - 0x1;
    guest_call(c, 0x80058b9c, 0x8004df38);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8004DF64;
L_8004DF40:;
    R(A0) = R(S1);
    guest_call(c, 0x800362e4, 0x8004df48);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0x27);
L_8004DF58:;
    guest_call(c, 0x8004e9ec, 0x8004df60);
L_8004DF60:;
    set_reg(c, V0, 0x1);
L_8004DF64:;
    load_word(c, RA, R(SP) + 0x28);
    load_word(c, S5, R(SP) + 0x24);
    load_word(c, S4, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_8004E2A0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x38, R(S6));
    load_word(c, S6, R(SP) + 0x58);
    store_word(c, R(SP) + 0x34, R(S5));
    set_reg(c, S5, R(A0));
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, S1, R(A2));
    store_word(c, R(SP) + 0x2c, R(S3));
    store_word(c, R(SP) + 0x3c, R(S7));
    load_word(c, S7, R(SP) + 0x5c);
    set_reg(c, V1, 0x6);
    store_word(c, R(SP) + 0x40, R(RA));
    store_word(c, R(SP) + 0x30, R(S4));
    store_word(c, R(SP) + 0x28, R(S2));
    load_byte(c, V0, R(S0) + 0x388);
    load_word(c, S4, R(SP) + 0x60);
    R(S3) = R(A3);
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_8004E6AC;
    R(V1) = 0xffffff3f;
    if (guest_branch(c, R(S0) == 0))
        goto L_8004E4F8;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2c8, R(V0));
    if (guest_branch(c, R(S1) == 0))
        goto L_8004E4F8;
    load_byte(c, V1, R(S0) + 0x38a);
    set_reg(c, V0, 0x3);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004E4F8;
    set_reg(c, V0, 0x800d0000);
    load_signed_half(c, V0, R(V0) - 0x3bc0);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(V1);
        R(V1) = 0x4000000;
        if (guest_branch(c, taken))
            goto L_8004E344;
    }
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004E4F8;
L_8004E344:;
    R(V0) = R(S4) - 0x18;
    if (guest_branch(c, R(S4) == 0))
        goto L_8004E4D8;
    set_reg(c, V0, R(V0) < 0x9);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004E4D8;
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004E4B8;
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S4));
    R(A3) = R(SP) + 0x18;
    guest_call(c, 0x8004e6dc, 0x8004e37c);
    load_word(c, V1, R(SP) + 0x18);
    guest_nop(c);
    R(S2) = R(V0);
    if (guest_branch(c, R(V1) == 0))
        goto L_8004E4B8;
    set_reg(c, A0, 0x800d0000);
    load_signed_half(c, A0, R(A0) + 0x7c5a);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0);
    R(A3) = R(S0);
    guest_call(c, 0x8006c2e4, 0x8004e3a4);
    R(A0) = R(S0);
    if (guest_branch(c, R(S3) == 0))
        goto L_8004E3BC;
    set_reg(c, A1, R(S3));
    set_reg(c, A2, 0x1);
    R(A3) = R(S2);
    guest_call(c, 0x8004e1b4, 0x8004e3bc);
L_8004E3BC:;
    set_reg(c, A0, R(S5));
    set_reg(c, A1, R(S3));
    load_word(c, V0, R(S0) + 0x2cc);
    set_reg(c, A2, 0xa);
    set_reg(c, V0, R(V0) | 0x4000);
    MEM_W32(R(S0) + 0x2cc, R(V0));
    guest_call(c, 0x8005ec80, 0x8004e3d8);
    load_word(c, A0, R(S0) + 0x27c);
    load_word(c, V0, R(S1) + 0x27c);
    load_word(c, A1, R(S0) + 0x284);
    set_reg(c, A0, R(A0) - R(V0));
    load_word(c, V0, R(S1) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, R(A1) - R(V0));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80047684, 0x8004e3fc);
    set_reg(c, V0, R(V0) << 4);
    store_half(c, R(S0) + 0x378, R(V0));
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, 0x800000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x40;
        if (guest_branch(c, taken))
            goto L_8004E49C;
    }
    load_byte(c, V0, R(S0) + 0x388);
    set_reg(c, A0, 0x800d0000);
    set_reg(c, A0, R(A0) + 0x42c8);
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, A0, R(V1) + R(A0));
    set_reg(c, A0, R(A0) + R(S4));
    load_byte(c, A0, R(A0));
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8004E498;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_byte(c, V0, R(AT) + 0x42df);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 6);
    nc_div(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(A0) != 0))
        goto L_8004E474;
    nc_break(c, 0x8004e470, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004E474:;
    set_reg(c, AT, 0xffffffff);
    {
        const bool taken = R(A0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8004E48C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8004E48C;
    nc_break(c, 0x8004e488, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8004E48C:;
    set_reg(c, V0, c->lo);
    R(V0) = R(V0) + 0x10;
    guest_branch(c, true);
    goto L_8004E49C;
L_8004E498:;
    set_reg(c, V0, 0x10);
L_8004E49C:;
    store_half(c, R(S0) + 0x37a, R(V0));
    load_signed_half(c, V0, R(S0) + 0x37a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 65);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x40;
        if (guest_branch(c, taken))
            goto L_8004E4B8;
    }
    store_half(c, R(S0) + 0x37a, R(V0));
L_8004E4B8:;
    store_word(c, R(SP) + 0x10, R(S4));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S6));
    R(A3) = R(S7);
    guest_call(c, 0x8004df8c, 0x8004e4d0);
    guest_branch(c, true);
    goto L_8004E6AC;
L_8004E4D8:;
    store_word(c, R(SP) + 0x10, R(S4));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S6));
    R(A3) = R(S7);
    guest_call(c, 0x8004df8c, 0x8004e4f0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004E6AC;
L_8004E4F8:;
    store_word(c, R(SP) + 0x10, R(S4));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S6));
    R(A3) = R(S7);
    guest_call(c, 0x8004df8c, 0x8004e510);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x17;
        if (guest_branch(c, taken))
            goto L_8004E6AC;
    }
    load_byte(c, A0, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, V1, R(A0) & 0xff);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0xf;
        if (guest_branch(c, taken))
            goto L_8004E54C;
    }
    set_reg(c, V0, R(V0) < 0x2);
    R(V1) = 0x280000;
    if (guest_branch(c, R(V0) != 0))
        goto L_8004E54C;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8004E570;
L_8004E54C:;
    load_byte(c, V1, R(S0) + 0x39b);
    set_reg(c, V0, 0xf);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004E6AC;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004E6AC;
L_8004E570:;
    R(V1) = 0x4000000;
    if (guest_branch(c, R(S0) == 0))
        goto L_8004E5D8;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x12;
        if (guest_branch(c, taken))
            goto L_8004E5D8;
    }
    load_byte(c, V1, R(S0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x9;
        if (guest_branch(c, taken))
            goto L_8004E5D8;
    }
    load_byte(c, V1, R(S0) + 0x38a);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x22;
        if (guest_branch(c, taken))
            goto L_8004E5C4;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_8004E5C4;
    }
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004E5D8;
L_8004E5C4:;
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004E6AC;
L_8004E5D8:;
    R(V1) = 0x4000000;
    if (guest_branch(c, R(S3) == 0))
        goto L_8004E65C;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x12;
        if (guest_branch(c, taken))
            goto L_8004E624;
    }
    load_byte(c, V1, R(S0) + 0x388);
    guest_nop(c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8004E624;
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S4));
    R(A3) = R(SP) + 0x18;
    guest_call(c, 0x8004e6dc, 0x8004e61c);
    R(A0) = R(S0);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004E660;
L_8004E624:;
    load_word(c, A0, R(S0) + 0x27c);
    load_word(c, V0, R(S1) + 0x27c);
    load_word(c, A1, R(S0) + 0x284);
    set_reg(c, A0, R(A0) - R(V0));
    load_word(c, V0, R(S1) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, R(A1) - R(V0));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80047684, 0x8004e648);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S3));
    set_reg(c, A2, R(V0));
    R(A3) = 0x1;
    guest_call(c, 0x8005f2bc, 0x8004e65c);
L_8004E65C:;
    set_reg(c, A0, R(S0));
L_8004E660:;
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S3));
    R(A3) = R(S4);
    guest_call(c, 0x8004e9ec, 0x8004e670);
    if (guest_branch(c, R(S0) == 0))
        goto L_8004E6AC;
    if (guest_branch(c, R(S1) == 0))
        goto L_8004E6AC;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) != 0))
        goto L_8004E6AC;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8004E6AC;
    store_byte(c, R(S1) + 0x392, 0);
L_8004E6AC:;
    load_word(c, RA, R(SP) + 0x40);
    load_word(c, S7, R(SP) + 0x3c);
    load_word(c, S6, R(SP) + 0x38);
    load_word(c, S5, R(SP) + 0x34);
    load_word(c, S4, R(SP) + 0x30);
    load_word(c, S3, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}

bool nc_psx2_800505B4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x34, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x4c, R(S7));
    set_reg(c, S7, R(A1));
    store_word(c, R(SP) + 0x50, R(FP));
    store_word(c, R(SP) + 0x54, R(RA));
    store_word(c, R(SP) + 0x48, R(S6));
    store_word(c, R(SP) + 0x44, R(S5));
    store_word(c, R(SP) + 0x40, R(S4));
    store_word(c, R(SP) + 0x3c, R(S3));
    store_word(c, R(SP) + 0x38, R(S2));
    store_word(c, R(SP) + 0x30, R(S0));
    load_byte(c, V1, R(S1) + 0x388);
    set_reg(c, V0, 0x25);
    R(FP) = 0;
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80050E98;
    if (guest_branch(c, R(S7) == 0))
        goto L_80050E98;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    R(V1) = 0x20000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050658;
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x40000000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050E98;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x100000;
    if (guest_branch(c, R(V0) == 0))
        goto L_80050658;
    load_word(c, V0, R(S1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050E98;
L_80050658:;
    load_word(c, A2, R(S1) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(A2) == 0))
        goto L_80050E98;
    load_word(c, V0, R(S7) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80050E98;
    load_word(c, A1, R(S7) + 0x27c);
    load_word(c, V1, R(S1) + 0x27c);
    load_word(c, A0, R(S7) + 0x284);
    load_word(c, V0, R(S1) + 0x284);
    set_reg(c, S5, R(A1) - R(V1));
    set_reg(c, S6, R(A0) - R(V0));
    set_reg(c, S5, (u32)((s32)R(S5) >> 8));
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    R(S6) = (u32)((s32)R(S6) >> 8);
    if (guest_branch(c, R(V0) == 0))
        goto L_800506B4;
    load_word(c, S4, R(A2) + 0x48);
    guest_branch(c, true);
    goto L_800506C4;
L_800506B4:;
    R(A0) = R(S1);
    guest_call(c, 0x800472d8, 0x800506bc);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, S4, (u32)((s32)R(V0) >> 16));
L_800506C4:;
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, 0x8000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800506FC;
    R(A0) = R(S1);
    guest_call(c, 0x8004d27c, 0x800506e0);
    set_reg(c, FP, R(V0));
    R(V0) = R(FP) & 0x2;
    if (guest_branch(c, R(FP) == 0))
        goto L_800506FC;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S4) + 0x2000;
        if (guest_branch(c, taken))
            goto L_800506F8;
    }
    set_reg(c, V0, R(S4) - 0x2000);
L_800506F8:;
    set_reg(c, S4, R(V0) & 0xffff);
L_800506FC:;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    R(S2) = 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050CCC;
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, 0x8000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S2);
        if (guest_branch(c, taken))
            goto L_80050CD0;
    }
    load_byte(c, V1, R(S1) + 0x388);
    set_reg(c, V0, 0xd);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x1c;
        if (guest_branch(c, taken))
            goto L_80050CCC;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x16;
        if (guest_branch(c, taken))
            goto L_80050CCC;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x8000;
        if (guest_branch(c, taken))
            goto L_80050CCC;
    }
    set_reg(c, V0, R(S4) + R(V0));
    load_byte(c, V1, R(S1) + 0x39b);
    set_reg(c, S0, R(V0) & 0xffff);
    set_reg(c, V1, R(V1) - 0x2);
    set_reg(c, V0, R(V1) < 0x15);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 2;
        if (guest_branch(c, taken))
            goto L_80050790;
    }
    set_reg(c, AT, 0x80020000);
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) - 0x7a14);
    guest_nop(c);
    {
        const u32 target = R(V0);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        switch (target) {
        case 0x80050778:
            goto L_80050778;
        case 0x80050780:
            goto L_80050780;
        case 0x80050788:
            goto L_80050788;
        case 0x80050790:
            goto L_80050790;
        default:
            nc_jump(c, target);
            return true;
        }
    }
L_80050778:;
    R(S3) = R(S4);
    guest_branch(c, true);
    goto L_80050798;
L_80050780:;
    R(S3) = R(S4) + 0x4000;
    guest_branch(c, true);
    goto L_80050798;
L_80050788:;
    R(S3) = R(S4) - 0x4000;
    guest_branch(c, true);
    goto L_80050798;
L_80050790:;
    set_reg(c, V0, 0x8000);
    set_reg(c, S3, R(S4) + R(V0));
L_80050798:;
    nc_mult(c, R(S5), R(S5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S6), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S3, R(S3) & 0xffff);
    set_reg(c, V1, c->lo);
    R(A0) = R(V0) + R(V1);
    guest_call(c, 0x800475e4, 0x800507bc);
    set_reg(c, V1, (u32)((s32)R(V0) >> 3));
    load_signed_half(c, A0, R(S1) + 0x364);
    set_reg(c, A2, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + 0x32);
    set_reg(c, V0, (s32)R(A0) < (s32)R(A2));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A2) < 150;
        if (guest_branch(c, taken))
            goto L_800507E0;
    }
    set_reg(c, A2, R(A0));
    set_reg(c, V0, (s32)R(A2) < 150);
L_800507E0:;
    if (guest_branch(c, R(V0) == 0))
        goto L_800507EC;
    set_reg(c, A2, 0x96);
L_800507EC:;
    load_word(c, V0, R(S1) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(S1) + 0x284);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(S1) + 0x2c8);
    load_word(c, V1, R(S1) + 0x2dc);
    set_reg(c, V0, R(V0) & 0x4000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) + 0x81;
        if (guest_branch(c, taken))
            goto L_80050828;
    }
    set_reg(c, V0, R(V1) + 0x21);
L_80050828:;
    set_reg(c, V0, -R(V0));
    set_reg(c, A0, R(SP) + 0x20);
    set_reg(c, A1, 0);
    set_reg(c, A3, R(S1));
    store_word(c, R(SP) + 0x24, R(V0));
    set_reg(c, V0, 0x800d0000);
    set_reg(c, V0, R(V0) - 0x44bc);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, 0x293c);
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, 0x2);
    store_word(c, R(SP) + 0x18, 0);
    MEM_W32(R(SP) + 0x1c, R(V0));
    guest_call(c, 0x8004b0ec, 0x80050860);
    set_reg(c, S2, 0x1);
    set_reg(c, A3, 0);
    set_reg(c, A0, 0xfffffc3f);
    set_reg(c, A1, R(V0));
    set_reg(c, V0, R(A1) << 16);
    load_word(c, V1, R(S1) + 0x2cc);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V1) & R(A0));
    MEM_W32(R(S1) + 0x2cc, R(V1));
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80050928;
    set_reg(c, T0, R(V0));
    set_reg(c, V1, R(A3) << 16);
L_80050890:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, A0, R(AT) - 0x44bc);
    guest_nop(c);
    set_reg(c, A2, (s32)R(S0) < (s32)R(A0));
    if (guest_branch(c, R(A2) != 0))
        goto L_800508D8;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050904;
L_800508D8:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V1, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8005090C;
    R(V0) = (s32)R(V1) < (s32)R(S0);
    if (guest_branch(c, R(A2) == 0))
        goto L_80050904;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A3) + 0x1;
        if (guest_branch(c, taken))
            goto L_80050910;
    }
L_80050904:;
    R(S2) = 0;
    guest_branch(c, true);
    goto L_80050928;
L_8005090C:;
    set_reg(c, V0, R(A3) + 0x1);
L_80050910:;
    set_reg(c, A3, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T0));
    R(V1) = R(A3) << 16;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050890;
L_80050928:;
    set_reg(c, V0, R(S2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) + 0x4000;
        if (guest_branch(c, taken))
            goto L_80050948;
    }
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x200);
    store_word(c, R(S1) + 0x2cc, R(V0));
    set_reg(c, V0, R(S0) + 0x4000);
L_80050948:;
    set_reg(c, S0, R(V0) & 0xffff);
    set_reg(c, S2, 0x1);
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    R(A3) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80050A00;
    set_reg(c, T0, R(V0));
    set_reg(c, V1, R(A3) << 16);
L_80050968:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, A0, R(AT) - 0x44bc);
    guest_nop(c);
    set_reg(c, A2, (s32)R(S0) < (s32)R(A0));
    if (guest_branch(c, R(A2) != 0))
        goto L_800509B0;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
    if (guest_branch(c, R(V0) == 0))
        goto L_800509DC;
L_800509B0:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V1, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_800509E4;
    R(V0) = (s32)R(V1) < (s32)R(S0);
    if (guest_branch(c, R(A2) == 0))
        goto L_800509DC;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A3) + 0x1;
        if (guest_branch(c, taken))
            goto L_800509E8;
    }
L_800509DC:;
    R(S2) = 0;
    guest_branch(c, true);
    goto L_80050A00;
L_800509E4:;
    set_reg(c, V0, R(A3) + 0x1);
L_800509E8:;
    set_reg(c, A3, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T0));
    R(V1) = R(A3) << 16;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050968;
L_80050A00:;
    set_reg(c, V0, R(S2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) + 0x4000;
        if (guest_branch(c, taken))
            goto L_80050A20;
    }
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x80);
    store_word(c, R(S1) + 0x2cc, R(V0));
    set_reg(c, V0, R(S0) + 0x4000);
L_80050A20:;
    set_reg(c, S0, R(V0) & 0xffff);
    set_reg(c, S2, 0x1);
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    R(A3) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80050AD8;
    set_reg(c, T0, R(V0));
    set_reg(c, V1, R(A3) << 16);
L_80050A40:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, A0, R(AT) - 0x44bc);
    guest_nop(c);
    set_reg(c, A2, (s32)R(S0) < (s32)R(A0));
    if (guest_branch(c, R(A2) != 0))
        goto L_80050A88;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050AB4;
L_80050A88:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V1, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050ABC;
    R(V0) = (s32)R(V1) < (s32)R(S0);
    if (guest_branch(c, R(A2) == 0))
        goto L_80050AB4;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A3) + 0x1;
        if (guest_branch(c, taken))
            goto L_80050AC0;
    }
L_80050AB4:;
    R(S2) = 0;
    guest_branch(c, true);
    goto L_80050AD8;
L_80050ABC:;
    set_reg(c, V0, R(A3) + 0x1);
L_80050AC0:;
    set_reg(c, A3, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T0));
    R(V1) = R(A3) << 16;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050A40;
L_80050AD8:;
    set_reg(c, V0, R(S2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) + 0x4000;
        if (guest_branch(c, taken))
            goto L_80050AF8;
    }
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x100);
    store_word(c, R(S1) + 0x2cc, R(V0));
    set_reg(c, V0, R(S0) + 0x4000);
L_80050AF8:;
    set_reg(c, S0, R(V0) & 0xffff);
    set_reg(c, S2, 0x1);
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    R(A3) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80050BB0;
    set_reg(c, T0, R(V0));
    set_reg(c, V1, R(A3) << 16);
L_80050B18:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, A0, R(AT) - 0x44bc);
    guest_nop(c);
    set_reg(c, A2, (s32)R(S0) < (s32)R(A0));
    if (guest_branch(c, R(A2) != 0))
        goto L_80050B60;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050B8C;
L_80050B60:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V1, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050B94;
    R(V0) = (s32)R(V1) < (s32)R(S0);
    if (guest_branch(c, R(A2) == 0))
        goto L_80050B8C;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A3) + 0x1;
        if (guest_branch(c, taken))
            goto L_80050B98;
    }
L_80050B8C:;
    R(S2) = 0;
    guest_branch(c, true);
    goto L_80050BB0;
L_80050B94:;
    set_reg(c, V0, R(A3) + 0x1);
L_80050B98:;
    set_reg(c, A3, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T0));
    R(V1) = R(A3) << 16;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050B18;
L_80050BB0:;
    set_reg(c, V0, R(S2));
    R(S2) = 0x1;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050BCC;
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x40);
    store_word(c, R(S1) + 0x2cc, R(V0));
L_80050BCC:;
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    R(A3) = 0;
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80050C7C;
    set_reg(c, T0, R(V0));
    set_reg(c, V1, R(A3) << 16);
L_80050BE4:;
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, A0, R(AT) - 0x44bc);
    guest_nop(c);
    set_reg(c, A2, (s32)R(S3) < (s32)R(A0));
    if (guest_branch(c, R(A2) != 0))
        goto L_80050C2C;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S3));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050C58;
L_80050C2C:;
    set_reg(c, AT, 0x800d0000);
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V1, R(AT) - 0x44b8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80050C60;
    R(V0) = (s32)R(V1) < (s32)R(S3);
    if (guest_branch(c, R(A2) == 0))
        goto L_80050C58;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A3) + 0x1;
        if (guest_branch(c, taken))
            goto L_80050C64;
    }
L_80050C58:;
    R(S2) = 0;
    guest_branch(c, true);
    goto L_80050C7C;
L_80050C60:;
    set_reg(c, V0, R(A3) + 0x1);
L_80050C64:;
    set_reg(c, A3, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(T0));
    R(V1) = R(A3) << 16;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050BE4;
L_80050C7C:;
    set_reg(c, V0, R(S2));
    R(A0) = R(S5);
    if (guest_branch(c, R(V0) != 0))
        goto L_80050D68;
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(A1) << 16);
    set_reg(c, A1, (u32)((s32)R(A1) >> 16));
    set_reg(c, A3, 0x800d0000);
    set_reg(c, A3, R(A3) - 0x44bc);
    R(A2) = 0x1;
    guest_call(c, 0x80049654, 0x80050ca4);
    set_reg(c, S0, R(V0) - R(S3));
    set_reg(c, S0, R(S0) & 0xffff);
    set_reg(c, V0, (s32)R(S0) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_80050CC8;
    }
    set_reg(c, V0, (s32)R(S0) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S2);
        if (guest_branch(c, taken))
            goto L_80050CD0;
    }
    set_reg(c, V0, 0xffff0000);
L_80050CC8:;
    set_reg(c, S0, R(S0) + R(V0));
L_80050CCC:;
    set_reg(c, V0, R(S2));
L_80050CD0:;
    R(A0) = R(S5);
    if (guest_branch(c, R(V0) != 0))
        goto L_80050D68;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, 0x40000000);
    set_reg(c, V0, R(V0) & R(V1));
    R(V1) = 0x100000;
    if (guest_branch(c, R(V0) == 0))
        goto L_80050D0C;
    load_word(c, V0, R(S1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80050D0C;
    set_reg(c, S0, -R(S0));
L_80050D0C:;
    R(V0) = (s32)R(S0) < 801;
    if (guest_branch(c, (s32)R(S0) <= 0))
        goto L_80050D3C;
    load_word(c, A0, R(S1) + 0x20);
    guest_nop(c);
    load_word(c, V1, R(A0) + 0x48);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) + R(S0);
        if (guest_branch(c, taken))
            goto L_80050D30;
    }
    MEM_W32(R(A0) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_80050E98;
L_80050D30:;
    set_reg(c, V0, R(V1) + 0x320);
    MEM_W32(R(A0) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_80050E98;
L_80050D3C:;
    set_reg(c, A1, -R(S0));
    load_word(c, A0, R(S1) + 0x20);
    set_reg(c, V0, (s32)R(A1) < 801);
    load_word(c, V1, R(A0) + 0x48);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) - R(A1);
        if (guest_branch(c, taken))
            goto L_80050D5C;
    }
    MEM_W32(R(A0) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_80050E98;
L_80050D5C:;
    set_reg(c, V0, R(V1) - 0x320);
    MEM_W32(R(A0) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_80050E98;
L_80050D68:;
    R(A1) = R(S6);
    guest_call(c, 0x80047684, 0x80050d70);
    load_word(c, A1, R(GP) + 0x244);
    set_reg(c, A0, R(V0) << 4);
    load_word(c, V0, R(A1));
    set_reg(c, V1, 0x7800000);
    set_reg(c, V0, R(V0) & R(V1));
    R(S0) = R(A0) - R(S4);
    if (guest_branch(c, R(V0) != 0))
        goto L_80050DD0;
    load_word(c, V0, R(A1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    R(S0) = R(S0) & 0xffff;
    if (guest_branch(c, R(V0) == 0))
        goto L_80050DD4;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    R(V1) = 0x100000;
    if (guest_branch(c, R(V0) != 0))
        goto L_80050DCC;
    load_word(c, V0, R(S1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(S0) = R(A0) - R(S4);
    if (guest_branch(c, R(V0) != 0))
        goto L_80050DD0;
    set_reg(c, A0, -R(A0));
L_80050DCC:;
    set_reg(c, S0, R(A0) - R(S4));
L_80050DD0:;
    set_reg(c, S0, R(S0) & 0xffff);
L_80050DD4:;
    set_reg(c, V0, (s32)R(S0) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000;
        if (guest_branch(c, taken))
            goto L_80050DEC;
    }
    set_reg(c, V0, (s32)R(S0) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_80050DF0;
    }
L_80050DEC:;
    set_reg(c, S0, R(S0) + R(V0));
L_80050DF0:;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80050E34;
    if (guest_branch(c, R(FP) == 0))
        goto L_80050E28;
    load_word(c, A0, R(S1) + 0x20);
    R(V1) = R(S0);
    if (guest_branch(c, (s32)R(S0) >= 0))
        goto L_80050E1C;
    set_reg(c, V1, R(S0) + 0x3);
L_80050E1C:;
    load_word(c, V0, R(A0) + 0x48);
    R(V1) = (u32)((s32)R(V1) >> 2);
    guest_branch(c, true);
    goto L_80050E64;
L_80050E28:;
    set_reg(c, V0, 0x55550000);
    R(V0) = R(V0) | 0x5556;
    guest_branch(c, true);
    goto L_80050E78;
L_80050E34:;
    R(A0) = R(S7);
    guest_call(c, 0x8004d27c, 0x80050e3c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80050E98;
    if (guest_branch(c, R(FP) == 0))
        goto L_80050E70;
    load_word(c, A0, R(S1) + 0x20);
    R(V1) = R(S0);
    if (guest_branch(c, (s32)R(S0) >= 0))
        goto L_80050E5C;
    set_reg(c, V1, R(S0) + 0x7);
L_80050E5C:;
    load_word(c, V0, R(A0) + 0x48);
    set_reg(c, V1, (u32)((s32)R(V1) >> 3));
L_80050E64:;
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(A0) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_80050E98;
L_80050E70:;
    set_reg(c, V0, 0x2aaa0000);
    set_reg(c, V0, R(V0) | 0xaaab);
L_80050E78:;
    nc_mult(c, R(S0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A0, R(S1) + 0x20);
    set_reg(c, V0, (u32)((s32)R(S0) >> 31));
    load_word(c, V1, R(A0) + 0x48);
    set_reg(c, T1, c->hi);
    set_reg(c, V0, R(T1) - R(V0));
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(A0) + 0x48, R(V1));
L_80050E98:;
    load_word(c, RA, R(SP) + 0x54);
    load_word(c, FP, R(SP) + 0x50);
    load_word(c, S7, R(SP) + 0x4c);
    load_word(c, S6, R(SP) + 0x48);
    load_word(c, S5, R(SP) + 0x44);
    load_word(c, S4, R(SP) + 0x40);
    load_word(c, S3, R(SP) + 0x3c);
    load_word(c, S2, R(SP) + 0x38);
    load_word(c, S1, R(SP) + 0x34);
    load_word(c, S0, R(SP) + 0x30);
    set_reg(c, SP, R(SP) + 0x58);
    guest_return(c);
    return true;
}
