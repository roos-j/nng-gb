#ifndef ENGINE_H
#define ENGINE_H
#include <stdint.h>
#include <gb/gb.h>

#define T_ZERO 1
#define T_SUCC 2
#define T_ADD 3
#define T_MUL 4
#define T_POW 5
#define T_PRED 6
#define T_EQ 7
#define T_NE 8
#define T_LE 9
#define T_OR 10
#define T_AND 11
#define T_IMP 12
#define T_FALSE 13
#define T_TRUE 14
#define T_ISZERO 15
#define T_EX 16
#define T_ALL 17
#define T_DVD 18
#define T_PRIME 19
#define T_FACT 20
#define NUM0 0x80
#define ISVAR(t) ((t) >= 'a' && (t) <= 'z')
#define ISMETA(t) ((t) >= 'A' && (t) <= 'Z')
#define ISNUM(t) ((t) > NUM0)

#define ML 48
#define MAXG 3
#define MAXH 6
#define MAXV 10

typedef struct { char name[4]; uint8_t e[ML]; } Hyp;
typedef struct {
    uint8_t t[ML];
    uint8_t nv; char v[MAXV];
    uint8_t nh; Hyp h[MAXH];
} Goal;
typedef struct { uint8_t ng; Goal g[MAXG]; uint32_t feat; } State;   /* feat: style features used so far */

#define st (MM.p.st_)
#include "modemem.h"

/* errors */
#define E_OK 0
#define E_FAIL 1
#define E_LONG 2
#define E_NOMATCH 3
#define E_CANCEL 4
#define E_FULL 5
extern const char *err_msg;

uint8_t arity(uint8_t t);
uint8_t tlen(const uint8_t *b);
uint8_t is_term_head(uint8_t t);
uint8_t eq_bytes(const uint8_t *a, const uint8_t *b) BANKED;

/* rules */
extern const uint8_t *r_prop;   /* rule proposition (metas uppercase) */
uint8_t rule_load(uint8_t ri) BANKED;  /* hyps then lemmas; returns 1 ok */
extern uint8_t nrules;
extern const char *rule_name_ptr;
void build_rules(void) BANKED;
const char *rule_name(uint8_t ri) BANKED;
const uint8_t *rule_stmt(uint8_t ri) BANKED;
extern uint8_t rule_is_lemma[];
extern uint8_t rule_idx[];

/* positions for rw */
#define MAXOCC 24
extern uint8_t occ_pos[MAXOCC];
extern uint8_t nocc;
uint8_t rw_prepare(uint8_t ri, uint8_t rev, uint8_t loc) BANKED;
uint8_t rw_apply(uint8_t k, uint8_t one) BANKED;
void rw_highlight(uint8_t k, uint8_t one, uint8_t *mask) BANKED;

uint8_t t_rfl(void) BANKED;
uint8_t t_exact(uint8_t ri) BANKED;
uint8_t t_apply(uint8_t ri, uint8_t loc) BANKED;
uint8_t t_intro(void) BANKED;
uint8_t t_symm(uint8_t loc) BANKED;
uint8_t t_induction(char v, char gen) BANKED;
uint8_t t_cases(uint8_t target) BANKED;
uint8_t t_use(const uint8_t *term) BANKED;
uint8_t t_left(uint8_t right) BANKED;
uint8_t t_contrapose(uint8_t hi) BANKED;
uint8_t t_have_prop(const uint8_t *p) BANKED;
uint8_t t_have_lemma(uint8_t ri) BANKED;
uint8_t t_tauto(void) BANKED;
uint8_t t_trivial(void) BANKED;
uint8_t t_decide(void) BANKED;
uint8_t t_simp(void) BANKED;
uint8_t t_xyzzy(void) BANKED;
uint8_t t_by_cases(const uint8_t *p) BANKED;
uint8_t t_strong(char v) BANKED;
/* shop tactics (shop.c) */
uint8_t t_constructor(void) BANKED;
uint8_t t_exfalso(void) BANKED;
uint8_t t_norm_num(uint8_t loc) BANKED;
uint8_t t_push_neg(uint8_t loc) BANKED;
uint8_t t_ring(void) BANKED;
uint8_t t_claude(void) BANKED;
/* a configured tactic (main.c) */
typedef struct { uint8_t t, rev, loc, nth, k; char v, gen; uint8_t term[ML]; } TacCfg;
extern TacCfg cf;
uint8_t term_text(uint8_t *out, uint8_t max) BANKED;            /* main.c */
uint8_t render_to(const uint8_t *e, uint8_t *out, uint8_t max) BANKED;
/* step log (shop.c) */
void step_text(uint8_t repeat) BANKED;
void log_step(uint8_t xyzzy) BANKED;
uint8_t steps_view(uint8_t nvl, uint8_t maxl) BANKED;
/* undo snapshots (shop.c) */
void undo_reset(void) BANKED;
void push_undo(void) BANKED;
uint8_t pop_undo(void) BANKED;
void drop_undo(void) BANKED;

uint8_t goal_sorted_vars(char *out) BANKED;

/* UI callback: ask for a term for meta m; returns 0 on cancel. term written to buf */
uint8_t ui_ask_term(uint8_t meta, uint8_t *buf) BANKED;

void close_goal(void) BANKED;
uint8_t cur_level_g(void);
#endif
