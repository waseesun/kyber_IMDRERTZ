#ifndef DR_COMPRESSOR_H
#define DR_COMPRESSOR_H

#include <stdint.h>
#include "dr_column_rep.h"

uint8_t dr_compressor(
    struct dr_column_rep *column_rep
);

#endif