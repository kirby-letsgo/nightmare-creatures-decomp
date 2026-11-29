#ifndef NC_DECOMP_CD_STATE_H
#define NC_DECOMP_CD_STATE_H

#include "decomp/guest_ops.h"

/* CdStatus, CdMode and CdLastCom each return one cached unsigned byte. */
static inline bool cd_state_byte(CPUState *c, u32 address) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, guest_hi(address));
    load_byte(c, 2, address);
    guest_return(c);
    return true;
}

static inline bool cd_last_position(CPUState *c, u32 address) {
    if (c->budget <= 0)
        return false;
    set_address(c, 2, address); /* Address of the cached CD position. */
    guest_return(c);
    return true;
}

/* These CD setters return the previous word before installing a0. */
static inline bool exchange_cd_word(CPUState *c, u32 address) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, address);
    store_word_at(c, address, R(4));
    guest_return(c);
    return true;
}

/* CdComstr and CdIntstr return guest pointers into the CD diagnostic strings. */
static inline bool cd_lookup_name(CPUState *c, u32 table, u32 count, u32 unknown) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 4, R(4) & 0xff);
    set_reg(c, 2, R(4) < count);
    const bool known = R(2) != 0;
    R(2) = R(4) << 2;
    if (guest_branch(c, known)) {
        set_reg(c, 1, guest_hi(table));
        set_reg(c, 1, R(1) + R(2));
        load_word(c, 2, R(1) + (u32)(s32)(s16)table);
        guest_branch(c, true);
    } else {
        set_address(c, 2, unknown);
    }
    guest_return(c);
    return true;
}

/* The default callbacks notify the BIOS CD event class through DeliverEvent. */
static inline bool cd_default_event(CPUState *c, u32 spec, u32 resume, u32 deliver) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    set_reg(c, 4, 0xf0000000);
    set_reg(c, 4, 0xf0000003);
    R(5) = spec;
    guest_call(c, deliver, resume); /* DeliverEvent */
    guest_leave_ra(c, 24, 16);
    return true;
}

enum CdDriverResult { CD_RETURN_STATUS, CD_RETURN_ONE, CD_ZERO_IS_SUCCESS };

/* Forward the arguments, then apply the SDK wrapper's return convention. */
static inline bool call_cd_status_driver(CPUState *c, u32 driver, u32 return_pc,
                                         enum CdDriverResult result) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    guest_call(c, driver, return_pc);
    if (result != CD_RETURN_STATUS)
        set_reg(c, 2, result == CD_RETURN_ONE || R(2) == 0);
    guest_leave_ra(c, 24, 16);
    return true;
}

/* Register a handler on one DMA channel (DMACallback) and return its predecessor. */
static inline bool dma_channel_callback(CPUState *c, u32 channel, u32 dma_callback, u32 resume) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    set_reg(c, 5, R(4));
    R(4) = channel;
    guest_call(c, dma_callback, resume); /* DMACallback */
    guest_leave_ra(c, 24, 16);
    return true;
}

/* Register the CD data handler on DMA channel 3. */
static inline bool cd_data_callback(CPUState *c, u32 dma_callback, u32 resume) {
    return dma_channel_callback(c, 3, dma_callback, resume);
}

static inline bool cd_set_test_parameter_count(CPUState *c, u32 address) {
    if (c->budget <= 0)
        return false;
    store_word_at(c, address, R(4));
    guest_return(c);
    return true;
}

/* Clear the CD callbacks and cached status, then install the IRQ 2 handler. */
static inline bool cd_init_interrupt(CPUState *c, u32 state, u32 entry, u32 reset_callback,
                                     u32 interrupt_callback, u32 handler) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    store_word_at(c, state + 4, 0); /* ready callback */
    store_word_at(c, state, 0);     /* sync callback */
    store_word_at(c, state + 20, 0);
    store_word_at(c, state + 16, 0);
    guest_call(c, reset_callback, entry + 0x30); /* ResetCallback */
    set_address(c, 5, handler);
    R(4) = 2;
    guest_call(c, interrupt_callback, entry + 0x40); /* InterruptCallback */
    guest_leave_ra(c, 24, 16);
    return true;
}

/* Mode 2 only reinstalls interrupts. Mode 1 also initializes CD audio volume. */
static inline bool cd_reset(CPUState *c, u32 entry, u32 init_interrupt, u32 init_drive,
                            u32 init_volume) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(16));
    set_reg(c, 16, R(4));
    set_reg(c, 2, 2);
    const bool mode2 = R(16) == R(2);
    MEM_W32(R(29) + 20, R(31));
    if (guest_branch(c, mode2)) {
        R(31) = entry + 0x20;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, init_interrupt); /* CD_initintr */
        R(2) = 1;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } else {
        R(31) = entry + 0x30;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, init_drive); /* CD_init */
        const bool initialized = R(2) == 0;
        R(2) = 0;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (initialized) {
            set_reg(c, 2, 1);
            const bool volume_requested = R(16) == 1;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            if (volume_requested) {
                R(31) = entry + 0x4c;
                NC_POLL(c, 2 * NC_INSN_CYCLES);
                nc_call(c, init_volume); /* CD_initvol */
                const bool volume_ready = R(2) == 0;
                R(2) = 0;
                NC_POLL(c, 2 * NC_INSN_CYCLES);
                if (volume_ready)
                    set_reg(c, 2, 1);
            }
        }
    }
    load_word(c, 31, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

#endif
