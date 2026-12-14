#pragma once

// FreeRTOS task: centralizes ACTIVE/INACTIVE management and publishes EVENT_ACTIVE.
void stateTask(void *pvParameters);