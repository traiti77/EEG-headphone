#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include "hardware/spi.h"

// GPIO numbers from the final PCB
#define ADS_SPI       spi0
#define ADS_SPI_HZ    500000u
#define ADS_RESET     15u
#define ADS_MISO      16u
#define ADS_CS        17u
#define ADS_SCK       18u
#define ADS_MOSI      19u
#define ADS_DRDY      20u

#endif
