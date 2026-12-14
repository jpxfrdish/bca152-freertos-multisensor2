#pragma once

#include <stdint.h>
#include "driver/gpio.h"
#include "esp_err.h"

// Reads one measurement from a DHT22 sensor on the given GPIO.
// Returns ESP_OK, ESP_ERR_TIMEOUT (no/invalid response) or ESP_ERR_INVALID_CRC.
esp_err_t dht22_read(gpio_num_t pin, float *temperature, float *humidity);

// Pure conversion of the 5 raw bytes -> values (no hardware, unit-testable).
esp_err_t dht22_decode(const uint8_t data[5], float *temperature, float *humidity);