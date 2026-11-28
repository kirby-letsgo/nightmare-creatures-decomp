#ifndef NC_DECOMP_STREAM_RING_H
#define NC_DECOMP_STREAM_RING_H

#include "port/recomp.h"

/* The Psy-Q libcd streaming ring (StSetRing ... StCdInterrupt) in the FMV players
 * STREAM1-3.EXE (src/decomp/stream_ring.c). Each ring slot is a 32-byte sector header whose
 * first halfword is its state: 0 free, 1 frame complete, 2 frame ready, 3 sector read,
 * 4 frame handed out. Sector payloads (504 words) follow the slot table. */
typedef struct {
    /* routines */
    u32 set_ring, clear_ring, read2, ready_handler, data_handler, get_backloc, set_stream,
        free_ring, init_ring, get_next, set_mask, interrupt;
    /* libcd callees */
    u32 ready, ready_callback, control, data_callback, int_to_pos, pos_to_int, mem2mem, dma_execute;
    /* ring state */
    u32 ring_base, ring_size, read_index, ready_index, write_index, end_flag, rgb24, emulate,
        emulated, status, busy_flag, frame_sector, frame_no, func1, func2, mask_mode, start_frame,
        end_frame, read2_mode, last_pos, last_frame, sector, channel, next_channel, dest;
    /* pointers to hardware registers */
    u32 cd_index, cd_request, cd_data, com_delay, cd_delay, busy_register, dma_control;
} StreamRingLayout;

extern const StreamRingLayout nc_stream1_ring;  /* STREAM1.EXE */
extern const StreamRingLayout nc_stream23_ring; /* STREAM2.EXE and STREAM3.EXE */

bool nc_stream_set_ring(CPUState *c, const StreamRingLayout *l);         /* StSetRing */
bool nc_stream_clear_ring(CPUState *c, const StreamRingLayout *l);       /* StClearRing */
bool nc_stream_read2(CPUState *c, const StreamRingLayout *l);            /* CdRead2 */
bool nc_stream_get_backloc(CPUState *c, const StreamRingLayout *l);      /* StGetBackloc */
bool nc_stream_set_stream(CPUState *c, const StreamRingLayout *l);       /* StSetStream */
bool nc_stream_free_ring(CPUState *c, const StreamRingLayout *l);        /* StFreeRing */
bool nc_stream_init_ring_status(CPUState *c, const StreamRingLayout *l); /* init_ring_status */
bool nc_stream_get_next(CPUState *c, const StreamRingLayout *l);         /* StGetNext */
bool nc_stream_set_mask(CPUState *c, const StreamRingLayout *l);         /* StSetMask */
bool nc_stream_cd_interrupt(CPUState *c, const StreamRingLayout *l);     /* StCdInterrupt */

#endif
