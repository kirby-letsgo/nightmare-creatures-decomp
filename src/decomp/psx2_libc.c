/* PSX2.EXE (the game): Psy-Q C library, BIOS stubs and the memory card library. Most of it is
 * the code PSX.EXE and CREDITS.EXE link, through the shared routines; rand, strchr and strncpy
 * appear in no other executable. */

#include "decomp/psx2_libc.h"
#include "decomp/bios_service.h"
#include "decomp/guest_ops.h"
#include "decomp/jump_context.h"
#include "decomp/sdk_card.h"
#include "decomp/sdk_ctype.h"
#include "decomp/sdk_formatter.h"
#include "decomp/sdk_putchar.h"
#include "decomp/sdk_sprintf.h"
#include "decomp/sdk_string.h"

enum {
    PSX2_CHAR_CLASS = 0x80088a0d,
    PSX2_PUT_CHAR = 0x800733a0,
    PSX2_WRITE = 0x80073ddc,
    PSX2_COLUMN = 0x8008f208,
    PSX2_STRCAT = 0x8007297c,
    PSX2_STRLEN = 0x80072b00,
    PSX2_RAND_SEED = 0x8008f204,
};

bool nc_psx2_sprintf(CPUState *c) {
    static const SprintfLayout layout = {
        .entry = 0x80073454,
        .defaults = 0x80088a90,
        .conversions = 0x80019744,
        .upper_digits = 0x8001971c,
        .lower_digits = 0x80019730,
        .string_length = PSX2_STRLEN,
        .find_byte = 0x80073350,
        .move_bytes = 0x80073cb0,
    };
    return sdk_sprintf(c, &layout);
}

bool nc_psx2_format_output(CPUState *c) {
    static const PrintLayout layout = {
        .entry = 0x80072c64,
        .lower_digits = 0x80019508,
        .null_string = 0x8001951c,
        .upper_digits = 0x80019524,
        .conversions = 0x80019538,
        .char_class = PSX2_CHAR_CLASS,
        .put_char = PSX2_PUT_CHAR,
        .find_byte = 0x80073350,
        .string_length = PSX2_STRLEN,
    };
    return sdk_format_output(c, &layout);
}

bool nc_psx2_put_char(CPUState *c) {
    return sdk_putchar(c, PSX2_PUT_CHAR, PSX2_WRITE, PSX2_COLUMN, PSX2_CHAR_CLASS);
}

bool nc_psx2_change_case(CPUState *c, bool uppercase) {
    return sdk_change_case(c, uppercase, PSX2_CHAR_CLASS);
}

bool nc_psx2_strcpy(CPUState *c) {
    return sdk_strcpy(c);
}

bool nc_psx2_strcat(CPUState *c) {
    return sdk_strcat(c, PSX2_STRCAT, PSX2_STRLEN);
}

void nc_psx2_longjmp(CPUState *c) {
    restore_jump_context(c);
}

bool nc_psx2_bios_service(CPUState *c, u32 table, u32 service) {
    return bios_service(c, table, service);
}

/* rand: the ANSI linear congruential generator, seed = seed * 0x41c64e6d + 12345, returning
 * bits 16-30 of the new seed. */
bool nc_psx2_rand(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, 3, 0x41c60000);
    load_word_hi(c, 2, PSX2_RAND_SEED);
    set_reg(c, 3, 0x41c64e6d);
    nc_mult(c, R(2), R(3));
    guest_nop(c);
    set_reg(c, 2, c->lo);
    set_reg(c, 2, R(2) + 0x3039);
    store_word_at(c, PSX2_RAND_SEED, R(2));
    set_reg(c, 2, R(2) >> 16);
    R(2) &= 0x7fff;
    guest_return(c);
    return true;
}

/* strchr(s, c): the first byte equal to (u8)c, including the terminator when c is zero; a
 * null string or a miss returns zero. */
bool nc_psx2_strchr(CPUState *c) {
    if (c->budget <= 1)
        return false;
    set_reg(c, 2, R(4));
    bool found = false;
    if (!guest_branch(c, R(2) == 0)) {
        set_reg(c, 5, R(5) & 0xff);
        for (;;) {
            load_byte(c, 3, R(2));
            guest_nop(c);
            if (guest_branch(c, R(3) == R(5))) {
                found = true;
                break;
            }
            bool more = R(3) != 0;
            R(2) += 1;
            if (!guest_branch(c, more))
                break;
        }
    }
    if (!found)
        set_reg(c, 2, 0);
    guest_return(c);
    return true;
}

/* strncpy(dst, src, n): copies up to n bytes and pads with zeros after the terminator. A null
 * dst or src returns zero; otherwise dst. The routine allocates an unused 8-byte frame. */
bool nc_psx2_strncpy(CPUState *c) {
    if (c->budget <= 2)
        return false;
    bool fail = R(4) == 0;
    R(29) -= 8;
    if (!guest_branch(c, fail)) {
        bool has_source = R(5) != 0;
        R(3) = 0;
        fail = !guest_branch(c, has_source);
    }
    if (fail) {
        R(2) = 0;
        guest_branch(c, true); /* j to the epilogue */
    } else {
        bool empty = (s32)R(6) <= 0;
        R(7) = R(4);
        bool padded = false;
        if (!guest_branch(c, empty)) {
            for (;;) {
                load_byte(c, 2, R(5));
                set_reg(c, 5, R(5) + 1);
                store_byte(c, R(4), R(2));
                bool copied = R(2) != 0;
                R(4) += 1;
                if (guest_branch(c, copied)) {
                    set_reg(c, 3, R(3) + 1);
                    set_reg(c, 2, (s32)R(3) < (s32)R(6));
                    if (guest_branch(c, R(2) != 0))
                        continue;
                    break;
                }
                /* The terminator was copied: pad the rest of the n bytes. */
                R(3) += 1;
                guest_branch(c, true);
                for (;;) {
                    set_reg(c, 2, (s32)R(3) < (s32)R(6));
                    bool pad = R(2) != 0;
                    R(3) += 1;
                    if (!guest_branch(c, pad))
                        break;
                    store_byte(c, R(4), 0);
                    set_reg(c, 4, R(4) + 1);
                }
                R(2) = R(7);
                guest_branch(c, true); /* j to the epilogue */
                padded = true;
                break;
            }
        }
        if (!padded)
            set_reg(c, 2, R(7));
    }
    set_reg(c, 29, R(29) + 8);
    guest_return(c);
    return true;
}

static const CardLayout psx2_card = {
    .enter_critical = 0x80073d8c,
    .exit_critical = 0x80073d9c,
    .clear_pad = 0x80073e3c,
    .flush_cache = 0x80073fc4,
    .bios_init = 0x80081580,
    .bios_start = 0x80081590,
    .bios_stop = 0x800815a0,
    .new_card = 0x8008146c,
    .card_write = 0x800814b4,
    .patch_card = 0x80081608,
    .patch_card2 = 0x800816c0,
    .exit_card = 0x80081750,
    .saved_ra = 0x8008f008,
    .exit_saved_ra = 0x8008f018,
    .card_code = 0x800815b0,
    .card_code_end = 0x800815c4,
    .patch_slot = 0x8008f00c,
    .swap_code = 0x80081690,
    .swap_code_end = 0x800816a4,
    .exit_code = 0x800817b8,
    .exit_code_end = 0x800817c4,
};

bool nc_psx2_init_card(CPUState *c) {
    return sdk_init_card(c, 0x800814c4, &psx2_card);
}

bool nc_psx2_start_card(CPUState *c) {
    return sdk_start_card(c, 0x80081518, &psx2_card);
}

bool nc_psx2_stop_card(CPUState *c) {
    return sdk_stop_card(c, 0x80081550, &psx2_card);
}

bool nc_psx2_card_clear(CPUState *c) {
    return sdk_card_clear(c, 0x8008147c, &psx2_card);
}

bool nc_psx2_patch_card(CPUState *c) {
    return sdk_patch_card(c, &psx2_card);
}

bool nc_psx2_patch_card2(CPUState *c) {
    return sdk_patch_card2(c, &psx2_card);
}

bool nc_psx2_exit_card(CPUState *c) {
    return sdk_exit_card(c, &psx2_card);
}
