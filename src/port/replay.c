#include "port/replay.h"

#include "port/game_vars.h"
#include "port/input.h"
#include "port/runtime.h"

#include <stdlib.h>
#include <string.h>

typedef struct ScriptStep {
    unsigned first, last;
    u16 buttons;
} ScriptStep;

typedef struct InputScript {
    ScriptStep steps[256];
    unsigned count, end;
} InputScript;

static InputScript boot, level;
static unsigned level_frame;
static unsigned hits_dealt, hits_taken;
static bool trace_damage, hash_state;

void nc_hook_replay_damage_select(CPUState *c) {
    if (trace_damage && level_frame)
        NC_LOG("damage-select frame=%u ra=%08x a0=%08x a1=%08x a2=%08x a3=%08x", level_frame + 1,
               c->r[31], c->r[4], c->r[5], c->r[6], c->r[7]);
}

void nc_hook_replay_damage_hit(u32 recipient, u32 attacker, s16 after, u32 damage) {
    if (!level_frame)
        return;
    u32 player = MEM_R32(ADDR_PLAYER_ACTOR);
    s16 before = (s16)MEM_R16(recipient + ACTOR_HEALTH_OFFSET);
    if (after >= before)
        return;
    if (recipient == player && attacker && attacker != player)
        hits_taken++;
    else if (attacker == player && recipient != player)
        hits_dealt++;
    else
        return;
    if (trace_damage)
        NC_LOG("damage-hit frame=%u %s attacker=%08x recipient=%08x base=%08x hp=%d->%d",
               level_frame + 1, recipient == player ? "taken" : "dealt", attacker, recipient,
               damage, before, after);
}

/* config/hooks.txt at 8004EB78: s1 is the recipient, s3 the attacker, s4 the damage and v0 the
 * new health. */
void nc_hook_replay_damage(CPUState *c) {
    nc_hook_replay_damage_hit(c->r[17], c->r[19], (s16)c->r[2], c->r[20]);
}

static void read_script(InputScript *script, const char *path) {
    if (!path) {
        return;
    }
    FILE *f = fopen(path, "r");
    if (!f) {
        return;
    }
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *first = strtok(line, " \t\r\n");
        if (!first || first[0] == '#') {
            continue;
        }
        if (script->count == sizeof script->steps / sizeof script->steps[0]) {
            break;
        }
        ScriptStep *step = &script->steps[script->count++];
        step->first = (unsigned)atoi(first);
        char *last = strtok(NULL, " \t\r\n");
        step->last = last ? (unsigned)atoi(last) : step->first;
        if (step->last > script->end) {
            script->end = step->last;
        }
        char *button;
        while ((button = strtok(NULL, " \t\r\n")) != NULL) {
            for (int i = 0; i < INPUT_BUTTON_COUNT; i++) {
                if (strcmp(button, input_buttons[i].id) == 0) {
                    step->buttons |= input_buttons[i].bit;
                }
            }
        }
    }
    fclose(f);
}

/* A movie stores consecutive VBlanks with the same digital pad mask. Split long
 * holds into bounded runs so recording uses constant memory and regularly flushes. */
static FILE *reader, *writer;
static unsigned run_length, run_buttons;
static const char movie_header[] = "NC-PAD 1";

static void write_run(void) {
    if (run_length &&
        (fprintf(writer, "%u %04x\n", run_length, run_buttons) < 0 || fflush(writer) != 0)) {
        NC_FATAL("cannot write input recording");
    }
    run_length = 0;
}

static void finish_recording(void) {
    write_run();
    if (fputs("end\n", writer) == EOF || fclose(writer) != 0) {
        NC_FATAL("cannot finish input recording");
    }
}

bool replay_movie_active(void) {
    return reader || writer;
}

u16 replay_pad(u16 buttons) {
    if (writer) {
        if (buttons != run_buttons || run_length == 120)
            write_run();
        run_buttons = buttons;
        run_length++;
    } else if (reader) {
        if (!run_length) {
            char line[64], extra;
            if (!fgets(line, sizeof line, reader))
                NC_FATAL("input movie ended before its end marker");
            if (!strcmp(line, "end\n"))
                exit(EXIT_SUCCESS);
            if (sscanf(line, "%3u %4x %c", &run_length, &run_buttons, &extra) != 2 || !run_length ||
                run_length > 120)
                NC_FATAL("invalid input movie run: %s", line);
        }
        run_length--;
        buttons = (u16)run_buttons;
    }
    return buttons;
}

/* Words left out of the hash (NC_REPLAY_HASH_SKIP=<addr>,<addr>,...): readings of hardware
 * timers, which depend on the exact cycle an interrupt arrived at. */
static u32 skipped[16];
static unsigned skipped_count;

static void read_skips(void) {
    const char *list = getenv("NC_REPLAY_HASH_SKIP");
    while (list && *list && skipped_count < sizeof skipped / sizeof skipped[0]) {
        char *end;
        skipped[skipped_count++] = (u32)strtoul(list, &end, 16) & (RAM_SIZE - 1) & ~3u;
        list = *end == ',' ? end + 1 : NULL;
    }
}

bool replay_init(const char *record, const char *play) {
    trace_damage = getenv("NC_TRACE_DAMAGE") != NULL;
    hash_state = getenv("NC_REPLAY_HASH") != NULL;
    read_skips();
    if (record && play) {
        NC_LOG("Choose either --record-input or --play-input");
        return false;
    }
    if (play) {
        char header[32];
        reader = fopen(play, "r");
        if (!reader || !fgets(header, sizeof header, reader) ||
            strncmp(header, movie_header, strlen(movie_header)) ||
            strcmp(header + strlen(movie_header), "\n")) {
            NC_LOG("Cannot read NC-PAD movie: %s", play);
            return false;
        }
        if (getenv("NC_INPUT") || getenv("NC_LEVEL_INPUT")) {
            NC_LOG("--play-input cannot be combined with another input script");
            return false;
        }
    }
    if (record) {
        writer = fopen(record, "wx");
        if (!writer || fprintf(writer, "%s\n", movie_header) < 0) {
            NC_LOG("Cannot create new input recording: %s", record);
            return false;
        }
        atexit(finish_recording);
    }
    read_script(&boot, getenv("NC_INPUT"));
    const char *path = getenv("NC_LEVEL_INPUT");
    if (path) {
        read_script(&level, path);
        if (!level.end) {
            NC_FATAL("missing or empty level replay %s", path);
        }
    }
    return true;
}

bool replay_level_enabled(void) {
    return level.end != 0 || reader;
}

u16 replay_input(void) {
    static unsigned vblank; /* Input scripts advance even across a save-state restore. */
    vblank++;
    const InputScript *script = level_frame ? &level : &boot;
    unsigned frame = level_frame ? level_frame : vblank;
    u16 buttons = 0;
    for (unsigned i = 0; i < script->count; i++) {
        const ScriptStep *step = &script->steps[i];
        if (frame >= step->first && frame <= step->last) {
            buttons |= step->buttons;
        }
    }
    return buttons;
}

static u64 hash_bytes(u64 h, const u8 *bytes, size_t size) {
    for (size_t i = 0; i < size; i++)
        h = (h ^ bytes[i]) * 0x100000001b3ull;
    return h;
}

/* FNV-1a over main RAM and the live part of the scratchpad: two builds whose routines differ
 * only in where they poll must agree on it at every level update. The game's stack is in the
 * scratchpad; what lies below sp is dead, and a readable routine that keeps its locals in C
 * variables leaves different leftovers there. The clock is left out: an interrupt is delivered
 * at the next poll, so a busy-wait for VBlank can end a few cycles apart (each readable
 * routine's own cycle total is checked by tests/psx2_game.c). */
static u64 state_hash(void) {
    static u8 ram[RAM_SIZE];
    memcpy(ram, nc_ram, RAM_SIZE);
    for (unsigned i = 0; i < skipped_count; i++)
        memset(ram + skipped[i], 0, 4);
    u64 h = hash_bytes(0xcbf29ce484222325ull, ram, RAM_SIZE);
    u32 live = nc_cpu.r[29] - SCRATCH_BASE;
    if (live > SCRATCH_SIZE)
        live = 0;
    return hash_bytes(h, nc_scratch + live, SCRATCH_SIZE - live);
}

/* NC_REPLAY_DUMP=<frame>: write the clock, sp, RAM and scratchpad at that level frame to
 * replay-<frame>.bin in the working directory, to find where two builds' states differ. */
static void dump_state(void) {
    static long at = -1;
    if (at == -1) {
        const char *env = getenv("NC_REPLAY_DUMP");
        at = env ? strtol(env, NULL, 10) : 0;
    }
    if (at <= 0 || level_frame != (unsigned)at)
        return;
    char name[64];
    snprintf(name, sizeof name, "replay-%u.bin", level_frame);
    FILE *f = fopen(name, "wb");
    if (!f)
        NC_FATAL("cannot write %s", name);
    const u64 now = nc_now(&nc_cpu);
    fwrite(&now, sizeof now, 1, f);
    fwrite(&nc_cpu.r[29], sizeof nc_cpu.r[29], 1, f);
    fwrite(nc_ram, 1, RAM_SIZE, f);
    fwrite(nc_scratch, 1, SCRATCH_SIZE, f);
    fclose(f);
}

void replay_level_frame(void) {
    if (!replay_level_enabled()) {
        return;
    }
    /* Record the state before applying this frame's input on the next VBlank. */
    level_frame++;
    NC_LOG("replay %u %u %d %d %d %d %u %u", level_frame, (unsigned)MEM_R16(ADDR_PLAYER_HEADING),
           (s32)MEM_R32(ADDR_PLAYER_X), (s32)MEM_R32(ADDR_PLAYER_Z), (s16)MEM_R16(ADDR_ADRENALINE),
           (s16)MEM_R16(MEM_R32(ADDR_PLAYER_ACTOR) + ACTOR_HEALTH_OFFSET), hits_dealt, hits_taken);
    if (hash_state)
        NC_LOG("replay-hash %u %016llx", level_frame, (unsigned long long)state_hash());
    dump_state();
    if (level.end && level_frame > level.end) {
        exit(EXIT_SUCCESS);
    }
}
