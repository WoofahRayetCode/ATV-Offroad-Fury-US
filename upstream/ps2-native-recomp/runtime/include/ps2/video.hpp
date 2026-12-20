#pragma once
#include <cstdint>

namespace ps2 {
// Display-only options, independent of emulated GS state and save states.
// bit 0: edge antialiasing.
// bit 2: sharp enlargement (cubic plus light contrast-adaptive sharpening), the other two bits are not used with it.
// bit 1: soft enlargement (a smooth blend everywhere) instead of the sharp one (hard pixels, only their borders blend).
// bit 3: stretch the picture to the whole window (no black bars); off keeps the 4:3 or 16:9 shape in the middle.
constexpr std::uint32_t kVideoOptionStretch = 1u << 3;
void set_video_options(std::uint32_t options);
std::uint32_t video_options();
void set_video_scale(std::uint32_t scale);
std::uint32_t video_scale();

// Where the game's picture sits in the window: the whole window when stretch is on, else the picture's shape (16:9 or 4:3) in the middle.
struct PresentRect {
    float x, y, width, height;
};
inline PresentRect present_rect(std::uint32_t surface_width, std::uint32_t surface_height, bool widescreen, std::uint32_t options) {
    const float sw = static_cast<float>(surface_width), sh = static_cast<float>(surface_height);
    if ((options & kVideoOptionStretch) != 0) return {0.0f, 0.0f, sw, sh};
    const float aspect = widescreen ? 16.0f / 9.0f : 4.0f / 3.0f;
    const float vw = sw < sh * aspect ? sw : sh * aspect;
    const float vh = vw / aspect;
    return {(sw - vw) * 0.5f, (sh - vh) * 0.5f, vw, vh};
}
}
