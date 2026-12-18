#pragma once
#include <stdint.h>

namespace bm {
constexpr int width = 1280, height = 720;
enum Button : uint16_t {
    Up = 1, Down = 2, Left = 4, Right = 8, Start = 16, Back = 32,
    LS = 64, RS = 128, LB = 256, RB = 512, A = 4096, B = 8192, X = 16384, Y = 32768
};
struct Pad {
    bool connected{};
    uint16_t buttons{};
    int16_t lx{}, ly{}, rx{}, ry{};
    uint8_t lt{}, rt{};
};
struct State {
    Pad pad{};
    unsigned presses{};
    unsigned pulse{};
    bool english{}, quit{};
    void update(Pad next);
};
struct Theme {
    uint32_t background, primary, muted, accent, live, line;
};
// Hash packed RGB in scan order, independently of platform alpha and byte order.
constexpr uint32_t hashSeed = 2166136261u;
inline uint32_t hashPixel(uint32_t hash, uint32_t rgb) {
    return (hash ^ (rgb & 0x00ffffffu)) * 16777619u;
}
bool loadTheme(const char* path, Theme& theme);
using Text = void (*)(int, int, unsigned, uint32_t, const char*);
void draw(const State& state, const Theme& theme, Text text);
}
