/* Drafts: unfinished proofs that are kept when one leaves a level (draft.c) */
#ifndef DRAFT_H
#define DRAFT_H
#include <stdint.h>
#include <gb/gb.h>
extern uint8_t how;                              /* how the last step was carried out: 0 once, 1 again and again (repeat), 2 exact?, 3 apply? */
uint8_t draft_begin(uint8_t lvl) BANKED;         /* a level begins: is there a draft? Then its steps come from draft_next */
uint8_t draft_next(void) BANKED;                 /* the next step is in cf, the term tree and how; returns the tactic that was chosen in the list, 255: that was all */
uint8_t draft_redo(void) BANKED;                 /* carries out what exact? or apply? had found */
uint8_t draft_same(uint8_t r) BANKED;            /* r: what the step returned. Is the state what it was then? If not the draft ends here */
void draft_add(uint8_t tt) BANKED;               /* a step was made (the same places as above) */
void draft_pop(void) BANKED;                     /* it was undone */
void draft_restart(void) BANKED;
void draft_leave(void) BANKED;                   /* keeps what there is, in place of the level's older draft */
void draft_drop(uint8_t slot, uint8_t lvl) BANKED;      /* lvl 255: all of the file */
uint8_t draft_has(uint8_t lvl) BANKED;           /* of this file */
#endif
