/* STREAM1-3.EXE, the FMV players. main plays one movie (two in STREAM1) from the disc through
 * the streaming library and the MDEC, then shows a picture and asks the launcher for the next
 * module. Each movie frame is read from the ring, its bitstream decoded on the CPU, decoded by
 * the MDEC in 24-pixel-wide slices and uploaded to the frame buffer that is not on screen.
 *
 * The three executables were built from the same source. STREAM2 and STREAM3 differ from
 * STREAM1 only in main, which there plays a single movie; everything after it, and the strings
 * after STREAM1's longer list of file names, lies lower by a constant amount. The addresses
 * below are STREAM1's and `at` moves them to the running module.
 *
 * Routines are written out instruction by instruction, so every scheduler boundary falls where
 * the interpreter's does. */
#include "decomp/stream_player.h"
#include "decomp/frame_timer.h"
#include "decomp/guest_ops.h"
#include "decomp/heap.h"
#include "decomp/sdk_start.h"
#include "decomp/shared_record.h"

enum { ZERO, AT, V0, V1, A0, A1, A2, A3, T0, T1, T2, T3 };
enum { S0 = 16, S1, S2, S3, S4, GP = 28, SP = 29, RA = 31 };

enum {
    /* Player routines (STREAM1). */
    FMV_SKIP_INPUT = 0x80018e14,   /* Cross or Start pressed */
    FMV_INIT_DISPLAY = 0x80018e84, /* the twin of CREDITS.EXE's display setup */
    FMV_MAIN = 0x80018ef4,
    FMV_CLEAR_VRAM = 0x80018fc8,
    FMV_LOAD_FILE = 0x8001913c,
    FMV_UPLOAD_TIM = 0x800191f8,
    FMV_SHOW_TIM = 0x80019238,
    FMV_START_READING = 0x800192cc,
    FMV_OPEN_STREAM = 0x80019310,
    FMV_INIT_FRAMES = 0x8001938c,
    FMV_STREAM_END = 0x80019458,
    FMV_SLICE_DONE = 0x80019468,
    FMV_NEXT_FRAME = 0x800196d4,
    FMV_DECODE_FRAME = 0x800198dc,
    FMV_WAIT_FRAME = 0x80019970,
    FMV_PLAY_MOVIE = 0x80019a68,
    FMV_INIT_HEAP = 0x80019f20,
    FMV_ALLOCATE = 0x8001a14c,
    FMV_FREE = 0x8001a2ac,
    FMV_FIND_ALLOCATION = 0x8001a37c,
    FMV_DECODE_VLC = 0x80021838,
    FMV_DECODE_VLC_V2 = 0x800218b8,
    FMV_DECODE_VLC_V3 = 0x80021bec,
    FMV_VLC_DC = 0x80021fc8,
    FMV_EMPTY_HOOK = 0x80027174,

    /* Library routines. */
    FMV_MEMCPY = 0x8001a54c,
    FMV_MEMSET = 0x8001a580,
    FMV_STRCPY = 0x8001a654,
    FMV_PRINTF = 0x8001a6c8,
    FMV_VSYNC = 0x8001b0bc,
    FMV_RESET_CALLBACK = 0x8001b300,
    FMV_STOP_CALLBACK = 0x8001b3f4,
    FMV_SET_DEF_DRAW_ENV = 0x8001c07c,
    FMV_SET_DEF_DISP_ENV = 0x8001c14c,
    FMV_RESET_GRAPH = 0x8001caa8,
    FMV_SET_DISP_MASK = 0x8001ceac,
    FMV_DRAW_SYNC = 0x8001cf48,
    FMV_CLEAR_IMAGE = 0x8001d0dc,
    FMV_LOAD_IMAGE = 0x8001d20c,
    FMV_PUT_DRAW_ENV = 0x8001d5bc,
    FMV_PUT_DISP_ENV = 0x8001d794,
    FMV_OPEN_TIM = 0x8001f91c,
    FMV_READ_TIM = 0x8001f92c,
    FMV_GS_SET_PROJECTION = 0x80018ed4,
    FMV_DEC_DCT_RESET = 0x800210b8,
    FMV_DEC_DCT_IN = 0x80021224,
    FMV_DEC_DCT_OUT = 0x800212a0,
    FMV_DEC_DCT_OUT_CALLBACK = 0x8002135c,
    FMV_SPU_SET_COMMON_ATTR = 0x800221dc,
    FMV_ST_SET_RING = 0x8002312c,
    FMV_CD_INIT = 0x8002315c,
    FMV_CD_READY_CALLBACK = 0x80023408,
    FMV_CD_CONTROL = 0x80023420,
    FMV_CD_CONTROL_B = 0x80023684,
    FMV_CD_DATA_CALLBACK = 0x80023810,
    FMV_CD_SEARCH_FILE = 0x800250a8,
    FMV_CD_READ2 = 0x80026140,
    FMV_ST_SET_STREAM = 0x80026344,
    FMV_VLC_LIMIT_SET = 0x80021888, /* vlc_limit */
    FMV_ST_FREE_RING = 0x800263cc,
    FMV_ST_GET_NEXT = 0x800264c8,
    FMV_ST_CD_INTERRUPT = 0x800265ac,

    /* Data. */
    FMV_OUT_OF_MEMORY = 0x800180e0, /* the allocator's message */
    FMV_BAD_VERSION = 0x800188b8,   /* the decoder's message for an unknown bitstream version */
    FMV_VLC_LIMIT = 0x800285dc,     /* halfwords the decoder writes per call */
    FMV_VLC_SAVED = 0x800285e0,     /* where a call stopped: output, scale, input, bits, count */
    FMV_DC_TABLE = 0x800285f4,      /* DC size codes: luminance */
    FMV_DC_CHROMA_TABLE = 0x80028df4,
    FMV_AC_TABLE = 0x800295f4,      /* run/level codes, by the next 13 bits */
    FMV_AC_LONG_TABLE = 0x800395f4, /* the same for codes that start with eight zeros */
    FMV_MAIN_HEAP = 0x8003ab0c,     /* start and size of the free memory main gives the heap */
    FMV_MAIN_HEAP_SIZE = 0x8003ab10,
    FMV_SECTOR = 0x8003ab74,   /* StGetNext's sector header */
    FMV_LOCATION = 0x8003ab78, /* CdlLOC of the movie */
    FMV_RING_SLOT = 0x8003ea48,
    FMV_RING_BASE = 0x8003ea64,
    FMV_RING_NEXT = 0x8003ea44,
    FMV_RING_HEADER = 0x8003d15c,
    FMV_RING_SECTOR = 0x8003d160,
    FMV_RING_USER_CALLBACK = 0x8003d1c0,
    FMV_RING_PENDING = 0x8003d20c,
    FMV_SECTOR_PENDING = 0x8003d1c8, /* StCdInterrupt still owed */
    FMV_FILE = 0x8003d1e8,           /* CdlFILE of the movie */
    FMV_NAME = 0x8003d21c,           /* copy of the movie's file name */
    FMV_VLC_BLOCK = 0x8003d200,      /* block within the macroblock: Cr, Cb, then four Y */
    FMV_VLC_BITS = 0x8003d204,       /* the next 32 bits of the bitstream */
    FMV_VLC_COUNT = 0x8003d210,      /* bits consumed from the halfword after them */
    FMV_VLC_INPUT = 0x8003d1bc,
    FMV_DC_CR = 0x8003d168,
    FMV_DC_CB = 0x8003ea68,
    FMV_DC_Y = 0x8003d218,

    /* gp offsets. */
    FRAME_W = 0x10,
    FRAME_H = 0x14,
    DROP_CHECKED = 0x18,
    STOP = 0x1c, /* stop playing: an error, a skip or the end of the movie */
    SETTINGS = 0x40,
    MOVIE_SIZE = 0x58,
    HEADER = 0x60,    /* the current sector group's header (FMV_SECTOR) */
    WANT_HALF = 0x68, /* the next slice may begin halfway through a 24-pixel column */
    RING = 0x70,
    STREAM_DONE = 0x74,
    FRAMES = 0x78, /* the frame buffers, followed by the frame record */
    FRAME_COUNT = 0x7c,
    LAST_FRAME = 0x80,
};

/* The frame record, 0xA5A00 bytes into the frame buffers: the buffer being decoded, the two
 * display areas (x, y, w, h), the one on screen, the slice being uploaded and its done flag. */
enum {
    RECORD = 0xa5a00,
    REC_DECODING = 0x00,
    REC_AREA = 0x04,
    REC_SHOWN = 0x14,
    REC_SLICE = 0x18,
    REC_SLICE_DONE = 0x20,
};

typedef struct {
    u32 low_shift, shift; /* how far the module's addresses lie below STREAM1's */
    u32 movies[2];        /* main's movies (0: none) */
    u32 picture;          /* the TIM main shows after them */
    u32 next_module;      /* the module main asks the launcher for */
} StreamLayout;

static const StreamLayout layouts[] = {
    [NC_STREAM1] = {0, 0, {0x80018000, 0x80018014}, 0x80018028, 2},
    [NC_STREAM2] = {0x14, 0x28, {0x80018000, 0}, 0x80018014, 5},
    [NC_STREAM3] = {0x14, 0x28, {0x80018000, 0}, 0x80018014, 2},
};

/* A STREAM1 address in this module. Up to main, only STREAM1's movie names are longer. */
static u32 at(const StreamLayout *l, u32 addr) {
    if (addr < 0x80018034u)
        return addr;
    return addr - (addr <= FMV_MAIN ? l->low_shift : l->shift);
}

/* --- single instructions --------------------------------------------------------------------- */

static void call(CPUState *c, const StreamLayout *l, u32 target, u32 resume) {
    guest_call(c, at(l, target), at(l, resume));
}

static void multiply(CPUState *c, unsigned a, unsigned b) {
    nc_mult(c, R(a), R(b));
    NC_POLL(c, NC_INSN_CYCLES);
}

static void sra(CPUState *c, unsigned reg, unsigned src, unsigned shift) {
    set_reg(c, reg, (u32)((s32)R(src) >> shift));
}

static void load_byte_hi(CPUState *c, unsigned reg, u32 address) {
    set_reg(c, reg, guest_hi(address));
    load_byte(c, reg, address);
}

static void load_half_hi(CPUState *c, unsigned reg, u32 address) {
    set_reg(c, reg, guest_hi(address));
    load_half(c, reg, address);
}

/* lui at, 0xA; addu at, base, at: the frame record lies beyond the 16-bit offset range. */
static u32 record(CPUState *c, unsigned base, u32 offset) {
    const u32 addr = R(base) + RECORD + offset;
    set_reg(c, AT, 0xa0000);
    set_reg(c, AT, R(base) + 0xa0000);
    return addr;
}
static void record_lw(CPUState *c, unsigned reg, unsigned base, u32 offset) {
    load_word(c, reg, record(c, base, offset));
}
static void record_lh(CPUState *c, unsigned reg, unsigned base, u32 offset) {
    load_signed_half(c, reg, record(c, base, offset));
}
static void record_lhu(CPUState *c, unsigned reg, unsigned base, u32 offset) {
    load_half(c, reg, record(c, base, offset));
}
static void record_sw(CPUState *c, unsigned reg, unsigned base, u32 offset) {
    const u32 addr = record(c, base, offset);
    store_word(c, addr, R(reg));
}
static void record_sh(CPUState *c, unsigned reg, unsigned base, u32 offset) {
    const u32 addr = record(c, base, offset);
    store_half(c, addr, R(reg));
}

/* The frame record's area for a buffer: the address register gets frames + index * 8. */
static void area_of(CPUState *c, unsigned reg, unsigned index, unsigned frames) {
    set_reg(c, reg, R(index) << 3);
    set_reg(c, reg, R(frames) + R(reg));
}

/* --- startup and main ------------------------------------------------------------------------ */

bool nc_stream_start(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    const StartLayout layout = {
        .bss_start = at(l, 0x8003ab58),
        .memory_size = at(l, 0x8003aaf0),
        .stack_size = at(l, 0x8003aaec),
        .heap_start = at(l, 0x8003ea70),
        .heap_size = at(l, 0x8003aaf8),
        .heap_base = at(l, 0x8003aaf4),
        .gp = at(l, 0x8003ab14),
        .main = at(l, FMV_MAIN),
    };
    return sdk_start(c, &layout);
}

/* Set up the system and the heap, play the movies, show the picture and shut down. */
bool nc_stream_main(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    const u32 entry = at(l, FMV_MAIN);
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    guest_call(c, at(l, FMV_EMPTY_HOOK), entry + 0x10);
    guest_call(c, at(l, FMV_RESET_CALLBACK), entry + 0x18);
    guest_call(c, at(l, FMV_INIT_DISPLAY), entry + 0x20);
    R(A0) = 3;
    guest_call(c, at(l, FMV_RESET_GRAPH), entry + 0x28);

    /* The heap takes the memory between the end of the module and the stack. */
    set_reg(c, A1, 0x801f0000);
    load_word_hi(c, A0, at(l, FMV_MAIN_HEAP));
    load_word_hi(c, V0, at(l, FMV_MAIN_HEAP_SIZE));
    set_reg(c, A1, 0x801fef00);
    set_reg(c, A0, R(A0) + R(V0));
    R(A1) -= R(A0);
    guest_call(c, at(l, FMV_INIT_HEAP), entry + 0x4c);
    guest_call(c, at(l, FMV_CD_INIT), entry + 0x54);

    u32 pc = entry + 0x54;
    for (unsigned i = 0; i < 2 && l->movies[i]; i++) {
        set_address(c, A0, l->movies[i]);
        set_reg(c, A1, 0);
        R(A2) = 0;
        guest_call(c, at(l, FMV_PLAY_MOVIE), pc += 0x14);
    }
    guest_call(c, at(l, FMV_CLEAR_VRAM), pc += 8);
    set_address(c, A0, l->picture);
    set_reg(c, A1, 0);
    set_reg(c, A2, 320);
    R(A3) = 256;
    guest_call(c, at(l, FMV_SHOW_TIM), pc += 0x18);
    R(A0) = 3;
    guest_call(c, at(l, FMV_RESET_GRAPH), pc += 8);
    guest_call(c, at(l, FMV_GS_SET_PROJECTION), pc += 8);
    guest_call(c, at(l, FMV_RESET_CALLBACK), pc += 8);
    guest_call(c, at(l, FMV_STOP_CALLBACK), pc += 8);

    load_word(c, V1, R(GP) + SETTINGS);
    set_reg(c, V0, l->next_module);
    load_word(c, RA, R(SP) + 0x10);
    store_word(c, R(V1) + 0x24, R(V0)); /* the launcher's next module */
    R(SP) += 0x18;
    guest_return(c);
    return true;
}

/* A nop that runs into the skip-input test. */
bool nc_stream_skip_input_pad(CPUState *c, NcStream s) {
    if (c->budget <= 1)
        return false;
    c->budget -= NC_INSN_CYCLES;
    nc_call(c, at(&layouts[s], FMV_SKIP_INPUT));
    return true;
}

/* Clear the four 512 x 256 quarters of VRAM to black. */
bool nc_stream_clear_vram(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    set_reg(c, A0, R(SP) + 0x10);
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    set_reg(c, A3, 0);
    set_reg(c, V1, 512);
    set_reg(c, V0, 256);
    store_word(c, R(SP) + 0x30, R(RA));
    static const struct {
        u8 offset, reg;
    } rects[] = {{0x10, ZERO}, {0x12, ZERO}, {0x14, V1}, {0x16, V0},   {0x18, V1},
                 {0x1a, ZERO}, {0x1c, V1},   {0x1e, V0}, {0x20, ZERO}, {0x22, V0},
                 {0x24, V1},   {0x26, V0},   {0x28, V1}, {0x2a, V0},   {0x2c, V1}};
    for (unsigned i = 0; i < sizeof rects / sizeof rects[0]; i++)
        store_half(c, R(SP) + rects[i].offset, R(rects[i].reg));
    MEM_W16(R(SP) + 0x2e, (u16)R(V0));
    call(c, l, FMV_CLEAR_IMAGE, 0x8001902c);
    for (unsigned i = 1; i < 4; i++) {
        set_reg(c, A0, R(SP) + 0x10 + 8 * i);
        set_reg(c, A1, 0);
        set_reg(c, A2, 0);
        R(A3) = 0;
        call(c, l, FMV_CLEAR_IMAGE, 0x8001902c + 0x14 * i);
    }
    R(A0) = 0;
    call(c, l, FMV_DRAW_SYNC, 0x80019070);
    guest_leave_ra(c, 0x38, 0x30);
    return true;
}

/* Upload the pixels of the TIM at a0. */
bool nc_stream_upload_tim(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x30);
    store_word(c, R(SP) + 0x28, R(RA));
    call(c, l, FMV_OPEN_TIM, 0x80019208);
    R(A0) = R(SP) + 0x10;
    call(c, l, FMV_READ_TIM, 0x80019210);
    load_word(c, A0, R(SP) + 0x1c); /* pixel rectangle */
    load_word(c, A1, R(SP) + 0x20); /* pixel data */
    call(c, l, FMV_LOAD_IMAGE, 0x80019220);
    R(A0) = 0;
    call(c, l, FMV_DRAW_SYNC, 0x80019228);
    guest_leave_ra(c, 0x30, 0x28);
    return true;
}

/* show_tim(name, ...): load a TIM file, show it 320 x 240 at the player's screen offset and
 * release it. */
bool nc_stream_show_tim(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x38);
    store_word(c, R(SP) + 0x34, R(RA));
    MEM_W32(R(SP) + 0x30, R(S0));
    call(c, l, FMV_LOAD_FILE, 0x80019248);
    set_reg(c, A0, R(SP) + 0x18);
    set_reg(c, V1, 240);
    set_reg(c, S0, R(V0));
    set_reg(c, A1, 0);
    set_reg(c, A2, 0);
    set_reg(c, A3, 320);
    MEM_W32(R(SP) + 0x10, R(V1));
    call(c, l, FMV_SET_DEF_DISP_ENV, 0x80019268);
    load_word(c, V1, R(GP) + SETTINGS);
    set_reg(c, V0, 320);
    store_half(c, R(SP) + 0x24, R(V0));
    set_reg(c, V0, 240);
    store_half(c, R(SP) + 0x26, R(V0));
    load_byte(c, V0, R(V1) + 0x18);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 10);
    store_half(c, R(SP) + 0x20, R(V0));
    load_byte(c, V0, R(V1) + 0x19);
    guest_nop(c);
    set_reg(c, V0, R(V0) - 5);
    const bool missing = R(S0) == 0;
    MEM_W16(R(SP) + 0x22, (u16)R(V0));
    if (!guest_branch(c, missing)) {
        R(A0) = R(S0);
        call(c, l, FMV_UPLOAD_TIM, 0x800192a8);
        R(A0) = R(SP) + 0x18;
        call(c, l, FMV_PUT_DISP_ENV, 0x800192b0);
        R(A0) = R(S0);
        call(c, l, FMV_FREE, 0x800192b8);
    }
    guest_leave(c, 0x38, 0x34, S0, S0, 0x30);
    return true;
}

/* --- movie playback -------------------------------------------------------------------------- */

/* Seek to the movie and start streaming, retrying both commands until they are accepted. */
bool nc_stream_start_reading(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_reg(c, A0, 0x15); /* CdlSeekL */
    bool again;
    do {
        set_address(c, A1, at(l, FMV_LOCATION));
        R(A2) = 0;
        call(c, l, FMV_CD_CONTROL, 0x800192e8);
        again = R(V0) == 0;
        R(A0) = 0x15;
    } while (guest_branch(c, again));
    do {
        R(A0) = 0x1c0; /* CdlModeSpeed | CdlModeRT | CdlModeSize1 */
        call(c, l, FMV_CD_READ2, 0x800192f8);
        again = R(V0) == 0;
    } while (guest_branch(c, again));
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* open_stream(end, slice_done, stream_end): reset the MDEC, set up the ring and start reading. */
bool nc_stream_open_stream(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x18, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x1c, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0x20, R(S2));
    set_reg(c, S2, R(A2));
    store_word(c, R(SP) + 0x24, R(RA));
    R(A0) = 0;
    call(c, l, FMV_DEC_DCT_RESET, 0x80019338);
    store_word(c, R(GP) + STREAM_DONE, 0);
    R(A0) = R(S1);
    call(c, l, FMV_DEC_DCT_OUT_CALLBACK, 0x80019344);
    load_word(c, A0, R(GP) + RING);
    R(A1) = 0x40; /* sectors */
    call(c, l, FMV_ST_SET_RING, 0x80019350);
    set_reg(c, A0, 1);
    set_reg(c, A1, 1);
    set_reg(c, A2, R(S0));
    set_reg(c, A3, 0);
    MEM_W32(R(SP) + 0x10, R(S2));
    call(c, l, FMV_ST_SET_STREAM, 0x80019368);
    call(c, l, FMV_START_READING, 0x80019370);
    guest_leave(c, 0x28, 0x24, S0, S2, 0x18);
    return true;
}

/* init_frames(x0, y0, x1, y1): the two display areas (960 x 240 halfwords: 640 x 240 pixels
 * of 24 bits), the first slice and the buffer flags. */
bool nc_stream_init_frames(CPUState *c, NcStream s) {
    (void)s;
    if (c->budget <= 1)
        return false;
    set_reg(c, V1, 0x3c0);
    load_word(c, V0, R(GP) + FRAMES);
    set_reg(c, T0, 240);
    record_sh(c, V1, V0, REC_AREA + 0x04); /* widths */
    record_sh(c, V1, V0, REC_AREA + 0x0c);
    set_reg(c, V1, 24);
    static const struct {
        u8 offset, reg;
    } halves[] = {
        {REC_AREA + 0x00, A0},  {REC_AREA + 0x02, A1},  {REC_AREA + 0x06, T0},
        {REC_AREA + 0x08, A2},  {REC_AREA + 0x0a, A3},  {REC_AREA + 0x0e, T0},
        {REC_SLICE + 0x00, A0}, {REC_SLICE + 0x02, A1}, {REC_SLICE + 0x04, V1},
        {REC_SLICE + 0x06, T0},
    };
    for (unsigned i = 0; i < sizeof halves / sizeof halves[0]; i++)
        record_sh(c, halves[i].reg, V0, halves[i].offset);
    record_sw(c, ZERO, V0, REC_DECODING);
    record_sw(c, ZERO, V0, REC_SHOWN);
    record_sw(c, ZERO, V0, REC_SLICE_DONE);
    guest_return(c);
    return true;
}

/* The ring's end-of-stream callback. */
bool nc_stream_stream_end(CPUState *c, NcStream s) {
    (void)s;
    if (c->budget <= 1)
        return false;
    set_reg(c, V0, 1);
    store_word(c, R(GP) + STOP, R(V0));
    guest_return(c);
    return true;
}

/* The MDEC output callback: upload the slice just decoded and start the next one, or mark the
 * frame done and switch buffers. Slices are 24 halfwords (16 pixels of 24 bits) wide. When the
 * area's width leaves a remainder, the slice after the first moves on by only that much. */
bool nc_stream_slice_done(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    load_word_hi(c, V0, at(l, FMV_SECTOR_PENDING));
    set_reg(c, SP, R(SP) - 0x20);
    bool taken = R(V0) == 0;
    MEM_W32(R(SP) + 0x18, R(RA));
    if (!guest_branch(c, taken)) {
        call(c, l, FMV_ST_CD_INTERRUPT, 0x80019484);
        store_word_at(c, at(l, FMV_SECTOR_PENDING), 0);
    }
    set_reg(c, A0, 0xa0000);
    set_reg(c, A0, RECORD + REC_SLICE);
    load_word(c, V0, R(GP) + FRAMES);
    set_reg(c, A1, 0xa0000);
    set_reg(c, A0, R(V0) + R(A0));
    R(A1) = R(V0) + R(A1); /* the slice's pixels */
    call(c, l, FMV_LOAD_IMAGE, 0x800194a8);

    /* Slices so far, modulo the 24-pixel column pattern. */
    load_word(c, A1, R(GP) + FRAMES);
    record_lw(c, V0, A1, REC_SHOWN);
    set_reg(c, V1, 0x2aaa0000);
    area_of(c, V0, V0, A1);
    record_lhu(c, V0, V0, REC_AREA + 0x04);
    set_reg(c, V1, 0x2aaaaaab);
    set_reg(c, V0, R(V0) << 16);
    sra(c, A0, V0, 16);
    multiply(c, A0, V1);
    sra(c, V0, V0, 31);
    set_reg(c, T0, c->hi);
    sra(c, V1, T0, 2);
    set_reg(c, V1, R(V1) - R(V0));
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, A0, R(A0) - R(V0));
    set_reg(c, A0, R(A0) << 16);
    load_word(c, V0, R(GP) + WANT_HALF);
    guest_nop(c);
    taken = R(V0) == 0;
    R(A0) = (u32)((s32)R(A0) >> 16);
    bool full = guest_branch(c, taken);
    if (!full) {
        taken = R(A0) == 0;
        R(V0) = R(A0) << 1;
        full = guest_branch(c, taken);
    }
    if (!full) {
        /* Move on by the remainder (in pixels times 3/2) instead. */
        set_reg(c, V0, R(V0) + R(A0));
        set_reg(c, V1, R(V0) >> 31);
        set_reg(c, V0, R(V0) + R(V1));
        record_lhu(c, V1, A1, REC_SLICE);
        sra(c, V0, V0, 1);
        store_word(c, R(GP) + WANT_HALF, 0);
        set_reg(c, V1, R(V1) + R(V0));
        record_sh(c, V1, A1, REC_SLICE);
        guest_branch(c, true);
    } else {
        load_word(c, V1, R(GP) + FRAMES);
        record_lhu(c, V0, V1, REC_SLICE);
        guest_nop(c);
        set_reg(c, V0, R(V0) + 24);
        record_sh(c, V0, V1, REC_SLICE);
    }

    load_word(c, A1, R(GP) + FRAMES);
    record_lw(c, V0, A1, REC_SHOWN);
    guest_nop(c);
    area_of(c, V0, V0, A1);
    record_lh(c, V1, V0, REC_AREA + 0x00);
    record_lh(c, A0, V0, REC_AREA + 0x04);
    record_lh(c, V0, A1, REC_SLICE);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, V0, (s32)R(V0) < (s32)R(V1));
    taken = R(V0) == 0;
    R(V0) = 0x2aaa0000;
    if (!guest_branch(c, taken)) {
        /* Decode the next slice: (w - 1) / 6 + 1 words per 16 lines, three halfwords. */
        record_lh(c, V1, A1, REC_SLICE + 0x04);
        set_reg(c, V0, 0x2aaaaaab);
        set_reg(c, V1, R(V1) - 1);
        multiply(c, V1, V0);
        record_lh(c, A3, A1, REC_SLICE + 0x06);
        guest_nop(c);
        set_reg(c, A2, R(A3) - 1);
        set_reg(c, V0, 0xa0000);
        set_reg(c, A0, R(A1) + R(V0));
        sra(c, V1, V1, 31);
        set_reg(c, T0, c->hi);
        sra(c, V0, T0, 2);
        set_reg(c, V0, R(V0) - R(V1));
        taken = (s32)R(A2) >= 0;
        R(A1) = R(V0) + 1;
        if (!guest_branch(c, taken))
            set_reg(c, A2, R(A3) + 14);
        sra(c, V1, A2, 4);
        set_reg(c, V1, R(V1) + 1);
        set_reg(c, V0, R(V1) << 1);
        set_reg(c, V0, R(V0) + R(V1));
        set_reg(c, V0, R(V0) << 7);
        multiply(c, A1, V0);
        set_reg(c, T0, c->lo);
        R(A1) = (u32)((s32)R(T0) >> 1);
        call(c, l, FMV_DEC_DCT_OUT, 0x8001963c);
        guest_branch(c, true);
    } else {
        /* The frame is complete: show the other buffer and restart at its left edge. */
        record_lw(c, V0, A1, REC_SHOWN);
        set_reg(c, A0, 1);
        record_sw(c, A0, A1, REC_SLICE_DONE);
        set_reg(c, V0, R(V0) < 1);
        record_sw(c, V0, A1, REC_SHOWN);
        area_of(c, V0, V0, A1);
        record_lhu(c, V1, V0, REC_AREA + 0x00);
        record_lw(c, V0, A1, REC_SHOWN);
        guest_nop(c);
        area_of(c, V0, V0, A1);
        record_sh(c, V1, A1, REC_SLICE + 0x00);
        record_lhu(c, V0, V0, REC_AREA + 0x02);
        store_word(c, R(GP) + WANT_HALF, R(A0));
        record_sh(c, V0, A1, REC_SLICE + 0x02);
    }
    guest_leave_ra(c, 0x20, 0x18);
    return true;
}

/* Wait for the next sector group of the movie and check it: 0 when there is none, or when it
 * belongs to another stream. Notes the frame count, flags dropped frames as a reason to stop,
 * and clears the screen when the frame size changes. */
bool nc_stream_next_frame(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x28);
    store_word(c, R(SP) + 0x20, R(S0));
    set_reg(c, S0, 0x800000);
    store_word(c, R(SP) + 0x24, R(RA));
    bool taken;
    do {
        set_address(c, A1, at(l, FMV_SECTOR));
        R(A0) = R(SP) + 0x18;
        call(c, l, FMV_ST_GET_NEXT, 0x800196f4);
        taken = R(V0) == 0;
        R(S0) -= 1;
        if (guest_branch(c, taken))
            break;
        taken = R(S0) != 0;
        R(V0) = 0;
        if (!guest_branch(c, taken)) {
            guest_branch(c, true);
            guest_leave(c, 0x28, 0x24, S0, S0, 0x20);
            return true;
        }
    } while (true);

    load_word(c, A0, R(SP) + 0x18);
    load_word(c, A1, R(GP) + HEADER);
    load_word(c, V1, R(A0));
    load_word(c, V0, R(A1) + 0x14);
    guest_nop(c);
    taken = R(V1) != R(V0);
    bool other = guest_branch(c, taken);
    if (!other) {
        load_word(c, V1, R(A0) + 4);
        load_word(c, V0, R(A1) + 0x18);
        guest_nop(c);
        taken = R(V1) == R(V0);
        other = !guest_branch(c, taken);
    }
    if (other) {
        call(c, l, FMV_ST_FREE_RING, 0x80019744);
        R(V0) = 0;
        guest_branch(c, true);
        guest_leave(c, 0x28, 0x24, S0, S0, 0x20);
        return true;
    }

    load_word(c, V0, R(GP) + DROP_CHECKED);
    guest_nop(c);
    taken = R(V0) != 0;
    if (!guest_branch(c, taken)) {
        /* Frames in the movie: its size in sectors over the sectors per frame. */
        load_word(c, V0, R(GP) + MOVIE_SIZE);
        guest_nop(c);
        taken = (s32)R(V0) >= 0;
        if (!guest_branch(c, taken))
            set_reg(c, V0, R(V0) + 0x7ff);
        load_half(c, V1, R(A1) + 6);
        sra(c, V0, V0, 11);
        nc_div(c, R(V0), R(V1));
        NC_POLL(c, NC_INSN_CYCLES);
        taken = R(V1) != 0;
        if (!guest_branch(c, taken)) {
            nc_break(c, at(l, 0x80019784), 0x1c00); /* break 7: the code field as decoded */
            NC_POLL(c, NC_INSN_CYCLES);
        }
        set_reg(c, AT, UINT32_MAX);
        taken = R(V1) != R(AT);
        R(AT) = 0x80000000;
        if (!guest_branch(c, taken)) {
            taken = R(V0) != R(AT);
            if (!guest_branch(c, taken)) {
                nc_break(c, at(l, 0x8001979c), 0x1800); /* break 6 */
                NC_POLL(c, NC_INSN_CYCLES);
            }
        }
        set_reg(c, V1, c->lo);
        store_word(c, R(GP) + FRAME_COUNT, R(V0));
        set_reg(c, V0, 1);
        store_word(c, R(GP) + DROP_CHECKED, R(V0));
        store_word(c, R(GP) + FRAME_COUNT, R(V1));
    }

    /* Stop at a frame number that goes backwards or reaches the last ten frames. */
    load_word(c, A0, R(GP) + HEADER);
    load_word(c, V1, R(GP) + LAST_FRAME);
    load_word(c, V0, R(A0) + 8);
    guest_nop(c);
    set_reg(c, V0, R(V0) < R(V1));
    taken = R(V0) == 0;
    R(V0) = 1;
    if (!guest_branch(c, taken))
        store_word(c, R(GP) + STOP, R(V0));
    load_word(c, V0, R(A0) + 8);
    guest_nop(c);
    store_word(c, R(GP) + LAST_FRAME, R(V0));
    load_word(c, V0, R(GP) + FRAME_COUNT);
    load_word(c, V1, R(A0) + 8);
    set_reg(c, V0, R(V0) - 10);
    set_reg(c, V1, R(V1) < R(V0));
    taken = R(V1) != 0;
    R(V0) = 1;
    if (!guest_branch(c, taken))
        store_word(c, R(GP) + STOP, R(V0));

    /* A new frame size: clear the frame buffers and remember it. */
    load_half(c, V1, R(A0) + 0x10);
    load_word(c, V0, R(GP) + FRAME_W);
    guest_nop(c);
    taken = R(V0) != R(V1);
    bool resized = guest_branch(c, taken);
    if (!resized) {
        load_half(c, V1, R(A0) + 0x12);
        load_word(c, V0, R(GP) + FRAME_H);
        guest_nop(c);
        taken = R(V0) == R(V1);
        resized = !guest_branch(c, taken);
    }
    if (resized) {
        set_reg(c, A0, R(SP) + 0x10);
        set_reg(c, A1, 0);
        set_reg(c, V0, 0x3c0);
        store_half(c, R(SP) + 0x14, R(V0));
        set_reg(c, V0, 0x1e0);
        set_reg(c, A2, 0);
        set_reg(c, A3, 0);
        store_half(c, R(SP) + 0x10, 0);
        store_half(c, R(SP) + 0x12, 0);
        MEM_W16(R(SP) + 0x16, (u16)R(V0));
        call(c, l, FMV_CLEAR_IMAGE, 0x80019850);
        load_word(c, V0, R(GP) + HEADER);
        guest_nop(c);
        load_half(c, V1, R(V0) + 0x10);
        load_half(c, V0, R(V0) + 0x12);
        store_word(c, R(GP) + FRAME_W, R(V1));
        store_word(c, R(GP) + FRAME_H, R(V0));
    }

    /* The display areas and slice take the frame's size: width * 3 / 2 halfwords. */
    load_word(c, A0, R(GP) + FRAME_W);
    load_word(c, V0, R(SP) + 0x18);
    load_half(c, A1, R(GP) + FRAME_H);
    set_reg(c, V1, R(A0) << 1);
    set_reg(c, V1, R(V1) + R(A0));
    set_reg(c, A0, R(V1) >> 31);
    set_reg(c, V1, R(V1) + R(A0));
    load_word(c, A0, R(GP) + FRAMES);
    set_reg(c, V1, R(V1) >> 1);
    record_sh(c, V1, A0, REC_AREA + 0x0c);
    record_sh(c, V1, A0, REC_AREA + 0x04);
    record_sh(c, A1, A0, REC_AREA + 0x0e);
    record_sh(c, A1, A0, REC_AREA + 0x06);
    record_sh(c, A1, A0, REC_SLICE + 0x06);
    guest_leave(c, 0x28, 0x24, S0, S0, 0x20);
    return true;
}

/* Decode the next frame's bitstream into the buffer not being decoded by the MDEC: 0, or -1
 * when no frame arrived. */
bool nc_stream_decode_frame(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x14, R(S1));
    set_reg(c, S1, 0x800000);
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x10, R(S0));
    for (;;) {
        call(c, l, FMV_NEXT_FRAME, 0x800198f8);
        set_reg(c, S0, R(V0));
        bool taken = R(S0) == 0;
        R(A0) = R(S0);
        if (!guest_branch(c, taken)) {
            load_word(c, A1, R(GP) + FRAMES);
            record_lw(c, V1, A1, REC_DECODING);
            guest_nop(c);
            set_reg(c, V1, R(V1) ^ 1);
            set_reg(c, V0, R(V1) << 2);
            set_reg(c, V0, R(V0) + R(V1));
            set_reg(c, V0, R(V0) << 16); /* buffers are 0x50000 bytes apart */
            record_sw(c, V1, A1, REC_DECODING);
            R(A1) += R(V0);
            call(c, l, FMV_DECODE_VLC, 0x8001993c);
            R(A0) = R(S0);
            call(c, l, FMV_ST_FREE_RING, 0x80019944);
            R(V0) = 0;
            guest_branch(c, true);
            break;
        }
        set_reg(c, S1, R(S1) - 1);
        taken = R(S1) != 0;
        R(V0) = UINT32_MAX;
        if (!guest_branch(c, taken))
            break;
    }
    guest_leave(c, 0x20, 0x18, S0, S1, 0x10);
    return true;
}

/* Wait (with a timeout) until the MDEC has delivered the last slice of the frame. On timeout,
 * switch buffers as the slice callback would have. */
bool nc_stream_wait_frame(CPUState *c, NcStream s) {
    (void)s;
    if (c->budget <= 1)
        return false;
    load_word(c, A0, R(GP) + FRAMES);
    set_reg(c, SP, R(SP) - 8);
    record_lw(c, V1, A0, REC_SLICE_DONE);
    set_reg(c, V0, 0x800000);
    store_word(c, R(SP), R(V0));
    bool taken = R(V1) != 0;
    if (!guest_branch(c, taken)) {
        set_reg(c, A1, 1);
        do {
            load_word(c, V0, R(SP));
            guest_nop(c);
            set_reg(c, V0, R(V0) - 1);
            store_word(c, R(SP), R(V0));
            load_word(c, V0, R(SP));
            guest_nop(c);
            taken = R(V0) != 0;
            if (!guest_branch(c, taken)) {
                record_lw(c, V0, A0, REC_SHOWN);
                record_sw(c, A1, A0, REC_SLICE_DONE);
                set_reg(c, V0, R(V0) < 1);
                record_sw(c, V0, A0, REC_SHOWN);
                area_of(c, V0, V0, A0);
                record_lhu(c, V1, V0, REC_AREA + 0x00);
                record_lw(c, V0, A0, REC_SHOWN);
                guest_nop(c);
                area_of(c, V0, V0, A0);
                record_sh(c, V1, A0, REC_SLICE + 0x00);
                record_lhu(c, V0, V0, REC_AREA + 0x02);
                record_sh(c, V0, A0, REC_SLICE + 0x02);
            }
            load_word(c, A0, R(GP) + FRAMES);
            record_lw(c, V0, A0, REC_SLICE_DONE);
            guest_nop(c);
            taken = R(V0) == 0;
        } while (guest_branch(c, taken));
    }
    load_word(c, V0, R(GP) + FRAMES);
    record_sw(c, ZERO, V0, REC_SLICE_DONE);
    set_reg(c, SP, R(SP) + 8);
    guest_return(c);
    return true;
}

/* Size the slice to decode next: (w - 1) / 6 + 1 times ((h - 1) / 16 + 1) * 192 words. */
static void slice_size(CPUState *c, const StreamLayout *l) {
    load_word(c, A0, R(GP) + FRAMES);
    set_reg(c, V0, 0x2aaa0000);
    record_lh(c, V1, A0, REC_SLICE + 0x04);
    set_reg(c, V0, 0x2aaaaaab);
    set_reg(c, V1, R(V1) - 1);
    multiply(c, V1, V0);
    record_lh(c, A3, A0, REC_SLICE + 0x06);
    guest_nop(c);
    set_reg(c, A2, R(A3) - 1);
    set_reg(c, V0, 0xa0000);
    set_reg(c, A0, R(A0) + R(V0));
    sra(c, V1, V1, 31);
    set_reg(c, T2, c->hi);
    sra(c, V0, T2, 2);
    set_reg(c, V0, R(V0) - R(V1));
    const bool taken = (s32)R(A2) >= 0;
    R(A1) = R(V0) + 1;
    if (!guest_branch(c, taken))
        set_reg(c, A2, R(A3) + 14);
    sra(c, V1, A2, 4);
    set_reg(c, V1, R(V1) + 1);
    set_reg(c, V0, R(V1) << 1);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V0, R(V0) << 7);
    multiply(c, A1, V0);
    set_reg(c, T2, c->lo);
    R(A1) = (u32)((s32)R(T2) >> 1);
    call(c, l, FMV_DEC_DCT_OUT, 0x80019c90);
}

/* Show the frame the MDEC finished: display it from its area, draw into the other one. */
static void show_frame(CPUState *c, const StreamLayout *l) {
    load_word(c, V0, R(GP) + FRAMES);
    record_lw(c, S0, V0, REC_SHOWN);
    set_reg(c, A0, R(S2));
    set_reg(c, S0, R(S0) < 1);
    set_reg(c, A2, R(S0) << 8);
    set_reg(c, S0, R(S0) << 3);
    set_reg(c, V0, R(V0) + R(S0));
    record_lh(c, A3, V0, REC_AREA + 0x04);
    record_lh(c, V0, V0, REC_AREA + 0x06);
    set_reg(c, A1, 0);
    MEM_W32(R(SP) + 0x10, R(V0));
    call(c, l, FMV_SET_DEF_DISP_ENV, 0x80019d18);
    load_word(c, V0, R(GP) + FRAMES);
    guest_nop(c);
    set_reg(c, V0, R(V0) + R(S0));
    record_lh(c, A1, V0, REC_AREA + 0x00);
    record_lh(c, A2, V0, REC_AREA + 0x02);
    record_lh(c, A3, V0, REC_AREA + 0x04);
    record_lh(c, V0, V0, REC_AREA + 0x06);
    set_reg(c, A0, R(S1));
    MEM_W32(R(SP) + 0x10, R(V0));
    call(c, l, FMV_SET_DEF_DRAW_ENV, 0x80019d60);

    /* 24-bit display: the width in pixels is two thirds of the halfwords. */
    set_reg(c, V0, 0x55550000);
    load_signed_half(c, A1, R(SP) + 0x24);
    set_reg(c, V0, 0x55555556);
    set_reg(c, A1, R(A1) << 1);
    multiply(c, A1, V0);
    load_word(c, V1, R(GP) + SETTINGS);
    set_reg(c, A0, R(S2));
    load_byte(c, V0, R(V1) + 0x18);
    sra(c, A1, A1, 31);
    set_reg(c, V0, R(V0) - 10);
    store_half(c, R(SP) + 0x28, R(V0));
    load_byte(c, V1, R(V1) + 0x19);
    set_reg(c, V0, 1);
    store_byte(c, R(SP) + 0x31, R(V0)); /* isrgb24 */
    set_reg(c, V1, R(V1) - 5);
    store_half(c, R(SP) + 0x2a, R(V1));
    set_reg(c, T2, c->hi);
    set_reg(c, A1, R(T2) - R(A1));
    MEM_W16(R(SP) + 0x24, (u16)R(A1));
    call(c, l, FMV_PUT_DISP_ENV, 0x80019db0);
    R(A0) = R(S1);
    call(c, l, FMV_PUT_DRAW_ENV, 0x80019db8);
    R(A0) = 1;
    call(c, l, FMV_SET_DISP_MASK, 0x80019dc0);
}

/* play_movie(name, x, y): stream a movie from the disc until it ends, fails or is skipped. */
bool nc_stream_play_movie(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0xe0);
    store_word(c, R(SP) + 0xc8, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0xcc, R(S1));
    set_reg(c, S1, R(A1));
    store_word(c, R(SP) + 0xd4, R(S3));
    set_reg(c, S3, R(A2));
    set_reg(c, A0, R(SP) + 0x98); /* SpuCommonAttr: CD audio on at full volume */
    set_reg(c, V0, 0x2c3);
    store_word(c, R(SP) + 0x98, R(V0));
    set_reg(c, V0, 0x3fff);
    store_word(c, R(SP) + 0xd0, R(S2));
    set_reg(c, S2, 1);
    store_word(c, R(SP) + 0xdc, R(RA));
    store_word(c, R(SP) + 0xd8, R(S4));
    store_half(c, R(SP) + 0x9c, R(V0));
    store_half(c, R(SP) + 0x9e, R(V0));
    store_half(c, R(SP) + 0xa8, R(V0));
    store_half(c, R(SP) + 0xaa, R(V0));
    MEM_W32(R(SP) + 0xb0, R(S2));
    call(c, l, FMV_SPU_SET_COMMON_ATTR, 0x80019abc);
    store_word(c, R(GP) + FRAME_W, 0);
    store_word(c, R(GP) + FRAME_H, 0);
    R(A0) = 0;
    call(c, l, FMV_DEC_DCT_OUT_CALLBACK, 0x80019acc);
    R(A0) = 0;
    call(c, l, FMV_CD_DATA_CALLBACK, 0x80019ad4);
    R(A0) = 0;
    call(c, l, FMV_CD_READY_CALLBACK, 0x80019adc);
    set_address(c, A0, at(l, FMV_NAME));
    R(A1) = R(S0);
    call(c, l, FMV_STRCPY, 0x80019aec);
    set_reg(c, A0, 0xa0000);
    R(A0) = RECORD + 0x24; /* both frame buffers and the record */
    call(c, l, FMV_ALLOCATE, 0x80019af8);
    store_word(c, R(GP) + FRAMES, R(V0));
    R(A0) = 0x20000;
    call(c, l, FMV_ALLOCATE, 0x80019b04);
    set_address(c, S4, at(l, FMV_FILE));
    set_reg(c, A0, R(S4));
    store_word(c, R(GP) + RING, R(V0));
    store_word(c, R(GP) + STOP, 0);
    store_word(c, R(GP) + DROP_CHECKED, 0);
    store_word(c, R(GP) + LAST_FRAME, 0);
    store_word(c, R(GP) + WANT_HALF, R(S2));
    store_word(c, R(GP) + 0x0c, R(S1));
    store_word(c, R(GP) + 0x08, R(S3));
    R(A1) = R(S0);
    call(c, l, FMV_CD_SEARCH_FILE, 0x80019b34);
    bool taken = R(V0) != 0;
    R(A1) = R(S3);
    if (!guest_branch(c, taken)) {
        store_word(c, R(GP) + STOP, R(S2));
        guest_branch(c, true);
        guest_leave(c, 0xe0, 0xdc, S0, S4, 0xc8);
        return true;
    }

    set_reg(c, A3, R(A1) + 0x100);
    load_word(c, V0, R(GP) + 0x0c);
    load_byte_hi(c, V1, at(l, FMV_FILE + 1)); /* second and sector of the location */
    load_byte_hi(c, T0, at(l, FMV_FILE + 2));
    load_word_hi(c, T1, at(l, FMV_FILE + 4)); /* size */
    set_reg(c, A0, R(V0) << 1);
    set_reg(c, A0, R(A0) + R(V0));
    set_reg(c, V0, R(A0) >> 31);
    set_reg(c, A0, R(A0) + R(V0));
    sra(c, A0, A0, 1);
    load_byte(c, V0, R(S4));
    store_byte_at(c, at(l, FMV_LOCATION + 1), R(V1));
    store_byte_at(c, at(l, FMV_LOCATION + 2), R(T0));
    store_word(c, R(GP) + MOVIE_SIZE, R(T1));
    store_byte(c, R(GP) + 0x64, R(V0)); /* FMV_LOCATION's minute */
    R(A2) = R(A0);
    call(c, l, FMV_INIT_FRAMES, 0x80019ba0);
    set_reg(c, A0, 0x0fff0000);
    set_address(c, A1, at(l, FMV_SLICE_DONE));
    set_address(c, A2, at(l, FMV_STREAM_END));
    R(A0) = 0x0fffffff;
    call(c, l, FMV_OPEN_STREAM, 0x80019bbc);
    call(c, l, FMV_DECODE_FRAME, 0x80019bc4);
    load_word(c, V0, R(GP) + STREAM_DONE);
    guest_nop(c);
    taken = R(V0) != 0;
    R(A0) = R(SP) + 0x98;
    bool stop = guest_branch(c, taken);
    if (!stop) {
        load_word(c, V0, R(GP) + STOP);
        guest_nop(c);
        stop = guest_branch(c, R(V0) != 0);
    }
    if (!stop) {
        set_reg(c, S2, R(SP) + 0x20); /* DISPENV */
        set_reg(c, S1, R(SP) + 0x38); /* DRAWENV */
        do {
            /* Let the MDEC decode the frame just read while the next one is read. */
            load_word(c, V1, R(GP) + FRAMES);
            record_lw(c, V0, V1, REC_DECODING);
            set_reg(c, A1, 3);
            set_reg(c, A0, R(V0) << 2);
            set_reg(c, A0, R(A0) + R(V0));
            set_reg(c, A0, R(A0) << 16);
            R(A0) += R(V1);
            call(c, l, FMV_DEC_DCT_IN, 0x80019c14);
            slice_size(c, l);
            call(c, l, FMV_DECODE_FRAME, 0x80019c98);
            load_word(c, V0, R(GP) + STOP);
            guest_nop(c);
            if (!guest_branch(c, R(V0) != 0))
                call(c, l, FMV_WAIT_FRAME, 0x80019cb0);
            R(A0) = 0;
            call(c, l, FMV_VSYNC, 0x80019cb8);
            call(c, l, FMV_SKIP_INPUT, 0x80019cc0);
            set_reg(c, V0, R(V0) & 0xff);
            taken = R(V0) == 0;
            R(V0) = 1;
            if (!guest_branch(c, taken))
                store_word(c, R(GP) + STOP, R(V0));
            show_frame(c, l);
            load_word(c, V0, R(GP) + STREAM_DONE);
            guest_nop(c);
            if (guest_branch(c, R(V0) != 0))
                break;
            load_word(c, V0, R(GP) + STOP);
            guest_nop(c);
        } while (guest_branch(c, R(V0) == 0));
        set_reg(c, A0, R(SP) + 0x98);
    }

    /* Mute CD audio, stop the MDEC and the drive, and free the buffers. */
    store_half(c, R(SP) + 0x9c, 0);
    store_half(c, R(SP) + 0x9e, 0);
    store_half(c, R(SP) + 0xa8, 0);
    store_half(c, R(SP) + 0xaa, 0);
    MEM_W32(R(SP) + 0xb0, 0);
    call(c, l, FMV_SPU_SET_COMMON_ATTR, 0x80019dfc);
    R(A0) = 0;
    call(c, l, FMV_DEC_DCT_OUT_CALLBACK, 0x80019e04);
    R(A0) = 0;
    call(c, l, FMV_CD_DATA_CALLBACK, 0x80019e0c);
    R(A0) = 0;
    call(c, l, FMV_CD_READY_CALLBACK, 0x80019e14);
    R(A0) = 0;
    call(c, l, FMV_DEC_DCT_RESET, 0x80019e1c);
    set_reg(c, A0, 0x0e); /* CdlSetmode */
    set_reg(c, A1, R(SP) + 0x18);
    set_reg(c, A2, 0);
    set_reg(c, V0, 0x80); /* CdlModeSpeed */
    MEM_W8(R(SP) + 0x18, (u8)R(V0));
    call(c, l, FMV_CD_CONTROL_B, 0x80019e34);
    set_reg(c, A0, 9); /* CdlPause */
    set_reg(c, A1, 0);
    R(A2) = 0;
    call(c, l, FMV_CD_CONTROL_B, 0x80019e44);
    load_word(c, A0, R(GP) + FRAMES);
    call(c, l, FMV_FREE, 0x80019e50);
    load_word(c, A0, R(GP) + RING);
    call(c, l, FMV_FREE, 0x80019e5c);
    guest_leave(c, 0xe0, 0xdc, S0, S4, 0xc8);
    return true;
}

/* --- the bitstream decoder ------------------------------------------------------------------- */

/* decode_vlc(bitstream, out): decode a frame's bitstream into MDEC run/level codes. Version 1
 * and 2 frames go through the register-based decoder; version 3 (DC prediction) through the
 * other. */
bool nc_stream_decode_vlc(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A0));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word(c, R(SP) + 0x18, R(RA));
    R(S1) = R(A1);
    call(c, l, FMV_DECODE_VLC_V2, 0x80021854);
    set_reg(c, V1, R(V0));
    set_reg(c, V0, UINT32_MAX);
    const bool taken = R(V1) != R(V0);
    R(V0) = R(V1);
    if (!guest_branch(c, taken)) {
        set_reg(c, A0, R(S0));
        R(A1) = R(S1);
        call(c, l, FMV_DECODE_VLC_V3, 0x80021870);
    }
    guest_leave(c, 0x20, 0x18, S0, S1, 0x10);
    return true;
}

/* vlc_limit(halfwords): set how many halfwords one call decodes (0: no limit); returns the old
 * limit. */
bool nc_stream_vlc_limit(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    load_word_hi(c, V1, at(l, FMV_VLC_LIMIT));
    if (!guest_branch(c, R(A0) == 0)) {
        R(V0) = R(A0) << 1;
        guest_branch(c, true);
    } else {
        set_reg(c, V0, 0xff0000);
        set_reg(c, V0, 0xffffff);
    }
    store_word_at(c, at(l, FMV_VLC_LIMIT), R(V0));
    R(V0) = R(V1);
    guest_return(c);
    return true;
}

/* The routine splat groups after timeout: vlc_limit in a frame that saves only ra. Nothing in
 * the player calls it. */
bool nc_stream_call_vlc_limit(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    call(c, l, FMV_VLC_LIMIT_SET, 0x80021828);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* Take the next halfword of the bitstream once 16 bits are used up (register decoder). */
static void refill(CPUState *c) {
    set_reg(c, A2, R(A2) & 0xf);
    load_half(c, V0, R(T0));
    set_reg(c, T0, R(T0) + 2);
    set_reg(c, V0, R(V0) << (R(A2) & 31));
    set_reg(c, A0, R(A0) | R(V0));
}

/* Register decoder: a0 bits, a1 output, a2 bits used, a3 table entry, t0 input, t1 the DC
 * slot, t2 the quantizer scale, t3 the end of this call's output. With a0 = 0 it continues where
 * the previous call stopped. Returns 0 when the frame is done, 1 when the limit is reached and
 * -1 for a version it cannot decode. */
bool nc_stream_decode_vlc_v2(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    const u32 saved = at(l, FMV_VLC_SAVED);
    bool taken;
    if (c->budget <= 1)
        return false;
    if (guest_branch(c, R(A0) != 0))
        goto header;
    load_word_hi(c, A1, saved);
    load_word_hi(c, T2, saved + 4);
    load_word_hi(c, T0, saved + 8);
    load_word_hi(c, A0, saved + 12);
    load_word_hi(c, V0, at(l, FMV_VLC_LIMIT));
    load_word_hi(c, A2, saved + 16);
    set_reg(c, V0, R(V0) << 1);
    R(T3) = R(A1) + R(V0);
    guest_branch(c, true);
    goto next_code;

header:
    /* Copy the MDEC header (run length and 0x3800) and read the scale and version. */
    load_word_hi(c, V0, at(l, FMV_VLC_LIMIT));
    load_half(c, V1, R(A0));
    set_reg(c, A0, R(A0) + 2);
    set_reg(c, V0, R(V0) << 1);
    set_reg(c, T3, R(A1) + R(V0));
    store_half(c, R(A1), R(V1));
    set_reg(c, A1, R(A1) + 2);
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 2);
    store_half(c, R(A1), R(V0));
    set_reg(c, A1, R(A1) + 2);
    load_half(c, T2, R(A0));
    set_reg(c, A0, R(A0) + 2);
    load_half(c, V1, R(A0));
    set_reg(c, V0, 1);
    taken = R(V1) == R(V0);
    R(A0) += 2;
    if (!guest_branch(c, taken)) {
        set_reg(c, V0, 2);
        taken = R(V1) != R(V0);
        R(V0) = UINT32_MAX;
        if (guest_branch(c, taken))
            goto done;
    }

    /* The first DC coefficient: 10 bits, signed. */
    set_reg(c, T0, R(A0) + 4);
    set_reg(c, A2, 10);
    set_reg(c, T1, R(A1));
    set_reg(c, A1, R(A1) + 2);
    set_reg(c, A3, R(T2) << 10);
    load_half(c, V0, R(A0));
    load_half(c, V1, R(A0) + 2);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, A0, R(V0) | R(V1));
    set_reg(c, V1, R(A0) >> 22);
    taken = (s32)R(V1) < 0;
    R(A0) <<= 10;
    if (!guest_branch(c, taken)) {
        R(V0) = R(A3) | R(V1);
        guest_branch(c, true);
    } else {
        set_reg(c, V0, R(V1) + 0x400);
        set_reg(c, V0, R(A3) | R(V0));
    }
    store_half(c, R(T1), R(V0));

next_code:
    set_reg(c, V0, R(A0) >> 19);
lookup:
    set_reg(c, V0, R(V0) << 3);
    set_address(c, V1, at(l, FMV_AC_TABLE));
    set_reg(c, A3, R(V0) + R(V1));
    load_half(c, V0, R(A3) + 2);
    guest_nop(c);
    taken = R(V0) != 0;
    R(V0) = R(A0) >> 15;
    if (!guest_branch(c, taken)) {
        /* Eight leading zeros: the long-code table, by the next 17 bits. */
        set_reg(c, V0, R(V0) << 3);
        set_address(c, V1, at(l, FMV_AC_LONG_TABLE));
        set_reg(c, A3, R(V0) + R(V1));
        set_reg(c, A2, R(A2) + 8);
        set_reg(c, V0, R(A2) & 0x10);
        taken = R(V0) == 0;
        R(A0) <<= 8;
        if (!guest_branch(c, taken))
            refill(c);
    }
    load_half(c, V0, R(A3));
    guest_nop(c);
    set_reg(c, A0, R(A0) << (R(V0) & 31));
    set_reg(c, A2, R(A2) + R(V0));
    set_reg(c, V0, R(A2) & 0x10);
    if (!guest_branch(c, R(V0) == 0))
        refill(c);

    /* An entry holds up to three codes; 0x7C1F is an escape, 0xFE00 the end of a block. */
    load_half(c, V0, R(A3) + 2);
    guest_nop(c);
    set_reg(c, V1, R(V0) & 0xffff);
    store_half(c, R(A1), R(V0));
    set_reg(c, V0, 0x7c1f);
    taken = R(V1) == R(V0);
    R(V0) = 0xfe00;
    if (guest_branch(c, taken))
        goto escape;
    taken = R(V1) != R(V0);
    R(V1) = R(A0) >> 22;
    if (guest_branch(c, taken))
        goto second;
end_of_block:
    set_reg(c, V0, 0x1ff);
    taken = R(V1) == R(V0);
    R(A1) += 2;
    if (guest_branch(c, taken))
        goto end_of_frame;
    set_reg(c, A2, R(A2) + 10);
    set_reg(c, V0, R(A2) & 0x10);
    taken = R(V0) == 0;
    R(A0) <<= 10;
    if (!guest_branch(c, taken))
        refill(c);
    set_reg(c, T1, R(A1));
    set_reg(c, A1, R(A1) + 2);
    taken = (s32)R(V1) >= 0;
    R(A3) = R(T2) << 10;
    if (guest_branch(c, taken))
        goto dc_positive;
    R(V0) = R(V1) + 0x400;
    guest_branch(c, true);
    goto dc_store;

second:
    load_half(c, V0, R(A3) + 4);
    set_reg(c, A1, R(A1) + 2);
    set_reg(c, V1, R(V0) & 0xffff);
    store_half(c, R(A1), R(V0));
    set_reg(c, V0, 0x7c1f);
    taken = R(V1) == R(V0);
    R(V0) = (s32)R(V1) < 0x7c20;
    if (guest_branch(c, taken))
        goto escape;
    if (!guest_branch(c, R(V0) == 0)) {
        taken = R(V1) == 0;
        R(V0) = R(A0) >> 19;
        if (guest_branch(c, taken))
            goto lookup;
        guest_branch(c, true);
    } else {
        set_reg(c, V0, 0xfe00);
        taken = R(V1) == R(V0);
        R(V1) = R(A0) >> 22;
        if (guest_branch(c, taken))
            goto end_of_block;
    }
    load_half(c, V0, R(A3) + 6);
    set_reg(c, A1, R(A1) + 2);
    set_reg(c, V1, R(V0) & 0xffff);
    store_half(c, R(A1), R(V0));
    set_reg(c, V0, 0x7c1f);
    taken = R(V1) == R(V0);
    R(V0) = (s32)R(V1) < 0x7c20;
    if (guest_branch(c, taken))
        goto escape;
    if (!guest_branch(c, R(V0) == 0)) {
        taken = R(V1) == 0;
        R(V0) = R(A0) >> 19;
        if (guest_branch(c, taken))
            goto lookup;
        R(A1) += 2;
        guest_branch(c, true);
        goto lookup;
    }
    set_reg(c, V0, 0xfe00);
    taken = R(V1) == R(V0);
    R(V1) = R(A0) >> 22;
    if (guest_branch(c, taken))
        goto end_of_block_third;
    R(A1) += 2;
    guest_branch(c, true);
    goto next_code;

escape:
    /* The escape's 16 bits follow it verbatim. */
    set_reg(c, V0, R(A0) >> 16);
    set_reg(c, A0, R(A0) << 16);
    store_half(c, R(A1), R(V0));
    load_half(c, V0, R(T0));
    set_reg(c, T0, R(T0) + 2);
    set_reg(c, A1, R(A1) + 2);
    set_reg(c, V0, R(V0) << (R(A2) & 31));
    R(A0) |= R(V0);
    guest_branch(c, true);
    goto next_code;

end_of_block_third:
    set_reg(c, V0, 0x1ff);
    taken = R(V1) == R(V0);
    R(A1) += 2;
    if (guest_branch(c, taken))
        goto end_of_frame;
    set_reg(c, A2, R(A2) + 10);
    set_reg(c, V0, R(A2) & 0x10);
    taken = R(V0) == 0;
    R(A0) <<= 10;
    if (!guest_branch(c, taken))
        refill(c);
    set_reg(c, T1, R(A1));
    set_reg(c, A1, R(A1) + 2);
    taken = (s32)R(V1) < 0;
    R(A3) = R(T2) << 10;
    if (guest_branch(c, taken)) {
        set_reg(c, V0, R(V1) + 0x400);
        goto dc_store;
    }
dc_positive:
    R(V0) = R(A3) | R(V1);
    guest_branch(c, true);
    goto dc_stored_value;
dc_store:
    set_reg(c, V0, R(A3) | R(V0));
dc_stored_value:
    /* The next block's DC coefficient; stop at the end of this call's output. */
    store_half(c, R(T1), R(V0));
    set_reg(c, V0, R(T3) < R(A1));
    taken = R(V0) != 0;
    R(V0) = 1;
    if (guest_branch(c, taken))
        goto save;
    R(V0) = R(A0) >> 19;
    guest_branch(c, true);
    goto lookup;

end_of_frame:
    /* Pad with 64 end-of-block codes. */
    set_reg(c, V0, 0xfe00);
    set_reg(c, V1, 0x3f);
    do {
        store_half(c, R(A1), R(V0));
        set_reg(c, V1, R(V1) - 1);
        taken = (s32)R(V1) >= 0;
        R(A1) += 2;
    } while (guest_branch(c, taken));
    R(V0) = 0;
    guest_branch(c, true);
    goto done;

save:
    store_word_at(c, saved, R(A1));
    store_word_at(c, saved + 4, R(T2));
    store_word_at(c, saved + 8, R(T0));
    store_word_at(c, saved + 12, R(A0));
    store_word_at(c, saved + 16, R(A2));
done:
    guest_return(c);
    return true;
}

/* Take the next halfword of the bitstream once 16 bits are used up (memory decoder): `used`
 * holds the bits used. Leaves the halfword shifted into place in v0, for the caller to merge
 * into the bit buffer. */
static void refill_v3(CPUState *c, const StreamLayout *l, unsigned used) {
    load_word_hi(c, V1, at(l, FMV_VLC_INPUT));
    guest_nop(c);
    set_reg(c, V0, R(V1) + 2);
    store_word_at(c, at(l, FMV_VLC_INPUT), R(V0));
    load_half(c, V0, R(V1));
    set_reg(c, V1, R(used) & 0xf);
    store_word_at(c, at(l, FMV_VLC_COUNT), R(V1));
    set_reg(c, V0, R(V0) << (R(V1) & 31));
}

/* Memory decoder for version 3 frames, whose DC coefficients are coded as differences: the
 * bitstream state lives in memory, s0 is the output and s1 the quantizer scale. Returns 0, or
 * -1 for another version. */
bool nc_stream_decode_vlc_v3(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    const u32 bits = at(l, FMV_VLC_BITS), used = at(l, FMV_VLC_COUNT), input = at(l, FMV_VLC_INPUT);
    bool taken;
    if (c->budget <= 1)
        return false;
    set_reg(c, SP, R(SP) - 0x20);
    store_word(c, R(SP) + 0x10, R(S0));
    set_reg(c, S0, R(A1));
    store_word(c, R(SP) + 0x18, R(RA));
    store_word(c, R(SP) + 0x14, R(S1));
    store_word_at(c, at(l, FMV_DC_Y), 0);
    store_word_at(c, at(l, FMV_DC_CR), 0);
    store_word_at(c, at(l, FMV_DC_CB), 0);
    store_word_at(c, at(l, FMV_VLC_BLOCK), 0);
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 2);
    store_half(c, R(S0), R(V0));
    set_reg(c, S0, R(S0) + 2);
    load_half(c, V0, R(A0));
    set_reg(c, A0, R(A0) + 2);
    store_half(c, R(S0), R(V0));
    set_reg(c, S0, R(S0) + 2);
    load_half(c, S1, R(A0));
    set_reg(c, A0, R(A0) + 2);
    load_half(c, V1, R(A0));
    set_reg(c, V0, 3);
    taken = R(V1) == R(V0);
    R(A0) += 2;
    if (!guest_branch(c, taken)) {
        set_address(c, A0, at(l, FMV_BAD_VERSION));
        call(c, l, FMV_PRINTF, 0x80021c68);
        R(V0) = UINT32_MAX;
        guest_branch(c, true);
        goto leave;
    }

    store_word_at(c, used, 0);
    load_half(c, V0, R(A0));
    set_reg(c, V1, R(A0) + 4);
    store_word_at(c, input, R(V1));
    load_half(c, V1, R(A0) + 2);
    set_reg(c, V0, R(V0) << 16);
    set_reg(c, V0, R(V0) | R(V1));
    store_word_at(c, bits, R(V0));
    call(c, l, FMV_VLC_DC, 0x80021ca4);
    set_reg(c, V1, R(V0));
    set_reg(c, A1, R(S0));
    set_reg(c, S0, R(S0) + 2);
    taken = (s32)R(V1) < 0;
    R(A0) = R(S1) << 10;
    if (guest_branch(c, taken)) {
        set_reg(c, V0, R(V1) + 0x400);
        goto dc_negative;
    }
dc_positive:
    R(V0) = R(A0) | R(V1);
    guest_branch(c, true);
    goto dc_store;
dc_negative:
    set_reg(c, V0, R(A0) | R(V0));
dc_store:
    store_half(c, R(A1), R(V0));

next_code:
    load_word_hi(c, A1, bits);
    set_address(c, V1, at(l, FMV_AC_TABLE));
    set_reg(c, V0, R(A1) >> 19);
    set_reg(c, V0, R(V0) << 3);
    set_reg(c, A2, R(V0) + R(V1));
    load_half(c, V0, R(A2) + 2);
    guest_nop(c);
    taken = R(V0) == 0;
    R(V0) = R(A1) >> 15;
    if (!guest_branch(c, taken)) {
        load_half(c, V0, R(A2));
        load_half(c, A0, R(A2));
        load_word_hi(c, V1, used);
        set_reg(c, A1, R(A1) << (R(V0) & 31));
        set_reg(c, A0, R(A0) + R(V1));
        set_reg(c, V0, R(A0) & 0x10);
        store_word_at(c, bits, R(A1));
        store_word_at(c, used, R(A0));
        if (guest_branch(c, R(V0) == 0))
            goto codes;
        refill_v3(c, l, A0);
        R(V0) |= R(A1);
        guest_branch(c, true);
        goto store_bits;
    }
    /* Eight leading zeros: the long-code table. */
    set_reg(c, V0, R(V0) << 3);
    set_address(c, V1, at(l, FMV_AC_LONG_TABLE));
    set_reg(c, A2, R(V0) + R(V1));
    load_word_hi(c, V0, used);
    set_reg(c, A1, R(A1) << 8);
    store_word_at(c, bits, R(A1));
    set_reg(c, A0, R(V0) + 8);
    set_reg(c, V0, R(A0) & 0x10);
    store_word_at(c, used, R(A0));
    if (!guest_branch(c, R(V0) == 0)) {
        refill_v3(c, l, A0);
        set_reg(c, V0, R(V0) | R(A1));
        store_word_at(c, bits, R(V0));
    }
    load_half(c, A0, R(A2));
    load_word_hi(c, V0, bits);
    load_half(c, A1, R(A2));
    load_word_hi(c, V1, used);
    set_reg(c, A0, R(V0) << (R(A0) & 31));
    set_reg(c, A1, R(A1) + R(V1));
    set_reg(c, V0, R(A1) & 0x10);
    store_word_at(c, bits, R(A0));
    store_word_at(c, used, R(A1));
    if (guest_branch(c, R(V0) == 0))
        goto codes;
    refill_v3(c, l, A1);
    set_reg(c, V0, R(V0) | R(A0));
store_bits:
    store_word_at(c, bits, R(V0));

codes:
    load_half(c, V0, R(A2) + 2);
    guest_nop(c);
    set_reg(c, V1, R(V0) & 0xffff);
    store_half(c, R(S0), R(V0));
    set_reg(c, V0, 0x7c1f);
    taken = R(V1) == R(V0);
    R(V0) = 0xfe00;
    if (guest_branch(c, taken))
        goto escape;
    if (guest_branch(c, R(V1) != R(V0)))
        goto second;
end_of_block:
    load_word_hi(c, V0, bits);
    guest_nop(c);
    set_reg(c, V1, R(V0) >> 22);
    set_reg(c, V0, 0x3ff);
    taken = R(V1) == R(V0);
    R(S0) += 2;
    if (guest_branch(c, taken))
        goto end_of_frame;
    call(c, l, FMV_VLC_DC, 0x80021e90);
    set_reg(c, V1, R(V0));
    set_reg(c, A1, R(S0));
    set_reg(c, S0, R(S0) + 2);
    taken = (s32)R(V1) >= 0;
    R(A0) = R(S1) << 10;
    if (guest_branch(c, taken))
        goto dc_positive;
    R(V0) = R(V1) + 0x400;
    guest_branch(c, true);
    goto dc_negative;

second:
    load_half(c, V0, R(A2) + 4);
    set_reg(c, S0, R(S0) + 2);
    set_reg(c, V1, R(V0) & 0xffff);
    store_half(c, R(S0), R(V0));
    set_reg(c, V0, 0x7c1f);
    taken = R(V1) == R(V0);
    R(V0) = (s32)R(V1) < 0x7c20;
    if (guest_branch(c, taken))
        goto escape;
    if (!guest_branch(c, R(V0) == 0)) {
        if (guest_branch(c, R(V1) == 0))
            goto next_code;
        guest_branch(c, true);
    } else {
        set_reg(c, V0, 0xfe00);
        if (guest_branch(c, R(V1) == R(V0)))
            goto end_of_block;
    }
    load_half(c, V0, R(A2) + 6);
    set_reg(c, S0, R(S0) + 2);
    set_reg(c, V1, R(V0) & 0xffff);
    store_half(c, R(S0), R(V0));
    set_reg(c, V0, 0x7c1f);
    taken = R(V1) == R(V0);
    R(V0) = (s32)R(V1) < 0x7c20;
    if (guest_branch(c, taken))
        goto escape;
    if (!guest_branch(c, R(V0) == 0)) {
        if (guest_branch(c, R(V1) == 0))
            goto next_code;
        R(S0) += 2;
        guest_branch(c, true);
        goto next_code;
    }
    set_reg(c, V0, 0xfe00);
    if (guest_branch(c, R(V1) == R(V0)))
        goto end_of_block;
    R(S0) += 2;
    guest_branch(c, true);
    goto next_code;

escape:
    /* The escape's 16 bits follow it verbatim. */
    load_half_hi(c, V0, bits + 2);
    guest_nop(c);
    store_half(c, R(S0), R(V0));
    load_word_hi(c, V1, bits);
    load_word_hi(c, A0, input);
    set_reg(c, V1, R(V1) << 16);
    set_reg(c, V0, R(A0) + 2);
    store_word_at(c, bits, R(V1));
    store_word_at(c, input, R(V0));
    load_half(c, V0, R(A0));
    load_word_hi(c, A0, used);
    guest_nop(c);
    set_reg(c, V0, R(V0) << (R(A0) & 31));
    set_reg(c, V0, R(V0) | R(V1));
    store_word_at(c, bits, R(V0));
    R(S0) += 2;
    guest_branch(c, true);
    goto next_code;

end_of_frame:
    /* Pad with 64 end-of-block codes. */
    set_reg(c, V0, 0xfe00);
    set_reg(c, V1, 0x3f);
    do {
        store_half(c, R(S0), R(V0));
        set_reg(c, V1, R(V1) - 1);
        taken = (s32)R(V1) >= 0;
        R(S0) += 2;
    } while (guest_branch(c, taken));
    set_reg(c, V0, 0);
leave:
    guest_leave(c, 0x20, 0x18, S0, S1, 0x10);
    return true;
}

/* Decode a DC difference and add it to the predictor of the current block's component: Cr, Cb,
 * then four luminance blocks. Returns the coefficient times 4. */
bool nc_stream_vlc_dc(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    const u32 bits = at(l, FMV_VLC_BITS), used = at(l, FMV_VLC_COUNT), block = at(l, FMV_VLC_BLOCK);
    if (c->budget <= 1)
        return false;
    load_word_hi(c, V0, block);
    guest_nop(c);
    set_reg(c, V0, (s32)R(V0) < 2);
    bool taken = R(V0) == 0;
    R(A2) = 0;
    if (!guest_branch(c, taken)) {
        load_byte_hi(c, V0, bits + 3);
        set_address(c, V1, at(l, FMV_DC_CHROMA_TABLE));
        R(V0) <<= 3;
        guest_branch(c, true);
    } else {
        load_byte_hi(c, V0, bits + 3);
        set_address(c, V1, at(l, FMV_DC_TABLE));
        set_reg(c, V0, R(V0) << 3);
    }

    /* The size code. */
    set_reg(c, A3, R(V0) + R(V1));
    load_half(c, A0, R(A3));
    load_word_hi(c, V0, bits);
    load_half(c, A1, R(A3));
    load_word_hi(c, V1, used);
    set_reg(c, A0, R(V0) << (R(A0) & 31));
    set_reg(c, A1, R(A1) + R(V1));
    set_reg(c, V0, R(A1) & 0x10);
    store_word_at(c, bits, R(A0));
    store_word_at(c, used, R(A1));
    if (!guest_branch(c, R(V0) == 0)) {
        refill_v3(c, l, A1);
        set_reg(c, V0, R(V0) | R(A0));
        store_word_at(c, bits, R(V0));
    }

    /* The difference itself, `size` bits with the usual negative encoding. */
    load_half(c, A0, R(A3) + 2);
    guest_nop(c);
    taken = R(A0) == 0;
    R(V0) = 0x20;
    if (!guest_branch(c, taken)) {
        load_word_hi(c, A3, bits);
        set_reg(c, V0, R(V0) - R(A0));
        set_reg(c, V1, R(A0) - 1);
        set_reg(c, A2, R(A3) >> (R(V0) & 31));
        set_reg(c, V0, 1);
        set_reg(c, A1, R(V0) << (R(V1) & 31));
        set_reg(c, V0, (s32)R(A2) < (s32)R(A1));
        taken = R(V0) == 0;
        R(V1) = R(A2) + 1;
        if (!guest_branch(c, taken)) {
            set_reg(c, V0, R(A1) << 1);
            set_reg(c, A2, R(V1) - R(V0));
        }
        load_word_hi(c, V0, used);
        set_reg(c, A1, R(A3) << (R(A0) & 31));
        store_word_at(c, bits, R(A1));
        set_reg(c, A0, R(A0) + R(V0));
        set_reg(c, V0, R(A0) & 0x10);
        store_word_at(c, used, R(A0));
        if (!guest_branch(c, R(V0) == 0)) {
            refill_v3(c, l, A0);
            set_reg(c, V0, R(V0) | R(A1));
            store_word_at(c, bits, R(V0));
        }
    }

    load_word_hi(c, V1, block);
    guest_nop(c);
    taken = R(V1) == 0;
    R(V0) = 1;
    if (guest_branch(c, taken)) {
        load_word_hi(c, V0, at(l, FMV_DC_CR));
        guest_nop(c);
        set_reg(c, V0, R(A2) + R(V0));
        set_reg(c, A2, R(V0));
        store_word_at(c, at(l, FMV_DC_CR), R(A2));
        guest_branch(c, true);
    } else if (guest_branch(c, R(V1) == R(V0))) {
        load_word_hi(c, V0, at(l, FMV_DC_CB));
        guest_nop(c);
        set_reg(c, V0, R(A2) + R(V0));
        store_word_at(c, at(l, FMV_DC_CB), R(V0));
        R(A2) = R(V0);
        guest_branch(c, true);
    } else {
        guest_branch(c, true);
        load_word_hi(c, V0, at(l, FMV_DC_Y));
        guest_nop(c);
        set_reg(c, V0, R(A2) + R(V0));
        set_reg(c, A2, R(V0));
        store_word_at(c, at(l, FMV_DC_Y), R(V0));
    }
    load_word_hi(c, V0, block);
    set_reg(c, V1, 6);
    set_reg(c, V0, R(V0) + 1);
    store_word_at(c, block, R(V0));
    if (!guest_branch(c, R(V0) != R(V1)))
        store_word_at(c, block, 0);
    R(V0) = R(A2) << 2;
    guest_return(c);
    return true;
}

/* --- the ring ----------------------------------------------------------------------------------
 */

/* The streaming library's sector callback: mark the ring slot just filled, copy its header's
 * last word and frame number, advance to the next slot and run the user callback. */
bool nc_stream_ring_callback(CPUState *c, NcStream s) {
    const StreamLayout *l = &layouts[s];
    if (c->budget <= 1)
        return false;
    load_word_hi(c, V0, at(l, FMV_RING_SLOT));
    load_word_hi(c, V1, at(l, FMV_RING_BASE));
    set_reg(c, SP, R(SP) - 0x18);
    store_word(c, R(SP) + 0x10, R(RA));
    set_reg(c, V0, R(V0) << 5);
    set_reg(c, V0, R(V0) + R(V1));
    set_reg(c, V1, 2);
    store_half(c, R(V0), R(V1));
    set_address(c, A2, at(l, FMV_RING_HEADER));
    R(V1) = nc_lwl(c, R(V0) + 0x1f, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(V1) = nc_lwr(c, R(V0) + 0x1c, R(V1));
    NC_POLL(c, NC_LOAD_CYCLES);
    guest_nop(c);
    nc_swl(c, R(A2) + 3, R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    nc_swr(c, R(A2), R(V1));
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, V0, R(V0) + 8);
    load_word_hi(c, V1, at(l, FMV_RING_NEXT));
    load_word_hi(c, A0, at(l, FMV_RING_USER_CALLBACK));
    store_word_at(c, at(l, FMV_RING_SECTOR), R(V0));
    store_word_at(c, at(l, FMV_RING_SLOT), R(V1));
    const u32 callback = R(A0);
    if (!guest_branch(c, callback == 0))
        guest_call(c, callback, at(l, 0x800262cc));
    store_word_at(c, at(l, FMV_RING_PENDING), 0);
    guest_leave_ra(c, 0x18, 0x10);
    return true;
}

/* --- the record heap and frame timer --------------------------------------------------------- */

static const HeapLayout *heap_of(NcStream s) {
#define STREAM_HEAP(low, high)                                                                     \
    {                                                                                              \
        .count = 0x20, .used = 0x24, .available = 0x28, .head = 0x6c,                              \
        .init = FMV_INIT_HEAP - (high), .resize = 0x80019f68 - (high),                             \
        .allocate = FMV_ALLOCATE - (high), .release = FMV_FREE - (high),                           \
        .find = FMV_FIND_ALLOCATION - (high), .size = 0x8001a3b8 - (high),                         \
        .fill = FMV_MEMSET - (high), .copy = FMV_MEMCPY - (high), .print = FMV_PRINTF - (high),    \
        .out_of_memory = FMV_OUT_OF_MEMORY - (low),                                                \
    }
    static const HeapLayout heaps[] = {
        [NC_STREAM1] = STREAM_HEAP(0, 0),
        [NC_STREAM2] = STREAM_HEAP(0x14, 0x28),
        [NC_STREAM3] = STREAM_HEAP(0x14, 0x28),
    };
#undef STREAM_HEAP
    return &heaps[s];
}

static const FrameTimerLayout stream_timer = {
    .frames = 0x38,
    .ticks = 0x30,
    .mark = 0x34,
    .elapsed = 0x5c,
    .scaled = 0x2c,
};

bool nc_stream_heap_warning(CPUState *c, NcStream s, NcStreamWarning warning) {
    const StreamLayout *l = &layouts[s];
    static const struct {
        u32 entry, message;
    } sites[] = {
        [NC_STREAM_WARN_CALLOC] = {0x80019e80, 0x80018034},
        [NC_STREAM_WARN_MALLOC] = {0x80019ea8, 0x80018060},
        [NC_STREAM_WARN_REALLOC] = {0x80019ed0, 0x8001808c},
        [NC_STREAM_WARN_FREE] = {0x80019ef8, 0x800180b8},
    };
    return heap_warning(c, at(l, sites[warning].entry), at(l, sites[warning].message),
                        at(l, FMV_PRINTF));
}

bool nc_stream_init_heap(CPUState *c, NcStream s) {
    return heap_init(c, heap_of(s));
}

bool nc_stream_resize(CPUState *c, NcStream s) {
    return heap_resize(c, heap_of(s));
}

bool nc_stream_allocate(CPUState *c, NcStream s) {
    return heap_allocate(c, heap_of(s));
}

bool nc_stream_free(CPUState *c, NcStream s) {
    return heap_release(c, heap_of(s));
}

bool nc_stream_find_allocation(CPUState *c, NcStream s) {
    return heap_find(c, heap_of(s));
}

bool nc_stream_allocation_size(CPUState *c, NcStream s) {
    return heap_size(c, heap_of(s));
}

bool nc_stream_count_vblank(CPUState *c, NcStream s) {
    (void)s;
    return frame_count_vblank(c, &stream_timer);
}

bool nc_stream_frame_timer(CPUState *c, NcStream s) {
    (void)s;
    return frame_timer(c, &stream_timer);
}

bool nc_stream_init_shared_record(CPUState *c, NcStream s) {
    (void)s;
    return init_shared_record(c, SETTINGS);
}
