#ifndef DRBV_H
#define DRBV_H

#include <stdint.h>

uint8_t drb_is_valid(uint8_t rail0, uint8_t rail1);
uint8_t drb_is_spacer(uint8_t rail0, uint8_t rail1);

#endif