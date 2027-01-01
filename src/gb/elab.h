#ifndef ELAB_H
#define ELAB_H
#include <stdint.h>
#include <gb/gb.h>
#include "engine.h"

/* proof term tree, built by the editor (main.c) and checked by elab.c */
#define TK_HYP 1
#define TK_LEM 2
#define TK_HOLE 3
#define TK_NAT 4
#define MAXTN 14
#define MAXARG 6
#define HOLE_TOK 95
#define BTOK 0x7B   /* private bound-variable tokens of lemma types */
typedef struct { uint8_t kind, ref, nargs; uint8_t arg[MAXARG]; } TNode;
typedef struct {
    TNode tn[MAXTN]; uint8_t ntn;
    uint8_t numpool[96]; uint8_t numptr;
} TermTree;

typedef struct {
    uint8_t msub[26]; uint8_t mpool[240]; uint8_t mptr; uint8_t mnext; uint32_t natmask;
    uint8_t holes[4][ML]; uint8_t nholes;
    uint8_t tb[4][ML + 8]; uint8_t w[3][ML + 8];
    uint8_t tstack[200]; uint8_t tsp;
    uint8_t envA[8], envB[8], nenv;
    uint8_t rest[5][ML + 8]; uint8_t pcopy[4][ML + 8]; uint8_t buf[ML + 8];
    Goal base;
    uint8_t lst[3][ML]; uint8_t ty0[ML + 8], tmp[ML + 8];
    uint8_t lhs[ML + 8], rhs[ML + 8], li[ML + 8], ri[ML + 8], out[ML + 8];
    uint8_t sm[26]; uint8_t sm2[26];
} ElabState;
#include "modemem.h"
#define TT ((TermTree *)MM.p.scratch)
/* elaboration workspace lives in cartridge RAM bank 0 above the save files */


/* preview for the editor: kind of input at position slot of node (0 none, 1 number, 2 proof),
   its expected type, and the type of the whole node so far. returns 0 if the term is ill-typed. */
uint8_t elab_preview(uint8_t node, uint8_t slot, uint8_t *kind, uint8_t *slot_type, uint8_t *result) BANKED;
uint8_t x_exact(void) BANKED;
uint8_t x_apply(uint8_t loc) BANKED;
uint8_t x_rw(uint8_t rev, uint8_t loc, uint8_t nth) BANKED;
uint8_t x_have(void) BANKED;
uint8_t x_specialize(void) BANKED;
uint8_t x_trivial(void) BANKED;
uint8_t x_decide(void) BANKED;
uint8_t x_assumption(void) BANKED;
uint8_t x_contradiction(void) BANKED;
#endif
