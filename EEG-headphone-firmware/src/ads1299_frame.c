#include "ads1299_frame.h"

unsigned ads_channel_count(uint8_t id)
{
    // Ignore the silicon revision. Bits 4:2 identify the ADS1299 family.
    if ((id & 0x1c) != 0x1c)
        return 0;

    switch (id & 0x03) {
        case 0: return 4;
        case 1: return 6;
        case 2: return 8;
        default: return 0;
    }
}

int32_t ads_decode_sample(const uint8_t bytes[3])
{
    uint32_t raw = ((uint32_t)bytes[0] << 16) |
                   ((uint32_t)bytes[1] << 8) | bytes[2];
    // The ADC sends signed 24-bit samples, most significant byte first.
    return (raw & 0x800000u) ? (int32_t)raw - 0x1000000 : (int32_t)raw;
}

bool ads_decode_frame(const uint8_t *bytes, size_t length, unsigned channels,
                      ads_frame_t *frame)
{
    if (!bytes || !frame || (channels != 4 && channels != 6 && channels != 8)
        || length != 3u + 3u * channels)
        return false;

    // The top four status bits should always be 1100.
    if ((bytes[0] & 0xf0) != 0xc0)
        return false;

    *frame = (ads_frame_t){0};
    frame->status = ((uint32_t)bytes[0] << 16) |
                    ((uint32_t)bytes[1] << 8) | bytes[2];

    for (unsigned i = 0; i < channels; ++i)
        frame->channel[i] = ads_decode_sample(bytes + 3u + 3u * i);
    return true;
}
