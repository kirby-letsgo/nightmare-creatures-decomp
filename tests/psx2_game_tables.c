/* Function tables for the PSX2.EXE game test: everything is interpreted except SetSp. An
 * interpreted call only ends when the caller's sp comes back, which a stack switch never does,
 * so game code calls the native switch (as the release build does). */
#include "decomp/launcher.h"
#include "decomp/psx2_game.h"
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
/* RCpolyGT3A and RCpolyGT4A recurse with their return addresses kept in their own work stack
 * ($a3), never moving $sp: an interpreted call from native code ends at the first return to
 * its return address with $sp unchanged, which an inner recursive call (from the same call
 * site) also is, so native callers call them natively too. Sorted by address. */
static void rc_poly_gt3a(CPUState *c) {
    if (!nc_psx2_8007AE8C(c))
        interp_call(c, 0x8007AE8Cu); /* declined (budget): its recursive calls come back here */
}

static void rc_poly_gt4a(CPUState *c) {
    if (!nc_psx2_8007B32C(c))
        interp_call(c, 0x8007B32Cu);
}

const NcFuncEntry psx2_exe_table[] = {
    {0x80073DACu, set_sp},
    {0x8007AE8Cu, rc_poly_gt3a},
    {0x8007B32Cu, rc_poly_gt4a},
};
const unsigned psx2_exe_table_len = 3;
