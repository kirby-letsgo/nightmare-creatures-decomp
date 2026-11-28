#ifndef NC_DECOMP_STREAM_LIBC_H
#define NC_DECOMP_STREAM_LIBC_H

#include "port/recomp.h"

/* STREAM1.EXE, STREAM2.EXE and STREAM3.EXE (the FMV players): Psy-Q C library and the
 * InitHeap BIOS stub. `stream` selects the executable: 0, 1 or 2 for STREAM1-3. STREAM2
 * and STREAM3 link the library at the same addresses; STREAM1's is 0x28 bytes later. */

bool nc_stream_change_case(CPUState *c, unsigned stream, bool uppercase);
bool nc_stream_put_char(CPUState *c, unsigned stream);
bool nc_stream_format_output(CPUState *c, unsigned stream);
bool nc_stream_copy_string(CPUState *c);
bool nc_stream_append_string(CPUState *c, unsigned stream);
bool nc_stream_bios_init_heap(CPUState *c);
void nc_stream_longjmp(CPUState *c);

#endif
