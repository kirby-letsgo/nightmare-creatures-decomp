/* Hits: how much damage they do. */
#include "decomp/game/combat.h"
#include "decomp/game/globals.h"
#include "port/replay.h"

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

/* Guest functions a hit calls. */
enum {
    HIT_DAMAGE = 0x8004E6DCu,
    RANDOM = 0x8002B5FCu,
    PLAY_SOUND = 0x8006C2E4u,            /* a0 sound, a1 pitch, a2, a3 */
    ACTOR_HEADING = 0x800472D8u,         /* a0 actor: its heading (s16, 65536 = full turn) */
    HIT_EFFECTS = 0x80069018u,           /* a0 recipient, a1 attacker, a2 kind, a3 strength */
    PLAYER_HIT = 0x80052EE8u,            /* a0 player */
    MONSTER_HIT = 0x80053C10u,           /* a0 monster, a1 0 */
    RESET_HIT_ANIMATION = 0x80039964u,   /* a0 actor */
    SET_ACTOR_STATE = 0x8004D1A0u,       /* a0 actor, a1 state */
    ENTER_DEATH_STATE = 0x8004D0CCu,     /* a0 actor, a1 state, a2 flag */
    UNK_800362E4 = 0x800362E4u,          /* a0 actor */
    PUSH_ACTOR = 0x8004E1B4u,            /* a0 actor, a1 push, a2 harmless, a3 damage */
    REFILL_HIT_ADRENALINE = 0x80052B80u, /* a0 actor, a1 kind */
};

#define g_hit_sounds ((const s16 *)guest(0x800D7C3Cu))

enum { STATE_HURT = 13, STATE_DEAD = 15 };

/* A hit breaks a link to another actor: the three original blocks are passed in. */
static void break_link(CPUState *c, Actor *a, Block clear, Block linked, Block release) {
    const u32 flags = a->flags;
    a->flags = flags & ~(u32)ACTOR_CLEARED_BY_HITS;
    charge_at(c, clear);
    if (a->flags == 0)
        return;
    charge_at(c, linked);
    if (!(flags & ACTOR_LINKED))
        return;
    charge_at(c, release);
    a->flags &= ~0x320u; /* (ACTOR_LINKED and two flags not yet understood) */
    Actor *other = guest(a->linked);
    other->flags2 &= ~(u32)ACTOR2_LINK_BIT;
}

static void call_with(CPUState *c, u32 target, u32 resume, u32 a0, u32 a1, u32 a2, u32 a3) {
    R(4) = a0;
    R(5) = a1;
    R(6) = a2;
    R(7) = a3;
    call(c, target, resume);
}

/* A hit of kind a3 on the recipient a0 from the attacker a1 (0 for the surroundings); a2 is
 * passed on to the push. Plays the hit sound, takes the damage off the recipient's health and
 * starts its reaction: hurt, dead, or one of the REACTION_* animations.
 * PSX2.EXE 8004E9EC (returns nothing) */
bool nc_apply_hit(CPUState *c) {
    const u32 recipient_address = R(4), attacker_address = R(5), push = R(6), kind = R(7);
    Actor *recipient = actor(recipient_address);
    const Actor *attacker = actor(attacker_address);
    const Frame frame = enter(c, 0x50);
    const u32 strength = R(29) + 0x28;
    const GameRules *rules = game_rules(c);
    s32 facing = 0; /* how far the attacker faces from the recipient's heading */
    u32 reaction = REACTION_9;

    *(u32 *)guest(strength) = 0;
    recipient->flags &= ~(u32)ACTOR_CLEARED_BY_HITS;
    COST(8004E9EC);
    call_with(c, HIT_DAMAGE, 0x8004EA40, recipient_address, attacker_address, kind, strength);
    const s32 damage = (s32)R(2);

    COST(8004EA40);
    if (attacker) {
        COST(8004EA48);
        if (kind) {
            /* The hit sound, pitched by the damage (clamped to 100-300). */
            s32 pitch = damage;
            COST(8004EA50);
            if (damage < 100) {
                COST(8004EA58);
                pitch = 100;
            }
            COST(8004EA5C);
            if (pitch > 300) {
                COST(8004EA68);
                pitch = 300;
            }
            COST(8004EA6C);
            const u32 random = call(c, RANDOM, 0x8004EA74);
            COST(8004EA74);
            call_with(c, PLAY_SOUND, 0x8004EAB0, (u32)(s32)g_hit_sounds[random & 3],
                      (u32)(0x3200 - (300 - pitch) * 40), 2, 0);

            COST(8004EAB0);
            ((Actor *)attacker)->flags &= ~6u;
            R(4) = attacker_address;
            const s16 attacker_heading = (s16)call(c, ACTOR_HEADING, 0x8004EAC8);
            COST(8004EAC8);
            R(4) = recipient_address;
            const s16 recipient_heading = (s16)call(c, ACTOR_HEADING, 0x8004EAD8);
            COST(8004EAD8);
            facing = attacker_heading - recipient_heading;
            if (facing < 0) {
                COST(8004EAEC);
                facing = -facing;
            }
        }
    }

    COST(8004EAF0);
    call_with(c, HIT_EFFECTS, 0x8004EB04, recipient_address, attacker_address, kind,
              *(u32 *)guest(strength));

    /* Monsters take double damage on the easiest difficulty. */
    s16 health;
    COST(8004EB04);
    if (recipient->flags & ACTOR_IS_PLAYER) {
        COST(8004EB18);
        R(4) = recipient_address;
        call(c, PLAYER_HIT, 0x8004EB20);
        COST(8004EB20);
    } else {
        COST(8004EB28);
        R(4) = recipient_address;
        R(5) = 0;
        call(c, MONSTER_HIT, 0x8004EB30);
        COST(8004EB30);
        if (!(rules->flags2 & RULES2_NOT_EASY)) {
            COST(8004EB4C);
            if (!(rules->flags & RULES_DIFFICULTY)) {
                COST(8004EB60);
                health = (s16)(recipient->health - 2 * damage);
                goto set_health;
            }
        }
    }
    COST(8004EB6C);
    health = (s16)(recipient->health - damage);
set_health:
    nc_hook_replay_damage_hit(recipient_address, attacker_address, health, (u32)damage);
    COST(8004EB78);
    recipient->health = health;

    if (kind - 24 < 9) {
        /* Hurt by the surroundings. */
        COST(8004EB8C);
        R(4) = recipient_address;
        call(c, RESET_HIT_ANIMATION, 0x8004EB94);
        COST(8004EB94);
        recipient->hits = 0;
        call_with(c, SET_ACTOR_STATE, 0x8004EBA4, recipient_address, STATE_HURT, R(6), R(7));
        COST(8004EBA4);
        if (recipient->health > 0)
            goto done;
        COST(8004EBB4);
        if (!(recipient->flags & ACTOR_IS_PLAYER))
            goto monster_dies;
        break_link(c, recipient, BLOCK(8004EBC8), BLOCK(8004EBD4), BLOCK(8004EBE0));
        goto player_dies;
    }

    COST(8004EC04);
    if (push) {
        /* In some modes a harmless hit on a kind 18 monster is a gentle push. */
        bool harmless = false;
        COST(8004EC0C);
        if (!(rules->flags & RULES_UNK_04000000)) {
            COST(8004EC50);
            COST(8004EC54);
            COST(8004EC58);
        } else {
            COST(8004EC28);
            if (recipient->kind != 18) {
                COST(8004EC54);
                COST(8004EC58);
            } else {
                COST(8004EC38);
                if (damage != 0) {
                    COST(8004EC58);
                } else {
                    COST(8004EC40);
                    harmless = true;
                }
            }
        }
        COST(8004EC60);
        call_with(c, PUSH_ACTOR, 0x8004EC68, recipient_address, push, harmless,
                  harmless ? 0 : (u32)damage);
    }

    COST(8004EC68);
    if (recipient->health <= 0) {
        COST(8004EC78);
        recipient->health = 0;
        if (recipient->flags & ACTOR_IS_PLAYER)
            goto player_dies;
        goto monster_dies;
    }

    /* Still alive. Kinds 40-51 are special hits. */
    COST(8004ECD0);
    if (kind == 40)
        goto done;
    COST(8004ECD8);
    if (kind == 43) {
        COST(8004ECE0);
        R(4) = recipient_address;
        call(c, UNK_800362E4, 0x8004ECE8);
        COST(8004ECE8);
        recipient->hits = 0;
    }
    COST(8004ECF0);
    if (kind == 42)
        goto special;
    COST(8004ECF8);
    if (kind == 44)
        goto special_link;
    COST(8004ED00);
    if (kind == 46)
        goto special_link;
    COST(8004ED08);
    if (kind - 48 < 2)
        goto special_link_checked;
    COST(8004ED14);
    if (kind != 51)
        goto ordinary;
special_link:
    COST(8004ED20);
special_link_checked:
    COST(8004ED24);
    break_link(c, recipient, BLOCK(8004ED2C), BLOCK(8004ED40), BLOCK(8004ED4C));
special:
    COST(8004ED6C);
    if (!attacker)
        goto done;
    COST(8004ED74);
    R(4) = recipient_address;
    call(c, UNK_800362E4, 0x8004ED7C);
    COST(8004ED7C);
    R(4) = recipient_address;
    call(c, RESET_HIT_ANIMATION, 0x8004ED84);
    COST(8004ED84);
    recipient->hits = 0;
    goto hurt;

ordinary:
    break_link(c, recipient, BLOCK(8004ED8C), BLOCK(8004EDA0), BLOCK(8004EDAC));
    COST(8004EDCC);
    if (rules->flags & RULES_UNK_04000000) {
        COST(8004EDE8);
        if (recipient->kind == 18) {
            COST(8004EDF8);
            if (damage == 0)
                goto done;
        }
    }
    COST(8004EE00);
    R(4) = recipient_address;
    call(c, RESET_HIT_ANIMATION, 0x8004EE08);

    /* Count hits in a row, unless the attacker is itself in reactions 16-31. */
    COST(8004EE08);
    if (attacker) {
        COST(8004EE10);
        if ((u32)attacker->reaction - 16 >= 16) {
            COST(8004EE28);
            recipient->last_hit_time = g_game_clock;
            recipient->hits++;
        }
    }

    COST(8004EE40);
    if (recipient->flags & ACTOR_IS_PLAYER) {
        /* The player: kind 41, or a second hit in a row from behind, hurts; a second hit in a
         * row from the front knocks back. */
        COST(8004EE54);
        if (kind == 41)
            goto hurt_again;
        COST(8004EE5C);
        if (recipient->hits >= 2) {
            COST(8004EE70);
            if (facing > 0x4000)
                goto hurt_again;
            COST(8004EE78);
            recipient->reaction = REACTION_10;
            recipient->hits = 0;
            recipient->unk_38E = 0;
            recipient->unk_39B = 0;
            goto clear_reaction_bits;
        }
    } else {
        /* A monster: kind 41 or a fifth hit in a row hurts, unless the mode says otherwise. */
        COST(8004EE94);
        if (kind != 41) {
            COST(8004EE9C);
            if (recipient->hits != 5)
                goto choose;
        }
        COST(8004EEAC);
        if (!(rules->flags & RULES_UNK_04000000))
            goto hurt_again;
    }

choose:
    COST(8004EEC8);
    if (recipient->flags & ACTOR_IS_PLAYER) {
        const bool always_9 = recipient->flags & ACTOR_ALWAYS_REACTION_9;
        COST(8004EEDC);
        if (facing <= 0x4000) {
            /* From the front. */
            COST(8004EF74);
            if (kind == 39)
                goto set_reaction_9;
            COST(8004EF7C);
            if (!always_9) {
                COST(8004EF84);
                reaction = REACTION_10;
            }
            goto set_reaction;
        }
        /* From behind: a hit as strong as kind 23 of the player's row knocks down. */
        COST(8004EEE4);
        const s32 strong = g_damage_table[recipient->kind].by_kind[23] * 4096 / 255;
        if (damage >= strong) {
            COST(8004EF38);
            if (!always_9) {
                COST(8004EF40);
                reaction = REACTION_34;
            }
            goto set_reaction;
        }
        COST(8004EF48);
        if (!attacker)
            goto set_reaction_9;
        COST(8004EF50);
        if (always_9)
            goto set_reaction;
        COST(8004EF58);
        if (!(attacker->flags3 & ACTOR3_UNK_800000))
            goto set_reaction_9;
        COST(8004EF6C);
        recipient->reaction = REACTION_34;
        goto reaction_set;
    }

    COST(8004EF8C);
    if (kind == 0) {
        COST(8004EFFC);
        if (!(recipient->flags & ACTOR_ALWAYS_REACTION_9)) {
            COST(8004F004);
            reaction = REACTION_10;
        }
        goto set_reaction;
    }
    COST(8004EF94);
    if (attacker) {
        COST(8004EF9C);
        if (attacker->flags1 & ACTOR1_UNK_01) {
            COST(8004EFB0);
            if (!(rules->flags & RULES_UNK_04000000))
                goto hurt_again;
        }
    }
    COST(8004EFE4);
    recipient->reaction = REACTION_9;
    recipient->flags1 |= ACTOR1_UNK_10;
    goto reaction_set;

hurt_again:
    COST(8004EFCC);
    recipient->hits = 0;
hurt:
    COST(8004EFD0);
    call_with(c, SET_ACTOR_STATE, 0x8004EFDC, recipient_address, STATE_HURT, R(6), R(7));
    COST(8004EFDC);
    goto done;

player_dies:
    COST(8004EC8C);
    R(4) = recipient_address;
    call(c, UNK_800362E4, 0x8004EC94);
    COST(8004EC94);
    call_with(c, ENTER_DEATH_STATE, 0x8004ECA4, recipient_address, STATE_DEAD, 0x00100000, R(7));
    COST(8004ECA4);
    goto done;

monster_dies:
    COST(8004ECAC);
    call_with(c, ENTER_DEATH_STATE, 0x8004ECBC, recipient_address, STATE_DEAD, 0x00080000, R(7));
    COST(8004ECBC);
    call_with(c, REFILL_HIT_ADRENALINE, 0x8004ECC8, recipient_address, kind, R(6), R(7));
    COST(8004ECC8);
    goto done;

set_reaction_9:
    COST(8004F00C);
    reaction = REACTION_9;
set_reaction:
    COST(8004F010);
    recipient->reaction = (u8)reaction;
reaction_set:
    COST(8004F014);
    recipient->unk_39B = 0;
    recipient->unk_38E = 0;
clear_reaction_bits:
    COST(8004F024);
    recipient->flags3 &= ~(u32)ACTOR3_REACTION_BITS;
done:
    COST(8004F02C);
    return leave(c, frame);
}
