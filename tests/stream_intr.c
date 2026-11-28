#include "decomp/stream_intr.h"
#include "cd_irq.h"
#include "interrupt_dispatch.h"
#include "interrupt_start.h"
#include "port/bios.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/hw/hw.h"
#include <stdio.h>

/* STREAM1.EXE addresses (tests/psx_intr.c has PSX.EXE's); STREAM2.EXE and STREAM3.EXE
 * place the same code and data at a single other set of addresses. */
typedef struct {
    u32 state, ports, start, resume, trap, set_handler, stop, restart;
    u32 vsync_handler, dma_handler, print, return_from_exception;
    u32 uninitialized_message, unhandled_message;
    CdEventFixture events;
} StreamIntrFixture;

static const StreamIntrFixture fixtures[2] = {
    {
        .state = 0x80027230,
        .ports = 0x800282bc,
        .start = 0x8001b498,
        .resume = 0x8001b500,
        .trap = 0x8001b574,
        .set_handler = 0x8001b75c,
        .stop = 0x8001b8b0,
        .restart = 0x8001b95c,
        .vsync_handler = 0x8001bbc0,
        .dma_handler = 0x8001bdec,
        .print = 0x8001a6c8,
        .return_from_exception = 0x8001bab0,
        .uninitialized_message = 0x8001836c,
        .unhandled_message = 0x80018388,
        .events =
            {
                .getintr = 0x800239d8,
                .puts = 0x8001b2a0,
                .print = 0x8001a6c8,
                .ports = 0x8003a9ac,
                .callbacks = 0x8003a6e8,
                .results = 0x8003ad38,
                .status = 0x8003a9c4,
            },
    },
    {
        .state = 0x80027208,
        .ports = 0x80028294,
        .start = 0x8001b470,
        .resume = 0x8001b4d8,
        .trap = 0x8001b54c,
        .set_handler = 0x8001b734,
        .stop = 0x8001b888,
        .restart = 0x8001b934,
        .vsync_handler = 0x8001bb98,
        .dma_handler = 0x8001bdc4,
        .print = 0x8001a6a0,
        .return_from_exception = 0x8001ba88,
        .uninitialized_message = 0x80018358,
        .unhandled_message = 0x80018374,
        .events =
            {
                .getintr = 0x800239b0,
                .puts = 0x8001b278,
                .print = 0x8001a6a0,
                .ports = 0x8003a984,
                .callbacks = 0x8003a6c0,
                .results = 0x8003ad10,
                .status = 0x8003a99c,
            },
    },
};

/* The player the wrappers below run as, 1 to 3. */
static unsigned stream = 1;

static const StreamIntrFixture *fixture(void) {
    return &fixtures[stream == 1 ? 0 : 1];
}

#define STREAM_ROUTINE(name)                                                                       \
    static bool run_##name(CPUState *c) {                                                          \
        return nc_stream_##name(c, stream);                                                        \
    }
STREAM_ROUTINE(start_interrupts)
STREAM_ROUTINE(resume_interrupt_start)
STREAM_ROUTINE(dispatch_interrupts)
STREAM_ROUTINE(set_interrupt_handler)
STREAM_ROUTINE(stop_interrupts)
STREAM_ROUTINE(restart_interrupts)
STREAM_ROUTINE(get_cd_interrupt)
#undef STREAM_ROUTINE

static const struct {
    bool (*routine)(CPUState *);
    int threshold; /* the largest budget the routine declines */
} routines[] = {
    {run_start_interrupts, 8 * NC_INSN_CYCLES + NC_LOAD_CYCLES},
    {run_set_interrupt_handler, 16 * NC_INSN_CYCLES + NC_LOAD_CYCLES},
    {run_stop_interrupts, 11},
    {run_restart_interrupts, 11},
    {run_get_cd_interrupt, 1},
};

/* A declined call leaves the CPU, RAM and the cycle budget untouched. */
static bool declines(bool (*routine)(CPUState *), int threshold) {
    StateIO before = {0}, after = {0};
    nc_cpu = arguments(1, 2, 3, threshold);
    cpu_serialize(&before);
    bool ok = !routine(&nc_cpu);
    cpu_serialize(&after);
    ok = ok && !before.error && !after.error && before.len == after.len &&
         !memcmp(before.buf, after.buf, before.len);
    free(before.buf);
    free(after.buf);
    return ok;
}

/* Without the disc: the budget declines and the driver-state early returns. */
static bool check_rules(void) {
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++)
        if (!declines(routines[i].routine, routines[i].threshold))
            return false;
    /* startIntr and restartIntr return 0 while the driver runs, stopIntr while it is off. */
    const struct {
        bool (*routine)(CPUState *);
        u16 state;
        int cycles;
    } early[] = {
        {run_start_interrupts, 1, 11 + 9},
        {run_restart_interrupts, 1, 11 + 1 + 9}, /* restartIntr also clears v0 */
        {run_stop_interrupts, 0, 11 + 9},
    };
    for (unsigned i = 0; i < sizeof early / sizeof early[0]; i++) {
        MEM_W16(fixture()->state, early[i].state);
        CPUState start = arguments(1, 2, 3, 4096);
        nc_cpu = start;
        if (!early[i].routine(&nc_cpu) || nc_cpu.r[2] != 0 || nc_cpu.r[29] != start.r[29] ||
            nc_cpu.r[31] != start.r[31] || nc_cpu.r[16] != start.r[16] ||
            nc_cpu.budget != start.budget - early[i].cycles) {
            fprintf(stderr, "STREAM%u interrupt early return %u failed\n", stream, i);
            return false;
        }
    }
    return true;
}

static bool check_all_rules(void) {
    for (stream = 1; stream <= 3; stream++)
        if (!check_rules())
            return false;
    return true;
}

/* The setjmp return site of startIntr, entered with v0 = 0 as setjmp itself returns. */
static bool check_resume(void) {
    const StreamIntrFixture *f = fixture();
    StateIO saved = {0};
    interrupt_start_state(&saved);
    bios_serialize(&saved);
    bool ok = !saved.error;
    for (unsigned tight = 0; ok && tight < 2; tight++) {
        StateIO native = {0}, guest = {0};
        for (unsigned run = 0; ok && run < 2; run++) {
            nc_cpu = arguments(1, 2, 3, tight ? 3 : 4096);
            nc_cpu.r[2] = 0;
            nc_cpu.r[16] = f->state;
            nc_cpu.r[29] -= 24;
            MEM_W32(nc_cpu.r[29] + 16, 0xcafe);
            MEM_W32(nc_cpu.r[29] + 20, 0x80010000);
            if (run) /* return to the caller of startIntr, with its stack pointer */
                interp_continue_call(&nc_cpu, f->resume, 0x80010000, nc_cpu.r[29] + 24);
            else
                ok = run_resume_interrupt_start(&nc_cpu);
            ok = ok && nc_cpu.r[2] == f->state && nc_cpu.r[16] == 0xcafe && MEM_R16(f->state) == 1;
            StateIO *result = run ? &guest : &native;
            interrupt_start_state(result);
            bios_serialize(result);
            saved.loading = true;
            saved.pos = 0;
            interrupt_start_state(&saved);
            bios_serialize(&saved);
        }
        ok = ok && !native.error && !guest.error && native.len == guest.len &&
             !memcmp(native.buf, guest.buf, guest.len);
        free(native.buf);
        free(guest.buf);
    }
    free(saved.buf);
    return ok && !saved.error;
}

static bool check_stream(void) {
    const StreamIntrFixture *f = fixture();
    if (!check_rules()) {
        fprintf(stderr, "STREAM%u interrupt rules failed\n", stream);
        return false;
    }
    if (!compare_interrupt_start(f->start, run_start_interrupts, f->state, f->ports - 4,
                                 f->vsync_handler, f->dma_handler)) {
        fprintf(stderr, "STREAM%u startIntr failed\n", stream);
        return false;
    }
    if (!check_resume()) {
        fprintf(stderr, "STREAM%u startIntr setjmp return failed\n", stream);
        return false;
    }
    if (!compare_set_interrupt_handler(f->set_handler, run_set_interrupt_handler, f->state)) {
        fprintf(stderr, "STREAM%u setIntr failed\n", stream);
        return false;
    }
    if (!compare_interrupt_dispatch(f->trap, run_dispatch_interrupts, f->state, f->ports, f->print,
                                    f->return_from_exception, f->uninitialized_message,
                                    f->unhandled_message)) {
        fprintf(stderr, "STREAM%u trapIntr failed\n", stream);
        return false;
    }
    for (unsigned stop = 0; stop < 2; stop++)
        if (!compare_interrupt_control(stop, stop ? f->stop : f->restart,
                                       stop ? run_stop_interrupts : run_restart_interrupts,
                                       f->state)) {
            fprintf(stderr, "STREAM%u %s failed\n", stream, stop ? "stopIntr" : "restartIntr");
            return false;
        }
    if (!check_get_cd_interrupt(&f->events, run_get_cd_interrupt) ||
        !check_cd_interrupt_fifo(&f->events, run_get_cd_interrupt)) {
        fprintf(stderr, "STREAM%u getintr failed\n", stream);
        return false;
    }
    return true;
}

int main(int argc, char **argv) {
    if (argc > 2)
        return 1;
    if (argc == 1)
        return check_all_rules() ? 0 : 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    if (!disc_open(argv[1]))
        return 1;
    for (stream = 1; stream <= 3; stream++) {
        char path[32];
        snprintf(path, sizeof path, "cdrom:\\STREAM%u.EXE;1", stream);
        ExecInfo exe;
        if (!exe_load(path, &exe) || !check_stream())
            return 1;
    }
    disc_close();
    return 0;
}
