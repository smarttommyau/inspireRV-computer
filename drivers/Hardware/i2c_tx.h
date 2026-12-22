// ===================================================================================
// Basic I2C Master Functions (write only) for CH32V003                       * v1.0 *
// ===================================================================================

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "ch32v003fun.h"

#define I2C_CLKRATE   400000
#define I2C_REMAP     0

void I2C_init(void);
void I2C_start(uint8_t addr);
void I2C_write(uint8_t data);
void I2C_stop(void);

#ifdef __cplusplus
};
#endif
