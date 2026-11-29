/* STREAM1-3.EXE C library and the InitHeap BIOS stub (src/decomp/stream_libc.c).
 * Without arguments: rules checks of the native routines alone.
 * With the disc: every routine against the original instructions of each executable. */
#include "decomp/stream_libc.h"
#include "jump_context.h"
#include "port/disc.h"
#include "port/exe.h"
#include "sdk_formatter.h"
#include "sdk_putchar.h"
#include <stdio.h>

static unsigned stream; /* 0, 1 or 2 for STREAM1-3.EXE */

/* Each executable's entries. STREAM2 and STREAM3 share theirs. */
typedef struct {
    u32 upper, lower, put_char, print, copy, append, longjmp, init_heap;
    u32 char_class, column;
} StreamEntries;

static const StreamEntries entries[3] = {
    {0x8001ad90, 0x8001adc0, 0x8001ae40, 0x8001a704, 0x8001a654, 0x8001a5ac, 0x8001ba4c, 0x8002717c,
     0x8002718d, 0x8003abdc},
    {0x8001ad68, 0x8001ad98, 0x8001ae18, 0x8001a6dc, 0x8001a62c, 0x8001a584, 0x8001ba24, 0x80027154,
     0x80027165, 0x8003abb4},
    {0x8001ad68, 0x8001ad98, 0x8001ae18, 0x8001a6dc, 0x8001a62c, 0x8001a584, 0x8001ba24, 0x80027154,
     0x80027165, 0x8003abb4},
};

static bool upper(CPUState *c) {
    return nc_stream_change_case(c, stream, true);
}
static bool lower(CPUState *c) {
    return nc_stream_change_case(c, stream, false);
}
static bool put_char(CPUState *c) {
    return nc_stream_put_char(c, stream);
}
static bool format_output(CPUState *c) {
    return nc_stream_format_output(c, stream);
}
static bool append(CPUState *c) {
    return nc_stream_append_string(c, stream);
}

/* --- equivalence with the disc ----------------------------------------------------------- */

static bool check_case(void) {
    const StreamEntries *e = &entries[stream];
    for (unsigned byte = 0; byte < 256; byte++) {
        CPUState state = arguments(0xabcdef00 | byte, 0, 0, byte & 1 ? 15 : 4096);
        if (!compare(state, e->upper, upper, 0) || !compare(state, e->lower, lower, 0))
            return false;
    }
    for (int budget = 1; budget <= 16; budget++)
        for (unsigned byte = 'Z'; byte <= 'a'; byte += 'a' - 'Z') {
            CPUState state = arguments(0xabcdef00 | byte, 0, 0, budget);
            if (!compare(state, e->upper, upper, 0) || !compare(state, e->lower, lower, 0))
                return false;
        }
    /* Every combination of the two class bits on one character. */
    const u32 table_byte = e->char_class + '!';
    const u8 original = MEM_R8(table_byte);
    bool ok = true;
    for (unsigned flags = 0; flags < 4 && ok; flags++) {
        MEM_W8(table_byte, (u8)flags);
        CPUState state = arguments('!', 0, 0, 100);
        ok = compare(state, e->upper, upper, 0) && compare(state, e->lower, lower, 0);
    }
    MEM_W8(table_byte, original);
    return ok;
}

static bool check_copy(void) {
    const u32 base = 0x80060010, other = SCRATCH_BASE + 32;
    const u32 pairs[][2] = {{0, other},        {base, 0},         {0, 0},          {base, other},
                            {base + 3, other}, {other + 8, base}, {base, base + 1}};
    const char *sources[] = {"", "x", "xyzw"};
    for (unsigned i = 0; i < sizeof pairs / sizeof pairs[0]; i++)
        for (unsigned s = 0; s < sizeof sources / sizeof sources[0]; s++)
            for (int budget = 1; budget <= 60; budget += budget < 16 ? 1 : 2) {
                memcpy(nc_fast_ptr(base), "abcdefgh", 9);
                memset(nc_fast_ptr(other), 0x77, 16);
                strcpy((char *)nc_fast_ptr(other), sources[s]);
                if (!compare(arguments(pairs[i][0], pairs[i][1], 0, budget), entries[stream].copy,
                             nc_stream_copy_string, 0)) {
                    fprintf(stderr, "strcpy pair %u source %u budget %d\n", i, s, budget);
                    return false;
                }
            }
    return true;
}

static bool check_append(void) {
    const u32 base = 0x80060010, other = SCRATCH_BASE + 32;
    const u32 pairs[][2] = {
        {0, other},        {base, 0},         {base, base}, {base, base + 1}, {base + 3, other + 4},
        {base, other + 4}, {base + 3, other}, {base, other}};
    for (unsigned i = 0; i < sizeof pairs / sizeof pairs[0]; i++)
        for (int budget = 1; budget <= 140; budget += budget < 24 ? 1 : 3) {
            memcpy(nc_fast_ptr(base), "abc", 4);
            memcpy(nc_fast_ptr(other), "xyzw", 5);
            if (!compare(arguments(pairs[i][0], pairs[i][1], 0, budget), entries[stream].append,
                         append, 0)) {
                fprintf(stderr, "strcat pair %u budget %d\n", i, budget);
                return false;
            }
        }
    return true;
}

/* InitHeap selects BIOS A0:39 in its tail jump's delay slot. */
static bool check_init_heap(void) {
    const int budgets[] = {1, 2, 3, 4, 4096};
    for (unsigned i = 0; i < sizeof budgets / sizeof budgets[0]; i++) {
        CPUState state = arguments(0x80062000, 0x1000, 3, budgets[i]);
        if (!compare(state, entries[stream].init_heap, nc_stream_bios_init_heap, 0) ||
            nc_cpu.r[10] != 0xa0 || nc_cpu.r[9] != 0x39 || nc_cpu.r[4] != state.r[4] ||
            nc_cpu.r[5] != state.r[5] || nc_cpu.r[31] != state.r[31])
            return false;
    }
    return true;
}

/* --- rules (no disc) --------------------------------------------------------------------- */

static bool rules_case(void) {
    bool ok = true;
    for (stream = 0; ok && stream < 3; stream++) {
        const u32 table = entries[stream].char_class;
        for (unsigned byte = 0; byte < 256; byte++)
            MEM_W8(table + byte, byte >= 'A' && byte <= 'Z'   ? 1
                                 : byte >= 'a' && byte <= 'z' ? 2
                                                              : 0);
        nc_cpu = arguments(0x1261, 0, 0, 100);
        ok = upper(&nc_cpu) && nc_cpu.r[3] == 0x1241 && nc_cpu.r[2] == 'A';
        nc_cpu = arguments('Z', 0, 0, 100);
        ok = ok && lower(&nc_cpu) && nc_cpu.r[3] == 'z' && nc_cpu.r[2] == 'z';
        nc_cpu = arguments('5', 0, 0, 100);
        ok = ok && upper(&nc_cpu) && nc_cpu.r[2] == '5' && nc_cpu.budget == 87;
        nc_cpu = arguments('a', 0, 0, 0);
        ok = ok && !upper(&nc_cpu) && nc_cpu.r[3] != 'a';
        memset(nc_fast_ptr(table), 0, 256);
    }
    return ok;
}

static bool rules_copy(void) {
    const u32 destination = 0x80060010, source = 0x80060100;
    strcpy((char *)nc_fast_ptr(source), "stream");
    memset(nc_fast_ptr(destination), 0x55, 16);
    nc_cpu = arguments(destination, source, 0, 4096);
    bool ok = nc_stream_copy_string(&nc_cpu) && nc_cpu.r[2] == destination &&
              !strcmp((char *)nc_fast_ptr(destination), "stream") &&
              MEM_R8(destination + 7) == 0x55 && nc_cpu.r[4] == destination + 7 &&
              nc_cpu.r[5] == source + 7;
    /* Null arguments return zero; a short budget declines. */
    nc_cpu = arguments(0, source, 0, 4096);
    ok = ok && nc_stream_copy_string(&nc_cpu) && nc_cpu.r[2] == 0 && nc_cpu.budget == 4092;
    nc_cpu = arguments(destination, 0, 0, 4096);
    ok = ok && nc_stream_copy_string(&nc_cpu) && nc_cpu.r[2] == 0 && nc_cpu.budget == 4090;
    nc_cpu = arguments(destination, source, 0, 0);
    return ok && !nc_stream_copy_string(&nc_cpu) && nc_cpu.r[2] == 0x468b7u * 2;
}

static bool rules_init_heap(void) {
    nc_cpu = arguments(1, 2, 3, 0);
    return !nc_stream_bios_init_heap(&nc_cpu) && nc_cpu.r[9] == 0x468b7u * 9 &&
           nc_cpu.r[10] == 0x468b7u * 10;
}

#define CHECK(call) (call || (fprintf(stderr, "STREAM%u failed: %s\n", stream + 1, #call), false))

static bool check_stream(void) {
    const StreamEntries *e = &entries[stream];
    bool pass = CHECK(check_case());
    pass = pass && CHECK(check_copy());
    pass = pass && CHECK(check_append());
    pass = pass && CHECK(check_init_heap());
    pass = pass && CHECK(check_sdk_putchar(e->put_char, put_char, e->column));
    pass = pass && CHECK(check_format_output(e->print, e->put_char, format_output));
    pass = pass && CHECK(check_restore_jump_context(e->longjmp, nc_stream_longjmp));
    return pass;
}

int main(int argc, char **argv) {
    if (argc == 1) {
        bool pass = rules_case() && rules_copy() && rules_init_heap();
        if (!pass)
            fprintf(stderr, "stream_libc rules failed\n");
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
