#pragma bank 24
/* Sandbox type checker: inference, weak head normal form, definitional equality
   (port of src/reference/sandbox/kernel.py TypeChecker). */
#include <string.h>
#include "sb.h"
#include "sbenv.h"
#include "sbstatic.h"

E tc_lparams = NIL;
uint8_t tc_meta;      /* elaboration: definitional equality is unification, mvars have types */

/* ---------------------------------------------------------------- caches (bank 0, after lctx) */
#define CACHE_ADDR 0xB800
#define NC 128
typedef struct { E k, v; } CEnt;
static CEnt *cache(uint8_t which, E key) {
    sb_ram_bank(0);
    return (CEnt *)CACHE_ADDR + which * NC + ((key * 13u) & (NC - 1));
}
void tc_clear_caches(void) BANKED { sb_ram_bank(0); memset((void *)CACHE_ADDR, 0, 3 * NC * sizeof(CEnt)); }
#define C_WHNF 0
#define C_INFER 1
#define C_EQ 2

/* ---------------------------------------------------------------- helpers */
static E sort_of_level(E l) { return mk_sort(l); }
static E name_const(uint16_t n) { return mk_const(n, NIL); }

static uint8_t is_lit(E e, uint16_t *v) {
    SbNode n; sb_rd(e, &n);
    if (TAG(n) == T_LIT && SMALL(n)) { *v = n.a; return 1; }
    return 0;
}
static uint8_t is_natlit(E e) { return sb_tag(e) == T_LIT; }
static E lit_to_ctor(E l) {
    SbNode n;
    sb_rd(l, &n);
    if (SMALL(n)) {
        if (n.a == 0) return name_const(sb_natzero_name);
        return mk_app(name_const(sb_natsucc_name), mk_lit_small(n.a - 1));
    }
    return mk_app(name_const(sb_natsucc_name), big_op(16, l, NONE));
}
static E lit_pred(E l) { SbNode n; sb_rd(l, &n); return SMALL(n) ? mk_lit_small(n.a - 1) : big_op(16, l, NONE); }

/* ---------------------------------------------------------------- inference */
static E infer_const(SbNode *n, uint8_t io) {
    Decl d;
    if (!env_find(n->a, &d)) sb_fail("unknown constant");
    {
        uint8_t k = 0; E l = n->b; SbNode c;
        while (l != NIL) { sb_rd(l, &c); l = c.b; k++; }
        if (k != d.nlp) sb_fail("incorrect number of universe levels");
    }
    (void)io;
    return inst_lparams(d.type, d.lps, n->b);
}

static E infer_app(E e, uint8_t io) {
    E args[16], ft;
    uint8_t na = app_args(e, args, 16), i, j = 0;
    if (na > 16) sb_fail("too many arguments");
    ft = tc_infer(app_fn(e), io);
    for (i = 0; i < na; i++) {
        SbNode f; sb_rd(ft, &f);
        if (TAG(f) != T_PI) {
            ft = inst(ft, i - j, args + j, 0);
            j = i;
            ft = tc_ensure_pi(ft);
            sb_rd(ft, &f);
        }
        if (!io) {
            E at = tc_infer(args[i], 0);
            E dom = inst(f.a, i - j, args + j, 0);
            if (!tc_is_def_eq(at, dom)) sb_fail("application type mismatch");
        }
        ft = f.b;
    }
    return inst(ft, na - j, args + j, 0);
}

#define MAXB 12
static E infer_binding(E e, uint8_t io, uint8_t is_pi) {
    E fvs[MAXB], us[MAXB];
    uint8_t n = 0;
    SbNode b;
    for (;;) {
        sb_rd(e, &b);
        if (TAG(b) != (is_pi ? T_PI : T_LAM) || n >= MAXB) break;
        {
            E d = inst(b.a, n, fvs, 0);
            if (is_pi || !io) {
                E s = tc_ensure_sort(tc_infer(d, io));
                SbNode sn; sb_rd(s, &sn);
                us[n] = sn.a;
            }
            fvs[n] = lctx_add(b.c, d, NONE, BINFO(b));
            n++;
        }
        e = b.b;
    }
    {
        E body = inst(e, n, fvs, 0);
        E t = tc_infer(body, io);
        if (is_pi) {
            E r; SbNode sn;
            sn.a = 0;
            t = tc_ensure_sort(t);
            sb_rd(t, &sn);
            r = sn.a;
            while (n-- > 0) r = lv_imax(us[n], r);
            return sort_of_level(r);
        }
        return mk_pi_fv(n, fvs, t);
    }
}

static E infer_let(E e, uint8_t io) {
    SbNode n, lb;
    E t, v, f, r;
    sb_rd(e, &n); sb_rd(n.c, &lb);
    t = n.a; v = n.b;
    if (!io) {
        tc_ensure_sort(tc_infer(t, 0));
        if (!tc_is_def_eq(tc_infer(v, 0), t)) sb_fail("let value type mismatch");
    }
    f = lctx_add(lb.b, t, v, BI_DEFAULT);
    r = tc_infer(inst1(lb.a, f), io);
    /* zeta: the let variable may occur in the type */
    return inst1(abstr(r, 1, &f, 0), v);
}

/* the constructor type of structure stt's head, with the parameters instantiated (no recursion) */
#define sargs (SBS->tc_b)
static E ctor_type_params(E stt, uint8_t *nfields) {
    SbNode h;
    Decl d, c;
    E ct;
    uint8_t i;
    sb_rd(app_fn(stt), &h);
    if (TAG(h) != T_CONST || !env_find(h.a, &d) || d.kind != K_INDUCT || d.nctors != 1 || d.nindices)
        sb_fail("invalid projection");
    app_args(stt, sargs, 16);
    env_find(env_ctor_name(&d, 0), &c);
    ct = inst_lparams(c.type, c.lps, h.b);
    for (i = 0; i < d.nparams; i++) {
        SbNode p; sb_rd(ct, &p);
        if (TAG(p) != T_PI) sb_fail("invalid projection");
        ct = p.b;
    }
    *nfields = c.nfields;
    return inst(ct, d.nparams, sargs, 0);
}
static E infer_proj(SbNode *pn, uint8_t io) {
    E stt = tc_whnf(tc_infer(pn->c, io)), ct;
    SbNode h;
    uint8_t i, nf;
    ct = ctor_type_params(stt, &nf);
    for (i = 0; i < pn->b; i++) {
        SbNode p; ct = tc_whnf(ct); sb_rd(ct, &p);
        if (TAG(p) != T_PI) sb_fail("invalid projection index");
        ct = inst1(p.b, mk_proj(pn->a, i, pn->c));
    }
    ct = tc_whnf(ct);
    sb_rd(ct, &h);
    if (TAG(h) != T_PI) sb_fail("invalid projection index");
    if (tc_is_prop(stt) && !tc_is_prop(h.a)) sb_fail("invalid projection: data from a proof");
    return h.a;
}

E tc_infer(E e, uint8_t io) BANKED {
    SbNode n;
    CEnt *c;
    E r = NONE;
    c = cache(C_INFER, e);
    if (c->k == (e ^ (io ? 0x4000 : 0)) && c->v) return c->v;
    sb_rd(e, &n);
    switch (TAG(n)) {
    case T_BVAR: sb_fail("unexpected bound variable"); break;
    case T_FVAR: r = lctx_type(e); break;
    case T_MVAR: if (!tc_meta) sb_fail("unexpected metavariable"); return meta_mtype(n.a);
    case T_SORT: r = mk_sort(lv_succ(n.a)); break;
    case T_CONST: r = infer_const(&n, io); break;
    case T_LIT: r = name_const(sb_nat_name); break;
    case T_APP: r = infer_app(e, io); break;
    case T_LAM: r = infer_binding(e, io, 0); break;
    case T_PI: r = infer_binding(e, io, 1); break;
    case T_LET: r = infer_let(e, io); break;
    case T_PROJ: r = infer_proj(&n, io); break;
    default: sb_fail("not a term");
    }
    if (HASMV(n)) return r;      /* types of metavariables get more instantiated over time */
    c = cache(C_INFER, e);
    c->k = e ^ (io ? 0x4000 : 0); c->v = r;
    return r;
}

E tc_ensure_sort(E t) BANKED {
    if (sb_tag(t) == T_SORT) return t;
    t = tc_whnf(t);
    if (sb_tag(t) == T_SORT) return t;
    sb_fail("type expected");
    return t;
}
E tc_ensure_pi(E t) BANKED {
    if (sb_tag(t) == T_PI) return t;
    t = tc_whnf(t);
    if (sb_tag(t) == T_PI) return t;
    sb_fail("function expected");
    return t;
}
uint8_t tc_is_prop(E t) BANKED {
    SbNode n;
    E s = tc_whnf(tc_infer(t, 1));
    sb_rd(s, &n);
    return TAG(n) == T_SORT && lv_is_zero(n.a);
}

/* ---------------------------------------------------------------- reduction */
static uint8_t delta_decl(E e, Decl *d) {
    SbNode f;
    sb_rd(app_fn(e), &f);
    if (TAG(f) != T_CONST) return 0;
    if (!env_find(f.a, d)) return 0;
    return (d->kind == K_DEFN || d->kind == K_THM) && d->value != NONE;      /* (the proofs of the library are not in ROM) */
}
#define args_a (SBS->tc_a)
#define args_b (SBS->tc_b)
static E unfold(E e) {
    E *args = args_a;
    E fn = app_fn(e);
    SbNode f; Decl d;
    uint8_t na;
    sb_rd(fn, &f);
    if (TAG(f) != T_CONST || !env_find(f.a, &d) || (d.kind != K_DEFN && d.kind != K_THM) || d.value == NONE) return NONE;
    na = app_args(e, args, 16);
    return apps(inst_lparams(d.value, d.lps, f.b), na, args);
}

static E proj_core(E c, uint16_t idx) {
    E *args = args_a;
    SbNode f; Decl d;
    uint16_t v;
    uint8_t na;
    if (is_natlit(c)) c = lit_to_ctor(c);
    sb_rd(app_fn(c), &f);
    if (TAG(f) != T_CONST || !env_find(f.a, &d) || d.kind != K_CTOR) return NONE;
    na = app_args(c, args, 16);
    if (d.nparams + idx < na) return args[d.nparams + idx];
    return NONE;
}

static uint8_t structure_like(Decl *ind) {
    return ind->kind == K_INDUCT && ind->nctors == 1 && ind->nindices == 0 && !ind->is_rec;
}
static E nth_arg(E e, uint8_t i, uint8_t na) {
    SbNode n;
    uint8_t k = na - 1 - i;
    for (;;) { sb_rd(e, &n); if (!k) return n.b; k--; e = n.a; }
}
static uint8_t spine_n(E e) { SbNode n; uint8_t k = 0; for (;;) { sb_rd(e, &n); if (TAG(n) != T_APP) return k; k++; e = n.a; } }
/* the constructor of inductive type ind applied to the parameters of type mt (non-recursive) */
static E ctor_with_params(uint16_t ind_name, E mt, uint8_t *nfields) {
    Decl ind, ctor;
    SbNode I;
    E *iargs = args_b;
    sb_rd(app_fn(mt), &I);
    env_find(ind_name, &ind);
    env_find(env_ctor_name(&ind, 0), &ctor);
    app_args(mt, iargs, 16);
    *nfields = ctor.nfields;
    return apps(mk_const(ctor.name, I.b), ind.nparams, iargs);
}
static E to_ctor_when_k(uint16_t major_ind, E major) {
    E mt = tc_whnf(tc_infer(major, 1)), c;
    SbNode I;
    uint8_t nf;
    sb_rd(app_fn(mt), &I);
    if (TAG(I) != T_CONST || I.a != major_ind) return major;
    c = ctor_with_params(I.a, mt, &nf);
    if (!tc_is_def_eq(mt, tc_infer(c, 1))) return major;
    return c;
}
static uint8_t struct_ok(uint16_t major_ind, E major) {
    Decl ind, fd;
    SbNode f;
    env_find(major_ind, &ind);
    if (!structure_like(&ind)) return 0;
    sb_rd(app_fn(major), &f);
    if (TAG(f) == T_CONST && env_find(f.a, &fd) && fd.kind == K_CTOR) return 0;
    return 1;
}
static E to_ctor_when_struct(uint16_t major_ind, E major) {
    E mt, r;
    SbNode I;
    uint8_t nf, i;
    if (!struct_ok(major_ind, major)) return major;
    mt = tc_whnf(tc_infer(major, 1));
    sb_rd(app_fn(mt), &I);
    if (TAG(I) != T_CONST || I.a != major_ind) return major;
    if (tc_is_prop(mt)) return major;
    r = ctor_with_params(major_ind, mt, &nf);
    for (i = 0; i < nf; i++) r = mk_app(r, mk_proj(major_ind, i, major));
    return r;
}
typedef struct { uint8_t idx, k, na; uint16_t major_ind; } RecInfo;
static uint8_t rec_info(E e, RecInfo *ri) {
    SbNode f;
    Decl d;
    sb_rd(app_fn(e), &f);
    if (TAG(f) != T_CONST || !env_find(f.a, &d) || d.kind != K_REC) return 0;
    ri->na = spine_n(e);
    ri->idx = d.nparams + d.nmotives + d.nminors + d.nindices;
    ri->k = d.k; ri->major_ind = d.major;
    return ri->idx < ri->na;
}
/* iota step once the major premise is a constructor application (non-recursive) */
static E rec_finish(E e, E major, uint8_t idx) {
    E *args = args_a, *margs = args_b;
    SbNode f, mf;
    Decl d;
    E rhs;
    uint8_t na, nm, nf;
    sb_rd(app_fn(e), &f);
    env_find(f.a, &d);
    sb_rd(app_fn(major), &mf);
    if (TAG(mf) != T_CONST) return NONE;
    if (!env_rule(&d, mf.a, &nf, &rhs)) return NONE;
    nm = app_args(major, margs, 16);
    if (nf > nm) return NONE;
    na = app_args(e, args, 16);
    rhs = inst_lparams(rhs, d.lps, f.b);
    rhs = apps(rhs, d.nparams + d.nmotives + d.nminors, args);
    rhs = apps(rhs, nf, margs + (nm - nf));
    return apps(rhs, na - idx - 1, args + idx + 1);
}
static E reduce_rec(E e) {
    RecInfo ri;
    E major;
    uint16_t v;
    if (!rec_info(e, &ri)) return NONE;
    major = nth_arg(e, ri.idx, ri.na);
    if (ri.k) major = to_ctor_when_k(ri.major_ind, major);
    major = tc_whnf(major);
    if (is_natlit(major)) major = lit_to_ctor(major);
    else major = to_ctor_when_struct(ri.major_ind, major);
    return rec_finish(e, major, ri.idx);
}

static uint8_t quot_kind(E e) {     /* mk position of Quot.lift / Quot.ind applications, 0 if none */
    SbNode f;
    Decl d;
    sb_rd(app_fn(e), &f);
    if (TAG(f) != T_CONST || !env_find(f.a, &d) || d.kind != K_QUOT) return 0;
    return d.qkind == 2 ? 5 : d.qkind == 3 ? 4 : 0;
}
static uint8_t is_quot_mk(E mk) {
    SbNode mf;
    Decl md;
    sb_rd(app_fn(mk), &mf);
    return TAG(mf) == T_CONST && env_find(mf.a, &md) && md.kind == K_QUOT && md.qkind == 1 && spine_n(mk) == 3;
}
static E reduce_quot(E e) {
    E *args = args_a;
    E mk;
    uint8_t na, mkpos = quot_kind(e);
    if (!mkpos) return NONE;
    na = spine_n(e);
    if (na <= mkpos || na > 12) return NONE;
    mk = tc_whnf(nth_arg(e, mkpos, na));
    if (!is_quot_mk(mk)) return NONE;
    app_args(e, args, 16);
    return apps(mk_app(args[3], nth_arg(mk, 2, 3)), na - mkpos - 1, args + mkpos + 1);
}

E tc_whnf_core(E e) BANKED {
    SbNode n;
    for (;;) {
        sb_rd(e, &n);
        switch (TAG(n)) {
        case T_FVAR: {
            E v = lctx_value(e);
            if (v == NONE) return e;
            e = v; continue;
        }
        case T_LET: {
            SbNode lb; sb_rd(n.c, &lb);
            e = inst1(lb.a, n.b); continue;
        }
        case T_PROJ: {
            E c = tc_whnf(n.c), r = proj_core(c, n.b);
            if (r == NONE) return c == n.c ? e : mk_proj(n.a, n.b, c);
            e = r; continue;
        }
        case T_APP: {
            E *args = SBS->tc_c;
            E fn = app_fn(e), f2;
            uint8_t na;
            f2 = tc_whnf_core(fn);
            if (sb_tag(f2) == T_LAM) {
                uint8_t i = 0;
                SbNode l;
                na = app_args(e, args, 16);
                for (;;) { sb_rd(f2, &l); if (TAG(l) != T_LAM || i >= na) break; f2 = l.b; i++; }
                e = apps(inst(f2, i, args, 0), na - i, args + i);
                continue;
            }
            if (f2 == fn) {
                E r = reduce_rec(e);
                if (r == NONE) r = reduce_quot(e);
                if (r == NONE) return e;
                e = r; continue;
            }
            na = app_args(e, args, 16);
            e = apps(f2, na, args);
            continue;
        }
        default: return e;
        }
    }
}

/* native arithmetic on (small) Nat literals */
static uint16_t nat_bin_op(uint16_t name);
static E reduce_nat(E e) {
    E args[3];
    SbNode f;
    uint16_t a, b;
    uint8_t na, op;
    char nm[16];
    sb_rd(app_fn(e), &f);
    if (TAG(f) != T_CONST) return NONE;
    na = app_args(e, args, 3);
    if (f.a == sb_natsucc_name && na == 1) {
        E x = tc_whnf(args[0]);
        SbNode z;
        if (is_lit(x, &a)) return a == 0xFFFF ? big_op(15, x, NONE) : mk_lit_small(a + 1);
        if (is_natlit(x)) return big_op(15, x, NONE);
        sb_rd(x, &z);
        if (TAG(z) == T_CONST && z.a == sb_natzero_name) return mk_lit_small(1);
        return NONE;
    }
    if (na != 2) return NONE;
    op = (uint8_t)nat_bin_op(f.a);
    if (!op) return NONE;
    {
        E x = tc_whnf(args[0]), y;
        SbNode z;
        uint8_t big = 0;
        sb_rd(x, &z);
        if (is_lit(x, &a)) {}
        else if (TAG(z) == T_CONST && z.a == sb_natzero_name) a = 0;
        else if (TAG(z) == T_LIT) big = 1;
        else return NONE;
        y = tc_whnf(args[1]);
        sb_rd(y, &z);
        if (is_lit(y, &b)) {}
        else if (TAG(z) == T_CONST && z.a == sb_natzero_name) b = 0;
        else if (TAG(z) == T_LIT) big = 1;
        else return NONE;
        if (big) return big_op(op, x, y);
        {
            uint32_t r;
            switch (op) {
            case 1: r = (uint32_t)a + b; break;
            case 2: r = a > b ? a - b : 0; break;
            case 3: r = (uint32_t)a * b; break;
            case 4: r = b ? a / b : 0; break;
            case 5: r = b ? a % b : a; break;
            case 6: { uint16_t p = a, q = b; while (q) { uint16_t t = p % q; p = q; q = t; } r = p; break; }
            case 7: case 8: {
                uint8_t t = op == 7 ? a == b : a <= b;
                return name_const(t ? N_Bool_true : N_Bool_false);
            }
            case 9: r = a & b; break;
            case 10: r = a | b; break;
            case 11: r = a ^ b; break;
            case 12: if (b >= 16) return big_op(op, mk_lit_small(a), mk_lit_small(b)); r = (uint32_t)a << b; break;
            case 13: r = b >= 16 ? 0 : a >> b; break;
            default: {   /* pow */
                uint16_t k;
                r = 1;
                for (k = 0; k < b && r <= 0xFFFF; k++) r *= a;
                if (r > 0xFFFF && a > 1) return big_op(op, mk_lit_small(a), mk_lit_small(b));
            }
            }
            if (r > 0xFFFF) return big_op(op, mk_lit_small(a), mk_lit_small(b));
            return mk_lit_small((uint16_t)r);
        }
    }
}
static const char *const nat_ops[] = {"Nat.add", "Nat.sub", "Nat.mul", "Nat.div", "Nat.mod", "Nat.gcd", "Nat.beq",
                                      "Nat.ble", "Nat.land", "Nat.lor", "Nat.xor", "Nat.shiftLeft", "Nat.shiftRight", "Nat.pow"};
#define nat_ids (SBS->nat_ids)
#define nat_ready (SBS->nat_ready)
static uint16_t nat_bin_op(uint16_t name) {
    uint8_t i;
    if (!nat_ready) { for (i = 0; i < 14; i++) nat_ids[i] = name_find(nat_ops[i]); nat_ready = 1; }
    for (i = 0; i < 14; i++) if (nat_ids[i] == name) {
        Decl d;
        return env_find(name, &d) ? i + 1 : 0;
    }
    return 0;
}

E tc_whnf(E e) BANKED {
    CEnt *c;
    E t = e, r;
    uint8_t tg = sb_tag(e);
    if (tg == T_SORT || tg == T_PI || tg == T_LAM || tg == T_LIT || tg == T_BVAR) return e;
    c = cache(C_WHNF, e);
    if (c->k == e && c->v) return c->v;
    for (;;) {
        E t1 = tc_whnf_core(t), u;
        r = reduce_nat(t1);
        if (r != NONE) { t = r; break; }
        u = unfold(t1);
        if (u == NONE) { t = t1; break; }
        t = u;
    }
    c = cache(C_WHNF, e);
    c->k = e; c->v = t;
    return t;
}

/* ---------------------------------------------------------------- definitional equality */
static uint8_t quick(E t, E s) {     /* 0 no, 1 yes, 2 unknown */
    SbNode a, b;
    if (t == s || expr_eq(t, s)) return 1;
    sb_rd(t, &a); sb_rd(s, &b);
    if (TAG(a) == TAG(b)) {
        if (TAG(a) == T_SORT) return lv_equiv(a.a, b.a);
        if (TAG(a) == T_LAM || TAG(a) == T_PI) {
            E fvs[MAXB]; uint8_t n = 0;
            uint8_t tg = TAG(a);
            for (;;) {
                E ta, sa;
                sb_rd(t, &a); sb_rd(s, &b);
                if (TAG(a) != tg || TAG(b) != tg || n >= MAXB) break;
                ta = inst(a.a, n, fvs, 0); sa = inst(b.a, n, fvs, 0);
                if (!tc_is_def_eq(ta, sa)) return 0;
                fvs[n] = lctx_add(a.c, ta, NONE, BINFO(a));
                n++;
                t = a.b; s = b.b;
            }
            return tc_is_def_eq(inst(t, n, fvs, 0), inst(s, n, fvs, 0));
        }
        if (TAG(a) == T_LIT) return expr_eq(t, s);
    }
    return 2;
}

static uint8_t nat_succ_eq(E t, E s) {   /* 0 no, 1 yes, 2 not applicable */
    uint16_t v;
    SbNode a, b;
    E pt = NONE, ps = NONE;
    uint8_t tl, sl;
    sb_rd(t, &a); sb_rd(s, &b);
    tl = TAG(a) == T_LIT; sl = TAG(b) == T_LIT;
    if (!tl && !sl) return 2;
    /* zero */
    {
        uint8_t tz = (tl && SMALL(a) && a.a == 0) || (TAG(a) == T_CONST && a.a == sb_natzero_name);
        uint8_t sz = (sl && SMALL(b) && b.a == 0) || (TAG(b) == T_CONST && b.a == sb_natzero_name);
        if (tz && sz) return 1;
    }
    if (tl && !(is_lit(t, &v) && !v)) pt = lit_pred(t);
    else if (TAG(a) == T_APP) { SbNode h; sb_rd(a.a, &h); if (TAG(h) == T_CONST && h.a == sb_natsucc_name) pt = a.b; }
    if (sl && !(is_lit(s, &v) && !v)) ps = lit_pred(s);
    else if (TAG(b) == T_APP) { SbNode h; sb_rd(b.a, &h); if (TAG(h) == T_CONST && h.a == sb_natsucc_name) ps = b.b; }
    if (pt != NONE && ps != NONE) return tc_is_def_eq(pt, ps);
    return 2;
}

static uint8_t def_eq_app(E t, E s) {
    SbNode a, b;
    if (sb_tag(t) != T_APP || sb_tag(s) != T_APP) return 0;
    if (spine_n(t) != spine_n(s) || !tc_is_def_eq(app_fn(t), app_fn(s))) return 0;
    for (;;) {
        sb_rd(t, &a); sb_rd(s, &b);
        if (TAG(a) != T_APP) return 1;
        if (!tc_is_def_eq(a.b, b.b)) return 0;
        t = a.a; s = b.a;
    }
}

static uint8_t try_eta(E t, E s) {
    SbNode a, b;
    E stt;
    sb_rd(t, &a); sb_rd(s, &b);
    if (TAG(a) != T_LAM || TAG(b) == T_LAM) return 0;
    stt = tc_whnf(tc_infer(s, 1));
    sb_rd(stt, &b);
    if (TAG(b) != T_PI) return 0;
    return tc_is_def_eq(t, mk_bind(T_LAM, BINFO(b), b.c, b.a, mk_app(lift(s, 1, 0), mk_bvar(0))));
}

/* s = C params fields of a structure: its inductive name and field count, 0 if not */
static uint8_t eta_info(E s, uint16_t *ind_name, uint8_t *nf) {
    SbNode f;
    Decl c, ind;
    sb_rd(app_fn(s), &f);
    if (TAG(f) != T_CONST || !env_find(f.a, &c) || c.kind != K_CTOR) return 0;
    if (spine_n(s) != c.nparams + c.nfields) return 0;
    env_find(c.induct, &ind);
    if (!structure_like(&ind)) return 0;
    *ind_name = ind.name; *nf = c.nfields;
    return 1;
}
static uint8_t try_eta_struct(E t, E s) {
    uint16_t iname;
    uint8_t nf, i;
    SbNode a;
    E x;
    if (!eta_info(s, &iname, &nf)) return 0;
    if (!tc_is_def_eq(tc_infer(t, 1), tc_infer(s, 1))) return 0;
    /* fields are the last nf arguments: walk the spine from the end */
    x = s;
    for (i = nf; i-- > 0;) {
        sb_rd(x, &a);
        if (!tc_is_def_eq(mk_proj(iname, i, t), a.b)) return 0;
        x = a.a;
    }
    return 1;
}

static uint8_t unit_type(E tt) {
    SbNode I; Decl d, c;
    sb_rd(app_fn(tt), &I);
    if (TAG(I) != T_CONST || !env_find(I.a, &d) || d.kind != K_INDUCT || d.is_rec || d.nctors != 1 || d.nindices) return 0;
    env_find(env_ctor_name(&d, 0), &c);
    return c.nfields == 0;
}
static uint8_t unit_like(E t, E s) {
    E tt = tc_whnf(tc_infer(t, 1));
    if (!unit_type(tt)) return 0;
    return tc_is_def_eq(tt, tc_infer(s, 1));
}

/* height+1 of an unfoldable head (theorems: 1), name in *nm; 0 if not unfoldable */
static uint16_t delta_hn(E e, uint16_t *nm) {
    Decl d;
    if (!delta_decl(e, &d)) return 0;
    *nm = d.name;
    return (d.kind == K_DEFN ? d.height : 0) + 1;
}
/* f as = f bs with the same universe levels: compare the arguments (spines) */
static uint8_t same_levels_args(E t, E s) {
    SbNode f1, f2, a, b;
    sb_rd(app_fn(t), &f1); sb_rd(app_fn(s), &f2);
    if (!(expr_eq(f1.b, f2.b) || f1.b == f2.b)) return 0;
    if (spine_n(t) != spine_n(s)) return 0;
    for (;;) {
        sb_rd(t, &a); sb_rd(s, &b);
        if (TAG(a) != T_APP) return 1;
        if (!tc_is_def_eq(a.b, b.b)) return 0;
        t = a.a; s = b.a;
    }
}
static uint8_t def_eq_core(E t, E s) {
    uint8_t r;
    SbNode a, b;
    r = quick(t, s);
    if (r != 2) return r;
    /* proof irrelevance */
    {
        uint8_t ta = sb_tag(t), sa = sb_tag(s);
        if (ta != T_SORT && ta != T_PI && sa != T_SORT && sa != T_PI) {
            E tt = tc_infer(t, 1);
            if (tc_is_prop(tt)) return tc_is_def_eq(tt, tc_infer(s, 1));
        }
    }
    {
        E t1 = tc_whnf_core(t), s1 = tc_whnf_core(s);
        if (t1 != t || s1 != s) {
            r = quick(t1, s1);
            if (r != 2) return r;
        }
        t = t1; s = s1;
    }
    /* lazy delta reduction */
    for (;;) {
        E nt, ns;
        uint16_t h1, h2, n1, n2;
        nt = reduce_nat(t); ns = reduce_nat(s);
        if (nt != NONE || ns != NONE) return tc_is_def_eq(nt != NONE ? nt : t, ns != NONE ? ns : s);
        r = nat_succ_eq(t, s);
        if (r != 2) return r;
        h1 = delta_hn(t, &n1); h2 = delta_hn(s, &n2);
        if (!h1 && !h2) break;
        if (h1 && !h2) t = tc_whnf_core(unfold(t));
        else if (h2 && !h1) s = tc_whnf_core(unfold(s));
        else {
            if (h1 > h2) t = tc_whnf_core(unfold(t));
            else if (h2 > h1) s = tc_whnf_core(unfold(s));
            else {
                if (n1 == n2 && sb_tag(t) == T_APP && sb_tag(s) == T_APP && same_levels_args(t, s)) return 1;
                t = tc_whnf_core(unfold(t));
                s = tc_whnf_core(unfold(s));
            }
        }
        r = quick(t, s);
        if (r != 2) return r;
    }
    sb_rd(t, &a); sb_rd(s, &b);
    if (TAG(a) == T_CONST && TAG(b) == T_CONST && a.a == b.a) {
        E x = a.b, y = b.b;
        while (x != NIL && y != NIL) {
            SbNode p, q; sb_rd(x, &p); sb_rd(y, &q);
            if (!lv_equiv(p.a, q.a)) return 0;
            x = p.b; y = q.b;
        }
        return x == y;
    }
    if (TAG(a) == T_FVAR && TAG(b) == T_FVAR && a.a == b.a) return 1;
    if (TAG(a) == T_PROJ && TAG(b) == T_PROJ && a.b == b.b && tc_is_def_eq(a.c, b.c)) return 1;
    {
        E t2 = tc_whnf_core(t), s2 = tc_whnf_core(s);
        if (t2 != t || s2 != s) return tc_is_def_eq(t2, s2);
    }
    if (def_eq_app(t, s)) return 1;
    if (try_eta(t, s) || try_eta(s, t)) return 1;
    if (try_eta_struct(t, s) || try_eta_struct(s, t)) return 1;
    if (unit_like(t, s)) return 1;
    return 0;
}

uint8_t tc_is_def_eq(E t, E s) BANKED {
    CEnt *c;
    E key;
    if (t == s) return 1;
    if (tc_meta) return meta_unify(t, s);
    key = t * 31u + s;
    c = cache(C_EQ, key);
    if (c->k == t && c->v == s) return 1;
    if (!def_eq_core(t, s)) return 0;
    c = cache(C_EQ, key);
    c->k = t; c->v = s;
    return 1;
}

/* ---------------------------------------------------------------- exports for the unifier */
E tc_reduce_nat(E e) BANKED { return reduce_nat(e); }
/* built of numerals only: it has a value without unfolding anything */
uint8_t tc_nat_closed(E e) BANKED {
    SbNode n;
    for (;;) {
        sb_rd(e, &n);
        if (TAG(n) == T_LIT) return 1;
        if (TAG(n) == T_CONST) return n.a == sb_natzero_name || n.a == sb_natsucc_name || nat_bin_op(n.a);
        if (TAG(n) != T_APP || !tc_nat_closed(n.b)) return 0;
        e = n.a;
    }
}
uint8_t tc_nat_succ_eq(E t, E s) BANKED { return nat_succ_eq(t, s); }
/* height+1 of an unfoldable head (theorems count as height 0 -> 1), 0 if not unfoldable;
   *ofnat set when the head's name ends in .ofNat */
uint16_t tc_delta_height(E e, uint8_t *ofnat) BANKED {
    Decl d;
    if (!delta_decl(e, &d)) return 0;
    if (ofnat) {
        char buf[40]; uint8_t l;
        name_str(d.name, buf, 40);
        l = strlen(buf);
        *ofnat = l >= 6 && !strcmp(buf + l - 6, ".ofNat");
    }
    return (d.kind == K_DEFN ? d.height : 0) + 1;
}
E tc_unfold(E e) BANKED { return unfold(e); }
uint8_t tc_eta_struct(E t, E s) BANKED { return try_eta_struct(t, s); }
uint8_t tc_unit_like(E t, E s) BANKED { return unit_like(t, s); }
