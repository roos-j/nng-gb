#pragma bank 30
/* Metavariables, instantiation and unification (port of src/reference/sandbox/meta.py).
   Tables live in SRAM bank 10; every change goes through the trail, so save/restore is a mark. */
#include <string.h>
#include "sb.h"
#include "sb_meta.h"
#include "sbstatic.h"
#include "sbenv.h"

#define META_BANK 10
#define MAXMV 384
#define MAXLMV 256
#define MAXDEL 48
#define MAXPOST 32
#define MAXTRAIL 576
typedef struct { E type, ctx, assign; uint8_t kind; uint16_t name; } MV;   /* 9 bytes */
typedef struct { uint16_t id; E fvars, target; } DL;
typedef struct { uint16_t code, old; } TR;
#define MVT ((MV *)0xA000)
#define LAS ((E *)0xAD80)
#define DLT ((DL *)0xAF80)
#define POST ((E *)0xB0A0)
#define TRL ((TR *)0xB120)      /* to 0xBA20; bank 10 above is the bignum area (sb_big.c) */
#define TR_LV 0x8000
#define TR_POST 0x4000
#define TR_DEL 0x2000
#define TR_TYPE 0x1000

uint8_t meta_reducible_only;
uint16_t meta_nmv;
#define nlmv (SBS->v.nlmv)
#define ntrail (SBS->v.ntrail)
#define ndel (SBS->v.ndel)
#define npost (SBS->v.npost)

static MV *mvp(uint16_t id) { sb_ram_bank(META_BANK); return MVT + id; }
static void trail(uint16_t code, uint16_t old) {
    sb_ram_bank(META_BANK);
    if (ntrail >= MAXTRAIL) sb_fail("unifier: trail full");
    TRL[ntrail].code = code; TRL[ntrail].old = old; ntrail++;
}

void meta_reset(void) BANKED { SBS->v.u_deep = 1; meta_nmv = 0; nlmv = 0; ntrail = 0; ndel = 0; npost = 0; meta_reducible_only = 0; }
E meta_new(E type, E ctx, uint8_t kind, uint16_t name) BANKED {
    MV *m;
    if (meta_nmv >= MAXMV) sb_fail("too many metavariables");
    m = mvp(meta_nmv);
    m->type = type; m->ctx = ctx; m->assign = NONE; m->kind = kind; m->name = name;
    return mk_mvar(meta_nmv++);
}
E meta_new_lmvar(void) BANKED {
    if (nlmv >= MAXLMV) sb_fail("too many universe metavariables");
    sb_ram_bank(META_BANK); LAS[nlmv] = NONE;
    return lv_mvar(nlmv++);
}
E meta_new_level_list(uint8_t n) BANKED {
    E l = NIL;
    while (n--) l = mk_lcons(meta_new_lmvar(), l);
    return l;
}
uint16_t mv_id(E m) BANKED { SbNode n; sb_rd(m, &n); return TAG(n) == T_MVAR ? n.a : MV_NONE; }
E meta_mtype_raw(uint16_t id) BANKED { return mvp(id)->type; }
E meta_mtype(uint16_t id) BANKED { return meta_inst(mvp(id)->type); }
E meta_mctx(uint16_t id) BANKED { return mvp(id)->ctx; }
uint8_t meta_kind(uint16_t id) BANKED { return mvp(id)->kind; }
uint16_t meta_name(uint16_t id) BANKED { return mvp(id)->name; }
void meta_set_name(uint16_t id, uint16_t name) BANKED { mvp(id)->name = name; }
void meta_set_kind(uint16_t id, uint8_t k) BANKED { mvp(id)->kind = k; }
void meta_set_type(uint16_t id, E t) BANKED { MV *m = mvp(id); E o = m->type; trail(TR_TYPE | id, o); mvp(id)->type = t; }
uint8_t meta_assigned(uint16_t id) BANKED { return mvp(id)->assign != NONE; }
void meta_assign(uint16_t id, E v) BANKED { E o = mvp(id)->assign; trail(id, o); mvp(id)->assign = v; }
static E massign(uint16_t id) { return mvp(id)->assign; }
static uint8_t del_find(uint16_t id) {
    uint8_t i;
    sb_ram_bank(META_BANK);
    for (i = 0; i < ndel; i++) if (DLT[i].id == id) return i;
    return 255;
}
uint8_t meta_is_delayed(uint16_t id) BANKED { return del_find(id) != 255; }
void meta_set_delayed(uint16_t id, E fvars, E target) BANKED {
    if (ndel >= MAXDEL) sb_fail("too many delayed metavariables");
    trail(TR_DEL, 0);
    sb_ram_bank(META_BANK);
    DLT[ndel].id = id; DLT[ndel].fvars = fvars; DLT[ndel].target = target; ndel++;
}
uint8_t meta_delayed_get(uint16_t id, E *fvars, E *target) BANKED {
    uint8_t i = del_find(id);
    if (i == 255) return 0;
    sb_ram_bank(META_BANK);
    *fvars = DLT[i].fvars; *target = DLT[i].target;
    return 1;
}
uint16_t meta_save(void) BANKED { return ntrail; }
void meta_restore(uint16_t mark) BANKED {
    while (ntrail > mark) {
        TR t;
        sb_ram_bank(META_BANK);
        t = TRL[--ntrail];
        if (t.code & TR_LV) LAS[t.code & 0x7FFF] = t.old;
        else if (t.code == TR_POST) npost--;
        else if (t.code == TR_DEL) ndel--;
        else if (t.code & TR_TYPE) MVT[t.code & 0x0FFF].type = t.old;
        else MVT[t.code].assign = t.old;
    }
}
static E lassign(uint16_t id) { sb_ram_bank(META_BANK); return LAS[id]; }
static void lassign_set(uint16_t id, E v) { E o = lassign(id); trail(TR_LV | id, o); sb_ram_bank(META_BANK); LAS[id] = v; }

uint8_t list_has(E list, E x) BANKED {
    SbNode n;
    while (list != NIL) { sb_rd(list, &n); if (n.a == x) return 1; list = n.b; }
    return 0;
}
uint8_t list_len(E list) BANKED {
    SbNode n; uint8_t k = 0;
    while (list != NIL) { sb_rd(list, &n); k++; list = n.b; }
    return k;
}

/* ---------------------------------------------------------------- instantiation */
uint8_t meta_level_has_mvar(E l) BANKED { return sb_hasmv(l); }
E meta_inst_level(E l) BANKED {
    SbNode n;
    if (!sb_hasmv(l)) return l;
    sb_rd(l, &n);
    switch (TAG(n)) {
    case T_LMVAR: { E v = lassign(n.a); return v != NONE ? meta_inst_level(v) : l; }
    case T_LSUCC: return lv_succ(meta_inst_level(n.a));
    case T_LMAX: return lv_max(meta_inst_level(n.a), meta_inst_level(n.b));
    case T_LIMAX: return lv_imax(meta_inst_level(n.a), meta_inst_level(n.b));
    }
    return l;
}
static E inst_levels(E l) {
    SbNode n;
    if (!sb_hasmv(l)) return l;
    sb_rd(l, &n);
    return mk_lcons(meta_inst_level(n.a), inst_levels(n.b));
}
E meta_beta(E f, uint8_t n, const E *args) BANKED {
    uint8_t i = 0;
    SbNode l;
    for (;;) { sb_rd(f, &l); if (TAG(l) != T_LAM || i >= n) break; f = l.b; i++; }
    return apps(inst(f, i, args, 0), n - i, args + i);
}
static E expand_delayed(uint16_t id);
/* instantiate an application whose head is a metavariable */
static E inst_mvar_app(E e, uint16_t id) {
    E args[16], h;
    uint8_t na = app_args(e, args, 16), i;
    if (na > 16) sb_fail("too many arguments");
    for (i = 0; i < na; i++) args[i] = meta_inst(args[i]);
    if (massign(id) != NONE) h = meta_inst(mk_mvar(id));
    else if (meta_is_delayed(id) && (h = expand_delayed(id)) != NONE) {}
    else return apps(mk_mvar(id), na, args);
    return meta_beta(h, na, args);
}
E meta_inst(E e) BANKED {
    SbNode n;
    if (e == NONE || e == NIL || IS_ROM(e)) return e;
    sb_rd(e, &n);
    if (!HASMV(n)) return e;
    switch (TAG(n)) {
    case T_MVAR: {
        E v = massign(n.a), v2;
        if (v == NONE) {
            if (meta_is_delayed(n.a)) { v = expand_delayed(n.a); return v != NONE ? v : e; }
            return e;
        }
        v2 = meta_inst(v);
        if (v2 != v) meta_assign(n.a, v2);
        return v2;
    }
    case T_SORT: return mk_sort(meta_inst_level(n.a));
    case T_CONST: return mk_const(n.a, inst_levels(n.b));
    case T_APP: {
        SbNode h;
        sb_rd(app_fn(e), &h);
        if (TAG(h) == T_MVAR) return inst_mvar_app(e, h.a);
        return mk_app(meta_inst(n.a), meta_inst(n.b));
    }
    case T_LAM: case T_PI: return mk_bind(TAG(n), BINFO(n), n.c, meta_inst(n.a), meta_inst(n.b));
    case T_LET: { SbNode lb; sb_rd(n.c, &lb);
        return mk_let(lb.b, meta_inst(n.a), meta_inst(n.b), meta_inst(lb.a)); }
    case T_PROJ: return mk_proj(n.a, n.b, meta_inst(n.c));
    }
    return e;
}

/* the lambda a delayed mvar stands for, once its target is fully assigned */
static E expand_delayed(uint16_t id) {
    E fvs[12], fl, tgt, v;
    uint16_t dummy;
    uint8_t k = 0, j;
    SbNode c;
    meta_delayed_get(id, &fl, &tgt);
    v = meta_inst(tgt);
    if (meta_unassigned(v, &dummy, 1)) return NONE;
    while (fl != NIL) { sb_rd(fl, &c); if (k < 12) fvs[k++] = c.a; fl = c.b; }
    v = abstr(v, k, fvs, 0);
    for (j = k; j-- > 0;)
        v = mk_bind(T_LAM, lctx_binfo(fvs[j]), lctx_name(fvs[j]), abstr(meta_inst(lctx_type(fvs[j])), j, fvs, 0), v);
    return v;
}

uint8_t meta_has_mvar(E e) BANKED { return sb_hasmv(meta_inst(e)); }

/* collect unassigned mvars */
#define u_out (SBS->v.u_out)
#define u_max (SBS->v.u_max)
#define u_n (SBS->v.u_n)
#define u_deep (SBS->v.u_deep)
static void u_visit(E e) {
    SbNode n;
    while (e != NONE && e != NIL && !IS_ROM(e)) {
        sb_rd(e, &n);
        if (!HASMV(n)) return;
        switch (TAG(n)) {
        case T_MVAR: {
            uint8_t i;
            E fl, tgt;
            for (i = 0; i < u_n; i++) if (u_out[i] == n.a) return;
            if (!u_deep && massign(n.a) == NONE) { if (u_n < u_max) u_out[u_n] = n.a; u_n++; return; }
            if (meta_delayed_get(n.a, &fl, &tgt) && massign(n.a) == NONE) { e = meta_inst(tgt); continue; }
            if (massign(n.a) != NONE) { e = meta_inst(e); continue; }
            if (u_n < u_max) u_out[u_n] = n.a;
            u_n++;
            return;
        }
        case T_APP: case T_LAM: case T_PI: u_visit(n.a); e = n.b; continue;
        case T_LET: { SbNode lb; u_visit(n.a); u_visit(n.b); sb_rd(n.c, &lb); e = lb.a; continue; }
        case T_PROJ: e = n.c; continue;
        default: return;
        }
    }
}
/* mvars occurring directly in e (delayed ones not expanded) */
uint8_t meta_direct_mvars(E e, uint16_t *out, uint8_t max) BANKED {
    uint16_t *so = u_out; uint8_t sm = u_max, sn = u_n, r;
    e = meta_inst(e);
    u_out = out; u_max = max; u_n = 0; u_deep = 0;
    u_visit(e);
    u_deep = 1;
    r = u_n > max ? max : u_n;
    u_out = so; u_max = sm; u_n = sn;
    return r;
}
uint8_t meta_unassigned(E e, uint16_t *out, uint8_t max) BANKED {
    uint16_t *so = u_out; uint8_t sm = u_max, sn = u_n, r;
    e = meta_inst(e);
    u_out = out; u_max = max; u_n = 0;
    u_visit(e);
    r = u_n > max ? max : u_n;
    u_out = so; u_max = sm; u_n = sn;
    return r;
}

/* ---------------------------------------------------------------- reduction / inference */
E meta_whnf(E e) BANKED { return tc_whnf(meta_inst(e)); }
E meta_whnf_core(E e) BANKED { return tc_whnf_core(meta_inst(e)); }
E meta_infer(E e) BANKED { return meta_inst(tc_infer(meta_inst(e), 1)); }
uint8_t meta_is_prop(E t) BANKED {
    volatile uint8_t r = 0;
    SB_CATCH_BEGIN
        SbNode n;
        E s = meta_whnf(meta_infer(t));
        sb_rd(s, &n);
        if (TAG(n) == T_SORT) { E l = meta_inst_level(n.a); r = !sb_hasmv(l) && lv_is_zero(l); }
    SB_CATCH_ELSE
        r = 0;
    SB_CATCH_END
    return r;
}
uint8_t meta_is_proof(E e) BANKED {
    volatile uint8_t r = 0;
    volatile E t = NONE;
    SB_CATCH_BEGIN
        t = meta_infer(e);
    SB_CATCH_ELSE
        t = NONE;
    SB_CATCH_END
    if (t != NONE) r = meta_is_prop(t);
    return r;
}

/* ---------------------------------------------------------------- levels */
static uint8_t lvl_occurs(uint16_t id, E l) {
    SbNode n;
    if (!sb_hasmv(l)) return 0;
    sb_rd(l, &n);
    switch (TAG(n)) {
    case T_LMVAR: return n.a == id;
    case T_LSUCC: return lvl_occurs(id, n.a);
    case T_LMAX: case T_LIMAX: return lvl_occurs(id, n.a) || lvl_occurs(id, n.b);
    }
    return 0;
}
static void postpone(E a, E b) {
    if (npost >= MAXPOST) sb_fail("too many universe constraints");
    trail(TR_POST, 0);
    sb_ram_bank(META_BANK);
    POST[2 * npost] = a; POST[2 * npost + 1] = b; npost++;
}
uint8_t meta_unify_level(E a, E b) BANKED {
    SbNode x, y;
    a = meta_inst_level(a); b = meta_inst_level(b);
    if (a == b) return 1;
    sb_rd(a, &x); sb_rd(b, &y);
    if (TAG(x) == T_LMVAR) { if (lvl_occurs(x.a, b)) return 0; lassign_set(x.a, b); return 1; }
    if (TAG(y) == T_LMVAR) { if (lvl_occurs(y.a, a)) return 0; lassign_set(y.a, a); return 1; }
    if (TAG(x) == T_LSUCC && TAG(y) == T_LSUCC) return meta_unify_level(x.a, y.a);
    if (!HASMV(x) && !HASMV(y)) return lv_equiv(a, b);
    if (TAG(x) == TAG(y) && (TAG(x) == T_LMAX || TAG(x) == T_LIMAX)) {
        uint16_t s = meta_save();
        if (meta_unify_level(x.a, y.a) && meta_unify_level(x.b, y.b)) return 1;
        meta_restore(s);
    }
    postpone(a, b);
    return 1;
}
void meta_solve_postponed(void) BANKED {
    uint8_t changed = 1, i;
    while (changed && npost) {
        changed = 0;
        for (i = 0; i < npost; i++) {
            E a, b;
            sb_ram_bank(META_BANK);
            a = meta_inst_level(POST[2 * i]);
            sb_ram_bank(META_BANK);
            b = meta_inst_level(POST[2 * i + 1]);
            if (a == NONE) continue;
            if (!sb_hasmv(a) && !sb_hasmv(b)) {
                if (!lv_equiv(a, b)) sb_fail("universe level mismatch");
                sb_ram_bank(META_BANK); POST[2 * i] = NONE; changed = 1;
            } else if (sb_tag(a) == T_LMVAR || sb_tag(b) == T_LMVAR) {
                sb_ram_bank(META_BANK); POST[2 * i] = NONE;
                meta_unify_level(a, b); changed = 1;
            }
        }
    }
}

/* ---------------------------------------------------------------- unification
   U() is the recursive entry; U_step does one step and either decides (0/1) or asks to continue
   with (ut, us) (2), so that tail calls do not grow the stack. Helpers keep U_step's frame small. */
static uint8_t U(E t, E s);
#define ut (SBS->v.ut)
#define us (SBS->v.us)
#define udepth (SBS->v.udepth)

static uint8_t is_free_mvar_head(E e, uint16_t *id) {
    SbNode h;
    sb_rd(app_fn(e), &h);
    if (TAG(h) != T_MVAR) return 0;
    *id = h.a;
    return massign(h.a) == NONE && !meta_is_delayed(h.a);
}

/* ?m x1..xn := s when the xi are distinct fvars outside ?m's context (Miller pattern) */
#define ap_ctx (SBS->v.ap_ctx)
#define ap_args (SBS->v.ap_args)
#define ap_n (SBS->v.ap_n)
#define ap_bad (SBS->v.ap_bad)
#define ap_m (SBS->v.ap_m)
static void ap_check(E x) {
    SbNode n;
    while (!ap_bad && x != NONE && !IS_ROM(x)) {
        sb_rd(x, &n);
        if (!HASFV(n) && !HASMV(n)) return;
        switch (TAG(n)) {
        case T_MVAR: if (n.a == ap_m) ap_bad = 1; return;
        case T_FVAR: {
            uint8_t i;
            for (i = 0; i < ap_n; i++) if (ap_args[i] == x) return;
            if (list_has(ap_ctx, x)) return;
            if (lctx_value(x) == NONE) ap_bad = 1;
            return;
        }
        case T_APP: case T_LAM: case T_PI: ap_check(n.a); x = n.b; continue;
        case T_LET: { SbNode lb; ap_check(n.a); ap_check(n.b); sb_rd(n.c, &lb); x = lb.a; continue; }
        case T_PROJ: x = n.c; continue;
        default: return;
        }
    }
}
static uint8_t assign_pattern(E t, E s) {
    E args[12], val, ctx;
    SbNode n;
    uint16_t m, mark;
    uint8_t na, i, j;
    volatile uint8_t ok = 0;
    sb_rd(app_fn(t), &n);
    m = n.a;
    na = app_args(t, args, 12);
    if (na > 12) return 0;
    ctx = meta_mctx(m);
    for (i = 0; i < na; i++) {
        if (sb_tag(args[i]) != T_FVAR) return 0;
        for (j = 0; j < i; j++) if (args[j] == args[i]) return 0;
        if (list_has(ctx, args[i])) return 0;
    }
    s = meta_inst(s);
    ap_ctx = ctx; ap_args = args; ap_n = na; ap_bad = 0; ap_m = m;
    ap_check(s);
    if (ap_bad) return 0;
    val = abstr(s, na, args, 0);
    for (i = na; i-- > 0;)
        val = mk_bind(T_LAM, lctx_binfo(args[i]), lctx_name(args[i]), abstr(meta_inst(lctx_type(args[i])), i, args, 0), val);
    mark = meta_save();
    meta_assign(m, val);
    {
        volatile E vt = NONE;
        SB_CATCH_BEGIN
            vt = meta_infer(val);
        SB_CATCH_ELSE
            vt = NONE;
        SB_CATCH_END
        if (vt != NONE && U(meta_inst(vt), meta_mtype(m))) ok = 1;
    }
    if (!ok) meta_restore(mark);
    return ok;
}

/* unify the last n arguments of two spines, heads first (recursing down the spines) */
#define ar_heads (SBS->v.ar_heads)
static uint8_t args_rec(E x, E y, uint8_t n) {
    SbNode a, b;
    if (n == 0) return ar_heads ? U(meta_inst(x), meta_inst(y)) : 1;
    sb_rd(x, &a); sb_rd(y, &b);
    if (!args_rec(a.a, b.a, n - 1)) return 0;
    return U(meta_inst(a.b), meta_inst(b.b));
}
static uint8_t spine_len(E e) { SbNode n; uint8_t k = 0; for (;;) { sb_rd(e, &n); if (TAG(n) != T_APP) return k; k++; e = n.a; } }

/* first-order approximation ?m a1..an =?= g b1..bk..bm */
static uint8_t fo_approx(E t, E s) {
    uint8_t na = spine_len(t), nb = spine_len(s);
    uint16_t mark;
    if (!na || nb < na) return 0;
    mark = meta_save();
    ar_heads = 1;
    if (args_rec(t, s, na)) return 1;
    meta_restore(mark);
    return 0;
}

static uint8_t mvar_case(E t, E s, uint8_t tm, uint8_t sm) {   /* 0/1, or 2 continue with ut/us */
    uint16_t id;
    if (tm && assign_pattern(t, s)) return 1;
    if (sm && assign_pattern(s, t)) return 1;
    if (tm && fo_approx(t, s)) return 1;
    if (sm && !tm && fo_approx(s, t)) return 1;
    if (meta_reducible_only) return 0;
    if (tm && !sm) { E s2 = tc_whnf(s); if (s2 != s) { ut = t; us = s2; return 2; } }
    if (sm && !tm) { E t2 = tc_whnf(t); if (t2 != t) { ut = t2; us = s; return 2; } }
    (void)id;
    return 0;
}

static uint8_t binder_case(E t, E s) {
    E ctx[8];
    uint8_t n = 0, tg = sb_tag(t);
    SbNode a, b;
    for (;;) {
        E td, sd;
        sb_rd(t, &a); sb_rd(s, &b);
        if (TAG(a) != tg || TAG(b) != tg || n >= 8) break;
        td = meta_inst(inst(a.a, n, ctx, 0)); sd = meta_inst(inst(b.a, n, ctx, 0));
        if (!U(td, sd)) return 0;
        ctx[n++] = lctx_add(a.c, meta_inst(td), NONE, BINFO(a));
        t = a.b; s = b.b;
    }
    ut = meta_inst(inst(t, n, ctx, 0)); us = meta_inst(inst(s, n, ctx, 0));
    return 2;
}

static uint8_t proof_irrel(E t, E s) {    /* 0 no, 1 yes, 2 not applicable */
    volatile E tt = NONE, sty = NONE;
    volatile uint8_t prop = 0;
    SB_CATCH_BEGIN
        tt = meta_infer(t);
        prop = meta_is_prop(tt);
        if (prop) sty = meta_infer(s);
    SB_CATCH_ELSE
        prop = 0;
    SB_CATCH_END
    if (!prop || sty == NONE) return 2;
    ut = tt; us = sty;
    return 3;
}

static uint8_t lv_lists_unify(E x, E y) {
    SbNode p, q;
    while (x != NIL && y != NIL) {
        sb_rd(x, &p); sb_rd(y, &q);
        if (!meta_unify_level(p.a, q.a)) return 0;
        x = p.b; y = q.b;
    }
    return x == y;
}
static uint8_t same_head(E t, E s) {    /* 1 if solved by unifying arguments */
    SbNode f, g;
    uint8_t n, m;
    uint16_t mark;
    E tf = app_fn(t), sf = app_fn(s);
    sb_rd(tf, &f); sb_rd(sf, &g);
    if (TAG(f) != TAG(g) || (TAG(f) != T_CONST && TAG(f) != T_FVAR) || f.a != g.a) return 0;
    n = spine_len(t); m = spine_len(s);
    if (n != m) return 0;
    mark = meta_save();
    ar_heads = 0;
    if ((TAG(f) == T_FVAR || lv_lists_unify(f.b, g.b)) && args_rec(t, s, n)) return 1;
    meta_restore(mark);
    return 0;
}

static uint8_t delta_step(E t, E s) {    /* 0 fail, 2 continue, 4 no delta */
    uint8_t ot = 0, os = 0;
    uint16_t ht = tc_delta_height(t, &ot), hs = tc_delta_height(s, &os);
    if (meta_reducible_only) {
        if (ht && !ot) ht = 0;
        if (hs && !os) hs = 0;
        if (ht) { ut = tc_whnf(t); us = s; return ut == t ? 0 : 2; }
        if (hs) { ut = t; us = tc_whnf(s); return us == s ? 0 : 2; }
        return 4;
    }
    if (!ht && !hs) return 4;
    if (ht >= hs) {
        if (ht == hs) { ut = tc_unfold(t); us = tc_unfold(s); return 2; }
        ut = tc_unfold(t); us = s; return 2;
    }
    ut = t; us = tc_unfold(s);
    return 2;
}

static uint8_t eta_case(E t, E s) {     /* t is a lambda, s is not */
    SbNode b;
    E sty = meta_whnf(meta_infer(s));
    sb_rd(sty, &b);
    if (TAG(b) != T_PI) return 0;
    ut = t; us = mk_bind(T_LAM, BINFO(b), b.c, b.a, mk_app(lift(s, 1, 0), mk_bvar(0)));
    return 2;
}

static uint8_t final_cases(E t, E s) {
    SbNode a, b;
    sb_rd(t, &a); sb_rd(s, &b);
    if (TAG(a) == T_CONST && TAG(b) == T_CONST) return a.a == b.a && lv_lists_unify(a.b, b.b);
    if (TAG(a) == T_FVAR && TAG(b) == T_FVAR) return a.a == b.a;
    if (TAG(a) == T_PROJ && TAG(b) == T_PROJ) { if (a.b != b.b) return 0; ut = a.c; us = b.c; return 2; }
    if (TAG(a) == T_APP && TAG(b) == T_APP) {
        uint8_t n = spine_len(t);
        if (n == spine_len(s)) {
            uint16_t mark = meta_save();
            ar_heads = 1;
            if (args_rec(t, s, n)) return 1;
            meta_restore(mark);
        }
    }
    if (TAG(a) == T_LAM && TAG(b) != T_LAM) return eta_case(t, s);
    if (TAG(b) == T_LAM && TAG(a) != T_LAM) return eta_case(s, t);
    {
        volatile uint8_t r = 0;
        SB_CATCH_BEGIN
            r = tc_eta_struct(t, s) || tc_eta_struct(s, t) || tc_unit_like(t, s);
        SB_CATCH_ELSE
            r = 0;
        SB_CATCH_END
        return r;
    }
}

/* n for succ n, n + 1 and a numeral n + 1 (only these, as in Lean: a + succ b is no offset) */
static E nat_pred(E x) {
    SbNode a, h, l;
    sb_rd(x, &a);
    if (TAG(a) == T_LIT) return SMALL(a) && a.a ? mk_lit_small(a.a - 1) : NONE;
    if (TAG(a) != T_APP) return NONE;
    sb_rd(a.a, &h);
    if (TAG(h) == T_CONST) return h.a == N_Nat_succ ? a.b : NONE;
    if (TAG(h) != T_APP) return NONE;
    sb_rd(h.a, &l);
    if (TAG(l) != T_CONST || l.a != N_Nat_add) return NONE;
    sb_rd(meta_inst(a.b), &l);
    if (TAG(l) != T_LIT || !SMALL(l) || !l.a) return NONE;
    return l.a == 1 ? h.b : mk_app(a.a, mk_lit_small(l.a - 1));
}
static uint8_t U_step(E t, E s) {
    uint16_t id;
    uint8_t tm, sm, r, tt, sty;
    if (t == s) return 1;
    DBG(udepth, t, s);
    tm = is_free_mvar_head(t, &id);
    sm = is_free_mvar_head(s, &id);
    if (tm || sm) return mvar_case(t, s, tm, sm);
    tt = sb_tag(t); sty = sb_tag(s);
    if (tt == sty) {
        if (tt == T_SORT) { SbNode a, b; sb_rd(t, &a); sb_rd(s, &b); return meta_unify_level(a.a, b.a); }
        if (tt == T_LAM || tt == T_PI) return binder_case(t, s);
        if (tt == T_LIT) return expr_eq(t, s);
    }
    if (tt != T_SORT && tt != T_PI && tt != T_LAM && sty != T_SORT && sty != T_PI && sty != T_LAM) {
        r = proof_irrel(t, s);
        if (r == 3) return 2;
    }
    if ((tt == T_APP || tt == T_CONST) && (sty == T_APP || sty == T_CONST) && same_head(t, s)) return 1;
    {
        E t1 = tc_whnf_core(t), s1 = tc_whnf_core(s);
        if (t1 != t || s1 != s) { ut = meta_inst(t1); us = meta_inst(s1); return 2; }
    }
    {
        E n1 = !meta_reducible_only || tc_nat_closed(t) ? tc_reduce_nat(t) : NONE;
        E n2 = !meta_reducible_only || tc_nat_closed(s) ? tc_reduce_nat(s) : NONE;
        if (n1 != NONE || n2 != NONE) { ut = n1 != NONE ? n1 : t; us = n2 != NONE ? n2 : s; return 2; }
    }
    r = tc_nat_succ_eq(t, s);
    if (r != 2) return r;
    {
        E pt = nat_pred(t), ps = pt != NONE ? nat_pred(s) : NONE;
        if (ps != NONE) { ut = pt; us = ps; return 2; }
    }
    r = delta_step(t, s);
    if (r != 4) return r;
    return final_cases(t, s);
}

static uint8_t U(E t, E s) {
    uint8_t r;
    if (t == s || expr_eq(t, s)) return 1;
    if (udepth > 120) return 0;
    udepth++;
    for (uint8_t k = 0;; k++) {
        r = U_step(t, s);
        if (r != 2) break;
        if (k > 200) { r = 0; break; }
        t = meta_inst(ut); s = meta_inst(us);
    }
    udepth--;
    return r == 1;
}

uint8_t meta_unify(E a, E b) BANKED {
    uint16_t mark = meta_save();
    volatile uint8_t r = 0;
    uint8_t d = udepth;
    SB_CATCH_BEGIN
        r = U(meta_inst(a), meta_inst(b));
    SB_CATCH_ELSE
        r = 0;
        udepth = d;
    SB_CATCH_END
    if (!r) meta_restore(mark);
    return r;
}
