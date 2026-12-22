#pragma once
#include "controls.hpp"
#include "mosaico_module_joystick.h"
#include "mosaico_module_interact.h"
#include "mosaico_module_key_array.h"
#include <cstring>
#ifdef ESP_PLATFORM
#include "esp_log.h"
#endif

namespace board {
class PadReader {
    mosaico_joystick_handle_t joy = nullptr;
    mosaico_key_array_handle_t keypad = nullptr;
    mosaico_interact_handle_t panel = nullptr;
    Connection active{};
    Stick stick{};
    Debounce buttons{};
    bool online = false;
    uint32_t nextScan = 0;

    Connection discover() {
        Connection best;
        for (int side = 0; side < MOSAICO_MODULE_MGR_SLOT_COUNT; ++side) {
            mosaico_module_mgr_info_t slot{};
            if (mosaico_module_mgr_get_info(static_cast<mosaico_module_mgr_slot_t>(side), &slot) != ESP_OK ||
                slot.presence != MOSAICO_MODULE_PRESENCE_PRESENT ||
                slot.descriptor_state != MOSAICO_MODULE_DESCRIPTOR_VALID) continue;
            auto &ee = slot.eeprom;
            Controller kind;
            switch (ee.board_type) {
                case MOSAICO_BOARD_TYPE_HANDLE: kind = Controller::stick; break;
                case MOSAICO_BOARD_TYPE_KEY_ARRAY: kind = Controller::keys; break;
                case MOSAICO_BOARD_TYPE_INTERACT: kind = Controller::interact; break;
                default: continue;
            }
            best.offer(kind, side, ee.serial_number,
                       {ee.board_name, strnlen(ee.board_name, sizeof ee.board_name)});
        }
        return best;
    }

    bool close() {
        online = false;
        buttons = {};
        stick = {};
        // A failed release leaves the lease and its handle live. Retry it
        // before claiming another ADC or any pins on a newly inserted board.
        if (joy && mosaico_joystick_del(joy) != ESP_OK) return false;
        joy = nullptr;
        if (keypad && mosaico_key_array_close(keypad) != ESP_OK) return false;
        keypad = nullptr;
        if (panel && mosaico_interact_close(panel) != ESP_OK) return false;
        panel = nullptr;
        active = {};
        return true;
    }

    esp_err_t open(Connection desired) {
        auto side = static_cast<mosaico_module_mgr_slot_t>(desired.slot);
        switch (desired.type) {
            case Controller::stick: {
                mosaico_joystick_config_t c = MOSAICO_JOYSTICK_DEFAULT_CONFIG();
                c.slot = side;
                c.discovery_timeout_ms = 20;
                c.circle_ms = 4000;
                c.center_ms = 700;
                c.center_max_ms = 3000;
                c.min_span_finish = 140;
                return mosaico_joystick_new(&c, &joy);
            }
            case Controller::keys: {
                mosaico_key_array_config_t c = MOSAICO_KEY_ARRAY_DEFAULT_CONFIG();
                c.slot = side;
                c.discovery_timeout_ms = 20;
                if (desired.small) c.variant = MOSAICO_KEY_ARRAY_VARIANT_3X3;
                return mosaico_key_array_open(&c, &keypad);
            }
            case Controller::interact: {
                mosaico_interact_config_t c = MOSAICO_INTERACT_DEFAULT_CONFIG();
                c.slot = side;
                c.discovery_timeout_ms = 20;
                c.led_brightness = 0;
                return mosaico_interact_open(&c, &panel);
            }
            default: return ESP_ERR_NOT_FOUND;
        }
    }

    void refresh(uint32_t now) {
        if (static_cast<int32_t>(now - nextScan) < 0) return;
        nextScan = now + 100;
        Connection next = discover();
        if (online && active == next) return;
        if (!close() || next.type == Controller::none) return;
        esp_err_t result = open(next);
        if (result != ESP_OK) {
            close();
            nextScan = now + 1500;
#ifdef ESP_PLATFORM
            ESP_LOGW("pad", "Open failed: %s", esp_err_to_name(result));
#endif
            return;
        }
        active = next;
        online = true;
    }

    bool sample(Input &in) {
        unsigned held = 0;
        if (joy) {
            mosaico_joystick_data_t j{};
            if (mosaico_joystick_read(joy, &j) != ESP_OK) return false;
            if (j.state == MOSAICO_JOYSTICK_CAL_CIRCLE) in.pad = Circle;
            else if (j.state == MOSAICO_JOYSTICK_CAL_CENTER) in.pad = Center;
            else {
                // Ignore uncalibrated ADC jitter and a stick held against
                // a stop during centering. The driver can time out to READY
                // even if no meaningful movement was measured.
                const auto &c = j.calibration;
                if (c.max_x - c.center_x < 50 || c.center_x - c.min_x < 50 ||
                    c.max_y - c.center_y < 50 || c.center_y - c.min_y < 50) {
                    if (mosaico_joystick_recalibrate(joy) != ESP_OK) return false;
                    stick = {};
                    in.pad = Circle;
                } else {
                    held = stick.read(j.x, j.y, j.buttons);
                    in.pad = stick.armed ? Ready : Center;
                }
            }
        } else if (keypad) {
            mosaico_key_array_state_t keys{};
            if (mosaico_key_array_scan(keypad, &keys) != ESP_OK) return false;
            in.pad = Keyboard;
            held = matrix(keys.keys);
        } else if (panel) {
            mosaico_interact_inputs_t pair{};
            if (mosaico_interact_read_inputs(panel, &pair) != ESP_OK) return false;
            in.pad = Panel;
            if (pair.left_pressed) held |= Back;
            if (pair.right_pressed) held |= OK;
        }
        in.held = buttons.read(held);
        return true;
    }

public:
    void poll(Input &in, uint32_t now) {
        refresh(now);
        if (online && !sample(in)) {
            close();
            nextScan = now + 250;
        }
    }
};

} // namespace board
