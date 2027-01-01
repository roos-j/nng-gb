#ifndef COMMON_H
#define COMMON_H
#include <gb/gb.h>
#include <stdint.h>
#include "modemem.h"

#define C_TURN 1
#define C_LARR 2
#define C_RTRI 3
#define C_CHECK 4
#define C_LOCK 5
#define C_HLINE 6
#define C_LTRI 7
#define C_UP 8
#define C_DOWN 9
#define C_NL 10
#define C_RARR 11
#define C_NE 12
#define C_LE 13
#define C_OR 15
#define C_AND 16
#define C_EX 17
#define C_ALL 18
#define C_NAT 19
#define C_HOLE 25
#define C_COIN 27
#define C_STAR 28
#define C_ZEROP 29      /* a 0 with a little plus (100 under par) */
#define C_BOX C_HOLE    /* not equipped (library) */
#define C_BOXED 30      /* equipped; only for putc_at: in a text it ends a paragraph */
/* the window border (a fine double rule), in font slots no text uses: NUL, newline, 31, DEL and their inverses */
#define B_TL 0
#define B_T 10
#define B_TR 31
#define B_L 127
#define B_R 128
#define B_BL 138
#define B_B 159
#define B_BR 255
void frame(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) BANKED;      /* files.c: a window border */
void window(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) BANKED;     /* a cleared window with a border */
#define C_PARA 30
#define C_CODE 31      /* in a text: begins a line of real Lean code */
/* button icons, in the slots of characters no text uses (put() and hud() turn "A:", "SEL:" ... into them) */
#define K_A '$'
#define K_B '&'
#define K_S '`'
#define K_E '\\'
#define K_T '~'
#define INV 0x80

extern uint8_t scr[18][20];
/* Cheat mode, of a file for good: in the second file, before the house, DOWN DOWN LEFT LEFT DOWN LEFT DOWN LEFT (cheat_key, reveal.c). Then an arrow that leads nowhere wins the world or the level on whose circle the
   hero stands, perfectly. A dot in the lower right corner of every screen says so: sprite 39, of which only a corner is in sight */
extern uint8_t cheat_on, mark_y, mark_tile, mark_prop;
void mark_set(uint8_t tile, uint8_t prop) BANKED;      /* gfxload.c: the tile that it is made of here, drawn now but for MARK_MAP and MARK_FACE; bit 0 of prop: white with a black edge */
#define MARK_MAP 131             /* MT_PERFECT: its corner is black */
#define MARK_FACE 240            /* the corner of a portrait, where all other tiles are in use (face.c) */
/* the settings (menu.c) */
#define OPT_QUIET 1             /* no music */
#define OPT_SMALL 2             /* the small font for proofs and long texts */
#define OPT_SKIP 4              /* no animations one has to wait for */
#define OPT_PLAIN 8             /* proofs without syntax highlighting */
extern uint8_t opts;
#define OPT_FILE (OPT_QUIET | OPT_SKIP | OPT_PLAIN)      /* kept with the file (saves.c); OPT_SMALL is AWAY_SMALL there */
#define OPT_HURRY 16            /* not a setting: A was pressed during an animation. What is left of it goes by at once, until the next button is asked for (getkey, wait_release) */
#define SKIP (opts & (OPT_SKIP | OPT_HURRY))
void anim(void);                /* wait_vbl_done() for animations: A makes SKIP true */
uint8_t hurry(void);            /* only that: has A been pressed? Returns SKIP */
void calm(void);                /* forget the buttons, and the hurry */
void pause_for(uint8_t frames);
void cls(void);
void flush(void);
uint8_t *put_keys(uint8_t *d, uint8_t *end, const char *s, uint8_t inv);
void put(uint8_t x, uint8_t y, const char *s, uint8_t inv);
uint16_t wrap_buf(const char *s, uint16_t n, uint8_t y0, uint8_t y1) BANKED;   /* house.c; s in RAM or bank 0 */
void hud(const char *a, const char *b) NONBANKED;      /* the maps' two bottom lines */
#define HUD_TXT(i) ((char *)MM.raw + 3560 + 48 * (i))   /* what they say, behind the map's cells (the tests read it) */
#define PANEL_ROWS 8                                    /* the panel that comes up over a map */
#define WIN_TOP (144 - PANEL_ROWS * 8)
void win_slide(uint8_t up) BANKED;
void putc_at(uint8_t x, uint8_t y, uint8_t c);
void bar(uint8_t y);
void keys(uint8_t y, const char *s);
void hline(uint8_t y);
void put_num(uint8_t x, uint8_t y, uint16_t n, uint8_t inv);
void header(const char *a);
void fit_title(char *s, uint8_t w) BANKED;   /* abbreviate a title in place to at most w cells */
uint8_t getkey(void);
uint8_t key_down(void);
void wait_release(void);
extern uint8_t lastkey_raw;

/* sound */
void snd_init(void);
void sfx(uint8_t id);
void jingle(uint8_t id);
void music(uint8_t id);
#define music_stop() music(M_NONE)
void lcd_off(void);
void lcd_on(void);
uint8_t jingle_busy(void);
#define SFX_MOVE 0
#define SFX_OK 1
#define SFX_ERR 2
#define SFX_BACK 3
#define SFX_STEP 4
#define SFX_GOAL 5
#define SFX_UNDO 6
#define SFX_COIN 7
#define SFX_REVEAL 8
#define SFX_OPEN 9          /* a door */
#define SFX_PAGE 10
#define SFX_TYPE 11
#define SFX_MAGIC 12
#define SFX_BLING 13
#define SFX_WIND 14
#define SFX_TALK 15         /* one letter of someone's voice, at talk_pitch */
extern uint16_t talk_pitch;
#define SFX_BARK 16
#define SFX_CLOSE 17
#define SFX_FAIR 18         /* a line of the results: fair, good (19), excellent (20) */
#define SFX_NEW 21          /* a new theorem or tactic */
#define JG_ENTER 0          /* into a level, into a boss level: they lead over to the music there */
#define JG_WORLD 1
#define JG_START 2
#define JG_PERFECT 3
#define JG_UNLOCK 4
#define JG_ENTER_BOSS 5
#define JG_MEDAL 6
#define JG_ENTER_CLAUDE 7   /* into Fermat's Last Theorem */
/* the songs, in the order of gen_music.py */
#define M_MAP 0
#define M_TITLE 1
#define M_BOSS 2       /* the bosses (bosses.py) */
#define M_FILES 3
#define M_HOUSE 4      /* all its rooms */
#define M_SHOP 5
#define M_SANDBOX 6
#define M_LVL 7        /* + world: its level map */
#define M_BATTLE 18    /* a level; the bosses have their own */
#define M_VICTORY 19   /* the results */
#define M_CLAUDE 20
#define M_CREDITS 21
#define M_NONE 255
#define MUSIC_BANK 12
typedef struct { const uint8_t *const *v[4]; uint8_t unit, env, henv, duty, hduty; } Song;   /* music.c; melody, harmony, bass, drums */
void hero_pose(uint8_t on) BANKED;
void gfx_font(uint8_t inv) BANKED;
void gfx_states(void) BANKED;      /* the tiles that every map screen keeps loaded (mapgfx.h) */
/* proportional text (view.c draws it, common.c shows it) */
#define VW_BANK 54          /* glyphs shifted by 0-7 pixels: exactly one bank */
#define VW_W 160
extern volatile uint8_t map_scx, map_scy, map_wx, snd_lock;
extern volatile uint8_t vw_on;            /* 0 off, 1 shown, 2 blank (while a screen is being changed) */
/* the look of the rows of the text screen, from top to bottom: pairs (the line before the change, one of these), the first for the top, 0xFF at the end */
enum { VR_FONT, VR_INVERSE, VR_WHITE, VR_PLANE0, VR_PLANE1, VR_TWO };        /* from VR_PLANE0 on: proportional text */
#define VR_LEN 20
extern uint8_t vw_tab[2][VR_LEN];
extern uint8_t *volatile vw_next; extern uint8_t *volatile vw_cur;           /* for the next picture (0: none), and the one in use */
extern uint8_t *volatile title_tab;       /* title.c: from line n + 1 on SCY, SCX, LCDC */
extern uint8_t vw_want, vw_a, vw_n;
#define VW6_BANK 41
void vw_glyphs6(const uint8_t *c, const uint8_t *x, uint8_t n, uint8_t *line);
/* with small text the region has more lines than rows: vw_last is the number of its last line. vw_big = 1 before vw_begin: the normal
   font all the same. vw_plain, before vw_begin: 1 one shade only;
   3 a listing of up to six rows below text in the normal font with grey letters (vw_want 3) */
extern uint8_t vw_last, vw_big, vw_plain;
/* a page of text in the small font, on screen rows 3-14: from s, n characters; who: a person tells it (npc.h) or 255. Returns how many
   characters it holds; draw 0: only that. page_key: the button that cut the telling short */
uint16_t vw_page(const char *s, uint16_t n, uint8_t who, uint8_t draw) BANKED;
uint16_t vw_code(const char *s, uint16_t n, uint8_t row, uint8_t more, uint8_t draw) BANKED;
extern uint8_t page_key;
#define CTX_BUILT J_A
void view_ctx(uint8_t r, uint8_t k) BANKED;       /* in a region: a line and the context of the goal, from row r on */
#define PAGE_MAX 700
void vw_glyphs(const uint8_t *c, const uint8_t *x, uint8_t n, uint8_t *line);
void vw_begin(uint8_t row, uint8_t rows) BANKED;       /* screen rows row.. (up to 12) will show proportional text */
void vw_end(void) BANKED;                              /* blank the rows of the region that were not drawn */
void vw_put(uint8_t row, uint8_t x, const uint8_t *s, uint8_t n) BANKED;     /* one row (0 = first of the region) */
void vw_add(uint8_t x, const uint8_t *s, uint8_t n) BANKED;                  /* or in pieces: vw_add ... vw_row */
void vw_row(uint8_t row) BANKED;
uint8_t vw_width(const uint8_t *s, uint8_t n) BANKED;
uint8_t vw_wrap(uint8_t row, uint8_t last, const uint8_t *s, uint8_t n) BANKED;     /* returns the row after the text */
void vw_text(const uint8_t *s, uint8_t n, uint8_t *line) BANKED;
void vw_forget(void) BANKED;                           /* the tiles at 0x8000 were overwritten */
void far_copy(void *dst, const void *src, uint16_t n, uint8_t bank);
void split_init(void);
void split_set(uint8_t on);
void gfx_hero(uint8_t n) BANKED;
/* the next text page is spoken by this person (npc.h) */
extern uint8_t narrator, wrap_in;
#define narrate(who) (narrator = (who))
uint8_t show_text_id(uint16_t id, const char *title, const char *footer);   /* bank 0: callers may pass their own literals */
#endif
