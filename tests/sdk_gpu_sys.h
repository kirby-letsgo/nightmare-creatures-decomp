#ifndef NC_TESTS_SDK_GPU_SYS_H
#define NC_TESTS_SDK_GPU_SYS_H

/* Equivalence checks for the libgpu routines ClearOTag, ClearOTagR, SetDispMask,
 * SetGraphQueue and MoveImage (src/decomp/sdk_gpu.h), written with CREDITS.EXE addresses.
 * The including file defines GA(address) and GPU_NATIVE(name) as for sdk_gpu.h. */

#include "cd_sector_dma.h" /* interrupt_start_state, hw.h */
#include "jump_context.h"
#include <string.h>

/* compare() at every budget from 1 to `last` from the same machine, so the next event lands on
 * each poll point of the routine, then at the state's own budget (whose result stays). */
static bool compare_from(CPUState state, u32 entry, bool (*routine)(CPUState *), int last) {
    StateIO saved = {0};
    nc_cpu = state;
    cpu_serialize(&saved);
    bool ok = !saved.error;
    saved.loading = true;
    for (int budget = 1; ok && budget <= last; budget++) {
        CPUState low = state;
        low.budget = budget;
        ok = compare(low, entry, routine, 0);
        saved.pos = 0;
        cpu_serialize(&saved);
    }
    free(saved.buf);
    return ok && !saved.error && compare(state, entry, routine, 0);
}

/* A diagnostic callback that stores its return address at 0x80060e20 and returns. */
static u32 recording_diagnostic(void) {
    const u32 entry = 0x80060e00;
    MEM_W32(entry, 0x3c018006);     /* lui at, 0x8006 */
    MEM_W32(entry + 4, 0xac3f0e20); /* sw ra, 0xe20(at) */
    MEM_W32(entry + 8, 0x03e00008); /* jr ra */
    MEM_W32(entry + 12, 0);
    MEM_W32(entry + 0x20, 0);
    return entry;
}

static void defer_graphics_queue(u32 scratch) {
    /* Keep DMA busy so the original driver records the submission in queue slot zero. */
    MEM_W32(GA(0x80023404), scratch);
    MEM_W32(GA(0x800244a8), scratch + 4);
    MEM_W32(GA(0x80024638), scratch + 8);
    MEM_W32(scratch + 8, 1u << 24);
    MEM_W32(GA(0x800244a0), scratch + 16);
    MEM_W32(scratch + 20, GA(0x8001935c));
    MEM_W8(GA(0x80024559), 1);
}

static bool check_display_mask(void) {
    const u32 env = GA(0x800245c4), gp1 = 0x1f801814;
    const u32 masks[] = {0, 1, UINT32_MAX};
    StateIO saved = {0};
    cpu_serialize(&saved);
    gpu_serialize(&saved);
    bool ok = !saved.error;
    for (unsigned i = 0; i < sizeof masks / sizeof masks[0] && ok; i++)
        for (unsigned debug = 0; debug < 2 && ok; debug++)
            for (int budget = 1; budget <= 41 && ok; budget++) {
                StateIO native = {0}, guest = {0};
                for (unsigned run = 0; run < 2 && ok; run++) {
                    MEM_W8(GA(0x8002455a), debug ? 2 : 0);
                    MEM_W32(GA(0x80024554), recording_diagnostic());
                    memset(nc_fast_ptr(env - 1), 0x55, 22);
                    MEM_W32(gp1, 0x03000000u | (masks[i] != 0));
                    nc_cpu = arguments(masks[i], 2, 3, 0);
                    if (!run && GPU_NATIVE(set_display_mask)(&nc_cpu))
                        ok = false;
                    nc_cpu.budget = budget == 41 ? 4096 : budget;
                    if (run)
                        interp_call(&nc_cpu, GA(0x8001c244));
                    else
                        ok = GPU_NATIVE(set_display_mask)(&nc_cpu) && ok;
                    StateIO *result = run ? &guest : &native;
                    cpu_serialize(result);
                    gpu_serialize(result);
                    ok = ok && ((MEM_R32(gp1) >> 23) & 1) == (masks[i] == 0) &&
                         MEM_R8(env - 1) == 0x55 && MEM_R8(env + 20) == 0x55;
                    for (unsigned j = 0; j < 20; j++)
                        ok = ok && MEM_R8(env + j) == (masks[i] ? 0x55 : 0xff);
                    saved.loading = true;
                    saved.pos = 0;
                    cpu_serialize(&saved);
                    gpu_serialize(&saved);
                }
                ok = ok && !saved.error && !native.error && !guest.error &&
                     native.len == guest.len && !memcmp(native.buf, guest.buf, guest.len);
                free(native.buf);
                free(guest.buf);
            }
    free(saved.buf);
    return ok;
}

static bool check_move_image(void) {
    const u32 rect = 0x80062000, packet = GA(0x80024600), record = GA(0x80027488);
    const u32 driver = MEM_R32(GA(0x80024550));
    const u32 sizes[] = {0x00020004, 0x00020000, 0x00000004, 0xffff0004};
    StateIO saved = {0};
    cpu_serialize(&saved);
    defer_graphics_queue(0x80060c00);
    MEM_W32(GA(0x80024554), recording_diagnostic());
    bool ok = !saved.error;
    for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0] && ok; i++) {
        MEM_W8(GA(0x8002455a), i ? 2 : 0);
        MEM_W32(GA(0x8002465c), 0);
        MEM_W32(GA(0x80024660), 0);
        MEM_W32(rect, 0x00100020);
        MEM_W32(rect + 4, sizes[i]);
        memset(nc_fast_ptr(packet + 8), 0xaa, 12);
        memset(nc_fast_ptr(record), 0xcc, 96);
        CPUState state = arguments(rect, 0x12340031, 0xabcd0042, i ? 13 : 4096);
        ok = compare_from(state, GA(0x8001c66c), GPU_NATIVE(move_image), i ? 40 : 0);
        if (i == 1 || i == 2) {
            ok = ok && nc_cpu.r[2] == UINT32_MAX && MEM_R32(GA(0x8002465c)) == 0 &&
                 MEM_R32(packet + 8) == 0xaaaaaaaa && MEM_R32(record) == 0xcccccccc;
        } else {
            ok = ok && MEM_R32(record) == MEM_R32(driver + 0x18) &&
                 MEM_R32(record + 4) == record + 12 && MEM_R32(record + 8) == 0 &&
                 MEM_R32(packet + 8) == MEM_R32(rect) && MEM_R32(packet + 12) == 0x00420031 &&
                 MEM_R32(packet + 16) == sizes[i] &&
                 !memcmp(nc_fast_ptr(record + 12), nc_fast_ptr(packet), 20) &&
                 MEM_R8(record + 32) == 0xcc;
        }
    }
    saved.loading = true;
    cpu_serialize(&saved);
    free(saved.buf);
    return ok && !saved.error;
}

static bool check_set_graph_queue(void) {
    const u32 mode = GA(0x80024559), diagnostic = 0x80060c00;
    const u32 requested[] = {1, 0, 0x101, 7};
    StateIO saved = {0};
    cpu_serialize(&saved);
    MEM_W32(diagnostic, 0x03e00008);     /* jr ra */
    MEM_W32(diagnostic + 4, 0xa1090000); /* sb t1, 0(t0) */
    MEM_W32(GA(0x80024554), diagnostic);
    MEM_W32(MEM_R32(GA(0x80024550)) + 0x34, GA(0x8001935c));
    MEM_W32(MEM_R32(GA(0x800244a0)) + 4, GA(0x8001935c));
    bool ok = !saved.error;
    for (unsigned i = 0; ok && i < sizeof requested / sizeof requested[0]; i++) {
        MEM_W8(mode, 1);
        MEM_W8(GA(0x8002455a), i == 3 ? 2 : 0);
        CPUState state = arguments(requested[i], 0x1234, 0x5678, i ? 18 : 4096);
        state.r[8] = mode;
        state.r[9] = 7;
        ok = compare_from(state, GA(0x8001c11c), GPU_NATIVE(set_graph_queue), i ? 48 : 0) &&
             nc_cpu.r[2] == 1 && MEM_R8(mode) == (u8)requested[i];
    }
    saved.loading = true;
    cpu_serialize(&saved);
    free(saved.buf);
    return ok && !saved.error;
}

static bool check_clear_otag(void) {
    const u32 counts[] = {1, 2, 19};
    StateIO saved = {0};
    cpu_serialize(&saved);
    bool ok = !saved.error;
    for (unsigned i = 0; i < sizeof counts / sizeof counts[0] && ok; i++) {
        u32 table = i == 1 ? SCRATCH_BASE + 32 : 0xa0062000;
        u32 last = table + 4 * (counts[i] - 1);
        MEM_W8(GA(0x8002455a), i ? 2 : 0);
        MEM_W32(GA(0x80024554), recording_diagnostic());
        memset(nc_fast_ptr(table - 4), 0xcc, (counts[i] + 2) * 4);
        CPUState state = arguments(table, counts[i], 3, i ? 13 : 4096);
        ok = compare_from(state, GA(0x8001c730), GPU_NATIVE(clear_otag), i ? 48 : 0) &&
             nc_cpu.r[2] == last && MEM_R32(last) == (GA(0x80024614) & 0xffffff) &&
             MEM_R32(table - 4) == 0xcccccccc && MEM_R32(last + 4) == 0xcccccccc;
        for (u32 tag = table; tag < last && ok; tag += 4)
            ok = MEM_R32(tag) == ((tag + 4) & 0xffffff);
    }
    saved.loading = true;
    cpu_serialize(&saved);
    free(saved.buf);
    return ok && !saved.error;
}

static bool check_clear_otag_reverse(void) {
    const u32 counts[] = {1, 7};
    StateIO saved = {0};
    interrupt_start_state(&saved);
    bool ok = !saved.error;
    for (unsigned i = 0; i < sizeof counts / sizeof counts[0] && ok; i++)
        for (int budget = 1; budget <= 41 && ok; budget++) {
            const u32 table = i ? 0xa0062000 : 0x80062000;
            StateIO native = {0}, guest = {0};
            for (unsigned run = 0; run < 2 && ok; run++) {
                MEM_W8(GA(0x8002455a), i ? 2 : 0);
                MEM_W32(GA(0x80024554), recording_diagnostic());
                memset(nc_fast_ptr(table - 4), 0xcc, (counts[i] + 2) * 4);
                nc_cpu = arguments(table, counts[i], 3, 0);
                if (!run && GPU_NATIVE(clear_otag_reverse)(&nc_cpu))
                    ok = false;
                nc_cpu.budget = budget == 41 ? 4096 : budget;
                if (run)
                    interp_call(&nc_cpu, GA(0x8001c7e8));
                else
                    ok = GPU_NATIVE(clear_otag_reverse)(&nc_cpu) && ok;
                ok = ok && nc_cpu.r[2] == table && MEM_R32(table) == (GA(0x80024614) & 0xffffff) &&
                     MEM_R32(table - 4) == 0xcccccccc &&
                     MEM_R32(table + 4 * counts[i]) == 0xcccccccc;
                for (unsigned tag = 1; tag < counts[i] && ok; tag++)
                    ok = MEM_R32(table + 4 * tag) == ((table + 4 * (tag - 1)) & 0xffffff);
                interrupt_start_state(run ? &guest : &native);
                saved.loading = true;
                saved.pos = 0;
                interrupt_start_state(&saved);
            }
            ok = ok && !saved.error && !native.error && !guest.error && native.len == guest.len &&
                 !memcmp(native.buf, guest.buf, guest.len);
            free(native.buf);
            free(guest.buf);
        }
    free(saved.buf);
    return ok;
}

#endif
