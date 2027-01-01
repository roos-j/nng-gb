/* Looks for a proof shorter than par in every level, by a depth-first search with the tactics everybody has. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "engine.h"
#include "elab.h"
#include "data.h"
uint8_t lemma_away(uint8_t i) { return 0; }      /* (the library: everything is equipped) */
ModeMem MM; uint8_t cur_level; uint8_t dn[256];
uint8_t x_exact(void),x_have(void),x_apply(uint8_t),x_rw(uint8_t,uint8_t,uint8_t),x_trivial(void),x_decide(void);
static clock_t t1; static int timeout_;
#define HS (1<<22)
static uint64_t *ht; static uint64_t H(State*s,int rem){uint64_t h=1469598103934665603ull;
#define A(x) h=(h^(x))*1099511628211ull
 A(s->ng);for(int i=0;i<s->ng;i++){Goal*g=&s->g[i];A(g->nv);for(int k=0;k<g->nh;k++){int l=tlen(g->h[k].e);for(int j=0;j<l;j++)A(g->h[k].e[j]);A(99);}int l=tlen(g->t);for(int j=0;j<l;j++)A(g->t[j]);A(98);}return h;}
static uint8_t lem[NLEMMAS],nl;
static void head(int k,int r){TT->ntn=1;TT->tn[0].kind=k;TT->tn[0].ref=r;TT->tn[0].nargs=0;}
static int dfs(int rem);
static int try_(int r,State*s,int rem){ if(r!=E_OK){st=*s;return 0;} if(!st.ng){return 1;} int ok=rem>1&&dfs(rem-1); if(!ok)st=*s; return ok; }
static int dfs(int rem){
 if(timeout_||clock()>t1){timeout_=1;return 0;}
 if(st.ng>rem&&0)return 0;
 uint64_t h=H(&st,0)&~7ull; uint64_t*p=&ht[(h>>3)%HS]; if((*p&~7ull)==h&&(int)(*p&7)>=rem)return 0; *p=h|rem;
 State s=st; Goal*g=&st.g[0]; int i,l; int nh=g->nh;
#define T(x) if(try_((err_msg=0,(x)),&s,rem))return 1;
 T(t_rfl()) T(t_tauto()) T(x_trivial()) T(t_simp()) x_decide(); if(st.ng<s.ng){if(!st.ng)return 1; if(rem>1&&dfs(rem-1))return 1;} st=s;
 for(i=0;i<nh;i++){head(TK_HYP,i);T(x_exact())} 
 for(i=0;i<nl;i++){head(TK_LEM,lem[i]);T(x_exact())}
 if(rem==1){ for(i=0;i<nh;i++)T(t_cases(i)) return 0;}
 T(t_intro()) T(t_symm(0)) T(t_left(0)) T(t_left(1))
 for(i=0;i<nh+g->nv;i++)T(t_cases(i))
 for(i=0;i<g->nv;i++){T(t_induction(s.g[0].v[i],0)) for(int j=0;j<s.g[0].nv;j++)if(j!=i)T(t_induction(s.g[0].v[i],s.g[0].v[j]))}
 for(i=0;i<nh+nl;i++){ int k=i<nh?TK_HYP:TK_LEM,r=i<nh?i:lem[i-nh]; head(k,r); T(x_apply(0))
  for(l=1;l<=nh;l++)if(!(k==TK_HYP&&l==i+1)){head(k,r);T(x_apply(l))}
  for(int rv=0;rv<2;rv++)for(l=0;l<=nh;l++){ head(k,r);T(x_rw(rv,l,0)) head(k,r);T(x_rw(rv,l,2))
    /* repeat rw */ int n=0; while(n<30&&st.ng>=s.ng){State b=st;head(k,r);if(x_rw(rv,l,0)!=E_OK){st=b;break;}n++;} if(n>1){T(E_OK)} st=s; } }
 for(i=0;i<g->nv;i++){uint8_t b[4]={g->v[i],0};T(t_use(b))} {uint8_t b[2]={T_ZERO,0};T(t_use(b)) b[0]=NUM0+1;T(t_use(b))}
 for(i=0;i<nh;i++)T(t_contrapose(i))
 return 0;}
int main(int c,char**v){ int lo=atoi(v[1]),hi=atoi(v[2]); double sec=atof(v[3]); ht=malloc(HS*8); memset(dn,1,256); done_flags=dn; int base=0,bon=0;
 for(int L=lo;L<hi;L++){ const Level*lv=&levels[L]; cur_level=L; if(L==FLT_LEVEL)continue; nl=0; for(int i=0;i<NLEMMAS;i++)if(lemma_available(i,L))lem[nl++]=i;
  int best=lv->par; timeout_=0; t1=clock()+(clock_t)(sec*CLOCKS_PER_SEC);
  for(int d=1;d<lv->par&&d<7&&!timeout_;d++){ memset(ht,0,HS*8); memset(&st,0,sizeof st); st.ng=1; Goal*g=&st.g[0]; const uint8_t*hp=lv->hyps; memcpy(g->t,lv->goal,tlen(lv->goal)); g->nv=lv->nvars;memcpy(g->v,lv->vars,lv->nvars);g->nh=lv->nh;for(int i=0;i<lv->nh;i++){g->h[i].name[0]='h';g->h[i].name[1]='A'+i;memcpy(g->h[i].e,hp,tlen(hp));hp+=tlen(hp);}
   if(dfs(d)){best=d;break;} }
  int b=10*lv->diff; int gain=5*(lv->par-best)-b/2; int gain2=5*(lv->par-best); if(gain<0)gain=0; base+=b; bon+=gain; printf("%d %s par %d best %d diff %d  bonus %d..%d%s\n",L,lv->title,lv->par,best,lv->diff,gain,gain2,timeout_?" (time)":""); fflush(stdout);}
 return 0;}
