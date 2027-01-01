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
#define T_NOT 21     /* only while a statement is being entered (main.c) */
#define T_LT 22      /* a < b, notation for S a ≤ b */
/* Numbers: 0 is T_ZERO, 1 to 95 are one byte, NUM0 + n. The larger ones have two: NUMB + n / 32, then NUML + n % 32, a code that stands for
   nothing else, so that a search through the bytes never finds a number inside another. arity says 0 (a number has no parts), tlen knows. Read and
   write them with num_val and num_put. The largest that is ever made is NUM_MAX (there is room for 1023) */
#define NUM0 0x80
#define NUMB 0xE0
#define NUML 0x20
#define NUM_MAX 999
#define ISNUML(t) ((t) >= NUML && (t) < NUML + 32)
#define ISVAR(t) ((t) >= 'a' && (t) <= 'z')
#define ISMETA(t) ((t) >= 'A' && (t) <= 'Z')
#define ISNUM(t) ((t) > NUM0)

#define ML 48
#define MAXG 5
#define MAXH 10
#define MAXV 10

typedef struct { char name[4]; uint8_t e[ML]; } Hyp;
typedef struct {
    uint8_t t[ML];
    uint8_t nv; char v[MAXV];
    uint8_t nh; Hyp h[MAXH];
} Goal;
/* Only the first goal lies in the work RAM. The others wait in bank 0 of the cartridge RAM, behind the elaborator's work space (elab.h): WG(i), i from 1 on.
   Whoever goes there switches the cartridge RAM on (close_goal, insert_goal_after_first and ENTER in elab.c do) and leaves it on; execute in main.c
   switches it off */
#ifdef __SDCC
typedef struct { uint8_t ng; Goal g[1]; uint32_t feat; uint8_t blame; } State;   /* feat: style features used so far; blame: the automation that cost the style marks (its number; claude's if that was used), or 0 */
#define WG_ADDR 0xB420
#define WG(i) ((Goal *)WG_ADDR + ((i) - 1))
#else
typedef struct { uint8_t ng; Goal g[MAXG]; uint32_t feat; uint8_t blame; } State;
#define WG(i) (&st.g[i])
#endif
#define GOAL_LEN(p) ((uint16_t)((uint8_t *)&(p)->h[(p)->nh] - (uint8_t *)(p)))        /* as much of a goal as there is */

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
uint16_t num_val(const uint8_t *e);              /* the number at e (ISNUM) */
uint8_t num_put(uint8_t *o, uint16_t v);        /* writes it, returns its length */
uint8_t is_term_head(uint8_t t);
uint8_t eq_bytes(const uint8_t *a, const uint8_t *b) BANKED;

/* rules: the hypotheses, then the lemmas */
extern uint8_t nrules, nshown;      /* the first nshown are in sight, the rest is put away in the library */
void build_rules(void) BANKED;
const char *rule_name(uint8_t ri) BANKED;
const uint8_t *rule_stmt(uint8_t ri) BANKED;
extern uint8_t rule_is_lemma[];
extern uint8_t rule_idx[];
void avoid_capture(uint8_t *e, const uint8_t *in, uint8_t inl, const uint8_t *r, uint8_t rl) BANKED;

uint8_t t_rfl(void) BANKED;
uint8_t t_intro(void) BANKED;
uint8_t t_intros(void) BANKED;
uint8_t t_symm(uint8_t loc) BANKED;
uint8_t t_induction(char v, char gen) BANKED;
uint8_t t_cases(uint8_t target) BANKED;
uint8_t t_obtain(uint8_t k) BANKED;
uint8_t t_clear(uint8_t k) BANKED;
uint8_t t_use(const uint8_t *term) BANKED;
uint8_t t_left(uint8_t right) BANKED;
uint8_t t_contrapose(uint8_t hi) BANKED;
uint8_t t_have_prop(const uint8_t *p) BANKED;
uint8_t t_tauto(void) BANKED;
uint8_t t_xyzzy(void) BANKED;
uint8_t t_by_cases(const uint8_t *p) BANKED;
uint8_t t_strong(char v) BANKED;
/* shop tactics (shop.c) */
uint8_t t_constructor(void) BANKED;
uint8_t t_exfalso(void) BANKED;
uint8_t t_norm_num(uint8_t loc) BANKED;
uint8_t t_ring(void) BANKED;
uint8_t t_claude(void) BANKED;
/* a configured tactic (main.c) */
typedef struct { uint8_t t, rev, loc, nth, k; char v, gen; uint8_t term[ML]; } TacCfg;
extern TacCfg cf;
uint8_t term_text(uint8_t *out, uint8_t max) BANKED;            /* main.c */
uint8_t render_to(const uint8_t *e, uint8_t *out, uint8_t max) BANKED;
/* step log (shop.c) */
void step_text(uint8_t repeat) BANKED;
void new_name(char *out) BANKED;          /* of the next new fact: h2, h3, ... h10 */
void log_step(uint8_t xyzzy, uint8_t ng) BANKED;
/* undo snapshots (shop.c) */
void undo_reset(void) BANKED;
void push_undo(void) BANKED;
uint8_t pop_undo(void) BANKED;
void drop_undo(void) BANKED;

uint8_t goal_sorted_vars(char *out) BANKED;

void close_goal(void) BANKED;
uint8_t cur_level_g(void);
#endif
