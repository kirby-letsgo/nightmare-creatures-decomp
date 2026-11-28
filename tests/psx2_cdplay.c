/* PSX2.EXE's CD audio playlist routines (src/decomp/psx2_cdplay.c).
 * Without arguments: budget declines leave the machine untouched.
 * With the disc: the shared tests/cd_play.h checks against the original instructions. */
#include "decomp/psx2_cdplay.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/savestate.h"
#include <stdio.h>
#include <stdlib.h>

/* PSX2.EXE's address for a CREDITS.EXE address used by the checks. Inside each region the two
 * executables differ by a constant; the callees are listed. */
static u32 psx2_address(u32 address) {
    static const struct {
        u32 start, end;
        s32 delta;
    } regions[] = {
        {0x80018bd4, 0x80018c90, 0x1678},  /* diagnostics */
        {0x80022ccc, 0x800232f4, 0x5e148}, /* CdPlay, cbdataready, play, CdGetToc, CdGetToc2 */
        {0x8002475c, 0x80024c40, 0x6a130}, /* libcd data and the playlist */
        {0x80027254, 0x800273e8, 0x6a534}, /* track positions and count */
    };
    static const u32 others[][2] = {
        {0x80019a60, 0x80072c28},                           /* printf */
        {0x80019a64, 0x80072c2c}, {0x8001a454, 0x80073fd4}, /* VSync */
        {0x8001ff08, 0x8007e134},                           /* CdIntstr */
        {0x8001ff3c, 0x8007e168},                           /* CdSync */
        {0x8001ff7c, 0x8007e1a8},                           /* CdSyncCallback */
        {0x8001ff94, 0x8007e1c0},                           /* CdReadyCallback */
        {0x8001ffac, 0x8007e1d8},                           /* CdControl */
        {0x800200e4, 0x8007e310},                           /* CdControlF */
        {0x80020210, 0x8007e43c},                           /* CdControlB */
        {0x80023400, 0x80088aa4},                           /* VSync counters */
        {0x80023404, 0x80088aa8}, {0x800244d4, 0x80089b78},
    };
    for (unsigned i = 0; i < sizeof regions / sizeof regions[0]; i++)
        if (address >= regions[i].start && address < regions[i].end)
            return address + (u32)regions[i].delta;
    for (unsigned i = 0; i < sizeof others / sizeof others[0]; i++)
        if (address == others[i][0])
            return others[i][1];
    return address; /* arbitrary values */
}

#define CA(address) psx2_address(address)
#define CD_PLAY_CONTROL nc_psx2_cd_play
#define CD_PLAY_READY nc_psx2_cd_audio_ready
#define CD_PLAY_TRACK nc_psx2_cd_play_track
#define CD_PLAY_TOC nc_psx2_cd_read_toc
#include "cd_play.h"

static const struct {
    const char *name;
    bool (*routine)(CPUState *);
    int threshold; /* the largest budget the routine declines */
} routines[] = {
    {"CdPlay", nc_psx2_cd_play, 10},
    {"cbdataready", nc_psx2_cd_audio_ready, 7},
    {"play", nc_psx2_cd_play_track, 11 * NC_INSN_CYCLES + 2 * NC_LOAD_CYCLES},
    {"CdGetToc2", nc_psx2_cd_read_toc, 11},
};

static bool check_declines(void) {
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++)
        for (int budget = -1; budget <= routines[i].threshold; budget++) {
            StateIO before = {0}, after = {0};
            nc_cpu = arguments(3, 0x80061000, 2, budget);
            cpu_serialize(&before);
            bool ran = routines[i].routine(&nc_cpu);
            cpu_serialize(&after);
            bool ok = !ran && !before.error && !after.error && before.len == after.len &&
                      !memcmp(before.buf, after.buf, before.len);
            free(before.buf);
            free(after.buf);
            if (!ok) {
                fprintf(stderr, "%s ran or changed state with budget %d\n", routines[i].name,
                        budget);
                return false;
            }
        }
    return true;
}

#define CHECK(call) (call || (fprintf(stderr, "failed: %s\n", #call), false))

int main(int argc, char **argv) {
    if (argc == 1)
        return check_declines() ? 0 : 1;
    if (argc != 2)
        return 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    ExecInfo exe;
    if (!disc_open(argv[1]) || !exe_load("cdrom:\\PSX2.EXE;1", &exe))
        return 1;
    bool pass = CHECK(check_declines());
    pass = pass && CHECK(check_cd_playback_control());
    pass = pass && CHECK(check_cd_audio_ready());
    pass = pass && CHECK(check_cd_play_track());
    pass = pass && CHECK(check_read_track_positions());
    disc_close();
    printf("psx2_cdplay: %s\n", pass ? "ok" : "FAILED");
    return pass ? 0 : 1;
}
