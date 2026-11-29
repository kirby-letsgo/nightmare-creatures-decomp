#include <stdlib.h>

#include "decomp/pad.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/hw/hw.h"
#include "port/interp.h"
#include "port/runtime.h"
#include "port/savestate.h"
#include "port/settings.h"
#include "test_clock.h"

static u8 before[RAM_SIZE], after[RAM_SIZE];
static const u32 gp = 0x80120000, packet = 0x8008f1c0, config = 0x80130000;

static CPUState initial(void) {
    CPUState cpu = {0};
    for (unsigned i = 1; i < 32; ++i)
        cpu.r[i] = i * 0x13579u;
    cpu.r[28] = gp;
    cpu.r[29] = 0x801ff000;
    cpu.r[31] = 0x80010000;
    cpu.budget = 4096;
    return cpu;
}

/* The interpreter starts from the native run's emulated time (test_clock.h). */
static bool compare(CPUState cpu, u32 entry, bool (*native)(CPUState *), int cutoff) {
    memcpy(before, nc_ram, RAM_SIZE);
    static StateIO clock;
    save_clock(&clock);
    CPUState actual = cpu;
    actual.budget = cutoff;
    CPUState low = actual;
    if (native(&low) || memcmp(&actual, &low, sizeof low) || memcmp(nc_ram, before, RAM_SIZE))
        return false;
    actual = cpu;
    if (!native(&actual))
        return false;
    memcpy(after, nc_ram, RAM_SIZE);
    if (!restore_clock(&clock))
        return false;
    interp_call(&cpu, entry);
    if (memcmp(&actual, &cpu, sizeof cpu) || memcmp(nc_ram, after, RAM_SIZE)) {
        fprintf(stderr, "%08x budget native/disc %d/%d, packet %02x/%04x\n", entry, actual.budget,
                cpu.budget, MEM_R8(packet + 1), MEM_R16(packet + 2));
        return false;
    }
    return true;
}

/* For a routine that runs at any budget: every budget from 1 to `last` (past its own
 * instructions), each from the same machine, then the case's own budget, whose result the
 * caller may check. */
static bool compare_budgets(CPUState cpu, u32 entry, bool (*native)(CPUState *), int last) {
    static StateIO base;
    save_clock(&base);
    for (int budget = 1; budget <= last; budget++) {
        CPUState low = cpu;
        low.budget = budget;
        if (!restore_clock(&base) || !compare(low, entry, native, 0)) {
            fprintf(stderr, "%08x differs at budget %d\n", entry, budget);
            return false;
        }
    }
    return restore_clock(&base) && compare(cpu, entry, native, 0);
}

static bool player_source(u32 flags) {
    const u32 actor = 0x80160000, records = 0x80170000;
    bool sequence = (flags & 0x30) != 0;
    CPUState input = initial();
    input.r[3] = flags;
    input.r[31] = sequence ? 0x80044784 : 0x80044780;
    MEM_W32(gp + 0x244, config);
    MEM_W32(config, flags);
    MEM_W32(packet, 0xbfef4100);      /* port one: 0x4010 */
    MEM_W32(packet + 34, 0xfd5f4100); /* port two: 0x02a0 */
    MEM_W32(gp + 0x184, records);
    MEM_W32(gp + 0x188, 0);
    MEM_W8(gp + 0x3f8, 3);
    MEM_W32(records, 0x77048080);
    MEM_W16(0x800d7c26, 0); /* save buttons and return before movement processing */
    memcpy(before, nc_ram, RAM_SIZE);

    CPUState low = input;
    low.budget = 7;
    CPUState native = low;
    if (nc_player_input_source(&native) != 0x80044754 || memcmp(&native, &low, sizeof low) ||
        memcmp(before, nc_ram, RAM_SIZE))
        return false;
    native = input;
    u32 buttons = sequence ? 0x8080 : 0x02a04010;
    if (nc_player_input_source(&native) != input.r[31] || native.r[2] != buttons ||
        native.r[17] != (sequence ? buttons : input.r[17]))
        return false;
    memcpy(after, nc_ram, RAM_SIZE);
    memcpy(nc_ram, before, RAM_SIZE);
    CPUState guest = input;
    interp_call(&guest, 0x80044754);
    if (memcmp(&guest, &native, sizeof guest) || memcmp(nc_ram, after, RAM_SIZE))
        return false;

    /* With a centered modern stick the hook clears live direction bits.
     * Sequence direction bits pass through untouched. Exercise the caller
     * at both sides of the budget cutoff after its 16-cycle prologue. */
    bios_set_pad(0);
    for (unsigned modern = 0; modern < 2; ++modern) {
        settings.controls = modern ? CONTROLS_MODERN : CONTROLS_TANK;
        for (int budget = 23; budget <= 24; ++budget) {
            memcpy(nc_ram, before, RAM_SIZE);
            CPUState cpu = initial();
            cpu.r[4] = actor;
            cpu.budget = budget;
            nc_set_module(NC_MOD_PSX2);
            nc_call(&cpu, 0x80044724);
            nc_set_module(NC_MOD_NONE);
            u32 expected = modern && !sequence ? buttons & ~0xf0u : buttons;
            if (MEM_R32(actor + 0x2f8) != expected)
                return false;
        }
    }
    settings.controls = CONTROLS_TANK;
    return true;
}

static bool player_button_suppression(void) {
    const u32 actor = 0x80160000;
    const u32 flags[] = {0,          0xfe87ffff, 0x00080000, 0x00100000,
                         0x00200000, 0x00400000, 0x01000000, 0xffffffff};
    for (unsigned i = 0; i < sizeof flags / sizeof flags[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = actor;
        cpu.r[31] = i < 2 ? 0x800448fc : 0x800448f4;
        cpu.budget = 8;
        MEM_W32(actor + 0x2c8, flags[i]);
        if (!compare(cpu, 0x800448e0, nc_check_player_button_suppression, 7))
            return false;
    }
    return true;
}

static bool player_button_presses(void) {
    const u32 actor = 0x80160000;
    const struct {
        u32 buttons, mask, previous;
    } cases[] = {
        {0xffffffff, 0, 0x55555555}, {0x80, 0x100, 0},   {0x100, 0x100, 0x100},
        {0x100, 0x100, 0x80},        {0x10, 0x30, 0x20}, {0x10, 0x30, 0x80},
        {0xffffffff, 0x80000000, 1},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = actor;
        cpu.r[5] = cases[i].buttons;
        cpu.r[6] = cases[i].mask;
        cpu.budget = 15;
        MEM_W32(actor + 0x2f8, cases[i].previous);
        if (!compare_budgets(cpu, 0x800445ac, nc_record_player_button_press, 16))
            return false;
    }
    return true;
}

static bool l2_repeat_reset(void) {
    const u32 actor = 0x80160000;
    const struct {
        u32 buttons, previous;
    } cases[] = {{0, 0x100}, {0x1000000, 0}, {0x180, 0x100}, {0x180, 0x80}};
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = actor;
        cpu.r[5] = cases[i].buttons;
        cpu.budget = 29;
        MEM_W32(actor + 0x2f8, cases[i].previous);
        MEM_W32(0x800cbff8, 0xabcd1234);
        if (!compare_budgets(cpu, 0x800445dc, nc_reset_repeat_on_l2_press, 32))
            return false;
    }
    return true;
}

static bool finish_player_r2_check(CPUState *cpu) {
    if (!nc_check_player_r2_press(cpu))
        return false;
    interp_resume_exe(cpu, cpu->r[2] ? 0x8004463c : 0x80044674);
    return true;
}

static bool finish_player_r2_action(CPUState *cpu) {
    const u32 resume = nc_dispatch_player_r2_action(cpu);
    if (resume == 0x8004468c)
        return false;
    interp_resume_exe(cpu, resume);
    return true;
}

static bool player_r2_press(void) {
    const u32 actor = 0x80160000;
    const struct {
        u32 buttons, previous;
        bool pressed;
    } cases[] = {
        {0, 0x200, false},
        {0x02000000, 0, false},
        {0x300, 0x200, false},
        {0x80000380, 0x100, true},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = actor;
        cpu.r[5] = cases[i].buttons;
        cpu.r[31] = 0;
        MEM_W32(actor + 0x2f8, cases[i].previous);
        MEM_W16(0x800cbff4, 0); /* action check returns immediately */
        MEM_W32(0x800cbff8, 0xabcd1234);
        if (!compare(cpu, 0x8004460c, finish_player_r2_check, 26) ||
            MEM_R16(0x800cbffa) != (cases[i].pressed ? 0 : 0xabcd))
            return false;

        MEM_W32(actor + 0x2f8, cases[i].previous);
        MEM_W32(0x800cbff8, 0xabcd1234);
        MEM_W8(actor + 0x38a, 4); /* action routine takes its early return */
        if (!compare(cpu, 0x8004468c, finish_player_r2_action, 28) ||
            MEM_R16(0x800cbffa) != (cases[i].pressed ? 0 : 0xabcd) ||
            MEM_R32(actor + 0x2f8) !=
                (cases[i].pressed ? cases[i].buttons & ~0x300u : cases[i].previous))
            return false;
    }
    return true;
}

static bool r2_action_destination(CPUState *cpu) {
    return nc_player_r2_action_result(cpu) == cpu->r[31];
}

static bool player_r2_action_call(void) {
    const u32 actor = 0x80160000;
    const u32 previous[] = {0, 0x200};
    for (unsigned i = 0; i < sizeof previous / sizeof previous[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = 0x80161000;
        cpu.r[16] = actor;
        cpu.r[17] = 0x8200;
        cpu.r[31] = 0x800450b4;
        MEM_W32(actor + 0x2f8, previous[i]);
        MEM_W8(actor + 0x38a, 4);
        MEM_W16(0x800cbffa, 0xbeef);
        if (!compare(cpu, 0x800450a8, nc_call_player_r2_action, 3))
            return false;

        cpu.r[2] = previous[i] ? 0 : 1;
        cpu.r[31] = cpu.r[2] ? 0x800451e8 : 0x800450bc;
        cpu.budget = 3;
        if (!compare(cpu, 0x800450b4, r2_action_destination, 2))
            return false;
    }
    return true;
}

static bool square_heading_destination(CPUState *cpu) {
    const u32 destination = cpu->r[31];
    return nc_player_square_heading(cpu) == destination;
}

static bool square_scan_call(CPUState *cpu) {
    return nc_call_player_square_scan(cpu, cpu->r[20] != 0);
}

static bool square_scan_destination(CPUState *cpu) {
    return nc_player_square_scan_result(cpu, cpu->r[20] != 0) == cpu->r[31];
}

static bool player_square_scans(void) {
    for (unsigned slot = 0; slot < 320; ++slot)
        MEM_W32(0x800cf184 + 4 * slot, 0);
    for (unsigned flagged = 0; flagged < 2; ++flagged) {
        CPUState cpu = initial();
        cpu.r[4] = 0x80161000;
        cpu.r[16] = 0x80160000;
        cpu.r[20] = flagged;
        cpu.r[31] = flagged ? 0x80045134 : 0x8004510c;
        MEM_W32(cpu.r[16] + 0x2c8, flagged ? 0x8000 : 0);
        if (!compare(cpu, flagged ? 0x8004512c : 0x80045104, square_scan_call, 2))
            return false;
        for (unsigned found = 0; found < 2; ++found) {
            cpu.r[2] = found ? 0x80162000 : 0;
            cpu.r[31] =
                flagged ? (found ? 0x8004513c : 0x8004514c) : (found ? 0x800451e8 : 0x80045114);
            cpu.budget = 3;
            if (!compare(cpu, flagged ? 0x80045134 : 0x8004510c, square_scan_destination, 2))
                return false;
        }
    }
    return true;
}

static bool square_actor_scan_destination(CPUState *cpu) {
    return nc_player_square_actor_scan_result(cpu) == cpu->r[31];
}

static bool player_square_actor_scans(void) {
    const u32 candidate = 0x80162000;
    for (unsigned count = 0; count <= 1; ++count) {
        CPUState cpu = initial();
        cpu.r[4] = 0x80161000;
        cpu.r[16] = 0x80160000;
        cpu.r[31] = 0x8004511c;
        MEM_W32(0x8008eef0, count);
        MEM_W32(0x8009af44, candidate);
        MEM_W32(candidate + 0x2c8, 0);
        if (!compare(cpu, 0x80045114, nc_call_player_square_actor_scan, 2))
            return false;
    }
    for (unsigned found = 0; found < 2; ++found) {
        CPUState cpu = initial();
        const int cycles = found ? 2 : 4;
        cpu.r[2] = found;
        cpu.r[31] = found ? 0x800451e8 : 0x8004514c;
        cpu.budget = cycles + 1;
        if (!compare(cpu, 0x8004511c, square_actor_scan_destination, cycles))
            return false;
    }
    return true;
}

static bool player_square_headings(void) {
    const u32 actor = 0x80160000, pose = 0x80162000, linked = 0x80163000;
    const struct {
        u32 heading, offset, flags, action_flags, destination;
    } cases[] = {
        {0x7fff, 1, 0x8000, 8, 0x8004512c},
        {0xffff, 2, 0, 8, 0x8004514c},
        {0x12345678, 0x4321, 1, 0x10, 0x80045104},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = 0x80161000;
        cpu.r[16] = actor;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 36;
        MEM_W32(actor + 0x20, pose);
        MEM_W32(pose + 4, linked);
        MEM_W32(pose + 0x48, cases[i].heading);
        MEM_W32(linked + 0x40, cases[i].offset);
        MEM_W32(actor + 0x2c8, cases[i].flags);
        MEM_W32(actor + 0x330, cases[i].action_flags);
        MEM_W32(actor + 0x2d8, 0xdeadbeef);
        if (!compare(cpu, 0x800450d0, square_heading_destination, 35))
            return false;
    }
    return true;
}

static bool player_r2_returns(void) {
    const struct {
        u32 entry, buttons;
        bool alias_saved_s1;
    } cases[] = {
        {0x80044674, 0xffff0300, false},
        {0x800446d4, 0xffff0300, false},
        {0x800446c4, 0x300, false},
        {0x800446c4, 0xfedcffff, true},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const u32 sp = cpu.r[29];
        const bool record = cases[i].entry == 0x800446c4;
        const int cutoff = record ? 16 : 12;
        cpu.r[16] = cases[i].alias_saved_s1 ? sp + 0x14 - 0x2f8 : 0x80160000;
        cpu.r[17] = cases[i].buttons;
        MEM_W32(cpu.r[16] + 0x2f8, 0xdeadbeef);
        MEM_W32(sp + 0x10, 0x87654321);
        MEM_W32(sp + 0x14, 0x12345678);
        MEM_W32(sp + 0x18, 0); /* stop at the restored return address */
        memcpy(before, nc_ram, RAM_SIZE);
        cpu.budget = cutoff;
        CPUState native = cpu;
        if (nc_leave_player_r2(&native, record) || memcmp(&cpu, &native, sizeof cpu) ||
            memcmp(before, nc_ram, RAM_SIZE))
            return false;
        native.budget = ++cpu.budget;
        if (!nc_leave_player_r2(&native, record))
            return false;
        memcpy(after, nc_ram, RAM_SIZE);
        memcpy(nc_ram, before, RAM_SIZE);
        interp_resume_exe(&cpu, cases[i].entry);
        if (memcmp(&cpu, &native, sizeof cpu) || memcmp(after, nc_ram, RAM_SIZE))
            return false;
    }
    return true;
}

static bool face_press(CPUState *cpu) {
    return nc_check_player_face_press(cpu, cpu->r[20], cpu->r[21]);
}

static bool direct_triangle_destination(CPUState *cpu) {
    const u32 destination = cpu->r[31];
    return nc_player_triangle_direct_action(cpu) == destination;
}

static bool player_direct_triangle_checks(void) {
    const struct {
        u32 buttons, previous, flags, first, second, destination;
    } cases[] = {
        {0x2000, 0, 0x8000, 0, 0, 0x800451d4}, {0x3000, 0x1001, 0, 0, 0, 0x800451d4},
        {0x1000, 0, 0x8000, 0, 0, 0x80045194}, {0x3000, 1, 0, 7, 2, 0x800451e8},
        {0x3000, 1, 0, 1, 7, 0x800451e8},      {0x3000, 1, 0xffff7fff, 1, 2, 0x800451e8},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const u32 actor = 0x80160000;
        cpu.r[4] = 0x80161000;
        cpu.r[16] = actor;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 52;
        MEM_W32(cpu.r[4] + 0x2f8, cases[i].previous);
        MEM_W32(actor + 0x2c8, cases[i].flags);
        MEM_W32(actor + 0x264, 7);
        MEM_W32(actor + 0xa0, cases[i].first);
        MEM_W32(actor + 0x98, cases[i].second);
        MEM_W8(actor + 0x39b, 0x45);
        MEM_W32(0x800ce9c8, 0xffffffff);
        if (!compare(cpu, 0x80044de4, direct_triangle_destination, 51))
            return false;
    }
    return true;
}

static bool circle_triangle_destination(CPUState *cpu) {
    const u32 destination = cpu->r[31];
    return nc_player_circle_triangle_check(cpu) == destination;
}

static bool player_circle_triangle_checks(void) {
    const struct {
        u32 buttons, flags, previous, destination;
    } cases[] = {
        {0x30000000, 0x8000, 0x1000, 0x80045020}, {0x1040, 0, 0, 0x80045020},
        {0x3040, 0x8000, 0, 0x8004500c},          {0x2000, 0, 0x18, 0x80044f04},
        {0x3040, 0, 0x1001, 0x80044f04},          {0xffff3040, 0xffff7fff, 0x2000, 0x80044e74},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 30;
        MEM_W32(cpu.r[16] + 0x2c8, cases[i].flags);
        MEM_W32(cpu.r[16] + 0x2f8, cases[i].previous);
        if (!compare(cpu, 0x80044e40, circle_triangle_destination, 29))
            return false;
    }
    return true;
}

static bool triangle_action_destination(CPUState *cpu) {
    return nc_player_triangle_action_check(cpu) == cpu->r[31];
}

static bool player_triangle_action_checks(void) {
    const struct {
        u8 action;
        u32 expected, flags, destination;
    } cases[] = {
        {0x13, 0x13, 0x8000, 0x800451d0},  {0x11, 0x13, 0, 0x800451d0},
        {0x12, 0x13, 0, 0x800451d0},       {1, 0x13, 0x8000, 0x80044ee8},
        {1, 0x13, 0xffff7fff, 0x80044eb4}, {0xff, 0xffffffff, 0, 0x80044ef4},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[2] = cases[i].expected;
        cpu.r[16] = 0x80160000;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 21;
        MEM_W8(cpu.r[16] + 0x39b, cases[i].action);
        MEM_W32(cpu.r[16] + 0x2c8, cases[i].flags);
        if (!compare(cpu, 0x80044e74, triangle_action_destination, 20))
            return false;
    }
    return true;
}

static bool triangle_action_one_destination(CPUState *cpu) {
    const u32 destination = cpu->r[31];
    return nc_player_triangle_action_one(cpu) == destination;
}

static bool player_input_action_changes(void) {
    const struct {
        u8 current;
        u32 requested, flags;
    } cases[] = {
        {0x13, 0x13, 0xffffffff},
        {1, 0x11, 0x963ac75b},
        {0x12, 0x112, 0x18},
        {0xff, 0, 0xa5a50000},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const u32 actor = 0x80160000;
        cpu.r[4] = actor;
        cpu.r[5] = cases[i].requested;
        cpu.budget = 19;
        MEM_W8(actor + 0x39b, cases[i].current);
        MEM_W8(actor + 0x39c, 0x23);
        MEM_W8(actor + 0x38a, 0x45);
        MEM_W8(actor + 0x38e, 0x67);
        MEM_W32(actor + 0x330, cases[i].flags);
        if (!compare_budgets(cpu, 0x800446ec, nc_set_player_input_action, 20))
            return false;
    }
    return true;
}

static bool player_triangle_action_one_checks(void) {
    const struct {
        u32 first, second, destination;
    } cases[] = {
        {0x80000001, 1, 0x80044ed4},
        {1, 0x80000001, 0x80044ed4},
        {1, 0xffffffff, 0x80044ec4},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = 0x80160000;
        MEM_W32(cpu.r[4] + 0x264, 0x80000001);
        MEM_W32(cpu.r[4] + 0xa0, cases[i].first);
        MEM_W32(cpu.r[4] + 0x98, cases[i].second);
        cpu.budget = 19;
        if (!compare_budgets(cpu, 0x8004457c, nc_check_player_action_words, 20))
            return false;

        cpu.r[16] = cpu.r[4];
        cpu.r[4] = 0;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 23;
        if (!compare(cpu, 0x80044eb4, triangle_action_one_destination, 22))
            return false;
    }
    return true;
}

static bool apply_triangle_action(CPUState *cpu) {
    return nc_apply_triangle_action(cpu, cpu->r[20]);
}

static bool player_triangle_action_calls(void) {
    const struct {
        u32 entry, action;
        int cutoff;
    } cases[] = {
        {0x80044ec4, 0x11, 22},
        {0x80044ed4, 0x12, 23},
        {0x80044ee8, 0x13, 25},
        {0x80044ef4, 0x13, 22},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        const u32 actor = 0x80160000, argument = 0x80161000;
        for (unsigned same = 0; same < 2; ++same) {
            CPUState cpu = initial();
            cpu.r[16] = actor;
            cpu.r[4] = argument;
            cpu.r[20] = cases[i].entry;
            cpu.r[31] = 0x800451d4;
            cpu.budget = cases[i].cutoff + 1;
            MEM_W32(0x800ce9c8, 0x11223344);
            for (u32 addr = actor; addr <= argument; addr += 0x1000) {
                MEM_W8(addr + 0x39b, same ? cases[i].action : 1);
                MEM_W8(addr + 0x39c, 0x55);
                MEM_W8(addr + 0x38a, 0x91);
                MEM_W8(addr + 0x38e, 0x92);
                MEM_W32(addr + 0x330, 0xffffffff);
            }
            if (!compare(cpu, cases[i].entry, apply_triangle_action, cases[i].cutoff))
                return false;
        }
    }
    return true;
}

static bool direction_action_destination(CPUState *cpu) {
    return nc_player_direction_action_check(cpu) == cpu->r[31];
}

static bool player_direction_action_checks(void) {
    const struct {
        u8 action;
        u32 expected, buttons, destination;
    } cases[] = {
        {0x13, 0x13, 0x50, 0x800451d0}, {0x11, 0x13, 0x10, 0x800451d0},
        {0x12, 0x13, 0x40, 0x800451d0}, {0x10, 0x13, 0x50, 0x80044f2c},
        {0x14, 0x13, 0x40, 0x80044fc8}, {0, 0x13, 0xffff0000, 0x80044fc8},
        {0xff, 0xff, 0x10, 0x800451d0}, {0xff, 0xffffffff, 0x10, 0x80044f2c},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[2] = cases[i].expected;
        cpu.r[16] = 0x80160000;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 13;
        MEM_W8(cpu.r[16] + 0x39b, cases[i].action);
        if (!compare(cpu, 0x80044f04, direction_action_destination, 12))
            return false;
    }
    return true;
}

static bool up_stick_destination(CPUState *cpu) {
    return nc_player_up_stick_bounds(cpu) == cpu->r[31];
}

static bool player_up_stick_bounds(void) {
    const struct {
        u8 y, x, low, high;
        u32 destination;
    } cases[] = {
        {0xff, 0, 0x40, 0xc0, 0x800451d0},    {0x80, 0x81, 0x40, 0xc0, 0x80044f94},
        {0x7f, 0x3f, 0x40, 0xc0, 0x80044f94}, {0x7f, 0x40, 0x40, 0xc0, 0x80044f94},
        {0x7f, 0x81, 0x40, 0xc0, 0x800451d0}, {0x7f, 0xc0, 0x40, 0xc0, 0x80044f90},
        {0x7f, 0xff, 0x40, 0xc0, 0x80044f90}, {0, 0x80, 0xc0, 0x40, 0x80044f94},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[17] = 0xffff0010;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 38;
        MEM_W32(gp + 0x244, config);
        MEM_W8(config + 0x1f, 0x80);
        MEM_W8(config + 0x1a, cases[i].low);
        MEM_W8(config + 0x1c, cases[i].high);
        MEM_W8(0x8008f1b4, cases[i].y);
        MEM_W8(0x8008f1b0, cases[i].x);
        MEM_W32(cpu.r[16] + 0x398, 0x77665544);
        if (!compare(cpu, 0x80044f2c, up_stick_destination, 37))
            return false;
    }
    return true;
}

static bool player_up_entry(CPUState *cpu) {
    return nc_player_up_action(cpu, true) == cpu->r[31];
}

static bool player_up_resume(CPUState *cpu) {
    return nc_player_up_action(cpu, false) == cpu->r[31];
}

static bool player_up_actions(void) {
    const struct {
        u32 buttons;
        u8 sample, threshold;
        u32 destination;
    } cases[] = {
        {0, 0, 1, 0x80044fc8},          {0x40, 0, 1, 0x80044fc8},    {0x50, 0x7f, 0x80, 0x800451d0},
        {0x10, 0x80, 0x80, 0x80044fc4}, {0x10, 0xff, 1, 0x80044fc4}, {0x10, 0xfe, 0xff, 0x800451d0},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        for (unsigned full = 0; full < 2; ++full) {
            CPUState cpu = initial();
            cpu.r[16] = 0x80160000;
            cpu.r[17] = 0xffff0000 | (cases[i].buttons ^ (full ? 0 : 0x10));
            cpu.r[2] = full ? !(cases[i].buttons & 0x10) : cases[i].buttons & 0x10;
            cpu.r[31] = cases[i].destination;
            const int cutoff = full ? 19 : 18;
            cpu.budget = cutoff + 1;
            MEM_W32(gp + 0x244, config);
            MEM_W8(config + 0x1f, cases[i].threshold);
            MEM_W8(0x8008f1b4, cases[i].sample);
            MEM_W32(cpu.r[16] + 0x398, 0x77665544);
            if (!compare(cpu, full ? 0x80044f90 : 0x80044f94,
                         full ? player_up_entry : player_up_resume, cutoff))
                return false;
        }
    }
    return true;
}

static bool down_shoulder_entry(CPUState *cpu) {
    return nc_player_down_shoulder_action(cpu, true) == cpu->r[31];
}

static bool down_shoulder_resume(CPUState *cpu) {
    return nc_player_down_shoulder_action(cpu, false) == cpu->r[31];
}

static bool player_down_shoulder_actions(void) {
    const struct {
        u32 buttons, down, destination;
        u8 action;
    } cases[] = {
        {0xce0, 1, 0x800451d0, 2},   {0xca0, 0, 0x800451d0, 4},   {0x4a0, 0, 0x800451d0, 3},
        {0xa0, 0, 0x800451d4, 0x77}, {0x20, 0, 0x800451d4, 0x77}, {0x80, 0, 0x800451d4, 0x77},
        {0, 0, 0x8004500c, 0x77},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        for (unsigned full = 0; full < 2; ++full) {
            CPUState cpu = initial();
            cpu.r[16] = 0x80160000;
            /* Supply opposite Down bits at the alternate entry to catch a re-test. */
            cpu.r[17] = (cases[i].buttons ^ (full ? 0 : 0x40)) | 0xffff0000;
            cpu.r[2] = full ? !cases[i].down : cases[i].down;
            cpu.r[31] = cases[i].destination;
            const int cutoff = full ? 12 : 11;
            cpu.budget = cutoff + 1;
            MEM_W32(cpu.r[16] + 0x398, 0x77665544);
            if (!compare(cpu, full ? 0x80044fc4 : 0x80044fc8,
                         full ? down_shoulder_entry : down_shoulder_resume, cutoff) ||
                MEM_R8(cpu.r[16] + 0x39b) != cases[i].action)
                return false;
        }
    }
    return true;
}

static bool player_down_entry(CPUState *cpu) {
    return nc_player_down_path(cpu, true) == cpu->r[31];
}

static bool player_down_resume(CPUState *cpu) {
    return nc_player_down_path(cpu, false) == cpu->r[31];
}

static bool action_setup_call(CPUState *cpu) {
    return nc_call_player_action_setup(cpu, cpu->r[20], cpu->r[31]);
}

static bool player_action_setup_calls(void) {
    const u32 actor = 0x80160000;
    const u32 entries[] = {0x80044914, 0x8004500c};
    for (unsigned i = 0; i < sizeof entries / sizeof entries[0]; ++i) {
        for (unsigned active = 0; active < 2; ++active) {
            CPUState cpu = initial();
            cpu.r[4] = 0x80161000;
            cpu.r[16] = actor;
            cpu.r[31] = entries[i] + 8;
            cpu.r[20] = 0x8005426c;
            MEM_W8(actor + 0x388, 0);
            MEM_W8(actor + 0x38a, active ? 3 : 0);
            MEM_W8(actor + 0x38e, 2);
            MEM_W8(actor + 0x39b, 0);
            MEM_W8(actor + 0x39c, 4);
            MEM_W32(actor + 0x2c8, 1);
            MEM_W32(actor + 0x330, 0x8018);
            if (!compare(cpu, entries[i], action_setup_call, 2))
                return false;
        }
    }
    CPUState cpu = initial();
    cpu.r[4] = 0x80161000;
    cpu.r[16] = 0x80160000;
    cpu.r[31] = 0x800451d4;
    cpu.budget = 3;
    const u32 exits[] = {0x8004491c, 0x80044a9c, 0x80044ac8, 0x80044af4, 0x80044b10};
    for (unsigned i = 0; i < sizeof exits / sizeof exits[0]; ++i) {
        if (!compare(cpu, exits[i], nc_prepare_player_trigger_exit, 2))
            return false;
    }
    return true;
}

static bool player_state_action_calls(void) {
    const u32 actor = 0x80160000, pose = 0x80162000;
    const struct {
        u32 entry, handler, flags;
    } cases[] = {
        {0x80044954, 0x8003cd4c, 0x100},
        {0x8004496c, 0x8003d20c, 0x80},
        {0x80044a08, 0x80039964, 0},
        {0x80044990, 0x8003d06c, 0},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = 0x80161000;
        cpu.r[16] = actor;
        cpu.r[20] = cases[i].handler;
        cpu.r[31] = cases[i].entry + 8;
        MEM_W32(actor + 0x20, pose);
        MEM_W32(actor + 0x2c8, cases[i].flags);
        MEM_W32(actor + 0x2cc, 0x10000000);
        MEM_W32(actor + 0x2d4, 0x1800);
        MEM_W32(pose + 0x48, 0x1000);
        MEM_W8(actor + 0x399, 1);
        MEM_W8(actor + 0x39a, 2);
        if (!compare(cpu, cases[i].entry, action_setup_call, 2))
            return false;
        cpu.r[31] = 0x800451d4;
        cpu.budget = 3;
        if (!compare(cpu, cases[i].entry + 8, nc_prepare_player_trigger_exit, 2))
            return false;
    }
    return true;
}

static bool player_action_entry_checks(void) {
    const struct {
        u8 state;
        u32 actor_flags, config_flags, mode, destination;
    } cases[] = {
        {3, 0, 0, 0, 0x80053478},          {9, 0, 0, 0, 0x80053478},
        {0x22, 0, 0, 0, 0x80053478},       {10, 0, 0, 0, 0x80053478},
        {1, 0x800, 0, 0, 0x80053478},      {1, 0x400, 0x10000, 0, 0x80053184},
        {1, 0, 0x20000, 0, 0x80053478},    {1, 0, 0x20000, 0x10, 0x80053184},
        {1, 0, 0x20000, 0x20, 0x80053184},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = 0x80160000;
        cpu.r[5] = 0x8040;
        cpu.budget = 47;
        MEM_W8(cpu.r[4] + 0x38a, cases[i].state);
        MEM_W32(cpu.r[4] + 0x330, cases[i].actor_flags);
        MEM_W32(gp + 0x244, config);
        MEM_W32(config + 4, cases[i].config_flags);
        MEM_W32(config, cases[i].mode);
        memcpy(before, nc_ram, RAM_SIZE);
        CPUState low = cpu;
        low.budget = 46;
        CPUState native = low;
        if (nc_enter_player_button_action(&native) != 0x800530f4 ||
            memcmp(&native, &low, sizeof low) || memcmp(nc_ram, before, RAM_SIZE))
            return false;
        native = cpu;
        if (nc_enter_player_button_action(&native) != cases[i].destination)
            return false;
        memcpy(after, nc_ram, RAM_SIZE);
        memcpy(nc_ram, before, RAM_SIZE);
        interp_continue_call(&cpu, 0x800530f4, cases[i].destination, cpu.r[29] - 0x28);
        if (memcmp(&native, &cpu, sizeof cpu) || memcmp(nc_ram, after, RAM_SIZE))
            return false;
    }
    return true;
}

static bool player_action_button_counts(void) {
    const u32 masks[] = {0x1000, 0x4000, 0x8000, 0x2000, 0x10, 0x40, 0x80, 0x20};
    for (unsigned combination = 0; combination < 256; ++combination) {
        CPUState cpu = initial();
        cpu.r[4] = combination & 1 ? 0xffff0f0f : 0;
        int cycles = 21;
        for (unsigned bit = 0; bit < 8; ++bit) {
            if (combination & (1u << bit)) {
                cpu.r[4] |= masks[bit];
                cycles += bit != 0;
            }
        }
        cpu.budget = cycles + 1;
        if (!compare_budgets(cpu, 0x80053084, nc_count_player_action_buttons, cycles + 2))
            return false;
    }
    return true;
}

static bool player_button_action_call(void) {
    const u32 actor = 0x80161000;
    const u8 states[] = {3, 1};
    for (unsigned i = 0; i < sizeof states / sizeof states[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = actor;
        cpu.r[16] = 0x80160000;
        cpu.r[17] = 0x8040;
        cpu.r[31] = 0x800449e0;
        MEM_W32(gp + 0x244, config);
        MEM_W32(config + 4, 0);
        MEM_W8(actor + 0x388, 0);
        MEM_W8(actor + 0x38a, states[i]);
        MEM_W32(actor + 0x330, 0);
        MEM_W16(0x800cc42c, 4);
        MEM_W16(0x800cc430, 0);
        if (!compare(cpu, 0x800449d8, nc_call_player_button_action, 2))
            return false;
    }
    return true;
}

static bool player_down_paths(void) {
    const struct {
        bool full_entry;
        u32 buttons, v0, flags, destination;
    } cases[] = {
        {true, 0xffff0000, 0x40, 0x8000, 0x800450a8}, {true, 0x2000, 0x40, 0, 0x800450a8},
        {true, 0x2040, 0, 0x8000, 0x800450a8},        {true, 0x40, 0, 0xffff7fff, 0x8004503c},
        {true, 0x40, 0, 0xffffffff, 0x80045094},      {false, 0x40, 0, 0x8000, 0x800450a8},
        {false, 0x2000, 0x40, 0, 0x8004503c},         {false, 0, 1, 0x8000, 0x80045094},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[2] = cases[i].v0;
        cpu.r[16] = 0x80160000;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = cases[i].destination;
        const bool full = cases[i].full_entry;
        const int cutoff = full ? 12 : 9;
        cpu.budget = cutoff + 1;
        MEM_W32(cpu.r[16] + 0x2c8, cases[i].flags);
        if (!compare(cpu, full ? 0x80045014 : 0x80045020,
                     full ? player_down_entry : player_down_resume, cutoff))
            return false;
    }
    return true;
}

static bool down_face_destination(CPUState *cpu) {
    return nc_player_down_face_buttons(cpu) == cpu->r[31];
}

static bool down_action_call(CPUState *cpu) {
    return nc_call_player_down_action(cpu, cpu->r[20], cpu->r[31], cpu->r[21] != 0);
}

static bool player_down_action_calls(void) {
    const struct {
        u32 entry, link, action;
        bool reload_actor;
    } cases[] = {
        {0x80044a94, 0x80044a9c, 2, false}, {0x8004506c, 0x80045078, 0x23, true},
        {0x80045080, 0x8004508c, 5, true},  {0x80045084, 0x8004508c, 5, false},
        {0x80045094, 0x800450a0, 2, true},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        for (unsigned flagged = 0; flagged < 2; ++flagged) {
            CPUState cpu = initial();
            cpu.r[4] = 0x80161000;
            cpu.r[16] = 0x80160000;
            cpu.r[20] = cases[i].action;
            cpu.r[21] = cases[i].reload_actor;
            cpu.r[31] = cases[i].link;
            const u32 actor = cases[i].reload_actor ? cpu.r[16] : cpu.r[4];
            MEM_W32(actor + 0x330, flagged ? 0x8018 : 0x18);
            MEM_W8(actor + 0x38a, 1);
            MEM_W8(actor + 0x38e, 3);
            MEM_W8(actor + 0x39b, 4);
            MEM_W8(actor + 0x39c, 6);
            if (!compare(cpu, cases[i].entry, down_action_call, cases[i].reload_actor ? 3 : 2))
                return false;
        }
    }
    return true;
}

static bool player_down_face_buttons(void) {
    const struct {
        u8 mode;
        u32 buttons, destination;
    } cases[] = {
        {0, 0, 0x80045080},      {0, 0x4000, 0x80045080}, {0, 0x8000, 0x8004506c},
        {0, 0xc000, 0x8004506c}, {1, 0, 0x80045084},      {1, 0x8000, 0x80045084},
        {1, 0x4000, 0x8004506c}, {1, 0xc000, 0x8004506c}, {0xff, 0xc000, 0x80045080},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[17] = cases[i].buttons | 0xc0000040;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 17;
        MEM_W8(cpu.r[16] + 0x388, cases[i].mode);
        if (!compare(cpu, 0x8004503c, down_face_destination, 16))
            return false;
    }
    return true;
}

static bool level_flag_destination(CPUState *cpu) {
    return nc_player_level_flag_check(cpu) == cpu->r[31];
}

static bool player_level_flag_checks(void) {
    const struct {
        u16 level_flags;
        u32 actor_flags, destination;
    } cases[] = {
        {0, 0x100, 0x80044924},    {0xffaf, 0xfffffeff, 0x80044924}, {0x10, 0, 0x80044914},
        {0x40, 0x100, 0x80044914}, {0xffff, 0xffffffff, 0x80044914},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[5] = cases[i].actor_flags;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 9;
        MEM_W16(0x800d779c, cases[i].level_flags);
        if (!compare(cpu, 0x800448fc, level_flag_destination, 8))
            return false;
    }
    return true;
}

static bool input_state_gate_destination(CPUState *cpu) {
    return nc_player_input_state_gate(cpu) == cpu->r[31];
}

static bool player_input_state_gates(void) {
    const struct {
        u32 incoming, flags, destination;
        u8 state;
    } cases[] = {
        {0x100, 0x80, 0x80044954, 15}, {0, 0, 0x800451d0, 15},    {0, 0x80, 0x80044964, 31},
        {0, 0, 0x800451d4, 32},        {0, 0x80, 0x800451d4, 33}, {0, 0, 0x80044964, 34},
        {0, 0xffff, 0x80044964, 0xff},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[2] = cases[i].incoming;
        cpu.r[5] = cases[i].flags;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 15;
        MEM_W8(cpu.r[16] + 0x38a, cases[i].state);
        if (!compare(cpu, 0x80044924, input_state_gate_destination, 14))
            return false;
    }
    return true;
}

static bool secondary_flag_destination(CPUState *cpu) {
    return nc_player_secondary_flag_route(cpu, cpu->r[20] != 0) == cpu->r[31];
}

static bool player_secondary_flag_routes(void) {
    const struct {
        bool check_incoming;
        u32 incoming, mask, flags, destination;
    } cases[] = {
        {true, 0x80, 0, 0, 0x8004496c},
        {true, 0, 0xffffffff, 0xefffffff, 0x800449a0},
        {true, 0, 0, 0x10000001, 0x80044990},
        {false, 0x80, 0x400, 0x10000000, 0x800449a0},
        {false, 0x80, 0x401, 0x10000401, 0x80044990},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const bool check_incoming = cases[i].check_incoming;
        const int cutoff = check_incoming ? 9 : 7;
        cpu.r[16] = 0x80160000;
        cpu.r[2] = cases[i].incoming;
        cpu.r[3] = cases[i].mask;
        cpu.r[20] = check_incoming;
        cpu.r[31] = cases[i].destination;
        cpu.budget = cutoff + 1;
        MEM_W32(cpu.r[16] + 0x2cc, cases[i].flags);
        if (!compare(cpu, check_incoming ? 0x80044964 : 0x8004497c, secondary_flag_destination,
                     cutoff))
            return false;
    }
    return true;
}

static bool input_action_gate_destination(CPUState *cpu) {
    return nc_player_input_action_gate(cpu) == cpu->r[31];
}

static bool player_input_action_gates(void) {
    const struct {
        u8 action;
        u32 state, flags, destination;
    } cases[] = {
        {13, 0, 0, 0x800451d0},         {14, 12, 0x8000, 0x800451d0},
        {24, 0, 0x8000, 0x800451d0},    {12, 13, 0, 0x800451d0},
        {15, 14, 0x8000, 0x800451d0},   {0, 12, 0xffff7fff, 0x800449d8},
        {0xff, 15, 0x8000, 0x800449ec}, {1, 0x1000d, 0, 0x800449d8},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[4] = cases[i].state;
        cpu.r[5] = cases[i].flags;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 17;
        MEM_W8(cpu.r[16] + 0x39b, cases[i].action);
        if (!compare(cpu, 0x800449a0, input_action_gate_destination, 16))
            return false;
    }
    return true;
}

static bool state_three_circle_destination(CPUState *cpu) {
    return nc_player_state_three_circle(cpu, cpu->r[20] != 0) == cpu->r[31];
}

static bool player_state_three_circle_checks(void) {
    const struct {
        bool after_call;
        u32 result, buttons, destination;
        u8 state;
    } cases[] = {
        {true, 0x12348000, 0x2000, 0x800451d4, 3}, {true, 0xffff0000, 0x2000, 0x80044b18, 0xff},
        {true, 0, 0x4000, 0x80044a08, 3},          {true, 0x10000, 0x3000, 0x80044a18, 3},
        {false, 1, 0x2000, 0x80044b18, 2},         {false, 1, 0x1000, 0x80044a08, 3},
        {false, 1, 0x2000, 0x80044a18, 3},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const bool after_call = cases[i].after_call;
        const int cutoff = after_call ? 12 : 9;
        cpu.r[16] = 0x80160000;
        cpu.r[2] = cases[i].result;
        cpu.r[17] = cases[i].buttons;
        cpu.r[20] = after_call;
        cpu.r[31] = cases[i].destination;
        cpu.budget = cutoff + 1;
        MEM_W8(cpu.r[16] + 0x38a, cases[i].state);
        if (!compare(cpu, after_call ? 0x800449e0 : 0x800449ec, state_three_circle_destination,
                     cutoff))
            return false;
    }
    return true;
}

static bool circle_held_triangle_destination(CPUState *cpu) {
    const u32 destination = cpu->r[31];
    return nc_player_circle_held_triangle(cpu) == destination;
}

static bool player_circle_held_triangle_checks(void) {
    const struct {
        u32 flags, buttons, previous, action, first, second, destination;
    } cases[] = {
        {0x8000, 0x3000, 0, 1, 0, 0, 0x800451d4}, {0, 0x2040, 0, 1, 0, 0, 0x80044a7c},
        {0, 0x3000, 0x1000, 1, 0, 0, 0x80044a7c}, {0, 0x3000, 1, 2, 0, 0, 0x80044ef4},
        {0, 0x3000, 0, 1, 7, 2, 0x80044ed4},      {0, 0x3000, 0, 1, 1, 7, 0x80044ed4},
        {0, 0x3040, 0, 1, 1, 2, 0x80044ec4},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const u32 actor = 0x80160000;
        cpu.r[16] = actor;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 64;
        MEM_W32(actor + 0x2c8, cases[i].flags);
        MEM_W32(actor + 0x2f8, cases[i].previous);
        MEM_W8(actor + 0x39b, cases[i].action);
        MEM_W32(actor + 0x264, 7);
        MEM_W32(actor + 0xa0, cases[i].first);
        MEM_W32(actor + 0x98, cases[i].second);
        if (!compare(cpu, 0x80044a18, circle_held_triangle_destination, 63))
            return false;
    }
    return true;
}

static bool down_action_two_destination(CPUState *cpu) {
    return nc_player_down_action_two(cpu) == cpu->r[31];
}

static bool up_action_one_destination(CPUState *cpu) {
    return nc_player_up_action_one(cpu) == cpu->r[31];
}

static bool player_vertical_action_checks(void) {
    const struct {
        bool down;
        u32 incoming, buttons, destination;
        u8 action;
    } cases[] = {
        {true, 0, 0x40, 0x80044aa4, 0},  {true, 0x40, 0, 0x80044aa4, 2},
        {true, 0x40, 0, 0x80044a94, 1},  {false, 0x10, 0x40, 0x800451d0, 1},
        {false, 0, 0x50, 0x80044b08, 1},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const bool down = cases[i].down;
        const int cutoff = down ? 8 : 3;
        cpu.r[16] = 0x80160000;
        cpu.r[2] = cases[i].incoming;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = cases[i].destination;
        cpu.budget = cutoff + 1;
        MEM_W8(cpu.r[16] + 0x39b, cases[i].action);
        if (!compare(cpu, down ? 0x80044a7c : 0x80044afc,
                     down ? down_action_two_destination : up_action_one_destination, cutoff))
            return false;
    }
    return true;
}

static bool shoulder_action_destination(CPUState *cpu) {
    return nc_player_shoulder_action_check(cpu, cpu->r[20] != 0) == cpu->r[31];
}

static bool player_shoulder_action_checks(void) {
    const struct {
        bool left;
        u32 buttons, destination;
        u8 current;
    } cases[] = {
        {true, 0x800, 0x80044ad0, 1},  {true, 0xc00, 0x80044ad0, 3},  {true, 0xc00, 0x80044ac0, 4},
        {false, 0x400, 0x80044afc, 1}, {false, 0xc00, 0x80044afc, 4}, {false, 0xc00, 0x80044aec, 3},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[17] = cases[i].buttons;
        cpu.r[20] = cases[i].left;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 10;
        MEM_W8(cpu.r[16] + 0x39b, cases[i].current);
        if (!compare(cpu, cases[i].left ? 0x80044aa4 : 0x80044ad0, shoulder_action_destination, 9))
            return false;
    }
    return true;
}

static bool queued_face_action_destination(CPUState *cpu) {
    return nc_player_queue_face_action(cpu) == cpu->r[31];
}

static bool player_queued_face_actions(void) {
    const struct {
        u32 flags, mask, buttons, destination;
        u8 action, queued;
    } cases[] = {
        {0xfffdffff, 0x20000, 0xc000, 0x80044b6c, 9, 0},
        {0x20000, 0x20000, 0xc000, 0x800448f4, 7, 0},
        {0x20000, 0x20000, 0xc000, 0x800448f4, 9, 3},
        {0x20000, 0x20000, 0x4000, 0x800448f4, 9, 3},
        {0x20000, 0x20000, 0x2000, 0x800448f4, 9, 0},
        {0x20000, 0x20000, 0x8000, 0x800448f4, 9, 0},
        {0x20000, 0x20000, 0x4000, 0x800448f4, 9, 0},
        {1, 1, 0xc000, 0x800448f4, 9, 0},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[2] = cases[i].mask;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = cases[i].destination;
        cpu.budget = 28;
        MEM_W32(cpu.r[16] + 0x330, cases[i].flags);
        MEM_W8(cpu.r[16] + 0x39b, cases[i].action);
        MEM_W8(cpu.r[16] + 0x3a3, cases[i].queued);
        if (!compare(cpu, 0x80044b18, queued_face_action_destination, 27))
            return false;
    }
    return true;
}

static bool queued_action_call_destination(CPUState *cpu) {
    return nc_prepare_player_queued_action(cpu) == cpu->r[31];
}

static bool player_queued_action_dispatch(void) {
    const struct {
        u32 action;
        bool same_actor;
    } cases[] = {{6, true}, {8, true}, {6, false}};
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[4] = cases[i].same_actor ? cpu.r[16] : 0x80161000;
        cpu.r[5] = cases[i].action;
        cpu.r[2] = 0x10008018;
        cpu.r[31] = 0x80044b90;
        MEM_W32(gp + 0x244, config);
        MEM_W32(config, 0x01000000);
        MEM_W32(cpu.r[16] + 0x330, 0);
        MEM_W32(cpu.r[4] + 0x330, 0);
        MEM_W8(cpu.r[4] + 0x38a, 0xff);
        MEM_W8(cpu.r[16] + 0x3a3, cases[i].action);
        if (!compare(cpu, 0x80044b88, nc_call_player_queued_action, 2))
            return false;
    }
    return true;
}

static bool player_queued_action_calls(void) {
    const u8 actions[] = {0, 6, 8, 0xff};
    for (unsigned i = 0; i < sizeof actions / sizeof actions[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[17] = 0xc040;
        cpu.r[3] = 0x10000000;
        cpu.r[31] = actions[i] ? 0x80044b88 : 0x80044b98;
        cpu.budget = 12;
        MEM_W8(cpu.r[16] + 0x3a3, actions[i]);
        if (!compare(cpu, 0x80044b6c, queued_action_call_destination, 11))
            return false;

        cpu.r[31] = 0x800451e8;
        cpu.budget = 3;
        if (!compare(cpu, 0x80044b90, nc_clear_player_queued_action, 2))
            return false;
    }
    return true;
}

static bool horizontal_direction_destination(CPUState *cpu) {
    return nc_player_horizontal_direction(cpu) == cpu->r[31];
}

static bool player_horizontal_directions(void) {
    const struct {
        u32 buttons;
        u8 left_sample, right_sample;
    } cases[] = {
        {0, 0, 0},         {0x2100, 0, 0},       {0x21a0, 0, 0},    {0x80, 0, 0xff},
        {0x20, 0, 0xff},   {0x20a0, 0x7f, 0xff}, {0x2080, 0x80, 0}, {0x2080, 0xff, 0},
        {0x2020, 0, 0x81}, {0x2020, 0, 0x80},    {0x2020, 0, 0x7f},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = (cases[i].buttons & 0xa0) ? 0x80044c30 : 0x80044c2c;
        cpu.budget = 27;
        MEM_W8(cpu.r[16] + 0x399, 0x55);
        MEM_W32(gp + 0x244, config);
        MEM_W8(config + 0x1e, cases[i].left_sample);
        MEM_W8(config + 0x20, cases[i].right_sample);
        MEM_W8(0x8008f1b0, 0x80);
        if (!compare(cpu, 0x80044b98, horizontal_direction_destination, 26))
            return false;
    }
    return true;
}

static bool face_button_gate_destination(CPUState *cpu) {
    return nc_player_face_button_gate(cpu, cpu->r[20] != 0) == cpu->r[31];
}

static bool player_face_button_gates(void) {
    const struct {
        u32 flags, action_flags, buttons, destination;
    } cases[] = {
        {0x8000, 0x800, 0xa000, 0x80044c88},     {0x8000, 0, 0x8000, 0x80044c88},
        {0, 0xfffff7ff, 0x8000, 0x80044c84},     {0, 0x800, 0x6000, 0x80044c6c},
        {0xffff7fff, 0x800, 0xc000, 0x80044c60},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        for (unsigned clear = 0; clear < 2; ++clear) {
            CPUState cpu = initial();
            const int cutoff = clear ? 17 : 16;
            cpu.r[16] = 0x80160000;
            cpu.r[17] = cases[i].buttons;
            cpu.r[20] = clear;
            cpu.r[31] = cases[i].destination;
            cpu.budget = cutoff + 1;
            MEM_W8(cpu.r[16] + 0x399, 4);
            MEM_W32(cpu.r[16] + 0x2c8, cases[i].flags);
            MEM_W32(cpu.r[16] + 0x330, cases[i].action_flags);
            if (!compare(cpu, clear ? 0x80044c2c : 0x80044c30, face_button_gate_destination,
                         cutoff))
                return false;
        }
    }
    return true;
}

static bool square_action_call(CPUState *cpu) {
    return nc_call_player_face_button(cpu, false);
}

static bool cross_action_call(CPUState *cpu) {
    return nc_call_player_face_button(cpu, true);
}

static bool player_face_button_calls(void) {
    const struct {
        bool cross;
        u32 buttons;
    } cases[] = {{false, 0x8000}, {false, 0xc000}, {true, 0x8000}, {true, 0xc000}};
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const bool cross = cases[i].cross;
        cpu.r[4] = 0x80161000;
        cpu.r[16] = 0x80160000;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = cross ? 0x80044c84 : 0x80044c6c;
        MEM_W32(cpu.r[4] + 0x48, 0);
        MEM_W32(cpu.r[16] + 0x48, 0);
        if (!compare(cpu, cross ? 0x80044c6c : 0x80044c60,
                     cross ? cross_action_call : square_action_call, cross ? 6 : 3))
            return false;
    }
    return true;
}

static bool flagged_shoulder_destination(CPUState *cpu) {
    return nc_player_flagged_shoulder_path(cpu) == cpu->r[31];
}

static bool flagged_shoulder_paths(void) {
    for (unsigned left = 0; left < 2; ++left) {
        CPUState cpu = initial();
        cpu.r[2] = left ? 0x400 : 0;
        cpu.r[31] = left ? 0x80044cf8 : 0x80044d08;
        cpu.budget = 3;
        if (!compare(cpu, 0x80044cf0, flagged_shoulder_destination, 2))
            return false;
    }
    return true;
}

static bool shoulder_action_call(CPUState *cpu) {
    return nc_call_player_shoulder_action(cpu, cpu->r[20], cpu->r[31]);
}

static bool player_shoulder_action_calls(void) {
    const struct {
        u32 entry, dest, action, previous, flags;
    } cases[] = {
        {0x80044ac0, 0x80044ac8, 3, 9, 0x8018}, {0x80044aec, 0x80044af4, 4, 9, 0x8018},
        {0x80044b08, 0x80044b10, 1, 9, 0x8018}, {0x80044b08, 0x80044b10, 1, 1, 0x8018},
        {0x80044cbc, 0x80044cc4, 9, 9, 0},      {0x80044cbc, 0x80044cc4, 9, 0x15, 0x8018},
        {0x80044ccc, 0x80044cd4, 0x15, 0, 8},   {0x80044cdc, 0x80044ce8, 0x16, 0, 8},
        {0x80044cf8, 0x80044d00, 3, 9, 0x8018}, {0x80044d08, 0x80044d10, 4, 9, 0x8018},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[4] = 0x80161000;
        cpu.r[16] = 0x80160000;
        cpu.r[20] = cases[i].action;
        cpu.r[31] = cases[i].dest;
        const bool reload_actor = cases[i].action == 0x16;
        const u32 actor = reload_actor ? cpu.r[16] : cpu.r[4];
        MEM_W32(actor + 0x330, cases[i].flags);
        MEM_W8(actor + 0x38a, 3);
        MEM_W8(actor + 0x38e, 4);
        MEM_W8(actor + 0x39b, cases[i].previous);
        if (!compare(cpu, cases[i].entry, shoulder_action_call, reload_actor ? 3 : 2))
            return false;
    }
    return true;
}

static bool circle_shoulder_destination(CPUState *cpu) {
    return nc_player_circle_shoulder_path(cpu, cpu->r[20] != 0) == cpu->r[31];
}

static bool player_circle_shoulder_paths(void) {
    const struct {
        bool read_circle;
        u32 incoming, buttons, flags, destination;
    } cases[] = {
        {true, 0, 0x2c10, 0x8000, 0x80044d18},    {false, 1, 0x400, 0, 0x80044d18},
        {true, 1, 0, 0x8000, 0x80044d38},         {false, 0, 0x2010, 0, 0x80044d38},
        {true, 0, 0x400, 0x8000, 0x80044cf0},     {true, 0, 0x800, 0x8000, 0x80044cf0},
        {true, 0, 0x810, 0xffff7fff, 0x80044cdc}, {true, 0, 0x400, 0, 0x80044ccc},
        {false, 0, 0xc00, 0, 0x80044cbc},         {true, 0, 0xc00, 0, 0x80044cbc},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const bool read_circle = cases[i].read_circle;
        const int cutoff = read_circle ? 16 : 15;
        cpu.r[2] = cases[i].incoming;
        cpu.r[16] = 0x80160000;
        cpu.r[17] = cases[i].buttons;
        cpu.r[20] = read_circle;
        cpu.r[31] = cases[i].destination;
        cpu.budget = cutoff + 1;
        MEM_W32(cpu.r[16] + 0x2c8, cases[i].flags);
        if (!compare(cpu, read_circle ? 0x80044c84 : 0x80044c88, circle_shoulder_destination,
                     cutoff))
            return false;
    }
    return true;
}

static bool up_action_six_stick(CPUState *cpu) {
    return nc_player_up_action_six(cpu, true) == cpu->r[31];
}

static bool up_action_six_direct(CPUState *cpu) {
    return nc_player_up_action_six(cpu, false) == cpu->r[31];
}

static bool player_up_action_six_checks(void) {
    const struct {
        bool check_stick;
        u8 sample;
        u32 buttons, incoming, destination;
    } cases[] = {
        {true, 0x7f, 0x10, 0, 0x80044e40},    {true, 0x80, 0x10, 0, 0x80044e40},
        {true, 0x81, 0x40, 0x10, 0x80044e40}, {true, 0xff, 0x50, 0, 0x80044d48},
        {false, 0, 0x10, 0, 0x80044e40},      {false, 0, 0, 0x10, 0x80044d48},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        const bool stick = cases[i].check_stick;
        const int cutoff = stick ? 18 : 4;
        cpu.r[2] = cases[i].incoming;
        cpu.r[16] = 0x80160000;
        cpu.r[17] = cases[i].buttons;
        cpu.r[31] = cases[i].destination;
        cpu.budget = cutoff + 1;
        MEM_W32(gp + 0x244, config);
        MEM_W8(config + 0x1f, cases[i].sample);
        MEM_W8(0x8008f1b4, 0x80);
        MEM_W8(cpu.r[16] + 0x39b, 0x55);
        if (!compare(cpu, stick ? 0x80044d18 : 0x80044d38,
                     stick ? up_action_six_stick : up_action_six_direct, cutoff))
            return false;
    }
    return true;
}

static bool action_thirteen_destination(CPUState *cpu) {
    return nc_player_action_thirteen_check(cpu) == cpu->r[31];
}

static bool player_action_thirteen_call(void) {
    const u32 actor = 0x80161000;
    for (unsigned match = 0; match < 2; ++match) {
        CPUState cpu = initial();
        cpu.r[4] = actor;
        cpu.r[16] = 0x80160000;
        cpu.r[31] = 0x80044d94;
        MEM_W32(gp + 0x244, config);
        MEM_W32(config, 0x01000000);
        MEM_W32(actor + 0x264, 7);
        MEM_W32(actor + 0xa0, match ? 7 : 3);
        MEM_W32(actor + 0x98, 5);
        MEM_W32(actor + 0x330, 0x8018);
        MEM_W8(actor + 0x38a, 0xff);
        if (!compare(cpu, 0x80044d8c, nc_call_player_action_thirteen, 2))
            return false;
    }
    return true;
}

static bool player_action_thirteen_checks(void) {
    const struct {
        u32 value, destination;
    } cases[] = {
        {0xffffffff, 0x800451e8},
        {3, 0x800451e8},
        {4, 0x80044d8c},
        {5, 0x80044d8c},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[31] = cases[i].destination;
        cpu.budget = 10;
        MEM_W32(0x800ce9c8, cases[i].value);
        if (!compare(cpu, 0x80044d70, action_thirteen_destination, 9))
            return false;
    }
    for (unsigned flagged = 0; flagged < 2; ++flagged) {
        CPUState cpu = initial();
        cpu.r[16] = 0x80160000;
        cpu.r[18] = 0x80161000;
        cpu.r[31] = 0x800451e8;
        cpu.budget = 10;
        MEM_W32(cpu.r[16] + 0x2c8, flagged ? 0xffffffff : 0xffff7fff);
        MEM_W32(cpu.r[18], 0x12345678);
        if (!compare(cpu, 0x80044d94, nc_finish_player_action_thirteen, 9))
            return false;
    }
    return true;
}

static bool player_square_scan_match(void) {
    CPUState cpu = initial();
    cpu.r[16] = 0x80160000;
    cpu.r[4] = 0x80161000;
    cpu.r[31] = 0x80045144;
    const u32 match = 0x80162000;
    MEM_W32(cpu.r[16] + 0x1c, match);
    MEM_W32(match + 0x2c, 0x80000000); /* bit 2 clear: handler returns immediately */
    return compare(cpu, 0x8004513c, nc_call_player_square_scan_match, 2);
}

static bool single_face_action(CPUState *cpu) {
    return nc_call_player_single_face_action(cpu, cpu->r[20], cpu->r[31]);
}

static bool player_single_face_actions(void) {
    const u32 actor = 0x80161000;
    const struct {
        u32 entry, action;
    } cases[] = {{0x80044db0, 6}, {0x80044dd4, 8}, {0x8004514c, 5}, {0x80045170, 7}};
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        for (unsigned flagged = 0; flagged < 2; ++flagged) {
            CPUState cpu = initial();
            cpu.r[4] = actor;
            cpu.r[16] = 0x80160000;
            cpu.r[20] = cases[i].action;
            cpu.r[31] = cases[i].entry + 8;
            MEM_W32(gp + 0x244, config);
            MEM_W32(config, 0x01000000);
            MEM_W32(actor + 0x330, flagged ? 0x8018 : 0x18);
            MEM_W8(actor + 0x38a, 0xff);
            MEM_W8(actor + 0x38e, 1);
            MEM_W8(actor + 0x39b, 2);
            MEM_W8(actor + 0x39c, 3);
            if (!compare(cpu, cases[i].entry, single_face_action, 2))
                return false;
        }
    }
    return true;
}

static bool player_face_presses(void) {
    const u32 actor = 0x80160000, next_actor = 0x80170000;
    const struct {
        u32 entry, mask, pressed, skipped;
    } buttons[] = {
        {0x80044d48, 0x8000, 0x80044d5c, 0x80044dc0}, {0x80044d5c, 0x4000, 0x80044d70, 0x80044db0},
        {0x80044dc0, 0x4000, 0x80044dd4, 0x80044de4}, {0x800450bc, 0x8000, 0x800450d0, 0x8004515c},
        {0x8004515c, 0x4000, 0x80045170, 0x80045180},
    };
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        for (unsigned down = 0; down < 2; ++down) {
            for (unsigned held = 0; held < 2; ++held) {
                CPUState cpu = initial();
                cpu.r[4] = actor;
                cpu.r[16] = next_actor;
                cpu.r[17] = 0xffff0001 | (down ? buttons[i].mask : 0);
                cpu.r[20] = buttons[i].mask;
                cpu.r[21] = buttons[i].entry + 12;
                cpu.r[31] = down && !held ? buttons[i].pressed : buttons[i].skipped;
                cpu.budget = 20;
                MEM_W32(actor + 0x2f8, held ? buttons[i].mask : 0x100);
                MEM_W32(next_actor + 0x2f8, 0xdeadbeef);
                if (!compare(cpu, buttons[i].entry, face_press, 19))
                    return false;
            }
        }
    }
    return true;
}

static bool triangle_press(CPUState *cpu) {
    const u32 expected = cpu->r[31];
    return nc_player_triangle_action(cpu, true) == expected;
}

static bool triangle_store(CPUState *cpu) {
    return nc_player_triangle_action(cpu, false) == 0x800451e8;
}

static bool player_triangle_actions(void) {
    const u32 actor = 0x80160000, next_actor = 0x80170000;
    for (unsigned down = 0; down < 2; ++down) {
        for (unsigned held = 0; held < 2; ++held) {
            CPUState cpu = initial();
            cpu.r[4] = actor;
            cpu.r[16] = next_actor;
            cpu.r[17] = 0xffff0001 | (down ? 0x1000 : 0);
            cpu.r[31] = down && !held ? 0x800451e8 : 0x8004519c;
            cpu.budget = 22;
            MEM_W32(actor + 0x2f8, held ? 0x1000 : 0x100);
            MEM_W32(next_actor + 0x398, 0xabcdef12);
            if (!compare(cpu, 0x80045180, triangle_press, 21))
                return false;
        }
    }
    CPUState cpu = initial();
    cpu.r[2] = 0x123456ab;
    cpu.r[16] = next_actor;
    cpu.r[31] = 0x800451e8;
    cpu.budget = 3;
    MEM_W32(next_actor + 0x398, 0x79123456);
    return compare(cpu, 0x80045194, triangle_store, 2);
}

static bool player_triangle_fallback(void) {
    const u32 actor = 0x80160000;
    const u8 states[] = {3, 9, 0x22, 0xa, 0, 0x13, 0xff};
    for (unsigned i = 0; i < sizeof states / sizeof states[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[16] = actor;
        cpu.r[31] = 0x800451e8;
        cpu.budget = 16;
        MEM_W32(actor + 0x388, 0x12345678);
        MEM_W8(actor + 0x38a, states[i]);
        MEM_W32(actor + 0x398, 0xabcdef12);
        if (!compare(cpu, 0x8004519c, nc_player_triangle_fallback, 15))
            return false;
    }
    return true;
}

static bool player_trigger_calls(void) {
    const u32 actor = 0x80160000, alternate = 0x80170000;
    const u32 entries[] = {0x800451d0, 0x800451d4, 0x800451dc};
    for (unsigned i = 0; i < sizeof entries / sizeof entries[0]; ++i) {
        const u32 entry = entries[i];
        for (unsigned held = 0; held < 2; ++held) {
            CPUState cpu = initial();
            cpu.r[4] = alternate;
            cpu.r[16] = actor;
            cpu.r[17] = 0xffff0380;
            cpu.r[31] = entry == 0x800451dc ? 0x800451e8 : 0x800451dc;
            MEM_W32(actor + 0x2f8, held ? 0x300 : 0);
            MEM_W32(alternate + 0x2f8, held ? 0x300 : 0);
            MEM_W16(0x800cbff4, 0);
            MEM_W16(0x800cbffa, 0xabcd);
            memcpy(before, nc_ram, RAM_SIZE);
            CPUState low = cpu;
            low.budget = entry == 0x800451d4 ? 2 : 3;
            CPUState native = low;
            if (nc_call_player_trigger(&native, entry) || memcmp(&native, &low, sizeof low) ||
                memcmp(before, nc_ram, RAM_SIZE))
                return false;
            native = cpu;
            if (!nc_call_player_trigger(&native, entry))
                return false;
            memcpy(after, nc_ram, RAM_SIZE);
            memcpy(nc_ram, before, RAM_SIZE);
            interp_call(&cpu, entry);
            if (memcmp(&cpu, &native, sizeof cpu) || memcmp(after, nc_ram, RAM_SIZE))
                return false;
        }
    }
    return true;
}

static bool player_exit_button_stores(void) {
    const u32 entries[] = {0x80044cc4, 0x80044cd4, 0x80044ce8, 0x80044d00, 0x80044d10,
                           0x80044db8, 0x80044ddc, 0x80045078, 0x8004508c, 0x800450a0,
                           0x80045144, 0x80045154, 0x80045178};
    const u32 words[] = {0, 0x81234080};
    for (unsigned i = 0; i < sizeof entries / sizeof entries[0]; ++i) {
        for (unsigned j = 0; j < sizeof words / sizeof words[0]; ++j) {
            CPUState cpu = initial();
            cpu.r[16] = 0x80160000;
            cpu.r[17] = words[j];
            cpu.r[31] = 0x800451ec;
            cpu.budget = 3;
            MEM_W32(cpu.r[16] + 0x2f8, ~words[j]);
            if (!compare(cpu, entries[i], nc_save_player_buttons_on_exit, 2))
                return false;
        }
    }
    return true;
}

static bool player_button_clear(void) {
    const u32 buttons[] = {0, 1, 0xffff0000, 0xffffffff};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[17] = buttons[i];
        cpu.r[31] = 0x800451e8;
        cpu.budget = 3;
        if (!compare(cpu, 0x800448f4, nc_clear_player_buttons, 2))
            return false;
    }
    return true;
}

static bool button_dispatch(void) {
    const u32 actor = 0x80160000;
    const struct {
        u32 buttons, actor, continuation;
        u16 state;
    } cases[] = {
        {0x00000001, actor, 0x800451ec, 1},      {0xbeef0101, 0, 0x800451ec, 0},
        {0x00000100, 0, 0x800451e8, 1},          {0, actor, 0x800451e8, 0},
        {0x00000100, actor, 0x800451e8, 0},      {0x01010000, actor, 0x800448d4, 1},
        {0x00000100, actor, 0x800447b8, 0xffff}, {0x12344180, actor, 0x800447b8, 1},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState input = initial();
        input.r[2] = cases[i].buttons;
        input.r[31] = 0x80044784;
        CPUState live = input;
        nc_take_live_player_buttons(&live);
        NC_POLL(&live, NC_INSN_CYCLES);
        interp_call(&input, 0x80044780);
        if (memcmp(&live, &input, sizeof input))
            return false;
        input.r[16] = cases[i].actor;
        input.r[17] = cases[i].buttons;
        input.r[31] = cases[i].continuation; /* stop the interpreter at the branch destination */
        MEM_W16(0x800d7c26, cases[i].state);
        MEM_W32(actor + 0x2f8, 0xabcd40c0);
        memcpy(before, nc_ram, RAM_SIZE);
        input.budget = 17;
        CPUState native = input;
        if (nc_dispatch_player_buttons(&native) != 0x80044784 ||
            memcmp(&native, &input, sizeof input) || memcmp(nc_ram, before, RAM_SIZE))
            return false;
        input.budget = 18;
        native = input;
        if (nc_dispatch_player_buttons(&native) != cases[i].continuation ||
            memcmp(nc_ram, before, RAM_SIZE))
            return false;
        interp_call(&input, 0x80044784);
        if (memcmp(&native, &input, sizeof input) || memcmp(nc_ram, before, RAM_SIZE))
            return false;
    }
    return true;
}

static bool check_start_edge(u32 buttons, u32 previous, u32 flags, u32 state, u32 resume) {
    CPUState input = initial();
    input.r[2] = buttons;
    input.r[31] = resume;
    MEM_W32(gp + 0x144, previous);
    MEM_W32(gp + 0x244, config);
    MEM_W32(config, flags);
    MEM_W32(config + 4, state);
    memcpy(before, nc_ram, RAM_SIZE);
    input.budget = 34;
    CPUState native = input;
    if (nc_pad_start_edge(&native) != 0x80042e8c || memcmp(&native, &input, sizeof input) ||
        memcmp(before, nc_ram, RAM_SIZE))
        return false;
    input.budget = 35;
    native = input;
    if (nc_pad_start_edge(&native) != input.r[31] || memcmp(before, nc_ram, RAM_SIZE))
        return false;
    CPUState guest = input;
    interp_call(&guest, 0x80042e8c);
    if (memcmp(&native, &guest, sizeof guest) || memcmp(before, nc_ram, RAM_SIZE))
        return false;
    return true;
}

static bool pad_start_edge(void) {
    const u32 words[] = {0, 1, 8, 9, 0x00090000, 0xdead4088};
    for (unsigned i = 0; i < sizeof words / sizeof words[0]; ++i) {
        for (unsigned held = 0; held < 2; ++held) {
            u32 resume = (words[i] & 9) == 8 && !held ? 0x80042ef4 : 0x80042efc;
            if (!check_start_edge(words[i], 0x00080001 | (held << 3), 0, 0, resume))
                return false;
        }
    }
    for (unsigned bits = 0; bits < 16; ++bits) {
        u32 flags = 0x80000020 | ((bits & 1) << 6) | ((bits & 2) << 26);
        u32 state = 0x40000010 | ((bits & 12) << 22);
        u32 resume = bits & 1 ? 0x80042f18 : bits ? 0x80042efc : 0x80042ef4;
        if (!check_start_edge(0xdead4088, 0x80000000, flags, state, resume))
            return false;
    }
    return true;
}

static bool dispatch_read(CPUState *cpu) {
    return nc_call_live_pad(cpu, 0x80042e8c);
}

static bool live_pad_dispatch(void) {
    CPUState cpu = initial();
    cpu.r[31] = 0x80042e8c;
    MEM_W32(gp + 0x244, config);
    MEM_W32(config, 0x8000); /* suppress the disconnect action when neither port responds */
    MEM_W32(config + 4, 0);
    const u32 words[] = {0, 1, 0x00080000, 0x00404008};
    for (unsigned i = 0; i < sizeof words / sizeof words[0]; ++i) {
        MEM_W32(packet, (~words[i] << 16) | 0x4100);
        MEM_W32(packet + 34, (~words[i] & 0xffff0000) | 0x4100);
        if (!compare(cpu, 0x80042e7c, dispatch_read, 4))
            return false;
    }
    MEM_W8(packet, 0xff);
    MEM_W8(packet + 34, 0xff);
    return compare(cpu, 0x80042e7c, dispatch_read, 4);
}

static bool dispatch_start_action(CPUState *cpu) {
    return nc_call_pad_action(cpu, false);
}

static bool dispatch_select_action(CPUState *cpu) {
    return nc_call_pad_action(cpu, true);
}

static bool pad_dispatch_actions(void) {
    CPUState cpu = initial();
    MEM_W32(gp + 0x244, config);
    MEM_W32(gp + 0x2d0, 0);
    MEM_W32(config, 0);
    MEM_W32(config + 4, 0);
    cpu.r[31] = 0x80042efc;
    if (!compare(cpu, 0x80042ef4, dispatch_start_action, 2))
        return false;
    MEM_W16(0x800cc00c, 0);
    MEM_W16(0x800cbff8, 0xa540);
    cpu.r[31] = 0x80042f54;
    if (!compare(cpu, 0x80042f40, dispatch_select_action, 2))
        return false;

    MEM_W32(cpu.r[29] + 0x20, 0x12345678);
    MEM_W32(cpu.r[29] + 0x24, 0); /* stop the disc interpreter after jr ra */
    cpu.budget = 9;
    CPUState native = cpu;
    memcpy(before, nc_ram, RAM_SIZE);
    if (nc_leave_pad_dispatch(&native) || memcmp(&native, &cpu, sizeof cpu) ||
        memcmp(before, nc_ram, RAM_SIZE))
        return false;
    cpu.budget = 10;
    native = cpu;
    if (!nc_leave_pad_dispatch(&native))
        return false;
    interp_resume_exe(&cpu, 0x80042f54);
    return !memcmp(&native, &cpu, sizeof cpu) && !memcmp(before, nc_ram, RAM_SIZE);
}

static bool playback_read_destination(CPUState *cpu) {
    u32 expected = cpu->r[31];
    return nc_poll_playback_input(cpu) == expected;
}

static bool playback_read(void) {
    const u32 records = 0x80170000;
    CPUState cpu = initial();
    cpu.r[4] = 0;
    cpu.budget = 2;
    if (nc_poll_playback_input(&cpu) != 0x80042e18)
        return false;
    MEM_W32(gp + 0x244, config);
    MEM_W32(config, 0);
    MEM_W32(config + 4, 0);
    MEM_W32(gp + 0x184, records);
    MEM_W32(gp + 0x188, 0);
    const u32 words[] = {0, 1, 0x00400000, 0x00204001};
    for (unsigned i = 0; i < sizeof words / sizeof words[0]; ++i) {
        for (unsigned ended = 0; ended < 2; ++ended) {
            MEM_W32(records, ended ? 0x4e414c41 : 0x12345678);
            MEM_W32(packet, (~words[i] << 16) | 0x4100);
            MEM_W32(packet + 34, (~words[i] & 0xffff0000) | 0x4100);
            cpu.r[31] = words[i] ? 0x80042e38 : 0x80042e30;
            cpu.budget = 4096;
            if (!compare(cpu, 0x80042e18, playback_read_destination, 2))
                return false;
        }
    }
    return true;
}

static bool pad_dispatch_entry(void) {
    CPUState input = initial();
    input.r[31] = 0; /* stop at the common return, after restoring the dispatch frame */
    MEM_W32(gp + 0x244, config);
    MEM_W32(gp + 0x190, 0x21);
    MEM_W32(packet, 0xffff4100);
    MEM_W32(packet + 34, 0xffff4100);
    for (unsigned mode = 0; mode <= 0x30; mode += 0x10) {
        for (unsigned bits = 0; bits < 4; ++bits) {
            MEM_W32(config, mode | ((bits & 1) << 15));
            MEM_W32(config + 4, 0x02000010 | ((bits & 2) << 17));
            MEM_W32(input.r[29] - 4, 0x12345678);
            MEM_W32(input.r[29] - 8, 0x87654321);
            memcpy(before, nc_ram, RAM_SIZE);
            CPUState low = input;
            low.budget = 24;
            CPUState native = low;
            if (nc_enter_pad_dispatch(&native) != 0x80042d9c || memcmp(&native, &low, sizeof low) ||
                memcmp(before, nc_ram, RAM_SIZE))
                return false;
            native = input;
            u32 resume = nc_enter_pad_dispatch(&native);
            if (resume != (mode ? 0x80042de4u : 0x80042e7cu) ||
                MEM_R32(input.r[29] - 4) != input.r[31] || MEM_R32(input.r[29] - 8) != input.r[16])
                return false;
            if (!mode || bits) {
                u32 expected_v0 = bits & 1 ? 0x8000 : mode ? 0x40000 : 0;
                int cycles = !mode ? 13 : bits & 1 ? 15 : 22;
                if (native.r[2] != expected_v0 || native.r[3] != (mode ? 0x40000 : expected_v0) ||
                    native.r[4] != config || native.budget != input.budget - cycles)
                    return false;
            }
            interp_resume_exe(&native, resume);
            memcpy(after, nc_ram, RAM_SIZE);
            memcpy(nc_ram, before, RAM_SIZE);
            CPUState guest = input;
            interp_resume_exe(&guest, 0x80042d9c);
            if (memcmp(&native, &guest, sizeof guest) || memcmp(after, nc_ram, RAM_SIZE))
                return false;
        }
    }
    return true;
}

static bool playback_poll_destination(CPUState *cpu) {
    return nc_pad_playback_poll_gate(cpu) == cpu->r[31];
}

static bool playback_poll_gate(void) {
    CPUState cpu = initial();
    cpu.budget = 19;
    if (nc_pad_playback_poll_gate(&cpu) != 0x80042de4)
        return false;
    cpu.budget = 20;
    MEM_W32(gp + 0x244, config);
    for (unsigned bits = 0; bits < 4; ++bits) {
        MEM_W32(config, 0x80000020 | ((bits & 1) << 4));
        MEM_W32(config + 4, 0x81000008 | ((bits & 2) << 24));
        cpu.r[31] = bits ? 0x80042f54 : 0x80042e18;
        if (!compare(cpu, 0x80042de4, playback_poll_destination, 19))
            return false;
    }
    return true;
}

static bool playback_sequence_result(CPUState *cpu) {
    return nc_pad_playback_interrupt(cpu, true);
}

static bool playback_live_press(CPUState *cpu) {
    return nc_pad_playback_interrupt(cpu, false);
}

static bool playback_interrupt(void) {
    CPUState cpu = initial();
    cpu.r[16] = 0x02000000;
    cpu.r[31] = 0x80042f54;
    MEM_W32(gp + 0x244, config);
    const u32 results[] = {0, 1, 0x10000, 0xabcd0041};
    for (unsigned i = 0; i < sizeof results / sizeof results[0]; ++i) {
        cpu.r[2] = results[i];
        for (unsigned set = 0; set < 2; ++set) {
            for (unsigned sequence = 0; sequence < 2; ++sequence) {
                MEM_W32(config + 4, 0x80345678 | (set << 25));
                MEM_W32(0x800d7c30, 0xbeefdead);
                MEM_W32(0x8008f164, 0x11223344);
                cpu.budget = sequence ? 24 : 22;
                if (!compare(cpu, sequence ? 0x80042e30 : 0x80042e38,
                             sequence ? playback_sequence_result : playback_live_press,
                             cpu.budget - 1))
                    return false;
            }
        }
    }
    return true;
}

static bool select_path_matches(CPUState *cpu) {
    return nc_pad_select_edge(cpu) == cpu->r[31];
}

static bool pad_select_edge(void) {
    const u32 words[] = {0, 1, 8, 9, 0x00010000, 0xabcd4011};
    CPUState cpu = initial();
    cpu.budget = 20;
    if (nc_pad_select_edge(&cpu) != 0x80042efc)
        return false;
    cpu.budget = 21;
    MEM_W32(gp + 0x244, config);
    for (unsigned i = 0; i < sizeof words / sizeof words[0]; ++i) {
        cpu.r[16] = words[i];
        for (unsigned held = 0; held < 2; ++held) {
            for (unsigned flagged = 0; flagged < 2; ++flagged) {
                bool new_press = !flagged && (words[i] & 1) && !held;
                cpu.r[31] = new_press ? 0x80042f40 : 0x80042f54;
                MEM_W32(config, 0x80000020 | (flagged << 6));
                MEM_W32(gp + 0x144, 0x12340008 | held);
                if (!compare(cpu, 0x80042efc, select_path_matches, 20))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_scan_destination(CPUState *cpu) {
    u32 buttons = cpu->r[4];
    bool scan = (buttons & 0xf01) && (buttons & ~MEM_R32(gp + 0x18c));
    u32 destination = nc_menu_button_scan_entry(cpu);
    if (destination != (scan ? 0x8006718c : 0x80067308))
        return false;
    /* Finish the disc routine with its stack frame still allocated. */
    interp_resume_exe(cpu, destination);
    return true;
}

static bool menu_button_scan_edges(void) {
    const u32 buttons[] = {0, 1, 0x100, 0x200, 0x400, 0x800, 0x4000, 0xf01, 0x80004001};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        const u32 held[] = {0, buttons[i], 1, 0x80004000};
        for (unsigned j = 0; j < sizeof held / sizeof held[0]; ++j) {
            CPUState cpu = initial();
            cpu.r[4] = buttons[i];
            cpu.r[31] = 0;
            MEM_W32(gp + 0x18c, held[j]);
            memset(nc_ram + ((cpu.r[29] - 0x38) & (RAM_SIZE - 1)), 0xa5, 0x38);
            if (!compare(cpu, 0x80067130, menu_scan_destination, 25))
                return false;
        }
    }
    return true;
}

static bool menu_sequence_destination(CPUState *cpu) {
    return nc_menu_sequence_match(cpu) == cpu->r[31];
}

static bool menu_sequence_matches(void) {
    const struct {
        u32 buttons, destination;
        u16 expected;
        u8 type, progress;
    } cases[] = {
        {0, 0x8006725c, 0, 0, 0},
        {1, 0x8006725c, 1, 255, 0},
        {1, 0x80067200, 1, 10, 3},
        {0x300, 0x800672e0, 0x300, 10, 0},
        {0x301, 0x800672ec, 0x300, 10, 1},
        {0x8000, 0x800672ec, 0x8000, 10, 2},
        {0xffff8000, 0x800672e0, 0x8000, 10, 255},
    };
    for (unsigned index = 0; index <= 10; ++index) {
        u32 record = 0x80088594 + index * 50;
        for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
            CPUState cpu = initial();
            cpu.budget = 40;
            cpu.r[19] = index;
            cpu.r[2] = 2 * index;
            cpu.r[20] = cases[i].buttons;
            cpu.r[21] = 0x80088594;
            cpu.r[22] = 0x80088596;
            cpu.r[31] = cases[i].destination;
            u32 step = record + 2 + 2 * cases[i].progress;
            u16 saved_header = MEM_R16(record), saved_step = MEM_R16(step);
            MEM_W8(record, cases[i].progress);
            MEM_W8(record + 1, cases[i].type);
            MEM_W16(step, cases[i].expected);
            MEM_W32(gp + 0x244, config);
            MEM_W32(config + 4, 0xabcd0001);
            bool ok = compare(cpu, 0x8006718c, menu_sequence_destination, 39);
            MEM_W16(record, saved_header);
            MEM_W16(step, saved_step);
            if (!ok)
                return false;
        }
    }
    return true;
}

static bool menu_record_destination(CPUState *cpu) {
    return nc_menu_record_sequence(cpu) == cpu->r[31];
}

static bool menu_record_sequences(void) {
    const struct {
        u32 buttons, destination;
        u16 expected;
    } cases[] = {
        {0, 0x800672ec, 1},         {1, 0x800672b4, 1},           {0x300, 0x800672e0, 0x300},
        {0x301, 0x800672ec, 0x300}, {0x8000, 0x800672ec, 0x8000}, {0xffff8000, 0x800672e0, 0x8000},
    };
    for (unsigned index = 0; index <= 10; ++index) {
        u32 type = index == 10 ? 255 : index;
        u32 descriptor = 0x80088178 + 28 * type;
        u32 record = 0x80088594 + 50 * index;
        u32 progress = index == 10 ? 255 : index;
        u32 step = record + 2 + 2 * progress;
        u32 saved_flags = MEM_R32(descriptor);
        u8 saved_progress = MEM_R8(record);
        u16 saved_step = MEM_R16(step);
        for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
            for (unsigned enabled = 0; enabled < 2; ++enabled) {
                CPUState cpu = initial();
                cpu.budget = 29;
                cpu.r[2] = type * 8;
                cpu.r[3] = type;
                cpu.r[4] = index * 50;
                cpu.r[20] = cases[i].buttons;
                cpu.r[21] = 0x80088594;
                cpu.r[22] = 0x80088596;
                cpu.r[23] = 0x02000000;
                cpu.r[31] = enabled ? cases[i].destination : 0x800672f8;
                MEM_W32(descriptor, enabled ? 0x82000001 : 0x80000001);
                MEM_W8(record, progress);
                MEM_W16(step, cases[i].expected);
                if (!compare(cpu, 0x8006725c, menu_record_destination, 28))
                    return false;
            }
        }
        MEM_W32(descriptor, saved_flags);
        MEM_W8(record, saved_progress);
        MEM_W16(step, saved_step);
    }
    return true;
}

static bool store_menu_match(CPUState *c) {
    return nc_menu_store_progress(c, true);
}

static bool clear_menu_mismatch(CPUState *c) {
    return nc_menu_store_progress(c, false);
}

static bool advance_menu_scan(CPUState *c) {
    return nc_menu_next_record(c, true) == c->r[31];
}

static bool resume_menu_scan(CPUState *c) {
    return nc_menu_next_record(c, false) == c->r[31];
}

static bool menu_enabled_record_destination(CPUState *cpu) {
    return nc_menu_advance_enabled_record(cpu) == cpu->r[31];
}

static bool menu_enabled_records(void) {
    CPUState cpu = initial();
    cpu.r[23] = 0x02000000;
    cpu.r[31] = 0x80067240;
    MEM_W32(gp + 0x244, config);
    MEM_W32(config + 4, 0);
    for (unsigned index = 0; index < 10; ++index) {
        cpu.r[16] = index * 50;
        cpu.r[17] = 0x80088594 + cpu.r[16];
        u32 type = MEM_R8(cpu.r[17] + 1);
        u32 flags = 0x80088178 + type * 28;
        u32 saved = MEM_R32(flags);
        for (unsigned enabled = 0; enabled < 2; ++enabled) {
            MEM_W32(flags, enabled ? 0x82000001 : 0x80000001);
            if (!compare(cpu, 0x80067200, nc_menu_apply_enabled_record, 20))
                return false;
        }
        MEM_W32(flags, saved);
    }
    const u32 indices[] = {0, 8, 9, 10, 0x7fffffff, 0xffffffff};
    cpu.budget = 8;
    for (unsigned i = 0; i < sizeof indices / sizeof indices[0]; ++i) {
        cpu.r[18] = indices[i];
        cpu.r[31] = (s32)(indices[i] + 1u) < 10 ? 0x80067200 : 0x800672fc;
        if (!compare(cpu, 0x80067240, menu_enabled_record_destination, 7))
            return false;
    }
    return true;
}

static bool menu_completed_sequence(void) {
    CPUState cpu = initial();
    cpu.r[4] = 0x80160000;
    cpu.r[31] = 0x800672bc;
    MEM_W32(gp + 0x244, config);
    MEM_W32(config + 4, 0);
    MEM_W8(cpu.r[4] + 1, 3);
    if (!compare(cpu, 0x800672b4, nc_menu_apply_sequence, 2))
        return false;

    cpu.r[31] = 0x800672f8;
    cpu.budget = 70;
    const u32 records = 0x80088594;
    u8 saved[11];
    for (unsigned i = 0; i < 11; ++i) {
        saved[i] = MEM_R8(records + 50 * i);
        MEM_W8(records + 50 * i, 0xf0 + i);
    }
    bool ok = compare(cpu, 0x800672bc, nc_menu_reset_sequences, 69);
    for (unsigned i = 0; i < 11; ++i)
        MEM_W8(records + 50 * i, saved[i]);
    return ok;
}

static bool menu_record_progress(void) {
    const u32 positions[] = {1, 255, 256};
    CPUState cpu = initial();
    cpu.budget = 4;
    cpu.r[4] = 50 * 7;
    cpu.r[21] = 0x80160000;
    cpu.r[31] = 0x800672f8;
    u32 fixed = 0x80088594 + cpu.r[4], saved = MEM_R8(fixed);
    for (unsigned i = 0; i < sizeof positions / sizeof positions[0]; ++i) {
        cpu.r[3] = positions[i];
        MEM_W8(cpu.r[21] + cpu.r[4], 0xa5);
        MEM_W8(fixed, 0x5a);
        if (!compare(cpu, 0x800672e0, store_menu_match, 3) ||
            !compare(cpu, 0x800672ec, clear_menu_mismatch, 3))
            return false;
    }
    MEM_W8(fixed, saved);
    const u32 indices[] = {0, 9, 10, 11, 0x7fffffff, 0xffffffff};
    for (unsigned increment = 0; increment < 2; ++increment) {
        int cost = increment ? 4 : 3;
        cpu.budget = cost + 1;
        for (unsigned i = 0; i < sizeof indices / sizeof indices[0]; ++i) {
            cpu.r[19] = indices[i];
            cpu.r[31] = (s32)(indices[i] + increment) < 11 ? 0x8006718c : 0x80067308;
            if (!compare(cpu, increment ? 0x800672f8 : 0x800672fc,
                         increment ? advance_menu_scan : resume_menu_scan, cost))
                return false;
        }
    }
    return true;
}

static bool menu_scan_history(void) {
    const u32 records = 0x80088594;
    u16 headers[11];
    for (unsigned i = 0; i < 11; ++i) {
        headers[i] = MEM_R16(records + 50 * i);
        MEM_W16(records + 50 * i, 0);
    }
    u16 saved_step = MEM_R16(records + 4);
    u32 saved_flags = MEM_R32(0x80088178);
    MEM_W32(0x80088178, 0); /* skip ordinary records */
    MEM_W16(records + 4, 0x100);
    const struct {
        u32 previous, buttons;
        u8 progress;
    } cases[] = {
        {0xffffffff, 0, 1}, {0, 0x100, 2}, {0x100, 0x100, 1}, {0x100, 0x300, 0}, {0, 0x80000100, 0},
    };
    CPUState cpu = initial();
    cpu.r[31] = 0x800687d8;
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        MEM_W16(records, 0x0a01); /* type 10, waiting for sequence step one */
        MEM_W32(gp + 0x18c, cases[i].previous);
        cpu.r[30] = cases[i].buttons;
        if (!compare(cpu, 0x800687cc, nc_menu_scan_and_save_buttons, 2) ||
            MEM_R8(records) != cases[i].progress || MEM_R32(gp + 0x18c) != cases[i].buttons)
            return false;
    }
    MEM_W32(0x80088178, saved_flags);
    MEM_W16(records + 4, saved_step);
    for (unsigned i = 0; i < 11; ++i)
        MEM_W16(records + 50 * i, headers[i]);
    return true;
}

static bool menu_shoulder_destination(CPUState *cpu) {
    return nc_menu_record_shoulders(cpu) == cpu->r[31];
}

static bool menu_triangle_destination(CPUState *cpu) {
    return nc_menu_record_triangle(cpu) == cpu->r[31];
}

static bool menu_record_select_destination(CPUState *cpu) {
    return nc_menu_record_select(cpu) == cpu->r[31];
}

static bool menu_apply_record_select(void) {
    CPUState cpu = initial();
    const u32 record = 0x80088438;
    u16 saved_target = MEM_R16(record + 6);
    cpu.r[5] = record;
    cpu.r[31] = 0x80068cf8;
    MEM_W32(gp + 0x244, config);
    MEM_W32(gp + 0x190, 10);
    MEM_W16(0x800d7c6c, 0);    /* no sound assigned */
    MEM_W16(record + 6, 0xff); /* stay on this menu record */
    MEM_W32(config, 0x100000); /* the action clears this bit */
    MEM_W32(gp + 0x18c, 0x80004001);
    MEM_W32(0x8008eee4, 0xffffffff);
    bool ok = compare(cpu, 0x80068980, nc_menu_apply_record_select, 2) &&
              MEM_R32(gp + 0x18c) == 0 && MEM_R32(0x8008eee4) == 1 && MEM_R32(config) == 0;
    MEM_W16(record + 6, saved_target);
    return ok;
}

static bool menu_record_dispatch_and_select(void) {
    CPUState cpu = initial();
    const u32 record = 0x80160000, item = 0x80170000;
    cpu.r[2] = 0x800883c0;
    cpu.r[5] = record - cpu.r[2];
    cpu.r[6] = 0x80;
    cpu.r[31] = 0x80068944;
    MEM_W32(record, item);
    MEM_W16(record + 4, 1);
    MEM_W16(record + 10, 0);
    MEM_W32(item + 4, 0);
    if (!compare(cpu, 0x8006893c, nc_menu_dispatch_record_action, 2))
        return false;

    const u32 words[] = {0, 1, 0x1000, 0xabcd1001};
    cpu.budget = 20;
    for (unsigned record_index = 9; record_index <= 11; ++record_index) {
        MEM_W32(gp + 0x190, record_index);
        for (unsigned i = 0; i < sizeof words / sizeof words[0]; ++i) {
            cpu.r[30] = words[i];
            for (unsigned held = 0; held < 2; ++held) {
                MEM_W32(gp + 0x18c, 0x1200 | held);
                bool fresh = record_index == 10 && (words[i] & 1) && !held;
                cpu.r[31] = fresh ? 0x80068980 : 0x80068d00;
                if (!compare(cpu, 0x80068944, menu_record_select_destination, 19))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_record_repeat_destination(CPUState *cpu) {
    return nc_menu_record_direction_repeat(cpu) == cpu->r[31];
}

static bool menu_record_direction_repeats(void) {
    const u32 counts[] = {0, 4, 5, 0x7fffffff, 0xffffffff};
    const u32 previous[] = {0, 0x50, 0xa0, 0xf0};
    for (unsigned mask = 0; mask < 16; ++mask) {
        u32 buttons = mask << 4;
        for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
            for (unsigned j = 0; j < sizeof previous / sizeof previous[0]; ++j) {
                CPUState cpu = initial();
                cpu.budget = 31;
                cpu.r[30] = buttons | (j & 1 ? 0x80000400 : 0);
                cpu.r[3] = i * 12;
                MEM_W32(gp + 0x194, counts[i]);
                MEM_W32(gp + 0x18c, previous[j]);
                u32 selected = buttons & 0x10   ? 0x10
                               : buttons & 0x40 ? 0x40
                               : buttons & 0x80 ? 0x80
                                                : buttons & 0x20;
                bool suppressed = (s32)(counts[i] + 1u) < 6 && (selected & previous[j]);
                cpu.r[31] = !selected ? 0x80068adc : suppressed ? 0x80068cf8 : 0x80068ce0;
                if (!compare(cpu, 0x800689a8, menu_record_repeat_destination, 30))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_shoulder_repeat_destination(CPUState *cpu) {
    return nc_menu_record_shoulder_repeat(cpu) == cpu->r[31];
}

static bool menu_record_shoulder_repeats(void) {
    const u32 counts[] = {0, 4, 5, 0x7fffffff, 0xffffffff};
    for (unsigned mask = 0; mask < 4; ++mask) {
        for (unsigned history = 0; history < 4; ++history) {
            for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
                CPUState cpu = initial();
                cpu.budget = 26;
                cpu.r[30] = (mask << 10) | (i & 1 ? 0xabcd4000 : 0);
                cpu.r[2] = cpu.r[30] & 0x400;
                cpu.r[3] = 12 * i;
                MEM_W32(gp + 0x194, counts[i]);
                MEM_W32(gp + 0x18c, history << 10);
                u32 first = mask & 1 ? 1 : mask & 2;
                bool held = (history & first) && (s32)(counts[i] + 1u) < 6;
                cpu.r[31] = !first ? 0x80068b74 : held ? 0x80068cf8 : 0x80068ce0;
                if (!compare(cpu, 0x80068adc, menu_shoulder_repeat_destination, 25))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_face_edge_destination(CPUState *cpu) {
    return nc_menu_record_face_edges(cpu) == cpu->r[31];
}

static bool menu_record_face_edges(void) {
    const u32 pairs[] = {0, 0x4000, 0x1000, 0x5000};
    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            for (unsigned square = 0; square < 2; ++square) {
                CPUState cpu = initial();
                cpu.budget = 31;
                cpu.r[30] = pairs[i] | (square ? 0xabcd8000 : 0);
                cpu.r[2] = cpu.r[30] & 0x4000;
                cpu.r[3] = 12 * 7;
                MEM_W32(gp + 0x190, square ? 0xffffffff : 10);
                MEM_W32(gp + 0x18c, pairs[j]);
                cpu.r[31] = (pairs[i] & ~pairs[j]) ? 0x80068ce0 : 0x80068bec;
                if (!compare(cpu, 0x80068b74, menu_face_edge_destination, 30))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_face_repeat_destination(CPUState *cpu) {
    return nc_menu_record_face_repeat(cpu) == cpu->r[31];
}

static bool menu_record_face_repeats(void) {
    const u32 words[] = {0, 0x8000, 0x2000, 0xa000};
    const u32 counts[] = {0, 4, 5, 0x7fffffff, 0xffffffff};
    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            for (unsigned k = 0; k < sizeof counts / sizeof counts[0]; ++k) {
                CPUState cpu = initial();
                cpu.budget = 32;
                cpu.r[30] = words[i] | (k & 1 ? 0xabcd0008 : 0);
                cpu.r[2] = words[i] & 0x8000;
                MEM_W32(gp + 0x190, k & 1 ? 0xffffffff : 7);
                MEM_W32(gp + 0x194, counts[k]);
                MEM_W32(gp + 0x18c, words[j]);
                u32 first = words[i] & 0x8000 ? 0x8000 : words[i] & 0x2000;
                bool held = (words[j] & first) && (s32)(counts[k] + 1u) < 6;
                cpu.r[31] = !first ? 0x80068ca4 : held ? 0x80068cf8 : 0x80068ce0;
                if (!compare(cpu, 0x80068bec, menu_face_repeat_destination, 31))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_record_start_destination(CPUState *cpu) {
    return nc_menu_record_start(cpu) == cpu->r[31];
}

static bool menu_record_start_and_dispatch(void) {
    CPUState cpu = initial();
    cpu.budget = 20;
    for (unsigned index = 0; index < 3; ++index) {
        MEM_W32(gp + 0x190, index);
        for (unsigned bits = 0; bits < 4; ++bits) {
            cpu.r[30] = 0x80001000 | ((bits & 1) << 3);
            cpu.r[2] = cpu.r[30] & 8;
            MEM_W32(gp + 0x18c, 0x40 | ((bits & 2) << 2));
            cpu.r[31] = bits != 1 ? 0x80068cf4 : index == 1 ? 0x80068ce0 : 0x80068d00;
            if (!compare(cpu, 0x80068ca4, menu_record_start_destination, 19))
                return false;
        }
    }
    cpu = initial();
    cpu.r[5] = 0x800883cc;
    cpu.r[6] = 0x20;
    cpu.r[30] = 0xbeef0008;
    cpu.r[31] = 0x80068cf8;
    MEM_W32(gp + 0x190, 1);
    u16 saved_target = MEM_R16(cpu.r[5] + 6);
    MEM_W16(cpu.r[5] + 6, 0xff); /* stay on the current record */
    bool ok = compare(cpu, 0x80068ce0, nc_menu_dispatch_and_save_buttons, 2);
    MEM_W16(cpu.r[5] + 6, saved_target);
    MEM_W32(gp + 0x194, 6);
    return ok && MEM_R32(gp + 0x18c) == cpu.r[30] &&
           compare(cpu, 0x80068cf4, nc_menu_clear_repeat, 1);
}

static bool menu_load_record_history(CPUState *cpu) {
    return nc_menu_save_record_buttons(cpu, true) == cpu->r[31];
}

static bool menu_save_record_history(CPUState *cpu) {
    return nc_menu_save_record_buttons(cpu, false) == cpu->r[31];
}

static bool menu_record_button_history(void) {
    const u32 actor = 0x80160000;
    u32 saved_actor = MEM_R32(0x800ce9c4);
    for (unsigned load = 0; load < 2; ++load) {
        int cutoff = load ? 20 : 16;
        for (unsigned match = 0; match < 2; ++match) {
            for (unsigned present = 0; present < 2; ++present) {
                CPUState cpu = initial();
                cpu.budget = cutoff + 1;
                cpu.r[2] = 100;
                cpu.r[3] = load ? 42 : 99 + match;
                cpu.r[30] = present ? 0xbeef4010 : 0;
                cpu.r[31] = match ? 0x80068d30 : 0x80068d3c;
                MEM_W32(gp + 0x190, load ? 99 + match : 42);
                MEM_W32(gp + 0x18c, 0x12345678);
                MEM_W32(0x800ce9c4, present ? actor : 0);
                MEM_W32(actor + 0x2f8, 0xabcdef01);
                if (!compare(cpu, load ? 0x80068cf8 : 0x80068d00,
                             load ? menu_load_record_history : menu_save_record_history, cutoff))
                    return false;
            }
        }
    }
    MEM_W32(0x800ce9c4, saved_actor);
    return true;
}

static bool menu_record_101_destination(CPUState *cpu) {
    u32 stop = cpu->r[31];
    return nc_menu_check_record_101(cpu) == stop;
}

static bool menu_record_history_resets(void) {
    CPUState cpu = initial();
    MEM_W32(gp + 0x244, config);
    MEM_W32(config, 0); /* take the guest call's short return */
    cpu.r[31] = 0x80068d3c;
    MEM_W32(gp + 0x190, 100);
    MEM_W32(gp + 0x18c, 0xabcd4008);
    if (!compare(cpu, 0x80068d30, nc_menu_reset_record_100, 3))
        return false;
    for (unsigned index = 100; index <= 102; ++index) {
        MEM_W32(gp + 0x190, index);
        MEM_W32(gp + 0x18c, 0xabcd4008);
        cpu.r[31] = index == 101 ? 0x80068fe4 : 0x80068d60;
        if (!compare(cpu, 0x80068d3c, menu_record_101_destination, 9))
            return false;
    }
    return true;
}

static bool menu_record_four_destination(CPUState *cpu) {
    return nc_menu_record_four_timing(cpu) == cpu->r[31];
}

static bool menu_record_four_timing(void) {
    const u32 flags[] = {0x40, 0x800, 0x1000, 0x80000000};
    const s32 elapsed[] = {-1, 0, 599, 600, 24000, 24001};
    MEM_W32(gp + 0x244, config);
    for (unsigned mode = 0; mode < 4; ++mode) {
        MEM_W32(config, flags[mode]);
        for (unsigned index = 3; index <= 4; ++index) {
            MEM_W32(gp + 0x190, index);
            for (unsigned i = 0; i < sizeof elapsed / sizeof elapsed[0]; ++i) {
                MEM_W32(gp + 0x3e8, 0xfffffff0);
                MEM_W32(0x8008ef10, 0xfffffff0u + (u32)elapsed[i]);
                for (unsigned cross = 0; cross < 2; ++cross) {
                    CPUState cpu = initial();
                    cpu.budget = 34;
                    cpu.r[30] = cross ? 0xabcd4010 : 0;
                    cpu.r[31] = 0x80068dd4;
                    if (!mode)
                        cpu.r[31] = 0x80068e84;
                    else if (index == 4 && elapsed[i] < 600)
                        cpu.r[31] = 0x80068fe4;
                    else if (index == 4 && elapsed[i] > 24000)
                        cpu.r[31] = 0x80068dbc;
                    if (!compare(cpu, 0x80068d60, menu_record_four_destination, 33))
                        return false;
                }
            }
        }
    }
    return true;
}

static bool menu_record_cross(void) {
    const u32 buttons[] = {0, 0x10, 0x4000, 0xabcd4010};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[30] = buttons[i];
        cpu.r[31] = 0x80068dd4;
        MEM_W32(gp + 0x190, 4);
        if (!compare(cpu, 0x80068dbc, nc_menu_dispatch_timed_record, 5))
            return false;
        cpu.r[2] = buttons[i] & 0x4000;
        cpu.r[31] = 0x80068e18;
        for (unsigned record = 3; record <= 4; ++record) {
            for (unsigned held = 0; held < 2; ++held) {
                MEM_W32(gp + 0x190, record);
                MEM_W32(gp + 0x18c, 0x40 | (held << 14));
                if (!compare(cpu, 0x80068dd4, nc_menu_record_cross, 20))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_record_103_destination(CPUState *cpu) {
    return nc_menu_check_record_103(cpu) == cpu->r[31];
}

static bool menu_record_modes(void) {
    const u32 flags[] = {0, 0x80001800, 0xa5a5ffff};
    for (unsigned record = 101; record <= 104; ++record) {
        for (unsigned i = 0; i < sizeof flags / sizeof flags[0]; ++i) {
            CPUState cpu = initial();
            MEM_W32(gp + 0x244, config);
            MEM_W32(config, flags[i]);
            MEM_W32(gp + 0x18c, 0xabcd4010);
            MEM_W32(gp + 0x190, record);
            cpu.r[31] = 0x80068e50;
            cpu.budget = 23;
            if (!compare(cpu, 0x80068e18, nc_menu_check_record_102, 22))
                return false;
            cpu.r[3] = record;
            cpu.r[2] = 103;
            cpu.r[31] = record == 103 ? 0x80068fe4 : 0x80068e84;
            cpu.budget = 18;
            if (!compare(cpu, 0x80068e50, menu_record_103_destination, 17))
                return false;
        }
    }
    return true;
}

static bool menu_mode_up_destination(CPUState *cpu) {
    return nc_menu_mode_up(cpu) == cpu->r[31];
}

static bool menu_mode_up(void) {
    const u32 buttons[] = {0, 0x10, 0x40, 0x4050};
    for (unsigned enabled = 0; enabled < 2; ++enabled) {
        MEM_W32(gp + 0x244, config);
        MEM_W32(config, 0x80000000 | (enabled << 15));
        for (unsigned held = 0; held < 2; ++held) {
            MEM_W32(gp + 0x18c, 0x40 | (held << 4));
            for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
                CPUState cpu = initial();
                cpu.budget = 35;
                cpu.r[30] = buttons[i];
                MEM_W32(gp + 0x190, i);
                MEM_W32(0x800cbff8, held ? 0xabcd8008 : 0xabcd0010);
                cpu.r[31] = 0x80068ee8;
                if (!enabled)
                    cpu.r[31] = 0x80068fe4;
                else if ((buttons[i] & 0x10) && !held)
                    cpu.r[31] = 0x80068f0c;
                if (!compare(cpu, 0x80068e84, menu_mode_up_destination, 34))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_mode_down_destination(CPUState *cpu) {
    return nc_menu_mode_down(cpu) == cpu->r[31];
}

static bool menu_mode_directions(void) {
    const u32 buttons[] = {0, 0x4000, 0x40, 0x4050};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        for (unsigned held = 0; held < 2; ++held) {
            CPUState cpu = initial();
            cpu.r[30] = buttons[i];
            cpu.r[2] = buttons[i] & 0x40;
            cpu.budget = 14;
            MEM_W32(gp + 0x190, i);
            MEM_W32(gp + 0x18c, 0x10 | (held << 6));
            cpu.r[31] = !cpu.r[2] ? 0x80068f38 : held ? 0x80068f34 : 0x80068f0c;
            if (!compare(cpu, 0x80068ee8, menu_mode_down_destination, 13))
                return false;
        }
    }
    for (unsigned record = 3; record <= 4; ++record) {
        for (unsigned action = 4; action <= 8; action *= 2) {
            CPUState cpu = initial();
            cpu.r[2] = record;
            cpu.r[4] = cpu.r[22];
            cpu.r[6] = action;
            cpu.r[30] = action == 4 ? 0x4010 : 0x4040;
            cpu.r[31] = 0x80068fe4;
            MEM_W32(gp + 0x190, record);
            if (!compare(cpu, 0x80068f0c, nc_menu_dispatch_direction, 7))
                return false;
        }
    }
    return true;
}

static bool menu_input_action_dispatch(void) {
    const u32 actions[] = {4, 8, 0x10, 0x20};
    const u32 buttons[] = {0, 0x10, 0x40, 0x4000, 0x1000, 0xabcd5050};
    for (unsigned i = 0; i < sizeof actions / sizeof actions[0]; ++i) {
        for (unsigned j = 0; j < sizeof buttons / sizeof buttons[0]; ++j) {
            CPUState cpu = initial();
            cpu.r[2] = 3 + (j & 1);
            cpu.r[4] = cpu.r[22];
            cpu.r[6] = actions[i];
            cpu.r[30] = buttons[j];
            cpu.r[31] = 0x800687cc;
            MEM_W32(gp + 0x190, cpu.r[2]);
            MEM_W32(gp + 0x18c, ~buttons[j]);
            if (!compare(cpu, 0x800685fc, nc_menu_dispatch_input_action, 7))
                return false;
        }
    }
    return true;
}

static bool menu_face_mask_cross(CPUState *cpu) {
    return nc_menu_mode_face_buttons(cpu, true) == cpu->r[31];
}

static bool menu_face_use_cross(CPUState *cpu) {
    return nc_menu_mode_face_buttons(cpu, false) == cpu->r[31];
}

static bool menu_mode_face_buttons(void) {
    const u32 buttons[] = {0, 0x4000, 0x1000, 0x5000};
    for (unsigned entry = 0; entry < 2; ++entry) {
        int cutoff = entry ? 22 : 23;
        for (unsigned current = 0; current < 4; ++current) {
            for (unsigned previous = 0; previous < 4; ++previous) {
                CPUState cpu = initial();
                cpu.budget = cutoff + 1;
                cpu.r[30] = buttons[current] | (entry ? 0 : 0x40);
                cpu.r[2] = entry ? buttons[current] & 0x4000 : 0x40;
                cpu.r[31] = (buttons[current] & ~buttons[previous]) ? 0x80068f88 : 0x80068fa8;
                MEM_W32(gp + 0x190, current + 5);
                MEM_W32(gp + 0x18c, buttons[previous] | (entry ? 0 : 0x40));
                if (!compare(cpu, entry ? 0x80068f38 : 0x80068f34,
                             entry ? menu_face_use_cross : menu_face_mask_cross, cutoff))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_mode_face_result(void) {
    const u32 buttons[] = {0, 0x1000, 0x4000, 0x5000};
    const u32 records[] = {0, 102, 103, 104, 105, 106, 107, 0xffffffff};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[30] = buttons[i];
        cpu.r[31] = 0x80068fe4;
        cpu.budget = 14;
        for (unsigned j = 0; j < sizeof records / sizeof records[0]; ++j) {
            MEM_W32(gp + 0x190, records[j]);
            MEM_W32(gp + 0x18c, 0xabcd4010);
            if (!compare(cpu, 0x80068fa8, nc_menu_mode_record_result, 13))
                return false;
        }
    }
    for (unsigned action = 0x10; action <= 0x20; action *= 2) {
        CPUState cpu = initial();
        cpu.r[2] = 1;
        cpu.r[4] = cpu.r[22];
        cpu.r[6] = action;
        cpu.r[30] = action == 0x10 ? 0x5000 : 0x1000;
        cpu.r[31] = 0x80068fa8;
        MEM_W32(gp + 0x190, 1);
        u32 target = 0x800883cc + 6;
        u16 saved = MEM_R16(target);
        MEM_W16(target, 0xff);
        bool ok = compare(cpu, 0x80068f88, nc_menu_dispatch_face_button, 7);
        MEM_W16(target, saved);
        if (!ok)
            return false;
    }
    return true;
}

static bool menu_input_entry(void) {
    const u32 buttons[] = {0, 0x4000, 0x1000, 0x5010};
    const u32 flags[] = {0, 0x10, 0x40, 0x50, 0x8000, 0x40000000};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        for (unsigned j = 0; j < sizeof flags / sizeof flags[0]; ++j) {
            CPUState cpu = initial();
            cpu.r[5] = buttons[i];
            cpu.budget = 31;
            u32 primary = j < 4 ? 1 : flags[j];
            u32 destination = (primary & 0xc0009840) || (flags[j] & 0x40) ? 0x800673bc : 0x80067400;
            MEM_W32(gp + 0x244, config);
            MEM_W32(config, primary);
            MEM_W32(config + 4, flags[j]);
            memset(nc_ram + ((cpu.r[29] - 0x48) & (RAM_SIZE - 1)), 0xa5, 0x48);
            memcpy(before, nc_ram, RAM_SIZE);
            CPUState native = cpu;
            if (nc_enter_menu_input(&native) != 0x80067358 || memcmp(&native, &cpu, sizeof cpu) ||
                memcmp(before, nc_ram, RAM_SIZE))
                return false;
            cpu.budget = 64;
            native = cpu;
            if (nc_enter_menu_input(&native) != destination)
                return false;
            memcpy(after, nc_ram, RAM_SIZE);
            memcpy(nc_ram, before, RAM_SIZE);
            /* Stop immediately after the selected branch with jr zero; nop.
             * Both instructions are outside the range under test. */
            u32 saved_jump = MEM_R32(destination), saved_delay = MEM_R32(destination + 4);
            MEM_W32(destination, 8);
            MEM_W32(destination + 4, 0);
            interp_resume_exe(&cpu, 0x80067358);
            MEM_W32(destination, saved_jump);
            MEM_W32(destination + 4, saved_delay);
            cpu.budget += 2;
            if (memcmp(&cpu, &native, sizeof cpu) || memcmp(nc_ram, after, RAM_SIZE))
                return false;
        }
    }
    return true;
}

static bool menu_mode_record_call(void) {
    const u32 modes[] = {0, 0x10, 0x80000040, 0xffffffff};
    const u32 buttons[] = {0, 0x1000, 0x4000, 0x5010};
    for (unsigned record = 1; record <= 2; ++record) {
        u32 count_address = 0x800883c0 + 12 * record + 4;
        u16 saved_count = MEM_R16(count_address);
        MEM_W16(count_address, 0); /* empty record in the action 2 callee */
        for (unsigned i = 0; i < sizeof modes / sizeof modes[0]; ++i) {
            CPUState cpu = initial();
            cpu.r[22] = 0x80150000;
            cpu.r[30] = buttons[i];
            cpu.r[31] = 0x800674a0;
            MEM_W32(gp + 0x190, record);
            MEM_W32(gp + 0x244, config);
            MEM_W32(config + 4, modes[i]);
            if (!compare(cpu, 0x800673bc, nc_menu_mode_record_call, 12) ||
                MEM_R32(config + 4) != (modes[i] & ~0x10u)) {
                MEM_W16(count_address, saved_count);
                return false;
            }
        }
        MEM_W16(count_address, saved_count);
    }
    return true;
}

static bool menu_mode_record_destination(CPUState *cpu) {
    return nc_menu_select_mode_record(cpu) == cpu->r[31];
}

static bool menu_mode_record_selection(void) {
    const u16 selectors[] = {19, 20, 21, 0xffff};
    const u32 buttons[] = {0, 0x1000, 0x4000, 0x5010};
    for (unsigned i = 0; i < sizeof selectors / sizeof selectors[0]; ++i) {
        MEM_W16(0x800d7c20, selectors[i]);
        for (unsigned index = 0; index < 4; ++index) {
            MEM_W32(gp + 0x190, index);
            u32 slot = 0x800d4d10 + 4 * index;
            u32 saved = MEM_R32(slot);
            MEM_W32(slot, 0x80150000 + index * 8);
            for (unsigned enabled = 0; enabled < 2; ++enabled) {
                CPUState cpu = initial();
                cpu.budget = 22;
                cpu.r[2] = enabled ? 0x10 : 0;
                cpu.r[30] = buttons[index];
                cpu.r[31] = enabled ? 0x8006745c : 0x800674a0;
                if (!compare(cpu, 0x80067400, menu_mode_record_destination, 21))
                    return false;
            }
            MEM_W32(slot, saved);
        }
    }
    return true;
}

static bool menu_record_timeout(void) {
    CPUState cpu = initial();
    cpu.r[4] = 0x80150000;
    cpu.r[5] = 0x80170000;
    cpu.r[6] = 2;
    cpu.r[31] = 0x80067464;
    MEM_W16(cpu.r[5] + 4, 0); /* empty record */
    if (!compare(cpu, 0x8006745c, nc_menu_call_selected_record, 2))
        return false;

    const u32 elapsed[] = {0xffffffff, 0, 11999, 12000, 12001, 12002, 0x7fffffff, 0x80000000};
    const u32 buttons[] = {0, 0x1000, 0x4000, 0x5010};
    cpu.r[31] = 0x800674a0;
    cpu.budget = 24;
    MEM_W32(gp + 0x244, config);
    MEM_W32(0x800cc040, 0xfffffff0);
    for (unsigned i = 0; i < sizeof elapsed / sizeof elapsed[0]; ++i) {
        MEM_W32(0x8008ef10, 0xfffffff0u + elapsed[i]);
        for (unsigned j = 0; j < sizeof buttons / sizeof buttons[0]; ++j) {
            u32 flags = 0x80000040 | ((j & 1) << 4);
            MEM_W32(config + 4, flags);
            cpu.r[30] = buttons[j];
            if (!compare(cpu, 0x80067464, nc_menu_record_timeout, 23) ||
                MEM_R32(config + 4) != ((s32)elapsed[i] > 12000 ? flags & ~0x10u : flags))
                return false;
        }
    }
    return true;
}

static bool menu_record_29_destination(CPUState *cpu) {
    return nc_menu_check_record_29(cpu) == cpu->r[31];
}

static bool menu_record_29_gate(void) {
    const s32 counts[] = {-1, 0, 4, 5, 6};
    const u32 buttons[] = {0, 0x1000, 0x4000, 0x5010};
    MEM_W32(gp + 0x244, config);
    for (unsigned mode = 0; mode < 2; ++mode) {
        MEM_W32(config, 0x80000010 | (mode << 30));
        for (unsigned record = 28; record <= 30; ++record) {
            MEM_W32(gp + 0x190, record);
            for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
                CPUState cpu = initial();
                cpu.budget = 25;
                cpu.r[30] = buttons[i % 4];
                MEM_W32(gp + 0x2b8, (u32)counts[i]);
                cpu.r[31] = counts[i] < 5 ? 0x800674e0 : 0x800674f0;
                if (mode)
                    cpu.r[31] = 0x80067698;
                else if (record != 29)
                    cpu.r[31] = 0x8006767c;
                if (!compare(cpu, 0x800674a0, menu_record_29_destination, 24))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_counter_increment(CPUState *cpu) {
    return nc_menu_store_counter(cpu, true);
}

static bool menu_counter_store(CPUState *cpu) {
    return nc_menu_store_counter(cpu, false);
}

static bool menu_counter_updates(void) {
    const u32 counts[] = {0, 4, 29, 0x7fffffff, 0xffffffff};
    for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
        for (unsigned increment = 0; increment < 2; ++increment) {
            CPUState cpu = initial();
            int cutoff = increment ? 4 : 3;
            cpu.budget = cutoff + 1;
            cpu.r[2] = ~counts[i];
            cpu.r[3] = counts[i];
            cpu.r[31] = 0x80068fe4;
            MEM_W32(gp + 0x2b8, 0xcafebabe);
            if (!compare(cpu, increment ? 0x800674e0 : 0x800674e4,
                         increment ? menu_counter_increment : menu_counter_store, cutoff) ||
                MEM_R32(gp + 0x2b8) != (increment ? counts[i] + 1 : cpu.r[2]))
                return false;
        }
    }
    return true;
}

static bool menu_record_29_threshold_destination(CPUState *cpu) {
    return nc_menu_record_29_thresholds(cpu) == cpu->r[31];
}

static bool menu_record_29_thresholds(void) {
    const u32 counts[] = {6, 29, 30, 31, 99, 100, 105, 0x7fffffff};
    const u32 flags[] = {0, 0x00800000, 0x01000000, 0x02000000, 0x04000000, 0x80000010};
    for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
        for (unsigned j = 0; j < sizeof flags / sizeof flags[0]; ++j) {
            CPUState cpu = initial();
            cpu.budget = 12;
            cpu.r[3] = counts[i];
            cpu.r[2] = counts[i] < 30;
            cpu.r[4] = flags[j];
            cpu.r[31] = counts[i] == 30 ? 0x80068fe4 : counts[i] < 100 ? 0x800674e4 : 0x800675a0;
            if (!compare(cpu, 0x8006755c, menu_record_29_threshold_destination, 11))
                return false;
        }
    }
    return true;
}

static bool menu_count_130_destination(CPUState *cpu) {
    return nc_menu_check_count_130(cpu) == cpu->r[31];
}

static bool menu_count_130(void) {
    const u32 counts[] = {5, 105, 129, 130, 131, 0xffffffff};
    for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
        CPUState cpu = initial();
        cpu.budget = 9;
        cpu.r[31] = 0x80068fe4;
        MEM_W32(gp + 0x2b8, counts[i]);
        if (!compare(cpu, 0x800675d0, nc_menu_advance_record_counter, 8) ||
            MEM_R32(gp + 0x2b8) != counts[i] + 1u)
            return false;
        cpu.budget = 7;
        cpu.r[4] = counts[i];
        for (unsigned match = 0; match < 2; ++match) {
            cpu.r[3] = match ? 130 : 131;
            cpu.r[31] = (s32)counts[i] < 130 ? 0x800674e4 : match ? 0x80067600 : 0x8006767c;
            if (!compare(cpu, 0x800675e8, menu_count_130_destination, 6))
                return false;
        }
    }
    return true;
}

static bool menu_input_gate_primary(CPUState *cpu) {
    return nc_menu_record_input_gate(cpu, true) == cpu->r[31];
}

static bool menu_input_gate_direct(CPUState *cpu) {
    return nc_menu_record_input_gate(cpu, false) == cpu->r[31];
}

static bool menu_record_input_gate(void) {
    const u32 secondary[] = {0x80000010, 0x01000000, 0x02000000, 0x03000000};
    const u32 buttons[] = {0, 0x1000, 0x4000, 0x5010};
    MEM_W32(gp + 0x244, config);
    for (unsigned entry = 0; entry < 2; ++entry) {
        int cutoff = entry ? 17 : 28;
        for (unsigned primary = 0; primary < 2; ++primary) {
            MEM_W32(config, 0x80000000 | (primary << 30));
            for (unsigned busy = 0; busy < 2; ++busy) {
                MEM_W32(gp + 0x3fc, busy);
                for (unsigned i = 0; i < sizeof secondary / sizeof secondary[0]; ++i) {
                    CPUState cpu = initial();
                    cpu.budget = cutoff + 1;
                    cpu.r[30] = buttons[i];
                    MEM_W32(config + 4, secondary[i]);
                    cpu.r[31] = busy || i ? 0x80068fe4 : 0x800676c4;
                    if (!entry && !primary)
                        cpu.r[31] = 0x800687d8;
                    if (!compare(cpu, entry ? 0x80067698 : 0x8006767c,
                                 entry ? menu_input_gate_direct : menu_input_gate_primary, cutoff))
                        return false;
                }
            }
        }
    }
    return true;
}

static bool menu_record_24_destination(CPUState *cpu) {
    u32 stop = cpu->r[31];
    return nc_menu_dispatch_record_24(cpu) == stop;
}

static bool menu_record_24_dispatch(void) {
    const u32 buttons[] = {0, 0x1000, 0x4000, 0xabcd5010};
    MEM_W8(gp + 0x1dd, 7);
    for (unsigned record = 23; record <= 25; ++record) {
        MEM_W32(gp + 0x190, record);
        for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
            CPUState cpu = initial();
            cpu.r[30] = buttons[i];
            cpu.r[31] = record == 24 ? 0x80068fe4 : 0x800676e4;
            if (!compare(cpu, 0x800676c4, menu_record_24_destination, 8))
                return false;
        }
    }
    return true;
}

static bool menu_record_29_dispatch_destination(CPUState *cpu) {
    return nc_menu_dispatch_record_29(cpu) == cpu->r[31];
}

static bool menu_record_29_dispatch(void) {
    const u32 counts[] = {4, 5, 6, 0xffffffff};
    const u32 buttons[] = {0, 0x1000, 0x4000, 0x5010};
    for (unsigned record = 28; record <= 30; ++record) {
        for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
            CPUState cpu = initial();
            cpu.budget = 9;
            cpu.r[2] = 29;
            cpu.r[3] = record;
            cpu.r[30] = buttons[i];
            MEM_W32(gp + 0x2b8, counts[i]);
            cpu.r[31] = record != 29 ? 0x80067730 : counts[i] == 5 ? 0x800676fc : 0x800674e0;
            if (!compare(cpu, 0x800676e4, menu_record_29_dispatch_destination, 8))
                return false;
        }
    }
    return true;
}

static bool menu_record_26_left_destination(CPUState *cpu) {
    u32 stop = cpu->r[31];
    return nc_menu_record_26_left(cpu) == stop;
}

static bool menu_record_26_left(void) {
    const u32 buttons[] = {0, 0x80, 0x20, 0x40a0};
    const u16 values[] = {4, 5, 0xffff};
    u16 saved = MEM_R16(0x80088502);
    for (unsigned record = 25; record <= 26; ++record) {
        for (unsigned i = 0; i < sizeof values / sizeof values[0]; ++i) {
            for (unsigned mode = 0; mode < 2; ++mode) {
                for (unsigned j = 0; j < sizeof buttons / sizeof buttons[0]; ++j) {
                    CPUState cpu = initial();
                    cpu.r[2] = 26;
                    cpu.r[3] = record;
                    cpu.r[4] = 0x40 | (mode << 27);
                    cpu.r[22] = 0x80150000;
                    cpu.r[30] = buttons[j];
                    cpu.r[31] = record == 26 && values[i] == 5 ? 0x80067770 : 0x800677bc;
                    MEM_W16(0x80088502, values[i]);
                    MEM_W32(gp + 0x190, record);
                    if (!compare(cpu, 0x80067730, menu_record_26_left_destination, 18)) {
                        MEM_W16(0x80088502, saved);
                        return false;
                    }
                }
            }
        }
    }
    MEM_W16(0x80088502, saved);
    return true;
}

static bool menu_record_26_right(void) {
    const u32 buttons[] = {0, 0x80, 0x20, 0x40a0};
    MEM_W32(gp + 0x244, config);
    for (unsigned record = 25; record <= 26; ++record) {
        MEM_W32(gp + 0x190, record);
        for (unsigned blocked = 0; blocked < 2; ++blocked) {
            MEM_W32(config + 4, 0x40 | (blocked << 27));
            for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
                CPUState cpu = initial();
                cpu.r[4] = blocked ? 0 : 0x08000000;
                cpu.r[22] = 0x80150000;
                cpu.r[30] = buttons[i];
                cpu.r[31] = 0x800677bc;
                if (!compare(cpu, 0x80067770, nc_menu_record_26_right, 25))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_record_37_destination(CPUState *cpu) {
    u32 stop = cpu->r[31];
    return nc_menu_record_37_pad_type(cpu) == stop;
}

static bool menu_record_37_types(void) {
    const u8 ids[] = {0xff, 0x41, 0x53, 0x73, 0x79};
    const u32 buttons[] = {0, 0x20, 0x80, 0xa0};
    for (unsigned record = 36; record <= 37; ++record) {
        MEM_W32(gp + 0x190, record);
        for (unsigned i = 0; i < sizeof ids; ++i) {
            MEM_W8(packet, ids[i] == 0xff ? 0xff : 0);
            MEM_W8(packet + 1, ids[i]);
            for (unsigned j = 0; j < sizeof buttons / sizeof buttons[0]; ++j) {
                CPUState cpu = initial();
                cpu.budget = 18;
                cpu.r[30] = buttons[j];
                cpu.r[31] = record != 37         ? 0x8006833c
                            : (ids[i] >> 4) == 7 ? 0x8006780c
                                                 : 0x800677e0;
                if (!compare(cpu, 0x800677bc, menu_record_37_destination, 17))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_record_37_action(void) {
    const u32 buttons[] = {0, 0x20, 0x80, 0xa0};
    for (unsigned record = 36; record <= 37; ++record) {
        MEM_W32(gp + 0x190, record);
        for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
            CPUState cpu = initial();
            cpu.r[4] = 0x80150000;
            cpu.r[30] = buttons[i];
            cpu.r[31] = 0x80068334;
            if (!compare(cpu, 0x800677e0, nc_menu_record_37_action, 11))
                return false;
        }
    }
    return true;
}

static bool calibration_after_action(CPUState *cpu) {
    u32 stop = cpu->r[31];
    return nc_menu_calibration_triangle(cpu, true) == stop;
}

static bool calibration_direct(CPUState *cpu) {
    u32 stop = cpu->r[31];
    return nc_menu_calibration_triangle(cpu, false) == stop;
}

static bool menu_calibration_triangle(void) {
    const u32 buttons[] = {0, 0x1000, 0x4000, 0x5008};
    MEM_W32(gp + 0x190, 37);
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        for (unsigned mask = 0; mask <= 1; ++mask) {
            for (unsigned after = 0; after <= 1; ++after) {
                CPUState cpu = initial();
                cpu.r[22] = 0x80150000;
                cpu.r[30] = buttons[i];
                cpu.r[2] = mask << 12;
                bool dispatch = after ? (buttons[i] & 0x1000) != 0 : mask != 0;
                cpu.r[31] = dispatch ? 0x80068330 : 0x80068334;
                MEM_W32(gp + 0x18c, 0xdeadbeef);
                if (!compare(cpu, after ? 0x800682fc : 0x80068304,
                             after ? calibration_after_action : calibration_direct,
                             after ? 15 : 13))
                    return false;
            }
        }
    }
    return true;
}

static bool record_gate_after_triangle(CPUState *cpu) {
    return nc_menu_record_pad_gate(cpu, 0x80068330) == cpu->r[31];
}

static bool record_gate_reload(CPUState *cpu) {
    return nc_menu_record_pad_gate(cpu, 0x80068334) == cpu->r[31];
}

static bool record_gate_compare(CPUState *cpu) {
    return nc_menu_record_pad_gate(cpu, 0x8006833c) == cpu->r[31];
}

static bool menu_record_pad_gate(void) {
    const u32 buttons[] = {0, 0x10, 0x1000, 0x1010};
    const struct {
        u32 entry;
        int cycles;
        bool (*run)(CPUState *);
    } paths[] = {{0x80068330, 7, record_gate_after_triangle},
                 {0x80068334, 6, record_gate_reload},
                 {0x8006833c, 2, record_gate_compare}};
    for (unsigned p = 0; p < sizeof paths / sizeof paths[0]; ++p) {
        for (unsigned record = 25; record <= 26; ++record) {
            for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
                CPUState cpu = initial();
                cpu.budget = paths[p].cycles + 1;
                cpu.r[30] = buttons[i];
                cpu.r[2] = 37;
                cpu.r[3] = record == 25 ? 37 : 36;
                bool matches = paths[p].entry == 0x8006833c ? cpu.r[3] == cpu.r[2] : record == 26;
                cpu.r[31] = matches ? 0x80068344 : 0x8006848c;
                MEM_W32(gp + 0x18c, 0xdeadbeef);
                MEM_W32(gp + 0x190, record);
                if (!compare(cpu, paths[p].entry, paths[p].run, paths[p].cycles))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_left_action(CPUState *cpu) {
    return nc_menu_horizontal_action(cpu, true);
}

static bool menu_right_action(CPUState *cpu) {
    return nc_menu_horizontal_action(cpu, false);
}

static bool menu_left_feedback(CPUState *cpu) {
    return nc_menu_horizontal_feedback(cpu, false);
}

static bool menu_right_feedback(CPUState *cpu) {
    return nc_menu_horizontal_feedback(cpu, true);
}

static bool menu_horizontal_feedback(void) {
    const u32 buttons[] = {0, 0x80, 0x20, 0xa0};
    u16 saved_flags = MEM_R16(0x8009194c);
    u32 saved_text = MEM_R32(0x80086e34);
    MEM_W16(0x8009194c, 0);
    bool matched = true;
    for (unsigned right = 0; right < 2; ++right) {
        for (unsigned sound = 0; sound < 2; ++sound) {
            for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
                CPUState cpu = initial();
                cpu.r[4] = sound;
                cpu.r[5] = 0x2fff;
                cpu.r[6] = 2;
                cpu.r[30] = buttons[i];
                cpu.r[31] = 0x80068764;
                MEM_W32(0x80086e34, 0x80160000 + 16 * i);
                matched &= compare(cpu, right ? 0x8006874c : 0x80068698,
                                   right ? menu_right_feedback : menu_left_feedback, 2);
            }
        }
    }
    MEM_W32(0x80086e34, saved_text);
    MEM_W16(0x8009194c, saved_flags);
    return matched;
}

static bool menu_format_horizontal_feedback(void) {
    const u32 formats[] = {0x80018eb8, 0x8008ef8c};
    const u32 buttons[] = {0, 0x80, 0x20, 0xa0};
    for (unsigned i = 0; i < sizeof formats / sizeof formats[0]; ++i) {
        for (unsigned j = 0; j < sizeof buttons / sizeof buttons[0]; ++j) {
            CPUState cpu = initial();
            cpu.r[4] = 0x80160000;
            cpu.r[5] = formats[i];
            cpu.r[30] = buttons[j];
            cpu.r[31] = 0x8006878c;
            MEM_W32(cpu.r[4], 0xdeadbeef);
            MEM_W32(gp + 0x190, 12 + j);
            if (!compare(cpu, 0x80068764, nc_menu_format_horizontal_feedback, 2))
                return false;
        }
    }
    return true;
}

static bool menu_feedback_action(void) {
    const u32 buttons[] = {0, 0x80, 0x20, 0xa0};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        for (unsigned action = 0; action <= 1; ++action) {
            CPUState cpu = initial();
            cpu.r[2] = 0x800883c0;
            cpu.r[4] = cpu.r[22];
            cpu.r[5] = 12 * 12;
            cpu.r[6] = action;
            cpu.r[30] = buttons[i];
            cpu.r[31] = 0x800687cc;
            MEM_W32(gp + 0x190, 12);
            if (!compare(cpu, 0x8006878c, nc_menu_dispatch_feedback_action, 2))
                return false;
        }
    }
    return true;
}

static bool menu_horizontal_actions(void) {
    const u32 buttons[] = {0, 0x20, 0x80, 0xa0};
    for (unsigned record = 25; record <= 26; ++record) {
        MEM_W32(gp + 0x190, record);
        for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
            for (unsigned left = 0; left <= 1; ++left) {
                CPUState cpu = initial();
                cpu.r[4] = 0x80150000;
                cpu.r[30] = buttons[i];
                cpu.r[31] = left ? 0x80068438 : 0x80068488;
                if (left) {
                    cpu.r[6] = 12 * record;
                } else {
                    cpu.r[2] = 0x800883c0;
                    cpu.r[5] = 12 * record;
                    cpu.r[6] = 0x10;
                }
                if (!compare(cpu, left ? 0x80068424 : 0x80068480,
                             left ? menu_left_action : menu_right_action, left ? 5 : 2))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_calibration_action(void) {
    const u32 buttons[] = {0, 8, 0x4000, 0x4008};
    for (unsigned record = 36; record <= 37; ++record) {
        MEM_W32(gp + 0x190, record);
        for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
            for (unsigned action = 0; action <= 0x20; action += 0x20) {
                CPUState cpu = initial();
                cpu.r[22] = 0x80150000;
                cpu.r[6] = action;
                cpu.r[30] = buttons[i];
                cpu.r[31] = 0x800682fc;
                if (!compare(cpu, 0x800682d8, nc_menu_calibration_action, 11))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_store_stick_calibration(void) {
    const u8 samples[][2] = {{0, 255}, {255, 0}, {128, 128}, {127, 129}};
    const u8 limits[][4] = {{0, 1, 254, 255}, {64, 63, 192, 193}, {255, 255, 0, 0}};
    for (unsigned i = 0; i < sizeof samples / sizeof samples[0]; ++i) {
        for (unsigned j = 0; j < sizeof limits / sizeof limits[0]; ++j) {
            for (unsigned overlap = 0; overlap < 2; ++overlap) {
                CPUState cpu = initial();
                cpu.budget = 113;
                cpu.r[31] = 0x800682d8;
                MEM_W8(packet + 6, samples[i][0]);
                MEM_W8(packet + 7, samples[i][1]);
                MEM_W8(gp + 0x2f0, limits[j][0]);
                MEM_W8(gp + 0x2f4, limits[j][1]);
                MEM_W8(gp + 0x2fc, limits[j][2]);
                MEM_W8(gp + 0x300, limits[j][3]);
                /* Optionally let the first midpoint overwrite the saved Y sample. */
                MEM_W32(gp + 0x244, overlap ? cpu.r[29] + 0x13 - 0x1a : config);
                if (!compare(cpu, 0x800681ec, nc_menu_store_stick_calibration, 112))
                    return false;
            }
        }
    }
    MEM_W32(gp + 0x244, config);
    return true;
}

static bool menu_expand_stick_bounds(void) {
    const u8 minima[] = {0, 0x40, 0x41};
    const u8 maxima[] = {0xbf, 0xc0, 0xff};
    for (unsigned x = 0; x < 9; ++x) {
        for (unsigned y = 0; y < 9; ++y) {
            CPUState cpu = initial();
            cpu.budget = 33;
            cpu.r[31] = 0x800681ec;
            MEM_W8(gp + 0x2f0, minima[x % 3]);
            MEM_W8(gp + 0x2f4, minima[y % 3]);
            MEM_W8(gp + 0x2fc, maxima[x / 3]);
            MEM_W8(gp + 0x300, maxima[y / 3]);
            if (!compare(cpu, 0x8006818c, nc_menu_expand_stick_bounds, 32))
                return false;
        }
    }
    return true;
}

static bool menu_stick_bounds(void) {
    const u8 axes[][2] = {{0, 255}, {255, 0}, {64, 192}, {192, 64}, {128, 128}};
    const u32 buttons[] = {0, 8, 0x4000, 0x4008};
    for (unsigned inverted = 0; inverted <= 1; ++inverted) {
        for (unsigned i = 0; i < sizeof axes / sizeof axes[0]; ++i) {
            for (unsigned j = 0; j < sizeof buttons / sizeof buttons[0]; ++j) {
                CPUState cpu = initial();
                cpu.budget = 39;
                cpu.r[30] = buttons[j];
                cpu.r[31] = 0x80068154;
                MEM_W8(cpu.r[29] + 0x10, axes[i][0]);
                MEM_W8(cpu.r[29] + 0x11, axes[i][1]);
                MEM_W8(gp + 0x2f0, inverted ? 255 : 64);
                MEM_W8(gp + 0x2f4, inverted ? 255 : 64);
                MEM_W8(gp + 0x2fc, inverted ? 0 : 192);
                MEM_W8(gp + 0x300, inverted ? 0 : 192);
                if (!compare(cpu, 0x800680ec, nc_menu_sample_stick_bounds, 38))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_record_37_stick_destination(CPUState *cpu) {
    u32 stop = cpu->r[31];
    return nc_menu_record_37_read_stick(cpu) == stop;
}

static bool menu_record_37_stick(void) {
    const u32 counts[] = {0, 0x1f8, 0x1f9, 0xffffffff};
    const u8 axes[][2] = {{0x80, 0x80}, {0, 0xff}, {0xff, 0}, {0x24, 0x91}};
    for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
        MEM_W32(0x8008f040, counts[i]);
        for (unsigned j = 0; j < sizeof axes / sizeof axes[0]; ++j) {
            CPUState cpu = initial();
            cpu.budget = 25;
            cpu.r[31] = counts[i] < 0x1f9 ? 0x80067830 : 0x800680ec;
            MEM_W8(packet + 6, axes[j][0]);
            MEM_W8(packet + 7, axes[j][1]);
            MEM_W32(cpu.r[29] + 0x10, 0x55555555);
            if (!compare(cpu, 0x8006780c, menu_record_37_stick_destination, 24))
                return false;
        }
    }
    return true;
}

static bool menu_input_return(void) {
    const u32 results[] = {0, 1, 2, 4};
    for (unsigned i = 0; i < sizeof results / sizeof results[0]; ++i) {
        CPUState cpu = initial();
        cpu.r[2] = results[i];
        cpu.r[29] -= i * 0x48;
        for (unsigned offset = 0x20; offset <= 0x44; offset += 4)
            MEM_W32(cpu.r[29] + offset, 0x87654321u + i + offset);
        CPUState native = cpu;
        if (!nc_leave_menu_input(&native) || native.r[31] != MEM_R32(cpu.r[29] + 0x44))
            return false;

        MEM_W32(cpu.r[29] + 0x44, 0); /* stop the interpreter on return */
        memcpy(before, nc_ram, RAM_SIZE);
        cpu.budget = 33;
        native = cpu;
        if (nc_leave_menu_input(&native) || memcmp(&cpu, &native, sizeof cpu) ||
            memcmp(before, nc_ram, RAM_SIZE))
            return false;
        cpu.budget++;
        native = cpu;
        if (!nc_leave_menu_input(&native) || native.budget != 1 || native.r[2] != results[i] ||
            memcmp(before, nc_ram, RAM_SIZE))
            return false;
        interp_resume_exe(&cpu, 0x80068fe4);
        if (memcmp(&cpu, &native, sizeof cpu) || memcmp(before, nc_ram, RAM_SIZE))
            return false;
    }
    return true;
}

static bool menu_record_triangle(void) {
    const u32 buttons[] = {0, 0x1000, 0x8000, 0xb0009090};
    const u32 actions[] = {0, 0x405};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        for (unsigned held = 0; held < 2; ++held) {
            for (unsigned j = 0; j < sizeof actions / sizeof actions[0]; ++j) {
                CPUState cpu = initial();
                cpu.budget = 29;
                cpu.r[2] = buttons[i] & 0x1000;
                cpu.r[30] = buttons[i];
                bool fresh = cpu.r[2] && !held;
                cpu.r[31] = fresh || actions[j] ? 0x8006893c : 0x80068944;
                MEM_W32(gp + 0x18c, held ? 0x3010 : 0x2000);
                MEM_W32(gp + 0x190, j ? 0xffffffff : 7);
                MEM_W32(cpu.r[29] + 0x18, actions[j]);
                if (!compare(cpu, 0x800688ec, menu_triangle_destination, 28))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_record_button_pairs(void) {
    const u32 bits[] = {0x10, 0x40, 0x80, 0x20, 0x8000, 0x2000};
    for (unsigned mask = 0; mask < 64; ++mask) {
        CPUState cpu = initial();
        cpu.budget = 34;
        cpu.r[31] = 0x800688ec;
        cpu.r[30] = mask & 1 ? 0xbeef1000 : 0xabcd0000;
        for (unsigned i = 0; i < 6; ++i) {
            if (mask & (1u << i))
                cpu.r[30] |= bits[i];
        }
        cpu.r[2] = cpu.r[30] & 0x10; /* Up mask prepared by the previous block */
        MEM_W32(cpu.r[29] + 0x18, 0x12340301);
        if (!compare(cpu, 0x8006885c, nc_menu_record_button_pairs, 33))
            return false;
    }
    return true;
}

static bool menu_record_shoulders(void) {
    const u32 words[] = {0, 0x400, 0x800, 0xc00, 0xf0000c10};
    const u32 index = 7, record = 0x800883c0 + index * 12, item = 0x80170000;
    u32 saved = MEM_R32(record);
    MEM_W32(record, item);
    MEM_W32(gp + 0x190, index);
    MEM_W32(gp + 0x244, config);
    for (unsigned mode = 0; mode < 3; ++mode) {
        MEM_W32(config, mode ? 0x41 : 1);
        MEM_W32(item + 4, mode == 2 ? 0x4001 : 1);
        for (unsigned i = 0; i < sizeof words / sizeof words[0]; ++i) {
            CPUState cpu = initial();
            cpu.budget = 43;
            cpu.r[30] = words[i];
            cpu.r[31] = mode == 0 ? 0x80068d60 : mode == 1 ? 0x800689a8 : 0x8006885c;
            MEM_W32(cpu.r[29] + 0x18, 0xabcd0001);
            if (!compare(cpu, 0x800687d8, menu_shoulder_destination, 42))
                return false;
        }
    }
    MEM_W32(record, saved);
    return true;
}

static bool menu_navigation_history(void) {
    const u32 record = 0x80160000, item = 0x80170000;
    const u32 buttons[] = {0, 0x80, 0x20, 0xbeef00a0};
    CPUState cpu = initial();
    cpu.r[31] = 0x800687cc;
    cpu.r[4] = record;
    MEM_W32(record, item);
    MEM_W16(record + 4, 1);
    MEM_W16(record + 10, 0);
    MEM_W32(item + 4, 0);
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        cpu.r[30] = buttons[i];
        cpu.r[5] = buttons[i] & 0x80 ? 0x80 : 0x40;
        MEM_W32(gp + 0x18c, 0x12345678);
        MEM_W32(gp + 0x194, 5);
        if (!buttons[i]) {
            if (!compare(cpu, 0x800687c8, nc_menu_clear_repeat, 1))
                return false;
        } else if (!compare(cpu, 0x800687b4, nc_menu_apply_direction, 2)) {
            return false;
        }
    }
    return true;
}

static bool menu_left_selection(CPUState *cpu) {
    return nc_menu_direction_selection(cpu, false) == cpu->r[31];
}

static bool menu_right_selection(CPUState *cpu) {
    return nc_menu_direction_selection(cpu, true) == cpu->r[31];
}

static bool menu_direction_selections(void) {
    CPUState cpu = initial();
    const u32 indices[] = {0, 11, 12, 13, 0x40000001, 0xffffffff};
    const u16 values[] = {0, 1, 2, 0x8000};
    for (unsigned right = 0; right < 2; ++right) {
        u32 entry = right ? 0x8006870c : 0x8006865c;
        int cutoff = right ? 22 : 21;
        cpu.budget = cutoff;
        if (nc_menu_direction_selection(&cpu, right) != entry)
            return false;
        cpu.budget = cutoff + 1;
        cpu.r[30] = right ? 0x00a00020 : 0x00a000a0;
        for (unsigned i = 0; i < sizeof indices / sizeof indices[0]; ++i) {
            MEM_W32(gp + 0x190, indices[i]);
            for (unsigned j = 0; j < sizeof values / sizeof values[0]; ++j) {
                MEM_W32(0x800d7c20, ((u32)values[j] << 16) | 0x1234);
                MEM_W16(0x800d7c6e, j & 1 ? 0x8001 : 0x4321);
                MEM_W32(gp + 0x18c, 0x87654321);
                if (indices[i] != 12)
                    cpu.r[31] = 0x800687b4;
                else if (values[j] == right)
                    cpu.r[31] = 0x800687cc;
                else
                    cpu.r[31] = right ? 0x8006874c : 0x80068698;
                if (!compare(cpu, entry, right ? menu_right_selection : menu_left_selection,
                             cutoff))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_horizontal_destination(CPUState *cpu) {
    return nc_menu_horizontal_repeat(cpu) == cpu->r[31];
}

static bool menu_horizontal_inputs(void) {
    CPUState cpu = initial();
    cpu.budget = 20;
    if (nc_menu_horizontal_repeat(&cpu) != 0x80068624)
        return false;
    cpu.budget = 21;
    const u32 directions[] = {0, 0x80, 0x20, 0xa0};
    const u32 counts[] = {0, 4, 5, 0x7fffffff, 0xffffffff};
    for (unsigned now = 0; now < 4; ++now) {
        cpu.r[30] = 0x00a00000 | directions[now];
        cpu.r[2] = directions[now] & 0x80;
        for (unsigned prev = 0; prev < 4; ++prev) {
            MEM_W32(gp + 0x18c, 0x00a00000 | directions[prev]);
            for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
                MEM_W32(gp + 0x194, counts[i]);
                u32 direction = cpu.r[2] ? 0x80 : directions[now];
                if (!direction)
                    cpu.r[31] = 0x800687c8;
                else if ((directions[prev] & direction) && (s32)(counts[i] + 1u) < 6)
                    cpu.r[31] = 0x800687cc;
                else
                    cpu.r[31] = direction == 0x80 ? 0x8006865c : 0x8006870c;
                if (!compare(cpu, 0x80068624, menu_horizontal_destination, 20))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_vertical_destination(CPUState *cpu) {
    return nc_menu_vertical_repeat(cpu) == cpu->r[31];
}

static bool menu_vertical_inputs(void) {
    CPUState cpu = initial();
    cpu.budget = 23;
    if (nc_menu_vertical_repeat(&cpu) != 0x80068578)
        return false;
    cpu.budget = 24;
    MEM_W32(gp + 0x190, 0x12345678);
    const u32 buttons[] = {0, 0x10, 0x40, 0x50, 0x00500080};
    const u32 counts[] = {0, 4, 5, 0x7fffffff, 0xffffffff};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        cpu.r[30] = buttons[i];
        cpu.r[2] = buttons[i] & 0x10;
        for (unsigned j = 0; j < sizeof counts / sizeof counts[0]; ++j) {
            for (unsigned held = 0; held < 2; ++held) {
                MEM_W32(gp + 0x194, counts[j]);
                MEM_W32(gp + 0x18c, 0x00500040 | (held << 4));
                if (cpu.r[2]) {
                    bool suppress = held && (s32)(counts[j] + 1u) < 6;
                    cpu.r[31] = suppress ? 0x800687cc : 0x800685fc;
                } else {
                    cpu.r[31] = buttons[i] & 0x40 ? 0x800685d8 : 0x80068624;
                }
                if (!compare(cpu, 0x80068578, menu_vertical_destination, 23))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_face_destination(CPUState *cpu) {
    return nc_menu_face_press(cpu) == cpu->r[31];
}

static bool menu_face_inputs(void) {
    CPUState cpu = initial();
    cpu.budget = 25;
    if (nc_menu_face_press(&cpu) != 0x8006851c)
        return false;
    cpu.budget = 26;
    MEM_W32(gp + 0x190, 0x12345678);
    const u32 faces[] = {0, 0x4000, 0x1000, 0x5000};
    for (unsigned now = 0; now < 4; ++now) {
        for (unsigned prev = 0; prev < 4; ++prev) {
            MEM_W32(gp + 0x18c, faces[prev] | 0x50000008);
            for (unsigned up = 0; up < 2; ++up) {
                cpu.r[30] = faces[now] | 0x50000000 | (up << 4);
                cpu.r[31] = faces[now] & ~faces[prev] ? 0x800685fc : 0x80068578;
                if (!compare(cpu, 0x8006851c, menu_face_destination, 25))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_start_down_destination(CPUState *cpu) {
    return nc_menu_start_down(cpu) == cpu->r[31];
}

static bool menu_down_repeat_destination(CPUState *cpu) {
    return nc_menu_down_repeat(cpu) == cpu->r[31];
}

static bool menu_start_down_inputs(void) {
    CPUState cpu = initial();
    cpu.budget = 19;
    if (nc_menu_start_down(&cpu) != 0x800684d0)
        return false;
    cpu.budget = 13;
    if (nc_menu_down_repeat(&cpu) != 0x800685d8)
        return false;
    MEM_W32(gp + 0x190, 0x10001);
    const u32 words[] = {0, 8, 0x40, 0x48, 0x00480000};
    const u32 counts[] = {0, 9, 10, 0x7fffffff, 0xffffffff};
    for (unsigned now = 0; now < sizeof words / sizeof words[0]; ++now) {
        for (unsigned prev = 0; prev < 4; ++prev) {
            u32 previous = (prev & 1 ? 8u : 0u) | (prev & 2 ? 0x40u : 0u);
            MEM_W32(gp + 0x18c, previous);
            for (unsigned i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
                cpu.r[30] = words[now];
                cpu.r[2] = words[now] & 8;
                bool fresh_start = cpu.r[2] && !(previous & 8);
                cpu.r[31] = fresh_start ? 0x800685fc : words[now] & 0x40 ? 0x800685d8 : 0x8006851c;
                MEM_W32(gp + 0x194, counts[i]);
                cpu.budget = 20;
                if (!compare(cpu, 0x800684d0, menu_start_down_destination, 19))
                    return false;
                if (cpu.r[31] == 0x800685d8) {
                    cpu.r[2] = (s32)(counts[i] + 1u) < 11;
                    cpu.r[31] = cpu.r[2] && (previous & 0x40) ? 0x800687cc : 0x800685fc;
                    cpu.budget = 14;
                    if (!compare(cpu, 0x800685d8, menu_down_repeat_destination, 13))
                        return false;
                }
            }
        }
    }
    return true;
}

static bool menu_up_destination(CPUState *cpu) {
    return nc_menu_up_repeat(cpu) == cpu->r[31];
}

static bool menu_up_from_buttons_destination(CPUState *cpu) {
    return nc_menu_up_from_buttons(cpu) == cpu->r[31];
}

static bool menu_up_inputs(void) {
    CPUState cpu = initial();
    cpu.budget = 23;
    if (nc_menu_up_repeat(&cpu) != 0x8006848c)
        return false;
    cpu.budget = 24;
    MEM_W32(gp + 0x190, 0x12345678);
    const u32 buttons[] = {0, 8, 0x10, 0x58, 0x00100008};
    const u32 counts[] = {0, 9, 10, 11, 0x7fffffff, 0xffffffff};
    for (unsigned i = 0; i < sizeof buttons / sizeof buttons[0]; ++i) {
        cpu.r[30] = buttons[i];
        cpu.r[2] = buttons[i] & 0x10;
        for (unsigned j = 0; j < sizeof counts / sizeof counts[0]; ++j) {
            for (unsigned held = 0; held < 2; ++held) {
                MEM_W32(gp + 0x18c, 0x00100008 | (held << 4));
                MEM_W32(gp + 0x194, counts[j]);
                bool suppress = held && (s32)(counts[j] + 1u) < 11;
                cpu.r[31] = !cpu.r[2] ? 0x800684d0 : suppress ? 0x800687cc : 0x800685fc;
                if (!compare(cpu, 0x8006848c, menu_up_destination, 23))
                    return false;
                MEM_W32(gp + 0x194, counts[j]);
                CPUState from_buttons = cpu;
                from_buttons.r[2] ^= 0x10;
                from_buttons.budget = 25;
                if (!compare(from_buttons, 0x80068488, menu_up_from_buttons_destination, 24))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_right_destination(CPUState *cpu) {
    return nc_menu_right_input(cpu) == cpu->r[31];
}

static bool menu_right_inputs(void) {
    CPUState cpu = initial();
    cpu.budget = 24;
    if (nc_menu_right_input(&cpu) != 0x80068438)
        return false;
    cpu.budget = 25;
    MEM_W32(gp + 0x244, config);
    const u32 buttons[] = {0, 0x20, 0x80, 0xb0, 0x00200010};
    const u32 indices[] = {0, 0x1a, 0xffffffff};
    for (unsigned i = 0; i < sizeof indices / sizeof indices[0]; ++i) {
        MEM_W32(gp + 0x190, indices[i]);
        for (unsigned j = 0; j < sizeof buttons / sizeof buttons[0]; ++j) {
            cpu.r[30] = buttons[j];
            for (unsigned set = 0; set <= 1; ++set) {
                MEM_W32(config + 4, 0x81000004 | (set << 27));
                cpu.r[31] = !(buttons[j] & 0x20) ? 0x80068488 : set ? 0x8006848c : 0x80068480;
                if (!compare(cpu, 0x80068438, menu_right_destination, 24))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_left_destination(CPUState *cpu) {
    return nc_menu_left_input(cpu) == cpu->r[31];
}

static bool menu_left_inputs(void) {
    CPUState cpu = initial();
    cpu.budget = 29;
    if (nc_menu_left_input(&cpu) != 0x800683d0)
        return false;
    cpu.budget = 30;
    MEM_W32(gp + 0x244, config);
    const u16 fields[] = {6, 0, 0x8006};
    const u32 buttons[] = {0, 0x80, 0x20, 0xb0, 0x00800010};
    for (unsigned i = 0; i < sizeof fields / sizeof fields[0]; ++i) {
        u32 index = 0x1a + i;
        MEM_W32(gp + 0x190, index);
        MEM_W16(0x800883ca + 12 * index, fields[i]);
        for (unsigned j = 0; j < sizeof buttons / sizeof buttons[0]; ++j) {
            cpu.r[30] = buttons[j];
            for (unsigned set = 0; set <= 1; ++set) {
                MEM_W32(config + 4, 0x81000004 | (set << 27));
                cpu.r[31] = fields[i] != 6               ? 0x8006848c
                            : set && (buttons[j] & 0x80) ? 0x80068424
                                                         : 0x80068438;
                if (!compare(cpu, 0x800683d0, menu_left_destination, 29))
                    return false;
            }
        }
    }
    return true;
}

static bool menu_pad_type_flags(void) {
    CPUState cpu = initial();
    cpu.r[31] = 0x800683d0;
    cpu.budget = 29;
    const u8 types[] = {0x41, 0x53, 0x70, 0x73, 0x7f, 0xff};
    for (unsigned i = 0; i < sizeof types; ++i) {
        MEM_W8(packet + 1, types[i]);
        for (unsigned bits = 0; bits < 16; ++bits) {
            u32 flags = 0xa5a00018 | ((bits & 3) << 1) | ((bits & 12) << 13);
            MEM_W32(0x80087a40, flags);
            if (!compare(cpu, 0x80068344, nc_menu_pad_type_flags, 28))
                return false;
        }
    }
    return true;
}

static bool menu_confirm_destination(CPUState *cpu) {
    return nc_menu_confirm_edge(cpu) == cpu->r[31];
}

static bool menu_confirm_edges(void) {
    const u32 buttons[] = {0, 8, 0x4000, 0x4008};
    CPUState cpu = initial();
    cpu.budget = 18;
    if (nc_menu_confirm_edge(&cpu) != 0x80068154)
        return false;
    cpu.budget = 19;
    for (unsigned now = 0; now < 4; ++now) {
        for (unsigned prev = 0; prev < 4; ++prev) {
            for (unsigned triangle = 0; triangle < 2; ++triangle) {
                cpu.r[30] = 0x40080000 | buttons[now] | (triangle << 12);
                cpu.r[2] = buttons[now] & 8;
                MEM_W32(gp + 0x18c, 0xabcd1000 | buttons[prev]);
                cpu.r[31] = buttons[now] & ~buttons[prev] ? 0x8006818c : 0x80068304;
                if (!compare(cpu, 0x80068154, menu_confirm_destination, 18))
                    return false;
            }
        }
    }
    return true;
}

static bool pad_inactivity(void) {
    const u32 buttons[] = {0, 1, 0x00400000, 0x80804010};
    CPUState cpu = initial();
    cpu.r[31] = 0x8006d5a8;
    cpu.budget = 30;
    MEM_W32(gp + 0x244, config);
    for (unsigned i = 0; i < 4; ++i) {
        cpu.r[2] = buttons[i];
        for (unsigned count = 0; count <= 2; ++count) {
            cpu.r[19] = count;
            for (unsigned state = 10; state <= 11; ++state) {
                MEM_W32(0x8008ef30, state);
                for (unsigned set = 0; set < 2; ++set) {
                    MEM_W32(config + 4, 0x81345678 | (set << 25));
                    MEM_W32(0x800d7c30, 0xabcd4321);
                    if (!compare(cpu, 0x8006d548, nc_pad_inactivity, 29))
                        return false;
                }
            }
        }
    }
    return true;
}

static bool l2_held(CPUState *c) {
    return nc_player_l2_direction(c, true);
}

static bool l2_released(CPUState *c) {
    return nc_player_l2_direction(c, false);
}

static bool l2_direction_edges(void) {
    const u32 directions[] = {0, 0x20, 0x80, 0xa0};
    CPUState cpu = initial();
    cpu.r[31] = 0x800448e0;
    for (unsigned now = 0; now < 4; ++now) {
        for (unsigned prev = 0; prev < 4; ++prev) {
            for (unsigned bits = 0; bits < 8; bits += 2) {
                cpu.r[2] = 0x50;
                cpu.r[3] = 0xf0000000 | directions[prev];
                cpu.r[17] = 0x01004100 | directions[now];
                MEM_W16(0x800cc002, 0xbeef);
                MEM_W16(0x800cbff8, 0x8100 | bits);
                MEM_W16(0x800cbffa, bits & 4 ? 0xffff : 7);
                if (!compare(cpu, 0x800447b8, l2_held, 37) || MEM_R16(0x800cc002) != 0x50)
                    return false;
            }
        }
    }
    return compare(cpu, 0x800448d4, l2_released, 3) && MEM_R16(0x800cc002) == 0x3c;
}

static bool ports(void) {
    const u8 types[] = {0xff, 0x41, 0x73, 0x53};
    for (unsigned a = 0; a < 4; ++a)
        for (unsigned b = 0; b < 4; ++b) {
            MEM_W8(packet, a ? 0 : 0xff);
            MEM_W8(packet + 1, types[a]);
            MEM_W8(packet + 34, b ? 0x80 : 0xff);
            MEM_W8(packet + 35, types[b]);
            MEM_W32(gp + 0x238, 0xabcdffff);
            if (!compare_budgets(initial(), 0x8006ff34, nc_select_pad, 72))
                return false;
            const unsigned mask = (a == 1 || a == 2) + 2 * (b == 1 || b == 2);
            if (MEM_R16(gp + 0x238) != mask || MEM_R16(gp + 0x23a) != (mask & 1    ? 0
                                                                       : mask == 2 ? 1
                                                                                   : 0xabcd))
                return false;
        }
    return true;
}

static bool decode(u32 type, u32 pressed, bool both, u32 flags, u8 x, u8 y, u8 right) {
    CPUState cpu = initial();
    cpu.r[2] = cpu.r[3] = 0;
    cpu.r[31] = 0x800705d8;
    MEM_W32(gp + 0x238, both ? 3 : 1);
    MEM_W32(gp + 0x244, config);
    MEM_W32(config, flags);
    MEM_W32(config + 0x1a, 0xc0c04040);
    MEM_W32(config + 0x1e, 0xe0e02020);
    MEM_W32(packet, ((u32)(u16)~pressed << 16) | type << 8);
    MEM_W8(packet + 4, right);
    MEM_W8(packet + 6, x);
    MEM_W8(packet + 7, y);
    MEM_W32(packet + 34, 0x76544100);
    MEM_W8(gp + 0x410, 0x99);
    MEM_W8(gp + 0x414, 0x77);
    return compare(cpu, 0x800700fc, nc_decode_pad, 550);
}

/* Exercise the normal function entry with enough budget for both native
 * paths, then with enough to return but too little for the decoder shortcut. */
static bool caller(u32 budget, u8 first, u8 second, u32 argument, u32 flags, u32 state) {
    CPUState cpu = initial();
    cpu.r[4] = argument;
    cpu.r[5] = 1;
    cpu.budget = budget;
    MEM_W32(gp + 0x244, config);
    MEM_W32(config, flags);
    MEM_W32(config + 4, state);
    MEM_W32(gp + 0x2d0, 0);
    MEM_W32(0x8008ef30, 0x11223344);
    MEM_W32(packet, 0xf6ee4100u | first);
    MEM_W32(packet + 34, 0x12344100u | second);
    memcpy(before, nc_ram, RAM_SIZE);
    CPUState guest = cpu;
    nc_set_module(NC_MOD_NONE);
    interp_call(&guest, 0x80070050);
    memcpy(after, nc_ram, RAM_SIZE);
    memcpy(nc_ram, before, RAM_SIZE);
#ifdef NC_TEST_GENERATED_PAD
    nc_set_module(NC_MOD_PSX2);
    NcFunc read_pad = nc_lookup(0x80070050);
    if (!read_pad)
        return false;
    read_pad(&cpu);
    nc_set_module(NC_MOD_NONE);
#else
    CPUState input = cpu;
    u32 resume = nc_read_pad(&cpu);
    if (resume) {
        if (resume != 0x80070050 || memcmp(&cpu, &input, sizeof cpu) ||
            memcmp(before, nc_ram, RAM_SIZE))
            return false;
        interp_call(&cpu, resume);
    }
#endif
    bool notify = first == 0xff && argument && !(flags & 0xc0009840) && !(state & 0x03000040);
    if (MEM_R32(0x8008ef30) != (notify ? 0x10u : 0x11223344u) ||
        MEM_R32(config + 4) != (notify ? state | 0x40 : state))
        return false;
    u32 expected = first == 0xff ? 0 : 0x0911u | (second == 0xff ? 0 : 0xedcb0000u);
    return cpu.r[2] == expected && !memcmp(&cpu, &guest, sizeof cpu) &&
           !memcmp(nc_ram, after, RAM_SIZE);
}

#ifdef NC_TEST_GENERATED_PAD
/* Replay the same RAM fixture through the generated entry on either side of
 * its budget guard. compare() saved the original and expected RAM images. */
static bool compare_generated(CPUState input, u32 entry, int cutoff) {
    const int budgets[] = {cutoff, cutoff + 1};
    for (unsigned i = 0; i < 2; ++i) {
        CPUState cpu = input;
        cpu.budget = budgets[i];
        CPUState guest = cpu;
        memcpy(nc_ram, before, RAM_SIZE);
        /* A low-budget run advances the global poll clock. Restore its
         * starting value along with RAM before executing the same input. */
        StateIO snapshot = {0};
        cpu_serialize(&snapshot);
        if (snapshot.error) {
            free(snapshot.buf);
            return false;
        }
        interp_call(&guest, entry);
        snapshot.loading = true;
        cpu_serialize(&snapshot);
        free(snapshot.buf);
        if (snapshot.error)
            return false;
        nc_set_module(NC_MOD_PSX2);
        NcFunc routine = nc_lookup(entry);
        if (!routine)
            return false;
        routine(&cpu);
        nc_set_module(NC_MOD_NONE);
        if (memcmp(&cpu, &guest, sizeof cpu) || memcmp(nc_ram, after, RAM_SIZE)) {
            fprintf(stderr, "entry %08x budget %d -> native %d/disc %d ram %d\n", entry, budgets[i],
                    cpu.budget, guest.budget, memcmp(nc_ram, after, RAM_SIZE));
            return false;
        }
    }
    return true;
}
#endif

static bool menu_scan_return(void) {
    CPUState cpu = initial();
    for (unsigned i = 0; i < 8; ++i)
        MEM_W32(cpu.r[29] + 0x10 + 4 * i, 0x81234560 + i);
    MEM_W32(cpu.r[29] + 0x30, 0); /* stop the interpreter after the return */
    memcpy(before, nc_ram, RAM_SIZE);
    cpu.budget = 30;
    CPUState native = cpu;
    if (nc_leave_menu_button_scan(&native) || memcmp(&native, &cpu, sizeof cpu) ||
        memcmp(before, nc_ram, RAM_SIZE))
        return false;
    cpu.budget = 31;
    native = cpu;
    if (!nc_leave_menu_button_scan(&native))
        return false;
    interp_resume_exe(&cpu, 0x80067308);
    if (memcmp(&native, &cpu, sizeof cpu) || memcmp(before, nc_ram, RAM_SIZE))
        return false;

#ifdef NC_TEST_GENERATED_PAD
    /* Idle takes 13 cycles to reach the return, a held shoulder word takes 20. */
    const u32 held[] = {0, 0x100, 0x301};
    for (unsigned i = 0; i < sizeof held / sizeof held[0]; ++i) {
        CPUState input = initial();
        input.r[4] = held[i];
        MEM_W32(gp + 0x18c, held[i]);
        memset(nc_ram + ((input.r[29] - 0x38) & (RAM_SIZE - 1)), 0xa5, 0x38);
        memcpy(before, nc_ram, RAM_SIZE);
        CPUState guest = input;
        interp_call(&guest, 0x80067130);
        memcpy(after, nc_ram, RAM_SIZE);
        if (!compare_generated(input, 0x80067130, held[i] ? 50 : 43))
            return false;
    }
#endif
    return true;
}

static bool full_pad_dispatch(void) {
    const u32 words[] = {0, 1, 8, 9, 0x00080001};
    MEM_W32(gp + 0x244, config);
    MEM_W32(gp + 0x2d0, 0);
    MEM_W32(config, 0);
    MEM_W32(config + 4, 0);
    MEM_W16(0x800cc00c, 0);
    for (unsigned i = 0; i < sizeof words / sizeof words[0]; ++i) {
        MEM_W32(gp + 0x144, 0x12340000);
        MEM_W32(packet, (~words[i] << 16) | 0x4100);
        MEM_W32(packet + 34, (~words[i] & 0xffff0000) | 0x4100);
        CPUState guest = initial();
        memcpy(before, nc_ram, RAM_SIZE);
        interp_call(&guest, 0x80042d9c);
        if (guest.r[2] != 0xffffffff ||
            MEM_R32(gp + 0x144) != ((words[i] & 1) ? 0x12340000 : words[i]))
            return false;
        memcpy(after, nc_ram, RAM_SIZE);
#ifdef NC_TEST_GENERATED_PAD
        if (!compare_generated(initial(), 0x80042d9c, 24) ||
            !compare_generated(initial(), 0x80042d9c, 4095))
            return false;
#endif
    }
    return true;
}

static bool pad_bios_services(void) {
    const struct {
        u32 entry;
        NcPadBiosService service;
    } cases[] = {{0x80073f44, NC_BIOS_INIT_PAD},
                 {0x80073f54, NC_BIOS_START_PAD},
                 {0x80073e3c, NC_BIOS_CHANGE_CLEAR_PAD},
                 {0x80073d7c, NC_BIOS_STOP_PAD}};
    bios_init();
    CPUState input = initial();
    input.r[4] = packet;
    input.r[5] = 34;
    input.r[6] = packet + 34;
    input.r[7] = 34;
    memcpy(before, nc_ram, RAM_SIZE);
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        CPUState low = input;
        low.budget = 3;
        CPUState native = low;
        if (nc_pad_bios_call(&native, cases[i].service) || memcmp(&native, &low, sizeof low))
            return false;
        CPUState guest = input;
        interp_call(&guest, cases[i].entry);
        memcpy(after, nc_ram, RAM_SIZE);
        native = input;
        memcpy(nc_ram, before, RAM_SIZE);
        if (!nc_pad_bios_call(&native, cases[i].service) || native.budget != input.budget - 3 ||
            memcmp(&native, &guest, sizeof guest) || memcmp(nc_ram, after, RAM_SIZE))
            return false;
#ifdef NC_TEST_GENERATED_PAD
        if (!compare_generated(input, cases[i].entry, 3))
            return false;
#endif
    }
    return true;
}

static bool sdk_pad_patch(void) {
    CPUState cpu = initial();
    bios_init();
    cpu.r[9] = 0x57;
    nc_call(&cpu, 0xb0);
    u32 table_entry = cpu.r[2] + 0x16c;
    const u32 targets[] = {MEM_R32(table_entry), 0x80150000};
    for (unsigned i = 0; i < 2; ++i) {
        cpu = initial();
        cpu.cop0[12] = i ? 0x405 : 4;
        MEM_W32(table_entry, targets[i]);
        u32 start = targets[i] + 0x594;
        MEM_W32(start - 4, 0xaabbccdd);
        for (unsigned word = 0; word < 12; ++word)
            MEM_W32(start + 4 * word, 0x12345670 + word);
        if (!compare_budgets(cpu, 0x80073f74, nc_sdk_patch_pad, 90) ||
            MEM_R32(0x8008efe8) != cpu.r[31] || MEM_R32(start - 4) != 0xaabbccdd ||
            MEM_R32(start + 44) != 0x1234567b)
            return false;
        for (unsigned word = 0; word < 11; ++word)
            if (MEM_R32(start + 4 * word))
                return false;
#ifdef NC_TEST_GENERATED_PAD
        if (!compare_generated(cpu, 0x80073f74, 71))
            return false;
#endif
    }
    return true;
}

static bool sdk_pad(u32 first_size, u32 second_size) {
    CPUState cpu = initial();
    const u32 first = 0x80140100, second = 0x80141004;
    bios_init();
    cpu.r[4] = first;
    cpu.r[5] = first_size;
    cpu.r[6] = second;
    cpu.r[7] = second_size;
    cpu.cop0[12] = 0x405;
    if (!compare_budgets(cpu, 0x80073eb4, nc_sdk_init_pad, 160))
        return false;
#ifdef NC_TEST_GENERATED_PAD
    if (!compare_generated(cpu, 0x80073eb4, 11))
        return false;
#endif
    if (!nc_sdk_init_pad(&cpu) || (cpu.cop0[12] & 0x401))
        return false;
    if (!compare_budgets(cpu, 0x80073f1c, nc_sdk_start_pad, 40))
        return false;
#ifdef NC_TEST_GENERATED_PAD
    if (!compare_generated(cpu, 0x80073f1c, 4))
        return false;
#endif
    if (!nc_sdk_start_pad(&cpu) || cpu.cop0[12] != 0x405)
        return false;
    /* A VBlank exposes which addresses and lengths the SDK passed to BIOS. */
    MEM_W32(first, 0x12345678);
    MEM_W32(second, 0x87654321);
    bios_set_pad(0x6010);
    irq_raise(IRQ_VBLANK);
    bios_exception(&cpu);
    irq_write(0, 0);
    return MEM_R32(first) == (first_size >= 4 ? 0x9fef4100u : 0x12345678u) &&
           MEM_R32(second) == (second_size >= 4 ? 0x876543ffu : 0x87654321u);
}

static bool pad_driver(void) {
    CPUState cpu = initial();
    bios_init();
    /* Give the disc VSync stable status/timer words. At INT32_MAX its
     * signed next-frame comparison completes without an external clock. */
    MEM_W32(0x80088aa4, 0x80150000);
    MEM_W32(0x80088aa8, 0x80150004);
    MEM_W32(0x80089b78, 0x7fffffff);
    MEM_W32(0x80088ab0, 0);
    MEM_W32(packet, 0x12347300);
    MEM_W32(packet + 34, 0x56784100);
    MEM_W32(gp + 0x238, 0xaaaabbbb);
    if (!compare_budgets(cpu, 0x8006febc, nc_start_pad_driver, 260) || MEM_R32(gp + 0x238) != 3)
        return false;
#ifdef NC_TEST_GENERATED_PAD
    if (!compare_generated(cpu, 0x8006febc, 8))
        return false;
#endif
    /* Check the actual BIOS registrations with an interrupt after startup. */
    if (!nc_start_pad_driver(&cpu))
        return false;
    bios_set_pad(0x4010);
    irq_raise(IRQ_VBLANK);
    bios_exception(&cpu);
    irq_write(0, 0);
    if (MEM_R32(packet) != 0xbfef4100 || MEM_R8(packet + 34) != 0xff)
        return false;

    cpu = initial();
    MEM_W32(gp + 0x238, 0x00010002);
    if (!compare_budgets(cpu, 0x8006ff0c, nc_stop_pad_driver, 30) || MEM_R32(gp + 0x238))
        return false;
#ifdef NC_TEST_GENERATED_PAD
    if (!compare_generated(cpu, 0x8006ff0c, 4))
        return false;
#endif
    if (!nc_start_pad_driver(&cpu) || !nc_stop_pad_driver(&cpu))
        return false;
    bios_set_pad(0);
    MEM_W8(packet + 34, 0);
    irq_raise(IRQ_VBLANK);
    bios_exception(&cpu);
    irq_write(0, 0);
    return MEM_R32(packet) == 0xbfef4100 && MEM_R8(packet + 34) == 0;
}

static bool packet_readers(void) {
    CPUState cpu = initial();
    /* A disconnected status and the second port's ID do not gate the raw read. */
    MEM_W8(packet, 0xff);
    MEM_W8(packet + 35, 0x73);
    const u8 ids[] = {0, 0x41, 0x4f, 0x73, 0x79, 0xff};
    for (unsigned i = 0; i < sizeof ids; ++i) {
        MEM_W8(packet + 1, ids[i]);
        CPUState result = cpu;
        if (!nc_pad_packet_type(&result) || result.r[2] != (u32)(ids[i] >> 4) ||
            !compare_budgets(cpu, 0x8007001c, nc_pad_packet_type, 8))
            return false;
#ifdef NC_TEST_GENERATED_PAD
        if (!compare_generated(cpu, 0x8007001c, 6))
            return false;
#endif
    }

    const u32 stack_byte = cpu.r[29] + 0x10;
    const u32 destinations[][2] = {
        {stack_byte, stack_byte + 1},
        {stack_byte, stack_byte},
        {packet + 7, stack_byte},
    };
    const u8 axes[][2] = {{0x80, 0x80}, {0, 0xff}, {0xff, 0}};
    for (unsigned i = 0; i < sizeof destinations / sizeof destinations[0]; ++i)
        for (unsigned j = 0; j < sizeof axes / sizeof axes[0]; ++j) {
            cpu.r[4] = destinations[i][0];
            cpu.r[5] = destinations[i][1];
            MEM_W32(stack_byte, 0x11223344);
            MEM_W8(packet + 6, axes[j][0]);
            MEM_W8(packet + 7, axes[j][1]);
            if (!compare_budgets(cpu, 0x8007002c, nc_read_pad_stick, 15))
                return false;
            u8 y = cpu.r[4] == packet + 7 ? axes[j][0] : axes[j][1];
            if (MEM_R8(cpu.r[4]) != (cpu.r[4] == cpu.r[5] ? y : axes[j][0]) ||
                MEM_R8(cpu.r[5]) != y)
                return false;
#ifdef NC_TEST_GENERATED_PAD
            if (!compare_generated(cpu, 0x8007002c, 13))
                return false;
#endif
        }
    return true;
}

/* For a blocked read the entry and early return are the entire disc path. */
static bool blocked_player_input(u32 flags) {
    CPUState input = initial();
    input.r[4] = 0x80160000;
    MEM_W32(gp + 0x244, config);
    MEM_W32(config, flags);
    MEM_W32(input.r[4] + 0x2f8, 0x12345678);
    memcpy(before, nc_ram, RAM_SIZE);
    CPUState low = input;
    low.budget = 16;
    CPUState native = low;
    if (nc_enter_player_input(&native) || memcmp(&native, &low, sizeof low) ||
        memcmp(before, nc_ram, RAM_SIZE))
        return false;
    native = input;
    if (!nc_enter_player_input(&native) || native.r[2] != (flags & 0x80009800) ||
        native.r[3] != flags || native.r[16] != input.r[4] ||
        !nc_leave_player_input(&native, false) || native.budget != input.budget - 31 ||
        MEM_R32(input.r[4] + 0x2f8) != 0x12345678)
        return false;
    memcpy(after, nc_ram, RAM_SIZE);
    memcpy(nc_ram, before, RAM_SIZE);
    CPUState guest = input;
    interp_call(&guest, 0x80044724);
    if (memcmp(&native, &guest, sizeof guest) || memcmp(nc_ram, after, RAM_SIZE))
        return false;
#ifdef NC_TEST_GENERATED_PAD
    /* 16 cycles to enter, then 15 to restore the frame. */
    return compare_generated(input, 0x80044724, 16) && compare_generated(input, 0x80044724, 31);
#else
    return true;
#endif
}

static bool player_input_return(bool store_buttons) {
    CPUState input = initial();
    const u32 sp = input.r[29];
    MEM_W32(sp + 0x1c, 0); /* stop interp_resume_exe at the restored return address */
    MEM_W32(sp + 0x18, 0x12345678);
    MEM_W32(sp + 0x14, 0xcafebabe);
    MEM_W32(sp + 0x10, 0x87654321);
    input.r[16] = sp + 0x14 - 0x2f8; /* destination aliases the saved s1 */
    memcpy(before, nc_ram, RAM_SIZE);
    CPUState low = input;
    low.budget = store_buttons ? 16 : 15;
    CPUState native = low;
    if (nc_leave_player_input(&native, store_buttons) || memcmp(&native, &low, sizeof low) ||
        memcmp(before, nc_ram, RAM_SIZE))
        return false;
    native = input;
    if (!nc_leave_player_input(&native, store_buttons) ||
        native.r[17] != (store_buttons ? input.r[17] : 0xcafebabe))
        return false;
    memcpy(after, nc_ram, RAM_SIZE);
    memcpy(nc_ram, before, RAM_SIZE);
    interp_resume_exe(&input, store_buttons ? 0x800451e8 : 0x800451ec);
    return !memcmp(&input, &native, sizeof input) && !memcmp(nc_ram, after, RAM_SIZE);
}

static bool sequence_init(u32 flags, bool alternate, bool interrupts_enabled) {
    CPUState cpu = initial();
    cpu.cop0[12] = interrupts_enabled ? 0x405 : 4;
    MEM_W32(gp + 0x244, config);
    MEM_W32(config, flags);
    MEM_W32(config + 4, alternate ? 0x40000 : 0);
    MEM_W32(gp + 0x184, 0xaabbccdd);
    MEM_W32(gp + 0x188, 0x73);
    MEM_W8(gp + 0x3f8, 20);
    MEM_W32(gp + 0x344, 0xdead);
    MEM_W32(0x8008f04c, 0x7b);
    MEM_W32(0x800d4190, 0x80140000);
    MEM_W32(0x8008ef18, 0x1248bdef);
    MEM_W32(0x8008ef1c, 0xfeedbeef);
    bool enabled = (flags & 0x30) != 0;
    if (!compare_budgets(cpu, 0x80062c28, nc_init_pad_sequence, 70) ||
        MEM_R32(gp + 0x184) != (enabled ? 0x80140000u : 0) ||
        MEM_R32(gp + 0x188) != (enabled ? 0 : 0x73) || MEM_R8(gp + 0x3f8) != (enabled ? 0 : 20) ||
        MEM_R32(gp + 0x344) != (enabled ? (alternate ? 0x8000 : 0x200) : 0xdead) ||
        MEM_R32(0x8008f04c) != (enabled ? 0 : 0x7b) ||
        MEM_R32(0x8008ef1c) != (enabled ? 0x1248bdefu : 0xfeedbeefu))
        return false;
#ifdef NC_TEST_GENERATED_PAD
    return compare_generated(cpu, 0x80062c28, 54);
#else
    return true;
#endif
}

static bool sequence_step(u16 buttons, u8 remaining, u8 side_byte) {
    CPUState cpu = initial();
    if (!compare_budgets(cpu, 0x80062d2c, nc_read_pad_sequence, 140) ||
        MEM_R8(gp + 0x3f8) != remaining || MEM_R32(0x8008f04c) != side_byte)
        return false;
    memcpy(nc_ram, before, RAM_SIZE);
    if (!nc_read_pad_sequence(&cpu) || cpu.r[2] != buttons)
        return false;
#ifdef NC_TEST_GENERATED_PAD
    return compare_generated(initial(), 0x80062d2c, 100);
#else
    return true;
#endif
}

static bool sequences(void) {
    const u32 records = 0x80140000;
    CPUState cpu = initial();
    MEM_W32(gp + 0x184, 0);
    if (!compare_budgets(cpu, 0x80062cc8, nc_pad_sequence_ended, 50))
        return false;
    MEM_W32(gp + 0x184, records);
    if (!compare_budgets(cpu, 0x80062cb0, nc_stop_pad_sequence, 8) || MEM_R32(gp + 0x184) ||
        MEM_R32(0x8008f164) != 5)
        return false;
    MEM_W32(gp + 0x184, records);
    MEM_W32(gp + 0x188, 0xffffffff);
    MEM_W8(gp + 0x3f8, 0);
    MEM_W32(records, 0x11030000);      /* idle for three reads */
    MEM_W32(records + 4, 0x22010020);  /* single button */
    MEM_W32(records + 8, 0x3302c080);  /* simultaneous buttons */
    MEM_W32(records + 12, 0x44014c41); /* first marker half alone */
    MEM_W32(records + 16, 0x4e414c41);
    MEM_W32(0x8008f164, 0xdeadbeef);
    MEM_W32(records + 20, 0x55000000);
    if (!sequence_step(0, 2, 0x11) || !sequence_step(0, 1, 0x11) || !sequence_step(0, 0, 0x22) ||
        !sequence_step(0x20, 0, 0x33) || !sequence_step(0xc080, 1, 0x33) ||
        !sequence_step(0xc080, 0, 0x44) || !sequence_step(0x4c41, 0, 0x4e) ||
        !sequence_step(0x4c41, 0, 0x55) || MEM_R32(gp + 0x184) != 0 || MEM_R32(gp + 0x188) != 4 ||
        !sequence_step(0, 0, 0x55))
        return false;
    MEM_W32(gp + 0x184, records);
    MEM_W32(gp + 0x188, 0xffffffff);
    MEM_W32(records, 0x11000080); /* zero duration wraps to 255 */
    if (!sequence_step(0x80, 255, 0x11))
        return false;
    for (unsigned i = 0; i < 3; ++i) {
        MEM_W32(gp + 0x188, i + 2);
        if (!compare_budgets(cpu, 0x80062cc8, nc_pad_sequence_ended, 50))
            return false;
    }
    return true;
}

int main(int argc, char **argv) {
    if (argc != 2)
        return 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    ExecInfo exe;
    if (!disc_open(argv[1]) || !exe_load("cdrom:\\PSX2.EXE;1", &exe))
        return 1;
    bool ok =
        pad_dispatch_actions() && live_pad_dispatch() && pad_dispatch_entry() && playback_read() &&
        playback_poll_gate() && playback_interrupt() && pad_select_edge() && pad_start_edge() &&
        menu_button_scan_edges() && menu_sequence_matches() && menu_record_sequences() &&
        menu_record_progress() && menu_completed_sequence() && menu_enabled_records() &&
        menu_scan_return() && menu_navigation_history() && menu_scan_history() &&
        menu_record_shoulders() && menu_record_button_pairs() && menu_record_triangle() &&
        menu_record_dispatch_and_select() && menu_apply_record_select() &&
        menu_record_direction_repeats() && menu_record_shoulder_repeats() &&
        menu_record_face_edges() && menu_record_face_repeats() &&
        menu_record_start_and_dispatch() && menu_record_button_history() &&
        menu_record_history_resets() && menu_record_four_timing() && menu_record_cross() &&
        menu_record_modes() && menu_mode_up() && menu_input_action_dispatch() &&
        menu_mode_directions() && menu_mode_face_buttons() && menu_mode_face_result() &&
        menu_input_entry() && menu_mode_record_call() && menu_mode_record_selection() &&
        menu_record_timeout() && menu_record_29_gate() && menu_counter_updates() &&
        menu_record_29_thresholds() && menu_count_130() && menu_record_input_gate() &&
        menu_record_24_dispatch() && menu_record_29_dispatch() && menu_store_stick_calibration() &&
        menu_expand_stick_bounds() && menu_stick_bounds() && menu_calibration_triangle() &&
        menu_record_pad_gate() && menu_horizontal_feedback() && menu_format_horizontal_feedback() &&
        menu_feedback_action() && menu_horizontal_actions() && menu_calibration_action() &&
        menu_record_37_action() && menu_record_37_stick() && menu_record_37_types() &&
        menu_record_26_left() && menu_record_26_right() && menu_input_return() &&
        menu_direction_selections() && menu_horizontal_inputs() && menu_vertical_inputs() &&
        menu_face_inputs() && menu_start_down_inputs() && menu_up_inputs() && menu_right_inputs() &&
        menu_left_inputs() && menu_pad_type_flags() && menu_confirm_edges() && pad_inactivity() &&
        l2_direction_edges() && player_button_suppression() && l2_repeat_reset() &&
        player_r2_press() && player_r2_returns() && player_direct_triangle_checks() &&
        player_circle_triangle_checks() && player_triangle_action_checks() &&
        player_input_action_changes() && player_triangle_action_one_checks() &&
        player_triangle_action_calls() && player_direction_action_checks() &&
        player_up_stick_bounds() && player_up_actions() && player_down_shoulder_actions() &&
        player_action_entry_checks() && player_action_setup_calls() &&
        player_action_button_counts() && player_button_action_call() &&
        player_state_action_calls() && player_down_paths() && player_square_actor_scans() &&
        player_square_scans() && player_square_headings() && player_r2_action_call() &&
        player_down_action_calls() && player_down_face_buttons() && player_level_flag_checks() &&
        player_input_state_gates() && player_secondary_flag_routes() &&
        player_input_action_gates() && player_state_three_circle_checks() &&
        player_circle_held_triangle_checks() && player_vertical_action_checks() &&
        player_shoulder_action_checks() && player_queued_action_dispatch() &&
        player_queued_action_calls() && player_queued_face_actions() &&
        player_horizontal_directions() && player_face_button_gates() &&
        player_face_button_calls() && flagged_shoulder_paths() && player_shoulder_action_calls() &&
        player_circle_shoulder_paths() && player_up_action_six_checks() &&
        player_action_thirteen_call() && player_action_thirteen_checks() &&
        player_square_scan_match() && player_single_face_actions() && player_face_presses() &&
        player_triangle_actions() && player_triangle_fallback() && player_trigger_calls() &&
        player_button_presses() && player_exit_button_stores() && player_button_clear() &&
        button_dispatch() && sdk_pad_patch() && pad_bios_services() && sdk_pad(34, 4) &&
        sdk_pad(3, 34) && sdk_pad(4, 0) && pad_driver() && packet_readers() && sequences() &&
        ports();
    for (unsigned i = 0; ok && i < 16; ++i)
        ok = sequence_init(0x80 | (i & 3) << 4, (i & 4) != 0, (i & 8) != 0);
    for (unsigned i = 0; ok && i < 18; ++i) {
        u32 pressed = i == 16 ? 0 : i == 17 ? 0xfafa : 1u << i;
        ok = decode(0x41, pressed, false, 0, 128, 128, 128) &&
             decode(0x41, pressed, true, 0, 128, 128, 128);
    }
    const u8 axes[] = {0, 31, 32, 33, 63, 64, 128, 192, 193, 223, 224, 225, 255};
    const u8 right[] = {15, 16, 240, 241};
    const u32 flags[] = {0, 0x00100000, 0x40000000};
    for (unsigned i = 0; ok && i < sizeof axes; ++i)
        for (unsigned j = 0; ok && j < 4; ++j)
            for (unsigned k = 0; ok && k < 3; ++k)
                ok = decode(0x73, j * 2, true, flags[k], axes[i], axes[sizeof axes - 1 - i],
                            right[j]);
    ok = ok && decode(0x53, 0x9876, false, 0, 0, 0, 0);
    for (unsigned i = 0; ok && i < 4; ++i) {
        u8 first = i & 1 ? 0xff : 0, second = i & 2 ? 0xff : 0;
        ok = caller(4096, first, second, 0x800d7c04, 0x40000000, 0) &&
             caller(150, first, second, 0x800d7c04, 0x40000000, 0) &&
             caller(4096, first, second, 0, 0, 0) &&
             caller(4096, first, second, 0x800d7c04, 0, 0x03000000) &&
             caller(4096, first, second, 0x800d7c04, 0, 0);
    }
    for (unsigned flags = 0; ok && flags <= 0x30; flags += 0x10)
        ok = player_source(flags);
    const u32 blocked_flags[] = {0x80000000, 0x8000, 0x1000, 0x800, 0x80009830};
    for (unsigned i = 0; ok && i < sizeof blocked_flags / sizeof blocked_flags[0]; ++i)
        ok = blocked_player_input(blocked_flags[i]);
    ok = ok && player_input_return(false) && player_input_return(true);
    ok = ok && full_pad_dispatch();
    disc_close();
    return ok ? 0 : 1;
}
