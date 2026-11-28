/* The FMV players' copies of the Psy-Q libcd routines PSX.EXE, CREDITS.EXE and the
 * launcher also link, through the shared layout-driven implementations. The code is
 * instruction for instruction the same as PSX.EXE's; only the addresses differ. */

#include "decomp/stream_cd.h"
#include "decomp/cd_command.h"
#include "decomp/cd_file.h"
#include "decomp/cd_wait.h"

typedef struct {
    CdWaitLayout wait;
    CdFileLayout file;
    u32 sync, ready, data_sync;
} StreamCdLayout;

static const StreamCdLayout stream1_cd = {
    .wait =
        {
            .deadline = 0x8003ad50,
            .command_names = 0x8003a70c,
            .status = 0x8003a9c4,
            .timeout_message = 0x80018ab8,
            .report_format = 0x80018ac8,
            .vsync = 0x8001b0bc,
            .puts = 0x8001b2a0,
            .print = 0x8001a6c8,
            .flush = 0x8002493c,
            .ports = 0x8003a9ac,
            .callbacks = 0x8003a6e8,
            .results = 0x8003ad38,
            .getintr = 0x800239d8,
            .check_callback = 0x8001b454,
            .sync_name = 0x80018b40,
            .ready_name = 0x80018b48,
            .error_message = 0x80018ae4,
            .error_format = 0x80018af0,
            .unknown_message = 0x80018b0c,
            .unknown_format = 0x80018b20,
            .irq_table = 0x80018b2c,
            .writer = 0x8002449c,
            .sync = 0x80023f50,
            .verbose_format = 0x80018b54,
            .missing_format = 0x80018b5c,
            .command_name = 0x80018b6c,
            .dma_control = 0x8003a9f0,
            .dma_name = 0x80018bc0,
        },
    .file =
        {
            .search_file = 0x800250a8,
            .load_paths = 0x800253ac,
            .search_directory = 0x80025688,
            .cache_directory = 0x80025730,
            .printf = 0x8001a6c8,
            .int_to_pos = 0x80023854,
            .names_equal = 0x80025388,
            .read_sectors = 0x800259d4,
            .copy_identifier = 0x80025a40,
            .strcmp = 0x80025a74,
            .compare_bytes = 0x80025ad8,
            .debug = 0x8003a6f4,
            .media_count = 0x8003a700,
            .loaded_media = 0x8003a9f8,
            .cached_directory = 0x8003a9f4,
            .files = 0x8003ad5c,
            .paths = 0x8003b35c,
            .sector = 0x8003c95c,
            .depth_message = 0x80018bcc,
            .parent_message = 0x80018be8,
            .cache_message = 0x80018c00,
            .search_message = 0x80018c1c,
            .found_message = 0x80018c3c,
            .missing_message = 0x80018c48,
            .volume_error = 0x80018c58,
            .iso_id = 0x80018c84,
            .iso_error = 0x80018c8c,
            .path_error = 0x80018cbc,
            .path_start = 0x80018ce0,
            .path_entry = 0x80018d00,
            .path_count = 0x80018d14,
            .directory_error = 0x80018d38,
            .directory_start = 0x80018d58,
            .dot = 0x80018d74,
            .dot_dot = 0x80018d78,
            .directory_entry = 0x80018d7c,
            .directory_count = 0x80018d98,
        },
    .sync = 0x80023f50,
    .ready = 0x800241d0,
    .data_sync = 0x80024d4c,
};

/* STREAM2.EXE and STREAM3.EXE: code 0x28 bytes below STREAM1.EXE's, strings 0x14
 * below, data 0x28 below. */
static const StreamCdLayout stream23_cd = {
    .wait =
        {
            .deadline = 0x8003ad28,
            .command_names = 0x8003a6e4,
            .status = 0x8003a99c,
            .timeout_message = 0x80018aa4,
            .report_format = 0x80018ab4,
            .vsync = 0x8001b094,
            .puts = 0x8001b278,
            .print = 0x8001a6a0,
            .flush = 0x80024914,
            .ports = 0x8003a984,
            .callbacks = 0x8003a6c0,
            .results = 0x8003ad10,
            .getintr = 0x800239b0,
            .check_callback = 0x8001b42c,
            .sync_name = 0x80018b2c,
            .ready_name = 0x80018b34,
            .error_message = 0x80018ad0,
            .error_format = 0x80018adc,
            .unknown_message = 0x80018af8,
            .unknown_format = 0x80018b0c,
            .irq_table = 0x80018b18,
            .writer = 0x80024474,
            .sync = 0x80023f28,
            .verbose_format = 0x80018b40,
            .missing_format = 0x80018b48,
            .command_name = 0x80018b58,
            .dma_control = 0x8003a9c8,
            .dma_name = 0x80018bac,
        },
    .file =
        {
            .search_file = 0x80025080,
            .load_paths = 0x80025384,
            .search_directory = 0x80025660,
            .cache_directory = 0x80025708,
            .printf = 0x8001a6a0,
            .int_to_pos = 0x8002382c,
            .names_equal = 0x80025360,
            .read_sectors = 0x800259ac,
            .copy_identifier = 0x80025a18,
            .strcmp = 0x80025a4c,
            .compare_bytes = 0x80025ab0,
            .debug = 0x8003a6cc,
            .media_count = 0x8003a6d8,
            .loaded_media = 0x8003a9d0,
            .cached_directory = 0x8003a9cc,
            .files = 0x8003ad34,
            .paths = 0x8003b334,
            .sector = 0x8003c934,
            .depth_message = 0x80018bb8,
            .parent_message = 0x80018bd4,
            .cache_message = 0x80018bec,
            .search_message = 0x80018c08,
            .found_message = 0x80018c28,
            .missing_message = 0x80018c34,
            .volume_error = 0x80018c44,
            .iso_id = 0x80018c70,
            .iso_error = 0x80018c78,
            .path_error = 0x80018ca8,
            .path_start = 0x80018ccc,
            .path_entry = 0x80018cec,
            .path_count = 0x80018d00,
            .directory_error = 0x80018d24,
            .directory_start = 0x80018d44,
            .dot = 0x80018d60,
            .dot_dot = 0x80018d64,
            .directory_entry = 0x80018d68,
            .directory_count = 0x80018d84,
        },
    .sync = 0x80023f28,
    .ready = 0x800241a8,
    .data_sync = 0x80024d24,
};

static const StreamCdLayout *stream_cd(unsigned stream) {
    return stream == 1 ? &stream1_cd : &stream23_cd;
}

bool nc_stream_cd_sync(CPUState *c, unsigned stream) {
    const StreamCdLayout *layout = stream_cd(stream);
    return sync_cd_command(c, &layout->wait, layout->sync);
}

bool nc_stream_cd_ready(CPUState *c, unsigned stream) {
    const StreamCdLayout *layout = stream_cd(stream);
    return wait_cd_ready(c, &layout->wait, layout->ready);
}

bool nc_stream_cd_write_command(CPUState *c, unsigned stream) {
    return write_cd_command(c, &stream_cd(stream)->wait);
}

bool nc_stream_cd_data_sync(CPUState *c, unsigned stream) {
    const StreamCdLayout *layout = stream_cd(stream);
    const u32 entry = layout->data_sync;
    const CdWaitSite site = {entry + 0x68, entry + 0xb8, entry + 0x108, entry + 0x110,
                             17,           16,           true};
    return sync_cd_dma(c, &layout->wait, &site);
}

bool nc_stream_cd_search_file(CPUState *c, unsigned stream) {
    return cd_search_file(c, &stream_cd(stream)->file);
}

bool nc_stream_cd_load_paths(CPUState *c, unsigned stream) {
    return cd_load_paths(c, &stream_cd(stream)->file);
}

bool nc_stream_cd_search_directory(CPUState *c, unsigned stream) {
    return cd_search_directory(c, &stream_cd(stream)->file);
}

bool nc_stream_cd_cache_directory(CPUState *c, unsigned stream) {
    return cd_cache_directory(c, &stream_cd(stream)->file);
}
