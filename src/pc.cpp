#include "sound.hpp"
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

bool durationRun=false,lobbyRun=false,weaponRun=false,buildingRun=false,townRun=false,elementRun=false,battleRun=false,grandRun=false;
bool snapshot(int index,bool combat=false,bool review=false,bool modes=false,bool tour=false,bool front=false,bool polar=false,bool arsenal=false,bool patrol=false){
    static uint32_t pixels[bm::height][bm::width];
    glReadPixels(0,0,bm::width,bm::height,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
    if(glGetError())return false;
    for(int y=0;y<bm::height;y++)
        memcpy(static_cast<char*>(screen->pixels)+screen->pitch*y,pixels[bm::height-y-1],bm::width*4);
    char path[40];
    if(index>=0&&durationRun)snprintf(path,sizeof path,"duration-%02d.bmp",index+1);
    else if(index>=0&&lobbyRun)snprintf(path,sizeof path,"salon-%02d.bmp",index+1);
    else if(index>=0&&weaponRun)snprintf(path,sizeof path,"armes-%02d.bmp",index+1);
    else if(index>=0&&buildingRun)snprintf(path,sizeof path,"batiment-%02d.bmp",index+1);
    else if(index>=0&&townRun)snprintf(path,sizeof path,"ville-%02d.bmp",index+1);
    else if(index>=0&&elementRun)snprintf(path,sizeof path,"elements-%02d.bmp",index+1);
    else if(index>=0&&battleRun)snprintf(path,sizeof path,"bataille-%02d.bmp",index+1);
    else if(index>=0&&grandRun)snprintf(path,sizeof path,"royale-%02d.bmp",index+1);
    else if(index>=0)snprintf(path,sizeof path,patrol?"patrol-%02d.bmp":arsenal?"arsenal-%02d.bmp":polar?"polar-%02d.bmp":front?"front-%02d.bmp":tour?"tour-%02d.bmp":modes?"modes-%02d.bmp":review?"temoin-%02d.bmp":combat?"match-%02d.bmp":"quai-%02d.bmp",index+1);
    else snprintf(path,sizeof path,combat?"battle-menu-%d.bmp":"menu-%d.bmp",-index);
    return SDL_SaveBMP(screen,path)==0;
}

void audioCallback(void*,Uint8* stream,int bytes){
    bm::mix(reinterpret_cast<float*>(stream),bytes/(2*sizeof(float)),false);
}
void replayFrame(bm::Game& game,int index){
    bm::Input input{};
    auto& p=input.pad;
    auto advance=[&](int n){
        for(int i=0;i<n;i++){
            game.tick(input,1.f/60);
            input.dx=input.dy=0;
        }
    };
    switch(index){
    case 0:p.buttons=bm::A;advance(1);p.buttons=0;advance(1);break;
    case 1:p.rt=255;advance(2);break;
    case 2:p.lx=-32767;advance(41);input.dx=.35f; p.lx=0;advance(9);break;
    case 3:p.lt=255;input.dx=-.36f;input.dy=-.055f;advance(16);break;
    case 4:p.buttons=bm::X;advance(28);break;
    case 5:advance(76);p.ly=32767;advance(62);p.ly=0;input.dx=.50f;advance(13);p.lt=255;advance(15);break;
    }
    game.fps=0; // Fixed ticks per snapshot are not a frame-rate benchmark.
}
void combatFrame(bm::Game& game,int n){
    bm::Input input{};
    auto& p=input.pad;
    auto run=[&](int count){
        for(int k=0;k<count;k++){
            game.tick(input,1.f/60);
            input.dx=input.dy=0;
        }
    };
    switch(n){
        case 0:p.buttons=bm::A;run(1);p.buttons=0;run(3);break;
        case 1:p.ly=32767;input.dx=-.3f;input.dy=-.04f;run(29);break;
        case 2:p.buttons=bm::Y;input.dx=.47f;run(20);break;
        case 3:p.lt=255;p.rt=255;run(14);break;
        case 4:p.buttons=bm::Y;input.dx=-.48f;run(18);p.buttons=0;p.lt=255;run(13);break;
        case 5:p.buttons=bm::Y;run(20);p.buttons=0;p.lt=255;input.dx=-.28f;run(14);break;
    }
    game.fps=0;
}

void reviewFrame(bm::Game& game,int n){
    bm::Input in{};
    if(!n){in.pad.buttons=bm::RS;game.tick(in,1.f/60);}
    // Survey shots only, in the interactive bay, at standing or kneeling height.
    const bm::Camera views[]={{{0,1.7f,0},0,-.155f},{{-2.6f,1.7f,1.5f},.84f,-.175f},
        {{2.55f,1.7f,6.83f},-2.245f,-.151f},{{.74f,1.7f,2.52f},-.43f,-.196f},
        {{-.66f,1.7f,2.95f},.60f,-.161f},{{.56f,1.7f,3.146f},-.54f,-.105f}};
    in.pad.buttons=0;
    game.tick(in,1.f/60);
    game.eye=views[n];
    game.feet={game.eye.pos.x,0,game.eye.pos.z};
    if(n==3){in.pad.buttons=bm::RS;game.tick(in,1.f/60);}
}
void modeFrame(bm::Game& game,int n){
    auto press=[&](uint16_t button){
        bm::Input input{};
        input.pad.buttons=button;
        game.tick(input,1.f/60);
        game.tick({},1.f/60);
    };
    switch(n){
        case 0:press(bm::Right);break;
        case 1:press(bm::Down);press(bm::Right);break;
        case 2:press(bm::A);break;
        case 3:press(bm::Right);for(int i=0;i<20;i++)game.tick({},1.f/60);break;
        case 4:press(bm::Start);press(bm::Down);press(bm::A);press(bm::Right);break;
        case 5:press(bm::A);break;
    }
    game.fps=0;
}
void tourFrame(bm::Game& game,int n){
    bm::Input input{};
    if(!n){
        input.pad.buttons=bm::Left;
        game.tick(input,1.f/60);
        input.pad.buttons=bm::A;
        game.tick(input,1.f/60);
    }
    game.tick({},1.f/60);
    if(n==6){
        input.pad.buttons=bm::Start;
        game.tick(input,1.f/60);
        return;
    }
    const bm::Camera views[]={{{-19,1.7f,-1},-.53f,.15f},{{24,1.7f,-1},-.12f,.08f},
        {{0,1.7f,36},0,.12f},{{0,1.7f,-10},2.45f,0},
        {{-25,1.7f,.5f},-.22f,.33f},{{24,1.7f,12},-1.11f,.07f}};
    game.eye=views[n];
    game.feet={game.eye.pos.x,0,game.eye.pos.z};
}
void frontFrame(bm::Game& game,int n){
    auto press=[&](uint16_t key){
        bm::Input input{};
        input.pad.buttons=key;
        game.tick(input,1.f/60);
        game.tick({},1.f/60);
    };
    if(!n){
        press(bm::Up);press(bm::Right);press(bm::Down);press(bm::Left);press(bm::A);
    }
    const bm::Camera views[]={{{.5f,1.7f,-3.6f},.03f,.014f},{{-20,1.7f,-10},.13f,.073f},
        {{15,1.7f,21.5f},-1.42f,.08f},{{-4,1.7f,7.75f},-1.35f,-.175f},
        {{.64f,1.7f,1.32f},.27f,.22f},{{25.4f,1.7f,2.4f},-.4f,.02f}};
    if(n<6){
        game.eye=views[n];
        game.feet={game.eye.pos.x,0,game.eye.pos.z};
    }else if(n==6){
        press(bm::Start);press(bm::B);press(bm::Left);press(bm::Left);press(bm::Left);press(bm::Left);press(bm::Left);press(bm::Left);press(bm::Left);press(bm::Left);
    }else if(n==7){
        press(bm::A);
        for(int i=0;i<80;i++)game.tick({},1.f/60);
    }else if(n==8){
        press(bm::Start);press(bm::B);press(bm::Right);
    }else if(n==9){
        game.seed=2; // Fixed Royale replay, independent of the preceding Triad match.
        press(bm::A);
        for(int i=0;i<2100&&game.screen==bm::Screen::Playing;i++)game.tick({},1.f/60);
    }else if(n==10)press(bm::Start);
    else if(n==11){
        press(bm::B);press(bm::A);
        bm::Input move{};
        move.pad.ly=32767;
        move.dy=-.39f;
        for(int i=0;i<83;i++){game.tick(move,1.f/60);move.dy=0;}
    }else{
        bm::Input move{};
        move.pad.ly=32767;
        move.dy=.39f;
        for(int i=0;i<42;i++){game.tick(move,1.f/60);move.dy=0;}
    }
    game.fps=0;
}
void polarFrame(bm::Game& game,int n){
    auto press=[&](uint16_t key){
        bm::Input input{};input.pad.buttons=key;
        game.tick(input,1.f/60);
        game.tick({},1.f/60);
    };
    if(!n){
        press(bm::Up);press(bm::Left);press(bm::Down);press(bm::Left);press(bm::A);
    }
    const bm::Camera views[]={{{-1,1.7f,-5},-.71f,.27f},{{24,1.7f,30},.09f,.14f},
        {{-25,1.7f,18},-.65f,.29f},{{-13,1.7f,2.4f},-.22f,.13f},
        {{-12,1.7f,-17},-.44f,.14f},{{3,1.7f,1.1f},.29f,-.21f}};
    if(n<6){
        game.eye=views[n];
        game.feet={game.eye.pos.x,0,game.eye.pos.z};
    }else if(n==6){
        press(bm::Start);press(bm::B);press(bm::Left);press(bm::Left);press(bm::Left);press(bm::Left);
    }else if(n==7){
        press(bm::A);
        bm::Input walk{};walk.pad.ly=32767;
        for(int i=0;i<210;i++)game.tick(walk,1.f/60);
    }else if(n==8){
        for(int i=0;i<185;i++)game.tick({},1.f/60);
    }else if(n==9)press(bm::Start);
    else{
        press(bm::Start);
        for(unsigned i=0;i<game.duration()&&game.screen==bm::Screen::Playing;i++)game.tick({},1.f/60);
    }
    game.fps=0;
}
void patrolFrame(bm::Game& game,int n){
    bm::Input in{};
    if(!n){
        game.mode=bm::Mode::Control;
        game.map=1; game.gun=5;
        in.pad.buttons=bm::A;
        game.tick(in,1.f/60);
    }
    for(int i=0;i<60;i++){
        in.pad.buttons=n<3?bm::LS:0;
        in.pad.ly=n<3?32767:0;
        in.pad.rt=n%4==1&&i>48?255:0;
        in.pad.lt=n%4==1?255:0;
        if(!i&&(n==7||n==15))in.pad.buttons=bm::Left;
        game.tick(in,1.f/60);
    }
    game.fps=0;
}
// Salon, loadout, Pouvoirs mode and the new movement, one state per capture.
// Grand Royale: the plane, the fall, the canopy, the island's places, loot, the storm.
void grandFrame(bm::Game& game,int n){
    bm::Input none{};
    auto press=[&](uint16_t key){bm::Input in{};in.pad.buttons=key;game.tick(in,1.f/60);game.tick(none,1.f/60);};
    auto stand=[&](float x,float z,float yaw,float pitch){
        game.feet={x,0,z};game.velocity={};game.sky=0;game.grounded=true;game.hp=100;game.revive=0;
        game.eye.yaw=yaw;game.eye.pitch=pitch;
        for(int i=0;i<3;i++){game.hp=100;game.feet.x=x;game.feet.z=z;game.eye.yaw=yaw;game.eye.pitch=pitch;game.tick(none,1.f/60);}
    };
    if(n==0){
        bm::Game fresh;fresh.screen=bm::Screen::Lobby;game=fresh;
        for(int k=0;k<4;k++)press(bm::Down);
        press(bm::A);
    }else if(n==1){
        press(bm::A);
        game.eye.pitch=-.25f;
        for(int i=0;i<240;i++)game.tick(none,1.f/60);
    }else if(n==2){
        press(bm::A);
        bm::Input dive{};dive.pad.ly=32767;
        for(int i=0;i<150;i++){game.eye.pitch=-1.1f;game.tick(dive,1.f/60);}
    }else if(n==3){
        bm::Input steer{};steer.pad.ly=20000;
        for(int i=0;i<2400&&game.sky&&game.sky!=3;i++){game.eye.pitch=-1.1f;game.tick(steer,1.f/60);}
        for(int i=0;i<120&&game.sky;i++){game.eye.pitch=-.12f;game.tick(steer,1.f/60);}
    }else if(n==4)stand(-6,-6,0,.02f);
    else if(n==5)stand(20,-246,.15f,.02f);
    else if(n==6)stand(110,150,0,.04f);
    else if(n==7)stand(-20,262,0,.25f);
    else if(n==8)stand(150,-90,0,.05f);
    else if(n==9){
        // In front of the nearest live loot.
        int best=0;float near=1e9f;
        for(int k=0;k<96;k++)if(game.loot[k].live&&game.ceilingAt(game.loot[k].pos)>50){float d=(game.loot[k].pos-bm::Vec{-6,0,22}).length();if(d<near){near=d;best=k;}}
        bm::Vec at=game.loot[best].pos;
        game.feet={at.x,0,at.z-3.2f};
        bool ok=game.roomAt(game.feet);
        if(!ok)game.feet={at.x-3.2f,0,at.z};
        bm::Vec d=at-game.feet;
        stand(game.feet.x,game.feet.z,atan2f(d.x,d.z),-.3f);
    }else if(n==10){
        // Storm: three quarters through phase two, standing outside the circle.
        game.step=unsigned(game.duration()*(.10f+.14f+.05f));
        for(int i=0;i<2;i++)game.tick(none,1.f/60);
        bm::Vec out=game.center+bm::Vec{0,0,-(game.ring+25)};
        if(!game.shore(out))out=game.center+bm::Vec{game.ring+25,0,0};
        bm::Vec d=game.center-out;
        stand(out.x,out.z,atan2f(d.x,d.z),.08f);
    }else if(n==11){
        // From the valley north of the town, up toward the Mont du Pic and the ridge beyond.
        stand(-50,118,-.75f,.06f);
    }else if(n==12){
        // From the top of the Mont du Pic over the island, the town and the sea.
        stand(-118,178,2.52f,-.03f);
    }else if(n==13){
        game.step=game.duration()-1;game.tick(none,1.f/60);game.tick(none,1.f/60);
    }
    printf("Royale %d: sky %u y %.0f feet %.0f %.0f ring %.0f phase %u alive %u owned %x loot0 %u\n",n+1,game.sky,game.feet.y,game.feet.x,game.feet.z,
           game.ring,game.phase,game.survivors(),game.owned,unsigned(game.loot[0].live));
    game.fps=0;
}
// Grande bataille: 10 vs 10 at the old harbour, all twenty on screen, mortar, radar, dust, score.
void battleFrame(bm::Game& game,int n){
    bm::Input none{};
    if(n==0){
        bm::Game fresh;fresh.screen=bm::Screen::Lobby;game=fresh;
        bm::Input down{};down.pad.buttons=bm::Down;bm::Input a{};a.pad.buttons=bm::A;
        for(int k=0;k<3;k++){game.tick(down,1.f/60);game.tick(none,1.f/60);}
        game.tick(a,1.f/60);game.tick(none,1.f/60);
        game.tick(a,1.f/60);game.tick(none,1.f/60);
        for(int i=0;i<40;i++)game.tick(none,1.f/60);
    }else if(n==1){
        // Worst case for the budgets: all nineteen bots in the field of view, down the main street.
        game.feet={-50,0,-20};game.velocity={};game.eye.yaw=.12f;game.eye.pitch=-.03f;
        game.tick(none,1.f/60);
        bm::Vec f=game.eye.forward();f.y=0;f=f*(1/f.length());
        bm::Vec side{f.z,0,-f.x};
        for(int i=0;i<game.botCount();i++){
            auto& b=game.bots[i];
            b.pos=game.feet+f*(10.f+float(i/5)*8.f)+side*(-6.f+float(i%5)*3.f);
            b.pos=game.arena().node(game.arena().nearest(b.pos));b.last=b.pos;
            b.respawn=0;b.hp=100;b.yaw=game.eye.yaw+3.14159f;
        }
    }else if(n==2){
        for(int i=0;i<1800&&game.screen==bm::Screen::Playing;i++){game.hp=100;game.tick(none,1.f/60);}
    }else if(n>=3&&n<=5){
        // A five streak: the mortar comes down on the enemies gathered 34 m up the street.
        auto stage=[&](){
            game.feet={2,0,-100};game.velocity={};game.eye.yaw=-.08f;game.eye.pitch=-.04f;game.hp=100;game.revive=0;
        };
        stage();game.tick(none,1.f/60);stage();
        bm::Vec f=game.eye.forward();f.y=0;f=f*(1/f.length());
        if(n==3){
            for(int i=9;i<game.botCount();i++){
                auto& b=game.bots[i];
                b.pos=game.arena().node(game.arena().nearest(game.feet+f*34+bm::Vec{f.z,0,-f.x}*float(i-14)*1.5f));
                b.last=b.pos;b.respawn=0;b.hp=100;
            }
            game.kills+=5;
        }
        unsigned wait=n==3?110:n==4?80:30;
        for(unsigned i=0;i<wait;i++){stage();game.tick(none,1.f/60);}
        if(n==5){
            bm::Input fire{};fire.pad.rt=255;
            game.eye.yaw=.3f;game.eye.pitch=-.42f;
            for(int i=0;i<12;i++){game.hp=100;game.feet={2,0,-100};game.eye.yaw=.3f;game.eye.pitch=-.42f;game.tick(fire,1.f/60);}
        }
    }else if(n==6){
        game.step=game.duration()-1;game.tick(none,1.f/60);game.tick(none,1.f/60);
    }
    printf("Bataille %d: mode %u bots %d score %u-%u streak %u radar %u shells %d\n",n+1,unsigned(game.mode),game.botCount(),
           game.teamScore(true),game.teamScore(false),game.streak,game.radarTime,
           int(game.shells[0].live)+int(game.shells[1].live)+int(game.shells[2].live));
    game.fps=0;
}
void durationFrame(bm::Game& game,int n){
    auto press=[&](uint16_t key){
        bm::Input input{};input.pad.buttons=key;
        game.tick(input,1.f/60);
        game.tick({},1.f/60);
    };
    if(n==0){
        game.openLobby();
        press(bm::Down);press(bm::Down);press(bm::A);
        press(bm::Up);press(bm::Up);
    }else if(n==1){
        press(bm::Right);press(bm::Y);
    }else if(n==2){
        press(bm::Y);press(bm::A);
        for(int i=0;i<60;i++)game.tick({},1.f/60);
    }else if(n==3){
        press(bm::Start);press(bm::B);press(bm::Right);press(bm::A);
        game.points[0]=1024;game.points[1]=987;
    }
}
void lobbyFrame(bm::Game& game,int n){
    auto press=[&](uint16_t key,int hold=1){
        bm::Input input{};input.pad.buttons=key;
        for(int i=0;i<hold;i++)game.tick(input,1.f/60);
        game.tick({},1.f/60);
    };
    auto wait=[&](int ticks){for(int i=0;i<ticks;i++)game.tick({},1.f/60);};
    bm::Input forward{};forward.pad.ly=32767;
    switch(n){
        case 0:game.screen=bm::Screen::Lobby;game.xp=2350;wait(2);break;
        case 1:press(bm::Down);press(bm::Down);press(bm::Down);press(bm::A);press(bm::Right);press(bm::Right);press(bm::Right);break;
        case 2:press(bm::Down);press(bm::Right);break;
        case 3:press(bm::A);press(bm::Up);press(bm::Up);press(bm::A);break;
        case 4:press(bm::A);
            for(int i=0;i<100;i++)game.tick(forward,1.f/60);
            break;
        case 5:game.loadout[0]=0;game.recharge[0]=0;press(bm::LB);wait(3);break;
        case 6:game.loadout[1]=3;game.recharge[1]=0;wait(40);press(bm::RB);wait(24);break;
        case 7:game.active[3]=0;game.loadout[0]=2;game.recharge[0]=0;press(bm::LB);wait(40);break;
        case 8:game.active[2]=0;game.loadout[1]=1;game.recharge[1]=0;press(bm::RB);wait(7);break;
        case 9:game.loadout[0]=4;game.recharge[0]=0;wait(30);press(bm::LB);wait(10);break;
        case 10:{
            bm::Game fresh;fresh.mode=bm::Mode::Explore;game=fresh;press(bm::A);
            game.eye.yaw=.6f;game.eye.pitch=-.05f;
            press(bm::B,34);wait(20);
            break;
        }
        case 11:{
            // Vault a jersey barrier standing alone south of the quay.
            press(bm::B);wait(20);
            game.feet={3,0,-26.2f};game.velocity={};game.eye.yaw=0;game.eye.pitch=-.1f;
            bm::Input go{};go.pad.ly=32767;go.pad.buttons=bm::A;
            game.tick(go,1.f/60);go.pad.buttons=0;
            for(int i=0;i<11;i++)game.tick(go,1.f/60);
            break;
        }
        case 12:{
            // Pull up onto a 2.58 m container block, then look along its roof.
            wait(30);
            game.feet={-9,0,38.4f};game.velocity={};game.eye.yaw=0;game.eye.pitch=.1f;
            bm::Input go{};go.pad.ly=32767;go.pad.buttons=bm::A;
            game.tick(go,1.f/60);go.pad.buttons=0;
            for(int i=0;i<60;i++)game.tick(go,1.f/60);
            game.eye.pitch=-.18f;game.eye.yaw=.5f;
            wait(10);
            break;
        }
        case 13:{
            // Run off the roof, jump and fire the exosuit jump at the top of the arc.
            bm::Input go{};go.pad.ly=32767;
            game.eye.yaw=0;game.eye.pitch=.02f;
            for(int i=0;i<10;i++)game.tick(go,1.f/60);
            go.pad.buttons=bm::A;game.tick(go,1.f/60);go.pad.buttons=0;
            for(int i=0;i<18;i++)game.tick(go,1.f/60);
            go.pad.buttons=bm::A;game.tick(go,1.f/60);go.pad.buttons=0;
            for(int i=0;i<10;i++)game.tick(go,1.f/60);
            break;
        }
    }
    printf("Salon %d: screen=%u mode=%u stance=%u vault=%u grounded=%d y=%.2f rush=%u wave=%u kills=%u hp=%d\n",n+1,unsigned(game.screen),unsigned(game.mode),
           game.stance,game.vault,int(game.grounded),game.feet.y,game.rush,game.waveAge,game.kills,game.hp);
    game.fps=0;
}
// The harbour master's office on the quay: outside, doors, both rooms, a window vault.
void buildingFrame(bm::Game& game,int n){
    if(n==0){
        bm::Game fresh;fresh.mode=bm::Mode::Explore;game=fresh;
        bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
    }
    constexpr float views[][4]={{-35.5f,-47.5f,-.86f,-.02f},{-45,-43.2f,0,-.04f},{-43.2f,-37.6f,-1.75f,-.06f},
                                {-50.4f,-37,-1.2f,-.08f},{-45,-34,3.14159f,-.1f},{-48,-30.5f,3.14159f,-.05f},{-46,-35.5f,0,0}};
    game.feet={views[n][0],0,views[n][1]};game.velocity={};
    game.eye.yaw=views[n][2];game.eye.pitch=views[n][3];
    for(int i=0;i<25;i++)game.tick({},1.f/60);
    if(n==4){
        // Out through the north-east window: stick forward and A.
        game.eye.yaw=0;game.feet={-45,0,-33.1f};
        bm::Input go{};go.pad.ly=32767;go.pad.buttons=bm::A;
        game.tick(go,1.f/60);go.pad.buttons=0;
        for(int i=0;i<12;i++)game.tick(go,1.f/60);
    }
    if(n==6){
        // A burst into the partition: the holes stay in the plaster.
        game.feet={-46,0,-35.5f};game.eye.yaw=-1.5707963f;game.eye.pitch=-.05f;game.velocity={};
        for(int i=0;i<20;i++)game.tick({},1.f/60);
        bm::Input fire{};fire.pad.rt=255;
        for(int i=0;i<40;i++){game.tick(fire,1.f/60);game.eye.yaw=-1.5707963f+.03f*sinf(i*.7f);game.eye.pitch=-.05f+.02f*cosf(i*.5f);}
        for(int i=0;i<30;i++)game.tick({},1.f/60);
    }
    printf("Batiment %d: feet %.2f %.2f %.2f vault %u roof %.2f\n",n+1,game.feet.x,game.feet.y,game.feet.z,game.vault,game.ceilingAt(game.feet));
    game.fps=0;
}
// Vieux Port: avenue, square, side street, a house outside and in, a warehouse, a match.
void townFrame(bm::Game& game,int n){
    if(n==0){
        bm::Game fresh;fresh.mode=bm::Mode::Explore;fresh.map=3;game=fresh;
        bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
    }
    if(n==6){
        bm::Game fresh;fresh.mode=bm::Mode::Teams;fresh.map=3;game=fresh;
        bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
        bm::Input walk{};walk.pad.ly=26000;
        for(int i=0;i<1200&&game.screen==bm::Screen::Playing;i++)game.tick(i%300<200?walk:bm::Input{},1.f/60);
    }else{
        constexpr float views[][4]={{2,-100,-.08f,.0f},{-9,6,.62f,-.02f},{-50,-20,.12f,0},{-4,-60,-1.2f,.02f},
                                    {-18.5f,-51.5f,1.9f,-.06f},{-84,29,0,.02f}};
        game.feet={views[n][0],0,views[n][1]};game.velocity={};
        game.eye.yaw=views[n][2];game.eye.pitch=views[n][3];
        for(int i=0;i<25;i++)game.tick({},1.f/60);
    }
    printf("Ville %d: feet %.1f %.1f roof %.2f zone kills %u deaths %u\n",n+1,game.feet.x,game.feet.z,game.ceilingAt(game.feet),game.kills,game.deaths);
    game.fps=0;
}
// Éléments: hands, flame on a bot, fireball and blast, chained lightning, ice, enemy bolts.
void elementFrame(bm::Game& game,int n){
    auto keep=[&](){
        for(int i=0;i<game.botCount();i++)if(i!=5&&i!=6&&i!=8){game.bots[i].pos={60,0,-60};}
        game.bots[5].pos={-40,0,77};game.bots[6].pos={-37.5f,0,78.5f};game.bots[8].pos={-35.5f,0,80};
        game.hp=100;game.revive=0;for(auto& m:game.missiles)if(m.owner!=bm::playerId)m.live=false;
    };
    bm::Input fire{};fire.pad.rt=255;
    if(n==0){
        bm::Game fresh;fresh.mode=bm::Mode::Elements;game=fresh;
        bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
        game.feet={-40,0,69};game.eye.yaw=.15f;game.eye.pitch=-.04f;
        for(int i=0;i<30;i++){keep();game.tick({},1.f/60);}
    }else if(n==1){
        for(int i=0;i<26;i++){keep();game.tick(fire,1.f/60);}
    }else if(n==2||n==4||n==6){
        game.tick({},1.f/60);game.energy=100;game.delay=0;
        bm::Input y{};y.pad.buttons=bm::Y;game.tick(y,1.f/60);
        for(auto& b:game.bots){b.hp=100;b.respawn=0;b.burn=0;}
        keep();game.tick(fire,1.f/60);
        for(int i=0;i<(n==2?9:n==4?2:6);i++){keep();game.tick({},1.f/60);}
    }else if(n==3){
        for(int i=0;i<30&&game.blasts[0].age>3&&game.blasts[1].age>3&&game.blasts[2].age>3&&game.blasts[3].age>3;i++){keep();game.tick({},1.f/60);}
        for(int i=0;i<3;i++){keep();game.tick({},1.f/60);}
    }else if(n==5){
        for(int i=0;i<30;i++){keep();game.tick({},1.f/60);}
    }else if(n>=8&&n<=14){
        // The heavy elements: meteor (8, 9), black hole (10, 11, 12), blast (13), quake (14).
        unsigned want=n<=9?4:n<=12?5:n==13?6:7;
        if(n==8||n==10||n==13||n==14){
            bm::Game fresh;fresh.mode=bm::Mode::Elements;game=fresh;
            bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
            game.feet={-40,0,69};game.eye.yaw=.15f;game.eye.pitch=n==8?-.06f:-.04f;
            for(int i=0;i<20;i++){keep();game.tick({},1.f/60);}
            if(n==13||n==14){
                // Up close for the blast and the quake.
                game.bots[5].pos={-39.6f,0,73};game.bots[6].pos={-37.8f,0,74};game.bots[8].pos={-41.5f,0,74.5f};
            }
            game.element=want;game.energy=100;game.delay=0;
            game.tick(fire,1.f/60);
        }
        unsigned wait=n==8?46:n==9?30:n==10?60:n==11?70:n==12?60:n==13?4:12;
        for(unsigned i=0;i<wait;i++){
            game.hp=100;game.revive=0;
            if(n==8)game.eye.pitch=.28f;else if(n==9)game.eye.pitch=-.04f;
            if(n<13)keep();
            game.tick({},1.f/60);
        }
    }else if(n==15){
        // The team size on the settings screen: Elements, 12 VS 12.
        bm::Game fresh;fresh.mode=bm::Mode::Elements;fresh.crew=12;fresh.row=6;game=fresh;
    }else{
        // A match in town: enemy fire bolts in the rain.
        bm::Game fresh;fresh.mode=bm::Mode::Elements;fresh.map=3;game=fresh;
        bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
        bm::Input walk{};walk.pad.ly=26000;
        for(int i=0;i<1300&&game.screen==bm::Screen::Playing;i++)game.tick(i%300<200?walk:bm::Input{},1.f/60);
    }
    printf("Elements %d: element %u energy %.0f kills %u\n",n+1,game.element,game.energy,game.kills);
    game.fps=0;
}
// Twelve weapons in the hands, six new ones in the armory, a rocket and its blast.
void weaponFrame(bm::Game& game,int n){
    const bm::Game initial;
    auto settle=[&](int ticks){for(int i=0;i<ticks;i++)game.tick({},1.f/60);};
    if(n<12){
        game=initial;game.mode=bm::Mode::Explore;game.gun=n;
        bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
        game.feet={6,0,-6};game.eye.yaw=.35f;game.eye.pitch=-.03f;
        settle(30);
        if(n==6||n==7){bm::Input aim{};aim.pad.lt=255;for(int i=0;i<40;i++)game.tick(aim,1.f/60);}
    }else if(n<18){
        game=initial;game.gun=n-6;game.row=1;
    }else if(n==18){
        game=initial;game.mode=bm::Mode::Explore;game.gun=11;
        bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
        game.feet={6,0,-12};game.eye.yaw=.35f;game.eye.pitch=-.17f;
        settle(30);
        bm::Input fire{};fire.pad.rt=255;game.tick(fire,1.f/60);
        for(int i=0;i<40&&game.blasts[0].age>3;i++){game.tick({},1.f/60);game.eye.pitch=.02f;}
    }else if(n==19){
        settle(8);
    }else if(n==20){
        // Frag cooking in the left hand.
        game=initial;game.mode=bm::Mode::Explore;game.gun=0;
        bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
        game.feet={6,0,-12};game.eye.yaw=.35f;game.eye.pitch=-.05f;settle(20);
        bm::Input up{};up.pad.buttons=bm::Up;
        for(int i=0;i<40;i++)game.tick(up,1.f/60);
    }else if(n==21){
        for(int i=0;i<200&&game.blasts[0].age>4;i++){game.tick({},1.f/60);game.eye.pitch=-.05f;}
    }else if(n==23){
        // A match: the medical kit cache and a dropped ammunition can in view.
        game=initial;game.mode=bm::Mode::Teams;
        bm::Input start{};start.pad.buttons=bm::A;game.tick(start,1.f/60);
        auto& kitBox=game.pickups[12];
        kitBox.kind=2;
        game.feet=kitBox.pos+bm::Vec{.5f,0,-2.2f};game.eye.yaw=-.32f;game.eye.pitch=-.45f;
        game.drop(kitBox.pos+bm::Vec{1.1f,0,.4f},0);
        game.drop(kitBox.pos+bm::Vec{-1.1f,0,.5f},60);
        for(auto& b:game.bots)b.pos={60,0,-60};
        game.hp=45;
        settle(2);
    }else if(n==24){
        bm::Input walk{};walk.pad.ly=32767;
        for(int i=0;i<60&&!game.notice;i++){game.tick(walk,1.f/60);for(auto& b:game.bots)b.pos={60,0,-60};}
        settle(10);
    }else{
        settle(60);
        bm::Input down{};down.pad.buttons=bm::Down;
        game.eye.pitch=-.3f;game.tick(down,1.f/60);game.tick({},1.f/60);game.eye.pitch=-.05f;
        for(int i=0;i<120&&!game.flashed;i++)game.tick({},1.f/60);
        settle(30);
    }
    printf("Armes %d: gun=%u ammo=%u blasts=%u/%u\n",n+1,game.gun,game.ammo,game.blasts[0].age,game.blasts[1].age);
    game.fps=0;
}
void arsenalFrame(bm::Game& game,int n){
    const bm::Game initial;
    game=initial;
    game.mode=bm::Mode::Explore;
    game.gun=3+n%3;
    game.map=n%2;
    if(n>=6){game.row=1;return;}
    bm::Input start{};start.pad.buttons=bm::A;
    game.tick(start,1.f/60);
    const bm::Camera views[]={{{44,1.7f,-21},.22f,.13f},{{40,1.7f,5},.47f,.025f},
        {{-40,1.7f,76},-.94f,.13f},{{42,1.7f,10},.68f,-.08f},
        {{-37,1.7f,-50},.78f,.06f},{{7,1.7f,72},-.49f,.03f}};
    game.eye=views[n];
    game.feet={game.eye.pos.x,0,game.eye.pos.z};
    if(n>=3){
        bm::Input in{};in.pad.rt=255;
        game.tick(in,1.f/60);
        for(int i=0;i<(n==3?18:3);++i)game.tick({},1.f/60);
    }
}
bool play(bool replay,bool combat,bool review,bool modes,bool tour,bool front,bool polar,bool arsenal,bool patrol){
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
    SDL_AudioSpec format{};
    format.freq=48000;format.channels=2;format.format=AUDIO_F32SYS;
    format.samples=512;format.callback=audioCallback;
    SDL_AudioDeviceID device=0;
    if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){
        device=SDL_OpenAudioDevice(nullptr,0,&format,nullptr,0);
        if(device)SDL_PauseAudioDevice(device,0);
    }
    if(!device)fprintf(stderr,"Audio: %s\n",SDL_GetError());
    bm::Game game{};
    if(!replay)game.openLobby();
    uint64_t previous=SDL_GetPerformanceCounter();
    bool ok=true;
    int index=0;
    if(replay&&!review&&!modes&&!tour&&!front&&!polar&&!arsenal&&!patrol){
        auto screenShot=[&](int i){
            bm::rendererBegin();
            SDL_FillRect(screen,nullptr,0);
            game.draw(text);
            bm::composite(screen->pixels);
            return snapshot(-i,combat);
        };
        game.mode=combat?bm::Mode::Free:bm::Mode::Range;
        if(!screenShot(1))return false;
        replayFrame(game,0);
        bm::Input control{};
        control.pad.buttons=bm::Start;
        game.tick(control,1.f/60);
        if(game.screen!=bm::Screen::Pause||!screenShot(2))return false;
        game.tick({},1.f/60);
        game.tick(control,1.f/60);
        control.pad.buttons=0;
        control.pad.rt=255;
        for(unsigned i=0;i<game.duration();i++)game.tick(control,1.f/60);
        if(game.screen!=bm::Screen::Score||(!combat&&!game.score)||!screenShot(3))return false;
        printf("UI: menu, pause, score=%u, audio device=%s\n",game.score,device?"open":"unavailable");
        const bm::Game initial;
        game=initial;game.mode=combat?bm::Mode::Free:bm::Mode::Range;
    }
    while(!game.quit){
        bm::Input input{};
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT)game.quit=true;
            if(e.type==SDL_CONTROLLERDEVICEADDED&&!pad)pad=SDL_GameControllerOpen(e.cdevice.which);
            if(e.type==SDL_CONTROLLERDEVICEREMOVED&&pad&&!SDL_GameControllerGetAttached(pad)){
                SDL_GameControllerClose(pad);
                pad=nullptr;
                if(game.screen==bm::Screen::Playing)game.screen=bm::Screen::Pause;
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
        if(k[SDL_SCANCODE_W])p.ly=32767;
        if(k[SDL_SCANCODE_S])p.ly=-32767;
        if(k[SDL_SCANCODE_A])p.lx=-32767;
        if(k[SDL_SCANCODE_D])p.lx=32767;
        if(k[SDL_SCANCODE_UP])p.buttons|=bm::Up;
        if(k[SDL_SCANCODE_DOWN])p.buttons|=bm::Down;
        if(k[SDL_SCANCODE_LEFT])p.buttons|=bm::Left;
        if(k[SDL_SCANCODE_RIGHT])p.buttons|=bm::Right;
        if(k[SDL_SCANCODE_BACKSPACE])p.buttons|=bm::B;
        if(k[SDL_SCANCODE_SPACE]||k[SDL_SCANCODE_RETURN])p.buttons|=bm::A;
        if(k[SDL_SCANCODE_LSHIFT])p.buttons|=bm::LS;
        if(k[SDL_SCANCODE_LCTRL])p.buttons|=bm::B;
        if(k[SDL_SCANCODE_R])p.buttons|=bm::X;
        if(k[SDL_SCANCODE_V])p.buttons|=bm::RS;
        if(k[SDL_SCANCODE_M])p.buttons|=bm::X;
        if(k[SDL_SCANCODE_PAGEUP]||k[SDL_SCANCODE_T]||(buttons&SDL_BUTTON_X2MASK))p.buttons|=bm::RB;
        if(k[SDL_SCANCODE_E]||(buttons&SDL_BUTTON_X1MASK))p.buttons|=bm::LB;
        if(k[SDL_SCANCODE_G])p.buttons|=bm::Up;
        if(k[SDL_SCANCODE_H])p.buttons|=bm::Down;
        if(k[SDL_SCANCODE_PAGEDOWN])p.buttons|=bm::LB;
        if(k[SDL_SCANCODE_P])p.buttons|=bm::Start;
        if(k[SDL_SCANCODE_F])p.buttons|=bm::Y;
        if(k[SDL_SCANCODE_Q])p.buttons|=bm::Back;
        auto now=SDL_GetPerformanceCounter();
        float dt=float(now-previous)/float(SDL_GetPerformanceFrequency());
        previous=now;
        if(replay){
            if(grandRun)grandFrame(game,index);else if(battleRun)battleFrame(game,index);else if(durationRun)durationFrame(game,index);else if(elementRun)elementFrame(game,index);else if(townRun)townFrame(game,index);else if(buildingRun)buildingFrame(game,index);else if(weaponRun)weaponFrame(game,index);else if(lobbyRun)lobbyFrame(game,index);else if(patrol)patrolFrame(game,index);else if(arsenal)arsenalFrame(game,index);else if(polar)polarFrame(game,index);else if(front)frontFrame(game,index);else if(tour)tourFrame(game,index);else if(modes)modeFrame(game,index);else if(review)reviewFrame(game,index);else if(combat)combatFrame(game,index);else replayFrame(game,index);
            if(polar&&(!game.polar()||(index>=6&&!game.control())||
               (index==9&&game.screen!=bm::Screen::Pause)||(index==10&&game.screen!=bm::Screen::Score))){
                fprintf(stderr,"Unexpected Polar state at frame %d\n",index+1);
                ok=false;break;
            }
            if(front&&((index==9&&game.screen!=bm::Screen::Playing)||
               (index==10&&game.screen!=bm::Screen::Pause)||(index==12&&!game.protectionNotice))){
                fprintf(stderr,"Unexpected Royale replay state at frame %d\n",index+1);
                ok=false;break;
            }
            printf("Snapshot %d: tick=%u shots=%u hits=%u score=%u ammo=%u ads=%d reload=%u\n",
                   index+1,game.step,game.shots,game.hits,game.score,game.ammo,int(game.ads*100),game.reload);
        }
        else game.tick(input,dt);
        if(pad&&!replay&&game.screen==bm::Screen::Playing&&game.flash==3)SDL_GameControllerRumble(pad,16000,9000,55);
        bm::rendererBegin();
        SDL_FillRect(screen,nullptr,0);
        game.draw(text);
        bm::composite(screen->pixels);
        if(replay){
            printf("Frame: %u draws %u triangles, texture bytes=%u, mesh bytes=%u\n",
                   bm::scene.draws,bm::scene.submitted,bm::scene.imageBytes,bm::scene.triangles*96);
            ok=bm::scene.submitted<150000&&bm::scene.draws<800&&snapshot(index++,combat,review,modes,tour,front,polar,arsenal,patrol);
            if(!ok||index==(grandRun?14:battleRun?7:durationRun?4:elementRun?16:townRun?7:buildingRun?7:weaponRun?25:lobbyRun?14:patrol?26:arsenal?9:polar?11:front?13:tour?7:6))break;
        }
        SDL_GL_SwapWindow(window);
    }
    printf("Quai 07: %u mesh triangles, %u batches, %d captures\n",bm::scene.triangles,bm::scene.batches,index);
    if(device)SDL_CloseAudioDevice(device);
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
    lobbyRun=argc==2&&!strcmp(argv[1],"--lobby");
    weaponRun=argc==2&&!strcmp(argv[1],"--weapons");
    buildingRun=argc==2&&!strcmp(argv[1],"--building");
    townRun=argc==2&&!strcmp(argv[1],"--town");
    elementRun=argc==2&&!strcmp(argv[1],"--elements");
    durationRun=argc==2&&!strcmp(argv[1],"--duration");
    battleRun=argc==2&&!strcmp(argv[1],"--battle");
    grandRun=argc==2&&!strcmp(argv[1],"--grand");
    const bool patrol=grandRun||battleRun||durationRun||lobbyRun||weaponRun||buildingRun||townRun||elementRun||(argc==2&&!strcmp(argv[1],"--patrol"));
    const bool arsenal=argc==2&&!strcmp(argv[1],"--arsenal");
    const bool polar=argc==2&&!strcmp(argv[1],"--polar");
    const bool front=argc==2&&!strcmp(argv[1],"--front");
    const bool tour=argc==2&&!strcmp(argv[1],"--tour");
    const bool modes=argc==2&&!strcmp(argv[1],"--modes");
    const bool combat=argc==2&&!strcmp(argv[1],"--match");
    const bool review=argc==2&&!strcmp(argv[1],"--review");
    const bool replay=argc==2&&!strcmp(argv[1],"--replay");
    bool ok=screen && (argc==2&&!strcmp(argv[1],"--capture")?capture(theme):
                      play(combat||review||replay||modes||tour||front||polar||arsenal||patrol,combat,review,modes,tour,front,polar,arsenal,patrol));
    if(!ok)fprintf(stderr,"PC display/input failure: %s\n",SDL_GetError());
    SDL_FreeSurface(screen);
    SDL_Quit();
    return ok?0:1;
}
