#include "decomp/guest_ops.h"
#include "decomp/psx2_game.h"

/* PSX2.EXE game routines from 0x80018000 to 0x80038F3C with no twin in another executable,
 * written instruction for instruction like those in psx2_game.c: every register a routine
 * writes is left as the original leaves it, and every instruction is charged where the
 * interpreter charges it. A branch or jump retires with its delay slot; the condition is
 * taken before the delay slot runs. Names are addresses until the routines are understood. */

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
    K0,
    K1,
    GP,
    SP,
    FP,
    RA
};

/* The signed low half that pairs with guest_hi(address). */
static inline u32 lo(u32 address) {
    return (u32)(s32)(s16)address;
}

/* A branch whose delay slot is a load: the pair retires with the load's cost. */
static inline bool branch_load(CPUState *c, bool taken) {
    NC_POLL(c, NC_INSN_CYCLES + NC_LOAD_CYCLES);
    return taken;
}

bool nc_psx2_8001A304(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x1c, R(RA));
    MEM_W32(R(SP) + 0x18, R(S0));
    guest_call(c, 0x80081838, 0x8001a314);
    load_word(c, V0, R(GP) + 0x244);
    MEM_W32(R(V0) + 0x24, 0);
    guest_call(c, 0x80062374, 0x8001a320);
    guest_call(c, 0x8006ba24, 0x8001a328);
    set_reg(c, A1, 0x801f0000);
    load_word_hi(c, A0, 0x8008ed98);
    load_word_hi(c, V0, 0x8008ed9c);
    set_reg(c, A1, R(A1) | 0xef00);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A1, R(A1) - R(A0));
    store_word(c, R(GP) + 0x338, R(A1));
    guest_call(c, 0x8006ef9c, 0x8001a354);
    guest_call(c, 0x8006da40, 0x8001a35c);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x24);
    store_word_at(c, 0x8008f110, 0);
    store_word_at(c, 0x8008f0e0, 0);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001A6A8;
    set_address(c, S0, 0x80088724);
L_8001A388:;
    guest_call(c, 0x8006da40, 0x8001a390);
    set_reg(c, V1, 0xfff70000);
    set_reg(c, V1, R(V1) | 0x7ff8);
    set_reg(c, A2, 0xfcff0000);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, A3, 0xffff0000);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, A3, R(A3) | 0x57ff);
    load_word(c, V0, R(A0));
    set_reg(c, A1, 0xe7ff0000);
    set_reg(c, V0, R(V0) & R(V1));
    load_word(c, V1, R(A0) + 0x4);
    set_reg(c, A1, R(A1) | 0xffff);
    store_word(c, R(A0), R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(A2));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | 0x1);
    store_word(c, R(A0) + 0x4, R(V1));
    store_word(c, R(A0), R(V0));
    store_word_at(c, 0x800d4bdc, 0);
    guest_call(c, 0x8006d2cc, 0x8001a3f0);
    load_word(c, A1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(A1) + 0x4);
    store_half(c, R(GP) + 0xfc, R(V0));
    set_reg(c, V1, R(V1) & 0x8200);
    {
        const bool taken = R(V1) == 0;
        R(V1) = 0x00010000;
        if (guest_branch(c, taken))
            goto L_8001A420;
    }
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(A1), R(V0));
    guest_branch(c, true);
    goto L_8001A47C;
L_8001A420:;
    set_reg(c, V1, 0xfffe0000);
    load_word(c, V0, R(A1));
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, A2, R(V0) & R(V1));
    set_reg(c, V0, R(V0) & 0x30);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(A1), R(A2));
        if (guest_branch(c, taken))
            goto L_8001A464;
    }
    set_reg(c, V0, 0xffdf0000);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, A0, 0xff7f0000);
    set_reg(c, A0, R(A0) | 0xffff);
    load_word(c, V1, R(A1) + 0x4);
    set_reg(c, V0, R(A2) & R(V0));
    store_word(c, R(A1), R(V0));
    set_reg(c, V1, R(V1) & R(A0));
    MEM_W32(R(A1) + 0x4, R(V1));
    guest_branch(c, true);
    goto L_8001A47C;
L_8001A464:;
    load_word(c, V0, R(A1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x14;
        if (guest_branch(c, taken))
            goto L_8001A47C;
    }
    store_half(c, R(GP) + 0xfc, R(V0));
L_8001A47C:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x24);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001A6A8;
L_8001A494:;
    guest_call(c, 0x8006daf4, 0x8001a49c);
    load_word_hi(c, V0, 0x8008ef1c);
    set_reg(c, A1, guest_hi(0x800d7c22));
    load_signed_half(c, A1, 0x800d7c22);
    load_signed_half(c, V1, R(GP) + 0xfc);
    store_word_at(c, 0x8008f0e0, R(V0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, guest_hi(0x800818ec));
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, A0, R(AT) + lo(0x800818ec));
    guest_call(c, 0x8006e088, 0x8001a4d8);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001A4FC;
    set_address(c, A0, 0x800615b0);
    guest_call(c, 0x800742a8, 0x8001a4f0);
    store_half(c, R(GP) + 0x394, 0);
    guest_branch(c, true);
    goto L_8001A534;
L_8001A4FC:;
    load_word_hi(c, V1, 0x8008ef1c);
    load_word_hi(c, V0, 0x8008f0e0);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    store_word_at(c, 0x8008f0e0, R(V0));
    guest_call(c, 0x8006e38c, 0x8001a530);
    store_half(c, R(GP) + 0x394, R(V0));
L_8001A534:;
    guest_call(c, 0x8006a914, 0x8001a53c);
    guest_call(c, 0x8006daf4, 0x8001a544);
    load_half(c, V1, R(GP) + 0x394);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0x3);
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) << 16;
        if (guest_branch(c, taken))
            goto L_8001A56C;
    }
    set_reg(c, V0, R(V1) - 0x6);
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 16;
        if (guest_branch(c, taken))
            goto L_8001A5D8;
    }
L_8001A56C:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0x7);
    if (guest_branch(c, R(V0) == R(V1)))
        goto L_8001A5D4;
    load_half(c, V0, R(GP) + 0xfc);
    set_reg(c, V1, 0x14);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(GP) + 0xfc, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    {
        const bool taken = R(V0) != R(V1);
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8001A5D8;
    }
    R(A1) = 0;
    guest_call(c, 0x80066ed0, 0x8001a5a4);
    set_reg(c, A0, R(S0) - 0x190);
    R(A1) = 0;
    guest_call(c, 0x80066ed0, 0x8001a5b0);
    set_reg(c, A0, R(S0) - 0xfa);
    R(A1) = 0;
    guest_call(c, 0x80066ed0, 0x8001a5bc);
    set_address(c, A0, 0x800181a4);
    guest_call(c, 0x8006ee70, 0x8001a5cc);
    guest_branch(c, true);
    goto L_8001A690;
L_8001A5D4:;
    store_half(c, R(GP) + 0xfc, 0);
L_8001A5D8:;
    load_signed_half(c, A1, R(GP) + 0x394);
    set_reg(c, V0, 0x5);
    {
        const bool taken = R(A1) == R(V0);
        R(V1) = R(A1);
        if (guest_branch(c, taken))
            goto L_8001A604;
    }
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x30);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) - 0x1;
        if (guest_branch(c, taken))
            goto L_8001A650;
    }
L_8001A604:;
    set_reg(c, A2, 0xffdf0000);
    set_reg(c, A2, R(A2) | 0xffff);
    load_word(c, A1, R(GP) + 0x244);
    set_reg(c, V1, (u32)-17);
    load_word(c, V0, R(A1));
    set_reg(c, A0, (u32)-9);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, (u32)-33);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A1), R(V0));
    load_word(c, V0, R(A1) + 0x4);
    set_reg(c, V1, (u32)-2);
    set_reg(c, V0, R(V0) & R(V1));
    load_word(c, V1, R(A1));
    set_reg(c, V0, R(V0) & R(A0));
    store_word(c, R(A1) + 0x4, R(V0));
    set_reg(c, V1, R(V1) & R(A2));
    MEM_W32(R(A1), R(V1));
    guest_branch(c, true);
    goto L_8001A690;
L_8001A650:;
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8001A680;
    }
    if (guest_branch(c, R(A1) != R(V0)))
        goto L_8001A690;
    set_address(c, A0, 0x800181b4);
    guest_call(c, 0x8006ee70, 0x8001a678);
    guest_branch(c, true);
    goto L_8001A690;
L_8001A680:;
    load_word(c, V0, R(A0) + 0x24);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001A494;
L_8001A690:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x24);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001A388;
L_8001A6A8:;
    guest_call(c, 0x800623cc, 0x8001a6b0);
    set_reg(c, V0, 0);
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8001A6C8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    store_word(c, R(SP) + 0x14, R(RA));
    R(S0) = R(A0);
    guest_call(c, 0x8002b5fc, 0x8001a6dc);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8001A6EC;
    nc_break(c, 0x8001a6e8, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8001A6EC:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8001A704;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8001A704;
    nc_break(c, 0x8001a700, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8001A704:;
    set_reg(c, V0, c->hi);
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8001A808(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x78);
    set_reg(c, A3, R(SP) + 0x10);
    set_address(c, A2, 0x800181c4);
    set_reg(c, V0, R(A3) | R(A2));
    set_reg(c, V0, R(V0) & 0x3);
    store_word(c, R(SP) + 0x74, R(RA));
    store_word(c, R(SP) + 0x70, R(S2));
    store_word(c, R(SP) + 0x6c, R(S1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x68, R(S0));
        if (guest_branch(c, taken))
            goto L_8001A898;
    }
    set_reg(c, T0, R(A2) + 0x50);
L_8001A838:;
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
    {
        const bool taken = R(A2) != R(T0);
        R(A3) = R(A3) + 0x10;
        if (guest_branch(c, taken))
            goto L_8001A838;
    }
    guest_branch(c, true);
    goto L_8001A8C8;
L_8001A88C:;
    load_half(c, V0, R(V0) + 0xe);
    guest_branch(c, true);
    goto L_8001A93C;
L_8001A898:;
    set_reg(c, T0, R(A2) + 0x50);
L_8001A89C:;
    load_word(c, V0, R(A2));
    load_word(c, V1, R(A2) + 0x4);
    load_word(c, A0, R(A2) + 0x8);
    load_word(c, A1, R(A2) + 0xc);
    store_word(c, R(A3), R(V0));
    store_word(c, R(A3) + 0x4, R(V1));
    store_word(c, R(A3) + 0x8, R(A0));
    store_word(c, R(A3) + 0xc, R(A1));
    set_reg(c, A2, R(A2) + 0x10);
    {
        const bool taken = R(A2) != R(T0);
        R(A3) = R(A3) + 0x10;
        if (guest_branch(c, taken))
            goto L_8001A89C;
    }
L_8001A8C8:;
    R(V0) = nc_lwl(c, R(A2) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A2), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A2) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A2) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(A3) + 0x3, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A3), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(A3) + 0x7, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A3) + 0x4, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word_hi(c, S2, 0x800ce9c4);
    set_reg(c, S1, 0);
    set_reg(c, S0, R(SP) + 0x10);
L_8001A8F8:;
    load_byte(c, V1, R(S2) + 0x38a);
    load_signed_half(c, V0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8001A928;
    load_signed_half(c, A0, R(S0) + 0x2);
    load_word(c, V0, R(S2) + 0x48);
    set_reg(c, A0, R(A0) << 3);
    R(A0) = R(V0) + R(A0);
    guest_call(c, 0x80043dd0, 0x8001a920);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001A88C;
L_8001A928:;
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < 22);
    {
        const bool taken = R(V0) != 0;
        R(S0) = R(S0) + 0x4;
        if (guest_branch(c, taken))
            goto L_8001A8F8;
    }
    set_reg(c, V0, 0);
L_8001A93C:;
    load_word(c, RA, R(SP) + 0x74);
    load_word(c, S2, R(SP) + 0x70);
    load_word(c, S1, R(SP) + 0x6c);
    load_word(c, S0, R(SP) + 0x68);
    set_reg(c, SP, R(SP) + 0x78);
    guest_return(c);
    return true;
}

bool nc_psx2_8001A958(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    load_word(c, A1, R(S0));
    guest_call(c, 0x8004ce18, 0x8001a978);
    R(S1) = R(V0);
    guest_call(c, 0x8001a808, 0x8001a980);
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, A2, R(V0));
    load_word(c, V1, R(V1));
    set_reg(c, V0, 0x04000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x16;
        if (guest_branch(c, taken))
            goto L_8001A9BC;
    }
    load_byte(c, V1, R(S0) + 0x388);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8001AA18;
    R(A0) = R(S0);
    guest_call(c, 0x8001aaf0, 0x8001a9b4);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8001AAD8;
L_8001A9BC:;
    set_reg(c, V0, 0x02000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_8001A9DC;
    }
    load_byte(c, V1, R(S0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V1) = 0xfffe0000;
        if (guest_branch(c, taken))
            goto L_8001AA08;
    }
L_8001A9DC:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x00800000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_8001AA18;
    }
    load_byte(c, V1, R(S0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0xfffe0000;
        if (guest_branch(c, taken))
            goto L_8001AA18;
    }
L_8001AA08:;
    load_word(c, V0, R(S0) + 0x2d0);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2d0, R(V0));
L_8001AA18:;
    load_byte(c, V0, R(S0) + 0x388);
    guest_nop(c);
    set_reg(c, V1, R(V0) - 0x5);
    set_reg(c, V0, R(V1) < 0x21u);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 2;
        if (guest_branch(c, taken))
            goto L_8001AA9C;
    }
    set_reg(c, AT, guest_hi(0x800182c4));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) + lo(0x800182c4));
    guest_nop(c);
    {
        const u32 target = R(V0);
        guest_branch(c, true);
        switch (target) {
        case 0x8001aa48u:
            goto L_8001AA48;
        case 0x8001aa5cu:
            goto L_8001AA5C;
        case 0x8001aa6cu:
            goto L_8001AA6C;
        case 0x8001aa7cu:
            goto L_8001AA7C;
        case 0x8001aa8cu:
            goto L_8001AA8C;
        case 0x8001aa9cu:
            goto L_8001AA9C;
        case 0x8001aad4u:
            goto L_8001AAD4;
        default:
            nc_jump(c, target);
            return true;
        }
    }
L_8001AA48:;
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x8001aed4, 0x8001aa54);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8001AAD8;
L_8001AA5C:;
    R(A0) = R(S0);
    guest_call(c, 0x8001b6b8, 0x8001aa64);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8001AAD8;
L_8001AA6C:;
    R(A0) = R(S0);
    guest_call(c, 0x8001ac28, 0x8001aa74);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8001AAD8;
L_8001AA7C:;
    R(A0) = R(S0);
    guest_call(c, 0x8001c2d0, 0x8001aa84);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8001AAD8;
L_8001AA8C:;
    R(A0) = R(S0);
    guest_call(c, 0x8001ca14, 0x8001aa94);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8001AAD8;
L_8001AA9C:;
    load_word(c, V1, R(S0) + 0x2cc);
    set_reg(c, V0, (u32)-5);
    set_reg(c, V0, R(V1) & R(V0));
    set_reg(c, V1, R(V1) & 0x8);
    {
        const bool taken = R(V1) != 0;
        MEM_W32(R(S0) + 0x2cc, R(V0));
        if (guest_branch(c, taken))
            goto L_8001AAC8;
    }
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x8001affc, 0x8001aac0);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8001AAD8;
L_8001AAC8:;
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x8001b380, 0x8001aad4);
L_8001AAD4:;
    set_reg(c, V0, 0x1);
L_8001AAD8:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8001AAF0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, guest_hi(0x800d4c98));
    load_signed_half(c, V0, 0x800d4c98);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x14, R(RA));
        if (guest_branch(c, taken))
            goto L_8001AB38;
    }
    R(A0) = 0;
    guest_call(c, 0x800453f0, 0x8001ab14);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x3);
    MEM_W32(R(A0), R(V0));
    guest_call(c, 0x80053fc0, 0x8001ab24);
    set_reg(c, V0, 0xa);
    store_word_at(c, 0x800d77a0, R(V0));
    guest_branch(c, true);
    goto L_8001AC14;
L_8001AB38:;
    load_word_hi(c, V0, 0x800ce9c4);
    set_reg(c, A0, R(S0));
    MEM_W32(R(A0), R(V0));
    guest_call(c, 0x80054074, 0x8001ab4c);
    set_reg(c, A0, 0x1);
    set_address(c, S0, 0x800d77a0);
    set_reg(c, V0, 0xa);
    MEM_W32(R(S0), R(V0));
    guest_call(c, 0x800453f0, 0x8001ab64);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00040000;
        if (guest_branch(c, taken))
            goto L_8001AB80;
    }
    load_word(c, V0, R(V0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001AC14;
L_8001AB80:;
    R(A0) = 0x1;
    guest_call(c, 0x800453f0, 0x8001ab88);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00040000;
        if (guest_branch(c, taken))
            goto L_8001ABA4;
    }
    load_word(c, V0, R(V0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001AC14;
L_8001ABA4:;
    R(A0) = 0x6;
    guest_call(c, 0x800453f0, 0x8001abac);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00040000;
        if (guest_branch(c, taken))
            goto L_8001ABC8;
    }
    load_word(c, V0, R(V0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001AC14;
L_8001ABC8:;
    R(A0) = 0x7;
    guest_call(c, 0x800453f0, 0x8001abd0);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00040000;
        if (guest_branch(c, taken))
            goto L_8001ABEC;
    }
    load_word(c, V0, R(V0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001AC14;
L_8001ABEC:;
    R(A0) = 0x8;
    guest_call(c, 0x800453f0, 0x8001abf4);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00040000;
        if (guest_branch(c, taken))
            goto L_8001AC10;
    }
    load_word(c, V0, R(V0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001AC14;
L_8001AC10:;
    store_word(c, R(S0), 0);
L_8001AC14:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8001AED4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x2c, R(S1));
    set_address(c, A1, 0x8001821c);
    R(V0) = nc_lwl(c, R(A1) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A1), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A1) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A1) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwl(c, R(A1) + 0xb, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwr(c, R(A1) + 0x8, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x13, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x10, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x17, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x14, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x1b, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x18, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    R(V0) = nc_lwl(c, R(A1) + 0xf, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A1) + 0xc, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A1) + 0x13, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A1) + 0x10, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x1f, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x1c, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x23, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x20, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, 0x00100000);
    set_reg(c, V1, R(V1) | 0x8);
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(S1) = R(SP) + 0x10;
        if (guest_branch(c, taken))
            goto L_8001AF84;
    }
    R(A0) = R(S0);
    guest_call(c, 0x800540f4, 0x8001af64);
    set_reg(c, V0, R(V0) << 16);
    {
        const bool taken = R(V0) == 0;
        R(V1) = (u32)-9;
        if (guest_branch(c, taken))
            goto L_8001AFE4;
    }
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    R(V0) = R(V0) | 0x4;
    guest_branch(c, true);
    goto L_8001AFE0;
L_8001AF84:;
    guest_call(c, 0x8002b5fc, 0x8001af8c);
    set_reg(c, V1, 0x66660000);
    set_reg(c, V1, R(V1) | 0x6667);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V0) >> 31));
    set_reg(c, A2, c->hi);
    set_reg(c, A0, (u32)((s32)R(A2) >> 1));
    set_reg(c, A0, R(A0) - R(V1));
    set_reg(c, V1, R(A0) << 2);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_signed_half(c, A1, R(V0));
    R(A0) = R(S0);
    guest_call(c, 0x80053f38, 0x8001afc8);
    set_reg(c, V0, R(V0) << 16);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001AFE4;
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0xc);
L_8001AFE0:;
    store_word(c, R(S0) + 0x2cc, R(V0));
L_8001AFE4:;
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8001AFFC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x60);
    store_word(c, R(SP) + 0x4c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x54, R(S5));
    set_reg(c, S5, R(A1));
    store_word(c, R(SP) + 0x40, R(S0));
    set_reg(c, S0, R(A2));
    store_word(c, R(SP) + 0x5c, R(RA));
    store_word(c, R(SP) + 0x58, R(S6));
    store_word(c, R(SP) + 0x50, R(S4));
    store_word(c, R(SP) + 0x48, R(S2));
    store_word(c, R(SP) + 0x44, R(S1));
    set_address(c, A1, 0x8001821c);
    R(V0) = nc_lwl(c, R(A1) + 0x3, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A1), R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A1) + 0x7, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A1) + 0x4, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwl(c, R(A1) + 0xb, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwr(c, R(A1) + 0x8, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x23, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x20, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x27, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x24, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x2b, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x28, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    R(V0) = nc_lwl(c, R(A1) + 0xf, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V0) = nc_lwr(c, R(A1) + 0xc, R(V0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwl(c, R(A1) + 0x13, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(A1) + 0x10, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(SP) + 0x2f, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x2c, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(SP) + 0x33, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(SP) + 0x30, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S3));
    guest_nop(c);
    load_byte(c, V1, R(V0) + 0x38a);
    set_reg(c, V0, 0x3);
    {
        const bool taken = R(V1) != R(V0);
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_8001B0C8;
    }
    set_reg(c, V0, guest_hi(0x800d779c));
    load_half(c, V0, 0x800d779c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x50);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B0C8;
    guest_call(c, 0x8002b5fc, 0x8001b0bc);
    set_reg(c, V0, R(V0) & 0x7);
    set_reg(c, V0, R(V0) < 0x1u);
    set_reg(c, A0, R(V0));
L_8001B0C8:;
    load_word(c, V0, R(S3) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B11C;
    load_byte(c, V0, R(S3) + 0x397);
    guest_nop(c);
    set_reg(c, V0, R(S0) + R(V0));
    set_reg(c, V0, (s32)R(S5) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0);
        if (guest_branch(c, taken))
            goto L_8001B11C;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B11C;
    load_word(c, V0, R(S3));
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x398);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0xf);
    set_reg(c, V0, R(V0) < 0x2u);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001B164;
L_8001B11C:;
    load_word(c, V0, R(S3) + 0x2cc);
    set_reg(c, V1, (u32)-17);
    set_reg(c, V1, R(V0) & R(V1));
    set_reg(c, V0, R(V0) & 0x4);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S3) + 0x2cc, R(V1));
        if (guest_branch(c, taken))
            goto L_8001B144;
    }
    R(A0) = R(S3);
    guest_call(c, 0x8005426c, 0x8001b13c);
    guest_branch(c, true);
    goto L_8001B354;
L_8001B144:;
    set_reg(c, V0, R(V1) | 0xc);
    store_word(c, R(S3) + 0x2cc, R(V0));
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S5));
    R(A2) = R(S0);
    guest_call(c, 0x8001b380, 0x8001b15c);
    guest_branch(c, true);
    goto L_8001B354;
L_8001B164:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V1) = 0x00100000;
        if (guest_branch(c, taken))
            goto L_8001B1A4;
    }
    load_word(c, V0, R(S3) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S3);
        if (guest_branch(c, taken))
            goto L_8001B1A4;
    }
    set_reg(c, A1, R(SP) + 0x38);
    R(A2) = 0;
    guest_call(c, 0x8004ce7c, 0x8001b19c);
    guest_branch(c, true);
    goto L_8001B1D4;
L_8001B1A4:;
    R(A0) = R(S3);
    guest_call(c, 0x8001a7b8, 0x8001b1ac);
    set_reg(c, V1, 0x3);
    {
        const bool taken = R(V0) != R(V1);
        R(A0) = R(S3);
        if (guest_branch(c, taken))
            goto L_8001B1CC;
    }
    set_reg(c, A1, R(SP) + 0x38);
    R(A2) = 0x1;
    guest_call(c, 0x8004ce7c, 0x8001b1c4);
    guest_branch(c, true);
    goto L_8001B1D4;
L_8001B1CC:;
    load_word_hi(c, V0, 0x800ce9c4);
L_8001B1D4:;
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B1E8;
    load_word_hi(c, V0, 0x800ce9c4);
L_8001B1E8:;
    guest_nop(c);
    store_word(c, R(S3), R(V0));
    set_reg(c, S2, 0);
    set_reg(c, S1, R(SP) + 0x10);
    set_reg(c, S6, R(S1));
    set_reg(c, S4, R(SP) + 0x22);
    set_reg(c, S0, R(S4));
L_8001B204:;
    load_signed_half(c, A0, R(S0));
    load_word(c, V0, R(S3) + 0x48);
    set_reg(c, A0, R(A0) << 3);
    R(A0) = R(V0) + R(A0);
    guest_call(c, 0x80043dd0, 0x8001b218);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001B22C;
    load_half(c, V0, R(V0) + 0xe);
    MEM_W32(R(SP) + 0x38, R(V0));
    guest_branch(c, true);
    goto L_8001B230;
L_8001B22C:;
    store_word(c, R(SP) + 0x38, 0);
L_8001B230:;
    load_word(c, V0, R(SP) + 0x38);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S5) < (s32)R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2);
        if (guest_branch(c, taken))
            goto L_8001B25C;
    }
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 15));
    load_half(c, V1, R(S1) + 0x10);
    set_reg(c, V0, R(V0) + R(S6));
    store_half(c, R(V0), R(V1));
L_8001B25C:;
    set_reg(c, S0, R(S0) + 0x4);
    set_reg(c, V0, R(S4) + 0x14);
    set_reg(c, V0, (s32)R(S0) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x4;
        if (guest_branch(c, taken))
            goto L_8001B204;
    }
    set_reg(c, V0, R(S2) << 16);
    set_reg(c, S0, (u32)((s32)R(V0) >> 16));
    {
        const bool taken = R(S0) == 0;
        R(V0) = 0x6;
        if (guest_branch(c, taken))
            goto L_8001B2CC;
    }
    guest_call(c, 0x8002b5fc, 0x8001b288);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8001B298;
    nc_break(c, 0x8001b294, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8001B298:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8001B2B0;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8001B2B0;
    nc_break(c, 0x8001b2ac, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8001B2B0:;
    set_reg(c, V1, c->hi);
    guest_nop(c);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V0, R(SP) + R(V1));
    load_signed_half(c, A1, R(V0) + 0x10);
    guest_branch(c, true);
    goto L_8001B34C;
L_8001B2CC:;
    load_byte(c, V1, R(S3) + 0x39b);
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8001B354;
    guest_call(c, 0x8002b5fc, 0x8001b2e4);
    set_reg(c, V1, R(V0) & 0x1);
    {
        const bool taken = R(V1) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001B300;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8001B310;
    guest_branch(c, true);
    goto L_8001B354;
L_8001B300:;
    R(A0) = R(S3);
    guest_call(c, 0x80054074, 0x8001b308);
    guest_branch(c, true);
    goto L_8001B354;
L_8001B310:;
    guest_call(c, 0x8002b5fc, 0x8001b318);
    set_reg(c, V1, 0x66660000);
    set_reg(c, V1, R(V1) | 0x6667);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V0) >> 31));
    set_reg(c, A3, c->hi);
    set_reg(c, A0, (u32)((s32)R(A3) >> 1));
    set_reg(c, A0, R(A0) - R(V1));
    set_reg(c, V1, R(A0) << 2);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(SP) + R(V0));
    load_signed_half(c, A1, R(V0) + 0x20);
L_8001B34C:;
    R(A0) = R(S3);
    guest_call(c, 0x80053f38, 0x8001b354);
L_8001B354:;
    load_word(c, RA, R(SP) + 0x5c);
    load_word(c, S6, R(SP) + 0x58);
    load_word(c, S5, R(SP) + 0x54);
    load_word(c, S4, R(SP) + 0x50);
    load_word(c, S3, R(SP) + 0x4c);
    load_word(c, S2, R(SP) + 0x48);
    load_word(c, S1, R(SP) + 0x44);
    load_word(c, S0, R(SP) + 0x40);
    set_reg(c, SP, R(SP) + 0x60);
    guest_return(c);
    return true;
}

bool nc_psx2_8001B380(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    load_word(c, V1, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(S2) = R(A2);
        if (guest_branch(c, taken))
            goto L_8001B3C8;
    }
    set_reg(c, V0, (u32)-17);
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(S0) + 0x2cc, R(V0));
L_8001B3C8:;
    R(A0) = R(S0);
    guest_call(c, 0x8001a71c, 0x8001b3d0);
    set_reg(c, V1, (s32)R(V0) < 8193);
    set_reg(c, S5, R(V1) ^ 0x1);
    set_reg(c, V0, (s32)R(V0) < -8192);
    load_word_hi(c, V1, 0x800ce9c4);
    set_reg(c, S4, R(V0));
    store_word(c, R(S0), R(V1));
    load_byte(c, V1, R(V1) + 0x38a);
    set_reg(c, V0, 0x3);
    {
        const bool taken = R(V1) != R(V0);
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_8001B428;
    }
    set_reg(c, V0, guest_hi(0x800d779c));
    load_half(c, V0, 0x800d779c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x50);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B428;
    guest_call(c, 0x8002b5fc, 0x8001b41c);
    set_reg(c, V0, R(V0) & 0x7);
    set_reg(c, V0, R(V0) < 0x1u);
    set_reg(c, S3, R(V0));
L_8001B428:;
    R(A0) = R(S0);
    guest_call(c, 0x8001a7b8, 0x8001b430);
    set_reg(c, V1, 0x1);
    {
        const bool taken = R(V0) != R(V1);
        R(V0) = R(S4);
        if (guest_branch(c, taken))
            goto L_8001B468;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S5);
        if (guest_branch(c, taken))
            goto L_8001B468;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B468;
    load_word(c, V1, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8001B57C;
    }
    R(V0) = (u32)-9;
    guest_branch(c, true);
    goto L_8001B590;
L_8001B468:;
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V1, R(V0) >> 7);
    set_reg(c, V1, R(V1) ^ 0x1);
    set_reg(c, A2, R(V1) & 0x1);
    set_reg(c, V1, R(V0) >> 6);
    set_reg(c, V1, R(V1) ^ 0x1);
    set_reg(c, V1, R(V1) & 0x1);
    set_reg(c, A3, R(V1));
    set_reg(c, V0, R(V0) >> 8);
    set_reg(c, V0, R(V0) ^ 0x1);
    set_reg(c, A0, R(V0) & 0x1);
    {
        const bool taken = R(S2) != 0;
        R(A1) = R(A0);
        if (guest_branch(c, taken))
            goto L_8001B4AC;
    }
    set_reg(c, V0, R(S3));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S4);
        if (guest_branch(c, taken))
            goto L_8001B4EC;
    }
L_8001B4AC:;
    load_byte(c, V0, R(S0) + 0x397);
    guest_nop(c);
    set_reg(c, V0, R(S2) + R(V0));
    set_reg(c, V0, (s32)R(S1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2);
        if (guest_branch(c, taken))
            goto L_8001B4DC;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0);
        if (guest_branch(c, taken))
            goto L_8001B4FC;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1);
        if (guest_branch(c, taken))
            goto L_8001B558;
    }
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8001B524;
    }
L_8001B4DC:;
    R(A0) = R(S0);
    guest_call(c, 0x8005426c, 0x8001b4e4);
    guest_branch(c, true);
    goto L_8001B5AC;
L_8001B4EC:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A2);
        if (guest_branch(c, taken))
            goto L_8001B510;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S5);
        if (guest_branch(c, taken))
            goto L_8001B514;
    }
L_8001B4FC:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x3;
    guest_call(c, 0x80053fc0, 0x8001b508);
    guest_branch(c, true);
    goto L_8001B5AC;
L_8001B510:;
    set_reg(c, V0, R(S5));
L_8001B514:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3);
        if (guest_branch(c, taken))
            goto L_8001B534;
    }
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8001B534;
    }
L_8001B524:;
    R(A1) = 0x4;
    guest_call(c, 0x80053fc0, 0x8001b52c);
    guest_branch(c, true);
    goto L_8001B5AC;
L_8001B534:;
    set_reg(c, V0, R(A1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8001B568;
    load_word_hi(c, V0, 0x800ce9d4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S1) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8001B568;
L_8001B558:;
    R(A0) = R(S0);
    guest_call(c, 0x800540f4, 0x8001b560);
    guest_branch(c, true);
    goto L_8001B5AC;
L_8001B568:;
    load_word(c, V1, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8001B58C;
    }
L_8001B57C:;
    R(A1) = 0x5;
    guest_call(c, 0x80053f38, 0x8001b584);
    guest_branch(c, true);
    goto L_8001B5AC;
L_8001B58C:;
    set_reg(c, V0, (u32)-9);
L_8001B590:;
    set_reg(c, V0, R(V1) & R(V0));
    set_reg(c, V0, R(V0) | 0x4);
    store_word(c, R(S0) + 0x2cc, R(V0));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    R(A2) = R(S2);
    guest_call(c, 0x8001affc, 0x8001b5ac);
L_8001B5AC:;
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

bool nc_psx2_8001B5D4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x20, R(S4));
    set_reg(c, S4, R(A2));
    store_word(c, R(SP) + 0x24, R(S5));
    set_reg(c, S5, R(A3));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    store_word(c, R(SP) + 0x10, R(S0));
    set_address(c, S0, 0x800d7c72);
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    load_signed_half(c, A0, R(S0));
    load_byte(c, S1, R(SP) + 0x40);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8001b624);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    load_signed_half(c, A0, R(S0));
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8001b638);
    load_byte(c, V1, R(S2) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V1) | 0x8);
    {
        const bool taken = R(S1) != 0;
        MEM_W8(R(S2) + 0x4d, (u8)R(V0));
        if (guest_branch(c, taken))
            goto L_8001B654;
    }
    R(V0) = R(V0) & 0xef;
    guest_branch(c, true);
    goto L_8001B658;
L_8001B654:;
    set_reg(c, V0, R(V1) | 0x18);
L_8001B658:;
    store_byte(c, R(S2) + 0x4d, R(V0));
    set_reg(c, A0, 0);
    set_reg(c, A1, 0x13);
    set_reg(c, A2, R(S4));
    load_word(c, V0, R(S3) + 0x2c8);
    load_byte(c, A3, R(S3) + 0x389);
    set_reg(c, V0, R(V0) | 0x2);
    store_word(c, R(S3) + 0x2c8, R(V0));
    set_reg(c, AT, guest_hi(0x8008eea8));
    set_reg(c, AT, R(AT) + R(S5));
    load_byte(c, V0, R(AT) + lo(0x8008eea8));
    set_reg(c, A3, R(A3) << 16);
    R(A3) = R(V0) | R(A3);
    guest_call(c, 0x80058b9c, 0x8001b690);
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

bool nc_psx2_8001B6B8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x14, R(S1));
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x8001bbd8, 0x8001b6d8);
    set_reg(c, V0, R(V0) << 16);
    {
        const bool taken = R(V0) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_8001B944;
    }
    set_reg(c, S1, 0);
    set_address(c, S0, 0x800ceaa0);
L_8001B6F0:;
    load_word(c, A0, R(S0));
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_8001B768;
    }
    load_byte(c, V1, R(A0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x02200000;
        if (guest_branch(c, taken))
            goto L_8001B768;
    }
    load_word(c, V1, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfbff0000;
        if (guest_branch(c, taken))
            goto L_8001B73C;
    }
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V0, R(V1) & R(V0));
    MEM_W32(R(A0) + 0x2c8, R(V0));
    guest_call(c, 0x80053894, 0x8001b734);
    R(S1) = R(S1) + 0x1;
    guest_branch(c, true);
    goto L_8001B76C;
L_8001B73C:;
    load_word(c, A0, R(A0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x1000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) & 0x20;
        if (guest_branch(c, taken))
            goto L_8001B760;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & 0x200;
        if (guest_branch(c, taken))
            goto L_8001B768;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B768;
L_8001B760:;
    R(S3) = 0x1;
    guest_branch(c, true);
    goto L_8001B778;
L_8001B768:;
    set_reg(c, S1, R(S1) + 0x1);
L_8001B76C:;
    set_reg(c, V0, (s32)R(S1) < 40);
    {
        const bool taken = R(V0) != 0;
        R(S0) = R(S0) + 0x4;
        if (guest_branch(c, taken))
            goto L_8001B6F0;
    }
L_8001B778:;
    {
        const bool taken = R(S3) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001B864;
    }
    set_address(c, S1, 0x800d4ca4);
    load_signed_half(c, V1, R(S1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < 4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001B864;
    }
    set_reg(c, V0, guest_hi(0x800d4c98));
    load_signed_half(c, V0, 0x800d4c98);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001B864;
    }
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(S1) + R(V0));
    load_word(c, S0, R(V0) + 0x30);
    guest_nop(c);
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001B864;
    }
    load_word(c, V0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001B860;
    load_byte(c, V0, R(V0) + 0x3d);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 2;
        if (guest_branch(c, taken))
            goto L_8001B860;
    }
    set_reg(c, V0, R(S1) + R(V0));
    load_word(c, A1, R(V0) - 0x6208);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001B864;
    }
    load_word_hi(c, A0, 0x800ce9c4);
    guest_call(c, 0x8004ce18, 0x8001b818);
    set_reg(c, V0, (s32)R(V0) < 401);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001B864;
    }
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001b834);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    set_reg(c, A2, 0);
    R(S0) = R(V0);
    guest_call(c, 0x8002d580, 0x8001b848);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001b850);
    load_half(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S1), R(V0));
L_8001B860:;
    set_reg(c, V0, 0x1);
L_8001B864:;
    store_half_at(c, 0x800d4ca2, R(V0));
    load_byte(c, V0, R(S2) + 0x38a);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B8C0;
    load_byte(c, V0, R(S2) + 0x39b);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B8C0;
    set_reg(c, V0, guest_hi(0x800d4c98));
    load_half(c, V0, 0x800d4c98);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half_at(c, 0x800d4c98, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < 4);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001B8C0;
    store_half_at(c, 0x800d4c98, 0);
L_8001B8C0:;
    set_reg(c, V1, guest_hi(0x800d4c98));
    load_signed_half(c, V1, 0x800d4c98);
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = (s32)R(V1) < 2;
        if (guest_branch(c, taken))
            goto L_8001B910;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8001B8EC;
    {
        const bool taken = R(V1) == 0;
        R(A0) = R(S2);
        if (guest_branch(c, taken))
            goto L_8001B908;
    }
    guest_branch(c, true);
    goto L_8001B934;
L_8001B8EC:;
    set_reg(c, V0, 0x2);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_8001B91C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(A0) = R(S2);
        if (guest_branch(c, taken))
            goto L_8001B928;
    }
    guest_branch(c, true);
    goto L_8001B934;
L_8001B908:;
    R(A1) = 0x5;
    guest_branch(c, true);
    goto L_8001B92C;
L_8001B910:;
    set_reg(c, A0, R(S2));
    R(A1) = 0x6;
    guest_branch(c, true);
    goto L_8001B92C;
L_8001B91C:;
    set_reg(c, A0, R(S2));
    R(A1) = 0x7;
    guest_branch(c, true);
    goto L_8001B92C;
L_8001B928:;
    set_reg(c, A1, 0x8);
L_8001B92C:;
    guest_call(c, 0x80053f38, 0x8001b934);
L_8001B934:;
    R(A0) = R(S2);
    guest_call(c, 0x8001bc2c, 0x8001b93c);
    guest_branch(c, true);
    goto L_8001BBB8;
L_8001B944:;
    load_byte(c, V0, R(S2) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0xd);
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001BBB8;
    }
    set_reg(c, V1, guest_hi(0x800d4c98));
    load_signed_half(c, V1, 0x800d4c98);
    store_half_at(c, 0x800d4c9a, 0);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = (s32)R(V1) < 2;
        if (guest_branch(c, taken))
            goto L_8001B9BC;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8001B98C;
    if (guest_branch(c, R(V1) == 0))
        goto L_8001B9A0;
    guest_branch(c, true);
    goto L_8001B9D8;
L_8001B98C:;
    set_reg(c, V0, 0x2);
    {
        const bool taken = R(V1) == R(V0);
        R(A0) = R(S2);
        if (guest_branch(c, taken))
            goto L_8001B9B0;
    }
    guest_branch(c, true);
    goto L_8001B9D8;
L_8001B9A0:;
    R(A0) = R(S2);
    guest_call(c, 0x8001c078, 0x8001b9a8);
    guest_branch(c, true);
    goto L_8001B9D0;
L_8001B9B0:;
    set_reg(c, A1, 0x2);
    R(A2) = 0x10;
    guest_branch(c, true);
    goto L_8001B9C8;
L_8001B9BC:;
    set_reg(c, A0, R(S2));
    set_reg(c, A1, 0x1);
    set_reg(c, A2, 0x11);
L_8001B9C8:;
    guest_call(c, 0x8001bd08, 0x8001b9d0);
L_8001B9D0:;
    store_half_at(c, 0x800d4c9e, R(V0));
L_8001B9D8:;
    set_reg(c, V0, guest_hi(0x800d4c9e));
    load_signed_half(c, V0, 0x800d4c9e);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001BA38;
    }
    set_reg(c, V1, guest_hi(0x800d4c98));
    load_signed_half(c, V1, 0x800d4c98);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = (s32)R(V1) < 2;
        if (guest_branch(c, taken))
            goto L_8001BA2C;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8001BA18;
    {
        const bool taken = R(V1) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001BA30;
    }
    guest_branch(c, true);
    goto L_8001BA38;
L_8001BA18:;
    set_reg(c, V0, 0x2);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001BA30;
    }
    guest_branch(c, true);
    goto L_8001BA38;
L_8001BA2C:;
    set_reg(c, V0, 0x2);
L_8001BA30:;
    store_half_at(c, 0x800d4c98, R(V0));
L_8001BA38:;
    load_byte(c, V0, R(GP) + 0x108);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    load_byte(c, V1, R(V0) + 0x4d);
    load_byte(c, V0, R(GP) + 0x109);
    set_reg(c, V1, R(V1) & 0x8);
    set_reg(c, V1, 0 < R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    load_word(c, V0, R(V0) + 0x4c);
    set_reg(c, V1, 0 - R(V1));
    load_byte(c, V0, R(V0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    {
        const bool taken = R(V0) == 0;
        R(S0) = R(V1) & 0xf;
        if (guest_branch(c, taken))
            goto L_8001BA88;
    }
    set_reg(c, S0, R(S0) + 0xf);
L_8001BA88:;
    load_byte(c, V0, R(GP) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001BAB8;
    set_reg(c, S0, R(S0) + 0xf);
L_8001BAB8:;
    load_byte(c, V0, R(GP) + 0x10b);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001BAE8;
    set_reg(c, S0, R(S0) + 0xf);
L_8001BAE8:;
    load_byte(c, V0, R(GP) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001BB18;
    set_reg(c, S0, R(S0) + 0xf);
L_8001BB18:;
    set_address(c, S1, 0x800d4ca0);
    load_signed_half(c, V1, R(S1));
    load_word_hi(c, V0, 0x800d7c08);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8001BB40;
    set_reg(c, V0, 0 - R(V0));
L_8001BB40:;
    set_reg(c, V0, (s32)R(V0) < 5);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001BB90;
    if (guest_branch(c, R(S0) == 0))
        goto L_8001BB90;
    guest_call(c, 0x8002b5fc, 0x8001bb5c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8001BB6C;
    nc_break(c, 0x8001bb68, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8001BB6C:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8001BB84;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8001BB84;
    nc_break(c, 0x8001bb80, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8001BB84:;
    set_reg(c, V1, c->hi);
    guest_nop(c);
    store_half(c, R(S1), R(V1));
L_8001BB90:;
    set_address(c, V0, 0x800d7c08);
    set_reg(c, V1, guest_hi(0x800d4ca0));
    load_signed_half(c, V1, 0x800d4ca0);
    load_word(c, A0, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 2));
    set_reg(c, A0, R(A0) + R(V1));
    store_word(c, R(V0), R(A0));
L_8001BBB8:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8001BC2C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_address(c, A1, 0x800d4c9a);
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x18, R(S0));
    load_signed_half(c, A0, R(A1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(A0) < 40);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(A0);
        if (guest_branch(c, taken))
            goto L_8001BCE4;
    }
    set_reg(c, V0, R(V1) & 0x7);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001BCC8;
    {
        const bool taken = (s32)R(A0) >= 0;
        R(V0) = R(A0);
        if (guest_branch(c, taken))
            goto L_8001BC6C;
    }
    set_reg(c, V0, R(A0) + 0x7);
L_8001BC6C:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 3));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(A1) + R(V0));
    load_word(c, S0, R(V0) + 0x26);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_8001BCC8;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001BCC8;
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001bcac);
    set_reg(c, A0, R(S0));
    set_reg(c, S0, R(V0));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001bcc0);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001bcc8);
L_8001BCC8:;
    set_address(c, V1, 0x800d4c9a);
    load_half(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    MEM_W16(R(V1), (u16)R(V0));
    guest_branch(c, true);
    goto L_8001BCF4;
L_8001BCE4:;
    set_reg(c, V0, 0x28);
    {
        const bool taken = R(A0) != R(V0);
        R(V0) = R(V1) + 0x1;
        if (guest_branch(c, taken))
            goto L_8001BCF4;
    }
    store_half(c, R(A1), R(V0));
L_8001BCF4:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8001C078(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, guest_hi(0x800d4c9e));
    load_signed_half(c, V0, 0x800d4c9e);
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x1c, R(RA));
        if (guest_branch(c, taken))
            goto L_8001C0BC;
    }
    load_byte(c, V0, R(S0) + 0x38a);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C0BC;
    load_byte(c, V0, R(S0) + 0x39b);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8001C0C0;
    }
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8001C188;
L_8001C0BC:;
    set_reg(c, A0, R(S0));
L_8001C0C0:;
    R(A1) = 0x10;
    guest_call(c, 0x80053f38, 0x8001c0c8);
    set_reg(c, A0, R(S0));
    load_byte(c, V0, R(GP) + 0x108);
    set_reg(c, A2, 0x838e);
    store_word(c, R(SP) + 0x10, 0);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, A1, R(V0) + 0x4c);
    R(A3) = 0;
    guest_call(c, 0x8001b5d4, 0x8001c0ec);
    set_reg(c, A0, R(S0));
    load_byte(c, V0, R(GP) + 0x109);
    set_reg(c, A2, 0xcb60);
    store_word(c, R(SP) + 0x10, 0);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, A1, R(V0) + 0x4c);
    R(A3) = 0x1;
    guest_call(c, 0x8001b5d4, 0x8001c110);
    set_reg(c, A0, R(S0));
    load_byte(c, V0, R(GP) + 0x10a);
    set_reg(c, A2, 0xf27d);
    store_word(c, R(SP) + 0x10, 0);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, A1, R(V0) + 0x4c);
    R(A3) = 0x2;
    guest_call(c, 0x8001b5d4, 0x8001c134);
    set_reg(c, A0, R(S0));
    set_reg(c, A2, 0x00010000);
    load_byte(c, V0, R(GP) + 0x10b);
    set_reg(c, A2, R(A2) | 0xccc);
    store_word(c, R(SP) + 0x10, 0);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, A1, R(V0) + 0x4c);
    R(A3) = 0x3;
    guest_call(c, 0x8001b5d4, 0x8001c15c);
    set_reg(c, A0, R(S0));
    set_reg(c, A2, 0x00010000);
    load_byte(c, V0, R(GP) + 0x10c);
    set_reg(c, A2, R(A2) | 0x505b);
    store_word(c, R(SP) + 0x10, 0);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A0));
    load_word(c, A1, R(V0) + 0x4c);
    R(A3) = 0x4;
    guest_call(c, 0x8001b5d4, 0x8001c184);
    set_reg(c, V0, 0);
L_8001C188:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8001C2D0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x30, R(S4));
    set_reg(c, S4, R(A0));
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, 0);
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, S1, 0);
    store_word(c, R(SP) + 0x20, R(S0));
    set_address(c, S0, 0x800ceaa0);
    store_word(c, R(SP) + 0x3c, R(RA));
    store_word(c, R(SP) + 0x38, R(S6));
    store_word(c, R(SP) + 0x34, R(S5));
    store_word(c, R(SP) + 0x2c, R(S3));
L_8001C308:;
    load_word(c, A0, R(S0));
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_8001C370;
    }
    load_byte(c, V1, R(A0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x02000000;
        if (guest_branch(c, taken))
            goto L_8001C370;
    }
    load_word(c, V1, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xfbff0000;
        if (guest_branch(c, taken))
            goto L_8001C360;
    }
    load_word(c, A0, R(A0) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x20);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) & 0x200;
        if (guest_branch(c, taken))
            goto L_8001C370;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C370;
    R(S2) = 0x1;
    guest_branch(c, true);
    goto L_8001C380;
L_8001C360:;
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V0, R(V1) & R(V0));
    MEM_W32(R(A0) + 0x2c8, R(V0));
    guest_call(c, 0x80053894, 0x8001c370);
L_8001C370:;
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < 40);
    {
        const bool taken = R(V0) != 0;
        R(S0) = R(S0) + 0x4;
        if (guest_branch(c, taken))
            goto L_8001C308;
    }
L_8001C380:;
    load_word_hi(c, S5, 0x800d4cac);
    load_word_hi(c, V0, 0x800d4cdc);
    if (guest_branch(c, R(S2) != 0))
        goto L_8001C440;
    load_half(c, V1, R(V0) + 0x56);
    set_reg(c, V0, 0x4);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = (s32)R(V1) < 5;
        if (guest_branch(c, taken))
            goto L_8001C3E4;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8001C3C0;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8001C3D4;
    guest_branch(c, true);
    goto L_8001C440;
L_8001C3C0:;
    set_reg(c, V0, 0x6);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8001C3F4;
    guest_branch(c, true);
    goto L_8001C440;
L_8001C3D4:;
    load_word_hi(c, S1, 0x800d4cd0);
    guest_branch(c, true);
    goto L_8001C3FC;
L_8001C3E4:;
    load_word_hi(c, S1, 0x800d4cd4);
    guest_branch(c, true);
    goto L_8001C3FC;
L_8001C3F4:;
    load_word_hi(c, S1, 0x800d4cd8);
L_8001C3FC:;
    guest_nop(c);
    load_word(c, V0, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C440;
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001c424);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001c438);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001c440);
L_8001C440:;
    load_half(c, V1, R(S5) + 0x56);
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = (s32)R(V1) < 2;
        if (guest_branch(c, taken))
            goto L_8001C484;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8001C468;
    if (guest_branch(c, R(V1) == 0))
        goto L_8001C820;
    guest_branch(c, true);
    goto L_8001C648;
L_8001C468:;
    set_reg(c, V0, 0x2);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_8001C504;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_8001C584;
    guest_branch(c, true);
    goto L_8001C648;
L_8001C484:;
    load_word_hi(c, S3, 0x800d4cb0);
    guest_nop(c);
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C4F4;
    R(A0) = R(S4);
    guest_call(c, 0x80039964, 0x8001c4ac);
    R(A0) = R(S4);
    guest_call(c, 0x800540f4, 0x8001c4b4);
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C4F4;
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001c4d8);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(S3));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001c4ec);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001c4f4);
L_8001C4F4:;
    load_word_hi(c, S3, 0x800d4cb4);
    guest_branch(c, true);
    goto L_8001C5FC;
L_8001C504:;
    load_word_hi(c, S3, 0x800d4cb8);
    guest_nop(c);
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C574;
    R(A0) = R(S4);
    guest_call(c, 0x80039964, 0x8001c52c);
    R(A0) = R(S4);
    guest_call(c, 0x800540f4, 0x8001c534);
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C574;
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001c558);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(S3));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001c56c);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001c574);
L_8001C574:;
    load_word_hi(c, S3, 0x800d4cbc);
    guest_branch(c, true);
    goto L_8001C5FC;
L_8001C584:;
    load_word_hi(c, S3, 0x800d4cc0);
    guest_nop(c);
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C5F4;
    R(A0) = R(S4);
    guest_call(c, 0x80039964, 0x8001c5ac);
    R(A0) = R(S4);
    guest_call(c, 0x800540f4, 0x8001c5b4);
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C5F4;
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001c5d8);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(S3));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001c5ec);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001c5f4);
L_8001C5F4:;
    load_word_hi(c, S3, 0x800d4cc4);
L_8001C5FC:;
    guest_nop(c);
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C820;
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001c624);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(S3));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001c638);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001c640);
    guest_branch(c, true);
    goto L_8001C820;
L_8001C648:;
    load_word_hi(c, S3, 0x800d4cc8);
    guest_nop(c);
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C694;
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001c678);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(S3));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001c68c);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001c694);
L_8001C694:;
    load_word_hi(c, S3, 0x800d4ccc);
    guest_nop(c);
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C9E8;
    R(A0) = R(S4);
    guest_call(c, 0x80039964, 0x8001c6bc);
    R(A0) = R(S4);
    guest_call(c, 0x800540f4, 0x8001c6c4);
    set_reg(c, A0, R(S4));
    load_word(c, S1, R(S4) + 0x74);
    set_reg(c, A2, 0xa);
    load_word(c, S2, R(S1) + 0x3c);
    set_reg(c, A3, 0x1);
    R(A1) = R(S2);
    guest_call(c, 0x80051c40, 0x8001c6e0);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S4));
    set_reg(c, A3, R(S2));
    load_word_hi(c, A2, 0x800ce9c4);
    set_reg(c, S0, 0x1);
    store_word(c, R(SP) + 0x10, R(V0));
    store_word(c, R(SP) + 0x14, 0);
    MEM_W32(R(SP) + 0x18, R(S0));
    guest_call(c, 0x8004e2a0, 0x8001c708);
    set_reg(c, A0, R(S4));
    load_word(c, S1, R(S4) + 0x78);
    set_reg(c, A2, 0xb);
    load_word(c, S2, R(S1) + 0x3c);
    set_reg(c, A3, 0x1);
    R(A1) = R(S2);
    guest_call(c, 0x80051c40, 0x8001c724);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S4));
    load_word_hi(c, A2, 0x800ce9c4);
    set_reg(c, A3, R(S2));
    store_word(c, R(SP) + 0x10, R(V0));
    store_word(c, R(SP) + 0x14, 0);
    MEM_W32(R(SP) + 0x18, R(S0));
    guest_call(c, 0x8004e2a0, 0x8001c748);
    set_reg(c, A0, R(S4));
    load_word(c, S1, R(S4) + 0x64);
    set_reg(c, A2, 0x6);
    load_word(c, S2, R(S1) + 0x3c);
    set_reg(c, A3, 0x1);
    R(A1) = R(S2);
    guest_call(c, 0x80051c40, 0x8001c764);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S4));
    load_word_hi(c, A2, 0x800ce9c4);
    set_reg(c, A3, R(S2));
    store_word(c, R(SP) + 0x10, R(V0));
    store_word(c, R(SP) + 0x14, 0);
    MEM_W32(R(SP) + 0x18, R(S0));
    guest_call(c, 0x8004e2a0, 0x8001c788);
    set_reg(c, A0, R(S4));
    load_word(c, S1, R(S4) + 0x68);
    set_reg(c, A2, 0x7);
    load_word(c, S2, R(S1) + 0x3c);
    set_reg(c, A3, 0x1);
    R(A1) = R(S2);
    guest_call(c, 0x80051c40, 0x8001c7a4);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S4));
    load_word_hi(c, A2, 0x800ce9c4);
    set_reg(c, A3, R(S2));
    store_word(c, R(SP) + 0x10, R(V0));
    store_word(c, R(SP) + 0x14, 0);
    MEM_W32(R(SP) + 0x18, R(S0));
    guest_call(c, 0x8004e2a0, 0x8001c7c8);
    load_word_hi(c, V0, 0x8008ef10);
    store_word_at(c, 0x800cc03c, R(V0));
    load_word(c, V0, R(S3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001C9E8;
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001c7fc);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(S3));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001c810);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001c818);
    guest_branch(c, true);
    goto L_8001C9E8;
L_8001C820:;
    set_reg(c, S0, guest_hi(0x800d4c98));
    load_signed_half(c, S0, 0x800d4c98);
    guest_nop(c);
    {
        const bool taken = R(S0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001C844;
    }
    {
        const bool taken = R(S0) == R(V0);
        R(A0) = R(S4);
        if (guest_branch(c, taken))
            goto L_8001C8D0;
    }
    guest_branch(c, true);
    goto L_8001C95C;
L_8001C844:;
    set_reg(c, A0, R(S4));
    R(A1) = (u32)-1;
    guest_call(c, 0x8001c19c, 0x8001c850);
    {
        const bool taken = R(S2) != 0;
        R(S6) = R(V0);
        if (guest_branch(c, taken))
            goto L_8001C878;
    }
    load_half(c, V1, R(S5) + 0x56);
    guest_nop(c);
    {
        const bool taken = R(V1) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001C878;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(A0) = R(S4);
        if (guest_branch(c, taken))
            goto L_8001C88C;
    }
    guest_branch(c, true);
    goto L_8001C89C;
L_8001C878:;
    set_reg(c, A0, R(S4));
    R(A1) = 0x5;
    guest_call(c, 0x80053f38, 0x8001c884);
    guest_branch(c, true);
    goto L_8001C8A4;
L_8001C88C:;
    R(A1) = 0x7;
    guest_call(c, 0x80053f38, 0x8001c894);
    guest_branch(c, true);
    goto L_8001C8A4;
L_8001C89C:;
    R(A1) = 0x3;
    guest_call(c, 0x80053fc0, 0x8001c8a4);
L_8001C8A4:;
    set_address(c, V1, 0x800d4c9a);
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) > 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001C95C;
    }
    store_half(c, R(V1), 0);
    store_half_at(c, 0x800d4c98, R(V0));
    guest_branch(c, true);
    goto L_8001C95C;
L_8001C8D0:;
    R(A1) = 0x1;
    guest_call(c, 0x8001c19c, 0x8001c8d8);
    {
        const bool taken = R(S2) == 0;
        R(S6) = R(V0);
        if (guest_branch(c, taken))
            goto L_8001C8EC;
    }
    set_reg(c, A0, R(S4));
    R(A1) = 0x6;
    guest_call(c, 0x80053f38, 0x8001c8ec);
L_8001C8EC:;
    load_half(c, V0, R(S5) + 0x56);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S4);
        if (guest_branch(c, taken))
            goto L_8001C90C;
    }
    if (guest_branch(c, R(V0) == R(S0)))
        goto L_8001C91C;
    guest_branch(c, true);
    goto L_8001C92C;
L_8001C90C:;
    R(A1) = 0x6;
    guest_call(c, 0x80053f38, 0x8001c914);
    guest_branch(c, true);
    goto L_8001C934;
L_8001C91C:;
    R(A1) = 0x8;
    guest_call(c, 0x80053f38, 0x8001c924);
    guest_branch(c, true);
    goto L_8001C934;
L_8001C92C:;
    R(A1) = 0x4;
    guest_call(c, 0x80053fc0, 0x8001c934);
L_8001C934:;
    set_address(c, V1, 0x800d4c9a);
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 8);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x7;
        if (guest_branch(c, taken))
            goto L_8001C95C;
    }
    store_half(c, R(V1), R(V0));
    store_half_at(c, 0x800d4c98, 0);
L_8001C95C:;
    load_word(c, V0, R(S4) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x48);
    guest_nop(c);
    set_reg(c, V1, R(S6) - R(V0));
    set_reg(c, V1, R(V1) & 0xffff);
    set_reg(c, V0, (s32)R(V1) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x00010000;
        if (guest_branch(c, taken))
            goto L_8001C98C;
    }
    set_reg(c, V0, (s32)R(V1) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_8001C990;
    }
L_8001C98C:;
    set_reg(c, V1, R(V1) + R(V0));
L_8001C990:;
    load_word(c, A0, R(S4) + 0x20);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0x48);
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(A0) + 0x48, R(V0));
    load_word_hi(c, V1, 0x800ce9c4);
    guest_nop(c);
    load_byte(c, A0, R(V1) + 0x39b);
    set_reg(c, V0, 0xd);
    if (guest_branch(c, R(A0) != R(V0)))
        goto L_8001C9E8;
    load_byte(c, V0, R(V1) + 0x39c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(A0)))
        goto L_8001C9E8;
    R(A0) = R(S4);
    guest_call(c, 0x80039964, 0x8001c9dc);
    set_reg(c, A0, R(S4));
    R(A1) = 0xd;
    guest_call(c, 0x80053f38, 0x8001c9e8);
L_8001C9E8:;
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

bool nc_psx2_8001CA14(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0xc0);
    store_word(c, R(SP) + 0xb4, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0xb8, R(RA));
    store_word(c, R(SP) + 0xb0, R(S2));
    store_word(c, R(SP) + 0xac, R(S1));
    store_word(c, R(SP) + 0xa8, R(S0));
    set_address(c, A1, 0x8008eec0);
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
    set_reg(c, A3, R(SP) + 0x18);
    set_address(c, A2, 0x80018230);
    set_reg(c, V0, R(A3) | R(A2));
    set_reg(c, V0, R(V0) & 0x3);
    {
        const bool taken = R(V0) == 0;
        R(T0) = R(A2) + 0x90;
        if (guest_branch(c, taken))
            goto L_8001CAC8;
    }
L_8001CA74:;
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
    {
        const bool taken = R(A2) != R(T0);
        R(A3) = R(A3) + 0x10;
        if (guest_branch(c, taken))
            goto L_8001CA74;
    }
    R(S2) = 0;
    guest_branch(c, true);
    goto L_8001CAF8;
L_8001CAC8:;
    load_word(c, V0, R(A2));
    load_word(c, V1, R(A2) + 0x4);
    load_word(c, A0, R(A2) + 0x8);
    load_word(c, A1, R(A2) + 0xc);
    store_word(c, R(A3), R(V0));
    store_word(c, R(A3) + 0x4, R(V1));
    store_word(c, R(A3) + 0x8, R(A0));
    store_word(c, R(A3) + 0xc, R(A1));
    set_reg(c, A2, R(A2) + 0x10);
    {
        const bool taken = R(A2) != R(T0);
        R(A3) = R(A3) + 0x10;
        if (guest_branch(c, taken))
            goto L_8001CAC8;
    }
    set_reg(c, S2, 0);
L_8001CAF8:;
    set_reg(c, S1, 0);
    set_address(c, S0, 0x800d4cc0);
L_8001CB04:;
    load_word(c, A0, R(S0));
    guest_call(c, 0x80056f94, 0x8001cb10);
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001CB30;
    set_reg(c, S2, R(S2) + 0x1);
L_8001CB30:;
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < 4);
    {
        const bool taken = R(V0) != 0;
        R(S0) = R(S0) + 0x4;
        if (guest_branch(c, taken))
            goto L_8001CB04;
    }
    if (guest_branch(c, R(S2) != 0))
        goto L_8001CBA4;
    set_reg(c, V0, guest_hi(0x800cc062));
    load_half(c, V0, 0x800cc062);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(A1) = 0x2fff;
        if (guest_branch(c, taken))
            goto L_8001CBA4;
    }
    load_word_hi(c, V1, 0x800d4cc0);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x4);
    store_word(c, R(V1) + 0x2c, R(V0));
    load_word_hi(c, V1, 0x800d4cc4);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x2c);
    set_reg(c, A2, 0x2);
    set_reg(c, V0, R(V0) | 0x4);
    store_word(c, R(V1) + 0x2c, R(V0));
    set_reg(c, A0, guest_hi(0x800d7c74));
    load_signed_half(c, A0, 0x800d7c74);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8001cba4);
L_8001CBA4:;
    set_reg(c, V0, guest_hi(0x800d779c));
    load_half(c, V0, 0x800d779c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x50);
    {
        const bool taken = R(V0) != 0;
        R(S1) = 0;
        if (guest_branch(c, taken))
            goto L_8001CF4C;
    }
    set_reg(c, T0, 0x04000000);
    set_reg(c, A2, 0xfbff0000);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, A3, (u32)-3073);
    set_reg(c, A1, 0x08000000);
    set_reg(c, A1, R(A1) | 0x4);
    set_address(c, A0, 0x800d4cac);
L_8001CBDC:;
    load_word(c, V1, R(A0));
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_8001CC54;
    load_word(c, V0, R(V1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(T0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8001CC54;
    load_half(c, V0, R(V1) + 0x26);
    guest_nop(c);
    store_half(c, R(V1) + 0x1a, R(V0));
    load_word(c, V1, R(A0));
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(A2));
    store_word(c, R(V1) + 0x30, R(V0));
    load_word(c, V1, R(A0));
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(A3));
    store_word(c, R(V1) + 0x2c, R(V0));
    load_word(c, V1, R(A0));
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(A1));
    store_word(c, R(V1) + 0x2c, R(V0));
L_8001CC54:;
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < 5);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x4;
        if (guest_branch(c, taken))
            goto L_8001CBDC;
    }
    set_address(c, S1, 0x800d4ca4);
    load_signed_half(c, V0, R(S1));
    set_reg(c, S0, 0x6);
    {
        const bool taken = R(V0) != R(S0);
        R(V0) = 0xf;
        if (guest_branch(c, taken))
            goto L_8001CD44;
    }
    load_byte(c, V1, R(S3) + 0x39b);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(A0) = R(S3);
        if (guest_branch(c, taken))
            goto L_8001CF4C;
    }
    set_reg(c, A1, 0xf);
    R(A2) = 0x00080000;
    guest_call(c, 0x8004d0cc, 0x8001cc98);
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8001cca8);
    set_reg(c, S0, R(V0));
    set_reg(c, A1, 0x1);
    load_word_hi(c, A0, 0x800d4cf4);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001ccc0);
    set_reg(c, A1, 0x1);
    load_word_hi(c, A0, 0x800d4cf8);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001ccd4);
    set_reg(c, A1, 0x1);
    load_word_hi(c, A0, 0x800d4cfc);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001cce8);
    set_reg(c, A1, 0x1);
    load_word_hi(c, A0, 0x800d4d00);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001ccfc);
    set_reg(c, A1, 0x1);
    load_word_hi(c, A0, 0x800d4d04);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001cd10);
    set_reg(c, A1, 0x1);
    load_word_hi(c, A0, 0x800d4d08);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001cd24);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001cd2c);
    load_word_hi(c, V0, 0x8008ef10);
    store_word_at(c, 0x800cc03c, R(V0));
    guest_branch(c, true);
    goto L_8001CF4C;
L_8001CD44:;
    load_signed_half(c, V0, R(S1) - 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001CDD8;
    set_reg(c, V1, guest_hi(0x800d4ca2));
    load_signed_half(c, V1, 0x800d4ca2);
    set_reg(c, A0, guest_hi(0x800d4c9a));
    load_signed_half(c, A0, 0x800d4c9a);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, R(SP) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    load_signed_half(c, A1, R(V1) + 0x18);
    R(A0) = R(S3);
    guest_call(c, 0x80053f38, 0x8001cd90);
    store_half(c, R(S1) - 0xc, R(V0));
    set_reg(c, V0, R(V0) << 16);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001CF4C;
    set_reg(c, V0, guest_hi(0x800d4c9a));
    load_half(c, V0, 0x800d4c9a);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half_at(c, 0x800d4c9a, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    if (guest_branch(c, R(V0) != R(S0)))
        goto L_8001CF4C;
    store_half_at(c, 0x800d4c9a, 0);
    guest_branch(c, true);
    goto L_8001CF4C;
L_8001CDD8:;
    set_reg(c, S0, R(SP) + 0x10);
    set_reg(c, V0, guest_hi(0x800d4ca2));
    load_signed_half(c, V0, 0x800d4ca2);
    set_reg(c, A0, guest_hi(0x800d4c9a));
    load_signed_half(c, A0, 0x800d4c9a);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(S0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    load_signed_half(c, A1, R(V1) + 0xa);
    R(A0) = R(S3);
    guest_call(c, 0x80053f38, 0x8001ce18);
    set_reg(c, V0, R(V0) ^ 0x1);
    store_half(c, R(S1) - 0xc, R(V0));
    set_reg(c, V0, R(V0) << 16);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001CF4C;
    set_reg(c, A1, guest_hi(0x800d4ca2));
    load_signed_half(c, A1, 0x800d4ca2);
    set_reg(c, A0, guest_hi(0x800d4c9a));
    load_signed_half(c, A0, 0x800d4c9a);
    set_reg(c, V1, R(A1) << 3);
    set_reg(c, V1, R(V1) + R(A1));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(S0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    load_half(c, V0, R(V1) + 0xc);
    load_signed_half(c, V1, R(S1));
    store_half_at(c, 0x800d4c9c, R(V0));
    {
        const bool taken = R(V1) == R(A1);
        R(S2) = 0x3;
        if (guest_branch(c, taken))
            goto L_8001CF4C;
    }
    if (guest_branch(c, R(A1) == R(S2)))
        goto L_8001CF4C;
    R(A0) = R(S3);
    guest_call(c, 0x80039964, 0x8001ce84);
    set_reg(c, V0, guest_hi(0x800d4ca2));
    load_signed_half(c, V0, 0x800d4ca2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_signed_half(c, A1, R(V0));
    R(A0) = R(S3);
    guest_call(c, 0x80053f38, 0x8001cea4);
    load_word_hi(c, A0, 0x8008f050);
    store_half_at(c, 0x800d4c9a, 0);
    load_half(c, V1, R(S1));
    set_reg(c, V0, 0x1);
    store_half(c, R(S1) - 0xc, R(V0));
    store_half_at(c, 0x800d4ca2, R(V1));
    guest_call(c, 0x80073dac, 0x8001ced0);
    set_reg(c, S0, R(V0));
    set_reg(c, V1, guest_hi(0x800d4ca2));
    load_signed_half(c, V1, 0x800d4ca2);
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8001CF08;
    }
    load_word_hi(c, A0, 0x800d4ce8);
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001cefc);
    set_reg(c, V1, guest_hi(0x800d4ca2));
    load_signed_half(c, V1, 0x800d4ca2);
    set_reg(c, V0, 0x2);
L_8001CF08:;
    {
        const bool taken = R(V1) != R(V0);
        R(A1) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001CF20;
    }
    load_word_hi(c, A0, 0x800d4cec);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001cf20);
L_8001CF20:;
    set_reg(c, V0, guest_hi(0x800d4ca2));
    load_signed_half(c, V0, 0x800d4ca2);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(S2);
        R(A1) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001CF44;
    }
    load_word_hi(c, A0, 0x800d4cf0);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8001cf44);
L_8001CF44:;
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8001cf4c);
L_8001CF4C:;
    load_word(c, RA, R(SP) + 0xb8);
    load_word(c, S3, R(SP) + 0xb4);
    load_word(c, S2, R(SP) + 0xb0);
    load_word(c, S1, R(SP) + 0xac);
    load_word(c, S0, R(SP) + 0xa8);
    set_reg(c, SP, R(SP) + 0xc0);
    guest_return(c);
    return true;
}

bool nc_psx2_8001D054(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word_hi(c, V0, 0x800ce9c4);
    set_reg(c, SP, R(SP) - 0x18);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x10, R(RA));
        if (guest_branch(c, taken))
            goto L_8001D0A4;
    }
    load_word_hi(c, V0, 0x800ce9c4);
    guest_nop(c);
    load_signed_half(c, V1, R(V0) + 0x360);
    set_reg(c, A0, 0x00200000);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(GP) + 0x328);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    set_reg(c, A0, R(A0) | 0x2000);
    set_reg(c, V0, R(V0) & R(A0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001D1B4;
L_8001D0A4:;
    load_word_hi(c, V0, 0x800d4c5c);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001D0FC;
    guest_call(c, 0x8001d040, 0x8001d0c0);
    guest_call(c, 0x8002b5fc, 0x8001d0c8);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(A1) = 0x2fff;
        if (guest_branch(c, taken))
            goto L_8001D0E8;
    }
    set_reg(c, A0, guest_hi(0x800d7c78));
    load_signed_half(c, A0, 0x800d7c78);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8001d0e8);
L_8001D0E8:;
    load_word_hi(c, V0, 0x800d4c5c);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001D118;
L_8001D0FC:;
    set_address(c, V1, 0x800d4c5c);
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    MEM_W32(R(V1), R(V0));
    guest_branch(c, true);
    goto L_8001D1B4;
L_8001D118:;
    load_word_hi(c, V0, 0x800d4c64);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_word_at(c, 0x800d4c64, R(V0));
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001D178;
    guest_call(c, 0x8002b5fc, 0x8001d144);
    set_reg(c, V1, 0x1b4e0000);
    set_reg(c, V1, R(V1) | 0x81b5);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T0, c->hi);
    set_reg(c, V1, (u32)((s32)R(T0) >> 5));
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, A0, R(V1) << 2);
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, V1, R(A0) << 4);
    set_reg(c, V1, R(V1) - R(A0));
    R(V1) = R(V1) << 2;
    guest_branch(c, true);
    goto L_8001D1A8;
L_8001D178:;
    guest_call(c, 0x8002b5fc, 0x8001d180);
    set_reg(c, V1, 0x66660000);
    set_reg(c, V1, R(V1) | 0x6667);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V0) >> 31));
    set_reg(c, T0, c->hi);
    set_reg(c, A0, (u32)((s32)R(T0) >> 2));
    set_reg(c, A0, R(A0) - R(V1));
    set_reg(c, V1, R(A0) << 2);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V1, R(V1) << 1);
L_8001D1A8:;
    set_reg(c, V0, R(V0) - R(V1));
    store_word_at(c, 0x800d4c5c, R(V0));
L_8001D1B4:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8001D1C4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x300);
    {
        const bool taken = R(V0) == 0;
        R(S2) = R(A0);
        if (guest_branch(c, taken))
            goto L_8001D34C;
    }
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, S1, (u32)((s32)R(V0) >> 12));
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, A0, R(AT) + lo(0x800d4e36));
    R(A0) = R(A0) << 1;
    guest_call(c, 0x80035338, 0x8001d20c);
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, A0, R(AT) + lo(0x800d4e36));
    R(S0) = R(V0);
    guest_call(c, 0x80035338, 0x8001d220);
    set_reg(c, S0, R(S0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    set_reg(c, V1, R(S0) << 3);
    set_reg(c, V1, R(V1) + R(S0));
    set_reg(c, V1, R(V1) << 4);
    set_reg(c, V1, R(V1) + R(S0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 14));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, A0, R(AT) + lo(0x800d4e36));
    set_reg(c, A2, c->lo);
    set_reg(c, V0, (u32)((s32)R(A2) >> 14));
    set_reg(c, AT, guest_hi(0x800d4e38));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e38), R(V0));
    R(A0) = R(A0) << 2;
    guest_call(c, 0x80035338, 0x8001d270);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 4);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, A0, R(AT) + lo(0x800d4e36));
    set_reg(c, V1, (u32)((s32)R(V1) >> 13));
    set_reg(c, AT, guest_hi(0x800d4e3a));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e3a), R(V1));
    R(A0) = R(A0) << 1;
    guest_call(c, 0x80035338, 0x8001d2a4);
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, A0, R(AT) + lo(0x800d4e36));
    R(S0) = R(V0);
    guest_call(c, 0x8003531c, 0x8001d2b8);
    set_reg(c, S0, R(S0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    set_reg(c, V1, R(S0) << 3);
    set_reg(c, V1, R(V1) + R(S0));
    set_reg(c, V1, R(V1) << 4);
    set_reg(c, V1, R(V1) + R(S0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 14));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, AT, guest_hi(0x800d4e32));
    set_reg(c, AT, R(AT) + R(S1));
    load_half(c, V0, R(AT) + lo(0x800d4e32));
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x5);
    set_reg(c, AT, guest_hi(0x800d4e32));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e32), R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, A2, c->lo);
    set_reg(c, V1, (u32)((s32)R(A2) >> 14));
    set_reg(c, AT, guest_hi(0x800d4e3c));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e3c), R(V1));
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V0) = 0x1c2;
        if (guest_branch(c, taken))
            goto L_8001D32C;
    }
    set_reg(c, AT, guest_hi(0x800d4e32));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e32), R(V0));
L_8001D32C:;
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    load_half(c, V0, R(AT) + lo(0x800d4e36));
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x80);
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e36), R(V0));
L_8001D34C:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, A1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(A1) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) << 16;
        if (guest_branch(c, taken))
            goto L_8001D4B0;
    }
    set_reg(c, S1, (u32)((s32)R(V0) >> 12));
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V0, R(AT) + lo(0x800d4e36));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8001D458;
    }
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    load_half(c, V0, R(AT) + lo(0x800d4e36));
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e36), R(V0));
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V1, R(AT) + lo(0x800d4e36));
    set_reg(c, V0, 0xa);
    set_reg(c, AT, guest_hi(0x800d4e32));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e32), R(V0));
    if (guest_branch(c, R(V1) != 0))
        goto L_8001D4B0;
    guest_call(c, 0x8002b5fc, 0x8001d3d0);
    set_reg(c, S0, R(V0) & 0xffff);
    set_reg(c, AT, guest_hi(0x800d4e3a));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e3a), 0);
    R(A0) = R(S0);
    guest_call(c, 0x80035338, 0x8001d3e8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 4);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 14));
    set_reg(c, AT, guest_hi(0x800d4e38));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e38), R(V1));
    R(A0) = R(S0);
    guest_call(c, 0x8003531c, 0x8001d418);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 4);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 14));
    set_reg(c, V0, 0x1c2);
    set_reg(c, AT, guest_hi(0x800d4e3c));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e3c), R(V1));
    set_reg(c, AT, guest_hi(0x800d4e32));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e32), R(V0));
    guest_branch(c, true);
    goto L_8001D4B0;
L_8001D458:;
    set_reg(c, AT, guest_hi(0x800d4e32));
    set_reg(c, AT, R(AT) + R(A0));
    load_signed_half(c, V1, R(AT) + lo(0x800d4e32));
    set_reg(c, V0, R(A1) & 0x400);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) - 0x20;
        if (guest_branch(c, taken))
            goto L_8001D474;
    }
    set_reg(c, V0, R(V1) - 0x41);
L_8001D474:;
    set_reg(c, AT, guest_hi(0x800d4e32));
    set_reg(c, AT, R(AT) + R(A0));
    store_half(c, R(AT) + lo(0x800d4e32), R(V0));
    set_reg(c, V0, R(S2) << 16);
    set_reg(c, V1, (u32)((s32)R(V0) >> 12));
    set_reg(c, AT, guest_hi(0x800d4e32));
    set_reg(c, AT, R(AT) + R(V1));
    load_signed_half(c, V0, R(AT) + lo(0x800d4e32));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 10);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_8001D4B0;
    }
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(V1));
    store_half(c, R(AT) + lo(0x800d4e36), R(V0));
L_8001D4B0:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8001D4CC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, A0, R(A1) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    store_word(c, R(SP) + 0x2c, R(S3));
    set_reg(c, S3, R(A1));
    set_reg(c, A1, R(SP) + 0x10);
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x28, R(S2));
    MEM_W32(R(SP) + 0x24, R(S1));
    guest_call(c, 0x8001fbc8, 0x8001d4fc);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    {
        const bool taken = R(V0) == 0;
        R(S1) = R(S0);
        if (guest_branch(c, taken))
            goto L_8001D544;
    }
    load_word(c, V1, R(SP) + 0x10);
    set_reg(c, V0, 0x00200000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S0) << 16;
        if (guest_branch(c, taken))
            goto L_8001D580;
    }
    set_reg(c, V0, R(V1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S0) << 16;
        if (guest_branch(c, taken))
            goto L_8001D574;
    }
    load_half(c, V1, R(SP) + 0x18);
    R(V0) = (u32)((s32)R(V0) >> 12);
    guest_branch(c, true);
    goto L_8001D5A4;
L_8001D544:;
    set_reg(c, V0, 0x00200000);
    load_word(c, V1, R(SP) + 0x10);
    set_reg(c, V0, R(V0) | 0x2000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) << 16;
        if (guest_branch(c, taken))
            goto L_8001D580;
    }
    set_reg(c, V0, R(V1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S0) << 16;
        if (guest_branch(c, taken))
            goto L_8001D574;
    }
    load_half(c, V1, R(SP) + 0x18);
    R(V0) = (u32)((s32)R(V0) >> 12);
    guest_branch(c, true);
    goto L_8001D5A4;
L_8001D574:;
    set_reg(c, V0, R(V1) & 0x1000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) << 16;
        if (guest_branch(c, taken))
            goto L_8001D59C;
    }
L_8001D580:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 12));
    set_reg(c, V1, (u32)-1);
    set_reg(c, AT, guest_hi(0x800d4e30));
    set_reg(c, AT, R(AT) + R(V0));
    store_half(c, R(AT) + lo(0x800d4e30), R(V1));
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8001D6EC;
L_8001D59C:;
    load_half(c, V1, R(SP) + 0x1a);
    set_reg(c, V0, (u32)((s32)R(V0) >> 12));
L_8001D5A4:;
    set_reg(c, AT, guest_hi(0x800d4e34));
    set_reg(c, AT, R(AT) + R(V0));
    store_half(c, R(AT) + lo(0x800d4e34), R(V1));
    set_reg(c, V0, R(S1) << 16);
    set_reg(c, S2, (u32)((s32)R(V0) >> 16));
    set_reg(c, S1, R(S2) << 4);
    set_reg(c, AT, guest_hi(0x800d4e30));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e30), R(S3));
    guest_call(c, 0x8002b5fc, 0x8001d5d0);
    set_reg(c, V1, 0x91a20000);
    set_reg(c, V1, R(V1) | 0xb3c5);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V0) >> 31));
    set_reg(c, A2, c->hi);
    set_reg(c, A0, R(A2) + R(V0));
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A0, R(A0) - R(V1));
    set_reg(c, V1, R(A0) << 3);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V1, R(V1) << 5);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V1, R(V1) << 1);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, AT, guest_hi(0x800d4e32));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e32), R(V0));
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x300);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001D640;
    guest_call(c, 0x8002b5fc, 0x8001d634);
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e36), R(V0));
L_8001D640:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x80);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001D6E0;
    guest_call(c, 0x8002b5fc, 0x8001d664);
    set_reg(c, S0, R(V0) & 0xffff);
    R(A0) = R(S0);
    guest_call(c, 0x80035338, 0x8001d670);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 4);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 14));
    set_reg(c, AT, guest_hi(0x800d4e38));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e38), R(V1));
    R(A0) = R(S0);
    guest_call(c, 0x8003531c, 0x8001d6a0);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 4);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 14));
    set_reg(c, AT, guest_hi(0x800d4e3c));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e3c), R(V1));
    set_reg(c, AT, guest_hi(0x800d4e3a));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e3a), 0);
    set_reg(c, AT, guest_hi(0x800d4e36));
    set_reg(c, AT, R(AT) + R(S1));
    store_half(c, R(AT) + lo(0x800d4e36), 0);
L_8001D6E0:;
    R(A0) = R(S2);
    guest_call(c, 0x8001d1c4, 0x8001d6e8);
    set_reg(c, V0, 0x1);
L_8001D6EC:;
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S3, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8001D70C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x24, R(RA));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x780);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x80;
        if (guest_branch(c, taken))
            goto L_8001D8A8;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x400;
        if (guest_branch(c, taken))
            goto L_8001D758;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8001D758;
    guest_call(c, 0x8001d054, 0x8001d758);
L_8001D758:;
    R(S2) = 0;
    guest_call(c, 0x8001cfe0, 0x8001d760);
    load_word(c, S3, R(GP) + 0x130);
    guest_nop(c);
    {
        const bool taken = R(S3) == 0;
        R(S1) = 0;
        if (guest_branch(c, taken))
            goto L_8001D834;
    }
    set_reg(c, S4, (u32)-1);
    set_reg(c, V0, (s32)R(S1) < 256);
L_8001D778:;
    {
        const bool taken = R(V0) == 0;
        R(S0) = R(S1) << 4;
        if (guest_branch(c, taken))
            goto L_8001D8A8;
    }
L_8001D780:;
    set_reg(c, AT, guest_hi(0x800d4e30));
    set_reg(c, AT, R(AT) + R(S0));
    load_signed_half(c, V0, R(AT) + lo(0x800d4e30));
    guest_nop(c);
    {
        const bool taken = R(V0) == R(S4);
        R(V0) = (s32)R(S1) < 256;
        if (guest_branch(c, taken))
            goto L_8001D7B8;
    }
    set_reg(c, S0, R(S0) + 0x10);
    set_reg(c, A0, R(S1) << 16);
    set_reg(c, S1, R(S1) + 0x1);
    R(A0) = (u32)((s32)R(A0) >> 16);
    guest_call(c, 0x8001d1c4, 0x8001d7ac);
    set_reg(c, V0, (s32)R(S1) < 256);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001D780;
L_8001D7B8:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) << 16;
        if (guest_branch(c, taken))
            goto L_8001D8A8;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8001D7E8;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, S3, R(S3) - 0x1);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x200);
    {
        const bool taken = R(V0) == 0;
        R(S2) = 0x2;
        if (guest_branch(c, taken))
            goto L_8001D7E8;
    }
    set_reg(c, S2, 0x1);
L_8001D7E8:;
    set_reg(c, S2, R(S2) - 0x1);
    set_reg(c, A0, R(S1) << 16);
    set_reg(c, V0, R(S3) << 1);
    set_reg(c, AT, guest_hi(0x8009b128));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A1, R(AT) + lo(0x8009b128));
    R(A0) = (u32)((s32)R(A0) >> 16);
    guest_call(c, 0x8001d4cc, 0x8001d808);
    set_reg(c, V0, R(V0) << 16);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001D81C;
    R(S2) = 0;
    guest_branch(c, true);
    goto L_8001D820;
L_8001D81C:;
    set_reg(c, S1, R(S1) + 0x1);
L_8001D820:;
    {
        const bool taken = R(S3) != 0;
        R(V0) = (s32)R(S1) < 256;
        if (guest_branch(c, taken))
            goto L_8001D778;
    }
    set_reg(c, V0, R(S2) << 16);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(S1) < 256;
        if (guest_branch(c, taken))
            goto L_8001D778;
    }
L_8001D834:;
    set_reg(c, V0, (s32)R(S1) < 256);
    {
        const bool taken = R(V0) == 0;
        R(S2) = (u32)-1;
        if (guest_branch(c, taken))
            goto L_8001D8A8;
    }
    set_reg(c, V1, R(S1) << 4);
    set_address(c, V0, 0x800d4e30);
    set_reg(c, S0, R(V1) + R(V0));
L_8001D850:;
    load_signed_half(c, V1, R(S0));
    guest_nop(c);
    {
        const bool taken = R(V1) == R(S2);
        R(V0) = R(V1) << 3;
        if (guest_branch(c, taken))
            goto L_8001D898;
    }
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(GP) + 0x328);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1) << 16;
        if (guest_branch(c, taken))
            goto L_8001D894;
    }
    R(A0) = (u32)((s32)R(A0) >> 16);
    guest_call(c, 0x8001d1c4, 0x8001d88c);
    R(S1) = R(S1) + 0x1;
    guest_branch(c, true);
    goto L_8001D89C;
L_8001D894:;
    store_half(c, R(S0), R(S2));
L_8001D898:;
    set_reg(c, S1, R(S1) + 0x1);
L_8001D89C:;
    set_reg(c, V0, (s32)R(S1) < 256);
    {
        const bool taken = R(V0) != 0;
        R(S0) = R(S0) + 0x10;
        if (guest_branch(c, taken))
            goto L_8001D850;
    }
L_8001D8A8:;
    load_word(c, RA, R(SP) + 0x24);
    load_word(c, S4, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8001D914(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x1b8);
    store_word(c, R(SP) + 0x19c, R(S3));
    set_reg(c, S3, guest_hi(0x800d7630));
    load_half(c, S3, 0x800d7630);
    store_word(c, R(SP) + 0x1a8, R(S6));
    set_reg(c, S6, guest_hi(0x800d7634));
    load_half(c, S6, 0x800d7634);
    store_word(c, R(SP) + 0x1b0, R(FP));
    store_word(c, R(SP) + 0x1b4, R(RA));
    store_word(c, R(SP) + 0x1ac, R(S7));
    store_word(c, R(SP) + 0x1a4, R(S5));
    store_word(c, R(SP) + 0x1a0, R(S4));
    store_word(c, R(SP) + 0x198, R(S2));
    store_word(c, R(SP) + 0x194, R(S1));
    store_word(c, R(SP) + 0x190, R(S0));
    store_word(c, R(GP) + 0x2c4, 0);
    R(FP) = 0;
    guest_call(c, 0x80024a44, 0x8001d95c);
    set_reg(c, A1, 0x1e);
    set_reg(c, V0, R(SP) + 0x4c);
L_8001D964:;
    store_half(c, R(V0) + 0x10, 0);
    set_reg(c, A1, R(A1) - 0x1);
    {
        const bool taken = (s32)R(A1) >= 0;
        R(V0) = R(V0) - 0x2;
        if (guest_branch(c, taken))
            goto L_8001D964;
    }
    set_reg(c, A0, R(S3) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, A1, R(S6) << 16);
    set_reg(c, A1, (u32)((s32)R(A1) >> 16));
    set_reg(c, A1, 0 - R(A1));
    R(A2) = R(SP) + 0x10;
    guest_call(c, 0x80024b70, 0x8001d990);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001DA14;
    load_signed_half(c, V1, R(SP) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(GP) + 0x328);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) >> 4);
    set_reg(c, A1, R(V0) & 0x1f);
    if (guest_branch(c, R(A1) == 0))
        goto L_8001DA14;
    set_reg(c, A1, R(A1) - 0x1);
    set_reg(c, A0, 0);
    set_reg(c, A2, R(SP) + 0x10);
    set_reg(c, A3, 0x1);
    set_address(c, V1, 0x800d4194);
    set_reg(c, V0, R(A1) << 3);
    set_reg(c, V1, R(V0) + R(V1));
L_8001D9EC:;
    load_half(c, V0, R(V1));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 1;
        if (guest_branch(c, taken))
            goto L_8001DA04;
    }
    set_reg(c, V0, R(V0) + R(A2));
    store_half(c, R(V0) + 0x10, R(A3));
L_8001DA04:;
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < 4);
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001D9EC;
    }
L_8001DA14:;
    load_word(c, T0, R(GP) + 0x128);
    guest_nop(c);
    {
        const bool taken = R(T0) == 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_8001DAA8;
    }
    load_word(c, A3, R(GP) + 0x328);
    set_reg(c, T2, (u32)-17);
    set_reg(c, T1, 0x00040000);
    set_address(c, A0, 0x800caa70);
    set_address(c, A2, 0x8009afe8);
L_8001DA40:;
    load_half(c, V0, R(A0));
    guest_nop(c);
    store_half(c, R(A2), R(V0));
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, V1, R(V0));
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V1, R(V1) & R(T2));
    store_word(c, R(V0), R(V1));
    load_half(c, V1, R(A0));
    set_reg(c, A2, R(A2) + 0x2);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) | R(T1));
    store_word(c, R(V0), R(V1));
    set_reg(c, V0, R(A1) < R(T0));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001DA40;
    }
L_8001DAA8:;
    set_reg(c, S2, 0);
    set_reg(c, V0, R(S3) << 16);
    load_word(c, V1, R(GP) + 0x128);
    load_word_hi(c, A0, 0x800d0074);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    store_word(c, R(GP) + 0x130, 0);
    store_word(c, R(GP) + 0x128, 0);
    store_word(c, R(GP) + 0x12c, R(V1));
    {
        const bool taken = (s32)R(V0) >= 0;
        R(S5) = R(A0) + 0x4;
        if (guest_branch(c, taken))
            goto L_8001DAD8;
    }
    set_reg(c, V0, R(V0) + 0x1ff);
L_8001DAD8:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    store_word(c, R(GP) + 0x3d4, R(V0));
    set_reg(c, S0, R(V0));
    set_reg(c, V0, R(S6) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, 0 - R(V0));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8001DAFC;
    set_reg(c, V0, R(V0) + 0x1ff);
L_8001DAFC:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, S1, R(V0));
    set_address(c, A0, 0x800d7630);
    store_word(c, R(GP) + 0x3e0, R(S1));
    guest_call(c, 0x8004919c, 0x8001db18);
    set_reg(c, A0, 0x00800000);
    set_reg(c, A0, R(A0) | 0x20);
    load_word_hi(c, V0, 0x800d7708);
    load_word_hi(c, V1, 0x800d7718);
    set_reg(c, V0, 0 - R(V0));
    store_word(c, R(SP) + 0x130, R(V0));
    load_word_hi(c, V0, 0x800d7710);
    set_reg(c, V1, 0 - R(V1));
    store_word(c, R(SP) + 0x140, R(V1));
    load_word_hi(c, V1, 0x800d7748);
    set_reg(c, V0, 0 - R(V0));
    store_word(c, R(SP) + 0x138, R(V0));
    load_word_hi(c, V0, 0x800d7720);
    set_reg(c, V1, 0 - R(V1));
    store_word(c, R(SP) + 0x150, R(V1));
    set_reg(c, V0, 0 - R(V0));
    store_word(c, R(SP) + 0x148, R(V0));
    load_word(c, V0, R(GP) + 0x244);
    load_word_hi(c, V1, 0x800d7750);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, 0 - R(V1));
    set_reg(c, V0, R(V0) & R(A0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x158, R(V1));
        if (guest_branch(c, taken))
            goto L_8001DBD0;
    }
    set_reg(c, V1, R(S1) - 0x2);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8001DBA0;
    set_reg(c, V1, 0);
L_8001DBA0:;
    set_reg(c, S1, R(S1) + 0x2);
    set_reg(c, V0, (s32)R(S1) < 65);
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x188, R(S1));
        if (guest_branch(c, taken))
            goto L_8001DBB8;
    }
    set_reg(c, S7, 0x40);
    store_word(c, R(SP) + 0x188, R(S7));
L_8001DBB8:;
    set_reg(c, S7, R(S0) - 0x2);
    {
        const bool taken = (s32)R(S7) >= 0;
        MEM_W32(R(SP) + 0x128, R(S7));
        if (guest_branch(c, taken))
            goto L_8001DBC8;
    }
    store_word(c, R(SP) + 0x128, 0);
L_8001DBC8:;
    R(S4) = R(S0) + 0x2;
    guest_branch(c, true);
    goto L_8001DC0C;
L_8001DBD0:;
    set_reg(c, V1, R(S1) - 0x6);
    if (guest_branch(c, (s32)R(V1) >= 0))
        goto L_8001DBE0;
    set_reg(c, V1, 0);
L_8001DBE0:;
    set_reg(c, S1, R(S1) + 0x6);
    set_reg(c, V0, (s32)R(S1) < 65);
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x188, R(S1));
        if (guest_branch(c, taken))
            goto L_8001DBF8;
    }
    set_reg(c, S7, 0x40);
    store_word(c, R(SP) + 0x188, R(S7));
L_8001DBF8:;
    set_reg(c, S7, R(S0) - 0x6);
    {
        const bool taken = (s32)R(S7) >= 0;
        MEM_W32(R(SP) + 0x128, R(S7));
        if (guest_branch(c, taken))
            goto L_8001DC08;
    }
    store_word(c, R(SP) + 0x128, 0);
L_8001DC08:;
    set_reg(c, S4, R(S0) + 0x6);
L_8001DC0C:;
    set_reg(c, V0, (s32)R(S4) < 65);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(V1);
        if (guest_branch(c, taken))
            goto L_8001DC1C;
    }
    set_reg(c, S4, 0x40);
L_8001DC1C:;
    load_word(c, S7, R(SP) + 0x188);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S1) < (s32)R(S7));
    {
        const bool taken = R(V0) == 0;
        R(T9) = R(S1) << 6;
        if (guest_branch(c, taken))
            goto L_8001E0DC;
    }
    set_reg(c, V0, R(S3) << 16);
    set_reg(c, T8, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(S6) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    store_word(c, R(SP) + 0x160, R(V0));
    set_reg(c, S7, 0 - R(V0));
    store_word(c, R(SP) + 0x168, R(S7));
L_8001DC4C:;
    load_word(c, S0, R(SP) + 0x128);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S0) < (s32)R(S4));
    if (guest_branch(c, R(V0) == 0))
        goto L_8001E0C4;
    set_reg(c, S6, R(S1) << 9);
    set_address(c, T7, 0x800d7740);
    set_reg(c, T4, R(T7) - 0x8);
    load_word(c, S3, R(GP) + 0x328);
    set_reg(c, T6, R(S0) << 9);
L_8001DC78:;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, 0x00800000);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, R(V1) | 0x20);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x32;
        if (guest_branch(c, taken))
            goto L_8001DD94;
    }
    set_reg(c, V0, R(T8) - 0x100);
    load_word(c, S7, R(SP) + 0x150);
    set_reg(c, A1, R(T6) - R(V0));
    nc_mult(c, R(A1), R(S7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, S7, R(SP) + 0x168);
    guest_nop(c);
    set_reg(c, V0, R(S7) - 0x100);
    set_reg(c, V1, c->lo);
    load_word(c, S7, R(SP) + 0x158);
    set_reg(c, A2, R(S6) - R(V0));
    nc_mult(c, R(A2), R(S7));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, 0xffff0000);
    set_reg(c, A3, c->lo);
    set_reg(c, V1, R(V1) + R(A3));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8001E0B4;
    nc_mult(c, R(A1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A2), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word_hi(c, V0, 0x800d7c10);
    set_reg(c, A3, c->lo);
    set_reg(c, V1, R(V1) + R(A3));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001E0B4;
    load_signed_half(c, V1, R(T7));
    load_word(c, S7, R(SP) + 0x148);
    set_reg(c, V0, R(T8) - R(V1));
    set_reg(c, A1, R(A1) + R(V0));
    nc_mult(c, R(A1), R(S7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, A0, R(T7) + 0x4);
    load_word(c, S7, R(SP) + 0x168);
    guest_nop(c);
    set_reg(c, V0, R(S7) + R(A0));
    set_reg(c, T0, c->lo);
    load_word(c, S7, R(SP) + 0x140);
    set_reg(c, A2, R(A2) + R(V0));
    nc_mult(c, R(A2), R(S7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(T7) - 0x8);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, A3, c->lo);
    load_word(c, S7, R(SP) + 0x138);
    set_reg(c, A1, R(A1) + R(V1));
    nc_mult(c, R(A1), R(S7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(T7) - 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, A1, c->lo);
    load_word(c, S7, R(SP) + 0x130);
    set_reg(c, A2, R(A2) + R(V0));
    nc_mult(c, R(A2), R(S7));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, 0);
    set_reg(c, V1, R(T0) - R(A3));
    set_reg(c, T1, c->lo);
    {
        const bool taken = (s32)R(V1) < 0;
        R(A0) = R(A1) - R(T1);
        if (guest_branch(c, taken))
            goto L_8001DD8C;
    }
    set_reg(c, V0, (s32)R(A0) < 1);
L_8001DD8C:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x32;
        if (guest_branch(c, taken))
            goto L_8001E0B4;
    }
L_8001DD94:;
    {
        const bool taken = R(S2) == R(V0);
        R(V1) = R(S2) << 2;
        if (guest_branch(c, taken))
            goto L_8001E0B4;
    }
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, R(S0) + R(T9));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    set_reg(c, T5, 0);
    load_half(c, V0, R(V0));
    set_reg(c, S7, 0xffff);
    set_reg(c, T0, R(S5) + R(V0));
    set_reg(c, V0, R(SP) + 0x10);
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(V1) + 0x50, R(T0));
    load_half(c, A2, R(T0));
    guest_nop(c);
    {
        const bool taken = R(A2) == R(S7);
        R(T0) = R(T0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001E008;
    }
L_8001DDD8:;
    set_reg(c, V0, R(A2) << 3);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(S3) + R(V0));
    load_word(c, A0, R(A3));
    set_reg(c, V1, 0xc0000000);
    set_reg(c, V0, R(A0) & R(V1));
    {
        const bool taken = R(V0) != R(V1);
        R(V1) = 0x18000000;
        if (guest_branch(c, taken))
            goto L_8001DE10;
    }
    load_word(c, V1, R(A3) + 0x20);
    guest_nop(c);
    load_signed_half(c, V0, R(V1) + 0x4);
    R(T5) = 0x1;
    guest_branch(c, true);
    goto L_8001DE3C;
L_8001DE10:;
    set_reg(c, V0, R(A0) & R(V1));
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_8001DE40;
    load_word(c, V1, R(A3) + 0x20);
    guest_nop(c);
    load_signed_half(c, V0, R(V1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    load_signed_half(c, V0, R(V1));
    set_reg(c, T5, 0x1);
L_8001DE3C:;
    set_reg(c, FP, 0 - R(V0));
L_8001DE40:;
    load_word(c, A0, R(A3));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x8020);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) | 0x20;
        if (guest_branch(c, taken))
            goto L_8001DFF8;
    }
    load_word(c, V1, R(A3) + 0x4);
    guest_nop(c);
    set_reg(c, V1, R(V1) >> 4);
    set_reg(c, A0, R(V1) & 0x1f);
    {
        const bool taken = R(A0) == 0;
        MEM_W32(R(A3), R(V0));
        if (guest_branch(c, taken))
            goto L_8001DE84;
    }
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(SP) + R(V0));
    load_signed_half(c, V0, R(V0) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001DFF8;
L_8001DE84:;
    load_signed_half(c, T1, R(A3) + 0xa);
    guest_nop(c);
    set_reg(c, A0, R(T8) + R(T1));
    nc_mult(c, R(A0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, T3, R(A3) + 0xc);
    load_word(c, S7, R(SP) + 0x160);
    set_reg(c, V1, c->lo);
    set_reg(c, A1, R(T3) + R(S7));
    guest_nop(c);
    nc_mult(c, R(A1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word_hi(c, V0, 0x800d7c10);
    set_reg(c, T2, c->lo);
    set_reg(c, V1, R(V1) + R(T2));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001DFF8;
    load_half(c, V0, R(A3) + 0x16);
    guest_nop(c);
    set_reg(c, T2, R(V0) << 16);
    set_reg(c, V1, (u32)((s32)R(T2) >> 16));
    {
        const bool taken = (s32)R(A0) >= 0;
        R(V0) = R(A0);
        if (guest_branch(c, taken))
            goto L_8001DEE4;
    }
    set_reg(c, V0, 0 - R(V0));
L_8001DEE4:;
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001DF08;
    {
        const bool taken = (s32)R(A1) >= 0;
        R(V0) = R(A1);
        if (guest_branch(c, taken))
            goto L_8001DEFC;
    }
    set_reg(c, V0, 0 - R(V0));
L_8001DEFC:;
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V0) == 0;
        R(A1) = 0x00100000;
        if (guest_branch(c, taken))
            goto L_8001DF9C;
    }
L_8001DF08:;
    set_reg(c, A1, 0 - R(T1));
    load_signed_half(c, V0, R(T4));
    load_word(c, V1, R(T4) - 0x58);
    set_reg(c, V0, R(A1) - R(V0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(T4) + 0x4);
    set_reg(c, A0, c->lo);
    load_word(c, V1, R(T4) - 0x60);
    set_reg(c, V0, R(T3) + R(V0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A0) - R(V1));
    {
        const bool taken = (s32)R(V1) >= 0;
        R(V0) = (u32)((s32)R(V1) >> 8);
        if (guest_branch(c, taken))
            goto L_8001DF54;
    }
    set_reg(c, V1, 0 - R(V0));
    set_reg(c, V0, (u32)((s32)R(T2) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001DFF8;
L_8001DF54:;
    load_signed_half(c, V0, R(T4) + 0x8);
    load_word(c, V1, R(T4) - 0x48);
    set_reg(c, V0, R(A1) - R(V0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(T4) + 0xc);
    set_reg(c, A0, c->lo);
    load_word(c, V1, R(T4) - 0x50);
    set_reg(c, V0, R(T3) + R(V0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A0) - R(V1));
    {
        const bool taken = (s32)R(V1) <= 0;
        R(V1) = (u32)((s32)R(V1) >> 8);
        if (guest_branch(c, taken))
            goto L_8001DF98;
    }
    set_reg(c, V0, (u32)((s32)R(T2) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001DFF8;
L_8001DF98:;
    set_reg(c, A1, 0x00100000);
L_8001DF9C:;
    load_word(c, A0, R(GP) + 0x128);
    set_reg(c, A1, R(A1) | 0x10);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, AT, guest_hi(0x800caa70));
    set_reg(c, AT, R(AT) + R(V0));
    store_half(c, R(AT) + lo(0x800caa70), R(A2));
    load_word(c, V1, R(A3));
    set_reg(c, V0, 0x00040000);
    store_word(c, R(GP) + 0x128, R(A0));
    set_reg(c, V1, R(V1) | R(A1));
    store_word(c, R(A3), R(V1));
    set_reg(c, V1, R(V1) & R(V0));
    if (guest_branch(c, R(V1) != 0))
        goto L_8001DFF8;
    load_word(c, V1, R(GP) + 0x130);
    guest_nop(c);
    set_reg(c, V0, R(V1) + 0x1);
    set_reg(c, V1, R(V1) << 1);
    store_word(c, R(GP) + 0x130, R(V0));
    set_reg(c, AT, guest_hi(0x8009b128));
    set_reg(c, AT, R(AT) + R(V1));
    store_half(c, R(AT) + lo(0x8009b128), R(A2));
L_8001DFF8:;
    load_half(c, A2, R(T0));
    set_reg(c, S7, 0xffff);
    {
        const bool taken = R(A2) != R(S7);
        R(T0) = R(T0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001DDD8;
    }
L_8001E008:;
    set_reg(c, V0, R(T5));
    if (guest_branch(c, R(V0) == 0))
        goto L_8001E0B4;
    load_word(c, V0, R(GP) + 0x2c4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 50);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S0) + R(T9);
        if (guest_branch(c, taken))
            goto L_8001E0B4;
    }
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    load_half(c, V0, R(V0));
    set_reg(c, S7, 0xffff);
    set_reg(c, T0, R(S5) + R(V0));
    load_half(c, A2, R(T0));
    guest_nop(c);
    {
        const bool taken = R(A2) == R(S7);
        R(T0) = R(T0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001E080;
    }
    set_reg(c, V1, 0xffff);
L_8001E050:;
    set_reg(c, V0, R(A2) << 3);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A3, R(S3) + R(V0));
    load_word(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2);
    store_word(c, R(A3), R(V0));
    load_half(c, A2, R(T0));
    guest_nop(c);
    {
        const bool taken = R(A2) != R(V1);
        R(T0) = R(T0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001E050;
    }
L_8001E080:;
    load_word(c, V0, R(GP) + 0x2c4);
    set_reg(c, V1, 0 - R(T6));
    set_reg(c, A0, R(V0) << 3);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, AT, guest_hi(0x8009df48));
    set_reg(c, AT, R(AT) + R(A0));
    store_word(c, R(AT) + lo(0x8009df48), R(V1));
    store_word(c, R(GP) + 0x2c4, R(V0));
    set_reg(c, AT, guest_hi(0x8009df4c));
    set_reg(c, AT, R(AT) + R(A0));
    store_word(c, R(AT) + lo(0x8009df4c), R(S6));
    store_word_at(c, 0x800d4c1c, R(FP));
L_8001E0B4:;
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < (s32)R(S4));
    {
        const bool taken = R(V0) != 0;
        R(T6) = R(T6) + 0x200;
        if (guest_branch(c, taken))
            goto L_8001DC78;
    }
L_8001E0C4:;
    set_reg(c, S1, R(S1) + 0x1);
    load_word(c, S7, R(SP) + 0x188);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S1) < (s32)R(S7));
    {
        const bool taken = R(V0) != 0;
        R(T9) = R(T9) + 0x40;
        if (guest_branch(c, taken))
            goto L_8001DC4C;
    }
L_8001E0DC:;
    store_word_at(c, 0x800d4c1c, R(FP));
    {
        const bool taken = (s32)R(S2) <= 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_8001E158;
    }
    set_reg(c, T3, 0xffff);
    load_word(c, T1, R(GP) + 0x328);
    set_reg(c, T2, (u32)-33);
    set_reg(c, A0, R(SP) + 0x10);
L_8001E0FC:;
    load_word(c, T0, R(A0) + 0x50);
    guest_nop(c);
    load_half(c, A2, R(T0));
    guest_nop(c);
    {
        const bool taken = R(A2) == R(T3);
        R(T0) = R(T0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001E148;
    }
    set_reg(c, A3, 0xffff);
L_8001E118:;
    set_reg(c, V0, R(A2) << 3);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(T1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(T2));
    store_word(c, R(V0), R(V1));
    load_half(c, A2, R(T0));
    guest_nop(c);
    {
        const bool taken = R(A2) != R(A3);
        R(T0) = R(T0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001E118;
    }
L_8001E148:;
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < (s32)R(S2));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x4;
        if (guest_branch(c, taken))
            goto L_8001E0FC;
    }
L_8001E158:;
    load_word(c, A2, R(GP) + 0x12c);
    guest_nop(c);
    {
        const bool taken = R(A2) == 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_8001E1B0;
    }
    load_word(c, T0, R(GP) + 0x328);
    set_reg(c, A3, 0xfffb0000);
    set_reg(c, A3, R(A3) | 0xffff);
    set_address(c, A0, 0x8009afe8);
L_8001E17C:;
    load_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(T0));
    load_word(c, V1, R(V0));
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V1, R(V1) & R(A3));
    store_word(c, R(V0), R(V1));
    set_reg(c, V0, R(A1) < R(A2));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001E17C;
    }
L_8001E1B0:;
    set_reg(c, V0, 0x1);
    load_word(c, RA, R(SP) + 0x1b4);
    load_word(c, FP, R(SP) + 0x1b0);
    load_word(c, S7, R(SP) + 0x1ac);
    load_word(c, S6, R(SP) + 0x1a8);
    load_word(c, S5, R(SP) + 0x1a4);
    load_word(c, S4, R(SP) + 0x1a0);
    load_word(c, S3, R(SP) + 0x19c);
    load_word(c, S2, R(SP) + 0x198);
    load_word(c, S1, R(SP) + 0x194);
    load_word(c, S0, R(SP) + 0x190);
    set_reg(c, SP, R(SP) + 0x1b8);
    guest_return(c);
    return true;
}

bool nc_psx2_8001E1E8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, guest_hi(0x800d7630));
    load_half(c, V0, 0x800d7630);
    set_reg(c, T8, guest_hi(0x800d7632));
    load_half(c, T8, 0x800d7632);
    set_reg(c, SP, R(SP) - 0x1e0);
    store_word(c, R(SP) + 0x1c8, R(S4));
    set_address(c, S4, 0x800d4c14);
    store_word(c, R(SP) + 0x1dc, R(RA));
    store_word(c, R(SP) + 0x1d8, R(FP));
    store_word(c, R(SP) + 0x1d4, R(S7));
    store_word(c, R(SP) + 0x1d0, R(S6));
    store_word(c, R(SP) + 0x1cc, R(S5));
    store_word(c, R(SP) + 0x1c4, R(S3));
    store_word(c, R(SP) + 0x1c0, R(S2));
    store_word(c, R(SP) + 0x1bc, R(S1));
    store_word(c, R(SP) + 0x1b8, R(S0));
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(SP) + 0x150, R(V0));
    set_reg(c, V0, guest_hi(0x800d7634));
    load_half(c, V0, 0x800d7634);
    load_word(c, A0, R(S4));
    store_half(c, R(SP) + 0x160, R(T8));
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(SP) + 0x158, R(V0));
    set_reg(c, V0, R(A0) >> 31);
    set_reg(c, A0, R(A0) + R(V0));
    R(A0) = (u32)((s32)R(A0) >> 1);
    guest_call(c, 0x8003531c, 0x8001e25c);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, A0, R(S4));
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(A0) >> 31);
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, A0, (u32)((s32)R(A0) >> 1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    R(FP) = (u32)((s32)R(V1) >> 12);
    guest_call(c, 0x80035338, 0x8001e284);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A0, R(S4));
    R(S6) = (u32)((s32)R(V1) >> 12);
    guest_call(c, 0x8003531c, 0x8001e2a0);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A0, R(S4) + 0x4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 12));
    MEM_W32(R(SP) + 0x118, R(V1));
    guest_call(c, 0x8003531c, 0x8001e2c0);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, A0, R(S4) + 0x4);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(A0) >> 31);
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, A0, (u32)((s32)R(A0) >> 1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 12));
    MEM_W32(R(SP) + 0x120, R(V1));
    guest_call(c, 0x8003531c, 0x8001e2ec);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, A0, R(S4) + 0x4);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(A0) >> 31);
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, A0, (u32)((s32)R(A0) >> 1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 12));
    MEM_W32(R(SP) + 0x128, R(V1));
    guest_call(c, 0x80035338, 0x8001e318);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A0, R(S4));
    guest_nop(c);
    {
        const bool taken = (s32)R(A0) >= 0;
        R(S5) = (u32)((s32)R(V1) >> 12);
        if (guest_branch(c, taken))
            goto L_8001E33C;
    }
    set_reg(c, A0, R(A0) + 0x3);
L_8001E33C:;
    R(A0) = (u32)((s32)R(A0) >> 2);
    guest_call(c, 0x8003531c, 0x8001e344);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A0, R(S4));
    set_reg(c, V1, (u32)((s32)R(V1) >> 14));
    {
        const bool taken = (s32)R(A0) >= 0;
        MEM_W32(R(SP) + 0x130, R(V1));
        if (guest_branch(c, taken))
            goto L_8001E368;
    }
    set_reg(c, A0, R(A0) + 0x3);
L_8001E368:;
    R(A0) = (u32)((s32)R(A0) >> 2);
    guest_call(c, 0x80035338, 0x8001e370);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A0, R(S4) + 0x4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 14));
    {
        const bool taken = (s32)R(A0) >= 0;
        MEM_W32(R(SP) + 0x138, R(V1));
        if (guest_branch(c, taken))
            goto L_8001E394;
    }
    set_reg(c, A0, R(A0) + 0x3);
L_8001E394:;
    R(A0) = (u32)((s32)R(A0) >> 2);
    guest_call(c, 0x8003531c, 0x8001e39c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A0, R(S4) + 0x4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 15));
    {
        const bool taken = (s32)R(A0) >= 0;
        MEM_W32(R(SP) + 0x140, R(V1));
        if (guest_branch(c, taken))
            goto L_8001E3C0;
    }
    set_reg(c, A0, R(A0) + 0x3);
L_8001E3C0:;
    R(A0) = (u32)((s32)R(A0) >> 2);
    guest_call(c, 0x80035338, 0x8001e3c8);
    set_reg(c, S0, 0x00010000);
    set_reg(c, S0, R(S0) | 0x4100);
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    set_reg(c, T9, 0x00010000);
    set_reg(c, T9, R(T9) | 0x4124);
    set_reg(c, T8, 0x00010000);
    set_reg(c, T8, R(T8) | 0x410c);
    store_word(c, R(SP) + 0x170, R(T9));
    set_reg(c, T9, 0x00010000);
    set_reg(c, T9, R(T9) | 0x4118);
    set_reg(c, S1, 0x40);
    set_reg(c, S2, 0x80);
    set_reg(c, S3, R(SP) + 0x38);
    set_reg(c, V0, R(V0) << 16);
    store_word(c, R(SP) + 0x178, R(T8));
    load_word_hi(c, T8, 0x8008f048);
    load_word_hi(c, S7, 0x8008f0ac);
    set_reg(c, V1, guest_hi(0x800d4c32));
    load_half(c, V1, 0x800d4c32);
    load_word_hi(c, A0, 0x8008f070);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    store_word(c, R(SP) + 0x180, R(T9));
    store_half(c, R(SP) + 0x38, R(S1));
    store_half(c, R(SP) + 0x3a, R(S2));
    store_half(c, R(SP) + 0x3c, R(S1));
    store_half(c, R(SP) + 0x3e, R(S1));
    store_word(c, R(SP) + 0x10, R(S3));
    set_reg(c, V1, R(V1) - 0x1);
    store_half(c, R(SP) + 0x110, R(V1));
    load_half(c, T9, R(SP) + 0x110);
    set_reg(c, A0, R(A0) + R(S0));
    store_word(c, R(SP) + 0x78, R(T8));
    store_word(c, R(SP) + 0x168, R(T9));
    load_word(c, A3, R(SP) + 0x168);
    load_word(c, V1, R(S4));
    load_word(c, T0, R(S4) + 0x4);
    set_reg(c, V1, R(V1) + 0xaaa);
    set_reg(c, T0, R(T0) + 0x2d8);
    store_word(c, R(S4), R(V1));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 15));
    store_word(c, R(S4) + 0x4, R(T0));
    MEM_W32(R(SP) + 0x148, R(V1));
    guest_call(c, 0x80076ce4, 0x8001e48c);
    load_word_hi(c, A0, 0x8008f12c);
    load_word_hi(c, A1, 0x8008f070);
    set_reg(c, A0, R(A0) + 0x4);
    R(A1) = R(A1) + R(S0);
    guest_call(c, 0x800752e0, 0x8001e4a8);
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    load_word(c, A3, R(SP) + 0x168);
    load_word_hi(c, A0, 0x8008f070);
    load_word(c, T8, R(SP) + 0x170);
    set_reg(c, S0, 0xff);
    store_half(c, R(SP) + 0x3a, 0);
    store_half(c, R(SP) + 0x38, 0);
    store_half(c, R(SP) + 0x3e, R(S0));
    store_half(c, R(SP) + 0x3c, R(S0));
    store_word(c, R(SP) + 0x10, R(S3));
    R(A0) = R(A0) + R(T8);
    guest_call(c, 0x80076ce4, 0x8001e4e0);
    load_word_hi(c, A1, 0x8008f070);
    load_word(c, T9, R(SP) + 0x170);
    load_word_hi(c, A0, 0x8008f12c);
    R(A1) = R(A1) + R(T9);
    guest_call(c, 0x800752e0, 0x8001e4fc);
    set_reg(c, A1, 0);
    load_word_hi(c, A0, 0x8008f070);
    load_word(c, A3, R(SP) + 0x168);
    load_word(c, T8, R(SP) + 0x178);
    set_reg(c, A2, 0);
    store_half(c, R(SP) + 0x38, R(S2));
    store_half(c, R(SP) + 0x3a, R(S2));
    store_half(c, R(SP) + 0x3c, R(S1));
    store_half(c, R(SP) + 0x3e, R(S1));
    store_word(c, R(SP) + 0x10, R(S3));
    R(A0) = R(A0) + R(T8);
    guest_call(c, 0x80076ce4, 0x8001e530);
    load_word_hi(c, A0, 0x8008f168);
    load_word_hi(c, A1, 0x8008f070);
    load_word(c, T9, R(SP) + 0x178);
    set_reg(c, A0, R(A0) + 0x4);
    R(A1) = R(A1) + R(T9);
    guest_call(c, 0x800752e0, 0x8001e550);
    set_reg(c, A1, 0);
    load_word_hi(c, A0, 0x8008f070);
    load_word(c, A3, R(SP) + 0x168);
    load_word(c, T8, R(SP) + 0x180);
    set_reg(c, A2, 0);
    store_half(c, R(SP) + 0x3a, 0);
    store_half(c, R(SP) + 0x38, 0);
    store_half(c, R(SP) + 0x3e, R(S0));
    store_half(c, R(SP) + 0x3c, R(S0));
    store_word(c, R(SP) + 0x10, R(S3));
    R(A0) = R(A0) + R(T8);
    guest_call(c, 0x80076ce4, 0x8001e584);
    load_word_hi(c, A1, 0x8008f070);
    load_word(c, T9, R(SP) + 0x180);
    load_word_hi(c, A0, 0x8008f168);
    R(A1) = R(A1) + R(T9);
    guest_call(c, 0x800752e0, 0x8001e5a0);
    load_half(c, T8, R(SP) + 0x160);
    load_word_hi(c, T9, 0x800d4c1c);
    set_reg(c, V0, R(T8) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    {
        const bool taken = R(T9) == R(V0);
        MEM_W32(R(SP) + 0xc0, R(T9));
        if (guest_branch(c, taken))
            goto L_8001F264;
    }
    set_reg(c, T8, 0x2b);
    set_reg(c, T9, 0x2b00);
    store_word(c, R(SP) + 0xe8, R(T9));
    set_reg(c, T9, (u32)-21653);
    store_word(c, R(SP) + 0xe0, R(T8));
    load_word(c, T8, R(SP) + 0x168);
    load_word_hi(c, V1, 0x800d7c08);
    store_half(c, R(SP) + 0x100, R(T9));
    set_reg(c, V0, R(T8) << 16);
    set_reg(c, V0, R(V0) | 0x8040);
    set_reg(c, T8, (u32)-32661);
    store_word(c, R(SP) + 0xf8, R(V0));
    set_reg(c, V0, guest_hi(0x800d4c4e));
    load_half(c, V0, 0x800d4c4e);
    set_reg(c, V1, R(V1) + 0x80);
    store_half(c, R(SP) + 0x108, R(T8));
    store_word(c, R(SP) + 0x54, R(V1));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, R(V0) | 0xab40);
    store_word(c, R(SP) + 0xf0, R(V0));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        R(A1) = 0xff;
        if (guest_branch(c, taken))
            goto L_8001E620;
    }
    set_reg(c, A1, R(V1));
L_8001E620:;
    set_reg(c, A0, R(A1) << 16);
    set_reg(c, V0, R(A1) << 8);
    set_reg(c, V1, 0x3c000000);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(GP) + 0x2c4);
    set_reg(c, A0, R(A1) + R(A0));
    store_word(c, R(SP) + 0x1a8, 0);
    {
        const bool taken = (s32)R(V0) <= 0;
        MEM_W32(R(SP) + 0x54, R(A0));
        if (guest_branch(c, taken))
            goto L_8001EB60;
    }
    load_word(c, T9, R(SP) + 0xc0);
    load_word(c, T8, R(SP) + 0x118);
    guest_nop(c);
    set_reg(c, T6, R(T9) + R(T8));
    set_reg(c, T5, R(T9) - R(T8));
    set_reg(c, T4, R(SP) + 0x54);
    set_reg(c, S0, 0);
    load_word(c, T9, R(SP) + 0x138);
    load_word(c, T8, R(SP) + 0x130);
    set_reg(c, S2, R(T9) & 0x3f);
    set_reg(c, S1, R(T8) & 0x3f);
L_8001E674:;
    set_reg(c, AT, guest_hi(0x8009df48));
    set_reg(c, AT, R(AT) + R(S0));
    load_word(c, T9, R(AT) + lo(0x8009df48));
    set_reg(c, S4, 0x1);
    store_word(c, R(SP) + 0xc8, R(T9));
    set_reg(c, AT, guest_hi(0x8009df4c));
    set_reg(c, AT, R(AT) + R(S0));
    load_word(c, T3, R(AT) + lo(0x8009df4c));
    set_reg(c, T8, R(T9) - 0x200);
    store_word(c, R(SP) + 0x1b0, R(T8));
    set_reg(c, T9, R(T3) + 0x200);
    set_reg(c, V0, (s32)R(T3) < (s32)R(T9));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0xd0, R(T9));
        if (guest_branch(c, taken))
            goto L_8001EB44;
    }
    set_reg(c, T2, R(T3) + R(S6));
L_8001E6B0:;
    load_word(c, T1, R(SP) + 0xc8);
    load_word(c, T8, R(SP) + 0x1b0);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T8) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        R(S3) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001EB30;
    }
    set_reg(c, T0, R(T3) + 0x100);
    set_reg(c, V0, R(T3) >> 8);
    set_reg(c, T7, R(V0) & 0x1);
    set_reg(c, A3, R(S7) + 0x30);
L_8001E6D8:;
    load_word(c, T9, R(SP) + 0x78);
    guest_nop(c);
    set_reg(c, V0, R(T9) + 0x1);
    set_reg(c, V0, (s32)R(V0) < 896);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(T1) - 0x100;
        if (guest_branch(c, taken))
            goto L_8001F250;
    }
    set_reg(c, V0, R(V1));
    store_half(c, R(SP) + 0x20, R(V0));
    store_half(c, R(SP) + 0x30, R(V0));
    set_reg(c, V0, R(T0));
    store_half(c, R(SP) + 0x34, R(V0));
    store_half(c, R(SP) + 0x2c, R(V0));
    load_half(c, V0, R(SP) + 0xc0);
    store_half(c, R(SP) + 0x18, R(T1));
    store_half(c, R(SP) + 0x1c, R(T3));
    store_half(c, R(SP) + 0x28, R(T1));
    store_half(c, R(SP) + 0x24, R(T3));
    store_half(c, R(SP) + 0x32, R(V0));
    store_half(c, R(SP) + 0x2a, R(V0));
    store_half(c, R(SP) + 0x22, R(V0));
    store_half(c, R(SP) + 0x1a, R(V0));
    set_reg(c, V0, R(T1) >> 8);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001E78C;
    {
        const bool taken = R(T7) == 0;
        R(V0) = R(T1) + R(FP);
        if (guest_branch(c, taken))
            goto L_8001E764;
    }
    store_half(c, R(SP) + 0x18, R(V0));
    set_reg(c, V0, R(V1) - R(FP));
    store_half(c, R(SP) + 0x30, R(V0));
    set_reg(c, V0, R(T0) - R(S6));
    store_half(c, R(SP) + 0x1a, R(T6));
    store_half(c, R(SP) + 0x32, R(T5));
    MEM_W16(R(SP) + 0x1c, (u16)R(T2));
    guest_branch(c, true);
    goto L_8001E7D8;
L_8001E764:;
    store_half(c, R(SP) + 0x28, R(V0));
    set_reg(c, V0, R(V1) - R(FP));
    store_half(c, R(SP) + 0x20, R(V0));
    set_reg(c, V0, R(T0) + R(S6));
    store_half(c, R(SP) + 0x2c, R(V0));
    set_reg(c, V0, R(T3) - R(S6));
    store_half(c, R(SP) + 0x2a, R(T6));
    store_half(c, R(SP) + 0x22, R(T5));
    MEM_W16(R(SP) + 0x24, (u16)R(V0));
    guest_branch(c, true);
    goto L_8001E7DC;
L_8001E78C:;
    {
        const bool taken = R(T7) == 0;
        R(V0) = R(T1) - R(FP);
        if (guest_branch(c, taken))
            goto L_8001E7B8;
    }
    store_half(c, R(SP) + 0x28, R(V0));
    set_reg(c, V0, R(V1) + R(FP));
    store_half(c, R(SP) + 0x20, R(V0));
    set_reg(c, V0, R(T0) - R(S6));
    store_half(c, R(SP) + 0x2a, R(T5));
    store_half(c, R(SP) + 0x22, R(T6));
    store_half(c, R(SP) + 0x2c, R(V0));
    MEM_W16(R(SP) + 0x24, (u16)R(T2));
    guest_branch(c, true);
    goto L_8001E7DC;
L_8001E7B8:;
    store_half(c, R(SP) + 0x18, R(V0));
    set_reg(c, V0, R(V1) + R(FP));
    store_half(c, R(SP) + 0x30, R(V0));
    set_reg(c, V0, R(T3) - R(S6));
    store_half(c, R(SP) + 0x1c, R(V0));
    set_reg(c, V0, R(T0) + R(S6));
    store_half(c, R(SP) + 0x1a, R(T5));
    store_half(c, R(SP) + 0x32, R(T6));
L_8001E7D8:;
    store_half(c, R(SP) + 0x34, R(V0));
L_8001E7DC:;
    set_reg(c, A0, R(SP) + 0x20);
    set_reg(c, V1, R(SP) + 0x28);
    set_reg(c, V0, R(SP) + 0x30);
    gte_write_data(c, 0, MEM_R32(R(A0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(A0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(V1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(V1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(SP) + 0x40);
    set_reg(c, V1, R(SP) + 0x44);
    set_reg(c, V0, R(SP) + 0x48);
    MEM_W32(R(A0), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(SP) + 0x4c);
    set_reg(c, V1, R(S7) + 0x20);
    set_reg(c, V0, R(S7) + 0x2c);
    MEM_W32(R(A0), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S4);
        if (guest_branch(c, taken))
            goto L_8001E8A8;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(SP) + 0x18;
        if (guest_branch(c, taken))
            goto L_8001E87C;
    }
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x8);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x50);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8001E894;
L_8001E87C:;
    load_word(c, T8, R(SP) + 0x80);
    guest_nop(c);
    store_word(c, R(A3) - 0x28, R(T8));
    load_word(c, T9, R(SP) + 0x90);
    guest_nop(c);
    store_word(c, R(SP) + 0x50, R(T9));
L_8001E894:;
    load_word(c, T8, R(A3) - 0x10);
    load_word(c, T9, R(SP) + 0x44);
    store_word(c, R(SP) + 0x80, R(T8));
    MEM_W32(R(SP) + 0x90, R(T9));
    guest_branch(c, true);
    goto L_8001E8C0;
L_8001E8A8:;
    load_word(c, T8, R(SP) + 0x88);
    guest_nop(c);
    store_word(c, R(A3) - 0x28, R(T8));
    load_word(c, T9, R(SP) + 0x98);
    guest_nop(c);
    store_word(c, R(SP) + 0x50, R(T9));
L_8001E8C0:;
    set_reg(c, S4, 0);
    load_word(c, T8, R(SP) + 0x4c);
    load_word(c, T9, R(SP) + 0x40);
    store_word(c, R(SP) + 0x88, R(T8));
    store_word(c, R(SP) + 0x98, R(T9));
    store_word(c, R(A3) - 0x1c, R(T8));
    load_word(c, A0, R(SP) + 0x50);
    load_word_hi(c, V1, 0x8008f108);
    load_word(c, A1, R(SP) + 0x98);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_8001E924;
    }
    set_reg(c, V0, R(A0) - R(V1));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x50, R(V0));
    gte_write_data(c, 6, MEM_R32(R(T4)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 8, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x4);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8001E930;
L_8001E924:;
    load_word(c, V0, R(SP) + 0x54);
    guest_nop(c);
    store_word(c, R(A3) - 0x2c, R(V0));
L_8001E930:;
    load_word_hi(c, V1, 0x8008f108);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A1) - R(V1);
        if (guest_branch(c, taken))
            goto L_8001E970;
    }
    set_reg(c, A1, R(V0) << 2);
    gte_write_data(c, 6, MEM_R32(R(T4)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 8, R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8001E97C;
L_8001E970:;
    load_word(c, V0, R(SP) + 0x54);
    guest_nop(c);
    store_word(c, R(A3) - 0x20, R(V0));
L_8001E97C:;
    load_word(c, A0, R(SP) + 0x44);
    load_word_hi(c, V1, 0x8008f108);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) - R(V1);
        if (guest_branch(c, taken))
            goto L_8001E9C4;
    }
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x44, R(V0));
    gte_write_data(c, 6, MEM_R32(R(T4)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 8, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x1c);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8001E9D0;
L_8001E9C4:;
    load_word(c, V0, R(SP) + 0x54);
    guest_nop(c);
    store_word(c, R(A3) - 0x14, R(V0));
L_8001E9D0:;
    load_word(c, A0, R(SP) + 0x48);
    load_word_hi(c, V1, 0x8008f108);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) - R(V1);
        if (guest_branch(c, taken))
            goto L_8001EA18;
    }
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x48, R(V0));
    gte_write_data(c, 6, MEM_R32(R(T4)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 8, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x28);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8001EA24;
L_8001EA18:;
    load_word(c, V0, R(SP) + 0x54);
    guest_nop(c);
    store_word(c, R(A3) - 0x8, R(V0));
L_8001EA24:;
    load_half(c, T8, R(SP) + 0x158);
    guest_nop(c);
    set_reg(c, V0, R(T8) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    load_word(c, T8, R(SP) + 0xe0);
    set_reg(c, V0, R(T3) - R(V0));
    nc_mult(c, R(V0), R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    if (guest_branch(c, (s32)R(A0) >= 0))
        goto L_8001EA50;
    set_reg(c, A0, R(A0) + 0xff);
L_8001EA50:;
    load_half(c, T9, R(SP) + 0x150);
    load_word(c, T8, R(SP) + 0xe8);
    set_reg(c, V0, R(T9) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    set_reg(c, V0, R(T1) - R(V0));
    set_reg(c, V1, (u32)((s32)R(T8) >> 8));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(A0) >> 8));
    set_reg(c, V0, R(S2) + R(V0));
    set_reg(c, V1, c->lo);
    {
        const bool taken = (s32)R(V1) >= 0;
        R(A0) = R(V0) & 0x3f;
        if (guest_branch(c, taken))
            goto L_8001EA84;
    }
    set_reg(c, V1, R(V1) + 0xff);
L_8001EA84:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, R(S1) + R(V0));
    set_reg(c, V0, R(V0) & 0x3f);
    set_reg(c, V0, R(V0) << 8);
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, T8, R(SP) + 0xf0);
    set_reg(c, A2, 0x00ff0000);
    set_reg(c, V0, R(T8) + R(A0));
    store_word(c, R(A3) - 0x24, R(V0));
    load_word(c, T9, R(SP) + 0xf8);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, V0, R(T9) + R(A0));
    store_word(c, R(A3) - 0x18, R(V0));
    load_half(c, T8, R(SP) + 0x100);
    set_reg(c, T1, R(T1) - 0x100);
    set_reg(c, V0, R(T8) + R(A0));
    store_half(c, R(A3) - 0xc, R(V0));
    load_half(c, T9, R(SP) + 0x108);
    set_reg(c, A1, 0xff000000);
    set_reg(c, V0, R(T9) + R(A0));
    store_half(c, R(A3), R(V0));
    set_reg(c, A3, R(A3) + 0x34);
    load_word(c, T8, R(SP) + 0x78);
    load_word_hi(c, A0, 0x8008f12c);
    set_reg(c, T8, R(T8) + 0x1);
    store_word(c, R(SP) + 0x78, R(T8));
    load_word(c, V1, R(S7));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(A1));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S7), R(V1));
    load_word(c, V0, R(A0));
    set_reg(c, A2, R(S7) & R(A2));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(A2));
    store_word(c, R(A0), R(V0));
    load_word(c, T9, R(SP) + 0x1b0);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T9) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(S7) = R(S7) + 0x34;
        if (guest_branch(c, taken))
            goto L_8001E6D8;
    }
L_8001EB30:;
    load_word(c, T8, R(SP) + 0xd0);
    set_reg(c, T3, R(T3) + 0x100);
    set_reg(c, V0, (s32)R(T3) < (s32)R(T8));
    {
        const bool taken = R(V0) != 0;
        R(T2) = R(T2) + 0x100;
        if (guest_branch(c, taken))
            goto L_8001E6B0;
    }
L_8001EB44:;
    set_reg(c, S0, R(S0) + 0x8);
    load_word(c, T9, R(SP) + 0x1a8);
    load_word(c, V0, R(GP) + 0x2c4);
    set_reg(c, T9, R(T9) + 0x1);
    set_reg(c, V0, (s32)R(T9) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x1a8, R(T9));
        if (guest_branch(c, taken))
            goto L_8001E674;
    }
L_8001EB60:;
    set_reg(c, T8, 0x23);
    store_word(c, R(SP) + 0xe0, R(T8));
    load_half(c, T8, R(SP) + 0x110);
    load_word_hi(c, A0, 0x800d4c18);
    set_reg(c, T9, 0x2300);
    store_word(c, R(SP) + 0xe8, R(T9));
    set_reg(c, V0, R(T8) << 16);
    set_reg(c, V0, R(V0) | 0x8080);
    store_word(c, R(SP) + 0xf8, R(V0));
    set_reg(c, V0, guest_hi(0x800d4c4c));
    load_half(c, V0, 0x800d4c4c);
    set_reg(c, T9, (u32)-23645);
    store_half(c, R(SP) + 0x100, R(T9));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, R(V0) | 0xa380);
    MEM_W32(R(SP) + 0xf0, R(V0));
    guest_call(c, 0x80035338, 0x8001eba8);
    set_reg(c, T8, (u32)-32605);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word_hi(c, A0, 0x800d4c18);
    set_reg(c, V1, (u32)((s32)R(V1) >> 10));
    store_half(c, R(SP) + 0x108, R(T8));
    store_word(c, R(SP) + 0xd8, R(V1));
    R(A0) = R(A0) + 0x4000;
    guest_call(c, 0x80035338, 0x8001ebd8);
    set_reg(c, A0, 0xc000);
    set_reg(c, V0, R(V0) << 16);
    load_word_hi(c, V1, 0x800d4c18);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, A0, R(V1) + R(A0));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    R(S4) = (u32)((s32)R(V1) >> 10);
    guest_call(c, 0x80035338, 0x8001ec00);
    set_reg(c, A0, 0x8000);
    set_reg(c, V0, R(V0) << 16);
    load_word_hi(c, V1, 0x800d4c18);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, A0, R(V1) + R(A0));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    R(S3) = (u32)((s32)R(V1) >> 10);
    guest_call(c, 0x80035338, 0x8001ec28);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x2c4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 10));
    {
        const bool taken = (s32)R(V0) <= 0;
        MEM_W32(R(SP) + 0x1a8, 0);
        if (guest_branch(c, taken))
            goto L_8001F250;
    }
    load_word(c, T9, R(SP) + 0xc0);
    load_word(c, T8, R(SP) + 0x120);
    guest_nop(c);
    set_reg(c, S2, R(T9) + R(T8));
    set_reg(c, S1, R(T9) - R(T8));
    set_reg(c, S0, R(V1) + 0x80);
    set_reg(c, T7, R(S3) + 0x80);
    set_reg(c, T6, R(S4) + 0x80);
    set_reg(c, FP, 0);
L_8001EC6C:;
    set_reg(c, AT, guest_hi(0x8009df48));
    set_reg(c, AT, R(AT) + R(FP));
    load_word(c, T9, R(AT) + lo(0x8009df48));
    set_reg(c, S4, 0x1);
    store_word(c, R(SP) + 0xc8, R(T9));
    set_reg(c, AT, guest_hi(0x8009df4c));
    set_reg(c, AT, R(AT) + R(FP));
    load_word(c, T3, R(AT) + lo(0x8009df4c));
    set_reg(c, T8, R(T9) - 0x200);
    store_word(c, R(SP) + 0x1b0, R(T8));
    set_reg(c, T9, R(T3) + 0x200);
    set_reg(c, V0, (s32)R(T3) < (s32)R(T9));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0xd0, R(T9));
        if (guest_branch(c, taken))
            goto L_8001F234;
    }
L_8001ECA4:;
    load_word(c, T1, R(SP) + 0xc8);
    load_word(c, T8, R(SP) + 0x1b0);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T8) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        R(S3) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001F220;
    }
    set_reg(c, T4, R(T3) + 0x100);
    set_reg(c, V0, R(T3) >> 8);
    set_reg(c, S6, R(V0) & 0x1);
    load_word(c, T9, R(SP) + 0xd8);
    set_reg(c, T2, R(S7) + 0x30);
    set_reg(c, T5, R(T9) + 0x80);
L_8001ECD4:;
    load_word(c, T8, R(SP) + 0x78);
    guest_nop(c);
    set_reg(c, V0, R(T8) + 0x1);
    set_reg(c, V0, (s32)R(V0) < 896);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(T1) - 0x100;
        if (guest_branch(c, taken))
            goto L_8001F254;
    }
    set_reg(c, V0, R(V1));
    store_half(c, R(SP) + 0x20, R(V0));
    store_half(c, R(SP) + 0x30, R(V0));
    set_reg(c, V0, R(T4));
    store_half(c, R(SP) + 0x34, R(V0));
    store_half(c, R(SP) + 0x2c, R(V0));
    load_half(c, V0, R(SP) + 0xc0);
    store_half(c, R(SP) + 0x18, R(T1));
    store_half(c, R(SP) + 0x1c, R(T3));
    store_half(c, R(SP) + 0x28, R(T1));
    store_half(c, R(SP) + 0x24, R(T3));
    store_half(c, R(SP) + 0x32, R(V0));
    store_half(c, R(SP) + 0x2a, R(V0));
    store_half(c, R(SP) + 0x22, R(V0));
    store_half(c, R(SP) + 0x1a, R(V0));
    set_reg(c, V0, 0x80);
    store_word(c, R(SP) + 0x74, R(V0));
    store_word(c, R(SP) + 0x70, R(V0));
    store_word(c, R(SP) + 0x6c, R(V0));
    store_word(c, R(SP) + 0x54, R(V0));
    set_reg(c, V0, R(T1) >> 8);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001EDD0;
    if (guest_branch(c, R(S6) == 0))
        goto L_8001ED90;
    load_word(c, T9, R(SP) + 0x128);
    store_half(c, R(SP) + 0x1a, R(S2));
    store_half(c, R(SP) + 0x32, R(S1));
    store_word(c, R(SP) + 0x54, R(S0));
    store_word(c, R(SP) + 0x6c, R(T7));
    store_word(c, R(SP) + 0x70, R(T6));
    store_word(c, R(SP) + 0x74, R(T5));
    set_reg(c, V0, R(T1) + R(T9));
    store_half(c, R(SP) + 0x18, R(V0));
    set_reg(c, V0, R(V1) - R(T9));
    store_half(c, R(SP) + 0x30, R(V0));
    set_reg(c, V0, R(T3) + R(S5));
    store_half(c, R(SP) + 0x1c, R(V0));
    R(V0) = R(T4) - R(S5);
    guest_branch(c, true);
    goto L_8001EE50;
L_8001ED90:;
    load_word(c, T8, R(SP) + 0x128);
    store_half(c, R(SP) + 0x2a, R(S2));
    store_half(c, R(SP) + 0x22, R(S1));
    store_word(c, R(SP) + 0x54, R(T6));
    store_word(c, R(SP) + 0x6c, R(T5));
    store_word(c, R(SP) + 0x70, R(S0));
    store_word(c, R(SP) + 0x74, R(T7));
    set_reg(c, V0, R(T1) + R(T8));
    store_half(c, R(SP) + 0x28, R(V0));
    set_reg(c, V0, R(V1) - R(T8));
    store_half(c, R(SP) + 0x20, R(V0));
    set_reg(c, V0, R(T4) + R(S5));
    store_half(c, R(SP) + 0x2c, R(V0));
    set_reg(c, V0, R(T3) - R(S5));
    MEM_W16(R(SP) + 0x24, (u16)R(V0));
    guest_branch(c, true);
    goto L_8001EE54;
L_8001EDD0:;
    if (guest_branch(c, R(S6) == 0))
        goto L_8001EE18;
    load_word(c, T9, R(SP) + 0x128);
    store_half(c, R(SP) + 0x2a, R(S1));
    store_half(c, R(SP) + 0x22, R(S2));
    store_word(c, R(SP) + 0x54, R(T7));
    store_word(c, R(SP) + 0x6c, R(S0));
    store_word(c, R(SP) + 0x70, R(T5));
    store_word(c, R(SP) + 0x74, R(T6));
    set_reg(c, V0, R(T1) - R(T9));
    store_half(c, R(SP) + 0x28, R(V0));
    set_reg(c, V0, R(V1) + R(T9));
    store_half(c, R(SP) + 0x20, R(V0));
    set_reg(c, V0, R(T4) - R(S5));
    store_half(c, R(SP) + 0x2c, R(V0));
    set_reg(c, V0, R(T3) + R(S5));
    MEM_W16(R(SP) + 0x24, (u16)R(V0));
    guest_branch(c, true);
    goto L_8001EE54;
L_8001EE18:;
    load_word(c, T8, R(SP) + 0x128);
    store_half(c, R(SP) + 0x1a, R(S1));
    store_half(c, R(SP) + 0x32, R(S2));
    store_word(c, R(SP) + 0x54, R(T5));
    store_word(c, R(SP) + 0x6c, R(T6));
    store_word(c, R(SP) + 0x70, R(T7));
    store_word(c, R(SP) + 0x74, R(S0));
    set_reg(c, V0, R(T1) - R(T8));
    store_half(c, R(SP) + 0x18, R(V0));
    set_reg(c, V0, R(V1) + R(T8));
    store_half(c, R(SP) + 0x30, R(V0));
    set_reg(c, V0, R(T3) - R(S5));
    store_half(c, R(SP) + 0x1c, R(V0));
    set_reg(c, V0, R(T4) + R(S5));
L_8001EE50:;
    store_half(c, R(SP) + 0x34, R(V0));
L_8001EE54:;
    set_reg(c, A0, R(SP) + 0x20);
    set_reg(c, V1, R(SP) + 0x28);
    set_reg(c, V0, R(SP) + 0x30);
    gte_write_data(c, 0, MEM_R32(R(A0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(A0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(V1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(V1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(SP) + 0x58);
    set_reg(c, V1, R(SP) + 0x5c);
    set_reg(c, V0, R(SP) + 0x60);
    MEM_W32(R(A0), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(SP) + 0x64);
    set_reg(c, V1, R(S7) + 0x20);
    set_reg(c, V0, R(S7) + 0x2c);
    MEM_W32(R(A0), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S4);
        if (guest_branch(c, taken))
            goto L_8001EF20;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(SP) + 0x18;
        if (guest_branch(c, taken))
            goto L_8001EEF4;
    }
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x8);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x68);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8001EF0C;
L_8001EEF4:;
    load_word(c, T9, R(SP) + 0xa0);
    guest_nop(c);
    store_word(c, R(T2) - 0x28, R(T9));
    load_word(c, T8, R(SP) + 0xb0);
    guest_nop(c);
    store_word(c, R(SP) + 0x68, R(T8));
L_8001EF0C:;
    load_word(c, T9, R(T2) - 0x10);
    load_word(c, T8, R(SP) + 0x5c);
    store_word(c, R(SP) + 0xa0, R(T9));
    MEM_W32(R(SP) + 0xb0, R(T8));
    guest_branch(c, true);
    goto L_8001EF38;
L_8001EF20:;
    load_word(c, T9, R(SP) + 0xa8);
    guest_nop(c);
    store_word(c, R(T2) - 0x28, R(T9));
    load_word(c, T8, R(SP) + 0xb8);
    guest_nop(c);
    store_word(c, R(SP) + 0x68, R(T8));
L_8001EF38:;
    load_word(c, T9, R(SP) + 0x64);
    load_word(c, T8, R(SP) + 0x58);
    set_reg(c, S4, 0);
    store_word(c, R(SP) + 0xa8, R(T9));
    store_word(c, R(SP) + 0xb8, R(T8));
    store_word(c, R(T2) - 0x1c, R(T9));
    load_word(c, A1, R(SP) + 0x54);
    load_word(c, A3, R(SP) + 0xb8);
    load_word(c, A0, R(SP) + 0x6c);
    load_word(c, A2, R(SP) + 0x68);
    set_reg(c, V1, R(A1) << 16);
    set_reg(c, V0, R(A1) << 8);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, T0, R(V1) + R(A1));
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A1, R(SP) + 0x70);
    set_reg(c, A0, R(A0) + R(V1));
    store_word(c, R(SP) + 0x6c, R(A0));
    load_word(c, A0, R(SP) + 0x74);
    set_reg(c, S3, 0);
    store_word(c, R(SP) + 0x54, R(T0));
    set_reg(c, V1, R(A1) << 16);
    set_reg(c, V0, R(A1) << 8);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, A1, R(A1) + R(V1));
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(SP) + 0x70, R(A1));
    load_word_hi(c, A1, 0x8008f108);
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, V0, (s32)R(A1) < (s32)R(A2));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x74, R(A0));
        if (guest_branch(c, taken))
            goto L_8001F008;
    }
    set_reg(c, V0, R(A2) - R(A1));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x68, R(V0));
    set_reg(c, V0, R(SP) + 0x54);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x68);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x4);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8001F00C;
L_8001F008:;
    store_word(c, R(T2) - 0x2c, R(T0));
L_8001F00C:;
    load_word_hi(c, V1, 0x8008f108);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A3));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) - R(V1);
        if (guest_branch(c, taken))
            goto L_8001F050;
    }
    set_reg(c, A3, R(V0) << 2);
    set_reg(c, V0, R(SP) + 0x6c);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 8, R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8001F05C;
L_8001F050:;
    load_word(c, V0, R(SP) + 0x6c);
    guest_nop(c);
    store_word(c, R(T2) - 0x20, R(V0));
L_8001F05C:;
    load_word(c, A0, R(SP) + 0x5c);
    load_word_hi(c, V1, 0x8008f108);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) - R(V1);
        if (guest_branch(c, taken))
            goto L_8001F0B0;
    }
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x5c, R(V0));
    set_reg(c, V0, R(SP) + 0x70);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T8, R(SP) + 0x5c);
    guest_nop(c);
    gte_write_data(c, 8, R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x1c);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8001F0BC;
L_8001F0B0:;
    load_word(c, V0, R(SP) + 0x70);
    guest_nop(c);
    store_word(c, R(T2) - 0x14, R(V0));
L_8001F0BC:;
    load_word(c, A0, R(SP) + 0x60);
    load_word_hi(c, V1, 0x8008f108);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) - R(V1);
        if (guest_branch(c, taken))
            goto L_8001F110;
    }
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x60, R(V0));
    set_reg(c, V0, R(SP) + 0x74);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x60);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S7) + 0x28);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    R(V0) = 0x3e;
    guest_branch(c, true);
    goto L_8001F120;
L_8001F110:;
    load_word(c, V0, R(SP) + 0x74);
    guest_nop(c);
    store_word(c, R(T2) - 0x8, R(V0));
    set_reg(c, V0, 0x3e);
L_8001F120:;
    store_byte(c, R(T2) - 0x29, R(V0));
    load_word(c, T8, R(SP) + 0x148);
    set_reg(c, V0, R(T3));
    {
        const bool taken = (s32)R(T3) >= 0;
        R(A0) = R(T8) & 0x3f;
        if (guest_branch(c, taken))
            goto L_8001F138;
    }
    set_reg(c, V0, R(T3) + 0xff);
L_8001F138:;
    load_word(c, T9, R(SP) + 0xe0);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(V0), R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T9, R(SP) + 0x140);
    set_reg(c, V1, R(T1));
    set_reg(c, A1, R(T9) & 0x3f);
    set_reg(c, T8, c->lo);
    set_reg(c, V0, R(A0) + R(T8));
    {
        const bool taken = (s32)R(T1) >= 0;
        R(A0) = R(V0) & 0x3f;
        if (guest_branch(c, taken))
            goto L_8001F164;
    }
    set_reg(c, V1, R(T1) + 0xff);
L_8001F164:;
    load_word(c, T8, R(SP) + 0xe8);
    set_reg(c, V1, (u32)((s32)R(V1) >> 8));
    set_reg(c, V0, (u32)((s32)R(T8) >> 8));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T9, R(SP) + 0x78);
    set_reg(c, A2, 0x00ff0000);
    set_reg(c, T9, R(T9) + 0x1);
    store_word(c, R(SP) + 0x78, R(T9));
    load_word(c, T9, R(SP) + 0xf0);
    set_reg(c, T8, c->lo);
    set_reg(c, V0, R(A1) + R(T8));
    set_reg(c, V0, R(V0) & 0x3f);
    set_reg(c, V0, R(V0) << 8);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(T9) + R(A0));
    store_word(c, R(T2) - 0x24, R(V0));
    load_word(c, T8, R(SP) + 0xf8);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, V0, R(T8) + R(A0));
    store_word(c, R(T2) - 0x18, R(V0));
    load_half(c, T9, R(SP) + 0x100);
    set_reg(c, T1, R(T1) - 0x100);
    set_reg(c, V0, R(T9) + R(A0));
    store_half(c, R(T2) - 0xc, R(V0));
    load_half(c, T8, R(SP) + 0x108);
    set_reg(c, A1, 0xff000000);
    set_reg(c, V0, R(T8) + R(A0));
    store_half(c, R(T2), R(V0));
    set_reg(c, T2, R(T2) + 0x34);
    load_word_hi(c, A0, 0x8008f168);
    load_word(c, V1, R(S7));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(A1));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S7), R(V1));
    load_word(c, V0, R(A0));
    set_reg(c, A2, R(S7) & R(A2));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(A2));
    store_word(c, R(A0), R(V0));
    load_word(c, T9, R(SP) + 0x1b0);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T9) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(S7) = R(S7) + 0x34;
        if (guest_branch(c, taken))
            goto L_8001ECD4;
    }
L_8001F220:;
    load_word(c, T8, R(SP) + 0xd0);
    set_reg(c, T3, R(T3) + 0x100);
    set_reg(c, V0, (s32)R(T3) < (s32)R(T8));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001ECA4;
L_8001F234:;
    set_reg(c, FP, R(FP) + 0x8);
    load_word(c, T9, R(SP) + 0x1a8);
    load_word(c, V0, R(GP) + 0x2c4);
    set_reg(c, T9, R(T9) + 0x1);
    set_reg(c, V0, (s32)R(T9) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x1a8, R(T9));
        if (guest_branch(c, taken))
            goto L_8001EC6C;
    }
L_8001F250:;
    load_word(c, T8, R(SP) + 0x78);
L_8001F254:;
    store_word_at(c, 0x8008f0ac, R(S7));
    store_word_at(c, 0x8008f048, R(T8));
L_8001F264:;
    load_word(c, RA, R(SP) + 0x1dc);
    load_word(c, FP, R(SP) + 0x1d8);
    load_word(c, S7, R(SP) + 0x1d4);
    load_word(c, S6, R(SP) + 0x1d0);
    load_word(c, S5, R(SP) + 0x1cc);
    load_word(c, S4, R(SP) + 0x1c8);
    load_word(c, S3, R(SP) + 0x1c4);
    load_word(c, S2, R(SP) + 0x1c0);
    load_word(c, S1, R(SP) + 0x1bc);
    load_word(c, S0, R(SP) + 0x1b8);
    set_reg(c, SP, R(SP) + 0x1e0);
    guest_return(c);
    return true;
}

bool nc_psx2_8001F298(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_address(c, S0, 0x800d7668);
    store_word(c, R(SP) + 0x14, R(RA));
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x8001f2b4);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8001f2bc);
    guest_call(c, 0x8001d914, 0x8001f2c4);
    set_reg(c, V0, R(V0) << 16);
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x06000000;
        if (guest_branch(c, taken))
            goto L_8001F2D8;
    }
    R(V0) = 0;
    guest_branch(c, true);
    goto L_8001F308;
L_8001F2D8:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001F2FC;
    guest_call(c, 0x8001e1e8, 0x8001f2fc);
L_8001F2FC:;
    guest_call(c, 0x8001d70c, 0x8001f304);
    set_reg(c, V0, 0x1);
L_8001F308:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8001F31C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x30, R(S0));
    set_reg(c, A0, 0x140);
    set_reg(c, V1, 0xf0);
    load_word(c, A1, R(GP) + 0x128);
    set_reg(c, V0, 0x1);
    store_word(c, R(SP) + 0x38, R(RA));
    store_word(c, R(SP) + 0x34, R(S1));
    store_word_at(c, 0x800d77b0, R(A0));
    store_word_at(c, 0x800d77b4, R(V1));
    store_word_at(c, 0x800d77ac, R(V0));
    store_word_at(c, 0x800d7fcc, R(A0));
    store_word_at(c, 0x800d7fd0, R(V1));
    store_word_at(c, 0x800d7fc8, R(V0));
    {
        const bool taken = R(A1) == 0;
        R(S0) = 0;
        if (guest_branch(c, taken))
            goto L_8001F3B0;
    }
    set_address(c, S1, 0x800caa70);
L_8001F37C:;
    load_half(c, V0, R(S1));
    set_reg(c, S1, R(S1) + 0x2);
    set_reg(c, A0, R(V0) << 3);
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(GP) + 0x328);
    set_reg(c, A0, R(A0) << 2);
    R(A0) = R(V0) + R(A0);
    guest_call(c, 0x800207f8, 0x8001f39c);
    load_word(c, V0, R(GP) + 0x128);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, R(S0) < R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001F37C;
L_8001F3B0:;
    load_word(c, V0, R(GP) + 0x128);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(S0) = 0;
        if (guest_branch(c, taken))
            goto L_8001F400;
    }
    set_address(c, S1, 0x800caa70);
L_8001F3C8:;
    load_half(c, V0, R(S1));
    set_reg(c, S1, R(S1) + 0x2);
    set_reg(c, A0, R(V0) << 3);
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(GP) + 0x328);
    set_reg(c, A0, R(A0) << 2);
    R(A0) = R(V0) + R(A0);
    guest_call(c, 0x80023604, 0x8001f3e8);
    load_word(c, V0, R(GP) + 0x128);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, R(S0) < R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001F3C8;
    load_word(c, V0, R(GP) + 0x128);
L_8001F400:;
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(S0) = 0;
        if (guest_branch(c, taken))
            goto L_8001F448;
    }
    set_address(c, S1, 0x800caa70);
L_8001F414:;
    load_half(c, V0, R(S1));
    set_reg(c, S1, R(S1) + 0x2);
    set_reg(c, A0, R(V0) << 3);
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(GP) + 0x328);
    set_reg(c, A0, R(A0) << 2);
    R(A0) = R(V0) + R(A0);
    guest_call(c, 0x80022004, 0x8001f434);
    load_word(c, V0, R(GP) + 0x128);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, R(S0) < R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001F414;
L_8001F448:;
    load_word(c, V0, R(GP) + 0x128);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(S0) = 0;
        if (guest_branch(c, taken))
            goto L_8001F494;
    }
    set_address(c, S1, 0x800caa70);
L_8001F460:;
    load_half(c, V0, R(S1));
    set_reg(c, S1, R(S1) + 0x2);
    set_reg(c, A0, R(V0) << 3);
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(GP) + 0x328);
    set_reg(c, A0, R(A0) << 2);
    R(A0) = R(V0) + R(A0);
    guest_call(c, 0x80022b10, 0x8001f480);
    load_word(c, V0, R(GP) + 0x128);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, R(S0) < R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8001F460;
L_8001F494:;
    load_word(c, RA, R(SP) + 0x38);
    load_word(c, S1, R(SP) + 0x34);
    load_word(c, S0, R(SP) + 0x30);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_8001F4EC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, A0, R(S0) + 0x2428);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8001F514;
    guest_call(c, 0x800624b0, 0x8001f514);
L_8001F514:;
    load_word(c, A0, R(S0) + 0x242c);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8001F52C;
    guest_call(c, 0x800624b0, 0x8001f52c);
L_8001F52C:;
    load_word(c, A0, R(S0) + 0x2420);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8001F544;
    guest_call(c, 0x800624b0, 0x8001f544);
L_8001F544:;
    load_word(c, A0, R(S0) + 0x2424);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8001F55C;
    guest_call(c, 0x800624b0, 0x8001f55c);
L_8001F55C:;
    load_word(c, A0, R(S0) + 0x241c);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8001F574;
    guest_call(c, 0x800624b0, 0x8001f574);
L_8001F574:;
    load_word(c, A0, R(S0) + 0x2430);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8001F58C;
    guest_call(c, 0x800624b0, 0x8001f58c);
L_8001F58C:;
    store_word(c, R(S0) + 0x2428, 0);
    store_word(c, R(S0) + 0x242c, 0);
    store_word(c, R(S0) + 0x2420, 0);
    store_word(c, R(S0) + 0x2424, 0);
    store_word(c, R(S0) + 0x241c, 0);
    store_word(c, R(S0) + 0x2430, 0);
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8001F5E0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, A0, 0x7828);
    store_word(c, R(SP) + 0x14, R(RA));
    R(A1) = 0;
    guest_call(c, 0x80062424, 0x8001f5fc);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S0) + 0x2420, R(V0));
        if (guest_branch(c, taken))
            goto L_8001F618;
    }
    set_reg(c, A0, 0xb634);
    R(A1) = 0;
    guest_call(c, 0x80062424, 0x8001f610);
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(S0) + 0x2424, R(V0));
        if (guest_branch(c, taken))
            goto L_8001F620;
    }
L_8001F618:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8001F634;
L_8001F620:;
    set_reg(c, A0, 0xc10);
    R(A1) = 0;
    guest_call(c, 0x80062424, 0x8001f62c);
    store_word(c, R(S0) + 0x2430, R(V0));
    set_reg(c, V0, R(V0) < 0x1u);
L_8001F634:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8001F648(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, A0, 0x1400);
    store_word(c, R(SP) + 0x14, R(RA));
    R(A1) = 0;
    guest_call(c, 0x80062424, 0x8001f664);
    store_word(c, R(S0) + 0x241c, R(V0));
    set_reg(c, V0, R(V0) < 0x1u);
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8001F680(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, T4, R(A0));
    load_half(c, V0, R(T4) + 0xa);
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + 0xc);
    set_reg(c, T4, R(T4) + R(V0));
    load_half(c, V1, R(T4));
    set_reg(c, T9, R(A1));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T4, R(T4) + R(V0));
    load_half(c, V0, R(T4) + 0x2);
    set_reg(c, T7, R(A2));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T4, R(T4) + R(V0));
    load_half(c, T6, R(T4) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(T6) == 0;
        R(T8) = 0;
        if (guest_branch(c, taken))
            goto L_8001F70C;
    }
    set_reg(c, V1, R(T6) & 0xff);
    {
        const bool taken = R(V1) == 0;
        R(V0) = R(V1) << 1;
        if (guest_branch(c, taken))
            goto L_8001F6EC;
    }
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T4, R(T4) + R(V0));
    set_reg(c, T4, R(T4) + 0x4);
L_8001F6EC:;
    set_reg(c, V0, R(T6) & 0xff00);
    {
        const bool taken = R(V0) == 0;
        R(V1) = (u32)((s32)R(T6) >> 8);
        if (guest_branch(c, taken))
            goto L_8001F70C;
    }
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T4, R(T4) + R(V0));
    set_reg(c, T4, R(T4) + 0x4);
L_8001F70C:;
    load_half(c, T6, R(T4) + 0x6);
    guest_nop(c);
    {
        const bool taken = R(T6) == 0;
        R(V0) = R(T6) & 0xff;
        if (guest_branch(c, taken))
            goto L_8001F770;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8001F744;
    set_reg(c, V1, R(V0));
    {
        const bool taken = R(V1) == 0;
        R(T2) = 0;
        if (guest_branch(c, taken))
            goto L_8001F740;
    }
L_8001F730:;
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, (s32)R(T2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(T4) = R(T4) + 0x8;
        if (guest_branch(c, taken))
            goto L_8001F730;
    }
L_8001F740:;
    set_reg(c, T4, R(T4) + 0x2);
L_8001F744:;
    set_reg(c, V0, R(T6) & 0xff00);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001F770;
    set_reg(c, V1, (u32)((s32)R(T6) >> 8));
    {
        const bool taken = R(V1) == 0;
        R(T2) = 0;
        if (guest_branch(c, taken))
            goto L_8001F76C;
    }
L_8001F75C:;
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, (s32)R(T2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(T4) = R(T4) + 0x8;
        if (guest_branch(c, taken))
            goto L_8001F75C;
    }
L_8001F76C:;
    set_reg(c, T4, R(T4) + 0x2);
L_8001F770:;
    load_half(c, T6, R(T4) + 0x8);
    guest_nop(c);
    if (guest_branch(c, R(T6) == 0))
        goto L_8001F82C;
    {
        const bool taken = R(T6) == 0;
        R(T2) = 0;
        if (guest_branch(c, taken))
            goto L_8001F82C;
    }
    set_reg(c, T3, R(T4) + 0x16);
L_8001F78C:;
    load_half(c, A3, R(T3) - 0x6);
    guest_nop(c);
    set_reg(c, A1, R(A3) & 0xffff);
    {
        const bool taken = R(A1) != R(T9);
        R(A3) = R(A3) & 0xff;
        if (guest_branch(c, taken))
            goto L_8001F818;
    }
    set_reg(c, T8, 0x1);
    load_half(c, V1, R(T3) - 0x4);
    set_reg(c, A1, R(A1) >> 8);
    store_half(c, R(T3) - 0x6, R(T7));
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, T5, R(V0) - R(A3));
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, T1, R(V1) - R(A1));
    set_reg(c, A2, R(T7) + R(T5));
    set_reg(c, T0, R(T1) << 8);
    load_half(c, V1, R(T3) - 0x2);
    set_reg(c, A2, R(A2) + R(T0));
    store_half(c, R(T3) - 0x4, R(A2));
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, T5, R(V0) - R(A3));
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, T1, R(V1) - R(A1));
    load_half(c, V1, R(T3));
    set_reg(c, A0, R(T7) + R(T5));
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, T5, R(V0) - R(A3));
    set_reg(c, V0, R(T1) << 8);
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, T1, R(V1) - R(A1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(T7) + R(T5));
    set_reg(c, V1, R(T1) << 8);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(T3) - 0x2, R(A0));
    store_half(c, R(T3), R(V0));
L_8001F818:;
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, T3, R(T3) + 0xe);
    set_reg(c, V0, (s32)R(T2) < (s32)R(T6));
    {
        const bool taken = R(V0) != 0;
        R(T4) = R(T4) + 0xe;
        if (guest_branch(c, taken))
            goto L_8001F78C;
    }
L_8001F82C:;
    load_half(c, T6, R(T4) + 0xa);
    guest_nop(c);
    {
        const bool taken = R(T6) == 0;
        R(V0) = R(T8);
        if (guest_branch(c, taken))
            goto L_8001F85C;
    }
    {
        const bool taken = R(T6) == 0;
        R(T2) = 0;
        if (guest_branch(c, taken))
            goto L_8001F85C;
    }
    set_reg(c, T2, R(T2) + 0x1);
L_8001F848:;
    set_reg(c, V0, (s32)R(T2) < (s32)R(T6));
    {
        const bool taken = R(V0) != 0;
        R(T2) = R(T2) + 0x1;
        if (guest_branch(c, taken))
            goto L_8001F848;
    }
    set_reg(c, T2, R(T2) - 0x1);
    set_reg(c, V0, R(T8));
L_8001F85C:;
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8001F868(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x2c, R(S5));
    set_reg(c, S5, R(A1));
    store_word(c, R(SP) + 0x30, R(S6));
    set_reg(c, S6, R(A2));
    store_word(c, R(SP) + 0x28, R(S4));
    set_reg(c, S4, 0);
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    load_word(c, V1, R(GP) + 0x328);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x38, R(RA));
    store_word(c, R(SP) + 0x34, R(S7));
    store_word(c, R(SP) + 0x24, R(S3));
    store_word(c, R(SP) + 0x20, R(S2));
    store_word(c, R(SP) + 0x1c, R(S1));
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, S3, R(V0) + 0x18);
    load_word(c, S2, R(V0) + 0x1c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, S7, R(V0) & 0xf);
    {
        const bool taken = R(S7) == 0;
        R(S2) = R(S2) + 0x4;
        if (guest_branch(c, taken))
            goto L_8001FB98;
    }
L_8001F8CC:;
    set_reg(c, V0, R(S3) & 0xf);
    {
        const bool taken = R(V0) == 0;
        R(S1) = 0x6;
        if (guest_branch(c, taken))
            goto L_8001FB84;
    }
    set_reg(c, V0, R(S3) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(A2) = 0x6;
        if (guest_branch(c, taken))
            goto L_8001F9EC;
    }
    load_half(c, V0, R(S2) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S1, R(V0) + 0xc);
    set_reg(c, V0, R(S1) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, S1, R(S1) + R(V0));
    set_reg(c, V0, R(S1) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, S1, R(S1) + R(V0));
    set_reg(c, V0, R(S1) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, A1, R(V0) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(A0) = R(A1) & 0xff;
        if (guest_branch(c, taken))
            goto L_8001F96C;
    }
    {
        const bool taken = R(A0) == 0;
        R(V1) = R(S1) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001F950;
    }
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, S1, R(V1) + R(V0));
L_8001F950:;
    set_reg(c, V0, R(A1) & 0xff00);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001F96C;
    }
    set_reg(c, V1, (u32)((s32)R(A1) >> 8));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, S1, R(A0) + R(V0));
L_8001F96C:;
    set_reg(c, V0, R(S1) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, A1, R(V0) + 0x6);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(V0) = R(A1) & 0xff;
        if (guest_branch(c, taken))
            goto L_8001F9AC;
    }
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(S1) + 0x1;
        if (guest_branch(c, taken))
            goto L_8001F994;
    }
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S1, R(V1) + R(V0));
L_8001F994:;
    set_reg(c, V0, R(A1) & 0xff00);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(S1) + 0x1;
        if (guest_branch(c, taken))
            goto L_8001F9AC;
    }
    set_reg(c, V0, (u32)((s32)R(A1) >> 8));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S1, R(V1) + R(V0));
L_8001F9AC:;
    set_reg(c, V0, R(S1) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, S1, R(S1) + R(V0));
    set_reg(c, V0, R(S1) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S1, R(S1) + R(V0));
    set_reg(c, S1, R(S1) + 0x6);
L_8001F9EC:;
    set_reg(c, V0, R(S3) & 0xa);
    {
        const bool taken = R(V0) == 0;
        R(S0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8001FB0C;
    }
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V0, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, S0, R(S0) + 0x6);
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, A1, R(V0) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(A0) = R(A1) & 0xff;
        if (guest_branch(c, taken))
            goto L_8001FA8C;
    }
    {
        const bool taken = R(A0) == 0;
        R(V1) = R(S0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001FA70;
    }
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, S0, R(V1) + R(V0));
L_8001FA70:;
    set_reg(c, V0, R(A1) & 0xff00);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001FA8C;
    }
    set_reg(c, V1, (u32)((s32)R(A1) >> 8));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, S0, R(A0) + R(V0));
L_8001FA8C:;
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, A1, R(V0) + 0x6);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(V0) = R(A1) & 0xff;
        if (guest_branch(c, taken))
            goto L_8001FACC;
    }
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(S0) + 0x1;
        if (guest_branch(c, taken))
            goto L_8001FAB4;
    }
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S0, R(V1) + R(V0));
L_8001FAB4:;
    set_reg(c, V0, R(A1) & 0xff00);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(S0) + 0x1;
        if (guest_branch(c, taken))
            goto L_8001FACC;
    }
    set_reg(c, V0, (u32)((s32)R(A1) >> 8));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S0, R(V1) + R(V0));
L_8001FACC:;
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    load_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, S0, R(S0) + 0x6);
L_8001FB0C:;
    set_reg(c, V0, R(S3) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(A2) << 1;
        if (guest_branch(c, taken))
            goto L_8001FB28;
    }
    set_reg(c, A0, R(S2) + R(A0));
    set_reg(c, A1, R(S5));
    R(A2) = R(S6);
    guest_call(c, 0x8001f680, 0x8001fb28);
L_8001FB28:;
    set_reg(c, V0, R(S3) & 0xa);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1) << 1;
        if (guest_branch(c, taken))
            goto L_8001FB44;
    }
    set_reg(c, A0, R(S2) + R(A0));
    set_reg(c, A1, R(S5));
    R(A2) = R(S6);
    guest_call(c, 0x8001f680, 0x8001fb44);
L_8001FB44:;
    set_reg(c, V0, R(S3) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0) << 1;
        if (guest_branch(c, taken))
            goto L_8001FB60;
    }
    set_reg(c, A0, R(S2) + R(A0));
    set_reg(c, A1, R(S5));
    R(A2) = R(S6);
    guest_call(c, 0x8001f680, 0x8001fb60);
L_8001FB60:;
    set_reg(c, V0, R(S3) & 0xf);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001FB84;
    load_half(c, V0, R(S2) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    R(S2) = R(S2) + R(V0);
    guest_branch(c, true);
    goto L_8001FB88;
L_8001FB84:;
    set_reg(c, S2, R(S2) + 0xa);
L_8001FB88:;
    set_reg(c, S4, R(S4) + 0x1);
    set_reg(c, V0, (s32)R(S4) < (s32)R(S7));
    {
        const bool taken = R(V0) != 0;
        R(S3) = (u32)((s32)R(S3) >> 4);
        if (guest_branch(c, taken))
            goto L_8001F8CC;
    }
L_8001FB98:;
    load_word(c, RA, R(SP) + 0x38);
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

bool nc_psx2_8001FBC8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    load_word(c, V1, R(GP) + 0x328);
    set_reg(c, A2, R(V0) << 2);
    store_half(c, R(A1) + 0x4, R(A0));
    set_reg(c, A0, R(A2) + R(V1));
    load_word(c, V0, R(A0));
    guest_nop(c);
    store_word(c, R(A1), R(V0));
    set_reg(c, V0, R(V0) & 0x4000);
    load_word(c, V1, R(A0) + 0x20);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001FC1C;
    load_half(c, V0, R(V1) + 0x4);
    guest_nop(c);
    store_half(c, R(A1) + 0x8, R(V0));
    load_word(c, V0, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) >> 9);
    set_reg(c, V0, R(V0) & 0xf);
    store_half(c, R(A1) + 0xc, R(V0));
L_8001FC1C:;
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001FC64;
    load_signed_half(c, V0, R(V1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x328);
    load_half(c, V1, R(V1));
    set_reg(c, V0, R(A2) + R(V0));
    store_half(c, R(A1) + 0xa, R(V1));
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) >> 13);
    set_reg(c, V0, R(V0) & 0xf);
    store_half(c, R(A1) + 0xe, R(V0));
L_8001FC64:;
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8001FCA8;
    load_word(c, V0, R(GP) + 0x328);
    guest_nop(c);
    set_reg(c, V0, R(A2) + R(V0));
    load_word(c, V1, R(V0) + 0x20);
    guest_nop(c);
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    load_half(c, V0, R(V1));
    guest_nop(c);
    store_half(c, R(A1) + 0x6, R(V0));
L_8001FCA8:;
    guest_return(c);
    return true;
}

bool nc_psx2_8001FCB0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V1, 0);
    set_reg(c, A1, 0);
L_8001FCB8:;
    set_reg(c, AT, guest_hi(0x800818ec));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V0, R(AT) + lo(0x800818ec));
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(A0)))
        goto L_8001FCE0;
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, V0, (s32)R(V1) < 20);
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0xc;
        if (guest_branch(c, taken))
            goto L_8001FCB8;
    }
L_8001FCE0:;
    R(V0) = R(V1);
    guest_return(c);
    return true;
}

bool nc_psx2_8001FCE8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    load_word(c, T2, R(SP) + 0x48);
    load_word(c, T1, R(SP) + 0x4c);
    load_word(c, T4, R(SP) + 0x5c);
    load_half(c, V0, R(SP) + 0x54);
    load_half(c, V1, R(SP) + 0x58);
    set_reg(c, T6, R(A3));
    store_word(c, R(SP) + 0x28, R(S2));
    store_word(c, R(SP) + 0x24, R(S1));
    store_word(c, R(SP) + 0x20, R(S0));
    store_half(c, R(T4) + 0x42, R(V0));
    store_half(c, R(T4) + 0x36, R(V1));
    store_half(c, R(T4) + 0x6a, R(V0));
    store_half(c, R(T4) + 0x5e, R(V1));
    store_half(c, R(T4) + 0x92, R(V0));
    store_half(c, R(T4) + 0x86, R(V1));
    load_signed_half(c, V0, R(A0));
    load_signed_half(c, V1, R(A2));
    load_word(c, T0, R(SP) + 0x50);
    load_word(c, T5, R(SP) + 0x40);
    load_word(c, A3, R(SP) + 0x44);
    load_word(c, S1, R(SP) + 0x60);
    load_word(c, S2, R(SP) + 0x64);
    load_word(c, S0, R(SP) + 0x68);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP), R(V0));
    load_signed_half(c, V0, R(A0) + 0x2);
    load_signed_half(c, V1, R(A2) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x2, R(V0));
    load_signed_half(c, V0, R(A0) + 0x4);
    load_signed_half(c, V1, R(A2) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x4, R(V0));
    load_signed_half(c, V0, R(A0));
    load_signed_half(c, V1, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x8, R(V0));
    load_signed_half(c, V0, R(A0) + 0x2);
    load_signed_half(c, V1, R(A1) + 0x2);
    set_reg(c, T7, R(T4) + 0x28);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0xa, R(V0));
    load_signed_half(c, V0, R(A0) + 0x4);
    load_signed_half(c, V1, R(A1) + 0x4);
    set_reg(c, T8, R(T4) + 0x50);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0xc, R(V0));
    load_signed_half(c, V0, R(A1));
    load_signed_half(c, V1, R(A2));
    set_reg(c, T9, R(T4) + 0x78);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x10, R(V0));
    load_signed_half(c, V0, R(A1) + 0x2);
    load_signed_half(c, V1, R(A2) + 0x2);
    set_reg(c, A0, R(T5));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x12, R(V0));
    load_signed_half(c, V0, R(A1) + 0x4);
    load_signed_half(c, V1, R(A2) + 0x4);
    set_reg(c, A1, R(A3));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V1, R(SP) + 0x8);
    store_half(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(SP) + 0x10);
    gte_write_data(c, 0, MEM_R32(R(SP)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(SP) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(V1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(V1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T4) + 0x14);
    load_word(c, V1, R(T4) + 0x20);
    store_word(c, R(T4) + 0x38, R(T1));
    store_word(c, R(T4) + 0x3c, R(V0));
    store_word(c, R(T4) + 0x70, R(V1));
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x1400006);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x18);
    store_word(c, R(T4) + 0x6c, R(T0));
    store_half(c, R(T4) + 0x40, R(A0));
    store_half(c, R(T4) + 0x74, R(A1));
    MEM_W32(R(V0), gte_read_data(c, 24));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x18);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A0) = R(T4) + 0x20;
        if (guest_branch(c, taken))
            goto L_80020128;
    }
    set_reg(c, V1, R(T4) + 0x14);
    set_reg(c, V0, R(T4) + 0x48);
    MEM_W32(R(A0), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(T4) + 0x58);
    set_reg(c, V1, R(T4) + 0x30);
    set_reg(c, V0, R(T4) + 0x64);
    MEM_W32(R(A0), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(T4) + 0x80);
    set_reg(c, V1, R(T4) + 0x8c);
    set_reg(c, V0, R(T4) + 0x98);
    MEM_W32(R(A0), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T2, R(T2) & 0xff);
    set_reg(c, T1, R(T1) & 0xff);
    set_reg(c, T0, R(T0) & 0xff);
    set_reg(c, V0, R(T2) + R(T0));
    set_reg(c, T3, R(V0) >> 1);
    set_reg(c, V0, R(T3) << 8);
    set_reg(c, V1, R(T3) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T3, R(T3) + R(V0));
    set_reg(c, V0, R(T2) + R(T1));
    store_word(c, R(T4) + 0x1c, R(T3));
    store_word(c, R(T4) + 0x54, R(T3));
    store_word(c, R(T4) + 0x7c, R(T3));
    set_reg(c, T3, R(V0) >> 1);
    set_reg(c, V0, R(T3) << 8);
    set_reg(c, V1, R(T3) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T3, R(T3) + R(V0));
    set_reg(c, V0, R(T1) + R(T0));
    store_word(c, R(T4) + 0x10, R(T3));
    store_word(c, R(T4) + 0x2c, R(T3));
    store_word(c, R(T4) + 0x88, R(T3));
    set_reg(c, T3, R(V0) >> 1);
    set_reg(c, V0, R(T3) << 8);
    set_reg(c, V1, R(T3) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T3, R(T3) + R(V0));
    set_reg(c, A1, R(T6) & 0xff);
    set_reg(c, T0, R(A3) & 0xff);
    set_reg(c, A0, R(A1) + R(T0));
    set_reg(c, A0, (u32)((s32)R(A0) >> 1));
    set_reg(c, V1, R(T6) & 0xff00);
    set_reg(c, A3, R(A3) & 0xff00);
    set_reg(c, V0, R(V1) + R(A3));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, A2, (u32)-256);
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, T2, R(A0) | R(V0));
    set_reg(c, A0, R(T5) & 0xff);
    set_reg(c, A1, R(A1) + R(A0));
    set_reg(c, A1, (u32)((s32)R(A1) >> 1));
    set_reg(c, V0, R(T5) & 0xff00);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V1, R(V1) & R(A2));
    store_half(c, R(T4) + 0x24, R(T2));
    store_half(c, R(T4) + 0x5c, R(T2));
    store_half(c, R(T4) + 0x84, R(T2));
    set_reg(c, T2, R(A1) | R(V1));
    set_reg(c, A0, R(A0) + R(T0));
    set_reg(c, A0, (u32)((s32)R(A0) >> 1));
    set_reg(c, V0, R(V0) + R(A3));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) & R(A2));
    store_half(c, R(T4) + 0x18, R(T2));
    store_half(c, R(T4) + 0x34, R(T2));
    store_half(c, R(T4) + 0x90, R(T2));
    set_reg(c, T2, R(A0) | R(V0));
    set_reg(c, A2, 0x00ff0000);
    set_reg(c, T1, 0x9);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, T0, 0x34);
    set_reg(c, V1, (u32)((s32)R(S1) >> 2));
    set_reg(c, V1, R(V1) & 0x7ff);
    set_reg(c, A0, R(V1) << 2);
    set_reg(c, A3, 0xff000000);
    store_byte(c, R(T4) + 0x3, R(T1));
    store_word(c, R(T4) + 0x44, R(T3));
    store_word(c, R(T4) + 0x60, R(T3));
    store_word(c, R(T4) + 0x94, R(T3));
    store_half(c, R(T4) + 0x4c, R(T2));
    store_half(c, R(T4) + 0x68, R(T2));
    store_half(c, R(T4) + 0x9c, R(T2));
    store_byte(c, R(T4) + 0x7, R(T0));
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, A1, R(T4));
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, A1, R(A1) & R(A3));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, A1, R(A1) | R(V0));
    store_word(c, R(T4), R(A1));
    load_word(c, V0, R(A0));
    store_word(c, R(SP) + 0x18, R(V1));
    set_reg(c, V1, R(T4) & R(A2));
    set_reg(c, A1, (u32)((s32)R(S0) >> 2));
    set_reg(c, A1, R(A1) & 0x7ff);
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
    store_byte(c, R(T4) + 0x2b, R(T1));
    load_word(c, A0, R(T4) + 0x28);
    set_reg(c, V1, (u32)((s32)R(S2) >> 2));
    store_byte(c, R(T4) + 0x2f, R(T0));
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, V1, R(V1) & 0x7ff);
    store_word(c, R(SP) + 0x18, R(V1));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(A3));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, A0, R(A0) | R(V0));
    store_word(c, R(T4) + 0x28, R(A0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(T7) & R(A2));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V0, R(V0) | R(A0));
    set_reg(c, A0, R(A1) << 2);
    store_word(c, R(V1), R(V0));
    store_byte(c, R(T4) + 0x53, R(T1));
    store_byte(c, R(T4) + 0x57, R(T0));
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, V1, R(T4) + 0x50);
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(A3));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(T4) + 0x50, R(V1));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(T8) & R(A2));
    store_word(c, R(SP) + 0x18, R(A1));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
    set_reg(c, A0, R(S1) + R(S0));
    set_reg(c, A0, (u32)((s32)R(A0) >> 3));
    set_reg(c, A0, R(A0) & 0x7ff);
    set_reg(c, A1, R(A0) << 2);
    store_byte(c, R(T4) + 0x7b, R(T1));
    store_byte(c, R(T4) + 0x7f, R(T0));
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, V1, R(T4) + 0x78);
    set_reg(c, A1, R(A1) + R(V0));
    load_word(c, V0, R(A1));
    set_reg(c, V1, R(V1) & R(A3));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V1, R(V1) | R(V0));
    set_reg(c, V0, 0x4);
    store_word(c, R(T4) + 0x78, R(V1));
    load_word(c, V1, R(A1));
    set_reg(c, A2, R(T9) & R(A2));
    store_word(c, R(SP) + 0x18, R(A0));
    set_reg(c, V1, R(V1) & R(A3));
    set_reg(c, V1, R(V1) | R(A2));
    MEM_W32(R(A1), R(V1));
    guest_branch(c, true);
    goto L_8002012C;
L_80020128:;
    set_reg(c, V0, 0);
L_8002012C:;
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80020144(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    load_word(c, T6, R(SP) + 0x68);
    load_word(c, T4, R(SP) + 0x6c);
    load_word(c, T3, R(SP) + 0x70);
    load_word(c, T8, R(SP) + 0x80);
    load_half(c, V0, R(SP) + 0x78);
    load_half(c, V1, R(SP) + 0x7c);
    store_word(c, R(SP) + 0x40, R(FP));
    store_word(c, R(SP) + 0x3c, R(S7));
    store_word(c, R(SP) + 0x38, R(S6));
    store_word(c, R(SP) + 0x34, R(S5));
    store_word(c, R(SP) + 0x30, R(S4));
    store_word(c, R(SP) + 0x2c, R(S3));
    store_word(c, R(SP) + 0x28, R(S2));
    store_word(c, R(SP) + 0x24, R(S1));
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S6, R(T8) + 0x34);
    set_reg(c, S7, R(T8) + 0x68);
    store_half(c, R(T8) + 0x4e, R(V0));
    store_half(c, R(T8) + 0x42, R(V1));
    store_half(c, R(T8) + 0x82, R(V0));
    store_half(c, R(T8) + 0x76, R(V1));
    store_half(c, R(T8) + 0xb6, R(V0));
    store_half(c, R(T8) + 0xaa, R(V1));
    load_signed_half(c, V0, R(A0));
    load_signed_half(c, V1, R(A1));
    load_word(c, T2, R(SP) + 0x74);
    load_signed_half(c, T0, R(A3));
    load_word(c, S5, R(SP) + 0x58);
    load_word(c, T9, R(SP) + 0x5c);
    load_word(c, T5, R(SP) + 0x60);
    load_word(c, S0, R(SP) + 0x64);
    load_word(c, S2, R(SP) + 0x84);
    load_word(c, S4, R(SP) + 0x88);
    load_word(c, S3, R(SP) + 0x8c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(A2));
    load_word(c, S1, R(SP) + 0x90);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(T0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP), R(V0));
    load_signed_half(c, V0, R(A0) + 0x2);
    load_signed_half(c, V1, R(A1) + 0x2);
    set_reg(c, FP, R(T8) + 0x9c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(A2) + 0x2);
    load_signed_half(c, T0, R(A3) + 0x2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(T0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x2, R(V0));
    load_signed_half(c, V0, R(A0) + 0x4);
    load_signed_half(c, V1, R(A1) + 0x4);
    set_reg(c, T1, R(T5));
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(A2) + 0x4);
    load_signed_half(c, T0, R(A3) + 0x4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(T0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, V1, R(T9));
    set_reg(c, T0, R(S0));
    store_half(c, R(SP) + 0x4, R(V0));
    gte_write_data(c, 0, MEM_R32(R(SP)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(SP) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T8) + 0x2c);
    store_half(c, R(T8) + 0x4c, R(V1));
    store_word(c, R(T8) + 0x94, R(V0));
    set_reg(c, V0, R(T8) + 0x2c);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T8) + 0x54);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T8) + 0x70);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T8) + 0xb0);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(A0));
    load_signed_half(c, V1, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP), R(V0));
    load_signed_half(c, V0, R(A0) + 0x2);
    load_signed_half(c, V1, R(A1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x2, R(V0));
    load_signed_half(c, V0, R(A0) + 0x4);
    load_signed_half(c, V1, R(A1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x4, R(V0));
    gte_write_data(c, 0, MEM_R32(R(SP)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(SP) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T8) + 0x14);
    store_half(c, R(T8) + 0x98, R(T0));
    store_word(c, R(T8) + 0x48, R(V0));
    set_reg(c, V0, R(T8) + 0x14);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T8) + 0x3c);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(A1));
    load_signed_half(c, V1, R(A3));
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP), R(V0));
    load_signed_half(c, V0, R(A1) + 0x2);
    load_signed_half(c, V1, R(A3) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x2, R(V0));
    load_signed_half(c, V0, R(A1) + 0x4);
    load_signed_half(c, V1, R(A3) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x4, R(V0));
    load_signed_half(c, V0, R(A2));
    load_signed_half(c, V1, R(A3));
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x8, R(V0));
    load_signed_half(c, V0, R(A2) + 0x2);
    load_signed_half(c, V1, R(A3) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0xa, R(V0));
    load_signed_half(c, V0, R(A2) + 0x4);
    load_signed_half(c, V1, R(A3) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0xc, R(V0));
    load_signed_half(c, V0, R(A0));
    load_signed_half(c, V1, R(A2));
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x10, R(V0));
    load_signed_half(c, V0, R(A0) + 0x2);
    load_signed_half(c, V1, R(A2) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x12, R(V0));
    load_signed_half(c, V0, R(A0) + 0x4);
    load_signed_half(c, V1, R(A2) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V1, R(SP) + 0x8);
    store_half(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(SP) + 0x10);
    gte_write_data(c, 0, MEM_R32(R(SP)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(SP) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(V1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(V1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T8) + 0x20);
    store_half(c, R(T8) + 0xc0, R(T1));
    store_word(c, R(T8) + 0x44, R(T4));
    store_word(c, R(T8) + 0xbc, R(V0));
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x1400006);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x18);
    store_word(c, R(T8) + 0x90, R(T2));
    store_word(c, R(T8) + 0xb8, R(T3));
    MEM_W32(R(V0), gte_read_data(c, 24));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x18);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A0) = R(T8) + 0x60;
        if (guest_branch(c, taken))
            goto L_800207C4;
    }
    set_reg(c, V1, R(T8) + 0x88);
    set_reg(c, V0, R(T8) + 0xa4);
    MEM_W32(R(A0), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(T8) + 0x7c);
    set_reg(c, V1, R(T8) + 0xc8);
    set_reg(c, V0, R(T8) + 0x20);
    MEM_W32(R(A0), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T6, R(T6) & 0xff);
    set_reg(c, T4, R(T4) & 0xff);
    set_reg(c, T3, R(T3) & 0xff);
    set_reg(c, T2, R(T2) & 0xff);
    set_reg(c, A0, R(T6) + R(T4));
    set_reg(c, V0, R(A0) + R(T3));
    set_reg(c, V0, R(V0) + R(T2));
    set_reg(c, T7, R(V0) >> 2);
    set_reg(c, V0, R(T7) << 8);
    set_reg(c, V1, R(T7) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T7, R(T7) + R(V0));
    store_word(c, R(T8) + 0x28, R(T7));
    store_word(c, R(T8) + 0x50, R(T7));
    store_word(c, R(T8) + 0x6c, R(T7));
    store_word(c, R(T8) + 0xac, R(T7));
    set_reg(c, T7, R(A0) >> 1);
    set_reg(c, V0, R(T7) << 8);
    set_reg(c, V1, R(T7) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T7, R(T7) + R(V0));
    set_reg(c, V0, R(T2) + R(T4));
    store_word(c, R(T8) + 0x10, R(T7));
    store_word(c, R(T8) + 0x38, R(T7));
    set_reg(c, T7, R(V0) >> 1);
    set_reg(c, V0, R(T7) << 8);
    set_reg(c, V1, R(T7) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T7, R(T7) + R(V0));
    set_reg(c, V0, R(T2) + R(T3));
    store_word(c, R(T8) + 0x5c, R(T7));
    store_word(c, R(T8) + 0x78, R(T7));
    set_reg(c, T7, R(V0) >> 1);
    set_reg(c, V0, R(T7) << 8);
    set_reg(c, V1, R(T7) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T7, R(T7) + R(V0));
    set_reg(c, V0, R(T6) + R(T3));
    store_word(c, R(T8) + 0x84, R(T7));
    store_word(c, R(T8) + 0xc4, R(T7));
    set_reg(c, T7, R(V0) >> 1);
    set_reg(c, V0, R(T7) << 8);
    set_reg(c, V1, R(T7) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, T7, R(T7) + R(V0));
    set_reg(c, T4, R(S5) & 0xff);
    set_reg(c, T1, R(T9) & 0xff);
    set_reg(c, T2, R(T4) + R(T1));
    set_reg(c, T6, R(T5) & 0xff);
    set_reg(c, A2, R(T2) + R(T6));
    set_reg(c, A3, R(S0) & 0xff);
    set_reg(c, A2, R(A2) + R(A3));
    set_reg(c, A2, (u32)((s32)R(A2) >> 2));
    set_reg(c, T0, R(S5) & 0xff00);
    set_reg(c, V1, R(T9) & 0xff00);
    set_reg(c, A1, R(T0) + R(V1));
    set_reg(c, T5, R(T5) & 0xff00);
    set_reg(c, V0, R(A1) + R(T5));
    set_reg(c, A0, R(S0) & 0xff00);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, T3, (u32)-256);
    set_reg(c, V0, R(V0) & R(T3));
    set_reg(c, V0, R(A2) + R(V0));
    set_reg(c, T2, (u32)((s32)R(T2) >> 1));
    set_reg(c, A1, (u32)((s32)R(A1) >> 1));
    set_reg(c, A1, R(A1) & R(T3));
    store_half(c, R(T8) + 0x30, R(V0));
    store_half(c, R(T8) + 0x58, R(V0));
    store_half(c, R(T8) + 0x74, R(V0));
    store_half(c, R(T8) + 0xb4, R(V0));
    set_reg(c, V0, R(T2) | R(A1));
    set_reg(c, T1, R(T1) + R(A3));
    set_reg(c, T1, (u32)((s32)R(T1) >> 1));
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V1, R(V1) & R(T3));
    store_half(c, R(T8) + 0x18, R(V0));
    store_half(c, R(T8) + 0x40, R(V0));
    set_reg(c, V0, R(T1) | R(V1));
    set_reg(c, A3, R(T6) + R(A3));
    set_reg(c, A3, (u32)((s32)R(A3) >> 1));
    set_reg(c, A0, R(T5) + R(A0));
    set_reg(c, A0, (u32)((s32)R(A0) >> 1));
    set_reg(c, A0, R(A0) & R(T3));
    store_half(c, R(T8) + 0x64, R(V0));
    store_half(c, R(T8) + 0x80, R(V0));
    set_reg(c, V0, R(A3) | R(A0));
    set_reg(c, T4, R(T4) + R(T6));
    set_reg(c, T4, (u32)((s32)R(T4) >> 1));
    set_reg(c, T0, R(T0) + R(T5));
    set_reg(c, T0, (u32)((s32)R(T0) >> 1));
    set_reg(c, T0, R(T0) & R(T3));
    store_half(c, R(T8) + 0x8c, R(V0));
    store_half(c, R(T8) + 0xcc, R(V0));
    set_reg(c, V0, R(T4) | R(T0));
    set_reg(c, A2, 0x00ff0000);
    set_reg(c, T5, 0xc);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, T4, 0x3c);
    set_reg(c, V1, R(S2) << 3);
    set_reg(c, V1, R(S2) + R(V1));
    set_reg(c, T3, R(S4) << 1);
    set_reg(c, T3, R(S4) + R(T3));
    set_reg(c, V1, R(V1) + R(T3));
    set_reg(c, T2, R(S3) << 1);
    set_reg(c, T2, R(S3) + R(T2));
    set_reg(c, V1, R(V1) + R(T2));
    set_reg(c, V1, R(V1) + R(S1));
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    set_reg(c, V1, R(V1) & 0x7ff);
    set_reg(c, A0, R(V1) << 2);
    set_reg(c, A3, 0xff000000);
    set_reg(c, T1, R(S2) << 1);
    set_reg(c, T1, R(S2) + R(T1));
    set_reg(c, T0, R(S1) << 1);
    store_byte(c, R(T8) + 0x3, R(T5));
    store_word(c, R(T8) + 0xa0, R(T7));
    store_word(c, R(T8) + 0x1c, R(T7));
    store_half(c, R(T8) + 0xa8, R(V0));
    store_half(c, R(T8) + 0x24, R(V0));
    store_byte(c, R(T8) + 0x7, R(T4));
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, A1, R(T8));
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, A1, R(A1) & R(A3));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, A1, R(A1) | R(V0));
    store_word(c, R(T8), R(A1));
    load_word(c, V0, R(A0));
    set_reg(c, T0, R(S1) + R(T0));
    store_word(c, R(SP) + 0x18, R(V1));
    set_reg(c, V1, R(T8) & R(A2));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V0, R(V0) | R(V1));
    set_reg(c, V1, R(S4) << 3);
    set_reg(c, V1, R(S4) + R(V1));
    set_reg(c, V1, R(V1) + R(T1));
    set_reg(c, V1, R(V1) + R(T0));
    set_reg(c, V1, R(V1) + R(S3));
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    set_reg(c, V1, R(V1) & 0x7ff);
    store_word(c, R(A0), R(V0));
    set_reg(c, A0, R(V1) << 2);
    store_byte(c, R(T8) + 0x37, R(T5));
    store_byte(c, R(T8) + 0x3b, R(T4));
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, A1, R(T8) + 0x34);
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, A1, R(A1) & R(A3));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, A1, R(A1) | R(V0));
    store_word(c, R(T8) + 0x34, R(A1));
    load_word(c, V0, R(A0));
    store_word(c, R(SP) + 0x18, R(V1));
    set_reg(c, V1, R(S6) & R(A2));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
    set_reg(c, V0, R(S1) << 3);
    set_reg(c, V0, R(S1) + R(V0));
    set_reg(c, V0, R(V0) + R(T2));
    set_reg(c, V0, R(V0) + R(T3));
    set_reg(c, V0, R(V0) + R(S2));
    set_reg(c, V0, (u32)((s32)R(V0) >> 6));
    set_reg(c, V0, R(V0) & 0x7ff);
    set_reg(c, A0, R(V0) << 2);
    store_byte(c, R(T8) + 0x6b, R(T5));
    store_byte(c, R(T8) + 0x6f, R(T4));
    load_word_hi(c, V1, 0x8008f05c);
    load_word(c, A1, R(T8) + 0x68);
    set_reg(c, A0, R(A0) + R(V1));
    load_word(c, V1, R(A0));
    set_reg(c, A1, R(A1) & R(A3));
    set_reg(c, V1, R(V1) & R(A2));
    set_reg(c, A1, R(A1) | R(V1));
    store_word(c, R(T8) + 0x68, R(A1));
    load_word(c, V1, R(A0));
    store_word(c, R(SP) + 0x18, R(V0));
    set_reg(c, V0, R(S7) & R(A2));
    set_reg(c, V1, R(V1) & R(A3));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A0), R(V1));
    set_reg(c, V1, R(S3) << 3);
    set_reg(c, V1, R(S3) + R(V1));
    set_reg(c, V1, R(V1) + R(T0));
    set_reg(c, V1, R(V1) + R(T1));
    set_reg(c, V1, R(V1) + R(S4));
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    set_reg(c, V1, R(V1) & 0x7ff);
    set_reg(c, A1, R(V1) << 2);
    store_byte(c, R(T8) + 0x9f, R(T5));
    store_byte(c, R(T8) + 0xa3, R(T4));
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, A0, R(T8) + 0x9c);
    set_reg(c, A1, R(A1) + R(V0));
    load_word(c, V0, R(A1));
    set_reg(c, A0, R(A0) & R(A3));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, A0, R(A0) | R(V0));
    set_reg(c, V0, 0x4);
    store_word(c, R(T8) + 0x9c, R(A0));
    load_word(c, A0, R(A1));
    set_reg(c, A2, R(FP) & R(A2));
    store_word(c, R(SP) + 0x18, R(V1));
    set_reg(c, A0, R(A0) & R(A3));
    set_reg(c, A0, R(A0) | R(A2));
    MEM_W32(R(A1), R(A0));
    guest_branch(c, true);
    goto L_800207C8;
L_800207C4:;
    set_reg(c, V0, 0);
L_800207C8:;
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

bool nc_psx2_800207F8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word_hi(c, T6, 0x8008f044);
    load_word_hi(c, T3, 0x8008f048);
    set_reg(c, SP, R(SP) - 0x368);
    store_word(c, R(SP) + 0x340, R(S0));
    load_word_hi(c, S0, 0x8008f0ac);
    load_word(c, V0, R(GP) + 0x244);
    store_word(c, R(SP) + 0x364, R(RA));
    store_word(c, R(SP) + 0x360, R(FP));
    store_word(c, R(SP) + 0x35c, R(S7));
    store_word(c, R(SP) + 0x358, R(S6));
    store_word(c, R(SP) + 0x354, R(S5));
    store_word(c, R(SP) + 0x350, R(S4));
    store_word(c, R(SP) + 0x34c, R(S3));
    store_word(c, R(SP) + 0x348, R(S2));
    store_word(c, R(SP) + 0x344, R(S1));
    store_word(c, R(SP) + 0x278, R(T6));
    load_word(c, S7, R(A0) + 0x18);
    guest_nop(c);
    store_word(c, R(SP) + 0x330, R(S7));
    load_signed_half(c, V1, R(V0) + 0xc);
    load_word_hi(c, V0, 0x800d7c08);
    load_word_hi(c, T7, 0x8008f0a8);
    set_reg(c, V0, R(V0) + R(V1));
    {
        const bool taken = R(S7) != 0;
        MEM_W32(R(SP) + 0x280, R(V0));
        if (guest_branch(c, taken))
            goto L_800208B0;
    }
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80021FD0;
L_80020878:;
    set_reg(c, V0, 0x1e);
    store_word_at(c, 0x800d7c18, R(V0));
    set_reg(c, V0, 0x1);
    store_word_at(c, 0x800d7c1c, R(V0));
    guest_branch(c, true);
    goto L_80021FA8;
L_80020898:;
    store_word_at(c, 0x800d7c18, R(V0));
    store_word_at(c, 0x800d7c1c, 0);
    guest_branch(c, true);
    goto L_80021FA8;
L_800208B0:;
    load_word(c, S1, R(A0) + 0x1c);
    store_word(c, R(SP) + 0x270, 0);
    load_half(c, T9, R(S1));
    set_reg(c, S1, R(S1) + 0x2);
    store_half(c, R(SP) + 0x248, R(T9));
    load_half(c, T6, R(S1));
    guest_nop(c);
    store_half(c, R(SP) + 0x250, R(T6));
    load_word(c, V0, R(A0) + 0x4);
    set_reg(c, S1, R(S1) + 0x2);
    set_reg(c, V0, R(V0) & 0xf);
    {
        const bool taken = R(V0) == 0;
        MEM_W16(R(SP) + 0x240, (u16)R(V0));
        if (guest_branch(c, taken))
            goto L_80021FA8;
    }
    set_reg(c, T5, R(SP) + 0x58);
    set_reg(c, S7, R(SP) + 0x228);
    store_word(c, R(SP) + 0x288, R(S7));
    set_reg(c, T8, 0x00ff0000);
    set_reg(c, T8, R(T8) | 0xffff);
L_800208F8:;
    load_word(c, T9, R(SP) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(T9) & 0x7);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T9) & 0x8;
        if (guest_branch(c, taken))
            goto L_80020954;
    }
    load_half(c, T6, R(S1));
    guest_nop(c);
    store_half(c, R(SP) + 0x248, R(T6));
    load_half(c, S7, R(S1) + 0x2);
    {
        const bool taken = R(V0) == 0;
        MEM_W16(R(SP) + 0x250, (u16)R(S7));
        if (guest_branch(c, taken))
            goto L_8002093C;
    }
    load_signed_half(c, V0, R(S1) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    R(S1) = R(S1) + R(V0);
    guest_branch(c, true);
    goto L_80020940;
L_8002093C:;
    set_reg(c, S1, R(S1) + 0xa);
L_80020940:;
    load_word(c, T9, R(SP) + 0x330);
    guest_nop(c);
    set_reg(c, T9, R(T9) >> 4);
    MEM_W32(R(SP) + 0x330, R(T9));
    guest_branch(c, true);
    goto L_80021F90;
L_80020954:;
    load_half(c, T6, R(SP) + 0x248);
    set_reg(c, V1, guest_hi(0x800d7630));
    load_signed_half(c, V1, 0x800d7630);
    load_signed_half(c, A0, R(S1) + 0x4);
    set_reg(c, V0, R(T6) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, 0 - R(V0));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, T6, R(SP) + 0x250);
    set_reg(c, V1, guest_hi(0x800d7634));
    load_signed_half(c, V1, 0x800d7634);
    load_signed_half(c, A0, R(S1) + 0x6);
    set_reg(c, V0, R(T6) << 16);
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) + R(V1));
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(A1) + R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80021F5C;
    load_half(c, T6, R(S1));
    guest_nop(c);
    store_half(c, R(SP) + 0x258, R(T6));
    load_half(c, S7, R(S1) + 0x2);
    set_reg(c, S1, R(S1) + 0xc);
    store_word(c, R(SP) + 0x268, 0);
    store_half(c, R(SP) + 0x260, R(S7));
L_800209C8:;
    load_word(c, T9, R(SP) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(T9) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(T2) = R(S1);
        if (guest_branch(c, taken))
            goto L_80021E14;
    }
    load_half(c, T1, R(S1));
    load_signed_half(c, A1, R(S1) + 0xa);
    set_reg(c, S1, R(S1) + 0xc);
    set_reg(c, T0, R(SP) + 0x68);
    load_half(c, T6, R(SP) + 0x248);
    load_half(c, S7, R(SP) + 0x250);
    set_reg(c, S3, 0);
    store_half(c, R(SP) + 0x58, R(T6));
    {
        const bool taken = R(A1) == 0;
        MEM_W16(R(SP) + 0x5c, (u16)R(S7));
        if (guest_branch(c, taken))
            goto L_80020A2C;
    }
L_80020A04:;
    load_half(c, V0, R(S1));
    set_reg(c, S1, R(S1) + 0x2);
    set_reg(c, S3, R(S3) + 0x1);
    store_half(c, R(T0), R(V0));
    load_half(c, V0, R(S1));
    set_reg(c, S1, R(S1) + 0x2);
    store_half(c, R(T0) + 0x4, R(V0));
    set_reg(c, V0, R(S3) < R(A1));
    {
        const bool taken = R(V0) != 0;
        R(T0) = R(T0) + 0x10;
        if (guest_branch(c, taken))
            goto L_80020A04;
    }
L_80020A2C:;
    set_reg(c, T4, R(A1) + 0x2);
    set_reg(c, V0, R(T1) & 0xff);
    set_reg(c, V1, R(T1) >> 14);
    set_reg(c, V1, R(V1) & 0x1);
    load_half(c, T9, R(SP) + 0x258);
    set_reg(c, A2, R(V0) + R(V1));
    store_half(c, R(T0), R(T9));
    load_half(c, T6, R(SP) + 0x260);
    set_reg(c, V0, R(T1) & 0x8000);
    store_half(c, R(T0) + 0x4, R(T6));
    {
        const bool taken = R(V0) == 0;
        R(T0) = R(T0) + 0x10;
        if (guest_branch(c, taken))
            goto L_80020A60;
    }
    set_reg(c, A2, R(A2) + 0x1);
L_80020A60:;
    {
        const bool taken = R(A2) == 0;
        R(S4) = 0;
        if (guest_branch(c, taken))
            goto L_80020AB4;
    }
    set_reg(c, A0, R(T4));
L_80020A6C:;
    {
        const bool taken = R(A0) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80020A9C;
    }
    set_reg(c, V1, R(T5));
L_80020A78:;
    load_half(c, V0, R(V1));
    set_reg(c, S3, R(S3) + 0x1);
    store_half(c, R(T0), R(V0));
    load_half(c, V0, R(V1) + 0x4);
    set_reg(c, V1, R(V1) + 0x10);
    store_half(c, R(T0) + 0x4, R(V0));
    set_reg(c, V0, R(S3) < R(A0));
    {
        const bool taken = R(V0) != 0;
        R(T0) = R(T0) + 0x10;
        if (guest_branch(c, taken))
            goto L_80020A78;
    }
L_80020A9C:;
    set_reg(c, V0, R(T4) + 0x2);
    set_reg(c, T4, R(V0) + R(A1));
    set_reg(c, S4, R(S4) + 0x1);
    set_reg(c, V0, R(S4) < R(A2));
    if (guest_branch(c, R(V0) != 0))
        goto L_80020A6C;
L_80020AB4:;
    load_half(c, A0, R(T2) + 0x2);
    set_reg(c, V0, R(T1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(T0) = R(SP) + 0x58;
        if (guest_branch(c, taken))
            goto L_80020AE8;
    }
    set_reg(c, V1, R(A1) + 0x2);
    {
        const bool taken = R(V1) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80020AE4;
    }
L_80020AD0:;
    store_half(c, R(T0) + 0x2, R(A0));
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, R(S3) < R(V1));
    {
        const bool taken = R(V0) != 0;
        R(T0) = R(T0) + 0x10;
        if (guest_branch(c, taken))
            goto L_80020AD0;
    }
L_80020AE4:;
    load_half(c, A0, R(T2) + 0x4);
L_80020AE8:;
    load_signed_half(c, A2, R(T2) + 0x8);
    set_reg(c, V0, R(T1) & 0xff);
    set_reg(c, V0, R(V0) + 0x1);
    {
        const bool taken = R(V0) == 0;
        R(S4) = 0;
        if (guest_branch(c, taken))
            goto L_80020B30;
    }
    set_reg(c, V1, R(A1) + 0x2);
    set_reg(c, A3, R(V0));
L_80020B04:;
    {
        const bool taken = R(V1) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80020B20;
    }
L_80020B0C:;
    store_half(c, R(T0) + 0x2, R(A0));
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, R(S3) < R(V1));
    {
        const bool taken = R(V0) != 0;
        R(T0) = R(T0) + 0x10;
        if (guest_branch(c, taken))
            goto L_80020B0C;
    }
L_80020B20:;
    set_reg(c, S4, R(S4) + 0x1);
    set_reg(c, V0, R(S4) < R(A3));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) - R(A2);
        if (guest_branch(c, taken))
            goto L_80020B04;
    }
L_80020B30:;
    set_reg(c, V0, R(T1) & 0x8000);
    if (guest_branch(c, R(V0) == 0))
        goto L_80020B60;
    load_half(c, A0, R(T2) + 0x6);
    set_reg(c, V1, R(A1) + 0x2);
    {
        const bool taken = R(V1) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80020B60;
    }
L_80020B4C:;
    store_half(c, R(T0) + 0x2, R(A0));
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, R(S3) < R(V1));
    {
        const bool taken = R(V0) != 0;
        R(T0) = R(T0) + 0x10;
        if (guest_branch(c, taken))
            goto L_80020B4C;
    }
L_80020B60:;
    load_signed_half(c, S4, R(S1));
    guest_nop(c);
    if (guest_branch(c, R(S4) == 0))
        goto L_80020BB8;
    {
        const bool taken = R(S4) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80020BB4;
    }
    set_reg(c, V1, R(S1) + 0x6);
    set_reg(c, A0, R(T0) + 0x4);
L_80020B80:;
    set_reg(c, S1, R(S1) + 0x6);
    load_half(c, V0, R(V1) - 0x4);
    set_reg(c, S3, R(S3) + 0x1);
    store_half(c, R(T0), R(V0));
    load_half(c, V0, R(V1) - 0x2);
    set_reg(c, T0, R(T0) + 0x10);
    store_half(c, R(A0) - 0x2, R(V0));
    load_half(c, V0, R(V1));
    set_reg(c, V1, R(V1) + 0x6);
    store_half(c, R(A0), R(V0));
    set_reg(c, V0, R(S3) < R(S4));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x10;
        if (guest_branch(c, taken))
            goto L_80020B80;
    }
L_80020BB4:;
    set_reg(c, T4, R(T4) + R(S4));
L_80020BB8:;
    set_reg(c, AT, guest_hi(0x8009e0d8));
    set_reg(c, AT, R(AT) + R(T4));
    load_byte(c, A2, R(AT) + lo(0x8009e0d8));
    set_reg(c, T0, R(SP) + 0x58);
    set_reg(c, T2, R(S1) + 0x4);
    {
        const bool taken = R(A2) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80020DE0;
    }
    set_reg(c, S2, R(SP) + 0x234);
    set_reg(c, T1, R(SP) + 0x84);
L_80020BDC:;
    set_reg(c, V1, R(T0) + 0x10);
    set_reg(c, V0, R(T0) + 0x20);
    gte_write_data(c, 0, MEM_R32(R(T0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(V1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(V1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(T0) + 0x8);
    set_reg(c, V1, R(T0) + 0x18);
    set_reg(c, V0, R(T0) + 0x28);
    MEM_W32(R(A0), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(SP) + 0x22c);
    set_reg(c, V0, R(SP) + 0x230);
    load_word(c, S7, R(SP) + 0x288);
    guest_nop(c);
    MEM_W32(R(S7), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A3, R(SP) + 0x228);
    load_word(c, V0, R(SP) + 0x22c);
    load_word(c, V1, R(SP) + 0x230);
    set_reg(c, A1, 0xff);
    store_half(c, R(T1) - 0x26, R(A3));
    store_half(c, R(T1) - 0x16, R(V0));
    store_half(c, R(T1) - 0x6, R(V1));
    load_byte(c, V0, R(T2));
    load_word(c, T9, R(SP) + 0x280);
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V1, R(V0) + R(T9));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x234, R(V1));
        if (guest_branch(c, taken))
            goto L_80020C78;
    }
    set_reg(c, A1, R(V1));
L_80020C78:;
    set_reg(c, V0, R(A1) << 8);
    set_reg(c, V1, R(A1) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, A0, 0x8008f108);
    set_reg(c, V1, R(A1) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(A3));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x234, R(V1));
        if (guest_branch(c, taken))
            goto L_80020CCC;
    }
    set_reg(c, V0, R(A3) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x228, R(V0));
    gte_write_data(c, 6, MEM_R32(R(S2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 8, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T0) + 0xc);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80020CD0;
L_80020CCC:;
    store_word(c, R(T1) - 0x20, R(V1));
L_80020CD0:;
    load_byte(c, V0, R(T2));
    set_reg(c, T2, R(T2) + 0x1);
    load_word(c, T6, R(SP) + 0x280);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T6));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x234, R(V1));
        if (guest_branch(c, taken))
            goto L_80020CF4;
    }
    set_reg(c, A0, R(V1));
L_80020CF4:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, A3, R(SP) + 0x22c);
    load_word_hi(c, A1, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A1) < (s32)R(A3));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x234, R(V1));
        if (guest_branch(c, taken))
            goto L_80020D4C;
    }
    set_reg(c, V0, R(A3) - R(A1));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x22c, R(V0));
    gte_write_data(c, 6, MEM_R32(R(S2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 8, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T0) + 0x1c);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80020D50;
L_80020D4C:;
    store_word(c, R(T1) - 0x10, R(V1));
L_80020D50:;
    load_byte(c, V0, R(T2));
    set_reg(c, T2, R(T2) + 0x1);
    load_word(c, S7, R(SP) + 0x280);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(S7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x234, R(V1));
        if (guest_branch(c, taken))
            goto L_80020D74;
    }
    set_reg(c, A0, R(V1));
L_80020D74:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, A3, R(SP) + 0x230);
    load_word_hi(c, A1, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A1) < (s32)R(A3));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x234, R(V1));
        if (guest_branch(c, taken))
            goto L_80020DC8;
    }
    set_reg(c, V0, R(A3) - R(A1));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x230, R(V0));
    gte_write_data(c, 6, MEM_R32(R(S2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 8, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(T1), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    R(S3) = R(S3) + 0x3;
    guest_branch(c, true);
    goto L_80020DD0;
L_80020DC8:;
    store_word(c, R(T1), R(V1));
    set_reg(c, S3, R(S3) + 0x3);
L_80020DD0:;
    set_reg(c, T1, R(T1) + 0x30);
    set_reg(c, V0, R(S3) < R(A2));
    {
        const bool taken = R(V0) != 0;
        R(T0) = R(T0) + 0x30;
        if (guest_branch(c, taken))
            goto L_80020BDC;
    }
L_80020DE0:;
    set_reg(c, V0, R(S3) < R(T4));
    if (guest_branch(c, R(V0) == 0))
        goto L_80020EB0;
    set_reg(c, T1, R(SP) + 0x234);
    set_reg(c, A3, R(T0) + 0xc);
L_80020DF4:;
    gte_write_data(c, 0, MEM_R32(R(T0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T0) + 0x8);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T9, R(SP) + 0x288);
    guest_nop(c);
    MEM_W32(R(T9), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A2, R(SP) + 0x228);
    set_reg(c, A1, 0xff);
    store_half(c, R(A3) - 0x6, R(A2));
    load_byte(c, V0, R(T2));
    load_word(c, T6, R(SP) + 0x280);
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V1, R(V0) + R(T6));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x234, R(V1));
        if (guest_branch(c, taken))
            goto L_80020E48;
    }
    set_reg(c, A1, R(V1));
L_80020E48:;
    set_reg(c, V0, R(A1) << 8);
    set_reg(c, V1, R(A1) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, A0, 0x8008f108);
    set_reg(c, V1, R(A1) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(A2));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x234, R(V1));
        if (guest_branch(c, taken))
            goto L_80020E98;
    }
    set_reg(c, V0, R(A2) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x228, R(V0));
    gte_write_data(c, 6, MEM_R32(R(T1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 8, R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(A3), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    R(S3) = R(S3) + 0x1;
    guest_branch(c, true);
    goto L_80020EA0;
L_80020E98:;
    store_word(c, R(A3), R(V1));
    set_reg(c, S3, R(S3) + 0x1);
L_80020EA0:;
    set_reg(c, A3, R(A3) + 0x10);
    set_reg(c, V0, R(S3) < R(T4));
    {
        const bool taken = R(V0) != 0;
        R(T0) = R(T0) + 0x10;
        if (guest_branch(c, taken))
            goto L_80020DF4;
    }
L_80020EB0:;
    load_signed_half(c, V0, R(S1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S1, R(S1) + R(V0));
    load_signed_half(c, S4, R(S1) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(S4) == 0;
        R(T4) = R(S4) & 0xff;
        if (guest_branch(c, taken))
            goto L_800213DC;
    }
    if (guest_branch(c, R(T4) == 0))
        goto L_80021158;
    set_reg(c, S3, 0);
    load_half(c, S2, R(S1) + 0x6);
    load_half(c, S5, R(S1) + 0x8);
    set_reg(c, V1, R(S2) & 0xff00);
    set_reg(c, V0, R(S5) & 0xff);
    set_reg(c, FP, R(V1) | R(V0));
    set_reg(c, V1, R(S2) & 0xff);
    set_reg(c, V0, R(S5) & 0xff00);
    set_reg(c, V1, R(V1) | R(V0));
    {
        const bool taken = R(T4) == 0;
        MEM_W16(R(SP) + 0x338, (u16)R(V1));
        if (guest_branch(c, taken))
            goto L_80021154;
    }
    set_reg(c, S6, R(S1) + 0xc);
L_80020F08:;
    load_half(c, T1, R(S6) + 0x2);
    set_reg(c, V0, (s32)R(T3) < 896);
    {
        const bool taken = R(V0) == 0;
        R(T2) = R(T1) >> 12;
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, V1, R(S6) - 0x2);
    load_half(c, A0, R(S6));
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, T0, R(T5) + R(V0));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 24));
    load_word(c, V0, R(T0) + 0xc);
    set_reg(c, V1, R(V1) << 4);
    store_word(c, R(S0) + 0x4, R(V0));
    load_word(c, V0, R(T0) + 0x8);
    set_reg(c, A1, R(T5) + R(V1));
    store_word(c, R(S0) + 0x8, R(V0));
    set_reg(c, V0, R(A0) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A2, R(T5) + R(V0));
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 24));
    load_word(c, V1, R(A1) + 0x8);
    set_reg(c, A0, R(A0) << 4);
    store_word(c, R(S0) + 0x14, R(V1));
    load_word(c, V0, R(A2) + 0x8);
    set_reg(c, A3, R(T5) + R(A0));
    store_word(c, R(S0) + 0x20, R(V0));
    load_word(c, V0, R(A3) + 0x8);
    set_address(c, V1, 0x800cfb74);
    store_half(c, R(S0) + 0xc, R(S2));
    store_half(c, R(S0) + 0x1a, R(T2));
    store_word(c, R(S0) + 0x2c, R(V0));
    set_reg(c, V0, R(T1) & 0x3ff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T1, R(V0) + R(V1));
    load_half(c, V0, R(T1));
    guest_nop(c);
    store_half(c, R(S0) + 0xe, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    load_signed_half(c, V1, R(A1) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(A2) + 0x6);
    load_signed_half(c, A0, R(A3) + 0x6);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x238, R(V0));
    set_reg(c, V0, (s32)R(V0) < 151);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T3) + 0x4;
        if (guest_branch(c, taken))
            goto L_800210B8;
    }
    set_reg(c, V0, (s32)R(V0) < 896);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T0);
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, S7, R(SP) + 0x338);
    store_word(c, R(SP) + 0x10, R(S2));
    store_word(c, R(SP) + 0x14, R(FP));
    store_word(c, R(SP) + 0x1c, R(S5));
    store_word(c, R(SP) + 0x18, R(S7));
    load_word(c, V0, R(S0) + 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x24, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(A3) + 0xc);
    store_word(c, R(SP) + 0x30, R(T2));
    store_word(c, R(SP) + 0x2c, R(V0));
    load_half(c, V0, R(T1));
    store_word(c, R(SP) + 0x38, R(S0));
    store_word(c, R(SP) + 0x34, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x3c, R(V0));
    load_signed_half(c, V0, R(A1) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x40, R(V0));
    load_signed_half(c, V0, R(A2) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x44, R(V0));
    load_signed_half(c, V0, R(A3) + 0x6);
    store_word(c, R(SP) + 0x318, R(T3));
    store_word(c, R(SP) + 0x31c, R(T4));
    store_word(c, R(SP) + 0x320, R(T5));
    store_word(c, R(SP) + 0x324, R(T7));
    store_word(c, R(SP) + 0x328, R(T8));
    MEM_W32(R(SP) + 0x48, R(V0));
    guest_call(c, 0x80020144, 0x80021080);
    set_reg(c, A2, R(V0));
    set_reg(c, V0, R(A2) << 1);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S0, R(S0) + R(V0));
    load_word(c, T3, R(SP) + 0x318);
    load_word(c, T4, R(SP) + 0x31c);
    load_word(c, T5, R(SP) + 0x320);
    load_word(c, T7, R(SP) + 0x324);
    load_word(c, T8, R(SP) + 0x328);
    R(T3) = R(T3) + R(A2);
    guest_branch(c, true);
    goto L_80021140;
L_800210B8:;
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(S0) + 0x10, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    set_reg(c, T3, R(T3) + 0x1);
    store_word(c, R(S0) + 0x1c, R(V0));
    load_word(c, V1, R(A3) + 0xc);
    set_reg(c, V0, 0xc);
    store_byte(c, R(S0) + 0x3, R(V0));
    load_word(c, A0, R(S0));
    set_reg(c, A1, 0xff000000);
    store_half(c, R(S0) + 0x18, R(FP));
    load_half(c, T9, R(SP) + 0x338);
    set_reg(c, V0, 0x3c);
    store_half(c, R(S0) + 0x30, R(S5));
    store_byte(c, R(S0) + 0x7, R(V0));
    store_half(c, R(S0) + 0x24, R(T9));
    store_word(c, R(S0) + 0x28, R(V1));
    load_word(c, V1, R(SP) + 0x238);
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, V0, R(V0) & R(T8));
    set_reg(c, A0, R(A0) | R(V0));
    store_word(c, R(S0), R(A0));
    set_reg(c, A0, R(S0) & R(T8));
    load_word(c, V0, R(V1));
    set_reg(c, S0, R(S0) + 0x34);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(A0));
    store_word(c, R(V1), R(V0));
L_80021140:;
    set_reg(c, S6, R(S6) + 0x6);
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, R(S3) < R(T4));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x6;
        if (guest_branch(c, taken))
            goto L_80020F08;
    }
L_80021154:;
    set_reg(c, S1, R(S1) + 0x4);
L_80021158:;
    set_reg(c, S4, R(S4) >> 8);
    if (guest_branch(c, R(S4) == 0))
        goto L_800213DC;
    set_reg(c, S3, 0);
    load_half(c, S2, R(S1) + 0x6);
    load_half(c, S5, R(S1) + 0x8);
    set_reg(c, V1, R(S2) & 0xff00);
    set_reg(c, V0, R(S5) & 0xff);
    set_reg(c, FP, R(V1) | R(V0));
    set_reg(c, V1, R(S2) & 0xff);
    set_reg(c, V0, R(S5) & 0xff00);
    set_reg(c, V1, R(V1) | R(V0));
    {
        const bool taken = R(S4) == 0;
        MEM_W16(R(SP) + 0x338, (u16)R(V1));
        if (guest_branch(c, taken))
            goto L_800213D8;
    }
    set_reg(c, S6, R(S1) + 0xc);
L_80021194:;
    load_half(c, T1, R(S6) + 0x2);
    set_reg(c, V0, (s32)R(T3) < 896);
    {
        const bool taken = R(V0) == 0;
        R(T2) = R(T1) >> 12;
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, V1, R(S6) - 0x2);
    load_half(c, A0, R(S6));
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, T0, R(T5) + R(V0));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 24));
    load_word(c, V0, R(T0) + 0xc);
    set_reg(c, V1, R(V1) << 4);
    store_word(c, R(S0) + 0x4, R(V0));
    load_word(c, V0, R(T0) + 0x8);
    set_reg(c, A1, R(T5) + R(V1));
    store_word(c, R(S0) + 0x8, R(V0));
    set_reg(c, V0, R(A0) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A2, R(T5) + R(V0));
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 24));
    load_word(c, V1, R(A1) + 0x8);
    set_reg(c, A0, R(A0) << 4);
    store_word(c, R(S0) + 0x14, R(V1));
    load_word(c, V0, R(A2) + 0x8);
    set_reg(c, A3, R(T5) + R(A0));
    store_word(c, R(S0) + 0x20, R(V0));
    load_word(c, V0, R(A3) + 0x8);
    set_address(c, V1, 0x800cfb74);
    store_half(c, R(S0) + 0xc, R(S2));
    store_half(c, R(S0) + 0x1a, R(T2));
    store_word(c, R(S0) + 0x2c, R(V0));
    set_reg(c, V0, R(T1) & 0x3ff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T1, R(V0) + R(V1));
    load_half(c, V0, R(T1));
    guest_nop(c);
    store_half(c, R(S0) + 0xe, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    load_signed_half(c, V1, R(A1) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(A2) + 0x6);
    load_signed_half(c, A0, R(A3) + 0x6);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x238, R(V0));
    set_reg(c, V0, (s32)R(V0) < 151);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T3) + 0x4;
        if (guest_branch(c, taken))
            goto L_8002133C;
    }
    set_reg(c, V0, (s32)R(V0) < 896);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T0);
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, T6, R(SP) + 0x338);
    store_word(c, R(SP) + 0x10, R(S2));
    store_word(c, R(SP) + 0x14, R(FP));
    store_word(c, R(SP) + 0x1c, R(S5));
    store_word(c, R(SP) + 0x18, R(T6));
    load_word(c, V0, R(S0) + 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x24, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(A3) + 0xc);
    store_word(c, R(SP) + 0x30, R(T2));
    store_word(c, R(SP) + 0x2c, R(V0));
    load_half(c, V0, R(T1));
    store_word(c, R(SP) + 0x38, R(S0));
    store_word(c, R(SP) + 0x34, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x3c, R(V0));
    load_signed_half(c, V0, R(A1) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x40, R(V0));
    load_signed_half(c, V0, R(A2) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x44, R(V0));
    load_signed_half(c, V0, R(A3) + 0x6);
    store_word(c, R(SP) + 0x318, R(T3));
    store_word(c, R(SP) + 0x320, R(T5));
    store_word(c, R(SP) + 0x324, R(T7));
    store_word(c, R(SP) + 0x328, R(T8));
    MEM_W32(R(SP) + 0x48, R(V0));
    guest_call(c, 0x80020144, 0x80021308);
    set_reg(c, A2, R(V0));
    set_reg(c, V0, R(A2) << 1);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S0, R(S0) + R(V0));
    load_word(c, T3, R(SP) + 0x318);
    load_word(c, T5, R(SP) + 0x320);
    load_word(c, T7, R(SP) + 0x324);
    load_word(c, T8, R(SP) + 0x328);
    R(T3) = R(T3) + R(A2);
    guest_branch(c, true);
    goto L_800213C4;
L_8002133C:;
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(S0) + 0x10, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    set_reg(c, T3, R(T3) + 0x1);
    store_word(c, R(S0) + 0x1c, R(V0));
    load_word(c, V1, R(A3) + 0xc);
    set_reg(c, V0, 0xc);
    store_byte(c, R(S0) + 0x3, R(V0));
    load_word(c, A0, R(S0));
    set_reg(c, A1, 0xff000000);
    store_half(c, R(S0) + 0x18, R(FP));
    load_half(c, S7, R(SP) + 0x338);
    set_reg(c, V0, 0x3c);
    store_half(c, R(S0) + 0x30, R(S5));
    store_byte(c, R(S0) + 0x7, R(V0));
    store_half(c, R(S0) + 0x24, R(S7));
    store_word(c, R(S0) + 0x28, R(V1));
    load_word(c, V1, R(SP) + 0x238);
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, V0, R(V0) & R(T8));
    set_reg(c, A0, R(A0) | R(V0));
    store_word(c, R(S0), R(A0));
    set_reg(c, A0, R(S0) & R(T8));
    load_word(c, V0, R(V1));
    set_reg(c, S0, R(S0) + 0x34);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(A0));
    store_word(c, R(V1), R(V0));
L_800213C4:;
    set_reg(c, S6, R(S6) + 0x6);
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, R(S3) < R(S4));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x6;
        if (guest_branch(c, taken))
            goto L_80021194;
    }
L_800213D8:;
    set_reg(c, S1, R(S1) + 0x4);
L_800213DC:;
    load_signed_half(c, S4, R(S1) + 0x6);
    guest_nop(c);
    {
        const bool taken = R(S4) == 0;
        R(T4) = R(S4) & 0xff;
        if (guest_branch(c, taken))
            goto L_80021908;
    }
    if (guest_branch(c, R(T4) == 0))
        goto L_8002167C;
    load_half(c, T1, R(S1) + 0x8);
    guest_nop(c);
    set_reg(c, T2, R(T1) >> 12);
    set_reg(c, V0, R(T1) & 0x3ff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x800cfb74));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, T1, R(AT) + lo(0x800cfb74));
    {
        const bool taken = R(T4) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80021678;
    }
    set_reg(c, S6, R(S1) + 0xc);
L_80021420:;
    load_half(c, S2, R(S6) + 0x2);
    load_half(c, S5, R(S6) + 0x4);
    set_reg(c, V1, R(S2) & 0xff00);
    set_reg(c, V0, R(S5) & 0xff);
    set_reg(c, FP, R(V1) | R(V0));
    set_reg(c, V1, R(S2) & 0xff);
    set_reg(c, V0, R(S5) & 0xff00);
    set_reg(c, V1, R(V1) | R(V0));
    set_reg(c, V0, (s32)R(T3) < 896);
    {
        const bool taken = R(V0) == 0;
        MEM_W16(R(SP) + 0x338, (u16)R(V1));
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, V1, R(S6) - 0x2);
    load_half(c, A0, R(S6));
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, T0, R(T5) + R(V0));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 24));
    load_word(c, V0, R(T0) + 0xc);
    set_reg(c, V1, R(V1) << 4);
    store_word(c, R(S0) + 0x4, R(V0));
    load_word(c, V0, R(T0) + 0x8);
    set_reg(c, A1, R(T5) + R(V1));
    store_word(c, R(S0) + 0x8, R(V0));
    set_reg(c, V0, R(A0) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A2, R(T5) + R(V0));
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 24));
    load_word(c, V1, R(A1) + 0x8);
    set_reg(c, A0, R(A0) << 4);
    store_word(c, R(S0) + 0x14, R(V1));
    load_word(c, V0, R(A2) + 0x8);
    set_reg(c, A3, R(T5) + R(A0));
    store_word(c, R(S0) + 0x20, R(V0));
    load_word(c, V0, R(A3) + 0x8);
    store_half(c, R(S0) + 0xc, R(S2));
    store_half(c, R(S0) + 0x1a, R(T2));
    store_half(c, R(S0) + 0xe, R(T1));
    store_word(c, R(S0) + 0x2c, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    load_signed_half(c, V1, R(A1) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(A2) + 0x6);
    load_signed_half(c, A0, R(A3) + 0x6);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x238, R(V0));
    set_reg(c, V0, (s32)R(V0) < 151);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T3) + 0x4;
        if (guest_branch(c, taken))
            goto L_800215DC;
    }
    set_reg(c, V0, (s32)R(V0) < 896);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T0);
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, T9, R(SP) + 0x338);
    store_word(c, R(SP) + 0x10, R(S2));
    store_word(c, R(SP) + 0x14, R(FP));
    store_word(c, R(SP) + 0x1c, R(S5));
    store_word(c, R(SP) + 0x18, R(T9));
    load_word(c, V0, R(S0) + 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x24, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(A3) + 0xc);
    store_word(c, R(SP) + 0x30, R(T2));
    store_word(c, R(SP) + 0x34, R(T1));
    store_word(c, R(SP) + 0x38, R(S0));
    store_word(c, R(SP) + 0x2c, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x3c, R(V0));
    load_signed_half(c, V0, R(A1) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x40, R(V0));
    load_signed_half(c, V0, R(A2) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x44, R(V0));
    load_signed_half(c, V0, R(A3) + 0x6);
    store_word(c, R(SP) + 0x310, R(T1));
    store_word(c, R(SP) + 0x314, R(T2));
    store_word(c, R(SP) + 0x318, R(T3));
    store_word(c, R(SP) + 0x31c, R(T4));
    store_word(c, R(SP) + 0x320, R(T5));
    store_word(c, R(SP) + 0x324, R(T7));
    store_word(c, R(SP) + 0x328, R(T8));
    MEM_W32(R(SP) + 0x48, R(V0));
    guest_call(c, 0x80020144, 0x8002159c);
    set_reg(c, A2, R(V0));
    set_reg(c, V0, R(A2) << 1);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S0, R(S0) + R(V0));
    load_word(c, T3, R(SP) + 0x318);
    load_word(c, T1, R(SP) + 0x310);
    load_word(c, T2, R(SP) + 0x314);
    load_word(c, T4, R(SP) + 0x31c);
    load_word(c, T5, R(SP) + 0x320);
    load_word(c, T7, R(SP) + 0x324);
    load_word(c, T8, R(SP) + 0x328);
    R(T3) = R(T3) + R(A2);
    guest_branch(c, true);
    goto L_80021664;
L_800215DC:;
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(S0) + 0x10, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    set_reg(c, T3, R(T3) + 0x1);
    store_word(c, R(S0) + 0x1c, R(V0));
    load_word(c, V1, R(A3) + 0xc);
    set_reg(c, V0, 0xc);
    store_byte(c, R(S0) + 0x3, R(V0));
    load_word(c, A0, R(S0));
    set_reg(c, A1, 0xff000000);
    store_half(c, R(S0) + 0x18, R(FP));
    load_half(c, T6, R(SP) + 0x338);
    set_reg(c, V0, 0x3c);
    store_half(c, R(S0) + 0x24, R(T6));
    store_half(c, R(S0) + 0x30, R(S5));
    store_byte(c, R(S0) + 0x7, R(V0));
    store_word(c, R(S0) + 0x28, R(V1));
    load_word(c, V1, R(SP) + 0x238);
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, V0, R(V0) & R(T8));
    set_reg(c, A0, R(A0) | R(V0));
    store_word(c, R(S0), R(A0));
    set_reg(c, A0, R(S0) & R(T8));
    load_word(c, V0, R(V1));
    set_reg(c, S0, R(S0) + 0x34);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(A0));
    store_word(c, R(V1), R(V0));
L_80021664:;
    set_reg(c, S6, R(S6) + 0x8);
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, R(S3) < R(T4));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x8;
        if (guest_branch(c, taken))
            goto L_80021420;
    }
L_80021678:;
    set_reg(c, S1, R(S1) + 0x2);
L_8002167C:;
    set_reg(c, S4, R(S4) >> 8);
    if (guest_branch(c, R(S4) == 0))
        goto L_80021908;
    load_half(c, T1, R(S1) + 0x8);
    guest_nop(c);
    set_reg(c, T2, R(T1) >> 12);
    set_reg(c, V0, R(T1) & 0x3ff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x800cfb74));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, T1, R(AT) + lo(0x800cfb74));
    {
        const bool taken = R(S4) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80021904;
    }
    set_reg(c, S6, R(S1) + 0xc);
L_800216B4:;
    load_half(c, S2, R(S6) + 0x2);
    load_half(c, S5, R(S6) + 0x4);
    set_reg(c, V1, R(S2) & 0xff00);
    set_reg(c, V0, R(S5) & 0xff);
    set_reg(c, FP, R(V1) | R(V0));
    set_reg(c, V1, R(S2) & 0xff);
    set_reg(c, V0, R(S5) & 0xff00);
    set_reg(c, V1, R(V1) | R(V0));
    set_reg(c, V0, (s32)R(T3) < 896);
    {
        const bool taken = R(V0) == 0;
        MEM_W16(R(SP) + 0x338, (u16)R(V1));
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, V1, R(S6) - 0x2);
    load_half(c, A0, R(S6));
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, T0, R(T5) + R(V0));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 24));
    load_word(c, V0, R(T0) + 0xc);
    set_reg(c, V1, R(V1) << 4);
    store_word(c, R(S0) + 0x4, R(V0));
    load_word(c, V0, R(T0) + 0x8);
    set_reg(c, A1, R(T5) + R(V1));
    store_word(c, R(S0) + 0x8, R(V0));
    set_reg(c, V0, R(A0) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A2, R(T5) + R(V0));
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 24));
    load_word(c, V1, R(A1) + 0x8);
    set_reg(c, A0, R(A0) << 4);
    store_word(c, R(S0) + 0x14, R(V1));
    load_word(c, V0, R(A2) + 0x8);
    set_reg(c, A3, R(T5) + R(A0));
    store_word(c, R(S0) + 0x20, R(V0));
    load_word(c, V0, R(A3) + 0x8);
    store_half(c, R(S0) + 0xc, R(S2));
    store_half(c, R(S0) + 0x1a, R(T2));
    store_half(c, R(S0) + 0xe, R(T1));
    store_word(c, R(S0) + 0x2c, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    load_signed_half(c, V1, R(A1) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(A2) + 0x6);
    load_signed_half(c, A0, R(A3) + 0x6);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x238, R(V0));
    set_reg(c, V0, (s32)R(V0) < 151);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T3) + 0x4;
        if (guest_branch(c, taken))
            goto L_80021868;
    }
    set_reg(c, V0, (s32)R(V0) < 896);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T0);
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, S7, R(SP) + 0x338);
    store_word(c, R(SP) + 0x10, R(S2));
    store_word(c, R(SP) + 0x14, R(FP));
    store_word(c, R(SP) + 0x1c, R(S5));
    store_word(c, R(SP) + 0x18, R(S7));
    load_word(c, V0, R(S0) + 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x24, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(A3) + 0xc);
    store_word(c, R(SP) + 0x30, R(T2));
    store_word(c, R(SP) + 0x34, R(T1));
    store_word(c, R(SP) + 0x38, R(S0));
    store_word(c, R(SP) + 0x2c, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x3c, R(V0));
    load_signed_half(c, V0, R(A1) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x40, R(V0));
    load_signed_half(c, V0, R(A2) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x44, R(V0));
    load_signed_half(c, V0, R(A3) + 0x6);
    store_word(c, R(SP) + 0x310, R(T1));
    store_word(c, R(SP) + 0x314, R(T2));
    store_word(c, R(SP) + 0x318, R(T3));
    store_word(c, R(SP) + 0x320, R(T5));
    store_word(c, R(SP) + 0x324, R(T7));
    store_word(c, R(SP) + 0x328, R(T8));
    MEM_W32(R(SP) + 0x48, R(V0));
    guest_call(c, 0x80020144, 0x8002182c);
    set_reg(c, A2, R(V0));
    set_reg(c, V0, R(A2) << 1);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S0, R(S0) + R(V0));
    load_word(c, T3, R(SP) + 0x318);
    load_word(c, T1, R(SP) + 0x310);
    load_word(c, T2, R(SP) + 0x314);
    load_word(c, T5, R(SP) + 0x320);
    load_word(c, T7, R(SP) + 0x324);
    load_word(c, T8, R(SP) + 0x328);
    R(T3) = R(T3) + R(A2);
    guest_branch(c, true);
    goto L_800218F0;
L_80021868:;
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(S0) + 0x10, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    set_reg(c, T3, R(T3) + 0x1);
    store_word(c, R(S0) + 0x1c, R(V0));
    load_word(c, V1, R(A3) + 0xc);
    set_reg(c, V0, 0xc);
    store_byte(c, R(S0) + 0x3, R(V0));
    load_word(c, A0, R(S0));
    set_reg(c, A1, 0xff000000);
    store_half(c, R(S0) + 0x18, R(FP));
    load_half(c, T9, R(SP) + 0x338);
    set_reg(c, V0, 0x3c);
    store_half(c, R(S0) + 0x24, R(T9));
    store_half(c, R(S0) + 0x30, R(S5));
    store_byte(c, R(S0) + 0x7, R(V0));
    store_word(c, R(S0) + 0x28, R(V1));
    load_word(c, V1, R(SP) + 0x238);
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, V0, R(V0) & R(T8));
    set_reg(c, A0, R(A0) | R(V0));
    store_word(c, R(S0), R(A0));
    set_reg(c, A0, R(S0) & R(T8));
    load_word(c, V0, R(V1));
    set_reg(c, S0, R(S0) + 0x34);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(A0));
    store_word(c, R(V1), R(V0));
L_800218F0:;
    set_reg(c, S6, R(S6) + 0x8);
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, R(S3) < R(S4));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x8;
        if (guest_branch(c, taken))
            goto L_800216B4;
    }
L_80021904:;
    set_reg(c, S1, R(S1) + 0x2);
L_80021908:;
    load_signed_half(c, S4, R(S1) + 0x8);
    guest_nop(c);
    if (guest_branch(c, R(S4) == 0))
        goto L_80021B9C;
    {
        const bool taken = R(S4) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80021B9C;
    }
    set_reg(c, S2, R(S1) + 0x16);
L_80021924:;
    load_half(c, T1, R(S2) - 0x8);
    set_reg(c, V0, (s32)R(T3) < 896);
    {
        const bool taken = R(V0) == 0;
        R(T2) = R(T1) >> 12;
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, V1, R(S2) - 0xc);
    load_half(c, A0, R(S2) - 0xa);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, T0, R(T5) + R(V0));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 24));
    load_word(c, V0, R(T0) + 0xc);
    set_reg(c, V1, R(V1) << 4);
    store_word(c, R(S0) + 0x4, R(V0));
    load_word(c, V0, R(T0) + 0x8);
    set_reg(c, A1, R(T5) + R(V1));
    store_word(c, R(S0) + 0x8, R(V0));
    set_reg(c, V0, R(A0) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A2, R(T5) + R(V0));
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 24));
    load_word(c, V1, R(A1) + 0x8);
    set_reg(c, A0, R(A0) << 4);
    store_word(c, R(S0) + 0x14, R(V1));
    load_word(c, V0, R(A2) + 0x8);
    set_reg(c, A3, R(T5) + R(A0));
    store_word(c, R(S0) + 0x20, R(V0));
    load_word(c, V0, R(A3) + 0x8);
    guest_nop(c);
    store_word(c, R(S0) + 0x2c, R(V0));
    load_half(c, V0, R(S2) - 0x6);
    set_address(c, V1, 0x800cfb74);
    store_half(c, R(S0) + 0x1a, R(T2));
    store_half(c, R(S0) + 0xc, R(V0));
    set_reg(c, V0, R(T1) & 0x3ff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T1, R(V0) + R(V1));
    load_half(c, V0, R(T1));
    guest_nop(c);
    store_half(c, R(S0) + 0xe, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    load_signed_half(c, V1, R(A1) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(A2) + 0x6);
    load_signed_half(c, A0, R(A3) + 0x6);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x238, R(V0));
    set_reg(c, V0, (s32)R(V0) < 151);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T3) + 0x4;
        if (guest_branch(c, taken))
            goto L_80021AF0;
    }
    set_reg(c, V0, (s32)R(V0) < 896);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T0);
        if (guest_branch(c, taken))
            goto L_80020878;
    }
    load_half(c, V0, R(S2) - 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x10, R(V0));
    load_half(c, V0, R(S2) - 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x14, R(V0));
    load_half(c, V0, R(S2) - 0x2);
    guest_nop(c);
    store_word(c, R(SP) + 0x18, R(V0));
    load_half(c, V0, R(S2));
    guest_nop(c);
    store_word(c, R(SP) + 0x1c, R(V0));
    load_word(c, V0, R(S0) + 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x24, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(A3) + 0xc);
    store_word(c, R(SP) + 0x30, R(T2));
    store_word(c, R(SP) + 0x2c, R(V0));
    load_half(c, V0, R(T1));
    store_word(c, R(SP) + 0x38, R(S0));
    store_word(c, R(SP) + 0x34, R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x3c, R(V0));
    load_signed_half(c, V0, R(A1) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x40, R(V0));
    load_signed_half(c, V0, R(A2) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x44, R(V0));
    load_signed_half(c, V0, R(A3) + 0x6);
    store_word(c, R(SP) + 0x318, R(T3));
    store_word(c, R(SP) + 0x320, R(T5));
    store_word(c, R(SP) + 0x324, R(T7));
    store_word(c, R(SP) + 0x328, R(T8));
    MEM_W32(R(SP) + 0x48, R(V0));
    guest_call(c, 0x80020144, 0x80021abc);
    set_reg(c, A2, R(V0));
    set_reg(c, V0, R(A2) << 1);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S0, R(S0) + R(V0));
    load_word(c, T3, R(SP) + 0x318);
    load_word(c, T5, R(SP) + 0x320);
    load_word(c, T7, R(SP) + 0x324);
    load_word(c, T8, R(SP) + 0x328);
    R(T3) = R(T3) + R(A2);
    guest_branch(c, true);
    goto L_80021B88;
L_80021AF0:;
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(S0) + 0x10, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    guest_nop(c);
    store_word(c, R(S0) + 0x1c, R(V0));
    load_word(c, V0, R(A3) + 0xc);
    guest_nop(c);
    store_word(c, R(S0) + 0x28, R(V0));
    load_half(c, V0, R(S2) - 0x4);
    set_reg(c, T3, R(T3) + 0x1);
    store_half(c, R(S0) + 0x18, R(V0));
    load_half(c, V0, R(S2) - 0x2);
    set_reg(c, A1, 0xff000000);
    store_half(c, R(S0) + 0x24, R(V0));
    load_half(c, V1, R(S2));
    set_reg(c, V0, 0xc);
    store_byte(c, R(S0) + 0x3, R(V0));
    load_word(c, A0, R(S0));
    set_reg(c, V0, 0x3c);
    store_byte(c, R(S0) + 0x7, R(V0));
    store_half(c, R(S0) + 0x30, R(V1));
    load_word(c, V1, R(SP) + 0x238);
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, V0, R(V0) & R(T8));
    set_reg(c, A0, R(A0) | R(V0));
    store_word(c, R(S0), R(A0));
    set_reg(c, A0, R(S0) & R(T8));
    load_word(c, V0, R(V1));
    set_reg(c, S0, R(S0) + 0x34);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(A0));
    store_word(c, R(V1), R(V0));
L_80021B88:;
    set_reg(c, S2, R(S2) + 0xe);
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, R(S3) < R(S4));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0xe;
        if (guest_branch(c, taken))
            goto L_80021924;
    }
L_80021B9C:;
    load_signed_half(c, S4, R(S1) + 0xa);
    guest_nop(c);
    if (guest_branch(c, R(S4) == 0))
        goto L_80021F20;
    {
        const bool taken = R(S4) == 0;
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80021F20;
    }
    set_reg(c, S5, 0xff000000);
    set_reg(c, S2, R(S1) + 0x16);
L_80021BBC:;
    load_word(c, T6, R(SP) + 0x278);
    load_half(c, T1, R(S2) - 0x6);
    set_reg(c, V0, (s32)R(T6) < 768);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1e;
        if (guest_branch(c, taken))
            goto L_80020898;
    }
    load_half(c, V1, R(S2) - 0xa);
    load_signed_half(c, A0, R(S2) - 0x8);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, T0, R(T5) + R(V0));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 24));
    set_reg(c, V1, R(V1) << 4);
    load_word(c, V0, R(T0) + 0xc);
    set_reg(c, A1, R(T5) + R(V1));
    store_word(c, R(T7) + 0x4, R(V0));
    load_word(c, V0, R(T0) + 0x8);
    set_reg(c, A0, R(A0) << 4);
    store_word(c, R(T7) + 0x8, R(V0));
    load_word(c, V0, R(A1) + 0x8);
    set_reg(c, A2, R(T5) + R(A0));
    store_word(c, R(T7) + 0x14, R(V0));
    load_word(c, V0, R(A2) + 0x8);
    guest_nop(c);
    store_word(c, R(T7) + 0x20, R(V0));
    load_half(c, V0, R(S2) - 0x4);
    guest_nop(c);
    store_half(c, R(T7) + 0xc, R(V0));
    load_half(c, S7, R(T0) + 0x6);
    load_half(c, T9, R(A1) + 0x6);
    load_half(c, T6, R(A2) + 0x6);
    gte_write_data(c, 17, R(S7));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 18, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 19, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x158002d);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(T1) >> 12);
    set_reg(c, V0, R(T1) & 0x3ff);
    set_address(c, V1, 0x800cfb74);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, R(V0) + R(V1));
    store_half(c, R(T7) + 0x1a, R(A0));
    load_half(c, V0, R(V1));
    guest_nop(c);
    store_half(c, R(T7) + 0xe, R(V0));
    set_reg(c, V0, R(SP) + 0x238);
    R(T4) = gte_read_data(c, 19);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    store_word(c, R(V0), R(T4));
    load_word(c, V0, R(SP) + 0x238);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x238, R(V0));
    set_reg(c, V0, (s32)R(V0) < 151);
    if (guest_branch(c, R(V0) == 0))
        goto L_80021D70;
    load_word(c, S7, R(SP) + 0x278);
    guest_nop(c);
    set_reg(c, V0, R(S7) + 0x4);
    set_reg(c, V0, (s32)R(V0) < 768);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1e;
        if (guest_branch(c, taken))
            goto L_80020898;
    }
    load_half(c, V0, R(S2) - 0x2);
    load_half(c, A3, R(S2) - 0x4);
    store_word(c, R(SP) + 0x10, R(V0));
    load_half(c, V0, R(S2));
    guest_nop(c);
    store_word(c, R(SP) + 0x14, R(V0));
    load_word(c, V0, R(T7) + 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x18, R(V0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x1c, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    store_word(c, R(SP) + 0x24, R(A0));
    store_word(c, R(SP) + 0x20, R(V0));
    load_half(c, V0, R(V1));
    set_reg(c, A0, R(T0));
    store_word(c, R(SP) + 0x2c, R(T7));
    store_word(c, R(SP) + 0x28, R(V0));
    load_signed_half(c, V0, R(A0) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x30, R(V0));
    load_signed_half(c, V0, R(A1) + 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x34, R(V0));
    load_signed_half(c, V0, R(A2) + 0x6);
    store_word(c, R(SP) + 0x318, R(T3));
    store_word(c, R(SP) + 0x320, R(T5));
    store_word(c, R(SP) + 0x324, R(T7));
    store_word(c, R(SP) + 0x328, R(T8));
    MEM_W32(R(SP) + 0x38, R(V0));
    guest_call(c, 0x8001fce8, 0x80021d40);
    set_reg(c, A2, R(V0));
    set_reg(c, V0, R(A2) << 2);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) << 3);
    load_word(c, T7, R(SP) + 0x324);
    load_word(c, T3, R(SP) + 0x318);
    load_word(c, T5, R(SP) + 0x320);
    load_word(c, T8, R(SP) + 0x328);
    set_reg(c, S7, R(S7) + R(A2));
    store_word(c, R(SP) + 0x278, R(S7));
    R(T7) = R(T7) + R(V0);
    guest_branch(c, true);
    goto L_80021DF8;
L_80021D70:;
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(T7) + 0x10, R(V0));
    load_word(c, V0, R(A2) + 0xc);
    guest_nop(c);
    store_word(c, R(T7) + 0x1c, R(V0));
    load_word(c, T9, R(SP) + 0x278);
    load_half(c, V0, R(S2) - 0x2);
    set_reg(c, T9, R(T9) + 0x1);
    store_word(c, R(SP) + 0x278, R(T9));
    store_half(c, R(T7) + 0x18, R(V0));
    load_half(c, V1, R(S2));
    set_reg(c, V0, 0x9);
    store_byte(c, R(T7) + 0x3, R(V0));
    load_word(c, A0, R(T7));
    set_reg(c, V0, 0x34);
    store_byte(c, R(T7) + 0x7, R(V0));
    store_half(c, R(T7) + 0x24, R(V1));
    load_word(c, V1, R(SP) + 0x238);
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(S5));
    set_reg(c, V0, R(V0) & R(T8));
    set_reg(c, A0, R(A0) | R(V0));
    store_word(c, R(T7), R(A0));
    set_reg(c, A0, R(T7) & R(T8));
    load_word(c, V0, R(V1));
    set_reg(c, T7, R(T7) + 0x28);
    set_reg(c, V0, R(V0) & R(S5));
    set_reg(c, V0, R(V0) | R(A0));
    store_word(c, R(V1), R(V0));
L_80021DF8:;
    set_reg(c, S2, R(S2) + 0xc);
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, R(S3) < R(S4));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0xc;
        if (guest_branch(c, taken))
            goto L_80021BBC;
    }
    R(S1) = R(S1) + 0xc;
    guest_branch(c, true);
    goto L_80021F24;
L_80021E14:;
    load_word(c, T6, R(SP) + 0x268);
    guest_nop(c);
    set_reg(c, V0, R(T6) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80021F24;
    load_word(c, S7, R(SP) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(S7) & 0x4);
    if (guest_branch(c, R(V0) == 0))
        goto L_80021F24;
    load_signed_half(c, V0, R(S1) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S1, R(S1) + R(V0));
    set_reg(c, S1, R(S1) + 0xc);
    load_signed_half(c, V1, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S1, R(S1) + R(V0));
    load_signed_half(c, V0, R(S1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S1, R(S1) + R(V0));
    load_signed_half(c, S4, R(S1) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(S4) == 0;
        R(V1) = R(S4) & 0xff;
        if (guest_branch(c, taken))
            goto L_80021EBC;
    }
    {
        const bool taken = R(V1) == 0;
        R(V0) = R(V1) << 1;
        if (guest_branch(c, taken))
            goto L_80021EA0;
    }
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0x4);
    set_reg(c, S1, R(S1) + R(V0));
L_80021EA0:;
    set_reg(c, V1, R(S4) >> 8);
    {
        const bool taken = R(V1) == 0;
        R(V0) = R(V1) << 1;
        if (guest_branch(c, taken))
            goto L_80021EBC;
    }
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0x4);
    set_reg(c, S1, R(S1) + R(V0));
L_80021EBC:;
    load_signed_half(c, S4, R(S1) + 0x6);
    guest_nop(c);
    {
        const bool taken = R(S4) == 0;
        R(V0) = R(S4) & 0xff;
        if (guest_branch(c, taken))
            goto L_80021EF0;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 3;
        if (guest_branch(c, taken))
            goto L_80021EDC;
    }
    set_reg(c, V0, R(V0) + 0x2);
    set_reg(c, S1, R(S1) + R(V0));
L_80021EDC:;
    set_reg(c, V0, R(S4) >> 8);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 3;
        if (guest_branch(c, taken))
            goto L_80021EF0;
    }
    set_reg(c, V0, R(V0) + 0x2);
    set_reg(c, S1, R(S1) + R(V0));
L_80021EF0:;
    load_signed_half(c, V1, R(S1) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S1, R(S1) + R(V0));
    load_signed_half(c, V1, R(S1) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S1, R(S1) + R(V0));
L_80021F20:;
    set_reg(c, S1, R(S1) + 0xc);
L_80021F24:;
    load_word(c, T9, R(SP) + 0x330);
    load_word(c, T6, R(SP) + 0x268);
    set_reg(c, T9, R(T9) >> 1);
    set_reg(c, T6, R(T6) + 0x1);
    set_reg(c, V0, R(T6) < 0x3u);
    store_word(c, R(SP) + 0x330, R(T9));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x268, R(T6));
        if (guest_branch(c, taken))
            goto L_800209C8;
    }
    load_half(c, S7, R(SP) + 0x258);
    set_reg(c, T9, R(T9) >> 1);
    store_word(c, R(SP) + 0x330, R(T9));
    load_half(c, T9, R(SP) + 0x260);
    MEM_W16(R(SP) + 0x248, (u16)R(S7));
    guest_branch(c, true);
    goto L_80021F8C;
L_80021F5C:;
    load_word(c, T6, R(SP) + 0x330);
    guest_nop(c);
    set_reg(c, T6, R(T6) >> 4);
    store_word(c, R(SP) + 0x330, R(T6));
    load_half(c, S7, R(S1));
    guest_nop(c);
    store_half(c, R(SP) + 0x248, R(S7));
    load_signed_half(c, V0, R(S1) + 0xa);
    load_half(c, T9, R(S1) + 0x2);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    set_reg(c, S1, R(S1) + R(V0));
L_80021F8C:;
    store_half(c, R(SP) + 0x250, R(T9));
L_80021F90:;
    load_word(c, T6, R(SP) + 0x270);
    load_half(c, S7, R(SP) + 0x240);
    set_reg(c, T6, R(T6) + 0x1);
    set_reg(c, V0, R(T6) < R(S7));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x270, R(T6));
        if (guest_branch(c, taken))
            goto L_800208F8;
    }
L_80021FA8:;
    load_word(c, T9, R(SP) + 0x278);
    set_reg(c, V0, 0x1);
    store_word_at(c, 0x8008f0ac, R(S0));
    store_word_at(c, 0x8008f0a8, R(T7));
    store_word_at(c, 0x8008f048, R(T3));
    store_word_at(c, 0x8008f044, R(T9));
L_80021FD0:;
    load_word(c, RA, R(SP) + 0x364);
    load_word(c, FP, R(SP) + 0x360);
    load_word(c, S7, R(SP) + 0x35c);
    load_word(c, S6, R(SP) + 0x358);
    load_word(c, S5, R(SP) + 0x354);
    load_word(c, S4, R(SP) + 0x350);
    load_word(c, S3, R(SP) + 0x34c);
    load_word(c, S2, R(SP) + 0x348);
    load_word(c, S1, R(SP) + 0x344);
    load_word(c, S0, R(SP) + 0x340);
    set_reg(c, SP, R(SP) + 0x368);
    guest_return(c);
    return true;
}

bool nc_psx2_80022004(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word_hi(c, T6, 0x8008f044);
    set_reg(c, SP, R(SP) - 0x208);
    store_word(c, R(SP) + 0x200, R(FP));
    load_word_hi(c, FP, 0x8008f048);
    store_word(c, R(SP) + 0x1ec, R(S3));
    load_word_hi(c, S3, 0x8008f0ac);
    load_word(c, V0, R(GP) + 0x244);
    store_word(c, R(SP) + 0x1f0, R(S4));
    load_word_hi(c, S4, 0x8008f0a8);
    store_word(c, R(SP) + 0x204, R(RA));
    store_word(c, R(SP) + 0x1fc, R(S7));
    store_word(c, R(SP) + 0x1f8, R(S6));
    store_word(c, R(SP) + 0x1f4, R(S5));
    store_word(c, R(SP) + 0x1e8, R(S2));
    store_word(c, R(SP) + 0x1e4, R(S1));
    store_word(c, R(SP) + 0x1e0, R(S0));
    load_signed_half(c, V1, R(V0) + 0xc);
    load_word_hi(c, V0, 0x800d7c08);
    load_word(c, A1, R(A0));
    set_reg(c, T7, R(V0) + R(V1));
    set_reg(c, V0, R(A1) & 0x1000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x00800000;
        if (guest_branch(c, taken))
            goto L_80022ADC;
    }
    set_reg(c, V0, R(A1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) & 0x100;
        if (guest_branch(c, taken))
            goto L_80022ADC;
    }
    load_word(c, S2, R(A0) + 0x20);
    guest_nop(c);
    load_half(c, V0, R(S2) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S2, R(S2) + R(V0));
    load_half(c, A0, R(S2));
    {
        const bool taken = R(A1) != 0;
        R(S2) = R(S2) + 0x2;
        if (guest_branch(c, taken))
            goto L_800220C0;
    }
    set_reg(c, V1, guest_hi(0x800d7632));
    load_signed_half(c, V1, 0x800d7632);
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80022ADC;
L_800220C0:;
    load_half(c, S7, R(S2));
    guest_nop(c);
    if (guest_branch(c, R(S7) == 0))
        goto L_80022ABC;
    {
        const bool taken = R(A1) == 0;
        R(S2) = R(S2) + 0x2;
        if (guest_branch(c, taken))
            goto L_80022180;
    }
    set_reg(c, V1, R(S7) << 1);
    set_reg(c, V0, R(V1) + 0x4);
    set_reg(c, V0, R(S2) + R(V0));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A1, R(V0) + 0x2);
    {
        const bool taken = R(S7) == 0;
        R(S5) = 0;
        if (guest_branch(c, taken))
            goto L_800221D8;
    }
    set_reg(c, V1, R(SP) + 0x40);
    set_reg(c, A0, R(S2) + 0x4);
L_80022100:;
    load_half(c, V0, R(S2));
    set_reg(c, S2, R(S2) + 0x6);
    store_half(c, R(V1), R(V0));
    load_half(c, V0, R(A0) - 0x2);
    set_reg(c, S5, R(S5) + 0x1);
    store_half(c, R(V1) + 0x4, R(V0));
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 0x6);
    store_half(c, R(V1) + 0x2, R(V0));
    load_byte(c, V0, R(A1));
    set_reg(c, A1, R(A1) + 0x1);
    store_half(c, R(V1) + 0x6, R(V0));
    set_reg(c, V0, R(S5) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_80022100;
    }
    guest_branch(c, true);
    goto L_800221D8;
L_80022144:;
    set_reg(c, V0, 0x1e);
L_80022148:;
    store_word_at(c, 0x800d7c18, R(V0));
    store_word_at(c, 0x800d7c1c, 0);
    guest_branch(c, true);
    goto L_80022ABC;
L_80022160:;
    set_reg(c, V0, 0x1e);
L_80022164:;
    store_word_at(c, 0x800d7c18, R(V0));
    set_reg(c, V0, 0x1);
    store_word_at(c, 0x800d7c1c, R(V0));
    guest_branch(c, true);
    goto L_80022ABC;
L_80022180:;
    set_reg(c, A0, 0 - R(A0));
    set_reg(c, V1, R(S7) << 1);
    set_reg(c, V0, R(V1) + 0x4);
    set_reg(c, V0, R(S2) + R(V0));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A1, R(V0) + 0x2);
    {
        const bool taken = R(S7) == 0;
        R(S5) = 0;
        if (guest_branch(c, taken))
            goto L_800221D8;
    }
    set_reg(c, V1, R(SP) + 0x40);
L_800221A4:;
    load_half(c, V0, R(S2));
    set_reg(c, S5, R(S5) + 0x1);
    store_half(c, R(V1), R(V0));
    load_half(c, V0, R(S2) + 0x2);
    set_reg(c, S2, R(S2) + 0x4);
    store_half(c, R(V1) + 0x2, R(A0));
    store_half(c, R(V1) + 0x4, R(V0));
    load_byte(c, V0, R(A1));
    set_reg(c, A1, R(A1) + 0x1);
    store_half(c, R(V1) + 0x6, R(V0));
    set_reg(c, V0, R(S5) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_800221A4;
    }
L_800221D8:;
    load_half(c, T9, R(S2) + 0x2);
    set_reg(c, S5, 0);
    set_reg(c, V1, R(T9) & 0x3ff);
    store_half(c, R(SP) + 0x1a0, R(T9));
    set_reg(c, T9, R(T9) >> 12);
    load_half(c, S7, R(S2));
    load_half(c, V0, R(S2) + 0x4);
    set_reg(c, V1, R(V1) << 1);
    store_half(c, R(SP) + 0x1a0, R(T9));
    set_reg(c, AT, guest_hi(0x800cfb74));
    set_reg(c, AT, R(AT) + R(V1));
    load_half(c, V1, R(AT) + lo(0x800cfb74));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0x2);
    set_reg(c, S2, R(S2) + R(V0));
    {
        const bool taken = R(S7) == 0;
        MEM_W16(R(SP) + 0x1a8, (u16)R(V1));
        if (guest_branch(c, taken))
            goto L_800225E8;
    }
    set_reg(c, T8, R(SP) + 0x40);
    set_reg(c, T5, 0x00ff0000);
    set_reg(c, T5, R(T5) | 0xffff);
    set_reg(c, S6, R(S2) + 0xc);
    set_reg(c, S0, R(S4) + 0x1c);
L_80022230:;
    set_reg(c, V0, (s32)R(T6) < 768);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1e;
        if (guest_branch(c, taken))
            goto L_80022148;
    }
    load_half(c, V1, R(S6) - 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, T3, R(T8) + R(V0));
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, V1, R(V1) << 3);
    load_half(c, V0, R(S6) - 0x6);
    set_reg(c, A1, R(T8) + R(V1));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, A2, R(T8) + R(V0));
    gte_write_data(c, 0, MEM_R32(R(T3)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T3) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(A1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(A1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(A2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(A2) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x1400006);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x170);
    MEM_W32(R(V0), gte_read_data(c, 24));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x170);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800225D4;
    MEM_W32(R(S4) + 0x8, gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S4) + 0x14, gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S4) + 0x20, gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x174);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    set_reg(c, A0, R(SP) + 0x178);
    set_reg(c, V1, R(SP) + 0x17c);
    set_reg(c, V0, R(SP) + 0x180);
    MEM_W32(R(A0), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x158002d);
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, V0, R(S6) - 0x4);
    guest_nop(c);
    store_half(c, R(S0) - 0x10, R(V0));
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    store_half(c, R(S0) - 0x4, R(V0));
    load_half(c, V0, R(S6));
    guest_nop(c);
    store_half(c, R(S0) + 0x8, R(V0));
    set_reg(c, V0, R(SP) + 0x184);
    MEM_W32(R(V0), gte_read_data(c, 7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, T9, R(SP) + 0x1a0);
    guest_nop(c);
    store_half(c, R(S0) - 0x2, R(T9));
    load_half(c, T9, R(SP) + 0x1a8);
    set_reg(c, T0, 0xff);
    store_half(c, R(S0) - 0xe, R(T9));
    load_word(c, V0, R(SP) + 0x184);
    load_signed_half(c, V1, R(T3) + 0x6);
    set_reg(c, V0, R(V0) & 0x7ff);
    set_reg(c, V1, R(V1) + R(T7));
    store_word(c, R(SP) + 0x184, R(V0));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x188, R(V1));
        if (guest_branch(c, taken))
            goto L_80022358;
    }
    set_reg(c, T0, R(V1));
L_80022358:;
    set_reg(c, V0, R(T0) << 8);
    set_reg(c, V1, R(T0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, A3, R(SP) + 0x178);
    load_word_hi(c, A0, 0x8008f108);
    set_reg(c, V1, R(T0) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(A3));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x188, R(V1));
        if (guest_branch(c, taken))
            goto L_800223BC;
    }
    set_reg(c, V0, R(A3) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x178, R(V0));
    set_reg(c, V0, R(SP) + 0x188);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x178);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S4) + 0x4);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_800223C0;
L_800223BC:;
    store_word(c, R(S0) - 0x18, R(V1));
L_800223C0:;
    load_signed_half(c, V0, R(A1) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x18c, R(V1));
        if (guest_branch(c, taken))
            goto L_800223DC;
    }
    set_reg(c, A0, R(V1));
L_800223DC:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T0, R(SP) + 0x17c);
    load_word_hi(c, A3, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x18c, R(V1));
        if (guest_branch(c, taken))
            goto L_80022440;
    }
    set_reg(c, V0, R(T0) - R(A3));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x17c, R(V0));
    set_reg(c, V0, R(SP) + 0x18c);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x17c);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S4) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80022444;
L_80022440:;
    store_word(c, R(S0) - 0xc, R(V1));
L_80022444:;
    load_signed_half(c, V0, R(A2) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x190, R(V1));
        if (guest_branch(c, taken))
            goto L_80022460;
    }
    set_reg(c, A0, R(V1));
L_80022460:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T0, R(SP) + 0x180);
    load_word_hi(c, A3, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x190, R(V1));
        if (guest_branch(c, taken))
            goto L_800224C0;
    }
    set_reg(c, V0, R(T0) - R(A3));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x180, R(V0));
    set_reg(c, V0, R(SP) + 0x190);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x180);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    R(V0) = 0x9;
    guest_branch(c, true);
    goto L_800224C8;
L_800224C0:;
    store_word(c, R(S0), R(V1));
    set_reg(c, V0, 0x9);
L_800224C8:;
    store_byte(c, R(S0) - 0x19, R(V0));
    set_reg(c, V0, 0x34);
    store_byte(c, R(S0) - 0x15, R(V0));
    load_word(c, T2, R(SP) + 0x184);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T2) < 351);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(T6) + 0x4;
        if (guest_branch(c, taken))
            goto L_800224FC;
    }
    load_word(c, V0, R(SP) + 0x174);
    set_reg(c, V1, 0x00020000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T2) << 2;
        if (guest_branch(c, taken))
            goto L_8002258C;
    }
L_800224FC:;
    set_reg(c, V0, (s32)R(S1) < 768);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T3);
        if (guest_branch(c, taken))
            goto L_80022144;
    }
    set_reg(c, A3, R(S4) + 0xc);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(S0) + 0xa0);
    set_reg(c, V0, R(S4) + 0x18);
    set_reg(c, V1, R(S4) + 0x24);
    set_reg(c, T0, R(S4) + 0x4);
    set_reg(c, T1, R(S4) + 0x10);
    store_word(c, R(SP) + 0x24, R(S4));
    set_reg(c, S4, R(S4) + 0xa0);
    store_word(c, R(SP) + 0x10, R(V0));
    set_address(c, V0, 0x800d7fc8);
    store_word(c, R(SP) + 0x2c, R(V0));
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, T6, R(S1));
    store_word(c, R(SP) + 0x14, R(V1));
    set_reg(c, V1, R(T2) << 2);
    store_word(c, R(SP) + 0x18, R(T0));
    store_word(c, R(SP) + 0x1c, R(T1));
    store_word(c, R(SP) + 0x1d0, R(T5));
    store_word(c, R(SP) + 0x1d4, R(T6));
    store_word(c, R(SP) + 0x1d8, R(T7));
    store_word(c, R(SP) + 0x1dc, R(T8));
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(SP) + 0x28, R(V0));
    guest_call(c, 0x8007aa30, 0x80022574);
    load_word(c, T5, R(SP) + 0x1d0);
    load_word(c, T6, R(SP) + 0x1d4);
    load_word(c, T7, R(SP) + 0x1d8);
    load_word(c, T8, R(SP) + 0x1dc);
    R(S6) = R(S6) + 0xa;
    guest_branch(c, true);
    goto L_800225D8;
L_8002258C:;
    set_reg(c, S0, R(S0) + 0x28);
    set_reg(c, T6, R(T6) + 0x1);
    set_reg(c, A1, 0xff000000);
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, V1, R(S4));
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(A1));
    set_reg(c, V0, R(V0) & R(T5));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S4), R(V1));
    set_reg(c, V1, R(S4) & R(T5));
    load_word(c, V0, R(A0));
    set_reg(c, S4, R(S4) + 0x28);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
L_800225D4:;
    set_reg(c, S6, R(S6) + 0xa);
L_800225D8:;
    set_reg(c, S5, R(S5) + 0x1);
    set_reg(c, V0, R(S5) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(S2) = R(S2) + 0xa;
        if (guest_branch(c, taken))
            goto L_80022230;
    }
L_800225E8:;
    load_half(c, S7, R(S2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S7) == 0))
        goto L_80022ABC;
    {
        const bool taken = R(S7) == 0;
        R(S5) = 0;
        if (guest_branch(c, taken))
            goto L_80022ABC;
    }
    set_reg(c, S6, R(SP) + 0x40);
    set_reg(c, S2, R(S2) + 0x10);
    set_reg(c, S0, R(S3) + 0x28);
L_8002260C:;
    set_reg(c, V0, (s32)R(FP) < 896);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1e;
        if (guest_branch(c, taken))
            goto L_80022164;
    }
    load_half(c, V1, R(S2) - 0xa);
    load_half(c, A0, R(S2) - 0x8);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, T3, R(S6) + R(V0));
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, A1, R(S6) + R(V1));
    set_reg(c, V0, R(A0) & 0xff);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, A2, R(S6) + R(V0));
    gte_write_data(c, 0, MEM_R32(R(T3)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T3) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(A1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(A1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(A2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(A2) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(A0) >> 8);
    set_reg(c, A0, R(A0) << 3);
    set_reg(c, A3, R(S6) + R(A0));
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x1400006);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x170);
    MEM_W32(R(V0), gte_read_data(c, 24));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x170);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80022AAC;
    MEM_W32(R(S3) + 0x8, gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S3) + 0x14, gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S3) + 0x20, gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x174);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    set_reg(c, A0, R(SP) + 0x178);
    set_reg(c, V1, R(SP) + 0x17c);
    set_reg(c, V0, R(SP) + 0x180);
    MEM_W32(R(A0), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 0, MEM_R32(R(A3)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(A3) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, V0, R(S2) - 0x6);
    guest_nop(c);
    store_half(c, R(S0) - 0x1c, R(V0));
    load_half(c, V0, R(S2) - 0x4);
    guest_nop(c);
    store_half(c, R(S0) - 0x10, R(V0));
    load_half(c, V0, R(S2) - 0x2);
    guest_nop(c);
    store_half(c, R(S0) - 0x4, R(V0));
    load_half(c, V0, R(S2));
    guest_nop(c);
    store_half(c, R(S0) + 0x8, R(V0));
    set_reg(c, V0, R(SP) + 0x194);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3) + 0x2c);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x198);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    load_half(c, T9, R(SP) + 0x1a0);
    guest_nop(c);
    store_half(c, R(S0) - 0xe, R(T9));
    load_half(c, T9, R(SP) + 0x1a8);
    set_reg(c, T0, 0xff);
    store_half(c, R(S0) - 0x1a, R(T9));
    load_word(c, V1, R(SP) + 0x174);
    load_word(c, A0, R(SP) + 0x198);
    load_word(c, T1, R(SP) + 0x178);
    load_word(c, V0, R(SP) + 0x17c);
    set_reg(c, V1, R(V1) | R(A0));
    set_reg(c, V0, R(T1) + R(V0));
    store_word(c, R(SP) + 0x174, R(V1));
    load_word(c, V1, R(SP) + 0x180);
    load_word(c, A0, R(SP) + 0x194);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    load_signed_half(c, V1, R(T3) + 0x6);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(SP) + 0x184, R(V0));
    set_reg(c, V1, R(V1) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x188, R(V1));
        if (guest_branch(c, taken))
            goto L_80022794;
    }
    set_reg(c, T0, R(V1));
L_80022794:;
    set_reg(c, V0, R(T0) << 8);
    set_reg(c, V1, R(T0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, A0, 0x8008f108);
    set_reg(c, V1, R(T0) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x188, R(V1));
        if (guest_branch(c, taken))
            goto L_800227F4;
    }
    set_reg(c, V0, R(T1) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x178, R(V0));
    set_reg(c, V0, R(SP) + 0x188);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x178);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3) + 0x4);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_800227F8;
L_800227F4:;
    store_word(c, R(S0) - 0x24, R(V1));
L_800227F8:;
    load_signed_half(c, V0, R(A1) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x18c, R(V1));
        if (guest_branch(c, taken))
            goto L_80022814;
    }
    set_reg(c, A0, R(V1));
L_80022814:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T1, R(SP) + 0x17c);
    load_word_hi(c, T0, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x18c, R(V1));
        if (guest_branch(c, taken))
            goto L_80022878;
    }
    set_reg(c, V0, R(T1) - R(T0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x17c, R(V0));
    set_reg(c, V0, R(SP) + 0x18c);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x17c);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_8002287C;
L_80022878:;
    store_word(c, R(S0) - 0x18, R(V1));
L_8002287C:;
    load_signed_half(c, V0, R(A2) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x190, R(V1));
        if (guest_branch(c, taken))
            goto L_80022898;
    }
    set_reg(c, A0, R(V1));
L_80022898:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T1, R(SP) + 0x180);
    load_word_hi(c, T0, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x190, R(V1));
        if (guest_branch(c, taken))
            goto L_800228FC;
    }
    set_reg(c, V0, R(T1) - R(T0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x180, R(V0));
    set_reg(c, V0, R(SP) + 0x190);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x180);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3) + 0x1c);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80022900;
L_800228FC:;
    store_word(c, R(S0) - 0xc, R(V1));
L_80022900:;
    load_signed_half(c, V0, R(A3) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x19c, R(V1));
        if (guest_branch(c, taken))
            goto L_8002291C;
    }
    set_reg(c, A0, R(V1));
L_8002291C:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T1, R(SP) + 0x194);
    load_word_hi(c, T0, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x19c, R(V1));
        if (guest_branch(c, taken))
            goto L_8002297C;
    }
    set_reg(c, V0, R(T1) - R(T0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x194, R(V0));
    set_reg(c, V0, R(SP) + 0x19c);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x194);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80022980;
L_8002297C:;
    store_word(c, R(S0), R(V1));
L_80022980:;
    load_word(c, V0, R(SP) + 0x184);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x184, R(V0));
    set_reg(c, V0, 0xc);
    store_byte(c, R(S0) - 0x25, R(V0));
    set_reg(c, V0, 0x3c);
    store_byte(c, R(S0) - 0x21, R(V0));
    load_word(c, T5, R(SP) + 0x184);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T5) < 351);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(FP) + 0x4;
        if (guest_branch(c, taken))
            goto L_800229C8;
    }
    load_word(c, V0, R(SP) + 0x174);
    set_reg(c, V1, 0x00020000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T5) << 2;
        if (guest_branch(c, taken))
            goto L_80022A5C;
    }
L_800229C8:;
    set_reg(c, V0, (s32)R(S1) < 896);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T3);
        if (guest_branch(c, taken))
            goto L_80022160;
    }
    store_word(c, R(SP) + 0x2c, R(S0));
    set_reg(c, S0, R(S0) + 0xd0);
    set_reg(c, V0, R(S3) + 0xc);
    set_reg(c, V1, R(S3) + 0x18);
    set_reg(c, T0, R(S3) + 0x24);
    set_reg(c, T1, R(S3) + 0x30);
    set_reg(c, T2, R(S3) + 0x4);
    set_reg(c, T3, R(S3) + 0x10);
    set_reg(c, T4, R(S3) + 0x1c);
    store_word(c, R(SP) + 0x30, R(S3));
    set_reg(c, S3, R(S3) + 0xd0);
    store_word(c, R(SP) + 0x10, R(V0));
    set_address(c, V0, 0x800d77ac);
    store_word(c, R(SP) + 0x38, R(V0));
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, FP, R(S1));
    store_word(c, R(SP) + 0x14, R(V1));
    set_reg(c, V1, R(T5) << 2);
    store_word(c, R(SP) + 0x18, R(T0));
    store_word(c, R(SP) + 0x1c, R(T1));
    store_word(c, R(SP) + 0x20, R(T2));
    store_word(c, R(SP) + 0x24, R(T3));
    store_word(c, R(SP) + 0x28, R(T4));
    store_word(c, R(SP) + 0x1d4, R(T6));
    store_word(c, R(SP) + 0x1d8, R(T7));
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(SP) + 0x34, R(V0));
    guest_call(c, 0x8007ac28, 0x80022a4c);
    load_word(c, T6, R(SP) + 0x1d4);
    load_word(c, T7, R(SP) + 0x1d8);
    R(S5) = R(S5) + 0x1;
    guest_branch(c, true);
    goto L_80022AB0;
L_80022A5C:;
    set_reg(c, A1, 0x00ff0000);
    set_reg(c, A1, R(A1) | 0xffff);
    set_reg(c, S0, R(S0) + 0x34);
    set_reg(c, FP, R(FP) + 0x1);
    set_reg(c, A2, 0xff000000);
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, V1, R(S3));
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(A2));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V1, R(V1) | R(V0));
    set_reg(c, A1, R(S3) & R(A1));
    store_word(c, R(S3), R(V1));
    load_word(c, V0, R(A0));
    set_reg(c, S3, R(S3) + 0x34);
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V0, R(V0) | R(A1));
    store_word(c, R(A0), R(V0));
L_80022AAC:;
    set_reg(c, S5, R(S5) + 0x1);
L_80022AB0:;
    set_reg(c, V0, R(S5) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(S2) = R(S2) + 0xc;
        if (guest_branch(c, taken))
            goto L_8002260C;
    }
L_80022ABC:;
    store_word_at(c, 0x8008f0ac, R(S3));
    store_word_at(c, 0x8008f0a8, R(S4));
    store_word_at(c, 0x8008f048, R(FP));
    store_word_at(c, 0x8008f044, R(T6));
L_80022ADC:;
    load_word(c, RA, R(SP) + 0x204);
    load_word(c, FP, R(SP) + 0x200);
    load_word(c, S7, R(SP) + 0x1fc);
    load_word(c, S6, R(SP) + 0x1f8);
    load_word(c, S5, R(SP) + 0x1f4);
    load_word(c, S4, R(SP) + 0x1f0);
    load_word(c, S3, R(SP) + 0x1ec);
    load_word(c, S2, R(SP) + 0x1e8);
    load_word(c, S1, R(SP) + 0x1e4);
    load_word(c, S0, R(SP) + 0x1e0);
    set_reg(c, SP, R(SP) + 0x208);
    guest_return(c);
    return true;
}

bool nc_psx2_80022B10(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word_hi(c, T6, 0x8008f044);
    set_reg(c, SP, R(SP) - 0x208);
    store_word(c, R(SP) + 0x200, R(FP));
    load_word_hi(c, FP, 0x8008f048);
    store_word(c, R(SP) + 0x1ec, R(S3));
    load_word_hi(c, S3, 0x8008f0ac);
    load_word(c, V0, R(GP) + 0x244);
    store_word(c, R(SP) + 0x1f0, R(S4));
    load_word_hi(c, S4, 0x8008f0a8);
    store_word(c, R(SP) + 0x204, R(RA));
    store_word(c, R(SP) + 0x1fc, R(S7));
    store_word(c, R(SP) + 0x1f8, R(S6));
    store_word(c, R(SP) + 0x1f4, R(S5));
    store_word(c, R(SP) + 0x1e8, R(S2));
    store_word(c, R(SP) + 0x1e4, R(S1));
    store_word(c, R(SP) + 0x1e0, R(S0));
    load_signed_half(c, V1, R(V0) + 0xc);
    load_word_hi(c, V0, 0x800d7c08);
    load_word(c, A1, R(A0));
    set_reg(c, T7, R(V0) + R(V1));
    set_reg(c, V0, R(A1) & 0x2000);
    {
        const bool taken = R(V0) == 0;
        R(A1) = R(A1) & 0x200;
        if (guest_branch(c, taken))
            goto L_800235D0;
    }
    load_word(c, S2, R(A0) + 0x20);
    guest_nop(c);
    load_half(c, V0, R(S2));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, S2, R(S2) + R(V0));
    load_half(c, A0, R(S2));
    {
        const bool taken = R(A1) != 0;
        R(S2) = R(S2) + 0x2;
        if (guest_branch(c, taken))
            goto L_80022BC0;
    }
    set_reg(c, V1, guest_hi(0x800d7632));
    load_signed_half(c, V1, 0x800d7632);
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    if (guest_branch(c, R(V1) == 0))
        goto L_800235D0;
L_80022BC0:;
    load_half(c, S7, R(S2));
    {
        const bool taken = R(A1) == 0;
        R(S2) = R(S2) + 0x2;
        if (guest_branch(c, taken))
            goto L_80022C74;
    }
    set_reg(c, V1, R(S7) << 1);
    set_reg(c, V0, R(V1) + 0x4);
    set_reg(c, V0, R(S2) + R(V0));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A1, R(V0) + 0x2);
    {
        const bool taken = R(S7) == 0;
        R(S5) = 0;
        if (guest_branch(c, taken))
            goto L_80022CCC;
    }
    set_reg(c, V1, R(SP) + 0x40);
    set_reg(c, A0, R(S2) + 0x4);
L_80022BF4:;
    load_half(c, V0, R(S2));
    set_reg(c, S2, R(S2) + 0x6);
    store_half(c, R(V1), R(V0));
    load_half(c, V0, R(A0) - 0x2);
    set_reg(c, S5, R(S5) + 0x1);
    store_half(c, R(V1) + 0x4, R(V0));
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 0x6);
    store_half(c, R(V1) + 0x2, R(V0));
    load_byte(c, V0, R(A1));
    set_reg(c, A1, R(A1) + 0x1);
    store_half(c, R(V1) + 0x6, R(V0));
    set_reg(c, V0, R(S5) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_80022BF4;
    }
    guest_branch(c, true);
    goto L_80022CCC;
L_80022C38:;
    set_reg(c, V0, 0x1e);
L_80022C3C:;
    store_word_at(c, 0x800d7c18, R(V0));
    store_word_at(c, 0x800d7c1c, 0);
    guest_branch(c, true);
    goto L_800235B0;
L_80022C54:;
    set_reg(c, V0, 0x1e);
L_80022C58:;
    store_word_at(c, 0x800d7c18, R(V0));
    set_reg(c, V0, 0x1);
    store_word_at(c, 0x800d7c1c, R(V0));
    guest_branch(c, true);
    goto L_800235B0;
L_80022C74:;
    set_reg(c, A0, 0 - R(A0));
    set_reg(c, V1, R(S7) << 1);
    set_reg(c, V0, R(V1) + 0x4);
    set_reg(c, V0, R(S2) + R(V0));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A1, R(V0) + 0x2);
    {
        const bool taken = R(S7) == 0;
        R(S5) = 0;
        if (guest_branch(c, taken))
            goto L_80022CCC;
    }
    set_reg(c, V1, R(SP) + 0x40);
L_80022C98:;
    load_half(c, V0, R(S2));
    set_reg(c, S5, R(S5) + 0x1);
    store_half(c, R(V1), R(V0));
    load_half(c, V0, R(S2) + 0x2);
    set_reg(c, S2, R(S2) + 0x4);
    store_half(c, R(V1) + 0x2, R(A0));
    store_half(c, R(V1) + 0x4, R(V0));
    load_byte(c, V0, R(A1));
    set_reg(c, A1, R(A1) + 0x1);
    store_half(c, R(V1) + 0x6, R(V0));
    set_reg(c, V0, R(S5) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_80022C98;
    }
L_80022CCC:;
    load_half(c, T9, R(S2) + 0x2);
    set_reg(c, S5, 0);
    set_reg(c, V1, R(T9) & 0x3ff);
    store_half(c, R(SP) + 0x1a0, R(T9));
    set_reg(c, T9, R(T9) >> 12);
    load_half(c, S7, R(S2));
    load_half(c, V0, R(S2) + 0x4);
    set_reg(c, V1, R(V1) << 1);
    store_half(c, R(SP) + 0x1a0, R(T9));
    set_reg(c, AT, guest_hi(0x800cfb74));
    set_reg(c, AT, R(AT) + R(V1));
    load_half(c, V1, R(AT) + lo(0x800cfb74));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0x2);
    set_reg(c, S2, R(S2) + R(V0));
    {
        const bool taken = R(S7) == 0;
        MEM_W16(R(SP) + 0x1a8, (u16)R(V1));
        if (guest_branch(c, taken))
            goto L_800230DC;
    }
    set_reg(c, T8, R(SP) + 0x40);
    set_reg(c, T5, 0x00ff0000);
    set_reg(c, T5, R(T5) | 0xffff);
    set_reg(c, S6, R(S2) + 0xc);
    set_reg(c, S0, R(S4) + 0x1c);
L_80022D24:;
    set_reg(c, V0, (s32)R(T6) < 768);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1e;
        if (guest_branch(c, taken))
            goto L_80022C3C;
    }
    load_half(c, V1, R(S6) - 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, T3, R(T8) + R(V0));
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, V1, R(V1) << 3);
    load_half(c, V0, R(S6) - 0x6);
    set_reg(c, A1, R(T8) + R(V1));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, A2, R(T8) + R(V0));
    gte_write_data(c, 0, MEM_R32(R(T3)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T3) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(A1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(A1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(A2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(A2) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x1400006);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x170);
    MEM_W32(R(V0), gte_read_data(c, 24));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x170);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800230C8;
    MEM_W32(R(S4) + 0x8, gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S4) + 0x14, gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S4) + 0x20, gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x174);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    set_reg(c, A0, R(SP) + 0x178);
    set_reg(c, V1, R(SP) + 0x17c);
    set_reg(c, V0, R(SP) + 0x180);
    MEM_W32(R(A0), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x158002d);
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, V0, R(S6) - 0x4);
    guest_nop(c);
    store_half(c, R(S0) - 0x10, R(V0));
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    store_half(c, R(S0) - 0x4, R(V0));
    load_half(c, V0, R(S6));
    guest_nop(c);
    store_half(c, R(S0) + 0x8, R(V0));
    set_reg(c, V0, R(SP) + 0x184);
    MEM_W32(R(V0), gte_read_data(c, 7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, T9, R(SP) + 0x1a0);
    guest_nop(c);
    store_half(c, R(S0) - 0x2, R(T9));
    load_half(c, T9, R(SP) + 0x1a8);
    set_reg(c, T0, 0xff);
    store_half(c, R(S0) - 0xe, R(T9));
    load_word(c, V0, R(SP) + 0x184);
    load_signed_half(c, V1, R(T3) + 0x6);
    set_reg(c, V0, R(V0) & 0x7ff);
    set_reg(c, V1, R(V1) + R(T7));
    store_word(c, R(SP) + 0x184, R(V0));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x188, R(V1));
        if (guest_branch(c, taken))
            goto L_80022E4C;
    }
    set_reg(c, T0, R(V1));
L_80022E4C:;
    set_reg(c, V0, R(T0) << 8);
    set_reg(c, V1, R(T0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, A3, R(SP) + 0x178);
    load_word_hi(c, A0, 0x8008f108);
    set_reg(c, V1, R(T0) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(A3));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x188, R(V1));
        if (guest_branch(c, taken))
            goto L_80022EB0;
    }
    set_reg(c, V0, R(A3) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x178, R(V0));
    set_reg(c, V0, R(SP) + 0x188);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x178);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S4) + 0x4);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80022EB4;
L_80022EB0:;
    store_word(c, R(S0) - 0x18, R(V1));
L_80022EB4:;
    load_signed_half(c, V0, R(A1) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x18c, R(V1));
        if (guest_branch(c, taken))
            goto L_80022ED0;
    }
    set_reg(c, A0, R(V1));
L_80022ED0:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T0, R(SP) + 0x17c);
    load_word_hi(c, A3, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x18c, R(V1));
        if (guest_branch(c, taken))
            goto L_80022F34;
    }
    set_reg(c, V0, R(T0) - R(A3));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x17c, R(V0));
    set_reg(c, V0, R(SP) + 0x18c);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x17c);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S4) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80022F38;
L_80022F34:;
    store_word(c, R(S0) - 0xc, R(V1));
L_80022F38:;
    load_signed_half(c, V0, R(A2) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x190, R(V1));
        if (guest_branch(c, taken))
            goto L_80022F54;
    }
    set_reg(c, A0, R(V1));
L_80022F54:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T0, R(SP) + 0x180);
    load_word_hi(c, A3, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x190, R(V1));
        if (guest_branch(c, taken))
            goto L_80022FB4;
    }
    set_reg(c, V0, R(T0) - R(A3));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x180, R(V0));
    set_reg(c, V0, R(SP) + 0x190);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x180);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    R(V0) = 0x9;
    guest_branch(c, true);
    goto L_80022FBC;
L_80022FB4:;
    store_word(c, R(S0), R(V1));
    set_reg(c, V0, 0x9);
L_80022FBC:;
    store_byte(c, R(S0) - 0x19, R(V0));
    set_reg(c, V0, 0x34);
    store_byte(c, R(S0) - 0x15, R(V0));
    load_word(c, T2, R(SP) + 0x184);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T2) < 151);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(T6) + 0x4;
        if (guest_branch(c, taken))
            goto L_80022FF0;
    }
    load_word(c, V0, R(SP) + 0x174);
    set_reg(c, V1, 0x00020000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T2) << 2;
        if (guest_branch(c, taken))
            goto L_80023080;
    }
L_80022FF0:;
    set_reg(c, V0, (s32)R(S1) < 768);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T3);
        if (guest_branch(c, taken))
            goto L_80022C38;
    }
    set_reg(c, A3, R(S4) + 0xc);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(S0) + 0xa0);
    set_reg(c, V0, R(S4) + 0x18);
    set_reg(c, V1, R(S4) + 0x24);
    set_reg(c, T0, R(S4) + 0x4);
    set_reg(c, T1, R(S4) + 0x10);
    store_word(c, R(SP) + 0x24, R(S4));
    set_reg(c, S4, R(S4) + 0xa0);
    store_word(c, R(SP) + 0x10, R(V0));
    set_address(c, V0, 0x800d7fc8);
    store_word(c, R(SP) + 0x2c, R(V0));
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, T6, R(S1));
    store_word(c, R(SP) + 0x14, R(V1));
    set_reg(c, V1, R(T2) << 2);
    store_word(c, R(SP) + 0x18, R(T0));
    store_word(c, R(SP) + 0x1c, R(T1));
    store_word(c, R(SP) + 0x1d0, R(T5));
    store_word(c, R(SP) + 0x1d4, R(T6));
    store_word(c, R(SP) + 0x1d8, R(T7));
    store_word(c, R(SP) + 0x1dc, R(T8));
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(SP) + 0x28, R(V0));
    guest_call(c, 0x8007aa30, 0x80023068);
    load_word(c, T5, R(SP) + 0x1d0);
    load_word(c, T6, R(SP) + 0x1d4);
    load_word(c, T7, R(SP) + 0x1d8);
    load_word(c, T8, R(SP) + 0x1dc);
    R(S6) = R(S6) + 0xa;
    guest_branch(c, true);
    goto L_800230CC;
L_80023080:;
    set_reg(c, S0, R(S0) + 0x28);
    set_reg(c, T6, R(T6) + 0x1);
    set_reg(c, A1, 0xff000000);
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, V1, R(S4));
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(A1));
    set_reg(c, V0, R(V0) & R(T5));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S4), R(V1));
    set_reg(c, V1, R(S4) & R(T5));
    load_word(c, V0, R(A0));
    set_reg(c, S4, R(S4) + 0x28);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
L_800230C8:;
    set_reg(c, S6, R(S6) + 0xa);
L_800230CC:;
    set_reg(c, S5, R(S5) + 0x1);
    set_reg(c, V0, R(S5) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(S2) = R(S2) + 0xa;
        if (guest_branch(c, taken))
            goto L_80022D24;
    }
L_800230DC:;
    load_half(c, S7, R(S2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S7) == 0))
        goto L_800235B0;
    {
        const bool taken = R(S7) == 0;
        R(S5) = 0;
        if (guest_branch(c, taken))
            goto L_800235B0;
    }
    set_reg(c, S6, R(SP) + 0x40);
    set_reg(c, S2, R(S2) + 0x10);
    set_reg(c, S0, R(S3) + 0x28);
L_80023100:;
    set_reg(c, V0, (s32)R(FP) < 896);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1e;
        if (guest_branch(c, taken))
            goto L_80022C58;
    }
    load_half(c, V1, R(S2) - 0xa);
    load_half(c, A0, R(S2) - 0x8);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, T3, R(S6) + R(V0));
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, A1, R(S6) + R(V1));
    set_reg(c, V0, R(A0) & 0xff);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, A2, R(S6) + R(V0));
    gte_write_data(c, 0, MEM_R32(R(T3)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T3) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(A1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(A1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(A2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(A2) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(A0) >> 8);
    set_reg(c, A0, R(A0) << 3);
    set_reg(c, A3, R(S6) + R(A0));
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x1400006);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x170);
    MEM_W32(R(V0), gte_read_data(c, 24));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x170);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800235A0;
    MEM_W32(R(S3) + 0x8, gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S3) + 0x14, gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S3) + 0x20, gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x174);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    set_reg(c, A0, R(SP) + 0x178);
    set_reg(c, V1, R(SP) + 0x17c);
    set_reg(c, V0, R(SP) + 0x180);
    MEM_W32(R(A0), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 0, MEM_R32(R(A3)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(A3) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, V0, R(S2) - 0x6);
    guest_nop(c);
    store_half(c, R(S0) - 0x1c, R(V0));
    load_half(c, V0, R(S2) - 0x4);
    guest_nop(c);
    store_half(c, R(S0) - 0x10, R(V0));
    load_half(c, V0, R(S2) - 0x2);
    guest_nop(c);
    store_half(c, R(S0) - 0x4, R(V0));
    load_half(c, V0, R(S2));
    guest_nop(c);
    store_half(c, R(S0) + 0x8, R(V0));
    set_reg(c, V0, R(SP) + 0x194);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3) + 0x2c);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x198);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    load_half(c, T9, R(SP) + 0x1a0);
    guest_nop(c);
    store_half(c, R(S0) - 0xe, R(T9));
    load_half(c, T9, R(SP) + 0x1a8);
    set_reg(c, T0, 0xff);
    store_half(c, R(S0) - 0x1a, R(T9));
    load_word(c, V1, R(SP) + 0x174);
    load_word(c, A0, R(SP) + 0x198);
    load_word(c, T1, R(SP) + 0x178);
    load_word(c, V0, R(SP) + 0x17c);
    set_reg(c, V1, R(V1) | R(A0));
    set_reg(c, V0, R(T1) + R(V0));
    store_word(c, R(SP) + 0x174, R(V1));
    load_word(c, V1, R(SP) + 0x180);
    load_word(c, A0, R(SP) + 0x194);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    load_signed_half(c, V1, R(T3) + 0x6);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(SP) + 0x184, R(V0));
    set_reg(c, V1, R(V1) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x188, R(V1));
        if (guest_branch(c, taken))
            goto L_80023288;
    }
    set_reg(c, T0, R(V1));
L_80023288:;
    set_reg(c, V0, R(T0) << 8);
    set_reg(c, V1, R(T0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, A0, 0x8008f108);
    set_reg(c, V1, R(T0) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x188, R(V1));
        if (guest_branch(c, taken))
            goto L_800232E8;
    }
    set_reg(c, V0, R(T1) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x178, R(V0));
    set_reg(c, V0, R(SP) + 0x188);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x178);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3) + 0x4);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_800232EC;
L_800232E8:;
    store_word(c, R(S0) - 0x24, R(V1));
L_800232EC:;
    load_signed_half(c, V0, R(A1) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x18c, R(V1));
        if (guest_branch(c, taken))
            goto L_80023308;
    }
    set_reg(c, A0, R(V1));
L_80023308:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T1, R(SP) + 0x17c);
    load_word_hi(c, T0, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x18c, R(V1));
        if (guest_branch(c, taken))
            goto L_8002336C;
    }
    set_reg(c, V0, R(T1) - R(T0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x17c, R(V0));
    set_reg(c, V0, R(SP) + 0x18c);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x17c);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80023370;
L_8002336C:;
    store_word(c, R(S0) - 0x18, R(V1));
L_80023370:;
    load_signed_half(c, V0, R(A2) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x190, R(V1));
        if (guest_branch(c, taken))
            goto L_8002338C;
    }
    set_reg(c, A0, R(V1));
L_8002338C:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T1, R(SP) + 0x180);
    load_word_hi(c, T0, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x190, R(V1));
        if (guest_branch(c, taken))
            goto L_800233F0;
    }
    set_reg(c, V0, R(T1) - R(T0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x180, R(V0));
    set_reg(c, V0, R(SP) + 0x190);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x180);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S3) + 0x1c);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_800233F4;
L_800233F0:;
    store_word(c, R(S0) - 0xc, R(V1));
L_800233F4:;
    load_signed_half(c, V0, R(A3) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(T7));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x19c, R(V1));
        if (guest_branch(c, taken))
            goto L_80023410;
    }
    set_reg(c, A0, R(V1));
L_80023410:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T1, R(SP) + 0x194);
    load_word_hi(c, T0, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x19c, R(V1));
        if (guest_branch(c, taken))
            goto L_80023470;
    }
    set_reg(c, V0, R(T1) - R(T0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x194, R(V0));
    set_reg(c, V0, R(SP) + 0x19c);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T9, R(SP) + 0x194);
    guest_nop(c);
    gte_write_data(c, 8, R(T9));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80023474;
L_80023470:;
    store_word(c, R(S0), R(V1));
L_80023474:;
    load_word(c, V0, R(SP) + 0x184);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x184, R(V0));
    set_reg(c, V0, 0xc);
    store_byte(c, R(S0) - 0x25, R(V0));
    set_reg(c, V0, 0x3c);
    store_byte(c, R(S0) - 0x21, R(V0));
    load_word(c, T5, R(SP) + 0x184);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T5) < 151);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(FP) + 0x4;
        if (guest_branch(c, taken))
            goto L_800234BC;
    }
    load_word(c, V0, R(SP) + 0x174);
    set_reg(c, V1, 0x00020000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T5) << 2;
        if (guest_branch(c, taken))
            goto L_80023550;
    }
L_800234BC:;
    set_reg(c, V0, (s32)R(S1) < 896);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(T3);
        if (guest_branch(c, taken))
            goto L_80022C54;
    }
    store_word(c, R(SP) + 0x2c, R(S0));
    set_reg(c, S0, R(S0) + 0xd0);
    set_reg(c, V0, R(S3) + 0xc);
    set_reg(c, V1, R(S3) + 0x18);
    set_reg(c, T0, R(S3) + 0x24);
    set_reg(c, T1, R(S3) + 0x30);
    set_reg(c, T2, R(S3) + 0x4);
    set_reg(c, T3, R(S3) + 0x10);
    set_reg(c, T4, R(S3) + 0x1c);
    store_word(c, R(SP) + 0x30, R(S3));
    set_reg(c, S3, R(S3) + 0xd0);
    store_word(c, R(SP) + 0x10, R(V0));
    set_address(c, V0, 0x800d77ac);
    store_word(c, R(SP) + 0x38, R(V0));
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, FP, R(S1));
    store_word(c, R(SP) + 0x14, R(V1));
    set_reg(c, V1, R(T5) << 2);
    store_word(c, R(SP) + 0x18, R(T0));
    store_word(c, R(SP) + 0x1c, R(T1));
    store_word(c, R(SP) + 0x20, R(T2));
    store_word(c, R(SP) + 0x24, R(T3));
    store_word(c, R(SP) + 0x28, R(T4));
    store_word(c, R(SP) + 0x1d4, R(T6));
    store_word(c, R(SP) + 0x1d8, R(T7));
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(SP) + 0x34, R(V0));
    guest_call(c, 0x8007ac28, 0x80023540);
    load_word(c, T6, R(SP) + 0x1d4);
    load_word(c, T7, R(SP) + 0x1d8);
    R(S5) = R(S5) + 0x1;
    guest_branch(c, true);
    goto L_800235A4;
L_80023550:;
    set_reg(c, A1, 0x00ff0000);
    set_reg(c, A1, R(A1) | 0xffff);
    set_reg(c, S0, R(S0) + 0x34);
    set_reg(c, FP, R(FP) + 0x1);
    set_reg(c, A2, 0xff000000);
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, V1, R(S3));
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(A2));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V1, R(V1) | R(V0));
    set_reg(c, A1, R(S3) & R(A1));
    store_word(c, R(S3), R(V1));
    load_word(c, V0, R(A0));
    set_reg(c, S3, R(S3) + 0x34);
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V0, R(V0) | R(A1));
    store_word(c, R(A0), R(V0));
L_800235A0:;
    set_reg(c, S5, R(S5) + 0x1);
L_800235A4:;
    set_reg(c, V0, R(S5) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(S2) = R(S2) + 0xc;
        if (guest_branch(c, taken))
            goto L_80023100;
    }
L_800235B0:;
    store_word_at(c, 0x8008f0ac, R(S3));
    store_word_at(c, 0x8008f0a8, R(S4));
    store_word_at(c, 0x8008f048, R(FP));
    store_word_at(c, 0x8008f044, R(T6));
L_800235D0:;
    load_word(c, RA, R(SP) + 0x204);
    load_word(c, FP, R(SP) + 0x200);
    load_word(c, S7, R(SP) + 0x1fc);
    load_word(c, S6, R(SP) + 0x1f8);
    load_word(c, S5, R(SP) + 0x1f4);
    load_word(c, S4, R(SP) + 0x1f0);
    load_word(c, S3, R(SP) + 0x1ec);
    load_word(c, S2, R(SP) + 0x1e8);
    load_word(c, S1, R(SP) + 0x1e4);
    load_word(c, S0, R(SP) + 0x1e0);
    set_reg(c, SP, R(SP) + 0x208);
    guest_return(c);
    return true;
}

bool nc_psx2_80023604(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x208);
    store_word(c, R(SP) + 0x1e0, R(S0));
    load_word_hi(c, S0, 0x8008f0ac);
    store_word(c, R(SP) + 0x1e4, R(S1));
    load_word_hi(c, S1, 0x8008f0a8);
    store_word(c, R(SP) + 0x1f8, R(S6));
    load_word_hi(c, S6, 0x8008f044);
    load_word(c, V0, R(GP) + 0x244);
    store_word(c, R(SP) + 0x1f4, R(S5));
    load_word_hi(c, S5, 0x8008f048);
    store_word(c, R(SP) + 0x204, R(RA));
    store_word(c, R(SP) + 0x200, R(FP));
    store_word(c, R(SP) + 0x1fc, R(S7));
    store_word(c, R(SP) + 0x1f0, R(S4));
    store_word(c, R(SP) + 0x1ec, R(S3));
    store_word(c, R(SP) + 0x1e8, R(S2));
    load_signed_half(c, V1, R(V0) + 0xc);
    load_word_hi(c, V0, 0x800d7c08);
    load_word(c, A1, R(A0));
    set_reg(c, FP, R(V0) + R(V1));
    set_reg(c, V0, R(A1) & 0x8);
    set_reg(c, V0, 0 < R(V0));
    set_reg(c, V0, 0 - R(V0));
    set_reg(c, T7, R(V0) & 0x64);
    set_reg(c, V0, R(A1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x01000000;
        if (guest_branch(c, taken))
            goto L_800240E4;
    }
    set_reg(c, V0, R(A1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_800240E4;
    load_word(c, S2, R(A0) + 0x20);
    set_reg(c, V1, guest_hi(0x800d7632));
    load_signed_half(c, V1, 0x800d7632);
    set_reg(c, S2, R(S2) + 0x4);
    load_half(c, A1, R(S2));
    guest_nop(c);
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V1) != 0;
        R(S2) = R(S2) + 0x2;
        if (guest_branch(c, taken))
            goto L_800240E4;
    }
    set_reg(c, A1, 0 - R(A1));
    load_half(c, S7, R(S2));
    guest_nop(c);
    {
        const bool taken = R(S7) == 0;
        R(T2) = R(SP) + 0x50;
        if (guest_branch(c, taken))
            goto L_800240E4;
    }
    set_reg(c, S2, R(S2) + 0x2);
    set_reg(c, V1, R(S7) << 1);
    set_reg(c, V0, R(V1) + 0x4);
    set_reg(c, V0, R(S2) + R(V0));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) + 0x2);
    {
        const bool taken = R(S7) == 0;
        R(S4) = 0;
        if (guest_branch(c, taken))
            goto L_80023728;
    }
    set_reg(c, A0, R(T2));
L_800236F4:;
    load_half(c, V0, R(S2));
    set_reg(c, S4, R(S4) + 0x1);
    store_half(c, R(A0), R(V0));
    load_half(c, V0, R(S2) + 0x2);
    set_reg(c, S2, R(S2) + 0x4);
    store_half(c, R(A0) + 0x2, R(A1));
    store_half(c, R(A0) + 0x4, R(V0));
    load_byte(c, V0, R(V1));
    set_reg(c, V1, R(V1) + 0x1);
    store_half(c, R(A0) + 0x6, R(V0));
    set_reg(c, V0, R(S4) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x8;
        if (guest_branch(c, taken))
            goto L_800236F4;
    }
L_80023728:;
    set_reg(c, S4, 0);
    load_half(c, T3, R(S2) + 0x2);
    load_half(c, S7, R(S2));
    load_half(c, V0, R(S2) + 0x4);
    set_reg(c, V1, R(T3) & 0x3ff);
    set_reg(c, T3, R(T3) >> 12);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0x2);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, AT, guest_hi(0x800cfb74));
    set_reg(c, AT, R(AT) + R(V1));
    load_half(c, T6, R(AT) + lo(0x800cfb74));
    {
        const bool taken = R(S7) == 0;
        R(S2) = R(S2) + R(V0);
        if (guest_branch(c, taken))
            goto L_80023B74;
    }
    set_address(c, T5, 0x800d7c18);
    set_reg(c, T1, R(SP) + 0x50);
    set_reg(c, S3, R(S2) + 0xc);
L_80023770:;
    set_reg(c, V0, (s32)R(S6) < 768);
    if (guest_branch(c, R(V0) != 0))
        goto L_8002378C;
L_8002377C:;
    set_reg(c, V0, 0x1e);
    store_word(c, R(T5), R(V0));
    MEM_W32(R(T5) + 0x4, 0);
    guest_branch(c, true);
    goto L_800240C4;
L_8002378C:;
    load_half(c, V1, R(S3) - 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, T2, R(T1) + R(V0));
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, V1, R(V1) << 3);
    load_half(c, V0, R(S3) - 0x6);
    set_reg(c, A1, R(T1) + R(V1));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, A2, R(T1) + R(V0));
    gte_write_data(c, 0, MEM_R32(R(T2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T2) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(A1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(A1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(A2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(A2) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x1400006);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x180);
    MEM_W32(R(V0), gte_read_data(c, 24));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x180);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80023B60;
    MEM_W32(R(S1) + 0x8, gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S1) + 0x14, gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S1) + 0x20, gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x184);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    set_reg(c, A0, R(SP) + 0x188);
    set_reg(c, V1, R(SP) + 0x18c);
    set_reg(c, V0, R(SP) + 0x190);
    MEM_W32(R(A0), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x158002d);
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, V0, R(S3) - 0x4);
    guest_nop(c);
    store_half(c, R(S1) + 0xc, R(V0));
    load_half(c, V0, R(S3) - 0x2);
    guest_nop(c);
    store_half(c, R(S1) + 0x18, R(V0));
    load_half(c, V0, R(S3));
    guest_nop(c);
    store_half(c, R(S1) + 0x24, R(V0));
    set_reg(c, V0, R(SP) + 0x194);
    MEM_W32(R(V0), gte_read_data(c, 7));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, 0xff);
    store_half(c, R(S1) + 0x1a, R(T3));
    store_half(c, R(S1) + 0xe, R(T6));
    load_word(c, V0, R(SP) + 0x194);
    load_signed_half(c, V1, R(T2) + 0x6);
    set_reg(c, V0, R(V0) & 0x7ff);
    set_reg(c, V1, R(V1) + R(FP));
    store_word(c, R(SP) + 0x194, R(V0));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x198, R(V1));
        if (guest_branch(c, taken))
            goto L_8002389C;
    }
    set_reg(c, T0, R(V1));
L_8002389C:;
    set_reg(c, V0, R(T0) << 8);
    set_reg(c, V1, R(T0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, A3, R(SP) + 0x188);
    load_word_hi(c, A0, 0x8008f108);
    set_reg(c, V1, R(T0) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(A3));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x198, R(V1));
        if (guest_branch(c, taken))
            goto L_80023900;
    }
    set_reg(c, V0, R(A3) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x188, R(V0));
    set_reg(c, V0, R(SP) + 0x198);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T8, R(SP) + 0x188);
    guest_nop(c);
    gte_write_data(c, 8, R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S1) + 0x4);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80023904;
L_80023900:;
    store_word(c, R(S1) + 0x4, R(V1));
L_80023904:;
    load_signed_half(c, V0, R(A1) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(FP));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x19c, R(V1));
        if (guest_branch(c, taken))
            goto L_80023920;
    }
    set_reg(c, A0, R(V1));
L_80023920:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T0, R(SP) + 0x18c);
    load_word_hi(c, A3, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x19c, R(V1));
        if (guest_branch(c, taken))
            goto L_80023984;
    }
    set_reg(c, V0, R(T0) - R(A3));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x18c, R(V0));
    set_reg(c, V0, R(SP) + 0x19c);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T8, R(SP) + 0x18c);
    guest_nop(c);
    gte_write_data(c, 8, R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S1) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80023988;
L_80023984:;
    store_word(c, R(S1) + 0x10, R(V1));
L_80023988:;
    load_signed_half(c, V0, R(A2) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(FP));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x1a0, R(V1));
        if (guest_branch(c, taken))
            goto L_800239A4;
    }
    set_reg(c, A0, R(V1));
L_800239A4:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T0, R(SP) + 0x190);
    load_word_hi(c, A3, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x1a0, R(V1));
        if (guest_branch(c, taken))
            goto L_80023A08;
    }
    set_reg(c, V0, R(T0) - R(A3));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x190, R(V0));
    set_reg(c, V0, R(SP) + 0x1a0);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T8, R(SP) + 0x190);
    guest_nop(c);
    gte_write_data(c, 8, R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S1) + 0x1c);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    R(V0) = 0x9;
    guest_branch(c, true);
    goto L_80023A10;
L_80023A08:;
    store_word(c, R(S1) + 0x1c, R(V1));
    set_reg(c, V0, 0x9);
L_80023A10:;
    store_byte(c, R(S1) + 0x3, R(V0));
    set_reg(c, V0, 0x34);
    store_byte(c, R(S1) + 0x7, R(V0));
    load_word(c, A3, R(SP) + 0x194);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A3) < 351);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S6) + 0x4;
        if (guest_branch(c, taken))
            goto L_80023A44;
    }
    load_word(c, V0, R(SP) + 0x184);
    set_reg(c, V1, 0x00020000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S6) + 0x4;
        if (guest_branch(c, taken))
            goto L_80023B0C;
    }
L_80023A44:;
    set_reg(c, V0, (s32)R(V0) < 768);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(T7) << 2;
        if (guest_branch(c, taken))
            goto L_8002377C;
    }
    load_half(c, V0, R(S3) - 0x2);
    load_half(c, A3, R(S3) - 0x4);
    store_word(c, R(SP) + 0x10, R(V0));
    load_half(c, V0, R(S3));
    guest_nop(c);
    store_word(c, R(SP) + 0x14, R(V0));
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x18, R(V0));
    load_word(c, V0, R(S1) + 0x10);
    guest_nop(c);
    store_word(c, R(SP) + 0x1c, R(V0));
    load_word(c, V0, R(S1) + 0x1c);
    store_word(c, R(SP) + 0x24, R(T3));
    store_word(c, R(SP) + 0x28, R(T6));
    store_word(c, R(SP) + 0x2c, R(S1));
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(SP) + 0x188);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x30, R(V0));
    load_word(c, V0, R(SP) + 0x18c);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x34, R(V0));
    load_word(c, V0, R(SP) + 0x190);
    set_reg(c, A0, R(T2));
    store_word(c, R(SP) + 0x1c8, R(T1));
    store_word(c, R(SP) + 0x1cc, R(T3));
    store_word(c, R(SP) + 0x1d0, R(T5));
    store_word(c, R(SP) + 0x1d4, R(T6));
    store_word(c, R(SP) + 0x1d8, R(T7));
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(SP) + 0x38, R(V0));
    guest_call(c, 0x8001fce8, 0x80023adc);
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, S1, R(S1) + R(V1));
    load_word(c, T1, R(SP) + 0x1c8);
    load_word(c, T3, R(SP) + 0x1cc);
    load_word(c, T5, R(SP) + 0x1d0);
    load_word(c, T6, R(SP) + 0x1d4);
    load_word(c, T7, R(SP) + 0x1d8);
    set_reg(c, S6, R(S6) + R(V0));
    MEM_W32(R(SP) + 0x198, R(V0));
    guest_branch(c, true);
    goto L_80023B60;
L_80023B0C:;
    set_reg(c, A1, 0x00ff0000);
    set_reg(c, A1, R(A1) | 0xffff);
    set_reg(c, S6, R(S6) + 0x1);
    set_reg(c, V1, R(A3) + R(T7));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, A2, 0xff000000);
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, A0, R(S1));
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(A2));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, A0, R(A0) | R(V0));
    set_reg(c, A1, R(S1) & R(A1));
    store_word(c, R(S1), R(A0));
    load_word(c, V0, R(V1));
    set_reg(c, S1, R(S1) + 0x28);
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V0, R(V0) | R(A1));
    store_word(c, R(V1), R(V0));
L_80023B60:;
    set_reg(c, S3, R(S3) + 0xa);
    set_reg(c, S4, R(S4) + 0x1);
    set_reg(c, V0, R(S4) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(S2) = R(S2) + 0xa;
        if (guest_branch(c, taken))
            goto L_80023770;
    }
L_80023B74:;
    load_half(c, S7, R(S2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S7) == 0))
        goto L_800240C4;
    {
        const bool taken = R(S7) == 0;
        R(S4) = 0;
        if (guest_branch(c, taken))
            goto L_800240C4;
    }
    set_address(c, T5, 0x800d7c18);
    set_reg(c, S3, R(SP) + 0x50);
    set_reg(c, S2, R(S2) + 0x10);
L_80023B9C:;
    set_reg(c, V0, (s32)R(S5) < 896);
    if (guest_branch(c, R(V0) != 0))
        goto L_80023BBC;
L_80023BA8:;
    set_reg(c, V0, 0x1e);
    store_word(c, R(T5), R(V0));
    set_reg(c, V0, 0x1);
    MEM_W32(R(T5) + 0x4, R(V0));
    guest_branch(c, true);
    goto L_800240C4;
L_80023BBC:;
    load_half(c, V1, R(S2) - 0xa);
    load_half(c, A0, R(S2) - 0x8);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, T2, R(S3) + R(V0));
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, A1, R(S3) + R(V1));
    set_reg(c, V0, R(A0) & 0xff);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, A2, R(S3) + R(V0));
    gte_write_data(c, 0, MEM_R32(R(T2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T2) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 2, MEM_R32(R(A1)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 3, MEM_R32(R(A1) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 4, MEM_R32(R(A2)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 5, MEM_R32(R(A2) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0280030);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(A0) >> 8);
    set_reg(c, A0, R(A0) << 3);
    set_reg(c, A3, R(S3) + R(A0));
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x1400006);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x180);
    MEM_W32(R(V0), gte_read_data(c, 24));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x180);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800240B4;
    MEM_W32(R(S0) + 0x8, gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S0) + 0x14, gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(S0) + 0x20, gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x184);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    set_reg(c, A0, R(SP) + 0x188);
    set_reg(c, V1, R(SP) + 0x18c);
    set_reg(c, V0, R(SP) + 0x190);
    MEM_W32(R(A0), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 0, MEM_R32(R(A3)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(A3) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, V0, R(S2) - 0x6);
    guest_nop(c);
    store_half(c, R(S0) + 0xc, R(V0));
    load_half(c, V0, R(S2) - 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x18, R(V0));
    load_half(c, V0, R(S2) - 0x2);
    guest_nop(c);
    store_half(c, R(S0) + 0x24, R(V0));
    load_half(c, V0, R(S2));
    guest_nop(c);
    store_half(c, R(S0) + 0x30, R(V0));
    set_reg(c, V0, R(SP) + 0x1a4);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S0) + 0x2c);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x1a8);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    set_reg(c, T0, 0xff);
    store_half(c, R(S0) + 0x1a, R(T3));
    store_half(c, R(S0) + 0xe, R(T6));
    load_word(c, V1, R(SP) + 0x184);
    load_word(c, A0, R(SP) + 0x1a8);
    load_word(c, T1, R(SP) + 0x188);
    load_word(c, V0, R(SP) + 0x18c);
    set_reg(c, V1, R(V1) | R(A0));
    set_reg(c, V0, R(T1) + R(V0));
    store_word(c, R(SP) + 0x184, R(V1));
    load_word(c, V1, R(SP) + 0x190);
    load_word(c, A0, R(SP) + 0x1a4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    load_signed_half(c, V1, R(T2) + 0x6);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(SP) + 0x194, R(V0));
    set_reg(c, V1, R(V1) + R(FP));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x198, R(V1));
        if (guest_branch(c, taken))
            goto L_80023D2C;
    }
    set_reg(c, T0, R(V1));
L_80023D2C:;
    set_reg(c, V0, R(T0) << 8);
    set_reg(c, V1, R(T0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, A0, 0x8008f108);
    set_reg(c, V1, R(T0) + R(V0));
    set_reg(c, V0, (s32)R(A0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x198, R(V1));
        if (guest_branch(c, taken))
            goto L_80023D8C;
    }
    set_reg(c, V0, R(T1) - R(A0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x188, R(V0));
    set_reg(c, V0, R(SP) + 0x198);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T8, R(SP) + 0x188);
    guest_nop(c);
    gte_write_data(c, 8, R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S0) + 0x4);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80023D90;
L_80023D8C:;
    store_word(c, R(S0) + 0x4, R(V1));
L_80023D90:;
    load_signed_half(c, V0, R(A1) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(FP));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x19c, R(V1));
        if (guest_branch(c, taken))
            goto L_80023DAC;
    }
    set_reg(c, A0, R(V1));
L_80023DAC:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T1, R(SP) + 0x18c);
    load_word_hi(c, T0, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x19c, R(V1));
        if (guest_branch(c, taken))
            goto L_80023E10;
    }
    set_reg(c, V0, R(T1) - R(T0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x18c, R(V0));
    set_reg(c, V0, R(SP) + 0x19c);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T8, R(SP) + 0x18c);
    guest_nop(c);
    gte_write_data(c, 8, R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S0) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80023E14;
L_80023E10:;
    store_word(c, R(S0) + 0x10, R(V1));
L_80023E14:;
    load_signed_half(c, V0, R(A2) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(FP));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x1a0, R(V1));
        if (guest_branch(c, taken))
            goto L_80023E30;
    }
    set_reg(c, A0, R(V1));
L_80023E30:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T1, R(SP) + 0x190);
    load_word_hi(c, T0, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x1a0, R(V1));
        if (guest_branch(c, taken))
            goto L_80023E94;
    }
    set_reg(c, V0, R(T1) - R(T0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x190, R(V0));
    set_reg(c, V0, R(SP) + 0x1a0);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T8, R(SP) + 0x190);
    guest_nop(c);
    gte_write_data(c, 8, R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S0) + 0x1c);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80023E98;
L_80023E94:;
    store_word(c, R(S0) + 0x1c, R(V1));
L_80023E98:;
    load_signed_half(c, V0, R(A3) + 0x6);
    set_reg(c, A0, 0xff);
    set_reg(c, V1, R(V0) + R(FP));
    set_reg(c, V0, (s32)R(V1) < 256);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x1ac, R(V1));
        if (guest_branch(c, taken))
            goto L_80023EB4;
    }
    set_reg(c, A0, R(V1));
L_80023EB4:;
    set_reg(c, V0, R(A0) << 8);
    set_reg(c, V1, R(A0) << 16);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T1, R(SP) + 0x1a4);
    load_word_hi(c, T0, 0x8008f108);
    set_reg(c, V1, R(A0) + R(V0));
    set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x1ac, R(V1));
        if (guest_branch(c, taken))
            goto L_80023F18;
    }
    set_reg(c, V0, R(T1) - R(T0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x1a4, R(V0));
    set_reg(c, V0, R(SP) + 0x1ac);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T8, R(SP) + 0x1a4);
    guest_nop(c);
    gte_write_data(c, 8, R(T8));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S0) + 0x28);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80023F1C;
L_80023F18:;
    store_word(c, R(S0) + 0x28, R(V1));
L_80023F1C:;
    load_word(c, V0, R(SP) + 0x194);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x194, R(V0));
    set_reg(c, V0, 0xc);
    store_byte(c, R(S0) + 0x3, R(V0));
    set_reg(c, V0, 0x3c);
    store_byte(c, R(S0) + 0x7, R(V0));
    load_word(c, T0, R(SP) + 0x194);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T0) < 351);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S5) + 0x4;
        if (guest_branch(c, taken))
            goto L_80023F64;
    }
    load_word(c, V0, R(SP) + 0x184);
    set_reg(c, V1, 0x00020000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S5) + 0x4;
        if (guest_branch(c, taken))
            goto L_80024060;
    }
L_80023F64:;
    set_reg(c, V0, (s32)R(V0) < 896);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(T7) << 2;
        if (guest_branch(c, taken))
            goto L_80023BA8;
    }
    load_half(c, V0, R(S2) - 0x6);
    guest_nop(c);
    store_word(c, R(SP) + 0x10, R(V0));
    load_half(c, V0, R(S2) - 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x14, R(V0));
    load_half(c, V0, R(S2) - 0x2);
    guest_nop(c);
    store_word(c, R(SP) + 0x18, R(V0));
    load_half(c, V0, R(S2));
    guest_nop(c);
    store_word(c, R(SP) + 0x1c, R(V0));
    load_word(c, V0, R(S0) + 0x4);
    guest_nop(c);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(S0) + 0x10);
    guest_nop(c);
    store_word(c, R(SP) + 0x24, R(V0));
    load_word(c, V0, R(S0) + 0x1c);
    guest_nop(c);
    store_word(c, R(SP) + 0x28, R(V0));
    load_word(c, V0, R(S0) + 0x28);
    store_word(c, R(SP) + 0x30, R(T3));
    store_word(c, R(SP) + 0x34, R(T6));
    store_word(c, R(SP) + 0x38, R(S0));
    store_word(c, R(SP) + 0x2c, R(V0));
    load_word(c, V0, R(SP) + 0x188);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x3c, R(V0));
    load_word(c, V0, R(SP) + 0x18c);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x40, R(V0));
    load_word(c, V0, R(SP) + 0x190);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x44, R(V0));
    load_word(c, V0, R(SP) + 0x1a4);
    set_reg(c, A0, R(T2));
    store_word(c, R(SP) + 0x1cc, R(T3));
    store_word(c, R(SP) + 0x1d0, R(T5));
    store_word(c, R(SP) + 0x1d4, R(T6));
    store_word(c, R(SP) + 0x1d8, R(T7));
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(SP) + 0x48, R(V0));
    guest_call(c, 0x80020144, 0x8002402c);
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, S0, R(S0) + R(V1));
    load_word(c, T3, R(SP) + 0x1cc);
    load_word(c, T5, R(SP) + 0x1d0);
    load_word(c, T6, R(SP) + 0x1d4);
    load_word(c, T7, R(SP) + 0x1d8);
    set_reg(c, S5, R(S5) + R(V0));
    MEM_W32(R(SP) + 0x198, R(V0));
    guest_branch(c, true);
    goto L_800240B4;
L_80024060:;
    set_reg(c, A1, 0x00ff0000);
    set_reg(c, A1, R(A1) | 0xffff);
    set_reg(c, S5, R(S5) + 0x1);
    set_reg(c, V1, R(T0) + R(T7));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, A2, 0xff000000);
    load_word_hi(c, V0, 0x8008f05c);
    load_word(c, A0, R(S0));
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(A2));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, A0, R(A0) | R(V0));
    set_reg(c, A1, R(S0) & R(A1));
    store_word(c, R(S0), R(A0));
    load_word(c, V0, R(V1));
    set_reg(c, S0, R(S0) + 0x34);
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V0, R(V0) | R(A1));
    store_word(c, R(V1), R(V0));
L_800240B4:;
    set_reg(c, S4, R(S4) + 0x1);
    set_reg(c, V0, R(S4) < R(S7));
    {
        const bool taken = R(V0) != 0;
        R(S2) = R(S2) + 0xc;
        if (guest_branch(c, taken))
            goto L_80023B9C;
    }
L_800240C4:;
    store_word_at(c, 0x8008f0ac, R(S0));
    store_word_at(c, 0x8008f0a8, R(S1));
    store_word_at(c, 0x8008f048, R(S5));
    store_word_at(c, 0x8008f044, R(S6));
L_800240E4:;
    load_word(c, RA, R(SP) + 0x204);
    load_word(c, FP, R(SP) + 0x200);
    load_word(c, S7, R(SP) + 0x1fc);
    load_word(c, S6, R(SP) + 0x1f8);
    load_word(c, S5, R(SP) + 0x1f4);
    load_word(c, S4, R(SP) + 0x1f0);
    load_word(c, S3, R(SP) + 0x1ec);
    load_word(c, S2, R(SP) + 0x1e8);
    load_word(c, S1, R(SP) + 0x1e4);
    load_word(c, S0, R(SP) + 0x1e0);
    set_reg(c, SP, R(SP) + 0x208);
    guest_return(c);
    return true;
}

bool nc_psx2_80024118(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x90);
    store_word(c, R(SP) + 0x70, R(S2));
    set_reg(c, S2, 0);
    set_reg(c, T2, 0);
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    load_word(c, T6, R(SP) + 0xa0);
    load_word(c, T1, R(SP) + 0xa4);
    load_word(c, V1, R(GP) + 0x328);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x88, R(FP));
    store_word(c, R(SP) + 0x84, R(S7));
    store_word(c, R(SP) + 0x80, R(S6));
    store_word(c, R(SP) + 0x7c, R(S5));
    store_word(c, R(SP) + 0x78, R(S4));
    store_word(c, R(SP) + 0x74, R(S3));
    store_word(c, R(SP) + 0x6c, R(S1));
    store_word(c, R(SP) + 0x68, R(S0));
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, T0, R(V0) + 0x1c);
    load_word(c, V1, R(V0) + 0x18);
    load_word(c, V0, R(V0) + 0x4);
    load_signed_half(c, S5, R(T0));
    set_reg(c, T0, R(T0) + 0x2);
    load_signed_half(c, S4, R(T0));
    set_reg(c, A0, R(V0) & 0xf);
    {
        const bool taken = R(A0) == 0;
        R(T0) = R(T0) + 0x2;
        if (guest_branch(c, taken))
            goto L_80024A10;
    }
    set_reg(c, T3, R(T1) + 0x6);
L_8002418C:;
    set_reg(c, V0, R(V1) & 0x7);
    load_signed_half(c, S6, R(T0));
    load_signed_half(c, S7, R(T0) + 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x8;
        if (guest_branch(c, taken))
            goto L_800241A8;
    }
    {
        const bool taken = R(T2) == R(A1);
        R(V0) = R(V1) & 0xf;
        if (guest_branch(c, taken))
            goto L_800241C4;
    }
L_800241A8:;
    if (guest_branch(c, R(V0) == 0))
        goto L_800249F4;
    load_signed_half(c, V0, R(T0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    R(T0) = R(T0) + R(V0);
    guest_branch(c, true);
    goto L_800249F4;
L_800241C4:;
    load_signed_half(c, V0, R(T0) + 0x4);
    guest_nop(c);
    store_word(c, R(A2), R(V0));
    load_signed_half(c, V0, R(T0) + 0x6);
    guest_nop(c);
    store_word(c, R(A3), R(V0));
    set_reg(c, V0, R(V1) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(A0) = 0x6;
        if (guest_branch(c, taken))
            goto L_80024300;
    }
    load_signed_half(c, V0, R(T0) + 0x16);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(V0) + 0xc);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    load_signed_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, A2, R(V0) << 16);
    set_reg(c, T2, (u32)((s32)R(A2) >> 16));
    {
        const bool taken = R(T2) == 0;
        R(A1) = R(T2) & 0xff;
        if (guest_branch(c, taken))
            goto L_80024278;
    }
    {
        const bool taken = R(A1) == 0;
        R(V1) = R(A0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8002425C;
    }
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, A0, R(V1) + R(V0));
L_8002425C:;
    set_reg(c, V0, R(T2) & 0xff00);
    {
        const bool taken = R(V0) == 0;
        R(V1) = (u32)((s32)R(A2) >> 24);
        if (guest_branch(c, taken))
            goto L_80024278;
    }
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A0, R(A0) + R(V0));
L_80024278:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    load_half(c, V0, R(V0) + 0x6);
    guest_nop(c);
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, T2, (u32)((s32)R(A1) >> 16));
    {
        const bool taken = R(T2) == 0;
        R(V0) = R(T2) & 0xff;
        if (guest_branch(c, taken))
            goto L_800242C0;
    }
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(A0) + 0x1;
        if (guest_branch(c, taken))
            goto L_800242A8;
    }
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_800242A8:;
    set_reg(c, V0, R(T2) & 0xff00);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(A0) + 0x1;
        if (guest_branch(c, taken))
            goto L_800242C0;
    }
    set_reg(c, V0, (u32)((s32)R(A1) >> 24));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V1) + R(V0));
L_800242C0:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    load_signed_half(c, V1, R(V0) + 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(T0));
    load_signed_half(c, V1, R(V0) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + 0x6);
L_80024300:;
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, T0, R(T0) + R(V0));
    load_half(c, T4, R(T0) + 0x2);
    load_half(c, T8, R(T0));
    load_half(c, T5, R(T0) + 0x4);
    load_half(c, S3, R(T0) + 0x6);
    load_half(c, FP, R(T0) + 0x8);
    load_half(c, S1, R(T0) + 0xa);
    set_reg(c, T0, R(T0) + 0xc);
    set_reg(c, V0, R(S1) << 16);
    set_reg(c, T2, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(T2) << 2);
    set_reg(c, A0, R(T0) + R(V0));
    load_signed_half(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(T8) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(A2) = R(A0) + 0x4;
        if (guest_branch(c, taken))
            goto L_800243EC;
    }
    set_reg(c, A2, R(A0) + 0x5);
    store_half(c, R(T1), R(S5));
    set_reg(c, T1, R(T1) + 0x8);
    set_reg(c, A1, R(T0));
    store_half(c, R(T3) - 0x2, R(S4));
    store_half(c, R(T3) - 0x4, R(T4));
    load_byte(c, V0, R(A0) + 0x4);
    set_reg(c, A3, 0);
    store_half(c, R(T3), R(V0));
    {
        const bool taken = (s32)R(T2) <= 0;
        R(T3) = R(T3) + 0x8;
        if (guest_branch(c, taken))
            goto L_800243C8;
    }
    set_reg(c, A0, R(T2));
    set_reg(c, V1, R(T1) + 0x6);
L_8002438C:;
    set_reg(c, A3, R(A3) + 0x1);
    load_half(c, V0, R(A1));
    set_reg(c, T3, R(T3) + 0x8);
    store_half(c, R(T1), R(V0));
    load_half(c, V0, R(A1) + 0x2);
    set_reg(c, A1, R(A1) + 0x4);
    set_reg(c, T1, R(T1) + 0x8);
    store_half(c, R(V1) - 0x4, R(T4));
    store_half(c, R(V1) - 0x2, R(V0));
    load_byte(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x1);
    store_half(c, R(V1), R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_8002438C;
    }
L_800243C8:;
    store_half(c, R(T1), R(S6));
    store_half(c, R(T3) - 0x2, R(S7));
    store_half(c, R(T3) - 0x4, R(T4));
    load_byte(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, T1, R(T1) + 0x8);
    set_reg(c, T4, R(T5));
    store_half(c, R(T3), R(V0));
    set_reg(c, T3, R(T3) + 0x8);
L_800243EC:;
    set_reg(c, V0, R(T8) & 0xff);
    set_reg(c, V0, R(V0) + 0x1);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(T2) = 0;
        if (guest_branch(c, taken))
            goto L_800244C4;
    }
    set_reg(c, T7, R(S1) << 16);
    set_reg(c, S0, (u32)((s32)R(T7) >> 16));
    store_word(c, R(SP) + 0x60, R(S0));
    set_reg(c, T9, R(V0));
    set_reg(c, A0, R(T1) + 0x6);
L_80024410:;
    store_half(c, R(T1), R(S5));
    store_half(c, R(A0) - 0x2, R(S4));
    store_half(c, R(A0) - 0x4, R(T4));
    load_byte(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, T3, R(T3) + 0x8);
    set_reg(c, T1, R(T1) + 0x8);
    set_reg(c, A1, R(T0));
    set_reg(c, A3, 0);
    store_half(c, R(A0), R(V0));
    load_word(c, S0, R(SP) + 0x60);
    guest_nop(c);
    {
        const bool taken = (s32)R(S0) <= 0;
        R(A0) = R(A0) + 0x8;
        if (guest_branch(c, taken))
            goto L_80024490;
    }
    set_reg(c, T5, (u32)((s32)R(T7) >> 16));
    set_reg(c, V1, R(T1) + 0x6);
L_80024450:;
    set_reg(c, A3, R(A3) + 0x1);
    set_reg(c, A0, R(A0) + 0x8);
    load_half(c, V0, R(A1));
    set_reg(c, T3, R(T3) + 0x8);
    store_half(c, R(T1), R(V0));
    load_half(c, V0, R(A1) + 0x2);
    set_reg(c, A1, R(A1) + 0x4);
    set_reg(c, T1, R(T1) + 0x8);
    store_half(c, R(V1) - 0x4, R(T4));
    store_half(c, R(V1) - 0x2, R(V0));
    load_byte(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x1);
    store_half(c, R(V1), R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T5));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_80024450;
    }
L_80024490:;
    store_half(c, R(T1), R(S6));
    store_half(c, R(A0) - 0x2, R(S7));
    store_half(c, R(A0) - 0x4, R(T4));
    load_byte(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, T3, R(T3) + 0x8);
    set_reg(c, T1, R(T1) + 0x8);
    set_reg(c, T4, R(T4) - R(FP));
    set_reg(c, T2, R(T2) + 0x1);
    store_half(c, R(A0), R(V0));
    set_reg(c, V0, (s32)R(T2) < (s32)R(T9));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x8;
        if (guest_branch(c, taken))
            goto L_80024410;
    }
L_800244C4:;
    set_reg(c, V0, R(T8) & 0x8000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) << 16;
        if (guest_branch(c, taken))
            goto L_80024564;
    }
    store_half(c, R(T1), R(S5));
    store_half(c, R(T3) - 0x2, R(S4));
    store_half(c, R(T3) - 0x4, R(S3));
    load_byte(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, T1, R(T1) + 0x8);
    set_reg(c, A1, R(T0));
    set_reg(c, A3, 0);
    store_half(c, R(T3), R(V0));
    set_reg(c, V0, R(S1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    {
        const bool taken = (s32)R(V0) <= 0;
        R(T3) = R(T3) + 0x8;
        if (guest_branch(c, taken))
            goto L_80024548;
    }
    set_reg(c, A0, R(V0));
    set_reg(c, V1, R(T1) + 0x6);
L_8002450C:;
    set_reg(c, A3, R(A3) + 0x1);
    load_half(c, V0, R(A1));
    set_reg(c, T3, R(T3) + 0x8);
    store_half(c, R(T1), R(V0));
    load_half(c, V0, R(A1) + 0x2);
    set_reg(c, A1, R(A1) + 0x4);
    set_reg(c, T1, R(T1) + 0x8);
    store_half(c, R(V1) - 0x4, R(S3));
    store_half(c, R(V1) - 0x2, R(V0));
    load_byte(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x1);
    store_half(c, R(V1), R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_8002450C;
    }
L_80024548:;
    store_half(c, R(T1), R(S6));
    store_half(c, R(T3) - 0x2, R(S7));
    store_half(c, R(T3) - 0x4, R(S3));
    load_byte(c, V0, R(A2));
    set_reg(c, T1, R(T1) + 0x8);
    store_half(c, R(T3), R(V0));
    set_reg(c, V0, R(S1) << 16);
L_80024564:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 14));
    set_reg(c, T0, R(T0) + R(V0));
    load_signed_half(c, T2, R(T0));
    guest_nop(c);
    if (guest_branch(c, R(T2) == 0))
        goto L_800245C0;
    {
        const bool taken = (s32)R(T2) <= 0;
        R(A3) = 0;
        if (guest_branch(c, taken))
            goto L_800245C0;
    }
    set_reg(c, V1, R(T0) + 0x6);
    set_reg(c, A0, R(T1) + 0x4);
L_8002458C:;
    set_reg(c, T0, R(T0) + 0x6);
    load_half(c, V0, R(V1) - 0x4);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(T1), R(V0));
    load_half(c, V0, R(V1) - 0x2);
    set_reg(c, T1, R(T1) + 0x8);
    store_half(c, R(A0) - 0x2, R(V0));
    load_half(c, V0, R(V1));
    set_reg(c, V1, R(V1) + 0x6);
    store_half(c, R(A0), R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x8;
        if (guest_branch(c, taken))
            goto L_8002458C;
    }
L_800245C0:;
    load_signed_half(c, V0, R(T0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T0, R(T0) + R(V0));
    load_signed_half(c, T2, R(T0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(T2) == 0))
        goto L_80024740;
    set_reg(c, T4, R(T2) & 0xff);
    if (guest_branch(c, R(T4) == 0))
        goto L_80024690;
    set_reg(c, S2, R(S2) + R(T4));
    set_reg(c, A3, 0);
    load_half(c, T1, R(T0) + 0x6);
    load_half(c, T3, R(T0) + 0x8);
    set_reg(c, V1, R(T1) & 0xff00);
    set_reg(c, V0, R(T3) & 0xff);
    set_reg(c, T5, R(V1) | R(V0));
    set_reg(c, V1, R(T1) & 0xff);
    set_reg(c, V0, R(T3) & 0xff00);
    {
        const bool taken = R(T4) == 0;
        R(V1) = R(V1) | R(V0);
        if (guest_branch(c, taken))
            goto L_8002468C;
    }
    set_reg(c, A1, R(T6) + 0x10);
    set_reg(c, A2, R(T0) + 0xe);
L_80024620:;
    store_half(c, R(A1) + 0x2, 0);
    load_byte(c, V0, R(A2) - 0x4);
    guest_nop(c);
    store_half(c, R(T6), R(V0));
    load_half(c, V0, R(A2) - 0x4);
    set_reg(c, T0, R(T0) + 0x6);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(A1) - 0xe, R(V0));
    load_byte(c, V0, R(A2) - 0x2);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(A1) - 0xc, R(V0));
    load_half(c, V0, R(A2) - 0x2);
    set_reg(c, T6, R(T6) + 0x14);
    store_half(c, R(A1) - 0x8, R(T1));
    store_half(c, R(A1) - 0x6, R(T5));
    store_half(c, R(A1) - 0x4, R(V1));
    store_half(c, R(A1) - 0x2, R(T3));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(A1) - 0xa, R(V0));
    load_half(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x6);
    store_half(c, R(A1), R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T4));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0x14;
        if (guest_branch(c, taken))
            goto L_80024620;
    }
L_8002468C:;
    set_reg(c, T0, R(T0) + 0x4);
L_80024690:;
    set_reg(c, T2, (u32)((s32)R(T2) >> 8));
    if (guest_branch(c, R(T2) == 0))
        goto L_80024740;
    set_reg(c, S2, R(S2) + R(T2));
    set_reg(c, A3, 0);
    load_half(c, T1, R(T0) + 0x6);
    load_half(c, T3, R(T0) + 0x8);
    set_reg(c, V1, R(T1) & 0xff00);
    set_reg(c, V0, R(T3) & 0xff);
    set_reg(c, T5, R(V1) | R(V0));
    set_reg(c, V1, R(T1) & 0xff);
    set_reg(c, V0, R(T3) & 0xff00);
    {
        const bool taken = (s32)R(T2) <= 0;
        R(V1) = R(V1) | R(V0);
        if (guest_branch(c, taken))
            goto L_8002473C;
    }
    set_reg(c, A1, R(T6) + 0x10);
    set_reg(c, A2, R(T0) + 0xe);
L_800246D0:;
    store_half(c, R(A1) + 0x2, 0);
    load_byte(c, V0, R(A2) - 0x4);
    guest_nop(c);
    store_half(c, R(T6), R(V0));
    load_half(c, V0, R(A2) - 0x4);
    set_reg(c, T0, R(T0) + 0x6);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(A1) - 0xe, R(V0));
    load_byte(c, V0, R(A2) - 0x2);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(A1) - 0xc, R(V0));
    load_half(c, V0, R(A2) - 0x2);
    set_reg(c, T6, R(T6) + 0x14);
    store_half(c, R(A1) - 0x8, R(T1));
    store_half(c, R(A1) - 0x6, R(T5));
    store_half(c, R(A1) - 0x4, R(V1));
    store_half(c, R(A1) - 0x2, R(T3));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(A1) - 0xa, R(V0));
    load_half(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x6);
    store_half(c, R(A1), R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0x14;
        if (guest_branch(c, taken))
            goto L_800246D0;
    }
L_8002473C:;
    set_reg(c, T0, R(T0) + 0x4);
L_80024740:;
    load_signed_half(c, T2, R(T0) + 0x6);
    guest_nop(c);
    if (guest_branch(c, R(T2) == 0))
        goto L_800248A8;
    set_reg(c, T4, R(T2) & 0xff);
    if (guest_branch(c, R(T4) == 0))
        goto L_800247FC;
    set_reg(c, S2, R(S2) + R(T4));
    load_half(c, T7, R(T0) + 0x8);
    {
        const bool taken = R(T4) == 0;
        R(A3) = 0;
        if (guest_branch(c, taken))
            goto L_800247F8;
    }
    set_reg(c, A2, R(T0) + 0xc);
    set_reg(c, A1, R(T6) + 0x10);
L_80024774:;
    set_reg(c, T0, R(T0) + 0x8);
    load_half(c, T1, R(A2) + 0x2);
    load_half(c, T3, R(A2) + 0x4);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(A1) + 0x2, 0);
    load_byte(c, V1, R(A2) - 0x2);
    set_reg(c, A0, R(T1) & 0xff00);
    set_reg(c, V0, R(T3) & 0xff);
    set_reg(c, T5, R(A0) | R(V0));
    set_reg(c, A0, R(T1) & 0xff);
    store_half(c, R(T6), R(V1));
    set_reg(c, V1, R(T3) & 0xff00);
    load_half(c, V0, R(A2) - 0x2);
    set_reg(c, V1, R(A0) | R(V1));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(A1) - 0xe, R(V0));
    load_byte(c, V0, R(A2));
    set_reg(c, T6, R(T6) + 0x14);
    store_half(c, R(A1) - 0xc, R(V0));
    load_half(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x8);
    store_half(c, R(A1) - 0x8, R(T1));
    store_half(c, R(A1) - 0x6, R(T5));
    store_half(c, R(A1) - 0x4, R(V1));
    store_half(c, R(A1) - 0x2, R(T3));
    store_half(c, R(A1), R(T7));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(A1) - 0xa, R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T4));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0x14;
        if (guest_branch(c, taken))
            goto L_80024774;
    }
L_800247F8:;
    set_reg(c, T0, R(T0) + 0x2);
L_800247FC:;
    set_reg(c, T2, (u32)((s32)R(T2) >> 8));
    if (guest_branch(c, R(T2) == 0))
        goto L_800248A8;
    set_reg(c, S2, R(S2) + R(T2));
    load_half(c, T7, R(T0) + 0x8);
    {
        const bool taken = (s32)R(T2) <= 0;
        R(A3) = 0;
        if (guest_branch(c, taken))
            goto L_800248A4;
    }
    set_reg(c, A2, R(T0) + 0xc);
    set_reg(c, A1, R(T6) + 0x10);
L_80024820:;
    set_reg(c, T0, R(T0) + 0x8);
    load_half(c, T1, R(A2) + 0x2);
    load_half(c, T3, R(A2) + 0x4);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(A1) + 0x2, 0);
    load_byte(c, V1, R(A2) - 0x2);
    set_reg(c, A0, R(T1) & 0xff00);
    set_reg(c, V0, R(T3) & 0xff);
    set_reg(c, T5, R(A0) | R(V0));
    set_reg(c, A0, R(T1) & 0xff);
    store_half(c, R(T6), R(V1));
    set_reg(c, V1, R(T3) & 0xff00);
    load_half(c, V0, R(A2) - 0x2);
    set_reg(c, V1, R(A0) | R(V1));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(A1) - 0xe, R(V0));
    load_byte(c, V0, R(A2));
    set_reg(c, T6, R(T6) + 0x14);
    store_half(c, R(A1) - 0xc, R(V0));
    load_half(c, V0, R(A2));
    set_reg(c, A2, R(A2) + 0x8);
    store_half(c, R(A1) - 0x8, R(T1));
    store_half(c, R(A1) - 0x6, R(T5));
    store_half(c, R(A1) - 0x4, R(V1));
    store_half(c, R(A1) - 0x2, R(T3));
    store_half(c, R(A1), R(T7));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(A1) - 0xa, R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0x14;
        if (guest_branch(c, taken))
            goto L_80024820;
    }
L_800248A4:;
    set_reg(c, T0, R(T0) + 0x2);
L_800248A8:;
    load_signed_half(c, T2, R(T0) + 0x8);
    guest_nop(c);
    if (guest_branch(c, R(T2) == 0))
        goto L_80024958;
    set_reg(c, S2, R(S2) + R(T2));
    {
        const bool taken = (s32)R(T2) <= 0;
        R(A3) = 0;
        if (guest_branch(c, taken))
            goto L_80024958;
    }
    set_reg(c, A0, R(T0) + 0x16);
    set_reg(c, V1, R(T6) + 0xe);
L_800248CC:;
    store_half(c, R(V1) + 0x4, 0);
    load_byte(c, V0, R(A0) - 0xc);
    guest_nop(c);
    store_half(c, R(T6), R(V0));
    load_half(c, V0, R(A0) - 0xc);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(V1) - 0xc, R(V0));
    load_byte(c, V0, R(A0) - 0xa);
    guest_nop(c);
    store_half(c, R(V1) - 0xa, R(V0));
    load_half(c, V0, R(A0) - 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(V1) - 0x8, R(V0));
    load_half(c, V0, R(A0) - 0x8);
    guest_nop(c);
    store_half(c, R(V1) + 0x2, R(V0));
    load_half(c, V0, R(A0) - 0x6);
    set_reg(c, T0, R(T0) + 0xe);
    store_half(c, R(V1) - 0x6, R(V0));
    load_half(c, V0, R(A0) - 0x4);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(V1) - 0x4, R(V0));
    load_half(c, V0, R(A0) - 0x2);
    set_reg(c, T6, R(T6) + 0x14);
    store_half(c, R(V1) - 0x2, R(V0));
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 0xe);
    store_half(c, R(V1), R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x14;
        if (guest_branch(c, taken))
            goto L_800248CC;
    }
L_80024958:;
    load_signed_half(c, T2, R(T0) + 0xa);
    guest_nop(c);
    {
        const bool taken = R(T2) == 0;
        R(V0) = R(S2) + 0x1;
        if (guest_branch(c, taken))
            goto L_80024A14;
    }
    set_reg(c, S2, R(S2) + R(T2));
    {
        const bool taken = (s32)R(T2) <= 0;
        R(A3) = 0;
        if (guest_branch(c, taken))
            goto L_800249EC;
    }
    set_reg(c, A0, R(T0) + 0x16);
    set_reg(c, V1, R(T6) + 0xc);
    set_reg(c, S0, 0x1);
L_80024980:;
    store_half(c, R(V1) + 0x6, R(S0));
    load_byte(c, V0, R(A0) - 0xa);
    guest_nop(c);
    store_half(c, R(T6), R(V0));
    load_half(c, V0, R(A0) - 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 24));
    store_half(c, R(V1) - 0xa, R(V0));
    load_half(c, V0, R(A0) - 0x8);
    guest_nop(c);
    store_half(c, R(V1) - 0x8, R(V0));
    load_half(c, V0, R(A0) - 0x6);
    guest_nop(c);
    store_half(c, R(V1) + 0x4, R(V0));
    load_half(c, V0, R(A0) - 0x4);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(V1) - 0x4, R(V0));
    load_half(c, V0, R(A0) - 0x2);
    set_reg(c, T6, R(T6) + 0x14);
    store_half(c, R(V1) - 0x2, R(V0));
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 0xc);
    store_half(c, R(V1), R(V0));
    set_reg(c, V0, (s32)R(A3) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x14;
        if (guest_branch(c, taken))
            goto L_80024980;
    }
L_800249EC:;
    R(V0) = R(S2) + 0x1;
    guest_branch(c, true);
    goto L_80024A14;
L_800249F4:;
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V1, (u32)((s32)R(V1) >> 4));
    set_reg(c, S5, R(S6));
    set_reg(c, S4, R(S7));
    set_reg(c, V0, (s32)R(T2) < (s32)R(A0));
    {
        const bool taken = R(V0) != 0;
        R(T0) = R(T0) + 0xa;
        if (guest_branch(c, taken))
            goto L_8002418C;
    }
L_80024A10:;
    set_reg(c, V0, 0);
L_80024A14:;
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

bool nc_psx2_80024A44(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    set_reg(c, A0, 0);
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    store_word(c, R(SP) + 0x20, R(RA));
    store_byte(c, R(SP) + 0x10, 0);
    store_byte(c, R(SP) + 0x11, 0);
    MEM_W8(R(SP) + 0x12, (u8)0);
    guest_call(c, 0x8007a450, 0x80024a68);
    load_word(c, RA, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80024A78(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x2c, R(RA));
    store_word(c, R(SP) + 0x28, R(S6));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, S2, R(A0) + 0x241c);
    load_word(c, S3, R(A0) + 0x2424);
    load_word(c, S6, R(A0) + 0x2420);
    if (guest_branch(c, R(S2) == 0))
        goto L_80024AE8;
    set_reg(c, S0, 0);
    set_reg(c, S5, 0x9);
    set_reg(c, S4, 0x2c);
    set_reg(c, S1, R(S2) + 0x7);
L_80024AC0:;
    set_reg(c, A0, R(S2));
    set_reg(c, A1, 0x1);
    store_byte(c, R(S1) - 0x4, R(S5));
    MEM_W8(R(S1), (u8)R(S4));
    guest_call(c, 0x800753bc, 0x80024ad4);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, S1, R(S1) + 0x28);
    set_reg(c, V0, R(S0) < 0x80u);
    {
        const bool taken = R(V0) != 0;
        R(S2) = R(S2) + 0x28;
        if (guest_branch(c, taken))
            goto L_80024AC0;
    }
L_80024AE8:;
    if (guest_branch(c, R(S3) == 0))
        goto L_80024B18;
    set_reg(c, S0, 0);
    set_reg(c, A1, 0xc);
    set_reg(c, A0, 0x3c);
    set_reg(c, V1, R(S3) + 0x7);
L_80024B00:;
    set_reg(c, S0, R(S0) + 0x1);
    store_byte(c, R(V1) - 0x4, R(A1));
    store_byte(c, R(V1), R(A0));
    set_reg(c, V0, R(S0) < 0x380u);
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x34;
        if (guest_branch(c, taken))
            goto L_80024B00;
    }
L_80024B18:;
    {
        const bool taken = R(S6) == 0;
        R(S0) = 0;
        if (guest_branch(c, taken))
            goto L_80024B44;
    }
    set_reg(c, A1, 0x9);
    set_reg(c, A0, 0x34);
    set_reg(c, V1, R(S6) + 0x7);
L_80024B2C:;
    set_reg(c, S0, R(S0) + 0x1);
    store_byte(c, R(V1) - 0x4, R(A1));
    store_byte(c, R(V1), R(A0));
    set_reg(c, V0, R(S0) < 0x300u);
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x28;
        if (guest_branch(c, taken))
            goto L_80024B2C;
    }
L_80024B44:;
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

bool nc_psx2_80024B70(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, T5, R(A0));
    set_reg(c, V0, R(T5) >> 9);
    set_reg(c, A0, R(A1) >> 9);
    set_reg(c, V1, 0x80);
    store_word(c, R(SP) + 0x18, R(RA));
    store_half(c, R(A2) + 0xe, R(V1));
    store_half(c, R(A2) + 0xc, R(V1));
    set_reg(c, V1, R(A0) << 6);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, A0, 0x800d0074);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T8, R(A0) + 0x4);
    set_reg(c, V0, R(V0) + R(T8));
    load_half(c, V0, R(V0));
    R(T8) = R(T8) + R(V0);
    guest_branch(c, true);
    goto L_80024E4C;
L_80024BB8:;
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, T0, R(V0) + R(V1));
    load_signed_half(c, V0, R(T0) + 0xe);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x4a);
    set_reg(c, V0, R(T5) < R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80024E4C;
    load_signed_half(c, V0, R(T0) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x4a);
    set_reg(c, V0, R(V0) < R(T5));
    if (guest_branch(c, R(V0) != 0))
        goto L_80024E4C;
    load_signed_half(c, V0, R(T0) + 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x4a);
    set_reg(c, V0, R(A1) < R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80024E4C;
    load_signed_half(c, V0, R(T0) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x4a);
    set_reg(c, V0, R(V0) < R(A1));
    {
        const bool taken = R(V0) != 0;
        R(T6) = 0;
        if (guest_branch(c, taken))
            goto L_80024E4C;
    }
    set_reg(c, T7, 0);
    load_word(c, A3, R(T0) + 0x1c);
    load_word(c, T4, R(T0) + 0x18);
    load_word(c, V0, R(T0) + 0x4);
    load_signed_half(c, V1, R(A3));
    set_reg(c, A3, R(A3) + 0x2);
    load_signed_half(c, T2, R(A3));
    set_reg(c, A3, R(A3) + 0x2);
    set_reg(c, V0, R(V0) & 0xf);
    set_reg(c, T9, R(V0) - 0x1);
    {
        const bool taken = R(T9) == 0;
        R(T1) = 0 - R(V1);
        if (guest_branch(c, taken))
            goto L_80024D5C;
    }
L_80024C60:;
    set_reg(c, V1, R(T2) < R(A1));
    load_signed_half(c, V0, R(A3));
    load_signed_half(c, T3, R(A3) + 0x2);
    {
        const bool taken = R(V1) == 0;
        R(T0) = 0 - R(V0);
        if (guest_branch(c, taken))
            goto L_80024C80;
    }
    set_reg(c, V0, R(T3) < R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T1) < R(T5);
        if (guest_branch(c, taken))
            goto L_80024C98;
    }
L_80024C80:;
    set_reg(c, V0, R(T3) < R(A1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80024D1C;
    {
        const bool taken = R(V1) != 0;
        R(V0) = R(T4) & 0xf;
        if (guest_branch(c, taken))
            goto L_80024D20;
    }
    set_reg(c, V0, R(T1) < R(T5));
L_80024C98:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T0) < R(T5);
        if (guest_branch(c, taken))
            goto L_80024CB8;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T4) & 0xf;
        if (guest_branch(c, taken))
            goto L_80024CC0;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80024D28;
    R(A3) = R(A3) + 0xa;
    guest_branch(c, true);
    goto L_80024D44;
L_80024CB8:;
    if (guest_branch(c, R(V0) == 0))
        goto L_80024D18;
L_80024CC0:;
    set_reg(c, V1, R(A1) - R(T2));
    set_reg(c, V0, R(T0) - R(T1));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(T3) - R(T2));
    guest_nop(c);
    nc_div(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V0) != 0))
        goto L_80024CE8;
    nc_break(c, 0x80024ce4, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80024CE8:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(V0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80024D00;
    }
    if (guest_branch(c, R(V1) != R(AT)))
        goto L_80024D00;
    nc_break(c, 0x80024cfc, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80024D00:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, R(T1) + R(V0));
    set_reg(c, V0, R(V0) < R(T5));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T4) & 0xf;
        if (guest_branch(c, taken))
            goto L_80024D20;
    }
L_80024D18:;
    set_reg(c, T6, R(T6) + 0x1);
L_80024D1C:;
    set_reg(c, V0, R(T4) & 0xf);
L_80024D20:;
    if (guest_branch(c, R(V0) == 0))
        goto L_80024D40;
L_80024D28:;
    load_signed_half(c, V0, R(A3) + 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + 0xa);
    R(A3) = R(A3) + R(V0);
    guest_branch(c, true);
    goto L_80024D44;
L_80024D40:;
    set_reg(c, A3, R(A3) + 0xa);
L_80024D44:;
    set_reg(c, T1, R(T0));
    set_reg(c, T2, R(T3));
    set_reg(c, T7, R(T7) + 0x1);
    set_reg(c, V0, R(T7) < R(T9));
    {
        const bool taken = R(V0) != 0;
        R(T4) = R(T4) >> 4;
        if (guest_branch(c, taken))
            goto L_80024C60;
    }
L_80024D5C:;
    set_reg(c, V1, R(T2) < R(A1));
    load_signed_half(c, V0, R(A3));
    load_signed_half(c, T3, R(A3) + 0x2);
    {
        const bool taken = R(V1) == 0;
        R(T0) = 0 - R(V0);
        if (guest_branch(c, taken))
            goto L_80024D7C;
    }
    set_reg(c, V0, R(T3) < R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T1) < R(T5);
        if (guest_branch(c, taken))
            goto L_80024D94;
    }
L_80024D7C:;
    set_reg(c, V0, R(T3) < R(A1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80024E30;
    {
        const bool taken = R(V1) != 0;
        R(V0) = R(T6) & 0x1;
        if (guest_branch(c, taken))
            goto L_80024E34;
    }
    set_reg(c, V0, R(T1) < R(T5));
L_80024D94:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T0) < R(T5);
        if (guest_branch(c, taken))
            goto L_80024DB8;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T6) & 0x1;
        if (guest_branch(c, taken))
            goto L_80024DAC;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80024E3C;
L_80024DAC:;
    set_reg(c, V0, R(T1) < R(T5));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T0) < R(T5);
        if (guest_branch(c, taken))
            goto L_80024DCC;
    }
L_80024DB8:;
    set_reg(c, V0, R(T0) < R(T5));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T1) < R(T5);
        if (guest_branch(c, taken))
            goto L_80024E2C;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T0) < R(T5);
        if (guest_branch(c, taken))
            goto L_80024DD4;
    }
L_80024DCC:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T6) & 0x1;
        if (guest_branch(c, taken))
            goto L_80024E34;
    }
L_80024DD4:;
    set_reg(c, V1, R(A1) - R(T2));
    set_reg(c, V0, R(T0) - R(T1));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(T3) - R(T2));
    guest_nop(c);
    nc_div(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V0) != 0))
        goto L_80024DFC;
    nc_break(c, 0x80024df8, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80024DFC:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(V0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80024E14;
    }
    if (guest_branch(c, R(V1) != R(AT)))
        goto L_80024E14;
    nc_break(c, 0x80024e10, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80024E14:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, R(T1) + R(V0));
    set_reg(c, V0, R(V0) < R(T5));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T6) & 0x1;
        if (guest_branch(c, taken))
            goto L_80024E34;
    }
L_80024E2C:;
    set_reg(c, T6, R(T6) + 0x1);
L_80024E30:;
    set_reg(c, V0, R(T6) & 0x1);
L_80024E34:;
    if (guest_branch(c, R(V0) == 0))
        goto L_80024E4C;
L_80024E3C:;
    R(A1) = R(A2);
    guest_call(c, 0x8001fbc8, 0x80024e44);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80024E60;
L_80024E4C:;
    load_half(c, A0, R(T8));
    set_reg(c, V0, 0xffff);
    {
        const bool taken = R(A0) != R(V0);
        R(T8) = R(T8) + 0x2;
        if (guest_branch(c, taken))
            goto L_80024BB8;
    }
    set_reg(c, V0, 0);
L_80024E60:;
    load_word(c, RA, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80024E70(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, 0);
    store_word(c, R(SP) + 0x2c, R(RA));
    store_word(c, R(SP) + 0x24, R(S1));
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, V0, R(S2) << 2);
L_80024E8C:;
    set_reg(c, AT, guest_hi(0x800d0078));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) + lo(0x800d0078));
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_80025084;
    load_byte(c, V0, R(S0) + 0xe);
    load_byte(c, V1, R(S0) + 0xa);
    set_reg(c, V0, R(V0) + 0x1);
    store_byte(c, R(S0) + 0xe, R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_80024F0C;
    load_half(c, V0, R(S0) + 0xc);
    load_signed_half(c, V1, R(S0));
    store_byte(c, R(S0) + 0xe, 0);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S0) + 0xc, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_80024F0C;
    load_half(c, V0, R(S0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    {
        const bool taken = R(V0) == 0;
        MEM_W16(R(S0) + 0xc, (u16)0);
        if (guest_branch(c, taken))
            goto L_80024F0C;
    }
    guest_call(c, 0x8007293c, 0x80024f00);
    set_reg(c, V0, R(V0) & 0x7f);
    set_reg(c, V0, 0 - R(V0));
    store_byte(c, R(S0) + 0xe, R(V0));
L_80024F0C:;
    load_half(c, V0, R(S0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    if (guest_branch(c, R(V0) == 0))
        goto L_80024F60;
    load_byte(c, V0, R(S0) + 0xf);
    load_byte(c, V1, R(S0) + 0xb);
    set_reg(c, V0, R(V0) + 0x1);
    store_byte(c, R(S0) + 0xf, R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_80024F60;
    load_byte(c, V0, R(S0) + 0x5);
    load_byte(c, V1, R(S0) + 0x4);
    store_byte(c, R(S0) + 0xf, 0);
    set_reg(c, V0, R(V0) + 0x1);
    store_byte(c, R(S0) + 0x5, R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_80024F60;
    store_byte(c, R(S0) + 0x5, 0);
L_80024F60:;
    load_byte(c, V0, R(S0) + 0xe);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80024F94;
    load_byte(c, V0, R(S0) + 0xf);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80025084;
    load_half(c, V0, R(S0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    if (guest_branch(c, R(V0) == 0))
        goto L_80025084;
L_80024F94:;
    load_word_hi(c, V1, 0x800d0160);
    load_signed_half(c, V0, R(S0) + 0xc);
    set_reg(c, S1, R(V1) + 0x8);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V1, R(V0) + 0x10);
    load_half(c, V0, R(S0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(S1) = R(S1) + R(V1);
        if (guest_branch(c, taken))
            goto L_80025054;
    }
    load_byte(c, A2, R(S0) + 0x5);
    guest_nop(c);
    {
        const bool taken = R(A2) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_80025054;
    }
    load_signed_half(c, V0, R(S0) + 0x8);
    load_byte(c, V1, R(S0) + 0x4);
    load_signed_half(c, A3, R(S0) + 0x6);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) - R(A2));
    store_word(c, R(SP) + 0x10, R(V0));
    load_byte(c, V0, R(S0) + 0x4);
    set_reg(c, A1, 0);
    store_word(c, R(SP) + 0x14, R(V0));
    load_byte(c, V0, R(S0) + 0x5);
    set_reg(c, A2, 0);
    MEM_W32(R(SP) + 0x18, R(V0));
    guest_call(c, 0x80074dc8, 0x80025008);
    load_byte(c, V1, R(S0) + 0x4);
    load_byte(c, V0, R(S0) + 0x5);
    load_signed_half(c, A3, R(S0) + 0x6);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(S0) + 0x8);
    guest_nop(c);
    store_word(c, R(SP) + 0x10, R(V0));
    load_byte(c, V0, R(S0) + 0x4);
    set_reg(c, A1, 0);
    store_word(c, R(SP) + 0x14, R(V0));
    load_byte(c, V0, R(S0) + 0x4);
    load_byte(c, V1, R(S0) + 0x5);
    set_reg(c, A2, 0);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(SP) + 0x18, R(V0));
    set_reg(c, T0, c->lo);
    set_reg(c, A0, (u32)((s32)R(T0) >> 1));
    R(A0) = R(S1) + R(A0);
    guest_branch(c, true);
    goto L_8002507C;
L_80025054:;
    load_signed_half(c, A3, R(S0) + 0x6);
    load_signed_half(c, V0, R(S0) + 0x8);
    set_reg(c, A0, R(S1));
    store_word(c, R(SP) + 0x10, R(V0));
    load_byte(c, V0, R(S0) + 0x4);
    set_reg(c, A1, 0);
    store_word(c, R(SP) + 0x14, R(V0));
    load_byte(c, V0, R(S0) + 0x4);
    set_reg(c, A2, 0);
    store_word(c, R(SP) + 0x18, R(V0));
L_8002507C:;
    guest_call(c, 0x80074dc8, 0x80025084);
L_80025084:;
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, R(S2) < 0x10u);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S2) << 2;
        if (guest_branch(c, taken))
            goto L_80024E8C;
    }
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80027048(CPUState *c) {
    if (c->budget <= 1)
        return false;
    {
        const bool taken = R(A0) == 0;
        R(SP) = R(SP) - 0x10;
        if (guest_branch(c, taken))
            goto L_800270EC;
    }
    load_word(c, A0, R(A0) + 0x38);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_800270EC;
    load_word(c, V1, R(A0) + 0x18);
    load_byte(c, V0, R(A0) + 0x1);
    load_word(c, A3, R(A0) + 0x20);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A2) = 0;
        if (guest_branch(c, taken))
            goto L_800270A8;
    }
    set_reg(c, V1, R(V1) + 0x6);
L_80027078:;
    load_half(c, V0, R(V1) + 0xe);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    load_half(c, V0, R(V0));
    set_reg(c, A2, R(A2) + 0x1);
    store_half(c, R(V1), R(V0));
    load_byte(c, V0, R(A0) + 0x1);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x18;
        if (guest_branch(c, taken))
            goto L_80027078;
    }
L_800270A8:;
    load_byte(c, V0, R(A0) + 0x3);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A2) = 0;
        if (guest_branch(c, taken))
            goto L_800270EC;
    }
    set_reg(c, V1, R(A3) + 0x6);
L_800270BC:;
    load_half(c, V0, R(V1) + 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    load_half(c, V0, R(V0));
    set_reg(c, A2, R(A2) + 0x1);
    store_half(c, R(V1), R(V0));
    load_byte(c, V0, R(A0) + 0x3);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x1c;
        if (guest_branch(c, taken))
            goto L_800270BC;
    }
L_800270EC:;
    set_reg(c, SP, R(SP) + 0x10);
    guest_return(c);
    return true;
}

bool nc_psx2_80027104(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, 0);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, 0x2434);
    store_word(c, R(SP) + 0x1c, R(RA));
L_80027124:;
    R(A0) = R(S2) + R(S1);
    guest_call(c, 0x800753f8, 0x8002712c);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, R(S0) < 0x400u);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x20;
        if (guest_branch(c, taken))
            goto L_80027124;
    }
    set_reg(c, S0, 0);
    set_reg(c, S1, 0xa454);
L_80027144:;
    R(A0) = R(S2) + R(S1);
    guest_call(c, 0x800753e4, 0x8002714c);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, R(S0) < 0x80u);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x14;
        if (guest_branch(c, taken))
            goto L_80027144;
    }
    set_reg(c, S0, 0);
    set_reg(c, S1, 0xae68);
L_80027164:;
    R(A0) = R(S2) + R(S1);
    guest_call(c, 0x80075448, 0x8002716c);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, R(S0) < 0x200u);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x28;
        if (guest_branch(c, taken))
            goto L_80027164;
    }
    set_reg(c, S0, 0);
    set_reg(c, S1, 0xfe90);
L_80027184:;
    R(A0) = R(S2) + R(S1);
    guest_call(c, 0x80075434, 0x8002718c);
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, R(S0) < 0x80u);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x18;
        if (guest_branch(c, taken))
            goto L_80027184;
    }
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_800271B8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 0xa454);
    set_reg(c, V0, R(A0) + R(V0));
    store_word(c, R(GP) + 0x354, R(V0));
    set_reg(c, V0, R(A0) + 0x2434);
    store_word(c, R(GP) + 0x37c, R(V0));
    set_reg(c, V0, 0xfe90);
    set_reg(c, V0, R(A0) + R(V0));
    store_word(c, R(GP) + 0x358, R(V0));
    set_reg(c, V0, 0xae68);
    set_reg(c, V0, R(A0) + R(V0));
    store_word(c, R(GP) + 0x380, R(V0));
    set_reg(c, V0, R(A0) + 0x70);
    store_word(c, R(GP) + 0x2f8, R(V0));
    set_reg(c, V0, R(A0) + 0x74);
    store_word(c, R(GP) + 0x314, R(V0));
    set_reg(c, V0, R(A0) + 0x78);
    store_word(c, R(GP) + 0x304, R(V0));
    set_reg(c, V0, R(A0) + 0x80);
    store_word(c, R(GP) + 0x350, R(V0));
    set_reg(c, V0, R(A0) + 0x84);
    store_word(c, R(GP) + 0x310, R(V0));
    set_reg(c, V0, R(A0) + 0x88);
    store_word(c, R(GP) + 0x390, R(V0));
    set_reg(c, V0, R(A0) + 0x188);
    store_word(c, R(GP) + 0x364, R(V0));
    set_reg(c, V0, R(A0) + 0x288);
    store_word(c, R(GP) + 0x2bc, R(V0));
    set_reg(c, V0, R(A0) + 0x2068);
    store_word(c, R(GP) + 0x38c, R(V0));
    load_word(c, V0, R(A0) + 0x2424);
    load_word(c, V1, R(A0) + 0x2420);
    load_word(c, A1, R(A0) + 0x242c);
    load_word(c, A2, R(A0) + 0x2428);
    load_word(c, A3, R(A0) + 0x2430);
    set_reg(c, A0, R(A0) + 0x2060);
    store_word(c, R(GP) + 0x3c8, R(A0));
    store_word(c, R(GP) + 0x2a8, 0);
    store_word(c, R(GP) + 0x2a4, 0);
    store_word(c, R(GP) + 0x3f0, 0);
    store_word(c, R(GP) + 0x3ec, 0);
    store_word(c, R(GP) + 0x32c, 0);
    store_word(c, R(GP) + 0x2a0, 0);
    store_word(c, R(GP) + 0x3d8, 0);
    store_word(c, R(GP) + 0x29c, 0);
    store_word(c, R(GP) + 0x3d0, 0);
    store_word(c, R(GP) + 0x30c, R(V0));
    store_word(c, R(GP) + 0x308, R(V1));
    store_word(c, R(GP) + 0x2cc, R(A1));
    store_word(c, R(GP) + 0x2c8, R(A2));
    store_word(c, R(GP) + 0x35c, R(A3));
    guest_return(c);
    return true;
}

bool nc_psx2_80028C58(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x180);
    store_word(c, R(SP) + 0x170, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x178, R(S4));
    set_reg(c, S4, R(A2));
    store_word(c, R(SP) + 0x17c, R(RA));
    store_word(c, R(SP) + 0x174, R(S3));
    store_word(c, R(SP) + 0x16c, R(S1));
    store_word(c, R(SP) + 0x168, R(S0));
    load_word(c, A0, R(A0) + 0x28);
    set_reg(c, S3, 0);
    {
        const bool taken = R(A3) == 0;
        MEM_W32(R(SP) + 0x164, R(A0));
        if (guest_branch(c, taken))
            goto L_80028DB8;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_signed_half(c, V1, R(V0) + 0xc);
    load_word_hi(c, V0, 0x800d7c08);
    guest_nop(c);
    set_reg(c, V1, R(V0) + R(V1));
    {
        const bool taken = R(V1) == 0;
        R(V0) = (s32)R(V1) < 256;
        if (guest_branch(c, taken))
            goto L_80028D2C;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80028CBC;
    set_reg(c, V1, 0xff);
L_80028CBC:;
    store_word(c, R(SP) + 0x158, R(A0));
    load_byte(c, A0, R(SP) + 0x158);
    guest_nop(c);
    set_reg(c, V0, R(A0) + R(V1));
    set_reg(c, V0, (s32)R(V0) < 256);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + R(V1);
        if (guest_branch(c, taken))
            goto L_80028CDC;
    }
    set_reg(c, V0, 0xff);
L_80028CDC:;
    store_byte(c, R(SP) + 0x158, R(V0));
    load_byte(c, A0, R(SP) + 0x159);
    guest_nop(c);
    set_reg(c, V0, R(A0) + R(V1));
    set_reg(c, V0, (s32)R(V0) < 256);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + R(V1);
        if (guest_branch(c, taken))
            goto L_80028CFC;
    }
    set_reg(c, V0, 0xff);
L_80028CFC:;
    store_byte(c, R(SP) + 0x159, R(V0));
    load_byte(c, A0, R(SP) + 0x15a);
    guest_nop(c);
    set_reg(c, V0, R(A0) + R(V1));
    set_reg(c, V0, (s32)R(V0) < 256);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + R(V1);
        if (guest_branch(c, taken))
            goto L_80028D1C;
    }
    set_reg(c, V0, 0xff);
L_80028D1C:;
    store_byte(c, R(SP) + 0x15a, R(V0));
    load_word(c, V0, R(SP) + 0x158);
    guest_nop(c);
    store_word(c, R(SP) + 0x164, R(V0));
L_80028D2C:;
    set_address(c, S0, 0x800d76a8);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3d0, 0x80028d3c);
    set_reg(c, S0, R(S0) - 0x40);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x80028d48);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x80028d50);
    set_reg(c, V0, R(S2) + 0x10);
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x160);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A0, R(SP) + 0x160);
    load_word_hi(c, V1, 0x8008f108);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) - R(V1);
        if (guest_branch(c, taken))
            goto L_80028DB8;
    }
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x160, R(V0));
    set_reg(c, V0, R(SP) + 0x164);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T0, R(SP) + 0x160);
    guest_nop(c);
    gte_write_data(c, 8, R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
L_80028DB8:;
    {
        const bool taken = R(S3) == 0;
        R(S1) = R(SP) + 0x58;
        if (guest_branch(c, taken))
            goto L_80028DD4;
    }
    set_reg(c, S3, R(S3) - 0x1);
L_80028DC4:;
    set_reg(c, V0, R(S3) << 2);
    set_reg(c, V0, R(SP) + R(V0));
    load_word(c, S2, R(V0) + 0x18);
    set_reg(c, S1, R(SP) + 0x58);
L_80028DD4:;
    load_word(c, S0, R(S2) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(S0) + 0x5);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80028E5C;
    }
    set_reg(c, A1, R(S2));
    R(A2) = R(S1);
    guest_call(c, 0x80027288, 0x80028dfc);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    store_word(c, R(SP) + 0x10, 0);
    load_word(c, A3, R(SP) + 0x164);
    R(A2) = R(S4);
    guest_call(c, 0x8002755c, 0x80028e14);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S4));
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80027764, 0x80028e2c);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    store_word(c, R(SP) + 0x10, 0);
    load_word(c, A3, R(SP) + 0x164);
    R(A2) = R(S4);
    guest_call(c, 0x80027954, 0x80028e44);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S4));
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80027b90, 0x80028e5c);
L_80028E5C:;
    load_word(c, A0, R(S2) + 0xc);
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S3) << 2;
        if (guest_branch(c, taken))
            goto L_80028E7C;
    }
    set_reg(c, V1, R(SP) + 0x18);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(V0), R(A0));
    set_reg(c, S3, R(S3) + 0x1);
L_80028E7C:;
    load_word(c, S2, R(S2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S2) != 0))
        goto L_80028DD4;
    {
        const bool taken = R(S3) != 0;
        R(S3) = R(S3) - 0x1;
        if (guest_branch(c, taken))
            goto L_80028DC4;
    }
    load_word(c, RA, R(SP) + 0x17c);
    load_word(c, S4, R(SP) + 0x178);
    load_word(c, S3, R(SP) + 0x174);
    load_word(c, S2, R(SP) + 0x170);
    load_word(c, S1, R(SP) + 0x16c);
    load_word(c, S0, R(SP) + 0x168);
    set_reg(c, SP, R(SP) + 0x180);
    guest_return(c);
    return true;
}

bool nc_psx2_80028EB8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, V0, 0);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80028ECC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x2c, R(S5));
    load_word_hi(c, S5, 0x800ce9c4);
    store_word(c, R(SP) + 0x24, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x28, R(S4));
    set_reg(c, S4, 0);
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x20, R(S2));
    store_word(c, R(SP) + 0x1c, R(S1));
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, V0, R(S4) << 2);
L_80028F00:;
    set_reg(c, AT, guest_hi(0x800cf184));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) + lo(0x800cf184));
    guest_nop(c);
    {
        const bool taken = R(S0) == 0;
        R(V0) = 0x7fff0000;
        if (guest_branch(c, taken))
            goto L_80029460;
    }
    load_word(c, V1, R(S0) + 0x2c);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, A0, R(V1) & R(V0));
    set_reg(c, V0, R(V1) & 0x4);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S0) + 0x2c, R(A0));
        if (guest_branch(c, taken))
            goto L_80029460;
    }
    set_reg(c, V0, R(V1) & 0x400);
    {
        const bool taken = R(V0) == 0;
        R(S2) = R(A0);
        if (guest_branch(c, taken))
            goto L_80028F8C;
    }
    set_reg(c, V0, 0x08000000);
    set_reg(c, V0, R(S2) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) & 0x800;
        if (guest_branch(c, taken))
            goto L_80029030;
    }
    load_word(c, V1, R(S0));
    guest_nop(c);
    load_byte(c, A0, R(V1) + 0x37);
    load_byte(c, V0, R(V1) + 0x3c);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(A0);
        R(V0) = R(A0) + 0x1;
        if (guest_branch(c, taken))
            goto L_80028F84;
    }
    set_reg(c, V0, 0xf7ff0000);
    set_reg(c, V0, R(V0) | 0xffff);
    load_word_hi(c, A0, 0x8008f050);
    set_reg(c, V0, R(S2) & R(V0));
    MEM_W32(R(S0) + 0x2c, R(V0));
    guest_branch(c, true);
    goto L_80029008;
L_80028F84:;
    MEM_W8(R(V1) + 0x37, (u8)R(V0));
    guest_branch(c, true);
    goto L_8002902C;
L_80028F8C:;
    load_word(c, V0, R(S0) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) & 0x800;
        if (guest_branch(c, taken))
            goto L_80029030;
    }
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_half(c, A0, R(V0) + 0x48);
    load_signed_half(c, V1, R(S5) + 0x360);
    set_reg(c, V0, R(A0) & 0xdfff);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(S2) & 0x800;
        if (guest_branch(c, taken))
            goto L_80029030;
    }
    set_reg(c, V0, R(A0) & 0x2000);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00010000;
        if (guest_branch(c, taken))
            goto L_80028FEC;
    }
    load_word(c, V0, R(S5) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) & 0x800;
        if (guest_branch(c, taken))
            goto L_80029030;
    }
    guest_branch(c, true);
    goto L_80029000;
L_80028FEC:;
    load_word(c, V0, R(S5) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S2) & 0x800;
        if (guest_branch(c, taken))
            goto L_80029030;
    }
L_80029000:;
    load_word_hi(c, A0, 0x8008f050);
L_80029008:;
    guest_call(c, 0x80073dac, 0x80029010);
    set_reg(c, S1, R(V0));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x80029024);
    R(A0) = R(S1);
    guest_call(c, 0x80073dac, 0x8002902c);
L_8002902C:;
    set_reg(c, V0, R(S2) & 0x800);
L_80029030:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_800290A8;
    }
    set_reg(c, V0, R(S2) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_800290A8;
    load_word(c, V1, R(S0));
    guest_nop(c);
    load_byte(c, A0, R(V1) + 0x37);
    load_byte(c, V0, R(V1) + 0x3c);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(A0);
        R(V0) = R(A0) + 0x1;
        if (guest_branch(c, taken))
            goto L_800290A4;
    }
    set_reg(c, V1, 0xefff0000);
    set_reg(c, V1, R(V1) | 0xffff);
    load_word(c, V0, R(S0) + 0x2c);
    load_word_hi(c, A0, 0x8008f050);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2c, R(V0));
    guest_call(c, 0x80073dac, 0x80029080);
    set_reg(c, S1, R(V0));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x80029094);
    R(A0) = R(S1);
    guest_call(c, 0x80073dac, 0x8002909c);
    guest_branch(c, true);
    goto L_800290A8;
L_800290A4:;
    store_byte(c, R(V1) + 0x37, R(V0));
L_800290A8:;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    if (guest_branch(c, R(V0) == 0))
        goto L_800290C4;
    R(A0) = R(S0);
    guest_call(c, 0x8002a5f4, 0x800290c4);
L_800290C4:;
    load_word(c, V1, R(S0) + 0x4);
    load_signed_half(c, V0, R(S0) + 0x20);
    guest_nop(c);
    store_word(c, R(V1) + 0x40, R(V0));
    load_word(c, V1, R(S0) + 0x4);
    load_signed_half(c, V0, R(S0) + 0x22);
    guest_nop(c);
    store_word(c, R(V1) + 0x44, R(V0));
    load_word(c, V1, R(S0) + 0x4);
    load_signed_half(c, V0, R(S0) + 0x24);
    guest_nop(c);
    store_word(c, R(V1) + 0x48, R(V0));
    set_reg(c, V0, R(S2) & 0x400);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S2) & 0x800;
        if (guest_branch(c, taken))
            goto L_8002916C;
    }
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x04000000;
        if (guest_branch(c, taken))
            goto L_8002911C;
    }
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_byte(c, A1, R(V0) + 0x38);
    guest_branch(c, true);
    goto L_8002913C;
L_8002911C:;
    load_word(c, V0, R(S0) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80029150;
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_byte(c, A1, R(V0) + 0x39);
L_8002913C:;
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_80029150;
    R(A0) = R(S0);
    guest_call(c, 0x800297c8, 0x80029150);
L_80029150:;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    if (guest_branch(c, R(V0) != 0))
        goto L_80029188;
    R(S4) = R(S4) + 0x1;
    guest_branch(c, true);
    goto L_80029464;
L_8002916C:;
    load_word(c, V0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80029188;
    load_byte(c, A1, R(V0) + 0x34);
    R(A0) = R(S0);
    guest_call(c, 0x800297c8, 0x80029188);
L_80029188:;
    load_word_hi(c, A0, 0x8008f174);
    load_half(c, V1, R(S0) + 0x34);
    set_reg(c, V0, R(A0) - 0x5);
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x5;
        if (guest_branch(c, taken))
            goto L_80029460;
    }
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80029460;
    load_word_hi(c, A0, 0x8008f180);
    load_half(c, V1, R(S0) + 0x36);
    set_reg(c, V0, R(A0) - 0x5);
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) + 0x5;
        if (guest_branch(c, taken))
            goto L_80029460;
    }
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80029460;
    load_half(c, A2, R(S0) + 0x38);
    guest_nop(c);
    set_reg(c, V0, R(A2) < 0x2u);
    if (guest_branch(c, R(V0) != 0))
        goto L_80029254;
    {
        const bool taken = R(A2) == 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_8002923C;
    }
    load_word_hi(c, A3, 0x8008f0c8);
    set_reg(c, A0, R(S0));
L_80029200:;
    load_half(c, V0, R(A0) + 0x3a);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(A3));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    if (guest_branch(c, R(V0) != 0))
        goto L_8002923C;
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x2;
        if (guest_branch(c, taken))
            goto L_80029200;
    }
L_8002923C:;
    load_half(c, V0, R(S0) + 0x38);
    guest_nop(c);
    if (guest_branch(c, R(A1) != R(V0)))
        goto L_80029310;
    R(S4) = R(S4) + 0x1;
    guest_branch(c, true);
    goto L_80029464;
L_80029254:;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, 0x00800000);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, R(V1) | 0x20);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80029310;
    load_signed_half(c, V0, R(S3));
    load_signed_half(c, V1, R(S0) + 0x18);
    load_word_hi(c, A0, 0x800d7748);
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(S3) + 0x4);
    load_signed_half(c, V1, R(S0) + 0x1c);
    load_word_hi(c, A0, 0x800d7750);
    set_reg(c, A1, c->lo);
    set_reg(c, V0, 0 - R(V0));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V1, R(A1) + R(V1));
    if (guest_branch(c, (s32)R(V1) < 0))
        goto L_80029460;
    load_word_hi(c, V0, 0x800d7c14);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 9);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80029460;
    if (guest_branch(c, R(A2) == 0))
        goto L_80029310;
    load_half(c, V1, R(S0) + 0x3a);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    if (guest_branch(c, R(V0) == 0))
        goto L_80029460;
L_80029310:;
    load_word(c, V0, R(S0) + 0x2c);
    set_reg(c, V1, 0x80000000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x2c, R(V0));
    load_half(c, V0, R(S0) + 0x18);
    load_word(c, V1, R(S0) + 0x4);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(V1) + 0x10, R(V0));
    load_word(c, V1, R(S0) + 0x4);
    load_half(c, V0, R(S0) + 0x1a);
    guest_nop(c);
    store_half(c, R(V1) + 0x12, R(V0));
    load_word(c, V1, R(S0) + 0x4);
    load_half(c, V0, R(S0) + 0x1c);
    guest_nop(c);
    store_half(c, R(V1) + 0x14, R(V0));
    set_reg(c, V0, R(S2) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80029364;
    }
    R(A1) = R(S3);
    guest_call(c, 0x8002959c, 0x80029364);
L_80029364:;
    load_word(c, V0, R(S0) + 0x8);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80029388;
    }
    set_reg(c, A1, R(S3) + 0x38);
    R(A2) = R(S3) + 0x78;
    guest_call(c, 0x80026560, 0x80029380);
    guest_branch(c, true);
    goto L_800293E4;
L_80029388:;
    load_word(c, V0, R(S0) + 0x2c);
    set_reg(c, V1, 0x40000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A1) = R(S0) + 0x20;
        if (guest_branch(c, taken))
            goto L_800293D4;
    }
    set_reg(c, A2, R(S0) + 0x28);
    load_word(c, A3, R(S0) + 0x30);
    set_reg(c, S1, 0x20000000);
    R(A3) = R(A3) & R(S1);
    guest_call(c, 0x80029498, 0x800293b0);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0xdfff0000;
        if (guest_branch(c, taken))
            goto L_800293C4;
    }
    load_word(c, V0, R(S0) + 0x30);
    R(V0) = R(V0) | R(S1);
    guest_branch(c, true);
    goto L_800293D0;
L_800293C4:;
    load_word(c, V0, R(S0) + 0x30);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
L_800293D0:;
    store_word(c, R(S0) + 0x30, R(V0));
L_800293D4:;
    load_word(c, A0, R(S0) + 0x4);
    set_reg(c, A1, R(S3) + 0x38);
    R(A2) = R(S3) + 0x78;
    guest_call(c, 0x800266f4, 0x800293e4);
L_800293E4:;
    load_word(c, V0, R(S0) + 0x30);
    set_reg(c, V1, 0x00100000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8002940C;
    }
    set_reg(c, A3, 0x1);
    load_word(c, A2, R(GP) + 0x364);
    load_word(c, A1, R(S0) + 0x4);
    R(A2) = R(A2) + 0xa0;
    guest_branch(c, true);
    goto L_80029418;
L_8002940C:;
    load_word(c, A1, R(S0) + 0x4);
    load_word(c, A2, R(GP) + 0x2bc);
    set_reg(c, A3, 0x1);
L_80029418:;
    guest_call(c, 0x80028a70, 0x80029420);
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00010000;
        if (guest_branch(c, taken))
            goto L_80029460;
    }
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x14);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80029460;
    R(A0) = R(S0);
    guest_call(c, 0x8002a674, 0x80029460);
L_80029460:;
    set_reg(c, S4, R(S4) + 0x1);
L_80029464:;
    set_reg(c, V0, (s32)R(S4) < 320);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S4) << 2;
        if (guest_branch(c, taken))
            goto L_80028F00;
    }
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

bool nc_psx2_800297C8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x30, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x3c, R(S3));
    set_reg(c, S3, R(A1));
    set_reg(c, V1, R(S3) - 0x1);
    store_word(c, R(SP) + 0x34, R(S1));
    load_word_hi(c, S1, 0x800ce9c4);
    set_reg(c, V0, R(V1) < 0x64u);
    store_word(c, R(SP) + 0x40, R(RA));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x38, R(S2));
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, AT, guest_hi(0x80018348));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) + lo(0x80018348));
    guest_nop(c);
    {
        const u32 target = R(V0);
        guest_branch(c, true);
        switch (target) {
        case 0x80029818u:
            goto L_80029818;
        case 0x80029950u:
            goto L_80029950;
        case 0x80029964u:
            goto L_80029964;
        case 0x80029978u:
            goto L_80029978;
        case 0x8002998cu:
            goto L_8002998C;
        case 0x800299a0u:
            goto L_800299A0;
        case 0x800299b4u:
            goto L_800299B4;
        case 0x800299c8u:
            goto L_800299C8;
        case 0x800299e4u:
            goto L_800299E4;
        case 0x80029a00u:
            goto L_80029A00;
        case 0x80029a20u:
            goto L_80029A20;
        case 0x80029a3cu:
            goto L_80029A3C;
        case 0x80029a58u:
            goto L_80029A58;
        case 0x80029af4u:
            goto L_80029AF4;
        case 0x80029b58u:
            goto L_80029B58;
        case 0x80029c3cu:
            goto L_80029C3C;
        case 0x80029cbcu:
            goto L_80029CBC;
        case 0x80029d18u:
            goto L_80029D18;
        case 0x80029d28u:
            goto L_80029D28;
        case 0x80029d64u:
            goto L_80029D64;
        case 0x80029d80u:
            goto L_80029D80;
        case 0x80029ddcu:
            goto L_80029DDC;
        case 0x80029df8u:
            goto L_80029DF8;
        case 0x80029e14u:
            goto L_80029E14;
        case 0x80029e30u:
            goto L_80029E30;
        case 0x80029e4cu:
            goto L_80029E4C;
        case 0x80029e68u:
            goto L_80029E68;
        case 0x80029e84u:
            goto L_80029E84;
        case 0x80029ed8u:
            goto L_80029ED8;
        case 0x80029f50u:
            goto L_80029F50;
        case 0x8002a020u:
            goto L_8002A020;
        case 0x8002a0b4u:
            goto L_8002A0B4;
        case 0x8002a10cu:
            goto L_8002A10C;
        case 0x8002a1a4u:
            goto L_8002A1A4;
        case 0x8002a1d4u:
            goto L_8002A1D4;
        case 0x8002a1f0u:
            goto L_8002A1F0;
        case 0x8002a244u:
            goto L_8002A244;
        case 0x8002a270u:
            goto L_8002A270;
        case 0x8002a418u:
            goto L_8002A418;
        case 0x8002a484u:
            goto L_8002A484;
        case 0x8002a504u:
            goto L_8002A504;
        case 0x8002a514u:
            goto L_8002A514;
        case 0x8002a538u:
            goto L_8002A538;
        case 0x8002a560u:
            goto L_8002A560;
        default:
            nc_jump(c, target);
            return true;
        }
    }
L_80029818:;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_half(c, V0, R(S0) + 0x38);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80029918;
    {
        const bool taken = R(V0) == 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_80029894;
    }
    load_word_hi(c, A3, 0x8008f0c8);
    set_reg(c, A2, R(V0));
    set_reg(c, A0, R(S0));
L_80029854:;
    load_half(c, V0, R(A0) + 0x3a);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(A3));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    if (guest_branch(c, R(V0) != 0))
        goto L_80029890;
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x2;
        if (guest_branch(c, taken))
            goto L_80029854;
    }
L_80029890:;
    load_half(c, V0, R(S0) + 0x38);
L_80029894:;
    guest_nop(c);
    {
        const bool taken = R(A1) != R(V0);
        R(V0) = 0x21;
        if (guest_branch(c, taken))
            goto L_80029918;
    }
    if (guest_branch(c, R(S3) == R(V0)))
        goto L_80029900;
    load_word_hi(c, A0, 0x8008f174);
    load_half(c, V1, R(S0) + 0x34);
    set_reg(c, V0, R(A0) - 0x3);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) + 0x3;
        if (guest_branch(c, taken))
            goto L_80029900;
    }
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80029900;
    load_word_hi(c, A0, 0x8008f180);
    load_half(c, V1, R(S0) + 0x36);
    set_reg(c, V0, R(A0) - 0x3);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) + 0x3;
        if (guest_branch(c, taken))
            goto L_80029900;
    }
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80029900;
    R(A0) = R(S0);
    guest_call(c, 0x800388c0, 0x80029900);
L_80029900:;
    load_word_hi(c, A1, 0x8008ef10);
    R(A0) = R(S0);
    guest_call(c, 0x80039ab0, 0x80029910);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029918:;
    R(A0) = R(S0);
    guest_call(c, 0x80039af0, 0x80029920);
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x14);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word_hi(c, A1, 0x8008ef10);
    R(A0) = R(S0);
    guest_call(c, 0x80038a0c, 0x80029948);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029950:;
    set_reg(c, A0, R(S0));
    R(A1) = 0;
    guest_call(c, 0x800386c0, 0x8002995c);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029964:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x1;
    guest_call(c, 0x800386c0, 0x80029970);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029978:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x2;
    guest_call(c, 0x800386c0, 0x80029984);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_8002998C:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x3;
    guest_call(c, 0x800386c0, 0x80029998);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_800299A0:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x6;
    guest_call(c, 0x800386c0, 0x800299ac);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_800299B4:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x7;
    guest_call(c, 0x800386c0, 0x800299c0);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_800299C8:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-440;
    guest_call(c, 0x800296e8, 0x800299dc);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_800299E4:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-1000;
    guest_call(c, 0x800296e8, 0x800299f8);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029A00:;
    load_signed_half(c, V0, R(S0) + 0x18);
    guest_nop(c);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, (s32)R(V0) < 17974);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) + 0x4;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    MEM_W16(R(S0) + 0x18, (u16)R(V0));
    guest_branch(c, true);
    goto L_8002A560;
L_80029A20:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, 0x1);
    R(A3) = (u32)-370;
    guest_call(c, 0x800296e8, 0x80029a34);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029A3C:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, 0x1);
    R(A3) = (u32)-200;
    guest_call(c, 0x800296e8, 0x80029a50);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029A58:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-650;
    guest_call(c, 0x800296e8, 0x80029a6c);
    {
        const bool taken = R(V0) == 0;
        R(A1) = (u32)-2049;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, V0, R(AT) - 0x18f4);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, A0, R(AT) + 0x620);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x18f4, R(V0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, V0, R(AT) - 0x18ac);
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) + 0x620, R(A0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, A0, R(AT) - 0x1888);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x18ac, R(V0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x1888, R(A0));
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029AF4:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-580;
    guest_call(c, 0x800296e8, 0x80029b08);
    {
        const bool taken = R(V0) == 0;
        R(A1) = (u32)-2049;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_word_hi(c, A0, 0x8008f0c8);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(A0) + R(AT));
    load_word(c, V0, R(AT) - 0x44d4);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(A0) + R(AT));
    load_word(c, V1, R(AT) - 0x44f8);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V1, R(V1) & R(A1));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(A0) + R(AT));
    store_word(c, R(AT) - 0x44d4, R(V0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(A0) + R(AT));
    store_word(c, R(AT) - 0x44f8, R(V1));
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029B58:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x18);
    set_reg(c, A2, (u32)-16);
    R(A3) = (u32)-200;
    guest_call(c, 0x800296e8, 0x80029b6c);
    {
        const bool taken = R(S1) == 0;
        R(V1) = 0x00100000;
        if (guest_branch(c, taken))
            goto L_80029BE4;
    }
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80029BE4;
    load_word(c, V0, R(S1) + 0x27c);
    load_signed_half(c, V1, R(S0) + 0x18);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V1, R(V1) - R(V0));
    nc_mult(c, R(V1), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S1) + 0x284);
    load_signed_half(c, V1, R(S0) + 0x1c);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V1, R(V1) - R(V0));
    nc_mult(c, R(V1), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x80029bc0);
    set_reg(c, V0, (s32)R(V0) < 300);
    if (guest_branch(c, R(V0) == 0))
        goto L_80029BE4;
    R(A0) = R(S1);
    guest_call(c, 0x800362e4, 0x80029bd4);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0xf);
    R(A2) = 0x01080000;
    guest_call(c, 0x8004d0cc, 0x80029be4);
L_80029BE4:;
    load_signed_half(c, V1, R(S0) + 0x18);
    set_reg(c, V0, guest_hi(0x800d7630));
    load_signed_half(c, V0, 0x800d7630);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    nc_mult(c, R(V1), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V1, R(S0) + 0x1c);
    set_reg(c, V0, guest_hi(0x800d7634));
    load_signed_half(c, V0, 0x800d7634);
    set_reg(c, A0, c->lo);
    set_reg(c, V1, R(V1) + R(V0));
    guest_nop(c);
    nc_mult(c, R(V1), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x80029c24);
    set_reg(c, V0, (s32)R(V0) < 100);
    {
        const bool taken = R(V0) == 0;
        R(V1) = (u32)-5;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_word(c, V0, R(S0) + 0x2c);
    R(V0) = R(V0) & R(V1);
    guest_branch(c, true);
    goto L_8002A018;
L_80029C3C:;
    load_word(c, V0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002A560;
    {
        const bool taken = R(S1) == 0;
        R(V0) = 0x88e;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_signed_half(c, V1, R(S1) + 0x360);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    set_reg(c, A1, 0);
    set_reg(c, A3, 0x6);
    set_address(c, A2, 0x800ceaa0);
    load_word(c, V0, R(S0) + 0x30);
    set_reg(c, V1, 0x08000000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x30, R(V0));
L_80029C84:;
    load_word(c, A0, R(A2));
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_80029CA4;
    load_byte(c, V0, R(A0) + 0x388);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(A3)))
        goto L_8002A524;
L_80029CA4:;
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < 40);
    {
        const bool taken = R(V0) != 0;
        R(A2) = R(A2) + 0x4;
        if (guest_branch(c, taken))
            goto L_80029C84;
    }
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029CBC:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-680;
    guest_call(c, 0x800296e8, 0x80029cd0);
    load_signed_half(c, V0, R(S0) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < -516);
    {
        const bool taken = R(V0) == 0;
        R(A1) = (u32)-2049;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_word_hi(c, A0, 0x8008f0c8);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0xe58);
    load_word(c, V1, R(A0) + 0x1f14);
    set_reg(c, V0, R(V0) & R(A1));
    store_word(c, R(A0) + 0xe58, R(V0));
    load_word(c, V0, R(A0) + 0xe7c);
    set_reg(c, V1, R(V1) & R(A1));
    store_word(c, R(A0) + 0x1f14, R(V1));
    set_reg(c, V0, R(V0) & R(A1));
    MEM_W32(R(A0) + 0xe7c, R(V0));
    guest_branch(c, true);
    goto L_8002A560;
L_80029D18:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    R(A2) = (u32)-2;
    guest_branch(c, true);
    goto L_80029E58;
L_80029D28:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x18);
    set_reg(c, A2, (u32)-1);
    R(A3) = 0x3be0;
    guest_call(c, 0x800296e8, 0x80029d3c);
    set_reg(c, V0, 0x00200000);
    load_word(c, V1, R(S0) + 0x28);
    set_reg(c, V0, R(V0) | 0x2020);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfffb0000;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    set_reg(c, V0, R(V0) | 0xfbfc);
    set_reg(c, V0, R(V1) + R(V0));
    MEM_W32(R(S0) + 0x28, R(V0));
    guest_branch(c, true);
    goto L_8002A560;
L_80029D64:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1c);
    set_reg(c, A2, 0x8);
    R(A3) = 0x3d00;
    guest_call(c, 0x800296e8, 0x80029d78);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029D80:;
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, A1, (u32)-2049);
    load_word(c, V0, R(V1) + 0x6660);
    load_word(c, A0, R(V1) + 0x6228);
    set_reg(c, V0, R(V0) & R(A1));
    store_word(c, R(V1) + 0x6660, R(V0));
    load_word(c, V0, R(V1) + 0x65f4);
    set_reg(c, A0, R(A0) & R(A1));
    store_word(c, R(V1) + 0x6228, R(A0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, A0, R(AT) - 0x6d54);
    set_reg(c, V0, R(V0) & R(A1));
    store_word(c, R(V1) + 0x65f4, R(V0));
    load_word(c, V0, R(V1) + 0x6270);
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x6d54, R(A0));
    set_reg(c, V0, R(V0) & R(A1));
    MEM_W32(R(V1) + 0x6270, R(V0));
    guest_branch(c, true);
    goto L_8002A560;
L_80029DDC:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-730;
    guest_call(c, 0x800296e8, 0x80029df0);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029DF8:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, 0x4);
    R(A3) = (u32)-64;
    guest_call(c, 0x800296e8, 0x80029e0c);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029E14:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-850;
    guest_call(c, 0x800296e8, 0x80029e28);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029E30:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-890;
    guest_call(c, 0x800296e8, 0x80029e44);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029E4C:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-5);
L_80029E58:;
    R(A3) = (u32)-800;
    guest_call(c, 0x800296e8, 0x80029e60);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029E68:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-5);
    R(A3) = (u32)-610;
    guest_call(c, 0x800296e8, 0x80029e7c);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_80029E84:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-740;
    guest_call(c, 0x800296e8, 0x80029e98);
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, A1, (u32)-2049);
    load_word(c, V0, R(V1) + 0x2910);
    load_word(c, A0, R(V1) + 0x27cc);
    set_reg(c, V0, R(V0) & R(A1));
    store_word(c, R(V1) + 0x2910, R(V0));
    load_word(c, V0, R(V1) + 0x1680);
    set_reg(c, A0, R(A0) & R(A1));
    store_word(c, R(V1) + 0x27cc, R(A0));
    load_word(c, A0, R(V1) + 0x16c8);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, A0, R(A0) & R(A1));
    store_word(c, R(V1) + 0x1680, R(V0));
    MEM_W32(R(V1) + 0x16c8, R(A0));
    guest_branch(c, true);
    goto L_8002A560;
L_80029ED8:;
    set_reg(c, S1, 0);
    R(A0) = 0x2;
    guest_call(c, 0x8002e4e4, 0x80029ee4);
    if (guest_branch(c, R(V0) == 0))
        goto L_80029F28;
    load_word(c, V0, R(V0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80029F10;
    }
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, 0x2);
    R(A3) = (u32)-448;
    guest_branch(c, true);
    goto L_80029F1C;
L_80029F10:;
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    set_reg(c, A3, (u32)-704);
L_80029F1C:;
    guest_call(c, 0x800296e8, 0x80029f24);
    set_reg(c, S1, R(V0));
L_80029F28:;
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x3b);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002A00C;
    if (guest_branch(c, R(S1) != 0))
        goto L_80029FCC;
    R(V0) = R(V0) << 1;
    guest_branch(c, true);
    goto L_80029FF0;
L_80029F50:;
    set_reg(c, S1, 0);
    R(A0) = 0x16;
    guest_call(c, 0x8002e4e4, 0x80029f5c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80029FAC;
    load_word(c, V1, R(V0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x400;
        if (guest_branch(c, taken))
            goto L_80029F90;
    }
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80029F90;
    }
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-2);
    R(A3) = (u32)-704;
    guest_branch(c, true);
    goto L_80029FA0;
L_80029F90:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, 0x2);
    set_reg(c, A3, (u32)-448);
L_80029FA0:;
    guest_call(c, 0x800296e8, 0x80029fa8);
    set_reg(c, S1, R(V0));
L_80029FAC:;
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x3b);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002A00C;
    if (guest_branch(c, R(S1) == 0))
        goto L_80029FEC;
L_80029FCC:;
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x800d7cc2));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A1, R(AT) + lo(0x800d7cc2));
    R(A0) = R(S0);
    guest_call(c, 0x8006c02c, 0x80029fe4);
    guest_branch(c, true);
    goto L_8002A00C;
L_80029FEC:;
    set_reg(c, V0, R(V0) << 1);
L_80029FF0:;
    set_reg(c, AT, guest_hi(0x800d7cc2));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + lo(0x800d7cc2));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x1);
    R(A3) = R(S0);
    guest_call(c, 0x8006c2e4, 0x8002a00c);
L_8002A00C:;
    load_word(c, V0, R(S0) + 0x2c);
    set_reg(c, V1, (u32)-1025);
    set_reg(c, V0, R(V0) & R(V1));
L_8002A018:;
    MEM_W32(R(S0) + 0x2c, R(V0));
    guest_branch(c, true);
    goto L_8002A560;
L_8002A020:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, 0x4);
    R(A3) = (u32)-640;
    guest_call(c, 0x800296e8, 0x8002a034);
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, V0, R(AT) - 0x3f58);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, A0, R(AT) - 0x3eec);
    set_reg(c, V0, R(V0) | 0x800);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x3f58, R(V0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, V0, R(AT) - 0x3dcc);
    set_reg(c, A0, R(A0) | 0x800);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x3eec, R(A0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, A0, R(AT) - 0x3cac);
    set_reg(c, V0, R(V0) | 0x800);
    set_reg(c, A0, R(A0) | 0x800);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x3dcc, R(V0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x3cac, R(A0));
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_8002A0B4:;
    R(A0) = 0x20;
    guest_call(c, 0x800453f0, 0x8002a0bc);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(S1) = 0x12080000;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    R(A0) = 0x23;
    guest_call(c, 0x800453f0, 0x8002a0e4);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    guest_branch(c, true);
    goto L_8002A550;
L_8002A10C:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-4);
    R(A3) = (u32)-1000;
    guest_call(c, 0x800296e8, 0x8002a120);
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, A1, (u32)-2049);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, V0, R(AT) - 0x3340);
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, A0, R(AT) - 0x3388);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x3340, R(V0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, V0, R(AT) - 0x32f8);
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x3388, R(A0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    load_word(c, A0, R(AT) - 0x32d4);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x32f8, R(V0));
    set_reg(c, AT, 0x00010000);
    set_reg(c, AT, R(V1) + R(AT));
    store_word(c, R(AT) - 0x32d4, R(A0));
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_8002A1A4:;
    R(A0) = 0x15;
    guest_call(c, 0x800453f0, 0x8002a1ac);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V1) = 0x12080000;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    guest_branch(c, true);
    goto L_8002A550;
L_8002A1D4:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, (u32)-6);
    R(A3) = (u32)-496;
    guest_call(c, 0x800296e8, 0x8002a1e8);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_8002A1F0:;
    load_half(c, A0, R(S0) + 0x56);
    guest_nop(c);
    set_reg(c, V0, R(A0) < 0x6u);
    {
        const bool taken = R(V0) == 0;
        R(S1) = (u32)-2;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_signed_half(c, V1, R(S0) + 0x1e);
    set_reg(c, V0, R(A0) << 7);
    set_reg(c, S2, 0x4);
    {
        const bool taken = R(A0) != R(S2);
        R(V1) = R(V1) - R(V0);
        if (guest_branch(c, taken))
            goto L_8002A220;
    }
    set_reg(c, V1, R(V1) - 0x80);
    set_reg(c, S1, (u32)-4);
L_8002A220:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x18);
    set_reg(c, A2, R(S1) << 16);
    set_reg(c, A2, (u32)((s32)R(A2) >> 16));
    set_reg(c, A3, R(V1) << 16);
    R(A3) = (u32)((s32)R(A3) >> 16);
    guest_call(c, 0x800296e8, 0x8002a23c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8002A258;
L_8002A244:;
    set_reg(c, A0, 0);
    R(A1) = R(S0);
    guest_call(c, 0x800473e8, 0x8002a250);
    R(V0) = R(S3) - 0x28;
    guest_branch(c, true);
    goto L_8002A564;
L_8002A258:;
    load_half(c, V0, R(S0) + 0x56);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(S2);
        R(V0) = R(V0) + 0x1;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    MEM_W16(R(S0) + 0x56, (u16)R(V0));
    guest_branch(c, true);
    goto L_8002A560;
L_8002A270:;
    R(A0) = 0x3;
    guest_call(c, 0x800453f0, 0x8002a278);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(S1) = 0x12080000;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    R(A0) = 0x5;
    guest_call(c, 0x800453f0, 0x8002a2b4);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    R(A0) = 0x4;
    guest_call(c, 0x800453f0, 0x8002a2f0);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    R(A0) = 0x2;
    guest_call(c, 0x800453f0, 0x8002a32c);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_word(c, V0, R(S0) + 0x30);
    set_reg(c, V1, 0x08000000);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S0) + 0x30, R(V0));
    guest_call(c, 0x800453f0, 0x8002a374);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V1) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_8002A390;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0) + 0x2c8, R(V0));
L_8002A390:;
    R(A0) = 0x1;
    guest_call(c, 0x800453f0, 0x8002a398);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V1) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_8002A3B4;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0) + 0x2c8, R(V0));
L_8002A3B4:;
    R(A0) = 0x6;
    guest_call(c, 0x800453f0, 0x8002a3bc);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V1) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_8002A3D8;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0) + 0x2c8, R(V0));
L_8002A3D8:;
    R(A0) = 0x7;
    guest_call(c, 0x800453f0, 0x8002a3e0);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V1) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_8002A3FC;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0) + 0x2c8, R(V0));
L_8002A3FC:;
    R(A0) = 0x8;
    guest_call(c, 0x800453f0, 0x8002a404);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    guest_branch(c, true);
    goto L_8002A524;
L_8002A418:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S0) + 0x1a);
    set_reg(c, A2, 0x6);
    R(A3) = (u32)-336;
    guest_call(c, 0x800296e8, 0x8002a42c);
    load_word_hi(c, V1, 0x8008f0c8);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x1c20);
    load_word(c, A0, R(V1) + 0x1c44);
    set_reg(c, V0, R(V0) | 0x800);
    store_word(c, R(V1) + 0x1c20, R(V0));
    load_word(c, V0, R(V1) + 0x1c68);
    set_reg(c, A0, R(A0) | 0x800);
    store_word(c, R(V1) + 0x1c44, R(A0));
    load_word(c, A0, R(V1) + 0x1c8c);
    set_reg(c, V0, R(V0) | 0x800);
    store_word(c, R(V1) + 0x1c68, R(V0));
    load_word(c, V0, R(V1) + 0x1cb0);
    set_reg(c, A0, R(A0) | 0x800);
    store_word(c, R(V1) + 0x1c8c, R(A0));
    load_word(c, A0, R(V1) + 0x1cd4);
    set_reg(c, V0, R(V0) | 0x800);
    set_reg(c, A0, R(A0) | 0x800);
    store_word(c, R(V1) + 0x1cb0, R(V0));
    MEM_W32(R(V1) + 0x1cd4, R(A0));
    guest_branch(c, true);
    goto L_8002A560;
L_8002A484:;
    R(A0) = 0x20;
    guest_call(c, 0x800453f0, 0x8002a48c);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(S1) = 0x12080000;
        if (guest_branch(c, taken))
            goto L_8002A560;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    R(A0) = 0x11;
    guest_call(c, 0x800453f0, 0x8002a4b4);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    R(A0) = 0x13;
    guest_call(c, 0x800453f0, 0x8002a4dc);
    set_reg(c, A0, R(V0));
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) - 0x28;
        if (guest_branch(c, taken))
            goto L_8002A564;
    }
    guest_branch(c, true);
    goto L_8002A550;
L_8002A504:;
    R(A0) = 0xa;
    guest_call(c, 0x80045814, 0x8002a50c);
    guest_branch(c, true);
    goto L_8002A550;
L_8002A514:;
    R(A0) = 0xc;
    guest_call(c, 0x80045814, 0x8002a51c);
    guest_branch(c, true);
    goto L_8002A550;
L_8002A524:;
    load_word(c, V0, R(A0) + 0x2c8);
    set_reg(c, V1, 0x10000000);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(A0) + 0x2c8, R(V0));
    guest_branch(c, true);
    goto L_8002A560;
L_8002A538:;
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0));
    set_reg(c, V1, (u32)-16385);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A0), R(V0));
L_8002A550:;
    load_word(c, V0, R(S0) + 0x30);
    set_reg(c, V1, 0x08000000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x30, R(V0));
L_8002A560:;
    set_reg(c, V0, R(S3) - 0x28);
L_8002A564:;
    set_reg(c, V0, R(V0) < 0x6u);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S3) << 1;
        if (guest_branch(c, taken))
            goto L_8002A58C;
    }
    set_reg(c, AT, guest_hi(0x800d7c84));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + lo(0x800d7c84));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x1);
    R(A3) = R(S0);
    guest_call(c, 0x8006c2e4, 0x8002a58c);
L_8002A58C:;
    load_word(c, V1, R(S0) + 0x30);
    set_reg(c, V0, 0x08000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xf7ff0000;
        if (guest_branch(c, taken))
            goto L_8002A5D4;
    }
    set_reg(c, V0, R(V0) | 0xffff);
    load_word_hi(c, A0, 0x8008f050);
    set_reg(c, V0, R(V1) & R(V0));
    MEM_W32(R(S0) + 0x30, R(V0));
    guest_call(c, 0x80073dac, 0x8002a5b8);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    set_reg(c, A2, 0);
    R(S0) = R(V0);
    guest_call(c, 0x8002d580, 0x8002a5cc);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8002a5d4);
L_8002A5D4:;
    load_word(c, RA, R(SP) + 0x40);
    load_word(c, S3, R(SP) + 0x3c);
    load_word(c, S2, R(SP) + 0x38);
    load_word(c, S1, R(SP) + 0x34);
    load_word(c, S0, R(SP) + 0x30);
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}

bool nc_psx2_8002A674(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0xd0);
    store_word(c, R(SP) + 0xb0, R(S0));
    load_word_hi(c, S0, 0x800cf6d4);
    store_word(c, R(SP) + 0xc4, R(S5));
    set_reg(c, S5, R(A0));
    store_word(c, R(SP) + 0xc8, R(RA));
    store_word(c, R(SP) + 0xc0, R(S4));
    store_word(c, R(SP) + 0xbc, R(S3));
    store_word(c, R(SP) + 0xb8, R(S2));
    {
        const bool taken = R(S0) == 0;
        MEM_W32(R(SP) + 0xb4, R(S1));
        if (guest_branch(c, taken))
            goto L_8002A9A0;
    }
    load_word(c, V0, R(S5));
    guest_nop(c);
    load_word(c, A0, R(V0) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8002A9A0;
    R(A1) = R(SP) + 0x38;
    guest_call(c, 0x800348fc, 0x8002a6c4);
    load_word(c, S3, R(S0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S3) == 0))
        goto L_8002A9A0;
    load_word(c, V0, R(S3) + 0x38);
    guest_nop(c);
    load_word(c, S4, R(V0) + 0x20);
    guest_nop(c);
    {
        const bool taken = R(S4) == 0;
        R(A2) = R(SP) + 0x80;
        if (guest_branch(c, taken))
            goto L_8002A9A0;
    }
    store_half(c, R(SP) + 0x40, 0);
    store_half(c, R(SP) + 0x48, 0);
    store_half(c, R(SP) + 0x50, 0);
    store_half(c, R(SP) + 0x58, 0);
    load_word(c, V0, R(S5));
    guest_nop(c);
    load_half(c, V0, R(V0) + 0x4a);
    guest_nop(c);
    store_half(c, R(SP) + 0x54, R(V0));
    store_half(c, R(SP) + 0x44, R(V0));
    load_word(c, V0, R(S5));
    guest_nop(c);
    load_half(c, V0, R(V0) + 0x4a);
    guest_nop(c);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(SP) + 0x5c, R(V0));
    store_half(c, R(SP) + 0x4c, R(V0));
    load_word(c, V0, R(S5));
    guest_nop(c);
    load_half(c, V0, R(V0) + 0x4a);
    guest_nop(c);
    store_half(c, R(SP) + 0x4a, R(V0));
    store_half(c, R(SP) + 0x42, R(V0));
    load_word(c, V0, R(S5));
    guest_nop(c);
    load_half(c, V0, R(V0) + 0x4a);
    load_half(c, V1, R(SP) + 0x38);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(SP) + 0x5a, R(V0));
    store_half(c, R(SP) + 0x52, R(V0));
    store_half(c, R(S3) + 0x10, R(V1));
    load_half(c, V0, R(SP) + 0x3a);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x10);
    store_half(c, R(S3) + 0x12, R(V0));
    load_half(c, V0, R(SP) + 0x3c);
    guest_nop(c);
    store_half(c, R(S3) + 0x14, R(V0));
    load_signed_half(c, A0, R(SP) + 0x38);
    load_signed_half(c, A1, R(SP) + 0x3c);
    R(A0) = 0 - R(A0);
    guest_call(c, 0x80024b70, 0x8002a794);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002A9A0;
    load_word(c, V0, R(SP) + 0x80);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002A7D4;
    load_signed_half(c, V0, R(SP) + 0x3a);
    load_signed_half(c, V1, R(SP) + 0x88);
    set_reg(c, V0, 0 - R(V0));
    set_reg(c, A0, R(V1));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V1) == 0;
        R(V0) = 0 - R(A0);
        if (guest_branch(c, taken))
            goto L_8002A7D4;
    }
    set_reg(c, V0, R(V0) - 0x10);
    store_half(c, R(S3) + 0x12, R(V0));
L_8002A7D4:;
    load_word(c, V0, R(SP) + 0x80);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(SP) + 0x30;
        if (guest_branch(c, taken))
            goto L_8002A810;
    }
    load_signed_half(c, V0, R(SP) + 0x3a);
    load_signed_half(c, V1, R(SP) + 0x8a);
    set_reg(c, V0, 0 - R(V0));
    set_reg(c, A0, R(V1));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V1) == 0;
        R(V0) = 0 - R(A0);
        if (guest_branch(c, taken))
            goto L_8002A80C;
    }
    set_reg(c, V0, R(V0) - 0x10);
    store_half(c, R(S3) + 0x12, R(V0));
L_8002A80C:;
    set_reg(c, A0, R(SP) + 0x30);
L_8002A810:;
    set_reg(c, S2, R(SP) + 0x60);
    set_reg(c, A1, R(S2));
    set_reg(c, V0, 0xc00);
    set_address(c, S0, 0x800d763a);
    store_half(c, R(SP) + 0x30, 0);
    store_half(c, R(SP) + 0x34, R(V0));
    load_half(c, V1, R(S0));
    set_reg(c, V0, 0x400);
    set_reg(c, V0, R(V0) - R(V1));
    MEM_W16(R(SP) + 0x32, (u16)R(V0));
    guest_call(c, 0x8007a7a0, 0x8002a840);
    set_reg(c, S0, R(S0) + 0x2e);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x8002a84c);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8002a854);
    set_reg(c, A0, R(S3) + 0x10);
    set_reg(c, A1, R(S3) + 0x2c);
    set_reg(c, S1, R(SP) + 0x90);
    R(A2) = R(S1);
    guest_call(c, 0x8007a530, 0x8002a868);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S2));
    set_reg(c, S0, R(S3) + 0x18);
    R(A2) = R(S0);
    guest_call(c, 0x8007a0e0, 0x8002a87c);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x8002a884);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8002a88c);
    set_reg(c, A0, R(SP) + 0x48);
    set_reg(c, A1, R(SP) + 0x58);
    set_reg(c, A2, R(SP) + 0x40);
    set_reg(c, V0, R(SP) + 0x94);
    store_word(c, R(SP) + 0x24, R(V0));
    set_reg(c, V0, R(SP) + 0x98);
    load_word(c, V1, R(GP) + 0x380);
    set_reg(c, A3, R(SP) + 0x50);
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
    guest_call(c, 0x8007a6a0, 0x8002a8d8);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x200;
        if (guest_branch(c, taken))
            goto L_8002A9A0;
    }
    load_word(c, V1, R(GP) + 0x2a0);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(A3) = 0x00ff0000;
        if (guest_branch(c, taken))
            goto L_8002A9A0;
    }
    load_half(c, V0, R(S4) + 0xa);
    load_word(c, A0, R(GP) + 0x380);
    set_reg(c, V0, R(V0) & 0x1f);
    set_reg(c, V0, R(V0) | 0x40);
    store_half(c, R(S4) + 0xa, R(V0));
    load_word(c, V0, R(SP) + 0x94);
    load_word(c, V1, R(S5) + 0x28);
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x94, R(V0));
    store_word(c, R(A0) + 0x4, R(V1));
    load_byte(c, V0, R(S4) + 0x3);
    guest_nop(c);
    store_byte(c, R(A0) + 0x7, R(V0));
    load_word(c, A1, R(GP) + 0x380);
    load_word(c, V0, R(S4) + 0x4);
    load_word(c, A2, R(A1));
    store_word(c, R(A1) + 0xc, R(V0));
    load_word(c, V0, R(S4) + 0x8);
    set_reg(c, A3, R(A3) | 0xffff);
    store_word(c, R(A1) + 0x14, R(V0));
    load_half(c, V0, R(S4) + 0xc);
    set_reg(c, T0, 0xff000000);
    store_half(c, R(A1) + 0x1c, R(V0));
    load_half(c, V0, R(S4) + 0x10);
    set_reg(c, V1, R(A1) + 0x28);
    store_half(c, R(A1) + 0x24, R(V0));
    load_word(c, A0, R(SP) + 0x94);
    load_word(c, V0, R(GP) + 0x364);
    set_reg(c, A0, R(A0) << 2);
    set_reg(c, A0, R(A0) + R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, A2, R(A2) & R(T0));
    store_word(c, R(GP) + 0x380, R(V1));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, A2, R(A2) | R(V0));
    store_word(c, R(A1), R(A2));
    set_reg(c, A1, R(A1) & R(A3));
    load_word(c, V0, R(GP) + 0x2a0);
    load_word(c, V1, R(A0));
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V1, R(V1) & R(T0));
    set_reg(c, V1, R(V1) | R(A1));
    store_word(c, R(GP) + 0x2a0, R(V0));
    store_word(c, R(A0), R(V1));
L_8002A9A0:;
    load_word(c, RA, R(SP) + 0xc8);
    load_word(c, S5, R(SP) + 0xc4);
    load_word(c, S4, R(SP) + 0xc0);
    load_word(c, S3, R(SP) + 0xbc);
    load_word(c, S2, R(SP) + 0xb8);
    load_word(c, S1, R(SP) + 0xb4);
    load_word(c, S0, R(SP) + 0xb0);
    set_reg(c, SP, R(SP) + 0xd0);
    guest_return(c);
    return true;
}

bool nc_psx2_8002A9C8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    load_word(c, V0, R(A0));
    load_word(c, A2, R(A0) + 0x4);
    {
        const bool taken = R(V0) == 0;
        R(T0) = 0;
        if (guest_branch(c, taken))
            goto L_8002AA8C;
    }
    load_word(c, V0, R(V0) + 0x10);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_8002AA8C;
    }
L_8002A9EC:;
    load_word(c, V1, R(A0));
    set_reg(c, V0, R(A1) << 2);
    load_word(c, V1, R(V1) + 0x10);
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(V0), 0);
    set_reg(c, V0, (s32)R(A1) < 48);
    if (guest_branch(c, R(V0) != 0))
        goto L_8002A9EC;
    {
        const bool taken = R(T0) == 0;
        R(V0) = R(T0) << 2;
        if (guest_branch(c, taken))
            goto L_8002AA2C;
    }
    set_reg(c, T0, R(T0) - 0x1);
L_8002AA1C:;
    set_reg(c, V0, R(T0) << 2);
    set_reg(c, V0, R(V0) + R(SP));
    load_word(c, A2, R(V0));
    set_reg(c, V0, R(T0) << 2);
L_8002AA2C:;
    set_reg(c, A3, R(V0) + R(SP));
L_8002AA30:;
    load_byte(c, A1, R(A2) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_8002AA58;
    load_word(c, V0, R(A0));
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x10);
    set_reg(c, V0, R(A1) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(V0) - 0x4, R(A2));
L_8002AA58:;
    load_word(c, V0, R(A2) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002AA74;
    store_word(c, R(A3), R(V0));
    set_reg(c, A3, R(A3) + 0x4);
    set_reg(c, T0, R(T0) + 0x1);
L_8002AA74:;
    load_word(c, A2, R(A2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(A2) != 0))
        goto L_8002AA30;
    {
        const bool taken = R(T0) != 0;
        R(T0) = R(T0) - 0x1;
        if (guest_branch(c, taken))
            goto L_8002AA1C;
    }
L_8002AA8C:;
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_8002AA98(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V1, R(S1));
    guest_nop(c);
    {
        const bool taken = R(V1) == 0;
        R(S2) = R(A1);
        if (guest_branch(c, taken))
            goto L_8002ABB4;
    }
    set_reg(c, V0, 0x400);
    store_half(c, R(V1) + 0x30, R(V0));
    load_word(c, V0, R(S1));
    set_reg(c, V1, 0x7fff0000);
    store_word(c, R(V0) + 0x1c, R(S2));
    store_word(c, R(V0) + 0x18, R(S2));
    store_word(c, R(V0) + 0x20, R(S2));
    load_word(c, V0, R(S1) + 0x30);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0x00080000);
    store_word(c, R(S1) + 0x30, R(V0));
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8002ABA8;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x14);
    guest_nop(c);
    {
        const bool taken = R(V1) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8002ABAC;
    }
    load_byte(c, V0, R(V1) + 0x9);
    load_word(c, V1, R(V1) + 0x14);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_half(c, S0, R(V0) - 0x2);
    R(S0) = R(S0) - 0x1;
    guest_call(c, 0x8002b5fc, 0x8002ab30);
    set_reg(c, V0, R(V0) & 0x3f);
    set_reg(c, V0, R(V0) + 0x1);
    nc_div(c, R(S0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V0) != 0))
        goto L_8002AB48;
    nc_break(c, 0x8002ab44, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002AB48:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(V0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002AB60;
    }
    if (guest_branch(c, R(S0) != R(AT)))
        goto L_8002AB60;
    nc_break(c, 0x8002ab5c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002AB60:;
    set_reg(c, S0, c->lo);
    set_reg(c, V1, 0x2aaa0000);
    set_reg(c, V1, R(V1) | 0xaaab);
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 2);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, A2, c->hi);
    set_reg(c, V1, (u32)((s32)R(A2) >> 3));
    set_reg(c, V1, R(V1) - R(V0));
    load_word(c, V0, R(S1));
    set_reg(c, V1, R(S2) - R(V1));
    store_word(c, R(V0) + 0x1c, R(V1));
    store_word(c, R(V0) + 0x18, R(V1));
    store_word(c, R(V0) + 0x20, R(V1));
L_8002ABA8:;
    set_reg(c, A0, R(S1));
L_8002ABAC:;
    R(A1) = R(S2);
    guest_call(c, 0x80039ab0, 0x8002abb4);
L_8002ABB4:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8002ABD0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(S2));
    load_word_hi(c, S2, 0x8008ef10);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, 0);
    store_word(c, R(SP) + 0x10, R(S0));
    set_address(c, S0, 0x800cf184);
    store_word(c, R(SP) + 0x1c, R(RA));
L_8002ABF8:;
    load_word(c, A0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8002AC44;
    load_word(c, V0, R(A0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002AC44;
    load_word(c, V0, R(A0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002AC44;
    load_word(c, V0, R(V0) + 0x14);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002AC44;
    R(A1) = R(S2);
    guest_call(c, 0x8002aa98, 0x8002ac44);
L_8002AC44:;
    set_reg(c, S1, R(S1) + 0x1);
    set_reg(c, V0, (s32)R(S1) < 320);
    {
        const bool taken = R(V0) != 0;
        R(S0) = R(S0) + 0x4;
        if (guest_branch(c, taken))
            goto L_8002ABF8;
    }
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8002AC70(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_address(c, A0, 0x800d7630);
    set_reg(c, A1, 0);
    store_word(c, R(SP) + 0x14, R(RA));
    R(A2) = 0x17c;
    guest_call(c, 0x80072910, 0x8002ac94);
    set_reg(c, V0, 0xfa);
    store_half(c, R(S0) + 0x4, R(V0));
    set_reg(c, V0, 0x5);
    store_word(c, R(S0) + 0x148, R(V0));
    set_reg(c, V0, 0x2);
    set_reg(c, V1, 0x2d5);
    store_word(c, R(S0) + 0x14c, R(V0));
    set_reg(c, V0, 0xb4);
    store_half(c, R(S0), 0);
    store_half(c, R(S0) + 0x2, 0);
    store_half(c, R(S0) + 0x8, 0);
    store_half(c, R(S0) + 0xa, 0);
    store_half(c, R(S0) + 0xc, 0);
    store_half(c, R(S0) + 0x20, 0);
    store_half(c, R(S0) + 0x22, 0);
    store_half(c, R(S0) + 0x24, 0);
    store_word(c, R(S0) + 0x128, 0);
    store_word(c, R(S0) + 0x12c, 0);
    store_word(c, R(S0) + 0x134, R(V1));
    store_word(c, R(S0) + 0x130, R(V1));
    store_word(c, R(S0) + 0x13c, R(V0));
    store_word(c, R(S0) + 0x138, R(V0));
    store_word(c, R(S0) + 0x140, R(V1));
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8002AD04(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 0x2d5);
    store_word(c, R(A0) + 0x140, R(V0));
    set_reg(c, V0, 0xb4);
    store_word(c, R(A0) + 0x13c, R(V0));
    set_reg(c, V0, 0x2d);
    MEM_W16(R(A0) + 0x8, (u16)R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_8002AD20(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 0x453);
    store_word(c, R(A0) + 0x140, R(V0));
    set_reg(c, V0, 0x186);
    store_word(c, R(A0) + 0x13c, R(V0));
    set_reg(c, V0, 0x66);
    MEM_W16(R(A0) + 0x8, (u16)R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_8002B658(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x60);
    store_word(c, R(SP) + 0x44, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x48, R(S4));
    set_reg(c, V0, R(S3) << 3);
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) + R(S3));
    store_word(c, R(SP) + 0x20, R(A1));
    set_reg(c, A1, R(V0) << 2);
    store_word(c, R(SP) + 0x5c, R(RA));
    store_word(c, R(SP) + 0x58, R(FP));
    store_word(c, R(SP) + 0x54, R(S7));
    store_word(c, R(SP) + 0x50, R(S6));
    store_word(c, R(SP) + 0x4c, R(S5));
    store_word(c, R(SP) + 0x40, R(S2));
    store_word(c, R(SP) + 0x3c, R(S1));
    store_word(c, R(SP) + 0x38, R(S0));
    set_reg(c, V1, R(A1) + R(V1));
    load_word(c, S1, R(V1) + 0x18);
    load_word(c, V0, R(V1) + 0x4);
    load_word(c, A0, R(V1));
    set_reg(c, S6, R(V0) & 0xf);
    set_reg(c, V0, R(A0) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(S4) = 0;
        if (guest_branch(c, taken))
            goto L_8002B6D0;
    }
    set_reg(c, V0, 0xfeff0000);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V0, R(A0) & R(V0));
    store_word(c, R(V1), R(V0));
L_8002B6D0:;
    set_reg(c, V0, 0x44440000);
    set_reg(c, V0, R(V0) | 0x4444);
    set_reg(c, V0, R(S1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S3) << 3;
        if (guest_branch(c, taken))
            goto L_8002B714;
    }
    load_word_hi(c, V0, 0x8008f0c8);
    guest_nop(c);
    set_reg(c, A0, R(A1) + R(V0));
    load_word(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (u32)-4097;
        if (guest_branch(c, taken))
            goto L_8002B710;
    }
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(A0), R(V0));
L_8002B710:;
    set_reg(c, V0, R(S3) << 3);
L_8002B714:;
    set_reg(c, V0, R(V0) + R(S3));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, A0, R(V0) << 2);
    set_reg(c, V1, R(A0) + R(V1));
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002B86C;
    {
        const bool taken = R(S6) == 0;
        R(S0) = 0;
        if (guest_branch(c, taken))
            goto L_8002B8BC;
    }
    set_address(c, FP, 0x800ca564);
    set_address(c, S7, 0x800cc168);
    set_reg(c, S5, R(A0));
    set_reg(c, S2, 0);
L_8002B75C:;
    load_word(c, T0, R(SP) + 0x20);
    guest_nop(c);
    {
        const bool taken = R(T0) != 0;
        R(V0) = R(S1) & 0x2;
        if (guest_branch(c, taken))
            goto L_8002B7DC;
    }
    set_reg(c, V0, R(S1) & 0x8);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S3);
        if (guest_branch(c, taken))
            goto L_8002B850;
    }
    set_reg(c, A1, R(S0));
    set_reg(c, A2, R(SP) + 0x18);
    set_reg(c, A3, R(SP) + 0x1c);
    store_word(c, R(SP) + 0x10, R(FP));
    MEM_W32(R(SP) + 0x14, R(S7));
    guest_call(c, 0x80024118, 0x8002b790);
    {
        const bool taken = R(V0) == 0;
        R(S4) = 0x1;
        if (guest_branch(c, taken))
            goto L_8002B7B4;
    }
    load_word(c, A1, R(SP) + 0x18);
    load_word(c, A2, R(SP) + 0x1c);
    set_address(c, A3, 0x800a0fd8);
    R(A0) = R(V0) - 0x1;
    guest_call(c, 0x8002c988, 0x8002b7b0);
    set_reg(c, S4, 0x1);
L_8002B7B4:;
    set_reg(c, V1, 0x2);
    load_word_hi(c, V0, 0x8008f0c8);
    set_reg(c, V1, R(V1) << (R(S2) & 31));
    set_reg(c, V0, R(S5) + R(V0));
    load_word(c, A0, R(V0) + 0x18);
    set_reg(c, V1, ~(0 | R(V1)));
    set_reg(c, A0, R(A0) & R(V1));
    MEM_W32(R(V0) + 0x18, R(A0));
    guest_branch(c, true);
    goto L_8002B850;
L_8002B7DC:;
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S3);
        if (guest_branch(c, taken))
            goto L_8002B850;
    }
    set_reg(c, A1, R(S0));
    set_reg(c, A2, R(SP) + 0x18);
    set_reg(c, A3, R(SP) + 0x1c);
    store_word(c, R(SP) + 0x10, R(FP));
    MEM_W32(R(SP) + 0x14, R(S7));
    guest_call(c, 0x80024118, 0x8002b7fc);
    {
        const bool taken = R(V0) == 0;
        R(S4) = 0x1;
        if (guest_branch(c, taken))
            goto L_8002B820;
    }
    load_word(c, A1, R(SP) + 0x18);
    load_word(c, A2, R(SP) + 0x1c);
    set_address(c, A3, 0x800a0fd8);
    R(A0) = R(V0) - 0x1;
    guest_call(c, 0x8002c988, 0x8002b81c);
    set_reg(c, S4, 0x1);
L_8002B820:;
    set_reg(c, V0, 0x2);
    load_word_hi(c, A0, 0x8008f0c8);
    set_reg(c, V0, R(V0) << (R(S2) & 31));
    set_reg(c, A0, R(S5) + R(A0));
    load_word(c, V1, R(A0) + 0x18);
    set_reg(c, V0, ~(0 | R(V0)));
    set_reg(c, V1, R(V1) & R(V0));
    set_reg(c, V0, 0x8);
    set_reg(c, V0, R(V0) << (R(S2) & 31));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A0) + 0x18, R(V1));
L_8002B850:;
    set_reg(c, S1, (u32)((s32)R(S1) >> 4));
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < (s32)R(S6));
    {
        const bool taken = R(V0) != 0;
        R(S2) = R(S2) + 0x4;
        if (guest_branch(c, taken))
            goto L_8002B75C;
    }
    R(V0) = R(S3) << 3;
    guest_branch(c, true);
    goto L_8002B8C0;
L_8002B86C:;
    {
        const bool taken = R(S6) == 0;
        R(S0) = 0;
        if (guest_branch(c, taken))
            goto L_8002B8BC;
    }
    set_reg(c, A1, R(V1));
    set_reg(c, A3, 0x2);
    set_reg(c, A2, 0x8);
L_8002B880:;
    set_reg(c, V0, R(S1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S0) << 2;
        if (guest_branch(c, taken))
            goto L_8002B8AC;
    }
    set_reg(c, S4, 0x1);
    set_reg(c, V1, R(A3) << (R(V0) & 31));
    set_reg(c, V1, ~(0 | R(V1)));
    load_word(c, A0, R(A1) + 0x18);
    set_reg(c, V0, R(A2) << (R(V0) & 31));
    set_reg(c, A0, R(A0) & R(V1));
    set_reg(c, A0, R(A0) | R(V0));
    store_word(c, R(A1) + 0x18, R(A0));
L_8002B8AC:;
    set_reg(c, S0, R(S0) + 0x1);
    set_reg(c, V0, (s32)R(S0) < (s32)R(S6));
    {
        const bool taken = R(V0) != 0;
        R(S1) = (u32)((s32)R(S1) >> 4);
        if (guest_branch(c, taken))
            goto L_8002B880;
    }
L_8002B8BC:;
    set_reg(c, V0, R(S3) << 3);
L_8002B8C0:;
    set_reg(c, V0, R(V0) + R(S3));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, S0, R(V0) << 2);
    set_reg(c, V1, R(S0) + R(V1));
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) >> 21);
    set_reg(c, A0, R(V0) & 0x3);
    if (guest_branch(c, R(A0) == 0))
        goto L_8002B8F4;
    R(A1) = R(S3);
    guest_call(c, 0x8002b990, 0x8002b8f4);
L_8002B8F4:;
    if (guest_branch(c, R(S4) == 0))
        goto L_8002B95C;
    load_word_hi(c, V0, 0x8008f0c8);
    guest_nop(c);
    set_reg(c, V0, R(S0) + R(V0));
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) >> 15);
    set_reg(c, A0, R(V0) & 0x3c);
    set_reg(c, AT, guest_hi(0x800d7c8a));
    set_reg(c, AT, R(AT) + R(A0));
    load_signed_half(c, V0, R(AT) + lo(0x800d7c8a));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002B95C;
    set_reg(c, AT, guest_hi(0x800d7c88));
    set_reg(c, AT, R(AT) + R(A0));
    load_signed_half(c, S0, R(AT) + lo(0x800d7c88));
    guest_nop(c);
    {
        const bool taken = R(S0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8002B95C;
    }
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8002b95c);
L_8002B95C:;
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

bool nc_psx2_8002B990(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(A0) != R(V0);
        MEM_W32(R(SP) + 0x10, R(RA));
        if (guest_branch(c, taken))
            goto L_8002B9B0;
    }
    set_reg(c, A0, R(A1));
    set_reg(c, A1, 0x4040);
    R(A2) = 0x4080;
    guest_call(c, 0x8001f868, 0x8002b9b0);
L_8002B9B0:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8002B9C0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, T1, R(A0));
    load_word(c, A0, R(GP) + 0x298);
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x24, R(S1));
    load_word(c, S1, R(SP) + 0x48);
    store_word(c, R(SP) + 0x28, R(S2));
    load_word(c, S2, R(SP) + 0x4c);
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x2c, R(S3));
    store_word(c, R(SP) + 0x20, R(S0));
    load_half(c, V0, R(A0) + 0x12);
    load_word(c, S3, R(SP) + 0x50);
    {
        const bool taken = R(V0) == 0;
        R(T2) = R(A1);
        if (guest_branch(c, taken))
            goto L_8002BA38;
    }
    set_address(c, T0, 0x8009ebd8);
L_8002BA00:;
    {
        const bool taken = R(A0) == R(T0);
        R(A1) = R(A0);
        if (guest_branch(c, taken))
            goto L_8002BD48;
    }
    set_reg(c, V1, R(A0) + 0x14);
    set_reg(c, A0, R(V1));
    load_word(c, V0, R(GP) + 0x3a4);
    load_half(c, V1, R(A1) + 0x26);
    set_reg(c, V0, R(V0) + 0x30);
    store_word(c, R(GP) + 0x3a4, R(V0));
    load_word(c, V0, R(GP) + 0x3e4);
    store_word(c, R(GP) + 0x298, R(A0));
    set_reg(c, V0, R(V0) + 0x18);
    store_word(c, R(GP) + 0x3e4, R(V0));
    if (guest_branch(c, R(V1) != 0))
        goto L_8002BA00;
L_8002BA38:;
    set_reg(c, A1, 0x55550000);
    set_reg(c, A1, R(A1) | 0x5556);
    load_signed_half(c, V0, R(S1));
    load_signed_half(c, V1, R(S2));
    load_signed_half(c, A0, R(S3));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    store_half(c, R(SP) + 0x10, R(V0));
    load_signed_half(c, V0, R(S1) + 0x2);
    load_signed_half(c, V1, R(S2) + 0x2);
    load_signed_half(c, A0, R(S3) + 0x2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    store_half(c, R(SP) + 0x12, R(V0));
    load_signed_half(c, V0, R(S1) + 0x4);
    load_signed_half(c, V1, R(S2) + 0x4);
    load_signed_half(c, A0, R(S3) + 0x4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    load_word(c, A0, R(GP) + 0x298);
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    store_half(c, R(SP) + 0x14, R(V0));
    store_word(c, R(A0) + 0x10, R(A3));
    load_word(c, V1, R(GP) + 0x3e4);
    store_half(c, R(A0) + 0x8, R(T1));
    store_half(c, R(A0) + 0xa, R(T2));
    store_half(c, R(A0) + 0xc, R(A2));
    load_half(c, V0, R(S1));
    guest_nop(c);
    store_half(c, R(V1), R(V0));
    load_half(c, V0, R(S1) + 0x2);
    guest_nop(c);
    store_half(c, R(V1) + 0x2, R(V0));
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(V1) + 0x4, R(V0));
    load_half(c, V0, R(S2));
    guest_nop(c);
    store_half(c, R(V1) + 0x8, R(V0));
    load_half(c, V0, R(S2) + 0x2);
    guest_nop(c);
    store_half(c, R(V1) + 0xa, R(V0));
    load_half(c, V0, R(S2) + 0x4);
    guest_nop(c);
    store_half(c, R(V1) + 0xc, R(V0));
    load_half(c, V0, R(S3));
    guest_nop(c);
    store_half(c, R(V1) + 0x10, R(V0));
    load_half(c, V0, R(S3) + 0x2);
    guest_nop(c);
    store_half(c, R(V1) + 0x12, R(V0));
    load_half(c, V0, R(S3) + 0x4);
    guest_nop(c);
    store_half(c, R(V1) + 0x14, R(V0));
    load_half(c, V0, R(S1) + 0x6);
    guest_nop(c);
    store_half(c, R(V1) + 0x6, R(V0));
    load_half(c, V0, R(S2) + 0x6);
    guest_nop(c);
    store_half(c, R(V1) + 0xe, R(V0));
    load_half(c, V0, R(S3) + 0x6);
    guest_nop(c);
    store_half(c, R(V1) + 0x16, R(V0));
    set_reg(c, V0, 0x1);
    MEM_W16(R(A0) + 0x12, (u16)R(V0));
    guest_call(c, 0x8002b5fc, 0x8002bb6c);
    set_reg(c, S0, R(V0) & 0x1fff);
    set_reg(c, S0, R(S0) - 0x1000);
    R(A0) = R(S0);
    guest_call(c, 0x8003531c, 0x8002bb7c);
    set_reg(c, A0, R(S0));
    R(S0) = R(V0);
    guest_call(c, 0x80035338, 0x8002bb88);
    set_reg(c, A0, guest_hi(0x800a0fe0));
    load_signed_half(c, A0, 0x800a0fe0);
    guest_nop(c);
    nc_mult(c, R(A0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, guest_hi(0x800a0fe2));
    load_signed_half(c, V1, 0x800a0fe2);
    guest_nop(c);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(V1), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(A1) - R(T0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 13));
    store_half(c, R(SP) + 0x18, R(V0));
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(A0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 13));
    MEM_W16(R(SP) + 0x1c, (u16)R(V0));
    guest_call(c, 0x8002b5fc, 0x8002bbec);
    set_reg(c, V0, R(V0) & 0x3fff);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(SP) + 0x1a, R(V0));
    load_signed_half(c, V1, R(S1));
    load_signed_half(c, V0, R(SP) + 0x10);
    load_word(c, A1, R(GP) + 0x3a4);
    set_reg(c, V1, R(V1) - R(V0));
    load_signed_half(c, V0, R(SP) + 0x18);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(A1), R(V0));
    load_signed_half(c, V1, R(S1) + 0x2);
    load_signed_half(c, V0, R(SP) + 0x12);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    load_signed_half(c, V0, R(SP) + 0x1a);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(A1) + 0x4, R(V0));
    load_signed_half(c, V1, R(S1) + 0x4);
    load_signed_half(c, V0, R(SP) + 0x14);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    load_signed_half(c, V0, R(SP) + 0x1c);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(A1) + 0x8, R(V0));
    load_signed_half(c, V1, R(S2));
    load_signed_half(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    load_signed_half(c, V0, R(SP) + 0x18);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(A1) + 0x10, R(V0));
    load_signed_half(c, V1, R(S2) + 0x2);
    load_signed_half(c, V0, R(SP) + 0x12);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    load_signed_half(c, V0, R(SP) + 0x1a);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(A1) + 0x14, R(V0));
    load_signed_half(c, V1, R(S2) + 0x4);
    load_signed_half(c, V0, R(SP) + 0x14);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    load_signed_half(c, V0, R(SP) + 0x1c);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(A1) + 0x18, R(V0));
    load_signed_half(c, V1, R(S3));
    load_signed_half(c, A0, R(SP) + 0x10);
    set_reg(c, V0, R(A1) + 0x10);
    store_word(c, R(GP) + 0x3a4, R(V0));
    load_signed_half(c, V0, R(SP) + 0x18);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(A1) + 0x20, R(V0));
    load_signed_half(c, V1, R(S3) + 0x2);
    load_signed_half(c, A0, R(SP) + 0x12);
    set_reg(c, V0, R(A1) + 0x20);
    store_word(c, R(GP) + 0x3a4, R(V0));
    load_signed_half(c, V0, R(SP) + 0x1a);
    set_reg(c, V1, R(V1) - R(A0));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(A1) + 0x24, R(V0));
    load_signed_half(c, V1, R(S3) + 0x4);
    load_signed_half(c, V0, R(SP) + 0x14);
    load_word(c, A0, R(GP) + 0x298);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(V1) << 3);
    load_signed_half(c, V0, R(SP) + 0x1c);
    set_reg(c, A0, R(A0) + 0x14);
    store_word(c, R(GP) + 0x298, R(A0));
    set_reg(c, V0, R(V0) - R(V1));
    store_word(c, R(A1) + 0x28, R(V0));
    load_word(c, V0, R(GP) + 0x3e4);
    load_word_hi(c, V1, 0x800a0fe8);
    set_reg(c, V0, R(V0) + 0x18);
    set_reg(c, V1, R(V1) + 0x1);
    store_word(c, R(GP) + 0x3e4, R(V0));
    store_word_at(c, 0x800a0fe8, R(V1));
L_8002BD48:;
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S3, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8002BD68(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x158);
    store_word(c, R(SP) + 0x148, R(S6));
    set_reg(c, S6, R(A0));
    store_word(c, R(SP) + 0x154, R(RA));
    store_word(c, R(SP) + 0x150, R(FP));
    store_word(c, R(SP) + 0x14c, R(S7));
    store_word(c, R(SP) + 0x144, R(S5));
    store_word(c, R(SP) + 0x140, R(S4));
    store_word(c, R(SP) + 0x13c, R(S3));
    store_word(c, R(SP) + 0x138, R(S2));
    store_word(c, R(SP) + 0x134, R(S1));
    store_word(c, R(SP) + 0x130, R(S0));
    set_address(c, A1, 0x800184f8);
    load_word(c, V0, R(A1));
    load_word(c, V1, R(A1) + 0x4);
    load_word(c, A0, R(A1) + 0x8);
    store_word(c, R(SP) + 0x48, R(V0));
    store_word(c, R(SP) + 0x4c, R(V1));
    store_word(c, R(SP) + 0x50, R(A0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x54, R(V0));
    guest_call(c, 0x8002b5fc, 0x8002bdcc);
    set_reg(c, T5, R(V0) & 0x3f);
    set_address(c, T9, 0x8009a944);
    load_word(c, V1, R(S6) + 0x4);
    load_word(c, A0, R(S6));
    load_word(c, T8, R(S6) + 0x8);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_address(c, V1, 0x800ca564);
    set_reg(c, FP, R(V0) + R(V1));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, T9, R(V0) + R(T9));
    set_reg(c, V1, R(T8) << 2);
    store_word(c, R(SP) + 0x60, R(T8));
    set_reg(c, T8, R(SP) + 0x20);
    store_word(c, R(SP) + 0x68, R(T9));
    load_word(c, T9, R(SP) + 0x60);
    set_reg(c, A3, R(V1) + R(T8));
    store_word(c, R(SP) + 0x120, R(T8));
    set_reg(c, V0, R(T9) + 0x1);
    set_reg(c, V0, R(V0) & 0x3);
    load_word(c, T9, R(SP) + 0x120);
    set_reg(c, T8, R(V0) << 2);
    store_word(c, R(SP) + 0xa0, R(T8));
    set_reg(c, A2, R(T8) + R(T9));
    load_word(c, T8, R(SP) + 0x60);
    store_word(c, R(SP) + 0x98, R(V0));
    set_reg(c, V0, R(T8) + 0x2);
    set_reg(c, V0, R(V0) & 0x3);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A1, R(V0) + R(T9));
    store_word(c, R(SP) + 0xa8, R(V0));
    set_reg(c, V0, R(T8) + 0x3);
    set_reg(c, V0, R(V0) & 0x3);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V0) + R(T9));
    load_word(c, T9, R(SP) + 0x68);
    load_word(c, T8, R(SP) + 0xa0);
    guest_nop(c);
    set_reg(c, T8, R(T8) + R(T9));
    store_word(c, R(SP) + 0xb0, R(T8));
    load_word(c, T8, R(SP) + 0xa8);
    set_reg(c, V1, R(V1) + R(T9));
    set_reg(c, T9, R(T8) + R(T9));
    store_word(c, R(SP) + 0xb8, R(T9));
    load_word(c, T9, R(SP) + 0x68);
    load_word(c, A3, R(A3) + 0x28);
    load_word(c, T8, R(SP) + 0xb0);
    set_reg(c, V0, R(V0) + R(T9));
    store_word(c, R(SP) + 0x70, R(A3));
    load_word(c, A1, R(A1) + 0x28);
    load_word(c, S1, R(A2) + 0x28);
    load_word(c, T9, R(SP) + 0xb8);
    store_word(c, R(SP) + 0x78, R(A1));
    load_word(c, V1, R(V1));
    load_word(c, S3, R(A0) + 0x28);
    store_word(c, R(SP) + 0x80, R(V1));
    load_word(c, T8, R(T8));
    guest_nop(c);
    store_word(c, R(SP) + 0x88, R(T8));
    load_word(c, T9, R(T9));
    guest_nop(c);
    store_word(c, R(SP) + 0x90, R(T9));
    load_word(c, V1, R(S6) + 0xc);
    load_word(c, S4, R(V0));
    {
        const bool taken = R(V1) != 0;
        R(S7) = R(FP) + 0x8;
        if (guest_branch(c, taken))
            goto L_8002C298;
    }
    set_reg(c, A0, R(A3) << 1);
    set_reg(c, A1, R(A0) + R(S7));
    load_word(c, V1, R(S6) + 0x10);
    load_byte(c, V0, R(A1));
    guest_nop(c);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S1, R(S1) << 1);
    set_reg(c, A2, R(S1) + R(S7));
    set_reg(c, T8, 0x40);
    set_reg(c, T1, c->lo);
    load_byte(c, V0, R(A2));
    set_reg(c, A3, R(T8) - R(V1));
    nc_mult(c, R(V0), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    load_byte(c, V0, R(A1) + 0x1);
    guest_nop(c);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(A0) + R(FP));
    set_reg(c, S3, R(S3) << 1);
    set_reg(c, S5, R(S4) << 3);
    load_word(c, T9, R(SP) + 0x80);
    set_reg(c, T8, R(S3) + R(FP));
    store_word(c, R(SP) + 0xd0, R(T8));
    set_address(c, T8, 0x800cc168);
    load_half(c, A0, R(A0) + 0x8);
    set_reg(c, V0, R(T9) << 3);
    set_reg(c, V0, R(V0) + R(T8));
    set_reg(c, A1, c->lo);
    load_byte(c, V1, R(A2) + 0x1);
    load_word(c, T9, R(SP) + 0xd0);
    nc_mult(c, R(V1), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, A2, R(T9) + 0x8);
    store_word(c, R(SP) + 0x10, R(V0));
    load_word(c, V0, R(S6) + 0x14);
    set_reg(c, T8, R(S5) + R(T8));
    store_word(c, R(SP) + 0xd8, R(T8));
    store_word(c, R(SP) + 0x18, R(T8));
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(T1) + R(T0));
    set_reg(c, V1, (u32)((s32)R(V0) >> 6));
    load_word(c, A3, R(FP) + 0x10);
    set_reg(c, T2, c->lo);
    set_reg(c, V0, R(A1) + R(T2));
    set_reg(c, S0, (u32)((s32)R(V0) >> 6));
    set_reg(c, S0, R(S0) << 8);
    store_word(c, R(SP) + 0xc0, R(S0));
    set_reg(c, V1, R(S0) + R(V1));
    store_word(c, R(SP) + 0xc8, R(V1));
    load_word(c, A1, R(SP) + 0xc8);
    MEM_W32(R(SP) + 0x128, R(T5));
    guest_call(c, 0x8002b9c0, 0x8002bfbc);
    set_reg(c, S1, R(S1) + R(FP));
    load_word(c, T9, R(SP) + 0x78);
    load_word(c, A0, R(SP) + 0xc8);
    set_reg(c, S0, R(T9) << 1);
    set_reg(c, T8, R(S0) + R(FP));
    store_word(c, R(SP) + 0xe0, R(T8));
    load_half(c, A2, R(T8) + 0x8);
    set_address(c, T8, 0x800cc168);
    load_word(c, T9, R(SP) + 0x88);
    load_half(c, A1, R(S1) + 0x8);
    load_word(c, V1, R(S6) + 0x14);
    set_reg(c, V0, R(T9) << 3);
    set_reg(c, V0, R(V0) + R(T8));
    load_word(c, T9, R(SP) + 0x90);
    store_word(c, R(SP) + 0x14, R(V0));
    store_word(c, R(SP) + 0x10, R(V1));
    set_reg(c, S1, R(T9) << 3);
    set_reg(c, T8, R(S1) + R(T8));
    store_word(c, R(SP) + 0xe8, R(T8));
    store_word(c, R(SP) + 0x18, R(T8));
    load_word(c, A3, R(FP) + 0x10);
    R(S0) = R(S0) + R(S7);
    guest_call(c, 0x8002b9c0, 0x8002c01c);
    load_byte(c, V0, R(S0));
    load_word(c, T5, R(SP) + 0x128);
    guest_nop(c);
    nc_mult(c, R(V0), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S3, R(S3) + R(S7));
    set_reg(c, T8, 0x40);
    set_reg(c, T0, c->lo);
    load_byte(c, V0, R(S3));
    set_reg(c, S4, R(T8) - R(T5));
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    set_reg(c, AT, guest_hi(0x800cc168));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V0, R(AT) + lo(0x800cc168));
    guest_nop(c);
    nc_mult(c, R(V0), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, AT, guest_hi(0x800cc168));
    set_reg(c, AT, R(AT) + R(S5));
    load_signed_half(c, V0, R(AT) + lo(0x800cc168));
    guest_nop(c);
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    load_byte(c, V0, R(S0) + 0x1);
    guest_nop(c);
    nc_mult(c, R(V0), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V1) + R(T1));
    load_byte(c, V1, R(S3) + 0x1);
    set_reg(c, V0, (u32)((s32)R(V0) >> 6));
    store_half(c, R(SP) + 0x38, R(V0));
    set_reg(c, A2, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16a));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V0, R(AT) + lo(0x800cc16a));
    guest_nop(c);
    nc_mult(c, R(V0), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16a));
    set_reg(c, AT, R(AT) + R(S5));
    load_signed_half(c, V0, R(AT) + lo(0x800cc16a));
    guest_nop(c);
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(V1), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(A0) + R(T1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 6));
    store_half(c, R(SP) + 0x3a, R(V0));
    set_reg(c, A1, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16c));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V0, R(AT) + lo(0x800cc16c));
    guest_nop(c);
    nc_mult(c, R(V0), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16c));
    set_reg(c, AT, R(AT) + R(S5));
    load_signed_half(c, V0, R(AT) + lo(0x800cc16c));
    guest_nop(c);
    nc_mult(c, R(V0), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T9, R(SP) + 0xd0);
    load_word(c, A0, R(SP) + 0xc8);
    set_reg(c, V0, R(T0) + R(A3));
    set_reg(c, V0, (u32)((s32)R(V0) >> 6));
    store_word(c, R(SP) + 0x58, R(V0));
    set_reg(c, V0, R(A2) + R(A1));
    set_reg(c, S2, (u32)((s32)R(V0) >> 6));
    load_word(c, T8, R(SP) + 0x58);
    set_reg(c, S0, R(S2) << 8);
    set_reg(c, S0, R(S0) + R(T8));
    set_reg(c, T1, c->lo);
    set_reg(c, V0, R(V1) + R(T1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 6));
    store_half(c, R(SP) + 0x3c, R(V0));
    set_reg(c, AT, guest_hi(0x800cc16e));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V0, R(AT) + lo(0x800cc16e));
    set_reg(c, AT, guest_hi(0x800cc16e));
    set_reg(c, AT, R(AT) + R(S5));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16e));
    load_word(c, T8, R(SP) + 0xd8);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    store_half(c, R(SP) + 0x3e, R(V0));
    load_half(c, A2, R(T9) + 0x8);
    load_word(c, V0, R(S6) + 0x14);
    set_reg(c, S1, R(SP) + 0x38);
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x18, R(T8));
    store_word(c, R(SP) + 0x10, R(V0));
    load_word(c, A3, R(FP) + 0x10);
    R(A1) = R(S0);
    guest_call(c, 0x8002b9c0, 0x8002c194);
    load_word(c, T9, R(SP) + 0xe0);
    load_word(c, T8, R(SP) + 0xe8);
    load_word(c, A0, R(SP) + 0xc8);
    load_word(c, V0, R(S6) + 0x14);
    load_half(c, A1, R(T9) + 0x8);
    store_word(c, R(SP) + 0x14, R(T8));
    store_word(c, R(SP) + 0x18, R(S1));
    store_word(c, R(SP) + 0x10, R(V0));
    load_word(c, A3, R(FP) + 0x10);
    R(A2) = R(S0);
    guest_call(c, 0x8002b9c0, 0x8002c1c0);
    load_word(c, T9, R(SP) + 0xb8);
    guest_nop(c);
    load_word(c, V0, R(T9) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002C22C;
    set_address(c, T8, 0x8009a944);
    load_word(c, V1, R(S6));
    load_word(c, T9, R(SP) + 0xa8);
    load_word(c, A0, R(SP) + 0x120);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V1, R(T8) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(T9) + R(V0));
    load_word(c, V0, R(V0));
    load_word(c, T8, R(SP) + 0x60);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V0, R(S6) + 0x4);
    store_word(c, R(SP) + 0x28, R(T8));
    store_word(c, R(SP) + 0x2c, 0);
    store_word(c, R(SP) + 0x30, R(S4));
    store_word(c, R(SP) + 0x34, R(S1));
    MEM_W32(R(SP) + 0x24, R(V0));
    guest_call(c, 0x8002bd68, 0x8002c22c);
L_8002C22C:;
    load_word(c, T9, R(SP) + 0x60);
    load_word(c, T8, R(SP) + 0x68);
    set_reg(c, V0, R(T9) - 0x1);
    set_reg(c, V0, R(V0) & 0x3);
    set_reg(c, A0, R(V0) << 2);
    set_reg(c, V0, R(A0) + R(T8));
    load_word(c, V0, R(V0) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002C728;
    set_address(c, T9, 0x8009a944);
    load_word(c, V1, R(S6));
    load_word(c, T8, R(SP) + 0x98);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V1, R(T9) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(A0) + R(V0));
    load_word(c, V0, R(V0));
    load_word(c, A0, R(SP) + 0x120);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V1, R(S6) + 0x4);
    set_reg(c, V0, 0x1);
    MEM_W32(R(SP) + 0x28, R(T8));
    guest_branch(c, true);
    goto L_8002C71C;
L_8002C298:;
    MEM_W32(R(SP) + 0x128, R(T5));
    guest_call(c, 0x8002b5fc, 0x8002c2a0);
    set_reg(c, T2, R(S1) << 1);
    set_reg(c, A0, R(T2) + R(S7));
    load_byte(c, V1, R(A0));
    load_word(c, T5, R(SP) + 0x128);
    guest_nop(c);
    nc_mult(c, R(V1), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T8, R(SP) + 0x78);
    set_reg(c, A1, 0x40);
    set_reg(c, T8, R(T8) << 1);
    set_reg(c, T0, R(T8) + R(S7));
    store_word(c, R(SP) + 0xf0, R(T8));
    set_reg(c, S2, c->lo);
    load_byte(c, T1, R(T0));
    set_reg(c, A2, R(A1) - R(T5));
    nc_mult(c, R(T1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S0, c->lo);
    load_byte(c, V1, R(A0) + 0x1);
    guest_nop(c);
    nc_mult(c, R(V1), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T8, R(SP) + 0x88);
    guest_nop(c);
    set_reg(c, A3, R(T8) << 3);
    set_reg(c, S5, c->lo);
    set_reg(c, AT, guest_hi(0x800cc168));
    set_reg(c, AT, R(AT) + R(A3));
    load_signed_half(c, V1, R(AT) + lo(0x800cc168));
    guest_nop(c);
    nc_mult(c, R(V1), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T8, R(SP) + 0x90);
    guest_nop(c);
    set_reg(c, S1, R(T8) << 3);
    set_reg(c, T4, c->lo);
    set_reg(c, AT, guest_hi(0x800cc168));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V1, R(AT) + lo(0x800cc168));
    guest_nop(c);
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    load_byte(c, T3, R(T0) + 0x1);
    guest_nop(c);
    nc_mult(c, R(T3), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S3, R(S3) << 1);
    set_reg(c, A0, R(S3) + R(S7));
    store_word(c, R(SP) + 0xf8, R(S3));
    load_byte(c, T0, R(A0));
    set_reg(c, V1, R(T4) + R(V1));
    load_byte(c, T4, R(A0) + 0x1);
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    store_half(c, R(SP) + 0x38, R(V1));
    set_reg(c, T7, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16a));
    set_reg(c, AT, R(AT) + R(A3));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16a));
    guest_nop(c);
    nc_mult(c, R(V1), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16a));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16a));
    guest_nop(c);
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) & 0x3f);
    guest_nop(c);
    nc_mult(c, R(T1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(A0) + R(V1));
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    store_half(c, R(SP) + 0x3a, R(V1));
    set_reg(c, T6, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16c));
    set_reg(c, AT, R(AT) + R(A3));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16c));
    guest_nop(c);
    nc_mult(c, R(V1), R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16c));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16c));
    guest_nop(c);
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, A1, R(A1) - R(V0));
    guest_nop(c);
    nc_mult(c, R(T0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(A0) + R(V1));
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    store_half(c, R(SP) + 0x3c, R(V1));
    set_reg(c, AT, guest_hi(0x800cc16e));
    set_reg(c, AT, R(AT) + R(A3));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16e));
    set_reg(c, AT, guest_hi(0x800cc16e));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, A0, R(AT) + lo(0x800cc16e));
    guest_nop(c);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    store_half(c, R(SP) + 0x3e, R(V1));
    set_reg(c, T1, c->lo);
    set_reg(c, AT, guest_hi(0x800cc168));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V1, R(AT) + lo(0x800cc168));
    guest_nop(c);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S4, R(S4) << 3);
    store_word(c, R(SP) + 0x100, R(S4));
    set_reg(c, A0, c->lo);
    set_reg(c, AT, guest_hi(0x800cc168));
    set_reg(c, AT, R(AT) + R(S4));
    load_signed_half(c, V1, R(AT) + lo(0x800cc168));
    guest_nop(c);
    nc_mult(c, R(V1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T3), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(A0) + R(V1));
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    store_half(c, R(SP) + 0x40, R(V1));
    set_reg(c, T0, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16a));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16a));
    guest_nop(c);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T8, R(SP) + 0x100);
    set_reg(c, A0, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16a));
    set_reg(c, AT, R(AT) + R(T8));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16a));
    guest_nop(c);
    nc_mult(c, R(V1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T4), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(A0) + R(V1));
    set_reg(c, V1, (u32)((s32)R(V1) >> 6));
    store_half(c, R(SP) + 0x42, R(V1));
    set_reg(c, A2, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16c));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16c));
    guest_nop(c);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    set_reg(c, AT, guest_hi(0x800cc16c));
    set_reg(c, AT, R(AT) + R(T8));
    load_signed_half(c, V0, R(AT) + lo(0x800cc16c));
    set_reg(c, T2, R(T2) + R(FP));
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(S2) + R(S0));
    set_reg(c, V1, (u32)((s32)R(V0) >> 6));
    set_reg(c, V0, R(S5) + R(T7));
    set_reg(c, S0, (u32)((s32)R(V0) >> 6));
    set_reg(c, V0, R(T6) + R(T1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 6));
    store_word(c, R(SP) + 0x58, R(V0));
    set_reg(c, V0, R(T0) + R(A2));
    set_reg(c, S2, (u32)((s32)R(V0) >> 6));
    set_reg(c, S0, R(S0) << 8);
    set_reg(c, S0, R(S0) + R(V1));
    set_reg(c, S5, R(SP) + 0x38);
    set_reg(c, T3, c->lo);
    set_reg(c, V0, R(A0) + R(T3));
    set_reg(c, V0, (u32)((s32)R(V0) >> 6));
    store_half(c, R(SP) + 0x44, R(V0));
    set_reg(c, AT, guest_hi(0x800cc16e));
    set_reg(c, AT, R(AT) + R(S1));
    load_signed_half(c, V0, R(AT) + lo(0x800cc16e));
    set_reg(c, AT, guest_hi(0x800cc16e));
    set_reg(c, AT, R(AT) + R(T8));
    load_signed_half(c, V1, R(AT) + lo(0x800cc16e));
    load_word(c, T8, R(SP) + 0x70);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, T8, R(T8) << 1);
    store_word(c, R(SP) + 0x108, R(T8));
    set_reg(c, T9, R(T8) + R(FP));
    store_half(c, R(SP) + 0x3e, R(V0));
    store_word(c, R(SP) + 0x110, R(T9));
    load_half(c, A0, R(T9) + 0x8);
    set_address(c, T9, 0x800cc168);
    set_reg(c, A3, R(A3) + R(T9));
    load_word(c, T8, R(SP) + 0x80);
    load_half(c, A1, R(T2) + 0x8);
    set_reg(c, S3, R(T8) << 3);
    set_reg(c, S3, R(S3) + R(T9));
    store_word(c, R(SP) + 0x10, R(S3));
    store_word(c, R(SP) + 0x14, R(A3));
    store_word(c, R(SP) + 0x18, R(S5));
    load_word(c, A3, R(FP) + 0x10);
    R(A2) = R(S0);
    guest_call(c, 0x8002b9c0, 0x8002c5a8);
    load_word(c, T8, R(SP) + 0xf0);
    load_word(c, T9, R(SP) + 0x110);
    set_reg(c, T8, R(T8) + R(FP));
    store_word(c, R(SP) + 0x118, R(T8));
    load_half(c, A2, R(T8) + 0x8);
    set_address(c, T8, 0x800cc168);
    load_half(c, A0, R(T9) + 0x8);
    set_reg(c, S1, R(S1) + R(T8));
    store_word(c, R(SP) + 0x10, R(S3));
    store_word(c, R(SP) + 0x14, R(S5));
    store_word(c, R(SP) + 0x18, R(S1));
    load_word(c, A3, R(FP) + 0x10);
    R(A1) = R(S0);
    guest_call(c, 0x8002b9c0, 0x8002c5e4);
    set_reg(c, S0, R(S2) << 8);
    load_word(c, T9, R(SP) + 0x58);
    load_word(c, T8, R(SP) + 0x110);
    set_reg(c, S0, R(S0) + R(T9));
    load_word(c, T9, R(SP) + 0x118);
    load_half(c, A0, R(T8) + 0x8);
    load_half(c, A1, R(T9) + 0x8);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(SP) + 0x40);
    store_word(c, R(SP) + 0x10, R(S3));
    store_word(c, R(SP) + 0x18, R(S1));
    load_word(c, A3, R(FP) + 0x10);
    R(A2) = R(S0);
    guest_call(c, 0x8002b9c0, 0x8002c61c);
    load_word(c, T8, R(SP) + 0xf8);
    load_word(c, T9, R(SP) + 0x110);
    set_reg(c, V0, R(T8) + R(FP));
    load_half(c, A0, R(T9) + 0x8);
    load_half(c, A2, R(V0) + 0x8);
    load_word(c, T8, R(SP) + 0x100);
    set_address(c, T9, 0x800cc168);
    store_word(c, R(SP) + 0x10, R(S3));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, T9, R(T8) + R(T9));
    store_word(c, R(SP) + 0x18, R(T9));
    load_word(c, A3, R(FP) + 0x10);
    R(A1) = R(S0);
    guest_call(c, 0x8002b9c0, 0x8002c658);
    load_word(c, T8, R(SP) + 0xb0);
    guest_nop(c);
    load_word(c, V0, R(T8) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002C6C0;
    set_address(c, T9, 0x8009a944);
    load_word(c, V1, R(S6));
    load_word(c, T8, R(SP) + 0xa0);
    load_word(c, A0, R(SP) + 0x120);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V1, R(T9) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(T8) + R(V0));
    load_word(c, V0, R(V0));
    load_word(c, T9, R(SP) + 0x60);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V1, R(S6) + 0x4);
    set_reg(c, V0, 0x1);
    store_word(c, R(SP) + 0x28, R(T9));
    store_word(c, R(SP) + 0x2c, R(V0));
    MEM_W32(R(SP) + 0x24, R(V1));
    guest_call(c, 0x8002bd68, 0x8002c6c0);
L_8002C6C0:;
    load_word(c, T8, R(SP) + 0xb8);
    guest_nop(c);
    load_word(c, V0, R(T8) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002C728;
    set_address(c, T9, 0x8009a944);
    load_word(c, V1, R(S6));
    load_word(c, T8, R(SP) + 0xa8);
    load_word(c, A0, R(SP) + 0x120);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V1, R(T9) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(T8) + R(V0));
    load_word(c, V0, R(V0));
    load_word(c, T9, R(SP) + 0x60);
    store_word(c, R(SP) + 0x20, R(V0));
    load_word(c, V1, R(S6) + 0x4);
    set_reg(c, V0, 0x1);
    store_word(c, R(SP) + 0x28, R(T9));
L_8002C71C:;
    store_word(c, R(SP) + 0x2c, R(V0));
    MEM_W32(R(SP) + 0x24, R(V1));
    guest_call(c, 0x8002bd68, 0x8002c728);
L_8002C728:;
    load_word(c, RA, R(SP) + 0x154);
    load_word(c, FP, R(SP) + 0x150);
    load_word(c, S7, R(SP) + 0x14c);
    load_word(c, S6, R(SP) + 0x148);
    load_word(c, S5, R(SP) + 0x144);
    load_word(c, S4, R(SP) + 0x140);
    load_word(c, S3, R(SP) + 0x13c);
    load_word(c, S2, R(SP) + 0x138);
    load_word(c, S1, R(SP) + 0x134);
    load_word(c, S0, R(SP) + 0x130);
    set_reg(c, SP, R(SP) + 0x158);
    guest_return(c);
    return true;
}

bool nc_psx2_8002D248(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x60);
    store_word(c, R(SP) + 0x48, R(S4));
    load_word_hi(c, S4, 0x8008f0a8);
    load_word_hi(c, V0, 0x800a0fe8);
    store_word(c, R(SP) + 0x50, R(S6));
    load_word_hi(c, S6, 0x8008f044);
    store_word(c, R(SP) + 0x3c, R(S1));
    set_address(c, S1, 0x8009e1d8);
    store_word(c, R(SP) + 0x4c, R(S5));
    set_reg(c, S5, R(S1) + 0xa00);
    store_word(c, R(SP) + 0x58, R(FP));
    set_reg(c, FP, R(S1) + 0x1600);
    store_word(c, R(SP) + 0x5c, R(RA));
    store_word(c, R(SP) + 0x54, R(S7));
    store_word(c, R(SP) + 0x44, R(S3));
    store_word(c, R(SP) + 0x40, R(S2));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x38, R(S0));
        if (guest_branch(c, taken))
            goto L_8002D520;
    }
    set_address(c, S0, 0x800d7668);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x8002d2b0);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8002d2b8);
    set_reg(c, S7, 0);
    set_reg(c, S2, R(S1) + 0x1628);
    set_reg(c, S0, R(S1) + 0xa16);
    set_reg(c, S3, R(S1) + 0xc);
    set_reg(c, S1, R(S4) + 0x24);
L_8002D2CC:;
    load_half(c, V0, R(S3) + 0x6);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002D4F0;
    load_signed_half(c, V0, R(S0) - 0x14);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A1) = R(S5) + 0x8;
        if (guest_branch(c, taken))
            goto L_8002D30C;
    }
    set_address(c, V1, 0x800a0fe8);
    store_half(c, R(S3) + 0x6, 0);
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    MEM_W32(R(V1), R(V0));
    guest_branch(c, true);
    goto L_8002D4F0;
L_8002D30C:;
    set_reg(c, A0, R(S5));
    load_word(c, V0, R(S2) - 0x24);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x800);
    store_word(c, R(S2) - 0x24, R(V0));
    load_word(c, V0, R(FP));
    load_half(c, V1, R(S5));
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S5), R(V1));
    load_word(c, V0, R(S2) - 0x24);
    load_half(c, V1, R(S0) - 0x14);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) - 0x14, R(V1));
    load_word(c, V0, R(S2) - 0x20);
    load_half(c, V1, R(S0) - 0x12);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) - 0x12, R(V1));
    load_word(c, V0, R(S2) - 0x14);
    set_reg(c, A2, R(S5) + 0x10);
    set_reg(c, V0, R(V0) + 0x800);
    store_word(c, R(S2) - 0x14, R(V0));
    load_word(c, V0, R(S2) - 0x18);
    load_half(c, V1, R(S0) - 0xe);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) - 0xe, R(V1));
    load_word(c, V0, R(S2) - 0x14);
    load_half(c, V1, R(S0) - 0xc);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) - 0xc, R(V1));
    load_word(c, V0, R(S2) - 0x10);
    load_half(c, V1, R(S0) - 0xa);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) - 0xa, R(V1));
    load_word(c, V0, R(S2) - 0x4);
    set_reg(c, A3, R(S4) + 0x8);
    set_reg(c, V0, R(V0) + 0x800);
    store_word(c, R(S2) - 0x4, R(V0));
    load_word(c, V0, R(S2) - 0x8);
    load_half(c, V1, R(S0) - 0x6);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) - 0x6, R(V1));
    load_word(c, V0, R(S2) - 0x4);
    load_half(c, V1, R(S0) - 0x4);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) - 0x4, R(V1));
    load_word(c, V0, R(S2));
    load_half(c, V1, R(S0) - 0x2);
    set_reg(c, V0, (u32)((s32)R(V0) >> 9));
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(S4) + 0x14);
    store_half(c, R(S0) - 0x2, R(V1));
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, R(S4) + 0x20);
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(SP) + 0x28);
    store_word(c, R(SP) + 0x18, R(V0));
    set_reg(c, V0, R(SP) + 0x2c);
    store_word(c, R(SP) + 0x1c, R(V0));
    set_reg(c, V0, R(SP) + 0x30);
    MEM_W32(R(SP) + 0x20, R(V0));
    guest_call(c, 0x8007a610, 0x8002d420);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x300;
        if (guest_branch(c, taken))
            goto L_8002D4F0;
    }
    {
        const bool taken = R(S6) == R(V0);
        R(A1) = R(S4);
        if (guest_branch(c, taken))
            goto L_8002D4F0;
    }
    load_word(c, V0, R(SP) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x7ff);
    store_word(c, R(SP) + 0x2c, R(V0));
    load_byte(c, V0, R(S0) - 0x10);
    guest_nop(c);
    store_byte(c, R(S1) - 0x1f, R(V0));
    store_byte(c, R(S1) - 0x1e, R(V0));
    store_byte(c, R(S1) - 0x20, R(V0));
    load_byte(c, V0, R(S0) - 0x8);
    guest_nop(c);
    store_byte(c, R(S1) - 0x13, R(V0));
    store_byte(c, R(S1) - 0x12, R(V0));
    store_byte(c, R(S1) - 0x14, R(V0));
    load_byte(c, V0, R(S0));
    guest_nop(c);
    store_byte(c, R(S1) - 0x7, R(V0));
    store_byte(c, R(S1) - 0x6, R(V0));
    store_byte(c, R(S1) - 0x8, R(V0));
    load_half(c, V0, R(S3) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) >> 12);
    store_half(c, R(S1) - 0xa, R(V0));
    load_half(c, V0, R(S3) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x3ff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x800cfb74));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) + lo(0x800cfb74));
    guest_nop(c);
    store_half(c, R(S1) - 0x16, R(V0));
    load_half(c, V0, R(S3) - 0x4);
    guest_nop(c);
    store_half(c, R(S1) - 0x18, R(V0));
    load_half(c, V0, R(S3) - 0x2);
    set_reg(c, S4, R(S4) + 0x28);
    store_half(c, R(S1) - 0xc, R(V0));
    load_half(c, V0, R(S3));
    set_reg(c, S6, R(S6) + 0x1);
    store_half(c, R(S1), R(V0));
    set_reg(c, S1, R(S1) + 0x28);
    load_word(c, A0, R(SP) + 0x2c);
    load_word_hi(c, V0, 0x8008f05c);
    set_reg(c, A0, R(A0) << 2);
    R(A0) = R(V0) + R(A0);
    guest_call(c, 0x800752e0, 0x8002d4f0);
L_8002D4F0:;
    set_reg(c, S7, R(S7) + 0x1);
    set_reg(c, S3, R(S3) + 0x14);
    set_reg(c, S0, R(S0) + 0x18);
    set_reg(c, S5, R(S5) + 0x18);
    set_reg(c, S2, R(S2) + 0x30);
    set_reg(c, V0, (s32)R(S7) < 128);
    {
        const bool taken = R(V0) != 0;
        R(FP) = R(FP) + 0x30;
        if (guest_branch(c, taken))
            goto L_8002D2CC;
    }
    store_word_at(c, 0x8008f044, R(S6));
    store_word_at(c, 0x8008f0a8, R(S4));
L_8002D520:;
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

bool nc_psx2_8002D580(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x3c, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x44, R(RA));
    store_word(c, R(SP) + 0x40, R(S2));
    store_word(c, R(SP) + 0x38, R(S0));
    load_word(c, V0, R(S1));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(S2) = R(A1);
        if (guest_branch(c, taken))
            goto L_8002E4C4;
    }
    set_reg(c, V0, 0x3e8);
    store_half_at(c, 0x800a0fda, R(V0));
    load_word(c, A0, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x400);
    if (guest_branch(c, R(V0) != 0))
        goto L_8002DD00;
    if (guest_branch(c, R(A2) == 0))
        goto L_8002D68C;
    load_word_hi(c, S0, 0x800ce9c4);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_8002D68C;
    load_word(c, V1, R(S0) + 0x284);
    load_word(c, V0, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    {
        const bool taken = R(V0) == 0;
        R(A1) = (u32)((s32)R(V1) >> 8);
        if (guest_branch(c, taken))
            goto L_8002D610;
    }
    load_signed_half(c, V0, R(S1) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8002E4C8;
    }
L_8002D610:;
    load_word(c, V0, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002D638;
    load_signed_half(c, V0, R(S1) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8002E4C8;
    }
L_8002D638:;
    load_word(c, V1, R(S0) + 0x27c);
    load_word(c, V0, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(A1) = (u32)((s32)R(V1) >> 8);
        if (guest_branch(c, taken))
            goto L_8002D664;
    }
    load_signed_half(c, V0, R(S1) + 0x18);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8002E4C8;
    }
L_8002D664:;
    load_word(c, V0, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002D68C;
    load_signed_half(c, V0, R(S1) + 0x18);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8002E4C8;
    }
L_8002D68C:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    store_half(c, R(V0) + 0x32, 0);
    load_word(c, V0, R(S1));
    guest_nop(c);
    store_byte(c, R(V0) + 0x37, 0);
    load_word(c, V0, R(S1));
    guest_nop(c);
    store_byte(c, R(V0) + 0x37, 0);
    load_word(c, V1, R(S1));
    set_reg(c, V0, 0x1e);
    store_byte(c, R(V1) + 0x3c, R(V0));
    load_word(c, V0, R(S1) + 0x2c);
    load_half(c, V1, R(S1) + 0x38);
    set_reg(c, V0, R(V0) | 0x400);
    {
        const bool taken = R(V1) == 0;
        MEM_W32(R(S1) + 0x2c, R(V0));
        if (guest_branch(c, taken))
            goto L_8002D6F8;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x00800000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8002D6F8;
    load_half(c, A0, R(S1) + 0x3a);
    R(A1) = 0x1;
    guest_call(c, 0x80053b74, 0x8002d6f8);
L_8002D6F8:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_byte(c, A0, R(V0) + 0x3a);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8002D7A0;
    load_byte(c, V1, R(V0) + 0x38);
    set_reg(c, V0, 0x7);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x4d;
        if (guest_branch(c, taken))
            goto L_8002D79C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x63;
        if (guest_branch(c, taken))
            goto L_8002D79C;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) < 0x14u;
        if (guest_branch(c, taken))
            goto L_8002D79C;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) < 0xau;
        if (guest_branch(c, taken))
            goto L_8002D758;
    }
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, AT, guest_hi(0x800d7c9c));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A1, R(AT) + lo(0x800d7c9c));
    R(A0) = R(S1);
    guest_call(c, 0x8006c02c, 0x8002d750);
    guest_branch(c, true);
    goto L_8002D79C;
L_8002D758:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_8002D77C;
    }
    set_reg(c, AT, guest_hi(0x800d7cb0));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + lo(0x800d7cb0));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_branch(c, true);
    goto L_8002D794;
L_8002D77C:;
    set_reg(c, AT, guest_hi(0x800d7cc2));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + lo(0x800d7cc2));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x1);
    set_reg(c, A3, R(S1));
L_8002D794:;
    guest_call(c, 0x8006c2e4, 0x8002d79c);
L_8002D79C:;
    load_word(c, V0, R(S1));
L_8002D7A0:;
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x3d);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 2;
        if (guest_branch(c, taken))
            goto L_8002D7F8;
    }
    set_reg(c, AT, guest_hi(0x800cea9c));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) + lo(0x800cea9c));
    guest_nop(c);
    {
        const bool taken = R(S0) == 0;
        R(V1) = 0x12080000;
        if (guest_branch(c, taken))
            goto L_8002D7F8;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8002D7F8;
    R(A0) = R(S0);
    guest_call(c, 0x80045a8c, 0x8002d7e8);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8002D7F8;
    }
    R(A1) = 0x1;
    guest_call(c, 0x80053c10, 0x8002d7f8);
L_8002D7F8:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002D8B0;
    load_word(c, A3, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(A3) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8002D838;
    }
    set_reg(c, A1, guest_hi(0x800d7c38));
    load_signed_half(c, A1, 0x800d7c38);
    set_reg(c, A2, 0);
    R(A3) = R(A3) & 0x4000;
    guest_call(c, 0x8003186c, 0x8002d838);
L_8002D838:;
    load_word(c, V0, R(S1));
    load_word(c, A0, R(S1) + 0x4);
    load_word(c, V0, R(V0));
    load_word(c, V1, R(S1));
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_word(c, R(S1) + 0x4, R(V0));
    load_word(c, V0, R(V1));
    guest_nop(c);
    store_word(c, R(V0) + 0x4, R(A0));
    load_word(c, V0, R(S1));
    set_reg(c, S0, 0x40000000);
    load_word(c, V0, R(V0));
    load_word(c, A0, R(S1));
    load_word(c, V1, R(V0) + 0x2c);
    load_word(c, V0, R(S1) + 0x2c);
    set_reg(c, V1, R(V1) & R(S0));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x2c, R(V0));
    load_word(c, A1, R(A0));
    set_reg(c, A0, R(S1) + 0x44);
    R(A1) = R(A1) + 0x44;
    guest_call(c, 0x80072abc, 0x8002d894);
    load_word(c, V0, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8002D8B0;
    R(A0) = R(S1);
    guest_call(c, 0x80061644, 0x8002d8b0);
L_8002D8B0:;
    load_word(c, V0, R(S1) + 0x2c);
    set_reg(c, V1, 0x00020000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_8002DA04;
    }
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_signed_half(c, V0, R(V0) + 0x44);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, guest_hi(0x800cf184));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) + lo(0x800cf184));
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_8002DA20;
    if (guest_branch(c, R(S0) == R(S1)))
        goto L_8002DA20;
    load_word(c, V1, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DA20;
    load_word(c, V0, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x100);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x800;
        if (guest_branch(c, taken))
            goto L_8002D9EC;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8002D95C;
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002D95C;
    load_word(c, V0, R(V0) + 0x4);
    load_word(c, A0, R(S0) + 0x4);
    load_word(c, V1, R(S0));
    store_word(c, R(S0) + 0x4, R(V0));
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x4, R(A0));
L_8002D95C:;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    {
        const bool taken = R(V0) == 0;
        R(V1) = (u32)-1025;
        if (guest_branch(c, taken))
            goto L_8002D9A8;
    }
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002D9A8;
    load_word(c, V0, R(V0) + 0x4);
    load_word(c, A0, R(S0) + 0x4);
    load_word(c, V1, R(S0));
    store_word(c, R(S0) + 0x4, R(V0));
    load_word(c, V0, R(V1));
    guest_nop(c);
    store_word(c, R(V0) + 0x4, R(A0));
    set_reg(c, V1, (u32)-1025);
L_8002D9A8:;
    load_word(c, V0, R(S0) + 0x2c);
    set_reg(c, A0, (u32)-2049);
    set_reg(c, V0, R(V0) & R(V1));
    load_word(c, V1, R(S0) + 0x30);
    set_reg(c, V0, R(V0) & R(A0));
    set_reg(c, V1, R(V1) & 0xf0);
    {
        const bool taken = R(V1) == 0;
        MEM_W32(R(S0) + 0x2c, R(V0));
        if (guest_branch(c, taken))
            goto L_8002D9D8;
    }
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8002d9d8);
L_8002D9D8:;
    load_half(c, V0, R(S0) + 0x56);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    MEM_W16(R(S0) + 0x56, (u16)R(V0));
    guest_branch(c, true);
    goto L_8002DA20;
L_8002D9EC:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8002d9fc);
    guest_branch(c, true);
    goto L_8002DA20;
L_8002DA04:;
    load_word(c, V1, R(S1));
    guest_nop(c);
    store_byte(c, R(V1) + 0x3c, R(V0));
    load_half(c, V0, R(S1) + 0x56);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S1) + 0x56, R(V0));
L_8002DA20:;
    load_word(c, V0, R(S1) + 0x2c);
    set_reg(c, V1, 0x00080000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DA74;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_signed_half(c, A0, R(V0) + 0x40);
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) != 0))
        goto L_8002DA74;
    R(A1) = 0x1;
    guest_call(c, 0x8002b658, 0x8002da74);
L_8002DA74:;
    load_word(c, V0, R(S1) + 0x2c);
    set_reg(c, V1, 0x00200000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DB6C;
    load_half(c, V0, R(S1) + 0x38);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_8002DB68;
    }
    set_reg(c, T0, 0xc00);
    load_word_hi(c, A3, 0x8008f0c8);
    set_reg(c, A2, R(S1));
L_8002DAA8:;
    load_half(c, V1, R(A2) + 0x3a);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(T0);
        R(V0) = R(V1) << 3;
        if (guest_branch(c, taken))
            goto L_8002DB54;
    }
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V0) + R(A3));
    load_word(c, V1, R(A0));
    set_reg(c, V0, 0x01000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4000;
        if (guest_branch(c, taken))
            goto L_8002DAEC;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfeff0000;
        if (guest_branch(c, taken))
            goto L_8002DAEC;
    }
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(A0), R(V0));
L_8002DAEC:;
    load_half(c, V0, R(A2) + 0x3a);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(A3));
    load_word(c, A0, R(V1));
    set_reg(c, V0, 0x00800000);
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) & 0x1000;
        if (guest_branch(c, taken))
            goto L_8002DB2C;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xff7f0000;
        if (guest_branch(c, taken))
            goto L_8002DB2C;
    }
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V0, R(A0) & R(V0));
    store_word(c, R(V1), R(V0));
L_8002DB2C:;
    load_half(c, V1, R(A2) + 0x3a);
    set_reg(c, A0, 0xffbf0000);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, V1, R(V0));
    set_reg(c, A0, R(A0) | 0xf3ff);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(V0), R(V1));
L_8002DB54:;
    load_half(c, V0, R(S1) + 0x38);
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A2) = R(A2) + 0x2;
        if (guest_branch(c, taken))
            goto L_8002DAA8;
    }
L_8002DB68:;
    store_half(c, R(S1) + 0x38, 0);
L_8002DB6C:;
    load_word(c, V1, R(S1) + 0x2c);
    set_reg(c, V0, 0x02000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) | 0x2;
        if (guest_branch(c, taken))
            goto L_8002DB84;
    }
    store_word(c, R(S1) + 0x2c, R(V0));
L_8002DB84:;
    set_reg(c, V1, 0xffdf0000);
    set_reg(c, V1, R(V1) | 0xffff);
    load_word(c, V0, R(S1) + 0x30);
    set_reg(c, A0, 0x00400000);
    set_reg(c, V1, R(V0) & R(V1));
    set_reg(c, V0, R(V1) & R(A0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S1) + 0x30, R(V1));
        if (guest_branch(c, taken))
            goto L_8002DBB0;
    }
    set_reg(c, V0, 0x00200000);
    set_reg(c, V0, R(V1) | R(V0));
    store_word(c, R(S1) + 0x30, R(V0));
L_8002DBB0:;
    load_word(c, V1, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (u32)-5;
        if (guest_branch(c, taken))
            goto L_8002DC00;
    }
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(S2) == 0;
        MEM_W32(R(S1) + 0x2c, R(V0));
        if (guest_branch(c, taken))
            goto L_8002DC00;
    }
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8002DC00;
    }
    set_reg(c, A2, 0x1);
    load_word(c, A3, R(S1) + 0x30);
    set_reg(c, A1, guest_hi(0x800d7c38));
    load_signed_half(c, A1, 0x800d7c38);
    R(A3) = R(A3) & 0x4000;
    guest_call(c, 0x8003186c, 0x8002dc00);
L_8002DC00:;
    load_word(c, V0, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x80);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DC1C;
    R(A0) = R(S1);
    guest_call(c, 0x8002e65c, 0x8002dc1c);
L_8002DC1C:;
    load_word(c, V0, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DC58;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_byte(c, V1, R(V0) + 0x38);
    set_reg(c, V0, 0x3);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8002DC58;
    load_word_hi(c, A1, 0x8008ef10);
    R(A0) = R(S1);
    guest_call(c, 0x8002aa98, 0x8002dc58);
L_8002DC58:;
    load_word(c, V0, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DCF4;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_byte(c, V1, R(V0) + 0x36);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_8002DCF4;
    set_address(c, A2, 0x800d779c);
    load_half(c, A0, R(A2));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x10);
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(V1) - 0x1;
        if (guest_branch(c, taken))
            goto L_8002DCF4;
    }
    set_reg(c, V0, R(A0) | 0x10);
    store_half_at(c, 0x800d779e, R(A1));
    store_half(c, R(A2), R(V0));
    set_reg(c, V0, R(A1) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, guest_hi(0x800d00d0));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, V1, R(AT) + lo(0x800d00d0));
    store_word_at(c, 0x800d77a0, R(V1));
    load_word_hi(c, V1, 0x8008ef10);
    set_reg(c, AT, guest_hi(0x800d00d2));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, V0, R(AT) + lo(0x800d00d2));
    store_word_at(c, 0x800d77a8, R(V1));
    store_word_at(c, 0x800d77a4, R(V0));
L_8002DCF4:;
    load_word(c, V0, R(S1) + 0x30);
    R(V1) = 0x00010000;
    guest_branch(c, true);
    goto L_8002E2EC;
L_8002DD00:;
    load_word(c, V1, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8002E4C8;
    }
    set_reg(c, V0, R(A0) & 0x800);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) & 0x2;
        if (guest_branch(c, taken))
            goto L_8002E394;
    }
    load_word(c, V0, R(S1));
    guest_nop(c);
    store_half(c, R(V0) + 0x32, 0);
    load_word(c, V0, R(S1));
    guest_nop(c);
    store_byte(c, R(V0) + 0x37, 0);
    load_word(c, V1, R(S1));
    set_reg(c, V0, 0x1e);
    store_byte(c, R(V1) + 0x3c, R(V0));
    load_word(c, V0, R(S1) + 0x2c);
    load_half(c, V1, R(S1) + 0x38);
    set_reg(c, V0, R(V0) | 0x800);
    {
        const bool taken = R(V1) == 0;
        MEM_W32(R(S1) + 0x2c, R(V0));
        if (guest_branch(c, taken))
            goto L_8002DD64;
    }
    load_half(c, A0, R(S1) + 0x3a);
    R(A1) = 0x1;
    guest_call(c, 0x80053b74, 0x8002dd64);
L_8002DD64:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_byte(c, A0, R(V0) + 0x3b);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_8002DE0C;
    load_byte(c, V1, R(V0) + 0x39);
    set_reg(c, V0, 0x7);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x4d;
        if (guest_branch(c, taken))
            goto L_8002DE08;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x63;
        if (guest_branch(c, taken))
            goto L_8002DE08;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) < 0x14u;
        if (guest_branch(c, taken))
            goto L_8002DE08;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) < 0xau;
        if (guest_branch(c, taken))
            goto L_8002DDC4;
    }
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, AT, guest_hi(0x800d7c9c));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A1, R(AT) + lo(0x800d7c9c));
    R(A0) = R(S1);
    guest_call(c, 0x8006c02c, 0x8002ddbc);
    guest_branch(c, true);
    goto L_8002DE08;
L_8002DDC4:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0) << 1;
        if (guest_branch(c, taken))
            goto L_8002DDE8;
    }
    set_reg(c, AT, guest_hi(0x800d7cb0));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + lo(0x800d7cb0));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_branch(c, true);
    goto L_8002DE00;
L_8002DDE8:;
    set_reg(c, AT, guest_hi(0x800d7cc2));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + lo(0x800d7cc2));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x1);
    set_reg(c, A3, R(S1));
L_8002DE00:;
    guest_call(c, 0x8006c2e4, 0x8002de08);
L_8002DE08:;
    load_word(c, V0, R(S1));
L_8002DE0C:;
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x3e);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 2;
        if (guest_branch(c, taken))
            goto L_8002DE64;
    }
    set_reg(c, AT, guest_hi(0x800cea9c));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) + lo(0x800cea9c));
    guest_nop(c);
    {
        const bool taken = R(S0) == 0;
        R(V1) = 0x12080000;
        if (guest_branch(c, taken))
            goto L_8002DE64;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8002DE64;
    R(A0) = R(S0);
    guest_call(c, 0x80045a8c, 0x8002de54);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8002DE64;
    }
    R(A1) = 0x1;
    guest_call(c, 0x80053c10, 0x8002de64);
L_8002DE64:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DF1C;
    load_word(c, A3, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(A3) & 0x8);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8002DEA4;
    }
    set_reg(c, A1, guest_hi(0x800d7c38));
    load_signed_half(c, A1, 0x800d7c38);
    set_reg(c, A2, 0);
    R(A3) = R(A3) & 0x8000;
    guest_call(c, 0x8003186c, 0x8002dea4);
L_8002DEA4:;
    load_word(c, V0, R(S1));
    load_word(c, A0, R(S1) + 0x4);
    load_word(c, V0, R(V0) + 0x4);
    load_word(c, V1, R(S1));
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_word(c, R(S1) + 0x4, R(V0));
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x4, R(A0));
    load_word(c, V0, R(S1));
    set_reg(c, S0, 0x40000000);
    load_word(c, V0, R(V0) + 0x4);
    load_word(c, A0, R(S1));
    load_word(c, V1, R(V0) + 0x2c);
    load_word(c, V0, R(S1) + 0x2c);
    set_reg(c, V1, R(V1) & R(S0));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x2c, R(V0));
    load_word(c, A1, R(A0) + 0x4);
    set_reg(c, A0, R(S1) + 0x44);
    R(A1) = R(A1) + 0x44;
    guest_call(c, 0x80072abc, 0x8002df00);
    load_word(c, V0, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DF1C;
    R(A0) = R(S1);
    guest_call(c, 0x80061644, 0x8002df1c);
L_8002DF1C:;
    load_word(c, V0, R(S1) + 0x2c);
    set_reg(c, V1, 0x00040000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_8002E070;
    }
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_signed_half(c, V0, R(V0) + 0x46);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, guest_hi(0x800cf184));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, S0, R(AT) + lo(0x800cf184));
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_8002E08C;
    if (guest_branch(c, R(S0) == R(S1)))
        goto L_8002E08C;
    load_word(c, V1, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E08C;
    load_word(c, V0, R(S1) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x200);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x800;
        if (guest_branch(c, taken))
            goto L_8002E058;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DFC8;
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002DFC8;
    load_word(c, V0, R(V0) + 0x4);
    load_word(c, A0, R(S0) + 0x4);
    load_word(c, V1, R(S0));
    store_word(c, R(S0) + 0x4, R(V0));
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x4, R(A0));
L_8002DFC8:;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    {
        const bool taken = R(V0) == 0;
        R(V1) = (u32)-2049;
        if (guest_branch(c, taken))
            goto L_8002E014;
    }
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E014;
    load_word(c, V0, R(V0) + 0x4);
    load_word(c, A0, R(S0) + 0x4);
    load_word(c, V1, R(S0));
    store_word(c, R(S0) + 0x4, R(V0));
    load_word(c, V0, R(V1));
    guest_nop(c);
    store_word(c, R(V0) + 0x4, R(A0));
    set_reg(c, V1, (u32)-2049);
L_8002E014:;
    load_word(c, V0, R(S0) + 0x2c);
    set_reg(c, A0, (u32)-1025);
    set_reg(c, V0, R(V0) & R(V1));
    load_word(c, V1, R(S0) + 0x30);
    set_reg(c, V0, R(V0) & R(A0));
    set_reg(c, V1, R(V1) & 0xf0);
    {
        const bool taken = R(V1) == 0;
        MEM_W32(R(S0) + 0x2c, R(V0));
        if (guest_branch(c, taken))
            goto L_8002E044;
    }
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8002e044);
L_8002E044:;
    load_half(c, V0, R(S0) + 0x56);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    MEM_W16(R(S0) + 0x56, (u16)R(V0));
    guest_branch(c, true);
    goto L_8002E08C;
L_8002E058:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8002e068);
    guest_branch(c, true);
    goto L_8002E08C;
L_8002E070:;
    load_word(c, V1, R(S1));
    guest_nop(c);
    store_byte(c, R(V1) + 0x3c, R(V0));
    load_half(c, V0, R(S1) + 0x56);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S1) + 0x56, R(V0));
L_8002E08C:;
    load_word(c, V0, R(S1) + 0x2c);
    set_reg(c, V1, 0x00100000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E0E0;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_signed_half(c, A0, R(V0) + 0x42);
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) != 0))
        goto L_8002E0E0;
    R(A1) = 0x1;
    guest_call(c, 0x8002b658, 0x8002e0e0);
L_8002E0E0:;
    load_word(c, V0, R(S1) + 0x2c);
    set_reg(c, V1, 0x00800000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E1D8;
    load_half(c, V0, R(S1) + 0x38);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_8002E1D4;
    }
    set_reg(c, T0, 0xc00);
    load_word_hi(c, A3, 0x8008f0c8);
    set_reg(c, A2, R(S1));
L_8002E114:;
    load_half(c, V1, R(A2) + 0x3a);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(T0);
        R(V0) = R(V1) << 3;
        if (guest_branch(c, taken))
            goto L_8002E1C0;
    }
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V0) + R(A3));
    load_word(c, V1, R(A0));
    set_reg(c, V0, 0x01000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4000;
        if (guest_branch(c, taken))
            goto L_8002E158;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xfeff0000;
        if (guest_branch(c, taken))
            goto L_8002E158;
    }
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(A0), R(V0));
L_8002E158:;
    load_half(c, V0, R(A2) + 0x3a);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(A3));
    load_word(c, A0, R(V1));
    set_reg(c, V0, 0x00800000);
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) & 0x1000;
        if (guest_branch(c, taken))
            goto L_8002E198;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xff7f0000;
        if (guest_branch(c, taken))
            goto L_8002E198;
    }
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V0, R(A0) & R(V0));
    store_word(c, R(V1), R(V0));
L_8002E198:;
    load_half(c, V1, R(A2) + 0x3a);
    set_reg(c, A0, 0xffbf0000);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, V1, R(V0));
    set_reg(c, A0, R(A0) | 0xf3ff);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(V0), R(V1));
L_8002E1C0:;
    load_half(c, V0, R(S1) + 0x38);
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A2) = R(A2) + 0x2;
        if (guest_branch(c, taken))
            goto L_8002E114;
    }
L_8002E1D4:;
    store_half(c, R(S1) + 0x38, 0);
L_8002E1D8:;
    load_word(c, V1, R(S1) + 0x2c);
    set_reg(c, V0, 0x04000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) | 0x2;
        if (guest_branch(c, taken))
            goto L_8002E1F0;
    }
    store_word(c, R(S1) + 0x2c, R(V0));
L_8002E1F0:;
    set_reg(c, V1, 0xffdf0000);
    load_word(c, V0, R(S1) + 0x30);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V1, R(V0) & R(V1));
    set_reg(c, V0, 0x00800000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S1) + 0x30, R(V1));
        if (guest_branch(c, taken))
            goto L_8002E21C;
    }
    set_reg(c, V0, 0x00200000);
    set_reg(c, V0, R(V1) | R(V0));
    store_word(c, R(S1) + 0x30, R(V0));
L_8002E21C:;
    load_word(c, V1, R(S1) + 0x2c);
    set_reg(c, V0, 0x01000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (u32)-5;
        if (guest_branch(c, taken))
            goto L_8002E26C;
    }
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(S2) == 0;
        MEM_W32(R(S1) + 0x2c, R(V0));
        if (guest_branch(c, taken))
            goto L_8002E26C;
    }
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8002E26C;
    }
    set_reg(c, A2, 0x1);
    load_word(c, A3, R(S1) + 0x30);
    set_reg(c, A1, guest_hi(0x800d7c38));
    load_signed_half(c, A1, 0x800d7c38);
    R(A3) = R(A3) & 0x8000;
    guest_call(c, 0x8003186c, 0x8002e26c);
L_8002E26C:;
    load_word(c, V0, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x100);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E288;
    R(A0) = R(S1);
    guest_call(c, 0x8002e65c, 0x8002e288);
L_8002E288:;
    load_word(c, V0, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E2E4;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_byte(c, V1, R(V0) + 0x39);
    set_reg(c, V0, 0x3);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8002E2C4;
    load_word_hi(c, A1, 0x8008ef10);
    R(A0) = R(S1);
    guest_call(c, 0x8002aa98, 0x8002e2c4);
L_8002E2C4:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    load_byte(c, V1, R(V0) + 0x39);
    set_reg(c, V0, 0x21);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8002E2E4;
    R(A0) = R(S1);
    guest_call(c, 0x8002a9c8, 0x8002e2e4);
L_8002E2E4:;
    load_word(c, V0, R(S1) + 0x30);
    set_reg(c, V1, 0x00020000);
L_8002E2EC:;
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(S0) = R(SP) + 0x18;
        if (guest_branch(c, taken))
            goto L_8002E4BC;
    }
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    load_half(c, V0, R(S1) + 0x18);
    set_reg(c, A2, 0x00800000);
    store_half(c, R(SP) + 0x18, R(V0));
    load_half(c, V0, R(S1) + 0x1a);
    set_reg(c, A2, R(A2) | 0x8080);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(SP) + 0x1a, R(V0));
    load_half(c, V0, R(S1) + 0x1c);
    set_reg(c, A3, 0);
    MEM_W16(R(SP) + 0x1c, (u16)R(V0));
    guest_call(c, 0x80058b9c, 0x8002e32c);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    set_reg(c, A2, 0x00800000);
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x8002e344);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    set_reg(c, A2, 0x00800000);
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x8002e35c);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    set_reg(c, A2, 0x00800000);
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x8002e374);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    set_reg(c, A2, 0x00800000);
    set_reg(c, A2, R(A2) | 0x8080);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x8002e38c);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8002E4C8;
L_8002E394:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8002E4C8;
    }
    set_reg(c, A0, 0x04000000);
    set_reg(c, V0, R(V1) & R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8002E4C8;
    }
    set_reg(c, V0, 0xffdf0000);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V1, R(V1) | R(A0));
    load_word(c, A0, R(S1));
    set_reg(c, V1, R(V1) & R(V0));
    store_word(c, R(S1) + 0x30, R(V1));
    load_byte(c, V0, R(A0) + 0x3f);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 1;
        if (guest_branch(c, taken))
            goto L_8002E3F0;
    }
    set_reg(c, AT, guest_hi(0x800d7cc2));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + lo(0x800d7cc2));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x1);
    R(A3) = R(S1);
    guest_call(c, 0x8006c2e4, 0x8002e3f0);
L_8002E3F0:;
    load_word(c, A3, R(S1) + 0x30);
    set_reg(c, V0, 0x02000000);
    set_reg(c, V0, R(A3) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8002E4BC;
    {
        const bool taken = R(S2) == 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_8002E448;
    }
    load_word(c, V0, R(S1) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x30);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8002E430;
    }
    set_reg(c, A1, guest_hi(0x800d7c38));
    load_signed_half(c, A1, 0x800d7c38);
    R(A2) = 0x1;
    guest_branch(c, true);
    goto L_8002E43C;
L_8002E430:;
    set_reg(c, A1, guest_hi(0x800d7c38));
    load_signed_half(c, A1, 0x800d7c38);
    set_reg(c, A2, 0);
L_8002E43C:;
    R(A3) = R(A3) & 0x8000;
    guest_call(c, 0x8003186c, 0x8002e444);
    set_reg(c, A1, 0);
L_8002E448:;
    set_reg(c, V0, (u32)-5);
    load_word(c, V1, R(S1) + 0x2c);
    load_half(c, A0, R(S1) + 0x38);
    set_reg(c, V1, R(V1) & R(V0));
    {
        const bool taken = (s32)R(A0) <= 0;
        MEM_W32(R(S1) + 0x2c, R(V1));
        if (guest_branch(c, taken))
            goto L_8002E4B8;
    }
    set_reg(c, T0, 0xc00);
    load_word_hi(c, A3, 0x8008f0c8);
    set_reg(c, A2, 0xffbf0000);
    set_reg(c, A2, R(A2) | 0xf3ff);
    set_reg(c, A0, R(S1));
L_8002E478:;
    load_half(c, V1, R(A0) + 0x3a);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(T0);
        R(V0) = R(V1) << 3;
        if (guest_branch(c, taken))
            goto L_8002E4A4;
    }
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A3));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) & R(A2));
    store_word(c, R(V0), R(V1));
L_8002E4A4:;
    load_half(c, V0, R(S1) + 0x38);
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x2;
        if (guest_branch(c, taken))
            goto L_8002E478;
    }
L_8002E4B8:;
    store_half(c, R(S1) + 0x38, 0);
L_8002E4BC:;
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_8002E4C8;
L_8002E4C4:;
    set_reg(c, V0, 0);
L_8002E4C8:;
    load_word(c, RA, R(SP) + 0x44);
    load_word(c, S2, R(SP) + 0x40);
    load_word(c, S1, R(SP) + 0x3c);
    load_word(c, S0, R(SP) + 0x38);
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}

bool nc_psx2_8002E534(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x8);
    set_reg(c, T2, 0);
    set_address(c, T1, 0x800cf184);
L_8002E544:;
    load_word(c, A3, R(T1));
    guest_nop(c);
    if (guest_branch(c, R(A3) == 0))
        goto L_8002E5BC;
    load_word(c, V0, R(A3) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E5BC;
    load_word(c, V1, R(A3) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4;
        if (guest_branch(c, taken))
            goto L_8002E5BC;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E5BC;
    load_half(c, V0, R(A3) + 0x38);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A2) = 0;
        if (guest_branch(c, taken))
            goto L_8002E5BC;
    }
    set_reg(c, T0, R(V0));
    set_reg(c, V1, R(A3));
L_8002E598:;
    load_half(c, V0, R(V1) + 0x3a);
    guest_nop(c);
    {
        const bool taken = R(V0) != R(A0);
        R(A2) = R(A2) + 0x1;
        if (guest_branch(c, taken))
            goto L_8002E5B0;
    }
    R(V0) = R(A3);
    guest_branch(c, true);
    goto L_8002E5D0;
L_8002E5B0:;
    set_reg(c, V0, (s32)R(A2) < (s32)R(T0));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x2;
        if (guest_branch(c, taken))
            goto L_8002E598;
    }
L_8002E5BC:;
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, (s32)R(T2) < 320);
    {
        const bool taken = R(V0) != 0;
        R(T1) = R(T1) + 0x4;
        if (guest_branch(c, taken))
            goto L_8002E544;
    }
    set_reg(c, V0, 0);
L_8002E5D0:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_8002E5DC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, 0);
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, A1, 0x00010000);
    store_word(c, R(SP) + 0x18, R(RA));
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x8002e534, 0x8002e600);
    set_reg(c, S0, R(V0));
    {
        const bool taken = R(S0) == 0;
        R(V0) = R(S1) << 16;
        if (guest_branch(c, taken))
            goto L_8002E640;
    }
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x8002e61c);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x1);
    set_reg(c, S0, R(V0));
    R(A2) = 0x1;
    guest_call(c, 0x8002d580, 0x8002e630);
    set_reg(c, S1, R(V0));
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x8002e63c);
    set_reg(c, V0, R(S1) << 16);
L_8002E640:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_8002E65C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x20, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x24, R(S3));
    set_reg(c, S3, 0);
    store_word(c, R(SP) + 0x3c, R(RA));
    store_word(c, R(SP) + 0x38, R(FP));
    store_word(c, R(SP) + 0x34, R(S7));
    store_word(c, R(SP) + 0x30, R(S6));
    store_word(c, R(SP) + 0x2c, R(S5));
    store_word(c, R(SP) + 0x28, R(S4));
    store_word(c, R(SP) + 0x1c, R(S1));
    store_word(c, R(SP) + 0x18, R(S0));
    load_signed_half(c, A3, R(S2) + 0x18);
    set_address(c, S1, 0x800cf184);
    store_word(c, R(SP) + 0x10, R(A3));
    load_signed_half(c, FP, R(S2) + 0x1c);
    load_half(c, V0, R(S2) + 0x34);
    load_half(c, V1, R(S2) + 0x36);
    set_reg(c, S7, R(V0) - 0x1);
    set_reg(c, S6, R(V1) - 0x1);
    set_reg(c, S5, R(V0) + 0x1);
    set_reg(c, S4, R(V1) + 0x1);
L_8002E6BC:;
    load_word(c, S0, R(S1));
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_8002E77C;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E77C;
    if (guest_branch(c, R(S0) == R(S2)))
        goto L_8002E77C;
    load_half(c, V1, R(S0) + 0x34);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(S7));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(S5) < (s32)R(V1);
        if (guest_branch(c, taken))
            goto L_8002E77C;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8002E77C;
    load_half(c, V1, R(S0) + 0x36);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(S6));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(S4) < (s32)R(V1);
        if (guest_branch(c, taken))
            goto L_8002E77C;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8002E77C;
    load_word(c, V0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E77C;
    load_signed_half(c, V0, R(S0) + 0x18);
    load_word(c, A3, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(A3) - R(V0));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V0, R(S0) + 0x1c);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(FP) - R(V0));
    guest_nop(c);
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    R(A0) = R(V1) + R(T0);
    guest_call(c, 0x800475e4, 0x8002e764);
    set_reg(c, V0, (s32)R(V0) < 257);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8002E77C;
    }
    set_reg(c, A1, 0x1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8002e77c);
L_8002E77C:;
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, (s32)R(S3) < 320);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x4;
        if (guest_branch(c, taken))
            goto L_8002E6BC;
    }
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

bool nc_psx2_8002E7C0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x90);
    set_reg(c, T1, R(A2));
    set_reg(c, V0, R(T1) << 2);
    set_reg(c, V0, R(V0) + R(T1));
    set_reg(c, V0, R(V0) << 2);
    set_address(c, V1, 0x80091d7c);
    set_reg(c, T0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x18, R(A0));
    set_reg(c, A0, R(T1) << 4);
    set_reg(c, V0, R(V1) + 0x6800);
    store_word(c, R(SP) + 0x28, R(A3));
    set_reg(c, A3, R(A0) + R(V0));
    set_reg(c, V0, R(T1) << 5);
    set_reg(c, A0, R(V1) + 0x2800);
    set_reg(c, T2, R(V0) + R(A0));
    set_reg(c, V1, guest_hi(0x800d4c38));
    load_half(c, V1, 0x800d4c38);
    set_reg(c, V0, guest_hi(0x800d4c4a));
    load_half(c, V0, 0x800d4c4a);
    load_word(c, T3, R(SP) + 0x18);
    store_word(c, R(SP) + 0x8c, R(RA));
    store_word(c, R(SP) + 0x88, R(FP));
    store_word(c, R(SP) + 0x84, R(S7));
    store_word(c, R(SP) + 0x80, R(S6));
    store_word(c, R(SP) + 0x7c, R(S5));
    store_word(c, R(SP) + 0x78, R(S4));
    store_word(c, R(SP) + 0x74, R(S3));
    store_word(c, R(SP) + 0x70, R(S2));
    store_word(c, R(SP) + 0x6c, R(S1));
    store_word(c, R(SP) + 0x68, R(S0));
    store_word(c, R(SP) + 0x20, R(A1));
    store_word(c, R(SP) + 0x30, 0);
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, R(V1) | 0x8000);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, R(V0) | 0x8020);
    store_word(c, R(SP) + 0x38, R(V1));
    store_word(c, R(SP) + 0x40, R(V0));
    load_word(c, V1, R(T3) + 0x18);
    load_byte(c, V0, R(T3) + 0x1);
    load_word(c, FP, R(T3) + 0x8);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = R(T1);
        if (guest_branch(c, taken))
            goto L_8002F16C;
    }
    set_reg(c, T3, 0x55550000);
    set_reg(c, T3, R(T3) | 0x5556);
    store_word(c, R(SP) + 0x48, R(T3));
    set_reg(c, S6, R(V1) + 0xe);
    set_reg(c, S2, R(T2) + 0x14);
    set_reg(c, S7, R(A3) + 0x8);
    set_reg(c, S5, R(T0) + 0xc);
L_8002E88C:;
    load_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002E8D4;
    set_address(c, T3, 0x8009457c);
L_8002E8A4:;
    {
        const bool taken = R(T0) == R(T3);
        R(V0) = R(T1);
        if (guest_branch(c, taken))
            goto L_8002F16C;
    }
    set_reg(c, S5, R(S5) + 0x14);
    set_reg(c, T0, R(T0) + 0x14);
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, A3, R(A3) + 0x10);
    set_reg(c, S2, R(S2) + 0x20);
    set_reg(c, T2, R(T2) + 0x20);
    load_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(T1) = R(T1) + 0x1;
        if (guest_branch(c, taken))
            goto L_8002E8A4;
    }
L_8002E8D4:;
    load_signed_half(c, V0, R(S6) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(T2), R(V0));
    load_signed_half(c, V0, R(S6) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S2) - 0x12, R(V0));
    load_signed_half(c, V0, R(S6) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S2) - 0x10, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S2) - 0xc, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S2) - 0xa, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S2) - 0x8, R(V0));
    load_signed_half(c, V0, R(S6));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S2) - 0x4, R(V0));
    load_signed_half(c, V0, R(S6));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S2) - 0x2, R(V0));
    load_signed_half(c, V0, R(S6));
    load_signed_half(c, V1, R(S2) - 0x4);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S2), R(V0));
    load_signed_half(c, A0, R(T2));
    load_signed_half(c, V0, R(S2) - 0xc);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S2) - 0x12);
    load_signed_half(c, V0, R(S2) - 0xa);
    load_signed_half(c, A1, R(S2) - 0x2);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S2) - 0x10);
    load_signed_half(c, A1, R(S2) - 0x8);
    load_signed_half(c, A2, R(S2));
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S3, R(V1) - R(A0));
    nc_mult(c, R(S3), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S4, R(V0) - R(V1));
    nc_mult(c, R(S4), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x58, R(A3));
    store_word(c, R(SP) + 0x5c, R(T0));
    store_word(c, R(SP) + 0x60, R(T1));
    store_word(c, R(SP) + 0x64, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x8002eab8);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x8002eac0);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x58);
    load_word(c, T0, R(SP) + 0x5c);
    load_word(c, T1, R(SP) + 0x60);
    load_word(c, T2, R(SP) + 0x64);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_8002EB40;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002EB0C;
    nc_break(c, 0x8002eb08, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EB0C:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002EB24;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002EB24;
    nc_break(c, 0x8002eb20, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EB24:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(A3), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_8002EC2C;
L_8002EB40:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002EB60;
    nc_break(c, 0x8002eb5c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EB60:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002EB78;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002EB78;
    nc_break(c, 0x8002eb74, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EB78:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S3), R(A0));
        if (guest_branch(c, taken))
            goto L_8002EB8C;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002EB8C:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002EBA8;
    nc_break(c, 0x8002eba4, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EBA8:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002EBC0;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002EBC0;
    nc_break(c, 0x8002ebbc, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EBC0:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(A3), R(V0));
        if (guest_branch(c, taken))
            goto L_8002EBD8;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_8002EBD8:;
    nc_mult(c, R(S4), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002EBF8;
    nc_break(c, 0x8002ebf4, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EBF8:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002EC10;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002EC10;
    nc_break(c, 0x8002ec0c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EC10:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_8002EC24;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002EC24:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_8002EC2C:;
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, A3, R(A3) + 0x10);
    load_word(c, V1, R(GP) + 0x3dc);
    set_reg(c, V0, 0x24000000);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(T0), R(V1));
    load_byte(c, V0, R(S6) - 0xb);
    set_reg(c, S2, R(S2) + 0x20);
    set_reg(c, V0, R(V0) & 0x2);
    set_reg(c, V0, R(V0) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(T0), R(V1));
    load_word(c, V0, R(S6) - 0xa);
    set_reg(c, T2, R(T2) + 0x20);
    store_word(c, R(S5) - 0x8, R(V0));
    load_word(c, V0, R(S6) - 0x6);
    set_reg(c, T1, R(T1) + 0x1);
    store_word(c, R(S5) - 0x4, R(V0));
    load_half(c, V1, R(S6) - 0x2);
    set_reg(c, V0, 0x2);
    store_half(c, R(S5) + 0x4, R(V0));
    load_half(c, T3, R(SP) + 0x28);
    guest_nop(c);
    store_half(c, R(S5) + 0x6, R(T3));
    store_half(c, R(S5), R(V1));
    load_word_hi(c, V0, 0x8009a73c);
    load_word(c, T3, R(SP) + 0x28);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V1, R(T3) << 1);
    set_address(c, T3, 0x8009a6fc);
    set_reg(c, V1, R(V1) + R(T3));
    store_word_at(c, 0x8009a73c, R(V0));
    load_half(c, V0, R(V1));
    set_reg(c, T0, R(T0) + 0x14);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(V1), R(V0));
    load_word(c, T3, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(T3) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(S5) = R(S5) + 0x14;
        if (guest_branch(c, taken))
            goto L_8002F13C;
    }
    load_word(c, T3, R(SP) + 0xa0);
    guest_nop(c);
    if (guest_branch(c, R(T3) == 0))
        goto L_8002F138;
    load_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002ED34;
    set_address(c, T3, 0x8009457c);
L_8002ED04:;
    {
        const bool taken = R(T0) == R(T3);
        R(V0) = R(T1);
        if (guest_branch(c, taken))
            goto L_8002F16C;
    }
    set_reg(c, S5, R(S5) + 0x14);
    set_reg(c, T0, R(T0) + 0x14);
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, A3, R(A3) + 0x10);
    set_reg(c, S2, R(S2) + 0x20);
    set_reg(c, T2, R(T2) + 0x20);
    load_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(T1) = R(T1) + 0x1;
        if (guest_branch(c, taken))
            goto L_8002ED04;
    }
L_8002ED34:;
    load_signed_half(c, V0, R(S6) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(T2), R(V0));
    load_signed_half(c, V0, R(S6) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S2) - 0x12, R(V0));
    load_signed_half(c, V0, R(S6) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S2) - 0x10, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S2) - 0xc, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S2) - 0xa, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S2) - 0x8, R(V0));
    load_signed_half(c, V0, R(S6));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S2) - 0x4, R(V0));
    load_signed_half(c, V0, R(S6));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S2) - 0x2, R(V0));
    load_signed_half(c, V0, R(S6));
    load_signed_half(c, V1, R(S2) - 0x4);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S2), R(V0));
    load_signed_half(c, A0, R(T2));
    load_signed_half(c, V0, R(S2) - 0xc);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S2) - 0x12);
    load_signed_half(c, V0, R(S2) - 0xa);
    load_signed_half(c, A1, R(S2) - 0x2);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S2) - 0x10);
    load_signed_half(c, A1, R(S2) - 0x8);
    load_signed_half(c, A2, R(S2));
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S3, R(V1) - R(A0));
    nc_mult(c, R(S3), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S4, R(V0) - R(V1));
    nc_mult(c, R(S4), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x58, R(A3));
    store_word(c, R(SP) + 0x5c, R(T0));
    store_word(c, R(SP) + 0x60, R(T1));
    store_word(c, R(SP) + 0x64, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x8002ef18);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x8002ef20);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x58);
    load_word(c, T0, R(SP) + 0x5c);
    load_word(c, T1, R(SP) + 0x60);
    load_word(c, T2, R(SP) + 0x64);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_8002EFA0;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002EF6C;
    nc_break(c, 0x8002ef68, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EF6C:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002EF84;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002EF84;
    nc_break(c, 0x8002ef80, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EF84:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(A3), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_8002F08C;
L_8002EFA0:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002EFC0;
    nc_break(c, 0x8002efbc, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EFC0:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002EFD8;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002EFD8;
    nc_break(c, 0x8002efd4, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002EFD8:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S3), R(A0));
        if (guest_branch(c, taken))
            goto L_8002EFEC;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002EFEC:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002F008;
    nc_break(c, 0x8002f004, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F008:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002F020;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002F020;
    nc_break(c, 0x8002f01c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F020:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(A3), R(V0));
        if (guest_branch(c, taken))
            goto L_8002F038;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_8002F038:;
    nc_mult(c, R(S4), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002F058;
    nc_break(c, 0x8002f054, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F058:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002F070;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002F070;
    nc_break(c, 0x8002f06c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F070:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_8002F084;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002F084:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_8002F08C:;
    set_reg(c, A0, 0x26800000);
    set_reg(c, A0, R(A0) | 0x8080);
    set_reg(c, S2, R(S2) + 0x20);
    set_reg(c, T2, R(T2) + 0x20);
    load_word(c, V0, R(A3));
    set_reg(c, T1, R(T1) + 0x1);
    set_reg(c, V0, R(V0) << 1);
    store_word(c, R(A3), R(V0));
    set_reg(c, A3, R(A3) + 0x10);
    load_word(c, V0, R(S7) - 0x4);
    load_word(c, V1, R(S7));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, R(V1) << 1);
    store_word(c, R(S7) - 0x4, R(V0));
    set_reg(c, V0, 0x2);
    store_word(c, R(S7), R(V1));
    store_half(c, R(S5) + 0x4, R(V0));
    load_half(c, T3, R(SP) + 0x28);
    guest_nop(c);
    store_half(c, R(S5) + 0x6, R(T3));
    store_word(c, R(T0), R(A0));
    load_word(c, T3, R(SP) + 0x38);
    set_reg(c, S7, R(S7) + 0x10);
    store_word(c, R(S5) - 0x8, R(T3));
    load_word(c, T3, R(SP) + 0x40);
    set_reg(c, T0, R(T0) + 0x14);
    store_word(c, R(S5) - 0x4, R(T3));
    set_reg(c, T3, 0xa000);
    store_half(c, R(S5), R(T3));
    load_word_hi(c, V0, 0x8009a73c);
    load_word(c, T3, R(SP) + 0x28);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V1, R(T3) << 1);
    set_address(c, T3, 0x8009a6fc);
    set_reg(c, V1, R(V1) + R(T3));
    store_word_at(c, 0x8009a73c, R(V0));
    load_half(c, V0, R(V1));
    set_reg(c, S5, R(S5) + 0x14);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(V1), R(V0));
L_8002F138:;
    load_word(c, T3, R(SP) + 0x30);
L_8002F13C:;
    guest_nop(c);
    set_reg(c, T3, R(T3) + 0x1);
    store_word(c, R(SP) + 0x30, R(T3));
    load_word(c, T3, R(SP) + 0x18);
    guest_nop(c);
    load_byte(c, V0, R(T3) + 0x1);
    load_word(c, T3, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(S6) = R(S6) + 0x18;
        if (guest_branch(c, taken))
            goto L_8002E88C;
    }
    set_reg(c, V0, R(T1));
L_8002F16C:;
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

bool nc_psx2_8002F1A0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x98);
    set_reg(c, T2, R(A2));
    set_reg(c, V0, R(T2) << 2);
    set_reg(c, V0, R(V0) + R(T2));
    set_reg(c, V0, R(V0) << 2);
    set_address(c, V1, 0x80091d7c);
    store_word(c, R(SP) + 0x28, R(A3));
    set_reg(c, A3, R(V0) + R(V1));
    store_word(c, R(SP) + 0x18, R(A0));
    set_reg(c, A0, R(T2) << 4);
    set_reg(c, V0, R(V1) + 0x6800);
    set_reg(c, T0, R(A0) + R(V0));
    set_reg(c, V0, R(T2) << 5);
    store_word(c, R(SP) + 0x20, R(A1));
    set_reg(c, A1, R(V1) + 0x2800);
    set_reg(c, T1, R(V0) + R(A1));
    set_reg(c, V1, guest_hi(0x800d4c38));
    load_half(c, V1, 0x800d4c38);
    set_reg(c, V0, guest_hi(0x800d4c4a));
    load_half(c, V0, 0x800d4c4a);
    load_word(c, T3, R(SP) + 0x18);
    store_word(c, R(SP) + 0x94, R(RA));
    store_word(c, R(SP) + 0x90, R(FP));
    store_word(c, R(SP) + 0x8c, R(S7));
    store_word(c, R(SP) + 0x88, R(S6));
    store_word(c, R(SP) + 0x84, R(S5));
    store_word(c, R(SP) + 0x80, R(S4));
    store_word(c, R(SP) + 0x7c, R(S3));
    store_word(c, R(SP) + 0x78, R(S2));
    store_word(c, R(SP) + 0x74, R(S1));
    store_word(c, R(SP) + 0x70, R(S0));
    store_word(c, R(SP) + 0x40, 0);
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, R(V1) | 0x8000);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, R(V0) | 0x8020);
    store_word(c, R(SP) + 0x30, R(V1));
    store_word(c, R(SP) + 0x38, R(V0));
    load_word(c, A0, R(T3) + 0x20);
    load_byte(c, V0, R(T3) + 0x3);
    load_word(c, FP, R(T3) + 0x8);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = R(T2);
        if (guest_branch(c, taken))
            goto L_8003030C;
    }
    set_reg(c, T3, 0x55550000);
    set_reg(c, T3, R(T3) | 0x5556);
    set_address(c, V1, 0x8009a6fc);
    set_reg(c, S5, R(A0) + 0x10);
    set_reg(c, S3, R(T1) + 0x14);
    set_reg(c, S7, R(T0) + 0x8);
    store_word(c, R(SP) + 0x48, R(T3));
    load_word(c, T3, R(SP) + 0x28);
    set_reg(c, S6, R(A3) + 0x12);
    set_reg(c, V0, R(T3) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x50, R(V0));
L_8002F284:;
    load_word(c, T3, R(SP) + 0xa8);
    guest_nop(c);
    if (guest_branch(c, R(T3) == 0))
        goto L_8002F730;
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002F2DC;
    set_address(c, T3, 0x8009457c);
L_8002F2AC:;
    {
        const bool taken = R(A3) == R(T3);
        R(V0) = R(T2);
        if (guest_branch(c, taken))
            goto L_8003030C;
    }
    set_reg(c, S6, R(S6) + 0x14);
    set_reg(c, A3, R(A3) + 0x14);
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, T0, R(T0) + 0x10);
    set_reg(c, S3, R(S3) + 0x20);
    set_reg(c, T1, R(T1) + 0x20);
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(T2) = R(T2) + 0x1;
        if (guest_branch(c, taken))
            goto L_8002F2AC;
    }
L_8002F2DC:;
    load_signed_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(T1), R(V0));
    load_signed_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) - 0x12, R(V0));
    load_signed_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3) - 0x10, R(V0));
    load_signed_half(c, V0, R(S5) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S3) - 0xc, R(V0));
    load_signed_half(c, V0, R(S5) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) - 0xa, R(V0));
    load_signed_half(c, V0, R(S5) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3) - 0x8, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S3) - 0x4, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) - 0x2, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3), R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S3) + 0x4, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) + 0x6, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3) + 0x8, R(V0));
    load_signed_half(c, A0, R(T1));
    load_signed_half(c, V0, R(S3) - 0xc);
    load_signed_half(c, V1, R(S3) - 0x4);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S3) - 0x12);
    load_signed_half(c, V0, R(S3) - 0xa);
    load_signed_half(c, A1, R(S3) - 0x2);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S3) - 0x10);
    load_signed_half(c, A1, R(S3) - 0x8);
    load_signed_half(c, A2, R(S3));
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S2, R(V1) - R(A0));
    nc_mult(c, R(S2), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S4, R(V0) - R(V1));
    nc_mult(c, R(S4), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x60, R(A3));
    store_word(c, R(SP) + 0x64, R(T0));
    store_word(c, R(SP) + 0x68, R(T1));
    store_word(c, R(SP) + 0x6c, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x8002f518);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x8002f520);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x60);
    load_word(c, T0, R(SP) + 0x64);
    load_word(c, T1, R(SP) + 0x68);
    load_word(c, T2, R(SP) + 0x6c);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_8002F5A0;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002F56C;
    nc_break(c, 0x8002f568, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F56C:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002F584;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002F584;
    nc_break(c, 0x8002f580, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F584:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(T0), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_8002F68C;
L_8002F5A0:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002F5C0;
    nc_break(c, 0x8002f5bc, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F5C0:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002F5D8;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002F5D8;
    nc_break(c, 0x8002f5d4, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F5D8:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S2), R(A0));
        if (guest_branch(c, taken))
            goto L_8002F5EC;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002F5EC:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002F608;
    nc_break(c, 0x8002f604, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F608:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002F620;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002F620;
    nc_break(c, 0x8002f61c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F620:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(T0), R(V0));
        if (guest_branch(c, taken))
            goto L_8002F638;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_8002F638:;
    nc_mult(c, R(S4), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002F658;
    nc_break(c, 0x8002f654, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F658:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002F670;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002F670;
    nc_break(c, 0x8002f66c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002F670:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_8002F684;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002F684:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_8002F68C:;
    set_reg(c, A0, 0x2e800000);
    set_reg(c, A0, R(A0) | 0x8080);
    set_reg(c, S3, R(S3) + 0x20);
    set_reg(c, T1, R(T1) + 0x20);
    load_word(c, V0, R(T0));
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, R(V0) << 1);
    store_word(c, R(T0), R(V0));
    set_reg(c, T0, R(T0) + 0x10);
    load_word(c, V0, R(S7) - 0x4);
    load_word(c, V1, R(S7));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, R(V1) << 1);
    store_word(c, R(S7) - 0x4, R(V0));
    set_reg(c, V0, 0x3);
    store_word(c, R(S7), R(V1));
    store_word(c, R(A3), R(A0));
    load_word(c, T3, R(SP) + 0x30);
    set_reg(c, A3, R(A3) + 0x14);
    store_word(c, R(S6) - 0xe, R(T3));
    load_word(c, T3, R(SP) + 0x38);
    set_reg(c, S7, R(S7) + 0x10);
    store_half(c, R(S6) - 0x2, R(V0));
    store_word(c, R(S6) - 0xa, R(T3));
    set_reg(c, T3, 0xa000);
    store_half(c, R(S6) - 0x6, R(T3));
    set_reg(c, T3, 0xa020);
    store_half(c, R(S6) - 0x4, R(T3));
    load_half(c, T3, R(SP) + 0x28);
    guest_nop(c);
    store_half(c, R(S6), R(T3));
    load_word_hi(c, V0, 0x8009a73c);
    load_word(c, T3, R(SP) + 0x50);
    set_reg(c, V0, R(V0) + 0x1);
    store_word_at(c, 0x8009a73c, R(V0));
    load_half(c, V0, R(T3));
    set_reg(c, S6, R(S6) + 0x14);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(T3), R(V0));
L_8002F730:;
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002F778;
    set_address(c, T3, 0x8009457c);
L_8002F748:;
    {
        const bool taken = R(A3) == R(T3);
        R(V0) = R(T2);
        if (guest_branch(c, taken))
            goto L_8003030C;
    }
    set_reg(c, S6, R(S6) + 0x14);
    set_reg(c, A3, R(A3) + 0x14);
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, T0, R(T0) + 0x10);
    set_reg(c, S3, R(S3) + 0x20);
    set_reg(c, T1, R(T1) + 0x20);
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(T2) = R(T2) + 0x1;
        if (guest_branch(c, taken))
            goto L_8002F748;
    }
L_8002F778:;
    load_signed_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(T1), R(V0));
    load_signed_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) - 0x12, R(V0));
    load_signed_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3) - 0x10, R(V0));
    load_signed_half(c, V0, R(S5) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S3) - 0xc, R(V0));
    load_signed_half(c, V0, R(S5) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) - 0xa, R(V0));
    load_signed_half(c, V0, R(S5) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3) - 0x8, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S3) - 0x4, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) - 0x2, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3), R(V0));
    load_word(c, T3, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(T3) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002FBAC;
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S3) + 0x4, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) + 0x6, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    load_signed_half(c, V1, R(S3) - 0x4);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3) + 0x8, R(V0));
    load_signed_half(c, A0, R(T1));
    load_signed_half(c, V0, R(S3) - 0xc);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S3) - 0x12);
    load_signed_half(c, V0, R(S3) - 0xa);
    load_signed_half(c, A1, R(S3) - 0x2);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S3) - 0x10);
    load_signed_half(c, A1, R(S3) - 0x8);
    load_signed_half(c, A2, R(S3));
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S2, R(V1) - R(A0));
    nc_mult(c, R(S2), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S4, R(V0) - R(V1));
    nc_mult(c, R(S4), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x60, R(A3));
    store_word(c, R(SP) + 0x64, R(T0));
    store_word(c, R(SP) + 0x68, R(T1));
    store_word(c, R(SP) + 0x6c, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x8002f9c4);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x8002f9cc);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x60);
    load_word(c, T0, R(SP) + 0x64);
    load_word(c, T1, R(SP) + 0x68);
    load_word(c, T2, R(SP) + 0x6c);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_8002FA4C;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002FA18;
    nc_break(c, 0x8002fa14, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FA18:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002FA30;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002FA30;
    nc_break(c, 0x8002fa2c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FA30:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(T0), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_8002FB38;
L_8002FA4C:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002FA6C;
    nc_break(c, 0x8002fa68, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FA6C:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002FA84;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002FA84;
    nc_break(c, 0x8002fa80, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FA84:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S2), R(A0));
        if (guest_branch(c, taken))
            goto L_8002FA98;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002FA98:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002FAB4;
    nc_break(c, 0x8002fab0, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FAB4:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002FACC;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002FACC;
    nc_break(c, 0x8002fac8, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FACC:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(T0), R(V0));
        if (guest_branch(c, taken))
            goto L_8002FAE4;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_8002FAE4:;
    nc_mult(c, R(S4), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002FB04;
    nc_break(c, 0x8002fb00, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FB04:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002FB1C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002FB1C;
    nc_break(c, 0x8002fb18, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FB1C:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_8002FB30;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002FB30:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_8002FB38:;
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, V0, 0x2c000000);
    load_word(c, V1, R(GP) + 0x3dc);
    set_reg(c, T0, R(T0) + 0x10);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A3), R(V1));
    load_byte(c, V0, R(S5) - 0xd);
    set_reg(c, S3, R(S3) + 0x20);
    set_reg(c, V0, R(V0) & 0x2);
    set_reg(c, V0, R(V0) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A3), R(V1));
    load_word(c, V0, R(S5) - 0xc);
    set_reg(c, T1, R(T1) + 0x20);
    store_word(c, R(S6) - 0xe, R(V0));
    load_word(c, V0, R(S5) - 0x8);
    set_reg(c, T2, R(T2) + 0x1);
    store_word(c, R(S6) - 0xa, R(V0));
    load_half(c, V0, R(S5) - 0x4);
    set_reg(c, A3, R(A3) + 0x14);
    store_half(c, R(S6) - 0x6, R(V0));
    load_half(c, V1, R(S5));
    set_reg(c, V0, 0x3);
    store_half(c, R(S6) - 0x2, R(V0));
    load_half(c, T3, R(SP) + 0x28);
    guest_nop(c);
    store_half(c, R(S6), R(T3));
    MEM_W16(R(S6) - 0x4, (u16)R(V1));
    guest_branch(c, true);
    goto L_800302B0;
L_8002FBAC:;
    load_signed_half(c, A0, R(T1));
    load_signed_half(c, V0, R(S3) - 0xc);
    load_signed_half(c, V1, R(S3) - 0x4);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S3) - 0x12);
    load_signed_half(c, V0, R(S3) - 0xa);
    load_signed_half(c, A1, R(S3) - 0x2);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S3) - 0x10);
    load_signed_half(c, A1, R(S3) - 0x8);
    load_signed_half(c, A2, R(S3));
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S2, R(V1) - R(A0));
    nc_mult(c, R(S2), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S4, R(V0) - R(V1));
    nc_mult(c, R(S4), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x60, R(A3));
    store_word(c, R(SP) + 0x64, R(T0));
    store_word(c, R(SP) + 0x68, R(T1));
    store_word(c, R(SP) + 0x6c, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x8002fc98);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x8002fca0);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x60);
    load_word(c, T0, R(SP) + 0x64);
    load_word(c, T1, R(SP) + 0x68);
    load_word(c, T2, R(SP) + 0x6c);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_8002FD20;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002FCEC;
    nc_break(c, 0x8002fce8, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FCEC:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002FD04;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002FD04;
    nc_break(c, 0x8002fd00, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FD04:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(T0), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_8002FE0C;
L_8002FD20:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002FD40;
    nc_break(c, 0x8002fd3c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FD40:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002FD58;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002FD58;
    nc_break(c, 0x8002fd54, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FD58:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S2), R(A0));
        if (guest_branch(c, taken))
            goto L_8002FD6C;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002FD6C:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002FD88;
    nc_break(c, 0x8002fd84, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FD88:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002FDA0;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002FDA0;
    nc_break(c, 0x8002fd9c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FDA0:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(T0), R(V0));
        if (guest_branch(c, taken))
            goto L_8002FDB8;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_8002FDB8:;
    nc_mult(c, R(S4), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8002FDD8;
    nc_break(c, 0x8002fdd4, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FDD8:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8002FDF0;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8002FDF0;
    nc_break(c, 0x8002fdec, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8002FDF0:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_8002FE04;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8002FE04:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_8002FE0C:;
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, V0, 0x24000000);
    load_word(c, V1, R(GP) + 0x3dc);
    set_reg(c, T0, R(T0) + 0x10);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A3), R(V1));
    load_byte(c, V0, R(S5) - 0xd);
    set_reg(c, S3, R(S3) + 0x20);
    set_reg(c, V0, R(V0) & 0x2);
    set_reg(c, V0, R(V0) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A3), R(V1));
    load_word(c, V0, R(S5) - 0xc);
    set_reg(c, T1, R(T1) + 0x20);
    store_word(c, R(S6) - 0xe, R(V0));
    load_word(c, V0, R(S5) - 0x8);
    set_reg(c, T2, R(T2) + 0x1);
    store_word(c, R(S6) - 0xa, R(V0));
    load_half(c, V1, R(S5) - 0x4);
    set_reg(c, V0, 0x2);
    store_half(c, R(S6) - 0x2, R(V0));
    load_half(c, T3, R(SP) + 0x28);
    guest_nop(c);
    store_half(c, R(S6), R(T3));
    store_half(c, R(S6) - 0x6, R(V1));
    load_word_hi(c, V0, 0x8009a73c);
    load_word(c, T3, R(SP) + 0x50);
    set_reg(c, V0, R(V0) + 0x1);
    store_word_at(c, 0x8009a73c, R(V0));
    load_half(c, V0, R(T3));
    set_reg(c, S6, R(S6) + 0x14);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(T3), R(V0));
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A3) = R(A3) + 0x14;
        if (guest_branch(c, taken))
            goto L_8002FEE0;
    }
    set_address(c, T3, 0x8009457c);
L_8002FEB0:;
    {
        const bool taken = R(A3) == R(T3);
        R(V0) = R(T2);
        if (guest_branch(c, taken))
            goto L_8003030C;
    }
    set_reg(c, S6, R(S6) + 0x14);
    set_reg(c, A3, R(A3) + 0x14);
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, T0, R(T0) + 0x10);
    set_reg(c, S3, R(S3) + 0x20);
    set_reg(c, T1, R(T1) + 0x20);
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(T2) = R(T2) + 0x1;
        if (guest_branch(c, taken))
            goto L_8002FEB0;
    }
L_8002FEE0:;
    load_signed_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(T1), R(V0));
    load_signed_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) - 0x12, R(V0));
    load_signed_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3) - 0x10, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S3) - 0xc, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) - 0xa, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3) - 0x8, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    store_half(c, R(S3) - 0x4, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    store_half(c, R(S3) - 0x2, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    load_signed_half(c, V1, R(S3) - 0x4);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_half(c, R(S3), R(V0));
    load_signed_half(c, A0, R(T1));
    load_signed_half(c, V0, R(S3) - 0xc);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S3) - 0x12);
    load_signed_half(c, V0, R(S3) - 0xa);
    load_signed_half(c, A1, R(S3) - 0x2);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S3) - 0x10);
    load_signed_half(c, A1, R(S3) - 0x8);
    load_signed_half(c, A2, R(S3));
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S2, R(V1) - R(A0));
    nc_mult(c, R(S2), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S4, R(V0) - R(V1));
    nc_mult(c, R(S4), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x60, R(A3));
    store_word(c, R(SP) + 0x64, R(T0));
    store_word(c, R(SP) + 0x68, R(T1));
    store_word(c, R(SP) + 0x6c, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x800300c4);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x800300cc);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x60);
    load_word(c, T0, R(SP) + 0x64);
    load_word(c, T1, R(SP) + 0x68);
    load_word(c, T2, R(SP) + 0x6c);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_8003014C;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80030118;
    nc_break(c, 0x80030114, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030118:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80030130;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80030130;
    nc_break(c, 0x8003012c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030130:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(T0), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_80030238;
L_8003014C:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_8003016C;
    nc_break(c, 0x80030168, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_8003016C:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80030184;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80030184;
    nc_break(c, 0x80030180, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030184:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S2), R(A0));
        if (guest_branch(c, taken))
            goto L_80030198;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_80030198:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_800301B4;
    nc_break(c, 0x800301b0, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800301B4:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800301CC;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_800301CC;
    nc_break(c, 0x800301c8, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800301CC:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(T0), R(V0));
        if (guest_branch(c, taken))
            goto L_800301E4;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_800301E4:;
    nc_mult(c, R(S4), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80030204;
    nc_break(c, 0x80030200, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030204:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8003021C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8003021C;
    nc_break(c, 0x80030218, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8003021C:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_80030230;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_80030230:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_80030238:;
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, V0, 0x24000000);
    load_word(c, V1, R(GP) + 0x3dc);
    set_reg(c, T0, R(T0) + 0x10);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A3), R(V1));
    load_byte(c, V0, R(S5) - 0xd);
    set_reg(c, S3, R(S3) + 0x20);
    set_reg(c, V0, R(V0) & 0x2);
    set_reg(c, V0, R(V0) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A3), R(V1));
    load_word(c, V0, R(S5) - 0xc);
    set_reg(c, T1, R(T1) + 0x20);
    store_word(c, R(S6) - 0xe, R(V0));
    load_half(c, V0, R(S5) - 0x6);
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, R(V0) << 16);
    store_word(c, R(S6) - 0xa, R(V0));
    load_half(c, V1, R(S5) - 0x4);
    set_reg(c, A3, R(A3) + 0x14);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S6) - 0xa, R(V0));
    load_half(c, V1, R(S5));
    set_reg(c, V0, 0x2);
    store_half(c, R(S6) - 0x2, R(V0));
    load_half(c, T3, R(SP) + 0x28);
    guest_nop(c);
    store_half(c, R(S6), R(T3));
    store_half(c, R(S6) - 0x6, R(V1));
L_800302B0:;
    load_word_hi(c, V0, 0x8009a73c);
    load_word(c, T3, R(SP) + 0x50);
    set_reg(c, V0, R(V0) + 0x1);
    store_word_at(c, 0x8009a73c, R(V0));
    load_half(c, V0, R(T3));
    set_reg(c, S6, R(S6) + 0x14);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(T3), R(V0));
    load_word(c, T3, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, T3, R(T3) + 0x1);
    store_word(c, R(SP) + 0x40, R(T3));
    load_word(c, T3, R(SP) + 0x18);
    guest_nop(c);
    load_byte(c, V0, R(T3) + 0x3);
    load_word(c, T3, R(SP) + 0x40);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(S5) = R(S5) + 0x1c;
        if (guest_branch(c, taken))
            goto L_8002F284;
    }
    set_reg(c, V0, R(T2));
L_8003030C:;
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

bool nc_psx2_80030340(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x88);
    set_reg(c, T0, R(A3));
    set_reg(c, V0, R(T0) << 2);
    set_reg(c, V0, R(V0) + R(T0));
    set_reg(c, V0, R(V0) << 2);
    set_address(c, V1, 0x80091d7c);
    set_reg(c, A3, R(V0) + R(V1));
    store_word(c, R(SP) + 0x18, R(A1));
    set_reg(c, A1, R(T0) << 4);
    set_reg(c, V0, R(V1) + 0x6800);
    set_reg(c, T1, R(A1) + R(V0));
    set_reg(c, V0, R(T0) << 5);
    set_reg(c, A1, R(V1) + 0x2800);
    set_reg(c, T2, R(V0) + R(A1));
    set_reg(c, V0, 0x20000000);
    store_word(c, R(SP) + 0x84, R(RA));
    store_word(c, R(SP) + 0x80, R(FP));
    store_word(c, R(SP) + 0x7c, R(S7));
    store_word(c, R(SP) + 0x78, R(S6));
    store_word(c, R(SP) + 0x74, R(S5));
    store_word(c, R(SP) + 0x70, R(S4));
    store_word(c, R(SP) + 0x6c, R(S3));
    store_word(c, R(SP) + 0x68, R(S2));
    store_word(c, R(SP) + 0x64, R(S1));
    store_word(c, R(SP) + 0x60, R(S0));
    store_word(c, R(SP) + 0x20, R(A2));
    store_word(c, R(SP) + 0x30, 0);
    store_word(c, R(SP) + 0x38, 0);
    load_word(c, A0, R(A0) + 0x2cc);
    load_word(c, T3, R(SP) + 0x18);
    set_reg(c, V0, R(A0) & R(V0));
    load_word(c, V1, R(T3) + 0x18);
    load_word(c, FP, R(T3) + 0x8);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x01000000;
        if (guest_branch(c, taken))
            goto L_800303E0;
    }
    set_reg(c, T3, 0x2);
    store_word(c, R(SP) + 0x30, R(T3));
    set_reg(c, T3, 0x20);
    store_word(c, R(SP) + 0x38, R(T3));
L_800303E0:;
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(T3) = 0x2;
        if (guest_branch(c, taken))
            goto L_800303F8;
    }
    store_word(c, R(SP) + 0x30, R(T3));
    set_reg(c, T3, 0x40);
    store_word(c, R(SP) + 0x38, R(T3));
L_800303F8:;
    load_word(c, T3, R(SP) + 0x18);
    guest_nop(c);
    load_byte(c, V0, R(T3) + 0x1);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        MEM_W32(R(SP) + 0x28, 0);
        if (guest_branch(c, taken))
            goto L_80030900;
    }
    set_reg(c, T3, 0x55550000);
    set_reg(c, T3, R(T3) | 0x5556);
    store_word(c, R(SP) + 0x40, R(T3));
    set_reg(c, S5, R(V1) + 0xc);
    set_reg(c, S2, R(T2) + 0x14);
    set_reg(c, S7, R(T1) + 0x8);
    set_reg(c, S6, R(A3) + 0x12);
L_8003042C:;
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80030474;
    set_address(c, T3, 0x8009457c);
L_80030444:;
    {
        const bool taken = R(A3) == R(T3);
        R(V0) = R(T0);
        if (guest_branch(c, taken))
            goto L_80030904;
    }
    set_reg(c, S6, R(S6) + 0x14);
    set_reg(c, A3, R(A3) + 0x14);
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, T1, R(T1) + 0x10);
    set_reg(c, S2, R(S2) + 0x20);
    set_reg(c, T2, R(T2) + 0x20);
    load_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(T0) = R(T0) + 0x1;
        if (guest_branch(c, taken))
            goto L_80030444;
    }
L_80030474:;
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(T2), R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S2) - 0x12, R(V0));
    load_signed_half(c, V0, R(S5) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S2) - 0x10, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S2) - 0xc, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S2) - 0xa, R(V0));
    load_signed_half(c, V0, R(S5) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S2) - 0x8, R(V0));
    load_signed_half(c, V0, R(S5) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S2) - 0x4, R(V0));
    load_signed_half(c, V0, R(S5) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S2) - 0x2, R(V0));
    load_signed_half(c, V0, R(S5) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(FP));
    load_half(c, V0, R(V0) + 0x4);
    load_signed_half(c, V1, R(S2) - 0x4);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S2), R(V0));
    load_signed_half(c, A0, R(T2));
    load_signed_half(c, V0, R(S2) - 0xc);
    load_word(c, T3, R(SP) + 0x40);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S2) - 0x12);
    load_signed_half(c, V0, R(S2) - 0xa);
    load_signed_half(c, A1, R(S2) - 0x2);
    load_word(c, T3, R(SP) + 0x40);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S2) - 0x10);
    load_signed_half(c, A1, R(S2) - 0x8);
    load_signed_half(c, A2, R(S2));
    load_word(c, T3, R(SP) + 0x40);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S3, R(V1) - R(A0));
    nc_mult(c, R(S3), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S4, R(V0) - R(V1));
    nc_mult(c, R(S4), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x50, R(A3));
    store_word(c, R(SP) + 0x54, R(T0));
    store_word(c, R(SP) + 0x58, R(T1));
    store_word(c, R(SP) + 0x5c, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x800306a0);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x800306a8);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x50);
    load_word(c, T0, R(SP) + 0x54);
    load_word(c, T1, R(SP) + 0x58);
    load_word(c, T2, R(SP) + 0x5c);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_80030728;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_800306F4;
    nc_break(c, 0x800306f0, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800306F4:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8003070C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8003070C;
    nc_break(c, 0x80030708, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8003070C:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(T1), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_80030814;
L_80030728:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80030748;
    nc_break(c, 0x80030744, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030748:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80030760;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80030760;
    nc_break(c, 0x8003075c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030760:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S3), R(A0));
        if (guest_branch(c, taken))
            goto L_80030774;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_80030774:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80030790;
    nc_break(c, 0x8003078c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030790:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800307A8;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_800307A8;
    nc_break(c, 0x800307a4, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800307A8:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(T1), R(V0));
        if (guest_branch(c, taken))
            goto L_800307C0;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_800307C0:;
    nc_mult(c, R(S4), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_800307E0;
    nc_break(c, 0x800307dc, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800307E0:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800307F8;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_800307F8;
    nc_break(c, 0x800307f4, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800307F8:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_8003080C;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8003080C:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_80030814:;
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, S2, R(S2) + 0x20);
    set_reg(c, T2, R(T2) + 0x20);
    set_reg(c, V0, 0x24000000);
    load_word(c, V1, R(GP) + 0x3dc);
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A3), R(V1));
    load_byte(c, V0, R(S5) - 0x9);
    load_word(c, T3, R(SP) + 0x30);
    set_reg(c, V0, R(V0) & 0x2);
    set_reg(c, V0, R(V0) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    set_reg(c, V0, R(T3) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(A3), R(V1));
    load_word(c, T3, R(SP) + 0x28);
    load_word(c, V0, R(S5) - 0x8);
    set_reg(c, T3, R(T3) + 0x1);
    store_word(c, R(SP) + 0x28, R(T3));
    store_word(c, R(S6) - 0xe, R(V0));
    load_word(c, V0, R(S5) - 0x4);
    set_address(c, A0, 0x8009a73c);
    store_word(c, R(S6) - 0xa, R(V0));
    load_half(c, V1, R(S5));
    set_reg(c, V0, 0x2);
    store_half(c, R(S6) - 0x2, R(V0));
    load_half(c, T3, R(SP) + 0x98);
    guest_nop(c);
    store_half(c, R(S6), R(T3));
    store_half(c, R(S6) - 0x6, R(V1));
    load_word(c, T3, R(SP) + 0x38);
    load_word(c, V0, R(S6) - 0xa);
    set_reg(c, V1, R(T3) << 16);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S6) - 0xa, R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, A3, R(A3) + 0x14);
    set_reg(c, V0, R(V0) + 0x1);
    store_word(c, R(A0), R(V0));
    load_word(c, T3, R(SP) + 0x98);
    set_reg(c, A0, R(A0) - 0x40);
    set_reg(c, V1, R(T3) << 1);
    set_reg(c, V1, R(V1) + R(A0));
    load_half(c, V0, R(V1));
    set_reg(c, S5, R(S5) + 0x18);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(V1), R(V0));
    set_reg(c, V0, (u32)-3);
    store_word(c, R(T1), R(V0));
    load_word(c, T3, R(SP) + 0x18);
    set_reg(c, S6, R(S6) + 0x14);
    load_byte(c, V0, R(T3) + 0x1);
    load_word(c, T3, R(SP) + 0x28);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(T1) = R(T1) + 0x10;
        if (guest_branch(c, taken))
            goto L_8003042C;
    }
L_80030900:;
    set_reg(c, V0, R(T0));
L_80030904:;
    load_word(c, RA, R(SP) + 0x84);
    load_word(c, FP, R(SP) + 0x80);
    load_word(c, S7, R(SP) + 0x7c);
    load_word(c, S6, R(SP) + 0x78);
    load_word(c, S5, R(SP) + 0x74);
    load_word(c, S4, R(SP) + 0x70);
    load_word(c, S3, R(SP) + 0x6c);
    load_word(c, S2, R(SP) + 0x68);
    load_word(c, S1, R(SP) + 0x64);
    load_word(c, S0, R(SP) + 0x60);
    set_reg(c, SP, R(SP) + 0x88);
    guest_return(c);
    return true;
}

bool nc_psx2_80030938(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x98);
    set_reg(c, T2, R(A3));
    set_reg(c, V0, R(T2) << 2);
    set_reg(c, V0, R(V0) + R(T2));
    set_reg(c, V0, R(V0) << 2);
    set_address(c, V1, 0x80091d7c);
    set_reg(c, T0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x18, R(A1));
    set_reg(c, A1, R(T2) << 4);
    set_reg(c, V0, R(V1) + 0x6800);
    store_word(c, R(SP) + 0x90, R(FP));
    set_reg(c, FP, R(A1) + R(V0));
    set_reg(c, V0, R(T2) << 5);
    set_reg(c, V1, R(V1) + 0x2800);
    load_word(c, T3, R(SP) + 0x18);
    set_reg(c, T1, R(V0) + R(V1));
    store_word(c, R(SP) + 0x94, R(RA));
    store_word(c, R(SP) + 0x8c, R(S7));
    store_word(c, R(SP) + 0x88, R(S6));
    store_word(c, R(SP) + 0x84, R(S5));
    store_word(c, R(SP) + 0x80, R(S4));
    store_word(c, R(SP) + 0x7c, R(S3));
    store_word(c, R(SP) + 0x78, R(S2));
    store_word(c, R(SP) + 0x74, R(S1));
    store_word(c, R(SP) + 0x70, R(S0));
    store_word(c, R(SP) + 0x20, R(A2));
    store_word(c, R(SP) + 0x38, 0);
    store_word(c, R(SP) + 0x40, 0);
    load_word(c, T3, R(T3) + 0x20);
    set_reg(c, V0, 0x20000000);
    store_word(c, R(SP) + 0x28, R(T3));
    load_word(c, A0, R(A0) + 0x2cc);
    load_word(c, T3, R(SP) + 0x18);
    set_reg(c, V0, R(A0) & R(V0));
    load_word(c, A3, R(T3) + 0x8);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x01000000;
        if (guest_branch(c, taken))
            goto L_800309E0;
    }
    set_reg(c, T3, 0x2);
    store_word(c, R(SP) + 0x38, R(T3));
    set_reg(c, T3, 0x20);
    store_word(c, R(SP) + 0x40, R(T3));
L_800309E0:;
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(T3) = 0x2;
        if (guest_branch(c, taken))
            goto L_800309F8;
    }
    store_word(c, R(SP) + 0x38, R(T3));
    set_reg(c, T3, 0x40);
    store_word(c, R(SP) + 0x40, R(T3));
L_800309F8:;
    load_word(c, T3, R(SP) + 0x18);
    guest_nop(c);
    load_byte(c, V0, R(T3) + 0x3);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        MEM_W32(R(SP) + 0x30, 0);
        if (guest_branch(c, taken))
            goto L_8003172C;
    }
    set_reg(c, T3, 0x55550000);
    set_reg(c, T3, R(T3) | 0x5556);
    store_word(c, R(SP) + 0x48, R(T3));
    set_address(c, T3, 0x8009457c);
    set_reg(c, V1, R(T3) + 0x6180);
    set_reg(c, S4, R(T1) + 0x14);
    set_reg(c, S7, R(FP) + 0x8);
    load_word(c, T3, R(SP) + 0xa8);
    set_reg(c, S5, R(T0) + 0x12);
    set_reg(c, V0, R(T3) << 1);
    load_word(c, T3, R(SP) + 0x28);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x50, R(V0));
    set_reg(c, S6, R(T3) + 0x10);
L_80030A4C:;
    load_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80030A94;
    set_address(c, T3, 0x8009457c);
L_80030A64:;
    {
        const bool taken = R(T0) == R(T3);
        R(V0) = R(T2);
        if (guest_branch(c, taken))
            goto L_80031730;
    }
    set_reg(c, S5, R(S5) + 0x14);
    set_reg(c, T0, R(T0) + 0x14);
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, FP, R(FP) + 0x10);
    set_reg(c, S4, R(S4) + 0x20);
    set_reg(c, T1, R(T1) + 0x20);
    load_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(T2) = R(T2) + 0x1;
        if (guest_branch(c, taken))
            goto L_80030A64;
    }
L_80030A94:;
    load_signed_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(T1), R(V0));
    load_signed_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x12, R(V0));
    load_signed_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x10, R(V0));
    load_signed_half(c, V0, R(S6) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0xc, R(V0));
    load_signed_half(c, V0, R(S6) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0xa, R(V0));
    load_signed_half(c, V0, R(S6) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x8, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x4, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x2, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4), R(V0));
    load_word(c, T3, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(T3) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80030F28;
    load_signed_half(c, V0, R(S6) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) + 0x4, R(V0));
    load_signed_half(c, V0, R(S6) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) + 0x6, R(V0));
    load_signed_half(c, V0, R(S6) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x4);
    load_signed_half(c, V1, R(S4) - 0x4);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) + 0x8, R(V0));
    load_signed_half(c, A0, R(T1));
    load_signed_half(c, V0, R(S4) - 0xc);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S4) - 0x12);
    load_signed_half(c, V0, R(S4) - 0xa);
    load_signed_half(c, A1, R(S4) - 0x2);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S4) - 0x10);
    load_signed_half(c, A1, R(S4) - 0x8);
    load_signed_half(c, A2, R(S4));
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S2, R(V1) - R(A0));
    nc_mult(c, R(S2), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S3, R(V0) - R(V1));
    nc_mult(c, R(S3), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x60, R(A3));
    store_word(c, R(SP) + 0x64, R(T0));
    store_word(c, R(SP) + 0x68, R(T1));
    store_word(c, R(SP) + 0x6c, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x80030d40);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x80030d48);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x60);
    load_word(c, T0, R(SP) + 0x64);
    load_word(c, T1, R(SP) + 0x68);
    load_word(c, T2, R(SP) + 0x6c);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_80030DC8;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80030D94;
    nc_break(c, 0x80030d90, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030D94:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80030DAC;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80030DAC;
    nc_break(c, 0x80030da8, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030DAC:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(FP), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_80030EB4;
L_80030DC8:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80030DE8;
    nc_break(c, 0x80030de4, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030DE8:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80030E00;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80030E00;
    nc_break(c, 0x80030dfc, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030E00:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S2), R(A0));
        if (guest_branch(c, taken))
            goto L_80030E14;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_80030E14:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80030E30;
    nc_break(c, 0x80030e2c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030E30:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80030E48;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80030E48;
    nc_break(c, 0x80030e44, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030E48:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(FP), R(V0));
        if (guest_branch(c, taken))
            goto L_80030E60;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_80030E60:;
    nc_mult(c, R(S3), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80030E80;
    nc_break(c, 0x80030e7c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030E80:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80030E98;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80030E98;
    nc_break(c, 0x80030e94, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80030E98:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_80030EAC;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_80030EAC:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_80030EB4:;
    load_word(c, T3, R(SP) + 0x28);
    set_reg(c, S7, R(S7) + 0x10);
    load_word(c, V0, R(T3));
    load_word(c, T3, R(SP) + 0x38);
    set_reg(c, S4, R(S4) + 0x20);
    set_reg(c, V1, R(T3) << 24);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(T0), R(V0));
    load_word(c, V0, R(S6) - 0xc);
    set_reg(c, T1, R(T1) + 0x20);
    store_word(c, R(S5) - 0xe, R(V0));
    load_word(c, V0, R(S6) - 0x8);
    set_reg(c, T2, R(T2) + 0x1);
    store_word(c, R(S5) - 0xa, R(V0));
    load_half(c, V0, R(S6) - 0x4);
    set_reg(c, T0, R(T0) + 0x14);
    store_half(c, R(S5) - 0x6, R(V0));
    load_word(c, T3, R(SP) + 0x40);
    load_word(c, V0, R(S5) - 0xa);
    load_half(c, A0, R(S6));
    set_reg(c, V1, R(T3) << 16);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S5) - 0xa, R(V0));
    set_reg(c, V0, 0x3);
    store_half(c, R(S5) - 0x2, R(V0));
    load_half(c, T3, R(SP) + 0xa8);
    store_half(c, R(S5) - 0x4, R(A0));
    MEM_W16(R(S5), (u16)R(T3));
    guest_branch(c, true);
    goto L_800316B8;
L_80030F28:;
    load_signed_half(c, A0, R(T1));
    load_signed_half(c, V0, R(S4) - 0xc);
    load_signed_half(c, V1, R(S4) - 0x4);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S4) - 0x12);
    load_signed_half(c, V0, R(S4) - 0xa);
    load_signed_half(c, A1, R(S4) - 0x2);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S4) - 0x10);
    load_signed_half(c, A1, R(S4) - 0x8);
    load_signed_half(c, A2, R(S4));
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S2, R(V1) - R(A0));
    nc_mult(c, R(S2), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S3, R(V0) - R(V1));
    nc_mult(c, R(S3), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x60, R(A3));
    store_word(c, R(SP) + 0x64, R(T0));
    store_word(c, R(SP) + 0x68, R(T1));
    store_word(c, R(SP) + 0x6c, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x80031014);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x8003101c);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x60);
    load_word(c, T0, R(SP) + 0x64);
    load_word(c, T1, R(SP) + 0x68);
    load_word(c, T2, R(SP) + 0x6c);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_8003109C;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80031068;
    nc_break(c, 0x80031064, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80031068:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80031080;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80031080;
    nc_break(c, 0x8003107c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80031080:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(FP), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_80031188;
L_8003109C:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_800310BC;
    nc_break(c, 0x800310b8, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800310BC:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800310D4;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_800310D4;
    nc_break(c, 0x800310d0, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800310D4:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S2), R(A0));
        if (guest_branch(c, taken))
            goto L_800310E8;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_800310E8:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80031104;
    nc_break(c, 0x80031100, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80031104:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8003111C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8003111C;
    nc_break(c, 0x80031118, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8003111C:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(FP), R(V0));
        if (guest_branch(c, taken))
            goto L_80031134;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_80031134:;
    nc_mult(c, R(S3), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80031154;
    nc_break(c, 0x80031150, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80031154:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8003116C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8003116C;
    nc_break(c, 0x80031168, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8003116C:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_80031180;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_80031180:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_80031188:;
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, V0, 0x24000000);
    set_reg(c, S4, R(S4) + 0x20);
    load_word(c, V1, R(GP) + 0x3dc);
    set_reg(c, T1, R(T1) + 0x20);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(T0), R(V1));
    load_byte(c, V0, R(S6) - 0xd);
    load_word(c, T3, R(SP) + 0x38);
    set_reg(c, V0, R(V0) & 0x2);
    set_reg(c, V0, R(V0) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    set_reg(c, V0, R(T3) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(T0), R(V1));
    load_word(c, V0, R(S6) - 0xc);
    set_reg(c, T2, R(T2) + 0x1);
    store_word(c, R(S5) - 0xe, R(V0));
    load_word(c, V0, R(S6) - 0x8);
    set_reg(c, T0, R(T0) + 0x14);
    store_word(c, R(S5) - 0xa, R(V0));
    load_half(c, V1, R(S6) - 0x4);
    set_reg(c, V0, 0x2);
    store_half(c, R(S5) - 0x2, R(V0));
    load_half(c, T3, R(SP) + 0xa8);
    guest_nop(c);
    store_half(c, R(S5), R(T3));
    store_half(c, R(S5) - 0x6, R(V1));
    load_word(c, T3, R(SP) + 0x40);
    load_word(c, V0, R(S5) - 0xa);
    set_reg(c, V1, R(T3) << 16);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S5) - 0xa, R(V0));
    set_reg(c, V0, (u32)-3);
    store_word(c, R(FP), R(V0));
    load_word_hi(c, V0, 0x8009a73c);
    load_word(c, T3, R(SP) + 0x50);
    set_reg(c, V0, R(V0) + 0x1);
    store_word_at(c, 0x8009a73c, R(V0));
    load_half(c, V0, R(T3));
    set_reg(c, S5, R(S5) + 0x14);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(T3), R(V0));
    load_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(FP) = R(FP) + 0x10;
        if (guest_branch(c, taken))
            goto L_80031284;
    }
    set_address(c, T3, 0x8009457c);
L_80031254:;
    {
        const bool taken = R(T0) == R(T3);
        R(V0) = R(T2);
        if (guest_branch(c, taken))
            goto L_80031730;
    }
    set_reg(c, S5, R(S5) + 0x14);
    set_reg(c, T0, R(T0) + 0x14);
    set_reg(c, S7, R(S7) + 0x10);
    set_reg(c, FP, R(FP) + 0x10);
    set_reg(c, S4, R(S4) + 0x20);
    set_reg(c, T1, R(T1) + 0x20);
    load_half(c, V0, R(S5) - 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(T2) = R(T2) + 0x1;
        if (guest_branch(c, taken))
            goto L_80031254;
    }
L_80031284:;
    load_signed_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(T1), R(V0));
    load_signed_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x12, R(V0));
    load_signed_half(c, V0, R(S6) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x10, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0xc, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0xa, R(V0));
    load_signed_half(c, V0, R(S6) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x8, R(V0));
    load_signed_half(c, V0, R(S6) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x4, R(V0));
    load_signed_half(c, V0, R(S6) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4) - 0x2, R(V0));
    load_signed_half(c, V0, R(S6) + 0x6);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(A3));
    load_half(c, V0, R(V0) + 0x4);
    load_signed_half(c, V1, R(S4) - 0x4);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    store_half(c, R(S4), R(V0));
    load_signed_half(c, A0, R(T1));
    load_signed_half(c, V0, R(S4) - 0xc);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) + R(V1));
    nc_mult(c, R(A0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, A0, R(T3) - R(A0));
    store_half(c, R(SP) + 0x10, R(A0));
    load_signed_half(c, V1, R(S4) - 0x12);
    load_signed_half(c, V0, R(S4) - 0xa);
    load_signed_half(c, A1, R(S4) - 0x2);
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) + R(A1));
    nc_mult(c, R(V1), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) - R(V1));
    store_half(c, R(SP) + 0x12, R(V1));
    load_signed_half(c, V0, R(S4) - 0x10);
    load_signed_half(c, A1, R(S4) - 0x8);
    load_signed_half(c, A2, R(S4));
    load_word(c, T3, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) + R(A2));
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V0, R(T3) - R(V0));
    load_word(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(SP) + 0x14, R(V0));
    load_signed_half(c, A1, R(T3));
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, S1, R(A0) - R(A1));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(V1) << 16);
    load_signed_half(c, A0, R(T3) + 0x2);
    set_reg(c, A1, c->lo);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, S2, R(V1) - R(A0));
    nc_mult(c, R(S2), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    load_signed_half(c, V1, R(T3) + 0x4);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, S3, R(V0) - R(V1));
    nc_mult(c, R(S3), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x60, R(A3));
    store_word(c, R(SP) + 0x64, R(T0));
    store_word(c, R(SP) + 0x68, R(T1));
    store_word(c, R(SP) + 0x6c, R(T2));
    set_reg(c, A0, R(A1) + R(A0));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x800314b0);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x800314b8);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, V1, R(GP) + 0x3f4);
    load_word(c, A3, R(SP) + 0x60);
    load_word(c, T0, R(SP) + 0x64);
    load_word(c, T1, R(SP) + 0x68);
    load_word(c, T2, R(SP) + 0x6c);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(GP) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V1) - R(S0);
        if (guest_branch(c, taken))
            goto L_80031538;
    }
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80031504;
    nc_break(c, 0x80031500, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80031504:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8003151C;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_8003151C;
    nc_break(c, 0x80031518, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8003151C:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_word(c, R(FP), R(V0));
    store_word(c, R(S7) - 0x4, 0);
    MEM_W32(R(S7), 0);
    guest_branch(c, true);
    goto L_80031624;
L_80031538:;
    nc_mult(c, R(S1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_80031558;
    nc_break(c, 0x80031554, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80031558:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80031570;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80031570;
    nc_break(c, 0x8003156c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80031570:;
    set_reg(c, V1, c->lo);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        nc_mult(c, R(S2), R(A0));
        if (guest_branch(c, taken))
            goto L_80031584;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_80031584:;
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_800315A0;
    nc_break(c, 0x8003159c, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800315A0:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800315B8;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_800315B8;
    nc_break(c, 0x800315b4, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800315B8:;
    set_reg(c, A1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) + 0x14);
    {
        const bool taken = (s32)R(A1) >= 0;
        MEM_W32(R(FP), R(V0));
        if (guest_branch(c, taken))
            goto L_800315D0;
    }
    set_reg(c, A1, R(A1) + 0x3);
L_800315D0:;
    nc_mult(c, R(S3), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_div(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(S0) != 0))
        goto L_800315F0;
    nc_break(c, 0x800315ec, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800315F0:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(S0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80031608;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80031608;
    nc_break(c, 0x80031604, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80031608:;
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(A1) >> 2));
    {
        const bool taken = (s32)R(V1) >= 0;
        MEM_W32(R(S7) - 0x4, R(V0));
        if (guest_branch(c, taken))
            goto L_8003161C;
    }
    set_reg(c, V1, R(V1) + 0x3);
L_8003161C:;
    set_reg(c, V0, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S7), R(V0));
L_80031624:;
    set_reg(c, V0, 0x24000000);
    set_reg(c, S7, R(S7) + 0x10);
    load_word(c, V1, R(GP) + 0x3dc);
    set_reg(c, S4, R(S4) + 0x20);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(T0), R(V1));
    load_byte(c, V0, R(S6) - 0xd);
    load_word(c, T3, R(SP) + 0x38);
    set_reg(c, V0, R(V0) & 0x2);
    set_reg(c, V0, R(V0) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    set_reg(c, V0, R(T3) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(T0), R(V1));
    load_word(c, V0, R(S6) - 0xc);
    set_reg(c, T1, R(T1) + 0x20);
    store_word(c, R(S5) - 0xe, R(V0));
    load_half(c, V0, R(S6) - 0x6);
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, R(V0) << 16);
    store_word(c, R(S5) - 0xa, R(V0));
    load_half(c, V1, R(S6) - 0x4);
    set_reg(c, T0, R(T0) + 0x14);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S5) - 0xa, R(V0));
    load_half(c, V1, R(S6));
    set_reg(c, V0, 0x2);
    store_half(c, R(S5) - 0x2, R(V0));
    load_half(c, T3, R(SP) + 0xa8);
    guest_nop(c);
    store_half(c, R(S5), R(T3));
    store_half(c, R(S5) - 0x6, R(V1));
    load_word(c, T3, R(SP) + 0x40);
    load_word(c, V0, R(S5) - 0xa);
    set_reg(c, V1, R(T3) << 16);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S5) - 0xa, R(V0));
L_800316B8:;
    load_word_hi(c, V0, 0x8009a73c);
    load_word(c, T3, R(SP) + 0x50);
    set_reg(c, V0, R(V0) + 0x1);
    store_word_at(c, 0x8009a73c, R(V0));
    load_half(c, V0, R(T3));
    set_reg(c, S5, R(S5) + 0x14);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(T3), R(V0));
    set_reg(c, V0, (u32)-3);
    store_word(c, R(FP), R(V0));
    set_reg(c, FP, R(FP) + 0x10);
    load_word(c, T3, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, T3, R(T3) + 0x2);
    store_word(c, R(SP) + 0x30, R(T3));
    load_word(c, T3, R(SP) + 0x18);
    guest_nop(c);
    load_byte(c, V0, R(T3) + 0x3);
    load_word(c, T3, R(SP) + 0x28);
    guest_nop(c);
    set_reg(c, T3, R(T3) + 0x38);
    store_word(c, R(SP) + 0x28, R(T3));
    load_word(c, T3, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(S6) = R(S6) + 0x38;
        if (guest_branch(c, taken))
            goto L_80030A4C;
    }
L_8003172C:;
    set_reg(c, V0, R(T2));
L_80031730:;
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

bool nc_psx2_80031764(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A0));
    set_reg(c, A0, R(A1));
    set_reg(c, A1, 0x2);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(A2));
    set_reg(c, A2, 0x00800000);
    set_reg(c, A2, R(A2) | 0x8080);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A3));
    set_reg(c, A3, 0);
    store_word(c, R(SP) + 0x20, R(RA));
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80058b9c, 0x800317a0);
    set_reg(c, S0, R(V0));
    if (guest_branch(c, R(S0) == 0))
        goto L_8003184C;
    load_half(c, V0, R(S0) + 0x12);
    load_half(c, V1, R(S3));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(S0) + 0x12, R(V0));
    load_word(c, V0, R(S1));
    guest_nop(c);
    store_half(c, R(S0) + 0x3a, R(V0));
    load_word(c, V0, R(S1));
    MEM_W16(R(S0) + 0x34, (u16)R(V0));
    guest_call(c, 0x8002b5fc, 0x800317d8);
    load_half(c, V1, R(S0) + 0x34);
    set_reg(c, V0, R(V0) & 0xf);
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S0) + 0x34, R(V1));
    set_reg(c, V1, R(V1) << 16);
    load_half(c, V0, R(S2) + 0x54);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80031808;
    set_reg(c, V0, R(V0) + 0x7f);
L_80031808:;
    load_signed_half(c, V1, R(S0) + 0x3a);
    set_reg(c, V0, (u32)((s32)R(V0) >> 7));
    store_half(c, R(S0) + 0x34, R(V0));
    load_half(c, V0, R(S2) + 0x54);
    guest_nop(c);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80031830;
    set_reg(c, V0, R(V0) + 0x7f);
L_80031830:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 7));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x1);
    store_half(c, R(S0) + 0x3a, R(V0));
    load_word(c, A0, R(SP) + 0x38);
    R(A3) = R(S2);
    guest_call(c, 0x8006c2e4, 0x8003184c);
L_8003184C:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80031F1C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x190);
    set_address(c, A0, 0x8009a73c);
    store_word(c, R(SP) + 0x18c, R(RA));
    store_word(c, R(SP) + 0x188, R(FP));
    store_word(c, R(SP) + 0x184, R(S7));
    store_word(c, R(SP) + 0x180, R(S6));
    store_word(c, R(SP) + 0x17c, R(S5));
    store_word(c, R(SP) + 0x178, R(S4));
    store_word(c, R(SP) + 0x174, R(S3));
    store_word(c, R(SP) + 0x170, R(S2));
    store_word(c, R(SP) + 0x16c, R(S1));
    store_word(c, R(SP) + 0x168, R(S0));
    load_word(c, V0, R(A0));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(T0) = R(SP) + 0x80;
        if (guest_branch(c, taken))
            goto L_80032830;
    }
    set_reg(c, T1, R(SP) + 0x40);
    set_reg(c, S6, R(SP) + 0xe4);
    store_word(c, R(SP) + 0x110, R(T0));
    set_reg(c, T0, R(SP) + 0x50);
    store_word(c, R(SP) + 0x120, R(T1));
    set_address(c, T1, 0x8009a6fc);
    store_word(c, R(SP) + 0xf0, 0);
    store_word(c, R(SP) + 0x128, R(T0));
    store_word(c, R(SP) + 0x158, R(T1));
    store_word(c, R(SP) + 0x160, 0);
L_80031F8C:;
    load_word(c, T0, R(SP) + 0x158);
    guest_nop(c);
    load_signed_half(c, T0, R(T0));
    guest_nop(c);
    {
        const bool taken = R(T0) == 0;
        MEM_W32(R(SP) + 0x100, R(T0));
        if (guest_branch(c, taken))
            goto L_80032804;
    }
    set_address(c, S1, 0x800d7668);
    R(A0) = R(S1);
    guest_call(c, 0x8007a3a0, 0x80031fb4);
    R(A0) = R(S1);
    guest_call(c, 0x8007a430, 0x80031fbc);
    set_address(c, T0, 0x8009a6fc);
    set_reg(c, A0, R(T0) - 0x180);
    set_reg(c, A1, R(SP) + 0x94);
    load_word(c, T1, R(SP) + 0xf0);
    set_reg(c, A2, R(SP) + 0xe0);
    set_reg(c, S0, R(T1) << 3);
    R(A0) = R(S0) + R(A0);
    guest_call(c, 0x8007a530, 0x80031fe0);
    set_address(c, T1, 0x8009a5fc);
    set_reg(c, A0, R(S0) + R(T1));
    set_reg(c, S0, R(SP) + 0xa0);
    R(A1) = R(S0);
    guest_call(c, 0x80026394, 0x80031ff8);
    set_reg(c, A0, R(S1));
    load_word(c, A2, R(SP) + 0x110);
    R(A1) = R(S0);
    guest_call(c, 0x8007a0e0, 0x80032008);
    load_word(c, A0, R(SP) + 0x110);
    guest_call(c, 0x8007a3a0, 0x80032014);
    load_word(c, A0, R(SP) + 0x110);
    guest_call(c, 0x8007a430, 0x80032020);
    set_address(c, S4, 0x80091d7c);
    set_address(c, S0, 0x8009a67c);
    load_word(c, T0, R(SP) + 0xf0);
    load_word(c, T1, R(SP) + 0x160);
    set_reg(c, S1, R(T0) << 2);
    set_reg(c, S0, R(S1) + R(S0));
    load_word(c, V0, R(S0));
    set_reg(c, AT, guest_hi(0x8009a71c));
    set_reg(c, AT, R(AT) + R(T1));
    load_half(c, T1, R(AT) + lo(0x8009a71c));
    set_reg(c, V0, R(V0) << 1);
    store_half(c, R(SP) + 0x108, R(T1));
    store_half(c, R(SP) + 0x70, R(V0));
    load_word(c, V0, R(S0));
    set_reg(c, A0, R(SP) + 0x70);
    set_reg(c, V0, R(V0) << 2);
    store_half(c, R(SP) + 0x72, R(V0));
    load_word(c, V0, R(S0));
    set_reg(c, A1, R(SP) + 0xc0);
    set_reg(c, V0, R(V0) << 4);
    MEM_W16(R(SP) + 0x74, (u16)R(V0));
    guest_call(c, 0x80026394, 0x80032080);
    load_word(c, V0, R(S0));
    set_reg(c, AT, guest_hi(0x8009a6bc));
    set_reg(c, AT, R(AT) + R(S1));
    load_word(c, V1, R(AT) + lo(0x8009a6bc));
    set_reg(c, S7, R(S4) + 0x2800);
    store_word(c, R(SP) + 0xf8, 0);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(S0), R(V0));
    load_word(c, T0, R(SP) + 0x100);
    guest_nop(c);
    {
        const bool taken = (s32)R(T0) <= 0;
        R(S5) = R(S4) + 0x6800;
        if (guest_branch(c, taken))
            goto L_80032804;
    }
    set_reg(c, T1, R(SP) + 0x58);
    set_reg(c, T0, R(SP) + 0x68);
    store_word(c, R(SP) + 0x130, R(T1));
    set_reg(c, T1, R(SP) + 0x60);
    store_word(c, R(SP) + 0x138, R(T0));
    set_reg(c, T0, R(SP) + 0xe8);
    set_reg(c, FP, R(SP) + 0xe0);
    set_reg(c, S3, R(S4) + 0x6808);
    set_reg(c, S1, R(S4) + 0x281c);
    set_reg(c, S2, R(S4) + 0xc);
    store_word(c, R(SP) + 0x140, R(T1));
    store_word(c, R(SP) + 0x148, R(T0));
L_800320E0:;
    load_half(c, V0, R(S2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800327D8;
    load_half(c, V0, R(S2) + 0x6);
    load_word(c, T1, R(SP) + 0xf0);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(T1)))
        goto L_800327D8;
    load_signed_half(c, V1, R(S7));
    load_word(c, T0, R(SP) + 0xf8);
    load_half(c, T1, R(SP) + 0x108);
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, A0, R(V1));
    set_reg(c, V0, R(T1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V1) == 0;
        MEM_W32(R(SP) + 0xf8, R(T0));
        if (guest_branch(c, taken))
            goto L_80032164;
    }
    set_address(c, V0, 0x8009a73c);
    store_half(c, R(S2) + 0x4, 0);
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) - 0x1);
    store_word(c, R(V0), R(V1));
    load_word(c, T0, R(SP) + 0x158);
    guest_nop(c);
    load_half(c, V0, R(T0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    MEM_W16(R(T0), (u16)R(V0));
    guest_branch(c, true);
    goto L_800327D8;
L_80032164:;
    load_word(c, V0, R(S5));
    guest_nop(c);
    set_reg(c, V0, R(A0) + R(V0));
    store_half(c, R(S7), R(V0));
    load_word(c, V1, R(S5));
    load_half(c, V0, R(S1) - 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0x14, R(V0));
    load_word(c, V1, R(S5));
    load_half(c, V0, R(S1) - 0xc);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0xc, R(V0));
    load_word(c, V1, R(S5));
    load_half(c, V0, R(S1) - 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0x4, R(V0));
    load_word(c, V1, R(S3) - 0x4);
    load_half(c, V0, R(S1) - 0x1a);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0x1a, R(V0));
    load_word(c, V1, R(S3) - 0x4);
    load_half(c, V0, R(S1) - 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0x12, R(V0));
    load_word(c, V1, R(S3) - 0x4);
    load_half(c, V0, R(S1) - 0xa);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0xa, R(V0));
    load_word(c, V1, R(S3) - 0x4);
    load_half(c, V0, R(S1) - 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0x2, R(V0));
    load_word(c, V1, R(S3));
    load_half(c, V0, R(S1) - 0x18);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0x18, R(V0));
    load_word(c, V1, R(S3));
    load_half(c, V0, R(S1) - 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0x10, R(V0));
    load_word(c, V1, R(S3));
    load_half(c, V0, R(S1) - 0x8);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) - 0x8, R(V0));
    load_word(c, V1, R(S3));
    load_half(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1), R(V0));
    load_word(c, V0, R(S5));
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x3);
    store_word(c, R(S5), R(V0));
    load_half(c, V0, R(S2) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_800322E8;
    load_signed_half(c, V0, R(S7));
    load_signed_half(c, V1, R(S1) - 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(S1) - 0xc);
    load_signed_half(c, A0, R(S1) - 0x4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x38, R(V0));
    load_signed_half(c, V0, R(S1) - 0x1a);
    load_signed_half(c, V1, R(S1) - 0x12);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(S1) - 0xa);
    load_signed_half(c, A0, R(S1) - 0x2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x3a, R(V0));
    load_signed_half(c, V0, R(S1) - 0x18);
    load_signed_half(c, V1, R(S1) - 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(S1) - 0x8);
    load_signed_half(c, A0, R(S1));
    set_reg(c, V0, R(V0) + R(V1));
    R(V0) = R(V0) + R(A0);
    guest_branch(c, true);
    goto L_80032340;
L_800322E8:;
    load_signed_half(c, V0, R(S7));
    load_signed_half(c, A0, R(S1) - 0x14);
    load_signed_half(c, V1, R(S1) - 0xc);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x38, R(V0));
    load_signed_half(c, V0, R(S1) - 0x1a);
    load_signed_half(c, A0, R(S1) - 0x12);
    load_signed_half(c, V1, R(S1) - 0xa);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x3a, R(V0));
    load_signed_half(c, V0, R(S1) - 0x18);
    load_signed_half(c, A0, R(S1) - 0x10);
    load_signed_half(c, V1, R(S1) - 0x8);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + R(V1));
L_80032340:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x3c, R(V0));
    set_reg(c, S0, R(SP) + 0xc0);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x80032354);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8003235c);
    load_half(c, V0, R(S7));
    load_half(c, V1, R(SP) + 0x38);
    set_reg(c, A0, R(SP) + 0x30);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(SP) + 0x30, R(V0));
    load_half(c, V0, R(S1) - 0x1a);
    load_half(c, V1, R(SP) + 0x3a);
    set_reg(c, A2, R(S6));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(SP) + 0x32, R(V0));
    load_half(c, V0, R(S1) - 0x18);
    load_half(c, V1, R(SP) + 0x3c);
    load_word(c, A1, R(SP) + 0x120);
    set_reg(c, V0, R(V0) - R(V1));
    MEM_W16(R(SP) + 0x34, (u16)R(V0));
    guest_call(c, 0x8007a530, 0x8003239c);
    load_word(c, V0, R(SP) + 0x40);
    load_half(c, A1, R(SP) + 0x38);
    load_half(c, A2, R(SP) + 0x3a);
    load_word(c, V1, R(SP) + 0x48);
    load_half(c, A3, R(SP) + 0x3c);
    set_reg(c, V0, R(A1) + R(V0));
    store_half(c, R(SP) + 0x50, R(V0));
    load_word(c, V0, R(SP) + 0x44);
    set_reg(c, V1, R(A3) + R(V1));
    store_half(c, R(SP) + 0x54, R(V1));
    set_reg(c, V0, R(A2) + R(V0));
    store_half(c, R(SP) + 0x52, R(V0));
    load_half(c, V0, R(S1) - 0x14);
    set_reg(c, A0, R(SP) + 0x30);
    set_reg(c, V0, R(V0) - R(A1));
    store_half(c, R(SP) + 0x30, R(V0));
    load_half(c, V0, R(S1) - 0x12);
    load_word(c, A1, R(SP) + 0x120);
    set_reg(c, V0, R(V0) - R(A2));
    store_half(c, R(SP) + 0x32, R(V0));
    load_half(c, V0, R(S1) - 0x10);
    set_reg(c, A2, R(S6));
    set_reg(c, V0, R(V0) - R(A3));
    MEM_W16(R(SP) + 0x34, (u16)R(V0));
    guest_call(c, 0x8007a530, 0x80032400);
    load_word(c, V0, R(SP) + 0x40);
    load_half(c, A1, R(SP) + 0x38);
    load_half(c, A2, R(SP) + 0x3a);
    load_word(c, V1, R(SP) + 0x48);
    load_half(c, A3, R(SP) + 0x3c);
    set_reg(c, V0, R(A1) + R(V0));
    store_half(c, R(SP) + 0x58, R(V0));
    load_word(c, V0, R(SP) + 0x44);
    set_reg(c, V1, R(A3) + R(V1));
    store_half(c, R(SP) + 0x5c, R(V1));
    set_reg(c, V0, R(A2) + R(V0));
    store_half(c, R(SP) + 0x5a, R(V0));
    load_half(c, V0, R(S1) - 0xc);
    set_reg(c, A0, R(SP) + 0x30);
    set_reg(c, V0, R(V0) - R(A1));
    store_half(c, R(SP) + 0x30, R(V0));
    load_half(c, V0, R(S1) - 0xa);
    load_word(c, A1, R(SP) + 0x120);
    set_reg(c, V0, R(V0) - R(A2));
    store_half(c, R(SP) + 0x32, R(V0));
    load_half(c, V0, R(S1) - 0x8);
    set_reg(c, A2, R(S6));
    set_reg(c, V0, R(V0) - R(A3));
    MEM_W16(R(SP) + 0x34, (u16)R(V0));
    guest_call(c, 0x8007a530, 0x80032464);
    load_word(c, V0, R(SP) + 0x40);
    load_half(c, A1, R(SP) + 0x38);
    load_half(c, A2, R(SP) + 0x3a);
    load_word(c, V1, R(SP) + 0x48);
    load_half(c, A3, R(SP) + 0x3c);
    set_reg(c, V0, R(A1) + R(V0));
    store_half(c, R(SP) + 0x60, R(V0));
    load_word(c, V0, R(SP) + 0x44);
    set_reg(c, V1, R(A3) + R(V1));
    store_half(c, R(SP) + 0x64, R(V1));
    set_reg(c, V0, R(A2) + R(V0));
    store_half(c, R(SP) + 0x62, R(V0));
    load_half(c, V0, R(S1) - 0x4);
    set_reg(c, A0, R(SP) + 0x30);
    set_reg(c, V0, R(V0) - R(A1));
    store_half(c, R(SP) + 0x30, R(V0));
    load_half(c, V0, R(S1) - 0x2);
    load_word(c, A1, R(SP) + 0x120);
    set_reg(c, V0, R(V0) - R(A2));
    store_half(c, R(SP) + 0x32, R(V0));
    load_half(c, V0, R(S1));
    set_reg(c, A2, R(S6));
    set_reg(c, V0, R(V0) - R(A3));
    MEM_W16(R(SP) + 0x34, (u16)R(V0));
    guest_call(c, 0x8007a530, 0x800324c8);
    load_word(c, V1, R(SP) + 0x40);
    load_half(c, V0, R(SP) + 0x38);
    load_word(c, A0, R(SP) + 0x110);
    load_word(c, A1, R(SP) + 0x44);
    load_word(c, A2, R(SP) + 0x48);
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(SP) + 0x68, R(V0));
    load_half(c, V0, R(SP) + 0x3a);
    load_half(c, V1, R(SP) + 0x3c);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V1, R(V1) + R(A2));
    store_half(c, R(SP) + 0x6a, R(V0));
    MEM_W16(R(SP) + 0x6c, (u16)R(V1));
    guest_call(c, 0x8007a3a0, 0x80032500);
    load_word(c, A0, R(SP) + 0x110);
    guest_call(c, 0x8007a430, 0x8003250c);
    load_half(c, V0, R(S2) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_800326C0;
    load_word(c, A0, R(SP) + 0x128);
    load_word(c, A1, R(SP) + 0x130);
    load_word(c, A2, R(SP) + 0x138);
    load_word_hi(c, V1, 0x8008f120);
    load_word(c, A3, R(SP) + 0x140);
    load_word(c, T1, R(SP) + 0x148);
    store_word(c, R(SP) + 0x20, R(S6));
    store_word(c, R(SP) + 0x28, R(FP));
    set_reg(c, V0, R(V1) + 0x8);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, R(V1) + 0x10);
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(V1) + 0x18);
    set_reg(c, V1, R(V1) + 0x20);
    store_word(c, R(SP) + 0x24, R(T1));
    store_word(c, R(SP) + 0x18, R(V0));
    MEM_W32(R(SP) + 0x1c, R(V1));
    guest_call(c, 0x8007a6a0, 0x8003256c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x200;
        if (guest_branch(c, taken))
            goto L_800325C8;
    }
    load_word_hi(c, V1, 0x8008f040);
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_800327D8;
    load_word(c, V1, R(SP) + 0xe8);
    load_word_hi(c, A1, 0x8008f120);
    load_word(c, V0, R(S2) - 0x8);
    set_reg(c, V1, R(V1) & 0x7ff);
    store_word(c, R(SP) + 0xe8, R(V1));
    store_word(c, R(A1) + 0xc, R(V0));
    load_word(c, V0, R(S2) - 0x4);
    guest_nop(c);
    store_word(c, R(A1) + 0x14, R(V0));
    load_half(c, V0, R(S2) + 0x2);
    guest_nop(c);
    store_half(c, R(A1) + 0x24, R(V0));
    load_half(c, V0, R(S2));
    MEM_W16(R(A1) + 0x1c, (u16)R(V0));
    guest_branch(c, true);
    goto L_80032670;
L_800325C8:;
    load_word(c, A0, R(SP) + 0x130);
    load_word(c, A1, R(SP) + 0x128);
    load_word(c, A2, R(SP) + 0x140);
    load_word_hi(c, V1, 0x8008f120);
    load_word(c, A3, R(SP) + 0x138);
    load_word(c, T0, R(SP) + 0x148);
    store_word(c, R(SP) + 0x20, R(S6));
    store_word(c, R(SP) + 0x28, R(FP));
    set_reg(c, V0, R(V1) + 0x10);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, R(V1) + 0x8);
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(V1) + 0x20);
    set_reg(c, V1, R(V1) + 0x18);
    store_word(c, R(SP) + 0x24, R(T0));
    store_word(c, R(SP) + 0x18, R(V0));
    MEM_W32(R(SP) + 0x1c, R(V1));
    guest_call(c, 0x8007a6a0, 0x80032614);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x200;
        if (guest_branch(c, taken))
            goto L_800327D8;
    }
    load_word_hi(c, V1, 0x8008f040);
    guest_nop(c);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_800327D8;
    load_word(c, V1, R(SP) + 0xe8);
    load_word_hi(c, A1, 0x8008f120);
    load_word(c, V0, R(S2) - 0x8);
    set_reg(c, V1, R(V1) & 0x7ff);
    store_word(c, R(SP) + 0xe8, R(V1));
    store_word(c, R(A1) + 0xc, R(V0));
    load_word(c, V0, R(S2) - 0x4);
    guest_nop(c);
    store_word(c, R(A1) + 0x14, R(V0));
    load_half(c, V0, R(S2));
    guest_nop(c);
    store_half(c, R(A1) + 0x24, R(V0));
    load_half(c, V0, R(S2) + 0x2);
    guest_nop(c);
    store_half(c, R(A1) + 0x1c, R(V0));
L_80032670:;
    load_word(c, V0, R(S4));
    guest_nop(c);
    store_word(c, R(A1) + 0x4, R(V0));
    load_word_hi(c, A0, 0x8008f05c);
    set_reg(c, V1, R(V1) << 2);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800752e0, 0x80032690);
    load_word_hi(c, V0, 0x8008f120);
    load_word_hi(c, V1, 0x8008f040);
    set_reg(c, V0, R(V0) + 0x28);
    set_reg(c, V1, R(V1) + 0x1);
    store_word_at(c, 0x8008f120, R(V0));
    store_word_at(c, 0x8008f040, R(V1));
    R(S2) = R(S2) + 0x14;
    guest_branch(c, true);
    goto L_800327DC;
L_800326C0:;
    load_word(c, A0, R(SP) + 0x128);
    load_word(c, A1, R(SP) + 0x130);
    load_word_hi(c, V1, 0x8008f11c);
    load_word(c, A2, R(SP) + 0x140);
    load_word(c, T1, R(SP) + 0x148);
    store_word(c, R(SP) + 0x18, R(S6));
    store_word(c, R(SP) + 0x20, R(FP));
    set_reg(c, A3, R(V1) + 0x8);
    set_reg(c, V0, R(V1) + 0x10);
    set_reg(c, V1, R(V1) + 0x18);
    store_word(c, R(SP) + 0x1c, R(T1));
    store_word(c, R(SP) + 0x10, R(V0));
    MEM_W32(R(SP) + 0x14, R(V1));
    guest_call(c, 0x8007a610, 0x800326fc);
    if (guest_branch(c, (s32)R(V0) > 0))
        goto L_80032748;
    load_word(c, A0, R(SP) + 0x128);
    load_word(c, A1, R(SP) + 0x140);
    load_word_hi(c, V1, 0x8008f11c);
    load_word(c, A2, R(SP) + 0x130);
    load_word(c, T0, R(SP) + 0x148);
    store_word(c, R(SP) + 0x18, R(S6));
    store_word(c, R(SP) + 0x20, R(FP));
    set_reg(c, A3, R(V1) + 0x8);
    set_reg(c, V0, R(V1) + 0x18);
    set_reg(c, V1, R(V1) + 0x10);
    store_word(c, R(SP) + 0x1c, R(T0));
    store_word(c, R(SP) + 0x10, R(V0));
    MEM_W32(R(SP) + 0x14, R(V1));
    guest_call(c, 0x8007a610, 0x80032740);
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800327D8;
L_80032748:;
    load_word_hi(c, V1, 0x8008f03c);
    set_reg(c, V0, 0x400);
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_800327D8;
    load_word(c, V1, R(SP) + 0xe8);
    load_word_hi(c, A1, 0x8008f11c);
    load_word(c, V0, R(S2) - 0x8);
    set_reg(c, V1, R(V1) & 0x7ff);
    store_word(c, R(SP) + 0xe8, R(V1));
    store_word(c, R(A1) + 0xc, R(V0));
    load_word(c, V0, R(S2) - 0x4);
    guest_nop(c);
    store_word(c, R(A1) + 0x14, R(V0));
    load_half(c, V0, R(S2));
    guest_nop(c);
    store_half(c, R(A1) + 0x1c, R(V0));
    load_word(c, V0, R(S4));
    guest_nop(c);
    store_word(c, R(A1) + 0x4, R(V0));
    load_word_hi(c, A0, 0x8008f05c);
    set_reg(c, V1, R(V1) << 2);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800752e0, 0x800327b0);
    load_word_hi(c, V0, 0x8008f11c);
    load_word_hi(c, V1, 0x8008f03c);
    set_reg(c, V0, R(V0) + 0x20);
    set_reg(c, V1, R(V1) + 0x1);
    store_word_at(c, 0x8008f11c, R(V0));
    store_word_at(c, 0x8008f03c, R(V1));
L_800327D8:;
    set_reg(c, S2, R(S2) + 0x14);
L_800327DC:;
    set_reg(c, S4, R(S4) + 0x14);
    set_reg(c, S1, R(S1) + 0x20);
    set_reg(c, S7, R(S7) + 0x20);
    set_reg(c, S3, R(S3) + 0x10);
    load_word(c, T1, R(SP) + 0xf8);
    load_word(c, T0, R(SP) + 0x100);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T1) < (s32)R(T0));
    {
        const bool taken = R(V0) != 0;
        R(S5) = R(S5) + 0x10;
        if (guest_branch(c, taken))
            goto L_800320E0;
    }
L_80032804:;
    load_word(c, T1, R(SP) + 0x158);
    load_word(c, T0, R(SP) + 0x160);
    set_reg(c, T1, R(T1) + 0x2);
    store_word(c, R(SP) + 0x158, R(T1));
    load_word(c, T1, R(SP) + 0xf0);
    set_reg(c, T0, R(T0) + 0x2);
    store_word(c, R(SP) + 0x160, R(T0));
    set_reg(c, T1, R(T1) + 0x1);
    set_reg(c, V0, (s32)R(T1) < 16);
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0xf0, R(T1));
        if (guest_branch(c, taken))
            goto L_80031F8C;
    }
L_80032830:;
    load_word(c, RA, R(SP) + 0x18c);
    load_word(c, FP, R(SP) + 0x188);
    load_word(c, S7, R(SP) + 0x184);
    load_word(c, S6, R(SP) + 0x180);
    load_word(c, S5, R(SP) + 0x17c);
    load_word(c, S4, R(SP) + 0x178);
    load_word(c, S3, R(SP) + 0x174);
    load_word(c, S2, R(SP) + 0x170);
    load_word(c, S1, R(SP) + 0x16c);
    load_word(c, S0, R(SP) + 0x168);
    set_reg(c, SP, R(SP) + 0x190);
    guest_return(c);
    return true;
}

bool nc_psx2_80032890(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A2));
    store_word(c, R(SP) + 0x1c, R(RA));
    MEM_W32(R(SP) + 0x18, R(S2));
    guest_call(c, 0x800472d8, 0x800328b0);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, S2, (u32)((s32)R(V0) >> 16));
    R(S2) = R(S2) - 0x4000;
    guest_call(c, 0x8002b5fc, 0x800328c0);
    set_reg(c, V1, 0xfff10000);
    set_reg(c, V1, R(S2) + R(V1));
    set_reg(c, V0, R(V0) & 0x1f);
    set_reg(c, V0, R(V0) << 16);
    R(S2) = R(V1) + R(V0);
    guest_call(c, 0x8002b5fc, 0x800328d8);
    set_reg(c, V0, R(V0) & 0x7);
    set_reg(c, S0, R(S0) + R(V0));
    set_reg(c, A0, R(S2));
    MEM_W16(R(S1) + 0x32, (u16)R(S2));
    guest_call(c, 0x8003531c, 0x800328ec);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S2));
    set_reg(c, A3, c->lo);
    set_reg(c, V0, (u32)((s32)R(A3) >> 14));
    MEM_W16(R(S1) + 0x20, (u16)R(V0));
    guest_call(c, 0x80035338, 0x8003290c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    set_reg(c, V0, (u32)((s32)R(A3) >> 14));
    store_half(c, R(S1) + 0x24, R(V0));
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80032940(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_address(c, V1, 0x800ca320);
    set_reg(c, A0, 0x3f);
L_80032954:;
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) - 0x1;
        if (guest_branch(c, taken))
            goto L_80032970;
    }
    store_word(c, R(V1) + 0xc, 0);
    R(V0) = R(V1);
    guest_branch(c, true);
    goto L_80032988;
L_80032970:;
    {
        const bool taken = (s32)R(A0) >= 0;
        R(V1) = R(V1) - 0x44;
        if (guest_branch(c, taken))
            goto L_80032954;
    }
    guest_call(c, 0x80032864, 0x80032980);
    set_address(c, V0, 0x800c9264);
L_80032988:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80032998(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x20, R(S4));
    set_reg(c, S4, R(A2));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A3));
    store_word(c, R(SP) + 0x24, R(RA));
    MEM_W32(R(SP) + 0x18, R(S2));
    guest_call(c, 0x80032940, 0x800329c8);
    load_half(c, V1, R(S0));
    set_reg(c, S2, R(V0));
    store_half(c, R(S2) + 0x10, R(V1));
    load_half(c, V0, R(S0) + 0x2);
    guest_nop(c);
    store_half(c, R(S2) + 0x12, R(V0));
    store_half(c, R(S2) + 0x38, R(V0));
    load_half(c, V0, R(S0) + 0x4);
    set_reg(c, S1, R(S1) - 0x1);
    store_half(c, R(S2) + 0x14, R(V0));
    set_reg(c, V0, R(S1) < 0xcu);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) << 2;
        if (guest_branch(c, taken))
            goto L_80032D9C;
    }
    set_reg(c, AT, guest_hi(0x80018508));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) + lo(0x80018508));
    guest_nop(c);
    {
        const u32 target = R(V0);
        guest_branch(c, true);
        switch (target) {
        case 0x80032a14u:
            goto L_80032A14;
        case 0x80032a84u:
            goto L_80032A84;
        case 0x80032af4u:
            goto L_80032AF4;
        case 0x80032b6cu:
            goto L_80032B6C;
        case 0x80032bdcu:
            goto L_80032BDC;
        case 0x80032c4cu:
            goto L_80032C4C;
        case 0x80032cbcu:
            goto L_80032CBC;
        case 0x80032d24u:
            goto L_80032D24;
        case 0x80032d9cu:
            goto L_80032D9C;
        default:
            nc_jump(c, target);
            return true;
        }
    }
L_80032A14:;
    load_word_hi(c, V0, 0x800cf720);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S2) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_80032D9C;
    }
    load_word(c, A0, R(V0) + 0x4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, 0x80032a34);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, 0x18);
    store_half(c, R(S2) + 0x6, R(V0));
    set_reg(c, V0, 0x7);
    store_half(c, R(S2), R(V0));
    set_reg(c, V0, 0x8);
    store_half(c, R(S2) + 0x2, R(V0));
    MEM_W32(R(S2) + 0x40, R(S4));
    guest_call(c, 0x80032890, 0x80032a5c);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, V0, 0x100);
    store_half(c, R(S2) + 0x2c, R(V0));
    store_half(c, R(S2) + 0x2a, R(V0));
    store_half(c, R(S2) + 0x28, R(V0));
    set_reg(c, V0, 0x18);
    store_half(c, R(S2) + 0x22, 0);
    MEM_W32(R(S2) + 0x3c, 0);
    guest_branch(c, true);
    goto L_80032D90;
L_80032A84:;
    load_word_hi(c, V0, 0x800cf6f4);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S2) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_80032D9C;
    }
    load_word(c, A0, R(V0) + 0x4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, 0x80032aa4);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, 0x18);
    store_half(c, R(S2) + 0x6, R(V0));
    set_reg(c, V0, 0x7);
    store_half(c, R(S2), R(V0));
    set_reg(c, V0, 0x1);
    store_half(c, R(S2) + 0x2, R(V0));
    MEM_W32(R(S2) + 0x40, R(S4));
    guest_call(c, 0x80032890, 0x80032acc);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, V0, 0x100);
    store_half(c, R(S2) + 0x2c, R(V0));
    store_half(c, R(S2) + 0x2a, R(V0));
    store_half(c, R(S2) + 0x28, R(V0));
    set_reg(c, V0, 0x18);
    store_half(c, R(S2) + 0x22, 0);
    MEM_W32(R(S2) + 0x3c, 0);
    guest_branch(c, true);
    goto L_80032D90;
L_80032AF4:;
    load_word_hi(c, V0, 0x800cf6f8);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S2) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_80032D9C;
    }
    load_word(c, A0, R(V0) + 0x4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, 0x80032b14);
    set_reg(c, V1, 0x00800000);
    set_reg(c, V1, R(V1) | 0x8080);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, 0x18);
    store_half(c, R(S2) + 0x6, R(V0));
    set_reg(c, V0, 0xf);
    store_half(c, R(S2) + 0x2, 0);
    store_word(c, R(S2) + 0x40, R(V1));
    MEM_W16(R(S2), (u16)R(V0));
    guest_call(c, 0x80032890, 0x80032b40);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, V1, 0x10);
    set_reg(c, V0, 0x100);
    store_half(c, R(S2) + 0x22, R(V1));
    store_half(c, R(S2) + 0x2c, R(V0));
    store_half(c, R(S2) + 0x2a, R(V0));
    store_half(c, R(S2) + 0x28, R(V0));
    store_word(c, R(S2) + 0x3c, 0);
    MEM_W16(R(S2) + 0x30, (u16)R(V1));
    guest_branch(c, true);
    goto L_80032D94;
L_80032B6C:;
    load_word_hi(c, V0, 0x800cf6fc);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S2) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_80032D9C;
    }
    load_word(c, A0, R(V0) + 0x4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, 0x80032b8c);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, 0x18);
    store_half(c, R(S2) + 0x6, R(V0));
    set_reg(c, V0, 0x2);
    store_half(c, R(S2) + 0x2, R(V0));
    set_reg(c, V0, 0x7);
    store_word(c, R(S2) + 0x40, R(S4));
    MEM_W16(R(S2), (u16)R(V0));
    guest_call(c, 0x80032890, 0x80032bb4);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, V0, 0x100);
    store_half(c, R(S2) + 0x2c, R(V0));
    store_half(c, R(S2) + 0x2a, R(V0));
    store_half(c, R(S2) + 0x28, R(V0));
    set_reg(c, V0, 0x18);
    store_half(c, R(S2) + 0x22, 0);
    MEM_W32(R(S2) + 0x3c, 0);
    guest_branch(c, true);
    goto L_80032D90;
L_80032BDC:;
    load_word_hi(c, V0, 0x800cf700);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S2) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_80032D9C;
    }
    load_word(c, A0, R(V0) + 0x4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, 0x80032bfc);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, 0x18);
    store_half(c, R(S2) + 0x6, R(V0));
    set_reg(c, V0, 0x5);
    store_half(c, R(S2) + 0x2, R(V0));
    set_reg(c, V0, 0x7);
    store_word(c, R(S2) + 0x40, R(S4));
    MEM_W16(R(S2), (u16)R(V0));
    guest_call(c, 0x80032890, 0x80032c24);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, V0, 0x100);
    store_half(c, R(S2) + 0x2c, R(V0));
    store_half(c, R(S2) + 0x2a, R(V0));
    store_half(c, R(S2) + 0x28, R(V0));
    set_reg(c, V0, 0x18);
    store_half(c, R(S2) + 0x22, 0);
    MEM_W32(R(S2) + 0x3c, 0);
    guest_branch(c, true);
    goto L_80032D90;
L_80032C4C:;
    load_word_hi(c, V0, 0x800cf704);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S2) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_80032D9C;
    }
    load_word(c, A0, R(V0) + 0x4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, 0x80032c6c);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, 0x18);
    store_half(c, R(S2) + 0x6, R(V0));
    set_reg(c, V0, 0x3);
    store_half(c, R(S2) + 0x2, R(V0));
    set_reg(c, V0, 0x7);
    store_word(c, R(S2) + 0x40, R(S4));
    MEM_W16(R(S2), (u16)R(V0));
    guest_call(c, 0x80032890, 0x80032c94);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, V0, 0x100);
    store_half(c, R(S2) + 0x2c, R(V0));
    store_half(c, R(S2) + 0x2a, R(V0));
    store_half(c, R(S2) + 0x28, R(V0));
    set_reg(c, V0, 0x18);
    store_half(c, R(S2) + 0x22, 0);
    MEM_W32(R(S2) + 0x3c, 0);
    guest_branch(c, true);
    goto L_80032D90;
L_80032CBC:;
    load_word_hi(c, V0, 0x800cf708);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S2) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_80032D9C;
    }
    load_word(c, A0, R(V0) + 0x4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, 0x80032cdc);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, 0x18);
    store_half(c, R(S2) + 0x6, R(V0));
    set_reg(c, V0, 0x4);
    store_half(c, R(S2) + 0x2, R(V0));
    set_reg(c, V0, 0x7);
    store_word(c, R(S2) + 0x40, R(S4));
    MEM_W16(R(S2), (u16)R(V0));
    guest_call(c, 0x80032890, 0x80032d04);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, V0, 0x100);
    store_half(c, R(S2) + 0x22, 0);
    store_half(c, R(S2) + 0x2c, R(V0));
    store_half(c, R(S2) + 0x2a, R(V0));
    MEM_W16(R(S2) + 0x28, (u16)R(V0));
    guest_branch(c, true);
    goto L_80032D94;
L_80032D24:;
    load_word_hi(c, V0, 0x800cf70c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S2) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_80032D9C;
    }
    load_word(c, A0, R(V0) + 0x4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, 0x80032d44);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, A2, 0x18);
    store_half(c, R(S2) + 0x6, R(V0));
    set_reg(c, V0, 0x7);
    store_half(c, R(S2) + 0x2, R(V0));
    store_word(c, R(S2) + 0x40, R(S4));
    MEM_W16(R(S2), (u16)R(V0));
    guest_call(c, 0x80032890, 0x80032d68);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S2));
    set_reg(c, V0, 0x100);
    store_half(c, R(S2) + 0x2c, R(V0));
    store_half(c, R(S2) + 0x2a, R(V0));
    store_half(c, R(S2) + 0x28, R(V0));
    set_reg(c, V0, 0x8);
    store_word(c, R(S2) + 0x3c, R(V0));
    set_reg(c, V0, 0x18);
    store_half(c, R(S2) + 0x22, 0);
L_80032D90:;
    store_half(c, R(S2) + 0x30, R(V0));
L_80032D94:;
    guest_call(c, 0x80032f88, 0x80032d9c);
L_80032D9C:;
    if (guest_branch(c, R(S3) == 0))
        goto L_80032DF0;
    load_word(c, V0, R(S3) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80032DCC;
    load_half(c, V0, R(S2));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x400);
    MEM_W16(R(S2), (u16)R(V0));
    guest_branch(c, true);
    goto L_80032DF0;
L_80032DCC:;
    load_half(c, V0, R(S2) + 0x20);
    load_half(c, V1, R(S2) + 0x24);
    set_reg(c, V0, R(V0) << 2);
    store_half(c, R(S2) + 0x20, R(V0));
    load_half(c, V0, R(S2) + 0x22);
    set_reg(c, V1, R(V1) << 2);
    store_half(c, R(S2) + 0x24, R(V1));
    set_reg(c, V0, R(V0) << 2);
    store_half(c, R(S2) + 0x22, R(V0));
L_80032DF0:;
    load_word(c, RA, R(SP) + 0x24);
    load_word(c, S4, R(SP) + 0x20);
    load_word(c, S3, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80032E14(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(RA));
    load_half(c, V0, R(S0) + 0x2a);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0xc8);
    store_half(c, R(S0) + 0x2a, R(V0));
    load_signed_half(c, A0, R(S0) + 0x2a);
    store_half(c, R(S0) + 0x2c, R(V0));
    set_reg(c, V0, (s32)R(A0) < 6000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x5;
        if (guest_branch(c, taken))
            goto L_80032E50;
    }
    MEM_W16(R(S0), (u16)0);
    guest_branch(c, true);
    goto L_80032F74;
L_80032E50:;
    load_signed_half(c, V1, R(S0) + 0x2);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = (s32)R(A0) < 1200;
        if (guest_branch(c, taken))
            goto L_80032E9C;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) + 0xc8;
        if (guest_branch(c, taken))
            goto L_80032E9C;
    }
    set_reg(c, V0, (s32)R(V0) < 1201);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0) + 0x10;
        if (guest_branch(c, taken))
            goto L_80032E9C;
    }
    set_reg(c, A1, 0x6);
    load_word(c, A2, R(S0) + 0x40);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x80032e84);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    set_reg(c, A0, guest_hi(0x800d7c48));
    load_signed_half(c, A0, 0x800d7c48);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80032e9c);
L_80032E9C:;
    load_signed_half(c, V0, R(S0) + 0x28);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 3001);
    {
        const bool taken = R(V0) != 0;
        R(A1) = 0x00800000;
        if (guest_branch(c, taken))
            goto L_80032F28;
    }
    set_reg(c, A0, 0x51eb0000);
    load_half(c, V0, R(S0) + 0x2a);
    set_reg(c, A0, R(A0) | 0x851f);
    set_reg(c, V0, R(V0) - 0xbb8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T0, c->hi);
    set_reg(c, V1, (u32)((s32)R(T0) >> 6));
    set_reg(c, A0, R(V1) - R(V0));
    load_signed_half(c, V1, R(S0) + 0x2);
    set_reg(c, V0, 0x3);
    {
        const bool taken = R(V1) != R(V0);
        MEM_W16(R(S0) + 0x6, (u16)R(A0));
        if (guest_branch(c, taken))
            goto L_80032F08;
    }
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 15));
    set_reg(c, AT, guest_hi(0x800cf750));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) + lo(0x800cf750));
    MEM_W16(R(S0) + 0x6, (u16)R(V0));
    guest_branch(c, true);
    goto L_80032F28;
L_80032F08:;
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 15));
    set_reg(c, AT, guest_hi(0x800cf730));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) + lo(0x800cf730));
    guest_nop(c);
    store_half(c, R(S0) + 0x6, R(V0));
    set_reg(c, A1, 0x00800000);
L_80032F28:;
    set_reg(c, V0, 0x400);
    store_half(c, R(S0) + 0x18, 0);
    set_reg(c, V1, guest_hi(0x800d763a));
    load_half(c, V1, 0x800d763a);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(S0) + 0x1a, R(V0));
    load_word(c, V0, R(A0) + 0x4);
    set_reg(c, A1, R(A1) | 0x20);
    set_reg(c, V0, R(V0) & R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x800;
        if (guest_branch(c, taken))
            goto L_80032F5C;
    }
    set_reg(c, V0, 0xc00);
L_80032F5C:;
    store_half(c, R(S0) + 0x1c, R(V0));
    load_word_hi(c, A1, 0x8008f104);
    load_word(c, A2, R(S0) + 0x40);
    R(A0) = R(S0);
    guest_call(c, 0x8005a25c, 0x80032f74);
L_80032F74:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_800330B4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, A0, R(S0) + 0x10);
    set_reg(c, A1, 0x3);
    set_reg(c, A3, 0);
    store_word(c, R(SP) + 0x14, R(RA));
    load_half(c, V0, R(S0) + 0x12);
    load_word(c, A2, R(S0) + 0x40);
    set_reg(c, V0, R(V0) + 0x8);
    MEM_W16(R(S0) + 0x12, (u16)R(V0));
    guest_call(c, 0x80058b9c, 0x800330e4);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    set_reg(c, A0, guest_hi(0x800d7c56));
    load_signed_half(c, A0, 0x800d7c56);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x800330fc);
    store_half(c, R(S0), 0);
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80033114(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, A0, R(S0) + 0x10);
    set_reg(c, A1, 0x4);
    set_reg(c, A3, 0);
    store_word(c, R(SP) + 0x14, R(RA));
    load_half(c, V0, R(S0) + 0x12);
    load_word(c, A2, R(S0) + 0x40);
    set_reg(c, V0, R(V0) + 0x20);
    MEM_W16(R(S0) + 0x12, (u16)R(V0));
    guest_call(c, 0x80058b9c, 0x80033144);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    set_reg(c, A0, guest_hi(0x800d7c56));
    load_signed_half(c, A0, 0x800d7c56);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8003315c);
    store_half(c, R(S0), 0);
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80033174(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x2c, R(RA));
    load_signed_half(c, V1, R(S0) + 0x2);
    set_reg(c, V0, 0x7);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x8;
        if (guest_branch(c, taken))
            goto L_800334C0;
    }
    load_word(c, V1, R(S0) + 0x3c);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800332B0;
    load_signed_half(c, V1, R(S0) + 0x10);
    set_reg(c, V0, guest_hi(0x800d7630));
    load_signed_half(c, V0, 0x800d7630);
    guest_nop(c);
    set_reg(c, V1, R(V1) + R(V0));
    nc_mult(c, R(V1), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V1, R(S0) + 0x14);
    set_reg(c, V0, guest_hi(0x800d7634));
    load_signed_half(c, V0, 0x800d7634);
    set_reg(c, A0, c->lo);
    set_reg(c, A1, R(V1) + R(V0));
    guest_nop(c);
    nc_mult(c, R(A1), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x800331e4);
    set_reg(c, A0, R(V0));
    set_reg(c, V0, (s32)R(A0) < 500);
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x1;
        if (guest_branch(c, taken))
            goto L_80033214;
    }
    set_reg(c, V1, 0x51eb0000);
    set_reg(c, V1, R(V1) | 0x851f);
    set_reg(c, V0, R(A0) - 0x190);
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T1, c->hi);
    set_reg(c, V1, (u32)((s32)R(T1) >> 5));
    set_reg(c, V1, R(V1) - R(V0));
L_80033214:;
    set_reg(c, A1, 0x2fff);
    nc_div(c, R(A1), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V1) != 0))
        goto L_80033228;
    nc_break(c, 0x80033224, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80033228:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(V1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80033240;
    }
    if (guest_branch(c, R(A1) != R(AT)))
        goto L_80033240;
    nc_break(c, 0x8003323c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80033240:;
    set_reg(c, A1, c->lo);
    set_reg(c, A2, 0x2);
    set_reg(c, A0, guest_hi(0x800d7c4a));
    load_signed_half(c, A0, 0x800d7c4a);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80033258);
    guest_call(c, 0x8002b5fc, 0x80033260);
    set_reg(c, A0, R(S0) + 0x10);
    set_reg(c, A1, 0x9);
    set_reg(c, V0, R(V0) & 0x3f);
    load_word(c, A2, R(S0) + 0x40);
    R(A3) = R(V0) | 0x100;
    guest_call(c, 0x80058b9c, 0x80033278);
    load_half(c, V0, R(S0) + 0x10);
    set_reg(c, A0, R(SP) + 0x20);
    store_half(c, R(SP) + 0x20, R(V0));
    load_half(c, V0, R(S0) + 0x12);
    set_reg(c, A1, 0x8);
    store_half(c, R(SP) + 0x22, R(V0));
    load_half(c, V1, R(S0) + 0x14);
    set_reg(c, V0, 0x2);
    store_half(c, R(SP) + 0x26, R(V0));
    store_half(c, R(SP) + 0x24, R(V1));
    load_word(c, A2, R(S0) + 0x40);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x800332ac);
    store_word(c, R(S0) + 0x3c, 0);
L_800332B0:;
    load_word(c, V0, R(S0) + 0x3c);
    load_half(c, A0, R(S0) + 0x20);
    load_half(c, V1, R(S0) + 0x24);
    set_reg(c, V0, R(V0) + 0x1);
    set_reg(c, V1, R(A0) | R(V1));
    {
        const bool taken = R(V1) == 0;
        MEM_W32(R(S0) + 0x3c, R(V0));
        if (guest_branch(c, taken))
            goto L_800334BC;
    }
    set_reg(c, A2, R(SP) + 0x10);
    load_half(c, V0, R(S0) + 0x10);
    load_half(c, V1, R(S0) + 0x24);
    set_reg(c, V0, R(V0) - R(A0));
    store_half(c, R(S0) + 0x10, R(V0));
    load_half(c, V0, R(S0) + 0x14);
    load_half(c, A0, R(S0) + 0x10);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(S0) + 0x14, R(V0));
    store_half(c, R(SP) + 0x20, R(A0));
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    load_half(c, V0, R(S0) + 0x14);
    set_reg(c, A0, 0 - R(A0));
    set_reg(c, A1, R(V0) << 16);
    set_reg(c, A1, (u32)((s32)R(A1) >> 16));
    MEM_W16(R(SP) + 0x24, (u16)R(V0));
    guest_call(c, 0x80024b70, 0x80033314);
    if (guest_branch(c, R(V0) == 0))
        goto L_800334BC;
    load_signed_half(c, V1, R(SP) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(A1) = 0x2710;
        if (guest_branch(c, taken))
            goto L_800334BC;
    }
    set_reg(c, V1, 0x2710);
    load_signed_half(c, A0, R(S0) + 0x12);
    load_word(c, A2, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, A3, R(A2) & 0x4000);
    {
        const bool taken = R(A3) == 0;
        R(T0) = 0 - R(A0);
        if (guest_branch(c, taken))
            goto L_80033384;
    }
    load_signed_half(c, V0, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(A0));
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V1) = R(V0);
        if (guest_branch(c, taken))
            goto L_80033384;
    }
    set_reg(c, V1, 0 - R(V1));
L_80033384:;
    set_reg(c, V0, R(A2) & 0x1000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(V1) < 33;
        if (guest_branch(c, taken))
            goto L_800333AC;
    }
    load_signed_half(c, V0, R(SP) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(A0));
    {
        const bool taken = (s32)R(V0) >= 0;
        R(A1) = R(V0);
        if (guest_branch(c, taken))
            goto L_800333A8;
    }
    set_reg(c, A1, 0 - R(A1));
L_800333A8:;
    set_reg(c, V0, (s32)R(V1) < 33);
L_800333AC:;
    if (guest_branch(c, R(V0) != 0))
        goto L_800333D0;
    {
        const bool taken = R(A3) == 0;
        R(V0) = (s32)R(A1) < 33;
        if (guest_branch(c, taken))
            goto L_80033404;
    }
    load_signed_half(c, V0, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(T0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A1) < 33;
        if (guest_branch(c, taken))
            goto L_80033404;
    }
L_800333D0:;
    load_half(c, V0, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(S0) + 0x12, R(V0));
    load_word(c, V1, R(SP) + 0x10);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        R(V0) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_800334C0;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80033490;
    guest_branch(c, true);
    goto L_80033464;
L_80033404:;
    if (guest_branch(c, R(V0) != 0))
        goto L_80033434;
    load_word(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    if (guest_branch(c, R(V0) == 0))
        goto L_800334A0;
    load_signed_half(c, V0, R(SP) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(T0));
    if (guest_branch(c, R(V0) == 0))
        goto L_800334A0;
L_80033434:;
    load_half(c, V0, R(SP) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(S0) + 0x12, R(V0));
    load_word(c, V1, R(SP) + 0x10);
    set_reg(c, V0, 0x10000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_800334C0;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80033490;
L_80033464:;
    R(A0) = R(S0);
    guest_call(c, 0x80033114, 0x8003346c);
    set_reg(c, A0, R(S0) + 0x10);
    set_reg(c, A1, 0x8);
    set_reg(c, A3, 0);
    load_word(c, A2, R(S0) + 0x40);
    set_reg(c, V0, 0x2);
    MEM_W16(R(S0) + 0x16, (u16)R(V0));
    guest_call(c, 0x80058b9c, 0x80033488);
    guest_branch(c, true);
    goto L_800334C0;
L_80033490:;
    R(A0) = R(S0);
    guest_call(c, 0x800330b4, 0x80033498);
    guest_branch(c, true);
    goto L_800334C0;
L_800334A0:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x01000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800334C0;
L_800334BC:;
    store_half(c, R(S0), 0);
L_800334C0:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_800334D4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x2c, R(RA));
    load_half(c, A0, R(S0));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x8);
    {
        const bool taken = R(V0) == 0;
        R(A2) = 0x2;
        if (guest_branch(c, taken))
            goto L_800335AC;
    }
    set_reg(c, A3, 0);
    set_reg(c, A1, 0x2fff);
    load_word(c, V0, R(S0) + 0x3c);
    set_reg(c, A0, guest_hi(0x800d7c46));
    load_signed_half(c, A0, 0x800d7c46);
    R(A1) = (u32)((s32)R(A1) >> (R(V0) & 31));
    guest_call(c, 0x8006c2e4, 0x80033514);
    load_word(c, V0, R(S0) + 0x3c);
    load_half(c, A0, R(S0) + 0x22);
    load_half(c, V1, R(S0) + 0x30);
    set_reg(c, V0, R(V0) + 0x1);
    store_word(c, R(S0) + 0x3c, R(V0));
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V1, R(V1) << 16);
    store_half(c, R(S0) + 0x22, R(V0));
    load_half(c, V0, R(S0) + 0x20);
    set_reg(c, V1, (u32)((s32)R(V1) >> 17));
    store_half(c, R(S0) + 0x30, R(V1));
    load_half(c, V1, R(S0) + 0x24);
    load_signed_half(c, A0, R(S0) + 0x30);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 17));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 17));
    store_half(c, R(S0) + 0x20, R(V0));
    set_reg(c, V0, (s32)R(A0) < 32);
    {
        const bool taken = R(V0) == 0;
        MEM_W16(R(S0) + 0x24, (u16)R(V1));
        if (guest_branch(c, taken))
            goto L_80033578;
    }
    R(V0) = R(A0) + 0x3;
    guest_branch(c, true);
    goto L_8003357C;
L_80033578:;
    set_reg(c, V0, R(A0));
L_8003357C:;
    load_signed_half(c, V1, R(S0) + 0x22);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, V0, R(V0) - R(V1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80033594;
    set_reg(c, V0, 0 - R(V0));
L_80033594:;
    set_reg(c, V0, (s32)R(V0) < 8);
    if (guest_branch(c, R(V0) == 0))
        goto L_80033930;
    load_half(c, V0, R(S0));
    R(V0) = R(V0) & 0xfffd;
    guest_branch(c, true);
    goto L_8003392C;
L_800335AC:;
    load_signed_half(c, V1, R(S0) + 0x2);
    set_reg(c, V0, 0x7);
    {
        const bool taken = R(V1) != R(V0);
        R(A1) = R(V1);
        if (guest_branch(c, taken))
            goto L_800335C8;
    }
    set_reg(c, V0, R(A0) & 0xfffc);
    R(V0) = R(V0) | 0x40;
    guest_branch(c, true);
    goto L_8003392C;
L_800335C8:;
    set_reg(c, V0, 0x8);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_800336F8;
    }
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    store_half(c, R(S0), 0);
    set_reg(c, A0, guest_hi(0x800d7c44));
    load_signed_half(c, A0, 0x800d7c44);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x800335f0);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A0, guest_hi(0x800d7c7e));
    load_signed_half(c, A0, 0x800d7c7e);
    load_word_hi(c, A3, 0x800ce9c4);
    R(A2) = 0;
    guest_call(c, 0x8006c2e4, 0x8003360c);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003364C;
    set_address(c, A0, 0x800cc04c);
    load_word_hi(c, V1, 0x8008ef10);
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) - R(V0));
    set_reg(c, V1, R(V1) + R(V0));
    MEM_W32(R(A0), R(V1));
    guest_branch(c, true);
    goto L_8003365C;
L_8003364C:;
    load_word_hi(c, V0, 0x8008ef10);
    store_word_at(c, 0x800cc04c, R(V0));
L_8003365C:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) < 0))
        goto L_800336DC;
    set_reg(c, V0, guest_hi(0x800cc11a));
    load_half(c, V0, 0x800cc11a);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, guest_hi(0x800cf184));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, A2, R(AT) + lo(0x800cf184));
    set_address(c, A1, 0x800cf184);
    if (guest_branch(c, R(A2) == 0))
        goto L_800336DC;
    set_reg(c, V0, guest_hi(0x800cc120));
    load_half(c, V0, 0x800cc120);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    {
        const bool taken = R(V1) == 0;
        R(A1) = R(A1) + 0x6cc;
        if (guest_branch(c, taken))
            goto L_800336DC;
    }
    load_word(c, A0, R(V1) + 0x4);
    load_half(c, V0, R(A2) + 0x24);
    store_half(c, R(V1) + 0x56, 0);
    store_byte(c, R(V1) + 0x53, 0);
    MEM_W16(R(V1) + 0x24, (u16)R(V0));
    guest_call(c, 0x80027048, 0x800336dc);
L_800336DC:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x4);
    set_reg(c, A0, 0x80000000);
    set_reg(c, V1, R(V1) | R(A0));
    MEM_W32(R(V0) + 0x4, R(V1));
    guest_branch(c, true);
    goto L_80033930;
L_800336F8:;
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_8003376C;
    }
    load_word_hi(c, V0, 0x800cf698);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S0) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_80033734;
    }
    load_half(c, V0, R(S0));
    set_reg(c, V1, guest_hi(0x800cf750));
    load_half(c, V1, 0x800cf750);
    set_reg(c, V0, R(V0) & 0xfff9);
    set_reg(c, V0, R(V0) | 0x10);
    store_half(c, R(S0) + 0x6, R(V1));
    MEM_W16(R(S0), (u16)R(V0));
    guest_branch(c, true);
    goto L_80033738;
L_80033734:;
    store_half(c, R(S0), 0);
L_80033738:;
    set_reg(c, A0, R(S0) + 0x10);
    set_reg(c, A1, 0x7);
    load_word(c, A2, R(S0) + 0x40);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x8003374c);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    set_reg(c, A0, guest_hi(0x800d7c4c));
    load_signed_half(c, A0, 0x800d7c4c);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80033764);
    guest_branch(c, true);
    goto L_80033930;
L_8003376C:;
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x5;
        if (guest_branch(c, taken))
            goto L_800337E0;
    }
    set_reg(c, A0, R(S0) + 0x10);
    set_reg(c, A1, 0x17);
    load_word(c, A2, R(S0) + 0x40);
    set_reg(c, A3, 0);
    MEM_W16(R(S0), (u16)0);
    guest_call(c, 0x80058b9c, 0x8003378c);
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    set_reg(c, A0, guest_hi(0x800d7c4c));
    load_signed_half(c, A0, 0x800d7c4c);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x800337a4);
    load_word_hi(c, V0, 0x8008ef10);
    load_word(c, A0, R(GP) + 0x244);
    store_word_at(c, 0x800cc048, R(V0));
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0x07800000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80033930;
    }
    load_word(c, V0, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(A0) + 0x4, R(V0));
    guest_branch(c, true);
    goto L_80033930;
L_800337E0:;
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(A1) - 0x1;
        if (guest_branch(c, taken))
            goto L_80033818;
    }
    load_word_hi(c, V0, 0x800cf690);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S0) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_800338A8;
    }
    load_half(c, V0, R(S0));
    set_reg(c, V1, guest_hi(0x800cf730));
    load_half(c, V1, 0x800cf730);
    set_reg(c, V0, R(V0) & 0xfff9);
    set_reg(c, V0, R(V0) | 0x10);
    MEM_W16(R(S0) + 0x6, (u16)R(V1));
    guest_branch(c, true);
    goto L_8003392C;
L_80033818:;
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) == 0;
        R(A1) = 0x2fff;
        if (guest_branch(c, taken))
            goto L_80033930;
    }
    set_reg(c, A2, 0x2);
    set_reg(c, A0, guest_hi(0x800d7c44));
    load_signed_half(c, A0, 0x800d7c44);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x8003383c);
    load_signed_half(c, V1, R(S0) + 0x2);
    set_reg(c, V0, 0x1);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80033884;
    load_half(c, V0, R(S0));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x80);
    store_half(c, R(S0), R(V0));
    load_word_hi(c, V0, 0x800cf6a0);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S0) + 0xc, R(V0));
        if (guest_branch(c, taken))
            goto L_800338A8;
    }
    load_word(c, A0, R(V0) + 0x4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, 0x8003387c);
    MEM_W16(R(S0) + 0x6, (u16)R(V0));
    guest_branch(c, true);
    goto L_800338E0;
L_80033884:;
    load_half(c, V0, R(S0));
    set_address(c, A0, 0x800cf6a4);
    set_reg(c, V0, R(V0) | 0x200);
    store_half(c, R(S0), R(V0));
    load_word(c, V0, R(A0));
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_800338B0;
L_800338A8:;
    MEM_W16(R(S0), (u16)0);
    guest_branch(c, true);
    goto L_80033930;
L_800338B0:;
    load_word_hi(c, V0, 0x8008ef10);
    load_word(c, V1, R(GP) + 0x244);
    store_word_at(c, 0x800cc050, R(V0));
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x800);
    store_word(c, R(V1) + 0x4, R(V0));
    load_word(c, V0, R(A0));
    guest_nop(c);
    store_word(c, R(S0) + 0xc, R(V0));
L_800338E0:;
    set_reg(c, V0, 0x1);
    store_half(c, R(S0) + 0x2c, R(V0));
    store_half(c, R(S0) + 0x2a, R(V0));
    store_half(c, R(S0) + 0x28, R(V0));
    set_reg(c, V0, 0x400);
    store_half(c, R(S0) + 0x1a, R(V0));
    load_half(c, V0, R(S0));
    set_reg(c, V1, 0xc00);
    store_half(c, R(S0) + 0x30, 0);
    store_half(c, R(S0) + 0x32, 0);
    store_half(c, R(S0) + 0x36, 0);
    store_half(c, R(S0) + 0x34, 0);
    store_half(c, R(S0) + 0x24, 0);
    store_half(c, R(S0) + 0x20, 0);
    store_half(c, R(S0) + 0x3a, 0);
    store_half(c, R(S0) + 0x18, 0);
    store_half(c, R(S0) + 0x1c, R(V1));
    set_reg(c, V0, R(V0) & 0xfff9);
    set_reg(c, V0, R(V0) | 0x100);
L_8003392C:;
    store_half(c, R(S0), R(V0));
L_80033930:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80033944(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_half(c, V0, R(A1) + 0xa);
    load_half(c, V1, R(A1) + 0x8);
    set_reg(c, T0, 0 - R(V0));
    set_reg(c, V1, 0 - R(V1));
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(T1) = R(V1);
        if (guest_branch(c, taken))
            goto L_800339D0;
    }
    set_reg(c, V0, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(A2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(V1) < (s32)R(A3);
        if (guest_branch(c, taken))
            goto L_800339D0;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_800339D0;
    store_half(c, R(A0) + 0x12, R(T1));
    store_half(c, R(A0) + 0x38, R(T1));
    load_word(c, A1, R(A1));
    guest_nop(c);
    {
        const bool taken = (s32)R(A1) >= 0;
        R(V0) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80033A48;
    }
    set_reg(c, V0, R(A1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_800339C0;
    guest_call(c, 0x80033114, 0x800339b8);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80033A5C;
L_800339C0:;
    guest_call(c, 0x800330b4, 0x800339c8);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80033A5C;
L_800339D0:;
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T0) << 16;
        if (guest_branch(c, taken))
            goto L_80033A58;
    }
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(A2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80033A5C;
    }
    set_reg(c, V0, (s32)R(V1) < (s32)R(A3));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_80033A5C;
    }
    store_half(c, R(A0) + 0x12, R(T0));
    store_half(c, R(A0) + 0x38, R(T0));
    load_word(c, A1, R(A1));
    set_reg(c, V0, 0x10000000);
    set_reg(c, V0, R(A1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_80033A48;
    }
    set_reg(c, V0, R(A1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80033A38;
    guest_call(c, 0x80033114, 0x80033a30);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80033A5C;
L_80033A38:;
    guest_call(c, 0x800330b4, 0x80033a40);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80033A5C;
L_80033A48:;
    guest_call(c, 0x800334d4, 0x80033a50);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80033A5C;
L_80033A58:;
    set_reg(c, V0, 0);
L_80033A5C:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80033C44(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_byte(c, T2, R(A0) + 0x3);
    guest_nop(c);
    {
        const bool taken = R(T2) == 0;
        R(SP) = R(SP) - 0x10;
        if (guest_branch(c, taken))
            goto L_80033D1C;
    }
    load_word(c, V1, R(A0) + 0x20);
    {
        const bool taken = R(T2) == 0;
        R(T1) = 0;
        if (guest_branch(c, taken))
            goto L_80033D1C;
    }
    set_reg(c, A3, R(V1) + 0x10);
L_80033C64:;
    load_byte(c, T0, R(A3) - 0xc);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T0) < (s32)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80033CDC;
    load_byte(c, V0, R(A3) - 0x8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80033CDC;
    load_byte(c, V0, R(A3) - 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80033CDC;
    load_byte(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T0) - R(A2);
        if (guest_branch(c, taken))
            goto L_80033CDC;
    }
    load_byte(c, V1, R(A3) - 0x8);
    store_byte(c, R(A3) - 0xc, R(V0));
    load_byte(c, V0, R(A3) - 0x4);
    set_reg(c, V1, R(V1) - R(A2));
    store_byte(c, R(A3) - 0x8, R(V1));
    load_byte(c, V1, R(A3));
    set_reg(c, V0, R(V0) - R(A2));
    store_byte(c, R(A3) - 0x4, R(V0));
    R(V1) = R(V1) - R(A2);
    guest_branch(c, true);
    goto L_80033D08;
L_80033CDC:;
    load_byte(c, V0, R(A3) - 0xc);
    load_byte(c, V1, R(A3) - 0x8);
    set_reg(c, V0, R(V0) + 0x10);
    store_byte(c, R(A3) - 0xc, R(V0));
    load_byte(c, V0, R(A3) - 0x4);
    set_reg(c, V1, R(V1) + 0x10);
    store_byte(c, R(A3) - 0x8, R(V1));
    load_byte(c, V1, R(A3));
    set_reg(c, V0, R(V0) + 0x10);
    set_reg(c, V1, R(V1) + 0x10);
    store_byte(c, R(A3) - 0x4, R(V0));
L_80033D08:;
    store_byte(c, R(A3), R(V1));
    set_reg(c, T1, R(T1) + 0x1);
    set_reg(c, V0, (s32)R(T1) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(A3) = R(A3) + 0x1c;
        if (guest_branch(c, taken))
            goto L_80033C64;
    }
L_80033D1C:;
    load_byte(c, T2, R(A0) + 0x1);
    guest_nop(c);
    if (guest_branch(c, R(T2) == 0))
        goto L_80033DCC;
    load_word(c, V1, R(A0) + 0x18);
    {
        const bool taken = R(T2) == 0;
        R(T1) = 0;
        if (guest_branch(c, taken))
            goto L_80033DCC;
    }
    set_reg(c, A0, R(V1) + 0xc);
L_80033D3C:;
    load_byte(c, V1, R(A0) - 0x8);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80033D98;
    load_byte(c, V0, R(A0) - 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80033D98;
    load_byte(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) - R(A2);
        if (guest_branch(c, taken))
            goto L_80033D98;
    }
    store_byte(c, R(A0) - 0x8, R(V0));
    load_byte(c, V0, R(A0) - 0x4);
    load_byte(c, V1, R(A0));
    set_reg(c, V0, R(V0) - R(A2));
    set_reg(c, V1, R(V1) - R(A2));
    store_byte(c, R(A0) - 0x4, R(V0));
    MEM_W8(R(A0), (u8)R(V1));
    guest_branch(c, true);
    goto L_80033DBC;
L_80033D98:;
    load_byte(c, V0, R(A0) - 0x8);
    load_byte(c, V1, R(A0));
    set_reg(c, V0, R(V0) + 0x10);
    store_byte(c, R(A0) - 0x8, R(V0));
    load_byte(c, V0, R(A0) - 0x4);
    set_reg(c, V1, R(V1) + 0x10);
    store_byte(c, R(A0), R(V1));
    set_reg(c, V0, R(V0) + 0x10);
    store_byte(c, R(A0) - 0x4, R(V0));
L_80033DBC:;
    set_reg(c, T1, R(T1) + 0x1);
    set_reg(c, V0, (s32)R(T1) < (s32)R(T2));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x18;
        if (guest_branch(c, taken))
            goto L_80033D3C;
    }
L_80033DCC:;
    set_reg(c, SP, R(SP) + 0x10);
    guest_return(c);
    return true;
}

bool nc_psx2_80033DD8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x1c, R(RA));
    load_signed_half(c, V0, R(S0) + 0x2a);
    guest_nop(c);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, (s32)R(V0) < 1000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) + 0x32;
        if (guest_branch(c, taken))
            goto L_80033E04;
    }
    store_half(c, R(S0) + 0x2a, R(V0));
L_80033E04:;
    load_half(c, V1, R(S0) + 0x2a);
    set_reg(c, V0, 0xc8);
    store_half(c, R(S0) + 0x28, R(V0));
    load_word_hi(c, V0, 0x8008ef10);
    store_half(c, R(S0) + 0x2c, R(V1));
    load_word_hi(c, V1, 0x800cc050);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < 24001);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x5;
        if (guest_branch(c, taken))
            goto L_80033EC4;
    }
    load_signed_half(c, V1, R(S0) + 0x3a);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x80;
        if (guest_branch(c, taken))
            goto L_80033EB4;
    }
    load_half(c, V0, R(S0) + 0x34);
    store_half(c, R(S0) + 0x3a, 0);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S0) + 0x34, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 14));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(V1) << 16);
    set_reg(c, A0, R(V1) << 8);
    set_reg(c, V0, R(V0) | R(A0));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x40, R(V0));
    set_reg(c, V0, 0x20);
    load_half(c, A0, R(S0) + 0x2a);
    load_signed_half(c, V1, R(S0) + 0x34);
    set_reg(c, A0, R(A0) + 0xa);
    store_half(c, R(S0) + 0x2a, R(A0));
    {
        const bool taken = R(V1) != R(V0);
        MEM_W16(R(S0) + 0x2c, (u16)R(A0));
        if (guest_branch(c, taken))
            goto L_80033EB4;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0) + 0x4);
    set_reg(c, A0, (u32)-2049);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(V0) + 0x4, R(V1));
    MEM_W16(R(S0), (u16)0);
    guest_branch(c, true);
    goto L_80033F48;
L_80033EB4:;
    load_half(c, V0, R(S0) + 0x3a);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S0) + 0x3a, R(V0));
L_80033EC4:;
    load_word_hi(c, A1, 0x8008f104);
    load_word(c, A2, R(S0) + 0x40);
    load_half(c, V1, R(S0) + 0x30);
    load_half(c, A3, R(S0) + 0x32);
    set_reg(c, V0, 0xc00);
    store_half(c, R(S0) + 0x1c, R(V0));
    load_half(c, V0, R(S0) + 0x1a);
    set_reg(c, A0, R(S0));
    store_half(c, R(S0) + 0x18, 0);
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, A3, R(A3) + 0x40);
    set_reg(c, A3, R(A3) & 0xfff);
    set_reg(c, V0, R(V0) - 0x5);
    store_half(c, R(S0) + 0x30, R(V1));
    store_half(c, R(S0) + 0x1a, R(V0));
    MEM_W16(R(S0) + 0x32, (u16)R(A3));
    guest_call(c, 0x800596d4, 0x80033f0c);
    set_reg(c, A0, R(S0));
    load_word_hi(c, A1, 0x8008f104);
    load_word(c, A2, R(S0) + 0x40);
    load_signed_half(c, A3, R(S0) + 0x32);
    load_half(c, V0, R(S0) + 0x1a);
    set_reg(c, V1, 0xfa);
    store_half(c, R(S0) + 0x28, R(V1));
    set_reg(c, V0, 0 - R(V0));
    MEM_W16(R(S0) + 0x1a, (u16)R(V0));
    guest_call(c, 0x800596d4, 0x80033f38);
    load_half(c, V0, R(S0) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(S0) + 0x1a, R(V0));
L_80033F48:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80033F5C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    load_signed_half(c, V0, R(S0) + 0x28);
    load_word(c, S1, R(S0) + 0xc);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, (s32)R(V0) < 256);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 1;
        if (guest_branch(c, taken))
            goto L_80033F8C;
    }
    store_half(c, R(S0) + 0x28, R(V0));
L_80033F8C:;
    load_half(c, V0, R(S0) + 0x28);
    load_half(c, V1, R(S0) + 0x30);
    load_word(c, A0, R(S0) + 0x3c);
    store_half(c, R(S0) + 0x2c, R(V0));
    store_half(c, R(S0) + 0x2a, R(V0));
    load_half(c, V0, R(S0) + 0x1a);
    set_reg(c, V1, R(V1) + 0x1);
    store_half(c, R(S0) + 0x30, R(V1));
    set_reg(c, V0, R(V0) + 0x60);
    {
        const bool taken = R(A0) == 0;
        MEM_W16(R(S0) + 0x1a, (u16)R(V0));
        if (guest_branch(c, taken))
            goto L_80033FC4;
    }
    set_reg(c, V0, R(A0) - 0x1);
    MEM_W32(R(S0) + 0x3c, R(V0));
    guest_branch(c, true);
    goto L_8003400C;
L_80033FC4:;
    load_signed_half(c, V1, R(S0) + 0x3a);
    set_reg(c, V0, 0x5);
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x10;
        if (guest_branch(c, taken))
            goto L_80033FFC;
    }
    load_half(c, V0, R(S0) + 0x34);
    store_half(c, R(S0) + 0x3a, 0);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S0) + 0x34, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_80033FFC;
    MEM_W16(R(S0), (u16)0);
    guest_branch(c, true);
    goto L_80034058;
L_80033FFC:;
    load_half(c, V0, R(S0) + 0x3a);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(S0) + 0x3a, R(V0));
L_8003400C:;
    load_word(c, V0, R(S0) + 0xc);
    load_signed_half(c, A1, R(S0) + 0x34);
    load_word(c, A0, R(V0) + 0x4);
    guest_call(c, 0x80026fa8, 0x80034020);
    load_signed_half(c, V1, R(S0) + 0x30);
    store_half(c, R(S0) + 0x6, R(V0));
    set_reg(c, V0, 0x4);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80034058;
    store_half(c, R(S0) + 0x30, 0);
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    load_word(c, A0, R(V0) + 0x38);
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(A1) = 0x70;
        if (guest_branch(c, taken))
            goto L_80034058;
    }
    R(A2) = 0x70;
    guest_call(c, 0x80033c44, 0x80034058);
L_80034058:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_800349C4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    set_reg(c, A1, 0x4);
    set_reg(c, A2, 0x00400000);
    set_reg(c, A2, R(A2) | 0x4040);
    store_word(c, R(SP) + 0x18, R(RA));
    load_half(c, V0, R(S0) + 0x2);
    set_reg(c, A3, 0);
    set_reg(c, V0, R(V0) + 0x20);
    MEM_W16(R(S0) + 0x2, (u16)R(V0));
    guest_call(c, 0x80058b9c, 0x800349fc);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0x5);
    set_reg(c, A2, 0x00400000);
    set_reg(c, A2, R(A2) | 0x4040);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x80034a14);
    set_reg(c, V1, R(V0));
    {
        const bool taken = R(V1) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80034A24;
    }
    store_half(c, R(V1) + 0x30, R(V0));
L_80034A24:;
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80034a38);
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80034A50(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x78);
    store_word(c, R(SP) + 0x6c, R(S3));
    set_reg(c, S3, R(A0));
    set_reg(c, V1, (u32)-5);
    store_word(c, R(SP) + 0x70, R(RA));
    store_word(c, R(SP) + 0x68, R(S2));
    store_word(c, R(SP) + 0x64, R(S1));
    store_word(c, R(SP) + 0x60, R(S0));
    load_half(c, A0, R(S3) + 0x18);
    load_word(c, S1, R(S3) + 0x4);
    load_word(c, V0, R(S3) + 0x2c);
    set_reg(c, A0, 0 - R(A0));
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S3) + 0x2c, R(V0));
    store_half(c, R(SP) + 0x58, R(A0));
    store_half(c, R(S1) + 0x10, R(A0));
    load_half(c, V0, R(S3) + 0x1a);
    guest_nop(c);
    store_half(c, R(SP) + 0x5a, R(V0));
    store_half(c, R(S1) + 0x12, R(V0));
    load_half(c, V0, R(S3) + 0x1c);
    guest_nop(c);
    store_half(c, R(SP) + 0x5c, R(V0));
    store_half(c, R(S1) + 0x14, R(V0));
    load_signed_half(c, V0, R(S3) + 0x20);
    guest_nop(c);
    store_word(c, R(S1) + 0x40, R(V0));
    load_signed_half(c, V0, R(S3) + 0x22);
    guest_nop(c);
    store_word(c, R(S1) + 0x44, R(V0));
    load_signed_half(c, V0, R(S3) + 0x24);
    guest_nop(c);
    store_word(c, R(S1) + 0x48, R(V0));
    load_word(c, V0, R(S3) + 0x8);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(S2) = 0;
        if (guest_branch(c, taken))
            goto L_80034B00;
    }
    set_reg(c, A0, R(S3));
    set_address(c, A1, 0x800d7668);
    R(A2) = R(A1) + 0x40;
    guest_call(c, 0x80026560, 0x80034af8);
    guest_branch(c, true);
    goto L_80034B14;
L_80034B00:;
    set_reg(c, A0, R(S1));
    set_address(c, A1, 0x800d7668);
    R(A2) = R(A1) + 0x40;
    guest_call(c, 0x800266f4, 0x80034b14);
L_80034B14:;
    if (guest_branch(c, R(S2) == 0))
        goto L_80034B2C;
    set_reg(c, S2, R(S2) - 0x1);
L_80034B20:;
    set_reg(c, V0, R(S2) << 2);
    set_reg(c, V0, R(SP) + R(V0));
    load_word(c, S1, R(V0) + 0x10);
L_80034B2C:;
    guest_nop(c);
    load_byte(c, V0, R(S1) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) != 0))
        goto L_80034CD4;
    load_word(c, S0, R(S1) + 0x38);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_80034CD4;
    load_word(c, V0, R(S0) + 0x8);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_80034CD4;
    }
    R(A1) = R(SP) + 0x58;
    guest_call(c, 0x800348fc, 0x80034b6c);
    set_reg(c, T2, 0x1);
    load_byte(c, A2, R(S0) + 0x4);
    load_word(c, A3, R(S0) + 0x8);
    set_reg(c, V0, (s32)R(T2) < (s32)R(A2));
    load_signed_half(c, T3, R(A3));
    load_signed_half(c, T4, R(A3) + 0x2);
    load_signed_half(c, T5, R(A3) + 0x4);
    set_reg(c, A1, R(T3));
    set_reg(c, A0, R(T4));
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(T5);
        if (guest_branch(c, taken))
            goto L_80034C1C;
    }
    set_reg(c, T6, R(A2));
    set_reg(c, T1, R(A3) + 0x8);
L_80034BA0:;
    load_signed_half(c, T0, R(T1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(T0) < (s32)R(T3));
    if (guest_branch(c, R(V0) == 0))
        goto L_80034BB8;
    set_reg(c, T3, R(T0));
L_80034BB8:;
    load_signed_half(c, A3, R(T1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A3) < (s32)R(T4));
    if (guest_branch(c, R(V0) == 0))
        goto L_80034BD0;
    set_reg(c, T4, R(A3));
L_80034BD0:;
    load_signed_half(c, A2, R(T1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A2) < (s32)R(T5));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A1) < (s32)R(T0);
        if (guest_branch(c, taken))
            goto L_80034BE8;
    }
    set_reg(c, T5, R(A2));
L_80034BE8:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(A0) < (s32)R(A3);
        if (guest_branch(c, taken))
            goto L_80034BF4;
    }
    set_reg(c, A1, R(T0));
L_80034BF4:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(V1) < (s32)R(A2);
        if (guest_branch(c, taken))
            goto L_80034C00;
    }
    set_reg(c, A0, R(A3));
L_80034C00:;
    if (guest_branch(c, R(V0) == 0))
        goto L_80034C0C;
    set_reg(c, V1, R(A2));
L_80034C0C:;
    set_reg(c, T2, R(T2) + 0x1);
    set_reg(c, V0, (s32)R(T2) < (s32)R(T6));
    {
        const bool taken = R(V0) != 0;
        R(T1) = R(T1) + 0x8;
        if (guest_branch(c, taken))
            goto L_80034BA0;
    }
L_80034C1C:;
    set_reg(c, A1, R(A1) + R(T3));
    set_reg(c, V0, R(A1) >> 31);
    set_reg(c, A1, R(A1) + R(V0));
    set_reg(c, A1, (u32)((s32)R(A1) >> 1));
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) - R(T3));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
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
    store_half(c, R(SP) + 0x50, R(A1));
    store_half(c, R(SP) + 0x52, R(A0));
    store_half(c, R(SP) + 0x54, R(V1));
    set_reg(c, A0, R(A3) + R(A2));
    set_reg(c, T0, c->lo);
    R(A0) = R(A0) + R(T0);
    guest_call(c, 0x800475e4, 0x80034ca0);
    R(S0) = R(V0);
    guest_call(c, 0x8002b5fc, 0x80034ca8);
    set_reg(c, V1, R(S0) << 1);
    set_reg(c, V1, R(V1) + R(S0));
    set_reg(c, V0, R(V0) & 0x40);
    set_reg(c, S0, R(V1) + R(V0));
    set_reg(c, A1, guest_hi(0x800d7c54));
    load_signed_half(c, A1, 0x800d7c54);
    load_half(c, V0, R(S3) + 0x1a);
    set_reg(c, A0, R(SP) + 0x58);
    store_half(c, R(SP) + 0x5e, R(S0));
    MEM_W16(R(SP) + 0x5a, (u16)R(V0));
    guest_call(c, 0x800349c4, 0x80034cd4);
L_80034CD4:;
    load_word(c, A0, R(S1) + 0xc);
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S2) << 2;
        if (guest_branch(c, taken))
            goto L_80034CF4;
    }
    set_reg(c, V1, R(SP) + 0x10);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(V0), R(A0));
    set_reg(c, S2, R(S2) + 0x1);
L_80034CF4:;
    load_word(c, S1, R(S1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S1) != 0))
        goto L_80034B2C;
    {
        const bool taken = R(S2) != 0;
        R(S2) = R(S2) - 0x1;
        if (guest_branch(c, taken))
            goto L_80034B20;
    }
    load_word(c, RA, R(SP) + 0x70);
    load_word(c, S3, R(SP) + 0x6c);
    load_word(c, S2, R(SP) + 0x68);
    load_word(c, S1, R(SP) + 0x64);
    load_word(c, S0, R(SP) + 0x60);
    set_reg(c, SP, R(SP) + 0x78);
    guest_return(c);
    return true;
}

bool nc_psx2_80034D68(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, S1, R(A2));
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, R(A3));
    {
        const bool taken = R(S1) == 0;
        MEM_W32(R(SP) + 0x2c, R(RA));
        if (guest_branch(c, taken))
            goto L_80035150;
    }
    set_reg(c, S1, R(S1) - 0x1);
    set_reg(c, V0, R(S1) << 1);
    set_reg(c, V0, R(V0) + R(S1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, guest_hi(0x8009194c));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) + lo(0x8009194c));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x00010000;
        if (guest_branch(c, taken))
            goto L_80035150;
    }
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x1;
        if (guest_branch(c, taken))
            goto L_80034F5C;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_80035150;
    load_signed_half(c, V1, R(S0) + 0x360);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(V0));
    set_reg(c, V0, 0x10000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_80034EA8;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80035150;
    if (guest_branch(c, R(A1) == 0))
        goto L_80035150;
    guest_call(c, 0x8004457c, 0x80034e24);
    if (guest_branch(c, R(V0) == 0))
        goto L_80034E38;
    load_word(c, A0, R(S0) + 0x94);
    guest_branch(c, true);
    goto L_80034E3C;
L_80034E38:;
    load_word(c, A0, R(S0) + 0x98);
L_80034E3C:;
    R(A1) = R(SP) + 0x18;
    guest_call(c, 0x80034828, 0x80034e44);
    set_reg(c, A0, R(SP) + 0x18);
    set_reg(c, A1, 0x3);
    load_word(c, V0, R(S0) + 0x2dc);
    set_reg(c, V1, 0x8);
    set_reg(c, V1, R(V1) - R(V0));
    store_half(c, R(SP) + 0x1a, R(V1));
    load_word(c, A2, R(S0) + 0x2e0);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x80034e68);
    set_reg(c, V0, guest_hi(0x800d7ce4));
    load_signed_half(c, V0, 0x800d7ce4);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    if (guest_branch(c, R(S1) != R(V0)))
        goto L_80035038;
    guest_call(c, 0x8002b5fc, 0x80034e88);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, A1, 0x400);
    set_reg(c, A1, R(A1) - R(V0));
    set_reg(c, A1, R(A1) & 0xffff);
    set_reg(c, A0, guest_hi(0x800d7cec));
    load_signed_half(c, A0, 0x800d7cec);
    R(A2) = R(S2);
    guest_branch(c, true);
    goto L_8003505C;
L_80034EA8:;
    set_reg(c, V0, 0x04000000);
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80034EBC;
    set_reg(c, S1, R(S1) + 0x2);
L_80034EBC:;
    guest_call(c, 0x8002b5fc, 0x80034ec4);
    set_reg(c, A0, R(S1) + 0x1);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, A1, 0x400);
    set_reg(c, A1, R(A1) - R(V0));
    set_reg(c, A1, R(A1) & 0xffff);
    set_reg(c, A2, R(S2));
    set_reg(c, A3, 0x2);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x8006c39c, 0x80034ee8);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x400;
        if (guest_branch(c, taken))
            goto L_80035150;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80035150;
    load_signed_half(c, V1, R(S0) + 0x360);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x00200000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80035150;
    R(A0) = R(S0);
    guest_call(c, 0x8004457c, 0x80034f48);
    if (guest_branch(c, R(V0) == 0))
        goto L_80035120;
    load_word(c, A0, R(S0) + 0x94);
    guest_branch(c, true);
    goto L_80035124;
L_80034F5C:;
    if (guest_branch(c, R(V0) == 0))
        goto L_80035150;
    load_signed_half(c, V0, R(S0) + 0x360);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    load_word_hi(c, V0, 0x8008f0c8);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V1, R(V1));
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        R(V0) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_80035070;
    }
    set_reg(c, V0, 0x40000000);
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80035150;
    if (guest_branch(c, R(A1) == 0))
        goto L_80035150;
    R(A0) = R(S0);
    guest_call(c, 0x8004457c, 0x80034fb4);
    if (guest_branch(c, R(V0) == 0))
        goto L_80034FC8;
    load_word(c, A0, R(S0) + 0x94);
    guest_branch(c, true);
    goto L_80034FCC;
L_80034FC8:;
    load_word(c, A0, R(S0) + 0x98);
L_80034FCC:;
    R(A1) = R(SP) + 0x18;
    guest_call(c, 0x80034828, 0x80034fd4);
    set_reg(c, A0, R(SP) + 0x18);
    set_reg(c, A1, 0x3);
    load_word(c, V0, R(S0) + 0x2dc);
    set_reg(c, V1, 0x8);
    set_reg(c, V1, R(V1) - R(V0));
    store_half(c, R(SP) + 0x1a, R(V1));
    load_word(c, A2, R(S0) + 0x2e0);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x80034ff8);
    set_reg(c, V0, guest_hi(0x800d7ce4));
    load_signed_half(c, V0, 0x800d7ce4);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    if (guest_branch(c, R(S1) != R(V0)))
        goto L_80035038;
    guest_call(c, 0x8002b5fc, 0x80035018);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, A1, 0x400);
    set_reg(c, A1, R(A1) - R(V0));
    set_reg(c, A1, R(A1) & 0xffff);
    set_reg(c, A0, guest_hi(0x800d7cec));
    load_signed_half(c, A0, 0x800d7cec);
    R(A2) = R(S2);
    guest_branch(c, true);
    goto L_8003505C;
L_80035038:;
    guest_call(c, 0x8002b5fc, 0x80035040);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, A1, 0x400);
    set_reg(c, A1, R(A1) - R(V0));
    set_reg(c, A1, R(A1) & 0xffff);
    set_reg(c, A2, R(S2));
    set_reg(c, A0, guest_hi(0x800d7cee));
    load_signed_half(c, A0, 0x800d7cee);
L_8003505C:;
    set_reg(c, A3, 0x2);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x8006c39c, 0x80035068);
    guest_branch(c, true);
    goto L_80035150;
L_80035070:;
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80035080;
    set_reg(c, S1, R(S1) + 0x2);
L_80035080:;
    guest_call(c, 0x8002b5fc, 0x80035088);
    set_reg(c, A0, R(S1) + 0x1);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, A1, 0x400);
    set_reg(c, A1, R(A1) - R(V0));
    set_reg(c, A1, R(A1) & 0xffff);
    set_reg(c, A2, R(S2));
    set_reg(c, A3, 0x2);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x8006c39c, 0x800350ac);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x400;
        if (guest_branch(c, taken))
            goto L_80035150;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80035150;
    load_signed_half(c, V1, R(S0) + 0x360);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x00200000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80035150;
    R(A0) = R(S0);
    guest_call(c, 0x8004457c, 0x8003510c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80035120;
    load_word(c, A0, R(S0) + 0x94);
    guest_branch(c, true);
    goto L_80035124;
L_80035120:;
    load_word(c, A0, R(S0) + 0x98);
L_80035124:;
    R(A1) = R(SP) + 0x18;
    guest_call(c, 0x80034828, 0x8003512c);
    set_reg(c, A0, R(SP) + 0x18);
    set_reg(c, A1, 0x3);
    load_word(c, V1, R(S0) + 0x2dc);
    set_reg(c, V0, 0x8);
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(SP) + 0x1a, R(V0));
    load_word(c, A2, R(S0) + 0x2e0);
    R(A3) = 0;
    guest_call(c, 0x80058b9c, 0x80035150);
L_80035150:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_8003516C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x18, R(RA));
    set_reg(c, AT, guest_hi(0x8009194c));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) + lo(0x8009194c));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00020000;
        if (guest_branch(c, taken))
            goto L_800351FC;
    }
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, R(V1) | 0x30);
    load_word(c, A2, R(V0));
    set_reg(c, V0, 0x00020000);
    set_reg(c, V1, R(A2) & R(V1));
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800351FC;
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x07800000;
        if (guest_branch(c, taken))
            goto L_800351FC;
    }
    set_reg(c, V0, R(A2) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(A2) = 0x2fff;
        if (guest_branch(c, taken))
            goto L_800351EC;
    }
    store_word(c, R(SP) + 0x10, 0);
    set_reg(c, A0, R(A1) + 0x1);
    set_reg(c, A1, 0x800);
    R(A3) = 0x2;
    guest_branch(c, true);
    goto L_80035240;
L_800351EC:;
    store_word(c, R(SP) + 0x10, R(A0));
    set_reg(c, A0, R(A1) + 0x1);
    R(A1) = 0x800;
    guest_branch(c, true);
    goto L_80035238;
L_800351FC:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x07800000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A2) = 0x2fff;
        if (guest_branch(c, taken))
            goto L_8003522C;
    }
    store_word(c, R(SP) + 0x10, 0);
    set_reg(c, A0, R(A1) + 0x1);
    set_reg(c, A1, 0x400);
    R(A3) = 0x2;
    guest_branch(c, true);
    goto L_80035240;
L_8003522C:;
    store_word(c, R(SP) + 0x10, R(A0));
    set_reg(c, A0, R(A1) + 0x1);
    set_reg(c, A1, 0x400);
L_80035238:;
    set_reg(c, A2, 0x2fff);
    set_reg(c, A3, 0);
L_80035240:;
    guest_call(c, 0x8006c39c, 0x80035248);
    load_word(c, RA, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80035258(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A1));
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, AT, guest_hi(0x8009194c));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) + lo(0x8009194c));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(S1) = R(A0);
        if (guest_branch(c, taken))
            goto L_80035304;
    }
    guest_call(c, 0x8002b5fc, 0x8003529c);
    set_reg(c, V0, R(V0) & 0x3f);
    set_reg(c, V0, (s32)R(V0) < 31);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00020000;
        if (guest_branch(c, taken))
            goto L_80035304;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, R(V1) | 0x30);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, 0x00020000);
    if (guest_branch(c, R(V0) != R(V1)))
        goto L_800352EC;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0) + 0x1;
        if (guest_branch(c, taken))
            goto L_800352EC;
    }
    store_word(c, R(SP) + 0x10, R(S1));
    R(A1) = 0x800;
    guest_branch(c, true);
    goto L_800352F8;
L_800352EC:;
    store_word(c, R(SP) + 0x10, R(S1));
    set_reg(c, A0, R(S0) + 0x1);
    set_reg(c, A1, 0x400);
L_800352F8:;
    set_reg(c, A2, 0x2fff);
    R(A3) = 0;
    guest_call(c, 0x8006c39c, 0x80035304);
L_80035304:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80035400(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x10);
    load_word(c, V0, R(A0) + 0x10);
    load_word(c, T0, R(A0) + 0x18);
    set_reg(c, V0, R(V0) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(A0) + 0x24;
        if (guest_branch(c, taken))
            goto L_8003548C;
    }
    set_reg(c, V0, R(A2) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_byte(c, V1, R(A0) + 0xb);
    load_word(c, V0, R(V0));
    {
        const bool taken = (s32)R(V1) <= 0;
        R(A3) = 0;
        if (guest_branch(c, taken))
            goto L_800354F8;
    }
    set_reg(c, A2, R(V0));
L_80035434:;
    load_byte(c, V1, R(A2));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(T0));
    load_half(c, V0, R(V1));
    guest_nop(c);
    store_half(c, R(A1), R(V0));
    load_half(c, V0, R(V1) + 0x2);
    set_reg(c, A2, R(A2) + 0x1);
    store_half(c, R(A1) + 0x2, R(V0));
    load_half(c, V0, R(V1) + 0x4);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(A1) + 0x4, R(V0));
    load_byte(c, V0, R(A0) + 0xb);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0x6;
        if (guest_branch(c, taken))
            goto L_80035434;
    }
    guest_branch(c, true);
    goto L_800354F8;
L_8003548C:;
    set_reg(c, V0, R(A2) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_byte(c, V1, R(A0) + 0xb);
    load_word(c, V0, R(V0));
    {
        const bool taken = (s32)R(V1) <= 0;
        R(A3) = 0;
        if (guest_branch(c, taken))
            goto L_800354F8;
    }
    set_reg(c, A2, R(V0));
L_800354A8:;
    load_signed_half(c, V1, R(A2));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(T0));
    load_half(c, V0, R(V1));
    guest_nop(c);
    store_half(c, R(A1), R(V0));
    load_half(c, V0, R(V1) + 0x2);
    set_reg(c, A2, R(A2) + 0x2);
    store_half(c, R(A1) + 0x2, R(V0));
    load_half(c, V0, R(V1) + 0x4);
    set_reg(c, A3, R(A3) + 0x1);
    store_half(c, R(A1) + 0x4, R(V0));
    load_byte(c, V0, R(A0) + 0xb);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0x6;
        if (guest_branch(c, taken))
            goto L_800354A8;
    }
L_800354F8:;
    set_reg(c, SP, R(SP) + 0x10);
    guest_return(c);
    return true;
}

bool nc_psx2_80035504(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x2c, R(RA));
    store_word(c, R(SP) + 0x24, R(S1));
    load_byte(c, V0, R(S0) + 0x9);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A3) = 0;
        if (guest_branch(c, taken))
            goto L_80035634;
    }
    set_reg(c, S1, 0);
L_80035538:;
    load_word(c, V0, R(S0) + 0x14);
    set_reg(c, T0, R(A3) << 1);
    set_reg(c, V1, R(T0) + R(V0));
    load_half(c, A0, R(V1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(A2) < (s32)R(A0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003561C;
    load_half(c, A1, R(V1) + 0x2);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) - R(A0);
        if (guest_branch(c, taken))
            goto L_8003561C;
    }
    set_reg(c, V1, R(V0) << 10);
    set_reg(c, V0, R(A1) - R(A0));
    nc_div(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V0) != 0))
        goto L_80035584;
    nc_break(c, 0x80035580, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80035584:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(V0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_8003559C;
    }
    if (guest_branch(c, R(V1) != R(AT)))
        goto L_8003559C;
    nc_break(c, 0x80035598, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_8003559C:;
    set_reg(c, V1, c->lo);
    load_word(c, V0, R(S0) + 0x20);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(T0));
    load_byte(c, A1, R(V0));
    load_byte(c, A2, R(V0) + 0x1);
    R(A0) = R(V1);
    guest_call(c, 0x80035aa4, 0x800355bc);
    set_reg(c, V1, R(V0));
    load_word(c, V0, R(S0) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(A1) = R(S0) + 0x24;
        if (guest_branch(c, taken))
            goto L_800355F8;
    }
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(S1) + R(A1));
    store_word(c, R(SP) + 0x10, R(V1));
    load_word(c, A2, R(V0));
    load_word(c, A3, R(V0) + 0x4);
    R(A1) = R(S2);
    guest_call(c, 0x80035650, 0x800355f0);
    guest_branch(c, true);
    goto L_80035634;
L_800355F8:;
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(S1) + R(A1));
    store_word(c, R(SP) + 0x10, R(V1));
    load_word(c, A2, R(V0));
    load_word(c, A3, R(V0) + 0x4);
    R(A1) = R(S2);
    guest_call(c, 0x80035748, 0x80035614);
    guest_branch(c, true);
    goto L_80035634;
L_8003561C:;
    load_byte(c, V0, R(S0) + 0x9);
    set_reg(c, A3, R(A3) + 0x1);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x4;
        if (guest_branch(c, taken))
            goto L_80035538;
    }
L_80035634:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80035650(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x8);
    set_reg(c, T6, R(A0));
    load_word(c, T7, R(SP) + 0x18);
    load_byte(c, V0, R(T6) + 0xb);
    load_word(c, T5, R(T6) + 0x18);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(T3) = 0;
        if (guest_branch(c, taken))
            goto L_8003573C;
    }
    set_reg(c, T2, R(A1));
    set_reg(c, T4, R(A2));
L_80035674:;
    load_byte(c, V0, R(T4));
    load_byte(c, V1, R(A3));
    set_reg(c, A1, R(V0) << 1);
    set_reg(c, A1, R(A1) + R(V0));
    set_reg(c, A0, R(V1) << 1);
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, A1, R(A1) << 1);
    set_reg(c, A1, R(A1) + R(T5));
    set_reg(c, A0, R(A0) << 1);
    set_reg(c, A0, R(A0) + R(T5));
    load_signed_half(c, V1, R(A1));
    load_signed_half(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(T0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, A2, R(A1) + 0x2);
    load_signed_half(c, V0, R(A0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(A2));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T0, c->lo);
    set_reg(c, T0, (u32)((s32)R(T0) >> 10));
    set_reg(c, T1, R(T0) + R(V1));
    set_reg(c, T0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(T0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V1, R(A1) + 0x4);
    load_signed_half(c, V0, R(A0) + 0x4);
    store_half(c, R(T2), R(T1));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T0, c->lo);
    set_reg(c, T0, (u32)((s32)R(T0) >> 10));
    set_reg(c, T1, R(T0) + R(A2));
    set_reg(c, T0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(T0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, R(A3) + 0x1);
    set_reg(c, T4, R(T4) + 0x1);
    set_reg(c, T3, R(T3) + 0x1);
    store_half(c, R(T2) + 0x2, R(T1));
    set_reg(c, T0, c->lo);
    set_reg(c, T0, (u32)((s32)R(T0) >> 10));
    set_reg(c, T1, R(T0) + R(V1));
    store_half(c, R(T2) + 0x4, R(T1));
    load_byte(c, V0, R(T6) + 0xb);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(T2) = R(T2) + 0x6;
        if (guest_branch(c, taken))
            goto L_80035674;
    }
L_8003573C:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_80035748(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x8);
    set_reg(c, T6, R(A0));
    load_word(c, T7, R(SP) + 0x18);
    load_byte(c, V0, R(T6) + 0xb);
    load_word(c, T5, R(T6) + 0x18);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(T3) = 0;
        if (guest_branch(c, taken))
            goto L_80035834;
    }
    set_reg(c, T2, R(A1));
    set_reg(c, T4, R(A2));
L_8003576C:;
    load_signed_half(c, V0, R(T4));
    load_signed_half(c, V1, R(A3));
    set_reg(c, A1, R(V0) << 1);
    set_reg(c, A1, R(A1) + R(V0));
    set_reg(c, A0, R(V1) << 1);
    set_reg(c, A0, R(A0) + R(V1));
    set_reg(c, A1, R(A1) << 1);
    set_reg(c, A1, R(A1) + R(T5));
    set_reg(c, A0, R(A0) << 1);
    set_reg(c, A0, R(A0) + R(T5));
    load_signed_half(c, V1, R(A1));
    load_signed_half(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(T0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, A2, R(A1) + 0x2);
    load_signed_half(c, V0, R(A0) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(A2));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T0, c->lo);
    set_reg(c, T0, (u32)((s32)R(T0) >> 10));
    set_reg(c, T1, R(T0) + R(V1));
    set_reg(c, T0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(T0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V1, R(A1) + 0x4);
    load_signed_half(c, V0, R(A0) + 0x4);
    store_half(c, R(T2), R(T1));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T0, c->lo);
    set_reg(c, T0, (u32)((s32)R(T0) >> 10));
    set_reg(c, T1, R(T0) + R(A2));
    set_reg(c, T0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(T0), R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, R(A3) + 0x2);
    set_reg(c, T4, R(T4) + 0x2);
    set_reg(c, T3, R(T3) + 0x1);
    store_half(c, R(T2) + 0x2, R(T1));
    set_reg(c, T0, c->lo);
    set_reg(c, T0, (u32)((s32)R(T0) >> 10));
    set_reg(c, T1, R(T0) + R(V1));
    store_half(c, R(T2) + 0x4, R(T1));
    load_byte(c, V0, R(T6) + 0xb);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T3) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(T2) = R(T2) + 0x6;
        if (guest_branch(c, taken))
            goto L_8003576C;
    }
L_80035834:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_80035840(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V1, R(A0) + 0x30c);
    load_half(c, T7, R(SP) + 0x10);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) << 10;
        if (guest_branch(c, taken))
            goto L_800358F0;
    }
    load_word(c, V0, R(A0) + 0x40);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0xb);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(T2) = 0;
        if (guest_branch(c, taken))
            goto L_80035A9C;
    }
    set_reg(c, T1, R(A0));
    set_reg(c, V1, R(A0));
L_80035874:;
    load_word(c, T0, R(V1) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(T0) == 0))
        goto L_800358C4;
    load_half(c, A2, R(T1) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(A2) & R(A3));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) & R(T7);
        if (guest_branch(c, taken))
            goto L_800358C4;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_800358C4;
    load_signed_half(c, V0, R(A1));
    guest_nop(c);
    store_word(c, R(T0) + 0x40, R(V0));
    load_signed_half(c, V0, R(A1) + 0x2);
    guest_nop(c);
    store_word(c, R(T0) + 0x44, R(V0));
    load_signed_half(c, V0, R(A1) + 0x4);
    guest_nop(c);
    store_word(c, R(T0) + 0x48, R(V0));
L_800358C4:;
    set_reg(c, T1, R(T1) + 0x2);
    set_reg(c, V1, R(V1) + 0x4);
    load_word(c, V0, R(A0) + 0x40);
    set_reg(c, T2, R(T2) + 0x1);
    load_byte(c, V0, R(V0) + 0xb);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0x6;
        if (guest_branch(c, taken))
            goto L_80035874;
    }
    guest_branch(c, true);
    goto L_80035A9C;
L_800358F0:;
    nc_div(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V1) != 0))
        goto L_80035900;
    nc_break(c, 0x800358fc, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80035900:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(V1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_80035918;
    }
    if (guest_branch(c, R(V0) != R(AT)))
        goto L_80035918;
    nc_break(c, 0x80035914, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_80035918:;
    set_reg(c, T3, c->lo);
    set_reg(c, T2, 0);
    load_word(c, V0, R(A0) + 0x40);
    set_reg(c, V1, 0x400);
    load_byte(c, V0, R(V0) + 0xb);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(V1) - R(T3);
        if (guest_branch(c, taken))
            goto L_80035A9C;
    }
    set_reg(c, T6, 0x7fff);
    set_reg(c, T5, R(A0));
    set_reg(c, T4, R(A0));
L_80035944:;
    load_word(c, T0, R(T4) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(T0) == 0))
        goto L_80035A78;
    load_half(c, A2, R(T5) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(A2) & R(A3));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) & R(T7);
        if (guest_branch(c, taken))
            goto L_80035A78;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_80035A78;
    load_signed_half(c, T1, R(A1));
    load_word(c, A2, R(T0) + 0x40);
    guest_nop(c);
    set_reg(c, V0, R(A2) - R(T1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003598C;
    set_reg(c, V0, 0 - R(V0));
L_8003598C:;
    set_reg(c, V0, (s32)R(T6) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_800359C8;
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T3), R(T1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    set_reg(c, V0, R(V0) + R(T1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800359C0;
    set_reg(c, V0, R(V0) + 0x3ff);
L_800359C0:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 10));
    store_word(c, R(T0) + 0x40, R(V0));
L_800359C8:;
    load_signed_half(c, T1, R(A1) + 0x2);
    load_word(c, A2, R(T0) + 0x44);
    guest_nop(c);
    set_reg(c, V0, R(A2) - R(T1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800359E4;
    set_reg(c, V0, 0 - R(V0));
L_800359E4:;
    set_reg(c, V0, (s32)R(T6) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80035A20;
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T3), R(T1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    set_reg(c, V0, R(V0) + R(T1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80035A18;
    set_reg(c, V0, R(V0) + 0x3ff);
L_80035A18:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 10));
    store_word(c, R(T0) + 0x44, R(V0));
L_80035A20:;
    load_signed_half(c, T1, R(A1) + 0x4);
    load_word(c, A2, R(T0) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(A2) - R(T1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80035A3C;
    set_reg(c, V0, 0 - R(V0));
L_80035A3C:;
    set_reg(c, V0, (s32)R(T6) < (s32)R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80035A78;
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T3), R(T1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    set_reg(c, V0, R(V0) + R(T1));
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80035A70;
    set_reg(c, V0, R(V0) + 0x3ff);
L_80035A70:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 10));
    store_word(c, R(T0) + 0x48, R(V0));
L_80035A78:;
    set_reg(c, T5, R(T5) + 0x2);
    set_reg(c, T4, R(T4) + 0x4);
    load_word(c, V0, R(A0) + 0x40);
    set_reg(c, T2, R(T2) + 0x1);
    load_byte(c, V0, R(V0) + 0xb);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0x6;
        if (guest_branch(c, taken))
            goto L_80035944;
    }
L_80035A9C:;
    guest_return(c);
    return true;
}

bool nc_psx2_80035AA4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    set_reg(c, A2, R(A2) << 1);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A2) + 0x200);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, 0x400);
    set_reg(c, S3, R(S3) - R(S1));
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A1) << 1);
    set_reg(c, S1, R(S1) - R(S2));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0) << 5);
    set_reg(c, A0, R(S0));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S5));
    MEM_W32(R(SP) + 0x20, R(S4));
    guest_call(c, 0x8003531c, 0x80035ae8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V1, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) >> 31);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 1));
    set_reg(c, V0, 0x2000);
    set_reg(c, S4, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(S0) < 16384);
    {
        const bool taken = R(V0) == 0;
        R(S5) = R(S2);
        if (guest_branch(c, taken))
            goto L_80035B48;
    }
    R(A0) = R(S0);
    guest_call(c, 0x80035338, 0x80035b18);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(S2), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S1), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + 0x2000);
    R(V0) = (u32)((s32)R(V0) >> 14);
    guest_branch(c, true);
    goto L_80035B80;
L_80035B48:;
    R(A0) = R(S0) - 0x4000;
    guest_call(c, 0x8003531c, 0x80035b50);
    nc_mult(c, R(S1), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, A0, c->lo);
    set_reg(c, V1, 0x4000);
    set_reg(c, V1, R(V1) - R(V0));
    nc_mult(c, R(S3), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(A0) + R(V1));
    set_reg(c, V0, R(V0) + 0x2000);
    set_reg(c, V0, (u32)((s32)R(V0) >> 14));
    set_reg(c, V0, R(V0) + R(S5));
L_80035B80:;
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

bool nc_psx2_80035C4C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x50);
    store_word(c, R(SP) + 0x40, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x48, R(S4));
    set_reg(c, S4, R(A1));
    store_word(c, R(SP) + 0x44, R(S3));
    set_reg(c, S3, R(A2));
    store_word(c, R(SP) + 0x4c, R(RA));
    store_word(c, R(SP) + 0x3c, R(S1));
    store_word(c, R(SP) + 0x38, R(S0));
    set_reg(c, A2, R(S3));
L_80035C78:;
    set_reg(c, A3, R(SP) + 0x28);
    load_word(c, A1, R(S2));
    set_reg(c, V0, R(SP) + 0x2c);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, R(SP) + 0x30);
    store_word(c, R(SP) + 0x14, R(V0));
    load_word(c, A0, R(A1) + 0x14);
    R(A1) = R(A1) + 0x2c;
    guest_call(c, 0x80035ba8, 0x80035c9c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800361D0;
    }
    load_word(c, V1, R(SP) + 0x2c);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80035CD4;
    load_word(c, A0, R(SP) + 0x30);
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(A1) = 0x2fff;
        if (guest_branch(c, taken))
            goto L_80035CD4;
    }
    set_reg(c, A2, 0x1);
    R(A3) = R(S2);
    guest_call(c, 0x8006c2e4, 0x80035cd0);
    load_word(c, V1, R(SP) + 0x2c);
L_80035CD4:;
    set_reg(c, V0, 0x2);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80035CFC;
    load_word(c, A0, R(SP) + 0x30);
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(A1) = 0x2fff;
        if (guest_branch(c, taken))
            goto L_80035CFC;
    }
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80035cfc);
L_80035CFC:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0xe);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xb;
        if (guest_branch(c, taken))
            goto L_80035D34;
    }
    load_word(c, A0, R(S2));
    load_word(c, V0, R(SP) + 0x30);
    load_word(c, V1, R(A0) + 0x10);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    store_word(c, R(A0) + 0x8, R(V0));
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0xb);
L_80035D34:;
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80035D4C;
    }
    load_word(c, V0, R(S2) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S2) + 0x30, R(V0));
L_80035D4C:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0xc);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x1b;
        if (guest_branch(c, taken))
            goto L_80035D78;
    }
    set_reg(c, V1, 0xbfff0000);
    load_word(c, V0, R(S2) + 0x30);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S2) + 0x30, R(V0));
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x1b);
L_80035D78:;
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x57;
        if (guest_branch(c, taken))
            goto L_80035D88;
    }
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80035E4C;
L_80035D88:;
    load_word(c, V0, R(S2));
    load_word(c, V1, R(SP) + 0x30);
    load_word(c, V0, R(V0) + 0x10);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, A0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_80035E30;
    R(A1) = R(SP) + 0x18;
    guest_call(c, 0x800348fc, 0x80035db4);
    set_reg(c, S1, 0);
L_80035DB8:;
    load_signed_half(c, S0, R(SP) + 0x18);
    if (guest_branch(c, R(S1) == 0))
        goto L_80035DD8;
    R(A0) = 0x7f;
    guest_call(c, 0x8001a6c8, 0x80035dcc);
    set_reg(c, V0, R(S0) + R(V0));
    MEM_W16(R(SP) + 0x20, (u16)R(V0));
    guest_branch(c, true);
    goto L_80035DDC;
L_80035DD8:;
    store_half(c, R(SP) + 0x20, R(S0));
L_80035DDC:;
    load_half(c, V0, R(SP) + 0x1a);
    load_signed_half(c, S0, R(SP) + 0x1c);
    {
        const bool taken = R(S1) == 0;
        MEM_W16(R(SP) + 0x22, (u16)R(V0));
        if (guest_branch(c, taken))
            goto L_80035E00;
    }
    R(A0) = 0x7f;
    guest_call(c, 0x8001a6c8, 0x80035df4);
    set_reg(c, V0, R(S0) + R(V0));
    MEM_W16(R(SP) + 0x24, (u16)R(V0));
    guest_branch(c, true);
    goto L_80035E04;
L_80035E00:;
    store_half(c, R(SP) + 0x24, R(S0));
L_80035E04:;
    set_reg(c, A0, R(SP) + 0x20);
    set_reg(c, A1, 0x8);
    set_reg(c, A3, R(S1) << 13);
    set_reg(c, V0, 0x4);
    store_half(c, R(SP) + 0x26, R(V0));
    load_word(c, A2, R(S2) + 0x28);
    R(S1) = R(S1) + 0x1;
    guest_call(c, 0x80058b9c, 0x80035e24);
    set_reg(c, V0, (s32)R(S1) < 4);
    if (guest_branch(c, R(V0) != 0))
        goto L_80035DB8;
L_80035E30:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x1b);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x1f;
        if (guest_branch(c, taken))
            goto L_80035E54;
    }
    set_reg(c, A0, 0);
    R(A1) = R(S2);
    guest_call(c, 0x800473e8, 0x80035e4c);
L_80035E4C:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x1f);
L_80035E54:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80035E94;
    load_word(c, V1, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < 3072);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 3;
        if (guest_branch(c, taken))
            goto L_80035E94;
    }
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) | 0x800);
    store_word(c, R(V0), R(V1));
L_80035E94:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x21);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x37;
        if (guest_branch(c, taken))
            goto L_80035EE4;
    }
    load_word(c, A1, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A1) < 3072);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x5;
        if (guest_branch(c, taken))
            goto L_80035EE0;
    }
    load_half(c, V1, R(S2) + 0x38);
    guest_nop(c);
    set_reg(c, A0, R(V1) & 0xffff);
    {
        const bool taken = R(A0) == R(V0);
        R(V0) = R(V1) + 0x1;
        if (guest_branch(c, taken))
            goto L_80035EDC;
    }
    store_half(c, R(S2) + 0x38, R(V0));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S2));
    store_half(c, R(V0) + 0x3a, R(A1));
L_80035EDC:;
    load_word(c, V1, R(SP) + 0x2c);
L_80035EE0:;
    set_reg(c, V0, 0x37);
L_80035EE4:;
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_80035F08;
    }
    load_word(c, V1, R(S2));
    guest_nop(c);
    store_byte(c, R(V1) + 0x35, R(V0));
    load_word(c, V1, R(S2));
    load_word(c, V0, R(SP) + 0x30);
    guest_nop(c);
    store_half(c, R(V1) + 0x4c, R(V0));
L_80035F08:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x39);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x3a;
        if (guest_branch(c, taken))
            goto L_80035F3C;
    }
    load_word(c, V1, R(S2));
    set_reg(c, V0, 0x1);
    store_byte(c, R(V1) + 0x35, R(V0));
    load_word(c, V1, R(S2));
    load_word(c, V0, R(SP) + 0x30);
    guest_nop(c);
    store_half(c, R(V1) + 0x4c, R(V0));
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x3a);
L_80035F3C:;
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_80035F60;
    }
    load_word(c, V1, R(S2));
    guest_nop(c);
    store_byte(c, R(V1) + 0x35, R(V0));
    load_word(c, V1, R(S2));
    load_word(c, V0, R(SP) + 0x30);
    guest_nop(c);
    store_half(c, R(V1) + 0x4c, R(V0));
L_80035F60:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x2a);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2b;
        if (guest_branch(c, taken))
            goto L_80035F84;
    }
    load_word(c, V1, R(S2));
    set_reg(c, V0, 0x4);
    store_byte(c, R(V1) + 0x35, R(V0));
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x2b);
L_80035F84:;
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x5;
        if (guest_branch(c, taken))
            goto L_80035F98;
    }
    load_word(c, V1, R(S2));
    guest_nop(c);
    store_byte(c, R(V1) + 0x35, R(V0));
L_80035F98:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x50);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x51;
        if (guest_branch(c, taken))
            goto L_80035FEC;
    }
    set_reg(c, A0, R(SP) + 0x18);
    load_word(c, V0, R(SP) + 0x30);
    set_reg(c, A1, 0x4);
    store_half(c, R(SP) + 0x1e, R(V0));
    load_half(c, V0, R(S2) + 0x18);
    set_reg(c, A2, 0x00400000);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(SP) + 0x18, R(V0));
    load_half(c, V0, R(S2) + 0x1a);
    set_reg(c, A2, R(A2) | 0x4040);
    store_half(c, R(SP) + 0x1a, R(V0));
    load_half(c, V0, R(S2) + 0x1c);
    set_reg(c, A3, 0);
    MEM_W16(R(SP) + 0x1c, (u16)R(V0));
    guest_call(c, 0x80058b9c, 0x80035fe4);
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x51);
L_80035FEC:;
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_80036004;
    }
    load_word(c, V0, R(S2) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S2) + 0x30, R(V0));
L_80036004:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x52);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x48;
        if (guest_branch(c, taken))
            goto L_8003602C;
    }
    load_word(c, V0, R(S2) + 0x2c);
    set_reg(c, V1, (u32)-5);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S2) + 0x2c, R(V0));
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x48);
L_8003602C:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036078;
    load_word(c, V1, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < 3072);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 3;
        if (guest_branch(c, taken))
            goto L_80036078;
    }
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V0) + R(V1));
    load_word(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (u32)-16385;
        if (guest_branch(c, taken))
            goto L_80036078;
    }
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(A0), R(V0));
L_80036078:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x49);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x4a;
        if (guest_branch(c, taken))
            goto L_800360D4;
    }
    load_word(c, V1, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < 3072);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) << 3;
        if (guest_branch(c, taken))
            goto L_800360CC;
    }
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V0) + R(V1));
    load_word(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (u32)-4097;
        if (guest_branch(c, taken))
            goto L_800360CC;
    }
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(A0), R(V0));
L_800360CC:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x4a);
L_800360D4:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036128;
    load_half(c, V0, R(S2) + 0x38);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80036128;
    load_half(c, V1, R(S2) + 0x3a);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V0) + R(V1));
    load_word(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (u32)-16385;
        if (guest_branch(c, taken))
            goto L_80036128;
    }
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(A0), R(V0));
L_80036128:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x4b);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x59;
        if (guest_branch(c, taken))
            goto L_8003618C;
    }
    load_half(c, V0, R(S2) + 0x38);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x59;
        if (guest_branch(c, taken))
            goto L_8003618C;
    }
    load_half(c, V1, R(S2) + 0x3a);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A0, R(V0) + R(V1));
    load_word(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (u32)-4097;
        if (guest_branch(c, taken))
            goto L_80036184;
    }
    set_reg(c, V0, R(V1) & R(V0));
    store_word(c, R(A0), R(V0));
L_80036184:;
    load_word(c, V1, R(SP) + 0x2c);
    set_reg(c, V0, 0x59);
L_8003618C:;
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x5b;
        if (guest_branch(c, taken))
            goto L_800361B4;
    }
    set_reg(c, A0, R(S2));
    load_word(c, A2, R(SP) + 0x28);
    R(A1) = R(S4);
    guest_call(c, 0x80038290, 0x800361a4);
    R(A0) = R(S2);
    guest_call(c, 0x80034a50, 0x800361ac);
    guest_branch(c, true);
    goto L_800361D0;
L_800361B4:;
    {
        const bool taken = R(V1) != R(V0);
        R(A2) = R(S3);
        if (guest_branch(c, taken))
            goto L_80035C78;
    }
    load_word(c, V0, R(S2) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x8);
    MEM_W32(R(S2) + 0x2c, R(V0));
    guest_branch(c, true);
    goto L_80035C78;
L_800361D0:;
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

bool nc_psx2_800361F4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x8);
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, T1, R(V0) >> 24);
    set_reg(c, V1, 0);
    set_reg(c, A1, R(A1) & 0xff);
    set_reg(c, T0, R(A1));
    load_signed_half(c, V0, R(A0) + 0x25c);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A3) = R(A0) + 0x25c;
        if (guest_branch(c, taken))
            goto L_80036294;
    }
    set_reg(c, V0, R(A3) + R(V1));
L_80036220:;
    load_byte(c, V0, R(V0) + 0x2);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(A1)))
        goto L_80036280;
    load_half(c, V0, R(A3));
    set_reg(c, A1, R(V1));
    set_reg(c, V0, R(V0) - 0x1);
    store_half(c, R(A3), R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) + R(A1);
        if (guest_branch(c, taken))
            goto L_800362D8;
    }
L_80036254:;
    load_byte(c, V1, R(V0) + 0x3);
    load_byte(c, A0, R(V0) + 0x5);
    store_byte(c, R(V0) + 0x2, R(V1));
    store_byte(c, R(V0) + 0x4, R(A0));
    load_signed_half(c, V0, R(A3));
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, V0, (s32)R(A1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A3) + R(A1);
        if (guest_branch(c, taken))
            goto L_80036254;
    }
    guest_branch(c, true);
    goto L_800362D8;
L_80036280:;
    load_signed_half(c, V0, R(A3));
    set_reg(c, V1, R(V1) + 0x1);
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A3) + R(V1);
        if (guest_branch(c, taken))
            goto L_80036220;
    }
L_80036294:;
    load_signed_half(c, V1, R(A3));
    set_reg(c, V0, 0x2);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A3) + R(V1);
        if (guest_branch(c, taken))
            goto L_800362D8;
    }
    store_byte(c, R(V0) + 0x2, R(T0));
    load_signed_half(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, V0, R(A3) + R(V0));
    store_byte(c, R(V0) + 0x4, R(T1));
    load_half(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, V1, R(V0) + 0x1);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(A3) + R(V0));
    store_half(c, R(A3), R(V1));
    store_byte(c, R(V0) + 0x6, R(A2));
L_800362D8:;
    set_reg(c, SP, R(SP) + 0x8);
    guest_return(c);
    return true;
}

bool nc_psx2_80036400(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x60);
    store_word(c, R(SP) + 0x50, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x54, R(S1));
    set_reg(c, S1, R(A2));
    store_word(c, R(SP) + 0x58, R(RA));
    set_reg(c, A1, R(S0) + 0x32e);
L_8003641C:;
    set_reg(c, V0, R(SP) + 0x44);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, R(SP) + 0x48);
    set_reg(c, A2, R(S1));
    store_word(c, R(SP) + 0x14, R(V0));
    load_word(c, A0, R(S0) + 0x44);
    R(A3) = R(SP) + 0x40;
    guest_call(c, 0x80035ba8, 0x8003643c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800365D0;
    }
    load_word(c, V1, R(SP) + 0x44);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036470;
    load_word(c, A1, R(SP) + 0x48);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80036470;
    }
    R(A1) = R(A1) - 0x1;
    guest_call(c, 0x8003516c, 0x8003646c);
    load_word(c, V1, R(SP) + 0x44);
L_80036470:;
    set_reg(c, V0, 0x9);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036494;
    load_word(c, A1, R(SP) + 0x48);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80036494;
    }
    R(A1) = R(A1) - 0x1;
    guest_call(c, 0x80035258, 0x80036494);
L_80036494:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xb);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xc;
        if (guest_branch(c, taken))
            goto L_800364C4;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8003c6ec, 0x800364ac);
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2);
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xc);
L_800364C4:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800364E4;
    R(A0) = R(S0);
    guest_call(c, 0x8003c778, 0x800364d4);
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, (u32)-3);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_800364E4:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xe);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x29;
        if (guest_branch(c, taken))
            goto L_80036540;
    }
    load_word(c, V1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) != 0))
        goto L_80036538;
    store_byte(c, R(S0) + 0x391, R(V1));
    load_word(c, V0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    store_word(c, R(S0) + 0x274, R(V0));
L_80036538:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x29);
L_80036540:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8003658C;
    load_word(c, V1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003658C;
    store_byte(c, R(S0) + 0x390, R(V1));
    load_word(c, V0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    store_word(c, R(S0) + 0x278, R(V0));
L_8003658C:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x2f);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x30;
        if (guest_branch(c, taken))
            goto L_800365B4;
    }
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x1);
    store_word(c, R(S0) + 0x2cc, R(V0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x30);
L_800365B4:;
    {
        const bool taken = R(V1) != R(V0);
        R(A1) = R(S0) + 0x32e;
        if (guest_branch(c, taken))
            goto L_8003641C;
    }
    load_word(c, V0, R(S0) + 0x2cc);
    set_reg(c, V1, (u32)-2);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S0) + 0x2cc, R(V0));
    guest_branch(c, true);
    goto L_8003641C;
L_800365D0:;
    load_word(c, RA, R(SP) + 0x58);
    load_word(c, S1, R(SP) + 0x54);
    load_word(c, S0, R(SP) + 0x50);
    set_reg(c, SP, R(SP) + 0x60);
    guest_return(c);
    return true;
}

bool nc_psx2_800365E8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x70);
    store_word(c, R(SP) + 0x54, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x60, R(S4));
    set_reg(c, S4, R(A1));
    store_word(c, R(SP) + 0x64, R(S5));
    set_reg(c, S5, R(A2));
    store_word(c, R(SP) + 0x5c, R(S3));
    set_address(c, S3, 0x800cac78);
    store_word(c, R(SP) + 0x68, R(RA));
    store_word(c, R(SP) + 0x58, R(S2));
    store_word(c, R(SP) + 0x50, R(S0));
    set_reg(c, A1, R(S1) + 0x32c);
L_80036620:;
    set_reg(c, A2, R(S5));
L_80036624:;
    set_reg(c, V0, R(SP) + 0x44);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, R(SP) + 0x48);
    store_word(c, R(SP) + 0x14, R(V0));
    load_word(c, A0, R(S1) + 0x40);
    R(A3) = R(SP) + 0x40;
    guest_call(c, 0x80035ba8, 0x80036640);
    if (guest_branch(c, R(V0) == 0))
        goto L_800375E0;
    load_word(c, V0, R(SP) + 0x44);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8003670C;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x6;
        if (guest_branch(c, taken))
            goto L_80036694;
    }
    load_byte(c, V1, R(S1) + 0x39b);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036694;
    set_address(c, V1, 0x800ce9c8);
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_word(c, R(V1), R(V0));
L_80036694:;
    load_word(c, A0, R(S1) + 0x40);
    load_word(c, A2, R(SP) + 0x40);
    R(A1) = R(S4);
    guest_call(c, 0x80035504, 0x800366a4);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S4));
    set_reg(c, V0, (u32)-1);
    store_word(c, R(SP) + 0x10, R(V0));
    load_word(c, A2, R(SP) + 0x40);
    R(A3) = 0x3f00;
    guest_call(c, 0x80035840, 0x800366c0);
    load_byte(c, V0, R(SP) + 0x48);
    load_word(c, V1, R(S1) + 0x264);
    store_byte(c, R(S1) + 0x38f, R(V0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    store_word(c, R(S1) + 0x268, R(V1));
    load_word(c, A1, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        MEM_W32(R(S1) + 0x264, R(A1));
        if (guest_branch(c, taken))
            goto L_8003670C;
    }
    load_word(c, A0, R(S1) + 0x20);
    R(A2) = R(SP) + 0x20;
    guest_call(c, 0x8003433c, 0x800366f4);
    load_word(c, V0, R(SP) + 0x20);
    guest_nop(c);
    store_half(c, R(S1) + 0x2a4, R(V0));
    load_word(c, V0, R(SP) + 0x28);
    guest_nop(c);
    store_half(c, R(S1) + 0x2a8, R(V0));
L_8003670C:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x3);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_80036760;
    }
    load_word(c, A1, R(SP) + 0x40);
    R(A0) = R(S1);
    guest_call(c, 0x80035354, 0x80036728);
    R(A0) = R(S1);
    guest_call(c, 0x800353b0, 0x80036730);
    load_word(c, V0, R(SP) + 0x40);
    load_half(c, A0, R(S1) + 0x350);
    load_word(c, A1, R(S1) + 0x2dc);
    store_word(c, R(S1) + 0x324, R(V0));
    load_word(c, V1, R(SP) + 0x48);
    load_half(c, V0, R(S1) + 0x344);
    store_half(c, R(S1) + 0x34a, R(A0));
    store_half(c, R(S1) + 0x35e, R(A1));
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S1) + 0x344, R(V0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x4);
L_80036760:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036780;
    load_word(c, V0, R(SP) + 0x48);
    load_half(c, V1, R(S1) + 0x346);
    load_half(c, A0, R(S1) + 0x352);
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S1) + 0x346, R(V1));
    store_half(c, R(S1) + 0x34c, R(A0));
L_80036780:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x5);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x6;
        if (guest_branch(c, taken))
            goto L_800367B0;
    }
    load_word(c, V0, R(SP) + 0x48);
    load_half(c, V1, R(S1) + 0x348);
    load_half(c, A0, R(S1) + 0x354);
    set_reg(c, V1, R(V1) + R(V0));
    store_half(c, R(S1) + 0x348, R(V1));
    store_half(c, R(S1) + 0x34e, R(A0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x6);
L_800367B0:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036888;
    load_word(c, V0, R(S1) + 0x2c8);
    load_word(c, V1, R(S1) + 0x330);
    set_reg(c, V0, R(V0) | 0x400);
    set_reg(c, V1, R(V1) & 0x1000);
    {
        const bool taken = R(V1) == 0;
        MEM_W32(R(S1) + 0x2c8, R(V0));
        if (guest_branch(c, taken))
            goto L_8003686C;
    }
    set_reg(c, A2, R(SP) + 0x30);
    load_word(c, A0, R(S1) + 0x27c);
    load_word(c, A1, R(S1) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80024b70, 0x800367e8);
    if (guest_branch(c, R(V0) == 0))
        goto L_80036878;
    load_word(c, V0, R(SP) + 0x30);
    load_signed_half(c, S0, R(S1) + 0x350);
    set_reg(c, V0, R(V0) & 0x1000);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003682C;
    load_signed_half(c, V0, R(SP) + 0x3a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_8003682C;
    }
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, 0x00010000);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S1) + 0x2c8, R(V0));
    guest_call(c, 0x80039910, 0x8003682c);
L_8003682C:;
    load_word(c, V0, R(SP) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_80036878;
    load_signed_half(c, V0, R(SP) + 0x38);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0xfffe0000;
        if (guest_branch(c, taken))
            goto L_8003686C;
    }
    set_reg(c, V1, R(V1) | 0xffff);
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, A0, R(S1));
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(S1) + 0x2c8, R(V0));
    guest_branch(c, true);
    goto L_80036870;
L_8003686C:;
    set_reg(c, A0, R(S1));
L_80036870:;
    guest_call(c, 0x80039910, 0x80036878);
L_80036878:;
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, (u32)-22529);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x330, R(V0));
L_80036888:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x2c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800368B0;
    }
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, (u32)-8193);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x2c8, R(V0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x1);
L_800368B0:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800368D0;
    load_word(c, A1, R(SP) + 0x48);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_800368D0;
    }
    R(A1) = R(A1) - 0x1;
    guest_call(c, 0x8003516c, 0x800368d0);
L_800368D0:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x9);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800368FC;
    load_word(c, A1, R(SP) + 0x48);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_800368FC;
    }
    R(A1) = R(A1) - 0x1;
    guest_call(c, 0x80035258, 0x800368f8);
    load_word(c, V1, R(SP) + 0x44);
L_800368FC:;
    set_reg(c, V0, 0x3e);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036924;
    load_word(c, A2, R(SP) + 0x48);
    guest_nop(c);
    {
        const bool taken = R(A2) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_80036924;
    }
    load_word(c, A1, R(S1) + 0x264);
    R(A3) = 0x2fff;
    guest_call(c, 0x80034d68, 0x80036924);
L_80036924:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xb);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xc;
        if (guest_branch(c, taken))
            goto L_80036954;
    }
    R(A0) = R(S1);
    guest_call(c, 0x8003c6ec, 0x8003693c);
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x2);
    store_word(c, R(S1) + 0x2c8, R(V0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xc);
L_80036954:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036974;
    R(A0) = R(S1);
    guest_call(c, 0x8003c778, 0x80036964);
    load_word(c, V0, R(S1) + 0x2c8);
    set_reg(c, V1, (u32)-3);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x2c8, R(V0));
L_80036974:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xe);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x29;
        if (guest_branch(c, taken))
            goto L_800369D0;
    }
    load_word(c, V1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(S1));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) != 0))
        goto L_800369C8;
    store_byte(c, R(S1) + 0x391, R(V1));
    load_word(c, V0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    store_word(c, R(S1) + 0x274, R(V0));
L_800369C8:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x29);
L_800369D0:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036A1C;
    load_word(c, V1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(S1));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) != 0))
        goto L_80036A1C;
    store_byte(c, R(S1) + 0x390, R(V1));
    load_word(c, V0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    store_word(c, R(S1) + 0x278, R(V0));
L_80036A1C:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x2d);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x2e;
        if (guest_branch(c, taken))
            goto L_80036A6C;
    }
    load_word(c, A1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(A1) + 0x4);
    set_reg(c, V0, 0x01000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A0) = 0x02000000;
        if (guest_branch(c, taken))
            goto L_80036A64;
    }
    set_reg(c, V0, R(V1) & R(A0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1) | R(A0);
        if (guest_branch(c, taken))
            goto L_80036A64;
    }
    store_word(c, R(A1) + 0x4, R(V0));
    set_reg(c, V0, 0x1e);
    store_half_at(c, 0x800d7c30, R(V0));
L_80036A64:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x2e);
L_80036A6C:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036A98;
    load_byte(c, V0, R(S1) + 0x392);
    guest_nop(c);
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_80036A98;
    }
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x2c8, R(V0));
L_80036A98:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x2f);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x30;
        if (guest_branch(c, taken))
            goto L_80036AC0;
    }
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x1);
    store_word(c, R(S1) + 0x2cc, R(V0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x30);
L_80036AC0:;
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = (u32)-2;
        if (guest_branch(c, taken))
            goto L_80036AD8;
    }
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x2cc, R(V0));
L_80036AD8:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x33);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x12;
        if (guest_branch(c, taken))
            goto L_80036B30;
    }
    load_word(c, V0, R(S1) + 0x2c8);
    load_word(c, V1, R(S1) + 0x274);
    set_reg(c, V0, R(V0) | 0x4);
    {
        const bool taken = R(V1) == 0;
        MEM_W32(R(S1) + 0x2c8, R(V0));
        if (guest_branch(c, taken))
            goto L_80036B28;
    }
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80036B28;
    load_byte(c, V1, R(S1) + 0x391);
    guest_nop(c);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V1, R(V1) + R(S1));
    load_half(c, V0, R(V1) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x90);
    store_half(c, R(V1) + 0x10c, R(V0));
L_80036B28:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x12);
L_80036B30:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036B48;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x10);
    store_word(c, R(S1) + 0x2c8, R(V0));
L_80036B48:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x34);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x1a;
        if (guest_branch(c, taken))
            goto L_80036BA4;
    }
    set_reg(c, V0, (u32)-5);
    load_word(c, A0, R(S1) + 0x2c8);
    load_word(c, V1, R(S1) + 0x274);
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V1) == 0;
        MEM_W32(R(S1) + 0x2c8, R(V0));
        if (guest_branch(c, taken))
            goto L_80036B9C;
    }
    set_reg(c, V0, R(A0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_80036B9C;
    load_byte(c, V1, R(S1) + 0x391);
    guest_nop(c);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V1, R(V1) + R(S1));
    load_half(c, V0, R(V1) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xff6f);
    store_half(c, R(V1) + 0x10c, R(V0));
L_80036B9C:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x1a);
L_80036BA4:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036BF0;
    load_word(c, V1, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_80036BCC;
    }
    set_reg(c, V0, R(V1) | R(V0));
    MEM_W32(R(S1) + 0x2c8, R(V0));
    guest_branch(c, true);
    goto L_80036BF0;
L_80036BCC:;
    load_word(c, A0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(A0) - 0x1);
    set_reg(c, V0, R(V0) < 0xdu);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_80036BF0;
    }
    set_reg(c, V0, R(V1) | R(V0));
    store_word(c, R(S1) + 0x2c8, R(V0));
    store_byte(c, R(S1) + 0x3a1, R(A0));
L_80036BF0:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x35);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x3d;
        if (guest_branch(c, taken))
            goto L_80036C18;
    }
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x40);
    store_word(c, R(S1) + 0x2c8, R(V0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x3d);
L_80036C18:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036C30;
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x1000);
    store_word(c, R(S1) + 0x330, R(V0));
L_80036C30:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x24);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x3f;
        if (guest_branch(c, taken))
            goto L_80036C5C;
    }
    set_reg(c, V1, 0xffff0000);
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, R(V1) | 0x7fff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x330, R(V0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x3f);
L_80036C5C:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036C74;
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x8000);
    store_word(c, R(S1) + 0x330, R(V0));
L_80036C74:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x65);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x1b;
        if (guest_branch(c, taken))
            goto L_80036CF8;
    }
    load_word(c, A1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(A1) & 0xff);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, A3, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(A3) == 0;
        R(V0) = (u32)((s32)R(A1) >> 8);
        if (guest_branch(c, taken))
            goto L_80036CF4;
    }
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, S0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(S0) == 0;
        R(V0) = 0x1b;
        if (guest_branch(c, taken))
            goto L_80036CF8;
    }
    load_word(c, V0, R(A3));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_80036CF4;
    }
    set_reg(c, A1, R(A1) << 16);
    load_byte(c, A2, R(V0) + 0x4c);
    set_reg(c, A1, (u32)((s32)R(A1) >> 16));
    store_word(c, R(V0) + 0x4, 0);
    store_word(c, R(S0) + 0x4, R(A3));
    store_word(c, R(A3), R(S0));
    R(A2) = R(A2) - 0x1;
    guest_call(c, 0x800361f4, 0x80036cf0);
    load_word(c, V1, R(SP) + 0x44);
L_80036CF4:;
    set_reg(c, V0, 0x1b);
L_80036CF8:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80036DE4;
    load_word(c, V1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, A0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(V1) << 1;
        if (guest_branch(c, taken))
            goto L_80036DD8;
    }
    set_reg(c, V0, R(V0) + R(S1));
    load_half(c, V0, R(V0) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    if (guest_branch(c, R(V0) != 0))
        goto L_80036DD8;
    R(A1) = R(SP) + 0x18;
    guest_call(c, 0x80034828, 0x80036d40);
    set_reg(c, S2, 0);
L_80036D44:;
    load_signed_half(c, S0, R(SP) + 0x18);
    if (guest_branch(c, R(S2) == 0))
        goto L_80036D64;
    R(A0) = 0x7f;
    guest_call(c, 0x8001a6c8, 0x80036d58);
    set_reg(c, V0, R(S0) + R(V0));
    MEM_W16(R(S1) + 0x2ac, (u16)R(V0));
    guest_branch(c, true);
    goto L_80036D68;
L_80036D64:;
    store_half(c, R(S1) + 0x2ac, R(S0));
L_80036D68:;
    load_half(c, V0, R(SP) + 0x1a);
    guest_nop(c);
    store_half(c, R(S1) + 0x2ae, R(V0));
    load_signed_half(c, S0, R(SP) + 0x1c);
    if (guest_branch(c, R(S2) == 0))
        goto L_80036D94;
    R(A0) = 0x7f;
    guest_call(c, 0x8001a6c8, 0x80036d88);
    set_reg(c, V0, R(S0) + R(V0));
    MEM_W16(R(S1) + 0x2b0, (u16)R(V0));
    guest_branch(c, true);
    goto L_80036D98;
L_80036D94:;
    store_half(c, R(S1) + 0x2b0, R(S0));
L_80036D98:;
    set_reg(c, A0, R(S1));
    set_reg(c, V0, 0x4);
    MEM_W16(R(S1) + 0x2b2, (u16)R(V0));
    guest_call(c, 0x800472d8, 0x80036da8);
    set_reg(c, A0, R(S1) + 0x2ac);
    set_reg(c, A1, 0x8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, R(V0) + 0x4000);
    set_reg(c, A3, 0 - R(V0));
    load_word(c, A2, R(S1) + 0x2e0);
    R(S2) = R(S2) + 0x1;
    guest_call(c, 0x80058b9c, 0x80036dcc);
    set_reg(c, V0, (s32)R(S2) < 4);
    if (guest_branch(c, R(V0) != 0))
        goto L_80036D44;
L_80036DD8:;
    set_reg(c, A0, R(S1));
    R(A1) = 0;
    guest_call(c, 0x800473e8, 0x80036de4);
L_80036DE4:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x27);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x16;
        if (guest_branch(c, taken))
            goto L_80036E3C;
    }
    load_word(c, V0, R(S1) + 0x18);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x16;
        if (guest_branch(c, taken))
            goto L_80036E3C;
    }
    load_word(c, V0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00400000;
        if (guest_branch(c, taken))
            goto L_80036E34;
    }
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x2cc, R(V0));
L_80036E34:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x16);
L_80036E3C:;
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x00400000;
        if (guest_branch(c, taken))
            goto L_80036EE4;
    }
    load_word(c, V0, R(S1) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_80036EE4;
    }
    load_word(c, V1, R(S1) + 0x18);
    guest_nop(c);
    load_half(c, V0, R(V1) + 0x5a);
    load_word(c, S0, R(V1) + 0x4);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, A3, R(V0) + 0x4c);
    guest_nop(c);
    store_word(c, R(A3) + 0x4, R(S0));
    store_word(c, R(S0), R(A3));
    store_half(c, R(S0) + 0x14, 0);
    store_half(c, R(S0) + 0x12, 0);
    store_half(c, R(S0) + 0x10, 0);
    load_word(c, V0, R(S1) + 0x18);
    guest_nop(c);
    load_signed_half(c, V0, R(V0) + 0x20);
    guest_nop(c);
    store_word(c, R(S0) + 0x40, R(V0));
    load_word(c, V0, R(S1) + 0x18);
    set_reg(c, A2, 0);
    load_signed_half(c, V0, R(V0) + 0x22);
    set_reg(c, V1, 0xffbf0000);
    store_word(c, R(S0) + 0x44, R(V0));
    load_word(c, V0, R(S1) + 0x18);
    set_reg(c, V1, R(V1) | 0xffff);
    load_signed_half(c, V0, R(V0) + 0x24);
    set_reg(c, A1, R(S0));
    store_word(c, R(S0) + 0x48, R(V0));
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, A3, 0x1f00);
    store_word(c, R(S1) + 0x18, 0);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x2cc, R(V0));
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x8005162c, 0x80036ee4);
L_80036EE4:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x28);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x41;
        if (guest_branch(c, taken))
            goto L_800370F4;
    }
    load_word(c, V0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, A3, R(V0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(A3) == 0))
        goto L_800370F0;
    load_word(c, S0, R(A3) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(S0) == 0;
        R(V0) = 0x41;
        if (guest_branch(c, taken))
            goto L_800370F4;
    }
    load_word(c, V0, R(S1) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80036F54;
    load_word(c, V0, R(S1) + 0x10);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80036F54;
    load_word(c, V0, R(S1) + 0x14);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x41;
        if (guest_branch(c, taken))
            goto L_800370F4;
    }
L_80036F54:;
    store_word(c, R(A3) + 0x4, 0);
    store_word(c, R(S0), 0);
    load_word(c, V1, R(S1) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_80036F7C;
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(S0)))
        goto L_80036FBC;
L_80036F7C:;
    load_word(c, V1, R(S1) + 0x10);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_80036F9C;
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(S0)))
        goto L_80036FBC;
L_80036F9C:;
    load_word(c, V1, R(S1) + 0x14);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_80036FC0;
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(S0)))
        goto L_80036FC0;
L_80036FBC:;
    store_word(c, R(S1) + 0x18, R(V1));
L_80036FC0:;
    load_word(c, A1, R(S1) + 0x18);
    guest_nop(c);
    load_word(c, A0, R(A1) + 0x4);
    R(A1) = R(A1) + 0x18;
    guest_call(c, 0x80034828, 0x80036fd4);
    load_word(c, V0, R(S1) + 0x18);
    guest_nop(c);
    store_half(c, R(V0) + 0x34, 0);
    load_word(c, V1, R(S1) + 0x18);
    load_word(c, V0, R(S1) + 0x2dc);
    guest_nop(c);
    store_half(c, R(V1) + 0x36, R(V0));
    load_word(c, V0, R(S1) + 0x18);
    guest_nop(c);
    store_half(c, R(V0) + 0x1e, 0);
    load_word(c, A0, R(S1) + 0x18);
    set_reg(c, V1, 0xbfff0000);
    load_word(c, V0, R(A0) + 0x2c);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A0) + 0x2c, R(V0));
    load_word(c, V1, R(S1) + 0x18);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x40);
    guest_nop(c);
    store_half(c, R(V1) + 0x20, R(V0));
    load_word(c, V1, R(S1) + 0x18);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x44);
    guest_nop(c);
    store_half(c, R(V1) + 0x22, R(V0));
    load_word(c, V1, R(S1) + 0x18);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x4);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x48);
    guest_nop(c);
    store_half(c, R(V1) + 0x24, R(V0));
    load_word(c, V0, R(S1) + 0x18);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, V1, 0x4000);
    store_word(c, R(V0) + 0x40, R(V1));
    load_word(c, V0, R(S1) + 0x18);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x44, 0);
    load_word(c, V0, R(S1) + 0x18);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x4);
    set_reg(c, A0, R(S1));
    MEM_W32(R(V0) + 0x48, R(V1));
    guest_call(c, 0x800472d8, 0x800370a8);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, R(S0));
    load_word(c, V1, R(S1) + 0x18);
    set_reg(c, A2, 0x100);
    load_word(c, A3, R(V1) + 0x4);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, V1, R(A3) + 0x48);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(A3) + 0x48, R(V1));
    load_word(c, V1, R(S1) + 0x18);
    load_word(c, V0, R(SP) + 0x48);
    set_reg(c, A3, 0x1f00);
    store_half(c, R(V1) + 0x5a, R(V0));
    set_reg(c, V0, 0x1e00);
    MEM_W32(R(SP) + 0x10, R(V0));
    guest_call(c, 0x8005162c, 0x800370ec);
    load_word(c, V1, R(SP) + 0x44);
L_800370F0:;
    set_reg(c, V0, 0x41);
L_800370F4:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80037164;
    load_word(c, V1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (u32)((s32)R(V1) >> 8);
        if (guest_branch(c, taken))
            goto L_80037164;
    }
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_80037164;
    }
    set_reg(c, A1, 0xa);
    set_reg(c, V0, R(V1) & 0xffff);
    load_byte(c, A3, R(S1) + 0x389);
    set_reg(c, V1, 0x80000000);
    set_reg(c, A3, R(A3) << 16);
    set_reg(c, A3, R(V0) | R(A3));
    load_word(c, V0, R(S1) + 0x2cc);
    load_word(c, A2, R(S1) + 0x2e4);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S1) + 0x2cc, R(V0));
    guest_call(c, 0x80058b9c, 0x80037164);
L_80037164:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x42);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x58;
        if (guest_branch(c, taken))
            goto L_80037184;
    }
    R(A0) = R(S1);
    guest_call(c, 0x8005e554, 0x8003717c);
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x58);
L_80037184:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800371E4;
    load_word(c, V1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0xff);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (u32)((s32)R(V1) >> 8);
        if (guest_branch(c, taken))
            goto L_800371E4;
    }
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_800371E4;
    }
    set_reg(c, A1, 0xe);
    set_reg(c, V0, R(V1) & 0xffff);
    load_byte(c, A3, R(S1) + 0x389);
    load_word(c, A2, R(S1) + 0x2e4);
    set_reg(c, A3, R(A3) << 16);
    R(A3) = R(V0) | R(A3);
    guest_call(c, 0x80058b9c, 0x800371e4);
L_800371E4:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x50);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x53;
        if (guest_branch(c, taken))
            goto L_80037244;
    }
    set_reg(c, A0, R(SP) + 0x18);
    load_word(c, V0, R(SP) + 0x48);
    set_reg(c, A1, 0x4);
    store_half(c, R(SP) + 0x1e, R(V0));
    load_word(c, V0, R(S1) + 0x27c);
    set_reg(c, A2, 0x00400000);
    set_reg(c, V0, 0 - R(V0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_half(c, R(SP) + 0x18, R(V0));
    load_word(c, V0, R(S1) + 0x2dc);
    set_reg(c, A2, R(A2) | 0x4040);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(SP) + 0x1a, R(V0));
    load_word(c, V0, R(S1) + 0x284);
    set_reg(c, A3, 0);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    MEM_W16(R(SP) + 0x1c, (u16)R(V0));
    guest_call(c, 0x80058b9c, 0x8003723c);
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x53);
L_80037244:;
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0xf7ff0000;
        if (guest_branch(c, taken))
            goto L_8003725C;
    }
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S1) + 0x330, R(V0));
L_8003725C:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x54);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x55;
        if (guest_branch(c, taken))
            goto L_8003727C;
    }
    R(A0) = R(S1);
    guest_call(c, 0x8004be3c, 0x80037274);
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x55);
L_8003727C:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8003728C;
    R(A0) = R(S1);
    guest_call(c, 0x8004be90, 0x8003728c);
L_8003728C:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x5a);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x5c;
        if (guest_branch(c, taken))
            goto L_800372B4;
    }
    load_word(c, V0, R(S1) + 0x330);
    set_reg(c, V1, 0x40000000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x330, R(V0));
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0x5c);
L_800372B4:;
    {
        const bool taken = R(V1) != R(V0);
        R(V1) = 0x20000000;
        if (guest_branch(c, taken))
            goto L_800372CC;
    }
    load_word(c, V0, R(S1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S1) + 0x330, R(V0));
L_800372CC:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xc8);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xc9;
        if (guest_branch(c, taken))
            goto L_80037348;
    }
    load_word(c, V1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, A3, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(A3) == 0;
        R(V1) = R(V1) << 1;
        if (guest_branch(c, taken))
            goto L_80037340;
    }
    set_reg(c, V1, R(V1) + R(S1));
    load_half(c, V0, R(V1) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x80);
    store_half(c, R(V1) + 0x10c, R(V0));
    load_word(c, S0, R(A3) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_80037340;
    load_byte(c, V1, R(S0) + 0x4c);
    guest_nop(c);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V1, R(S1) + R(V1));
    load_half(c, V0, R(V1) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xff7f);
    store_half(c, R(V1) + 0x10a, R(V0));
L_80037340:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xc9);
L_80037348:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80037408;
    load_word(c, V0, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, A3, R(V0) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(A3) == 0))
        goto L_80037408;
    load_word(c, S0, R(A3) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S0) == 0))
        goto L_80037408;
    load_byte(c, V0, R(S0) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, A1, R(S1) + R(V0));
    load_half(c, A0, R(A1) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) & 0xff7f;
        if (guest_branch(c, taken))
            goto L_80037408;
    }
    load_word(c, V1, R(GP) + 0x244);
    store_half(c, R(A1) + 0x10a, R(V0));
    load_word(c, V0, R(V1));
    set_reg(c, V1, 0x02000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_800373D4;
    }
    set_reg(c, A1, 0x15);
    load_byte(c, A3, R(S0) + 0x4c);
    set_reg(c, A2, 0);
    R(A3) = R(A3) - 0x1;
    guest_call(c, 0x80058b9c, 0x800373d4);
L_800373D4:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x01000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_80037408;
    }
    set_reg(c, A1, 0x16);
    load_byte(c, A3, R(S0) + 0x4c);
    set_reg(c, A2, guest_hi(0x800d4c9c));
    load_signed_half(c, A2, 0x800d4c9c);
    R(A3) = R(A3) - 0x1;
    guest_call(c, 0x80058b9c, 0x80037408);
L_80037408:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xca);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xcc;
        if (guest_branch(c, taken))
            goto L_80037454;
    }
    load_word(c, V1, R(SP) + 0x48);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(V1) << 1;
        if (guest_branch(c, taken))
            goto L_8003744C;
    }
    set_reg(c, V1, R(V1) + R(S1));
    load_half(c, V0, R(V1) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xff7f);
    store_half(c, R(V1) + 0x10c, R(V0));
L_8003744C:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xcc);
L_80037454:;
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xcd;
        if (guest_branch(c, taken))
            goto L_8003746C;
    }
    set_reg(c, V0, 0x1);
    store_half_at(c, 0x800d4c98, R(V0));
    set_reg(c, V0, 0xcd);
L_8003746C:;
    {
        const bool taken = R(V1) != R(V0);
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_80037498;
    }
    set_reg(c, A1, 0xc);
    set_reg(c, V1, 0x80000000);
    load_byte(c, A3, R(S1) + 0x389);
    load_word(c, A2, R(S1) + 0x2e4);
    load_word(c, V0, R(S1) + 0x2cc);
    set_reg(c, A3, R(A3) << 16);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S1) + 0x2cc, R(V0));
    guest_call(c, 0x80058b9c, 0x80037498);
L_80037498:;
    load_byte(c, V0, R(S1) + 0x392);
    guest_nop(c);
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0xdd;
        if (guest_branch(c, taken))
            goto L_80037578;
    }
    load_word(c, V1, R(SP) + 0x44);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0xe5;
        if (guest_branch(c, taken))
            goto L_80037580;
    }
    load_signed_half(c, V0, R(S3));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 8);
    store_word(c, R(S1) + 0x27c, R(V0));
    load_signed_half(c, V0, R(S3) + 0x4);
    set_reg(c, A1, 0x000f0000);
    set_reg(c, V0, R(V0) << 8);
    store_word(c, R(S1) + 0x284, R(V0));
    load_word(c, V0, R(S3) + 0x8);
    load_word(c, V1, R(S3) + 0xc);
    load_word(c, A0, R(S3) + 0x10);
    load_word(c, A2, R(S3) + 0x14);
    store_word(c, R(S1) + 0x28c, R(V0));
    store_word(c, R(S1) + 0x290, R(V1));
    store_word(c, R(S1) + 0x294, R(A0));
    store_word(c, R(S1) + 0x298, R(A2));
    load_word(c, V0, R(S1) + 0x2d0);
    set_reg(c, A1, R(A1) | 0xfff0);
    set_reg(c, V0, R(V0) & 0x4000);
    store_word(c, R(S1) + 0x2d0, R(V0));
    load_word(c, V1, R(S3) + 0x18);
    set_reg(c, A0, R(S1));
    set_reg(c, V0, R(V0) | R(V1));
    set_reg(c, V0, R(V0) | 0x320);
    set_reg(c, V0, R(V0) & R(A1));
    store_word(c, R(S1) + 0x2d0, R(V0));
    load_word(c, A2, R(S3) + 0x20);
    R(A1) = R(S3) + 0x24;
    guest_call(c, 0x800538d8, 0x80037530);
    load_signed_half(c, V0, R(S3) + 0x1c);
    load_word(c, V1, R(S1) + 0x2d0);
    set_reg(c, V0, R(V0) << 24);
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S1) + 0x2d0, R(V1));
    load_signed_half(c, V0, R(S3) + 0x1e);
    set_reg(c, A0, R(S1));
    set_reg(c, V0, R(V0) << 28);
    set_reg(c, V1, R(V1) | R(V0));
    MEM_W32(R(S1) + 0x2d0, R(V1));
    guest_call(c, 0x80045de8, 0x8003755c);
    R(A0) = R(S1);
    guest_call(c, 0x80039994, 0x80037564);
    load_word(c, V0, R(S1) + 0x2d0);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x1);
    MEM_W32(R(S1) + 0x2d0, R(V0));
    guest_branch(c, true);
    goto L_800375E0;
L_80037578:;
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xe5);
L_80037580:;
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800375A8;
    load_signed_half(c, A0, R(SP) + 0x48);
    guest_call(c, 0x8002e4e4, 0x80037594);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(V0);
        if (guest_branch(c, taken))
            goto L_800375A8;
    }
    set_reg(c, A1, 0);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x800375a8);
L_800375A8:;
    load_word(c, V0, R(S1) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(S1) + 0x32c;
        if (guest_branch(c, taken))
            goto L_80036620;
    }
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, 0xe6);
    {
        const bool taken = R(V1) != R(V0);
        R(A2) = R(S5);
        if (guest_branch(c, taken))
            goto L_80036624;
    }
    load_word(c, V0, R(S1) + 0x2d0);
    set_reg(c, V1, 0x00080000);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(S1) + 0x2d0, R(V0));
    guest_branch(c, true);
    goto L_80036624;
L_800375E0:;
    load_word(c, RA, R(SP) + 0x68);
    load_word(c, S5, R(SP) + 0x64);
    load_word(c, S4, R(SP) + 0x60);
    load_word(c, S3, R(SP) + 0x5c);
    load_word(c, S2, R(SP) + 0x58);
    load_word(c, S1, R(SP) + 0x54);
    load_word(c, S0, R(SP) + 0x50);
    set_reg(c, SP, R(SP) + 0x70);
    guest_return(c);
    return true;
}

bool nc_psx2_80037608(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, T0, R(A0));
    load_signed_half(c, T3, R(T0) + 0x344);
    guest_nop(c);
    if (guest_branch(c, R(T3) != 0))
        goto L_8003762C;
    load_signed_half(c, V0, R(T0) + 0x350);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003771C;
L_8003762C:;
    load_word(c, V0, R(T0) + 0x324);
    load_signed_half(c, V1, R(T0) + 0x346);
    set_reg(c, A3, R(A1) - R(V0));
    nc_mult(c, R(V1), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, 0x1b4e0000);
    load_signed_half(c, A1, R(T0) + 0x34c);
    set_reg(c, V0, c->lo);
    set_reg(c, A2, R(A2) | 0x81b5);
    set_reg(c, A1, R(V0) + R(A1));
    nc_mult(c, R(A1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T4, c->hi);
    load_signed_half(c, V0, R(T0) + 0x348);
    guest_nop(c);
    nc_mult(c, R(V0), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    set_reg(c, A0, R(A3) << 3);
    set_reg(c, A0, 0 - R(A0));
    nc_mult(c, R(A3), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, 0x55550000);
    set_reg(c, V0, R(V0) | 0x5556);
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T2, c->hi);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T3), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V1, R(T0) + 0x34e);
    set_reg(c, T3, c->lo);
    set_reg(c, V1, R(T1) + R(V1));
    guest_nop(c);
    nc_mult(c, R(V1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, (u32)((s32)R(A1) >> 31));
    set_reg(c, V0, (u32)((s32)R(T4) >> 6));
    set_reg(c, V0, R(V0) - R(A1));
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    load_signed_half(c, A1, R(T0) + 0x354);
    load_signed_half(c, A3, R(T0) + 0x352);
    set_reg(c, A0, R(T2) - R(A0));
    store_half(c, R(T0) + 0x352, R(V0));
    set_reg(c, T1, c->hi);
    set_reg(c, A0, R(A0) + R(T3));
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    nc_mult(c, R(A0), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(T1) >> 6));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, (u32)((s32)R(A0) >> 31));
    store_half(c, R(T0) + 0x354, R(V0));
    load_half(c, V1, R(T0) + 0x354);
    load_half(c, V0, R(T0) + 0x352);
    set_reg(c, V1, R(V1) - R(A1));
    store_half(c, R(T0) + 0x358, R(V1));
    load_signed_half(c, V1, R(T0) + 0x34a);
    set_reg(c, V0, R(V0) - R(A3));
    store_half(c, R(T0) + 0x356, R(V0));
    set_reg(c, A2, c->hi);
    set_reg(c, V0, (u32)((s32)R(A2) >> 6));
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W16(R(T0) + 0x350, (u16)R(V0));
    guest_branch(c, true);
    goto L_80037784;
L_8003771C:;
    load_word(c, V0, R(T0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) == 0))
        goto L_80037784;
    load_word(c, V1, R(T0) + 0x304);
    load_word(c, V0, R(T0) + 0x2fc);
    guest_nop(c);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(T0) + 0x346);
    set_reg(c, A3, R(V0) << 4);
    nc_mult(c, R(V1), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, c->lo);
    load_signed_half(c, V0, R(T0) + 0x348);
    guest_nop(c);
    nc_mult(c, R(V0), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(T0) + 0x304);
    guest_nop(c);
    store_word(c, R(T0) + 0x2fc, R(V0));
    set_reg(c, V0, (u32)((s32)R(A2) >> 16));
    store_half(c, R(T0) + 0x356, R(V0));
    set_reg(c, V1, c->lo);
    set_reg(c, V0, (u32)((s32)R(V1) >> 16));
    store_half(c, R(T0) + 0x358, R(V0));
L_80037784:;
    guest_return(c);
    return true;
}

bool nc_psx2_8003778C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x2c, R(S3));
    store_word(c, R(SP) + 0x24, R(S1));
    MEM_W32(R(SP) + 0x20, R(S0));
    guest_call(c, 0x8004d27c, 0x800377ac);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003795C;
    load_word(c, V1, R(S2) + 0x8);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_8003795C;
    load_word(c, A0, R(V1) + 0x27c);
    guest_nop(c);
    store_word(c, R(SP) + 0x10, R(A0));
    load_word(c, A1, R(V1) + 0x284);
    guest_nop(c);
    store_word(c, R(SP) + 0x18, R(A1));
    load_byte(c, V0, R(S2) + 0x397);
    load_byte(c, V1, R(V1) + 0x397);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) + 0x60);
    store_word(c, R(SP) + 0x14, R(V0));
    load_word(c, V0, R(S2) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, S0, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(S0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(S2) + 0x284);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) - R(A1));
    set_reg(c, S3, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(S3), R(S3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    R(A0) = R(V1) + R(A3);
    guest_call(c, 0x800475e4, 0x80037828);
    load_word(c, V1, R(SP) + 0x14);
    set_reg(c, S1, R(V0));
    set_reg(c, V0, (s32)R(S1) < (s32)R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) - R(S1);
        if (guest_branch(c, taken))
            goto L_80037850;
    }
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80037848;
    set_reg(c, V0, R(V0) + 0x3);
L_80037848:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, S1, R(S1) + R(V0));
L_80037850:;
    load_signed_half(c, V0, R(S2) + 0x29c);
    guest_nop(c);
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    load_signed_half(c, V0, R(S2) + 0x2a0);
    guest_nop(c);
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    R(A0) = R(V1) + R(A3);
    guest_call(c, 0x800475e4, 0x80037878);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(V1) << 8);
    set_reg(c, V0, R(S1) << 1);
    set_reg(c, V0, R(V0) + R(S1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) - R(S1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, A1, R(S3));
    nc_div(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(V0) != 0))
        goto L_800378AC;
    nc_break(c, 0x800378a8, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_800378AC:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(V0) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800378C4;
    }
    if (guest_branch(c, R(V1) != R(AT)))
        goto L_800378C4;
    nc_break(c, 0x800378c0, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800378C4:;
    set_reg(c, S3, c->lo);
    R(A0) = R(S0);
    guest_call(c, 0x80047684, 0x800378d0);
    set_reg(c, S0, R(V0) << 4);
    load_byte(c, V1, R(S2) + 0x398);
    set_reg(c, V0, 0x7);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x16;
        if (guest_branch(c, taken))
            goto L_800378EC;
    }
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800378F4;
L_800378EC:;
    R(S0) = R(S0) - R(S3);
    guest_branch(c, true);
    goto L_800378F8;
L_800378F4:;
    set_reg(c, S0, R(S0) + R(S3));
L_800378F8:;
    set_reg(c, S0, R(S0) & 0xffff);
    R(A0) = R(S0);
    guest_call(c, 0x80035338, 0x80037904);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S0));
    load_word(c, V0, R(SP) + 0x10);
    load_word(c, V1, R(S2) + 0x27c);
    set_reg(c, A2, c->lo);
    set_reg(c, A1, (u32)((s32)R(A2) >> 6));
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) - R(V1));
    MEM_W16(R(S2) + 0x29c, (u16)R(V0));
    guest_call(c, 0x8003531c, 0x80037934);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x18);
    load_word(c, V1, R(S2) + 0x284);
    set_reg(c, A2, c->lo);
    set_reg(c, A0, (u32)((s32)R(A2) >> 6));
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, R(V1) - R(V0));
    store_half(c, R(S2) + 0x2a0, R(V1));
L_8003795C:;
    load_word(c, RA, R(SP) + 0x30);
    load_word(c, S3, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8003797C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x34, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x38, R(RA));
    store_word(c, R(SP) + 0x30, R(S2));
    store_word(c, R(SP) + 0x2c, R(S1));
    store_word(c, R(SP) + 0x28, R(S0));
    load_word(c, A1, R(S3) + 0x264);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_80037D00;
    load_byte(c, V0, R(A1) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(S3) + R(V0));
    load_half(c, V0, R(V0) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80037D00;
    load_word(c, A0, R(S3) + 0x20);
    R(A2) = R(SP) + 0x10;
    guest_call(c, 0x8003433c, 0x800379d8);
    load_word(c, V1, R(S3) + 0x264);
    load_word(c, V0, R(S3) + 0x268);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80037B0C;
    load_signed_half(c, V0, R(S3) + 0x344);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80037A54;
    load_signed_half(c, V0, R(S3) + 0x350);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80037A54;
    load_word(c, V0, R(S3) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80037A54;
    load_word(c, V0, R(SP) + 0x10);
    load_half(c, V1, R(S3) + 0x2a4);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 8);
    store_half(c, R(S3) + 0x29c, R(V0));
    load_word(c, V0, R(SP) + 0x18);
    load_half(c, V1, R(S3) + 0x2a8);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 8);
    MEM_W16(R(S3) + 0x2a0, (u16)R(V0));
    guest_branch(c, true);
    goto L_80037B04;
L_80037A54:;
    load_word(c, V0, R(S3) + 0x20);
    guest_nop(c);
    load_half(c, S2, R(V0) + 0x48);
    R(A0) = R(S2);
    guest_call(c, 0x8003531c, 0x80037a68);
    set_reg(c, A0, R(S2));
    R(S0) = R(V0);
    guest_call(c, 0x80035338, 0x80037a74);
    set_reg(c, S0, R(S0) << 16);
    load_signed_half(c, V1, R(S3) + 0x356);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    nc_mult(c, R(S0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, A1, c->lo);
    load_signed_half(c, V1, R(S3) + 0x358);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S2));
    set_reg(c, V1, c->lo);
    set_reg(c, S1, R(A1) - R(V1));
    R(S1) = (u32)((s32)R(S1) >> 14);
    guest_call(c, 0x80035338, 0x80037aac);
    set_reg(c, A0, R(S2));
    R(S0) = R(V0);
    guest_call(c, 0x8003531c, 0x80037ab8);
    set_reg(c, S0, R(S0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    load_signed_half(c, V1, R(S3) + 0x356);
    set_reg(c, S0, 0 - R(S0));
    nc_mult(c, R(S0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, A0, c->lo);
    load_signed_half(c, V1, R(S3) + 0x358);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S1, 0 - R(S1));
    set_reg(c, S1, R(S1) << 8);
    store_half(c, R(S3) + 0x2a0, R(S1));
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(A0) - R(V1));
    set_reg(c, A0, (u32)((s32)R(V0) >> 14));
    set_reg(c, V0, 0 - R(A0));
    set_reg(c, V0, R(V0) << 8);
    store_half(c, R(S3) + 0x29c, R(V0));
L_80037B04:;
    R(A0) = R(S3);
    guest_call(c, 0x8003778c, 0x80037b0c);
L_80037B0C:;
    load_signed_half(c, V0, R(S3) + 0x344);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80037B2C;
    load_signed_half(c, V0, R(S3) + 0x350);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_80037B58;
L_80037B2C:;
    load_half(c, V0, R(S3) + 0x350);
    load_half(c, V1, R(S3) + 0x34a);
    load_half(c, A0, R(S3) + 0x2a6);
    set_reg(c, V0, R(V0) - R(V1));
    load_half(c, V1, R(S3) + 0x2a6);
    store_half(c, R(S3) + 0x29e, R(V0));
    set_reg(c, V0, R(V0) - R(A0));
    store_half(c, R(S3) + 0x29e, R(V0));
    set_reg(c, V1, R(V1) + R(V0));
    MEM_W16(R(S3) + 0x2a6, (u16)R(V1));
    guest_branch(c, true);
    goto L_80037C30;
L_80037B58:;
    load_word(c, V0, R(S3) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x200);
    {
        const bool taken = R(V0) == 0;
        R(A1) = 0x55550000;
        if (guest_branch(c, taken))
            goto L_80037BD8;
    }
    load_signed_half(c, V1, R(S3) + 0x36e);
    load_signed_half(c, A0, R(S3) + 0x36c);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, AT, guest_hi(0x80081be4));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, V0, R(AT) + lo(0x80081be4));
    guest_nop(c);
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, R(A1) | 0x5556);
    set_reg(c, V1, R(V1) + 0x200);
    set_reg(c, V1, R(V1) & 0xfff);
    store_half(c, R(S3) + 0x36e, R(V1));
    load_word(c, V0, R(S3) + 0x2dc);
    set_reg(c, A3, c->lo);
    set_reg(c, A0, (u32)((s32)R(A3) >> 14));
    set_reg(c, V0, R(A0) + R(V0));
    load_word(c, A0, R(SP) + 0x14);
    load_word(c, V1, R(S3) + 0x280);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) + R(V1));
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, A3, c->hi);
    set_reg(c, V0, R(A3) - R(V0));
    set_reg(c, V1, R(V1) - R(V0));
    MEM_W32(R(S3) + 0x280, R(V1));
    guest_branch(c, true);
    goto L_80037C2C;
L_80037BD8:;
    set_reg(c, A2, 0x55550000);
    set_reg(c, A2, R(A2) | 0x5556);
    load_word(c, A1, R(S3) + 0x280);
    load_word(c, V1, R(S3) + 0x2dc);
    load_word(c, A0, R(SP) + 0x14);
    set_reg(c, V0, 0 - R(A1));
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, A3, c->hi);
    set_reg(c, V0, R(A3) - R(V0));
    set_reg(c, V0, R(A1) + R(V0));
    {
        const bool taken = R(V0) != R(A1);
        MEM_W32(R(S3) + 0x280, R(V0));
        if (guest_branch(c, taken))
            goto L_80037C2C;
    }
    load_word(c, V0, R(S3) + 0x2dc);
    load_word(c, V1, R(SP) + 0x14);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, 0 - R(V0));
    store_word(c, R(S3) + 0x280, R(V0));
L_80037C2C:;
    store_half(c, R(S3) + 0x29e, 0);
L_80037C30:;
    load_word(c, V0, R(SP) + 0x10);
    guest_nop(c);
    store_half(c, R(S3) + 0x2a4, R(V0));
    load_word(c, V0, R(SP) + 0x18);
    guest_nop(c);
    store_half(c, R(S3) + 0x2a8, R(V0));
    load_word(c, V0, R(S3) + 0x330);
    set_reg(c, V1, 0x00400000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80037C80;
    load_word(c, V0, R(S3) + 0x304);
    load_word(c, A0, R(S3) + 0x308);
    load_word(c, V1, R(S3) + 0x30c);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
    if (guest_branch(c, R(V1) != 0))
        goto L_80037C80;
    store_half(c, R(S3) + 0x2a0, 0);
    store_half(c, R(S3) + 0x29c, 0);
L_80037C80:;
    load_word(c, V0, R(S3) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00400000;
        if (guest_branch(c, taken))
            goto L_80037CD8;
    }
    load_word(c, V0, R(S3) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80037CD8;
    load_byte(c, V0, R(S3) + 0x399);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 0x1);
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_80037CD0;
    }
    load_byte(c, V1, R(S3) + 0x38a);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_80037CD8;
L_80037CD0:;
    store_half(c, R(S3) + 0x2a0, 0);
    store_half(c, R(S3) + 0x29c, 0);
L_80037CD8:;
    load_word(c, V0, R(S3) + 0x2d0);
    set_reg(c, V1, 0x00040000);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80037CF4;
    store_half(c, R(S3) + 0x2a0, 0);
    store_half(c, R(S3) + 0x29c, 0);
L_80037CF4:;
    load_word(c, V0, R(S3) + 0x264);
    guest_nop(c);
    store_word(c, R(S3) + 0x268, R(V0));
L_80037D00:;
    load_word(c, RA, R(SP) + 0x38);
    load_word(c, S3, R(SP) + 0x34);
    load_word(c, S2, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_80037D20(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x18, R(RA));
    load_word(c, A3, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(A3) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(A2) = 0x20;
        if (guest_branch(c, taken))
            goto L_80037D50;
    }
    set_reg(c, A2, 0x80);
L_80037D50:;
    set_reg(c, V0, 0xfffe0000);
    set_reg(c, V0, R(V0) | 0xffff);
    set_reg(c, V1, 0xfffd0000);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, T1, 0x00010000);
    set_reg(c, T1, R(T1) | 0x86a0);
    set_reg(c, T0, 0x00010000);
    set_reg(c, V0, R(A3) & R(V0));
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_word(c, A0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(T0) = R(T0) | 0x86a0;
        if (guest_branch(c, taken))
            goto L_80037DA8;
    }
    load_signed_half(c, V1, R(S1) + 0x8);
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    {
        const bool taken = (s32)R(V0) >= 0;
        R(T0) = R(V0);
        if (guest_branch(c, taken))
            goto L_80037DA8;
    }
    set_reg(c, T0, 0 - R(T0));
L_80037DA8:;
    set_reg(c, A1, R(A0) & 0x1000);
    {
        const bool taken = R(A1) == 0;
        R(V0) = (s32)R(A2) < (s32)R(T1);
        if (guest_branch(c, taken))
            goto L_80037DD4;
    }
    load_signed_half(c, V1, R(S1) + 0xa);
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    {
        const bool taken = (s32)R(V0) >= 0;
        R(T1) = R(V0);
        if (guest_branch(c, taken))
            goto L_80037DD0;
    }
    set_reg(c, T1, 0 - R(T1));
L_80037DD0:;
    set_reg(c, V0, (s32)R(A2) < (s32)R(T1));
L_80037DD4:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = (s32)R(A2) < (s32)R(T0);
        if (guest_branch(c, taken))
            goto L_80037E9C;
    }
    set_reg(c, V0, 0x08000000);
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) & 0x1;
        if (guest_branch(c, taken))
            goto L_80037E44;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_80037E08;
    }
    set_reg(c, V0, R(A0) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80037E08;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x80037e08);
L_80037E08:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_80037E28;
    }
    load_half(c, V0, R(S1) + 0xe);
    R(V0) = R(V0) << 2;
    guest_branch(c, true);
    goto L_800380D4;
L_80037E28:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80037E68;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x80037e44);
L_80037E44:;
    load_word(c, V0, R(S1));
    set_reg(c, V1, 0x10000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x00020000;
        if (guest_branch(c, taken))
            goto L_80037E68;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_80037E68:;
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    set_reg(c, V1, 0x00010000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
    load_signed_half(c, V0, R(S1) + 0xa);
    guest_nop(c);
    store_word(c, R(S0) + 0x2dc, R(V0));
    load_half(c, V0, R(S1) + 0xe);
    R(V0) = R(V0) << 2;
    guest_branch(c, true);
    goto L_8003810C;
L_80037E9C:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80037F2C;
    }
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) & 0x1;
        if (guest_branch(c, taken))
            goto L_80037EF4;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80037EC8;
    if (guest_branch(c, (s32)R(A0) >= 0))
        goto L_80037EC8;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x80037ec8);
L_80037EC8:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    if (guest_branch(c, R(V0) != 0))
        goto L_800380C8;
    load_word(c, V0, R(S1));
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_80037F14;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x80037ef4);
L_80037EF4:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) >= 0;
        R(V1) = 0x00020000;
        if (guest_branch(c, taken))
            goto L_80037F14;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
L_80037F14:;
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
    load_signed_half(c, V0, R(S1) + 0x8);
    MEM_W32(R(S0) + 0x2dc, R(V0));
    guest_branch(c, true);
    goto L_80038100;
L_80037F2C:;
    if (guest_branch(c, R(A1) == 0))
        goto L_80038014;
    load_signed_half(c, V1, R(S1) + 0xa);
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_80038014;
    }
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A3) & 0x1;
        if (guest_branch(c, taken))
            goto L_80037FB0;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_80037F74;
    }
    set_reg(c, V0, R(A0) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80037F74;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x80037f74);
L_80037F74:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_80037F94;
    }
    load_half(c, V0, R(S1) + 0xe);
    R(V0) = R(V0) << 2;
    guest_branch(c, true);
    goto L_800380D4;
L_80037F94:;
    load_word(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80037FB0;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x80037fb0);
L_80037FB0:;
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x02000000;
        if (guest_branch(c, taken))
            goto L_80037FE8;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80037FE8;
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
    load_half(c, V0, R(S1) + 0xe);
    R(V0) = R(V0) << 2;
    guest_branch(c, true);
    goto L_800380D4;
L_80037FE8:;
    load_signed_half(c, V0, R(S1) + 0xa);
    set_reg(c, V1, 0x00010000);
    store_word(c, R(S0) + 0x2dc, R(V0));
    load_word(c, V0, R(S0) + 0x2c8);
    load_half(c, A0, R(S1) + 0x4);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x2c8, R(V0));
    store_half(c, R(S0) + 0x360, R(A0));
    load_half(c, V0, R(S1) + 0xe);
    R(V0) = R(V0) << 2;
    guest_branch(c, true);
    goto L_8003810C;
L_80038014:;
    load_word(c, A0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_80038120;
    load_signed_half(c, V1, R(S1) + 0x8);
    load_word(c, V0, R(S0) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80038120;
    }
    set_reg(c, V0, R(A0) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003809C;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) != 0))
        goto L_80038070;
    if (guest_branch(c, (s32)R(A0) >= 0))
        goto L_80038070;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x80038070);
L_80038070:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    if (guest_branch(c, R(V0) != 0))
        goto L_800380C8;
    load_word(c, V0, R(S1));
    guest_nop(c);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_8003809C;
    R(A0) = R(S0);
    guest_call(c, 0x80034d2c, 0x8003809c);
L_8003809C:;
    load_word(c, V1, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x02000000;
        if (guest_branch(c, taken))
            goto L_800380E8;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_800380E8;
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
L_800380C8:;
    load_half(c, V0, R(S1) + 0xc);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
L_800380D4:;
    set_reg(c, AT, guest_hi(0x800d4168));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) + lo(0x800d4168));
    MEM_W32(R(S0) + 0x2e0, R(V0));
    guest_branch(c, true);
    goto L_8003813C;
L_800380E8:;
    load_signed_half(c, V0, R(S1) + 0x8);
    guest_nop(c);
    store_word(c, R(S0) + 0x2dc, R(V0));
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x360, R(V0));
L_80038100:;
    load_half(c, V0, R(S1) + 0xc);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
L_8003810C:;
    set_reg(c, AT, guest_hi(0x800d4168));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) + lo(0x800d4168));
    guest_nop(c);
    store_word(c, R(S0) + 0x2e0, R(V0));
L_80038120:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    if (guest_branch(c, R(V0) == 0))
        goto L_8003813C;
    R(A0) = R(S0);
    guest_call(c, 0x8003d760, 0x8003813c);
L_8003813C:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80038154(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x28, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, V1, 0x00400000);
    store_word(c, R(SP) + 0x34, R(RA));
    store_word(c, R(SP) + 0x30, R(S2));
    store_word(c, R(SP) + 0x2c, R(S1));
    load_word(c, V0, R(S0) + 0x2cc);
    load_word(c, S2, R(S0) + 0x40);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A1) = R(SP) + 0x18;
        if (guest_branch(c, taken))
            goto L_80038274;
    }
    load_word(c, V0, R(S0) + 0x18);
    guest_nop(c);
    load_signed_half(c, V0, R(V0) + 0x26);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S0));
    load_word(c, S1, R(V0) + 0x4c);
    R(A0) = R(S1);
    guest_call(c, 0x80034828, 0x800381a8);
    load_word(c, A0, R(S0) + 0x18);
    load_signed_half(c, V0, R(SP) + 0x1a);
    load_signed_half(c, V1, R(A0) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0xffbf0000;
        if (guest_branch(c, taken))
            goto L_80038274;
    }
    load_word(c, A1, R(A0) + 0x4);
    guest_nop(c);
    store_word(c, R(S1) + 0x4, R(A1));
    store_word(c, R(A1), R(S1));
    store_half(c, R(A1) + 0x14, 0);
    store_half(c, R(A1) + 0x12, 0);
    store_half(c, R(A1) + 0x10, 0);
    load_word(c, V0, R(S0) + 0x18);
    guest_nop(c);
    load_signed_half(c, V0, R(V0) + 0x20);
    guest_nop(c);
    store_word(c, R(A1) + 0x40, R(V0));
    load_word(c, V0, R(S0) + 0x18);
    set_reg(c, V1, R(V1) | 0xffff);
    load_signed_half(c, V0, R(V0) + 0x22);
    guest_nop(c);
    store_word(c, R(A1) + 0x44, R(V0));
    load_word(c, V0, R(S0) + 0x18);
    set_reg(c, A0, R(S0));
    load_signed_half(c, V0, R(V0) + 0x24);
    set_reg(c, A2, 0);
    store_word(c, R(A1) + 0x48, R(V0));
    load_word(c, V0, R(A0) + 0x2cc);
    set_reg(c, A3, 0x1f00);
    store_word(c, R(A0) + 0x18, 0);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A0) + 0x2cc, R(V0));
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x8005162c, 0x80038238);
    load_byte(c, V0, R(S2) + 0xa);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V1) = 0;
        if (guest_branch(c, taken))
            goto L_80038274;
    }
    set_reg(c, A2, 0x16);
    set_reg(c, A1, R(V0));
    load_word(c, A0, R(S2) + 0x1c);
L_80038254:;
    guest_nop(c);
    load_signed_half(c, V0, R(A0));
    guest_nop(c);
    {
        const bool taken = R(V0) == R(A2);
        R(V1) = R(V1) + 0x1;
        if (guest_branch(c, taken))
            goto L_80038274;
    }
    set_reg(c, V0, (s32)R(V1) < (s32)R(A1));
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(A0) + 0x8;
        if (guest_branch(c, taken))
            goto L_80038254;
    }
L_80038274:;
    load_word(c, RA, R(SP) + 0x34);
    load_word(c, S2, R(SP) + 0x30);
    load_word(c, S1, R(SP) + 0x2c);
    load_word(c, S0, R(SP) + 0x28);
    set_reg(c, SP, R(SP) + 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_80038290(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_word(c, A0, R(V0) + 0x14);
    R(S1) = R(A1);
    guest_call(c, 0x80035504, 0x800382b8);
    load_word(c, V1, R(S0));
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x10);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A3) = 0;
        if (guest_branch(c, taken))
            goto L_80038394;
    }
    load_word(c, V0, R(V1) + 0x14);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0xb);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A2) = 0;
        if (guest_branch(c, taken))
            goto L_80038394;
    }
    set_reg(c, A1, R(S1));
L_800382EC:;
    load_word(c, V1, R(V1) + 0x10);
    set_reg(c, V0, R(A2) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, A0, R(V0));
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto L_80038370;
    if (guest_branch(c, R(A3) == 0))
        goto L_80038334;
    load_signed_half(c, V0, R(A1));
    guest_nop(c);
    store_word(c, R(A0) + 0x40, R(V0));
    load_signed_half(c, V0, R(A1) + 0x2);
    guest_nop(c);
    store_word(c, R(A0) + 0x44, R(V0));
    load_signed_half(c, V0, R(A1) + 0x4);
    MEM_W32(R(A0) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_80038370;
L_80038334:;
    load_signed_half(c, V0, R(S1));
    load_signed_half(c, V1, R(S0) + 0x20);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(A0) + 0x40, R(V0));
    load_signed_half(c, V0, R(S1) + 0x2);
    load_signed_half(c, V1, R(S0) + 0x22);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(A0) + 0x44, R(V0));
    load_signed_half(c, V0, R(S1) + 0x4);
    load_signed_half(c, V1, R(S0) + 0x24);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(A0) + 0x48, R(V0));
L_80038370:;
    load_word(c, V1, R(S0));
    set_reg(c, A2, R(A2) + 0x1);
    load_word(c, V0, R(V1) + 0x14);
    set_reg(c, A1, R(A1) + 0x6);
    load_byte(c, V0, R(V0) + 0xb);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A3) = R(A3) + 0x3;
        if (guest_branch(c, taken))
            goto L_800382EC;
    }
L_80038394:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_800383AC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x2c, R(RA));
    store_word(c, R(SP) + 0x28, R(S2));
    store_word(c, R(SP) + 0x24, R(S1));
    load_word(c, A0, R(S0) + 0x40);
    set_reg(c, S1, R(A1));
    load_byte(c, V0, R(A0) + 0x9);
    load_word(c, V1, R(A0) + 0x14);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_half(c, V0, R(V0) - 0x2);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(S2) = R(A3);
        if (guest_branch(c, taken))
            goto L_8003848C;
    }
    guest_call(c, 0x80035504, 0x800383f4);
    load_word(c, V0, R(S0) + 0x40);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0xb);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_800384B4;
    }
    set_reg(c, A1, R(S1));
    set_reg(c, A3, R(S0));
    set_reg(c, A2, R(S0));
L_80038418:;
    load_word(c, V1, R(A2) + 0x4c);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_80038460;
    load_signed_half(c, V0, R(A3) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S2));
    if (guest_branch(c, R(V0) != 0))
        goto L_80038460;
    load_signed_half(c, V0, R(A1));
    guest_nop(c);
    store_word(c, R(V1) + 0x40, R(V0));
    load_signed_half(c, V0, R(A1) + 0x2);
    guest_nop(c);
    store_word(c, R(V1) + 0x44, R(V0));
    load_signed_half(c, V0, R(A1) + 0x4);
    guest_nop(c);
    store_word(c, R(V1) + 0x48, R(V0));
L_80038460:;
    set_reg(c, A3, R(A3) + 0x2);
    set_reg(c, A2, R(A2) + 0x4);
    load_word(c, V0, R(S0) + 0x40);
    set_reg(c, A0, R(A0) + 0x1);
    load_byte(c, V0, R(V0) + 0xb);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A0) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A1) + 0x6;
        if (guest_branch(c, taken))
            goto L_80038418;
    }
    guest_branch(c, true);
    goto L_800384B4;
L_8003848C:;
    set_reg(c, A1, R(S1));
    R(A2) = 0;
    guest_call(c, 0x80035400, 0x80038498);
    set_reg(c, V0, (u32)-1);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    set_reg(c, A2, 0);
    R(A3) = 0;
    guest_call(c, 0x80035840, 0x800384b4);
L_800384B4:;
    load_word(c, RA, R(SP) + 0x2c);
    load_word(c, S2, R(SP) + 0x28);
    load_word(c, S1, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x30);
    guest_return(c);
    return true;
}

bool nc_psx2_80038564(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    load_word(c, A0, R(S0));
    guest_nop(c);
    load_signed_half(c, V1, R(A0) + 0x32);
    guest_nop(c);
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 6));
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(A0) + 0x32, R(V0));
    load_word(c, V0, R(S0));
    load_signed_half(c, V1, R(S0) + 0x1a);
    load_signed_half(c, V0, R(V0) + 0x32);
    set_reg(c, A0, 0 - R(V1));
    set_reg(c, V0, R(V0) + 0xdc);
    set_reg(c, V0, (u32)((s32)R(V0) >> 5));
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, 0 - R(V1));
    set_reg(c, A0, (s32)R(A0) < (s32)R(V1));
    {
        const bool taken = R(A0) != 0;
        R(S1) = R(A1);
        if (guest_branch(c, taken))
            goto L_800385E0;
    }
    load_word(c, V0, R(S0) + 0x30);
    set_reg(c, V1, 0x08000000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x30, R(V0));
L_800385E0:;
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x400);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_80038650;
    }
    load_word(c, V0, R(S0) + 0x30);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003861C;
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x3a);
    guest_branch(c, true);
    goto L_80038628;
L_8003861C:;
    load_word(c, V0, R(S0));
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x3b);
L_80038628:;
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 1;
        if (guest_branch(c, taken))
            goto L_80038650;
    }
    set_reg(c, AT, guest_hi(0x800d7cc2));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, A0, R(AT) + lo(0x800d7cc2));
    set_reg(c, A1, 0x2fff);
    set_reg(c, A2, 0x2);
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, 0x80038650);
L_80038650:;
    set_reg(c, V0, R(S1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_80038664;
    }
    R(A1) = R(S0);
    guest_call(c, 0x800473e8, 0x80038664);
L_80038664:;
    set_reg(c, V0, R(S1) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(SP) + 0x10;
        if (guest_branch(c, taken))
            goto L_800386A8;
    }
    set_reg(c, A1, 0x8);
    set_reg(c, A2, 0x00800000);
    load_half(c, V0, R(S0) + 0x18);
    set_reg(c, A2, R(A2) | 0x8080);
    set_reg(c, V0, 0 - R(V0));
    store_half(c, R(SP) + 0x10, R(V0));
    load_half(c, V0, R(S0) + 0x1a);
    set_reg(c, A3, 0);
    store_half(c, R(SP) + 0x12, R(V0));
    load_half(c, V1, R(S0) + 0x1c);
    set_reg(c, V0, 0x2);
    store_half(c, R(SP) + 0x16, R(V0));
    MEM_W16(R(SP) + 0x14, (u16)R(V1));
    guest_call(c, 0x80058b9c, 0x800386a8);
L_800386A8:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_800386C0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x38, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x40, R(RA));
    store_word(c, R(SP) + 0x3c, R(S1));
    load_half(c, A0, R(S0) + 0x3a);
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(A0) << 3);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(A1);
        if (guest_branch(c, taken))
            goto L_800388A8;
    }
    R(A1) = R(SP) + 0x10;
    guest_call(c, 0x8001fbc8, 0x8003870c);
    load_word(c, V1, R(S0));
    guest_nop(c);
    load_half(c, V0, R(V1) + 0x32);
    load_signed_half(c, A0, R(S0) + 0x1a);
    set_reg(c, V0, R(V0) + 0xdc);
    store_half(c, R(V1) + 0x32, R(V0));
    load_word(c, V0, R(S0));
    set_reg(c, A0, 0 - R(A0));
    load_half(c, V1, R(V0) + 0x32);
    load_half(c, V0, R(S0) + 0x1a);
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 21));
    set_reg(c, V0, R(V0) + R(V1));
    store_half(c, R(S0) + 0x1a, R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    load_word(c, V1, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V1, R(V1) & 0x1000);
    {
        const bool taken = R(V1) == 0;
        R(A2) = 0 - R(V0);
        if (guest_branch(c, taken))
            goto L_800387B8;
    }
    load_signed_half(c, A1, R(SP) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A1) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(A1);
        if (guest_branch(c, taken))
            goto L_800387B8;
    }
    set_reg(c, V0, (s32)R(A1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0 - R(V1);
        if (guest_branch(c, taken))
            goto L_800387B8;
    }
    store_half(c, R(S0) + 0x1a, R(V0));
    load_word(c, V1, R(SP) + 0x10);
    set_reg(c, V0, 0x10000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_800387A4;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_8003880C;
L_800387A4:;
    set_reg(c, V0, R(S1) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80038824;
    }
    guest_branch(c, true);
    goto L_80038834;
L_800387B8:;
    load_word(c, V0, R(SP) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (guest_branch(c, R(V0) == 0))
        goto L_800388A8;
    load_signed_half(c, A1, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A1) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(A1);
        if (guest_branch(c, taken))
            goto L_800388A8;
    }
    set_reg(c, V0, (s32)R(A1) < (s32)R(A2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0 - R(V1);
        if (guest_branch(c, taken))
            goto L_800388A8;
    }
    store_half(c, R(S0) + 0x1a, R(V0));
    load_word(c, V1, R(SP) + 0x10);
    guest_nop(c);
    {
        const bool taken = (s32)R(V1) >= 0;
        R(V0) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_8003881C;
    }
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_8003881C;
L_8003880C:;
    R(A0) = R(S0);
    guest_call(c, 0x80034a50, 0x80038814);
    guest_branch(c, true);
    goto L_800388A8;
L_8003881C:;
    {
        const bool taken = R(S1) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80038834;
    }
L_80038824:;
    R(A1) = R(S1);
    guest_call(c, 0x80038564, 0x8003882c);
    guest_branch(c, true);
    goto L_80038844;
L_80038834:;
    load_word(c, V0, R(S0) + 0x30);
    set_reg(c, V1, 0x08000000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(S0) + 0x30, R(V0));
L_80038844:;
    load_word(c, V0, R(S0) + 0x30);
    set_reg(c, V1, 0x08000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x2;
        if (guest_branch(c, taken))
            goto L_800388A8;
    }
    {
        const bool taken = R(V0) == 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_80038868;
    }
    R(A1) = R(S0);
    guest_call(c, 0x800473e8, 0x80038868);
L_80038868:;
    set_reg(c, V0, R(S1) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(SP) + 0x20;
        if (guest_branch(c, taken))
            goto L_800388A8;
    }
    set_reg(c, A1, 0x8);
    set_reg(c, A2, 0x00800000);
    load_half(c, V0, R(S0) + 0x18);
    set_reg(c, A2, R(A2) | 0x8080);
    store_half(c, R(SP) + 0x20, R(V0));
    load_half(c, V0, R(S0) + 0x1a);
    set_reg(c, A3, 0);
    store_half(c, R(SP) + 0x22, R(V0));
    load_half(c, V1, R(S0) + 0x1c);
    set_reg(c, V0, 0x4);
    store_half(c, R(SP) + 0x26, R(V0));
    MEM_W16(R(SP) + 0x24, (u16)R(V1));
    guest_call(c, 0x80058b9c, 0x800388a8);
L_800388A8:;
    load_word(c, RA, R(SP) + 0x40);
    load_word(c, S1, R(SP) + 0x3c);
    load_word(c, S0, R(SP) + 0x38);
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}

bool nc_psx2_800388C0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, A3, R(A0));
    store_word(c, R(SP) + 0x18, R(RA));
    load_word(c, V0, R(A3));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800389FC;
    load_word(c, A2, R(V0) + 0x14);
    guest_nop(c);
    if (guest_branch(c, R(A2) == 0))
        goto L_800389FC;
    load_word(c, V0, R(A2) + 0x10);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x20);
    {
        const bool taken = R(V0) != 0;
        R(A0) = 0;
        if (guest_branch(c, taken))
            goto L_800389FC;
    }
    set_reg(c, A1, 0);
    load_byte(c, V0, R(A2) + 0xa);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(T0) = 0;
        if (guest_branch(c, taken))
            goto L_80038958;
    }
    set_reg(c, T2, 0x1);
    set_reg(c, T1, R(V0));
    load_word(c, V1, R(A2) + 0x1c);
L_80038920:;
    guest_nop(c);
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) != R(T2)))
        goto L_80038948;
    load_signed_half(c, T0, R(V1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(T0) == 0))
        goto L_80038948;
    set_reg(c, A1, R(A1) + 0x1);
L_80038948:;
    set_reg(c, A0, R(A0) + 0x1);
    set_reg(c, V0, (s32)R(A0) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_80038920;
    }
L_80038958:;
    if (guest_branch(c, R(A1) == 0))
        goto L_800389FC;
    load_byte(c, V0, R(A2) + 0x9);
    load_word(c, V1, R(A2) + 0x14);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_half(c, A0, R(V0) - 0x2);
    guest_nop(c);
    nc_div(c, R(A0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    if (guest_branch(c, R(A1) != 0))
        goto L_80038988;
    nc_break(c, 0x80038984, 7168);
    NC_POLL(c, NC_INSN_CYCLES);
L_80038988:;
    set_reg(c, AT, (u32)-1);
    {
        const bool taken = R(A1) != R(AT);
        R(AT) = 0x80000000;
        if (guest_branch(c, taken))
            goto L_800389A0;
    }
    if (guest_branch(c, R(A0) != R(AT)))
        goto L_800389A0;
    nc_break(c, 0x8003899c, 6144);
    NC_POLL(c, NC_INSN_CYCLES);
L_800389A0:;
    set_reg(c, A0, c->lo);
    load_word(c, T1, R(A3));
    load_word_hi(c, A2, 0x8008ef10);
    load_word(c, V1, R(T1) + 0x28);
    set_reg(c, A1, 0x51eb0000);
    set_reg(c, A1, R(A1) | 0x851f);
    set_reg(c, V1, R(A2) - R(V1));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 4);
    nc_mult(c, R(V0), R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, (u32)((s32)R(T3) >> 5));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, A0, (s32)R(A0) < (s32)R(V1));
    {
        const bool taken = R(A0) == 0;
        R(A0) = R(T0);
        if (guest_branch(c, taken))
            goto L_800389FC;
    }
    store_word(c, R(T1) + 0x28, R(A2));
    set_reg(c, A1, 0x2fff);
    R(A2) = 0x1;
    guest_call(c, 0x8006c2e4, 0x800389fc);
L_800389FC:;
    load_word(c, RA, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}
