#include "serial_log.h"
#include "alarm.h"

#include "alarm_logic.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "rtos_objects.h"
#include "sensors.h"

static const char *TAG = "AlarmTask";

static constexpr gpio_num_t BUZZER_PIN = GPIO_NUM_26;
static constexpr ledc_mode_t BUZZER_MODE = LEDC_LOW_SPEED_MODE;
static constexpr ledc_channel_t BUZZER_CHANNEL = LEDC_CHANNEL_0;
static constexpr ledc_timer_t BUZZER_TIMER = LEDC_TIMER_0;
static constexpr uint32_t BUZZER_FREQ_HZ = 2000;
static constexpr uint32_t DUTY_ON = 512;   // 50 % of 10-bit range (0..1023)
static constexpr uint32_t DUTY_OFF = 0;

void alarm_init(void)
{
    // A piezo buzzer needs an oscillating signal -> 2 kHz PWM from the LEDC peripheral.
    ledc_timer_config_t timerCfg = {};
    timerCfg.speed_mode = BUZZER_MODE;
    timerCfg.duty_resolution = LEDC_TIMER_10_BIT;
    timerCfg.timer_num = BUZZER_TIMER;
    timerCfg.freq_hz = BUZZER_FREQ_HZ;
    timerCfg.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timerCfg));

    ledc_channel_config_t channelCfg = {};
    channelCfg.gpio_num = BUZZER_PIN;
    channelCfg.speed_mode = BUZZER_MODE;
    channelCfg.channel = BUZZER_CHANNEL;
    channelCfg.timer_sel = BUZZER_TIMER;
    channelCfg.duty = DUTY_OFF;   // start silent
    channelCfg.hpoint = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&channelCfg));
}

// Hardware control only - no decision logic here.
static void setBuzzer(bool on)
{
    ledc_set_duty(BUZZER_MODE, BUZZER_CHANNEL, on ? DUTY_ON : DUTY_OFF);
    ledc_update_duty(BUZZER_MODE, BUZZER_CHANNEL);
}

void alarmTask(void *pvParameters)
{
    (void)pvParameters;
    SensorData data = {};
    AlarmState lastState = AlarmState::NORMAL;

    for (;;) {
        // INACTIVE: silence the buzzer and stay Blocked on the event group until ACTIVE.
        if ((xEventGroupGetBits(g_systemEvents) & EVENT_ACTIVE) == 0) {
            setBuzzer(false);
            xEventGroupClearBits(g_systemEvents, EVENT_ALARM);
            lastState = AlarmState::NORMAL;
            LOGI(TAG, "Alarm suspended (system INACTIVE)");
            xEventGroupWaitBits(g_systemEvents, EVENT_ACTIVE, pdFALSE, pdTRUE, portMAX_DELAY);
            LOGI(TAG, "Alarm resumed (system ACTIVE)");
        }

        // Blocked (no CPU used) until SensorTask publishes a new reading.
        if (xQueueReceive(g_alarmQueue, &data, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        if ((xEventGroupGetBits(g_systemEvents) & EVENT_ACTIVE) == 0) {
            continue;   // became INACTIVE while waiting -> handled at the top of the loop
        }

        const AlarmState state = evaluateTemperature(data.temperature);   // pure logic
        setBuzzer(state != AlarmState::NORMAL);                             // hardware

        if (state != lastState) {
            if (state != AlarmState::NORMAL) {
                xEventGroupSetBits(g_systemEvents, EVENT_ALARM);
            } else {
                xEventGroupClearBits(g_systemEvents, EVENT_ALARM);
            }
            xTaskNotifyGive(g_displayTaskHandle);   // show/hide "ALARM!" on the OLED
            LOGI(TAG, "%s -> %s (T=%.1f C)", alarmStateName(lastState),
                     alarmStateName(state), data.temperature);
            lastState = state;
        }
    }
}