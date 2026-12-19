#include "ads1299.h"
#include "board_pins.h"
#include "pico/stdlib.h"

enum {
    CMD_START = 0x08, CMD_STOP = 0x0a,
    CMD_RDATAC = 0x10, CMD_SDATAC = 0x11,
    CMD_RREG = 0x20, CMD_WREG = 0x40,
    REG_ID = 0x00, REG_CONFIG1 = 0x01, REG_CONFIG2 = 0x02,
    REG_CONFIG3 = 0x03, REG_LOFF = 0x04, REG_CH1SET = 0x05,
    REG_BIAS_SENSP = 0x0d, REG_BIAS_SENSN = 0x0e,
    REG_LOFF_SENSP = 0x0f, REG_LOFF_SENSN = 0x10,
    REG_MISC1 = 0x15
};

static void output(unsigned pin, bool high)
{
    gpio_init(pin);
    gpio_put(pin, high);
    gpio_set_dir(pin, GPIO_OUT);
}

static void select_ads(void)
{
    gpio_put(ADS_CS, false);
    sleep_us(5);
}

static void deselect_ads(void)
{
    sleep_us(5);
    gpio_put(ADS_CS, true);
    sleep_us(5);
}

static uint8_t transfer(uint8_t tx)
{
    uint8_t rx;
    spi_write_read_blocking(ADS_SPI, &tx, &rx, 1);
    // Leave time for the command decoder between register bytes.
    sleep_us(5);
    return rx;
}

static void command(uint8_t cmd)
{
    select_ads();
    transfer(cmd);
    deselect_ads();
}

static uint8_t read_reg(uint8_t reg)
{
    select_ads();
    transfer(CMD_RREG | reg);
    transfer(0);  // one register
    uint8_t value = transfer(0);
    deselect_ads();
    return value;
}

static bool write_reg(ads_device_t *adc, uint8_t reg, uint8_t value,
                      uint8_t mask)
{
    select_ads();
    transfer(CMD_WREG | reg);
    transfer(0);
    transfer(value);
    deselect_ads();

    uint8_t actual = read_reg(reg);
    if ((actual & mask) == (value & mask))
        return true;

    adc->failed_reg = reg;
    adc->expected = value;
    adc->received = actual;
    return false;
}

void ads_init_pins(void)
{
    // Only called once the serial command requests an ADC test.
    output(ADS_CS, true);
    output(ADS_RESET, true);
    gpio_init(ADS_DRDY);
    gpio_set_dir(ADS_DRDY, GPIO_IN);
    gpio_pull_up(ADS_DRDY);

    spi_init(ADS_SPI, ADS_SPI_HZ);
    spi_set_format(ADS_SPI, 8, SPI_CPOL_0, SPI_CPHA_1, SPI_MSB_FIRST);
    gpio_set_function(ADS_SCK, GPIO_FUNC_SPI);
    gpio_set_function(ADS_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(ADS_MISO, GPIO_FUNC_SPI);
    gpio_pull_up(ADS_MISO);
}

bool ads_configure(ads_device_t *adc, ads_mode_t mode)
{
    *adc = (ads_device_t){0};

    sleep_ms(250);
    gpio_put(ADS_RESET, false);
    sleep_ms(2);
    gpio_put(ADS_RESET, true);
    sleep_ms(10);

    // Reset puts the ADC back into continuous read mode.
    command(CMD_SDATAC);
    command(CMD_STOP);

    adc->id = read_reg(REG_ID);
    adc->channels = ads_channel_count(adc->id);
    if (!adc->channels)
        return false;

    // 250 samples/sec; internal reference on; bias amp and lead-off off.
    // CONFIG3 bit 0 is read-only, so don't use it in the comparison.
    if (!write_reg(adc, REG_CONFIG1, 0x96, 0xff) ||
        !write_reg(adc, REG_CONFIG2, mode == ADS_TEST_SIGNAL ? 0xd0 : 0xc0, 0xff) ||
        !write_reg(adc, REG_CONFIG3, 0xe8, 0xfe) ||
        !write_reg(adc, REG_LOFF, 0x00, 0xff) ||
        !write_reg(adc, REG_BIAS_SENSP, 0x00, 0xff) ||
        !write_reg(adc, REG_BIAS_SENSN, 0x00, 0xff) ||
        !write_reg(adc, REG_LOFF_SENSP, 0x00, 0xff) ||
        !write_reg(adc, REG_LOFF_SENSN, 0x00, 0xff) ||
        !write_reg(adc, REG_MISC1, 0x00, 0xff))
        return false;
    sleep_ms(150);

    uint8_t mux = mode == ADS_TEST_SIGNAL ? 5u :
                  mode == ADS_INPUT_SHORTED ? 1u : 0u;
    for (unsigned ch = 0; ch < adc->channels; ++ch) {
        // PGA gain 24, SRB2 disconnected, mux set by the test mode.
        if (!write_reg(adc, REG_CH1SET + ch, 0x60 | mux, 0xff))
            return false;
    }
    return true;
}

void ads_start(void)
{
    // R45 pulls the hardware START pin low. Start over SPI.
    command(CMD_START);
    command(CMD_RDATAC);
}

void ads_stop(void)
{
    command(CMD_SDATAC);
    command(CMD_STOP);
}

bool ads_read_frame(const ads_device_t *adc, ads_frame_t *frame)
{
    uint8_t rx[3 + 3 * ADS_MAX_CHANNELS];
    size_t len = 3u + 3u * adc->channels;
    if (!adc->channels || adc->channels > ADS_MAX_CHANNELS)
        return false;

    select_ads();
    spi_read_blocking(ADS_SPI, 0, rx, len);
    deselect_ads();

    return ads_decode_frame(rx, len, adc->channels, frame);
}
