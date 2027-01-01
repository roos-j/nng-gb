/* Sandbox globals live at the top of the shared mode memory (modemem.h), so they cost nothing in
   normal play; the sandbox stack sits right below them. */
#ifndef SBSTATIC_H
#define SBSTATIC_H
#include "../modemem.h"
#include "sb_elab.h"
#include "sb_ui.h"
#define S_MAXC 8
#define S_MAXF 6
#define S_MAXP 8
typedef struct {
    /* inductive declarations (sb_ind) */
    uint16_t I_name, c_names[S_MAXC];
    uint16_t c_types[S_MAXC], params[S_MAXP];
    uint16_t fields_of[S_MAXC][S_MAXF], ihs_of[S_MAXC][S_MAXF];
    uint8_t nf_of[S_MAXC], nih_of[S_MAXC], rec_ix[S_MAXC][S_MAXF];
    uint16_t rec_xs[S_MAXC][S_MAXF][2]; uint8_t rec_nx[S_MAXC][S_MAXF]; uint16_t rec_res[S_MAXC][S_MAXF];
} IndStatics;
typedef struct {
    /* sb_meta */
    uint16_t nlmv, ntrail; uint8_t ndel, npost; uint16_t *u_out; uint8_t u_max, u_n, u_deep;
    E ut, us; uint8_t udepth; E ap_ctx; const E *ap_args; uint8_t ap_n, ap_bad; uint16_t ap_m; uint8_t ar_heads;
    /* sb_elab */
    uint16_t sub_id[12]; E sub_val[12]; uint8_t nsub; uint16_t rs_fields[4]; uint8_t rs_nf; E lh_ty;
    uint16_t lm_ids[8]; uint8_t nlm; uint16_t used_lp[MAXLP]; uint8_t nused;
    /* sb_out */
    uint16_t log_top, cur_start, wp, wend; uint8_t nmsgs; char sbuf[48]; uint16_t pn_name[24]; uint8_t pn_suf[24], pnn;
    /* sb_rw */
    E ka_pat, ka_pf; uint8_t ka_ptag, ka_pn, ka_found; uint16_t ka_phead, ka_occ, ka_count;
    uint16_t rw_newg[8]; uint8_t rw_nnew; uint16_t dl_c; E dl_val, dl_lps;
    /* sb_match, sb_cmd, sb_cases */
    S cs_flat; uint8_t cs_isflat; E rr_below; char vbuf[24]; uint8_t vlen, eq_counter, neqv; uint32_t alts_used; uint16_t eq_vars[8]; CaseRes caseres[MAXCASES];
    /* sb_aux */
    uint16_t ind_name; Decl ind, rec; E ps[8], idx[4], mins[10], ms1, maj, res, below_c;
    E nc_ps[8], nc_P, nc_x, nc_y, nc_It, nc_V, nc_ilv, nc_lps, nc_Isort; uint8_t nc_np;
    /* sb_parse */
    Notation user_nt[24]; uint8_t n_user_nt;
    /* sb_big */
    uint16_t big_tp, big_pp;
    /* sb_cmd */
    uint16_t imported[6]; uint8_t nimported;
    /* bank-0 buffers (sb_mem.c, sb_uimem.c) */
    char errbuf[40], name_buf[48], ui_buf[64];
} SbVars;
typedef struct {
    SbVars v;
    uint16_t nat_ids[14]; uint8_t nat_ready;   /* sb_tc */
    uint32_t modmask;                          /* visible built-in modules (bit per module) */
    E tc_a[16], tc_b[16], tc_c[16];            /* type checker scratch (non-recursive uses only) */
    Sess ss;                                   /* elaborator session (per file) */
    EdState ed;                                /* editor (sb_ui) */
    union { IndStatics ind; ElabSt el; UiScratch ui; } u;    /* used at different times */
} SbStatics;
#define SBS ((SbStatics *)MM.raw)          /* at the start of the mode memory; the stack is above */
#define SS (SBS->ss)
#define EL (SBS->u.el)
#endif
