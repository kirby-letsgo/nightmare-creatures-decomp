/* Hits: how much damage they do. */
#ifndef NC_DECOMP_GAME_COMBAT_H
#define NC_DECOMP_GAME_COMBAT_H

#include "port/recomp.h"

bool nc_hit_damage(CPUState *c);
bool nc_apply_hit(CPUState *c);

#endif
