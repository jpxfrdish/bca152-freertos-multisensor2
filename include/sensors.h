#pragma once

#include <stdbool.h>

// One complete measurement, passed between tasks.
struct SensorData {
    float temperature;    // degrees Celsius (DHT22)
    float humidity;       // % relative humidity (DHT22)
    int lightLevel;       // 0..100 % relative brightness (NOT calibrated lux)
    bool motionDetected;  // filled in later by the motion subsystem
};

// Sets up the ADC used by the LDR. Call once before starting sensorTask.
void sensors_init(void);

// Pure conversion: 12-bit ADC raw value (0..4095) -> brightness 0..100 %.
int sensors_rawToLightPercent(int raw);

// FreeRTOS task: periodically reads the DHT22 and the LDR.
void sensorTask(void *pvParameters);
