#include "decomp/psx2_game.h"
#include "decomp/guest_ops.h"

/* PSX2.EXE game routines with no twin in another executable, written instruction for
 * instruction: every register a routine writes is left as the original leaves it and every
 * instruction is charged where the interpreter charges it, so events fall at the same cycle.
 * Names are addresses until the routines are understood. */

enum { ZERO, AT, V0, V1, A0, A1, A2, A3, GP = 28, SP = 29, RA = 31 };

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
    if (c->budget <= 1)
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

bool nc_psx2_8001D040(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 1);
    store_word_at(c, 0x800d4c58, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_8001F5B8(CPUState *c) {
    if (c->budget <= 1)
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
    if (c->budget <= 1)
        return false;
    store_word(c, R(GP) + 0x2d4, 0);
    guest_return(c);
    return true;
}

bool nc_psx2_8003A3E0(CPUState *c) {
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
        return false;
    store_word(c, R(GP) + 0x150, 0);
    store_word(c, R(GP) + 0x154, 0);
    store_word(c, R(GP) + 0x158, 0);
    guest_return(c);
    return true;
}

/* Returns the word at 8, or the word at 0 when that is zero. */
bool nc_psx2_80051A58(CPUState *c) {
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(A0) + 8);
    guest_nop(c);
    if (!guest_branch(c, R(V0) != 0))
        load_word(c, V0, R(A0));
    guest_return(c);
    return true;
}

bool nc_psx2_80051FA0(CPUState *c) {
    if (c->budget <= 1)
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
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 0xd);
    store_half_at(c, 0x800cbff4, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_800573B0(CPUState *c) {
    if (c->budget <= 1)
        return false;
    store_word_at(c, 0x8008ef14, 0);
    guest_return(c);
    return true;
}

bool nc_psx2_8005EC5C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    clear_table(c, 0x800cacc8, 0x428, 0x38);
    guest_return(c);
    return true;
}

bool nc_psx2_8006070C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    clear_table(c, 0x8009b49c, 0x2aa8, 0x68);
    guest_return(c);
    return true;
}

/* An empty routine that allocates and frees a stack frame. */
bool nc_psx2_80061C0C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    set_reg(c, SP, R(SP) + 0x18);
    guest_return(c);
    return true;
}

bool nc_psx2_80063C3C(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, guest_hi(0x800883b4));
    load_half(c, V0, 0x800883b4);
    store_half_at(c, 0x8008ee9c, R(V0));
    guest_return(c);
    return true;
}

bool nc_psx2_80067338(CPUState *c) {
    if (c->budget <= 1)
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
    if (c->budget <= 1)
        return false;
    clear_table(c, 0x800ca7e8, 0x50, 0x14);
    guest_return(c);
    return true;
}

/* Adds the word at gp+0x330, less one, to the word a0 points at. */
bool nc_psx2_8006A96C(CPUState *c) {
    if (c->budget <= 1)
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
    if (c->budget <= 1)
        return false;
    load_word(c, V0, R(A0));
    R(V0) &= 1;
    guest_return(c);
    return true;
}

/* Prints a fixed diagnostic message. */
bool nc_psx2_8006B9FC(CPUState *c) {
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
