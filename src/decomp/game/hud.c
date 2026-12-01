/* The health bar and adrenaline gauge. */
#include "decomp/game/hud.h"
#include "decomp/game/globals.h"
#include "port/patches.h"

/* Draws the health bar (0x800557CC): a0 = bar length, a1 = the part just lost, a2 = alpha,
 * a3 = 0x8000. Draws the adrenaline gauge (0x8005520C): a0 = gauge length, a1 = rules.flags,
 * a2 = adrenaline. 0x8004FA94 kills an actor (a0); 0x800562A0 resets the HUD flags. */
enum {
    DRAW_HEALTH_BAR = 0x800557CCu,
    DRAW_ADRENALINE_GAUGE = 0x8005520Cu,
    KILL_ACTOR = 0x8004FA94u,
    CLEAR_ADRENALINE_HUD = 0x800562A0u,
};

/* Bring the shown health toward the player's health by 8 a frame (16 when it falls fast)
 * without passing it. */
static void follow_health(CPUState *c, Actor *player) {
    const s16 shown = g_health_shown;
    COST(80055B04);
    if (player->health == shown)
        return;
    COST(80055B20);
    const u32 step = (g_ticks - g_last_ticks) << 3;
    const bool falling = player->health < shown;
    if (falling) {
        COST(80055B2C);
        g_health_shown = (s16)(shown - step);
        if (player->flags & ACTOR_FAST_HEALTH_BAR) {
            COST(80055B64);
            g_health_shown = (s16)(shown - 2 * step);
        }
        COST(80055B68);
    } else {
        COST(80055B78);
        g_health_shown = (s16)(shown + step);
    }
    COST(80055BAC);
    if (falling ? player->health >= g_health_shown : g_health_shown >= player->health) {
        COST(80055BB8);
        g_health_shown = player->health;
    }
}

/* The same for the adrenaline gauge. */
static void follow_adrenaline(CPUState *c) {
    const s16 target = g_adrenaline, shown = g_adrenaline_shown;
    COST(80055CB4);
    if (target == shown)
        return;
    COST(80055CD0);
    const u32 step = (g_ticks - g_last_ticks) << 3;
    const bool falling = target < shown;
    if (falling) {
        COST(80055CDC);
        g_adrenaline_shown = (s16)(shown - step);
    } else {
        COST(80055D14);
        g_adrenaline_shown = (s16)(shown + step);
    }
    COST(80055D48);
    if (falling ? g_adrenaline_shown < target : target < g_adrenaline_shown) {
        COST(80055D50);
        g_adrenaline_shown = target;
    }
}

static void draw_health_bar(CPUState *c, Actor *player) {
    /* Bar lengths are out of 90 (0x7F = 127 with the + 1). */
    const s32 full = g_kind_stats[player->kind].max_health * 4096 / 255;
    const s32 health = player->health, shown = g_health_shown;
    COST(80055BBC);
    s32 length = checked_div(c, 90 * health, full, 0x80055C20);
    s32 lost = 0;
    COST(80055C3C);
    if (health < shown) {
        COST(80055C4C);
        lost = checked_div(c, 90 * (shown - health), full, 0x80055C6C);
        COST(80055C88);
    } else {
        COST(80055C94);
    }
    COST(80055C9C);
    R(4) = (u32)(length + 1);
    R(5) = (u32)lost;
    R(6) = (u32)(0x80 - g_hud_fade);
    R(7) = 0x8000;
    call(c, DRAW_HEALTH_BAR, 0x80055CB4);
}

/* Once a frame while the gauge is up, adrenaline goes down by one per drain interval. */
static void drain_adrenaline(CPUState *c) {
    const GameRules *rules = game_rules(c);
    s32 interval = g_drain_interval;
    COST(80055E04);
    if (!(rules->flags2 & RULES2_FULL_DRAIN)) {
        COST(80055E24);
        if (!(rules->flags & RULES_FULL_DRAIN)) {
            COST(80055E38);
            interval += interval / 2;
        }
    }
    const u32 now = g_game_clock;
    COST(80055E44);
    if ((s32)(now - g_last_drain) <= interval)
        return;
    COST(80055E6C);
    if (rules->flags2 & RULES2_NO_DRAIN)
        return;
    COST(80055E88);
    g_last_drain = now;
    /* The no-adrenaline patch skips the decrement (config/patches.txt: 80055E94). */
    s16 left = nc_flag_no_adrenaline ? g_adrenaline : (s16)(g_adrenaline - 1);
    g_adrenaline = left;
    if (left < 0) {
        COST(80055EAC);
        g_adrenaline = 0;
    }
}

/* With the gauge empty, health drains by 4 a frame; once the bar shows none, the player dies. */
static void starve(CPUState *c, Actor *player, u32 player_address) {
    COST(80055EC8);
    if (g_health_shown == 0) {
        COST(80055EDC);
        R(4) = player_address;
        call(c, KILL_ACTOR, 0x80055EE4);
        COST(80055EE4);
        call(c, CLEAR_ADRENALINE_HUD, 0x80055EEC);
        COST(80055EEC);
    } else {
        COST(80055EF4);
        if (player->health != 0) {
            COST(80055F04);
            player->health -= 4;
            if (player->health < 0) {
                COST(80055F18);
                player->health = 0;
            }
        }
    }
    COST(80055F1C);
    g_hud_flags |= HUD_SHOW_GAUGES;
}

/* Once a level frame: animate and draw both gauges, run the adrenaline countdown and, when it
 * is spent, drain the player's health. PSX2.EXE 80055AE8 (returns nothing) */
bool nc_update_hud_gauges(CPUState *c) {
    const Frame frame = enter(c, 0x48);
    const u32 player_address = g_player_actor;
    Actor *player = actor(player_address);
    COST(80055AE8);
    if (player) {
        follow_health(c, player);
        draw_health_bar(c, player);
        follow_adrenaline(c);

        /* Gauge length out of 88 (rounded toward zero). */
        const s32 length = g_adrenaline_shown * 88 / 256;
        const GameRules *rules = game_rules(c);
        COST(80055D58);
        if (g_adrenaline_shown * 88 < 0)
            COST(80055D80);
        COST(80055D84);
        if (rules->flags & RULES_NO_ADRENALINE_1)
            goto done;
        COST(80055DA0);
        if (rules->flags2 & RULES2_NO_ADRENALINE_2)
            goto done;
        COST(80055DB4);
        if (rules->flags & RULES_NO_ADRENALINE_3)
            goto done;
        COST(80055DC4);
        if (rules->flags2 & RULES2_NO_ADRENALINE_4)
            goto done;

        /* The no-adrenaline patch skips the draw (config/patches.txt: 80055DCC); the patched
         * jal and its delay slot cost the same. */
        COST(80055DCC);
        if (!nc_flag_no_adrenaline) {
            R(4) = (u32)length;
            R(5) = rules->flags;
            R(6) = (u32)(s32)g_adrenaline;
            call(c, DRAW_ADRENALINE_GAUGE, 0x80055DD4);
        }

        COST(80055DD4);
        COST(80055DDC);
        if (player->unk_000 != 0 || (COST(80055DEC), g_level_flags & LEVEL_NO_DRAIN)) {
            COST(80055F38);
            g_last_drain = g_game_clock;
        } else {
            drain_adrenaline(c);
            COST(80055EB4);
            if (g_adrenaline == 0)
                starve(c, player, player_address);
        }
    }
done:
    COST(80055F48);
    return leave(c, frame);
}
