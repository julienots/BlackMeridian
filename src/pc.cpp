#include "diagnostic.hpp"
#include <SDL.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "text_font.h"

namespace {
SDL_Surface* screen;

void text(int x, int y, unsigned scale, uint32_t color, const char* utf8) {
    auto* p = reinterpret_cast<const unsigned char*>(utf8);
    while (*p) {
        unsigned code = *p++;
        if (code >= 0xc0) {
            int extra = code < 0xe0 ? 1 : 2;
            code &= extra == 1 ? 31 : 15;
            while (extra-- && (*p & 0xc0) == 0x80) code = (code << 6) | (*p++ & 63);
        }
        auto end = text_font_code_points + TEXT_FONT_GLYPHS;
        auto found = std::lower_bound(text_font_code_points, end, code);
        int index = found == end || *found != code ? 0 : int(found - text_font_code_points);
        for (int j = 0; j < 20; ++j) {
            for (int i = 0; i < 10; ++i) {
                if (text_font_rows[index][j] & (0x8000 >> i)) {
                    SDL_Rect r{x + i * int(scale), y + j * int(scale), int(scale), int(scale)};
                    SDL_FillRect(screen, &r, color);
                }
            }
        }
        x += 10 * scale;
    }
}

bm::Pad readPad(SDL_GameController* controller) {
    bm::Pad pad{};
    if (!controller || !SDL_GameControllerGetAttached(controller)) return pad;
    pad.connected = true;
    const struct { SDL_GameControllerButton button; bm::Button bit; } mapping[] = {
        {SDL_CONTROLLER_BUTTON_A, bm::A}, {SDL_CONTROLLER_BUTTON_B, bm::B},
        {SDL_CONTROLLER_BUTTON_X, bm::X}, {SDL_CONTROLLER_BUTTON_Y, bm::Y},
        {SDL_CONTROLLER_BUTTON_START, bm::Start}, {SDL_CONTROLLER_BUTTON_BACK, bm::Back},
        {SDL_CONTROLLER_BUTTON_LEFTSTICK, bm::LS}, {SDL_CONTROLLER_BUTTON_RIGHTSTICK, bm::RS},
        {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, bm::LB}, {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, bm::RB},
        {SDL_CONTROLLER_BUTTON_DPAD_UP, bm::Up}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, bm::Down},
        {SDL_CONTROLLER_BUTTON_DPAD_LEFT, bm::Left}, {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, bm::Right}
    };
    for (auto item : mapping)
        if (SDL_GameControllerGetButton(controller, item.button)) pad.buttons |= item.bit;
    auto axis = [controller](SDL_GameControllerAxis a) { return SDL_GameControllerGetAxis(controller, a); };
    auto up = [](int v) { return static_cast<int16_t>(v == -32768 ? 32767 : -v); };
    pad.lx = axis(SDL_CONTROLLER_AXIS_LEFTX);
    pad.ly = up(axis(SDL_CONTROLLER_AXIS_LEFTY));
    pad.rx = axis(SDL_CONTROLLER_AXIS_RIGHTX);
    pad.ry = up(axis(SDL_CONTROLLER_AXIS_RIGHTY));
    pad.lt = axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) >> 7;
    pad.rt = axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) >> 7;
    return pad;
}

void paint(const bm::Theme& theme, const bm::State& state) {
    SDL_FillRect(screen, nullptr, theme.background);
    bm::draw(state, theme, text);
}

bool capture(const bm::Theme& theme) {
    bm::State state{};
    const char* wide[] = {"01-offline.bmp", "02-ready.bmp", "03-active.bmp"};
    const char* close[] = {"04-status.bmp", "05-stick.bmp", "06-buttons.bmp"};
    SDL_Rect details[] = {{730, 36, 478, 128}, {60, 172, 560, 204}, {60, 414, 574, 254}};
    int id = -1;
    SDL_GameController* pad = nullptr;
    for (int i = 0; i < 3; ++i) {
        if (i == 1) {
            id = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX,
                                           SDL_CONTROLLER_BUTTON_MAX, 0);
            if (id < 0 || !(pad = SDL_GameControllerOpen(id))) return false;
        }
        if (i == 2) {
            auto* joy = SDL_GameControllerGetJoystick(pad);
            SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_LEFTX, -32768);
            SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_LEFTY, -14300);
            SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_RIGHTX, 10200);
            SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_RIGHTY, 31230);
            SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_TRIGGERLEFT, 15000);
            SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 32767);
            for (auto b : {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_X,
                           SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_DPAD_RIGHT})
                SDL_JoystickSetVirtualButton(joy, b, 1);
        }
        SDL_PumpEvents();
        state.update(readPad(pad));
        if (state.pad.connected != (i != 0)) return false;
        if (i == 2 && (!state.english || state.presses != 1 || state.pad.rt != 255 ||
                       state.pad.lx != -32768 || state.pad.ly != 14300)) return false;
        paint(theme, state);
        uint32_t hash = bm::hashSeed;
        for (int y = 0; y < screen->h; ++y) {
            const auto* pixels = static_cast<const uint8_t*>(screen->pixels) + screen->pitch * y;
            const auto* row = reinterpret_cast<const uint32_t*>(pixels);
            for (int x = 0; x < screen->w; ++x) hash = bm::hashPixel(hash, row[x]);
        }
        std::printf("%s RGB-1280x720 %08X\n", wide[i], unsigned(hash));
        if (SDL_SaveBMP(screen, wide[i])) return false;
        auto& rect = details[i];
        SDL_Surface* crop = SDL_CreateRGBSurfaceWithFormat(0, rect.w, rect.h, 32, SDL_PIXELFORMAT_ARGB8888);
        if (!crop || SDL_BlitSurface(screen, &rect, crop, nullptr) || SDL_SaveBMP(crop, close[i])) return false;
        SDL_FreeSurface(crop);
    }
    SDL_GameControllerClose(pad);
    if (SDL_JoystickDetachVirtual(id)) return false;
    std::puts("SDL virtual controller: input verified, 3 full frames and 3 detail views");
    return true;
}

bool interactive(const bm::Theme& theme) {
    SDL_Window* window = SDL_CreateWindow("BLACK MERIDIAN / J0", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, bm::width, bm::height, SDL_WINDOW_RESIZABLE);
    if (!window) return false;
    SDL_GameController* pad = nullptr;
    bm::State state{};
    bool ok = true;
    bool keyboard = false;
    while (!state.quit) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) state.quit = true;
            if (event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_F1 &&
                !event.key.repeat && !pad) {
                keyboard = !keyboard;
                state.update({});
            }
            if (event.type == SDL_CONTROLLERDEVICEREMOVED && pad && !SDL_GameControllerGetAttached(pad)) {
                SDL_GameControllerClose(pad);
                pad = nullptr;
                state.update({});
            }
            if (event.type == SDL_CONTROLLERDEVICEADDED && !pad) {
                pad = SDL_GameControllerOpen(event.cdevice.which);
                if (pad) {
                    keyboard = false;
                    state.update({});
                }
            }
        }
        if (state.quit) break;
        auto next = readPad(pad);
        auto keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_ESCAPE]) break;
        if (keyboard) {
            next.connected = true;
            if (keys[SDL_SCANCODE_SPACE]) next.buttons |= bm::A;
            if (keys[SDL_SCANCODE_X]) next.buttons |= bm::X;
            if (keys[SDL_SCANCODE_RETURN]) next.buttons |= bm::Start;
            next.lx = (keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_LEFT]) * 32767;
            next.ly = (keys[SDL_SCANCODE_UP] - keys[SDL_SCANCODE_DOWN]) * 32767;
            next.lt = keys[SDL_SCANCODE_Q] * 255;
            next.rt = keys[SDL_SCANCODE_E] * 255;
        }
        const unsigned before = state.pulse;
        state.update(next);
        if (pad && state.pulse > before) SDL_GameControllerRumble(pad, 0x5000, 0x2800, 160);
        paint(theme, state);
        SDL_SetWindowTitle(window, pad ? "BLACK MERIDIAN / J0" :
                           keyboard ? "BLACK MERIDIAN / J0 / KEYBOARD" : "BLACK MERIDIAN / J0 / F1 = clavier");
        if (SDL_BlitScaled(screen, nullptr, SDL_GetWindowSurface(window), nullptr) || SDL_UpdateWindowSurface(window)) {
            ok = false;
            break;
        }
        SDL_Delay(16);
    }
    if (pad) SDL_GameControllerClose(pad);
    SDL_DestroyWindow(window);
    return ok;
}
}

int main(int argc, char** argv) {
    bm::Theme theme{};
    if (!bm::loadTheme("assets/theme.bin", theme)) {
        std::fputs("Missing or corrupt assets/theme.bin. Run from the build directory.\n", stderr);
        return 1;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) {
        std::fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }
    screen = SDL_CreateRGBSurfaceWithFormat(0, bm::width, bm::height, 32, SDL_PIXELFORMAT_ARGB8888);
    const bool ok = screen && (argc == 2 && !std::strcmp(argv[1], "--capture") ? capture(theme) : interactive(theme));
    if (!ok) std::fprintf(stderr, "PC display/input failure: %s\n", SDL_GetError());
    SDL_FreeSurface(screen);
    SDL_Quit();
    return ok ? 0 : 1;
}
