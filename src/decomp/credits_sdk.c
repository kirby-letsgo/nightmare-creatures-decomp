#include "decomp/bios_service.h"
#include "decomp/byte_scan.h"
#include "decomp/cd_control.h"
#include "decomp/cd_file.h"
#include "decomp/cd_init.h"
#include "decomp/cd_interrupt_callback.h"
#include "decomp/cd_irq.h"
#include "decomp/cd_play.h"
#include "decomp/cd_position.h"
#include "decomp/cd_read.h"
#include "decomp/cd_read_retry.h"
#include "decomp/cd_read_sync.h"
#include "decomp/cd_sector_dma.h"
#include "decomp/cd_state.h"
#include "decomp/cd_volume.h"
#include "decomp/credits.h"
#include "decomp/guest_ops.h"
#include "decomp/interrupt_dispatch.h"
#include "decomp/interrupt_driver.h"
#include "decomp/jump_context.h"
#include "decomp/sdk_ctype.h"
#include "decomp/sdk_formatter.h"
#include "decomp/sdk_gpu.h"
#include "decomp/sdk_pad_init.h"
#include "decomp/sdk_printf.h"
#include "decomp/sdk_putchar.h"
#include "decomp/sdk_puts.h"
#include "decomp/sdk_string.h"
#include "decomp/spu_common_attr.h"
#include "decomp/spu_driver.h"
#include "decomp/vblank_wait.h"
#include "decomp/vsync.h"

/* The credits copy routine advances one byte at a time, even when the two
 * ranges overlap. A null destination or a nonpositive count skips the loop. */
bool nc_credits_copy_bytes(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool has_destination = R(4) != 0;
    R(2) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (has_destination) {
        bool copying = (s32)R(6) > 0;
        R(3) = R(4);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        while (copying) {
            R(2) = MEM_R8(R(5));
            NC_POLL(c, NC_LOAD_CYCLES);
            R(5)++;
            NC_POLL(c, NC_INSN_CYCLES);
            R(6)--;
            NC_POLL(c, NC_INSN_CYCLES);
            MEM_W8(R(4), (u8)R(2));
            NC_POLL(c, NC_INSN_CYCLES);
            copying = (s32)R(6) > 0;
            R(4)++;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
        }
        R(2) = R(3);
        NC_POLL(c, NC_INSN_CYCLES);
    }
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* A nonpositive count returns zero; a positive count returns the starting
 * address and leaves a0 just beyond the filled bytes. */
bool nc_credits_fill_bytes(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool has_destination = R(4) != 0;
    R(2) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (has_destination) {
        bool filling = (s32)R(6) > 0;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (filling) {
            R(2) = R(4);
            NC_POLL(c, NC_INSN_CYCLES);
            do {
                MEM_W8(R(4), (u8)R(5));
                NC_POLL(c, NC_INSN_CYCLES);
                R(6)--;
                NC_POLL(c, NC_INSN_CYCLES);
                filling = (s32)R(6) > 0;
                R(4)++;
                NC_POLL(c, 2 * NC_INSN_CYCLES);
            } while (filling);
        }
    }
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_string_length(CPUState *c) {
    return sdk_string_length(c);
}

bool nc_credits_append_string(CPUState *c) {
    return sdk_strcat(c, 0x80019988, 0x80019a30);
}

bool nc_credits_format_output(CPUState *c) {
    static const PrintLayout layout = {
        .entry = 0x80019a9c,
        .lower_digits = 0x800180e4,
        .null_string = 0x800180f8,
        .upper_digits = 0x80018100,
        .conversions = 0x80018114,
        .char_class = 0x80023375,
        .put_char = 0x8001a1d8,
        .find_byte = 0x8001a188,
        .string_length = 0x80019a30,
    };
    return sdk_format_output(c, &layout);
}

bool nc_credits_printf(CPUState *c) {
    return sdk_printf(c, 0x80019a9c, 0x80019a8c);
}

bool nc_credits_change_case(CPUState *c, bool uppercase) {
    return sdk_change_case(c, uppercase, 0x80023375);
}

bool nc_credits_put_char(CPUState *c) {
    return sdk_putchar(c, 0x8001a1d8, 0x8001a29c, 0x80024ce8, 0x80023375);
}

bool nc_credits_vsync(CPUState *c) {
    return sdk_vsync(c, 0x80023400, 0x800244d4, 0x8001a454, 0x8001a59c);
}

bool nc_credits_wait_vblank(CPUState *c) {
    static const VBlankWaitLayout layout = {
        .entry = 0x8001a59c,
        .frame = 0x800244d4,
        .message = 0x800182f8,
        .puts_entry = 0x8001a638,
        .clear_pad = 0x8001a2ac,
        .clear_rcnt = 0x8001a688,
    };
    return wait_vblank(c, &layout);
}

bool nc_credits_put_string(CPUState *c) {
    return sdk_puts(c, 0x80018308, 0x8001a1d8, 0x8001a664);
}

bool nc_credits_find_byte(CPUState *c) {
    return sdk_find_byte(c);
}

/* Psy-Q packet constructors write the DMA word count and GP0 opcode.
 * A polyline also needs a terminator in its last word. */
bool nc_credits_init_primitive(CPUState *c, NcCreditsPrimitive primitive) {
    static const struct {
        u8 words, opcode;
    } packets[] = {
        [NC_POLY_F3] = {4, 0x20},    [NC_POLY_FT3] = {7, 0x24},  [NC_POLY_G3] = {6, 0x30},
        [NC_POLY_GT3] = {9, 0x34},   [NC_POLY_F4] = {5, 0x28},   [NC_POLY_FT4] = {9, 0x2c},
        [NC_POLY_G4] = {8, 0x38},    [NC_POLY_GT4] = {12, 0x3c}, [NC_SPRT8] = {3, 0x74},
        [NC_SPRT16] = {3, 0x7c},     [NC_SPRT] = {4, 0x64},      [NC_TILE1] = {2, 0x68},
        [NC_TILE8] = {2, 0x70},      [NC_TILE16] = {2, 0x78},    [NC_TILE] = {3, 0x60},
        [NC_LINE_F2] = {3, 0x40},    [NC_LINE_G2] = {4, 0x50},   [NC_LINE_F3] = {5, 0x48},
        [NC_LINE_G3] = {7, 0x58},    [NC_LINE_F4] = {6, 0x4c},   [NC_LINE_G4] = {9, 0x5c},
        [NC_BLOCK_FILL] = {3, 0x02},
    };
    const u8 opcode = packets[primitive].opcode, words = packets[primitive].words;
    const bool polyline = (opcode & 0xe8) == 0x48;
    if (c->budget <= 0)
        return false;
    if (polyline) {
        set_reg(c, 3, 0x55550000);
        set_reg(c, 3, 0x55555555);
    }
    set_reg(c, 2, words);
    store_byte(c, R(4) + 3, R(2));
    set_reg(c, 2, opcode);
    if (polyline) {
        store_byte(c, R(4) + 7, R(2));
        MEM_W32(R(4) + 4 * words, R(3));
    } else {
        MEM_W8(R(4) + 7, (u8)R(2));
    }
    guest_return(c);
    return true;
}

/* SetSemiTrans and SetShadeTex change a single bit of the GP0 opcode. */
bool nc_credits_packet_flag(CPUState *c, u8 mask) {
    if (c->budget <= 0)
        return false;
    const bool enable = R(5) != 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    load_byte(c, 2, R(4) + 7);
    if (enable) {
        R(2) |= mask; /* in the delay slot of the jump to the store */
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } else {
        guest_nop(c);
        set_reg(c, 2, R(2) & (u8)~mask);
    }
    MEM_W8(R(4) + 7, (u8)R(2));
    guest_return(c);
    return true;
}

bool nc_credits_prepend_packets(CPUState *c, bool range) {
    if (c->budget <= 0)
        return false;
    const unsigned address_mask = range ? 7 : 6, size_mask = range ? 8 : 7;
    const u32 last = range ? R(6) : R(5);
    set_reg(c, address_mask, 0x00ff0000);
    set_reg(c, address_mask, 0x00ffffff);
    set_reg(c, size_mask, 0xff000000);
    load_word(c, 3, last);
    load_word(c, 2, R(4));
    set_reg(c, 3, R(3) & R(size_mask));
    set_reg(c, 2, R(2) & R(address_mask));
    set_reg(c, 3, R(3) | R(2));
    store_word(c, last, R(3));
    /* Read the head again: the tail can alias it. */
    load_word(c, 2, R(4));
    set_reg(c, 5, R(5) & R(address_mask));
    set_reg(c, 2, R(2) & R(size_mask));
    set_reg(c, 2, R(2) | R(5));
    MEM_W32(R(4), R(2));
    guest_return(c);
    return true;
}

bool nc_credits_packet_link(CPUState *c, bool check_end) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 3, 0x00ff0000);
    load_word(c, 2, R(4));
    set_reg(c, 3, 0x00ffffff);
    set_reg(c, 2, R(2) & R(3));
    if (check_end) {
        set_reg(c, 2, R(2) ^ R(3));
        R(2) = R(2) < 1;
    } else {
        set_reg(c, 3, 0x80000000);
        R(2) |= R(3);
    }
    guest_return(c);
    return true;
}

bool nc_credits_link_packets(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 6, 0x00ff0000);
    set_reg(c, 6, 0x00ffffff);
    set_reg(c, 3, 0xff000000);
    load_word(c, 2, R(4));
    set_reg(c, 5, R(5) & R(6));
    set_reg(c, 2, R(2) & R(3));
    set_reg(c, 2, R(2) | R(5));
    MEM_W32(R(4), R(2));
    guest_return(c);
    return true;
}

static const NcGpuLayout credits_gpu = {
    .strings = 0x800183a8,
    .code = 0x8001b414,
    .data = 0x80024550,
    .bss = 0x80024cec,
    .queue = 0x80027488,
    .memcpy = 0x80019928,
    .printf = 0x80019a60,
    .vsync = 0x8001a454,
    .reset_callback = 0x8001a698,
    .dma_callback = 0x8001a6f8,
    .set_intr_mask = 0x8001a814,
};

bool nc_credits_draw_mode_word(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_address(c, 2, 0x80024558);
    load_byte(c, 2, R(2));
    guest_nop(c);
    set_reg(c, 2, R(2) - 1);
    set_reg(c, 2, R(2) < 2); /* graphics type 1 or 2 */
    const bool alternate = R(2) != 0;
    guest_branch(c, alternate);
    const bool dither = R(5) != 0;
    R(3) = 0xe1000000;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (dither)
        set_reg(c, 3, R(3) | (alternate ? 0x800 : 0x200));
    const bool display = R(4) != 0;
    R(2) = R(6) & (alternate ? 0x27ff : 0x9ff);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (display) {
        if (alternate) {
            R(2) |= 0x1000; /* in the delay slot of the jump to the return */
            NC_POLL(c, 2 * NC_INSN_CYCLES);
        } else {
            set_reg(c, 2, R(2) | 0x400);
        }
    }
    R(2) = R(3) | R(2);
    guest_return(c);
    return true;
}

bool nc_credits_draw_tpage(CPUState *c) {
    return sdk_gpu_draw_tpage(c, &credits_gpu);
}

bool nc_credits_draw_corner(CPUState *c, bool bottom_right) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 4, R(4) << 16);
    set_reg(c, 4, (u32)((s32)R(4) >> 16));
    bool negative = (s32)R(4) < 0;
    R(2) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (!negative) {
        set_address(c, 2, 0x8002455c);
        load_half(c, 2, R(2));
        guest_nop(c);
        set_reg(c, 2, R(2) << 16);
        set_reg(c, 2, (u32)((s32)R(2) >> 16));
        set_reg(c, 6, R(2) - 1);
        set_reg(c, 2, (s32)R(6) < (s32)R(4));
        const bool clamp = R(2) != 0;
        R(2) = R(4);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (clamp) {
            set_reg(c, 4, R(6));
            set_reg(c, 2, R(4));
        }
    }
    set_reg(c, 4, R(2));
    set_reg(c, 2, R(5) << 16);
    set_reg(c, 3, (u32)((s32)R(2) >> 16));
    negative = (s32)R(3) < 0;
    R(5) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (!negative) {
        set_address(c, 2, 0x8002455e);
        load_half(c, 2, R(2));
        guest_nop(c);
        set_reg(c, 2, R(2) << 16);
        set_reg(c, 2, (u32)((s32)R(2) >> 16));
        set_reg(c, 5, R(2) - 1);
        set_reg(c, 2, (s32)R(5) < (s32)R(3));
        const bool clamp = R(2) != 0;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (clamp)
            set_reg(c, 3, R(5));
        set_reg(c, 5, R(3));
    }
    set_address(c, 2, 0x80024558);
    load_byte(c, 2, R(2));
    guest_nop(c);
    set_reg(c, 2, R(2) - 1);
    set_reg(c, 2, R(2) < 2); /* graphics type 1 or 2 */
    const bool wide = R(2) != 0;
    R(3) = R(5) & 0xfff;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (wide) {
        set_reg(c, 3, R(3) << 12);
        set_reg(c, 2, R(4) & 0xfff);
    } else {
        set_reg(c, 3, R(5) & 0x3ff);
        set_reg(c, 3, R(3) << 10);
        R(2) = R(4) & 0x3ff;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    }
    set_reg(c, 4, bottom_right ? 0xe4000000u : 0xe3000000u);
    set_reg(c, 2, R(2) | R(4));
    R(2) = R(3) | R(2);
    guest_return(c);
    return true;
}

bool nc_credits_draw_area_packet(CPUState *c) {
    return sdk_gpu_draw_area_packet(c, &credits_gpu);
}

bool nc_credits_sync_gpu_queue(CPUState *c) {
    return sdk_gpu_sync_gpu_queue(c, &credits_gpu);
}

bool nc_credits_clear_gpu_rectangle(CPUState *c) {
    return sdk_gpu_clear_gpu_rectangle(c, &credits_gpu);
}

bool nc_credits_upload_gpu_image(CPUState *c) {
    return sdk_gpu_upload_gpu_image(c, &credits_gpu);
}

bool nc_credits_read_gpu_image(CPUState *c) {
    return sdk_gpu_read_gpu_image(c, &credits_gpu);
}

bool nc_credits_reset_gpu_driver(CPUState *c) {
    return sdk_gpu_reset_gpu_driver(c, &credits_gpu);
}

bool nc_credits_check_queue_alarm(CPUState *c) {
    return sdk_gpu_check_queue_alarm(c, &credits_gpu);
}

bool nc_credits_execute_gpu_queue(CPUState *c) {
    return sdk_gpu_execute_gpu_queue(c, &credits_gpu);
}

bool nc_credits_submit_gpu_command(CPUState *c) {
    return sdk_gpu_submit_gpu_command(c, &credits_gpu);
}

bool nc_credits_draw_offset_word(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_address(c, 2, 0x80024558);
    load_byte(c, 2, R(2));
    guest_nop(c);
    set_reg(c, 2, R(2) - 1);
    set_reg(c, 2, R(2) < 2); /* graphics type 1 or 2 */
    const bool wide = R(2) != 0;
    R(3) = R(5) & 0xfff;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (wide) {
        set_reg(c, 3, R(3) << 12);
        set_reg(c, 2, R(4) & 0xfff);
    } else {
        set_reg(c, 3, R(5) & 0x7ff);
        set_reg(c, 3, R(3) << 11);
        R(2) = R(4) & 0x7ff;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    }
    set_reg(c, 4, 0xe5000000u);
    set_reg(c, 2, R(2) | R(4));
    R(2) = R(3) | R(2);
    guest_return(c);
    return true;
}

bool nc_credits_draw_offset_packet(CPUState *c) {
    return sdk_gpu_draw_offset_packet(c, &credits_gpu);
}

bool nc_credits_texture_window_word(CPUState *c) {
    return sdk_gpu_texture_window_word(c);
}

bool nc_credits_set_draw_env(CPUState *c) {
    return sdk_gpu_set_draw_env(c, &credits_gpu);
}

bool nc_credits_draw_mode_packet(CPUState *c) {
    return sdk_gpu_draw_mode_packet(c, &credits_gpu);
}

bool nc_credits_dump_texture_page(CPUState *c) {
    return sdk_gpu_dump_texture_page(c, &credits_gpu);
}

bool nc_credits_video_mode(CPUState *c, bool replace) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, 0x80024504);
    if (replace)
        store_word_at(c, 0x80024504, R(4));
    guest_return(c);
    return true;
}

bool nc_credits_dump_draw(CPUState *c) {
    return sdk_gpu_dump_draw(c, &credits_gpu);
}

bool nc_credits_dump_display(CPUState *c) {
    return sdk_gpu_dump_display(c, &credits_gpu);
}

bool nc_credits_check_rect(CPUState *c) {
    return sdk_gpu_check_rect(c, &credits_gpu);
}

bool nc_credits_clear_image(CPUState *c) {
    return sdk_gpu_clear_image(c, &credits_gpu);
}

bool nc_credits_clear_image2(CPUState *c) {
    return sdk_gpu_clear_image2(c, &credits_gpu);
}

bool nc_credits_load_image(CPUState *c) {
    return sdk_gpu_load_image(c, &credits_gpu);
}

bool nc_credits_store_image(CPUState *c) {
    return sdk_gpu_store_image(c, &credits_gpu);
}

bool nc_credits_put_display_env(CPUState *c) {
    return sdk_gpu_put_display_env(c, &credits_gpu);
}

bool nc_credits_put_draw_env(CPUState *c) {
    return sdk_gpu_put_draw_env(c, &credits_gpu);
}

bool nc_credits_draw_otag_env(CPUState *c) {
    return sdk_gpu_draw_otag_env(c, &credits_gpu);
}

bool nc_credits_draw_otag(CPUState *c) {
    return sdk_gpu_draw_otag(c, &credits_gpu);
}

bool nc_credits_draw_sync(CPUState *c) {
    return sdk_gpu_draw_sync(c, &credits_gpu);
}

bool nc_credits_reset_graph(CPUState *c) {
    return sdk_gpu_reset_graph(c, &credits_gpu);
}

bool nc_credits_set_graph_reverse(CPUState *c) {
    return sdk_gpu_set_graph_reverse(c, &credits_gpu);
}

bool nc_credits_graph_status(CPUState *c, bool debug_level) {
    if (c->budget <= 0)
        return false;
    const u32 address = debug_level ? 0x8002455a : 0x80024558;
    set_reg(c, 2, guest_hi(address));
    load_byte(c, 2, address);
    guest_return(c);
    return true;
}

bool nc_credits_texture_page(CPUState *c) {
    return sdk_gpu_texture_page(c, &credits_gpu);
}

bool nc_credits_default_draw(CPUState *c) {
    return sdk_gpu_default_draw(c, &credits_gpu);
}

bool nc_credits_read_environment(CPUState *c, bool display) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(16));
    set_reg(c, 16, R(4));
    set_address(c, 5, display ? 0x800245c4 : 0x80024568);
    store_word(c, R(29) + 20, R(31));
    R(31) = display ? 0x8001cffc : 0x8001cb14;
    R(6) = display ? 20 : 92;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    NC_FN_ENTER(c, 0x80019928);
    nc_credits_copy_bytes(c);

    R(2) = R(16);
    NC_POLL(c, NC_INSN_CYCLES);
    R(31) = MEM_R32(R(29) + 20);
    NC_POLL(c, NC_LOAD_CYCLES);
    R(16) = MEM_R32(R(29) + 16);
    NC_POLL(c, NC_LOAD_CYCLES);
    R(29) += 24;
    NC_POLL(c, NC_INSN_CYCLES);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* Probe GPU revision with GP1(10h), then test draw-mode bit 12 on older GPUs. */
bool nc_credits_gpu_version(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 3, 0x10000000);
    load_word_hi(c, 2, 0x8002462c);
    set_reg(c, 3, R(3) | 7);
    store_word(c, R(2), R(3));
    load_word_hi(c, 5, 0x80024628);
    set_reg(c, 3, 0x00ff0000);
    load_word(c, 2, R(5));
    set_reg(c, 3, R(3) | 0xffff);
    set_reg(c, 2, R(2) & R(3));
    set_reg(c, 3, 2);
    const bool version2 = R(2) == R(3);
    R(3) = 0xe1000000;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (version2) {
        set_reg(c, 2, R(4) & 8);
        const bool extended = R(2) != 0;
        R(4) = 0x09000000;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (extended) {
            set_reg(c, 4, R(4) | 1);
            load_word_hi(c, 3, 0x8002462c);
            set_reg(c, 2, 4);
            store_word(c, R(3), R(4));
            NC_POLL(c, 2 * NC_INSN_CYCLES);
        } else {
            set_reg(c, 2, 3);
        }
    } else {
        load_word_hi(c, 2, 0x8002462c);
        guest_nop(c);
        load_word(c, 2, R(2));
        set_reg(c, 3, R(3) | 0x1000);
        set_reg(c, 2, R(2) & 0x3fff);
        set_reg(c, 2, R(2) | R(3));
        store_word(c, R(5), R(2));
        load_word_hi(c, 2, 0x80024628);
        load_word_hi(c, 3, 0x8002462c);
        load_word(c, 2, R(2)); /* GPUREAD before the status check */
        load_word(c, 2, R(3));
        guest_nop(c);
        set_reg(c, 2, R(2) & 0x1000);
        const bool supported = R(2) != 0;
        R(2) = R(4) & 8;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (!supported) {
            R(2) = 0;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
        } else {
            const bool extended = R(2) != 0;
            R(2) = 0x20000000;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            if (extended) {
                set_reg(c, 2, R(2) | 0x504);
                store_word(c, R(3), R(2));
                R(2) = 2;
            } else {
                R(2) = 1;
            }
            NC_POLL(c, 2 * NC_INSN_CYCLES);
        }
    }
    guest_return(c);
    return true;
}

bool nc_credits_gpu_parameter(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, 0x10000000);
    load_word_hi(c, 3, 0x8002462c);
    set_reg(c, 4, R(4) | R(2)); /* GP1 information request */
    store_word(c, R(3), R(4));
    load_word_hi(c, 2, 0x80024628);
    set_reg(c, 3, 0x00ff0000);
    load_word(c, 2, R(2));
    set_reg(c, 3, R(3) | 0xffff);
    R(2) &= R(3);
    guest_return(c);
    return true;
}

/* The graphics reset path uses this counted byte fill to clear its buffers. */
bool nc_credits_gpu_fill_bytes(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 8);
    bool filling = R(6) != 0;
    R(2) = R(6) - 1;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (filling) {
        set_reg(c, 3, UINT32_MAX);
        do {
            MEM_W8(R(4), (u8)R(5));
            NC_POLL(c, NC_INSN_CYCLES);
            set_reg(c, 2, R(2) - 1);
            filling = R(2) != R(3);
            R(4)++;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
        } while (filling);
    }
    set_reg(c, 29, R(29) + 8);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_set_queue_alarm(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    R(31) = 0x8001ea0c;
    R(4) = 0xffffffff; /* VSync(-1) reads the current vertical blank count. */
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001a454);

    set_reg(c, 2, R(2) + 240);
    set_reg(c, 1, 0x80020000);
    MEM_W32(R(1) + 0x4670, R(2)); /* queue deadline */
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 1, 0x80020000);
    MEM_W32(R(1) + 0x4674, 0); /* polls since the alarm was set */
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_queue_command(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    /* _addque2 takes (command, data, copy size, argument). A zero size
     * keeps the caller's data pointer in the queue entry. */
    set_reg(c, 7, R(6));
    R(31) = 0x8001e168;
    R(6) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001e178);
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_gpu_command_chain(CPUState *c) {
    if (c->budget <= 0)
        return false;
    /* Set GP1 DMA direction to CPU-to-GPU before programming channel 2. */
    set_reg(c, 3, 0x04000000);
    load_word_hi(c, 2, 0x8002462c);
    set_reg(c, 3, R(3) | 2);
    store_word(c, R(2), R(3));
    load_word_hi(c, 2, 0x80024630);
    guest_nop(c);
    store_word(c, R(2), R(4)); /* list head */
    load_word_hi(c, 2, 0x80024634);
    set_reg(c, 3, 0x01000000);
    store_word(c, R(2), 0); /* block count is unused in linked-list mode */
    load_word_hi(c, 2, 0x80024638);
    set_reg(c, 3, R(3) | 0x401); /* start linked-list transfer from RAM */
    store_word(c, R(2), R(3));
    guest_return(c);
    return true;
}

bool nc_credits_gpu_command_block(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 8);
    set_reg(c, 6, R(5) - 1);
    load_word_hi(c, 3, 0x8002462c);
    set_reg(c, 2, 0x04000000); /* disable DMA for direct GP0 writes */
    store_word(c, R(3), R(2));
    bool has_words = R(5) != 0;
    R(2) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);

    if (has_words) {
        set_reg(c, 5, 0xffffffff);
        bool more;
        do {
            load_word(c, 3, R(4));
            set_reg(c, 4, R(4) + 4);
            set_reg(c, 2, 0x80020000);
            load_word(c, 2, R(2) + 0x4628);
            set_reg(c, 6, R(6) - 1);
            MEM_W32(R(2), R(3));
            NC_POLL(c, NC_INSN_CYCLES);
            more = R(6) != R(5);
            R(2) = 0;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
        } while (more);
    }
    set_reg(c, 29, R(29) + 8);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_gpu_control(CPUState *c) {
    return sdk_gpu_control(c, 0x8002462c, 0x80024d30);
}

bool nc_credits_gpu_control_byte(CPUState *c) {
    return sdk_gpu_control_byte(c, 0x80024d30);
}

/* Clear an ordering table backwards with DMA channel 6. */
bool nc_credits_clear_ot_dma(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 32);
    store_word(c, R(29) + 16, R(16));
    set_reg(c, 16, R(5)); /* number of entries */
    load_word_hi(c, 5, 0x80024648);
    store_word(c, R(29) + 24, R(31));
    store_word(c, R(29) + 20, R(17));
    load_word(c, 2, R(5));
    set_reg(c, 3, 0x08000000); /* channel 6 enable in DPCR */
    set_reg(c, 2, R(2) | R(3));
    store_word(c, R(5), R(2));
    set_reg(c, 2, 0x80020000);
    load_word(c, 2, 0x80024644);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(2), 0);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 2, R(16) << 2);
    set_reg(c, 2, R(2) - 4);
    set_reg(c, 3, 0x80020000);
    load_word(c, 3, 0x8002463c);
    set_reg(c, 4, R(4) + R(2));
    MEM_W32(R(3), R(4)); /* last tag in the table */
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 2, 0x80020000);
    load_word(c, 2, 0x80024640);
    set_reg(c, 3, 0x11000000);
    MEM_W32(R(2), R(16));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 2, 0x80020000);
    load_word(c, 2, 0x80024644);
    set_reg(c, 3, R(3) | 2);
    MEM_W32(R(2), R(3)); /* start a descending, manually triggered transfer */
    NC_POLL(c, NC_INSN_CYCLES);
    R(31) = 0x8001d880;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001e9fc); /* set_alarm */

    set_reg(c, 2, 0x80020000);
    load_word(c, 2, 0x80024644);
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, 2, R(2));
    set_reg(c, 3, 1u << 24);
    set_reg(c, 2, R(2) & R(3));
    bool busy = R(2) != 0;
    R(2) = R(16);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (busy)
        set_reg(c, 17, 1u << 24);
    while (busy) {
        R(31) = 0x8001d8ac;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, 0x8001ea30); /* get_alarm */
        const bool timed_out = R(2) != 0;
        R(2) = UINT32_MAX;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (timed_out)
            break;
        set_reg(c, 2, 0x80020000);
        load_word(c, 2, 0x80024644);
        NC_POLL(c, NC_INSN_CYCLES);
        load_word(c, 2, R(2));
        NC_POLL(c, NC_INSN_CYCLES);
        set_reg(c, 2, R(2) & R(17));
        busy = R(2) != 0;
        R(2) = R(16);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    }
    load_word(c, 31, R(29) + 24);
    load_word(c, 17, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 32);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_graphics_status(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, 0x8002462c); /* GPU status register address */
    guest_nop(c);
    load_word(c, 2, R(2));
    guest_return(c);
    return true;
}

bool nc_credits_display_field(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, 0x80024550); /* active graphics driver */
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    load_word(c, 2, R(2) + 0x38);
    guest_nop(c);
    guest_call(c, R(2), 0x8001d034);
    set_reg(c, 2, R(2) >> 31);
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_display_x(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_address(c, 2, 0x80024558);
    load_byte(c, 2, R(2));
    guest_nop(c);
    set_reg(c, 3, R(2) & 0xff);
    set_reg(c, 2, 1);
    const bool full_width = R(3) == R(2);
    R(2) = 2;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (full_width) {
        set_reg(c, 2, guest_hi(0x8002455b));
        load_byte(c, 2, 0x8002455b);
        guest_nop(c);
        const bool reverse = R(2) != 0;
        R(2) = 0x400;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (!reverse)
            goto plain;
        load_signed_half(c, 3, R(4) + 4);
        load_signed_half(c, 4, R(4));
    } else {
        const bool half_width = R(3) == R(2);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (!half_width) {
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            goto plain;
        }
        set_reg(c, 2, guest_hi(0x8002455b));
        load_byte(c, 2, 0x8002455b);
        guest_nop(c);
        const bool reverse = R(2) != 0;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (!reverse) {
            load_half(c, 2, R(4));
            guest_nop(c);
            set_reg(c, 2, R(2) << 16);
            set_reg(c, 3, (u32)((s32)R(2) >> 16));
            set_reg(c, 2, R(2) >> 31);
            set_reg(c, 3, R(3) + R(2));
            R(2) = (u32)((s32)R(3) >> 1); /* in the delay slot of the jump to the return */
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            goto done;
        }
        load_half(c, 2, R(4) + 4);
        load_signed_half(c, 4, R(4));
        set_reg(c, 2, R(2) << 16);
        set_reg(c, 3, (u32)((s32)R(2) >> 16));
        set_reg(c, 2, R(2) >> 31);
        set_reg(c, 3, R(3) + R(2));
        set_reg(c, 3, (u32)((s32)R(3) >> 1));
        R(2) = 0x400;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    }
    /* The reversed position is measured from the right edge of VRAM. */
    set_reg(c, 2, R(2) - R(3));
    R(2) -= R(4);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    goto done;
plain:
    load_signed_half(c, 2, R(4));
done:
    guest_return(c);
    return true;
}

bool nc_credits_texture_window_packet(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(16));
    set_reg(c, 16, R(4));
    set_reg(c, 2, 2);
    set_reg(c, 4, R(5));
    store_word(c, R(29) + 20, R(31));
    R(31) = 0x8001d068;
    MEM_W8(R(16) + 3, (u8)R(2));
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    NC_FN_ENTER(c, 0x8001d6ac);
    nc_credits_texture_window_word(c);
    store_word(c, R(16) + 4, R(2));
    store_word(c, R(16) + 8, 0);
    guest_leave(c, 24, 20, 16, 16, 16);
    return true;
}

bool nc_credits_draw_move(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 8, R(4)); /* packet */
    load_signed_half(c, 2, R(5) + 4);
    guest_nop(c);
    bool empty = R(2) == 0;
    R(4) = 5;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (!empty) {
        load_signed_half(c, 2, R(5) + 6);
        guest_nop(c);
        empty = R(2) == 0;
        R(2) = 0x01000000;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    }
    if (empty) {
        set_reg(c, 4, 0);
        set_reg(c, 2, 0x01000000);
    }
    store_word(c, R(8) + 4, R(2)); /* clear texture cache */
    set_reg(c, 2, 0x80000000);
    store_word(c, R(8) + 8, R(2)); /* VRAM-to-VRAM copy */
    set_reg(c, 2, R(7) << 16);
    set_reg(c, 3, R(6) & 0xffff);
    store_byte(c, R(8) + 3, R(4));
    load_word(c, 4, R(5));
    set_reg(c, 2, R(2) | R(3));
    store_word(c, R(8) + 16, R(2));
    store_word(c, R(8) + 12, R(4));
    load_word(c, 2, R(5) + 4);
    MEM_W32(R(8) + 20, R(2));
    guest_return(c);
    return true;
}

bool nc_credits_draw_load(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_signed_half(c, 3, R(5) + 4);
    load_signed_half(c, 2, R(5) + 6);
    guest_nop(c);
    nc_mult(c, R(3), R(2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 2, c->lo);
    /* Two 16-bit pixels per word, with space for at most twelve words. */
    set_reg(c, 2, R(2) + 1);
    set_reg(c, 3, R(2) >> 31);
    set_reg(c, 2, R(2) + R(3));
    set_reg(c, 2, (u32)((s32)R(2) >> 1));
    set_reg(c, 3, R(2) + 4);
    set_reg(c, 2, R(2) < 13);
    const bool fits = R(2) != 0;
    R(2) = 0xa0000000; /* CPU-to-VRAM copy */
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (!fits)
        set_reg(c, 3, 0);
    store_byte(c, R(4) + 3, R(3));
    store_word(c, R(4) + 4, R(2));
    load_word(c, 2, R(5));
    guest_nop(c);
    store_word(c, R(4) + 8, R(2));
    load_word(c, 2, R(5) + 4);
    guest_nop(c);
    store_word(c, R(4) + 12, R(2));
    set_reg(c, 2, R(3) << 2);
    set_reg(c, 2, R(4) + R(2));
    set_reg(c, 3, 0x01000000); /* clear texture cache after the pixel data */
    MEM_W32(R(2), R(3));
    guest_return(c);
    return true;
}

bool nc_credits_merge_primitives(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_byte(c, 2, R(4) + 3);
    load_byte(c, 3, R(5) + 3);
    guest_nop(c);
    /* The second tag becomes a word in the combined packet. */
    set_reg(c, 2, R(2) + R(3));
    set_reg(c, 3, R(2) + 1);
    set_reg(c, 2, (s32)R(3) < 17);
    const bool fits = R(2) != 0;
    R(2) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (fits) {
        store_byte(c, R(4) + 3, R(3));
        MEM_W32(R(5), 0);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } else {
        set_reg(c, 2, (u32)-1);
    }
    guest_return(c);
    return true;
}

bool nc_credits_end_packet(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 3, 0x00ff0000);
    load_word(c, 2, R(4));
    set_reg(c, 3, 0x00ffffff);
    set_reg(c, 2, R(2) | R(3));
    MEM_W32(R(4), R(2));
    guest_return(c);
    return true;
}

bool nc_credits_dump_palette(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    set_reg(c, 6, R(4));
    set_reg(c, 5, R(6) & 0x3f);
    set_reg(c, 6, R(6) & 0xffff);
    set_address(c, 4, 0x800183c0); /* diagnostic format string */
    set_reg(c, 5, R(5) << 4);
    load_word_hi(c, 2, 0x80024554);
    store_word(c, R(29) + 16, R(31));
    R(6) >>= 6;
    guest_call(c, R(2), 0x8001b728);
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_palette_id(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, R(5) << 6);
    set_reg(c, 4, (u32)((s32)R(4) >> 4));
    set_reg(c, 4, R(4) & 0x3f);
    set_reg(c, 2, R(2) | R(4));
    R(2) &= 0xffff;
    guest_return(c);
    return true;
}

bool nc_credits_default_display(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, 3, R(29) + 0x10); /* fifth argument: height */
    set_reg(c, 2, R(4));
    for (unsigned i = 0; i < 3; i++)
        store_half(c, R(2) + i * 2, R(5 + i));
    /* Clear the screen rectangle and mode flags, in their guest store order. */
    for (unsigned off = 8; off <= 14; off += 2)
        store_half(c, R(2) + off, 0);
    const unsigned offsets[] = {0x11, 0x10, 0x13, 0x12};
    for (unsigned i = 0; i < 4; i++)
        store_byte(c, R(2) + offsets[i], 0);
    MEM_W16(R(2) + 6, (u16)R(3));
    guest_return(c);
    return true;
}

bool nc_credits_priority_packet(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 2, 2);
    store_byte(c, R(4) + 3, R(2)); /* Two command words follow the DMA tag. */
    const bool check_mask = R(5) != 0;
    R(3) = 0xe6000000u;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (check_mask)
        set_reg(c, 3, R(3) | 2);
    set_reg(c, 2, R(6) != 0); /* Set the mask bit on written pixels. */
    set_reg(c, 2, R(3) | R(2));
    store_word(c, R(4) + 4, R(2));
    MEM_W32(R(4) + 8, 0);
    guest_return(c);
    return true;
}

bool nc_credits_set_display_mask(CPUState *c) {
    return sdk_gpu_set_display_mask(c, &credits_gpu);
}

/* Build the VRAM rectangle in 16-bit words, upload it, then encode the texture page. */
bool nc_credits_load_tpage(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 48);
    store_word(c, R(29) + 36, R(19));
    load_word(c, 19, R(29) + 64); /* y */
    load_word(c, 3, R(29) + 68);  /* width in pixels */
    load_word(c, 2, R(29) + 72);  /* height */
    set_reg(c, 8, R(4));
    store_word(c, R(29) + 24, R(16));
    set_reg(c, 16, R(5)); /* texture depth */
    store_word(c, R(29) + 32, R(18));
    set_reg(c, 18, R(6)); /* blend mode */
    store_word(c, R(29) + 28, R(17));
    set_reg(c, 17, R(7)); /* x */
    store_word(c, R(29) + 40, R(31));
    store_half(c, R(29) + 16, R(17));
    store_half(c, R(29) + 22, R(2));
    set_reg(c, 2, 1);
    const bool eight_bit = R(16) == R(2);
    MEM_W16(R(29) + 18, (u16)R(19));
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (eight_bit) { /* two 8-bit pixels per word */
        set_reg(c, 2, R(3) >> 31);
        set_reg(c, 2, R(3) + R(2));
        set_reg(c, 2, (u32)((s32)R(2) >> 1));
        MEM_W16(R(29) + 20, (u16)R(2));
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        set_reg(c, 4, R(29) + 16);
    } else {
        set_reg(c, 2, (s32)R(16) < 2);
        const bool below_two = R(2) != 0;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (below_two) {
            const bool four_bit = R(16) == 0;
            R(4) = R(29) + 16;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            if (four_bit) { /* four 4-bit pixels per word */
                const bool positive = (s32)R(3) >= 0;
                R(2) = R(3);
                NC_POLL(c, 2 * NC_INSN_CYCLES);
                if (!positive)
                    set_reg(c, 2, R(3) + 3);
                set_reg(c, 2, (u32)((s32)R(2) >> 2));
                MEM_W16(R(29) + 20, (u16)R(2));
                NC_POLL(c, 2 * NC_INSN_CYCLES);
                set_reg(c, 4, R(29) + 16);
            } else {
                /* Other modes leave the stack rectangle's width untouched. */
                NC_POLL(c, 2 * NC_INSN_CYCLES);
            }
        } else {
            set_reg(c, 2, 2);
            const bool direct = R(16) == R(2);
            R(4) = R(29) + 16;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            if (direct) {
                store_half(c, R(29) + 20, R(3));
                set_reg(c, 4, R(29) + 16);
            } else {
                NC_POLL(c, 2 * NC_INSN_CYCLES);
            }
        }
    }
    R(31) = 0x8001b30c;
    R(5) = R(8);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001c5a4); /* LoadImage */

    set_reg(c, 4, R(16));
    set_reg(c, 5, R(18));
    set_reg(c, 6, R(17));
    R(31) = 0x8001b320;
    R(7) = R(19);
    NC_POLL(c, 2);
    nc_call(c, 0x8001b548); /* GetTPage */
    set_reg(c, 2, R(2) & 0xffff);
    load_word(c, 31, R(29) + 40);
    load_word(c, 19, R(29) + 36);
    load_word(c, 18, R(29) + 32);
    load_word(c, 17, R(29) + 28);
    load_word(c, 16, R(29) + 24);
    set_reg(c, 29, R(29) + 48);
    NC_POLL(c, 2);
    return true;
}

/* Upload the palette as a single VRAM row and return its CLUT identifier. */
static bool upload_clut(CPUState *c, u32 width, u32 entry) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 40);
    set_reg(c, 2, R(4));
    store_word(c, R(29) + 24, R(16));
    set_reg(c, 16, R(5));
    store_word(c, R(29) + 28, R(17));
    set_reg(c, 17, R(6));
    set_reg(c, 4, R(29) + 16);
    set_reg(c, 5, R(2));
    set_reg(c, 2, width);
    store_half(c, R(29) + 20, R(2));
    set_reg(c, 2, 1);
    store_word(c, R(29) + 32, R(31));
    store_half(c, R(29) + 16, R(16));
    store_half(c, R(29) + 18, R(17));
    R(31) = entry + 0x40;
    MEM_W16(R(29) + 22, (u16)R(2));
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001c5a4); /* LoadImage */

    set_reg(c, 4, R(16));
    R(31) = entry + 0x4c;
    R(5) = R(17);
    NC_POLL(c, 2);
    nc_call(c, 0x8001b610); /* GetClut */
    set_reg(c, 2, R(2) & 0xffff);
    load_word(c, 31, R(29) + 32);
    load_word(c, 17, R(29) + 28);
    load_word(c, 16, R(29) + 24);
    set_reg(c, 29, R(29) + 40);
    NC_POLL(c, 2);
    return true;
}

bool nc_credits_load_clut(CPUState *c) {
    return upload_clut(c, 256, 0x8001b344);
}

bool nc_credits_load_clut2(CPUState *c) {
    return upload_clut(c, 16, 0x8001b3ac);
}

bool nc_credits_move_image(CPUState *c) {
    return sdk_gpu_move_image(c, &credits_gpu);
}

bool nc_credits_clear_otag(CPUState *c) {
    return sdk_gpu_clear_otag(c, &credits_gpu);
}

bool nc_credits_clear_otag_reverse(CPUState *c) {
    return sdk_gpu_clear_otag_reverse(c, &credits_gpu);
}

/* DrawPrim saves the packet length before synchronizing, then submits its payload. */
bool nc_credits_draw_primitive(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 32);
    store_word(c, R(29) + 16, R(16));
    set_reg(c, 16, R(4));
    load_word_hi(c, 2, 0x80024550);
    store_word(c, R(29) + 24, R(31));
    store_word(c, R(29) + 20, R(17));
    load_word(c, 2, R(2) + 0x3c);
    load_byte(c, 17, R(16) + 3);
    u32 sync = R(2);
    R(31) = 0x8001c8ac;
    R(4) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, sync);

    set_reg(c, 2, 0x80020000);
    load_word(c, 2, 0x80024550);
    set_reg(c, 4, R(16) + 4);
    load_word(c, 2, R(2) + 0x14);
    NC_POLL(c, 1);
    u32 write_commands = R(2);
    R(31) = 0x8001c8c8;
    R(5) = R(17);
    NC_POLL(c, 2);
    nc_call(c, write_commands);
    load_word(c, 31, R(29) + 24);
    load_word(c, 17, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 32);
    NC_POLL(c, 2);
    return true;
}

bool nc_credits_draw_sync_callback(CPUState *c) {
    return sdk_gpu_draw_sync_callback(c, &credits_gpu);
}

bool nc_credits_set_graph_queue(CPUState *c) {
    return sdk_gpu_set_graph_queue(c, &credits_gpu);
}

bool nc_credits_set_graph_debug(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    set_address(c, 3, 0x8002455a);
    store_word(c, R(29) + 20, R(31));
    store_word(c, R(29) + 16, R(16));
    load_byte(c, 16, R(3));
    store_byte(c, R(3), R(4));
    set_reg(c, 4, R(4) & 0xff);
    const bool report = R(4) != 0;
    R(2) = R(16);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (report) {
        /* Report the new level, graphics type, and reverse-display flag. */
        load_word_hi(c, 2, 0x80024554);
        load_byte(c, 5, R(3));
        set_reg(c, 6, guest_hi(0x80024558));
        load_byte(c, 6, 0x80024558);
        set_reg(c, 7, guest_hi(0x8002455b));
        load_byte(c, 7, 0x8002455b);
        set_address(c, 4, 0x800184f8);
        guest_call(c, R(2), 0x8001c104);
        set_reg(c, 2, R(16));
    }
    load_word(c, 31, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* The VRAM rectangles are copied field by field, and each descriptor points at the data
 * after its rectangle. The original stores the pointer before the height, including for
 * aliased buffers. */
bool nc_credits_tim_info(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word(c, 2, R(4));
    guest_nop(c);
    store_word(c, R(5), R(2)); /* flags */
    set_reg(c, 2, R(2) >> 3);
    set_reg(c, 2, R(2) & 1);
    const bool has_palette = R(2) != 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (has_palette) {
        set_reg(c, 4, R(4) + 4);
        load_word(c, 2, R(4)); /* palette block length */
        guest_nop(c);
        set_reg(c, 2, R(2) >> 2);
        set_reg(c, 2, R(2) << 2);
        set_reg(c, 2, R(4) + R(2));
        set_reg(c, 4, R(4) + 4);
        load_half(c, 3, R(4));
        guest_nop(c);
        store_half(c, R(5) + 0x10, R(3));
        load_half(c, 3, R(4) + 2);
        set_reg(c, 4, R(4) + 4);
        store_half(c, R(5) + 0x12, R(3));
        load_half(c, 3, R(4));
        set_reg(c, 2, R(2) + 4);
        store_half(c, R(5) + 0x14, R(3));
        load_half(c, 3, R(4) + 2);
        set_reg(c, 4, R(4) + 4);
        store_word(c, R(5) + 0x18, R(4));
        store_half(c, R(5) + 0x16, R(3));
        load_half(c, 3, R(2));
        guest_nop(c);
        store_half(c, R(5) + 4, R(3));
        load_half(c, 3, R(2) + 2);
        set_reg(c, 2, R(2) + 4);
        store_half(c, R(5) + 6, R(3));
        load_half(c, 3, R(2));
        guest_nop(c);
        store_half(c, R(5) + 8, R(3));
        load_half(c, 3, R(2) + 2);
        set_reg(c, 2, R(2) + 4);
        store_word(c, R(5) + 0xc, R(2));
        MEM_W16(R(5) + 0xa, (u16)R(3));
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } else {
        set_reg(c, 4, R(4) + 8);
        load_half(c, 2, R(4));
        guest_nop(c);
        store_half(c, R(5) + 4, R(2));
        load_half(c, 2, R(4) + 2);
        set_reg(c, 4, R(4) + 4);
        store_half(c, R(5) + 6, R(2));
        load_half(c, 2, R(4));
        guest_nop(c);
        store_half(c, R(5) + 8, R(2));
        load_half(c, 2, R(4) + 2);
        set_reg(c, 4, R(4) + 4);
        store_word(c, R(5) + 0xc, R(4));
        store_half(c, R(5) + 0xa, R(2));
    }
    guest_return(c);
    return true;
}

bool nc_credits_set_spu_common_attributes(CPUState *c) {
    static const SpuCommonAttrLayout layout = {
        .entry = 0x8001ed98, .jump_table = 0x800186ac, .registers = 0x80024678};
    return spu_set_common_attr(c, &layout);
}

static const SpuDriverLayout spu_driver = {
    .init = 0x8001f12c,
    .write_by_io = 0x8001f3c0,
    .transfer = 0x8001f718,
    .wait = 0x8001fc78,
    .delay_write = 0x8001fc20,
    .delay_read = 0x8001fc4c,
    .print = 0x80019a60,
    .timeout_format = 0x800186ec,
    .reset_label = 0x800186fc,
    .write_label = 0x8001870c,
    .restore_label = 0x80018720,
    .registers = 0x80024678,
    .dma_address = 0x8002467c,
    .dma_blocks = 0x80024680,
    .dma_control = 0x80024684,
    .dma_priority = 0x80024688,
    .transfer_address = 0x80024690,
    .io_mode = 0x80024694,
    .io_pending = 0x80024698,
    .settings = 0x8002469c,
    .address_shift = 0x800246a0,
    .initialized = 0x800246ac,
    .callback = 0x800246b0,
    .callback_pending = 0x800246b4,
    .initial_sample = 0x800246b8,
    .direction = 0x800246c8,
    .dma_source = 0x800246cc,
    .dma_count = 0x800246d0,
    .voice_state = 0x800273e8,
};

bool nc_credits_initialize_spu(CPUState *c) {
    return spu_init(c, &spu_driver);
}

/* Read the two DMA mode bits from SPUCNT. */
static void read_spu_dma_mode(CPUState *c) {
    R(2) = MEM_R16(R(4) + 0x1aa);
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 2, R(2) & 0x30);
}

bool nc_credits_spu_dma_complete(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, 0x800246c8);
    set_reg(c, 29, R(29) - 24);
    const bool reading = R(2) != 0;
    MEM_W32(R(29) + 16, R(31));
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (!reading) {
        /* A write transfer needs three settling delays before clearing SPUCNT. */
        for (u32 resume = 0x8001f5a8; resume <= 0x8001f5b8; resume += 8) {
            R(31) = resume;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            nc_call(c, 0x8001fc78);
        }
    }
    set_reg(c, 4, 0x80020000);
    load_word(c, 4, 0x80024678);
    NC_POLL(c, NC_INSN_CYCLES);
    R(2) = MEM_R16(R(4) + 0x1aa);
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 2, R(2) & 0xffcf);
    MEM_W16(R(4) + 0x1aa, (u16)R(2));
    NC_POLL(c, NC_INSN_CYCLES);
    read_spu_dma_mode(c);
    bool busy = R(2) != 0;
    R(3) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (busy) {
        set_reg(c, 3, R(3) + 1);
        do {
            set_reg(c, 2, R(3) < 0xf01);
            const bool exhausted = !R(2);
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            if (exhausted)
                break;
            read_spu_dma_mode(c);
            busy = R(2) != 0;
            R(3)++;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            if (!busy)
                set_reg(c, 3, R(3) - 1);
        } while (busy);
    }

    set_reg(c, 2, 0x80020000);
    load_word(c, 2, 0x800246b0);
    NC_POLL(c, NC_INSN_CYCLES);
    const bool has_callback = R(2) != 0;
    R(4) = 0xf0000000;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (has_callback) {
        set_reg(c, 2, 0x80020000);
        load_word(c, 2, 0x800246b0);
        NC_POLL(c, NC_INSN_CYCLES);
        u32 callback = R(2);
        R(31) = 0x8001f638;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, callback);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } else {
        set_reg(c, 4, R(4) | 9);
        R(31) = 0x8001f64c;
        R(5) = 0x20;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, 0x8001fcd8); /* DeliverEvent */
    }
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* _spu_r_ starts a DMA read using an SPU address and a count of 16-word blocks. */
bool nc_credits_spu_read_blocks(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, 0x80024678);
    set_reg(c, 29, R(29) - 32);
    store_word(c, R(29) + 20, R(17));
    set_reg(c, 17, R(4)); /* RAM destination */
    store_word(c, R(29) + 16, R(16));
    store_word(c, R(29) + 24, R(31));
    store_half(c, R(2) + 0x1a6, R(5));
    R(31) = 0x8001f684;
    R(16) = R(6); /* DMA block count */
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001fc78); /* _spu_FwaitFs */
    R(31) = 0x8001f68c;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001fc78);

    set_reg(c, 3, 0x80020000);
    load_word(c, 3, 0x80024678);
    NC_POLL(c, NC_INSN_CYCLES);
    R(2) = MEM_R16(R(3) + 0x1aa);
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 2, R(2) | 0x30); /* SPU DMA read mode */
    MEM_W16(R(3) + 0x1aa, (u16)R(2));
    NC_POLL(c, NC_INSN_CYCLES);
    R(31) = 0x8001f6b0;
    R(16) <<= 16;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001fc78);
    R(31) = 0x8001f6b8;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001fc78);
    R(31) = 0x8001f6c0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001fc4c); /* _spu_FsetDelayR */

    set_reg(c, 4, 0x01000000);
    set_reg(c, 4, 0x01000200);
    set_reg(c, 2, 0x80020000);
    load_word(c, 2, 0x8002467c);
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(2), R(17)); /* DMA base address */
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 2, 0x80020000);
    load_word(c, 2, 0x80024680);
    set_reg(c, 16, R(16) | 16);
    MEM_W32(R(2), R(16)); /* block count and words per block */
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 3, 0x80020000);
    load_word(c, 3, 0x80024684);
    set_reg(c, 2, 1);
    set_reg(c, 1, 0x80020000);
    MEM_W32(0x800246c8, R(2)); /* record read direction */
    NC_POLL(c, NC_INSN_CYCLES);
    MEM_W32(R(3), R(4)); /* start DMA */
    NC_POLL(c, NC_INSN_CYCLES);
    load_word(c, 31, R(29) + 24);
    load_word(c, 17, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 32);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_spu_write_by_io(CPUState *c) {
    return spu_write_by_io(c, &spu_driver);
}

/* _spu_t selects DMA direction, sets the SPU address, or starts the transfer. */
bool nc_credits_spu_transfer_command(CPUState *c) {
    return spu_transfer_command(c, &spu_driver);
}

bool nc_credits_spu_write(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, 0x80024694);
    set_reg(c, 29, R(29) - 32);
    store_word(c, R(29) + 20, R(17));
    set_reg(c, 17, R(4)); /* source */
    store_word(c, R(29) + 16, R(16));
    set_reg(c, 16, R(5)); /* byte count */
    const bool by_io = R(2) != 0;
    MEM_W32(R(29) + 24, R(31));
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (by_io) {
        set_reg(c, 4, R(17));
        R(31) = 0x8001fa14;
        R(5) = R(16);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, 0x8001f3c0); /* _spu_writeByIO */
        set_reg(c, 2, R(16));
    } else {
        set_reg(c, 2, 0x80020000);
        R(2) = MEM_R16(0x80024690);
        NC_POLL(c, NC_LOAD_CYCLES);
        set_reg(c, 5, 0x80020000);
        load_word(c, 5, 0x800246a0);
        set_reg(c, 4, 2); /* set transfer address */
        R(31) = 0x8001f9e8;
        R(5) = R(2) << (R(5) & 31);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, 0x8001f718);

        R(31) = 0x8001f9f0;
        R(4) = 1; /* select write mode */
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, 0x8001f718);

        set_reg(c, 4, 3); /* start DMA */
        set_reg(c, 5, R(17));
        R(31) = 0x8001fa00;
        R(6) = R(16);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, 0x8001f718);
        R(2) = R(16);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    }
    load_word(c, 31, R(29) + 24);
    load_word(c, 17, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 32);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* Start an SPU-to-RAM DMA transfer and return the requested byte count. */
bool nc_credits_spu_read(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 32);
    store_word(c, R(29) + 20, R(17));
    set_reg(c, 17, R(4)); /* destination */
    store_word(c, R(29) + 16, R(16));
    set_reg(c, 16, R(5)); /* byte count */
    set_reg(c, 2, guest_hi(0x80024690));
    load_half(c, 2, 0x80024690);
    load_word_hi(c, 5, 0x800246a0);
    set_reg(c, 4, 2); /* set transfer address */
    store_word(c, R(29) + 24, R(31));
    R(31) = 0x8001fa64;
    R(5) = R(2) << (R(5) & 31);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001f718);

    R(31) = 0x8001fa6c;
    R(4) = 0; /* select read mode */
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001f718);

    set_reg(c, 4, 3); /* start DMA */
    set_reg(c, 5, R(17));
    R(31) = 0x8001fa7c;
    R(6) = R(16);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001f718);

    set_reg(c, 2, R(16));
    load_word(c, 31, R(29) + 24);
    load_word(c, 17, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 32);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* _spu_FsetRXX writes an indexed halfword, optionally in SPU address units. */
bool nc_credits_spu_write_register(CPUState *c) {
    if (c->budget <= 0)
        return false;
    const bool in_address_units = R(6) != 0;
    R(2) = R(4) << 1;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (!in_address_units) {
        load_word_hi(c, 3, 0x80024678);
        guest_nop(c);
        set_reg(c, 2, R(2) + R(3));
        store_half(c, R(2), R(5));
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } else {
        load_word_hi(c, 4, 0x80024678);
        load_word_hi(c, 3, 0x800246a0);
        set_reg(c, 2, R(2) + R(4));
        set_reg(c, 3, R(5) >> (R(3) & 31));
        store_half(c, R(2), R(3));
    }
    guest_return(c);
    return true;
}

/* _spu_FsetRXXa can also return either address representation without a store. */
bool nc_credits_spu_set_address(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, 0x8002469c);
    guest_nop(c);
    const bool align = R(2) != 0;
    R(6) = R(4); /* register index, or -1/-2 for conversion only */
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (align) {
        load_word_hi(c, 4, 0x800246a4);
        guest_nop(c);
        nc_divu(c, R(5), R(4));
        NC_POLL(c, NC_INSN_CYCLES);
        const bool divisor = R(4) != 0;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (!divisor) {
            nc_break(c, 0x8001fb0c, 0x1c00);
            NC_POLL(c, NC_INSN_CYCLES);
        }
        set_reg(c, 2, c->hi); /* the remainder */
        guest_nop(c);
        const bool remainder = R(2) != 0;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (remainder) {
            load_word_hi(c, 2, 0x800246a8);
            set_reg(c, 5, R(5) + R(4));
            set_reg(c, 2, ~R(2));
            set_reg(c, 5, R(5) & R(2));
        }
    }
    load_word_hi(c, 2, 0x800246a0);
    guest_nop(c);
    set_reg(c, 7, R(5) >> (R(2) & 31));
    set_reg(c, 2, (u32)-2);
    const bool byte_address = R(6) == R(2);
    R(2) = (u32)-1;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (byte_address) {
        R(2) = R(5);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } else {
        const bool store = R(6) != R(2);
        R(2) = R(5);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (!store) {
            R(2) = R(7) & 0xffff;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
        } else {
            load_word_hi(c, 4, 0x80024678);
            set_reg(c, 3, R(6) << 1);
            set_reg(c, 3, R(3) + R(4));
            store_half(c, R(3), R(7));
        }
    }
    guest_return(c);
    return true;
}

/* _spu_FgetRXXa reads a raw SPU register or expands it to a byte address. */
bool nc_credits_spu_read_address(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 2, 0x80024678);
    set_reg(c, 4, R(4) << 1);
    set_reg(c, 4, R(4) + R(2));
    set_reg(c, 2, UINT32_MAX);
    load_half(c, 4, R(4));
    const bool raw = R(5) == R(2);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (raw) {
        set_reg(c, 2, R(4));
    } else {
        load_word_hi(c, 2, 0x800246a0);
        R(2) = R(4) << (R(2) & 31);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    }
    guest_return(c);
    return true;
}

/* _spu_FsetPCR selects the SPU DMA channel priority in DPCR bits 16..18. */
bool nc_credits_spu_set_dma_priority(CPUState *c) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 5, 0x80024688);
    set_reg(c, 3, 0xfff80000);
    load_word(c, 2, R(5));
    set_reg(c, 3, R(3) | 0xffff);
    set_reg(c, 2, R(2) & R(3));
    store_word(c, R(5), R(2));
    const bool priority_three = R(4) != 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    load_word_hi(c, 2, 0x80024688);
    guest_nop(c);
    load_word(c, 3, R(2));
    if (priority_three) {
        R(4) = 0x30000;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } else {
        set_reg(c, 4, 0x50000);
    }
    set_reg(c, 3, R(3) | R(4));
    store_word(c, R(2), R(3));
    guest_return(c);
    return true;
}

/* SPU initialization and PIO use this 240-iteration delay. The two stack
 * words remain visible to the guest throughout the wait. */
bool nc_credits_spu_wait(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 8);
    set_reg(c, 2, 13);
    store_word(c, R(29) + 4, R(2));
    store_word(c, R(29), 0);
    NC_POLL(c, 2 * NC_INSN_CYCLES);

    for (;;) {
        load_word(c, 2, R(29));
        NC_POLL(c, 1);
        set_reg(c, 2, (s32)R(2) < 240);
        bool again = R(2) != 0;
        NC_POLL(c, 2);
        if (!again)
            break;

        load_word(c, 3, R(29) + 4);
        NC_POLL(c, 1);
        set_reg(c, 2, R(3) * 2);
        set_reg(c, 2, R(2) + R(3));
        MEM_W32(R(29) + 4, R(2));
        NC_POLL(c, 1);
        load_word(c, 2, R(29));
        NC_POLL(c, 1);
        set_reg(c, 2, R(2) + 1);
        MEM_W32(R(29), R(2));
        NC_POLL(c, 1);
        load_word(c, 2, R(29)); /* the loop test performs a second load */
    }
    set_reg(c, 29, R(29) + 8);
    NC_POLL(c, 2);
    return true;
}

/* _spu_FsetDelayW and _spu_FsetDelayR update the SPU bus delay register. */
bool nc_credits_spu_set_delay(CPUState *c, bool reading) {
    if (c->budget <= 0)
        return false;
    load_word_hi(c, 4, 0x8002468c);
    set_reg(c, 3, 0xf0ff0000);
    load_word(c, 2, R(4));
    set_reg(c, 3, R(3) | 0xffff);
    set_reg(c, 2, R(2) & R(3));
    set_reg(c, 3, reading ? 0x22000000 : 0x20000000);
    set_reg(c, 2, R(2) | R(3));
    store_word(c, R(4), R(2));
    guest_return(c);
    return true;
}

/* GPU_cw passes the GP0 command word in a0 to BIOS A0 service 0x49. */
bool nc_credits_bios_gpu_command(CPUState *c) {
    return bios_service(c, 0xa0, 0x49);
}

bool nc_credits_flush_cache(CPUState *c) {
    return bios_service(c, 0xa0, 0x44);
}

/* Replace eleven words in the BIOS pad handler with NOPs while IRQs are disabled. */
bool nc_credits_patch_pad(CPUState *c) {
    if (c->budget <= 0)
        return false;
    store_word_at(c, 0x80024c80, R(31));
    R(31) = 0x8001a3f4;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001a444); /* EnterCriticalSection */
    set_reg(c, 10, 0xb0);
    R(31) = 0x8001a400;
    R(9) = 0x57;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, R(10)); /* GetB0Table */

    load_word(c, 2, R(2) + 0x16c);
    set_reg(c, 9, 11);
    bool more;
    do {
        set_reg(c, 9, R(9) - 1);
        store_word(c, R(2) + 0x594, 0);
        more = R(9) != 0;
        R(2) += 4;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
    } while (more);
    R(31) = 0x8001a420;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001a434); /* FlushCache */
    set_reg(c, 31, guest_hi(0x80024c80));
    load_word(c, 31, 0x80024c80);
    guest_nop(c);
    guest_return(c);
    return true;
}

bool nc_credits_bios_init_pad(CPUState *c) {
    return bios_service(c, 0xb0, 0x12);
}

bool nc_credits_sdk_init_pad(CPUState *c) {
    return sdk_pad_init(c, 0x8001a324, 0x8001a3e4, 0x8001a2ac, 0x8001a3b4); /* BIOS InitPAD */
}

bool nc_credits_legacy_pad_init(CPUState *c) {
    return sdk_pad_init(c, 0x8001a2bc, 0x8001a3e4, 0x8001a2ac,
                        0x8001a3d4); /* OutdatedPadInitAndStart */
}

bool nc_credits_bios_pad_init_and_start(CPUState *c) {
    return bios_service(c, 0xb0, 0x15);
}

bool nc_credits_bios_init_heap(CPUState *c) {
    return bios_service(c, 0xa0, 0x39);
}

bool nc_credits_bios_write(CPUState *c) {
    return bios_service(c, 0xb0, 0x35);
}

bool nc_credits_bios_stop_pad(CPUState *c) {
    return bios_service(c, 0xb0, 0x14);
}

bool nc_credits_bios_start_pad(CPUState *c) {
    return bios_service(c, 0xb0, 0x13);
}

/* Start the BIOS pad driver, then turn off automatic pad interrupt clearing. */
bool nc_credits_start_pad(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    R(31) = 0x8001a39c;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001a3c4); /* BIOS StartPAD */
    R(31) = 0x8001a3a4;
    R(4) = 0;
    NC_POLL(c, 2);
    nc_call(c, 0x8001a2ac); /* ChangeClearPad */
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2);
    return true;
}

bool nc_credits_change_clear_pad(CPUState *c) {
    return bios_service(c, 0xb0, 0x5b);
}

bool nc_credits_change_clear_counter(CPUState *c) {
    return bios_service(c, 0xc0, 0x0a);
}

bool nc_credits_deliver_event(CPUState *c) {
    return bios_service(c, 0xb0, 7);
}

bool nc_credits_bios_96_remove(CPUState *c) {
    return bios_service(c, 0xa0, 0x72);
}

bool nc_credits_return_from_exception(CPUState *c) {
    return bios_service(c, 0xb0, 0x17);
}

bool nc_credits_reset_irq_entry(CPUState *c) {
    return bios_service(c, 0xb0, 0x18);
}

bool nc_credits_hook_irq_entry(CPUState *c) {
    return bios_service(c, 0xb0, 0x19);
}

bool nc_credits_cd_default_sync(CPUState *c) {
    return cd_default_event(c, 0x20, 0x8001fd90, 0x8001fcd8);
}

bool nc_credits_cd_default_ready(CPUState *c) {
    return cd_default_event(c, 0x40, 0x8001fdb8, 0x8001fcd8);
}

bool nc_credits_cd_default_read(CPUState *c) {
    return cd_default_event(c, 0x40, 0x8001fde0, 0x8001fcd8);
}

bool nc_credits_cd_volume(CPUState *c) {
    return cd_volume(c, 0x80024a20);
}

bool nc_credits_reset_callback(CPUState *c) {
    return interrupt_driver_call(c, 0x800244a0, 12, 0x8001a6b8, false);
}

bool nc_credits_interrupt_callback(CPUState *c) {
    return interrupt_driver_call(c, 0x800244a0, 8, 0x8001a6e8, false);
}

bool nc_credits_dma_callback(CPUState *c) {
    return interrupt_driver_call(c, 0x800244a0, 4, 0x8001a718, false);
}

/* VSyncCallback(handler) installs it in slot zero. VSyncCallbacks takes a slot. */
bool nc_credits_vsync_callback(CPUState *c) {
    return interrupt_driver_call(c, 0x800244a0, 20, 0x8001a74c, true);
}

bool nc_credits_vsync_callbacks(CPUState *c) {
    return interrupt_driver_call(c, 0x800244a0, 20, 0x8001a77c, false);
}

bool nc_credits_stop_callback(CPUState *c) {
    return interrupt_driver_call(c, 0x800244a0, 16, 0x8001a7ac, false);
}

bool nc_credits_restart_callback(CPUState *c) {
    return interrupt_driver_call(c, 0x800244a0, 24, 0x8001a7dc, false);
}

bool nc_credits_enter_critical_section(CPUState *c) {
    return critical_section_syscall(c, 1);
}

bool nc_credits_exit_critical_section(CPUState *c) {
    return critical_section_syscall(c, 2);
}

static const InterruptControlLayout interrupt_control = {
    .uninitialized_message = 0x80018344,
    .unhandled_message = 0x80018360,
    .print = 0x80019a60,
    .return_from_exception = 0x8001ae48,
    .set_handler = 0x8001aaf4,
    .clear_pad = 0x8001a2ac,
    .clear_rcnt = 0x8001a688,
    .start = 0x8001a830,
    .clear = 0x8001ad7c,
    .save_context = 0x8001ada8,
    .trap = 0x8001a90c,
    .start_vsync = 0x8001ae88,
    .start_dma = 0x8001afb0,
    .remove = 0x8001ae30,
    .state = 0x80023418,
    .ports = 0x800244a4,
    .stop = 0x8001ac48,
    .restart = 0x8001acf4,
    .enter_critical = 0x8001a444,
    .exit_critical = 0x8001ae78,
    .reset_hook = 0x8001ae58,
    .install_hook = 0x8001ae68,
};

bool nc_credits_dispatch_interrupts(CPUState *c) {
    return dispatch_interrupts(c, &interrupt_control);
}

bool nc_credits_set_interrupt_handler(CPUState *c) {
    return set_interrupt_handler(c, &interrupt_control);
}

bool nc_credits_start_interrupts(CPUState *c) {
    return start_driver_interrupts(c, &interrupt_control);
}

bool nc_credits_resume_interrupt_start(CPUState *c) {
    return resume_interrupt_start(c, &interrupt_control);
}

bool nc_credits_stop_interrupts(CPUState *c) {
    return stop_driver_interrupts(c, &interrupt_control);
}

bool nc_credits_restart_interrupts(CPUState *c) {
    return restart_driver_interrupts(c, &interrupt_control);
}

bool nc_credits_save_irq_context(CPUState *c) {
    return save_irq_context(c);
}

void nc_credits_restore_jump_context(CPUState *c) {
    restore_jump_context(c);
}

bool nc_credits_dispatch_dma_interrupt(CPUState *c) {
    static const DmaDispatchLayout layout = {
        .entry = 0x8001b000,
        .slots = 0x800244e0,
        .print = 0x80019a60,
        .status_message = 0x8001837c,
        .channel_message = 0x80018398,
    };
    return dispatch_dma_interrupt(c, &layout);
}

bool nc_credits_set_dma_slot(CPUState *c) {
    return set_dma_slot(c, 0x800244e0);
}

bool nc_credits_start_dma(CPUState *c) {
    static const InterruptInitLayout layout = {
        .slots = 0x800244e0,
        .entry = 0x8001afb0,
        .clear = 0x8001b22c,
        .register_irq = 0x8001a6c8,
        .handler = 0x8001b000,
        .setter = 0x8001b184,
    };
    return start_dma(c, &layout);
}

bool nc_credits_start_vsync(CPUState *c) {
    static const InterruptInitLayout layout = {
        .slots = 0x800244b4,
        .entry = 0x8001ae88,
        .clear = 0x8001af84,
        .register_irq = 0x8001a6c8,
        .handler = 0x8001aee0,
        .setter = 0x8001af58,
    };
    return start_vsync(c, &layout);
}

bool nc_credits_dispatch_vblank(CPUState *c) {
    return dispatch_vblank(c, 0x800244b4, 0x8001af30);
}

bool nc_credits_set_vsync_slot(CPUState *c) {
    return set_vsync_slot(c, 0x800244b4);
}

bool nc_credits_clear_irq_words(CPUState *c) {
    return clear_interrupt_words(c);
}

bool nc_credits_check_callback(CPUState *c) {
    return interrupt_callback_status(c, 0x8002341a);
}

bool nc_credits_interrupt_mask(CPUState *c, bool write) {
    return interrupt_mask(c, 0x800244a8, write);
}

bool nc_credits_cd_init_interrupt(CPUState *c) {
    return cd_init_interrupt(c, 0x8002475c, 0x8002169c, 0x8001a698, 0x8001a6c8, 0x80021b54);
}

bool nc_credits_cd_init_volume(CPUState *c) {
    return cd_init_volume(c, 0x80024a20);
}

bool nc_credits_cd_mix(CPUState *c) {
    return call_cd_status_driver(c, 0x80021440, 0x80020364, CD_RETURN_ONE);
}

bool nc_credits_initialize_cd_driver(CPUState *c) {
    static const CdDriverInitLayout layout = {
        .entry = 0x800216ec,
        .message = 0x80018980,
        .format = 0x8001898c,
        .ports = 0x80024a20,
        .callbacks = 0x8002475c,
        .puts = 0x8001a638,
        .print = 0x80019a60,
        .reset = 0x8001a698,
        .install = 0x8001a6c8,
        .handler = 0x80021b54,
        .command = 0x80021028,
        .sync = 0x80020adc,
    };
    return initialize_cd_driver(c, &layout);
}

bool nc_credits_cd_sector_dma(CPUState *c) {
    return cd_sector_dma(c, 0x80024a20);
}

/* Read the requested number of words and convert the driver's zero result to success. */
bool nc_credits_cd_get_sector(CPUState *c) {
    return call_cd_status_driver(c, 0x80021a44, 0x80020388, CD_ZERO_IS_SUCCESS);
}

bool nc_credits_cd_data_callback(CPUState *c) {
    return cd_data_callback(c, 0x8001a6f8, 0x800203b0);
}

bool nc_credits_cd_sync(CPUState *c) {
    return call_cd_status_driver(c, 0x80020adc, 0x8001ff4c, CD_RETURN_STATUS);
}

bool nc_credits_cd_ready(CPUState *c) {
    return call_cd_status_driver(c, 0x80020d5c, 0x8001ff6c, CD_RETURN_STATUS);
}

bool nc_credits_cd_data_sync(CPUState *c) {
    return call_cd_status_driver(c, 0x800218d8, 0x800203d0, CD_RETURN_STATUS);
}

/* The SDK wait loops share the timeout instructions, with different
 * call return addresses and saved registers for the diagnostic tables. */
static const CdWaitLayout credits_cd_wait = {
    .deadline = 0x80024e48,
    .command_names = 0x80024780,
    .status = 0x80024a38,
    .timeout_message = 0x80018890,
    .report_format = 0x800188a0,
    .vsync = 0x8001a454,
    .puts = 0x8001a638,
    .print = 0x80019a60,
    .flush = 0x800214c8,
    .ports = 0x80024a20,
    .callbacks = 0x8002475c,
    .results = 0x80024e30,
    .getintr = 0x80020564,
    .check_callback = 0x8001a7ec,
    .sync_name = 0x80018918,
    .ready_name = 0x80018920,
    .error_message = 0x800188bc,
    .error_format = 0x800188c8,
    .unknown_message = 0x800188e4,
    .unknown_format = 0x800188f8,
    .irq_table = 0x80018904,
    .writer = 0x80021028,
    .sync = 0x80020adc,
    .verbose_format = 0x8001892c,
    .missing_format = 0x80018934,
    .command_name = 0x80018944,
    .dma_control = 0x80024a64,
    .dma_name = 0x80018998,
};

static const CdWaitSite cd_dma_wait = {0x80021940, 0x80021990, 0x800219e0, 0x800219e8,
                                       17,         16,         true};

bool nc_credits_get_cd_interrupt(CPUState *c) {
    return get_cd_interrupt(c, &credits_cd_wait);
}

bool nc_credits_write_cd_command(CPUState *c) {
    return write_cd_command(c, &credits_cd_wait);
}

bool nc_credits_sync_cd_command(CPUState *c) {
    return sync_cd_command(c, &credits_cd_wait, 0x80020adc);
}

bool nc_credits_wait_cd_ready(CPUState *c) {
    return wait_cd_ready(c, &credits_cd_wait, 0x80020d5c);
}

bool nc_credits_sync_cd_dma(CPUState *c) {
    return sync_cd_dma(c, &credits_cd_wait, &cd_dma_wait);
}

bool nc_credits_cd_flush_controller(CPUState *c) {
    return cd_flush_controller(c, 0x80024a20);
}

static const CdPlayLayout credits_cd_play = {
    .control = 0x80022ccc,
    .audio_ready = 0x80022ebc,
    .play = 0x80022f84,
    .get_toc = 0x800230ac,
    .read_toc = 0x800230d0,
    .printf = 0x80019a60,
    .vsync = 0x8001a454,
    .interrupt_name = 0x8001ff08,
    .sync = 0x8001ff3c,
    .sync_callback = 0x8001ff7c,
    .ready_callback = 0x8001ff94,
    .command = 0x8001ffac,
    .command_f = 0x800200e4,
    .command_b = 0x80020210,
    .debug = 0x80024768,
    .plays = 0x80024aa0,
    .playlist = 0x80024aa4,
    .index = 0x80024c34,
    .resume = 0x80024c38,
    .repeat = 0x80024c3c,
    .toc = 0x80027254,
    .tracks = 0x800273e4,
    .no_toc_message = 0x80018bd4,
    .track_end_format = 0x80018bfc,
    .interrupt_format = 0x80018c28,
    .beyond_disc_format = 0x80018c38,
    .track_range_format = 0x80018c4c,
    .track_position_format = 0x80018c5c,
    .toc_error_message = 0x80018c78,
};

bool nc_credits_control_cd_playback(CPUState *c) {
    return cd_play_control(c, &credits_cd_play);
}

/* Handle a CD audio interrupt and resume playback when the status allows it. */
bool nc_credits_cd_audio_ready(CPUState *c) {
    return cd_play_audio_ready(c, &credits_cd_play);
}

/* Select a playlist entry and issue CdlPlay using its table-of-contents position. */
bool nc_credits_cd_play_track(CPUState *c) {
    return cd_play_track(c, &credits_cd_play);
}

bool nc_credits_read_track_positions(CPUState *c) {
    return cd_play_read_toc(c, &credits_cd_play);
}

/* CdGetToc forwards the caller's track-position buffer to CdGetToc2(1, buffer). */
bool nc_credits_cd_get_toc(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    set_reg(c, 5, R(4));
    R(31) = 0x800230c0;
    R(4) = 1;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x800230d0);
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_cd_init(CPUState *c) {
    static const CdInitLayout layout = {
        .entry = 0x8001fce8,
        .reset = 0x8001fe30,
        .sync_handler = 0x8001fd78,
        .set_sync = 0x8001ff7c,
        .ready_handler = 0x8001fda0,
        .set_ready = 0x8001ff94,
        .read_handler = 0x8001fdc8,
        .set_read = 0x80022cb4,
        .message = 0x80018734,
        .print = 0x80019a60,
    };
    return cd_init(c, &layout);
}

bool nc_credits_cd_reset(CPUState *c) {
    return cd_reset(c, 0x8001fe30, 0x8002169c, 0x800216ec, 0x800215a8);
}

bool nc_credits_cd_flush(CPUState *c) {
    return call_cd_status_driver(c, 0x800214c8, 0x8001feac, CD_RETURN_STATUS);
}

bool nc_credits_cd_status(CPUState *c) {
    return cd_state_byte(c, 0x8002476c);
}

bool nc_credits_cd_mode(CPUState *c) {
    return cd_state_byte(c, 0x8002477c);
}

bool nc_credits_cd_last_command(CPUState *c) {
    return cd_state_byte(c, 0x8002477d);
}

bool nc_credits_cd_set_debug(CPUState *c) {
    return exchange_cd_word(c, 0x80024768);
}

bool nc_credits_cd_sync_callback(CPUState *c) {
    return exchange_cd_word(c, 0x8002475c);
}

bool nc_credits_cd_ready_callback(CPUState *c) {
    return exchange_cd_word(c, 0x80024760);
}

bool nc_credits_cd_read_callback(CPUState *c) {
    return exchange_cd_word(c, 0x80024a70);
}

static const CdControlLayout credits_cd_control_layout = {
    .location_table = 0x800246d4,
    .callback = 0x8002475c,
    .writer = 0x80021028,
    .sync = 0x80020adc,
};

bool nc_credits_cd_control(CPUState *c) {
    return cd_control(c, &credits_cd_control_layout, 0x8001ffac, CD_CONTROL);
}

bool nc_credits_cd_control_f(CPUState *c) {
    return cd_control(c, &credits_cd_control_layout, 0x800200e4, CD_CONTROL_FAST);
}

bool nc_credits_cd_control_b(CPUState *c) {
    return cd_control(c, &credits_cd_control_layout, 0x80020210, CD_CONTROL_BLOCKING);
}

bool nc_credits_cd_command_name(CPUState *c) {
    return cd_lookup_name(c, 0x80024780, 28, 0x8001874c);
}

bool nc_credits_cd_interrupt_name(CPUState *c) {
    return cd_lookup_name(c, 0x80024800, 7, 0x8001874c);
}

bool nc_credits_cd_sector_to_position(CPUState *c) {
    return cd_sector_to_position(c);
}

bool nc_credits_cd_interrupt_callback(CPUState *c) {
    static const CdCallbackLayout layout = {
        .entry = 0x80021b54,
        .getintr = 0x80020564,
        .ports = 0x80024a20,
        .callbacks = 0x8002475c,
        .results = 0x80024e30,
    };
    return cd_interrupt_callback(c, &layout);
}

static const CdReadRetryLayout read_retry = {
    .entry = 0x80022908,
    .state = 0x80024a74,
    .set_sync = 0x8001ff7c,
    .set_ready = 0x8001ff94,
    .status = 0x8001fdf0,
    .vsync = 0x8001a454,
    .lid_message = 0x80018ba8,
    .puts = 0x8001a638,
    .fast = 0x800200e4,
    .retry_message = 0x80018bc0,
    .control = 0x8001ffac,
    .last_pos = 0x8001fe20,
    .flush = 0x8001fe9c,
    .mode = 0x8001fe00,
    .pos_to_int = 0x800204e4,
    .callback = 0x800226e4,
    .get_sector = 0x80020378,
    .mismatch_message = 0x80018b90,
};

bool nc_credits_cd_read_retry(CPUState *c) {
    return cd_read_retry(c, &read_retry);
}

bool nc_credits_handle_cd_read(CPUState *c) {
    return handle_cd_read(c, &read_retry);
}

bool nc_credits_cd_read(CPUState *c) {
    static const CdReadLayout layout = {
        .entry = 0x80022ae0,
        .state = 0x80024a74,
        .set_sync = 0x8001ff7c,
        .set_ready = 0x8001ff94,
        .vsync = 0x8001a454,
        .status = 0x8001fdf0,
        .control = 0x80020210,
        .retry = 0x80022908,
    };
    return cd_read(c, &layout);
}

bool nc_credits_cd_read_sync(CPUState *c) {
    static const CdReadSyncLayout layout = {
        .entry = 0x80022be8,
        .start_frame = 0x80024a90,
        .vsync = 0x8001a454,
        .retry = 0x80022908,
        .ready = 0x8001ff5c,
    };
    return cd_read_sync(c, &layout);
}

/* Seek to a sector, request a read, then wait for it to finish. */
bool nc_credits_cd_read_sectors(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 40);
    store_word(c, R(29) + 28, R(17));
    set_reg(c, 17, R(4)); /* sector count */
    set_reg(c, 4, R(5));  /* starting sector */
    set_reg(c, 5, R(29) + 16);
    store_word(c, R(29) + 24, R(16));
    store_word(c, R(29) + 32, R(31));
    R(31) = 0x80022584;
    R(16) = R(6); /* destination */
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x800203e0); /* CdIntToPos */

    set_reg(c, 4, 2); /* CdlSetloc */
    set_reg(c, 5, R(29) + 16);
    R(31) = 0x80022594;
    R(6) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x8001ffac); /* CdControl */

    set_reg(c, 4, R(17));
    set_reg(c, 5, R(16));
    R(31) = 0x800225a4;
    R(6) = 0x80; /* double speed */
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x80022ae0); /* CdRead */

    set_reg(c, 4, 0);
    R(31) = 0x800225b0;
    R(5) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x80022be8); /* CdReadSync */
    set_reg(c, 2, R(2) == 0);
    load_word(c, 31, R(29) + 32);
    load_word(c, 17, R(29) + 28);
    load_word(c, 16, R(29) + 24);
    set_reg(c, 29, R(29) + 40);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

static const CdFileLayout credits_cd_file = {
    .search_file = 0x80021c34,
    .load_paths = 0x80021f38,
    .search_directory = 0x80022214,
    .cache_directory = 0x800222bc,
    .printf = 0x80019a60,
    .int_to_pos = 0x800203e0,
    .names_equal = 0x80021f14,
    .read_sectors = 0x80022560,
    .copy_identifier = 0x800225cc,
    .strcmp = 0x80022600,
    .compare_bytes = 0x80022664,
    .debug = 0x80024768,
    .media_count = 0x80024774,
    .loaded_media = 0x80024a6c,
    .cached_directory = 0x80024a68,
    .files = 0x80024e54,
    .paths = 0x80025454,
    .sector = 0x80026a54,
    .depth_message = 0x800189a4,
    .parent_message = 0x800189c0,
    .cache_message = 0x800189d8,
    .search_message = 0x800189f4,
    .found_message = 0x80018a14,
    .missing_message = 0x80018a20,
    .volume_error = 0x80018a30,
    .iso_id = 0x80018a5c,
    .iso_error = 0x80018a64,
    .path_error = 0x80018a94,
    .path_start = 0x80018ab8,
    .path_entry = 0x80018ad8,
    .path_count = 0x80018aec,
    .directory_error = 0x80018b10,
    .directory_start = 0x80018b30,
    .dot = 0x80018b4c,
    .dot_dot = 0x80018b50,
    .directory_entry = 0x80018b54,
    .directory_count = 0x80018b70,
};

bool nc_credits_load_cd_paths(CPUState *c) {
    return cd_load_paths(c, &credits_cd_file);
}

bool nc_credits_search_cd_file(CPUState *c) {
    return cd_search_file(c, &credits_cd_file);
}

bool nc_credits_cache_cd_directory(CPUState *c) {
    return cd_cache_directory(c, &credits_cd_file);
}

/* Find a named child of the requested parent in the cached CD path table. */
bool nc_credits_cd_search_directory(CPUState *c) {
    return cd_search_directory(c, &credits_cd_file);
}

/* The CD directory readers copy exactly the identifier length from the record. */
bool nc_credits_cd_copy_identifier(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 8);
    bool copying = R(6) != 0;
    R(3) = R(6) - 1;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (copying) {
        set_reg(c, 6, UINT32_MAX);
        do {
            R(2) = MEM_R8(R(5));
            NC_POLL(c, NC_LOAD_CYCLES);
            set_reg(c, 5, R(5) + 1);
            set_reg(c, 3, R(3) - 1);
            MEM_W8(R(4), (u8)R(2));
            NC_POLL(c, 1);
            copying = R(3) != R(6);
            R(4)++;
            NC_POLL(c, 2);
        } while (copying);
    }
    set_reg(c, 29, R(29) + 8);
    NC_POLL(c, 2);
    return true;
}

bool nc_credits_strcmp(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool both_present = R(4) != 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (both_present) {
        both_present = R(5) != 0;
        NC_POLL(c, 2);
    }
    if (!both_present) {
        bool equal = R(4) == R(5);
        NC_POLL(c, 2);
        if (equal)
            goto equal_strings;
        bool left_present = R(4) != 0;
        R(2) = 1;
        NC_POLL(c, 2);
        if (!left_present) {
            R(2) = UINT32_MAX;
            NC_POLL(c, 2);
        }
        goto done;
    }

    for (;;) {
        R(3) = MEM_R8(R(4));
        NC_POLL(c, NC_LOAD_CYCLES);
        R(2) = MEM_R8(R(5));
        NC_POLL(c, NC_LOAD_CYCLES);
        NC_POLL(c, 1);
        bool different = R(3) != R(2);
        R(5)++;
        NC_POLL(c, 2);
        if (different)
            break;
        bool terminator = R(3) == 0;
        R(4)++;
        NC_POLL(c, 2);
        if (terminator)
            goto equal_strings;
    }

    /* Both unsigned bytes are read again on the mismatch path. */
    R(3) = MEM_R8(R(4));
    NC_POLL(c, NC_LOAD_CYCLES);
    R(2) = MEM_R8(R(5) - 1);
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, 1);
    set_reg(c, 2, R(3) - R(2));
    goto done;
equal_strings:
    R(2) = 0;
    NC_POLL(c, 2);
done:
    NC_POLL(c, 2);
    return true;
}

/* The credits strncmp orders null pointers before checking the byte limit. */
bool nc_credits_strncmp(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool left = R(4) != 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    bool right = false;
    if (left) {
        right = R(5) != 0;
        NC_POLL(c, 2);
    }
    if (!left || !right) {
        bool equal = R(4) == R(5);
        NC_POLL(c, 2);
        if (equal)
            goto equal_strings;
        left = R(4) != 0;
        R(2) = 1;
        NC_POLL(c, 2);
        if (!left) {
            R(2) = UINT32_MAX;
            NC_POLL(c, 2);
        }
        goto done;
    }

    set_reg(c, 6, R(6) - 1);
    bool exhausted = (s32)R(6) < 0;
    R(2) = 0;
    NC_POLL(c, 2);
    if (exhausted)
        goto done;

    for (;;) {
        R(3) = MEM_R8(R(4));
        NC_POLL(c, NC_LOAD_CYCLES);
        R(2) = MEM_R8(R(5));
        NC_POLL(c, NC_LOAD_CYCLES);
        NC_POLL(c, 1);
        bool different = R(3) != R(2);
        R(5)++;
        NC_POLL(c, 2);
        if (different)
            break;
        bool terminator = R(3) == 0;
        R(4)++;
        NC_POLL(c, 2);
        if (terminator)
            goto equal_strings;
        set_reg(c, 6, R(6) - 1);
        exhausted = (s32)R(6) < 0;
        NC_POLL(c, 2);
        if (exhausted)
            break;
    }

    exhausted = (s32)R(6) < 0;
    NC_POLL(c, 2);
    if (!exhausted) {
        /* The original rereads both bytes to compute their unsigned-byte difference. */
        R(3) = MEM_R8(R(4));
        NC_POLL(c, NC_LOAD_CYCLES);
        R(2) = MEM_R8(R(5) - 1);
        NC_POLL(c, NC_LOAD_CYCLES);
        R(2) = R(3) - R(2);
        NC_POLL(c, 2);
        goto done;
    }
equal_strings:
    set_reg(c, 2, 0);
done:
    NC_POLL(c, 2);
    return true;
}

/* CdSearchFile uses _cmp to compare the first twelve bytes of two names. */
bool nc_credits_cd_names_equal(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    store_word(c, R(29) + 16, R(31));
    R(31) = 0x80021f24;
    R(6) = 12;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, 0x80022664); /* strncmp */
    set_reg(c, 2, R(2) == 0);
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

bool nc_credits_cd_position_to_sector(CPUState *c) {
    return cd_position_to_sector(c);
}

bool nc_credits_cd_set_test_parameter_count(CPUState *c) {
    return cd_set_test_parameter_count(c, 0x80024a04);
}

bool nc_credits_cd_last_position(CPUState *c) {
    return cd_last_position(c, 0x80024778);
}
