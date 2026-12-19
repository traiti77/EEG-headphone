#include <inttypes.h>
#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/stdio_usb.h"
#include "hardware/sync.h"
#include "ads1299.h"
#include "board_pins.h"

static volatile uint32_t sample_number;
static volatile uint64_t sample_time;

static void on_drdy(unsigned gpio, uint32_t events)
{
    if (gpio == ADS_DRDY && (events & GPIO_IRQ_EDGE_FALL)) {
        sample_time = time_us_64();
        ++sample_number;
    }
}

static uint32_t get_latest(uint64_t *timestamp)
{
    uint32_t irq_state = save_and_disable_interrupts();
    uint32_t number = sample_number;
    *timestamp = sample_time;
    restore_interrupts(irq_state);
    return number;
}

static void run_test(ads_mode_t mode)
{
    ads_device_t adc;
    ads_init_pins();
    if (!ads_configure(&adc, mode)) {
        if (!adc.channels)
            printf("# unexpected ADC ID: 0x%02x; check power and SPI\n", adc.id);
        else
            printf("# register 0x%02x: wrote 0x%02x, read 0x%02x\n",
                   adc.failed_reg, adc.expected, adc.received);
        ads_stop();
        return;
    }

    printf("# ADC ID 0x%02x, %u channels, 250 SPS, gain 24\n",
           adc.id, adc.channels);
    printf("sample,time_us,skipped,status");
    for (unsigned i = 0; i < adc.channels; ++i)
        printf(",ch%u", i + 1);
    printf("\n");

    sample_number = 0;
    sample_time = 0;
    gpio_set_irq_enabled_with_callback(ADS_DRDY, GPIO_IRQ_EDGE_FALL,
                                       true, on_drdy);
    ads_start();

    uint32_t last = 0;
    uint64_t last_edge = time_us_64();
    while (stdio_usb_connected()) {
        if (getchar_timeout_us(0) == 'q')
            break;

        uint64_t stamp;
        uint32_t number = get_latest(&stamp);
        if (number == last) {
            if (time_us_64() - last_edge > 500000u) {
                printf("# no DRDY edge for 500 ms; check clock and DRDY\n");
                break;
            }
            tight_loop_contents();
            continue;
        }

        ads_frame_t frame;
        if (!ads_read_frame(&adc, &frame)) {
            printf("# invalid ADC status; stopping\n");
            break;
        }

        // If the next edge arrived mid-read, don't label that frame as
        // the previous conversion. The next valid row will show the gap.
        uint64_t ignored;
        if (get_latest(&ignored) != number)
            continue;

        printf("%" PRIu32 ",%" PRIu64 ",%" PRIu32 ",%06" PRIx32,
               number, stamp, number - last - 1, frame.status);
        for (unsigned i = 0; i < adc.channels; ++i)
            printf(",%" PRId32, frame.channel[i]);
        printf("\n");

        last = number;
        last_edge = stamp;
    }

    gpio_set_irq_enabled(ADS_DRDY, GPIO_IRQ_EDGE_FALL, false);
    ads_stop();
    printf("# stopped\n");
}

int main(void)
{
    stdio_init_all();

    // At boot, leave the ADC GPIO alone. This makes USB bring-up possible
    // even if the ADC isn't populated or the SPI nets aren't connected.
    for (;;) {
        while (!stdio_usb_connected())
            sleep_ms(50);

        printf("\n# EEG headphone / RP2354A\n");
        printf("# t = internal test, s = shorted inputs, a = external bench input\n");
        printf("# q = stop. No electrodes connected during testing.\n");

        while (stdio_usb_connected()) {
            int c = getchar_timeout_us(100000);
            if (c == 't')
                run_test(ADS_TEST_SIGNAL);
            else if (c == 's')
                run_test(ADS_INPUT_SHORTED);
            else if (c == 'a')
                run_test(ADS_BENCH_INPUT);
        }
    }
}
