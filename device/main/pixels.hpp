#pragma once
#include <cstdint>
#include <cstring>

namespace board {
constexpr int width = 480, height = 480;
constexpr int rows = 8; // BSP sets the QSPI maximum transfer to eight LCD lines
constexpr int chunk = width * rows;
constexpr int stripes = height / rows;

inline void toWire(uint16_t * __restrict dst, const uint16_t * __restrict src) {
    for (int i = 0; i < chunk; i += 2) {
        uint32_t word;
        std::memcpy(&word, src + i, 4);
        word = ((word >> 8) & 0x00ff00ffu) | ((word << 8) & 0xff00ff00u);
        std::memcpy(dst + i, &word, 4);
    }
}

struct Update {
    uint16_t *source = nullptr;
    bool dirty[stripes]{};
    void select(uint16_t *next) {
        for (int i = 0; i < stripes; ++i) {
            const int from = i * chunk;
            dirty[i] = !source || std::memcmp(source + from, next + from, chunk * 2) != 0;
        }
        source = next;
    }
};
} // namespace board
