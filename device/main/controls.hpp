#pragma once
#include "platform.h"
#include <string_view>

namespace board {
using namespace spire;

enum class Controller { none, interact, keys, stick };

struct Connection {
    Controller type = Controller::none;
    int slot = -1;
    bool small = false;
    uint32_t serial = 0;

    bool operator==(const Connection &b) const {
        return type == b.type && slot == b.slot && small == b.small && serial == b.serial;
    }

    // Both matrix revisions share a board type. Use the documented 4x4
    // default unless a descriptor explicitly identifies the smaller model.
    void offer(Controller kind, int side, uint32_t id, std::string_view model) {
        if (kind <= type) return;
        bool three = kind == Controller::keys &&
            (model.find("3x3") != model.npos || model.find("3X3") != model.npos ||
             model.find("3×3") != model.npos);
        *this = {kind, side, three, id};
    }
};

struct Stick {
    unsigned axis = 0;
    bool armed = false;

    unsigned read(float x, float y, const bool *b) {
        // An early-finish calibration button must be released before play.
        if (!armed) {
            armed = !b[0] && !b[1] && !b[2] && !b[3] && !b[4] &&
                    x > -.34f && x < .34f && y > -.34f && y < .34f;
            return 0;
        }
        const float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
        unsigned horizontal = x > 0 ? Right : Left, vertical = y > 0 ? Up : Down;
        // Latch a single cardinal direction through diagonal movement.
        bool keep = (axis == horizontal && ax > .31f && ax + .10f > ay) ||
                    (axis == vertical && ay > .31f && ay + .10f > ax);
        if (!keep) axis = ax > ay ? (ax > .52f ? horizontal : 0) : (ay > .52f ? vertical : 0);
        unsigned held = axis;
        if (b[0] || b[1]) held |= OK;
        if (b[2]) held |= Back;
        if (b[3]) held |= Undo;
        if (b[4]) held |= Menu;
        return held;
    }
};

inline unsigned matrix(const bool keys[4][4]) {
    static constexpr unsigned map[4][4] = {
        {Undo, Up, Menu, Menu}, {Left, OK, Right, OK},
        {Back, Down, OK, Back}, {Undo, Back, OK, Menu}
    };
    unsigned held = 0;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            if (keys[r][c]) held |= map[r][c];
    return held;
}

struct Debounce {
    unsigned previous = 0, stable = 0;
    unsigned read(unsigned held) {
        stable = (stable & (previous | held)) | (previous & held);
        previous = held;
        return stable;
    }
};

// Sample faster than rendering. Preserve quick taps and their releases;
// coalesce motion inside a contact. Caller serializes push and pop.
class Samples {
    static constexpr int capacity = 8;
    Input queue[capacity]{};
    bool down[capacity]{};
    Input current{0, -1, -1, Missing};
    int head = 0, count = 0;

public:
    void push(Input next) {
        const int tail = (head + count - 1) % capacity;
        const Input &last = count ? queue[tail] : current;
        const bool start = last.touchX < 0 && next.touchX >= 0;
        if (last.pad != next.pad || count == capacity) {
            head = count = 0;
        } else if (last.held == next.held && (last.touchX < 0) == (next.touchX < 0)
                   && !(count && down[tail]) && (count || next.touchX < 0 ||
                       (last.touchX == next.touchX && last.touchY == next.touchY))) {
            // Never overwrite the first coordinate of a contact. A swipe
            // may begin and finish between two rendered frames.
            if (count) queue[tail] = next;
            else current = next;
            return;
        }
        down[(head + count) % capacity] = start;
        queue[(head + count++) % capacity] = next;
    }
    Input pop() {
        if (count) {
            current = queue[head];
            head = (head + 1) % capacity;
            --count;
        }
        return current;
    }
};
} // namespace board
