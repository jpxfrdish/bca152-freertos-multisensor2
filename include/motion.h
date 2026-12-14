#pragma once

// Configures the PIR input pin. Call once from app_main().
void motion_init(void);

// FreeRTOS task: polls the PIR and publishes EVENT_MOTION.
void motionTask(void *pvParameters);