#include "decomp/stream_intr.h"
#include "decomp/cd_irq.h"
#include "decomp/interrupt_dispatch.h"

/* The FMV players link the same interrupt driver as PSX.EXE, instruction for
 * instruction; only the addresses differ. STREAM2.EXE and STREAM3.EXE share one layout. */
typedef struct {
    InterruptControlLayout control;
    CdWaitLayout cd_irq; /* the fields the CD interrupt reader (getintr) uses */
} StreamIntrLayout;

static const StreamIntrLayout stream1_intr = {
    .control =
        {
            .uninitialized_message = 0x8001836c,
            .unhandled_message = 0x80018388,
            .print = 0x8001a6c8,
            .return_from_exception = 0x8001bab0,
            .set_handler = 0x8001b75c,
            .clear_pad = 0x8001af14,
            .clear_rcnt = 0x8001b2f0,
            .start = 0x8001b498,
            .clear = 0x8001b9e4,
            .save_context = 0x8001ba10,
            .trap = 0x8001b574,
            .start_vsync = 0x8001baf0,
            .start_dma = 0x8001bc18,
            .remove = 0x8001ba98,
            .state = 0x80027230,
            .ports = 0x800282bc,
            .stop = 0x8001b8b0,
            .restart = 0x8001b95c,
            .enter_critical = 0x8001b0ac,
            .exit_critical = 0x8001bae0,
            .reset_hook = 0x8001bac0,
            .install_hook = 0x8001bad0,
        },
    .cd_irq =
        {
            .command_names = 0x8003a70c,
            .status = 0x8003a9c4,
            .puts = 0x8001b2a0,
            .print = 0x8001a6c8,
            .ports = 0x8003a9ac,
            .callbacks = 0x8003a6e8,
            .results = 0x8003ad38,
            .getintr = 0x800239d8,
            .error_message = 0x80018ae4,
            .error_format = 0x80018af0,
            .unknown_message = 0x80018b0c,
            .unknown_format = 0x80018b20,
            .irq_table = 0x80018b2c,
        },
};

static const StreamIntrLayout stream23_intr = {
    .control =
        {
            .uninitialized_message = 0x80018358,
            .unhandled_message = 0x80018374,
            .print = 0x8001a6a0,
            .return_from_exception = 0x8001ba88,
            .set_handler = 0x8001b734,
            .clear_pad = 0x8001aeec,
            .clear_rcnt = 0x8001b2c8,
            .start = 0x8001b470,
            .clear = 0x8001b9bc,
            .save_context = 0x8001b9e8,
            .trap = 0x8001b54c,
            .start_vsync = 0x8001bac8,
            .start_dma = 0x8001bbf0,
            .remove = 0x8001ba70,
            .state = 0x80027208,
            .ports = 0x80028294,
            .stop = 0x8001b888,
            .restart = 0x8001b934,
            .enter_critical = 0x8001b084,
            .exit_critical = 0x8001bab8,
            .reset_hook = 0x8001ba98,
            .install_hook = 0x8001baa8,
        },
    .cd_irq =
        {
            .command_names = 0x8003a6e4,
            .status = 0x8003a99c,
            .puts = 0x8001b278,
            .print = 0x8001a6a0,
            .ports = 0x8003a984,
            .callbacks = 0x8003a6c0,
            .results = 0x8003ad10,
            .getintr = 0x800239b0,
            .error_message = 0x80018ad0,
            .error_format = 0x80018adc,
            .unknown_message = 0x80018af8,
            .unknown_format = 0x80018b0c,
            .irq_table = 0x80018b18,
        },
};

static const StreamIntrLayout *stream_intr(unsigned stream) {
    return stream == 1 ? &stream1_intr : &stream23_intr;
}

bool nc_stream_start_interrupts(CPUState *c, unsigned stream) {
    return start_driver_interrupts(c, &stream_intr(stream)->control);
}

bool nc_stream_resume_interrupt_start(CPUState *c, unsigned stream) {
    return resume_interrupt_start(c, &stream_intr(stream)->control);
}

bool nc_stream_dispatch_interrupts(CPUState *c, unsigned stream) {
    return dispatch_interrupts(c, &stream_intr(stream)->control);
}

bool nc_stream_set_interrupt_handler(CPUState *c, unsigned stream) {
    return set_interrupt_handler(c, &stream_intr(stream)->control);
}

bool nc_stream_stop_interrupts(CPUState *c, unsigned stream) {
    return stop_driver_interrupts(c, &stream_intr(stream)->control);
}

bool nc_stream_restart_interrupts(CPUState *c, unsigned stream) {
    return restart_driver_interrupts(c, &stream_intr(stream)->control);
}

bool nc_stream_get_cd_interrupt(CPUState *c, unsigned stream) {
    return get_cd_interrupt(c, &stream_intr(stream)->cd_irq);
}
