/* PSX2.EXE (the game): the startup code, record heap, memory card event helpers and
 * double-buffered display setup it shares with PSX.EXE and CREDITS.EXE, through their
 * layout-driven headers. */
#include "decomp/psx2_system.h"
#include "decomp/card_events.h"
#include "decomp/display_buffers.h"
#include "decomp/heap.h"
#include "decomp/sdk_start.h"
#include "decomp/spu_control.h"

enum {
    DISPLAY_INIT = 0x80061ff0,
    DISPLAY_SETUP = 0x80062118,
    DISPLAY_OFFSET = 0x800621dc,
    DISPLAY_CLEAR = 0x80062224,
    DISPLAY_ON = 0x80062304,
    LOAD_SCREEN_TIM = 0x80062324,
    SET_DISP_MASK = 0x80075db4,
};

bool nc_psx2_start(CPUState *c) {
    static const StartLayout layout = {
        .bss_start = 0x8008efe8,
        .memory_size = 0x8008ed7c,
        .stack_size = 0x8008ed78,
        .heap_start = 0x800d83c0,
        .heap_size = 0x8008ed84,
        .heap_base = 0x8008ed80,
        .gp = 0x8008eda0,
        .main = 0x8001a304,
    };
    return sdk_start(c, &layout);
}

/* --- record heap ----------------------------------------------------------------------------- */

static const HeapLayout psx2_heap = {
    .count = 0x22c,
    .used = 0x230,
    .available = 0x234,
    .head = 0x33c,
    .init = 0x8006ef9c,
    .resize = 0x8006efe4,
    .allocate = 0x8006f1c8,
    .release = 0x8006f328,
    .find = 0x8006f3f8,
    .size = 0x8006f434,
    .fill = 0x80072910,
    .copy = 0x800728dc,
    .print = 0x80072c28,
    .out_of_memory = 0x80019464,
};

bool nc_psx2_resize(CPUState *c) {
    return heap_resize(c, &psx2_heap);
}

bool nc_psx2_allocate(CPUState *c) {
    return heap_allocate(c, &psx2_heap);
}

bool nc_psx2_free(CPUState *c) {
    return heap_release(c, &psx2_heap);
}

bool nc_psx2_find_allocation(CPUState *c) {
    return heap_find(c, &psx2_heap);
}

/* --- memory card events ---------------------------------------------------------------------- */

static const CardEventLayout psx2_card = {
    .events = {0x3a8, 0x3b0, 0x3b4, 0x3bc, 0x400, 0x404, 0x408, 0x40c},
    .open_events = 0x800705ec,
    .close_events = 0x8007076c,
    .test_all = 0x80070864,
    .test_sw = 0x800708dc,
    .test_hw = 0x80070924,
    .wait_sw = 0x8007096c,
    .wait_hw = 0x800709d4,
    .probe = 0x80070a3c,
    .formatted = 0x80070b5c,
    .file_exists = 0x80070c20,
    .enter_critical = 0x80073d8c,
    .exit_critical = 0x80073d9c,
    .open_event = 0x80073d2c,
    .close_event = 0x80073d3c,
    .test_event = 0x80073d4c,
    .enable_event = 0x80073d5c,
    .disable_event = 0x80073d6c,
    .init_card = 0x800814c4,
    .start_card = 0x80081518,
    .stop_card = 0x80081550,
    .bu_init = 0x80073d1c,
    .card_info = 0x8008143c,
    .card_clear = 0x8008147c,
    .card_load = 0x8008144c,
    .card_read = 0x8008145c,
    .new_card = 0x8008146c,
    .memset = 0x80072910,
    .sprintf = 0x80073454,
    .open = 0x80073dbc,
    .close = 0x80073dec,
    .path_format = 0x80019490,
};

bool nc_psx2_card_open_events(CPUState *c) {
    return card_open_events(c, &psx2_card);
}

bool nc_psx2_card_close_events(CPUState *c) {
    return card_close_events(c, &psx2_card);
}

bool nc_psx2_card_test_events(CPUState *c) {
    return card_test_events(c, &psx2_card, psx2_card.test_all, 0, CARD_EVENT_COUNT);
}

bool nc_psx2_card_test_sw_events(CPUState *c) {
    return card_test_events(c, &psx2_card, psx2_card.test_sw, CARD_SW_EVENTS, 4);
}

bool nc_psx2_card_test_hw_events(CPUState *c) {
    return card_test_events(c, &psx2_card, psx2_card.test_hw, CARD_HW_EVENTS, 4);
}

bool nc_psx2_card_wait_sw_event(CPUState *c) {
    return card_wait_event(c, &psx2_card, psx2_card.wait_sw, CARD_SW_EVENTS);
}

bool nc_psx2_card_wait_hw_event(CPUState *c) {
    return card_wait_event(c, &psx2_card, psx2_card.wait_hw, CARD_HW_EVENTS);
}

bool nc_psx2_card_probe(CPUState *c) {
    return card_probe(c, &psx2_card);
}

bool nc_psx2_card_formatted(CPUState *c) {
    return card_formatted(c, &psx2_card);
}

bool nc_psx2_card_file_exists(CPUState *c) {
    return card_file_exists(c, &psx2_card);
}

/* --- display buffers ------------------------------------------------------------------------- */

static const DisplayLayout psx2_display = {
    .buffer = 0x800a1004,
    .settings_slot = 0x244,
    .init_buffers = DISPLAY_INIT,
    .setup = DISPLAY_SETUP,
    .apply_offset = DISPLAY_OFFSET,
    .clear = DISPLAY_CLEAR,
    .load_screen_tim = LOAD_SCREEN_TIM,
    .set_geom_offset = 0x8007a470,
    .set_geom_screen = 0x8007a490,
    .set_def_draw_env = 0x80074f84,
    .set_def_disp_env = 0x80075054,
    .draw_sync = 0x80075e50,
    .clear_otag_r = 0x80076358,
    .clear_image = 0x80075fe4,
    .open_tim = 0x80078824,
    .read_tim = 0x80078834,
    .load_image = 0x80076114,
};

bool nc_psx2_init_display_buffers(CPUState *c) {
    return display_init_buffers(c, &psx2_display);
}

bool nc_psx2_setup_display(CPUState *c) {
    return display_setup(c, &psx2_display);
}

bool nc_psx2_apply_screen_offset(CPUState *c) {
    return display_apply_offset(c, &psx2_display);
}

bool nc_psx2_clear_display(CPUState *c) {
    return display_clear(c, &psx2_display);
}

/* SetDispMask(1) in a frame of its own (Psy-Q names it SsUtReverbOn here). */
bool nc_psx2_display_on(CPUState *c) {
    return spu_call_with_argument(c, DISPLAY_ON, SET_DISP_MASK, 1);
}

bool nc_psx2_load_screen_tim(CPUState *c) {
    return display_load_screen_tim(c, &psx2_display);
}
