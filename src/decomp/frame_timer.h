/* The VSync counter and frame timer that follow the record allocator in PSX.EXE (8001A3B0,
 * 8001A3D0) and STREAM1-3.EXE (8001A3F4, 8001A414 in STREAM1). The copies differ only in the gp
 * offsets of their counters. */
#ifndef NC_DECOMP_FRAME_TIMER_H
#define NC_DECOMP_FRAME_TIMER_H

#include "decomp/guest_ops.h"

typedef struct {
    u32 frames, ticks; /* the two VBlank counters */
    u32 mark, elapsed; /* the timer's mark and the frames it last measured */
    u32 scaled;        /* the mark times 20 */
} FrameTimerLayout;

/* The VSync callback: count both VBlank counters up. */
static inline bool frame_count_vblank(CPUState *c, const FrameTimerLayout *l) {
    if (c->budget <= 0)
        return false;
    load_word(c, 2, R(28) + l->frames);
    load_word(c, 3, R(28) + l->ticks);
    set_reg(c, 2, R(2) + 1);
    set_reg(c, 3, R(3) + 1);
    store_word(c, R(28) + l->frames, R(2));
    store_word(c, R(28) + l->ticks, R(3));
    guest_return(c);
    return true;
}

/* frame_timer(restart, resume, keep): restart remembers the frames elapsed since the last mark
 * and sets the mark to now; resume moves the mark forward by that amount; otherwise the mark is
 * now. Unless keep is set, `scaled` receives the mark times 20. */
static inline bool frame_timer(CPUState *c, const FrameTimerLayout *l) {
    if (c->budget <= 0)
        return false;
    if (!guest_branch(c, R(4) == 0)) {
        load_word(c, 3, R(28) + l->frames);
        load_word(c, 2, R(28) + l->mark);
        guest_nop(c);
        set_reg(c, 2, R(3) - R(2));
        store_word(c, R(28) + l->elapsed, R(2));
        store_word(c, R(28) + l->mark, R(3));
        guest_branch(c, true);
    } else {
        if (!guest_branch(c, R(5) == 0)) {
            load_word(c, 2, R(28) + l->mark);
            load_word(c, 3, R(28) + l->elapsed);
            R(2) += R(3);
            guest_branch(c, true);
        } else {
            load_word(c, 2, R(28) + l->frames);
        }
        guest_nop(c);
        store_word(c, R(28) + l->mark, R(2));
    }
    if (!guest_branch(c, R(6) != 0)) {
        load_word(c, 3, R(28) + l->mark);
        guest_nop(c);
        set_reg(c, 2, R(3) << 2);
        set_reg(c, 2, R(2) + R(3));
        set_reg(c, 2, R(2) << 2);
        store_word(c, R(28) + l->scaled, R(2));
    }
    guest_return(c);
    return true;
}

#endif
