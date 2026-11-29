#ifndef NC_TESTS_CD_PLAY_H
#define NC_TESTS_CD_PLAY_H

/* Equivalence checks for the CD audio playlist routines (src/decomp/cd_play.h), written with
 * CREDITS.EXE addresses. The including file defines CA(address), the executable's address for a
 * CREDITS.EXE address, and CD_PLAY_CONTROL, CD_PLAY_READY, CD_PLAY_TRACK and CD_PLAY_TOC, its
 * handwritten CdPlay, cbdataready, play and CdGetToc2. Stubs patched over callees are undone by
 * restoring the CPU state. */

#include "jump_context.h"
#include "port/runtime.h"
#include <string.h>

static bool check_cd_playback_control(void) {
    const u32 list = 0x80061000, trace = list + 512, playlist = CA(0x80024aa4);
    const u32 index = CA(0x80024c34), flag = CA(0x80024c38);
    const struct {
        u32 mode, entries, argument, toc, current, resume, sync, status;
        u32 expected_index;
        const char *calls;
    } cases[] = {
        {0, 0, 0, 0, 2, 1, 0, 0, UINT32_MAX, "RC"},
        {3, 0, 0, 0, UINT32_MAX, 0, 0, 0, UINT32_MAX, ""},
        {3, 0, 0, 0, 2, 0, 0, 0, 2, "S"},
        {3, 0, 0, 0, 2, 0, 1, 0x80, 2, "SF"},
        {3, 0, 0, 0, 2, 1, 1, 0x50, 2, "SF"},
        {3, 0, 0, 0, 2, 0, 1, 0, 2, "SP"},
        {3, 0, 0, 0, 2, 1, 1, 0x40, 2, "SP"},
        {1, 0, 0, 0, 2, 0, 0, 0, UINT32_MAX, "TD"},
        {2, 0, UINT32_MAX, 9, 2, 0, 0, 0, 0, "TCRP"},
        {1, 3, 1, 9, 2, 0, 0, 0, 1, "TCRP"},
        {2, 101, 111, 9, 2, 0, 0, 0, 99, "TCRP"},
    };
    StateIO saved = {0};
    cpu_serialize(&saved);
    NcModule module = nc_active_module();
    nc_set_module(NC_MOD_NONE);
    /* Log the call identity and first argument. Supply a TOC count and a
     * sync status byte without running the drive command machinery. */
    const struct {
        char id;
        u32 address;
    } stubs[] = {
        {'C', CA(0x8001ffac)}, {'R', CA(0x8001ff94)}, {'T', CA(0x800230ac)}, {'D', CA(0x80019a60)},
        {'P', CA(0x80022f84)}, {'F', CA(0x800200e4)}, {'S', CA(0x8001ff3c)},
    };
    for (unsigned i = 0; i < sizeof stubs / sizeof stubs[0]; i++) {
        u32 addr = stubs[i].address;
        MEM_W32(addr, 0x34020000u | (u32)stubs[i].id);
        MEM_W32(addr + 4, 0xad020000); /* sw v0,0(t0) */
        MEM_W32(addr + 8, 0xad040004);
        MEM_W32(addr + 12, 0x25080008);
        if (stubs[i].id == 'S') {
            MEM_W32(addr + 16, 0xa0aa0000); /* sb t2,0(a1) */
            addr += 4;
        }
        MEM_W32(addr + 16, 0x03e00008);
        MEM_W32(addr + 20, stubs[i].id == 'T' ? 0x01601021 : 0x01201021);
    }
    bool ok = !saved.error;
    const unsigned count = sizeof cases / sizeof cases[0];
    for (unsigned k = 0; ok && k < count * 40; k++) {
        const unsigned i = k % count;
        const int budget = k < count ? 4096 : (int)(k / count);
        MEM_W32(index, cases[i].current);
        MEM_W32(flag, cases[i].resume);
        memset(nc_fast_ptr(playlist), 0x55, 100 * 4);
        for (unsigned j = 0; j < cases[i].entries; j++)
            MEM_W32(list + j * 4, j + 5);
        MEM_W32(list + cases[i].entries * 4, 0);
        CPUState state = arguments(cases[i].mode, list, cases[i].argument, budget);
        state.r[8] = trace;
        state.r[9] = cases[i].sync;
        state.r[10] = cases[i].status;
        state.r[11] = cases[i].toc;
        ok = compare(state, CA(0x80022ccc), CD_PLAY_CONTROL, 0) &&
             nc_cpu.r[2] == cases[i].expected_index && MEM_R32(index) == cases[i].expected_index &&
             nc_cpu.r[8] == trace + 8 * strlen(cases[i].calls);
        for (unsigned j = 0; ok && cases[i].calls[j]; j++) {
            char call = cases[i].calls[j];
            u32 arg = MEM_R32(trace + j * 8 + 4);
            ok = MEM_R32(trace + j * 8) == (u32)call;
            if (call == 'R')
                ok = ok && arg == (cases[i].mode ? CA(0x80022ebcu) : 0u);
            if (call == 'C')
                ok = ok && arg == (cases[i].mode ? 14u : 9u);
        }
        if (cases[i].toc) {
            unsigned n = cases[i].entries > 99 ? 99 : cases[i].entries;
            for (unsigned j = 0; ok && j < n; j++)
                ok = MEM_R32(playlist + j * 4) == j + 5;
            ok = ok && MEM_R32(playlist + n * 4) == 0 &&
                 MEM_R32(CA(0x80024c3c)) == (cases[i].mode != 1) && MEM_R8(state.r[29] - 32) == 3;
        }
    }
    saved.loading = true;
    cpu_serialize(&saved);
    free(saved.buf);
    nc_set_module(module);
    return ok && !saved.error;
}

static bool check_cd_audio_ready(void) {
    const u32 trace = 0x80062000, response = trace + 32;
    const u32 diagnostic = CA(0x80019a60), play = CA(0x80022f84);
    StateIO saved = {0};
    cpu_serialize(&saved);
    NcModule module = nc_active_module();
    nc_set_module(NC_MOD_NONE);
    /* Capture printf arguments and allow the diagnostic to change the response. */
    MEM_W32(diagnostic, 0xaf040000);      /* sw a0, 0(t8) */
    MEM_W32(diagnostic + 4, 0xaf050004);  /* sw a1, 4(t8) */
    MEM_W32(diagnostic + 8, 0xaf060008);  /* sw a2, 8(t8) */
    MEM_W32(diagnostic + 12, 0xaf07000c); /* sw a3, 12(t8) */
    MEM_W32(diagnostic + 16, 0x03e00008);
    MEM_W32(diagnostic + 20, 0xa2190000); /* sb t9, 0(s0) */
    MEM_W32(play, 0x03e00008);
    MEM_W32(play + 4, 0xaf1f0010); /* sw ra, 16(t8) */
    MEM_W32(CA(0x80023400), trace + 24);
    MEM_W32(CA(0x80023404), trace + 28);
    MEM_W32(CA(0x800244d4), 1234);
    const struct {
        u32 irq;
        u8 status, after;
        bool log, play;
    } cases[] = {
        {0x104, 1, 1, true, true}, {5, 1, 0, false, false},  {1, 0x10, 0x10, true, false},
        {1, 0, 1, true, false},    {1, 0x10, 0, true, true},
    };
    bool ok = !saved.error;
    const unsigned count = sizeof cases / sizeof cases[0];
    for (unsigned k = 0; ok && k < count * 40; k++) {
        const unsigned i = k % count;
        const int budget = k < count ? 4096 : (int)(k / count);
        bool end = (cases[i].irq & 0xff) == 4;
        memset(nc_fast_ptr(trace), 0, 20);
        MEM_W32(CA(0x80024c34), UINT32_MAX);
        MEM_W32(CA(0x80024c38), 0);
        MEM_W16(response, 0xab00 | cases[i].status);
        CPUState state = arguments(cases[i].irq, response, 0, budget);
        state.r[24] = trace;
        state.r[25] = cases[i].after;
        ok = compare(state, CA(0x80022ebc), CD_PLAY_READY, 0) &&
             MEM_R32(CA(0x80024c34)) == (end ? 0 : UINT32_MAX) &&
             MEM_R32(CA(0x80024c38)) == (!end && cases[i].log) &&
             MEM_R32(trace + 16) == (cases[i].play ? CA(0x80022f70u) : 0);
        if (end)
            ok = ok && MEM_R32(trace) == CA(0x80018bfc) && MEM_R32(trace + 4) == UINT32_MAX &&
                 MEM_R32(trace + 8) == 1234;
        else if (cases[i].log)
            ok = ok && MEM_R32(trace) == CA(0x80018c28) && MEM_R32(trace + 8) == cases[i].status &&
                 MEM_R32(trace + 12) == 0xab;
        else
            ok = ok && MEM_R32(trace) == 0;
    }
    saved.loading = true;
    cpu_serialize(&saved);
    free(saved.buf);
    nc_set_module(module);
    return ok && !saved.error;
}

static bool check_cd_play_track(void) {
    const u32 trace = 0x80062000, index = CA(0x80024c34), playlist = CA(0x80024aa4);
    const int threshold = 0;
    const u32 diagnostic = CA(0x80019a60), control = CA(0x8001ffac);
    StateIO saved = {0};
    cpu_serialize(&saved);
    NcModule module = nc_active_module();
    nc_set_module(NC_MOD_NONE);
    /* Change the index during the diagnostic to check the subsequent reload. */
    MEM_W32(diagnostic, 0xaf05000c); /* sw a1, 12(t8) */
    MEM_W32(diagnostic + 4, 0x03e00008);
    MEM_W32(diagnostic + 8, 0xad190000); /* sw t9, 0(t0) */
    MEM_W32(control, 0xaf040000);        /* sw a0, 0(t8) */
    MEM_W32(control + 4, 0xaf050004);    /* sw a1, 4(t8) */
    MEM_W32(control + 8, 0x03e00008);
    MEM_W32(control + 12, 0xaf060008); /* sw a2, 8(t8) */
    const struct {
        u32 track, repeat, final_index, selected;
    } cases[] = {
        {5, 0, 1, 5},
        {0, 0, UINT32_MAX, 0},
        {0, 1, 0, 3},
        {9, 0, 2, 7},
    };
    bool ok = !saved.error;
    const unsigned count = sizeof cases / sizeof cases[0];
    for (unsigned k = 0; ok && k < count * 40; k++) {
        const unsigned i = k % count;
        const int budget = k < count ? 4096 : (int)(k / count);
        memset(nc_fast_ptr(trace), 0xff, 16);
        MEM_W32(playlist, 3);
        MEM_W32(playlist + 4, cases[i].track);
        MEM_W32(playlist + 8, 0);
        MEM_W32(CA(0x80024aa0), 100);
        MEM_W32(index, 1);
        MEM_W32(CA(0x80024c38), 1);
        MEM_W32(CA(0x80024c3c), cases[i].repeat);
        MEM_W32(CA(0x800273e4), 7);
        CPUState state = arguments(0, 0, 0, budget);
        state.r[8] = index;
        state.r[24] = trace;
        state.r[25] = 2;
        bool active = cases[i].final_index != UINT32_MAX;
        ok = compare(state, CA(0x80022f84), CD_PLAY_TRACK, threshold) &&
             MEM_R32(index) == cases[i].final_index && MEM_R32(CA(0x80024c38)) == 0 &&
             MEM_R32(CA(0x80024aa0)) == 100u + active &&
             MEM_R32(trace + 12) == (cases[i].track > 7 ? cases[i].track : UINT32_MAX);
        if (active)
            ok = ok && MEM_R32(trace) == 3 && MEM_R32(trace + 8) == 0 &&
                 MEM_R32(trace + 4) == CA(0x80027254) + 4 * cases[i].selected &&
                 MEM_R32(playlist + 4 * cases[i].final_index) == cases[i].selected;
        else
            ok = ok && MEM_R32(trace) == UINT32_MAX;
    }
    saved.loading = true;
    cpu_serialize(&saved);
    free(saved.buf);
    nc_set_module(module);
    return ok && !saved.error;
}

static bool check_read_track_positions(void) {
    const u32 table = 0x80061000, script = table + 64, trace = script + 64;
    const u32 control = CA(0x80020210), callback = CA(0x800198ec);
    const struct {
        u8 first, last, debug;
        unsigned fail_at, requests, positions, result, prints;
    } cases[] = {
        {0x09, 0x11, 2, 0, 5, 4, 3, 5}, /* across the BCD tens boundary */
        {0x12, 0x12, 0, 0, 3, 2, 1, 0}, {0x12, 0x11, 2, 0, 2, 1, 0, 2}, /* lead-out only */
        {0x09, 0x11, 1, 1, 1, 0, 0, 1}, {0x09, 0x11, 0, 2, 2, 0, 0, 0},
        {0x09, 0x11, 2, 4, 4, 2, 0, 2}, /* retain earlier positions on failure */
    };
    StateIO saved = {0};
    cpu_serialize(&saved);
    NcModule module = nc_active_module();
    nc_set_module(NC_MOD_NONE);
    /* CdControlB records command and track, copies the scripted reply to a2,
     * and returns zero when the reply cursor matches the failure address. */
    const u32 commands[] = {
        0x8d020000, 0x93a30010, 0xacc20000, 0xad440000, 0xad430004,
        0x254a0008, 0x01091026, 0x0002102b, 0x03e00008, 0x25080004,
    };
    for (unsigned i = 0; i < sizeof commands / sizeof commands[0]; i++)
        MEM_W32(control + i * 4, commands[i]);
    MEM_W32(CA(0x80019a60), 0x03e00008);
    MEM_W32(CA(0x80019a64), 0x256b0001); /* count debug messages */
    bool ok = !saved.error;
    const unsigned count = sizeof cases / sizeof cases[0];
    for (unsigned k = 0; ok && k < count * 40; k++) {
        const unsigned i = k % count;
        const int budget = k < count ? 4096 : (int)(k / count);
        memset(nc_fast_ptr(table), 0xa5, 32);
        MEM_W32(script, (u32)cases[i].first << 8 | (u32)cases[i].last << 16);
        for (unsigned j = 1; j < 5; j++)
            MEM_W32(script + 4 * j, (0x10 + j) << 8 | (0x20 + j) << 16);
        MEM_W32(CA(0x80024768), cases[i].debug);
        MEM_W32(CA(0x8002475c), callback);
        CPUState state = arguments(1, table, 3, budget);
        state.r[8] = script;
        state.r[9] = cases[i].fail_at ? script + 4 * (cases[i].fail_at - 1) : 0;
        state.r[10] = trace;
        state.r[11] = 0;
        ok = compare(state, CA(0x800230d0), CD_PLAY_TOC, 0) && nc_cpu.r[2] == cases[i].result &&
             nc_cpu.r[11] == cases[i].prints && nc_cpu.r[10] == trace + 8 * cases[i].requests &&
             MEM_R32(CA(0x8002475c)) == callback;
        unsigned first = 10 * (cases[i].first >> 4) + (cases[i].first & 15);
        for (unsigned j = 0; ok && j < cases[i].requests; j++) {
            unsigned track = j < 2 ? 0 : first + j - 2;
            u32 parameter = j ? (track / 10) * 16 + track % 10 : 1;
            ok = MEM_R32(trace + 8 * j) == (j ? 0x14u : 0x13u) &&
                 MEM_R32(trace + 8 * j + 4) == parameter;
        }
        for (unsigned j = 0; ok && j < cases[i].positions; j++)
            ok = MEM_R32(table + 4 * j) == (0xa5002111u + j * 0x101);
        ok = ok && MEM_R32(table + 4 * cases[i].positions) == 0xa5a5a5a5;
    }
    saved.loading = true;
    cpu_serialize(&saved);
    free(saved.buf);
    nc_set_module(module);
    return ok && !saved.error;
}

#endif
