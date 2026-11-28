#ifndef NC_DECOMP_PSX2_SYSTEM_H
#define NC_DECOMP_PSX2_SYSTEM_H

#include "port/recomp.h"

/* PSX2.EXE (the game): startup, record heap, memory card events and display buffers shared
 * with PSX.EXE and CREDITS.EXE (src/decomp/psx2_system.c). */
bool nc_psx2_start(CPUState *c);

bool nc_psx2_resize(CPUState *c);
bool nc_psx2_allocate(CPUState *c);
bool nc_psx2_free(CPUState *c);
bool nc_psx2_find_allocation(CPUState *c);

bool nc_psx2_card_open_events(CPUState *c);
bool nc_psx2_card_close_events(CPUState *c);
bool nc_psx2_card_test_events(CPUState *c);
bool nc_psx2_card_test_sw_events(CPUState *c);
bool nc_psx2_card_test_hw_events(CPUState *c);
bool nc_psx2_card_wait_sw_event(CPUState *c);
bool nc_psx2_card_wait_hw_event(CPUState *c);
bool nc_psx2_card_probe(CPUState *c);
bool nc_psx2_card_formatted(CPUState *c);
bool nc_psx2_card_file_exists(CPUState *c);

bool nc_psx2_init_display_buffers(CPUState *c);
bool nc_psx2_setup_display(CPUState *c);
bool nc_psx2_apply_screen_offset(CPUState *c);
bool nc_psx2_clear_display(CPUState *c);
bool nc_psx2_display_on(CPUState *c);
bool nc_psx2_load_screen_tim(CPUState *c);

#endif
