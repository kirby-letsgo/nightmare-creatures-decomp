#ifndef NC_TESTS_CREDITS_COMPARE_H
#define NC_TESTS_CREDITS_COMPARE_H

#include "port/interp.h"
#include "port/runtime.h"
#include "port/savestate.h"
#include <stdlib.h>

/* CPU serialization includes all registers, RAM, scratchpad, the scheduler's
 * budget and global clock. Restore the same clock before interpreting. The routine must decline
 * cleanly at `threshold`; a negative threshold means it runs at any budget, so none is checked. */
static bool compare(CPUState start, u32 entry, bool (*routine)(CPUState *), int threshold) {
    StateIO initial = {0}, native = {0}, guest = {0};
    nc_cpu = start;
    nc_cpu.budget = threshold;
    cpu_serialize(&initial);
    bool ok = !initial.error;
    if (threshold >= 0) {
        ok = ok && !routine(&nc_cpu);
        cpu_serialize(&native);
        ok = ok && !native.error && initial.len == native.len &&
             !memcmp(initial.buf, native.buf, initial.len);
        native.len = 0;
    }
    nc_cpu.budget = start.budget;
    ok = ok && routine(&nc_cpu);
    cpu_serialize(&native);

    initial.loading = true;
    cpu_serialize(&initial);
    nc_cpu.budget = start.budget;
    interp_call(&nc_cpu, entry);
    cpu_serialize(&guest);
    ok = ok && !initial.error && !guest.error && !native.error && native.len == guest.len &&
         !memcmp(native.buf, guest.buf, guest.len);
    if (!ok && getenv("NC_TEST_DIFF") && native.len == guest.len) {
        /* Layout (cpu_serialize): CPUState, RAM, scratchpad, then the clock. */
        unsigned shown = 0;
        for (size_t i = 0; i < guest.len && shown < 4000; i++) {
            if (native.buf[i] == guest.buf[i])
                continue;
            if (i < sizeof(CPUState))
                fprintf(stderr, "  differs: CPUState+0x%zX native %02X guest %02X\n", i,
                        native.buf[i], guest.buf[i]);
            else if (i < sizeof(CPUState) + RAM_SIZE)
                fprintf(stderr, "  differs: RAM 0x%08zX native %02X guest %02X\n",
                        0x80000000u + (i - sizeof(CPUState)), native.buf[i], guest.buf[i]);
            else
                fprintf(stderr, "  differs: offset 0x%zX native %02X guest %02X\n", i,
                        native.buf[i], guest.buf[i]);
            shown++;
        }
    }
    free(initial.buf);
    free(native.buf);
    free(guest.buf);
    return ok;
}

/* The budget compare_every_budget() last failed at, for the caller's message. */
static int compare_failed_budget;

static inline void reload_state(StateIO *io) {
    io->loading = true;
    io->pos = 0;
    cpu_serialize(io);
    io->loading = false;
}

/* compare() (declining at 0) at every budget from 1 to one past the routine's cost, measured
 * natively at a large budget, but at most `last`, and then at start.budget. Every run starts
 * from the same machine state; the start.budget run's interpreted result is left in place. */
static inline bool compare_budgets_upto(CPUState start, u32 entry, bool (*routine)(CPUState *),
                                        int last) {
    enum { LARGE = 1 << 22 };
    StateIO saved = {0};
    nc_cpu = start;
    cpu_serialize(&saved);
    nc_cpu.budget = LARGE;
    const u64 clock = nc_cycles;
    bool ok = !saved.error && routine(&nc_cpu);
    /* A routine that waits for a VBlank polls, so its cost is not known. */
    int cost = nc_cycles == clock ? LARGE - nc_cpu.budget : last;
    if (cost >= last)
        cost = last - 1;
    compare_failed_budget = LARGE;
    for (int budget = 1; ok && budget <= cost + 1; budget++) {
        reload_state(&saved);
        CPUState state = start;
        state.budget = budget;
        ok = compare(state, entry, routine, 0);
        compare_failed_budget = budget;
    }
    if (ok) {
        reload_state(&saved);
        ok = compare(start, entry, routine, 0);
        compare_failed_budget = start.budget;
    }
    free(saved.buf);
    return ok;
}

/* compare_budgets_upto() with no limit. */
static inline bool compare_every_budget(CPUState start, u32 entry, bool (*routine)(CPUState *)) {
    return compare_budgets_upto(start, entry, routine, 1 << 20);
}

#endif
