/* STREAM1-3.EXE, the FMV players' own code (src/decomp/stream_player.c). Without arguments:
 * rules checks on synthetic guest code. With the disc: every routine of each of the three
 * executables against the original instructions, comparing the whole machine. */
#include <stdio.h>
#include <stdlib.h>

#include "decomp/stream_player.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/interp.h"
#include "port/runtime.h"
#include "port/savestate.h"

enum {
    STACK = 0x801fe000,
    RETURN = 0x80010000,
    /* Test scratch above the players' BSS. */
    TRACE = 0x80100000, /* pointer to the next trace word */
    SLOTS = 0x80100010, /* per-stub value cursors */
    TRACE_BUF = 0x80101000,
    VALUES = 0x80108000, /* 0x100 bytes per stub */
    BODIES = 0x80110000, /* 0x100 bytes per stub */
    DATA = 0x80118000,
    FRAMES = 0x80120000, /* frame buffers and record: 0xA5A24 bytes */
    BITS = 0x801c8000,   /* bitstreams */
    OUT = 0x80040000,    /* decoder output */
    HEAP = 0x80060000,
    STUB_COUNT = 64,
};

/* STREAM1 addresses; `A` moves them to the module under test. */
enum {
    GP1 = 0x8003ab14,
    SKIP_INPUT = 0x80018e14,
    INIT_DISPLAY = 0x80018e84,
    GS_SET_PROJECTION = 0x80018ed4,
    MAIN = 0x80018ef4,
    CLEAR_VRAM = 0x80018fc8,
    LOAD_FILE = 0x8001913c,
    UPLOAD_TIM = 0x800191f8,
    SHOW_TIM = 0x80019238,
    START_READING = 0x800192cc,
    OPEN_STREAM = 0x80019310,
    INIT_FRAMES = 0x8001938c,
    STREAM_END = 0x80019458,
    SLICE_DONE = 0x80019468,
    NEXT_FRAME = 0x800196d4,
    DECODE_FRAME = 0x800198dc,
    WAIT_FRAME = 0x80019970,
    PLAY_MOVIE = 0x80019a68,
    INIT_HEAP = 0x80019f20,
    RESIZE = 0x80019f68,
    ALLOCATE = 0x8001a14c,
    FREE = 0x8001a2ac,
    FIND_ALLOCATION = 0x8001a37c,
    ALLOCATION_SIZE = 0x8001a3b8,
    COUNT_VBLANK = 0x8001a3f4,
    FRAME_TIMER = 0x8001a414,
    INIT_SHARED_RECORD = 0x8001a488,
    PRINTF = 0x8001a6c8,
    STRCPY = 0x8001a654,
    VSYNC = 0x8001b0bc,
    RESET_CALLBACK = 0x8001b300,
    STOP_CALLBACK = 0x8001b3f4,
    SET_DEF_DRAW_ENV = 0x8001c07c,
    SET_DEF_DISP_ENV = 0x8001c14c,
    RESET_GRAPH = 0x8001caa8,
    SET_DISP_MASK = 0x8001ceac,
    DRAW_SYNC = 0x8001cf48,
    CLEAR_IMAGE = 0x8001d0dc,
    LOAD_IMAGE = 0x8001d20c,
    PUT_DRAW_ENV = 0x8001d5bc,
    PUT_DISP_ENV = 0x8001d794,
    OPEN_TIM = 0x8001f91c,
    READ_TIM = 0x8001f92c,
    DEC_DCT_RESET = 0x800210b8,
    DEC_DCT_IN = 0x80021224,
    DEC_DCT_OUT = 0x800212a0,
    DEC_DCT_OUT_CALLBACK = 0x8002135c,
    DECODE_VLC = 0x80021838,
    VLC_LIMIT_SET = 0x80021888,
    VLC_LIMIT_CALL = 0x80021818,
    DECODE_VLC_V2 = 0x800218b8,
    DECODE_VLC_V3 = 0x80021bec,
    VLC_DC = 0x80021fc8,
    SPU_SET_COMMON_ATTR = 0x800221dc,
    ST_SET_RING = 0x8002312c,
    CD_INIT = 0x8002315c,
    CD_READY_CALLBACK = 0x80023408,
    CD_CONTROL = 0x80023420,
    CD_CONTROL_B = 0x80023684,
    CD_DATA_CALLBACK = 0x80023810,
    CD_SEARCH_FILE = 0x800250a8,
    CD_READ2 = 0x80026140,
    RING_CALLBACK = 0x80026254,
    ST_SET_STREAM = 0x80026344,
    ST_FREE_RING = 0x800263cc,
    ST_GET_NEXT = 0x800264c8,
    ST_CD_INTERRUPT = 0x800265ac,
    START = 0x8002710c,
    EMPTY_HOOK = 0x80027174,

    VLC_LIMIT = 0x800285dc,
    MAIN_HEAP = 0x8003ab0c,
    MAIN_HEAP_SIZE = 0x8003ab10,
    MEMORY_SIZE = 0x8003aaf0,
    STACK_SIZE = 0x8003aaec,
    RING_SLOT = 0x8003ea48,
    RING_BASE = 0x8003ea64,
    RING_NEXT = 0x8003ea44,
    RING_USER_CALLBACK = 0x8003d1c0,
    SECTOR_PENDING = 0x8003d1c8,
};

static NcStream mod;
static u32 A(u32 addr) {
    if (addr < 0x80018034u || mod == NC_STREAM1)
        return addr;
    return addr - (addr <= MAIN ? 0x14 : 0x28);
}
static u32 gp(void) {
    return A(GP1);
}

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
    fprintf(stderr, "STREAM%d %s, budget %d: state differs at byte %zu of %zu/%zu", mod + 1, name,
            budget, at, a->len, b->len);
    if (at < sizeof(CPUState))
        fprintf(stderr, " (CPUState offset %zu: register %zu)", at, at / 4);
    else if (at < sizeof(CPUState) + RAM_SIZE)
        fprintf(stderr, " (RAM %08x)", (unsigned)(0x80000000u + at - sizeof(CPUState)));
    fprintf(stderr, "\n");
    return false;
}

static const char *current = "";
static bool failed(const char *what) {
    fprintf(stderr, "STREAM%d %s: %s\n", mod + 1, current, what);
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

/* Budgets that move the next event through the routine, plus some far away. */
static const int sweep[] = {1,  2,  3,  4,  5,   6,   7,   8,    9,    10,    11, 12,
                            13, 14, 15, 16, 17,  18,  19,  20,   23,   29,    31, 37,
                            41, 53, 67, 97, 131, 257, 400, 1000, 4096, 100000};
#define SWEEP_COUNT (sizeof sweep / sizeof sweep[0])

/* Compare at every sweep budget above `low`, the highest budget at which the routine declines. */
static bool check_low(const char *name, u32 stream1_entry, bool (*native)(CPUState *), int low) {
    current = name;
    if (getenv("NC_TEST_VERBOSE"))
        fprintf(stderr, "STREAM%d check %s\n", mod + 1, name);
    int budgets[SWEEP_COUNT];
    unsigned count = 0;
    for (unsigned i = 0; i < SWEEP_COUNT; i++)
        if (sweep[i] > low)
            budgets[count++] = sweep[i];
    return check_budgets(A(stream1_entry), native, low, budgets, count);
}

static bool check(const char *name, u32 stream1_entry, bool (*native)(CPUState *)) {
    return check_low(name, stream1_entry, native, 1);
}

/* Fewer budgets, for long runs. */
static bool check_long(const char *name, u32 stream1_entry, bool (*native)(CPUState *)) {
    static const int budgets[] = {2, 7, 64, 1000, 100000, 1 << 24};
    current = name;
    if (getenv("NC_TEST_VERBOSE"))
        fprintf(stderr, "STREAM%d check %s\n", mod + 1, name);
    return check_budgets(A(stream1_entry), native, 1, budgets, sizeof budgets / sizeof budgets[0]);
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
#define ADDIU(rt, rs, imm) op_i(9, rs, rt, imm)
#define JR(rs) ((rs) << 21 | 8)
#define J(target) (2u << 26 | (((target) >> 2) & 0x03ffffff))

typedef struct {
    u32 address, saved[2];
} Patch;
static Patch patches[STUB_COUNT];
static unsigned patch_count;

static u32 stub_values(unsigned index) {
    return VALUES + 0x100 * index;
}

/* Replace the routine at `address` (a STREAM1 address) with a stub that logs its return
 * address and returns the next value of its list (the last value repeats). With `store`, the
 * stub also stores the value there; with `file`, it copies six words of its data to 0(a0). */
static unsigned stub_ex(u32 stream1_address, const u32 *values, unsigned count, u32 store,
                        bool file) {
    const u32 address = A(stream1_address);
    const unsigned index = patch_count++;
    const u32 slot = SLOTS + 4 * index, list = stub_values(index);
    const u32 body = BODIES + 0x100 * index;
    patches[index] = (Patch){address, {MEM_R32(address), MEM_R32(address + 4)}};
    for (unsigned i = 0; i < 0x20; i++)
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
    if (store) {
        code[n++] = lui(AT, store);
        code[n++] = SW(V0, lo(store), AT);
    }
    if (file) {
        const u32 words = list + 0x80;
        for (unsigned i = 0; i < 6; i++) {
            code[n++] = lui(AT, words + 4 * i);
            code[n++] = LW(T1, lo(words + 4 * i), AT);
            code[n++] = 0;
            code[n++] = SW(T1, 4 * i, A0);
        }
    }
    code[n++] = JR(RA);
    code[n++] = 0;
    for (unsigned i = 0; i < n; i++)
        MEM_W32(body + 4 * i, code[i]);
    MEM_W32(address, J(body));
    MEM_W32(address + 4, 0);
    return index;
}

static unsigned stub(u32 stream1_address, const u32 *values, unsigned count) {
    return stub_ex(stream1_address, values, count, 0, false);
}

static unsigned stub_const(u32 stream1_address, u32 value) {
    return stub(stream1_address, &value, 1);
}

static void stub_all(const u32 *addresses, unsigned count) {
    for (unsigned i = 0; i < count; i++)
        stub_const(addresses[i], i);
}

static void unstub_all(void) {
    while (patch_count) {
        const Patch *p = &patches[--patch_count];
        MEM_W32(p->address, p->saved[0]);
        MEM_W32(p->address + 4, p->saved[1]);
    }
    MEM_W32(TRACE, TRACE_BUF);
}

static void fresh_cpu(void) {
    CPUState cpu = {0};
    for (unsigned i = 1; i < 32; i++)
        cpu.r[i] = 0x01010101u * i;
    cpu.r[28] = gp();
    cpu.r[29] = STACK;
    cpu.r[31] = RETURN;
    cpu.cop0[12] = nc_cpu.cop0[12];
    cpu.hi = 0x12345678;
    cpu.lo = 0x9abcdef0;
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

static u32 rng = 1;
static u32 random_word(void) {
    rng = rng * 1103515245u + 12345u;
    const u32 high = rng >> 16;
    rng = rng * 1103515245u + 12345u;
    return high << 16 | rng >> 16;
}

/* --- wrappers ----------------------------------------------------------------------------------
 */

#define WRAP(name)                                                                                 \
    static bool w_##name(CPUState *c) {                                                            \
        return nc_stream_##name(c, mod);                                                           \
    }
WRAP(start)
WRAP(main)
WRAP(skip_input_pad)
WRAP(clear_vram)
WRAP(upload_tim)
WRAP(show_tim)
WRAP(play_movie)
WRAP(start_reading)
WRAP(open_stream)
WRAP(init_frames)
WRAP(stream_end)
WRAP(slice_done)
WRAP(next_frame)
WRAP(decode_frame)
WRAP(wait_frame)
WRAP(ring_callback)
WRAP(decode_vlc)
WRAP(vlc_limit)
WRAP(call_vlc_limit)
WRAP(decode_vlc_v2)
WRAP(decode_vlc_v3)
WRAP(vlc_dc)
WRAP(init_heap)
WRAP(resize)
WRAP(allocate)
WRAP(free)
WRAP(find_allocation)
WRAP(allocation_size)
WRAP(count_vblank)
WRAP(frame_timer)
WRAP(init_shared_record)
static NcStreamWarning warning_case;
static bool heap_warning(CPUState *c) {
    return nc_stream_heap_warning(c, mod, warning_case);
}

/* --- frame record ------------------------------------------------------------------------------
 */

enum { RECORD = FRAMES + 0xa5a00, SETTINGS_RECORD = DATA + 0x800 };

/* A frame record mid-movie: area 0 at (0, 0), area 1 at (0, 256), `shown` on screen, the slice
 * at x within it. */
static void setup_record(u32 width, u32 height, u32 shown, u32 slice_x, u32 slice_w) {
    MEM_W32(gp() + 0x78, FRAMES);
    MEM_W32(RECORD + 0x00, shown ^ 1);
    for (unsigned i = 0; i < 2; i++) {
        MEM_W16(RECORD + 0x04 + 8 * i, 0);
        MEM_W16(RECORD + 0x06 + 8 * i, (u16)(256 * i));
        MEM_W16(RECORD + 0x08 + 8 * i, (u16)width);
        MEM_W16(RECORD + 0x0a + 8 * i, (u16)height);
    }
    MEM_W32(RECORD + 0x14, shown);
    MEM_W16(RECORD + 0x18, (u16)slice_x);
    MEM_W16(RECORD + 0x1a, (u16)(256 * shown));
    MEM_W16(RECORD + 0x1c, (u16)slice_w);
    MEM_W16(RECORD + 0x1e, (u16)height);
    MEM_W32(RECORD + 0x20, 0);
}

/* --- startup, main and screens -----------------------------------------------------------------
 */

static bool startup_paths(void) {
    unstub_all();
    stub_const(MAIN, 0);
    MEM_W32(A(MEMORY_SIZE), 0x200000);
    MEM_W32(A(STACK_SIZE), 0x8000);
    fresh_cpu();
    if (!check_low("start", START, w_start, 0))
        return false;
    unstub_all();

    static const u32 callees[] = {EMPTY_HOOK, RESET_CALLBACK, INIT_DISPLAY,     RESET_GRAPH,
                                  INIT_HEAP,  CD_INIT,        PLAY_MOVIE,       CLEAR_VRAM,
                                  SHOW_TIM,   STOP_CALLBACK,  GS_SET_PROJECTION};
    stub_all(callees, sizeof callees / sizeof callees[0]);
    MEM_W32(A(MAIN_HEAP), 0x8003f000);
    MEM_W32(A(MAIN_HEAP_SIZE), 0x1000);
    MEM_W32(gp() + 0x40, SETTINGS_RECORD);
    fresh_cpu();
    if (!check("main", MAIN, w_main))
        return false;
    unstub_all();

    stub_const(SKIP_INPUT, 0x101);
    fresh_cpu();
    if (!check("skip input pad", 0x80018e10, w_skip_input_pad))
        return false;
    unstub_all();

    static const u32 drawing[] = {CLEAR_IMAGE, DRAW_SYNC, OPEN_TIM, READ_TIM, LOAD_IMAGE};
    stub_all(drawing, sizeof drawing / sizeof drawing[0]);
    fresh_cpu();
    if (!check("clear vram", CLEAR_VRAM, w_clear_vram))
        return false;
    args(DATA, 0, 0, 0);
    MEM_W32(STACK - 0x30 + 0x1c, DATA + 0x100);
    MEM_W32(STACK - 0x30 + 0x20, DATA + 0x200);
    if (!check("upload tim", UPLOAD_TIM, w_upload_tim))
        return false;
    unstub_all();

    MEM_W8(SETTINGS_RECORD + 0x18, 13);
    MEM_W8(SETTINGS_RECORD + 0x19, 2);
    for (unsigned found = 0; found < 2; found++) {
        static const u32 screen[] = {SET_DEF_DISP_ENV, UPLOAD_TIM, PUT_DISP_ENV, FREE};
        stub_all(screen, sizeof screen / sizeof screen[0]);
        stub_const(LOAD_FILE, found ? DATA : 0);
        args(0x80018028, 0, 320, 256);
        if (!check("show tim", SHOW_TIM, w_show_tim))
            return false;
        unstub_all();
    }
    return true;
}

/* --- playback ------------------------------------------------------------------------------- */

static bool reading_paths(void) {
    static const struct {
        u32 seeks[4], reads[4];
    } cases[] = {{{1}, {1}}, {{0, 0, 1}, {0, 1}}, {{0, 1}, {0, 0, 0, 1}}};
    for (unsigned i = 0; i < 3; i++) {
        unstub_all();
        stub(CD_CONTROL, cases[i].seeks, 4);
        stub(CD_READ2, cases[i].reads, 4);
        fresh_cpu();
        if (!check("start reading", START_READING, w_start_reading))
            return false;
    }
    unstub_all();
    static const u32 callees[] = {DEC_DCT_RESET, DEC_DCT_OUT_CALLBACK, ST_SET_RING, ST_SET_STREAM,
                                  START_READING};
    stub_all(callees, sizeof callees / sizeof callees[0]);
    MEM_W32(gp() + 0x70, DATA + 0x1000);
    args(0x0fffffff, A(SLICE_DONE), A(STREAM_END), 0);
    if (!check("open stream", OPEN_STREAM, w_open_stream))
        return false;
    unstub_all();

    MEM_W32(gp() + 0x78, FRAMES);
    args(240, 16, 240, 272);
    if (!check("init frames", INIT_FRAMES, w_init_frames))
        return false;
    fresh_cpu();
    if (!check("stream end", STREAM_END, w_stream_end))
        return false;
    return true;
}

static bool slice_paths(void) {
    /* width, slice x and width, pending sector, half-width column, shown buffer */
    static const struct {
        u32 width, height, x, w, pending, half, shown;
    } cases[] = {
        {480, 240, 0, 24, 0, 0, 0},   {480, 240, 24, 24, 1, 1, 1}, {480, 240, 456, 24, 0, 0, 0},
        {492, 224, 0, 24, 0, 1, 0},   {492, 224, 12, 24, 0, 0, 1}, {480, 0, 0, 24, 0, 0, 0},
        {480, 240, 480, 24, 0, 0, 1}, {360, 16, 0, 0, 0, 1, 0},    {500, 1, 30, 7, 1, 0, 1},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        unstub_all();
        static const u32 callees[] = {ST_CD_INTERRUPT, LOAD_IMAGE, DEC_DCT_OUT};
        stub_all(callees, 3);
        setup_record(cases[i].width, cases[i].height, cases[i].shown, cases[i].x, cases[i].w);
        MEM_W32(A(SECTOR_PENDING), cases[i].pending);
        MEM_W32(gp() + 0x68, cases[i].half);
        fresh_cpu();
        if (!check("slice done", SLICE_DONE, w_slice_done))
            return false;
    }
    unstub_all();

    /* The wait: already done, done by an interrupt-free timeout is too long to sweep. */
    setup_record(480, 240, 1, 480, 24);
    MEM_W32(RECORD + 0x20, 1);
    fresh_cpu();
    if (!check("wait frame", WAIT_FRAME, w_wait_frame))
        return false;
    if (getenv("NC_TEST_SLOW")) {
        setup_record(480, 240, 0, 24, 24);
        fresh_cpu();
        if (!check_budgets(A(WAIT_FRAME), w_wait_frame, 0, (const int[]){1 << 20}, 1))
            return false;
    }
    return true;
}

/* A sector header: frame number, size, sector count per frame and the stream's two words. */
static void setup_header(u32 header, u32 frame, u32 w, u32 h, u32 sectors, bool same) {
    MEM_W16(header + 6, (u16)sectors);
    MEM_W32(header + 8, frame);
    MEM_W16(header + 0x10, (u16)w);
    MEM_W16(header + 0x12, (u16)h);
    MEM_W32(header + 0x14, 0x80010160);
    MEM_W32(header + 0x18, 0x00000123);
    MEM_W32(DATA + 0x2000, same ? 0x80010160 : 0x80010161);
    MEM_W32(DATA + 0x2004, same ? 0x00000123 : 0x00000124);
}

static bool next_frame_paths(void) {
    const u32 header = DATA + 0x2100;
    static const struct {
        u32 misses, frame, w, h, sectors, checked, size, last, count, same_id, same_size;
    } cases[] = {
        {0, 5, 320, 240, 10, 0, 0x50000, 0, 0, 1, 1},
        {1, 5, 320, 240, 10, 1, 0x50000, 4, 100, 1, 0},
        {3, 2, 320, 240, 10, 1, 0x50000, 4, 100, 1, 1},
        {0, 95, 320, 240, 10, 1, 0x50000, 94, 100, 1, 1},
        {0, 5, 320, 240, 10, 0, 0xfffff000, 0, 0, 1, 1},
        {0, 5, 320, 240, 0, 0, 0x50000, 0, 0, 1, 1},
        {0, 5, 320, 240, 10, 0, 0x50000, 0, 0, 0, 1},
        {0, 5, 321, 239, 3, 0, 0x7ff, 0, 0, 1, 0},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        unstub_all();
        u32 nexts[8] = {0};
        for (unsigned m = 0; m < cases[i].misses; m++)
            nexts[m] = 1;
        stub(ST_GET_NEXT, nexts, 8);
        stub_const(ST_FREE_RING, 0);
        stub_const(CLEAR_IMAGE, 0);
        setup_record(480, 240, 0, 0, 24);
        setup_header(header, cases[i].frame, cases[i].w, cases[i].h, cases[i].sectors,
                     cases[i].same_id);
        MEM_W32(gp() + 0x60, header);
        MEM_W32(gp() + 0x18, cases[i].checked);
        MEM_W32(gp() + 0x58, cases[i].size);
        MEM_W32(gp() + 0x80, cases[i].last);
        MEM_W32(gp() + 0x7c, cases[i].count);
        MEM_W32(gp() + 0x1c, 0);
        MEM_W32(gp() + 0x10, cases[i].same_size ? cases[i].w : 0);
        MEM_W32(gp() + 0x14, cases[i].h);
        fresh_cpu();
        MEM_W32(STACK - 0x28 + 0x18, DATA + 0x2000);
        if (!check("next frame", NEXT_FRAME, w_next_frame))
            return false;
    }

    /* decode_frame: a frame at once, or after a few empty polls. */
    for (unsigned misses = 0; misses < 3; misses++) {
        unstub_all();
        u32 frames[4] = {0};
        frames[misses] = DATA + 0x2000;
        stub(NEXT_FRAME, frames, 4);
        stub_const(DECODE_VLC, 0);
        stub_const(ST_FREE_RING, 0);
        setup_record(480, 240, misses & 1, 0, 24);
        fresh_cpu();
        if (!check("decode frame", DECODE_FRAME, w_decode_frame))
            return false;
    }
    unstub_all();
    return true;
}

static bool play_paths(void) {
    /* search result, frames before the skip, done before the first frame, stop flag sequence */
    static const struct {
        u32 found, skip_at, stream_done, stop_at, x, y;
    } cases[] = {
        {0, 0, 0, 0, 0, 0}, {1, 1, 0, 0, 0, 0}, {1, 3, 0, 0, 16, 8},     {1, 0, 1, 0, 0, 0},
        {1, 0, 0, 1, 1, 1}, {1, 4, 0, 3, 7, 0}, {1, 2, 0, 0, 0xffff, 3},
    };
    put_string(DATA + 0x3000, "\\MOVIE.STR;1");
    MEM_W32(gp() + 0x40, SETTINGS_RECORD);
    MEM_W8(SETTINGS_RECORD + 0x18, 12);
    MEM_W8(SETTINGS_RECORD + 0x19, 4);
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        unstub_all();
        static const u32 callees[] = {SPU_SET_COMMON_ATTR,
                                      DEC_DCT_OUT_CALLBACK,
                                      CD_DATA_CALLBACK,
                                      CD_READY_CALLBACK,
                                      STRCPY,
                                      INIT_FRAMES,
                                      OPEN_STREAM,
                                      DEC_DCT_IN,
                                      DEC_DCT_OUT,
                                      WAIT_FRAME,
                                      VSYNC,
                                      SET_DEF_DISP_ENV,
                                      SET_DEF_DRAW_ENV,
                                      PUT_DISP_ENV,
                                      PUT_DRAW_ENV,
                                      SET_DISP_MASK,
                                      DEC_DCT_RESET,
                                      CD_CONTROL_B,
                                      FREE};
        stub_all(callees, sizeof callees / sizeof callees[0]);
        const u32 buffers[] = {FRAMES, DATA + 0x4000};
        stub(ALLOCATE, buffers, 2);
        const unsigned search = stub_ex(CD_SEARCH_FILE, &cases[i].found, 1, 0, true);
        const u32 file[] = {0x00451202, 0x00a00000, 0x564f4d00, 0x532e4549, 0x313b5254, 0};
        for (unsigned w = 0; w < 6; w++)
            MEM_W32(stub_values(search) + 0x80 + 4 * w, file[w]);
        u32 skips[8] = {0}, stops[8] = {0};
        if (cases[i].skip_at)
            skips[cases[i].skip_at - 1] = 0x100;
        else
            skips[7] = 1;
        if (cases[i].stop_at)
            for (unsigned s = cases[i].stop_at - 1; s < 8; s++)
                stops[s] = 1;
        stub(SKIP_INPUT, skips, 8);
        stub_ex(DECODE_FRAME, stops, 8, gp() + 0x1c, false);
        MEM_W32(gp() + 0x74, cases[i].stream_done);
        setup_record(480, 240, 0, 0, 24);
        args(DATA + 0x3000, cases[i].x, cases[i].y, 0);
        if (!check("play movie", PLAY_MOVIE, w_play_movie))
            return false;
    }
    unstub_all();
    return true;
}

static bool ring_paths(void) {
    const u32 ring = DATA + 0x5000;
    for (unsigned i = 0; i < 32; i++)
        MEM_W32(ring + 4 * i, 0x11111111u * i + 0x01020304u);
    for (unsigned with_callback = 0; with_callback < 2; with_callback++)
        for (unsigned slot = 0; slot < 3; slot++) {
            unstub_all();
            stub_const(0x80018000, 7);
            MEM_W32(A(RING_SLOT), slot);
            MEM_W32(A(RING_BASE), ring);
            MEM_W32(A(RING_NEXT), (slot + 1) % 3);
            MEM_W32(A(RING_USER_CALLBACK), with_callback ? A(0x80018000) : 0);
            fresh_cpu();
            if (!check("ring callback", RING_CALLBACK, w_ring_callback))
                return false;
        }
    unstub_all();
    return true;
}

/* --- the bitstream decoder ------------------------------------------------------------------- */

/* A frame: the MDEC header words, the scale, the version, then random bits. */
static void setup_bitstream(u32 at, u32 version, u32 scale, u32 seed, u32 halfwords) {
    rng = seed;
    MEM_W16(at, 0x0200);
    MEM_W16(at + 2, 0x3800);
    MEM_W16(at + 4, (u16)scale);
    MEM_W16(at + 6, (u16)version);
    for (u32 i = 0; i < halfwords; i++)
        MEM_W16(at + 8 + 2 * i, (u16)random_word());
}

static bool vlc_paths(void) {
    unstub_all();
    for (unsigned limit = 0; limit < 2; limit++) {
        args(limit ? 0x123 : 0, 0, 0, 0);
        MEM_W32(A(VLC_LIMIT), 0xabcdef);
        if (!check("vlc limit", VLC_LIMIT_SET, w_vlc_limit))
            return false;
        args(limit ? 0x123 : 0, 0, 0, 0);
        MEM_W32(A(VLC_LIMIT), 0xabcdef);
        if (!check("vlc limit wrapper", VLC_LIMIT_CALL, w_call_vlc_limit))
            return false;
    }

    /* The register decoder, by limit-sized pieces, on versions 1, 2 and others. */
    static const u32 versions[] = {2, 1, 3, 0};
    for (unsigned v = 0; v < 4; v++)
        for (unsigned seed = 1; seed < 4; seed++) {
            setup_bitstream(BITS, versions[v], 0x10 + seed, seed * 7919 + v, 0x8000);
            MEM_W32(A(VLC_LIMIT), 0x400 >> (seed & 1));
            args(BITS, OUT, 0, 0);
            if (!check("decode vlc v2", DECODE_VLC_V2, w_decode_vlc_v2))
                return false;
            if (getenv("NC_TEST_VERBOSE"))
                fprintf(stderr, "  v2 -> %d\n", (int)nc_cpu.r[2]);
            if (versions[v] > 2)
                continue;
            for (unsigned piece = 0; piece < 4 && nc_cpu.r[2] == 1; piece++) {
                args(0, 0, 0, 0);
                if (!check("decode vlc v2 (continued)", DECODE_VLC_V2, w_decode_vlc_v2))
                    return false;
            }
        }

    /* The memory decoder runs to the end of the frame: give it one. */
    for (unsigned v = 0; v < 2; v++)
        for (unsigned seed = 1; seed < 5; seed++) {
            setup_bitstream(BITS, v ? 3 : 2, 0x20 + seed, seed * 104729 + v, 0x8000);
            args(BITS, OUT, 0, 0);
            if (!check_long("decode vlc v3", DECODE_VLC_V3, w_decode_vlc_v3))
                return false;
            if (getenv("NC_TEST_VERBOSE"))
                fprintf(stderr, "  v3 -> %d, input %08x\n", (int)nc_cpu.r[2],
                        MEM_R32(A(0x8003d1bc)));
        }

    /* DC differences for each block of a macroblock. */
    for (unsigned block = 0; block < 7; block++)
        for (unsigned seed = 0; seed < 4; seed++) {
            rng = seed * 31 + block;
            MEM_W32(A(0x8003d200), block);
            MEM_W32(A(0x8003d204), random_word());
            MEM_W32(A(0x8003d210), seed * 5);
            MEM_W32(A(0x8003d1bc), BITS + 0x100);
            MEM_W32(A(0x8003d168), 100);
            MEM_W32(A(0x8003ea68), (u32)-100);
            MEM_W32(A(0x8003d218), 7);
            fresh_cpu();
            if (!check("vlc dc", VLC_DC, w_vlc_dc))
                return false;
        }

    /* The dispatcher: the register decoder's -1 falls back to the memory decoder. */
    for (unsigned v2 = 0; v2 < 3; v2++) {
        unstub_all();
        stub_const(DECODE_VLC_V2, v2 == 2 ? UINT32_MAX : v2);
        stub_const(DECODE_VLC_V3, 0);
        args(BITS, OUT, 0, 0);
        if (!check("decode vlc", DECODE_VLC, w_decode_vlc))
            return false;
    }
    unstub_all();
    return true;
}

/* --- heap and timer ----------------------------------------------------------------------------
 */

static bool heap_call(const char *name, u32 entry, bool (*native)(CPUState *), u32 a0, u32 a1,
                      int low) {
    args(a0, a1, 0, 0);
    return check_low(name, entry, native, low);
}

static bool heap_paths(void) {
    unstub_all();
    for (unsigned misalign = 0; misalign < 4; misalign += 3)
        if (!heap_call("init heap", INIT_HEAP, w_init_heap, HEAP + misalign, 0x3000, 0))
            return false;
    const u32 sizes[] = {0x10, 0x200, 1, 0x7f, 0};
    u32 blocks[5];
    for (unsigned i = 0; i < 5; i++) {
        if (!heap_call("allocate", ALLOCATE, w_allocate, sizes[i], 0, 0))
            return false;
        blocks[i] = nc_cpu.r[2];
    }
    if (!heap_call("allocate (no room)", ALLOCATE, w_allocate, 0x10000, 0, 0) ||
        !heap_call("allocation size", ALLOCATION_SIZE, w_allocation_size, blocks[1], 0, 0) ||
        !heap_call("allocation size (null)", ALLOCATION_SIZE, w_allocation_size, 0, 0, 0) ||
        !heap_call("find allocation", FIND_ALLOCATION, w_find_allocation, blocks[2], 0, 0) ||
        !heap_call("free", FREE, w_free, blocks[1], 0, 0) ||
        !heap_call("free (null)", FREE, w_free, 0, 0, 0) ||
        !heap_call("free (unknown)", FREE, w_free, 8, 0, 0) ||
        !heap_call("resize (grow in place)", RESIZE, w_resize, blocks[0], 0x40, 0) ||
        !heap_call("resize (shrink)", RESIZE, w_resize, blocks[0], 0x8, 0) ||
        !heap_call("resize (move)", RESIZE, w_resize, blocks[2], 0x400, 0) ||
        !heap_call("resize (new)", RESIZE, w_resize, 0, 0x20, 0) ||
        !heap_call("resize (to zero)", RESIZE, w_resize, blocks[3], 0, 0))
        return false;
    static const u32 entries[] = {0x80019e80, 0x80019ea8, 0x80019ed0, 0x80019ef8};
    for (unsigned w = 0; w < 4; w++) {
        warning_case = (NcStreamWarning)w;
        args(0, 0, 0, 0);
        if (!check_low("heap warning", entries[w], heap_warning, 0))
            return false;
    }

    for (unsigned i = 0; i < 3; i++) {
        MEM_W32(gp() + 0x38, 0xfffffffe + i);
        MEM_W32(gp() + 0x30, 7 * i);
        fresh_cpu();
        if (!check_low("count vblank", COUNT_VBLANK, w_count_vblank, 0))
            return false;
    }
    for (unsigned m = 0; m < 8; m++) {
        MEM_W32(gp() + 0x38, 1000);
        MEM_W32(gp() + 0x34, 900);
        MEM_W32(gp() + 0x5c, 33);
        args(m & 1, m & 2, m & 4, 0);
        if (!check_low("frame timer", FRAME_TIMER, w_frame_timer, 0))
            return false;
    }
    MEM_W32(gp() + 0x40, SETTINGS_RECORD);
    fresh_cpu();
    /* Every budget through the 75-cycle routine, so an event lands on each instruction. */
    int record_budgets[82];
    for (int i = 0; i < 80; i++)
        record_budgets[i] = i + 1;
    record_budgets[80] = 4096;
    record_budgets[81] = 100000;
    current = "init shared record";
    return check_budgets(A(INIT_SHARED_RECORD), w_init_shared_record, 0, record_budgets, 82);
}

/* --- rules (no disc) ------------------------------------------------------------------------- */

/* Fill the module slot with "jr ra; ori v0, zero, 0" so any callee returns 0. */
static void blank_module(void) {
    for (u32 a = 0x80018000; a < 0x80040000; a += 8) {
        MEM_W32(a, JR(RA));
        MEM_W32(a + 4, op_i(13, 0, V0, 0));
    }
}

static bool rules(void) {
    blank_module();
    current = "rules";
    static bool (*const natives[])(CPUState *) = {
        w_main,
        w_skip_input_pad,
        w_clear_vram,
        w_upload_tim,
        w_show_tim,
        w_play_movie,
        w_start_reading,
        w_open_stream,
        w_init_frames,
        w_stream_end,
        w_slice_done,
        w_next_frame,
        w_decode_frame,
        w_wait_frame,
        w_ring_callback,
        w_decode_vlc,
        w_vlc_limit,
        w_decode_vlc_v2,
        w_decode_vlc_v3,
        w_vlc_dc,
        /* These run at any positive budget and decline only at zero. */
        w_start,
        w_count_vblank,
        w_frame_timer,
        w_init_shared_record,
        w_init_heap,
    };
    const unsigned exact_from = sizeof natives / sizeof natives[0] - 5;
    for (unsigned s = 0; s < 3; s++) {
        mod = (NcStream)s;
        for (unsigned i = 0; i < sizeof natives / sizeof natives[0]; i++) {
            fresh_cpu();
            nc_cpu.budget = i >= exact_from ? 0 : 1;
            CPUState before = nc_cpu;
            static u8 ram[RAM_SIZE];
            memcpy(ram, nc_ram, RAM_SIZE);
            if (natives[i](&nc_cpu) || memcmp(&before, &nc_cpu, sizeof before) ||
                memcmp(ram, nc_ram, RAM_SIZE)) {
                fprintf(stderr, "rules: routine %u did not decline cleanly\n", i);
                return false;
            }
        }
    }
    mod = NC_STREAM1;

    /* The display areas and the first slice. */
    MEM_W32(gp() + 0x78, FRAMES);
    args(240, 16, 240, 272);
    if (!w_init_frames(&nc_cpu) || MEM_R16(RECORD + 0x04) != 240 ||
        MEM_R16(RECORD + 0x08) != 0x3c0 || MEM_R16(RECORD + 0x0e) != 272 ||
        MEM_R16(RECORD + 0x12) != 240 || MEM_R16(RECORD + 0x1c) != 24 ||
        MEM_R32(RECORD + 0x14) != 0 || nc_cpu.budget != 4096 - 53)
        return failed("init frames");

    /* The end-of-stream callback asks the loop to stop. */
    fresh_cpu();
    MEM_W32(gp() + 0x1c, 0);
    if (!w_stream_end(&nc_cpu) || MEM_R32(gp() + 0x1c) != 1 || nc_cpu.budget != 4096 - 4)
        return failed("stream end");

    /* The decoder limit is kept in halfwords and returned as stored. */
    MEM_W32(VLC_LIMIT, 0x40);
    args(0x100, 0, 0, 0);
    if (!w_vlc_limit(&nc_cpu) || nc_cpu.r[2] != 0x40 || MEM_R32(VLC_LIMIT) != 0x200)
        return failed("vlc limit");
    args(0, 0, 0, 0);
    if (!w_vlc_limit(&nc_cpu) || nc_cpu.r[2] != 0x200 || MEM_R32(VLC_LIMIT) != 0xffffff)
        return failed("vlc limit (none)");

    /* A frame the MDEC already finished: the wait only clears the flag. */
    setup_record(480, 240, 0, 0, 24);
    MEM_W32(RECORD + 0x20, 1);
    fresh_cpu();
    if (!w_wait_frame(&nc_cpu) || MEM_R32(RECORD + 0x20) != 0 || nc_cpu.r[29] != STACK)
        return failed("wait frame");

    /* The register decoder stops on an unknown version. */
    setup_bitstream(BITS, 7, 1, 1, 16);
    args(BITS, OUT, 0, 0);
    if (!w_decode_vlc_v2(&nc_cpu) || nc_cpu.r[2] != UINT32_MAX || MEM_R16(OUT) != 0x0200 ||
        MEM_R16(OUT + 2) != 0x3800)
        return failed("decode vlc v2 (version)");

    /* Timer and counters at the players' gp offsets. */
    MEM_W32(gp() + 0x38, 41);
    MEM_W32(gp() + 0x30, 9);
    fresh_cpu();
    if (!w_count_vblank(&nc_cpu) || MEM_R32(gp() + 0x38) != 42 || MEM_R32(gp() + 0x30) != 10)
        return failed("count vblank");
    MEM_W32(gp() + 0x34, 30);
    args(1, 0, 0, 0);
    if (!w_frame_timer(&nc_cpu) || MEM_R32(gp() + 0x5c) != 12 || MEM_R32(gp() + 0x34) != 42 ||
        MEM_R32(gp() + 0x2c) != 42 * 20)
        return failed("frame timer");

    /* The heap hands out aligned payloads after 28-byte records. */
    args(HEAP + 1, 0x1000, 0, 0);
    if (!w_init_heap(&nc_cpu) || MEM_R32(gp() + 0x6c) != HEAP + 4 || MEM_R32(gp() + 0x28) != 0x1000)
        return failed("init heap");
    return true;
}

/* --- driver ---------------------------------------------------------------------------------- */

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
    if (!disc_open(argv[1]))
        return 1;
    static const char *const paths[] = {"cdrom:\\STREAM1.EXE;1", "cdrom:\\STREAM2.EXE;1",
                                        "cdrom:\\STREAM3.EXE;1"};
    for (unsigned s = 0; s < 3; s++) {
        ExecInfo exe;
        mod = (NcStream)s;
        memset(nc_ram + 0x18000, 0, RAM_SIZE - 0x18000);
        if (!exe_load(paths[s], &exe))
            return 1;
        nc_set_module((NcModule)(NC_MOD_STREAM1 + s));
        MEM_W32(TRACE, TRACE_BUF);
        if (!(startup_paths() && reading_paths() && slice_paths() && next_frame_paths() &&
              play_paths() && ring_paths() && vlc_paths() && heap_paths()))
            return 1;
    }
    return 0;
}
