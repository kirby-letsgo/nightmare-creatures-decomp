/* The FMV players' copy of LIBGS unpack_packet: expands one TMD primitive into the 0x78-byte
 * unpacked form that ReadTMD returns. STREAM1.EXE, STREAM2.EXE and STREAM3.EXE share one
 * implementation through StreamPacketLayout. */
#ifndef NC_DECOMP_STREAM_PACKET_H
#define NC_DECOMP_STREAM_PACKET_H

#include "port/recomp.h"

enum { STREAM_PACKET_KINDS = 16 };

typedef struct {
    u32 entry, memset, graph_debug, print;
    /* The debug name printed for each primitive kind (in code order) at graph debug level 2,
     * and the format for an unsupported primitive. */
    u32 kind_names[STREAM_PACKET_KINDS], unsupported_format;
} StreamPacketLayout;

bool nc_stream1_unpack_packet(CPUState *c);
bool nc_stream2_unpack_packet(CPUState *c);
bool nc_stream3_unpack_packet(CPUState *c);

#endif
