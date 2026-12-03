/* The hit routine's callees that remain instruction-for-instruction routines: the hit animation
 * reset, the death state and the actor state, against the user's disc at every budget. The hit
 * itself and its damage are readable routines (src/decomp/game/combat.c), checked by
 * tests/psx2_game.c and tests/base_damage.c. */
#include "decomp/damage.h"
#include "credits_compare.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/game_vars.h"
#include "port/interp.h"
#include <stdio.h>

static const u32 target = 0x80120000, rules = 0x80130000;

static bool hit_animation_reset(void) {
    CPUState cpu = {0};
    for (unsigned r = 1; r < 32; ++r)
        cpu.r[r] = 0x12345u * r;
    cpu.r[4] = cpu.r[17] = target;
    cpu.r[28] = 0x80140000;
    cpu.r[31] = 0x80010000;
    for (cpu.budget = 1; cpu.budget <= 16; ++cpu.budget) {
        memset(nc_ram + (target & (RAM_SIZE - 1)), 0xa5, 0x400);
        if (!compare(cpu, 0x80039964, nc_reset_hit_animation, 0))
            return false;
    }
    return true;
}

/* Each effect call records its four arguments in the actor's test buffer.
 * The original caller and the C caller both execute this guest test stub. */
static bool death_transitions(void) {
    const u32 recorder[] = {
        0x00074100, /* sll t0,a3,4 */
        0x01044021, /* addu t0,t0,a0 */
        0xad040400, /* sw a0,0x400(t0) */
        0xad050404, /* sw a1,0x404(t0) */
        0xad060408, /* sw a2,0x408(t0) */
        0xad07040c, /* sw a3,0x40c(t0) */
        0x03e00008, /* jr ra */
        0x34041234, /* ori a0,zero,0x1234 (clobber the first argument) */
    };
    for (unsigned i = 0; i < sizeof recorder / sizeof recorder[0]; ++i)
        MEM_W32(0x80058b9c + 4 * i, recorder[i]);

    CPUState c = {0};
    for (unsigned r = 1; r < 32; ++r)
        c.r[r] = 0x12345 * r;
    c.r[4] = target;
    c.r[29] = 0x801fe000;
    c.r[31] = 0x80010000;
    MEM_W32(0x8008f0c8, rules);
    const u32 flags[] = {0, 1, 0x00200001};
    const u32 masks[] = {0, 0x08000000, 0x40000000, 0x48000000, 0x88000000, 0x50000000};
    const unsigned budgets[] = {63, 99, 513, 4096};

    for (unsigned i = 0; i < sizeof flags / sizeof flags[0]; ++i)
        for (unsigned j = 0; j < sizeof masks / sizeof masks[0]; ++j)
            for (unsigned b = 0; b < sizeof budgets / sizeof budgets[0]; ++b) {
                const int index = (int)b - 2;
                bool effects = flags[i] == 1 && (masks[j] & 0x48000000) && !(masks[j] & 0x90000000);
                /* The first case runs at every budget up to past the whole routine. */
                const int first = b ? (int)budgets[b] : 1;
                const int last = b ? (int)budgets[b] : effects ? 800 : 80;
                for (int budget = first; budget <= last; ++budget) {
                    memset(nc_ram + (target & (RAM_SIZE - 1)), 0xa5, 0x800);
                    MEM_W32(target + 0x2c8, flags[i]);
                    MEM_W16(target + 0x360, (u16)index);
                    MEM_W32(rules + (u32)index * 36, masks[j]);
                    c.r[5] = b & 1 ? 15 : 0x1234;
                    c.r[6] = b & 1 ? 0x80000 : 0x100000;
                    c.budget = budget;
                    if (!compare(c, 0x8004d0cc, nc_enter_death_state, 0) ||
                        MEM_R16(target + ACTOR_HEALTH_OFFSET) ||
                        MEM_R8(target + 0x39b) != (u8)c.r[5])
                        return false;
                    for (unsigned slot = 0; slot < 48; ++slot) {
                        u32 saved = target + 0x400 + 16 * slot;
                        if (effects && slot >= 2) {
                            if (MEM_R32(saved) != target || MEM_R32(saved + 4) != 17 ||
                                MEM_R32(saved + 8) != 0x808080 || MEM_R32(saved + 12) != slot)
                                return false;
                        } else if (MEM_R32(saved) != 0xa5a5a5a5) {
                            return false;
                        }
                    }
                }
            }

    for (unsigned state = 0; state < 256; ++state)
        for (c.budget = 1; c.budget <= 16; ++c.budget) {
            memset(nc_ram + (target & (RAM_SIZE - 1)), 0xa5, 0x400);
            c.r[5] = state | 0x12340000u;
            MEM_W32(target + 0x330, 0xffffff00u | state);
            if (!compare(c, 0x8004d1a0, nc_set_actor_state, 0))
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
    if (!hit_animation_reset() || !death_transitions()) {
        fprintf(stderr, "death transition comparison failed\n");
        return 1;
    }
    disc_close();
    return 0;
}
