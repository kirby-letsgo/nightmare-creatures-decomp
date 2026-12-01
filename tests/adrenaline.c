/* Compare the hit refill and HUD reset against the user's disc at every budget. The gauge
 * update itself is a readable routine (src/decomp/game/hud.c), checked by tests/psx2_game.c. */
#include "decomp/adrenaline.h"
#include "credits_compare.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/game_vars.h"
#include "port/interp.h"
#include "port/patches.h"
#include "port/runtime.h"
#include <stdio.h>

static bool hit_refills(void) {
    const u32 actor = 0x80120000;
    const u32 kinds[] = {0, 15, 39, 40, 41, 42, 0x10028, ~0u};
    CPUState cpu = {0};
    for (unsigned r = 1; r < 32; ++r)
        cpu.r[r] = r * 0x10203u;
    cpu.r[29] = 0x801fe000;
    cpu.r[31] = 0x80010000;
    for (unsigned role = 0; role < 3; ++role) {
        cpu.r[4] = role ? actor : 0;
        MEM_W32(actor + 0x2c8, 0x84002000 | (role == 2));
        for (unsigned k = 0; k < sizeof kinds / sizeof kinds[0]; ++k) {
            cpu.r[5] = kinds[k];
            /* Every budget up to past the longest path (38 cycles), then an unhurried one. */
            for (int budget = 1; budget <= 41; ++budget) {
                cpu.budget = budget <= 40 ? budget : 4096;
                const u16 flags = 0x81e3 ^ (k << 4);
                MEM_W16(0x800cbff8, flags);
                MEM_W16(0x800cbffe, 777);
                MEM_W16(ADDR_ADRENALINE, 9);
                bool refill = role != 2 && kinds[k] != 40 && kinds[k] != 41;
                if (!compare(cpu, 0x80052b80, nc_refill_hit_adrenaline, 0) ||
                    MEM_R16(ADDR_ADRENALINE) != (refill ? 256 : 9) ||
                    MEM_R16(0x800cbff8) != (refill ? flags & ~0x60u : flags) ||
                    MEM_R16(0x800cbffe) != (refill ? 0 : 777))
                    return false;
            }
        }
    }
    for (cpu.budget = 1; cpu.budget <= 13; ++cpu.budget) {
        MEM_W16(0x800cbffe, 0x1234);
        MEM_W16(0x800cbff8, 0xffff);
        if (!compare(cpu, 0x800562a0, nc_clear_adrenaline_hud, 0))
            return false;
    }
    return true;
}

int main(int argc, char **argv) {
    if (argc != 2)
        return 1;
    FILE *disc = fopen(argv[1], "rb");
    if (!disc)
        return 77;
    fclose(disc);
    ExecInfo exe;
    if (!disc_open(argv[1]) || !exe_load("cdrom:\\PSX2.EXE;1", &exe))
        return 1;
    if (!hit_refills()) {
        fprintf(stderr, "hit adrenaline refill comparison failed\n");
        return 1;
    }
    disc_close();
    return 0;
}
