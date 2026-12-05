/* test ROM: the C kernel re-checks every declaration of the built-in library */
#include <gb/gb.h>
#include <string.h>
#include "sb.h"
#include "sbenv.h"
#include "sbstatic.h"
ModeMem MM;

volatile uint16_t frames;
static void vbl(void) { frames++; }
typedef struct { uint16_t user_ok, user_bad, top2; uint16_t magic, ndecls, nok, nfail, nerr, first_bad, time, top; uint8_t res[256]; char msg[32]; char msgs[8][32]; } Res;
Res res;

void main(void) {
    uint16_t i, n;
    Decl d;
    disable_interrupts(); add_VBL(vbl); set_interrupts(VBL_IFLAG); enable_interrupts();
    res.magic = 0; res.first_bad = 0xFFFF;
    sb_init();
    sb_commit();
    n = env_count();
    res.ndecls = n;
    for (i = 0; i < n && i < 256; i++) {
        uint8_t ok = 0;
        sb_reset();
        if (SB_TRY()) {
            env_get(i, &d);
            tc_lparams = d.lps;
            tc_ensure_sort(tc_infer(d.type, 0));
            if (d.value != NONE && (d.kind == K_DEFN || d.kind == K_THM)) {
                E vt = tc_infer(d.value, 0);
                ok = tc_is_def_eq(vt, d.type) ? 1 : 0;
            } else ok = 1;
            res.res[i] = ok;
            if (ok) res.nok++; else { res.nfail++; if (res.first_bad == 0xFFFF) res.first_bad = i; }
        } else {
            res.res[i] = 2;
            if (res.nerr < 8) strncpy(res.msgs[res.nerr], sb_errmsg, 31);
            res.nerr++;
            if (res.first_bad == 0xFFFF) { res.first_bad = i; strncpy(res.msg, sb_errmsg, 31); }
        }
        if (sb_top > res.top) res.top = sb_top;
    }
    res.time = frames;
    /* user declarations */
    sb_reset(); env_user_reset();
    {
        uint16_t nat = name_find("Nat"), eq = name_find("Eq"), refl = name_find("Eq.refl"), nn = name_intern("n");
        uint16_t myid = name_intern("myid");
        E N, L1;
        E ty, val;
#define MKNL N = mk_const(nat, NIL); L1 = sb_mk(T_LCONS, 0, lv_succ(lv_zero()), NIL, 0)
        if (SB_TRY()) {
            MKNL;
            ty = mk_bind(T_PI, 0, nn, N, N);
            val = mk_bind(T_LAM, 0, nn, N, mk_bvar(0));
            sb_add_decl(myid, K_DEFN, NIL, ty, val);
            res.user_ok++;
        }
        if (SB_TRY()) {   /* myid 3 = 3 := Eq.refl 3 */
            MKNL;
            E a = mk_app(mk_const(myid, NIL), mk_lit_small(3));
            ty = apps(mk_const(eq, L1), 0, 0); ty = mk_app(mk_app(mk_app(mk_const(eq, L1), N), a), mk_lit_small(3));
            val = mk_app(mk_app(mk_const(refl, L1), N), mk_lit_small(3));
            sb_add_decl(name_intern("t3"), K_THM, NIL, ty, val);
            res.user_ok++;
        }
        if (SB_TRY()) {   /* myid 3 = 4 := Eq.refl 3 must fail */
            MKNL;
            E a = mk_app(mk_const(myid, NIL), mk_lit_small(3));
            ty = mk_app(mk_app(mk_app(mk_const(eq, L1), N), a), mk_lit_small(4));
            val = mk_app(mk_app(mk_const(refl, L1), N), mk_lit_small(3));
            sb_add_decl(name_intern("t4"), K_THM, NIL, ty, val);
            res.user_bad++;
        }
        /* inductive Nat2 | z | s (n : Nat2), then Nat2.rec computes */
        if (SB_TRY()) {
            uint16_t n2 = name_intern("Nat2"), cn[2];
            E ct[2], T2;
            cn[0] = name_intern("Nat2.z"); cn[1] = name_intern("Nat2.s");
            T2 = mk_const(n2, NIL);
            ct[0] = T2;
            ct[1] = mk_bind(T_PI, 0, nn, T2, T2);
            sb_add_inductive(n2, NIL, 0, mk_sort(lv_succ(lv_zero())), 2, cn, ct);
            res.user_ok++;
        }
        if (SB_TRY()) {
            /* Nat2.rec.{1} (motive := fun _ => Nat) 0 (fun _ ih => Nat.succ ih) (s (s z)) = 2 := Eq.refl 2 */
            uint16_t rec = name_find("Nat2.rec"), succ = name_find("Nat.succ");
            E motive, minor, major, lhs;
            MKNL;
            motive = mk_bind(T_LAM, 0, nn, mk_const(name_find("Nat2"), NIL), N);
            minor = mk_bind(T_LAM, 0, nn, mk_const(name_find("Nat2"), NIL), mk_bind(T_LAM, 0, nn, N, mk_app(mk_const(succ, NIL), mk_bvar(0))));
            major = mk_app(mk_const(name_find("Nat2.s"), NIL), mk_app(mk_const(name_find("Nat2.s"), NIL), mk_const(name_find("Nat2.z"), NIL)));
            lhs = mk_app(mk_app(mk_app(mk_app(mk_const(rec, L1), motive), mk_lit_small(0)), minor), major);
            ty = mk_app(mk_app(mk_app(mk_const(eq, L1), N), lhs), mk_lit_small(2));
            val = mk_app(mk_app(mk_const(refl, L1), N), mk_lit_small(2));
            { extern volatile uint8_t sb_dbg; sb_dbg = 20; }
            sb_add_decl(name_intern("t5"), K_THM, NIL, ty, val);
            res.user_ok++;
        }
        if (SB_TRY()) {
            /* non-positive: Bad | mk (f : Bad -> Nat) must fail */
            uint16_t b = name_intern("Bad"), cn = name_intern("Bad.mk");
            E ct;
            MKNL;
            ct = mk_bind(T_PI, 0, nn, mk_bind(T_PI, 0, nn, mk_const(b, NIL), N), mk_const(b, NIL));
            sb_add_inductive(b, NIL, 0, mk_sort(lv_succ(lv_zero())), 1, &cn, &ct);
            res.user_bad++;
        }
        res.top2 = sb_top;
    }
    res.magic = 0xBEEF;
    while (1) wait_vbl_done();
}
