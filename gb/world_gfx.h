#define N_BASE 44
#define N_HERO_TILES 28
#define LMW 7
#define LMH 5
#define POOL 35
#define NPOOL 5
#define FREE0 172
#define LM_SLOTS 188
#define MT_GRASS 128
#define MT_GRASS2 129
#define MT_FLOWER 130
#define MT_ROCK 131
#define MT_BAND 132
#define MT_BORDER 133
#define MT_PATH0 134
#define MT_PATH1 135
#define MT_PATH2 136
#define MT_PATH3 137
#define MT_PATH4 138
#define MT_PATH5 139
#define MT_PATH6 140
#define MT_PATH7 141
#define MT_PATH8 142
#define MT_PATH9 143
#define MT_PATH10 144
#define MT_PATH11 145
#define MT_PATH12 146
#define MT_PATH13 147
#define MT_PATH14 148
#define MT_PATH15 149
#define MT_OPEN1 150
#define MT_OPEN2 151
#define MT_OPEN4 152
#define MT_OPEN8 153
#define MT_OPEN10 154
#define MT_DONE1 155
#define MT_DONE2 156
#define MT_DONE4 157
#define MT_DONE8 158
#define MT_DONE10 159
#define MT_LOCK1 160
#define MT_LOCK2 161
#define MT_LOCK4 162
#define MT_LOCK8 163
#define MT_LOCK10 164
#define MT_LOCKOPEN1 165
#define MT_LOCKOPEN2 166
#define MT_LOCKOPEN4 167
#define MT_LOCKOPEN8 168
#define MT_LOCKOPEN10 169
#define MT_DOOR 170
#define MT_PERFECT 171
#define LM_HOME 11
#define LM_CASTLE 12
#define LM_SANDBOX 13
#define LM_SHOP 14
#define WM_THEME 11
#define LM_VAR 15      /* + w: world w's landmark on its own ground, + 11 + w: the castle there */
extern const uint8_t * const lm_px[];
extern const uint8_t lm_nt[];
extern const uint8_t lm_cells[][35];
extern const uint8_t * const lmv_px[];
extern const uint8_t lmv_nt[];
extern const uint8_t lmv_cells[][35];
#define GROUND_BANK 53
extern const uint8_t map_ground[];
#define LM_BANK 8
#define LMV_BANK 57
void lm_place(uint8_t id, uint8_t base, uint8_t *dst, uint8_t stride);
uint8_t lm_ntiles(uint8_t id);
void lm_load_at(uint8_t id, uint8_t base);
extern const uint8_t path_t[16], nopen_t[16], ndone_t[16], nlock_t[16], nlockopen_t[16];
