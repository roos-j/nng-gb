/* Memory shared by modes: the proof screen's large buffers in normal play, the sandbox's stack in
   sandbox mode (the sandbox never runs while a level is open). */
#ifndef MODEMEM_H
#define MODEMEM_H
#include <stdint.h>
#include "engine.h"
typedef struct {
    uint8_t scratch[1280];          /* map buffer / term editor (common.c) */
    State st_;                      /* proof state (engine.c) */
    uint8_t pb[160];                /* rendered expression (main.c) */
    uint8_t vlines[60][20];         /* proof screen lines (view.c: ten hypotheses of the greatest length fit) */
    uint8_t abuf[200];              /* hint anchors (main.c) */
    uint8_t pbuf[3][ML];            /* engine scratch (engine.c) */
    uint8_t etmp[6][ML + 8];        /* engine work buffers tmp, ibuf, sbuf, mbuf, rbuf, nebuf */
    uint8_t atoms[10][ML];          /* tauto atoms (engine.c) */
    int8_t forced[10];
} ProofBufs;
typedef union { ProofBufs p; uint8_t raw[sizeof(ProofBufs)]; } ModeMem;
extern ModeMem MM;
#define bar_tab ((uint8_t **)(MM.p.scratch + 1200))         /* 19 pointers: the bar of the results screen (results.c, common.c) */
#define MODEMEM_SIZE sizeof(ModeMem)
#endif
