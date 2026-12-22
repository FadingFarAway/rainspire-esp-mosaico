#pragma once
#include "pad.hpp"
#include "bsp/esp_mosaico.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace board {
inline uint32_t millis() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

class InputTask {
    PadReader controller;
    esp_lcd_touch_handle_t screen = nullptr;
    int x = -1, y = -1;
    uint32_t lastReport = 0;
    bool ai = false;
    Debounce side{};
    Samples buffer;
    portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

    void touch(uint32_t now) {
        if (!screen) return;
        esp_lcd_touch_point_data_t points[2]{};
        uint8_t count = 0;
        auto result = esp_lcd_touch_read_data(screen);
        if (result == ESP_OK) result = esp_lcd_touch_get_data(screen, points, &count, 2);
        if (result == ESP_OK) {
            lastReport = now;
            if (count == 1 && points[0].x < BSP_LCD_H_RES && points[0].y < BSP_LCD_V_RES) {
                x = points[0].x;
                y = points[0].y;
            } else x = y = -1;
        } else if (now - lastReport > 140) {
            // ESP_ERR_NOT_FINISHED is an empty poll, not a release.
            x = y = -1;
        }
    }

    void run() {
        mosaico_module_mgr_config_t cfg = MOSAICO_MODULE_MGR_DEFAULT_CONFIG();
        cfg.scan_period_ms = 90;
        bool scan = false;
        uint32_t retry = 0;
        TickType_t tick = xTaskGetTickCount();
        for (;;) {
            uint32_t now = millis();
            touch(now);
            Input fresh{0, x, y, Missing};
            if (!scan && static_cast<int32_t>(now - retry) >= 0) {
                scan = mosaico_module_mgr_init(&cfg) == ESP_OK;
                if (!scan) ESP_LOGW("pad", "Controller discovery unavailable");
                retry = now + 3000;
            }
            if (scan) controller.poll(fresh, now);
            if (ai && side.read(gpio_get_level(BSP_BUTTON_AI_GPIO) == BSP_BUTTON_ACTIVE_LEVEL))
                fresh.held |= Menu;
            portENTER_CRITICAL(&lock);
            buffer.push(fresh);
            portEXIT_CRITICAL(&lock);
            if (xTaskGetTickCount() - tick > pdMS_TO_TICKS(16)) tick = xTaskGetTickCount();
            vTaskDelayUntil(&tick, pdMS_TO_TICKS(8));
        }
    }

public:
    bool start() {
        gpio_config_t key{};
        key.mode = GPIO_MODE_INPUT;
        key.pin_bit_mask = 1ULL << BSP_BUTTON_AI_GPIO;
        key.pull_up_en = GPIO_PULLUP_ENABLE;
        ai = gpio_config(&key) == ESP_OK;
        if (bsp_touch_new(BSP_LCD_ROTATION_DEFAULT, &screen) != ESP_OK) screen = nullptr;
        return xTaskCreatePinnedToCore([](void *p) { static_cast<InputTask *>(p)->run(); },
            "rain_input", 6144, this, 6, nullptr, 0) == pdPASS;
    }
    bool hasTouch() const { return screen != nullptr; }
    Input read() {
        portENTER_CRITICAL(&lock);
        Input next = buffer.pop();
        portEXIT_CRITICAL(&lock);
        return next;
    }
};
} // namespace board
