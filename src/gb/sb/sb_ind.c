#pragma bank 26
/* Inductive types in the C kernel (port of src/reference/sandbox/inductive.py for one type: parameters,
   indices, universe checks, strict positivity, elimination level, K, recursor and rules). */
#include <string.h>
#include "sb.h"
#include "sbenv.h"
#include "sbstatic.h"

void sb_rec_begin(uint16_t name, uint8_t kind, E lps, E type, E value, uint16_t height) BANKED;
void sb_rec_w8(uint8_t v) BANKED;
void sb_rec_w16(uint16_t v) BANKED;
void sb_rec_end(void) BANKED;
uint16_t sb_rec_mark(void) BANKED;
void sb_rec_rollback(uint16_t m) BANKED;
void sb_rec_patch16(uint16_t decl_index, uint16_t field_off, uint16_t v) BANKED;

#define MAXP 8
#define MAXC S_MAXC
#define MAXF S_MAXF
volatile uint8_t sb_dbg;
#define I_name (SBS->u.ind.I_name)
#define c_names (SBS->u.ind.c_names)
static E ty, lps, levels;
#define c_types (SBS->u.ind.c_types)
static uint8_t np, nidx, nc, is_rec, impred, not_zero, elim_zero, kflag;
static E result_level;
#define params (SBS->u.ind.params)

static E ind_const(void) { return mk_const(I_name, levels); }

static uint8_t occurs_I(E e) {
    SbNode n;
    for (;;) {
        sb_rd(e, &n);
        switch (TAG(n)) {
        case T_CONST: return n.a == I_name;
        case T_APP: case T_LAM: case T_PI: if (occurs_I(n.a)) return 1; e = n.b; continue;
        case T_LET: { SbNode lb; if (occurs_I(n.a) || occurs_I(n.b)) return 1; sb_rd(n.c, &lb); e = lb.a; continue; }
        case T_PROJ: e = n.c; continue;
        default: return 0;
        }
    }
}
/* t = I params idx with our params exactly and no occurrence in the indices */
static uint8_t valid_ind_app(E t) {
    E args[MAXP + 8];
    SbNode f;
    uint8_t na, i;
    sb_rd(app_fn(t), &f);
    if (TAG(f) != T_CONST || f.a != I_name) return 0;
    na = app_args(t, args, MAXP + 8);
    if (na != np + nidx) return 0;
    for (i = 0; i < np; i++) if (args[i] != params[i]) return 0;
    for (i = np; i < na; i++) if (occurs_I(args[i])) return 0;
    return 1;
}
static void check_positivity(E t) {
    SbNode n;
    t = tc_whnf(t);
    if (!occurs_I(t)) return;
    sb_rd(t, &n);
    if (TAG(n) == T_PI) {
        if (occurs_I(n.a)) sb_fail("non positive occurrence of the type being declared");
        check_positivity(inst1(n.b, lctx_add(n.c, n.a, NONE, BINFO(n))));
        return;
    }
    if (!valid_ind_app(t)) sb_fail("non valid occurrence of the type being declared");
}
/* is the (whnf) field type ∀ xs, I ...  */
static uint8_t rec_field(E t, E *xs, uint8_t *nx, E *res) {
    SbNode n;
    *nx = 0;
    for (;;) {
        t = tc_whnf(t);
        sb_rd(t, &n);
        if (TAG(n) != T_PI || *nx >= 2) break;
        xs[*nx] = lctx_add(n.c, n.a, NONE, BINFO(n));
        t = inst1(n.b, xs[(*nx)++]);
    }
    *res = t;
    return valid_ind_app(t);
}

static void check_type(void) {
    SbNode n;
    E t = ty, s;
    uint8_t i = 0;
    tc_ensure_sort(tc_infer(ty, 0));
    for (;;) {
        t = tc_whnf(t);
        sb_rd(t, &n);
        if (TAG(n) != T_PI) break;
        {
            E fv = lctx_add(n.c, n.a, NONE, i < np ? BI_IMPLICIT : BINFO(n));
            if (i < np) { if (i >= MAXP) sb_fail("too many parameters"); params[i] = fv; }
            t = inst1(n.b, fv);
        }
        i++;
    }
    if (i < np) sb_fail("number of parameters mismatch");
    if (TAG(n) != T_SORT) sb_fail("resultant type is not a sort");
    nidx = i - np;
    result_level = n.a;
    not_zero = lv_geq(result_level, lv_succ(lv_zero()));
    impred = lv_is_zero(result_level);
    (void)s;
}

/* walk a constructor type: params (must match), then fields; returns the result type */
static E ctor_fields(E ct, E *fields, uint8_t *nf, uint8_t check) {
    SbNode n;
    uint8_t k = 0;
    *nf = 0;
    for (;;) {
        ct = tc_whnf(ct);
        sb_rd(ct, &n);
        if (TAG(n) != T_PI) break;
        if (k < np) {
            if (check && !tc_is_def_eq(n.a, lctx_type(params[k]))) sb_fail("constructor does not match the parameters");
            ct = inst1(n.b, params[k]);
        } else {
            E f;
            if (check) {
                E s = tc_ensure_sort(tc_infer(n.a, 0));
                SbNode sn; sb_rd(s, &sn);
                if (!(impred || lv_geq(result_level, sn.a))) sb_fail("constructor field universe too big");
                check_positivity(n.a);
            }
            if (*nf >= MAXF) sb_fail("too many constructor fields");
            f = lctx_add(n.c, n.a, NONE, BINFO(n));
            fields[(*nf)++] = f;
            ct = inst1(n.b, f);
        }
        k++;
    }
    if (k < np) sb_fail("constructor has too few parameters");
    return ct;
}

static uint8_t compute_elim_zero(void) {
    E fields[MAXF], res, rargs[MAXP + 8];
    uint8_t nf, i, j, nr;
    if (not_zero) return 0;
    if (nc == 0) return 0;
    if (nc > 1) return 1;
    res = ctor_fields(c_types[0], fields, &nf, 0);
    nr = app_args(res, rargs, MAXP + 8);
    for (i = 0; i < nf; i++) {
        uint8_t in_idx = 0;
        if (tc_is_prop(lctx_type(fields[i]))) continue;
        for (j = np; j < nr; j++) if (rargs[j] == fields[i]) in_idx = 1;
        if (!in_idx) return 1;
    }
    return 0;
}

/* write the inductive, constructor and recursor records */
void sb_add_inductive(uint16_t name, E lparams, uint8_t nparams, E type,
                      uint8_t nctors, const uint16_t *cnames, const E *ctypes) BANKED {
    uint16_t mark = sb_rec_mark(), rec_name;
    uint8_t i, j;
    Decl d;
    E motive, minors[MAXC], idx[8], major, rec_t, rec_lps, rec_levels, univ;
    char buf[48];
    sb_dbg = 1;
    I_name = name; np = nparams; nc = nctors;
    if (nc > MAXC) sb_fail("too many constructors");
    {   /* make the given terms permanent first (later compactions must not move them) */
        E roots[MAXC + 2];
        roots[0] = type; roots[1] = lparams;
        for (i = 0; i < nc; i++) roots[2 + i] = ctypes[i];
        sb_keep(nc + 2, roots);
        ty = roots[0]; lps = roots[1];
        for (i = 0; i < nc; i++) { c_names[i] = cnames[i]; c_types[i] = roots[2 + i]; }
        type = ty; ctypes = c_types;
    }
    {   /* levels = params as levels */
        E acc = NIL, l = lps, tmp[8]; uint8_t k = 0; SbNode c;
        while (l != NIL && k < 8) { sb_rd(l, &c); tmp[k++] = c.a; l = c.b; }
        while (k-- > 0) acc = mk_lcons(tmp[k], acc);
        levels = acc;
    }
    sb_dbg = 2;
    tc_lparams = lps;
    if (env_find(name, &d)) sb_fail("already declared");
    for (i = 0; i < nc; i++) {
        if (env_find(cnames[i], &d)) sb_fail("constructor already declared");
        for (j = 0; j < i; j++) if (cnames[i] == cnames[j]) sb_fail("two constructors have the same name");
    }
    sb_dbg = 3;
    check_type();
    /* recursive? (an occurrence in some field) */
    is_rec = 0;
    for (i = 0; i < nc; i++) {
        SbNode n; E t = ctypes[i]; uint8_t k = 0;
        for (;;) { sb_rd(t, &n); if (TAG(n) != T_PI) break; if (k >= np && occurs_I(n.a)) is_rec = 1; t = n.b; k++; }
    }
    sb_dbg = 4;
    /* declare the type so constructor types can refer to it */
    sb_rec_begin(name, K_INDUCT, lps, type, NONE, 0);
    sb_rec_w8(np); sb_rec_w8(nidx); sb_rec_w8(is_rec); sb_rec_w8(0); sb_rec_w8(1); sb_rec_w16(name);
    sb_rec_w8(nc);
    for (i = 0; i < nc; i++) sb_rec_w16(cnames[i]);
    sb_rec_end();
    sb_dbg = 5;
    /* constructors */
    for (i = 0; i < nc; i++) {
        E fields[MAXF], res;
        uint8_t nf;
        SbNode ctn; sb_rd(ctypes[i], &ctn);
        if (LBR(ctn) || HASFV(ctn)) sb_fail("constructor type has free variables");
        tc_ensure_sort(tc_infer(ctypes[i], 0));
        res = ctor_fields(ctypes[i], fields, &nf, 1);
        if (!valid_ind_app(res)) sb_fail("invalid constructor result type");
        sb_rec_begin(cnames[i], K_CTOR, lps, ctypes[i], NONE, 0);
        sb_rec_w16(name); sb_rec_w8(i); sb_rec_w8(np); sb_rec_w8(nf);
        sb_rec_end();
    }
    sb_dbg = 6;
    /* elimination level and K */
    elim_zero = compute_elim_zero();
    kflag = 0;
    if (impred && nc == 1) {
        E fields[MAXF]; uint8_t nf;
        ctor_fields(ctypes[0], fields, &nf, 0);
        kflag = nf == 0;
    }
    if (elim_zero) { univ = lv_zero(); rec_lps = lps; rec_levels = levels; }
    else {
        uint16_t u = name_intern("u"); E l = lps; SbNode c;
        uint8_t clash = 0;
        while (l != NIL) { SbNode p; sb_rd(l, &c); sb_rd(c.a, &p); if (p.a == u) clash = 1; l = c.b; }
        if (clash) u = name_intern("u_1");
        univ = lv_param(u);
        rec_lps = mk_lcons(univ, lps);
        rec_levels = mk_lcons(univ, levels);
    }
    sb_dbg = 7;
    /* motive : ∀ idx, I params idx → Sort univ */
    {
        E t = type; SbNode n; uint8_t k = 0;
        for (i = 0; i < np; i++) { t = tc_whnf(t); sb_rd(t, &n); t = inst1(n.b, params[i]); }
        for (;;) {
            t = tc_whnf(t); sb_rd(t, &n);
            if (TAG(n) != T_PI) break;
            idx[k] = lctx_add(n.c, n.a, NONE, BI_IMPLICIT);
            t = inst1(n.b, idx[k++]);
        }
        major = lctx_add(name_intern("t"), apps(apps(ind_const(), np, params), k, idx), NONE, BI_DEFAULT);
        {
            E mfv[9]; for (j = 0; j < k; j++) mfv[j] = idx[j]; mfv[k] = major;
            motive = lctx_add(name_intern("motive"), mk_pi_fv(k + 1, mfv, mk_sort(univ)), NONE, BI_IMPLICIT);
        }
    }
    sb_dbg = 8;
    /* minor premises */
    {
#define fields_of (SBS->u.ind.fields_of)
#define ihs_of (SBS->u.ind.ihs_of)
#define nf_of (SBS->u.ind.nf_of)
#define nih_of (SBS->u.ind.nih_of)
#define rec_ix (SBS->u.ind.rec_ix)
#define rec_xs (SBS->u.ind.rec_xs)
#define rec_nx (SBS->u.ind.rec_nx)
#define rec_res (SBS->u.ind.rec_res)
        for (i = 0; i < nc; i++) {
            E res, ra[MAXP + 8], all[2 * MAXF], c_app;
            uint8_t nf, nra, nih = 0, f;
            res = ctor_fields(ctypes[i], fields_of[i], &nf, 0);
            nf_of[i] = nf;
            nra = app_args(res, ra, MAXP + 8);
            for (f = 0; f < nf; f++) {
                E xs[2], r; uint8_t nx;
                if (!rec_field(lctx_type(fields_of[i][f]), xs, &nx, &r)) continue;
                {
                    E rargs[MAXP + 8]; uint8_t nr = app_args(r, rargs, MAXP + 8), q;
                    E ih_t = mk_pi_fv(nx, xs, mk_app(apps(motive, nr - np, rargs + np), apps(fields_of[i][f], nx, xs)));
                    name_str(lctx_name(fields_of[i][f]), buf, 40); strcat(buf, "_ih");
                    ihs_of[i][nih] = lctx_add(name_intern(buf), ih_t, NONE, BI_DEFAULT);
                    rec_ix[i][nih] = f;
                    for (q = 0; q < nx; q++) rec_xs[i][nih][q] = xs[q];
                    rec_nx[i][nih] = nx; rec_res[i][nih] = r;
                    nih++;
                }
            }
            nih_of[i] = nih;
            c_app = apps(apps(mk_const(cnames[i], levels), np, params), nf, fields_of[i]);
            for (f = 0; f < nf; f++) all[f] = fields_of[i][f];
            for (f = 0; f < nih; f++) all[nf + f] = ihs_of[i][f];
            {
                E concl = mk_app(apps(motive, nra - np, ra + np), c_app);
                name_str(cnames[i], buf, 48);
                {
                    uint8_t q, last = 0;
                    for (q = 0; buf[q]; q++) if (buf[q] == '.') last = q + 1;
                    minors[i] = lctx_add(name_intern(buf + last), mk_pi_fv(nf + nih, all, concl), NONE, BI_DEFAULT);
                }
            }
        }
    sb_dbg = 9;
        /* recursor type */
        {
            E bs[MAXP + 1 + MAXC + 9]; uint8_t nb = 0, k;
            for (k = 0; k < np; k++) bs[nb++] = params[k];
            bs[nb++] = motive;
            for (k = 0; k < nc; k++) bs[nb++] = minors[k];
            for (k = 0; k < nidx; k++) bs[nb++] = idx[k];
            bs[nb++] = major;
            rec_t = mk_pi_fv(nb, bs, mk_app(apps(motive, nidx, idx), major));
        }
        name_str(name, buf, 40); strcat(buf, ".rec");
        rec_name = name_intern(buf);
        {
            E rhs[MAXC];
            E rec_c = mk_const(rec_name, rec_levels);
            for (i = 0; i < nc; i++) {
                E vals[MAXF], lamb[MAXP + 1 + MAXC + MAXF];
                uint8_t f, nb = 0, k;
                for (f = 0; f < nih_of[i]; f++) {
                    E rargs[MAXP + 8]; uint8_t nr = app_args(rec_res[i][f], rargs, MAXP + 8);
                    E v = apps(apps(apps(rec_c, np, params), 1, &motive), nc, minors);
                    v = apps(v, nr - np, rargs + np);
                    v = mk_app(v, apps(fields_of[i][rec_ix[i][f]], rec_nx[i][f], rec_xs[i][f]));
                    vals[f] = mk_lam_fv(rec_nx[i][f], rec_xs[i][f], v);
                }
                for (k = 0; k < np; k++) lamb[nb++] = params[k];
                lamb[nb++] = motive;
                for (k = 0; k < nc; k++) lamb[nb++] = minors[k];
                for (k = 0; k < nf_of[i]; k++) lamb[nb++] = fields_of[i][k];
                rhs[i] = mk_lam_fv(nb, lamb, apps(apps(minors[i], nf_of[i], fields_of[i]), nih_of[i], vals));
            }
    sb_dbg = 10;
            /* sanity: the recursor type is well formed */
            tc_lparams = rec_lps;
            tc_ensure_sort(tc_infer(rec_t, 0));
            {
                E roots[MAXC + 2];
                roots[0] = rec_t; roots[1] = rec_lps;
                for (i = 0; i < nc; i++) roots[2 + i] = rhs[i];
                sb_dbg = 11;
                sb_keep(nc + 2, roots);
                sb_dbg = 12;
                rec_t = roots[0]; rec_lps = roots[1];
                for (i = 0; i < nc; i++) rhs[i] = roots[2 + i];
            }
            sb_rec_begin(rec_name, K_REC, rec_lps, rec_t, NONE, 0);
            sb_rec_w8(np); sb_rec_w8(nidx); sb_rec_w8(1); sb_rec_w8(nc); sb_rec_w8(kflag);
            sb_rec_w16(name); sb_rec_w8(nc);
            for (i = 0; i < nc; i++) { sb_rec_w16(cnames[i]); sb_rec_w8(nf_of[i]); sb_rec_w16(rhs[i]); }
            sb_rec_end();
            sb_dbg = 13;
        }
    }
    (void)mark;
}
