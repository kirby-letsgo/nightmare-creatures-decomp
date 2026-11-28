#include "decomp/psx2_gpu.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/savestate.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* PSX2.EXE's address for a CREDITS.EXE address used by the shared libgpu checks. Inside each
 * libgpu region the two executables differ by a constant; the rest are listed. */
static u32 psx2_address(u32 address) {
    static const struct {
        u32 start, end;
        s32 delta;
    } regions[] = {
        {0x80018300, 0x80018700, 0x1500},  /* libgpu diagnostics */
        {0x8001b414, 0x8001ed00, 0x59b70}, /* libgpu code */
        {0x80024500, 0x80024680, 0x656a4}, /* libgpu data */
        {0x80024cec, 0x80024d40, 0x6a520}, /* clear-rectangle packet */
        {0x80027488, 0x800274a0, 0xae9a8}, /* last command and the command queue */
    };
    static const u32 others[][2] = {
        {0x8001935c, 0x8006a914},                           /* jr ra; nop */
        {0x80019928, 0x800728dc},                           /* memcpy */
        {0x80019a60, 0x80072c28},                           /* printf */
        {0x8001a454, 0x80073fd4},                           /* VSync */
        {0x8001a698, 0x80074218},                           /* ResetCallback */
        {0x8001a6f8, 0x80074278},                           /* DMACallback */
        {0x8001a814, 0x80074394},                           /* SetIntrMask */
        {0x80023400, 0x80088aa4},                           /* VSync counters */
        {0x80023404, 0x80088aa8}, {0x800244a0, 0x80089b44}, /* interrupt driver tables */
        {0x800244a8, 0x80089b4c}, {0x800244d4, 0x80089b78},
    };
    for (unsigned i = 0; i < sizeof regions / sizeof regions[0]; i++)
        if (address >= regions[i].start && address < regions[i].end)
            return address + (u32)regions[i].delta;
    for (unsigned i = 0; i < sizeof others / sizeof others[0]; i++)
        if (address == others[i][0])
            return others[i][1];
    return address; /* scratch RAM and arbitrary values */
}

#define GA(address) psx2_address(address)
#define GPU_NATIVE(name) nc_psx2_##name
#define GPU_LEAF(name) ((bool (*)(CPUState *))NULL)
#include "sdk_gpu.h"

/* Every handwritten routine leaves the machine untouched when the budget cannot reach its
 * first call or the end of a leaf; none runs on one cycle. */
static bool (*const routines[])(CPUState *) = {
    nc_psx2_default_draw,      nc_psx2_texture_page,      nc_psx2_dump_texture_page,
    nc_psx2_draw_tpage,        nc_psx2_dump_draw,         nc_psx2_dump_display,
    nc_psx2_reset_graph,       nc_psx2_set_graph_reverse, nc_psx2_draw_sync_callback,
    nc_psx2_draw_sync,         nc_psx2_check_rect,        nc_psx2_clear_image,
    nc_psx2_clear_image2,      nc_psx2_load_image,        nc_psx2_store_image,
    nc_psx2_draw_otag,         nc_psx2_put_draw_env,      nc_psx2_draw_otag_env,
    nc_psx2_put_display_env,   nc_psx2_draw_area_packet,  nc_psx2_draw_offset_packet,
    nc_psx2_draw_mode_packet,  nc_psx2_set_draw_env,      nc_psx2_clear_gpu_rectangle,
    nc_psx2_upload_gpu_image,  nc_psx2_read_gpu_image,    nc_psx2_submit_gpu_command,
    nc_psx2_execute_gpu_queue, nc_psx2_reset_gpu_driver,  nc_psx2_sync_gpu_queue,
    nc_psx2_check_queue_alarm, nc_psx2_set_graph_queue,   nc_psx2_set_display_mask,
    nc_psx2_move_image,        nc_psx2_clear_otag,        nc_psx2_clear_otag_reverse,
};

static bool check_declines(void) {
    bool ok = true;
    for (unsigned i = 0; ok && i < sizeof routines / sizeof routines[0]; i++)
        for (int budget = -1; ok && budget <= 1; budget++) {
            StateIO before = {0}, after = {0};
            nc_cpu = arguments(0x80060000, 0x80060100, 0x80060200, budget);
            cpu_serialize(&before);
            ok = !routines[i](&nc_cpu);
            cpu_serialize(&after);
            ok = ok && !before.error && !after.error && before.len == after.len &&
                 !memcmp(before.buf, after.buf, before.len);
            free(before.buf);
            free(after.buf);
            if (!ok)
                fprintf(stderr, "routine %u ran with budget %d\n", i, budget);
        }
    return ok;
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
    pass = pass && CHECK(check_draw_mode_packet());
    pass = pass && CHECK(check_set_draw_env());
    pass = pass && CHECK(check_draw_offset());
    pass = pass && CHECK(check_rectangle_diagnostics());
    pass = pass && CHECK(check_set_graph_reverse());
    pass = pass && CHECK(check_image_queue(GA(0x8001c474), nc_psx2_clear_image, 0x0c));
    pass = pass && CHECK(check_image_queue(GA(0x8001c508), nc_psx2_clear_image2, 0x0c));
    pass = pass && CHECK(check_image_queue(GA(0x8001c5a4), nc_psx2_load_image, 0x20));
    pass = pass && CHECK(check_image_queue(GA(0x8001c608), nc_psx2_store_image, 0x1c));
    pass = pass && CHECK(check_put_display_env());
    pass = pass && CHECK(check_draw_env_submission(false));
    pass = pass && CHECK(check_draw_env_submission(true));
    pass = pass && CHECK(check_draw_otag());
    pass = pass && CHECK(check_draw_sync());
    pass = pass && CHECK(check_draw_sync_callback());
    pass = pass && CHECK(check_dump_environment(false, 0));
    for (unsigned graph = 0; graph <= 2; graph++)
        pass = pass && CHECK(check_dump_environment(true, graph));
    pass = pass && CHECK(check_dump_texture_page());
    pass = pass && CHECK(check_draw_area());
    pass = pass && CHECK(check_draw_mode_words());
    pass = pass && CHECK(check_default_draw());
    pass = pass && CHECK(check_texture_page());
    pass = pass && CHECK(check_gpu_queue_sync());
    pass = pass && CHECK(check_execute_gpu_queue());
    pass = pass && CHECK(check_submit_gpu_command());
    pass = pass && CHECK(check_queue_alarm_expiry());
    pass = pass && CHECK(check_gpu_driver_reset());
    pass = pass && CHECK(check_reset_graph());
    pass = pass && CHECK(check_gpu_clear_rectangle());
    pass = pass && CHECK(check_gpu_image_transfer(false));
    pass = pass && CHECK(check_gpu_image_transfer(true));
    pass = pass && CHECK(check_set_graph_queue());
    pass = pass && CHECK(check_display_mask());
    pass = pass && CHECK(check_move_image());
    pass = pass && CHECK(check_clear_otag());
    pass = pass && CHECK(check_clear_otag_reverse());
    disc_close();
    return pass ? 0 : 1;
}
