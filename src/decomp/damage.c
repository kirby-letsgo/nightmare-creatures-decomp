#include "decomp/damage.h"
#include "decomp/guest_ops.h"
#include "port/game_vars.h"

/* US 80039964. Restart the actor's reaction animation with three sentinel
 * bytes at 127. The state setter used on death has different reset values. */
bool nc_reset_hit_animation(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, 127);
    store_byte(c, R(4) + 0x39c, R(2));
    store_byte(c, R(4) + 0x38e, R(2));
    store_byte(c, R(4) + 0x39a, R(2));
    load_word(c, 2, R(4) + 0x330);
    set_reg(c, 3, ~8u);
    store_byte(c, R(4) + 0x39b, 0);
    store_byte(c, R(4) + 0x38a, 0);
    store_byte(c, R(4) + 0x399, 0);
    set_reg(c, 2, R(2) & R(3));
    MEM_W32(R(4) + 0x330, R(2));
    guest_return(c);
    return true;
}

/* Reset the animation fields before installing the new actor state. */
bool nc_set_actor_state(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, 2, R(4) + 0x330);
    set_reg(c, 3, ~0x18u);
    store_byte(c, R(4) + 0x38a, 0);
    store_byte(c, R(4) + 0x38e, 0);
    store_byte(c, R(4) + 0x39a, 0);
    store_byte(c, R(4) + 0x399, 0);
    store_byte(c, R(4) + 0x3a3, 0);
    store_byte(c, R(4) + 0x39c, 0);
    store_byte(c, R(4) + 0x39b, R(5));
    set_reg(c, 2, R(2) & R(3));
    MEM_W32(R(4) + 0x330, R(2));
    guest_return(c);
    return true;
}

/* Zero health, install state flags and reset the animation; then, when the actor flags and a
 * signed index into the level's table of 36-byte records allow it, spawn effects 2..47. Delay
 * slots leave constants in v0. */
bool nc_enter_death_state(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool taken;
    set_reg(c, 29, R(29) - 32);
    store_word(c, R(29) + 0x14, R(17));
    set_reg(c, 17, R(4));
    store_word(c, R(29) + 0x18, R(31));
    store_word(c, R(29) + 0x10, R(16));
    load_word(c, 2, R(17) + 0x2c8);
    store_half(c, R(17) + ACTOR_HEALTH_OFFSET, 0);
    set_reg(c, 2, R(2) | R(6));
    MEM_W32(R(17) + 0x2c8, R(2));
    guest_call(c, 0x8004d1a0, 0x8004d0f4); /* set_actor_state */

    load_word(c, 4, R(17) + 0x2c8);
    guest_nop(c);
    set_reg(c, 2, R(4) & 1);
    taken = R(2) == 0;
    R(2) = 0x00200000;
    if (guest_branch(c, taken))
        goto leave;
    set_reg(c, 2, R(4) & R(2));
    if (guest_branch(c, R(2) != 0))
        goto leave;
    load_signed_half(c, 3, R(17) + 0x360);
    guest_nop(c);
    set_reg(c, 2, R(3) << 3);
    set_reg(c, 2, R(2) + R(3));
    load_word_hi(c, 3, 0x8008f0c8);
    set_reg(c, 2, R(2) << 2);
    set_reg(c, 2, R(2) + R(3));
    load_word(c, 3, R(2));
    set_reg(c, 2, 0x90000000);
    set_reg(c, 2, R(3) & R(2));
    taken = R(2) != 0;
    R(2) = 0x48000000;
    if (guest_branch(c, taken))
        goto leave;
    set_reg(c, 2, R(3) & R(2));
    taken = R(2) == 0;
    R(2) = 0x00400000;
    if (guest_branch(c, taken))
        goto leave;

    set_reg(c, 2, R(4) | R(2));
    store_word(c, R(17) + 0x2c8, R(2));
    set_reg(c, 16, 2);
    set_reg(c, 4, R(17));
    do {
        set_reg(c, 5, 17);
        set_reg(c, 6, 0x00800000);
        set_reg(c, 6, R(6) | 0x8080);
        R(7) = R(16);
        guest_call(c, 0x80058b9c, 0x8004d178);
        set_reg(c, 16, R(16) + 1);
        set_reg(c, 2, (s32)R(16) < 48);
        taken = R(2) != 0;
        R(4) = R(17);
    } while (guest_branch(c, taken));

leave:
    guest_leave(c, 32, 0x18, 16, 17, 0x10);
    return true;
}
