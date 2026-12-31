#pragma bank 1
/* What the sandbox is, told by Herr K., in the list of files (SELECT). On the island the game's own pager shows the same text (world.c); that one's memory
   is under the sandbox's stack, so this is a small one that needs only common.c, text.c, wrap_buf and the portrait. */
#include <gb/gb.h>
#include <string.h>
#include "../common.h"
#include "../data.h"
#include "../npc.h"
uint16_t text_len(uint16_t id) NONBANKED;
uint16_t text_copy(uint16_t id, uint16_t off, char *dst, uint16_t max) NONBANKED;
void sandbox_doc(void) BANKED {
    char b[420];
    uint16_t off = 0, total = text_len(TEXT_SANDBOX), prev[8], n, used;
    uint8_t np = 0, k, pre, more;
    vw_want = 0;
    for (;;) {
        cls(); header("Sandbox");
        pre = 0;
        if (!off) { npc_name(b, NPC_SB); strcat(b, ": "); pre = strlen(b); }
        n = pre + text_copy(TEXT_SANDBOX, off, b + pre, 419 - pre);
        for (used = pre; used < n; used++) b[used] &= 0x7F;
        wrap_in = 6;
        used = wrap_buf(b, n, 2, 16) - pre;
        wrap_in = 0;
        more = off + used < total;
        keys(17, more ? "A:more  B:back" : "A:back");
        if (np) putc_at(18 - cheat_on, 17, C_UP | INV);
        if (more) putc_at(19 - cheat_on, 17, C_DOWN | INV);
        flush();
        face_show(NPC_SB, 2);
        wait_release();
        for (;;) {
            k = getkey();
            if ((k & J_B) || (!more && (k & (J_A | J_START)))) { face_hide(); sfx(SFX_BACK); wait_release(); return; }
            if (more && (k & (J_A | J_START | J_DOWN))) {
                sfx(SFX_PAGE);
                prev[np] = off; if (np < 7) np++;
                off += used;
                while (off < total) { text_copy(TEXT_SANDBOX, off, b, 1); b[0] &= 0x7F; if (b[0] == ' ' || b[0] == C_PARA || b[0] == C_NL) off++; else break; }
                break;
            }
            if ((k & J_UP) && np) { sfx(SFX_PAGE); off = prev[--np]; break; }
        }
    }
}
