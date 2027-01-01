/* simp.c on the host: one problem per line, "nv v.. nh (len e..).. len goal.. n (ref rev).. loc" as numbers; answers the error or the result */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "engine.h"
#include "data.h"
uint8_t lemma_away(uint8_t i) { return 0; }      /* (the library: everything is equipped) */
#include "simp.h"
ModeMem MM; uint8_t cur_level = 100; TacCfg cf;
extern const uint8_t *done_flags;
static int rd(void) { int x; if (scanf("%d", &x) != 1) return -1; return x; }
int main(int argc, char **argv) {
    if (argc > 1) shop_owned = atoi(argv[1]) << OWN_PACK1;           /* the simp packs: 1, 2, 3 both */
    static uint8_t all[NLEVELS]; memset(all, 1, sizeof all); done_flags = all;
    for (int nv; (nv = rd()) >= 0;) {
        memset(&st, 0, sizeof st); st.ng = 1; Goal *g = &st.g[0]; memset(&cf, 0, sizeof cf);
        g->nv = nv; for (int i = 0; i < nv; i++) g->v[i] = rd();
        g->nh = rd(); for (int i = 0; i < g->nh; i++) { g->h[i].name[0] = 'h'; int l = rd(); for (int j = 0; j < l; j++) g->h[i].e[j] = rd(); }
        int l = rd(); for (int j = 0; j < l; j++) g->t[j] = rd();
        cf.term[0] = rd(); for (int i = 1; i <= cf.term[0]; i++) { cf.term[i] = rd(); cf.nth |= rd() << (i - 1); }
        int loc = rd(); err_msg = 0;
        uint8_t r = loc == 99 ? t_simp_all() : t_simp(loc);
        if (r) { printf("E %s\n", err_msg ? err_msg : "?"); continue; }
        if (!st.ng) { printf("solved\n"); continue; }
        if (loc == 99) { for (int j = 0; j <= g->nh; j++) { uint8_t *e = j < g->nh ? g->h[j].e : g->t; for (int i = 0; i < tlen(e); i++) printf("%d ", e[i]); printf("0 "); } printf("\n"); continue; }
        uint8_t *e = loc ? g->h[loc - 1].e : g->t; for (int i = 0; i < tlen(e); i++) printf("%d ", e[i]);
        printf("\n");
    }
    return 0;
}
