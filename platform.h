#pragma once
#include <stdint.h>
#include <stddef.h>

namespace spire {
// Called by platform. Bits represent the current held state, not rising edges.
// Pad 1=OK, 2=Back, 3=Undo, 4=Menu, center=OK.
enum Key : unsigned { Up=1, Down=2, Left=4, Right=8, OK=16, Back=32, Undo=64, Menu=128 };
enum Pad : int { Missing=0, Circle=1, Center=2, Ready=3, Keyboard=4, Panel=5, Desktop=6 };
struct Input {
  unsigned held;
  int touchX, touchY;  // -1 when not pressed
  Pad pad;
};
// Called once before first frame or audio pull. Assets are linked by CMake on device.
void init();
// Host window close and optional suspend checkpoint. Game thread only.
void flushSave();
// Returns true for an explicit user request to exit to Vibe Mode.
bool frame(uint16_t *rgb565, uint32_t ms, Input input);
// Single audio consumer thread, 24000 Hz, signed mono. Call after init.
void mix(int16_t *dst, int sampleCount);

// Implemented by platform. Return true only on full read/write success.
// Persistent blob contains all app state and options. Limit 3500 bytes.
bool loadSave(void *dst, size_t bytes);
bool writeSave(const void *src, size_t bytes);
}
