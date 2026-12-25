#include <stdint.h>
#include "engine.h"
uint8_t arity(uint8_t t) {
    if (t == T_SUCC || t == T_PRED || t == T_ISZERO || t == T_PRIME || t == T_FACT || t == T_NOT) return 1;
    if ((t >= T_ADD && t <= T_POW) || (t >= T_EQ && t <= T_IMP) || t == T_EX || t == T_ALL || t == T_DVD || t == T_LT) return 2;
    return 0;
}
uint8_t tlen(const uint8_t *b) {
    uint8_t i = 0; int8_t need = 1;
    while (need) need += (int8_t)arity(b[i++]) - 1;
    return i;
}
uint8_t is_term_head(uint8_t t) {
    return t == T_ZERO || t == T_SUCC || t == T_ADD || t == T_MUL || t == T_POW || t == T_PRED || t == T_FACT ||
           ISVAR(t) || ISNUM(t) || ISMETA(t);
}
