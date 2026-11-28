#ifndef NC_DECOMP_PSX2_LIBC_H
#define NC_DECOMP_PSX2_LIBC_H

#include "port/recomp.h"

/* PSX2.EXE (the game): Psy-Q C library, BIOS stubs and the memory card library
 * (src/decomp/psx2_libc.c). */

bool nc_psx2_sprintf(CPUState *c);
bool nc_psx2_format_output(CPUState *c); /* prnt */
bool nc_psx2_put_char(CPUState *c);
bool nc_psx2_change_case(CPUState *c, bool uppercase);
bool nc_psx2_strcpy(CPUState *c);
bool nc_psx2_strcat(CPUState *c);
bool nc_psx2_rand(CPUState *c);
bool nc_psx2_strchr(CPUState *c);
bool nc_psx2_strncpy(CPUState *c);
void nc_psx2_longjmp(CPUState *c);

/* A0/B0 table stubs: the service is selected in the tail jump's delay slot. */
bool nc_psx2_bios_service(CPUState *c, u32 table, u32 service);

bool nc_psx2_init_card(CPUState *c);
bool nc_psx2_start_card(CPUState *c);
bool nc_psx2_stop_card(CPUState *c);
bool nc_psx2_card_clear(CPUState *c);
bool nc_psx2_patch_card(CPUState *c);
bool nc_psx2_patch_card2(CPUState *c);
bool nc_psx2_exit_card(CPUState *c);

#endif
