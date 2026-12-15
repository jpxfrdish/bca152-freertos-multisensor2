#include "alarm.h"
#include "display.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "input.h"
#include "motion.h"
#include "report.h"
#include "rtos_objects.h"
#include "sensors.h"
#include "serial_log.h"
#include "system_state.h"

static const char *TAG = "main";

extern "C" void app_main(void)
{
    serial_log_init();   // first: every later log line is mutex-protected

    LOGI(TAG, "BCA152 FreeRTOS Multisensor");
    LOGI(TAG, "System starting...");

    // 1. Hardware initialization
    sensors_init();
    display_init();
    input_init();
    alarm_init();
    motion_init();

    // 2. FreeRTOS object creation
    rtos_objects_create();

    // 3. Task creation (DisplayTask first, so its handle exists before others notify it)
    xTaskCreate(displayTask, "DisplayTask", 4096, NULL, 1, &g_displayTaskHandle);
    xTaskCreate(reportTask, "ReportTask", 3072, NULL, 1, NULL);
    xTaskCreate(sensorTask, "SensorTask", 4096, NULL, 2, NULL);
    xTaskCreate(alarmTask, "AlarmTask", 3072, NULL, 2, NULL);
    xTaskCreate(stateTask, "StateTask", 3072, NULL, 2, NULL);
    xTaskCreate(motionTask, "MotionTask", 3072, NULL, 3, NULL);
    xTaskCreate(inputTask, "InputTask", 3072, NULL, 3, NULL);
}