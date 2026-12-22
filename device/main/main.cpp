#include "platform.h"
#include "core/game.h"
#include "input.hpp"
#include "lcd.hpp"
#include "esp_iris.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
extern "C" {
#include "iris_ota_support.h"
#include "tinyusb.h"
#include "tusb.h"
}

namespace spire {
static bool storageReady = false;
static constexpr size_t maxSave = 3500;
static constexpr char saveNamespace[] = "rainspire";

bool loadSave(void *dst, size_t bytes) {
    if (!storageReady || !dst || !bytes || bytes > maxSave) return false;
    nvs_handle_t h;
    if (nvs_open(saveNamespace, NVS_READONLY, &h) != ESP_OK) return false;
    size_t stored = 0;
    bool loaded = nvs_get_blob(h, "progress", nullptr, &stored) == ESP_OK && stored == bytes &&
                  nvs_get_blob(h, "progress", dst, &stored) == ESP_OK && stored == bytes;
    nvs_close(h);
    return loaded;
}

bool writeSave(const void *src, size_t bytes) {
    if (!storageReady || !src || !bytes || bytes > maxSave) return false;
    nvs_handle_t h;
    if (nvs_open(saveNamespace, NVS_READWRITE, &h) != ESP_OK) return false;
    esp_err_t e = nvs_set_blob(h, "progress", src, bytes);
    if (e == ESP_OK) e = nvs_commit(h);
    nvs_close(h);
    if (e != ESP_OK) ESP_LOGW("save", "%s", esp_err_to_name(e));
    return e == ESP_OK;
}
} // namespace spire

namespace board {
static Display lcd;
static InputTask input;
static constexpr char tag[] = "rainspire";

// The one-shot runs on the timer task, independently of display/flash stalls.
static esp_timer_handle_t motorTimer = nullptr;
static void motorOff(void *) { (void)bsp_motor_set(false); }
static void setupHaptics() {
    esp_timer_create_args_t cfg{};
    cfg.callback = motorOff;
    cfg.name = "rain_motor";
    if (bsp_motor_init() != ESP_OK || bsp_motor_set(false) != ESP_OK ||
        esp_timer_create(&cfg, &motorTimer) != ESP_OK) {
        motorTimer = nullptr;
        ESP_LOGW(tag, "Haptics unavailable");
    }
}
static void vibrate(unsigned ms) {
    if (!motorTimer) return;
    (void)esp_timer_stop(motorTimer);
    if (!ms || ms > 100 || bsp_motor_set(true) != ESP_OK ||
        esp_timer_start_once(motorTimer, ms * 1000ULL) != ESP_OK) motorOff(nullptr);
}

static void sound(void *) {
    // GPIO40 (I2S data in) is also the right slot's B switch. Keep it free.
    i2s_std_config_t cfg{};
    cfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(24000);
    cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
    cfg.gpio_cfg.mclk = BSP_AUDIO_I2S_MCLK;
    cfg.gpio_cfg.bclk = BSP_AUDIO_I2S_SCLK;
    cfg.gpio_cfg.ws = BSP_AUDIO_I2S_LRCLK;
    cfg.gpio_cfg.dout = BSP_AUDIO_I2S_SDOUT;
    cfg.gpio_cfg.din = I2S_GPIO_UNUSED;
    esp_codec_dev_handle_t dev = bsp_audio_init(&cfg) == ESP_OK ? bsp_audio_codec_speaker_init() : nullptr;
    esp_codec_dev_sample_info_t mode{};
    mode.sample_rate = 24000;
    mode.bits_per_sample = 16;
    mode.channel = 2;
    if (dev && esp_codec_dev_open(dev, &mode) == ESP_CODEC_DEV_OK) {
        // Duplicate the one mono mix to both I2S slots for the mono ES8311.
        constexpr int frames = 240;
        int16_t pcm[2 * frames]{};
        if (esp_codec_dev_set_out_vol(dev, 88) == ESP_CODEC_DEV_OK &&
            esp_codec_dev_write(dev, pcm, sizeof pcm) == ESP_CODEC_DEV_OK &&
            esp_codec_dev_set_out_mute(dev, false) == ESP_CODEC_DEV_OK) {
            ESP_LOGI(tag, "ES8311 ready, 24000 Hz, Japanese dialogue");
            for (;;) {
                spire::mix(pcm, frames);
                for (int i = frames - 1; i >= 0; --i) {
                    const auto sample = pcm[i];
                    pcm[2*i] = pcm[2*i + 1] = sample;
                }
                if (esp_codec_dev_write(dev, pcm, sizeof pcm) != ESP_CODEC_DEV_OK) break;
            }
        }
        esp_codec_dev_set_out_mute(dev, true);
        esp_codec_dev_close(dev);
    }
    ESP_LOGW(tag, "Speaker unavailable");
    vTaskDelete(nullptr);
}

static void play() {
    if (bsp_power_init() != ESP_OK || bsp_power_set_vcc_3v3(true) != ESP_OK) return;
    vTaskDelay(pdMS_TO_TICKS(100));
    if (!lcd.start() || !input.start()) return;
    setupHaptics();
    // A shared NVS partition may be full or from another IDF version. Never
    // erase it to recover from an error; the game can run without storage.
    spire::storageReady = nvs_flash_init() == ESP_OK;
    if (!spire::storageReady) ESP_LOGW(tag, "Save partition unavailable");
    spire::init();
    if (xTaskCreatePinnedToCore(sound, "rain_audio", 8192, nullptr, 5, nullptr, 0) != pdPASS)
        ESP_LOGW(tag, "Audio task unavailable");
    bool first = true, accepted = false;
    // Do not accept the new build after a single successful transfer.
    // Exercise both buffers and let expansion discovery settle first.
    const uint32_t started = millis();
    uint32_t retry = started + 3600;
    uint32_t total = 0;
    uint32_t lastReport = millis(), frames = 0;
    int lastPad = -1;
    int64_t drawn = 0, scanned = 0;
    for (;;) {
        const auto controls = input.read();
        const auto begin = esp_timer_get_time();
        bool exit = spire::frame(lcd.page(), millis(), controls);
        if (exit || (spire::game.file.muteHaptics && motorTimer && esp_timer_is_active(motorTimer)))
            vibrate(0);
        else if (spire::game.pulseMs) vibrate(spire::game.pulseMs);
        const auto end = esp_timer_get_time();
        drawn += end - begin;
        if (!lcd.show(first)) return;
        scanned += esp_timer_get_time() - end;
        first = false;
        ++frames;
        ++total;
        if (lastPad != int(controls.pad) || millis() - lastReport >= 5000) {
            const uint32_t elapsed = millis() - lastReport;
            ESP_LOGI(tag, "panel=480x480 touch=%d pad=%d nvs=%d frames=%lu elapsed_ms=%lu",
                     int(input.hasTouch()), int(controls.pad), int(spire::storageReady),
                     (unsigned long)frames, (unsigned long)elapsed);
            ESP_LOGI(tag, "render_us=%ld wait_us=%ld page=%d", long(drawn/frames), long(scanned/frames), int(spire::game.page));
            drawn = scanned = 0;
            lastPad = int(controls.pad);
            frames = 0;
            lastReport = millis();
        }
        if (!accepted && total >= 12 && static_cast<int32_t>(millis() - retry) >= 0 &&
            (input.hasTouch() || controls.pad == Ready || controls.pad == Keyboard)) {
            esp_err_t e = esp_iris_mark_healthy();
            accepted = e == ESP_OK;
            if (!accepted) ESP_LOGW(tag, "Health confirmation: %s", esp_err_to_name(e));
            else ESP_LOGI(tag, "Sustained scanout confirmed and controls ready");
            retry = millis() + 3000;
        }
        if (exit) {
            esp_err_t e = iris_ota_support_enter_recovery();
            if (e == ESP_OK) vTaskDelay(pdMS_TO_TICKS(1000));
            else ESP_LOGE(tag, "Recovery request: %s", esp_err_to_name(e));
        }
        // Retire the previous scan as soon as the next frame is ready.
        // A single RTOS tick keeps the idle task and USB supervision alive.
        vTaskDelay(1);
    }
}
} // namespace board

// A warm boot can leave the Mac waiting for a fresh electrical attach event.
// Retry only while TinyUSB is unconfigured and awake. A live session (even a
// suspended one) is never intentionally disconnected. This survives repeated
// updates, and does not block audio, input, OTA or the frame loop.
static void watchMaintenancePort() {
    unsigned missed = 0, quiet = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        if (!tud_inited() || tud_mounted() || tud_suspended()) {
            missed = quiet = 0;
            continue;
        }
        if (quiet) { --quiet; continue; }
        if (++missed < 4) continue;
        missed = 0;
        if (!tud_mounted() && !tud_suspended() && tud_disconnect()) {
            vTaskDelay(pdMS_TO_TICKS(880));
            tud_connect();
        }
        quiet = 12;
    }
}

extern "C" void app_main() {
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_iris_boot_probe());
    iris_ota_support_start();
    if (xTaskCreatePinnedToCore([](void *) {
            board::play();
            ESP_LOGE("rainspire", "Display or input error; USB maintenance remains active");
            vTaskDelete(nullptr);
        }, "rain_game", 32768, nullptr, 3, nullptr, 1) != pdPASS)
        ESP_LOGE("rainspire", "Could not start game task");
    watchMaintenancePort();
}
