#include "decomp/stream_gpu.h"
#include "decomp/sdk_gpu.h"
#include "decomp/spu_common_attr.h"

/* The same libgpu as CREDITS.EXE. STREAM2/3 link it 0x28 bytes before STREAM1, with
 * their strings 0x14 bytes before. */
static const NcGpuLayout stream_gpu[3] = {
    {
        .strings = 0x800183d0,
        .code = 0x8001c07c,
        .data = 0x80028368,
        .bss = 0x8003abe0,
        .queue = 0x8003d244,
        .memcpy = 0x8001a54c,
        .printf = 0x8001a6c8,
        .vsync = 0x8001b0bc,
        .reset_callback = 0x8001b300,
        .dma_callback = 0x8001b360,
        .set_intr_mask = 0x8001b47c,
    },
    {
        .strings = 0x800183bc,
        .code = 0x8001c054,
        .data = 0x80028340,
        .bss = 0x8003abb8,
        .queue = 0x8003d21c,
        .memcpy = 0x8001a524,
        .printf = 0x8001a6a0,
        .vsync = 0x8001b094,
        .reset_callback = 0x8001b2d8,
        .dma_callback = 0x8001b338,
        .set_intr_mask = 0x8001b454,
    },
    {
        .strings = 0x800183bc,
        .code = 0x8001c054,
        .data = 0x80028340,
        .bss = 0x8003abb8,
        .queue = 0x8003d21c,
        .memcpy = 0x8001a524,
        .printf = 0x8001a6a0,
        .vsync = 0x8001b094,
        .reset_callback = 0x8001b2d8,
        .dma_callback = 0x8001b338,
        .set_intr_mask = 0x8001b454,
    },
};

static const SpuCommonAttrLayout stream_spu[3] = {
    {.entry = 0x800221dc, .jump_table = 0x800188d4, .registers = 0x8003a5f4},
    {.entry = 0x800221b4, .jump_table = 0x800188c0, .registers = 0x8003a5cc},
    {.entry = 0x800221b4, .jump_table = 0x800188c0, .registers = 0x8003a5cc},
};

bool nc_stream_clear_otag(CPUState *c, unsigned stream) {
    return sdk_gpu_clear_otag(c, &stream_gpu[stream]);
}

bool nc_stream_clear_otag_reverse(CPUState *c, unsigned stream) {
    return sdk_gpu_clear_otag_reverse(c, &stream_gpu[stream]);
}

bool nc_stream_set_display_mask(CPUState *c, unsigned stream) {
    return sdk_gpu_set_display_mask(c, &stream_gpu[stream]);
}

bool nc_stream_set_graph_queue(CPUState *c, unsigned stream) {
    return sdk_gpu_set_graph_queue(c, &stream_gpu[stream]);
}

bool nc_stream_move_image(CPUState *c, unsigned stream) {
    return sdk_gpu_move_image(c, &stream_gpu[stream]);
}

bool nc_stream_set_spu_common_attributes(CPUState *c, unsigned stream) {
    return spu_set_common_attr(c, &stream_spu[stream]);
}
