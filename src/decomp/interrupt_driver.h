#ifndef NC_DECOMP_INTERRUPT_DRIVER_H
#define NC_DECOMP_INTERRUPT_DRIVER_H

#include "decomp/interrupt_control.h" /* set_reg, load_word */

static inline u32 driver_hi(u32 address) {
    return (address + 0x8000u) & 0xffff0000u;
}

/* The SDK looks up the current driver on each call. VSyncCallback(handler)
 * inserts slot zero before the handler argument in the jalr delay slot. */
static inline bool interrupt_driver_call(CPUState *c, u32 driver_slot, u32 offset, u32 resume,
                                         bool vsync_slot_zero) {
    if (c->budget <= 0)
        return false;
    if (vsync_slot_zero)
        set_reg(c, 29, R(29) - 24);
    set_reg(c, 2, driver_hi(driver_slot));
    load_word(c, 2, driver_slot);
    if (vsync_slot_zero)
        set_reg(c, 5, R(4));
    else
        set_reg(c, 29, R(29) - 24);
    MEM_W32(R(29) + 16, R(31));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, 2, R(2) + offset);
    NC_POLL(c, NC_INSN_CYCLES); /* nop */
    R(31) = resume;
    if (vsync_slot_zero)
        R(4) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES); /* jalr v0 and its delay slot */
    nc_call(c, R(2));
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

static inline bool interrupt_callback_status(CPUState *c, u32 address) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, driver_hi(address));
    R(2) = MEM_R16(address);
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* Both mask accessors return the old unsigned halfword. SetIntrMask also
 * leaves the port pointer in v1 and stores the low half of a0. */
static inline bool interrupt_mask(CPUState *c, u32 port_slot, bool write) {
    if (c->budget <= 0)
        return false;
    const unsigned port = write ? 3 : 2;
    set_reg(c, port, driver_hi(port_slot));
    load_word(c, port, port_slot);
    NC_POLL(c, NC_INSN_CYCLES); /* nop */
    R(2) = MEM_R16(R(port));
    NC_POLL(c, NC_LOAD_CYCLES);
    if (write) {
        MEM_W16(R(3), (u16)R(4));
        NC_POLL(c, NC_INSN_CYCLES);
    }
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* Change one DMA callback and update its DICR enable without acknowledging pending IRQs. */
static inline bool set_dma_slot(CPUState *c, u32 slots) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 6, R(4));
    set_reg(c, 3, driver_hi(slots));
    set_reg(c, 3, slots);
    set_reg(c, 2, R(6) << 2);
    set_reg(c, 3, R(2) + R(3));
    load_word(c, 7, R(3));
    set_reg(c, 4, R(5));
    const bool same = R(4) == R(7);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (!same) {
        const bool clear = R(4) == 0;
        R(2) = 0x00ff0000;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        set_reg(c, 5, driver_hi(slots - 4));
        load_word(c, 5, slots - 4);
        set_reg(c, 2, R(2) | 0xffff);
        MEM_W32(R(3), R(4)); /* zero when clearing */
        NC_POLL(c, NC_INSN_CYCLES);
        if (!clear) {
            load_word(c, 4, R(5));
            set_reg(c, 3, R(6) + 16);
            set_reg(c, 4, R(4) & R(2));
            set_reg(c, 2, 1);
            set_reg(c, 2, R(2) << (R(3) & 31));
            set_reg(c, 3, 0x00800000);
            set_reg(c, 2, R(2) | R(3));
            set_reg(c, 4, R(4) | R(2));
            MEM_W32(R(5), R(4));
            NC_POLL(c, NC_INSN_CYCLES);
            NC_POLL(c, 2 * NC_INSN_CYCLES); /* j and its nop */
        } else {
            load_word(c, 3, R(5));
            set_reg(c, 4, R(6) + 16);
            set_reg(c, 3, R(3) & R(2));
            set_reg(c, 2, 0x00800000);
            set_reg(c, 3, R(3) | R(2));
            set_reg(c, 2, 1);
            set_reg(c, 2, R(2) << (R(4) & 31));
            set_reg(c, 2, ~R(2));
            set_reg(c, 3, R(3) & R(2));
            MEM_W32(R(5), R(3));
            NC_POLL(c, NC_INSN_CYCLES);
        }
    }
    R(2) = R(7);
    NC_POLL(c, 2 * NC_INSN_CYCLES); /* jr ra with the old callback */
    return true;
}

/* setIntrVSync returns the previous callback, including when it skips the store. */
static inline bool set_vsync_slot(CPUState *c, u32 table) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, driver_hi(table));
    set_reg(c, 2, table);
    set_reg(c, 4, R(4) << 2);
    set_reg(c, 4, R(4) + R(2));
    load_word(c, 2, R(4));
    NC_POLL(c, NC_INSN_CYCLES); /* nop */
    const bool same = R(5) == R(2);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (!same) {
        MEM_W32(R(4), R(5));
        NC_POLL(c, NC_INSN_CYCLES);
    }
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

#endif
