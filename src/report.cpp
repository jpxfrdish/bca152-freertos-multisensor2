#include "report.h"

#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "rtos_objects.h"
#include "sensors.h"
#include "serial_log.h"

static const char *TAG = "ReportTask";

static constexpr TickType_t REPORT_PERIOD = pdMS_TO_TICKS(5000);

// Fault experiment 3: set to 200 to make the report slow and widen the race window.
static constexpr uint32_t LINE_DELAY_MS = 0;

static void pauseBetweenLines(void)
{
    if (LINE_DELAY_MS > 0) {
        vTaskDelay(pdMS_TO_TICKS(LINE_DELAY_MS));
    }
}

void reportTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t lastWakeTime = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&lastWakeTime, REPORT_PERIOD);

        SensorData data = {};
        const bool haveData = (xQueuePeek(g_displayQueue, &data, 0) == pdTRUE);
        const EventBits_t bits = xEventGroupGetBits(g_systemEvents);

        // The whole block is ONE critical section on the serial port.
        serial_lock();
        LOGI(TAG, "------- STATUS REPORT -------");
        pauseBetweenLines();
        LOGI(TAG, "State  : %s", (bits & EVENT_ACTIVE) ? "ACTIVE" : "INACTIVE");
        pauseBetweenLines();
        LOGI(TAG, "Motion : %s", (bits & EVENT_MOTION) ? "YES" : "NO");
        pauseBetweenLines();
        LOGI(TAG, "Alarm  : %s", (bits & EVENT_ALARM) ? "ON" : "OFF");
        pauseBetweenLines();
        if (haveData) {
            LOGI(TAG, "Data   : T=%.1f C  H=%.1f %%  Light=%d %%",
                 data.temperature, data.humidity, data.lightLevel);
        } else {
            LOGI(TAG, "Data   : no sensor data yet");
        }
        pauseBetweenLines();
        LOGI(TAG, "-----------------------------");
        serial_unlock();
    }
}