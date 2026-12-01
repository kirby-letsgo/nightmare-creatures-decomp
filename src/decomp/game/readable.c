#include "decomp/game/readable.h"
#include "port/runtime.h"

void (*nc_cost_hook)(u32 address);

_Noreturn void nc_guest_unmapped(u32 address) {
    NC_FATAL("readable routine reached 0x%08X, which is not RAM", address);
}
