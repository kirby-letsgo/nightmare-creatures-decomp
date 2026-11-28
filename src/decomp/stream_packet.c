/* unpack_packet(packet, unpacked) in the FMV players, instruction by instruction. After clearing
 * the 0x78-byte output it copies the primitive's first word, masks out bit 25 (light source
 * calculation off) and finds the primitive kind with a binary search compiled from a switch.
 * Each of the sixteen kinds calls GetGraphDebug, prints its name at level 2, then copies fixed
 * bytes and halfwords from the packet into the unpacked form. Every copy is lbu/lhu v0, nop,
 * sb/sh v0, except the last, whose load goes to v1, followed by `ori v0, zero, size` and a `j`
 * with the store in its delay slot. The table lists those copies in the order the code runs
 * them. Returns the packet size, or -1 after printing an unsupported type. */
#include "decomp/stream_packet.h"
#include "decomp/guest_ops.h"

typedef struct {
    u8 half, src, dst;
} StreamPacketCopy;

typedef struct {
    u32 kind;       /* the masked first word */
    u16 offset;     /* the case's first instruction, from the entry */
    u8 size, count; /* the returned packet size and the number of copies */
    StreamPacketCopy copies[26];
} StreamPacketKind;

/* In code order, which is also the order of their debug names. */
/* clang-format off */
static const StreamPacketKind stream_packet_kinds[STREAM_PACKET_KINDS] = {
    {0x20000304, 0x0194, 0x10, 15, {
        {0, 0x04, 0x04}, {0, 0x05, 0x05}, {0, 0x06, 0x06}, {0, 0x04, 0x08}, {0, 0x05, 0x09},
        {0, 0x06, 0x0a}, {0, 0x04, 0x0c}, {0, 0x05, 0x0d}, {0, 0x06, 0x0e}, {1, 0x0a, 0x68},
        {1, 0x0c, 0x6a}, {1, 0x0e, 0x6c}, {1, 0x08, 0x70}, {1, 0x08, 0x72}, {1, 0x08, 0x74},
    }},
    {0x30000406, 0x0270, 0x14, 15, {
        {0, 0x04, 0x04}, {0, 0x05, 0x05}, {0, 0x06, 0x06}, {0, 0x04, 0x08}, {0, 0x05, 0x09},
        {0, 0x06, 0x0a}, {0, 0x04, 0x0c}, {0, 0x05, 0x0d}, {0, 0x06, 0x0e}, {1, 0x0a, 0x68},
        {1, 0x0e, 0x6a}, {1, 0x12, 0x6c}, {1, 0x08, 0x70}, {1, 0x0c, 0x72}, {1, 0x10, 0x74},
    }},
    {0x24000507, 0x034c, 0x18, 14, {
        {1, 0x0a, 0x14}, {1, 0x06, 0x16}, {0, 0x04, 0x18}, {0, 0x05, 0x19}, {0, 0x08, 0x1a},
        {0, 0x09, 0x1b}, {0, 0x0c, 0x1c}, {0, 0x0d, 0x1d}, {1, 0x12, 0x68}, {1, 0x14, 0x6a},
        {1, 0x16, 0x6c}, {1, 0x10, 0x70}, {1, 0x10, 0x72}, {1, 0x10, 0x74},
    }},
    {0x34000609, 0x041c, 0x1c, 14, {
        {1, 0x0a, 0x14}, {1, 0x06, 0x16}, {0, 0x04, 0x18}, {0, 0x05, 0x19}, {0, 0x08, 0x1a},
        {0, 0x09, 0x1b}, {0, 0x0c, 0x1c}, {0, 0x0d, 0x1d}, {1, 0x12, 0x68}, {1, 0x16, 0x6a},
        {1, 0x1a, 0x6c}, {1, 0x10, 0x70}, {1, 0x14, 0x72}, {1, 0x18, 0x74},
    }},
    {0x21010304, 0x04ec, 0x10, 12, {
        {0, 0x04, 0x04}, {0, 0x05, 0x05}, {0, 0x06, 0x06}, {0, 0x04, 0x08}, {0, 0x05, 0x09},
        {0, 0x06, 0x0a}, {0, 0x04, 0x0c}, {0, 0x05, 0x0d}, {0, 0x06, 0x0e}, {1, 0x08, 0x68},
        {1, 0x0a, 0x6a}, {1, 0x0c, 0x6c},
    }},
    {0x31010506, 0x05a4, 0x18, 12, {
        {0, 0x04, 0x04}, {0, 0x05, 0x05}, {0, 0x06, 0x06}, {0, 0x08, 0x08}, {0, 0x09, 0x09},
        {0, 0x0a, 0x0a}, {0, 0x0c, 0x0c}, {0, 0x0d, 0x0d}, {0, 0x0e, 0x0e}, {1, 0x10, 0x68},
        {1, 0x12, 0x6a}, {1, 0x14, 0x6c},
    }},
    {0x25010607, 0x065c, 0x1c, 20, {
        {1, 0x0a, 0x14}, {1, 0x06, 0x16}, {0, 0x04, 0x18}, {0, 0x05, 0x19}, {0, 0x08, 0x1a},
        {0, 0x09, 0x1b}, {0, 0x0c, 0x1c}, {0, 0x0d, 0x1d}, {0, 0x10, 0x04}, {0, 0x11, 0x05},
        {0, 0x12, 0x06}, {0, 0x10, 0x08}, {0, 0x11, 0x09}, {0, 0x12, 0x0a}, {0, 0x10, 0x0c},
        {0, 0x11, 0x0d}, {0, 0x12, 0x0e}, {1, 0x14, 0x68}, {1, 0x16, 0x6a}, {1, 0x18, 0x6c},
    }},
    {0x35010809, 0x0774, 0x24, 20, {
        {1, 0x0a, 0x14}, {1, 0x06, 0x16}, {0, 0x04, 0x18}, {0, 0x05, 0x19}, {0, 0x08, 0x1a},
        {0, 0x09, 0x1b}, {0, 0x0c, 0x1c}, {0, 0x0d, 0x1d}, {1, 0x1c, 0x68}, {1, 0x1e, 0x6a},
        {1, 0x20, 0x6c}, {0, 0x10, 0x04}, {0, 0x11, 0x05}, {0, 0x12, 0x06}, {0, 0x14, 0x08},
        {0, 0x15, 0x09}, {0, 0x16, 0x0a}, {0, 0x18, 0x0c}, {0, 0x19, 0x0d}, {0, 0x1a, 0x0e},
    }},
    {0x28000405, 0x088c, 0x14, 20, {
        {0, 0x04, 0x04}, {0, 0x05, 0x05}, {0, 0x06, 0x06}, {0, 0x04, 0x08}, {0, 0x05, 0x09},
        {0, 0x06, 0x0a}, {0, 0x04, 0x0c}, {0, 0x05, 0x0d}, {0, 0x06, 0x0e}, {0, 0x04, 0x10},
        {0, 0x05, 0x11}, {0, 0x06, 0x12}, {1, 0x0a, 0x68}, {1, 0x0c, 0x6a}, {1, 0x0e, 0x6c},
        {1, 0x10, 0x6e}, {1, 0x08, 0x70}, {1, 0x08, 0x72}, {1, 0x08, 0x74}, {1, 0x08, 0x76},
    }},
    {0x38000508, 0x09a4, 0x18, 20, {
        {0, 0x04, 0x04}, {0, 0x05, 0x05}, {0, 0x06, 0x06}, {0, 0x04, 0x08}, {0, 0x05, 0x09},
        {0, 0x06, 0x0a}, {0, 0x04, 0x0c}, {0, 0x05, 0x0d}, {0, 0x06, 0x0e}, {0, 0x04, 0x10},
        {0, 0x05, 0x11}, {0, 0x06, 0x12}, {1, 0x0a, 0x68}, {1, 0x0e, 0x6a}, {1, 0x12, 0x6c},
        {1, 0x16, 0x6e}, {1, 0x08, 0x70}, {1, 0x0c, 0x72}, {1, 0x10, 0x74}, {1, 0x14, 0x76},
    }},
    {0x2c000709, 0x0abc, 0x20, 18, {
        {1, 0x0a, 0x14}, {1, 0x06, 0x16}, {0, 0x04, 0x18}, {0, 0x05, 0x19}, {0, 0x08, 0x1a},
        {0, 0x09, 0x1b}, {0, 0x0c, 0x1c}, {0, 0x0d, 0x1d}, {0, 0x10, 0x1e}, {0, 0x11, 0x1f},
        {1, 0x16, 0x68}, {1, 0x18, 0x6a}, {1, 0x1a, 0x6c}, {1, 0x1c, 0x6e}, {1, 0x14, 0x70},
        {1, 0x14, 0x72}, {1, 0x14, 0x74}, {1, 0x14, 0x76},
    }},
    {0x3c00080c, 0x0bbc, 0x24, 18, {
        {1, 0x0a, 0x14}, {1, 0x06, 0x16}, {0, 0x04, 0x18}, {0, 0x05, 0x19}, {0, 0x08, 0x1a},
        {0, 0x09, 0x1b}, {0, 0x0c, 0x1c}, {0, 0x0d, 0x1d}, {0, 0x10, 0x1e}, {0, 0x11, 0x1f},
        {1, 0x16, 0x68}, {1, 0x1a, 0x6a}, {1, 0x1e, 0x6c}, {1, 0x22, 0x6e}, {1, 0x14, 0x70},
        {1, 0x18, 0x72}, {1, 0x1c, 0x74}, {1, 0x20, 0x76},
    }},
    {0x29010305, 0x0cbc, 0x10, 16, {
        {0, 0x04, 0x04}, {0, 0x05, 0x05}, {0, 0x06, 0x06}, {0, 0x04, 0x08}, {0, 0x05, 0x09},
        {0, 0x06, 0x0a}, {0, 0x04, 0x0c}, {0, 0x05, 0x0d}, {0, 0x06, 0x0e}, {0, 0x04, 0x10},
        {0, 0x05, 0x11}, {0, 0x06, 0x12}, {1, 0x08, 0x68}, {1, 0x0a, 0x6a}, {1, 0x0c, 0x6c},
        {1, 0x0e, 0x6e},
    }},
    {0x39010608, 0x0da4, 0x1c, 16, {
        {0, 0x04, 0x04}, {0, 0x05, 0x05}, {0, 0x06, 0x06}, {0, 0x08, 0x08}, {0, 0x09, 0x09},
        {0, 0x0a, 0x0a}, {0, 0x0c, 0x0c}, {0, 0x0d, 0x0d}, {0, 0x0e, 0x0e}, {0, 0x10, 0x10},
        {0, 0x11, 0x11}, {0, 0x12, 0x12}, {1, 0x14, 0x68}, {1, 0x16, 0x6a}, {1, 0x18, 0x6c},
        {1, 0x1a, 0x6e},
    }},
    {0x2d010709, 0x0e8c, 0x20, 26, {
        {1, 0x0a, 0x14}, {1, 0x06, 0x16}, {0, 0x04, 0x18}, {0, 0x05, 0x19}, {0, 0x08, 0x1a},
        {0, 0x09, 0x1b}, {0, 0x0c, 0x1c}, {0, 0x0d, 0x1d}, {0, 0x10, 0x1e}, {0, 0x11, 0x1f},
        {0, 0x14, 0x04}, {0, 0x15, 0x05}, {0, 0x16, 0x06}, {0, 0x14, 0x08}, {0, 0x15, 0x09},
        {0, 0x16, 0x0a}, {0, 0x14, 0x0c}, {0, 0x15, 0x0d}, {0, 0x16, 0x0e}, {0, 0x14, 0x10},
        {0, 0x15, 0x11}, {0, 0x16, 0x12}, {1, 0x18, 0x68}, {1, 0x1a, 0x6a}, {1, 0x1c, 0x6c},
        {1, 0x1e, 0x6e},
    }},
    {0x3d010a0c, 0x0fec, 0x2c, 26, {
        {1, 0x0a, 0x14}, {1, 0x06, 0x16}, {0, 0x04, 0x18}, {0, 0x05, 0x19}, {0, 0x08, 0x1a},
        {0, 0x09, 0x1b}, {0, 0x0c, 0x1c}, {0, 0x0d, 0x1d}, {0, 0x10, 0x1e}, {0, 0x11, 0x1f},
        {1, 0x24, 0x68}, {1, 0x26, 0x6a}, {1, 0x28, 0x6c}, {1, 0x2a, 0x6e}, {0, 0x14, 0x04},
        {0, 0x15, 0x05}, {0, 0x16, 0x06}, {0, 0x18, 0x08}, {0, 0x19, 0x09}, {0, 0x1a, 0x0a},
        {0, 0x1c, 0x0c}, {0, 0x1d, 0x0d}, {0, 0x1e, 0x0e}, {0, 0x20, 0x10}, {0, 0x21, 0x11},
        {0, 0x22, 0x12},
    }},
};
/* clang-format on */

/* One case: the debug print, then the copies. */
static void stream_unpack_kind(CPUState *c, const StreamPacketLayout *L, unsigned index) {
    const StreamPacketKind *k = &stream_packet_kinds[index];
    const u32 at = L->entry + k->offset;
    guest_call(c, L->graph_debug, at + 8);
    set_reg(c, 3, 2);
    const bool quiet = R(2) != R(3);
    if (!guest_branch(c, quiet)) {
        set_address(c, 4, L->kind_names[index]);
        guest_call(c, L->print, at + 0x24);
    }
    for (unsigned i = 0; i < k->count; i++) {
        const StreamPacketCopy *copy = &k->copies[i];
        const bool last = i + 1 == k->count;
        const unsigned reg = last ? 3 : 2;
        if (copy->half)
            load_half(c, reg, R(16) + copy->src);
        else
            load_byte(c, reg, R(16) + copy->src);
        if (last) {
            set_reg(c, 2, k->size);
            if (copy->half) /* j end, with the store in the delay slot */
                MEM_W16(R(17) + copy->dst, (u16)R(3));
            else
                MEM_W8(R(17) + copy->dst, (u8)R(3));
            guest_branch(c, true);
        } else {
            guest_nop(c);
            if (copy->half)
                store_half(c, R(17) + copy->dst, R(2));
            else
                store_byte(c, R(17) + copy->dst, R(2));
        }
    }
}

/* A node of the compiled binary search, entered with the upper half of its key already in v0.
 * An inner node tests its key with `sltu v0, v0, v1` in the beq delay slot, then goes right
 * when the kind is greater (loading the right key's upper half in the bnez delay slot) or
 * loads the left key's upper half. A node with only a right child loads that child's upper half
 * in its beq delay slot. A leaf loads 0xfdff0000 there and jumps to the unsupported path. */
typedef struct StreamPacketNode {
    u32 key;
    const struct StreamPacketNode *left, *right;
} StreamPacketNode;

static const StreamPacketNode n20000304 = {0x20000304, NULL, NULL};
static const StreamPacketNode n24000507 = {0x24000507, NULL, NULL};
static const StreamPacketNode n28000405 = {0x28000405, NULL, NULL};
static const StreamPacketNode n2c000709 = {0x2c000709, NULL, NULL};
static const StreamPacketNode n30000406 = {0x30000406, NULL, NULL};
static const StreamPacketNode n34000609 = {0x34000609, NULL, NULL};
static const StreamPacketNode n38000508 = {0x38000508, NULL, NULL};
static const StreamPacketNode n3d010a0c = {0x3d010a0c, NULL, NULL};
static const StreamPacketNode n3c00080c = {0x3c00080c, NULL, &n3d010a0c};
static const StreamPacketNode n21010304 = {0x21010304, &n20000304, &n24000507};
static const StreamPacketNode n29010305 = {0x29010305, &n28000405, &n2c000709};
static const StreamPacketNode n31010506 = {0x31010506, &n30000406, &n34000609};
static const StreamPacketNode n39010608 = {0x39010608, &n38000508, &n3c00080c};
static const StreamPacketNode n25010607 = {0x25010607, &n21010304, &n29010305}; /* below the root */
static const StreamPacketNode n35010809 = {0x35010809, &n31010506, &n39010608}; /* above the root */

/* Returns the matching kind, or 0 for the unsupported path (with v0 = 0xfdff0000). */
static u32 stream_packet_search(CPUState *c, const StreamPacketNode *node) {
    for (;;) {
        set_reg(c, 2, R(2) | (node->key & 0xffff));
        const bool hit = R(3) == R(2);
        if (node->left) {
            R(2) = R(2) < R(3);
            if (guest_branch(c, hit))
                return node->key;
            const bool greater = R(2) != 0;
            R(2) = node->right->key & 0xffff0000;
            if (guest_branch(c, greater)) {
                node = node->right;
            } else {
                node = node->left;
                set_reg(c, 2, node->key & 0xffff0000);
            }
        } else if (node->right) {
            R(2) = node->right->key & 0xffff0000;
            if (guest_branch(c, hit))
                return node->key;
            node = node->right;
        } else {
            R(2) = 0xfdff0000;
            if (guest_branch(c, hit))
                return node->key;
            guest_branch(c, true); /* j unsupported; nop */
            return 0;
        }
    }
}

static unsigned stream_packet_kind(u32 kind) {
    unsigned i = 0;
    while (stream_packet_kinds[i].kind != kind)
        i++;
    return i;
}

static bool stream_unpack_packet(CPUState *c, const StreamPacketLayout *L) {
    if (c->budget <= NC_INSN_CYCLES)
        return false;
    set_reg(c, 29, R(29) - 0x20);
    store_word(c, R(29) + 0x10, R(16));
    set_reg(c, 16, R(4));
    store_word(c, R(29) + 0x14, R(17));
    set_reg(c, 17, R(5));
    set_reg(c, 4, R(17));
    set_reg(c, 5, 0);
    store_word(c, R(29) + 0x18, R(31));
    R(6) = 0x78;
    guest_call(c, L->memset, L->entry + 0x28); /* memset(unpacked, 0, 0x78) */
    set_reg(c, 3, 0xfdff0000);
    set_reg(c, 3, R(3) | 0xffff);
    set_reg(c, 4, 0x2d010000);
    load_word(c, 2, R(16));
    set_reg(c, 4, R(4) | 0x0709);
    set_reg(c, 3, R(2) & R(3));

    /* The root compares against a0, with the store of the first word in its delay slot. */
    u32 kind = R(4);
    const bool root = R(3) == R(4);
    MEM_W32(R(17), R(2));
    if (!guest_branch(c, root)) {
        set_reg(c, 2, R(4) < R(3));
        const bool greater = R(2) != 0;
        R(2) = n35010809.key & 0xffff0000;
        if (!guest_branch(c, greater))
            set_reg(c, 2, n25010607.key & 0xffff0000);
        kind = stream_packet_search(c, greater ? &n35010809 : &n25010607);
    }
    if (kind) {
        stream_unpack_kind(c, L, stream_packet_kind(kind));
    } else {
        set_reg(c, 2, R(2) | 0xffff);
        load_word(c, 5, R(17));
        set_address(c, 4, L->unsupported_format);
        R(5) &= R(2);
        guest_call(c, L->print, L->entry + 0x1164);
        set_reg(c, 2, UINT32_MAX);
    }
    guest_leave(c, 0x20, 0x18, 16, 17, 0x10);
    return true;
}

static const StreamPacketLayout stream1_layout = {
    .entry = 0x8001ff38,
    .memset = 0x8001a580,
    .graph_debug = 0x8001ce40,
    .print = 0x8001a6c8,
    .kind_names = {0x80018780, 0x80018788, 0x80018790, 0x80018798, 0x800187a0, 0x800187a4,
                   0x800187a8, 0x800187b0, 0x800187b8, 0x800187c0, 0x800187c8, 0x800187d0,
                   0x800187d8, 0x800187dc, 0x800187e0, 0x800187e8},
    .unsupported_format = 0x800187f0,
};

/* STREAM2.EXE and STREAM3.EXE share these addresses. */
static const StreamPacketLayout stream2_layout = {
    .entry = 0x8001ff10,
    .memset = 0x8001a558,
    .graph_debug = 0x8001ce18,
    .print = 0x8001a6a0,
    .kind_names = {0x8001876c, 0x80018774, 0x8001877c, 0x80018784, 0x8001878c, 0x80018790,
                   0x80018794, 0x8001879c, 0x800187a4, 0x800187ac, 0x800187b4, 0x800187bc,
                   0x800187c4, 0x800187c8, 0x800187cc, 0x800187d4},
    .unsupported_format = 0x800187dc,
};

bool nc_stream1_unpack_packet(CPUState *c) {
    return stream_unpack_packet(c, &stream1_layout);
}

bool nc_stream2_unpack_packet(CPUState *c) {
    return stream_unpack_packet(c, &stream2_layout);
}

bool nc_stream3_unpack_packet(CPUState *c) {
    return stream_unpack_packet(c, &stream2_layout);
}
