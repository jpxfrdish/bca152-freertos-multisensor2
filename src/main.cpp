#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rtos_objects.h"
#include "sensors.h"

static const char *TAG = "main";

// TEMPORARY consumer to verify the queue (replaced by DisplayTask in Phase 6).
static void queueTestTask(void *pvParameters)
{
    (void)pvParameters;
    SensorData received = {};
    for (;;) {
        // Blocked here (no CPU used) until SensorTask sends new data.
        if (xQueueReceive(g_displayQueue, &received, portMAX_DELAY) == pdTRUE) {
            ESP_LOGI("QueueTest", "Received: T=%.2f C  H=%.2f %%  Light=%d %%",
                     received.temperature, received.humidity, received.lightLevel);
        }
    }
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "BCA152 FreeRTOS Multisensor");
    ESP_LOGI(TAG, "System starting...");

    // 1. Hardware initialization
    sensors_init();

    // 2. FreeRTOS object creation
    rtos_objects_create();

    // 3. Task creation
    xTaskCreate(sensorTask, "SensorTask", 4096, NULL, 2, NULL);
    xTaskCreate(queueTestTask, "QueueTest", 3072, NULL, 1, NULL);
}