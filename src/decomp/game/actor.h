/* Game structures in guest RAM, as far as they are understood. Unknown fields are unk_<offset>;
 * flag names describe what the code seen so far does with them. */
#ifndef NC_DECOMP_GAME_ACTOR_H
#define NC_DECOMP_GAME_ACTOR_H

#include "decomp/game/readable.h"

#include <stddef.h>

/* Actor.flags */
enum {
    ACTOR_IS_PLAYER = 0x00000001,
    ACTOR_FAST_HEALTH_BAR = 0x00080000, /* the health bar falls twice as fast */
};

/* Actor.flags2 */
enum {
    ACTOR2_DOUBLE_DAMAGE = 0x00100000, /* its hits on the player do double damage */
};

/* A character in the level: the player or a monster. */
typedef struct Actor {
    u32 unk_000; /* nonzero: the adrenaline gauge does not drain */
    u8 unk_004[0x2C8 - 0x004];
    u32 flags; /* ACTOR_* */
    u8 unk_2CC[0x2D0 - 0x2CC];
    u32 flags2; /* ACTOR2_* */
    u8 unk_2D4[0x35A - 0x2D4];
    s16 health;
    u8 unk_35C[0x388 - 0x35C];
    u8 kind; /* row of the per-kind tables (KindStats, damage) */
} Actor;

_Static_assert(offsetof(Actor, flags) == 0x2C8, "Actor.flags");
_Static_assert(offsetof(Actor, flags2) == 0x2D0, "Actor.flags2");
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
    /* flags or flags2: either bit set drains adrenaline at the full rate; with neither, the
     * interval between drains is half as long again. */
    RULES_FULL_DRAIN = 0x00000030,
    RULES2_FULL_DRAIN = 0x08000000,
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
};

static inline GameRules *game_rules(CPUState *c) {
    return guest(*(u32 *)guest(R(28) + 0x244));
}

static inline Actor *actor(u32 address) {
    return address ? guest(address) : NULL;
}

#endif
