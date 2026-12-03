/* Generic equivalence test for the PSX2.EXE game routines in src/decomp/psx2_game*.c.
 *
 * Every routine is run natively and through the interpreter from the same machine state,
 * for many random states and budgets, and the whole CPU state (registers, RAM, scratchpad,
 * budget, clock) must match. Each routine must also decline without side effects when the
 * budget is 1. Argument and pointer registers, $gp and $sp point into a RAM region filled
 * with a mix of zeros, small signed values and pointers back into the region, so routines
 * that follow pointers stay inside it. */

#include "decomp/game/readable.h"
#include "decomp/psx2_game.h"
#include "port/bios.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/hw/hw.h"
#include "port/patches.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "credits_compare.h"
#include "readable_compare.h"

/* Instruction-for-instruction routines must match the original's every step; readable ones
 * (src/decomp/game) its results (readable_compare.h). */
typedef enum { EXACT, READABLE_RESULT, READABLE_NO_RESULT } Kind;

typedef struct {
    u32 entry;
    bool (*routine)(CPUState *);
    Kind kind;
} Routine;

#define ROUTINE(entry, fn) {entry, fn, EXACT},
#define READABLE(entry, fn) {entry, fn, READABLE_RESULT},
#define READABLE_VOID(entry, fn) {entry, fn, READABLE_NO_RESULT},
static const Routine routines[] = {
#include "psx2_game_routines.h"
};
#undef ROUTINE
#undef READABLE
#undef READABLE_VOID

/* The original blocks each readable routine charges (tools/block_costs.py). */
typedef struct {
    u32 function;
    unsigned count;
    const u32 *blocks;
} Blocks;

#define BLOCKS(function, ...)                                                                      \
    {function, sizeof((const u32[]){__VA_ARGS__}) / sizeof(u32), (const u32[]){__VA_ARGS__}},
static const Blocks readable_blocks[] = {
#include "readable_blocks.h"
};
#undef BLOCKS

/* Blocks charged so far in this process (each routine is checked in its own child). */
static u32 blocks_seen[4096];
static unsigned blocks_seen_count;

static void block_seen(u32 address) {
    static int trace = -1;
    if (trace < 0)
        trace = getenv("NC_TEST_BLOCKS") != NULL;
    if (trace)
        fprintf(stderr, "  block %08X\n", address);
    for (unsigned i = 0; i < blocks_seen_count; i++)
        if (blocks_seen[i] == address)
            return;
    if (blocks_seen_count < sizeof blocks_seen / sizeof blocks_seen[0])
        blocks_seen[blocks_seen_count++] = address;
}

/* Every block a readable routine charges must run on some input, or prepare() does not reach
 * it and its cost and effects are unchecked. */
static bool every_block_reached(u32 entry, bool report) {
    for (unsigned i = 0; i < sizeof readable_blocks / sizeof readable_blocks[0]; i++) {
        const Blocks *b = &readable_blocks[i];
        if (b->function != entry)
            continue;
        bool all = true;
        for (unsigned k = 0; k < b->count; k++) {
            bool seen = false;
            for (unsigned j = 0; j < blocks_seen_count && !seen; j++)
                seen = blocks_seen[j] == b->blocks[k];
            if (!seen) {
                if (report)
                    printf("psx2_exe %08X: block %08X never ran\n", entry, b->blocks[k]);
                all = false;
            }
        }
        return all;
    }
    return true;
}

enum { REGION = 0x80180000u, REGION_SIZE = 0x40000u };

/* The game's uninitialized globals follow the executable image. Odd seeds randomize them
 * too, so routines that branch on a global take both paths. */
enum { GLOBALS = 0x8008f000u, GLOBALS_END = 0x80100000u };

static u32 seed;
static u32 next(void) {
    seed = seed * 1103515245u + 12345u;
    return seed >> 1 ^ seed << 17;
}

static u32 pointer(void) {
    return (REGION + next() % (REGION_SIZE - 0x2000)) & ~3u;
}

/* A value a routine may load and then follow: zero, a small signed number, a flag pattern
 * that keeps the top bits clear, or a pointer into the region. */
static u32 value(void) {
    switch (next() % 6) {
    case 0:
        return 0;
    case 1:
        return (u32)((s32)(s16)next() >> (next() % 12));
    case 2:
        return next() & 0x00ffffffu;
    default:
        return pointer();
    }
}

static u8 globals[GLOBALS_END - GLOBALS];

/* RAM and scratchpad as loaded, restored before each routine so that a routine's random
 * stores cannot change the code or data the next routine's callees run on. */
static u8 image[RAM_SIZE], scratch_image[SCRATCH_SIZE];

static void fill_region(bool randomize_globals) {
    for (u32 a = REGION; a < REGION + REGION_SIZE; a += 4)
        MEM_W32(a, value());
    for (u32 a = GLOBALS; a < GLOBALS_END; a += 4)
        if (randomize_globals)
            MEM_W32(a, value());
        else
            memcpy(nc_ram + (a & (RAM_SIZE - 1)), globals + (a - GLOBALS), 4);
    /* The alternate stack the game switches to through SetSp (80073DAC) for trigger scripts
     * must lie in free memory, or random seeds run the guest on a garbage stack. */
    MEM_W32(0x8008f050u, REGION + 0x30000u);
}

static CPUState state(int budget) {
    CPUState c = {0};
    for (unsigned r = 1; r < 32; r++)
        c.r[r] = next();               /* registers a routine only overwrites: any bit pattern */
    for (unsigned r = 2; r <= 25; r++) /* values a routine may read or follow */
        c.r[r] = value();
    for (unsigned r = 4; r <= 7; r++) /* arguments: mostly pointers */
        if (next() % 3)
            c.r[r] = pointer();
    c.r[28] = REGION + 0x1000;              /* $gp */
    c.r[29] = REGION + REGION_SIZE - 0x100; /* $sp */
    c.r[31] = 0x80010000;                   /* return into the launcher */
    c.budget = budget;
    return c;
}

/* A small acyclic hierarchy of 0x60-byte nodes linked like the game's model trees, by the next
 * sibling at +4 and the first child at +0xC; every other field keeps its random contents. */
static u32 tree_node(u32 *free, int depth) {
    const u32 node = *free;
    *free += 0x60;
    MEM_W32(node + 4, 0);
    MEM_W32(node + 0xc, 0);
    if (depth > 0 && next() % 2)
        MEM_W32(node + 0xc, tree_node(free, depth - 1));
    if (depth > 0 && next() % 2)
        MEM_W32(node + 4, tree_node(free, depth - 1));
    return node;
}

static u32 tree(void) {
    u32 free = pointer();
    return tree_node(&free, 3);
}

/* A loop count: -1 to 6. */
static u32 count(void) {
    return (u32)((s32)(next() % 8) - 1);
}

/* A level coordinate inside the 64 x 64 grid of 512-unit cells. */
static u32 coordinate(void) {
    return next() % 0x8000;
}

/* The level grid at 0x800D0074 that 0x80024B70 walks, and the zone records at 0x8008F0C8: every
 * cell list ends after a few zones, and half the zones sit around (x, y). */
static void level_grid(u32 x, u32 y) {
    const u32 grid = REGION + 0x30000, zones = REGION + 0x33000;
    MEM_W32(0x800d0074u, grid);
    MEM_W32(0x8008f0c8u, zones);
    for (u32 cell = 0; cell < 64 * 64; cell++)
        MEM_W16(grid + 4 + 2 * cell, (u16)(0x2000 + 8 * (cell % 4)));
    for (u32 list = 0; list < 4; list++) {
        const u32 at = grid + 4 + 0x2000 + 8 * list;
        const u32 n = next() % 4;
        for (u32 i = 0; i < n; i++)
            MEM_W16(at + 2 * i, (u16)(next() % 8));
        MEM_W16(at + 2 * n, 0xffff);
    }
    for (u32 z = 0; z < 8; z++) {
        const u32 r = zones + 36 * z;
        const bool near = next() % 2;
        const u32 zx = near ? x : coordinate(), zy = near ? y : coordinate();
        MEM_W16(r + 0xe, (u16)(zx - next() % 0x100));
        MEM_W16(r + 0x10, (u16)(zx + next() % 0x100));
        MEM_W16(r + 0x12, (u16)(zy - next() % 0x100));
        MEM_W16(r + 0x14, (u16)(zy + next() % 0x100));
        MEM_W32(r + 4, next());
        MEM_W32(r + 0x18, next());
        MEM_W32(r + 0x1c, pointer());
    }
}

/* An actor standing inside the level grid: x at +0x27C and z at +0x284, in 1/256 units. */
static void place(u32 actor) {
    MEM_W32(actor + 0x27c, coordinate() << 8);
    MEM_W32(actor + 0x284, coordinate() << 8);
}

/* The player (0x800CE9C4) inside a level grid. */
static void player_in_level(void) {
    const u32 player = pointer();
    MEM_W32(0x800ce9c4u, player);
    place(player);
    level_grid(MEM_R32(player + 0x27c) >> 8, MEM_R32(player + 0x284) >> 8);
}

/* The camera position (0x800D7630 and 0x800D7634, z stored negated) inside the level grid,
 * with the grid around it. */
static void camera_in_level(void) {
    const u32 x = coordinate(), y = coordinate();
    MEM_W16(0x800d7630u, (u16)x);
    MEM_W16(0x800d7634u, (u16)-y);
    level_grid(x, y);
}

/* The stack 0x80073DAC switches to (the word at 0x8008F050): a free stretch of the region. */
static void alternate_stack(void) {
    MEM_W32(0x8008f050u, REGION + 0x2ff00);
}

/* Buffers the renderers write through (ordering table and primitive pointers at 0x8008F044,
 * 0x8008F048, 0x8008F0A8, 0x8008F0AC and 0x8008F104), aimed at free stretches of the region.
 * A best guess at their roles, from how the renderers load them. */
static void render_buffers(void) {
    MEM_W32(0x8008f044u, REGION + 0x20000);
    MEM_W32(0x8008f048u, REGION + 0x24000);
    MEM_W32(0x8008f0a8u, REGION + 0x28000);
    MEM_W32(0x8008f0acu, REGION + 0x2a000);
    MEM_W32(0x8008f104u, REGION + 0x2c000);
}

/* An inactive trigger (first word 0), for which 0x8002D580 returns at once: an active trigger
 * runs the level's scripts, which need the whole game. +0x38 counts the ids at +0x3A. */
static u32 inactive_trigger(u32 *free) {
    const u32 t = *free;
    *free += 0x60;
    MEM_W32(t, 0);
    MEM_W16(t + 0x38, (u16)(next() % 4));
    for (u32 k = 0; k < 4; k++)
        MEM_W16(t + 0x3a + 2 * k, (u16)(next() % 8));
    return t;
}

/* The trigger table at 0x800CF184 (0x140 slots) and the trigger slots at 0x800D4CAC to
 * 0x800D4CE0, a quarter of them holding inactive triggers, with the slot index at 0x800D4C9A
 * in range. */
static void triggers(void) {
    u32 free = REGION + 0x14000;
    for (u32 i = 0; i < 0x140 + 14; i++) {
        const u32 slot = i < 0x140 ? 0x800cf184u + 4 * i : 0x800d4cacu + 4 * (i - 0x140);
        MEM_W32(slot, next() % 4 ? 0 : inactive_trigger(&free));
    }
    MEM_W16(0x800d4c9au, (u16)(next() % 0x30));
}

/* Stack arguments (from sp+0x10) that may be followed: small values or free region space. */
static void stack_arguments(CPUState *c, u32 words) {
    for (u32 i = 0; i < words; i++)
        MEM_W32(c->r[29] + 0x10 + 4 * i,
                next() % 2 ? REGION + 0x10000 + 0x100 * (next() % 64) : next() % 0x100);
}

enum { MAP = REGION + 0x10000u, MAP_RUNS = 0x2000u, POLYGONS = REGION + 0x18000u };

/* A map g2_coordinate inside the collision grid below, away from its edges. */
static u32 g2_coordinate(void) {
    return 0x400 + next() % (58 * 0x200);
}

static void world(void) {
    const u32 grid = MAP + 4;
    const u16 runs[] = {0xffff, 0xffff, 0xffff, (u16)(next() % 4), 0xffff, 0xffff, 0xffff,
                        0xffff, (u16)(next() % 4), (u16)(next() % 4), 0xffff, (u16)(next() % 4),
                        0xffff};
    static const u16 starts[] = {0, 6, 14};
    MEM_W32(0x800d0074u, MAP);
    MEM_W32(0x8008f0c8u, POLYGONS);
    for (u32 i = 0; i < sizeof runs / sizeof runs[0]; i++)
        MEM_W16(grid + MAP_RUNS + 2 * i, runs[i]);
    for (u32 cell = 0; cell < 64 * 64; cell++)
        MEM_W16(grid + 2 * cell, MAP_RUNS + starts[next() % 3]);
    for (u32 p = 0; p < 4; p++) {
        MEM_W32(POLYGONS + 36 * p + 0x1c, pointer());
        MEM_W16(POLYGONS + 36 * p + 0xa, -g2_coordinate());
        MEM_W16(POLYGONS + 36 * p + 0xc, g2_coordinate());
    }
}

/* Put the actor a0 points at on the map: position words 0x27C/0x284 (8 fraction bits) and
 * the small offsets at 0x29C/0x2A0. */
static void g2_place(u32 actor) {
    MEM_W32(actor + 0x27c, g2_coordinate() << 8 | (next() & 0xff));
    MEM_W32(actor + 0x284, g2_coordinate() << 8 | (next() & 0xff));
    MEM_W16(actor + 0x29c, next() % 0x100 - 0x80);
    MEM_W16(actor + 0x2a0, next() % 0x100 - 0x80);
}

/* Give the actor no drawable model: its model slot (halfword 0x3AA, through the tables at
 * 0x800CC102 and 0x800CF184) holds null, so the routines that draw it skip the renderer. */
static void no_model(u32 actor) {
    const u32 slot = next() % 16;
    MEM_W16(actor + 0x3aa, slot);
    MEM_W32(0x800cf184u + 4 * MEM_R16(0x800cc102u + 2 * slot), 0);
}

/* Give the actor a model tree (+0x20, then +4) and an animation record (+0x40) with a frame
 * count (byte 9) and a short joint count (byte 0xB). */
static void animate(u32 actor) {
    const u32 model = pointer(), anim = pointer();
    MEM_W32(actor + 0x20, model);
    MEM_W32(model + 4, tree());
    MEM_W32(actor + 0x40, anim);
    MEM_W8(anim + 9, 1 + next() % 8);
    MEM_W8(anim + 0xb, next() % 40);
}

/* An animation record: frame count (byte 9) and a short joint count (byte 0xB). */
static u32 animation(void) {
    const u32 anim = pointer();
    MEM_W8(anim + 9, 1 + next() % 8);
    MEM_W8(anim + 0xb, next() % 40);
    return anim;
}

/* The whole-actor routines: a map with the actor on it, a model tree, an animation, an empty
 * model slot, no pending move (+0x48), no attached surfaces, short actor lists, an empty
 * actor table at 0x800CEAA0 and a valid ring of recent polygons (see 0x8003D8AC). */
static void quiet_actor(u32 actor) {
    world();
    g2_place(actor);
    animate(actor);
    no_model(actor);
    MEM_W32(actor + 0x48, 0);
    MEM_W32(actor + 0x8c, 0);
    MEM_W32(actor + 0x9c, 0);
    MEM_W32(actor + 0xa0, 0);
    MEM_W32(actor + 0xd4, 0);
    MEM_W32(0x800d4bb0u, count());
    MEM_W32(0x8008eef0u, count());
    for (u32 i = 0; i < 41; i++)
        MEM_W32(0x800ceaa0u + 4 * i, 0);
    MEM_W16(0x800ce9d0u, next() % 20);
    for (u32 i = 0; i < 20; i++)
        MEM_W16(0x8009191cu + 2 * i, next() % 4);
}



/* A word that 8006A96C relocates holds target - base + 1, base the load address at
 * gp+0x330. */
static u32 relocatable(const CPUState *c, u32 target) {
    return target - MEM_R32(c->r[28] + 0x330) + 1;
}

/* A small acyclic node tree for the G3 relocation walkers (next at +4, child at +0xc, the
 * other links clear, flag byte +0x4d unmarked). */
static u32 relocatable_tree(const CPUState *c, unsigned depth) {
    const u32 node = pointer();
    for (u32 k = 0; k < 0x50; k += 4)
        MEM_W32(node + k, 0);
    if (depth && next() % 2)
        MEM_W32(node + 4, relocatable(c, relocatable_tree(c, depth - 1)));
    if (depth && next() % 2)
        MEM_W32(node + 0xc, relocatable(c, relocatable_tree(c, depth - 1)));
    return node;
}

/* --- G4: shaping for the G3 CD, sound, card, menu and level routines ---------------------- */

/* The uninitialized globals as loaded (what even seeds have), for routines whose libraries
 * (libcd, libgpu, the heap, the level state) cannot run on random contents. */
static void g4_loaded_globals(void) {
    memcpy(nc_ram + (GLOBALS & (RAM_SIZE - 1)), globals, sizeof globals);
}

/* Run the guest routine `entry` (a0, a1) on the machine before the comparison starts, as the
 * game would have before calling the routine under test; its effects on RAM, the BIOS and the
 * peripherals become part of the starting state. Returns its v0. */
static u32 g4_run(const CPUState *c, u32 entry, u32 a0, u32 a1) {
    const CPUState saved = nc_cpu;
    nc_cpu = *c;
    nc_cpu.r[4] = a0;
    nc_cpu.r[5] = a1;
    nc_cpu.r[31] = 0x80010000;
    nc_cpu.budget = 1 << 20;
    interp_call(&nc_cpu, entry);
    const u32 v0 = nc_cpu.r[2];
    nc_cpu = saved;
    return v0;
}

/* libcd brought up as the game's start-up leaves it: interrupts enabled (the random state has
 * SR = 0, so no CD or VBlank interrupt is ever taken, sector reads never arrive and libcd's
 * VSync-counted timeouts never expire), the interrupt callbacks reset (ResetCallback) and the
 * drive initialized (CdInit). */
static void g4_cd_ready(CPUState *c) {
    g4_loaded_globals();
    c->cop0[12] |= 0x401u; /* SR: IEc and the hardware interrupt mask bit */
    g4_run(c, 0x80074218u, 0, 0); /* ResetCallback */
    g4_run(c, 0x8007df14u, 0, 0); /* CdInit */
}

/* A file name the CD routines look up, clear of the heap (REGION + 0x8000, up to 0x30000
 * bytes) and the menus. */
enum { G4_NAME = REGION + 0x3c000u };

/* The Psy-Q RCpolyGT3A/RCpolyGT4A subdivision renderers (0x8007AE8C, 0x8007B32C and the
 * entries after their early returns): a render context a1 whose depth limit (+0) is 1 to 3,
 * so the recursion ends (a2, the current depth, starts at 0; a zero or negative limit never
 * ends), with an ordering table entry at +0x14; a work stack a3 (0x58- or 0x8C-byte frames,
 * one per level) whose vertex pointers (+0x48.. or +0x78..) point at vertex records in the
 * region, as do t0..t3 for the entries that start after the clip tests; primitives at a0. */
static void g4_rcpoly(CPUState *c, bool quad) {
    const u32 rc = pointer(), work = REGION + 0x37000u;
    MEM_W32(rc, 1 + next() % 3);
    MEM_W32(rc + 0x14, pointer());
    for (unsigned v = 0; v < (quad ? 4u : 3u); v++) {
        const u32 vertex = pointer();
        MEM_W32(work + (quad ? 0x78 : 0x48) + 4 * v, vertex);
        c->r[8 + v] = vertex; /* t0..t3 */
    }
    c->r[4] = REGION + 0x3a000u;
    c->r[5] = rc;
    c->r[6] = 0;
    c->r[7] = work;
}

/* The game's heap (0x8006EF9C, as 0x8001F5E0's case sets it up) of `size` bytes. */
static void g4_heap(const CPUState *c, u32 size) {
    CPUState heap = *c;
    heap.r[4] = REGION + 0x8000;
    heap.r[5] = size;
    heap.budget = 1 << 20;
    nc_psx2_8006EF9C(&heap);
}

/* An allocation of `size` bytes from that heap (0x80062424), or 0. */
static u32 g4_allocate(const CPUState *c, u32 size) {
    CPUState alloc = *c;
    alloc.r[4] = size;
    alloc.r[5] = 0;
    alloc.budget = 1 << 20;
    nc_psx2_80062424(&alloc);
    return alloc.r[2];
}

static void g4_string(u32 at, const char *s) {
    do
        MEM_W8(at++, (u8)*s);
    while (*s++);
}

/* A free stretch of the region (clear of the grids, render buffers and alternate stack the
 * other helpers use) for menus and file names. */
enum { G4_AREA = REGION + 0x36000u, G4_DRAW = REGION + 0x4000u };

/* A menu record as 80063548 lays it out: the items at +0, their count (s16) at +4; 0x1C-byte
 * items with a text pointer at +0 (a short string in its own 0x40-byte buffer) and flags at
 * +4. The flags keep to the kinds whose texts come from the settings or fixed strings, not
 * 0x100, 0x200 and 0x2000, which print strings found through lookups (0x80052BD8, 0x80052C40
 * and the one-entry table at 0x800818E8) that random settings would send anywhere. One item
 * more than the count, as kind 0x80 prints into the next item's text. */
static u32 g4_menu(void) {
    static const u32 kinds[] = {0x02000000, 0x20,  0x40,  0x20000,  0x80,
                                0x800,      0x1000, 0x400, 0x100000, 0x200000};
    const u32 menu = G4_AREA, items = G4_AREA + 0x10, texts = G4_AREA + 0x100;
    const unsigned n = next() % 6;
    MEM_W32(menu, items);
    MEM_W16(menu + 4, (u16)n);
    for (unsigned i = 0; i <= n; i++) {
        const u32 item = items + 0x1c * i, text = texts + 0x40 * i;
        u32 flags = next() & 0xc000001f; /* bits no kind tests */
        for (unsigned k = 0; k < sizeof kinds / sizeof kinds[0]; k++)
            if (next() % 4 == 0)
                flags |= kinds[k];
        const unsigned length = next() % 8;
        for (unsigned j = 0; j < length; j++)
            MEM_W8(text + j, (u8)('A' + next() % 26));
        MEM_W8(text + length, 0);
        MEM_W32(item, text);
        MEM_W32(item + 4, flags);
    }
    return menu;
}

/* The settings record at *(gp+0x244), in the region. */
static u32 g4_settings(const CPUState *c) {
    const u32 settings = pointer();
    MEM_W32(c->r[28] + 0x244, settings);
    return settings;
}

/* Open and enable the eight memory card events libcard's waits test (0x80070864/0x8007096C):
 * the software ones at gp+0x3A8/3B0/3B4/3BC and the hardware ones at gp+0x400..0x40C, for
 * I/O end, error, timeout and new card. The HLE BIOS's _card_info/_card_load then deliver I/O
 * end or timeout to both classes, so the waits end. The previous case's events are closed
 * first so the BIOS's 32 slots do not run out. */
static void g4_card_events(const CPUState *c) {
    static const u32 specs[] = {0x0004, 0x8000, 0x0100, 0x2000};
    static const u32 sw[] = {0x3a8, 0x3b0, 0x3b4, 0x3bc}, hw[] = {0x400, 0x404, 0x408, 0x40c};
    CPUState b = *c;
    for (u32 i = 0; i < 32; i++) {
        b.r[9] = 0x09; /* CloseEvent */
        b.r[4] = 0xf1000000u | i;
        bios_call(&b, 0xB0);
    }
    for (unsigned k = 0; k < 8; k++) {
        b.r[9] = 0x08; /* OpenEvent(class, spec, EvMdNOINTR, 0) */
        b.r[4] = k < 4 ? 0xf4000001u : 0xf0000011u;
        b.r[5] = specs[k % 4];
        b.r[6] = 0x2000;
        b.r[7] = 0;
        bios_call(&b, 0xB0);
        const u32 event = b.r[2];
        MEM_W32(c->r[28] + (k < 4 ? sw[k] : hw[k - 4]), event);
        b.r[9] = 0x0c; /* EnableEvent */
        b.r[4] = event;
        bios_call(&b, 0xB0);
    }
}

/* The level loaders on the state of a fresh boot: loaded globals, a small heap in which the
 * 80 KB display buffer allocations (0x8001F5E0) fail, so 0x8006E164 reports a failed load
 * instead of reading a level from the CD, settings in the region, no pending allocation
 * (gp+0x228), no player, and the start position (0x8008F078/7C) inside a level grid. */
static void g4_level(const CPUState *c) {
    g4_loaded_globals();
    g4_heap(c, 0x8000);
    g4_settings(c);
    MEM_W32(c->r[28] + 0x228, 0);
    MEM_W32(0x800ce9c4u, 0);
    const u32 x = coordinate(), y = coordinate();
    MEM_W16(0x8008f078u, (u16)x);
    MEM_W16(0x8008f07cu, (u16)y);
    level_grid(x, y);
}


/* Routines whose original loops only terminate on the inputs the game gives them get those
 * inputs here; every other register stays random. */
/* The gauges (80055AE8): a player (or none) and game rules that reach every path: each rule
 * that hides adrenaline only sometimes, a drain timer near its interval, and a gauge, health
 * and shown values that are close, equal or empty. */
/* A choice among n, mixed (the generator's bits repeat with short periods, which ties successive
 * small choices together). */
static u32 pick(u32 n) {
    u32 x = next();
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x % n;
}

static void hud_state(CPUState *c) {
    /* Below the render buffers, which the draws fill. */
    const u32 player = pick(8) ? REGION + 0x1e000 : 0, rules = REGION + 0x1f000;
    MEM_W32(0x800ce9c4u, player);
    MEM_W32(c->r[28] + 0x244, rules);
    static const u32 hide[] = {0x07800000u, 0xC0009840u}, hide2[] = {0x1000u, 0x40u};
    u32 flags = next() & 0x30u, flags2 = next() & 0x08000008u;
    for (unsigned i = 0; i < 2; i++) {
        if (pick(10) == 0)
            flags |= hide[i];
        if (pick(10) == 0)
            flags2 |= hide2[i];
    }
    MEM_W32(rules, flags);
    MEM_W32(rules + 4, flags2);
    if (player) {
        MEM_W32(player, pick(6) == 0);
        MEM_W32(player + 0x2c8, next() & 0x00080001u);
        static const u16 healths[] = {0, 1, 3, 4, 50, 299};
        MEM_W16(player + 0x35a, healths[pick(6)]);
        MEM_W8(player + 0x388, (u8)(pick(8)));
    }
    for (unsigned kind = 0; kind < 8; kind++)
        MEM_W8(0x800d4a80u + kind * 8, pick(16) ? (u8)next() : 0);
    const s16 health = player ? (s16)MEM_R16(player + 0x35a) : 0;
    MEM_W16(0x800cc004u, pick(2) ? (u16)(health + (s16)(pick(64)) - 32) : (u16)health);
    const u32 ticks = next();
    MEM_W32(0x8008ef18u, ticks);
    MEM_W32(0x800cc02cu, ticks - pick(4));
    const s16 adrenaline = (s16)(pick(2) ? 0 : pick(4) ? pick(3) : pick(300));
    MEM_W16(0x800cc012u, (u16)adrenaline);
    MEM_W16(0x800cc010u, (u16)(adrenaline + (s16)(pick(32)) - 16));
    MEM_W16(0x800d779cu, (u16)(pick(4) ? 0 : (pick(2) ? 0x10 : 0x40)));
    const u32 interval = pick(40), now = next();
    MEM_W32(0x800d4c10u, interval);
    MEM_W32(0x8008ef10u, now);
    /* Mostly overdue (past even the longer interval), else not yet due. */
    MEM_W32(0x800cc038u, now - (pick(4) ? interval * 2 + 1 : pick(interval + 1)));
    MEM_W16(0x800cbffeu, (u16)(pick(0x100)));
    nc_flag_no_adrenaline = pick(4) == 0;
}

/* The hit damage (8004E6DC): a recipient and an attacker (or none) that are the player or not,
 * a hit kind inside the table row, rules and an attack bonus that reach every path. */
static void hit_damage_state(CPUState *c) {
    const u32 recipient = REGION + 0x1e000, attacker = REGION + 0x1e800, rules = REGION + 0x1f000;
    c->r[4] = recipient;
    c->r[5] = pick(4) ? attacker : 0;
    c->r[6] = pick(52);
    c->r[7] = REGION + 0x1f800;
    MEM_W32(c->r[28] + 0x244, rules);
    MEM_W32(rules, (pick(2) ? 0x07800000u : 0) | (pick(2) ? 0x01000000u : 0));
    MEM_W32(rules + 4, pick(2) ? 0x80000000u : 0);
    MEM_W32(recipient + 0x2c8, pick(2));
    MEM_W32(attacker + 0x2c8, pick(2));
    MEM_W32(attacker + 0x2d0, pick(2) ? 0x00100000u : 0);
    MEM_W8(recipient + 0x388, (u8)pick(8));
    MEM_W8(attacker + 0x388, (u8)pick(8));
    for (unsigned i = 0; i < 8 * 52; i++)
        MEM_W8(0x800d42c8u + i, (u8)next());
    MEM_W16(0x800cbff6u, (u16)pick(5));
}

/* A hit (8004E9EC): the damage inputs, plus a push, a linked actor, the hit kinds with their
 * own reactions (24-32 and 39-51), health that the hit may end, hits in a row and headings
 * that put the attacker in front of or behind the recipient. */
/* An actor's model (+0x20) with a heading: model +0x48 plus its root node's (+4) +0x40, which
 * 800472D8 adds. */
static void heading(u32 actor, u32 model, u16 angle) {
    MEM_W32(actor + 0x20, model);
    MEM_W32(model + 4, model + 0x100);
    MEM_W32(model + 0x48, angle);
    MEM_W32(model + 0x100 + 0x40, 0);
}

static void hit_state(CPUState *c) {
    hit_damage_state(c);
    /* The player or a monster, hit by an attacker or by the surroundings: one case in four. */
    const u32 who = pick(4);
    c->r[5] = who & 2 ? REGION + 0x1e800 : 0;
    const u32 recipient = c->r[4], attacker = c->r[5], linked = REGION + 0x1d000;
    heading(recipient, REGION + 0x1c000, (u16)next());
    heading(REGION + 0x1e800, REGION + 0x1c800, (u16)next());
    static const u32 kinds[] = {0, 0, 5, 15, 23, 24, 30, 39, 39, 39, 40, 41, 42, 43, 44, 46, 48, 49, 51};
    c->r[6] = pick(3) ? REGION + 0x1f400 : 0;
    c->r[7] = pick(4) ? kinds[pick(19)] : pick(52);
    static const u32 recipient_flags[] = {0, 1, 0x100, 0x200, 0x201, 0x301, 0x8000, 0x8001};
    MEM_W32(recipient + 0x2c8, (recipient_flags[pick(8)] & ~1u) | (who & 1));
    MEM_W32(recipient + 0x004, linked);
    MEM_W32(linked + 0x2d0, next());
    static const u16 healths[] = {0, 1, 5, 4000, 30000, 30000};
    MEM_W16(recipient + 0x35a, healths[pick(6)]);
    if (pick(4) == 0)
        MEM_W8(recipient + 0x388, 18);
    static const u8 hit_counts[] = {0, 0, 1, 2, 4, 5};
    MEM_W8(recipient + 0x38c, hit_counts[pick(6)]);
    MEM_W8(recipient + 0x38a, (u8)pick(40));
    MEM_W32(recipient + 0x330, next());
    if (attacker) {
        MEM_W32(attacker + 0x2cc, pick(2));
        MEM_W32(attacker + 0x330, pick(2) ? 0x00800000u : 0);
        static const u8 reactions[] = {0, 9, 20, 34};
        MEM_W8(attacker + 0x38a, reactions[pick(4)]);
    }
    const u32 rules = MEM_R32(c->r[28] + 0x244);
    MEM_W32(rules, MEM_R32(rules) | (pick(2) ? 0x30u : 0) | (pick(2) ? 0x04000000u : 0));
    MEM_W32(rules + 4, MEM_R32(rules + 4) | (pick(2) ? 0x08000000u : 0));
    render_buffers();
    /* One input in eight: a strong melee hit from behind that the player survives. */
    if (pick(8) == 0) {
        c->r[5] = REGION + 0x1e800;
        c->r[7] = 5;
        MEM_W32(recipient + 0x2c8, 1);
        MEM_W16(recipient + 0x35a, 30000);
        MEM_W8(recipient + 0x38c, 0);
        MEM_W8(REGION + 0x1e800 + 0x38a, 0);
        MEM_W32(REGION + 0x1c000 + 0x48, 0);
        MEM_W32(REGION + 0x1c800 + 0x48, 0x8000);
        MEM_W32(rules, MEM_R32(rules) & ~0x07800000u);
        MEM_W8(0x800d42c8u + MEM_R8(recipient + 0x388) * 52 + 23, 0);
    }
}

static void prepare(u32 entry, CPUState *c) {
    switch (entry) {
    case 0x8004E6DCu:
        hit_damage_state(c);
        break;
    case 0x8004E9ECu:
        hit_state(c);
        break;
    case 0x80039DD0u: /* walks the model tree of the actor's model (+0x20, then +4) */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        if (next() % 4) {
            const u32 model = pointer();
            MEM_W32(c->r[4] + 0x20, model);
            MEM_W32(model + 4, next() % 4 ? tree() : 0);
        }
        break;
    case 0x80039E68u: /* model tree walks */
    case 0x8005162Cu:
        c->r[5] = tree();
        break;
    case 0x80045440u:
    case 0x80045554u:
        c->r[4] = tree();
        break;
    case 0x80049654u: /* loops over a1 entries */
    case 0x80049A8Cu:
        c->r[5] = count();
        break;
    case 0x8003C778u: /* the actor list counts at 0x800D4BB0 and 0x8008EEF0 */
    case 0x8003C838u:
        MEM_W32(0x800d4bb0u, count());
        MEM_W32(0x8008eef0u, count());
        break;
    case 0x80052D78u: /* the count at 0x800D4284 */
        MEM_W32(0x800d4284u, count());
        break;
    case 0x8004F134u: /* a1 becomes the trigger 0x8002D580 runs: an inactive one */
        c->r[5] = pointer();
        MEM_W32(c->r[5], 0);
        break;
    case 0x800538D8u: /* the outer loop reuses the inner index, so keep it to one pass */
        c->r[6] = (u32)((s32)(next() % 3) - 1);
        break;
    case 0x80053964u: /* entry index into the actor's list: a few entries in */
        c->r[6] = (u32)((s32)(next() % 5) - 1);
        break;
    case 0x8005E214u: /* the record count at 0x800D4C7C: a handful of records */
        MEM_W32(0x800d4c7c, (u32)((s32)(next() % 10) - 1));
        break;
    case 0x80024A78u: /* three primitive arrays (5 KB, 46 KB, 30 KB) that stay off the stack */
        c->r[4] = REGION + 0x100;
        MEM_W32(c->r[4] + 0x241c, next() % 4 ? REGION + 0x3000 : 0);
        MEM_W32(c->r[4] + 0x2424, next() % 4 ? REGION + 0x5000 : 0);
        MEM_W32(c->r[4] + 0x2420, next() % 4 ? REGION + 0x11000 : 0);
        break;
    case 0x80027104u: /* initializes 67 KB of primitives from a0: keep them off the stack */
        c->r[4] = REGION + 4 * (next() % 0x400);
        break;
    case 0x80062424u: /* zeroed allocation through 8006F1C8: a real heap and a small size */
        c->r[4] = next() % 0x400;
        /* fall through */
    case 0x8001F5E0u: { /* allocates 80 KB: give the allocator a heap, set up as the game does */
        CPUState heap = *c;
        heap.r[4] = REGION + 0x8000;
        heap.r[5] = 0x30000;
        heap.budget = 1 << 20;
        nc_psx2_8006EF9C(&heap);
        break;
    }
    case 0x80024B70u: /* walks the level grid's cell lists at (a0, a1) */
        c->r[4] = coordinate();
        c->r[5] = coordinate();
        level_grid(c->r[4], c->r[5]);
        break;
    /* G1 routines that run on level, trigger and drawing state. Best guesses at the state the
     * game gives them, not yet run; 0x8001A304 is the game's main loop and never returns. */
    case 0x8001BC2Cu: /* runs the trigger in slot 0x800D4C9A on the alternate stack */
    case 0x8001C2D0u: /* runs the slotted triggers of the actors at 0x800CEAA0 */
    case 0x8001CA14u:
    case 0x8002E5DCu: /* runs the trigger with id a0 */
    case 0x80028ECCu: /* walks the trigger table */
        alternate_stack();
        triggers();
        player_in_level();
        if (entry == 0x8002E5DCu)
            c->r[4] = next() % 8;
        break;
    case 0x8002D580u: /* an inactive trigger; an active one runs the level's scripts */
    case 0x800297C8u: /* trigger event a1 (1 to 100) for trigger a0 */
    {
        u32 free = REGION + 0x14000;
        c->r[4] = inactive_trigger(&free);
        if (entry == 0x800297C8u)
            c->r[5] = 1 + next() % 100;
        alternate_stack();
        triggers();
        player_in_level();
        break;
    }
    case 0x8001D914u: /* draw the level around the camera */
    case 0x8001E1E8u:
    case 0x8001F298u:
        camera_in_level();
        render_buffers();
        break;
    case 0x8001F31Cu: /* draws the gp+0x128 visible models */
        MEM_W32(c->r[28] + 0x128, next() % 4);
        camera_in_level();
        render_buffers();
        break;
    case 0x800207F8u: /* draws the model a0 */
    case 0x80022B10u:
    case 0x80028C58u:
    case 0x80031F1Cu:
    case 0x80033DD8u: /* a sprite effect drawn through 0x800596D4 */
        render_buffers();
        break;
    case 0x800250B0u: /* the line from the point at a0 to the point at a0+0x10 across the grid */
    {
        const u32 x = coordinate(), y = coordinate();
        c->r[4] = pointer();
        MEM_W32(c->r[4], x);
        MEM_W32(c->r[4] + 8, y);
        MEM_W32(c->r[4] + 0x10, (x + next() % 0x800 - 0x400) & 0x7fff);
        MEM_W32(c->r[4] + 0x18, (y + next() % 0x800 - 0x400) & 0x7fff);
        level_grid(x, y);
        break;
    }
    case 0x8002C75Cu: /* an effect from nine stack arguments */
    case 0x8002C988u:
        stack_arguments(c, 0x1a);
        render_buffers();
        break;
    case 0x80032F88u: /* actor a0 against the line at a1 */
    {
        place(c->r[4]);
        const u32 x = MEM_R32(c->r[4] + 0x27c) >> 8, y = MEM_R32(c->r[4] + 0x284) >> 8;
        MEM_W16(c->r[5] + 0x10, (u16)x);
        MEM_W16(c->r[5] + 0x14, (u16)y);
        MEM_W16(c->r[5] + 0x20, (u16)(next() % 0x200));
        MEM_W16(c->r[5] + 0x24, (u16)(next() % 0x200));
        level_grid(x, y);
        render_buffers();
        break;
    }
    case 0x80033A6Cu: /* a particle at (-x, z) = (+0x10, +0x14) inside the grid, moving by a
                       * small step (+0x20, +0x24) so that it stays inside it */
    {
        const u32 x = 0x100 + next() % 0x7e00, y = 0x100 + next() % 0x7e00;
        MEM_W16(c->r[4] + 0x10, (u16)-x);
        MEM_W16(c->r[4] + 0x14, (u16)y);
        MEM_W16(c->r[4] + 0x20, (u16)(next() % 0x80 - 0x40));
        MEM_W16(c->r[4] + 0x24, (u16)(next() % 0x80 - 0x40));
        level_grid(x, y);
        render_buffers();
        break;
    }
    case 0x80034070u: /* the 0x40 particles at 0x800CA320, a few of them live */
    {
        const u32 x = coordinate(), y = coordinate();
        for (u32 i = 0; i < 0x40; i++) {
            const u32 p = 0x800ca320u + 0x40 * i;
            MEM_W16(p, (u16)(next() % 8 ? 0 : next()));
            MEM_W16(p + 0x10, (u16)-(x + next() % 0x100));
            MEM_W16(p + 0x14, (u16)(y + next() % 0x100));
        }
        level_grid(x, y);
        render_buffers();
        break;
    }
    case 0x800362E4u: /* unlinks up to six joints, then reattaches the held model's tree */
    {
        const u32 a = c->r[4], spare = REGION + 0x10000 + 0x400 * (next() % 16);
        MEM_W16(a + 0x25c, (u16)count());
        for (u32 i = 0; i < 12; i++)
            MEM_W8(a + 0x25e + i, (u8)(next() % 16));
        for (u32 i = 0; i < 16; i++)
            MEM_W32(a + 0x4c + 4 * i, spare + 0x20 * i);
        if (next() % 4) {
            const u32 held = pointer();
            MEM_W32(a + 0x18, held);
            MEM_W16(held + 0x5a, (u16)(next() % 16));
            MEM_W32(held + 4, tree());
        } else {
            MEM_W32(a + 0x18, 0);
        }
        break;
    }
    case 0x8003186Cu: /* actor a0 moving through the level */
    case 0x80038A0Cu:
    case 0x80038F3Cu:
        place(c->r[4]);
        level_grid(MEM_R32(c->r[4] + 0x27c) >> 8, MEM_R32(c->r[4] + 0x284) >> 8);
        alternate_stack();
        triggers();
        render_buffers();
        break;
    case 0x8004157Cu: /* map collision at (a1, a2) */
        world();
        c->r[5] = g2_coordinate();
        c->r[6] = g2_coordinate();
        break;
    case 0x8004D418u: /* map collision at the actor's position */
    case 0x80040BE4u:
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        world();
        g2_place(c->r[4]);
        break;
    case 0x8003AC60u: /* a particle's floor lookup at (-x, z) from halfwords 0x18/0x1C */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        world();
        MEM_W16(c->r[4] + 0x18, -g2_coordinate());
        MEM_W16(c->r[4] + 0x1c, g2_coordinate());
        break;
    case 0x8003F55Cu: /* map lookups at the halfword vector a0 points at */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        world();
        MEM_W16(c->r[4], g2_coordinate());
        MEM_W16(c->r[4] + 4, g2_coordinate());
        break;
    case 0x8003F760u: /* ... and at a0 - a1 */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        c->r[5] = pointer(); /* a real buffer: prepare writes through it */
        world();
        MEM_W16(c->r[4], g2_coordinate());
        MEM_W16(c->r[4] + 4, g2_coordinate());
        MEM_W16(c->r[5], 0);
        MEM_W16(c->r[5] + 4, 0);
        break;
    case 0x8004011Cu: /* polygon a0 against a1 (counted down to zero) vectors at a2 */
        world();
        c->r[4] = next() % 4;
        c->r[5] = 1 + next() % 4;
        break;
    case 0x8003D8ACu: /* a ring of 20 polygon indices (0x8009191C) from the slot at 0x800CE9D0 */
        world();
        MEM_W16(0x800ce9d0u, next() % 20);
        for (u32 i = 0; i < 20; i++)
            MEM_W16(0x8009191cu + 2 * i, next() % 4);
        break;
    case 0x8003DCB4u: /* draws the actor's model */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        no_model(c->r[4]);
        break;
    case 0x8003DE6Cu: /* draws the actors of the two records at 0x800D4BE0 */
        for (u32 i = 0; i < 2; i++) {
            const u32 actor = pointer();
            MEM_W32(0x800d4be4u + 24 * i, actor);
            no_model(actor);
        }
        break;
    case 0x800539E4u: /* polygon a1 marked done (0x8000) and object slot a3 empty, so neither
                       * trigger runs */
        world();
        c->r[5] = next() % 4;
        MEM_W32(POLYGONS + 36 * c->r[5], MEM_R32(POLYGONS + 36 * c->r[5]) | 0x8000);
        c->r[7] = next() % 64;
        MEM_W32(0x800cf184u + 4 * c->r[7], 0);
        break;
    case 0x8003CB18u: /* map line tests from the camera (0x800D7630) to points around the actor */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        world();
        g2_place(c->r[4]);
        for (u32 i = 0; i < 3; i++)
            MEM_W16(0x800d7630u + 2 * i, -g2_coordinate());
        break;
    case 0x80045978u: /* poses the actor's model */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        animate(c->r[4]);
        break;
    case 0x80045A8Cu: /* gives the actor a model slot of its type (0x800CEB44), then poses it */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        MEM_W8(c->r[4] + 0x388, next() % 4);
        for (u32 i = 0; i < 4; i++) {
            const u32 model = pointer();
            MEM_W32(model + 4, tree());
            MEM_W32(0x800ceb44u + 32 * MEM_R8(c->r[4] + 0x388) + 8 * i, model);
            MEM_W32(0x800ceb48u + 32 * MEM_R8(c->r[4] + 0x388) + 8 * i, 0);
        }
        animate(c->r[4]);
        break;
    case 0x80045D28u: /* resets every actor in the list at 0x800CEAA0: keep it empty */
        for (u32 i = 0; i < 40; i++)
            MEM_W32(0x800ceaa0u + 4 * i, 0);
        break;
    case 0x80039F00u: /* floor lookup at the actor, model tree, no attached surfaces */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        world();
        g2_place(c->r[4]);
        animate(c->r[4]);
        MEM_W32(c->r[4] + 0x8c, 0);
        MEM_W32(c->r[4] + 0x9c, 0);
        MEM_W32(c->r[4] + 0xa0, 0);
        MEM_W32(c->r[4] + 0xd4, 0);
        break;
    case 0x80054BECu: { /* draws model slot a0 (or slot 15): keep both empty */
        const u32 slot = next() % 16;
        c->r[4] = slot;
        MEM_W32(0x800cf184u + 4 * MEM_R16(0x800cc102u + 2 * slot), 0);
        MEM_W32(0x800cf184u + 4 * MEM_R16(0x800cc102u + 2 * 15), 0);
        break;
    }
    case 0x8003C0C4u: /* map cell at (-0x2AC, 0x2B0); no polygon flagged 0x10 for the point
                       * tests, whose count comes from 0x80061D68 */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        world();
        MEM_W16(c->r[4] + 0x2ac, -g2_coordinate());
        MEM_W16(c->r[4] + 0x2b0, g2_coordinate());
        for (u32 p = 0; p < 4; p++)
            MEM_W32(POLYGONS + 36 * p, MEM_R32(POLYGONS + 36 * p) & ~0x10u);
        break;
    case 0x80043E30u: /* starts animation a1 on the actor */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        quiet_actor(c->r[4]);
        c->r[5] = animation();
        break;
    case 0x80045DE8u: /* resets the actor and runs 0x80043CBC (idle: no move at +0x48) and
                       * 0x80039F00 */
    case 0x8004FCB8u:
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        quiet_actor(c->r[4]);
        break;
    case 0x80051034u: /* a particle at words 0x18/0x1C/0x20 (8 fraction bits) on the map */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        world();
        MEM_W32(c->r[4] + 0x18, g2_coordinate() << 8);
        MEM_W32(c->r[4] + 0x20, g2_coordinate() << 8);
        break;
    case 0x80046B1Cu: { /* updates the gp+0x150 actors listed at 0x8009AF44 */
        const u32 n = next() % 3;
        MEM_W32(c->r[28] + 0x150, n);
        for (u32 i = 0; i < n; i++) {
            const u32 actor = pointer();
            quiet_actor(actor);
            MEM_W32(0x8009af44u + 4 * i, actor);
        }
        break;
    }
    /* The camera, player-reaction and pathing routines below drive most of the game; on
     * random state they only run their early exits, and the replays check the rest. */
    case 0x8003B2C0u: /* no player actor (0x800CE9C4) */
        MEM_W32(0x800ce9c4u, 0);
        break;
    case 0x8003CD4Cu: /* the actor is not flagged 0x20 */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        MEM_W32(c->r[4] + 0x2c8, MEM_R32(c->r[4] + 0x2c8) & ~0x20u);
        break;
    case 0x80041A50u: /* no target at 0x8008F074 */
        MEM_W32(0x8008f074u, 0);
        break;
    case 0x8004E2A0u: /* a1 is of type 6 */
        c->r[5] = pointer();
        MEM_W8(c->r[5] + 0x388, 6);
        break;
    case 0x800505B4u: /* no a1 */
        c->r[5] = 0;
        break;
    case 0x80047948u: { /* the game flags at *(gp+0x244) select the 0x8004C988 camera */
        const u32 flags = pointer();
        MEM_W32(c->r[28] + 0x244, flags);
        MEM_W32(flags, (MEM_R32(flags) & ~0x800000u) | 0x1000000u);
        break;
    }
    case 0x8004DA54u: /* entry a1 of the tables at 0x800D4C70/74/78 is empty */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        quiet_actor(c->r[4]);
        c->r[5] = next() % 4;
        for (u32 t = 0; t < 3; t++) {
            const u32 table = pointer();
            MEM_W32(0x800d4c70u + 4 * t, table);
            MEM_W32(table + 4 * c->r[5], 0);
        }
        break;
    case 0x8004680Cu: { /* updates the gp+0x158 actors listed at 0x800D7B64 */
        const u32 n = next() % 3;
        MEM_W32(c->r[28] + 0x158, n);
        for (u32 i = 0; i < n; i++) {
            const u32 actor = pointer();
            quiet_actor(actor);
            MEM_W32(0x800d7b64u + 4 * i, actor);
        }
        break;
    }
    case 0x80046008u: /* walks the actor table at 0x800CEAA0, kept empty */
        quiet_actor(pointer());
        break;
    case 0x8004B0ECu: /* the map cells within a2 of the point (-x, z) at words 0 and 8 of a0 */
        c->r[4] = pointer(); /* a real buffer: prepare writes through it */
        world();
        MEM_W32(c->r[4], -g2_coordinate());
        MEM_W32(c->r[4] + 8, g2_coordinate());
        c->r[6] = next() % 0x400;
        /* a1, a3 and the two stack arguments are buffers it and its callees write (0x80049A8C
         * sorts the first stack argument in place): keep them in the region, or the stores
         * land on the guest code the interpreter is running. */
        c->r[5] = pointer();
        c->r[7] = pointer();
        MEM_W32(c->r[29] + 0x10, pointer());
        MEM_W32(c->r[29] + 0x14, pointer());
        break;
    case 0x8006A0F0u: { /* draws the map around the camera (gp+0x290/0x294) and the player;
                         * clears the 192 16-byte slots at *0x8008F0FC */
        const u32 player = pointer();
        world();
        g2_place(player);
        MEM_W32(0x800ce9c4u, player);
        MEM_W32(0x8008f0fcu, REGION + 0x20000u);
        MEM_W32(0x8008f0a4u, pointer());
        MEM_W32(c->r[28] + 0x290, g2_coordinate());
        MEM_W32(c->r[28] + 0x294, g2_coordinate());
        break;
    }
    case 0x8005E554u: /* the effect count at 0x800D4C7C */
    case 0x8005E298u:
        MEM_W32(0x800d4c7cu, count());
        break;
    case 0x800607C4u: /* walks the model tree at a0 */
        c->r[4] = tree();
        break;
    case 0x80061CB8u: /* the actor count at 0x8008EEF0 */
        MEM_W32(0x8008eef0u, count());
        break;
    case 0x800576FCu:
    case 0x80058B9Cu: /* the actor's behaviour dispatcher */
    case 0x80059244u:
    case 0x8005DF74u:
        place(c->r[4]);
        level_grid(MEM_R32(c->r[4] + 0x27c) >> 8, MEM_R32(c->r[4] + 0x284) >> 8);
        render_buffers();
        break;
    /* Sprite, effect and HUD drawing through the drawing buffers: */
    case 0x80055AE8u: /* the HUD (its adrenaline steps follow nc_flag_no_adrenaline) */
        hud_state(c);
        render_buffers();
        break;
    case 0x80056778u:
    case 0x800596D4u:
    case 0x80059B70u:
    case 0x8005A25Cu:
    case 0x8005AB00u:
    case 0x8005AC50u:
    case 0x8005AD48u:
    case 0x8005ADF0u:
    case 0x8005AF20u:
    case 0x8005B010u:
    case 0x8005B108u:
    case 0x8005B40Cu:
    case 0x8005B578u:
    case 0x8005B6ECu:
    case 0x8005B950u:
    case 0x8005BB94u:
    case 0x8005BCB8u:
    case 0x8005C064u:
    case 0x8005C410u:
    case 0x8005CACCu:
    case 0x8005CE90u:
    case 0x8005D23Cu:
    case 0x8005D2DCu:
    case 0x8005D37Cu:
    case 0x8005D5DCu:
    case 0x8005DD1Cu:
    case 0x8005DDCCu:
    case 0x80058F74u:
        render_buffers();
        break;
    /* The large frame routines: they switch to the alternate stack and touch everything. */
    case 0x80063CCCu:
    case 0x80067358u:
        alternate_stack();
        triggers();
        player_in_level();
        render_buffers();
        break;
    /* 0x80071114 and 0x80071808 are memory card screens; they get random state only, and may
     * need the whole-machine comparison (drives_hardware) once triaged. */
    case 0x8006AB28u: /* G3: relocate a node tree */
        MEM_W32(c->r[28] + 0x330, REGION);
        c->r[4] = pointer();
        MEM_W32(c->r[4], relocatable(c, relocatable_tree(c, 3)));
        break;
    case 0x8006AC58u: { /* G3: relocate a scene graph: one record holding a tree */
        MEM_W32(c->r[28] + 0x330, REGION);
        const u32 graph = pointer();
        for (u32 k = 0; k < 0x30; k += 4)
            MEM_W32(graph + k, 0);
        if (next() % 2)
            MEM_W32(graph + 4, relocatable(c, relocatable_tree(c, 2)));
        c->r[4] = pointer();
        MEM_W32(c->r[4], relocatable(c, graph));
        break;
    }
    case 0x8006ADCCu: { /* G3: relocate an actor model with a few trees */
        MEM_W32(c->r[28] + 0x330, REGION);
        const u32 model = REGION + 0x20000 + 4 * (next() % 0x400);
        for (u32 k = 0; k < 0x2d0; k += 4)
            MEM_W32(model + k, 0);
        MEM_W32(model + 0x4c + 4 * (next() % 0x30), relocatable(c, relocatable_tree(c, 2)));
        MEM_W32(model + 0x264, relocatable(c, relocatable_tree(c, 1)));
        c->r[4] = pointer();
        MEM_W32(c->r[4], relocatable(c, model));
        break;
    }
    /* G4: the G3 routines that wait on the CD, the SPU, the memory card or the GPU, with their
     * library brought up and small files and counts. */
    case 0x8006A91Cu: /* CdPlay of track a0 */
        g4_cd_ready(c);
        c->r[4] = next() % 30;
        break;
    case 0x8006BA44u: /* load the 70-byte \SYSTEM.CNF;1 (or a missing file) into a1 */
        g4_cd_ready(c);
        g4_string(G4_NAME, next() % 4 ? "\\SYSTEM.CNF;1" : "\\MISSING.BIN;1");
        c->r[4] = G4_NAME;
        c->r[5] = REGION + 0x8000;
        break;
    case 0x8006BB28u: /* start reading SYSTEM.CNF (prefix "\" at gp+0x218) at byte a2 */
        g4_cd_ready(c);
        MEM_W16(c->r[28] + 0x218, '\\');
        g4_string(G4_NAME, next() % 4 ? "SYSTEM.CNF" : "MISSING.BIN");
        c->r[4] = G4_NAME;
        c->r[5] = REGION + 0x8000;
        c->r[6] = next() % 0x40;
        c->r[7] = pointer();
        break;
    case 0x8006BC18u: /* load all of SYSTEM.CNF into an allocation; a missing file would run
                       * the 0x8006B9FC disc error screen, so the file is always there */
        g4_cd_ready(c);
        g4_heap(c, 0x30000);
        MEM_W16(c->r[28] + 0x218, '\\');
        g4_string(G4_NAME, "SYSTEM.CNF");
        c->r[4] = G4_NAME;
        break;
    case 0x8006BB18u: /* CdReadCallback target: two instructions on gp, nothing to shape */
        break;
    case 0x8006CDE4u: { /* install a sound bank of up to three small samples; the bank is a
                         * heap allocation, which the routine frees */
        g4_loaded_globals();
        g4_heap(c, 0x30000);
        const u32 bank = g4_allocate(c, 0x400);
        const unsigned samples = next() % 4;
        MEM_W32(bank, samples);
        u32 sample = bank + 0xc0;
        for (unsigned i = 0; i < samples; i++) {
            const u32 size = 0x10 * (1 + next() % 4);
            MEM_W32(sample + 0xc, size);
            sample += size + 0x30;
        }
        c->r[4] = bank;
        break;
    }
    case 0x80072314u: { /* name the save after the card's state: card events that end */
        g4_card_events(c);
        const u32 record = pointer();
        c->r[4] = pointer();
        MEM_W32(c->r[4], record);
        MEM_W32(record + 0x70, pointer());
        break;
    }
    case 0x80062874u: /* display and VRAM init: DrawSync needs libgpu reset first */
    case 0x80072448u: /* MoveImage on a reset GPU */
        g4_loaded_globals();
        g4_run(c, 0x800759b0u, 0, 0); /* ResetGraph(0) */
        break;
    /* G4: G3 routines that follow record pointers. */
    case 0x8006965Cu: /* text record a0 of the table at 0x800D4D10: a menu */
        c->r[4] = next() % 4;
        MEM_W32(0x800d4d10u + 4 * c->r[4], g4_menu());
        if (next() % 2)
            MEM_W32(c->r[28] + 0x190, c->r[4]);
        g4_settings(c);
        break;
    case 0x80063548u: /* lay out the menu a0 */
        c->r[4] = g4_menu();
        g4_settings(c);
        break;
    case 0x80064F28u: /* G4: draw the menu a1 into the primitive buffer a0 (0x14200 bytes) */
        c->r[4] = G4_DRAW;
        c->r[5] = g4_menu();
        g4_settings(c);
        render_buffers();
        break;
    case 0x80063B70u: /* run the menu a1 for the input bits a2: lay it out (1), draw it into
                       * the buffer a0 (2), move (4, 8), or 0x80063CCC for the rest */
        c->r[4] = G4_DRAW;
        c->r[5] = g4_menu();
        c->r[6] = next() & 0xfff;
        g4_settings(c);
        alternate_stack();
        triggers();
        player_in_level();
        render_buffers();
        break;
    case 0x800727C0u: /* only the path the settings disable (0x40000000) is compared: the
                       * other installs a VSync callback through VSyncCallback, which reaches
                       * BIOS A0:00, not implemented by the HLE BIOS; shadow mode checks it */
        MEM_W32(g4_settings(c), next() | 0x40000000u);
        break;
    case 0x80072818u: /* the default settings record */
        g4_settings(c);
        break;
    case 0x8006F470u: /* stun the actor a0: a quiet actor with a model tree */
        c->r[4] = pointer();
        quiet_actor(c->r[4]);
        break;
    case 0x800690F4u: { /* the event log: five events (0x800CA7E4, 0x14 bytes) whose actors
                         * (+0 and +4) have types (+0x388) inside the 38-name table at
                         * 0x80081850; the player in the level; drawn through 0x80063B70 into
                         * the buffer a0 */
        for (u32 k = 0; k < 5; k++) {
            const u32 event = 0x800ca7e4u + 0x14 * k;
            for (u32 w = 0; w < 8; w += 4) {
                u32 actor = 0;
                if (next() % 3) {
                    actor = pointer();
                    MEM_W8(actor + 0x388, next() % 38);
                }
                MEM_W32(event + w, actor);
            }
        }
        c->r[4] = G4_DRAW;
        g4_settings(c);
        player_in_level();
        render_buffers();
        break;
    }
    /* G4: the G3 level loaders, on a fresh boot's state (see g4_level). */
    case 0x8006D11Cu:
    case 0x8006E088u: /* also resets the display settings at *(gp+0x244) */
    case 0x8006E164u:
        g4_level(c);
        c->r[4] = next() % 12;
        c->r[5] = next() % 4;
        break;
    case 0x8006E1F8u:
    case 0x8006DE98u:
    case 0x8006DA40u:
        g4_level(c);
        break;
    case 0x8006DAF4u: /* frees the pending allocation at gp+0x228, if any */
        g4_level(c);
        if (next() % 2) {
            g4_heap(c, 0x30000);
            MEM_W32(c->r[28] + 0x228, g4_allocate(c, 0x100));
        }
        break;
    case 0x8006E240u: /* restart the level: its first call, 0x800727C0, installs a VSync
                       * callback through BIOS A0:00 (not in the HLE BIOS) unless the settings
                       * disable it (0x40000000), so they do; then a fresh boot's state */
        g4_level(c);
        MEM_W32(MEM_R32(c->r[28] + 0x244), next() | 0x40000000u);
        break;
    case 0x80071114u: /* G1's memory card screens: 0x80070A3C waits (0x8007096C) until one of */
    case 0x80071808u: /* the card events at gp+0x3A8.. fires; a0 points at the save record */
        g4_card_events(c);
        g4_settings(c);
        {
            const u32 record = pointer();
            c->r[4] = pointer();
            MEM_W32(c->r[4], record);
            MEM_W32(record + 0x70, pointer());
        }
        break;
    case 0x8007AE8Cu: /* RCpolyGT3A and its entries after the clip tests */
    case 0x8007AED4u:
    case 0x8007AFBCu:
        g4_rcpoly(c, false);
        break;
    case 0x8007B32Cu: /* RCpolyGT4A and its entries after the clip tests */
    case 0x8007B384u:
    case 0x8007B494u:
        g4_rcpoly(c, true);
        break;
    /* G5 model tree walks: first child at +0xC, next sibling at +4, with their own stacks. */
    case 0x800266F4u: /* the tree a0 */
        c->r[4] = tree();
        break;
    case 0x80026828u: /* the tree a1 */
    case 0x80028004u:
    case 0x80028A70u:
        c->r[5] = tree();
        break;
    case 0x80026560u: /* the tree at a0+4 */
    case 0x8002959Cu:
    case 0x8002A5F4u:
        c->r[4] = pointer();
        MEM_W32(c->r[4] + 4, tree());
        break;
    case 0x8003433Cu: /* the parent chain from a1 (at +0), kept on a 16-entry stack */
    {
        u32 node = pointer();
        c->r[5] = node;
        for (unsigned depth = next() % 6; depth > 0; depth--) {
            const u32 parent = pointer();
            MEM_W32(node, parent);
            node = parent;
        }
        MEM_W32(node, 0);
        break;
    }
    case 0x80074964u: /* longjmp to a buffer saved by this call's caller: back to the launcher */
        c->r[4] = pointer();
        MEM_W32(c->r[4], c->r[31]);
        MEM_W32(c->r[4] + 4, c->r[29]);
        break;
    default:
        break;
    }
}

/* Routines that drive hardware (directly or through library calls such as ResetGraph) are
 * compared on the whole machine: CPU, RAM, BIOS and every peripheral, restored between the
 * native and the original run. That is slow, so they get fewer seeds and budgets. */
static bool drives_hardware(u32 entry) {
    switch (entry) {
    case 0x80062374u: /* graphics bring-up */
    case 0x800623CCu: /* and shutdown */
        return true;
    default:
        /* G3: the sound driver and CD audio, the display and fade routines, the memory card
         * files, the level loaders and the screen melt (src/decomp/psx2_game_g3.c). */
        return (entry >= 0x8006A89Cu && entry < 0x8006CDE8u) ||
               (entry >= 0x8006D11Cu && entry < 0x8006E240u) ||
               (entry >= 0x80070BECu && entry < 0x80071114u) ||
               (entry >= 0x800724F0u && entry < 0x80072818u + 4) ||
               entry == 0x80062874u || /* G2: display and VRAM init */
               /* G2: the hit reaction plays sounds (0x8006C2E4) directly and through its
                * callees, so hardware state outside RAM would carry from the native run into
                * the interpreted one under the CPU-only comparison. */
               entry == 0x8004DA54u ||
               /* G4: leaving pause waits on DrawSync and VSync; the music fade calls CdPlay and
                * the SPU volume; the level restart turns the display on and resets the sound:
                * the CPU-only comparison would start the interpreted run on the hardware state
                * the native run left behind. */
               entry == 0x8006EBC4u || entry == 0x8006ECF8u || entry == 0x8006E240u ||
               entry == 0x80071114u || entry == 0x80071808u || /* G1: memory card screens */
               /* G5: the pad library's B0 stubs (InitPAD, StartPAD, StopPAD, ChangeClearPAD)
                * change BIOS state outside RAM. */
               entry == 0x80073F44u || entry == 0x80073F54u || entry == 0x80073D7Cu ||
               entry == 0x80073E3Cu;
    }
}

static void serialize_machine(StateIO *io) {
    cpu_serialize(io);
    bios_serialize(io);
    irq_serialize(io);
    timers_serialize(io);
    dma_serialize(io);
    gpu_serialize(io);
    spu_serialize(io);
    cdrom_serialize(io);
    mdec_serialize(io);
}

static void restore_machine(StateIO *io) {
    io->loading = true;
    io->pos = 0;
    serialize_machine(io);
    io->loading = false;
}

static bool same(const StateIO *a, const StateIO *b) {
    return !a->error && !b->error && a->len == b->len && !memcmp(a->buf, b->buf, a->len);
}

static bool compare_machine(CPUState start, u32 entry, bool (*routine)(CPUState *)) {
    StateIO base = {0}, before = {0}, after = {0}, native = {0}, guest = {0};
    nc_cpu = start;
    serialize_machine(&base);
    restore_machine(&base);
    nc_cpu.budget = 0;
    serialize_machine(&before);
    bool ok = !routine(&nc_cpu);
    serialize_machine(&after);
    ok = ok && same(&before, &after);
    restore_machine(&base);
    ok = ok && routine(&nc_cpu);
    serialize_machine(&native);
    restore_machine(&base);
    interp_call(&nc_cpu, entry);
    serialize_machine(&guest);
    ok = ok && same(&native, &guest);
    free(base.buf);
    free(before.buf);
    free(after.buf);
    free(native.buf);
    free(guest.buf);
    return ok;
}

/* Routines that never return (the game's main loop): only shadow mode can check them. */
/* Routines this test cannot run, with the reason; only the shadow replays check them. */
static const char *shadow_only(u32 entry) {
    switch (entry) {
    case 0x8001A304u:
        return "the main loop never returns";
    case 0x800623CCu:
        return "graphics shutdown: library callees need BIOS services the test does not emulate";
    case 0x8006D2CCu:
        return "a frame loop that runs until its fade state ends";
    case 0x8006E38Cu:
        return "the level's main loop never returns";
    case 0x8006B078u:
        return "loads a whole level's files from the CD into the game's heap (hundreds of KB)";
    default:
        return NULL;
    }
}


enum { CHECK_PASSED, CHECK_MISMATCH, CHECK_UNCHECKED };

/* The interpreter is the reference, so an input only counts if it finishes there: random data
 * can send it through a garbage function pointer (an unimplemented instruction) or into a loop
 * that never ends. Run it alone in a child process to find out. */
static bool reference_finishes(CPUState start, u32 entry) {
#ifndef _WIN32
    fflush(stdout);
    pid_t child = fork();
    if (child == 0) {
        freopen("/dev/null", "w", stderr);
        alarm(20);
        nc_cpu = start;
        interp_call(&nc_cpu, entry);
        _exit(0);
    }
    int status = 0;
    if (child < 0 || waitpid(child, &status, 0) < 0)
        return true;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#else
    (void)start;
    (void)entry;
    return true;
#endif
}

static int check(const Routine *r) {
    const char *why = shadow_only(r->entry);
    if (why) {
        printf("psx2_exe %08X: skipped (%s)\n", r->entry, why);
        return CHECK_PASSED;
    }
    static const int budgets[] = {1, 2, 3, 4, 5, 7, 11, 19, 64, 1000, 1 << 20};
    static const int machine_budgets[] = {1, 2, 5, 19, 1000, 1 << 20};
    const bool machine = drives_hardware(r->entry);
    const int *list = machine ? machine_budgets : budgets;
    const unsigned count = machine ? 6 : sizeof budgets / sizeof budgets[0];
    if (getenv("NC_TEST_VERBOSE")) {
        printf("checking psx2_exe %08X\n", r->entry);
        fflush(stdout);
    }
    memcpy(nc_ram, image, sizeof image);
    memcpy(nc_scratch, scratch_image, sizeof scratch_image);
    /* Readable routines take inputs until every block has run: at least 256, at most 4096. */
    const bool readable = r->kind != EXACT;
    const unsigned seeds = readable ? 4096u : machine ? 4u : 24u;
    unsigned valid = 0;
    nc_cost_hook = block_seen;
    blocks_seen_count = 0;
    for (unsigned s = 1; s <= seeds; s++) {
        bool usable = true;
        for (unsigned b = 0; b < count && usable; b++) {
            seed = s * 7919u + r->entry;
            fill_region(s & 1);
            CPUState start = state(list[b]);
            prepare(r->entry, &start);
            usable = reference_finishes(start, r->entry);
            if (!usable)
                break;
            if (getenv("NC_TEST_VERBOSE")) {
                printf("  seed %u, budget %d\n", s, list[b]);
                fflush(stdout);
            }
            const bool ok = readable ? compare_readable(start, r->entry, r->routine,
                                                        r->kind == READABLE_RESULT)
                            : machine ? compare_machine(start, r->entry, r->routine)
                                      : compare(start, r->entry, r->routine, 0);
            if (!ok) {
                printf("psx2_exe %08X: mismatch (seed %u, budget %d)\n", r->entry, s, list[b]);
                return CHECK_MISMATCH;
            }
        }
        valid += usable;
        if (readable && s >= 256 && every_block_reached(r->entry, false))
            break;
    }
    /* Random inputs the interpreter cannot finish say nothing about the C; a routine needs a
     * few inputs it can finish (prepare() shapes them) before it counts as checked. */
    if (valid < (machine ? 1u : 4u)) {
        printf("psx2_exe %08X: unchecked (the interpreter finishes %u of %u inputs)\n", r->entry,
               valid, seeds);
        return CHECK_UNCHECKED;
    }
    if (readable && !every_block_reached(r->entry, true))
        return CHECK_UNCHECKED;
    return CHECK_PASSED;
}

/* Check a routine in a child process (where fork exists), so a routine that crashes or hangs
 * the interpreter on random state fails alone instead of ending the run. */
static bool isolated_check(const Routine *r) {
#ifndef _WIN32
    if (getenv("NC_TEST_INLINE")) /* for a debugger: run in this process */
        return check(r) == CHECK_PASSED;
    fflush(stdout);
    pid_t child = fork();
    if (child == 0) {
        alarm(600); /* a routine that hangs where the interpreter finished fails as SIGALRM */
        const int result = check(r);
        fflush(stdout); /* _exit skips stdio, and ctest's pipe is fully buffered */
        _exit(result);
    }
    int status = 0;
    if (child < 0 || waitpid(child, &status, 0) < 0)
        return check(r) == CHECK_PASSED;
    if (WIFEXITED(status))
        return WEXITSTATUS(status) == CHECK_PASSED;
    printf("psx2_exe %08X: crashed (signal %d)\n", r->entry, WTERMSIG(status));
    return false;
#else
    return check(r) == CHECK_PASSED;
#endif
}

/* Without the disc: routines run at any budget >= 1 (release builds have no interpreter to
 * fall back on), so they may only decline when no budget is left at all. Readable routines
 * never decline. */
static bool declines(void) {
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++)
        for (int budget = -1; budget <= 0 && routines[i].kind == EXACT; budget++) {
            CPUState before = state(budget), after = before;
            if (routines[i].routine(&after) || memcmp(&before, &after, sizeof before)) {
                printf("psx2_exe %08X ran with budget %d\n", routines[i].entry, budget);
                return false;
            }
        }
    return true;
}

int main(int argc, char **argv) {
    if (argc == 1)
        return declines() ? 0 : 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    ExecInfo exe;
    if (!disc_open(argv[1]) || !exe_load("cdrom:\\PSX2.EXE;1", &exe))
        return 1;
    /* Random state reads unmapped I/O constantly; logging each read filled gigabytes. */
    nc_log_muted = true;
    memcpy(globals, nc_ram + (GLOBALS & (RAM_SIZE - 1)), sizeof globals);
    memcpy(image, nc_ram, sizeof image);
    memcpy(scratch_image, nc_scratch, sizeof scratch_image);
    bool pass = declines();
    /* NC_TEST_ONLY=8001D040,8001F5B8 checks just those routines (declines are always all). */
    const char *only = getenv("NC_TEST_ONLY");
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++) {
        char name[9];
        snprintf(name, sizeof name, "%08X", routines[i].entry);
        if (only && !strstr(only, name))
            continue;
        pass = isolated_check(&routines[i]) && pass;
    }
    unsigned skipped = 0;
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++)
        skipped += shadow_only(routines[i].entry) != NULL;
    printf("%u PSX2.EXE game routines: %u checked, %u shadow-only\n",
           (unsigned)(sizeof routines / sizeof routines[0]),
           (unsigned)(sizeof routines / sizeof routines[0]) - skipped, skipped);
    return pass ? 0 : 1;
}
