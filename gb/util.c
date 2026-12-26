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
    dec b
    jr nz, 00001$
    ld a, c
    ret
__endasm;
}
#else
uint8_t tlen(const uint8_t *b) {
    uint8_t i = 0; int8_t need = 1;
    while (need) need += (int8_t)arity(b[i++]) - 1;
    return i;
}
#endif
uint8_t is_term_head(uint8_t t) {
    if (t < sizeof(operands)) return (t && t <= T_PRED) || t == T_FACT;
    return ISVAR(t) || ISNUM(t) || ISMETA(t);
}
