#include "serial_log.h"
#include "sensors.h"

#include "dht22.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rtos_objects.h"

static const char *TAG = "SensorTask";

static constexpr gpio_num_t DHT22_PIN = GPIO_NUM_4;
static constexpr adc_channel_t LDR_CHANNEL = ADC_CHANNEL_6;   // GPIO34 = ADC1 channel 6
static constexpr int ADC_MAX = 4095;                          // 12-bit ADC
static constexpr TickType_t SENSOR_PERIOD = pdMS_TO_TICKS(2000);

static adc_oneshot_unit_handle_t s_adc = nullptr;

void sensors_init(void)
{
    adc_oneshot_unit_init_cfg_t unitCfg = {};
    unitCfg.unit_id = ADC_UNIT_1;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unitCfg, &s_adc));

    adc_oneshot_chan_cfg_t chanCfg = {};
    chanCfg.atten = ADC_ATTEN_DB_12;      // input range ~0..3.3 V
    chanCfg.bitwidth = ADC_BITWIDTH_12;   // raw values 0..4095
    ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc, LDR_CHANNEL, &chanCfg));
}

int sensors_rawToLightPercent(int raw)
{
    if (raw < 0) {
        raw = 0;
    }
    if (raw > ADC_MAX) {
        raw = ADC_MAX;
    }
    // The LDR module outputs a LOWER voltage in BRIGHTER light,
    // so the value is inverted: raw 0 -> 100 %, raw 4095 -> 0 %.
    return 100 - (raw * 100) / ADC_MAX;
}

void sensorTask(void *pvParameters)
{
    (void)pvParameters;

    SensorData data = {};
    vTaskDelay(pdMS_TO_TICKS(1000));   // DHT22 needs ~1 s after power-up

    // vTaskDelayUntil() needs a reference time; it then wakes the task at
    // lastWakeTime + period, + 2*period, ... (fixed absolute times, no drift).
    TickType_t lastWakeTime = xTaskGetTickCount();

    for (;;) {
        float temperature = 0.0f;
        float humidity = 0.0f;
        const esp_err_t err = dht22_read(DHT22_PIN, &temperature, &humidity);
        if (err == ESP_OK) {
            data.temperature = temperature;
            data.humidity = humidity;
        } else {
            LOGW(TAG, "DHT22 read failed: %s (keeping last values)",
                     esp_err_to_name(err));
        }

        int raw = 0;
        if (adc_oneshot_read(s_adc, LDR_CHANNEL, &raw) == ESP_OK) {
            data.lightLevel = sensors_rawToLightPercent(raw);
        }

        LOGI(TAG, "T=%.2f C  H=%.2f %%  Light=%d %% (raw=%d)  tick=%lu",
                 data.temperature, data.humidity, data.lightLevel, raw,
                 (unsigned long)xTaskGetTickCount());

        // Publish the newest reading to each consumer (never blocks).
               xQueueOverwrite(g_displayQueue, &data);
        xQueueOverwrite(g_alarmQueue, &data);
        if (g_displayTaskHandle != nullptr) {
            xTaskNotifyGive(g_displayTaskHandle);   // tell DisplayTask new data is ready
        }

        // Blocked until exactly SENSOR_PERIOD after the previous wake time.
        vTaskDelayUntil(&lastWakeTime, SENSOR_PERIOD);
    }
}