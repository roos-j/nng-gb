/* bank 0: enter sandbox mode. The sandbox globals sit at the start of the mode memory; its stack
   starts at the first sandbox data symbol and grows down over the data of the game modules linked
   between main.c and the sandbox (level engine, world map, ...) and the rest of the mode memory.
   Those are not needed while in the sandbox, which ends with a warm restart (see world.c). */
#include <gb/gb.h>
#include "sbstatic.h"
void sb_main(void) BANKED;
extern uint8_t sb_data_start;
static uint16_t saved_sp;
static uint16_t new_sp;
void sb_enter(void) NONBANKED {
    new_sp = (uint16_t)&sb_data_start;
    __asm
        ld (_saved_sp), sp
        ld hl, #_new_sp
        ld a, (hl+)
        ld h, (hl)
        ld l, a
        ld sp, hl
    __endasm;
    sb_main();
    HIDE_SPRITES;
    reset();
}
