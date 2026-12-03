/* Hits: how much damage they do. */
#include "decomp/game/combat.h"
#include "decomp/game/globals.h"

void nc_hook_replay_damage_select(CPUState *c); /* config/hooks.txt */

/* The strength of a hit of `kind` in `who`'s row of the damage table. */
static u32 strength_of(const Actor *who, u32 kind) {
    return g_damage_table[who->kind].by_kind[kind];
}

/* The damage a hit of kind a2 does to the recipient a0, from the attacker a1 (0 for the
 * surroundings). Stores its strength (0-255, or up to 510 when doubled) at *a3 and returns the
 * damage in health units, where 4096 is a strength of 255. PSX2.EXE 8004E6DC */
bool nc_hit_damage(CPUState *c) {
    nc_hook_replay_damage_select(c);
    const Actor *recipient = actor(R(4)), *attacker = actor(R(5));
    const u32 kind = R(6), out = R(7);
    const GameRules *rules = game_rules(c);
    u32 strength;
    int divisor = 255;

    COST(8004E6DC);
    if (recipient->flags & ACTOR_IS_PLAYER) {
        COST(8004E6F4);
        if (attacker) {
            /* The player is hit by a monster: the attacker's strength, or in some modes the
             * player's own. */
            COST(8004E6FC);
            const Actor *row = attacker;
            if (rules->flags & RULES_NO_ADRENALINE_1) {
                COST(8004E718);
                row = recipient;
            } else {
                COST(8004E724);
            }
            COST(8004E728);
            strength = strength_of(row, kind);
            if (attacker->flags2 & ACTOR2_DOUBLE_DAMAGE) {
                COST(8004E764);
                strength *= 2;
            }
        } else {
            /* By the surroundings: kinds 24-32 do half. */
            COST(8004E76C);
            strength = strength_of(recipient, kind);
            if (kind - 24 < 9) {
                COST(8004E7A8);
                strength /= 2;
            }
        }
        goto scale;
    }

    COST(8004E7B0);
    if (!attacker) {
        /* A monster hurt by the surroundings. */
        COST(8004E978);
        strength = strength_of(recipient, kind);
        if (rules->flags & RULES_HARMLESS_SURROUNDINGS) {
            COST(8004E9BC);
            strength = 0;
        }
        goto scale;
    }

    COST(8004E7B8);
    if (attacker->flags & ACTOR_IS_PLAYER) {
        /* The player hits a monster: melee kinds 1-23 get the attack bonus, then the strength
         * is scaled by the monster's percentage for that kind. */
        COST(8004E7CC);
        strength = strength_of(attacker, kind);
        const u32 percent = strength_of(recipient, kind);
        if (kind - 1 < 23) {
            const s16 bonus = g_player_attack_bonus;
            COST(8004E82C);
            if (bonus == 1) {
                COST(8004E840);
                strength = strength * 120 / 100;
            }
            COST(8004E86C);
            if (bonus == 2) {
                COST(8004E874);
                strength = strength * 140 / 100;
            }
            COST(8004E8A8);
            if (bonus == 3) {
                COST(8004E8B0);
                strength = strength * 150 / 100;
            }
            COST(8004E8DC);
        }
        COST(8004E8E0);
        strength = strength * percent / 100;
        goto store;
    }

    /* Monsters hurt each other at half strength unless the rules say otherwise, and their
     * damage is halved again. */
    COST(8004E914);
    strength = strength_of(attacker, kind);
    if (!(rules->flags2 & RULES2_FULL_MONSTER_DAMAGE)) {
        COST(8004E950);
        strength /= 2;
    }
    COST(8004E954);
    *(u32 *)guest(out) = strength;
    divisor = 510;
    goto finish;

scale:
    COST(8004E9C0);
store:
    COST(8004E9D0);
    *(u32 *)guest(out) = strength;
finish:
    COST(8004E9E0);
    R(2) = (strength << 12) / (u32)divisor;
    settle(c);
    return true;
}
