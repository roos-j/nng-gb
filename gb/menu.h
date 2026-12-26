/* The menu over the maps and the screens behind it (menu.c). */
#ifndef MENU_H
#define MENU_H
#include <stdint.h>
#include <gb/gb.h>
enum { MENU_RESUME, MENU_LIBRARY, MENU_ABOUT, MENU_FILE, MENU_SETTINGS, MENU_QUIT, MENU_N };
uint8_t map_menu(uint8_t song) BANKED;          /* 0: the map is untouched; else it must be drawn again. song: the map's */
void opts_load(void) BANKED;
void opts_file(void) BANKED;         /* the font size of the file that was chosen */
#endif
