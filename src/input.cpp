#include "serial_log.h"
#include "input.h"

#include <stdint.h>

#include "display_mode.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "rtos_objects.h"

static const char *TAG = "InputTask";

static constexpr gpio_num_t ENC_CLK = GPIO_NUM_32;
static constexpr gpio_num_t ENC_DT = GPIO_NUM_33;

// Interrupt handler: runs on every falling edge of CLK.
// Kept as short as possible: read DT, queue one step, return.
static void encoderIsr(void *arg)
{
    (void)arg;
    if (g_encoderQueue == nullptr) {
        return;   // RTOS objects not created yet
    }
    // At the falling edge of CLK: DT high = clockwise, DT low = counterclockwise.
    const int8_t step = gpio_get_level(ENC_DT) ? 1 : -1;
    BaseType_t higherPriorityTaskWoken = pdFALSE;
    xQueueSendFromISR(g_encoderQueue, &step, &higherPriorityTaskWoken);
    portYIELD_FROM_ISR(higherPriorityTaskWoken);   // switch to InputTask right away if needed
}

void input_init(void)
{
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = (1ULL << ENC_CLK) | (1ULL << ENC_DT);
    cfg.mode = GPIO_MODE_INPUT;
    cfg.pull_up_en = GPIO_PULLUP_ENABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
    cfg.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&cfg));

    ESP_ERROR_CHECK(gpio_set_intr_type(ENC_CLK, GPIO_INTR_NEGEDGE));
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(ENC_CLK, encoderIsr, nullptr));
}

void inputTask(void *pvParameters)
{
    (void)pvParameters;
    DisplayMode mode = DisplayMode::TEMPERATURE;
    int8_t step = 0;

    for (;;) {
        // Blocked (no CPU used) until the ISR queues an encoder step.
        if (xQueueReceive(g_encoderQueue, &step, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        if ((xEventGroupGetBits(g_systemEvents) & EVENT_ACTIVE) == 0) {
            LOGI(TAG, "Step ignored (system INACTIVE)");
            continue;   // encoder is only active in the ACTIVE state
        }

        mode = (step > 0) ? nextDisplayMode(mode) : previousDisplayMode(mode);
        xQueueOverwrite(g_modeQueue, &mode);     // publish the new page
        xTaskNotifyGive(g_displayTaskHandle);    // wake DisplayTask to redraw now
        LOGI(TAG, "%s -> %s", (step > 0) ? "CW" : "CCW", displayModeName(mode));
    }
}