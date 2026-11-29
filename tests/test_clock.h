/* Runs a native routine and the interpreter from the same emulated time: at small budgets both
 * poll, and each poll's refill depends on the scheduler clock. */
#ifndef NC_TESTS_TEST_CLOCK_H
#define NC_TESTS_TEST_CLOCK_H

#include "port/savestate.h"
#include <stdlib.h>

/* Saves the clock with the CPU, RAM and scratchpad (cpu_serialize). */
static void save_clock(StateIO *io) {
    free(io->buf);
    *io = (StateIO){0};
    cpu_serialize(io);
}

/* Puts back the clock, RAM and scratchpad saved by save_clock. */
static bool restore_clock(StateIO *io) {
    io->loading = true;
    io->pos = 0;
    cpu_serialize(io);
    io->loading = false;
    return !io->error;
}

#endif
