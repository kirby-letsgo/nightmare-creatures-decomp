/* PSX2.EXE C library, BIOS stubs and memory card library (src/decomp/psx2_libc.c).
 * Without arguments: rules checks of the native routines alone.
 * With the disc: every routine against the original instructions. */
#include "decomp/psx2_libc.h"
#include "decomp/launcher.h"
#include "jump_context.h"
#include "port/bios.h"
#include "port/disc.h"
#include "port/exe.h"
#include "sdk_formatter.h"
#include "sdk_putchar.h"
#include <stdio.h>

enum {
    RAND = 0x8007293c,
    STRCAT = 0x8007297c,
    STRCHR = 0x80072a24,
    STRCPY = 0x80072abc,
    STRNCPY = 0x80072bb0,
    PRNT = 0x80072c64,
    TOUPPER = 0x800732f0,
    TOLOWER = 0x80073320,
    PUTCHAR = 0x800733a0,
    SPRINTF = 0x80073454,
    SET_SP = 0x80073dac,
    FORMAT_CARD = 0x80073dfc,
    ERASE_FILE = 0x80073e2c,
    LONGJMP = 0x80074964,
    SEED = 0x8008f204,
    COLUMN = 0x8008f208,
    CHAR_CLASS = 0x80088a0d,
    BUFFER = 0x80060000,
    FORMAT = 0x80061000,
    STRINGS = 0x80061800,
    COUNTS = 0x80061f00,
};

static bool upper(CPUState *c) {
    return nc_psx2_change_case(c, true);
}
static bool lower(CPUState *c) {
    return nc_psx2_change_case(c, false);
}

/* --- equivalence with BIOS state ------------------------------------------------------- */

static void serialize_all(StateIO *io) {
    cpu_serialize(io);
    bios_serialize(io);
}

static void load_all(StateIO *io) {
    io->loading = true;
    io->pos = 0;
    serialize_all(io);
    io->loading = false;
}

static bool same(const StateIO *a, const StateIO *b) {
    return !a->error && !b->error && a->len == b->len && !memcmp(a->buf, b->buf, a->len);
}

/* compare() with the BIOS state (events, files, pad and card) included. The
 * routine must decline at `threshold` without changing anything. */
static bool compare_bios(CPUState start, u32 entry, bool (*routine)(CPUState *), int threshold) {
    StateIO initial = {0}, declined = {0}, native = {0}, guest = {0};
    nc_cpu = start;
    nc_cpu.budget = threshold;
    serialize_all(&initial);
    bool ok = !routine(&nc_cpu);
    serialize_all(&declined);
    ok = ok && same(&initial, &declined);
    load_all(&initial);
    nc_cpu.budget = start.budget;
    ok = routine(&nc_cpu) && ok;
    serialize_all(&native);
    load_all(&initial);
    nc_cpu.budget = start.budget;
    interp_call(&nc_cpu, entry);
    serialize_all(&guest);
    ok = ok && same(&native, &guest);
    free(initial.buf);
    free(declined.buf);
    free(native.buf);
    free(guest.buf);
    return ok;
}

/* --- C library ------------------------------------------------------------------------- */

static bool check_case(void) {
    for (unsigned byte = 0; byte < 256; byte++) {
        CPUState state = arguments(0xabcdef00 | byte, 0, 0, byte & 1 ? 15 : 4096);
        if (!compare(state, TOUPPER, upper, 0) || !compare(state, TOLOWER, lower, 0))
            return false;
    }
    for (int budget = 1; budget <= 16; budget++)
        for (unsigned byte = 'Z'; byte <= 'a'; byte += 'a' - 'Z') {
            CPUState state = arguments(0xabcdef00 | byte, 0, 0, budget);
            if (!compare(state, TOUPPER, upper, 0) || !compare(state, TOLOWER, lower, 0))
                return false;
        }
    const u32 table_byte = CHAR_CLASS + '!';
    const u8 original = MEM_R8(table_byte);
    bool ok = true;
    for (unsigned flags = 0; flags < 4 && ok; flags++) {
        MEM_W8(table_byte, (u8)flags);
        CPUState state = arguments('!', 0, 0, 100);
        ok = compare(state, TOUPPER, upper, 0) && compare(state, TOLOWER, lower, 0);
    }
    MEM_W8(table_byte, original);
    return ok;
}

/* rand from several seeds, including the sign boundaries of the multiply. */
static bool check_rand(void) {
    const u32 seeds[] = {0, 1, 0x7fffffff, 0x80000000, UINT32_MAX, 0x12345678};
    const int budgets[] = {2, 5, 9, 15, 4096};
    for (unsigned i = 0; i < sizeof seeds / sizeof seeds[0]; i++)
        for (unsigned b = 0; b < sizeof budgets / sizeof budgets[0]; b++) {
            MEM_W32(SEED, seeds[i]);
            if (!compare(arguments(1, 2, 3, budgets[b]), RAND, nc_psx2_rand, 0)) {
                fprintf(stderr, "rand seed %08x budget %d\n", seeds[i], budgets[b]);
                return false;
            }
        }
    return true;
}

static bool check_strchr(void) {
    const u32 base = 0x80060010;
    const u32 strings[] = {0, base, SCRATCH_BASE + 8};
    const u32 bytes[] = {'c', 'a', 'z', 0, 0x163, 0xffffff00};
    for (unsigned s = 0; s < sizeof strings / sizeof strings[0]; s++)
        for (unsigned i = 0; i < sizeof bytes / sizeof bytes[0]; i++)
            for (int budget = 2; budget <= 60; budget += 3) {
                memcpy(nc_fast_ptr(base), "abcdef", 7);
                memcpy(nc_fast_ptr(SCRATCH_BASE + 8), "", 1);
                if (!compare(arguments(strings[s], bytes[i], 0, budget), STRCHR, nc_psx2_strchr,
                             1)) {
                    fprintf(stderr, "strchr string %u byte %u budget %d\n", s, i, budget);
                    return false;
                }
            }
    return true;
}

static bool check_strncpy(void) {
    const u32 base = 0x80060010, other = SCRATCH_BASE + 32;
    const u32 pairs[][2] = {{0, other}, {base, 0}, {0, 0}, {base, other}, {base + 3, other}};
    const char *sources[] = {"", "x", "xyzw"};
    const u32 counts[] = {0, 1, 2, 4, 5, 9, (u32)-1};
    for (unsigned i = 0; i < sizeof pairs / sizeof pairs[0]; i++)
        for (unsigned s = 0; s < sizeof sources / sizeof sources[0]; s++)
            for (unsigned n = 0; n < sizeof counts / sizeof counts[0]; n++)
                for (int budget = 1; budget <= 90; budget += budget < 16 ? 1 : 7) {
                    memcpy(nc_fast_ptr(base), "abcdefghijklmnop", 17);
                    memset(nc_fast_ptr(other), 0x77, 16);
                    strcpy((char *)nc_fast_ptr(other), sources[s]);
                    if (!compare(arguments(pairs[i][0], pairs[i][1], counts[n], budget), STRNCPY,
                                 nc_psx2_strncpy, 0)) {
                        fprintf(stderr, "strncpy pair %u source %u count %u budget %d\n", i, s,
                                counts[n], budget);
                        return false;
                    }
                }
    return true;
}

static bool check_strcpy(void) {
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
                if (!compare(arguments(pairs[i][0], pairs[i][1], 0, budget), STRCPY, nc_psx2_strcpy,
                             0)) {
                    fprintf(stderr, "strcpy pair %u source %u budget %d\n", i, s, budget);
                    return false;
                }
            }
    return true;
}

static bool check_strcat(void) {
    const u32 base = 0x80060010, other = SCRATCH_BASE + 32;
    const u32 pairs[][2] = {
        {0, other},        {base, 0},         {base, base}, {base, base + 1}, {base + 3, other + 4},
        {base, other + 4}, {base + 3, other}, {base, other}};
    for (unsigned i = 0; i < sizeof pairs / sizeof pairs[0]; i++)
        for (int budget = 1; budget <= 140; budget += budget < 24 ? 1 : 3) {
            memcpy(nc_fast_ptr(base), "abc", 4);
            memcpy(nc_fast_ptr(other), "xyzw", 5);
            if (!compare(arguments(pairs[i][0], pairs[i][1], 0, budget), STRCAT, nc_psx2_strcat,
                         0)) {
                fprintf(stderr, "strcat pair %u budget %d\n", i, budget);
                return false;
            }
        }
    return true;
}

typedef struct {
    const char *format;
    u32 args[8];
} SprintfCase;

/* sprintf(BUFFER, format, args...): a2/a3 and then the caller's stack slots. */
static CPUState sprintf_state(const SprintfCase *test, int budget) {
    strcpy((char *)nc_fast_ptr(FORMAT), test->format);
    memset(nc_fast_ptr(BUFFER), 0xee, 256);
    CPUState state = arguments(BUFFER, FORMAT, test->args[0], budget);
    state.r[7] = test->args[1];
    for (unsigned i = 2; i < 8; i++)
        MEM_W32(state.r[29] + 0x10 + 4 * (i - 2), test->args[i]);
    return state;
}

static const SprintfCase sprintf_cases[] = {
    {"", {0}},
    {"plain text", {0}},
    {"a%%b%%", {0}},
    {"%d|%i|%d", {(u32)-5, 0x80000000, 0}},
    {"%5d|%-5d|%05d|%-05d", {42, 42, (u32)-42, 7}},
    {"%+d|% d|%+ d|% +d", {3, 4, 5, (u32)-6}},
    {"%hd|%hu|%ld|%Ld", {0x1fffe, 0x1fffe, 0x7fffffff, 9}},
    {"%u|%u|%hu", {0, UINT32_MAX, 0x8000}},
    {"%o|%#o|%#o|%#5o|%.4o", {8, 8, 0, 9, 9}},
    {"%x|%X|%#x|%#X|%08x|%#08x", {0xbeef, 0xbeef, 0xff, 0xff, 0x1a, 0x1a}},
    {"%p|%#p|%10p", {0x1234, 0, 0xdeadbeef}},
    {"%c%c%5c|%-3c|", {'A', 0x142, 'z', '!'}},
    {"%s|%8s|%-8s|", {STRINGS, STRINGS + 2, STRINGS + 4}},
    {"%.3s|%.10s|%.0s|%5.2s", {STRINGS, STRINGS, STRINGS, STRINGS}},
    {"%#s|%#.2s|%#6s|%#s", {STRINGS + 16, STRINGS + 16, STRINGS + 16, STRINGS + 32}},
    {"%*d|%*d|%.*d|%*.*d", {6, 1, (u32)-6, 2, 3, 4, 7, 2}},
    {"%012d|%0*x|%00d", {(u32)-77, 9, 0x55, 3}},
    {"ab%ncd%hnef", {COUNTS, COUNTS + 8}},
    {"%5%|%-5%|x", {0}},
    {"left%qright", {0}},
    {"%", {0}},
    {"%-#0+ 12.5lX|", {0xc0ffee}},
};

static bool check_sprintf(void) {
    strcpy((char *)nc_fast_ptr(STRINGS), "abcdef");
    memcpy(nc_fast_ptr(STRINGS + 16), "\x04wxyz\0", 6);
    memcpy(nc_fast_ptr(STRINGS + 32), "\x09lo\0", 4);
    const int budgets[] = {16384, 2, 5, 31, 113};
    for (unsigned i = 0; i < sizeof sprintf_cases / sizeof sprintf_cases[0]; i++)
        for (unsigned b = 0; b < sizeof budgets / sizeof budgets[0]; b++) {
            memset(nc_fast_ptr(COUNTS), 0xff, 16);
            CPUState state = sprintf_state(&sprintf_cases[i], budgets[b]);
            if (!compare(state, SPRINTF, nc_psx2_sprintf, 0)) {
                fprintf(stderr, "sprintf case %u (%s) budget %d\n", i, sprintf_cases[i].format,
                        budgets[b]);
                return false;
            }
        }
    return true;
}

/* SetSp returns the old stack pointer and installs a0. Returning with a new sp crosses the
 * interpreter's frame boundary, so that case supplies the boundary explicitly. */
static bool check_set_sp(void) {
    CPUState start = arguments(0x801fef00, 2, 3, 4);
    if (!compare(start, SET_SP, nc_launcher_switch_stack, 0))
        return false;
    start = arguments(0x801ff000, 2, 3, 4096);
    CPUState native = start;
    if (!nc_launcher_switch_stack(&native))
        return false;
    nc_cpu = start;
    interp_continue_call(&nc_cpu, SET_SP, start.r[31], start.r[4]);
    return !memcmp(&native, &nc_cpu, sizeof native) && native.r[2] == start.r[29] &&
           native.r[29] == start.r[4];
}

/* --- BIOS stubs ------------------------------------------------------------------------ */

static u32 stub_service;
static bool stub(CPUState *c) {
    return nc_psx2_bios_service(c, 0xb0, stub_service);
}

/* format (B0:41) and erase (B0:45) with no card inserted. */
static bool check_card_stubs(void) {
    StateIO saved = {0};
    serialize_all(&saved);
    strcpy((char *)nc_fast_ptr(STRINGS), "bu00:");
    strcpy((char *)nc_fast_ptr(STRINGS + 64), "bu10:BASLUS-00582");
    const struct {
        u32 entry, service, name;
    } cases[] = {
        {FORMAT_CARD, 0x41, STRINGS},
        {FORMAT_CARD, 0x41, STRINGS + 64},
        {ERASE_FILE, 0x45, STRINGS + 64},
        {ERASE_FILE, 0x45, STRINGS},
    };
    bool ok = true;
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0] && ok; i++)
        for (int budget = 1; budget <= 5 && ok; budget = budget < 4 ? budget + 1 : 4096) {
            stub_service = cases[i].service;
            CPUState state = arguments(cases[i].name, 0, 0, budget);
            ok = compare_bios(state, cases[i].entry, stub, 0) && nc_cpu.r[9] == cases[i].service &&
                 nc_cpu.r[10] == 0xb0;
            if (!ok)
                fprintf(stderr, "BIOS stub %08x\n", cases[i].entry);
        }
    load_all(&saved);
    free(saved.buf);
    return ok;
}

/* --- memory card library --------------------------------------------------------------- */

static bool check_card_library(void) {
    const struct {
        u32 entry;
        bool (*routine)(CPUState *);
    } cases[] = {
        {0x80081608, nc_psx2_patch_card}, {0x800816c0, nc_psx2_patch_card2},
        {0x80081750, nc_psx2_exit_card},  {0x800814c4, nc_psx2_init_card},
        {0x80081518, nc_psx2_start_card}, {0x80081550, nc_psx2_stop_card},
        {0x8008147c, nc_psx2_card_clear},
    };
    StateIO saved = {0};
    serialize_all(&saved);
    /* The C0 exception entry holds the lui/ori pair the card patch decodes. */
    const u32 c0_entry = MEM_R32(0x674 + 0x18);
    bool ok = true;
    for (unsigned round = 0; round < 3 && ok; round++) {
        if (round == 1) {
            MEM_W32(c0_entry + 0x70, 0x3c1a0000 | 0x0001);
            MEM_W32(c0_entry + 0x74, 0x375a0000 | 0x2340);
        }
        for (unsigned i = 0; i < sizeof cases / sizeof cases[0] && ok; i++)
            for (unsigned sr = 0; sr < 2 && ok; sr++)
                /* Every budget through the prologue and first calls, then one far away. */
                for (int budget = 1; budget <= 24 && ok; budget = budget < 16 ? budget + 1 : 4096) {
                    CPUState state = arguments(round == 2 ? 0x10 : 1, 2, 3, budget);
                    state.cop0[12] = sr ? 0x40000401 : 0x40000000;
                    ok = compare_bios(state, cases[i].entry, cases[i].routine, 0);
                    if (!ok)
                        fprintf(stderr, "card routine %08x round %u\n", cases[i].entry, round);
                }
    }
    load_all(&saved);
    free(saved.buf);
    return ok;
}

static bool check_prnt(void) {
    return check_format_output(PRNT, PUTCHAR, nc_psx2_format_output);
}

static bool check_putchar(void) {
    return check_sdk_putchar(PUTCHAR, nc_psx2_put_char, COLUMN);
}

static bool check_longjmp(void) {
    return check_restore_jump_context(LONGJMP, nc_psx2_longjmp);
}

/* --- rules (no disc) ------------------------------------------------------------------- */

static bool rules_rand(void) {
    MEM_W32(SEED, 1);
    nc_cpu = arguments(0, 0, 0, 100);
    if (!nc_psx2_rand(&nc_cpu) || nc_cpu.r[2] != ((1103515245u + 12345u) >> 16 & 0x7fff) ||
        MEM_R32(SEED) != 1103515245u + 12345u || nc_cpu.budget != 100 - 14)
        return false;
    nc_cpu = arguments(0, 0, 0, 0);
    return !nc_psx2_rand(&nc_cpu) && MEM_R32(SEED) == 1103515245u + 12345u;
}

static bool rules_strings(void) {
    memcpy(nc_fast_ptr(BUFFER), "hello", 6);
    nc_cpu = arguments(BUFFER, 'l', 0, 1000);
    if (!nc_psx2_strchr(&nc_cpu) || nc_cpu.r[2] != BUFFER + 2)
        return false;
    nc_cpu = arguments(BUFFER, 0x100, 0, 1000);
    if (!nc_psx2_strchr(&nc_cpu) || nc_cpu.r[2] != BUFFER + 5)
        return false;
    nc_cpu = arguments(BUFFER, 'q', 0, 1000);
    if (!nc_psx2_strchr(&nc_cpu) || nc_cpu.r[2] != 0)
        return false;
    memset(nc_fast_ptr(BUFFER + 16), 0x55, 8);
    nc_cpu = arguments(BUFFER + 16, BUFFER, 3, 1000);
    if (!nc_psx2_strncpy(&nc_cpu) || nc_cpu.r[2] != BUFFER + 16 ||
        memcmp(nc_fast_ptr(BUFFER + 16), "hel\x55", 4) || nc_cpu.r[29] != 0x801fef00)
        return false;
    nc_cpu = arguments(BUFFER + 16, BUFFER, 8, 1000);
    if (!nc_psx2_strncpy(&nc_cpu) || memcmp(nc_fast_ptr(BUFFER + 16), "hello\0\0\0", 8))
        return false;
    nc_cpu = arguments(0, BUFFER, 8, 1000);
    if (!nc_psx2_strncpy(&nc_cpu) || nc_cpu.r[2] != 0)
        return false;
    nc_cpu = arguments(BUFFER, BUFFER, 8, 0);
    return !nc_psx2_strncpy(&nc_cpu) && !nc_psx2_strchr(&(CPUState){.budget = 0});
}

static bool rules_case(void) {
    for (unsigned byte = 0; byte < 256; byte++)
        MEM_W8(CHAR_CLASS + byte, byte >= 'A' && byte <= 'Z'   ? 1
                                  : byte >= 'a' && byte <= 'z' ? 2
                                                               : 0);
    nc_cpu = arguments('a', 0, 0, 100);
    if (!upper(&nc_cpu) || nc_cpu.r[2] != 'A')
        return false;
    nc_cpu = arguments('Z', 0, 0, 100);
    if (!lower(&nc_cpu) || nc_cpu.r[2] != 'z')
        return false;
    nc_cpu = arguments('a', 0, 0, 0);
    return !upper(&nc_cpu);
}

static bool rules_stub(void) {
    stub_service = 0x41;
    nc_cpu = arguments(1, 2, 3, 3);
    return !stub(&nc_cpu) && nc_cpu.r[9] == 0x468b7u * 9;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        bool pass = rules_rand() && rules_strings() && rules_case() && rules_stub();
        if (!pass)
            fprintf(stderr, "psx2_libc rules failed\n");
        return pass ? 0 : 1;
    }
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    ExecInfo exe;
    if (!disc_open(argv[1]) || !exe_load("cdrom:\\PSX2.EXE;1", &exe))
        return 1;
    bool pass = true;
    const struct {
        const char *name;
        bool (*check)(void);
    } checks[] = {
        {"case", check_case},
        {"rand", check_rand},
        {"strchr", check_strchr},
        {"strncpy", check_strncpy},
        {"strcpy", check_strcpy},
        {"strcat", check_strcat},
        {"sprintf", check_sprintf},
        {"prnt", check_prnt},
        {"putchar", check_putchar},
        {"longjmp", check_longjmp},
        {"SetSp", check_set_sp},
        {"card stubs", check_card_stubs},
        {"card library", check_card_library},
    };
    for (unsigned i = 0; i < sizeof checks / sizeof checks[0]; i++)
        if (!checks[i].check()) {
            fprintf(stderr, "psx2_libc: %s failed\n", checks[i].name);
            pass = false;
        }
    disc_close();
    return pass ? 0 : 1;
}
