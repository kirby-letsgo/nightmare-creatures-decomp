#ifndef NC_DECOMP_RESUME_H
#define NC_DECOMP_RESUME_H

#include "port/recomp.h"

/* Continue a saved session natively: run the game code that holds `pc` from that instruction
 * until it returns (to c->r[31]). False when no native routine resumes at `pc`. */
bool nc_native_resume(CPUState *c, u32 pc);

/* PSX2.EXE: the level's main loop at its save points, the top-level loop after the level. */
bool nc_psx2_resume_8006E38C(CPUState *c, u32 pc);
bool nc_psx2_resume_8001A304(CPUState *c, u32 pc);

#endif
