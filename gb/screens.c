#pragma bank 13
/* Text screens moved out of the full banks: the locked door, missing-theorem warning. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
void text_mode_b(void) BANKED;

uint8_t warn_missing_b(uint8_t li) BANKED {
    uint8_t ms[8], n, i, k;
    n = missing_needed(li, ms);
    if (!n) return 1;
    text_mode_b();
    cls(); header("Warning");
    frame(0, 1, 19, 16);
    put(1, 2, "This level needs", 0);
    put(1, 3, "theorems you have", 0);
    put(1, 4, "not proved yet:", 0);
    for (i = 0; i < n && i < 7; i++) put(2, 6 + i, lemmas[ms[i]].name, 0);
    put(1, 14, "Prove them first", 0);
    put(1, 15, "in earlier worlds.", 0);
    keys(17, "A:enter  B:back");
    flush(); sfx(SFX_ERR);
    wait_release();
    while (1) {
        k = getkey();
        if (k & J_A) { sfx(SFX_OK); return 1; }
        if (k & J_B) { sfx(SFX_BACK); return 0; }
    }
}

/* ------------------------------------------------------------ the second file's cheat (CHEAT_SLOT): A B A B wins a level, perfectly */
#include "save.h"
extern uint32_t last_feat;
extern uint8_t proof_steps;
extern uint8_t last_blame;
void cheat_win(uint8_t lvl) BANKED {
    proof_steps = levels[lvl].par;
    LevelStyle ls;
    level_style(lvl, &ls);
    last_feat = ls.rule == R_FIRST ? ~F_SHOP : ~(F_SHOP | F_RULE);
    last_blame = 0;
}
void cheat_world(uint8_t w) BANKED {
    uint8_t i;
    for (i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) {
        if (i == FLT_LEVEL || sv.done[i] == PERFECT) continue;
        cheat_win(i); level_result(i, proof_steps, sv.done[i], 1);
    }
    sfx(SFX_COIN);
}
/* in a level: the tactic menu has just been opened with A and left with B. The second time within two seconds: won */
uint8_t cheat(uint8_t lvl) BANKED {
    static uint16_t last;
    uint16_t t = sys_time, d = t - last;
    last = t;
    if (cur_slot != CHEAT_SLOT || d > 120) return 0;
    last = t - 1000;
    cheat_win(lvl);
    return 1;
}
