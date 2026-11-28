#include "decomp/psx2_intr.h"
#include "decomp/cd_irq.h"
#include "decomp/interrupt_dispatch.h"

/* PSX2.EXE links the same interrupt driver as CREDITS.EXE and the launcher. Its library
 * keeps several copies of the small helpers (memclr, setjmp, the critical-section
 * stubs), so the driver's calls are listed here rather than translated from CREDITS.EXE. */
static const InterruptControlLayout interrupt_control = {
    .uninitialized_message = 0x80019844,
    .unhandled_message = 0x80019860,
    .print = 0x80072c28,
    .return_from_exception = 0x800749c8,
    .set_handler = 0x80074674,
    .clear_pad = 0x80073e3c,
    .clear_rcnt = 0x80074208,
    .start = 0x800743b0,
    .clear = 0x800748fc,
    .save_context = 0x80074928,
    .trap = 0x8007448c,
    .start_vsync = 0x800749f8,
    .start_dma = 0x80074b20,
    .remove = 0x800749b0,
    .state = 0x80088abc,
    .ports = 0x80089b48,
    .stop = 0x800747c8,
    .restart = 0x80074874,
    .enter_critical = 0x80073d8c,
    .exit_critical = 0x80073d9c,
    .reset_hook = 0x800749d8,
    .install_hook = 0x800749e8,
};

bool nc_psx2_start_interrupts(CPUState *c) {
    return start_driver_interrupts(c, &interrupt_control);
}

bool nc_psx2_resume_interrupt_start(CPUState *c) {
    return resume_interrupt_start(c, &interrupt_control);
}

bool nc_psx2_dispatch_interrupts(CPUState *c) {
    return dispatch_interrupts(c, &interrupt_control);
}

bool nc_psx2_set_interrupt_handler(CPUState *c) {
    return set_interrupt_handler(c, &interrupt_control);
}

bool nc_psx2_stop_interrupts(CPUState *c) {
    return stop_driver_interrupts(c, &interrupt_control);
}

bool nc_psx2_restart_interrupts(CPUState *c) {
    return restart_driver_interrupts(c, &interrupt_control);
}

/* The fields the CD interrupt reader (getintr) uses. */
static const CdWaitLayout cd_irq = {
    .command_names = 0x8008e8b0,
    .status = 0x8008eb68,
    .puts = 0x800741b8,
    .print = 0x80072c28,
    .ports = 0x8008eb50,
    .callbacks = 0x8008e88c,
    .results = 0x8008f364,
    .getintr = 0x8007e790,
    .error_message = 0x80019f34,
    .error_format = 0x80019f40,
    .unknown_message = 0x80019f5c,
    .unknown_format = 0x80019f70,
    .irq_table = 0x80019f7c,
};

bool nc_psx2_get_cd_interrupt(CPUState *c) {
    return get_cd_interrupt(c, &cd_irq);
}
