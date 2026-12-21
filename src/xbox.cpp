#include <cstdio>
#include <cstring>
#include "sound.hpp"
#include <xsdk/audio.h>
#include <xsdk/thread.h>
#include "field.hpp"
#include "xenos.hpp"
#include <time.h>
#include <xsdk/gpu.h>
#include <xsdk/kernel.h>
#include <xsdk/log.h>
#include <xsdk/present.h>
#include <xsdk/text.h>
#include <xsdk/texture.h>
extern "C" {
#include "gpu_private.h"
}

namespace {
static_assert(unsigned(bm::A) == INPUT_GAMEPAD_A && unsigned(bm::Back) == INPUT_GAMEPAD_BACK &&
              unsigned(bm::RS) == INPUT_GAMEPAD_RIGHT_THUMB && unsigned(bm::X) == INPUT_GAMEPAD_X);
bool check(const char* function, NTSTATUS status) {
    if (NT_SUCCESS(status)) return true;
    xsdk_log_write("FAIL: %s 0x%08X", function, unsigned(status));
    return false;
}

void motors(bool on) {
    INPUT_VIBRATION v{};
    if (on) {
        v.left_motor_speed = 0x5000;
        v.right_motor_speed = 0x2800;
    }
    const auto rc = XamInputSetState(0, 0, &v);
    if (rc != ERROR_SUCCESS) xsdk_log_write("XamInputSetState 0x%08X", unsigned(rc));
}

bm::Pad poll(uint32_t& previous) {
    INPUT_STATE input{};
    const auto rc = XamInputGetState(0, 0, &input);
    if (previous != rc) xsdk_log_write("XamInputGetState port 1: 0x%08X", unsigned(rc));
    previous = rc;
    const auto& g = input.gamepad;
    return {rc == ERROR_SUCCESS, g.buttons, g.thumb_lx, g.thumb_ly, g.thumb_rx,
            g.thumb_ry, g.left_trigger, g.right_trigger};
}

// A failed display still leaves an open GPU on which we can diagnose text and input.
// Never report successful presentation from this path.
void probeOffscreen(const bm::Theme& theme) {
    bm::Game state{};
    uint32_t previous = ~0u;
    state.tick({poll(previous)},0);
    bm::Input start{};
    start.pad.buttons=bm::A;
    state.tick(start,0);
    state.tick({},1.f/60);
    if (!check("xsdk_text_open", xsdk_text_open())) return;
    XsdkTexture frame{};
    if (check("xsdk_texture_create", xsdk_texture_create(
            &frame, XSDK_FORMAT_R8G8B8A8, bm::width, bm::height, 1, true))) {
        xsdk_gpu_set_target(bm::width, bm::height);
        xsdk_gpu_resolve_texture(&frame, theme.background);
        xsdk_gpu_set_target(bm::width, bm::height);
        bm::rendererBegin();
        state.draw(xsdk_text_draw);
        xsdk_gpu_resolve_texture(&frame, theme.background);
        if (check("xsdk_gpu_wait", xsdk_gpu_wait(xsdk_gpu_fence(), 5000))) {
            uint32_t row[bm::width];
            uint32_t hash = bm::hashSeed;
            const char* path=xsdk_log_path();
            FILE* evidence=path&&strncmp(path,"cache:",6)==0?fopen("cache:/meridian-probe.ppm","wb"):nullptr;
            if(evidence)fprintf(evidence,"P6\n1280 720\n255\n");
            for (int y = 0; y < bm::height; ++y) {
                xsdk_texture_download_rows(&frame, 0, y, 1, row, sizeof row);
                unsigned char rgb[bm::width*3];
                unsigned k=0;
                for (auto rgba : row){
                    hash=bm::hashPixel(hash,rgba>>8);
                    rgb[k++]=rgba>>24;
                    rgb[k++]=rgba>>16;
                    rgb[k++]=rgba>>8;
                }
                if(evidence&&fwrite(rgb,1,sizeof rgb,evidence)!=sizeof rgb){
                    fclose(evidence);evidence=nullptr;
                }
            }
            if(evidence&&fclose(evidence)==0)xsdk_log_write("cache:/meridian-probe.ppm");
            xsdk_log_write("Offscreen RGB-1280x720 %08X", unsigned(hash));
            xsdk_texture_free(&frame);
        }
    }
    xsdk_text_close();
}

uint32_t audioWorker(void*){
    for(;;){
        float* frame;
        auto status=xsdk_audio_next_frame(100,&frame);
        if(status==STATUS_IO_TIMEOUT)continue;
        if(status!=STATUS_SUCCESS)return 0;
        bm::mix(frame,XSDK_AUDIO_FRAME_SAMPLES,true);
        xsdk_audio_queue_frame();
    }
}

// Native presentation always takes precedence. The VdSwap-only test path needs
// an explicit opt-in beside the XEX and is never enabled in the Aurora ZIP.
struct Video {
    uint32_t width{}, height{};
    volatile uint32_t* emulated[2]{};
    unsigned index{};
    bool native{},probe{},wide{};

    bool scaled() const { return width!=bm::width || height!=bm::height; }

    bool open() {
        VIDEO_MODE mode{};
        VdQueryVideoMode(&mode);
        wide=mode.is_widescreen;
        xsdk_log_write("Output %ux%u wide=%u interlaced=%u",unsigned(mode.display_width),
            unsigned(mode.display_height),unsigned(wide),unsigned(mode.is_interlaced));
        auto status=xsdk_present_open(XSDK_DISPLAY_720P,2,1,&width,&height);
        native=NT_SUCCESS(status);
        if(native) {
            xsdk_log_write("Display: %ux%u",unsigned(width),unsigned(height));
            // xsdk_gpu_resolve needs 32-pixel pitch alignment. Keep colour
            // and depth inside eDRAM even for unexpected kernel modes.
            if(width>=512 && height>=360 && width<=1280 && height<=720 && width%32==0)
                return true;
            xsdk_log_write("FAIL: unsupported output, select 720p");
            return false;
        }
        check("xsdk_present_open",status);
        if(status!=STATUS_IO_TIMEOUT && status!=STATUS_NOT_SUPPORTED)return false;
        FILE* file=fopen("game:/xenia.txt","rb");
        if(!file){probe=true;return false;}
        const bool sd=fgetc(file)=='4';
        fclose(file);
        width=sd?640:bm::width;
        height=sd?480:bm::height;
        xsdk_log_write("Xenia test: VdSwap only, no hardware scanout");
        for(auto& buffer:emulated) {
            buffer=xsdk_gpu_alloc(xsdk_gpu_resolve_bytes(width,height));
            if(!buffer){xsdk_log_write("FAIL: Xenia front buffer");return false;}
        }
        return true;
    }

    bool begin(uint32_t& address) {
        if(native)return check("xsdk_present_begin",xsdk_present_begin(&address,5000));
        address=xsdk_gpu_address(emulated[index]);
        return true;
    }

    bool end() {
        if(native) {
            xsdk_present_end();
            return true;
        }
        GpuSurface system{};
        // A true return indicates that XAM replaced the surface for the Guide.
        xsdk_gpu_swap(emulated[index],width,height,&system);
        index^=1;
        return check("Xenia fence",xsdk_gpu_wait(xsdk_gpu_fence(),5000));
    }

    void close() {
        if(native)xsdk_present_close();
        for(auto* buffer:emulated)if(buffer)xsdk_gpu_free(buffer);
    }

    bool message(const char* line) {
        uint32_t address;
        if(!begin(address))return false;
        xsdk_gpu_set_target(width,height);
        xsdk_gpu_resolve(address,width,height,0xff0c1319);
        xsdk_gpu_set_target(width,height);
        const int scale=width>=1000?2:1;
        xsdk_text_draw(width/10,height*4/10,2*scale,0xffe3e9e7,"BLACK MERIDIAN");
        xsdk_text_draw(width/10,height*6/10,scale,0xffffad52,line);
        xsdk_gpu_resolve(address,width,height,0xff0c1319);
        return end();
    }
};

int run(Video& video,const bm::Theme& theme) {
    HANDLE feeder=0;
    if(check("xsdk_audio_open",xsdk_audio_open(0)) &&
       !check("xsdk_thread_create",xsdk_thread_create(&feeder,65536,audioWorker,nullptr)))
        xsdk_audio_close();
    bool vibrating=false;
    bm::Game state{};
    state.openLobby();
    uint32_t previous = ~0u;
    unsigned frame = 0;
    uint32_t systemDraws=0;
    timespec last{};
    clock_gettime(CLOCK_MONOTONIC,&last);

    int result = 0;
    for (;;) {
        timespec now{};
        clock_gettime(CLOCK_MONOTONIC,&now);
        float dt=float(now.tv_sec-last.tv_sec)+float(now.tv_nsec-last.tv_nsec)*1e-9f;
        last=now;
        const auto before=state.screen;
        auto pad=poll(previous);
        if(!pad.connected&&state.screen==bm::Screen::Playing)state.screen=bm::Screen::Pause;
        state.tick({pad},dt);
        if(before!=state.screen || state.quit)
            xsdk_log_write("Screen=%u mode=%u review=%u shots=%u quit=%u gun=%u x=%d z=%d map=%u minutes=%u",unsigned(state.screen),
                unsigned(state.mode),unsigned(state.review),state.shots,unsigned(state.quit),state.gun,int(state.feet.x),int(state.feet.z),state.mapIndex(),state.minutes);
        bool pulse=state.flash&&state.screen==bm::Screen::Playing&&pad.connected;
        if(vibrating!=pulse){motors(pulse);vibrating=pulse;}
        if(state.quit)break;
        if(frame%300==299) {
            XsdkPresentStats stats{};
            if(video.native)xsdk_present_stats(&stats);
            xsdk_log_write("FPS %u draws %u tris %u flips %u missed %u",state.fps,
                bm::scene.draws,bm::scene.submitted,unsigned(stats.flips),unsigned(stats.missed));
        }
        uint32_t address;
        if (!video.begin(address)) {
            result = 1;
            break;
        }
        // Resolve clears eDRAM for the next drawing pass, including the first one.
        // The dashboard Guide may overwrite both colour and depth in eDRAM.
        XsdkGpuStats gpu{};
        xsdk_gpu_stats(&gpu);
        if(video.scaled())bm::clearScene(theme.background);
        else if (!frame || systemDraws!=gpu.system_draws) {
            xsdk_gpu_set_target(bm::width, bm::height);
            xsdk_gpu_resolve(address, bm::width, bm::height, theme.background);
        }
        systemDraws=gpu.system_draws;
        xsdk_gpu_set_target(bm::width, bm::height);
        bm::rendererBegin();
        state.draw(xsdk_text_draw);
        if(video.scaled())bm::scaleScene(address,video.width,video.height,video.wide);
        else xsdk_gpu_resolve(address, bm::width, bm::height, theme.background);
        if(!video.end()){result=1;break;}
        if (++frame == 1) xsdk_log_write("J3: first frame queued");
        if(frame==2 && video.native) {
            XsdkPresentStats stats{};
            xsdk_present_stats(&stats);
            xsdk_log_write("J3: startup flips=%u",unsigned(stats.flips));
        }
    }

    if(vibrating)motors(false);
    if(feeder){
        check("xsdk_audio_close",xsdk_audio_close());
        const int64_t timeout=-50000000;
        check("audio join",NtWaitForSingleObjectEx(feeder,USER_MODE,0,&timeout));
        NtClose(feeder);
    }
    if(!video.native){xsdk_log_write("Xenia frames=%u",frame);return result;}
    XsdkPresentStats stats{};
    xsdk_present_stats(&stats);
    xsdk_log_write("J3: queued=%u flips=%u missed=%u", frame, unsigned(stats.flips), unsigned(stats.missed));
    return result;
}
}

int main() {
    xsdk_log_write("BLACK MERIDIAN J3 0.5.4.0");
    if (!check("xsdk_gpu_open", xsdk_gpu_open())) return 1;
    Video video{};
    bm::Theme theme{};
    int result=1;
    if(video.open()) {
        if(check("xsdk_text_open",xsdk_text_open())) {
            if(video.message("Chargement du Quai 07...")) {
                xsdk_log_write("Loading game:/assets/");
                const char* error=nullptr;
                if(!bm::loadTheme("game:/assets/theme.bin",theme))
                    error="Erreur assets/theme.bin - recopier le dossier";
                else if(!bm::rendererOpen())
                    error="Erreur rendu ou assets/field.bin - voir le log";
                else if(video.scaled() && !bm::openScaler())
                    error="Choisir la sortie 720p dans les parametres";
                if(error) {
                    xsdk_log_write("FAIL: %s",error);
                    if(video.message(error))xsdk_thread_sleep(8000);
                } else {
                    xsdk_log_write("Meshes: %u triangles, %u batches, %u MB meshes, %u MB textures",bm::scene.triangles,bm::scene.batches,
                                   unsigned(bm::scene.triangles*3ull*sizeof(bm::Vertex)>>20),bm::scene.imageBytes>>20);
                    result=run(video,theme);
                }
            }
            xsdk_text_close();
        }
    } else if(video.probe &&
              bm::loadTheme("game:/assets/theme.bin",theme) && bm::rendererOpen()) {
        probeOffscreen(theme);
    }
    video.close();
    bm::rendererClose();
    if (!check("xsdk_gpu_close", xsdk_gpu_close())) result = 1;
    return result;
}
