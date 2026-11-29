#ifndef NC_DECOMP_CD_VOLUME_H
#define NC_DECOMP_CD_VOLUME_H

#include "decomp/guest_ops.h"

/* lui v1; lw v1, slot; ori v0, value; sb v0, 0(v1) */
static inline void cd_mix_control(CPUState *c, u32 slot, u8 value) {
    load_word_hi(c, 3, slot);
    set_reg(c, 2, value);
    store_byte(c, R(3), R(2));
}

/* lui v1; lw v1, slot; lbu v0, coefficient; nop; sb v0, 0(v1) */
static inline void cd_mix_channel(CPUState *c, u32 slot, u32 coefficient) {
    load_word_hi(c, 3, slot);
    load_byte(c, 2, coefficient);
    guest_nop(c);
    store_byte(c, R(3), R(2));
}

/* CD_vol programs four CD audio mix coefficients through register banks 2 and 3. */
static inline bool cd_volume(CPUState *c, u32 ports) {
    if (c->budget <= 0)
        return false;
    cd_mix_control(c, ports, 2);
    cd_mix_channel(c, ports + 8, R(4));
    cd_mix_channel(c, ports + 12, R(4) + 1);
    cd_mix_control(c, ports, 3);
    cd_mix_channel(c, ports + 4, R(4) + 2);
    cd_mix_channel(c, ports + 8, R(4) + 3);
    cd_mix_control(c, ports + 12, 0x20); /* apply the mix */
    R(2) = 0;
    guest_return(c);
    return true;
}

/* CD_initvol installs the default stereo mix and enables CD input on the SPU. */
static inline bool cd_init_volume(CPUState *c, u32 ports) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 3, ports + 20);
    guest_nop(c);
    load_half(c, 2, R(3) + 0x1b8);
    guest_nop(c);
    /* A set main volume skips the default, otherwise 0x3fff is loaded at 0x800215E4. */
    bool load_constant = R(2) != 0;
    R(29) -= 8;
    if (!guest_branch(c, load_constant)) {
        load_half(c, 2, R(3) + 0x1ba);
        guest_nop(c);
        const bool right = R(2) != 0;
        R(2) = 0x3fff;
        if (!guest_branch(c, right)) {
            store_half(c, R(3) + 0x180, R(2));
            store_half(c, R(3) + 0x182, R(2));
            load_word_hi(c, 3, ports + 20);
            load_constant = true;
        }
    }
    if (load_constant)
        set_reg(c, 2, 0x3fff);
    store_half(c, R(3) + 0x1b0, R(2));
    store_half(c, R(3) + 0x1b2, R(2));
    set_reg(c, 2, 0xc001);
    store_half(c, R(3) + 0x1aa, R(2));
    load_word_hi(c, 3, ports);
    set_reg(c, 2, 0x80);
    store_byte(c, R(29) + 2, R(2));
    store_byte(c, R(29), R(2));
    set_reg(c, 2, 2);
    store_byte(c, R(29) + 3, 0);
    store_byte(c, R(29) + 1, 0);
    store_byte(c, R(3), R(2));
    cd_mix_channel(c, ports + 8, R(29));
    cd_mix_channel(c, ports + 12, R(29) + 1);
    cd_mix_control(c, ports, 3);
    cd_mix_channel(c, ports + 4, R(29) + 2);
    cd_mix_channel(c, ports + 8, R(29) + 3);
    cd_mix_control(c, ports + 12, 0x20);
    set_reg(c, 2, 0);
    set_reg(c, 29, R(29) + 8);
    guest_return(c);
    return true;
}

#endif
