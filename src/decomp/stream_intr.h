#ifndef NC_DECOMP_STREAM_INTR_H
#define NC_DECOMP_STREAM_INTR_H

#include "port/recomp.h"

/* The Psy-Q interrupt driver and the CD interrupt reader in the FMV players
 * (src/decomp/stream_intr.c). `stream` is the player number, 1 to 3. */
bool nc_stream_start_interrupts(CPUState *c, unsigned stream);       /* startIntr */
bool nc_stream_resume_interrupt_start(CPUState *c, unsigned stream); /* its setjmp return */
bool nc_stream_dispatch_interrupts(CPUState *c, unsigned stream);    /* trapIntr */
bool nc_stream_set_interrupt_handler(CPUState *c, unsigned stream);  /* setIntr */
bool nc_stream_stop_interrupts(CPUState *c, unsigned stream);        /* stopIntr */
bool nc_stream_restart_interrupts(CPUState *c, unsigned stream);     /* restartIntr */
bool nc_stream_get_cd_interrupt(CPUState *c, unsigned stream);       /* getintr */

#endif
