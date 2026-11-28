/* STREAM1-3.EXE libgpu routines and SpuSetCommonAttr (src/decomp/stream_gpu.c).
 * Without arguments: rules checks of the native routines alone.
 * With the disc: every routine against the original instructions of each executable. */
#include "decomp/stream_gpu.h"
#include "port/disc.h"
#include "port/exe.h"
#include "port/savestate.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned stream; /* 0, 1 or 2 for STREAM1-3.EXE */

/* The executable's address for a CREDITS.EXE address used by the shared libgpu checks
 * (tests/sdk_gpu_sys.h).
 * Inside each libgpu region STREAM1 and STREAM2/3 differ from CREDITS.EXE by a constant;
 * the rest are listed. */
static u32 stream_address(u32 address) {
    static const struct {
        u32 start, end;
        s32 delta[2];
    } regions[] = {
        {0x80018300, 0x80018700, {0x28, 0x14}},       /* libgpu diagnostics */
        {0x8001b414, 0x8001ed00, {0xc68, 0xc40}},     /* libgpu code */
        {0x80024500, 0x80024680, {0x3e18, 0x3df0}},   /* libgpu data */
        {0x80024cec, 0x80024d40, {0x15ef4, 0x15ecc}}, /* clear-rectangle packet */
        {0x80027488, 0x800274a0, {0x15dbc, 0x15d94}}, /* last command and the command queue */
    };
    static const u32 others[][3] = {
        {0x8001935c, 0x80027174, 0x8002714c}, /* jr ra; nop */
        {0x80019928, 0x8001a54c, 0x8001a524}, /* memcpy */
        {0x80019a60, 0x8001a6c8, 0x8001a6a0}, /* printf */
        {0x8001a454, 0x8001b0bc, 0x8001b094}, /* VSync */
        {0x8001a698, 0x8001b300, 0x8001b2d8}, /* ResetCallback */
        {0x8001a6f8, 0x8001b360, 0x8001b338}, /* DMACallback */
        {0x8001a814, 0x8001b47c, 0x8001b454}, /* SetIntrMask */
        {0x80023400, 0x80027218, 0x800271f0}, /* VSync counters */
        {0x80023404, 0x8002721c, 0x800271f4},
        {0x800244a0, 0x800282b8, 0x80028290}, /* interrupt driver tables */
        {0x800244a8, 0x800282c0, 0x80028298},
        {0x800244d4, 0x800282ec, 0x800282c4},
    };
    const unsigned column = stream ? 1 : 0;
    for (unsigned i = 0; i < sizeof regions / sizeof regions[0]; i++)
        if (address >= regions[i].start && address < regions[i].end)
            return address + (u32)regions[i].delta[column];
    for (unsigned i = 0; i < sizeof others / sizeof others[0]; i++)
        if (address == others[i][0])
            return others[i][1 + column];
    return address; /* scratch RAM and arbitrary values */
}

/* The shared checks call one routine per name; route it to the selected executable. */
#define STREAM_ROUTINE(name)                                                                       \
    static bool stream_##name(CPUState *c) {                                                       \
        return nc_stream_##name(c, stream);                                                        \
    }
STREAM_ROUTINE(clear_otag)
STREAM_ROUTINE(clear_otag_reverse)
STREAM_ROUTINE(set_display_mask)
STREAM_ROUTINE(set_graph_queue)
STREAM_ROUTINE(move_image)
STREAM_ROUTINE(set_spu_common_attributes)

#define GA(address) stream_address(address)
#define GPU_NATIVE(name) stream_##name
#include "sdk_gpu_sys.h"
#include "spu_common_attr.h"

static bool (*const routines[])(CPUState *) = {
    stream_clear_otag,      stream_clear_otag_reverse, stream_set_display_mask,
    stream_set_graph_queue, stream_move_image,         stream_set_spu_common_attributes,
};

/* Every routine leaves the machine untouched when the budget cannot reach its first call
 * or the end of its first straight-line run. */
static bool check_declines(void) {
    const int thresholds[] = {12, 12, 13, 11 * NC_INSN_CYCLES + 2 * NC_LOAD_CYCLES, 12, 2};
    bool ok = true;
    for (stream = 0; ok && stream < 3; stream++)
        for (unsigned i = 0; ok && i < sizeof routines / sizeof routines[0]; i++)
            for (int budget = -1; ok && budget <= thresholds[i]; budget++) {
                StateIO before = {0}, after = {0};
                nc_cpu = arguments(0x80060000, 0x80060100, 0x80060200, budget);
                cpu_serialize(&before);
                ok = !routines[i](&nc_cpu);
                cpu_serialize(&after);
                ok = ok && !before.error && !after.error && before.len == after.len &&
                     !memcmp(before.buf, after.buf, before.len);
                free(before.buf);
                free(after.buf);
                if (!ok)
                    fprintf(stderr, "STREAM%u routine %u ran with budget %d\n", stream + 1, i,
                            budget);
            }
    return ok;
}

/* Without a disc RAM is zero: diagnostics are off and the driver table is null, so only
 * the leaf paths can run. ClearOTag links every tag to the next one and ends the table
 * with the executable's terminator. */
static bool rules_clear_otag(void) {
    bool ok = true;
    for (stream = 0; ok && stream < 3; stream++) {
        const u32 table = 0x80062000, count = 5, last = table + 4 * (count - 1);
        memset(nc_fast_ptr(table), 0xcc, 4 * (count + 1));
        nc_cpu = arguments(table, count, 3, 4096);
        ok = stream_clear_otag(&nc_cpu) && nc_cpu.r[2] == last &&
             MEM_R32(last) == (GA(0x80024614) & 0xffffff) && MEM_R32(last + 4) == 0xcccccccc &&
             nc_cpu.r[29] == 0x801fef00 && nc_cpu.r[31] == 0x80010000;
        for (u32 tag = table; ok && tag < last; tag += 4)
            ok = MEM_R32(tag) == ((tag + 4) & 0xffffff);
    }
    return ok;
}

/* Direct master volumes and the CD and external input volumes land in the SPU registers;
 * CD reverb and mix set or clear their SPUCNT bits. */
static bool rules_spu_common_attributes(void) {
    const u32 attr = 0x80061000, regs = 0x80063000;
    const u32 pointers[] = {0x8003a5f4, 0x8003a5cc, 0x8003a5cc};
    bool ok = true;
    for (stream = 0; ok && stream < 3; stream++) {
        memset(nc_fast_ptr(regs), 0, 0x200);
        MEM_W16(regs + 0x1aa, 0x8001);
        MEM_W32(pointers[stream], regs);
        MEM_W32(attr, 0x1 | 0x2 | 0x40 | 0x80 | 0x100 | 0x200);
        MEM_W16(attr + 4, 0x9234);
        MEM_W16(attr + 6, 0x0456);
        MEM_W16(attr + 16, 0x1111);
        MEM_W16(attr + 18, 0x2222);
        MEM_W32(attr + 20, 1); /* CD reverb on */
        MEM_W32(attr + 24, 0); /* CD mix off */
        nc_cpu = arguments(attr, 2, 3, 4096);
        ok = stream_set_spu_common_attributes(&nc_cpu) && MEM_R16(regs + 0x180) == 0x1234 &&
             MEM_R16(regs + 0x182) == 0x0456 && MEM_R16(regs + 0x1b0) == 0x1111 &&
             MEM_R16(regs + 0x1b2) == 0x2222 && MEM_R16(regs + 0x1aa) == 0x8004 &&
             nc_cpu.r[29] == 0x801fef00;
        MEM_W32(pointers[stream], 0);
    }
    return ok;
}

#define CHECK(call) (call || (fprintf(stderr, "STREAM%u failed: %s\n", stream + 1, #call), false))

static bool check_stream(void) {
    const u32 spu_entries[] = {0x800221dc, 0x800221b4, 0x800221b4};
    const u32 spu_registers[] = {0x8003a5f4, 0x8003a5cc, 0x8003a5cc};
    bool pass = CHECK(check_clear_otag());
    pass = pass && CHECK(check_clear_otag_reverse());
    pass = pass && CHECK(check_display_mask());
    pass = pass && CHECK(check_set_graph_queue());
    pass = pass && CHECK(check_move_image());
    pass = pass && CHECK(check_spu_common_attributes(spu_entries[stream], spu_registers[stream],
                                                     stream_set_spu_common_attributes));
    return pass;
}

int main(int argc, char **argv) {
    if (argc == 1) {
        bool pass = check_declines() && rules_clear_otag() && rules_spu_common_attributes();
        if (!pass)
            fprintf(stderr, "stream_gpu rules failed\n");
        return pass ? 0 : 1;
    }
    if (argc != 2)
        return 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    if (!disc_open(argv[1]))
        return 1;
    const char *paths[] = {"cdrom:\\STREAM1.EXE;1", "cdrom:\\STREAM2.EXE;1",
                           "cdrom:\\STREAM3.EXE;1"};
    bool pass = true;
    for (stream = 0; pass && stream < 3; stream++) {
        ExecInfo exe;
        pass = exe_load(paths[stream], &exe) && check_stream();
    }
    disc_close();
    return pass ? 0 : 1;
}
