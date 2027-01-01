/* bank 0: the only code that may switch ROM banks to read the built-in library */
#include <string.h>
#include "sb.h"
#include "sbenv.h"
#include "sbstatic.h"

uint8_t sb_data_start;          /* first sandbox data symbol: the sandbox stack starts here (sb_enter.c) */
static uint8_t cur_rb;
void sb_ram_bank(uint8_t b) NONBANKED {
    if (b != cur_rb) { SWITCH_RAM(b); cur_rb = b; }
}
void sb_ram_forget(void) NONBANKED { cur_rb = 255; }

uint16_t sb_minsp = 0xFFFF;
void sb_rd(E id, SbNode *n) NONBANKED {
#ifdef SB_DEBUG
    { uint8_t probe; if ((uint16_t)&probe < sb_minsp) sb_minsp = (uint16_t)&probe; }
#endif
    if (id & 0x8000) {
        uint16_t i = id & 0x7FFF;
        uint8_t ob = _current_bank;
        SWITCH_ROM(SB_NODES_BANK + (uint8_t)(i >> 11));
        memcpy(n, (const uint8_t *)0x4000 + ((i & 2047) << 3), 8);
        SWITCH_ROM(ob);
    } else {
        sb_ram_bank(SB_ARENA_BANK0 + (uint8_t)(id >> 10));
        memcpy(n, (const uint8_t *)0xA000 + ((id & 1023) << 3), 8);
    }
}
uint8_t sb_tag(E id) NONBANKED {
    SbNode n; sb_rd(id, &n); return n.t & 31;
}
void sb_rom_copy(uint8_t bank, const void *src, void *dst, uint16_t len) NONBANKED {
    uint8_t ob = _current_bank;
    SWITCH_ROM(bank);
    memcpy(dst, src, len);
    SWITCH_ROM(ob);
}

jmp_buf sb_jb;
uint8_t sb_jbank;
extern uint8_t sb_err;
extern const char *sb_errmsg;
#define sb_errbuf (SBS->v.errbuf)
void sb_fail(const char *msg) NONBANKED {
    uint8_t i;
    /* the message lives in the caller's bank, which is still mapped here: copy it */
    for (i = 0; i < 39 && msg[i]; i++) sb_errbuf[i] = msg[i];
    sb_errbuf[i] = 0;
    sb_err = 1; sb_errmsg = sb_errbuf;
    SWITCH_ROM(sb_jbank);
    longjmp(sb_jb, 1);
}

/* copy a string from the caller's bank (still mapped here) before calling into another bank */
#define name_buf (SBS->v.name_buf)
static void copy_name(const char *s) {
    uint8_t i;
    for (i = 0; i < 47 && s[i]; i++) name_buf[i] = s[i];
    name_buf[i] = 0;
}
uint16_t name_find(const char *s) NONBANKED { copy_name(s); return name_find_w(name_buf); }
uint16_t name_intern(const char *s) NONBANKED { copy_name(s); return name_intern_w(name_buf); }


/* output strings from any bank (sb_out.c) */
void out_strw(const char *s) BANKED;
void out_str(const char *s) NONBANKED {
    char buf[32];
    uint8_t i;
    while (*s) {
        for (i = 0; i < 31 && s[i]; i++) buf[i] = s[i];
        buf[i] = 0;
        s += i;
        out_strw(buf);
    }
}
#ifdef SB_DEBUG
uint8_t dbg_ring[320]; uint8_t dbg_i;
void dbg(uint8_t c, uint16_t a, uint16_t b) NONBANKED {
    uint8_t *p = dbg_ring + 5 * (dbg_i & 63);
    p[0] = c; p[1] = a; p[2] = a >> 8; p[3] = b; p[4] = b >> 8;
    dbg_i++;
}
#endif

/* string arguments from any bank for banked elaborator helpers */
uint16_t nm_join_sw(uint16_t prefix, const char *suffix, uint8_t intern) BANKED;
uint16_t nm_join_s(uint16_t prefix, const char *suffix, uint8_t intern) NONBANKED {
    copy_name(suffix);
    return nm_join_sw(prefix, name_buf, intern);
}
void el_err_ew(const char *msg, E e) BANKED;
void el_err_e(const char *msg, E e) NONBANKED {
    copy_name(msg);
    el_err_ew(name_buf, e);
}

