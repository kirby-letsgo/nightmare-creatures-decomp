#include "decomp/guest_ops.h"
#include "decomp/psx2_game.h"
#include "decomp/psx2_libc.h"
#include "port/shadow.h"

/* PSX2.EXE game routines for functions that until now had only `at` fragments for the
 * recompiled builds (or nothing), so release builds interpreted them. Instruction for
 * instruction like src/decomp/psx2_game.c: every register a routine writes is left as the
 * original leaves it and every instruction is charged where the interpreter charges it.
 * Labels are the guest addresses they stand for; a branch evaluates its condition, performs
 * its delay slot directly and then retires the pair. */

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

/* Runtime hooks (config/hooks.txt) the interpreter calls before the instruction at their
 * address, at no cycle cost; the routines below call them at the same points, after the same
 * shadow-mode guard. */
void nc_hook_player_input(CPUState *c);
void nc_hook_camera_update_begin(CPUState *c);

/* The signed low half that pairs with guest_hi(address). */
static inline u32 lo(u32 address) {
    return (u32)(s32)(s16)address;
}

bool nc_psx2_8001A71C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, A1, 0x800ce9c4);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x14, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V0, R(A0) + 0x27c);
    load_word(c, V1, R(A1) + 0x27c);
    load_word(c, A1, R(A1) + 0x284);
    set_reg(c, V1, R(V1) - R(V0));
    load_word(c, V0, R(A0) + 0x284);
    set_reg(c, A0, (u32)((s32)R(V1) >> 8));
    set_reg(c, A1, R(A1) - R(V0));
    R(A1) = (u32)((s32)R(A1) >> 8);
    guest_call(c, 0x80047684, 0x8001a754);
    load_word_hi(c, A0, 0x800ce9c4);
    R(S0) = R(V0) << 4;
    guest_call(c, 0x800472d8, 0x8001a764);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, 0x8000);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V1, R(V0) - R(S0));
    set_reg(c, V1, R(V1) & 0xffff);
    set_reg(c, V0, (s32)R(V1) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x00010000;
        if (guest_branch(c, taken))
            goto L_8001A79C;
    }
    set_reg(c, V0, (s32)R(V1) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(V1);
        if (guest_branch(c, taken))
            goto L_8001A7A4;
    }
    set_reg(c, V0, 0xffff0000);
L_8001A79C:;
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(V1));
L_8001A7A4:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8001AC28(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x34, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x40, R(RA));
    store_word(c, R(SP) + 0x3c, R(S5));
    store_word(c, R(SP) + 0x38, R(S4));
    store_word(c, R(SP) + 0x30, R(S2));
    store_word(c, R(SP) + 0x2c, R(S1));
    store_word(c, R(SP) + 0x28, R(S0));
    load_half(c, V1, R(S3) + 0x386);
    set_reg(c, V0, 0x3);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = (s32)R(V1) < 4;
        if (guest_branch(c, taken))
            goto L_8001AC90;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_8001AC74;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(S4) = 0x3;
        if (guest_branch(c, taken))
            goto L_8001AC9C;
    }
    guest_branch(c, true);
    goto L_8001AEAC;
L_8001AC74:;
    set_reg(c, V0, 0x4);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x5;
        if (guest_branch(c, taken))
            goto L_8001AC98;
    }
    {
        const bool taken = R(V1) != R(V0);
        R(S4) = 0;
        if (guest_branch(c, taken))
            goto L_8001AEAC;
    }
    R(S2) = R(S4);
    guest_branch(c, true);
    goto L_8001ACA0;
L_8001AC90:;
    R(S4) = 0x1;
    guest_branch(c, true);
    goto L_8001AC9C;
L_8001AC98:;
    set_reg(c, S4, 0x2);
L_8001AC9C:;
    set_reg(c, S2, R(S4));
L_8001ACA0:;
    set_address(c, A0, 0x80081a08);
    set_reg(c, V0, R(S2) << 2);
    set_reg(c, V0, R(V0) + R(S2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, S2, R(S2) << 1);
    set_reg(c, AT, guest_hi(0x800d4ca2));
    set_reg(c, AT, R(AT) + R(S2));
    load_signed_half(c, V1, R(AT) + lo(0x800d4ca2));
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    load_signed_half(c, V1, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(S3) + 0x27c);
    load_signed_half(c, S0, R(V1) + 0xa);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, S0, 0 - R(S0));
    set_reg(c, S0, R(S0) - R(V0));
    nc_mult(c, R(S0), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, S1, R(V1) + 0xc);
    load_word(c, V0, R(S3) + 0x284);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, S1, R(S1) - R(V0));
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x800475e4, 0x8001ad2c);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    R(S5) = R(V0);
    guest_call(c, 0x80047684, 0x8001ad3c);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, AT, guest_hi(0x800d4c9a));
    set_reg(c, AT, R(AT) + R(S2));
    load_half(c, V1, R(AT) + lo(0x800d4c9a));
    set_reg(c, S0, R(V0) & 0xffff);
    set_reg(c, A0, R(S0) - R(V1));
    set_reg(c, A0, R(A0) & 0xffff);
    set_reg(c, V0, (s32)R(A0) < -32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x00010000;
        if (guest_branch(c, taken))
            goto L_8001AD70;
    }
    set_reg(c, V0, (s32)R(A0) < 32767);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xffff0000;
        if (guest_branch(c, taken))
            goto L_8001AD74;
    }
L_8001AD70:;
    set_reg(c, A0, R(A0) + R(V0));
L_8001AD74:;
    set_address(c, V1, 0x800d4c9a);
    set_reg(c, V0, R(S4) << 1);
    set_reg(c, S1, R(V0) + R(V1));
    load_half(c, V1, R(S1));
    set_reg(c, V0, (u32)((s32)R(A0) >> 3));
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(V1) << 16);
    set_reg(c, S0, (u32)((s32)R(V0) >> 16));
    set_reg(c, A0, R(S0));
    MEM_W16(R(S1), (u16)R(V1));
    guest_call(c, 0x80035338, 0x8001ada4);
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(S3) + 0x27c);
    set_reg(c, V1, (u32)((s32)R(V1) >> 4));
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(S3) + 0x27c, R(V0));
    guest_call(c, 0x8003531c, 0x8001adcc);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_word(c, V0, R(S3) + 0x284);
    set_reg(c, V1, (u32)((s32)R(V1) >> 4));
    set_reg(c, A1, R(V0) + R(V1));
    load_word(c, V0, R(S3) + 0x2c8);
    set_reg(c, V1, 0x00040000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(S3) + 0x284, R(A1));
        if (guest_branch(c, taken))
            goto L_8001AE0C;
    }
    load_word(c, V1, R(S3) + 0x20);
    load_signed_half(c, V0, R(S1));
    MEM_W32(R(V1) + 0x48, R(V0));
    guest_branch(c, true);
    goto L_8001AE34;
L_8001AE0C:;
    load_word(c, A0, R(S3) + 0x27c);
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    set_reg(c, A2, R(SP) + 0x10);
    R(A0) = (u32)((s32)R(A0) >> 8);
    guest_call(c, 0x80024b70, 0x8001ae20);
    {
        const bool taken = R(V0) == 0;
        R(V0) = (s32)R(S5) < 150;
        if (guest_branch(c, taken))
            goto L_8001AE38;
    }
    load_half(c, V0, R(SP) + 0x14);
    guest_nop(c);
    store_half(c, R(S3) + 0x360, R(V0));
L_8001AE34:;
    set_reg(c, V0, (s32)R(S5) < 150);
L_8001AE38:;
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S4);
        if (guest_branch(c, taken))
            goto L_8001AE94;
    }
    set_address(c, V1, 0x800d4ca2);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, A2, R(V0) + R(V1));
    set_address(c, A1, 0x80081a08);
    set_reg(c, V0, R(A0) << 2);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    load_half(c, V1, R(A2));
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V1, R(V1) + 0x1);
    store_half(c, R(A2), R(V1));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 15));
    set_reg(c, V1, R(V1) + R(V0));
    load_signed_half(c, V0, R(V1));
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_8001AE94;
    store_half(c, R(A2), 0);
L_8001AE94:;
    load_word(c, V0, R(S3) + 0x2cc);
    guest_nop(c);
    {
        const bool taken = (s32)R(V0) < 0;
        R(A0) = R(S3);
        if (guest_branch(c, taken))
            goto L_8001AEAC;
    }
    R(A1) = 0x5;
    guest_call(c, 0x80053f38, 0x8001aeac);
L_8001AEAC:;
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

bool nc_psx2_8001BD08(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A1));
    set_reg(c, V0, guest_hi(0x800d4c9e));
    load_signed_half(c, V0, 0x800d4c9e);
    set_reg(c, A1, R(A2));
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, 0);
    store_word(c, R(SP) + 0x3c, R(RA));
    store_word(c, R(SP) + 0x38, R(S6));
    store_word(c, R(SP) + 0x34, R(S5));
    store_word(c, R(SP) + 0x30, R(S4));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(SP) + 0x2c, R(S3));
        if (guest_branch(c, taken))
            goto L_8001BE98;
    }
    set_reg(c, V1, guest_hi(0x800d4c9c));
    load_signed_half(c, V1, 0x800d4c9c);
    set_reg(c, V0, R(S0) << 1);
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) - R(S0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) - R(S0));
    set_reg(c, V0, R(V0) << 2);
    nc_mult(c, R(V1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, 0xffff);
    set_reg(c, T0, c->lo);
    set_reg(c, V0, (s32)R(V0) < (s32)R(T0));
    {
        const bool taken = R(V0) == 0;
        R(A1) = 0x10;
        if (guest_branch(c, taken))
            goto L_8001BEA8;
    }
    load_word(c, V0, R(S1) + 0x20);
    MEM_W32(R(V0) + 0x48, 0);
    guest_call(c, 0x80053f38, 0x8001bd90);
    load_byte(c, V0, R(GP) + 0x108);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    {
        const bool taken = R(V0) != 0;
        R(S2) = 0x1;
        if (guest_branch(c, taken))
            goto L_8001BEA8;
    }
    load_byte(c, V0, R(GP) + 0x109);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) << 1;
        if (guest_branch(c, taken))
            goto L_8001BEAC;
    }
    load_byte(c, V0, R(GP) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) << 1;
        if (guest_branch(c, taken))
            goto L_8001BEAC;
    }
    load_byte(c, V0, R(GP) + 0x10b);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) << 1;
        if (guest_branch(c, taken))
            goto L_8001BEAC;
    }
    load_byte(c, V0, R(GP) + 0x10c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, V0, R(V0) + 0x4c);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) << 1;
        if (guest_branch(c, taken))
            goto L_8001BEAC;
    }
    set_reg(c, V0, 0x1);
    set_reg(c, V1, 0x7f);
    store_byte(c, R(S1) + 0x39c, R(V1));
    load_word(c, V1, R(S1) + 0x330);
    set_reg(c, A0, (u32)-25);
    store_byte(c, R(S1) + 0x39b, 0);
    store_byte(c, R(S1) + 0x38e, 0);
    store_byte(c, R(S1) + 0x38a, 0);
    set_reg(c, V1, R(V1) & R(A0));
    MEM_W32(R(S1) + 0x330, R(V1));
    guest_branch(c, true);
    goto L_8001C04C;
L_8001BE98:;
    store_half_at(c, 0x800d4c9c, 0);
    R(A0) = R(S1);
    guest_call(c, 0x80053f38, 0x8001bea8);
L_8001BEA8:;
    set_reg(c, V0, R(S0) << 1);
L_8001BEAC:;
    set_reg(c, V0, R(V0) + R(S0));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) - R(S0));
    set_reg(c, V0, R(V0) << 2);
    load_word(c, A0, R(S1) + 0x20);
    set_reg(c, V0, R(V0) - R(S0));
    load_word(c, V1, R(A0) + 0x48);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    store_word(c, R(A0) + 0x48, R(V1));
    set_address(c, V1, 0x800d4c9c);
    load_half(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half(c, R(V1), R(V0));
    set_reg(c, V0, R(S2));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8001C04C;
    }
    set_reg(c, S3, 0);
    set_reg(c, S5, 0xb60b0000);
    set_reg(c, S5, R(S5) | 0x60b7);
    set_address(c, S2, 0x8008eea8);
    set_address(c, S6, 0x80081a58);
    set_reg(c, S4, R(S6));
L_8001BF18:;
    load_signed_half(c, V1, R(S4));
    guest_nop(c);
    set_reg(c, V1, R(V1) << 16);
    nc_mult(c, R(V1), R(S5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A0, R(S1) + 0x20);
    set_reg(c, A2, 0);
    load_word(c, A0, R(A0) + 0x48);
    set_reg(c, T0, c->hi);
    set_reg(c, V0, R(T0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, A0, R(V0) & 0xffff);
    set_reg(c, V0, R(A2) << 1);
L_8001BF54:;
    set_reg(c, V0, R(V0) + R(S6));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V1, R(V1) << 16);
    nc_mult(c, R(V1), R(S5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->hi);
    set_reg(c, V0, R(T0) + R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V1, (u32)((s32)R(V1) >> 31));
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(A0) - R(V0));
    set_reg(c, V0, R(V0) & 0xffff);
    set_reg(c, V0, R(V0) - 0xb6);
    set_reg(c, V1, 0xfe94);
    set_reg(c, V1, R(V1) < R(V0));
    {
        const bool taken = R(V1) == 0;
        R(A1) = R(SP) + 0x18;
        if (guest_branch(c, taken))
            goto L_8001C024;
    }
    load_byte(c, V0, R(S2));
    set_reg(c, AT, guest_hi(0x8008eeb0));
    set_reg(c, AT, R(AT) + R(A2));
    load_byte(c, V1, R(AT) + lo(0x8008eeb0));
    load_word_hi(c, S0, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    load_word(c, A0, R(V0) + 0x4c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    R(S0) = R(S0) + R(V0);
    guest_call(c, 0x80034828, 0x8001bfd0);
    load_signed_half(c, V1, R(S0) + 0xa);
    load_signed_half(c, A0, R(SP) + 0x18);
    load_signed_half(c, V0, R(S0) + 0xc);
    load_signed_half(c, A1, R(SP) + 0x1c);
    set_reg(c, A0, R(A0) - R(V1));
    R(A1) = R(V0) - R(A1);
    guest_call(c, 0x80047684, 0x8001bfec);
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0x1);
    set_reg(c, V0, 0 - R(V0));
    set_reg(c, V0, R(V0) << 4);
    load_byte(c, V1, R(S2));
    set_reg(c, A2, R(V0) & 0xfff0);
    store_word(c, R(SP) + 0x10, R(A1));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) + R(S1));
    load_word(c, A1, R(V1) + 0x4c);
    R(A3) = R(S3);
    guest_call(c, 0x8001b5d4, 0x8001c01c);
    R(S2) = R(S2) + 0x1;
    guest_branch(c, true);
    goto L_8001C038;
L_8001C024:;
    set_reg(c, A2, R(A2) + 0x1);
    set_reg(c, V0, (s32)R(A2) < 5);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) << 1;
        if (guest_branch(c, taken))
            goto L_8001BF54;
    }
    set_reg(c, S2, R(S2) + 0x1);
L_8001C038:;
    set_reg(c, S3, R(S3) + 0x1);
    set_reg(c, V0, (s32)R(S3) < 5);
    {
        const bool taken = R(V0) != 0;
        R(S4) = R(S4) + 0x2;
        if (guest_branch(c, taken))
            goto L_8001BF18;
    }
    set_reg(c, V0, 0);
L_8001C04C:;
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

bool nc_psx2_8001C19C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x1c, R(S1));
    set_address(c, S1, 0x800d4c9a);
    store_word(c, R(SP) + 0x24, R(RA));
    load_signed_half(c, A2, R(S1));
    set_address(c, A1, 0x8008eeb8);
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
    set_reg(c, V1, R(SP) + 0x10);
    {
        const bool taken = (s32)R(A2) >= 0;
        R(V0) = R(A2);
        if (guest_branch(c, taken))
            goto L_8001C1FC;
    }
    set_reg(c, V0, R(A2) + 0x3);
L_8001C1FC:;
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(A2) - R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 15));
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V1, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, V1, 0x8008f0c8);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V1, R(V1) + R(V0));
    load_half(c, V0, R(V1) + 0xa);
    guest_nop(c);
    set_reg(c, V0, 0 - R(V0));
    store_half_at(c, 0x800d4ca0, R(V0));
    load_half(c, V0, R(V1) + 0xc);
    store_half_at(c, 0x800d4ca2, R(V0));
    load_signed_half(c, V0, R(V1) + 0xa);
    load_word(c, A0, R(S0) + 0x27c);
    load_word(c, A1, R(S0) + 0x284);
    load_signed_half(c, V1, R(V1) + 0xc);
    set_reg(c, V0, 0 - R(V0));
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    set_reg(c, A0, R(V0) - R(A0));
    R(A1) = R(V1) - R(A1);
    guest_call(c, 0x80047684, 0x8001c27c);
    set_reg(c, V0, R(V0) << 4);
    load_byte(c, V1, R(S0) + 0x38a);
    guest_nop(c);
    {
        const bool taken = R(V1) != 0;
        R(A0) = R(V0) & 0xffff;
        if (guest_branch(c, taken))
            goto L_8001C2B0;
    }
    load_byte(c, V0, R(S0) + 0x39b);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A0);
        if (guest_branch(c, taken))
            goto L_8001C2B4;
    }
    load_half(c, V0, R(S1));
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(S2));
    store_half(c, R(S1), R(V0));
L_8001C2B0:;
    set_reg(c, V0, R(A0));
L_8001C2B4:;
    load_word(c, RA, R(SP) + 0x24);
    load_word(c, S2, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_80025FE4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    load_word(c, A0, R(S0) + 0x40);
    set_reg(c, S3, R(A1));
    R(A0) = R(A0) + 0x2;
    guest_call(c, 0x8003531c, 0x80026018);
    set_reg(c, S5, R(V0) << 16);
    load_word(c, A0, R(S0) + 0x44);
    set_reg(c, S5, (u32)((s32)R(S5) >> 18));
    R(A0) = R(A0) + 0x2;
    guest_call(c, 0x8003531c, 0x8002602c);
    set_reg(c, S4, R(V0) << 16);
    load_word(c, A0, R(S0) + 0x48);
    set_reg(c, S4, (u32)((s32)R(S4) >> 18));
    R(A0) = R(A0) + 0x2;
    guest_call(c, 0x8003531c, 0x80026040);
    set_reg(c, S1, R(V0) << 16);
    load_word(c, A0, R(S0) + 0x40);
    set_reg(c, S1, (u32)((s32)R(S1) >> 18));
    R(A0) = R(A0) + 0x2;
    guest_call(c, 0x80035338, 0x80026054);
    set_reg(c, S2, R(V0) << 16);
    load_word(c, A0, R(S0) + 0x44);
    set_reg(c, S2, (u32)((s32)R(S2) >> 18));
    R(A0) = R(A0) + 0x2;
    guest_call(c, 0x80035338, 0x80026068);
    load_word(c, A0, R(S0) + 0x48);
    set_reg(c, S0, R(V0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 18));
    R(A0) = R(A0) + 0x2;
    guest_call(c, 0x80035338, 0x8002607c);
    nc_mult(c, R(S4), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S1), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T3, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S5), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T5, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S5), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T6, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    set_reg(c, A2, (u32)((s32)R(V1) >> 12));
    nc_mult(c, R(A2), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T4, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S5), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, A3, (u32)((s32)R(A3) >> 12));
    guest_nop(c);
    nc_mult(c, R(A3), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    set_reg(c, A1, (u32)((s32)R(V1) >> 12));
    guest_nop(c);
    nc_mult(c, R(A1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(S3) + 0x14, 0);
    store_word(c, R(S3) + 0x18, 0);
    store_word(c, R(S3) + 0x1c, 0);
    set_reg(c, A0, (u32)((s32)R(A0) >> 12));
    set_reg(c, V1, 0 - R(V0));
    store_half(c, R(S3) + 0x2, R(V1));
    set_reg(c, V1, (u32)((s32)R(T0) >> 12));
    store_half(c, R(S3), R(V1));
    set_reg(c, V1, 0 - R(T3));
    set_reg(c, V1, (u32)((s32)R(V1) >> 12));
    set_reg(c, T2, c->lo);
    store_half(c, R(S3) + 0x4, R(V1));
    set_reg(c, V1, (u32)((s32)R(T4) >> 12));
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(T5) >> 12));
    store_half(c, R(S3) + 0x8, R(V0));
    set_reg(c, V0, (u32)((s32)R(T6) >> 12));
    set_reg(c, A0, R(V1) - R(A0));
    set_reg(c, V1, (u32)((s32)R(T1) >> 12));
    set_reg(c, A1, R(V1) + R(A1));
    set_reg(c, V1, (u32)((s32)R(T2) >> 12));
    store_half(c, R(S3) + 0xe, R(V0));
    set_reg(c, V0, 0 - R(V1));
    set_reg(c, V0, R(V0) - R(A3));
    store_half(c, R(S3) + 0x6, R(A0));
    store_half(c, R(S3) + 0xc, R(A1));
    store_half(c, R(S3) + 0xa, R(V0));
    set_reg(c, T0, c->lo);
    set_reg(c, V1, (u32)((s32)R(T0) >> 12));
    set_reg(c, A2, R(A2) - R(V1));
    store_half(c, R(S3) + 0x10, R(A2));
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

bool nc_psx2_800261C8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, A0, R(S1) + 0x40);
    R(S3) = R(A1);
    guest_call(c, 0x8003531c, 0x800261f8);
    set_reg(c, S5, R(V0) << 16);
    load_word(c, A0, R(S1) + 0x44);
    R(S5) = (u32)((s32)R(S5) >> 18);
    guest_call(c, 0x8003531c, 0x80026208);
    set_reg(c, S4, R(V0) << 16);
    load_word(c, A0, R(S1) + 0x48);
    R(S4) = (u32)((s32)R(S4) >> 18);
    guest_call(c, 0x8003531c, 0x80026218);
    set_reg(c, S0, R(V0) << 16);
    load_word(c, A0, R(S1) + 0x40);
    R(S0) = (u32)((s32)R(S0) >> 18);
    guest_call(c, 0x80035338, 0x80026228);
    set_reg(c, S2, R(V0) << 16);
    load_word(c, A0, R(S1) + 0x44);
    R(S2) = (u32)((s32)R(S2) >> 18);
    guest_call(c, 0x80035338, 0x80026238);
    load_word(c, A0, R(S1) + 0x48);
    set_reg(c, S1, R(V0) << 16);
    R(S1) = (u32)((s32)R(S1) >> 18);
    guest_call(c, 0x80035338, 0x80026248);
    nc_mult(c, R(S4), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T3, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S5), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T5, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S5), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T6, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    set_reg(c, A2, (u32)((s32)R(V1) >> 12));
    nc_mult(c, R(A2), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T4, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S5), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, A3, (u32)((s32)R(A3) >> 12));
    guest_nop(c);
    nc_mult(c, R(A3), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    set_reg(c, A1, (u32)((s32)R(V1) >> 12));
    guest_nop(c);
    nc_mult(c, R(A1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(S3) + 0x14, 0);
    store_word(c, R(S3) + 0x18, 0);
    store_word(c, R(S3) + 0x1c, 0);
    set_reg(c, A0, (u32)((s32)R(A0) >> 12));
    set_reg(c, V1, 0 - R(V0));
    store_half(c, R(S3) + 0x6, R(V1));
    set_reg(c, V1, (u32)((s32)R(T0) >> 12));
    store_half(c, R(S3), R(V1));
    set_reg(c, V1, 0 - R(T3));
    set_reg(c, V1, (u32)((s32)R(V1) >> 12));
    set_reg(c, T2, c->lo);
    store_half(c, R(S3) + 0xc, R(V1));
    set_reg(c, V1, (u32)((s32)R(T4) >> 12));
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(T5) >> 12));
    store_half(c, R(S3) + 0x8, R(V0));
    set_reg(c, V0, (u32)((s32)R(T6) >> 12));
    set_reg(c, A0, R(V1) - R(A0));
    set_reg(c, V1, (u32)((s32)R(T1) >> 12));
    set_reg(c, A1, R(V1) + R(A1));
    set_reg(c, V1, (u32)((s32)R(T2) >> 12));
    store_half(c, R(S3) + 0xa, R(V0));
    set_reg(c, V0, 0 - R(V1));
    set_reg(c, V0, R(V0) - R(A3));
    store_half(c, R(S3) + 0x2, R(A0));
    store_half(c, R(S3) + 0x4, R(A1));
    store_half(c, R(S3) + 0xe, R(V0));
    set_reg(c, T0, c->lo);
    set_reg(c, V1, (u32)((s32)R(T0) >> 12));
    set_reg(c, A2, R(A2) - R(V1));
    store_half(c, R(S3) + 0x10, R(A2));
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

bool nc_psx2_80026394(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x10, R(S0));
    load_signed_half(c, A0, R(S1));
    R(S3) = R(A1);
    guest_call(c, 0x8003531c, 0x800263c4);
    set_reg(c, S5, R(V0) << 16);
    load_signed_half(c, A0, R(S1) + 0x2);
    R(S5) = (u32)((s32)R(S5) >> 18);
    guest_call(c, 0x8003531c, 0x800263d4);
    set_reg(c, S4, R(V0) << 16);
    load_signed_half(c, A0, R(S1) + 0x4);
    R(S4) = (u32)((s32)R(S4) >> 18);
    guest_call(c, 0x8003531c, 0x800263e4);
    set_reg(c, S0, R(V0) << 16);
    load_signed_half(c, A0, R(S1));
    R(S0) = (u32)((s32)R(S0) >> 18);
    guest_call(c, 0x80035338, 0x800263f4);
    set_reg(c, S2, R(V0) << 16);
    load_signed_half(c, A0, R(S1) + 0x2);
    R(S2) = (u32)((s32)R(S2) >> 18);
    guest_call(c, 0x80035338, 0x80026404);
    load_signed_half(c, A0, R(S1) + 0x4);
    set_reg(c, S1, R(V0) << 16);
    R(S1) = (u32)((s32)R(S1) >> 18);
    guest_call(c, 0x80035338, 0x80026414);
    nc_mult(c, R(S4), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T3, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S5), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T5, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S5), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T6, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 18));
    set_reg(c, A2, (u32)((s32)R(V1) >> 12));
    nc_mult(c, R(A2), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T4, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S2), R(S4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S5), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, A3, (u32)((s32)R(A3) >> 12));
    guest_nop(c);
    nc_mult(c, R(A3), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T1, c->lo);
    set_reg(c, A1, (u32)((s32)R(V1) >> 12));
    guest_nop(c);
    nc_mult(c, R(A1), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(S3) + 0x14, 0);
    store_word(c, R(S3) + 0x18, 0);
    store_word(c, R(S3) + 0x1c, 0);
    set_reg(c, A0, (u32)((s32)R(A0) >> 12));
    set_reg(c, V1, 0 - R(V0));
    store_half(c, R(S3) + 0x2, R(V1));
    set_reg(c, V1, (u32)((s32)R(T0) >> 12));
    store_half(c, R(S3), R(V1));
    set_reg(c, V1, 0 - R(T3));
    set_reg(c, V1, (u32)((s32)R(V1) >> 12));
    set_reg(c, T2, c->lo);
    store_half(c, R(S3) + 0x4, R(V1));
    set_reg(c, V1, (u32)((s32)R(T4) >> 12));
    nc_mult(c, R(A0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(T5) >> 12));
    store_half(c, R(S3) + 0x8, R(V0));
    set_reg(c, V0, (u32)((s32)R(T6) >> 12));
    set_reg(c, A0, R(V1) - R(A0));
    set_reg(c, V1, (u32)((s32)R(T1) >> 12));
    set_reg(c, A1, R(V1) + R(A1));
    set_reg(c, V1, (u32)((s32)R(T2) >> 12));
    store_half(c, R(S3) + 0xe, R(V0));
    set_reg(c, V0, 0 - R(V1));
    set_reg(c, V0, R(V0) - R(A3));
    store_half(c, R(S3) + 0x6, R(A0));
    store_half(c, R(S3) + 0xc, R(A1));
    store_half(c, R(S3) + 0xa, R(V0));
    set_reg(c, T0, c->lo);
    set_reg(c, V1, (u32)((s32)R(T0) >> 12));
    set_reg(c, A2, R(A2) - R(V1));
    store_half(c, R(S3) + 0x10, R(A2));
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

bool nc_psx2_80026560(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0xe0);
    set_reg(c, V0, R(A0));
    store_word(c, R(SP) + 0xd0, R(S4));
    set_reg(c, S4, 0);
    store_word(c, R(SP) + 0xc8, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0xd8, R(RA));
    store_word(c, R(SP) + 0xd4, R(S5));
    store_word(c, R(SP) + 0xcc, R(S3));
    store_word(c, R(SP) + 0xc4, R(S1));
    store_word(c, R(SP) + 0xc0, R(S0));
    load_word(c, S0, R(V0) + 0x4);
    load_word(c, S5, R(V0) + 0x8);
    R(A0) = R(S2);
    guest_call(c, 0x8007a3a0, 0x8002659c);
    R(A0) = R(S2);
    guest_call(c, 0x8007a430, 0x800265a4);
    R(S3) = R(SP) + 0x10;
    guest_branch(c, true);
    goto L_800265C8;
L_800265AC:;
    load_word(c, S2, R(S3));
    set_reg(c, S4, R(S4) - 0x1);
    R(A0) = R(S2);
    guest_call(c, 0x8007a3a0, 0x800265bc);
    R(A0) = R(S2);
    guest_call(c, 0x8007a430, 0x800265c4);
    load_word(c, S0, R(S3) + 0x4);
L_800265C8:;
    set_reg(c, S1, R(S5));
L_800265CC:;
    load_word(c, V0, R(S0) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800265F8;
    store_word(c, R(S3) + 0x4, R(V0));
    store_word(c, R(S3), R(S2));
    set_reg(c, S3, R(S3) + 0x8);
    load_word(c, V0, R(S0) + 0xc);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(S4) = R(S4) + 0x1;
        if (guest_branch(c, taken))
            goto L_80026624;
    }
L_800265F8:;
    load_word(c, V0, R(S0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_80026624;
    load_word(c, V0, R(S0) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x5);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_800266B4;
L_80026624:;
    set_reg(c, A0, R(S0) + 0x10);
    set_reg(c, A1, R(S0) + 0x2c);
    R(A2) = R(SP) + 0xb8;
    guest_call(c, 0x8007a530, 0x80026634);
    load_half(c, V0, R(S5));
    guest_nop(c);
    store_half(c, R(S0) + 0x18, R(V0));
    load_half(c, V0, R(S1) + 0x2);
    guest_nop(c);
    store_half(c, R(S0) + 0x1a, R(V0));
    load_half(c, V0, R(S1) + 0x4);
    guest_nop(c);
    store_half(c, R(S0) + 0x1c, R(V0));
    load_half(c, V0, R(S1) + 0x6);
    set_reg(c, S5, R(S5) + 0x20);
    store_half(c, R(S0) + 0x1e, R(V0));
    load_half(c, V0, R(S1) + 0x8);
    set_reg(c, A0, R(S2));
    store_half(c, R(S0) + 0x20, R(V0));
    load_half(c, V0, R(S1) + 0xa);
    set_reg(c, A1, R(S1));
    store_half(c, R(S0) + 0x22, R(V0));
    load_half(c, V0, R(S1) + 0xc);
    set_reg(c, A2, R(S0) + 0x18);
    store_half(c, R(S0) + 0x24, R(V0));
    load_half(c, V0, R(S1) + 0xe);
    set_reg(c, S2, R(A2));
    store_half(c, R(S0) + 0x26, R(V0));
    load_half(c, V0, R(S1) + 0x10);
    set_reg(c, S1, R(S1) + 0x20);
    MEM_W16(R(S0) + 0x28, (u16)R(V0));
    guest_call(c, 0x8007a0e0, 0x800266a4);
    R(A0) = R(S2);
    guest_call(c, 0x8007a3a0, 0x800266ac);
    R(A0) = R(S2);
    guest_call(c, 0x8007a430, 0x800266b4);
L_800266B4:;
    load_word(c, S0, R(S0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S0) != 0))
        goto L_800265CC;
    {
        const bool taken = R(S4) != 0;
        R(S3) = R(S3) - 0x8;
        if (guest_branch(c, taken))
            goto L_800265AC;
    }
    load_word(c, RA, R(SP) + 0xd8);
    load_word(c, S5, R(SP) + 0xd4);
    load_word(c, S4, R(SP) + 0xd0);
    load_word(c, S3, R(SP) + 0xcc);
    load_word(c, S2, R(SP) + 0xc8);
    load_word(c, S1, R(SP) + 0xc4);
    load_word(c, S0, R(SP) + 0xc0);
    set_reg(c, SP, R(SP) + 0xe0);
    guest_return(c);
    return true;
}

bool nc_psx2_800266F4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0xd0);
    store_word(c, R(SP) + 0xbc, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0xc4, R(S3));
    set_reg(c, S3, 0);
    store_word(c, R(SP) + 0xb8, R(S0));
    set_reg(c, S0, R(A1));
    set_reg(c, A0, R(S0));
    store_word(c, R(SP) + 0xcc, R(RA));
    store_word(c, R(SP) + 0xc8, R(S4));
    MEM_W32(R(SP) + 0xc0, R(S2));
    guest_call(c, 0x8007a3a0, 0x80026724);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8002672c);
    set_reg(c, S2, R(SP) + 0x10);
    R(S4) = R(SP) + 0x90;
    guest_branch(c, true);
    goto L_80026754;
L_80026738:;
    load_word(c, S0, R(S2));
    set_reg(c, S3, R(S3) - 0x1);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x80026748);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x80026750);
    load_word(c, S1, R(S2) + 0x4);
L_80026754:;
    guest_nop(c);
    load_word(c, V0, R(S1) + 0xc);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1) + 0x10;
        if (guest_branch(c, taken))
            goto L_80026778;
    }
    store_word(c, R(S2) + 0x4, R(V0));
    store_word(c, R(S2), R(S0));
    set_reg(c, S2, R(S2) + 0x8);
    set_reg(c, S3, R(S3) + 0x1);
L_80026778:;
    set_reg(c, A1, R(S1) + 0x2c);
    R(A2) = R(SP) + 0xb0;
    guest_call(c, 0x8007a530, 0x80026784);
    load_word(c, V0, R(S1) + 0xc);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_800267C0;
    }
    load_word(c, V0, R(S1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V0) != 0))
        goto L_800267C0;
    load_word(c, V0, R(S1) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x5);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    if (guest_branch(c, R(V0) == 0))
        goto L_800267EC;
L_800267C0:;
    R(A1) = R(S4);
    guest_call(c, 0x80025fe4, 0x800267c8);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S4));
    set_reg(c, S0, R(S1) + 0x18);
    R(A2) = R(S0);
    guest_call(c, 0x8007a0e0, 0x800267dc);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x800267e4);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x800267ec);
L_800267EC:;
    load_word(c, S1, R(S1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S1) != 0))
        goto L_80026754;
    {
        const bool taken = R(S3) != 0;
        R(S2) = R(S2) - 0x8;
        if (guest_branch(c, taken))
            goto L_80026738;
    }
    load_word(c, RA, R(SP) + 0xcc);
    load_word(c, S4, R(SP) + 0xc8);
    load_word(c, S3, R(SP) + 0xc4);
    load_word(c, S2, R(SP) + 0xc0);
    load_word(c, S1, R(SP) + 0xbc);
    load_word(c, S0, R(SP) + 0xb8);
    set_reg(c, SP, R(SP) + 0xd0);
    guest_return(c);
    return true;
}

bool nc_psx2_80026828(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0xf0);
    set_reg(c, T2, R(A1));
    store_word(c, R(SP) + 0xe8, R(FP));
    set_reg(c, FP, R(A2));
    store_word(c, R(SP) + 0xd4, R(S3));
    set_reg(c, S3, 0);
    store_word(c, R(SP) + 0xe0, R(S6));
    set_reg(c, S6, 0);
    set_reg(c, T7, R(FP));
    store_word(c, R(SP) + 0xe4, R(S7));
    store_word(c, R(SP) + 0xdc, R(S5));
    store_word(c, R(SP) + 0xd8, R(S4));
    store_word(c, R(SP) + 0xd0, R(S2));
    store_word(c, R(SP) + 0xcc, R(S1));
    store_word(c, R(SP) + 0xc8, R(S0));
    store_word(c, R(SP) + 0xb0, R(A0));
    store_word(c, R(SP) + 0xb8, R(T2));
    load_word(c, T4, R(FP));
    load_word(c, T5, R(FP) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(FP) + 0x8);
    load_word(c, T5, R(FP) + 0xc);
    load_word(c, T6, R(FP) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(FP) + 0x14);
    load_word(c, T5, R(FP) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(FP) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T2) + 0x10);
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0480012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T2) + 0x2c);
    MEM_W32(R(V0), gte_read_data(c, 25));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x4, gte_read_data(c, 26));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x8, gte_read_data(c, 27));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0xa8);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    load_word(c, V0, R(T2) + 0x2c);
    load_word(c, V1, R(T2) + 0x34);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(T2) + 0x2c, R(V0));
    load_word(c, V0, R(T2) + 0x30);
    set_reg(c, V1, R(V1) << 2);
    store_word(c, R(T2) + 0x34, R(V1));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(T2) + 0x30, R(V0));
    load_word(c, S0, R(SP) + 0xb0);
    guest_nop(c);
    load_word(c, V0, R(S0) + 0x20);
    guest_nop(c);
    if (guest_branch(c, R(V0) == R(T2)))
        goto L_8002693C;
    load_byte(c, V0, R(T2) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(S0) + R(V0));
    load_half(c, V0, R(V0) + 0x10a);
    guest_nop(c);
    set_reg(c, S6, R(V0) & 0x1f00);
L_8002693C:;
    set_address(c, S7, 0x8009b2a8);
    set_address(c, S5, 0x80081be4);
    set_address(c, S4, 0x80083be4);
    R(S1) = R(SP);
    guest_branch(c, true);
    goto L_800269AC;
L_8002695C:;
    set_reg(c, S3, R(S3) - 0x1);
    load_word(c, T7, R(S1));
    guest_nop(c);
    load_word(c, T4, R(T7));
    load_word(c, T5, R(T7) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x8);
    load_word(c, T5, R(T7) + 0xc);
    load_word(c, T6, R(T7) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x14);
    load_word(c, T5, R(T7) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(T7) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T2, R(S1) + 0x4);
L_800269AC:;
    set_reg(c, V0, R(S3) << 3);
    set_reg(c, S2, R(V0) + R(SP));
L_800269B4:;
    load_word(c, V0, R(T2) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800269D8;
    store_word(c, R(S2) + 0x4, R(V0));
    store_word(c, R(S2), R(T7));
    set_reg(c, S2, R(S2) + 0x8);
    set_reg(c, S1, R(S1) + 0x8);
    set_reg(c, S3, R(S3) + 0x1);
L_800269D8:;
    load_byte(c, V0, R(T2) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 1;
        if (guest_branch(c, taken))
            goto L_80026A00;
    }
    load_word(c, S0, R(SP) + 0xb0);
    guest_nop(c);
    set_reg(c, V0, R(S0) + R(V0));
    load_signed_half(c, T5, R(V0) + 0x10a);
    guest_branch(c, true);
    goto L_80026A04;
L_80026A00:;
    set_reg(c, T5, 0);
L_80026A04:;
    {
        const bool taken = R(S6) != 0;
        R(V0) = R(T5) & R(S6);
        if (guest_branch(c, taken))
            goto L_80026A20;
    }
    set_reg(c, V0, R(T5) & 0x1f00);
    if (guest_branch(c, R(V0) == 0))
        goto L_80026A28;
    guest_branch(c, true);
    goto L_80026F60;
L_80026A20:;
    if (guest_branch(c, R(V0) == 0))
        goto L_80026F60;
L_80026A28:;
    load_word(c, S0, R(SP) + 0xb8);
    guest_nop(c);
    {
        const bool taken = R(T2) == R(S0);
        R(V0) = R(T2) + 0x10;
        if (guest_branch(c, taken))
            goto L_80026A6C;
    }
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0480012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T2) + 0x2c);
    MEM_W32(R(V0), gte_read_data(c, 25));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x4, gte_read_data(c, 26));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x8, gte_read_data(c, 27));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0xa8);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
L_80026A6C:;
    load_word(c, V0, R(T2) + 0xc);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0x8;
        if (guest_branch(c, taken))
            goto L_80026A98;
    }
    load_word(c, V0, R(T2) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(T5) & 0x8;
        if (guest_branch(c, taken))
            goto L_80026A98;
    }
    set_reg(c, V0, R(T5) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(T5) & 0x8;
        if (guest_branch(c, taken))
            goto L_80026CDC;
    }
L_80026A98:;
    if (guest_branch(c, R(V0) == 0))
        goto L_80026B28;
    load_word(c, A0, R(S7));
    load_word(c, A1, R(S7) + 0x4);
    load_word(c, V1, R(S7) + 0x8);
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, A0, (u32)((s32)R(A0) >> 4));
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(S5));
    set_reg(c, A1, R(A1) + 0x2);
    set_reg(c, A1, (u32)((s32)R(A1) >> 3));
    set_reg(c, A1, R(A1) & 0x1ffe);
    set_reg(c, V1, R(V1) + 0x2);
    set_reg(c, V1, (u32)((s32)R(V1) >> 3));
    set_reg(c, V1, R(V1) & 0x1ffe);
    set_reg(c, A0, R(A0) & 0xfff);
    set_reg(c, A0, R(A0) << 1);
    load_half(c, V0, R(V0));
    set_reg(c, A0, R(A0) + R(S4));
    set_reg(c, V0, R(V0) & 0xfff);
    set_reg(c, T3, R(V0) >> 2);
    set_reg(c, V0, R(A1) + R(S5));
    load_half(c, A3, R(V0));
    set_reg(c, V0, R(V1) + R(S5));
    set_reg(c, A1, R(A1) + R(S4));
    set_reg(c, V1, R(V1) + R(S4));
    load_half(c, A2, R(V0));
    load_half(c, V0, R(A0));
    load_half(c, A0, R(A1));
    set_reg(c, A3, R(A3) << 16);
    set_reg(c, A3, (u32)((s32)R(A3) >> 18));
    set_reg(c, A2, R(A2) << 16);
    set_reg(c, A2, (u32)((s32)R(A2) >> 18));
    set_reg(c, V0, R(V0) << 16);
    R(T1) = (u32)((s32)R(V0) >> 18);
    guest_branch(c, true);
    goto L_80026BA4;
L_80026B28:;
    load_word(c, A1, R(T2) + 0x40);
    load_word(c, A0, R(T2) + 0x44);
    load_word(c, V1, R(T2) + 0x48);
    set_reg(c, A1, R(A1) + 0x2);
    set_reg(c, A1, (u32)((s32)R(A1) >> 3));
    set_reg(c, A1, R(A1) & 0x1ffe);
    set_reg(c, V0, R(A1) + R(S5));
    set_reg(c, A0, R(A0) + 0x2);
    set_reg(c, A0, (u32)((s32)R(A0) >> 3));
    set_reg(c, A0, R(A0) & 0x1ffe);
    set_reg(c, V1, R(V1) + 0x2);
    set_reg(c, V1, (u32)((s32)R(V1) >> 3));
    set_reg(c, V1, R(V1) & 0x1ffe);
    set_reg(c, A1, R(A1) + R(S4));
    load_half(c, V0, R(V0));
    load_half(c, A1, R(A1));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T3, (u32)((s32)R(V0) >> 18));
    set_reg(c, V0, R(A0) + R(S5));
    load_half(c, A2, R(V0));
    set_reg(c, V0, R(V1) + R(S5));
    set_reg(c, A1, R(A1) << 16);
    set_reg(c, A0, R(A0) + R(S4));
    set_reg(c, T1, (u32)((s32)R(A1) >> 18));
    set_reg(c, V1, R(V1) + R(S4));
    load_half(c, V0, R(V0));
    load_half(c, A0, R(A0));
    set_reg(c, A2, R(A2) << 16);
    set_reg(c, A3, (u32)((s32)R(A2) >> 18));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, A2, (u32)((s32)R(V0) >> 18));
L_80026BA4:;
    set_reg(c, A0, R(A0) << 16);
    load_half(c, V0, R(V1));
    set_reg(c, A0, (u32)((s32)R(A0) >> 18));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T0, (u32)((s32)R(V0) >> 18));
    nc_mult(c, R(A3), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T4, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(A2), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T6, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T3), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T8, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T3), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T1), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T9, c->lo);
    set_reg(c, A1, (u32)((s32)R(V0) >> 12));
    guest_nop(c);
    nc_mult(c, R(A1), R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, S0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T1), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T1), R(A3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(T3), R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, c->lo);
    set_reg(c, A2, (u32)((s32)R(A3) >> 12));
    guest_nop(c);
    nc_mult(c, R(A2), R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0x94, 0);
    store_word(c, R(SP) + 0x98, 0);
    set_reg(c, T1, c->lo);
    store_word(c, R(SP) + 0x9c, 0);
    set_reg(c, A0, (u32)((s32)R(V0) >> 12));
    nc_mult(c, R(A0), R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    store_word(c, R(SP) + 0xc0, R(S0));
    load_word(c, S0, R(SP) + 0xc0);
    set_reg(c, V1, (u32)((s32)R(V1) >> 12));
    set_reg(c, A3, (u32)((s32)R(S0) >> 12));
    set_reg(c, V0, 0 - R(T0));
    store_half(c, R(SP) + 0x82, R(V0));
    set_reg(c, V0, (u32)((s32)R(T4) >> 12));
    store_half(c, R(SP) + 0x80, R(V0));
    set_reg(c, V0, 0 - R(T6));
    set_reg(c, V0, (u32)((s32)R(V0) >> 12));
    store_half(c, R(SP) + 0x84, R(V0));
    set_reg(c, T3, c->lo);
    set_reg(c, V0, (u32)((s32)R(T8) >> 12));
    store_half(c, R(SP) + 0x88, R(V0));
    nc_mult(c, R(V1), R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(T9) >> 12));
    store_half(c, R(SP) + 0x8e, R(V0));
    set_reg(c, V1, R(A3) - R(V1));
    set_reg(c, A3, (u32)((s32)R(T1) >> 12));
    set_reg(c, A0, R(A3) + R(A0));
    set_reg(c, A3, (u32)((s32)R(T3) >> 12));
    set_reg(c, V0, 0 - R(A3));
    set_reg(c, V0, R(V0) - R(A2));
    store_half(c, R(SP) + 0x86, R(V1));
    store_half(c, R(SP) + 0x8c, R(A0));
    store_half(c, R(SP) + 0x8a, R(V0));
    set_reg(c, T0, c->lo);
    set_reg(c, A3, (u32)((s32)R(T0) >> 12));
    set_reg(c, A1, R(A1) - R(A3));
    store_half(c, R(SP) + 0x90, R(A1));
L_80026CDC:;
    set_reg(c, V0, R(T5) & 0x8);
    if (guest_branch(c, R(V0) == 0))
        goto L_80026E28;
    load_word(c, T4, R(FP));
    load_word(c, T5, R(FP) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(FP) + 0x8);
    load_word(c, T5, R(FP) + 0xc);
    load_word(c, T6, R(FP) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x80);
    load_half(c, T4, R(V0));
    load_half(c, T5, R(V0) + 0x6);
    load_half(c, T6, R(V0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(T2) + 0x18);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V1), R(T4));
    store_half(c, R(V1) + 0x6, R(T5));
    store_half(c, R(V1) + 0xc, R(T6));
    set_reg(c, V0, R(SP) + 0x82);
    load_half(c, T4, R(V0));
    load_half(c, T5, R(V0) + 0x6);
    load_half(c, T6, R(V0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T2) + 0x1a);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V0), R(T4));
    store_half(c, R(V0) + 0x6, R(T5));
    store_half(c, R(V0) + 0xc, R(T6));
    set_reg(c, V0, R(SP) + 0x84);
    load_half(c, T4, R(V0));
    load_half(c, T5, R(V0) + 0x6);
    load_half(c, T6, R(V0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T2) + 0x1c);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V0), R(T4));
    store_half(c, R(V0) + 0x6, R(T5));
    store_half(c, R(V0) + 0xc, R(T6));
    set_reg(c, T7, R(V1));
    load_word(c, T4, R(T7));
    load_word(c, T5, R(T7) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x8);
    load_word(c, T5, R(T7) + 0xc);
    load_word(c, T6, R(T7) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x14);
    load_word(c, T5, R(T7) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(T7) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_branch(c, true);
    goto L_80026F60;
L_80026E28:;
    load_word(c, T4, R(T7));
    load_word(c, T5, R(T7) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x8);
    load_word(c, T5, R(T7) + 0xc);
    load_word(c, T6, R(T7) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x80);
    load_half(c, T4, R(V0));
    load_half(c, T5, R(V0) + 0x6);
    load_half(c, T6, R(V0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(T2) + 0x18);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V1), R(T4));
    store_half(c, R(V1) + 0x6, R(T5));
    store_half(c, R(V1) + 0xc, R(T6));
    set_reg(c, V0, R(SP) + 0x82);
    load_half(c, T4, R(V0));
    load_half(c, T5, R(V0) + 0x6);
    load_half(c, T6, R(V0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T2) + 0x1a);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V0), R(T4));
    store_half(c, R(V0) + 0x6, R(T5));
    store_half(c, R(V0) + 0xc, R(T6));
    set_reg(c, V0, R(SP) + 0x84);
    load_half(c, T4, R(V0));
    load_half(c, T5, R(V0) + 0x6);
    load_half(c, T6, R(V0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(T2) + 0x1c);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V0), R(T4));
    store_half(c, R(V0) + 0x6, R(T5));
    store_half(c, R(V0) + 0xc, R(T6));
    set_reg(c, T7, R(V1));
    load_word(c, T4, R(T7));
    load_word(c, T5, R(T7) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x8);
    load_word(c, T5, R(T7) + 0xc);
    load_word(c, T6, R(T7) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x14);
    load_word(c, T5, R(T7) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(T7) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
L_80026F60:;
    load_word(c, T2, R(T2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(T2) != 0))
        goto L_800269B4;
    {
        const bool taken = R(S3) != 0;
        R(S1) = R(S1) - 0x8;
        if (guest_branch(c, taken))
            goto L_8002695C;
    }
    load_word(c, FP, R(SP) + 0xe8);
    load_word(c, S7, R(SP) + 0xe4);
    load_word(c, S6, R(SP) + 0xe0);
    load_word(c, S5, R(SP) + 0xdc);
    load_word(c, S4, R(SP) + 0xd8);
    load_word(c, S3, R(SP) + 0xd4);
    load_word(c, S2, R(SP) + 0xd0);
    load_word(c, S1, R(SP) + 0xcc);
    load_word(c, S0, R(SP) + 0xc8);
    set_reg(c, SP, R(SP) + 0xf0);
    guest_return(c);
    return true;
}

bool nc_psx2_80027288(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, A3, R(A2));
    set_reg(c, A1, R(A1) + 0x18);
    load_word(c, T0, R(A0) + 0x8);
    load_word(c, T4, R(A1));
    load_word(c, T5, R(A1) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(A1) + 0x8);
    load_word(c, T5, R(A1) + 0xc);
    load_word(c, T6, R(A1) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(A1) + 0x14);
    load_word(c, T5, R(A1) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(A1) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_byte(c, V0, R(A0) + 0x4);
    set_reg(c, AT, guest_hi(0x8009e0d8));
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, T1, R(AT) + lo(0x8009e0d8));
    guest_nop(c);
    {
        const bool taken = R(T1) == 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_80027388;
    }
    set_reg(c, T3, R(SP) + 0x4);
    set_reg(c, T2, R(SP) + 0x8);
    set_reg(c, A2, R(A2) + 0x14);
L_80027300:;
    set_reg(c, V1, R(T0) + 0x8);
    set_reg(c, V0, R(T0) + 0x10);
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
    set_reg(c, A1, R(A1) + 0x3);
    set_reg(c, T0, R(T0) + 0x18);
    set_reg(c, V1, R(A3) + 0x8);
    set_reg(c, V0, R(A3) + 0x10);
    MEM_W32(R(A3), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(SP), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(T3), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(T2), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP));
    set_reg(c, A3, R(A3) + 0x18);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(A2) - 0x10, R(V0));
    load_word(c, V0, R(SP) + 0x4);
    load_word(c, V1, R(SP) + 0x8);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    set_reg(c, V1, (u32)((s32)R(V1) >> 2));
    store_half(c, R(A2) - 0x8, R(V0));
    store_half(c, R(A2), R(V1));
    set_reg(c, V0, (s32)R(A1) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(A2) = R(A2) + 0x18;
        if (guest_branch(c, taken))
            goto L_80027300;
    }
L_80027388:;
    load_byte(c, T1, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A1) < (s32)R(T1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800273E4;
L_8002739C:;
    gte_write_data(c, 0, MEM_R32(R(T0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, T0, R(T0) + 0x8);
    MEM_W32(R(A3), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    R(T4) = gte_read_data(c, 19);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    store_word(c, R(SP), R(T4));
    load_word(c, V0, R(SP));
    guest_nop(c);
    store_half(c, R(A3) + 0x4, R(V0));
    set_reg(c, V0, (s32)R(A1) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(A3) = R(A3) + 0x8;
        if (guest_branch(c, taken))
            goto L_8002739C;
    }
L_800273E4:;
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_800273F0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, A3, R(A2));
    set_reg(c, A1, R(A1) + 0x18);
    load_word(c, T0, R(A0) + 0x8);
    load_word(c, T4, R(A1));
    load_word(c, T5, R(A1) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(A1) + 0x8);
    load_word(c, T5, R(A1) + 0xc);
    load_word(c, T6, R(A1) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(A1) + 0x14);
    load_word(c, T5, R(A1) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(A1) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_byte(c, V0, R(A0) + 0x4);
    set_reg(c, AT, guest_hi(0x8009e0d8));
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, T1, R(AT) + lo(0x8009e0d8));
    guest_nop(c);
    {
        const bool taken = R(T1) == 0;
        R(A1) = 0;
        if (guest_branch(c, taken))
            goto L_800274F0;
    }
    set_reg(c, T3, R(SP) + 0x4);
    set_reg(c, T2, R(SP) + 0x8);
    set_reg(c, A2, R(A2) + 0x14);
L_80027468:;
    set_reg(c, V1, R(T0) + 0x8);
    set_reg(c, V0, R(T0) + 0x10);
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
    set_reg(c, A1, R(A1) + 0x3);
    set_reg(c, T0, R(T0) + 0x18);
    set_reg(c, V1, R(A3) + 0x8);
    set_reg(c, V0, R(A3) + 0x10);
    MEM_W32(R(A3), gte_read_data(c, 12));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V1), gte_read_data(c, 13));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(SP), gte_read_data(c, 17));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(T3), gte_read_data(c, 18));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(T2), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP));
    set_reg(c, A3, R(A3) + 0x18);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    store_half(c, R(A2) - 0x10, R(V0));
    load_word(c, V0, R(SP) + 0x4);
    load_word(c, V1, R(SP) + 0x8);
    set_reg(c, V0, (u32)((s32)R(V0) >> 4));
    set_reg(c, V1, (u32)((s32)R(V1) >> 4));
    store_half(c, R(A2) - 0x8, R(V0));
    store_half(c, R(A2), R(V1));
    set_reg(c, V0, (s32)R(A1) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(A2) = R(A2) + 0x18;
        if (guest_branch(c, taken))
            goto L_80027468;
    }
L_800274F0:;
    load_byte(c, T1, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, (s32)R(A1) < (s32)R(T1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80027550;
L_80027504:;
    gte_write_data(c, 0, MEM_R32(R(T0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(T0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, R(A1) + 0x1);
    set_reg(c, T0, R(T0) + 0x8);
    MEM_W32(R(A3), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    R(T4) = gte_read_data(c, 19);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    store_word(c, R(SP), R(T4));
    load_word(c, V0, R(SP));
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(A3) + 0x4, R(V0));
    set_reg(c, V0, (s32)R(A1) < (s32)R(T1));
    {
        const bool taken = R(V0) != 0;
        R(A3) = R(A3) + 0x8;
        if (guest_branch(c, taken))
            goto L_80027504;
    }
L_80027550:;
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8002755C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x68);
    set_reg(c, T0, R(A1));
    store_word(c, R(SP) + 0x54, R(S5));
    load_word(c, S5, R(GP) + 0x37c);
    load_word(c, A1, R(SP) + 0x78);
    store_word(c, R(SP) + 0x18, R(A3));
    set_reg(c, A3, 0);
    store_word(c, R(SP) + 0x5c, R(S7));
    load_word(c, S7, R(GP) + 0x29c);
    store_word(c, R(SP) + 0x64, R(RA));
    store_word(c, R(SP) + 0x60, R(FP));
    store_word(c, R(SP) + 0x58, R(S6));
    store_word(c, R(SP) + 0x50, R(S4));
    store_word(c, R(SP) + 0x4c, R(S3));
    store_word(c, R(SP) + 0x48, R(S2));
    store_word(c, R(SP) + 0x44, R(S1));
    store_word(c, R(SP) + 0x40, R(S0));
    store_word(c, R(SP) + 0x10, R(A2));
    load_word(c, V1, R(A0) + 0x18);
    set_reg(c, V0, R(A1) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(T1) = 0;
        if (guest_branch(c, taken))
            goto L_800275BC;
    }
    set_reg(c, A3, 0x2);
    set_reg(c, T1, 0x20);
L_800275BC:;
    set_reg(c, V0, R(A1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A1) & 0x4;
        if (guest_branch(c, taken))
            goto L_800275D0;
    }
    set_reg(c, A3, 0x2);
    set_reg(c, T1, 0x40);
L_800275D0:;
    if (guest_branch(c, R(V0) == 0))
        goto L_800275DC;
    set_reg(c, A3, 0x2);
L_800275DC:;
    load_byte(c, A0, R(A0) + 0x1);
    set_reg(c, S6, 0);
    {
        const bool taken = R(A0) == 0;
        MEM_W32(R(SP) + 0x20, R(A0));
        if (guest_branch(c, taken))
            goto L_80027728;
    }
    set_reg(c, FP, 0x00ff0000);
    set_reg(c, FP, R(FP) | 0xffff);
    set_reg(c, T2, 0xff000000);
    set_reg(c, S4, R(V1) + 0x3);
    set_reg(c, S0, R(S5) + 0x16);
L_80027600:;
    load_signed_half(c, V0, R(S4) + 0xd);
    load_signed_half(c, V1, R(S4) + 0xf);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, S3, R(V0) + R(T0));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, S1, R(V1) + R(T0));
    load_signed_half(c, V0, R(S4) + 0xb);
    load_word(c, A0, R(S3));
    load_word(c, A1, R(S1));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, S2, R(V0) + R(T0));
    load_word(c, A2, R(S2));
    store_word(c, R(SP) + 0x30, R(A3));
    store_word(c, R(SP) + 0x34, R(T0));
    store_word(c, R(SP) + 0x38, R(T1));
    MEM_W32(R(SP) + 0x3c, R(T2));
    guest_call(c, 0x8007a560, 0x80027644);
    load_word(c, A3, R(SP) + 0x30);
    load_word(c, T0, R(SP) + 0x34);
    load_word(c, T1, R(SP) + 0x38);
    load_word(c, T2, R(SP) + 0x3c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x400;
        if (guest_branch(c, taken))
            goto L_80027710;
    }
    if (guest_branch(c, R(S7) == R(V0)))
        goto L_80027710;
    load_word(c, V0, R(S3));
    load_signed_half(c, A1, R(S2) + 0x4);
    load_signed_half(c, A0, R(S1) + 0x4);
    load_signed_half(c, A2, R(S3) + 0x4);
    store_word(c, R(S0) - 0xe, R(V0));
    load_word(c, V0, R(S1));
    set_reg(c, S7, R(S7) + 0x1);
    store_word(c, R(S0) - 0x6, R(V0));
    load_word(c, V0, R(S2));
    load_word(c, T3, R(SP) + 0x18);
    set_reg(c, A0, R(A1) + R(A0));
    store_word(c, R(S0) - 0x12, R(T3));
    store_word(c, R(S0) + 0x2, R(V0));
    load_word(c, V0, R(S4) + 0x1);
    set_reg(c, A0, R(A0) + R(A2));
    store_word(c, R(S0) - 0xa, R(V0));
    load_word(c, V0, R(S4) + 0x5);
    set_reg(c, A0, R(A0) + R(A1));
    store_word(c, R(S0) - 0x2, R(V0));
    load_half(c, V0, R(S4) + 0x9);
    set_reg(c, A0, R(A0) & 0x1ffc);
    store_half(c, R(S0) + 0x6, R(V0));
    load_half(c, V0, R(S0));
    load_byte(c, V1, R(S4));
    set_reg(c, V0, R(V0) | R(T1));
    set_reg(c, V1, R(V1) | R(A3));
    store_half(c, R(S0), R(V0));
    store_byte(c, R(S0) - 0xf, R(V1));
    set_reg(c, S0, R(S0) + 0x20);
    load_word(c, T3, R(SP) + 0x10);
    load_word(c, V1, R(S5));
    set_reg(c, A0, R(A0) + R(T3));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(T2));
    set_reg(c, V0, R(V0) & R(FP));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S5), R(V1));
    set_reg(c, V1, R(S5) & R(FP));
    load_word(c, V0, R(A0));
    set_reg(c, S5, R(S5) + 0x20);
    set_reg(c, V0, R(V0) & R(T2));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
L_80027710:;
    set_reg(c, S6, R(S6) + 0x1);
    load_word(c, T3, R(SP) + 0x20);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S6) < (s32)R(T3));
    {
        const bool taken = R(V0) != 0;
        R(S4) = R(S4) + 0x18;
        if (guest_branch(c, taken))
            goto L_80027600;
    }
L_80027728:;
    store_word(c, R(GP) + 0x37c, R(S5));
    store_word(c, R(GP) + 0x29c, R(S7));
    load_word(c, RA, R(SP) + 0x64);
    load_word(c, FP, R(SP) + 0x60);
    load_word(c, S7, R(SP) + 0x5c);
    load_word(c, S6, R(SP) + 0x58);
    load_word(c, S5, R(SP) + 0x54);
    load_word(c, S4, R(SP) + 0x50);
    load_word(c, S3, R(SP) + 0x4c);
    load_word(c, S2, R(SP) + 0x48);
    load_word(c, S1, R(SP) + 0x44);
    load_word(c, S0, R(SP) + 0x40);
    set_reg(c, SP, R(SP) + 0x68);
    guest_return(c);
    return true;
}

bool nc_psx2_80027764(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x68);
    set_reg(c, T0, R(A1));
    set_reg(c, T1, R(A3));
    store_word(c, R(SP) + 0x60, R(FP));
    set_reg(c, FP, 0);
    store_word(c, R(SP) + 0x64, R(RA));
    store_word(c, R(SP) + 0x5c, R(S7));
    store_word(c, R(SP) + 0x58, R(S6));
    store_word(c, R(SP) + 0x54, R(S5));
    store_word(c, R(SP) + 0x50, R(S4));
    store_word(c, R(SP) + 0x4c, R(S3));
    store_word(c, R(SP) + 0x48, R(S2));
    store_word(c, R(SP) + 0x44, R(S1));
    store_word(c, R(SP) + 0x40, R(S0));
    store_word(c, R(SP) + 0x10, R(A2));
    load_word(c, S7, R(A0) + 0x14);
    load_word(c, S5, R(GP) + 0x354);
    load_word(c, V0, R(SP) + 0x78);
    load_word(c, S6, R(GP) + 0x3d0);
    load_byte(c, A0, R(A0));
    set_reg(c, V0, R(V0) & 0x7);
    set_reg(c, V0, 0 < R(V0));
    set_reg(c, V0, R(V0) << 1);
    store_word(c, R(SP) + 0x18, R(A0));
    {
        const bool taken = R(A0) == 0;
        MEM_W8(R(SP) + 0x20, (u8)R(V0));
        if (guest_branch(c, taken))
            goto L_80027918;
    }
    set_reg(c, A3, 0x00ff0000);
    set_reg(c, A3, R(A3) | 0xffff);
    set_reg(c, T2, 0xff000000);
    set_reg(c, S4, R(S7) + 0xa);
    set_reg(c, S3, R(S5) + 0x7);
L_800277E0:;
    load_signed_half(c, V0, R(S4) - 0x6);
    load_signed_half(c, V1, R(S4) - 0x4);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, S2, R(V0) + R(T0));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, S0, R(V1) + R(T0));
    load_signed_half(c, V0, R(S4) - 0x2);
    load_word(c, A0, R(S2));
    load_word(c, A1, R(S0));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, S1, R(V0) + R(T0));
    load_word(c, A2, R(S1));
    store_word(c, R(SP) + 0x30, R(A3));
    store_word(c, R(SP) + 0x34, R(T0));
    store_word(c, R(SP) + 0x38, R(T1));
    MEM_W32(R(SP) + 0x3c, R(T2));
    guest_call(c, 0x8007a560, 0x80027824);
    load_word(c, A3, R(SP) + 0x30);
    load_word(c, T0, R(SP) + 0x34);
    load_word(c, T1, R(SP) + 0x38);
    load_word(c, T2, R(SP) + 0x3c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x80;
        if (guest_branch(c, taken))
            goto L_800278FC;
    }
    if (guest_branch(c, R(S6) == R(V0)))
        goto L_800278FC;
    load_word(c, V0, R(S2));
    load_signed_half(c, A0, R(S1) + 0x4);
    load_signed_half(c, V1, R(S0) + 0x4);
    load_signed_half(c, A1, R(S2) + 0x4);
    set_reg(c, V1, R(A0) + R(V1));
    set_reg(c, V1, R(V1) + R(A1));
    set_reg(c, V1, R(V1) + R(A0));
    store_word(c, R(S3) + 0x1, R(V0));
    load_word(c, V0, R(S0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 2));
    store_word(c, R(S3) + 0x5, R(V0));
    load_word(c, V0, R(S1));
    set_reg(c, A0, R(V1) & 0x7ff);
    {
        const bool taken = R(T1) == 0;
        MEM_W32(R(S3) + 0x9, R(V0));
        if (guest_branch(c, taken))
            goto L_8002789C;
    }
    load_half(c, V0, R(S4));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(T1));
    load_word(c, V0, R(V0));
    MEM_W32(R(S3) - 0x3, R(V0));
    guest_branch(c, true);
    goto L_800278A8;
L_8002789C:;
    load_word(c, V0, R(S7));
    guest_nop(c);
    store_word(c, R(S3) - 0x3, R(V0));
L_800278A8:;
    set_reg(c, S6, R(S6) + 0x1);
    load_byte(c, V0, R(S3));
    load_byte(c, T3, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 2);
    set_reg(c, V0, R(V0) | R(T3));
    store_byte(c, R(S3), R(V0));
    set_reg(c, S3, R(S3) + 0x14);
    load_word(c, T3, R(SP) + 0x10);
    load_word(c, V1, R(S5));
    set_reg(c, A0, R(A0) + R(T3));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(T2));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S5), R(V1));
    set_reg(c, V1, R(S5) & R(A3));
    load_word(c, V0, R(A0));
    set_reg(c, S5, R(S5) + 0x14);
    set_reg(c, V0, R(V0) & R(T2));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
L_800278FC:;
    set_reg(c, FP, R(FP) + 0x1);
    set_reg(c, S4, R(S4) + 0xc);
    load_word(c, T3, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, (s32)R(FP) < (s32)R(T3));
    {
        const bool taken = R(V0) != 0;
        R(S7) = R(S7) + 0xc;
        if (guest_branch(c, taken))
            goto L_800277E0;
    }
L_80027918:;
    store_word(c, R(GP) + 0x354, R(S5));
    store_word(c, R(GP) + 0x3d0, R(S6));
    load_word(c, RA, R(SP) + 0x64);
    load_word(c, FP, R(SP) + 0x60);
    load_word(c, S7, R(SP) + 0x5c);
    load_word(c, S6, R(SP) + 0x58);
    load_word(c, S5, R(SP) + 0x54);
    load_word(c, S4, R(SP) + 0x50);
    load_word(c, S3, R(SP) + 0x4c);
    load_word(c, S2, R(SP) + 0x48);
    load_word(c, S1, R(SP) + 0x44);
    load_word(c, S0, R(SP) + 0x40);
    set_reg(c, SP, R(SP) + 0x68);
    guest_return(c);
    return true;
}

bool nc_psx2_80027954(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x68);
    store_word(c, R(SP) + 0x58, R(S6));
    set_reg(c, S6, R(A1));
    store_word(c, R(SP) + 0x54, R(S5));
    load_word(c, S5, R(GP) + 0x380);
    load_word(c, A1, R(SP) + 0x78);
    set_reg(c, T1, 0);
    store_word(c, R(SP) + 0x60, R(FP));
    load_word(c, FP, R(GP) + 0x2a0);
    store_word(c, R(SP) + 0x64, R(RA));
    store_word(c, R(SP) + 0x5c, R(S7));
    store_word(c, R(SP) + 0x50, R(S4));
    store_word(c, R(SP) + 0x4c, R(S3));
    store_word(c, R(SP) + 0x48, R(S2));
    store_word(c, R(SP) + 0x44, R(S1));
    store_word(c, R(SP) + 0x40, R(S0));
    store_word(c, R(SP) + 0x10, R(A2));
    store_word(c, R(SP) + 0x18, R(A3));
    load_word(c, V1, R(A0) + 0x20);
    set_reg(c, V0, R(A1) & 0x1);
    {
        const bool taken = R(V0) == 0;
        R(T2) = 0;
        if (guest_branch(c, taken))
            goto L_800279B4;
    }
    set_reg(c, T1, 0x2);
    set_reg(c, T2, 0x20);
L_800279B4:;
    set_reg(c, V0, R(A1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A1) & 0x4;
        if (guest_branch(c, taken))
            goto L_800279C8;
    }
    set_reg(c, T1, 0x2);
    set_reg(c, T2, 0x40);
L_800279C8:;
    if (guest_branch(c, R(V0) == 0))
        goto L_800279D4;
    set_reg(c, T1, 0x2);
L_800279D4:;
    load_byte(c, A0, R(A0) + 0x3);
    set_reg(c, S7, 0);
    {
        const bool taken = R(A0) == 0;
        MEM_W32(R(SP) + 0x20, R(A0));
        if (guest_branch(c, taken))
            goto L_80027B54;
    }
    set_reg(c, T0, 0x00ff0000);
    set_reg(c, T0, R(T0) | 0xffff);
    set_reg(c, T3, 0xff000000);
    set_reg(c, S1, R(V1) + 0x3);
    set_reg(c, S0, R(S5) + 0x16);
L_800279F8:;
    load_signed_half(c, V0, R(S1) + 0xb);
    load_signed_half(c, V1, R(S1) + 0xf);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, S2, R(V0) + R(S6));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, S3, R(V1) + R(S6));
    load_signed_half(c, V0, R(S1) + 0x13);
    load_word(c, A0, R(S2));
    load_word(c, A1, R(S3));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, S4, R(V0) + R(S6));
    load_word(c, A2, R(S4));
    store_word(c, R(SP) + 0x30, R(T0));
    store_word(c, R(SP) + 0x34, R(T1));
    store_word(c, R(SP) + 0x38, R(T2));
    MEM_W32(R(SP) + 0x3c, R(T3));
    guest_call(c, 0x8007a560, 0x80027a3c);
    load_word(c, T0, R(SP) + 0x30);
    load_word(c, T1, R(SP) + 0x34);
    load_word(c, T2, R(SP) + 0x38);
    load_word(c, T3, R(SP) + 0x3c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x200;
        if (guest_branch(c, taken))
            goto L_80027B3C;
    }
    if (guest_branch(c, R(FP) == R(V0)))
        goto L_80027B3C;
    load_signed_half(c, V0, R(S1) + 0x11);
    load_word(c, V1, R(S2));
    load_signed_half(c, A1, R(S3) + 0x4);
    load_signed_half(c, A2, R(S2) + 0x4);
    load_signed_half(c, A3, R(S4) + 0x4);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(S6));
    load_signed_half(c, A0, R(V0) + 0x4);
    store_word(c, R(S0) - 0xe, R(V1));
    load_word(c, V0, R(S3));
    guest_nop(c);
    store_word(c, R(S0) - 0x6, R(V0));
    load_word(c, V0, R(S4));
    guest_nop(c);
    store_word(c, R(S0) + 0x2, R(V0));
    load_signed_half(c, V0, R(S1) + 0x11);
    load_word(c, T4, R(SP) + 0x18);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(S6));
    load_word(c, V0, R(V0));
    set_reg(c, FP, R(FP) + 0x1);
    store_word(c, R(S0) - 0x12, R(T4));
    store_word(c, R(S0) + 0xa, R(V0));
    load_word(c, V0, R(S1) + 0x1);
    set_reg(c, A0, R(A0) + R(A1));
    store_word(c, R(S0) - 0xa, R(V0));
    load_word(c, V0, R(S1) + 0x5);
    set_reg(c, A0, R(A0) + R(A2));
    store_word(c, R(S0) - 0x2, R(V0));
    load_half(c, V0, R(S1) + 0x9);
    set_reg(c, A0, R(A0) + R(A3));
    store_half(c, R(S0) + 0x6, R(V0));
    load_half(c, V0, R(S1) + 0xd);
    set_reg(c, A0, R(A0) & 0x1ffc);
    store_half(c, R(S0) + 0xe, R(V0));
    load_half(c, V0, R(S0));
    load_byte(c, V1, R(S1));
    set_reg(c, V0, R(V0) | R(T2));
    set_reg(c, V1, R(V1) | R(T1));
    store_half(c, R(S0), R(V0));
    store_byte(c, R(S0) - 0xf, R(V1));
    set_reg(c, S0, R(S0) + 0x28);
    load_word(c, T4, R(SP) + 0x10);
    load_word(c, V1, R(S5));
    set_reg(c, A0, R(A0) + R(T4));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(T3));
    set_reg(c, V0, R(V0) & R(T0));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S5), R(V1));
    set_reg(c, V1, R(S5) & R(T0));
    load_word(c, V0, R(A0));
    set_reg(c, S5, R(S5) + 0x28);
    set_reg(c, V0, R(V0) & R(T3));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
L_80027B3C:;
    set_reg(c, S7, R(S7) + 0x1);
    load_word(c, T4, R(SP) + 0x20);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S7) < (s32)R(T4));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x1c;
        if (guest_branch(c, taken))
            goto L_800279F8;
    }
L_80027B54:;
    store_word(c, R(GP) + 0x380, R(S5));
    store_word(c, R(GP) + 0x2a0, R(FP));
    load_word(c, RA, R(SP) + 0x64);
    load_word(c, FP, R(SP) + 0x60);
    load_word(c, S7, R(SP) + 0x5c);
    load_word(c, S6, R(SP) + 0x58);
    load_word(c, S5, R(SP) + 0x54);
    load_word(c, S4, R(SP) + 0x50);
    load_word(c, S3, R(SP) + 0x4c);
    load_word(c, S2, R(SP) + 0x48);
    load_word(c, S1, R(SP) + 0x44);
    load_word(c, S0, R(SP) + 0x40);
    set_reg(c, SP, R(SP) + 0x68);
    guest_return(c);
    return true;
}

bool nc_psx2_80027B90(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x68);
    store_word(c, R(SP) + 0x58, R(S6));
    set_reg(c, S6, R(A1));
    set_reg(c, T2, R(A3));
    set_reg(c, T0, 0);
    store_word(c, R(SP) + 0x64, R(RA));
    store_word(c, R(SP) + 0x60, R(FP));
    store_word(c, R(SP) + 0x5c, R(S7));
    store_word(c, R(SP) + 0x54, R(S5));
    store_word(c, R(SP) + 0x50, R(S4));
    store_word(c, R(SP) + 0x4c, R(S3));
    store_word(c, R(SP) + 0x48, R(S2));
    store_word(c, R(SP) + 0x44, R(S1));
    store_word(c, R(SP) + 0x40, R(S0));
    store_word(c, R(SP) + 0x10, R(A2));
    load_word(c, FP, R(A0) + 0x1c);
    load_word(c, S5, R(GP) + 0x358);
    load_word(c, V0, R(SP) + 0x78);
    load_word(c, S7, R(GP) + 0x3d8);
    load_byte(c, A0, R(A0) + 0x2);
    set_reg(c, V0, R(V0) & 0x7);
    set_reg(c, V0, 0 < R(V0));
    set_reg(c, V0, R(V0) << 1);
    store_word(c, R(SP) + 0x18, R(A0));
    {
        const bool taken = R(A0) == 0;
        MEM_W8(R(SP) + 0x20, (u8)R(V0));
        if (guest_branch(c, taken))
            goto L_80027D68;
    }
    set_reg(c, T1, 0x00ff0000);
    set_reg(c, T1, R(T1) | 0xffff);
    set_reg(c, T3, 0xff000000);
    set_reg(c, S4, R(FP) + 0xc);
    set_reg(c, S3, R(S5) + 0x7);
L_80027C0C:;
    load_signed_half(c, V0, R(S4) - 0x8);
    load_signed_half(c, V1, R(S4) - 0x6);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, S0, R(V0) + R(S6));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, S1, R(V1) + R(S6));
    load_signed_half(c, V0, R(S4) - 0x2);
    load_word(c, A0, R(S0));
    load_word(c, A1, R(S1));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, S2, R(V0) + R(S6));
    load_word(c, A2, R(S2));
    store_word(c, R(SP) + 0x30, R(T0));
    store_word(c, R(SP) + 0x34, R(T1));
    store_word(c, R(SP) + 0x38, R(T2));
    MEM_W32(R(SP) + 0x3c, R(T3));
    guest_call(c, 0x8007a560, 0x80027c50);
    load_word(c, T0, R(SP) + 0x30);
    load_word(c, T1, R(SP) + 0x34);
    load_word(c, T2, R(SP) + 0x38);
    load_word(c, T3, R(SP) + 0x3c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(V0) = 0x80;
        if (guest_branch(c, taken))
            goto L_80027D4C;
    }
    if (guest_branch(c, R(S7) == R(V0)))
        goto L_80027D4C;
    load_signed_half(c, V0, R(S4) - 0x4);
    load_word(c, A0, R(S0));
    load_signed_half(c, A1, R(S1) + 0x4);
    load_signed_half(c, A2, R(S0) + 0x4);
    load_signed_half(c, A3, R(S2) + 0x4);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(S6));
    load_signed_half(c, V1, R(V0) + 0x4);
    store_word(c, R(S3) + 0x1, R(A0));
    load_word(c, V0, R(S1));
    set_reg(c, V1, R(V1) + R(A1));
    set_reg(c, V1, R(V1) + R(A2));
    store_word(c, R(S3) + 0x5, R(V0));
    load_word(c, V0, R(S2));
    set_reg(c, V1, R(V1) + R(A3));
    store_word(c, R(S3) + 0x9, R(V0));
    load_signed_half(c, V0, R(S4) - 0x4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 2));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(S6));
    load_word(c, V0, R(V0));
    set_reg(c, A0, R(V1) & 0x7ff);
    {
        const bool taken = R(T2) == 0;
        MEM_W32(R(S3) + 0xd, R(V0));
        if (guest_branch(c, taken))
            goto L_80027CEC;
    }
    load_half(c, V0, R(S4));
    guest_nop(c);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(T2));
    load_word(c, V0, R(V0));
    MEM_W32(R(S3) - 0x3, R(V0));
    guest_branch(c, true);
    goto L_80027CF8;
L_80027CEC:;
    load_word(c, V0, R(FP));
    guest_nop(c);
    store_word(c, R(S3) - 0x3, R(V0));
L_80027CF8:;
    set_reg(c, S7, R(S7) + 0x1);
    load_byte(c, V0, R(S3));
    load_byte(c, T4, R(SP) + 0x20);
    set_reg(c, A0, R(A0) << 2);
    set_reg(c, V0, R(V0) | R(T4));
    store_byte(c, R(S3), R(V0));
    set_reg(c, S3, R(S3) + 0x18);
    load_word(c, T4, R(SP) + 0x10);
    load_word(c, V1, R(S5));
    set_reg(c, A0, R(A0) + R(T4));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(T3));
    set_reg(c, V0, R(V0) & R(T1));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S5), R(V1));
    set_reg(c, V1, R(S5) & R(T1));
    load_word(c, V0, R(A0));
    set_reg(c, S5, R(S5) + 0x18);
    set_reg(c, V0, R(V0) & R(T3));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
L_80027D4C:;
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, S4, R(S4) + 0x10);
    load_word(c, T4, R(SP) + 0x18);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T0) < (s32)R(T4));
    {
        const bool taken = R(V0) != 0;
        R(FP) = R(FP) + 0x10;
        if (guest_branch(c, taken))
            goto L_80027C0C;
    }
L_80027D68:;
    store_word(c, R(GP) + 0x358, R(S5));
    store_word(c, R(GP) + 0x3d8, R(S7));
    load_word(c, RA, R(SP) + 0x64);
    load_word(c, FP, R(SP) + 0x60);
    load_word(c, S7, R(SP) + 0x5c);
    load_word(c, S6, R(SP) + 0x58);
    load_word(c, S5, R(SP) + 0x54);
    load_word(c, S4, R(SP) + 0x50);
    load_word(c, S3, R(SP) + 0x4c);
    load_word(c, S2, R(SP) + 0x48);
    load_word(c, S1, R(SP) + 0x44);
    load_word(c, S0, R(SP) + 0x40);
    set_reg(c, SP, R(SP) + 0x68);
    guest_return(c);
    return true;
}

bool nc_psx2_80027DA4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_address(c, T7, 0x800d76a8);
    store_word(c, R(SP) + 0xc, R(A2));
    store_word(c, R(A3), 0);
    load_word(c, T4, R(T7));
    load_word(c, T5, R(T7) + 0x4);
    gte_write_ctrl(c, 8, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 9, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x8);
    load_word(c, T5, R(T7) + 0xc);
    load_word(c, T6, R(T7) + 0x10);
    gte_write_ctrl(c, 10, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 11, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 12, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_address(c, T7, 0x800d7668);
    load_word(c, T4, R(T7));
    load_word(c, T5, R(T7) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x8);
    load_word(c, T5, R(T7) + 0xc);
    load_word(c, T6, R(T7) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(T7) + 0x14);
    load_word(c, T5, R(T7) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(T7) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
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
            goto L_80027ED0;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80027E58;
    set_reg(c, V1, 0xff);
L_80027E58:;
    load_word(c, V0, R(SP) + 0xc);
    guest_nop(c);
    store_word(c, R(SP), R(V0));
    load_byte(c, A2, R(SP));
    guest_nop(c);
    set_reg(c, V0, R(A2) + R(V1));
    set_reg(c, V0, (s32)R(V0) < 256);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) + R(V1);
        if (guest_branch(c, taken))
            goto L_80027E80;
    }
    set_reg(c, V0, 0xff);
L_80027E80:;
    store_byte(c, R(SP), R(V0));
    load_byte(c, A2, R(SP) + 0x1);
    guest_nop(c);
    set_reg(c, V0, R(A2) + R(V1));
    set_reg(c, V0, (s32)R(V0) < 256);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) + R(V1);
        if (guest_branch(c, taken))
            goto L_80027EA0;
    }
    set_reg(c, V0, 0xff);
L_80027EA0:;
    store_byte(c, R(SP) + 0x1, R(V0));
    load_byte(c, A2, R(SP) + 0x2);
    guest_nop(c);
    set_reg(c, V0, R(A2) + R(V1));
    set_reg(c, V0, (s32)R(V0) < 256);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) + R(V1);
        if (guest_branch(c, taken))
            goto L_80027EC0;
    }
    set_reg(c, V0, 0xff);
L_80027EC0:;
    store_byte(c, R(SP) + 0x2, R(V0));
    load_word(c, V0, R(SP));
    guest_nop(c);
    store_word(c, R(SP) + 0xc, R(V0));
L_80027ED0:;
    set_reg(c, V0, R(A1) + 0x10);
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x8);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A1, R(SP) + 0x8);
    load_word_hi(c, V1, 0x8008f108);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A1) - R(V1);
        if (guest_branch(c, taken))
            goto L_80027F38;
    }
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x8, R(V0));
    set_reg(c, V0, R(SP) + 0xc);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T7, R(SP) + 0x8);
    guest_nop(c);
    gte_write_data(c, 8, R(T7));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
L_80027F38:;
    load_word(c, V1, R(SP) + 0xc);
    load_byte(c, A1, R(A0) + 0x38d);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        MEM_W32(R(A0) + 0x2e4, R(V1));
        if (guest_branch(c, taken))
            goto L_80027FF4;
    }
    load_word(c, A2, R(A0) + 0x2b4);
    set_reg(c, T0, 0);
    set_reg(c, T4, R(V1) & 0xff);
    set_reg(c, T3, R(V1) & 0xff00);
    set_reg(c, V0, 0x00ff0000);
    set_reg(c, T2, R(V1) & R(V0));
    {
        const bool taken = R(A1) == 0;
        R(T1) = R(A2) + 0x4;
        if (guest_branch(c, taken))
            goto L_80027FE8;
    }
    set_reg(c, A1, R(A2) + 0x3);
    set_reg(c, V1, R(A2) + 0x7);
L_80027F74:;
    load_byte(c, V0, R(A2));
    guest_nop(c);
    nc_mult(c, R(V0), R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T7, c->lo);
    set_reg(c, V0, R(T7) >> 7);
    store_byte(c, R(T1), R(V0));
    load_byte(c, V0, R(A1) - 0x2);
    guest_nop(c);
    nc_mult(c, R(V0), R(T3));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T7, c->lo);
    set_reg(c, V0, R(T7) >> 15);
    store_byte(c, R(V1) - 0x2, R(V0));
    load_byte(c, V0, R(A1) - 0x1);
    guest_nop(c);
    nc_mult(c, R(V0), R(T2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, R(A2) + 0x8);
    set_reg(c, T0, R(T0) + 0x1);
    set_reg(c, T1, R(T1) + 0x8);
    set_reg(c, T7, c->lo);
    set_reg(c, V0, R(T7) >> 23);
    store_byte(c, R(V1) - 0x1, R(V0));
    load_byte(c, V0, R(A1));
    set_reg(c, A1, R(A1) + 0x8);
    store_byte(c, R(V1), R(V0));
    load_byte(c, V0, R(A0) + 0x38d);
    guest_nop(c);
    set_reg(c, V0, (s32)R(T0) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_80027F74;
    }
L_80027FE8:;
    load_word(c, V0, R(A0) + 0x2b4);
    guest_nop(c);
    store_word(c, R(A3), R(V0));
L_80027FF4:;
    load_word(c, V0, R(SP) + 0xc);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80028004(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x320);
    store_word(c, R(SP) + 0x30c, R(S5));
    set_reg(c, S5, R(A0));
    store_word(c, R(SP) + 0x300, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x318, R(FP));
    set_reg(c, FP, R(A2));
    store_word(c, R(SP) + 0x31c, R(RA));
    store_word(c, R(SP) + 0x314, R(S7));
    store_word(c, R(SP) + 0x310, R(S6));
    store_word(c, R(SP) + 0x308, R(S4));
    store_word(c, R(SP) + 0x304, R(S3));
    store_word(c, R(SP) + 0x2fc, R(S1));
    store_word(c, R(SP) + 0x2f8, R(S0));
    store_word(c, R(SP) + 0x2e8, 0);
    load_word(c, V0, R(S5) + 0x2c8);
    set_reg(c, S6, 0);
    store_word(c, R(SP) + 0x2f0, 0);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x2e0, 0);
        if (guest_branch(c, taken))
            goto L_800280F8;
    }
    load_half(c, V0, R(S5) + 0x362);
    guest_nop(c);
    set_reg(c, A0, R(V0) << 16);
    {
        const bool taken = R(A0) == 0;
        R(V1) = 0x00020000;
        if (guest_branch(c, taken))
            goto L_800280D8;
    }
    load_word(c, V0, R(S5) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = (u32)((s32)R(A0) >> 17);
        if (guest_branch(c, taken))
            goto L_800280D8;
    }
    set_reg(c, V0, R(V0) & 0x1);
    set_reg(c, V0, R(V0) < 0x1u);
    set_reg(c, V0, 0 - R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, A0, R(S5));
    set_address(c, A3, 0x800ce9cc);
    store_word(c, R(SP) + 0x2e8, R(V0));
    load_word(c, V1, R(A3));
    set_reg(c, A1, 0x1);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V0, R(V1) << 16);
    set_reg(c, A2, R(V1) << 8);
    set_reg(c, V0, R(V0) + R(A2));
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(SP) + 0x2e8, R(V0));
    MEM_W32(R(A3), R(V1));
    guest_call(c, 0x80051568, 0x800280d0);
    R(A0) = R(S5);
    guest_branch(c, true);
    goto L_800280FC;
L_800280D8:;
    set_reg(c, A0, R(S5));
    R(A1) = 0;
    guest_call(c, 0x80051568, 0x800280e4);
    set_reg(c, V1, 0xfffd0000);
    load_word(c, V0, R(S5) + 0x2cc);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(S5) + 0x2cc, R(V0));
L_800280F8:;
    set_reg(c, A0, R(S5));
L_800280FC:;
    set_reg(c, A1, R(S2));
    load_word(c, A2, R(S5) + 0x2e0);
    load_word(c, T0, R(SP) + 0x2e8);
    set_reg(c, A3, R(SP) + 0x2e0);
    R(A2) = R(A2) + R(T0);
    guest_call(c, 0x80027da4, 0x80028114);
    load_word(c, V1, R(S5) + 0x20);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(S2);
        MEM_W32(R(SP) + 0x2e8, R(V0));
        if (guest_branch(c, taken))
            goto L_80028144;
    }
    load_byte(c, V0, R(S2) + 0x4c);
    guest_nop(c);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V0, R(S5) + R(V0));
    load_half(c, V0, R(V0) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    store_word(c, R(SP) + 0x2f0, R(V0));
L_80028144:;
    {
        const bool taken = R(S6) == 0;
        R(S7) = R(SP) + 0x58;
        if (guest_branch(c, taken))
            goto L_80028160;
    }
    set_reg(c, S6, R(S6) - 0x1);
L_80028150:;
    set_reg(c, V0, R(S6) << 2);
    set_reg(c, V0, R(SP) + R(V0));
    load_word(c, S2, R(V0) + 0x18);
    set_reg(c, S7, R(SP) + 0x58);
L_80028160:;
    set_reg(c, V1, R(SP) + 0x18);
    set_reg(c, V0, R(S6) << 2);
    set_reg(c, S4, R(V0) + R(V1));
L_8002816C:;
    load_word(c, V0, R(S5) + 0x108);
    load_word(c, S3, R(S2) + 0x38);
    if (guest_branch(c, R(S2) == R(V0)))
        goto L_800282D8;
    load_byte(c, V0, R(S2) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V0) << 1;
        if (guest_branch(c, taken))
            goto L_8002819C;
    }
    set_reg(c, V0, R(S5) + R(V0));
    load_signed_half(c, S1, R(V0) + 0x10a);
    guest_branch(c, true);
    goto L_800281A0;
L_8002819C:;
    set_reg(c, S1, 0x81);
L_800281A0:;
    load_word(c, T0, R(SP) + 0x2f0);
    guest_nop(c);
    {
        const bool taken = R(T0) != 0;
        R(V0) = R(S1) & R(T0);
        if (guest_branch(c, taken))
            goto L_800281C4;
    }
    set_reg(c, V0, R(S1) & 0x1f00);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x20;
        if (guest_branch(c, taken))
            goto L_800281CC;
    }
    guest_branch(c, true);
    goto L_800282D8;
L_800281C4:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x20;
        if (guest_branch(c, taken))
            goto L_800282D8;
    }
L_800281CC:;
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(S1) & 0x81;
        if (guest_branch(c, taken))
            goto L_800282D8;
    }
    set_reg(c, V0, 0x81);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(S1) & 0x10;
        if (guest_branch(c, taken))
            goto L_800282D8;
    }
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S3);
        if (guest_branch(c, taken))
            goto L_80028208;
    }
    load_byte(c, V1, R(S2) + 0x4c);
    guest_nop(c);
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, V1, R(S5) + R(V1));
    load_half(c, V0, R(V1) + 0x10a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xff6f);
    store_half(c, R(V1) + 0x10a, R(V0));
L_80028208:;
    set_reg(c, A1, R(S2));
    R(A2) = R(SP) + 0x58;
    guest_call(c, 0x800273f0, 0x80028214);
    load_word(c, V0, R(S5) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) >> 29);
    set_reg(c, S0, R(V0) & 0x1);
    set_reg(c, V0, R(S1) & 0x8000);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80028248;
    }
    load_word(c, V0, R(S5) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80028248;
    set_reg(c, S0, 0x2);
L_80028248:;
    load_word(c, V0, R(S5) + 0x2cc);
    set_reg(c, V1, 0x00010000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x1f00;
        if (guest_branch(c, taken))
            goto L_80028260;
    }
    set_reg(c, S0, 0x4);
L_80028260:;
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S3);
        if (guest_branch(c, taken))
            goto L_8002826C;
    }
    set_reg(c, S0, 0);
L_8002826C:;
    set_reg(c, A1, R(S7));
    load_word(c, A3, R(SP) + 0x2e8);
    set_reg(c, A2, R(FP));
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x8002755c, 0x80028280);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S7));
    load_word(c, A3, R(SP) + 0x2e8);
    set_reg(c, A2, R(FP));
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x80027954, 0x80028298);
    {
        const bool taken = R(S0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_800282A8;
    }
    if (guest_branch(c, R(S0) != R(V0)))
        goto L_800282D8;
L_800282A8:;
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S7));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, A3, R(SP) + 0x2e0);
    R(A2) = R(FP);
    guest_call(c, 0x80027764, 0x800282c0);
    set_reg(c, A0, R(S3));
    set_reg(c, A1, R(S7));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, A3, R(SP) + 0x2e0);
    R(A2) = R(FP);
    guest_call(c, 0x80027b90, 0x800282d8);
L_800282D8:;
    load_word(c, V0, R(S2) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800282F4;
    store_word(c, R(S4), R(V0));
    set_reg(c, S4, R(S4) + 0x4);
    set_reg(c, S6, R(S6) + 0x1);
L_800282F4:;
    load_word(c, S2, R(S2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S2) != 0))
        goto L_8002816C;
    {
        const bool taken = R(S6) != 0;
        R(S6) = R(S6) - 0x1;
        if (guest_branch(c, taken))
            goto L_80028150;
    }
    load_word(c, RA, R(SP) + 0x31c);
    load_word(c, FP, R(SP) + 0x318);
    load_word(c, S7, R(SP) + 0x314);
    load_word(c, S6, R(SP) + 0x310);
    load_word(c, S5, R(SP) + 0x30c);
    load_word(c, S4, R(SP) + 0x308);
    load_word(c, S3, R(SP) + 0x304);
    load_word(c, S2, R(SP) + 0x300);
    load_word(c, S1, R(SP) + 0x2fc);
    load_word(c, S0, R(SP) + 0x2f8);
    set_reg(c, SP, R(SP) + 0x320);
    guest_return(c);
    return true;
}

bool nc_psx2_80028340(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x88);
    store_word(c, R(SP) + 0x6c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x84, R(RA));
    store_word(c, R(SP) + 0x80, R(FP));
    store_word(c, R(SP) + 0x7c, R(S7));
    store_word(c, R(SP) + 0x78, R(S6));
    store_word(c, R(SP) + 0x74, R(S5));
    store_word(c, R(SP) + 0x70, R(S4));
    store_word(c, R(SP) + 0x68, R(S2));
    store_word(c, R(SP) + 0x64, R(S1));
    store_word(c, R(SP) + 0x60, R(S0));
    store_word(c, R(SP) + 0x30, R(A2));
    load_word(c, T1, R(S3) + 0x2e4);
    load_word(c, FP, R(A1) + 0x38);
    guest_nop(c);
    {
        const bool taken = R(FP) == 0;
        MEM_W32(R(SP) + 0x38, R(T1));
        if (guest_branch(c, taken))
            goto L_80028A3C;
    }
    load_word(c, V0, R(S3) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) == 0;
        MEM_W8(R(SP) + 0x48, (u8)0);
        if (guest_branch(c, taken))
            goto L_800283BC;
    }
    load_signed_half(c, V0, R(S3) + 0x362);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_800283BC;
    load_half(c, V0, R(S3) + 0x2ce);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    store_byte(c, R(SP) + 0x48, R(V0));
L_800283BC:;
    load_word(c, V1, R(FP) + 0x18);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_800286F8;
    load_word(c, S2, R(GP) + 0x37c);
    load_byte(c, V0, R(FP) + 0x1);
    load_word(c, S5, R(GP) + 0x29c);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(S4) = 0;
        if (guest_branch(c, taken))
            goto L_800286F0;
    }
    set_reg(c, S7, R(SP) + 0x28);
    set_reg(c, S6, 0x00ff0000);
    set_reg(c, S6, R(S6) | 0xffff);
    set_reg(c, S1, R(V1) + 0x3);
    set_reg(c, S0, R(S2) + 0x7);
L_800283F4:;
    set_reg(c, V0, 0x400);
    if (guest_branch(c, R(S5) == R(V0)))
        goto L_800286D8;
    load_half(c, V1, R(S1) + 0xd);
    load_half(c, V0, R(S1) + 0xf);
    load_half(c, A0, R(S1) + 0xb);
    set_reg(c, A2, R(V1) & 0xff);
    set_reg(c, A3, R(V0) & 0xff);
    set_reg(c, T0, R(A0) & 0xff);
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, A1, R(V0) >> 8);
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(S3));
    load_word(c, V1, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V1) == 0;
        R(A0) = R(A0) >> 8;
        if (guest_branch(c, taken))
            goto L_800286D8;
    }
    set_reg(c, V0, R(A1) << 2);
    set_reg(c, V0, R(V0) + R(S3));
    load_word(c, A1, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(V0) = R(A0) << 2;
        if (guest_branch(c, taken))
            goto L_800286D8;
    }
    set_reg(c, V0, R(V0) + R(S3));
    load_word(c, A0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(V1) + 0x18;
        if (guest_branch(c, taken))
            goto L_800286D8;
    }
    load_word(c, T4, R(V0));
    load_word(c, T5, R(V0) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x8);
    load_word(c, T5, R(V0) + 0xc);
    load_word(c, T6, R(V0) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x14);
    load_word(c, T5, R(V0) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(V0) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(V1) + 0x38);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x8);
    set_reg(c, V1, R(A2) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    R(T4) = gte_read_data(c, 19);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    store_word(c, R(S7), R(T4));
    load_word(c, V0, R(SP) + 0x28);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(A1) + 0x18);
    load_word(c, T4, R(V0));
    load_word(c, T5, R(V0) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x8);
    load_word(c, T5, R(V0) + 0xc);
    load_word(c, T6, R(V0) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x14);
    load_word(c, T5, R(V0) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(V0) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(A1) + 0x38);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x8);
    set_reg(c, V1, R(A3) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x18);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    R(T4) = gte_read_data(c, 19);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    store_word(c, R(S7), R(T4));
    load_word(c, V0, R(SP) + 0x28);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x1c, R(V0));
    set_reg(c, V0, R(A0) + 0x18);
    load_word(c, T4, R(V0));
    load_word(c, T5, R(V0) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x8);
    load_word(c, T5, R(V0) + 0xc);
    load_word(c, T6, R(V0) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x14);
    load_word(c, T5, R(V0) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(V0) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(A0) + 0x38);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x8);
    set_reg(c, V1, R(T0) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x20);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    R(T4) = gte_read_data(c, 19);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    store_word(c, R(S7), R(T4));
    load_word(c, A0, R(SP) + 0x10);
    load_word(c, A1, R(SP) + 0x18);
    load_word(c, V0, R(SP) + 0x28);
    load_word(c, A2, R(SP) + 0x20);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    MEM_W16(R(SP) + 0x24, (u16)R(V0));
    guest_call(c, 0x8007a560, 0x80028628);
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_800286D8;
    load_word(c, V0, R(SP) + 0x10);
    load_signed_half(c, A1, R(SP) + 0x14);
    load_signed_half(c, A0, R(SP) + 0x1c);
    load_signed_half(c, A2, R(SP) + 0x24);
    store_word(c, R(S0) + 0x1, R(V0));
    load_word(c, V0, R(SP) + 0x18);
    set_reg(c, S5, R(S5) + 0x1);
    store_word(c, R(S0) + 0x9, R(V0));
    load_word(c, V0, R(SP) + 0x20);
    load_word(c, T1, R(SP) + 0x38);
    set_reg(c, A0, R(A1) + R(A0));
    store_word(c, R(S0) - 0x3, R(T1));
    store_word(c, R(S0) + 0x11, R(V0));
    load_word(c, V0, R(S1) + 0x1);
    set_reg(c, A0, R(A0) + R(A2));
    store_word(c, R(S0) + 0x5, R(V0));
    load_word(c, V0, R(S1) + 0x5);
    set_reg(c, A0, R(A0) + R(A1));
    store_word(c, R(S0) + 0xd, R(V0));
    load_half(c, V0, R(S1) + 0x9);
    set_reg(c, A0, R(A0) & 0x1ffc);
    store_half(c, R(S0) + 0x15, R(V0));
    load_byte(c, V0, R(S1));
    load_byte(c, T1, R(SP) + 0x48);
    set_reg(c, A1, 0xff000000);
    set_reg(c, V0, R(V0) | R(T1));
    store_byte(c, R(S0), R(V0));
    set_reg(c, S0, R(S0) + 0x20);
    load_word(c, T1, R(SP) + 0x30);
    load_word(c, V1, R(S2));
    set_reg(c, A0, R(A0) + R(T1));
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) & R(A1));
    set_reg(c, V0, R(V0) & R(S6));
    set_reg(c, V1, R(V1) | R(V0));
    store_word(c, R(S2), R(V1));
    set_reg(c, V1, R(S2) & R(S6));
    load_word(c, V0, R(A0));
    set_reg(c, S2, R(S2) + 0x20);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
L_800286D8:;
    set_reg(c, S4, R(S4) + 0x1);
    load_byte(c, V0, R(FP) + 0x1);
    guest_nop(c);
    set_reg(c, V0, (s32)R(S4) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0x18;
        if (guest_branch(c, taken))
            goto L_800283F4;
    }
L_800286F0:;
    store_word(c, R(GP) + 0x37c, R(S2));
    store_word(c, R(GP) + 0x29c, R(S5));
L_800286F8:;
    load_word(c, V1, R(FP) + 0x14);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_80028A3C;
    load_word(c, T1, R(S3) + 0x2b4);
    guest_nop(c);
    {
        const bool taken = R(T1) == 0;
        MEM_W32(R(SP) + 0x40, R(T1));
        if (guest_branch(c, taken))
            goto L_80028A3C;
    }
    load_word(c, S2, R(GP) + 0x354);
    load_byte(c, V0, R(FP));
    load_word(c, S5, R(GP) + 0x3d0);
    {
        const bool taken = (s32)R(V0) <= 0;
        R(S4) = 0;
        if (guest_branch(c, taken))
            goto L_80028A34;
    }
    set_reg(c, S7, R(SP) + 0x28);
    set_reg(c, S6, 0x00ff0000);
    set_reg(c, S6, R(S6) | 0xffff);
    set_reg(c, S1, R(V1) + 0x3);
    set_reg(c, S0, R(S2) + 0x7);
L_80028740:;
    set_reg(c, V0, 0x80);
    if (guest_branch(c, R(S5) == R(V0)))
        goto L_80028A1C;
    load_half(c, V1, R(S1) + 0x1);
    load_half(c, V0, R(S1) + 0x3);
    load_half(c, A0, R(S1) + 0x5);
    set_reg(c, A2, R(V1) & 0xff);
    set_reg(c, A3, R(V0) & 0xff);
    set_reg(c, T0, R(A0) & 0xff);
    set_reg(c, V1, R(V1) >> 8);
    set_reg(c, A1, R(V0) >> 8);
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(S3));
    load_word(c, V1, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(V1) == 0;
        R(A0) = R(A0) >> 8;
        if (guest_branch(c, taken))
            goto L_80028A1C;
    }
    set_reg(c, V0, R(A1) << 2);
    set_reg(c, V0, R(V0) + R(S3));
    load_word(c, A1, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(V0) = R(A0) << 2;
        if (guest_branch(c, taken))
            goto L_80028A1C;
    }
    set_reg(c, V0, R(V0) + R(S3));
    load_word(c, A0, R(V0) + 0x4c);
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(V1) + 0x18;
        if (guest_branch(c, taken))
            goto L_80028A1C;
    }
    load_word(c, T4, R(V0));
    load_word(c, T5, R(V0) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x8);
    load_word(c, T5, R(V0) + 0xc);
    load_word(c, T6, R(V0) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x14);
    load_word(c, T5, R(V0) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(V0) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(V1) + 0x38);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x8);
    set_reg(c, V1, R(A2) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x10);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    R(T4) = gte_read_data(c, 19);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    store_word(c, R(S7), R(T4));
    load_word(c, V0, R(SP) + 0x28);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, R(A1) + 0x18);
    load_word(c, T4, R(V0));
    load_word(c, T5, R(V0) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x8);
    load_word(c, T5, R(V0) + 0xc);
    load_word(c, T6, R(V0) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x14);
    load_word(c, T5, R(V0) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(V0) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(A1) + 0x38);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x8);
    set_reg(c, V1, R(A3) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x18);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    R(T4) = gte_read_data(c, 19);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    store_word(c, R(S7), R(T4));
    load_word(c, V0, R(SP) + 0x28);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x1c, R(V0));
    set_reg(c, V0, R(A0) + 0x18);
    load_word(c, T4, R(V0));
    load_word(c, T5, R(V0) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x8);
    load_word(c, T5, R(V0) + 0xc);
    load_word(c, T6, R(V0) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(V0) + 0x14);
    load_word(c, T5, R(V0) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(V0) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(A0) + 0x38);
    guest_nop(c);
    load_word(c, V0, R(V0) + 0x8);
    set_reg(c, V1, R(T0) << 3);
    set_reg(c, V0, R(V0) + R(V1));
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x20);
    MEM_W32(R(V0), gte_read_data(c, 14));
    NC_POLL(c, NC_INSN_CYCLES);
    R(T4) = gte_read_data(c, 19);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    set_reg(c, T4, (u32)((s32)R(T4) >> 2));
    store_word(c, R(S7), R(T4));
    load_word(c, A0, R(SP) + 0x10);
    load_word(c, A1, R(SP) + 0x18);
    load_word(c, V0, R(SP) + 0x28);
    load_word(c, A2, R(SP) + 0x20);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    MEM_W16(R(SP) + 0x24, (u16)R(V0));
    guest_call(c, 0x8007a560, 0x80028974);
    if (guest_branch(c, (s32)R(V0) <= 0))
        goto L_80028A1C;
    set_reg(c, S5, R(S5) + 0x1);
    load_word(c, V0, R(SP) + 0x10);
    load_signed_half(c, A1, R(SP) + 0x14);
    load_signed_half(c, V1, R(SP) + 0x1c);
    load_signed_half(c, A2, R(SP) + 0x24);
    set_reg(c, V1, R(A1) + R(V1));
    store_word(c, R(S0) + 0x1, R(V0));
    load_word(c, V0, R(SP) + 0x18);
    set_reg(c, V1, R(V1) + R(A2));
    store_word(c, R(S0) + 0x5, R(V0));
    load_word(c, V0, R(SP) + 0x20);
    set_reg(c, V1, R(V1) + R(A1));
    store_word(c, R(S0) + 0x9, R(V0));
    load_half(c, V0, R(S1) + 0x7);
    load_word(c, T1, R(SP) + 0x40);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(T1));
    load_word(c, V0, R(V0));
    set_reg(c, V1, R(V1) & 0x1ffc);
    store_word(c, R(S0) - 0x3, R(V0));
    load_byte(c, V0, R(S1));
    load_byte(c, T1, R(SP) + 0x48);
    set_reg(c, A1, 0xff000000);
    set_reg(c, V0, R(V0) | R(T1));
    store_byte(c, R(S0), R(V0));
    set_reg(c, S0, R(S0) + 0x14);
    load_word(c, T1, R(SP) + 0x30);
    load_word(c, A0, R(S2));
    set_reg(c, V1, R(V1) + R(T1));
    load_word(c, V0, R(V1));
    set_reg(c, A0, R(A0) & R(A1));
    set_reg(c, V0, R(V0) & R(S6));
    set_reg(c, A0, R(A0) | R(V0));
    store_word(c, R(S2), R(A0));
    set_reg(c, A0, R(S2) & R(S6));
    load_word(c, V0, R(V1));
    set_reg(c, S2, R(S2) + 0x14);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) | R(A0));
    store_word(c, R(V1), R(V0));
L_80028A1C:;
    set_reg(c, S4, R(S4) + 0x1);
    load_byte(c, V0, R(FP));
    guest_nop(c);
    set_reg(c, V0, (s32)R(S4) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(S1) + 0xc;
        if (guest_branch(c, taken))
            goto L_80028740;
    }
L_80028A34:;
    store_word(c, R(GP) + 0x354, R(S2));
    store_word(c, R(GP) + 0x3d0, R(S5));
L_80028A3C:;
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

bool nc_psx2_80028A70(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x300);
    store_word(c, R(SP) + 0x2f4, R(S5));
    set_reg(c, S5, R(A0));
    store_word(c, R(SP) + 0x2e8, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x2f0, R(S4));
    set_reg(c, S4, R(A2));
    store_word(c, R(SP) + 0x2f8, R(RA));
    store_word(c, R(SP) + 0x2ec, R(S3));
    store_word(c, R(SP) + 0x2e4, R(S1));
    store_word(c, R(SP) + 0x2e0, R(S0));
    load_word(c, V0, R(S5) + 0x28);
    set_reg(c, S3, 0);
    {
        const bool taken = R(A3) == 0;
        MEM_W32(R(SP) + 0x2dc, R(V0));
        if (guest_branch(c, taken))
            goto L_80028B38;
    }
    set_address(c, S0, 0x800d76a8);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3d0, 0x80028abc);
    set_reg(c, S0, R(S0) - 0x40);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x80028ac8);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x80028ad0);
    set_reg(c, V0, R(S2) + 0x10);
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0180001);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x2d8);
    MEM_W32(R(V0), gte_read_data(c, 19));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, A0, R(SP) + 0x2d8);
    load_word_hi(c, V1, 0x8008f108);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A0) - R(V1);
        if (guest_branch(c, taken))
            goto L_80028B38;
    }
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x2d8, R(V0));
    set_reg(c, V0, R(SP) + 0x2dc);
    gte_write_data(c, 6, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    load_word(c, T0, R(SP) + 0x2d8);
    guest_nop(c);
    gte_write_data(c, 8, R(T0));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0780010);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0), gte_read_data(c, 22));
    NC_POLL(c, NC_INSN_CYCLES);
L_80028B38:;
    {
        const bool taken = R(S3) == 0;
        R(S1) = R(SP) + 0x38;
        if (guest_branch(c, taken))
            goto L_80028B54;
    }
    set_reg(c, S3, R(S3) - 0x1);
L_80028B44:;
    set_reg(c, V0, R(S3) << 2);
    set_reg(c, V0, R(SP) + R(V0));
    load_word(c, S2, R(V0) + 0x18);
    set_reg(c, S1, R(SP) + 0x38);
L_80028B54:;
    load_word(c, S0, R(S2) + 0x38);
    guest_nop(c);
    load_byte(c, V0, R(S0) + 0x5);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80028BF8;
    }
    set_reg(c, A1, R(S2));
    R(A2) = R(S1);
    guest_call(c, 0x80027288, 0x80028b7c);
    load_word(c, V0, R(S5) + 0x30);
    set_reg(c, V1, 0x40200000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S5);
        if (guest_branch(c, taken))
            goto L_80028B98;
    }
    R(A1) = R(S2);
    guest_call(c, 0x80061a9c, 0x80028b98);
L_80028B98:;
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    store_word(c, R(SP) + 0x10, 0);
    load_word(c, A3, R(SP) + 0x2dc);
    R(A2) = R(S4);
    guest_call(c, 0x8002755c, 0x80028bb0);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S4));
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80027764, 0x80028bc8);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    store_word(c, R(SP) + 0x10, 0);
    load_word(c, A3, R(SP) + 0x2dc);
    R(A2) = R(S4);
    guest_call(c, 0x80027954, 0x80028be0);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    set_reg(c, A2, R(S4));
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, 0);
    guest_call(c, 0x80027b90, 0x80028bf8);
L_80028BF8:;
    load_word(c, A0, R(S2) + 0xc);
    guest_nop(c);
    {
        const bool taken = R(A0) == 0;
        R(V0) = R(S3) << 2;
        if (guest_branch(c, taken))
            goto L_80028C18;
    }
    set_reg(c, V1, R(SP) + 0x18);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(V0), R(A0));
    set_reg(c, S3, R(S3) + 0x1);
L_80028C18:;
    load_word(c, S2, R(S2) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(S2) != 0))
        goto L_80028B54;
    {
        const bool taken = R(S3) != 0;
        R(S3) = R(S3) - 0x1;
        if (guest_branch(c, taken))
            goto L_80028B44;
    }
    load_word(c, RA, R(SP) + 0x2f8);
    load_word(c, S5, R(SP) + 0x2f4);
    load_word(c, S4, R(SP) + 0x2f0);
    load_word(c, S3, R(SP) + 0x2ec);
    load_word(c, S2, R(SP) + 0x2e8);
    load_word(c, S1, R(SP) + 0x2e4);
    load_word(c, S0, R(SP) + 0x2e0);
    set_reg(c, SP, R(SP) + 0x300);
    guest_return(c);
    return true;
}

bool nc_psx2_80029498(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, T0, R(A0) + 0x4);
    {
        const bool taken = R(A3) == 0;
        R(V0) = 0x00800000;
        if (guest_branch(c, taken))
            goto L_800294C4;
    }
    load_word(c, V1, R(A2));
    set_reg(c, V0, R(V0) | 0x8080);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x00040000;
        if (guest_branch(c, taken))
            goto L_800294BC;
    }
    R(A3) = 0;
    guest_branch(c, true);
    goto L_800294F0;
L_800294BC:;
    R(V0) = R(V0) | 0x404;
    guest_branch(c, true);
    goto L_800294E8;
L_800294C4:;
    set_reg(c, V0, 0x00200000);
    load_word(c, V1, R(A2));
    set_reg(c, V0, R(V0) | 0x201f);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xfffb0000;
        if (guest_branch(c, taken))
            goto L_800294E4;
    }
    R(A3) = 0x1;
    guest_branch(c, true);
    goto L_800294F0;
L_800294E4:;
    set_reg(c, V0, R(V0) | 0xfbfc);
L_800294E8:;
    set_reg(c, V0, R(V1) + R(V0));
    store_word(c, R(A2), R(V0));
L_800294F0:;
    load_half(c, V1, R(A0) + 0x5a);
    set_reg(c, V0, 0x7);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = (u32)-16384;
        if (guest_branch(c, taken))
            goto L_80029544;
    }
    store_word(c, R(T0) + 0x40, R(V0));
    store_word(c, R(T0) + 0x44, R(V0));
    load_signed_half(c, V0, R(A1) + 0x4);
    guest_nop(c);
    store_word(c, R(T0) + 0x48, R(V0));
    load_word(c, T0, R(T0) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(T0) == 0;
        R(A0) = 0x8000;
        if (guest_branch(c, taken))
            goto L_80029584;
    }
    set_reg(c, V0, guest_hi(0x800d763a));
    load_signed_half(c, V0, 0x800d763a);
    load_signed_half(c, V1, R(A1) + 0x4);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(T0) + 0x40, R(V0));
    guest_branch(c, true);
    goto L_80029584;
L_80029544:;
    load_word(c, T0, R(T0) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(T0) == 0))
        goto L_80029584;
    set_reg(c, V0, 0x5);
    {
        const bool taken = R(V1) == R(V0);
        R(V1) = 0x8000;
        if (guest_branch(c, taken))
            goto L_80029584;
    }
    load_signed_half(c, V0, R(A1) + 0x4);
    guest_nop(c);
    store_word(c, R(T0) + 0x40, R(V0));
    set_reg(c, V0, guest_hi(0x800d763a));
    load_signed_half(c, V0, 0x800d763a);
    load_word(c, A0, R(A0) + 0x4);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(A0) + 0x48, R(V0));
L_80029584:;
    load_half(c, V0, R(A1) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x200);
    store_half(c, R(A1) + 0x4, R(V0));
    R(V0) = R(A3);
    guest_return(c);
    return true;
}

bool nc_psx2_8002959C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x18, R(RA));
    load_word(c, V0, R(S0) + 0x2c);
    set_reg(c, V1, 0x40000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(S1) = R(A1);
        if (guest_branch(c, taken))
            goto L_800296D0;
    }
    load_signed_half(c, V1, R(S0) + 0x18);
    load_signed_half(c, A0, R(S1));
    load_signed_half(c, V0, R(S0) + 0x1c);
    load_signed_half(c, A1, R(S1) + 0x4);
    set_reg(c, A0, R(V1) - R(A0));
    R(A1) = R(V0) + R(A1);
    guest_call(c, 0x80047684, 0x800295e0);
    load_word(c, V1, R(S0) + 0x4);
    guest_nop(c);
    load_word(c, A1, R(V1) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(A1) == 0;
        R(A2) = R(V0) << 4;
        if (guest_branch(c, taken))
            goto L_80029688;
    }
    load_byte(c, V0, R(A1) + 0x4d);
    set_reg(c, V1, 0x8000);
    set_reg(c, V0, R(V0) | 0x1);
    store_byte(c, R(A1) + 0x4d, R(V0));
    load_signed_half(c, V0, R(S1) + 0xa);
    load_signed_half(c, A0, R(S0) + 0x24);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, R(V0) - R(A0));
    store_word(c, R(A1) + 0x40, R(V1));
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x200);
    {
        const bool taken = R(V0) == 0;
        R(A2) = R(A2) + R(V1);
        if (guest_branch(c, taken))
            goto L_80029638;
    }
    store_word(c, R(A1) + 0x44, R(A2));
L_80029638:;
    load_word(c, A1, R(A1) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_800296D0;
L_80029648:;
    load_byte(c, V0, R(A1) + 0x4d);
    store_word(c, R(A1) + 0x40, R(V1));
    set_reg(c, V0, R(V0) | 0x1);
    store_byte(c, R(A1) + 0x4d, R(V0));
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x200);
    if (guest_branch(c, R(V0) == 0))
        goto L_80029670;
    store_word(c, R(A1) + 0x44, R(A2));
L_80029670:;
    load_word(c, A1, R(A1) + 0xc);
    guest_nop(c);
    if (guest_branch(c, R(A1) == 0))
        goto L_800296D0;
    guest_branch(c, true);
    goto L_80029648;
L_80029688:;
    load_byte(c, V0, R(V1) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x1);
    store_byte(c, R(V1) + 0x4d, R(V0));
    set_reg(c, V1, 0x8000);
    load_signed_half(c, V0, R(S1) + 0xa);
    load_word(c, A0, R(S0) + 0x4);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V1, R(V0) + R(V1));
    store_word(c, R(A0) + 0x48, R(V1));
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x200);
    {
        const bool taken = R(V0) == 0;
        R(A2) = R(A2) + R(V1);
        if (guest_branch(c, taken))
            goto L_800296D0;
    }
    load_word(c, V0, R(S0) + 0x4);
    guest_nop(c);
    store_word(c, R(V0) + 0x44, R(A2));
L_800296D0:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_800296E8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, S1, R(A0));
    set_reg(c, V1, R(A3));
    set_reg(c, A3, R(A3) << 16);
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x18, R(S0));
    load_signed_half(c, A0, R(A1));
    set_reg(c, A3, (u32)((s32)R(A3) >> 16));
    {
        const bool taken = R(A3) != R(A0);
        R(V0) = R(A0);
        if (guest_branch(c, taken))
            goto L_8002971C;
    }
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_800297B0;
L_8002971C:;
    set_reg(c, T0, R(V0));
    set_reg(c, A2, R(T0) + R(A2));
    store_half(c, R(A1), R(A2));
    set_reg(c, V0, (s32)R(A0) < (s32)R(A3));
    {
        const bool taken = R(V0) != 0;
        R(A1) = R(A2);
        if (guest_branch(c, taken))
            goto L_80029748;
    }
    set_reg(c, V0, R(A2) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_80029778;
L_80029748:;
    set_reg(c, V0, R(T0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V1, (u32)((s32)R(V1) >> 16));
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_800297B0;
    }
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800297AC;
L_80029778:;
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, 0x80029788);
    set_reg(c, S0, R(V0));
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0);
    R(A2) = 0;
    guest_call(c, 0x8002d580, 0x8002979c);
    R(A0) = R(S0);
    guest_call(c, 0x80073dac, 0x800297a4);
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_800297B0;
L_800297AC:;
    set_reg(c, V0, 0);
L_800297B0:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8002A5F4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    load_word(c, V1, R(A0) + 0x4);
    guest_nop(c);
    {
        const bool taken = R(V1) == 0;
        R(A2) = 0;
        if (guest_branch(c, taken))
            goto L_8002A668;
    }
    R(A3) = R(SP);
    guest_branch(c, true);
    goto L_8002A618;
L_8002A610:;
    set_reg(c, A2, R(A2) - 0x1);
    load_word(c, V1, R(A3));
L_8002A618:;
    set_reg(c, V0, R(A2) << 2);
    set_reg(c, A1, R(V0) + R(SP));
L_8002A620:;
    load_byte(c, V0, R(V1) + 0x4d);
    load_word(c, A0, R(V1) + 0xc);
    store_word(c, R(V1) + 0x48, 0);
    store_word(c, R(V1) + 0x44, 0);
    store_word(c, R(V1) + 0x40, 0);
    set_reg(c, V0, R(V0) & 0xfe);
    {
        const bool taken = R(A0) == 0;
        MEM_W8(R(V1) + 0x4d, (u8)R(V0));
        if (guest_branch(c, taken))
            goto L_8002A650;
    }
    store_word(c, R(A1), R(A0));
    set_reg(c, A1, R(A1) + 0x4);
    set_reg(c, A3, R(A3) + 0x4);
    set_reg(c, A2, R(A2) + 0x1);
L_8002A650:;
    load_word(c, V1, R(V1) + 0x4);
    guest_nop(c);
    if (guest_branch(c, R(V1) != 0))
        goto L_8002A620;
    {
        const bool taken = R(A2) != 0;
        R(A3) = R(A3) - 0x4;
        if (guest_branch(c, taken))
            goto L_8002A610;
    }
L_8002A668:;
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

bool nc_psx2_8002ADA0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, 0x1555);
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x24, R(RA));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x20000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(S4) = 0x18e3;
        if (guest_branch(c, taken))
            goto L_8002ADE4;
    }
    set_reg(c, S0, 0x2aaa);
    set_reg(c, S4, 0x2e38);
L_8002ADE4:;
    R(A0) = R(S0);
    guest_call(c, 0x8003531c, 0x8002adec);
    set_reg(c, A0, R(S0));
    set_reg(c, S1, R(V0) << 16);
    R(S1) = (u32)((s32)R(S1) >> 22);
    guest_call(c, 0x80035338, 0x8002adfc);
    set_reg(c, A0, R(S4));
    set_reg(c, S2, R(V0) << 16);
    R(S2) = (u32)((s32)R(S2) >> 22);
    guest_call(c, 0x8003531c, 0x8002ae0c);
    set_reg(c, A0, R(S4));
    set_reg(c, S0, R(V0) << 16);
    R(S0) = (u32)((s32)R(S0) >> 22);
    guest_call(c, 0x80035338, 0x8002ae1c);
    set_reg(c, S1, 0 - R(S1));
    set_reg(c, V1, 0 - R(S2));
    set_reg(c, S0, 0 - R(S0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 22));
    store_half(c, R(S3) + 0xc8, R(V1));
    set_reg(c, V1, 0 - R(V0));
    store_half(c, R(S3) + 0xd4, R(S1));
    store_half(c, R(S3) + 0xcc, R(S1));
    store_half(c, R(S3) + 0xd0, R(S2));
    store_half(c, R(S3) + 0x104, R(S0));
    store_half(c, R(S3) + 0xfc, R(S0));
    store_half(c, R(S3) + 0xf8, R(V1));
    store_half(c, R(S3) + 0x100, R(V0));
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

bool nc_psx2_8002AE78(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x68);
    store_word(c, R(SP) + 0x60, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x64, R(RA));
    set_address(c, A1, 0x800184d8);
    load_word(c, V0, R(A1));
    load_word(c, V1, R(A1) + 0x4);
    load_word(c, A0, R(A1) + 0x8);
    store_word(c, R(SP) + 0x40, R(V0));
    store_word(c, R(SP) + 0x44, R(V1));
    store_word(c, R(SP) + 0x48, R(A0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x4c, R(V0));
    set_address(c, A1, 0x800184e8);
    load_word(c, V0, R(A1));
    load_word(c, V1, R(A1) + 0x4);
    load_word(c, A0, R(A1) + 0x8);
    store_word(c, R(SP) + 0x50, R(V0));
    store_word(c, R(SP) + 0x54, R(V1));
    store_word(c, R(SP) + 0x58, R(A0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x5c, R(V0));
    set_reg(c, A0, R(SP) + 0x30);
    load_half(c, V0, R(S0) + 0xa);
    set_reg(c, A1, R(SP) + 0x10);
    store_half(c, R(SP) + 0x34, 0);
    store_half(c, R(SP) + 0x30, 0);
    MEM_W16(R(SP) + 0x32, (u16)R(V0));
    guest_call(c, 0x8007a7a0, 0x8002aefc);
    set_reg(c, A0, R(SP) + 0x10);
    R(A1) = R(SP) + 0x40;
    guest_call(c, 0x8007a1f0, 0x8002af08);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, A1, R(SP) + 0x38);
    set_reg(c, A2, R(S0) + 0x118);
    set_reg(c, V0, (u32)-256);
    store_half(c, R(SP) + 0x3c, R(V0));
    store_half(c, R(SP) + 0x38, 0);
    MEM_W16(R(SP) + 0x3a, (u16)0);
    guest_call(c, 0x8007a320, 0x8002af28);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, A1, R(S0) + 0xc8);
    R(A2) = R(S0) + 0xa8;
    guest_call(c, 0x8007a320, 0x8002af38);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, A1, R(S0) + 0xd0);
    R(A2) = R(S0) + 0xb8;
    guest_call(c, 0x8007a320, 0x8002af48);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, A1, R(S0) + 0xf8);
    R(A2) = R(S0) + 0xd8;
    guest_call(c, 0x8007a320, 0x8002af58);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, A1, R(S0) + 0x100);
    R(A2) = R(S0) + 0xe8;
    guest_call(c, 0x8007a320, 0x8002af68);
    load_word(c, RA, R(SP) + 0x64);
    load_word(c, S0, R(SP) + 0x60);
    set_reg(c, SP, R(SP) + 0x68);
    guest_return(c);
    return true;
}

bool nc_psx2_8002B0B0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x3c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x44, R(RA));
    store_word(c, R(SP) + 0x40, R(S4));
    store_word(c, R(SP) + 0x38, R(S2));
    store_word(c, R(SP) + 0x34, R(S1));
    store_word(c, R(SP) + 0x30, R(S0));
    set_address(c, A1, 0x800184d8);
    load_word(c, V0, R(A1));
    load_word(c, V1, R(A1) + 0x4);
    load_word(c, A0, R(A1) + 0x8);
    store_word(c, R(SP) + 0x10, R(V0));
    store_word(c, R(SP) + 0x14, R(V1));
    store_word(c, R(SP) + 0x18, R(A0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x1c, R(V0));
    set_address(c, A1, 0x800184e8);
    load_word(c, V0, R(A1));
    load_word(c, V1, R(A1) + 0x4);
    load_word(c, A0, R(A1) + 0x8);
    store_word(c, R(SP) + 0x20, R(V0));
    store_word(c, R(SP) + 0x24, R(V1));
    store_word(c, R(SP) + 0x28, R(A0));
    load_word(c, V0, R(A1) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x2c, R(V0));
    set_reg(c, S4, R(SP) + 0x10);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x20000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(SP) + 0x20;
        if (guest_branch(c, taken))
            goto L_8002B14C;
    }
    set_reg(c, S4, R(A0));
L_8002B14C:;
    set_reg(c, S2, R(S3) + 0x8);
    set_reg(c, A0, R(S2));
    set_reg(c, S0, R(S3) + 0x38);
    R(A1) = R(S0);
    guest_call(c, 0x8007a7a0, 0x8002b160);
    set_reg(c, A0, R(S0));
    R(A1) = R(S4);
    guest_call(c, 0x8007a1f0, 0x8002b16c);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S3));
    set_reg(c, S1, R(S3) + 0x98);
    R(A2) = R(S1);
    guest_call(c, 0x8007a320, 0x8002b180);
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x8007a370, 0x8002b18c);
    set_reg(c, A0, R(S2));
    set_reg(c, S1, R(S3) + 0x78);
    R(A1) = R(S1);
    guest_call(c, 0x8007a7a0, 0x8002b19c);
    set_reg(c, A0, R(S1));
    R(A1) = R(S4);
    guest_call(c, 0x8007a1f0, 0x8002b1a8);
    R(A0) = R(S0);
    guest_call(c, 0x8007a3a0, 0x8002b1b0);
    R(A0) = R(S0);
    guest_call(c, 0x8007a430, 0x8002b1b8);
    R(A0) = R(S1);
    guest_call(c, 0x8007a3d0, 0x8002b1c0);
    set_reg(c, A0, R(S0));
    set_reg(c, S0, R(S3) + 0x58);
    R(A1) = R(S0);
    guest_call(c, 0x8007a750, 0x8002b1d0);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S4));
    load_word(c, V0, R(S4));
    load_word(c, V1, R(A1) + 0x8);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_word(c, R(A1), R(V0));
    load_word(c, V0, R(A1) + 0x4);
    set_reg(c, V1, (u32)((s32)R(V1) >> 2));
    store_word(c, R(A1) + 0x8, R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    MEM_W32(R(A1) + 0x4, R(V0));
    guest_call(c, 0x8007a1f0, 0x8002b200);
    R(A0) = R(S3);
    guest_call(c, 0x8002ae78, 0x8002b208);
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

bool nc_psx2_8002B22C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x18, R(S0));
    load_word(c, A0, R(S1) + 0x164);
    guest_nop(c);
    load_word(c, V0, R(A0) + 0x20);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_8002B330;
    }
    guest_call(c, 0x800472d8, 0x8002b260);
    set_reg(c, S0, R(V0) << 16);
    set_reg(c, S0, (u32)((s32)R(S0) >> 16));
    R(A0) = R(S0);
    guest_call(c, 0x80035338, 0x8002b270);
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(V0) << 16);
    load_word(c, V1, R(S1) + 0x164);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    load_word(c, A1, R(V1) + 0x27c);
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 12));
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    set_reg(c, A1, R(A1) + R(V1));
    MEM_W32(R(S1) + 0x150, R(A1));
    guest_call(c, 0x8003531c, 0x8002b2a8);
    set_reg(c, A0, 0x12c);
    set_reg(c, A1, 0x8000);
    set_reg(c, A1, R(A1) - R(S0));
    set_reg(c, V0, R(V0) << 16);
    load_word(c, V1, R(S1) + 0x164);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    load_word(c, A2, R(V1) + 0x284);
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, (u32)((s32)R(V1) >> 12));
    load_word(c, V0, R(S1) + 0x150);
    set_reg(c, A2, (u32)((s32)R(A2) >> 8));
    set_reg(c, A2, R(A2) + R(V1));
    set_reg(c, V0, R(V0) << 8);
    store_word(c, R(S1) + 0x158, R(A2));
    load_word(c, V1, R(S1) + 0x158);
    set_reg(c, A2, R(S1));
    store_word(c, R(S1) + 0x150, R(V0));
    set_reg(c, V1, R(V1) << 8);
    MEM_W32(R(S1) + 0x158, R(V1));
    guest_call(c, 0x80047128, 0x8002b304);
    load_word(c, V1, R(S1) + 0x164);
    store_half(c, R(S1) + 0xa, R(V0));
    load_word(c, A0, R(V1) + 0x50);
    R(A1) = R(SP) + 0x10;
    guest_call(c, 0x80034828, 0x8002b318);
    load_half(c, V1, R(SP) + 0x12);
    set_reg(c, V0, 0x1);
    store_half(c, R(S1) + 0x8, 0);
    set_reg(c, V1, 0 - R(V1));
    set_reg(c, V1, R(V1) + 0x28);
    store_half(c, R(S1) + 0x2, R(V1));
L_8002B330:;
    load_word(c, RA, R(SP) + 0x20);
    load_word(c, S1, R(SP) + 0x1c);
    load_word(c, S0, R(SP) + 0x18);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8002B348(CPUState *c) {
    if (c->budget <= 0)
        return false;
    NC_SHADOW_HOST_EFFECT("hook");
    nc_hook_camera_update_begin(c); /* config/hooks.txt, before the instruction */
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, V1, guest_hi(0x800d7c28));
    load_signed_half(c, V1, 0x800d7c28);
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(V1) != R(V0);
        MEM_W32(R(SP) + 0x14, R(RA));
        if (guest_branch(c, taken))
            goto L_8002B384;
    }
    load_word(c, V0, R(S0) + 0x160);
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002B384;
    load_byte(c, A1, R(V0) + 0x398);
    guest_call(c, 0x80047948, 0x8002b384);
L_8002B384:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_8002B3BC;
    }
    set_reg(c, V1, guest_hi(0x800d7c28));
    load_signed_half(c, V1, 0x800d7c28);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_8002B3BC;
    R(A0) = R(S0);
    guest_call(c, 0x8002afb4, 0x8002b3bc);
L_8002B3BC:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8002B3D0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, V0, 0xb00);
    store_word_at(c, 0x800d7c14, R(V0));
    set_reg(c, V0, 0x00790000);
    store_word(c, R(SP) + 0x14, R(RA));
    store_word_at(c, 0x800d7c10, R(V0));
    load_half(c, V1, R(S0) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x4);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x50;
        if (guest_branch(c, taken))
            goto L_8002B43C;
    }
    load_signed_half(c, A0, R(S0) + 0x12);
    load_signed_half(c, A1, R(S0) + 0xa);
    load_word(c, A2, R(S0) + 0x148);
    guest_call(c, 0x8002af7c, 0x8002b420);
    load_signed_half(c, A0, R(S0) + 0x10);
    load_signed_half(c, A1, R(S0) + 0x8);
    load_word(c, A2, R(S0) + 0x148);
    MEM_W16(R(S0) + 0xa, (u16)R(V0));
    guest_call(c, 0x8002af7c, 0x8002b434);
    MEM_W16(R(S0) + 0x8, (u16)R(V0));
    guest_branch(c, true);
    goto L_8002B5E0;
L_8002B43C:;
    if (guest_branch(c, R(V0) == 0))
        goto L_8002B5D8;
    set_address(c, A3, 0x800d77a8);
    set_address(c, A1, 0x800cc044);
    load_word_hi(c, A2, 0x8008ef10);
    load_word(c, A0, R(A3));
    load_word(c, V0, R(A1));
    load_word_hi(c, V1, 0x800cc04c);
    set_reg(c, A0, R(A2) - R(A0));
    set_reg(c, V0, R(V0) + R(A0));
    store_word(c, R(A1), R(V0));
    load_word_hi(c, V0, 0x800cc048);
    set_reg(c, V1, R(V1) + R(A0));
    store_word_at(c, 0x800cc04c, R(V1));
    load_word_hi(c, V1, 0x800cc050);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V1, R(V1) + R(A0));
    store_word_at(c, 0x800cc048, R(V0));
    store_word_at(c, 0x800cc050, R(V1));
    store_word(c, R(A3), R(A2));
    load_word(c, V1, R(S0) + 0x170);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto L_8002B5B8;
    load_half(c, V0, R(S0) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(V1) - 0x1;
        if (guest_branch(c, taken))
            goto L_8002B56C;
    }
    load_word(c, V0, R(S0) + 0x174);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    {
        const bool taken = R(V0) != 0;
        MEM_W32(R(S0) + 0x170, R(V1));
        if (guest_branch(c, taken))
            goto L_8002B5D8;
    }
    load_signed_half(c, V1, R(S0) + 0x16e);
    set_address(c, A0, 0x800d00c0);
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A0));
    R(V1) = nc_lwl(c, R(V0) + 0x3, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(V0), R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A1) = nc_lwl(c, R(V0) + 0x7, R(A1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A1) = nc_lwr(c, R(V0) + 0x4, R(A1));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(S0) + 0x3, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(S0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(S0) + 0x7, R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(S0) + 0x4, R(A1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_signed_half(c, V1, R(S0) + 0x16e);
    set_reg(c, A0, R(A0) + 0x8);
    set_reg(c, V0, R(V1) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(A0));
    R(V1) = nc_lwl(c, R(V0) + 0x3, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(V0), R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwl(c, R(V0) + 0x7, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(A0) = nc_lwr(c, R(V0) + 0x4, R(A0));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, R(S0) + 0xb, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(S0) + 0x8, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swl(c, R(S0) + 0xf, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(S0) + 0xc, R(A0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, V0, R(S0) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x8);
    store_half(c, R(S0) + 0x16c, R(V0));
L_8002B56C:;
    load_half(c, V0, R(S0) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    if (guest_branch(c, R(V0) == 0))
        goto L_8002B5E0;
    R(A0) = R(S0);
    guest_call(c, 0x8002b22c, 0x8002b588);
    if (guest_branch(c, R(V0) != 0))
        goto L_8002B5A0;
    load_half(c, V0, R(S0) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xffaf);
    store_half(c, R(S0) + 0x16c, R(V0));
L_8002B5A0:;
    load_word(c, V0, R(S0) + 0x170);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_8002B5E0;
    }
    MEM_W32(R(S0) + 0x170, R(V0));
    guest_branch(c, true);
    goto L_8002B5E0;
L_8002B5B8:;
    guest_call(c, 0x8006070c, 0x8002b5c0);
    load_half(c, V0, R(S0) + 0x16c);
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x300);
    set_reg(c, V0, R(V0) & 0xff2f);
    MEM_W16(R(S0) + 0x16c, (u16)R(V0));
    guest_branch(c, true);
    goto L_8002B5E0;
L_8002B5D8:;
    R(A0) = R(S0);
    guest_call(c, 0x8002b348, 0x8002b5e0);
L_8002B5E0:;
    R(A0) = R(S0);
    guest_call(c, 0x8002b0b0, 0x8002b5e8);
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8003433C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0xf8);
    set_reg(c, A3, R(A0));
    store_word(c, R(SP) + 0xf0, R(S4));
    set_reg(c, S4, R(A2));
    store_word(c, R(SP) + 0xe4, R(S1));
    set_reg(c, S1, R(SP) + 0x98);
    set_reg(c, V0, 0x1000);
    store_word(c, R(SP) + 0xf4, R(RA));
    store_word(c, R(SP) + 0xec, R(S3));
    store_word(c, R(SP) + 0xe8, R(S2));
    store_word(c, R(SP) + 0xe0, R(S0));
    store_half(c, R(SP) + 0x98, R(V0));
    store_half(c, R(SP) + 0x9a, 0);
    store_half(c, R(SP) + 0x9c, 0);
    store_half(c, R(SP) + 0x9e, 0);
    store_half(c, R(SP) + 0xa0, R(V0));
    store_half(c, R(SP) + 0xa2, 0);
    store_half(c, R(SP) + 0xa4, 0);
    store_half(c, R(SP) + 0xa6, 0);
    store_half(c, R(SP) + 0xa8, R(V0));
    store_word(c, R(SP) + 0xb4, 0);
    store_word(c, R(SP) + 0xb0, 0);
    store_word(c, R(SP) + 0xac, 0);
    load_word(c, T4, R(S1));
    load_word(c, T5, R(S1) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(S1) + 0x8);
    load_word(c, T5, R(S1) + 0xc);
    load_word(c, T6, R(S1) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(S1) + 0x14);
    load_word(c, T5, R(S1) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(S1) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(A1));
    store_word(c, R(SP) + 0x1c, R(A0));
    load_word(c, V0, R(A0));
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(S0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80034410;
    }
    set_reg(c, V1, R(SP) + 0x20);
L_800343F4:;
    load_word(c, A0, R(A0));
    set_reg(c, S0, R(S0) + 0x1);
    store_word(c, R(V1) + 0x4, R(A0));
    load_word(c, V0, R(A0));
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) + 0x8;
        if (guest_branch(c, taken))
            goto L_800343F4;
    }
L_80034410:;
    set_reg(c, A0, R(A3));
    store_half(c, R(A0) + 0x14, 0);
    store_half(c, R(A0) + 0x12, 0);
    {
        const bool taken = R(S0) == 0;
        MEM_W16(R(A0) + 0x10, (u16)0);
        if (guest_branch(c, taken))
            goto L_800345BC;
    }
    set_reg(c, S3, R(SP) + 0x98);
    set_reg(c, S2, R(SP) + 0xb8);
    set_reg(c, S0, R(S0) - 0x1);
L_80034430:;
    set_reg(c, V0, R(S0) << 3);
    set_reg(c, V0, R(SP) + R(V0));
    load_word(c, A0, R(V0) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, R(A0) + 0x10);
    gte_write_data(c, 0, MEM_R32(R(V0)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(V0) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0480012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0xac);
    MEM_W32(R(V0), gte_read_data(c, 25));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x4, gte_read_data(c, 26));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x8, gte_read_data(c, 27));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0xd8);
    R(T4) = gte_read_ctrl(c, 31);
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    store_word(c, R(V0), R(T4));
    R(A1) = R(S2);
    guest_call(c, 0x80025fe4, 0x80034480);
    load_word(c, T4, R(S1));
    load_word(c, T5, R(S1) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(S1) + 0x8);
    load_word(c, T5, R(S1) + 0xc);
    load_word(c, T6, R(S1) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, T4, R(S2));
    load_half(c, T5, R(S2) + 0x6);
    load_half(c, T6, R(S2) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(S3), R(T4));
    store_half(c, R(S3) + 0x6, R(T5));
    store_half(c, R(S3) + 0xc, R(T6));
    set_reg(c, V0, R(SP) + 0xba);
    load_half(c, T4, R(V0));
    load_half(c, T5, R(V0) + 0x6);
    load_half(c, T6, R(V0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x9a);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V0), R(T4));
    store_half(c, R(V0) + 0x6, R(T5));
    store_half(c, R(V0) + 0xc, R(T6));
    set_reg(c, V0, R(SP) + 0xbc);
    load_half(c, T4, R(V0));
    load_half(c, T5, R(V0) + 0x6);
    load_half(c, T6, R(V0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x9c);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V0), R(T4));
    store_half(c, R(V0) + 0x6, R(T5));
    store_half(c, R(V0) + 0xc, R(T6));
    set_reg(c, S1, R(S3));
    load_word(c, T4, R(S1));
    load_word(c, T5, R(S1) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(S1) + 0x8);
    load_word(c, T5, R(S1) + 0xc);
    load_word(c, T6, R(S1) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(S1) + 0x14);
    load_word(c, T5, R(S1) + 0x18);
    gte_write_ctrl(c, 5, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T6, R(S1) + 0x1c);
    gte_write_ctrl(c, 6, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 7, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    {
        const bool taken = R(S0) != 0;
        R(S0) = R(S0) - 0x1;
        if (guest_branch(c, taken))
            goto L_80034430;
    }
    set_reg(c, S0, R(S0) + 0x1);
L_800345BC:;
    load_word(c, V0, R(S1) + 0x14);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_word(c, R(S4), R(V0));
    load_word(c, V0, R(S1) + 0x18);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_word(c, R(S4) + 0x4, R(V0));
    load_word(c, V0, R(S1) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_word(c, R(S4) + 0x8, R(V0));
    load_word(c, RA, R(SP) + 0xf4);
    load_word(c, S4, R(SP) + 0xf0);
    load_word(c, S3, R(SP) + 0xec);
    load_word(c, S2, R(SP) + 0xe8);
    load_word(c, S1, R(SP) + 0xe4);
    load_word(c, S0, R(SP) + 0xe0);
    set_reg(c, SP, R(SP) + 0xf8);
    guest_return(c);
    return true;
}

bool nc_psx2_80034610(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x4c, R(S3));
    set_reg(c, S3, R(A1));
    store_word(c, R(SP) + 0x50, R(RA));
    store_word(c, R(SP) + 0x48, R(S2));
    store_word(c, R(SP) + 0x44, R(S1));
    store_word(c, R(SP) + 0x40, R(S0));
    set_address(c, A2, 0x80018538);
    load_word(c, V0, R(A2));
    load_word(c, V1, R(A2) + 0x4);
    load_word(c, A1, R(A2) + 0x8);
    store_word(c, R(SP) + 0x30, R(V0));
    store_word(c, R(SP) + 0x34, R(V1));
    store_word(c, R(SP) + 0x38, R(A1));
    load_word(c, V0, R(A2) + 0xc);
    guest_nop(c);
    store_word(c, R(SP) + 0x3c, R(V0));
    set_reg(c, A1, R(SP) + 0x30);
    set_address(c, A2, 0x800d7688);
    load_word(c, T4, R(A2));
    load_word(c, T5, R(A2) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(A2) + 0x8);
    load_word(c, T5, R(A2) + 0xc);
    load_word(c, T6, R(A2) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    load_half(c, T4, R(A0));
    load_half(c, T5, R(A0) + 0x6);
    load_half(c, T6, R(A0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, R(SP) + 0x10);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V1), R(T4));
    store_half(c, R(V1) + 0x6, R(T5));
    store_half(c, R(V1) + 0xc, R(T6));
    set_reg(c, V0, R(A0) + 0x2);
    load_half(c, T4, R(V0));
    load_half(c, T5, R(V0) + 0x6);
    load_half(c, T6, R(V0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x12);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V0), R(T4));
    store_half(c, R(V0) + 0x6, R(T5));
    store_half(c, R(V0) + 0xc, R(T6));
    set_reg(c, A0, R(A0) + 0x4);
    load_half(c, T4, R(A0));
    load_half(c, T5, R(A0) + 0x6);
    load_half(c, T6, R(A0) + 0xc);
    gte_write_data(c, 9, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 10, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 11, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x049e012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x14);
    R(T4) = gte_read_data(c, 9);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T5) = gte_read_data(c, 10);
    NC_POLL(c, NC_INSN_CYCLES);
    R(T6) = gte_read_data(c, 11);
    NC_POLL(c, NC_INSN_CYCLES);
    store_half(c, R(V0), R(T4));
    store_half(c, R(V0) + 0x6, R(T5));
    store_half(c, R(V0) + 0xc, R(T6));
    R(A0) = R(V1);
    guest_call(c, 0x8007a1f0, 0x8003475c);
    load_signed_half(c, V0, R(SP) + 0x18);
    guest_nop(c);
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    load_signed_half(c, V0, R(SP) + 0x1a);
    guest_nop(c);
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A3, c->lo);
    set_reg(c, A0, R(V1) + R(A3));
    R(A0) = (u32)((s32)R(A0) >> 12);
    guest_call(c, 0x800475e4, 0x80034788);
    set_reg(c, S0, R(V0));
    {
        const bool taken = R(S0) == 0;
        R(S2) = 0;
        if (guest_branch(c, taken))
            goto L_800347C8;
    }
    load_signed_half(c, A0, R(SP) + 0x1a);
    load_signed_half(c, A1, R(SP) + 0x18);
    guest_call(c, 0x80047684, 0x800347a4);
    set_reg(c, S1, R(V0));
    load_signed_half(c, A0, R(SP) + 0x1c);
    load_signed_half(c, A1, R(SP) + 0x10);
    R(A0) = 0 - R(A0);
    guest_call(c, 0x80047684, 0x800347b8);
    set_reg(c, S2, R(V0));
    load_signed_half(c, A0, R(SP) + 0x16);
    R(A1) = R(S0);
    guest_branch(c, true);
    goto L_800347E4;
L_800347C8:;
    load_signed_half(c, A0, R(SP) + 0x1e);
    load_signed_half(c, A1, R(SP) + 0x20);
    R(A0) = 0 - R(A0);
    guest_call(c, 0x80047684, 0x800347d8);
    set_reg(c, S1, R(V0));
    load_signed_half(c, A0, R(SP) + 0x16);
    set_reg(c, A1, 0);
L_800347E4:;
    R(A0) = 0 - R(A0);
    guest_call(c, 0x80047684, 0x800347ec);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, R(S1) << 4);
    store_half(c, R(S3), R(V0));
    set_reg(c, V0, R(S2) << 4);
    store_half(c, R(S3) + 0x2, R(V0));
    set_reg(c, V0, R(V1) << 4);
    store_half(c, R(S3) + 0x4, R(V0));
    load_word(c, RA, R(SP) + 0x50);
    load_word(c, S3, R(SP) + 0x4c);
    load_word(c, S2, R(SP) + 0x48);
    load_word(c, S1, R(SP) + 0x44);
    load_word(c, S0, R(SP) + 0x40);
    set_reg(c, SP, R(SP) + 0x58);
    guest_return(c);
    return true;
}

bool nc_psx2_80034828(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x2c);
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP), R(V0));
    load_word(c, V0, R(A0) + 0x30);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x2, R(V0));
    load_word(c, V0, R(A0) + 0x34);
    set_address(c, A2, 0x800d7688);
    set_reg(c, V0, (u32)((s32)R(V0) >> 2));
    store_half(c, R(SP) + 0x4, R(V0));
    load_word(c, T4, R(A2));
    load_word(c, T5, R(A2) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(A2) + 0x8);
    load_word(c, T5, R(A2) + 0xc);
    load_word(c, T6, R(A2) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 0, MEM_R32(R(SP)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(SP) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0486012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x8);
    MEM_W32(R(V0), gte_read_data(c, 25));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x4, gte_read_data(c, 26));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x8, gte_read_data(c, 27));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x8);
    set_reg(c, V1, guest_hi(0x800d7630));
    load_half(c, V1, 0x800d7630);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1), R(V0));
    load_word(c, V0, R(SP) + 0xc);
    set_reg(c, V1, guest_hi(0x800d7632));
    load_half(c, V1, 0x800d7632);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x2, R(V0));
    load_word(c, V0, R(SP) + 0x10);
    set_reg(c, V1, guest_hi(0x800d7634));
    load_half(c, V1, 0x800d7634);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x4, R(V0));
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_800348FC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x2c);
    set_reg(c, SP, R(SP) - 0x18);
    store_half(c, R(SP), R(V0));
    load_word(c, V0, R(A0) + 0x30);
    guest_nop(c);
    store_half(c, R(SP) + 0x2, R(V0));
    load_word(c, V0, R(A0) + 0x34);
    set_address(c, A2, 0x800d7688);
    store_half(c, R(SP) + 0x4, R(V0));
    load_word(c, T4, R(A2));
    load_word(c, T5, R(A2) + 0x4);
    gte_write_ctrl(c, 0, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 1, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, T4, R(A2) + 0x8);
    load_word(c, T5, R(A2) + 0xc);
    load_word(c, T6, R(A2) + 0x10);
    gte_write_ctrl(c, 2, R(T4));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 3, R(T5));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_ctrl(c, 4, R(T6));
    NC_POLL(c, NC_INSN_CYCLES);
    gte_write_data(c, 0, MEM_R32(R(SP)));
    NC_POLL(c, NC_LOAD_CYCLES);
    gte_write_data(c, 1, MEM_R32(R(SP) + 0x4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    guest_nop(c);
    gte_command(c, 0x0486012);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, R(SP) + 0x8);
    MEM_W32(R(V0), gte_read_data(c, 25));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x4, gte_read_data(c, 26));
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(V0) + 0x8, gte_read_data(c, 27));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(SP) + 0x8);
    set_reg(c, V1, guest_hi(0x800d7630));
    load_half(c, V1, 0x800d7630);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1), R(V0));
    load_word(c, V0, R(SP) + 0xc);
    set_reg(c, V1, guest_hi(0x800d7632));
    load_half(c, V1, 0x800d7632);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x2, R(V0));
    load_word(c, V0, R(SP) + 0x10);
    set_reg(c, V1, guest_hi(0x800d7634));
    load_half(c, V1, 0x800d7634);
    set_reg(c, V0, (u32)((s32)R(V0) >> 1));
    set_reg(c, V0, R(V0) - R(V1));
    store_half(c, R(A1) + 0x4, R(V0));
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80042D9C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x24, R(RA));
    store_word(c, R(SP) + 0x20, R(S0));
    load_word(c, V1, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x30);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x8000;
        if (guest_branch(c, taken))
            goto L_80042E7C;
    }
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x00040000;
        if (guest_branch(c, taken))
            goto L_80042DE4;
    }
    load_word(c, V0, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80042DE4;
    R(A0) = 0x21;
    guest_call(c, 0x800632e0, 0x80042de4);
L_80042DE4:;
    load_word(c, V1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80042F54;
    }
    load_word(c, V0, R(V1) + 0x4);
    set_reg(c, S0, 0x02000000);
    set_reg(c, V0, R(V0) & R(S0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80042F54;
    }
    set_reg(c, A0, 0);
    R(A1) = 0x1;
    guest_call(c, 0x80070050, 0x80042e20);
    if (guest_branch(c, R(V0) != 0))
        goto L_80042E38;
    guest_call(c, 0x80062cc8, 0x80042e30);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80042F54;
    }
L_80042E38:;
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(A0) + 0x4);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(S0));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80042F54;
    }
    set_reg(c, V0, R(V1) | R(S0));
    store_word(c, R(A0) + 0x4, R(V0));
    set_reg(c, V0, 0x1e);
    store_half_at(c, 0x800d7c30, R(V0));
    set_reg(c, V0, 0x5);
    store_word_at(c, 0x8008f164, R(V0));
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80042F54;
L_80042E7C:;
    set_address(c, A0, 0x800d7c04);
    R(A1) = 0x1;
    guest_call(c, 0x80070050, 0x80042e8c);
    set_reg(c, S0, R(V0));
    set_reg(c, V0, R(S0) & 0x8);
    if (guest_branch(c, R(V0) == 0))
        goto L_80042EFC;
    load_word(c, V0, R(GP) + 0x144);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S0) & 0x1;
        if (guest_branch(c, taken))
            goto L_80042EFC;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80042EFC;
    load_word(c, V1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, A0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x40);
    if (guest_branch(c, R(V0) != 0))
        goto L_80042F18;
    load_word(c, V0, R(V1) + 0x4);
    set_reg(c, V1, 0x03000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x08000000;
        if (guest_branch(c, taken))
            goto L_80042EFC;
    }
    set_reg(c, V0, R(A0) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto L_80042EFC;
    guest_call(c, 0x8006eae8, 0x80042efc);
L_80042EFC:;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S0) & 0x1;
        if (guest_branch(c, taken))
            goto L_80042F24;
    }
L_80042F18:;
    store_word(c, R(GP) + 0x144, R(S0));
    R(V0) = 0x1;
    guest_branch(c, true);
    goto L_80042F54;
L_80042F24:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = (u32)-1;
        if (guest_branch(c, taken))
            goto L_80042F50;
    }
    load_word(c, V0, R(GP) + 0x144);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1);
    {
        const bool taken = R(V0) != 0;
        R(V0) = (u32)-1;
        if (guest_branch(c, taken))
            goto L_80042F54;
    }
    guest_call(c, 0x80055f5c, 0x80042f48);
    R(V0) = (u32)-1;
    guest_branch(c, true);
    goto L_80042F54;
L_80042F50:;
    store_word(c, R(GP) + 0x144, R(S0));
L_80042F54:;
    load_word(c, RA, R(SP) + 0x24);
    load_word(c, S0, R(SP) + 0x20);
    set_reg(c, SP, R(SP) + 0x28);
    guest_return(c);
    return true;
}

bool nc_psx2_8004468C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x18, R(RA));
    R(A2) = 0x200;
    guest_call(c, 0x800445ac, 0x800446ac);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_800446D4;
    }
    store_half_at(c, 0x800cbffa, 0);
    R(A0) = R(S0);
    guest_call(c, 0x80052b10, 0x800446c4);
    set_reg(c, V0, 0x1);
    set_reg(c, V1, (u32)-769);
    set_reg(c, V1, R(S1) & R(V1));
    store_word(c, R(S0) + 0x2f8, R(V1));
L_800446D4:;
    load_word(c, RA, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80044724(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, V0, 0x80000000);
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    load_word(c, V1, R(V1));
    set_reg(c, V0, R(V0) | 0x9800);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) != 0;
        R(S0) = R(A0);
        if (guest_branch(c, taken))
            goto L_800451EC;
    }
    set_reg(c, V0, R(V1) & 0x30);
    if (guest_branch(c, R(V0) == 0))
        goto L_80044770;
    guest_call(c, 0x80062d2c, 0x80044768);
    R(S1) = R(V0) & 0xffff;
    guest_branch(c, true);
    goto L_80044784;
L_80044770:;
    set_address(c, A0, 0x800d7c04);
    R(A1) = 0x1;
    guest_call(c, 0x80070050, 0x80044780);
    NC_SHADOW_HOST_EFFECT("hook");
    nc_hook_player_input(c); /* config/hooks.txt, before the instruction */
    set_reg(c, S1, R(V0));
L_80044784:;
    set_reg(c, V0, R(S1) & 0x1);
    if (guest_branch(c, R(V0) != 0))
        goto L_800451EC;
    if (guest_branch(c, R(S0) == 0))
        goto L_800451E8;
    set_reg(c, V0, guest_hi(0x800d7c26));
    load_signed_half(c, V0, 0x800d7c26);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x100;
        if (guest_branch(c, taken))
            goto L_800451E8;
    }
    load_word(c, V1, R(S0) + 0x2f8);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x50;
        if (guest_branch(c, taken))
            goto L_800448D4;
    }
    store_half_at(c, 0x800cc002, R(V0));
    set_reg(c, V0, R(S1) & 0x80);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x80;
        if (guest_branch(c, taken))
            goto L_80044840;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_800448E0;
    set_reg(c, V1, guest_hi(0x800cbff8));
    load_half(c, V1, 0x800cbff8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4;
        if (guest_branch(c, taken))
            goto L_80044838;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_80044814;
    set_reg(c, V0, guest_hi(0x800cbffa));
    load_half(c, V0, 0x800cbffa);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half_at(c, 0x800cbffa, R(V0));
    guest_branch(c, true);
    goto L_8004481C;
L_80044814:;
    store_half_at(c, 0x800cbffa, 0);
L_8004481C:;
    set_address(c, V1, 0x800cbff8);
    load_half(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x4);
    MEM_W16(R(V1), (u16)R(V0));
    guest_branch(c, true);
    goto L_800448E0;
L_80044838:;
    R(V0) = R(V1) | 0x6;
    guest_branch(c, true);
    goto L_800448BC;
L_80044840:;
    set_reg(c, V0, R(S1) & 0x20);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x20;
        if (guest_branch(c, taken))
            goto L_800448E0;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_800448E0;
    set_reg(c, V1, guest_hi(0x800cbff8));
    load_half(c, V1, 0x800cbff8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(V1) & 0x4;
        if (guest_branch(c, taken))
            goto L_800448B8;
    }
    if (guest_branch(c, R(V0) == 0))
        goto L_80044884;
    store_half_at(c, 0x800cbffa, 0);
    guest_branch(c, true);
    goto L_8004489C;
L_80044884:;
    set_reg(c, V0, guest_hi(0x800cbffa));
    load_half(c, V0, 0x800cbffa);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 0x1);
    store_half_at(c, 0x800cbffa, R(V0));
L_8004489C:;
    set_address(c, V1, 0x800cbff8);
    load_half(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xfffb);
    MEM_W16(R(V1), (u16)R(V0));
    guest_branch(c, true);
    goto L_800448E0;
L_800448B8:;
    set_reg(c, V0, R(V1) | 0x2);
L_800448BC:;
    store_half_at(c, 0x800cbff8, R(V0));
    store_half_at(c, 0x800cbffa, 0);
    guest_branch(c, true);
    goto L_800448E0;
L_800448D4:;
    set_reg(c, V0, 0x3c);
    store_half_at(c, 0x800cc002, R(V0));
L_800448E0:;
    load_word(c, A1, R(S0) + 0x2c8);
    set_reg(c, V0, 0x01780000);
    set_reg(c, V0, R(A1) & R(V0));
    if (guest_branch(c, R(V0) == 0))
        goto L_800448FC;
L_800448F4:;
    R(S1) = 0;
    guest_branch(c, true);
    goto L_800451E8;
L_800448FC:;
    set_reg(c, V0, guest_hi(0x800d779c));
    load_half(c, V0, 0x800d779c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x50);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A1) & 0x100;
        if (guest_branch(c, taken))
            goto L_80044924;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8005426c, 0x8004491c);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044924:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0xf;
        if (guest_branch(c, taken))
            goto L_80044954;
    }
    load_byte(c, A0, R(S0) + 0x38a);
    guest_nop(c);
    set_reg(c, V1, R(A0) & 0xff);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0x20;
        if (guest_branch(c, taken))
            goto L_800451D0;
    }
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A1) & 0x80;
        if (guest_branch(c, taken))
            goto L_80044964;
    }
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044954:;
    R(A0) = R(S0);
    guest_call(c, 0x8003cd4c, 0x8004495c);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044964:;
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x10000000;
        if (guest_branch(c, taken))
            goto L_8004497C;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8003d20c, 0x80044974);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_8004497C:;
    load_word(c, V0, R(S0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800449A0;
    R(A0) = R(S0);
    guest_call(c, 0x8003d06c, 0x80044998);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_800449A0:;
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, V0, R(V1) - 0xd);
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) != 0;
        R(V1) = R(V1) & 0xff;
        if (guest_branch(c, taken))
            goto L_800451D0;
    }
    set_reg(c, V0, 0x18);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0xd;
        if (guest_branch(c, taken))
            goto L_800451D0;
    }
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A1) & 0x8000;
        if (guest_branch(c, taken))
            goto L_800451D0;
    }
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_800449EC;
    }
    R(A1) = R(S1);
    guest_call(c, 0x800530f4, 0x800449e0);
    set_reg(c, V0, R(V0) << 16);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_800451D4;
    }
L_800449EC:;
    load_byte(c, V1, R(S0) + 0x38a);
    set_reg(c, V0, 0x3);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = 0x00020000;
        if (guest_branch(c, taken))
            goto L_80044B18;
    }
    set_reg(c, V0, R(S1) & 0x2000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80044A18;
    R(A0) = R(S0);
    guest_call(c, 0x80039964, 0x80044a10);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044A18:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_800451D4;
    }
    set_reg(c, A1, R(S1));
    R(A2) = 0x1000;
    guest_call(c, 0x800445ac, 0x80044a38);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x40;
        if (guest_branch(c, taken))
            goto L_80044A7C;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_80044EE8;
    }
    load_byte(c, V1, R(S0) + 0x39b);
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(V1) != R(V0);
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044EF4;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004457c, 0x80044a6c);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044EC4;
    }
    guest_branch(c, true);
    goto L_80044ED4;
L_80044A7C:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_80044AA4;
    }
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044AA4;
    }
    R(A1) = 0x2;
    guest_call(c, 0x8004f978, 0x80044a9c);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044AA4:;
    set_reg(c, V0, R(S1) & 0x400);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_80044AD0;
    }
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044AD0;
    }
    R(A1) = 0x3;
    guest_call(c, 0x8004f87c, 0x80044ac8);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044AD0:;
    set_reg(c, V0, R(S1) & 0x800);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_80044AFC;
    }
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    {
        const bool taken = R(V1) == R(V0);
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044AFC;
    }
    R(A1) = 0x4;
    guest_call(c, 0x8004f87c, 0x80044af4);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044AFC:;
    set_reg(c, V0, R(S1) & 0x10);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_800451D0;
    }
    R(A1) = 0x1;
    guest_call(c, 0x8004f87c, 0x80044b10);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044B18:;
    load_word(c, V1, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x9;
        if (guest_branch(c, taken))
            goto L_80044B6C;
    }
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    if (guest_branch(c, R(V1) != R(V0)))
        goto L_800448F4;
    load_byte(c, V0, R(S0) + 0x3a3);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0x8000;
        if (guest_branch(c, taken))
            goto L_800448F4;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x6;
        if (guest_branch(c, taken))
            goto L_80044B58;
    }
    store_byte(c, R(S0) + 0x3a3, R(V0));
L_80044B58:;
    set_reg(c, V0, R(S1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x8;
        if (guest_branch(c, taken))
            goto L_800448F4;
    }
    MEM_W8(R(S0) + 0x3a3, (u8)R(V0));
    guest_branch(c, true);
    goto L_800448F4;
L_80044B6C:;
    load_byte(c, V0, R(S0) + 0x3a3);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044B98;
    }
    set_reg(c, S1, 0);
    load_byte(c, A1, R(S0) + 0x3a3);
    set_reg(c, V0, R(V1) | 0x8000);
    MEM_W32(R(S0) + 0x330, R(V0));
    guest_call(c, 0x8004fa34, 0x80044b90);
    MEM_W8(R(S0) + 0x3a3, (u8)0);
    guest_branch(c, true);
    goto L_800451E8;
L_80044B98:;
    set_reg(c, V0, R(S1) & 0xa0);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x100;
        if (guest_branch(c, taken))
            goto L_80044C2C;
    }
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0x80;
        if (guest_branch(c, taken))
            goto L_80044C30;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x2000;
        if (guest_branch(c, taken))
            goto L_80044BF0;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80044BE8;
    }
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, guest_hi(0x8008f1b0));
    load_byte(c, V1, 0x8008f1b0);
    load_byte(c, V0, R(V0) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_80044BE4;
    }
    MEM_W8(R(S0) + 0x399, (u8)R(V0));
    guest_branch(c, true);
    goto L_80044C30;
L_80044BE4:;
    set_reg(c, V0, 0x1);
L_80044BE8:;
    MEM_W8(R(S0) + 0x399, (u8)R(V0));
    guest_branch(c, true);
    goto L_80044C30;
L_80044BF0:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_80044C24;
    }
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, guest_hi(0x8008f1b0));
    load_byte(c, V1, 0x8008f1b0);
    load_byte(c, V0, R(V0) + 0x20);
    guest_nop(c);
    set_reg(c, V1, R(V1) < R(V0));
    {
        const bool taken = R(V1) == 0;
        R(V0) = 0x8;
        if (guest_branch(c, taken))
            goto L_80044C20;
    }
    MEM_W8(R(S0) + 0x399, (u8)R(V0));
    guest_branch(c, true);
    goto L_80044C30;
L_80044C20:;
    set_reg(c, V0, 0x2);
L_80044C24:;
    MEM_W8(R(S0) + 0x399, (u8)R(V0));
    guest_branch(c, true);
    goto L_80044C30;
L_80044C2C:;
    store_byte(c, R(S0) + 0x399, 0);
L_80044C30:;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0x2000;
        if (guest_branch(c, taken))
            goto L_80044C88;
    }
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x800);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x8000;
        if (guest_branch(c, taken))
            goto L_80044C84;
    }
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044C6C;
    }
    set_reg(c, A1, 0x26);
    R(A2) = 0x1;
    guest_call(c, 0x80043cbc, 0x80044c6c);
L_80044C6C:;
    set_reg(c, V0, R(S1) & 0x4000);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044C84;
    }
    set_reg(c, A1, 0x27);
    R(A2) = 0x1;
    guest_call(c, 0x80043cbc, 0x80044c84);
L_80044C84:;
    set_reg(c, V0, R(S1) & 0x2000);
L_80044C88:;
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0xc00;
        if (guest_branch(c, taken))
            goto L_80044D18;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x10;
        if (guest_branch(c, taken))
            goto L_80044D38;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0x400;
        if (guest_branch(c, taken))
            goto L_80044CF0;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x800;
        if (guest_branch(c, taken))
            goto L_80044CDC;
    }
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044CCC;
    }
    R(A1) = 0x9;
    guest_call(c, 0x8004f87c, 0x80044cc4);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80044CCC:;
    R(A1) = 0x15;
    guest_call(c, 0x8004f87c, 0x80044cd4);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80044CDC:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x16;
    guest_call(c, 0x8004f87c, 0x80044ce8);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80044CF0:;
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044D08;
    }
    R(A1) = 0x3;
    guest_call(c, 0x8004f87c, 0x80044d00);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80044D08:;
    R(A1) = 0x4;
    guest_call(c, 0x8004f87c, 0x80044d10);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80044D18:;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, guest_hi(0x8008f1b4));
    load_byte(c, V1, 0x8008f1b4);
    load_byte(c, V0, R(V0) + 0x1f);
    guest_nop(c);
    set_reg(c, V1, R(V1) < R(V0));
    {
        const bool taken = R(V1) == 0;
        R(V0) = R(S1) & 0x10;
        if (guest_branch(c, taken))
            goto L_80044E40;
    }
L_80044D38:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x6;
        if (guest_branch(c, taken))
            goto L_80044E40;
    }
    store_byte(c, R(S0) + 0x39b, R(V0));
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(S1));
    R(A2) = 0x8000;
    guest_call(c, 0x800445ac, 0x80044d54);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044DC0;
    }
    set_reg(c, A1, R(S1));
    R(A2) = 0x4000;
    guest_call(c, 0x800445ac, 0x80044d68);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044DB0;
    }
    set_address(c, S2, 0x800ce9c8);
    load_word(c, V0, R(S2));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 4);
    if (guest_branch(c, R(V0) != 0))
        goto L_800451E8;
    R(A1) = 0xd;
    guest_call(c, 0x8004f9c4, 0x80044d94);
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) != 0))
        goto L_800451E8;
    MEM_W32(R(S2), 0);
    guest_branch(c, true);
    goto L_800451E8;
L_80044DB0:;
    R(A1) = 0x6;
    guest_call(c, 0x8004fa34, 0x80044db8);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80044DC0:;
    set_reg(c, A1, R(S1));
    R(A2) = 0x4000;
    guest_call(c, 0x800445ac, 0x80044dcc);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044DE4;
    }
    R(A1) = 0x8;
    guest_call(c, 0x8004fa34, 0x80044ddc);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80044DE4:;
    set_reg(c, A1, R(S1));
    R(A2) = 0x1000;
    guest_call(c, 0x800445ac, 0x80044df0);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_800451D4;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_80044E30;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004457c, 0x80044e14);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x11;
        if (guest_branch(c, taken))
            goto L_80044E24;
    }
    MEM_W8(R(S0) + 0x39b, (u8)R(V0));
    guest_branch(c, true);
    goto L_800451E8;
L_80044E24:;
    set_reg(c, V0, 0x12);
    MEM_W8(R(S0) + 0x39b, (u8)R(V0));
    guest_branch(c, true);
    goto L_800451E8;
L_80044E30:;
    store_word_at(c, 0x800ce9c8, R(V0));
    R(V0) = 0x13;
    guest_branch(c, true);
    goto L_80045194;
L_80044E40:;
    set_reg(c, V0, R(S1) & 0x2000);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x40;
        if (guest_branch(c, taken))
            goto L_80045020;
    }
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8004500C;
    }
    set_reg(c, A1, R(S1));
    R(A2) = 0x1000;
    guest_call(c, 0x800445ac, 0x80044e6c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x13;
        if (guest_branch(c, taken))
            goto L_80044F04;
    }
    load_byte(c, V1, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, A0, R(V1) & 0xff);
    {
        const bool taken = R(A0) == R(V0);
        R(V0) = R(V1) - 0x11;
        if (guest_branch(c, taken))
            goto L_800451D0;
    }
    set_reg(c, V0, R(V0) < 0x2u);
    if (guest_branch(c, R(V0) != 0))
        goto L_800451D0;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_80044EE8;
    }
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(A0) != R(V0);
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044EF4;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8004457c, 0x80044ebc);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80044ED4;
    }
L_80044EC4:;
    R(A1) = 0x11;
    guest_call(c, 0x800446ec, 0x80044ecc);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044ED4:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x12;
    guest_call(c, 0x800446ec, 0x80044ee0);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044EE8:;
    store_word_at(c, 0x800ce9c8, R(V0));
    set_reg(c, A0, R(S0));
L_80044EF4:;
    R(A1) = 0x13;
    guest_call(c, 0x800446ec, 0x80044efc);
    R(A0) = R(S0);
    guest_branch(c, true);
    goto L_800451D4;
L_80044F04:;
    load_byte(c, A0, R(S0) + 0x39b);
    guest_nop(c);
    set_reg(c, V1, R(A0) & 0xff);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = R(A0) - 0x11;
        if (guest_branch(c, taken))
            goto L_800451D0;
    }
    set_reg(c, V0, R(V0) < 0x2u);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0x10;
        if (guest_branch(c, taken))
            goto L_800451D0;
    }
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x40;
        if (guest_branch(c, taken))
            goto L_80044FC8;
    }
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, A1, guest_hi(0x8008f1b4));
    load_byte(c, A1, 0x8008f1b4);
    load_byte(c, V1, R(A0) + 0x1f);
    guest_nop(c);
    set_reg(c, V0, R(V1) < R(A1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80044F88;
    }
    set_reg(c, V0, R(A1) < R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x10;
        if (guest_branch(c, taken))
            goto L_80044F94;
    }
    set_reg(c, V1, guest_hi(0x8008f1b0));
    load_byte(c, V1, 0x8008f1b0);
    load_byte(c, V0, R(A0) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x10;
        if (guest_branch(c, taken))
            goto L_80044F94;
    }
    load_byte(c, V0, R(A0) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, R(V1) < R(V0));
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80044F90;
    }
L_80044F88:;
    MEM_W8(R(S0) + 0x39b, (u8)R(V0));
    guest_branch(c, true);
    goto L_800451D0;
L_80044F90:;
    set_reg(c, V0, R(S1) & 0x10);
L_80044F94:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(S1) & 0x40;
        if (guest_branch(c, taken))
            goto L_80044FC8;
    }
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, guest_hi(0x8008f1b4));
    load_byte(c, V1, 0x8008f1b4);
    load_byte(c, V0, R(V0) + 0x1f);
    guest_nop(c);
    set_reg(c, V1, R(V1) < R(V0));
    {
        const bool taken = R(V1) == 0;
        R(V0) = 0x6;
        if (guest_branch(c, taken))
            goto L_80044FC4;
    }
    MEM_W8(R(S0) + 0x39b, (u8)R(V0));
    guest_branch(c, true);
    goto L_800451D0;
L_80044FC4:;
    set_reg(c, V0, R(S1) & 0x40);
L_80044FC8:;
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x2;
        if (guest_branch(c, taken))
            goto L_80044FD8;
    }
    MEM_W8(R(S0) + 0x39b, (u8)R(V0));
    guest_branch(c, true);
    goto L_800451D0;
L_80044FD8:;
    set_reg(c, V0, R(S1) & 0x800);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x4;
        if (guest_branch(c, taken))
            goto L_80044FEC;
    }
    MEM_W8(R(S0) + 0x39b, (u8)R(V0));
    guest_branch(c, true);
    goto L_800451D0;
L_80044FEC:;
    set_reg(c, V0, R(S1) & 0x400);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x3;
        if (guest_branch(c, taken))
            goto L_80045000;
    }
    MEM_W8(R(S0) + 0x39b, (u8)R(V0));
    guest_branch(c, true);
    goto L_800451D0;
L_80045000:;
    set_reg(c, V0, R(S1) & 0xa0);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_800451D4;
    }
L_8004500C:;
    R(A0) = R(S0);
    guest_call(c, 0x8005426c, 0x80045014);
    set_reg(c, V0, R(S1) & 0x2000);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0x40;
        if (guest_branch(c, taken))
            goto L_800450A8;
    }
L_80045020:;
    if (guest_branch(c, R(V0) == 0))
        goto L_800450A8;
    load_word(c, V0, R(S0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (guest_branch(c, R(V0) != 0))
        goto L_80045094;
    load_byte(c, V0, R(S0) + 0x388);
    guest_nop(c);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S1) & 0x8000;
        if (guest_branch(c, taken))
            goto L_80045054;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_8004506C;
L_80045054:;
    load_byte(c, V1, R(S0) + 0x388);
    set_reg(c, V0, 0x1);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(S1) & 0x4000;
        if (guest_branch(c, taken))
            goto L_80045080;
    }
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80045084;
    }
L_8004506C:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x23;
    guest_call(c, 0x8004fa34, 0x80045078);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80045080:;
    set_reg(c, A0, R(S0));
L_80045084:;
    R(A1) = 0x5;
    guest_call(c, 0x8004f978, 0x8004508c);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80045094:;
    set_reg(c, A0, R(S0));
    R(A1) = 0x2;
    guest_call(c, 0x8004f978, 0x800450a0);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_800450A8:;
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x8004468c, 0x800450b4);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_800451E8;
    }
    set_reg(c, A1, R(S1));
    R(A2) = 0x8000;
    guest_call(c, 0x800445ac, 0x800450c8);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8004515C;
    }
    R(A0) = R(S0);
    guest_call(c, 0x800472d8, 0x800450d8);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, V1, R(S0) + 0x2c8);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    set_reg(c, V1, R(V1) & 0x8000);
    {
        const bool taken = R(V1) != 0;
        MEM_W32(R(S0) + 0x2d8, R(V0));
        if (guest_branch(c, taken))
            goto L_8004512C;
    }
    load_word(c, V0, R(S0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8004514C;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8003d380, 0x8004510c);
    if (guest_branch(c, R(V0) != 0))
        goto L_800451E8;
    R(A0) = R(S0);
    guest_call(c, 0x8003d264, 0x8004511c);
    {
        const bool taken = R(V0) != 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_800451E8;
    }
    guest_branch(c, true);
    goto L_8004514C;
L_8004512C:;
    R(A0) = R(S0);
    guest_call(c, 0x8003d380, 0x80045134);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_8004514C;
    }
    R(A0) = R(S0);
    guest_call(c, 0x8003d148, 0x80045144);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_8004514C:;
    R(A1) = 0x5;
    guest_call(c, 0x8004fa34, 0x80045154);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_8004515C:;
    set_reg(c, A1, R(S1));
    R(A2) = 0x4000;
    guest_call(c, 0x800445ac, 0x80045168);
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S0);
        if (guest_branch(c, taken))
            goto L_80045180;
    }
    R(A1) = 0x7;
    guest_call(c, 0x8004fa34, 0x80045178);
    MEM_W32(R(S0) + 0x2f8, R(S1));
    guest_branch(c, true);
    goto L_800451EC;
L_80045180:;
    set_reg(c, A1, R(S1));
    R(A2) = 0x1000;
    guest_call(c, 0x800445ac, 0x8004518c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x13;
        if (guest_branch(c, taken))
            goto L_8004519C;
    }
L_80045194:;
    MEM_W8(R(S0) + 0x39b, (u8)R(V0));
    guest_branch(c, true);
    goto L_800451E8;
L_8004519C:;
    load_byte(c, V1, R(S0) + 0x38a);
    set_reg(c, V0, 0x3);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x9;
        if (guest_branch(c, taken))
            goto L_800451E8;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x22;
        if (guest_branch(c, taken))
            goto L_800451E8;
    }
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0xa;
        if (guest_branch(c, taken))
            goto L_800451E8;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_800451E8;
    store_byte(c, R(S0) + 0x39b, 0);
    MEM_W8(R(S0) + 0x38a, (u8)0);
    guest_branch(c, true);
    goto L_800451E8;
L_800451D0:;
    set_reg(c, A0, R(S0));
L_800451D4:;
    R(A1) = R(S1);
    guest_call(c, 0x800445dc, 0x800451dc);
    set_reg(c, A0, R(S0));
    R(A1) = R(S1);
    guest_call(c, 0x8004460c, 0x800451e8);
L_800451E8:;
    store_word(c, R(S0) + 0x2f8, R(S1));
L_800451EC:;
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80047128(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A2));
    store_word(c, R(SP) + 0x1c, R(RA));
    R(A0) = R(S0);
    guest_call(c, 0x8003531c, 0x80047150);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S0));
    set_reg(c, A3, c->lo);
    R(S0) = (u32)((s32)R(A3) >> 14);
    guest_call(c, 0x80035338, 0x8004716c);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word_hi(c, V0, 0x800d7780);
    guest_nop(c);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, A3, c->lo);
    set_reg(c, A0, (u32)((s32)R(A3) >> 14));
    set_reg(c, V0, R(V0) + R(A0));
    store_half(c, R(S2), R(V0));
    load_word_hi(c, V0, 0x800d7788);
    set_reg(c, A1, R(S0));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(S0) - R(V0));
    MEM_W16(R(S2) + 0x4, (u16)R(V0));
    guest_call(c, 0x80047684, 0x800471b4);
    set_reg(c, V1, 0x1000);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V0, (u32)((s32)R(V1) >> 16));
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_800471E0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_signed_half(c, A2, R(A0));
    set_reg(c, V0, guest_hi(0x800d7630));
    load_signed_half(c, V0, 0x800d7630);
    set_reg(c, V1, guest_hi(0x800d7634));
    load_signed_half(c, V1, 0x800d7634);
    load_signed_half(c, A1, R(A0) + 0x4);
    set_reg(c, A0, R(A2) - R(V0));
    R(A1) = R(A1) - R(V1);
    guest_call(c, 0x80047684, 0x8004720c);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    R(SP) = R(SP) + 0x18;
    guest_return(c);
    return true;
}

bool nc_psx2_80047220(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, V0, 0x800d7780);
    load_word_hi(c, A1, 0x800d7788);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_signed_half(c, V1, R(A0));
    load_signed_half(c, A2, R(A0) + 0x4);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    set_reg(c, A0, R(V0) - R(V1));
    R(A1) = R(A1) + R(A2);
    guest_call(c, 0x80047684, 0x80047254);
    set_reg(c, V0, R(V0) << 16);
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    R(SP) = R(SP) + 0x18;
    guest_return(c);
    return true;
}

bool nc_psx2_80047268(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, V0, 0x800d7780);
    set_reg(c, V1, guest_hi(0x800d7648));
    load_signed_half(c, V1, 0x800d7648);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(V0) - R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word_hi(c, V0, 0x800d7788);
    set_reg(c, V1, guest_hi(0x800d764c));
    load_signed_half(c, V1, 0x800d764c);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V0, R(V0) + R(V1));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_reg(c, V1, c->lo);
    R(A0) = R(A0) + R(V1);
    guest_call(c, 0x8007a050, 0x800472b8);
    store_word_at(c, 0x800d7764, R(V0));
    store_word_at(c, 0x800d7760, R(V0));
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_8004CE18(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    {
        const bool taken = R(A1) == 0;
        MEM_W32(R(SP) + 0x10, R(RA));
        if (guest_branch(c, taken))
            goto L_8004CE68;
    }
    load_word(c, V0, R(A1) + 0x27c);
    load_word(c, V1, R(A0) + 0x27c);
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(A1) + 0x284);
    load_word(c, V1, R(A0) + 0x284);
    set_reg(c, A2, c->lo);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(A2) + R(V1);
    guest_call(c, 0x800475e4, 0x8004ce60);
    guest_branch(c, true);
    goto L_8004CE6C;
L_8004CE68:;
    set_reg(c, V0, 0);
L_8004CE6C:;
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80058868(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, V1, 0x800ce9c4);
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    load_signed_half(c, V0, R(S1) + 0x10);
    load_word(c, A0, R(V1) + 0x27c);
    load_word(c, A1, R(V1) + 0x284);
    set_reg(c, A0, (u32)((s32)R(A0) >> 8));
    set_reg(c, A0, R(A0) + R(V0));
    load_signed_half(c, V0, R(S1) + 0x14);
    set_reg(c, A1, (u32)((s32)R(A1) >> 8));
    R(A1) = R(A1) - R(V0);
    guest_call(c, 0x80047684, 0x800588b0);
    set_reg(c, S0, R(V0) << 4);
    set_reg(c, V0, 0 - R(S0));
    set_reg(c, S0, R(S0) - 0x4000);
    set_reg(c, A0, R(S0));
    MEM_W16(R(S1) + 0x34, (u16)R(V0));
    guest_call(c, 0x8003531c, 0x800588c8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A0, R(S0));
    set_reg(c, A2, c->lo);
    set_reg(c, V0, (u32)((s32)R(A2) >> 14));
    MEM_W16(R(S1) + 0x20, (u16)R(V0));
    guest_call(c, 0x80035338, 0x800588e8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    nc_mult(c, R(V0), R(S2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, c->lo);
    set_reg(c, V0, (u32)((s32)R(A2) >> 14));
    store_half(c, R(S1) + 0x24, R(V0));
    load_word(c, RA, R(SP) + 0x1c);
    load_word(c, S2, R(SP) + 0x18);
    load_word(c, S1, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x20);
    guest_return(c);
    return true;
}

bool nc_psx2_80067130(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x20, R(S4));
    set_reg(c, S4, R(A0));
    set_reg(c, V0, R(S4) & 0xf01);
    store_word(c, R(SP) + 0x30, R(RA));
    store_word(c, R(SP) + 0x2c, R(S7));
    store_word(c, R(SP) + 0x28, R(S6));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    {
        const bool taken = R(V0) == 0;
        MEM_W32(R(SP) + 0x10, R(S0));
        if (guest_branch(c, taken))
            goto L_80067308;
    }
    load_word(c, V0, R(GP) + 0x18c);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S4));
    {
        const bool taken = R(V0) == R(S4);
        R(S3) = 0;
        if (guest_branch(c, taken))
            goto L_80067308;
    }
    set_reg(c, S7, 0x02000000);
    set_address(c, S6, 0x80088596);
    set_reg(c, S5, R(S6) - 0x2);
    set_reg(c, V0, R(S3) << 1);
L_8006718C:;
    set_reg(c, V0, R(V0) + R(S3));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, V0, R(V0) + R(S3));
    set_reg(c, A0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x80088595));
    set_reg(c, AT, R(AT) + R(A0));
    load_byte(c, V1, R(AT) + lo(0x80088595));
    set_reg(c, V0, 0xa);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(V1) << 3;
        if (guest_branch(c, taken))
            goto L_8006725C;
    }
    set_reg(c, AT, guest_hi(0x80088594));
    set_reg(c, AT, R(AT) + R(A0));
    load_byte(c, A1, R(AT) + lo(0x80088594));
    set_reg(c, V1, R(A0) + R(S6));
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V0, R(V0));
    guest_nop(c);
    {
        const bool taken = R(S4) != R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800672EC;
    }
    {
        const bool taken = R(S4) != R(V0);
        R(V1) = R(A1) + 0x1;
        if (guest_branch(c, taken))
            goto L_800672E0;
    }
    set_reg(c, S2, 0);
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, S1, R(S5));
    load_word(c, V0, R(V1) + 0x4);
    set_reg(c, S0, 0);
    set_reg(c, V0, R(V0) | 0x2000);
    store_word(c, R(V1) + 0x4, R(V0));
L_80067200:;
    set_reg(c, AT, guest_hi(0x80088595));
    set_reg(c, AT, R(AT) + R(S0));
    load_byte(c, V0, R(AT) + lo(0x80088595));
    guest_nop(c);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, AT, guest_hi(0x80088178));
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) + lo(0x80088178));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S7));
    {
        const bool taken = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, taken))
            goto L_80067240;
    }
    R(A1) = 0x1;
    guest_call(c, 0x80066ed0, 0x80067240);
L_80067240:;
    set_reg(c, S1, R(S1) + 0x32);
    set_reg(c, S2, R(S2) + 0x1);
    set_reg(c, V0, (s32)R(S2) < 10);
    {
        const bool taken = R(V0) != 0;
        R(S0) = R(S0) + 0x32;
        if (guest_branch(c, taken))
            goto L_80067200;
    }
    R(S3) = R(S3) + 0x1;
    guest_branch(c, true);
    goto L_800672FC;
L_8006725C:;
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, guest_hi(0x80088178));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, V0, R(AT) + lo(0x80088178));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(S7));
    {
        const bool taken = R(V0) == 0;
        R(V1) = R(A0) + R(S6);
        if (guest_branch(c, taken))
            goto L_800672F8;
    }
    set_reg(c, AT, guest_hi(0x80088594));
    set_reg(c, AT, R(AT) + R(A0));
    load_byte(c, A1, R(AT) + lo(0x80088594));
    guest_nop(c);
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_signed_half(c, V0, R(V0));
    guest_nop(c);
    {
        const bool taken = R(S4) != R(V0);
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_800672EC;
    }
    {
        const bool taken = R(S4) != R(V0);
        R(V1) = R(A1) + 0x1;
        if (guest_branch(c, taken))
            goto L_800672E0;
    }
    set_reg(c, A0, R(A0) + R(S5));
    R(A1) = 0x1;
    guest_call(c, 0x80066ed0, 0x800672bc);
    set_reg(c, V0, 0x1f4);
L_800672C0:;
    set_reg(c, AT, guest_hi(0x80088594));
    set_reg(c, AT, R(AT) + R(V0));
    store_byte(c, R(AT) + lo(0x80088594), 0);
    set_reg(c, V0, R(V0) - 0x32);
    if (guest_branch(c, (s32)R(V0) >= 0))
        goto L_800672C0;
    R(S3) = 0xb;
    guest_branch(c, true);
    goto L_800672F8;
L_800672E0:;
    set_reg(c, V0, R(A0) + R(S5));
    MEM_W8(R(V0), (u8)R(V1));
    guest_branch(c, true);
    goto L_800672F8;
L_800672EC:;
    set_reg(c, AT, guest_hi(0x80088594));
    set_reg(c, AT, R(AT) + R(A0));
    store_byte(c, R(AT) + lo(0x80088594), 0);
L_800672F8:;
    set_reg(c, S3, R(S3) + 0x1);
L_800672FC:;
    set_reg(c, V0, (s32)R(S3) < 11);
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(S3) << 1;
        if (guest_branch(c, taken))
            goto L_8006718C;
    }
L_80067308:;
    load_word(c, RA, R(SP) + 0x30);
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

bool nc_psx2_80070050(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    store_word(c, R(SP) + 0x14, R(RA));
    R(S0) = R(A0);
    guest_call(c, 0x8006ff34, 0x80070064);
    load_signed_half(c, V0, R(GP) + 0x238);
    guest_nop(c);
    {
        const bool taken = R(V0) == 0;
        R(V0) = 0x1;
        if (guest_branch(c, taken))
            goto L_80070084;
    }
    load_signed_half(c, V1, R(GP) + 0x23a);
    guest_nop(c);
    {
        const bool taken = R(V1) != R(V0);
        R(V0) = R(V1) << 4;
        if (guest_branch(c, taken))
            goto L_800700FC;
    }
L_80070084:;
    {
        const bool taken = R(S0) == 0;
        R(V1) = 0xc0000000;
        if (guest_branch(c, taken))
            goto L_800700F4;
    }
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0));
    set_reg(c, V1, R(V1) | 0x9840);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, taken))
            goto L_800705D8;
    }
    set_reg(c, V1, 0x03000000);
    load_word(c, V0, R(A0) + 0x4);
    set_reg(c, V1, R(V1) | 0x40);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800700F4;
    guest_call(c, 0x8006eae8, 0x800700c8);
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, A0, 0x10);
    store_word_at(c, 0x8008ef30, R(A0));
    set_address(c, A0, 0x80088480);
    load_word(c, V1, R(V0) + 0x4);
    set_reg(c, A1, 0x10);
    set_reg(c, V1, R(V1) | 0x40);
    MEM_W32(R(V0) + 0x4, R(V1));
    guest_call(c, 0x80063058, 0x800700f4);
L_800700F4:;
    R(V0) = 0;
    guest_branch(c, true);
    goto L_800705D8;
L_800700FC:;
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A1, R(V0) << 1);
    set_address(c, V0, 0x8008f1c0);
    set_reg(c, V0, R(A1) + R(V0));
    set_reg(c, AT, guest_hi(0x8008f1c2));
    set_reg(c, AT, R(AT) + R(A1));
    load_half(c, V1, R(AT) + lo(0x8008f1c2));
    load_byte(c, V0, R(V0) + 0x1);
    set_reg(c, V1, ~(0 | R(V1)));
    set_reg(c, A2, R(V1) & 0xffff);
    set_reg(c, V1, R(V0) >> 4);
    set_reg(c, V0, 0x4);
    {
        const bool taken = R(V1) == R(V0);
        R(V0) = 0x7;
        if (guest_branch(c, taken))
            goto L_80070148;
    }
    if (guest_branch(c, R(V1) == R(V0)))
        goto L_80070160;
    guest_branch(c, true);
    goto L_800705A4;
L_80070148:;
    set_reg(c, V0, 0x80);
    store_byte(c, R(GP) + 0x410, R(V0));
    set_reg(c, V0, 0xff);
    store_byte(c, R(GP) + 0x414, R(V0));
    guest_branch(c, true);
    goto L_800705A4;
L_80070160:;
    set_reg(c, AT, guest_hi(0x8008f1c6));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V0, R(AT) + lo(0x8008f1c6));
    load_word(c, A0, R(GP) + 0x244);
    store_byte(c, R(GP) + 0x410, R(V0));
    set_reg(c, AT, guest_hi(0x8008f1c7));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V0, R(AT) + lo(0x8008f1c7));
    guest_nop(c);
    store_byte(c, R(GP) + 0x414, R(V0));
    set_reg(c, AT, guest_hi(0x8008f1c6));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V0, R(AT) + lo(0x8008f1c6));
    load_byte(c, V1, R(A0) + 0x1a);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_800701E0;
    set_reg(c, AT, guest_hi(0x8008f1c6));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V1, R(AT) + lo(0x8008f1c6));
    load_byte(c, V0, R(A0) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x40100000;
        if (guest_branch(c, taken))
            goto L_800701E0;
    }
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800701E0;
    set_reg(c, A2, R(A2) | 0x2080);
L_800701E0:;
    load_signed_half(c, V1, R(GP) + 0x23a);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c6));
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, V1, R(AT) + lo(0x8008f1c6));
    load_byte(c, V0, R(A0) + 0x1e);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_8007022C;
    }
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8007022C;
    set_reg(c, A2, R(A2) | 0x80);
L_8007022C:;
    load_signed_half(c, V1, R(GP) + 0x23a);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A1, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c6));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V1, R(AT) + lo(0x8008f1c6));
    load_byte(c, V0, R(A0) + 0x1c);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80070298;
    set_reg(c, AT, guest_hi(0x8008f1c6));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V0, R(AT) + lo(0x8008f1c6));
    load_byte(c, V1, R(A0) + 0x20);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x40100000;
        if (guest_branch(c, taken))
            goto L_80070298;
    }
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80070298;
    set_reg(c, A2, R(A2) | 0x2020);
L_80070298:;
    load_signed_half(c, V1, R(GP) + 0x23a);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c6));
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, V0, R(AT) + lo(0x8008f1c6));
    load_byte(c, V1, R(A0) + 0x20);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_800702E4;
    }
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800702E4;
    set_reg(c, A2, R(A2) | 0x20);
L_800702E4:;
    load_signed_half(c, V1, R(GP) + 0x23a);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A1, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c7));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V0, R(AT) + lo(0x8008f1c7));
    load_byte(c, V1, R(A0) + 0x1b);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80070350;
    set_reg(c, AT, guest_hi(0x8008f1c7));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V1, R(AT) + lo(0x8008f1c7));
    load_byte(c, V0, R(A0) + 0x1f);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x40100000;
        if (guest_branch(c, taken))
            goto L_80070350;
    }
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80070350;
    set_reg(c, A2, R(A2) | 0x2010);
L_80070350:;
    load_signed_half(c, V1, R(GP) + 0x23a);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c7));
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, V1, R(AT) + lo(0x8008f1c7));
    load_byte(c, V0, R(A0) + 0x1f);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_8007039C;
    }
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_8007039C;
    set_reg(c, A2, R(A2) | 0x10);
L_8007039C:;
    load_signed_half(c, V1, R(GP) + 0x23a);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, A1, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c7));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V1, R(AT) + lo(0x8008f1c7));
    load_byte(c, V0, R(A0) + 0x1d);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    if (guest_branch(c, R(V0) == 0))
        goto L_80070408;
    set_reg(c, AT, guest_hi(0x8008f1c7));
    set_reg(c, AT, R(AT) + R(A1));
    load_byte(c, V0, R(AT) + lo(0x8008f1c7));
    load_byte(c, V1, R(A0) + 0x21);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x40100000;
        if (guest_branch(c, taken))
            goto L_80070408;
    }
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80070408;
    set_reg(c, A2, R(A2) | 0x2040);
L_80070408:;
    load_signed_half(c, V1, R(GP) + 0x23a);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V1) << 4);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c7));
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, V0, R(AT) + lo(0x8008f1c7));
    load_byte(c, V1, R(A0) + 0x21);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80070454;
    }
    load_word(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80070454;
    set_reg(c, A2, R(A2) | 0x40);
L_80070454:;
    load_signed_half(c, V0, R(GP) + 0x23a);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 4);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c4));
    set_reg(c, AT, R(AT) + R(V1));
    load_byte(c, V0, R(AT) + lo(0x8008f1c4));
    guest_nop(c);
    set_reg(c, V0, R(V0) < 0x10u);
    {
        const bool taken = R(V0) == 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_800704AC;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) & 0xa0;
        if (guest_branch(c, taken))
            goto L_800704AC;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_800704AC;
    set_reg(c, A2, R(A2) | 0x180);
L_800704AC:;
    load_signed_half(c, V0, R(GP) + 0x23a);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 4);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c4));
    set_reg(c, AT, R(AT) + R(V1));
    load_byte(c, V0, R(AT) + lo(0x8008f1c4));
    guest_nop(c);
    set_reg(c, V0, R(V0) < 0xf1u);
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_80070504;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool taken = R(V0) != 0;
        R(V0) = R(A2) & 0xa0;
        if (guest_branch(c, taken))
            goto L_80070504;
    }
    if (guest_branch(c, R(V0) != 0))
        goto L_80070504;
    set_reg(c, A2, R(A2) | 0x120);
L_80070504:;
    load_signed_half(c, V0, R(GP) + 0x23a);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 4);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c2));
    set_reg(c, AT, R(AT) + R(V1));
    load_half(c, V0, R(AT) + lo(0x8008f1c2));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x40100000;
        if (guest_branch(c, taken))
            goto L_80070554;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_80070554;
    set_reg(c, A2, 0x2000);
L_80070554:;
    load_signed_half(c, V0, R(GP) + 0x23a);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 4);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 1);
    set_reg(c, AT, guest_hi(0x8008f1c2));
    set_reg(c, AT, R(AT) + R(V1));
    load_half(c, V0, R(AT) + lo(0x8008f1c2));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4);
    {
        const bool taken = R(V0) != 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, taken))
            goto L_800705A4;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (guest_branch(c, R(V0) != 0))
        goto L_800705A4;
    set_reg(c, A2, R(A2) | 0x200);
L_800705A4:;
    load_half(c, V0, R(GP) + 0x238);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x2);
    {
        const bool taken = R(V0) == 0;
        R(V0) = R(A2);
        if (guest_branch(c, taken))
            goto L_800705D8;
    }
    set_address(c, V0, 0x8008f1e4);
    load_half(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, ~(0 | R(V0)));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, A2, R(A2) | R(V0));
    set_reg(c, V0, R(A2));
L_800705D8:;
    load_word(c, RA, R(SP) + 0x14);
    load_word(c, S0, R(SP) + 0x10);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

/* B0 service 0x14 (pad library stub): t2 = 0xb0, jr t2, t1 = 0x14. */
bool nc_psx2_80073D7C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, T2, 0xb0);
    R(T1) = 0x14;
    guest_branch(c, true);
    nc_jump(c, R(T2));
    return true;
}

/* B0 service 0x5b (pad library stub): t2 = 0xb0, jr t2, t1 = 0x5b. */
bool nc_psx2_80073E3C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, T2, 0xb0);
    R(T1) = 0x5b;
    guest_branch(c, true);
    nc_jump(c, R(T2));
    return true;
}

/* B0 service 0x12 (pad library stub): t2 = 0xb0, jr t2, t1 = 0x12. */
bool nc_psx2_80073F44(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, T2, 0xb0);
    R(T1) = 0x12;
    guest_branch(c, true);
    nc_jump(c, R(T2));
    return true;
}

/* B0 service 0x13 (pad library stub): t2 = 0xb0, jr t2, t1 = 0x13. */
bool nc_psx2_80073F54(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, T2, 0xb0);
    R(T1) = 0x13;
    guest_branch(c, true);
    nc_jump(c, R(T2));
    return true;
}

/* longjmp: restore ra, gp, sp, fp and s0-s7 from the buffer a0 and resume at the saved ra
 * with v0 = a1, as the `at` splice for the recompiled builds does. */
bool nc_psx2_80074964(CPUState *c) {
    if (c->budget <= 0)
        return false;
    nc_psx2_longjmp(c);
    return true;
}
