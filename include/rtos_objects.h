#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

// Mailbox (length 1, xQueueOverwrite): latest SensorData for DisplayTask (read with xQueuePeek).
extern QueueHandle_t g_displayQueue;

// Latest SensorData for AlarmTask (length 1, xQueueOverwrite, read with xQueueReceive).
extern QueueHandle_t g_alarmQueue;

// Mailbox (length 1): currently selected DisplayMode, written by InputTask.
extern QueueHandle_t g_modeQueue;

// Encoder steps from the GPIO interrupt to InputTask (+1 = CW, -1 = CCW).
extern QueueHandle_t g_encoderQueue;

// DisplayTask handle: other tasks send it a notification when it must redraw.
extern TaskHandle_t g_displayTaskHandle;

// Creates all shared FreeRTOS objects. Call once in app_main() before creating tasks.
void rtos_objects_create(void);