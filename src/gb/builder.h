/* the builder for numbers and statements (builder.c) */
#ifndef BUILDER_H
#define BUILDER_H
#include <stdint.h>
#include <gb/gb.h>
#define TB_NUM 0        /* a number, _ allowed */
#define TB_USE 1
#define TB_HAVE 2
#define TB_CASES 3
uint8_t term_builder(uint8_t what, uint8_t *out) BANKED;
#endif
