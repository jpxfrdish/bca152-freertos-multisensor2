#pragma once

#include "esp_log.h"

// Shared resource: the serial console (UART0), written by several tasks.
// A FreeRTOS RECURSIVE mutex serializes access, so a multi-line report is
// never split by another task's output. Recursive = the same task may take it
// again (LOGI inside a locked report block) without deadlocking.

void serial_log_init(void);   // creates the mutex - call first in app_main()
void serial_lock(void);       // take the mutex (Blocked until it is free)
void serial_unlock(void);     // give the mutex back

// Mutex-protected logging wrappers - use these instead of ESP_LOGx.
#define LOGI(tag, fmt, ...) do { serial_lock(); ESP_LOGI(tag, fmt, ##__VA_ARGS__); serial_unlock(); } while (0)
#define LOGW(tag, fmt, ...) do { serial_lock(); ESP_LOGW(tag, fmt, ##__VA_ARGS__); serial_unlock(); } while (0)
#define LOGE(tag, fmt, ...) do { serial_lock(); ESP_LOGE(tag, fmt, ##__VA_ARGS__); serial_unlock(); } while (0)