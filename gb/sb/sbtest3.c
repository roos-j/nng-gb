/* test ROM 3: parse + elaborate the regression files, collect the messages */
#include <gb/gb.h>
#include <string.h>
#include "sb.h"
#include "sb_syn.h"
#include "sb_elab.h"
#include "sbstatic.h"
ModeMem MM;
extern const uint8_t * const tf_data[];
extern const uint16_t tf_len[];
#define NTF 9
#define TF_BANK 40
typedef struct { uint16_t magic; uint8_t cur; uint8_t nerr[NTF]; uint16_t frames; uint16_t minsp; uint16_t top[NTF]; char out[1500]; uint16_t ft[NTF]; } Res;
Res res;
extern uint16_t sb_minsp;
static uint16_t op;
static void outc(char c) { if (op < sizeof(res.out) - 1) res.out[op++] = c; }
static void outs(const char *s) { while (*s) outc(*s++); }
void ui_progress(uint16_t done, uint16_t total) BANKED { (void)done; (void)total; }
void test_body(void) {
    uint8_t f, i, k;
    uint16_t pos;
    static char buf[520];
    sb_init(); sb_commit();
    for (f = 0; f < NTF; f++) {
        uint16_t len;
        res.cur = f;
        sb_rom_copy(TF_BANK, &tf_len[f], &len, 2);
        {
            const uint8_t *src;
            uint16_t j;
            uint8_t b[32];
            sb_rom_copy(TF_BANK, &tf_data[f], &src, 2);
            for (j = 0; j < len; j += 32) {
                uint16_t n = len - j < 32 ? len - j : 32;
                sb_rom_copy(TF_BANK, src + j, b, n);
                sb_ram_bank(15);
                memcpy((uint8_t *)0xA000 + j, b, n);
            }
        }
        sess_begin();
        SS.main_off = 0xA000; SS.main_len = len;
        if (SB_TRY()) {
            tokens_load(15, 0xA000, len);
            res.nerr[f] = sess_run_tokens();
        } else { res.nerr[f] = 99; outs("FATAL "); outs(sb_errmsg); outc('\n'); }
        res.top[f] = sb_top;
        res.ft[f] = sys_time;
        outc('#'); outc('0' + f); outc('\n');
        for (i = 0; i < out_count(); i++) {
            if (!out_get(i, &k, &pos, buf, sizeof buf)) break;
            if (k == 0) { outc('.'); continue; }
            outc('0' + k); outc(' ');
            outs(buf); outc('\n');
        }
    }
    res.minsp = sb_minsp;
    res.magic = 0xBEEF;
}
static uint16_t saved_sp, new_sp;
void main(void) {
    new_sp = (uint16_t)(MM.raw + sizeof(ModeMem));
    __asm
        ld (_saved_sp), sp
        ld hl, #_new_sp
        ld a, (hl+)
        ld h, (hl)
        ld l, a
        ld sp, hl
    __endasm;
    test_body();
    __asm
        ld hl, #_saved_sp
        ld a, (hl+)
        ld h, (hl)
        ld l, a
        ld sp, hl
    __endasm;
    while (1) wait_vbl_done();
}
