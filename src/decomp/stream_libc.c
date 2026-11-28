#include "decomp/stream_libc.h"
#include "decomp/bios_service.h"
#include "decomp/jump_context.h"
#include "decomp/sdk_ctype.h"
#include "decomp/sdk_formatter.h"
#include "decomp/sdk_putchar.h"
#include "decomp/sdk_string.h"

typedef struct {
    u32 char_class, column; /* the ctype table and putchar's output column */
    u32 put_char, write, append, string_length;
    PrintLayout print;
} StreamLibcLayout;

#define STREAM_LIBC(shift, strings)                                                                \
    {                                                                                              \
        .char_class = 0x8002718d - (shift),                                                        \
        .column = 0x8003abdc - (shift),                                                            \
        .put_char = 0x8001ae40 - (shift),                                                          \
        .write = 0x8001af04 - (shift),                                                             \
        .append = 0x8001a5ac - (shift),                                                            \
        .string_length = 0x8001a698 - (shift),                                                     \
        .print =                                                                                   \
            {                                                                                      \
                .entry = 0x8001a704 - (shift),                                                     \
                .lower_digits = 0x8001810c - (strings),                                            \
                .null_string = 0x80018120 - (strings),                                             \
                .upper_digits = 0x80018128 - (strings),                                            \
                .conversions = 0x8001813c - (strings),                                             \
                .char_class = 0x8002718d - (shift),                                                \
                .put_char = 0x8001ae40 - (shift),                                                  \
                .find_byte = 0x8001adf0 - (shift),                                                 \
                .string_length = 0x8001a698 - (shift),                                             \
            },                                                                                     \
    }

/* STREAM2/3 code, data and bss start 0x28 bytes earlier, their read-only strings 0x14. */
static const StreamLibcLayout stream_libc[3] = {
    STREAM_LIBC(0, 0),
    STREAM_LIBC(0x28, 0x14),
    STREAM_LIBC(0x28, 0x14),
};

bool nc_stream_change_case(CPUState *c, unsigned stream, bool uppercase) {
    return sdk_change_case(c, uppercase, stream_libc[stream].char_class);
}

bool nc_stream_put_char(CPUState *c, unsigned stream) {
    const StreamLibcLayout *l = &stream_libc[stream];
    return sdk_putchar(c, l->put_char, l->write, l->column, l->char_class);
}

bool nc_stream_format_output(CPUState *c, unsigned stream) {
    return sdk_format_output(c, &stream_libc[stream].print);
}

bool nc_stream_copy_string(CPUState *c) {
    return sdk_strcpy(c);
}

bool nc_stream_append_string(CPUState *c, unsigned stream) {
    return sdk_strcat(c, stream_libc[stream].append, stream_libc[stream].string_length);
}

/* InitHeap is BIOS A0:39. */
bool nc_stream_bios_init_heap(CPUState *c) {
    return bios_service(c, 0xa0, 0x39);
}

void nc_stream_longjmp(CPUState *c) {
    restore_jump_context(c);
}
