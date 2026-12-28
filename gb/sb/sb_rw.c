#pragma bank 36
/* rw / rewrite / nth_rewrite and unfold (port of sandbox/rewrite.py, eqns.py). */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sbenv.h"
#include "sb_auto.h"

void err_begin(void) BANKED;
void err_end(void) BANKED;

/* ---------------------------------------------------------------- kabstract */
#define ka_pat (SBS->v.ka_pat)
#define ka_pf (SBS->v.ka_pf)
#define ka_ptag (SBS->v.ka_ptag)
#define ka_pn (SBS->v.ka_pn)
#define ka_found (SBS->v.ka_found)
#define ka_phead (SBS->v.ka_phead)
#define ka_occ (SBS->v.ka_occ)
#define ka_count (SBS->v.ka_count)
static uint8_t nargs(E e) { SbNode n; uint8_t k = 0; for (;;) { sb_rd(e, &n); if (TAG(n) != T_APP) return k; k++; e = n.a; } }
static uint8_t candidate(E x) {
    SbNode n, f;
    sb_rd(x, &n);
    if (LBR(n)) return 0;
    if (ka_ptag == T_MVAR) return 0;
    sb_rd(app_fn(x), &f);
    if (TAG(f) != ka_ptag) return 0;
    if ((ka_ptag == T_CONST || ka_ptag == T_FVAR) && f.a != ka_phead) return 0;
    return nargs(x) == ka_pn;
}
static E ka_go(E x, uint8_t depth) {
    SbNode n;
    E y = x;
    sb_rd(x, &n);
    switch (TAG(n)) {
    case T_APP: { E a = ka_go(n.a, depth), b = ka_go(n.b, depth); if (a != n.a || b != n.b) y = mk_app(a, b); break; }
    case T_LAM: case T_PI: { E a = ka_go(n.a, depth), b = ka_go(n.b, depth + 1); if (a != n.a || b != n.b) y = mk_bind(TAG(n), BINFO(n), n.c, a, b); break; }
    case T_LET: {
        SbNode lb; E a, b, c;
        sb_rd(n.c, &lb);
        a = ka_go(n.a, depth); b = ka_go(n.b, depth); c = ka_go(lb.a, depth + 1);
        if (a != n.a || b != n.b || c != lb.a) y = mk_let(lb.b, a, b, c);
        break;
    }
    case T_PROJ: { E c = ka_go(n.c, depth); if (c != n.c) y = mk_proj(n.a, n.b, c); break; }
    }
    if (y == x && candidate(x)) {
        if (!ka_occ) {
            if (meta_unify(x, ka_pat)) { ka_found = 1; return mk_bvar(depth); }
        } else {
            uint16_t s0 = meta_save();
            if (meta_unify(x, ka_pat)) {
                ka_count++;
                if (ka_count == ka_occ) { ka_found = 1; return mk_bvar(depth); }
            }
            meta_restore(s0);
        }
    }
    return y;
}
E rw_kabstract(E e, E pat, uint16_t occ, uint8_t *found) BANKED {
    SbNode f;
    E r;
    volatile uint8_t ok = 0;
    pat = meta_inst(pat);
    ka_pat = pat; ka_pf = app_fn(pat);
    sb_rd(ka_pf, &f);
    ka_ptag = TAG(f); ka_phead = f.a; ka_pn = nargs(pat);
    ka_occ = occ; ka_count = 0; ka_found = 0;
    meta_reducible_only++;
    SB_CATCH_BEGIN
        r = ka_go(meta_inst(e), 0);
        ok = 1;
    SB_CATCH_ELSE
        ok = 0;
    SB_CATCH_END
    meta_reducible_only--;
    if (!ok) sb_fail(sb_errmsg);
    *found = ka_found;
    return r;
}

/* ---------------------------------------------------------------- equation lemmas */
uint8_t eq_lemmas(uint16_t c, uint16_t *out, uint8_t max) BANKED {
    uint8_t k = 0;
    while (k < max) {
        char suf[8];
        uint16_t n;
        suf[0] = 'e'; suf[1] = 'q'; suf[2] = '_'; suf[3] = '1' + k; suf[4] = 0;
        n = nm_join_s(c, suf, 0);
        if (n == 0xFFFF || env_kind(n) == 0xFF) break;
        out[k++] = n;
    }
    return k;
}
/* f.eq_1 : ∀ xs, f xs = body, as a term (not added to the environment) */
static E gen_eq1(uint16_t c) {
    Decl d;
    E v, t, xs[12], lv, lhs, stmt, pf;
    uint8_t n = 0;
    env_find(c, &d);
    lv = meta_new_level_list(d.nlp);
    v = inst_lparams(d.value, d.lps, lv);
    t = inst_lparams(d.type, d.lps, lv);
    for (;;) {
        SbNode a, b;
        sb_rd(v, &a); sb_rd(t, &b);
        if (TAG(a) != T_LAM || TAG(b) != T_PI || n >= 12) break;
        xs[n] = lctx_add(a.c, a.a, NONE, BINFO(a));
        v = inst1(a.b, xs[n]); t = inst1(b.b, xs[n]);
        n++;
    }
    lhs = apps(mk_const(c, lv), n, xs);
    stmt = el_mk_eq(t, lhs, v);
    pf = el_mk_refl(t, lhs);
    (void)stmt;
    return mk_lam_fv(n, xs, pf);
}

/* ---------------------------------------------------------------- rewriting */
#define rw_newg (SBS->v.rw_newg)
#define rw_nnew (SBS->v.rw_nnew)
/* rewrite with the proof h (already elaborated); loc NONE = goal. Returns the new goal. */
static uint16_t rewrite_term(uint16_t g, uint8_t rev, E h, uint16_t n0, E loc, uint16_t occ) {
    E ht = meta_infer(h), t = ht, args[12], heq, a, b, alpha, target, abst, motive, new_t, congr, usort, lvl0;
    uint8_t dep[12], na = 0, i, found;
    uint16_t mvs[12];
    SbNode f;
    E eargs[4];
    for (;;) {
        SbNode p, hd;
        t = meta_inst(t);
        sb_rd(t, &p);
        if (TAG(p) != T_PI) {
            E w;
            sb_rd(app_fn(t), &hd);
            if (TAG(hd) == T_CONST && (hd.a == N_Eq || hd.a == N_Iff)) break;
            w = meta_whnf(t);
            sb_rd(w, &p);
            if (TAG(p) != T_PI) break;
            t = w;
        }
        if (na >= 12) sb_fail("rw: too many arguments");
        args[na] = meta_new(p.a, meta_mctx(g), MK_NATURAL, 0xFFFF);
        mvs[na] = mv_id(args[na]);
        dep[na] = has_loose_bvar(p.b, 0);
        t = inst1(p.b, args[na]);
        na++;
    }
    heq = apps(h, na, args);
    sb_rd(app_fn(t), &f);
    app_args(t, eargs, 4);
    if (TAG(f) == T_CONST && f.a == N_Iff) {
        heq = mk_app(mk_app(mk_app(mk_const(N_propext, NIL), eargs[0]), eargs[1]), heq);
        a = eargs[0]; b = eargs[1];
        alpha = mk_sort(lv_zero());
        lvl0 = lv_succ(lv_zero());
    } else if (TAG(f) == T_CONST && f.a == N_Eq) {
        SbNode l;
        alpha = eargs[0]; a = eargs[1]; b = eargs[2];
        sb_rd(f.b, &l);
        lvl0 = l.a;
    } else {
        err_begin(); out_str("rw: equality or iff proof expected\n  "); out_expr(t); err_end();
        sb_fail("\x01");
    }
    if (rev) {
        heq = mk_app(mk_app(mk_app(mk_app(mk_const(N_Eq_symm, mk_lcons(lvl0, NIL)), alpha), a), b), heq);
        { E x = a; a = b; b = x; }
    }
    if (sb_tag(app_fn(meta_inst(a))) == T_MVAR) {
        err_begin(); out_str("motive is not type correct: pattern is a metavariable\n  "); out_expr(a); err_end();
        sb_fail("\x01");
    }
    target = loc != NONE ? meta_inst(lctx_type(loc)) : st_gtype(g);
    abst = rw_kabstract(target, a, occ, &found);
    if (!found) {
        err_begin(); out_str("did not find instance of the pattern in the target expression\n  "); out_expr(a); err_end();
        sb_fail("\x01");
    }
    a = meta_inst(a); b = meta_inst(b); heq = meta_inst(heq); alpha = meta_inst(alpha);
    motive = mk_bind(T_LAM, BI_DEFAULT, name_intern("x"), alpha, abst);
    {
        volatile uint8_t ok = 0;
        SB_CATCH_BEGIN
            meta_infer(motive);
            ok = 1;
        SB_CATCH_ELSE
            ok = 0;
        SB_CATCH_END
        if (!ok) sb_fail("motive is not type correct");
    }
    new_t = meta_inst(inst1(abst, b));
    rw_nnew = 0;
    for (i = 0; i < na; i++) {
        if (meta_assigned(mvs[i])) continue;
        meta_set_kind(mvs[i], MK_SYNTH);
        if (rw_nnew < 8) rw_newg[rw_nnew++] = mvs[i];
    }
    {
        uint16_t ids[8]; uint8_t k = meta_unassigned(h, ids, 8), j;
        for (i = 0; i < k; i++) {
            if (ids[i] < n0) continue;
            for (j = 0; j < rw_nnew; j++) if (rw_newg[j] == ids[i]) break;
            if (j == rw_nnew && rw_nnew < 8) rw_newg[rw_nnew++] = ids[i];
        }
    }
    usort = el_sort_level(target);
    congr = mk_const(N_congrArg, mk_lcons(lvl0, mk_lcons(lv_succ(usort), NIL)));
    congr = mk_app(mk_app(mk_app(mk_app(mk_app(mk_app(congr, alpha), mk_sort(usort)), a), b), motive), heq);
    if (loc == NONE) {
        uint16_t ng = st_new_goal(meta_mctx(g), new_t, meta_name(g));
        E pf = mk_const(N_Eq_mpr, mk_lcons(usort, NIL));
        pf = mk_app(mk_app(mk_app(mk_app(pf, target), new_t), congr), mk_mvar(ng));
        st_close_with(g, pf);
        return ng;
    } else {
        E pf = mk_const(N_Eq_mp, mk_lcons(usort, NIL));
        pf = mk_app(mk_app(mk_app(mk_app(pf, target), new_t), congr), loc);
        return st_replace_hyp(g, loc, new_t, pf);
    }
}

/* try a rewrite, restoring the state on failure */
static uint8_t try_rewrite_term(uint16_t *g, uint8_t rev, E h, uint16_t n0, E loc, uint16_t occ) {
    uint16_t s0 = meta_save();
    volatile uint16_t r = 0xFFFF;
    SB_CATCH_BEGIN
        r = rewrite_term(*g, rev, h, n0, loc, occ);
    SB_CATCH_ELSE
        r = 0xFFFF;
    SB_CATCH_END
    if (r == 0xFFFF) { meta_restore(s0); return 0; }
    *g = r;
    return 1;
}
/* rewrite with the equations of definition c */
static uint8_t rewrite_def(uint16_t *g, uint8_t rev, uint16_t c, E loc, uint16_t occ) {
    uint16_t eqs[8];
    uint8_t k = eq_lemmas(c, eqs, 8), i;
    if (!k) return try_rewrite_term(g, rev, gen_eq1(c), meta_nmv, loc, occ);
    for (i = 0; i < k; i++) {
        uint16_t n0 = meta_nmv;
        if (try_rewrite_term(g, rev, el_mk_const(eqs[i]), n0, loc, occ)) return 1;
    }
    return 0;
}

static uint16_t rewrite_once(uint16_t g, uint8_t rev, S rstx, E loc, uint16_t occ) {
    Syn s;
    uint16_t n0;
    E h;
    st_set_locals(g);
    syn_get(rstx, &s);
    rw_nnew = 0;
    if (s.k == S_IDENT && el_lookup_local(s.x) == NONE) {
        uint16_t c = sess_resolve(s.x);
        if (c != 0xFFFF && env_kind(c) == K_DEFN) {
            if (rewrite_def(&g, rev, c, loc, occ)) return g;
            err_begin(); out_str("rw ["); out_name(s.x); out_str("]: no equation applies"); err_end();
            sb_fail("\x01");
        }
    }
    n0 = meta_nmv;
    h = st_elab_in(g, rstx, NONE, 1, 0, 0);
    return rewrite_term(g, rev, h, n0, loc, occ);
}

void tac_rw(S tac) BANKED {
    Syn t;
    uint16_t g = st_main(), side[12];
    uint8_t nside = 0, i;
    S r;
    syn_get(tac, &t);
    for (r = t.x; r;) {
        Syn rc, rule;
        syn_get(r, &rc); syn_get(rc.x, &rule);
        if (t.y) {
            S l;
            for (l = t.y; l;) {
                Syn lc, li;
                E h = NONE;
                syn_get(l, &lc);
                if (lc.x) { syn_get(lc.x, &li); h = st_find_hyp(g, li.x); }
                g = rewrite_once(g, rule.a, rule.x, h, t.z);
                for (i = 0; i < rw_nnew && nside < 12; i++) side[nside++] = rw_newg[i];
                l = lc.y;
            }
        } else {
            g = rewrite_once(g, rule.a, rule.x, NONE, t.z);
            for (i = 0; i < rw_nnew && nside < 12; i++) side[nside++] = rw_newg[i];
        }
        r = rc.y;
    }
    memmove(side + 1, side, nside * 2);
    side[0] = g;
    st_replace_main(nside + 1, side);
    if (GAME_MODE) return;
    /* rw tries rfl (syntactically, up to instantiation) */
    {
        E ty = meta_inst(st_gtype(g)), args[4];
        SbNode f;
        uint8_t na;
        sb_rd(app_fn(ty), &f);
        na = app_args(ty, args, 4);
        if (TAG(f) == T_CONST && (f.a == N_Eq || f.a == N_Iff) && na >= 2 &&
            expr_eq(meta_inst(args[na - 2]), meta_inst(args[na - 1]))) {
            E pf = f.a == N_Eq ? mk_app(mk_app(mk_const(N_Eq_refl, f.b), args[0]), args[1]) : mk_app(mk_const(N_Iff_refl, NIL), args[0]);
            uint8_t j, k = 0;
            st_close_with(g, pf);
            for (j = 0; j < EL.ngoals; j++) if (EL.goals[j] != g) EL.goals[k++] = EL.goals[j];
            EL.ngoals = k;
        }
    }
}

/* ---------------------------------------------------------------- unfold */
#define dl_c (SBS->v.dl_c)
#define dl_val (SBS->v.dl_val)
#define dl_lps (SBS->v.dl_lps)
static E delta(E e) {
    SbNode n, h;
    sb_rd(e, &n);
    sb_rd(app_fn(e), &h);
    if (TAG(h) == T_CONST && h.a == dl_c) {
        E args[12];
        uint8_t na = app_args(e, args, 12);
        return meta_beta(inst_lparams(dl_val, dl_lps, h.b), na, args);
    }
    switch (TAG(n)) {
    case T_APP: return mk_app(delta(n.a), delta(n.b));
    case T_LAM: case T_PI: return mk_bind(TAG(n), BINFO(n), n.c, delta(n.a), delta(n.b));
    case T_LET: { SbNode lb; sb_rd(n.c, &lb); return mk_let(lb.b, delta(n.a), delta(n.b), delta(lb.a)); }
    case T_PROJ: return mk_proj(n.a, n.b, delta(n.c));
    }
    return e;
}
void tac_unfold(S tac) BANKED {
    Syn t;
    uint16_t g = st_main();
    S nl;
    syn_get(tac, &t);
    for (nl = t.x; nl;) {
        Syn nc, ni;
        uint16_t c;
        uint8_t progress = 0, k;
        syn_get(nl, &nc); syn_get(nc.x, &ni);
        c = sess_resolve(ni.x);
        if (c == 0xFFFF) { err_begin(); out_str("unknown constant "); out_name(ni.x); err_end(); sb_fail("\x01"); }
        for (k = 0; k < 64; k++) {
            E h = NONE;
            if (t.y) { Syn lc, li; syn_get(t.y, &lc); syn_get(lc.x, &li); h = st_find_hyp(g, li.x); }
            st_set_locals(g);
            if (!rewrite_def(&g, 0, c, h, 0)) break;
            st_replace_main(1, &g);
            progress = 1;
        }
        if (!progress) {
            Decl d;
            E old, nt;
            env_find(c, &d);
            if (d.value == NONE) sb_fail("unfold: not a definition");
            dl_c = c; dl_val = d.value; dl_lps = d.lps;
            if (t.y) {
                Syn lc, li; E h;
                syn_get(t.y, &lc); syn_get(lc.x, &li);
                h = st_find_hyp(g, li.x);
                old = meta_inst(lctx_type(h));
                nt = delta(old);
                if (nt == old) goto nocc;
                g = st_replace_hyp(g, h, nt, h);
            } else {
                uint16_t ng;
                old = st_gtype(g);
                nt = delta(old);
                if (nt == old) goto nocc;
                ng = st_new_goal(meta_mctx(g), nt, meta_name(g));
                st_close_with(g, mk_mvar(ng));
                g = ng;
            }
            st_replace_main(1, &g);
        }
        nl = nc.y;
    }
    return;
nocc:
    sb_fail("unfold: the constant does not occur");
}
