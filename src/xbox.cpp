#include "diagnostic.hpp"
#include <xsdk/gpu.h>
#include <xsdk/kernel.h>
#include <xsdk/log.h>
#include <xsdk/present.h>
#include <xsdk/text.h>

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

int run(const bm::Theme& theme) {
    bm::State state{};
    uint32_t previous = ~0u;
    unsigned frame = 0;
    bool vibrating = false;
    int result = 0;
    for (;;) {
        INPUT_STATE input{};
        const auto rc = XamInputGetState(0, 0, &input);
        if (previous != rc) xsdk_log_write("XamInputGetState port 1: 0x%08X", unsigned(rc));
        previous = rc;
        const auto& g = input.gamepad;
        const unsigned count = state.presses;
        state.update({rc == ERROR_SUCCESS, g.buttons, g.thumb_lx, g.thumb_ly, g.thumb_rx,
                      g.thumb_ry, g.left_trigger, g.right_trigger});
        if (state.quit) break;
        if (state.presses != count) xsdk_log_write("A: %u", state.presses);
        if (vibrating != (state.pulse > 0)) {
            vibrating = state.pulse > 0;
            motors(vibrating);
        }
        uint32_t address;
        if (!check("xsdk_present_begin", xsdk_present_begin(&address, 5000))) {
            result = 1;
            break;
        }
        // Resolve clears eDRAM for the next drawing pass, including the first one.
        if (!frame) xsdk_gpu_resolve(address, bm::width, bm::height, theme.background);
        xsdk_gpu_set_target(bm::width, bm::height);
        bm::draw(state, theme, xsdk_text_draw);
        xsdk_gpu_resolve(address, bm::width, bm::height, theme.background);
        xsdk_present_end();
        if (++frame == 1) xsdk_log_write("J0: first frame queued");
    }
    if (vibrating) motors(false);
    XsdkPresentStats stats{};
    xsdk_present_stats(&stats);
    xsdk_log_write("J0: queued=%u flips=%u missed=%u", frame, unsigned(stats.flips), unsigned(stats.missed));
    return result;
}
}

int main() {
    xsdk_log_write("BLACK MERIDIAN J0 0.1.0.0");
    bm::Theme theme{};
    if (!bm::loadTheme("game:/assets/theme.bin", theme)) {
        xsdk_log_write("FAIL: game:/assets/theme.bin missing or corrupt");
        return 1;
    }
    if (!check("xsdk_gpu_open", xsdk_gpu_open())) return 1;
    int result = 1;
    uint32_t w{}, h{};
    if (check("xsdk_present_open", xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &w, &h))) {
        xsdk_log_write("J0: display %ux%u", unsigned(w), unsigned(h));
        if (w == bm::width && h == bm::height && check("xsdk_text_open", xsdk_text_open())) {
            result = run(theme);
            xsdk_text_close();
        }
        xsdk_present_close();
    }
    if (!check("xsdk_gpu_close", xsdk_gpu_close())) result = 1;
    return result;
}
