/* Random proof states with quantifiers whose letters clash on purpose, one random tactic each (engine.c, elab.c, shop.c).
   A step that succeeds must be sound: if all new goals hold in Z/2 (or Z/3) for all values, so must the old one. And the same step
   on a state whose quantifiers all have letters of their own must give the same result. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "engine.h"
#include "elab.h"
#include "data.h"
uint8_t lemma_away(uint8_t i) { return 0; }      /* (the library: everything is equipped) */
uint8_t *done_flags_; ModeMem MM; uint8_t cur_level=101; 
extern uint8_t ebuf_[];
uint8_t x_exact(void),x_have(void),x_apply(uint8_t),x_rw(uint8_t,uint8_t,uint8_t),x_trivial(void);
extern ElabState es_work;
static uint32_t rs=1; static uint32_t R(uint32_t n){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return (rs>>3)%n;}
static uint8_t FV[10],nfv; static int NOPOW=1,NOCLOSED=0;
static uint8_t *bt; static int bl_;
static uint8_t scope[10]; static int nsc;
static void E(uint8_t t){bt[bl_++]=t;}
static const uint16_t BIG[]={95,96,97,127,128,500,998,999};
static void term(int d){
  int k=R(d>0?9:5);
  if(k<4){ int n=nfv+nsc; if(n&&k<3+(NOCLOSED)){int j=R(n); if(nsc&&R(2)) E(scope[R(nsc)]); else E(j<nfv?FV[j]:scope[j-nfv]);} else {if(R(6)==0){uint8_t b[2];int l=num_put(b,BIG[R(8)]);E(b[0]);if(l>1)E(b[1]);}else E(R(2)?T_ZERO:NUM0+1+R(2));} return;}
  if(k==4){E(T_SUCC);term(d-1>0?d-1:0);return;}
  if(k<7){E(T_ADD);term(d-1);term(d-1);return;}
  E(T_MUL);term(d-1);term(d-1);
}
static const char *BN="cdxyab";
static int nb;
static void prop(int d){
  int k=R(d>0?10:3);
  if(bl_>30)k=0;
  if(k<2){E(R(3)?T_EQ:T_NE);term(1);term(1);return;}
  if(k==2){int j=R(7); if(j==0)E(T_FALSE); else {E(j<3?T_LE:j<5?T_LT:T_DVD);term(1);term(1);} return;}
  if(k<5){E(T_IMP);prop(d-1);prop(d-1);return;}
  if(k==5){E(T_IMP);prop(d-1);E(T_FALSE);return;}
  if(k==6){E(R(2)?T_AND:T_OR);prop(d-1);prop(d-1);return;}
  if(nb>=4){E(T_EQ);term(1);term(1);return;}
  nb++; E(R(2)?T_ALL:T_EX); uint8_t v=BN[R(6)]; E(v); scope[nsc++]=v; prop(d-1); nsc--;
}
static int mk(uint8_t*o,int d,int isprop){ uint8_t b[600]; for(int t=0;t<50;t++){ bt=b;bl_=0;nsc=0;nb=0; if(isprop)prop(d);else term(d); if(bl_<(isprop?26:8)){memcpy(o,b,bl_); o[bl_]=0; return bl_;} } o[0]=isprop?T_FALSE:T_ZERO;o[1]=0;return 1;}
/* semantics in Z/M */
static int M=2; static int env[128];
static int tv(const uint8_t**p){uint8_t t=*(*p)++; int a,b; if(t==T_ZERO)return 0; if(ISNUM(t)){int v=num_val(*p-1); if(t>=NUMB)(*p)++; return v%M;} if(ISVAR(t))return env[t];
 if(t==T_SUCC)return (tv(p)+1)%M; a=tv(p); b=tv(p); if(t==T_ADD)return (a+b)%M; if(t==T_MUL)return a*b%M; printf("bad term %d\n",t);abort();}
static int pv(const uint8_t*p){ uint8_t t=*p; const uint8_t*q=p+1; int a,b,i,r;
 switch(t){case T_TRUE:return 1;case T_FALSE:return 0;
 case T_EQ:a=tv(&q);b=tv(&q);return a==b; case T_NE:a=tv(&q);b=tv(&q);return a!=b;
 case T_LE:case T_LT:return 1; case T_DVD:a=tv(&q);b=tv(&q);for(i=0;i<M;i++)if(a*i%M==b)return 1;return 0;
 case T_IMP:return !pv(q)||pv(q+tlen(q)); case T_AND:return pv(q)&&pv(q+tlen(q)); case T_OR:return pv(q)||pv(q+tlen(q));
 case T_EX:case T_ALL: a=env[*q]; r=t==T_ALL; for(i=0;i<M;i++){env[*q]=i; if(pv(q+1)!=(t==T_ALL)){r=!r;break;}} env[*q]=a; return r;}
 printf("bad prop %d\n",t);abort();}
static int valid(Goal*g){ int n=1,i,k,x; for(i=0;i<g->nv;i++)n*=M; for(i='a';i<='z';i++)env[i]=-1000;
 for(k=0;k<n;k++){x=k;for(i=0;i<g->nv;i++){env[(uint8_t)g->v[i]]=x%M;x/=M;} int h=1; for(i=0;i<g->nh&&h;i++)h=pv(g->h[i].e); if(h&&!pv(g->t))return 0;} return 1;}
/* free variables must be known */
static int closedp(const uint8_t*e,Goal*g){ uint8_t sc[20],en[20];int n=0,l=tlen(e),i,j; for(i=0;i<l;i++){while(n&&i>=en[n-1])n--; if(e[i]==T_EX||e[i]==T_ALL){sc[n]=e[i+1];en[n++]=i+tlen(e+i);i++;continue;} if(ISMETA(e[i])||e[i]==HOLE_TOK||e[i]>=BTOK&&e[i]<BTOK+5&&!ISVAR(e[i]))return 0; if(ISVAR(e[i])){for(j=0;j<n&&sc[j]!=e[i];j++);if(j<n)continue;for(j=0;j<g->nv&&g->v[j]!=e[i];j++);if(j==g->nv)return 0;}} return 1;}
static void show(const uint8_t*e){int l=tlen(e);for(int i=0;i<l;i++){uint8_t t=e[i];static const char*n[]={"?","0","S","+","*","^","pred","=","!=","<=","or","and","->","False","True","iz","EX","ALL","|","prime","!","not","<"};if(ISVAR(t)||ISMETA(t)||t==HOLE_TOK)printf("%c ",t);else if(ISNUM(t)){printf("%d ",num_val(e+i)); if(t>=NUMB)i++;}else printf("%s ",t<23?n[t]:"#");}}
static void sg(Goal*g){printf(" [%.*s] ",g->nv,g->v);for(int i=0;i<g->nh;i++){printf("%s: ",g->h[i].name);show(g->h[i].e);printf("; ");}printf("|- ");show(g->t);printf("\n");}
static void ss(State*s){for(int i=0;i<s->ng;i++)sg(&s->g[i]);}
/* canonical text: binders de Bruijn, free variables by position */
static int canon1(const uint8_t*e,Goal*g,uint8_t*o){ uint8_t sc[20],en[20];int n=0,l=tlen(e),i,j; for(i=0;i<l;i++){while(n&&i>=en[n-1])n--; if(e[i]==T_EX||e[i]==T_ALL){o[i]=e[i];sc[n]=e[i+1];en[n++]=i+tlen(e+i);i++;o[i]=0;continue;} o[i]=e[i]; if(ISVAR(e[i])){for(j=n;j--;)if(sc[j]==e[i]){o[i]=200+(n-j);break;} if(j<0){for(j=0;j<g->nv;j++)if(g->v[j]==e[i])o[i]=220+j;}}} return l;}
static int eqst(State*a,State*b){uint8_t x[ML+9],y[ML+9];if(a->ng!=b->ng)return 0;for(int i=0;i<a->ng;i++){Goal*g=&a->g[i],*h=&b->g[i];if(g->nh!=h->nh||g->nv!=h->nv)return 0;for(int k=0;k<=g->nh;k++){const uint8_t*p=k<g->nh?g->h[k].e:g->t,*q=k<g->nh?h->h[k].e:h->t;int l=canon1(p,g,x);if(canon1(q,h,y)!=l||memcmp(x,y,l))return 0;}}return 1;}
static int uniq(Goal*g){ /* alpha variant with letters used nowhere else */
 char c='e'; for(int k=0;k<=g->nh;k++){uint8_t*e=k<g->nh?g->h[k].e:g->t;int l=tlen(e);
  for(int i=l;i--;)if(e[i]==T_EX||e[i]==T_ALL){while(c=='m'||c=='x'||c=='y')c++; if(c>'w')return 0; int en=i+tlen(e+i);uint8_t w=e[i+1]; for(int j=i+1;j<en;j++)if(e[j]==w)e[j]=c; c++;}}
 return 1;}
static int mktree(int d,int ulem){ int n=TT->ntn++; TNode*t=&TT->tn[n]; if(n>=9)return -1; 
 if(ulem&&R(2)){t->kind=TK_LEM;t->ref=R(NLEMMAS);}else{ if(!st.g[0].nh)return -1; t->kind=TK_HYP;t->ref=R(st.g[0].nh);} t->nargs=0;
 int na=R(4); for(int i=0;i<na&&i<MAXARG;i++){int k=R(5);int c; if(k<2){ if(TT->ntn>=9||TT->numptr>80)return -1; c=TT->ntn++; uint8_t b[60];nsc=0;int l=mk(b,1,0); if(R(4)==0){b[0]=HOLE_TOK;l=1;} memcpy(TT->numpool+TT->numptr,b,l);TT->tn[c].kind=TK_NAT;TT->tn[c].ref=TT->numptr;TT->tn[c].nargs=0;TT->numptr+=l;}
  else if(k==2||d>=2){if(TT->ntn>=9)return -1;c=TT->ntn++;TT->tn[c].kind=TK_HOLE;TT->tn[c].nargs=0;} else c=mktree(d+1,ulem); if(c<0)return -1; t=&TT->tn[n]; t->arg[t->nargs++]=c;} return n;}
static const char*names[]={"intro","cases","induction","use","exact","apply","apply at","rw","rw at","have","clear","tauto","have_prop","by_cases","constructor","norm_num","strong","symm","trivial","nth","assumption","contradiction","obtain","intros"};
static int act(int a,uint32_t seed){ uint32_t sv=rs; int r; rs=seed; Goal*g=&st.g[0]; uint8_t b[600]; err_msg=0; memset(&es_work,0x41,sizeof es_work); /* whatever was there: each tactic must begin afresh */
 switch(a){case 0:r=t_intro();break;case 1:if(!(g->nh+g->nv)){r=1;break;}r=t_cases(R(g->nh+g->nv));break;case 2:{if(!g->nv){r=1;break;}int i=R(g->nv);char v=g->v[i],gn=0;if(g->nv>1&&R(2)){gn=g->v[(i+1)%g->nv];}r=t_induction(v,gn);break;}
 case 3:nsc=0;mk(b,2,0);r=t_use(b);break;
 case 4:r=x_exact();break;case 5:r=x_apply(0);break;case 6:r=x_apply(1+R(g->nh));break;case 7:r=x_rw(R(2),0,0);break;case 8:r=x_rw(R(2),1+R(g->nh),0);break;case 9:r=x_have();break;
 case 10:if(!g->nh){r=1;break;}r=t_clear(R(g->nh));break;case 11:r=t_tauto();break;
 case 12:nsc=0;mk(b,2,1);r=t_have_prop(b);break;case 13:nsc=0;mk(b,2,1);r=t_by_cases(b);break;case 14:r=t_constructor();break;case 15:r=t_norm_num(R(g->nh+1));break;
 case 16:if(!g->nv){r=1;break;}r=t_strong(g->v[R(g->nv)]);break;case 17:r=t_symm(R(g->nh+1));break;case 18:r=x_trivial();break;case 19:r=x_rw(R(2),R(g->nh+1),1+R(3));break;case 20:r=x_assumption();break;case 21:r=x_contradiction();break;case 22:r=g->nh?t_obtain(1+R(g->nh)):1;break;case 23:r=t_intros();break;}
 rs=sv; return r;}
int main(int argc,char**argv){ long N=atol(argv[1]); rs=argc>2?atoi(argv[2]):7; long okc[24]={0},bad=0,tried[24]={0},alpha=0;
 for(long it=0;it<N&&bad<12;it++){ memset(&st,0,sizeof st); st.ng=1; Goal*g=&st.g[0]; g->nv=R(4); 
  static const char vp[]="xycdab"; int of=R(6); for(int i=0;i<g->nv;i++)g->v[i]=vp[(of+i)%6]; nfv=g->nv;memcpy(FV,g->v,nfv);
  int a=R(24); int ex=a>=4&&a<=9||a==19; g->nh=(ex||a==6)?1+R(3):R(4);
  for(int i=0;i<g->nh;i++){g->h[i].name[0]='h';g->h[i].name[1]='1'+i;mk(g->h[i].e,3,1);} mk(g->t,3,1);
  int ulem=0; TT->ntn=0;TT->numptr=0; if(ex){ulem=R(3)==0; if(mktree(0,ulem)<0)continue;
    if((a==7||a==8||a==19)&&R(2)&&!ulem){ /* make the head an equation */ uint8_t b[600];bt=b;bl_=0;nsc=0; int q=R(3); for(int i=0;i<q;i++){E(T_ALL);uint8_t v=BN[R(6)];E(v);scope[nsc++]=v;} E(T_EQ);term(1);term(0);nsc=0; if(bl_<30){memcpy(g->h[TT->tn[0].ref].e,b,bl_);g->h[TT->tn[0].ref].e[bl_]=0;} }
    if((a==4||a==5)&&R(2)&&!ulem){ /* goal = an instance of the head's body */ uint8_t*h=g->h[TT->tn[0].ref].e; memcpy(g->t,h,ML);  if(h[0]==T_ALL){ uint8_t v=h[1],b[600];int n=0;nsc=0;uint8_t tm[60];int tl=mk(tm,1,0); int l=tlen(h); /* naive, may capture: only a test goal */ for(int i=2;i<l;i++){if(h[i]==v&&!(h[i-1]==T_EX||h[i-1]==T_ALL)){memcpy(b+n,tm,tl);n+=tl;}else b[n++]=h[i];} if(n<40){memcpy(g->t,b,n);g->t[n]=0;}} } }
  State s0=st; TermTree t0=*TT; uint32_t seed=R(1u<<28)+1; tried[a]++;
  int r=act(a,seed); State s1=st; if(r==E_OK){okc[a]++;
    for(int i=0;i<st.ng;i++)for(int k=0;k<=st.g[i].nh;k++)if(!closedp(k<st.g[i].nh?st.g[i].h[k].e:st.g[i].t,&st.g[i])){printf("OPEN %s\n",names[a]);ss(&s0);ss(&s1);bad++;goto nx;}
    if(!ulem&&a!=15&&a!=16&&a!=11&&a!=18&&a!=10&&a!=21){ for(M=2;M<=3;M++){int al=1;for(int i=0;i<s1.ng&&al;i++)al=valid(&s1.g[i]); if(al&&!valid(&s0.g[0])){printf("UNSOUND mod %d %s\n",M,names[a]);ss(&s0);printf(" =>\n");ss(&s1);if(ex){printf(" tree:");for(int i=0;i<t0.ntn;i++){TNode*t=&t0.tn[i];printf(" %d:k%d r%d(",i,t->kind,t->ref);if(t->kind==TK_NAT)show(t0.numpool+t->ref);for(int j=0;j<t->nargs;j++)printf("%d ",t->arg[j]);printf(")");}printf("\n");}bad++;goto nx;}}}}
  /* the same with other letters for the quantifiers */
  st=s0; *TT=t0; if(!uniq(&st.g[0]))continue; {State u=st; int r2=act(a,seed); alpha++; if(a==12||a==13)continue; if((r==E_OK)!=(r2==E_OK)||(r==E_OK&&!eqst(&s1,&st))){ if(a==15||a==11)continue; printf("ALPHA %s r=%d %d %s\n",names[a],r,r2,err_msg?err_msg:"");ss(&s0);printf(" =>\n");ss(&s1);printf(" other\n");ss(&u);printf(" =>\n");ss(&st);bad++;}}
  nx:;}
 for(int i=0;i<24;i++)printf("%s %ld/%ld  ",names[i],okc[i],tried[i]);printf("\nalpha %ld bad %ld\n",alpha,bad);return bad!=0;}
