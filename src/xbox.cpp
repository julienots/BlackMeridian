#include <cstdio>
#include <cstring>
#include "sound.hpp"
#include <xsdk/audio.h>
#include <xsdk/thread.h>
#include "field.hpp"
#include <time.h>
#include <xsdk/gpu.h>
#include <xsdk/kernel.h>
#include <xsdk/log.h>
#include <xsdk/present.h>
#include <xsdk/text.h>
#include <xsdk/texture.h>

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

int run(const bm::Theme& theme) {
    HANDLE feeder=0;
    if(check("xsdk_audio_open",xsdk_audio_open(0)) &&
       !check("xsdk_thread_create",xsdk_thread_create(&feeder,65536,audioWorker,nullptr)))
        xsdk_audio_close();
    bool vibrating=false;
    bm::Game state{};
    uint32_t previous = ~0u;
    unsigned frame = 0;
    timespec last{};
    clock_gettime(CLOCK_MONOTONIC,&last);

    int result = 0;
    for (;;) {
        timespec now{};
        clock_gettime(CLOCK_MONOTONIC,&now);
        float dt=float(now.tv_sec-last.tv_sec)+float(now.tv_nsec-last.tv_nsec)*1e-9f;
        last=now;
        auto pad=poll(previous);
        if(!pad.connected&&state.screen==bm::Screen::Playing)state.screen=bm::Screen::Pause;
        state.tick({pad},dt);
        bool pulse=state.flash&&state.screen==bm::Screen::Playing&&pad.connected;
        if(vibrating!=pulse){motors(pulse);vibrating=pulse;}
        if(state.quit)break;
        if(frame%300==299)xsdk_log_write("FPS %u draws %u tris %u",state.fps,bm::scene.draws,bm::scene.submitted);
        uint32_t address;
        if (!check("xsdk_present_begin", xsdk_present_begin(&address, 5000))) {
            result = 1;
            break;
        }
        // Resolve clears eDRAM for the next drawing pass, including the first one.
        if (!frame) {
            xsdk_gpu_set_target(bm::width, bm::height);
            xsdk_gpu_resolve(address, bm::width, bm::height, theme.background);
        }
        xsdk_gpu_set_target(bm::width, bm::height);
        bm::rendererBegin();
        state.draw(xsdk_text_draw);
        xsdk_gpu_resolve(address, bm::width, bm::height, theme.background);
        xsdk_present_end();
        if (++frame == 1) xsdk_log_write("J3: first frame queued");
    }

    if(vibrating)motors(false);
    if(feeder){
        check("xsdk_audio_close",xsdk_audio_close());
        const int64_t timeout=-50000000;
        check("audio join",NtWaitForSingleObjectEx(feeder,USER_MODE,0,&timeout));
        NtClose(feeder);
    }
    XsdkPresentStats stats{};
    xsdk_present_stats(&stats);
    xsdk_log_write("J3: queued=%u flips=%u missed=%u", frame, unsigned(stats.flips), unsigned(stats.missed));
    return result;
}
}

int main() {
    xsdk_log_write("BLACK MERIDIAN J3 0.3.0.0");
    bm::Theme theme{};
    if (!bm::loadTheme("game:/assets/theme.bin", theme)) {
        xsdk_log_write("FAIL: game:/assets/theme.bin missing or corrupt");
        return 1;
    }
    if (!check("xsdk_gpu_open", xsdk_gpu_open())) return 1;
    if (!bm::rendererOpen()) {
        xsdk_log_write("FAIL: field renderer or assets/field.bin");
        return 1;
    }
    xsdk_log_write("Meshes: %u triangles, %u batches",bm::scene.triangles,bm::scene.batches);
    int result = 1;
    uint32_t w{}, h{};
    const NTSTATUS display = xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &w, &h);
    if (check("xsdk_present_open", display)) {
        xsdk_log_write("J3: display %ux%u", unsigned(w), unsigned(h));
        if (w == bm::width && h == bm::height && check("xsdk_text_open", xsdk_text_open())) {
            result = run(theme);
            xsdk_text_close();
        }
        xsdk_present_close();
    } else if (display == STATUS_IO_TIMEOUT || display == STATUS_NOT_SUPPORTED) {
        probeOffscreen(theme);
    }
    bm::rendererClose();
    if (!check("xsdk_gpu_close", xsdk_gpu_close())) result = 1;
    return result;
}
