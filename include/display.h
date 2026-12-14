#pragma once

// Initializes the I2C bus and the SSD1306 OLED. Call once from app_main().
void display_init(void);

// FreeRTOS task: the ONLY task allowed to draw on the OLED.
void displayTask(void *pvParameters);