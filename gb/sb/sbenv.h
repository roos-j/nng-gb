/* generated */
#include <stdint.h>
#define SB_NNODES 5048
#define SB_NNAMES 586
#define SB_NDECLS 463
#define SB_NNOTATIONS 21
#define SB_NODES_BANK 43
#define SB_NODES_LEN 40384
#define SB_NAMES_BANK 46
#define SB_NAMES_LEN 7036
#define SB_DECLS_BANK 47
#define SB_DECLS_LEN 5604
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
#define N_Eq 23
#define N_Eq_refl 25
#define N_Eq_symm 31
#define N_Eq_mpr 39
#define N_Eq_mp 41
#define N_Eq_rec 26
#define N_congrArg 34
#define N_propext 95
#define N_Iff 73
#define N_Iff_refl 87
#define N_Iff_symm 88
#define N_HEq 44
#define N_HEq_refl 45
#define N_Ne 42
#define N_Ne_symm 43
#define N_False 8
#define N_False_elim 14
#define N_True 0
#define N_True_intro 1
#define N_And 48
#define N_Exists 89
#define N_sorryAx 96
#define N_Nat 144
#define N_Nat_zero 145
#define N_Nat_succ 146
#define N_PProd 104
#define N_PProd_mk 105
#define N_PUnit 97
#define N_PUnit_unit 98
#define N_Prod 123
#define N_Prod_mk 124
#define N_Bool 133
#define N_Bool_true 135
#define N_Bool_false 134
#define N_Quot 239
#define N_Not 11
#define N_Or 66
#define N_Or_inl 67
#define N_Or_inr 68
#define N_Or_elim 278
#define N_And_intro 49
#define N_And_left 63
#define N_And_right 65
#define N_Iff_intro 74
#define N_Iff_mp 85
#define N_Iff_mpr 86
#define N_congr 262
#define N_Eq_trans 32
#define N_Classical_em 276
#define N_Classical_byContradiction 277
#define N_Tauto_imp 279
#define N_Tauto_not_and 280
#define N_Tauto_not_imp 281
#define N_of_eq_true 282
#define N_eq_true 283
#define N_eq_false 284
#define N_Nat_ne_of_beq 298
#define N_Nat_beq 180
#define N_Nat_add 159
#define N_Nat_mul 167
#define N_Nat_pow 170
#define N_MyNat 319
#define N_MyNat_zero 320
#define N_MyNat_succ 321
#define N_MyNat_ofNat 328
#define N_MyNat_add 331
#define N_MyNat_mul 334
#define N_MyNat_pow 337
#define N_MyNat_fact 470
#define N_MyNat_pred 459
#define N_MyNat_ofNat_add 352
#define N_MyNat_ofNat_mul 353
#define N_MyNat_ofNat_pow 354
#define N_MyNat_ofNat_ne 359
#define N_MyNat_induction_on 349
#define N_MyNat_cases_on 351
#define N_MyNat_strong_rec 477
#define N_eq_self 285
#define N_ne_self 296
#define N_and_true 286
#define N_true_and 287
#define N_and_false 288
#define N_false_and 289
#define N_or_true 290
#define N_true_or 291
#define N_or_false 292
#define N_false_or 293
#define N_not_true 294
#define N_not_false 295
#define N_MyNat_add_zero 340
#define N_MyNat_zero_add 487
#define N_Nat_add_zero 307
#define N_Nat_zero_add 309
#define N_MyNat_add_assoc 490
#define N_MyNat_add_left_comm 523
#define N_MyNat_add_comm 489
#define N_Nat_add_assoc 312
#define N_Nat_add_left_comm 362
#define N_Nat_add_comm 311
