#include "decomp/psx2_cd.h"
#include "cd_dma_wait.h"
#include "cd_events.h"
#include "cd_file.h"
#include "cd_read.h"
#include "port/bios.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/hw/hw.h"

#include <stdio.h>

/* PSX2.EXE addresses of the same libcd objects CREDITS.EXE links (tests/credits_sdk.c). */
static const CdEventFixture psx2_events = {
    .vsync = 0x80073fd4,
    .check_callback = 0x8007436c,
    .getintr = 0x8007e790,
    .puts = 0x800741b8,
    .print = 0x80072c28,
    .flush = 0x8007f6f4,
    .ports = 0x8008eb50,
    .callbacks = 0x8008e88c,
    .results = 0x8008f364,
    .deadline = 0x8008f37c,
    .status = 0x8008eb68,
    .ready = 0x8007ef88,
    .sync = 0x8007ed08,
    .writer = 0x8007f254,
};

static const CdRetryFixture psx2_retry = {
    0x80080a50, 0x8008eba4, 0x8008082c, 0x8007e1d8, 0x8007e310, 0x800741b8, 0x8007e0c8, 0x8001a220,
    0x8001a238, 0x80088aa4, 0x80089b78, 0x8008e88c, 0x8007e5a4, 0x8001a208, 0x80073fd4,
};

static const CdDmaWaitFixture psx2_dma_wait = {
    0x8007fb04, 0x80073fd4, 0x800741b8, 0x80072c28, 0x8007f6f4,
    0x8008eb94, 0x8008e8b0, 0x8008eb68, 0x8008f37c, 0x8001a010,
};

static const CdFileFixture psx2_file = {
    .search_file = 0x8007fe60,
    .load_paths = 0x80080164,
    .search_directory = 0x80080440,
    .cache_directory = 0x800804e8,
    .printf = 0x80072c28,
    .read_sectors = 0x8008078c,
    .debug = 0x8008e898,
    .media_count = 0x8008e8a4,
    .loaded_media = 0x8008eb9c,
    .cached_directory = 0x8008eb98,
    .files = 0x8008f388,
    .paths = 0x8008f988,
    .sector = 0x80090f88,
};

static const struct {
    const char *name;
    bool (*routine)(CPUState *);
    int threshold; /* largest budget the routine declines */
} routines[] = {
    {"CD_sync", nc_psx2_cd_sync, 11},
    {"CD_ready", nc_psx2_cd_ready, 12},
    {"CD_cw", nc_psx2_cd_write_command, 1},
    {"CD_datasync", nc_psx2_cd_data_sync, 9},
    {"cb_read", nc_psx2_cd_read_callback, 8},
    {"cd_read_retry", nc_psx2_cd_read_retry, 7},
    {"CdSearchFile", nc_psx2_cd_search_file, 1},
    {"CD_newmedia", nc_psx2_cd_load_paths, 12},
    {"CD_searchdir", nc_psx2_cd_search_directory, 13},
    {"CD_cachefile", nc_psx2_cd_cache_directory, 12 + NC_LOAD_CYCLES},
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
                fprintf(stderr, "%s ran or changed state with budget %d\n", routines[i].name,
                        budget);
                return false;
            }
        }
    return true;
}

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
    bool pass = true;
#define CHECK(name, test)                                                                          \
    do {                                                                                           \
        if (!(test)) {                                                                             \
            fprintf(stderr, "%s failed\n", name);                                                  \
            pass = false;                                                                          \
        }                                                                                          \
    } while (0)
    CHECK("CD_sync", check_cd_command_sync(&psx2_events, nc_psx2_cd_sync));
    CHECK("CD_ready", check_cd_ready_driver(&psx2_events, nc_psx2_cd_ready));
    CHECK("CD_cw", check_write_cd_command(&psx2_events, nc_psx2_cd_write_command));
    CHECK("CD_datasync", compare_cd_dma_wait(nc_psx2_cd_data_sync, &psx2_dma_wait));
    CHECK("cd_read_retry", compare_cd_read_retry(&psx2_retry, nc_psx2_cd_read_retry));
    CHECK("cb_read", compare_sector_ready(&psx2_retry, nc_psx2_cd_read_callback));
    CHECK("CD_newmedia", check_cd_path_table(&psx2_file, nc_psx2_cd_load_paths));
    CHECK("CdSearchFile", check_cd_search_file(&psx2_file, nc_psx2_cd_search_file));
    CHECK("CD_cachefile", check_directory_cache(&psx2_file, nc_psx2_cd_cache_directory));
    CHECK("CD_searchdir", check_cd_search_directory(&psx2_file, nc_psx2_cd_search_directory));
    CHECK("declines", check_declines());
#undef CHECK
    printf("psx2_cd: %s\n", pass ? "ok" : "FAILED");
    return pass ? 0 : 1;
}
