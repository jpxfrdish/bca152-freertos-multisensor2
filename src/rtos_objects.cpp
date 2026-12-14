#include "rtos_objects.h"

#include "sensors.h"

QueueHandle_t g_displayQueue = nullptr;
QueueHandle_t g_alarmQueue = nullptr;

void rtos_objects_create(void)
{
    // A queue copies the whole SensorData struct (by value), so producer and
    // consumer never share the same memory -> no race condition on the data.
    g_displayQueue = xQueueCreate(1, sizeof(SensorData));
    g_alarmQueue = xQueueCreate(1, sizeof(SensorData));

    configASSERT(g_displayQueue != nullptr);
    configASSERT(g_alarmQueue != nullptr);
}