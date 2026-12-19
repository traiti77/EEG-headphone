#ifndef _BOARDS_EEG_HEADPHONE_H
#define _BOARDS_EEG_HEADPHONE_H

<<<<<<< HEAD
// U1 on the PCB is RP2354A with 2 MB stacked flash
=======
>>>>>>> 097d2ef (Add initial ADS1299 firmware)
pico_board_cmake_set(PICO_PLATFORM, rp2350)
#define PICO_RP2350A 1
#define PICO_BOOT_STAGE2_CHOOSE_W25Q080 1
#define PICO_FLASH_SPI_CLKDIV 2
// The RP2354A has 2 MB of flash
pico_board_cmake_set_default(PICO_FLASH_SIZE_BYTES, (2 * 1024 * 1024))
#define PICO_FLASH_SIZE_BYTES (2 * 1024 * 1024)

#endif
