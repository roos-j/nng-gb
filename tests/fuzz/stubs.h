
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define BANKED
#define ML 48
#define MAXH 10
#define T_ZERO 1
#define T_SUCC 2
#define T_ADD 3
#define T_MUL 4
#define T_POW 5
#define T_PRED 6
#define T_EQ 7
#define T_NE 8
#define T_LE 9
#define T_OR 10
#define T_AND 11
#define T_IMP 12
#define T_FALSE 13
#define T_TRUE 14
#define T_ISZERO 15
#define T_EX 16
#define T_ALL 17
#define T_DVD 18
#define T_PRIME 19
#define T_FACT 20
#define T_LT 22
#define NUM0 0x80
#define NUMB 0xE0
#define NUML 0x20
#define NUM_MAX 999
#define ISVAR(t) ((t) >= 'a' && (t) <= 'z')
#define ISNUM(t) ((t) > NUM0)
#define E_OK 0
#define E_FAIL 1
typedef struct { char name[4]; uint8_t e[ML]; } Hyp;
typedef struct { uint8_t t[ML]; uint8_t nv; char v[10]; uint8_t nh; Hyp h[MAXH]; } Goal;
struct { uint8_t ng; Goal g[5]; } st;
struct { struct { uint8_t scratch[1280]; } p; } MM;
const char *err_msg; int closed;
void close_goal(void) { closed = 1; }
uint8_t arity(uint8_t t) {
    if (t == T_SUCC || t == T_PRED || t == T_ISZERO || t == T_PRIME || t == T_FACT) return 1;
    if (t == T_ZERO || t == T_FALSE || t == T_TRUE || t >= 0x20) return 0;
    if (t == T_EX || t == T_ALL) return 2;
    return 2;
}
uint8_t tlen(const uint8_t *e) { uint8_t need = 1, i = 0; while (need) { uint8_t t = e[i++]; if (t == T_EX || t == T_ALL) { i++; need += 0; continue; } if (t >= NUMB) i++; need += arity(t) - 1; } return i; }
uint8_t is_term_head(uint8_t t) { return t == T_ZERO || t == T_SUCC || t == T_ADD || t == T_MUL || t == T_POW || t == T_PRED || t == T_FACT || ISVAR(t) || ISNUM(t); }
uint16_t num_val(const uint8_t *e) { return *e < NUMB ? *e - NUM0 : (*e & 31) << 5 | (e[1] & 31); }
uint8_t num_put(uint8_t *o, uint16_t v) { if (v < 96) { *o = v ? NUM0 + v : T_ZERO; return 1; } o[0] = NUMB | v >> 5; o[1] = NUML | (v & 31); return 2; }
static char ebuf[40];
static uint8_t fail(const char *m) { strcpy(ebuf, m); err_msg = ebuf; return E_FAIL; }
#define G0 (&st.g[0])
static uint8_t *loc_expr(uint8_t loc) { return loc ? G0->h[loc - 1].e : G0->t; }
static void put_e(uint8_t *dst, const uint8_t *src, uint8_t n) { memcpy(dst, src, n); if (n < ML) dst[n] = 0; }
