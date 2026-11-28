#ifndef NC_DECOMP_PSX2_INTR_H
#define NC_DECOMP_PSX2_INTR_H

#include "port/recomp.h"

/* PSX2.EXE (the game): the Psy-Q interrupt driver and the CD interrupt reader. */
bool nc_psx2_start_interrupts(CPUState *c);
bool nc_psx2_resume_interrupt_start(CPUState *c);
bool nc_psx2_dispatch_interrupts(CPUState *c);
bool nc_psx2_set_interrupt_handler(CPUState *c);
bool nc_psx2_stop_interrupts(CPUState *c);
bool nc_psx2_restart_interrupts(CPUState *c);
bool nc_psx2_get_cd_interrupt(CPUState *c);

#endif
