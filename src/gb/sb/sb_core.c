#pragma bank 23
/* Sandbox core: node arena with hash-consing, names, levels, expressions, substitution,
   local context and the environment (port of src/reference/sandbox/expr.py, level.py, kernel.Env). */
#include <string.h>
#include "sb.h"
#include "sbenv.h"
#include "sbstatic.h"

uint16_t sb_top, sb_perm, sb_nfvars;
uint8_t sb_err;
const char *sb_errmsg;
uint16_t sb_nat_name, sb_natzero_name, sb_natsucc_name;
void sb_ram_forget(void) NONBANKED;

/* ---------------------------------------------------------------- arena */
static void wr_node(E id, const SbNode *n) {
    sb_ram_bank(SB_ARENA_BANK0 + (uint8_t)(id >> 10));
    memcpy((uint8_t *)0xA000 + ((id & 1023) << 3), n, 8);
}
static uint16_t hslot_get(uint16_t h) {
    sb_ram_bank(SB_HASH_BANK + (uint8_t)(h >> 12));
    return ((uint16_t *)0xA000)[h & 4095];
}
static void hslot_set(uint16_t h, uint16_t v) {
    sb_ram_bank(SB_HASH_BANK + (uint8_t)(h >> 12));
    ((uint16_t *)0xA000)[h & 4095] = v;
}
static uint16_t hash_node(const SbNode *n) {
    uint16_t h = n->t * 31u + n->a;
    h = h * 33u + n->b;
    h = h * 33u + n->c;
    h ^= h >> 7;
    return h & (SB_HASH_SIZE - 1);
}
static void hash_insert(E id, const SbNode *n) {
    uint16_t h = hash_node(n);
    while (hslot_get(h)) h = (h + 1) & (SB_HASH_SIZE - 1);
    hslot_set(h, id);
}
static void hash_clear(void) {
    for (uint8_t b = 0; b < 2; b++) { sb_ram_bank(SB_HASH_BANK + b); memset((void *)0xA000, 0, 8192); }
}


E sb_mk(uint8_t t, uint8_t f, uint16_t a, uint16_t b, uint16_t c) BANKED {
    SbNode n, m;
    uint16_t h, id;
    n.t = t; n.f = f; n.a = a; n.b = b; n.c = c;
    h = hash_node(&n);
    while ((id = hslot_get(h))) {
        sb_rd(id, &m);
        if (m.t == n.t && m.f == n.f && m.a == n.a && m.b == n.b && m.c == n.c) return id;
        h = (h + 1) & (SB_HASH_SIZE - 1);
    }
    if (sb_top >= SB_MAX_NODE) { sb_fail("out of memory"); return sb_top - 1; }
    id = sb_top++;
    wr_node(id, &n);
    hslot_set(h, id);
    return id;
}

/* ---------------------------------------------------------------- names
   SB_USER_BANK layout: 0xA000 counters, 0xA010 user name offsets (384), 0xA310 user decl offsets (96),
   0xA400 name pool (2 KB), 0xAC00 name hash (512 entries), 0xB000 declaration records (4 KB). */
#define UN_COUNT (*(uint16_t *)0xA000)
#define UN_TOP (*(uint16_t *)0xA002)
#define UN_OFF ((uint16_t *)0xA010)
#define UN_POOL 0xA400
#define UN_POOL_END 0xAC00
#define NH ((uint16_t *)0xAC00)
#define NH_SIZE 512
#define MAXUN 384

uint16_t name_count(void) BANKED { sb_ram_bank(SB_USER_BANK); return SB_NNAMES + UN_COUNT; }
void name_str(uint16_t id, char *out, uint8_t max) BANKED {
    if (id < SB_NNAMES) {
        uint16_t off, i = 0;
        char tmp[40];
        sb_rom_copy(SB_TABLES_BANK, &sb_name_off[id], &off, 2);
        sb_rom_copy(SB_NAMES_BANK, sb_names_0 + off, tmp, 40);
        while (i + 1 < max && tmp[i]) { out[i] = tmp[i]; i++; }
        out[i] = 0;
        return;
    }
    sb_ram_bank(SB_USER_BANK);
    {
        const char *s = (const char *)UN_POOL + UN_OFF[id - SB_NNAMES];
        uint8_t i = 0;
        while (s[i] && i + 1 < max) { out[i] = s[i]; i++; }
        out[i] = 0;
    }
}
static uint16_t name_hash(const char *s) {
    uint16_t h = 5381;
    while (*s) h = h * 33u + (uint8_t)*s++;
    return h & (NH_SIZE - 1);
}
/* user names only (at most MAXUN < NH_SIZE, so the table never fills); ROM names have their own
   hash table in ROM (sb_name_hash, built by gen_sbenv.py with the same hash function) */
static void nh_insert(const char *s, uint16_t id) {
    uint16_t h = name_hash(s);
    sb_ram_bank(SB_USER_BANK);
    while (NH[h]) h = (h + 1) & (NH_SIZE - 1);
    NH[h] = id + 1;
}
static uint16_t rom_name_hash(const char *s) {
    uint16_t h = 5381;
    while (*s) h = h * 33u + (uint8_t)*s++;
    return h & (SB_RNH - 1);
}
uint16_t name_find_w(const char *s) BANKED {
    char buf[40];
    uint16_t h = rom_name_hash(s), id, k;
    for (k = 0; k < SB_RNH; k++) {
        sb_rom_copy(SB_TABLES_BANK, &sb_name_hash[h], &id, 2);
        if (!id) break;
        name_str(id - 1, buf, 40);
        if (!strcmp(buf, s)) return id - 1;
        h = (h + 1) & (SB_RNH - 1);
    }
    h = name_hash(s);
    for (k = 0; k < NH_SIZE; k++) {
        sb_ram_bank(SB_USER_BANK);
        id = NH[h];
        if (!id) return 0xFFFF;
        name_str(id - 1, buf, 40);
        if (!strcmp(buf, s)) return id - 1;
        h = (h + 1) & (NH_SIZE - 1);
    }
    return 0xFFFF;
}
uint16_t name_intern_w(const char *s) BANKED {
    uint16_t id = name_find_w(s), l;
    if (id != 0xFFFF) return id;
    sb_ram_bank(SB_USER_BANK);
    l = strlen(s) + 1;
    if (UN_COUNT >= MAXUN || UN_POOL + UN_TOP + l > UN_POOL_END) { sb_fail("too many names"); return 0; }
    UN_OFF[UN_COUNT] = UN_TOP;
    memcpy((char *)UN_POOL + UN_TOP, s, l);
    UN_TOP += l;
    id = SB_NNAMES + UN_COUNT++;
    nh_insert(s, id);
    return id;
}

/* ---------------------------------------------------------------- init / reset */
static uint16_t perm_fvars;
void sb_init(void) BANKED {
    ENABLE_RAM;
    /* the mode memory holds whatever the game left there */
    memset(&SBS->v, 0, sizeof(SbVars));
    SBS->nat_ready = 0;
    SBS->v.u_deep = 1;
    sb_ram_forget();
    hash_clear();
    sb_top = 1; sb_perm = 1; sb_nfvars = 0; perm_fvars = 0; sb_err = 0;
    SBS->modmask = 0xFFFFFFFF;
    big_reset_perm();
    sb_ram_bank(SB_USER_BANK);
    memset((void *)0xA000, 0, 0x400);
    memset((void *)NH, 0, NH_SIZE * 2);
    env_cache_clear();
    sb_nat_name = name_find("Nat");
    sb_natzero_name = name_find("Nat.zero");
    sb_natsucc_name = name_find("Nat.succ");
}
void sb_commit(void) BANKED { sb_perm = sb_top; }
void sb_reset(void) BANKED {
    SbNode n;
    hash_clear();
    for (E id = 1; id < sb_perm; id++) { sb_rd(id, &n); hash_insert(id, &n); }
    sb_top = sb_perm;
    sb_nfvars = perm_fvars;
    big_reset();
    sb_err = 0;
    tc_clear_caches();
}

/* ---------------------------------------------------------------- levels */
uint8_t sb_hasmv(E e) BANKED {
    SbNode n;
    if (e == NONE || e == NIL || IS_ROM(e)) return 0;
    sb_rd(e, &n);
    return n.t & 0x40;
}
E lv_zero(void) BANKED { return sb_mk(T_LZERO, 0, 0, 0, 0); }
E lv_succ(E l) BANKED { return sb_mk(T_LSUCC | sb_hasmv(l), 0, l, 0, 0); }
E lv_max(E a, E b) BANKED { return sb_mk(T_LMAX | sb_hasmv(a) | sb_hasmv(b), 0, a, b, 0); }
E lv_imax(E a, E b) BANKED { return sb_mk(T_LIMAX | sb_hasmv(a) | sb_hasmv(b), 0, a, b, 0); }
E lv_param(uint16_t name) BANKED { return sb_mk(T_LPARAM, 0, name, 0, 0); }
E lv_mvar(uint16_t id) BANKED { return sb_mk(T_LMVAR | 0x40, 0, id, 0, 0); }
E mk_lcons(E a, E b) BANKED { return sb_mk(T_LCONS | sb_hasmv(a) | sb_hasmv(b), 0, a, b, 0); }
E mk_mvar(uint16_t id) BANKED { return sb_mk(T_MVAR | 0x40, 0, id, 0, 0); }

/* substitute params (list of LPARAM nodes) by levels (list) */
E lv_inst(E l, E ps, E ls) BANKED {
    SbNode n, p, q;
    sb_rd(l, &n);
    switch (TAG(n)) {
    case T_LZERO: case T_LMVAR: return l;
    case T_LSUCC: return lv_succ(lv_inst(n.a, ps, ls));
    case T_LMAX: return lv_max(lv_inst(n.a, ps, ls), lv_inst(n.b, ps, ls));
    case T_LIMAX: return lv_imax(lv_inst(n.a, ps, ls), lv_inst(n.b, ps, ls));
    case T_LPARAM:
        while (ps != NIL && ls != NIL) {
            sb_rd(ps, &p); sb_rd(ls, &q);
            { SbNode pn; sb_rd(p.a, &pn); if (pn.a == n.a) return q.a; }
            ps = p.b; ls = q.b;
        }
        return l;
    }
    return l;
}

/* decision procedure: for each assignment of params to zero / nonzero, compare atom sets */
#define MAXLP 6
static uint16_t lp_names[MAXLP]; static uint8_t nlp;
static void lp_collect(E l) {
    SbNode n; sb_rd(l, &n);
    switch (TAG(n)) {
    case T_LSUCC: lp_collect(n.a); break;
    case T_LMAX: case T_LIMAX: lp_collect(n.a); lp_collect(n.b); break;
    case T_LPARAM: case T_LMVAR: {
        uint16_t key = TAG(n) == T_LMVAR ? (0x8000 | n.a) : n.a;
        for (uint8_t i = 0; i < nlp; i++) if (lp_names[i] == key) return;
        if (nlp < MAXLP) lp_names[nlp++] = key;
    }
    }
}
/* atoms: off[0] constant part, off[1+i] offset of param i (-1 absent) */
typedef struct { int8_t off[MAXLP + 1]; } Atoms;
static uint8_t is_zero_atoms(const Atoms *a) {
    if (a->off[0] > 0) return 0;
    for (uint8_t i = 1; i <= nlp; i++) if (a->off[i] >= 0) return 0;
    return 1;
}
static void eval_atoms(E l, uint8_t zmask, Atoms *r) {
    SbNode n; uint8_t i;
    sb_rd(l, &n);
    for (i = 0; i <= nlp; i++) r->off[i] = -1;
    switch (TAG(n)) {
    case T_LZERO: r->off[0] = 0; return;
    case T_LPARAM: case T_LMVAR: {
        uint16_t key = TAG(n) == T_LMVAR ? (0x8000 | n.a) : n.a;
        for (i = 0; i < nlp; i++) if (lp_names[i] == key) break;
        if ((zmask >> i) & 1) r->off[0] = 0; else r->off[i + 1] = 0;
        return;
    }
    case T_LSUCC:
        eval_atoms(n.a, zmask, r);
        for (i = 0; i <= nlp; i++) if (r->off[i] >= 0) r->off[i]++;
        return;
    default: {
        Atoms b;
        eval_atoms(n.a, zmask, r);
        eval_atoms(n.b, zmask, &b);
        if (TAG(n) == T_LIMAX && is_zero_atoms(&b)) { *r = b; return; }
        for (i = 0; i <= nlp; i++) if (b.off[i] > r->off[i]) r->off[i] = b.off[i];
    }
    }
}
static uint8_t geq_atoms(const Atoms *a, const Atoms *b) {
    uint8_t i, j;
    for (i = 0; i <= nlp; i++) {
        if (b->off[i] < 0) continue;
        if (i == 0) {
            /* constant: some atom of a must reach it (params are >= 1) */
            uint8_t ok = a->off[0] >= b->off[0];
            for (j = 1; j <= nlp && !ok; j++) if (a->off[j] >= 0 && a->off[j] + 1 >= b->off[0]) ok = 1;
            if (!ok) return 0;
        } else if (a->off[i] < b->off[i]) return 0;
    }
    return 1;
}
uint8_t lv_geq(E a, E b) BANKED {
    Atoms x, y;
    uint8_t z, lim;
    if (a == b) return 1;
    if (sb_tag(b) == T_LZERO) return 1;
    nlp = 0; lp_collect(a); lp_collect(b);
    lim = 1 << nlp;
    for (z = 0; z < lim; z++) {
        eval_atoms(a, z, &x); eval_atoms(b, z, &y);
        if (!geq_atoms(&x, &y)) return 0;
        if (z == 255) break;
    }
    return 1;
}
uint8_t lv_equiv(E a, E b) BANKED { return a == b || (lv_geq(a, b) && lv_geq(b, a)); }
uint8_t lv_is_zero(E l) BANKED { return lv_equiv(l, lv_zero()); }

/* ---------------------------------------------------------------- expressions */
static uint8_t max8(uint8_t a, uint8_t b) { return a > b ? a : b; }
E mk_bvar(uint16_t i) BANKED { return sb_mk(T_BVAR, (uint8_t)(i + 1 > 127 ? 127 : i + 1), i, 0, 0); }
E mk_fvar(uint16_t i) BANKED { return sb_mk(T_FVAR, 0x80, i, 0, 0); }
E mk_sort(E l) BANKED { return sb_mk(T_SORT | sb_hasmv(l), 0, l, 0, 0); }
E mk_const(uint16_t name, E levels) BANKED { return sb_mk(T_CONST | sb_hasmv(levels), 0, name, levels, 0); }
E mk_app(E f, E x) BANKED {
    SbNode a, b;
    sb_rd(f, &a); sb_rd(x, &b);
    return sb_mk(T_APP | ((a.t | b.t) & 0x40), max8(LBR(a), LBR(b)) | ((a.f | b.f) & 0x80), f, x, 0);
}
E mk_bind(uint8_t tag, uint8_t bi, uint16_t name, E ty, E body) BANKED {
    SbNode a, b; uint8_t lb;
    sb_rd(ty, &a); sb_rd(body, &b);
    lb = LBR(b) ? LBR(b) - 1 : 0;
    return sb_mk(tag | (bi << 5) | ((a.t | b.t) & 0x40), max8(LBR(a), lb) | ((a.f | b.f) & 0x80), ty, body, name);
}
E mk_let(uint16_t name, E ty, E val, E body) BANKED {
    SbNode a, b, c; uint8_t lb; E lbn;
    sb_rd(ty, &a); sb_rd(val, &b); sb_rd(body, &c);
    lb = LBR(c) ? LBR(c) - 1 : 0;
    lbn = sb_mk(T_LETB | (c.t & 0x40), lb | (c.f & 0x80), body, name, 0);
    return sb_mk(T_LET | ((a.t | b.t | c.t) & 0x40), max8(max8(LBR(a), LBR(b)), lb) | ((a.f | b.f | c.f) & 0x80), ty, val, lbn);
}
E mk_lit_small(uint16_t v) BANKED { return sb_mk(T_LIT | 0x80, 0, v, 0, 0); }
E mk_proj(uint16_t sname, uint16_t idx, E e) BANKED {
    SbNode a; sb_rd(e, &a);
    return sb_mk(T_PROJ | (a.t & 0x40), a.f, sname, idx, e);
}

E app_fn(E e) BANKED {
    SbNode n;
    for (;;) { sb_rd(e, &n); if (TAG(n) != T_APP) return e; e = n.a; }
}
/* the arguments of an application spine, in order; fills at most max of them, returns the count.
   Two passes (count, then fill from the end) so no temporary array is needed on the stack. */
uint8_t app_args(E e, E *out, uint8_t max) BANKED {
    SbNode n; uint8_t k = 0, i;
    E x = e;
    for (;;) { sb_rd(x, &n); if (TAG(n) != T_APP) break; k++; x = n.a; }
    i = k;
    x = e;
    while (i > 0) {
        sb_rd(x, &n);
        i--;
        if (i < max) out[i] = n.b;
        x = n.a;
    }
    return k;
}
E apps(E f, uint8_t n, const E *args) BANKED {
    for (uint8_t i = 0; i < n; i++) f = mk_app(f, args[i]);
    return f;
}

/* rebuild a node with new children (same tag/binder info/name) */
static E rebuild(const SbNode *n, E a, E b, E c) {
    switch (TAG(*n)) {
    case T_APP: return mk_app(a, b);
    case T_LAM: case T_PI: return mk_bind(TAG(*n), BINFO(*n), n->c, a, b);
    case T_LET: {
        SbNode lb; sb_rd(n->c, &lb);
        return mk_let(lb.b, a, b, c);
    }
    case T_PROJ: return mk_proj(n->a, n->b, c);
    }
    return NONE;
}

E lift(E e, uint8_t k, uint8_t s) BANKED {
    SbNode n;
    if (!k || sb_err) return e;
    sb_rd(e, &n);
    if (LBR(n) <= s) return e;
    switch (TAG(n)) {
    case T_BVAR: return n.a >= s ? mk_bvar(n.a + k) : e;
    case T_APP: return mk_app(lift(n.a, k, s), lift(n.b, k, s));
    case T_LAM: case T_PI: return mk_bind(TAG(n), BINFO(n), n.c, lift(n.a, k, s), lift(n.b, k, s + 1));
    case T_LET: { SbNode lb; sb_rd(n.c, &lb);
        return mk_let(lb.b, lift(n.a, k, s), lift(n.b, k, s), lift(lb.a, k, s + 1)); }
    case T_PROJ: return mk_proj(n.a, n.b, lift(n.c, k, s));
    }
    return e;
}

E inst(E e, uint8_t cnt, const E *sub, uint8_t s) BANKED {
    SbNode n;
    if (!cnt || sb_err) return e;
    sb_rd(e, &n);
    if (LBR(n) <= s) return e;
    switch (TAG(n)) {
    case T_BVAR:
        if (n.a < s) return e;
        if (n.a - s < cnt) return lift(sub[cnt - 1 - (n.a - s)], s, 0);
        return mk_bvar(n.a - cnt);
    case T_APP: return mk_app(inst(n.a, cnt, sub, s), inst(n.b, cnt, sub, s));
    case T_LAM: case T_PI: return mk_bind(TAG(n), BINFO(n), n.c, inst(n.a, cnt, sub, s), inst(n.b, cnt, sub, s + 1));
    case T_LET: { SbNode lb; sb_rd(n.c, &lb);
        return mk_let(lb.b, inst(n.a, cnt, sub, s), inst(n.b, cnt, sub, s), inst(lb.a, cnt, sub, s + 1)); }
    case T_PROJ: return mk_proj(n.a, n.b, inst(n.c, cnt, sub, s));
    }
    return e;
}
E inst1(E body, E v) BANKED { return inst(body, 1, &v, 0); }

E abstr(E e, uint8_t cnt, const E *fv, uint8_t s) BANKED {
    SbNode n;
    if (!cnt || sb_err) return e;
    sb_rd(e, &n);
    if (!HASFV(n)) return e;
    switch (TAG(n)) {
    case T_FVAR:
        for (uint8_t i = cnt; i-- > 0;) if (fv[i] == e) return mk_bvar(s + cnt - 1 - i);
        return e;
    case T_APP: return mk_app(abstr(n.a, cnt, fv, s), abstr(n.b, cnt, fv, s));
    case T_LAM: case T_PI: return mk_bind(TAG(n), BINFO(n), n.c, abstr(n.a, cnt, fv, s), abstr(n.b, cnt, fv, s + 1));
    case T_LET: { SbNode lb; sb_rd(n.c, &lb);
        return mk_let(lb.b, abstr(n.a, cnt, fv, s), abstr(n.b, cnt, fv, s), abstr(lb.a, cnt, fv, s + 1)); }
    case T_PROJ: return mk_proj(n.a, n.b, abstr(n.c, cnt, fv, s));
    }
    return e;
}

static E lvl_list_inst(E l, E ps, E ls) {
    SbNode n;
    if (l == NIL) return NIL;
    sb_rd(l, &n);
    return mk_lcons(lv_inst(n.a, ps, ls), lvl_list_inst(n.b, ps, ls));
}
E inst_lparams(E e, E ps, E ls) BANKED {
    SbNode n;
    if (ps == NIL || sb_err) return e;
    sb_rd(e, &n);
    switch (TAG(n)) {
    case T_SORT: return mk_sort(lv_inst(n.a, ps, ls));
    case T_CONST: return n.b == NIL ? e : mk_const(n.a, lvl_list_inst(n.b, ps, ls));
    case T_APP: return mk_app(inst_lparams(n.a, ps, ls), inst_lparams(n.b, ps, ls));
    case T_LAM: case T_PI: return mk_bind(TAG(n), BINFO(n), n.c, inst_lparams(n.a, ps, ls), inst_lparams(n.b, ps, ls));
    case T_LET: { SbNode lb; sb_rd(n.c, &lb);
        return mk_let(lb.b, inst_lparams(n.a, ps, ls), inst_lparams(n.b, ps, ls), inst_lparams(lb.a, ps, ls)); }
    case T_PROJ: return mk_proj(n.a, n.b, inst_lparams(n.c, ps, ls));
    }
    return e;
}

uint8_t has_loose_bvar(E e, uint8_t i) BANKED {
    SbNode n;
    sb_rd(e, &n);
    if (LBR(n) <= i) return 0;
    switch (TAG(n)) {
    case T_BVAR: return n.a == i;
    case T_APP: return has_loose_bvar(n.a, i) || has_loose_bvar(n.b, i);
    case T_LAM: case T_PI: return has_loose_bvar(n.a, i) || has_loose_bvar(n.b, i + 1);
    case T_LET: { SbNode lb; sb_rd(n.c, &lb);
        return has_loose_bvar(n.a, i) || has_loose_bvar(n.b, i) || has_loose_bvar(lb.a, i + 1); }
    case T_PROJ: return has_loose_bvar(n.c, i);
    }
    return 0;
}

/* structural equality (binder names and infos ignored) */
uint8_t expr_eq(E a, E b) BANKED {
    SbNode x, y;
    if (a == b) return 1;
    if (a == NIL || b == NIL) return 0;
    sb_rd(a, &x); sb_rd(b, &y);
    if (TAG(x) != TAG(y)) return 0;
    switch (TAG(x)) {
    case T_BVAR: case T_FVAR: case T_MVAR: case T_LPARAM: case T_LMVAR: return x.a == y.a;
    case T_LZERO: return 1;
    case T_LIT:
        if (SMALL(x) && SMALL(y)) return x.a == y.a;
        if (SMALL(x) && x.a < 0x100) return 0;
        if (SMALL(y) && y.a < 0x100) return 0;
        return big_eq(a, b);
    case T_SORT: case T_LSUCC: return expr_eq(x.a, y.a);
    case T_CONST: return x.a == y.a && expr_eq(x.b, y.b);
    case T_LCONS: case T_LMAX: case T_LIMAX: case T_APP:
        return expr_eq(x.a, y.a) && expr_eq(x.b, y.b);
    case T_LAM: case T_PI: return expr_eq(x.a, y.a) && expr_eq(x.b, y.b);
    case T_LET: return expr_eq(x.a, y.a) && expr_eq(x.b, y.b) && expr_eq(x.c, y.c);
    case T_LETB: return expr_eq(x.a, y.a);
    case T_PROJ: return x.a == y.a && x.b == y.b && expr_eq(x.c, y.c);
    }
    return 0;
}

/* ---------------------------------------------------------------- local context */
typedef struct { uint16_t name; E type, value; uint8_t bi, pad; } LEntry;
static LEntry *lent(uint16_t i) { sb_ram_bank(0); return (LEntry *)(SB_LCTX_ADDR) + i; }
E lctx_add(uint16_t name, E ty, E val, uint8_t bi) BANKED {
    LEntry *l;
    if (sb_nfvars >= SB_MAX_FVARS) { sb_fail("too many local variables"); return NONE; }
    l = lent(sb_nfvars);
    l->name = name; l->type = ty; l->value = val; l->bi = bi;
    return mk_fvar(sb_nfvars++);
}
static uint16_t fv_index(E fv) { SbNode n; sb_rd(fv, &n); return n.a; }
E lctx_type(E fv) BANKED { return lent(fv_index(fv))->type; }
E lctx_value(E fv) BANKED { return lent(fv_index(fv))->value; }
uint16_t lctx_name(E fv) BANKED { return lent(fv_index(fv))->name; }
uint8_t lctx_binfo(E fv) BANKED { return lent(fv_index(fv))->bi; }
void lctx_set_name(E fv, uint16_t name) BANKED { uint16_t i = fv_index(fv); lent(i)->name = name; }
void lctx_set_binfo(E fv, uint8_t bi) BANKED { uint16_t i = fv_index(fv); lent(i)->bi = bi; }

static E close_fv(uint8_t n, const E *fvs, E body, uint8_t tag) {
    E r = abstr(body, n, fvs, 0);
    for (uint8_t i = n; i-- > 0;) {
        uint16_t idx = fv_index(fvs[i]);
        LEntry l;
        memcpy(&l, lent(idx), sizeof(LEntry));
        E t = abstr(l.type, i, fvs, 0);
        if (l.value != NONE) r = mk_let(l.name, t, abstr(l.value, i, fvs, 0), r);
        else r = mk_bind(tag, l.bi, l.name, t, r);
    }
    return r;
}
E mk_pi_fv(uint8_t n, const E *fvs, E body) BANKED { return close_fv(n, fvs, body, T_PI); }
E mk_lam_fv(uint8_t n, const E *fvs, E body) BANKED { return close_fv(n, fvs, body, T_LAM); }

/* ---------------------------------------------------------------- environment */
/* ROM decl records are read from SB_DECLS_BANK at sb_decls_0 + sb_decl_off[i] */
static uint8_t rb8(uint8_t src, uint16_t off) {
    uint8_t v;
    if (src == 0) sb_rom_copy(SB_DECLS_BANK, sb_decls_0 + off, &v, 1);
    else { sb_ram_bank(SB_USER_BANK); v = *((uint8_t *)0xB000 + off); }
    return v;
}
static uint16_t rb16(uint8_t src, uint16_t off) { return rb8(src, off) | ((uint16_t)rb8(src, off + 1) << 8); }

/* user declarations: records in SB_USER_BANK from 0xB000 (4 KB), index at 0xA3C0.. */
#define UD_COUNT (*(uint16_t *)0xA004)
#define UD_TOP (*(uint16_t *)0xA006)
#define UD_OFF ((uint16_t *)0xA310)          /* up to 96 user declarations */
#define MAXUD 96

uint16_t env_count(void) BANKED { sb_ram_bank(SB_USER_BANK); return SB_NDECLS + UD_COUNT; }

static void parse_decl(uint8_t src, uint16_t off, Decl *d) {
    uint8_t i;
    E lps = NIL;
    uint16_t lpn[8];
    d->src = src; d->off = off;
    d->name = rb16(src, off); d->kind = rb8(src, off + 2); d->nlp = rb8(src, off + 3);
    off += 4;
    for (i = 0; i < d->nlp && i < 8; i++) { lpn[i] = rb16(src, off); off += 2; }
    for (i = d->nlp; i-- > 0;) lps = mk_lcons(lv_param(lpn[i]), lps);
    d->lps = lps;
    d->type = rb16(src, off); d->value = rb16(src, off + 2); d->height = rb16(src, off + 4);
    if (d->value == NIL) d->value = NONE;
    off += 6;
    switch (d->kind) {
    case K_INDUCT: {
        uint8_t nall;
        d->nparams = rb8(src, off); d->nindices = rb8(src, off + 1); d->is_rec = rb8(src, off + 2);
        d->nnested = rb8(src, off + 3); nall = rb8(src, off + 4);
        off += 5 + 2 * nall;
        d->nctors = rb8(src, off); d->ctor0off = off + 1;
        break;
    }
    case K_CTOR:
        d->induct = rb16(src, off); d->cidx = rb8(src, off + 2); d->nparams = rb8(src, off + 3); d->nfields = rb8(src, off + 4);
        break;
    case K_REC:
        d->nparams = rb8(src, off); d->nindices = rb8(src, off + 1); d->nmotives = rb8(src, off + 2);
        d->nminors = rb8(src, off + 3); d->k = rb8(src, off + 4); d->major = rb16(src, off + 5);
        d->nrules = rb8(src, off + 7); d->rules_off = off + 8;
        break;
    case K_QUOT:
        d->qkind = rb8(src, off);
        break;
    }
}
uint8_t env_get(uint16_t i, Decl *d) BANKED {
    uint16_t off;
    if (i < SB_NDECLS) {
        sb_rom_copy(SB_TABLES_BANK, &sb_decl_off[i], &off, 2);
        parse_decl(0, off, d);
        return 1;
    }
    sb_ram_bank(SB_USER_BANK);
    if (i - SB_NDECLS >= UD_COUNT) return 0;
    off = UD_OFF[i - SB_NDECLS];
    parse_decl(1, off, d);
    return 1;
}
/* name -> decl index cache (small direct-mapped table in WRAM) */
/* name -> decl index cache in SRAM bank 0 (0xBE00, after the type checker caches) */
#define FC_NAME ((uint16_t *)0xBE00)
#define FC_IDX ((uint16_t *)0xBE80)
void env_cache_clear(void) BANKED { sb_ram_bank(0); memset(FC_NAME, 0, 128); }
static uint16_t fc_get(uint8_t h, uint16_t *idx) { sb_ram_bank(0); *idx = FC_IDX[h]; return FC_NAME[h]; }
static void fc_put(uint8_t h, uint16_t name, uint16_t idx) { sb_ram_bank(0); FC_NAME[h] = name; FC_IDX[h] = idx; }
uint8_t env_find(uint16_t name, Decl *d) BANKED {
    uint8_t h = (uint8_t)(name * 7) & 63;
    uint16_t i, n, ci;
    if (fc_get(h, &ci) == name + 1) return env_get(ci, d);
    sb_ram_bank(SB_USER_BANK);
    n = UD_COUNT;
    for (i = 0; i < n; i++) {
        uint16_t off, nm;
        sb_ram_bank(SB_USER_BANK); off = UD_OFF[i]; nm = rb16(1, off);
        if (nm == name) { fc_put(h, name + 1, SB_NDECLS + i); return env_get(SB_NDECLS + i, d); }
    }
    if (name < SB_NNAMES) {
        uint8_t mod;
        sb_rom_copy(SB_TABLES_BANK, &sb_name_decl[name], &i, 2);
        if (i == 0xFFFF) return 0;
        sb_rom_copy(SB_TABLES_BANK, &sb_decl_mod[i], &mod, 1);
        if (!((SBS->modmask >> mod) & 1)) return 0;
        fc_put(h, name + 1, i);
        return env_get(i, d);
    }
    return 0;
}
uint16_t env_ctor_name(const Decl *ind, uint8_t i) BANKED { return rb16(ind->src, ind->ctor0off + 2 * i); }
uint8_t env_rule(const Decl *rec, uint16_t ctor, uint8_t *nfields, E *rhs) BANKED {
    uint16_t off = rec->rules_off;
    for (uint8_t i = 0; i < rec->nrules; i++, off += 5) {
        if (rb16(rec->src, off) == ctor) { *nfields = rb8(rec->src, off + 2); *rhs = rb16(rec->src, off + 3); return 1; }
    }
    return 0;
}
