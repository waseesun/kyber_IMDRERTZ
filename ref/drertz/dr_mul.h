#ifndef DR_MUL_H
#define DR_MUL_H

#include <stdint.h>
#include "word.h"

uint8_t dr_mul(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_word *product
);

#endif