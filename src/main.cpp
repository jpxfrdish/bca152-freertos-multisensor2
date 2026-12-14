#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sensors.h"

static const char *TAG = "main";

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "BCA152 FreeRTOS Multisensor");
    ESP_LOGI(TAG, "System starting...");

    // 1. Hardware initialization
    sensors_init();

    // 2. Task creation
    xTaskCreate(sensorTask, "SensorTask", 4096, NULL, 2, NULL);
}