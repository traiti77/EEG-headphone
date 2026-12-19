#ifndef ADS1299_H
#define ADS1299_H

#include "ads1299_frame.h"

typedef enum {
    ADS_TEST_SIGNAL,
    ADS_INPUT_SHORTED,
    ADS_BENCH_INPUT
} ads_mode_t;

typedef struct {
    uint8_t id;
    unsigned channels;
    uint8_t failed_reg;
    uint8_t expected;
    uint8_t received;
} ads_device_t;

void ads_init_pins(void);
bool ads_configure(ads_device_t *adc, ads_mode_t mode);
void ads_start(void);
void ads_stop(void);
bool ads_read_frame(const ads_device_t *adc, ads_frame_t *frame);

#endif
