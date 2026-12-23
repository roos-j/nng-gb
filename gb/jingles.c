#pragma bank 12
/* The title and world map themes, the jingles and the melodic sound effects: note/length byte pairs ending in 0xFF.
   They live with the other music; the sound interrupt in common.c maps this bank while it reads them. */
#include <stdint.h>
#include "common.h"
/* note names: index into tables (C3 = 1) */
#define C3 1
#define D3 3
#define E3 5
#define F3 6
#define G3 8
#define A3 10
#define B3 12
#define C4 13
#define D4 15
#define E4 17
#define F4 18
#define G4 20
#define A4 22
#define B4 24
#define C5 25
#define D5 27
#define E5 29
#define F5 30
#define G5 32
#define A5 34
#define B5 36
#define C6 37
#define D6 39
#define E6 41
#define F6 42
#define G6 44
#define R 0
#define END 0xFF

static const uint8_t j_clear_m[] = {G4,7, C5,7, E5,7, G5,7, C6,14, R,4, G5,6, C6,30, END};
static const uint8_t j_clear_b[] = {C3,14, G3,14, C4,14, R,4, G3,6, C3,30, END};
static const uint8_t j_world_m[] = {C5,6, E5,6, G5,6, C6,12, A5,6, F5,6, A5,6, C6,12, B5,6, G5,6, B5,6, D6,12, C6,10, E6,10, G6,40, END};
static const uint8_t j_world_b[] = {C3,24, F3,24, G3,24, C4,10, G3,10, C3,40, END};
static const uint8_t j_start_m[] = {C5,5, E5,5, G5,5, C6,20, END};
static const uint8_t j_start_b[] = {C3,15, C4,20, END};
static const uint8_t j_perf_m[] = {C6,4, E6,4, G6,4, E6,4, G6,16, END};
static const uint8_t j_perf_b[] = {R,36, END};
/* unlock: a quick click, then a bright rising chime */
static const uint8_t j_unlock_m[] = {G5,3, R,3, D5,4, G5,4, B5,4, D6,4, G6,18, END};
static const uint8_t j_unlock_b[] = {R,6, G4,8, D5,8, G5,22, END};
/* "let's go!": two quick pick-ups and a bright shout */
static const uint8_t j_go_m[] = {G5,4, C6,4, R,3, E6,5, G6,20, END};
static const uint8_t j_go_b[] = {C4,8, R,3, G3,5, C4,20, END};

/* a medal: a short fanfare that lands on a held high chord tone */
static const uint8_t j_medal_m[] = {G4,6, G4,3, G4,3, C5,10, G5,10, E5,6, F5,6, G5,6, A5,10, G5,4, C6,36, END};
static const uint8_t j_medal_b[] = {C3,12, C4,10, E4,10, C4,18, F3,10, G3,4, C3,36, END};

static const uint8_t m_map_m[] = {
    E5,8, G5,8, A5,8, G5,8, E5,8, C5,8, D5,16,
    F5,8, A5,8, G5,8, F5,8, E5,8, D5,8, C5,16,
    E5,8, G5,8, C6,8, B5,8, A5,8, G5,8, E5,16,
    F5,8, D5,8, G5,8, B4,8, C5,24, R,8, END};
static const uint8_t m_map_b[] = {
    C3,16, G3,16, C3,16, G3,16, F3,16, C4,16, G3,16, G3,16,
    C3,16, G3,16, A3,16, E3,16, F3,16, G3,16, C3,24, R,8, END};
static const uint8_t m_world_m[] = {
    G4,6, C5,6, E5,6, G5,12, E5,6, F5,12, D5,12, R,6,
    A4,6, D5,6, F5,6, A5,12, G5,6, E5,12, C5,12, R,6, END};
static const uint8_t m_world_b[] = {
    C3,12, C4,12, G3,12, C4,12, A3,12, E3,12,
    F3,12, C4,12, D3,12, G3,12, C3,12, R,12, END};

const uint8_t s_coin[] = {B5,4, E6,12, END};
const uint8_t s_bling[] = {E6,2, 48,4, END};   /* B6 */
const uint8_t s_reveal[] = {C6,3, E6,3, G6,3, END};
const uint8_t s_magic[] = {C6,3, G5,3, E6,3, C6,3, G6,3, E6,3, G6,12, END};
const uint8_t s_goal[] = {G5,4, C6,8, END};


const Song themes[2] = {{m_map_m, m_map_b, 0x63, 0x80}, {m_world_m, m_world_b, 0x63, 0x80}};        /* M_MAP, M_WORLD */
const uint8_t *const jingles[7][2] = {{j_clear_m, j_clear_b}, {j_world_m, j_world_b}, {j_start_m, j_start_b}, {j_perf_m, j_perf_b},
    {j_unlock_m, j_unlock_b}, {j_go_m, j_go_b}, {j_medal_m, j_medal_b}};      /* by JG_* */
