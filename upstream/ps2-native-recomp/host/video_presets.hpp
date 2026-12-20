#pragma once

// The choices of the quick menu's two video rows: the game window's client size and the game's own resolution.
// The window size and the game resolution are separate: for example a 1440 x 900 window can show 1280 x 720 game
// resolution (the "2x" inner resolution of the console's picture). Sizes are in window pixels (points on high-DPI screens).

#include <climits>
#include <cstdlib>
#include <string>

namespace videopreset {

struct Size {
    int width, height;
};

// Common window sizes of laptop and desktop screens, from small to large. 960 x 720 is the 4:3 default of the console's
// picture; 1366 x 768, 1440 x 900, 1600 x 900 and 1920 x 1080 are common laptop screens; 2560 x 1440, 3440 x 1440 and
// 3840 x 2160 are common desktop screens. The player can always resize the window by its border too.
inline constexpr Size kWindowSizes[] = {
    {960, 720},   {1024, 768},  {1280, 720},  {1280, 800},  {1280, 1024}, {1366, 768},  {1440, 900},
    {1536, 864},  {1600, 900},  {1600, 1200}, {1680, 1050}, {1920, 1080}, {1920, 1200}, {2560, 1080},
    {2560, 1440}, {2560, 1600}, {3440, 1440}, {3840, 2160}, {3840, 2400},
};
inline constexpr int kWindowSizeCount = static_cast<int>(sizeof(kWindowSizes) / sizeof(kWindowSizes[0]));

// The game's inner resolution choices. The console draws at 640 x 448 (NTSC) or 640 x 512 (PAL); the emulator scales
// that picture by whole numbers 1 to 4. The labels are the usual resolution class of each scale, so 1280 x 720 is 2x
// and 1920 x 1080 is 3x; 4x (2560 x 1792 on a 4:3 console picture) is the 1440p class.
struct GameResolution {
    int width, height;
    int scale;
    const char *label;
};

inline constexpr GameResolution kGameResolutions[] = {
    {640, 480, 1, "640 x 480 (1x)"},
    {1280, 720, 2, "1280 x 720 (2x)"},
    {1920, 1080, 3, "1920 x 1080 (3x)"},
    {2560, 1440, 4, "2560 x 1440 (4x)"},
};
inline constexpr int kGameResolutionCount = static_cast<int>(sizeof(kGameResolutions) / sizeof(kGameResolutions[0]));

inline long long area(const Size &s) { return static_cast<long long>(s.width) * s.height; }

inline int window_size_index(int width, int height) {
    for (int i = 0; i < kWindowSizeCount; ++i)
        if (kWindowSizes[i].width == width && kWindowSizes[i].height == height) return i;
    return -1;
}

inline int nearest_window_size_index(int width, int height) {
    int best = 0;
    long long best_distance = LLONG_MAX;
    for (int i = 0; i < kWindowSizeCount; ++i) {
        const long long distance = std::llabs(area(kWindowSizes[i]) - static_cast<long long>(width) * height);
        if (distance < best_distance) {
            best_distance = distance;
            best = i;
        }
    }
    return best;
}

// Left (-1) and right (+1) from the current window size. A size picked from the list moves to its neighbour with wrap;
// a size typed by dragging the window border moves to the closest preset above or below it.
inline Size step_window_size(int width, int height, int step) {
    if (step == 0) step = 1;
    const int index = window_size_index(width, height);
    if (index >= 0) return kWindowSizes[(index + step % kWindowSizeCount + kWindowSizeCount) % kWindowSizeCount];
    const long long current = static_cast<long long>(width) * height;
    int pick = -1;
    for (int i = 0; i < kWindowSizeCount; ++i) {
        const long long a = area(kWindowSizes[i]);
        if (step > 0 ? a <= current : a >= current) continue;
        if (pick < 0 || (step > 0 ? a < area(kWindowSizes[pick]) : a > area(kWindowSizes[pick]))) pick = i;
    }
    if (pick >= 0) return kWindowSizes[pick];
    return step > 0 ? kWindowSizes[0] : kWindowSizes[kWindowSizeCount - 1];
}

inline const char *game_res_label(int scale) {
    for (int i = 0; i < kGameResolutionCount; ++i)
        if (kGameResolutions[i].scale == scale) return kGameResolutions[i].label;
    return kGameResolutions[0].label;
}

inline int step_game_scale(int scale, int step) {
    if (step == 0) step = 1;
    int index = 0;
    for (int i = 0; i < kGameResolutionCount; ++i)
        if (kGameResolutions[i].scale == scale) index = i;
    return kGameResolutions[(index + step % kGameResolutionCount + kGameResolutionCount) % kGameResolutionCount].scale;
}

// Window size that starts a run: the one saved in keys.ini, else the old default of the console's picture aspect.
inline Size initial_window_size(bool widescreen, int saved_width, int saved_height) {
    if (saved_width >= 320 && saved_height >= 240) return {saved_width, saved_height};
    return {widescreen ? 1280 : 960, 720};
}

}  // namespace videopreset
