/* PSX2.EXE (the game): the libcd audio playlist routines CREDITS.EXE also links, through
 * src/decomp/cd_play.h. */

#include "decomp/psx2_cdplay.h"
#include "decomp/cd_play.h"

static const CdPlayLayout psx2_cd_play = {
    .control = 0x80080e14,
    .audio_ready = 0x80081004,
    .play = 0x800810cc,
    .get_toc = 0x800811f4,
    .read_toc = 0x80081218,
    .printf = 0x80072c28,
    .vsync = 0x80073fd4,
    .interrupt_name = 0x8007e134,
    .sync = 0x8007e168,
    .sync_callback = 0x8007e1a8,
    .ready_callback = 0x8007e1c0,
    .command = 0x8007e1d8,
    .command_f = 0x8007e310,
    .command_b = 0x8007e43c,
    .debug = 0x8008e898,
    .plays = 0x8008ebd0,
    .playlist = 0x8008ebd4,
    .index = 0x8008ed64,
    .resume = 0x8008ed68,
    .repeat = 0x8008ed6c,
    .toc = 0x80091788,
    .tracks = 0x80091918,
    .no_toc_message = 0x8001a24c,
    .track_end_format = 0x8001a274,
    .interrupt_format = 0x8001a2a0,
    .beyond_disc_format = 0x8001a2b0,
    .track_range_format = 0x8001a2c4,
    .track_position_format = 0x8001a2d4,
    .toc_error_message = 0x8001a2f0,
};

bool nc_psx2_cd_play(CPUState *c) {
    return cd_play_control(c, &psx2_cd_play);
}

bool nc_psx2_cd_audio_ready(CPUState *c) {
    return cd_play_audio_ready(c, &psx2_cd_play);
}

bool nc_psx2_cd_play_track(CPUState *c) {
    return cd_play_track(c, &psx2_cd_play);
}

bool nc_psx2_cd_read_toc(CPUState *c) {
    return cd_play_read_toc(c, &psx2_cd_play);
}
