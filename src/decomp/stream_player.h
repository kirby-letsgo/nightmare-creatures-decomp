/* STREAM1-3.EXE, the FMV players: movie selection, the MDEC decode and display loop, the
 * streaming ring and the bitstream decoder, the heap, startup and the return to the launcher.
 * One implementation serves all three executables; NcStream selects the module's addresses. */
#ifndef NC_DECOMP_STREAM_PLAYER_H
#define NC_DECOMP_STREAM_PLAYER_H

#include "port/recomp.h"

typedef enum { NC_STREAM1, NC_STREAM2, NC_STREAM3 } NcStream;

/* Startup, main and the screens around the movies. */
bool nc_stream_start(CPUState *c, NcStream s);
bool nc_stream_main(CPUState *c, NcStream s);
bool nc_stream_skip_input_pad(CPUState *c, NcStream s);
bool nc_stream_clear_vram(CPUState *c, NcStream s);
bool nc_stream_upload_tim(CPUState *c, NcStream s);
bool nc_stream_show_tim(CPUState *c, NcStream s);

/* Movie playback. */
bool nc_stream_play_movie(CPUState *c, NcStream s);
bool nc_stream_start_reading(CPUState *c, NcStream s);
bool nc_stream_open_stream(CPUState *c, NcStream s);
bool nc_stream_init_frames(CPUState *c, NcStream s);
bool nc_stream_stream_end(CPUState *c, NcStream s);
bool nc_stream_slice_done(CPUState *c, NcStream s);
bool nc_stream_next_frame(CPUState *c, NcStream s);
bool nc_stream_decode_frame(CPUState *c, NcStream s);
bool nc_stream_wait_frame(CPUState *c, NcStream s);
bool nc_stream_ring_callback(CPUState *c, NcStream s);

/* The bitstream (VLC) decoder. */
bool nc_stream_decode_vlc(CPUState *c, NcStream s);
bool nc_stream_vlc_limit(CPUState *c, NcStream s);
bool nc_stream_call_vlc_limit(CPUState *c, NcStream s);
bool nc_stream_decode_vlc_v2(CPUState *c, NcStream s);
bool nc_stream_decode_vlc_v3(CPUState *c, NcStream s);
bool nc_stream_vlc_dc(CPUState *c, NcStream s);

/* The record heap and frame timer shared with PSX.EXE. */
typedef enum {
    NC_STREAM_WARN_CALLOC,
    NC_STREAM_WARN_MALLOC,
    NC_STREAM_WARN_REALLOC,
    NC_STREAM_WARN_FREE
} NcStreamWarning;
bool nc_stream_heap_warning(CPUState *c, NcStream s, NcStreamWarning warning);
bool nc_stream_init_heap(CPUState *c, NcStream s);
bool nc_stream_resize(CPUState *c, NcStream s);
bool nc_stream_allocate(CPUState *c, NcStream s);
bool nc_stream_free(CPUState *c, NcStream s);
bool nc_stream_find_allocation(CPUState *c, NcStream s);
bool nc_stream_allocation_size(CPUState *c, NcStream s);
bool nc_stream_count_vblank(CPUState *c, NcStream s);
bool nc_stream_frame_timer(CPUState *c, NcStream s);
bool nc_stream_init_shared_record(CPUState *c, NcStream s);

#endif
