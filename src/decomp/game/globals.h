/* PSX2.EXE globals used by readable routines, as lvalues in guest RAM. */
#ifndef NC_DECOMP_GAME_GLOBALS_H
#define NC_DECOMP_GAME_GLOBALS_H

#include "decomp/game/actor.h"

#define GLOBAL(type, address) (*(type *)guest(address))

#define g_game_clock GLOBAL(u32, 0x8008EF10u) /* time the drain interval is measured in */
/* g_ticks - g_last_ticks: the frames since the last update. */
#define g_ticks GLOBAL(u32, 0x8008EF18u)
#define g_last_ticks GLOBAL(u32, 0x800CC02Cu)

#define g_hud_flags GLOBAL(u16, 0x800CBFF8u)
#define g_hud_fade GLOBAL(s16, 0x800CBFFEu)     /* the health bar is drawn at 0x80 - g_hud_fade */
#define g_health_shown GLOBAL(s16, 0x800CC004u) /* the health bar, catching up with health */
#define g_adrenaline_shown GLOBAL(s16, 0x800CC010u) /* likewise for the adrenaline gauge */
#define g_adrenaline GLOBAL(s16, 0x800CC012u)       /* countdown; at 0 health drains */
#define g_last_drain GLOBAL(u32, 0x800CC038u)       /* g_game_clock when the gauge last went down */
#define g_drain_interval GLOBAL(s32, 0x800D4C10u)
#define g_level_flags GLOBAL(u16, 0x800D779Cu)

#define g_player_actor GLOBAL(u32, 0x800CE9C4u)
/* 1-3: the player's melee hits do 120, 140 or 150 percent damage. */
#define g_player_attack_bonus GLOBAL(s16, 0x800CBFF6u)
/* Per actor kind (Actor.kind), the strength of each kind of hit. */
#define g_damage_table ((DamageRow *)guest(0x800D42C8u))
#define g_kind_stats ((KindStats *)guest(0x800D4A80u))

/* g_hud_flags */
enum {
    HUD_SHOW_GAUGES = 0x0028, /* set while health drains */
};

/* g_level_flags */
enum {
    LEVEL_NO_DRAIN = 0x0050, /* the drain timer keeps restarting */
};

#endif
