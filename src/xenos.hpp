#pragma once
#include <stdint.h>

namespace bm {
// Only used when xsdk keeps the kernel resolution on interlaced outputs.
bool openScaler();
void clearScene(uint32_t background);
void scaleScene(uint32_t address, uint32_t width, uint32_t height, bool wide);
}
