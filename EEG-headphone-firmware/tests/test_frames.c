#include <assert.h>
#include <stdio.h>
#include "ads1299_frame.h"

int main(void)
{
    assert(ads_channel_count(0x3c) == 4);
    assert(ads_channel_count(0x3d) == 6);
    assert(ads_channel_count(0x3e) == 8);
    assert(ads_channel_count(0x00) == 0);
    assert(ads_channel_count(0xff) == 0);
    assert(ads_channel_count(0x3f) == 0);

    assert(ads_decode_sample((uint8_t[]){0, 0, 0}) == 0);
    assert(ads_decode_sample((uint8_t[]){0x7f, 0xff, 0xff}) == 8388607);
    assert(ads_decode_sample((uint8_t[]){0x80, 0, 0}) == -8388608);
    assert(ads_decode_sample((uint8_t[]){0xff, 0xff, 0xff}) == -1);

    uint8_t raw[27] = {0xc0, 0x01, 0x02, 0xff, 0xff, 0xff, 0, 0, 42};
    ads_frame_t frame;
    assert(ads_decode_frame(raw, 27, 8, &frame));
    assert(frame.status == 0xc00102);
    assert(frame.channel[0] == -1 && frame.channel[1] == 42);
    assert(ads_decode_frame(raw, 15, 4, &frame));
    assert(ads_decode_frame(raw, 21, 6, &frame));
    assert(!ads_decode_frame(raw, 26, 8, &frame));
    assert(!ads_decode_frame(raw, 27, 7, &frame));
    raw[0] = 0xff;
    assert(!ads_decode_frame(raw, 27, 8, &frame));
    puts("ADS1299 frame tests passed");
}
