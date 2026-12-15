#include "serial_log.h"
#include "motion.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "rtos_objects.h"

static const char *TAG = "MotionTask";

static constexpr gpio_num_t PIR_PIN = GPIO_NUM_27;
static constexpr TickType_t MOTION_PERIOD = pdMS_TO_TICKS(100);

void motion_init(void)
{
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = (1ULL << PIR_PIN);
    cfg.mode = GPIO_MODE_INPUT;
    cfg.pull_up_en = GPIO_PULLUP_DISABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_ENABLE;   // defined LOW if the PIR is disconnected
    cfg.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&cfg));
}

void motionTask(void *pvParameters)
{
    (void)pvParameters;
    bool lastLevel = false;
    TickType_t lastWakeTime = xTaskGetTickCount();

    for (;;) {
        const bool level = (gpio_get_level(PIR_PIN) == 1);

        if (level != lastLevel) {   // publish only on changes
            if (level) {
                xEventGroupSetBits(g_systemEvents, EVENT_MOTION);
            } else {
                xEventGroupClearBits(g_systemEvents, EVENT_MOTION);
            }
            xTaskNotifyGive(g_displayTaskHandle);   // Motion page shows it immediately
            LOGI(TAG, "%s", level ? "Motion detected" : "Motion ended");
            lastLevel = level;
        }

        // Short, fixed polling period: a PIR pulse lasts seconds, so 100 ms is responsive.
        vTaskDelayUntil(&lastWakeTime, MOTION_PERIOD);
    }
}