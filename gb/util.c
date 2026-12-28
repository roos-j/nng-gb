#include <stdint.h>
#include "engine.h"
/* how many operands each symbol has, minus one */
const int8_t operands[23] = {-1, -1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, -1, -1, 0, 1, 1, 1, 0, 0, 0, 1};
uint8_t arity(uint8_t t) { return t < sizeof(operands) ? operands[t] + 1 : 0; }
/* the length of the expression at b (every tactic lives on this) */
#ifdef __SDCC
uint8_t tlen(const uint8_t *b) __naked {
    (void)b;                    /* in DE */
__asm
    ld bc, #0x0100              ; b: how many expressions are still to come, c: the length
00001$:
    ld a, (de)
    inc de
    inc c
    cp a, #23
    jr nc, 00002$
    ld hl, #_operands
    add a, l
    ld l, a
    adc a, h
    sub a, l
    ld h, a
    ld a, (hl)
    add a, b
    ld b, a
    jr nz, 00001$
    ld a, c
    ret
00002$:
    cp a, #0xE0                 ; (a large number: one more byte)
    jr nc, 00001$
    dec b
    jr nz, 00001$
    ld a, c
    ret
__endasm;
}
#else
uint8_t tlen(const uint8_t *b) {
    uint8_t i = 0; int8_t need = 1;
    while (need) { need += (int8_t)arity(b[i]) - 1; if (b[i++] >= NUMB) i++; }
    return i;
}
#endif
uint16_t num_val(const uint8_t *e) {
    uint8_t t = *e;
    if (t < NUMB) return t - NUM0;
    return ((uint16_t)(t & 31) << 5) | (e[1] & 31);
}
uint8_t num_put(uint8_t *o, uint16_t v) {
    if (v < NUMB - NUM0) { *o = v ? NUM0 + (uint8_t)v : T_ZERO; return 1; }
    *o++ = NUMB | (uint8_t)(v >> 5); *o = NUML | ((uint8_t)v & 31);
    return 2;
}
uint8_t is_term_head(uint8_t t) {
    if (t < sizeof(operands)) return (t && t <= T_PRED) || t == T_FACT;
    return ISVAR(t) || ISNUM(t) || ISMETA(t);
}
