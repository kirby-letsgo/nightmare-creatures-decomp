#ifndef NC_DECOMP_PSX2_CDPLAY_H
#define NC_DECOMP_PSX2_CDPLAY_H

#include "port/recomp.h"

/* PSX2.EXE (the game): libcd's CD audio playlist (src/decomp/psx2_cdplay.c). */
bool nc_psx2_cd_play(CPUState *c);        /* CdPlay */
bool nc_psx2_cd_audio_ready(CPUState *c); /* cbdataready */
bool nc_psx2_cd_play_track(CPUState *c);  /* play */
bool nc_psx2_cd_read_toc(CPUState *c);    /* CdGetToc2 */

#endif
