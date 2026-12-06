/* bank 0 (no pragma): constant tables of the map code (its bank is full) */
#include <stdint.h>
#include "data.h"
/* road shape inside each world (row of each level) */
const uint8_t lvl_y[NWORLDS][11] = {
    {5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5},           /* Tutorial: an even school walk */
    {7, 4, 7, 10, 7, 4, 7, 10, 7, 4, 7},         /* Addition: waves */
    {4, 7, 10, 4, 7, 10, 4, 7, 10, 4, 7},        /* Multiplication: rows of the array */
    {11, 9, 7, 5, 11, 9, 7, 5, 3, 11, 9},        /* Power: climbing again and again */
    {4, 11, 4, 11, 4, 11, 4, 11, 4, 11, 4},      /* Implication: back and forth over the river */
    {6, 9, 6, 9, 6, 9, 6, 9, 6, 9, 6},           /* Advanced Addition: along the walls */
    {11, 10, 9, 8, 7, 6, 5, 4, 3, 3, 2},         /* <= : each step a little higher */
    {5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5},           /* Advanced Multiplication */
    {4, 4, 10, 10, 4, 4, 10, 10, 4, 4, 10},      /* Algorithm: a square wave signal */
    {9, 6, 9, 6, 9, 6, 9, 6, 9, 6, 9},           /* Divisibility: even steps, like equal slices */
    {9, 8, 6, 9, 6, 4, 9, 6, 4, 3, 7}};
