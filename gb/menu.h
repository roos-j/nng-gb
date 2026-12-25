/* The menu over the world map and the screens behind it (menu.c). */
#ifndef MENU_H
#define MENU_H
#include <stdint.h>
#include <gb/gb.h>
enum { MENU_RESUME, MENU_LIBRARY, MENU_ABOUT, MENU_FILE, MENU_SETTINGS, MENU_QUIT, MENU_N };
uint8_t map_menu(uint8_t row) BANKED;           /* row: the first row of the map on the screen. Not for MENU_RESUME: the map's tiles are lost */
void menu_screen(uint8_t which) BANKED;         /* on a cleared text screen */
void opts_load(void) BANKED;
#endif
