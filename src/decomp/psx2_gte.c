/* PSX2.EXE (the game): Psy-Q libgte. Every routine runs the original instructions in order,
 * each charging its cycles (one an instruction, NC_LOAD_CYCLES a load or lwc2, two a branch or
 * jump with its delay slot) and polling where the interpreter does, so it runs at any budget. */

#include "decomp/psx2_gte.h"
#include "decomp/gte_patch.h"
#include "decomp/guest_ops.h"

enum {
    RCOSSIN_TABLE = 0x80089eac, /* rcossin_tbl: sin and cos of 4096 angles, packed */
    SQRT_TABLE = 0x80089d2c,    /* SquareRoot0's mantissa table */
    RC_POLY_GT3A = 0x8007ae8c,
    RC_POLY_GT4A = 0x8007b32c,
    ROT_AVERAGE_NCLIP3 = 0x8007a610,
    ROT_AVERAGE_NCLIP4 = 0x8007a6a0,
    READ_SZ_FIFO3 = 0x8007ac08,
    READ_SZ_FIFO4 = 0x8007ae64,
    DIVIDE_GT3 = 0x8007aa30,
    DIVIDE_GT4 = 0x8007ac28,
};

/* GTE commands as the routines encode them. */
enum {
    GTE_RTPS = 0x0180001,
    GTE_RTPT = 0x0280030,
    GTE_NCLIP = 0x1400006,
    GTE_AVSZ3 = 0x158002d,
    GTE_AVSZ4 = 0x168002e,
    GTE_MVMVA_RT_V0 = 0x0480012,       /* rotation * V0 + translation */
    GTE_MVMVA_RT_V0_NO_TR = 0x0486012, /* rotation * V0 */
};

static inline u32 sra(u32 value, unsigned shift) {
    return (u32)((s32)value >> shift);
}

/* --- single COP2 and multiply instructions ----------------------------------------------- */

static inline void ctc2(CPUState *c, unsigned reg, int gte) {
    gte_write_ctrl(c, gte, R(reg));
    NC_POLL(c, NC_INSN_CYCLES);
}
static inline void cfc2(CPUState *c, unsigned reg, int gte) {
    R(reg) = gte_read_ctrl(c, gte);
    NC_POLL(c, NC_INSN_CYCLES);
}
static inline void mtc2(CPUState *c, unsigned reg, int gte) {
    gte_write_data(c, gte, R(reg));
    NC_POLL(c, NC_INSN_CYCLES);
}
static inline void mfc2(CPUState *c, unsigned reg, int gte) {
    R(reg) = gte_read_data(c, gte);
    NC_POLL(c, NC_INSN_CYCLES);
}
static inline void lwc2(CPUState *c, int gte, u32 address) {
    gte_write_data(c, gte, MEM_R32(address));
    NC_POLL(c, NC_LOAD_CYCLES);
}
static inline void swc2(CPUState *c, int gte, u32 address) {
    MEM_W32(address, gte_read_data(c, gte));
    NC_POLL(c, NC_INSN_CYCLES);
}
static inline void cop2(CPUState *c, u32 command) {
    gte_command(c, command);
    NC_POLL(c, NC_INSN_CYCLES);
}
static inline void multu(CPUState *c, unsigned a, unsigned b) {
    nc_multu(c, R(a), R(b));
    NC_POLL(c, NC_INSN_CYCLES);
}

/* --- matrix and vector registers --------------------------------------------------------- */

/* Five words from a0 into five consecutive GTE control registers (SetRotMatrix and friends). */
static bool load_matrix(CPUState *c, int first) {
    if (c->budget <= 0)
        return false;
    for (unsigned i = 0; i < 5; i++)
        load_word(c, 8 + i, R(4) + 4 * i);
    for (unsigned i = 0; i < 5; i++)
        ctc2(c, 8 + i, first + (int)i);
    guest_return(c);
    return true;
}

bool nc_psx2_set_rot_matrix(CPUState *c) {
    return load_matrix(c, 0);
}

bool nc_psx2_set_light_matrix(CPUState *c) {
    return load_matrix(c, 8);
}

bool nc_psx2_set_color_matrix(CPUState *c) {
    return load_matrix(c, 16);
}

bool nc_psx2_set_trans_matrix(CPUState *c) {
    if (c->budget <= 0)
        return false;
    for (unsigned i = 0; i < 3; i++)
        load_word(c, 8 + i, R(4) + 0x14 + 4 * i);
    for (unsigned i = 0; i < 3; i++)
        ctc2(c, 8 + i, 5 + (int)i);
    guest_return(c);
    return true;
}

/* SetFarColor(r, g, b): the far color in 12.4 fixed point. */
bool nc_psx2_set_far_color(CPUState *c) {
    if (c->budget <= 0)
        return false;
    for (unsigned i = 0; i < 3; i++)
        set_reg(c, 4 + i, R(4 + i) << 4);
    for (unsigned i = 0; i < 3; i++)
        ctc2(c, 4 + i, 21 + (int)i);
    guest_return(c);
    return true;
}

/* TransMatrix(m, v): copy the translation vector into the matrix; returns m. */
bool nc_psx2_trans_matrix(CPUState *c) {
    if (c->budget <= 0)
        return false;
    for (unsigned i = 0; i < 3; i++)
        load_word(c, 8 + i, R(5) + 4 * i);
    for (unsigned i = 0; i < 3; i++)
        store_word(c, R(4) + 0x14 + 4 * i, R(8 + i));
    set_reg(c, 2, R(4));
    guest_return(c);
    return true;
}

/* ApplyMatrix(m, v, r): r = m * v (no translation); returns r. */
bool nc_psx2_apply_matrix(CPUState *c) {
    if (c->budget <= 0)
        return false;
    for (unsigned i = 0; i < 5; i++)
        load_word(c, 8 + i, R(4) + 4 * i);
    for (unsigned i = 0; i < 5; i++)
        ctc2(c, 8 + i, (int)i);
    lwc2(c, 0, R(5));
    lwc2(c, 1, R(5) + 4);
    guest_nop(c);
    cop2(c, GTE_MVMVA_RT_V0_NO_TR);
    for (unsigned i = 0; i < 3; i++)
        swc2(c, 25 + (int)i, R(6) + 4 * i);
    set_reg(c, 2, R(6));
    guest_return(c);
    return true;
}

/* MulMatrix0(m0, m1, m2): m2 = m0 * m1, one column of m1 at a time; returns m2. */
bool nc_psx2_mul_matrix0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    for (unsigned i = 0; i < 5; i++)
        load_word(c, 8 + i, R(4) + 4 * i);
    for (unsigned i = 0; i < 5; i++)
        ctc2(c, 8 + i, (int)i);
    /* Column 0. */
    load_half(c, 8, R(5));
    load_word(c, 9, R(5) + 4);
    load_word(c, 10, R(5) + 0xc);
    set_reg(c, 1, 0xffff0000);
    set_reg(c, 9, R(9) & R(1));
    set_reg(c, 8, R(8) | R(9));
    mtc2(c, 8, 0);
    mtc2(c, 10, 1);
    guest_nop(c);
    cop2(c, GTE_MVMVA_RT_V0_NO_TR);
    /* Column 1. */
    load_half(c, 8, R(5) + 2);
    load_word(c, 9, R(5) + 8);
    load_signed_half(c, 10, R(5) + 0xe);
    set_reg(c, 9, R(9) << 16);
    set_reg(c, 8, R(8) | R(9));
    mfc2(c, 11, 9);
    mfc2(c, 12, 10);
    mfc2(c, 13, 11);
    mtc2(c, 8, 0);
    mtc2(c, 10, 1);
    guest_nop(c);
    cop2(c, GTE_MVMVA_RT_V0_NO_TR);
    /* Column 2. */
    load_half(c, 8, R(5) + 4);
    load_word(c, 9, R(5) + 8);
    load_word(c, 10, R(5) + 0x10);
    set_reg(c, 1, 0xffff0000);
    set_reg(c, 9, R(9) & R(1));
    set_reg(c, 8, R(8) | R(9));
    mfc2(c, 14, 9);
    mfc2(c, 15, 10);
    mfc2(c, 24, 11);
    mtc2(c, 8, 0);
    mtc2(c, 10, 1);
    guest_nop(c);
    cop2(c, GTE_MVMVA_RT_V0_NO_TR);
    /* Pack the 3x3 result. */
    set_reg(c, 11, R(11) & 0xffff);
    set_reg(c, 14, R(14) << 16);
    set_reg(c, 14, R(14) | R(11));
    store_word(c, R(6), R(14));
    set_reg(c, 13, R(13) & 0xffff);
    set_reg(c, 24, R(24) << 16);
    set_reg(c, 24, R(24) | R(13));
    store_word(c, R(6) + 0xc, R(24));
    mfc2(c, 8, 9);
    mfc2(c, 9, 10);
    set_reg(c, 8, R(8) & 0xffff);
    set_reg(c, 12, R(12) << 16);
    set_reg(c, 8, R(8) | R(12));
    store_word(c, R(6) + 4, R(8));
    set_reg(c, 15, R(15) & 0xffff);
    set_reg(c, 9, R(9) << 16);
    set_reg(c, 9, R(9) | R(15));
    store_word(c, R(6) + 8, R(9));
    swc2(c, 11, R(6) + 0x10);
    set_reg(c, 2, R(6));
    guest_return(c);
    return true;
}

/* ScaleMatrixL(m, v): scale each column of m by v (4.12 fixed point); returns m. */

/* t1 = the low element of t0 sign-extended, times `scale` (andi, sll, sra, multu). */
static void scale_low(CPUState *c, unsigned scale) {
    set_reg(c, 9, R(8) & 0xffff);
    set_reg(c, 9, R(9) << 16);
    set_reg(c, 9, sra(R(9), 16));
    multu(c, 9, scale);
}

/* t1 = the scaled low element; then the high element (in t2) times `scale`, packed with it
 * into the word at m + offset. */
static void scale_pack(CPUState *c, unsigned scale, u32 offset) {
    set_reg(c, 9, c->lo);
    set_reg(c, 9, sra(R(9), 12));
    set_reg(c, 9, R(9) & 0xffff);
    multu(c, 10, scale);
    set_reg(c, 10, c->lo);
    set_reg(c, 10, sra(R(10), 12));
    set_reg(c, 10, R(10) << 16);
    set_reg(c, 9, R(9) | R(10));
    store_word(c, R(4) + offset, R(9));
}

bool nc_psx2_scale_matrix_l(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, 8, R(4));
    load_word(c, 11, R(5));
    scale_low(c, 11);
    set_reg(c, 10, sra(R(8), 16));
    load_word(c, 12, R(5) + 4);
    load_word(c, 13, R(5) + 8);
    load_word(c, 8, R(4) + 4);
    set_reg(c, 2, R(4));
    scale_pack(c, 11, 0);
    /* Words 1-3: element pairs scaled by (v0, v1), (v1, v1), (v2, v2). */
    static const struct {
        u8 low, high, offset;
    } pairs[] = {{11, 12, 4}, {12, 12, 8}, {13, 13, 0xc}};
    for (unsigned i = 0; i < 3; i++) {
        scale_low(c, pairs[i].low);
        set_reg(c, 10, sra(R(8), 16));
        load_word(c, 8, R(4) + pairs[i].offset + 4);
        scale_pack(c, pairs[i].high, pairs[i].offset);
    }
    /* The last element, scaled by v2. */
    scale_low(c, 13);
    set_reg(c, 9, c->lo);
    set_reg(c, 9, sra(R(9), 12));
    MEM_W32(R(4) + 0x10, R(9)); /* the return's delay slot */
    guest_return(c);
    return true;
}

/* TransposeMatrix(m0, m1): m1 = the transpose of m0's 3x3 part; returns m1. */
bool nc_psx2_transpose_matrix(CPUState *c) {
    if (c->budget <= 0)
        return false;
    /* (source offset, register) in load order; each store follows the next load. */
    static const u8 order[9] = {0x0, 0x6, 0xc, 0x2, 0x8, 0xe, 0x4, 0xa, 0x10};
    static const u8 regs[9] = {9, 10, 9, 11, 10, 9, 11, 10, 9};
    for (unsigned i = 0; i < 9; i++) {
        load_signed_half(c, regs[i], R(4) + order[i]);
        if (i == 0) {
            set_reg(c, 2, R(5));
            store_half(c, R(5), R(9));
        } else if (i >= 2) {
            store_half(c, R(5) + 2 * (i - 1), R(regs[i - 1]));
        }
    }
    MEM_W16(R(5) + 0x10, (u16)R(9)); /* the return's delay slot */
    guest_return(c);
    return true;
}

/* --- RotMatrix --------------------------------------------------------------------------- */

/* t9 = the rcossin_tbl entry at index reg: the packed sin (low) and cos (high) halves. */
static void rcossin_load(CPUState *c, unsigned reg) {
    set_reg(c, 24, R(reg) << 2);
    set_reg(c, 25, guest_hi(RCOSSIN_TABLE));
    set_reg(c, 25, R(25) + R(24));
    load_word(c, 25, R(25) + (u32)(s32)(s16)(RCOSSIN_TABLE & 0xffff));
    guest_nop(c);
}

/* bgez t7 (andi t9, t7, 0xfff in its delay slot) and the negative path's negu t7 and second
 * bgez (andi t7, t7, 0xfff), which reaches the next instruction either way. */
static bool angle_is_negative(CPUState *c) {
    const bool positive = (s32)R(15) >= 0;
    R(25) = R(15) & 0xfff;
    return !guest_branch(c, positive);
}

static void negate_angle(CPUState *c) {
    set_reg(c, 15, -R(15));
    R(15) &= 0xfff;
    guest_branch(c, true);
}

/* The table entry's sin, negated for a negative angle, into sin_reg (by way of tmp) and its
 * cos into cos_reg; a negative angle also stores the negation in neg_reg instead. Each path
 * ends where the original's does: the negative one by a jump with the cos in its delay slot. */
static void angle_entry(CPUState *c, bool negative, unsigned sin_reg, unsigned neg_reg,
                        unsigned cos_reg) {
    if (negative) {
        negate_angle(c);
        rcossin_load(c, 15);
        set_reg(c, sin_reg, R(25) << 16);
        set_reg(c, sin_reg, sra(R(sin_reg), 16));
        set_reg(c, neg_reg, -R(sin_reg));
        R(cos_reg) = sra(R(25), 16);
        guest_branch(c, true);
    } else {
        rcossin_load(c, 25);
    }
}

bool nc_psx2_rot_matrix(CPUState *c) {
    if (c->budget <= 0)
        return false;
    /* X: t3 = sin, t0 = cos. */
    load_signed_half(c, 15, R(4));
    set_reg(c, 2, R(5));
    bool negative = angle_is_negative(c);
    angle_entry(c, negative, 24, 11, 8);
    if (!negative) {
        set_reg(c, 24, R(25) << 16);
        set_reg(c, 11, sra(R(24), 16));
        set_reg(c, 8, sra(R(25), 16));
    }
    /* Y: t6 = sin, t4 = -sin, t1 = cos. */
    load_signed_half(c, 15, R(4) + 2);
    guest_nop(c);
    negative = angle_is_negative(c);
    angle_entry(c, negative, 12, 14, 9);
    if (!negative) {
        set_reg(c, 14, R(25) << 16);
        set_reg(c, 14, sra(R(14), 16));
        set_reg(c, 12, -R(14));
        set_reg(c, 9, sra(R(25), 16));
    }
    /* Z, interleaved with the first products: t5 = sin, t2 = cos. */
    multu(c, 9, 11);
    load_signed_half(c, 15, R(4) + 4);
    store_half(c, R(5) + 4, R(14));
    set_reg(c, 24, c->lo);
    set_reg(c, 25, -R(24));
    set_reg(c, 14, sra(R(25), 12));
    multu(c, 9, 8);
    store_half(c, R(5) + 0xa, R(14));
    negative = angle_is_negative(c);
    set_reg(c, negative ? 24 : 15, c->lo);
    set_reg(c, 14, sra(R(negative ? 24 : 15), 12));
    store_half(c, R(5) + 0x10, R(14));
    angle_entry(c, negative, 24, 13, 10);
    if (!negative) {
        set_reg(c, 24, R(25) << 16);
        set_reg(c, 13, sra(R(24), 16));
        set_reg(c, 10, sra(R(25), 16));
    }
    /* The remaining elements. */
    multu(c, 10, 9);
    guest_nop(c);
    guest_nop(c);
    set_reg(c, 15, c->lo);
    set_reg(c, 14, sra(R(15), 12));
    store_half(c, R(5), R(14));
    multu(c, 13, 9);
    guest_nop(c);
    guest_nop(c);
    set_reg(c, 15, c->lo);
    set_reg(c, 14, -R(15));
    set_reg(c, 15, sra(R(14), 12));
    multu(c, 10, 12);
    store_half(c, R(5) + 2, R(15));
    guest_nop(c);
    set_reg(c, 15, c->lo);
    set_reg(c, 24, sra(R(15), 12));
    guest_nop(c);
    /* (t8 * a, t5 * b) summed or subtracted into m + offset, with the t8 product's partner
     * starting the next pair. */
    multu(c, 24, 11);
    guest_nop(c);
    guest_nop(c);
    set_reg(c, 15, c->lo);
    set_reg(c, 14, sra(R(15), 12));
    guest_nop(c);
    multu(c, 13, 8);
    guest_nop(c);
    guest_nop(c);
    set_reg(c, 15, c->lo);
    set_reg(c, 25, sra(R(15), 12));
    set_reg(c, 15, R(25) - R(14));
    multu(c, 24, 8);
    store_half(c, R(5) + 6, R(15));
    guest_nop(c);
    set_reg(c, 14, c->lo);
    set_reg(c, 15, sra(R(14), 12));
    guest_nop(c);
    multu(c, 13, 11);
    guest_nop(c);
    guest_nop(c);
    set_reg(c, 14, c->lo);
    set_reg(c, 25, sra(R(14), 12));
    set_reg(c, 14, R(25) + R(15));
    multu(c, 13, 12);
    store_half(c, R(5) + 0xc, R(14));
    guest_nop(c);
    set_reg(c, 15, c->lo);
    set_reg(c, 24, sra(R(15), 12));
    guest_nop(c);
    multu(c, 24, 11);
    guest_nop(c);
    guest_nop(c);
    set_reg(c, 15, c->lo);
    set_reg(c, 14, sra(R(15), 12));
    guest_nop(c);
    multu(c, 10, 8);
    guest_nop(c);
    guest_nop(c);
    set_reg(c, 15, c->lo);
    set_reg(c, 25, sra(R(15), 12));
    set_reg(c, 15, R(25) + R(14));
    multu(c, 24, 8);
    store_half(c, R(5) + 8, R(15));
    guest_nop(c);
    set_reg(c, 14, c->lo);
    set_reg(c, 15, sra(R(14), 12));
    guest_nop(c);
    multu(c, 10, 11);
    guest_nop(c);
    guest_nop(c);
    set_reg(c, 14, c->lo);
    set_reg(c, 25, sra(R(14), 12));
    set_reg(c, 14, R(25) - R(15));
    store_half(c, R(5) + 0xe, R(14));
    guest_return(c);
    return true;
}

/* --- perspective and clipping ------------------------------------------------------------ */

/* Load three vectors and run rtpt (RotTransPers3, RotTransPers4, RotAverageNclip3/4). */
static void transform_three(CPUState *c) {
    for (unsigned i = 0; i < 3; i++) {
        lwc2(c, 2 * (int)i, R(4 + i));
        lwc2(c, 2 * (int)i + 1, R(4 + i) + 4);
    }
    guest_nop(c);
    cop2(c, GTE_RTPT);
}

/* RotTransPers(v, sxy, p, flag): returns OTZ (SZ3 / 4). */
bool nc_psx2_rot_trans_pers(CPUState *c) {
    if (c->budget <= 0)
        return false;
    lwc2(c, 0, R(4));
    lwc2(c, 1, R(4) + 4);
    guest_nop(c);
    cop2(c, GTE_RTPS);
    swc2(c, 14, R(5));
    swc2(c, 8, R(6));
    cfc2(c, 3, 31);
    mfc2(c, 2, 19);
    store_word(c, R(7), R(3));
    R(2) = sra(R(2), 2); /* the return's delay slot */
    guest_return(c);
    return true;
}

bool nc_psx2_rot_trans_pers3(CPUState *c) {
    if (c->budget <= 0)
        return false;
    transform_three(c);
    for (unsigned i = 0; i < 4; i++)
        load_word(c, 8 + i, R(29) + 0x10 + 4 * i);
    swc2(c, 12, R(7));
    swc2(c, 13, R(8));
    swc2(c, 14, R(9));
    swc2(c, 8, R(10));
    cfc2(c, 3, 31);
    mfc2(c, 2, 19);
    store_word(c, R(11), R(3));
    R(2) = sra(R(2), 2);
    guest_return(c);
    return true;
}

/* RotTrans(v0, v1, flag): v1 = rotation * v0 + translation. */
bool nc_psx2_rot_trans(CPUState *c) {
    if (c->budget <= 0)
        return false;
    lwc2(c, 0, R(4));
    lwc2(c, 1, R(4) + 4);
    guest_nop(c);
    cop2(c, GTE_MVMVA_RT_V0);
    for (unsigned i = 0; i < 3; i++)
        swc2(c, 25 + (int)i, R(5) + 4 * i);
    cfc2(c, 2, 31);
    MEM_W32(R(6), R(2)); /* the return's delay slot */
    guest_return(c);
    return true;
}

/* NormalClip(sxy0, sxy1, sxy2): the outer product of the three screen points. */
bool nc_psx2_normal_clip(CPUState *c) {
    if (c->budget <= 0)
        return false;
    mtc2(c, 4, 12);
    mtc2(c, 6, 14);
    mtc2(c, 5, 13);
    guest_nop(c);
    guest_nop(c);
    cop2(c, GTE_NCLIP);
    mfc2(c, 2, 24);
    guest_return(c);
    return true;
}

bool nc_psx2_rot_trans_pers4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    transform_three(c);
    for (unsigned i = 0; i < 3; i++)
        load_word(c, 8 + i, R(29) + 0x10 + 4 * i);
    swc2(c, 12, R(8));
    swc2(c, 13, R(9));
    swc2(c, 14, R(10));
    cfc2(c, 3, 31);
    lwc2(c, 0, R(7));
    lwc2(c, 1, R(7) + 4);
    guest_nop(c);
    cop2(c, GTE_RTPS);
    for (unsigned i = 0; i < 3; i++)
        load_word(c, 8 + i, R(29) + 0x1c + 4 * i);
    swc2(c, 14, R(8));
    swc2(c, 8, R(9));
    cfc2(c, 8, 31);
    mfc2(c, 2, 19);
    set_reg(c, 8, R(8) | R(3));
    store_word(c, R(10), R(8));
    R(2) = sra(R(2), 2);
    guest_return(c);
    return true;
}

/* The flag (read into flag_reg) stored through the stack argument at flag_offset, then the
 * outer product; v0 is it, and the next three stack arguments are in t0-t2. Returns whether
 * the face is front-facing; a culled face has already returned. */
static bool average_nclip_front(CPUState *c, unsigned flag_reg, u32 flag_offset) {
    transform_three(c);
    load_word(c, 8, R(29) + flag_offset);
    cfc2(c, flag_reg, 31);
    guest_nop(c);
    store_word(c, R(8), R(flag_reg));
    cop2(c, GTE_NCLIP);
    for (unsigned i = 0; i < 3; i++)
        load_word(c, 8 + i, R(29) + 0x10 + 4 * i);
    mfc2(c, 2, 24);
    guest_nop(c);
    if (guest_branch(c, (s32)R(2) > 0))
        return true;
    guest_branch(c, true);
    guest_return(c);
    return false;
}

/* RotAverageNclip3(v0, v1, v2, sxy0, sxy1, sxy2, p, otz, flag): the outer product; when the
 * face is front-facing, also the screen points, depth cue and average Z. */
bool nc_psx2_rot_average_nclip3(CPUState *c) {
    if (c->budget <= 0)
        return false;
    if (!average_nclip_front(c, 9, 0x20))
        return true;
    swc2(c, 12, R(7));
    swc2(c, 13, R(8));
    swc2(c, 14, R(9));
    swc2(c, 8, R(10));
    guest_nop(c);
    cop2(c, GTE_AVSZ3);
    load_word(c, 9, R(29) + 0x1c);
    mfc2(c, 8, 7);
    guest_nop(c);
    store_word(c, R(9), R(8));
    guest_return(c);
    return true;
}

bool nc_psx2_rot_average_nclip4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    if (!average_nclip_front(c, 3, 0x28))
        return true;
    swc2(c, 12, R(8));
    swc2(c, 13, R(9));
    swc2(c, 14, R(10));
    lwc2(c, 0, R(7));
    lwc2(c, 1, R(7) + 4);
    guest_nop(c);
    cop2(c, GTE_RTPS);
    load_word(c, 8, R(29) + 0x1c);
    load_word(c, 9, R(29) + 0x20);
    load_word(c, 10, R(29) + 0x28);
    swc2(c, 14, R(8));
    cfc2(c, 11, 31);
    swc2(c, 8, R(9));
    set_reg(c, 11, R(11) | R(3));
    store_word(c, R(10), R(11));
    cop2(c, GTE_AVSZ4);
    load_word(c, 9, R(29) + 0x24);
    mfc2(c, 8, 7);
    guest_nop(c);
    store_word(c, R(9), R(8));
    guest_return(c);
    return true;
}

bool nc_psx2_read_sz_fifo3(CPUState *c) {
    if (c->budget <= 0)
        return false;
    for (unsigned i = 0; i < 3; i++)
        swc2(c, 17 + (int)i, R(4 + i));
    guest_return(c);
    return true;
}

bool nc_psx2_read_sz_fifo4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    for (unsigned i = 0; i < 4; i++)
        swc2(c, 16 + (int)i, R(4 + i));
    guest_return(c);
    return true;
}

/* --- SquareRoot0 ------------------------------------------------------------------------- */

/* SquareRoot0(a): the integer square root through the leading-zero counter and a table of
 * mantissa roots. */
bool nc_psx2_square_root0(CPUState *c) {
    if (c->budget <= 0)
        return false;
    mtc2(c, 4, 30);
    guest_nop(c);
    guest_nop(c);
    mfc2(c, 2, 31);
    set_reg(c, 1, 0x20);
    if (guest_branch(c, R(2) == R(1))) {
        R(2) = 0; /* the return's delay slot */
        guest_return(c);
        return true;
    }
    set_reg(c, 8, R(2) & 1);
    set_reg(c, 10, 0xfffffffe);
    set_reg(c, 10, R(2) & R(10));
    set_reg(c, 9, 0x1f);
    set_reg(c, 9, R(9) - R(10));
    set_reg(c, 9, sra(R(9), 1));
    set_reg(c, 11, R(10) - 0x18);
    if (!guest_branch(c, (s32)R(11) < 0)) {
        set_reg(c, 12, R(4) << (R(11) & 31));
        R(11) = 0x18; /* the jump's delay slot */
        guest_branch(c, true);
    } else {
        set_reg(c, 11, 0x18);
        set_reg(c, 11, R(11) - R(10));
        set_reg(c, 12, sra(R(4), R(11) & 31));
    }
    set_reg(c, 12, R(12) - 0x40);
    set_reg(c, 12, R(12) << 1);
    set_reg(c, 13, guest_hi(SQRT_TABLE));
    set_reg(c, 13, R(13) + R(12));
    load_signed_half(c, 13, R(13) + (u32)(s32)(s16)(SQRT_TABLE & 0xffff));
    guest_nop(c);
    set_reg(c, 13, R(13) << (R(9) & 31));
    set_reg(c, 2, R(13) >> 12);
    guest_return(c);
    return true;
}

/* --- subdivision ------------------------------------------------------------------------- */

/* RCpolyGT3 and RCpolyGT4 set up the recursion depth and work area, then fall through into
 * RCpolyGT3A / RCpolyGT4A. */
bool nc_psx2_rc_poly_gt3(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 7, R(5) + 0x60);
    set_reg(c, 6, 0);
    nc_call(c, RC_POLY_GT3A);
    return true;
}

bool nc_psx2_rc_poly_gt4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 7, R(5) + 0x78);
    set_reg(c, 6, 0);
    nc_call(c, RC_POLY_GT4A);
    return true;
}

/* --- _patch_gte -------------------------------------------------------------------------- */

bool nc_psx2_patch_gte(CPUState *c) {
    static const GtePatchLayout layout = {
        .entry = 0x8007b944,
        .saved_ra = 0x8008eff8,
        .code = 0x8007b9ac,
        .code_end = 0x8007b9e4,
        .enter_critical = 0x80073d8c,
        .exit_critical = 0x80073d9c,
        .flush_cache = 0x80073fc4,
    };
    return gte_patch(c, &layout);
}

/* --- DivideGT3 / DivideGT4 --------------------------------------------------------------- */

static inline void guest_op(CPUState *c) {
    NC_POLL(c, NC_INSN_CYCLES);
}

/* Two words copied through registers a and b with lwl/lwr and swl/swr (unaligned SVECTORs). */
static void copy_unaligned(CPUState *c, unsigned a, unsigned b, u32 source, u32 dest) {
    R(a) = nc_lwl(c, source + 3, R(a));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(a) = nc_lwr(c, source, R(a));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(b) = nc_lwl(c, source + 7, R(b));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(b) = nc_lwr(c, source + 4, R(b));
    NC_POLL(c, NC_LOAD_CYCLES);
    nc_swl(c, dest + 3, R(a));
    guest_op(c);
    nc_swr(c, dest, R(a));
    guest_op(c);
    nc_swl(c, dest + 7, R(b));
    guest_op(c);
    nc_swr(c, dest + 4, R(b));
    guest_op(c);
}

/* Save s0-s7 except the ones the routine loads early, fp and ra. */
static void divide_save(CPUState *c, u32 base) {
    store_word(c, R(29) + base + 0x24, R(31));
    store_word(c, R(29) + base + 0x20, R(30));
    for (unsigned reg = 23; reg >= 18; reg--)
        if (reg != 19)
            store_word(c, R(29) + base + 4 * (reg - 16), R(reg));
}

static void divide_restore(CPUState *c, u32 base, u32 frame) {
    load_word(c, 31, R(29) + base + 0x24);
    load_word(c, 30, R(29) + base + 0x20);
    for (unsigned reg = 23; reg >= 16; reg--)
        load_word(c, reg, R(29) + base + 4 * (reg - 16));
    set_reg(c, 29, R(29) + frame);
    guest_return(c);
}

/* The texture, color and coordinate fields DivideGT3/4 copy into the work area at s0 before
 * the subdivision. */
static void divide_copy_attributes(CPUState *c) {
    store_word(c, R(16) + 0x14, R(21));
    R(2) = nc_lwl(c, R(22) + 3, R(2));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(2) = nc_lwr(c, R(22), R(2));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    nc_swl(c, R(16) + 0x13, R(2));
    guest_op(c);
    nc_swr(c, R(16) + 0x10, R(2));
    guest_op(c);
    load_half(c, 2, R(19) + 2);
    guest_nop(c);
    store_half(c, R(16) + 0xc, R(2));
    load_half(c, 2, R(20) + 2);
    guest_nop(c);
    store_half(c, R(16) + 0xe, R(2));
    const struct {
        unsigned reg;
        u32 offset;
    } words[] = {{19, 0x20}, {20, 0x38}, {23, 0x50}};
    for (unsigned i = 0; i < 3; i++) {
        load_word(c, 2, R(words[i].reg));
        guest_nop(c);
        store_word(c, R(16) + words[i].offset, R(2));
    }
}

/* DivideGT3(v0, v1, v2, uv0, uv1, uv2, rgb0, rgb1, rgb2, ot, s, ndiv?, ...): transform and
 * clip a textured, gouraud-shaded triangle and hand the front-facing ones to RCpolyGT3A. */
bool nc_psx2_divide_gt3(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 0x60);
    store_word(c, R(29) + 0x38, R(16));
    load_word(c, 16, R(29) + 0x8c);
    store_word(c, R(29) + 0x3c, R(17));
    load_word(c, 17, R(29) + 0x84);
    store_word(c, R(29) + 0x44, R(19));
    set_reg(c, 19, R(7));
    divide_save(c, 0x38);
    set_reg(c, 7, R(16) + 0x18);
    set_reg(c, 3, R(16) + 0x30);
    set_reg(c, 2, R(16) + 0x48);
    store_word(c, R(16) + 0xa8, R(7));
    store_word(c, R(16) + 0xac, R(3));
    store_word(c, R(16) + 0xb0, R(2));
    load_word(c, 20, R(29) + 0x70);
    load_word(c, 23, R(29) + 0x74);
    load_word(c, 22, R(29) + 0x78);
    load_word(c, 30, R(29) + 0x7c);
    load_word(c, 21, R(29) + 0x88);
    copy_unaligned(c, 8, 9, R(4), R(16) + 0x18);
    copy_unaligned(c, 4, 8, R(5), R(16) + 0x30);
    copy_unaligned(c, 4, 5, R(6), R(16) + 0x48);
    set_reg(c, 4, R(7));
    set_reg(c, 5, R(3));
    set_reg(c, 6, R(2));
    set_reg(c, 7, R(16) + 0x28);
    static const u8 slots[][2] = {{0x40, 0x10}, {0x58, 0x14}};
    for (unsigned i = 0; i < 2; i++) {
        set_reg(c, 2, R(16) + slots[i][0]);
        store_word(c, R(29) + slots[i][1], R(2));
    }
    for (u32 slot = 0x18; slot <= 0x1c; slot += 4) {
        set_reg(c, 2, R(29) + slot + 0x10);
        store_word(c, R(29) + slot, R(2));
    }
    set_reg(c, 2, R(29) + 0x30);
    set_reg(c, 18, R(16) + 0x60);
    MEM_W32(R(29) + 0x20, R(2));
    guest_call(c, ROT_AVERAGE_NCLIP3, DIVIDE_GT3 + 0x104);
    const bool culled = (s32)R(2) <= 0;
    R(4) = R(16) + 0x2c;
    if (!guest_branch(c, culled)) {
        set_reg(c, 5, R(16) + 0x44);
        R(6) = R(16) + 0x5c;
        guest_call(c, READ_SZ_FIFO3, DIVIDE_GT3 + 0x118);
        divide_copy_attributes(c);
        load_word(c, 2, R(22));
        set_reg(c, 5, R(16));
        store_word(c, R(5) + 0x24, R(2));
        load_word(c, 2, R(30));
        set_reg(c, 4, R(17));
        store_word(c, R(5) + 0x3c, R(2));
        load_word(c, 8, R(29) + 0x80);
        set_reg(c, 6, 0);
        load_word(c, 2, R(8));
        set_reg(c, 7, R(18));
        MEM_W32(R(5) + 0x54, R(2));
        guest_call(c, RC_POLY_GT3A, DIVIDE_GT3 + 0x19c);
        set_reg(c, 17, R(2));
    }
    set_reg(c, 2, R(17));
    divide_restore(c, 0x38, 0x60);
    return true;
}

bool nc_psx2_divide_gt4(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 0x68);
    store_word(c, R(29) + 0x40, R(16));
    load_word(c, 16, R(29) + 0xa0);
    store_word(c, R(29) + 0x44, R(17));
    load_word(c, 17, R(29) + 0x98);
    store_word(c, R(29) + 0x64, R(31));
    store_word(c, R(29) + 0x60, R(30));
    for (unsigned reg = 23; reg >= 18; reg--)
        store_word(c, R(29) + 0x40 + 4 * (reg - 16), R(reg));
    set_reg(c, 9, R(16) + 0x18);
    set_reg(c, 8, R(16) + 0x30);
    set_reg(c, 3, R(16) + 0x48);
    set_reg(c, 2, R(16) + 0x60);
    store_word(c, R(16) + 0xf0, R(9));
    store_word(c, R(16) + 0xf4, R(8));
    store_word(c, R(16) + 0xf8, R(3));
    store_word(c, R(16) + 0xfc, R(2));
    load_word(c, 19, R(29) + 0x78);
    load_word(c, 20, R(29) + 0x7c);
    load_word(c, 23, R(29) + 0x80);
    load_word(c, 30, R(29) + 0x84);
    load_word(c, 22, R(29) + 0x88);
    load_word(c, 21, R(29) + 0x9c);
    copy_unaligned(c, 10, 11, R(4), R(16) + 0x18);
    copy_unaligned(c, 4, 10, R(5), R(16) + 0x30);
    copy_unaligned(c, 4, 5, R(6), R(16) + 0x48);
    copy_unaligned(c, 4, 5, R(7), R(16) + 0x60);
    set_reg(c, 4, R(9));
    set_reg(c, 5, R(8));
    set_reg(c, 6, R(3));
    set_reg(c, 7, R(2));
    static const u8 slots[][2] = {{0x28, 0x10}, {0x40, 0x14}, {0x58, 0x18}, {0x70, 0x1c}};
    for (unsigned i = 0; i < 4; i++) {
        set_reg(c, 2, R(16) + slots[i][0]);
        store_word(c, R(29) + slots[i][1], R(2));
    }
    for (u32 slot = 0x20; slot <= 0x24; slot += 4) {
        set_reg(c, 2, R(29) + slot + 0x10);
        store_word(c, R(29) + slot, R(2));
    }
    set_reg(c, 2, R(29) + 0x38);
    set_reg(c, 18, R(16) + 0x78);
    MEM_W32(R(29) + 0x28, R(2));
    guest_call(c, ROT_AVERAGE_NCLIP4, DIVIDE_GT4 + 0x13c);
    const bool culled = (s32)R(2) <= 0;
    R(4) = R(16) + 0x2c;
    if (!guest_branch(c, culled)) {
        set_reg(c, 5, R(16) + 0x44);
        set_reg(c, 6, R(16) + 0x5c);
        R(7) = R(16) + 0x74;
        guest_call(c, READ_SZ_FIFO4, DIVIDE_GT4 + 0x154);
        divide_copy_attributes(c);
        load_word(c, 2, R(30));
        guest_nop(c);
        store_word(c, R(16) + 0x68, R(2));
        load_word(c, 2, R(22));
        guest_nop(c);
        store_word(c, R(16) + 0x24, R(2));
        load_word(c, 10, R(29) + 0x8c);
        guest_nop(c);
        load_word(c, 2, R(10));
        set_reg(c, 5, R(16));
        store_word(c, R(5) + 0x3c, R(2));
        load_word(c, 10, R(29) + 0x90);
        guest_nop(c);
        load_word(c, 2, R(10));
        set_reg(c, 4, R(17));
        store_word(c, R(5) + 0x54, R(2));
        load_word(c, 10, R(29) + 0x94);
        set_reg(c, 6, 0);
        load_word(c, 2, R(10));
        set_reg(c, 7, R(18));
        MEM_W32(R(5) + 0x6c, R(2));
        guest_call(c, RC_POLY_GT4A, DIVIDE_GT4 + 0x200);
        set_reg(c, 17, R(2));
    }
    set_reg(c, 2, R(17));
    divide_restore(c, 0x40, 0x68);
    return true;
}
