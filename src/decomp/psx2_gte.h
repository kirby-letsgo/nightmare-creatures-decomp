#ifndef NC_DECOMP_PSX2_GTE_H
#define NC_DECOMP_PSX2_GTE_H

#include "port/recomp.h"

/* PSX2.EXE (the game): Psy-Q libgte (src/decomp/psx2_gte.c). */
bool nc_psx2_set_rot_matrix(CPUState *c);
bool nc_psx2_set_light_matrix(CPUState *c);
bool nc_psx2_set_color_matrix(CPUState *c);
bool nc_psx2_set_trans_matrix(CPUState *c);
bool nc_psx2_set_far_color(CPUState *c);
bool nc_psx2_trans_matrix(CPUState *c);
bool nc_psx2_apply_matrix(CPUState *c);
bool nc_psx2_mul_matrix0(CPUState *c);
bool nc_psx2_scale_matrix_l(CPUState *c);
bool nc_psx2_transpose_matrix(CPUState *c);
bool nc_psx2_rot_matrix(CPUState *c);
bool nc_psx2_rot_trans_pers(CPUState *c);
bool nc_psx2_rot_trans_pers3(CPUState *c);
bool nc_psx2_rot_trans(CPUState *c);
bool nc_psx2_normal_clip(CPUState *c);
bool nc_psx2_rot_trans_pers4(CPUState *c);
bool nc_psx2_rot_average_nclip3(CPUState *c);
bool nc_psx2_rot_average_nclip4(CPUState *c);
bool nc_psx2_read_sz_fifo3(CPUState *c);
bool nc_psx2_read_sz_fifo4(CPUState *c);
bool nc_psx2_square_root0(CPUState *c);
bool nc_psx2_rc_poly_gt3(CPUState *c);
bool nc_psx2_rc_poly_gt4(CPUState *c);
bool nc_psx2_patch_gte(CPUState *c);
bool nc_psx2_divide_gt3(CPUState *c);
bool nc_psx2_divide_gt4(CPUState *c);

#endif
