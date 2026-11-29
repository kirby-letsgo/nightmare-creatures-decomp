/* PSX2.EXE startup, record heap, memory card events and display buffers
 * (src/decomp/psx2_system.c). Without arguments: the budget declines. With the disc: every
 * routine against the original instructions, comparing the whole machine. */
#include <stdio.h>
#include <stdlib.h>

#include "decomp/psx2_system.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/interp.h"
#include "port/runtime.h"
#include "port/savestate.h"

enum {
    GP = 0x8008eda0,
    STACK = 0x801fe000,
    RETURN = 0x80010000,
    /* Test scratch: stub bodies, their value lists and test data, above PSX2.EXE's BSS. */
    TRACE = 0x80100000, /* pointer to the next trace word */
    SLOTS = 0x80100010, /* per-stub value cursors */
    TRACE_BUF = 0x80101000,
    VALUES = 0x80108000, /* 0x100 bytes per stub */
    BODIES = 0x80110000, /* 0x100 bytes per stub */
    DATA = 0x80140000,
    HEAP = 0x80160000,
    STUB_COUNT = 64,

    /* Routines and callees. */
    CARD_OPEN_EVENTS = 0x800705ec,
    CARD_CLOSE_EVENTS = 0x8007076c,
    CARD_TEST_EVENTS = 0x80070864,
    CARD_TEST_SW = 0x800708dc,
    CARD_TEST_HW = 0x80070924,
    CARD_WAIT_SW = 0x8007096c,
    CARD_WAIT_HW = 0x800709d4,
    CARD_PROBE = 0x80070a3c,
    CARD_FORMATTED = 0x80070b5c,
    CARD_FILE_EXISTS = 0x80070c20,
    TEST_EVENT = 0x80073d4c,
    CARD_INFO = 0x8008143c,
    CARD_LOAD = 0x8008144c,
    CARD_READ = 0x8008145c,
    NEW_CARD = 0x8008146c,
    CARD_CLEAR = 0x8008147c,
    OPEN = 0x80073dbc,
    CLOSE = 0x80073dec,
    INIT_BUFFERS = 0x80061ff0,
    SETUP_DISPLAY = 0x80062118,
    APPLY_OFFSET = 0x800621dc,
    CLEAR_DISPLAY = 0x80062224,
    DISPLAY_ON = 0x80062304,
    LOAD_SCREEN_TIM = 0x80062324,
    BUFFERS = 0x800a1004,
    INIT_HEAP = 0x8006ef9c,
    RESIZE = 0x8006efe4,
    ALLOCATE = 0x8006f1c8,
    FREE = 0x8006f328,
    FIND = 0x8006f3f8,
    START = 0x800817d0,
    MAIN = 0x8001a304,
};

/* --- machine snapshots --------------------------------------------------------------------- */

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

static bool same_machine(const StateIO *a, const StateIO *b, const char *name, int budget) {
    if (!a->error && !b->error && a->len == b->len && !memcmp(a->buf, b->buf, a->len))
        return true;
    size_t at = 0;
    while (at < a->len && at < b->len && a->buf[at] == b->buf[at])
        at++;
    fprintf(stderr, "%s, budget %d: state differs at byte %zu of %zu/%zu", name, budget, at, a->len,
            b->len);
    if (at < sizeof(CPUState))
        fprintf(stderr, " (CPUState offset %zu: register %zu)", at, at / 4);
    else if (at < sizeof(CPUState) + RAM_SIZE)
        fprintf(stderr, " (RAM %08x)", (unsigned)(0x80000000u + at - sizeof(CPUState)));
    fprintf(stderr, "\n");
    return false;
}

static const char *current = "";
static bool failed(const char *what) {
    fprintf(stderr, "%s: %s\n", current, what);
    return false;
}

/* Run the routine on nc_cpu at every budget. The lowest must decline without changing anything;
 * the others must match the original instructions exactly. The machine is left in the
 * interpreter's state for the last budget, so a test can chain calls. */
static bool check_budgets(u32 entry, bool (*native)(CPUState *), int low, const int *budgets,
                          unsigned count) {
    StateIO base = {0};
    serialize_machine(&base);
    bool ok = !base.error;
    if (ok && low > 0) {
        StateIO before = {0}, after = {0};
        restore_machine(&base);
        nc_cpu.budget = low;
        serialize_machine(&before);
        if (native(&nc_cpu))
            ok = failed("did not decline");
        serialize_machine(&after);
        ok = ok && same_machine(&before, &after, current, low);
        free(before.buf);
        free(after.buf);
    }
    for (unsigned i = 0; ok && i < count; i++) {
        StateIO native_run = {0}, guest_run = {0};
        restore_machine(&base);
        nc_cpu.budget = budgets[i];
        if (!native(&nc_cpu))
            ok = failed("declined");
        serialize_machine(&native_run);
        restore_machine(&base);
        nc_cpu.budget = budgets[i];
        interp_call(&nc_cpu, entry);
        serialize_machine(&guest_run);
        ok = ok && same_machine(&native_run, &guest_run, current, budgets[i]);
        free(native_run.buf);
        free(guest_run.buf);
    }
    free(base.buf);
    return ok;
}

/* Budgets that move the next event through the routine, plus one far away. */
static const int sweep[] = {1,  2,  3,  4,  5,  6,   7,   8,    9,    10,    11, 12, 13,
                            14, 15, 16, 17, 18, 19,  20,  21,   22,   23,    24, 25, 26,
                            27, 28, 29, 30, 31, 32,  33,  34,   35,   36,    37, 38, 39,
                            40, 41, 53, 67, 97, 131, 257, 1000, 4096, 100000};
#define SWEEP sweep, sizeof sweep / sizeof sweep[0]

static bool check(const char *name, u32 entry, bool (*native)(CPUState *), int low) {
    current = name;
    if (getenv("NC_TEST_VERBOSE"))
        fprintf(stderr, "check %s\n", name);
    /* Budgets below the decline threshold make no sense as comparisons. */
    int budgets[sizeof sweep / sizeof sweep[0]];
    unsigned count = 0;
    for (unsigned i = 0; i < sizeof sweep / sizeof sweep[0]; i++)
        if (sweep[i] > low)
            budgets[count++] = sweep[i];
    return check_budgets(entry, native, low, budgets, count);
}

/* --- guest code for callees ---------------------------------------------------------------- */

enum { AT = 1, V0 = 2, A0 = 4, A1 = 5, A2 = 6, T0 = 8, T1 = 9, RA = 31 };
static u32 op_i(u32 op, u32 rs, u32 rt, u32 imm) {
    return op << 26 | rs << 21 | rt << 16 | (imm & 0xffff);
}
static u32 lui(u32 rt, u32 address) {
    return op_i(15, 0, rt, (address + 0x8000) >> 16);
}
static u32 lo(u32 address) {
    return address & 0xffff;
}
#define LW(rt, off, base) op_i(0x23, base, rt, off)
#define SW(rt, off, base) op_i(0x2b, base, rt, off)
#define LHU(rt, off, base) op_i(0x25, base, rt, off)
#define SH(rt, off, base) op_i(0x29, base, rt, off)
#define SB(rt, off, base) op_i(0x28, base, rt, off)
#define ADDIU(rt, rs, imm) op_i(9, rs, rt, imm)
#define JR(rs) ((rs) << 21 | 8)
#define J(target) (2u << 26 | (((target) >> 2) & 0x03ffffff))

typedef enum {
    STUB_PLAIN = 0,
    STUB_HALF_A2 = 1, /* store the next value's low halfword at 0(a2) (card sector) */
    STUB_FILE_A0 = 2, /* copy six words of the stub's data to 0(a0) (CdlFILE) */
    STUB_BYTE_A1 = 4, /* store the next value of the following stub's list at 3(a1) */
} StubKind;

typedef struct {
    u32 address, saved[2];
} Patch;
static Patch patches[STUB_COUNT];
static unsigned patch_count;

static u32 stub_values(unsigned index) {
    return VALUES + 0x100 * index;
}

/* Replace the routine at `address` with a stub that logs its return address and returns the
 * next value of its list (the last value repeats). */
static unsigned stub(u32 address, const u32 *values, unsigned count, StubKind kind) {
    const unsigned index = patch_count++;
    const u32 slot = SLOTS + 4 * index, list = stub_values(index);
    const u32 body = BODIES + 0x100 * index;
    patches[index] = (Patch){address, {MEM_R32(address), MEM_R32(address + 4)}};
    for (unsigned i = 0; i < 0x40; i++)
        MEM_W32(list + 4 * i, count ? values[i < count ? i : count - 1] : 0);
    MEM_W32(slot, list);
    u32 code[64];
    unsigned n = 0;
    code[n++] = lui(AT, TRACE);
    code[n++] = LW(T0, lo(TRACE), AT);
    code[n++] = 0;
    code[n++] = SW(RA, 0, T0);
    code[n++] = ADDIU(T0, T0, 4);
    code[n++] = SW(T0, lo(TRACE), AT);
    code[n++] = lui(AT, slot);
    code[n++] = LW(T0, lo(slot), AT);
    code[n++] = 0;
    code[n++] = LW(V0, 0, T0);
    code[n++] = ADDIU(T0, T0, 4);
    code[n++] = SW(T0, lo(slot), AT);
    if (kind & STUB_HALF_A2)
        code[n++] = SH(V0, 0, A2);
    if (kind & STUB_FILE_A0) {
        const u32 file = list + 0x80;
        for (unsigned i = 0; i < 6; i++) {
            code[n++] = lui(AT, file + 4 * i);
            code[n++] = LW(T1, lo(file + 4 * i), AT);
            code[n++] = 0;
            code[n++] = SW(T1, 4 * i, A0);
        }
    }
    if (kind & STUB_BYTE_A1) {
        const u32 next = slot + 4;
        code[n++] = lui(AT, next);
        code[n++] = LW(T0, lo(next), AT);
        code[n++] = 0;
        code[n++] = LW(T1, 0, T0);
        code[n++] = ADDIU(T0, T0, 4);
        code[n++] = SW(T0, lo(next), AT);
        code[n++] = SB(T1, 3, A1);
    }
    code[n++] = JR(RA);
    code[n++] = 0;
    for (unsigned i = 0; i < n; i++)
        MEM_W32(body + 4 * i, code[i]);
    MEM_W32(address, J(body));
    MEM_W32(address + 4, 0);
    return index;
}

static unsigned stub_const(u32 address, u32 value) {
    return stub(address, &value, 1, STUB_PLAIN);
}

/* A value list for a stub that is not installed (the second list of STUB_BYTE_A1). */
static void stub_list(const u32 *values, unsigned count) {
    const unsigned index = patch_count++;
    patches[index] = (Patch){0, {0, 0}};
    for (unsigned i = 0; i < 0x40; i++)
        MEM_W32(stub_values(index) + 4 * i, count ? values[i < count ? i : count - 1] : 0);
    MEM_W32(SLOTS + 4 * index, stub_values(index));
}

static void unstub_all(void) {
    while (patch_count) {
        const Patch *p = &patches[--patch_count];
        if (p->address) {
            MEM_W32(p->address, p->saved[0]);
            MEM_W32(p->address + 4, p->saved[1]);
        }
    }
    MEM_W32(TRACE, TRACE_BUF);
}

static void fresh_cpu(void) {
    CPUState cpu = {0};
    for (unsigned i = 1; i < 32; i++)
        cpu.r[i] = 0x01010101u * i;
    cpu.r[28] = GP;
    cpu.r[29] = STACK;
    cpu.r[31] = RETURN;
    cpu.cop0[12] = nc_cpu.cop0[12];
    cpu.budget = 4096;
    nc_cpu = cpu;
    MEM_W32(TRACE, TRACE_BUF);
}

static void args(u32 a0, u32 a1, u32 a2, u32 a3) {
    fresh_cpu();
    nc_cpu.r[4] = a0;
    nc_cpu.r[5] = a1;
    nc_cpu.r[6] = a2;
    nc_cpu.r[7] = a3;
}

static void put_string(u32 address, const char *text) {
    for (size_t i = 0; i <= strlen(text); i++)
        MEM_W8(address + (u32)i, (u8)text[i]);
}

/* --- memory card ----------------------------------------------------------------------------- */

static const u32 events_slot[8] = {0x3a8, 0x3b0, 0x3b4, 0x3bc, 0x400, 0x404, 0x408, 0x40c};

static bool card_events(void) {
    unstub_all();
    for (unsigned i = 0; i < 8; i++)
        MEM_W32(GP + events_slot[i], 0);
    fresh_cpu();
    if (!check("open events", CARD_OPEN_EVENTS, nc_psx2_card_open_events, 0))
        return false;
    for (unsigned i = 0; i < 3; i++) {
        static const struct {
            const char *name;
            u32 entry;
            bool (*native)(CPUState *);
        } tests[] = {{"test events", CARD_TEST_EVENTS, nc_psx2_card_test_events},
                     {"test sw events", CARD_TEST_SW, nc_psx2_card_test_sw_events},
                     {"test hw events", CARD_TEST_HW, nc_psx2_card_test_hw_events}};
        fresh_cpu();
        if (!check(tests[i].name, tests[i].entry, tests[i].native, 0))
            return false;
    }

    /* TestEvent fires on the n-th poll: every event of both groups, over two rounds. */
    for (unsigned fire = 1; fire <= 9; fire++) {
        for (unsigned hw = 0; hw < 2; hw++) {
            u32 values[16] = {0};
            values[fire - 1] = 1;
            unstub_all();
            stub(TEST_EVENT, values, 16, STUB_PLAIN);
            fresh_cpu();
            if (!check(hw ? "wait hw event" : "wait sw event", hw ? CARD_WAIT_HW : CARD_WAIT_SW,
                       hw ? nc_psx2_card_wait_hw_event : nc_psx2_card_wait_sw_event, 0))
                return false;
        }
    }

    /* The real BIOS: no card is inserted, so the probe times out. */
    unstub_all();
    args(0, 0, 0, 0);
    if (!check("probe (no card)", CARD_PROBE, nc_psx2_card_probe, 0))
        return false;
    fresh_cpu();
    if (!check("close events", CARD_CLOSE_EVENTS, nc_psx2_card_close_events, 0))
        return false;
    return true;
}

static bool card_probe_paths(void) {
    for (u32 first = 0; first < 5; first++)
        for (u32 second = 0; second < 5; second++)
            for (u32 formatted = 0; formatted < 2; formatted++) {
                if (first != 3 && second) /* the second probe follows a card change only */
                    continue;
                if (first != 0 && formatted)
                    continue;
                unstub_all();
                const u32 waits[] = {first, second};
                stub(CARD_WAIT_SW, waits, 2, STUB_PLAIN);
                stub_const(CARD_FORMATTED, formatted);
                stub_const(CARD_TEST_EVENTS, 0);
                stub_const(CARD_TEST_SW, 0);
                stub_const(CARD_TEST_HW, 0);
                stub_const(CARD_WAIT_HW, 0);
                stub_const(CARD_INFO, 1);
                stub_const(CARD_CLEAR, 1);
                stub_const(CARD_LOAD, 1);
                args(0x10, 0, 0, 0);
                if (!check("probe", CARD_PROBE, nc_psx2_card_probe, 0))
                    return false;
            }
    return true;
}

static bool card_formatted_paths(void) {
    static const u32 headers[] = {0x434d, 0x584d, 0x4358, 0}; /* "MC", "MX", "XC" */
    for (u32 wait = 0; wait < 2; wait++)
        for (unsigned h = 0; h < 4; h++) {
            unstub_all();
            stub_const(CARD_TEST_EVENTS, 0);
            stub_const(NEW_CARD, 1);
            stub(CARD_READ, &headers[h], 1, STUB_HALF_A2);
            stub_const(CARD_WAIT_HW, wait);
            args(0, 0, 0, 0);
            if (!check("card formatted", CARD_FORMATTED, nc_psx2_card_formatted, 0))
                return false;
        }
    return true;
}

static bool card_file_checks(void) {
    put_string(DATA, "BASLUS-00582NIGHT");
    for (unsigned found = 0; found < 2; found++) {
        unstub_all();
        stub_const(OPEN, found ? 3 : UINT32_MAX);
        stub_const(CLOSE, 1);
        args(0x10, DATA, 0, 0);
        if (!check("file exists", CARD_FILE_EXISTS, nc_psx2_card_file_exists, 0))
            return false;
    }
    unstub_all();
    return true;
}

/* --- display --------------------------------------------------------------------------------- */

static const u32 settings = DATA + 0x800;
static const u32 tim = DATA + 0x1000;

/* A 16-bit TIM without a palette: 4 x 2 pixels at (8, 16). */
static void build_tim(void) {
    MEM_W32(tim, 0x10);
    MEM_W32(tim + 4, 2);
    MEM_W32(tim + 8, 12 + 16);
    MEM_W16(tim + 12, 8);
    MEM_W16(tim + 14, 16);
    MEM_W16(tim + 16, 4);
    MEM_W16(tim + 18, 2);
    for (unsigned i = 0; i < 8; i++)
        MEM_W16(tim + 20 + 2 * i, (u16)(0x1234 * (i + 1)));
}

static bool display_paths(void) {
    unstub_all();
    MEM_W32(GP + 0x244, settings);
    static const u32 sizes[][3] = {{640, 256, 250}, {320, 480, 512}, {0xfffffffd, 0x1e1, 1}};
    for (unsigned i = 0; i < 3; i++) {
        args(sizes[i][0], sizes[i][1], sizes[i][2], 0);
        if (!check("init display buffers", INIT_BUFFERS, nc_psx2_init_display_buffers, 0))
            return false;
    }
    for (unsigned interlaced = 0; interlaced < 2; interlaced++) {
        MEM_W32(settings, interlaced ? 0x20000000 : 0xdfffffff);
        MEM_W8(settings + 0x18, 10 + 7 * interlaced);
        MEM_W8(settings + 0x19, 3);
        args(320, 240, 0, 300);
        MEM_W32(STACK + 0x10, 0x11);
        MEM_W32(STACK + 0x14, 0x22);
        MEM_W32(STACK + 0x18, 0x133);
        MEM_W32(STACK + 0x1c, BUFFERS);
        if (!check("setup display", SETUP_DISPLAY, nc_psx2_setup_display, 0))
            return false;
    }
    static const u8 offsets[][2] = {{10, 5}, {0, 0}, {255, 200}};
    for (unsigned i = 0; i < 3; i++) {
        MEM_W8(settings + 0x18, offsets[i][0]);
        MEM_W8(settings + 0x19, offsets[i][1]);
        fresh_cpu();
        if (!check("apply screen offset", APPLY_OFFSET, nc_psx2_apply_screen_offset, 0))
            return false;
    }
    fresh_cpu();
    if (!check("clear display", CLEAR_DISPLAY, nc_psx2_clear_display, 0))
        return false;
    fresh_cpu();
    if (!check("display on", DISPLAY_ON, nc_psx2_display_on, 0))
        return false;
    build_tim();
    args(tim, 0, 0, 0);
    if (!check("load screen tim", LOAD_SCREEN_TIM, nc_psx2_load_screen_tim, 0))
        return false;

    /* Again with every callee replaced by a stub that logs its return address. */
    static const u32 callees[] = {0x8007a470, 0x8007a490, 0x80074f84,   0x80075054,   0x80075e50,
                                  0x80076358, 0x80075fe4, INIT_BUFFERS, APPLY_OFFSET, 0x80078824,
                                  0x80078834, 0x80076114, CLEAR_DISPLAY};
    for (unsigned i = 0; i < 9; i++)
        stub_const(callees[i], i);
    args(640, 480, 300, 0);
    if (!check("clear display (stubs)", CLEAR_DISPLAY, nc_psx2_clear_display, 0))
        return false;
    for (unsigned i = 0; i < 2; i++) {
        MEM_W32(settings, i ? 0x20000000 : 0);
        args(256, 240, 0, 300);
        MEM_W32(STACK + 0x1c, BUFFERS);
        if (!check("setup display (stubs)", SETUP_DISPLAY, nc_psx2_setup_display, 0))
            return false;
    }
    unstub_all();
    for (unsigned i = 0; i < 7; i++)
        stub_const(callees[i], i);
    args(640, 480, 300, 0);
    if (!check("init display buffers (stubs)", INIT_BUFFERS, nc_psx2_init_display_buffers, 0))
        return false;
    unstub_all();
    stub_const(0x80075e50, 0);
    for (unsigned i = 9; i < 13; i++)
        stub_const(callees[i], i);
    args(tim, 0, 0, 0);
    if (!check("load screen tim (stubs)", LOAD_SCREEN_TIM, nc_psx2_load_screen_tim, 0))
        return false;
    unstub_all();
    return true;
}

/* --- heap ------------------------------------------------------------------------------------ */

static bool heap_call(const char *name, u32 entry, bool (*native)(CPUState *), int low, u32 a0,
                      u32 a1) {
    args(a0, a1, 0, 0);
    return check(name, entry, native, low);
}

static bool heap_paths(void) {
    unstub_all();
    args(HEAP, 0x3000, 0, 0);
    interp_call(&nc_cpu, INIT_HEAP); /* InitHeap itself is not handwritten here */
    const u32 sizes[] = {0x10, 0x200, 1, 0x7f, 0};
    u32 blocks[5];
    for (unsigned i = 0; i < 5; i++) {
        if (!heap_call("allocate", ALLOCATE, nc_psx2_allocate, 0, sizes[i], 0))
            return false;
        blocks[i] = nc_cpu.r[2];
    }
    return heap_call("allocate (no room)", ALLOCATE, nc_psx2_allocate, 0, 0x10000, 0) &&
           heap_call("find allocation", FIND, nc_psx2_find_allocation, 0, blocks[2], 0) &&
           heap_call("find allocation (unknown)", FIND, nc_psx2_find_allocation, 0, 4, 0) &&
           heap_call("free", FREE, nc_psx2_free, 0, blocks[1], 0) &&
           heap_call("free (null)", FREE, nc_psx2_free, 0, 0, 0) &&
           heap_call("free (unknown)", FREE, nc_psx2_free, 0, 8, 0) &&
           heap_call("allocate (reuse)", ALLOCATE, nc_psx2_allocate, 0, 0x100, 0) &&
           heap_call("resize (grow in place)", RESIZE, nc_psx2_resize, 0, blocks[0], 0x40) &&
           heap_call("resize (shrink)", RESIZE, nc_psx2_resize, 0, blocks[0], 0x8) &&
           heap_call("resize (same)", RESIZE, nc_psx2_resize, 0, blocks[0], 0x8) &&
           heap_call("resize (move)", RESIZE, nc_psx2_resize, 0, blocks[2], 0x400) &&
           heap_call("resize (new)", RESIZE, nc_psx2_resize, 0, 0, 0x20) &&
           heap_call("resize (to zero)", RESIZE, nc_psx2_resize, 0, blocks[3], 0) &&
           heap_call("resize (unknown)", RESIZE, nc_psx2_resize, 0, 12, 0x20) &&
           heap_call("resize (no room)", RESIZE, nc_psx2_resize, 0, blocks[0], 0x100000) &&
           heap_call("free (last)", FREE, nc_psx2_free, 0, blocks[4], 0);
}

/* --- startup --------------------------------------------------------------------------------- */

static bool start_paths(void) {
    unstub_all();
    stub_const(MAIN, 0);
    MEM_W32(0x8008ed7c, 0x200000);
    MEM_W32(0x8008ed78, 0x8000);
    fresh_cpu();
    bool ok = check("start", START, nc_psx2_start, 0);
    unstub_all();
    return ok;
}

/* --- rules (no disc) ------------------------------------------------------------------------- */

/* Fill the module with "jr ra; ori v0, zero, 0" so any callee returns 0. */
static void blank_module(void) {
    for (u32 a = 0x80018000; a < 0x80090000; a += 8) {
        MEM_W32(a, JR(RA));
        MEM_W32(a + 4, op_i(13, 0, V0, 0));
    }
}

static bool rules(void) {
    blank_module();
    current = "rules";
    static const struct {
        bool (*native)(CPUState *);
        int low;
    } declines[] = {
        {nc_psx2_card_open_events, 0},
        {nc_psx2_card_close_events, 0},
        {nc_psx2_card_test_events, 0},
        {nc_psx2_card_test_sw_events, 0},
        {nc_psx2_card_test_hw_events, 0},
        {nc_psx2_card_wait_sw_event, 0},
        {nc_psx2_card_wait_hw_event, 0},
        {nc_psx2_card_probe, 0},
        {nc_psx2_card_formatted, 0},
        {nc_psx2_card_file_exists, 0},
        {nc_psx2_init_display_buffers, 0},
        {nc_psx2_setup_display, 0},
        {nc_psx2_apply_screen_offset, 0},
        {nc_psx2_clear_display, 0},
        {nc_psx2_display_on, 0},
        {nc_psx2_load_screen_tim, 0},
        {nc_psx2_allocate, 0},
        {nc_psx2_resize, 0},
        {nc_psx2_free, 0},
        {nc_psx2_find_allocation, 0},
        {nc_psx2_start, 0},
    };
    for (unsigned i = 0; i < sizeof declines / sizeof declines[0]; i++) {
        fresh_cpu();
        nc_cpu.budget = declines[i].low;
        CPUState before = nc_cpu;
        static u8 ram[RAM_SIZE];
        memcpy(ram, nc_ram, RAM_SIZE);
        if (declines[i].native(&nc_cpu) || memcmp(&before, &nc_cpu, sizeof before) ||
            memcmp(ram, nc_ram, RAM_SIZE)) {
            fprintf(stderr, "rules: routine %u did not decline cleanly\n", i);
            return false;
        }
    }
    /* __start publishes the heap bounds and sets gp before jumping to main. */
    MEM_W32(0x8008ed7c, 0x200000);
    MEM_W32(0x8008ed78, 0x8000);
    fresh_cpu();
    nc_cpu.r[28] = 0;
    if (!nc_psx2_start(&nc_cpu) || nc_cpu.r[28] != GP || MEM_R32(0x8008ed80) != 0x800d83c0 ||
        MEM_R32(0x8008ed84) != 0x200000 - 0x8000 - 0xd83c0)
        return failed("start");
    return true;
}

int main(int argc, char **argv) {
    if (argc > 2)
        return 1;
    MEM_W32(TRACE, TRACE_BUF);
    if (argc == 1)
        return rules() ? 0 : 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    ExecInfo exe;
    if (!disc_open(argv[1]) || !exe_load("cdrom:\\PSX2.EXE;1", &exe))
        return 1;
    nc_set_module(NC_MOD_PSX2);
    bool ok = card_events() && card_probe_paths() && card_formatted_paths() && card_file_checks() &&
              display_paths() && heap_paths() && start_paths();
    disc_close();
    return ok ? 0 : 1;
}
