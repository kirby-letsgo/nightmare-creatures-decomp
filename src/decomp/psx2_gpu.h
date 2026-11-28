#ifndef NC_DECOMP_PSX2_GPU_H
#define NC_DECOMP_PSX2_GPU_H

#include "port/recomp.h"

/* PSX2.EXE (the game): Psy-Q libgpu through the shared sdk_gpu.h routines. */
bool nc_psx2_draw_tpage(CPUState *c);
bool nc_psx2_draw_area_packet(CPUState *c);
bool nc_psx2_sync_gpu_queue(CPUState *c);
bool nc_psx2_clear_gpu_rectangle(CPUState *c);
bool nc_psx2_upload_gpu_image(CPUState *c);
bool nc_psx2_read_gpu_image(CPUState *c);
bool nc_psx2_reset_gpu_driver(CPUState *c);
bool nc_psx2_check_queue_alarm(CPUState *c);
bool nc_psx2_execute_gpu_queue(CPUState *c);
bool nc_psx2_submit_gpu_command(CPUState *c);
bool nc_psx2_draw_offset_packet(CPUState *c);
bool nc_psx2_set_draw_env(CPUState *c);
bool nc_psx2_draw_mode_packet(CPUState *c);
bool nc_psx2_dump_texture_page(CPUState *c);
bool nc_psx2_dump_draw(CPUState *c);
bool nc_psx2_dump_display(CPUState *c);
bool nc_psx2_check_rect(CPUState *c);
bool nc_psx2_clear_image(CPUState *c);
bool nc_psx2_clear_image2(CPUState *c);
bool nc_psx2_load_image(CPUState *c);
bool nc_psx2_store_image(CPUState *c);
bool nc_psx2_put_display_env(CPUState *c);
bool nc_psx2_put_draw_env(CPUState *c);
bool nc_psx2_draw_otag_env(CPUState *c);
bool nc_psx2_draw_otag(CPUState *c);
bool nc_psx2_draw_sync(CPUState *c);
bool nc_psx2_reset_graph(CPUState *c);
bool nc_psx2_set_graph_reverse(CPUState *c);
bool nc_psx2_texture_page(CPUState *c);
bool nc_psx2_default_draw(CPUState *c);
bool nc_psx2_draw_sync_callback(CPUState *c);
bool nc_psx2_set_graph_queue(CPUState *c);
bool nc_psx2_set_display_mask(CPUState *c);
bool nc_psx2_move_image(CPUState *c);
bool nc_psx2_clear_otag(CPUState *c);
bool nc_psx2_clear_otag_reverse(CPUState *c);

#endif
