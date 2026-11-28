/* The FMV players' MDEC library (DecDCT*, MDEC_*, timeout) and their DMA helpers (mem2mem,
 * dma_execute). STREAM1.EXE, STREAM2.EXE and STREAM3.EXE share one implementation through
 * StreamMdecLayout. */
#ifndef NC_DECOMP_STREAM_MDEC_H
#define NC_DECOMP_STREAM_MDEC_H

#include "port/recomp.h"

typedef struct {
    /* Entry points, for return addresses and calls between the routines. */
    u32 dct_reset, dct_get_env, dct_put_env, dct_in, dct_in_sync, dct_out_sync;
    u32 dct_in_callback, dct_out_callback;
    u32 mdec_reset, mdec_in, mdec_out, mdec_in_sync, mdec_out_sync, mdec_status, timeout;
    u32 mem2mem, dma_execute;
    /* Other library routines. */
    u32 reset_callback, dma_callback, print;
    /* The quantization packet (command word, luminance and chrominance tables) and the scale
     * packet (command word, 32 words of IDCT coefficients). */
    u32 iq_packet, scale_packet;
    /* Pointers to the DMA0/DMA1 MADR, BCR and CHCR, MDEC0, MDEC1 and DPCR registers. */
    u32 registers;
    /* printf formats and the sync routines' names. */
    u32 reset_message, in_sync_name, out_sync_name;
    u32 timeout_format, timeout_dma_format, timeout_status_format;
    /* dma_execute: pointers to the CD-ROM status register, DPCR and DICR, and its message. */
    u32 cd_status, dma_control, dma_interrupt, dma_busy_message;
} StreamMdecLayout;

#define NC_STREAM_MDEC_ROUTINES(X, m)                                                              \
    X(m, dct_reset)                                                                                \
    X(m, dct_get_env)                                                                              \
    X(m, dct_put_env)                                                                              \
    X(m, dct_buf_size)                                                                             \
    X(m, dct_in)                                                                                   \
    X(m, dct_in_sync)                                                                              \
    X(m, dct_out_sync)                                                                             \
    X(m, dct_in_callback)                                                                          \
    X(m, dct_out_callback)                                                                         \
    X(m, mdec_reset)                                                                               \
    X(m, mdec_in)                                                                                  \
    X(m, mdec_out)                                                                                 \
    X(m, mdec_in_sync)                                                                             \
    X(m, mdec_out_sync)                                                                            \
    X(m, mdec_timeout)                                                                             \
    X(m, mem2mem)                                                                                  \
    X(m, dma_execute)

#define NC_STREAM_MDEC_DECLARE(m, name) bool nc_##m##_##name(CPUState *c);
NC_STREAM_MDEC_ROUTINES(NC_STREAM_MDEC_DECLARE, stream1)
NC_STREAM_MDEC_ROUTINES(NC_STREAM_MDEC_DECLARE, stream2)
NC_STREAM_MDEC_ROUTINES(NC_STREAM_MDEC_DECLARE, stream3)
#undef NC_STREAM_MDEC_DECLARE

#endif
