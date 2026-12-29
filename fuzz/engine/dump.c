/* Random states, one random tactic each, and what the engine makes of it, as text for lean.py: dump N SEED */
#define main fuzz_main
#include "fuzz.c"
#undef main
uint8_t t_exfalso(void);
static void hx(const uint8_t*e,int l){ if(!l)printf("-"); for(int i=0;i<l;i++)printf("%02x",e[i]); }
static void dg(Goal*g){ printf(" G %.*s %d",g->nv?g->nv:1,g->nv?g->v:"-",g->nh); for(int i=0;i<g->nh;i++){printf(" %s ",g->h[i].name);hx(g->h[i].e,tlen(g->h[i].e));} printf(" ");hx(g->t,tlen(g->t)); }
static void tree(int i){ TNode*t=&TT->tn[i]; printf("(%d %d ",t->kind,t->ref); if(t->kind==TK_NAT){const uint8_t*e=TT->numpool+t->ref;hx(e,e[0]==HOLE_TOK?1:tlen(e));} for(int j=0;j<t->nargs;j++)tree(t->arg[j]); printf(")"); }
static int eqhead(uint8_t*h){ uint8_t b[600];bt=b;bl_=0;nsc=0; int q=R(3); for(int i=0;i<q;i++){E(T_ALL);uint8_t v=BN[R(6)];E(v);scope[nsc++]=v;} E(R(8)?T_EQ:T_NE);term(R(3));term(R(2));nsc=0; if(bl_<30){memcpy(h,b,bl_);h[bl_]=0;return 1;} return 0;}
uint8_t x_specialize(void); uint8_t x_trivial(void);
static int hv(int c){return c<='9'?c-'0':c-'a'+10;}
static int unhex(const char*h,uint8_t*o){int n=0; if(*h!='-')for(;h[0]&&h[1];h+=2)o[n++]=hv(h[0])<<4|hv(h[1]); o[n]=0; return n;}
static const char*P; static int num_(void){int v=0; while(*P>='0'&&*P<='9')v=v*10+*P++-'0'; while(*P==' ')P++; return v;}
static int rd(void){ int n=TT->ntn++; TNode*t=&TT->tn[n]; P++; t->kind=num_(); t->ref=num_(); t->nargs=0; char h[200]; int k=0; while(*P!='('&&*P!=')')h[k++]=*P++; h[k]=0; if(k){t->ref=TT->numptr; TT->numptr+=unhex(h,TT->numpool+TT->numptr);} while(*P=='('){int c=rd(); t=&TT->tn[n]; t->arg[t->nargs++]=c;} P++; return n;}
/* the same line as below up to R, from outside */
static int from_stdin(void){ static char L[9000], w[64][400]; uint8_t b[600]; while(fgets(L,sizeof L,stdin)){ static char K[9000]; strcpy(K,L); K[strcspn(K,"\n")]=0; int a,p1,p2,p3,k=0,m; char*q=strstr(L," S G ")+1; memset(&st,0,sizeof st); st.ng=1; Goal*g=&st.g[0];
  sscanf(L,"%d %d %d %d%n",&a,&p1,&p2,&p3,&m); TT->ntn=TT->numptr=0; char*ar=L+m+1; if(*ar=='('){P=ar;rd();} else {char h[400];sscanf(ar,"%399s",h);unhex(h,b);}
  for(char*t=strtok(q+2," \n");t&&k<64;t=strtok(0," \n"))strcpy(w[k++],t); /* vars nh name hex ... t */ g->nv=w[1][0]=='-'?0:strlen(w[1]); memcpy(g->v,w[1],g->nv); g->nh=atoi(w[2]); int i=3; for(int h=0;h<g->nh;h++){strcpy(g->h[h].name,w[i++]);unhex(w[i++],g->h[h].e);} unhex(w[i],g->t);
  int r; err_msg=0; memset(&es_work,0x41,sizeof es_work);
  switch(a){case 0:r=t_intro();break;case 1:r=t_cases(p1);break;
   case 2:r=t_induction(p1,p2);break;
   case 3:r=t_use(b);break; case 4:r=x_exact();break;case 5:r=x_apply(0);break;case 6:r=x_apply(p1);break;
   case 7:r=x_rw(p1,0,0);break;case 8:r=x_rw(p1,p2,0);break;case 9:r=x_have();break;case 10:r=t_clear(p1);break;
   case 11:r=t_exfalso();break;case 12:r=t_have_prop(b);break;case 13:r=t_by_cases(b);break;case 14:r=t_constructor();break;
   case 15:r=t_left(p1);break;case 16:r=t_rfl();break;case 17:r=t_symm(p1);break;case 18:r=t_contrapose(p1);break;
   case 19:r=x_rw(p1,p2,p3);break;case 20:r=x_assumption();break;case 21:r=x_contradiction();break;case 22:r=t_obtain(p1);break;case 24:r=x_specialize();break;case 25:r=x_trivial();break;case 23:r=t_intros();break;case 26:r=t_tauto();break;}
  printf("%s R %d",K,r); fprintf(stderr,"%s\n",r&&err_msg?err_msg:""); if(r==E_OK)for(int i=0;i<st.ng;i++)dg(&st.g[i]); printf("\n"); } return 0;}
int main(int argc,char**argv){ if(argc<2)return from_stdin(); long N=atol(argv[1]); rs=atoi(argv[2]);
 for(long it=0;it<N;it++){ memset(&st,0,sizeof st); st.ng=1; Goal*g=&st.g[0]; g->nv=1+R(3);
  static const char vp[]="xycdab"; int of=R(6); for(int i=0;i<g->nv;i++)g->v[i]=vp[(of+i)%6]; nfv=g->nv;memcpy(FV,g->v,nfv);
  static const int W[]={0,0,1,2,3,4,4,5,5,5,6,6,7,7,7,7,8,8,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,25,26,26,26};
  int a=W[R(sizeof W/sizeof*W)], ex=a>=4&&a<=9||a==19; g->nh=1+R(3);
  for(int i=0;i<g->nh;i++){g->h[i].name[0]='h';g->h[i].name[1]='1'+i;mk(g->h[i].e,2+R(2),1);} mk(g->t,2+R(2),1);
  TT->ntn=0;TT->numptr=0; int p1=0,p2=0,p3=0; uint8_t b[600]; b[0]=0;
  if(ex){int ulem=R(3)==0; if(mktree(0,ulem)<0)continue; uint8_t*h=TT->tn[0].kind==TK_HYP?g->h[TT->tn[0].ref].e:0;
   if(h&&(a==7||a==8||a==19)&&R(6)){ if(!eqhead(h))continue; uint8_t*q=h; int nq=0; while(*q==T_ALL){q+=2;nq++;} /* something to find: the left side in the goal, often */
     if(!nq&&R(3)){ uint8_t*into=(a==7||R(2))?g->t:g->h[R(g->nh)].e; if(into!=h){ uint8_t lo[60]; int l=tlen(q+1); uint8_t c[200];int n=0; c[n++]=T_EQ; if(R(2))c[n++]=T_SUCC; else {c[n++]=T_ADD;memcpy(c+n,q+1,l);n+=l;} memcpy(c+n,q+1,l);n+=l; uint8_t*r=q+1+l; int rl=tlen(r); memcpy(c+n,r,rl);n+=rl; if(n<44){memcpy(into,c,n);into[n]=0;} } } }
   if(h&&(a==4||a==5)&&R(2)){ memcpy(g->t,h,ML); int hops=R(3); for(;hops--;){uint8_t*e=g->t; uint8_t n[ML+4]; if(e[0]==T_IMP){int s=1+tlen(e+1);memcpy(n,e+s,ML-s);memcpy(e,n,ML-s);} else if(e[0]==T_ALL){uint8_t v=e[1];int l=tlen(e);uint8_t w=FV[0];int bad_=0;for(int i=2;i<l;i++){if((e[i]==T_ALL||e[i]==T_EX))bad_=1;} if(bad_)break; for(int i=2;i<l;i++)n[i-2]=e[i]==v?w:e[i]; memcpy(e,n,l-2);e[l-2]=0;}}}
   if(h&&a==6&&R(2)){ int o=R(g->nh); uint8_t*k=g->h[o].e; if(k!=h&&tlen(k)+tlen(g->t)<40){uint8_t n[ML*2];n[0]=T_IMP;int l=tlen(k);memcpy(n+1,k,l);int l2=tlen(g->t);memcpy(n+1+l,g->t,l2);if(1+l+l2<ML){memcpy(h,n,1+l+l2);h[1+l+l2]=0;}} }
  }
  if((a==20)&&R(2))memcpy(g->t,g->h[R(g->nh)].e,ML);
  if(a==21&&R(2)&&g->nh>1){uint8_t*k=g->h[0].e;int l=tlen(k);if(l<40){uint8_t n[ML];n[0]=T_IMP;memcpy(n+1,k,l);n[l+1]=T_FALSE;n[l+2]=0;memcpy(g->h[1].e,n,l+3);}}
  if(a>=25||a==21){ /* few atoms, so that something follows */ static uint8_t at[3][40]; for(int i=0;i<3;i++){nsc=0;nb=4;bt=at[i];bl_=0;prop(0);at[i][bl_]=0;if(bl_>8){at[i][0]=T_EQ;at[i][1]=FV[0];at[i][2]=T_ZERO;at[i][3]=0;}}
   for(int q=0;q<=g->nh;q++){ uint8_t*e=q<g->nh?g->h[q].e:g->t; bt=e;bl_=0; int S(int d){int k=R(d>0?8:2); if(k<2||bl_>20){uint8_t*x=at[R(3)];int l=tlen(x);memcpy(bt+bl_,x,l);bl_+=l;} else if(k<4){E(T_IMP);S(d-1);S(d-1);} else if(k==4){E(T_IMP);S(d-1);E(T_FALSE);} else {E(R(2)?T_AND:T_OR);S(d-1);S(d-1);} return 0;} S(2+R(2)); e[bl_]=0; } }
  State s0=st; int r; err_msg=0; memset(&es_work,0x41,sizeof es_work);
  switch(a){case 0:r=t_intro();break;case 1:p1=R(g->nh+g->nv);r=t_cases(p1);break;
   case 2:p1=g->v[R(g->nv)];if(g->nv>1&&R(2)){do p2=g->v[R(g->nv)];while(p2==p1);}r=t_induction(p1,p2);break;
   case 3:nsc=0;mk(b,2,0);r=t_use(b);break; case 4:r=x_exact();break;case 5:r=x_apply(0);break;case 6:p1=1+R(g->nh);r=x_apply(p1);break;
   case 7:p1=R(2);r=x_rw(p1,0,0);break;case 8:p1=R(2);p2=1+R(g->nh);r=x_rw(p1,p2,0);break;case 9:r=x_have();break;case 10:p1=R(g->nh);r=t_clear(p1);break;
   case 11:r=t_exfalso();break;case 12:nsc=0;mk(b,2,1);r=t_have_prop(b);break;case 13:nsc=0;mk(b,2,1);r=t_by_cases(b);break;case 14:r=t_constructor();break;
   case 15:p1=R(2);r=t_left(p1);break;case 16:r=t_rfl();break;case 17:p1=R(g->nh+1);r=t_symm(p1);break;case 18:p1=R(g->nh);r=t_contrapose(p1);break;
   case 19:p1=R(2);p2=R(g->nh+1);p3=1+R(3);r=x_rw(p1,p2,p3);break;case 20:r=x_assumption();break;case 21:r=x_contradiction();break;case 22:p1=1+R(g->nh);r=t_obtain(p1);break;case 23:r=t_intros();break;case 25:r=x_trivial();break;case 26:r=t_tauto();break;}
  printf("%d %d %d %d ",a,p1,p2,p3); if(a==3||a==12||a==13)hx(b,tlen(b)); else if(ex)tree(0); else printf("-");
  printf(" S"); dg(&s0.g[0]); printf(" R %d",r); if(r==E_OK)for(int i=0;i<st.ng;i++)dg(&st.g[i]); printf("\n"); }
 return 0;}
