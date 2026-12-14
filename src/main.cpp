#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "dht22.h"

static const char *TAG = "main";
static constexpr gpio_num_t DHT22_PIN = GPIO_NUM_4;

// Temporary test task: verify the DHT22 before building the real SensorTask.
static void dhtTestTask(void *pvParameters)
{
    vTaskDelay(pdMS_TO_TICKS(1000));   // DHT22 needs ~1 s after power-up
    for (;;) {
        float temperature = 0.0f;
        float humidity = 0.0f;
        const esp_err_t err = dht22_read(DHT22_PIN, &temperature, &humidity);
        if (err == ESP_OK) {
            ESP_LOGI("DHT22", "Temperature: %.2f C", temperature);
            ESP_LOGI("DHT22", "Humidity: %.2f %%", humidity);
        } else {
            ESP_LOGW("DHT22", "Read failed: %s", esp_err_to_name(err));
        }
        vTaskDelay(pdMS_TO_TICKS(2000));   // DHT22 max sample rate: 0.5 Hz
    }
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "BCA152 FreeRTOS Multisensor");
    ESP_LOGI(TAG, "System starting...");

    xTaskCreate(dhtTestTask, "DhtTest", 3072, NULL, 2, NULL);
}