#ifndef NC_DECOMP_STREAM_CD_H
#define NC_DECOMP_STREAM_CD_H

#include "port/recomp.h"

/* Psy-Q libcd in the FMV players (src/decomp/stream_cd.c). `stream` is the player
 * number, 1 to 3: STREAM2.EXE and STREAM3.EXE share one layout, STREAM1.EXE's code
 * and data sit at other addresses. */
bool nc_stream_cd_sync(CPUState *c, unsigned stream);             /* CD_sync */
bool nc_stream_cd_ready(CPUState *c, unsigned stream);            /* CD_ready */
bool nc_stream_cd_write_command(CPUState *c, unsigned stream);    /* CD_cw */
bool nc_stream_cd_data_sync(CPUState *c, unsigned stream);        /* CD_datasync */
bool nc_stream_cd_search_file(CPUState *c, unsigned stream);      /* CdSearchFile */
bool nc_stream_cd_load_paths(CPUState *c, unsigned stream);       /* CD_newmedia */
bool nc_stream_cd_search_directory(CPUState *c, unsigned stream); /* CD_searchdir */
bool nc_stream_cd_cache_directory(CPUState *c, unsigned stream);  /* CD_cachefile */

#endif
