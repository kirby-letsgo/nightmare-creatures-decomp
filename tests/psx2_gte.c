/* PSX2.EXE libgte (src/decomp/psx2_gte.c).
 * Without arguments: rules checks of the native routines alone.
 * With the disc: every routine against the original instructions. */
#include "decomp/psx2_gte.h"
#include "jump_context.h"
#include "port/disc.h"
#include "port/exe.h"
#include <stdio.h>

enum {
    BUFFER = 0x80060000, /* inputs */
    OUTPUT = 0x80061000, /* results */
    WORK = 0x80062000,   /* DivideGT3/4 work area */
    PACKETS = 0x80063000,
    OT = 0x80064000,
};

static u32 seed = 1;
static u32 next_random(void) {
    seed = seed * 1103515245u + 12345u;
    return seed ^ (seed >> 15);
}

/* A plausible camera: a slightly rotated unit matrix, the scene in front of the screen. */
static void camera(CPUState *s, bool random) {
    for (int i = 0; i < 32; i++) {
        s->gte.ctrl[i] = random ? next_random() : 0;
        s->gte.data[i] = random ? next_random() : 0;
    }
    if (random)
        return;
    s->gte.ctrl[0] = 0x00200ff0;
    s->gte.ctrl[1] = 0xffe00000;
    s->gte.ctrl[2] = 0x00000ff0;
    s->gte.ctrl[3] = 0x00000000;
    s->gte.ctrl[4] = 0x1000;
    s->gte.ctrl[7] = 0x800; /* TRZ */
    s->gte.ctrl[24] = 160 << 16;
    s->gte.ctrl[25] = 120 << 16;
    s->gte.ctrl[26] = 0x100;
    s->gte.ctrl[27] = 0xffffff00;
    s->gte.ctrl[28] = 0x01400000;
    s->gte.ctrl[29] = 0x155;
    s->gte.ctrl[30] = 0x100;
}

static CPUState state_with(u32 a0, u32 a1, u32 a2, u32 a3, int budget, bool random) {
    CPUState s = arguments(a0, a1, a2, budget);
    s.r[7] = a3;
    camera(&s, random);
    return s;
}

static void fill_random(u32 address, unsigned words) {
    for (unsigned i = 0; i < words; i++)
        MEM_W32(address + 4 * i, next_random());
}

/* SVECTORs within +-span on each axis, one every 8 bytes. */
static void fill_vectors(u32 address, unsigned count, int span) {
    for (unsigned i = 0; i < count; i++) {
        for (unsigned k = 0; k < 3; k++)
            MEM_W16(address + 8 * i + 2 * k,
                    (u16)(s16)((int)(next_random() % (2 * span + 1)) - span));
        MEM_W16(address + 8 * i + 6, (u16)next_random());
    }
}

typedef struct {
    const char *name;
    u32 entry;
    bool (*routine)(CPUState *);
    int cost; /* the cycles of its longest path */
} Routine;

static const Routine leaves[] = {
    {"SetRotMatrix", 0x8007a3a0, nc_psx2_set_rot_matrix, 22},
    {"SetLightMatrix", 0x8007a3d0, nc_psx2_set_light_matrix, 22},
    {"SetColorMatrix", 0x8007a400, nc_psx2_set_color_matrix, 22},
    {"SetTransMatrix", 0x8007a430, nc_psx2_set_trans_matrix, 14},
    {"SetFarColor", 0x8007a450, nc_psx2_set_far_color, 8},
    {"TransMatrix", 0x8007a370, nc_psx2_trans_matrix, 15},
    {"ApplyMatrix", 0x8007a320, nc_psx2_apply_matrix, 34},
    {"MulMatrix0", 0x8007a0e0, nc_psx2_mul_matrix0, 95},
    {"ScaleMatrixL", 0x8007a1f0, nc_psx2_scale_matrix_l, 89},
    {"TransposeMatrix", 0x8007a750, nc_psx2_transpose_matrix, 38},
    {"RotMatrix", 0x8007a7a0, nc_psx2_rot_matrix, 147},
    {"RotTransPers", 0x8007a4a0, nc_psx2_rot_trans_pers, 15},
    {"RotTrans", 0x8007a530, nc_psx2_rot_trans, 14},
    {"NormalClip", 0x8007a560, nc_psx2_normal_clip, 9},
    {"ReadSZfifo3", 0x8007ac08, nc_psx2_read_sz_fifo3, 5},
    {"ReadSZfifo4", 0x8007ae64, nc_psx2_read_sz_fifo4, 6},
    {"SquareRoot0", 0x8007a050, nc_psx2_square_root0, 31},
};

/* Routines taking pointers on the stack: sp + 0x10 onwards point at OUTPUT slots. */
static const Routine stacked[] = {
    {"RotTransPers3", 0x8007a4d0, nc_psx2_rot_trans_pers3, 41},
    {"RotTransPers4", 0x8007a590, nc_psx2_rot_trans_pers4, 58},
    {"RotAverageNclip3", 0x8007a610, nc_psx2_rot_average_nclip3, 54},
    {"RotAverageNclip4", 0x8007a6a0, nc_psx2_rot_average_nclip4, 74},
};

/* Arguments for a leaf: pointers into BUFFER/OUTPUT, except the scalar routines. */
static CPUState leaf_state(const Routine *r, unsigned round, int budget) {
    const bool random = round & 1;
    fill_random(BUFFER, 64);
    fill_random(OUTPUT, 64);
    if (r->routine == nc_psx2_rot_matrix && round >= 2) {
        /* Angles of every sign and wrap. */
        const s16 angles[][3] = {{0, 0, 0},          {-1, 4096, -4096},   {1024, -2048, 3072},
                                 {-32768, 32767, 1}, {4095, -4095, 2048}, {-1024, 512, -512}};
        for (unsigned k = 0; k < 3; k++)
            MEM_W16(BUFFER + 2 * k, (u16)angles[round % 6][k]);
    }
    if (r->routine == nc_psx2_square_root0) {
        const u32 values[] = {0,     1,         2,          3,          4,          0xff,
                              0x100, 0x1000000, 0x7fffffff, 0x80000000, UINT32_MAX, 12345678};
        return state_with(values[round % 12], 0, 0, 0, budget, random);
    }
    if (r->routine == nc_psx2_set_far_color || r->routine == nc_psx2_normal_clip)
        return state_with(next_random(), next_random(), next_random(), 0, budget, random);
    if (r->routine == nc_psx2_transpose_matrix && round == 3)
        return state_with(BUFFER, BUFFER, 0, 0, budget, random); /* in place */
    if (r->routine == nc_psx2_trans_matrix || r->routine == nc_psx2_apply_matrix ||
        r->routine == nc_psx2_rot_trans_pers || r->routine == nc_psx2_rot_trans)
        fill_vectors(BUFFER, 4, round == 2 ? 32767 : 1000);
    return state_with(BUFFER, BUFFER + 0x40, OUTPUT, OUTPUT + 0x40, budget, random);
}

static bool check_leaves(void) {
    for (unsigned i = 0; i < sizeof leaves / sizeof leaves[0]; i++)
        for (unsigned round = 0; round < 12; round++) {
            /* Every budget up to past the longest path, a third of them each round. */
            for (int budget = 1 + (int)round % 3; budget <= leaves[i].cost + 4096;
                 budget += budget > leaves[i].cost ? 4096 : 3) {
                seed = 77 * i + round;
                CPUState s = leaf_state(&leaves[i], round, budget);
                if (!compare(s, leaves[i].entry, leaves[i].routine, 0)) {
                    fprintf(stderr, "%s round %u budget %d\n", leaves[i].name, round, budget);
                    return false;
                }
            }
        }
    return true;
}

static bool check_stacked(void) {
    for (unsigned i = 0; i < sizeof stacked / sizeof stacked[0]; i++)
        for (unsigned round = 0; round < 16; round++) {
            for (int budget = 1 + (int)round % 4; budget <= stacked[i].cost + 4096;
                 budget += budget > stacked[i].cost ? 4096 : 4) {
                seed = 31 * i + round;
                fill_vectors(BUFFER, 4, round & 2 ? 2000 : 300);
                fill_random(OUTPUT, 64);
                CPUState s = state_with(BUFFER, BUFFER + 8, BUFFER + 16,
                                        round & 4 ? BUFFER + 24 : OUTPUT + 0x80, budget, round & 1);
                for (unsigned k = 0; k < 7; k++)
                    MEM_W32(s.r[29] + 0x10 + 4 * k, OUTPUT + 4 * k);
                if (round & 8) /* back-facing: mirror the camera */
                    s.gte.ctrl[0] ^= 0x80000000;
                if (!compare(s, stacked[i].entry, stacked[i].routine, 0)) {
                    fprintf(stderr, "%s round %u budget %d\n", stacked[i].name, round, budget);
                    return false;
                }
            }
        }
    return true;
}

/* _patch_gte copies fourteen words over the handler the BIOS C0 table points at. */
static bool check_patch_gte(void) {
    /* Every budget through the prologue, the copy loop and the calls, then one far away. */
    for (int i = 1; i <= 81; i++) {
        const int budget = i == 81 ? 4096 : i;
        if (!compare(arguments(1, 2, 3, budget), 0x8007b944, nc_psx2_patch_gte, 0)) {
            fprintf(stderr, "_patch_gte budget %d\n", budget);
            return false;
        }
    }
    return true;
}

/* DivideGT3/4 and RCpolyGT3/4 over a small triangle or quad, with one or two subdivision
 * levels, culled or not, and budgets that make the scheduler poll inside. */
static CPUState divide_state(bool quad, unsigned round, int budget) {
    seed = 1000 + round;
    memset(nc_fast_ptr(WORK), 0, 0x400);
    memset(nc_fast_ptr(PACKETS), 0, 0x1000);
    MEM_W32(OT, 0x00ffffff);
    fill_vectors(BUFFER, 4, round & 4 ? 1500 : 200);
    fill_random(BUFFER + 0x40, 16); /* uv, colors */
    MEM_W32(WORK, 1 + (round & 1)); /* subdivision depth */
    CPUState s = state_with(BUFFER, BUFFER + 8, BUFFER + 16, quad ? BUFFER + 24 : BUFFER + 0x40,
                            budget, false);
    if (round & 2)
        s.gte.ctrl[0] ^= 0x80000000;
    const u32 sp = s.r[29];
    if (quad) {
        /* uv0, uv1, uv2, uv3, rgb0..3, packet, ot, work */
        for (unsigned k = 0; k < 8; k++)
            MEM_W32(sp + 0x10 + 4 * k, BUFFER + 0x40 + 4 * k);
        MEM_W32(sp + 0x30, PACKETS);
        MEM_W32(sp + 0x34, OT);
        MEM_W32(sp + 0x38, WORK);
    } else {
        /* uv1, uv2, rgb0..2, packet, ot, work */
        for (unsigned k = 0; k < 5; k++)
            MEM_W32(sp + 0x10 + 4 * k, BUFFER + 0x44 + 4 * k);
        MEM_W32(sp + 0x24, PACKETS);
        MEM_W32(sp + 0x28, OT);
        MEM_W32(sp + 0x2c, WORK);
    }
    return s;
}

static bool check_divide(void) {
    const int budgets[] = {1, 2, 3, 7, 40, 333, 100000};
    for (unsigned quad = 0; quad < 2; quad++)
        for (unsigned round = 0; round < 8; round++)
            for (unsigned b = 0; b < sizeof budgets / sizeof budgets[0]; b++) {
                CPUState s = divide_state(quad, round, budgets[b]);
                if (!compare(s, quad ? 0x8007ac28 : 0x8007aa30,
                             quad ? nc_psx2_divide_gt4 : nc_psx2_divide_gt3, 0)) {
                    fprintf(stderr, "DivideGT%u round %u budget %d\n", quad ? 4 : 3, round,
                            budgets[b]);
                    return false;
                }
            }
    return true;
}

static bool check_rc_poly(void) {
    const int budgets[] = {1, 2, 3, 50, 100000};
    for (unsigned quad = 0; quad < 2; quad++)
        for (unsigned round = 0; round < 4; round++)
            for (unsigned b = 0; b < sizeof budgets / sizeof budgets[0]; b++) {
                /* Run DivideGT natively first to build a realistic work area. */
                nc_cpu = divide_state(quad, round, 100000);
                quad ? nc_psx2_divide_gt4(&nc_cpu) : nc_psx2_divide_gt3(&nc_cpu);
                CPUState s = arguments(PACKETS, WORK, 0x1234, budgets[b]);
                s.gte = nc_cpu.gte;
                if (!compare(s, quad ? 0x8007b324 : 0x8007ae84,
                             quad ? nc_psx2_rc_poly_gt4 : nc_psx2_rc_poly_gt3, 0)) {
                    fprintf(stderr, "RCpolyGT%u round %u budget %d\n", quad ? 4 : 3, round,
                            budgets[b]);
                    return false;
                }
            }
    return true;
}

/* --- rules (no disc) ------------------------------------------------------------------- */

static bool declines(bool (*routine)(CPUState *), int threshold) {
    StateIO before = {0}, after = {0};
    nc_cpu = arguments(BUFFER, BUFFER, OUTPUT, threshold);
    cpu_serialize(&before);
    bool ok = !routine(&nc_cpu);
    cpu_serialize(&after);
    ok = ok && !before.error && !after.error && before.len == after.len &&
         !memcmp(before.buf, after.buf, before.len);
    free(before.buf);
    free(after.buf);
    return ok;
}

static bool rules(void) {
    for (unsigned i = 0; i < sizeof leaves / sizeof leaves[0]; i++)
        if (!declines(leaves[i].routine, 0))
            return false;
    for (unsigned i = 0; i < sizeof stacked / sizeof stacked[0]; i++)
        if (!declines(stacked[i].routine, 0))
            return false;
    if (!declines(nc_psx2_divide_gt3, 0) || !declines(nc_psx2_divide_gt4, 0) ||
        !declines(nc_psx2_rc_poly_gt3, 0) || !declines(nc_psx2_rc_poly_gt4, 0) ||
        !declines(nc_psx2_patch_gte, 0))
        return false;
    /* TransMatrix copies the vector and returns the matrix. */
    for (unsigned i = 0; i < 3; i++)
        MEM_W32(BUFFER + 0x40 + 4 * i, 0x100 * (i + 1));
    nc_cpu = arguments(OUTPUT, BUFFER + 0x40, 0, 100);
    if (!nc_psx2_trans_matrix(&nc_cpu) || nc_cpu.r[2] != OUTPUT ||
        MEM_R32(OUTPUT + 0x18) != 0x200 || nc_cpu.budget != 85)
        return false;
    /* SetFarColor stores the color in 12.4 fixed point. */
    nc_cpu = arguments(1, 2, 3, 100);
    return nc_psx2_set_far_color(&nc_cpu) && nc_cpu.gte.ctrl[22] == 0x20 && nc_cpu.budget == 92;
}

#define CHECK(call) (call || (fprintf(stderr, "failed: %s\n", #call), false))

int main(int argc, char **argv) {
    if (argc == 1)
        return rules() ? 0 : 1;
    if (argc != 2)
        return 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    ExecInfo exe;
    if (!disc_open(argv[1]) || !exe_load("cdrom:\\PSX2.EXE;1", &exe))
        return 1;
    bool pass = CHECK(rules());
    pass = pass && CHECK(check_leaves());
    pass = pass && CHECK(check_stacked());
    pass = pass && CHECK(check_patch_gte());
    pass = pass && CHECK(check_divide());
    pass = pass && CHECK(check_rc_poly());
    disc_close();
    return pass ? 0 : 1;
}
