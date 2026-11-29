/* Whole-machine comparisons for the FMV player tests: run a handwritten routine and the original
 * instructions from the same snapshot and compare CPU, RAM, scratchpad, BIOS and hardware. */
#ifndef NC_TESTS_STREAM_MACHINE_H
#define NC_TESTS_STREAM_MACHINE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/bios.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/hw/hw.h"
#include "port/interp.h"
#include "port/runtime.h"
#include "port/savestate.h"

enum {
    STREAM_STACK = 0x801fe000,
    STREAM_RETURN = 0x80010000,
    STREAM_DATA = 0x80100000, /* test data, above every FMV player's BSS */
};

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

static const char *current = "";

static bool same_machine(const StateIO *a, const StateIO *b, int budget) {
    if (!a->error && !b->error && a->len == b->len && !memcmp(a->buf, b->buf, a->len))
        return true;
    size_t at = 0;
    while (at < a->len && at < b->len && a->buf[at] == b->buf[at])
        at++;
    fprintf(stderr, "%s, budget %d: state differs at byte %zu of %zu/%zu", current, budget, at,
            a->len, b->len);
    if (at < sizeof(CPUState))
        fprintf(stderr, " (CPUState offset %zu: register %zu)", at, at / 4);
    else if (at < sizeof(CPUState) + RAM_SIZE)
        fprintf(stderr, " (RAM %08x)", (unsigned)(0x80000000u + at - sizeof(CPUState)));
    fprintf(stderr, "\n");
    return false;
}

static bool failed(const char *what) {
    fprintf(stderr, "%s: %s\n", current, what);
    return false;
}

/* Run the routine on nc_cpu at every budget. `low` must decline without changing anything; the
 * others must match the original instructions exactly. The machine is left in the
 * interpreter's state for the last budget, so a test can chain calls. */
static bool check_budgets(u32 entry, bool (*native)(CPUState *), int low, const int *budgets,
                          unsigned count) {
    StateIO base = {0};
    serialize_machine(&base);
    bool ok = !base.error;
    if (ok) {
        StateIO before = {0}, after = {0};
        restore_machine(&base);
        nc_cpu.budget = low;
        serialize_machine(&before);
        if (native(&nc_cpu))
            ok = failed("did not decline");
        serialize_machine(&after);
        ok = ok && same_machine(&before, &after, low);
        free(before.buf);
        free(after.buf);
    }
    for (unsigned i = 0; ok && i < count; i++) {
        if (budgets[i] <= low)
            continue; /* checked above */
        StateIO native_run = {0}, guest_run = {0};
        restore_machine(&base);
        nc_cpu.budget = budgets[i];
        if (!native(&nc_cpu))
            ok = failed("declined");
        serialize_machine(&native_run);
        restore_machine(&base);
        nc_cpu.budget = budgets[i];
        interp_call(&nc_cpu, entry);
        serialize_machine(&guest_run);
        ok = ok && same_machine(&native_run, &guest_run, budgets[i]);
        free(native_run.buf);
        free(guest_run.buf);
    }
    free(base.buf);
    return ok;
}

/* Budgets that move the next event through a routine, plus some far away. */
static const int sweep[] = {1,  2,  3,  4,   5,   6,   7,   8,   9,    10,   11,
                            12, 13, 14, 15,  17,  19,  23,  29,  31,   37,   41,
                            53, 67, 97, 131, 257, 263, 401, 577, 1000, 4096, 100000};
#define SWEEP sweep, sizeof sweep / sizeof sweep[0]

/* Every budget from 1 to past a routine's own instructions, then some far away: for routines
 * that run at any budget, so each of their poll points is compared. */
enum { DENSE_LAST = 600 };
static inline const int *dense_budgets(unsigned *count) {
    static int list[DENSE_LAST + 3];
    for (int i = 0; i < DENSE_LAST; i++)
        list[i] = i + 1;
    list[DENSE_LAST] = 1000;
    list[DENSE_LAST + 1] = 4096;
    list[DENSE_LAST + 2] = 100000;
    *count = DENSE_LAST + 3;
    return list;
}
static const int few[] = {2, 7, 23, 131, 100000};
#define FEW few, sizeof few / sizeof few[0]

static void fresh_cpu(u32 a0, u32 a1, u32 a2, u32 a3) {
    CPUState cpu = {0};
    for (unsigned i = 1; i < 32; i++)
        cpu.r[i] = 0x01010101u * i;
    cpu.r[4] = a0;
    cpu.r[5] = a1;
    cpu.r[6] = a2;
    cpu.r[7] = a3;
    cpu.r[29] = STREAM_STACK;
    cpu.r[31] = STREAM_RETURN;
    cpu.cop0[12] = nc_cpu.cop0[12];
    cpu.budget = 4096;
    nc_cpu = cpu;
}

/* A declined call on a blank machine leaves everything untouched. */
static bool declines(bool (*native)(CPUState *), int low) {
    for (int budget = low - 2; budget <= low; budget++) {
        StateIO before = {0}, after = {0};
        fresh_cpu(STREAM_DATA, STREAM_DATA + 0x100, 3, 4);
        nc_cpu.budget = budget;
        serialize_machine(&before);
        bool ok = !native(&nc_cpu);
        serialize_machine(&after);
        ok = ok && same_machine(&before, &after, budget);
        free(before.buf);
        free(after.buf);
        if (!ok)
            return false;
    }
    return true;
}

/* Every routine returns 0 at once: jr ra; ori v0, zero, 0. */
static void blank_module(void) {
    for (u32 a = 0x80018000; a < 0x80060000; a += 8) {
        MEM_W32(a, 0x03e00008);
        MEM_W32(a + 4, 0x34020000);
    }
}

/* Loads STREAMn.EXE into the machine as it was before the first module ran (so no interrupt
 * handler or callback of a previous module survives) and makes it the active module. */
static bool load_stream(unsigned n) {
    static StateIO pristine;
    if (!pristine.len)
        serialize_machine(&pristine);
    else
        restore_machine(&pristine);
    if (pristine.error)
        return false;
    char path[32];
    snprintf(path, sizeof path, "cdrom:\\STREAM%u.EXE;1", n);
    ExecInfo exe;
    if (!exe_load(path, &exe))
        return false;
    nc_set_module(NC_MOD_STREAM1 + (int)n - 1);
    return true;
}

#endif
