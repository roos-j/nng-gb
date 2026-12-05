#pragma bank 41
/* Native Nat literals beyond 16 bits (up to 2048 bits): little-endian byte strings.
   Big literal node: T_LIT without the small flag, a = location (0x8000|off: temporary pool in SRAM
   bank 10, 0x4000|off: permanent pool in bank 0, else ROM pool), b = length in bytes.
   All arithmetic runs on three scratch buffers in bank 10. */
#include <string.h>
#include "sb.h"
#include "sb_elab.h"
#include "sbstatic.h"
#include "sbenv.h"

#define BB 10
#define MAXB 256
#define SA ((uint8_t *)0xBA20)
#define SBF ((uint8_t *)0xBB24)
#define SR ((uint8_t *)0xBC28)
#define POOL0 0xBD2C
#define POOL1 0xC000
#define PERM0 0xBF00
#define PERM1 0xBFFC
#define bp (SBS->v.big_tp)
#define pp (SBS->v.big_pp)

void big_reset(void) BANKED { bp = POOL0; }
void big_reset_perm(void) BANKED { pp = PERM0; bp = POOL0; }

/* ---------------------------------------------------------------- load / store */
static uint16_t norm(const uint8_t *x, uint16_t n) { while (n && !x[n - 1]) n--; return n; }
/* copy literal e into scratch buffer dst (bank 10); returns its length */
static uint16_t load(E e, uint8_t *dst) {
    SbNode n;
    sb_rd(e, &n);
    if (TAG(n) == T_CONST) { return 0; }           /* Nat.zero */
    if (SMALL(n)) {
        sb_ram_bank(BB);
        dst[0] = n.a & 255; dst[1] = n.a >> 8;
        return norm(dst, 2);
    }
    if (n.a & 0x8000) {
        sb_ram_bank(BB);
        memmove(dst, (uint8_t *)(POOL0 + (n.a & 0x3FFF)), n.b);
    } else if (n.a & 0x4000) {
        uint16_t i;
        for (i = 0; i < n.b; i++) {
            uint8_t c;
            sb_ram_bank(0); c = *(uint8_t *)(PERM0 + (n.a & 0x3FFF) + i);
            sb_ram_bank(BB); dst[i] = c;
        }
    } else {
        sb_ram_bank(BB);
        sb_rom_copy(SB_LITS_BANK, sb_lits_0 + n.a, dst, n.b);
    }
    return n.b;
}
static E store(const uint8_t *src, uint16_t n) {
    uint16_t off;
    sb_ram_bank(BB);
    n = norm(src, n);
    if (n <= 2) return mk_lit_small(n == 0 ? 0 : n == 1 ? src[0] : src[0] | (uint16_t)src[1] << 8);
    if (n > MAXB) sb_fail("number too large");
    if (bp + n > POOL1) sb_fail("out of number memory");
    off = bp - POOL0;
    memmove((uint8_t *)bp, src, n);
    bp += n;
    return sb_mk(T_LIT, 0, 0x8000 | off, n, 0);
}
static E store_perm(const uint8_t *src, uint16_t n) {
    uint16_t i, off = pp - PERM0;
    sb_ram_bank(BB);
    n = norm(src, n);
    if (n <= 2) return mk_lit_small(n == 0 ? 0 : n == 1 ? src[0] : src[0] | (uint16_t)src[1] << 8);
    if (n > MAXB || pp + n > PERM1) sb_fail("number too large");
    for (i = 0; i < n; i++) {
        uint8_t c;
        sb_ram_bank(BB); c = src[i];
        sb_ram_bank(0); *(uint8_t *)(pp + i) = c;
    }
    pp += n;
    return sb_mk(T_LIT, 0, 0x4000 | off, n, 0);
}

/* a token-file varint in SRAM bank rb at addr -> literal (permanent pool) */
E big_varint(uint8_t rb, uint16_t addr, uint16_t *len) BANKED {
    uint16_t nbits = 0, i = 0, n;
    uint8_t x;
    sb_ram_bank(BB);
    memset(SA, 0, MAXB + 2);
    do {
        uint8_t k;
        sb_ram_bank(rb); x = *(uint8_t *)(addr + i); sb_ram_bank(BB);
        i++;
        for (k = 0; k < 7; k++, nbits++) {
            if (nbits >= MAXB * 8) sb_fail("number too large");
            if ((x >> k) & 1) { sb_ram_bank(BB); SA[nbits >> 3] |= 1 << (nbits & 7); }
        }
    } while (x & 0x80);
    *len = i;
    n = (nbits + 7) >> 3;
    return store_perm(SA, n);
}

/* ---------------------------------------------------------------- arithmetic (bank 10 buffers) */
static int8_t cmp(const uint8_t *a, uint16_t la, const uint8_t *b, uint16_t lb) {
    la = norm(a, la); lb = norm(b, lb);
    if (la != lb) return la < lb ? -1 : 1;
    while (la--) if (a[la] != b[la]) return a[la] < b[la] ? -1 : 1;
    return 0;
}
static uint16_t add(uint8_t *r, const uint8_t *a, uint16_t la, const uint8_t *b, uint16_t lb) {
    uint16_t n = la > lb ? la : lb, i, c = 0;
    for (i = 0; i < n; i++) {
        c += (i < la ? a[i] : 0) + (i < lb ? b[i] : 0);
        r[i] = c & 255; c >>= 8;
    }
    r[n] = c;
    return n + 1;
}
/* r = a - b (a >= b); r may alias a */
static void sub_in(uint8_t *r, const uint8_t *a, uint16_t la, const uint8_t *b, uint16_t lb) {
    uint16_t i;
    int16_t c = 0;
    for (i = 0; i < la; i++) {
        c += a[i] - (i < lb ? b[i] : 0);
        r[i] = c & 255;
        c = c < 0 ? -1 : 0;
    }
}
static uint16_t mul(uint8_t *r, const uint8_t *a, uint16_t la, const uint8_t *b, uint16_t lb) {
    uint16_t i, j;
    if (la + lb > MAXB + 1) sb_fail("number too large");
    memset(r, 0, la + lb + 1);
    for (i = 0; i < la; i++) {
        uint16_t c = 0;
        uint8_t ai = a[i];
        if (!ai) continue;
        for (j = 0; j < lb; j++) {
            c += (uint16_t)ai * b[j] + r[i + j];
            r[i + j] = c & 255; c >>= 8;
        }
        for (j = i + lb; c; j++) { c += r[j]; r[j] = c & 255; c >>= 8; }
    }
    return la + lb;
}
/* a := a / b (quotient in place), r := a % b ; returns length of r */
static uint16_t divmod(uint8_t *a, uint16_t la, const uint8_t *b, uint16_t lb, uint8_t *r) {
    int16_t bit;
    uint16_t lr = 0;
    lb = norm(b, lb);
    memset(r, 0, MAXB + 2);
    if (!lb) { memset(a, 0, la); return 0; }     /* x / 0 = 0, x % 0 = x handled by caller */
    for (bit = la * 8 - 1; bit >= 0; bit--) {
        uint16_t i;
        uint8_t carry = (a[bit >> 3] >> (bit & 7)) & 1;
        /* r = r << 1 | carry */
        for (i = 0; i <= lr; i++) { uint8_t c2 = r[i] >> 7; r[i] = (r[i] << 1) | carry; carry = c2; }
        if (r[lr]) lr++;
        if (lr > MAXB + 1) lr = MAXB + 1;
        a[bit >> 3] &= ~(1 << (bit & 7));
        if (cmp(r, lr, b, lb) >= 0) { sub_in(r, r, lr, b, lb); lr = norm(r, lr); a[bit >> 3] |= 1 << (bit & 7); }
    }
    return lr;
}

/* op codes as nat_bin_op in sb_tc: 1 add 2 sub 3 mul 4 div 5 mod 6 gcd 7 beq 8 ble 9 land 10 lor 11 xor
   12 shiftLeft 13 shiftRight 14 pow; 15 succ, 16 pred */
E big_op(uint8_t op, E x, E y) BANKED {
    uint16_t la, lb, lr, i;
    la = load(x, SA);
    lb = op >= 15 ? 0 : load(y, SBF);
    sb_ram_bank(BB);
    switch (op) {
    case 1: lr = add(SR, SA, la, SBF, lb); return store(SR, lr);
    case 2:
        if (cmp(SA, la, SBF, lb) <= 0) return mk_lit_small(0);
        sub_in(SA, SA, la, SBF, lb); return store(SA, la);
    case 3: lr = mul(SR, SA, la, SBF, lb); return store(SR, lr);
    case 4: if (!norm(SBF, lb)) return mk_lit_small(0); divmod(SA, la, SBF, lb, SR); return store(SA, la);
    case 5: if (!norm(SBF, lb)) return store(SA, la); lr = divmod(SA, la, SBF, lb, SR); return store(SR, lr);
    case 6:  /* gcd by repeated remainders: (a, b) -> (b, a mod b) */
        for (;;) {
            if (!norm(SBF, lb)) return store(SA, la);
            lr = divmod(SA, la, SBF, lb, SR);
            sb_ram_bank(BB);
            memmove(SA, SBF, lb); la = lb;
            memmove(SBF, SR, lr); lb = lr;
        }
    case 7: case 8: {
        int8_t c = cmp(SA, la, SBF, lb);
        uint8_t t = op == 7 ? c == 0 : c <= 0;
        return mk_const(t ? N_Bool_true : N_Bool_false, NIL);
    }
    case 9: case 10: case 11: {
        uint16_t n = la > lb ? la : lb;
        for (i = 0; i < n; i++) {
            uint8_t a = i < la ? SA[i] : 0, b = i < lb ? SBF[i] : 0;
            SR[i] = op == 9 ? a & b : op == 10 ? a | b : a ^ b;
        }
        return store(SR, n);
    }
    case 12: case 13: {
        uint16_t k = lb > 2 ? 0xFFFF : SBF[0] | (lb > 1 ? (uint16_t)SBF[1] << 8 : 0), by = k >> 3;
        uint8_t bi = k & 7;
        if (op == 12) {
            if (!norm(SA, la)) return mk_lit_small(0);
            if (k > MAXB * 8 || la + by + 1 > MAXB + 1) sb_fail("number too large");
            memset(SR, 0, la + by + 2);
            for (i = 0; i < la; i++) {
                uint16_t v = (uint16_t)SA[i] << bi;
                SR[i + by] |= v & 255; SR[i + by + 1] |= v >> 8;
            }
            return store(SR, la + by + 1);
        }
        if (by >= la) return mk_lit_small(0);
        for (i = 0; i + by < la; i++) {
            uint16_t v = SA[i + by] | (i + by + 1 < la ? (uint16_t)SA[i + by + 1] << 8 : 0);
            SR[i] = (v >> bi) & 255;
        }
        return store(SR, la - by);
    }
    case 14: {
        /* acc (SBF) = 1; for bits of the exponent (small) from the top: acc = acc^2 (* base) */
        uint16_t e = lb > 2 ? 0xFFFF : SBF[0] | (lb > 1 ? (uint16_t)SBF[1] << 8 : 0), la2;
        int8_t bit;
        la = norm(SA, la);
        if (la == 0) return mk_lit_small(e == 0 ? 1 : 0);
        if (la == 1 && SA[0] == 1) return mk_lit_small(1);
        if (lb > 2) sb_fail("number too large");
        SBF[0] = 1; la2 = 1;
        for (bit = 15; bit >= 0; bit--) {
            lr = mul(SR, SBF, la2, SBF, la2); sb_ram_bank(BB);
            la2 = norm(SR, lr); memmove(SBF, SR, la2 ? la2 : 1); if (!la2) { SBF[0] = 0; la2 = 1; }
            if ((e >> bit) & 1) {
                lr = mul(SR, SBF, la2, SA, la); sb_ram_bank(BB);
                la2 = norm(SR, lr); memmove(SBF, SR, la2);
            }
        }
        return store(SBF, la2);
    }
    case 15: SBF[0] = 1; lr = add(SR, SA, la, SBF, 1); return store(SR, lr);
    case 16: if (!norm(SA, la)) return mk_lit_small(0); SBF[0] = 1; sub_in(SA, SA, la, SBF, 1); return store(SA, la);
    }
    return NONE;
}
uint8_t big_eq(E x, E y) BANKED {
    uint16_t la = load(x, SA), lb = load(y, SBF);
    sb_ram_bank(BB);
    return cmp(SA, la, SBF, lb) == 0;
}
uint8_t big_is_zero(E x) BANKED { uint16_t la = load(x, SA); sb_ram_bank(BB); return norm(SA, la) == 0; }

/* decimal digits of a literal, written to the output */
void big_print(E x) BANKED {
    uint16_t la = load(x, SA), nd = 0, i;
    char buf[17];
    uint8_t k = 0;
    sb_ram_bank(BB);
    la = norm(SA, la);
    if (!la) { out_str("0"); return; }
    while (la) {
        uint16_t rem = 0;
        for (i = la; i-- > 0;) { uint16_t v = (rem << 8) | SA[i]; SA[i] = v / 10; rem = v % 10; }
        SR[nd++] = '0' + rem;
        la = norm(SA, la);
    }
    while (nd) {
        sb_ram_bank(BB);
        buf[k++] = SR[--nd];
        if (k == 16 || !nd) { buf[k] = 0; out_str(buf); k = 0; }
    }
}

/* write literal e as a varint into SRAM bank rb at addr; returns the length */
uint16_t big_write_varint(E e, uint8_t rb, uint16_t addr, uint16_t max) BANKED {
    uint16_t la = load(e, SA), nbits, i = 0, b = 0;
    sb_ram_bank(BB);
    la = norm(SA, la);
    nbits = la * 8;
    while (b < nbits || i == 0) {
        uint8_t x = 0, k;
        for (k = 0; k < 7; k++, b++) if (b < nbits && ((SA[b >> 3] >> (b & 7)) & 1)) x |= 1 << k;
        if (b < nbits) x |= 0x80;
        if (i >= max) sb_fail("no room to save");
        sb_ram_bank(rb); *(uint8_t *)(addr + i) = x; sb_ram_bank(BB);
        i++;
    }
    return i;
}
/* decimal text of a literal into buf (RAM), at most max-1 chars ("..." when cut) */
void big_to_str(E e, char *buf, uint8_t max) BANKED {
    uint16_t la = load(e, SA), nd = 0, i;
    uint8_t k = 0;
    sb_ram_bank(BB);
    la = norm(SA, la);
    while (la) {
        uint16_t rem = 0;
        for (i = la; i-- > 0;) { uint16_t v = (rem << 8) | SA[i]; SA[i] = v / 10; rem = v % 10; }
        SR[nd++] = '0' + rem;
        la = norm(SA, la);
    }
    while (nd && k + 1 < max) { sb_ram_bank(BB); buf[k++] = SR[--nd]; }
    buf[k] = 0;
}
