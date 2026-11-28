/* Function tables for the PSX2.EXE game test: everything is interpreted except SetSp. An
 * interpreted call only ends when the caller's sp comes back, which a stack switch never does,
 * so game code calls the native switch (as the release build does). */
#include "decomp/launcher.h"
#include "port/interp.h"
#include "port/recomp.h"

static void set_sp(CPUState *c) {
    if (!nc_launcher_switch_stack(c))
        interp_call(c, 0x80073DACu);
}

#define NC_EMPTY_TABLE(mod)                                                                        \
    const NcFuncEntry mod##_table[1];                                                              \
    const unsigned mod##_table_len = 0;
NC_EMPTY_TABLE(slus_005_82)
NC_EMPTY_TABLE(psx_exe)
NC_EMPTY_TABLE(credits_exe)
NC_EMPTY_TABLE(stream1_exe)
NC_EMPTY_TABLE(stream2_exe)
NC_EMPTY_TABLE(stream3_exe)
const NcFuncEntry psx2_exe_table[] = {{0x80073DACu, set_sp}};
const unsigned psx2_exe_table_len = 1;
