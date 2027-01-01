/* tauto, decide, simp and the game's other tactics (sb_auto.c bank 47, sb_auto2.c 45, sb_simp.c 46; port of src/reference/sandbox/auto.py) */
#ifndef SB_AUTO_H
#define SB_AUTO_H
#include "sb_elab.h"
#include "sb_meta.h"
/* a proposition as tauto sees it */
enum { V_ATOM, V_NOT, V_AND, V_OR, V_IFF, V_TRUE, V_FALSE, V_EQ, V_IMP };
typedef struct { uint8_t k; E a, b, ty, lv; } View;      /* V_NOT: a. V_EQ: ty, a, b, lv the list of levels */
void au_view(E t, View *v) BANKED;
E au_c(uint16_t name) BANKED;                            /* a constant without levels */
E au_c1(uint16_t name) BANKED;                           /* with level 1 */
E au_c11(uint16_t name) BANKED;
E au_not(E p) BANKED;
uint8_t au_eq_num(const View *v, E *pf) BANKED;          /* a = b of numbers: 1 a proof, 2 a proof of its negation, 0 neither */
E au_value(E e, E *pf) BANKED;                           /* a number without variables: the literal n and a proof of e = ofNat n (NONE if e is that); NONE */
E au_false_elim(E goal, E pf) BANKED;
E au_head_beta(E e) BANKED;
void au_tauto(void) BANKED;
void au_decide(void) BANKED;
void au_by_cases(Syn *t) BANKED;
void au_contrapose(Syn *t) BANKED;
void au_strong(Syn *t) BANKED;
void au_apply_at(Syn *t) BANKED;
uint8_t au_eliminate(uint16_t g, E x, uint16_t thm, S names, S gen, uint16_t *out) BANKED;   /* the new goals */
void au_simp(Syn *t, uint8_t ac) BANKED;
#define GAME_MODE ((SBS->modmask >> MOD_GAME) & 1)       /* rw and use do not try rfl at the end */
#endif
