#include "diagnostic.hpp"
#include <stdio.h>
#include <string.h>

namespace bm {
bool loadTheme(const char* path, Theme& theme) {
    FILE* file = fopen(path, "rb");
    if (!file) return false;
    uint32_t words[8]{};
    bool complete = fread(words, 1, sizeof words, file) == sizeof words &&
                    fgetc(file) == EOF && !ferror(file);
    if (fclose(file) != 0 || !complete || words[0] != 0x424D5001) return false;
    const auto* bytes = reinterpret_cast<const unsigned char*>(words);
    uint32_t crc = 0xffffffffu;
    for (unsigned i = 0; i < 28; ++i) {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0u);
    }
    if (~crc != words[7]) return false;
    theme = {words[1], words[2], words[3], words[4], words[5], words[6]};
    return true;
}

void State::update(Pad next) {
    if (!next.connected) next = {};
    const uint16_t edge = pad.connected ? next.buttons & ~pad.buttons : 0;
    pad = next;
    if (!pad.connected || (edge & Back)) {
        pulse = 0;
        if (edge & Back) quit = true;
        return;
    }
    if (pulse) --pulse;
    if (edge & X) english = !english;
    if (edge & A) {
        if (presses < 9999) ++presses;
        pulse = 10;
    }
    if (edge & Start) {
        presses = 0;
        pulse = 0;
    }
}

// Each symbol here is one three-byte UTF-8 glyph in the SDK's bitmap font.
template<unsigned N>
static void repeat(Text text, int x, int y, uint32_t color, const char (&symbol)[N], int count) {
    static_assert(N == 4);
    if (count < 1 || count > 112) return;
    char line[3 * 112 + 1];
    for (int i = 0; i < count; ++i) memcpy(line + 3 * i, symbol, 3);
    line[3 * count] = 0;
    text(x, y, 1, color, line);
}

static void channel(Text text, const Theme& t, int x, bool left, const State& s) {
    const auto& p = s.pad;
    const int horizontal = left ? p.lx : p.rx;
    const int vertical = left ? p.ly : p.ry;
    const int trigger = left ? p.lt : p.rt;
    const auto ink = p.connected ? t.primary : t.muted;
    const char* label = left ? (s.english ? "LEFT STICK" : "STICK GAUCHE")
                             : (s.english ? "RIGHT STICK" : "STICK DROIT");
    text(x, 189, 2, t.accent, left ? "01" : "02");
    text(x + 70, 189, 2, ink, label);
    char str[48];
    if (p.connected)
        snprintf(str, sizeof str, "X %6d    Y %6d", horizontal, vertical);
    else
        snprintf(str, sizeof str, "X      —    Y      —");
    text(x, 248, 2, ink, str);
    if (p.connected)
        snprintf(str, sizeof str, "%s %3d%%", left ? "LT" : "RT", (trigger * 100 + 127) / 255);
    else
        snprintf(str, sizeof str, "%s   — ", left ? "LT" : "RT");
    text(x, 315, 2, trigger ? t.live : t.muted, str);
    repeat(text, x + 170, 325, t.line, "█", 35);
    repeat(text, x + 170, 325, t.live, "█", (trigger * 35 + 127) / 255);
    for (int i = 1; i < 5; ++i) text(x + 165 + i * 70, 325, 1, t.background, "│");
}

void draw(const State& s, const Theme& t, Text text) {
    const bool en = s.english;
    const auto& p = s.pad;
    text(80, 56, 4, t.primary, "BLACK MERIDIAN");
    text(760, 44, 2, t.accent, en ? "J0 / INPUT TEST" : "J0 / TEST MANETTE");
    const char* status = p.connected ? (en ? "●  PORT 1 CONNECTED" : "●  PORT 1 CONNECTÉ")
                                     : (en ? "○  CONNECT A PAD" : "○  BRANCHER MANETTE");
    text(760, 96, 2, p.connected ? t.live : t.primary, status);
    repeat(text, 80, 146, t.line, "━", 112);
    repeat(text, 80, 146, t.accent, "━", 10);
    channel(text, t, 80, true, s);
    channel(text, t, 680, false, s);
    repeat(text, 80, 386, t.line, "─", 112);
    const struct { const char* name; Button bit; } buttons[] = {
        {"A", A}, {"B", B}, {"X", X}, {"Y", Y}, {"LB", LB}, {"RB", RB},
        {"LS", LS}, {"RS", RS}, {"↑", Up}, {"↓", Down}, {"←", Left}, {"→", Right}
    };
    for (int i = 0; i < 12; ++i) {
        const int x = 81 + i * 90 + (i / 4) * 55;
        const bool active = p.buttons & buttons[i].bit;
        text(x, 427, 2, active ? t.live : t.muted, buttons[i].name);
        if (active) repeat(text, x, 466, t.live, "━", i >= 4 && i <= 7 ? 4 : 2);
    }
    text(410, 427, 2, t.line, "│");
    text(835, 427, 2, t.line, "│");
    repeat(text, 80, 497, t.line, "─", 112);
    char str[40];
    snprintf(str, sizeof str, en ? "PRESSES  %04u" : "APPUIS  %04u", s.presses);
    auto key = [&](int x, int y, const char* name, const char* label, int gap) {
        text(x, y, 2, t.accent, name);
        text(x + gap, y, 2, t.primary, label);
    };
    key(80, 538, "A", str, 60);
    if (s.pulse) text(465, 538, 2, t.live, en ? "PULSE" : "IMPULS.");
    key(680, 538, "X", en ? "FRANÇAIS" : "ENGLISH", 140);
    key(80, 608, "START", en ? "RESET COUNTER" : "REMETTRE À ZÉRO", 140);
    key(680, 608, "BACK", en ? "EXIT" : "QUITTER", 140);
}
}
