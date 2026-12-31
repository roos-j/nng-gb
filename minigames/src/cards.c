/* the menu, the card before a game and the one after it; the best scores (cartridge RAM) */
#include "common.h"
static const char * const title[8] = { "Rewrite Rush", "Tauto or not?", "Prime Sieve", "Euclid's Tiles", "Nim with Gregor", "Successor Stack", "Fetch!", "Domino Induction" };
static const char * const host[8] = { "Sensei", "Herr K.", "Octavia", "Max Pain", "Gregor", "The Count", "Little Fermat", "Dr. Rieux" };
static const char * const says[8][3] = {
    { "A goal comes.", "You rewrite.", "Do not think!" }, { "True or false?", "Everything", "else is style." }, { "Only primes", "may enter my", "basket." }, { "Cut it square!", "And leave me", "no crumbs!" },
    { "You may even", "choose who", "starts. Heh." }, { "One successor!", "Two of them!", "Ha ha ha!" }, { "Woof! Stick!", "Woof! Woof!", "" }, { "One falls, so", "the next one", "falls. Always." } };
static const char * const rules[8][6] = {
    { "Press the arrow of", "the theorem that", "rw can use before", "the goal gets to", "you.", "" },
    { "Is it true for all", "P, Q and R?", "", "Ⓐ true   Ⓑ false", "", "Mind the clock." },
    { "← → move", "Ⓑ   run", "", "Catch the primes.", "Let all the other", "numbers fall." },
    { "Hold Ⓐ: the knife", "opens. Let go at", "the largest square", "that still fits.", "The last square is", "the gcd." },
    { "Take stones in", "turns. Whoever", "takes the last one", "wins.", "", "← → number  Ⓐ take" },
    { "Ⓐ drops the block.", "What sticks out", "is cut off.", "", "How far can you", "count?" },
    { "Ⓐ throws. Five", "sticks. The nearer", "to the pond, the", "better. But not", "into it: the mark", "shows the shore." },
    { "Ⓐ small, reaches 2", "Ⓑ tall, reaches 3", "Ⓣ push the first", "", "All must fall, up", "to the black one." } };
#define SAVE ((uint8_t *)0xA000)
static uint16_t best[8]; static uint8_t fresh;
static void store(void) {
    uint8_t i, c = 0;
    ENABLE_RAM; SWITCH_RAM(0);
    SAVE[0] = 'M'; SAVE[1] = 'G'; SAVE[2] = '1';
    for (i = 0; i < 16; i++) { SAVE[4 + i] = ((uint8_t *)best)[i]; c += SAVE[4 + i] + i; }
    SAVE[3] = c; DISABLE_RAM;
}
void scores_load(void) BANKED {
    uint8_t i, c = 0;
    ENABLE_RAM; SWITCH_RAM(0);
    for (i = 0; i < 16; i++) { ((uint8_t *)best)[i] = SAVE[4 + i]; c += SAVE[4 + i] + i; }
    i = SAVE[0] == 'M' && SAVE[1] == 'G' && SAVE[2] == '1' && SAVE[3] == c;
    DISABLE_RAM;
    if (!i) for (i = 0; i < 8; i++) best[i] = 0;
}
static void speech(uint8_t g, uint8_t y) {
    uint8_t i;
    face(g, 1, y);
    fill(5, y, 15, 4, ' ');
    at(6, y, host[g]); put(6 + strlen(host[g]), y, ':');
    for (i = 0; i < 3; i++) at(6, y + 1 + i, says[g][i]);
}
void menu(void) BANKED {
    uint8_t i;
    screen_off();
    fill(0, 0, 20, 1, T_BLACK); fill(0, 2, 20, 1, T_BLACK); at(5, 1, "MINIGAMES");
    for (i = 0; i < 8; i++) { at(1, 3 + i, title[i]); if (best[i]) num(17, 3 + i, best[i], 3); }
    fill(0, 11, 20, 1, T_FRAME + 1); at(1, 17, "Ⓐ play"); at(9, 17, "test ROM 1");
    put(0, 3 + game, 3); speech(game, 12);
    screen_on(); 
    for (;;) {
        joy(); quit = 0; i = game;
        if (kn & J_DOWN) i = (i + 1) & 7;
        if (kn & J_UP) i = (i - 1) & 7;
        if (i != game) { put(0, 3 + game, ' '); game = i; put(0, 3 + game, 3); sfx(S_MOVE); speech(game, 12); }
        if (kn & (J_A | J_START)) { sfx(S_OK); return; }
    }
}
uint8_t intro(uint8_t g) BANKED {
    uint8_t i;
    screen_off();
    at(1, 0, title[g]); fill(0, 1, 20, 1, T_FRAME + 1);
    speech(g, 2);
    for (i = 0; i < 6; i++) at(1, 8 + i, rules[g][i]);
    at(1, 15, "Best"); num(6, 15, best[g], 0); at(11, 15, "Ⓢ pause");
    at(1, 17, "Ⓐ start"); at(11, 17, "Ⓑ menu");
    screen_on();
    for (;;) {
        joy(); quit = 0;
        if (kn & (J_A | J_START)) { sfx(S_OK); return 1; }
        if (kn & J_B) return 0;
    }
}
static const uint8_t good[8] = { 15, 15, 20, 25, 5, 15, 40, 5 };       /* from here on the host is impressed */
static const char * const verdict[8][3] = {
    { "Breathe. Then", "again.", "" }, { "How regrettable.", "And how", "instructive." }, { "The numbers", "deceived you.", "" }, { "You call that", "a square?!", "" },
    { "I was not even", "trying.", "" }, { "It fell! But", "you can count", "again. Ha ha!" }, { "Woof?", "", "" }, { "Look for the", "step that is", "missing." } };
static const char * const praise[8][3] = {
    { "You rewrote", "before you", "thought. Good." }, { "I have nothing", "to object.", "Remarkable." }, { "Euclid would", "be charmed.", "" }, { "MAGNIFICENT!", "Not a crumb!", "" },
    { "You know the", "trick. Do not", "tell anyone." }, { "So many", "successors!", "Ha ha ha ha!" }, { "WOOF! WOOF!", "WOOF!", "" }, { "Every one of", "them. That is", "induction." } };
void result(uint8_t g) BANKED {
    uint8_t i, p = score >= good[g];
    fresh = score > best[g];
    if (fresh) { best[g] = score; store(); }
    screen_off();
    at(1, 0, title[g]); fill(0, 1, 20, 1, T_FRAME + 1);
    face(g, 1, 3); at(6, 3, host[g]); put(6 + strlen(host[g]), 3, ':');
    for (i = 0; i < 3; i++) at(6, 4 + i, p ? praise[g][i] : verdict[g][i]);
    box(2, 9, 16, 5); at(4, 10, "Score"); num(11, 10, score, 4); at(4, 12, "Best"); num(11, 12, best[g], 4);
    if (fresh) at(5, 15, "A new best!");
    at(1, 17, "Ⓐ on");
    screen_on(); sfx(p || fresh ? S_WIN : S_LOSE);
    wait(20); wait_key(); quit = 0;
}
