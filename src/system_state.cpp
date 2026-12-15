#include "serial_log.h"
#include "system_state.h"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "rtos_objects.h"
#include "state_logic.h"

static const char *TAG = "StateTask";

static constexpr TickType_t STATE_PERIOD = pdMS_TO_TICKS(100);

void stateTask(void *pvParameters)
{
    (void)pvParameters;
    SystemState state = SystemState::ACTIVE;   // start ACTIVE (EVENT_ACTIVE set at creation)
    TickType_t lastMotionTick = xTaskGetTickCount();
    TickType_t lastWakeTime = lastMotionTick;

    for (;;) {
        const bool motion = (xEventGroupGetBits(g_systemEvents) & EVENT_MOTION) != 0;
        const TickType_t now = xTaskGetTickCount();
        if (motion) {
            lastMotionTick = now;
        }
        // Unsigned subtraction stays correct even when the tick counter wraps around.
        const uint32_t msSinceMotion = (uint32_t)((now - lastMotionTick) * portTICK_PERIOD_MS);

        const SystemState next =
            evaluateSystemState(state, motion, msSinceMotion, INACTIVITY_TIMEOUT_MS);   // pure logic

        if (next != state) {
            if (next == SystemState::ACTIVE) {
                xEventGroupSetBits(g_systemEvents, EVENT_ACTIVE);
            } else {
                xEventGroupClearBits(g_systemEvents, EVENT_ACTIVE);
            }
            xTaskNotifyGive(g_displayTaskHandle);   // switch the OLED on/off now
            LOGI(TAG, "%s -> %s", systemStateName(state), systemStateName(next));
            state = next;
        }

        vTaskDelayUntil(&lastWakeTime, STATE_PERIOD);
    }
}