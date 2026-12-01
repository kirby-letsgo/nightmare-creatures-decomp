#include "decomp/adrenaline.h"
#include "decomp/guest_ops.h"
#include "port/game_vars.h"

enum { HUD_FLAGS = 0x800CBFF8u, HUD_COUNTER = 0x800CBFFEu };

/* The HUD reset, also called by the gauge update (src/decomp/game/hud.c). */
bool nc_clear_adrenaline_hud(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, guest_hi(HUD_FLAGS));
    load_half(c, 2, HUD_FLAGS);
    store_half_at(c, HUD_COUNTER, 0);
    set_reg(c, 2, R(2) & 0xff9f);
    store_half_at(c, HUD_FLAGS, R(2));
    guest_return(c);
    return true;
}

/* US 80052B80. An absent actor is eligible for the reward. The player
 * and hit kinds 40 and 41 skip it, keeping the HUD and meter intact. */
bool nc_refill_hit_adrenaline(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    const bool absent = R(4) == 0;
    MEM_W32(R(29) + 16, R(31));
    if (!guest_branch(c, absent)) {
        load_word(c, 2, R(4) + 0x2c8);
        guest_nop(c);
        set_reg(c, 2, R(2) & 1);
        if (guest_branch(c, R(2) != 0)) /* the player */
            goto leave;
    }
    set_reg(c, 2, 41);
    const bool kind_41 = R(5) == R(2);
    R(2) = 40;
    if (guest_branch(c, kind_41) || guest_branch(c, R(5) == R(2)))
        goto leave;
    guest_call(c, 0x800562a0, 0x80052bbc); /* clear the HUD */
    set_reg(c, 2, 256);
    store_half_at(c, ADDR_ADRENALINE, R(2));
leave:
    guest_leave_ra(c, 24, 16);
    return true;
}
