/* Same-results comparison for readable routines (src/decomp/game/readable.h): run the C and the
 * original from the same state and budget, then compare what callers can see. That is RAM and
 * the scratchpad except the dead stack below the entry sp, the callee-saved registers, gp, sp,
 * fp and ra, the result in v0 (unless the function returns nothing), COP0, the GTE, the exact
 * clock and the frame count. The scratch registers, hi and lo, and the budget left (which
 * depends on where the scheduler last ran) may differ. */
#ifndef NC_TESTS_READABLE_COMPARE_H
#define NC_TESTS_READABLE_COMPARE_H

#include "port/interp.h"
#include "port/runtime.h"
#include "port/savestate.h"
#include <stdio.h>
#include <stdlib.h>

/* How far below the entry sp the routine's own frame (and its callees') may leave leftovers. */
enum { READABLE_DEAD_STACK = 0x4000 };

typedef struct ReadableResult {
    CPUState cpu;
    u64 now;
    unsigned frames;
    u8 *ram, *scratch;
} ReadableResult;

static void readable_capture(ReadableResult *r) {
    extern unsigned nc_frame_count;
    r->cpu = nc_cpu;
    r->now = nc_now(&nc_cpu);
    r->frames = nc_frame_count;
    r->ram = malloc(RAM_SIZE);
    r->scratch = malloc(SCRATCH_SIZE);
    memcpy(r->ram, nc_ram, RAM_SIZE);
    memcpy(r->scratch, nc_scratch, SCRATCH_SIZE);
}

static bool readable_dead(u32 sp, u32 address) {
    return address < sp && address + READABLE_DEAD_STACK >= sp;
}

static bool readable_same(const ReadableResult *n, const ReadableResult *g, u32 entry_sp,
                          bool returns) {
    static const unsigned kept[] = {16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30, 31};
    bool ok = true;
    const bool diff = getenv("NC_TEST_DIFF") != NULL;
    for (unsigned i = 0; i < sizeof kept / sizeof kept[0]; i++)
        if (n->cpu.r[kept[i]] != g->cpu.r[kept[i]]) {
            if (diff)
                fprintf(stderr, "  differs: r%u native %08X guest %08X\n", kept[i],
                        n->cpu.r[kept[i]], g->cpu.r[kept[i]]);
            ok = false;
        }
    if (returns && n->cpu.r[2] != g->cpu.r[2]) {
        if (diff)
            fprintf(stderr, "  differs: v0 native %08X guest %08X\n", n->cpu.r[2], g->cpu.r[2]);
        ok = false;
    }
    if (memcmp(n->cpu.cop0, g->cpu.cop0, sizeof n->cpu.cop0) ||
        memcmp(&n->cpu.gte, &g->cpu.gte, sizeof n->cpu.gte)) {
        if (diff)
            fprintf(stderr, "  differs: COP0 or GTE state\n");
        ok = false;
    }
    if (n->now != g->now || n->frames != g->frames) {
        if (diff)
            fprintf(stderr, "  differs: clock native %llu guest %llu (frames %u, %u)\n",
                    (unsigned long long)n->now, (unsigned long long)g->now, n->frames, g->frames);
        ok = false;
    }
    const u32 sp = entry_sp & 0x1FFFFFFFu;
    unsigned shown = 0;
    for (u32 i = 0; i < RAM_SIZE; i++)
        if (n->ram[i] != g->ram[i] && !readable_dead(sp, i)) {
            if (diff && shown++ < 64)
                fprintf(stderr, "  differs: RAM 0x%08X native %02X guest %02X\n",
                        0x80000000u + i, n->ram[i], g->ram[i]);
            ok = false;
        }
    for (u32 i = 0; i < SCRATCH_SIZE; i++)
        if (n->scratch[i] != g->scratch[i] && !readable_dead(sp, 0x1F800000u + i)) {
            if (diff && shown++ < 64)
                fprintf(stderr, "  differs: scratchpad +0x%03X native %02X guest %02X\n", i,
                        n->scratch[i], g->scratch[i]);
            ok = false;
        }
    return ok;
}

/* A readable routine never declines: it runs at any budget, like every native in a build
 * without the interpreter. */
static bool compare_readable(CPUState start, u32 entry, bool (*routine)(CPUState *),
                             bool returns) {
    StateIO initial = {0};
    ReadableResult native = {0}, guest = {0};
    nc_cpu = start;
    cpu_serialize(&initial);
    bool ok = !initial.error && routine(&nc_cpu);
    readable_capture(&native);

    initial.loading = true;
    initial.pos = 0;
    cpu_serialize(&initial);
    nc_cpu.budget = start.budget;
    interp_call(&nc_cpu, entry);
    readable_capture(&guest);
    ok = ok && !initial.error && readable_same(&native, &guest, start.r[29], returns);
    free(initial.buf);
    free(native.ram);
    free(native.scratch);
    free(guest.ram);
    free(guest.scratch);
    return ok;
}

#endif
