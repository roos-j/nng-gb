#pragma bank 25
/* Adding user declarations: kernel checks, compaction of the node arena, declaration records. */
#include <string.h>
#include "sb.h"
#include "sbenv.h"

/* ---------------------------------------------------------------- compaction
   Nodes are hash-consed and children are always older than parents, so the nodes reachable from
   the new declaration (ids >= sb_perm) can be slid down in id order: new id = sb_perm + rank. */
#define MARK_ADDR 0xA000         /* bitmap in hash bank 11 (rebuilt afterwards anyway) */
static uint8_t mark_get(uint16_t id) {
    uint16_t i = id - sb_perm;
    sb_ram_bank(SB_HASH_BANK);
    return (((uint8_t *)MARK_ADDR)[i >> 3] >> (i & 7)) & 1;
}
static void mark_set(uint16_t id) {
    uint16_t i = id - sb_perm;
    sb_ram_bank(SB_HASH_BANK);
    ((uint8_t *)MARK_ADDR)[i >> 3] |= 1 << (i & 7);
}
static void mark(E e) {
    SbNode n;
    while (e != NONE && e != NIL && !IS_ROM(e) && e >= sb_perm && !mark_get(e)) {
        mark_set(e);
        sb_rd(e, &n);
        switch (TAG(n)) {
        case T_SORT: case T_LSUCC: e = n.a; continue;
        case T_CONST: e = n.b; continue;
        case T_APP: case T_LAM: case T_PI: case T_LMAX: case T_LIMAX: case T_LCONS:
            mark(n.a); e = n.b; continue;
        case T_LET: mark(n.a); mark(n.b); e = n.c; continue;
        case T_LETB: e = n.a; continue;
        case T_PROJ: e = n.c; continue;
        default: return;
        }
    }
}
/* rank table: number of marked nodes before each block of 64 */
#define RANK_ADDR 0xB400
static uint16_t new_id(E e) {
    uint16_t i, r, b;
    if (e == NONE || e == NIL || IS_ROM(e) || e < sb_perm) return e;
    i = e - sb_perm;
    sb_ram_bank(SB_HASH_BANK);
    r = ((uint16_t *)RANK_ADDR)[i >> 6];
    for (b = i & ~63; b < i; b++)
        if ((((uint8_t *)MARK_ADDR)[b >> 3] >> (b & 7)) & 1) r++;
    return sb_perm + r;
}
static void remap_node(SbNode *n) {
    switch (TAG(*n)) {
    case T_SORT: case T_LSUCC: n->a = new_id(n->a); break;
    case T_CONST: n->b = new_id(n->b); break;
    case T_APP: case T_LAM: case T_PI: case T_LMAX: case T_LIMAX: case T_LCONS:
        n->a = new_id(n->a); n->b = new_id(n->b); break;
    case T_LET: n->a = new_id(n->a); n->b = new_id(n->b); n->c = new_id(n->c); break;
    case T_LETB: n->a = new_id(n->a); break;
    case T_PROJ: n->c = new_id(n->c); break;
    }
}
/* keep only what roots[] reach (roots are updated in place), then commit */
void sb_keep(uint8_t nroots, E *roots) BANKED {
    uint16_t cnt = sb_top - sb_perm, i, r = 0;
    SbNode n;
    sb_ram_bank(SB_HASH_BANK);
    memset((void *)MARK_ADDR, 0, (cnt >> 3) + 1);
    for (i = 0; i < nroots; i++) mark(roots[i]);
    /* ranks per block */
    for (i = 0; i < cnt; i++) {
        if ((i & 63) == 0) { sb_ram_bank(SB_HASH_BANK); ((uint16_t *)RANK_ADDR)[i >> 6] = r; }
        if (mark_get(sb_perm + i)) r++;
    }
    /* slide down (new ids are never above old ids) */
    for (i = 0; i < cnt; i++) {
        E old = sb_perm + i;
        if (!mark_get(old)) continue;
        sb_rd(old, &n);
        remap_node(&n);
        {
            E nid = new_id(old);
            sb_ram_bank(SB_ARENA_BANK0 + (uint8_t)(nid >> 10));
            memcpy((uint8_t *)0xA000 + ((nid & 1023) << 3), &n, 8);
        }
    }
    for (i = 0; i < nroots; i++) roots[i] = new_id(roots[i]);
    sb_top = sb_perm + r;
    sb_commit();
    sb_reset();      /* rebuilds the hash table over the permanent nodes */
}

/* ---------------------------------------------------------------- declaration records */
#define UD_COUNT (*(uint16_t *)0xA004)
#define UD_TOP (*(uint16_t *)0xA006)
#define UD_OFF ((uint16_t *)0xA310)
#define UD_BASE 0xB000
#define UD_END 0xC000
#define MAXUD 96
static uint16_t wpos;
static void w8(uint8_t v) {
    sb_ram_bank(SB_USER_BANK);
    if (UD_BASE + wpos >= UD_END) sb_fail("too many declarations");
    *((uint8_t *)UD_BASE + wpos++) = v;
}
static void w16(uint16_t v) { w8(v & 255); w8(v >> 8); }
static void begin_record(uint16_t name, uint8_t kind, E lps, E type, E value, uint16_t height) {
    uint8_t n = 0; E l = lps; SbNode c;
    sb_ram_bank(SB_USER_BANK);
    if (UD_COUNT >= MAXUD) sb_fail("too many declarations");
    wpos = UD_TOP;
    while (l != NIL) { sb_rd(l, &c); l = c.b; n++; }
    w16(name); w8(kind); w8(n);
    l = lps;
    while (l != NIL) { SbNode p; sb_rd(l, &c); sb_rd(c.a, &p); w16(p.a); l = c.b; }
    w16(type); w16(value == NONE ? NIL : value); w16(height);
}
static void end_record(void) {
    sb_ram_bank(SB_USER_BANK);
    UD_OFF[UD_COUNT] = UD_TOP;
    UD_COUNT++;
    UD_TOP = wpos;
}
void env_user_reset(void) BANKED {
    sb_ram_bank(SB_USER_BANK);
    UD_COUNT = 0; UD_TOP = 0;
}

/* ---------------------------------------------------------------- kernel: definitions and axioms */
static uint16_t max_height;
static void heights(E e) {
    SbNode n;
    Decl d;
    while (e != NONE) {
        sb_rd(e, &n);
        switch (TAG(n)) {
        case T_CONST:
            if (env_find(n.a, &d) && d.kind == K_DEFN && d.height > max_height) max_height = d.height;
            return;
        case T_APP: case T_LAM: case T_PI: heights(n.a); e = n.b; continue;
        case T_LET: heights(n.a); heights(n.b); { SbNode lb; sb_rd(n.c, &lb); e = lb.a; } continue;
        case T_PROJ: e = n.c; continue;
        default: return;
        }
    }
}
static void check_closed(E e) {
    SbNode n; sb_rd(e, &n);
    if (LBR(n) || HASFV(n)) sb_fail("declaration has free variables");
}
/* kind: K_DEFN, K_THM or K_AXIOM. Fails (longjmp) on error. */
void sb_add_decl(uint16_t name, uint8_t kind, E lps, E type, E value) BANKED {
    Decl d;
    E s, roots[2];
    if (env_find(name, &d)) sb_fail("already declared");
    check_closed(type);
    tc_lparams = lps;
    s = tc_ensure_sort(tc_infer(type, 0));
    if (kind == K_THM) { SbNode sn; sb_rd(s, &sn); if (!lv_is_zero(sn.a)) sb_fail("theorem type is not a proposition"); }
    if (kind != K_AXIOM) {
        check_closed(value);
        if (!tc_is_def_eq(tc_infer(value, 0), type)) sb_fail("type mismatch");
    }
    max_height = 0;
    if (kind == K_DEFN) heights(value);
    {
        E r3[3];
        r3[0] = type; r3[1] = kind == K_AXIOM ? NONE : value; r3[2] = lps;
        sb_keep(3, r3);
        roots[0] = r3[0]; roots[1] = r3[1]; lps = r3[2];
    }
    begin_record(name, kind, lps, roots[0], roots[1], kind == K_DEFN ? max_height + 1 : 0);
    end_record();
}

/* record writing for other modules (inductive types) */
void sb_rec_begin(uint16_t name, uint8_t kind, E lps, E type, E value, uint16_t height) BANKED {
    begin_record(name, kind, lps, type, value, height);
}
void sb_rec_w8(uint8_t v) BANKED { w8(v); }
void sb_rec_w16(uint16_t v) BANKED { w16(v); }
void sb_rec_end(void) BANKED { end_record(); }
void env_cache_clear(void) BANKED;
uint16_t sb_rec_mark(void) BANKED { sb_ram_bank(SB_USER_BANK); return UD_COUNT; }
void sb_rec_rollback(uint16_t m) BANKED {
    sb_ram_bank(SB_USER_BANK);
    if (m < UD_COUNT) { UD_TOP = UD_OFF[m]; UD_COUNT = m; }
    env_cache_clear();
}
