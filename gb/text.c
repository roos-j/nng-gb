/* Access to banked texts. These functions live in bank 0 (NONBANKED) because they switch ROM banks. */
#include <gb/gb.h>
#include <stdint.h>
#include "data.h"

uint16_t text_copy(uint16_t id, uint16_t off, char *dst, uint16_t max) NONBANKED {
    uint8_t bank = text_table[id].bank;
    const char *p = text_table[id].p;
    uint8_t save = _current_bank;
    uint16_t n = 0;
    SWITCH_ROM(bank);
    p += off;
    while (n < max && p[n]) { dst[n] = p[n]; n++; }
    SWITCH_ROM(save);
    if (n < max) dst[n] = 0;
    return n;
}

uint16_t text_len(uint16_t id) NONBANKED {
    uint8_t bank = text_table[id].bank;
    const char *p = text_table[id].p;
    uint8_t save = _current_bank;
    uint16_t n = 0;
    SWITCH_ROM(bank);
    while (p[n]) n++;
    SWITCH_ROM(save);
    return n;
}

/* raw byte blob copy (anchors), length-prefixed by 2 bytes */
uint16_t blob_copy(uint16_t id, uint8_t *dst, uint16_t max) NONBANKED {
    uint8_t bank = text_table[id].bank;
    const uint8_t *p = (const uint8_t *)text_table[id].p;
    uint8_t save = _current_bank;
    uint16_t n, i;
    SWITCH_ROM(bank);
    n = p[0] | ((uint16_t)p[1] << 8);
    if (n > max) n = max;
    for (i = 0; i < n; i++) dst[i] = p[2 + i];
    SWITCH_ROM(save);
    return n;
}
