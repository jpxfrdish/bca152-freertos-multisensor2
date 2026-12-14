#pragma once

// Configures the buzzer PWM output. Call once from app_main().
void alarm_init(void);

// FreeRTOS task: evaluates each new reading and controls the buzzer.
void alarmTask(void *pvParameters);