/* Sandbox: Lean 4 kernel type theory on the Game Boy (port of the Python sandbox). */
#ifndef SB_H
#define SB_H
#include <gb/gb.h>
#include <stdint.h>
#include <setjmp.h>

/* ---------------------------------------------------------------- nodes
   8 bytes: t = tag | binfo<<5 | small<<7, f = lbr (0..127) | hasfv<<7, a, b, c.
   ids: 0 none, 1..0x7FFF RAM arena, 0x8000|i ROM (built-in library), 0xFFFF nil list */
typedef struct { uint8_t t, f; uint16_t a, b, c; } SbNode;
typedef uint16_t E;          /* expression / level / list id */
#define NONE 0
#define NIL 0xFFFF
#define IS_ROM(x) ((x) & 0x8000)

enum { T_BVAR, T_FVAR, T_MVAR, T_SORT, T_CONST, T_APP, T_LAM, T_PI, T_LET, T_LETB, T_LIT, T_PROJ,
       T_LZERO, T_LSUCC, T_LMAX, T_LIMAX, T_LPARAM, T_LMVAR, T_LCONS };
#define TAG(n) ((n).t & 31)
#define BINFO(n) (((n).t >> 5) & 1)
#define HASMV(n) ((n).t & 0x40)     /* contains a (level) metavariable */
#define SMALL(n) ((n).t & 0x80)
#define LBR(n) ((n).f & 127)
#define HASFV(n) ((n).f & 128)
#define BI_DEFAULT 0
#define BI_IMPLICIT 1

/* SRAM layout in sandbox mode */
#define SB_ARENA_BANK0 2                 /* (1: the drafts of proofs) */
#define SB_ARENA_BANKS 8
#define SB_NODES_PER_BANK 1024
#define SB_MAX_NODE (SB_ARENA_BANKS * SB_NODES_PER_BANK - 512)      /* the upper half of the last bank, 9, holds the save files (SAVES_BANK in save.h) */
#define SB_HASH_BANK 11          /* 8192 entries over banks 11-12 */
#define SB_HASH_SIZE 8192
#define SB_USER_BANK 13          /* user names, user declarations, big literals */
#define SB_LCTX_ADDR 0xA800      /* in bank 0, behind the save files of builds 101 to 109 */

/* bank 0 helpers (in sb_mem.c) */
void sb_rd(E id, SbNode *n) NONBANKED;
void sb_rom_copy(uint8_t bank, const void *src, void *dst, uint16_t len) NONBANKED;
void sb_ram_bank(uint8_t b) NONBANKED;
uint8_t sb_tag(E id) NONBANKED;

/* ---------------------------------------------------------------- core (sb_core.c) */
extern uint16_t sb_top;          /* next free RAM node */
extern uint16_t sb_perm;         /* nodes below this survive sb_reset */
extern uint8_t sb_err;           /* error code, 0 = ok */
extern const char *sb_errmsg;
void sb_init(void) BANKED;
void sb_reset(void) BANKED;      /* drop temporary nodes, fvars, caches */
void sb_commit(void) BANKED;     /* keep everything allocated so far */
E sb_mk(uint8_t t, uint8_t f, uint16_t a, uint16_t b, uint16_t c) BANKED;
/* errors: sb_fail jumps back to the innermost SB_TRY (in the bank that set it) */
extern jmp_buf sb_jb;
extern uint8_t sb_jbank;
void sb_fail(const char *msg) NONBANKED;
#define SB_TRY() (sb_jbank = _current_bank, setjmp(sb_jb) == 0)

/* levels */
E lv_zero(void) BANKED;
E lv_succ(E l) BANKED;
E lv_max(E a, E b) BANKED;
E lv_imax(E a, E b) BANKED;
E lv_param(uint16_t name) BANKED;
E lv_mvar(uint16_t id) BANKED;
E mk_lcons(E a, E b) BANKED;
E mk_mvar(uint16_t id) BANKED;
uint8_t sb_hasmv(E e) BANKED;
uint8_t lv_geq(E a, E b) BANKED;
uint8_t lv_equiv(E a, E b) BANKED;
uint8_t lv_is_zero(E l) BANKED;
E lv_inst(E l, E params, E levels) BANKED;     /* params: list of LPARAM-name nodes? see below */

/* expressions */
E mk_bvar(uint16_t i) BANKED;
E mk_fvar(uint16_t i) BANKED;
E mk_sort(E l) BANKED;
E mk_const(uint16_t name, E levels) BANKED;
E mk_app(E f, E x) BANKED;
E mk_bind(uint8_t tag, uint8_t bi, uint16_t name, E ty, E body) BANKED;
E mk_let(uint16_t name, E ty, E val, E body) BANKED;
E mk_lit_small(uint16_t v) BANKED;
E mk_proj(uint16_t sname, uint16_t idx, E e) BANKED;
E lift(E e, uint8_t n, uint8_t s) BANKED;
E inst(E e, uint8_t n, const E *subst, uint8_t s) BANKED;   /* bvar s+j -> subst[n-1-j] */
E inst1(E body, E v) BANKED;
E abstr(E e, uint8_t n, const E *fvars, uint8_t s) BANKED;
E inst_lparams(E e, E lps, E levels) BANKED;                 /* lps: list of LPARAM nodes */
uint8_t has_loose_bvar(E e, uint8_t i) BANKED;
E app_fn(E e) BANKED;
uint8_t app_args(E e, E *out, uint8_t max) BANKED;           /* returns count, args in order */
E apps(E f, uint8_t n, const E *args) BANKED;
uint8_t expr_eq(E a, E b) BANKED;
/* big Nat literals (sb_big.c) */
E big_op(uint8_t op, E x, E y) BANKED;
uint8_t big_eq(E x, E y) BANKED;
uint8_t big_is_zero(E x) BANKED;
void big_print(E x) BANKED;
E big_varint(uint8_t rb, uint16_t addr, uint16_t *len) BANKED;
void big_reset(void) BANKED;
void big_reset_perm(void) BANKED;
uint16_t big_write_varint(E e, uint8_t rb, uint16_t addr, uint16_t max) BANKED;
void big_to_str(E e, char *buf, uint8_t max) BANKED;

/* local context (fvars) */
#define SB_MAX_FVARS 512
E lctx_add(uint16_t name, E ty, E val, uint8_t bi) BANKED;   /* returns the FVAR node */
E lctx_type(E fv) BANKED;
E lctx_value(E fv) BANKED;
uint16_t lctx_name(E fv) BANKED;
uint8_t lctx_binfo(E fv) BANKED;
void lctx_set_name(E fv, uint16_t name) BANKED;
void lctx_set_binfo(E fv, uint8_t bi) BANKED;
extern uint16_t sb_nfvars;
E mk_pi_fv(uint8_t n, const E *fvs, E body) BANKED;
E mk_lam_fv(uint8_t n, const E *fvs, E body) BANKED;

/* names */
/* name lookups take strings from any bank (bank-0 wrappers copy them first) */
uint16_t name_find(const char *s) NONBANKED;      /* 0xFFFF if unknown */
uint16_t name_intern(const char *s) NONBANKED;
uint16_t name_find_w(const char *s) BANKED;       /* s must be in RAM */
uint16_t name_intern_w(const char *s) BANKED;
void name_str(uint16_t id, char *out, uint8_t max) BANKED;
uint16_t name_count(void) BANKED;

/* ---------------------------------------------------------------- environment */
enum { K_AXIOM, K_DEFN, K_THM, K_OPAQUE, K_QUOT, K_INDUCT, K_CTOR, K_REC };
typedef struct {
    uint16_t name; uint8_t kind, nlp;
    E lps;                 /* list of LPARAM nodes */
    E type, value; uint16_t height;
    /* induct */ uint8_t nparams, nindices, is_rec, nnested, nctors; uint16_t ctor0off;
    /* ctor */ uint16_t induct; uint8_t cidx, nfields;
    /* rec */ uint8_t nmotives, nminors, k, nrules; uint16_t major; uint16_t rules_off;
    /* quot */ uint8_t qkind;
    uint8_t src; uint16_t off;       /* where the record lives (0 ROM, 1 SRAM) */
} Decl;
uint8_t env_find(uint16_t name, Decl *d) BANKED;          /* 1 if found */
uint16_t env_ctor_name(const Decl *ind, uint8_t i) BANKED;
uint8_t env_rule(const Decl *rec, uint16_t ctor, uint8_t *nfields, E *rhs) BANKED;
uint16_t env_count(void) BANKED;
uint8_t env_get(uint16_t i, Decl *d) BANKED;
extern uint16_t sb_nat_name, sb_natzero_name, sb_natsucc_name;

/* adding declarations (sb_decl.c) */
void sb_keep(uint8_t nroots, E *roots) BANKED;
void env_user_reset(void) BANKED;
void sb_add_decl(uint16_t name, uint8_t kind, E lps, E type, E value) BANKED;
void sb_add_inductive(uint16_t name, E lparams, uint8_t nparams, E type,
                      uint8_t nctors, const uint16_t *cnames, const E *ctypes) BANKED;
uint16_t sb_rec_mark(void) BANKED;
void sb_rec_rollback(uint16_t m) BANKED;
void env_cache_clear(void) BANKED;

/* ---------------------------------------------------------------- type checker (sb_tc.c) */
E tc_infer(E e, uint8_t infer_only) BANKED;
E tc_whnf(E e) BANKED;
E tc_whnf_core(E e) BANKED;
uint8_t tc_is_def_eq(E a, E b) BANKED;
E tc_ensure_sort(E t) BANKED;
E tc_ensure_pi(E t) BANKED;
uint8_t tc_is_prop(E t) BANKED;
extern E tc_lparams;          /* declared universe parameters of the current declaration */
void tc_clear_caches(void) BANKED;
extern uint8_t tc_meta;
E tc_reduce_nat(E e) BANKED;
uint8_t tc_nat_closed(E e) BANKED;
uint8_t tc_nat_succ_eq(E t, E s) BANKED;      /* 0 no, 1 yes, 2 not applicable */
uint16_t tc_delta_height(E e, uint8_t *ofnat) BANKED;
E tc_unfold(E e) BANKED;
uint8_t tc_eta_struct(E t, E s) BANKED;
uint8_t tc_unit_like(E t, E s) BANKED;
/* meta (sb_meta.c) hooks used by the type checker */
E meta_mtype(uint16_t id) BANKED;
uint8_t meta_unify(E a, E b) BANKED;

/* nested error handling: run code, catching sb_fail (no sb_fail inside the ELSE branch!) */
#define SB_CATCH_BEGIN { jmp_buf _sv; uint8_t _sbk = sb_jbank; memcpy(_sv, sb_jb, sizeof(jmp_buf)); if (SB_TRY()) {
#define SB_CATCH_ELSE } else { sb_err = 0;
#define SB_CATCH_END } memcpy(sb_jb, _sv, sizeof(jmp_buf)); sb_jbank = _sbk; }

#ifdef SB_DEBUG
void dbg(uint8_t c, uint16_t a, uint16_t b) NONBANKED;
#define DBG(c, a, b) dbg(c, a, b)
#else
#define DBG(c, a, b)
#endif
#endif
