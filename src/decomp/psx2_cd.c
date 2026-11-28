/* PSX2.EXE (the game) copies of the Psy-Q libcd routines that the launcher and
 * CREDITS.EXE also link, through the shared layout-driven implementations. */

#include "decomp/psx2_cd.h"
#include "decomp/cd_file.h"
#include "decomp/cd_read_retry.h"

/* CD_sync, CD_ready, CD_cw and CD_datasync share the timeout reporting. */
static const CdWaitLayout psx2_cd_wait = {
    .deadline = 0x8008f37c,
    .command_names = 0x8008e8b0,
    .status = 0x8008eb68,
    .timeout_message = 0x80019f08,
    .report_format = 0x80019f18,
    .vsync = 0x80073fd4,
    .puts = 0x800741b8,
    .print = 0x80072c28,
    .flush = 0x8007f6f4,
    .ports = 0x8008eb50,
    .callbacks = 0x8008e88c,
    .results = 0x8008f364,
    .getintr = 0x8007e790,
    .check_callback = 0x8007436c,
    .sync_name = 0x80019f90,
    .ready_name = 0x80019f98,
    .error_message = 0x80019f34,
    .error_format = 0x80019f40,
    .unknown_message = 0x80019f5c,
    .unknown_format = 0x80019f70,
    .irq_table = 0x80019f7c,
    .writer = 0x8007f254,
    .sync = 0x8007ed08,
    .verbose_format = 0x80019fa4,
    .missing_format = 0x80019fac,
    .command_name = 0x80019fbc,
    .dma_control = 0x8008eb94,
    .dma_name = 0x8001a010,
};

bool nc_psx2_cd_sync(CPUState *c) {
    return sync_cd_command(c, &psx2_cd_wait, 0x8007ed08);
}

bool nc_psx2_cd_ready(CPUState *c) {
    return wait_cd_ready(c, &psx2_cd_wait, 0x8007ef88);
}

bool nc_psx2_cd_write_command(CPUState *c) {
    return write_cd_command(c, &psx2_cd_wait);
}

bool nc_psx2_cd_data_sync(CPUState *c) {
    static const CdWaitSite site = {0x8007fb6c, 0x8007fbbc, 0x8007fc0c, 0x8007fc14, 17, 16, true};
    return sync_cd_dma(c, &psx2_cd_wait, &site);
}

static const CdReadRetryLayout psx2_read_retry = {
    .entry = 0x80080a50,
    .state = 0x8008eba4,
    .set_sync = 0x8007e1a8,
    .set_ready = 0x8007e1c0,
    .status = 0x8007e01c,
    .vsync = 0x80073fd4,
    .lid_message = 0x8001a220,
    .puts = 0x800741b8,
    .fast = 0x8007e310,
    .retry_message = 0x8001a238,
    .control = 0x8007e1d8,
    .last_pos = 0x8007e04c,
    .flush = 0x8007e0c8,
    .mode = 0x8007e02c,
    .pos_to_int = 0x8007e710,
    .callback = 0x8008082c,
    .get_sector = 0x8007e5a4,
    .mismatch_message = 0x8001a208,
};

bool nc_psx2_cd_read_callback(CPUState *c) {
    return handle_cd_read(c, &psx2_read_retry);
}

bool nc_psx2_cd_read_retry(CPUState *c) {
    return cd_read_retry(c, &psx2_read_retry);
}

static const CdFileLayout psx2_cd_file = {
    .search_file = 0x8007fe60,
    .load_paths = 0x80080164,
    .search_directory = 0x80080440,
    .cache_directory = 0x800804e8,
    .printf = 0x80072c28,
    .int_to_pos = 0x8007e60c,
    .names_equal = 0x80080140,
    .read_sectors = 0x8008078c,
    .copy_identifier = 0x800807f8,
    .strcmp = 0x80072a58,
    .compare_bytes = 0x80072b30,
    .debug = 0x8008e898,
    .media_count = 0x8008e8a4,
    .loaded_media = 0x8008eb9c,
    .cached_directory = 0x8008eb98,
    .files = 0x8008f388,
    .paths = 0x8008f988,
    .sector = 0x80090f88,
    .depth_message = 0x8001a01c,
    .parent_message = 0x8001a038,
    .cache_message = 0x8001a050,
    .search_message = 0x8001a06c,
    .found_message = 0x8001a08c,
    .missing_message = 0x8001a098,
    .volume_error = 0x8001a0a8,
    .iso_id = 0x8001a0d4,
    .iso_error = 0x8001a0dc,
    .path_error = 0x8001a10c,
    .path_start = 0x8001a130,
    .path_entry = 0x8001a150,
    .path_count = 0x8001a164,
    .directory_error = 0x8001a188,
    .directory_start = 0x8001a1a8,
    .dot = 0x8001a1c4,
    .dot_dot = 0x8001a1c8,
    .directory_entry = 0x8001a1cc,
    .directory_count = 0x8001a1e8,
};

bool nc_psx2_cd_search_file(CPUState *c) {
    return cd_search_file(c, &psx2_cd_file);
}

bool nc_psx2_cd_load_paths(CPUState *c) {
    return cd_load_paths(c, &psx2_cd_file);
}

bool nc_psx2_cd_search_directory(CPUState *c) {
    return cd_search_directory(c, &psx2_cd_file);
}

bool nc_psx2_cd_cache_directory(CPUState *c) {
    return cd_cache_directory(c, &psx2_cd_file);
}
