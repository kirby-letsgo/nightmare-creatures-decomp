/* PSX2.EXE libspu and libsnd routines (src/decomp/psx2_spu.c).
 * Without arguments: rules checks of the native routines alone.
 * With the disc: every routine against the original instructions. */
#include "decomp/psx2_spu.h"
#include "jump_context.h"
#include "port/disc.h"
#include "port/exe.h"
#include "spu_common_attr.h"
#include "spu_driver.h"
#include <stdio.h>

enum {
    SND_MUTE_OFF = 0x8006cbc8,
    SND_MUTE_ON = 0x8006cbe8,
    SND_SET_MUTE = 0x8007b9e4,
    SET_MUTE = 0x8007c814,
    INIT_MALLOC = 0x8007c86c,
    MALLOC = 0x8007c8c0,
    GC = 0x8007cb88,
    SET_KEY = 0x8007ce88,
    GET_KEY_STATUS = 0x8007d08c,
    READ = 0x8007d120,
    SET_TRANSFER_START = 0x8007d180,
    SET_TRANSFER_MODE = 0x8007d1d4,
    IS_TRANSFER_COMPLETED = 0x8007d208,
    SET_VOICE_ATTR = 0x8007d644,
    NOTE2PITCH = 0x8007dcc8,
    PITCH2NOTE = 0x8007ddb8,

    TRANSFER_EVENT = 0x8008deb4,
    KEY_STATE = 0x8008deb8,
    TRANSFER_MODE = 0x8008debc,
    MALLOC_RESERVED = 0x8008dec4,
    MALLOC_RESERVE = 0x8008dec8,
    KEY_MODE = 0x8008e318,
    REGISTERS = 0x8008e320,
    IO_MODE = 0x8008e33c,
    ADDRESS_SHIFT = 0x8008e348,
    ALIGN_MASK = 0x8008e350,
    TRANSFER_DONE = 0x8008e354,
    TRANSFER_CALLBACK = 0x8008e358,
    MALLOC_LAST = 0x8008e380,
    KEY_BUFFERS = 0x800a0ff0,

    SPU = 0x80062000, /* a RAM-backed SPU register bank */
    DMA = 0x80062400,
    TABLE = 0x80061000,
    ATTR = 0x80060400,
};

static const SpuDriverFixture psx2_spu = {
    .layout =
        {
            .init = 0x8007bbb8,
            .write_by_io = 0x8007be4c,
            .transfer = 0x8007c1a4,
            .wait = 0x8007c704,
            .print = 0x80072c28,
            .write_label = 0x80019d04,
            .restore_label = 0x80019d18,
            .registers = REGISTERS,
            .dma_address = 0x8008e324,
            .dma_blocks = 0x8008e328,
            .dma_control = 0x8008e32c,
            .dma_priority = 0x8008e330,
            .transfer_address = 0x8008e338,
            .address_shift = ADDRESS_SHIFT,
            .initialized = TRANSFER_DONE,
            .direction = 0x8008e370,
            .dma_count = 0x8008e378,
            .voice_state = 0x800a0ff0,
        },
    .delay_register = 0x8008e334,
    .init = nc_psx2_spu_init,
    .write_by_io = nc_psx2_spu_write_by_io,
    .transfer = nc_psx2_spu_transfer,
};

static void ram_registers(void) {
    MEM_W32(REGISTERS, SPU);
    MEM_W32(0x8008e324, DMA);
    MEM_W32(0x8008e328, DMA + 4);
    MEM_W32(0x8008e32c, DMA + 8);
    MEM_W32(0x8008e334, DMA + 12);
    for (unsigned i = 0; i < 0x200; i += 2)
        MEM_W16(SPU + i, (u16)(0x1357 * i + 0x24));
}

static bool snd_off(CPUState *c) {
    return nc_psx2_snd_mute_wrapper(c, SND_MUTE_OFF, 0);
}
static bool snd_on(CPUState *c) {
    return nc_psx2_snd_mute_wrapper(c, SND_MUTE_ON, 1);
}

/* Each case at every budget from 1 to one past its cost (at most 4000 when it waits), then at a
 * large one. */
static bool compare_all(CPUState state, u32 entry, bool (*routine)(CPUState *)) {
    state.budget = 1 << 16;
    return compare_budgets_upto(state, entry, routine, 4000);
}

static bool check_transfer_settings(void) {
    const u32 modes[] = {0, 1, 2, UINT32_MAX};
    for (unsigned i = 0; i < 4; i++)
        if (!compare_all(arguments(modes[i], 0, 0, 0), SET_TRANSFER_MODE,
                         nc_psx2_spu_set_transfer_mode))
            return false;
    ram_registers();
    const u32 addresses[] = {0, 0xfff, 0x1010, 0x1018, 0x12345, 0x7fff8, 0x7fff9, 0x80000};
    for (unsigned i = 0; i < sizeof addresses / sizeof addresses[0]; i++)
        for (u32 shift = 3; shift <= 4; shift++) {
            MEM_W32(ADDRESS_SHIFT, shift);
            if (!compare_all(arguments(addresses[i], 0, 0, 0), SET_TRANSFER_START,
                             nc_psx2_spu_set_transfer_start)) {
                fprintf(stderr, "SpuSetTransferStartAddr %x budget %d\n", addresses[i],
                        compare_failed_budget);
                return false;
            }
        }
    return true;
}

static bool check_transfer_completed(void) {
    for (unsigned mode = 0; mode < 2; mode++)
        for (unsigned done = 0; done < 2; done++)
            for (u32 flag = 0; flag < 3; flag++) {
                if (flag == 1 && !mode && !done)
                    continue; /* would wait for an event no transfer raises */
                MEM_W32(TRANSFER_MODE, mode);
                MEM_W32(TRANSFER_DONE, done);
                MEM_W32(TRANSFER_EVENT, 0xf1000000 + flag);
                if (!compare_all(arguments(flag, 0, 0, 0), IS_TRANSFER_COMPLETED,
                                 nc_psx2_spu_is_transfer_completed)) {
                    fprintf(stderr, "SpuIsTransferCompleted %u %u %u budget %d\n", mode, done, flag,
                            compare_failed_budget);
                    return false;
                }
            }
    return true;
}

static bool check_read(void) {
    ram_registers();
    const u32 sizes[] = {0, 64, 0x7eff0, 0x7eff1, UINT32_MAX};
    for (unsigned io = 0; io < 2; io++)
        for (unsigned callback = 0; callback < 2; callback++)
            for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
                if (io && sizes[i] > 64)
                    continue; /* the I/O path copies every halfword */
                MEM_W32(IO_MODE, io ? 0x100 : 0);
                MEM_W32(TRANSFER_CALLBACK, callback ? 0x8006a914 : 0);
                MEM_W32(TRANSFER_DONE, 7);
                MEM_W16(0x8008e338, 0x1234);
                MEM_W32(ADDRESS_SHIFT, 3);
                MEM_W16(SPU + 0x1ae, 0);
                if (!compare_all(arguments(0x80061000, sizes[i], 0, 0), READ, nc_psx2_spu_read)) {
                    fprintf(stderr, "SpuRead io %u callback %u size %x budget %d\n", io, callback,
                            sizes[i], compare_failed_budget);
                    return false;
                }
            }
    return true;
}

static bool check_mute(void) {
    ram_registers();
    const u32 modes[] = {0, 1, 2, 0x101};
    for (unsigned i = 0; i < 4; i++) {
        if (!compare_all(arguments(modes[i], 0, 0, 0), SET_MUTE, nc_psx2_spu_set_mute) ||
            !compare_all(arguments(modes[i], 0, 0, 0), SND_SET_MUTE, nc_psx2_snd_set_mute))
            return false;
    }
    return compare_all(arguments(5, 0, 0, 0), SND_MUTE_OFF, snd_off) &&
           compare_all(arguments(5, 0, 0, 0), SND_MUTE_ON, snd_on);
}

static bool check_keys(void) {
    ram_registers();
    const u32 masks[] = {0, 1, 0x800000, 0xffffff, 0x12345678, 0x30, 0x1000000};
    for (unsigned buffered = 0; buffered < 2; buffered++)
        for (unsigned on = 0; on < 3; on++)
            for (unsigned i = 0; i < sizeof masks / sizeof masks[0]; i++) {
                MEM_W32(KEY_MODE, buffered ? 3 : 2);
                MEM_W32(KEY_STATE, 0x00f0f0f0);
                for (unsigned k = 0; k < 4; k++)
                    MEM_W16(KEY_BUFFERS + 2 * k, (u16)(0x5a5a ^ (k * 0x1111)));
                MEM_W32(0x8008dee0, 0x00aa00aa);
                MEM_W32(0x8008dee4, 0x10);
                if (!compare_all(arguments(on, masks[i], 0, 0), SET_KEY, nc_psx2_spu_set_key)) {
                    fprintf(stderr, "SpuSetKey %u %u %x budget %d\n", buffered, on, masks[i],
                            compare_failed_budget);
                    return false;
                }
            }
    for (unsigned i = 0; i < sizeof masks / sizeof masks[0]; i++)
        for (unsigned state = 0; state < 2; state++)
            for (unsigned envelope = 0; envelope < 2; envelope++) {
                MEM_W32(KEY_STATE, state ? 0xffffff : 0);
                for (unsigned v = 0; v < 24; v++)
                    MEM_W16(SPU + 16 * v + 0xc, envelope ? (u16)(v + 1) : 0);
                if (!compare_all(arguments(masks[i], 0, 0, 0), GET_KEY_STATUS,
                                 nc_psx2_spu_get_key_status))
                    return false;
            }
    return true;
}

static bool check_pitch(void) {
    const u32 notes[][4] = {
        {60, 0, 60, 0},   {60, 0, 72, 0},      {60, 0, 48, 0},    {48, 64, 50, 100},
        {0, 0, 127, 127}, {127, 127, 0, 0},    {60, 200, 61, 10}, {0x1234, 0xff00, 70, 0x30},
        {69, 0, 21, 255}, {36, 128, 108, 128},
    };
    for (unsigned i = 0; i < sizeof notes / sizeof notes[0]; i++) {
        CPUState state = arguments(notes[i][0], notes[i][1], notes[i][2], 0);
        state.r[7] = notes[i][3];
        if (!compare_all(state, NOTE2PITCH, nc_psx2_spu_note_to_pitch)) {
            fprintf(stderr, "_spu_note2pitch case %u budget %d\n", i, compare_failed_budget);
            return false;
        }
    }
    const u32 pitches[] = {1,      0x1000, 0x0fff, 0x2000, 0x3fff, 0x0800,
                           0x4000, 0x8000, 0xffff, 0x1234, 0x10000};
    for (unsigned center = 0; center < 3; center++)
        for (unsigned i = 0; i < sizeof pitches / sizeof pitches[0]; i++) {
            const u32 centers[][2] = {{60, 0}, {0, 0}, {120, 127}};
            if (!compare_all(arguments(centers[center][0], centers[center][1], pitches[i], 0),
                             PITCH2NOTE, nc_psx2_spu_pitch_to_note)) {
                fprintf(stderr, "_spu_pitch2note %u %x budget %d\n", center, pitches[i],
                        compare_failed_budget);
                return false;
            }
        }
    return true;
}

/* SpuSetVoiceAttr runs the (interpreted) _SpuSetVoiceAttr over all voices. */
static bool check_voice_attr(void) {
    ram_registers();
    const u32 voices[] = {0, 1, 0xffffff};
    const u32 masks[] = {0x10, 0x40000};
    for (unsigned i = 0; i < 3; i++)
        for (unsigned m = 0; m < 2; m++) {
            for (unsigned k = 0; k < 0x40; k += 2)
                MEM_W16(ATTR + k, (u16)(0x111 * k + 3));
            MEM_W32(ATTR, voices[i]);
            MEM_W32(ATTR + 4, masks[m]);
            if (!compare_all(arguments(ATTR, 9, 9, 0), SET_VOICE_ATTR, nc_psx2_spu_set_voice_attr))
                return false;
        }
    return true;
}

/* A fresh table, then allocations and the garbage collector on prepared tables. */
static void init_table(u32 count, u32 shift) {
    MEM_W32(ADDRESS_SHIFT, shift);
    nc_cpu = arguments(count, TABLE, 0, 1 << 16);
    interp_call(&nc_cpu, INIT_MALLOC);
}

static bool check_allocator(void) {
    const u32 counts[] = {0, (u32)-1, 1, 4, 8};
    for (unsigned i = 0; i < 5; i++) {
        MEM_W32(ADDRESS_SHIFT, 3 + (i & 1));
        memset(nc_fast_ptr(TABLE), 0xcc, 0x80);
        if (!compare_all(arguments(counts[i], TABLE, 0, 0), INIT_MALLOC, nc_psx2_spu_init_malloc))
            return false;
    }
    const u32 sizes[] = {0, 1, 0x100, 0x1000, 0x7c000, 0x7f000, 0x80000};
    for (unsigned reserved = 0; reserved < 2; reserved++)
        for (unsigned count = 1; count <= 4; count += 3)
            for (unsigned step = 0; step < 4; step++) {
                MEM_W32(MALLOC_RESERVED, reserved);
                MEM_W32(MALLOC_RESERVE, 0xf000);
                MEM_W32(ALIGN_MASK, 7);
                init_table(count, 3);
                /* Allocate some blocks first, then free the second one. */
                for (unsigned k = 0; k < step; k++) {
                    nc_cpu = arguments(0x2000 + 0x800 * k, 0, 0, 1 << 16);
                    interp_call(&nc_cpu, MALLOC);
                }
                if (step >= 2)
                    MEM_W32(TABLE + 8, MEM_R32(TABLE + 8) | 0x80000000u);
                for (unsigned s = 0; s < sizeof sizes / sizeof sizes[0]; s++)
                    if (!compare_all(arguments(sizes[s], 0, 0, 0), MALLOC, nc_psx2_spu_malloc)) {
                        fprintf(stderr,
                                "SpuMalloc reserved %u count %u step %u size %x budget %d\n",
                                reserved, count, step, sizes[s], compare_failed_budget);
                        return false;
                    }
            }
    /* Prepared tables: free blocks to merge, empty and unsorted entries. */
    const u32 tables[][12] = {
        {0x80001010, 0x100, 0x80001110, 0x200, 0x00001310, 0x100, 0x40001410, 0x1000},
        {0x00002000, 0x100, 0x00001010, 0x100, 0x80003000, 0, 0x40004000, 0x1000},
        {0x00001010, 0x100, 0x80001110, 0x100, 0x80001210, 0x100, 0x40001310, 0x2000},
        {0x80001010, 0x100, 0x2fffffff, 0, 0x00001110, 0x10, 0x40001200, 0x10},
        {0x40001010, 0x7000},
    };
    const u32 lasts[] = {3, 3, 3, 3, 0};
    for (unsigned t = 0; t < sizeof tables / sizeof tables[0]; t++) {
        memset(nc_fast_ptr(TABLE), 0, 0x80);
        for (unsigned k = 0; k < 12; k++)
            MEM_W32(TABLE + 4 * k, tables[t][k]);
        MEM_W32(0x8008e384, TABLE);
        MEM_W32(MALLOC_LAST, lasts[t]);
        if (!compare_all(arguments(0, 0, 0, 0), GC, nc_psx2_spu_collect_garbage) ||
            !compare_all(arguments(0x100, 0, 0, 0), MALLOC, nc_psx2_spu_malloc)) {
            fprintf(stderr, "_spu_gcSPU table %u budget %d\n", t, compare_failed_budget);
            return false;
        }
    }
    MEM_W32(MALLOC_LAST, UINT32_MAX);
    return compare_all(arguments(0, 0, 0, 0), GC, nc_psx2_spu_collect_garbage);
}

/* --- rules (no disc) ------------------------------------------------------------------- */

static bool rules(void) {
    bool (*const routines[])(CPUState *) = {
        nc_psx2_spu_set_transfer_mode,
        nc_psx2_spu_set_transfer_start,
        nc_psx2_spu_is_transfer_completed,
        nc_psx2_spu_read,
        nc_psx2_spu_set_mute,
        nc_psx2_spu_set_key,
        nc_psx2_spu_get_key_status,
        nc_psx2_spu_note_to_pitch,
        nc_psx2_spu_pitch_to_note,
        nc_psx2_spu_set_voice_attr,
        nc_psx2_spu_init_malloc,
        nc_psx2_spu_malloc,
        nc_psx2_spu_collect_garbage,
        nc_psx2_snd_set_mute,
        nc_psx2_spu_init,
        nc_psx2_spu_write_by_io,
        nc_psx2_spu_transfer,
        nc_psx2_spu_set_common_attr,
        snd_off,
        snd_on,
    };
    for (unsigned i = 0; i < sizeof routines / sizeof routines[0]; i++) {
        nc_cpu = arguments(1, 2, 3, 0);
        CPUState before = nc_cpu;
        if (routines[i](&nc_cpu) || memcmp(&before, &nc_cpu, sizeof before)) {
            fprintf(stderr, "routine %u ran without a cycle\n", i);
            return false;
        }
    }
    /* The centre note at the centre pitch is 0x1000; an octave up doubles it. */
    nc_cpu = arguments(60, 0, 60, 1000);
    nc_cpu.r[7] = 0;
    MEM_W16(0x8008e680, 0x1000); /* semitone 0, octave 5 */
    if (!nc_psx2_spu_note_to_pitch(&nc_cpu) || nc_cpu.r[2] != 0x1000)
        return false;
    nc_cpu = arguments(60, 0, 72, 1000);
    nc_cpu.r[7] = 0;
    if (!nc_psx2_spu_note_to_pitch(&nc_cpu) || nc_cpu.r[2] != 0x2000)
        return false;
    /* SpuInitMalloc builds the terminator covering sound RAM above 0x1010. */
    MEM_W32(ADDRESS_SHIFT, 3);
    nc_cpu = arguments(4, TABLE, 0, 1000);
    if (!nc_psx2_spu_init_malloc(&nc_cpu) || nc_cpu.r[2] != 4 || MEM_R32(TABLE) != 0x40001010u ||
        MEM_R32(TABLE + 4) != 0x80000u - 0x1010u)
        return false;
    nc_cpu = arguments(0, TABLE, 0, 1000);
    return nc_psx2_spu_init_malloc(&nc_cpu) && nc_cpu.r[2] == 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        bool pass = rules();
        if (!pass)
            fprintf(stderr, "psx2_spu rules failed\n");
        return pass ? 0 : 1;
    }
    FILE *file = fopen(argv[1], "rb");
    if (!file)
        return 77;
    fclose(file);
    ExecInfo exe;
    if (!disc_open(argv[1]) || !exe_load("cdrom:\\PSX2.EXE;1", &exe))
        return 1;
    StateIO pristine = {0};
    cpu_serialize(&pristine);
    const struct {
        const char *name;
        bool (*check)(void);
    } checks[] = {
        {"transfer settings", check_transfer_settings},
        {"transfer completed", check_transfer_completed},
        {"SpuRead", check_read},
        {"mute", check_mute},
        {"keys", check_keys},
        {"pitch", check_pitch},
        {"voice attributes", check_voice_attr},
        {"allocator", check_allocator},
    };
    bool pass = true;
    for (unsigned i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        pristine.loading = true;
        pristine.pos = 0;
        cpu_serialize(&pristine);
        if (!checks[i].check()) {
            fprintf(stderr, "psx2_spu: %s failed\n", checks[i].name);
            pass = false;
        }
    }
    pristine.loading = true;
    pristine.pos = 0;
    cpu_serialize(&pristine);
    pass = pass && check_spu_initialization(&psx2_spu);
    pass = pass && check_spu_common_attributes(0x8007d2b0, REGISTERS, nc_psx2_spu_set_common_attr);
    pass = pass && check_spu_fifo_write(&psx2_spu);
    pass = pass && check_spu_transfer_command(&psx2_spu);
    free(pristine.buf);
    disc_close();
    if (!pass)
        fprintf(stderr, "psx2_spu: driver core failed\n");
    return pass ? 0 : 1;
}
