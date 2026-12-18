#include "diagnostic.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #test); std::exit(1); } } while (0)
namespace {
uint32_t hash;
unsigned calls;
void inspect(int x, int y, unsigned scale, uint32_t color, const char* text) {
    CHECK(x >= 64 && y >= 36 && scale >= 1 && scale <= 8);
    unsigned cells = 0;
    for (auto p = reinterpret_cast<const unsigned char*>(text); *p; ++p) {
        if ((*p & 0xc0) != 0x80) ++cells;
        hash = (hash ^ *p) * 16777619u;
    }
    CHECK(x + 10 * scale * cells <= 1216 && y + 20 * scale <= 684);
    hash = (hash ^ x ^ (y << 10) ^ color ^ scale) * 16777619u;
    ++calls;
}
uint32_t replay(const bm::Theme& theme) {
    bm::State state{};
    hash = 2166136261u;
    calls = 0;
    for (int i = 0; i < 1200; ++i) {
        state.update({i % 173 != 0, static_cast<uint16_t>((i % 3 ? bm::A : 0) | (i % 11 ? 0 : bm::X)),
                      -32768, 32767, 123, -23456, static_cast<uint8_t>(i), 255});
        bm::draw(state, theme, inspect);
    }
    CHECK(calls >= 1200 * 20);
    return hash;
}
}

int main() {
    using namespace bm;
    Theme theme{};
    CHECK(loadTheme("assets/theme.bin", theme));
    CHECK(!loadTheme("assets/missing.bin", theme));
    unsigned char data[32];
    FILE* file = std::fopen("assets/theme.bin", "rb");
    CHECK(file && std::fread(data, 1, sizeof data, file) == sizeof data);
    CHECK(std::fclose(file) == 0);
    data[8] ^= 0x20;
    file = std::fopen("bad-theme.bin", "wb");
    CHECK(file && std::fwrite(data, 1, sizeof data, file) == sizeof data);
    CHECK(std::fclose(file) == 0);
    auto previous = theme.primary;
    CHECK(!loadTheme("bad-theme.bin", theme) && previous == theme.primary);
    CHECK(std::remove("bad-theme.bin") == 0);
    State state{};
    state.update({true, Back | A | X});
    CHECK(!state.quit && !state.presses && !state.english);
    state.update({true});
    for (int i = 0; i < 100; ++i) {
        state.update({true, A | X});
        CHECK(state.presses == 1 && state.english && !state.quit);
        CHECK((state.pulse > 0) == (i < 10));
    }
    state.update({true, Start});
    CHECK(!state.presses);
    state.update({true, A});
    state.update({false, Back, -100, 235, 0, 0, 56, 23});
    CHECK(!state.quit && !state.pad.lx && !state.pad.rt && !state.pulse);
    state.update({true, A});
    CHECK(state.presses == 1);
    state.update({true, Back});
    CHECK(state.quit);
    State max{};
    max.update({true});
    for (int i = 0; i < 10005; ++i) {
        max.update({true, A});
        max.update({true});
    }
    CHECK(max.presses == 9999);
    draw(max, theme, inspect);
    const auto first = replay(theme);
    CHECK(first == replay(theme));
    std::printf("input edges, reconnect, pulse, bounds, 2 x 1200 frames: %08x\n", unsigned(first));
}
