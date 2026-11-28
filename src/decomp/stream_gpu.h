#ifndef NC_DECOMP_STREAM_GPU_H
#define NC_DECOMP_STREAM_GPU_H

#include "port/recomp.h"

/* STREAM1-3.EXE libgpu routines and libspu's SpuSetCommonAttr. `stream` selects the
 * executable: 0, 1 or 2 for STREAM1-3. */

bool nc_stream_clear_otag(CPUState *c, unsigned stream);
bool nc_stream_clear_otag_reverse(CPUState *c, unsigned stream);
bool nc_stream_set_display_mask(CPUState *c, unsigned stream);
bool nc_stream_set_graph_queue(CPUState *c, unsigned stream);
bool nc_stream_move_image(CPUState *c, unsigned stream);
bool nc_stream_set_spu_common_attributes(CPUState *c, unsigned stream);

#endif
