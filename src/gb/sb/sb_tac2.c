#pragma bank 33
/* Tactic state helpers (port of the TState class of src/reference/sandbox/tactic.py). */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sbenv.h"

void err_begin(void) BANKED;
void err_end(void) BANKED;
static void fail_goal(const char *msg, uint16_t g) {
    err_begin(); out_str(msg); out_goal(g); err_end();
    sb_fail("\x01");
}

/* ---------------------------------------------------------------- goal helpers */
uint16_t st_main(void) BANKED {
    uint8_t i, k = 0;
    for (i = 0; i < EL.ngoals; i++) if (!meta_assigned(EL.goals[i])) EL.goals[k++] = EL.goals[i];
    EL.ngoals = k;
    if (!k) sb_fail("no goals to be proved");
    return EL.goals[0];
}
E st_gtype(uint16_t g) BANKED { return meta_mtype(g); }
E st_ctx(uint16_t g) BANKED { return meta_mctx(g); }
void st_set_locals(uint16_t g) BANKED { EL.locals = meta_mctx(g); }
uint16_t st_new_goal(E ctx, E type, uint16_t tag) BANKED { return mv_id(meta_new(type, ctx, MK_SYNTH, tag)); }
void st_close_with(uint16_t g, E e) BANKED {
    SB_CATCH_BEGIN
        meta_unify(meta_infer(e), st_gtype(g));
    SB_CATCH_ELSE
    SB_CATCH_END
    meta_assign(g, e);
}
void st_replace_main(uint8_t n, const uint16_t *gs) BANKED {
    uint8_t rest = EL.ngoals ? EL.ngoals - 1 : 0;
    if (n + rest > MAXGOALS) sb_fail("too many goals");
    memmove(EL.goals + n, EL.goals + 1, rest * 2);
    memcpy(EL.goals, gs, n * 2);
    EL.ngoals = n + rest;
}
static void replace_main1(uint16_t g) { st_replace_main(1, &g); }
static void replace_main0(void) { st_replace_main(0, 0); }
E st_find_hyp(uint16_t g, uint16_t name) BANKED {
    E l = meta_mctx(g); SbNode c;
    while (l != NIL) { sb_rd(l, &c); if (lctx_name(c.a) == name) return c.a; l = c.b; }
    err_begin(); out_str("unknown hypothesis '"); out_name(name); out_str("'"); err_end();
    sb_fail("\x01");
    return NONE;
}
uint16_t st_fresh_name(uint16_t g, uint16_t base) BANKED {
    char buf[40];
    uint8_t i = 1, l;
    E ctx = meta_mctx(g);
    if (!st_name_used(ctx, base)) return base;
    name_str(base, buf, 32);
    l = strlen(buf);
    for (;; i++) {
        uint16_t n;
        buf[l] = '_';
        if (i < 10) { buf[l + 1] = '0' + i; buf[l + 2] = 0; }
        else { buf[l + 1] = '0' + i / 10; buf[l + 2] = '0' + i % 10; buf[l + 3] = 0; }
        n = name_intern_w(buf);
        if (!st_name_used(ctx, n)) return n;
    }
}
uint8_t st_name_used(E ctx, uint16_t n) BANKED {
    SbNode c;
    while (ctx != NIL) { sb_rd(ctx, &c); if (lctx_name(c.a) == n) return 1; ctx = c.b; }
    return 0;
}
static E head_beta(E e) {
    E args[12], f = app_fn(e);
    uint8_t na;
    if (sb_tag(f) != T_LAM) return e;
    na = app_args(e, args, 12);
    if (na > 12) return e;
    return meta_beta(f, na, args);
}
E st_intro1(uint16_t g, uint16_t name, uint16_t *ng) BANKED {
    E t = st_gtype(g), f, body;
    SbNode p;
    sb_rd(t, &p);
    if (TAG(p) != T_PI && TAG(p) != T_LET) {
        t = meta_whnf(t);
        sb_rd(t, &p);
        if (TAG(p) != T_PI && TAG(p) != T_LET) fail_goal("intro: no binder to introduce\n", g);
    }
    if (TAG(p) == T_PI) {
        uint16_t n = name != 0xFFFF ? name : st_fresh_name(g, p.c);
        f = lctx_add(n, head_beta(p.a), NONE, BINFO(p));
        body = head_beta(inst1(p.b, f));
    } else {
        SbNode lb;
        sb_rd(p.c, &lb);
        f = lctx_add(name != 0xFFFF ? name : lb.b, p.a, p.b, BI_DEFAULT);
        body = inst1(lb.a, f);
    }
    *ng = st_new_goal(mk_lcons(f, meta_mctx(g)), body, meta_name(g));
    meta_assign(g, el_mk_binding(1, &f, mk_mvar(*ng), T_LAM));
    return f;
}

static uint8_t mentions(E e, E fv) {
    SbNode n;
    while (e != NONE && !IS_ROM(e)) {
        sb_rd(e, &n);
        if (!HASFV(n)) return 0;
        switch (TAG(n)) {
        case T_FVAR: return e == fv;
        case T_APP: case T_LAM: case T_PI: if (mentions(n.a, fv)) return 1; e = n.b; continue;
        case T_LET: { SbNode lb; if (mentions(n.a, fv) || mentions(n.b, fv)) return 1; sb_rd(n.c, &lb); e = lb.a; continue; }
        case T_PROJ: e = n.c; continue;
        default: return 0;
        }
    }
    return 0;
}
uint8_t st_depends(E f, E r) BANKED {
    E v = lctx_value(f);
    if (mentions(meta_inst(lctx_type(f)), r)) return 1;
    return v != NONE && mentions(meta_inst(v), r);
}
uint8_t st_mentions(E e, E fv) BANKED { return mentions(meta_inst(e), fv); }

/* revert fvars (and what depends on them) */
uint16_t st_revert_n(uint16_t g, uint8_t n, const E *fvs) BANKED {
    E rev[16], ctx = list_rev(meta_mctx(g)), keep = NIL, t, val;
    uint8_t nr = 0, i, k, nv = 0;
    E vargs[16];
    SbNode c;
    uint16_t ng;
    for (; ctx != NIL; ctx = c.b) {
        uint8_t hit = 0;
        sb_rd(ctx, &c);
        for (i = 0; i < n; i++) if (fvs[i] == c.a) hit = 1;
        if (!hit && nr) for (k = 0; k < nr; k++) if (st_depends(c.a, rev[k])) { hit = 1; break; }
        if (hit) { if (nr >= 16) sb_fail("revert: too many"); rev[nr++] = c.a; }
        else keep = mk_lcons(c.a, keep);
    }
    t = el_mk_binding(nr, rev, st_gtype(g), T_PI);
    ng = st_new_goal(keep, t, meta_name(g));
    for (i = 0; i < nr; i++) if (lctx_value(rev[i]) == NONE) vargs[nv++] = rev[i];
    val = apps(mk_mvar(ng), nv, vargs);
    meta_assign(g, val);
    return ng;
}
uint16_t st_revert1(uint16_t g, E f) BANKED { return st_revert_n(g, 1, &f); }

uint16_t st_clear(uint16_t g, E f) BANKED {
    E ctx = meta_mctx(g), keep = NIL, l;
    SbNode c;
    uint16_t ng;
    for (l = list_rev(ctx); l != NIL; l = c.b) {
        sb_rd(l, &c);
        if (c.a == f) continue;
        if (st_depends(c.a, f)) goto bad;
        keep = mk_lcons(c.a, keep);
    }
    if (mentions(st_gtype(g), f)) goto bad;
    ng = st_new_goal(keep, st_gtype(g), meta_name(g));
    meta_assign(g, mk_mvar(ng));
    return ng;
bad:
    err_begin(); out_str("cannot clear "); out_name(lctx_name(f)); err_end();
    sb_fail("\x01");
    return 0;
}

/* g with hypothesis h replaced by one of type newtype proved by proof */
uint16_t st_replace_hyp(uint16_t g, E h, E newtype, E proof) BANKED {
    E ctx = meta_mctx(g), nf, newctx = NIL, l;
    SbNode c;
    uint16_t name = lctx_name(h), ng;
    uint8_t deps = mentions(st_gtype(g), h), seen = 0;
    for (l = ctx; l != NIL; l = c.b) {     /* newest first: entries after h come first */
        sb_rd(l, &c);
        if (c.a == h) break;
        if (st_depends(c.a, h)) deps = 1;
    }
    nf = lctx_add(name, newtype, NONE, BI_DEFAULT);
    if (deps) newctx = mk_lcons(nf, ctx);
    else {
        /* ctx[:i] + [nf] + after */
        E rl = list_rev(ctx);
        for (l = rl; l != NIL; l = c.b) {
            sb_rd(l, &c);
            if (c.a == h) { newctx = mk_lcons(nf, newctx); seen = 1; continue; }
            newctx = mk_lcons(c.a, newctx);
        }
        if (!seen) newctx = mk_lcons(nf, newctx);
    }
    ng = st_new_goal(newctx, st_gtype(g), meta_name(g));
    meta_assign(g, mk_app(el_mk_binding(1, &nf, mk_mvar(ng), T_LAM), proof));
    return ng;
}

/* elaborate a term in goal g; newly created unassigned mvars become goals (if allowed) */
E st_elab_in(uint16_t g, S stx, E expected, uint8_t allow_new, uint16_t *newg, uint8_t *nnew) BANKED {
    uint16_t n0 = meta_nmv, ids[8];
    uint8_t k, i, m = 0;
    E e;
    st_set_locals(g);
    e = expected != NONE ? el_elab_check(stx, expected) : el_elab(stx, NONE);
    el_synthesize();
    e = meta_inst(e);
    k = meta_unassigned(e, ids, 8);
    for (i = 0; i < k; i++) {
        if (ids[i] < n0) continue;
        if (meta_kind(ids[i]) == MK_SYNTH || allow_new) { if (newg && m < 8) newg[m++] = ids[i]; }
        else fail_goal("don't know how to synthesize placeholder\n", ids[i]);
    }
    if (nnew) *nnew = m;
    return e;
}

