/* Save files (cartridge RAM bank 0, 256 bytes per slot). The I/O lives in shop.c (bank 14). */
#ifndef SAVE_H
#define SAVE_H
#include <stdint.h>
#include <gb/gb.h>
#include "data.h"
typedef struct {
    char magic[4]; char name[9];
    uint8_t done[NLEVELS]; uint8_t coins[NLEVELS];
    uint16_t revealed; uint8_t last_world, last_level;
    uint16_t unlocked; uint16_t spent;
    uint8_t shop;            /* bought shop tactics (bit k = tactic NCORE_TAC + k) */
} Save;
extern Save sv;
extern uint8_t cur_slot;
uint8_t slot_read(uint8_t s, Save *out) BANKED;
void slot_write(void) BANKED;
void slot_erase(uint8_t s) BANKED;
void slot_write_to(uint8_t s, const Save *in) BANKED;
uint8_t shop_screen(void) BANKED;    /* 0: leave the house, 1/2: go to the tactics/theorems tab */
#endif
