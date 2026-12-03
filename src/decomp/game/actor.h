/* Game structures in guest RAM, as far as they are understood. Unknown fields are unk_<offset>;
 * flag names describe what the code seen so far does with them. */
#ifndef NC_DECOMP_GAME_ACTOR_H
#define NC_DECOMP_GAME_ACTOR_H

#include "decomp/game/readable.h"

#include <stddef.h>

/* Actor.flags */
enum {
    ACTOR_IS_PLAYER = 0x00000001,
    ACTOR_CLEARED_BY_HITS = 0x00000100,   /* every hit clears it */
    ACTOR_LINKED = 0x00000200,            /* Actor.linked is set; a hit can break the link */
    ACTOR_ALWAYS_REACTION_9 = 0x00008000, /* its hit reaction is always REACTION_9 */
    ACTOR_FAST_HEALTH_BAR = 0x00080000,   /* the health bar falls twice as fast */
};

/* Actor.flags1 */
enum {
    ACTOR1_UNK_01 = 0x00000001, /* a monster it hits goes to state 13 instead of reacting */
    ACTOR1_UNK_10 = 0x00000010, /* set when a monster takes REACTION_9 */
};

/* Actor.flags3 */
enum {
    ACTOR3_REACTION_BITS = 0x00000018, /* cleared when a new reaction starts */
    ACTOR3_UNK_800000 = 0x00800000,    /* its hits from behind give the player REACTION_34 */
};

/* Actor.reaction values a hit sets; what each animation looks like is not yet known. The player
 * gets 10 from the front, 34 from behind when the hit is strong, and 9 otherwise. */
enum {
    REACTION_9 = 9,
    REACTION_10 = 10,
    REACTION_34 = 34,
};

/* Actor.flags2 */
enum {
    ACTOR2_LINK_BIT = 0x00040000,      /* cleared on the linked actor when the link breaks */
    ACTOR2_DOUBLE_DAMAGE = 0x00100000, /* its hits on the player do double damage */
};

/* A character in the level: the player or a monster. */
typedef struct Actor {
    u32 unk_000; /* nonzero: the adrenaline gauge does not drain */
    u32 linked;  /* another actor (held or holding?), see ACTOR_LINKED */
    u8 unk_008[0x2C8 - 0x008];
    u32 flags;  /* ACTOR_* */
    u32 flags1; /* ACTOR1_* */
    u32 flags2; /* ACTOR2_* */
    u8 unk_2D4[0x320 - 0x2D4];
    u32 last_hit_time; /* g_game_clock at the last counted hit */
    u8 unk_324[0x330 - 0x324];
    u32 flags3; /* ACTOR3_* */
    u8 unk_334[0x35A - 0x334];
    s16 health;
    u8 unk_35C[0x388 - 0x35C];
    u8 kind; /* row of the per-kind tables (KindStats, damage) */
    u8 unk_389;
    u8 reaction; /* the hit reaction it plays (REACTION_*) */
    u8 unk_38B;
    u8 hits; /* hits taken in a row */
    u8 unk_38D;
    u8 unk_38E;
    u8 unk_38F[0x39B - 0x38F];
    u8 unk_39B;
} Actor;

_Static_assert(offsetof(Actor, flags) == 0x2C8, "Actor.flags");
_Static_assert(offsetof(Actor, flags1) == 0x2CC, "Actor.flags1");
_Static_assert(offsetof(Actor, flags2) == 0x2D0, "Actor.flags2");
_Static_assert(offsetof(Actor, last_hit_time) == 0x320, "Actor.last_hit_time");
_Static_assert(offsetof(Actor, flags3) == 0x330, "Actor.flags3");
_Static_assert(offsetof(Actor, reaction) == 0x38A, "Actor.reaction");
_Static_assert(offsetof(Actor, hits) == 0x38C, "Actor.hits");
_Static_assert(offsetof(Actor, unk_39B) == 0x39B, "Actor.unk_39B");
_Static_assert(offsetof(Actor, health) == 0x35A, "Actor.health");
_Static_assert(offsetof(Actor, kind) == 0x388, "Actor.kind");

/* Per-kind constants, 8 bytes a row (at 0x800D4A80). */
typedef struct KindStats {
    u8 max_health; /* full health is max_health * 4096 / 255 */
    u8 unk_1[7];
} KindStats;

_Static_assert(sizeof(KindStats) == 8, "KindStats");

/* A row of the damage table: per hit kind, a strength out of 255 (the attacker's row) or a
 * percentage the player's hits are scaled by (the monster's row). */
typedef struct DamageRow {
    u8 by_kind[52];
} DamageRow;

_Static_assert(sizeof(DamageRow) == 52, "DamageRow");

/* The rules of the current game mode, at *(gp + 0x244). */
typedef struct GameRules {
    u32 flags;
    u32 flags2;
} GameRules;

enum {
    /* The difficulty, it seems: with neither bit set (easy?) the interval between adrenaline
     * drains is half as long again and monsters take double damage. */
    RULES_DIFFICULTY = 0x00000030,
    RULES2_NOT_EASY = 0x08000000,
    /* Modes without adrenaline: no gauge and no drain. The game tests these one by one. With
     * RULES_NO_ADRENALINE_1, hits on the player take their strength from the player's own row
     * of the damage table instead of the attacker's. */
    RULES_NO_ADRENALINE_1 = 0x07800000,
    RULES2_NO_ADRENALINE_2 = 0x00001000,
    RULES_NO_ADRENALINE_3 = 0xC0009840,
    RULES2_NO_ADRENALINE_4 = 0x00000040,
    /* flags2: the drain timer runs but the gauge never goes down. */
    RULES2_NO_DRAIN = 0x00000008,
    /* flags: hits with no attacker do monsters no harm. */
    RULES_HARMLESS_SURROUNDINGS = 0x01000000,
    /* flags2: monsters hurt each other at full strength (otherwise half). */
    RULES2_FULL_MONSTER_DAMAGE = 0x80000000,
    /* flags: harmless hits do not interrupt kind 18 monsters, and other hits behave differently
     * (see nc_apply_hit). */
    RULES_UNK_04000000 = 0x04000000,
};

static inline GameRules *game_rules(CPUState *c) {
    return guest(*(u32 *)guest(R(28) + 0x244));
}

static inline Actor *actor(u32 address) {
    return address ? guest(address) : NULL;
}

#endif
