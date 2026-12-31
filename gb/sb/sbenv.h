/* generated */
#include <stdint.h>
#define SB_NNODES 5058
#define SB_NNAMES 591
#define SB_NDECLS 468
#define SB_NNOTATIONS 22
#define SB_NODES_BANK 43
#define SB_NODES_LEN 40464
#define SB_NAMES_BANK 46
#define SB_NAMES_LEN 7104
#define SB_DECLS_BANK 47
#define SB_DECLS_LEN 5654
#define SB_LITS_BANK 48
#define SB_LITS_LEN 1
extern const uint16_t sb_name_off[];
extern const uint16_t sb_decl_off[];
extern const uint16_t sb_name_hash[];
#define SB_RNH 2048
extern const uint8_t sb_notations[];   /* SB_NNOTATIONS records of 6 bytes (Notation) */
extern const uint8_t sb_nodes_0[];
extern const uint8_t sb_nodes_1[];
extern const uint8_t sb_nodes_2[];
extern const uint8_t sb_names_0[];
extern const uint8_t sb_decls_0[];
extern const uint8_t sb_lits_0[];
#define SB_TABLES_BANK 49
#define SB_FIRST_CODE_BANK 50
extern const uint16_t sb_name_decl[];
extern const uint8_t sb_decl_mod[], sb_decl_ax[];
extern const uint16_t sb_axioms[];
extern const char sb_mod_name[][20];
extern const uint32_t sb_mod_mask[];
#define SB_NAXIOMS 4
#define SB_NMODULES 17
#define MOD_PRELUDE 0
#define MOD_LOGIC 1
#define MOD_NAT 2
#define MOD_MYNAT 3
#define MOD_ARITH 4
#define MOD_GAME 5
#define MOD_TUTORIAL 6
#define MOD_ADDITION 7
#define MOD_MULTIPLICATION 8
#define MOD_POWER 9
#define MOD_IMPLICATION 10
#define MOD_ALGORITHM 11
#define MOD_ADVADDITION 12
#define MOD_LESSOREQUAL 13
#define MOD_ADVMULTIPLICATION 14
#define MOD_DIVISIBILITY 15
#define MOD_PRIME 16
/* well-known names */
#define N_Eq 24
#define N_Eq_refl 26
#define N_Eq_symm 32
#define N_Eq_mpr 40
#define N_Eq_mp 42
#define N_Eq_rec 27
#define N_congrArg 35
#define N_propext 97
#define N_Iff 74
#define N_Iff_refl 88
#define N_Iff_symm 90
#define N_HEq 45
#define N_HEq_refl 46
#define N_Ne 43
#define N_Ne_symm 44
#define N_False 9
#define N_False_elim 15
#define N_True 0
#define N_True_intro 1
#define N_And 49
#define N_Exists 91
#define N_sorryAx 98
#define N_Nat 146
#define N_Nat_zero 147
#define N_Nat_succ 148
#define N_PProd 106
#define N_PProd_mk 107
#define N_PUnit 99
#define N_PUnit_unit 100
#define N_Prod 125
#define N_Prod_mk 126
#define N_Bool 135
#define N_Bool_true 137
#define N_Bool_false 136
#define N_Quot 242
#define N_Not 12
#define N_Or 67
#define N_Or_inl 68
#define N_Or_inr 69
#define N_Or_elim 281
#define N_And_intro 50
#define N_And_left 64
#define N_And_right 66
#define N_Iff_intro 75
#define N_Iff_mp 86
#define N_Iff_mpr 87
#define N_congr 265
#define N_Eq_trans 33
#define N_Classical_em 279
#define N_Classical_byContradiction 280
#define N_Tauto_imp 282
#define N_Tauto_not_and 283
#define N_Tauto_not_imp 284
#define N_of_eq_true 285
#define N_eq_true 286
#define N_eq_false 287
#define N_Nat_ne_of_beq 301
#define N_Nat_beq 182
#define N_Nat_add 161
#define N_Nat_mul 169
#define N_Nat_pow 172
#define N_MyNat 322
#define N_MyNat_zero 323
#define N_MyNat_succ 324
#define N_MyNat_ofNat 331
#define N_MyNat_add 334
#define N_MyNat_mul 337
#define N_MyNat_pow 340
#define N_MyNat_fact 473
#define N_MyNat_pred 462
#define N_MyNat_ofNat_add 355
#define N_MyNat_ofNat_mul 356
#define N_MyNat_ofNat_pow 357
#define N_MyNat_ofNat_ne 362
#define N_MyNat_induction_on 352
#define N_MyNat_cases_on 354
#define N_MyNat_strong_rec 480
#define N_eq_self 288
#define N_ne_self 299
#define N_and_true 289
#define N_true_and 290
#define N_and_false 291
#define N_false_and 292
#define N_or_true 293
#define N_true_or 294
#define N_or_false 295
#define N_false_or 296
#define N_not_true 297
#define N_not_false 298
#define N_MyNat_add_zero 343
#define N_MyNat_zero_add 490
#define N_Nat_add_zero 310
#define N_Nat_zero_add 312
#define N_MyNat_add_assoc 493
#define N_MyNat_add_left_comm 526
#define N_MyNat_add_comm 492
#define N_Nat_add_assoc 315
#define N_Nat_add_left_comm 365
#define N_Nat_add_comm 314
