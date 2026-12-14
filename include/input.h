#pragma once

// Configures the encoder GPIOs and attaches the CLK interrupt.
void input_init(void);

// FreeRTOS task: turns encoder steps into page changes.
void inputTask(void *pvParameters);