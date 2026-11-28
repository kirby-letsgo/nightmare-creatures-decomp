/* Generic equivalence test for the PSX2.EXE game routines in src/decomp/psx2_game*.c.
 *
 * Every routine is run natively and through the interpreter from the same machine state,
 * for many random states and budgets, and the whole CPU state (registers, RAM, scratchpad,
 * budget, clock) must match. Each routine must also decline without side effects when the
 * budget is 1. Argument and pointer registers, $gp and $sp point into a RAM region filled
 * with a mix of zeros, small signed values and pointers back into the region, so routines
 * that follow pointers stay inside it. */

#include "decomp/psx2_game.h"
#include "port/disc.h"
#include "port/exe.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "credits_compare.h"

typedef struct {
    u32 entry;
    bool (*routine)(CPUState *);
} Routine;

#define ROUTINE(entry, fn) {entry, fn},
static const Routine routines[] = {
#include "psx2_game_routines.h"
};
#undef ROUTINE

enum { REGION = 0x80180000u, REGION_SIZE = 0x40000u };

/* The game's uninitialized globals follow the executable image. Odd seeds randomize them
 * too, so routines that branch on a global take both paths. */
enum { GLOBALS = 0x8008f000u, GLOBALS_END = 0x80100000u };

static u32 seed;
static u32 next(void) {
    seed = seed * 1103515245u + 12345u;
    return seed >> 1 ^ seed << 17;
}

static u32 pointer(void) {
    return (REGION + next() % (REGION_SIZE - 0x2000)) & ~3u;
}

/* A value a routine may load and then follow: zero, a small signed number, a flag pattern
 * that keeps the top bits clear, or a pointer into the region. */
static u32 value(void) {
    switch (next() % 6) {
    case 0:
        return 0;
    case 1:
        return (u32)((s32)(s16)next() >> (next() % 12));
    case 2:
        return next() & 0x00ffffffu;
    default:
        return pointer();
    }
}

static u8 globals[GLOBALS_END - GLOBALS];

static void fill_region(bool randomize_globals) {
    for (u32 a = REGION; a < REGION + REGION_SIZE; a += 4)
        MEM_W32(a, value());
    for (u32 a = GLOBALS; a < GLOBALS_END; a += 4)
        if (randomize_globals)
            MEM_W32(a, value());
        else
            memcpy(nc_ram + (a & (RAM_SIZE - 1)), globals + (a - GLOBALS), 4);
}

static CPUState state(int budget) {
    CPUState c = {0};
    for (unsigned r = 1; r < 32; r++)
        c.r[r] = next(); /* registers a routine only overwrites: any bit pattern */
    for (unsigned r = 2; r <= 25; r++) /* values a routine may read or follow */
        c.r[r] = value();
    for (unsigned r = 4; r <= 7; r++) /* arguments: mostly pointers */
        if (next() % 3)
            c.r[r] = pointer();
    c.r[28] = REGION + 0x1000;                    /* $gp */
    c.r[29] = REGION + REGION_SIZE - 0x100;       /* $sp */
    c.r[31] = 0x80010000;                         /* return into the launcher */
    c.budget = budget;
    return c;
}

/* Routines whose original loops only terminate on the inputs the game gives them get those
 * inputs here; every other register stays random. */
static void prepare(u32 entry, CPUState *c) {
    switch (entry) {
    case 0x800538D8u: /* the outer loop reuses the inner index, so keep it to one pass */
        c->r[6] = (u32)((s32)(next() % 3) - 1);
        break;
    default:
        break;
    }
}

static bool check(const Routine *r) {
    static const int budgets[] = {2, 3, 4, 5, 7, 11, 19, 64, 1000, 1 << 20};
    if (getenv("NC_TEST_VERBOSE")) {
        printf("checking psx2_exe %08X\n", r->entry);
        fflush(stdout);
    }
    for (unsigned s = 1; s <= 24; s++)
        for (unsigned b = 0; b < sizeof budgets / sizeof budgets[0]; b++) {
            seed = s * 7919u + r->entry;
            fill_region(s & 1);
            CPUState start = state(budgets[b]);
            prepare(r->entry, &start);
            if (!compare(start, r->entry, r->routine, 1)) {
                printf("psx2_exe %08X: mismatch (seed %u, budget %d)\n", r->entry, s,
                        budgets[b]);
                return false;
            }
        }
    return true;
}

/* Without the disc, each routine must still decline on budgets that cannot run it. */
static bool declines(void) {
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++)
        for (int budget = -1; budget <= 1; budget++) {
            CPUState before = state(budget), after = before;
            if (routines[i].routine(&after) || memcmp(&before, &after, sizeof before)) {
                printf("psx2_exe %08X ran with budget %d\n", routines[i].entry, budget);
                return false;
            }
        }
    return true;
}

int main(int argc, char **argv) {
    if (argc == 1)
        return declines() ? 0 : 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    ExecInfo exe;
    if (!disc_open(argv[1]) || !exe_load("cdrom:\\PSX2.EXE;1", &exe))
        return 1;
    memcpy(globals, nc_ram + (GLOBALS & (RAM_SIZE - 1)), sizeof globals);
    bool pass = declines();
    for (unsigned i = 0; pass && i < sizeof routines / sizeof routines[0]; i++)
        pass = check(&routines[i]);
    printf("%u PSX2.EXE game routines checked\n", (unsigned)(sizeof routines / sizeof routines[0]));
    return pass ? 0 : 1;
}
