#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// Latest SensorData for DisplayTask (length 1, written with xQueueOverwrite).
extern QueueHandle_t g_displayQueue;

// Latest SensorData for AlarmTask (length 1, written with xQueueOverwrite).
extern QueueHandle_t g_alarmQueue;

// Creates all shared FreeRTOS objects. Call once in app_main() before creating tasks.
void rtos_objects_create(void);