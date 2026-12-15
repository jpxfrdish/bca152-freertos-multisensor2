#include "serial_log.h"
#include "display.h"
#include "display_mode.h"

#include <stdio.h>
#include <string.h>

#include "driver/i2c_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "rtos_objects.h"
#include "sensors.h"

static const char *TAG = "DisplayTask";

static constexpr gpio_num_t OLED_SDA = GPIO_NUM_21;
static constexpr gpio_num_t OLED_SCL = GPIO_NUM_22;
static constexpr uint8_t OLED_ADDR = 0x3C;
static constexpr int OLED_W = 128;
static constexpr int OLED_H = 64;

static esp_lcd_panel_handle_t s_panel = nullptr;

// Framebuffer in SSD1306 "page" format: byte = 8 vertical pixels.
static uint8_t s_fb[OLED_W * OLED_H / 8];

// Classic 5x7 font for ASCII 0x20 (' ') .. 0x5A ('Z'). Each byte = one column,
// bit 0 = top pixel. Lowercase letters are drawn as uppercase.
static const uint8_t FONT5X7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // ' '
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // !
    {0x00, 0x07, 0x00, 0x07, 0x00}, // "
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // #
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // $
    {0x23, 0x13, 0x08, 0x64, 0x62}, // %
    {0x36, 0x49, 0x56, 0x20, 0x50}, // &
    {0x00, 0x08, 0x07, 0x03, 0x00}, // '
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // (
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // )
    {0x2A, 0x1C, 0x7F, 0x1C, 0x2A}, // *
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // +
    {0x00, 0x80, 0x70, 0x30, 0x00}, // ,
    {0x08, 0x08, 0x08, 0x08, 0x08}, // -
    {0x00, 0x00, 0x60, 0x60, 0x00}, // .
    {0x20, 0x10, 0x08, 0x04, 0x02}, // /
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x72, 0x49, 0x49, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x49, 0x4D, 0x33}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x31}, // 6
    {0x41, 0x21, 0x11, 0x09, 0x07}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x46, 0x49, 0x49, 0x29, 0x1E}, // 9
    {0x00, 0x00, 0x14, 0x00, 0x00}, // :
    {0x00, 0x40, 0x34, 0x00, 0x00}, // ;
    {0x00, 0x08, 0x14, 0x22, 0x41}, // <
    {0x14, 0x14, 0x14, 0x14, 0x14}, // =
    {0x00, 0x41, 0x22, 0x14, 0x08}, // >
    {0x02, 0x01, 0x59, 0x09, 0x06}, // ?
    {0x3E, 0x41, 0x5D, 0x59, 0x4E}, // @
    {0x7C, 0x12, 0x11, 0x12, 0x7C}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
    {0x7F, 0x41, 0x41, 0x41, 0x3E}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
    {0x3E, 0x41, 0x41, 0x51, 0x73}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x7F, 0x02, 0x1C, 0x02, 0x7F}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x26, 0x49, 0x49, 0x49, 0x32}, // S
    {0x03, 0x01, 0x7F, 0x01, 0x03}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63}, // X
    {0x03, 0x04, 0x78, 0x04, 0x03}, // Y
    {0x61, 0x59, 0x49, 0x4D, 0x43}, // Z
};

static void fbClear(void)
{
    memset(s_fb, 0, sizeof(s_fb));
}

static void fbSetPixel(int x, int y)
{
    if (x < 0 || x >= OLED_W || y < 0 || y >= OLED_H) {
        return;
    }
    s_fb[(y / 8) * OLED_W + x] |= (uint8_t)(1u << (y % 8));
}

// Draws one character; scale 1 = 5x7 pixels, scale 2 = 10x14 pixels.
static void drawChar(int x, int y, char c, int scale)
{
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }
    if (c < 0x20 || c > 0x5A) {
        c = '?';
    }
    const uint8_t *glyph = FONT5X7[c - 0x20];
    for (int col = 0; col < 5; col++) {
        for (int row = 0; row < 7; row++) {
            if (glyph[col] & (1u << row)) {
                for (int dx = 0; dx < scale; dx++) {
                    for (int dy = 0; dy < scale; dy++) {
                        fbSetPixel(x + col * scale + dx, y + row * scale + dy);
                    }
                }
            }
        }
    }
}

static void drawText(int x, int y, const char *text, int scale)
{
    while (*text != '\0') {
        drawChar(x, y, *text, scale);
        x += 6 * scale;   // 5 pixels + 1 pixel spacing
        text++;
    }
}

static void fbFlush(void)
{
    esp_lcd_panel_draw_bitmap(s_panel, 0, 0, OLED_W, OLED_H, s_fb);
}

void display_init(void)
{
    // 1. I2C master bus on GPIO21 (SDA) / GPIO22 (SCL)
    i2c_master_bus_config_t busCfg = {};
    busCfg.i2c_port = I2C_NUM_0;
    busCfg.sda_io_num = OLED_SDA;
    busCfg.scl_io_num = OLED_SCL;
    busCfg.clk_source = I2C_CLK_SRC_DEFAULT;
    busCfg.glitch_ignore_cnt = 7;
    busCfg.flags.enable_internal_pullup = true;
    i2c_master_bus_handle_t bus = nullptr;
    ESP_ERROR_CHECK(i2c_new_master_bus(&busCfg, &bus));

    // 2. Panel IO: how commands/data are sent over I2C to the SSD1306
    esp_lcd_panel_io_i2c_config_t ioCfg = {};
    ioCfg.dev_addr = OLED_ADDR;
    ioCfg.scl_speed_hz = 400000;
    ioCfg.control_phase_bytes = 1;
    ioCfg.dc_bit_offset = 6;
    ioCfg.lcd_cmd_bits = 8;
    ioCfg.lcd_param_bits = 8;
    esp_lcd_panel_io_handle_t io = nullptr;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(bus, &ioCfg, &io));

    // 3. The SSD1306 panel itself (128x64, 1 bit per pixel)
    esp_lcd_panel_ssd1306_config_t ssdCfg = {};
    ssdCfg.height = OLED_H;
    esp_lcd_panel_dev_config_t panelCfg = {};
    panelCfg.reset_gpio_num = GPIO_NUM_NC;   // no reset pin connected
    panelCfg.bits_per_pixel = 1;
    panelCfg.vendor_config = &ssdCfg;
    ESP_ERROR_CHECK(esp_lcd_new_panel_ssd1306(io, &panelCfg, &s_panel));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(s_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(s_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(s_panel, true));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(s_panel, true, true));   // rotate 180 degrees

    fbClear();
    drawText(0, 0, "ROOM MONITOR", 1);
    drawText(0, 24, "Waiting for data", 1);
    fbFlush();
    LOGI(TAG, "OLED initialized");
}

static bool s_displayOn = true;

// Turns the OLED panel on/off only when the requested state changes.
static void setDisplayPower(bool on)
{
    if (on != s_displayOn) {
        esp_lcd_panel_disp_on_off(s_panel, on);
        s_displayOn = on;
    }
}

static void render(const SensorData &data, DisplayMode mode, bool haveData, bool alarmActive)
{
    char value[20];
    if (!haveData && mode != DisplayMode::MOTION) {
        snprintf(value, sizeof(value), "--");
    } else {
        switch (mode) {
        case DisplayMode::TEMPERATURE:
            snprintf(value, sizeof(value), "%.1f C", data.temperature);
            break;
        case DisplayMode::HUMIDITY:
            snprintf(value, sizeof(value), "%.1f %%", data.humidity);
            break;
        case DisplayMode::LIGHT:
            snprintf(value, sizeof(value), "%d %%", data.lightLevel);
            break;
        case DisplayMode::MOTION:
        default:
            snprintf(value, sizeof(value), "%s", data.motionDetected ? "YES" : "NO");
            break;
        }
    }

    char page[16];   // large enough for any int value (compiler-proven safe)
    snprintf(page, sizeof(page), "%d/4", static_cast<int>(mode) + 1);

    fbClear();
    drawText(0, 0, alarmActive ? "ALARM!" : "ROOM MONITOR", 1);
    drawText(110, 0, page, 1);
    drawText(0, 20, displayModeName(mode), 1);
    drawText(0, 36, value, 2);
    fbFlush();
}

void displayTask(void *pvParameters)
{
    (void)pvParameters;
    SensorData data = {};
    DisplayMode mode = DisplayMode::TEMPERATURE;
    bool haveData = false;

    for (;;) {
        // Blocked until another task notifies: new data, new page, motion, alarm or state change.
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        const EventBits_t bits = xEventGroupGetBits(g_systemEvents);
        if ((bits & EVENT_ACTIVE) == 0) {
            setDisplayPower(false);   // INACTIVE: OLED off, skip all drawing work
            continue;
        }
        setDisplayPower(true);

        // Peek = read the latest value WITHOUT removing it from the mailbox.
        if (xQueuePeek(g_displayQueue, &data, 0) == pdTRUE) {
            haveData = true;
        }
        xQueuePeek(g_modeQueue, &mode, 0);
        data.motionDetected = (bits & EVENT_MOTION) != 0;   // live PIR state

        render(data, mode, haveData, (bits & EVENT_ALARM) != 0);
    }
}
