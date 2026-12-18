#include "field.hpp"
#include <SDL_opengl.h>
namespace bm { void composite(void*); }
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

bool snapshot(int index){
    static uint32_t pixels[bm::height][bm::width];
    glReadPixels(0,0,bm::width,bm::height,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
    if(glGetError())return false;
    for(int y=0;y<bm::height;y++)
        memcpy(static_cast<char*>(screen->pixels)+screen->pitch*y,pixels[bm::height-y-1],bm::width*4);
    char path[40];
    snprintf(path,sizeof path,"quai-%02d.bmp",index+1);
    return SDL_SaveBMP(screen,path)==0;
}

bool play(bool replay){
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    auto* window=SDL_CreateWindow("BLACK MERIDIAN / Quai 07",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        bm::width,bm::height,SDL_WINDOW_OPENGL|(replay?SDL_WINDOW_HIDDEN:0));
    if(!window)return false;
    auto context=SDL_GL_CreateContext(window);
    if(!context||!bm::rendererOpen())return false;
    SDL_GL_SetSwapInterval(replay?0:1);
    SDL_SetRelativeMouseMode(replay?SDL_FALSE:SDL_TRUE);
    SDL_GameController* pad=nullptr;
    bm::Game game{};
    uint64_t previous=SDL_GetPerformanceCounter();
    bool ok=true;
    int index=0;
    while(!game.quit){
        bm::Input input{};
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT)game.quit=true;
            if(e.type==SDL_CONTROLLERDEVICEADDED&&!pad)pad=SDL_GameControllerOpen(e.cdevice.which);
            if(e.type==SDL_CONTROLLERDEVICEREMOVED&&pad&&!SDL_GameControllerGetAttached(pad)){
                SDL_GameControllerClose(pad);
                pad=nullptr;
            }
        }
        if(game.quit)break;
        input.pad=readPad(pad);
        auto k=SDL_GetKeyboardState(nullptr);
        if(k[SDL_SCANCODE_ESCAPE])break;
        auto& p=input.pad;
        int mx,my;
        auto buttons=SDL_GetRelativeMouseState(&mx,&my);
        input.dx=mx*.0022f; input.dy=-my*.0022f;
        if(buttons&SDL_BUTTON_LMASK)p.rt=255;
        if(buttons&SDL_BUTTON_RMASK)p.lt=255;
        if(k[SDL_SCANCODE_W]||k[SDL_SCANCODE_UP])p.ly=32767;
        if(k[SDL_SCANCODE_S]||k[SDL_SCANCODE_DOWN])p.ly=-32767;
        if(k[SDL_SCANCODE_A]||k[SDL_SCANCODE_LEFT])p.lx=-32767;
        if(k[SDL_SCANCODE_D]||k[SDL_SCANCODE_RIGHT])p.lx=32767;
        if(k[SDL_SCANCODE_SPACE]||k[SDL_SCANCODE_RETURN])p.buttons|=bm::A;
        if(k[SDL_SCANCODE_LSHIFT])p.buttons|=bm::LS;
        if(k[SDL_SCANCODE_LCTRL])p.buttons|=bm::B;
        if(k[SDL_SCANCODE_R])p.buttons|=bm::X;
        if(k[SDL_SCANCODE_P])p.buttons|=bm::Start;
        if(k[SDL_SCANCODE_F])p.buttons|=bm::Y;
        if(k[SDL_SCANCODE_Q])p.buttons|=bm::Back;
        auto now=SDL_GetPerformanceCounter();
        float dt=float(now-previous)/float(SDL_GetPerformanceFrequency());
        previous=now;
        if(replay){
            const bm::Camera views[]={{{0,1.7f,0},0,.04f},{{-4.8f,1.7f,8},.52f,.095f},{{4.2f,1.7f,18},-2.7f,.08f},
                {{-5,1.7f,3},-.53f,0},{{3.8f,1.7f,11},.69f,.08f},{{-2,1.7f,19},.2f,.15f}};
            game.eye=views[index];
            input={};
        }
        game.tick(input,dt);
        bm::rendererBegin();
        SDL_FillRect(screen,nullptr,0);
        game.draw(text);
        bm::composite(screen->pixels);
        if(replay){
            ok=snapshot(index++);
            if(!ok||index==6)break;
        }
        SDL_GL_SwapWindow(window);
    }
    printf("Quai 07: %u mesh triangles, %u batches, %d captures\n",bm::scene.triangles,bm::scene.batches,index);
    if(pad)SDL_GameControllerClose(pad);
    bm::rendererClose();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    return ok;
}
}
int main(int argc,char** argv){
    bm::Theme theme{};
    if(!bm::loadTheme("assets/theme.bin",theme)){
        fprintf(stderr,"Missing or corrupt assets/theme.bin\n");
        return 1;
    }
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)){
        fprintf(stderr,"%s\n",SDL_GetError());
        return 1;
    }
    screen=SDL_CreateRGBSurfaceWithFormat(0,bm::width,bm::height,32,SDL_PIXELFORMAT_ARGB8888);
    bool ok=screen && (argc==2&&!strcmp(argv[1],"--capture")?capture(theme):play(argc==2&&!strcmp(argv[1],"--replay")));
    if(!ok)fprintf(stderr,"PC display/input failure: %s\n",SDL_GetError());
    SDL_FreeSurface(screen);
    SDL_Quit();
    return ok?0:1;
}
