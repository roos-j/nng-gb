#pragma bank 38
/* Auxiliary definitions for each inductive type (port of src/reference/sandbox/auxdefs.py): I.casesOn, I.below, I.brecOn,
   I.noConfusionType, I.noConfusion. Every sb_add_decl compacts the arena, so each definition is
   built from scratch out of the environment. Kernel mode (no metavariables). */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sbenv.h"

static E lv_params(E lps) {        /* LPARAM list -> the same list as levels */
    return lps;
}
#define ind_name (SBS->v.ind_name)
#define ind (SBS->v.ind)
#define rec (SBS->v.rec)
static uint16_t nm(const char *suf) { return nm_join_s(ind_name, suf, 1); }

/* telescope of a type (whnf), fvars in out; returns the count, *rest the body */
static uint8_t tele(E t, E *out, uint8_t max, E *rest) {
    uint8_t k = 0;
    SbNode p;
    for (;;) {
        t = tc_whnf(t);
        sb_rd(t, &p);
        if (TAG(p) != T_PI || k >= max) break;
        out[k] = lctx_add(p.c, p.a, NONE, BINFO(p));
        t = inst1(p.b, out[k]);
        k++;
    }
    if (rest) *rest = t;
    return k;
}
static uint8_t take(E *t, uint8_t n, E *out) {
    uint8_t k;
    SbNode p;
    for (k = 0; k < n; k++) {
        *t = tc_whnf(*t);
        sb_rd(*t, &p);
        if (TAG(p) != T_PI) sb_fail("aux: bad recursor type");
        out[k] = lctx_add(p.c, p.a, NONE, BINFO(p));
        *t = inst1(p.b, out[k]);
    }
    return n;
}
#define ps (SBS->v.ps)
#define idx (SBS->v.idx)
#define mins (SBS->v.mins)
#define ms1 (SBS->v.ms1)
#define maj (SBS->v.maj)
#define res (SBS->v.res)
static void open_rec(E levels) {
    E t = inst_lparams(rec.type, rec.lps, levels);
    take(&t, rec.nparams, ps);
    take(&t, 1, &ms1);
    take(&t, rec.nminors, mins);
    take(&t, rec.nindices, idx);
    take(&t, 1, &maj);
    res = t;
}
static E apps_n(E f, uint8_t n, const E *a) { return apps(f, n, a); }
static E c1(uint16_t n, E l1) { return mk_const(n, mk_lcons(l1, NIL)); }
static E c2(uint16_t n, E l1, E l2) { return mk_const(n, mk_lcons(l1, mk_lcons(l2, NIL))); }
static E app2(E f, E a, E b) { return mk_app(mk_app(f, a), b); }
static E big_of(E U) { return lv_max(lv_succ(lv_zero()), U); }
static uint8_t is_rec_field(E f) {
    E t = tc_whnf(lctx_type(f));
    SbNode p, h;
    for (;;) {
        sb_rd(t, &p);
        if (TAG(p) != T_PI) break;
        t = tc_whnf(inst1(p.b, lctx_add(p.c, p.a, NONE, BI_DEFAULT)));
    }
    sb_rd(app_fn(t), &h);
    return TAG(h) == T_CONST && h.a == ind_name;
}
static void add_def(const char *suf, E lps, E type, E val) {
    tc_meta = 0;
    sb_add_decl(nm(suf), K_DEFN, lps, type, val);
}
static void reload(void) {
    env_find(ind_name, &ind);
    env_find(nm_join_s(ind_name, "rec", 0), &rec);
}

/* ---------------------------------------------------------------- casesOn */
static void add_cases_on(void) {
    E newm[10], mvals[10], body, all[24];
    uint8_t j, n = 0;
    reload();
    open_rec(lv_params(rec.lps));
    for (j = 0; j < rec.nminors; j++) {
        E bs[14], concl;
        Decl c;
        uint8_t nb = tele(lctx_type(mins[j]), bs, 14, &concl);
        env_find(env_ctor_name(&ind, j), &c);
        newm[j] = lctx_add(lctx_name(mins[j]), mk_pi_fv(c.nfields, bs, concl), NONE, BI_DEFAULT);
        mvals[j] = mk_lam_fv(nb, bs, apps_n(newm[j], c.nfields, bs));
    }
    body = apps_n(mk_const(rec.name, rec.lps), rec.nparams, ps);
    body = mk_app(body, ms1);
    body = apps_n(body, rec.nminors, mvals);
    body = apps_n(body, rec.nindices, idx);
    body = mk_app(body, maj);
    for (j = 0; j < rec.nparams; j++) all[n++] = ps[j];
    all[n++] = ms1;
    for (j = 0; j < rec.nindices; j++) all[n++] = idx[j];
    all[n++] = maj;
    for (j = 0; j < rec.nminors; j++) all[n++] = newm[j];
    add_def("casesOn", rec.lps, mk_pi_fv(n, all, res), mk_lam_fv(n, all, body));
}

/* ---------------------------------------------------------------- below */
static void add_below(void) {
    E U, big, ilv, rec_levels, t, xs[8], const_motive, mvals[10], body, all[16];
    SbNode p, l0;
    uint8_t nx, j, n = 0;
    reload();
    sb_rd(rec.lps, &l0);
    U = l0.a; big = big_of(U);
    ilv = l0.b;
    rec_levels = mk_lcons(lv_succ(big), ilv);
    open_rec(rec.lps);
    t = inst_lparams(rec.type, rec.lps, rec_levels);
    for (j = 0; j < rec.nparams; j++) { t = tc_whnf(t); sb_rd(t, &p); t = inst1(p.b, ps[j]); }
    t = tc_whnf(t); sb_rd(t, &p);
    nx = tele(p.a, xs, 8, 0);
    const_motive = mk_lam_fv(nx, xs, mk_sort(big));
    t = inst1(p.b, const_motive);
    for (j = 0; j < ind.nctors; j++) {
        E bs[14], concl, rf[8], acc;
        Decl c;
        uint8_t nb, k, nrf = 0, nih;
        t = tc_whnf(t); sb_rd(t, &p);
        nb = tele(p.a, bs, 14, &concl);
        env_find(env_ctor_name(&ind, j), &c);
        for (k = 0; k < c.nfields; k++) if (is_rec_field(bs[k]) && nrf < 8) rf[nrf++] = bs[k];
        nih = nb - c.nfields;
        if (nrf != nih) sb_fail("reflexive inductive types are not supported for recursion");
        acc = c1(N_PUnit, big);
        for (k = nrf; k-- > 0;) {
            E fty = tc_whnf(lctx_type(rf[k])), fargs[8], comp;
            uint8_t nfa = app_args(fty, fargs, 8);
            comp = app2(c2(N_PProd, U, big), mk_app(apps_n(ms1, nfa - ind.nparams, fargs + ind.nparams), rf[k]), bs[c.nfields + k]);
            acc = app2(c2(N_PProd, big, big), comp, acc);
        }
        mvals[j] = mk_lam_fv(nb, bs, acc);
        t = inst1(p.b, mvals[j]);
    }
    body = apps_n(mk_const(rec.name, rec_levels), rec.nparams, ps);
    body = mk_app(body, const_motive);
    body = apps_n(body, ind.nctors, mvals);
    body = apps_n(body, rec.nindices, idx);
    body = mk_app(body, maj);
    for (j = 0; j < rec.nparams; j++) { lctx_set_binfo(ps[j], BI_IMPLICIT); all[n++] = ps[j]; }
    all[n++] = ms1;
    for (j = 0; j < rec.nindices; j++) all[n++] = idx[j];
    all[n++] = maj;
    add_def("below", rec.lps, mk_pi_fv(n, all, mk_sort(big)), mk_lam_fv(n, all, body));
}

/* ---------------------------------------------------------------- brecOn */
#define below_c (SBS->v.below_c)
static E below_app(uint8_t na, const E *args) {
    return apps_n(mk_app(apps_n(below_c, rec.nparams, ps), ms1), na, args);
}
static void add_brec_on(void) {
    E U, big, ilv, rec_levels, t, xs[6], Ft, F, ys[6], motive2, mvals[10], body, all[18];
    SbNode p, l0;
    uint8_t nx, ny, j, n = 0;
    reload();
    sb_rd(rec.lps, &l0);
    U = l0.a; big = big_of(U); ilv = l0.b;
    open_rec(rec.lps);
    below_c = mk_const(nm("below"), mk_lcons(U, ilv));
    nx = tele(lctx_type(ms1), xs, 5, 0);
    Ft = mk_pi_fv(nx, xs, mk_bind(T_PI, BI_DEFAULT, name_intern("f"), below_app(nx, xs), lift(apps_n(ms1, nx, xs), 1, 0)));
    F = lctx_add(name_intern("F"), Ft, NONE, BI_DEFAULT);
    rec_levels = mk_lcons(big, ilv);
    ny = tele(lctx_type(ms1), ys, 5, 0);
    motive2 = mk_lam_fv(ny, ys, app2(c2(N_PProd, U, big), apps_n(ms1, ny, ys), below_app(ny, ys)));
    t = inst_lparams(rec.type, rec.lps, rec_levels);
    for (j = 0; j < rec.nparams; j++) { t = tc_whnf(t); sb_rd(t, &p); t = inst1(p.b, ps[j]); }
    t = tc_whnf(t); sb_rd(t, &p);
    t = inst1(p.b, motive2);
    for (j = 0; j < ind.nctors; j++) {
        E bs[14], concl, rf[8], b, capp, cty, cargs[10], pair, mc, bc;
        Decl c;
        uint8_t nb, k, nrf = 0, nca;
        t = tc_whnf(t); sb_rd(t, &p);
        nb = tele(p.a, bs, 14, &concl);
        env_find(env_ctor_name(&ind, j), &c);
        for (k = 0; k < c.nfields; k++) if (is_rec_field(bs[k]) && nrf < 8) rf[nrf++] = bs[k];
        b = c1(N_PUnit_unit, big);
        for (k = nrf; k-- > 0;) {
            E fty = tc_whnf(lctx_type(rf[k])), fargs[8], comp_t, rest_t, fi[8];
            uint8_t nfa = app_args(fty, fargs, 8), m;
            for (m = 0; m < nfa - ind.nparams; m++) fi[m] = fargs[ind.nparams + m];
            fi[m] = rf[k];
            comp_t = app2(c2(N_PProd, U, big), apps_n(ms1, m + 1, fi), below_app(m + 1, fi));
            rest_t = tc_infer(b, 1);
            b = app2(app2(c2(N_PProd_mk, big, big), comp_t, rest_t), bs[c.nfields + k], b);
        }
        capp = apps_n(apps_n(mk_const(c.name, ilv), rec.nparams, ps), c.nfields, bs);
        cty = tc_whnf(tc_infer(capp, 1));
        nca = app_args(cty, cargs, 9);
        {
            uint8_t ni = nca - ind.nparams, m;
            E ci[8];
            for (m = 0; m < ni; m++) ci[m] = cargs[ind.nparams + m];
            ci[ni] = capp;
            mc = apps_n(ms1, ni + 1, ci);
            bc = below_app(ni + 1, ci);
            pair = app2(app2(c2(N_PProd_mk, U, big), mc, bc), mk_app(apps_n(F, ni + 1, ci), b), b);
        }
        mvals[j] = mk_lam_fv(nb, bs, pair);
        t = inst1(p.b, mvals[j]);
    }
    body = apps_n(mk_const(rec.name, rec_levels), rec.nparams, ps);
    body = mk_app(body, motive2);
    body = apps_n(body, ind.nctors, mvals);
    body = apps_n(body, rec.nindices, idx);
    body = mk_app(body, maj);
    body = mk_proj(N_PProd, 0, body);
    for (j = 0; j < rec.nparams; j++) { lctx_set_binfo(ps[j], BI_IMPLICIT); all[n++] = ps[j]; }
    lctx_set_binfo(ms1, BI_IMPLICIT);
    all[n++] = ms1;
    for (j = 0; j < rec.nindices; j++) all[n++] = idx[j];
    all[n++] = maj;
    all[n++] = F;
    {
        E ty = mk_app(apps_n(ms1, rec.nindices, idx), maj);
        add_def("brecOn", rec.lps, mk_pi_fv(n, all, ty), mk_lam_fv(n, all, body));
    }
}

/* ---------------------------------------------------------------- noConfusion */
#define nc_ps (SBS->v.nc_ps)
#define nc_P (SBS->v.nc_P)
#define nc_x (SBS->v.nc_x)
#define nc_y (SBS->v.nc_y)
#define nc_It (SBS->v.nc_It)
#define nc_V (SBS->v.nc_V)
#define nc_ilv (SBS->v.nc_ilv)
#define nc_lps (SBS->v.nc_lps)
#define nc_Isort (SBS->v.nc_Isort)
#define nc_np (SBS->v.nc_np)
static E eq_of(E a, E b) {
    E ty = tc_infer(a, 1), s = tc_whnf(tc_infer(ty, 1));
    SbNode n;
    sb_rd(s, &n);
    return app2(mk_app(c1(N_Eq, n.a), ty), a, b);
}
static void nc_setup(void) {
    E t;
    SbNode p;
    uint8_t j;
    char vn[6];
    uint16_t v;
    reload();
    /* a fresh universe name v (v_1, ...) */
    vn[0] = 'v'; vn[1] = 0;
    for (j = 1;; j++) {
        E l = ind.lps; uint8_t clash = 0;
        v = name_intern_w(vn);
        while (l != NIL) { SbNode c, q; sb_rd(l, &c); sb_rd(c.a, &q); if (q.a == v) clash = 1; l = c.b; }
        if (!clash) break;
        vn[1] = '_'; vn[2] = '0' + j; vn[3] = 0;
    }
    nc_V = lv_param(v);
    nc_ilv = ind.lps;
    nc_lps = mk_lcons(nc_V, ind.lps);
    t = ind.type;
    nc_np = ind.nparams;
    for (j = 0; j < nc_np; j++) {
        t = tc_whnf(t); sb_rd(t, &p);
        nc_ps[j] = lctx_add(p.c, p.a, NONE, BI_IMPLICIT);
        t = inst1(p.b, nc_ps[j]);
    }
    t = tc_whnf(t); sb_rd(t, &p);
    nc_Isort = p.a;
    nc_It = apps_n(mk_const(ind_name, nc_ilv), nc_np, nc_ps);
    nc_P = lctx_add(name_intern("P"), mk_sort(nc_V), NONE, BI_DEFAULT);
    nc_x = lctx_add(name_intern("x"), nc_It, NONE, BI_DEFAULT);
    nc_y = lctx_add(name_intern("y"), nc_It, NONE, BI_DEFAULT);
}
/* constructor fields (non-dependent), 0xFF if dependent */
static uint8_t fields_of(uint8_t ci, const char *tag, E *fs) {
    Decl c;
    E ct;
    SbNode p;
    uint8_t j;
    env_find(env_ctor_name(&ind, ci), &c);
    ct = inst_lparams(c.type, c.lps, nc_ilv);
    for (j = 0; j < nc_np; j++) { ct = tc_whnf(ct); sb_rd(ct, &p); ct = inst1(p.b, nc_ps[j]); }
    for (j = 0; j < c.nfields; j++) {
        char buf[40];
        ct = tc_whnf(ct); sb_rd(ct, &p);
        if (has_loose_bvar(p.b, 0)) return 0xFF;
        name_str(p.c, buf, 32); strcat(buf, tag);
        fs[j] = lctx_add(name_intern_w(buf), p.a, NONE, BI_DEFAULT);
        ct = inst1(p.b, fs[j]);
    }
    return c.nfields;
}
static E cases_c(E lvl) { return mk_const(nm_join_s(ind_name, "casesOn", 0), mk_lcons(lvl, nc_ilv)); }
static E const_sortV(void) { return mk_bind(T_LAM, BI_DEFAULT, name_intern("_"), nc_It, mk_sort(nc_V)); }
static uint8_t add_no_confusion_type(void) {
    E minors_x[10], val, ty, all[12];
    uint8_t ci, j, n = 0;
    nc_setup();
    for (ci = 0; ci < ind.nctors; ci++) {
        E fx[8], minors_y[10], inner;
        uint8_t nfx = fields_of(ci, "_1", fx), c2i;
        if (nfx == 0xFF) return 0;
        for (c2i = 0; c2i < ind.nctors; c2i++) {
            E fy[8], body;
            uint8_t nfy = fields_of(c2i, "_2", fy), k;
            if (nfy == 0xFF) return 0;
            if (c2i == ci) {
                E hyp = nc_P;
                for (k = nfx; k-- > 0;) hyp = mk_bind(T_PI, BI_DEFAULT, name_intern("h"), eq_of(fx[k], fy[k]), lift(hyp, 1, 0));
                body = mk_bind(T_PI, BI_DEFAULT, name_intern("k"), hyp, lift(nc_P, 1, 0));
            } else body = nc_P;
            minors_y[c2i] = mk_lam_fv(nfy, fy, body);
        }
        inner = mk_app(mk_app(apps_n(cases_c(lv_succ(nc_V)), nc_np, nc_ps), const_sortV()), nc_y);
        inner = apps_n(inner, ind.nctors, minors_y);
        minors_x[ci] = mk_lam_fv(nfx, fx, inner);
    }
    val = mk_app(mk_app(apps_n(cases_c(lv_succ(nc_V)), nc_np, nc_ps), const_sortV()), nc_x);
    val = apps_n(val, ind.nctors, minors_x);
    for (j = 0; j < nc_np; j++) all[n++] = nc_ps[j];
    all[n++] = nc_P; all[n++] = nc_x; all[n++] = nc_y;
    ty = mk_sort(nc_V);
    add_def("noConfusionType", nc_lps, mk_pi_fv(n, all, ty), mk_lam_fv(n, all, val));
    return 1;
}
static E nct(E a, E b) {
    E e = apps_n(mk_const(nm_join_s(ind_name, "noConfusionType", 0), mk_lcons(nc_V, nc_ilv)), nc_np, nc_ps);
    return app2(mk_app(e, nc_P), a, b);
}
static void add_no_confusion(void) {
    E h, xx, diag_minors[10], diag, yy, hh, motive, val, all[12], yyhh[2];
    uint8_t ci, j, n = 0;
    nc_setup();
    h = lctx_add(name_intern("h"), eq_of(nc_x, nc_y), NONE, BI_DEFAULT);
    xx = lctx_add(name_intern("x"), nc_It, NONE, BI_DEFAULT);
    for (ci = 0; ci < ind.nctors; ci++) {
        E fs[8], hyp = nc_P, k, refls[8];
        uint8_t nf = fields_of(ci, "", fs), m;
        for (m = nf; m-- > 0;) hyp = mk_bind(T_PI, BI_DEFAULT, name_intern("h"), eq_of(fs[m], fs[m]), lift(hyp, 1, 0));
        k = lctx_add(name_intern("k"), hyp, NONE, BI_DEFAULT);
        for (m = 0; m < nf; m++) {
            E ty = tc_infer(fs[m], 1), s = tc_whnf(tc_infer(ty, 1));
            SbNode sn; sb_rd(s, &sn);
            refls[m] = mk_app(mk_app(c1(N_Eq_refl, sn.a), ty), fs[m]);
        }
        diag_minors[ci] = mk_lam_fv(nf, fs, mk_lam_fv(1, &k, apps_n(k, nf, refls)));
    }
    diag = mk_app(mk_app(apps_n(cases_c(nc_V), nc_np, nc_ps), mk_lam_fv(1, &xx, nct(xx, xx))), nc_x);
    diag = apps_n(diag, ind.nctors, diag_minors);
    yy = lctx_add(name_intern("y"), nc_It, NONE, BI_DEFAULT);
    hh = lctx_add(name_intern("h"), eq_of(nc_x, yy), NONE, BI_DEFAULT);
    yyhh[0] = yy; yyhh[1] = hh;
    motive = mk_lam_fv(2, yyhh, nct(nc_x, yy));
    val = app2(c2(N_Eq_rec, nc_V, nc_Isort), nc_It, nc_x);
    val = app2(app2(val, motive, diag), nc_y, h);
    lctx_set_binfo(nc_P, BI_IMPLICIT); lctx_set_binfo(nc_x, BI_IMPLICIT); lctx_set_binfo(nc_y, BI_IMPLICIT);
    for (j = 0; j < nc_np; j++) all[n++] = nc_ps[j];
    all[n++] = nc_P; all[n++] = nc_x; all[n++] = nc_y; all[n++] = h;
    add_def("noConfusion", nc_lps, mk_pi_fv(n, all, nct(nc_x, nc_y)), mk_lam_fv(n, all, val));
}

static void warn(const char *what) {
    out_begin(MSG_WARN, SS.cmd_pos);
    out_str("no "); out_str(what); out_str(" for "); out_name(ind_name); out_str(": "); out_str(sb_errmsg);
    out_end();
}
void aux_add_defs(uint16_t iname) BANKED {
    volatile uint8_t large, ok;
    ind_name = iname;
    tc_meta = 0;
    reload();
    if (rec.nmotives != 1) return;
    large = rec.nlp == ind.nlp + 1;
    SB_CATCH_BEGIN add_cases_on(); ok = 1; SB_CATCH_ELSE ok = 0; SB_CATCH_END
    if (!ok) { warn("casesOn"); return; }
    reload();
    if (large && ind.nnested == 0) {
        SB_CATCH_BEGIN add_below(); add_brec_on(); ok = 1; SB_CATCH_ELSE ok = 0; SB_CATCH_END
        if (!ok) warn("brecOn");
    }
    reload();
    if (!ind.nindices && large) {
        SB_CATCH_BEGIN if (add_no_confusion_type()) add_no_confusion(); ok = 1; SB_CATCH_ELSE ok = 0; SB_CATCH_END
        if (!ok) warn("noConfusion");
    }
}
