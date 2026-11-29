#include "decomp/credits.h"
#include "decomp/guest_ops.h"
#include "decomp/heap.h"
#include "decomp/shared_record.h"

/* CREDITS.EXE 80018C8C. The display loop polls the first InitPAD buffer after VSync. Each
 * instruction polls as on the disc, so the pad packet can change during the read. */
bool nc_credits_skip_input(CPUState *c) {
    if (c->budget <= 0)
        return false;
    bool taken;
    set_address(c, 2, 0x80024ca4);
    load_byte(c, 2, R(2));
    set_reg(c, 3, 0xff);
    set_reg(c, 2, R(2) & 0xff);
    taken = R(2) == R(3);
    R(2) = 0;
    if (guest_branch(c, taken)) /* no controller */
        goto done;
    set_reg(c, 2, guest_hi(0x80024ca6));
    load_half(c, 2, 0x80024ca6);
    set_reg(c, 3, guest_hi(0x80024ca5));
    load_byte(c, 3, 0x80024ca5);
    set_reg(c, 2, ~R(2));
    set_reg(c, 4, R(2) & 0xffff);
    set_reg(c, 3, R(3) >> 4);
    set_reg(c, 2, 4);
    taken = R(3) == R(2);
    R(2) = 7;
    if (!guest_branch(c, taken)) {
        taken = R(3) != R(2);
        R(2) = 0;
        if (guest_branch(c, taken)) /* neither digital nor analog */
            goto done;
    }
    set_reg(c, 2, R(4) & 0x4000); /* Cross */
    taken = R(2) != 0;
    R(2) = 1;
    if (guest_branch(c, taken))
        goto done;
    set_reg(c, 2, R(4) & 0x0008); /* Start */
    taken = R(2) != 0;
    R(2) = 1;
    if (guest_branch(c, taken))
        goto done;
    set_reg(c, 2, 0);
done:
    guest_return(c);
    return true;
}

/* Build the SpuCommonAttr used by the per-frame CD fade. The caller supplies
 * independent channel levels; zero converts to 0xffff, as on the disc. */
bool nc_credits_set_cd_volume(CPUState *c) {
    if (c->budget <= 0)
        return false;
    set_reg(c, 29, R(29) - 0x40);
    set_reg(c, 2, 0x2c0); /* CD left volume, right volume, and mix enable */
    set_reg(c, 4, R(4) << 7);
    set_reg(c, 4, R(4) - 1);
    set_reg(c, 5, R(5) << 7);
    set_reg(c, 5, R(5) - 1);
    store_word(c, R(29) + 0x10, R(2));
    set_reg(c, 2, 1);
    store_half(c, R(29) + 0x20, R(4));
    set_reg(c, 4, R(29) + 0x10);
    store_word(c, R(29) + 0x38, R(31));
    store_half(c, R(29) + 0x22, R(5));
    MEM_W32(R(29) + 0x28, R(2));
    guest_call(c, 0x8001ed98, 0x8001931c); /* SpuSetCommonAttr */
    guest_leave_ra(c, 0x40, 0x38);
    return true;
}

static const HeapLayout credits_heap = {
    .count = 0x0c,
    .used = 0x10,
    .available = 0x14,
    .head = 0x2c,
    .init = 0x80019454,
    .resize = 0x8001949c,
    .allocate = 0x80019680,
    .release = 0x800197e0,
    .find = 0x800198b0,
    .size = 0x800198ec,
    .fill = 0x8001995c,
    .copy = 0x80019928,
    .print = 0x80019a60,
    .out_of_memory = 0x800180b8,
};

bool nc_credits_init_heap(CPUState *c) {
    return heap_init(c, &credits_heap);
}

bool nc_credits_find_allocation(CPUState *c) {
    return heap_find(c, &credits_heap);
}

bool nc_credits_allocate(CPUState *c) {
    return heap_allocate(c, &credits_heap);
}

bool nc_credits_free(CPUState *c) {
    return heap_release(c, &credits_heap);
}

bool nc_credits_allocation_size(CPUState *c) {
    return heap_size(c, &credits_heap);
}

bool nc_credits_resize(CPUState *c) {
    return heap_resize(c, &credits_heap);
}

bool nc_credits_init_shared_record(CPUState *c) {
    return init_shared_record(c, 8);
}

/* The four legacy allocation entry points only print a diagnostic. The
 * original messages are in the executable's data segment. */
bool nc_credits_heap_warning(CPUState *c, NcHeapWarning warning) {
    static const struct {
        u32 entry, message;
    } sites[] = {
        [NC_WARN_CALLOC] = {0x800193b4, 0x8001800c},
        [NC_WARN_MALLOC] = {0x800193dc, 0x80018038},
        [NC_WARN_REALLOC] = {0x80019404, 0x80018064},
        [NC_WARN_FREE] = {0x8001942c, 0x80018090},
    };
    return heap_warning(c, sites[warning].entry, sites[warning].message, 0x80019a60);
}
