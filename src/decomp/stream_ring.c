/* The Psy-Q libcd streaming ring in STREAM1-3.EXE, written out instruction by instruction:
 * every load, store and poll happens where the original's does, so the CD interrupt that
 * fills the ring can arrive between any two of them exactly as it would on the disc code. */

#include "decomp/stream_ring.h"
#include "decomp/guest_ops.h"

/* STREAM2.EXE and STREAM3.EXE link the same objects 0x28 bytes lower than STREAM1.EXE (its
 * main module is longer), code and data alike. */
#define STREAM_RING_LAYOUT(d)                                                                      \
    {                                                                                              \
        .set_ring = 0x8002312c - (d),                                                              \
        .clear_ring = 0x800261f4 - (d),                                                            \
        .read2 = 0x80026140 - (d),                                                                 \
        .ready_handler = 0x800261d4 - (d),                                                         \
        .data_handler = 0x80026254 - (d),                                                          \
        .get_backloc = 0x800262e4 - (d),                                                           \
        .set_stream = 0x80026344 - (d),                                                            \
        .free_ring = 0x800263cc - (d),                                                             \
        .init_ring = 0x80026488 - (d),                                                             \
        .get_next = 0x800264c8 - (d),                                                              \
        .set_mask = 0x8002658c - (d),                                                              \
        .interrupt = 0x800265ac - (d),                                                             \
        .ready = 0x800233d0 - (d),                                                                 \
        .ready_callback = 0x80023408 - (d),                                                        \
        .control = 0x80023420 - (d),                                                               \
        .data_callback = 0x80023810 - (d),                                                         \
        .int_to_pos = 0x80023854 - (d),                                                            \
        .pos_to_int = 0x80023958 - (d),                                                            \
        .mem2mem = 0x80026f1c - (d),                                                               \
        .dma_execute = 0x80026f50 - (d),                                                           \
        .ring_base = 0x8003ea64 - (d),                                                             \
        .ring_size = 0x8003ea6c - (d),                                                             \
        .read_index = 0x8003ea4c - (d),                                                            \
        .ready_index = 0x8003ea48 - (d),                                                           \
        .write_index = 0x8003ea44 - (d),                                                           \
        .end_flag = 0x8003d20c - (d),                                                              \
        .rgb24 = 0x8003d1b4 - (d),                                                                 \
        .emulate = 0x8003ea54 - (d),                                                               \
        .emulated = 0x8003d214 - (d),                                                              \
        .status = 0x8003aae4 - (d),                                                                \
        .busy_flag = 0x8003d1c8 - (d),                                                             \
        .frame_sector = 0x8003d1b0 - (d),                                                          \
        .frame_no = 0x8003d1ac - (d),                                                              \
        .func1 = 0x8003d1c0 - (d),                                                                 \
        .func2 = 0x8003d1c4 - (d),                                                                 \
        .mask_mode = 0x8003ea5c - (d),                                                             \
        .start_frame = 0x8003d1e4 - (d),                                                           \
        .end_frame = 0x8003ea58 - (d),                                                             \
        .read2_mode = 0x8003d1b8 - (d),                                                            \
        .last_pos = 0x8003d15c - (d),                                                              \
        .last_frame = 0x8003d160 - (d),                                                            \
        .sector = 0x8003d164 - (d),                                                                \
        .channel = 0x8003d208 - (d),                                                               \
        .next_channel = 0x8003d1e0 - (d),                                                          \
        .dest = 0x8003ea60 - (d),                                                                  \
        .cd_index = 0x8003aa9c - (d),                                                              \
        .cd_request = 0x8003aaa8 - (d),                                                            \
        .cd_data = 0x8003aaa4 - (d),                                                               \
        .com_delay = 0x8003aaac - (d),                                                             \
        .cd_delay = 0x8003aab0 - (d),                                                              \
        .busy_register = 0x8003aabc - (d),                                                         \
        .dma_control = 0x8003aacc - (d),                                                           \
    }

const StreamRingLayout nc_stream1_ring = STREAM_RING_LAYOUT(0);
const StreamRingLayout nc_stream23_ring = STREAM_RING_LAYOUT(0x28);

/* slot = ring_base + (index << 5), computed into `reg` from the index already in `reg`. */
static void ring_slot(CPUState *c, unsigned reg, unsigned base_reg, const StreamRingLayout *l) {
    load_word_hi(c, base_reg, l->ring_base);
    set_reg(c, reg, R(reg) << 5);
    set_reg(c, reg, R(reg) + R(base_reg));
}

bool nc_stream_set_mask(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 2)
        return false;
    R(1) = guest_hi(l->mask_mode);
    MEM_W32(l->mask_mode, R(4));
    c->budget -= 2;
    store_word_at(c, l->start_frame, R(5));
    store_word_at(c, l->end_frame, R(6));
    guest_return(c);
    return true;
}

bool nc_stream_init_ring_status(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 1)
        return false;
    R(29) -= 8;
    c->budget--;
    bool none = R(5) == 0;
    R(6) = 0;
    if (!guest_branch(c, none)) {
        do {
            set_reg(c, 2, R(6) + R(4));
            set_reg(c, 6, R(6) + 1);
            ring_slot(c, 2, 3, l);
            store_word(c, R(2), 0);
            set_reg(c, 2, R(6) < R(5));
        } while (guest_branch(c, R(2) != 0));
    }
    set_reg(c, 29, R(29) + 8);
    guest_return(c);
    return true;
}

bool nc_stream_set_ring(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 2)
        return false;
    R(29) -= 0x18;
    MEM_W32(R(29) + 0x10, R(31));
    c->budget -= 2;
    store_word_at(c, l->ring_base, R(4));
    store_word_at(c, l->ring_size, R(5));
    guest_call(c, l->clear_ring, l->set_ring + 0x20);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

bool nc_stream_clear_ring(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 5)
        return false;
    R(29) -= 0x18;
    R(5) = guest_hi(l->ring_size);
    R(5) = MEM_R32(l->ring_size);
    c->budget -= 5;
    store_word(c, R(29) + 0x10, R(31));
    store_word_at(c, l->read_index, 0);
    store_word_at(c, l->ready_index, 0);
    store_word_at(c, l->write_index, 0);
    store_word_at(c, l->end_flag, 0);
    R(4) = 0;
    guest_call(c, l->init_ring, l->clear_ring + 0x38);
    store_word_at(c, l->busy_flag, 0);
    store_half_at(c, l->frame_sector, 0);
    store_word_at(c, l->frame_no, 0);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

bool nc_stream_read2(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 7)
        return false;
    R(29) -= 0x20;
    MEM_W32(R(29) + 0x18, R(16));
    R(16) = R(4);
    R(4) = 14; /* CdlSetmode */
    R(5) = R(29) + 0x10;
    R(6) = 0;
    MEM_W32(R(29) + 0x1c, R(31));
    c->budget -= 7;
    MEM_W8(R(29) + 0x10, (u8)R(16));
    guest_call(c, l->control, l->read2 + 0x24);
    set_reg(c, 2, R(16) & 0x100);
    bool plain = R(2) == 0;
    R(2) = R(16) & 0x20;
    if (!guest_branch(c, plain)) {
        bool whole = R(2) == 0;
        R(2) = 1;
        if (!guest_branch(c, whole)) {
            store_word_at(c, l->read2_mode, 0);
            guest_branch(c, true);
        } else {
            store_word_at(c, l->read2_mode, R(2));
        }
        set_address(c, 4, l->data_handler);
        guest_call(c, l->data_callback, l->read2 + 0x60);
        set_address(c, 4, l->ready_handler);
        guest_call(c, l->ready_callback, l->read2 + 0x70);
    }
    set_reg(c, 4, 0x1b); /* CdlReadS */
    set_reg(c, 5, 0);
    R(6) = 0;
    guest_call(c, l->control, l->read2 + 0x80);
    guest_leave(c, 0x20, 0x1c, 16, 16, 0x18);
    return true;
}

bool nc_stream_get_backloc(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 9)
        return false;
    R(2) = guest_hi(l->read2_mode);
    R(2) = MEM_R32(l->read2_mode);
    R(29) -= 0x18;
    MEM_W32(R(29) + 0x10, R(16));
    R(16) = R(4);
    bool busy = R(2) != 0;
    MEM_W32(R(29) + 0x14, R(31));
    c->budget -= 9;
    if (!busy) {
        set_address(c, 4, l->last_pos);
        guest_call(c, l->pos_to_int, l->get_backloc + 0x2c);
        set_reg(c, 4, R(2) + 1);
        R(5) = R(16);
        guest_call(c, l->int_to_pos, l->get_backloc + 0x38);
        load_word_hi(c, 2, l->last_frame);
        guest_branch(c, true);
    } else {
        set_reg(c, 2, UINT32_MAX);
    }
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}

bool nc_stream_set_stream(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 10)
        return false;
    R(29) -= 0x20;
    MEM_W32(R(29) + 0x10, R(16));
    R(16) = R(4);
    MEM_W32(R(29) + 0x14, R(17));
    R(17) = R(7);
    MEM_W32(R(29) + 0x18, R(18));
    R(18) = MEM_R32(R(29) + 0x30);
    MEM_W32(R(29) + 0x1c, R(31));
    c->budget -= 10;
    R(4) = 1;
    guest_call(c, l->set_mask, l->set_stream + 0x28);
    set_reg(c, 16, R(16) & 1);
    store_word_at(c, l->emulate, 0);
    store_word_at(c, l->func1, R(17));
    store_word_at(c, l->rgb24, R(16));
    store_word_at(c, l->channel, 0);
    store_word_at(c, l->next_channel, 0);
    store_half_at(c, l->frame_sector, 0);
    store_word_at(c, l->frame_no, 0);
    store_word_at(c, l->func2, R(18));
    guest_leave(c, 0x20, 0x1c, 16, 18, 0x10);
    return true;
}

bool nc_stream_free_ring(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 2)
        return false;
    R(5) = 0x82080000;
    R(5) |= 0x2083;
    c->budget -= 2;
    load_word_hi(c, 2, l->ring_size);
    load_word_hi(c, 6, l->ring_base);
    set_reg(c, 2, R(2) << 5);
    set_reg(c, 2, R(2) + R(6));
    set_reg(c, 4, R(4) - R(2));
    set_reg(c, 3, (u32)((s32)R(4) >> 2));
    nc_mult(c, R(3), R(5));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 4, (u32)((s32)R(4) >> 31));
    set_reg(c, 2, c->hi);
    set_reg(c, 2, R(2) + R(3));
    set_reg(c, 2, (u32)((s32)R(2) >> 8));
    set_reg(c, 5, R(2) - R(4)); /* slot of the sector data (2016 bytes each) */
    set_reg(c, 2, R(5) << 5);
    set_reg(c, 2, R(2) + R(6));
    set_reg(c, 4, 4);
    load_signed_half(c, 3, R(2));
    load_half(c, 2, R(2) + 6);
    bool handed_out = R(3) == R(4);
    R(29) -= 8;
    if (!guest_branch(c, handed_out)) {
        R(2) = 1;
        guest_branch(c, true);
    } else {
        set_reg(c, 2, R(2) << 16);
        set_reg(c, 2, (u32)((s32)R(2) >> 16));
        bool empty = (s32)R(2) <= 0;
        R(4) = 0;
        if (!guest_branch(c, empty)) {
            set_reg(c, 6, R(2));
            set_reg(c, 2, R(4) + R(5));
            bool again;
            do {
                set_reg(c, 4, R(4) + 1);
                ring_slot(c, 2, 3, l);
                store_half(c, R(2), 0);
                set_reg(c, 2, (s32)R(4) < (s32)R(6));
                again = R(2) != 0;
                R(2) = R(4) + R(5);
            } while (guest_branch(c, again));
        }
        set_reg(c, 2, R(4) + R(5));
        store_word_at(c, l->read_index, R(2));
        set_reg(c, 2, 0);
    }
    set_reg(c, 29, R(29) + 8);
    guest_return(c);
    return true;
}

bool nc_stream_get_next(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 1)
        return false;
    R(7) = R(4);
    c->budget--;
    load_word_hi(c, 2, l->read_index);
    load_word_hi(c, 3, l->ring_base);
    set_reg(c, 2, R(2) << 5);
    set_reg(c, 6, R(2) + R(3));
    load_half(c, 2, R(6));
    set_reg(c, 3, 1);
    set_reg(c, 2, R(2) & 0xffff);
    bool not_complete = R(2) != R(3);
    R(8) = R(5);
    if (!guest_branch(c, not_complete)) {
        /* A completed frame at the end of the ring: wrap the read index. */
        load_word_hi(c, 2, l->end_frame);
        store_word_at(c, l->read_index, 0);
        if (!guest_branch(c, R(2) == 0))
            store_half(c, R(6), 0);
        load_word_hi(c, 2, l->read_index);
        load_word_hi(c, 3, l->ring_base);
        set_reg(c, 2, R(2) << 5);
        set_reg(c, 6, R(2) + R(3));
    }
    load_half(c, 2, R(6));
    set_reg(c, 3, 2);
    set_reg(c, 2, R(2) & 0xffff);
    bool not_ready = R(2) != R(3);
    R(2) = 1;
    if (!guest_branch(c, not_ready)) {
        set_reg(c, 2, 4);
        store_half(c, R(6), R(2));
        set_reg(c, 2, 0);
        load_word_hi(c, 4, l->ring_size);
        load_word_hi(c, 3, l->ring_base);
        load_word_hi(c, 5, l->read_index);
        set_reg(c, 4, R(4) << 5);
        set_reg(c, 4, R(4) + R(3));
        set_reg(c, 3, R(5) << 6);
        set_reg(c, 3, R(3) - R(5));
        set_reg(c, 3, R(3) << 5);
        set_reg(c, 4, R(4) + R(3));
        store_word(c, R(7), R(4)); /* sector data */
        store_word(c, R(8), R(6)); /* sector header */
    }
    guest_return(c);
    return true;
}

/* ++emulated_sector, as a lui/lw/nop/addiu/lui/sw sequence. */
static void count_emulated_sector(CPUState *c, const StreamRingLayout *l) {
    load_word_hi(c, 2, l->emulated);
    guest_nop(c);
    set_reg(c, 2, R(2) + 1);
    store_word_at(c, l->emulated, R(2));
}

/* Record `code` as the interrupt status (counting an emulated sector first) and leave. */
static void finish_with_status(CPUState *c, const StreamRingLayout *l, u32 code) {
    load_word_hi(c, 2, l->emulate);
    guest_nop(c);
    bool real = R(2) == 0;
    R(2) = code;
    if (!guest_branch(c, real)) {
        count_emulated_sector(c, l);
        set_reg(c, 2, code);
    }
    store_word_at(c, l->status, R(2));
    guest_branch(c, true); /* j to the epilogue */
}

/* Drop the frame being assembled: clear the slots it used and rewind the write index. */
static void restart_frame(CPUState *c, const StreamRingLayout *l, u32 resume) {
    load_word_hi(c, 4, l->ready_index);
    load_word_hi(c, 5, l->write_index);
    store_word_at(c, l->frame_no, 0);
    store_half_at(c, l->frame_sector, 0);
    R(5) -= R(4);
    guest_call(c, l->init_ring, resume);
    load_word_hi(c, 2, l->ready_index);
    load_word_hi(c, 3, l->sector);
    store_word_at(c, l->write_index, R(2));
    store_half(c, R(3), 0);
}

/* func2 (end of stream) through jalr, if installed, after re-arming the frame mask. */
static void notify_end(CPUState *c, const StreamRingLayout *l, u32 resume) {
    load_word_hi(c, 3, l->func2);
    set_reg(c, 2, 1);
    store_word_at(c, l->mask_mode, R(2));
    if (!guest_branch(c, R(3) == 0))
        guest_call(c, R(3), resume);
}

/* The sector payload transfer: mem2mem from the emulation buffer, or CD DMA. */
static void copy_emulated(CPUState *c, const StreamRingLayout *l, u32 pointer, u32 offset,
                          u32 resume) {
    load_word_hi(c, 5, l->emulated);
    load_word_hi(c, 4, pointer);
    set_reg(c, 5, R(5) << 11);
    if (offset) {
        set_reg(c, 5, R(5) + R(2));
        R(5) += offset;
    } else {
        R(5) += R(2);
    }
    guest_call(c, l->mem2mem, resume);
}

static void dma_sector(CPUState *c, u32 source, u32 words, u32 chopping, u32 resume,
                       const StreamRingLayout *l) {
    set_reg(c, 4, 3);
    set_reg(c, 6, 0);
    load_word_hi(c, 5, source);
    set_reg(c, 7, words);
    store_word(c, R(29) + 0x10, R(8));
    store_word(c, R(29) + 0x14, chopping);
    MEM_W32(R(29) + 0x18, 0);
    guest_call(c, l->dma_execute, resume);
}

/* Pull the next sector into the ring: validate its header, then transfer the payload.
 * Returns through the shared epilogue at every exit. */
static void read_ring_sector(CPUState *c, const StreamRingLayout *l) {
    const u32 base = l->interrupt;
    store_word_at(c, l->status, R(2));
    set_reg(c, 2, guest_hi(l->frame_sector));
    load_half(c, 2, l->frame_sector);
    load_word_hi(c, 3, l->ring_size);
    load_word_hi(c, 4, l->write_index);
    set_reg(c, 2, R(2) + 1);
    store_half_at(c, l->frame_sector, R(2));
    load_word_hi(c, 2, l->ring_base);
    set_reg(c, 3, R(3) << 5);
    set_reg(c, 3, R(3) + R(2));
    set_reg(c, 2, R(4) << 6);
    set_reg(c, 2, R(2) - R(4));
    set_reg(c, 2, R(2) << 5);
    load_word_hi(c, 4, l->rgb24);
    set_reg(c, 3, R(3) + R(2));
    store_word_at(c, l->dest, R(3)); /* ring payload for this slot (2016 bytes each) */
    bool direct = R(4) == 0;
    R(8) = 0x11000000;
    if (!guest_branch(c, direct)) {
        set_reg(c, 3, 0x20000);
        load_word_hi(c, 2, l->com_delay);
        set_reg(c, 3, R(3) | 0x943);
        store_word(c, R(2), R(3));
        load_word_hi(c, 3, l->cd_delay);
        set_reg(c, 2, 0x1323);
        store_word(c, R(3), R(2));
        guest_branch(c, true);
    } else {
        set_reg(c, 3, 0x21020000);
        set_reg(c, 3, R(3) | 0x843);
        set_reg(c, 8, 0x11400000);
        load_word_hi(c, 2, l->com_delay);
        set_reg(c, 8, R(8) | 0x100);
        store_word(c, R(2), R(3));
    }
    load_word_hi(c, 2, l->sector);
    guest_nop(c);
    load_half(c, 3, R(2) + 6);
    load_half(c, 2, R(2) + 4);
    set_reg(c, 3, R(3) - 1);
    bool more = R(3) != R(2);
    R(3) = 1;
    if (!guest_branch(c, more)) {
        /* Last sector of the frame. */
        load_word_hi(c, 2, l->emulate);
        store_word_at(c, l->end_flag, R(3));
        bool real = R(2) == 0;
        R(6) = 0x1f8;
        if (!guest_branch(c, real)) {
            set_reg(c, 7, 1);
            copy_emulated(c, l, l->dest, 0x20, base + 0x818);
            count_emulated_sector(c, l);
            guest_branch(c, true);
        } else {
            dma_sector(c, l->dest, 0x1f8, R(3), base + 0x85c, l);
        }
        load_word_hi(c, 2, l->next_channel);
        store_half_at(c, l->frame_sector, 0);
        store_word_at(c, l->frame_no, 0);
        store_word_at(c, l->channel, R(2));
        guest_branch(c, true);
    } else {
        load_word_hi(c, 2, l->emulate);
        guest_nop(c);
        bool real = R(2) == 0;
        R(6) = 0x1f8;
        if (!guest_branch(c, real)) {
            set_reg(c, 7, 0);
            copy_emulated(c, l, l->dest, 0x20, base + 0x8bc);
            count_emulated_sector(c, l);
            guest_branch(c, true);
        } else {
            dma_sector(c, l->dest, 0x1f8, 0, base + 0x900, l);
        }
    }
    load_word_hi(c, 3, l->cd_delay);
    set_reg(c, 2, 0x1325);
    store_word(c, R(3), R(2));
    load_word_hi(c, 3, l->sector);
    set_reg(c, 2, 3);
    store_half(c, R(3), R(2));
    load_word_hi(c, 2, l->write_index);
    load_word_hi(c, 3, l->emulate);
    set_reg(c, 2, R(2) + 1);
    store_word_at(c, l->write_index, R(2));
    if (guest_branch(c, R(3) == 0))
        return;
    load_word_hi(c, 2, l->end_flag);
    guest_nop(c);
    if (guest_branch(c, R(2) == 0))
        return;
    R(31) = base + 0x960;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, l->data_handler);
}

/* The first sector of a frame (sector number 0 in its header). */
static void begin_frame(CPUState *c, const StreamRingLayout *l) {
    const u32 base = l->interrupt;
    load_half(c, 2, R(3) + 8);
    load_word_hi(c, 3, l->end_frame);
    store_half_at(c, l->frame_sector, 0);
    set_reg(c, 2, R(2) & 0xffff);
    store_word_at(c, l->frame_no, R(2));
    bool no_end = R(3) == 0;
    R(2) = R(2) < R(3);
    bool before_end = guest_branch(c, no_end);
    if (!before_end)
        before_end = guest_branch(c, R(2) != 0);
    if (!before_end) {
        /* Past the end frame. */
        restart_frame(c, l, base + 0x524);
        notify_end(c, l, base + 0x564);
        finish_with_status(c, l, 7);
        return;
    }
    load_word_hi(c, 2, l->ring_size);
    load_word_hi(c, 3, l->write_index);
    load_word_hi(c, 4, l->sector);
    set_reg(c, 2, R(2) - R(3));
    load_half(c, 3, R(4) + 6);
    set_reg(c, 2, R(2) - 1);
    set_reg(c, 2, R(2) < R(3));
    if (!guest_branch(c, R(2) == 0)) {
        /* The frame does not fit before the end of the ring. */
        load_word_hi(c, 2, l->end_frame);
        guest_nop(c);
        bool has_end = R(2) != 0;
        R(2) = 1;
        if (!guest_branch(c, has_end)) {
            store_half(c, R(4), R(2));
            notify_end(c, l, base + 0x610);
            finish_with_status(c, l, 8);
            return;
        }
        load_word_hi(c, 2, l->ring_base);
        guest_nop(c);
        load_signed_half(c, 2, R(2));
        guest_nop(c);
        bool head_free = R(2) == 0;
        R(2) = 1;
        if (!guest_branch(c, head_free)) {
            store_half(c, R(4), 0);
            finish_with_status(c, l, 9);
            return;
        }
        /* Wrap: move the header to slot 0. */
        store_half(c, R(4), R(2));
        load_word_hi(c, 5, l->ring_base);
        load_word_hi(c, 4, l->sector);
        set_reg(c, 3, 0);
        store_word_at(c, l->write_index, 0);
        bool again;
        do {
            load_word(c, 2, R(4));
            set_reg(c, 4, R(4) + 4);
            set_reg(c, 3, R(3) + 1);
            store_word(c, R(5), R(2));
            set_reg(c, 2, R(3) < 8);
            again = R(2) != 0;
            R(5) += 4;
        } while (guest_branch(c, again));
        load_word_hi(c, 2, l->ring_base);
        store_word_at(c, l->sector, R(2));
    }
    load_word_hi(c, 2, l->write_index);
    store_word_at(c, l->ready_index, R(2));
    set_reg(c, 2, 10);
    read_ring_sector(c, l);
}

static void receive_sector(CPUState *c, const StreamRingLayout *l) {
    const u32 base = l->interrupt;
    R(31) = base + 0x94;
    R(5) = R(29) + 0x30;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, l->ready); /* CdReady(1, result) */
    set_reg(c, 3, 5);
    if (guest_branch(c, R(2) == R(3)))
        return; /* CdlDiskError */
    load_byte(c, 2, R(29) + 0x30);
    load_byte(c, 3, R(29) + 0x31);
    store_half(c, R(29) + 0x22, R(2));
    store_half(c, R(29) + 0x24, R(3));
    load_half(c, 2, R(29) + 0x22);
    guest_nop(c);
    set_reg(c, 2, R(2) & 4);
    bool ok = R(2) == 0;
    R(2) = 3;
    if (!guest_branch(c, ok)) {
        store_word_at(c, l->status, R(2));
        guest_branch(c, true);
        return;
    }
    load_word_hi(c, 2, l->write_index);
    ring_slot(c, 2, 3, l);
    store_word_at(c, l->sector, R(2));
    load_half(c, 2, R(2));
    guest_nop(c);
    if (!guest_branch(c, R(2) == 0)) {
        finish_with_status(c, l, 4); /* ring full */
        return;
    }
    load_word_hi(c, 2, l->cd_index);
    guest_nop(c);
    store_byte(c, R(2), 0);
    load_word_hi(c, 2, l->cd_request);
    guest_nop(c);
    store_byte(c, R(2), 0);
    load_word_hi(c, 2, l->cd_index);
    set_reg(c, 4, 0x20000);
    store_byte(c, R(2), 0);
    load_word_hi(c, 3, l->cd_request);
    set_reg(c, 2, 0x80);
    store_byte(c, R(3), R(2)); /* want data */
    load_word_hi(c, 2, l->com_delay);
    set_reg(c, 4, R(4) | 0x943);
    store_word(c, R(2), R(4));
    load_word_hi(c, 3, l->cd_delay);
    set_reg(c, 2, 0x1323);
    store_word(c, R(3), R(2));
    load_word_hi(c, 2, l->read2_mode);
    guest_nop(c);
    if (!guest_branch(c, R(2) != 0)) {
        /* Sector header (4 bytes) and subheader (8 bytes, discarded). */
        set_reg(c, 3, R(29) + 0x28);
        set_reg(c, 4, R(29) + 0x2c);
        do {
            load_word_hi(c, 2, l->cd_data);
            guest_nop(c);
            load_byte(c, 2, R(2));
            guest_nop(c);
            store_byte(c, R(3), R(2));
            set_reg(c, 3, R(3) + 1);
            set_reg(c, 2, R(3) < R(4));
        } while (guest_branch(c, R(2) != 0));
        set_reg(c, 3, 0);
        load_word_hi(c, 4, l->cd_data);
        do {
            guest_nop(c);
            load_byte(c, 2, R(4));
            set_reg(c, 3, R(3) + 1);
            set_reg(c, 2, R(3) < 8);
        } while (guest_branch(c, R(2) != 0));
    }
    load_word_hi(c, 2, l->emulate);
    guest_nop(c);
    bool real = R(2) == 0;
    R(8) = 0x11000000;
    if (!guest_branch(c, real)) {
        set_reg(c, 6, 8);
        set_reg(c, 7, 0);
        copy_emulated(c, l, l->sector, 0, base + 0x244);
        guest_branch(c, true);
    } else {
        dma_sector(c, l->sector, 8, 0, base + 0x270, l); /* the 32-byte stream header */
    }
    load_word_hi(c, 4, l->dma_control);
    guest_nop(c);
    load_word(c, 2, R(4));
    set_reg(c, 3, 0x01000000);
    set_reg(c, 2, R(2) & R(3));
    bool idle = R(2) == 0;
    R(3) = R(4);
    if (!guest_branch(c, idle)) {
        set_reg(c, 4, 0x01000000);
        do {
            load_word(c, 2, R(3));
            guest_nop(c);
            set_reg(c, 2, R(2) & R(4));
        } while (guest_branch(c, R(2) != 0));
    }
    load_word_hi(c, 2, l->sector);
    set_reg(c, 3, 0x20000);
    R(4) = nc_lwl(c, R(29) + 0x2b, R(4));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(4) = nc_lwr(c, R(29) + 0x28, R(4));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    nc_swl(c, R(2) + 0x1f, R(4));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(2) + 0x1c, R(4)); /* CD position into the header */
    NC_POLL(c, NC_INSN_CYCLES);
    load_word_hi(c, 2, l->com_delay);
    set_reg(c, 3, R(3) | 0x843);
    store_word(c, R(2), R(3));
    load_word_hi(c, 3, l->cd_delay);
    set_reg(c, 2, 0x1325);
    store_word(c, R(3), R(2));
    load_word_hi(c, 3, l->mask_mode);
    set_reg(c, 2, 1);
    if (!guest_branch(c, R(3) != R(2))) {
        load_word_hi(c, 4, l->start_frame);
        guest_nop(c);
        if (!guest_branch(c, R(4) == 0)) {
            load_word_hi(c, 3, l->sector);
            guest_nop(c);
            load_half(c, 2, R(3) + 8);
            guest_nop(c);
            if (!guest_branch(c, R(4) == R(2))) {
                /* Before the start frame: drop the sector. */
                store_half(c, R(3), 0);
                load_word_hi(c, 2, l->emulate);
                guest_nop(c);
                if (guest_branch(c, R(2) == 0))
                    return;
                count_emulated_sector(c, l);
                guest_branch(c, true);
                return;
            }
            store_word_at(c, l->mask_mode, 0);
        }
    }
    load_word_hi(c, 4, l->sector);
    guest_nop(c);
    load_half(c, 2, R(4));
    set_reg(c, 3, 0x160);
    set_reg(c, 2, R(2) & 0xffff);
    bool valid = false;
    if (!guest_branch(c, R(2) != R(3))) {
        load_half(c, 2, R(4) + 2);
        load_word_hi(c, 3, l->channel);
        set_reg(c, 2, R(2) >> 10);
        set_reg(c, 2, R(2) & 0x1f);
        valid = guest_branch(c, R(2) == R(3));
    }
    if (!valid) {
        /* Not a stream sector of this channel. */
        load_word_hi(c, 2, l->emulate);
        guest_nop(c);
        if (!guest_branch(c, R(2) == 0)) {
            store_word_at(c, l->emulated, 0);
            guest_branch(c, true);
        } else {
            load_half(c, 2, R(4));
        }
        load_word_hi(c, 3, l->sector);
        set_reg(c, 2, 5);
        store_word_at(c, l->status, R(2));
        store_half(c, R(3), 0);
        guest_branch(c, true);
        return;
    }
    set_reg(c, 3, guest_hi(l->frame_sector));
    load_signed_half(c, 3, l->frame_sector);
    load_half(c, 2, R(4) + 4);
    guest_nop(c);
    bool in_sequence = false;
    if (!guest_branch(c, R(3) != R(2))) {
        load_word_hi(c, 3, l->frame_no);
        guest_nop(c);
        in_sequence = guest_branch(c, R(3) == 0);
        if (!in_sequence) {
            load_half(c, 2, R(4) + 8);
            guest_nop(c);
            in_sequence = guest_branch(c, R(3) == R(2));
        }
    }
    if (!in_sequence) {
        /* A sector went missing: restart the frame. */
        restart_frame(c, l, base + 0x454);
        finish_with_status(c, l, 6);
        return;
    }
    load_word_hi(c, 3, l->sector);
    guest_nop(c);
    load_half(c, 2, R(3) + 4);
    guest_nop(c);
    bool first = R(2) == 0;
    R(2) = 10;
    if (guest_branch(c, !first)) {
        read_ring_sector(c, l);
        return;
    }
    begin_frame(c, l);
}

bool nc_stream_cd_interrupt(CPUState *c, const StreamRingLayout *l) {
    if (c->budget <= 8)
        return false;
    R(29) -= 0x40;
    R(2) = guest_hi(l->end_flag);
    R(2) = MEM_R32(l->end_flag);
    R(4) = 1;
    bool ended = R(2) == R(4);
    MEM_W32(R(29) + 0x38, R(31));
    c->budget -= 8;
    if (!ended) {
        bool busy = false;
        load_word_hi(c, 2, l->rgb24);
        guest_nop(c);
        if (!guest_branch(c, R(2) == 0)) {
            /* 24-bit mode: the previous transfer is still running. */
            load_word_hi(c, 2, l->busy_register);
            guest_nop(c);
            load_word(c, 2, R(2));
            set_reg(c, 3, 0x01000000);
            set_reg(c, 2, R(2) & R(3));
            busy = !guest_branch(c, R(2) == 0);
        }
        if (busy) {
            load_word_hi(c, 2, l->emulate);
            store_word_at(c, l->busy_flag, R(4));
            if (!guest_branch(c, R(2) == 0))
                count_emulated_sector(c, l);
            store_word_at(c, l->status, R(4));
            guest_branch(c, true);
        } else {
            receive_sector(c, l);
        }
    }
    load_word(c, 31, R(29) + 0x38);
    set_reg(c, 29, R(29) + 0x40);
    guest_return(c);
    return true;
}
