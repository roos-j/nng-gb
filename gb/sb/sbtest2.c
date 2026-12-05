/* test ROM 2: the C parser on token files */
#include <gb/gb.h>
#include <string.h>
#include "sb.h"
#include "sb_syn.h"
#include "sbstatic.h"
ModeMem MM;
extern const uint8_t * const tf_data[];
extern const uint16_t tf_len[];
#define NTF 5
typedef struct { uint16_t magic; uint16_t ncmd[NTF], ntok[NTF], errpos[NTF], nsyn[NTF]; char msg[NTF][24]; } Res;
Res res;
void main(void) {
    uint8_t f;
    sb_init(); sb_commit();
    for (f = 0; f < NTF; f++) {
        uint16_t len;
        sb_rom_copy(40, &tf_len[f], &len, 2);
        {   /* copy the token file into RAM bank 15 */
            const uint8_t *src;
            uint16_t i;
            uint8_t buf[32];
            sb_rom_copy(40, &tf_data[f], &src, 2);
            for (i = 0; i < len; i += 32) {
                uint16_t n = len - i < 32 ? len - i : 32;
                sb_rom_copy(40, src + i, buf, n);
                sb_ram_bank(15);
                memcpy((uint8_t *)0xA000 + i, buf, n);
            }
        }
        res.errpos[f] = 0xFFFF;
        if (SB_TRY()) {
            res.ntok[f] = tokens_load(15, 0xA000, len);
            parse_begin();
            nt_reset_user();
            while (!parse_at_end()) {
                S c = parse_command(); Syn y; syn_get(c, &y);
                if (y.k == C_NOTATION) { Notation n; n.tok = tok_of_name(y.y); n.kind = y.a; n.prec = y.x; n.fn = y.z; if (n.tok != 0xFF) nt_add(&n); }
                res.ncmd[f]++; if (nsyn > res.nsyn[f]) res.nsyn[f] = nsyn; }
        } else {
            res.errpos[f] = parse_pos;
            strncpy(res.msg[f], sb_errmsg, 23);
        }
    }
    res.magic = 0xBEEF;
    while (1) wait_vbl_done();
}
