#ifndef NC_DECOMP_SPU_COMMON_ATTR_H
#define NC_DECOMP_SPU_COMMON_ATTR_H

/* libspu SpuSetCommonAttr: master volume (direct or sweep) and the CD / external audio
 * inputs, shared by the executables that link this library version. */

#include "decomp/spu_driver.h"

typedef struct {
    u32 entry;      /* SpuSetCommonAttr; its master volume mode cases are entry-relative */
    u32 jump_table; /* the left channel's mode table, followed by the right channel's */
    u32 registers;  /* pointer to the SPU registers */
} SpuCommonAttrLayout;

/* A zero attribute mask selects every field. The delay slot still writes v0. */
static inline bool common_attr_selected(CPUState *c, u32 bit) {
    bool all = R(10) != 0;
    R(2) = R(9) & bit;
    NC_POLL(c, 2);
    if (all)
        return true;
    bool selected = R(2) != 0;
    NC_POLL(c, 2);
    return selected;
}

static inline void common_attr_registers(CPUState *c, const SpuCommonAttrLayout *l, unsigned reg) {
    spu_load_global(c, reg, l->registers);
}

static inline void common_attr_halfword(CPUState *c, unsigned reg, u32 address, bool sign_extend) {
    u16 value = MEM_R16(address);
    R(reg) = sign_extend ? (u32)(s32)(s16)value : (u32)value;
    NC_POLL(c, NC_LOAD_CYCLES);
}

static inline void set_common_master_volume(CPUState *c, const SpuCommonAttrLayout *l,
                                            unsigned channel) {
    unsigned volume = channel ? 8 : 6, sample = channel ? 6 : 7;
    unsigned offset = 4 + 2 * channel;
    bool all = R(10) != 0;
    /* The left channel initializes t0 in the first branch's delay slot. */
    if (channel)
        R(2) = R(9) & 2;
    else
        R(8) = 0;
    NC_POLL(c, 2);
    bool use_mode = all;
    if (!all) {
        if (!channel)
            set_reg(c, 2, R(9) & 1);
        bool selected = R(2) != 0;
        R(2) = R(9) & (4u << channel);
        NC_POLL(c, 2);
        if (!selected)
            return;
        use_mode = R(2) != 0;
        NC_POLL(c, 2);
    }

    bool sweep = false;
    if (use_mode) {
        common_attr_halfword(c, 3, R(4) + offset + 4, true);
        NC_POLL(c, 1);
        set_reg(c, 2, R(3) < 8);
        bool valid = R(2) != 0;
        R(2) = R(3) << 2;
        NC_POLL(c, 2);
        if (valid) {
            const u32 table = l->jump_table + 32 * channel;
            set_reg(c, 1, spu_hi(table));
            set_reg(c, 1, R(1) + R(2));
            load_word(c, 2, R(1) + (u32)(s32)(s16)table);
            NC_POLL(c, 1);
            NC_POLL(c, 2);
            /* Mode zero uses direct volume. Modes 1..7 select sweep bits. */
            u32 first_sweep = l->entry + (channel ? 0x124 : 0x5c);
            if (R(2) >= first_sweep && R(2) < first_sweep + 56) {
                R(5) = 0x8000 + ((R(2) - first_sweep) / 8) * 0x1000;
                NC_POLL(c, 2);
                sweep = true;
            }
        }
    }
    if (!sweep) {
        common_attr_halfword(c, volume, R(4) + offset, false);
        set_reg(c, 5, 0);
    }
    R(2) = R(volume) & 0x7fff;
    NC_POLL(c, 2);
    if (sweep) {
        common_attr_halfword(c, sample, R(4) + offset, true);
        NC_POLL(c, 1);
        set_reg(c, 2, (s32)R(sample) < 128);
        bool in_range = R(2) != 0;
        R(3) = R(sample);
        NC_POLL(c, 2);
        if (in_range) {
            bool negative = (s32)R(sample) < 0;
            R(volume) = R(3);
            NC_POLL(c, 2);
            if (negative)
                set_reg(c, volume, 0);
        } else {
            R(volume) = 127;
            NC_POLL(c, 2);
        }
        set_reg(c, 2, R(volume) & 0x7fff);
    }
    common_attr_registers(c, l, 3);
    set_reg(c, 2, R(2) | R(5));
    MEM_W16(R(3) + 0x180 + 2 * channel, (u16)R(2));
    NC_POLL(c, 1);
}

/* SpuSetCommonAttr configures master volume and the CD/external audio inputs. */
static inline bool spu_set_common_attr(CPUState *c, const SpuCommonAttrLayout *l) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 16);
    set_reg(c, 6, 0);
    load_word(c, 9, R(4));
    NC_POLL(c, 1);
    set_reg(c, 10, R(9) == 0);
    set_common_master_volume(c, l, 0);
    set_common_master_volume(c, l, 1);

    const unsigned volume_bits[] = {0x40, 0x80, 0x400, 0x800};
    const unsigned volume_offsets[] = {16, 18, 28, 30};
    for (unsigned i = 0; i < 4; i++) {
        if (common_attr_selected(c, volume_bits[i])) {
            common_attr_registers(c, l, 3);
            common_attr_halfword(c, 2, R(4) + volume_offsets[i], false);
            NC_POLL(c, 1);
            MEM_W16(R(3) + 0x1b0 + 2 * i, (u16)R(2));
            NC_POLL(c, 1);
        }
    }

    /* CD reverb, CD mix, external reverb, external mix, in hardware order. */
    const unsigned attr_bits[] = {0x100, 0x200, 0x1000, 0x2000};
    const unsigned flag_offsets[] = {20, 24, 32, 36};
    const unsigned control_bits[] = {4, 1, 8, 2};
    for (unsigned i = 0; i < 4; i++) {
        if (common_attr_selected(c, attr_bits[i])) {
            load_word(c, 2, R(4) + flag_offsets[i]);
            NC_POLL(c, 1);
            bool enable = R(2) != 0;
            NC_POLL(c, 2);
            common_attr_registers(c, l, 2);
            NC_POLL(c, 1);
            common_attr_halfword(c, 3, R(2) + 0x1aa, false);
            if (enable) {
                NC_POLL(c, 1);
                set_reg(c, 3, R(3) | control_bits[i]);
            } else {
                R(3) &= ~control_bits[i];
                NC_POLL(c, 2);
            }
            MEM_W16(R(2) + 0x1aa, (u16)R(3));
            NC_POLL(c, 1);
        }
    }
    set_reg(c, 29, R(29) + 16);
    NC_POLL(c, 2);
    return true;
}

#endif
