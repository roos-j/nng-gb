#pragma bank 34
/* Tactics (port of src/reference/sandbox/tactic.py): goals are metavariables, tactics assign them. */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sbenv.h"
#include "sb_auto.h"

void err_begin(void) BANKED;
void err_end(void) BANKED;
static void fail_goal(const char *msg, uint16_t g) {
    err_begin(); out_str(msg); out_goal(g); err_end();
    sb_fail("\x01");
}

static void replace_main1(uint16_t g) { st_replace_main(1, &g); }
static void replace_main0(void) { st_replace_main(0, 0); }
static uint16_t st_revert(uint16_t g, uint8_t n, const E *fvs) { return st_revert_n(g, n, fvs); }

/* ---------------------------------------------------------------- cursor (goal state display) */
static void capture(uint16_t pos) {
    out_begin(MSG_GOAL, pos);
    out_goals();
    out_end();
    SS.cursor_done = 1;
}

/* ---------------------------------------------------------------- running */
static void ta_seq(S seq) {
    Syn sq, cs, nx;
    S c;
    syn_get(seq, &sq);
    for (c = sq.x; c; c = cs.y) {
        uint16_t next;
        syn_get(c, &cs);
        if (cs.y) { syn_get(cs.y, &nx); next = nx.z; } else next = sq.y;
        /* the goals at the cursor: before the first tactic at or after it */
        if (!SS.cursor_done && SS.cursor != 0xFFFF && SS.cursor <= cs.z) capture(cs.z);
        if (SS.progress && !SS.import_depth) ui_progress(cs.z, SS.stop_pos != 0xFFFF ? SS.stop_pos + 1 : ntoks);
        tac_run(cs.x);
        if (!SS.cursor_done && SS.cursor != 0xFFFF && cs.z <= SS.cursor && next && SS.cursor < next) capture(cs.z);
    }
}

void tac_run_block(uint16_t mv, S tac, E locals) BANKED {
    uint8_t ng = EL.ngoals, i;
    uint16_t saved[MAXGOALS];
    E sl = EL.locals;
    memcpy(saved, EL.goals, ng * 2);
    EL.goals[0] = mv; EL.ngoals = 1;
    (void)locals;
    ta_seq(tac);
    for (i = 0; i < EL.ngoals; i++) if (!meta_assigned(EL.goals[i])) {
        err_begin(); out_str("unsolved goals\n"); out_goals(); err_end();
        sb_fail("\x01");
    }
    memcpy(EL.goals, saved, ng * 2);
    EL.ngoals = ng;
    EL.locals = sl;
}

/* ---------------------------------------------------------------- basic tactics */
static void ta_intro(Syn *t) {
    uint16_t g = st_main(), ng;
    S c = t->x;
    if (!c) {
        if (t->a) {
            for (;;) {
                SbNode p;
                sb_rd(meta_inst(st_gtype(g)), &p);
                if (TAG(p) != T_PI && TAG(p) != T_LET) break;       /* (not unfolded, as in Lean) */
                st_intro1(g, 0xFFFF, &ng); g = ng;
            }
        } else { st_intro1(g, 0xFFFF, &ng); g = ng; }
    }
    while (c) {
        Syn cs, it;
        syn_get(c, &cs); syn_get(cs.x, &it);
        if (it.k == T_PAT) {
            /* intro ⟨a, b, ...⟩: introduce, then destructure (nested to the right) */
            E f = st_intro1(g, name_intern("h\xe2\x9c\x9d"), &ng);
            S ps = it.x;
            g = ng;
            replace_main1(g);
            while (ps) {
                uint8_t nr = cs_elim(g, f, 0, 0, 0), nfl, nps = 0;
                E fl, l, last = NONE;
                S p;
                SbNode fc;
                if (nr != 1) sb_fail("intro \xe2\x9f\xa8...\xe2\x9f\xa9: type must have one constructor");
                g = case_res[0].goal;
                fl = case_res[0].fields;
                nfl = list_len(fl);
                for (p = ps; p;) { Syn pc; syn_get(p, &pc); nps++; p = pc.y; }
                for (l = fl, p = ps; l != NIL && p;) {
                    Syn pc, pi;
                    sb_rd(l, &fc); syn_get(p, &pc); syn_get(pc.x, &pi);
                    lctx_set_name(fc.a, pi.x);
                    l = fc.b; p = pc.y;
                }
                for (l = fl; l != NIL; l = fc.b) { sb_rd(l, &fc); last = fc.a; }
                if (nps > nfl && nfl) {
                    uint8_t d;
                    for (d = 0; d < nfl - 1; d++) { Syn pc; syn_get(ps, &pc); ps = pc.y; }
                    f = last;
                } else ps = 0;
            }
            EL.goals[0] = g;
        } else {
            uint16_t nm = it.x == name_find("_") ? 0xFFFF : it.x;
            st_intro1(g, nm, &ng); g = ng;
        }
        c = cs.y;
    }
    replace_main1(g);
}

static void ta_exact(Syn *t) {
    uint16_t g = st_main(), newg[8];
    uint8_t nn;
    E e = st_elab_in(g, t->x, st_gtype(g), 0, newg, &nn);
    if (nn) fail_goal("don't know how to synthesize placeholder\n", newg[0]);
    st_close_with(g, e);
    replace_main0();
}
static void ta_refine(Syn *t) {
    uint16_t g = st_main(), newg[8];
    uint8_t nn;
    E e = st_elab_in(g, t->x, st_gtype(g), 0, newg, &nn);
    st_close_with(g, e);
    st_replace_main(nn, newg);
}

static uint8_t inaccessible(uint16_t n) {        /* a name with a dagger */
    char b[48]; uint8_t i;
    name_str(n, b, 48);
    for (i = 0; b[i]; i++) if ((uint8_t)b[i] == 0xE2 && (uint8_t)b[i + 1] == 0x9C) return 1;
    return 0;
}
/* a premise's name is the name of its goal, for `case` */
static uint16_t goal_name(uint16_t n) { return n == name_find("a") || n == name_find("_") || inaccessible(n) ? 0xFFFF : n; }

static uint8_t count_pis(E t, uint8_t lim) {
    uint8_t k = 0;
    SbNode p;
    while (k < lim) {
        t = meta_inst(t);
        sb_rd(t, &p);
        if (TAG(p) != T_PI) { t = meta_whnf(t); sb_rd(t, &p); if (TAG(p) != T_PI) break; }
        k++;
        t = p.b;
    }
    return k;
}
/* try apply with exactly n new arguments */
static uint8_t apply_n(uint16_t g, E e, E et, E target, uint8_t n, uint16_t n0) {
    uint16_t mvs[16]; uint8_t dep[16];
    E t = et, args[16];
    uint8_t i;
    for (i = 0; i < n; i++) {
        SbNode p;
        t = meta_inst(t);
        sb_rd(t, &p);
        if (TAG(p) != T_PI) { t = meta_whnf(t); sb_rd(t, &p); }
        if (TAG(p) != T_PI) return 0;
        args[i] = meta_new(p.a, meta_mctx(g), MK_NATURAL, goal_name(p.c));
        mvs[i] = mv_id(args[i]);
        dep[i] = has_loose_bvar(p.b, 0);
        t = inst1(p.b, args[i]);
    }
    if (!meta_unify(t, target)) return 0;
    st_close_with(g, apps(e, n, args));
    {
        uint16_t out[16], extra[8];
        uint8_t no = 0, pass, k, j;
        for (pass = 0; pass < 2; pass++)
            for (i = 0; i < n; i++) {
                if (meta_assigned(mvs[i]) || dep[i] != pass) continue;
                meta_set_kind(mvs[i], MK_SYNTH);
                if (no < 16) out[no++] = mvs[i];
            }
        k = meta_unassigned(e, extra, 8);
        for (i = 0; i < k; i++) {
            if (extra[i] < n0) continue;
            for (j = 0; j < no; j++) if (out[j] == extra[i]) break;
            if (j == no && no < 16) out[no++] = extra[i];
        }
        st_replace_main(no, out);
    }
    return 1;
}
static void ta_apply(Syn *t) {
    uint16_t g = st_main(), n0 = meta_nmv;
    E e = st_elab_in(g, t->x, NONE, 1, 0, 0), et, target;
    uint8_t ntele, ntarget, lo, n;
    et = meta_infer(e);
    target = st_gtype(g);
    ntele = count_pis(et, 16);
    ntarget = count_pis(target, 16);
    lo = ntele > ntarget ? ntele - ntarget : 0;
    for (n = lo;; n++) {
        uint16_t s0 = meta_save();
        uint8_t m = n <= ntele ? n : n - ntele - 1;
        if (n > ntele && m >= lo) break;
        st_set_locals(g);
        if (apply_n(g, e, et, target, m, n0)) return;
        meta_restore(s0);
    }
    err_begin(); out_str("apply failed to unify\n  "); out_expr(et); out_str("\nwith\n  "); out_expr(target); err_end();
    sb_fail("\x01");
}

/* apply an elaborated term, adding arguments until it fits */
void st_apply_expr(uint16_t g, E e) BANKED {
    E et = meta_infer(e), target = st_gtype(g), t = et, args[16];
    uint16_t mvs[16]; uint8_t dep[16], n = 0;
    for (;;) {
        uint16_t s0 = meta_save();
        SbNode p;
        if (meta_unify(t, target)) {
            uint16_t out[16]; uint8_t no = 0, pass, i;
            st_close_with(g, apps(e, n, args));
            for (pass = 0; pass < 2; pass++)
                for (i = 0; i < n; i++) {
                    if (meta_assigned(mvs[i]) || dep[i] != pass) continue;
                    meta_set_kind(mvs[i], MK_SYNTH);
                    out[no++] = mvs[i];
                }
            st_replace_main(no, out);
            return;
        }
        meta_restore(s0);
        t = meta_inst(t);
        sb_rd(t, &p);
        if (TAG(p) != T_PI) { t = meta_whnf(t); sb_rd(t, &p); }
        if (TAG(p) != T_PI || n >= 16) sb_fail("apply failed");
        args[n] = meta_new(p.a, meta_mctx(g), MK_NATURAL, goal_name(p.c));
        mvs[n] = mv_id(args[n]);
        dep[n] = has_loose_bvar(p.b, 0);
        t = inst1(p.b, args[n]);
        n++;
    }
}

static uint8_t goal_inductive(uint16_t g, E *t, E *I, Decl *d) {
    SbNode h;
    *t = meta_whnf(st_gtype(g));
    *I = app_fn(*t);
    sb_rd(*I, &h);
    return TAG(h) == T_CONST && env_find(h.a, d) && d->kind == K_INDUCT;
}
static void ta_constructor(void) {
    uint16_t g = st_main();
    E t, I;
    Decl d;
    uint8_t i;
    SbNode h;
    if (!goal_inductive(g, &t, &I, &d)) sb_fail("constructor: goal is not an inductive type");
    sb_rd(I, &h);
    for (i = 0; i < d.nctors; i++) {
        uint16_t s0 = meta_save(), cn = env_ctor_name(&d, i);
        volatile uint8_t ok = 0;
        SB_CATCH_BEGIN
            st_set_locals(g);
            st_apply_expr(g, mk_const(cn, h.b));
            ok = 1;
        SB_CATCH_ELSE
            ok = 0;
        SB_CATCH_END
        if (ok) return;
        meta_restore(s0);
    }
    sb_fail("constructor: no constructor applies");
}
static void ta_left_right(uint8_t right) {
    uint16_t g = st_main();
    E t, I;
    Decl d;
    SbNode h;
    if (!goal_inductive(g, &t, &I, &d)) sb_fail("left/right: goal is not an inductive type");
    if (d.nctors != 2) sb_fail("left/right: goal must have two constructors");
    sb_rd(I, &h);
    st_set_locals(g);
    st_apply_expr(g, mk_const(env_ctor_name(&d, right), h.b));
}

static E app2(E f, E a, E b) { return mk_app(mk_app(f, a), b); }
static E false_elim(E goal, E pf) {
    return app2(mk_const(N_False_elim, mk_lcons(el_sort_level(goal), NIL)), goal, pf);
}
static void ta_exfalso(void) {
    uint16_t g = st_main(), ng;
    E goal = st_gtype(g);
    ng = st_new_goal(meta_mctx(g), mk_const(N_False, NIL), 0xFFFF);
    st_close_with(g, false_elim(goal, mk_mvar(ng)));
    replace_main1(ng);
}

static void ta_rfl(void) {
    uint16_t g = st_main();
    E t0 = st_gtype(g), cands[3];
    uint8_t k;
    cands[0] = t0; cands[1] = meta_whnf_core(t0); cands[2] = NONE;
    for (k = 0; k < 3; k++) {
        E tt = cands[k], args[4], f, pf;
        SbNode h;
        uint8_t na;
        if (k == 2) tt = meta_whnf(t0);
        f = app_fn(tt);
        sb_rd(f, &h);
        if (TAG(h) != T_CONST || (h.a != N_Eq && h.a != N_Iff && h.a != N_HEq)) continue;
        na = app_args(tt, args, 4);
        if (na < 2) continue;
        if (!meta_unify(args[na - 2], args[na - 1])) {
            err_begin(); out_str("The rfl tactic failed:\n  "); out_expr(args[na - 2]);
            out_str("\nis not definitionally equal to\n  "); out_expr(args[na - 1]); err_end();
            sb_fail("\x01");
        }
        if (h.a == N_Eq) pf = app2(mk_const(N_Eq_refl, h.b), args[0], args[1]);
        else if (h.a == N_Iff) pf = mk_app(mk_const(N_Iff_refl, NIL), args[0]);
        else pf = app2(mk_const(N_HEq_refl, h.b), args[0], args[1]);
        st_close_with(g, pf);
        replace_main0();
        return;
    }
    sb_fail("The rfl tactic failed: goal is not an equality");
}

static void ta_symm(Syn *t) {
    uint16_t g = st_main();
    S loc = t->x;
    if (loc) {
        while (loc) {
            Syn lc, li;
            E h, ht, args[4], f, nw;
            SbNode hd;
            uint8_t na;
            syn_get(loc, &lc); syn_get(lc.x, &li);
            h = st_find_hyp(g, li.x);
            ht = meta_whnf(meta_inst(lctx_type(h)));
            f = app_fn(ht); sb_rd(f, &hd);
            na = app_args(ht, args, 4);
            if (TAG(hd) != T_CONST || (hd.a != N_Eq && hd.a != N_Iff && hd.a != N_Ne)) sb_fail("symm: not an equality");
            if (hd.a == N_Iff) nw = mk_app(app2(mk_const(N_Iff_symm, NIL), args[0], args[1]), h);
            else nw = mk_app(app2(mk_app(mk_const(hd.a == N_Eq ? N_Eq_symm : N_Ne_symm, hd.b), args[0]), args[1], args[2]), h);
            g = st_replace_hyp(g, h, meta_infer(nw), nw);
            loc = lc.y;
        }
        replace_main1(g);
        return;
    }
    {
        E t0 = st_gtype(g);
        uint8_t k;
        for (k = 0; k < 2; k++) {
            E tt = k ? meta_whnf(t0) : t0, args[4], f;
            SbNode hd;
            uint16_t ng;
            uint8_t na;
            f = app_fn(tt); sb_rd(f, &hd);
            if (TAG(hd) != T_CONST || (hd.a != N_Eq && hd.a != N_Iff && hd.a != N_Ne)) continue;
            na = app_args(tt, args, 4);
            if (hd.a == N_Iff) {
                ng = st_new_goal(meta_mctx(g), app2(f, args[1], args[0]), 0xFFFF);
                st_close_with(g, mk_app(app2(mk_const(N_Iff_symm, NIL), args[1], args[0]), mk_mvar(ng)));
            } else {
                ng = st_new_goal(meta_mctx(g), app2(mk_app(f, args[0]), args[2], args[1]), 0xFFFF);
                st_close_with(g, mk_app(app2(mk_app(mk_const(hd.a == N_Eq ? N_Eq_symm : N_Ne_symm, hd.b), args[0]), args[2], args[1]), mk_mvar(ng)));
            }
            (void)na;
            replace_main1(ng);
            return;
        }
    }
    sb_fail("symm: goal is not a symmetric relation");
}

static void ta_assumption(void) {
    uint16_t g = st_main();
    E l = meta_mctx(g);
    SbNode c;
    for (; l != NIL; l = c.b) {
        uint16_t s0 = meta_save();
        sb_rd(l, &c);
        if (meta_unify(meta_inst(lctx_type(c.a)), st_gtype(g))) { st_close_with(g, c.a); replace_main0(); return; }
        meta_restore(s0);
    }
    sb_fail("assumption: no matching hypothesis");
}

/* h : c1 xs = c2 ys with different constructors: proof of False via I.noConfusion */
uint8_t st_no_confusion_false(E ty, E a0, E b0, E h, E *pf) BANKED {
    E a = cs_ctor_nf(a0), b = cs_ctor_nf(b0), ty2;
    SbNode fa, fb;
    uint16_t na, nb, nc;
    Decl da, db;
    volatile uint8_t ok = 0;
    sb_rd(app_fn(a), &fa); sb_rd(app_fn(b), &fb);
    na = TAG(fa) == T_CONST ? fa.a : 0xFFFF;
    nb = TAG(fb) == T_CONST ? fb.a : 0xFFFF;
    if (sb_tag(a) == T_LIT) { SbNode l; sb_rd(a, &l); na = l.a == 0 ? N_Nat_zero : N_Nat_succ; }
    if (sb_tag(b) == T_LIT) { SbNode l; sb_rd(b, &l); nb = l.a == 0 ? N_Nat_zero : N_Nat_succ; }
    if (sb_tag(a) == T_LIT && sb_tag(b) == T_LIT && na == nb && na == N_Nat_succ) {        /* 1 = 2: one after the other */
        SbNode l, m;
        E x, y, e, q;
        sb_rd(a, &l); sb_rd(b, &m);
        if (!SMALL(l) || !SMALL(m) || l.a == m.a || (l.a > 20 && m.a > 20)) return 0;
        x = mk_lit_small(l.a - 1); y = mk_lit_small(m.a - 1);
        e = lctx_add(name_intern("e"), el_mk_eq(ty, x, y), NONE, BI_DEFAULT);
        if (!st_no_confusion_false(ty, x, y, e, &q)) return 0;
        *pf = app2(mk_app(app2(mk_const(nm_join_s(N_Nat, "noConfusion", 0), mk_lcons(lv_zero(), NIL)), mk_const(N_False, NIL), a0), b0), h, el_mk_binding(1, &e, q, T_LAM));
        return 1;
    }
    if (na == 0xFFFF || nb == 0xFFFF || na == nb) return 0;
    if (!env_find(na, &da) || !env_find(nb, &db) || da.kind != K_CTOR || db.kind != K_CTOR || da.induct != db.induct) return 0;
    nc = nm_join_s(da.induct, "noConfusion", 0);
    if (nc == 0xFFFF || env_kind(nc) == 0xFF) return 0;
    ty2 = meta_whnf(ty);
    {
        E iargs[8], e;
        SbNode I;
        uint8_t ni = app_args(ty2, iargs, 8);
        sb_rd(app_fn(ty2), &I);
        e = apps(mk_const(nc, mk_lcons(lv_zero(), I.b)), ni, iargs);
        e = apps(mk_const(nc, mk_lcons(lv_zero(), I.b)), ni, iargs);
        e = mk_app(mk_app(mk_app(mk_app(e, mk_const(N_False, NIL)), a0), b0), h);
        SB_CATCH_BEGIN
            meta_infer(e);
            ok = 1;
        SB_CATCH_ELSE
            ok = 0;
        SB_CATCH_END
        if (ok) *pf = e;
    }
    return ok;
}

static void ta_contradiction(void) {
    uint16_t g = st_main();
    E goal = st_gtype(g), l, l2;
    SbNode c, c2;
    for (l = list_rev(meta_mctx(g)); l != NIL; l = c.b) {
        E ht, t, args[4], pf;
        SbNode hd;
        sb_rd(l, &c);
        ht = meta_inst(lctx_type(c.a));
        t = meta_whnf(ht);
        sb_rd(t, &hd);
        if (TAG(hd) == T_CONST && hd.a == N_False) { st_close_with(g, false_elim(goal, c.a)); replace_main0(); return; }
        sb_rd(app_fn(ht), &hd);
        if (TAG(hd) == T_CONST && hd.a == N_Ne && app_args(ht, args, 4) == 3) {
            uint16_t s0 = meta_save();
            if (meta_unify(args[1], args[2])) {
                pf = mk_app(c.a, app2(mk_const(N_Eq_refl, hd.b), args[0], args[1]));
                st_close_with(g, false_elim(goal, pf)); replace_main0(); return;
            }
            meta_restore(s0);
        }
        if (TAG(hd) == T_CONST && hd.a == N_Eq && app_args(ht, args, 4) == 3 &&
            st_no_confusion_false(args[0], args[1], args[2], c.a, &pf)) {
            st_close_with(g, false_elim(goal, pf)); replace_main0(); return;
        }
    }
    for (l = meta_mctx(g); l != NIL; l = c.b) {
        E t;
        SbNode p, fl;
        sb_rd(l, &c);
        t = meta_whnf(meta_inst(lctx_type(c.a)));
        sb_rd(t, &p);
        if (TAG(p) != T_PI) continue;
        sb_rd(p.b, &fl);
        if (TAG(fl) != T_CONST || fl.a != N_False) continue;
        for (l2 = meta_mctx(g); l2 != NIL; l2 = c2.b) {
            uint16_t s0 = meta_save();
            sb_rd(l2, &c2);
            if (meta_unify(p.a, meta_inst(lctx_type(c2.a)))) {
                st_close_with(g, false_elim(goal, mk_app(c.a, c2.a))); replace_main0(); return;
            }
            meta_restore(s0);
        }
    }
    sb_fail("contradiction: no contradiction found");
}

/* run a tactic, restoring the state if it fails; returns 1 on success */
static uint8_t attempt(S tac) {
    uint16_t s0 = meta_save(), gs[MAXGOALS];
    uint8_t ng = EL.ngoals;
    volatile uint8_t ok = 0;
    memcpy(gs, EL.goals, ng * 2);
    SB_CATCH_BEGIN
        tac_run(tac);
        ok = 1;
    SB_CATCH_ELSE
        ok = 0;
    SB_CATCH_END
    if (!ok) { meta_restore(s0); memcpy(EL.goals, gs, ng * 2); EL.ngoals = ng; }
    return ok;
}
static S mk_tac0(uint8_t k) { return syn_mk(k, 0, 0, 0, 0); }

static void ta_trivial(void) {
    uint16_t g = st_main();
    E t;
    SbNode h;
    if (attempt(mk_tac0(T_RFL)) || attempt(mk_tac0(T_ASSUMPTION))) return;
    if (attempt(syn_mk(T_EXACT, 0, syn_mk(S_IDENT, 0, N_True_intro, 0, 0), 0, 0))) return;
    t = meta_whnf(st_gtype(g));
    sb_rd(app_fn(t), &h);
    if (TAG(h) == T_CONST && h.a == N_And) {
        S seq = syn_mk(T_SEQ, 0, syn_cons(mk_tac0(T_CONSTRUCTOR), syn_cons(mk_tac0(T_TRIVIAL), syn_cons(mk_tac0(T_TRIVIAL), 0))), 0, 0);
        if (attempt(seq)) return;
    }
    sb_fail("trivial failed");
}

static void ta_exists(Syn *t) {
    S w = t->x;
    while (w) {
        Syn wc;
        uint16_t g = st_main(), ng;
        E ty, I, ct, wv, rest, iargs[8], cc;
        Decl d;
        SbNode h, p;
        uint8_t ni;
        syn_get(w, &wc);
        if (!goal_inductive(g, &ty, &I, &d)) sb_fail("exists: goal is not an inductive type");
        if (d.nctors != 1) sb_fail("exists: goal must have exactly one constructor");
        sb_rd(I, &h);
        ni = app_args(ty, iargs, 8);
        cc = apps(mk_const(env_ctor_name(&d, 0), h.b), d.nparams, iargs);
        ct = meta_whnf(meta_infer(cc));
        sb_rd(ct, &p);
        wv = st_elab_in(g, wc.x, p.a, 0, 0, 0);
        rest = meta_whnf(inst1(p.b, wv));
        sb_rd(rest, &p);
        if (TAG(p) != T_PI) sb_fail("exists: too many witnesses");
        ng = st_new_goal(meta_mctx(g), au_head_beta(meta_inst(p.a)), 0xFFFF);
        st_close_with(g, mk_app(mk_app(cc, wv), mk_mvar(ng)));
        replace_main1(ng);
        (void)ni;
        w = wc.y;
    }
    if (t->a && GAME_MODE) return;
    if (EL.ngoals && !meta_assigned(EL.goals[0])) attempt(mk_tac0(T_TRIVIAL));
}

static void ta_have(Syn *t) {
    uint16_t g = st_main(), ng, newg[8];
    E ty = NONE, f, v;
    uint8_t nn = 0;
    if (t->y) {
        st_set_locals(g);
        ty = el_elab_type(t->y);
        el_synthesize();
        ty = meta_inst(ty);
    }
    if (t->z) {
        v = st_elab_in(g, t->z, ty, 0, newg, &nn);
        if (ty == NONE) ty = meta_infer(v);
        f = lctx_add(t->x, ty, NONE, BI_DEFAULT);
        ng = st_new_goal(mk_lcons(f, meta_mctx(g)), st_gtype(g), meta_name(g));
        st_close_with(g, mk_app(el_mk_binding(1, &f, mk_mvar(ng), T_LAM), v));
        if (nn < 8) newg[nn++] = ng;
        st_replace_main(nn, newg);
    } else {
        uint16_t pg;
        if (ty == NONE) sb_fail("have: needs a type or a value");
        pg = st_new_goal(meta_mctx(g), ty, 0xFFFF);
        f = lctx_add(t->x, ty, NONE, BI_DEFAULT);
        ng = st_new_goal(mk_lcons(f, meta_mctx(g)), st_gtype(g), meta_name(g));
        st_close_with(g, mk_app(el_mk_binding(1, &f, mk_mvar(ng), T_LAM), mk_mvar(pg)));
        newg[0] = pg; newg[1] = ng;
        st_replace_main(2, newg);
    }
}

static void ta_show(Syn *t) {
    uint8_t i;
    for (i = 0; i < EL.ngoals; i++) {
        uint16_t g = EL.goals[i], s0, ng;
        E ty;
        if (meta_assigned(g)) continue;
        st_set_locals(g);
        s0 = meta_save();
        ty = el_elab_type(t->x);
        el_synthesize();
        if (meta_unify(ty, st_gtype(g))) {
            ng = st_new_goal(meta_mctx(g), meta_inst(ty), meta_name(g));
            st_close_with(g, mk_mvar(ng));
            memmove(EL.goals + 1, EL.goals, i * 2);
            EL.goals[0] = ng;
            return;
        }
        meta_restore(s0);
    }
    sb_fail("show: type mismatch");
}

static void ta_change(Syn *t) {
    uint16_t g = st_main(), ng;
    E ty;
    st_set_locals(g);
    ty = el_elab_type(t->x);
    el_synthesize();
    if (t->y) {
        Syn lc, li;
        E h;
        syn_get(t->y, &lc); syn_get(lc.x, &li);
        h = st_find_hyp(g, li.x);
        if (!meta_unify(ty, meta_inst(lctx_type(h)))) sb_fail("change: type mismatch");
        replace_main1(st_replace_hyp(g, h, meta_inst(ty), h));
        return;
    }
    if (!meta_unify(ty, st_gtype(g))) sb_fail("change: type mismatch");
    ng = st_new_goal(meta_mctx(g), meta_inst(ty), meta_name(g));
    st_close_with(g, mk_mvar(ng));
    replace_main1(ng);
}

static void ta_specialize(Syn *t) {
    uint16_t g = st_main(), newg[8];
    Syn s, hs;
    E h, e;
    uint8_t nn;
    syn_get(t->x, &s);
    if (s.k == S_APP) syn_get(s.x, &hs); else hs = s;
    if (hs.k != S_IDENT) sb_fail("specialize: expected h args");
    h = st_find_hyp(g, hs.x);
    e = st_elab_in(g, t->x, NONE, 0, newg, &nn);
    memmove(newg + 1, newg, nn * 2);
    newg[0] = st_replace_hyp(g, h, meta_infer(e), e);
    st_replace_main(nn + 1, newg);
}

static void ta_revert(Syn *t) {
    uint16_t g = st_main();
    E fvs[8];
    uint8_t n = 0;
    S c = t->x;
    while (c) { Syn cs, ci; syn_get(c, &cs); syn_get(cs.x, &ci); if (n < 8) fvs[n++] = st_find_hyp(g, ci.x); c = cs.y; }
    replace_main1(st_revert(g, n, fvs));
}
static void ta_clear(Syn *t) {
    uint16_t g = st_main();
    S c = t->x;
    while (c) { Syn cs, ci; syn_get(c, &cs); syn_get(cs.x, &ci); g = st_clear(g, st_find_hyp(g, ci.x)); c = cs.y; }
    replace_main1(g);
}
static void ta_sorry(void) {
    uint16_t g = st_main();
    E goal = st_gtype(g);
    st_close_with(g, mk_app(mk_const(N_sorryAx, mk_lcons(el_sort_level(goal), NIL)), goal));
    replace_main0();
}

static void ta_focus(S block) {
    uint16_t g = st_main(), rest[MAXGOALS];
    uint8_t nr = EL.ngoals - 1, i;
    memcpy(rest, EL.goals + 1, nr * 2);
    EL.ngoals = 1;
    ta_seq(block);
    for (i = 0; i < EL.ngoals; i++) if (!meta_assigned(EL.goals[i])) {
        err_begin(); out_str("unsolved goals\n"); out_goals(); err_end();
        sb_fail("\x01");
    }
    memcpy(EL.goals, rest, nr * 2);
    EL.ngoals = nr;
    (void)g;
}
void tac_focus(S block) BANKED { ta_focus(block); }

static uint8_t tag_matches(uint16_t tag, uint16_t want) {
    char a[40], b[40];
    uint8_t la, lb;
    if (tag == 0xFFFF) return 0;
    if (tag == want) return 1;
    name_str(tag, a, 40); name_str(want, b, 40);
    la = strlen(a); lb = strlen(b);
    return la > lb && a[la - lb - 1] == '.' && !strcmp(a + la - lb, b);
}
static void ta_case(Syn *t) {
    uint8_t i;
    for (i = 0; i < EL.ngoals; i++) {
        uint16_t g = EL.goals[i];
        if (meta_assigned(g)) continue;
        if (tag_matches(meta_name(g), t->x)) {
            memmove(EL.goals + 1, EL.goals, i * 2);
            EL.goals[0] = g;
            if (t->y) {
                /* rename the most recent hypotheses */
                uint8_t k = 0, j;
                S c = t->y;
                E ctx = meta_mctx(g);
                SbNode cc;
                while (c) { Syn cs; syn_get(c, &cs); k++; c = cs.y; }
                for (; k; ctx = cc.b) {                                     /* the last k that have no name of their own */
                    Syn cs, ci;
                    S nl = t->y;
                    if (ctx == NIL) sb_fail("case: too many names");
                    sb_rd(ctx, &cc);
                    if (!inaccessible(lctx_name(cc.a))) continue;
                    for (k--, j = 0; j < k; j++) { syn_get(nl, &cs); nl = cs.y; }
                    syn_get(nl, &cs); syn_get(cs.x, &ci);
                    lctx_set_name(cc.a, ci.x);
                }
            }
            ta_focus(t->z);
            return;
        }
    }
    err_begin(); out_str("case: no goal with tag "); out_name(t->x); err_end();
    sb_fail("\x01");
}

static void ta_repeat(S body) {
    uint8_t k;
    for (k = 0; k < 200; k++) {
        uint8_t i, open = 0;
        for (i = 0; i < EL.ngoals; i++) if (!meta_assigned(EL.goals[i])) open = 1;
        if (!open) return;
        if (!attempt(body)) return;
    }
}
static void ta_first(S alts) {
    while (alts) {
        Syn c;
        syn_get(alts, &c);
        if (attempt(c.x)) return;
        alts = c.y;
    }
    sb_fail("first: all alternatives failed");
}
static void ta_all_goals_then(Syn *t) {
    uint16_t g = st_main(), rest[MAXGOALS], prod[MAXGOALS], out[MAXGOALS];
    uint8_t nr = EL.ngoals - 1, np = 0, no = 0, i, j;
    memcpy(rest, EL.goals + 1, nr * 2);
    EL.ngoals = 1;
    (void)g;
    tac_run(t->x);
    for (i = 0; i < EL.ngoals; i++) if (!meta_assigned(EL.goals[i])) prod[np++] = EL.goals[i];
    for (i = 0; i < np; i++) {
        EL.goals[0] = prod[i]; EL.ngoals = 1;
        tac_run(t->y);
        for (j = 0; j < EL.ngoals; j++) if (!meta_assigned(EL.goals[j]) && no < MAXGOALS) out[no++] = EL.goals[j];
    }
    if (no + nr > MAXGOALS) sb_fail("too many goals");
    memcpy(EL.goals, out, no * 2);
    memcpy(EL.goals + no, rest, nr * 2);
    EL.ngoals = no + nr;
}

void tac_run(S tac) BANKED {
    Syn t;
    syn_get(tac, &t);
    switch (t.k) {
    case T_SEQ: ta_seq(tac); return;
    case T_INTRO: ta_intro(&t); return;
    case T_EXACT: ta_exact(&t); return;
    case T_REFINE: ta_refine(&t); return;
    case T_APPLY: if (t.y) au_apply_at(&t); else ta_apply(&t); return;
    case T_TAUTO: au_tauto(); return;
    case T_DECIDE: au_decide(); return;
    case T_SIMP: au_simp(&t, 0); return;
    case T_SIMPADD: au_simp(&t, 1); return;
    case T_BYCASES: au_by_cases(&t); return;
    case T_CONTRAPOSE: au_contrapose(&t); return;
    case T_STRONG: au_strong(&t); return;
    case T_EXISTS: ta_exists(&t); return;
    case T_RFL: ta_rfl(); return;
    case T_SYMM: ta_symm(&t); return;
    case T_CONSTRUCTOR: ta_constructor(); return;
    case T_LEFT: ta_left_right(0); return;
    case T_RIGHT: ta_left_right(1); return;
    case T_EXFALSO: ta_exfalso(); return;
    case T_ASSUMPTION: ta_assumption(); return;
    case T_CONTRADICTION: ta_contradiction(); return;
    case T_TRIVIAL: ta_trivial(); return;
    case T_HAVE: ta_have(&t); return;
    case T_SHOW: ta_show(&t); return;
    case T_CHANGE: ta_change(&t); return;
    case T_SPECIALIZE: ta_specialize(&t); return;
    case T_REVERT: ta_revert(&t); return;
    case T_CLEAR: ta_clear(&t); return;
    case T_SORRY: ta_sorry(); return;
    case T_FOCUS: ta_focus(t.x); return;
    case T_CASE: ta_case(&t); return;
    case T_TRY: attempt(t.x); return;
    case T_REPEAT: ta_repeat(t.x); return;
    case T_FIRST: ta_first(t.x); return;
    case T_ALLGOALS: ta_all_goals_then(&t); return;
    case T_INJECTION: tac_injection(tac); return;
    case T_UNFOLD: tac_unfold(tac); return;
    case T_RW: tac_rw(tac); return;
    case T_INDUCTION: tac_cases(tac, 1); return;
    case T_CASES: tac_cases(tac, 0); return;
    }
    sb_fail("unknown tactic");
}
