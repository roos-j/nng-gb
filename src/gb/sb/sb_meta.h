/* Metavariables, instantiation and unification (port of src/reference/sandbox/meta.py). */
#ifndef SB_META_H
#define SB_META_H
#include "sb.h"

#define MK_NATURAL 0
#define MK_SYNTH 1
#define MV_NONE 0xFFFF

void meta_reset(void) BANKED;                       /* start of a command */
E meta_new(E type, E ctx, uint8_t kind, uint16_t name) BANKED;   /* ctx: list of fvars, newest first */
E meta_new_lmvar(void) BANKED;
E meta_new_level_list(uint8_t n) BANKED;            /* n fresh level mvars */
uint16_t mv_id(E m) BANKED;                         /* id of an MVAR node, MV_NONE otherwise */
E meta_mtype(uint16_t id) BANKED;                   /* instantiated type */
E meta_mtype_raw(uint16_t id) BANKED;
E meta_mctx(uint16_t id) BANKED;
uint8_t meta_kind(uint16_t id) BANKED;
uint16_t meta_name(uint16_t id) BANKED;
void meta_set_name(uint16_t id, uint16_t name) BANKED;
void meta_set_kind(uint16_t id, uint8_t k) BANKED;
void meta_set_type(uint16_t id, E t) BANKED;        /* (trailed) used by change/show */
uint8_t meta_assigned(uint16_t id) BANKED;
uint8_t meta_is_delayed(uint16_t id) BANKED;
void meta_assign(uint16_t id, E v) BANKED;
void meta_set_delayed(uint16_t id, E fvars, E target) BANKED;     /* fvars oldest first */
uint8_t meta_delayed_get(uint16_t id, E *fvars, E *target) BANKED;
uint16_t meta_save(void) BANKED;
void meta_restore(uint16_t mark) BANKED;
E meta_inst(E e) BANKED;
E meta_inst_level(E l) BANKED;
E meta_beta(E f, uint8_t n, const E *args) BANKED;
uint8_t meta_has_mvar(E e) BANKED;
/* unassigned mvars of e (through delayed assignments), in order of first occurrence */
uint8_t meta_unassigned(E e, uint16_t *out, uint8_t max) BANKED;
uint8_t meta_direct_mvars(E e, uint16_t *out, uint8_t max) BANKED;
uint8_t meta_unify_level(E a, E b) BANKED;
void meta_solve_postponed(void) BANKED;
E meta_whnf(E e) BANKED;
E meta_whnf_core(E e) BANKED;
E meta_infer(E e) BANKED;
uint8_t meta_is_prop(E t) BANKED;
uint8_t meta_is_proof(E e) BANKED;
uint8_t meta_level_has_mvar(E l) BANKED;
uint8_t list_has(E list, E x) BANKED;
uint8_t list_len(E list) BANKED;
extern uint8_t meta_reducible_only;
extern uint16_t meta_nmv;
#endif
