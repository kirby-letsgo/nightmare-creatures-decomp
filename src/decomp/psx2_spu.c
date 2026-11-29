/* PSX2.EXE (the game): Psy-Q libspu and the libsnd wrappers around it. The driver core is the
 * code CREDITS.EXE links, through spu_driver.h and spu_common_attr.h; the rest (transfer
 * settings, key on/off, pitch conversion and the sound RAM allocator) appears in no other
 * executable and is written out instruction by instruction. */

#include "decomp/psx2_spu.h"
#include "decomp/guest_ops.h"
#include "decomp/spu_common_attr.h"
#include "decomp/spu_control.h"
#include "decomp/spu_driver.h"

static const SpuDriverLayout psx2_spu_driver = {
    .init = 0x8007bbb8,
    .write_by_io = 0x8007be4c,
    .transfer = 0x8007c1a4,
    .wait = 0x8007c704,
    .delay_write = 0x8007c6ac,
    .delay_read = 0x8007c6d8,
    .print = 0x80072c28,
    .timeout_format = 0x80019ce4,
    .reset_label = 0x80019cf4,
    .write_label = 0x80019d04,
    .restore_label = 0x80019d18,
    .registers = 0x8008e320,
    .dma_address = 0x8008e324,
    .dma_blocks = 0x8008e328,
    .dma_control = 0x8008e32c,
    .dma_priority = 0x8008e330,
    .transfer_address = 0x8008e338,
    .io_mode = 0x8008e33c,
    .io_pending = 0x8008e340,
    .settings = 0x8008e344,
    .address_shift = 0x8008e348,
    .initialized = 0x8008e354,
    .callback = 0x8008e358,
    .callback_pending = 0x8008e35c,
    .initial_sample = 0x8008e360,
    .direction = 0x8008e370,
    .dma_source = 0x8008e374,
    .dma_count = 0x8008e378,
    .voice_state = 0x800a0ff0,
};

enum {
    /* Routines. */
    SPU_WRITE = 0x8007c434,       /* _spu_write, which SpuRead calls */
    SPU_SET_ADDRESS = 0x8007c56c, /* _spu_FsetRXXa */
    SPU_SET_MUTE = 0x8007c814,
    SPU_MALLOC = 0x8007c8c0,
    SPU_GC = 0x8007cb88,
    SPU_SET_VOICE_ATTR_FULL = 0x8007d66c, /* _SpuSetVoiceAttr */
    SND_SET_MUTE = 0x8007b9e4,
    TEST_EVENT = 0x80073d4c,

    /* Data. */
    TRANSFER_EVENT = 0x8008deb4, /* the DMA completion event */
    KEY_STATE = 0x8008deb8,      /* voices keyed on */
    TRANSFER_MODE = 0x8008debc,
    MALLOC_RESERVED = 0x8008dec4, /* nonzero when the top of sound RAM is reserved */
    MALLOC_RESERVE = 0x8008dec8,
    KEY_ON_PENDING = 0x8008dee0,
    KEY_FLAGS = 0x8008dee4,
    KEY_MODE = 0x8008e318, /* bit 0: key changes are buffered */
    REGISTERS = 0x8008e320,
    TRANSFER_ADDRESS = 0x8008e338,
    IO_MODE = 0x8008e33c,
    ADDRESS_SHIFT = 0x8008e348,
    ALIGN_MASK = 0x8008e350,
    TRANSFER_DONE = 0x8008e354,
    TRANSFER_CALLBACK = 0x8008e358,
    MALLOC_MAX = 0x8008e37c,
    MALLOC_LAST = 0x8008e380,
    MALLOC_TABLE = 0x8008e384,
    PITCH_TABLE = 0x8008e680,
    KEY_ON_BUFFER = 0x800a0ff0, /* two halfwords each: voices to key on, then off */
    KEY_OFF_BUFFER = 0x800a0ff4,
};

/* --- the driver core shared with CREDITS.EXE ----------------------------------------------- */

bool nc_psx2_spu_init(CPUState *c) {
    return spu_init(c, &psx2_spu_driver);
}

bool nc_psx2_spu_write_by_io(CPUState *c) {
    return spu_write_by_io(c, &psx2_spu_driver);
}

bool nc_psx2_spu_transfer(CPUState *c) {
    return spu_transfer_command(c, &psx2_spu_driver);
}

bool nc_psx2_spu_set_common_attr(CPUState *c) {
    static const SpuCommonAttrLayout layout = {
        .entry = 0x8007d2b0, .jump_table = 0x80019d2c, .registers = REGISTERS};
    return spu_set_common_attr(c, &layout);
}

/* --- transfers ----------------------------------------------------------------------------- */

/* SpuSetTransferMode(mode): 0 selects DMA, 1 I/O; other values keep the mode word but select
 * DMA for the driver. */
bool nc_psx2_spu_set_transfer_mode(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool zero = R(4) == 0;
    R(2) = 1;
    if (guest_branch(c, zero)) {
        set_reg(c, 2, 0);
    } else {
        bool other = R(4) != R(2);
        R(2) = 0;
        if (!guest_branch(c, other)) {
            R(2) = 1;
            guest_branch(c, true);
        }
    }
    store_word_at(c, TRANSFER_MODE, R(4));
    store_word_at(c, IO_MODE, R(2));
    guest_return(c);
    return true;
}

/* SpuSetTransferStartAddr(addr): addresses past the reserved area (0x1010..0x7fff8) return
 * zero; others set the transfer address register and return its value. */
bool nc_psx2_spu_set_transfer_start(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 0x18);
    set_reg(c, 5, R(4));
    set_reg(c, 2, 0x70000);
    set_reg(c, 2, 0x7efe8);
    set_reg(c, 3, R(5) - 0x1010);
    set_reg(c, 2, R(2) < R(3));
    bool outside = R(2) != 0;
    MEM_W32(R(29) + 0x10, R(31));
    if (guest_branch(c, outside)) {
        set_reg(c, 2, 0);
    } else {
        R(4) = UINT32_MAX;
        guest_call(c, SPU_SET_ADDRESS, 0x8007d1a8);
        store_half_at(c, TRANSFER_ADDRESS, R(2));
        set_reg(c, 2, guest_hi(TRANSFER_ADDRESS));
        load_half(c, 2, TRANSFER_ADDRESS);
        guest_branch(c, true);
    }
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* SpuIsTransferCompleted(flag): with SPU_TRANSFER_WAIT (1) wait for the DMA event. */
bool nc_psx2_spu_is_transfer_completed(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, TRANSFER_MODE);
    set_reg(c, 29, R(29) - 0x20);
    store_word(c, R(29) + 0x14, R(17));
    set_reg(c, 17, R(4));
    store_word(c, R(29) + 0x10, R(16));
    set_reg(c, 16, 1);
    bool io = R(2) == R(16);
    MEM_W32(R(29) + 0x18, R(31));
    bool done = guest_branch(c, io);
    if (!done) {
        load_word_hi(c, 2, TRANSFER_DONE);
        guest_nop(c);
        done = !guest_branch(c, R(2) != R(16));
    }
    if (done) {
        R(2) = 1;
        guest_branch(c, true);
    } else {
        load_word_hi(c, 4, TRANSFER_EVENT);
        guest_call(c, TEST_EVENT, 0x8007d258);
        bool store;
        if (guest_branch(c, R(17) != R(16))) {
            store = !guest_branch(c, R(2) != R(16));
        } else {
            bool fired = R(2) != 0;
            R(2) = 1;
            if (!guest_branch(c, fired)) {
                for (;;) {
                    load_word_hi(c, 4, TRANSFER_EVENT);
                    guest_call(c, TEST_EVENT, 0x8007d278);
                    fired = R(2) != 0;
                    R(2) = 1;
                    if (!guest_branch(c, !fired))
                        break;
                }
                guest_branch(c, true);
            }
            store = true;
        }
        if (store)
            store_word_at(c, TRANSFER_DONE, R(2));
    }
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* SpuRead(addr, size): size is clamped to 0x7eff0; returns the size. */
bool nc_psx2_spu_read(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 0x18);
    store_word(c, R(29) + 0x10, R(16));
    set_reg(c, 16, R(5));
    set_reg(c, 2, 0x70000);
    set_reg(c, 2, 0x7eff0);
    set_reg(c, 2, R(2) < R(16));
    bool fits = R(2) == 0;
    MEM_W32(R(29) + 0x14, R(31));
    if (!guest_branch(c, fits)) {
        set_reg(c, 16, 0x70000);
        set_reg(c, 16, 0x7eff0);
    }
    R(5) = R(16);
    guest_call(c, SPU_WRITE, 0x8007d150);
    load_word_hi(c, 2, TRANSFER_CALLBACK);
    guest_nop(c);
    bool callback = R(2) != 0;
    R(2) = R(16);
    if (!guest_branch(c, callback))
        store_word_at(c, TRANSFER_DONE, 0);
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}

/* --- voices -------------------------------------------------------------------------------- */

/* SpuSetMute(on): set or clear the mute bit (0x4000 clear = muted) of SPUCNT. */
bool nc_psx2_spu_set_mute(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool off = R(4) == 0;
    bool store = true;
    if (guest_branch(c, off)) {
        load_word_hi(c, 3, REGISTERS);
        guest_nop(c);
        load_half(c, 2, R(3) + 0x1aa);
        R(2) |= 0x4000;
        guest_branch(c, true);
    } else {
        set_reg(c, 2, 1);
        if (guest_branch(c, R(4) == R(2))) {
            load_word_hi(c, 3, REGISTERS);
            guest_nop(c);
            load_half(c, 2, R(3) + 0x1aa);
            guest_nop(c);
            set_reg(c, 2, R(2) & 0xbfff);
        } else {
            guest_branch(c, true);
            store = false;
        }
    }
    if (store)
        store_half(c, R(3) + 0x1aa, R(2));
    R(2) = R(4);
    guest_return(c);
    return true;
}

/* Clear `bits` in the halfword at `address` if any of them is set. */
static void clear_buffered_key(CPUState *c, u32 address, unsigned bits_reg, bool *done) {
    set_reg(c, 2, guest_hi(address));
    load_half(c, 2, address);
    guest_nop(c);
    set_reg(c, 2, R(2) & R(bits_reg));
    *done = guest_branch(c, R(2) == 0);
    if (!*done) {
        set_reg(c, 2, guest_hi(address));
        load_half(c, 2, address);
        set_reg(c, 3, ~R(bits_reg));
        set_reg(c, 2, R(2) & R(3));
        store_half_at(c, address, R(2));
    }
}

/* SpuSetKey(on, voices): key the 24 voice bits on or off, directly or into the buffers that
 * libsnd flushes once per tick. */
bool nc_psx2_spu_set_key(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, 0xff0000);
    set_reg(c, 2, 0xffffff);
    set_reg(c, 5, R(5) & R(2));
    set_reg(c, 6, R(5));
    set_reg(c, 8, R(5) >> 16);
    bool off = R(4) == 0;
    R(7) = R(8);
    if (guest_branch(c, off)) {
        load_word_hi(c, 2, KEY_MODE);
        guest_nop(c);
        set_reg(c, 2, R(2) & 1);
        if (guest_branch(c, R(2) == 0)) {
            load_word_hi(c, 2, REGISTERS);
            load_word_hi(c, 3, KEY_STATE);
            store_half(c, R(2) + 0x18c, R(6));
            store_half(c, R(2) + 0x18e, R(7));
            set_reg(c, 2, ~R(5));
            set_reg(c, 2, R(2) & R(3));
            store_word_at(c, KEY_STATE, R(2));
        } else {
            set_address(c, 2, KEY_OFF_BUFFER);
            store_half(c, R(2), R(6));
            store_half_at(c, KEY_OFF_BUFFER + 2, R(7));
            load_word_hi(c, 2, KEY_FLAGS);
            guest_nop(c);
            set_reg(c, 2, R(2) | 1);
            store_word_at(c, KEY_FLAGS, R(2));
            load_word_hi(c, 2, KEY_ON_PENDING);
            set_reg(c, 3, ~R(5));
            set_reg(c, 2, R(3) & R(2));
            store_word_at(c, KEY_ON_PENDING, R(2));
            set_reg(c, 2, guest_hi(KEY_ON_BUFFER));
            load_half(c, 2, KEY_ON_BUFFER);
            guest_nop(c);
            set_reg(c, 2, R(2) & R(5));
            if (!guest_branch(c, R(2) == 0)) {
                set_reg(c, 2, guest_hi(KEY_ON_BUFFER));
                load_half(c, 2, KEY_ON_BUFFER);
                guest_nop(c);
                set_reg(c, 2, R(2) & R(3));
                store_half_at(c, KEY_ON_BUFFER, R(2));
            }
            bool done;
            clear_buffered_key(c, KEY_ON_BUFFER + 2, 8, &done);
            if (!done)
                guest_branch(c, true);
        }
    } else {
        set_reg(c, 2, 1);
        if (!guest_branch(c, R(4) != R(2))) {
            load_word_hi(c, 2, KEY_MODE);
            guest_nop(c);
            set_reg(c, 2, R(2) & 1);
            if (guest_branch(c, R(2) == 0)) {
                load_word_hi(c, 2, KEY_STATE);
                load_word_hi(c, 3, REGISTERS);
                set_reg(c, 2, R(5) | R(2));
                store_half(c, R(3) + 0x188, R(6));
                store_half(c, R(3) + 0x18a, R(7));
                guest_branch(c, true);
                store_word_at(c, KEY_STATE, R(2));
            } else {
                set_address(c, 2, KEY_ON_BUFFER);
                store_half(c, R(2), R(6));
                store_half_at(c, KEY_ON_BUFFER + 2, R(7));
                load_word_hi(c, 2, KEY_FLAGS);
                guest_nop(c);
                set_reg(c, 2, R(2) | 1);
                store_word_at(c, KEY_FLAGS, R(2));
                load_word_hi(c, 2, KEY_ON_PENDING);
                guest_nop(c);
                set_reg(c, 2, R(5) | R(2));
                store_word_at(c, KEY_ON_PENDING, R(2));
                bool done;
                clear_buffered_key(c, KEY_OFF_BUFFER, 5, &done);
                clear_buffered_key(c, KEY_OFF_BUFFER + 2, 8, &done);
                if (!done)
                    guest_branch(c, true);
            }
        }
    }
    guest_return(c);
    return true;
}

/* SpuGetKeyStatus(voices): the state of the lowest voice in the mask: 1 keyed on, 3 keyed on
 * and silent, 2 keyed off and sounding, 0 off; -1 for an empty mask. */
bool nc_psx2_spu_get_key_status(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 5, UINT32_MAX);
    set_reg(c, 3, 0);
    set_reg(c, 6, 1);
    set_reg(c, 2, R(6) << (R(3) & 31));
    for (;;) {
        set_reg(c, 2, R(4) & R(2));
        if (guest_branch(c, R(2) != 0)) {
            R(5) = R(3);
            guest_branch(c, true);
            break;
        }
        set_reg(c, 3, R(3) + 1);
        set_reg(c, 2, (s32)R(3) < 0x18);
        bool more = R(2) != 0;
        R(2) = R(6) << (R(3) & 31);
        if (!guest_branch(c, more))
            break;
    }
    set_reg(c, 2, UINT32_MAX);
    bool found = R(5) != R(2);
    R(3) = R(5) << 4;
    if (!guest_branch(c, found)) {
        guest_branch(c, true);
    } else {
        load_word_hi(c, 2, REGISTERS);
        load_word_hi(c, 4, KEY_STATE);
        set_reg(c, 3, R(3) + R(2));
        set_reg(c, 2, 1);
        set_reg(c, 2, R(2) << (R(5) & 31));
        set_reg(c, 2, R(2) & R(4));
        load_half(c, 3, R(3) + 0xc);
        if (guest_branch(c, R(2) == 0)) {
            set_reg(c, 2, R(3) != 0);
            set_reg(c, 2, R(2) << 1);
        } else {
            bool silent = R(3) == 0;
            R(2) = 3;
            if (!guest_branch(c, silent)) {
                R(2) = 1;
                guest_branch(c, true);
            }
        }
    }
    guest_return(c);
    return true;
}

/* _spu_note2pitch(center_note, center_fine, note, fine): the pitch register value. */
bool nc_psx2_spu_note_to_pitch(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 7, R(7) & 0xffff);
    set_reg(c, 5, R(5) & 0xffff);
    set_reg(c, 2, R(7) + R(5));
    bool positive = (s32)R(2) >= 0;
    R(8) = R(4);
    if (!guest_branch(c, positive))
        set_reg(c, 2, R(2) + 7);
    set_reg(c, 2, (u32)((s32)R(2) >> 3));
    set_reg(c, 5, R(2));
    set_reg(c, 2, (s32)R(2) < 0x10);
    bool small = R(2) != 0;
    R(3) = 0;
    if (!guest_branch(c, small)) {
        for (;;) {
            set_reg(c, 2, R(5) - 0x10);
            set_reg(c, 5, R(2));
            set_reg(c, 2, R(2) << 16);
            set_reg(c, 2, (u32)((s32)R(2) >> 16));
            set_reg(c, 2, (s32)R(2) < 0x10);
            bool more = R(2) == 0;
            R(3) += 1;
            if (!guest_branch(c, more))
                break;
        }
    }
    set_reg(c, 2, R(5) << 16);
    bool nonnegative = (s32)R(2) >= 0;
    R(4) = 0x2aaa0000;
    if (!guest_branch(c, nonnegative))
        set_reg(c, 5, 0);
    set_reg(c, 4, 0x2aaaaaab);
    set_reg(c, 2, R(6) + 0x3c);
    set_reg(c, 2, R(2) - R(8));
    set_reg(c, 2, R(3) + R(2));
    set_reg(c, 2, R(2) << 16);
    set_reg(c, 3, (u32)((s32)R(2) >> 16));
    nc_mult(c, R(3), R(4));
    guest_nop(c);
    set_reg(c, 2, (u32)((s32)R(2) >> 31));
    set_reg(c, 4, c->hi);
    set_reg(c, 4, (u32)((s32)R(4) >> 1));
    set_reg(c, 4, R(4) - R(2)); /* octave */
    set_reg(c, 2, R(4) << 1);
    set_reg(c, 2, R(2) + R(4));
    set_reg(c, 2, R(2) << 2);
    set_reg(c, 3, R(3) - R(2)); /* semitone */
    set_reg(c, 3, R(3) << 16);
    set_reg(c, 3, (u32)((s32)R(3) >> 12));
    set_reg(c, 2, R(5) << 16);
    set_reg(c, 2, (u32)((s32)R(2) >> 16));
    set_reg(c, 3, R(3) + R(2));
    set_reg(c, 3, R(3) << 1);
    set_reg(c, 1, guest_hi(PITCH_TABLE));
    set_reg(c, 1, R(1) + R(3));
    load_half(c, 3, PITCH_TABLE + R(3));
    set_reg(c, 4, R(4) - 5);
    set_reg(c, 4, R(4) << 16);
    set_reg(c, 2, (u32)((s32)R(4) >> 16));
    if (!guest_branch(c, (s32)R(2) <= 0)) {
        R(3) <<= R(2) & 31;
        guest_branch(c, true);
    } else if (!guest_branch(c, (s32)R(2) >= 0)) {
        set_reg(c, 3, R(3) & 0xffff);
        set_reg(c, 2, -R(2));
        set_reg(c, 3, (u32)((s32)R(3) >> (R(2) & 31)));
    }
    R(2) = R(3) & 0xffff;
    guest_return(c);
    return true;
}

/* div rs, rt followed by the compiler's divide-by-zero and overflow checks. The divisor here
 * is a power of two, so neither break is reached. */
static void checked_divide(CPUState *c, u32 dividend, u32 divisor) {
    nc_div(c, dividend, divisor);
    guest_nop(c);
    guest_branch(c, divisor != 0);
    set_reg(c, 1, UINT32_MAX);
    R(1) = 0x80000000u;
    guest_branch(c, true);
}

/* _spu_pitch2note(center_note, center_fine, pitch): (note << 8 | fine), or -1 when the note
 * falls outside 0..127. */
bool nc_psx2_spu_pitch_to_note(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 8, R(4));
    set_reg(c, 9, R(5));
    set_reg(c, 7, 0);
    set_reg(c, 3, 0);
    set_reg(c, 5, R(6) & 0xffff);
    for (;;) {
        set_reg(c, 2, (u32)((s32)R(5) >> (R(3) & 31)));
        set_reg(c, 2, R(2) & 1);
        if (!guest_branch(c, R(2) == 0))
            set_reg(c, 7, R(3)); /* highest set bit */
        set_reg(c, 3, R(3) + 1);
        set_reg(c, 2, (s32)R(3) < 0x10);
        bool more = R(2) != 0;
        R(2) = 1;
        if (!guest_branch(c, more))
            break;
    }
    set_reg(c, 5, R(7) + 1);
    set_reg(c, 5, R(2) << (R(5) & 31));
    set_reg(c, 2, R(2) << (R(7) & 31));
    set_reg(c, 5, R(5) - R(2));
    set_reg(c, 4, R(6) & 0xffff);
    set_reg(c, 4, R(4) - R(2));
    set_reg(c, 6, R(4) << 1);
    set_reg(c, 6, R(6) + R(4));
    set_reg(c, 6, R(6) << 2);
    checked_divide(c, R(6), R(5));
    set_reg(c, 6, c->lo);
    guest_nop(c);
    guest_nop(c);
    nc_mult(c, R(5), R(6));
    guest_nop(c);
    set_reg(c, 3, c->lo);
    set_reg(c, 2, 0x2aaa0000);
    set_reg(c, 2, 0x2aaaaaab);
    nc_mult(c, R(3), R(2));
    guest_nop(c);
    set_reg(c, 3, (u32)((s32)R(3) >> 31));
    set_reg(c, 2, c->hi);
    set_reg(c, 2, (u32)((s32)R(2) >> 1));
    set_reg(c, 2, R(2) - R(3));
    set_reg(c, 4, R(4) - R(2));
    set_reg(c, 3, R(4) << 1);
    set_reg(c, 3, R(3) + R(4));
    set_reg(c, 3, R(3) << 9);
    checked_divide(c, R(3), R(5));
    set_reg(c, 3, c->lo);
    set_reg(c, 5, R(8) & 0xffff);
    set_reg(c, 4, R(7) - 0xc);
    set_reg(c, 2, R(4) << 1);
    set_reg(c, 2, R(2) + R(4));
    set_reg(c, 2, R(2) << 2);
    set_reg(c, 5, R(5) + R(2));
    set_reg(c, 5, R(5) + R(6));
    set_reg(c, 2, R(9) & 0xffff);
    set_reg(c, 3, R(2) + R(3));
    bool positive = (s32)R(3) >= 0;
    R(2) = R(3);
    if (!guest_branch(c, positive))
        set_reg(c, 2, R(3) + 0x7f);
    set_reg(c, 4, (u32)((s32)R(2) >> 7));
    set_reg(c, 2, R(4) << 7);
    set_reg(c, 4, R(3) - R(2));
    set_reg(c, 2, (s32)R(3) < 0x80);
    set_reg(c, 2, R(2) ^ 1);
    set_reg(c, 5, R(5) + R(2));
    bool negative = (s32)R(5) < 0;
    R(2) = (s32)R(5) < 0x80;
    bool valid = false;
    if (!guest_branch(c, negative)) {
        bool high = R(2) == 0;
        R(2) = R(5) << 8;
        if (!guest_branch(c, high)) {
            R(2) |= R(4);
            guest_branch(c, true);
            valid = true;
        }
    }
    if (!valid)
        set_reg(c, 2, UINT32_MAX);
    guest_return(c);
    return true;
}

/* SpuSetVoiceAttr(attr): _SpuSetVoiceAttr(attr, 0, 23, 0) for every voice. */
bool nc_psx2_spu_set_voice_attr(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 0x18);
    store_word(c, R(29) + 0x10, R(31));
    set_reg(c, 5, 0);
    set_reg(c, 6, 0x17);
    R(7) = 0;
    guest_call(c, SPU_SET_VOICE_ATTR_FULL, 0x8007d65c);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* --- sound RAM allocator ------------------------------------------------------------------- */

/* SpuInitMalloc(count, table): an empty table of `count` blocks; returns count, or 0. */
bool nc_psx2_spu_init_malloc(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, R(4));
    bool positive = (s32)R(2) > 0;
    R(3) = 0x40000000;
    if (!guest_branch(c, positive)) {
        R(2) = 0;
        guest_branch(c, true);
    } else {
        load_word_hi(c, 4, ADDRESS_SHIFT);
        set_reg(c, 3, 0x40001010);
        store_word(c, R(5), R(3));
        set_reg(c, 3, 0x10000);
        store_word_at(c, MALLOC_TABLE, R(5));
        store_word_at(c, MALLOC_LAST, 0);
        store_word_at(c, MALLOC_MAX, R(2));
        set_reg(c, 3, R(3) << (R(4) & 31));
        set_reg(c, 3, R(3) - 0x1010);
        store_word(c, R(5) + 4, R(3));
    }
    guest_return(c);
    return true;
}

/* _spu_gcSPU: merge adjacent free blocks, drop empty ones, sort the used blocks by address and
 * re-terminate the table. Table entries are (address | flags, size); bit 31 marks a free block,
 * bit 30 the terminator, and 0x2fffffff an entry to be discarded. */
bool nc_psx2_spu_collect_garbage(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, guest_hi(MALLOC_LAST));
    load_word(c, 2, MALLOC_LAST);
    guest_nop(c);
    {
        bool empty = (s32)R(2) < 0;
        R(9) = 0;
        if (guest_branch(c, empty))
            goto L_CC68;
    }
    set_reg(c, 12, 0x80000000);
    set_reg(c, 10, 0x2fff0000);
    set_reg(c, 10, 0x2fffffff);
    set_reg(c, 11, 0x0fff0000);
    load_word_hi(c, 8, MALLOC_TABLE);
    set_reg(c, 11, 0x0fffffff);
    set_reg(c, 7, R(8));
L_CBBC:
    load_word(c, 2, R(7));
    guest_nop(c);
    set_reg(c, 2, R(2) & R(12));
    {
        bool used = R(2) == 0;
        R(6) = R(9) + 1;
        if (guest_branch(c, used))
            goto L_CC40;
    }
    set_reg(c, 2, R(6) << 3);
    set_reg(c, 3, R(2) + R(8));
    for (;;) {
        load_word(c, 2, R(3));
        guest_nop(c);
        bool keep = R(2) != R(10);
        R(3) += 8;
        if (guest_branch(c, keep))
            break;
        R(6) += 1;
        guest_branch(c, true);
    }
    set_reg(c, 2, R(6) << 3);
    set_reg(c, 5, R(2) + R(8));
    load_word(c, 3, R(5));
    guest_nop(c);
    set_reg(c, 2, R(3) & R(12));
    {
        bool used = R(2) == 0;
        R(2) = R(3) & R(11);
        if (guest_branch(c, used))
            goto L_CC40;
    }
    load_word(c, 3, R(7));
    load_word(c, 4, R(7) + 4);
    set_reg(c, 3, R(3) & R(11));
    set_reg(c, 3, R(3) + R(4));
    if (guest_branch(c, R(2) != R(3)))
        goto L_CC40;
    store_word(c, R(5), R(10));
    load_word(c, 2, R(7) + 4);
    load_word(c, 3, R(5) + 4);
    guest_nop(c);
    set_reg(c, 2, R(2) + R(3));
    MEM_W32(R(7) + 4, R(2));
    guest_branch(c, true);
    goto L_CC48;
L_CC40:
    set_reg(c, 7, R(7) + 8);
    set_reg(c, 9, R(9) + 1);
L_CC48:
    load_word_hi(c, 2, MALLOC_LAST);
    guest_nop(c);
    set_reg(c, 2, (s32)R(2) < (s32)R(9));
    if (guest_branch(c, R(2) == 0))
        goto L_CBBC;
    load_word_hi(c, 2, MALLOC_LAST);
L_CC68:
    guest_nop(c);
    {
        bool empty = (s32)R(2) < 0;
        R(9) = 0;
        if (!guest_branch(c, empty)) {
            set_reg(c, 5, 0x2fff0000);
            set_reg(c, 5, 0x2fffffff);
            set_reg(c, 4, R(2));
            load_word_hi(c, 3, MALLOC_TABLE);
            for (;;) {
                guest_nop(c);
                load_word(c, 2, R(3) + 4);
                guest_nop(c);
                bool sized = R(2) != 0;
                R(9) += 1;
                if (!guest_branch(c, sized))
                    store_word(c, R(3), R(5));
                set_reg(c, 2, (s32)R(4) < (s32)R(9));
                bool more = R(2) == 0;
                R(3) += 8;
                if (!guest_branch(c, more))
                    break;
            }
        }
    }
    load_word_hi(c, 3, MALLOC_LAST);
    guest_nop(c);
    {
        bool empty = (s32)R(3) < 0;
        R(9) = 0;
        if (guest_branch(c, empty))
            goto L_CD74;
    }
    set_reg(c, 14, 0x40000000);
    set_reg(c, 12, 0x0fff0000);
    load_word_hi(c, 13, MALLOC_TABLE);
    set_reg(c, 12, 0x0fffffff);
    set_reg(c, 10, R(13));
L_CCD8:
    load_word(c, 2, R(10));
    guest_nop(c);
    set_reg(c, 2, R(2) & R(14));
    if (guest_branch(c, R(2) != 0))
        goto L_CD74;
    set_reg(c, 6, R(9) + 1);
    set_reg(c, 2, (s32)R(3) < (s32)R(6));
    {
        bool last = R(2) != 0;
        R(2) = R(6) << 3;
        if (guest_branch(c, last))
            goto L_CD5C;
    }
    set_reg(c, 8, R(10));
    load_word_hi(c, 11, MALLOC_LAST);
    set_reg(c, 4, R(2) + R(13));
    for (;;) {
        load_word(c, 5, R(4));
        guest_nop(c);
        set_reg(c, 2, R(5) & R(14));
        bool end = R(2) != 0;
        R(2) = R(5) & R(12);
        if (guest_branch(c, end))
            break;
        load_word(c, 7, R(8));
        guest_nop(c);
        set_reg(c, 3, R(7) & R(12));
        set_reg(c, 2, R(2) < R(3));
        bool in_order = R(2) == 0;
        R(6) += 1;
        if (!guest_branch(c, in_order)) {
            store_word(c, R(8), R(5));
            load_word(c, 2, R(4) + 4);
            load_word(c, 3, R(8) + 4);
            store_word(c, R(8) + 4, R(2));
            store_word(c, R(4), R(7));
            store_word(c, R(4) + 4, R(3));
        }
        set_reg(c, 2, (s32)R(11) < (s32)R(6));
        bool more = R(2) == 0;
        R(4) += 8;
        if (!guest_branch(c, more))
            break;
    }
L_CD5C:
    load_word_hi(c, 3, MALLOC_LAST);
    set_reg(c, 9, R(9) + 1);
    set_reg(c, 2, (s32)R(3) < (s32)R(9));
    {
        bool more = R(2) == 0;
        R(10) += 8;
        if (guest_branch(c, more))
            goto L_CCD8;
    }
L_CD74:
    load_word_hi(c, 5, MALLOC_LAST);
    guest_nop(c);
    {
        bool empty = (s32)R(5) < 0;
        R(9) = 0;
        if (!guest_branch(c, empty)) {
            set_reg(c, 8, 0x40000000);
            set_reg(c, 7, 0x2fff0000);
            load_word_hi(c, 6, MALLOC_TABLE);
            set_reg(c, 7, 0x2fffffff);
            set_reg(c, 4, R(6));
            for (;;) {
                load_word(c, 3, R(4));
                guest_nop(c);
                set_reg(c, 2, R(3) & R(8));
                if (guest_branch(c, R(2) != 0))
                    break;
                bool keep = R(3) != R(7);
                R(2) = R(5) << 3;
                if (!guest_branch(c, keep)) {
                    /* Move the terminator up over the first discarded entry. */
                    set_reg(c, 2, R(2) + R(6));
                    load_word(c, 3, R(2));
                    guest_nop(c);
                    store_word(c, R(4), R(3));
                    load_word(c, 2, R(2) + 4);
                    store_word_at(c, MALLOC_LAST, R(9));
                    MEM_W32(R(4) + 4, R(2));
                    guest_branch(c, true);
                    break;
                }
                load_word_hi(c, 5, MALLOC_LAST);
                set_reg(c, 9, R(9) + 1);
                set_reg(c, 2, (s32)R(5) < (s32)R(9));
                bool more = R(2) == 0;
                R(4) += 8;
                if (!guest_branch(c, more))
                    break;
            }
        }
    }
    load_word_hi(c, 2, MALLOC_LAST);
    guest_nop(c);
    set_reg(c, 9, R(2) - 1);
    {
        bool none = (s32)R(9) < 0;
        R(2) = R(9) << 3;
        if (!guest_branch(c, none)) {
            set_reg(c, 8, 0x80000000);
            set_reg(c, 6, 0x0fff0000);
            set_reg(c, 6, 0x0fffffff);
            set_reg(c, 7, 0x40000000);
            load_word_hi(c, 5, MALLOC_TABLE);
            guest_nop(c);
            set_reg(c, 4, R(2) + R(5));
            /* Free blocks just below the terminator join it. */
            for (;;) {
                load_word(c, 3, R(4));
                guest_nop(c);
                set_reg(c, 2, R(3) & R(8));
                bool used = R(2) == 0;
                R(2) = R(3) & R(6);
                if (guest_branch(c, used))
                    break;
                load_word_hi(c, 3, MALLOC_LAST);
                set_reg(c, 2, R(2) | R(7));
                store_word(c, R(4), R(2));
                load_word(c, 2, R(4) + 4);
                store_word_at(c, MALLOC_LAST, R(9));
                set_reg(c, 3, R(3) << 3);
                set_reg(c, 3, R(3) + R(5));
                load_word(c, 3, R(3) + 4);
                set_reg(c, 9, R(9) - 1);
                set_reg(c, 2, R(2) + R(3));
                store_word(c, R(4) + 4, R(2));
                bool more = (s32)R(9) >= 0;
                R(4) -= 8;
                if (!guest_branch(c, more))
                    break;
            }
        }
    }
    guest_return(c);
    return true;
}

/* SpuMalloc(size): the sound RAM address of a new block of at least `size` bytes, or -1. */
bool nc_psx2_spu_malloc(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, guest_hi(MALLOC_RESERVED));
    load_word(c, 2, MALLOC_RESERVED);
    set_reg(c, 29, R(29) - 0x28);
    store_word(c, R(29) + 0x14, R(17));
    set_reg(c, 17, R(4));
    store_word(c, R(29) + 0x10, R(16));
    set_reg(c, 16, 0);
    store_word(c, R(29) + 0x18, R(18));
    set_reg(c, 18, UINT32_MAX);
    store_word(c, R(29) + 0x20, R(31));
    {
        bool reserved = R(2) != 0;
        MEM_W32(R(29) + 0x1c, R(19));
        if (!guest_branch(c, reserved)) {
            R(19) = 0;
            guest_branch(c, true);
        } else {
            set_reg(c, 2, 0x10000);
            load_word_hi(c, 3, MALLOC_RESERVE);
            load_word_hi(c, 4, ADDRESS_SHIFT);
            set_reg(c, 2, R(2) - R(3));
            set_reg(c, 19, R(2) << (R(4) & 31)); /* bytes kept free at the top */
        }
    }
    load_word_hi(c, 3, ALIGN_MASK);
    guest_nop(c);
    set_reg(c, 2, ~R(3));
    set_reg(c, 2, R(17) & R(2));
    {
        bool aligned = R(2) == 0;
        R(4) = R(17);
        if (!guest_branch(c, aligned))
            set_reg(c, 4, R(17) + R(3));
    }
    load_word_hi(c, 2, ADDRESS_SHIFT);
    load_word_hi(c, 3, MALLOC_TABLE);
    set_reg(c, 17, (u32)((s32)R(4) >> (R(2) & 31)));
    set_reg(c, 17, R(17) << (R(2) & 31));
    load_word(c, 2, R(3));
    set_reg(c, 3, 0x40000000);
    set_reg(c, 2, R(2) & R(3));
    if (!guest_branch(c, R(2) == 0)) {
        R(18) = 0; /* the table is empty: take the terminator */
        guest_branch(c, true);
        goto L_C9EC;
    }
    guest_call(c, SPU_GC, 0x8007c970);
    load_word_hi(c, 3, MALLOC_MAX);
    guest_nop(c);
    set_reg(c, 2, (s32)R(16) < (s32)R(3));
    {
        bool none = R(2) == 0;
        R(2) = R(16) << 3;
        if (guest_branch(c, none))
            goto L_C9EC;
    }
    set_reg(c, 7, 0x40000000);
    set_reg(c, 6, 0x80000000);
    set_reg(c, 5, R(3));
    load_word_hi(c, 3, MALLOC_TABLE);
    guest_nop(c);
    set_reg(c, 4, R(2) + R(3));
    for (;;) {
        load_word(c, 3, R(4));
        guest_nop(c);
        set_reg(c, 2, R(3) & R(7));
        bool take = R(2) != 0; /* the terminator */
        R(2) = R(3) & R(6);
        if (!guest_branch(c, take)) {
            if (!guest_branch(c, R(2) == 0)) {
                load_word(c, 2, R(4) + 4);
                guest_nop(c);
                set_reg(c, 2, R(2) < R(17));
                take = !guest_branch(c, R(2) != 0);
            }
        }
        if (take) {
            R(18) = R(16);
            guest_branch(c, true);
            break;
        }
        set_reg(c, 16, R(16) + 1);
        set_reg(c, 2, (s32)R(16) < (s32)R(5));
        bool more = R(2) != 0;
        R(4) += 8;
        if (!guest_branch(c, more))
            break;
    }
L_C9EC:
    set_reg(c, 2, UINT32_MAX);
    {
        bool failed = R(18) == R(2);
        R(16) = R(18) << 3;
        if (guest_branch(c, failed))
            goto L_CB68;
    }
    load_word_hi(c, 7, MALLOC_TABLE);
    guest_nop(c);
    set_reg(c, 6, R(16) + R(7));
    load_word(c, 3, R(6));
    set_reg(c, 8, 0x40000000);
    set_reg(c, 2, R(3) & R(8));
    if (!guest_branch(c, R(2) == 0)) {
        /* Split the terminator: the block takes its place and a new terminator follows. */
        load_word_hi(c, 2, MALLOC_MAX);
        guest_nop(c);
        set_reg(c, 2, (s32)R(18) < (s32)R(2));
        {
            bool full = R(2) == 0;
            R(2) = UINT32_MAX;
            if (guest_branch(c, full))
                goto L_CB68;
        }
        load_word(c, 2, R(6) + 4);
        guest_nop(c);
        set_reg(c, 2, R(2) - R(19));
        set_reg(c, 2, R(2) < R(17));
        {
            bool small = R(2) != 0;
            R(2) = UINT32_MAX;
            if (guest_branch(c, small))
                goto L_CB68;
        }
        set_reg(c, 5, 0x0fff0000);
        set_reg(c, 5, 0x0fffffff);
        set_reg(c, 4, R(18) + 1);
        set_reg(c, 3, R(4) << 3);
        load_word(c, 2, R(6));
        set_reg(c, 3, R(3) + R(7));
        set_reg(c, 2, R(2) & R(5));
        set_reg(c, 2, R(2) + R(17));
        set_reg(c, 2, R(2) | R(8));
        store_word(c, R(3), R(2));
        load_word(c, 2, R(6) + 4);
        guest_nop(c);
        set_reg(c, 2, R(2) - R(17));
        store_word(c, R(3) + 4, R(2));
        load_word(c, 2, R(6));
        store_word_at(c, MALLOC_LAST, R(4));
        store_word(c, R(6) + 4, R(17));
        set_reg(c, 2, R(2) & R(5));
        MEM_W32(R(6), R(2));
        guest_call(c, SPU_GC, 0x8007caa0);
        load_word_hi(c, 2, MALLOC_TABLE);
        guest_nop(c);
        set_reg(c, 2, R(16) + R(2));
        load_word(c, 2, R(2));
        guest_branch(c, true);
        goto L_CB68;
    }
    load_word(c, 8, R(6) + 4);
    guest_nop(c);
    set_reg(c, 2, R(17) < R(8));
    {
        bool exact = R(2) == 0;
        R(16) = R(18) << 3;
        if (guest_branch(c, exact))
            goto L_CB28;
    }
    load_word_hi(c, 6, MALLOC_LAST);
    load_word_hi(c, 2, MALLOC_MAX);
    guest_nop(c);
    set_reg(c, 2, (s32)R(6) < (s32)R(2));
    {
        bool full = R(2) == 0;
        R(3) = R(17) + R(3);
        if (guest_branch(c, full))
            goto L_CB28;
    }
    /* Split a free block: the remainder takes the terminator's slot, which moves up. */
    set_reg(c, 2, R(6) << 3);
    set_reg(c, 2, R(2) + R(7));
    set_reg(c, 4, 0x80000000);
    set_reg(c, 3, R(3) | R(4));
    load_word(c, 5, R(2));
    load_word(c, 4, R(2) + 4);
    store_word(c, R(2), R(3));
    set_reg(c, 3, R(8) - R(17));
    store_word(c, R(2) + 4, R(3));
    set_reg(c, 3, R(6) + 1);
    store_word_at(c, MALLOC_LAST, R(3));
    store_word(c, R(2) + 8, R(5));
    store_word(c, R(2) + 0xc, R(4));
L_CB28:
    set_reg(c, 4, 0x0fff0000);
    load_word_hi(c, 3, MALLOC_TABLE);
    guest_nop(c);
    set_reg(c, 3, R(16) + R(3));
    load_word(c, 2, R(3));
    set_reg(c, 4, 0x0fffffff);
    store_word(c, R(3) + 4, R(17));
    set_reg(c, 2, R(2) & R(4));
    MEM_W32(R(3), R(2));
    guest_call(c, SPU_GC, 0x8007cb54);
    load_word_hi(c, 2, MALLOC_TABLE);
    guest_nop(c);
    set_reg(c, 16, R(16) + R(2));
    load_word(c, 2, R(16));
L_CB68:
    guest_leave(c, 0x28, 0x20, 16, 19, 0x10);
    return true;
}

/* --- libsnd -------------------------------------------------------------------------------- */

/* SsSetMute(mode): SpuSetMute for 0 and 1; other values do nothing. */
bool nc_psx2_snd_set_mute(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 0x18);
    set_reg(c, 4, R(4) & 0xff);
    bool off = R(4) == 0;
    MEM_W32(R(29) + 0x10, R(31));
    bool call = true;
    if (guest_branch(c, off)) {
        set_reg(c, 4, 0);
    } else {
        set_reg(c, 2, 1);
        bool other = R(4) != R(2);
        R(4) = 1;
        if (guest_branch(c, other))
            call = false;
        else
            guest_branch(c, true);
    }
    if (call)
        guest_call(c, SPU_SET_MUTE, 0x8007ba14);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* The two libsnd wrappers splat merged at 0x8006cbc8: SsSetMute(0) and SsSetMute(1). */
bool nc_psx2_snd_mute_wrapper(CPUState *c, u32 entry, u32 mute) {
    return spu_call_with_argument(c, entry, SND_SET_MUTE, mute);
}
