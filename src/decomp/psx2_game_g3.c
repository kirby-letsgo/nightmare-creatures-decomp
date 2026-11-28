#include "decomp/guest_ops.h"
#include "decomp/psx2_game.h"

/* PSX2.EXE game routines from 0x800632E4 to the end of the module, written instruction for
 * instruction like src/decomp/psx2_game.c: every register a routine writes is left as the
 * original leaves it and every instruction is charged where the interpreter charges it. */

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

enum {
    STRCPY = 0x80072abc,
    STRLEN = 0x80072b00,
    SPRINTF = 0x80073454,
    OPEN = 0x80073dbc,
    CLOSE = 0x80073dec,
    FORMAT = 0x80073dfc,
    ERASE = 0x80073e2c,
    CD_PLAY = 0x80080e14,
    SPU_INIT_MALLOC = 0x8007c86c,
    SPU_MALLOC = 0x8007c8c0,
    SPU_SET_KEY = 0x8007ce88,
    SPU_READ = 0x8007d120,
    SPU_SET_TRANSFER_START = 0x8007d180,
    SPU_SET_TRANSFER_MODE = 0x8007d1d4,
    SPU_IS_TRANSFER_COMPLETED = 0x8007d208,
    SPU_SET_COMMON_ATTR = 0x8007d2b0,
    SPU_SET_VOICE_ATTR = 0x8007d644,
};

/* The signed low half that pairs with guest_hi(address). */
static u32 lo(u32 address) {
    return (u32)(s32)(s16)address;
}

static u32 sra(u32 value, unsigned shift) {
    return (u32)((s32)value >> shift);
}

/* lwl/lwr and swl/swr, each one instruction. */
static void load_left(CPUState *c, unsigned reg, u32 address) {
    R(reg) = nc_lwl(c, address, R(reg));
    NC_POLL(c, NC_LOAD_CYCLES);
}
static void load_right(CPUState *c, unsigned reg, u32 address) {
    R(reg) = nc_lwr(c, address, R(reg));
    NC_POLL(c, NC_LOAD_CYCLES);
}
static void store_left(CPUState *c, u32 address, u32 value) {
    nc_swl(c, address, value);
    NC_POLL(c, NC_INSN_CYCLES);
}
static void store_right(CPUState *c, u32 address, u32 value) {
    nc_swr(c, address, value);
    NC_POLL(c, NC_INSN_CYCLES);
}

/* --- memory card files ------------------------------------------------------------------- */

/* format(sprintf("bu%02x:", a0)) */
bool nc_psx2_80070BEC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x20, R(RA));
    set_reg(c, A2, R(A0));
    set_address(c, A1, 0x8008efdc);
    R(A0) = R(SP) + 0x10;
    guest_call(c, SPRINTF, 0x80070c08);
    R(A0) = R(SP) + 0x10;
    guest_call(c, FORMAT, 0x80070c10);
    load_word(c, RA, R(SP) + 0x20);
    set_reg(c, V0, R(V0) & 0xff);
    R(SP) += 0x28;
    guest_return(c);
    return true;
}

/* erase(sprintf("bu%02x:%s", a0, a1)) */
bool nc_psx2_80070C78(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x98);
    store_word(c, R(SP) + 0x90, R(RA));
    set_reg(c, A2, R(A0));
    set_reg(c, A3, R(A1));
    set_address(c, A1, 0x80019490);
    R(A0) = R(SP) + 0x10;
    guest_call(c, SPRINTF, 0x80070c98);
    R(A0) = R(SP) + 0x10;
    guest_call(c, ERASE, 0x80070ca0);
    load_word(c, RA, R(SP) + 0x90);
    set_reg(c, V0, R(V0) & 0xff);
    R(SP) += 0x98;
    guest_return(c);
    return true;
}

/* Create the file a1 on port a0 with enough 8 KB blocks for a2 bytes, unless it exists. */
bool nc_psx2_80070D7C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0xa8);
    store_word(c, R(SP) + 0x98, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x9c, R(S3));
    set_reg(c, S3, R(A1));
    store_word(c, R(SP) + 0x90, R(S0));
    set_reg(c, S0, R(A2));
    store_word(c, R(SP) + 0xa0, R(RA));
    MEM_W32(R(SP) + 0x94, R(S1));
    guest_call(c, 0x80070c20, 0x80070da4);
    set_reg(c, V0, R(V0) & 0xff);
    if (guest_branch(c, R(V0) != 0)) {
        set_reg(c, V0, 0);
    } else {
        const bool positive = (s32)R(S0) >= 0;
        R(V0) = R(S0);
        if (!guest_branch(c, positive))
            set_reg(c, V0, R(S0) + 0x1fff);
        set_reg(c, V1, sra(R(V0), 13));
        set_reg(c, V0, R(S0) & 0x1fff);
        const bool whole = R(V0) == 0;
        R(S1) = R(V1);
        if (!guest_branch(c, whole))
            set_reg(c, S1, R(V1) + 1);
        set_reg(c, A0, R(SP) + 0x10);
        set_address(c, A1, 0x80019490);
        set_reg(c, A2, R(S2));
        R(A3) = R(S3);
        guest_call(c, SPRINTF, 0x80070de8);
        set_reg(c, A0, R(SP) + 0x10);
        set_reg(c, A1, R(S1) & 0xff);
        set_reg(c, A1, R(A1) << 16);
        R(A1) |= 0x200;
        guest_call(c, OPEN, 0x80070dfc);
        set_reg(c, A0, R(V0));
        set_reg(c, V0, UINT32_MAX);
        const bool failed = R(A0) == R(V0);
        R(V0) = 0;
        if (!guest_branch(c, failed)) {
            guest_call(c, CLOSE, 0x80070e14);
            R(V0) = 1;
            guest_branch(c, true); /* j and its delay slot */
        }
    }
    guest_leave(c, 0xa8, 0xa0, 16, 19, 0x90);
    return true;
}

/* --- sound -------------------------------------------------------------------------------- */

bool nc_psx2_8006BFE8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A1));
    set_reg(c, A1, 1);
    set_reg(c, A0, R(S0));
    store_word(c, R(SP) + 0x18, R(RA));
    R(A1) <<= R(A2) & 31;
    guest_call(c, SPU_SET_KEY, 0x8006c010);
    store_half(c, R(S1) + 0xc, R(S0));
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* The master volume: a0 and a1 scaled by 128, minus one. */
bool nc_psx2_8006A89C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    set_reg(c, V0, 0x2c0);
    set_reg(c, A0, R(A0) << 7);
    set_reg(c, A0, R(A0) - 1);
    set_reg(c, A1, R(A1) << 7);
    set_reg(c, A1, R(A1) - 1);
    store_word(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, 1);
    store_half(c, R(SP) + 0x20, R(A0));
    set_reg(c, A0, R(SP) + 0x10);
    store_word(c, R(SP) + 0x38, R(RA));
    store_half(c, R(SP) + 0x22, R(A1));
    MEM_W32(R(SP) + 0x28, R(V0));
    guest_call(c, SPU_SET_COMMON_ATTR, 0x8006a8d4);
    guest_leave_ra(c, 0x40, 0x38);
    return true;
}

bool nc_psx2_8006BDFC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_address(c, A1, 0x800d7cf0);
    store_word(c, R(SP) + 0x10, R(RA));
    R(A0) = 0x5a;
    guest_call(c, SPU_INIT_MALLOC, 0x8006be14);
    set_address(c, A0, 0x8009e170);
    set_reg(c, V0, 3);
    store_word(c, R(A0), R(V0));
    set_reg(c, V0, 0x3fff);
    store_half_at(c, 0x8009e174, R(V0));
    store_half_at(c, 0x8009e176, R(V0));
    guest_call(c, SPU_SET_COMMON_ATTR, 0x8006be40);
    R(A0) = 0;
    guest_call(c, SPU_SET_TRANSFER_MODE, 0x8006be48);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Allocate sound RAM for the bank at a0 and upload it; 1 on success. */
bool nc_psx2_8006BEF8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x50, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x54, R(RA));
    load_word(c, V0, R(S0) + 4);
    guest_nop(c);
    bool loaded = false;
    if (!guest_branch(c, R(V0) == 0)) {
        load_word(c, A0, R(V0) + 0xc);
        guest_call(c, SPU_MALLOC, 0x8006bf24);
        const bool failed = (s32)R(V0) <= 0;
        R(A0) = R(V0);
        if (!guest_branch(c, failed)) {
            MEM_W32(R(S0), R(A0));
            guest_call(c, SPU_SET_TRANSFER_START, 0x8006bf34);
            load_word(c, A0, R(S0) + 4);
            guest_nop(c);
            load_word(c, A1, R(A0) + 0xc);
            R(A0) += 0x30;
            guest_call(c, SPU_READ, 0x8006bf48);
            R(A0) = 1;
            guest_call(c, SPU_IS_TRANSFER_COMPLETED, 0x8006bf50);
            R(V0) = 1;
            guest_branch(c, true); /* j and its delay slot */
            loaded = true;
        }
    }
    if (!loaded)
        set_reg(c, V0, 0);
    guest_leave(c, 0x58, 0x54, 16, 16, 0x50);
    return true;
}

/* Set the voice a1 to the sample of the bank entry at a0. */
bool nc_psx2_8006BF70(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x58);
    set_reg(c, V0, 0xff90);
    set_reg(c, V1, 1);
    set_reg(c, A1, R(V1) << (R(A1) & 31));
    store_word(c, R(SP) + 0x50, R(RA));
    store_word(c, R(SP) + 0x14, R(V0));
    store_word(c, R(SP) + 0x10, R(A1));
    load_half(c, V0, R(A0) + 0xa);
    guest_nop(c);
    store_half(c, R(SP) + 0x24, R(V0));
    load_word(c, V0, R(A0));
    guest_nop(c);
    load_word(c, A0, R(V0));
    set_reg(c, V0, 3);
    store_word(c, R(SP) + 0x3c, R(V0));
    set_reg(c, V0, 0xf);
    store_word(c, R(SP) + 0x34, R(V1));
    store_word(c, R(SP) + 0x38, R(V1));
    for (u32 offset = 0x40; offset <= 0x46; offset += 2)
        store_half(c, R(SP) + offset, 0);
    store_half(c, R(SP) + 0x48, R(V0));
    store_word(c, R(SP) + 0x2c, R(A0));
    R(A0) = R(SP) + 0x10;
    guest_call(c, SPU_SET_VOICE_ATTR, 0x8006bfd8);
    guest_leave_ra(c, 0x58, 0x50);
    return true;
}

/* --- ordering tables ---------------------------------------------------------------------- */

/* Insert the packet a0 at the end of the chain that starts at ordering-table slot a1 (of the
 * table at gp+0x36c) and link the new end to it. */
bool nc_psx2_8006E988(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V1, 0x00ff0000);
    set_reg(c, V1, 0x00ffffff);
    set_reg(c, A1, R(A1) << 2);
    set_reg(c, A1, R(A1) + 0x70);
    load_word(c, V0, R(GP) + 0x36c);
    set_reg(c, A0, R(A0) + R(A1));
    set_reg(c, A3, R(V0) + R(A1));
    load_word(c, A2, R(A3));
    set_reg(c, V0, 0x80000000);
    set_reg(c, V1, R(A2) & R(V1));
    set_reg(c, V1, R(V1) | R(V0));
    load_byte(c, V0, R(V1) + 3);
    guest_nop(c);
    const bool empty = R(V0) == 0;
    R(A1) = R(A0) - 4;
    if (!guest_branch(c, empty)) {
        set_reg(c, V1, 0x00ff0000);
        set_reg(c, V1, 0x00ffffff);
        set_reg(c, A0, 0x80000000);
        set_reg(c, V0, R(A2) & R(V1));
        bool again;
        do {
            set_reg(c, A3, R(V0) | R(A0));
            load_word(c, A2, R(A3));
            guest_nop(c);
            set_reg(c, V0, R(A2) & R(V1));
            set_reg(c, V0, R(V0) | R(A0));
            load_byte(c, V0, R(V0) + 3);
            guest_nop(c);
            again = R(V0) != 0;
            R(V0) = R(A2) & R(V1);
        } while (guest_branch(c, again));
    }
    set_reg(c, V0, 0x00ff0000);
    set_reg(c, V0, 0x00ffffff);
    set_reg(c, A0, 0xff000000);
    load_word(c, V1, R(A3));
    set_reg(c, V0, R(A1) & R(V0));
    set_reg(c, V1, R(V1) & R(A0));
    set_reg(c, V1, R(V1) | R(V0));
    MEM_W32(R(A3), R(V1));
    guest_return(c);
    return true;
}

/* Copy four vertices' screen positions, colors and texture words into a gouraud-textured
 * quad at a0, link it into the ordering table at 0x14(a1) and advance a0. */
bool nc_psx2_8007B890(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_half(c, T4, R(A1) + 0xc);
    load_half(c, T5, R(T0) + 8);
    set_reg(c, T4, R(T4) << 16);
    set_reg(c, T5, R(T5) + R(T4));
    load_half(c, T4, R(A1) + 0xe);
    load_half(c, T6, R(T1) + 8);
    set_reg(c, T4, R(T4) << 16);
    set_reg(c, T6, R(T6) + R(T4));
    load_half(c, T7, R(T2) + 8);
    load_half(c, T8, R(T3) + 8);
    load_signed_byte(c, T4, R(A1) + 0x13);
    store_word(c, R(A0) + 0xc, R(T5));
    store_word(c, R(A0) + 0x18, R(T6));
    store_word(c, R(A0) + 0x24, R(T7));
    store_word(c, R(A0) + 0x30, R(T8));
    store_byte(c, R(T0) + 0xf, R(T4));
    load_word(c, T4, R(T0) + 0x10);
    load_word(c, T5, R(T1) + 0x10);
    load_word(c, T6, R(T2) + 0x10);
    load_word(c, T7, R(T3) + 0x10);
    store_word(c, R(A0) + 8, R(T4));
    store_word(c, R(A0) + 0x14, R(T5));
    store_word(c, R(A0) + 0x20, R(T6));
    store_word(c, R(A0) + 0x2c, R(T7));
    load_word(c, T4, R(A1) + 0x14);
    set_reg(c, T9, R(A0) << 8);
    set_reg(c, T9, R(T9) >> 8);
    load_word(c, T8, R(T4));
    store_word(c, R(T4), R(T9));
    set_reg(c, T6, 0x0c000000);
    set_reg(c, T8, R(T8) | R(T6));
    load_word(c, T4, R(T0) + 0xc);
    load_word(c, T5, R(T1) + 0xc);
    load_word(c, T6, R(T2) + 0xc);
    load_word(c, T7, R(T3) + 0xc);
    store_word(c, R(A0) + 4, R(T4));
    store_word(c, R(A0) + 0x10, R(T5));
    store_word(c, R(A0) + 0x1c, R(T6));
    store_word(c, R(A0) + 0x28, R(T7));
    store_word(c, R(A0), R(T8));
    set_reg(c, A0, R(A0) + 0x34);
    guest_return(c);
    return true;
}

/* --- small tables -------------------------------------------------------------------------- */

/* Through a jump table on a0 (0-7): store 0x7b + a0 at a1[(u8)a2]. */
bool nc_psx2_80063388(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A0, R(A0) & 0xff);
    set_reg(c, V0, R(A0) < 8);
    const bool outside = R(V0) == 0;
    R(V0) = R(A0) << 2;
    if (!guest_branch(c, outside)) {
        set_reg(c, AT, guest_hi(0x800192a8));
        set_reg(c, AT, R(AT) + R(V0));
        load_word(c, V0, R(AT) + lo(0x800192a8));
        guest_nop(c);
        const u32 target = R(V0);
        guest_branch(c, true); /* jr v0 and its delay slot */
        const u32 k = (target - 0x800633b0) / 0x10;
        set_reg(c, V0, R(A2) & 0xff);
        set_reg(c, V0, R(A1) + R(V0));
        R(V1) = 0x7b + k;
        if (k < 7)
            guest_branch(c, true); /* j and its delay slot */
        else
            guest_nop(c);
        store_byte(c, R(V0), R(V1));
    }
    guest_return(c);
    return true;
}

/* Queue the event (a0, a1, a2, a3) stamped with the frame counter in the first free of five
 * 20-byte slots at 0x800ca7e4, or overwrite the first slot when all are taken. */
bool nc_psx2_80069018(CPUState *c) {
    if (c->budget <= 1)
        return false;
    if (!guest_branch(c, R(A0) == 0)) {
        set_reg(c, T1, 0);
        load_word_hi(c, T2, 0x8008ef10);
        set_address(c, T0, 0x800ca7e8);
        set_reg(c, V1, 0);
        bool stored = false, again;
        do {
            load_word(c, V0, R(T0));
            guest_nop(c);
            if (!guest_branch(c, R(V0) != 0)) {
                store_word(c, R(T0), R(A0));
                static const u32 fields[] = {0x800ca7e4, 0x800ca7ec, 0x800ca7f0, 0x800ca7f4};
                const unsigned values[] = {A1, A2, A3, T2};
                for (unsigned i = 0; i < 4; i++) {
                    set_reg(c, AT, guest_hi(fields[i]));
                    set_reg(c, AT, R(AT) + R(V1));
                    store_word(c, R(AT) + lo(fields[i]), R(values[i]));
                }
                guest_branch(c, true); /* j and its nop delay slot */
                stored = true;
                break;
            }
            set_reg(c, T0, R(T0) + 0x14);
            set_reg(c, T1, R(T1) + 1);
            set_reg(c, V0, (s32)R(T1) < 5);
            again = R(V0) != 0;
            R(V1) += 0x14;
        } while (guest_branch(c, again));
        if (!stored) {
            load_word_hi(c, V0, 0x8008ef10);
            store_word_at(c, 0x800ca7e8, R(A0));
            store_word_at(c, 0x800ca7e4, R(A1));
            store_word_at(c, 0x800ca7ec, R(A2));
            store_word_at(c, 0x800ca7f0, R(A3));
            store_word_at(c, 0x800ca7f4, R(V0));
        }
    }
    guest_return(c);
    return true;
}

/* Copy a 21-byte key from 0x8001928c and XOR every byte of the string at 0x8008821c with 1,
 * for as long as the key is. */
bool nc_psx2_80069878(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x2c, R(RA));
    store_word(c, R(SP) + 0x28, R(S0));
    set_address(c, A1, 0x8001928c);
    load_left(c, V0, R(A1) + 3);
    load_right(c, V0, R(A1));
    load_left(c, V1, R(A1) + 7);
    load_right(c, V1, R(A1) + 4);
    load_left(c, A0, R(A1) + 0xb);
    load_right(c, A0, R(A1) + 8);
    store_left(c, R(SP) + 0x13, R(V0));
    store_right(c, R(SP) + 0x10, R(V0));
    store_left(c, R(SP) + 0x17, R(V1));
    store_right(c, R(SP) + 0x14, R(V1));
    store_left(c, R(SP) + 0x1b, R(A0));
    store_right(c, R(SP) + 0x18, R(A0));
    load_left(c, V0, R(A1) + 0xf);
    load_right(c, V0, R(A1) + 0xc);
    load_left(c, V1, R(A1) + 0x13);
    load_right(c, V1, R(A1) + 0x10);
    load_signed_byte(c, A0, R(A1) + 0x14);
    store_left(c, R(SP) + 0x1f, R(V0));
    store_right(c, R(SP) + 0x1c, R(V0));
    store_left(c, R(SP) + 0x23, R(V1));
    store_right(c, R(SP) + 0x20, R(V1));
    store_byte(c, R(SP) + 0x24, R(A0));
    set_reg(c, S0, 0);
    load_word_hi(c, A0, 0x8008821c);
    R(A1) = R(SP) + 0x10;
    guest_call(c, STRCPY, 0x800698f8);
    for (;;) {
        R(A0) = R(SP) + 0x10;
        guest_call(c, STRLEN, 0x80069900);
        set_reg(c, V0, R(S0) < R(V0));
        if (guest_branch(c, R(V0) == 0))
            break;
        load_word_hi(c, V1, 0x8008821c);
        guest_nop(c);
        set_reg(c, V1, R(V1) + R(S0));
        load_byte(c, V0, R(V1));
        set_reg(c, S0, R(S0) + 1);
        set_reg(c, V0, R(V0) ^ 1);
        MEM_W8(R(V1), (u8)R(V0));
        guest_branch(c, true); /* j and its delay slot */
    }
    guest_leave(c, 0x30, 0x2c, 16, 16, 0x28);
    return true;
}

/* Run 0x8006a96c on the record at *a0 and, the first time (flag 0x100000 clear), on its four
 * fixed handles and its 0x9(record) extra ones. */
bool nc_psx2_8006A990(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x24, R(RA));
    store_word(c, R(SP) + 0x20, R(S2));
    MEM_W32(R(SP) + 0x1c, R(S1));
    guest_call(c, 0x8006a96c, 0x8006a9ac);
    load_word(c, S2, R(S0));
    guest_nop(c);
    load_word(c, V1, R(S2) + 0x10);
    set_reg(c, A1, 0x00100000);
    set_reg(c, V0, R(V1) & R(A1));
    const bool done = R(V0) != 0;
    R(A0) = R(S2) + 0x14;
    if (!guest_branch(c, done)) {
        set_reg(c, V0, R(V1) | R(A1));
        MEM_W32(R(S2) + 0x10, R(V0));
        guest_call(c, 0x8006a96c, 0x8006a9d4);
        for (u32 i = 0; i < 3; i++) {
            R(A0) = R(S2) + 0x18 + 4 * i;
            guest_call(c, 0x8006a96c, 0x8006a9dc + 8 * i);
        }
        set_reg(c, S1, R(S2) + 0x24);
        load_byte(c, V0, R(S2) + 9);
        guest_nop(c);
        const bool none = (s32)R(V0) <= 0;
        R(S0) = 0;
        if (!guest_branch(c, none)) {
            bool again;
            do {
                R(A0) = R(S1);
                guest_call(c, 0x8006a96c, 0x8006aa08);
                set_reg(c, S0, R(S0) + 1);
                load_byte(c, V0, R(S2) + 9);
                guest_nop(c);
                set_reg(c, V0, (s32)R(S0) < (s32)R(V0));
                again = R(V0) != 0;
                R(S1) += 4;
            } while (guest_branch(c, again));
        }
    }
    guest_leave(c, 0x28, 0x24, 16, 18, 0x18);
    return true;
}

/* Refresh the 41 records at 0x800ceaa0, then pass the frame counter to each of the 320
 * actors at 0x800cf184 with flag 0x40 whose type has a handler at +0x14. */
bool nc_psx2_8006EA1C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, 0);
    store_word(c, R(SP) + 0x10, R(S0));
    set_address(c, S0, 0x800ceaa0);
    store_word(c, R(SP) + 0x18, R(RA));
    bool again;
    do {
        load_word(c, A0, R(S0));
        guest_nop(c);
        if (!guest_branch(c, R(A0) == 0))
            guest_call(c, 0x80039994, 0x8006ea50);
        set_reg(c, S1, R(S1) + 1);
        set_reg(c, V0, (s32)R(S1) < 0x29);
        again = R(V0) != 0;
        R(S0) += 4;
    } while (guest_branch(c, again));
    set_reg(c, S1, 0);
    set_address(c, S0, 0x800cf184);
    do {
        load_word(c, A0, R(S0));
        guest_nop(c);
        if (!guest_branch(c, R(A0) == 0)) {
            load_word(c, V0, R(A0) + 0x2c);
            guest_nop(c);
            set_reg(c, V0, R(V0) & 0x40);
            if (!guest_branch(c, R(V0) == 0)) {
                load_word(c, V0, R(A0));
                guest_nop(c);
                if (!guest_branch(c, R(V0) == 0)) {
                    load_word(c, V0, R(V0) + 0x14);
                    guest_nop(c);
                    if (!guest_branch(c, R(V0) == 0)) {
                        load_word_hi(c, A1, 0x8008ef10);
                        guest_call(c, 0x80039ab0, 0x8006eac0);
                    }
                }
            }
        }
        set_reg(c, S1, R(S1) + 1);
        set_reg(c, V0, (s32)R(S1) < 0x140);
        again = R(V0) != 0;
        R(S0) += 4;
    } while (guest_branch(c, again));
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* Open the card file sprintf("bu%02x:%s", a0, a1) with `mode` and move a3 bytes between it and
 * a2 in 128-byte sectors through `io`; 1 when every sector moved. */
static bool card_file_transfer(CPUState *c, u32 entry, u32 mode, u32 io) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0xa8);
    set_reg(c, V0, R(A0));
    set_reg(c, V1, R(A1));
    store_word(c, R(SP) + 0x98, R(S2));
    set_reg(c, S2, R(A2));
    store_word(c, R(SP) + 0x90, R(S0));
    set_reg(c, S0, R(A3));
    set_reg(c, A0, R(SP) + 0x10);
    set_address(c, A1, 0x80019490);
    set_reg(c, A2, R(V0));
    set_reg(c, A3, R(V1));
    store_word(c, R(SP) + 0xa0, R(RA));
    store_word(c, R(SP) + 0x9c, R(S3));
    MEM_W32(R(SP) + 0x94, R(S1));
    guest_call(c, SPRINTF, entry + 0x40);
    set_reg(c, A0, R(SP) + 0x10);
    R(A1) = mode;
    guest_call(c, OPEN, entry + 0x4c);
    set_reg(c, S1, R(V0));
    set_reg(c, V0, UINT32_MAX);
    const bool opened = R(S1) != R(V0);
    R(V0) = 0;
    if (!guest_branch(c, opened)) {
        guest_branch(c, true); /* j to the epilogue, nop delay slot */
    } else {
        bool failed = false;
        if (!guest_branch(c, (s32)R(S0) <= 0)) {
            set_reg(c, S3, 0x80);
            for (;;) {
                set_reg(c, A0, R(S1));
                set_reg(c, A1, R(S2));
                R(A2) = 0x80;
                guest_call(c, io, entry + 0x90);
                const bool short_sector = R(V0) != R(S3);
                R(S0) -= 0x80;
                if (guest_branch(c, short_sector)) {
                    R(A0) = R(S1);
                    guest_call(c, CLOSE, entry + 0x6c);
                    R(V0) = 0;
                    guest_branch(c, true); /* j and its delay slot */
                    failed = true;
                    break;
                }
                const bool more = (s32)R(S0) > 0;
                R(S2) += 0x80;
                if (!guest_branch(c, more))
                    break;
            }
        }
        if (!failed) {
            R(A0) = R(S1);
            guest_call(c, CLOSE, entry + 0xa8);
            set_reg(c, V0, 1);
        }
    }
    guest_leave(c, 0xa8, 0xa0, 16, 19, 0x90);
    return true;
}

bool nc_psx2_80070CB0(CPUState *c) {
    return card_file_transfer(c, 0x80070cb0, 1, 0x80073dcc); /* read */
}

bool nc_psx2_80070E40(CPUState *c) {
    return card_file_transfer(c, 0x80070e40, 2, 0x80073ddc); /* write */
}

/* Like 8006A990 for the other record layout: flag 0x10 at +5, handles at +0x8..+0x20. */
bool nc_psx2_8006AA3C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    store_word(c, R(SP) + 0x14, R(RA));
    R(S0) = R(A0);
    guest_call(c, 0x8006a96c, 0x8006aa50);
    load_word(c, S0, R(S0));
    guest_nop(c);
    load_byte(c, A0, R(S0) + 5);
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x10);
    const bool done = R(V0) != 0;
    R(V0) = R(A0) | 0x10;
    if (!guest_branch(c, done)) {
        load_word(c, V1, R(S0) + 8);
        guest_nop(c);
        const bool empty = R(V1) == 0;
        MEM_W8(R(S0) + 5, (u8)R(V0));
        if (!guest_branch(c, empty)) {
            R(A0) = R(S0) + 8;
            guest_call(c, 0x8006a96c, 0x8006aa84);
        }
        for (u32 i = 0; i < 6; i++) {
            const u32 offset = 0xc + 4 * i;
            load_word(c, V0, R(S0) + offset);
            guest_nop(c);
            if (!guest_branch(c, R(V0) == 0)) {
                R(A0) = R(S0) + offset;
                guest_call(c, 0x8006a96c, 0x8006aa9c + 0x18 * i);
            }
        }
    }
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}

/* The free blocks of the card on port a0: 15 less the block count byte of every file. Any
 * file that cannot be opened or read returns 0. */
bool nc_psx2_80070F0C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x2d0);
    store_word(c, R(SP) + 0x2c4, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x2c0, R(S2));
    set_reg(c, S2, 0xf);
    set_reg(c, A0, R(SP) + 0x10);
    set_address(c, A1, 0x8001949c);
    set_reg(c, A2, R(S3));
    store_word(c, R(SP) + 0x2c8, R(RA));
    store_word(c, R(SP) + 0x2bc, R(S1));
    MEM_W32(R(SP) + 0x2b8, R(S0));
    guest_call(c, SPRINTF, 0x80070f40);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, S0, R(SP) + 0x90);
    R(A1) = R(S0);
    guest_call(c, 0x80073e0c, 0x80070f50); /* firstfile */
    bool more = R(V0) != 0;
    R(V0) = R(S2) & 0xff;
    if (guest_branch(c, more)) {
        set_reg(c, S1, R(S0));
        do {
            set_reg(c, A0, R(SP) + 0x10);
            set_address(c, A1, 0x80019490);
            set_reg(c, A2, R(S3));
            R(A3) = R(S1);
            guest_call(c, SPRINTF, 0x80070f74);
            set_reg(c, A0, R(SP) + 0x10);
            R(A1) = 1;
            guest_call(c, OPEN, 0x80070f80);
            set_reg(c, S0, R(V0));
            set_reg(c, V0, UINT32_MAX);
            const bool opened = R(S0) != R(V0);
            R(A0) = R(S0);
            if (!guest_branch(c, opened)) {
                R(V0) = 0;
                guest_branch(c, true); /* j and its delay slot */
                break;
            }
            set_reg(c, A1, R(SP) + 0xb8);
            R(A2) = 0x80;
            guest_call(c, 0x80073dcc, 0x80070fa4); /* read */
            set_reg(c, V1, 0x80);
            const bool whole = R(V0) == R(V1);
            R(A0) = R(S0);
            if (!guest_branch(c, whole)) {
                R(A0) = R(S0);
                guest_call(c, CLOSE, 0x80070fb8);
                R(V0) = 0;
                guest_branch(c, true); /* j and its delay slot */
                break;
            }
            load_byte(c, V0, R(SP) + 0xbb);
            R(S2) -= R(V0);
            guest_call(c, CLOSE, 0x80070fcc);
            R(A0) = R(S1);
            guest_call(c, 0x80073e1c, 0x80070fd4); /* nextfile */
            more = R(V0) != 0;
            R(V0) = R(S2) & 0xff;
        } while (guest_branch(c, more));
    }
    guest_leave(c, 0x2d0, 0x2c8, 16, 19, 0x2b8);
    return true;
}

/* --- display settings ---------------------------------------------------------------------- */

/* Look a0 up in the 20 12-byte video modes at 0x800818ec: on a match, update the settings
 * flags, store the mode's two bytes at 0x800d7c20/22 and return its index; otherwise reset the
 * flags and clear 0x800d7c22. */
bool nc_psx2_8006D1C8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A3, 0);
    load_word(c, A1, R(GP) + 0x244);
    set_reg(c, V1, (u32)-0x11);
    set_reg(c, T3, (u32)-2);
    set_reg(c, T4, (u32)-9);
    set_reg(c, T2, 0xffdf0000);
    set_reg(c, T2, 0xffdfffff);
    set_address(c, T1, 0x800d7c22);
    set_address(c, A2, 0x800818ec);
    set_reg(c, T0, 0);
    bool again;
    do {
        load_byte(c, V0, R(A2));
        guest_nop(c);
        if (!guest_branch(c, R(V0) != R(A0))) {
            load_word(c, V0, R(A1));
            guest_nop(c);
            set_reg(c, V0, R(V0) & R(V1));
            load_word(c, V1, R(A1) + 4);
            set_reg(c, V0, R(V0) | 0x20);
            store_word(c, R(A1), R(V0));
            load_word(c, V0, R(A1));
            set_reg(c, V1, R(V1) & R(T3));
            set_reg(c, V1, R(V1) & R(T4));
            set_reg(c, V0, R(V0) & R(T2));
            store_word(c, R(A1) + 4, R(V1));
            store_word(c, R(A1), R(V0));
            set_reg(c, AT, guest_hi(0x800818ed));
            set_reg(c, AT, R(AT) + R(T0));
            load_byte(c, V0, R(AT) + lo(0x800818ed));
            guest_nop(c);
            store_half(c, R(T1), R(V0));
            load_byte(c, V1, R(A2));
            set_reg(c, V0, R(A3));
            MEM_W16(R(T1) - 2, (u16)R(V1));
            guest_branch(c, true); /* j and its delay slot */
            guest_return(c);
            return true;
        }
        set_reg(c, A2, R(A2) + 0xc);
        set_reg(c, A3, R(A3) + 1);
        set_reg(c, V0, (s32)R(A3) < 0x14);
        again = R(V0) != 0;
        R(T0) += 0xc;
    } while (guest_branch(c, again));
    set_reg(c, A3, 0xffdf0000);
    set_reg(c, A3, 0xffdfffff);
    set_reg(c, V0, 0);
    load_word(c, A2, R(GP) + 0x244);
    set_reg(c, A0, (u32)-0x11);
    load_word(c, V1, R(A2));
    set_reg(c, A1, (u32)-9);
    set_reg(c, V1, R(V1) & R(A0));
    set_reg(c, A0, (u32)-0x21);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(A2), R(V1));
    load_word(c, V1, R(A2) + 4);
    set_reg(c, A0, (u32)-2);
    set_reg(c, V1, R(V1) & R(A0));
    load_word(c, A0, R(A2));
    set_reg(c, V1, R(V1) & R(A1));
    store_word(c, R(A2) + 4, R(V1));
    set_reg(c, A0, R(A0) & R(A3));
    store_word(c, R(A2), R(A0));
    store_half_at(c, 0x800d7c22, 0);
    guest_return(c);
    return true;
}

/* Build the full-screen textured sprite at a0 (a2 wide, page a1) and link it with 0x800752e0. */
bool nc_psx2_8006DCEC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, A3, R(A0));
    set_reg(c, A0, R(A1));
    load_word(c, V0, R(GP) + 0x244);
    store_word(c, R(SP) + 0x18, R(RA));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x20000000);
    set_reg(c, V0, R(V0) & R(V1));
    const bool narrow = R(V0) == 0;
    R(T0) = 0x140;
    if (!guest_branch(c, narrow))
        set_reg(c, T0, 0x280);
    set_reg(c, V0, 9);
    store_byte(c, R(A3) + 3, R(V0));
    set_reg(c, V0, 0x2e);
    store_byte(c, R(A3) + 7, R(V0));
    set_reg(c, V0, 0x80);
    store_byte(c, R(A3) + 6, R(V0));
    store_byte(c, R(A3) + 5, R(V0));
    store_byte(c, R(A3) + 4, R(V0));
    set_reg(c, V0, 0x100);
    store_half(c, R(A3) + 0x1a, R(V0));
    store_half(c, R(A3) + 0x22, R(V0));
    set_reg(c, V0, 0x20);
    store_byte(c, R(A3) + 0xc, R(V0));
    store_byte(c, R(A3) + 0x1c, R(V0));
    store_byte(c, R(A3) + 0x24, R(V0));
    store_byte(c, R(A3) + 0x14, R(V0));
    set_reg(c, V0, 0xa0);
    store_byte(c, R(A3) + 0x15, R(V0));
    store_byte(c, R(A3) + 0xd, R(V0));
    store_byte(c, R(A3) + 0x25, R(V0));
    store_byte(c, R(A3) + 0x1d, R(V0));
    set_reg(c, V0, R(A2) & 0xffff);
    store_half(c, R(A3) + 0x20, R(T0));
    store_half(c, R(A3) + 0x10, R(T0));
    set_reg(c, T0, R(V0) >> 1);
    store_half(c, R(A3) + 0x18, 0);
    store_half(c, R(A3) + 0x8, 0);
    store_half(c, R(A3) + 0x12, 0);
    store_half(c, R(A3) + 0xa, 0);
    set_reg(c, V0, guest_hi(0x800d4c30));
    load_half(c, V0, 0x800d4c30);
    set_reg(c, A2, R(T0));
    set_reg(c, V1, R(V0) - 1);
    set_reg(c, V0, 0x10);
    const bool other = R(T0) != R(V0);
    MEM_W16(R(A3) + 0x16, (u16)R(V1));
    if (!guest_branch(c, other)) {
        set_reg(c, V0, R(V1) | 0x60);
        store_half(c, R(A3) + 0x16, R(V0));
        R(A2) = R(T0) - 1;
        guest_branch(c, true); /* j and its delay slot */
    } else {
        set_reg(c, V0, R(V1) | 0x40);
        store_half(c, R(A3) + 0x16, R(V0));
    }
    set_reg(c, V0, R(A2) & 0xffff);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, AT, guest_hi(0x800cf7f0));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V0, R(AT) + lo(0x800cf7f0));
    set_reg(c, A1, R(A3));
    MEM_W16(R(A3) + 0xe, (u16)R(V0));
    guest_call(c, 0x800752e0, 0x8006dde0);
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}

/* Lay out the text record at a0: optionally format its string, measure it with the glyph
 * widths at 0x80086700 (doubled on a 640-wide screen) and center it. */
bool nc_psx2_80063438(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, V1, 0x10000000);
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V0, R(S1) + 4);
    load_word(c, S0, R(S1));
    set_reg(c, V0, R(V0) & R(V1));
    const bool plain = R(V0) == 0;
    R(S2) = 0x140;
    bool cleared = false;
    if (!guest_branch(c, plain)) {
        load_word(c, V0, R(GP) + 0x244);
        guest_nop(c);
        load_word(c, V0, R(V0) + 4);
        set_reg(c, V1, 0x80000);
        set_reg(c, V0, R(V0) & R(V1));
        const bool skip = R(V0) == 0;
        R(A0) = 0;
        if (guest_branch(c, skip)) {
            cleared = true;
        } else {
            load_signed_half(c, V0, R(S1) + 0x10);
            guest_nop(c);
            set_reg(c, V0, R(V0) << 2);
            set_reg(c, AT, guest_hi(0x800819e4));
            set_reg(c, AT, R(AT) + R(V0));
            load_word(c, A2, R(AT) + lo(0x800819e4));
            set_address(c, A1, 0x80018e20);
            R(A0) = R(S0);
            guest_call(c, SPRINTF, 0x800634ac);
        }
    }
    if (!cleared)
        set_reg(c, A0, 0);
    load_byte(c, V1, R(S0));
    guest_nop(c);
    const bool empty = R(V1) == 0;
    R(S0) += 1;
    if (!guest_branch(c, empty)) {
        bool again;
        do {
            set_reg(c, V0, R(V1) & 0xff);
            load_byte(c, V1, R(S0));
            set_reg(c, AT, guest_hi(0x80086700));
            set_reg(c, AT, R(AT) + R(V0));
            load_byte(c, V0, R(AT) + lo(0x80086700));
            set_reg(c, S0, R(S0) + 1);
            again = R(V1) != 0;
            R(A0) += R(V0);
        } while (guest_branch(c, again));
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x20000000);
    set_reg(c, V0, R(V0) & R(V1));
    const bool narrow = R(V0) == 0;
    R(V0) = R(A0) << 16;
    if (!guest_branch(c, narrow)) {
        set_reg(c, S2, R(S2) << 1);
        set_reg(c, A0, R(V0) >> 15);
    }
    set_reg(c, V0, R(A0) << 16);
    set_reg(c, V0, sra(R(V0), 16));
    set_reg(c, V0, R(S2) - R(V0));
    set_reg(c, V1, R(V0) >> 31);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, sra(R(V0), 1));
    store_half(c, R(S1) + 0xa, R(V0));
    set_reg(c, V0, UINT32_MAX);
    store_half(c, R(S1) + 0xc, R(A0));
    store_word(c, R(S1) + 0x14, R(V0));
    guest_leave(c, 0x20, 0x1c, 16, 18, 0x10);
    return true;
}

/* mult and its one cycle. */
static void guest_mult(CPUState *c, u32 a, u32 b) {
    nc_mult(c, a, b);
    NC_POLL(c, NC_INSN_CYCLES);
}

/* x / 128 rounding toward zero, as bgez/addiu 0x7f/sra 7 compute it; the sra is left to the
 * caller since it often sits in a delay slot. */
static void round_for_shift(CPUState *c, unsigned reg, bool negative) {
    if (negative)
        set_reg(c, reg, R(reg) + 0x7f);
}

/* Set the volume of the voices in mask 1 << a0 to (a1, a2) scaled by the settings' volume,
 * and by the sound effects level when the speaker mode needs it. */
bool nc_psx2_8006C524(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, A3, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x50, R(RA));
    load_signed_half(c, V1, R(A3) + 0x16);
    load_signed_half(c, V0, R(A3) + 0xa);
    guest_nop(c);
    guest_mult(c, R(V1), R(V0));
    set_reg(c, V1, c->lo);
    bool positive = (s32)R(V1) >= 0;
    R(T0) = R(A0);
    round_for_shift(c, V1, !guest_branch(c, positive));
    set_reg(c, V1, sra(R(V1), 7));
    set_reg(c, V0, R(A1) << 16);
    set_reg(c, V0, sra(R(V0), 16));
    guest_mult(c, R(V0), R(V1));
    set_reg(c, A0, c->lo);
    positive = (s32)R(A0) >= 0;
    R(V0) = R(A2) << 16;
    round_for_shift(c, A0, !guest_branch(c, positive));
    set_reg(c, V0, sra(R(V0), 16));
    guest_mult(c, R(V0), R(V1));
    set_reg(c, V0, c->lo);
    positive = (s32)R(V0) >= 0;
    R(A0) = sra(R(A0), 7);
    round_for_shift(c, V0, !guest_branch(c, positive));
    set_reg(c, A1, sra(R(V0), 7));
    load_word(c, V0, R(A3) + 4);
    set_reg(c, V1, 0x03000000);
    set_reg(c, V0, R(V0) & R(V1));
    const bool plain = R(V0) == 0;
    R(V0) = 0x88880000;
    if (!guest_branch(c, plain)) {
        set_reg(c, V1, guest_hi(0x800d7c30));
        load_half(c, V1, 0x800d7c30);
        guest_nop(c);
        set_reg(c, V1, R(V1) >> 1);
        guest_mult(c, R(A0), R(V1));
        set_reg(c, A0, c->lo);
        guest_nop(c);
        guest_nop(c);
        guest_mult(c, R(A1), R(V1));
        set_reg(c, V1, c->lo);
        set_reg(c, V0, R(V0) | 0x8889);
        guest_nop(c);
        guest_mult(c, R(A0), R(V0));
        set_reg(c, A3, c->hi);
        guest_nop(c);
        guest_nop(c);
        guest_mult(c, R(V1), R(V0));
        set_reg(c, V0, R(A3) + R(A0));
        set_reg(c, V0, sra(R(V0), 3));
        set_reg(c, A0, sra(R(A0), 31));
        set_reg(c, A0, R(V0) - R(A0));
        set_reg(c, A1, c->hi);
        set_reg(c, V0, R(A1) + R(V1));
        set_reg(c, V0, sra(R(V0), 3));
        set_reg(c, V1, sra(R(V1), 31));
        set_reg(c, A1, R(V0) - R(V1));
    }
    set_reg(c, V0, 3);
    store_word(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, 1);
    set_reg(c, V0, R(V0) << (R(T0) & 31));
    store_half(c, R(SP) + 0x18, R(A0));
    set_reg(c, A0, R(SP) + 0x10);
    store_word(c, R(SP) + 0x10, R(V0));
    MEM_W16(R(SP) + 0x1a, (u16)R(A1));
    guest_call(c, SPU_SET_VOICE_ATTR, 0x8006c62c);
    guest_leave_ra(c, 0x58, 0x50);
    return true;
}

/* --- text ---------------------------------------------------------------------------------- */

/* The glyph of character a0: punctuation and symbols through the table at 0x800889c8, digits
 * and letters through the per-class bases at 0x800889bc; 0 for anything else. */
bool nc_psx2_80070FFC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    /* The classes in test order: their size, the first character of the next class (computed
     * in this test's delay slot), and the class register and value set on a match. */
    static const struct {
        u32 count, next;
        unsigned reg;
        u32 value;
    } classes[] = {
        {0x10, 0, V1, 1},    {0xa, 0x3a, A1, 0},  {7, 0x41, V1, 0xb},
        {0x1a, 0x5b, A1, 1}, {6, 0x61, V1, 0x25}, {0x1a, 0x7b, A1, 2},
    };
    set_reg(c, V1, 0);
    bool found = false;
    for (unsigned i = 0; i < 6 && !found; i++) {
        if (i < 2)
            set_reg(c, V0, R(A0) - (i ? 0x30 : 0x20));
        set_reg(c, V0, R(V0) & 0xff);
        set_reg(c, V0, R(V0) < classes[i].count);
        const bool miss = R(V0) == 0;
        if (i == 0)
            R(A2) = R(A0);
        else
            R(V0) = R(A0) - classes[i].next;
        if (!guest_branch(c, miss)) {
            R(classes[i].reg) = classes[i].value;
            guest_branch(c, true); /* j and its delay slot */
            found = true;
        }
    }
    if (!found) {
        set_reg(c, V0, R(V0) & 0xff);
        set_reg(c, V0, R(V0) < 4);
        const bool inside = R(V0) != 0;
        R(V1) = 0x3f;
        if (!guest_branch(c, inside)) {
            R(V0) = 0;
            guest_branch(c, true); /* j to the return, with its delay slot */
            guest_return(c);
            return true;
        }
    }
    set_reg(c, V1, R(V1) & 0xff);
    const bool alphanumeric = R(V1) == 0;
    R(V0) = R(A2) & 0xff;
    if (!guest_branch(c, alphanumeric)) {
        set_reg(c, V1, R(V1) + 0x1f);
        set_reg(c, V0, R(V0) - R(V1));
        set_reg(c, V0, R(V0) << 1);
        set_reg(c, AT, guest_hi(0x800889c8));
        set_reg(c, AT, R(AT) + R(V0));
        load_half(c, V0, R(AT) + lo(0x800889c8));
        R(V0) &= 0xffff;
        guest_branch(c, true); /* j and its delay slot */
    } else {
        set_reg(c, V1, R(A1) & 0xff);
        set_reg(c, V1, R(V1) << 2);
        set_reg(c, A0, R(A2) & 0xff);
        set_reg(c, AT, guest_hi(0x800889bc));
        set_reg(c, AT, R(AT) + R(V1));
        load_half(c, V0, R(AT) + lo(0x800889bc));
        set_reg(c, AT, guest_hi(0x800889be));
        set_reg(c, AT, R(AT) + R(V1));
        load_half(c, V1, R(AT) + lo(0x800889be));
        set_reg(c, V0, R(V0) + R(A0));
        set_reg(c, V0, R(V0) - R(V1));
        set_reg(c, V0, R(V0) & 0xffff);
    }
    guest_return(c);
    return true;
}

/* --- command line options ------------------------------------------------------------------ */

/* Set the settings' mode word (+0x24) to 1, 3 or 4 when a0 names one of the three options. */
bool nc_psx2_8006EE70(CPUState *c) {
    if (c->budget <= 1)
        return false;
    static const u32 options[3] = {0x80019388, 0x80019398, 0x800193a8};
    static const u32 modes[3] = {1, 3, 4};
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x50, R(S0));
    for (unsigned i = 0; i < 3; i++) {
        set_address(c, A1, options[i]);
        if (i == 0) {
            store_word(c, R(SP) + 0x54, R(RA));
            R(S0) = R(A0);
        } else {
            R(A0) = R(S0);
        }
        guest_call(c, 0x80072a58, 0x8006ee8c + 0x24 * i); /* strcmp */
        const bool differs = R(V0) != 0;
        R(V0) = modes[i];
        if (!guest_branch(c, differs)) {
            load_word(c, V1, R(GP) + 0x244);
            guest_nop(c);
            store_word(c, R(V1) + 0x24, R(V0));
        }
    }
    guest_leave(c, 0x58, 0x54, 16, 16, 0x50);
    return true;
}

/* printf of one message in a frame of its own. */
static bool print_message(CPUState *c, u32 entry, u32 message) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_address(c, A0, message);
    guest_call(c, 0x80072c28, entry + 0x18);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

bool nc_psx2_8006EEFC(CPUState *c) {
    return print_message(c, 0x8006eefc, 0x800193b8);
}

bool nc_psx2_8006EF24(CPUState *c) {
    return print_message(c, 0x8006ef24, 0x800193e4);
}

bool nc_psx2_8006EF4C(CPUState *c) {
    return print_message(c, 0x8006ef4c, 0x80019410);
}

bool nc_psx2_8006EF74(CPUState *c) {
    return print_message(c, 0x8006ef74, 0x8001943c);
}

/* --- menus --------------------------------------------------------------------------------- */

/* Move the selection of the menu at a0 (count at +4, 28-byte items at *a0, selection at +0xa)
 * from an enabled item to the nearest selectable one before it (a1 & 4) or after it (a1 & 8).
 * Returns 1 when the selection moved. */
bool nc_psx2_80064DE8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 8);
    load_signed_half(c, T3, R(A0) + 4);
    load_word(c, T4, R(A0));
    const bool empty = (s32)R(T3) <= 0;
    R(T1) = 0;
    if (!guest_branch(c, empty)) {
        set_reg(c, T5, 0x02000000);
        set_reg(c, T5, 0x02000001);
        set_reg(c, T6, (u32)-2);
        set_reg(c, T2, R(T4) + 4);
        bool again;
        do {
            load_word(c, V0, R(T2));
            guest_nop(c);
            set_reg(c, V0, R(V0) & 1);
            const bool idle = R(V0) == 0;
            R(V0) = R(A1) & 4;
            if (!guest_branch(c, idle)) {
                bool backward = R(V0) != 0;
                R(V1) = R(T4);
                if (guest_branch(c, backward) && !guest_branch(c, R(T1) == 0)) {
                    const bool negative = (s32)R(T1) < 0;
                    R(T0) = R(T1);
                    if (!guest_branch(c, negative)) {
                        set_reg(c, A3, R(T4) + 4);
                        bool more;
                        do {
                            load_word(c, A2, R(A3));
                            guest_nop(c);
                            set_reg(c, V0, R(A2) & 2);
                            const bool hidden = R(V0) == 0;
                            R(V0) = R(A2) & R(T5);
                            if (!guest_branch(c, hidden) && !guest_branch(c, R(V0) != 0)) {
                                load_word(c, V0, R(T2));
                                guest_nop(c);
                                set_reg(c, V0, R(V0) & R(T6));
                                store_word(c, R(T2), R(V0));
                                load_word(c, V1, R(A3));
                                set_reg(c, V0, 1);
                                set_reg(c, V1, R(V1) | 1);
                                store_word(c, R(A3), R(V1));
                                MEM_W16(R(A0) + 0xa, (u16)R(T0));
                                guest_branch(c, true); /* j and its delay slot */
                                set_reg(c, SP, R(SP) + 8);
                                guest_return(c);
                                return true;
                            }
                            set_reg(c, T0, R(T0) - 1);
                            set_reg(c, A3, R(A3) - 0x1c);
                            more = (s32)R(T0) >= 0;
                            R(V1) -= 0x1c;
                        } while (guest_branch(c, more));
                    }
                }
                set_reg(c, V0, R(A1) & 8);
                const bool no_forward = R(V0) == 0;
                R(V0) = R(T3) - 1;
                if (!guest_branch(c, no_forward)) {
                    const bool last = R(T1) == R(V0);
                    R(V0) = (s32)R(T1) < (s32)R(T3);
                    if (!guest_branch(c, last)) {
                        const bool outside = R(V0) == 0;
                        R(T0) = R(T1);
                        if (!guest_branch(c, outside)) {
                            set_reg(c, A2, R(V1) + 4);
                            bool more;
                            do {
                                load_word(c, V1, R(A2));
                                guest_nop(c);
                                set_reg(c, V0, R(V1) & 2);
                                const bool hidden = R(V0) == 0;
                                R(V0) = R(V1) & R(T5);
                                if (!guest_branch(c, hidden) && !guest_branch(c, R(V0) != 0)) {
                                    load_word(c, V0, R(T2));
                                    guest_nop(c);
                                    set_reg(c, V0, R(V0) & R(T6));
                                    store_word(c, R(T2), R(V0));
                                    load_word(c, V1, R(A2));
                                    set_reg(c, V0, 1);
                                    set_reg(c, V1, R(V1) | 1);
                                    store_word(c, R(A2), R(V1));
                                    MEM_W16(R(A0) + 0xa, (u16)R(T0));
                                    guest_branch(c, true); /* j and its delay slot */
                                    set_reg(c, SP, R(SP) + 8);
                                    guest_return(c);
                                    return true;
                                }
                                set_reg(c, T0, R(T0) + 1);
                                set_reg(c, V0, (s32)R(T0) < (s32)R(T3));
                                more = R(V0) != 0;
                                R(A2) += 0x1c;
                            } while (guest_branch(c, more));
                        }
                    }
                }
            }
            set_reg(c, T1, R(T1) + 1);
            set_reg(c, T2, R(T2) + 0x1c);
            set_reg(c, V0, (s32)R(T1) < (s32)R(T3));
            again = R(V0) != 0;
            R(T4) += 0x1c;
        } while (guest_branch(c, again));
    }
    set_reg(c, V0, 0);
    set_reg(c, SP, R(SP) + 8);
    guest_return(c);
    return true;
}

/* --- sound effects ------------------------------------------------------------------------- */

/* Whether sound a0 may play for the actor a2 (flags in the 12-byte table at 0x80091940):
 * near enough to the listener, and not already playing on one of the 24 voices at
 * 0x800d81e0 for the same actor. a1 selects the actor's position fields. */
bool nc_psx2_8006C158(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    set_reg(c, A0, R(A0) - 1);
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, AT, guest_hi(0x8009194c));
    set_reg(c, AT, R(AT) + R(V0));
    load_half(c, V1, R(AT) + lo(0x8009194c));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 2);
    bool positional = R(V0) != 0;
    R(S2) = R(A2);
    if (guest_branch(c, !positional))
        goto refuse;
    {
        const bool no_actor = R(S2) == 0;
        R(V0) = R(V1) & 4;
        if (guest_branch(c, no_actor))
            goto allow;
        const bool exclusive = R(V0) != 0;
        R(S1) = 0;
        if (!guest_branch(c, exclusive)) {
            set_reg(c, V0, R(A1) << 16);
            if (!guest_branch(c, R(V0) != 0)) {
                load_word(c, V0, R(S2) + 0x27c);
                set_reg(c, V1, guest_hi(0x800d7630));
                load_signed_half(c, V1, 0x800d7630);
                set_reg(c, V0, sra(R(V0), 8));
                set_reg(c, A1, R(V0) - R(V1));
                load_word(c, V0, R(S2) + 0x284);
                set_reg(c, V1, guest_hi(0x800d7634));
                load_signed_half(c, V1, 0x800d7634);
                set_reg(c, V0, sra(R(V0), 8));
                R(V0) += R(V1);
                guest_branch(c, true); /* j and its delay slot */
            } else {
                load_signed_half(c, A1, R(S2) + 0x18);
                set_reg(c, V1, guest_hi(0x800d7630));
                load_signed_half(c, V1, 0x800d7630);
                load_signed_half(c, A0, R(S2) + 0x1c);
                set_reg(c, V0, guest_hi(0x800d7634));
                load_signed_half(c, V0, 0x800d7634);
                set_reg(c, A1, R(A1) - R(V1));
                set_reg(c, V0, R(A0) + R(V0));
            }
            nc_mult(c, R(A1), R(A1));
            NC_POLL(c, NC_INSN_CYCLES);
            set_reg(c, V1, c->lo);
            guest_nop(c);
            guest_nop(c);
            nc_mult(c, R(V0), R(V0));
            NC_POLL(c, NC_INSN_CYCLES);
            set_reg(c, V0, 0x00570000);
            set_reg(c, V0, 0x0057e400);
            set_reg(c, T0, c->lo);
            set_reg(c, V1, R(V1) + R(T0));
            set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
            const bool near = R(V0) == 0;
            R(S1) = 0;
            if (!guest_branch(c, near))
                goto allow;
        }
    }
    set_address(c, S3, 0x800d81e0);
    set_reg(c, V0, R(S1) << 16);
    for (;;) {
        set_reg(c, S0, sra(R(V0), 16));
        R(A0) = R(S0);
        guest_call(c, 0x8006bd70, 0x8006c254);
        set_reg(c, V0, R(V0) << 16);
        bool idle = R(V0) == 0;
        R(V0) = R(S1) + 1;
        if (!guest_branch(c, idle)) {
            set_reg(c, V0, R(S0) << 2);
            set_reg(c, V0, R(V0) + R(S0));
            set_reg(c, V0, R(V0) << 2);
            set_reg(c, V1, R(V0) + R(S3));
            load_word(c, V0, R(V1));
            guest_nop(c);
            if (guest_branch(c, R(V0) == 0)) {
                set_reg(c, V0, R(S1) + 1);
            } else {
                load_half(c, V0, R(V0) + 8);
                guest_nop(c);
                set_reg(c, V0, R(V0) & 2);
                idle = R(V0) == 0;
                R(V0) = R(S1) + 1;
                if (!guest_branch(c, idle)) {
                    load_word(c, V0, R(V1) + 4);
                    guest_nop(c);
                    const bool same = R(S2) == R(V0);
                    R(V0) = 1;
                    if (guest_branch(c, same))
                        goto out;
                    set_reg(c, V0, R(S1) + 1);
                }
            }
        }
        set_reg(c, S1, R(V0));
        set_reg(c, V0, R(V0) << 16);
        set_reg(c, V0, sra(R(V0), 16));
        set_reg(c, V0, (s32)R(V0) < 0x18);
        const bool again = R(V0) != 0;
        R(V0) = R(S1) << 16;
        if (!guest_branch(c, again))
            break;
    }
refuse:
    set_reg(c, V0, 0);
    goto out;
allow:
    R(V0) = 1;
    guest_branch(c, true); /* j and its delay slot */
out:
    guest_leave(c, 0x28, 0x20, 16, 19, 0x10);
    return true;
}

/* --- portals ------------------------------------------------------------------------------- */

/* Merge the 16-byte edge a0 (two packed endpoints at +8 and +0xc, a direction at +0) into the
 * 192-entry edge list at *0x8008f0fc: an edge sharing an endpoint absorbs it (recursively),
 * otherwise, when a1 is nonzero, the edge takes the first free entry. */
bool nc_psx2_80069990(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, T3, R(A0));
    load_word_hi(c, T2, 0x8008f0fc);
    set_reg(c, T4, 0);
    store_word(c, R(SP) + 0x18, R(RA));
    load_signed_half(c, T6, R(T3));
    load_signed_half(c, T5, R(T3) + 2);
    load_signed_half(c, V0, R(T3) + 0xa);
    load_signed_half(c, V1, R(T3) + 8);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, T1, R(V1) + R(V0));
    set_reg(c, A2, R(T2) + 0xc);
    load_signed_half(c, V0, R(T3) + 0xe);
    load_signed_half(c, V1, R(T3) + 0xc);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V1, R(V1) + R(V0));
    bool again;
    do {
        if (guest_branch(c, R(T3) == R(T2)))
            goto next;
        load_word(c, T0, R(T2));
        guest_nop(c);
        if (guest_branch(c, R(T0) == 0))
            goto next;
        load_word(c, A0, R(A2) - 4);
        load_word(c, V0, R(T3));
        load_word(c, A3, R(A2));
        if (!guest_branch(c, R(T0) != R(V0))) {
            if (guest_branch(c, R(A0) == R(T1)))
                goto first_matches;
            if (guest_branch(c, R(A0) == R(V1)) || guest_branch(c, R(A3) == R(T1)) ||
                guest_branch(c, R(A3) == R(V1)))
                goto merge;
            R(T4) += 1;
            guest_branch(c, true); /* j and its delay slot */
            goto advance;
        }
        if (!guest_branch(c, R(A0) == R(T1)) && !guest_branch(c, R(A0) == R(V1)) &&
            !guest_branch(c, R(A3) == R(T1)) && guest_branch(c, R(A3) != R(V1)))
            goto next;
        load_word(c, V0, R(T2));
        guest_nop(c);
        set_reg(c, T0, R(V0) >> 16);
        set_reg(c, V0, R(V0) << 16);
        set_reg(c, V0, sra(R(V0), 16));
        set_reg(c, V0, -R(V0));
        {
            const bool other = R(T6) != R(V0);
            R(V0) = R(T0) << 16;
            if (guest_branch(c, other))
                goto next;
        }
        set_reg(c, V0, sra(R(V0), 16));
        set_reg(c, V0, -R(V0));
        if (guest_branch(c, R(T5) != R(V0)))
            goto next;
    merge:
        if (guest_branch(c, R(A0) != R(T1)))
            goto second;
    first_matches:
        store_word(c, R(A2) - 4, R(V1));
    second:
        if (!guest_branch(c, R(A0) != R(V1)))
            store_word(c, R(A2) - 4, R(T1));
        if (!guest_branch(c, R(A3) != R(T1)))
            store_word(c, R(A2), R(V1));
        if (!guest_branch(c, R(A3) != R(V1)))
            store_word(c, R(A2), R(T1));
        store_word(c, R(T3), 0);
        set_reg(c, A0, R(T2));
        R(A1) = 0;
        guest_call(c, 0x80069990, 0x80069ab8);
        guest_branch(c, true); /* j to the epilogue, nop delay slot */
        goto out;
    next:
        set_reg(c, T4, R(T4) + 1);
    advance:
        set_reg(c, A2, R(A2) + 0x10);
        set_reg(c, V0, (s32)R(T4) < 0xc0);
        again = R(V0) != 0;
        R(T2) += 0x10;
    } while (guest_branch(c, again));
    set_reg(c, V0, R(A1) & 0xffff);
    {
        const bool keep = R(V0) == 0;
        R(T4) = 0;
        if (guest_branch(c, keep))
            goto out;
    }
    load_word_hi(c, T2, 0x8008f0fc);
    do {
        guest_nop(c);
        load_word(c, V0, R(T2));
        guest_nop(c);
        const bool taken = R(V0) != 0;
        R(T4) += 1;
        if (!guest_branch(c, taken)) {
            load_word(c, V0, R(T3));
            load_word(c, V1, R(T3) + 4);
            load_word(c, A0, R(T3) + 8);
            load_word(c, A1, R(T3) + 0xc);
            store_word(c, R(T2), R(V0));
            store_word(c, R(T2) + 4, R(V1));
            store_word(c, R(T2) + 8, R(A0));
            MEM_W32(R(T2) + 0xc, R(A1));
            guest_branch(c, true); /* j and its delay slot */
            goto out;
        }
        set_reg(c, V0, (s32)R(T4) < 0xc0);
        again = R(V0) != 0;
        R(T2) += 0x10;
    } while (guest_branch(c, again));
out:
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}

/* --- screen tiles -------------------------------------------------------------------------- */

/* Fill a grid of 32x32 textured sprites at a0 (40 bytes each) covering width (sp+0x20) by
 * height (sp+0x24) from (sp+0x18, sp+0x1c), with the palette and page halfwords a2/a3, and
 * link each into the ordering table a1. */
bool nc_psx2_8006CF68(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x88);
    load_word(c, V0, R(SP) + 0xa0);
    store_word(c, R(SP) + 0x6c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x84, R(RA));
    store_word(c, R(SP) + 0x80, R(FP));
    for (unsigned reg = S7; reg >= S4; reg--)
        store_word(c, R(SP) + 0x70 + 4 * (reg - S4), R(reg));
    for (unsigned reg = S2; reg + 1 > S0; reg--)
        store_word(c, R(SP) + 0x60 + 4 * (reg - S0), R(reg));
    store_word(c, R(SP) + 0x10, R(A1));
    store_word(c, R(SP) + 0x18, R(A2));
    bool positive = (s32)R(V0) >= 0;
    MEM_W32(R(SP) + 0x20, R(A3));
    if (!guest_branch(c, positive))
        set_reg(c, V0, R(V0) + 0x1f);
    load_word(c, V1, R(SP) + 0xa4);
    set_reg(c, V0, sra(R(V0), 5));
    positive = (s32)R(V1) >= 0;
    MEM_W32(R(SP) + 0x28, R(V0));
    if (!guest_branch(c, positive))
        set_reg(c, V1, R(V1) + 0x1f);
    set_reg(c, S7, 0x40);
    load_word(c, S6, R(SP) + 0x9c);
    set_reg(c, V1, sra(R(V1), 5));
    store_word(c, R(SP) + 0x40, 0);
    store_word(c, R(SP) + 0x38, 0);
    const bool no_rows = (s32)R(V1) <= 0;
    MEM_W32(R(SP) + 0x30, R(V1));
    if (!guest_branch(c, no_rows)) {
        bool rows;
        do {
            set_reg(c, S2, 0);
            load_word(c, T0, R(SP) + 0x28);
            load_word(c, V1, R(SP) + 0x98);
            const bool no_columns = (s32)R(T0) <= 0;
            R(S4) = 0;
            if (!guest_branch(c, no_columns)) {
                set_reg(c, T1, R(S7) + 0x1f);
                set_reg(c, FP, R(S6) + 0x20);
                load_word(c, T0, R(SP) + 0x40);
                set_reg(c, S1, R(S3) + 0x16);
                store_word(c, R(SP) + 0x48, R(T1));
                set_reg(c, V0, R(T0) << 2);
                set_reg(c, S5, R(V0) + 4);
                bool columns;
                do {
                    set_reg(c, A0, R(S3));
                    set_reg(c, V0, R(S2) + 0x1f);
                    store_byte(c, R(S1) - 0xa, R(S2));
                    store_byte(c, R(S1) - 9, R(S7));
                    store_byte(c, R(S1) - 2, R(V0));
                    store_byte(c, R(S1) - 1, R(S7));
                    store_byte(c, R(S1) + 6, R(S2));
                    load_byte(c, T1, R(SP) + 0x48);
                    set_reg(c, S0, R(V1) + 0x20);
                    store_byte(c, R(S1) + 0xe, R(V0));
                    store_byte(c, R(S1) + 7, R(T1));
                    load_byte(c, T0, R(SP) + 0x48);
                    store_half(c, R(S1) - 0xe, R(V1));
                    store_half(c, R(S1) - 0xc, R(S6));
                    store_half(c, R(S1) - 6, R(S0));
                    store_half(c, R(S1) - 4, R(S6));
                    store_half(c, R(S1) + 2, R(V1));
                    store_half(c, R(S1) + 4, R(FP));
                    store_half(c, R(S1) + 0xa, R(S0));
                    store_half(c, R(S1) + 0xc, R(FP));
                    store_byte(c, R(S1) + 0xf, R(T0));
                    load_half(c, T1, R(SP) + 0x18);
                    guest_nop(c);
                    store_half(c, R(S1) - 8, R(T1));
                    load_half(c, T0, R(SP) + 0x20);
                    MEM_W16(R(S1), (u16)R(T0));
                    guest_call(c, 0x80075448, 0x8006d07c);
                    set_reg(c, A0, R(S3));
                    R(A1) = 1;
                    guest_call(c, 0x800753bc, 0x8006d088);
                    load_word(c, T1, R(SP) + 0x10);
                    set_reg(c, A1, R(S3));
                    R(A0) = R(T1) + R(S5);
                    guest_call(c, 0x800752e0, 0x8006d098);
                    set_reg(c, S1, R(S1) + 0x28);
                    set_reg(c, S3, R(S3) + 0x28);
                    set_reg(c, S5, R(S5) + 4);
                    set_reg(c, S4, R(S4) + 1);
                    set_reg(c, V1, R(S0));
                    set_reg(c, S2, R(S2) + 0x20);
                    load_word(c, T0, R(SP) + 0x40);
                    load_word(c, T1, R(SP) + 0x28);
                    set_reg(c, T0, R(T0) + 1);
                    set_reg(c, V0, (s32)R(S4) < (s32)R(T1));
                    columns = R(V0) != 0;
                    MEM_W32(R(SP) + 0x40, R(T0));
                } while (guest_branch(c, columns));
            }
            set_reg(c, S6, R(S6) + 0x20);
            set_reg(c, S7, R(S7) + 0x20);
            load_word(c, T0, R(SP) + 0x38);
            load_word(c, T1, R(SP) + 0x30);
            set_reg(c, T0, R(T0) + 1);
            set_reg(c, V0, (s32)R(T0) < (s32)R(T1));
            rows = R(V0) != 0;
            MEM_W32(R(SP) + 0x38, R(T0));
        } while (guest_branch(c, rows));
    }
    load_word(c, RA, R(SP) + 0x84);
    load_word(c, FP, R(SP) + 0x80);
    for (unsigned reg = S7; reg + 1 > S0; reg--)
        load_word(c, reg, R(SP) + 0x60 + 4 * (reg - S0));
    set_reg(c, SP, R(SP) + 0x88);
    guest_return(c);
    return true;
}

/* --- CD files ------------------------------------------------------------------------------ */

/* --- small wrappers ------------------------------------------------------------------------ */

/* 8006C524(voice a1, volume, volume) with the bank entry's volume at +8. */
bool nc_psx2_8006CA84(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, V0, R(A1) << 16);
    store_word(c, R(SP) + 0x10, R(RA));
    load_signed_half(c, A1, R(A0) + 8);
    set_reg(c, A0, sra(R(V0), 16));
    R(A2) = R(A1);
    guest_call(c, 0x8006c524, 0x8006caa0);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

bool nc_psx2_80065EAC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    guest_call(c, 0x80067358, 0x80065ebc);
    load_word_hi(c, V1, 0x8008ef18);
    guest_nop(c);
    store_word(c, R(GP) + 0x2b4, R(V1));
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Silence the CD audio and forget the current track. */
bool nc_psx2_8006A8E4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, A0, 0);
    store_word(c, R(SP) + 0x10, R(RA));
    R(A1) = 0;
    guest_call(c, 0x8006a89c, 0x8006a8f8);
    store_word(c, R(GP) + 0x418, 0);
    store_word_at(c, 0x8008f1bc, 0);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Start move a1 on the actor a0 unless it is already its current move (+0x398). */
bool nc_psx2_8006D190(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    const bool none = R(A0) == 0;
    MEM_W32(R(SP) + 0x10, R(RA));
    if (!guest_branch(c, none)) {
        load_byte(c, V0, R(A0) + 0x398);
        guest_nop(c);
        const bool same = R(V0) == R(A1);
        R(A1) <<= 16;
        if (!guest_branch(c, same)) {
            set_reg(c, A1, sra(R(A1), 16));
            R(A2) = 0;
            guest_call(c, 0x80043cbc, 0x8006d1b8);
        }
    }
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* The first idle voice of 24 (0x8006bd70 returns 0); with none idle, stop voice 23 and use
 * it. */
bool nc_psx2_8006BD98(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, 0);
    store_word(c, R(SP) + 0x14, R(RA));
    set_reg(c, A0, R(S0) << 16);
    bool again;
    do {
        R(A0) = sra(R(A0), 16);
        guest_call(c, 0x8006bd70, 0x8006bdb4);
        set_reg(c, V0, R(V0) << 16);
        const bool idle = R(V0) == 0;
        R(V0) = R(S0);
        if (guest_branch(c, idle)) {
            guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
            return true;
        }
        set_reg(c, S0, R(S0) + 1);
        set_reg(c, V0, (s32)R(S0) < 0x18);
        again = R(V0) != 0;
        R(A0) = R(S0) << 16;
    } while (guest_branch(c, again));
    set_address(c, A0, 0x800d83ac);
    set_reg(c, A1, 0);
    R(A2) = 0x17;
    guest_call(c, 0x8006bfe8, 0x8006bde4);
    set_reg(c, V0, 0x17);
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}

/* Format message a0 (12-byte table at 0x800818e8) into the buffer at *0x800883a4 and lay out
 * the text record selected by gp+0x190. */
bool nc_psx2_80063C54(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, V1, R(A0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    load_word_hi(c, A0, 0x800883a4);
    set_reg(c, V0, R(V0) << 2);
    store_word(c, R(SP) + 0x10, R(RA));
    store_half_at(c, 0x800883b4, R(V1));
    set_reg(c, AT, guest_hi(0x800818e8));
    set_reg(c, AT, R(AT) + R(V0));
    load_word(c, A2, R(AT) + lo(0x800818e8));
    set_address(c, A1, 0x8008ef80);
    guest_call(c, SPRINTF, 0x80063c98);
    load_word(c, V0, R(GP) + 0x190);
    guest_nop(c);
    set_reg(c, A0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, A0, R(A0) << 2);
    set_address(c, V0, 0x800883c0);
    R(A0) += R(V0);
    guest_call(c, 0x80063548, 0x80063cbc);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Apply the settings' music volume (scaled by the master level, and by the sound effects
 * level in the speaker modes that need it) through 8006A89C. */
bool nc_psx2_8006DB88(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_signed_half(c, V1, R(A0) + 8);
    load_signed_half(c, V0, R(A0) + 0x10);
    guest_nop(c);
    guest_mult(c, R(V1), R(V0));
    set_reg(c, V0, c->lo);
    const bool positive = (s32)R(V0) >= 0;
    R(A1) = sra(R(V0), 7);
    if (!guest_branch(c, positive)) {
        set_reg(c, V0, R(V0) + 0x7f);
        set_reg(c, A1, sra(R(V0), 7));
    }
    load_word(c, V0, R(A0) + 4);
    set_reg(c, V1, 0x03000000);
    set_reg(c, V0, R(V0) & R(V1));
    const bool plain = R(V0) == 0;
    R(V1) = 0x88880000;
    if (!guest_branch(c, plain)) {
        set_reg(c, V0, guest_hi(0x800d7c30));
        load_half(c, V0, 0x800d7c30);
        guest_nop(c);
        set_reg(c, V0, R(V0) >> 1);
        guest_mult(c, R(A1), R(V0));
        set_reg(c, V0, c->lo);
        set_reg(c, V1, R(V1) | 0x8889);
        guest_nop(c);
        guest_mult(c, R(V0), R(V1));
        set_reg(c, A2, c->hi);
        set_reg(c, V1, R(A2) + R(V0));
        set_reg(c, V1, sra(R(V1), 3));
        set_reg(c, V0, sra(R(V0), 31));
        set_reg(c, A1, R(V1) - R(V0));
    }
    R(A0) = R(A1);
    guest_call(c, 0x8006a89c, 0x8006dc0c);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Draw the fade sprite of buffer a0 when a speaker mode needs it. */
bool nc_psx2_8006DDF0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, V1, 0x00010000);
    set_reg(c, V1, 0x00010aa8);
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, A0, R(A0) + R(V1));
    store_word(c, R(SP) + 0x10, R(RA));
    load_word(c, V0, R(V0) + 4);
    set_reg(c, V1, 0x03000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (!guest_branch(c, R(V0) == 0)) {
        load_word_hi(c, A1, 0x8008f098);
        set_reg(c, A2, guest_hi(0x800d7c30));
        load_half(c, A2, 0x800d7c30);
        guest_call(c, 0x8006dcec, 0x8006de34);
    }
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Clear the 320 x 512 frame buffer area to the color (a0, a1, a2) and wait for it. */
bool nc_psx2_8006DE44(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, V1, R(A0) & 0xff);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, V0, 0x140);
    store_half(c, R(SP) + 0x14, R(V0));
    set_reg(c, V0, 0x200);
    store_half(c, R(SP) + 0x16, R(V0));
    set_reg(c, V0, R(A1) & 0xff);
    set_reg(c, A3, R(A2) & 0xff);
    set_reg(c, A1, R(V1));
    set_reg(c, A2, R(V0));
    store_word(c, R(SP) + 0x18, R(RA));
    store_half(c, R(SP) + 0x10, 0);
    MEM_W16(R(SP) + 0x12, 0);
    guest_call(c, 0x80075fe4, 0x8006de80); /* ClearImage */
    R(A0) = 0;
    guest_call(c, 0x80075e50, 0x8006de88); /* DrawSync */
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}

/* Step the fade counter at 0x800d7c30: fading in (flag 0x1000000) up to 30, fading out
 * (0x2000000) down to 0, applying the volume each step; returns 1 when a fade-out ends. */
bool nc_psx2_8006DC1C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_word(c, V1, R(V0) + 4);
    set_reg(c, V0, 0x01000000);
    set_reg(c, V0, R(V1) & R(V0));
    bool idle = R(V0) == 0;
    R(V0) = 0x02000000;
    if (!guest_branch(c, idle)) {
        guest_call(c, 0x8006db88, 0x8006dc44);
        set_address(c, A1, 0x800d7c30);
        load_half(c, A0, R(A1));
        set_reg(c, V0, 0x1e);
        set_reg(c, V1, R(A0) & 0xffff);
        const bool more = R(V1) != R(V0);
        R(V0) = R(A0) + 1;
        if (guest_branch(c, more)) {
            MEM_W16(R(A1), (u16)R(V0));
            guest_branch(c, true); /* j and its delay slot */
            set_reg(c, V0, 0);
            guest_leave_ra(c, 0x18, 0x10);
            return true;
        }
        set_reg(c, A1, 0xfeff0000);
        load_word(c, A0, R(GP) + 0x244);
        set_reg(c, A1, 0xfeffffff);
        load_word(c, V1, R(A0) + 4);
        R(V0) = 0;
        guest_branch(c, true); /* j and its delay slot */
    } else {
        set_reg(c, V0, R(V1) & R(V0));
        idle = R(V0) == 0;
        R(V0) = 0;
        if (guest_branch(c, idle)) {
            guest_leave_ra(c, 0x18, 0x10);
            return true;
        }
        guest_call(c, 0x8006db88, 0x8006dc94);
        set_address(c, V1, 0x800d7c30);
        load_half(c, V0, R(V1));
        guest_nop(c);
        const bool more = R(V0) != 0;
        R(V0) -= 1;
        if (guest_branch(c, more)) {
            store_half(c, R(V1), R(V0));
            set_reg(c, V0, 0);
            guest_leave_ra(c, 0x18, 0x10);
            return true;
        }
        set_reg(c, A1, 0xfdff0000);
        load_word(c, A0, R(GP) + 0x244);
        set_reg(c, A1, 0xfdffffff);
        load_word(c, V1, R(A0) + 4);
        set_reg(c, V0, 1);
        store_word_at(c, 0x8008ef30, 0);
    }
    set_reg(c, V1, R(V1) & R(A1));
    MEM_W32(R(A0) + 4, R(V1));
    guest_branch(c, true); /* j and its delay slot */
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Update voice a0 of the 24 at 0x800d81e0 (20 bytes each: entry, owner, state at +0xc, start
 * time at +0x10): start a pending one, retire a finished one, and stop a looping sound after
 * 10000 frames. 1 while the voice stays busy. */
bool nc_psx2_8006CAB0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    set_reg(c, A0, R(A0) << 16);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, sra(R(A0), 16));
    set_reg(c, V0, R(S1) << 2);
    set_reg(c, V0, R(V0) + R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(V0) << 2);
    store_word(c, R(SP) + 0x18, R(RA));
    set_reg(c, AT, guest_hi(0x800d81ec));
    set_reg(c, AT, R(AT) + R(S0));
    load_signed_half(c, V1, R(AT) + lo(0x800d81ec));
    set_reg(c, V0, 0xff);
    bool pending = R(V1) == R(V0);
    R(A1) = 1;
    if (!guest_branch(c, !pending)) {
        set_address(c, A0, 0x800d81e0);
        set_reg(c, A0, R(S0) + R(A0));
        R(A2) = R(S1);
        guest_call(c, 0x8006bfe8, 0x8006cb00);
        R(V0) = 1;
        guest_branch(c, true); /* j and its delay slot */
        goto out;
    }
    {
        const bool active = R(V1) != 0;
        R(A0) = 1;
        if (!guest_branch(c, active)) {
            R(V0) = 0;
            guest_branch(c, true); /* j and its delay slot */
            goto out;
        }
    }
    R(A0) <<= R(S1) & 31;
    guest_call(c, 0x8007d08c, 0x8006cb20); /* SpuGetKeyStatus */
    set_reg(c, V1, R(V0));
    {
        const bool off = R(V1) == 0;
        R(V0) = 3;
        if (guest_branch(c, off) || !guest_branch(c, R(V1) != R(V0))) {
            set_reg(c, AT, guest_hi(0x800d81ec));
            set_reg(c, AT, R(AT) + R(S0));
            store_half(c, R(AT) + lo(0x800d81ec), 0);
            R(V0) = 0;
            guest_branch(c, true); /* j and its delay slot */
            goto out;
        }
    }
    load_word_hi(c, V0, 0x8008ef10);
    set_reg(c, AT, guest_hi(0x800d81f0));
    set_reg(c, AT, R(AT) + R(S0));
    load_word(c, V1, R(AT) + lo(0x800d81f0));
    guest_nop(c);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, V0, (s32)R(V0) < 0x2711);
    {
        const bool recent = R(V0) != 0;
        R(V0) = 1;
        if (guest_branch(c, recent))
            goto out;
    }
    set_reg(c, AT, guest_hi(0x800d81e0));
    set_reg(c, AT, R(AT) + R(S0));
    load_word(c, V0, R(AT) + lo(0x800d81e0));
    guest_nop(c);
    load_half(c, V0, R(V0) + 8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 2);
    {
        const bool kept = R(V0) != 0;
        R(V0) = 1;
        if (guest_branch(c, kept))
            goto out;
    }
    set_address(c, A0, 0x800d81e0);
    set_reg(c, A0, R(S0) + R(A0));
    set_reg(c, A1, 0);
    R(A2) = R(S1);
    guest_call(c, 0x8006bfe8, 0x8006cbac);
    set_reg(c, V0, 0);
out:
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* --- settings ------------------------------------------------------------------------------ */

/* Stop the voices playing sound a1 (for the actor a0, or any actor when a0 is 0), when the
 * sound loops (flags 1 and 2 in its 12-byte entry at 0x80091940). */
bool nc_psx2_8006C02C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x24, R(RA));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    const bool none = R(A1) == 0;
    MEM_W32(R(SP) + 0x10, R(S0));
    if (guest_branch(c, none))
        goto out;
    set_reg(c, V0, R(A1) - 1);
    set_reg(c, V1, R(V0) << 1);
    set_reg(c, V1, R(V1) + R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, AT, guest_hi(0x8009194c));
    set_reg(c, AT, R(AT) + R(V1));
    load_half(c, V1, R(AT) + lo(0x8009194c));
    guest_nop(c);
    set_reg(c, V0, R(V1) & 1);
    {
        const bool once = R(V0) == 0;
        R(V0) = R(V1) & 2;
        if (guest_branch(c, once))
            goto out;
        const bool global = R(V0) == 0;
        R(S1) = 0;
        if (guest_branch(c, global))
            goto out;
    }
    set_reg(c, V0, R(A1) << 1);
    set_reg(c, V0, R(V0) + R(A1));
    set_reg(c, V0, R(V0) << 2);
    set_address(c, V1, 0x80091938);
    set_reg(c, S4, R(V0) + R(V1));
    set_reg(c, S2, 0);
    for (;;) {
        set_reg(c, V0, R(S1) << 16);
        set_reg(c, S0, sra(R(V0), 16));
        R(A0) = R(S0);
        guest_call(c, 0x8006bd70, 0x8006c0b0);
        set_reg(c, V0, R(V0) << 16);
        bool skip = guest_branch(c, R(V0) == 0);
        if (!skip) {
            set_address(c, V0, 0x800d81e0);
            set_reg(c, A0, R(S2) + R(V0));
            load_word(c, V1, R(A0));
            guest_nop(c);
            skip = guest_branch(c, R(V1) == 0);
        }
        if (!skip) {
            load_half(c, V0, R(V1) + 8);
            guest_nop(c);
            set_reg(c, V0, R(V0) & 2);
            skip = guest_branch(c, R(V0) == 0) || guest_branch(c, R(V1) != R(S4));
        }
        bool counted = false;
        if (!skip) {
            bool stop = guest_branch(c, R(S3) == 0);
            if (!stop) {
                load_word(c, V0, R(A0) + 4);
                guest_nop(c);
                const bool other = R(V0) != R(S3);
                R(S1) += 1;
                if (guest_branch(c, other))
                    counted = true;
                else
                    stop = true;
            }
            if (stop) {
                store_half(c, R(A0) + 0xc, 0);
                set_reg(c, A1, 0);
                R(A2) = R(S0);
                guest_call(c, 0x8006bfe8, 0x8006c11c);
                guest_branch(c, true); /* j to the epilogue, nop delay slot */
                goto out;
            }
        }
        if (!counted)
            set_reg(c, S1, R(S1) + 1);
        set_reg(c, V0, (s32)R(S1) < 0x18);
        const bool again = R(V0) != 0;
        R(S2) += 0x14;
        if (!guest_branch(c, again))
            break;
    }
out:
    guest_leave(c, 0x28, 0x24, 16, 20, 0x10);
    return true;
}

/* Leave pause (flag 0x40): wait for drawing and two VBlanks, clear the flag in both settings
 * words, shift the eight timers at 0x800cc030.. by the time spent paused and resume. */
bool nc_psx2_8006EBC4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(RA));
    load_word(c, V0, R(V0));
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x40);
    if (!guest_branch(c, R(V0) == 0)) {
        R(A0) = 0;
        guest_call(c, 0x80075e50, 0x8006ebec); /* DrawSync */
        R(A0) = 2;
        guest_call(c, 0x80073fd4, 0x8006ebf4); /* VSync */
        load_word(c, A0, R(GP) + 0x244);
        set_reg(c, A1, (u32)-0x41);
        load_word(c, V0, R(A0));
        load_word(c, V1, R(A0) + 4);
        set_reg(c, V0, R(V0) & R(A1));
        set_reg(c, V1, R(V1) & R(A1));
        store_word(c, R(A0), R(V0));
        load_word_hi(c, V0, 0x8008ef18);
        load_word_hi(c, A1, 0x8008ef10);
        set_address(c, A2, 0x800cc038);
        store_word(c, R(A0) + 4, R(V1));
        store_word_at(c, 0x800cc02c, R(V0));
        load_word_hi(c, V0, 0x800cc030);
        load_word_hi(c, A0, 0x800ce9c4);
        set_reg(c, A1, R(A1) - R(V0));
        load_word(c, V0, R(A2));
        load_word_hi(c, V1, 0x800cc034);
        set_reg(c, V0, R(V0) + R(A1));
        store_word(c, R(A2), R(V0));
        load_word_hi(c, V0, 0x800cc040);
        set_reg(c, V1, R(V1) + R(A1));
        store_word_at(c, 0x800cc034, R(V1));
        load_word_hi(c, V1, 0x800cc03c);
        set_reg(c, V0, R(V0) + R(A1));
        store_word_at(c, 0x800cc040, R(V0));
        load_word_hi(c, V0, 0x800cc044);
        set_reg(c, V1, R(V1) + R(A1));
        store_word_at(c, 0x800cc03c, R(V1));
        load_word_hi(c, V1, 0x800cc04c);
        set_reg(c, V0, R(V0) + R(A1));
        store_word_at(c, 0x800cc044, R(V0));
        load_word_hi(c, V0, 0x800cc048);
        set_reg(c, V1, R(V1) + R(A1));
        store_word_at(c, 0x800cc04c, R(V1));
        load_word_hi(c, V1, 0x800cc050);
        set_reg(c, V0, R(V0) + R(A1));
        set_reg(c, V1, R(V1) + R(A1));
        store_word_at(c, 0x800cc048, R(V0));
        store_word_at(c, 0x800cc050, R(V1));
        guest_call(c, 0x800399cc, 0x8006ece8);
    }
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}

/* --- level loading ------------------------------------------------------------------------- */

/* Knock the actor a0 down unless it already is (flag 0x1000000 at +0x2cc): clear its flag
 * 0x80000, start move 5 when it is not airborne, and play its fall sound. */
bool nc_psx2_8006F548(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    load_word(c, V0, R(S0) + 0x2cc);
    set_reg(c, S1, 0x01000000);
    set_reg(c, V0, R(V0) & R(S1));
    const bool down = R(V0) != 0;
    R(V1) = 0xfff70000;
    if (!guest_branch(c, down)) {
        load_word(c, V0, R(S0) + 0x2d0);
        set_reg(c, V1, 0xfff7ffff);
        set_reg(c, V0, R(V0) & R(V1));
        store_word(c, R(S0) + 0x2d0, R(V0));
        load_word(c, V0, R(S0) + 0x2c8);
        set_reg(c, V1, 0x40000000);
        set_reg(c, V0, R(V0) & R(V1));
        const bool airborne = R(V0) != 0;
        R(A1) = 0x2fff;
        if (!guest_branch(c, airborne)) {
            set_reg(c, A1, 5);
            R(A2) = 0;
            guest_call(c, 0x80043cbc, 0x8006f5a0);
            store_half(c, R(S0) + 0x35a, 0);
            set_reg(c, A1, 0x2fff);
        }
        load_word(c, V0, R(S0) + 0x2cc);
        load_byte(c, V1, R(S0) + 0x388);
        set_reg(c, V0, R(V0) | R(S1));
        set_reg(c, V1, R(V1) << 3);
        store_word(c, R(S0) + 0x2cc, R(V0));
        set_reg(c, AT, guest_hi(0x800d4a82));
        set_reg(c, AT, R(AT) + R(V1));
        load_byte(c, V0, R(AT) + lo(0x800d4a82));
        set_reg(c, A2, 2);
        store_byte(c, R(S0) + 0x39f, R(V0));
        set_reg(c, A0, guest_hi(0x800d7c68));
        load_signed_half(c, A0, 0x800d7c68);
        R(A3) = 0;
        guest_call(c, 0x8006c2e4, 0x8006f5e0);
    }
    guest_leave(c, 0x28, 0x20, 16, 17, 0x18);
    return true;
}

/* Play sound a0 at the actor a3 (a2 selects its position fields) with pitch a1 at the
 * default volume, unless 8006C158 refuses it. Its twin 8006C39C takes the volume from a1 and
 * the actor from the stack. */
static bool play_sound(CPUState *c, bool given_volume) {
    if (c->budget <= 1)
        return false;
    const u32 entry = given_volume ? 0x8006c39c : 0x8006c2e4;
    const unsigned actor = given_volume ? S3 : S2;
    if (given_volume) {
        set_reg(c, SP, R(SP) - 0x30);
        store_word(c, R(SP) + 0x24, R(S3));
        load_word(c, S3, R(SP) + 0x40);
        store_word(c, R(SP) + 0x18, R(S0));
        set_reg(c, S0, R(A0));
        store_word(c, R(SP) + 0x28, R(S4));
        set_reg(c, S4, R(A2));
        store_word(c, R(SP) + 0x20, R(S2));
        set_reg(c, S2, R(A1));
    } else {
        set_reg(c, SP, R(SP) - 0x30);
        store_word(c, R(SP) + 0x18, R(S0));
        set_reg(c, S0, R(A0));
        store_word(c, R(SP) + 0x24, R(S3));
        set_reg(c, S3, R(A1));
        store_word(c, R(SP) + 0x20, R(S2));
        set_reg(c, S2, R(A3));
    }
    store_word(c, R(SP) + 0x28 + (given_volume ? 4 : 0), R(RA));
    const bool none = R(S0) == 0;
    MEM_W32(R(SP) + 0x1c, R(S1));
    if (!guest_branch(c, none)) {
        set_reg(c, V0, R(S0) - 1);
        set_reg(c, V1, R(V0) << 1);
        set_reg(c, V1, R(V1) + R(V0));
        set_reg(c, V1, R(V1) << 2);
        set_reg(c, AT, guest_hi(0x8009194c));
        set_reg(c, AT, R(AT) + R(V1));
        load_half(c, V0, R(AT) + lo(0x8009194c));
        guest_nop(c);
        set_reg(c, V0, R(V0) & 1);
        const bool unused = R(V0) == 0;
        R(V0) = R(given_volume ? A3 : A2) << 16;
        if (!guest_branch(c, unused)) {
            set_reg(c, S1, sra(R(V0), 16));
            set_reg(c, A1, R(S1));
            R(A2) = R(actor);
            guest_call(c, 0x8006c158, entry + (given_volume ? 0x6c : 0x64));
            const bool refused = R(V0) != 0;
            R(A0) = R(S0) << 1;
            if (!guest_branch(c, refused)) {
                store_word(c, R(SP) + 0x10, R(actor));
                set_reg(c, A0, R(A0) + R(S0));
                set_reg(c, A0, R(A0) << 2);
                set_address(c, V0, 0x80091938);
                set_reg(c, A0, R(A0) + R(V0));
                if (given_volume)
                    set_reg(c, A1, R(S2) & 0xffff);
                else
                    set_reg(c, A1, 0x400);
                set_reg(c, A2, R(given_volume ? S4 : S3) << 16);
                set_reg(c, A2, sra(R(A2), 16));
                R(A3) = R(S1);
                guest_call(c, 0x8006c460, entry + (given_volume ? 0xa0 : 0x98));
            }
        }
    }
    if (given_volume)
        guest_leave(c, 0x30, 0x2c, 16, 20, 0x18);
    else
        guest_leave(c, 0x30, 0x28, 16, 19, 0x18);
    return true;
}

bool nc_psx2_8006C2E4(CPUState *c) {
    return play_sound(c, false);
}

bool nc_psx2_8006C39C(CPUState *c) {
    return play_sound(c, true);
}

/* Start the sound entry a0 on a free voice with volume a1 (0x2e7 for entries flagged 0x10),
 * pitch a2 and pan a3 for the actor on the stack, stamping it with the frame counter. */
bool nc_psx2_8006C460(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x24, R(S5));
    load_word(c, S5, R(SP) + 0x40);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x20, R(S4));
    set_reg(c, S4, R(A2));
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(A3));
    store_word(c, R(SP) + 0x28, R(RA));
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x8006bd98, 0x8006c498);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, A1, sra(R(V0), 16));
    set_reg(c, V1, R(A1) << 2);
    set_reg(c, V1, R(V1) + R(A1));
    set_reg(c, V1, R(V1) << 2);
    set_address(c, A0, 0x800d81e0);
    load_half(c, V0, R(S2) + 8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x10);
    const bool plain = R(V0) == 0;
    R(S0) = R(V1) + R(A0);
    if (!guest_branch(c, plain))
        set_reg(c, S1, 0x2e7);
    load_word_hi(c, V0, 0x8008ef10);
    set_reg(c, A0, R(S0));
    store_half(c, R(S0) + 0xa, R(S1));
    store_half(c, R(S0) + 0xe, R(S3));
    store_word(c, R(S0) + 4, R(S5));
    store_half(c, R(S0) + 8, R(S4));
    store_word(c, R(S0), R(S2));
    MEM_W32(R(S0) + 0x10, R(V0));
    guest_call(c, 0x8006bf70, 0x8006c4f4);
    set_reg(c, V0, 0xff);
    store_half(c, R(S0) + 0xc, R(V0));
    guest_leave(c, 0x30, 0x28, 16, 21, 0x10);
    return true;
}

/* Run the menu a1 for the input bits a2: show it (1), draw it (2), move the selection up (4)
 * or down (8) with a click sound, and pass the other bits to 80063CCC. */
bool nc_psx2_80063B70(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A2));
    set_reg(c, V0, R(S0) & 1);
    bool skip = R(V0) == 0;
    MEM_W32(R(SP) + 0x1c, R(RA));
    if (!guest_branch(c, skip)) {
        R(A0) = R(S1);
        guest_call(c, 0x80063548, 0x80063ba0);
    }
    set_reg(c, V0, R(S0) & 2);
    skip = R(V0) == 0;
    R(A0) = R(S2);
    if (!guest_branch(c, skip)) {
        R(A1) = R(S1);
        guest_call(c, 0x80064f28, 0x80063bb4);
    }
    set_reg(c, V0, R(S0) & 4);
    skip = R(V0) == 0;
    R(A0) = R(S1);
    bool moved = false, tail_checked = false;
    if (!guest_branch(c, skip)) {
        R(A1) = 4;
        guest_call(c, 0x80064de8, 0x80063bc8);
        moved = guest_branch(c, R(V0) != 0);
    }
    if (!moved) {
        set_reg(c, V0, R(S0) & 8);
        skip = R(V0) == 0;
        R(A0) = R(S1);
        if (guest_branch(c, skip)) {
            set_reg(c, V0, R(S0) & 0xffc);
        } else {
            R(A1) = 8;
            guest_call(c, 0x80064de8, 0x80063be4);
            const bool stayed = R(V0) == 0;
            R(V0) = R(S0) & 0xffc;
            moved = !guest_branch(c, stayed);
        }
        tail_checked = !moved;
    }
    if (moved) {
        set_reg(c, A0, guest_hi(0x800d7c6e));
        load_signed_half(c, A0, 0x800d7c6e);
        set_reg(c, A1, 0x2fff);
        set_reg(c, A2, 2);
        R(A3) = 0;
        guest_call(c, 0x8006c2e4, 0x80063c04);
        guest_branch(c, true); /* j to the epilogue, nop delay slot */
    } else if (tail_checked) {
        const bool none = R(V0) == 0;
        R(A0) = R(S1);
        if (!guest_branch(c, none)) {
            R(A1) = R(S0);
            guest_call(c, 0x80063ccc, 0x80063c20);
        }
    }
    guest_leave(c, 0x20, 0x1c, 16, 18, 0x10);
    return true;
}

/* Update the 24 voices; the first looping one still busy is stopped and the scan ends.
 * Otherwise clear the settings' flag 0x100. */
bool nc_psx2_8006CC08(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, 0);
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, V0, R(S1) << 16);
    for (;;) {
        set_reg(c, S0, sra(R(V0), 16));
        R(A0) = R(S0);
        guest_call(c, 0x8006cab0, 0x8006cc2c);
        set_reg(c, V0, R(V0) << 16);
        bool idle = R(V0) == 0;
        R(V0) = R(S1) + 1;
        if (!guest_branch(c, idle)) {
            set_reg(c, V0, R(S0) << 2);
            set_reg(c, V0, R(V0) + R(S0));
            set_reg(c, V1, R(V0) << 2);
            set_reg(c, AT, guest_hi(0x800d81e0));
            set_reg(c, AT, R(AT) + R(V1));
            load_word(c, V0, R(AT) + lo(0x800d81e0));
            guest_nop(c);
            load_half(c, V0, R(V0) + 8);
            guest_nop(c);
            set_reg(c, V0, R(V0) & 2);
            idle = R(V0) == 0;
            R(V0) = R(S1) + 1;
            if (!guest_branch(c, idle)) {
                set_reg(c, AT, guest_hi(0x800d81ec));
                set_reg(c, AT, R(AT) + R(V1));
                store_half(c, R(AT) + lo(0x800d81ec), 0);
                set_address(c, A0, 0x800d81e0);
                set_reg(c, A0, R(V1) + R(A0));
                set_reg(c, A1, 0);
                R(A2) = R(S0);
                guest_call(c, 0x8006bfe8, 0x8006cc8c);
                guest_branch(c, true); /* j to the epilogue, nop delay slot */
                guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
                return true;
            }
        }
        set_reg(c, S1, R(V0));
        set_reg(c, V0, R(V0) << 16);
        set_reg(c, V0, sra(R(V0), 16));
        set_reg(c, V0, (s32)R(V0) < 0x18);
        const bool again = R(V0) != 0;
        R(V0) = R(S1) << 16;
        if (!guest_branch(c, again))
            break;
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(V0) + 4);
    set_reg(c, A0, (u32)-0x101);
    set_reg(c, V1, R(V1) & R(A0));
    store_word(c, R(V0) + 4, R(V1));
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* Enter pause when nothing forbids it: switch to the pause ordering table at gp+0x2d0, show
 * the pause text and flag the settings, then freeze the actors and stamp the time. */
bool nc_psx2_8006EAE8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    load_word(c, A0, R(GP) + 0x2d0);
    store_word(c, R(SP) + 0x10, R(RA));
    set_reg(c, V1, 0xc0000000);
    load_word(c, A1, R(GP) + 0x244);
    set_reg(c, V1, 0xc0009840);
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    const bool blocked = R(V0) != 0;
    R(A3) = R(A0) + 0x80;
    if (!guest_branch(c, blocked)) {
        load_word(c, A2, R(A1) + 4);
        guest_nop(c);
        set_reg(c, V0, R(A2) & 0x40);
        if (!guest_branch(c, R(V0) != 0)) {
            const bool none = R(A0) == 0;
            R(V0) = 0xffbf0000;
            if (!guest_branch(c, none)) {
                set_reg(c, V0, 0xffbfffff);
                set_reg(c, V1, 0x00ff0000);
                set_reg(c, V1, 0x00ffffff);
                set_reg(c, V0, R(A2) & R(V0));
                set_reg(c, V1, R(A3) & R(V1));
                store_word(c, R(A1) + 4, R(V0));
                store_word(c, R(A0) + 0x84, R(V1));
                set_reg(c, V1, 1);
                store_word(c, R(GP) + 0x36c, R(A0));
                set_address(c, A0, 0x800883cc);
                load_word_hi(c, V0, 0x8008ef2c);
                store_word_at(c, 0x8008ef30, R(V1));
                set_reg(c, V0, R(V0) | 8);
                store_word_at(c, 0x8008ef2c, R(V0));
                R(A1) = 0x10;
                guest_call(c, 0x80063058, 0x8006eb80);
                load_word(c, A0, R(GP) + 0x244);
                guest_nop(c);
                load_word(c, V0, R(A0) + 4);
                load_word(c, V1, R(A0));
                set_reg(c, V0, R(V0) | 0x100);
                set_reg(c, V1, R(V1) | 0x40);
                store_word(c, R(A0) + 4, R(V0));
                MEM_W32(R(A0), R(V1));
                guest_call(c, 0x8006ea1c, 0x8006eba4);
                load_word_hi(c, V0, 0x8008ef10);
                store_word_at(c, 0x800cc030, R(V0));
            }
        }
    }
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Update the 24 voices, stopping looping ones first when flag 0x100 asks, and move each busy
 * voice through its effect (0: 8006C6F0, 1: 8006C8E4, 2: 8006CA84). */
bool nc_psx2_8006CCDC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x1c, R(RA));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, V0, R(V0) + 4);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x100);
    const bool keep = R(V0) == 0;
    R(S2) = 0;
    if (!guest_branch(c, keep))
        guest_call(c, 0x8006cc08, 0x8006cd10);
    set_reg(c, V0, R(S2) << 16);
    bool again;
    do {
        set_reg(c, S1, sra(R(V0), 16));
        set_reg(c, A0, R(S1));
        set_reg(c, V0, R(S1) << 2);
        set_reg(c, V0, R(V0) + R(S1));
        set_reg(c, V0, R(V0) << 2);
        set_address(c, V1, 0x800d81e0);
        R(S0) = R(V0) + R(V1);
        guest_call(c, 0x8006cab0, 0x8006cd38);
        set_reg(c, V0, R(V0) << 16);
        const bool idle = R(V0) == 0;
        R(V0) = R(S2) + 1;
        if (!guest_branch(c, idle)) {
            load_signed_half(c, V1, R(S0) + 0xe);
            set_reg(c, V0, 1);
            const bool effect1 = R(V1) == R(V0);
            R(V0) = (s32)R(V1) < 2;
            if (guest_branch(c, effect1)) {
                set_reg(c, A0, R(S0));
                R(A1) = R(S1);
                guest_call(c, 0x8006c8e4, 0x8006cd9c);
                R(V0) = R(S2) + 1;
                guest_branch(c, true); /* j and its delay slot */
            } else if (!guest_branch(c, R(V0) == 0)) {
                const bool effect0 = R(V1) == 0;
                R(A0) = R(S0);
                if (guest_branch(c, effect0)) {
                    R(A1) = R(S1);
                    guest_call(c, 0x8006c6f0, 0x8006cd88);
                }
                R(V0) = R(S2) + 1;
                guest_branch(c, true); /* j and its delay slot */
            } else {
                set_reg(c, V0, 2);
                const bool effect2 = R(V1) == R(V0);
                R(A0) = R(S0);
                if (guest_branch(c, effect2)) {
                    R(A1) = R(S1);
                    guest_call(c, 0x8006ca84, 0x8006cdac);
                    set_reg(c, V0, R(S2) + 1);
                } else {
                    R(V0) = R(S2) + 1;
                    guest_branch(c, true); /* j and its delay slot */
                }
            }
        }
        set_reg(c, S2, R(V0));
        set_reg(c, V0, R(V0) << 16);
        set_reg(c, V0, sra(R(V0), 16));
        set_reg(c, V0, (s32)R(V0) < 0x18);
        again = R(V0) != 0;
        R(V0) = R(S2) << 16;
    } while (guest_branch(c, again));
    guest_leave(c, 0x20, 0x1c, 16, 18, 0x10);
    return true;
}

/* Make the actor a0 fire at the player from its first idle weapon slot (4 or 5): aim at the
 * player, spawn the projectile and flash it. The projectile, or 0. */
bool nc_psx2_8006F5F8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x34, R(RA));
    store_word(c, R(SP) + 0x30, R(S4));
    store_word(c, R(SP) + 0x2c, R(S3));
    store_word(c, R(SP) + 0x28, R(S2));
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S3, 0);
    load_word_hi(c, S4, 0x800ce9c4);
    set_reg(c, V0, 4);
    store_byte(c, R(SP) + 0x10, R(V0));
    set_reg(c, V0, 5);
    store_byte(c, R(SP) + 0x11, R(V0));
    set_reg(c, V0, R(SP) + R(S3));
    bool again;
    do {
        load_byte(c, S2, R(V0) + 0x10);
        guest_nop(c);
        set_reg(c, V0, R(S2) << 1);
        set_reg(c, V0, R(V0) + R(S1));
        load_half(c, V0, R(V0) + 0x10c);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x1f00);
        const bool busy = R(V0) != 0;
        R(V0) = R(S2) << 2;
        if (guest_branch(c, busy))
            goto next;
        set_reg(c, V0, R(V0) + R(S1));
        load_word(c, S0, R(V0) + 0x4c);
        guest_nop(c);
        if (guest_branch(c, R(S0) == 0))
            goto next;
        load_word(c, V0, R(S0) + 0x3c);
        guest_nop(c);
        if (guest_branch(c, R(V0) == 0))
            goto next;
        load_word(c, A0, R(S1) + 0x27c);
        load_word(c, V0, R(S4) + 0x27c);
        load_word(c, A1, R(S1) + 0x284);
        set_reg(c, A0, R(A0) - R(V0));
        load_word(c, V0, R(S4) + 0x284);
        set_reg(c, A0, sra(R(A0), 8));
        set_reg(c, A1, R(A1) - R(V0));
        R(A1) = sra(R(A1), 8);
        guest_call(c, 0x80047684, 0x8006f6a4);
        set_reg(c, A0, R(S1));
        set_reg(c, A2, R(V0));
        load_word(c, A1, R(S0) + 0x3c);
        R(A3) = 4;
        guest_call(c, 0x8005f2bc, 0x8006f6b8);
        set_reg(c, A0, R(S1));
        set_reg(c, A2, R(S2));
        load_word(c, A1, R(S0) + 0x3c);
        R(A3) = 0;
        guest_call(c, 0x80051c40, 0x8006f6cc);
        set_reg(c, S0, R(V0));
        {
            const bool failed = R(S0) == 0;
            R(A0) = R(S1);
            if (guest_branch(c, failed))
                goto next;
        }
        set_reg(c, A1, 1);
        R(A2) = R(SP) + 0x18;
        guest_call(c, 0x80051adc, 0x8006f6e4);
        if (!guest_branch(c, R(V0) == 0)) {
            load_byte(c, V0, R(V0) + 3);
            guest_nop(c);
            const bool dark = R(V0) == 0;
            R(A0) = R(S1);
            if (!guest_branch(c, dark)) {
                set_reg(c, A1, 0x11);
                set_reg(c, A2, 0x00800000);
                set_reg(c, A2, 0x00808080);
                R(A3) = R(V0) - 1;
                guest_call(c, 0x80058b9c, 0x8006f710);
            }
        }
        R(V0) = R(S0);
        guest_branch(c, true); /* j and its delay slot */
        guest_leave(c, 0x38, 0x34, 16, 20, 0x20);
        return true;
    next:
        set_reg(c, S3, R(S3) + 1);
        set_reg(c, V0, (s32)R(S3) < 2);
        again = R(V0) != 0;
        R(V0) = R(SP) + R(S3);
    } while (guest_branch(c, again));
    set_reg(c, V0, 0);
    guest_leave(c, 0x38, 0x34, 16, 20, 0x20);
    return true;
}

/* Show the level's objective (15 entries of 20 bytes at 0x80088870 keyed by level) once,
 * unless paused or otherwise busy: copy its two strings into the text records at
 * 0x80088334 and sound the chime. */
bool nc_psx2_800694CC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    set_address(c, A1, 0x80088870);
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, V0, 0xc0000000);
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, A0, R(V1));
    set_reg(c, V0, 0xc0009840);
    set_reg(c, V0, R(A0) & R(V0));
    bool busy = R(V0) != 0;
    R(V0) = 0x03000000;
    if (guest_branch(c, busy))
        goto out;
    load_word(c, V1, R(V1) + 4);
    set_reg(c, V0, 0x03000040);
    set_reg(c, V0, R(V1) & R(V0));
    busy = R(V0) != 0;
    R(V0) = 0x08020000;
    if (guest_branch(c, busy))
        goto out;
    set_reg(c, V0, 0x08021000);
    set_reg(c, V0, R(V1) & R(V0));
    busy = R(V0) != 0;
    R(V0) = R(A0) & 0x30;
    if (guest_branch(c, busy) || guest_branch(c, R(V0) != 0))
        goto out;
    set_reg(c, V0, guest_hi(0x800cc016));
    load_signed_half(c, V0, 0x800cc016);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 0x1e);
    if (!guest_branch(c, R(V0) == 0)) {
        set_reg(c, V0, guest_hi(0x800cc014));
        load_signed_half(c, V0, 0x800cc014);
        guest_nop(c);
        if (guest_branch(c, R(V0) == 0))
            goto out;
    }
    set_reg(c, V0, guest_hi(0x800cbff8));
    load_half(c, V0, 0x800cbff8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x80);
    busy = R(V0) != 0;
    R(A0) = 0;
    if (guest_branch(c, busy))
        goto out;
    set_address(c, A2, 0x800d7c20);
    set_address(c, S1, 0x80088334);
    set_reg(c, S2, 0xa4);
    set_reg(c, S3, 0xba);
    set_reg(c, S0, R(A1) + 0x10);
    bool again;
    do {
        load_signed_half(c, V1, R(A1));
        load_signed_half(c, V0, R(A2));
        guest_nop(c);
        if (!guest_branch(c, R(V1) != R(V0))) {
            load_signed_half(c, V0, R(A2) + 2);
            guest_nop(c);
            const bool second = guest_branch(c, R(V0) != 0);
            load_word(c, A0, R(S1));
            load_word(c, A1, R(S0) + (second ? (u32)-4 : (u32)-0xc));
            guest_call(c, STRCPY, second ? 0x800695e8 : 0x800695c8);
            load_word(c, A0, R(S1) + 0x1c);
            load_word(c, A1, R(S0) + (second ? 0 : (u32)-8));
            if (!second)
                guest_branch(c, true); /* j and its nop delay slot */
            guest_call(c, STRCPY, 0x800695f8);
            store_half(c, R(S1) + 8, R(S2));
            store_half(c, R(S1) + 0x24, R(S3));
            R(A0) = 0x22;
            guest_call(c, 0x800632e0, 0x80069608);
            guest_branch(c, true); /* j and its nop delay slot */
            break;
        }
        set_reg(c, A0, R(A0) + 1);
        set_reg(c, S0, R(S0) + 0x14);
        set_reg(c, V0, (s32)R(A0) < 0xf);
        again = R(V0) != 0;
        R(A1) += 0x14;
    } while (guest_branch(c, again));
    set_address(c, V1, 0x800cbff8);
    load_half(c, V0, R(V1));
    guest_nop(c);
    set_reg(c, V0, R(V0) | 0x80);
    store_half(c, R(V1), R(V0));
out:
    guest_leave(c, 0x28, 0x20, 16, 19, 0x10);
    return true;
}

/* Pan and attenuate the positional voice a0 (index a1) from its actor's position relative to
 * the listener; looping sounds out of range (2400) are stopped. */
bool nc_psx2_8006C8E4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x1c, R(S3));
    set_reg(c, S3, R(A0));
    store_word(c, R(SP) + 0x24, R(RA));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, A2, R(S3) + 4);
    set_reg(c, V0, guest_hi(0x800d7630));
    load_signed_half(c, V0, 0x800d7630);
    load_signed_half(c, V1, R(A2) + 0x18);
    set_reg(c, S4, R(A1));
    set_reg(c, S2, R(V1) - R(V0));
    load_signed_half(c, V1, R(A2) + 0x1c);
    set_reg(c, V0, guest_hi(0x800d7634));
    load_signed_half(c, V0, 0x800d7634);
    set_reg(c, A0, R(S2));
    set_reg(c, S1, R(V1) + R(V0));
    R(A1) = R(S1);
    guest_call(c, 0x80047684, 0x8006c938); /* ratan2 */
    set_reg(c, V1, guest_hi(0x800d763a));
    load_signed_half(c, V1, 0x800d763a);
    guest_nop(c);
    set_reg(c, V1, R(V1) - 0x400);
    set_reg(c, S0, R(V0) - R(V1));
    set_reg(c, S0, R(S0) & 0xfff);
    set_reg(c, V0, (s32)R(S0) < -0x7ff);
    bool below = R(V0) != 0;
    R(V0) = (s32)R(S0) < 0x7ff;
    bool checked = false;
    if (!guest_branch(c, !below)) {
        R(S0) += 0x1000;
        guest_branch(c, true); /* j and its delay slot */
    } else {
        const bool inside = R(V0) != 0;
        R(V0) = (s32)R(S0) < 0x801;
        if (guest_branch(c, inside))
            checked = true;
        else
            set_reg(c, S0, R(S0) - 0x1000);
    }
    if (!checked)
        set_reg(c, V0, (s32)R(S0) < 0x801);
    {
        const bool front = R(V0) != 0;
        R(V0) = 0x1000;
        if (!guest_branch(c, front)) {
            R(S0) = R(V0) - R(S0);
            guest_branch(c, true); /* j and its delay slot */
            nc_mult(c, R(S2), R(S2));
            NC_POLL(c, NC_INSN_CYCLES);
        } else {
            const bool positive = (s32)R(S0) >= 0;
            nc_mult(c, R(S2), R(S2));
            if (!guest_branch(c, positive)) {
                set_reg(c, S0, -R(S0));
                nc_mult(c, R(S2), R(S2));
                NC_POLL(c, NC_INSN_CYCLES);
            }
        }
    }
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(V0) + R(V1);
    guest_call(c, 0x800475e4, 0x8006c9b0); /* SquareRoot0 */
    load_word(c, V1, R(S3));
    set_reg(c, S1, R(V0));
    load_half(c, A0, R(V1) + 8);
    R(A1) = R(S1);
    guest_call(c, 0x8006c63c, 0x8006c9c4);
    set_reg(c, A2, R(V0));
    nc_mult(c, R(S0), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, c->lo);
    if (!guest_branch(c, (s32)R(A1) >= 0))
        set_reg(c, A1, R(A1) + 0x7ff);
    load_word(c, V0, R(S3));
    guest_nop(c);
    load_half(c, V1, R(V0) + 8);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 2);
    {
        const bool once = R(V0) == 0;
        R(A3) = sra(R(A1), 11);
        if (guest_branch(c, once)) {
            set_reg(c, A0, R(S4) << 16);
            set_reg(c, A0, sra(R(A0), 16));
            goto pan;
        }
    }
    set_reg(c, V0, R(V1) & 4);
    {
        const bool global = R(V0) == 0;
        R(A0) = R(S4) << 16;
        if (!guest_branch(c, global)) {
            set_reg(c, A0, sra(R(A0), 16));
            set_reg(c, A1, 0x2fff);
            R(A2) = 0x2fff;
            guest_branch(c, true); /* j and its delay slot */
            goto set_volume;
        }
    }
    set_reg(c, V0, (s32)R(S1) < 0x961);
    {
        const bool near = R(V0) != 0;
        R(A0) = sra(R(A0), 16);
        if (!guest_branch(c, near)) {
            set_reg(c, A0, R(S3));
            set_reg(c, A1, 0);
            set_reg(c, A2, R(S4) << 16);
            R(A2) = sra(R(A2), 16);
            guest_call(c, 0x8006bfe8, 0x8006ca34);
            guest_branch(c, true); /* j to the epilogue, nop delay slot */
            goto out;
        }
    }
pan:
    set_reg(c, A1, R(A3) << 16);
    set_reg(c, A1, sra(R(A1), 16));
    set_reg(c, A2, R(A2) - R(A3));
    set_reg(c, A2, R(A2) << 16);
    set_reg(c, A2, sra(R(A2), 16));
set_volume:
    guest_call(c, 0x8006c524, 0x8006ca60);
out:
    guest_leave(c, 0x28, 0x24, 16, 20, 0x10);
    return true;
}

/* --- menus and game state ------------------------------------------------------------------ */

/* Reset the menus: flag the ten items listed in the 50-byte table at 0x80088595 (flag
 * 0x2000000 in their 28-byte records at 0x80088178, counter cleared), and clear the pause,
 * options and cheat bits of the settings. */
bool nc_psx2_80066978(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, A1, 0);
    set_reg(c, A2, 0x02000000);
    set_address(c, A0, 0x80088595);
    bool again;
    do {
        load_byte(c, V0, R(A0));
        guest_nop(c);
        set_reg(c, V1, R(V0) << 3);
        set_reg(c, V1, R(V1) - R(V0));
        set_reg(c, V1, R(V1) << 2);
        set_reg(c, AT, guest_hi(0x80088178));
        set_reg(c, AT, R(AT) + R(V1));
        load_word(c, V0, R(AT) + lo(0x80088178));
        set_reg(c, A1, R(A1) + 1);
        set_reg(c, V0, R(V0) | R(A2));
        set_reg(c, AT, guest_hi(0x80088178));
        set_reg(c, AT, R(AT) + R(V1));
        store_word(c, R(AT) + lo(0x80088178), R(V0));
        load_byte(c, V1, R(A0));
        guest_nop(c);
        set_reg(c, V0, R(V1) << 3);
        set_reg(c, V0, R(V0) - R(V1));
        set_reg(c, V0, R(V0) << 2);
        set_reg(c, AT, guest_hi(0x80088184));
        set_reg(c, AT, R(AT) + R(V0));
        store_half(c, R(AT) + lo(0x80088184), 0);
        set_reg(c, V0, (s32)R(A1) < 0xa);
        again = R(V0) != 0;
        R(A0) += 0x32;
    } while (guest_branch(c, again));
    set_reg(c, A3, 0xefff0000);
    set_reg(c, A3, 0xefffffff);
    set_reg(c, A2, 0xfffd0000);
    set_reg(c, A2, 0xfffdffff);
    set_reg(c, T3, 0xfffe0000);
    set_reg(c, T3, 0xfffeffff);
    set_reg(c, T2, 0xfff70000);
    set_reg(c, T2, 0xfff7ffff);
    set_reg(c, T0, 0xff9f0000);
    set_reg(c, T0, 0xff9fffff);
    set_reg(c, T1, 0xfbff0000);
    set_reg(c, T1, 0xfbffffff);
    set_address(c, A1, 0x80086a48);
    set_reg(c, V1, 0x02000000);
    load_word(c, V0, R(A1));
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A1), R(V0));
    load_word(c, V0, R(A0) + 4);
    set_reg(c, V1, (u32)-0x2001);
    set_reg(c, V0, R(V0) & R(V1));
    load_word(c, V1, R(A0));
    set_reg(c, V0, R(V0) & R(A3));
    store_word(c, R(A0) + 4, R(V0));
    set_reg(c, V0, (u32)-9);
    set_reg(c, V1, R(V1) & R(A2));
    set_reg(c, V1, R(V1) & R(V0));
    store_word(c, R(A0), R(V1));
    load_byte(c, V1, R(A0) + 0x22);
    load_word(c, V0, R(A0) + 4);
    set_reg(c, V1, R(V1) & 0xfe);
    set_reg(c, V0, R(V0) & R(A2));
    store_byte(c, R(A0) + 0x22, R(V1));
    set_reg(c, V1, (u32)-0x4001);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, (u32)-0x1001);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V0, R(V0) & R(T3));
    set_reg(c, V0, R(V0) & R(T2));
    set_reg(c, V0, R(V0) & R(T0));
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, V0, R(V0) & R(T1));
    store_word(c, R(A0) + 4, R(V0));
    load_byte(c, V0, R(V1) + 0x22);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0xfd);
    store_byte(c, R(V1) + 0x22, R(V0));
    static const u32 masks[] = {0xfb, 0xf7, 0xef, 0xdf, 0xbf, 0x7f};
    for (unsigned i = 0; i < 6; i++) {
        load_word(c, V1, R(GP) + 0x244);
        guest_nop(c);
        load_byte(c, V0, R(V1) + 0x22);
        guest_nop(c);
        set_reg(c, V0, R(V0) & masks[i]);
        if (i < 5) {
            store_byte(c, R(V1) + 0x22, R(V0));
        } else {
            MEM_W8(R(V1) + 0x22, (u8)R(V0));
            guest_return(c);
        }
    }
    return true;
}

/* Re-enable the menu item a0[1] (counter at +0xc of its 28-byte record set to 1). */
bool nc_psx2_80066B3C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_byte(c, V0, R(A0) + 1);
    guest_nop(c);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V0, 1);
    set_reg(c, AT, guest_hi(0x80088184));
    set_reg(c, AT, R(AT) + R(V1));
    store_half(c, R(AT) + lo(0x80088184), R(V0));
    guest_return(c);
    return true;
}

/* The angle term shared by the positional voices: the bearing of (dx s3, dz s1) from the
 * listener heading, folded into [0, 0x800] in s0, then the squared distance's square root and
 * the bank's falloff (8006C63C) of it in v0. `entry` is the routine's address. */
static void voice_bearing(CPUState *c, u32 entry, unsigned dx) {
    set_reg(c, V1, guest_hi(0x800d763a));
    load_signed_half(c, V1, 0x800d763a);
    guest_nop(c);
    set_reg(c, V1, R(V1) - 0x400);
    set_reg(c, S0, R(V0) - R(V1));
    set_reg(c, S0, R(S0) & 0xfff);
    set_reg(c, V0, (s32)R(S0) < -0x7ff);
    const bool below = R(V0) != 0;
    R(V0) = (s32)R(S0) < 0x7ff;
    bool checked = false;
    if (!guest_branch(c, !below)) {
        R(S0) += 0x1000;
        guest_branch(c, true); /* j and its delay slot */
    } else {
        const bool inside = R(V0) != 0;
        R(V0) = (s32)R(S0) < 0x801;
        if (guest_branch(c, inside))
            checked = true;
        else
            set_reg(c, S0, R(S0) - 0x1000);
    }
    if (!checked)
        set_reg(c, V0, (s32)R(S0) < 0x801);
    const bool front = R(V0) != 0;
    R(V0) = 0x1000;
    if (!guest_branch(c, front)) {
        R(S0) = R(V0) - R(S0);
        guest_branch(c, true); /* j and its delay slot */
        nc_mult(c, R(dx), R(dx));
        NC_POLL(c, NC_INSN_CYCLES);
    } else {
        const bool positive = (s32)R(S0) >= 0;
        nc_mult(c, R(dx), R(dx));
        if (!guest_branch(c, positive)) {
            set_reg(c, S0, -R(S0));
            nc_mult(c, R(dx), R(dx));
            NC_POLL(c, NC_INSN_CYCLES);
        }
    }
    set_reg(c, V0, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(S1), R(S1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    R(A0) = R(V0) + R(V1);
    guest_call(c, 0x800475e4, entry + 0xd8); /* SquareRoot0 */
}

/* Like 8006C8E4 for a voice following an actor (*a0[1]): stop it when the actor is out of
 * range or no longer in the states that keep the sound going. */
bool nc_psx2_8006C6F0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x18, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x28, R(RA));
    store_word(c, R(SP) + 0x24, R(S5));
    store_word(c, R(SP) + 0x20, R(S4));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x10, R(S0));
    load_word(c, S4, R(S2) + 4);
    set_reg(c, S5, R(A1));
    load_word(c, V0, R(S4) + 0x27c);
    set_reg(c, V1, guest_hi(0x800d7630));
    load_signed_half(c, V1, 0x800d7630);
    set_reg(c, V0, sra(R(V0), 8));
    set_reg(c, S3, R(V0) - R(V1));
    set_reg(c, A0, R(S3));
    load_word(c, V0, R(S4) + 0x284);
    set_reg(c, V1, guest_hi(0x800d7634));
    load_signed_half(c, V1, 0x800d7634);
    set_reg(c, V0, sra(R(V0), 8));
    set_reg(c, S1, R(V0) + R(V1));
    R(A1) = R(S1);
    guest_call(c, 0x80047684, 0x8006c750); /* ratan2 */
    voice_bearing(c, 0x8006c6f0, S3);
    load_word(c, V1, R(S2));
    set_reg(c, S1, R(V0));
    load_half(c, A0, R(V1) + 8);
    R(A1) = R(S1);
    guest_call(c, 0x8006c63c, 0x8006c7dc);
    set_reg(c, V1, R(V0) << 16);
    set_reg(c, V1, sra(R(V1), 16));
    nc_mult(c, R(S0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    {
        const bool positive = (s32)R(V1) >= 0;
        R(A2) = R(V0);
        if (!guest_branch(c, positive))
            set_reg(c, V1, R(V1) + 0x7ff);
    }
    load_word(c, V0, R(S2));
    guest_nop(c);
    load_half(c, V0, R(V0) + 8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 2);
    {
        const bool once = R(V0) == 0;
        R(A3) = R(V1) >> 11;
        if (guest_branch(c, once)) {
            set_reg(c, A0, R(S5) << 16);
            goto pan;
        }
    }
    set_reg(c, V0, (s32)R(S1) < 0x961);
    {
        const bool far = R(V0) == 0;
        R(V1) = 0x00040000;
        if (guest_branch(c, far)) {
            set_reg(c, A0, R(S2));
            goto stop;
        }
    }
    load_word(c, V0, R(S4) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & R(V1));
    if (!guest_branch(c, R(V0) != 0)) {
        load_word(c, V0, R(S4) + 0x2cc);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x800);
        const bool quiet = R(V0) == 0;
        R(A0) = R(S2);
        if (guest_branch(c, quiet))
            goto stop;
    }
    load_word(c, V1, R(S4) + 0x2c8);
    set_reg(c, V0, 0x10000000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool dead = R(V0) != 0;
        R(A0) = R(S2);
        if (guest_branch(c, dead))
            goto stop;
    }
    set_reg(c, V0, 0x00080000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool still = R(V0) == 0;
        R(V1) = 0x40000000;
        if (guest_branch(c, still)) {
            set_reg(c, A0, R(S5) << 16);
            goto pan;
        }
    }
    load_word(c, V0, R(S4) + 0x330);
    set_reg(c, V1, 0x40000010);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool keep = R(V0) == 0;
        R(A0) = R(S5) << 16;
        if (guest_branch(c, keep))
            goto pan;
    }
    set_reg(c, A0, R(S2));
stop:
    set_reg(c, A1, 0);
    set_reg(c, A2, R(S5) << 16);
    R(A2) = sra(R(A2), 16);
    guest_call(c, 0x8006bfe8, 0x8006c894);
    guest_branch(c, true); /* j to the epilogue, nop delay slot */
    goto out;
pan:
    set_reg(c, A0, sra(R(A0), 16));
    set_reg(c, A1, R(A3) << 16);
    set_reg(c, A1, sra(R(A1), 16));
    set_reg(c, A2, R(A2) - R(A3));
    set_reg(c, A2, R(A2) << 16);
    R(A2) = sra(R(A2), 16);
    guest_call(c, 0x8006c524, 0x8006c8bc);
out:
    guest_leave(c, 0x30, 0x28, 16, 21, 0x10);
    return true;
}

/* Set bit `bit` of the settings' byte at +0x22. */
static void set_option_bit(CPUState *c, u32 bit) {
    load_word(c, V1, R(GP) + 0x244);
    guest_nop(c);
    load_byte(c, V0, R(V1) + 0x22);
    guest_nop(c);
    set_reg(c, V0, R(V0) | bit);
}

/* Activate the menu item a0 (its id at +1): unlock its option or cheat, optionally click
 * (a1), and return to the menu at 0x80088588. */
bool nc_psx2_80066ED0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, A2, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    load_word(c, A1, R(A2) + 4);
    guest_nop(c);
    set_reg(c, V0, R(A1) & 0x2000);
    const bool unlocked = R(V0) != 0;
    R(S1) = R(A0);
    if (!guest_branch(c, unlocked)) {
        load_byte(c, V1, R(S1) + 1);
        set_reg(c, V0, 8);
        if (guest_branch(c, R(V1) != R(V0))) {
            guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
            return true;
        }
    }
    load_byte(c, V1, R(S1) + 1);
    set_reg(c, V0, 9);
    {
        const bool other = R(V1) != R(V0);
        R(A0) = 0xfdff0000;
        if (!guest_branch(c, other)) {
            set_reg(c, V0, 0x00080000);
            set_reg(c, V0, R(A1) | R(V0));
            set_address(c, V1, 0x80086a48);
            store_word(c, R(A2) + 4, R(V0));
            load_word(c, V0, R(V1));
            set_reg(c, A0, 0xfdffffff);
            set_reg(c, V0, R(V0) & R(A0));
            store_word(c, R(V1), R(V0));
        }
    }
    load_byte(c, V0, R(S1) + 1);
    guest_nop(c);
    if (!guest_branch(c, R(V0) != 0)) {
        set_option_bit(c, 1);
        store_byte(c, R(V1) + 0x22, R(V0));
    }
    /* Items 1-7 set bits 0x04, 0x02, 0x08, 0x10, 0x20 (and run 80069878), 0x40, 0x80; each
     * test reloads the id after a match and loads the next id in its delay slot. */
    load_byte(c, V1, R(S1) + 1);
    set_reg(c, V0, 1);
    {
        const bool other = R(V1) != R(V0);
        R(V0) = 2;
        if (!guest_branch(c, other)) {
            set_option_bit(c, 4);
            store_byte(c, R(V1) + 0x22, R(V0));
            load_byte(c, V1, R(S1) + 1);
            set_reg(c, V0, 2);
        }
    }
    if (!guest_branch(c, R(V1) != R(V0))) {
        set_option_bit(c, 2);
        store_byte(c, R(V1) + 0x22, R(V0));
    }
    load_byte(c, V1, R(S1) + 1);
    set_reg(c, V0, 3);
    {
        const bool other = R(V1) != R(V0);
        R(V0) = 4;
        if (!guest_branch(c, other)) {
            set_option_bit(c, 8);
            store_byte(c, R(V1) + 0x22, R(V0));
            load_byte(c, V1, R(S1) + 1);
            set_reg(c, V0, 4);
        }
    }
    if (!guest_branch(c, R(V1) != R(V0))) {
        set_option_bit(c, 0x10);
        store_byte(c, R(V1) + 0x22, R(V0));
    }
    load_byte(c, V1, R(S1) + 1);
    set_reg(c, V0, 6);
    {
        const bool other = R(V1) != R(V0);
        R(V0) = 5;
        if (!guest_branch(c, other)) {
            set_option_bit(c, 0x20);
            MEM_W8(R(V1) + 0x22, (u8)R(V0));
            guest_call(c, 0x80069878, 0x80067034);
            load_byte(c, V1, R(S1) + 1);
            set_reg(c, V0, 5);
        }
    }
    if (!guest_branch(c, R(V1) != R(V0))) {
        set_option_bit(c, 0x40);
        store_byte(c, R(V1) + 0x22, R(V0));
    }
    load_byte(c, V1, R(S1) + 1);
    set_reg(c, V0, 7);
    if (!guest_branch(c, R(V1) != R(V0))) {
        set_option_bit(c, 0x80);
        store_byte(c, R(V1) + 0x22, R(V0));
    }
    {
        const bool silent = R(S0) == 0;
        R(A1) = 0x2fff;
        if (!guest_branch(c, silent)) {
            set_reg(c, A0, guest_hi(0x800d7c76));
            load_signed_half(c, A0, 0x800d7c76);
            set_reg(c, A2, 2);
            R(A3) = 0;
            guest_call(c, 0x8006c2e4, 0x800670a0);
        }
    }
    set_reg(c, A3, 0xfdff0000);
    set_reg(c, A3, 0xfdffffff);
    set_address(c, S0, 0x80088588);
    set_reg(c, A0, R(S0));
    load_byte(c, V0, R(S1) + 1);
    set_reg(c, A1, 0x10);
    set_reg(c, V1, R(V0) << 3);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, AT, guest_hi(0x80088178));
    set_reg(c, AT, R(AT) + R(V1));
    load_word(c, V0, R(AT) + lo(0x80088178));
    load_word(c, A2, R(GP) + 0x244);
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, AT, guest_hi(0x80088178));
    set_reg(c, AT, R(AT) + R(V1));
    store_word(c, R(AT) + lo(0x80088178), R(V0));
    load_word(c, V0, R(A2) + 4);
    set_reg(c, V1, 0x00010000);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(A2) + 4, R(V0));
    guest_call(c, 0x80063058, 0x800670fc);
    load_word(c, V1, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V1) + 4);
    set_reg(c, A0, R(S0));
    set_reg(c, V0, R(V0) | 0x2000);
    MEM_W32(R(V1) + 4, R(V0));
    guest_call(c, 0x80063548, 0x80067118);
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* On the alternate stack at *0x8008f050, run 8002D580(actor s2, 1, 0) and return its result in
 * s0 (`resume` follows the first SetSp). */
static void hit_on_side_stack(CPUState *c, u32 resume) {
    load_word_hi(c, A0, 0x8008f050);
    guest_call(c, 0x80073dac, resume); /* SetSp */
    set_reg(c, S1, R(V0));
    set_reg(c, A0, R(S2));
    set_reg(c, A1, 1);
    R(A2) = 0;
    guest_call(c, 0x8002d580, resume + 0x14);
    set_reg(c, S0, R(V0));
    R(A0) = R(S1);
    guest_call(c, 0x80073dac, resume + 0x20);
}

/* Find an actor of the 320 at 0x800cf184 (flags 4 and 0x8000) standing on cell (a1, a2) +-5
 * that the trap a0 hits: in range of a type-3 trap, or within 128 units of a type-7 one when
 * the settings allow it. Counts the hit and disarms the trap when the settings say so. */
bool nc_psx2_8006FC38(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x2c, R(S5));
    set_reg(c, S5, R(A0));
    store_word(c, R(SP) + 0x38, R(FP));
    set_reg(c, FP, R(A1));
    store_word(c, R(SP) + 0x34, R(S7));
    set_reg(c, S7, 0);
    store_word(c, R(SP) + 0x30, R(S6));
    set_address(c, S6, 0x800cf184);
    store_word(c, R(SP) + 0x3c, R(RA));
    for (unsigned reg = S4; reg + 1 > S0; reg--)
        store_word(c, R(SP) + 0x18 + 4 * (reg - S0), R(reg));
    store_word(c, R(SP) + 0x10, R(A2));
    bool again;
    do {
        load_word(c, S2, R(S6));
        guest_nop(c);
        if (guest_branch(c, R(S2) == 0))
            goto next;
        load_word(c, V0, R(S2));
        guest_nop(c);
        if (guest_branch(c, R(V0) == 0))
            goto next;
        load_word(c, V1, R(S2) + 0x2c);
        guest_nop(c);
        set_reg(c, V0, R(V1) & 4);
        {
            const bool inactive = R(V0) == 0;
            R(V0) = R(V1) & 0x8000;
            if (guest_branch(c, inactive))
                goto next;
            const bool hidden = R(V0) == 0;
            R(V0) = R(FP) - 5;
            if (guest_branch(c, hidden))
                goto next;
        }
        load_half(c, V1, R(S2) + 0x34);
        guest_nop(c);
        set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
        {
            const bool low = R(V0) != 0;
            R(V0) = R(FP) + 5;
            if (guest_branch(c, low))
                goto next;
        }
        set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
        if (guest_branch(c, R(V0) != 0))
            goto next;
        load_word(c, A3, R(SP) + 0x10);
        load_half(c, V1, R(S2) + 0x36);
        set_reg(c, V0, R(A3) - 5);
        set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
        {
            const bool low = R(V0) != 0;
            R(V0) = R(A3) + 5;
            if (guest_branch(c, low))
                goto next;
        }
        set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
        if (guest_branch(c, R(V0) != 0))
            goto next;
        load_half(c, V0, R(S5));
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x1000);
        if (guest_branch(c, R(V0) != 0))
            goto next;
        load_signed_half(c, A1, R(S2) + 0x18);
        load_signed_half(c, V1, R(S5) + 0x10);
        load_signed_half(c, A0, R(S2) + 0x1c);
        load_signed_half(c, V0, R(S5) + 0x14);
        set_reg(c, S3, R(A1) + R(V1));
        set_reg(c, S4, R(A0) - R(V0));
        load_signed_half(c, V1, R(S5) + 2);
        set_reg(c, V0, 3);
        {
            const bool other = R(V1) != R(V0);
            nc_mult(c, R(S3), R(S3));
            if (!guest_branch(c, other)) {
                set_reg(c, V0, c->lo);
                guest_nop(c);
                guest_nop(c);
                nc_mult(c, R(S4), R(S4));
                NC_POLL(c, NC_INSN_CYCLES);
                load_signed_half(c, S0, R(S5) + 0x2a);
                guest_nop(c);
                set_reg(c, S0, sra(R(S0), 2));
                set_reg(c, V1, c->lo);
                R(A0) = R(V0) + R(V1);
                guest_call(c, 0x800475e4, 0x8006fd60); /* SquareRoot0 */
                set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
                if (!guest_branch(c, R(V0) == 0)) {
                    hit_on_side_stack(c, 0x8006fd7c);
                    const bool missed = R(S0) == 0;
                    R(V1) = 0x01000000;
                    if (!guest_branch(c, missed)) {
                        load_word(c, V0, R(GP) + 0x244);
                        guest_nop(c);
                        load_word(c, V0, R(V0));
                        guest_nop(c);
                        set_reg(c, V0, R(V0) & R(V1));
                        if (!guest_branch(c, R(V0) == 0)) {
                            load_half(c, V0, R(S5));
                            guest_nop(c);
                            set_reg(c, V0, R(V0) | 0x1000);
                            store_half(c, R(S5), R(V0));
                            set_reg(c, V0, guest_hi(0x800d4ca4));
                            load_half(c, V0, 0x800d4ca4);
                            guest_nop(c);
                            set_reg(c, V0, R(V0) + 1);
                            store_half_at(c, 0x800d4ca4, R(V0));
                            guest_branch(c, true); /* j and its nop delay slot */
                        }
                        goto out;
                    }
                }
            }
        }
        load_word(c, V0, R(GP) + 0x244);
        guest_nop(c);
        load_word(c, V0, R(V0));
        set_reg(c, V1, 0x01000000);
        set_reg(c, V0, R(V0) & R(V1));
        {
            const bool disarm = R(V0) != 0;
            R(V0) = 7;
            if (guest_branch(c, disarm))
                goto next;
        }
        load_signed_half(c, V1, R(S5) + 2);
        guest_nop(c);
        {
            const bool other = R(V1) != R(V0);
            nc_mult(c, R(S3), R(S3));
            if (guest_branch(c, other))
                goto next;
        }
        set_reg(c, V0, c->lo);
        guest_nop(c);
        guest_nop(c);
        nc_mult(c, R(S4), R(S4));
        NC_POLL(c, NC_INSN_CYCLES);
        set_reg(c, V1, c->lo);
        set_reg(c, V0, R(V0) + R(V1));
        set_reg(c, V0, (s32)R(V0) < 0x4000);
        if (guest_branch(c, R(V0) == 0))
            goto next;
        hit_on_side_stack(c, 0x8006fe50);
        if (guest_branch(c, R(S0) != 0))
            goto out;
    next:
        set_reg(c, S7, R(S7) + 1);
        set_reg(c, V0, (s32)R(S7) < 0x140);
        again = R(V0) != 0;
        R(S6) += 4;
    } while (guest_branch(c, again));
out:
    load_word(c, RA, R(SP) + 0x3c);
    load_word(c, FP, R(SP) + 0x38);
    for (unsigned reg = S7; reg + 1 > S0; reg--)
        load_word(c, reg, R(SP) + 0x18 + 4 * (reg - S0));
    set_reg(c, SP, R(SP) + 0x40);
    guest_return(c);
    return true;
}

/* The screen melt: give 82 columns random speeds (5-12 halved, kept apart from their
 * neighbours), then slide each 4-pixel column of the frame down as gouraud quads until every
 * column has passed 256 lines. */
bool nc_psx2_800724F0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x168);
    store_word(c, R(SP) + 0x140, R(S0));
    set_address(c, S0, 0x800a101c);
    set_reg(c, A0, R(S0) - 0x18);
    store_word(c, R(SP) + 0x160, R(RA));
    for (unsigned reg = S7; reg >= S1; reg--)
        store_word(c, R(SP) + 0x140 + 4 * (reg - S0), R(reg));
    MEM_W8(R(S0), 0);
    guest_call(c, 0x800764c4, 0x8007252c); /* PutDrawEnv */
    set_reg(c, S1, 0);
    set_reg(c, S2, R(SP) + 0xb8);
    set_reg(c, V0, 1);
    store_byte(c, R(S0), R(V0));
    set_reg(c, S0, R(S1) & 0xff);
    bool again;
    do {
        set_reg(c, V0, R(S0) << 1);
        set_reg(c, V1, R(SP) + 0x10);
        set_reg(c, V0, R(V0) + R(V1));
        MEM_W16(R(V0), 0);
        guest_call(c, 0x8007293c, 0x80072554); /* rand */
        set_reg(c, V1, R(V0));
        const bool positive = (s32)R(V1) >= 0;
        R(A0) = R(S2) + R(S0);
        if (!guest_branch(c, positive))
            set_reg(c, V0, R(V1) + 7);
        set_reg(c, V0, sra(R(V0), 3));
        set_reg(c, V0, R(V0) << 3);
        set_reg(c, V0, R(V1) - R(V0));
        set_reg(c, V0, R(V0) + 5);
        set_reg(c, V0, R(V0) & 0xff);
        set_reg(c, V1, R(V0) >> 1);
        const bool first = R(S0) == 0;
        MEM_W8(R(A0), (u8)R(V1));
        if (!guest_branch(c, first)) {
            set_reg(c, V0, R(SP) + R(S0));
            load_byte(c, V0, R(V0) + 0xb7);
            guest_nop(c);
            const bool differs = R(V1) != R(V0);
            R(V0) = R(V1) + 1;
            if (!guest_branch(c, differs))
                store_byte(c, R(A0), R(V0));
        }
        set_reg(c, V1, R(S1) & 0xff);
        set_reg(c, V0, R(V1) < 2);
        const bool early = R(V0) != 0;
        R(A0) = R(S2) + R(V1);
        if (!guest_branch(c, early)) {
            set_reg(c, V0, R(SP) + R(V1));
            load_byte(c, V1, R(A0));
            load_byte(c, V0, R(V0) + 0xb6);
            guest_nop(c);
            const bool differs = R(V1) != R(V0);
            R(V0) = R(V1) + 1;
            if (!guest_branch(c, differs))
                store_byte(c, R(A0), R(V0));
        }
        set_reg(c, S1, R(S1) + 1);
        set_reg(c, V0, R(S1) & 0xff);
        set_reg(c, V0, R(V0) < 0x52);
        again = R(V0) != 0;
        R(S0) = R(S1) & 0xff;
    } while (guest_branch(c, again));
    set_reg(c, S5, R(SP) + 0x10);
    set_reg(c, S7, R(SP) + 0xb8);
    set_reg(c, S6, 1);
    bool unfinished;
    do {
        set_reg(c, S1, 0);
        set_reg(c, A1, 0x101);
        set_reg(c, V1, R(S1) & 0xff);
        do {
            set_reg(c, V0, R(V1) << 1);
            set_reg(c, A0, R(V0) + R(S5));
            set_reg(c, V1, R(S7) + R(V1));
            load_byte(c, V1, R(V1));
            load_half(c, V0, R(A0));
            guest_nop(c);
            set_reg(c, V0, R(V0) + R(V1));
            store_half(c, R(A0), R(V0));
            set_reg(c, V0, R(V0) & 0xffff);
            set_reg(c, V0, R(V0) < 0x101);
            if (!guest_branch(c, R(V0) != 0)) {
                MEM_W16(R(A0), (u16)R(A1));
                guest_branch(c, true); /* j and its delay slot */
            } else {
                set_reg(c, S6, 0);
            }
            set_reg(c, S1, R(S1) + 1);
            set_reg(c, V0, R(S1) & 0xff);
            set_reg(c, V0, R(V0) < 0x52);
            again = R(V0) != 0;
            R(V1) = R(S1) & 0xff;
        } while (guest_branch(c, again));
        set_reg(c, S1, 0);
        do {
            set_reg(c, S3, 0);
            set_reg(c, T0, 0);
            set_reg(c, S4, R(S1) & 0xff);
            set_reg(c, V0, R(S4) << 1);
            set_reg(c, S2, R(V0) + R(S5));
            bool more;
            do {
                set_reg(c, A0, R(SP) + 0x110);
                set_reg(c, V1, R(S4) << 2);
                set_reg(c, V1, R(V1) + R(T0));
                set_reg(c, V0, 1);
                store_half(c, R(SP) + 0x138, R(V1));
                store_half(c, R(SP) + 0x13a, 0);
                store_half(c, R(SP) + 0x13c, R(V0));
                load_half(c, A1, R(S2) + 2);
                load_half(c, A2, R(S2));
                load_half(c, A3, R(S2) + 4);
                set_reg(c, V0, 8);
                store_byte(c, R(SP) + 0x113, R(V0));
                set_reg(c, V0, 0x38);
                store_byte(c, R(SP) + 0x117, R(V0));
                set_reg(c, V0, R(V1));
                set_reg(c, V1, R(V1) + 1);
                set_reg(c, S0, R(T0) + 1);
                store_half(c, R(SP) + 0x118, R(V0));
                store_half(c, R(SP) + 0x128, R(V0));
                set_reg(c, V0, 4);
                set_reg(c, V0, R(V0) - R(T0));
                store_half(c, R(SP) + 0x11a, 0);
                store_half(c, R(SP) + 0x120, R(V1));
                store_half(c, R(SP) + 0x122, 0);
                store_half(c, R(SP) + 0x130, R(V1));
                set_reg(c, V1, R(A1) & 0xffff);
                set_reg(c, A2, R(A2) - R(V1));
                set_reg(c, A2, sra(R(A2), R(S0) & 31));
                set_reg(c, V1, R(V1) + R(A2));
                set_reg(c, A1, R(A1) & 0xffff);
                set_reg(c, A3, R(A3) - R(A1));
                set_reg(c, A3, sra(R(A3), R(V0) & 31));
                set_reg(c, A1, R(A1) + R(A3));
                set_reg(c, V1, R(V1) + R(A1));
                set_reg(c, V1, sra(R(V1), 1));
                set_reg(c, V0, R(V1));
                set_reg(c, V1, R(V1) << 16);
                set_reg(c, V1, sra(R(V1), 16));
                set_reg(c, S3, R(S3) + R(V1));
                store_half(c, R(SP) + 0x13e, R(V0));
                store_half(c, R(SP) + 0x12a, R(V0));
                store_half(c, R(SP) + 0x132, R(V0));
                load_half(c, A1, R(S2) + 2);
                set_reg(c, V0, 0x80);
                static const u32 zeros[] = {0x115, 0x116, 0x11d, 0x11e, 0x124,
                                            0x125, 0x126, 0x12c, 0x12d, 0x12e};
                for (unsigned i = 0; i < sizeof zeros / sizeof zeros[0]; i++)
                    store_byte(c, R(SP) + zeros[i], 0);
                set_reg(c, A1, R(A1) >> 1);
                set_reg(c, V0, R(V0) - R(A1));
                store_byte(c, R(SP) + 0x114, R(V0));
                MEM_W8(R(SP) + 0x11c, (u8)R(V0));
                guest_call(c, 0x800763f0, 0x80072748); /* DrawPrim */
                set_reg(c, T0, R(S0));
                set_reg(c, V0, (s32)R(T0) < 4);
                more = R(V0) != 0;
                R(V1) = R(S3);
            } while (guest_branch(c, more));
            set_reg(c, V0, R(S1) & 0xff);
            set_reg(c, V0, R(V0) << 1);
            const bool positive = (s32)R(V1) >= 0;
            R(A0) = R(V0) + R(S5);
            if (!guest_branch(c, positive))
                set_reg(c, V1, R(V1) + 3);
            set_reg(c, V0, sra(R(V1), 2));
            store_half(c, R(A0) + 2, R(V0));
            set_reg(c, S1, R(S1) + 1);
            set_reg(c, V0, R(S1) & 0xff);
            set_reg(c, V0, R(V0) < 0x50);
            again = R(V0) != 0;
            R(V0) = R(S6) & 0xff;
        } while (guest_branch(c, again));
        unfinished = R(V0) == 0;
        R(S6) = 1;
    } while (guest_branch(c, unfinished));
    guest_leave(c, 0x168, 0x160, 16, 23, 0x140);
    return true;
}

/* One unlockable option of 80066B68: when the settings' option byte has `bit`, take the item
 * off the hidden list (flag 0x2000000 of `flags`) and enable it when its counter is already
 * set or the settings word at `word` has `mask`. */
static void unlock_item(CPUState *c, u32 bit, u32 flags, u32 counter, u32 word, u32 mask) {
    load_word(c, A1, R(GP) + 0x244);
    guest_nop(c);
    load_byte(c, V0, R(A1) + 0x22);
    guest_nop(c);
    set_reg(c, V0, R(V0) & bit);
    const bool locked = R(V0) == 0;
    R(V0) = 0xfdff0000;
    if (guest_branch(c, locked))
        return;
    set_reg(c, V0, 0xfdffffff);
    load_word_hi(c, V1, flags);
    set_reg(c, A0, guest_hi(counter));
    load_signed_half(c, A0, counter);
    set_reg(c, V1, R(V1) & R(V0));
    store_word_at(c, flags, R(V1));
    bool enable = R(A0) != 0;
    R(V0) = 1;
    if (!guest_branch(c, enable)) {
        load_word(c, V0, R(A1) + word);
        if (mask >= 0x10000) {
            set_reg(c, V1, mask);
            set_reg(c, V0, R(V0) & R(V1));
        } else {
            guest_nop(c);
            set_reg(c, V0, R(V0) & mask);
        }
        enable = R(V0) != 0;
        R(V0) = 1;
        guest_branch(c, !enable);
    }
    if (enable)
        store_half_at(c, counter, R(V0));
}

/* Apply the option a0 of the unlock menu (0-7). Each test is preceded by `ori v0, id`
 * where the previous option's code falls through; a skipped option branches past it, its
 * delay slot loading the next id instead. */
bool nc_psx2_80066B68(CPUState *c) {
    if (c->budget <= 1)
        return false;
    static const struct {
        u32 bit, flags, counter, word, mask, next;
    } items[5] = {
        {0x01, 0x80088178, 0x80088184, 4, 0x10000000, 1},
        {0x04, 0x80088194, 0x800881a0, 0, 0x20000, 2},
        {0x02, 0x800881b0, 0x800881bc, 0, 0x8, 3},
        {0x08, 0x800881cc, 0x800881d8, 4, 0x1000, 4},
        {0x10, 0x800881e8, 0x800881f4, 4, 0x20000, 6},
    };
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    const bool other = R(S0) != 0;
    MEM_W32(R(SP) + 0x14, R(RA));
    if (!guest_branch(c, other))
        unlock_item(c, items[0].bit, items[0].flags, items[0].counter, items[0].word,
                    items[0].mask);
    bool skipped = false;
    for (u32 id = 1; id <= 4; id++) {
        if (!skipped)
            set_reg(c, V0, id);
        skipped = R(S0) != R(V0);
        R(V0) = items[id].next;
        if (!guest_branch(c, skipped))
            unlock_item(c, items[id].bit, items[id].flags, items[id].counter, items[id].word,
                        items[id].mask);
    }
    /* Item 6 also rebuilds the cheat key. */
    if (!skipped)
        set_reg(c, V0, 6);
    skipped = R(S0) != R(V0);
    R(V0) = 5;
    if (!guest_branch(c, skipped)) {
        load_word(c, V0, R(GP) + 0x244);
        guest_nop(c);
        load_byte(c, V0, R(V0) + 0x22);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x20);
        const bool locked = R(V0) == 0;
        R(V0) = 5;
        skipped = guest_branch(c, locked);
        if (!skipped) {
            guest_call(c, 0x80069878, 0x80066dbc);
            set_reg(c, V0, 0xfdff0000);
            set_reg(c, V0, 0xfdffffff);
            load_word_hi(c, V1, 0x80088220);
            set_reg(c, A0, guest_hi(0x8008822c));
            load_signed_half(c, A0, 0x8008822c);
            set_reg(c, V1, R(V1) & R(V0));
            store_word_at(c, 0x80088220, R(V1));
            bool enable = R(A0) != 0;
            R(V0) = 1;
            if (!guest_branch(c, enable)) {
                load_word(c, V0, R(GP) + 0x244);
                guest_nop(c);
                load_word(c, V0, R(V0) + 4);
                guest_nop(c);
                set_reg(c, V0, R(V0) & 0x4000);
                enable = R(V0) != 0;
                R(V0) = 1;
                guest_branch(c, !enable);
            }
            if (enable)
                store_half_at(c, 0x8008822c, R(V0));
            set_reg(c, V0, 5);
        }
    }
    /* Items 5 and 7 have no hidden flag. */
    static const struct {
        u32 bit, counter, mask;
    } plain[2] = {{0x40, 0x80088210, 0x200000}, {0x80, 0x80088248, 0x4000000}};
    for (unsigned i = 0; i < 2; i++) {
        skipped = R(S0) != R(V0);
        if (i == 0)
            R(V0) = 7;
        if (guest_branch(c, skipped))
            continue;
        load_word(c, V1, R(GP) + 0x244);
        guest_nop(c);
        load_byte(c, V0, R(V1) + 0x22);
        guest_nop(c);
        set_reg(c, V0, R(V0) & plain[i].bit);
        const bool locked = R(V0) == 0;
        if (i == 0)
            R(V0) = 7;
        if (guest_branch(c, locked))
            continue;
        set_reg(c, V0, guest_hi(plain[i].counter));
        load_signed_half(c, V0, plain[i].counter);
        guest_nop(c);
        bool enable = R(V0) != 0;
        R(V0) = 1;
        if (!guest_branch(c, enable)) {
            load_word(c, V0, R(V1) + 4);
            set_reg(c, V1, plain[i].mask);
            set_reg(c, V0, R(V0) & R(V1));
            enable = R(V0) != 0;
            R(V0) = 1;
            guest_branch(c, !enable);
        }
        if (enable)
            store_half_at(c, plain[i].counter, R(V0));
        if (i == 0)
            set_reg(c, V0, 7);
    }
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}

/* Copy 20 bytes (five words) from `from` to `to`, word by word: four loads, four stores, then
 * the fifth through a load and a nop. */
static void copy_event(CPUState *c, u32 to, u32 from) {
    const unsigned regs[4] = {V1, A0, A1, A2};
    for (unsigned i = 0; i < 4; i++)
        load_word(c, regs[i], from + 4 * i);
    for (unsigned i = 0; i < 4; i++)
        store_word(c, to + 4 * i, R(regs[i]));
    load_word(c, V1, from + 0x10);
    guest_nop(c);
    store_word(c, to + 0x10, R(V1));
}

/* (s7 - s3)^2 + (s6 - s4)^2 with the mult/mflo spacing the routine uses; the first mult's
 * operand difference is already in v0, the sum's second term is left in t1. */
static void trap_distance_terms(CPUState *c) {
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(S6) - R(S4));
    guest_nop(c);
    nc_mult(c, R(V0), R(V0));
    NC_POLL(c, NC_INSN_CYCLES);
}

/* The distance from the actor to trap s2 against the trap's radius (+0x18) / 4: v0 is set
 * when the actor is inside; `resume` follows the SquareRoot0 call. */
static void trap_in_radius(CPUState *c, u32 resume) {
    set_reg(c, V0, R(S7) - R(S3));
    trap_distance_terms(c);
    load_signed_half(c, V0, R(S2) + 0x18);
    guest_nop(c);
    set_reg(c, S0, sra(R(V0), 2));
    set_reg(c, T1, c->lo);
    R(A0) = R(V1) + R(T1);
    guest_call(c, 0x800475e4, resume);
    set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
}

/* Whether |a2-height + trap height| < 0xcf (trap s2, actor s1). */
static bool trap_level(CPUState *c) {
    load_signed_half(c, V1, R(S2));
    load_word(c, V0, R(S1) + 0x2dc);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(V1));
    if (!guest_branch(c, (s32)R(V0) >= 0))
        set_reg(c, V0, -R(V0));
    set_reg(c, V0, (s32)R(V0) < 0xcf);
    const bool level = R(V0) != 0;
    R(V0) = R(S7) - R(S3);
    return !guest_branch(c, !level);
}

/* 8004E6DC(actor s1, 0, which, sp+0x20); `resume` follows the jal. */
static void trap_effect(CPUState *c, u32 which, u32 resume) {
    set_reg(c, A0, R(S1));
    set_reg(c, A1, 0);
    set_reg(c, A2, which);
    R(A3) = R(SP) + 0x20;
    guest_call(c, 0x8004e6dc, resume);
}

/* Run the 64 traps (68-byte records ending at 0x800ca320) against the actor a0 standing on
 * them: a trap within +-5 cells of the actor's cell and close enough hurts, stuns or knocks it
 * down by type. Returns 1 when a trap fired. */
bool nc_psx2_8006F750(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x78);
    store_word(c, R(SP) + 0x54, R(S1));
    set_reg(c, S1, R(A0));
    store_word(c, R(SP) + 0x64, R(S5));
    set_address(c, S5, 0x800ca320);
    store_word(c, R(SP) + 0x74, R(RA));
    store_word(c, R(SP) + 0x70, R(FP));
    store_word(c, R(SP) + 0x6c, R(S7));
    store_word(c, R(SP) + 0x68, R(S6));
    store_word(c, R(SP) + 0x60, R(S4));
    store_word(c, R(SP) + 0x5c, R(S3));
    store_word(c, R(SP) + 0x58, R(S2));
    store_word(c, R(SP) + 0x50, R(S0));
    load_half(c, A0, R(S1) + 0x3c);
    load_half(c, A1, R(S1) + 0x3e);
    set_reg(c, T0, R(A0) - 5);
    store_word(c, R(SP) + 0x28, R(T0));
    set_reg(c, T0, R(A1) - 5);
    set_reg(c, A0, R(A0) + 5);
    store_word(c, R(SP) + 0x30, R(T0));
    load_word(c, V0, R(S1) + 0x27c);
    load_word(c, V1, R(S1) + 0x284);
    set_reg(c, A1, R(A1) + 5);
    store_word(c, R(SP) + 0x38, R(A0));
    store_word(c, R(SP) + 0x40, R(A1));
    set_reg(c, S7, sra(R(V0), 8));
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, S6, sra(R(V1), 8));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x07800000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool busy = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, busy))
            goto out;
    }
    load_word(c, V0, R(S1) + 0x2d0);
    set_reg(c, V1, 0x00100000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool immune = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, immune))
            goto out;
    }
    load_byte(c, V1, R(S1) + 0x388);
    set_reg(c, V0, 6);
    {
        const bool type6 = R(V1) == R(V0);
        R(V0) = 0x12;
        if (guest_branch(c, type6))
            goto none;
        const bool other = R(V1) != R(V0);
        R(FP) = 0x3f;
        if (!guest_branch(c, other)) {
            R(V0) = 0;
            guest_branch(c, true); /* j and its delay slot */
            goto out;
        }
    }
    set_reg(c, S2, R(S5) + 0x12);
    for (;;) {
        load_signed_half(c, V0, R(S5));
        guest_nop(c);
        {
            const bool empty = R(V0) == 0;
            R(V1) = R(V0);
            if (guest_branch(c, empty))
                goto next;
        }
        load_word(c, V0, R(S1) + 0x2c8);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 1);
        {
            const bool ground = R(V0) == 0;
            R(V0) = R(V1) & 0x400;
            if (!guest_branch(c, ground)) {
                if (!guest_branch(c, R(V0) == 0)) {
                    R(FP) -= 1;
                    guest_branch(c, true); /* j and its delay slot */
                    goto advance;
                }
            } else if (guest_branch(c, R(V0) == 0)) {
                goto next;
            }
        }
        load_half(c, V0, R(S5));
        guest_nop(c);
        set_reg(c, V0, R(V0) & 2);
        if (guest_branch(c, R(V0) != 0))
            goto next;
        load_signed_half(c, V0, R(S2) - 2);
        load_signed_half(c, S4, R(S2) + 2);
        set_reg(c, S3, -R(V0));
        {
            const bool positive = (s32)R(S3) >= 0;
            R(V1) = R(S3);
            if (!guest_branch(c, positive))
                set_reg(c, V1, R(S3) + 0x1ff);
        }
        set_reg(c, V0, R(S4));
        {
            const bool positive = (s32)R(S4) >= 0;
            R(V1) = sra(R(V1), 9);
            if (!guest_branch(c, positive))
                set_reg(c, V0, R(S4) + 0x1ff);
        }
        load_word(c, T0, R(SP) + 0x28);
        set_reg(c, A0, sra(R(V0), 9));
        set_reg(c, V0, (s32)R(V1) < (s32)R(T0));
        if (guest_branch(c, R(V0) != 0))
            goto next;
        load_word(c, T0, R(SP) + 0x38);
        guest_nop(c);
        set_reg(c, V0, (s32)R(T0) < (s32)R(V1));
        if (guest_branch(c, R(V0) != 0))
            goto next;
        load_word(c, T0, R(SP) + 0x30);
        guest_nop(c);
        set_reg(c, V0, (s32)R(A0) < (s32)R(T0));
        if (guest_branch(c, R(V0) != 0))
            goto next;
        load_word(c, T0, R(SP) + 0x40);
        guest_nop(c);
        set_reg(c, V0, (s32)R(T0) < (s32)R(A0));
        if (guest_branch(c, R(V0) != 0))
            goto next;
        load_half(c, A0, R(S2) - 0x10);
        guest_nop(c);
        set_reg(c, V0, R(A0) < 2);
        if (guest_branch(c, R(V0) == 0) || !trap_level(c))
            goto type3;
        /* Types 0-2: blades, scaled by their reach. */
        trap_distance_terms(c);
        set_reg(c, T1, c->lo);
        {
            const bool type0 = R(A0) == 0;
            R(S0) = R(V1) + R(T1);
            if (!guest_branch(c, !type0)) {
                trap_effect(c, 0x18, 0x8006f978);
                set_reg(c, V0, 0x00010000);
                set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
                if (guest_branch(c, R(V0) != 0))
                    goto next;
            }
        }
        load_signed_half(c, V1, R(S2) - 0x10);
        set_reg(c, V0, 1);
        {
            const bool other = R(V1) != R(V0);
            R(V0) = 2;
            if (!guest_branch(c, other)) {
                trap_effect(c, 0x19, 0x8006f9ac);
                set_reg(c, V0, 0x9600);
                set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
                const bool far = R(V0) != 0;
                R(V0) = 2;
                if (guest_branch(c, far))
                    goto next;
                load_signed_half(c, V1, R(S2) - 0x10);
            }
        }
        guest_nop(c);
        {
            const bool other = R(V1) != R(V0);
            R(A1) = 0x2fff;
            if (!guest_branch(c, other)) {
                trap_effect(c, 0x1a, 0x8006f9e0);
                set_reg(c, V0, 0x9600);
                set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
                const bool far = R(V0) != 0;
                R(A1) = 0x2fff;
                if (guest_branch(c, far))
                    goto next;
            }
        }
        set_reg(c, A2, 2);
        store_half(c, R(S5), 0);
        set_reg(c, A0, guest_hi(0x800d7c4c));
        load_signed_half(c, A0, 0x800d7c4c);
        R(A3) = 0;
        guest_call(c, 0x8006c2e4, 0x8006fa08);
        set_reg(c, A0, R(S5) + 0x10);
        set_reg(c, A1, 7);
        load_word(c, A2, R(S1) + 0x2e0);
        R(A3) = 0;
        guest_call(c, 0x80058b9c, 0x8006fa1c);
        load_word(c, V0, R(SP) + 0x20);
        guest_nop(c);
        {
            const bool none = R(V0) == 0;
            R(A0) = 0;
            if (!guest_branch(c, none)) {
                set_reg(c, A1, R(S1));
                set_reg(c, A2, 0);
                set_reg(c, A3, 0);
                R(V0) = 0x18;
                guest_branch(c, true); /* j and its delay slot */
            } else {
                load_byte(c, V1, R(S1) + 0x38a);
                set_reg(c, V0, 9);
                const bool dying = R(V1) == R(V0);
                R(A1) = R(S1);
                if (guest_branch(c, dying))
                    goto fired;
                set_reg(c, A2, 0);
                set_reg(c, A3, 0);
                set_reg(c, V0, 0x21);
            }
        }
        store_word(c, R(SP) + 0x10, 0);
        store_word(c, R(SP) + 0x14, 0);
        MEM_W32(R(SP) + 0x18, R(V0));
        guest_call(c, 0x8004e2a0, 0x8006fa6c);
        R(V0) = 1;
        guest_branch(c, true); /* j and its delay slot */
        goto out;
    type3:
        load_signed_half(c, V1, R(S2) - 0x10);
        set_reg(c, V0, 3);
        {
            const bool other = R(V1) != R(V0);
            R(V0) = 5;
            if (guest_branch(c, other))
                goto type5;
        }
        trap_in_radius(c, 0x8006fab4);
        if (!guest_branch(c, R(V0) == 0)) {
            load_byte(c, V1, R(S1) + 0x39b);
            guest_nop(c);
            set_reg(c, V0, R(V1) - 0xd);
            set_reg(c, V0, R(V0) < 2);
            const bool busy = R(V0) != 0;
            R(V1) &= 0xff;
            if (!guest_branch(c, busy)) {
                set_reg(c, V0, 0x18);
                const bool dodging = R(V1) == R(V0);
                R(A0) = R(S1);
                if (!guest_branch(c, dodging)) {
                    set_reg(c, A1, 0);
                    set_reg(c, A2, 0x1e);
                    R(A3) = R(SP) + 0x20;
                    guest_call(c, 0x8004e6dc, 0x8006faf4);
                    load_word(c, V0, R(S1) + 0x2c8);
                    guest_nop(c);
                    set_reg(c, V0, R(V0) & 1);
                    const bool ground = R(V0) == 0;
                    R(A0) = 0;
                    if (!guest_branch(c, ground)) {
                        set_reg(c, A1, R(S1));
                        set_reg(c, A2, 0);
                        R(A3) = 0;
                        guest_branch(c, true); /* j and its delay slot */
                    } else {
                        R(A0) = R(S1);
                        guest_call(c, 0x8006f5f8, 0x8006fb20);
                        set_reg(c, A0, 0);
                        set_reg(c, A1, R(S1));
                        set_reg(c, A2, 0);
                        set_reg(c, A3, R(V0));
                    }
                    set_reg(c, V0, 0x1e);
                    store_word(c, R(SP) + 0x10, 0);
                    store_word(c, R(SP) + 0x14, 0);
                    MEM_W32(R(SP) + 0x18, R(V0));
                    guest_call(c, 0x8004e2a0, 0x8006fb44);
                }
            }
        }
        load_signed_half(c, V1, R(S2) - 0x10);
        set_reg(c, V0, 5);
    type5:
        {
            const bool other = R(V1) != R(V0);
            R(V0) = R(S7) - R(S3);
            if (!guest_branch(c, other)) {
                trap_distance_terms(c);
                load_signed_half(c, V0, R(S2) + 0x18);
                guest_nop(c);
                set_reg(c, S0, sra(R(V0), 2));
                set_reg(c, T1, c->lo);
                R(A0) = R(V1) + R(T1);
                guest_call(c, 0x800475e4, 0x8006fb80);
                set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
                const bool inside = R(V0) != 0;
                R(A1) = 0;
                if (guest_branch(c, inside)) {
                    set_reg(c, A0, R(S1));
                    set_reg(c, A2, 0x1b);
                    R(A3) = R(SP) + 0x20;
                    guest_call(c, 0x8004e6dc, 0x8006f81c);
                    R(A0) = R(S1);
                    guest_call(c, 0x8006f470, 0x8006f824);
                    goto fired;
                }
            }
        }
        load_signed_half(c, V1, R(S2) - 0x10);
        set_reg(c, V0, 7);
        if (guest_branch(c, R(V1) != R(V0)) || !trap_level(c))
            goto next;
        trap_distance_terms(c);
        set_reg(c, V0, 0xffff);
        set_reg(c, T1, c->lo);
        set_reg(c, S0, R(V1) + R(T1));
        set_reg(c, V0, (s32)R(V0) < (s32)R(S0));
        if (guest_branch(c, R(V0) == 0)) {
            R(A0) = R(S1);
            guest_call(c, 0x8006f548, 0x8006f834);
            R(V0) = 1;
            guest_branch(c, true); /* j and its delay slot */
            goto out;
        }
    next:
        set_reg(c, FP, R(FP) - 1);
    advance:
        set_reg(c, S2, R(S2) - 0x44);
        {
            const bool more = (s32)R(FP) >= 0;
            R(S5) -= 0x44;
            if (!guest_branch(c, more))
                break;
        }
    }
none:
    set_reg(c, V0, 0);
    goto out;
fired:
    R(V0) = 1;
    guest_branch(c, true); /* j and its delay slot */
out:
    load_word(c, RA, R(SP) + 0x74);
    load_word(c, FP, R(SP) + 0x70);
    for (unsigned reg = S7; reg + 1 > S0; reg--)
        load_word(c, reg, R(SP) + 0x50 + 4 * (reg - S0));
    set_reg(c, SP, R(SP) + 0x78);
    guest_return(c);
    return true;
}

/* --- GTE helpers for the map routines --------------------------------------------------- */

static void ctc2(CPUState *c, int reg, unsigned from) {
    gte_write_ctrl(c, reg, R(from));
    NC_POLL(c, NC_INSN_CYCLES);
}

static void lwc2(CPUState *c, int reg, u32 address) {
    gte_write_data(c, reg, MEM_R32(address));
    NC_POLL(c, NC_LOAD_CYCLES);
}

static void swc2(CPUState *c, u32 address, int reg) {
    MEM_W32(address, gte_read_data(c, reg));
    NC_POLL(c, NC_INSN_CYCLES);
}

static void gte_op(CPUState *c, u32 command) {
    gte_command(c, command);
    NC_POLL(c, NC_INSN_CYCLES);
}

/* Load the rotation matrix at s5 into the GTE, as SetRotMatrix's inlined copy does. */
static void load_rotation_s5(CPUState *c) {
    load_word(c, T4, R(S5));
    load_word(c, T5, R(S5) + 4);
    ctc2(c, 0, T4);
    ctc2(c, 1, T5);
    load_word(c, T4, R(S5) + 8);
    load_word(c, T5, R(S5) + 0xc);
    load_word(c, T6, R(S5) + 0x10);
    ctc2(c, 2, T4);
    ctc2(c, 3, T5);
    ctc2(c, 4, T6);
}

/* Rotate the SVECTOR whose address is (first) sp+`in`, kept at sp+`in_slot`, into the
 * VECTOR at sp+`out`, kept at sp+`out_slot`; later passes reload both addresses. */
static void rotate_vector(CPUState *c, bool first, u32 in, u32 in_slot, u32 out, u32 out_slot) {
    if (first) {
        set_reg(c, T0, R(SP) + in);
        store_word(c, R(SP) + in_slot, R(T0));
    } else {
        load_word(c, T0, R(SP) + in_slot);
        guest_nop(c);
    }
    lwc2(c, 0, R(T0));
    lwc2(c, 1, R(T0) + 4);
    guest_nop(c);
    guest_nop(c);
    gte_op(c, 0x0486012); /* MVMVA rotation * V0 */
    if (first) {
        set_reg(c, T0, R(SP) + out);
        store_word(c, R(SP) + out_slot, R(T0));
    } else {
        load_word(c, T0, R(SP) + out_slot);
        guest_nop(c);
    }
    swc2(c, R(T0), 25);
    swc2(c, R(T0) + 4, 26);
    swc2(c, R(T0) + 8, 27);
}

static void guest_mult_regs(CPUState *c, unsigned a, unsigned b) {
    nc_mult(c, R(a), R(b));
    NC_POLL(c, NC_INSN_CYCLES);
}

/* The four map edges of a wall from (a1, a2) at angle a3 with length sp+0x10: each corner
 * relative to the map origin (gp+0x290/0x294), scaled by gp+0x20c, rotated by the matrix a0
 * and centered on (160, 120), then added to the edge list with tag sp+0x14 counting up.
 * Returns the next tag. */
bool nc_psx2_80069B3C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0xa0);
    store_word(c, R(SP) + 0x8c, R(S5));
    set_reg(c, S5, R(A0));
    store_word(c, R(SP) + 0x78, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x80, R(S2));
    set_reg(c, S2, R(A2));
    store_word(c, R(SP) + 0x84, R(S3));
    set_reg(c, S3, R(A3));
    store_word(c, R(SP) + 0x7c, R(S1));
    set_reg(c, S1, R(S3) << 16);
    store_word(c, R(SP) + 0x98, R(FP));
    load_word(c, FP, R(SP) + 0xb4);
    set_reg(c, S1, sra(R(S1), 16));
    store_word(c, R(SP) + 0x88, R(S4));
    load_word(c, S4, R(SP) + 0xb0);
    set_reg(c, A0, R(S1));
    store_word(c, R(SP) + 0x9c, R(RA));
    store_word(c, R(SP) + 0x94, R(S7));
    MEM_W32(R(SP) + 0x90, R(S6));
    guest_call(c, 0x80035338, 0x80069b90); /* rsin */
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, sra(R(V0), 16));
    guest_mult_regs(c, V0, S4);
    set_reg(c, A0, R(S1));
    set_reg(c, V1, c->lo);
    set_reg(c, S1, sra(R(V1), 14));
    R(S1) = R(S0) + R(S1);
    guest_call(c, 0x8003531c, 0x80069bb0); /* rcos */
    set_reg(c, S0, R(S0) << 16);
    set_reg(c, S0, sra(R(S0), 16));
    load_word(c, V1, R(GP) + 0x290);
    load_word(c, A1, R(GP) + 0x20c);
    set_reg(c, S0, R(S0) - R(V1));
    guest_mult_regs(c, S0, A1);
    load_word(c, A0, R(GP) + 0x294);
    set_reg(c, V1, R(S2) << 16);
    set_reg(c, A2, c->lo);
    set_reg(c, V1, sra(R(V1), 16));
    set_reg(c, V1, R(V1) - R(A0));
    guest_mult_regs(c, V1, A1);
    set_reg(c, V1, c->lo);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, sra(R(V0), 16));
    guest_mult_regs(c, V0, S4);
    set_reg(c, V0, sra(R(A2), 8));
    store_half(c, R(SP) + 0x20, R(V0));
    set_reg(c, V0, sra(R(V1), 8));
    store_half(c, R(SP) + 0x22, R(V0));
    set_reg(c, T1, c->lo);
    set_reg(c, V0, sra(R(T1), 14));
    set_reg(c, S2, R(S2) + R(V0));
    load_rotation_s5(c);
    rotate_vector(c, true, 0x20, 0x50, 0x30, 0x58);
    /* Corner 2: (s1, s2). */
    set_reg(c, S7, R(S1) << 16);
    set_reg(c, S7, sra(R(S7), 16));
    load_word(c, V0, R(GP) + 0x290);
    load_word(c, V1, R(GP) + 0x20c);
    set_reg(c, V0, R(S7) - R(V0));
    guest_mult_regs(c, V0, V1);
    set_reg(c, S6, R(S2) << 16);
    load_word(c, V0, R(GP) + 0x294);
    set_reg(c, A0, c->lo);
    set_reg(c, S6, sra(R(S6), 16));
    set_reg(c, V0, R(S6) - R(V0));
    guest_mult_regs(c, V0, V1);
    load_word(c, V0, R(SP) + 0x30);
    set_reg(c, T0, 0xa0);
    set_reg(c, V0, R(T0) - R(V0));
    store_half(c, R(SP) + 0x18, R(V0));
    load_word(c, V0, R(SP) + 0x34);
    set_reg(c, S4, 0x78);
    set_reg(c, V0, R(S4) - R(V0));
    store_half(c, R(SP) + 0x1a, R(V0));
    set_reg(c, V0, sra(R(A0), 8));
    store_half(c, R(SP) + 0x28, R(V0));
    set_reg(c, V1, c->lo);
    set_reg(c, V0, sra(R(V1), 8));
    store_half(c, R(SP) + 0x2a, R(V0));
    load_rotation_s5(c);
    rotate_vector(c, true, 0x28, 0x60, 0x40, 0x68);
    store_word(c, R(SP) + 0x10, R(FP));
    set_reg(c, FP, R(FP) + 1);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, A1, 1);
    set_reg(c, T0, 0xa0);
    load_word(c, V0, R(SP) + 0x40);
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, R(T0) - R(V0));
    set_reg(c, V1, R(S4) - R(V1));
    store_half(c, R(SP) + 0x1c, R(V0));
    MEM_W16(R(SP) + 0x1e, (u16)R(V1));
    guest_call(c, 0x80069990, 0x80069d50);
    /* Corner 3: the far end, rotated by -0x6aab around the first. */
    set_reg(c, S0, 0xffff0000);
    set_reg(c, S0, 0xffff6aab);
    set_reg(c, S0, R(S3) + R(S0));
    set_reg(c, S0, R(S0) << 16);
    set_reg(c, S0, sra(R(S0), 16));
    R(A0) = R(S0);
    guest_call(c, 0x80035338, 0x80069d6c);
    set_reg(c, A0, R(S0));
    set_reg(c, S0, R(V0) << 16);
    set_reg(c, S0, sra(R(S0), 23));
    R(S0) = R(S1) + R(S0);
    guest_call(c, 0x8003531c, 0x80069d80);
    set_reg(c, S0, R(S0) << 16);
    set_reg(c, S0, sra(R(S0), 16));
    load_word(c, V1, R(GP) + 0x290);
    load_word(c, A0, R(GP) + 0x20c);
    set_reg(c, S0, R(S0) - R(V1));
    guest_mult_regs(c, S0, A0);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, sra(R(V0), 23));
    set_reg(c, V0, R(S2) + R(V0));
    set_reg(c, V0, R(V0) << 16);
    load_word(c, V1, R(GP) + 0x294);
    set_reg(c, A1, c->lo);
    set_reg(c, V0, sra(R(V0), 16));
    set_reg(c, V0, R(V0) - R(V1));
    guest_mult_regs(c, V0, A0);
    set_reg(c, V0, sra(R(A1), 8));
    store_half(c, R(SP) + 0x20, R(V0));
    set_reg(c, V1, c->lo);
    set_reg(c, V0, sra(R(V1), 8));
    store_half(c, R(SP) + 0x22, R(V0));
    load_rotation_s5(c);
    rotate_vector(c, false, 0x20, 0x50, 0x30, 0x58);
    load_word(c, V0, R(GP) + 0x290);
    load_word(c, V1, R(GP) + 0x20c);
    set_reg(c, V0, R(S7) - R(V0));
    guest_mult_regs(c, V0, V1);
    load_word(c, V0, R(GP) + 0x294);
    set_reg(c, A0, c->lo);
    set_reg(c, V0, R(S6) - R(V0));
    guest_nop(c);
    guest_mult_regs(c, V0, V1);
    set_reg(c, T0, 0xa0);
    load_word(c, V0, R(SP) + 0x30);
    load_word(c, V1, R(SP) + 0x34);
    set_reg(c, V0, R(T0) - R(V0));
    set_reg(c, V1, R(S4) - R(V1));
    store_half(c, R(SP) + 0x18, R(V0));
    set_reg(c, V0, sra(R(A0), 8));
    store_half(c, R(SP) + 0x1a, R(V1));
    store_half(c, R(SP) + 0x28, R(V0));
    set_reg(c, T1, c->lo);
    set_reg(c, V0, sra(R(T1), 8));
    store_half(c, R(SP) + 0x2a, R(V0));
    load_rotation_s5(c);
    rotate_vector(c, false, 0x28, 0x60, 0x40, 0x68);
    store_word(c, R(SP) + 0x10, R(FP));
    set_reg(c, FP, R(FP) + 1);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, A1, 1);
    set_reg(c, T0, 0xa0);
    load_word(c, V0, R(SP) + 0x40);
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, V0, R(T0) - R(V0));
    set_reg(c, V1, R(S4) - R(V1));
    store_half(c, R(SP) + 0x1c, R(V0));
    MEM_W16(R(SP) + 0x1e, (u16)R(V1));
    guest_call(c, 0x80069990, 0x80069f04);
    /* Corner 4: the second side, from the original corner. */
    set_reg(c, S3, R(S3) - 0x6aab);
    set_reg(c, S3, R(S3) << 16);
    set_reg(c, S3, sra(R(S3), 16));
    R(A0) = R(S3);
    guest_call(c, 0x80035338, 0x80069f18);
    set_reg(c, A0, R(S3));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, sra(R(V0), 23));
    R(S1) += R(V0);
    guest_call(c, 0x8003531c, 0x80069f2c);
    set_reg(c, S1, R(S1) << 16);
    set_reg(c, S1, sra(R(S1), 16));
    load_word(c, V1, R(GP) + 0x290);
    load_word(c, A0, R(GP) + 0x20c);
    set_reg(c, S1, R(S1) - R(V1));
    guest_mult_regs(c, S1, A0);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, sra(R(V0), 23));
    set_reg(c, S2, R(S2) + R(V0));
    set_reg(c, S2, R(S2) << 16);
    load_word(c, V0, R(GP) + 0x294);
    set_reg(c, V1, c->lo);
    set_reg(c, S2, sra(R(S2), 16));
    set_reg(c, S2, R(S2) - R(V0));
    guest_mult_regs(c, S2, A0);
    set_reg(c, V0, sra(R(V1), 8));
    store_half(c, R(SP) + 0x20, R(V0));
    set_reg(c, T1, c->lo);
    set_reg(c, V0, sra(R(T1), 8));
    store_half(c, R(SP) + 0x22, R(V0));
    load_rotation_s5(c);
    rotate_vector(c, false, 0x20, 0x50, 0x30, 0x58);
    load_word(c, V0, R(GP) + 0x290);
    load_word(c, V1, R(GP) + 0x20c);
    set_reg(c, S7, R(S7) - R(V0));
    guest_mult_regs(c, S7, V1);
    load_word(c, V0, R(GP) + 0x294);
    set_reg(c, A0, c->lo);
    set_reg(c, S6, R(S6) - R(V0));
    guest_nop(c);
    guest_mult_regs(c, S6, V1);
    load_word(c, V0, R(SP) + 0x30);
    set_reg(c, T0, 0xa0);
    set_reg(c, V0, R(T0) - R(V0));
    store_half(c, R(SP) + 0x18, R(V0));
    load_word(c, V1, R(SP) + 0x34);
    set_reg(c, V0, sra(R(A0), 8));
    store_half(c, R(SP) + 0x28, R(V0));
    set_reg(c, V1, R(S4) - R(V1));
    store_half(c, R(SP) + 0x1a, R(V1));
    set_reg(c, T1, c->lo);
    set_reg(c, V0, sra(R(T1), 8));
    store_half(c, R(SP) + 0x2a, R(V0));
    load_rotation_s5(c);
    rotate_vector(c, false, 0x28, 0x60, 0x40, 0x68);
    store_word(c, R(SP) + 0x10, R(FP));
    set_reg(c, FP, R(FP) + 1);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, A1, 1);
    set_reg(c, T0, 0xa0);
    load_word(c, V0, R(SP) + 0x40);
    load_word(c, V1, R(SP) + 0x44);
    set_reg(c, T0, R(T0) - R(V0));
    store_word(c, R(SP) + 0x70, R(T0));
    load_half(c, T0, R(SP) + 0x70);
    set_reg(c, S4, R(S4) - R(V1));
    store_half(c, R(SP) + 0x1e, R(S4));
    MEM_W16(R(SP) + 0x1c, (u16)R(T0));
    guest_call(c, 0x80069990, 0x8006a0b8);
    set_reg(c, V0, R(FP));
    load_word(c, RA, R(SP) + 0x9c);
    load_word(c, FP, R(SP) + 0x98);
    for (unsigned reg = S7; reg + 1 > S0; reg--)
        load_word(c, reg, R(SP) + 0x78 + 4 * (reg - S0));
    set_reg(c, SP, R(SP) + 0xa0);
    guest_return(c);
    return true;
}
/* Play CD track a0, repeating unless it is one of tracks 11-25. */
bool nc_psx2_8006A91C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    store_word(c, R(SP) + 0x14, R(RA));
    R(S0) = R(A0);
    guest_call(c, 0x8006a914, 0x8006a930);
    set_address(c, A1, 0x8008f1b8);
    store_word(c, R(GP) + 0x418, R(S0));
    set_reg(c, S0, R(S0) - 0xb);
    set_reg(c, S0, R(S0) < 0xf);
    const bool repeat = R(S0) == 0;
    R(A0) = 2;
    if (!guest_branch(c, repeat))
        set_reg(c, A0, 1);
    R(A2) = 0;
    guest_call(c, CD_PLAY, 0x8006a958);
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}

/* Load the CD file a0 (CdlFILE kept at sp+0x30, a2/a3 seeded there) into a1 with up to ten
 * read attempts; its size, or 0 when the file is missing or cannot be seeked. */
bool nc_psx2_8006BA44(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    set_reg(c, V0, R(A0));
    store_word(c, R(SP) + 0x20, R(S4));
    set_reg(c, S4, R(A1));
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(SP) + 0x30);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, R(V0));
    store_word(c, R(SP) + 0x24, R(RA));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x30, R(A2));
    MEM_W32(R(SP) + 0x34, R(A3));
    guest_call(c, 0x8007fe60, 0x8006ba80); /* CdSearchFile */
    bool missing = R(V0) == 0;
    R(A0) = 2;
    if (!guest_branch(c, missing)) {
        set_reg(c, A1, R(S0));
        load_word(c, S1, R(SP) + 0x34);
        R(A2) = 0;
        guest_call(c, 0x8007e43c, 0x8006ba98); /* CdControlB(CdlSetloc) */
        missing = R(V0) == 0;
        R(A0) = R(S1) + 0x7ff;
        if (!missing) {
            guest_branch(c, true);
            const bool positive = (s32)R(A0) >= 0;
            R(S2) = sra(R(A0), 11);
            if (!guest_branch(c, positive)) {
                set_reg(c, A0, R(S1) + 0xffe);
                set_reg(c, S2, sra(R(A0), 11));
            }
            set_reg(c, S3, 0x80);
            set_reg(c, S0, 0xa);
            for (;;) {
                set_reg(c, A0, R(S2));
                set_reg(c, A1, R(S4));
                R(A2) = R(S3);
                guest_call(c, 0x80080c28, 0x8006bad0); /* CdRead */
                const bool started = R(V0) != 0;
                R(A0) = 1;
                if (guest_branch(c, started))
                    break;
                const bool retry = R(S0) != 0;
                R(S0) -= 1;
                if (!guest_branch(c, retry))
                    break;
            }
            bool busy;
            do {
                R(A1) = 0;
                guest_call(c, 0x80080d30, 0x8006bae8); /* CdReadSync */
                busy = (s32)R(V0) > 0;
                R(A0) = 1;
            } while (guest_branch(c, busy));
            set_reg(c, V0, R(S1));
            guest_leave(c, 0x28, 0x24, 16, 20, 0x10);
            return true;
        }
        guest_branch(c, false);
    }
    R(V0) = 0;
    guest_branch(c, true); /* j and its delay slot */
    guest_leave(c, 0x28, 0x24, 16, 20, 0x10);
    return true;
}

/* The CdReadCallback of 8006BB28: flag the read done. */
bool nc_psx2_8006BB18(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 1);
    store_word(c, R(GP) + 0x214, R(V0));
    guest_return(c);
    return true;
}

/* Start reading the part of the CD file (prefix at gp+0x218, then a0, then the suffix at
 * 0x8008efbc) that holds byte a2 into a1 - (a2 - start), storing its sector in *a3; the
 * destination on success, else 0. */
bool nc_psx2_8006BB28(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x68);
    set_reg(c, V1, R(A0));
    store_word(c, R(SP) + 0x58, R(S2));
    set_reg(c, S2, R(A1));
    store_word(c, R(SP) + 0x54, R(S1));
    set_reg(c, S1, R(A2));
    store_word(c, R(SP) + 0x5c, R(S3));
    set_reg(c, S3, R(A3));
    store_word(c, R(SP) + 0x50, R(S0));
    set_reg(c, S0, R(SP) + 0x28);
    set_reg(c, A0, R(S0));
    load_half(c, V0, R(GP) + 0x218);
    set_reg(c, A1, R(V1));
    store_word(c, R(SP) + 0x60, R(RA));
    MEM_W16(R(SP) + 0x28, (u16)R(V0));
    guest_call(c, 0x8007297c, 0x8006bb68); /* strcat */
    set_address(c, A1, 0x8008efbc);
    R(A0) = R(S0);
    guest_call(c, 0x8007297c, 0x8006bb78);
    set_reg(c, A0, R(SP) + 0x10);
    R(A1) = R(S0);
    guest_call(c, 0x8007fe60, 0x8006bb84); /* CdSearchFile */
    bool missing = R(V0) == 0;
    R(A0) = 0x15;
    if (!guest_branch(c, missing)) {
        set_reg(c, A1, R(SP) + 0x10);
        load_word(c, S0, R(SP) + 0x14);
        set_reg(c, A2, 0);
        set_reg(c, V0, R(S1) - R(S0));
        R(S1) = R(S2) + R(V0);
        guest_call(c, 0x8007e43c, 0x8006bba4); /* CdControlB(CdlSeekL) */
        missing = R(V0) == 0;
        R(V0) = R(S0) + 0x7ff;
        if (!guest_branch(c, !missing)) {
            /* fall through to the failure path */
        } else {
            if (!guest_branch(c, (s32)R(V0) >= 0))
                set_reg(c, V0, R(S0) + 0xffe);
            set_address(c, A0, 0x8006bb18);
            set_reg(c, V0, sra(R(V0), 11));
            store_word(c, R(S3), R(V0));
            store_word(c, R(GP) + 0x214, 0);
            guest_call(c, 0x80080dfc, 0x8006bbdc); /* CdReadCallback */
            set_reg(c, A1, R(S1));
            load_word(c, A0, R(S3));
            R(A2) = 0x80;
            guest_call(c, 0x80080c28, 0x8006bbec); /* CdRead */
            set_reg(c, V0, 0 < R(V0));
            set_reg(c, V0, -R(V0));
            set_reg(c, V0, R(S1) & R(V0));
            guest_leave(c, 0x68, 0x60, 16, 19, 0x50);
            return true;
        }
    }
    R(V0) = 0;
    guest_branch(c, true); /* j and its delay slot */
    guest_leave(c, 0x68, 0x60, 16, 19, 0x50);
    return true;
}
/* Unless the settings disable it (0x40000000), install the VSync callback 0x800615b0, put the
 * draw environment at 0x800b5134 and run 800724F0. */
bool nc_psx2_800727C0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x40000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (!guest_branch(c, R(V0) != 0)) {
        set_address(c, A0, 0x800615b0);
        guest_call(c, 0x800742a8, 0x800727f0); /* VSyncCallback */
        set_address(c, A0, 0x800b5134);
        guest_call(c, 0x800764c4, 0x80072800); /* PutDrawEnv */
        guest_call(c, 0x800724f0, 0x80072808);
    }
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* The default settings record at gp+0x244. */
bool nc_psx2_80072818(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    store_byte(c, R(V0) + 0x22, 0);
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, A0, 0xa);
    store_word(c, R(V0), 0);
    store_word(c, R(V0) + 4, 0);
    set_reg(c, V0, 0x80);
    store_half(c, R(V1) + 0xc, 0);
    store_half(c, R(V1) + 8, R(V0));
    store_half(c, R(V1) + 0xa, R(V0));
    store_half(c, R(V1) + 0x10, R(V0));
    store_half(c, R(V1) + 0x16, R(V0));
    store_byte(c, R(V1) + 0x18, R(A0));
    static const struct {
        u32 value, offset;
    } bytes[] = {{5, 0x19}, {0x4d, 0x1a}, {0x13, 0x1e}, {0x4c, 0x1b}};
    for (unsigned i = 0; i < 4; i++) {
        load_word(c, V1, R(GP) + 0x244);
        set_reg(c, V0, bytes[i].value);
        store_byte(c, R(V1) + bytes[i].offset, R(V0));
    }
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    store_byte(c, R(V0) + 0x1f, R(A0));
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, V0, 0xb2);
    store_byte(c, R(V1) + 0x1c, R(V0));
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, A0, 0xec);
    store_byte(c, R(V0) + 0x20, R(A0));
    load_word(c, V1, R(GP) + 0x244);
    set_reg(c, V0, 0xb1);
    store_byte(c, R(V1) + 0x1d, R(V0));
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    store_byte(c, R(V0) + 0x21, R(A0));
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0) + 4);
    set_reg(c, V1, 0x08000000);
    store_word(c, R(A0) + 0x24, 0);
    set_reg(c, V0, R(V0) | R(V1));
    MEM_W32(R(A0) + 4, R(V0));
    guest_return(c);
    return true;
}
/* Show text record a0 (of the table at 0x800d4d10) unless it is already showing. */
bool nc_psx2_8006965C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    load_word(c, V0, R(GP) + 0x190);
    set_reg(c, V1, R(A0));
    const bool other = R(V0) != R(V1);
    MEM_W32(R(SP) + 0x18, R(RA));
    bool show = guest_branch(c, other);
    if (!show) {
        load_word(c, V0, R(GP) + 0x244);
        guest_nop(c);
        load_word(c, V0, R(V0) + 4);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x10);
        show = !guest_branch(c, R(V0) != 0);
    }
    if (show) {
        set_reg(c, V0, R(V1) << 2);
        set_reg(c, AT, guest_hi(0x800d4d10));
        set_reg(c, AT, R(AT) + R(V0));
        load_word(c, A0, R(AT) + lo(0x800d4d10));
        store_word(c, R(GP) + 0x190, R(V1));
        guest_call(c, 0x80063548, 0x800696a8);
        load_word(c, V0, R(GP) + 0x190);
        guest_nop(c);
        set_reg(c, V0, R(V0) << 2);
        set_reg(c, AT, guest_hi(0x800d4d10));
        set_reg(c, AT, R(AT) + R(V0));
        load_word(c, A0, R(AT) + lo(0x800d4d10));
        R(A1) = 0x10;
        guest_call(c, 0x80063058, 0x800696c8);
        load_word(c, V1, R(GP) + 0x244);
        guest_nop(c);
        load_word(c, V0, R(V1) + 4);
        load_word_hi(c, A0, 0x8008ef10);
        set_reg(c, V0, R(V0) | 0x10);
        store_word(c, R(V1) + 4, R(V0));
        store_word_at(c, 0x800cc040, R(A0));
    }
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}
/* Enter level a0: reset the mode words and load it, falling back to 8006E1F8; then start it
 * with 8006DAF4. Whether a level is running. */
bool nc_psx2_8006D11C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x40);
    store_word(c, R(SP) + 0x38, R(S0));
    store_word(c, R(SP) + 0x3c, R(RA));
    R(S0) = R(A0);
    guest_call(c, 0x80062698, 0x8006d130);
    set_reg(c, V0, 1);
    store_half_at(c, 0x800d7c20, R(S0));
    set_reg(c, S0, R(S0) << 16);
    store_half_at(c, 0x800d7c22, 0);
    store_word_at(c, 0x800d4bdc, R(V0));
    R(A0) = sra(R(S0), 16);
    guest_call(c, 0x8006e164, 0x8006d158);
    bool start = guest_branch(c, R(V0) != 0);
    if (!start) {
        guest_call(c, 0x8006e1f8, 0x8006d168);
        const bool failed = R(V0) == 0;
        R(V0) = 0;
        start = !guest_branch(c, failed);
    }
    if (start) {
        guest_call(c, 0x8006daf4, 0x8006d178);
        set_reg(c, V0, 1);
    }
    guest_leave(c, 0x40, 0x3c, 16, 16, 0x38);
    return true;
}

/* Start level a0 in mode a1 from the front end: reset the display settings and buffers, then
 * load and start it like 8006D11C. */
bool nc_psx2_8006E088(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    set_reg(c, V1, 0xfff70000);
    set_reg(c, V1, 0xfff77ff8);
    set_reg(c, T0, 0xfcff0000);
    set_reg(c, T0, 0xfcffffff);
    set_reg(c, T1, 0xffff0000);
    set_reg(c, T1, 0xffff57ff);
    load_word(c, A2, R(GP) + 0x244);
    set_reg(c, A3, 0xe7ff0000);
    store_word(c, R(SP) + 0x14, R(RA));
    load_word(c, V0, R(A2));
    set_reg(c, A3, 0xe7ffffff);
    set_reg(c, V0, R(V0) & R(V1));
    load_word(c, V1, R(A2) + 4);
    set_reg(c, A0, 0x140);
    store_word(c, R(A2), R(V0));
    load_word(c, V0, R(A2));
    set_reg(c, V1, R(V1) & R(T0));
    set_reg(c, V0, R(V0) & R(T1));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V0, R(V0) | 1);
    store_word(c, R(A2) + 4, R(V1));
    store_word(c, R(A2), R(V0));
    store_half_at(c, 0x800d7c22, R(A1));
    set_reg(c, A1, 0xf0);
    store_byte_at(c, 0x80081a64, 0);
    R(A2) = 0xfa;
    guest_call(c, 0x80061ff0, 0x8006e108);
    guest_call(c, 0x800621dc, 0x8006e110);
    guest_call(c, 0x80062698, 0x8006e118);
    set_reg(c, V0, 1);
    store_word_at(c, 0x800d4bdc, R(V0));
    R(A0) = R(S0);
    guest_call(c, 0x8006e164, 0x8006e12c);
    bool start = guest_branch(c, R(V0) != 0);
    if (!start) {
        guest_call(c, 0x8006e1f8, 0x8006e13c);
        const bool failed = R(V0) == 0;
        R(V0) = 0;
        start = !guest_branch(c, failed);
    }
    if (start) {
        guest_call(c, 0x8006daf4, 0x8006e14c);
        set_reg(c, V0, 1);
    }
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}

/* Set level a0 and prepare both display buffers for it; whether loading failed. */
bool nc_psx2_8006E164(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0xa0);
    store_word(c, R(SP) + 0x98, R(S2));
    set_address(c, S2, 0x800d7c20);
    store_word(c, R(SP) + 0x94, R(S1));
    set_address(c, S1, 0x800a1004);
    store_word(c, R(SP) + 0x9c, R(RA));
    store_word(c, R(SP) + 0x90, R(S0));
    store_half(c, R(S2), R(A0));
    R(A0) = R(S1);
    guest_call(c, 0x8001f5e0, 0x8006e194);
    bool failed = R(V0) != 0;
    R(V0) = 1;
    if (!guest_branch(c, failed)) {
        set_address(c, S0, 0x800b5134);
        R(A0) = R(S0);
        guest_call(c, 0x8001f5e0, 0x8006e1ac);
        failed = R(V0) != 0;
        R(V0) = 1;
        if (!guest_branch(c, failed)) {
            R(A0) = R(S1);
            guest_call(c, 0x80024a78, 0x8006e1bc);
            R(A0) = R(S0);
            guest_call(c, 0x80024a78, 0x8006e1c4);
            load_signed_half(c, A0, R(S2));
            set_reg(c, A1, guest_hi(0x800d7c22));
            load_signed_half(c, A1, 0x800d7c22);
            guest_call(c, 0x8006b078, 0x8006e1d8);
            set_reg(c, V0, 0 < R(V0));
        }
    }
    guest_leave(c, 0xa0, 0x9c, 16, 18, 0x90);
    return true;
}

/* Release both display buffers' resources and run 8006DE98; whether it succeeded. */
bool nc_psx2_8006E1F8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_address(c, A0, 0x800a1004);
    store_word(c, R(SP) + 0x10, R(RA));
    store_half_at(c, 0x800cbff8, 0);
    guest_call(c, 0x80054a74, 0x8006e218);
    set_address(c, A0, 0x800b5134);
    guest_call(c, 0x80054a74, 0x8006e228);
    guest_call(c, 0x8006de98, 0x8006e230);
    load_word(c, RA, R(SP) + 0x10);
    set_reg(c, V0, 0 < R(V0));
    R(SP) += 0x18;
    guest_return(c);
    return true;
}

/* Start the loaded level: free the pending allocation at gp+0x228 and reset the game
 * systems. */
bool nc_psx2_8006DAF4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, A0, R(GP) + 0x228);
    set_reg(c, SP, R(SP) - 0x18);
    const bool none = R(A0) == 0;
    MEM_W32(R(SP) + 0x10, R(RA));
    if (!guest_branch(c, none)) {
        guest_call(c, 0x800624b0, 0x8006db0c);
        store_word(c, R(GP) + 0x228, 0);
    }
    guest_call(c, 0x80045208, 0x8006db18);
    set_address(c, A0, 0x800a1004);
    guest_call(c, 0x8001f4ec, 0x8006db28);
    set_address(c, A0, 0x800b5134);
    guest_call(c, 0x8001f4ec, 0x8006db38);
    guest_call(c, 0x8001f5b8, 0x8006db40);
    guest_call(c, 0x80032864, 0x8006db48);
    guest_call(c, 0x800573c0, 0x8006db50);
    guest_call(c, 0x8006bcf0, 0x8006db58);
    store_byte_at(c, 0x8008eed4, 0);
    store_word_at(c, 0x800d7c08, 0);
    guest_call(c, 0x80066910, 0x8006db70);
    guest_call(c, 0x800571b4, 0x8006db78);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Reset the level state: clear the 0x63cc bytes at 0x800ce9c4 around the game systems'
 * resets. */
bool nc_psx2_8006DA40(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_address(c, S0, 0x800ce9c4);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    store_word(c, R(SP) + 0x14, R(RA));
    store_word(c, R(GP) + 0x228, 0);
    R(A2) = 0x63cc;
    guest_call(c, 0x80072910, 0x8006da68); /* memset */
    set_address(c, A0, 0x800a1004);
    guest_call(c, 0x8001f4ac, 0x8006da78);
    set_address(c, A0, 0x800b5134);
    guest_call(c, 0x8001f4ac, 0x8006da88);
    guest_call(c, 0x80032864, 0x8006da90);
    guest_call(c, 0x8006bcf0, 0x8006da98);
    guest_call(c, 0x800573c0, 0x8006daa0);
    guest_call(c, 0x80054344, 0x8006daa8);
    set_reg(c, A0, R(S0));
    set_reg(c, A1, 0);
    R(A2) = 0x63cc;
    guest_call(c, 0x80072910, 0x8006dab8);
    guest_call(c, 0x8003a3e0, 0x8006dac0);
    guest_call(c, 0x8001d8cc, 0x8006dac8);
    guest_call(c, 0x80054468, 0x8006dad0);
    store_word_at(c, 0x800d7c08, 0);
    store_byte_at(c, 0x8008eed4, 0);
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}
/* Build the level once both buffers are loaded: models, camera, lights and fog, the player's
 * start position and pose, then the camera target. */
bool nc_psx2_8006DE98(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x2c, R(S1));
    set_address(c, S1, 0x800a1004);
    set_reg(c, A0, R(S1));
    store_word(c, R(SP) + 0x30, R(RA));
    MEM_W32(R(SP) + 0x28, R(S0));
    guest_call(c, 0x80027104, 0x8006deb8);
    set_address(c, S0, 0x800b5134);
    R(A0) = R(S0);
    guest_call(c, 0x80027104, 0x8006dec8);
    R(A0) = R(S1);
    guest_call(c, 0x80062de8, 0x8006ded0);
    R(A0) = R(S0);
    guest_call(c, 0x80062de8, 0x8006ded8);
    guest_call(c, 0x8002b62c, 0x8006dee0);
    guest_call(c, 0x8002d554, 0x8006dee8);
    set_address(c, S0, 0x800d7630);
    R(A0) = R(S0);
    guest_call(c, 0x8002ac70, 0x8006def8);
    R(A0) = R(S0);
    guest_call(c, 0x8002ada0, 0x8006df00);
    set_address(c, A0, 0x8008899c);
    guest_call(c, 0x8007a400, 0x8006df10); /* SetColorMatrix */
    set_reg(c, A0, 0x88);
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    set_reg(c, V0, guest_hi(0x8008f07c));
    load_half(c, V0, 0x8008f07c);
    set_reg(c, A3, guest_hi(0x8008f078));
    load_signed_half(c, A3, 0x8008f078);
    set_reg(c, V1, 0x1f4);
    store_word(c, R(SP) + 0x10, R(V1));
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, sra(R(V0), 16));
    MEM_W32(R(SP) + 0x14, R(V0));
    guest_call(c, 0x8002ad3c, 0x8006df48);
    set_reg(c, A0, guest_hi(0x8008f078));
    load_half(c, A0, 0x8008f078);
    set_reg(c, A1, guest_hi(0x8008f07c));
    load_half(c, A1, 0x8008f07c);
    R(A2) = R(SP) + 0x18;
    guest_call(c, 0x80024b70, 0x8006df60);
    if (!guest_branch(c, R(V0) == 0)) {
        load_half(c, V0, R(SP) + 0x20);
        store_half_at(c, 0x800d7632, R(V0));
        store_half_at(c, 0x800d764a, R(V0));
    }
    load_word_hi(c, S0, 0x800ce9c4);
    guest_nop(c);
    if (!guest_branch(c, R(S0) == 0)) {
        load_byte(c, V0, R(S0) + 0x388);
        load_word(c, V1, R(GP) + 0x244);
        set_reg(c, V0, R(V0) << 5);
        set_reg(c, AT, guest_hi(0x800ceb44));
        set_reg(c, AT, R(AT) + R(V0));
        load_word(c, V0, R(AT) + lo(0x800ceb44));
        guest_nop(c);
        store_word(c, R(S0) + 0x20, R(V0));
        load_word(c, V0, R(V1));
        set_reg(c, V1, 0x40000000);
        set_reg(c, V0, R(V0) & R(V1));
        const bool normal = R(V0) == 0;
        R(A1) = 0;
        if (!guest_branch(c, normal)) {
            set_reg(c, A0, R(S0));
            set_reg(c, A1, 1);
            R(A2) = 0;
            guest_call(c, 0x80043cbc, 0x8006dfd4);
            R(A0) = R(S0);
            guest_branch(c, true); /* j and its delay slot */
        } else {
            set_reg(c, A0, R(S0));
            R(A2) = 0;
            guest_call(c, 0x80043cbc, 0x8006dfe8);
            set_reg(c, V1, guest_hi(0x8008f078));
            load_half(c, V1, 0x8008f078);
            set_reg(c, A0, guest_hi(0x8008f0bc));
            load_half(c, A0, 0x8008f0bc);
            set_reg(c, V0, guest_hi(0x8008f07c));
            load_half(c, V0, 0x8008f07c);
            set_reg(c, A1, guest_hi(0x8008f0c0));
            load_half(c, A1, 0x8008f0c0);
            set_reg(c, A0, R(V1) - R(A0));
            R(A1) = R(V0) - R(A1);
            guest_call(c, 0x80047684, 0x8006e014); /* ratan2 */
            load_word(c, V1, R(S0) + 0x20);
            set_reg(c, V0, R(V0) << 4);
            store_word(c, R(V1) + 0x48, R(V0));
            set_reg(c, A0, R(S0));
        }
        set_reg(c, A1, 0);
        set_reg(c, V0, guest_hi(0x8008f078));
        load_half(c, V0, 0x8008f078);
        set_reg(c, V1, guest_hi(0x8008f07c));
        load_half(c, V1, 0x8008f07c);
        set_reg(c, V0, R(V0) << 8);
        set_reg(c, V1, R(V1) << 8);
        store_word(c, R(S0) + 0x27c, R(V0));
        MEM_W32(R(S0) + 0x284, R(V1));
        guest_call(c, 0x80039f00, 0x8006e04c);
        set_address(c, A1, 0x800d7630);
        R(A0) = R(S0);
        guest_call(c, 0x800470dc, 0x8006e05c);
    }
    set_address(c, A0, 0x800d7630);
    guest_call(c, 0x8002b3d0, 0x8006e06c);
    set_reg(c, V0, 0);
    guest_leave(c, 0x38, 0x30, 16, 17, 0x28);
    return true;
}
/* Load the whole CD file named by the prefix at gp+0x218, a0 and the suffix at 0x8008efbc
 * into a new allocation rounded to sectors; the allocation, or 0. */
bool nc_psx2_8006BC18(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x70);
    set_reg(c, A1, R(A0));
    store_word(c, R(SP) + 0x64, R(S1));
    set_reg(c, S1, R(SP) + 0x38);
    load_half(c, V0, R(GP) + 0x218);
    set_reg(c, A0, R(S1));
    store_word(c, R(SP) + 0x68, R(RA));
    store_word(c, R(SP) + 0x60, R(S0));
    MEM_W16(R(SP) + 0x38, (u16)R(V0));
    guest_call(c, 0x8007297c, 0x8006bc40); /* strcat */
    set_address(c, A1, 0x8008efbc);
    R(A0) = R(S1);
    guest_call(c, 0x8007297c, 0x8006bc50);
    set_reg(c, A0, R(SP) + 0x20);
    R(A1) = R(S1);
    guest_call(c, 0x8007fe60, 0x8006bc5c); /* CdSearchFile */
    if (!guest_branch(c, R(V0) != 0))
        guest_call(c, 0x8006b9fc, 0x8006bc6c);
    load_word(c, V0, R(SP) + 0x24);
    guest_nop(c);
    set_reg(c, A0, R(V0) + 0x7ff);
    const bool positive = (s32)R(A0) >= 0;
    R(A0) = sra(R(A0), 11);
    if (!guest_branch(c, positive)) {
        set_reg(c, A0, R(V0) + 0xffe);
        set_reg(c, A0, sra(R(A0), 11));
    }
    set_reg(c, A0, R(A0) << 11);
    R(A1) = 0;
    guest_call(c, 0x80062424, 0x8006bc94);
    set_reg(c, S0, R(V0));
    const bool failed = R(S0) == 0;
    R(V0) = R(S0);
    if (!guest_branch(c, failed)) {
        load_word(c, V0, R(SP) + 0x28);
        load_word(c, V1, R(SP) + 0x2c);
        load_word(c, A0, R(SP) + 0x30);
        load_word(c, A1, R(SP) + 0x34);
        store_word(c, R(SP) + 0x10, R(V0));
        store_word(c, R(SP) + 0x14, R(V1));
        store_word(c, R(SP) + 0x18, R(A0));
        store_word(c, R(SP) + 0x1c, R(A1));
        set_reg(c, A0, R(S1));
        load_word(c, A2, R(SP) + 0x20);
        load_word(c, A3, R(SP) + 0x24);
        R(A1) = R(S0);
        guest_call(c, 0x8006ba44, 0x8006bcd4);
        set_reg(c, V0, R(S0));
    }
    guest_leave(c, 0x70, 0x68, 16, 17, 0x60);
    return true;
}

/* Install the sound bank at a0: copy its 0xb8-byte header to 0x800d7c38 (word or unaligned
 * copy), reset the SPU, upload each of its *a0 samples (12-byte entries at 0x80091944) and
 * free the bank. */
bool nc_psx2_8006CDE4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x30, R(S6));
    set_reg(c, S6, R(A0));
    set_address(c, A3, 0x800d7c38);
    set_reg(c, A2, R(S6) + 8);
    set_reg(c, V0, R(A2) | R(A3));
    set_reg(c, V0, R(V0) & 3);
    store_word(c, R(SP) + 0x34, R(RA));
    for (unsigned reg = S5; reg >= S1; reg--)
        store_word(c, R(SP) + 0x18 + 4 * (reg - S0), R(reg));
    const bool aligned = R(V0) == 0;
    MEM_W32(R(SP) + 0x18, R(S0));
    const unsigned regs[4] = {V0, V1, A0, A1};
    if (!guest_branch(c, aligned)) {
        set_reg(c, T0, R(S6) + 0xb8);
        bool more;
        do {
            for (unsigned i = 0; i < 4; i++) {
                load_left(c, regs[i], R(A2) + 4 * i + 3);
                load_right(c, regs[i], R(A2) + 4 * i);
            }
            for (unsigned i = 0; i < 4; i++) {
                store_left(c, R(A3) + 4 * i + 3, R(regs[i]));
                store_right(c, R(A3) + 4 * i, R(regs[i]));
            }
            set_reg(c, A2, R(A2) + 0x10);
            more = R(A2) != R(T0);
            R(A3) += 0x10;
        } while (guest_branch(c, more));
        guest_branch(c, true); /* j and its nop delay slot */
    } else {
        set_reg(c, T0, R(S6) + 0xb8);
        bool more;
        do {
            for (unsigned i = 0; i < 4; i++)
                load_word(c, regs[i], R(A2) + 4 * i);
            for (unsigned i = 0; i < 4; i++)
                store_word(c, R(A3) + 4 * i, R(regs[i]));
            set_reg(c, A2, R(A2) + 0x10);
            more = R(A2) != R(T0);
            R(A3) += 0x10;
        } while (guest_branch(c, more));
    }
    load_left(c, V0, R(A2) + 3);
    load_right(c, V0, R(A2));
    load_left(c, V1, R(A2) + 7);
    load_right(c, V1, R(A2) + 4);
    store_left(c, R(A3) + 3, R(V0));
    store_right(c, R(A3), R(V0));
    store_left(c, R(A3) + 7, R(V1));
    nc_swr(c, R(A3) + 4, R(V1));
    guest_call(c, 0x8006bdfc, 0x8006ced0);
    set_reg(c, S1, R(S6) + 0xc0);
    load_word(c, S5, R(S6));
    guest_nop(c);
    const bool empty = R(S5) == 0;
    R(S2) = 0;
    if (!guest_branch(c, empty)) {
        set_address(c, S0, 0x80091944);
        set_reg(c, S4, 0);
        bool more;
        do {
            set_reg(c, AT, guest_hi(0x80091948));
            set_reg(c, AT, R(AT) + R(S4));
            store_word(c, R(AT) + lo(0x80091948), R(S1));
            load_word(c, S3, R(S1) + 0xc);
            R(A0) = R(S0);
            guest_call(c, 0x8006bef8, 0x8006cf08);
            const bool failed = R(V0) == 0;
            R(V0) = R(S1) + R(S3);
            if (!guest_branch(c, failed)) {
                R(A0) = R(S0);
                guest_call(c, 0x8006be58, 0x8006cf18);
                set_reg(c, V0, R(S1) + R(S3));
            }
            set_reg(c, S1, R(V0) + 0x30);
            set_reg(c, S0, R(S0) + 0xc);
            set_reg(c, S2, R(S2) + 1);
            set_reg(c, V0, R(S2) < R(S5));
            more = R(V0) != 0;
            R(S4) += 0xc;
        } while (guest_branch(c, more));
    }
    R(A0) = R(S6);
    guest_call(c, 0x800624b0, 0x8006cf3c);
    guest_leave(c, 0x38, 0x34, 16, 22, 0x18);
    return true;
}

/* Stun the actor a0 (unless it is one of types 0x10 and 0x16, or already stunned): stop it,
 * push it back, and play its stun sound. */
bool nc_psx2_8006F470(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S1));
    load_byte(c, V1, R(S0) + 0x388);
    set_reg(c, V0, 0x10);
    bool immune = R(V1) == R(V0);
    R(V0) = 0x16;
    if (!guest_branch(c, immune)) {
        immune = R(V1) == R(V0);
        R(S1) = 0x20000000;
        if (!guest_branch(c, immune)) {
            load_word(c, V0, R(S0) + 0x2cc);
            guest_nop(c);
            set_reg(c, V0, R(V0) & R(S1));
            if (!guest_branch(c, R(V0) != 0)) {
                guest_call(c, 0x8003c778, 0x8006f4b8);
                set_reg(c, A0, R(S0));
                set_reg(c, A2, 0x4000);
                load_word(c, V0, R(S0) + 0x2cc);
                load_word_hi(c, A1, 0x8008ef10);
                set_reg(c, V0, R(V0) | R(S1));
                store_word(c, R(S0) + 0x2cc, R(V0));
                load_word(c, V0, R(S0) + 0x330);
                set_reg(c, V1, 0x02000000);
                store_half(c, R(S0) + 0x35a, 0);
                store_word(c, R(S0) + 0x314, R(A1));
                set_reg(c, V0, R(V0) | R(V1));
                store_word(c, R(S0) + 0x330, R(V0));
                set_reg(c, V0, 0x1f00);
                store_word(c, R(SP) + 0x10, R(V0));
                load_word(c, A1, R(S0) + 0x20);
                R(A3) = 0;
                guest_call(c, 0x8005162c, 0x8006f500);
                set_reg(c, A0, R(S0));
                set_reg(c, A1, 0x4000);
                R(A2) = 0x1f00;
                guest_call(c, 0x800513b4, 0x8006f510);
                set_reg(c, A1, 0x2fff);
                set_reg(c, A2, 2);
                set_reg(c, A0, guest_hi(0x800d7c64));
                load_signed_half(c, A0, 0x800d7c64);
                R(A3) = 0;
                guest_call(c, 0x8006c2e4, 0x8006f528);
            }
            store_half(c, R(S0) + 0x2a0, 0);
            store_half(c, R(S0) + 0x29c, 0);
        }
    }
    guest_leave(c, 0x28, 0x20, 16, 17, 0x18);
    return true;
}

/* Name the save file on port 0 after the card's state: the new-save name when 80070A3C reports
 * an unformatted card (0x10) that formats, the plain name otherwise. */
bool nc_psx2_80072314(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, 0);
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    load_word(c, S1, R(A0));
    R(A0) = 0;
    guest_call(c, 0x80070a3c, 0x80072334);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, V1, 0x10);
    const bool other = R(V0) != R(V1);
    R(V0) = R(S0) & 0xff;
    if (!guest_branch(c, other)) {
        R(A0) = 0;
        guest_call(c, 0x80070bec, 0x8007234c);
        set_reg(c, S0, R(V0));
        set_reg(c, V0, R(S0) & 0xff);
    }
    if (!guest_branch(c, R(V0) == 0)) {
        load_word(c, V0, R(S1) + 0x70);
        set_address(c, A2, 0x800194d8);
        const unsigned regs[3] = {V1, A0, A1};
        for (unsigned i = 0; i < 3; i++) {
            load_left(c, regs[i], R(A2) + 4 * i + 3);
            load_right(c, regs[i], R(A2) + 4 * i);
        }
        for (unsigned i = 0; i < 3; i++) {
            store_left(c, R(V0) + 4 * i + 3, R(regs[i]));
            store_right(c, R(V0) + 4 * i, R(regs[i]));
        }
        load_left(c, V1, R(A2) + 0xf);
        load_right(c, V1, R(A2) + 0xc);
        load_signed_byte(c, A0, R(A2) + 0x10);
        store_left(c, R(V0) + 0xf, R(V1));
        store_right(c, R(V0) + 0xc, R(V1));
        store_byte(c, R(V0) + 0x10, R(A0));
        guest_branch(c, true); /* j and its nop delay slot */
    } else {
        load_word(c, V0, R(S1) + 0x70);
        set_address(c, A2, 0x800194ec);
        const unsigned regs[3] = {V1, A0, A1};
        for (unsigned k = 0; k < 2; k++) {
            for (unsigned i = 0; i < 3; i++) {
                load_left(c, regs[i], R(A2) + 0xc * k + 4 * i + 3);
                load_right(c, regs[i], R(A2) + 0xc * k + 4 * i);
            }
            for (unsigned i = 0; i < 3; i++) {
                store_left(c, R(V0) + 0xc * k + 4 * i + 3, R(regs[i]));
                store_right(c, R(V0) + 0xc * k + 4 * i, R(regs[i]));
            }
        }
        load_signed_byte(c, V1, R(A2) + 0x18);
        guest_nop(c);
        store_byte(c, R(V0) + 0x18, R(V1));
    }
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* Copy one 40x40 tile of the loading animation per even frame (counter at gp+0x2c0, 96 steps)
 * from the frame buffer at (260, 180). */
bool nc_psx2_80072448(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_byte(c, V1, R(GP) + 0x2c0);
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(RA));
    set_reg(c, A0, R(V1) >> 1);
    set_reg(c, V0, R(V1) & 1);
    const bool even = R(V0) == 0;
    R(A1) = R(A0);
    if (!guest_branch(c, even)) {
        set_reg(c, V0, R(V1) + 1);
        store_byte(c, R(GP) + 0x2c0, R(V0));
        set_reg(c, V0, R(V0) & 0xff);
        R(V1) = 0x60;
        guest_branch(c, true); /* j and its delay slot */
    } else {
        set_reg(c, V1, R(A0) & 7);
        set_reg(c, V0, R(V1) << 2);
        set_reg(c, V0, R(V0) + R(V1));
        set_reg(c, V0, R(V0) << 3);
        set_reg(c, V1, R(A1) >> 3);
        store_half(c, R(SP) + 0x10, R(V0));
        set_reg(c, V0, R(V1) << 2);
        set_reg(c, V0, R(V0) + R(V1));
        set_reg(c, V0, R(V0) << 3);
        set_reg(c, V0, R(V0) + 0x100);
        store_half(c, R(SP) + 0x12, R(V0));
        set_reg(c, V0, 0x28);
        set_reg(c, A0, R(SP) + 0x10);
        set_reg(c, A1, 0x104);
        set_reg(c, A2, 0xb4);
        store_half(c, R(SP) + 0x14, R(V0));
        MEM_W16(R(SP) + 0x16, (u16)R(V0));
        guest_call(c, 0x800761dc, 0x800724c0); /* MoveImage */
        load_byte(c, V0, R(GP) + 0x2c0);
        set_reg(c, V1, 0x60);
        set_reg(c, V0, R(V0) + 1);
        store_byte(c, R(GP) + 0x2c0, R(V0));
        set_reg(c, V0, R(V0) & 0xff);
    }
    if (!guest_branch(c, R(V0) != R(V1)))
        store_byte(c, R(GP) + 0x2c0, 0);
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}
/* Draw the event log: sort the five events at 0x800ca7e4 newest first, print the player's
 * map cell and one line per event (who, by whom) into the text records at 0x800887bc,
 * dropping events older than 6000 frames, and show the list when nothing hides it. */
bool nc_psx2_800690F4(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x80);
    store_word(c, R(SP) + 0x78, R(FP));
    set_reg(c, FP, R(A0));
    store_word(c, R(SP) + 0x6c, R(S5));
    set_reg(c, S5, 0x14);
    store_word(c, R(SP) + 0x68, R(S4));
    set_address(c, S4, 0x800ca7e4);
    store_word(c, R(SP) + 0x60, R(S2));
    set_reg(c, S2, 0);
    set_reg(c, T1, R(S4));
    set_reg(c, A3, R(S4));
    set_reg(c, T0, 0);
    store_word(c, R(SP) + 0x7c, R(RA));
    store_word(c, R(SP) + 0x74, R(S7));
    store_word(c, R(SP) + 0x70, R(S6));
    store_word(c, R(SP) + 0x64, R(S3));
    store_word(c, R(SP) + 0x5c, R(S1));
    store_word(c, R(SP) + 0x58, R(S0));
    bool again;
    do {
        set_reg(c, AT, guest_hi(0x800ca7e8));
        set_reg(c, AT, R(AT) + R(T0));
        load_word(c, V0, R(AT) + lo(0x800ca7e8));
        guest_nop(c);
        if (!guest_branch(c, R(V0) == 0)) {
            set_reg(c, S1, R(S2) + 1);
            set_reg(c, V0, (s32)R(S1) < 5);
            const bool last = R(V0) == 0;
            R(A1) = R(S2);
            if (!guest_branch(c, last)) {
                set_reg(c, V0, R(S1) << 2);
                set_reg(c, V0, R(V0) + R(S1));
                set_reg(c, A0, R(V0) << 2);
                bool more;
                do {
                    set_reg(c, AT, guest_hi(0x800ca7e8));
                    set_reg(c, AT, R(AT) + R(A0));
                    load_word(c, V0, R(AT) + lo(0x800ca7e8));
                    guest_nop(c);
                    const bool empty = R(V0) == 0;
                    R(V0) = R(A1) << 2;
                    if (!guest_branch(c, empty)) {
                        set_reg(c, V0, R(V0) + R(A1));
                        set_reg(c, V0, R(V0) << 2);
                        set_reg(c, AT, guest_hi(0x800ca7f4));
                        set_reg(c, AT, R(AT) + R(A0));
                        load_word(c, V1, R(AT) + lo(0x800ca7f4));
                        set_reg(c, AT, guest_hi(0x800ca7f4));
                        set_reg(c, AT, R(AT) + R(V0));
                        load_word(c, V0, R(AT) + lo(0x800ca7f4));
                        guest_nop(c);
                        set_reg(c, V1, (s32)R(V1) < (s32)R(V0));
                        if (!guest_branch(c, R(V1) == 0))
                            set_reg(c, A1, R(S1));
                    }
                    set_reg(c, S1, R(S1) + 1);
                    set_reg(c, V0, (s32)R(S1) < 5);
                    more = R(V0) != 0;
                    R(A0) += 0x14;
                } while (guest_branch(c, more));
            }
            /* Swap the newest remaining event into slot s2. */
            set_reg(c, V0, R(A1) << 2);
            set_reg(c, V0, R(V0) + R(A1));
            set_reg(c, V0, R(V0) << 2);
            set_reg(c, V0, R(V0) + R(T1));
            const u32 newest = R(V0), slot = R(A3), temp = R(SP) + 0x38;
            copy_event(c, temp, newest);
            copy_event(c, newest, slot);
            const unsigned regs[4] = {V0, V1, A0, A1};
            for (unsigned i = 0; i < 4; i++)
                load_word(c, regs[i], temp + 4 * i);
            for (unsigned i = 0; i < 4; i++)
                store_word(c, slot + 4 * i, R(regs[i]));
            load_word(c, V0, temp + 0x10);
            guest_nop(c);
            store_word(c, slot + 0x10, R(V0));
        }
        set_reg(c, A3, R(A3) + 0x14);
        set_reg(c, S2, R(S2) + 1);
        set_reg(c, V0, (s32)R(S2) < 5);
        again = R(V0) != 0;
        R(T0) += 0x14;
    } while (guest_branch(c, again));
    /* The player's map cell. */
    load_word_hi(c, V1, 0x800ce9c4);
    guest_nop(c);
    load_word(c, V0, R(V1) + 0x27c);
    guest_nop(c);
    set_reg(c, A2, sra(R(V0), 8));
    if (!guest_branch(c, (s32)R(A2) >= 0))
        set_reg(c, A2, R(A2) + 0x3ff);
    load_word(c, V0, R(V1) + 0x284);
    guest_nop(c);
    set_reg(c, V0, sra(R(V0), 8));
    {
        const bool positive = (s32)R(V0) >= 0;
        R(A2) = sra(R(A2), 10);
        if (!guest_branch(c, positive))
            set_reg(c, V0, R(V0) + 0x3ff);
    }
    set_address(c, A1, 0x80018f84);
    set_reg(c, A3, sra(R(V0), 10));
    set_reg(c, S1, 1);
    set_reg(c, S2, 0);
    set_reg(c, S6, R(SP) + 0x28);
    set_address(c, S7, 0x80081850);
    load_word_hi(c, A0, 0x800887bc);
    R(S0) = R(S4) + 4;
    guest_call(c, SPRINTF, 0x800692e4);
    load_word_hi(c, V0, 0x800887c0);
    set_reg(c, S3, 0x1c);
    store_half_at(c, 0x800887c4, R(S5));
    set_reg(c, S5, R(S5) + 0x12);
    set_reg(c, V0, R(V0) | 1);
    store_word_at(c, 0x800887c0, R(V0));
    do {
        load_word(c, V0, R(S0));
        guest_nop(c);
        if (!guest_branch(c, R(V0) == 0)) {
            load_byte(c, V0, R(V0) + 0x388);
            guest_nop(c);
            set_reg(c, V0, R(V0) << 2);
            set_reg(c, V0, R(V0) + R(S7));
            load_word(c, A1, R(V0));
            R(A0) = R(S6);
            guest_call(c, STRCPY, 0x80069334);
            load_word(c, V0, R(S4));
            guest_nop(c);
            const bool alone = R(V0) == 0;
            R(A3) = R(S6);
            if (!guest_branch(c, alone)) {
                load_byte(c, V0, R(V0) + 0x388);
                guest_nop(c);
                set_reg(c, V0, R(V0) << 2);
                set_reg(c, V0, R(V0) + R(S7));
                load_word(c, A1, R(V0));
                R(A0) = R(SP) + 0x18;
                guest_call(c, STRCPY, 0x80069360);
                set_reg(c, AT, guest_hi(0x800887bc));
                set_reg(c, AT, R(AT) + R(S3));
                load_word(c, A0, R(AT) + lo(0x800887bc));
                store_word(c, R(SP) + 0x10, R(S6));
                load_word(c, V0, R(S0) + 8);
                set_address(c, A1, 0x80018f94);
                store_word(c, R(SP) + 0x14, R(V0));
                load_word(c, A2, R(S0) + 4);
                R(A3) = R(SP) + 0x18;
                guest_branch(c, true); /* j and its delay slot */
            } else {
                set_reg(c, AT, guest_hi(0x800887bc));
                set_reg(c, AT, R(AT) + R(S3));
                load_word(c, A0, R(AT) + lo(0x800887bc));
                load_word(c, V0, R(S0) + 8);
                set_address(c, A1, 0x80018fa4);
                store_word(c, R(SP) + 0x10, R(V0));
                load_word(c, A2, R(S0) + 4);
            }
            guest_call(c, SPRINTF, 0x800693b4);
            load_word_hi(c, V0, 0x8008ef10);
            load_word(c, V1, R(S0) + 0xc);
            guest_nop(c);
            set_reg(c, V0, R(V0) - R(V1));
            set_reg(c, V0, (s32)R(V0) < 0x1771);
            if (!guest_branch(c, R(V0) != 0))
                store_word(c, R(S0), 0);
            set_reg(c, AT, guest_hi(0x800887c4));
            set_reg(c, AT, R(AT) + R(S3));
            store_half(c, R(AT) + lo(0x800887c4), R(S5));
            set_reg(c, S3, R(S3) + 0x1c);
            set_reg(c, S1, R(S1) + 1);
            set_reg(c, S5, R(S5) + 0x12);
        }
        set_reg(c, S2, R(S2) + 1);
        set_reg(c, S0, R(S0) + 0x14);
        set_reg(c, V0, (s32)R(S2) < 5);
        again = R(V0) != 0;
        R(S4) += 0x14;
    } while (guest_branch(c, again));
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V1, R(A0) + 4);
    set_reg(c, V0, 0x03000000);
    set_reg(c, V0, R(V1) & R(V0));
    if (guest_branch(c, R(V0) != 0))
        goto out;
    load_word(c, A0, R(A0));
    guest_nop(c);
    set_reg(c, V0, R(A0) & 0x30);
    {
        const bool busy = R(V0) != 0;
        R(V0) = 0xc0000000;
        if (guest_branch(c, busy))
            goto out;
    }
    set_reg(c, V0, 0xc0009840);
    set_reg(c, V0, R(A0) & R(V0));
    {
        const bool busy = R(V0) != 0;
        R(V0) = R(V1) & 0x40;
        if (guest_branch(c, busy))
            goto out;
        const bool paused = R(V0) != 0;
        R(V0) = R(V1) & 0x10;
        if (guest_branch(c, paused))
            goto out;
        const bool shown = R(V0) != 0;
        R(A0) = R(FP);
        if (guest_branch(c, shown))
            goto out;
    }
    set_address(c, A1, 0x80088868);
    store_half(c, R(A1), R(S1));
    set_reg(c, A1, R(A1) - 4);
    R(A2) = 2;
    guest_call(c, 0x80063b70, 0x8006946c);
    {
        const bool none = (s32)R(S1) <= 0;
        R(S2) = 0;
        if (!guest_branch(c, none)) {
            set_reg(c, A0, UINT32_MAX);
            set_reg(c, V1, 0);
            bool more;
            do {
                set_reg(c, AT, guest_hi(0x800887d0));
                set_reg(c, AT, R(AT) + R(V1));
                store_word(c, R(AT) + lo(0x800887d0), R(A0));
                set_reg(c, S2, R(S2) + 1);
                set_reg(c, V0, (s32)R(S2) < (s32)R(S1));
                more = R(V0) != 0;
                R(V1) += 0x1c;
            } while (guest_branch(c, more));
        }
    }
out:
    load_word(c, RA, R(SP) + 0x7c);
    load_word(c, FP, R(SP) + 0x78);
    for (unsigned reg = S7; reg + 1 > S0; reg--)
        load_word(c, reg, R(SP) + 0x58 + 4 * (reg - S0));
    set_reg(c, SP, R(SP) + 0x80);
    guest_return(c);
    return true;
}
/* sprintf(*s1, format, a2) after `routine` returns the value: one option line of 80063548. */
static void format_option(CPUState *c, u32 routine, u32 resume, u32 format) {
    guest_call(c, routine, resume);
    load_word(c, A0, R(S1));
    set_address(c, A1, format);
    R(A2) = R(V0);
    guest_call(c, SPRINTF, resume + 0x14);
}

/* a0 % 7 through the 0x92492493 reciprocal in s6, then 80063388(a0 & 0xff, *s1, which): one
 * digit of the date line. a0 holds the dividend; `resume` follows the jal. */
static void date_digit(CPUState *c, u32 which, u32 resume) {
    nc_mult(c, R(A0), R(S6));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A2, which);
    load_word(c, A1, R(S1));
    set_reg(c, V0, sra(R(A0), 31));
    set_reg(c, T0, c->hi);
    set_reg(c, V1, R(T0) + R(A0));
    set_reg(c, V1, sra(R(V1), 2));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) - R(V0));
    R(A0) &= 0xff;
    guest_call(c, 0x80063388, resume);
}

/* Lay out the menu a0 (count at +4, 28-byte items at *a0): center the visible items
 * vertically, fill in each item's value from the settings or the game state, format the
 * dynamic texts, measure every line with the glyph widths and center it. */
bool nc_psx2_80063548(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x58);
    store_word(c, R(SP) + 0x44, R(S5));
    set_reg(c, S5, R(A0));
    store_word(c, R(SP) + 0x4c, R(S7));
    set_reg(c, S7, 0x140);
    store_word(c, R(SP) + 0x50, R(FP));
    load_word(c, V0, R(GP) + 0x244);
    set_reg(c, V1, 0x20000000);
    store_word(c, R(SP) + 0x54, R(RA));
    store_word(c, R(SP) + 0x48, R(S6));
    for (unsigned reg = S4; reg + 1 > S0; reg--)
        store_word(c, R(SP) + 0x30 + 4 * (reg - S0), R(reg));
    load_word(c, V0, R(V0));
    load_signed_half(c, A0, R(S5) + 4);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool narrow = R(V0) == 0;
        R(FP) = 0x84;
        if (!guest_branch(c, narrow)) {
            set_reg(c, S7, 0x280);
            set_reg(c, FP, 0x108);
        }
    }
    load_word(c, S1, R(S5));
    {
        const bool empty = (s32)R(A0) <= 0;
        R(S2) = 0;
        if (!guest_branch(c, empty)) {
            set_reg(c, A1, 0x02000000);
            set_reg(c, V1, R(A0));
            bool more;
            do {
                load_word(c, V0, R(S1) + 4);
                guest_nop(c);
                set_reg(c, V0, R(V0) & R(A1));
                if (!guest_branch(c, R(V0) == 0))
                    set_reg(c, A0, R(A0) - 1);
                set_reg(c, S2, R(S2) + 1);
                set_reg(c, V0, (s32)R(S2) < (s32)R(V1));
                more = R(V0) != 0;
                R(S1) += 0x1c;
            } while (guest_branch(c, more));
        }
    }
    set_reg(c, V0, R(A0) << 1);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) - R(A0));
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, V1, 0xf0);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V1, sra(R(V1), 1));
    set_reg(c, V0, R(V1) << 16);
    set_reg(c, S3, sra(R(V0), 16));
    load_word(c, S1, R(S5));
    load_signed_half(c, V0, R(S5) + 4);
    set_reg(c, S2, 0);
    {
        const bool empty = (s32)R(V0) <= 0;
        MEM_W16(R(S5) + 8, (u16)R(V1));
        if (guest_branch(c, empty))
            goto done;
    }
    set_address(c, S4, 0x800cc006);
    set_reg(c, S6, 0x92490000);
    set_reg(c, S6, 0x92492493);
    set_reg(c, S0, R(S1) + 8);
    bool again;
    do {
        load_word(c, V1, R(S0) - 4);
        set_reg(c, V0, 0x02000000);
        set_reg(c, V0, R(V1) & R(V0));
        {
            const bool hidden = R(V0) != 0;
            R(V0) = R(V1) & 0x20;
            if (guest_branch(c, hidden))
                goto next;
        }
        {
            const bool plain = R(V0) == 0;
            R(V0) = R(V1) & 0x40;
            if (!guest_branch(c, plain)) {
                /* A slider: its value from the settings, then centered with a fixed width. */
                if (!guest_branch(c, R(V0) == 0)) {
                    load_word(c, V0, R(GP) + 0x244);
                    guest_nop(c);
                    load_half(c, V0, R(V0) + 8);
                    guest_nop(c);
                    store_half(c, R(S0) + 8, R(V0));
                }
                load_word(c, V0, R(S0) - 4);
                set_reg(c, V1, 0x00020000);
                set_reg(c, V0, R(V0) & R(V1));
                if (!guest_branch(c, R(V0) == 0)) {
                    load_word(c, V0, R(GP) + 0x244);
                    guest_nop(c);
                    load_half(c, V0, R(V0) + 0xa);
                    guest_nop(c);
                    store_half(c, R(S0) + 8, R(V0));
                }
                load_word(c, V0, R(S0) - 4);
                guest_nop(c);
                set_reg(c, V0, R(V0) & 0x80);
                const bool no_text = R(V0) == 0;
                R(V1) = R(S3) + 6;
                if (!guest_branch(c, no_text)) {
                    load_word(c, V0, R(GP) + 0x244);
                    set_address(c, A1, 0x8008ef68);
                    load_half(c, V0, R(V0) + 0xc);
                    load_word(c, A0, R(S0) + 0x14);
                    set_reg(c, A2, R(V0) << 16);
                    set_reg(c, A2, sra(R(A2), 16));
                    MEM_W16(R(S0) + 8, (u16)R(V0));
                    guest_call(c, SPRINTF, 0x800636c4);
                    set_reg(c, V1, R(S3) + 6);
                }
                set_reg(c, S3, R(S3) + 0x16);
                set_reg(c, V0, R(S7) - R(FP));
                set_reg(c, V0, sra(R(V0), 1));
                store_half(c, R(S0) + 2, R(V0));
                MEM_W16(R(S0), (u16)R(V1));
                guest_branch(c, true); /* j and its delay slot */
                goto next;
            }
        }
        set_reg(c, V0, R(V1) & 0x800);
        if (!guest_branch(c, R(V0) == 0)) {
            load_word(c, V0, R(GP) + 0x244);
            guest_nop(c);
            load_byte(c, V0, R(V0) + 0x18);
            guest_nop(c);
            store_half(c, R(S0) + 8, R(V0));
        }
        load_word(c, V0, R(S0) - 4);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x1000);
        if (!guest_branch(c, R(V0) == 0)) {
            load_word(c, V0, R(GP) + 0x244);
            guest_nop(c);
            load_byte(c, V0, R(V0) + 0x19);
            guest_nop(c);
            store_half(c, R(S0) + 0xa, R(V0));
        }
        load_word(c, V0, R(S0) - 4);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x200);
        if (!guest_branch(c, R(V0) == 0))
            format_option(c, 0x80052c40, 0x80063744, 0x80018e2c);
        load_word(c, V0, R(S0) - 4);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x100);
        if (!guest_branch(c, R(V0) == 0))
            format_option(c, 0x80052bd8, 0x80063774, 0x80018e40);
        load_word(c, V0, R(S0) - 4);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x400);
        if (!guest_branch(c, R(V0) == 0)) {
            load_word(c, A0, R(S1));
            set_reg(c, A2, guest_hi(0x800cc014));
            load_signed_half(c, A2, 0x800cc014);
            set_reg(c, A3, guest_hi(0x800cc016));
            load_signed_half(c, A3, 0x800cc016);
            set_address(c, A1, 0x80018e50);
            guest_call(c, SPRINTF, 0x800637c0);
        }
        load_word(c, V0, R(S0) - 4);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 0x2000);
        if (!guest_branch(c, R(V0) == 0)) {
            load_signed_half(c, V1, R(S0) + 8);
            load_word(c, A0, R(S1));
            set_reg(c, V0, R(V1) << 1);
            set_reg(c, V0, R(V0) + R(V1));
            set_reg(c, V0, R(V0) << 2);
            set_reg(c, AT, guest_hi(0x800818e8));
            set_reg(c, AT, R(AT) + R(V0));
            load_word(c, A2, R(AT) + lo(0x800818e8));
            set_address(c, A1, 0x80018e14);
            guest_call(c, SPRINTF, 0x80063804);
        }
        load_word(c, V0, R(S0) - 4);
        set_reg(c, V1, 0x00100000);
        set_reg(c, V0, R(V0) & R(V1));
        {
            const bool no_date = R(V0) == 0;
            R(A2) = 0;
            if (!guest_branch(c, no_date)) {
                /* The cheat code line: eight digits from the frame count and settings. */
                set_reg(c, V0, guest_hi(0x800d7c22));
                load_byte(c, V0, 0x800d7c22);
                load_word(c, A1, R(S1));
                set_reg(c, A0, guest_hi(0x8008ee9c));
                load_signed_half(c, A0, 0x8008ee9c);
                set_reg(c, V0, R(V0) & 1);
                set_reg(c, V0, R(V0) << 2);
                set_reg(c, A0, R(A0) + 1);
                set_reg(c, A0, R(A0) & 0x18);
                set_reg(c, A0, sra(R(A0), 3));
                R(A0) |= R(V0);
                guest_call(c, 0x80063388, 0x80063848);
                set_reg(c, A2, 1);
                set_reg(c, A0, guest_hi(0x8008ee9c));
                load_byte(c, A0, 0x8008ee9c);
                load_word(c, A1, R(S1));
                set_reg(c, A0, R(A0) + 1);
                R(A0) &= 7;
                guest_call(c, 0x80063388, 0x80063864);
                load_signed_half(c, V0, R(S4));
                guest_nop(c);
                set_reg(c, V0, (s32)R(V0) < 0x20);
                const bool small = R(V0) != 0;
                R(A2) = 2;
                if (!guest_branch(c, small)) {
                    set_reg(c, V0, 0x1f);
                    store_half(c, R(S4), R(V0));
                }
                load_half(c, A0, R(S4));
                load_word(c, A1, R(S1));
                set_reg(c, A0, R(A0) & 0x1c);
                R(A0) >>= 2;
                guest_call(c, 0x80063388, 0x80063894);
                set_reg(c, A2, 3);
                load_byte(c, V0, R(S4));
                load_word(c, A1, R(S1));
                load_half(c, A0, R(S4) - 0x10);
                set_reg(c, V0, R(V0) & 3);
                set_reg(c, V0, R(V0) << 1);
                set_reg(c, A0, R(A0) & 2);
                set_reg(c, A0, 0 < R(A0));
                R(A0) |= R(V0);
                guest_call(c, 0x80063388, 0x800638bc);
                load_byte(c, V0, R(S4) - 0x10);
                guest_nop(c);
                set_reg(c, A1, R(V0) & 1);
                load_word(c, V0, R(GP) + 0x244);
                set_reg(c, V1, 0x08000000);
                load_word(c, V0, R(V0) + 4);
                guest_nop(c);
                set_reg(c, V0, R(V0) & R(V1));
                const bool plain = R(V0) == 0;
                R(A0) = R(A1);
                if (!guest_branch(c, plain))
                    set_reg(c, A0, R(A1) | 4);
                set_reg(c, A0, R(A0) & 0xff);
                load_word(c, A1, R(S1));
                R(A2) = 4;
                guest_call(c, 0x80063388, 0x800638f8);
                set_reg(c, A0, guest_hi(0x8008ee9c));
                load_signed_half(c, A0, 0x8008ee9c);
                load_signed_half(c, V0, R(S4));
                guest_nop(c);
                set_reg(c, A0, R(A0) + R(V0));
                date_digit(c, 5, 0x80063940);
                set_reg(c, V0, guest_hi(0x800cbff6));
                load_signed_half(c, V0, 0x800cbff6);
                set_reg(c, A0, guest_hi(0x8008ee9c));
                load_signed_half(c, A0, 0x8008ee9c);
                set_reg(c, V0, R(V0) + 2);
                set_reg(c, A0, R(A0) + R(V0));
                date_digit(c, 6, 0x8006398c);
                load_signed_half(c, A0, R(S4));
                set_reg(c, V0, guest_hi(0x800cbff6));
                load_signed_half(c, V0, 0x800cbff6);
                guest_nop(c);
                set_reg(c, A0, R(A0) + R(V0));
                date_digit(c, 7, 0x800639d4);
                load_word(c, V0, R(S1));
                guest_nop(c);
                store_byte(c, R(V0) + 8, 0);
            }
        }
        load_word(c, V0, R(S0) - 4);
        set_reg(c, V1, 0x00200000);
        set_reg(c, V0, R(V0) & R(V1));
        if (!guest_branch(c, R(V0) == 0)) {
            load_word(c, V0, R(S1));
            set_address(c, A2, 0x80018e64);
            const unsigned regs[3] = {V1, A0, A1};
            for (unsigned i = 0; i < 3; i++) {
                load_left(c, regs[i], R(A2) + 4 * i + 3);
                load_right(c, regs[i], R(A2) + 4 * i);
            }
            for (unsigned i = 0; i < 3; i++) {
                store_left(c, R(V0) + 4 * i + 3, R(regs[i]));
                store_right(c, R(V0) + 4 * i, R(regs[i]));
            }
            load_signed_byte(c, V1, R(A2) + 0xc);
            load_signed_byte(c, A0, R(A2) + 0xd);
            store_byte(c, R(V0) + 0xc, R(V1));
            store_byte(c, R(V0) + 0xd, R(A0));
            load_word(c, V0, R(GP) + 0x244);
            guest_nop(c);
            load_word(c, V0, R(V0) + 4);
            set_reg(c, V1, 0x08000000);
            set_reg(c, V0, R(V0) & R(V1));
            if (!guest_branch(c, R(V0) == 0)) {
                load_word(c, A0, R(S1));
                set_address(c, A1, 0x8008ef70);
                guest_branch(c, true); /* j and its nop delay slot */
            } else {
                load_word(c, A0, R(S1));
                set_address(c, A1, 0x8008ef78);
            }
            guest_call(c, 0x8007297c, 0x80063a84); /* strcat */
        }
        /* Measure the line and center it. */
        load_word(c, V1, R(S1));
        set_reg(c, A1, 0);
        load_byte(c, A0, R(V1));
        guest_nop(c);
        {
            const bool empty = R(A0) == 0;
            R(V1) += 1;
            if (!guest_branch(c, empty)) {
                bool more;
                do {
                    set_reg(c, V0, R(A0) & 0xff);
                    load_byte(c, A0, R(V1));
                    set_reg(c, AT, guest_hi(0x80086700));
                    set_reg(c, AT, R(AT) + R(V0));
                    load_byte(c, V0, R(AT) + lo(0x80086700));
                    set_reg(c, V1, R(V1) + 1);
                    more = R(A0) != 0;
                    R(A1) += R(V0);
                } while (guest_branch(c, more));
            }
        }
        load_word(c, V0, R(GP) + 0x244);
        guest_nop(c);
        load_word(c, V0, R(V0));
        set_reg(c, V1, 0x20000000);
        set_reg(c, V0, R(V0) & R(V1));
        {
            const bool narrow = R(V0) == 0;
            R(V0) = R(S7) - R(A1);
            if (!guest_branch(c, narrow)) {
                set_reg(c, A1, R(A1) << 1);
                set_reg(c, V0, R(S7) - R(A1));
            }
        }
        set_reg(c, V1, R(V0) >> 31);
        set_reg(c, V0, R(V0) + R(V1));
        set_reg(c, V0, sra(R(V0), 1));
        store_half(c, R(S0) + 2, R(V0));
        load_word(c, V0, R(S0) - 4);
        set_reg(c, V1, 0x01000000);
        store_half(c, R(S0) + 4, R(A1));
        store_word(c, R(S0) + 0x10, 0);
        set_reg(c, V0, R(V0) & R(V1));
        {
            const bool fixed = R(V0) != 0;
            MEM_W32(R(S0) + 0xc, 0);
            if (!guest_branch(c, fixed)) {
                store_half(c, R(S0), R(S3));
                set_reg(c, S3, R(S3) + 0x16);
            }
        }
    next:
        set_reg(c, S2, R(S2) + 1);
        set_reg(c, S0, R(S0) + 0x1c);
        load_signed_half(c, V0, R(S5) + 4);
        guest_nop(c);
        set_reg(c, V0, (s32)R(S2) < (s32)R(V0));
        again = R(V0) != 0;
        R(S1) += 0x1c;
    } while (guest_branch(c, again));
done:
    set_reg(c, A0, R(S5));
    R(A1) = 0x10;
    guest_call(c, 0x80063058, 0x80063b3c);
    load_word(c, RA, R(SP) + 0x54);
    load_word(c, FP, R(SP) + 0x50);
    for (unsigned reg = S7; reg + 1 > S0; reg--)
        load_word(c, reg, R(SP) + 0x30 + 4 * (reg - S0));
    set_reg(c, SP, R(SP) + 0x58);
    guest_return(c);
    return true;
}

/* --- relocating loaded models ------------------------------------------------------------ */

enum { RELOCATE = 0x8006a96c };

/* If the word at s0 + offset is nonzero, relocate it (jal 8006A96C with a0 in the delay
 * slot). `resume` follows the jal. */
static void relocate_field(CPUState *c, unsigned base, u32 offset, u32 target, u32 resume) {
    load_word(c, V0, R(base) + offset);
    guest_nop(c);
    if (!guest_branch(c, R(V0) == 0)) {
        R(A0) = R(base) + offset;
        guest_call(c, target, resume);
    }
}

/* Relocate the node tree at *a0: each node's links (+0, +4 next, +0xc child, +8), its record
 * (+0x38, 8006AA3C) and +0x3c, marking it done (flag 2 at +0x4d); children wait on a stack. */
bool nc_psx2_8006AB28(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x128);
    store_word(c, R(SP) + 0x118, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x124, R(RA));
    store_word(c, R(SP) + 0x120, R(S2));
    MEM_W32(R(SP) + 0x11c, R(S1));
    guest_call(c, RELOCATE, 0x8006ab44);
    load_word(c, S0, R(S0));
    guest_nop(c);
    load_byte(c, V0, R(S0) + 0x4d);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 2);
    {
        const bool done = R(V0) != 0;
        R(S2) = 0;
        if (guest_branch(c, done)) {
            guest_leave(c, 0x128, 0x124, 16, 18, 0x118);
            return true;
        }
    }
    R(S1) = R(SP) + 0x10;
    guest_branch(c, true); /* j and its delay slot */
    for (;;) {
        guest_nop(c);
        relocate_field(c, S0, 0, RELOCATE, 0x8006ab8c);
        relocate_field(c, S0, 4, RELOCATE, 0x8006aba4);
        relocate_field(c, S0, 0xc, RELOCATE, 0x8006abbc);
        relocate_field(c, S0, 8, RELOCATE, 0x8006abd4);
        relocate_field(c, S0, 0x38, 0x8006aa3c, 0x8006abec);
        relocate_field(c, S0, 0x3c, RELOCATE, 0x8006ac04);
        load_byte(c, V0, R(S0) + 0x4d);
        load_word(c, V1, R(S0) + 0xc);
        set_reg(c, V0, R(V0) | 2);
        const bool leaf = R(V1) == 0;
        MEM_W8(R(S0) + 0x4d, (u8)R(V0));
        if (!guest_branch(c, leaf)) {
            store_word(c, R(S1) + 0x40, R(V1));
            set_reg(c, S1, R(S1) + 4);
            set_reg(c, S2, R(S2) + 1);
        }
        load_word(c, S0, R(S0) + 4);
        guest_nop(c);
        if (guest_branch(c, R(S0) != 0))
            continue;
        const bool pending = R(S2) != 0;
        R(S1) -= 4;
        if (!guest_branch(c, pending))
            break;
        set_reg(c, S2, R(S2) - 1);
        load_word(c, S0, R(S1) + 0x40);
    }
    guest_leave(c, 0x128, 0x124, 16, 18, 0x118);
    return true;
}

/* Relocate the scene graph at *a0 once (bit 31 of +0x2c marks it): its node tree (+4), +8,
 * and through +0 its 48-entry table (+0x10), record (+0x14), both subgraphs and trees. */
bool nc_psx2_8006AC58(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    MEM_W32(R(SP) + 0x1c, R(S1));
    guest_call(c, RELOCATE, 0x8006ac70);
    load_word(c, S0, R(S0));
    guest_nop(c);
    load_word(c, V0, R(S0) + 0x2c);
    guest_nop(c);
    {
        const bool done = (s32)R(V0) < 0;
        R(A0) = 0x80000000;
        if (guest_branch(c, done))
            goto out;
    }
    load_word(c, V1, R(S0) + 4);
    set_reg(c, V0, R(V0) | R(A0));
    {
        const bool none = R(V1) == 0;
        MEM_W32(R(S0) + 0x2c, R(V0));
        if (!guest_branch(c, none)) {
            R(A0) = R(S0) + 4;
            guest_call(c, 0x8006ab28, 0x8006aca0);
        }
    }
    relocate_field(c, S0, 8, RELOCATE, 0x8006acb8);
    load_word(c, V0, R(S0));
    guest_nop(c);
    if (guest_branch(c, R(V0) == 0))
        goto out;
    R(A0) = R(S0);
    guest_call(c, RELOCATE, 0x8006acd0);
    load_word(c, S1, R(S0));
    guest_nop(c);
    load_word(c, V0, R(S1) + 0x10);
    guest_nop(c);
    if (!guest_branch(c, R(V0) == 0)) {
        R(A0) = R(S1) + 0x10;
        guest_call(c, RELOCATE, 0x8006acf0);
        load_word(c, A0, R(S1) + 0x10);
        guest_call(c, 0x8006a984, 0x8006acfc);
        if (!guest_branch(c, R(V0) == 0)) {
            set_reg(c, S0, 0);
            bool more;
            do {
                load_word(c, V0, R(S1) + 0x10);
                set_reg(c, V1, R(S0) << 2);
                set_reg(c, A0, R(V1) + R(V0));
                load_word(c, V0, R(A0));
                guest_nop(c);
                if (!guest_branch(c, R(V0) == 0))
                    guest_call(c, 0x8006ab28, 0x8006ad2c);
                set_reg(c, S0, R(S0) + 1);
                set_reg(c, V0, (s32)R(S0) < 0x30);
                more = R(V0) != 0;
            } while (guest_branch(c, more));
        }
    }
    relocate_field(c, S1, 0x14, 0x8006a990, 0x8006ad54);
    relocate_field(c, S1, 0, 0x8006ac58, 0x8006ad6c);
    relocate_field(c, S1, 4, 0x8006ac58, 0x8006ad84);
    relocate_field(c, S1, 8, 0x8006ab28, 0x8006ad9c);
    relocate_field(c, S1, 0xc, 0x8006ab28, 0x8006adb4);
out:
    guest_leave(c, 0x28, 0x20, 16, 17, 0x18);
    return true;
}

/* sprintf(0x80081a64, message) when any of the words at s0 + offsets is set. */
static void report_fields(CPUState *c, const u32 *offsets, unsigned count, u32 message,
                          u32 resume) {
    bool any = false;
    for (unsigned i = 0; i < count && !any; i++) {
        load_word(c, V0, R(S0) + offsets[i]);
        guest_nop(c);
        const bool set = R(V0) != 0;
        any = i + 1 < count ? guest_branch(c, set) : !guest_branch(c, !set);
    }
    if (any) {
        set_address(c, A0, 0x80081a64);
        set_address(c, A1, message);
        guest_call(c, SPRINTF, resume);
    }
}

/* Relocate the actor model at *a0 once (flag 0x40000 at +0x2c8): note leftover links, then
 * its records, node trees and scene graphs. */
bool nc_psx2_8006ADCC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x20, R(RA));
    store_word(c, R(SP) + 0x1c, R(S3));
    store_word(c, R(SP) + 0x18, R(S2));
    MEM_W32(R(SP) + 0x14, R(S1));
    guest_call(c, RELOCATE, 0x8006adec);
    load_word(c, S0, R(S0));
    guest_nop(c);
    static const u32 first[] = {0, 4, 8}, second[] = {0x20, 0x18, 0x1c}, third[] = {0x24, 0x28};
    report_fields(c, first, 3, 0x800192e8, 0x8006ae3c);
    report_fields(c, second, 3, 0x80019310, 0x8006ae84);
    report_fields(c, third, 2, 0x80019338, 0x8006aebc);
    load_word(c, A0, R(S0) + 0x2c8);
    set_reg(c, A1, 0x00040000);
    set_reg(c, V0, R(A0) & R(A1));
    {
        const bool done = R(V0) != 0;
        R(V0) = R(A0) | R(A1);
        if (guest_branch(c, done))
            goto out;
    }
    load_word(c, V1, R(S0) + 0x40);
    guest_nop(c);
    {
        const bool none = R(V1) == 0;
        MEM_W32(R(S0) + 0x2c8, R(V0));
        if (!guest_branch(c, none)) {
            R(A0) = R(S0) + 0x40;
            guest_call(c, 0x8006a990, 0x8006aee8);
        }
    }
    load_word(c, V0, R(S0) + 0x48);
    guest_nop(c);
    {
        const bool none = R(V0) == 0;
        R(S3) = 0;
        if (!guest_branch(c, none)) {
            R(A0) = R(S0) + 0x48;
            guest_call(c, RELOCATE, 0x8006af00);
            set_reg(c, S3, 0);
        }
    }
    set_reg(c, S2, 0x4c);
    set_reg(c, S1, R(S0));
    bool more;
    do {
        load_word(c, V0, R(S1) + 0x4c);
        guest_nop(c);
        if (!guest_branch(c, R(V0) == 0)) {
            R(A0) = R(S0) + R(S2);
            guest_call(c, 0x8006ab28, 0x8006af24);
        }
        set_reg(c, S2, R(S2) + 4);
        set_reg(c, S3, R(S3) + 1);
        set_reg(c, V0, (s32)R(S3) < 0x30);
        more = R(V0) != 0;
        R(S1) += 4;
    } while (guest_branch(c, more));
    static const struct {
        u32 offset, target;
    } fields[] = {
        {0x264, 0x8006ab28}, {0x268, 0x8006ab28}, {0x26c, 0x8006ab28}, {0x270, 0x8006ab28},
        {0x274, 0x8006ab28}, {0x2c0, RELOCATE},   {0x2bc, RELOCATE},   {0x2b4, RELOCATE},
        {0x2b8, RELOCATE},   {0xc, 0x8006ac58},   {0x10, 0x8006ac58},  {0x14, 0x8006ac58},
    };
    for (unsigned i = 0; i < sizeof fields / sizeof fields[0]; i++)
        relocate_field(c, S0, fields[i].offset, fields[i].target, 0x8006af50 + 0x18 * i);
out:
    guest_leave(c, 0x28, 0x20, 16, 19, 0x10);
    return true;
}

/* On level 0x14, show the hint text of each of the 25 areas (halfwords copied from
 * 0x80019258) the player stands in, and flag 0x800d4c98 for the areas with a map. */
bool nc_psx2_800696FC(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x58);
    set_reg(c, A3, R(SP) + 0x10);
    set_address(c, A2, 0x80019258);
    set_reg(c, V0, R(A3) | R(A2));
    set_reg(c, V0, R(V0) & 3);
    store_word(c, R(SP) + 0x50, R(RA));
    store_word(c, R(SP) + 0x4c, R(S1));
    const bool aligned = R(V0) == 0;
    MEM_W32(R(SP) + 0x48, R(S0));
    const unsigned regs[4] = {V0, V1, A0, A1};
    guest_branch(c, aligned);
    set_reg(c, T0, R(A2) + 0x30);
    bool more;
    do {
        if (!aligned) {
            for (unsigned i = 0; i < 4; i++) {
                load_left(c, regs[i], R(A2) + 4 * i + 3);
                load_right(c, regs[i], R(A2) + 4 * i);
            }
            for (unsigned i = 0; i < 4; i++) {
                store_left(c, R(A3) + 4 * i + 3, R(regs[i]));
                store_right(c, R(A3) + 4 * i, R(regs[i]));
            }
        } else {
            for (unsigned i = 0; i < 4; i++)
                load_word(c, regs[i], R(A2) + 4 * i);
            for (unsigned i = 0; i < 4; i++)
                store_word(c, R(A3) + 4 * i, R(regs[i]));
        }
        set_reg(c, A2, R(A2) + 0x10);
        more = R(A2) != R(T0);
        R(A3) += 0x10;
    } while (guest_branch(c, more));
    if (!aligned)
        guest_branch(c, true); /* j and its nop delay slot */
    load_signed_half(c, V0, R(A2));
    guest_nop(c);
    store_half(c, R(A3), R(V0));
    set_reg(c, V1, guest_hi(0x800d7c20));
    load_signed_half(c, V1, 0x800d7c20);
    set_reg(c, V0, 0x14);
    {
        const bool other = R(V1) != R(V0);
        R(S0) = 0;
        if (guest_branch(c, other)) {
            guest_leave(c, 0x58, 0x50, 16, 17, 0x48);
            return true;
        }
    }
    set_reg(c, S1, R(SP) + 0x10);
    do {
        load_word_hi(c, V0, 0x800ce9c4);
        guest_nop(c);
        if (!guest_branch(c, R(V0) == 0)) {
            load_signed_half(c, V1, R(V0) + 0x360);
            load_signed_half(c, V0, R(S1));
            guest_nop(c);
            if (!guest_branch(c, R(V1) != R(V0))) {
                R(A0) = R(S0);
                guest_call(c, 0x8006965c, 0x80069800);
            }
        }
        set_reg(c, S0, R(S0) + 1);
        set_reg(c, V0, (s32)R(S0) < 0x19);
        more = R(V0) != 0;
        R(S1) += 2;
    } while (guest_branch(c, more));
    load_word_hi(c, V0, 0x800ce9c4);
    guest_nop(c);
    load_signed_half(c, V1, R(V0) + 0x360);
    set_reg(c, V0, 0x2e);
    static const u32 areas[] = {0xe, 0x14, 0xa};
    bool mapped = false;
    for (unsigned i = 0; i < 3 && !mapped; i++) {
        const bool same = R(V1) == R(V0);
        R(V0) = areas[i];
        mapped = guest_branch(c, same);
    }
    if (!mapped)
        mapped = !guest_branch(c, R(V1) != R(V0));
    if (mapped) {
        set_reg(c, V0, 1);
        store_half_at(c, 0x800d4c98, R(V0));
        guest_branch(c, true); /* j and its nop delay slot */
    } else {
        store_half_at(c, 0x800d4c98, 0);
    }
    guest_leave(c, 0x58, 0x50, 16, 17, 0x48);
    return true;
}

/* Fade the music between tracks: once the volume at settings+0x10 has dropped, start the
 * pending track (+0x12 vs the wanted +0xe, or 9 / +0x14 while paused) and raise it again. */
bool nc_psx2_8006ECF8(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, A2, R(GP) + 0x244);
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x40, R(RA));
    load_word(c, A1, R(A2));
    load_signed_half(c, A0, R(A2) + 0xe);
    set_reg(c, V0, R(A1) & 0x4000);
    bool paused = R(V0) != 0;
    R(V0) = R(A1) & 0x8000;
    if (!guest_branch(c, paused)) {
        const bool idle = R(V0) == 0;
        R(V0) = 0x1a;
        if (guest_branch(c, idle))
            goto normal;
        load_signed_half(c, V1, R(A2) + 0x14);
        guest_nop(c);
        const bool same = R(V1) == R(V0);
        R(V0) = R(A1) & 0x8000;
        if (guest_branch(c, same))
            goto normal;
    }
    {
        /* The pause music. */
        const bool none = R(V0) == 0;
        R(V0) = 0x1a;
        bool ordinary = guest_branch(c, none);
        if (!ordinary) {
            load_signed_half(c, V1, R(A2) + 0x14);
            guest_nop(c);
            ordinary = guest_branch(c, R(V1) == R(V0));
        }
        if (ordinary) {
            set_reg(c, A0, 9);
        } else {
            load_signed_half(c, V0, R(A2) + 0x16);
            guest_nop(c);
            set_reg(c, V1, R(V0));
            set_reg(c, V0, (s32)R(V0) < 0x2b);
            const bool low = R(V0) != 0;
            R(V0) = R(V1) - 4;
            if (!guest_branch(c, low))
                store_half(c, R(A2) + 0x16, R(V0));
            load_word(c, V0, R(GP) + 0x244);
            guest_nop(c);
            load_signed_half(c, A0, R(V0) + 0x14);
            guest_branch(c, true); /* j and its nop delay slot */
        }
    }
    load_word(c, A1, R(GP) + 0x244);
    guest_nop(c);
    load_signed_half(c, V0, R(A1) + 0x12);
    guest_nop(c);
    {
        const bool change = R(V0) != R(A0);
        R(V0) = 0x80;
        if (!guest_branch(c, change)) {
            load_signed_half(c, V1, R(A1) + 0x10);
            guest_nop(c);
            const bool full = R(V1) == R(V0);
            R(A0) = R(V1);
            if (guest_branch(c, full))
                goto out;
            R(V0) = R(A0) + 4;
            guest_branch(c, true); /* j and its delay slot */
        } else {
            load_signed_half(c, V0, R(A1) + 0x10);
            guest_nop(c);
            const bool fading = R(V0) != 0;
            R(V1) = R(V0);
            if (!guest_branch(c, fading)) {
                MEM_W16(R(A1) + 0x12, (u16)R(A0));
                guest_call(c, 0x8006a91c, 0x8006edc4);
                guest_branch(c, true); /* j and its nop delay slot */
                goto out;
            }
            set_reg(c, V0, R(V1) - 4);
        }
        MEM_W16(R(A1) + 0x10, (u16)R(V0));
        guest_call(c, 0x8006db88, 0x8006edd8);
        guest_branch(c, true); /* j and its nop delay slot */
        goto out;
    }
normal:
    load_word(c, A1, R(GP) + 0x244);
    guest_nop(c);
    load_signed_half(c, V1, R(A1) + 0xe);
    load_signed_half(c, V0, R(A1) + 0x12);
    guest_nop(c);
    {
        const bool change = R(V1) != R(V0);
        R(V0) = 0x80;
        if (!guest_branch(c, change)) {
            load_signed_half(c, V1, R(A1) + 0x10);
            guest_nop(c);
            const bool full = R(V1) == R(V0);
            R(A0) = R(V1);
            if (guest_branch(c, full))
                goto pause_volume;
            R(V0) = R(A0) + 4;
            guest_branch(c, true); /* j and its delay slot */
        } else {
            load_signed_half(c, V0, R(A1) + 0x10);
            guest_nop(c);
            const bool fading = R(V0) != 0;
            R(V1) = R(V0);
            if (!guest_branch(c, fading)) {
                MEM_W16(R(A1) + 0x12, (u16)R(A0));
                guest_call(c, 0x8006a91c, 0x8006ee2c);
                guest_branch(c, true); /* j and its nop delay slot */
                goto reload;
            }
            set_reg(c, V0, R(V1) - 4);
        }
        MEM_W16(R(A1) + 0x10, (u16)R(V0));
        guest_call(c, 0x8006db88, 0x8006ee40);
    }
reload:
    load_word(c, A1, R(GP) + 0x244);
pause_volume:
    guest_nop(c);
    load_signed_half(c, V1, R(A1) + 0x16);
    set_reg(c, V0, 0x80);
    {
        const bool full = R(V1) == R(V0);
        R(A0) = R(V1);
        if (!guest_branch(c, full)) {
            set_reg(c, V0, R(A0) + 4);
            store_half(c, R(A1) + 0x16, R(V0));
        }
    }
out:
    guest_leave_ra(c, 0x48, 0x40);
    return true;
}

/* Restart the level after a load: display on, clear the timers, reapply the speaker mode,
 * reset the game systems and put the player back at its start pose. */
bool nc_psx2_8006E240(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    MEM_W32(R(SP) + 0x10, R(S0));
    guest_call(c, 0x800727c0, 0x8006e254);
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, A2, R(V0));
    set_reg(c, S1, 0x00080000);
    store_word_at(c, 0x8008f04c, 0);
    store_word_at(c, 0x8008ef1c, 0);
    store_word_at(c, 0x8008ef18, 0);
    store_byte_at(c, 0x8008eed4, 0);
    set_reg(c, A0, R(A2) & 0x10);
    set_reg(c, A1, R(A2) & 0x20);
    R(A2) &= R(S1);
    guest_call(c, 0x800615d0, 0x8006e294);
    guest_call(c, 0x80052ee8, 0x8006e29c);
    guest_call(c, 0x8002abd0, 0x8006e2a4);
    guest_call(c, 0x80045d28, 0x8006e2ac);
    load_word_hi(c, S0, 0x800ce9c4);
    guest_nop(c);
    if (!guest_branch(c, R(S0) == 0)) {
        load_byte(c, V0, R(S0) + 0x388);
        load_word(c, V1, R(GP) + 0x244);
        set_reg(c, V0, R(V0) << 5);
        set_reg(c, AT, guest_hi(0x800ceb44));
        set_reg(c, AT, R(AT) + R(V0));
        load_word(c, V0, R(AT) + lo(0x800ceb44));
        guest_nop(c);
        store_word(c, R(S0) + 0x20, R(V0));
        load_word(c, A2, R(V1));
        guest_nop(c);
        set_reg(c, A0, R(A2) & 0x10);
        set_reg(c, A1, R(A2) & 0x20);
        R(A2) &= R(S1);
        guest_call(c, 0x800615d0, 0x8006e2f8);
        set_reg(c, A0, R(S0));
        set_reg(c, A1, 0);
        load_word_hi(c, V0, 0x8008ef10);
        set_reg(c, A2, 4);
        static const u32 halves[] = {0x2a8, 0x2a6, 0x2a4, 0x2a0, 0x29e, 0x29c, 0x35c};
        for (unsigned i = 0; i < 7; i++)
            store_half(c, R(A0) + halves[i], 0);
        store_word(c, R(A0) + 0x300, R(V0));
        store_word(c, R(A0) + 0x308, R(V0));
        store_word(c, R(A0) + 0x334, R(V0));
        MEM_W32(R(A0) + 0x338, R(V0));
        guest_call(c, 0x8004f644, 0x8006e33c);
    }
    guest_call(c, 0x80054468, 0x8006e344);
    guest_call(c, 0x8003cfc4, 0x8006e34c);
    guest_call(c, 0x800270f8, 0x8006e354);
    guest_call(c, 0x80062304, 0x8006e35c);
    store_word_at(c, 0x8008ef2c, 0);
    store_word_at(c, 0x8008eee4, 0);
    store_word(c, R(GP) + 0x2d0, 0);
    store_word(c, R(GP) + 0x2e8, 0);
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* The click of the password screen: 8006C2E4(*0x800d7c6c, 0x2fff, 2, 0) with a1 and a2 set by
 * the caller. */
static void password_click(CPUState *c, u32 resume) {
    R(A3) = 0;
    guest_call(c, 0x8006c2e4, resume);
}

/* sv = (a0 % 7, via the 0x92492493 reciprocal in a2), compared with `want`: the password
 * checks. Leaves a0 = a0 % 7. */
static void password_mod7(CPUState *c) {
    set_reg(c, V0, sra(R(A0), 31));
    set_reg(c, T3, c->hi);
    set_reg(c, V1, R(T3) + R(A0));
    set_reg(c, V1, sra(R(V1), 2));
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(V1) << 3);
    set_reg(c, V0, R(V0) - R(V1));
    set_reg(c, A0, R(A0) - R(V0));
}

/* The password screen's input a0 (pad bits, new presses since gp+0x18c, auto-repeat after
 * ten frames): append a symbol (up to seven), delete one, or check the eight-symbol code and
 * apply it (level, difficulty, options), else back out. */
bool nc_psx2_80065F60(CPUState *c) {
    if (c->budget <= 1)
        return false;
    static const struct {
        u32 bit, symbol, resume;
    } keys[8] = {
        {0x1000, 0x7b, 0x8006602c}, {0x8000, 0x7e, 0x800660c4}, {0x4000, 0x7d, 0x8006615c},
        {0x2000, 0x7c, 0x800661f4}, {0x10, 0x7f, 0x8006628c},   {0x80, 0x81, 0x80066324},
        {0x40, 0x80, 0x800663bc},   {0x20, 0x82, 0x80066454},
    };
    load_signed_byte(c, V0, R(GP) + 0x1dd);
    set_reg(c, SP, R(SP) - 0x48);
    store_word(c, R(SP) + 0x28, R(S2));
    set_reg(c, S2, R(A0));
    store_word(c, R(SP) + 0x44, R(RA));
    store_word(c, R(SP) + 0x40, R(FP));
    for (unsigned reg = S7; reg >= S3; reg--)
        store_word(c, R(SP) + 0x20 + 4 * (reg - S0), R(reg));
    store_word(c, R(SP) + 0x24, R(S1));
    set_reg(c, V1, R(V0));
    set_reg(c, V0, (s32)R(V0) < 7);
    {
        const bool full = R(V0) == 0;
        MEM_W32(R(SP) + 0x20, R(S0));
        if (guest_branch(c, full)) {
            set_reg(c, V0, R(S2) & 1);
            goto delete_key;
        }
    }
    set_reg(c, V0, R(S2) & keys[0].bit);
    for (unsigned k = 0; k < 8; k++) {
        const u32 next_bit = k < 7 ? keys[k + 1].bit : 1;
        const bool up = R(V0) == 0;
        R(V0) = R(S2) & next_bit;
        if (guest_branch(c, up))
            continue;
        load_word(c, V0, R(GP) + 0x194);
        guest_nop(c);
        set_reg(c, V0, R(V0) + 1);
        store_word(c, R(GP) + 0x194, R(V0));
        set_reg(c, V0, (s32)R(V0) < 0xb);
        const bool repeat = R(V0) == 0;
        R(A1) = 0x2fff;
        if (!guest_branch(c, repeat)) {
            load_word(c, V0, R(GP) + 0x18c);
            guest_nop(c);
            set_reg(c, V0, R(V0) & keys[k].bit);
            const bool held = R(V0) != 0;
            R(V0) = R(S2) & next_bit;
            if (guest_branch(c, held))
                continue;
            set_reg(c, A1, 0x2fff);
        }
        if (k == 0) {
            set_reg(c, V0, R(V1) + 1);
            store_byte(c, R(GP) + 0x1dd, R(V0));
            set_reg(c, V0, R(V0) << 24);
            load_word_hi(c, V1, 0x80087828);
            set_reg(c, V0, sra(R(V0), 24));
        } else {
            load_byte(c, V0, R(GP) + 0x1dd);
            load_word_hi(c, V1, 0x80087828);
            set_reg(c, V0, R(V0) + 1);
            store_byte(c, R(GP) + 0x1dd, R(V0));
            set_reg(c, V0, R(V0) << 24);
            set_reg(c, V0, sra(R(V0), 24));
        }
        set_reg(c, V1, R(V1) + R(V0));
        set_reg(c, V0, keys[k].symbol);
        store_byte(c, R(V1), R(V0));
        load_signed_byte(c, V0, R(GP) + 0x1dd);
        load_word_hi(c, V1, 0x80087828);
        set_reg(c, A2, 2);
        set_reg(c, V0, R(V0) + R(V1));
        store_byte(c, R(V0) + 1, 0);
        set_reg(c, A0, guest_hi(0x800d7c6c));
        load_signed_half(c, A0, 0x800d7c6c);
        password_click(c, keys[k].resume);
        store_word(c, R(GP) + 0x194, 0);
        store_word(c, R(GP) + 0x18c, R(S2));
        set_reg(c, V0, R(S2) & next_bit);
    }
delete_key:
    {
        const bool up = R(V0) == 0;
        R(V0) = R(S2) & 8;
        if (!guest_branch(c, up)) {
            load_word(c, V0, R(GP) + 0x194);
            guest_nop(c);
            set_reg(c, V0, R(V0) + 1);
            store_word(c, R(GP) + 0x194, R(V0));
            set_reg(c, V0, (s32)R(V0) < 0xb);
            bool skip = false;
            if (!guest_branch(c, R(V0) == 0)) {
                load_word(c, V0, R(GP) + 0x18c);
                guest_nop(c);
                set_reg(c, V0, R(V0) & 1);
                const bool held = R(V0) != 0;
                R(V0) = R(S2) & 8;
                skip = guest_branch(c, held);
            }
            if (!skip) {
                load_signed_byte(c, V0, R(GP) + 0x1dd);
                load_word_hi(c, V1, 0x80087828);
                guest_nop(c);
                set_reg(c, V1, R(V1) + R(V0));
                store_byte(c, R(V1), 0);
                load_signed_byte(c, V0, R(GP) + 0x1dd);
                guest_nop(c);
                const bool empty = (s32)R(V0) < 0;
                R(V1) = R(V0);
                if (!guest_branch(c, empty)) {
                    set_reg(c, V0, R(V1) - 1);
                    set_reg(c, A1, 0x2fff);
                    set_reg(c, A2, 2);
                    set_reg(c, A0, guest_hi(0x800d7c6c));
                    load_signed_half(c, A0, 0x800d7c6c);
                    store_byte(c, R(GP) + 0x1dd, R(V0));
                    password_click(c, 0x800664e0);
                }
                store_word(c, R(GP) + 0x194, 0);
                store_word(c, R(GP) + 0x18c, R(S2));
                set_reg(c, V0, R(S2) & 8);
            }
        }
    }
    /* The confirm key. */
    {
        const bool up = R(V0) == 0;
        R(V0) = R(S2) & 0xf0f9;
        if (guest_branch(c, up))
            goto idle;
        load_word(c, V0, R(GP) + 0x18c);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 8);
        const bool held = R(V0) != 0;
        R(V0) = R(S2) & 0xf0f9;
        if (guest_branch(c, held))
            goto idle;
    }
    load_signed_byte(c, V1, R(GP) + 0x1dd);
    set_reg(c, V0, UINT32_MAX);
    {
        const bool typed = R(V1) != R(V0);
        R(V0) = 7;
        if (!guest_branch(c, typed)) {
            /* Nothing typed: back to the menu. */
            set_address(c, A0, 0x800a1004);
            load_word(c, V0, R(GP) + 0x190);
            set_reg(c, A2, 0x20);
            set_reg(c, A1, R(V0) << 1);
            set_reg(c, A1, R(A1) + R(V0));
            set_reg(c, A1, R(A1) << 2);
            set_address(c, V0, 0x800883c0);
            R(A1) += R(V0);
            guest_call(c, 0x80063b70, 0x80066544);
            store_word(c, R(GP) + 0x18c, R(S2));
            guest_branch(c, true); /* j to the epilogue, nop delay slot */
            goto out;
        }
        const bool complete = R(V1) == R(V0);
        R(A2) = 2;
        if (!guest_branch(c, complete)) {
            set_reg(c, A1, 0x2fff);
            set_reg(c, A0, guest_hi(0x800d7c6c));
            load_signed_half(c, A0, 0x800d7c6c);
            goto refuse;
        }
    }
    set_reg(c, A1, 0x2fff);
    set_address(c, S3, 0x800d7c6c);
    load_signed_half(c, A0, R(S3));
    password_click(c, 0x80066570);
    set_address(c, S1, 0x80087828);
    load_word(c, A0, R(S1));
    store_word(c, R(GP) + 0x18c, R(S2));
    R(A1) = 0;
    guest_call(c, 0x80065edc, 0x80066588);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, FP, R(V0) >> 2);
    load_word(c, A0, R(S1));
    R(A1) = 0;
    guest_call(c, 0x80065edc, 0x8006659c);
    set_reg(c, A1, 1);
    load_word(c, A0, R(S1));
    R(S0) = R(V0);
    guest_call(c, 0x80065edc, 0x800665ac);
    set_reg(c, S0, R(S0) & 3);
    set_reg(c, S0, R(S0) << 3);
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, S6, R(V0) | R(S0));
    load_word(c, A0, R(S1));
    R(A1) = 2;
    guest_call(c, 0x80065edc, 0x800665c8);
    set_reg(c, A1, 3);
    load_word(c, A0, R(S1));
    R(S0) = R(V0);
    guest_call(c, 0x80065edc, 0x800665d8);
    set_reg(c, V0, R(V0) & 6);
    set_reg(c, V0, R(V0) >> 1);
    set_reg(c, S0, R(S0) & 0xff);
    set_reg(c, S0, R(S0) << 2);
    set_reg(c, S5, R(V0) | R(S0));
    load_word(c, A0, R(S1));
    R(A1) = 3;
    guest_call(c, 0x80065edc, 0x800665f8);
    set_reg(c, A1, 4);
    load_word(c, A0, R(S1));
    R(S0) = R(V0);
    guest_call(c, 0x80065edc, 0x80066608);
    set_reg(c, S0, R(S0) & 1);
    set_reg(c, V0, R(V0) & 1);
    set_reg(c, S0, R(S0) << 1);
    set_reg(c, S4, R(V0) | R(S0));
    load_word(c, A0, R(S1));
    R(A1) = 4;
    guest_call(c, 0x80065edc, 0x80066624);
    set_reg(c, V0, R(V0) >> 2);
    set_reg(c, S7, R(V0) & 1);
    load_word(c, A0, R(S1));
    R(A1) = 5;
    guest_call(c, 0x80065edc, 0x80066638);
    set_reg(c, A1, 6);
    load_word(c, A0, R(S1));
    R(S0) = R(V0) & 0xff;
    guest_call(c, 0x80065edc, 0x80066648);
    set_reg(c, A1, 7);
    load_word(c, A0, R(S1));
    R(S1) = R(V0) & 0xff;
    guest_call(c, 0x80065edc, 0x80066658);
    set_reg(c, A2, 0x92490000);
    set_reg(c, A2, 0x92492493);
    set_reg(c, T0, R(S6) & 0xffff);
    set_reg(c, T1, R(S5) & 0xffff);
    set_reg(c, A0, R(T1) - 1);
    set_reg(c, A0, R(T0) + R(A0));
    nc_mult(c, R(A0), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, T2, R(V0) & 0xff);
    set_reg(c, S0, R(S0) & 0xffff);
    password_mod7(c);
    {
        const bool match = R(S0) == R(A0);
        R(A1) = 0x2fff;
        if (!guest_branch(c, match))
            goto wrong;
    }
    set_reg(c, A3, R(S4) & 0xffff);
    set_reg(c, A0, R(A3) + 1);
    set_reg(c, A0, R(T0) + R(A0));
    nc_mult(c, R(A0), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, R(S1) & 0xffff);
    password_mod7(c);
    {
        const bool match = R(A1) == R(A0);
        R(A1) = 0x2fff;
        if (!guest_branch(c, match))
            goto wrong;
    }
    set_reg(c, A0, R(T1) + R(A3));
    nc_mult(c, R(A0), R(A2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, A1, R(T2) & 0xffff);
    password_mod7(c);
    {
        const bool match = R(A1) == R(A0);
        R(A1) = 0x2fff;
        if (!guest_branch(c, match))
            goto wrong;
    }
    set_reg(c, V0, R(T0) < 0x15);
    {
        const bool valid = R(V0) != 0;
        R(V0) = R(S7) & 0xffff;
        if (!guest_branch(c, valid)) {
            set_reg(c, A1, 0x2fff);
            goto wrong;
        }
    }
    /* A valid code: apply it. */
    store_half_at(c, 0x800d7c22, R(FP));
    store_half_at(c, 0x8008ee9c, R(S6));
    store_half_at(c, 0x800cc006, R(S5));
    store_half_at(c, 0x800cbff6, R(S4));
    {
        const bool plain = R(V0) == 0;
        R(A0) = 0x08000000;
        if (!guest_branch(c, plain)) {
            load_word(c, V0, R(GP) + 0x244);
            guest_nop(c);
            load_word(c, V1, R(V0) + 4);
            guest_nop(c);
            set_reg(c, V1, R(V1) | R(A0));
            MEM_W32(R(V0) + 4, R(V1));
            guest_branch(c, true); /* j and its delay slot */
        } else {
            load_word(c, A0, R(GP) + 0x244);
            set_reg(c, V1, 0xf7ff0000);
            load_word(c, V0, R(A0) + 4);
            set_reg(c, V1, 0xf7ffffff);
            set_reg(c, V0, R(V0) & R(V1));
            store_word(c, R(A0) + 4, R(V0));
        }
    }
    set_reg(c, V1, guest_hi(0x800d7c22));
    load_signed_half(c, V1, 0x800d7c22);
    set_reg(c, V0, 1);
    {
        const bool other = R(V1) != R(V0);
        R(V0) = 0x1000;
        if (!guest_branch(c, other))
            set_reg(c, V0, 0xc0c);
    }
    store_half_at(c, 0x800cc008, R(V0));
    set_reg(c, V1, guest_hi(0x8008ee9c));
    load_signed_half(c, V1, 0x8008ee9c);
    set_reg(c, V0, 0xd);
    store_half_at(c, 0x800cbff4, R(V0));
    set_reg(c, V0, 0x14);
    {
        const bool other = R(V1) != R(V0);
        R(V1) = 1;
        if (!guest_branch(c, other)) {
            /* Level 20: unlock its three items and show the message. */
            set_address(c, S0, 0x80088724);
            set_reg(c, A0, R(S0));
            R(A1) = 0;
            guest_call(c, 0x80066ed0, 0x80066804);
            set_reg(c, A0, R(S0) - 0x190);
            R(A1) = 0;
            guest_call(c, 0x80066ed0, 0x80066810);
            set_reg(c, A0, R(S0) - 0xfa);
            R(A1) = 0;
            guest_call(c, 0x80066ed0, 0x8006681c);
            set_reg(c, A1, 0x2fff);
            set_reg(c, A2, 2);
            set_reg(c, A0, guest_hi(0x800d7c6c));
            load_signed_half(c, A0, 0x800d7c6c);
            password_click(c, 0x80066834);
            set_address(c, A0, 0x80088444);
            set_reg(c, A1, 8);
            R(V0) = 0xb;
            guest_branch(c, true); /* j and its delay slot */
            goto show;
        }
    }
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0) + 4);
    store_word(c, R(GP) + 0x3fc, R(V1));
    set_reg(c, V0, R(V0) | 0x8000);
    store_word(c, R(A0) + 4, R(V0));
    load_word(c, V0, R(A0) + 4);
    set_reg(c, V1, 0x02000000);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0) + 4, R(V0));
    set_reg(c, V0, 0x1e);
    store_half_at(c, 0x800d7c30, R(V0));
    guest_branch(c, true); /* j to the epilogue, nop delay slot */
    goto out;
wrong:
    load_signed_half(c, A0, R(S3));
    R(A2) = 2;
    guest_branch(c, true); /* j and its delay slot */
refuse:
    password_click(c, 0x80066898);
    set_address(c, A0, 0x800884ec);
    set_reg(c, A1, 8);
    set_reg(c, V0, 0x19);
show:
    store_word(c, R(GP) + 0x190, R(V0));
    guest_call(c, 0x80063058, 0x800668b4);
    store_word(c, R(GP) + 0x18c, R(S2));
    guest_branch(c, true); /* j to the epilogue, nop delay slot */
    goto out;
idle:
    if (!guest_branch(c, R(V0) != 0))
        store_word(c, R(GP) + 0x18c, 0);
    set_address(c, A0, 0x80087828);
    guest_call(c, 0x80063438, 0x800668dc);
out:
    load_word(c, RA, R(SP) + 0x44);
    load_word(c, FP, R(SP) + 0x40);
    for (unsigned reg = S7; reg + 1 > S0; reg--)
        load_word(c, reg, R(SP) + 0x20 + 4 * (reg - S0));
    set_reg(c, SP, R(SP) + 0x48);
    guest_return(c);
    return true;
}
