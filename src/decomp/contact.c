#include "decomp/contact.h"
#include "decomp/guest_ops.h"

/* US 800362F8. The three byte arrays identify the original parent, the
 * displaced part, and its replacement. Restore the saved links in reverse. */
bool nc_restore_part_links(CPUState *c) {
    const s16 count = (s16)R(2); /* sign-extended halfword at actor + 0x25c */
    const int cycles = count == 0 ? 2 : 6 + (count > 0 ? count * 30 : 0);
    if (c->budget <= cycles)
        return false;
    const u32 actor = R(7);
    R(9) = actor + 0x25c;
    if (count) {
        R(6) = (u32)count - 1;
        while ((s32)R(6) >= 0) {
            const u32 indices = R(9) + R(6);
            R(4) = indices;
            const u32 displaced = MEM_R8(indices + 4);
            const u32 parent = MEM_R8(indices + 2);
            R(3) = actor + 4 * parent;
            R(8) = MEM_R32(actor + 0x4c + 4 * displaced);
            const u32 replacement = MEM_R8(indices + 6);
            R(5) = MEM_R32(R(3) + 0x4c);
            R(2) = MEM_R32(actor + 0x4c + 4 * replacement);
            --R(6);
            MEM_W32(R(8) + 4, 0);
            MEM_W32(R(5), R(2));
            MEM_W32(R(2) + 4, R(5));
        }
        MEM_W16(R(9), 0);
    }
    c->budget -= cycles;
    return true;
}

/* Reattach the saved part and expand the three signed translation components
 * to the live part's word fields before updating its flags. */
bool nc_restore_attached_part(CPUState *c) {
    if (c->budget <= 54)
        return false;
    const u32 actor = R(7);
    u32 index = MEM_R16(R(5) + 0x5a);
    R(5) = MEM_R32(R(5) + 4);
    R(8) = MEM_R32(actor + 0x4c + 4 * index);
    MEM_W32(R(8) + 4, R(5));
    MEM_W32(R(5), R(8));
    MEM_W16(R(5) + 0x14, 0);
    MEM_W16(R(5) + 0x12, 0);
    MEM_W16(R(5) + 0x10, 0);
    for (unsigned axis = 0; axis < 3; ++axis) {
        const u32 saved = MEM_R32(actor + 0x18);
        s16 coordinate = (s16)MEM_R16(saved + 0x20 + 2 * axis);
        MEM_W32(R(5) + 0x40 + 4 * axis, (u32)(s32)coordinate);
    }
    R(3) |= 0xffff; /* high half set by the preceding branch delay slot */
    R(2) = MEM_R32(actor + 0x2cc);
    MEM_W32(actor + 0x18, 0);
    R(2) &= R(3);
    MEM_W32(actor + 0x2cc, R(2));
    R(4) = actor;
    R(6) = 0;
    R(7) = 0x1f00;
    R(31) = 0x800363f0;
    MEM_W32(R(29) + 0x10, 0);
    c->budget -= 54;
    nc_call(c, 0x8005162c);
    return true;
}

/* Mark an actor as non-interactive unless its protected-state combination is active.
 * func_80034D2C uses bit 0x4000 as the guard and bit 0x02000000 as its override. */
bool nc_mark_actor_noninteractive(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, 3, R(4) + 0x2c8);
    guest_nop(c);
    set_reg(c, 2, R(3) & 0x4000);
    const bool unguarded = R(2) == 0;
    R(29) -= 24;
    if (!guest_branch(c, unguarded)) {
        set_reg(c, 2, 0x02000000);
        set_reg(c, 2, R(3) & R(2));
        if (guest_branch(c, R(2) == 0))
            goto pop;
    }
    set_reg(c, 2, 0x00200000);
    set_reg(c, 2, R(3) | R(2));
    store_word(c, R(4) + 0x2c8, R(2));
pop:
    set_reg(c, 29, R(29) + 24);
    guest_return(c);
    return true;
}

/* Stop outgoing contact before response handling while the target is entering,
 * leaving, or already in the terminal state represented by states 13, 14, and 24. */
NcContactResult nc_target_state_allows_contact(CPUState *c) {
    if (c->budget <= 11)
        return NC_CONTACT_TIMED;

    R(3) = MEM_R8(R(16) + 0x39b);
    R(2) = (u32)(R(3) - 13) < 2;
    R(3) &= 0xff;
    c->budget -= 8;
    if (R(2))
        return NC_CONTACT_REJECT;

    R(2) = 24;
    c->budget -= 3;
    return R(3) == R(2) ? NC_CONTACT_REJECT : NC_CONTACT_PASS;
}

/* Resolve the part requested by either of the player's attack slots.
 * The contact loop supplies a default part when this lookup returns zero. */
bool nc_attack_part(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool taken;
    set_reg(c, 2, 21);
    taken = R(5) == R(2);
    R(2) = 19;
    if (guest_branch(c, taken))
        goto second;
    taken = R(5) != R(2);
    R(2) = 18;
    if (!guest_branch(c, taken)) {
    second:
        load_word(c, 2, R(4) + 0x88);
        guest_branch(c, true); /* j to the return */
        goto done;
    }
    taken = R(5) == R(2);
    R(2) = 20;
    if (guest_branch(c, taken))
        goto first;
    taken = R(5) != R(2);
    R(2) = 0;
    if (guest_branch(c, taken))
        goto done;
first:
    load_word(c, 2, R(4) + 0x84);
done:
    guest_return(c);
    return true;
}

/* The primary slot can fall back to a separate part for selectors 33 and 34.
 * The secondary slot falls back to the second part list. */
bool nc_finish_attack_part(CPUState *c, bool primary) {
    if (c->budget <= (primary ? 23 : 13))
        return false;
    unsigned part_reg = primary ? 30 : 9;
    R(part_reg) = R(2);
    R(8) = MEM_R32(R(29) + 0xf8);
    c->budget -= 6;
    if (R(part_reg))
        return true;
    const u32 actor = MEM_R32(R(29) + 0xc0);
    R(11) = actor;
    if (primary) {
        u32 selector = MEM_R8(actor + 0x391);
        bool alternate = selector == 33 || selector == 34;
        R(2) = alternate;
        R(part_reg) = MEM_R32(actor + (alternate ? 0xcc : 0x274));
        c->budget -= alternate ? 17 : 15;
    } else {
        R(part_reg) = MEM_R32(actor + 0x278);
        c->budget -= 7;
    }
    return true;
}

/* Outgoing contact is disabled by either game flag and in actor states 13, 14 and 24. */
NcContactResult nc_player_can_attack(CPUState *c) {
    if (c->budget <= 25)
        return NC_CONTACT_TIMED;
    const u32 flags = R(3), actor = R(11);
    R(2) = MEM_R32(flags) & 0x8000;
    R(8) = 0;
    MEM_W32(R(29) + 0xc0, actor);
    c->budget -= 7;
    if (R(2))
        return NC_CONTACT_REJECT;

    R(3) = 0x02000000;
    R(2) = MEM_R32(flags + 4) & R(3);
    c->budget -= 7;
    if (R(2))
        return NC_CONTACT_REJECT;

    R(3) = MEM_R8(actor + 0x39b);
    R(2) = R(3) == 13 || R(3) == 14;
    c->budget -= 8;
    if (R(2))
        return NC_CONTACT_REJECT;
    R(2) = 24;
    c->budget -= 3;
    return R(3) == 24 ? NC_CONTACT_REJECT : NC_CONTACT_PASS;
}

/* The caller has copied 24 primary (state, kind) pairs and two secondary
 * pairs to its stack. A zero result skips outgoing contact detection. */
bool nc_player_attack_kind(CPUState *c) {
    if (c->budget <= 271)
        return false;
    const u32 actor = R(8), table = R(29);
    int cycles = 5;
    R(5) = MEM_R8(actor + 0x38A);
    for (unsigned i = 0; i < 24; i++) {
        R(4) = table + 4 * i;
        cycles += 6;
        if (R(5) == (u32)(s32)(s16)MEM_R16(R(4))) {
            R(3) = 2 * (i + 1);
            R(2) = (u32)(s32)(s16)MEM_R16(R(4) + 2);
            cycles += 5;
            goto done;
        }
        cycles += 3;
    }
    R(4) = table + 96;
    cycles += 6;
    if (MEM_R32(actor + 0x44)) {
        R(4) = MEM_R8(actor + 0x38B);
        cycles += 6;
        if (R(4) != 0xff) {
            R(6) = R(4);
            cycles += 2;
            for (unsigned i = 0; i < 2; i++) {
                R(4) = table + 4 * i;
                R(5) = 4 * i;
                cycles += 6;
                if (R(6) == (u32)(s32)(s16)MEM_R16(R(4) + 96)) {
                    R(3) = 2 * i;
                    R(2) = (u32)(s32)(s16)MEM_R16(R(4) + 98);
                    cycles += 6;
                    goto done;
                }
                cycles += 4;
            }
            R(4) = table + 8;
        }
    }
    R(3) = MEM_R32(actor + 0x2C8) & 0x8000;
    R(2) = 0;
    cycles += 7;
    if (R(3)) {
        R(2) = MEM_R8(actor + 0x39B) == 19;
        cycles += 6;
    }
done:
    R(29) = table + 104;
    c->budget -= cycles + 3;
    return true;
}

/* Expand one center/extent record into the lower and upper corner arrays.
 * Each of the four inlined copies takes 54 cycles. Preserve load/store order
 * because guest pointers can alias, and leave each caller's cursors in place. */
bool nc_prepare_attack_box(CPUState *c, bool outgoing) {
    if (c->budget <= 54)
        return false;
    const u32 extent = R(4);
    const u32 coords[] = {outgoing ? R(23) : R(5), extent - 8, extent - 4};
    const u32 lower = outgoing ? R(5) : R(6);
    const u32 upper = outgoing ? R(6) : R(7);
    for (unsigned axis = 0; axis < 3; axis++) {
        u32 center = MEM_R32(coords[axis]);
        MEM_W16(lower + 2 * axis, center - MEM_R16(extent));
    }
    for (unsigned axis = 0; axis < 3; axis++) {
        R(3) = MEM_R32(coords[axis]);
        R(2) = R(3) + MEM_R16(extent);
        MEM_W16(upper + 2 * axis, R(2));
    }
    if (outgoing) {
        R(21)++;
        R(8)++;
        R(5) += 8;
        R(4) += 16;
    } else {
        R(18)++;
        R(23)++;
        R(5) += 16;
        R(6) += 8;
    }
    c->budget -= 54;
    return true;
}

/* Shared by the incoming and outgoing attack loops. Each tests a center and
 * signed extent against inclusive bounds on three axes, returning on the first
 * separation. The path-specific debits and register writes include delay slots. */
NcContactResult nc_attack_bounds(CPUState *c) {
    if (c->budget <= 49)
        return NC_CONTACT_TIMED;

    const u32 extent = R(5), max_bounds = R(7);
    const u32 min_base = R(29) + 0x20;
    for (unsigned axis = 0; axis < 3; axis++) {
        /* The caller has loaded X already. s1 points to Z, with Y one word before it. */
        if (axis)
            R(4) = MEM_R32(R(17) + 4 * axis - 8);
        const u32 center = R(4);
        const s32 upper_bound = (s16)MEM_R16(max_bounds + 2 * axis);
        R(3) = upper_bound < (s32)(center - extent);
        R(2) = axis ? center + extent : min_base;
        c->budget -= axis ? 10 : 7;
        if (R(3))
            return NC_CONTACT_REJECT;

        if (!axis)
            R(6) += min_base; /* convert the box offset into its lower-bound pointer */
        const s32 lower_bound = (s16)MEM_R16(R(6) + 2 * axis);
        const bool separated = (s32)(center + extent) < lower_bound;
        R(3) = (u32)lower_bound;
        R(2) = axis == 2 ? 0x20000000u : (u32)separated;
        c->budget -= axis ? 7 : 8;
        if (separated)
            return NC_CONTACT_REJECT;
    }
    return NC_CONTACT_PASS;
}

/* Normal contact path in func_8004E2A0, after its first response callback.
 * Passing lets the caller evaluate the remaining mode-specific rules. */
NcContactResult nc_target_accepts_contact(CPUState *c) {
    if (c->budget <= 25)
        return NC_CONTACT_TIMED;

    const bool handled = R(2) != 0;
    R(2) = 23;
    c->budget -= 2;
    if (handled)
        return NC_CONTACT_REJECT;

    const u32 target = R(16);
    const u32 state = MEM_R8(target + 0x39B);
    R(4) = state;
    c->budget -= 7;
    if (state != 23) {
        c->budget -= 3;
        if (state != 15 && state != 16) {
            c->budget -= 7;
            if (!(MEM_R32(target + 0x2C8) & 0x00280000u)) {
                R(2) = 0;
                R(3) = 0x00280000u;
                return NC_CONTACT_PASS;
            }
        }
    }

    R(3) = state;
    R(2) = 15;
    c->budget -= 6;
    if (state != 15)
        return NC_CONTACT_REJECT;
    R(2) = MEM_R32(target + 0x330) & 0x8000;
    c->budget -= 7;
    return R(2) ? NC_CONTACT_PASS : NC_CONTACT_REJECT;
}
