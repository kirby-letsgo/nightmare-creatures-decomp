#include "decomp/stream_cd.h"
#include "cd_dma_wait.h"
#include "cd_events.h"
#include "cd_file.h"
#include "port/bios.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/hw/hw.h"

#include <stdio.h>

/* STREAM1/2/3.EXE addresses of the libcd objects PSX.EXE also links (tests/psx_cd.c).
 * Index 0 is STREAM1.EXE, index 1 STREAM2.EXE and STREAM3.EXE. */
static const CdEventFixture stream_events[2] = {
    {
        .vsync = 0x8001b0bc,
        .check_callback = 0x8001b454,
        .getintr = 0x800239d8,
        .puts = 0x8001b2a0,
        .print = 0x8001a6c8,
        .flush = 0x8002493c,
        .ports = 0x8003a9ac,
        .callbacks = 0x8003a6e8,
        .results = 0x8003ad38,
        .deadline = 0x8003ad50,
        .status = 0x8003a9c4,
        .ready = 0x800241d0,
        .sync = 0x80023f50,
        .writer = 0x8002449c,
    },
    {
        .vsync = 0x8001b094,
        .check_callback = 0x8001b42c,
        .getintr = 0x800239b0,
        .puts = 0x8001b278,
        .print = 0x8001a6a0,
        .flush = 0x80024914,
        .ports = 0x8003a984,
        .callbacks = 0x8003a6c0,
        .results = 0x8003ad10,
        .deadline = 0x8003ad28,
        .status = 0x8003a99c,
        .ready = 0x800241a8,
        .sync = 0x80023f28,
        .writer = 0x80024474,
    },
};

static const CdDmaWaitFixture stream_dma_wait[2] = {
    {0x80024d4c, 0x8001b0bc, 0x8001b2a0, 0x8001a6c8, 0x8002493c, 0x8003a9f0, 0x8003a70c, 0x8003a9c4,
     0x8003ad50, 0x80018bc0},
    {0x80024d24, 0x8001b094, 0x8001b278, 0x8001a6a0, 0x80024914, 0x8003a9c8, 0x8003a6e4, 0x8003a99c,
     0x8003ad28, 0x80018bac},
};

static const CdFileFixture stream_file[2] = {
    {
        .search_file = 0x800250a8,
        .load_paths = 0x800253ac,
        .search_directory = 0x80025688,
        .cache_directory = 0x80025730,
        .printf = 0x8001a6c8,
        .read_sectors = 0x800259d4,
        .debug = 0x8003a6f4,
        .media_count = 0x8003a700,
        .loaded_media = 0x8003a9f8,
        .cached_directory = 0x8003a9f4,
        .files = 0x8003ad5c,
        .paths = 0x8003b35c,
        .sector = 0x8003c95c,
    },
    {
        .search_file = 0x80025080,
        .load_paths = 0x80025384,
        .search_directory = 0x80025660,
        .cache_directory = 0x80025708,
        .printf = 0x8001a6a0,
        .read_sectors = 0x800259ac,
        .debug = 0x8003a6cc,
        .media_count = 0x8003a6d8,
        .loaded_media = 0x8003a9d0,
        .cached_directory = 0x8003a9cc,
        .files = 0x8003ad34,
        .paths = 0x8003b334,
        .sector = 0x8003c934,
    },
};

/* The player the wrappers below run as, 1 to 3. */
static unsigned stream = 1;

#define STREAM_ROUTINE(name)                                                                       \
    static bool run_##name(CPUState *c) {                                                          \
        return nc_stream_##name(c, stream);                                                        \
    }
STREAM_ROUTINE(cd_sync)
STREAM_ROUTINE(cd_ready)
STREAM_ROUTINE(cd_write_command)
STREAM_ROUTINE(cd_data_sync)
STREAM_ROUTINE(cd_search_file)
STREAM_ROUTINE(cd_load_paths)
STREAM_ROUTINE(cd_search_directory)
STREAM_ROUTINE(cd_cache_directory)
#undef STREAM_ROUTINE

static const struct {
    const char *name;
    bool (*routine)(CPUState *);
    int threshold; /* largest budget the routine declines */
} routines[] = {
    {"CD_sync", run_cd_sync, 11},
    {"CD_ready", run_cd_ready, 12},
    {"CD_cw", run_cd_write_command, 1},
    {"CD_datasync", run_cd_data_sync, 9},
    {"CdSearchFile", run_cd_search_file, 1},
    {"CD_newmedia", run_cd_load_paths, 12},
    {"CD_searchdir", run_cd_search_directory, 13},
    {"CD_cachefile", run_cd_cache_directory, 12 + NC_LOAD_CYCLES},
};

/* Without the disc: a budget too small for the first block leaves the machine
 * untouched, so the dispatcher can interpret the routine instead. */
static bool check_declines(void) {
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++)
        for (int budget = -1; budget <= routines[i].threshold; budget++) {
            StateIO before = {0}, after = {0};
            nc_cpu = arguments(0x80061000, 0x80062000, 3, budget);
            cpu_serialize(&before);
            bool ran = routines[i].routine(&nc_cpu);
            cpu_serialize(&after);
            bool ok = !ran && !before.error && !after.error && before.len == after.len &&
                      !memcmp(before.buf, after.buf, before.len);
            free(before.buf);
            free(after.buf);
            if (!ok) {
                fprintf(stderr, "STREAM%u %s ran or changed state with budget %d\n", stream,
                        routines[i].name, budget);
                return false;
            }
        }
    return true;
}

static bool check_all_declines(void) {
    for (stream = 1; stream <= 3; stream++)
        if (!check_declines())
            return false;
    return true;
}

int main(int argc, char **argv) {
    if (argc == 1)
        return check_all_declines() ? 0 : 1;
    if (argc != 2)
        return 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    if (!disc_open(argv[1]))
        return 1;
    bool pass = true;
    for (stream = 1; stream <= 3; stream++) {
        char path[32];
        snprintf(path, sizeof path, "cdrom:\\STREAM%u.EXE;1", stream);
        ExecInfo exe;
        if (!exe_load(path, &exe))
            return 1;
        const unsigned layout = stream == 1 ? 0 : 1;
#define CHECK(name, test)                                                                          \
    do {                                                                                           \
        if (!(test)) {                                                                             \
            fprintf(stderr, "STREAM%u %s failed\n", stream, name);                                 \
            pass = false;                                                                          \
        }                                                                                          \
    } while (0)
        CHECK("CD_sync", check_cd_command_sync(&stream_events[layout], run_cd_sync));
        CHECK("CD_ready", check_cd_ready_driver(&stream_events[layout], run_cd_ready));
        CHECK("CD_cw", check_write_cd_command(&stream_events[layout], run_cd_write_command));
        CHECK("CD_datasync", compare_cd_dma_wait(run_cd_data_sync, &stream_dma_wait[layout]));
        CHECK("CD_newmedia", check_cd_path_table(&stream_file[layout], run_cd_load_paths));
        CHECK("CdSearchFile", check_cd_search_file(&stream_file[layout], run_cd_search_file));
        CHECK("CD_cachefile", check_directory_cache(&stream_file[layout], run_cd_cache_directory));
        CHECK("CD_searchdir",
              check_cd_search_directory(&stream_file[layout], run_cd_search_directory));
        CHECK("declines", check_declines());
#undef CHECK
    }
    disc_close();
    printf("stream_cd: %s\n", pass ? "ok" : "FAILED");
    return pass ? 0 : 1;
}
