#ifndef ADS1299_FRAME_H
#define ADS1299_FRAME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ADS_MAX_CHANNELS 8

typedef struct {
    uint32_t status;
    int32_t channel[ADS_MAX_CHANNELS];
} ads_frame_t;

unsigned ads_channel_count(uint8_t id);
int32_t ads_decode_sample(const uint8_t bytes[3]);
bool ads_decode_frame(const uint8_t *bytes, size_t length, unsigned channels,
                      ads_frame_t *frame);

#endif
