#ifndef NC_TESTS_INTERRUPT_START_H
#define NC_TESTS_INTERRUPT_START_H

#include "cd_sector_dma.h"
#include "port/bios.h"

/* Budgets that put the next event on each instruction of the prologues, then one far away. */
static const int interrupt_budgets[] = {1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11,
                                        12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
                                        23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 4096};
#define INTERRUPT_BUDGETS (sizeof interrupt_budgets / sizeof interrupt_budgets[0])

static bool compare_interrupt_start(u32 entry, bool (*routine)(CPUState *), u32 state,
                                    u32 table_slot, u32 vsync_handler, u32 dma_handler) {
    StateIO saved = {0};
    interrupt_start_state(&saved);
    bios_serialize(&saved);
    bool ok = !saved.error;
    for (unsigned k = 0; ok && k < 2 * INTERRUPT_BUDGETS; k++) {
        const unsigned active = k / INTERRUPT_BUDGETS;
        StateIO native = {0}, guest = {0};
        for (unsigned run = 0; ok && run < 2; run++) {
            MEM_W16(state, active);
            nc_cpu = arguments(1, 2, 3, 0);
            if (!run && routine(&nc_cpu))
                ok = false;
            nc_cpu.budget = interrupt_budgets[k % INTERRUPT_BUDGETS];
            if (run)
                interp_call(&nc_cpu, entry);
            else
                ok = ok && routine(&nc_cpu);
            ok = ok && nc_cpu.r[2] == (active ? 0 : state);
            if (!active) {
                u32 table = MEM_R32(table_slot);
                ok = ok && MEM_R16(state) == 1 && MEM_R32(state + 0x38) == entry + 0x68 &&
                     MEM_R32(state + 0x3c) == state + 0x1018 &&
                     MEM_R32(table + 20) == vsync_handler && MEM_R32(table + 4) == dma_handler;
            }
            StateIO *result = run ? &guest : &native;
            interrupt_start_state(result);
            bios_serialize(result);
            saved.loading = true;
            saved.pos = 0;
            interrupt_start_state(&saved);
            bios_serialize(&saved);
        }
        ok = ok && !native.error && !guest.error && native.len == guest.len &&
             !memcmp(native.buf, guest.buf, guest.len);
        free(native.buf);
        free(guest.buf);
    }
    free(saved.buf);
    return ok && !saved.error;
}

static bool compare_set_interrupt_handler(u32 entry, bool (*routine)(CPUState *), u32 state) {
    const struct {
        unsigned irq;
        u32 old_handler, new_handler;
        bool active;
    } cases[] = {
        {0, 0, 0x8001935c, true},          {0, 0x8001935c, 0, true},
        {4, 0, 0x8001935c, true},          {5, 0x8001935c, 0, true},
        {6, 0x8001935c, 0x800198ec, true}, {2, 0, 0x8001935c, true},
        {2, 0x8001935c, 0x8001935c, true}, {2, 0x8001935c, 0, false},
    };
    StateIO saved = {0};
    interrupt_start_state(&saved);
    bios_serialize(&saved);
    bool ok = !saved.error;
    for (unsigned k = 0; ok && k < INTERRUPT_BUDGETS * (sizeof cases / sizeof cases[0]); k++) {
        const unsigned i = k / INTERRUPT_BUDGETS;
        StateIO native = {0}, guest = {0};
        u32 slot = state + 4 + 4 * cases[i].irq;
        u16 bit = 1u << cases[i].irq;
        u16 hardware = 0x280 | (cases[i].old_handler ? bit : 0);
        u16 registered = 0x108 | (cases[i].old_handler ? bit : 0);
        bool change = cases[i].active && cases[i].old_handler != cases[i].new_handler;
        for (unsigned run = 0; ok && run < 2; run++) {
            MEM_W16(state, cases[i].active);
            MEM_W32(slot, cases[i].old_handler);
            MEM_W16(state + 0x30, registered);
            MEM_W16(0x1f801074, hardware);
            nc_cpu = arguments(cases[i].irq, cases[i].new_handler, 3, 0);
            if (!run && routine(&nc_cpu))
                ok = false;
            nc_cpu.budget = interrupt_budgets[k % INTERRUPT_BUDGETS];
            if (run)
                interp_call(&nc_cpu, entry);
            else
                ok = ok && routine(&nc_cpu);
            u16 enabled = cases[i].new_handler ? bit : 0;
            ok = ok && nc_cpu.r[2] == cases[i].old_handler &&
                 MEM_R32(slot) == (change ? cases[i].new_handler : cases[i].old_handler) &&
                 MEM_R16(state + 0x30) == (change ? ((registered & ~bit) | enabled) : registered) &&
                 MEM_R16(0x1f801074) == (change ? ((hardware & ~bit) | enabled) : hardware);
            StateIO *result = run ? &guest : &native;
            interrupt_start_state(result);
            bios_serialize(result);
            saved.loading = true;
            saved.pos = 0;
            interrupt_start_state(&saved);
            bios_serialize(&saved);
        }
        ok = ok && !native.error && !guest.error && native.len == guest.len &&
             !memcmp(native.buf, guest.buf, guest.len);
        free(native.buf);
        free(guest.buf);
    }
    free(saved.buf);
    return ok && !saved.error;
}

/* stopIntr and restartIntr, from both driver states and at every small budget. */
static bool compare_interrupt_control(bool stop, u32 entry, bool (*routine)(CPUState *),
                                      u32 state) {
    StateIO saved = {0};
    interrupt_start_state(&saved);
    bios_serialize(&saved);
    bool ok = !saved.error;
    for (unsigned active = 0; active < 2 && ok; active++) {
        for (unsigned tight = 0; tight < INTERRUPT_BUDGETS && ok; tight++) {
            StateIO native = {0}, guest = {0};
            for (unsigned run = 0; run < 2 && ok; run++) {
                MEM_W16(state, active ? 0x8000 : 0);
                MEM_W16(state + 0x32, stop ? 0x11 : 0x40);
                MEM_W32(state + 0x34, 0x08765432);
                MEM_W16(0x1f801070, 0);
                MEM_W16(0x1f801074, stop ? 0x40 : 0);
                MEM_W32(0x1f8010f0, stop ? 0xfedcba98 : 0x01234567);
                if (stop) {
                    irq_raise(IRQ_DMA);
                    nc_cpu = arguments(state + 0x38, 0, 0, 4096);
                    nc_cpu.r[9] = 0x19;
                    bios_call(&nc_cpu, 0xb0); /* install the hook that stopIntr clears */
                }
                nc_cpu = arguments(7, 2, 3, 0);
                nc_cpu.cop0[12] = stop ? 0x401 : 0;
                if (!run && routine(&nc_cpu))
                    ok = false;
                nc_cpu.budget = interrupt_budgets[tight];
                if (run)
                    interp_call(&nc_cpu, entry);
                else
                    ok = routine(&nc_cpu) && ok;
                StateIO *result = run ? &guest : &native;
                interrupt_start_state(result);
                bios_serialize(result);
                if (stop) {
                    ok = ok && nc_cpu.r[2] == (active ? state : 0) && MEM_R16(state) == 0 &&
                         MEM_R16(0x1f801074) == (active ? 0 : 0x40) &&
                         (MEM_R16(0x1f801070) & 8) == (active ? 0 : 8) &&
                         MEM_R32(0x1f8010f0) == (active ? 0x76543210u : 0xfedcba98u) &&
                         MEM_R16(state + 0x32) == (active ? 0x40 : 0x11) &&
                         MEM_R32(state + 0x34) == (active ? 0xfedcba98u : 0x08765432u) &&
                         (nc_cpu.cop0[12] & 0x401) == (active ? 0 : 0x401);
                } else {
                    ok = ok && nc_cpu.r[2] == (active ? 0 : state) &&
                         MEM_R16(state) == (active ? 0x8000 : 1) &&
                         MEM_R16(0x1f801074) == (active ? 0 : 0x40) &&
                         MEM_R32(0x1f8010f0) == (active ? 0x01234567u : 0x08765432u) &&
                         (nc_cpu.cop0[12] & 0x401) == (active ? 0 : 0x401);
                }
                saved.loading = true;
                saved.pos = 0;
                interrupt_start_state(&saved);
                bios_serialize(&saved);
            }
            ok = ok && !saved.error && !native.error && !guest.error && native.len == guest.len &&
                 !memcmp(native.buf, guest.buf, guest.len);
            free(native.buf);
            free(guest.buf);
        }
    }
    free(saved.buf);
    return ok;
}

#endif
