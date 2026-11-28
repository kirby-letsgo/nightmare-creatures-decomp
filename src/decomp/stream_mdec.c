/* The FMV players' MDEC library and DMA helpers, written out instruction by instruction: every
 * register, store and cycle matches the original code, which is the same in STREAM1.EXE,
 * STREAM2.EXE and STREAM3.EXE apart from its addresses. */
#include "decomp/stream_mdec.h"
#include "decomp/guest_ops.h"

/* Offsets into the table of hardware register pointers. */
enum {
    DMA0_MADR = 0x00,
    DMA0_BCR = 0x04,
    DMA0_CHCR = 0x08,
    DMA1_MADR = 0x0c,
    DMA1_BCR = 0x10,
    DMA1_CHCR = 0x14,
    MDEC0 = 0x30,
    MDEC1 = 0x34,
    DPCR = 0x38,
};

/* lui reg, %hi(table + offset); lw reg, %lo(table + offset)(reg): one register pointer. */
static inline void stream_load_register(CPUState *c, unsigned reg, const StreamMdecLayout *L,
                                        u32 offset) {
    load_word_hi(c, reg, L->registers + offset);
}

/* One of the environment copy loops: lw v0,0(src); src += 4; count--; sw v0,0(dst);
 * bne count,stop with dst += 4 in the delay slot. */
static void stream_copy_env_words(CPUState *c, unsigned src, unsigned dst, unsigned stop) {
    bool more;
    do {
        load_word(c, 2, R(src));
        set_reg(c, src, R(src) + 4);
        set_reg(c, 3, R(3) - 1);
        store_word(c, R(dst), R(2));
        more = R(3) != R(stop);
        R(dst) += 4;
        guest_branch(c, more);
    } while (more);
}

/* DecDCTReset(mode): ResetCallback() for mode 0, then MDEC_reset(mode). */
static bool stream_dct_reset(CPUState *c, const StreamMdecLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 0x18);
    store_word(c, R(29) + 0x10, R(16));
    set_reg(c, 16, R(4));
    const bool keep = R(16) != 0;
    MEM_W32(R(29) + 0x14, R(31));
    if (!guest_branch(c, keep))
        guest_call(c, L->reset_callback, L->dct_reset + 0x1c);
    R(4) = R(16);
    guest_call(c, L->mdec_reset, L->dct_reset + 0x24);
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}

/* DecDCTGetEnv(env): copies both quantization tables and the scale table into env. */
static bool stream_dct_get_env(CPUState *c, const StreamMdecLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 6, R(4));
    set_address(c, 5, L->iq_packet + 4);
    set_reg(c, 3, 0xf);
    set_reg(c, 7, UINT32_MAX);
    stream_copy_env_words(c, 5, 6, 7);
    set_reg(c, 6, R(4) + 0x40);
    set_address(c, 5, L->iq_packet + 0x44);
    set_reg(c, 3, 0xf);
    set_reg(c, 7, UINT32_MAX);
    stream_copy_env_words(c, 5, 6, 7);
    set_reg(c, 6, R(4) + 0x80);
    set_address(c, 5, L->scale_packet + 4);
    set_reg(c, 3, 0x1f);
    set_reg(c, 7, UINT32_MAX);
    stream_copy_env_words(c, 5, 6, 7);
    R(2) = R(4);
    guest_return(c);
    return true;
}

/* DecDCTPutEnv(env): installs env's quantization tables and sends both packets. */
static bool stream_dct_put_env(CPUState *c, const StreamMdecLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 0x18);
    store_word(c, R(29) + 0x10, R(16));
    set_reg(c, 16, R(4));
    set_address(c, 5, L->iq_packet + 4);
    set_reg(c, 3, 0xf);
    set_reg(c, 6, UINT32_MAX);
    store_word(c, R(29) + 0x14, R(31));
    stream_copy_env_words(c, 4, 5, 6);
    set_address(c, 5, L->iq_packet + 0x44);
    set_reg(c, 4, R(16) + 0x40);
    set_reg(c, 3, 0xf);
    set_reg(c, 6, UINT32_MAX);
    stream_copy_env_words(c, 4, 5, 6);
    set_address(c, 4, L->iq_packet);
    R(5) = 0x20;
    guest_call(c, L->mdec_in, L->dct_put_env + 0x74);
    set_address(c, 4, L->scale_packet);
    R(5) = 0x20;
    guest_call(c, L->mdec_in, L->dct_put_env + 0x84);
    set_reg(c, 2, R(16));
    guest_leave(c, 0x18, 0x14, 16, 16, 0x10);
    return true;
}

/* DecDCTBufSize(bs): the first halfword of the bitstream header. */
static bool stream_dct_buf_size(CPUState *c, const StreamMdecLayout *L) {
    (void)L;
    if (c->budget <= NC_LOAD_CYCLES)
        return false;
    load_half(c, 2, R(4));
    guest_return(c);
    return true;
}

/* DecDCTin(buf, mode): bit 0 of mode clears the 24-bit output flag in the command word (bit
 * 27), bit 1 sets the signed flag (bit 25); then MDEC_in(buf, low halfword of the command). */
static bool stream_dct_in(CPUState *c, const StreamMdecLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 0x18);
    set_reg(c, 2, R(5) & 1);
    bool depth = R(2) == 0;
    MEM_W32(R(29) + 0x10, R(31));
    if (!guest_branch(c, depth)) {
        set_reg(c, 3, 0xf7ff0000);
        load_word(c, 2, R(4));
        set_reg(c, 3, R(3) | 0xffff);
        R(2) &= R(3);
        guest_branch(c, true);
    } else {
        load_word(c, 2, R(4));
        set_reg(c, 3, 0x08000000);
        set_reg(c, 2, R(2) | R(3));
    }
    store_word(c, R(4), R(2));
    set_reg(c, 2, R(5) & 2);
    const bool unsigned_output = R(2) == 0;
    R(3) = 0x02000000;
    if (!guest_branch(c, unsigned_output)) {
        load_word(c, 2, R(4));
        R(2) |= R(3);
        guest_branch(c, true);
    } else {
        set_reg(c, 3, 0xfdff0000);
        load_word(c, 2, R(4));
        set_reg(c, 3, R(3) | 0xffff);
        set_reg(c, 2, R(2) & R(3));
    }
    store_word(c, R(4), R(2));
    load_half(c, 5, R(4));
    guest_call(c, L->mdec_in, L->dct_in + 0x6c);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* DecDCTinSync / DecDCToutSync(mode): mode 0 waits, otherwise the busy bit of MDEC_status. */
static bool stream_dct_sync(CPUState *c, u32 entry, u32 wait, u32 status, unsigned bit) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 0x18);
    const bool poll = R(4) != 0;
    MEM_W32(R(29) + 0x10, R(31));
    if (!guest_branch(c, poll)) {
        guest_call(c, wait, entry + 0x14);
        guest_branch(c, true);
    } else {
        guest_call(c, status, entry + 0x24);
        set_reg(c, 2, R(2) >> bit);
        set_reg(c, 2, R(2) & 1);
    }
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

static bool stream_dct_in_sync(CPUState *c, const StreamMdecLayout *L) {
    return stream_dct_sync(c, L->dct_in_sync, L->mdec_in_sync, L->mdec_status, 29);
}

static bool stream_dct_out_sync(CPUState *c, const StreamMdecLayout *L) {
    return stream_dct_sync(c, L->dct_out_sync, L->mdec_out_sync, L->mdec_status, 24);
}

/* DecDCTinCallback / DecDCToutCallback(func): DMACallback(channel, func). */
static bool stream_dct_callback(CPUState *c, const StreamMdecLayout *L, u32 entry, u32 channel) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 0x18);
    store_word(c, R(29) + 0x10, R(31));
    set_reg(c, 5, R(4));
    R(4) = channel;
    guest_call(c, L->dma_callback, entry + 0x14);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

static bool stream_dct_in_callback(CPUState *c, const StreamMdecLayout *L) {
    return stream_dct_callback(c, L, L->dct_in_callback, 0);
}

static bool stream_dct_out_callback(CPUState *c, const StreamMdecLayout *L) {
    return stream_dct_callback(c, L, L->dct_out_callback, 1);
}

/* MDEC_reset(mode): mode 0 resets the decoder, stops both DMA channels and resends the default
 * tables; mode 1 only resets and stops; other modes print an error. */
static bool stream_mdec_reset(CPUState *c, const StreamMdecLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    const u32 entry = L->mdec_reset;
    set_reg(c, 29, R(29) - 0x18);
    set_reg(c, 5, R(4));
    const bool full = R(5) == 0;
    MEM_W32(R(29) + 0x10, R(31));
    if (guest_branch(c, full)) {
        stream_load_register(c, 3, L, MDEC1);
        set_reg(c, 2, 0x80000000);
        store_word(c, R(3), R(2));
        stream_load_register(c, 2, L, DMA0_CHCR);
        set_address(c, 4, L->iq_packet);
        store_word(c, R(2), 0);
        stream_load_register(c, 2, L, DMA1_CHCR);
        set_reg(c, 5, 0x20);
        store_word(c, R(2), 0);
        stream_load_register(c, 3, L, MDEC1);
        set_reg(c, 2, 0x60000000);
        store_word(c, R(3), R(2));
        guest_call(c, L->mdec_in, entry + 0x70);
        set_address(c, 4, L->scale_packet);
        R(5) = 0x20;
        guest_call(c, L->mdec_in, entry + 0x80);
        guest_branch(c, true);
    } else {
        set_reg(c, 2, 1);
        const bool stop = R(5) == R(2);
        R(2) = 0x80000000;
        if (guest_branch(c, stop)) {
            stream_load_register(c, 3, L, MDEC1);
            guest_nop(c);
            store_word(c, R(3), R(2));
            stream_load_register(c, 2, L, DMA0_CHCR);
            guest_nop(c);
            store_word(c, R(2), 0);
            stream_load_register(c, 2, L, DMA1_CHCR);
            guest_nop(c);
            store_word(c, R(2), 0);
            stream_load_register(c, 2, L, DMA1_CHCR);
            stream_load_register(c, 3, L, MDEC1);
            load_word(c, 2, R(2));
            set_reg(c, 2, 0x60000000);
            store_word(c, R(3), R(2));
            guest_branch(c, true);
        } else {
            guest_branch(c, true);
            set_address(c, 4, L->reset_message);
            guest_call(c, L->print, entry + 0xec);
        }
    }
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* MDEC_in(packet, words): waits for the decoder, then starts DMA0 from packet + 4 in blocks of
 * 32 words after writing the packet's command word to MDEC0. */
static bool stream_mdec_in(CPUState *c, const StreamMdecLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 0x20);
    store_word(c, R(29) + 0x14, R(17));
    set_reg(c, 17, R(4));
    store_word(c, R(29) + 0x10, R(16));
    store_word(c, R(29) + 0x18, R(31));
    R(16) = R(5);
    guest_call(c, L->mdec_in_sync, L->mdec_in + 0x1c);
    stream_load_register(c, 3, L, DPCR);
    set_reg(c, 16, R(16) >> 5);
    load_word(c, 2, R(3));
    set_reg(c, 16, R(16) << 16);
    set_reg(c, 2, R(2) | 0x88);
    store_word(c, R(3), R(2));
    stream_load_register(c, 3, L, DMA0_MADR);
    set_reg(c, 2, R(17) + 4);
    store_word(c, R(3), R(2));
    stream_load_register(c, 2, L, DMA0_BCR);
    set_reg(c, 16, R(16) | 0x20);
    store_word(c, R(2), R(16));
    stream_load_register(c, 3, L, MDEC0);
    load_word(c, 2, R(17));
    set_reg(c, 4, 0x01000000);
    store_word(c, R(3), R(2));
    stream_load_register(c, 2, L, DMA0_CHCR);
    set_reg(c, 4, R(4) | 0x0201);
    store_word(c, R(2), R(4));
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* MDEC_out(buffer, words): waits for the previous output, then starts DMA1 into buffer. */
static bool stream_mdec_out(CPUState *c, const StreamMdecLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 0x20);
    store_word(c, R(29) + 0x14, R(17));
    set_reg(c, 17, R(4));
    store_word(c, R(29) + 0x10, R(16));
    store_word(c, R(29) + 0x18, R(31));
    R(16) = R(5);
    guest_call(c, L->mdec_out_sync, L->mdec_out + 0x1c);
    stream_load_register(c, 3, L, DPCR);
    guest_nop(c);
    load_word(c, 2, R(3));
    set_reg(c, 16, R(16) >> 5);
    set_reg(c, 2, R(2) | 0x88);
    store_word(c, R(3), R(2));
    stream_load_register(c, 2, L, DMA1_CHCR);
    set_reg(c, 16, R(16) << 16);
    store_word(c, R(2), 0);
    stream_load_register(c, 2, L, DMA1_MADR);
    set_reg(c, 16, R(16) | 0x20);
    store_word(c, R(2), R(17));
    stream_load_register(c, 2, L, DMA1_BCR);
    set_reg(c, 3, 0x01000000);
    store_word(c, R(2), R(16));
    stream_load_register(c, 2, L, DMA1_CHCR);
    set_reg(c, 3, R(3) | 0x0200);
    store_word(c, R(2), R(3));
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

/* MDEC_in_sync / MDEC_out_sync: wait up to 0x100000 polls for a busy bit to clear, calling
 * timeout(name) and returning -1 when it does not. The counter lives on the stack. */
static bool stream_mdec_sync(CPUState *c, const StreamMdecLayout *L, u32 entry, u32 reg, u32 busy,
                             u32 name) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 0x20);
    stream_load_register(c, 3, L, reg);
    set_reg(c, 2, 0x00100000);
    store_word(c, R(29) + 0x18, R(31));
    store_word(c, R(29) + 0x10, R(2));
    load_word(c, 2, R(3));
    set_reg(c, 3, busy);
    set_reg(c, 2, R(2) & R(3));
    bool waiting = R(2) != 0;
    R(2) = 0;
    if (guest_branch(c, waiting)) {
        set_reg(c, 4, UINT32_MAX);
        do {
            load_word(c, 2, R(29) + 0x10);
            guest_nop(c);
            set_reg(c, 2, R(2) - 1);
            store_word(c, R(29) + 0x10, R(2));
            load_word(c, 2, R(29) + 0x10);
            guest_nop(c);
            const bool counting = R(2) != R(4);
            if (!guest_branch(c, counting)) {
                set_address(c, 4, name);
                guest_call(c, L->timeout, entry + 0x60);
                R(2) = UINT32_MAX;
                guest_branch(c, true);
                break;
            }
            stream_load_register(c, 2, L, reg);
            guest_nop(c);
            load_word(c, 2, R(2));
            guest_nop(c);
            set_reg(c, 2, R(2) & R(3));
            waiting = R(2) != 0;
            R(2) = 0;
        } while (guest_branch(c, waiting));
    }
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}

static bool stream_mdec_in_sync(CPUState *c, const StreamMdecLayout *L) {
    return stream_mdec_sync(c, L, L->mdec_in_sync, MDEC1, 0x20000000, L->in_sync_name);
}

static bool stream_mdec_out_sync(CPUState *c, const StreamMdecLayout *L) {
    return stream_mdec_sync(c, L, L->mdec_out_sync, DMA1_CHCR, 0x01000000, L->out_sync_name);
}

/* timeout(name): prints the DMA and MDEC status, then resets the decoder and stops both
 * channels. */
static bool stream_mdec_timeout(CPUState *c, const StreamMdecLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    const u32 entry = L->timeout;
    set_reg(c, 29, R(29) - 0x28);
    set_reg(c, 5, R(4));
    set_address(c, 4, L->timeout_format);
    store_word(c, R(29) + 0x24, R(31));
    MEM_W32(R(29) + 0x20, R(16));
    guest_call(c, L->print, entry + 0x1c);
    set_address(c, 4, L->timeout_dma_format);
    stream_load_register(c, 2, L, MDEC1);
    stream_load_register(c, 3, L, DMA0_CHCR);
    load_word(c, 16, R(2));
    load_word(c, 5, R(3));
    stream_load_register(c, 2, L, DMA1_CHCR);
    stream_load_register(c, 3, L, DMA0_MADR);
    set_reg(c, 5, R(5) >> 24);
    load_word(c, 6, R(2));
    stream_load_register(c, 2, L, DMA1_MADR);
    set_reg(c, 5, R(5) & 1);
    load_word(c, 2, R(2));
    set_reg(c, 6, R(6) >> 24);
    store_word(c, R(29) + 0x10, R(2));
    load_word(c, 7, R(3));
    R(6) &= 1;
    guest_call(c, L->print, entry + 0x78);
    set_address(c, 4, L->timeout_status_format);
    set_reg(c, 5, ~R(16));
    set_reg(c, 5, R(5) >> 31);
    set_reg(c, 6, R(16) >> 30);
    set_reg(c, 6, R(6) & 1);
    set_reg(c, 7, R(16) >> 29);
    set_reg(c, 7, R(7) & 1);
    set_reg(c, 2, R(16) >> 28);
    set_reg(c, 2, R(2) & 1);
    store_word(c, R(29) + 0x10, R(2));
    set_reg(c, 2, R(16) >> 27);
    set_reg(c, 2, R(2) & 1);
    store_word(c, R(29) + 0x14, R(2));
    set_reg(c, 2, R(16) >> 25);
    set_reg(c, 2, R(2) & 1);
    set_reg(c, 16, R(16) >> 23);
    set_reg(c, 16, R(16) & 1);
    store_word(c, R(29) + 0x18, R(2));
    MEM_W32(R(29) + 0x1c, R(16));
    guest_call(c, L->print, entry + 0xcc);
    stream_load_register(c, 3, L, MDEC1);
    set_reg(c, 2, 0x80000000);
    store_word(c, R(3), R(2));
    stream_load_register(c, 2, L, DMA0_CHCR);
    guest_nop(c);
    store_word(c, R(2), 0);
    stream_load_register(c, 2, L, DMA1_CHCR);
    guest_nop(c);
    store_word(c, R(2), 0);
    set_reg(c, 2, 0);
    stream_load_register(c, 3, L, DMA1_CHCR);
    stream_load_register(c, 4, L, MDEC1);
    load_word(c, 3, R(3));
    set_reg(c, 3, 0x60000000);
    store_word(c, R(4), R(3));
    guest_leave(c, 0x28, 0x24, 16, 16, 0x20);
    return true;
}

/* mem2mem(dst, src, words): a word copy. */
static bool stream_mem2mem(CPUState *c, const StreamMdecLayout *L) {
    (void)L;
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 8);
    const bool empty = R(6) == 0;
    R(3) = 0;
    if (!guest_branch(c, empty)) {
        bool more;
        do {
            load_word(c, 2, R(5));
            set_reg(c, 5, R(5) + 4);
            set_reg(c, 3, R(3) + 1);
            store_word(c, R(4), R(2));
            set_reg(c, 2, R(3) < R(6));
            more = R(2) != 0;
            R(4) += 4;
        } while (guest_branch(c, more));
    }
    set_reg(c, 29, R(29) + 8);
    guest_return(c);
    return true;
}

/* dma_execute(channel, madr, blocks, block_size, chcr on the stack, interrupt flag on the
 * stack): waits for the channel to stop (printing a message after 0x10000 polls), sets or
 * clears the channel's DICR enable bit, enables the channel in DPCR, programs MADR and BCR, waits
 * for CD-ROM data and starts the transfer. */
static bool stream_dma_execute(CPUState *c, const StreamMdecLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    const u32 entry = L->dma_execute;
    set_reg(c, 29, R(29) - 0x38);
    store_word(c, R(29) + 0x18, R(16));
    set_reg(c, 16, R(4));
    store_word(c, R(29) + 0x20, R(18));
    set_reg(c, 18, R(5));
    store_word(c, R(29) + 0x24, R(19));
    set_reg(c, 19, R(6));
    store_word(c, R(29) + 0x28, R(20));
    set_reg(c, 20, R(7));
    set_reg(c, 4, 0);
    set_reg(c, 5, R(16) << 4);
    set_reg(c, 2, 0x01000000);
    store_word(c, R(29) + 0x30, R(31));
    store_word(c, R(29) + 0x2c, R(21));
    store_word(c, R(29) + 0x1c, R(17));
    set_reg(c, 1, 0x1f800000);
    set_reg(c, 1, R(5) + R(1));
    load_word(c, 3, R(1) + 0x1088);
    load_word(c, 21, R(29) + 0x48);
    load_byte(c, 17, R(29) + 0x4c);
    set_reg(c, 3, R(3) & R(2));
    const bool idle = R(3) == 0;
    R(2) = R(17) & 0xff;
    if (!guest_branch(c, idle)) {
        set_reg(c, 6, 0x00010000);
        set_reg(c, 3, 0x01000000);
        for (;;) {
            const bool stuck = R(4) == R(6);
            if (guest_branch(c, stuck)) {
                set_reg(c, 1, 0x1f800000);
                set_reg(c, 1, R(5) + R(1));
                load_word(c, 5, R(1) + 0x1088);
                set_address(c, 4, L->dma_busy_message);
                guest_call(c, L->print, entry + 0xcc);
                R(2) = R(17) & 0xff;
                guest_branch(c, true);
                break;
            }
            set_reg(c, 1, 0x1f800000);
            set_reg(c, 1, R(5) + R(1));
            load_word(c, 2, R(1) + 0x1088);
            guest_nop(c);
            set_reg(c, 2, R(2) & R(3));
            const bool busy = R(2) != 0;
            R(4) += 1;
            if (!guest_branch(c, busy)) {
                set_reg(c, 2, R(17) & 0xff);
                break;
            }
        }
    }
    set_reg(c, 5, 1);
    const bool disable = R(2) != R(5);
    R(2) = R(5) << (R(16) & 31);
    if (!guest_branch(c, disable)) {
        load_word_hi(c, 3, L->dma_interrupt);
        guest_nop(c);
        load_byte(c, 4, R(3) + 2);
        R(4) |= R(2);
        guest_branch(c, true);
    } else {
        load_word_hi(c, 3, L->dma_interrupt);
        guest_nop(c);
        load_byte(c, 4, R(3) + 2);
        set_reg(c, 2, ~R(2));
        set_reg(c, 4, R(4) & R(2));
    }
    store_byte(c, R(3) + 2, R(4));
    load_word_hi(c, 2, L->dma_interrupt);
    guest_nop(c);
    load_word(c, 2, R(2));
    guest_nop(c);
    store_word(c, R(29) + 0x10, R(2));
    set_reg(c, 6, R(16) << 2);
    set_reg(c, 6, R(6) + 3);
    set_reg(c, 3, 1);
    set_reg(c, 3, R(3) << (R(6) & 31));
    set_reg(c, 5, 0x1f800000);
    set_reg(c, 5, R(5) | 0x1080);
    set_reg(c, 2, R(16) << 4);
    set_reg(c, 5, R(2) + R(5));
    load_word_hi(c, 4, L->dma_control);
    set_reg(c, 2, R(19) << 16);
    load_word(c, 6, R(4));
    set_reg(c, 2, R(2) | R(20));
    set_reg(c, 6, R(6) | R(3));
    store_word(c, R(4), R(6));
    store_word(c, R(5), R(18));
    set_reg(c, 5, R(5) + 4);
    store_word(c, R(5), R(2));
    load_word_hi(c, 3, L->cd_status);
    guest_nop(c);
    load_byte(c, 2, R(3));
    guest_nop(c);
    set_reg(c, 2, R(2) & 0x40);
    const bool ready = R(2) != 0;
    R(5) += 4;
    if (!guest_branch(c, ready)) {
        bool empty;
        do {
            load_byte(c, 2, R(3));
            guest_nop(c);
            set_reg(c, 2, R(2) & 0x40);
            empty = R(2) == 0;
        } while (guest_branch(c, empty));
    }
    store_word(c, R(5), R(21));
    load_word(c, 2, R(5));
    guest_nop(c);
    store_word(c, R(29) + 0x10, R(2));
    guest_leave(c, 0x38, 0x30, 16, 21, 0x18);
    return true;
}

static const StreamMdecLayout stream1_layout = {
    .dct_reset = 0x800210b8,
    .dct_get_env = 0x800210f0,
    .dct_put_env = 0x8002117c,
    .dct_in = 0x80021224,
    .dct_in_sync = 0x800212c0,
    .dct_out_sync = 0x800212fc,
    .dct_in_callback = 0x80021338,
    .dct_out_callback = 0x8002135c,
    .mdec_reset = 0x80021380,
    .mdec_in = 0x8002147c,
    .mdec_out = 0x80021510,
    .mdec_in_sync = 0x800215a0,
    .mdec_out_sync = 0x80021638,
    .mdec_status = 0x800216d0,
    .timeout = 0x800216e8,
    .mem2mem = 0x80026f1c,
    .dma_execute = 0x80026f50,
    .reset_callback = 0x8001b300,
    .dma_callback = 0x8001b360,
    .print = 0x8001a6c8,
    .iq_packet = 0x80028490,
    .scale_packet = 0x80028514,
    .registers = 0x800285a0,
    .reset_message = 0x8001880c,
    .in_sync_name = 0x80018828,
    .out_sync_name = 0x80018838,
    .timeout_format = 0x800188a8,
    .timeout_dma_format = 0x80018848,
    .timeout_status_format = 0x80018870,
    .cd_status = 0x8003aa9c,
    .dma_control = 0x8003aab4,
    .dma_interrupt = 0x8003aab8,
    .dma_busy_message = 0x80018dfc,
};

/* STREAM2.EXE and STREAM3.EXE: code and data 0x28 bytes lower, strings 0x14 lower. */
static const StreamMdecLayout stream2_layout = {
    .dct_reset = 0x80021090,
    .dct_get_env = 0x800210c8,
    .dct_put_env = 0x80021154,
    .dct_in = 0x800211fc,
    .dct_in_sync = 0x80021298,
    .dct_out_sync = 0x800212d4,
    .dct_in_callback = 0x80021310,
    .dct_out_callback = 0x80021334,
    .mdec_reset = 0x80021358,
    .mdec_in = 0x80021454,
    .mdec_out = 0x800214e8,
    .mdec_in_sync = 0x80021578,
    .mdec_out_sync = 0x80021610,
    .mdec_status = 0x800216a8,
    .timeout = 0x800216c0,
    .mem2mem = 0x80026ef4,
    .dma_execute = 0x80026f28,
    .reset_callback = 0x8001b2d8,
    .dma_callback = 0x8001b338,
    .print = 0x8001a6a0,
    .iq_packet = 0x80028468,
    .scale_packet = 0x800284ec,
    .registers = 0x80028578,
    .reset_message = 0x800187f8,
    .in_sync_name = 0x80018814,
    .out_sync_name = 0x80018824,
    .timeout_format = 0x80018894,
    .timeout_dma_format = 0x80018834,
    .timeout_status_format = 0x8001885c,
    .cd_status = 0x8003aa74,
    .dma_control = 0x8003aa8c,
    .dma_interrupt = 0x8003aa90,
    .dma_busy_message = 0x80018de8,
};

#define NC_STREAM_MDEC_DEFINE(m, name)                                                             \
    bool nc_##m##_##name(CPUState *c) {                                                            \
        return stream_##name(c, &m##_layout);                                                      \
    }
#define stream3_layout stream2_layout /* the same addresses */
NC_STREAM_MDEC_ROUTINES(NC_STREAM_MDEC_DEFINE, stream1)
NC_STREAM_MDEC_ROUTINES(NC_STREAM_MDEC_DEFINE, stream2)
NC_STREAM_MDEC_ROUTINES(NC_STREAM_MDEC_DEFINE, stream3)
