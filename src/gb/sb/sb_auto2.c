#pragma bank 45
/* by_cases, contrapose, strong_induction, apply ... at, and induction and cases on the game's numbers (port of src/reference/sandbox/auto.py) */
#include <string.h>
#include "sb.h"
#include "sb_auto.h"
#include "sbstatic.h"
#include "sbenv.h"

void err_begin(void) BANKED;
void err_end(void) BANKED;

static E A2(E f, E a, E b) { return mk_app(mk_app(f, a), b); }
static E A4(E f, E a, E b, E c, E d) { return A2(A2(f, a, b), c, d); }
static uint16_t nm(const char *s) { return name_intern(s); }
static uint8_t is_const(E e, uint16_t n) { SbNode h; sb_rd(e, &h); return TAG(h) == T_CONST && h.a == n; }

/* ---------------------------------------------------------------- by_cases, contrapose, strong_induction, apply ... at */
void au_by_cases(Syn *t) BANKED {
    uint16_t g = st_main(), out[2];
    E p, q, goal = st_gtype(g), r;
    uint8_t i;
    st_set_locals(g);
    p = el_elab_type(t->y); el_synthesize(); p = meta_inst(p); q = au_not(p);
    r = A4(au_c(N_Or_elim), p, q, goal, mk_app(au_c(N_Classical_em), p));
    for (i = 0; i < 2; i++) {
        E f = lctx_add(t->x, i ? q : p, NONE, BI_DEFAULT);
        out[i] = st_new_goal(mk_lcons(f, meta_mctx(g)), goal, nm(i ? "neg" : "pos"));
        r = mk_app(r, el_mk_binding(1, &f, mk_mvar(out[i]), T_LAM));
    }
    st_close_with(g, r);
    st_replace_main(2, out);
}
/* h : P, goal Q  ->  h : not Q, goal not P; not (not A) is A */
void au_contrapose(Syn *t) BANKED {
    uint16_t g = st_main(), ng;
    E h = st_find_hyp(g, t->x), goal = st_gtype(g), ht = meta_inst(lctx_type(h)), newh, newt, ctx = NIL, l, f, r;
    View vh, vt;
    SbNode c;
    au_view(ht, &vh); au_view(goal, &vt);
    newh = vt.k == V_NOT ? vt.a : au_not(goal);
    newt = vh.k == V_NOT ? vh.a : au_not(ht);
    for (l = list_rev(meta_mctx(g)); l != NIL; l = c.b) {
        sb_rd(l, &c);
        if (c.a == h) continue;
        if (st_depends(c.a, h)) sb_fail("contrapose: something depends on it");
        ctx = mk_lcons(c.a, ctx);
    }
    f = lctx_add(t->x, newh, NONE, BI_DEFAULT);
    ng = st_new_goal(mk_lcons(f, ctx), newt, 0xFFFF);
    r = vh.k == V_NOT ? mk_app(h, mk_mvar(ng)) : mk_app(mk_mvar(ng), h);
    r = el_mk_binding(1, &f, r, T_LAM);
    st_close_with(g, vt.k == V_NOT ? r : A2(au_c(N_Classical_byContradiction), goal, r));
    st_replace_main(1, &ng);
}
/* beta everywhere: P (succ d) with P the motive */
static E beta_all(E e) {
    SbNode n;
    if (IS_ROM(e)) return e;
    sb_rd(e, &n);
    if (TAG(n) == T_APP && sb_tag(app_fn(e)) == T_LAM) return beta_all(au_head_beta(e));
    if (TAG(n) == T_APP) { E a = beta_all(n.a), b = beta_all(n.b); return a == n.a && b == n.b ? e : mk_app(a, b); }
    if (TAG(n) == T_LAM || TAG(n) == T_PI) { E a = beta_all(n.a), b = beta_all(n.b); return a == n.a && b == n.b ? e : mk_bind(TAG(n), BINFO(n), n.c, a, b); }
    return e;
}
/* the goal through thm : {P : MyNat -> Prop} (n) (cases ...) : P n. What depends on x goes along */
uint8_t au_eliminate(uint16_t g, E x, uint16_t thm, S names, S gen, uint16_t *out) BANKED {
    E deps[10], keep = NIL, l, e, t, motive;
    uint8_t nd = 0, i, k, nc = thm == N_MyNat_strong_rec ? 1 : 2, j;
    SbNode c, p;
    for (l = list_rev(meta_mctx(g)); l != NIL; l = c.b) {
        uint8_t dep = 0;
        S gl = gen;
        sb_rd(l, &c);
        if (c.a == x) continue;
        while (gl) { Syn gc, gi; syn_get(gl, &gc); syn_get(gc.x, &gi); if (lctx_name(c.a) == gi.x) dep = 1; gl = gc.y; }
        if (!dep) dep = st_depends(c.a, x);
        for (k = 0; k < nd && !dep; k++) dep = st_depends(c.a, deps[k]);
        if (dep) { if (nd == 10) sb_fail("too many hypotheses"); deps[nd++] = c.a; } else keep = mk_lcons(c.a, keep);
    }
    motive = el_mk_binding(1, &x, el_mk_binding(nd, deps, st_gtype(g), T_PI), T_LAM);
    e = A2(au_c(thm), motive, x);
    t = meta_inst(meta_infer(e));
    for (j = 0; j < nc; j++) {
        E fs[2], ctx = keep, b;
        uint8_t nb = thm == N_MyNat_strong_rec ? 2 : !j ? 0 : thm == N_MyNat_cases_on ? 1 : 2;
        uint16_t ng, cur;
        sb_rd(t, &p);
        b = beta_all(p.a);
        for (i = 0; i < nb; i++) {
            SbNode q;
            uint16_t n = 0xFFFF;
            sb_rd(b, &q);
            if (names) { Syn nc2, ni; syn_get(names, &nc2); syn_get(nc2.x, &ni); n = ni.x; names = nc2.y; if (n == name_find("_")) n = 0xFFFF; }
            if (n == 0xFFFF) n = st_fresh_name(g, nm(i ? "ih" : nc == 1 ? "n" : "d"));
            fs[i] = lctx_add(n, q.a, NONE, BI_DEFAULT);
            ctx = mk_lcons(fs[i], ctx);
            b = inst1(q.b, fs[i]);
        }
        ng = st_new_goal(ctx, b, 0xFFFF);
        cur = ng;
        for (i = 0; i < nd; i++) st_intro1(cur, lctx_name(deps[i]), &cur);
        e = mk_app(e, el_mk_binding(nb, fs, mk_mvar(ng), T_LAM));
        out[j] = cur;
        t = p.b;
    }
    st_close_with(g, apps(e, nd, deps));
    return nc;
}
void au_strong(Syn *t) BANKED {
    uint16_t g = st_main(), out[2];
    E x = st_find_hyp(g, t->x);
    S names = t->y;
    if (!is_const(meta_inst(lctx_type(x)), N_MyNat) || env_kind(N_MyNat_strong_rec) == 0xFF) sb_fail("strong_induction: import Game, and a MyNat is needed");
    if (!names) names = syn_cons(syn_mk(S_IDENT, 0, t->x, 0, 0), 0);
    au_eliminate(g, x, N_MyNat_strong_rec, names, 0, out);
    st_replace_main(1, out);
}
/* h : P and f : ... -> P -> Q  ->  h : Q */
static void apply_at1(S stx, uint16_t hn) {
    uint16_t g = st_main(), mvs[12], out[13];
    E h = st_find_hyp(g, hn), ht = meta_inst(lctx_type(h)), e, t, x, t0;
    uint8_t n = 0, i, no;
    st_set_locals(g);
    e = st_elab_in(g, stx, NONE, 1, 0, 0);
    t = t0 = meta_infer(e);
    while (n < 12) {
        SbNode p;
        uint16_t s0;
        t = meta_inst(t);
        sb_rd(t, &p);
        if (TAG(p) != T_PI) { t = meta_whnf(t); sb_rd(t, &p); if (TAG(p) != T_PI) break; }
        s0 = meta_save();
        if (!has_loose_bvar(p.b, 0) && meta_is_prop(meta_inst(p.a)) && meta_unify(meta_inst(p.a), ht)) {
            E pf = meta_inst(mk_app(e, h)), nt = meta_inst(inst1(p.b, h));
            no = 1;
            for (i = 0; i < n; i++) if (!meta_assigned(mvs[i])) { meta_set_kind(mvs[i], MK_SYNTH); out[no++] = mvs[i]; }
            out[0] = st_replace_hyp(g, h, nt, pf);
            st_replace_main(no, out);
            return;
        }
        meta_restore(s0);
        x = meta_new(p.a, meta_mctx(g), MK_NATURAL, 0xFFFF);
        mvs[n++] = mv_id(x);
        e = mk_app(e, x); t = inst1(p.b, x);
    }
    err_begin(); out_str("apply ... at: no premise of\n  "); out_expr(t0); out_str("\nis\n  "); out_expr(ht); err_end();
    sb_fail("\x01");
}
void au_apply_at(Syn *t) BANKED {
    S l = t->y;
    while (l) { Syn c, i; syn_get(l, &c); if (!c.x) sb_fail("apply at: a hypothesis is needed"); syn_get(c.x, &i); apply_at1(t->x, i.x); l = c.y; }
}

/* ---------------------------------------------------------------- overloaded operators: which function first? */
/* the type a term probably has, by its leftmost part that says something: the name of a constant, or 0xFFFF */
static uint16_t hint(S stx) {
    Syn s, y;
    E t;
    SbNode p;
    while (stx) {
        syn_get(stx, &s);
        switch (s.k) {
        case S_BINOP: { uint16_t h = hint(s.x); if (h != 0xFFFF) return h; stx = s.y; continue; }
        case S_PAREN: case S_APP: stx = s.x; continue;
        case S_ASCRIBE: syn_get(s.y, &y); return y.k == S_IDENT ? sess_resolve(y.x) : 0xFFFF;
        case S_IDENT:
            t = el_lookup_local(s.x);
            if (t != NONE) t = meta_inst(lctx_type(t));
            else {
                Decl d;
                uint16_t c = sess_resolve(s.x);
                if (c == 0xFFFF || !env_find(c, &d)) return 0xFFFF;
                t = d.type;
            }
            for (;;) { sb_rd(t, &p); if (TAG(p) != T_PI) break; t = p.b; }
            sb_rd(app_fn(t), &p);
            return TAG(p) == T_CONST ? p.a : 0xFFFF;
        default: return 0xFFFF;
        }
    }
    return 0xFFFF;
}
/* the likely one to the front: nested operators would double the work each time */
void el_likely(S args, uint8_t nf, uint16_t *fns) BANKED {
    uint16_t h = 0xFFFF, f;
    uint8_t i;
    while (args && h == 0xFFFF) { Syn c; syn_get(args, &c); h = hint(c.x); args = c.y; }
    if (h == 0xFFFF) return;
    for (i = 1; i < nf; i++) if (nm_prefix(fns[i]) == h) { f = fns[i]; fns[i] = fns[0]; fns[0] = f; return; }
}
