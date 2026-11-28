/* PSX2.EXE (the game): Psy-Q libgte. Most routines are short leaves without loops or calls:
 * each checks that its longest path fits in the budget, so no poll can fire inside it, then
 * runs the original instructions in order and charges what the path taken costs (one cycle an
 * instruction, NC_LOAD_CYCLES a load). */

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

/* Charge a leaf's cost once the budget check has ruled out any poll. */
static inline bool leaf_done(CPUState *c, int cost) {
    c->budget -= cost;
    return true;
}

/* --- matrix and vector registers --------------------------------------------------------- */

/* Five words from a0 into five consecutive GTE control registers (SetRotMatrix and friends). */
static bool load_matrix(CPUState *c, int first) {
    if (c->budget <= 22)
        return false;
    for (unsigned i = 0; i < 5; i++)
        R(8 + i) = MEM_R32(R(4) + 4 * i);
    for (unsigned i = 0; i < 5; i++)
        gte_write_ctrl(c, first + (int)i, R(8 + i));
    return leaf_done(c, 5 * NC_LOAD_CYCLES + 5 + 2);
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
    if (c->budget <= 14)
        return false;
    for (unsigned i = 0; i < 3; i++)
        R(8 + i) = MEM_R32(R(4) + 0x14 + 4 * i);
    for (unsigned i = 0; i < 3; i++)
        gte_write_ctrl(c, 5 + (int)i, R(8 + i));
    return leaf_done(c, 14);
}

/* SetFarColor(r, g, b): the far color in 12.4 fixed point. */
bool nc_psx2_set_far_color(CPUState *c) {
    if (c->budget <= 8)
        return false;
    for (unsigned i = 0; i < 3; i++)
        R(4 + i) <<= 4;
    for (unsigned i = 0; i < 3; i++)
        gte_write_ctrl(c, 21 + (int)i, R(4 + i));
    return leaf_done(c, 8);
}

/* TransMatrix(m, v): copy the translation vector into the matrix; returns m. */
bool nc_psx2_trans_matrix(CPUState *c) {
    if (c->budget <= 15)
        return false;
    for (unsigned i = 0; i < 3; i++)
        R(8 + i) = MEM_R32(R(5) + 4 * i);
    for (unsigned i = 0; i < 3; i++)
        MEM_W32(R(4) + 0x14 + 4 * i, R(8 + i));
    R(2) = R(4);
    return leaf_done(c, 15);
}

/* ApplyMatrix(m, v, r): r = m * v (no translation); returns r. */
bool nc_psx2_apply_matrix(CPUState *c) {
    if (c->budget <= 34)
        return false;
    for (unsigned i = 0; i < 5; i++)
        R(8 + i) = MEM_R32(R(4) + 4 * i);
    for (unsigned i = 0; i < 5; i++)
        gte_write_ctrl(c, (int)i, R(8 + i));
    gte_write_data(c, 0, MEM_R32(R(5)));
    gte_write_data(c, 1, MEM_R32(R(5) + 4));
    gte_command(c, GTE_MVMVA_RT_V0_NO_TR);
    for (unsigned i = 0; i < 3; i++)
        MEM_W32(R(6) + 4 * i, gte_read_data(c, 25 + (int)i));
    R(2) = R(6);
    return leaf_done(c, 34);
}

/* MulMatrix0(m0, m1, m2): m2 = m0 * m1, one column of m1 at a time; returns m2. */
bool nc_psx2_mul_matrix0(CPUState *c) {
    if (c->budget <= 95)
        return false;
    for (unsigned i = 0; i < 5; i++)
        R(8 + i) = MEM_R32(R(4) + 4 * i);
    for (unsigned i = 0; i < 5; i++)
        gte_write_ctrl(c, (int)i, R(8 + i));
    const u32 m1 = R(5);
    /* Column 0. */
    R(8) = MEM_R16(m1);
    R(9) = MEM_R32(m1 + 4);
    R(10) = MEM_R32(m1 + 0xc);
    R(1) = 0xffff0000;
    R(9) &= R(1);
    R(8) |= R(9);
    gte_write_data(c, 0, R(8));
    gte_write_data(c, 1, R(10));
    gte_command(c, GTE_MVMVA_RT_V0_NO_TR);
    /* Column 1. */
    R(8) = MEM_R16(m1 + 2);
    R(9) = MEM_R32(m1 + 8);
    R(10) = (u32)(s32)(s16)MEM_R16(m1 + 0xe);
    R(9) <<= 16;
    R(8) |= R(9);
    R(11) = gte_read_data(c, 9);
    R(12) = gte_read_data(c, 10);
    R(13) = gte_read_data(c, 11);
    gte_write_data(c, 0, R(8));
    gte_write_data(c, 1, R(10));
    gte_command(c, GTE_MVMVA_RT_V0_NO_TR);
    /* Column 2. */
    R(8) = MEM_R16(m1 + 4);
    R(9) = MEM_R32(m1 + 8);
    R(10) = MEM_R32(m1 + 0x10);
    R(1) = 0xffff0000;
    R(9) &= R(1);
    R(8) |= R(9);
    R(14) = gte_read_data(c, 9);
    R(15) = gte_read_data(c, 10);
    R(24) = gte_read_data(c, 11);
    gte_write_data(c, 0, R(8));
    gte_write_data(c, 1, R(10));
    gte_command(c, GTE_MVMVA_RT_V0_NO_TR);
    /* Pack the 3x3 result. */
    const u32 m2 = R(6);
    R(11) &= 0xffff;
    R(14) = R(14) << 16 | R(11);
    MEM_W32(m2, R(14));
    R(13) &= 0xffff;
    R(24) = R(24) << 16 | R(13);
    MEM_W32(m2 + 0xc, R(24));
    R(8) = gte_read_data(c, 9);
    R(9) = gte_read_data(c, 10);
    R(8) &= 0xffff;
    R(12) <<= 16;
    R(8) |= R(12);
    MEM_W32(m2 + 4, R(8));
    R(15) &= 0xffff;
    R(9) = R(9) << 16 | R(15);
    MEM_W32(m2 + 8, R(9));
    MEM_W32(m2 + 0x10, gte_read_data(c, 11));
    R(2) = m2;
    return leaf_done(c, 95);
}

/* ScaleMatrixL(m, v): scale each column of m by v (4.12 fixed point); returns m. */
bool nc_psx2_scale_matrix_l(CPUState *c) {
    if (c->budget <= 89)
        return false;
    const u32 m = R(4), v = R(5);
    /* One halfword pair of m: t1 = low element * scale, t2 = high element * scale. */
    R(8) = MEM_R32(m);
    R(11) = MEM_R32(v);
    R(9) = sra((R(8) & 0xffff) << 16, 16);
    nc_multu(c, R(9), R(11));
    R(10) = sra(R(8), 16);
    R(12) = MEM_R32(v + 4);
    R(13) = MEM_R32(v + 8);
    R(8) = MEM_R32(m + 4);
    R(2) = m;
    R(9) = sra(c->lo, 12) & 0xffff;
    nc_multu(c, R(10), R(11));
    R(10) = sra(c->lo, 12) << 16;
    R(9) |= R(10);
    MEM_W32(m, R(9));
    /* Words 1-3: element pairs scaled by (v0, v1), (v1, v1), (v2, v2). */
    static const struct {
        u8 low, high, offset;
    } pairs[] = {{11, 12, 4}, {12, 12, 8}, {13, 13, 0xc}};
    for (unsigned i = 0; i < 3; i++) {
        R(9) = sra((R(8) & 0xffff) << 16, 16);
        nc_multu(c, R(9), R(pairs[i].low));
        R(10) = sra(R(8), 16);
        R(8) = MEM_R32(m + pairs[i].offset + 4);
        R(9) = sra(c->lo, 12) & 0xffff;
        nc_multu(c, R(10), R(pairs[i].high));
        R(10) = sra(c->lo, 12) << 16;
        R(9) |= R(10);
        MEM_W32(m + pairs[i].offset, R(9));
    }
    /* The last element, scaled by v2. */
    R(9) = sra((R(8) & 0xffff) << 16, 16);
    nc_multu(c, R(9), R(13));
    R(9) = sra(c->lo, 12);
    MEM_W32(m + 0x10, R(9));
    return leaf_done(c, 89);
}

/* TransposeMatrix(m0, m1): m1 = the transpose of m0's 3x3 part; returns m1. */
bool nc_psx2_transpose_matrix(CPUState *c) {
    if (c->budget <= 38)
        return false;
    const u32 m0 = R(4), m1 = R(5);
    /* (source offset, register) in load order; each store follows the next load. */
    static const u8 order[9] = {0x0, 0x6, 0xc, 0x2, 0x8, 0xe, 0x4, 0xa, 0x10};
    static const u8 regs[9] = {9, 10, 9, 11, 10, 9, 11, 10, 9};
    R(2) = m1;
    for (unsigned i = 0; i < 9; i++) {
        R(regs[i]) = (u32)(s32)(s16)MEM_R16(m0 + order[i]);
        if (i == 0)
            MEM_W16(m1, (u16)R(9));
        else if (i >= 2)
            MEM_W16(m1 + 2 * (i - 1), (u16)R(regs[i - 1]));
    }
    MEM_W16(m1 + 0x10, (u16)R(9));
    return leaf_done(c, 38);
}

/* --- RotMatrix --------------------------------------------------------------------------- */

/* The rcossin_tbl entry for the angle in t7, as RotMatrix looks it up: the packed sin (low)
 * and cos (high) halves, left in t9. `negative` reports the sign of the angle and `cost`
 * accumulates the instructions. */
static u32 rcossin_entry(CPUState *c, bool *negative, int *cost) {
    *negative = (s32)R(15) < 0;
    R(25) = R(15) & 0xfff; /* bgez delay slot */
    *cost += 2;
    if (*negative) {
        R(15) = (u32) - (s32)R(15);
        R(15) &= 0xfff;
        R(24) = R(15) << 2;
        *cost += 3 + 1;
    } else {
        R(24) = R(25) << 2;
        *cost += 1;
    }
    R(25) = 0x80090000 + R(24);
    R(25) = MEM_R32(R(25) + (u32)(s32)(s16)(RCOSSIN_TABLE & 0xffff));
    *cost += 2 + NC_LOAD_CYCLES + 1;
    return R(25);
}

bool nc_psx2_rot_matrix(CPUState *c) {
    if (c->budget <= 147)
        return false;
    int k = 0;
    const u32 r = R(4), m = R(5);
    bool negative;
    /* X: t3 = sin, t0 = cos. */
    R(15) = (u32)(s32)(s16)MEM_R16(r);
    R(2) = m;
    k += NC_LOAD_CYCLES + 1;
    u32 e = rcossin_entry(c, &negative, &k);
    R(24) = e << 16;
    if (negative) {
        R(24) = sra(R(24), 16);
        R(11) = (u32) - (s32)R(24);
        k += 5; /* sll, sra, negu, j, sra */
    } else {
        R(11) = sra(R(24), 16);
        k += 3;
    }
    R(8) = sra(e, 16);
    /* Y: t6 = sin, t4 = -sin, t1 = cos. */
    R(15) = (u32)(s32)(s16)MEM_R16(r + 2);
    k += NC_LOAD_CYCLES + 1;
    e = rcossin_entry(c, &negative, &k);
    if (negative) {
        R(12) = sra(e << 16, 16);
        R(14) = (u32) - (s32)R(12);
    } else {
        R(14) = sra(e << 16, 16);
        R(12) = (u32) - (s32)R(14);
    }
    R(9) = sra(e, 16);
    k += negative ? 5 : 4;
    /* Z, interleaved with the first products. */
    nc_multu(c, R(9), R(11));
    R(15) = (u32)(s32)(s16)MEM_R16(r + 4);
    MEM_W16(m + 4, (u16)R(14));
    R(24) = c->lo;
    R(25) = (u32) - (s32)R(24);
    R(14) = sra(R(25), 12);
    nc_multu(c, R(9), R(8));
    MEM_W16(m + 0xa, (u16)R(14));
    k += 7 + NC_LOAD_CYCLES;
    negative = (s32)R(15) < 0;
    R(25) = R(15) & 0xfff;
    k += 2;
    if (negative) {
        R(24) = c->lo;
        R(14) = sra(R(24), 12);
        MEM_W16(m + 0x10, (u16)R(14));
        R(15) = (u32) - (s32)R(15);
        R(15) &= 0xfff;
        R(24) = R(15) << 2;
        R(25) = 0x80090000 + R(24);
        R(25) = MEM_R32(R(25) + (u32)(s32)(s16)(RCOSSIN_TABLE & 0xffff));
        R(24) = R(25) << 16;
        R(24) = sra(R(24), 16);
        R(13) = (u32) - (s32)R(24);
        R(10) = sra(R(25), 16);
        k += 6 + 3 + NC_LOAD_CYCLES + 1 + 5;
    } else {
        R(15) = c->lo;
        R(14) = sra(R(15), 12);
        MEM_W16(m + 0x10, (u16)R(14));
        R(24) = R(25) << 2;
        R(25) = 0x80090000 + R(24);
        R(25) = MEM_R32(R(25) + (u32)(s32)(s16)(RCOSSIN_TABLE & 0xffff));
        R(24) = R(25) << 16;
        R(13) = sra(R(24), 16);
        R(10) = sra(R(25), 16);
        k += 6 + NC_LOAD_CYCLES + 1 + 3;
    }
    /* t2 = cos z, t5 = sin z; the remaining elements. */
    nc_multu(c, R(10), R(9));
    R(15) = c->lo;
    R(14) = sra(R(15), 12);
    MEM_W16(m, (u16)R(14));
    nc_multu(c, R(13), R(9));
    R(15) = c->lo;
    R(14) = (u32) - (s32)R(15);
    R(15) = sra(R(14), 12);
    nc_multu(c, R(10), R(12));
    MEM_W16(m + 2, (u16)R(15));
    R(15) = c->lo;
    R(24) = sra(R(15), 12);
    nc_multu(c, R(24), R(11));
    R(15) = c->lo;
    R(14) = sra(R(15), 12);
    nc_multu(c, R(13), R(8));
    R(15) = c->lo;
    R(25) = sra(R(15), 12);
    R(15) = R(25) - R(14);
    nc_multu(c, R(24), R(8));
    MEM_W16(m + 6, (u16)R(15));
    R(14) = c->lo;
    R(15) = sra(R(14), 12);
    nc_multu(c, R(13), R(11));
    R(14) = c->lo;
    R(25) = sra(R(14), 12);
    R(14) = R(25) + R(15);
    nc_multu(c, R(13), R(12));
    MEM_W16(m + 0xc, (u16)R(14));
    R(15) = c->lo;
    R(24) = sra(R(15), 12);
    nc_multu(c, R(24), R(11));
    R(15) = c->lo;
    R(14) = sra(R(15), 12);
    nc_multu(c, R(10), R(8));
    R(15) = c->lo;
    R(25) = sra(R(15), 12);
    R(15) = R(25) + R(14);
    nc_multu(c, R(24), R(8));
    MEM_W16(m + 8, (u16)R(15));
    R(14) = c->lo;
    R(15) = sra(R(14), 12);
    nc_multu(c, R(10), R(11));
    R(14) = c->lo;
    R(25) = sra(R(14), 12);
    R(14) = R(25) - R(15);
    MEM_W16(m + 0xe, (u16)R(14));
    k += 75; /* 8007A900 through the return */
    return leaf_done(c, k);
}

/* --- perspective and clipping ------------------------------------------------------------ */

/* RotTransPers(v, sxy, p, flag): returns OTZ (SZ3 / 4). */
bool nc_psx2_rot_trans_pers(CPUState *c) {
    if (c->budget <= 15)
        return false;
    gte_write_data(c, 0, MEM_R32(R(4)));
    gte_write_data(c, 1, MEM_R32(R(4) + 4));
    gte_command(c, GTE_RTPS);
    MEM_W32(R(5), gte_read_data(c, 14));
    MEM_W32(R(6), gte_read_data(c, 8));
    R(3) = gte_read_ctrl(c, 31);
    R(2) = gte_read_data(c, 19);
    MEM_W32(R(7), R(3));
    R(2) = sra(R(2), 2);
    return leaf_done(c, 15);
}

/* Load three vectors and run rtpt (RotTransPers3, RotTransPers4, RotAverageNclip3/4). */
static void transform_three(CPUState *c) {
    for (unsigned i = 0; i < 3; i++) {
        gte_write_data(c, 2 * (int)i, MEM_R32(R(4 + i)));
        gte_write_data(c, 2 * (int)i + 1, MEM_R32(R(4 + i) + 4));
    }
    gte_command(c, GTE_RTPT);
}

bool nc_psx2_rot_trans_pers3(CPUState *c) {
    if (c->budget <= 41)
        return false;
    transform_three(c);
    for (unsigned i = 0; i < 4; i++)
        R(8 + i) = MEM_R32(R(29) + 0x10 + 4 * i);
    MEM_W32(R(7), gte_read_data(c, 12));
    MEM_W32(R(8), gte_read_data(c, 13));
    MEM_W32(R(9), gte_read_data(c, 14));
    MEM_W32(R(10), gte_read_data(c, 8));
    R(3) = gte_read_ctrl(c, 31);
    R(2) = gte_read_data(c, 19);
    MEM_W32(R(11), R(3));
    R(2) = sra(R(2), 2);
    return leaf_done(c, 41);
}

/* RotTrans(v0, v1, flag): v1 = rotation * v0 + translation. */
bool nc_psx2_rot_trans(CPUState *c) {
    if (c->budget <= 14)
        return false;
    gte_write_data(c, 0, MEM_R32(R(4)));
    gte_write_data(c, 1, MEM_R32(R(4) + 4));
    gte_command(c, GTE_MVMVA_RT_V0);
    for (unsigned i = 0; i < 3; i++)
        MEM_W32(R(5) + 4 * i, gte_read_data(c, 25 + (int)i));
    R(2) = gte_read_ctrl(c, 31);
    MEM_W32(R(6), R(2));
    return leaf_done(c, 14);
}

/* NormalClip(sxy0, sxy1, sxy2): the outer product of the three screen points. */
bool nc_psx2_normal_clip(CPUState *c) {
    if (c->budget <= 9)
        return false;
    gte_write_data(c, 12, R(4));
    gte_write_data(c, 14, R(6));
    gte_write_data(c, 13, R(5));
    gte_command(c, GTE_NCLIP);
    R(2) = gte_read_data(c, 24);
    return leaf_done(c, 9);
}

bool nc_psx2_rot_trans_pers4(CPUState *c) {
    if (c->budget <= 58)
        return false;
    transform_three(c);
    for (unsigned i = 0; i < 3; i++)
        R(8 + i) = MEM_R32(R(29) + 0x10 + 4 * i);
    MEM_W32(R(8), gte_read_data(c, 12));
    MEM_W32(R(9), gte_read_data(c, 13));
    MEM_W32(R(10), gte_read_data(c, 14));
    R(3) = gte_read_ctrl(c, 31);
    gte_write_data(c, 0, MEM_R32(R(7)));
    gte_write_data(c, 1, MEM_R32(R(7) + 4));
    gte_command(c, GTE_RTPS);
    for (unsigned i = 0; i < 3; i++)
        R(8 + i) = MEM_R32(R(29) + 0x1c + 4 * i);
    MEM_W32(R(8), gte_read_data(c, 14));
    MEM_W32(R(9), gte_read_data(c, 8));
    R(8) = gte_read_ctrl(c, 31);
    R(2) = gte_read_data(c, 19);
    R(8) |= R(3);
    MEM_W32(R(10), R(8));
    R(2) = sra(R(2), 2);
    return leaf_done(c, 58);
}

/* RotAverageNclip3(v0, v1, v2, sxy0, sxy1, sxy2, p, otz, flag): the outer product; when the
 * face is front-facing, also the screen points, depth cue and average Z. */
bool nc_psx2_rot_average_nclip3(CPUState *c) {
    if (c->budget <= 54)
        return false;
    transform_three(c);
    R(8) = MEM_R32(R(29) + 0x20);
    R(9) = gte_read_ctrl(c, 31);
    MEM_W32(R(8), R(9));
    gte_command(c, GTE_NCLIP);
    for (unsigned i = 0; i < 3; i++)
        R(8 + i) = MEM_R32(R(29) + 0x10 + 4 * i);
    R(2) = gte_read_data(c, 24);
    if ((s32)R(2) <= 0)
        return leaf_done(c, 44);
    MEM_W32(R(7), gte_read_data(c, 12));
    MEM_W32(R(8), gte_read_data(c, 13));
    MEM_W32(R(9), gte_read_data(c, 14));
    MEM_W32(R(10), gte_read_data(c, 8));
    gte_command(c, GTE_AVSZ3);
    R(9) = MEM_R32(R(29) + 0x1c);
    R(8) = gte_read_data(c, 7);
    MEM_W32(R(9), R(8));
    return leaf_done(c, 54);
}

bool nc_psx2_rot_average_nclip4(CPUState *c) {
    if (c->budget <= 74)
        return false;
    transform_three(c);
    R(8) = MEM_R32(R(29) + 0x28);
    R(3) = gte_read_ctrl(c, 31);
    MEM_W32(R(8), R(3));
    gte_command(c, GTE_NCLIP);
    for (unsigned i = 0; i < 3; i++)
        R(8 + i) = MEM_R32(R(29) + 0x10 + 4 * i);
    R(2) = gte_read_data(c, 24);
    if ((s32)R(2) <= 0)
        return leaf_done(c, 44);
    MEM_W32(R(8), gte_read_data(c, 12));
    MEM_W32(R(9), gte_read_data(c, 13));
    MEM_W32(R(10), gte_read_data(c, 14));
    gte_write_data(c, 0, MEM_R32(R(7)));
    gte_write_data(c, 1, MEM_R32(R(7) + 4));
    gte_command(c, GTE_RTPS);
    R(8) = MEM_R32(R(29) + 0x1c);
    R(9) = MEM_R32(R(29) + 0x20);
    R(10) = MEM_R32(R(29) + 0x28);
    MEM_W32(R(8), gte_read_data(c, 14));
    R(11) = gte_read_ctrl(c, 31);
    MEM_W32(R(9), gte_read_data(c, 8));
    R(11) |= R(3);
    MEM_W32(R(10), R(11));
    gte_command(c, GTE_AVSZ4);
    R(9) = MEM_R32(R(29) + 0x24);
    R(8) = gte_read_data(c, 7);
    MEM_W32(R(9), R(8));
    return leaf_done(c, 74);
}

bool nc_psx2_read_sz_fifo3(CPUState *c) {
    if (c->budget <= 5)
        return false;
    for (unsigned i = 0; i < 3; i++)
        MEM_W32(R(4 + i), gte_read_data(c, 17 + (int)i));
    return leaf_done(c, 5);
}

bool nc_psx2_read_sz_fifo4(CPUState *c) {
    if (c->budget <= 6)
        return false;
    for (unsigned i = 0; i < 4; i++)
        MEM_W32(R(4 + i), gte_read_data(c, 16 + (int)i));
    return leaf_done(c, 6);
}

/* --- SquareRoot0 ------------------------------------------------------------------------- */

/* SquareRoot0(a): the integer square root through the leading-zero counter and a table of
 * mantissa roots. */
bool nc_psx2_square_root0(CPUState *c) {
    if (c->budget <= 31)
        return false;
    gte_write_data(c, 30, R(4));
    R(2) = gte_read_data(c, 31);
    R(1) = 0x20;
    if (R(2) == R(1)) {
        R(2) = 0;
        return leaf_done(c, 9);
    }
    R(8) = R(2) & 1;
    R(10) = R(2) & 0xfffffffe;
    R(9) = 0x1f - R(10);
    R(9) = sra(R(9), 1);
    R(11) = R(10) - 0x18;
    if ((s32)R(11) >= 0) {
        R(12) = R(4) << (R(11) & 31);
        R(11) = 0x18; /* the branch's delay slot */
    } else {
        R(11) = 0x18 - R(10);
        R(12) = sra(R(4), R(11) & 31);
    }
    R(12) -= 0x40;
    R(12) <<= 1;
    R(13) = 0x80090000 + R(12);
    R(13) = (u32)(s32)(s16)MEM_R16(R(13) + (u32)(s32)(s16)(SQRT_TABLE & 0xffff));
    R(13) <<= R(9) & 31;
    R(2) = R(13) >> 12;
    return leaf_done(c, 31);
}

/* --- subdivision ------------------------------------------------------------------------- */

/* RCpolyGT3 and RCpolyGT4 set up the recursion depth and work area, then fall through into
 * RCpolyGT3A / RCpolyGT4A. */
bool nc_psx2_rc_poly_gt3(CPUState *c) {
    if (c->budget <= 2)
        return false;
    R(7) = R(5) + 0x60;
    R(6) = 0;
    c->budget -= 2;
    nc_call(c, RC_POLY_GT3A);
    return true;
}

bool nc_psx2_rc_poly_gt4(CPUState *c) {
    if (c->budget <= 2)
        return false;
    R(7) = R(5) + 0x78;
    R(6) = 0;
    c->budget -= 2;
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
    if (c->budget <= 1)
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
    if (c->budget <= 1)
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
