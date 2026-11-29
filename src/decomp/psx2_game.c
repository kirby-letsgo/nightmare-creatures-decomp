#include "decomp/psx2_game.h"
#include "decomp/guest_ops.h"

/* PSX2.EXE game routines with no twin in another executable, written instruction for
 * instruction: every register a routine writes is left as the original leaves it and every
 * instruction is charged where the interpreter charges it, so events fall at the same cycle.
 * Names are addresses until the routines are understood. */

enum { ZERO, AT, V0, V1, A0, A1, A2, A3, T0, T1, S0 = 16, GP = 28, SP = 29, RA = 31 };

enum { MEMSET = 0x80072910, PRINTF = 0x80072c28 };

/* The signed low half that pairs with guest_hi(address). */
static u32 lo(u32 address) {
    return (u32)(s32)(s16)address;
}

/* Clear words of a table from its end, `step` bytes apart, while the offset stays >= 0:
 *   ori v0, zero, last; loop: lui at; addu at, at, v0; sw zero, %lo(table)(at);
 *   addiu v0, v0, -step; bgez v0, loop; nop */
static void clear_table(CPUState *c, u32 table, u32 last, u32 step) {
    set_reg(c, V0, last);
    bool again;
    do {
        set_reg(c, AT, guest_hi(table));
        set_reg(c, AT, R(AT) + R(V0));
        store_word(c, R(AT) + lo(table), 0);
        set_reg(c, V0, R(V0) - step);
        again = (s32)R(V0) >= 0;
    } while (guest_branch(c, again));
}

/* memset(table, 0, size) in a frame that saves only ra; `resume` follows the jal. */
static bool clear_with_memset(CPUState *c, u32 table, u32 size, u32 resume) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_address(c, A0, table);
    set_reg(c, A1, 0);
    R(A2) = size;
    guest_call(c, MEMSET, resume);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* The first nonnull entry of a pointer table whose halfword at `field` equals a0 (as a
 * signed halfword), or 0:
 *   a2 = 0; a0 = (s16)a0; a1 = table;
 *   loop: v1 = *a1; if (v1 && (v0 = *(u16 *)(v1 + field), v0 == a0)) return v1;
 *         a2++; a1 += 4; while (a2 < count); return 0 */
static bool find_record(CPUState *c, u32 table, u32 count, u32 field) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A2, 0);
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_address(c, A1, table);
    bool again;
    do {
        load_word(c, V1, R(A1));
        guest_nop(c);
        if (!guest_branch(c, R(V1) == 0)) {
            load_half(c, V0, R(V1) + field);
            guest_nop(c);
            const bool found = R(V0) == R(A0);
            R(V0) = R(V1);
            if (guest_branch(c, found)) {
                guest_return(c);
                return true;
            }
        }
        set_reg(c, A2, R(A2) + 1);
        set_reg(c, V0, (s32)R(A2) < (s32)count);
        again = R(V0) != 0;
        R(A1) += 4;
    } while (guest_branch(c, again));
    set_reg(c, V0, 0);
    guest_return(c);
    return true;
}

bool nc_psx2_8001D040(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, 1);
    store_word_at(c, 0x800d4c58, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_8001F5B8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, 1);
    store_half_at(c, 0x800d7c28, R(V0));
    store_half_at(c, 0x800d7c26, R(V0));
    store_word(c, R(GP) + 0x128, 0);
    store_word(c, R(GP) + 0x12c, 0);
    store_word(c, R(GP) + 0x130, 0);
    guest_return(c);
    return true;
}

bool nc_psx2_800270F8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    store_word(c, R(GP) + 0x2d4, 0);
    guest_return(c);
    return true;
}

bool nc_psx2_8003A3E0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, 0x352);
    store_half_at(c, 0x800d7c2a, R(V0));
    set_reg(c, V0, 0x42d8);
    store_half_at(c, 0x800d7c2c, R(V0));
    guest_return(c);
    return true;
}

/* Decay the word at 0x328: x -= x / 32, rounding toward zero. */
bool nc_psx2_80043808(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V1, R(A0) + 0x328);
    guest_nop(c);
    const bool positive = (s32)R(V1) >= 0;
    R(V0) = R(V1);
    if (!guest_branch(c, positive))
        set_reg(c, V0, R(V1) + 0x1f);
    set_reg(c, V0, (u32)((s32)R(V0) >> 5));
    set_reg(c, V0, R(V1) - R(V0));
    MEM_W32(R(A0) + 0x328, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_80045208(CPUState *c) {
    if (c->budget <= 0)
        return false;
    store_word(c, R(GP) + 0x150, 0);
    store_word(c, R(GP) + 0x154, 0);
    store_word(c, R(GP) + 0x158, 0);
    guest_return(c);
    return true;
}

/* Returns the word at 8, or the word at 0 when that is zero. */
bool nc_psx2_80051A58(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 8);
    guest_nop(c);
    if (!guest_branch(c, R(V0) != 0))
        load_word(c, V0, R(A0));
    guest_return(c);
    return true;
}

bool nc_psx2_80051FA0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A1, 0x40000);
    load_word(c, V0, R(A0) + 0x2cc);
    load_word_hi(c, V1, 0x8008ef10);
    set_reg(c, V0, R(V0) | R(A1));
    set_reg(c, V1, R(V1) - 0x12c0);
    store_word(c, R(A0) + 0x2cc, R(V0));
    MEM_W32(R(A0) + 0x314, R(V1));
    guest_return(c);
    return true;
}

bool nc_psx2_80054344(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, 0xd);
    store_half_at(c, 0x800cbff4, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_800573B0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    store_word_at(c, 0x8008ef14, 0);
    guest_return(c);
    return true;
}

bool nc_psx2_8005EC5C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    clear_table(c, 0x800cacc8, 0x428, 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8006070C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    clear_table(c, 0x8009b49c, 0x2aa8, 0x68);
    guest_return(c);
    return true;
}

/* An empty routine that allocates and frees a stack frame. */
bool nc_psx2_80061C0C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80063C3C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, guest_hi(0x800883b4));
    load_half(c, V0, 0x800883b4);
    store_half_at(c, 0x8008ee9c, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_80067338(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    store_half(c, R(V0) + 0xe, R(A0));
    set_reg(c, A0, R(A0) - 2);
    store_half_at(c, 0x80086a54, R(A0));
    guest_return(c);
    return true;
}

bool nc_psx2_800690D0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    clear_table(c, 0x800ca7e8, 0x50, 0x14);
    guest_return(c);
    return true;
}

/* Adds the word at gp+0x330, less one, to the word a0 points at. */
bool nc_psx2_8006A96C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0));
    load_word(c, V1, R(GP) + 0x330);
    set_reg(c, V0, R(V0) - 1);
    set_reg(c, V0, R(V0) + R(V1));
    MEM_W32(R(A0), R(V0));
    guest_return(c);
    return true;
}

/* Returns bit 0 of the word a0 points at. */
bool nc_psx2_8006A984(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0));
    R(V0) &= 1;
    guest_return(c);
    return true;
}

/* Prints a fixed diagnostic message. */
bool nc_psx2_8006B9FC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_address(c, A0, 0x80019360);
    guest_call(c, PRINTF, 0x8006ba14);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Whether entry a0 (a signed halfword index) of the 20-byte table at 0x800D81EC has a
 * nonzero first halfword. */
bool nc_psx2_8006BD70(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A0, R(A0) << 16);
    set_reg(c, A0, (u32)((s32)R(A0) >> 16));
    set_reg(c, V0, R(A0) << 2);
    set_reg(c, V0, R(V0) + R(A0));
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, AT, guest_hi(0x800d81ec));
    set_reg(c, AT, R(AT) + R(V0));
    load_signed_half(c, V0, R(AT) + lo(0x800d81ec));
    R(V0) = R(V0) != 0;
    guest_return(c);
    return true;
}

/* The byte table at 0x8009E0D8: entry i = 3 * (i / 3) for i < 128. */
bool nc_psx2_8001D8CC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A0, 0);
    set_reg(c, A1, 0x55550000);
    set_reg(c, A1, R(A1) | 0x5556);
    bool again;
    do {
        nc_mult(c, R(A0), R(A1));
        NC_POLL(c, NC_INSN_CYCLES);
        set_reg(c, V1, (u32)((s32)R(A0) >> 31));
        set_reg(c, A2, c->hi);
        set_reg(c, V1, R(A2) - R(V1));
        set_reg(c, V0, R(V1) << 1);
        set_reg(c, V0, R(V0) + R(V1));
        set_reg(c, AT, guest_hi(0x8009e0d8));
        set_reg(c, AT, R(AT) + R(A0));
        store_byte(c, R(AT) + lo(0x8009e0d8), R(V0));
        set_reg(c, A0, R(A0) + 1);
        set_reg(c, V0, (s32)R(A0) < 0x80);
        again = R(V0) != 0;
    } while (guest_branch(c, again));
    guest_return(c);
    return true;
}

bool nc_psx2_8001F4AC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, 1);
    store_half_at(c, 0x800d7c28, R(V0));
    store_half_at(c, 0x800d7c26, R(V0));
    store_word(c, R(A0) + 0x2428, 0);
    store_word(c, R(A0) + 0x242c, 0);
    store_word(c, R(A0) + 0x2420, 0);
    store_word(c, R(A0) + 0x2424, 0);
    store_word(c, R(A0) + 0x241c, 0);
    store_word(c, R(A0) + 0x2430, 0);
    store_word(c, R(GP) + 0x128, 0);
    store_word(c, R(GP) + 0x12c, 0);
    store_word(c, R(GP) + 0x130, 0);
    guest_return(c);
    return true;
}

/* Advance the 6-bit index at gp+0x134 and return the byte it selects, doubled into both
 * bytes of a halfword. */
bool nc_psx2_8002B5FC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_byte(c, V0, R(GP) + 0x134);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 1);
    set_reg(c, V0, R(V0) & 0x3f);
    store_byte(c, R(GP) + 0x134, R(V0));
    set_reg(c, AT, guest_hi(0x80081ae4));
    set_reg(c, AT, R(AT) + R(V0));
    load_byte(c, V0, R(AT) + lo(0x80081ae4));
    guest_nop(c);
    set_reg(c, V1, R(V0) << 8);
    R(V0) |= R(V1);
    guest_return(c);
    return true;
}

bool nc_psx2_8002B62C(CPUState *c) {
    return clear_with_memset(c, 0x8009e1d8, 0x2e18, 0x8002b648);
}

bool nc_psx2_8002D554(CPUState *c) {
    return clear_with_memset(c, 0x80091d7c, 0x89c8, 0x8002d570);
}

/* Clear the first halfword of each of the 64 68-byte records at 0x800C9264. */
bool nc_psx2_80032864(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A0, 0);
    set_reg(c, V1, 0);
    bool again;
    do {
        set_reg(c, AT, guest_hi(0x800c9264));
        set_reg(c, AT, R(AT) + R(V1));
        store_half(c, R(AT) + lo(0x800c9264), 0);
        set_reg(c, A0, R(A0) + 1);
        set_reg(c, V0, R(A0) < 0x40);
        again = R(V0) != 0;
        R(V1) += 0x44;
    } while (guest_branch(c, again));
    guest_return(c);
    return true;
}

bool nc_psx2_80039994(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 8);
    if (!guest_branch(c, R(V0) != 0)) {
        load_word(c, V0, R(A0) + 0x2c8);
        load_word_hi(c, V1, 0x8008ef10);
        set_reg(c, V0, R(V0) | 8);
        store_word(c, R(A0) + 0x318, R(V1));
        store_word(c, R(A0) + 0x310, R(V1));
        store_word(c, R(A0) + 0x2c8, R(V0));
    }
    guest_return(c);
    return true;
}

bool nc_psx2_80039AB0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 8);
    load_word(c, V0, R(A0) + 0x30);
    guest_nop(c);
    const bool negative = (s32)R(V0) < 0;
    R(V1) = 0x80000000;
    if (!guest_branch(c, negative)) {
        load_word(c, V0, R(A0));
        guest_nop(c);
        store_word(c, R(V0) + 0x24, R(A1));
        store_word(c, R(V0) + 0x28, R(A1));
        load_word(c, V0, R(A0) + 0x30);
        guest_nop(c);
        set_reg(c, V0, R(V0) | R(V1));
        store_word(c, R(A0) + 0x30, R(V0));
    }
    set_reg(c, SP, R(SP) + 8);
    guest_return(c);
    return true;
}

bool nc_psx2_80053894(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x2c8);
    set_reg(c, V1, 0x2000000);
    set_reg(c, V0, R(V0) & R(V1));
    bool skip = R(V0) == 0;
    R(V0) = 0x20000000;
    if (!guest_branch(c, skip)) {
        load_word(c, V1, R(A0) + 0x2cc);
        guest_nop(c);
        set_reg(c, V0, R(V1) & R(V0));
        skip = R(V0) != 0;
        R(V0) = 0x1000000;
        if (!guest_branch(c, skip)) {
            set_reg(c, V0, R(V1) & R(V0));
            skip = R(V0) != 0;
            R(V0) = 0x40000000;
            if (!guest_branch(c, skip)) {
                set_reg(c, V0, R(V1) | R(V0));
                store_word(c, R(A0) + 0x2cc, R(V0));
            }
        }
    }
    guest_return(c);
    return true;
}

bool nc_psx2_800571B4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A1, 0xbfff0000);
    set_reg(c, A1, R(A1) | 0xffff);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V1, 0x7fff0000);
    load_word(c, V0, R(A0) + 4);
    set_reg(c, V1, R(V1) | 0xffff);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, (u32)-0x801);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(A0) + 4, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_8005828C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, guest_hi(0x800cf6c0));
    load_word(c, V0, 0x800cf6c0);
    guest_nop(c);
    const bool off = R(V0) == 0;
    R(A3) = (u32)((s32)R(A3) >> 16);
    if (!guest_branch(c, off)) {
        set_reg(c, V0, 1);
        set_reg(c, V1, 0xc);
        store_half(c, R(A1) + 2, R(V1));
        set_reg(c, V1, 0x28);
        store_half(c, R(A1), R(V0));
        store_word(c, R(A1) + 0x40, R(A2));
        store_half(c, R(A1) + 0x30, R(V1));
        store_half(c, R(A1) + 0x32, 0);
        store_half(c, R(A1) + 0x28, R(A3));
        store_half(c, R(A1) + 0x3a, R(V0));
    }
    guest_return(c);
    return true;
}

bool nc_psx2_80062730(CPUState *c) {
    return clear_with_memset(c, 0x800ca870, 0x200, 0x8006274c);
}

/* Initialize the allocator: align the arena at a0 and record it and its size a1. */
bool nc_psx2_8006EF9C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A0, R(A0) + 3);
    set_reg(c, V0, (u32)-4);
    set_reg(c, A0, R(A0) & R(V0));
    set_reg(c, V0, R(A0) + 0x1c);
    store_word(c, R(A0) + 0xc, R(V0));
    set_reg(c, V0, R(A1) - 0x1c);
    store_word(c, R(GP) + 0x22c, 0);
    store_word(c, R(GP) + 0x33c, R(A0));
    store_word(c, R(A0) + 0x18, 0);
    store_word(c, R(A0) + 0x14, 0);
    store_word(c, R(A0) + 4, 0);
    store_word(c, R(A0) + 8, 0);
    store_word(c, R(A0), 0);
    store_word(c, R(A0) + 0x10, R(V0));
    store_word(c, R(GP) + 0x230, 0);
    store_word(c, R(GP) + 0x234, R(A1));
    guest_return(c);
    return true;
}

/* Classify the actor's state flags: 0, or 1-3 from the 0x2000000 and 0x4000000 bits. */
bool nc_psx2_8001A7B8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1000);
    bool zero = R(V0) == 0;
    R(V0) = 0x2000000;
    if (guest_branch(c, zero)) {
        set_reg(c, V0, 0);
    } else {
        load_word(c, A0, R(A0) + 0x2cc);
        guest_nop(c);
        set_reg(c, V0, R(A0) & R(V0));
        zero = R(V0) == 0;
        R(V1) = 0x4000000;
        if (!guest_branch(c, zero)) {
            R(V0) = 2;
            guest_branch(c, true); /* j and its delay slot */
        } else {
            set_reg(c, V1, R(A0) & R(V1));
            zero = R(V1) == 0;
            R(V0) = 1;
            if (!guest_branch(c, zero)) {
                R(V0) = 3;
                guest_branch(c, true);
            }
        }
    }
    guest_return(c);
    return true;
}

/* Whether every one of the five actor slots at 0x800D4CAC is in use and has flag 4 clear. */
bool nc_psx2_8001BBD8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A0, 0);
    set_address(c, V1, 0x800d4cac);
    bool again;
    do {
        load_word(c, V0, R(V1));
        guest_nop(c);
        bool fail = guest_branch(c, R(V0) == 0);
        if (!fail) {
            load_word(c, V0, R(V0) + 0x2c);
            guest_nop(c);
            set_reg(c, V0, R(V0) & 4);
            fail = !guest_branch(c, R(V0) == 0);
        }
        if (fail) {
            R(V0) = 0;
            guest_branch(c, true); /* j and its delay slot */
            guest_return(c);
            return true;
        }
        set_reg(c, A0, R(A0) + 1);
        set_reg(c, V0, (s32)R(A0) < 5);
        again = R(V0) != 0;
        R(V1) += 4;
    } while (guest_branch(c, again));
    set_reg(c, V0, 1);
    guest_return(c);
    return true;
}

bool nc_psx2_8002E4E4(CPUState *c) {
    return find_record(c, 0x800cf184, 0x140, 0x58);
}

bool nc_psx2_800353B0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x24, R(RA));
    load_word(c, A1, R(S0) + 0x264);
    guest_nop(c);
    if (!guest_branch(c, R(A1) == 0)) {
        load_word(c, A0, R(S0) + 0x20);
        R(A2) = R(SP) + 0x10;
        guest_call(c, 0x8003433c, 0x800353dc);
        load_word(c, V0, R(S0) + 0x2dc);
        store_half(c, R(S0) + 0x2a6, 0);
        store_half(c, R(S0) + 0x29e, 0);
        store_half(c, R(S0) + 0x350, R(V0));
    }
    guest_leave(c, 0x28, 0x24, S0, S0, 0x20);
    return true;
}

bool nc_psx2_80039910(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, 0x400);
    store_half(c, R(A0) + 0x36e, R(V0));
    load_word(c, V0, R(A0) + 0x2c8);
    set_reg(c, V1, (u32)-0x2001);
    static const u16 cleared[] = {0x344, 0x346, 0x348, 0x34a, 0x34c,
                                  0x34e, 0x350, 0x352, 0x354, 0x35c};
    for (unsigned i = 0; i < sizeof cleared / sizeof cleared[0]; i++)
        store_half(c, R(A0) + cleared[i], 0);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A0) + 0x2c8, R(V0));
    load_word(c, V0, R(A0) + 0x330);
    set_reg(c, V1, (u32)-0x5801);
    set_reg(c, V0, R(V0) & R(V1));
    MEM_W32(R(A0) + 0x330, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_800453F0(CPUState *c) {
    return find_record(c, 0x800ceaa0, 0x28, 0x386);
}

bool nc_psx2_8004BE3C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x50);
    guest_nop(c);
    if (!guest_branch(c, R(V0) == 0)) {
        set_address(c, A1, 0x800d779c);
        load_half(c, V1, R(A1));
        guest_nop(c);
        set_reg(c, V0, R(V1) & 0x50);
        const bool busy = R(V0) != 0;
        R(V0) = 2;
        if (!guest_branch(c, busy)) {
            store_word_at(c, 0x800d77a0, R(V0));
            store_word_at(c, 0x800d77a4, R(V0));
            set_reg(c, V0, R(V1) | 0x40);
            store_word_at(c, 0x800d7794, R(A0));
            store_half(c, R(A1), R(V0));
        }
    }
    guest_return(c);
    return true;
}

bool nc_psx2_8004BE90(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_address(c, A2, 0x800d779c);
    load_half(c, A1, R(A2));
    guest_nop(c);
    set_reg(c, V0, R(A1) & 0x40);
    if (!guest_branch(c, R(V0) == 0)) {
        load_byte(c, V0, R(A0) + 0x392);
        guest_nop(c);
        const bool busy = R(V0) != 0;
        R(V0) = 2;
        if (!guest_branch(c, busy)) {
            set_reg(c, V1, guest_hi(0x800d77a0));
            load_word(c, V1, 0x800d77a0);
            guest_nop(c);
            const bool other = R(V1) != R(V0);
            R(V0) = R(A1) & 0xffbf;
            if (!guest_branch(c, other)) {
                MEM_W16(R(A2), (u16)R(V0)); /* in the delay slot of the j */
                guest_branch(c, true);
            } else {
                store_word_at(c, 0x800d77a0, 0);
            }
        }
    }
    guest_return(c);
    return true;
}

bool nc_psx2_8004D224(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, T0, 0xfdff0000);
    set_reg(c, T0, R(T0) | 0xffe7);
    set_reg(c, T1, 0xfff70000);
    set_reg(c, T1, R(T1) | 0xffff);
    set_reg(c, A3, 0xffef0000);
    set_reg(c, A3, R(A3) | 0xffff);
    set_reg(c, A2, 0xfeff0000);
    load_word(c, V1, R(A0) + 0x330);
    load_word(c, V0, R(A0) + 0x2c8);
    set_reg(c, A2, R(A2) | 0xffff);
    store_byte(c, R(A0) + 0x38a, 0);
    store_byte(c, R(A0) + 0x39a, 0);
    store_byte(c, R(A0) + 0x399, 0);
    store_byte(c, R(A0) + 0x3a3, 0);
    store_byte(c, R(A0) + 0x39b, R(A1));
    set_reg(c, V1, R(V1) & R(T0));
    set_reg(c, V0, R(V0) & R(T1));
    set_reg(c, V0, R(V0) & R(A3));
    set_reg(c, V0, R(V0) & R(A2));
    store_word(c, R(A0) + 0x330, R(V1));
    MEM_W32(R(A0) + 0x2c8, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_8004F978(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    if (!guest_branch(c, R(V0) == 0)) {
        load_byte(c, V0, R(A0) + 0x39b);
        guest_nop(c);
        const bool same = R(V0) == R(A1);
        R(V0) = 0x7f;
        if (!guest_branch(c, same)) {
            store_byte(c, R(A0) + 0x39c, R(V0));
            load_word(c, V0, R(A0) + 0x330);
            set_reg(c, V1, (u32)-0x19);
            store_byte(c, R(A0) + 0x38a, 0);
            store_byte(c, R(A0) + 0x38e, 0);
            store_byte(c, R(A0) + 0x39b, R(A1));
            set_reg(c, V0, R(V0) & R(V1));
            store_word(c, R(A0) + 0x330, R(V0));
        }
    }
    guest_return(c);
    return true;
}

bool nc_psx2_80058348(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, guest_hi(0x800cf6ec));
    load_word(c, V0, 0x800cf6ec);
    guest_nop(c);
    const bool off = R(V0) == 0;
    R(V0) = 1;
    if (!guest_branch(c, off)) {
        store_half(c, R(A1) + 0x3a, R(V0));
        store_half(c, R(A1), R(V0));
        set_reg(c, V0, 0x13);
        store_half(c, R(A1) + 2, R(V0));
        set_reg(c, V0, 0x14);
        store_half(c, R(A1) + 0x30, R(V0));
        set_reg(c, V0, (u32)((s32)R(A3) >> 16));
        store_half(c, R(A1) + 0x28, R(V0));
        set_reg(c, V0, R(A3) & 0xff);
        store_word(c, R(A1) + 0x40, 0);
        store_half(c, R(A1) + 0x38, 0);
        store_half(c, R(A1) + 0x2a, R(V0));
        store_half(c, R(A1) + 0x2c, R(A2));
    }
    guest_return(c);
    return true;
}

bool nc_psx2_80069944(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, A0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(A0));
    set_reg(c, V1, 0x100000);
    set_reg(c, V0, R(V0) | R(V1));
    load_word(c, V1, R(GP) + 0x204);
    store_word(c, R(A0), R(V0));
    set_reg(c, V0, guest_hi(0x800d7634));
    load_signed_half(c, V0, 0x800d7634);
    set_reg(c, A0, guest_hi(0x800d7630));
    load_signed_half(c, A0, 0x800d7630);
    set_reg(c, V0, -R(V0));
    store_word(c, R(GP) + 0x208, R(V1));
    store_word(c, R(GP) + 0x290, R(A0));
    store_word(c, R(GP) + 0x294, R(V0));
    store_word(c, R(GP) + 0x374, R(A0));
    store_word(c, R(GP) + 0x378, R(V0));
    guest_return(c);
    return true;
}

/* Fades the counter at 0x800D4C58 and eases 0x800D7C08 toward 240 (or 0 when it runs out):
 * it jumps up at once and closes a quarter of the gap downward. */
bool nc_psx2_8001CFE0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_address(c, V1, 0x800d4c58);
    load_word(c, V0, R(V1));
    guest_nop(c);
    const bool empty = R(V0) == 0;
    R(V0) -= 1;
    if (!guest_branch(c, empty)) {
        store_word(c, R(V1), R(V0));
        R(A0) = 0xf0;
        guest_branch(c, true); /* j and its delay slot */
    } else {
        set_reg(c, A0, 0);
    }
    set_address(c, A1, 0x800d7c08);
    load_word(c, V1, R(A1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(A0));
    const bool down = R(V0) == 0;
    R(V0) = R(A0) - R(V1);
    if (!guest_branch(c, down)) {
        MEM_W32(R(A1), R(A0)); /* in the delay slot of the j */
        guest_branch(c, true);
    } else {
        set_reg(c, V0, (u32)((s32)R(V0) >> 2));
        set_reg(c, V0, R(V1) + R(V0));
        store_word(c, R(A1), R(V0));
    }
    guest_return(c);
    return true;
}

/* The pointer in the 192-entry table at 0x800CF870 whose first two words match a0's. */
bool nc_psx2_80043DD0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_address(c, A3, 0x800cf870);
    set_reg(c, A2, 0);
    bool again;
    do {
        load_word(c, A1, R(A3));
        guest_nop(c);
        if (!guest_branch(c, R(A1) == 0)) {
            load_word(c, V1, R(A1));
            load_word(c, V0, R(A0));
            guest_nop(c);
            if (!guest_branch(c, R(V1) != R(V0))) {
                load_word(c, V1, R(A1) + 4);
                load_word(c, V0, R(A0) + 4);
                guest_nop(c);
                const bool found = R(V1) == R(V0);
                R(V0) = R(A1);
                if (guest_branch(c, found)) {
                    guest_return(c);
                    return true;
                }
            }
        }
        set_reg(c, A2, R(A2) + 1);
        set_reg(c, V0, (s32)R(A2) < 0xc0);
        again = R(V0) != 0;
        R(A3) += 4;
    } while (guest_branch(c, again));
    set_reg(c, V0, 0);
    guest_return(c);
    return true;
}

/* Classify the actor's move (byte 0x39B) by its state bit 0: 1 or 2 for the matching
 * moves, 0 otherwise. */
bool nc_psx2_8004D27C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 1);
    const bool clear = R(V0) == 0;
    R(V0) = 0x15;
    if (!guest_branch(c, clear)) {
        load_byte(c, A0, R(A0) + 0x39b);
        guest_nop(c);
        const bool first = R(A0) == R(V0);
        R(V0) = 0x16;
        if (guest_branch(c, first))
            goto one;
        guest_branch(c, true); /* j to the second test, with its nop delay slot */
    } else {
        load_byte(c, A0, R(A0) + 0x39b);
        set_reg(c, V0, 3);
        const bool other = R(A0) != R(V0);
        R(V0) = 4;
        if (!guest_branch(c, other))
            goto one;
    }
    {
        const bool miss = R(A0) != R(V0);
        R(V0) = 0;
        if (!guest_branch(c, miss))
            set_reg(c, V0, 2);
        guest_return(c);
        return true;
    }
one:
    R(V0) = 1;
    guest_branch(c, true); /* j and its delay slot */
    guest_return(c);
    return true;
}

/* Ease the halfword at 0x344 by (a1 - word 0x324) * 16 / 3, while it or 0x350 is nonzero. */
bool nc_psx2_80035354(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_signed_half(c, V0, R(A0) + 0x344);
    set_reg(c, SP, R(SP) - 8);
    const bool moving = R(V0) != 0;
    R(A2) = R(V0);
    if (!guest_branch(c, moving)) {
        load_signed_half(c, V0, R(A0) + 0x350);
        guest_nop(c);
        if (guest_branch(c, R(V0) == 0))
            goto out;
    }
    set_reg(c, V1, 0x55550000);
    load_word(c, V0, R(A0) + 0x324);
    set_reg(c, V1, R(V1) | 0x5556);
    set_reg(c, V0, R(A1) - R(V0));
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, V0, -R(V0));
    nc_mult(c, R(V0), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, V0, (u32)((s32)R(V0) >> 31));
    set_reg(c, A3, c->hi);
    set_reg(c, V0, R(A3) - R(V0));
    set_reg(c, V0, R(A2) + R(V0));
    store_half(c, R(A0) + 0x344, R(V0));
out:
    set_reg(c, SP, R(SP) + 8);
    guest_return(c);
    return true;
}

bool nc_psx2_80039D68(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A2, R(A0));
    load_word(c, V0, R(A2) + 0x40);
    guest_nop(c);
    if (!guest_branch(c, R(V0) == 0)) {
        load_word(c, V0, R(V0) + 0x10);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 2);
        if (!guest_branch(c, R(V0) == 0)) {
            load_word(c, A0, R(A2) + 0x20);
            guest_nop(c);
            load_word(c, A1, R(A0) + 4);
            load_word(c, V0, R(A0) + 0x48);
            load_word(c, V1, R(A1) + 0x40);
            guest_nop(c);
            set_reg(c, V0, R(V0) + R(V1));
            store_word(c, R(A0) + 0x48, R(V0));
            store_word(c, R(A1) + 0x40, 0);
            load_word(c, V1, R(A2) + 0x20);
            guest_nop(c);
            load_half(c, V0, R(V1) + 0x48);
            guest_nop(c);
            store_word(c, R(V1) + 0x48, R(V0));
        }
    }
    guest_return(c);
    return true;
}

/* Map the actor's move (byte 0x388 of a1) 0x1E-0x23 to a category 1-3, 0 otherwise. */
bool nc_psx2_8003CF68(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_byte(c, V1, R(A1) + 0x388);
    set_reg(c, V0, 0x1e);
    bool hit = R(V1) == R(V0);
    R(V0) = 0x1f;
    if (guest_branch(c, hit))
        goto one;
    hit = R(V1) == R(V0);
    R(V0) = 0x20;
    if (guest_branch(c, hit))
        goto two;
    hit = R(V1) != R(V0);
    R(V0) = 0x21;
    if (!guest_branch(c, hit)) {
        R(V0) = 3;
        guest_branch(c, true); /* j and its delay slot */
        goto out;
    }
    hit = R(V1) != R(V0);
    R(V0) = 0x22;
    if (!guest_branch(c, hit))
        goto one;
    hit = R(V1) != R(V0);
    R(V0) = R(V1) ^ 0x23;
    if (!guest_branch(c, hit))
        goto two;
    set_reg(c, V0, R(V0) < 1);
    set_reg(c, V0, -R(V0));
    set_reg(c, V0, R(V0) & 3);
    goto out;
one:
    R(V0) = 1;
    guest_branch(c, true);
    goto out;
two:
    R(V0) = 2;
    guest_branch(c, true);
out:
    guest_return(c);
    return true;
}

/* Fill a primitive from its argument record (requires flag 0x800CF6CC). */
bool nc_psx2_800579DC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, guest_hi(0x800cf6cc));
    load_word(c, V0, 0x800cf6cc);
    guest_nop(c);
    const bool off = R(V0) == 0;
    MEM_W32(R(A1) + 0xc, R(V0));
    if (!guest_branch(c, off)) {
        set_reg(c, V0, 1);
        store_half(c, R(A1), R(V0));
        set_reg(c, V0, 4);
        store_half(c, R(A1) + 2, R(V0));
        for (unsigned i = 0; i < 3; i++) {
            load_half(c, V0, R(A0) + 2 * i);
            guest_nop(c);
            store_half(c, R(A1) + 0x10 + 2 * i, R(V0));
        }
        load_half(c, V0, R(A0) + 6);
        store_word(c, R(A1) + 0x40, R(A2));
        store_word(c, R(A1) + 0x3c, 0);
        store_half(c, R(A1) + 0x30, R(V0));
    }
    guest_return(c);
    return true;
}

bool nc_psx2_800581D0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A0, (u32)((s32)R(A3) >> 16));
    set_reg(c, T1, R(A3) & 0xff);
    set_reg(c, V0, (u32)((s32)R(A3) >> 8));
    set_reg(c, V1, guest_hi(0x800cf6ec));
    load_word(c, V1, 0x800cf6ec);
    guest_nop(c);
    const bool off = R(V1) == 0;
    R(T0) = R(V0) & 0xff;
    if (!guest_branch(c, off)) {
        set_reg(c, V0, 1);
        store_half(c, R(A1), R(V0));
        set_reg(c, V0, 0xa);
        store_half(c, R(A1) + 2, R(V0));
        set_reg(c, V0, 0x2d);
        store_word(c, R(A1) + 0x40, R(A2));
        store_half(c, R(A1) + 0x34, R(A0));
        store_half(c, R(A1) + 0x36, R(A3));
        store_half(c, R(A1) + 0x30, R(V0));
        store_half(c, R(A1) + 0x28, R(A0));
        store_half(c, R(A1) + 0x2a, R(T1));
        store_half(c, R(A1) + 0x2c, R(T0));
    }
    guest_return(c);
    return true;
}

/* Whether the actor can be targeted: not flagged 0x4000, both links set, and both
 * halfwords 0x128 and 0x12A carry bits in 0x1F00. */
bool nc_psx2_80051A74(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x2c8);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x4000);
    if (!guest_branch(c, R(V0) == 0)) {
        R(V0) = 0;
        guest_branch(c, true); /* j and its delay slot */
        goto out;
    }
    load_word(c, V1, R(A0) + 0x84);
    guest_nop(c);
    {
        const bool none = R(V1) == 0;
        R(V0) = 0;
        if (guest_branch(c, none))
            goto out;
    }
    load_word(c, V1, R(A0) + 0x88);
    guest_nop(c);
    if (guest_branch(c, R(V1) == 0))
        goto out;
    load_half(c, V1, R(A0) + 0x128);
    guest_nop(c);
    set_reg(c, V1, R(V1) & 0x1f00);
    if (guest_branch(c, R(V1) == 0))
        goto out;
    load_half(c, V0, R(A0) + 0x12a);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x1f00);
    set_reg(c, V0, R(V0) != 0);
out:
    guest_return(c);
    return true;
}

bool nc_psx2_8005AAA4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_half(c, T0, R(SP) + 0x10);
    load_signed_half(c, V0, R(SP) + 0x14);
    load_word(c, A0, R(A0) + 0x20);
    const bool flat = R(V0) == 0;
    R(V0) = R(A1);
    if (!guest_branch(c, flat)) {
        set_reg(c, V1, R(A3) + R(V0));
        store_byte(c, R(A0) + 8, R(V1));
        store_byte(c, R(A0) + 4, R(V1));
        store_byte(c, R(A0) + 0x10, R(V0));
        MEM_W8(R(A0) + 0xc, (u8)R(V0)); /* in the delay slot of the j */
        guest_branch(c, true);
    } else {
        set_reg(c, V1, R(A3) + R(V0));
        store_byte(c, R(A0) + 8, R(V0));
        store_byte(c, R(A0) + 4, R(V0));
        store_byte(c, R(A0) + 0x10, R(V1));
        store_byte(c, R(A0) + 0xc, R(V1));
    }
    set_reg(c, V0, R(A2));
    set_reg(c, V1, R(T0) + R(V0));
    store_byte(c, R(A0) + 9, R(V0));
    store_byte(c, R(A0) + 0x11, R(V0));
    store_byte(c, R(A0) + 0xd, R(V1));
    MEM_W8(R(A0) + 5, (u8)R(V1));
    guest_return(c);
    return true;
}

/* 100 * (s16 at 0x800D4C20) / (s16 at 0x800D4C22), or 100 when the divisor is zero. The
 * compiler's divide traps cannot fire: the divisor is nonzero and the dividend is at most
 * 100 * 32768 in magnitude. */
bool nc_psx2_80052BD8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A0, guest_hi(0x800d4c22));
    load_signed_half(c, A0, 0x800d4c22);
    guest_nop(c);
    const bool none = R(A0) == 0;
    R(V0) = 0x64;
    if (!guest_branch(c, none)) {
        set_reg(c, V1, guest_hi(0x800d4c20));
        load_signed_half(c, V1, 0x800d4c20);
        guest_nop(c);
        set_reg(c, V0, R(V1) << 1);
        set_reg(c, V0, R(V0) + R(V1));
        set_reg(c, V0, R(V0) << 3);
        set_reg(c, V0, R(V0) + R(V1));
        set_reg(c, V0, R(V0) << 2);
        nc_div(c, R(V0), R(A0));
        NC_POLL(c, NC_INSN_CYCLES);
        guest_branch(c, R(A0) != 0); /* bnez over break 7 */
        set_reg(c, AT, (u32)-1);
        const bool not_minus_one = R(A0) != R(AT);
        R(AT) = 0x80000000;
        if (!guest_branch(c, not_minus_one))
            guest_branch(c, R(V0) != R(AT)); /* bne over break 6 */
        set_reg(c, V0, c->lo);
    }
    guest_return(c);
    return true;
}

bool nc_psx2_80066910(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A2, 0x7fff0000);
    set_reg(c, A2, R(A2) | 0xffff);
    set_reg(c, A1, 0xbfff0000);
    set_reg(c, A1, R(A1) | 0xffff);
    set_reg(c, A3, 0xffff0000);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, A3, R(A3) | 0x7fff);
    load_word(c, V0, R(A0));
    set_reg(c, V1, (u32)-0x4001);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V0, R(V0) & R(A2));
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, A1, (u32)-0x41);
    set_reg(c, V0, R(V0) & R(A1));
    set_reg(c, V1, (u32)-0x801);
    set_reg(c, V0, R(V0) & R(V1));
    set_reg(c, V1, (u32)-0x1001);
    set_reg(c, V0, R(V0) & R(V1));
    load_word(c, V1, R(A0) + 4);
    set_reg(c, V0, R(V0) & R(A3));
    store_word(c, R(A0), R(V0));
    set_reg(c, V0, (u32)-0x11);
    set_reg(c, V1, R(V1) & R(A1));
    set_reg(c, V1, R(V1) & R(V0));
    MEM_W32(R(A0) + 4, R(V1));
    guest_return(c);
    return true;
}

bool nc_psx2_80057B1C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, V0, 0x800cf694);
    guest_nop(c);
    const bool off = R(V0) == 0;
    MEM_W32(R(A1) + 0xc, R(V0));
    if (!guest_branch(c, off)) {
        set_reg(c, V0, 1);
        store_half(c, R(A1), R(V0));
        set_reg(c, V0, 6);
        store_half(c, R(A1) + 2, R(V0));
        load_half(c, V0, R(A0));
        guest_nop(c);
        store_half(c, R(A1) + 0x10, R(V0));
        load_half(c, V0, R(A0) + 2);
        guest_nop(c);
        store_half(c, R(A1) + 0x12, R(V0));
        load_half(c, V1, R(A0) + 4);
        set_reg(c, V0, 0x100);
        store_half(c, R(A1) + 0x2c, R(V0));
        store_half(c, R(A1) + 0x2a, R(V0));
        store_half(c, R(A1) + 0x28, R(V0));
        set_reg(c, V0, 0x80);
        store_word(c, R(A1) + 0x40, R(A2));
        store_word(c, R(A1) + 0x3c, 0);
        store_half(c, R(A1) + 0x30, R(V0));
        store_half(c, R(A1) + 0x14, R(V1));
    }
    guest_return(c);
    return true;
}

bool nc_psx2_8005866C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, V0, 0x800cf6ac);
    guest_nop(c);
    const bool off = R(V0) == 0;
    MEM_W32(R(A1) + 0xc, R(V0));
    if (!guest_branch(c, off)) {
        load_half(c, V0, R(A0));
        guest_nop(c);
        store_half(c, R(A1) + 0x10, R(V0));
        load_half(c, V0, R(A0) + 2);
        guest_nop(c);
        store_half(c, R(A1) + 0x12, R(V0));
        load_half(c, V1, R(A0) + 4);
        set_reg(c, V0, 1);
        store_half(c, R(A1), R(V0));
        set_reg(c, V0, 0x17);
        store_half(c, R(A1) + 2, R(V0));
        set_reg(c, V0, R(A3));
        store_half(c, R(A1) + 0x30, 0);
        store_half(c, R(A1) + 0x32, 0);
        store_half(c, R(A1) + 0x34, 0);
        store_half(c, R(A1) + 0x2c, R(V0));
        store_half(c, R(A1) + 0x2a, R(V0));
        store_half(c, R(A1) + 0x28, R(V0));
        store_word(c, R(A1) + 0x40, 0);
        store_half(c, R(A1) + 0x14, R(V1));
    }
    guest_return(c);
    return true;
}

bool nc_psx2_8001CF6C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V1, 0xf83b0000);
    load_word(c, A0, R(GP) + 0x244);
    set_reg(c, V1, R(V1) | 0xf87f);
    load_word(c, V0, R(A0));
    set_reg(c, A2, (u32)-1);
    set_reg(c, V0, R(V0) & R(V1));
    store_word(c, R(A0), R(V0));
    load_word_hi(c, V1, 0x800d4c60);
    set_reg(c, A1, 0xff0);
    set_reg(c, V0, R(V0) | R(V1));
    store_word(c, R(A0), R(V0));
    set_reg(c, V0, 0x12c);
    store_word_at(c, 0x800d4c5c, R(V0));
    store_word_at(c, 0x800d4c58, 0);
    store_word_at(c, 0x800d4c64, 0);
    store_word_at(c, 0x800d7c08, 0);
    bool again;
    do {
        set_reg(c, AT, guest_hi(0x800d4e30));
        set_reg(c, AT, R(AT) + R(A1));
        store_half(c, R(AT) + lo(0x800d4e30), R(A2));
        set_reg(c, A1, R(A1) - 0x10);
        again = (s32)R(A1) >= 0;
    } while (guest_branch(c, again));
    guest_return(c);
    return true;
}

/* Queue (a0, a1, a3, a2 * 16) in the 16-entry table at 0x800CC368 unless the actor is
 * flagged 0x21000000. */
bool nc_psx2_8005F2BC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 0x2cc);
    set_reg(c, V1, 0x21000000);
    set_reg(c, V0, R(V0) & R(V1));
    if (!guest_branch(c, R(V0) != 0)) {
        load_word(c, V1, R(GP) + 0x16c);
        guest_nop(c);
        set_reg(c, V0, (s32)R(V1) < 0x10);
        const bool full = R(V0) == 0;
        R(V0) = R(V1) << 1;
        if (!guest_branch(c, full)) {
            set_reg(c, V0, R(V0) + R(V1));
            set_reg(c, V0, R(V0) << 2);
            set_reg(c, V1, R(V1) + 1);
            store_word(c, R(GP) + 0x16c, R(V1));
            set_reg(c, V1, R(A2) << 4);
            set_reg(c, AT, guest_hi(0x800cc368));
            set_reg(c, AT, R(AT) + R(V0));
            store_word(c, R(AT) + lo(0x800cc368), R(A0));
            set_reg(c, AT, guest_hi(0x800cc36c));
            set_reg(c, AT, R(AT) + R(V0));
            store_word(c, R(AT) + lo(0x800cc36c), R(A1));
            set_reg(c, AT, guest_hi(0x800cc372));
            set_reg(c, AT, R(AT) + R(V0));
            store_half(c, R(AT) + lo(0x800cc372), R(A3));
            set_reg(c, AT, guest_hi(0x800cc370));
            set_reg(c, AT, R(AT) + R(V0));
            store_half(c, R(AT) + lo(0x800cc370), R(V1));
        }
    }
    guest_return(c);
    return true;
}

/* Frame timing: with a0, measure the interval since the last mark; otherwise step the mark
 * by that interval (a1) or snap it to now. Unless a2, also derive the 20x value. */
bool nc_psx2_800615D0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    if (!guest_branch(c, R(A0) == 0)) {
        load_word(c, V1, R(GP) + 0x17c);
        load_word(c, V0, R(GP) + 0x178);
        guest_nop(c);
        set_reg(c, V0, R(V1) - R(V0));
        store_word(c, R(GP) + 0x2ac, R(V0));
        store_word(c, R(GP) + 0x178, R(V1));
        guest_branch(c, true); /* j and its delay slot */
    } else {
        if (!guest_branch(c, R(A1) == 0)) {
            load_word(c, V0, R(GP) + 0x178);
            load_word(c, V1, R(GP) + 0x2ac);
            R(V0) += R(V1);
            guest_branch(c, true);
        } else {
            load_word(c, V0, R(GP) + 0x17c);
        }
        guest_nop(c);
        store_word(c, R(GP) + 0x178, R(V0));
    }
    if (!guest_branch(c, R(A2) != 0)) {
        load_word(c, V1, R(GP) + 0x178);
        guest_nop(c);
        set_reg(c, V0, R(V1) << 2);
        set_reg(c, V0, R(V0) + R(V1));
        set_reg(c, V0, R(V0) << 2);
        store_word(c, R(GP) + 0x170, R(V0));
    }
    guest_return(c);
    return true;
}

bool nc_psx2_80049120(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x10);
    load_word_hi(c, V0, 0x800cb180);
    load_word_hi(c, V1, 0x800cb1b4);
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    set_reg(c, V1, R(V1) + 0x1f4);
    store_word(c, R(SP), R(V0));
    load_word_hi(c, V0, 0x800cb188);
    set_reg(c, A1, R(A1) + R(V1));
    store_word(c, R(SP) + 4, R(A1));
    set_reg(c, V0, (u32)((s32)R(V0) >> 8));
    store_word(c, R(SP) + 8, R(V0));
    set_reg(c, V0, 0x400);
    store_half(c, R(A0) + 8, R(V0));
    store_half(c, R(A0) + 0xa, 0);
    store_half(c, R(A0) + 0xc, 0);
    load_word(c, V0, R(SP));
    guest_nop(c);
    store_half(c, R(A0), R(V0));
    load_word(c, V0, R(SP) + 4);
    guest_nop(c);
    store_half(c, R(A0) + 2, R(V0));
    load_word(c, V0, R(SP) + 8);
    guest_nop(c);
    set_reg(c, V0, -R(V0));
    store_half(c, R(A0) + 4, R(V0));
    set_reg(c, SP, R(SP) + 0x10);
    guest_return(c);
    return true;
}

/* Whether halfword a1 appears in entry a2 of the actor's list at word 0x2B8. The list is
 * a sequence of entries, each a count followed by that many halfwords. */
bool nc_psx2_80053964(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, A0, R(A0) + 0x2b8);
    guest_nop(c);
    bool none = R(A0) == 0;
    R(SP) -= 0x10;
    if (guest_branch(c, none))
        goto zero;
    {
        const bool first = (s32)R(A2) <= 0;
        R(V1) = 0;
        if (!guest_branch(c, first)) {
            bool again;
            do {
                load_half(c, V0, R(A0));
                set_reg(c, V1, R(V1) + 1);
                set_reg(c, V0, R(V0) << 1);
                set_reg(c, V0, R(V0) + 2);
                set_reg(c, A0, R(A0) + R(V0));
                set_reg(c, V0, (s32)R(V1) < (s32)R(A2));
                again = R(V0) != 0;
            } while (guest_branch(c, again));
        }
    }
    load_half(c, A2, R(A0));
    set_reg(c, A0, R(A0) + 2);
    none = R(A2) == 0;
    R(V1) = 0;
    if (guest_branch(c, none))
        goto zero;
    for (;;) {
        load_half(c, V0, R(A0));
        guest_nop(c);
        const bool other = R(A1) != R(V0);
        R(A0) += 2;
        if (!guest_branch(c, other)) {
            R(V0) = 1;
            guest_branch(c, true); /* j and its delay slot */
            goto out;
        }
        set_reg(c, V1, R(V1) + 1);
        set_reg(c, V0, (s32)R(V1) < (s32)R(A2));
        if (!guest_branch(c, R(V0) != 0))
            break;
    }
zero:
    set_reg(c, V0, 0);
out:
    set_reg(c, SP, R(SP) + 0x10);
    guest_return(c);
    return true;
}

/* Start move `move` unless the actor is busy or already performing it under flag 0x8000;
 * returns 1 when it starts. */
static bool start_move(CPUState *c, u32 move) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A1, R(A0));
    load_byte(c, V0, R(A1) + 0x38a);
    guest_nop(c);
    if (!guest_branch(c, R(V0) != 0)) {
        load_byte(c, V0, R(A1) + 0x39b);
        guest_nop(c);
        const bool idle = R(V0) == 0;
        R(V0) = 1;
        if (guest_branch(c, idle))
            goto start;
    }
    load_word(c, V0, R(A1) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool free = R(V0) == 0;
        R(V0) = move;
        if (guest_branch(c, free))
            goto zero;
    }
    load_byte(c, V1, R(A1) + 0x39b);
    guest_nop(c);
    {
        const bool same = R(V1) == R(V0);
        R(V0) = 1;
        if (guest_branch(c, same))
            goto zero;
    }
start:
    set_reg(c, V1, move);
    store_byte(c, R(A1) + 0x39b, R(V1));
    load_word(c, V1, R(A1) + 0x330);
    set_reg(c, A0, 0x7f);
    store_byte(c, R(A1) + 0x39c, R(A0));
    store_byte(c, R(A1) + 0x38e, R(A0));
    set_reg(c, A0, (u32)-0x19);
    store_byte(c, R(A1) + 0x38a, 0);
    set_reg(c, V1, R(V1) & R(A0));
    MEM_W32(R(A1) + 0x330, R(V1)); /* in the delay slot of the j */
    guest_branch(c, true);
    goto out;
zero:
    set_reg(c, V0, 0);
out:
    guest_return(c);
    return true;
}

bool nc_psx2_80054074(CPUState *c) {
    return start_move(c, 6);
}

bool nc_psx2_800540F4(CPUState *c) {
    return start_move(c, 2);
}

/* Set the corners of each of the a0's byte-3 quads, 28 bytes apart, from x a1, y a2,
 * width a3 and height (fifth argument). */
bool nc_psx2_80056F14(CPUState *c) {
    if (c->budget <= 0)
        return false;
    enum { T2 = 10, T3 = 11 };
    set_reg(c, SP, R(SP) - 8);
    set_reg(c, T2, R(A1));
    load_word(c, V1, R(A0) + 0x20);
    load_word(c, T3, R(SP) + 0x18);
    bool skip = R(V1) == 0;
    R(T1) = R(A2);
    if (guest_branch(c, skip))
        goto out;
    load_byte(c, V0, R(A0) + 3);
    guest_nop(c);
    skip = (s32)R(V0) <= 0;
    R(T0) = 0;
    if (guest_branch(c, skip))
        goto out;
    set_reg(c, V0, R(A1) + R(A3));
    set_reg(c, A3, R(V0) - 1);
    set_reg(c, V0, R(A2) + R(T3));
    set_reg(c, A1, R(V0) - 1);
    set_reg(c, V1, R(V1) + 5);
    bool again;
    do {
        set_reg(c, T0, R(T0) + 1);
        store_byte(c, R(V1) + 3, R(T2));
        store_byte(c, R(V1) - 1, R(T2));
        store_byte(c, R(V1) + 0xb, R(A3));
        store_byte(c, R(V1) + 7, R(A3));
        store_byte(c, R(V1) + 4, R(T1));
        store_byte(c, R(V1) + 0xc, R(T1));
        store_byte(c, R(V1) + 8, R(A1));
        store_byte(c, R(V1), R(A1));
        load_byte(c, V0, R(A0) + 3);
        guest_nop(c);
        set_reg(c, V0, (s32)R(T0) < (s32)R(V0));
        again = R(V0) != 0;
        R(V1) += 0x1c;
    } while (guest_branch(c, again));
out:
    set_reg(c, SP, R(SP) + 8);
    guest_return(c);
    return true;
}

/* The count of active 68-byte records at 0x800D4C84 whose halfword 2 is a0 and word 8 a1. */
bool nc_psx2_8005E214(CPUState *c) {
    if (c->budget <= 0)
        return false;
    enum { T1 = 9 };
    set_reg(c, SP, R(SP) - 8);
    set_reg(c, A3, 0);
    set_address(c, V1, 0x800d4c84);
    load_word_hi(c, V0, 0x800d4c7c);
    load_word(c, A2, R(V1));
    const bool empty = (s32)R(V0) <= 0;
    R(T0) = 0;
    if (!guest_branch(c, empty)) {
        load_word(c, T1, R(V1) - 8);
        set_reg(c, V1, R(A2) + 8);
        bool again;
        do {
            load_signed_half(c, V0, R(A2));
            guest_nop(c);
            if (!guest_branch(c, R(V0) == 0)) {
                load_signed_half(c, V0, R(V1) - 6);
                guest_nop(c);
                if (!guest_branch(c, R(V0) != R(A0))) {
                    load_word(c, V0, R(V1));
                    guest_nop(c);
                    if (!guest_branch(c, R(V0) != R(A1)))
                        set_reg(c, T0, R(T0) + 1);
                }
            }
            set_reg(c, A3, R(A3) + 1);
            set_reg(c, V1, R(V1) + 0x44);
            set_reg(c, V0, (s32)R(A3) < (s32)R(T1));
            again = R(V0) != 0;
            R(A2) += 0x44;
        } while (guest_branch(c, again));
    }
    set_reg(c, V0, R(T0));
    set_reg(c, SP, R(SP) + 8);
    guest_return(c);
    return true;
}

/* The category of byte a1 of a0: 0-7 for 0x7B-0x82 (through the jump table at
 * 0x800192C8), 8 otherwise. */
bool nc_psx2_80065EDC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    enum { TABLE = 0x800192c8, FIRST_CASE = 0x80065f14 };
    set_reg(c, A1, R(A1) & 0xff);
    set_reg(c, A0, R(A0) + R(A1));
    load_byte(c, V0, R(A0));
    guest_nop(c);
    set_reg(c, V1, R(V0) - 0x7b);
    set_reg(c, V0, R(V1) < 8);
    const bool other = R(V0) == 0;
    R(V0) = R(V1) << 2;
    if (guest_branch(c, other)) {
        set_reg(c, V0, 8);
    } else {
        set_reg(c, AT, guest_hi(TABLE));
        set_reg(c, AT, R(AT) + R(V0));
        load_word(c, V0, R(AT) + lo(TABLE));
        guest_nop(c);
        const u32 target = R(V0);
        guest_branch(c, true);             /* jr v0 and its delay slot */
        R(V0) = (target - FIRST_CASE) / 8; /* each case: j to the return, ori v0, k */
        guest_branch(c, true);
    }
    guest_return(c);
    return true;
}

/* Mark cell a0 of the map at 0x800D7AE4 as 0x400100. */
bool nc_psx2_8006275C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, V0, 0x400000);
    set_reg(c, V0, R(V0) | 0x100);
    set_reg(c, A0, R(A0) << 2);
    set_reg(c, AT, guest_hi(0x800d7ae4));
    set_reg(c, AT, R(AT) + R(A0));
    store_word(c, R(AT) + lo(0x800d7ae4), R(V0));
    guest_return(c);
    return true;
}

/* The routine after it: step the map cell under world position (a0, a1): add 0x2FFFFF when
 * its 0x7F0000 bits are clear, otherwise subtract 0x100000. */
bool nc_psx2_8006277C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool positive = (s32)R(A0) >= 0;
    R(V1) = R(A0);
    if (!guest_branch(c, positive))
        set_reg(c, V1, R(A0) + 0x3f);
    positive = (s32)R(A1) >= 0;
    R(A0) = (u32)((s32)R(V1) >> 6);
    if (!guest_branch(c, positive))
        set_reg(c, A1, R(A1) + 0xff);
    set_reg(c, V0, (u32)((s32)R(A1) >> 8));
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A0, R(A0) + R(V0));
    set_address(c, V1, 0x800d7ae4);
    set_reg(c, V0, R(A0) << 2);
    set_reg(c, A0, R(V0) + R(V1));
    load_word(c, V1, R(A0));
    set_reg(c, V0, 0x7f0000);
    set_reg(c, V0, R(V1) & R(V0));
    const bool set = R(V0) != 0;
    R(V0) = 0x2f0000;
    if (!guest_branch(c, set)) {
        R(V0) |= 0xffff; /* in the delay slot of the j */
        guest_branch(c, true);
    } else {
        set_reg(c, V0, 0xfff00000);
    }
    set_reg(c, V0, R(V1) + R(V0));
    MEM_W32(R(A0), R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_8006BCF0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_address(c, A0, 0x800d7c38);
    set_reg(c, A1, 0);
    R(A2) = 0xb8;
    guest_call(c, MEMSET, 0x8006bd0c);
    set_reg(c, V0, 0x1cc);
    bool again;
    do {
        set_reg(c, AT, guest_hi(0x800d81ec));
        set_reg(c, AT, R(AT) + R(V0));
        store_half(c, R(AT) + lo(0x800d81ec), 0);
        set_reg(c, V0, R(V0) - 0x14);
        again = (s32)R(V0) >= 0;
        R(A0) = 0;
    } while (guest_branch(c, again));
    set_reg(c, V1, 0);
    do {
        set_reg(c, AT, guest_hi(0x80091944));
        set_reg(c, AT, R(AT) + R(V1));
        store_word(c, R(AT) + lo(0x80091944), 0);
        set_reg(c, AT, guest_hi(0x80091948));
        set_reg(c, AT, R(AT) + R(V1));
        store_word(c, R(AT) + lo(0x80091948), 0);
        set_reg(c, AT, guest_hi(0x8009194c));
        set_reg(c, AT, R(AT) + R(V1));
        store_half(c, R(AT) + lo(0x8009194c), 0);
        set_reg(c, A0, R(A0) + 1);
        set_reg(c, V0, (s32)R(A0) < 0x5a);
        again = R(V0) != 0;
        R(V1) += 0xc;
    } while (guest_branch(c, again));
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Start action a1 (byte 0x38A) unless the actor is busy: returns 1 when it starts. Moves
 * 5-8 and action 0xD under flag 0x8000 keep it busy. */
bool nc_psx2_80053F38(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A2, R(A0));
    load_byte(c, V1, R(A2) + 0x38a);
    guest_nop(c);
    set_reg(c, A0, R(V1) & 0xff);
    if (!guest_branch(c, R(A0) != 0)) {
        load_byte(c, V0, R(A2) + 0x39b);
        guest_nop(c);
        const bool idle = R(V0) == 0;
        R(V0) = 1;
        if (guest_branch(c, idle))
            goto start;
    }
    load_word(c, V0, R(A2) + 0x330);
    guest_nop(c);
    set_reg(c, V0, R(V0) & 0x8000);
    {
        const bool free = R(V0) == 0;
        R(V0) = R(V1) - 5;
        if (guest_branch(c, free))
            goto zero;
    }
    set_reg(c, V0, R(V0) < 4);
    {
        const bool busy = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, busy))
            goto out;
    }
    set_reg(c, V0, 0xd);
    {
        const bool same = R(A0) == R(V0);
        R(V0) = 1;
        if (guest_branch(c, same))
            goto zero;
    }
start:
    set_reg(c, V1, 0x7f);
    store_byte(c, R(A2) + 0x38e, R(V1));
    load_word(c, V1, R(A2) + 0x330);
    set_reg(c, A0, (u32)-0x19);
    store_byte(c, R(A2) + 0x39b, 0);
    store_byte(c, R(A2) + 0x39c, 0);
    store_byte(c, R(A2) + 0x38a, R(A1));
    set_reg(c, V1, R(V1) & R(A0));
    MEM_W32(R(A2) + 0x330, R(V1)); /* in the delay slot of the j */
    guest_branch(c, true);
    goto out;
zero:
    set_reg(c, V0, 0);
out:
    guest_return(c);
    return true;
}

/* Add the actor to the 10-entry list at 0x800D4BB0 (once, flag 0x20) unless it is excluded
 * by the global flag 0x800000 and its own bit 0. */
bool nc_psx2_8003C6EC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x800000);
    set_reg(c, V0, R(V0) & R(V1));
    if (!guest_branch(c, R(V0) == 0)) {
        load_word(c, V0, R(A0) + 0x2c8);
        guest_nop(c);
        set_reg(c, V0, R(V0) & 1);
        if (guest_branch(c, R(V0) != 0))
            goto out;
    }
    load_word(c, V1, R(A0) + 0x2cc);
    guest_nop(c);
    set_reg(c, V0, R(V1) & 0x20);
    if (guest_branch(c, R(V0) != 0))
        goto out;
    set_address(c, A1, 0x800d4bb0);
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 0xa);
    {
        const bool full = R(V0) == 0;
        R(V0) = R(V1) | 0x20;
        if (guest_branch(c, full))
            goto out;
    }
    store_word(c, R(A0) + 0x2cc, R(V0));
    load_word(c, V0, R(A1));
    guest_nop(c);
    set_reg(c, V1, R(V0) + 1);
    store_word(c, R(A1), R(V1));
    set_reg(c, V1, R(A1) + 4);
    set_reg(c, V0, R(V0) << 2);
    set_reg(c, V0, R(V0) + R(V1));
    store_word(c, R(V0), R(A0));
out:
    guest_return(c);
    return true;
}

/* For each of a2 halfwords at a1, mark the first matching halfword of the actor's list
 * (word 0x2B8: a count and that many halfwords) as 0xC00. The original keeps the inner
 * index as the outer counter. */
bool nc_psx2_800538D8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    enum { T2 = 10 };
    load_word(c, A0, R(A0) + 0x2b8);
    guest_nop(c);
    bool skip = R(A0) == 0;
    R(SP) -= 8;
    if (guest_branch(c, skip))
        goto out;
    load_half(c, A3, R(A0));
    set_reg(c, V0, R(A2) << 16);
    set_reg(c, V0, (u32)((s32)R(V0) >> 16));
    skip = (s32)R(V0) <= 0;
    R(T2) = R(A0) + 2;
    if (guest_branch(c, skip))
        goto out;
    set_reg(c, T0, 0xc00);
    set_reg(c, T1, R(V0));
    bool again;
    do {
        load_half(c, V0, R(A1));
        set_reg(c, A1, R(A1) + 2);
        set_reg(c, A0, R(T2));
        const bool empty = R(A3) == 0;
        R(V1) = 0;
        if (!guest_branch(c, empty)) {
            set_reg(c, V0, R(V0) << 16);
            set_reg(c, A2, (u32)((s32)R(V0) >> 16));
            for (;;) {
                load_half(c, V0, R(A0));
                guest_nop(c);
                if (!guest_branch(c, R(A2) != R(V0))) {
                    MEM_W16(R(A0), (u16)R(T0)); /* in the delay slot of the j */
                    guest_branch(c, true);
                    break;
                }
                set_reg(c, V1, R(V1) + 1);
                set_reg(c, V0, (s32)R(V1) < (s32)R(A3));
                const bool more = R(V0) != 0;
                R(A0) += 2;
                if (!guest_branch(c, more))
                    break;
            }
        }
        set_reg(c, V1, R(V1) + 1);
        set_reg(c, V0, (s32)R(V1) < (s32)R(T1));
        again = R(V0) != 0;
    } while (guest_branch(c, again));
out:
    set_reg(c, SP, R(SP) + 8);
    guest_return(c);
    return true;
}

/* Flag the actor (0x8000000 in word 0x30) when the model a1 (flag 0x40000) has a 0x46
 * entry whose argument is a2. */
bool nc_psx2_800384D0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A1) + 0x10);
    set_reg(c, V1, 0x40000);
    set_reg(c, V0, R(V0) & R(V1));
    bool skip = R(V0) == 0;
    R(SP) -= 8;
    if (guest_branch(c, skip))
        goto out;
    load_byte(c, V0, R(A1) + 0xa);
    guest_nop(c);
    skip = (s32)R(V0) <= 0;
    R(A3) = 0;
    if (guest_branch(c, skip))
        goto out;
    set_reg(c, T1, 0x46);
    set_reg(c, V0, R(A2) << 16);
    set_reg(c, A2, (u32)((s32)R(V0) >> 16));
    set_reg(c, T0, 0x8000000);
    bool again;
    do {
        load_word(c, V0, R(A1) + 0x1c);
        set_reg(c, V1, R(A3) << 3);
        set_reg(c, V1, R(V1) + R(V0));
        load_signed_half(c, V0, R(V1));
        guest_nop(c);
        if (!guest_branch(c, R(V0) != R(T1))) {
            load_signed_half(c, V0, R(V1) + 4);
            guest_nop(c);
            if (!guest_branch(c, R(V0) != R(A2))) {
                load_word(c, V0, R(A0) + 0x30);
                guest_nop(c);
                set_reg(c, V0, R(V0) | R(T0));
                MEM_W32(R(A0) + 0x30, R(V0)); /* in the delay slot of the j */
                guest_branch(c, true);
                goto out;
            }
        }
        load_byte(c, V0, R(A1) + 0xa);
        set_reg(c, A3, R(A3) + 1);
        set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
        again = R(V0) != 0;
    } while (guest_branch(c, again));
out:
    set_reg(c, SP, R(SP) + 8);
    guest_return(c);
    return true;
}

/* Claim a free slot of the 106 104-byte records at 0x8009B438 for (a0, a1); 1 on success. */
bool nc_psx2_80060730(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, A2, R(A0));
    set_reg(c, A0, R(A1));
    store_word(c, R(SP) + 0x14, R(RA));
    bool skip = R(A2) == 0;
    MEM_W32(R(SP) + 0x10, R(S0));
    if (guest_branch(c, skip))
        goto zero;
    skip = R(A0) == 0;
    R(V0) = 0;
    if (guest_branch(c, skip))
        goto out;
    set_reg(c, V1, 0);
    set_address(c, S0, 0x8009b438);
    bool again;
    do {
        load_word(c, V0, R(S0) + 0x64);
        guest_nop(c);
        const bool used = R(V0) != 0;
        R(V1) += 1;
        if (!guest_branch(c, used)) {
            set_reg(c, A1, R(S0) + 0x50);
            store_word(c, R(S0), R(A2));
            MEM_W32(R(S0) + 4, R(A0)); /* in the delay slot of the jal */
            guest_call(c, 0x80034828, 0x8006077c);
            set_reg(c, V0, 1);
            set_reg(c, V1, 1);
            store_half(c, R(S0) + 0x5e, 0);
            store_half(c, R(S0) + 0x60, 0);
            store_half(c, R(S0) + 0x5c, 0);
            store_half(c, R(S0) + 0x5a, 0);
            store_half(c, R(S0) + 0x58, 0);
            MEM_W32(R(S0) + 0x64, R(V1)); /* in the delay slot of the j */
            guest_branch(c, true);
            goto out;
        }
        set_reg(c, V0, (s32)R(V1) < 0x6a);
        again = R(V0) != 0;
        R(S0) += 0x68;
    } while (guest_branch(c, again));
zero:
    set_reg(c, V0, 0);
out:
    guest_leave(c, 0x18, 0x14, S0, S0, 0x10);
    return true;
}

/* A libgs-style packet builder: three vertices in t0-t2, the polygon in a1, the packet at
 * a0, linked into the ordering table entry a1+0x14 points at; returns a0 past it. */
bool nc_psx2_8007B290(CPUState *c) {
    if (c->budget <= 0)
        return false;
    enum { T2 = 10, T4 = 12, T5, T6, T7, T8 = 24, T9 };
    load_half(c, T4, R(A1) + 0xc);
    load_half(c, T5, R(T0) + 8);
    set_reg(c, T4, R(T4) << 16);
    set_reg(c, T5, R(T5) + R(T4));
    load_half(c, T4, R(A1) + 0xe);
    load_half(c, T6, R(T1) + 8);
    set_reg(c, T4, R(T4) << 16);
    set_reg(c, T6, R(T6) + R(T4));
    load_half(c, T7, R(T2) + 8);
    load_signed_byte(c, T4, R(A1) + 0x13);
    store_word(c, R(A0) + 0xc, R(T5));
    store_word(c, R(A0) + 0x18, R(T6));
    store_word(c, R(A0) + 0x24, R(T7));
    store_byte(c, R(T0) + 0xf, R(T4));
    load_word(c, T4, R(T0) + 0x10);
    load_word(c, T5, R(T1) + 0x10);
    load_word(c, T6, R(T2) + 0x10);
    store_word(c, R(A0) + 8, R(T4));
    store_word(c, R(A0) + 0x14, R(T5));
    store_word(c, R(A0) + 0x20, R(T6));
    load_word(c, T4, R(A1) + 0x14);
    set_reg(c, T9, R(A0) << 8);
    set_reg(c, T9, R(T9) >> 8);
    load_word(c, T8, R(T4));
    store_word(c, R(T4), R(T9));
    set_reg(c, T6, 0x9000000);
    set_reg(c, T8, R(T8) | R(T6));
    load_word(c, T4, R(T0) + 0xc);
    load_word(c, T5, R(T1) + 0xc);
    load_word(c, T6, R(T2) + 0xc);
    store_word(c, R(A0) + 4, R(T4));
    store_word(c, R(A0) + 0x10, R(T5));
    store_word(c, R(A0) + 0x1c, R(T6));
    store_word(c, R(A0), R(T8));
    set_reg(c, A0, R(A0) + 0x28);
    guest_return(c);
    return true;
}

/* Unless a0, find the first of the 32 map cells at 0x800D7AE4 that is not 0x100 in its low
 * 9 bits and whose level (bits 16-22) is at most 0x30, advance it, and return a packed
 * cell descriptor; otherwise nothing. */
bool nc_psx2_800627DC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    enum { T2 = 10, T3, T4 };
    if (guest_branch(c, R(A0) != 0))
        goto out;
    set_reg(c, A3, 0);
    set_reg(c, T3, 0x100);
    set_reg(c, T1, 0x7f0000);
    set_reg(c, T0, 0x300000);
    set_reg(c, T2, 0x100000);
    set_reg(c, T4, 0x3f0000);
    set_address(c, A0, 0x800d7ae4);
    bool again;
    do {
        load_word(c, A1, R(A0));
        guest_nop(c);
        set_reg(c, A2, R(A1) & 0x1ff);
        const bool empty = R(A2) == R(T3);
        R(V1) = R(A1) & R(T1);
        if (!guest_branch(c, empty)) {
            set_reg(c, V0, R(T0) < R(V1));
            if (!guest_branch(c, R(V0) != 0)) {
                const bool top = R(V1) == R(T0);
                R(V0) = R(A2) + 1;
                if (!guest_branch(c, top))
                    set_reg(c, V0, R(A1) + R(T2));
                store_word(c, R(A0), R(V0));
                set_reg(c, V0, R(A3) & 0xf);
                set_reg(c, V0, R(V0) << 22);
                set_reg(c, V1, R(A1) & R(T4));
                set_reg(c, V0, R(V0) + R(V1));
                set_reg(c, V1, R(A3) & 0x10);
                set_reg(c, V1, R(V1) << 4);
                set_reg(c, V0, R(V0) + R(V1));
                set_reg(c, V1, R(A1) & 0xff);
                R(V0) |= R(V1); /* in the delay slot of the j */
                guest_branch(c, true);
                goto out;
            }
        }
        set_reg(c, A3, R(A3) + 1);
        set_reg(c, V0, R(A3) < 0x20);
        again = R(V0) != 0;
        R(A0) += 4;
    } while (guest_branch(c, again));
out:
    guest_return(c);
    return true;
}

/* Ease the actor's lean (halfword 0x340) up by 2 to 32 under flag 0x20000, or down by 4 to
 * zero, then write it and the position a1/a2 into the model. */
bool nc_psx2_8003A824(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, A3, R(A0));
    load_word(c, V1, R(A3) + 0x2c8);
    set_reg(c, V0, 0x200000);
    set_reg(c, V0, R(V1) & R(V0));
    bool skip = R(V0) != 0;
    R(SP) -= 8;
    if (guest_branch(c, skip))
        goto model;
    set_reg(c, V0, 0x20000);
    set_reg(c, V0, R(V1) & R(V0));
    {
        const bool down = R(V0) == 0;
        R(V0) = 0x20;
        if (!guest_branch(c, down)) {
            load_signed_half(c, V1, R(A3) + 0x340);
            guest_nop(c);
            skip = R(V1) == R(V0);
            R(A0) = R(V1);
            if (guest_branch(c, skip))
                goto model;
            set_reg(c, V0, R(A0) + 2);
            MEM_W16(R(A3) + 0x340, (u16)R(V0)); /* in the delay slot of the j */
            guest_branch(c, true);
            goto model;
        }
    }
    load_half(c, V0, R(A3) + 0x340);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 4);
    store_half(c, R(A3) + 0x340, R(V0));
    set_reg(c, V0, R(V0) << 16);
    if (!guest_branch(c, (s32)R(V0) >= 0))
        store_half(c, R(A3) + 0x340, 0);
model:
    load_word(c, V1, R(A3) + 0x20);
    set_reg(c, V0, -R(A1));
    store_half(c, R(V1) + 0x10, R(V0));
    load_word(c, V0, R(A3) + 0x20);
    guest_nop(c);
    store_half(c, R(V0) + 0x14, R(A2));
    load_word(c, A0, R(A3) + 0x280);
    load_half(c, V0, R(A3) + 0x340);
    load_word(c, V1, R(A3) + 0x20);
    set_reg(c, V0, R(V0) + R(A0));
    store_half(c, R(V1) + 0x12, R(V0));
    set_reg(c, SP, R(SP) + 8);
    guest_return(c);
    return true;
}

/* The halfword id of the entry named a1 in the actor's model (word 0x38): first among its
 * 24-byte entries, then its 28-byte ones; 0 when absent. */
bool nc_psx2_80026FA8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool skip = R(A0) == 0;
    R(SP) -= 0x10;
    if (guest_branch(c, skip))
        goto out;
    load_word(c, A0, R(A0) + 0x38);
    guest_nop(c);
    if (guest_branch(c, R(A0) == 0))
        goto out;
    load_word(c, V1, R(A0) + 0x18);
    load_byte(c, V0, R(A0) + 1);
    load_word(c, T1, R(A0) + 0x20);
    skip = (s32)R(V0) <= 0;
    R(A2) = 0;
    if (!guest_branch(c, skip)) {
        set_reg(c, T0, R(A1) & 0xffff);
        set_reg(c, A3, R(V0));
        set_reg(c, V1, R(V1) + 6);
        bool again;
        do {
            load_half(c, V0, R(V1) + 0xe);
            guest_nop(c);
            const bool found = R(V0) == R(T0);
            R(A2) += 1;
            if (guest_branch(c, found))
                goto found;
            set_reg(c, V0, (s32)R(A2) < (s32)R(A3));
            again = R(V0) != 0;
            R(V1) += 0x18;
        } while (guest_branch(c, again));
    }
    load_byte(c, A0, R(A0) + 3);
    guest_nop(c);
    skip = (s32)R(A0) <= 0;
    R(A2) = 0;
    if (guest_branch(c, skip))
        goto out;
    set_reg(c, A1, R(A1) & 0xffff);
    set_reg(c, V1, R(T1) + 6);
    for (;;) {
        load_half(c, V0, R(V1) + 0x12);
        guest_nop(c);
        const bool other = R(V0) != R(A1);
        R(A2) += 1;
        if (!guest_branch(c, other))
            goto found;
        set_reg(c, V0, (s32)R(A2) < (s32)R(A0));
        const bool again = R(V0) != 0;
        R(V1) += 0x1c;
        if (!guest_branch(c, again))
            goto out;
    }
found:
    load_half(c, V0, R(V1));
    guest_branch(c, true); /* j and its delay slot */
out:
    set_reg(c, SP, R(SP) + 0x10);
    guest_return(c);
    return true;
}

/* Fill the loaded image's flags (halfword 8) from its header bytes and magic words. */
bool nc_psx2_8006BE58(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, V0, R(A0) + 4);
    set_reg(c, V1, 1);
    store_half(c, R(A0) + 8, R(V1));
    load_byte(c, V0, R(V0) + 0x20);
    set_reg(c, V1, 0x5f);
    const bool plain = R(V0) != R(V1);
    R(V0) = 3;
    if (!guest_branch(c, plain))
        store_half(c, R(A0) + 8, R(V0));
    load_word(c, V0, R(A0) + 4);
    guest_nop(c);
    load_byte(c, V0, R(V0) + 0x21);
    guest_nop(c);
    if (!guest_branch(c, R(V0) != R(V1))) {
        load_half(c, V0, R(A0) + 8);
        guest_nop(c);
        set_reg(c, V0, R(V0) | 4);
        store_half(c, R(A0) + 8, R(V0));
    }
    static const struct {
        u32 magic, flag;
    } magics[] = {{0x112b0000, 8}, {0x401f0000, 0x10}};
    for (unsigned i = 0; i < 2; i++) {
        load_word(c, V0, R(A0) + 4);
        guest_nop(c);
        load_word(c, V1, R(V0) + 0x10);
        set_reg(c, V0, magics[i].magic);
        if (!guest_branch(c, R(V1) != R(V0))) {
            load_half(c, V0, R(A0) + 8);
            guest_nop(c);
            set_reg(c, V0, R(V0) | magics[i].flag);
            store_half(c, R(A0) + 8, R(V0));
        }
    }
    guest_return(c);
    return true;
}

/* Read the next point *a1 of the model's path (byte 0xA points at word 0x1C) into the
 * outputs a3 (halfword 2), fifth and sixth argument (halfwords 0 and 4) while its
 * halfword 2 is at most a2; returns 1 and advances *a1 when it does. */
bool nc_psx2_80035BA8(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, T0, R(SP) + 0x10);
    load_byte(c, V0, R(A0) + 0xa);
    load_word(c, T1, R(SP) + 0x14);
    if (guest_branch(c, R(V0) == 0))
        goto zero;
    load_signed_half(c, V1, R(A1));
    guest_nop(c);
    set_reg(c, V0, (s32)R(V1) < (s32)R(V0));
    {
        const bool past = R(V0) == 0;
        R(V1) <<= 3;
        if (guest_branch(c, past))
            goto zero;
    }
    load_word(c, V0, R(A0) + 0x1c);
    guest_nop(c);
    set_reg(c, V1, R(V1) + R(V0));
    load_half(c, V0, R(V1) + 2);
    guest_nop(c);
    store_word(c, R(A3), R(V0));
    set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
    {
        const bool later = R(V0) != 0;
        R(V0) = 0;
        if (guest_branch(c, later))
            goto out;
    }
    for (unsigned i = 0; i < 2; i++) {
        load_signed_half(c, V0, R(A1));
        load_word(c, V1, R(A0) + 0x1c);
        set_reg(c, V0, R(V0) << 3);
        set_reg(c, V0, R(V0) + R(V1));
        load_signed_half(c, V0, R(V0) + 4 * i);
        guest_nop(c);
        store_word(c, R(i ? T1 : T0), R(V0));
    }
    load_half(c, V1, R(A1));
    set_reg(c, V0, 1);
    set_reg(c, V1, R(V1) + 1);
    MEM_W16(R(A1), (u16)R(V1)); /* in the delay slot of the j */
    guest_branch(c, true);
    goto out;
zero:
    set_reg(c, V0, 0);
out:
    guest_return(c);
    return true;
}

/* Step the halfwords 0x34/0x36 one unit toward (a2, a3), copy them into the four corners of
 * the sprite at a1, and return whether both arrived. */
bool nc_psx2_80058ED0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_signed_half(c, V0, R(A0) + 0x34);
    set_reg(c, SP, R(SP) - 0x10);
    bool there = R(V0) == R(A2);
    R(V1) = R(V0);
    if (!guest_branch(c, there)) {
        set_reg(c, V0, (s32)R(A2) < (s32)R(V0));
        const bool above = R(V0) != 0;
        R(V0) = R(V1) - 1;
        if (!guest_branch(c, above))
            set_reg(c, V0, R(V1) + 1);
        store_half(c, R(A0) + 0x34, R(V0));
    }
    load_signed_half(c, V0, R(A0) + 0x36);
    guest_nop(c);
    there = R(V0) == R(A3);
    R(V1) = R(V0);
    if (!guest_branch(c, there)) {
        set_reg(c, V0, (s32)R(A3) < (s32)R(V0));
        if (!guest_branch(c, R(V0) == 0)) {
            R(V0) = R(V1) - 1; /* in the delay slot of the j */
            guest_branch(c, true);
        } else {
            set_reg(c, V0, R(V1) + 1);
        }
        store_half(c, R(A0) + 0x36, R(V0));
    }
    load_half(c, V0, R(A0) + 0x34);
    guest_nop(c);
    store_half(c, R(A1) + 0x88, R(V0));
    store_half(c, R(A1) + 0x78, R(V0));
    store_half(c, R(A1) + 0x68, R(V0));
    store_half(c, R(A1) + 0x58, R(V0));
    load_half(c, V0, R(A0) + 0x36);
    guest_nop(c);
    store_half(c, R(A1) + 0x80, R(V0));
    store_half(c, R(A1) + 0x60, R(V0));
    load_signed_half(c, V1, R(A0) + 0x34);
    guest_nop(c);
    const bool other = R(V1) != R(A2);
    R(V0) = 0;
    if (!guest_branch(c, other)) {
        load_signed_half(c, V0, R(A0) + 0x36);
        guest_nop(c);
        set_reg(c, V0, R(V0) ^ R(A3));
        set_reg(c, V0, R(V0) < 1);
    }
    set_reg(c, SP, R(SP) + 0x10);
    guest_return(c);
    return true;
}

/* Shared head of the model-entry primitives: when the flag at `flag` is set, store it in the
 * primitive (s0 = a1), mark the primitive (kind 1, type `type`) and clear halfwords 0x30 and
 * 0x34. Returns false (and leaves the frame open) when the flag is clear. */
static bool model_primitive_head(CPUState *c, u32 flag, u32 type) {
    load_word_hi(c, V0, flag);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x14, R(RA));
    const bool off = R(V0) == 0;
    MEM_W32(R(S0) + 0xc, R(V0));
    if (guest_branch(c, off))
        return false;
    load_word(c, V1, R(S0) + 0xc);
    set_reg(c, V0, 1);
    store_half(c, R(S0), R(V0));
    set_reg(c, V0, type);
    store_half(c, R(S0) + 2, R(V0));
    store_half(c, R(S0) + 0x34, 0);
    store_half(c, R(S0) + 0x30, 0);
    return true;
}

/* ...and its tail: the id of the model's first entry (80026FA8 with name 0) in halfword 6. */
static void model_primitive_tail(CPUState *c, u32 resume) {
    load_word(c, A0, R(V1) + 4);
    R(A1) = 0;
    guest_call(c, 0x80026fa8, resume);
    store_half(c, R(S0) + 6, R(V0));
}

bool nc_psx2_80058228(CPUState *c) {
    if (c->budget <= 0)
        return false;
    if (model_primitive_head(c, 0x800cf6ec, 0xb)) {
        store_word(c, R(S0) + 0x40, R(A2));
        model_primitive_tail(c, 0x80058274);
    }
    guest_leave(c, 0x18, 0x14, S0, S0, 0x10);
    return true;
}

bool nc_psx2_800582D0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, V0, 0x800cf6c0);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x14, R(RA));
    const bool off = R(V0) == 0;
    MEM_W32(R(S0) + 0xc, R(V0));
    if (!guest_branch(c, off)) {
        set_reg(c, V0, 1);
        store_half(c, R(S0), R(V0));
        set_reg(c, V0, 0xd);
        store_half(c, R(S0) + 2, R(V0));
        load_half(c, V0, R(A0));
        load_word(c, V1, R(S0) + 0xc);
        store_half(c, R(S0) + 0x10, R(V0));
        load_half(c, V0, R(A0) + 2);
        guest_nop(c);
        store_half(c, R(S0) + 0x12, R(V0));
        load_half(c, V0, R(A0) + 4);
        guest_nop(c);
        store_half(c, R(S0) + 0x14, R(V0));
        model_primitive_tail(c, 0x80058330);
    }
    guest_leave(c, 0x18, 0x14, S0, S0, 0x10);
    return true;
}

bool nc_psx2_80058398(CPUState *c) {
    if (c->budget <= 0)
        return false;
    if (model_primitive_head(c, 0x800cf6ec, 0x14))
        model_primitive_tail(c, 0x800583e0);
    guest_leave(c, 0x18, 0x14, S0, S0, 0x10);
    return true;
}

/* Build the 256-entry halfword table at 0x8009A744 from every 32-byte record at 0x80081BE4
 * (first halfword >> 10), then fill 1024 halfwords at 0x800D0176 (16 bytes apart) from the
 * 8002B5FC sequence. */
bool nc_psx2_8005E600(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, A1, 0);
    set_address(c, A0, 0x8009a744);
    set_address(c, V1, 0x80081be4);
    store_word(c, R(SP) + 0x14, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    bool again;
    do {
        load_signed_half(c, V0, R(V1));
        set_reg(c, V1, R(V1) + 0x20);
        set_reg(c, A1, R(A1) + 1);
        set_reg(c, V0, (u32)((s32)R(V0) >> 10));
        store_half(c, R(A0), R(V0));
        set_reg(c, V0, (s32)R(A1) < 0x100);
        again = R(V0) != 0;
        R(A0) += 2;
    } while (guest_branch(c, again));
    set_reg(c, S0, 0);
    do {
        guest_call(c, 0x8002b5fc, 0x8005e64c);
        set_reg(c, V0, R(V0) & 0xff);
        set_reg(c, AT, guest_hi(0x800d0176));
        set_reg(c, AT, R(AT) + R(S0));
        store_half(c, R(AT) + lo(0x800d0176), R(V0));
        set_reg(c, S0, R(S0) + 0x10);
        set_reg(c, V0, (s32)R(S0) < 0x4000);
        again = R(V0) != 0;
    } while (guest_branch(c, again));
    guest_leave(c, 0x18, 0x14, S0, S0, 0x10);
    return true;
}

/* Advance the sprite's 8-frame counter (byte 0x53) and set the texture corners of its
 * model's quad through 8005AAA4. */
bool nc_psx2_80056E8C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(RA));
    load_byte(c, V0, R(A0) + 0x53);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 1);
    store_byte(c, R(A0) + 0x53, R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, V0, R(V0) < 8);
    if (!guest_branch(c, R(V0) != 0))
        store_byte(c, R(A0) + 0x53, 0);
    load_byte(c, V1, R(A0) + 0x53);
    load_word(c, A0, R(A0) + 4);
    set_reg(c, V0, R(V1) & 3);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A1, R(V0) | 0x40);
    set_reg(c, V1, R(V1) << 3);
    set_reg(c, V1, R(V1) & 0x20);
    bool none = R(A0) == 0;
    R(V1) |= 0xc0;
    if (!guest_branch(c, none)) {
        load_word(c, A0, R(A0) + 4);
        guest_nop(c);
        none = R(A0) == 0;
        R(V0) = 0x1f;
        if (!guest_branch(c, none)) {
            set_reg(c, A2, R(V1));
            store_word(c, R(SP) + 0x10, R(V0));
            store_word(c, R(SP) + 0x14, 0);
            load_word(c, A0, R(A0) + 0x38);
            R(A3) = 0xf;
            guest_call(c, 0x8005aaa4, 0x80056f04);
        }
    }
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}

/* The same with a 12-frame counter, positioning the quads through 80056F14. */
bool nc_psx2_80056F94(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(RA));
    load_byte(c, V0, R(A0) + 0x53);
    guest_nop(c);
    set_reg(c, V0, R(V0) + 1);
    store_byte(c, R(A0) + 0x53, R(V0));
    set_reg(c, V0, R(V0) & 0xff);
    set_reg(c, V0, R(V0) < 0xc);
    if (!guest_branch(c, R(V0) != 0))
        store_byte(c, R(A0) + 0x53, 0);
    load_byte(c, V1, R(A0) + 0x53);
    load_word(c, A0, R(A0) + 4);
    set_reg(c, V0, R(V1) & 3);
    set_reg(c, V0, R(V0) << 4);
    set_reg(c, A1, R(V0) + 0x60);
    set_reg(c, V1, R(V1) << 2);
    set_reg(c, V1, R(V1) & 0x10);
    const bool none = R(A0) == 0;
    R(V1) += 0x10;
    if (!guest_branch(c, none)) {
        load_word(c, A0, R(A0) + 4);
        guest_nop(c);
        if (!guest_branch(c, R(A0) == 0)) {
            load_word(c, V0, R(A0) + 0x38);
            guest_nop(c);
            const bool empty = R(V0) == 0;
            R(V0) = 0x10;
            if (!guest_branch(c, empty)) {
                set_reg(c, A2, R(V1));
                store_word(c, R(SP) + 0x10, R(V0));
                load_word(c, A0, R(A0) + 0x38);
                R(A3) = 0x10;
                guest_call(c, 0x80056f14, 0x80057018);
            }
        }
    }
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}

enum {
    RESET_CALLBACK = 0x80074218,
    VSYNC_CALLBACK = 0x800742a8,
    STOP_CALLBACK = 0x8007430c,
    RESET_GRAPH = 0x800759b0,
    SPU_QUIT = 0x8007c798,
};

/* jal target; nop: a call with an empty delay slot. */
static void call(CPUState *c, u32 target, u32 resume) {
    guest_call(c, target, resume);
}

/* Clear the 200 48-byte records at 0x800CC468 (first halfword) and reset the tables of
 * 8005EC5C, 8006070C and 8005E600. */
bool nc_psx2_800573C0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_reg(c, V0, 0x2550);
    bool again;
    do {
        set_reg(c, AT, guest_hi(0x800cc468));
        set_reg(c, AT, R(AT) + R(V0));
        store_half(c, R(AT) + lo(0x800cc468), 0);
        set_reg(c, V0, R(V0) - 0x30);
        again = (s32)R(V0) >= 0;
    } while (guest_branch(c, again));
    call(c, 0x8005ec5c, 0x800573ec);
    call(c, 0x8006070c, 0x800573f4);
    call(c, 0x8005e600, 0x800573fc);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Bring up the graphics side: callbacks, ResetGraph(3), the display and geometry setup, and
 * the frame-timing VSync callback 800615B0. */
bool nc_psx2_80062374(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    call(c, RESET_CALLBACK, 0x80062384);
    R(A0) = 3;
    guest_call(c, RESET_GRAPH, 0x8006238c);
    call(c, 0x800705ec, 0x80062394);
    call(c, 0x80079fc8, 0x8006239c);
    call(c, 0x8006febc, 0x800623a4);
    call(c, 0x8007ba24, 0x800623ac);
    set_address(c, A0, 0x800615b0);
    call(c, VSYNC_CALLBACK, 0x800623bc);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* ...and take it down again before leaving the game module. */
bool nc_psx2_800623CC(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    call(c, 0x80062224, 0x800623dc);
    R(A0) = 0;
    guest_call(c, VSYNC_CALLBACK, 0x800623e4);
    call(c, SPU_QUIT, 0x800623ec);
    call(c, 0x8006ff0c, 0x800623f4);
    call(c, 0x8007076c, 0x800623fc);
    R(A0) = 3;
    guest_call(c, RESET_GRAPH, 0x80062404);
    call(c, RESET_CALLBACK, 0x8006240c);
    call(c, STOP_CALLBACK, 0x80062414);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Allocate a0 bytes (rounded up to a word) through 8006F1C8 and zero them; 0 when out of
 * memory. */
bool nc_psx2_80062424(CPUState *c) {
    if (c->budget <= 0)
        return false;
    enum { S1 = 17 };
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, R(A0));
    set_reg(c, V0, R(S1) & 3);
    store_word(c, R(SP) + 0x18, R(RA));
    const bool aligned = R(V0) == 0;
    MEM_W32(R(SP) + 0x10, R(S0));
    if (!guest_branch(c, aligned)) {
        set_reg(c, V1, R(S1) + 4);
        set_reg(c, V0, (u32)-4);
        set_reg(c, S1, R(V1) & R(V0));
    }
    R(A0) = R(S1);
    guest_call(c, 0x8006f1c8, 0x80062454);
    set_reg(c, S0, R(V0));
    const bool got = R(S0) != 0;
    R(A0) = R(S0);
    if (!guest_branch(c, got)) {
        R(V0) = 0;
        guest_branch(c, true); /* j and its delay slot */
    } else {
        set_reg(c, A1, 0);
        R(A2) = R(S1);
        guest_call(c, MEMSET, 0x80062474);
        set_reg(c, V0, R(S0));
    }
    guest_leave(c, 0x20, 0x18, S0, S1, 0x10);
    return true;
}

/* Reset the 32-entry map table at 0x800D7B60 (cleared from its last entry down) and mark
 * the first 5 (or 10 under global flag 0x20000000) cells of both map rows at 0x800D7AE4,
 * then clear the cell list (80062730). */
bool nc_psx2_80062698(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x18, R(RA));
    set_reg(c, V1, 0x1f);
    set_address(c, V0, 0x800d7b60);
    bool again;
    do {
        store_word(c, R(V0), 0);
        set_reg(c, V1, R(V1) - 1);
        again = (s32)R(V1) >= 0;
        R(V0) -= 4;
    } while (guest_branch(c, again));
    load_word(c, V0, R(GP) + 0x244);
    guest_nop(c);
    load_word(c, V0, R(V0));
    set_reg(c, V1, 0x20000000);
    set_reg(c, V0, R(V0) & R(V1));
    {
        const bool small = R(V0) == 0;
        R(A3) = 5;
        if (!guest_branch(c, small))
            set_reg(c, A3, 0xa);
    }
    {
        const bool none = R(A3) == 0;
        R(V1) = 0;
        if (!guest_branch(c, none)) {
            set_reg(c, A2, 0x400000);
            set_reg(c, A2, R(A2) | 0x100);
            set_address(c, V0, 0x800d7ae4);
            set_reg(c, A1, R(V0) + 0x40);
            set_reg(c, A0, R(V0));
            do {
                store_word(c, R(A0), R(A2));
                store_word(c, R(A1), R(A2));
                set_reg(c, A1, R(A1) + 4);
                set_reg(c, V1, R(V1) + 1);
                set_reg(c, V0, (s32)R(V1) < (s32)R(A3));
                again = R(V0) != 0;
                R(A0) += 4;
            } while (guest_branch(c, again));
        }
    }
    call(c, 0x80062730, 0x80062720);
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}

/* A textured model primitive (flag 0x800CF6C8) with a random mirror bit from 8002B5FC. */
bool nc_psx2_8005793C(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, V0, 0x800cf6c8);
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x14, R(RA));
    const bool off = R(V0) == 0;
    MEM_W32(R(S0) + 0xc, R(V0));
    if (!guest_branch(c, off)) {
        set_reg(c, V0, 1);
        store_half(c, R(S0), R(V0));
        set_reg(c, V0, 3);
        store_half(c, R(S0) + 2, R(V0));
        load_half(c, V0, R(A0));
        guest_nop(c);
        store_half(c, R(S0) + 0x10, R(V0));
        load_half(c, V0, R(A0) + 2);
        guest_nop(c);
        store_half(c, R(S0) + 0x12, R(V0));
        load_half(c, V1, R(A0) + 4);
        set_reg(c, V0, 0x100);
        store_half(c, R(S0) + 0x2c, R(V0));
        store_half(c, R(S0) + 0x2a, R(V0));
        store_half(c, R(S0) + 0x28, R(V0));
        store_word(c, R(S0) + 0x40, R(A2));
        store_word(c, R(S0) + 0x3c, 0);
        store_half(c, R(S0) + 0x30, 0);
        MEM_W16(R(S0) + 0x14, (u16)R(V1)); /* in the delay slot of the jal */
        guest_call(c, 0x8002b5fc, 0x800579ac);
        load_word(c, V1, R(S0) + 0xc);
        set_reg(c, V0, R(V0) & 1);
        store_half(c, R(S0) + 0x3a, R(V0));
        model_primitive_tail(c, 0x800579c4);
    }
    guest_leave(c, 0x18, 0x14, S0, S0, 0x10);
    return true;
}
