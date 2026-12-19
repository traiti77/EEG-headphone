#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include "hardware/spi.h"

// U1 to U9, final PCB. GPIO21 (MSU_START) is not wired to
// MCU_START; use the SPI START command instead.
#define ADS_SPI       spi0
#define ADS_SPI_HZ    500000u
#define ADS_RESET     15u
#define ADS_MISO      16u
#define ADS_CS        17u
#define ADS_SCK       18u
#define ADS_MOSI      19u
#define ADS_DRDY      20u

#endif
