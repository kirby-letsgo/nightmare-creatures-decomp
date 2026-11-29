#ifndef NC_DECOMP_INTERRUPT_CONTROL_H
#define NC_DECOMP_INTERRUPT_CONTROL_H

#include "port/recomp.h"

static inline void set_reg(CPUState *c, unsigned reg, u32 value) {
    R(reg) = value;
    NC_POLL(c, NC_INSN_CYCLES);
}
static inline void load_word(CPUState *c, unsigned reg, u32 addr) {
    R(reg) = MEM_R32(addr);
    NC_POLL(c, NC_LOAD_CYCLES);
}
static inline void save_word(CPUState *c, u32 addr, u32 value) {
    MEM_W32(addr, value);
    NC_POLL(c, NC_INSN_CYCLES);
}

typedef struct {
    u32 state, ports;
    u32 start, stop, restart;
    u32 set_handler, clear_pad, clear_rcnt;
    u32 clear, save_context, trap, start_vsync, start_dma, remove;
    u32 enter_critical, exit_critical;
    u32 uninitialized_message, unhandled_message, print, return_from_exception;
    u32 reset_hook, install_hook;
} InterruptControlLayout;

/* The driver entry points' common start: a frame saving s0 and ra, s0 = the driver state and
 * v0 = its active flag, read before the branch on it. */
static inline void enter_interrupt_driver(CPUState *c, const InterruptControlLayout *layout) {
    set_reg(c, 29, R(29) - 24);
    save_word(c, R(29) + 16, R(16));
    set_reg(c, 16, (layout->state + 0x8000u) & 0xffff0000u);
    set_reg(c, 16, layout->state);
    save_word(c, R(29) + 20, R(31));
    R(2) = MEM_R16(R(16));
    NC_POLL(c, NC_LOAD_CYCLES);
    NC_POLL(c, NC_INSN_CYCLES); /* nop */
}

static inline bool leave_interrupt_start(CPUState *c) {
    load_word(c, 31, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    return true;
}

/* The BIOS interrupt hook re-enters startIntr at the return address of setjmp. */
static inline bool resume_interrupt_start(CPUState *c, const InterruptControlLayout *layout) {
    const bool from_exception = R(2) != 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (from_exception) {
        R(31) = layout->start + 0x78;
        NC_POLL(c, 2 * NC_INSN_CYCLES);
        nc_call(c, layout->trap); /* trapIntr */
    }
    set_reg(c, 16, (layout->state + 0x3c + 0x8000u) & 0xffff0000u);
    set_reg(c, 16, layout->state + 0x3c);
    set_reg(c, 4, R(16) - 4); /* saved jump buffer */
    set_reg(c, 2, R(16) + 0xfdc);
    R(31) = layout->start + 0x90;
    MEM_W32(R(16), R(2)); /* interrupt stack pointer */
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, layout->install_hook); /* HookEntryInt */
    set_reg(c, 2, 1);
    R(31) = layout->start + 0x9c;
    MEM_W16(R(16) - 0x3c, (u16)R(2));
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, layout->start_vsync); /* startIntrVSync */
    set_reg(c, 3, (layout->ports + 0x8000u) & 0xffff0000u);
    load_word(c, 3, layout->ports - 4);
    R(31) = layout->start + 0xac;
    MEM_W32(R(3) + 20, R(2));
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, layout->start_dma); /* startIntrDMA */
    set_reg(c, 4, (layout->ports + 0x8000u) & 0xffff0000u);
    load_word(c, 4, layout->ports - 4);
    R(31) = layout->start + 0xbc;
    MEM_W32(R(4) + 4, R(2));
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, layout->remove); /* _96_remove */
    R(31) = layout->start + 0xc4;
    R(16) -= 0x3c;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, layout->exit_critical);
    set_reg(c, 2, R(16));
    return leave_interrupt_start(c);
}

static inline bool start_driver_interrupts(CPUState *c, const InterruptControlLayout *layout) {
    if (c->budget <= 0)
        return false;
    enter_interrupt_driver(c, layout);
    const bool active = R(2) != 0;
    R(2) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (active)
        return leave_interrupt_start(c);

    set_reg(c, 3, (layout->ports + 0x8000u) & 0xffff0000u);
    load_word(c, 3, layout->ports);
    set_reg(c, 2, (layout->ports + 0x8000u) & 0xffff0000u);
    load_word(c, 2, layout->ports + 4);
    set_reg(c, 5, 0x33330000);
    MEM_W16(R(2), 0); /* mask IRQs before clearing pending requests */
    NC_POLL(c, NC_INSN_CYCLES);
    R(2) = MEM_R16(R(2));
    NC_POLL(c, NC_LOAD_CYCLES);
    set_reg(c, 5, R(5) | 0x3333);
    MEM_W16(R(3), (u16)R(2));
    NC_POLL(c, NC_INSN_CYCLES);
    set_reg(c, 2, (layout->ports + 0x8000u) & 0xffff0000u);
    load_word(c, 2, layout->ports + 8);
    set_reg(c, 4, R(16));
    MEM_W32(R(2), R(5)); /* reset DMA priorities */
    NC_POLL(c, NC_INSN_CYCLES);
    R(31) = layout->start + 0x60;
    R(5) = 0x41a;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, layout->clear); /* memclr */
    R(31) = layout->start + 0x68;
    R(4) = R(16) + 0x38;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, layout->save_context); /* setjmp */
    return resume_interrupt_start(c, layout);
}

/* VBlank and the three root counters have BIOS auto-acknowledge settings. */
static inline void update_interrupt_clear_mode(CPUState *c, const InterruptControlLayout *layout) {
    bool vblank = R(17) == 0;
    R(2) = 4;
    NC_POLL(c, 2);
    if (vblank) {
        set_reg(c, 16, R(18) == 0);
        R(31) = layout->set_handler + 0xcc;
        R(4) = R(16);
        NC_POLL(c, 2);
        nc_call(c, layout->clear_pad); /* ChangeClearPad */
        set_reg(c, 4, 3);
        R(31) = layout->set_handler + 0xd8;
        R(5) = R(16);
        NC_POLL(c, 2);
        nc_call(c, layout->clear_rcnt); /* ChangeClearRCnt */
        set_reg(c, 2, 4);
    }
    for (unsigned counter = 0; counter < 3; counter++) {
        bool matches = R(17) == R(2);
        if (counter == 2)
            R(4) = 2;
        else
            R(2) = 5 + counter;
        NC_POLL(c, 2);
        if (matches) {
            if (counter != 2)
                set_reg(c, 4, counter);
            const u32 resume_offsets[] = {0xf0, 0x108, 0x11c};
            R(31) = layout->set_handler + resume_offsets[counter];
            R(5) = R(18) == 0;
            NC_POLL(c, 2);
            nc_call(c, layout->clear_rcnt);
            if (counter != 2)
                set_reg(c, 2, 5 + counter);
        }
    }
}

static inline void replace_interrupt_handler(CPUState *c, const InterruptControlLayout *layout) {
    set_reg(c, 2, (layout->ports + 4 + 0x8000u) & 0xffff0000u);
    load_word(c, 2, layout->ports + 4); /* I_MASK */
    NC_POLL(c, 1);
    R(3) = MEM_R16(R(2));
    NC_POLL(c, NC_LOAD_CYCLES);
    MEM_W16(R(2), 0);
    NC_POLL(c, 1);
    bool install = R(18) != 0;
    R(19) = R(3) & 0xffff;
    NC_POLL(c, 2);
    if (install) {
        set_reg(c, 3, 1);
        set_reg(c, 3, R(3) << (R(17) & 31));
        MEM_W32(R(4), R(18));
        NC_POLL(c, 1);
        R(2) = MEM_R16(R(5) + 44);
        NC_POLL(c, NC_LOAD_CYCLES);
        set_reg(c, 19, R(19) | R(3));
        set_reg(c, 2, R(2) | R(3));
        MEM_W16(R(5) + 44, (u16)R(2));
        NC_POLL(c, 2);
    } else {
        set_reg(c, 2, 1);
        set_reg(c, 2, R(2) << (R(17) & 31));
        set_reg(c, 2, ~R(2));
        MEM_W32(R(4), 0);
        NC_POLL(c, 1);
        set_reg(c, 3, (layout->state + 0x30 + 0x8000u) & 0xffff0000u);
        R(3) = MEM_R16(layout->state + 0x30);
        NC_POLL(c, NC_LOAD_CYCLES);
        set_reg(c, 19, R(19) & R(2));
        set_reg(c, 3, R(3) & R(2));
        set_reg(c, 1, (layout->state + 0x30 + 0x8000u) & 0xffff0000u);
        MEM_W16(layout->state + 0x30, (u16)R(3));
        NC_POLL(c, 1);
    }
    update_interrupt_clear_mode(c, layout);
    set_reg(c, 2, (layout->ports + 4 + 0x8000u) & 0xffff0000u);
    load_word(c, 2, layout->ports + 4);
    NC_POLL(c, 1);
    MEM_W16(R(2), (u16)R(19));
    NC_POLL(c, 1);
    set_reg(c, 2, R(20));
}

/* Return the previous handler, leaving an inactive driver untouched. */
static inline bool set_interrupt_handler(CPUState *c, const InterruptControlLayout *layout) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 40);
    save_word(c, R(29) + 20, R(17));
    set_reg(c, 17, R(4));
    save_word(c, R(29) + 24, R(18));
    set_reg(c, 18, R(5));
    set_reg(c, 5, (layout->state + 4 + 0x8000u) & 0xffff0000u);
    set_reg(c, 5, layout->state + 4);
    set_reg(c, 2, R(17) << 2);
    set_reg(c, 4, R(2) + R(5));
    save_word(c, R(29) + 36, R(31));
    save_word(c, R(29) + 32, R(20));
    save_word(c, R(29) + 28, R(19));
    save_word(c, R(29) + 16, R(16));
    load_word(c, 20, R(4));
    NC_POLL(c, NC_INSN_CYCLES); /* nop */
    bool changed = R(18) != R(20);
    R(2) = R(20);
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (changed) {
        R(2) = MEM_R16(R(5) - 4);
        NC_POLL(c, NC_LOAD_CYCLES);
        NC_POLL(c, 1);
        bool active = R(2) != 0;
        R(2) = R(20);
        NC_POLL(c, 2);
        if (active)
            replace_interrupt_handler(c, layout);
    }
    load_word(c, 31, R(29) + 36);
    for (unsigned reg = 20; reg >= 16; reg--)
        load_word(c, reg, R(29) + 16 + (reg - 16) * 4);
    set_reg(c, 29, R(29) + 40);
    NC_POLL(c, 2);
    return true;
}

/* Save the IRQ mask and DMA priorities before disabling the interrupt driver. */
static inline bool stop_driver_interrupts(CPUState *c, const InterruptControlLayout *layout) {
    if (c->budget <= 0)
        return false;
    enter_interrupt_driver(c, layout);
    bool active = R(2) != 0;
    R(2) = 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (active) {
        R(31) = layout->stop + 0x2c;
        NC_POLL(c, 2);
        nc_call(c, layout->enter_critical); /* EnterCriticalSection */
        set_reg(c, 2, (layout->ports + 4 + 0x8000u) & 0xffff0000u);
        load_word(c, 2, layout->ports + 4); /* I_MASK */
        set_reg(c, 4, (layout->ports + 8 + 0x8000u) & 0xffff0000u);
        load_word(c, 4, layout->ports + 8); /* DPCR */
        R(3) = MEM_R16(R(2));
        NC_POLL(c, NC_LOAD_CYCLES);
        set_reg(c, 1, (layout->state + 0x32 + 0x8000u) & 0xffff0000u);
        MEM_W16(layout->state + 0x32, (u16)R(3));
        NC_POLL(c, 1);
        load_word(c, 3, R(4));
        set_reg(c, 4, (layout->ports + 0x8000u) & 0xffff0000u);
        load_word(c, 4, layout->ports); /* I_STAT */
        set_reg(c, 1, (layout->state + 0x34 + 0x8000u) & 0xffff0000u);
        MEM_W32(layout->state + 0x34, R(3));
        NC_POLL(c, 1);
        MEM_W16(R(2), 0);
        NC_POLL(c, 1);
        R(2) = MEM_R16(R(2));
        NC_POLL(c, NC_LOAD_CYCLES);
        NC_POLL(c, 1);
        MEM_W16(R(4), (u16)R(2));
        NC_POLL(c, 1);
        set_reg(c, 4, (layout->ports + 8 + 0x8000u) & 0xffff0000u);
        load_word(c, 4, layout->ports + 8);
        set_reg(c, 3, 0x77770000);
        load_word(c, 2, R(4));
        set_reg(c, 3, 0x77777777);
        set_reg(c, 2, R(2) & R(3));
        MEM_W32(R(4), R(2));
        NC_POLL(c, 1);
        R(31) = layout->stop + 0x90;
        NC_POLL(c, 2);
        nc_call(c, layout->reset_hook); /* ResetEntryInt */
        set_reg(c, 2, R(16));
        MEM_W16(R(2), 0);
        NC_POLL(c, 1);
    }
    load_word(c, 31, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2);
    return true;
}

/* Reinstall the BIOS hook and restore the saved IRQ mask and DMA priorities. */
static inline bool restart_driver_interrupts(CPUState *c, const InterruptControlLayout *layout) {
    if (c->budget <= 0)
        return false;
    enter_interrupt_driver(c, layout);
    const bool inactive = R(2) == 0;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (inactive) {
        R(31) = layout->restart + 0x2c;
        R(4) = R(16) + 0x38;
        NC_POLL(c, 2);
        nc_call(c, layout->install_hook); /* HookEntryInt */
        set_reg(c, 4, (layout->ports + 4 + 0x8000u) & 0xffff0000u);
        load_word(c, 4, layout->ports + 4);
        set_reg(c, 3, (layout->state + 0x32 + 0x8000u) & 0xffff0000u);
        R(3) = MEM_R16(layout->state + 0x32);
        NC_POLL(c, NC_LOAD_CYCLES);
        set_reg(c, 2, 1);
        MEM_W16(R(16), (u16)R(2));
        NC_POLL(c, 1);
        MEM_W16(R(4), (u16)R(3));
        NC_POLL(c, 1);
        set_reg(c, 3, (layout->ports + 8 + 0x8000u) & 0xffff0000u);
        load_word(c, 3, layout->ports + 8);
        set_reg(c, 2, (layout->state + 0x34 + 0x8000u) & 0xffff0000u);
        load_word(c, 2, layout->state + 0x34);
        NC_POLL(c, 1);
        MEM_W32(R(3), R(2));
        NC_POLL(c, 1);
        R(31) = layout->restart + 0x68;
        NC_POLL(c, 2);
        nc_call(c, layout->exit_critical); /* ExitCriticalSection */
        R(2) = R(16);
        NC_POLL(c, 2);
    } else {
        set_reg(c, 2, 0);
    }
    load_word(c, 31, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2);
    return true;
}

/* The IRQ, VSync and DMA initializers use identical word-clear loops. */
static inline bool clear_interrupt_words(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 8);
    bool more = R(5) != 0;
    R(2) = R(5) - 1;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    if (more) {
        set_reg(c, 3, UINT32_MAX);
        do {
            MEM_W32(R(4), 0);
            NC_POLL(c, 1);
            set_reg(c, 2, R(2) - 1);
            more = R(2) != R(3);
            R(4) += 4;
            NC_POLL(c, 2);
        } while (more);
    }
    set_reg(c, 29, R(29) + 8);
    NC_POLL(c, 2);
    return true;
}

typedef struct {
    u32 slots, entry, clear, register_irq, handler, setter;
} InterruptInitLayout;

/* Clear the DMA callback table and DICR, then register the channel IRQ handler. */
static inline bool start_dma(CPUState *c, const InterruptInitLayout *layout) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    set_reg(c, 4, (layout->slots + 0x8000u) & 0xffff0000u);
    set_reg(c, 4, layout->slots);
    save_word(c, R(29) + 16, R(31));
    R(31) = layout->entry + 0x18;
    R(5) = 8;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, layout->clear); /* clear eight callback slots */

    set_reg(c, 4, 3); /* DMA IRQ */
    set_reg(c, 2, (layout->slots - 4 + 0x8000u) & 0xffff0000u);
    load_word(c, 2, layout->slots - 4);
    set_reg(c, 5, (layout->handler + 0x8000u) & 0xffff0000u);
    set_reg(c, 5, layout->handler); /* trapIntrDMA */
    MEM_W32(R(2), 0);
    NC_POLL(c, 1);
    R(31) = layout->entry + 0x38;
    NC_POLL(c, 2);
    nc_call(c, layout->register_irq); /* InterruptCallback */
    set_reg(c, 2, (layout->setter + 0x8000u) & 0xffff0000u);
    set_reg(c, 2, layout->setter); /* setIntrDMA */
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2);
    return true;
}

/* Initialize timer 1 and the VBlank callback table, then return its slot setter. */
static inline bool start_vsync(CPUState *c, const InterruptInitLayout *layout) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 24);
    set_reg(c, 4, (layout->slots + 0x8000u) & 0xffff0000u);
    set_reg(c, 4, layout->slots);
    set_reg(c, 3, (layout->slots + 36 + 0x8000u) & 0xffff0000u);
    load_word(c, 3, layout->slots + 36);
    set_reg(c, 2, 0x107);
    save_word(c, R(29) + 16, R(31));
    save_word(c, R(3), R(2)); /* timer 1 mode */
    set_reg(c, 1, (layout->slots + 32 + 0x8000u) & 0xffff0000u);
    save_word(c, layout->slots + 32, 0); /* VBlank count */
    R(31) = layout->entry + 0x30;
    R(5) = 8;
    NC_POLL(c, 2 * NC_INSN_CYCLES);
    nc_call(c, layout->clear); /* clear the callback slots */

    set_reg(c, 5, (layout->handler + 0x8000u) & 0xffff0000u);
    set_reg(c, 5, layout->handler); /* trapIntrVSync */
    R(31) = layout->entry + 0x40;
    R(4) = 0;
    NC_POLL(c, 2);
    nc_call(c, layout->register_irq); /* InterruptCallback */
    set_reg(c, 2, (layout->setter + 0x8000u) & 0xffff0000u);
    set_reg(c, 2, layout->setter); /* setIntrVSync */
    load_word(c, 31, R(29) + 16);
    set_reg(c, 29, R(29) + 24);
    NC_POLL(c, 2);
    return true;
}

/* Count this VBlank and visit the live table so callbacks can change later slots. */
static inline bool dispatch_vblank(CPUState *c, u32 slots, u32 resume) {
    if (c->budget <= 0)
        return false;
    const u32 counter = slots + 8 * sizeof(u32);
    const u32 counter_hi = (counter + 0x8000u) & 0xffff0000u;
    set_reg(c, 2, counter_hi);
    load_word(c, 2, counter);
    set_reg(c, 29, R(29) - 32);
    save_word(c, R(29) + 20, R(17));
    set_reg(c, 17, 0);
    save_word(c, R(29) + 16, R(16));
    set_reg(c, 16, (slots + 0x8000u) & 0xffff0000u);
    set_reg(c, 16, slots);
    save_word(c, R(29) + 24, R(31));
    set_reg(c, 2, R(2) + 1);
    set_reg(c, 1, counter_hi);
    save_word(c, counter, R(2));
    set_reg(c, 2, counter_hi);
    load_word(c, 2, counter);

    bool more;
    do {
        load_word(c, 2, R(16));
        NC_POLL(c, 1);
        bool occupied = R(2) != 0;
        R(16) += 4;
        NC_POLL(c, 2);
        if (occupied) {
            u32 callback = R(2);
            R(31) = resume;
            NC_POLL(c, 2);
            nc_call(c, callback);
        }
        set_reg(c, 17, R(17) + 1);
        set_reg(c, 2, (s32)R(17) < 8);
        more = R(2) != 0;
        NC_POLL(c, 2);
    } while (more);
    load_word(c, 31, R(29) + 24);
    load_word(c, 17, R(29) + 20);
    load_word(c, 16, R(29) + 16);
    set_reg(c, 29, R(29) + 32);
    NC_POLL(c, 2);
    return true;
}

#endif
