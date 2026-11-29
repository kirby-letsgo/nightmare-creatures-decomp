#ifndef NC_DECOMP_SDK_STRING_H
#define NC_DECOMP_SDK_STRING_H

/* Psy-Q libc strcpy and strcat. */

#include "decomp/interrupt_control.h"

/* A null destination or source returns zero without copying. Otherwise the
 * bytes are copied up to and including the terminator; v0 is the destination. */
static inline bool sdk_strcpy(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool has_destination = R(4) != 0;
    R(2) = 0;
    NC_POLL(c, 2);
    if (has_destination) {
        bool has_source = R(5) != 0;
        R(3) = R(4);
        NC_POLL(c, 2);
        if (has_source) {
            R(2) = MEM_R8(R(5));
            NC_POLL(c, NC_LOAD_CYCLES);
            set_reg(c, 5, R(5) + 1);
            set_reg(c, 4, R(3) + 1);
            bool more = R(2) != 0;
            MEM_W8(R(3), (u8)R(2));
            NC_POLL(c, 2);
            while (more) {
                R(2) = MEM_R8(R(5));
                NC_POLL(c, NC_LOAD_CYCLES);
                set_reg(c, 5, R(5) + 1);
                MEM_W8(R(4), (u8)R(2));
                NC_POLL(c, 1);
                more = R(2) != 0;
                R(4)++;
                NC_POLL(c, 2);
            }
            set_reg(c, 2, R(3));
        }
    }
    NC_POLL(c, 2);
    return true;
}

/* Both lengths are measured first. Strings with the same end address are
 * rejected. On success the destination length is scanned a second time. */
static inline bool sdk_strcat(CPUState *c, u32 entry, u32 string_length) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 0x20);
    MEM_W32(R(29) + 0x14, R(17));
    NC_POLL(c, 1);
    set_reg(c, 17, R(4));
    MEM_W32(R(29) + 0x18, R(18));
    NC_POLL(c, 1);
    set_reg(c, 18, R(5));
    MEM_W32(R(29) + 0x1c, R(31));
    NC_POLL(c, 1);
    const bool no_destination = R(17) == 0;
    MEM_W32(R(29) + 0x10, R(16));
    NC_POLL(c, 2);
    if (no_destination) {
        set_reg(c, 2, 0);
    } else {
        bool has_source = R(18) != 0;
        R(2) = 0;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (has_source) {
            R(31) = entry + 0x30;
            R(4) = R(17);
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            nc_call(c, string_length);
            set_reg(c, 4, R(18));
            R(31) = entry + 0x3c;
            R(16) = R(17) + R(2);
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            nc_call(c, string_length);
            set_reg(c, 2, R(18) + R(2));
            bool same_end = R(16) == R(2);
            R(3) = R(17);
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            if (same_end) {
                set_reg(c, 2, 0);
            } else {
                bool more;
                do {
                    R(2) = MEM_R8(R(17));
                    NC_POLL(c, NC_LOAD_CYCLES);
                    NC_POLL(c, NC_INSN_CYCLES);
                    more = R(2) != 0;
                    R(17)++;
                    NC_POLL(c, 2 * NC_INSN_CYCLES);
                } while (more);
                set_reg(c, 17, R(17) - 1);
                do {
                    R(2) = MEM_R8(R(18));
                    NC_POLL(c, NC_LOAD_CYCLES);
                    set_reg(c, 18, R(18) + 1);
                    MEM_W8(R(17), (u8)R(2));
                    NC_POLL(c, NC_INSN_CYCLES);
                    more = R(2) != 0;
                    R(17)++;
                    NC_POLL(c, 2 * NC_INSN_CYCLES);
                } while (more);
                R(2) = R(3);
                NC_POLL(c, 2 * NC_INSN_CYCLES);
            }
        }
    }
    load_word(c, 31, R(29) + 0x1c);
    for (int reg = 18; reg >= 16; reg--)
        load_word(c, reg, R(29) + 0x10 + 4 * (reg - 16));
    set_reg(c, 29, R(29) + 0x20);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

#endif
