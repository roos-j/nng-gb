/* Elaborator, tactics, commands (port of src/reference/sandbox/elab.py, tactic.py, cases.py, rewrite.py, match.py,
   auxdefs.py, commands.py, pretty.py). */
#ifndef SB_ELAB_H
#define SB_ELAB_H
#include "sb.h"
#include "sb_meta.h"
#include "sb_syn.h"

/* ---------------------------------------------------------------- session (per file) */
#define MAXNS 8
#define MAXOPEN 8
#define MAXUNIV 8
#define MAXVARS 16
#define MAXLP 8
#define MAXPN 12
#define MAXPT 8
#define MAXGOALS 24
#define NOLOC 0xFFFF
typedef struct {
    uint16_t ns_name[MAXNS], ns_full[MAXNS]; uint8_t ns_kind[MAXNS], nns;   /* kind 0 namespace, 1 section */
    uint8_t sc_univ[MAXNS], sc_vars[MAXNS], sc_open[MAXNS];
    uint16_t opened[MAXOPEN]; uint8_t nopen;
    uint16_t univ[MAXUNIV]; uint8_t nuniv;
    uint16_t var_pos[MAXVARS], var_name[MAXVARS]; uint8_t var_idx[MAXVARS], nvars;
    /* pending equations of a recursive definition */
    uint16_t peq_full, peq_name; uint8_t peq_nbind, peq_on;
    uint16_t cmd_pos;                    /* token position of the current command */
    uint16_t cursor;                     /* token position whose goal state is wanted (0xFFFF none) */
    uint8_t cursor_done;
    uint16_t stop_pos;                   /* stop before commands starting after this token */
    uint16_t only;                       /* only the command at this token is checked: theorems before it are believed (0xFFFF: no) */
    uint16_t main_off, main_len;         /* the main file's bytes (bank 15) while imports run */
    uint8_t import_depth;
    uint8_t progress;                    /* show a progress bar (UI); last drawn cells + 1 */
} Sess;

typedef struct {
    E locals;                            /* fvars in scope, newest first */
    uint16_t lp[MAXLP]; uint8_t nlp;     /* universe parameters of the declaration */
    uint16_t rec_name, rec_name2; E rec_f;   /* recursive function / inductive type being defined */
    uint8_t ri_on, ri_i, ri_arity; E ri_fixed, ri_motive;
    uint8_t npn; uint16_t pn_mv[MAXPN], pn_n[MAXPN]; E pn_ty[MAXPN];
    uint8_t npt; uint16_t pt_mv[MAXPT]; S pt_tac[MAXPT]; E pt_loc[MAXPT];
    /* tactic state */
    uint8_t ngoals; uint16_t goals[MAXGOALS];
} ElabSt;




/* names (sb_names in sb_elab.c) */
uint16_t nm_join(uint16_t prefix, uint16_t suffix, uint8_t intern) BANKED;   /* prefix 0xFFFF = root */
uint16_t nm_join_s(uint16_t prefix, const char *suffix, uint8_t intern) NONBANKED; /* suffix from any bank */
uint16_t nm_join_sw(uint16_t prefix, const char *suffix, uint8_t intern) BANKED; /* suffix in RAM */
uint16_t nm_prefix(uint16_t n) BANKED;      /* everything before the last '.', 0xFFFF if none */
uint16_t nm_last(uint16_t n, uint8_t intern) BANKED;
uint8_t nm_has_dot(uint16_t n) BANKED;
uint16_t sess_cur_ns(void) BANKED;
uint16_t sess_full(uint16_t n) BANKED;
uint16_t sess_resolve(uint16_t n) BANKED;   /* 0xFFFF if unknown */
uint8_t env_kind(uint16_t name) BANKED;     /* 0xFF if unknown */

/* term elaboration (sb_elab.c) */
void el_begin(void) BANKED;                 /* fresh Elab (meta reset, no locals) */
E el_elab(S stx, E expected) BANKED;
E el_elab_check(S stx, E expected) BANKED;
E el_elab_type(S stx) BANKED;
E el_check_expected(E e, E expected) BANKED;
E el_new_mvar(E type, uint8_t kind) BANKED;
E el_new_type_mvar(void) BANKED;
E el_push_local(uint16_t name, E type, E val, uint8_t bi) BANKED;
E el_lookup_local(uint16_t name) BANKED;
E el_mk_binding(uint8_t n, const E *fvs, E body, uint8_t tag) BANKED;
E el_mk_binding_list(E fvs_newest_first, uint8_t n, E body, uint8_t tag) BANKED;
uint8_t el_binders(S bs, E *fvs, uint8_t max) BANKED;
E el_mk_const(uint16_t name) BANKED;
E el_apply_args(E f, S args, E expected, uint8_t explicit) BANKED;
E el_elab_app_name(uint16_t fname, S args, E expected) BANKED;
void el_synthesize(void) BANKED;
E el_finalize(E e) BANKED;
void el_level_mvars_to_params(E *es, uint8_t n) BANKED;
E el_order_lparams(E *es, uint8_t n) BANKED;   /* list of LPARAM nodes actually used */
E el_sort_level(E t) BANKED;                /* level of the sort of type t */
void el_err_e(const char *msg, E e) NONBANKED; /* message + pretty-printed term (any bank) */
void el_err_ew(const char *msg, E e) BANKED;
E el_numeral(E lit, E ty) BANKED;          /* NONE if not possible */
E el_mk_eq(E ty, E a, E b) BANKED;          /* Eq with the right universe */
E el_mk_refl(E ty, E a) BANKED;

/* tactics (sb_tac.c) */
void tac_run_block(uint16_t mv, S tac, E locals) BANKED;
void tac_run(S tac) BANKED;
uint16_t st_main(void) BANKED;
E st_gtype(uint16_t g) BANKED;
E st_ctx(uint16_t g) BANKED;
void st_set_locals(uint16_t g) BANKED;
uint16_t st_new_goal(E ctx, E type, uint16_t tag) BANKED;
void st_close_with(uint16_t g, E e) BANKED;
void st_replace_main(uint8_t n, const uint16_t *gs) BANKED;
E st_find_hyp(uint16_t g, uint16_t name) BANKED;
E st_intro1(uint16_t g, uint16_t name, uint16_t *ng) BANKED;   /* name 0xFFFF: automatic */
uint16_t st_fresh_name(uint16_t g, uint16_t base) BANKED;
uint8_t st_depends(E f, E r) BANKED;
uint8_t st_name_used(E ctx, uint16_t n) BANKED;
uint8_t st_mentions(E e, E fv) BANKED;
uint16_t st_revert1(uint16_t g, E f) BANKED;
uint16_t st_revert_n(uint16_t g, uint8_t n, const E *fvs) BANKED;
void tac_focus(S block) BANKED;
uint16_t st_clear(uint16_t g, E f) BANKED;
uint16_t st_replace_hyp(uint16_t g, E h, E newtype, E proof) BANKED;
E st_elab_in(uint16_t g, S stx, E expected, uint8_t allow_new, uint16_t *newg, uint8_t *nnew) BANKED;
uint8_t st_no_confusion_false(E ty, E a, E b, E h, E *pf) BANKED;
void st_apply_expr(uint16_t g, E e) BANKED;
E list_rev(E l) BANKED;
E list_cons(E a, E l) BANKED;
E list_append(E l, E x) BANKED;             /* oldest-first lists: add at the end */

/* cases / induction (sb_cases.c) */
#define MAXCASES 8
typedef struct { uint16_t ctor_short; uint16_t goal; E fields; E remap_from, remap_to; } CaseRes;
#define case_res (SBS->v.caseres)
uint8_t cs_elim(uint16_t g, E x, uint8_t use_ih, S alts, S generalizing) BANKED;
void tac_cases(S tac, uint8_t use_ih) BANKED;
void tac_injection(S tac) BANKED;
E cs_ctor_nf(E e) BANKED;                   /* with a constructor or a numeral in front, if there is one */
uint8_t cs_same(E a, E b) BANKED;           /* equal without unfolding anything (rw's rfl) */

/* rewriting (sb_rw.c) */
E rw_kabstract(E e, E pat, uint16_t occ, uint8_t *found) BANKED;
void tac_rw(S tac) BANKED;
void tac_unfold(S tac) BANKED;
uint8_t eq_lemmas(uint16_t c, uint16_t *out, uint8_t max) BANKED;

/* match / recursion (sb_match.c) */
E mt_elab_match(S stx, E expected) BANKED;
E mt_elab_match_fun(S stx, E expected) BANKED;
E mt_elab_recursive(uint16_t full, uint16_t name, uint8_t nf, const E *fvs, E ty, S vstx) BANKED;
E mt_replace_rec_calls(uint16_t g, E e) BANKED;

/* aux definitions (sb_aux.c) */
void aux_add_defs(uint16_t ind) BANKED;

/* commands (sb_cmd.c) */
void cmd_run(S cmd) BANKED;
void sess_begin(void) BANKED;
void ui_progress(uint16_t done, uint16_t total) BANKED;   /* sb_uimem.c (game), stub in tests */
uint8_t sess_run_tokens(void) BANKED;       /* elaborate the loaded token buffer; returns #errors */

/* output (sb_out.c): message log and pretty printer */
#define MSG_OK 0
#define MSG_INFO 1
#define MSG_WARN 2
#define MSG_ERR 3
#define MSG_GOAL 4
void out_reset(void) BANKED;
void out_begin(uint8_t kind, uint16_t pos) BANKED;
void out_str(const char *s) NONBANKED;      /* any bank */
void out_name(uint16_t n) BANKED;
void out_num(uint16_t v) BANKED;
void out_expr(E e) BANKED;
void out_end(void) BANKED;
void out_goal(uint16_t g) BANKED;
void out_goals(void) BANKED;
uint8_t out_count(void) BANKED;
uint8_t out_get(uint8_t i, uint8_t *kind, uint16_t *pos, char *buf, uint16_t max) BANKED;
void pp_expr(E e, char *buf, uint16_t max) BANKED;
#endif
