/* The FMV players' unpack_packet (src/decomp/stream_packet.c). Without arguments: declines and
 * the unpacked layout of a few primitives on a blank machine, with exact cycle counts. With the
 * disc: every primitive kind (with and without the light-source bit), every way out of the
 * compiled binary search for unsupported kinds and both graph debug levels, in STREAM1.EXE,
 * STREAM2.EXE and STREAM3.EXE against the original instructions. */
#include "decomp/stream_packet.h"
#include "stream_machine.h"

static bool (*const natives[3])(CPUState *) = {
    nc_stream1_unpack_packet,
    nc_stream2_unpack_packet,
    nc_stream3_unpack_packet,
};

/* The supported kinds, in code order. */
static const u32 kinds[STREAM_PACKET_KINDS] = {
    0x20000304, 0x30000406, 0x24000507, 0x34000609, 0x21010304, 0x31010506, 0x25010607, 0x35010809,
    0x28000405, 0x38000508, 0x2c000709, 0x3c00080c, 0x29010305, 0x39010608, 0x2d010709, 0x3d010a0c,
};
static const u8 sizes[STREAM_PACKET_KINDS] = {0x10, 0x14, 0x18, 0x1c, 0x10, 0x18, 0x1c, 0x24,
                                              0x14, 0x18, 0x20, 0x24, 0x10, 0x1c, 0x20, 0x2c};

enum {
    PACKET = STREAM_DATA,
    UNPACKED = STREAM_DATA + 0x100,
};

static u32 seed = 0x2545f491;
static u32 next_random(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed;
}

static void fill_packet(u32 first) {
    MEM_W32(PACKET, first);
    for (u32 i = 4; i < 0x30; i += 4)
        MEM_W32(PACKET + i, next_random());
    for (u32 i = 0; i < 0x78; i += 4)
        MEM_W32(UNPACKED + i, next_random()); /* memset must clear this */
}

static bool check_packet(unsigned module, u32 first, const int *budgets, unsigned count) {
    fill_packet(first);
    fresh_cpu(PACKET, UNPACKED, 0, 0);
    static char name[64];
    snprintf(name, sizeof name, "STREAM%u unpack_packet(%08x)", module, first);
    current = name;
    if (getenv("NC_TEST_VERBOSE"))
        fprintf(stderr, "%s\n", name);
    const u32 entry = module == 1 ? 0x8001ff38 : 0x8001ff10;
    if (module == 1 && budgets == sweep) /* the others are the same code at other addresses */
        budgets = dense_budgets(&count);
    return check_budgets(entry, natives[module - 1], 0, budgets, count);
}

static bool module_paths(unsigned n) {
    if (!load_stream(n))
        return failed("cannot load the module");
    const u32 graph_debug = n == 1 ? 0x80028372 : 0x8002834a; /* GetGraphDebug's level */
    static const int some[] = {1, 5, 13, 29, 41, 67, 97, 131, 200, 100000};
    bool ok = true;
    for (u32 level = 0; ok && level <= 2; level += 2) {
        MEM_W8(graph_debug, (u8)level);
        for (unsigned k = 0; ok && k < STREAM_PACKET_KINDS; k++) {
            /* Bit 25 is masked off; other bits outside the mask select no kind. */
            ok = check_packet(n, kinds[k], level || k % 5 == 0 ? sweep : some,
                              level || k % 5 == 0 ? sizeof sweep / sizeof sweep[0] : 10);
            ok = ok && check_packet(n, kinds[k] | 0x02000000, some, 10);
            ok = ok && check_packet(n, kinds[k] + 1, some, 10);
            ok = ok && check_packet(n, kinds[k] - 1, some, 10);
            ok = ok && check_packet(n, kinds[k] ^ 0x40000000, some, 10);
        }
        const u32 unsupported[] = {0,          0x02000000, 0xffffffff, 0xfdffffff, 0x1fffffff,
                                   0x3d010a0d, 0x3c00080d, 0x3e000000, 0x26000000, 0x2e000000};
        for (unsigned i = 0; ok && i < sizeof unsupported / sizeof unsupported[0]; i++)
            ok = check_packet(n, unsupported[i], level ? some : sweep,
                              level ? 10 : sizeof sweep / sizeof sweep[0]);
    }
    MEM_W8(graph_debug, 0);
    return ok;
}

/* With every callee returning 0, the unpacked layout and the cycle count of a few kinds. */
static bool rules(void) {
    blank_module();
    current = "rules";
    for (unsigned m = 0; m < 3; m++)
        if (!declines(natives[m], 0))
            return failed("ran on a low budget");
    /* A flat triangle (F3): the colour three times, the vertex indices, the normal index. */
    fill_packet(0x22000304); /* with the light-source bit */
    for (u32 i = 0; i < 0x78; i += 4)
        MEM_W32(UNPACKED + i, 0);
    MEM_W32(PACKET + 4, 0x00332211);
    MEM_W32(PACKET + 8, 0x00010005);
    MEM_W32(PACKET + 12, 0x00030002);
    fresh_cpu(PACKET, UNPACKED, 0, 0);
    if (!nc_stream1_unpack_packet(&nc_cpu) || nc_cpu.r[2] != 0x10 ||
        nc_cpu.r[16] != 0x01010101u * 16 || nc_cpu.r[29] != STREAM_STACK ||
        MEM_R32(UNPACKED) != 0x22000304 || MEM_R32(UNPACKED + 4) != 0x332211 ||
        MEM_R32(UNPACKED + 8) != 0x332211 || MEM_R32(UNPACKED + 12) != 0x332211 ||
        MEM_R16(UNPACKED + 0x68) != 1 || MEM_R16(UNPACKED + 0x6a) != 2 ||
        MEM_R16(UNPACKED + 0x6c) != 3 || MEM_R16(UNPACKED + 0x70) != 5 ||
        MEM_R16(UNPACKED + 0x74) != 5)
        return failed("F3");
    /* The root kind (G4 textured, light-source calculation): 22 cycles to the match, 7 to the
     * copies, 25 copies at 5 cycles and the last at 6, and 12 to return. */
    for (unsigned m = 0; m < 3; m++) {
        fill_packet(0x2d010709);
        fresh_cpu(PACKET, UNPACKED, 0, 0);
        if (!natives[m](&nc_cpu) || nc_cpu.r[2] != 0x20 || nc_cpu.budget != 4096 - 172 ||
            MEM_R16(UNPACKED + 0x6e) != MEM_R16(PACKET + 0x1e) ||
            MEM_R8(UNPACKED + 0x12) != MEM_R8(PACKET + 0x16))
            return failed("G4 textured");
    }
    /* Every kind returns its size; anything else -1. */
    for (unsigned k = 0; k < STREAM_PACKET_KINDS; k++) {
        for (unsigned bit = 0; bit < 2; bit++) {
            fill_packet(kinds[k] | (bit ? 0x02000000 : 0));
            fresh_cpu(PACKET, UNPACKED, 0, 0);
            if (!nc_stream3_unpack_packet(&nc_cpu) || nc_cpu.r[2] != sizes[k])
                return failed("packet size");
        }
        fill_packet(kinds[k] + 0x10000);
        fresh_cpu(PACKET, UNPACKED, 0, 0);
        if (!nc_stream2_unpack_packet(&nc_cpu) || nc_cpu.r[2] != UINT32_MAX ||
            nc_cpu.r[5] != ((kinds[k] + 0x10000) & 0xfdffffff))
            return failed("unsupported packet");
    }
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
