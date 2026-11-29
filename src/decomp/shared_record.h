/* The record shared with the launcher, reset by CREDITS.EXE 80019220 and PSX.EXE 8001A444 (the
 * same code; only the gp offset of the record pointer differs). */
#ifndef NC_DECOMP_SHARED_RECORD_H
#define NC_DECOMP_SHARED_RECORD_H

#include "decomp/guest_ops.h"

/* Instruction by instruction, for a budget that can run out inside the routine. */
static inline bool init_shared_record_exact(CPUState *c, u32 slot_offset) {
    const u32 slot = R(28) + slot_offset;
    load_word(c, 2, slot);
    guest_nop(c);
    store_byte(c, R(2) + 0x22, 0);
    load_word(c, 3, slot);
    set_reg(c, 4, 10);
    store_word(c, R(2), 0);
    store_word(c, R(2) + 4, 0);
    set_reg(c, 2, 0x80);
    store_half(c, R(3) + 0x0c, 0);
    store_half(c, R(3) + 0x08, R(2));
    store_half(c, R(3) + 0x0a, R(2));
    store_half(c, R(3) + 0x10, R(2));
    store_half(c, R(3) + 0x16, R(2));
    store_byte(c, R(3) + 0x18, R(4));
    /* Each byte reloads the shared pointer; reg is the pointer, value the stored register. */
    static const struct {
        u8 reg, value_reg, off, value;
    } bytes[] = {
        {3, 2, 0x19, 5},    {3, 2, 0x1a, 0x4d}, {3, 2, 0x1e, 0x13},
        {3, 2, 0x1b, 0x4c}, {2, 4, 0x1f, 0},    {3, 2, 0x1c, 0xb2},
        {2, 4, 0x20, 0xec}, {3, 2, 0x1d, 0xb1}, {2, 4, 0x21, 0},
    };
    for (unsigned i = 0; i < sizeof bytes / sizeof bytes[0]; i++) {
        load_word(c, bytes[i].reg, slot);
        if (bytes[i].value)
            set_reg(c, bytes[i].value_reg, bytes[i].value);
        else
            guest_nop(c);
        store_byte(c, R(bytes[i].reg) + bytes[i].off, R(bytes[i].value_reg));
    }
    load_word(c, 4, slot);
    guest_nop(c);
    load_word(c, 2, R(4) + 4);
    set_reg(c, 3, 0x08000000);
    store_word(c, R(4) + 0x24, 0);
    set_reg(c, 2, R(2) | R(3));
    MEM_W32(R(4) + 4, R(2));
    guest_return(c);
    return true;
}

/* Reset the record shared with the launcher. The displays later subtract 10 and 5 from its two
 * screen-position bytes. */
static inline bool init_shared_record(CPUState *c, u32 slot_offset) {
    const int cost = 36 * NC_INSN_CYCLES + 13 * NC_LOAD_CYCLES;
    if (c->budget <= 0)
        return false;
    if (c->budget <= cost)
        return init_shared_record_exact(c, slot_offset);
    const u32 slot = R(28) + slot_offset;
    u32 record = MEM_R32(slot);
    MEM_W8(record + 0x22, 0);
    const u32 settings = MEM_R32(slot);
    MEM_W32(record, 0);
    MEM_W32(record + 4, 0);
    MEM_W16(settings + 0x0c, 0);
    const u8 halfwords[] = {0x08, 0x0a, 0x10, 0x16};
    for (unsigned i = 0; i < sizeof halfwords; i++)
        MEM_W16(settings + halfwords[i], 128);
    MEM_W8(settings + 0x18, 10);

    /* The guest reloads the shared pointer before each byte store. */
    static const struct {
        u8 off, value;
    } bytes[] = {
        {0x19, 5},    {0x1a, 0x4d}, {0x1e, 0x13}, {0x1b, 0x4c}, {0x1f, 10},
        {0x1c, 0xb2}, {0x20, 0xec}, {0x1d, 0xb1}, {0x21, 0xec},
    };
    for (unsigned i = 0; i < sizeof bytes / sizeof bytes[0]; i++)
        MEM_W8(MEM_R32(slot) + bytes[i].off, bytes[i].value);

    R(4) = MEM_R32(slot);
    R(2) = MEM_R32(R(4) + 4);
    R(3) = 0x08000000;
    MEM_W32(R(4) + 0x24, 0);
    R(2) |= R(3);
    MEM_W32(R(4) + 4, R(2));
    c->budget -= cost;
    return true;
}

#endif
