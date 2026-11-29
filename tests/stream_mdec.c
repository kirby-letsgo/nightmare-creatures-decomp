/* The FMV players' MDEC library and DMA helpers (src/decomp/stream_mdec.c). Without arguments:
 * budget declines and leaf routines on a blank machine. With the disc: every routine in
 * STREAM1.EXE, STREAM2.EXE and STREAM3.EXE against the original instructions, comparing the
 * whole machine, with a real bitstream frame from MOVY/ACTI.STR as decoder input. */
#include "decomp/stream_mdec.h"
#include "stream_machine.h"

enum {
    DCT_RESET,
    DCT_GET_ENV,
    DCT_PUT_ENV,
    DCT_BUF_SIZE,
    DCT_IN,
    DCT_IN_SYNC,
    DCT_OUT_SYNC,
    DCT_IN_CALLBACK,
    DCT_OUT_CALLBACK,
    MDEC_RESET,
    MDEC_IN,
    MDEC_OUT,
    MDEC_IN_SYNC,
    MDEC_OUT_SYNC,
    MDEC_TIMEOUT,
    MEM2MEM,
    DMA_EXECUTE,
    ROUTINE_COUNT
};

static const char *const names[ROUTINE_COUNT] = {
    "DecDCTReset",  "DecDCTGetEnv",  "DecDCTPutEnv",     "DecDCTBufSize",     "DecDCTin",
    "DecDCTinSync", "DecDCToutSync", "DecDCTinCallback", "DecDCToutCallback", "MDEC_reset",
    "MDEC_in",      "MDEC_out",      "MDEC_in_sync",     "MDEC_out_sync",     "timeout",
    "mem2mem",      "dma_execute",
};

#define NATIVE(m, name) nc_##m##_##name,
static bool (*const natives[3][ROUTINE_COUNT])(CPUState *) = {
    {NC_STREAM_MDEC_ROUTINES(NATIVE, stream1)},
    {NC_STREAM_MDEC_ROUTINES(NATIVE, stream2)},
    {NC_STREAM_MDEC_ROUTINES(NATIVE, stream3)},
};

static const u32 stream1_entries[ROUTINE_COUNT] = {
    0x800210b8, 0x800210f0, 0x8002117c, 0x80021218, 0x80021224, 0x800212c0,
    0x800212fc, 0x80021338, 0x8002135c, 0x80021380, 0x8002147c, 0x80021510,
    0x800215a0, 0x80021638, 0x800216e8, 0x80026f1c, 0x80026f50,
};
static const u32 stream23_entries[ROUTINE_COUNT] = {
    0x80021090, 0x800210c8, 0x80021154, 0x800211f0, 0x800211fc, 0x80021298,
    0x800212d4, 0x80021310, 0x80021334, 0x80021358, 0x80021454, 0x800214e8,
    0x80021578, 0x80021610, 0x800216c0, 0x80026ef4, 0x80026f28,
};

/* Every routine runs at any positive budget. */
static int low_budget(unsigned id) {
    (void)id;
    return 0;
}

enum {
    BITS = STREAM_DATA + 0x10000, /* a bitstream frame */
    ENV = STREAM_DATA + 0x20000,  /* a DECDCTENV */
    OUT = STREAM_DATA + 0x30000,  /* decoder output */
    COPY = STREAM_DATA + 0x40000, /* mem2mem */
    NAME = STREAM_DATA + 0x50000,
    FLAGS = STREAM_DATA + 0x50100, /* a stand-in for the CD-ROM status register */
    FRAME_SECTORS = 12,
};

static unsigned module;
static const u32 *entries;

static bool check(unsigned id, u32 a0, u32 a1, u32 a2, u32 a3, const int *budgets, unsigned count) {
    fresh_cpu(a0, a1, a2, a3);
    current = names[id];
    if (getenv("NC_TEST_VERBOSE"))
        fprintf(stderr, "STREAM%u %s(%x, %x, %x, %x)\n", module, current, a0, a1, a2, a3);
    if (module == 1 && budgets == sweep) /* the others are the same code at other addresses */
        budgets = dense_budgets(&count);
    return check_budgets(entries[id], natives[module - 1][id], low_budget(id), budgets, count);
}

/* Marks a DMA channel busy in the emulated controller (CHCR bit 24), which only a started
 * transfer otherwise sets and immediately clears. */
static void set_dma_busy(unsigned channel, bool busy) {
    StateIO io = {0};
    dma_serialize(&io);
    u32 chcr;
    memcpy(&chcr, io.buf + 12 * channel + 8, 4);
    chcr = busy ? chcr | 0x01000000u : chcr & ~0x01000000u;
    memcpy(io.buf + 12 * channel + 8, &chcr, 4);
    io.loading = true;
    io.pos = 0;
    dma_serialize(&io);
    free(io.buf);
}

/* The video payload of ACTI.STR's first sectors: a bitstream frame whose first word is the
 * MDEC command (0x3800 << 16 | run-length code words / 2). */
static bool load_frame(void) {
    DiscFile file;
    if (!disc_find("MOVY/ACTI.STR", &file))
        return false;
    u8 raw[DISC_RAW_SECTOR];
    for (u32 s = 0; s < FRAME_SECTORS; s++) {
        if (!disc_read_raw(file.lba + s, raw))
            return false;
        const u8 *sector = raw + 24;
        if (sector[0] != 0x60 || sector[1] != 0x01 || sector[3] != 0x80)
            return false; /* not a video sector */
        for (u32 i = 0; i < 2016; i++)
            MEM_W8(BITS + s * 2016 + i, sector[0x20 + i]);
    }
    return (MEM_R32(BITS) >> 16) == 0x3800;
}

static bool mdec_paths(void) {
    const u32 frame_words = MEM_R16(BITS);
    bool ok = check(DCT_BUF_SIZE, BITS, 0, 0, 0, SWEEP);
    for (u32 count = 0; ok && count <= 64; count = count ? count * 8 : 1) {
        for (u32 i = 0; i < 64; i++)
            MEM_W32(COPY + 4 * i, 0x9e3779b9u * (i + 1));
        ok = check(MEM2MEM, COPY + 0x400, COPY, count, 0, SWEEP);
    }

    /* The environment round trip, then a modified one installed. */
    ok = ok && check(MDEC_RESET, 0, 0, 0, 0, SWEEP);
    ok = ok && check(DCT_GET_ENV, ENV, 0, 0, 0, SWEEP);
    for (u32 i = 0; ok && i < 0x40; i++)
        MEM_W32(ENV + 4 * i, MEM_R32(ENV + 4 * i) ^ (0x01020304u * i));
    ok = ok && check(DCT_PUT_ENV, ENV, 0, 0, 0, SWEEP);
    ok = ok && check(DCT_GET_ENV, ENV + 0x200, 0, 0, 0, FEW);

    const u32 modes[] = {0, 1, 2, 0x80000000u};
    for (unsigned i = 0; ok && i < 4; i++)
        ok = check(MDEC_RESET, modes[i], 0, 0, 0, SWEEP);
    for (unsigned i = 0; ok && i < 3; i++)
        ok = check(DCT_RESET, i * 3 / 2, 0, 0, 0, FEW); /* modes 0, 1, 3 */

    /* Decode the frame in each output mode and read some of the result back. */
    for (u32 mode = 0; ok && mode < 4; mode++) {
        ok = check(DCT_IN, BITS, mode, 0, 0, mode ? few : sweep,
                   mode ? 5 : sizeof sweep / sizeof sweep[0]);
        ok = ok && check(DCT_IN_SYNC, 0, 0, 0, 0, FEW);
        ok = ok && check(DCT_IN_SYNC, 1, 0, 0, 0, FEW);
        ok = ok && check(MDEC_OUT, OUT, 0x100 + 0x60 * mode, 0, 0, mode ? few : sweep,
                         mode ? 5 : sizeof sweep / sizeof sweep[0]);
        ok = ok && check(DCT_OUT_SYNC, 0, 0, 0, 0, FEW);
        ok = ok && check(DCT_OUT_SYNC, 1, 0, 0, 0, FEW);
        ok = ok && check(MDEC_OUT_SYNC, 0, 0, 0, 0, FEW);
    }
    ok = ok && check(MDEC_IN, BITS, frame_words, 0, 0, SWEEP);
    ok = ok && check(MDEC_IN_SYNC, 0, 0, 0, 0, SWEEP);
    ok = ok && check(MDEC_RESET, 1, 0, 0, 0, FEW);
    ok = ok && check(MDEC_IN, BITS, 0x1f, 0, 0, FEW); /* fewer words than one block */

    /* Callbacks: install one, then clear it. */
    for (unsigned out = 0; ok && out < 2; out++) {
        ok = check(out ? DCT_OUT_CALLBACK : DCT_IN_CALLBACK, entries[MEM2MEM], 0, 0, 0, SWEEP);
        ok = ok && check(out ? DCT_OUT_CALLBACK : DCT_IN_CALLBACK, 0, 0, 0, 0, FEW);
    }

    /* The status report and reset, called directly and from both waits. */
    const char *text = "MDEC_test";
    for (u32 i = 0; i <= strlen(text); i++)
        MEM_W8(NAME + i, (u8)text[i]);
    ok = ok && check(MDEC_TIMEOUT, NAME, 0, 0, 0, SWEEP);
    static const int one[] = {41, 100000};
    if (ok) {
        MEM_W32(0x1f801820, 0x30000010); /* a command still waiting for its parameters */
        ok = check(MDEC_IN_SYNC, 0, 0, 0, 0, one, 2);
    }
    if (ok) {
        MEM_W32(0x1f801820, 0x30000010);
        ok = check(DCT_IN_SYNC, 1, 0, 0, 0, FEW);
        ok = ok && check(DCT_IN, BITS, 0, 0, 0, one, 2);
    }
    if (ok) {
        set_dma_busy(1, true);
        ok = check(DCT_OUT_SYNC, 1, 0, 0, 0, FEW);
        ok = ok && check(MDEC_OUT, OUT, 0x40, 0, 0, one, 2);
    }
    return ok;
}

/* dma_execute(channel, madr, blocks, block_size, chcr, interrupt) on the CD-ROM channel. The
 * CD-ROM status pointer is redirected to RAM (data ready) or to root counter 0, whose bit 6
 * toggles as time passes, so the data-ready wait both falls through and loops. */
static bool dma_paths(u32 cd_status_pointer) {
    const u32 saved = MEM_R32(cd_status_pointer);
    MEM_W8(FLAGS, 0x40);
    bool ok = true;
    for (unsigned i = 0; ok && i < 8; i++) {
        const bool counter = i & 1, interrupt = i & 2, busy = i & 4;
        MEM_W32(cd_status_pointer, counter ? 0x1f801100 : FLAGS);
        set_dma_busy(3, busy);
        fresh_cpu(3, OUT, 1 + i, 0x200);
        MEM_W32(STREAM_STACK + 0x10, 0x11000000);
        MEM_W32(STREAM_STACK + 0x14, interrupt ? 0x12345601 : 0x12345600);
        current = names[DMA_EXECUTE];
        unsigned count = busy ? 2 : sizeof sweep / sizeof sweep[0];
        const int *budgets = busy ? few : module == 1 ? dense_budgets(&count) : sweep;
        ok = check_budgets(entries[DMA_EXECUTE], natives[module - 1][DMA_EXECUTE], 0, budgets,
                           count);
    }
    set_dma_busy(3, false);
    MEM_W32(cd_status_pointer, saved);
    return ok;
}

static bool module_paths(unsigned n) {
    module = n;
    entries = n == 1 ? stream1_entries : stream23_entries;
    if (!load_stream(n) || !load_frame())
        return failed("cannot load the module or the frame");
    return mdec_paths() && dma_paths(n == 1 ? 0x8003aa9c : 0x8003aa74);
}

/* Leaf routines on a blank machine: results and exact cycle counts. */
static bool rules(void) {
    blank_module();
    current = "rules";
    for (unsigned m = 0; m < 3; m++)
        for (unsigned id = 0; id < ROUTINE_COUNT; id++)
            if (!declines(natives[m][id], low_budget(id))) {
                fprintf(stderr, "STREAM%u %s ran on a low budget\n", m + 1, names[id]);
                return false;
            }
    /* DecDCTBufSize: a load and jr ra; nop. */
    MEM_W32(STREAM_DATA, 0x3800abcd);
    fresh_cpu(STREAM_DATA, 0, 0, 0);
    if (!nc_stream1_dct_buf_size(&nc_cpu) || nc_cpu.r[2] != 0xabcd || nc_cpu.budget != 4096 - 5)
        return failed("DecDCTBufSize");
    /* mem2mem: 6 cycles, plus 9 per word. */
    for (u32 count = 0; count < 4; count++) {
        for (u32 i = 0; i < 4; i++) {
            MEM_W32(STREAM_DATA + 4 * i, 0x100 + i);
            MEM_W32(STREAM_DATA + 0x10 + 4 * i, 0);
        }
        fresh_cpu(STREAM_DATA + 0x10, STREAM_DATA, count, 0);
        if (!nc_stream2_mem2mem(&nc_cpu) || nc_cpu.budget != 4096 - 6 - 9 * (int)count ||
            nc_cpu.r[3] != count || nc_cpu.r[29] != STREAM_STACK)
            return failed("mem2mem");
        for (u32 i = 0; i < 4; i++)
            if (MEM_R32(STREAM_DATA + 0x10 + 4 * i) != (i < count ? 0x100 + i : 0))
                return failed("mem2mem copy");
    }
    /* DecDCTGetEnv copies 16 + 16 + 32 words at 8 cycles each, plus 17 cycles. */
    for (u32 i = 0; i < 0x40; i++)
        MEM_W32(0x80028494 + 4 * i, 0x5a000000 + i);
    fresh_cpu(STREAM_DATA, 0, 0, 0);
    if (!nc_stream1_dct_get_env(&nc_cpu) || nc_cpu.r[2] != STREAM_DATA ||
        nc_cpu.budget != 4096 - 64 * 8 - 17)
        return failed("DecDCTGetEnv");
    for (u32 i = 0; i < 0x20; i++)
        if (MEM_R32(STREAM_DATA + 4 * i) != 0x5a000000 + i ||
            MEM_R32(STREAM_DATA + 0x80 + 4 * i) != MEM_R32(0x80028518 + 4 * i))
            return failed("DecDCTGetEnv tables");
    return true;
}

int main(int argc, char **argv) {
    if (argc > 2)
        return 1;
    if (argc == 1)
        return rules() ? 0 : 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    if (!disc_open(argv[1]))
        return 1;
    bool ok = rules();
    for (unsigned n = 1; ok && n <= 3; n++)
        ok = module_paths(n);
    disc_close();
    return ok ? 0 : 1;
}
