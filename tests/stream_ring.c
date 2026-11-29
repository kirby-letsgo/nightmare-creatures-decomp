/* The Psy-Q streaming ring in STREAM1-3.EXE (src/decomp/stream_ring.c) against the disc
 * instructions. The libcd callees are replaced by recorders, the CD and DMA register pointers
 * point into RAM, and sector images come from the emulation buffer (mem2mem, the disc's own)
 * or from a DMA stub that copies a prepared sector, so every branch of StCdInterrupt runs on
 * chosen sector states. */
#include "decomp/stream_ring.h"
#include "jump_context.h"
#include "port/disc.h"
#include "port/exe.h"
#include "test_clock.h"

#include <stdio.h>

enum {
    RECORDER = 0x80070000, /* records t7 (callee tag) and a0-a3 at t9, returns t8 */
    TAGS = 0x80070100,     /* 2-word stubs: j RECORDER; li t7, tag */
    DMA_STUB = 0x80070200, /* records a1/a3 at t9 and copies a3 words from t4 to a1 */
    TRACE = 0x80071000,
    REGS = 0x80072000, /* CD and DMA registers, in RAM */
    RING = 0x80080000,
    EMULATION = 0x800a0000,
    SECTORS = 0x800b0000, /* sector images the DMA stub copies */
    SLOTS = 8,
};

enum {
    TAG_CONTROL = 1,
    TAG_DATA_CB,
    TAG_READY_CB,
    TAG_POS_TO_INT,
    TAG_INT_TO_POS,
    TAG_MEM2MEM,
    TAG_DMA,
    TAG_FUNC1,
    TAG_FUNC2
};

static const StreamRingLayout *layout;

#define WRAP(name)                                                                                 \
    static bool name##_w(CPUState *c) {                                                            \
        return nc_stream_##name(c, layout);                                                        \
    }
WRAP(set_ring)
WRAP(clear_ring)
WRAP(read2)
WRAP(get_backloc)
WRAP(set_stream)
WRAP(free_ring)
WRAP(init_ring_status)
WRAP(get_next)
WRAP(set_mask)
WRAP(cd_interrupt)
#undef WRAP

static const struct {
    const char *name;
    bool (*routine)(CPUState *);
    int threshold; /* the largest budget the routine declines */
} routines[] = {
    {"StSetRing", set_ring_w, 0},
    {"StClearRing", clear_ring_w, 0},
    {"CdRead2", read2_w, 0},
    {"StGetBackloc", get_backloc_w, 0},
    {"StSetStream", set_stream_w, 0},
    {"StFreeRing", free_ring_w, 0},
    {"init_ring_status", init_ring_status_w, 0},
    {"StGetNext", get_next_w, 0},
    {"StSetMask", set_mask_w, 0},
    {"StCdInterrupt", cd_interrupt_w, 0},
};

static bool declines(bool (*routine)(CPUState *), int threshold) {
    for (int budget = -1; budget <= threshold; budget++) {
        StateIO before = {0}, after = {0};
        nc_cpu = arguments(RING + 0x200, 3, 4, budget);
        cpu_serialize(&before);
        bool ok = !routine(&nc_cpu);
        cpu_serialize(&after);
        ok = ok && !before.error && !after.error && before.len == after.len &&
             !memcmp(before.buf, after.buf, before.len);
        free(before.buf);
        free(after.buf);
        if (!ok)
            return false;
    }
    return true;
}

static u16 slot_state(unsigned slot) {
    return MEM_R16(RING + 32 * slot);
}

/* Without the disc: declines, plus the leaf routines' results on a small ring. */
static bool check_rules(void) {
    bool ok = true;
    const StreamRingLayout *layouts[] = {&nc_stream1_ring, &nc_stream23_ring};
    for (unsigned j = 0; j < 2; j++) {
        layout = layouts[j];
        for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++)
            if (!declines(routines[i].routine, routines[i].threshold)) {
                fprintf(stderr, "%s ran or changed state while declining\n", routines[i].name);
                ok = false;
            }
        MEM_W32(layout->ring_base, RING);
        MEM_W32(layout->ring_size, SLOTS);
        for (unsigned s = 0; s < SLOTS; s++)
            MEM_W32(RING + 32 * s, 0x10001);
        nc_cpu = arguments(2, 3, 0, 4096);
        ok = ok && nc_stream_init_ring_status(&nc_cpu, layout) && MEM_R32(RING + 32) == 0x10001 &&
             MEM_R32(RING + 64) == 0 && MEM_R32(RING + 96) == 0 && MEM_R32(RING + 128) == 0 &&
             MEM_R32(RING + 160) == 0x10001;
        /* StGetNext hands out a ready frame at the read index. */
        MEM_W32(layout->read_index, 2);
        MEM_W32(RING + 64, 2);
        MEM_W32(RING + 68, 0x30000); /* three sectors */
        nc_cpu = arguments(TRACE, TRACE + 4, 0, 4096);
        ok = ok && nc_stream_get_next(&nc_cpu, layout) && nc_cpu.r[2] == 0 && slot_state(2) == 4 &&
             MEM_R32(TRACE) == RING + 32 * SLOTS + 2 * 2016 && MEM_R32(TRACE + 4) == RING + 64;
        /* StFreeRing releases its sectors. */
        nc_cpu = arguments(RING + 32 * SLOTS + 2 * 2016, 0, 0, 4096);
        ok = ok && nc_stream_free_ring(&nc_cpu, layout) && nc_cpu.r[2] == 0 && slot_state(2) == 0 &&
             slot_state(3) == 0 && slot_state(4) == 0 && MEM_R32(layout->read_index) == 5;
        nc_cpu = arguments(7, 8, 9, 4096);
        ok = ok && nc_stream_set_mask(&nc_cpu, layout) && MEM_R32(layout->mask_mode) == 7 &&
             MEM_R32(layout->start_frame) == 8 && MEM_R32(layout->end_frame) == 9;
    }
    return ok;
}

static void install_stubs(void) {
    const StreamRingLayout *l = layout;
    static const u32 recorder[] = {0xaf2f0000, 0xaf240004, 0xaf250008, 0xaf26000c,
                                   0xaf270010, 0x27390014, 0x03e00008, 0x03001021};
    static const u32 dma[] = {0xaf250000, 0xaf270004, 0x27390008, 0x01804821, 0x00a05021,
                              0x00e05821, 0x8d220000, 0x25290004, 0xad420000, 0x256bffff,
                              0x1560fffb, 0x254a0004, 0x01206021, 0x03e00008, 0x00000000};
    for (unsigned i = 0; i < sizeof recorder / sizeof recorder[0]; i++)
        MEM_W32(RECORDER + 4 * i, recorder[i]);
    for (unsigned i = 0; i < sizeof dma / sizeof dma[0]; i++)
        MEM_W32(DMA_STUB + 4 * i, dma[i]);
    for (u32 tag = 1; tag <= TAG_FUNC2; tag++) {
        MEM_W32(TAGS + 8 * tag, 0x08000000 | ((RECORDER >> 2) & 0x03ffffff));
        MEM_W32(TAGS + 8 * tag + 4, 0x240f0000 | tag);
    }
    const struct {
        u32 entry;
        u32 tag;
    } calls[] = {
        {l->control, TAG_CONTROL},         {l->data_callback, TAG_DATA_CB},
        {l->ready_callback, TAG_READY_CB}, {l->pos_to_int, TAG_POS_TO_INT},
        {l->int_to_pos, TAG_INT_TO_POS},
    };
    for (unsigned i = 0; i < sizeof calls / sizeof calls[0]; i++) {
        MEM_W32(calls[i].entry, 0x08000000 | (((TAGS + 8 * calls[i].tag) >> 2) & 0x03ffffff));
        MEM_W32(calls[i].entry + 4, 0);
    }
    MEM_W32(l->dma_execute, 0x08000000 | ((DMA_STUB >> 2) & 0x03ffffff));
    MEM_W32(l->dma_execute + 4, 0);
    /* CdReady: result bytes from t5/t6, v0 from t8. */
    MEM_W32(l->ready, 0xa0ad0000);
    MEM_W32(l->ready + 4, 0xa0ae0001);
    MEM_W32(l->ready + 8, 0x03e00008);
    MEM_W32(l->ready + 12, 0x03001021);
    MEM_W32(l->cd_index, REGS);
    MEM_W32(l->cd_request, REGS + 3);
    MEM_W32(l->cd_data, REGS + 2);
    MEM_W32(l->com_delay, REGS + 8);
    MEM_W32(l->cd_delay, REGS + 12);
    MEM_W32(l->busy_register, REGS + 16);
    MEM_W32(l->dma_control, REGS + 20);
}

static CPUState stub_state(u32 a0, u32 a1, u32 a2, int budget) {
    CPUState state = arguments(a0, a1, a2, budget);
    state.r[25] = TRACE;
    memset(nc_fast_ptr(TRACE), 0, 0x200);
    return state;
}

static u32 entry_of(unsigned routine) {
    const StreamRingLayout *l = layout;
    const u32 entries[] = {l->set_ring,  l->clear_ring, l->read2,    l->get_backloc, l->set_stream,
                           l->free_ring, l->init_ring,  l->get_next, l->set_mask,    l->interrupt};
    return entries[routine];
}

enum {
    SET_RING,
    CLEAR_RING,
    READ2,
    GET_BACKLOC,
    SET_STREAM,
    FREE_RING,
    INIT_RING,
    GET_NEXT,
    SET_MASK,
    INTERRUPT
};

/* Every budget from 1 to past the routine's own instructions, each from the same machine, then
 * the case's own budget (whose result later checks read). */
static bool check(const char *what, unsigned routine, CPUState state) {
    static StateIO base;
    save_clock(&base);
    bool ok = true;
    const int last = routine == INTERRUPT ? 260 : 100;
    for (int budget = 1; ok && budget <= last; budget++) {
        CPUState low = state;
        low.budget = budget;
        ok = restore_clock(&base) && compare(low, entry_of(routine), routines[routine].routine,
                                             routines[routine].threshold);
    }
    ok = ok && restore_clock(&base) &&
         compare(state, entry_of(routine), routines[routine].routine, routines[routine].threshold);
    if (!ok)
        fprintf(stderr, "%s: %s differs from the disc\n", routines[routine].name, what);
    return ok;
}

static bool check_setup_routines(void) {
    const StreamRingLayout *l = layout;
    bool ok = true;
    for (unsigned s = 0; s < SLOTS; s++)
        MEM_W32(RING + 32 * s, 0x30003);
    ok &= check("ring", SET_RING, stub_state(RING, SLOTS, 0, 4096));
    ok &= MEM_R32(l->ring_base) == RING && MEM_R32(l->ring_size) == SLOTS && slot_state(5) == 0;
    ok &= check("clear", CLEAR_RING, stub_state(0, 0, 0, 13));
    const u32 modes[] = {0x80, 0x1a0, 0x180};
    for (unsigned i = 0; i < 3; i++) {
        ok &= check("mode", READ2, stub_state(modes[i], 0, 0, i ? 4096 : 9));
        ok &= MEM_R32(TRACE) == TAG_CONTROL && MEM_R32(TRACE + 4) == 14;
    }
    ok &= MEM_R32(l->read2_mode) == 1 && MEM_R32(TRACE + 40) == TAG_READY_CB &&
          MEM_R32(TRACE + 44) == l->ready_handler && MEM_R32(TRACE + 64) == 0x1b;
    for (u32 busy = 0; busy < 2; busy++) {
        MEM_W32(l->read2_mode, busy);
        MEM_W32(l->last_frame, 77);
        CPUState state = stub_state(TRACE + 0x100, 0, 0, busy ? 4096 : 12);
        state.r[24] = 1234;
        ok &= check("backloc", GET_BACKLOC, state);
        ok &= nc_cpu.r[2] == (busy ? UINT32_MAX : 77);
    }
    CPUState stream = stub_state(3, 10, 20, 4096);
    stream.r[7] = TAGS + 8 * TAG_FUNC1;
    MEM_W32(stream.r[29] + 0x10, TAGS + 8 * TAG_FUNC2);
    ok &= check("stream", SET_STREAM, stream);
    ok &= MEM_R32(l->rgb24) == 1 && MEM_R32(l->func2) == TAGS + 8 * TAG_FUNC2 &&
          MEM_R32(l->mask_mode) == 1 && MEM_R32(l->start_frame) == 10;
    ok &= check("mask", SET_MASK, stub_state(1, 2, 3, 3));
    /* init_ring_status, StGetNext and StFreeRing on several ring states. */
    MEM_W32(l->ring_base, RING);
    MEM_W32(l->ring_size, SLOTS);
    ok &= check("init none", INIT_RING, stub_state(3, 0, 0, 4096));
    ok &= check("init", INIT_RING, stub_state(1, 4, 0, 6));
    const struct {
        u32 read, state0, state_read, end;
    } next[] = {
        {3, 0, 2, 0}, {3, 0, 1, 0}, {5, 2, 1, 0}, {5, 2, 1, 9}, {6, 0, 0, 0}, {1, 1, 4, 0},
    };
    for (unsigned i = 0; i < sizeof next / sizeof next[0]; i++) {
        MEM_W16(RING, next[i].state0);
        MEM_W16(RING + 32 * next[i].read, next[i].state_read);
        MEM_W32(l->read_index, next[i].read);
        MEM_W32(l->end_frame, next[i].end);
        ok &=
            check("next", GET_NEXT, stub_state(TRACE + 0x100, TRACE + 0x104, 0, i & 1 ? 4096 : 5));
    }
    const struct {
        u32 slot;
        u16 state, count;
    } frees[] = {
        {2, 4, 3}, {2, 3, 3}, {0, 4, 0}, {4, 4, 0xffff}, {1, 4, 6},
    };
    for (unsigned i = 0; i < sizeof frees / sizeof frees[0]; i++) {
        for (unsigned s = 0; s < SLOTS; s++)
            MEM_W32(RING + 32 * s, 0x10003);
        MEM_W16(RING + 32 * frees[i].slot, frees[i].state);
        MEM_W16(RING + 32 * frees[i].slot + 6, frees[i].count);
        u32 data = RING + 32 * SLOTS + 2016 * frees[i].slot;
        ok &= check("free", FREE_RING, stub_state(data, 0, 0, i & 1 ? 4096 : 30));
    }
    return ok;
}

/* A stream sector image: STR header (id, channel, sector in frame, sectors, frame) + data. */
static void make_sector(u32 at, u16 id, u32 channel, u16 index, u16 count, u16 frame) {
    MEM_W16(at, id);
    MEM_W16(at + 2, (u16)(channel << 10 | 1));
    MEM_W16(at + 4, index);
    MEM_W16(at + 6, count);
    MEM_W32(at + 8, frame);
    for (u32 i = 12; i < 2048; i += 4)
        MEM_W32(at + i, 0x1000000u * index + i);
}

typedef struct {
    const char *name;
    u32 status; /* expected interrupt status afterwards (UINT32_MAX: unchanged) */
    bool emulate, rgb24, busy, read2;
    u32 ready, result;                 /* CdReady's return value and first result byte */
    u32 write, slot_state, head_state; /* write index, its slot's and slot 0's state */
    u32 mask, start, end, channel;     /* mask mode, start/end frames, channel */
    u32 frame_sector, frame_no, func2;
    u16 id, sector_channel, index, count, frame;
    bool ended;
    int budget;
} InterruptCase;

static bool check_interrupt(void) {
    const StreamRingLayout *l = layout;
    const InterruptCase cases[] = {
        {"ended", UINT32_MAX, .ended = true},
        {"busy", 1, .rgb24 = true, .busy = true},
        {"busy emulated", 1, .emulate = true, .rgb24 = true, .busy = true},
        {"disk error", UINT32_MAX, .ready = 5},
        {"result error", 3, .ready = 1, .result = 4},
        {"ring full", 4, .emulate = true, .ready = 1, .slot_state = 1},
        {"ring full dma", 4, .ready = 1, .slot_state = 3, .budget = 40},
        {"first sector", 10, .emulate = true, .ready = 1, .count = 3, .frame = 5, .id = 0x160},
        {"middle sector", 10, .emulate = true, .ready = 1, .index = 1, .count = 3, .frame = 5,
         .frame_sector = 1, .frame_no = 5, .id = 0x160, .write = 1},
        {"last sector", 10, .emulate = true, .ready = 1, .index = 2, .count = 3, .frame = 5,
         .frame_sector = 2, .frame_no = 5, .id = 0x160, .write = 2, .rgb24 = true},
        {"other channel", 5, .emulate = true, .ready = 1, .count = 3, .frame = 5, .id = 0x160,
         .sector_channel = 1},
        {"not a stream", 5, .ready = 1, .count = 3, .frame = 5, .id = 0x161, .budget = 100},
        {"other channel dma", 5, .ready = 1, .count = 3, .id = 0x160, .channel = 2},
        {"out of order", 6, .emulate = true, .ready = 1, .index = 1, .count = 3, .frame = 5,
         .frame_sector = 2, .frame_no = 5, .id = 0x160, .write = 3},
        {"other frame", 6, .ready = 1, .index = 1, .count = 3, .frame = 5, .frame_sector = 1,
         .frame_no = 4, .id = 0x160, .write = 3},
        {"new frame mid", 10, .ready = 1, .index = 1, .count = 3, .frame = 5, .frame_sector = 1,
         .id = 0x160, .write = 3},
        {"past end", 7, .emulate = true, .ready = 1, .count = 3, .frame = 5, .end = 3, .id = 0x160,
         .func2 = 1},
        {"past end quiet", 7, .ready = 1, .count = 3, .frame = 5, .end = 5, .id = 0x160},
        {"before end", 10, .ready = 1, .count = 3, .frame = 5, .end = 6, .id = 0x160},
        {"no room", 8, .emulate = true, .ready = 1, .count = 3, .frame = 5, .write = 6, .id = 0x160,
         .func2 = 1},
        {"no room quiet", 8, .ready = 1, .count = 3, .frame = 5, .write = 6, .id = 0x160},
        {"no room head busy", 9, .emulate = true, .ready = 1, .count = 3, .frame = 5, .write = 6,
         .end = 10, .head_state = 3, .id = 0x160},
        {"no room head busy dma", 9, .ready = 1, .count = 3, .frame = 5, .write = 6, .end = 10,
         .head_state = 3, .id = 0x160},
        {"wrap", 10, .emulate = true, .ready = 1, .count = 3, .frame = 5, .write = 6, .end = 10,
         .id = 0x160},
        {"wrap dma", 10, .ready = 1, .count = 2, .frame = 5, .write = 7, .end = 10, .id = 0x160,
         .rgb24 = true},
        {"before start", UINT32_MAX, .emulate = true, .ready = 1, .count = 3, .frame = 5, .mask = 1,
         .start = 7, .id = 0x160},
        {"before start dma", UINT32_MAX, .ready = 1, .count = 3, .frame = 5, .mask = 1, .start = 7,
         .id = 0x160},
        {"at start", 10, .ready = 1, .count = 3, .frame = 7, .mask = 1, .start = 7, .id = 0x160},
        {"no start", 10, .ready = 1, .count = 3, .frame = 7, .mask = 1, .id = 0x160},
        {"dma first", 10, .ready = 1, .count = 3, .frame = 5, .id = 0x160, .budget = 60},
        {"dma middle 24-bit", 10, .ready = 1, .index = 1, .count = 3, .frame = 5, .frame_sector = 1,
         .frame_no = 5, .id = 0x160, .rgb24 = true, .write = 1},
        {"dma last", 10, .ready = 1, .index = 2, .count = 3, .frame = 5, .frame_sector = 2,
         .frame_no = 5, .id = 0x160, .write = 2, .budget = 150},
        {"dma last 24-bit", 10, .ready = 1, .index = 1, .count = 2, .frame = 5, .frame_sector = 1,
         .frame_no = 5, .id = 0x160, .rgb24 = true, .write = 4},
        {"read2 header", 10, .ready = 1, .count = 3, .frame = 5, .id = 0x160, .read2 = true},
        {"single sector", 10, .emulate = true, .ready = 1, .count = 1, .frame = 9, .id = 0x160,
         .write = 5},
    };
    bool ok = true;
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        const InterruptCase *k = &cases[i];
        memset(nc_fast_ptr(RING), 0, 32 * SLOTS + 2016 * SLOTS);
        memset(nc_fast_ptr(REGS), 0, 32);
        MEM_W32(l->ring_base, RING);
        MEM_W32(l->ring_size, SLOTS);
        MEM_W32(l->end_flag, k->ended);
        MEM_W32(l->rgb24, k->rgb24);
        MEM_W32(REGS + 16, k->busy ? 0x01000200 : 0x200);
        MEM_W32(l->emulate, k->emulate ? EMULATION : 0);
        MEM_W32(l->emulated, 2);
        MEM_W32(l->status, 0xee);
        MEM_W32(l->busy_flag, 0);
        MEM_W32(l->write_index, k->write);
        MEM_W32(l->ready_index, k->write);
        MEM_W32(l->read_index, 0);
        MEM_W16(RING + 32 * k->write, k->slot_state);
        if (k->write)
            MEM_W16(RING, k->head_state);
        MEM_W32(l->mask_mode, k->mask);
        MEM_W32(l->start_frame, k->start);
        MEM_W32(l->end_frame, k->end);
        MEM_W32(l->channel, k->channel);
        MEM_W32(l->next_channel, 3);
        MEM_W16(l->frame_sector, k->frame_sector);
        MEM_W32(l->frame_no, k->frame_no);
        MEM_W32(l->func1, TAGS + 8 * TAG_FUNC1);
        MEM_W32(l->func2, k->func2 ? TAGS + 8 * TAG_FUNC2 : 0);
        MEM_W32(l->read2_mode, k->read2);
        MEM_W8(REGS + 2, 0x42);
        make_sector(EMULATION + 2 * 2048, k->id, k->sector_channel, k->index, k->count, k->frame);
        make_sector(SECTORS, k->id, k->sector_channel, k->index, k->count, k->frame);
        CPUState state = stub_state(0, 0, 0, k->budget ? k->budget : 4096);
        state.r[24] = k->ready;
        state.r[13] = k->result;
        state.r[14] = 0x20;
        state.r[12] = SECTORS;
        bool same = check(k->name, INTERRUPT, state);
        u32 status = MEM_R32(l->status);
        if (same && status != (k->status == UINT32_MAX ? 0xee : k->status)) {
            fprintf(stderr, "StCdInterrupt: %s ended with status %u\n", k->name, status);
            same = false;
        }
        ok &= same;
    }
    return ok;
}

static bool check_module(const char *exe, const StreamRingLayout *l) {
    ExecInfo info;
    if (!exe_load(exe, &info)) {
        fprintf(stderr, "cannot load %s\n", exe);
        return false;
    }
    nc_set_module(NC_MOD_NONE);
    layout = l;
    install_stubs();
    bool ok = check_setup_routines();
    ok &= check_interrupt();
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++)
        ok &= declines(routines[i].routine, routines[i].threshold);
    if (!ok)
        fprintf(stderr, "%s failed\n", exe);
    return ok;
}

int main(int argc, char **argv) {
    if (argc == 1)
        return check_rules() ? 0 : 1;
    if (argc != 2)
        return 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    if (!disc_open(argv[1]))
        return 1;
    bool pass = check_module("cdrom:\\STREAM1.EXE;1", &nc_stream1_ring);
    pass &= check_module("cdrom:\\STREAM2.EXE;1", &nc_stream23_ring);
    pass &= check_module("cdrom:\\STREAM3.EXE;1", &nc_stream23_ring);
    printf("stream_ring: %s\n", pass ? "ok" : "FAILED");
    return pass ? 0 : 1;
}
