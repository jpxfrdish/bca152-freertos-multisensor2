#include "rtos_objects.h"

#include <stdint.h>

#include "display_mode.h"
#include "sensors.h"

EventGroupHandle_t g_systemEvents = nullptr;
QueueHandle_t g_displayQueue = nullptr;
QueueHandle_t g_alarmQueue = nullptr;
QueueHandle_t g_modeQueue = nullptr;
QueueHandle_t g_encoderQueue = nullptr;
TaskHandle_t g_displayTaskHandle = nullptr;

void rtos_objects_create(void)
{
    g_systemEvents = xEventGroupCreate();

    // Queues copy data by value, so producer and consumer never share memory.
    g_displayQueue = xQueueCreate(1, sizeof(SensorData));
    g_alarmQueue = xQueueCreate(1, sizeof(SensorData));
    g_modeQueue = xQueueCreate(1, sizeof(DisplayMode));
    g_encoderQueue = xQueueCreate(16, sizeof(int8_t));   // buffers fast rotation

    configASSERT(g_systemEvents != nullptr);
    configASSERT(g_displayQueue != nullptr);
    configASSERT(g_alarmQueue != nullptr);
    configASSERT(g_modeQueue != nullptr);
    configASSERT(g_encoderQueue != nullptr);

    xEventGroupSetBits(g_systemEvents, EVENT_ACTIVE);   // system starts ACTIVE

    const DisplayMode initialMode = DisplayMode::TEMPERATURE;
    xQueueOverwrite(g_modeQueue, &initialMode);
}