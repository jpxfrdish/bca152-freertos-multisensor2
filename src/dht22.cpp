#include "dht22.h"

#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"

// The DHT22 uses a timing-based single-wire protocol (microsecond pulses).
// The 40-bit read (~5 ms) runs in a critical section so a task switch or
// interrupt cannot stretch a pulse and corrupt the bits.
static portMUX_TYPE s_dhtMux = portMUX_INITIALIZER_UNLOCKED;

// Waits while the pin stays at 'level'. Returns how long it stayed (us),
// or -1 if it stayed longer than timeoutUs.
static int waitWhileLevel(gpio_num_t pin, int level, int timeoutUs)
{
    const int64_t start = esp_timer_get_time();
    while (gpio_get_level(pin) == level) {
        if ((esp_timer_get_time() - start) > timeoutUs) {
            return -1;
        }
    }
    return (int)(esp_timer_get_time() - start);
}

esp_err_t dht22_decode(const uint8_t data[5], float *temperature, float *humidity)
{
    const uint8_t sum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
    if (sum != data[4]) {
        return ESP_ERR_INVALID_CRC;
    }

    const uint16_t rawHum = (uint16_t)((data[0] << 8) | data[1]);
    const uint16_t rawTemp = (uint16_t)(((data[2] & 0x7F) << 8) | data[3]);

    *humidity = rawHum / 10.0f;
    *temperature = rawTemp / 10.0f;
    if (data[2] & 0x80) {          // bit 15 = sign bit (negative temperature)
        *temperature = -*temperature;
    }
    return ESP_OK;
}

esp_err_t dht22_read(gpio_num_t pin, float *temperature, float *humidity)
{
    uint8_t data[5] = {0, 0, 0, 0, 0};

    // Open-drain: writing 1 releases the line (pull-up makes it high),
    // writing 0 pulls it low. We can read the line in the same mode.
    gpio_set_direction(pin, GPIO_MODE_INPUT_OUTPUT_OD);
    gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);

    // Start signal: hold the line low for >1 ms.
    gpio_set_level(pin, 0);
    esp_rom_delay_us(1200);

    esp_err_t err = ESP_OK;

    portENTER_CRITICAL(&s_dhtMux);
    gpio_set_level(pin, 1);   // release the line

    // Sensor response: line goes low ~80 us, then high ~80 us.
    if (waitWhileLevel(pin, 1, 100) < 0 ||
        waitWhileLevel(pin, 0, 100) < 0 ||
        waitWhileLevel(pin, 1, 100) < 0) {
        err = ESP_ERR_TIMEOUT;
    }

    // 40 data bits: each = ~50 us low, then high for ~27 us ("0") or ~70 us ("1").
    for (int i = 0; i < 40 && err == ESP_OK; i++) {
        if (waitWhileLevel(pin, 0, 100) < 0) {
            err = ESP_ERR_TIMEOUT;
            break;
        }
        const int highUs = waitWhileLevel(pin, 1, 100);
        if (highUs < 0) {
            err = ESP_ERR_TIMEOUT;
            break;
        }
        data[i / 8] = (uint8_t)(data[i / 8] << 1);
        if (highUs > 40) {
            data[i / 8] |= 1;
        }
    }
    portEXIT_CRITICAL(&s_dhtMux);

    if (err != ESP_OK) {
        return err;
    }
    return dht22_decode(data, temperature, humidity);
}