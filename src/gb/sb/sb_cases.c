#pragma bank 35
/* induction and cases (port of src/reference/sandbox/cases.py): recursor application with reverted dependencies,
   index generalization with equations, substitution, constructor clash and injection. */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sbenv.h"
#include "sb_auto.h"
#define cs_flat (SBS->v.cs_flat)           /* names for all cases in a row (cs_isflat) */
#define cs_isflat (SBS->v.cs_isflat)

void err_begin(void) BANKED;
void err_end(void) BANKED;
#define CLOSED 0xFFFF
#define NOTAPP 0xFFFE

static uint8_t is_fvar(E e) { return sb_tag(e) == T_FVAR; }
static uint8_t in_arr(E x, uint8_t n, const E *a) { uint8_t i; for (i = 0; i < n; i++) if (a[i] == x) return 1; return 0; }
static E head_beta(E e) {
    E args[12], f = app_fn(e);
    uint8_t na;
    if (sb_tag(f) != T_LAM) return e;
    na = app_args(e, args, 12);
    return na > 12 ? e : meta_beta(f, na, args);
}
static uint16_t alt_names_for(S alts, uint16_t shortn, S *names) {
    while (alts) {
        Syn c, a;
        syn_get(alts, &c); syn_get(c.x, &a);
        if (a.x == shortn) { *names = a.y; return 1; }
        alts = c.y;
    }
    *names = 0;
    return 0;
}
static uint16_t name_cat(uint16_t n, const char *suf) {
    char buf[48];
    name_str(n, buf, 40);
    strcat(buf, suf);
    return name_intern_w(buf);
}
static uint16_t ih_name(uint8_t nf, const E *fields, E ty) {
    int8_t i;
    for (i = nf - 1; i >= 0; i--) {
        if (st_mentions(ty, fields[i])) {
            uint16_t n = lctx_name(fields[i]);
            if (n == name_find("a")) return name_intern("ih");
            return name_cat(n, "_ih");
        }
    }
    return name_intern("ih");
}

static uint8_t elim_general(uint16_t g, E x, uint8_t use_ih, S alts, S gen);

/* eliminate fvar x in goal g with I.rec; fills case_res, returns the number of cases */
uint8_t cs_elim(uint16_t g, E x, uint8_t use_ih, S alts, S gen) BANKED {
    E xt, I, iargs[10], targets[4], deps[12], keep = NIL, ctxl, goal_t, motive, lvl, rec_c, rt, minors[MAXCASES];
    SbNode h, c;
    Decl ind, rec;
    uint8_t na, ni, nt = 0, nd = 0, ci, i, ncases = 0, flat;
    uint16_t recn;
    xt = meta_whnf(meta_inst(lctx_type(x)));
    I = app_fn(xt);
    sb_rd(I, &h);
    if (TAG(h) != T_CONST || !env_find(h.a, &ind) || ind.kind != K_INDUCT) {
        err_begin(); out_str(use_ih ? "induction: " : "cases: "); out_name(lctx_name(x));
        out_str(" is not of an inductive type"); err_end();
        sb_fail("\x01");
    }
    recn = nm_join_s(h.a, "rec", 0);
    if (recn == 0xFFFF || !env_find(recn, &rec)) sb_fail("no recursor");
    if (rec.nmotives != 1 && use_ih) sb_fail("induction on mutual or nested types is not supported");
    na = app_args(xt, iargs, 10);
    ni = na - ind.nparams;
    /* indices must be distinct local variables not occurring in the parameters */
    if (ni) {
        uint8_t ok = 1, j;
        for (i = 0; i < ni && ok; i++) {
            E a = iargs[ind.nparams + i];
            if (!is_fvar(a)) ok = 0;
            for (j = 0; j < i && ok; j++) if (iargs[ind.nparams + j] == a) ok = 0;
            for (j = 0; j < ind.nparams && ok; j++) if (st_mentions(iargs[j], a)) ok = 0;
        }
        if (!ok) return elim_general(g, x, use_ih, alts, gen);
    }
    flat = cs_isflat; cs_isflat = 0;
    for (i = 0; i < ni && nt < 3; i++) targets[nt++] = iargs[ind.nparams + i];
    targets[nt++] = x;
    /* reverted dependencies: hypotheses after the targets that depend on them (and generalized ones) */
    ctxl = list_rev(meta_mctx(g));
    {
        uint8_t pos = 0, minpos = 255, ingen;
        E l;
        for (l = ctxl; l != NIL; l = c.b, pos++) { sb_rd(l, &c); if (in_arr(c.a, nt, targets) && pos < minpos) minpos = pos; }
        pos = 0;
        for (l = ctxl; l != NIL; l = c.b, pos++) {
            uint8_t dep = 0, k;
            S gl;
            sb_rd(l, &c);
            if (in_arr(c.a, nt, targets)) continue;
            ingen = 0;
            for (gl = gen; gl;) { Syn gc, gi; syn_get(gl, &gc); syn_get(gc.x, &gi); if (lctx_name(c.a) == gi.x) ingen = 1; gl = gc.y; }
            for (k = 0; k < nt && !dep; k++) if (st_depends(c.a, targets[k])) dep = 1;
            for (k = 0; k < nd && !dep; k++) if (st_depends(c.a, deps[k])) dep = 1;
            if ((ingen || dep) && (pos > minpos || ingen)) { if (nd < 12) deps[nd++] = c.a; continue; }
            keep = mk_lcons(c.a, keep);
        }
    }
    {
        S gl;
        for (gl = gen; gl;) {
            Syn gc, gi;
            syn_get(gl, &gc); syn_get(gc.x, &gi); gl = gc.y;
            st_find_hyp(g, gi.x);               /* (there must be one) */
        }
    }
    goal_t = el_mk_binding(nd, deps, st_gtype(g), T_PI);
    motive = el_mk_binding(nt, targets, goal_t, T_LAM);
    lvl = el_sort_level(st_gtype(g));
    if (rec.nlp == ind.nlp + 1) rec_c = mk_const(recn, mk_lcons(lvl, h.b));
    else {
        if (!meta_is_prop(st_gtype(g))) {
            err_begin(); out_str(use_ih ? "induction: " : "cases: "); out_name(h.a); out_str(" can only eliminate into Prop"); err_end();
            sb_fail("\x01");
        }
        rec_c = mk_const(recn, h.b);
    }
    rt = meta_whnf(meta_infer(apps(rec_c, ind.nparams, iargs)));
    { SbNode p; sb_rd(rt, &p); rt = meta_whnf(inst1(p.b, motive)); }
    for (ci = 0; ci < ind.nctors; ci++) {
        Decl cd;
        uint16_t cname = env_ctor_name(&ind, ci), shortn = nm_last(cname, 1), ng, cur;
        E bs[14], fields[10], mt, t, concl, vis = keep, from = NIL, to = NIL, fl = NIL;
        uint8_t nb = 0, nf = 0, k = 0;
        S given;
        SbNode p;
        env_find(cname, &cd);
        sb_rd(rt, &p);
        mt = meta_inst(p.a);
        if (flat) given = cs_flat; else alt_names_for(alts, shortn, &given);
        t = mt;
        for (;;) {
            SbNode q;
            uint8_t is_field, take;
            uint16_t gn = 0xFFFF, n;
            E f;
            sb_rd(t, &q);
            if (TAG(q) != T_PI) break;
            is_field = k < cd.nfields;
            take = given && (is_field ? BINFO(q) == BI_DEFAULT : use_ih);
            if (take) { Syn gc, gi; syn_get(given, &gc); syn_get(gc.x, &gi); gn = gi.x; given = gc.y; }
            if (gn == name_find("_")) gn = 0xFFFF;
            if (is_field) {
                if (gn != 0xFFFF) n = gn;
                else if (take) n = st_fresh_name(g, q.c);
                else n = st_fresh_name(g, name_cat(q.c, "\xe2\x9c\x9d"));
            } else n = gn != 0xFFFF ? gn : (use_ih ? ih_name(nf, fields, q.a) : name_intern("_ih"));
            f = lctx_add(n, head_beta(meta_inst(q.a)), NONE, BINFO(q));
            if (is_field) { if (nf < 10) fields[nf++] = f; vis = list_cons(f, vis); fl = list_cons(f, fl); }
            else if (use_ih) vis = list_cons(f, vis);
            if (nb < 14) bs[nb++] = f;
            t = inst1(q.b, f);
            k++;
        }
        if (flat) cs_flat = given;
        else if (given) { err_begin(); out_str("too many names at alternative "); out_name(shortn); err_end(); sb_fail("\x01"); }
        concl = head_beta(meta_inst(t));
        ng = st_new_goal(vis, concl, shortn);
        cur = ng;
        for (i = 0; i < nd; i++) {
            E f2 = st_intro1(cur, lctx_name(deps[i]), &cur);
            from = list_cons(deps[i], from); to = list_cons(f2, to);
        }
        minors[ci] = el_mk_binding(nb, bs, mk_mvar(ng), T_LAM);
        if (ncases < MAXCASES) {
            case_res[ncases].ctor_short = shortn; case_res[ncases].goal = cur;
            case_res[ncases].fields = list_rev(fl);
            case_res[ncases].remap_from = from; case_res[ncases].remap_to = to;
            ncases++;
        }
        rt = meta_whnf(inst1(p.b, minors[ci]));
    }
    {
        E pf = apps(rec_c, ind.nparams, iargs);
        pf = mk_app(pf, motive);
        pf = apps(pf, ind.nctors, minors);
        pf = apps(pf, ni, iargs + ind.nparams);
        pf = mk_app(pf, x);
        for (i = 0; i < nd; i++) if (lctx_value(deps[i]) == NONE) pf = mk_app(pf, deps[i]);
        st_close_with(g, pf);
    }
    return ncases;
}

/* ---------------------------------------------------------------- equations from indices */
static uint16_t solve_eq(uint16_t g, E h);
static uint8_t elim_general(uint16_t g, E x, uint8_t use_ih, S alts, S gen) {
    E xt = meta_whnf(meta_inst(lctx_type(x))), I = app_fn(xt), iargs[10], js[4], eqs[4], x2, t, inner, refls[4], val;
    SbNode h;
    Decl ind;
    CaseRes res[MAXCASES];
    uint8_t na, ni, i, nr, nout = 0;
    uint16_t ng0;
    if (use_ih) sb_fail("induction: an index of the type is not a variable (use cases)");
    sb_rd(I, &h);
    env_find(h.a, &ind);
    na = app_args(xt, iargs, 10);
    ni = na - ind.nparams;
    if (ni > 4) sb_fail("cases: too many indices");
    t = meta_whnf(meta_infer(apps(mk_const(h.a, h.b), ind.nparams, iargs)));
    for (i = 0; i < ni; i++) {
        SbNode p;
        sb_rd(t, &p);
        js[i] = lctx_add(name_intern("i"), p.a, NONE, BI_DEFAULT);
        t = meta_whnf(inst1(p.b, js[i]));
    }
    x2 = lctx_add(lctx_name(x), apps(apps(mk_const(h.a, h.b), ind.nparams, iargs), ni, js), NONE, BI_DEFAULT);
    for (i = 0; i < ni; i++) {
        E a = iargs[ind.nparams + i], ty = meta_infer(a);
        eqs[i] = lctx_add(name_intern("h"), el_mk_eq(ty, js[i], a), NONE, BI_DEFAULT);
        refls[i] = el_mk_refl(ty, a);
    }
    if (st_mentions(st_gtype(g), x)) sb_fail("cases: dependent elimination with non-variable indices is not supported");
    inner = el_mk_binding(ni, eqs, st_gtype(g), T_PI);
    {
        E ctx = meta_mctx(g), bs[5];
        for (i = 0; i < ni; i++) { ctx = list_cons(js[i], ctx); bs[i] = js[i]; }
        ctx = list_cons(x2, ctx); bs[ni] = x2;
        ng0 = st_new_goal(ctx, inner, meta_name(g));
        val = el_mk_binding(ni + 1, bs, mk_mvar(ng0), T_LAM);
    }
    val = apps(val, ni, iargs + ind.nparams);
    val = mk_app(val, x);
    val = apps(val, ni, refls);
    st_close_with(g, val);
    nr = cs_elim(ng0, x2, use_ih, alts, gen);
    memcpy(res, case_res, nr * sizeof(CaseRes));
    for (i = 0; i < nr; i++) {
        uint16_t cur = res[i].goal;
        uint8_t k, dead = 0;
        for (k = 0; k < ni; k++) {
            uint16_t r;
            E hh = st_intro1(cur, name_intern("_eq"), &cur);
            r = solve_eq(cur, hh);
            if (r == CLOSED) { dead = 1; break; }
            cur = r;
        }
        if (!dead) { res[i].goal = cur; res[nout++] = res[i]; }
    }
    memcpy(case_res, res, nout * sizeof(CaseRes));
    return nout;
}

static uint16_t subst(uint16_t g, E h) {
    uint8_t n = cs_elim(g, h, 0, 0, 0);
    if (!n) return CLOSED;
    return case_res[0].goal;
}

/* h : c xs = c ys -> equations xs_i = ys_i (via I.noConfusion); NOTAPP if impossible */
static uint16_t injection(uint16_t g, E h, uint16_t c, uint8_t na, const E *aa, uint8_t nb, const E *ba, uint8_t solve, S names) {
    Decl cd;
    uint16_t nc, ng, cur;
    E eqts[8], goal = st_gtype(g), arr, ht, hargs[4], tyI, iargs[8], pf, lv;
    SbNode I;
    uint8_t nf, i, ni;
    env_find(c, &cd);
    nc = nm_join_s(cd.induct, "noConfusion", 0);
    if (nc == 0xFFFF || env_kind(nc) == 0xFF) return NOTAPP;
    nf = cd.nfields;
    if (nf > 8 || na < nf || nb < nf) return NOTAPP;
    for (i = 0; i < nf; i++) {
        E xa = aa[na - nf + i], ya = ba[nb - nf + i];
        eqts[i] = el_mk_eq(meta_infer(xa), xa, ya);
    }
    arr = goal;
    for (i = nf; i-- > 0;) arr = mk_bind(T_PI, BI_DEFAULT, name_intern("h"), eqts[i], lift(arr, 1, 0));
    ng = st_new_goal(meta_mctx(g), arr, meta_name(g));
    ht = meta_whnf(meta_inst(lctx_type(h)));
    app_args(ht, hargs, 4);
    tyI = meta_whnf(hargs[0]);
    sb_rd(app_fn(tyI), &I);
    ni = app_args(tyI, iargs, 8);
    lv = el_sort_level(goal);
    pf = apps(mk_const(nc, mk_lcons(lv, I.b)), ni, iargs);
    pf = mk_app(mk_app(mk_app(mk_app(mk_app(pf, goal), hargs[1]), hargs[2]), h), mk_mvar(ng));
    st_close_with(g, pf);
    cur = ng;
    for (i = 0; i < nf; i++) {
        uint16_t nm;
        E hh;
        if (names) { Syn nc2, ni2; syn_get(names, &nc2); syn_get(nc2.x, &ni2); nm = ni2.x; names = nc2.y; }
        else nm = name_intern(solve ? "_eq" : "a_eq\xe2\x9c\x9d");
        hh = st_intro1(cur, nm, &cur);
        if (!solve) continue;
        cur = solve_eq(cur, hh);
        if (cur == CLOSED) return CLOSED;
    }
    return cur;
}

/* split a constructor application (nat literals count as Nat.succ n) */
static uint16_t ctor_of(E e, uint8_t *na, E *args) {
    SbNode h;
    if (sb_tag(e) == T_LIT) {
        SbNode l; sb_rd(e, &l);
        if (SMALL(l) && l.a > 0) { args[0] = mk_lit_small(l.a - 1); *na = 1; return N_Nat_succ; }
        *na = 0; return N_Nat_zero;
    }
    sb_rd(app_fn(e), &h);
    *na = app_args(e, args, 10);
    if (TAG(h) != T_CONST) return 0xFFFF;
    return h.a;
}

/* e with a constructor (or a numeral) in front, if there is one: a + 2 is succ (a + 1). Anything else stays as it is written */
E cs_ctor_nf(E e) BANKED {
    E args[4], b, w;
    SbNode h, n;
    uint8_t my, t;
    e = meta_inst(e);
    sb_rd(app_fn(e), &h);
    if (TAG(h) == T_CONST) {
        my = h.a == N_MyNat_add;
        if ((my || h.a == N_Nat_add) && app_args(e, args, 4) == 2) {
            uint16_t su = my ? N_MyNat_succ : N_Nat_succ, ze = my ? N_MyNat_zero : N_Nat_zero;
            w = tc_reduce_nat(e);
            if (w != NONE) return w;
            b = cs_ctor_nf(args[1]);
            sb_rd(b, &n);
            if (TAG(n) == T_LIT) {
                if (!SMALL(n)) return e;
                if (!n.a) return cs_ctor_nf(args[0]);
                b = n.a == 1 ? NONE : mk_lit_small(n.a - 1);
            } else {
                sb_rd(app_fn(b), &n);
                if (TAG(n) != T_CONST) return e;
                if (n.a == ze) return cs_ctor_nf(args[0]);
                if (n.a != su) return e;
                sb_rd(b, &n); b = n.b;
                sb_rd(b, &n);
                if (TAG(n) == T_CONST && n.a == ze) b = NONE;
            }
            return mk_app(mk_const(su, NIL), b == NONE ? args[0] : mk_app(mk_app(app_fn(e), args[0]), b));
        }
        if (h.a == N_Nat_succ) { w = tc_reduce_nat(e); return w != NONE ? w : e; }
        if (env_kind(h.a) == K_CTOR) return e;
    }
    w = meta_whnf(e);
    t = sb_tag(w);
    if (t == T_LIT || t == T_FVAR || t == T_MVAR || t == T_LAM || t == T_SORT || t == T_PI) return w;
    sb_rd(app_fn(w), &h);
    if (TAG(h) == T_CONST && (env_kind(h.a) == K_CTOR || env_kind(h.a) == K_INDUCT)) return w;
    return e;
}
uint8_t cs_same(E a, E b) BANKED {
    uint8_t r;
    a = meta_inst(a); b = meta_inst(b);
    if (expr_eq(a, b)) return 1;
    if (sb_hasmv(a) || sb_hasmv(b)) return 0;
    meta_reducible_only++;
    r = meta_unify(a, b);
    meta_reducible_only--;
    return r;
}

/* h : a = b; returns the new goal, or CLOSED */
static uint16_t solve_eq(uint16_t g, E h) {
    E ht = meta_inst(lctx_type(h)), args[4], a, b, pf;
    SbNode f;
    sb_rd(app_fn(ht), &f);
    app_args(ht, args, 4);
    a = cs_ctor_nf(args[1]); b = cs_ctor_nf(args[2]);
    if (!expr_eq(a, meta_inst(args[1])) || !expr_eq(b, meta_inst(args[2]))) {   /* the equation with its sides as they are now (or substituting would begin again, over and over) */
        args[1] = a; args[2] = b;
        ht = mk_app(mk_app(mk_app(mk_const(N_Eq, f.b), args[0]), a), b);
        g = st_replace_hyp(g, h, ht, h);
        h = st_find_hyp(g, lctx_name(h));
    }
    if (is_fvar(b) && !st_mentions(a, b)) return subst(g, h);
    if (is_fvar(a) && !st_mentions(b, a)) {
        E hs = mk_app(mk_app(mk_app(mk_app(mk_const(N_Eq_symm, f.b), args[0]), args[1]), args[2]), h);
        uint16_t g2 = st_replace_hyp(g, h, mk_app(mk_app(mk_app(mk_const(N_Eq, f.b), args[0]), args[2]), args[1]), hs);
        return subst(g2, st_find_hyp(g2, lctx_name(h)));
    }
    {
        uint16_t s0 = meta_save();
        if (meta_unify(a, b)) return st_clear(g, h);
        meta_restore(s0);
    }
    if (st_no_confusion_false(args[0], args[1], args[2], h, &pf)) {
        E goal = st_gtype(g);
        st_close_with(g, mk_app(mk_app(mk_const(N_False_elim, mk_lcons(el_sort_level(goal), NIL)), goal), pf));
        return CLOSED;
    }
    {
        E aa[10], ba[10];
        uint8_t na, nb;
        uint16_t fa = ctor_of(a, &na, aa), fb = ctor_of(b, &nb, ba);
        if (fa != 0xFFFF && fa == fb && env_kind(fa) == K_CTOR) {
            uint16_t r = injection(g, h, fa, na, aa, nb, ba, 1, 0);
            if (r != NOTAPP) return r;
        }
    }
    err_begin(); out_str("cases: could not solve the index equation\n  "); out_expr(ht); err_end();
    sb_fail("\x01");
    return CLOSED;
}

/* ---------------------------------------------------------------- tactics */
static E target_fvar(uint16_t *g, S stx) {
    Syn s;
    E e, t, f, abst;
    uint16_t ng;
    uint8_t found;
    syn_get(stx, &s);
    if (s.k == S_IDENT) {
        E l = meta_mctx(*g); SbNode c;
        for (; l != NIL; l = c.b) { sb_rd(l, &c); if (lctx_name(c.a) == s.x) return c.a; }
    }
    e = st_elab_in(*g, stx, NONE, 0, 0, 0);
    t = meta_infer(e);
    f = lctx_add(name_intern("x"), t, NONE, BI_DEFAULT);
    abst = rw_kabstract(st_gtype(*g), e, 0, &found);
    ng = st_new_goal(list_cons(f, meta_mctx(*g)), inst1(abst, f), meta_name(*g));
    st_close_with(*g, mk_app(el_mk_binding(1, &f, mk_mvar(ng), T_LAM), e));
    *g = ng;
    return f;
}

void tac_cases(S tac, uint8_t use_ih) BANKED {
    Syn t;
    uint16_t g = st_main(), newg[MAXCASES];
    E x;
    CaseRes res[MAXCASES];
    uint8_t nr, i, nn = 0;
    syn_get(tac, &t);
    x = target_fvar(&g, t.x);
    {
        SbNode ty;
        sb_rd(meta_inst(lctx_type(x)), &ty);
        if ((t.a || !t.z) && TAG(ty) == T_CONST && ty.a == N_MyNat && env_kind(N_MyNat_induction_on) != 0xFF) {
            nr = au_eliminate(g, x, use_ih ? N_MyNat_induction_on : N_MyNat_cases_on, t.z, t.y, newg);
            st_replace_main(nr, newg);
            return;
        }
    }
    {
        S a, c;
        for (a = t.y; a;) {
            Syn ac, ai;
            syn_get(a, &ac); syn_get(ac.x, &ai);
            if (ai.x == lctx_name(x)) sb_fail("the variable itself cannot be generalized");
            a = ac.y;
        }
        if (!t.a) for (a = t.z; a;) {
            Syn ac, al, cc, cl;
            syn_get(a, &ac); syn_get(ac.x, &al);
            for (c = ac.y; c; c = cc.y) { syn_get(c, &cc); syn_get(cc.x, &cl); if (cl.x == al.x) sb_fail("an alternative appears twice"); }
            a = ac.y;
        }
    }
    if (t.a) { cs_flat = t.z; cs_isflat = 1; t.z = 0; }
    nr = cs_elim(g, x, use_ih, t.z, t.y);
    cs_isflat = 0;
    memcpy(res, case_res, nr * sizeof(CaseRes));
    if (t.z) {
        S a;
        for (a = t.z; a;) {
            Syn ac, al;
            uint8_t ok = 0;
            syn_get(a, &ac); syn_get(ac.x, &al);
            for (i = 0; i < nr; i++) if (res[i].ctor_short == al.x) ok = 1;
            if (!ok) { err_begin(); out_str("invalid alternative name '"); out_name(al.x); out_str("'"); err_end(); sb_fail("\x01"); }
            a = ac.y;
        }
        for (i = 0; i < nr; i++) {
            S body = 0;
            for (a = t.z; a;) {
                Syn ac, al;
                syn_get(a, &ac); syn_get(ac.x, &al);
                if (al.x == res[i].ctor_short) { body = al.z; break; }
                a = ac.y;
            }
            if (!body) { newg[nn++] = res[i].goal; continue; }
            {
                uint16_t rest[MAXGOALS];
                uint8_t ngl = EL.ngoals;
                memcpy(rest, EL.goals, ngl * 2);
                EL.goals[0] = res[i].goal; EL.ngoals = 1;
                tac_focus(body);
                memcpy(EL.goals, rest, ngl * 2);
                EL.ngoals = ngl;
            }
        }
        st_replace_main(nn, newg);
    } else {
        for (i = 0; i < nr; i++) newg[i] = res[i].goal;
        st_replace_main(nr, newg);
    }
}

void tac_injection(S tac) BANKED {
    Syn t, s;
    uint16_t g = st_main(), fa, fb, r;
    E h, ht, args[4], a, b, aa[10], ba[10];
    SbNode f;
    uint8_t na, nb;
    syn_get(tac, &t);
    syn_get(t.x, &s);
    if (s.k != S_IDENT) sb_fail("injection: expected a hypothesis");
    h = st_find_hyp(g, s.x);
    ht = meta_whnf(meta_inst(lctx_type(h)));
    sb_rd(app_fn(ht), &f);
    if (TAG(f) != T_CONST || f.a != N_Eq) sb_fail("injection: equality expected");
    app_args(ht, args, 4);
    {
        E pf;
        if (st_no_confusion_false(args[0], args[1], args[2], h, &pf)) {
            E goal = st_gtype(g);
            st_close_with(g, mk_app(mk_app(mk_const(N_False_elim, mk_lcons(el_sort_level(goal), NIL)), goal), pf));
            st_replace_main(0, 0);
            return;
        }
    }
    a = cs_ctor_nf(args[1]); b = cs_ctor_nf(args[2]);
    fa = ctor_of(a, &na, aa); fb = ctor_of(b, &nb, ba);
    if (fa == 0xFFFF || fa != fb) sb_fail("injection: not the same constructor on both sides");
    r = injection(g, h, fa, na, aa, nb, ba, 0, t.y);
    if (r == NOTAPP) sb_fail("injection: no noConfusion");
    if (r == CLOSED) st_replace_main(0, 0);
    else {
        st_replace_main(1, &r);
        tac_run(syn_mk(T_TRY, 0, syn_mk(T_ASSUMPTION, 0, 0, 0, 0), 0, 0));       /* as Lean's */
    }
}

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
    if (candidate(x)) {                         /* as Lean's: the node itself first, then what is in it */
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
