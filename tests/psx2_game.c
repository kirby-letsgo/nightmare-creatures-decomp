/* Generic equivalence test for the PSX2.EXE game routines in src/decomp/psx2_game*.c.
 *
 * Every routine is run natively and through the interpreter from the same machine state,
 * for many random states and budgets, and the whole CPU state (registers, RAM, scratchpad,
 * budget, clock) must match. Each routine must also decline without side effects when the
 * budget is 1. Argument and pointer registers, $gp and $sp point into a RAM region filled
 * with a mix of zeros, small signed values and pointers back into the region, so routines
 * that follow pointers stay inside it. */

#include "decomp/psx2_game.h"
#include "port/bios.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/hw/hw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/wait.h>
#include <unistd.h>
#endif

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

/* RAM and scratchpad as loaded, restored before each routine so that a routine's random
 * stores cannot change the code or data the next routine's callees run on. */
static u8 image[RAM_SIZE], scratch_image[SCRATCH_SIZE];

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

/* A small acyclic hierarchy of 0x60-byte nodes linked like the game's model trees, by the next
 * sibling at +4 and the first child at +0xC; every other field keeps its random contents. */
static u32 tree_node(u32 *free, int depth) {
    const u32 node = *free;
    *free += 0x60;
    MEM_W32(node + 4, 0);
    MEM_W32(node + 0xc, 0);
    if (depth > 0 && next() % 2)
        MEM_W32(node + 0xc, tree_node(free, depth - 1));
    if (depth > 0 && next() % 2)
        MEM_W32(node + 4, tree_node(free, depth - 1));
    return node;
}

static u32 tree(void) {
    u32 free = pointer();
    return tree_node(&free, 3);
}

/* A loop count: -1 to 6. */
static u32 count(void) {
    return (u32)((s32)(next() % 8) - 1);
}

/* Routines whose original loops only terminate on the inputs the game gives them get those
 * inputs here; every other register stays random. */
static void prepare(u32 entry, CPUState *c) {
    switch (entry) {
    case 0x80039DD0u: /* walks the model tree of the actor's model (+0x20, then +4) */
        if (next() % 4) {
            const u32 model = pointer();
            MEM_W32(c->r[4] + 0x20, model);
            MEM_W32(model + 4, next() % 4 ? tree() : 0);
        }
        break;
    case 0x80039E68u: /* model tree walks */
    case 0x8005162Cu:
        c->r[5] = tree();
        break;
    case 0x80045440u:
    case 0x80045554u:
        c->r[4] = tree();
        break;
    case 0x80049654u: /* loops over a1 entries */
    case 0x80049A8Cu:
        c->r[5] = count();
        break;
    case 0x8003C778u: /* the actor list counts at 0x800D4BB0 and 0x8008EEF0 */
    case 0x8003C838u:
        MEM_W32(0x800d4bb0u, count());
        MEM_W32(0x8008eef0u, count());
        break;
    case 0x80052D78u: /* the count at 0x800D4284 */
        MEM_W32(0x800d4284u, count());
        break;
    case 0x8004F134u: /* a1 becomes the trigger 0x8002D580 runs: an inactive one */
        c->r[5] = pointer();
        MEM_W32(c->r[5], 0);
        break;
    case 0x800538D8u: /* the outer loop reuses the inner index, so keep it to one pass */
        c->r[6] = (u32)((s32)(next() % 3) - 1);
        break;
    case 0x80053964u: /* entry index into the actor's list: a few entries in */
        c->r[6] = (u32)((s32)(next() % 5) - 1);
        break;
    case 0x8005E214u: /* the record count at 0x800D4C7C: a handful of records */
        MEM_W32(0x800d4c7c, (u32)((s32)(next() % 10) - 1));
        break;
    case 0x80024A78u: /* three primitive arrays (5 KB, 46 KB, 30 KB) that stay off the stack */
        c->r[4] = REGION + 0x100;
        MEM_W32(c->r[4] + 0x241c, next() % 4 ? REGION + 0x3000 : 0);
        MEM_W32(c->r[4] + 0x2424, next() % 4 ? REGION + 0x5000 : 0);
        MEM_W32(c->r[4] + 0x2420, next() % 4 ? REGION + 0x11000 : 0);
        break;
    case 0x80027104u: /* initializes 67 KB of primitives from a0: keep them off the stack */
        c->r[4] = REGION + 4 * (next() % 0x400);
        break;
    case 0x8001F5E0u: { /* allocates 80 KB: give the allocator a heap, set up as the game does */
        CPUState heap = *c;
        heap.r[4] = REGION + 0x8000;
        heap.r[5] = 0x30000;
        heap.budget = 1 << 20;
        nc_psx2_8006EF9C(&heap);
        break;
    }
    case 0x80024B70u: { /* a level grid whose cell lists end, and coordinates inside it */
        const u32 grid = REGION + 0x30000, zones = REGION + 0x33000;
        c->r[4] = next() % 0x8000;
        c->r[5] = next() % 0x8000;
        MEM_W32(0x800d0074u, grid);
        MEM_W32(0x8008f0c8u, zones);
        for (u32 cell = 0; cell < 64 * 64; cell++)
            MEM_W16(grid + 4 + 2 * cell, (u16)(0x2000 + 8 * (cell % 4)));
        for (u32 list = 0; list < 4; list++) {
            const u32 at = grid + 4 + 0x2000 + 8 * list;
            const u32 n = next() % 4;
            for (u32 i = 0; i < n; i++)
                MEM_W16(at + 2 * i, (u16)(next() % 8));
            MEM_W16(at + 2 * n, 0xffff);
        }
        for (u32 z = 0; z < 8; z++) {
            const u32 r = zones + 36 * z;
            const bool near = next() % 2;
            const u32 x = near ? c->r[4] : next() % 0x8000, y = near ? c->r[5] : next() % 0x8000;
            MEM_W16(r + 0xe, (u16)(x - next() % 0x100));
            MEM_W16(r + 0x10, (u16)(x + next() % 0x100));
            MEM_W16(r + 0x12, (u16)(y - next() % 0x100));
            MEM_W16(r + 0x14, (u16)(y + next() % 0x100));
            MEM_W32(r + 4, next());
            MEM_W32(r + 0x18, next());
            MEM_W32(r + 0x1c, pointer());
        }
        break;
    }
    default:
        break;
    }
}

/* Routines that drive hardware (directly or through library calls such as ResetGraph) are
 * compared on the whole machine: CPU, RAM, BIOS and every peripheral, restored between the
 * native and the original run. That is slow, so they get fewer seeds and budgets. */
static bool drives_hardware(u32 entry) {
    switch (entry) {
    case 0x80062374u: /* graphics bring-up */
    case 0x800623CCu: /* and shutdown */
        return true;
    default:
        return false;
    }
}

static void serialize_machine(StateIO *io) {
    cpu_serialize(io);
    bios_serialize(io);
    irq_serialize(io);
    timers_serialize(io);
    dma_serialize(io);
    gpu_serialize(io);
    spu_serialize(io);
    cdrom_serialize(io);
    mdec_serialize(io);
}

static void restore_machine(StateIO *io) {
    io->loading = true;
    io->pos = 0;
    serialize_machine(io);
    io->loading = false;
}

static bool same(const StateIO *a, const StateIO *b) {
    return !a->error && !b->error && a->len == b->len && !memcmp(a->buf, b->buf, a->len);
}

static bool compare_machine(CPUState start, u32 entry, bool (*routine)(CPUState *)) {
    StateIO base = {0}, before = {0}, after = {0}, native = {0}, guest = {0};
    nc_cpu = start;
    serialize_machine(&base);
    restore_machine(&base);
    nc_cpu.budget = 1;
    serialize_machine(&before);
    bool ok = !routine(&nc_cpu);
    serialize_machine(&after);
    ok = ok && same(&before, &after);
    restore_machine(&base);
    ok = ok && routine(&nc_cpu);
    serialize_machine(&native);
    restore_machine(&base);
    interp_call(&nc_cpu, entry);
    serialize_machine(&guest);
    ok = ok && same(&native, &guest);
    free(base.buf);
    free(before.buf);
    free(after.buf);
    free(native.buf);
    free(guest.buf);
    return ok;
}

static bool check(const Routine *r) {
    static const int budgets[] = {2, 3, 4, 5, 7, 11, 19, 64, 1000, 1 << 20};
    static const int machine_budgets[] = {2, 5, 19, 1000, 1 << 20};
    const bool machine = drives_hardware(r->entry);
    const int *list = machine ? machine_budgets : budgets;
    const unsigned count = machine ? 5 : sizeof budgets / sizeof budgets[0];
    if (getenv("NC_TEST_VERBOSE")) {
        printf("checking psx2_exe %08X\n", r->entry);
        fflush(stdout);
    }
    memcpy(nc_ram, image, sizeof image);
    memcpy(nc_scratch, scratch_image, sizeof scratch_image);
    for (unsigned s = 1; s <= (machine ? 4u : 24u); s++)
        for (unsigned b = 0; b < count; b++) {
            seed = s * 7919u + r->entry;
            fill_region(s & 1);
            CPUState start = state(list[b]);
            prepare(r->entry, &start);
            const bool ok = machine ? compare_machine(start, r->entry, r->routine)
                                    : compare(start, r->entry, r->routine, 1);
            if (!ok) {
                printf("psx2_exe %08X: mismatch (seed %u, budget %d)\n", r->entry, s, list[b]);
                return false;
            }
        }
    return true;
}

/* Check a routine in a child process (where fork exists), so a routine that crashes or hangs
 * the interpreter on random state fails alone instead of ending the run. */
static bool isolated_check(const Routine *r) {
#ifndef _WIN32
    fflush(stdout);
    pid_t child = fork();
    if (child == 0) {
        alarm(300); /* a routine that hangs on random state fails as SIGALRM */
        _exit(check(r) ? 0 : 1);
    }
    int status = 0;
    if (child < 0 || waitpid(child, &status, 0) < 0)
        return check(r);
    if (WIFEXITED(status))
        return WEXITSTATUS(status) == 0;
    printf("psx2_exe %08X: crashed (signal %d)\n", r->entry, WTERMSIG(status));
    return false;
#else
    return check(r);
#endif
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
    memcpy(image, nc_ram, sizeof image);
    memcpy(scratch_image, nc_scratch, sizeof scratch_image);
    bool pass = declines();
    /* NC_TEST_ONLY=8001D040,8001F5B8 checks just those routines (declines are always all). */
    const char *only = getenv("NC_TEST_ONLY");
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++) {
        char name[9];
        snprintf(name, sizeof name, "%08X", routines[i].entry);
        if (only && !strstr(only, name))
            continue;
        pass = isolated_check(&routines[i]) && pass;
    }
    printf("%u PSX2.EXE game routines checked\n", (unsigned)(sizeof routines / sizeof routines[0]));
    return pass ? 0 : 1;
}
