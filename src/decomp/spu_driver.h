#ifndef NC_DECOMP_SPU_DRIVER_H
#define NC_DECOMP_SPU_DRIVER_H

/* The Psy-Q SPU driver core (_spu_init, _spu_writeByIO, _spu_t), shared by the
 * executables that link the same library version at different addresses. */

#include "decomp/interrupt_control.h"

typedef struct {
    u32 init, write_by_io, transfer;   /* the routines, for their call return addresses */
    u32 wait, delay_write, delay_read; /* _spu_FwaitFs, _spu_FsetDelayW, _spu_FsetDelayR */
    u32 print;                         /* printf */
    u32 timeout_format, reset_label, write_label, restore_label;
    u32 registers;                                          /* pointer to the SPU registers */
    u32 dma_address, dma_blocks, dma_control, dma_priority; /* pointers to DMA registers */
    u32 transfer_address;                                   /* sound RAM address in 8-byte units */
    u32 io_mode, io_pending, settings, address_shift, initialized;
    u32 callback, callback_pending, initial_sample;
    u32 direction, dma_source, dma_count;
    u32 voice_state; /* ten halfwords cleared at every initialization */
} SpuDriverLayout;

/* The %hi half of a lui/addiu or lui/lw address pair. */
static inline u32 spu_hi(u32 address) {
    return (address + 0x8000u) & 0xffff0000u;
}

static inline void spu_call(CPUState *c, u32 target, u32 resume) {
    R(31) = resume;
    NC_POLL(c, 2);
    nc_call(c, target);
}

static inline void spu_load_global(CPUState *c, unsigned reg, u32 address) {
    set_reg(c, reg, spu_hi(address));
    load_word(c, reg, address);
}

static inline void spu_store_global(CPUState *c, u32 address, unsigned reg) {
    set_reg(c, 1, spu_hi(address));
    MEM_W32(address, R(reg));
    NC_POLL(c, 1);
}

static inline void spu_load_halfword(CPUState *c, unsigned reg, u32 address) {
    R(reg) = MEM_R16(address);
    NC_POLL(c, NC_LOAD_CYCLES);
}

static inline void spu_load_registers(CPUState *c, const SpuDriverLayout *layout, unsigned reg) {
    spu_load_global(c, reg, layout->registers);
}

static inline void spu_write_halfword(CPUState *c, u32 address, u32 value) {
    MEM_W16(address, (u16)value);
    NC_POLL(c, 1);
}

static void wait_for_spu_reset(CPUState *c, const SpuDriverLayout *layout) {
    spu_load_halfword(c, 2, R(2) + 0x1ae);
    NC_POLL(c, 1);
    set_reg(c, 2, R(2) & 0x7ff);
    bool busy = R(2) != 0;
    R(3) = 0;
    NC_POLL(c, 2);
    if (busy)
        set_reg(c, 3, R(3) + 1);
    while (busy) {
        set_reg(c, 2, R(3) < 0xf01);
        bool retry = R(2) != 0;
        NC_POLL(c, 2);
        if (!retry) {
            set_reg(c, 4, spu_hi(layout->timeout_format));
            set_reg(c, 4, layout->timeout_format);
            set_reg(c, 5, spu_hi(layout->reset_label));
            set_reg(c, 5, layout->reset_label);
            spu_call(c, layout->print, layout->init + 0xb0); /* printf */
            R(4) = 0;
            NC_POLL(c, 2);
            return;
        }
        spu_load_registers(c, layout, 2);
        NC_POLL(c, 1);
        spu_load_halfword(c, 2, R(2) + 0x1ae);
        NC_POLL(c, 1);
        set_reg(c, 2, R(2) & 0x7ff);
        busy = R(2) != 0;
        R(3)++;
        NC_POLL(c, 2);
    }
    set_reg(c, 4, 0);
}

static void initialize_spu_voices(CPUState *c, const SpuDriverLayout *layout) {
    set_reg(c, 4, spu_hi(layout->initial_sample));
    set_reg(c, 4, layout->initial_sample); /* initial 16-byte sample */
    spu_load_registers(c, layout, 2);
    set_reg(c, 3, 0x200);
    set_reg(c, 1, spu_hi(layout->transfer_address));
    spu_write_halfword(c, layout->transfer_address, R(3));
    /* Disable pitch modulation and noise, and mute both external inputs. */
    const unsigned offsets[] = {0x190, 0x192, 0x194, 0x196, 0x1b0, 0x1b2, 0x1b4, 0x1b6};
    for (unsigned i = 0; i < sizeof offsets / sizeof offsets[0]; i++)
        spu_write_halfword(c, R(2) + offsets[i], 0);
    R(31) = layout->init + 0x1a0;
    R(5) = 16;
    NC_POLL(c, 2);
    nc_call(c, layout->write_by_io); /* _spu_writeByIO */

    set_reg(c, 4, 0);
    set_reg(c, 6, 0x3fff);
    set_reg(c, 5, 0x200);
    spu_load_registers(c, layout, 3);
    bool more;
    do {
        NC_POLL(c, 1);
        spu_write_halfword(c, R(3), 0);
        spu_write_halfword(c, R(3) + 2, 0);
        spu_write_halfword(c, R(3) + 4, R(6)); /* pitch */
        spu_write_halfword(c, R(3) + 6, R(5)); /* sample address */
        spu_write_halfword(c, R(3) + 8, 0);
        spu_write_halfword(c, R(3) + 10, 0);
        set_reg(c, 4, R(4) + 1);
        set_reg(c, 2, (s32)R(4) < 24);
        more = R(2) != 0;
        R(3) += 16;
        NC_POLL(c, 2);
    } while (more);

    /* Key on every voice, wait four times, then key them off and wait again. */
    set_reg(c, 17, 0xffff);
    spu_load_registers(c, layout, 2);
    set_reg(c, 16, 0xff);
    spu_write_halfword(c, R(2) + 0x188, R(17));
    spu_write_halfword(c, R(2) + 0x18a, R(16));
    for (unsigned i = 0; i < 4; i++)
        spu_call(c, layout->wait, layout->init + 0x200 + 8 * i);
    spu_load_registers(c, layout, 2);
    NC_POLL(c, 1);
    spu_write_halfword(c, R(2) + 0x18c, R(17));
    spu_write_halfword(c, R(2) + 0x18e, R(16));
    for (unsigned i = 0; i < 4; i++)
        spu_call(c, layout->wait, layout->init + 0x234 + 8 * i);
    set_reg(c, 2, 0);
}

static inline bool spu_init(CPUState *c, const SpuDriverLayout *layout) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 32);
    MEM_W32(R(29) + 16, R(16));
    NC_POLL(c, 1);
    set_reg(c, 16, R(4));
    spu_load_global(c, 4, layout->dma_priority);
    MEM_W32(R(29) + 24, R(31));
    NC_POLL(c, 1);
    MEM_W32(R(29) + 20, R(17));
    NC_POLL(c, 1);
    load_word(c, 2, R(4));
    set_reg(c, 3, 0xb0000);
    set_reg(c, 2, R(2) | R(3));
    MEM_W32(R(4), R(2)); /* enable SPU DMA */
    NC_POLL(c, 1);
    spu_load_registers(c, layout, 2);
    spu_store_global(c, layout->io_mode, 0);
    spu_store_global(c, layout->io_pending, 0);
    set_reg(c, 1, spu_hi(layout->transfer_address));
    spu_write_halfword(c, layout->transfer_address, 0);
    spu_write_halfword(c, R(2) + 0x180, 0);
    spu_write_halfword(c, R(2) + 0x182, 0);
    spu_write_halfword(c, R(2) + 0x1aa, 0);
    spu_call(c, layout->wait, layout->init + 0x60);
    spu_load_registers(c, layout, 2);
    NC_POLL(c, 1);
    spu_write_halfword(c, R(2) + 0x180, 0);
    spu_write_halfword(c, R(2) + 0x182, 0);
    wait_for_spu_reset(c, layout);

    set_reg(c, 5, spu_hi(layout->voice_state));
    set_reg(c, 5, layout->voice_state);
    const unsigned defaults[] = {2, 3, 8, 7};
    for (unsigned i = 0; i < 4; i++) {
        set_reg(c, 2, defaults[i]);
        spu_store_global(c, layout->settings + 4 * i, 2);
    }
    spu_load_registers(c, layout, 2);
    set_reg(c, 3, 4);
    spu_write_halfword(c, R(2) + 0x1ac, R(3));
    set_reg(c, 3, 0xffff);
    spu_write_halfword(c, R(2) + 0x184, 0);
    spu_write_halfword(c, R(2) + 0x186, 0);
    spu_write_halfword(c, R(2) + 0x18c, R(3));
    spu_write_halfword(c, R(2) + 0x18e, R(3));
    spu_write_halfword(c, R(2) + 0x198, 0);
    spu_write_halfword(c, R(2) + 0x19a, 0);
    bool more;
    do {
        spu_write_halfword(c, R(5), 0);
        set_reg(c, 4, R(4) + 1);
        set_reg(c, 2, (s32)R(4) < 10);
        more = R(2) != 0;
        R(5) += 2;
        NC_POLL(c, 2);
    } while (more);
    bool full_reset = R(16) == 0;
    R(2) = 0;
    NC_POLL(c, 2);
    if (full_reset)
        initialize_spu_voices(c, layout);

    spu_load_registers(c, layout, 4);
    set_reg(c, 3, 1);
    spu_store_global(c, layout->initialized, 3);
    set_reg(c, 3, 0xc000);
    spu_write_halfword(c, R(4) + 0x1aa, R(3));
    spu_store_global(c, layout->callback, 0);
    spu_store_global(c, layout->callback_pending, 0);
    load_word(c, 31, R(29) + 24);
    load_word(c, 17, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 32);
    NC_POLL(c, 2);
    return true;
}

/* Both SPUSTAT waits allow 0xf00 additional reads before reporting a timeout. */
static void poll_spu_write_status(CPUState *c, const SpuDriverLayout *layout, bool restoring) {
    bool waiting;
    do {
        set_reg(c, 2, R(3) < 0xf01);
        bool retry = R(2) != 0;
        NC_POLL(c, 2);
        if (!retry) {
            set_reg(c, 4, spu_hi(layout->timeout_format));
            set_reg(c, 4, layout->timeout_format);
            u32 label = restoring ? layout->restore_label : layout->write_label;
            set_reg(c, 5, spu_hi(label));
            set_reg(c, 5, label);
            R(31) = restoring ? layout->write_by_io + 0x184 : layout->write_by_io + 0xf0;
            NC_POLL(c, 2);
            nc_call(c, layout->print);
            NC_POLL(c, 2);
            break;
        }
        set_reg(c, 2, spu_hi(layout->registers));
        load_word(c, 2, layout->registers);
        NC_POLL(c, 1);
        R(2) = MEM_R16(R(2) + 0x1ae);
        NC_POLL(c, NC_LOAD_CYCLES);
        NC_POLL(c, 1);
        set_reg(c, 2, R(2) & (restoring ? 0x7ff : 0x400));
        waiting = R(2) != (restoring ? R(5) : 0);
        R(3)++;
        NC_POLL(c, 2);
    } while (waiting);
}

static void write_spu_fifo_chunk(CPUState *c, const SpuDriverLayout *layout) {
    bool fits = R(2) != 0;
    R(16) = R(17);
    NC_POLL(c, 2);
    if (!fits)
        set_reg(c, 16, 64);
    bool more = (s32)R(16) > 0;
    R(3) = 0;
    NC_POLL(c, 2);
    if (more) {
        set_reg(c, 4, spu_hi(layout->registers));
        load_word(c, 4, layout->registers);
    }
    while (more) {
        R(2) = MEM_R16(R(18));
        NC_POLL(c, NC_LOAD_CYCLES);
        set_reg(c, 18, R(18) + 2);
        set_reg(c, 3, R(3) + 2);
        MEM_W16(R(4) + 0x1a8, (u16)R(2)); /* odd sizes still write the full halfword */
        NC_POLL(c, 1);
        set_reg(c, 2, (s32)R(3) < (s32)R(16));
        more = R(2) != 0;
        NC_POLL(c, 2);
    }

    set_reg(c, 3, spu_hi(layout->registers));
    load_word(c, 3, layout->registers);
    NC_POLL(c, 1);
    R(4) = MEM_R16(R(3) + 0x1aa);
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, 1);
    set_reg(c, 2, R(4) & 0xffcf);
    set_reg(c, 4, R(2) | 0x10); /* manual transfer */
    MEM_W16(R(3) + 0x1aa, (u16)R(4));
    NC_POLL(c, 1);
    R(31) = layout->write_by_io + 0xa8;
    NC_POLL(c, 2);
    nc_call(c, layout->wait);
    set_reg(c, 2, spu_hi(layout->registers));
    load_word(c, 2, layout->registers);
    NC_POLL(c, 1);
    R(2) = MEM_R16(R(2) + 0x1ae);
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, 1);
    set_reg(c, 2, R(2) & 0x400);
    bool busy = R(2) != 0;
    R(3) = 0;
    NC_POLL(c, 2);
    if (busy) {
        set_reg(c, 3, R(3) + 1);
        poll_spu_write_status(c, layout, false);
    }
    R(31) = layout->write_by_io + 0x120;
    R(17) -= R(16);
    NC_POLL(c, 2);
    nc_call(c, layout->wait);
    R(31) = layout->write_by_io + 0x128;
    NC_POLL(c, 2);
    nc_call(c, layout->wait);
}

static inline bool spu_write_by_io(CPUState *c, const SpuDriverLayout *layout) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, spu_hi(layout->registers));
    load_word(c, 2, layout->registers);
    set_reg(c, 3, spu_hi(layout->transfer_address));
    R(3) = MEM_R16(layout->transfer_address);
    NC_POLL(c, NC_LOAD_CYCLES);
    set_reg(c, 29, R(29) - 48);
    MEM_W32(R(29) + 28, R(17));
    NC_POLL(c, 1);
    set_reg(c, 17, R(5));
    MEM_W32(R(29) + 40, R(31));
    NC_POLL(c, 1);
    MEM_W32(R(29) + 36, R(19));
    NC_POLL(c, 1);
    MEM_W32(R(29) + 32, R(18));
    NC_POLL(c, 1);
    MEM_W32(R(29) + 24, R(16));
    NC_POLL(c, 1);
    R(5) = MEM_R16(R(2) + 0x1ae);
    NC_POLL(c, NC_LOAD_CYCLES);
    set_reg(c, 18, R(4));
    MEM_W16(R(2) + 0x1a6, (u16)R(3));
    NC_POLL(c, 1);
    R(31) = layout->write_by_io + 0x40;
    R(19) = R(5) & 0x7ff;
    NC_POLL(c, 2);
    nc_call(c, layout->wait);

    bool remaining = R(17) != 0;
    R(2) = R(17) < 65;
    NC_POLL(c, 2);
    while (remaining) {
        write_spu_fifo_chunk(c, layout);
        remaining = R(17) != 0;
        R(2) = R(17) < 65;
        NC_POLL(c, 2);
    }
    set_reg(c, 2, spu_hi(layout->registers));
    load_word(c, 2, layout->registers);
    NC_POLL(c, 1);
    R(4) = MEM_R16(R(2) + 0x1aa);
    NC_POLL(c, NC_LOAD_CYCLES);
    set_reg(c, 3, 0);
    set_reg(c, 4, R(4) & 0xffcf);
    MEM_W16(R(2) + 0x1aa, (u16)R(4));
    NC_POLL(c, 1);
    R(2) = MEM_R16(R(2) + 0x1ae);
    NC_POLL(c, NC_LOAD_CYCLES);
    set_reg(c, 5, R(19) & 0xffff);
    set_reg(c, 2, R(2) & 0x7ff);
    bool changed = R(2) != R(5);
    R(3)++;
    NC_POLL(c, 2);
    if (changed)
        poll_spu_write_status(c, layout, true);
    load_word(c, 31, R(29) + 40);
    for (unsigned reg = 19; reg >= 16; reg--)
        load_word(c, reg, R(29) + 24 + 4 * (reg - 16));
    set_reg(c, 29, R(29) + 48);
    NC_POLL(c, 2);
    return true;
}

/* After the initial comparison the SDK allows another 0xf00 register reads. */
static bool wait_spu_transfer_register(CPUState *c, bool control) {
    for (;;) {
        set_reg(c, 2, R(3) < 0xf01);
        bool timeout = !R(2);
        R(2) = (u32)-2;
        NC_POLL(c, 2);
        if (timeout)
            return false;
        spu_load_halfword(c, 2, R(5) + (control ? 0x1aa : 0x1a6));
        NC_POLL(c, 1);
        if (control)
            set_reg(c, 2, R(2) & 0x30);
        bool ready = R(2) == R(4);
        R(3)++;
        NC_POLL(c, 2);
        if (ready)
            return true;
    }
}

static void select_spu_transfer_mode(CPUState *c, const SpuDriverLayout *layout, bool reading) {
    spu_load_registers(c, layout, 5);
    set_reg(c, 4, spu_hi(layout->transfer_address));
    spu_load_halfword(c, 4, layout->transfer_address);
    spu_load_halfword(c, 2, R(5) + 0x1a6);
    spu_store_global(c, layout->direction, reading ? 6 : 0);
    set_reg(c, 2, R(2) & 0xffff);
    bool ready = R(2) == R(4);
    R(3) = 0;
    NC_POLL(c, 2);
    if (!ready) {
        set_reg(c, 3, R(3) + 1);
        if (!wait_spu_transfer_register(c, false))
            return;
    }
    unsigned base = reading ? 2 : 3;
    spu_load_registers(c, layout, base);
    NC_POLL(c, 1);
    spu_load_halfword(c, 4, R(base) + 0x1aa);
    NC_POLL(c, 1);
    if (reading) {
        set_reg(c, 4, R(4) | 0x30);
    } else {
        set_reg(c, 2, R(4) & 0xffcf);
        set_reg(c, 4, R(2) | 0x20);
    }
    MEM_W16(R(base) + 0x1aa, (u16)R(4));
    NC_POLL(c, 1);
    R(2) = 0;
    NC_POLL(c, 2);
}

static void start_spu_transfer(CPUState *c, const SpuDriverLayout *layout) {
    spu_load_global(c, 2, layout->direction);
    NC_POLL(c, 1);
    bool reading = R(2) == R(6);
    R(4) = 0x20;
    NC_POLL(c, 2);
    if (reading)
        set_reg(c, 4, 0x30);
    spu_load_registers(c, layout, 5);
    set_reg(c, 3, 0);
    spu_load_halfword(c, 2, R(5) + 0x1aa);
    set_reg(c, 4, R(4) & 0xffff);
    set_reg(c, 2, R(2) & 0x30);
    bool ready = R(2) == R(4);
    R(3)++;
    NC_POLL(c, 2);
    if (!ready && !wait_spu_transfer_register(c, true))
        return;

    spu_load_global(c, 3, layout->direction);
    set_reg(c, 2, 1);
    reading = R(3) == R(2);
    NC_POLL(c, 2);
    R(31) = reading ? layout->transfer + 0x1e0 : layout->transfer + 0x1f0;
    R(16) += 4;
    NC_POLL(c, 2);
    nc_call(c, reading ? layout->delay_read : layout->delay_write);
    R(6) = 0x01000000;
    NC_POLL(c, reading ? 2 : 1);

    /* Program the DMA address and round the byte count up to 64-byte blocks. */
    load_word(c, 4, R(16) - 4);
    spu_store_global(c, layout->dma_source, 4);
    load_word(c, 4, R(16));
    spu_load_global(c, 5, layout->dma_address);
    set_reg(c, 3, R(4) >> 6);
    set_reg(c, 2, R(4) & 63);
    set_reg(c, 2, R(2) != 0);
    spu_load_global(c, 4, layout->dma_source);
    set_reg(c, 3, R(3) + R(2));
    spu_store_global(c, layout->dma_count, 3);
    MEM_W32(R(5), R(4));
    NC_POLL(c, 1);
    spu_load_global(c, 2, layout->dma_count);
    spu_load_global(c, 3, layout->dma_blocks);
    set_reg(c, 2, R(2) << 16);
    set_reg(c, 2, R(2) | 16);
    MEM_W32(R(3), R(2));
    NC_POLL(c, 1);
    spu_load_global(c, 3, layout->direction);
    set_reg(c, 2, 1);
    reading = R(3) == R(2);
    R(6) |= 0x201;
    NC_POLL(c, 2);
    if (reading) {
        set_reg(c, 6, 0x01000000);
        set_reg(c, 6, R(6) | 0x200);
    }
    spu_load_global(c, 2, layout->dma_control);
    NC_POLL(c, 1);
    MEM_W32(R(2), R(6));
    NC_POLL(c, 1);
    set_reg(c, 2, 0);
}

/* _spu_t selects DMA direction, sets the SPU address, or starts the transfer. */
static inline bool spu_transfer_command(CPUState *c, const SpuDriverLayout *layout) {
    if (c->budget <= 0)
        return false;
    for (unsigned i = 0; i < 4; i++) {
        MEM_W32(R(29) + 4 * i, R(4 + i));
        NC_POLL(c, 1);
    }
    set_reg(c, 29, R(29) - 24);
    MEM_W32(R(29) + 16, R(16));
    NC_POLL(c, 1);
    set_reg(c, 16, R(29) + 28);
    set_reg(c, 6, 1);
    MEM_W32(R(29) + 20, R(31));
    NC_POLL(c, 1);
    bool write_mode = R(4) == R(6);
    MEM_W32(R(29) + 24, R(4));
    NC_POLL(c, 2);
    if (write_mode) {
        select_spu_transfer_mode(c, layout, false);
    } else {
        set_reg(c, 2, (s32)R(4) < 2);
        bool low_command = R(2) != 0;
        NC_POLL(c, 2);
        if (low_command) {
            bool read_mode = !R(4);
            R(2) = 0;
            NC_POLL(c, 2);
            if (read_mode)
                select_spu_transfer_mode(c, layout, true);
            else
                NC_POLL(c, 2);
        } else {
            set_reg(c, 2, 2);
            bool set_address = R(4) == R(2);
            R(2) = 3;
            NC_POLL(c, 2);
            if (set_address) {
                load_word(c, 4, R(29) + 28);
                spu_load_global(c, 2, layout->address_shift);
                spu_load_registers(c, layout, 3);
                set_reg(c, 2, R(4) >> (R(2) & 31));
                set_reg(c, 1, spu_hi(layout->transfer_address));
                MEM_W16(layout->transfer_address, (u16)R(2));
                NC_POLL(c, 1);
                MEM_W16(R(3) + 0x1a6, (u16)R(2));
                NC_POLL(c, 1);
                R(2) = 0;
                NC_POLL(c, 2);
            } else {
                bool start = R(4) == R(2);
                R(2) = 0;
                NC_POLL(c, 2);
                if (start)
                    start_spu_transfer(c, layout);
                else
                    NC_POLL(c, 2);
            }
        }
    }
    load_word(c, 31, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2);
    return true;
}

#endif
