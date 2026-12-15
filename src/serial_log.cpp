#include "serial_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

// Fault experiment 3: set to false to REMOVE the mutex and observe interleaved output.
static constexpr bool USE_SERIAL_MUTEX = true;

static SemaphoreHandle_t s_serialMutex = nullptr;

void serial_log_init(void)
{
    s_serialMutex = xSemaphoreCreateRecursiveMutex();
    configASSERT(s_serialMutex != nullptr);
}

void serial_lock(void)
{
    // Before serial_log_init() (very early logs) there is no mutex yet -> print unprotected.
    if (USE_SERIAL_MUTEX && s_serialMutex != nullptr) {
        xSemaphoreTakeRecursive(s_serialMutex, portMAX_DELAY);
    }
}

void serial_unlock(void)
{
    if (USE_SERIAL_MUTEX && s_serialMutex != nullptr) {
        xSemaphoreGiveRecursive(s_serialMutex);
    }
}   