// Exercise the real controller selection and mapping with the BSP's own
// public structs. These functions replace only the I/O boundary.
#include "pad.hpp"
#include "pixels.hpp"
#include <cassert>
#include <cstdio>
using namespace board;

struct mosaico_joystick_t {} joy;
struct mosaico_key_array_t {} matrixPad;
struct mosaico_interact_t {} interact;
mosaico_module_mgr_info_t slots[2];
mosaico_joystick_data_t motion{};
mosaico_interact_inputs_t pair{};
mosaico_key_array_state_t grid{};
mosaico_key_array_variant_t variant;
int opened = 0, recalibrated = 0, side = -1;
bool fault = false;

esp_err_t mosaico_module_mgr_get_info(mosaico_module_mgr_slot_t s, mosaico_module_mgr_info_t *out) {
    *out = slots[s];
    return ESP_OK;
}
esp_err_t mosaico_joystick_new(const mosaico_joystick_config_t *c, mosaico_joystick_handle_t *out) {
    assert(!opened++); side = c->slot; *out = &joy; return ESP_OK;
}
esp_err_t mosaico_joystick_read(mosaico_joystick_handle_t, mosaico_joystick_data_t *out) {
    *out = motion; return fault ? ESP_ERR_NOT_FOUND : ESP_OK;
}
esp_err_t mosaico_joystick_recalibrate(mosaico_joystick_handle_t) {
    ++recalibrated; return ESP_OK;
}
esp_err_t mosaico_joystick_del(mosaico_joystick_handle_t) {
    assert(--opened == 0); return ESP_OK;
}
esp_err_t mosaico_interact_open(const mosaico_interact_config_t *c, mosaico_interact_handle_t *out) {
    assert(!opened++); side = c->slot; *out = &interact; return ESP_OK;
}
esp_err_t mosaico_interact_read_inputs(mosaico_interact_handle_t, mosaico_interact_inputs_t *out) {
    *out = pair; return ESP_OK;
}
esp_err_t mosaico_interact_close(mosaico_interact_handle_t) {
    assert(--opened == 0); return ESP_OK;
}
esp_err_t mosaico_key_array_open(const mosaico_key_array_config_t *c, mosaico_key_array_handle_t *out) {
    assert(!opened++); side = c->slot; variant = c->variant; *out = &matrixPad; return ESP_OK;
}
esp_err_t mosaico_key_array_scan(mosaico_key_array_handle_t, mosaico_key_array_state_t *out) {
    *out = grid; return ESP_OK;
}
esp_err_t mosaico_key_array_close(mosaico_key_array_handle_t) {
    assert(--opened == 0); return ESP_OK;
}

void attach(int s, int type, const char *name = "") {
    auto &d = slots[s];
    d = {};
    d.presence = MOSAICO_MODULE_PRESENCE_PRESENT;
    d.descriptor_state = MOSAICO_MODULE_DESCRIPTOR_VALID;
    d.eeprom.board_type = type;
    std::snprintf(d.eeprom.board_name, sizeof d.eeprom.board_name, "%s", name);
}

void controllers() {
    PadReader reader;
    uint32_t now = 0;
    auto poll = [&](Pad expected, unsigned bits = 0) {
        Input s{};
        reader.poll(s, now);
        if (s.pad != expected || s.held != bits)
            std::fprintf(stderr, "At %u ms: got pad %i held %u, expected %i %u\n", now, s.pad, s.held, expected, bits);
        assert(s.pad == expected && s.held == bits);
        now += 100;
    };
    auto press = [&](Pad pad, unsigned bit) { poll(pad); poll(pad, bit); };
    auto release = [&](Pad pad, unsigned bit) { poll(pad, bit); poll(pad); };
    poll(Missing);
    attach(0, 0x04);
    slots[0].descriptor_state = MOSAICO_MODULE_DESCRIPTOR_INVALID;
    attach(1, 0x77);
    poll(Missing);
    assert(opened == 0);
    attach(0, 0x16);
    poll(Panel);
    pair.left_pressed = true; press(Panel, Back);
    pair.left_pressed = false; release(Panel, Back);
    pair.right_pressed = true; press(Panel, OK);
    attach(1, 0x20);
    poll(Keyboard);
    assert(variant == MOSAICO_KEY_ARRAY_VARIANT_4X4_RGB && side == 1);
    const unsigned mapping[4][4] = {
        {Undo, Up, Menu, Menu}, {Left, OK, Right, OK},
        {Back, Down, OK, Back}, {Undo, Back, OK, Menu}
    };
    for (int row = 0; row < 4; ++row) for (int col = 0; col < 4; ++col) {
        grid.keys[row][col] = true; press(Keyboard, mapping[row][col]);
        grid.keys[row][col] = false; release(Keyboard, mapping[row][col]);
    }
    attach(0, 0x20, "Keyboard 3x3");
    poll(Keyboard);
    assert(variant == MOSAICO_KEY_ARRAY_VARIANT_3X3 && side == 0);
    grid.keys[1][1] = true; press(Keyboard, OK);
    grid = {}; release(Keyboard, OK);
    attach(1, 0x04);
    motion.buttons[1] = true;
    poll(Circle);
    assert(side == 1);
    motion.state = MOSAICO_JOYSTICK_CAL_CENTER;
    poll(Center);
    motion.state = MOSAICO_JOYSTICK_READY;
    poll(Circle);
    assert(recalibrated == 1);
    motion.calibration = {0, 2048, 1024, 0, 2048, 1024};
    poll(Center); poll(Center); // calibration button still down
    motion.buttons[1] = false;
    poll(Ready);
    const unsigned actions[] = {OK, OK, Back, Undo, Menu};
    for (int i = 0; i < 5; ++i) {
        motion.buttons[i] = true; press(Ready, actions[i]);
        motion.buttons[i] = false; release(Ready, actions[i]);
    }
    motion.x = -.25f; poll(Ready); poll(Ready);
    motion.x = -.58f; press(Ready, Left);
    motion.x = -.35f; poll(Ready, Left); poll(Ready, Left);
    motion.x = -.70f; motion.y = .70f; poll(Ready, Left); poll(Ready, Left);
    motion.x = 0; poll(Ready, Left); poll(Ready, Up);
    motion.y = 0; release(Ready, Up);
    motion.y = -.75f; press(Ready, Down);
    motion.y = 0; release(Ready, Down);
    motion.x = .65f; press(Ready, Right);
    fault = true;
    poll(Missing);
    assert(!opened);
    slots[1] = {};
    poll(Missing); poll(Missing); poll(Keyboard);
    slots[0] = {};
    poll(Missing);
    assert(!opened);
}

void shortTaps() {
    Samples samples;
    samples.push({OK, -1, -1, Ready});
    samples.push({0, -1, -1, Ready});
    assert(samples.pop().held == OK && !samples.pop().held);
    samples.push({0, 10, 15, Ready});
    samples.push({0, 20, 30, Ready});
    samples.push({0, -1, -1, Ready});
    auto next = samples.pop();
    assert(next.touchX == 10 && next.touchY == 15);
    next = samples.pop();
    assert(next.touchX == 20 && next.touchY == 30 && samples.pop().touchX < 0);
    samples.push({Left, -1, -1, Ready});
    samples.push({0, -1, -1, Missing});
    assert(samples.pop().pad == Missing && !samples.pop().held);
}

void scanout() {
    static uint16_t a[width * height]{}, b[width * height]{}, wire[chunk]{};
    Update frame;
    frame.select(a);
    for (bool changed : frame.dirty) assert(changed);
    frame.select(b);
    for (bool changed : frame.dirty) assert(!changed);
    a[chunk - 1] = 0xf800;
    a[chunk * 3] = 0x07e0;
    a[width * height - 1] = 0x001f;
    frame.select(a);
    for (int i = 0; i < stripes; ++i)
        assert(frame.dirty[i] == (i == 0 || i == 3 || i == stripes - 1));
    toWire(wire, a);
    assert(a[chunk - 1] == 0xf800 && wire[chunk - 1] == 0x00f8);
    for (int i = 0; i < chunk; ++i) b[i] = static_cast<uint16_t>(i * 4371);
    toWire(wire, b);
    for (int i = 0; i < chunk; ++i) assert(wire[i] == __builtin_bswap16(b[i]));
}

int main() {
    controllers();
    shortTaps();
    scanout();
    std::puts("PASS  controller hot-plug, calibration, buttons, axes, tap queue, dirty stripes, RGB565");
}
