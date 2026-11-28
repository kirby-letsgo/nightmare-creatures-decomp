#ifndef NC_DECOMP_CD_PLAY_H
#define NC_DECOMP_CD_PLAY_H

/* The CD audio playlist routines CREDITS.EXE and PSX2.EXE link: CdPlay (start, poll or stop a
 * playlist of tracks), its ready callback cbdataready, play (issue CdlPlay for the current entry)
 * and CdGetToc2 (read every track position). The code is the same in both executables; each
 * passes its own addresses. Return addresses are relative to each routine's entry. */

#include "decomp/cd_irq.h"
#include "decomp/cd_sector_dma.h"

typedef struct {
    /* The routines themselves. */
    u32 control;     /* CdPlay */
    u32 audio_ready; /* cbdataready */
    u32 play;        /* play */
    u32 get_toc;     /* CdGetToc */
    u32 read_toc;    /* CdGetToc2 */
    /* Their callees. */
    u32 printf, vsync;
    u32 interrupt_name;                /* CdIntstr */
    u32 sync;                          /* CdSync */
    u32 sync_callback, ready_callback; /* CdSyncCallback, CdReadyCallback */
    u32 command, command_f, command_b; /* CdControl, CdControlF, CdControlB */
    /* Data. */
    u32 debug;    /* libcd's debug level */
    u32 plays;    /* number of tracks started */
    u32 playlist; /* up to 99 track numbers and a zero terminator */
    u32 index;    /* the current playlist entry, -1 when stopped */
    u32 resume;   /* set when the drive is ready to play the next entry */
    u32 repeat;   /* restart the playlist at its end */
    u32 toc;      /* track positions */
    u32 tracks;   /* number of tracks CdGetToc found */
    /* Diagnostics. */
    u32 no_toc_message, track_end_format, interrupt_format, beyond_disc_format;
    u32 track_range_format, track_position_format, toc_error_message;
} CdPlayLayout;

/* The upper halfword a lui loads for an address, paired with a signed low half. */
static inline u32 cd_play_hi(u32 address) {
    return (address + 0x8000u) & 0xffff0000u;
}

static inline u32 cd_play_lo(u32 address) {
    return (u32)(s32)(s16)address;
}

static void store_playback_word(CPUState *c, u32 address, u32 value) {
    set_reg(c, 1, cd_play_hi(address));
    MEM_W32(address, value);
    NC_POLL(c, 1);
}

static void play_and_read_index(CPUState *c, const CdPlayLayout *L) {
    R(31) = L->control + 0x1cc;
    NC_POLL(c, 2);
    nc_call(c, L->play); /* play */
    load_cd_port(c, 2, L->index);
}

static void poll_cd_playback(CPUState *c, const CdPlayLayout *L) {
    load_cd_port(c, 3, L->index);
    set_reg(c, 2, UINT32_MAX);
    bool stopped = R(3) == R(2);
    R(4) = 1;
    NC_POLL(c, 2);
    if (stopped)
        return;
    R(31) = L->control + 0x44;
    R(5) = R(29) + 24;
    NC_POLL(c, 2);
    nc_call(c, L->sync); /* CdSync */
    bool ready = R(2) != 0;
    NC_POLL(c, 2);
    if (ready) {
        R(3) = MEM_R8(R(29) + 24);
        NC_POLL(c, NC_LOAD_CYCLES);
        NC_POLL(c, 1);
        set_reg(c, 2, R(3) & 0xc0);
        bool idle = R(2) == 0;
        R(2) = 1;
        NC_POLL(c, 2);
        if (idle)
            store_playback_word(c, L->resume, R(2));
        load_cd_port(c, 2, L->resume);
        NC_POLL(c, 1);
        bool resume = R(2) != 0;
        R(4) = 1;
        NC_POLL(c, 2);
        if (resume) {
            set_reg(c, 2, R(3) & 0x10);
            bool lid_closed = R(2) == 0;
            NC_POLL(c, 2);
            if (lid_closed) {
                play_and_read_index(c, L);
                return;
            }
        }
        R(31) = L->control + 0x90;
        R(5) = 0;
        NC_POLL(c, 2);
        nc_call(c, L->command_f); /* CdControlF(CdlNop) */
        NC_POLL(c, 2);
    }
    load_cd_port(c, 2, L->index);
}

static void start_cd_playlist(CPUState *c, const CdPlayLayout *L) {
    set_reg(c, 4, cd_play_hi(L->toc));
    set_reg(c, 4, L->toc);
    R(31) = L->control + 0xe4;
    NC_POLL(c, 2);
    nc_call(c, L->get_toc); /* CdGetToc */
    store_playback_word(c, L->tracks, R(2));
    bool have_toc = R(2) != 0;
    R(2) = R(16) ^ 1;
    NC_POLL(c, 2);
    if (!have_toc) {
        set_reg(c, 4, cd_play_hi(L->no_toc_message));
        set_reg(c, 4, L->no_toc_message);
        R(31) = L->control + 0x104;
        NC_POLL(c, 2);
        nc_call(c, L->printf);
        set_reg(c, 2, UINT32_MAX);
        store_playback_word(c, L->index, R(2));
        NC_POLL(c, 2);
        return;
    }

    set_reg(c, 2, R(2) != 0);
    store_playback_word(c, L->repeat, R(2));
    set_reg(c, 3, 0); /* number of playlist entries */
    set_reg(c, 4, cd_play_hi(L->playlist));
    set_reg(c, 4, L->playlist);
    set_reg(c, 5, R(18));
    for (;;) {
        load_word(c, 2, R(5));
        NC_POLL(c, 1);
        bool terminator = R(2) == 0;
        NC_POLL(c, 2);
        if (terminator)
            break;
        MEM_W32(R(4), R(2));
        NC_POLL(c, 1);
        set_reg(c, 4, R(4) + 4);
        set_reg(c, 3, R(3) + 1);
        set_reg(c, 2, (s32)R(3) < 99);
        bool room = R(2) != 0;
        R(5) += 4;
        NC_POLL(c, 2);
        if (!room)
            break;
    }
    set_reg(c, 2, R(3) << 2);
    set_reg(c, 1, cd_play_hi(L->playlist));
    set_reg(c, 1, R(1) + R(2));
    MEM_W32(R(1) + cd_play_lo(L->playlist), 0);
    NC_POLL(c, 1);
    store_playback_word(c, L->index, R(17));
    bool negative = (s32)R(17) < 0;
    R(7) = R(17);
    NC_POLL(c, 2);
    if (negative) {
        set_reg(c, 7, 0);
        set_reg(c, 4, 14);
    } else {
        set_reg(c, 2, (s32)R(3) < (s32)R(7));
        bool past_end = R(2) != 0;
        R(4) = 14;
        NC_POLL(c, 2);
        if (past_end) {
            R(7) = R(3);
            NC_POLL(c, 2);
        }
    }
    set_reg(c, 5, R(29) + 16);
    set_reg(c, 6, 0);
    set_reg(c, 2, 3);
    store_playback_word(c, L->index, R(7));
    R(31) = L->control + 0x1b4;
    MEM_W8(R(29) + 16, (u8)R(2));
    NC_POLL(c, 2);
    nc_call(c, L->command); /* CdControl(CdlSetmode) */
    set_reg(c, 4, cd_play_hi(L->audio_ready));
    set_reg(c, 4, L->audio_ready);
    R(31) = L->control + 0x1c4;
    NC_POLL(c, 2);
    nc_call(c, L->ready_callback); /* install cbdataready */
    play_and_read_index(c, L);
}

static inline bool cd_play_control(CPUState *c, const CdPlayLayout *L) {
    if (c->budget <= 10)
        return false;
    R(29) -= 48;
    c->budget--;
    MEM_W32(R(29) + 32, R(16));
    R(16) = R(4); /* mode */
    c->budget -= 2;
    MEM_W32(R(29) + 40, R(18));
    R(18) = R(5); /* playlist */
    c->budget -= 2;
    MEM_W32(R(29) + 36, R(17));
    R(17) = R(6); /* starting index */
    R(2) = 3;
    c->budget -= 3;
    bool poll = R(16) == R(2);
    MEM_W32(R(29) + 44, R(31));
    c->budget -= 2;
    if (poll) {
        poll_cd_playback(c, L);
    } else {
        bool start = R(16) != 0;
        NC_POLL(c, 2);
        if (start) {
            start_cd_playlist(c, L);
        } else {
            store_playback_word(c, L->resume, 0);
            R(31) = L->control + 0xb0;
            R(4) = 0;
            NC_POLL(c, 2);
            nc_call(c, L->ready_callback); /* clear ready callback */
            set_reg(c, 4, 9);              /* CdlPause */
            set_reg(c, 5, 0);
            R(31) = L->control + 0xc0;
            R(6) = 0;
            NC_POLL(c, 2);
            nc_call(c, L->command);
            set_reg(c, 3, UINT32_MAX);
            store_playback_word(c, L->index, R(3));
            R(2) = UINT32_MAX;
            NC_POLL(c, 2);
        }
    }
    load_word(c, 31, R(29) + 44);
    for (unsigned reg = 18; reg >= 16; reg--)
        load_word(c, reg, R(29) + 32 + 4 * (reg - 16));
    set_reg(c, 29, R(29) + 48);
    NC_POLL(c, 2);
    return true;
}

/* Handle a CD audio interrupt and resume playback when the status allows it. */
static inline bool cd_play_audio_ready(CPUState *c, const CdPlayLayout *L) {
    if (c->budget <= 7)
        return false;
    R(29) -= 24;
    c->budget--;
    MEM_W32(R(29) + 16, R(16));
    R(16) = R(5); /* drive response */
    R(4) &= 0xff;
    R(2) = 4;
    c->budget -= 4;
    MEM_W32(R(29) + 20, R(31));
    c->budget -= 2;
    bool resume = false;
    if (R(4) == 4) { /* CdlDataEnd */
        R(31) = L->audio_ready + 0x24;
        R(4) = UINT32_MAX;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, L->vsync); /* VSync(-1) */
        set_reg(c, 4, cd_play_hi(L->track_end_format));
        set_reg(c, 4, L->track_end_format);
        set_reg(c, 5, cd_play_hi(L->index));
        load_word(c, 5, L->index);
        R(31) = L->audio_ready + 0x3c;
        R(6) = R(2);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, L->printf); /* report track and frame */
        set_reg(c, 2, cd_play_hi(L->index));
        load_word(c, 2, L->index);
        NC_POLL(c, NC_INSN_CYCLES);
        set_reg(c, 2, R(2) + 1);
        set_reg(c, 1, cd_play_hi(L->index));
        MEM_W32(L->index, R(2));
        NC_POLL(c, NC_INSN_CYCLES);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        resume = true;
    } else {
        R(2) = MEM_R8(R(16));
        NC_POLL(c, NC_LOAD_CYCLES);
        NC_POLL(c, NC_INSN_CYCLES);
        set_reg(c, 2, R(2) & 1);
        const bool error = R(2) != 0;
        R(2) = 1;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (!error) {
            set_reg(c, 1, cd_play_hi(L->resume));
            MEM_W32(L->resume, R(2));
            NC_POLL(c, NC_INSN_CYCLES);
            R(31) = L->audio_ready + 0x80;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            nc_call(c, L->interrupt_name); /* CdIntstr */
            set_reg(c, 4, cd_play_hi(L->interrupt_format));
            set_reg(c, 4, L->interrupt_format);
            R(6) = MEM_R8(R(16));
            NC_POLL(c, NC_LOAD_CYCLES);
            R(7) = MEM_R8(R(16) + 1);
            NC_POLL(c, NC_LOAD_CYCLES);
            R(31) = L->audio_ready + 0x98;
            R(5) = R(2);
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            nc_call(c, L->printf);
            R(2) = MEM_R8(R(16));
            NC_POLL(c, NC_LOAD_CYCLES);
            NC_POLL(c, NC_INSN_CYCLES);
            set_reg(c, 2, R(2) & 0x11); /* error or shell open */
            resume = R(2) == 0;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
        }
    }
    if (resume) {
        R(31) = L->audio_ready + 0xb4;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, L->play); /* play */
    }
    load_word(c, 31, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* Select a playlist entry and issue CdlPlay using its table-of-contents position. */
static inline bool cd_play_track(CPUState *c, const CdPlayLayout *L) {
    const u32 index = L->index, playlist = L->playlist, last_track = L->tracks;
    if (c->budget <= 11 * NC_INSN_CYCLES + 2 * NC_LOAD_CYCLES)
        return false;
    c->budget--;
    R(2) = MEM_R32(index);
    R(29) -= 32;
    c->budget -= NC_LOAD_CYCLES + 1;
    MEM_W32(R(29) + 28, R(31));
    c->budget--;
    MEM_W32(R(29) + 24, R(16));
    R(2) <<= 2;
    R(1) = cd_play_hi(L->playlist) + R(2);
    c->budget -= 4;
    R(2) = MEM_R32(R(1) + cd_play_lo(L->playlist));
    R(1) = cd_play_hi(L->resume);
    c->budget -= NC_LOAD_CYCLES + 1;
    MEM_W32(L->resume, 0);
    c->budget -= 3;
    if (!R(2)) {
        /* At the terminator, restart at zero or mark playback stopped. */
        set_reg(c, 2, cd_play_hi(L->repeat));
        load_word(c, 2, L->repeat);
        NC_POLL(c, NC_INSN_CYCLES);
        const bool repeat = R(2) != 0;
        R(2) = UINT32_MAX;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        set_reg(c, 1, cd_play_hi(L->index));
        MEM_W32(index, repeat ? 0 : R(2));
        NC_POLL(c, NC_INSN_CYCLES);
        if (repeat)
            NC_POLL(c, 2 * NC_INSN_CYCLES);
    }
    set_reg(c, 3, cd_play_hi(L->index));
    load_word(c, 3, index);
    NC_POLL(c, NC_INSN_CYCLES);
    const bool active = (s32)R(3) >= 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (active) {
        set_reg(c, 2, cd_play_hi(L->plays));
        load_word(c, 2, L->plays);
        NC_POLL(c, NC_INSN_CYCLES);
        set_reg(c, 2, R(2) + 1);
        set_reg(c, 1, cd_play_hi(L->plays));
        MEM_W32(L->plays, R(2));
        NC_POLL(c, NC_INSN_CYCLES);
        set_reg(c, 2, R(3) << 2);
        set_reg(c, 1, cd_play_hi(L->playlist));
        set_reg(c, 1, R(1) + R(2));
        load_word(c, 5, R(1) + cd_play_lo(L->playlist));
        set_reg(c, 2, cd_play_hi(L->tracks));
        load_word(c, 2, last_track);
        set_reg(c, 16, cd_play_hi(L->playlist));
        set_reg(c, 16, playlist);
        set_reg(c, 2, (s32)R(2) < (s32)R(5));
        const bool beyond_disc = R(2) != 0;
        R(4) = 3;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        if (beyond_disc) {
            set_reg(c, 4, cd_play_hi(L->beyond_disc_format));
            set_reg(c, 4, L->beyond_disc_format);
            R(31) = L->play + 0xc8;
            NC_POLL(c, 2 * NC_INSN_CYCLES);
            nc_call(c, L->printf); /* printf */
            set_reg(c, 2, cd_play_hi(L->index));
            load_word(c, 2, index);
            set_reg(c, 3, cd_play_hi(L->tracks));
            load_word(c, 3, last_track);
            set_reg(c, 2, R(2) << 2);
            set_reg(c, 2, R(2) + R(16));
            MEM_W32(R(2), R(3));
            NC_POLL(c, NC_INSN_CYCLES);
            set_reg(c, 4, 3);
        }
        set_reg(c, 2, cd_play_hi(L->index));
        load_word(c, 2, index);
        set_reg(c, 6, 0);
        set_reg(c, 2, R(2) << 2);
        set_reg(c, 2, R(2) + R(16));
        load_word(c, 5, R(2));
        set_reg(c, 2, cd_play_hi(L->toc));
        set_reg(c, 2, L->toc);
        set_reg(c, 5, R(5) << 2);
        R(31) = L->play + 0x114;
        R(5) += R(2);
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, L->command); /* CdControl(CdlPlay, position, NULL) */
    }
    load_word(c, 31, R(29) + 28);
    load_word(c, 16, R(29) + 24);
    set_reg(c, 29, R(29) + 32);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* Track numbers in both the GetTN reply and GetTD command are packed BCD. */
static void decode_toc_track_range(CPUState *c, const CdPlayLayout *L) {
    load_cd_byte(c, 4, R(29) + 25);
    load_cd_byte(c, 5, R(29) + 26);
    set_reg(c, 3, R(4) >> 4);
    set_reg(c, 2, R(3) << 2);
    set_reg(c, 2, R(2) + R(3));
    set_reg(c, 2, R(2) << 1);
    set_reg(c, 4, R(4) & 15);
    set_reg(c, 16, R(2) + R(4)); /* first track */
    set_reg(c, 2, R(5) >> 4);
    set_reg(c, 3, R(2) << 2);
    set_reg(c, 3, R(3) + R(2));
    set_reg(c, 3, R(3) << 1);
    set_reg(c, 5, R(5) & 15);
    load_cd_port(c, 2, L->debug); /* debug level */
    NC_POLL(c, 1);
    set_reg(c, 2, (s32)R(2) < 2);
    bool verbose = !R(2);
    R(19) = R(3) + R(5); /* last track */
    NC_POLL(c, 2);
    if (verbose) {
        set_reg(c, 4, cd_play_hi(L->track_range_format));
        set_reg(c, 4, L->track_range_format);
        set_reg(c, 5, R(16));
        R(31) = L->read_toc + 0xb4;
        R(6) = R(19);
        NC_POLL(c, 2);
        nc_call(c, L->printf);
    }
}

static void request_numbered_track(CPUState *c, const CdPlayLayout *L) {
    /* The divide-by-ten multiply also leaves a guest-visible HI/LO pair. */
    set_reg(c, 2, 0x66660000);
    set_reg(c, 2, 0x66666667);
    nc_mult(c, R(16), R(2));
    NC_POLL(c, 1);
    set_reg(c, 4, 0x14); /* CdlGetTD */
    set_reg(c, 5, R(29) + 16);
    set_reg(c, 6, R(29) + 24);
    set_reg(c, 2, (u32)((s32)R(16) >> 31));
    set_reg(c, 3, c->hi);
    set_reg(c, 3, (u32)((s32)R(3) >> 2));
    set_reg(c, 3, R(3) - R(2)); /* tens */
    set_reg(c, 7, R(3) << 4);
    set_reg(c, 2, R(3) << 2);
    set_reg(c, 2, R(2) + R(3));
    set_reg(c, 2, R(2) << 1);
    set_reg(c, 2, R(16) - R(2)); /* units */
    set_reg(c, 7, R(7) + R(2));
    R(31) = L->read_toc + 0x140;
    MEM_W8(R(29) + 16, (u8)R(7));
    NC_POLL(c, 2);
    nc_call(c, L->command_b);
}

static bool read_toc_positions(CPUState *c, const CdPlayLayout *L) {
    decode_toc_track_range(c, L);
    MEM_W8(R(29) + 16, 0); /* GetTD(0) returns the lead-out position */
    NC_POLL(c, 1);
    set_reg(c, 4, 0x14);
    set_reg(c, 5, R(29) + 16);
    R(31) = L->read_toc + 0xc8;
    R(6) = R(17);
    NC_POLL(c, 2);
    nc_call(c, L->command_b);
    bool received = R(2) != 0;
    NC_POLL(c, 2);
    if (!received)
        return false;

    load_cd_byte(c, 2, R(29) + 25);
    NC_POLL(c, 1);
    MEM_W8(R(20), (u8)R(2));
    NC_POLL(c, 1);
    load_cd_byte(c, 2, R(29) + 26);
    MEM_W8(R(20) + 2, 0);
    NC_POLL(c, 1);
    MEM_W8(R(20) + 1, (u8)R(2));
    NC_POLL(c, 1);
    set_reg(c, 2, (s32)R(19) < (s32)R(16));
    bool more = !R(2);
    R(18) = 1; /* number of positions, including lead-out */
    NC_POLL(c, 2);
    if (more)
        set_reg(c, 17, R(20) + 4);
    while (more) {
        request_numbered_track(c, L);
        received = R(2) != 0;
        R(18)++;
        NC_POLL(c, 2);
        if (!received)
            return false;
        load_cd_byte(c, 2, R(29) + 25);
        NC_POLL(c, 1);
        MEM_W8(R(17), (u8)R(2));
        NC_POLL(c, 1);
        load_cd_byte(c, 2, R(29) + 26);
        set_reg(c, 16, R(16) + 1);
        MEM_W8(R(17) + 2, 0);
        NC_POLL(c, 1);
        MEM_W8(R(17) + 1, (u8)R(2));
        NC_POLL(c, 1);
        set_reg(c, 2, (s32)R(19) < (s32)R(16));
        more = !R(2);
        R(17) += 4;
        NC_POLL(c, 2);
    }
    return true;
}

static void finish_toc_positions(CPUState *c, const CdPlayLayout *L) {
    load_cd_port(c, 2, L->debug);
    NC_POLL(c, 1);
    set_reg(c, 2, (s32)R(2) < 2);
    bool verbose = !R(2);
    R(17) = R(18) - 1;
    NC_POLL(c, 2);
    if (verbose) {
        bool print_position = (s32)R(17) >= 0;
        R(18) = 0;
        NC_POLL(c, 2);
        if (print_position)
            set_reg(c, 16, R(20));
        while (print_position) {
            set_reg(c, 4, cd_play_hi(L->track_position_format));
            set_reg(c, 4, L->track_position_format);
            load_cd_byte(c, 5, R(16));
            load_cd_byte(c, 6, R(16) + 1);
            set_reg(c, 16, R(16) + 4);
            R(31) = L->read_toc + 0x1b0;
            R(18)++;
            NC_POLL(c, 2);
            nc_call(c, L->printf);
            set_reg(c, 2, (s32)R(17) < (s32)R(18));
            print_position = !R(2);
            NC_POLL(c, 2);
        }
    }
    R(31) = L->read_toc + 0x1c4;
    R(4) = R(21);
    NC_POLL(c, 2);
    nc_call(c, L->sync_callback); /* restore sync callback */
    R(2) = R(17);
    NC_POLL(c, 2);
}

static inline bool cd_play_read_toc(CPUState *c, const CdPlayLayout *L) {
    if (c->budget <= 11)
        return false;
    R(29) -= 64;
    c->budget--;
    MEM_W32(R(29) + 48, R(20));
    R(20) = R(5); /* caller's position table */
    R(2) = 1;
    R(4) = 0;
    c->budget -= 4;
    MEM_W32(R(29) + 56, R(31));
    c->budget--;
    MEM_W32(R(29) + 52, R(21));
    c->budget--;
    for (unsigned reg = 19; reg >= 16; reg--) {
        MEM_W32(R(29) + 32 + 4 * (reg - 16), R(reg));
        c->budget--;
    }
    R(31) = L->read_toc + 0x34;
    MEM_W8(R(29) + 16, (u8)R(2));
    NC_POLL(c, 2);
    nc_call(c, L->sync_callback); /* disable sync callback during blocking commands */
    set_reg(c, 4, 0x13);          /* CdlGetTN */
    set_reg(c, 5, 0);
    set_reg(c, 17, R(29) + 24);
    set_reg(c, 6, R(17));
    R(31) = L->read_toc + 0x4c;
    R(21) = R(2);
    NC_POLL(c, 2);
    nc_call(c, L->command_b);
    bool received = R(2) != 0;
    NC_POLL(c, 2);
    if (received && read_toc_positions(c, L)) {
        finish_toc_positions(c, L);
    } else {
        load_cd_port(c, 2, L->debug);
        NC_POLL(c, 1);
        bool report = R(2) != 0;
        NC_POLL(c, 2);
        if (report) {
            set_reg(c, 4, cd_play_hi(L->toc_error_message));
            set_reg(c, 4, L->toc_error_message);
            R(31) = L->read_toc + 0x1f0;
            NC_POLL(c, 2);
            nc_call(c, L->printf);
        }
        R(31) = L->read_toc + 0x1f8;
        R(4) = R(21);
        NC_POLL(c, 2);
        nc_call(c, L->sync_callback);
        set_reg(c, 2, 0);
    }
    load_word(c, 31, R(29) + 56);
    for (unsigned reg = 21; reg >= 16; reg--)
        load_word(c, reg, R(29) + 32 + 4 * (reg - 16));
    set_reg(c, 29, R(29) + 64);
    NC_POLL(c, 2);
    return true;
}

#endif
