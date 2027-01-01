#pragma bank 47
/* tauto, decide (port of src/reference/sandbox/auto.py): proof terms from theorems of the Prelude, without the elaborator */
#include <string.h>
#include "sb.h"
#include "sb_auto.h"
#include "sbstatic.h"
#include "sbenv.h"

void err_begin(void) BANKED;
void err_end(void) BANKED;

/* ---------------------------------------------------------------- building terms */
E au_c(uint16_t name) BANKED { return mk_const(name, NIL); }
static E one(void) { return lv_succ(lv_zero()); }
E au_c1(uint16_t name) BANKED { return mk_const(name, mk_lcons(one(), NIL)); }
E au_c11(uint16_t name) BANKED { return mk_const(name, mk_lcons(one(), mk_lcons(one(), NIL))); }
static E A2(E f, E a, E b) { return mk_app(mk_app(f, a), b); }
static E A3(E f, E a, E b, E c) { return mk_app(A2(f, a, b), c); }
static E A4(E f, E a, E b, E c, E d) { return A2(A2(f, a, b), c, d); }
E au_not(E p) BANKED { return mk_app(au_c(N_Not), p); }
E au_false_elim(E goal, E pf) BANKED { return A2(mk_const(N_False_elim, mk_lcons(el_sort_level(goal), NIL)), goal, pf); }
E au_head_beta(E e) BANKED {
    E args[8], f = app_fn(e);
    uint8_t na;
    if (sb_tag(f) != T_LAM) return e;
    na = app_args(e, args, 8);
    return na > 8 ? e : meta_beta(f, na, args);
}
static uint16_t nm(const char *s) { return name_intern(s); }

/* ---------------------------------------------------------------- propositions */
void au_view(E t, View *v) BANKED {
    SbNode h, p;
    E a[4];
    uint8_t n;
    t = meta_inst(t);
    v->k = V_ATOM;
    sb_rd(t, &p);
    if (TAG(p) == T_PI) {
        if (has_loose_bvar(p.b, 0) || !meta_is_prop(p.a)) return;
        v->a = p.a;
        sb_rd(p.b, &h);
        if (TAG(h) == T_CONST && h.a == N_False) { v->k = V_NOT; return; }
        v->k = V_IMP; v->b = inst1(p.b, p.a);              /* (the variable does not occur) */
        return;
    }
    sb_rd(app_fn(t), &h);
    if (TAG(h) != T_CONST) return;
    n = app_args(t, a, 4);
    v->a = a[0]; v->b = a[1];
    switch (h.a) {
    case N_Not: v->k = V_NOT; return;
    case N_Ne: if (n == 3) { v->k = V_NOT; v->a = A3(mk_const(N_Eq, h.b), a[0], a[1], a[2]); } return;
    case N_And: v->k = V_AND; return;
    case N_Or: v->k = V_OR; return;
    case N_Iff: v->k = V_IFF; return;
    case N_True: v->k = V_TRUE; return;
    case N_False: v->k = V_FALSE; return;
    case N_Eq: if (n == 3) { v->k = V_EQ; v->ty = a[0]; v->a = a[1]; v->b = a[2]; v->lv = h.b; } return;
    }
}
static E imp(E a, E b) { return mk_bind(T_PI, BI_DEFAULT, nm("a"), a, lift(b, 1, 0)); }
static E lam1(E ty, E body) { return mk_bind(T_LAM, BI_DEFAULT, nm("h"), ty, body); }          /* body with bvar 0 */

/* ---------------------------------------------------------------- numbers */
static E num_(E l) { return mk_app(au_c(N_MyNat_ofNat), l); }
static E eq_trans(E ty, E a, E b, E c, E p, E q) { return A2(A4(au_c1(N_Eq_trans), ty, a, b, c), p, q); }
static E eq_symm(E ty, E a, E b, E p) { return A4(au_c1(N_Eq_symm), ty, a, b, p); }
static E eq_refl(E ty, E a) { return A2(au_c1(N_Eq_refl), ty, a); }
static uint8_t is_const(E e, uint16_t n) { SbNode h; sb_rd(e, &h); return TAG(h) == T_CONST && h.a == n; }
E au_value(E e, E *pf) BANKED {
    SbNode h, l;
    E a[3], MN = au_c(N_MyNat), f, x, y, px, py, r, q, X, Y;
    uint8_t n, op;
    uint16_t thm;
    e = meta_inst(e); f = app_fn(e);
    sb_rd(f, &h);
    if (TAG(h) != T_CONST) return NONE;
    if (h.a == N_MyNat_zero) { r = mk_lit_small(0); *pf = eq_refl(MN, num_(r)); return r; }
    n = app_args(e, a, 3);
    if (h.a == N_MyNat_ofNat) { *pf = NONE; return sb_tag(a[0]) == T_LIT ? a[0] : NONE; }
    if (h.a == N_MyNat_succ) {
        x = au_value(a[0], &px);
        if (x == NONE) return NONE;
        r = big_op(1, x, mk_lit_small(1));
        q = eq_refl(MN, num_(r));                          /* succ (ofNat n) is ofNat (n + 1) by definition */
        if (px != NONE) q = A2(A4(au_c11(N_congrArg), MN, MN, a[0], num_(x)), f, px);
        *pf = q; return r;
    }
    if (n != 2) return NONE;
    if (h.a == N_MyNat_add) { op = 1; thm = N_MyNat_ofNat_add; }
    else if (h.a == N_MyNat_mul) { op = 3; thm = N_MyNat_ofNat_mul; }
    else if (h.a == N_MyNat_pow) { op = 14; thm = N_MyNat_ofNat_pow; }
    else return NONE;
    x = au_value(a[0], &px); if (x == NONE) return NONE;
    y = au_value(a[1], &py); if (y == NONE) return NONE;
    if (op == 14) { sb_rd(y, &l); if (!SMALL(l) || l.a > 64) return NONE; }
    if (op == 14) r = tc_whnf(A2(au_c(N_Nat_pow), x, y)); else r = big_op(op, x, y);
    if (sb_tag(r) != T_LIT) return NONE;
    X = num_(x); Y = num_(y);
    q = A2(au_c(thm), x, y);
    if (py != NONE) q = eq_trans(MN, A2(f, X, a[1]), A2(f, X, Y), num_(r), A2(A4(au_c11(N_congrArg), MN, MN, a[1], Y), mk_app(f, X), py), q);
    if (px != NONE) q = eq_trans(MN, A2(f, a[0], a[1]), A2(f, X, a[1]), num_(r),
        A2(A4(au_c11(N_congrArg), MN, MN, a[0], X), mk_bind(T_LAM, BI_DEFAULT, nm("x"), MN, A2(f, mk_bvar(0), a[1])), px), q);
    *pf = q;
    return r;
}
uint8_t au_eq_num(const View *v, E *pf) BANKED {
    E ty = meta_inst(v->ty), x, y, p, q, X, Y, bf = au_c(N_Bool_false), ne;
    if (is_const(ty, N_Nat)) {
        x = meta_whnf(v->a); y = meta_whnf(v->b);
        if (sb_tag(x) != T_LIT || sb_tag(y) != T_LIT) return 0;
        if (big_eq(x, y)) { *pf = eq_refl(ty, v->a); return 1; }
        *pf = A3(au_c(N_Nat_ne_of_beq), v->a, v->b, eq_refl(au_c(N_Bool), bf)); return 2;
    }
    if (!is_const(ty, N_MyNat)) return 0;
    x = au_value(v->a, &p); if (x == NONE) return 0;
    y = au_value(v->b, &q); if (y == NONE) return 0;
    X = num_(x); Y = num_(y);
    if (big_eq(x, y)) {
        if (p == NONE) p = eq_refl(ty, v->a);
        if (q == NONE) q = eq_refl(ty, v->b);
        *pf = eq_trans(ty, v->a, Y, v->b, p, eq_symm(ty, v->b, Y, q)); return 1;
    }
    ne = A3(au_c(N_MyNat_ofNat_ne), x, y, eq_refl(au_c(N_Bool), bf));
    if (p != NONE || q != NONE) {
        if (p == NONE) p = eq_refl(ty, v->a);
        if (q == NONE) q = eq_refl(ty, v->b);
        ne = lam1(A3(au_c1(N_Eq), ty, v->a, v->b), mk_app(ne, eq_trans(ty, X, v->a, Y, eq_symm(ty, v->a, X, p), eq_trans(ty, v->a, v->b, Y, mk_bvar(0), q))));
    }
    *pf = ne; return 2;
}
static void done(uint16_t g, E pf) { st_close_with(g, pf); st_replace_main(0, 0); }
void au_decide(void) BANKED {
    uint16_t g = st_main();
    View v;
    E pf;
    au_view(st_gtype(g), &v);
    if (v.k == V_TRUE) { done(g, au_c(N_True_intro)); return; }
    if (v.k == V_EQ && au_eq_num(&v, &pf) == 1) { done(g, pf); return; }
    if (v.k == V_NOT) { au_view(v.a, &v); if (v.k == V_EQ && au_eq_num(&v, &pf) == 2) { done(g, pf); return; } }
    err_begin(); out_str("decide failed: = and \xe2\x89\xa0 between numbers without variables only\n  "); out_expr(st_gtype(g)); err_end();
    sb_fail("\x01");
}

/* ---------------------------------------------------------------- tauto: a tableau. Lists of (proof, statement) as nodes; what is shared stays shared */
static uint8_t au_steps;
static E pair(E h, E t, E l) { return mk_lcons(mk_lcons(h, t), l); }
static uint8_t head_is(E a, E b) { SbNode x, y; sb_rd(app_fn(a), &x); sb_rd(app_fn(b), &y); return TAG(x) == T_CONST && TAG(y) == T_CONST && x.a == y.a; }
static uint8_t same(E a, E b) {
    uint16_t s0;
    volatile uint8_t ok = 0;
    if (a == b || expr_eq(a, b)) return 1;
    if (!head_is(a, b)) return 0;
    s0 = meta_save(); meta_reducible_only++;
    SB_CATCH_BEGIN
        ok = meta_unify(a, b);
    SB_CATCH_ELSE
        ok = 0;
    SB_CATCH_END
    meta_reducible_only--;
    if (!ok) meta_restore(s0);
    return ok;
}
/* h : t proves p as it stands, or turned round (a = b for b = a) */
static E fit(E h, E t, E p) {
    E a[3], b[3];
    SbNode f;
    if (same(t, p)) return h;
    sb_rd(app_fn(t), &f);
    if (TAG(f) == T_CONST && f.a == N_Eq && head_is(t, p) && app_args(t, a, 3) == 3 && app_args(p, b, 3) == 3 && same(a[1], b[2]) && same(a[2], b[1]))
        return A4(mk_const(N_Eq_symm, f.b), a[0], a[1], a[2], h);
    return NONE;
}
static uint8_t ends_succ(E e) { SbNode h; sb_rd(app_fn(meta_inst(e)), &h); return TAG(h) == T_CONST && (h.a == N_MyNat_succ || h.a == N_Nat_succ); }
/* h : t contradicts itself */
static E clash(E h, E t) {
    View v, w;
    E pf;
    au_view(t, &v);
    if (v.k == V_FALSE) return h;
    if (v.k == V_NOT) {
        au_view(v.a, &w);
        if (w.k == V_TRUE) return mk_app(h, au_c(N_True_intro));
        if (w.k == V_EQ) {
            if (same(w.a, w.b)) return mk_app(h, A2(mk_const(N_Eq_refl, w.lv), w.ty, w.a));
            if (au_eq_num(&w, &pf) == 1) return mk_app(h, pf);
        }
    }
    if (v.k == V_EQ) {
        if (au_eq_num(&v, &pf) == 2) return mk_app(pf, h);
        if ((ends_succ(v.a) || ends_succ(v.b)) && st_no_confusion_false(v.ty, v.a, v.b, h, &pf)) return pf;
    }
    return NONE;
}
/* h : t contradicts one of the others */
static E against(E hyps, E h, E t) {
    View v, w;
    SbNode c, q;
    E p;
    au_view(t, &v);
    for (; hyps != NIL; hyps = c.b) {
        sb_rd(hyps, &c); sb_rd(c.a, &q);
        if (v.k == V_NOT && (p = fit(q.a, q.b, v.a)) != NONE) return mk_app(h, p);
        au_view(q.b, &w);
        if (w.k == V_NOT && (p = fit(h, t, w.a)) != NONE) return mk_app(q.a, p);
    }
    return NONE;
}
static uint8_t there(E hyps, E p, uint8_t neg) {
    SbNode c, q;
    View w;
    for (; hyps != NIL; hyps = c.b) {
        sb_rd(hyps, &c); sb_rd(c.a, &q);
        if (!neg) { if (expr_eq(q.b, p)) return 1; }
        else { au_view(q.b, &w); if (w.k == V_NOT && expr_eq(w.a, p)) return 1; }
    }
    return 0;
}
/* does this split at all, or is it settled on one side? */
static uint8_t unit(E t, E hyps) {
    View v;
    au_view(t, &v);
    if (v.k == V_OR) return there(hyps, v.a, 1) || there(hyps, v.b, 1);
    if (v.k == V_IMP) return there(hyps, v.a, 0) || there(hyps, v.b, 1);
    if (v.k == V_NOT) { au_view(v.a, &v); return v.k == V_AND && (there(hyps, v.a, 0) || there(hyps, v.b, 0)); }
    return 0;
}
static E list_del(E l, E x) {              /* without the pair whose proof is x, order kept */
    SbNode c, q;
    if (l == NIL) return l;
    sb_rd(l, &c); sb_rd(c.a, &q);
    return q.a == x ? c.b : mk_lcons(c.a, list_del(c.b, x));
}
static E tfalse(E nw, E hyps, E branch);
static E side(E p, E hyps, E branch) {
    E f = lctx_add(nm("h"), p, NONE, BI_DEFAULT), r = tfalse(pair(f, p, NIL), hyps, branch);
    return lam1(p, abstr(r, 1, &f, 0));
}
/* what does not branch: takes h : t apart into nw; 0 if it stays as it is */
static uint8_t expand(E h, E t, E *nw) {
    View v, w;
    E n = *nw;
    au_view(t, &v);
    if (v.k == V_AND) n = pair(A3(au_c(N_And_left), v.a, v.b, h), v.a, pair(A3(au_c(N_And_right), v.a, v.b, h), v.b, n));
    else if (v.k == V_IFF) n = pair(A3(au_c(N_Iff_mp), v.a, v.b, h), imp(v.a, v.b), pair(A3(au_c(N_Iff_mpr), v.a, v.b, h), imp(v.b, v.a), n));
    else if (v.k == V_TRUE) ;
    else if (v.k == V_NOT) {
        au_view(v.a, &w);
        if (w.k == V_NOT) n = pair(A2(au_c(N_Classical_byContradiction), w.a, h), w.a, n);
        else if (w.k == V_OR) n = pair(lam1(w.a, mk_app(h, A3(au_c(N_Or_inl), w.a, w.b, mk_bvar(0)))), au_not(w.a), pair(lam1(w.b, mk_app(h, A3(au_c(N_Or_inr), w.a, w.b, mk_bvar(0)))), au_not(w.b), n));
        else if (w.k == V_IMP) n = pair(A3(au_c(N_Tauto_not_imp), w.a, w.b, h), w.a, pair(lam1(w.b, mk_app(h, mk_bind(T_LAM, BI_DEFAULT, nm("x"), w.a, mk_bvar(1)))), au_not(w.b), n));
        else return 0;
    } else return 0;
    *nw = n;
    return 1;
}
static uint8_t branches(E t) {
    View v;
    au_view(t, &v);
    if (v.k == V_OR || v.k == V_IMP) return 1;
    if (v.k != V_NOT) return 0;
    au_view(v.a, &v);
    return v.k == V_AND || v.k == V_IFF;
}
/* a proof of False. nw: not looked at yet; hyps: done, for comparing; branch: what splits, the newest first */
static E tfalse(E nw, E hyps, E branch) {
    SbNode c, q;
    View v, w;
    E r, l, pick, p, k, h2;
    if (++au_steps > 200) sb_fail("tauto: too many cases");
    while (nw != NIL) {
        sb_rd(nw, &c); sb_rd(c.a, &q); nw = c.b;
        q.b = meta_inst(q.b);
        if ((r = clash(q.a, q.b)) != NONE) return r;
        if ((r = against(hyps, q.a, q.b)) != NONE) return r;
        if (expand(q.a, q.b, &nw)) continue;
        if (branches(q.b)) branch = list_append(branch, mk_lcons(q.a, q.b));
        hyps = pair(q.a, q.b, hyps);
    }
    if (branch == NIL) sb_fail("tauto failed");
    /* one that is settled on one side first: it does not really split */
    sb_rd(branch, &c); pick = c.a;
    for (l = branch; l != NIL; l = c.b) { sb_rd(l, &c); sb_rd(c.a, &q); if (unit(q.b, hyps)) { pick = c.a; break; } }
    sb_rd(pick, &q);
    branch = list_del(branch, q.a); hyps = list_del(hyps, q.a);
    au_view(q.b, &v);
    k = au_c(N_False);
    if (v.k == V_OR) { r = A4(au_c(N_Or_elim), v.a, v.b, k, q.a); p = side(v.a, hyps, branch); return A2(r, p, side(v.b, hyps, branch)); }
    if (v.k == V_IMP) { r = A4(au_c(N_Tauto_imp), v.a, v.b, k, q.a); p = side(au_not(v.a), hyps, branch); return A2(r, p, side(v.b, hyps, branch)); }
    au_view(v.a, &w);
    h2 = q.a;
    if (w.k == V_IFF) {                       /* not (a iff b): not (a -> b and b -> a) */
        E a = w.a, b = w.b;
        w.a = imp(a, b); w.b = imp(b, a);
        h2 = lam1(A2(au_c(N_And), w.a, w.b), mk_app(h2, A4(au_c(N_Iff_intro), a, b, A3(au_c(N_And_left), w.a, w.b, mk_bvar(0)), A3(au_c(N_And_right), w.a, w.b, mk_bvar(0)))));
    }
    r = A4(au_c(N_Tauto_not_and), w.a, w.b, k, h2);
    p = side(au_not(w.a), hyps, branch);
    return A2(r, p, side(au_not(w.b), hyps, branch));
}
/* without the excluded middle as long as that goes. hyps: the newest first */
static E prove(E hyps, E t) {
    View v;
    SbNode c, q;
    E l, r, f;
    t = meta_inst(t);
    au_view(t, &v);
    if (v.k == V_TRUE) return au_c(N_True_intro);
    for (l = hyps; l != NIL; l = c.b) { sb_rd(l, &c); sb_rd(c.a, &q); if ((r = fit(q.a, q.b, t)) != NONE) return r; }
    if (v.k == V_AND) { r = prove(hyps, v.a); return A4(au_c(N_And_intro), v.a, v.b, r, prove(hyps, v.b)); }
    if (v.k == V_IFF) { r = prove(hyps, imp(v.a, v.b)); return A4(au_c(N_Iff_intro), v.a, v.b, r, prove(hyps, imp(v.b, v.a))); }
    if (v.k == V_IMP || v.k == V_NOT) {
        f = lctx_add(nm("h"), v.a, NONE, BI_DEFAULT);
        r = prove(pair(f, v.a, hyps), v.k == V_IMP ? v.b : au_c(N_False));
        return lam1(v.a, abstr(r, 1, &f, 0));
    }
    if (v.k == V_EQ) {
        if (same(v.a, v.b)) return A2(mk_const(N_Eq_refl, v.lv), v.ty, v.a);
        if (au_eq_num(&v, &r) == 1) return r;
    }
    if (v.k == V_FALSE) return tfalse(hyps, NIL, NIL);
    f = lctx_add(nm("h"), au_not(t), NONE, BI_DEFAULT);
    r = tfalse(pair(f, au_not(t), hyps), NIL, NIL);
    return A2(au_c(N_Classical_byContradiction), t, lam1(au_not(t), abstr(r, 1, &f, 0)));
}
void au_tauto(void) BANKED {
    uint16_t g = st_main();
    E l, hyps = NIL;
    SbNode c;
    for (l = list_rev(meta_mctx(g)); l != NIL; l = c.b) {
        E t;
        sb_rd(l, &c);
        t = meta_inst(lctx_type(c.a));
        if (meta_is_prop(t)) hyps = pair(c.a, t, hyps);
    }
    au_steps = 0;
    done(g, prove(hyps, st_gtype(g)));
}

