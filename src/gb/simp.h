#ifndef SIMP_H
#define SIMP_H
#include <stdint.h>
#include <gb/gb.h>
#define MAXSIMP 6                       /* so many theorems can be given to simp */
uint8_t t_simp(uint8_t loc) BANKED;
uint8_t t_simp_add(void) BANKED;
uint8_t t_simp_all(void) BANKED;
#endif
