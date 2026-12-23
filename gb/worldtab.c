#pragma bank 3
/* constant tables of the map code (world.c, same bank) */
#include <stdint.h>
#include "data.h"
/* road shape inside each world (row of each level) */
const uint8_t lvl_y[NWORLDS][11] = {
    {5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5},           /* Tutorial: an even school walk */
    {7, 4, 7, 10, 7, 4, 7, 10, 7, 4, 7},         /* Addition: waves */
    {4, 7, 10, 4, 7, 10, 4, 7, 10, 4, 7},        /* Multiplication: rows of the array */
    {11, 9, 7, 5, 11, 9, 7, 5, 3, 11, 9},        /* Power: climbing again and again */
    {4, 11, 4, 11, 4, 11, 4, 11, 4, 11, 5},      /* Implication: back and forth over the river */
    {6, 9, 6, 9, 6, 9, 6, 9, 6, 9, 6},           /* Advanced Addition: along the walls */
    {12, 11, 10, 9, 8, 8, 7, 7, 6, 6, 5},         /* <= : each step a little higher */
    {5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5},           /* Advanced Multiplication */
    {4, 4, 10, 10, 4, 4, 10, 10, 5, 4, 10},      /* Algorithm: a square wave signal */
    {9, 6, 9, 6, 9, 6, 9, 6, 9, 6, 9},           /* Divisibility: even steps, like equal slices */
    {9, 8, 6, 9, 6, 4, 9, 6, 4, 3, 7}};
