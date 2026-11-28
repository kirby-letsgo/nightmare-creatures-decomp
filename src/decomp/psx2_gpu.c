#include "decomp/psx2_gpu.h"
#include "decomp/sdk_gpu.h"

/* PSX2.EXE (the game) links the same libgpu as CREDITS.EXE: its code 0x59b70 bytes later,
 * its diagnostics 0x1500 bytes later and its data, clear packet and queue further out. */
static const NcGpuLayout psx2_gpu = {
    .strings = 0x800198a8,
    .code = 0x80074f84,
    .data = 0x80089bf4,
    .bss = 0x8008f20c,
    .queue = 0x800d5e30,
    .memcpy = 0x800728dc,
    .printf = 0x80072c28,
    .vsync = 0x80073fd4,
    .reset_callback = 0x80074218,
    .dma_callback = 0x80074278,
    .set_intr_mask = 0x80074394,
};

bool nc_psx2_draw_tpage(CPUState *c) {
    return sdk_gpu_draw_tpage(c, &psx2_gpu);
}

bool nc_psx2_draw_area_packet(CPUState *c) {
    return sdk_gpu_draw_area_packet(c, &psx2_gpu);
}

bool nc_psx2_sync_gpu_queue(CPUState *c) {
    return sdk_gpu_sync_gpu_queue(c, &psx2_gpu);
}

bool nc_psx2_clear_gpu_rectangle(CPUState *c) {
    return sdk_gpu_clear_gpu_rectangle(c, &psx2_gpu);
}

bool nc_psx2_upload_gpu_image(CPUState *c) {
    return sdk_gpu_upload_gpu_image(c, &psx2_gpu);
}

bool nc_psx2_read_gpu_image(CPUState *c) {
    return sdk_gpu_read_gpu_image(c, &psx2_gpu);
}

bool nc_psx2_reset_gpu_driver(CPUState *c) {
    return sdk_gpu_reset_gpu_driver(c, &psx2_gpu);
}

bool nc_psx2_check_queue_alarm(CPUState *c) {
    return sdk_gpu_check_queue_alarm(c, &psx2_gpu);
}

bool nc_psx2_execute_gpu_queue(CPUState *c) {
    return sdk_gpu_execute_gpu_queue(c, &psx2_gpu);
}

bool nc_psx2_submit_gpu_command(CPUState *c) {
    return sdk_gpu_submit_gpu_command(c, &psx2_gpu);
}

bool nc_psx2_draw_offset_packet(CPUState *c) {
    return sdk_gpu_draw_offset_packet(c, &psx2_gpu);
}

bool nc_psx2_set_draw_env(CPUState *c) {
    return sdk_gpu_set_draw_env(c, &psx2_gpu);
}

bool nc_psx2_draw_mode_packet(CPUState *c) {
    return sdk_gpu_draw_mode_packet(c, &psx2_gpu);
}

bool nc_psx2_dump_texture_page(CPUState *c) {
    return sdk_gpu_dump_texture_page(c, &psx2_gpu);
}

bool nc_psx2_dump_draw(CPUState *c) {
    return sdk_gpu_dump_draw(c, &psx2_gpu);
}

bool nc_psx2_dump_display(CPUState *c) {
    return sdk_gpu_dump_display(c, &psx2_gpu);
}

bool nc_psx2_check_rect(CPUState *c) {
    return sdk_gpu_check_rect(c, &psx2_gpu);
}

bool nc_psx2_clear_image(CPUState *c) {
    return sdk_gpu_clear_image(c, &psx2_gpu);
}

bool nc_psx2_clear_image2(CPUState *c) {
    return sdk_gpu_clear_image2(c, &psx2_gpu);
}

bool nc_psx2_load_image(CPUState *c) {
    return sdk_gpu_load_image(c, &psx2_gpu);
}

bool nc_psx2_store_image(CPUState *c) {
    return sdk_gpu_store_image(c, &psx2_gpu);
}

bool nc_psx2_put_display_env(CPUState *c) {
    return sdk_gpu_put_display_env(c, &psx2_gpu);
}

bool nc_psx2_put_draw_env(CPUState *c) {
    return sdk_gpu_put_draw_env(c, &psx2_gpu);
}

bool nc_psx2_draw_otag_env(CPUState *c) {
    return sdk_gpu_draw_otag_env(c, &psx2_gpu);
}

bool nc_psx2_draw_otag(CPUState *c) {
    return sdk_gpu_draw_otag(c, &psx2_gpu);
}

bool nc_psx2_draw_sync(CPUState *c) {
    return sdk_gpu_draw_sync(c, &psx2_gpu);
}

bool nc_psx2_reset_graph(CPUState *c) {
    return sdk_gpu_reset_graph(c, &psx2_gpu);
}

bool nc_psx2_set_graph_reverse(CPUState *c) {
    return sdk_gpu_set_graph_reverse(c, &psx2_gpu);
}

bool nc_psx2_texture_page(CPUState *c) {
    return sdk_gpu_texture_page(c, &psx2_gpu);
}

bool nc_psx2_default_draw(CPUState *c) {
    return sdk_gpu_default_draw(c, &psx2_gpu);
}

bool nc_psx2_draw_sync_callback(CPUState *c) {
    return sdk_gpu_draw_sync_callback(c, &psx2_gpu);
}

bool nc_psx2_set_graph_queue(CPUState *c) {
    return sdk_gpu_set_graph_queue(c, &psx2_gpu);
}

bool nc_psx2_set_display_mask(CPUState *c) {
    return sdk_gpu_set_display_mask(c, &psx2_gpu);
}

bool nc_psx2_move_image(CPUState *c) {
    return sdk_gpu_move_image(c, &psx2_gpu);
}

bool nc_psx2_clear_otag(CPUState *c) {
    return sdk_gpu_clear_otag(c, &psx2_gpu);
}

bool nc_psx2_clear_otag_reverse(CPUState *c) {
    return sdk_gpu_clear_otag_reverse(c, &psx2_gpu);
}
