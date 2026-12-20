// The quick menu's window size and game resolution rows, and the lists of common laptop and desktop sizes they step
// through. No game and no window are needed.
#include "quickmenu.hpp"
#include "video_presets.hpp"
#include "ps2/video.hpp"

#include <cmath>
#include <cstdio>
#include <string>

namespace {
int failed = 0;
void check(bool ok, const char *what) {
    if (!ok) {
        ++failed;
        std::printf("FAIL: %s\n", what);
    }
}
}  // namespace

int main() {
    check(videopreset::window_size_index(1440, 900) >= 0, "1440 x 900 window is in the list");
    for (const auto &size : {videopreset::Size{1366, 768}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}}) {
        const bool found = videopreset::window_size_index(size.width, size.height) >= 0;
        check(found, (std::to_string(size.width) + " x " + std::to_string(size.height) + " window is in the list").c_str());
    }
    const videopreset::Size default_wide = videopreset::initial_window_size(true, 0, 0);
    const videopreset::Size default_four_three = videopreset::initial_window_size(false, 0, 0);
    check(default_wide.width == 1280 && default_wide.height == 720, "default widescreen window");
    check(default_four_three.width == 960 && default_four_three.height == 720, "default 4:3 window");
    const videopreset::Size saved = videopreset::initial_window_size(false, 1440, 900);
    check(saved.width == 1440 && saved.height == 900, "saved window size starts the next run");
    const videopreset::Size next = videopreset::step_window_size(1440, 900, 1);
    const videopreset::Size prev = videopreset::step_window_size(1440, 900, -1);
    check(next.width == 1536 && next.height == 864, "right steps to the next window size");
    check(prev.width == 1366 && prev.height == 768, "left steps to the previous window size");
    const videopreset::Size wrap = videopreset::step_window_size(960, 720, -1);
    check(wrap.width == videopreset::kWindowSizes[videopreset::kWindowSizeCount - 1].width, "window sizes wrap at the ends");
    const videopreset::Size custom = videopreset::step_window_size(1500, 950, 1);
    check(custom.width == 1600 && custom.height == 900, "a dragged window steps to the next preset above it");

    // Where the game picture sits in the window: stretch fills the whole window, off keeps the 4:3 or 16:9 shape.
    const auto same_rect = [](const ps2::PresentRect &r, float x, float y, float w, float h) {
        return std::fabs(r.x - x) < 0.01f && std::fabs(r.y - y) < 0.01f && std::fabs(r.width - w) < 0.01f && std::fabs(r.height - h) < 0.01f;
    };
    const auto full = [&](int w, int h, bool wide) {
        return same_rect(ps2::present_rect(static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), wide, ps2::kVideoOptionStretch), 0.0f, 0.0f,
                         static_cast<float>(w), static_cast<float>(h));
    };
    check(full(1280, 720, true) && full(1280, 720, false) && full(1500, 950, false) && full(1920, 1200, true),
          "stretch fills every window shape with no black border");
    check(same_rect(ps2::present_rect(1280, 720, false, 0), 160.0f, 0.0f, 960.0f, 720.0f), "stretch off keeps 4:3 in a 16:9 window");
    check(same_rect(ps2::present_rect(1280, 720, true, 0), 0.0f, 0.0f, 1280.0f, 720.0f), "stretch off fills a 16:9 window in 16:9");
    check(same_rect(ps2::present_rect(1440, 900, true, 0), 0.0f, 45.0f, 1440.0f, 810.0f), "stretch off keeps 16:9 in a 16:10 window");
    check(same_rect(ps2::present_rect(1440, 900, false, 0), 120.0f, 0.0f, 1200.0f, 900.0f), "stretch off keeps 4:3 in a 16:10 window");

    check(std::string(videopreset::game_res_label(2)) == "1280 x 720 (2x)", "game res 2x is labelled 1280 x 720");
    check(std::string(videopreset::game_res_label(3)) == "1920 x 1080 (3x)", "game res 3x is labelled 1920 x 1080");
    check(videopreset::step_game_scale(2, 1) == 3 && videopreset::step_game_scale(4, 1) == 1 && videopreset::step_game_scale(1, -1) == 4,
          "game res steps and wraps through 1x to 4x");
    for (int scale = 1; scale <= 4; ++scale) {
        bool found = false;
        for (int i = 0; i < videopreset::kGameResolutionCount; ++i)
            if (videopreset::kGameResolutions[i].scale == scale) found = true;
        check(found, "every inner scale 1x to 4x has a game res preset");
    }

    quickmenu::Menu menu;
    menu.open();
    menu.move(4);
    check(menu.side() == quickmenu::Command::window_size, "the fourth row after Resume is Window size");
    menu.move(1);
    check(menu.side() == quickmenu::Command::game_res, "the next row is Game res");
    quickmenu::Values values;
    values.window_width = 1440;
    values.window_height = 900;
    values.scale_next = 2;
    quickmenu::Picture picture;
    menu.draw(1440, 900, values, picture);
    check(picture.width > 0 && picture.height > 0 && picture.width <= 1440 && picture.height <= 900, "the menu draws inside a 1440 x 900 window");
    menu.open();
    menu.move(8);
    check(menu.side() == quickmenu::Command::widescreen, "row 8 is Widescreen");
    menu.move(1);
    check(menu.side() == quickmenu::Command::stretch, "row 9 is Stretch to window");
    values.stretch = false;
    menu.draw(1440, 900, values, picture);
    check(picture.width > 0 && picture.height > 0 && picture.width <= 1440 && picture.height <= 900, "the menu draws with stretch off");
    values.stretch = true;
    menu.draw(1440, 900, values, picture);
    check(picture.width > 0 && picture.height > 0 && picture.width <= 1440 && picture.height <= 900, "the menu draws with stretch on");

    // The RetroAchievements page, its switches and the achievement list page.
    menu.open();
    menu.move(12);  // after Resume: save, load, look, window size, game res, sharp, overscan, widescreen, stretch, fullscreen, keys -> RA
    check(menu.side() == quickmenu::Command::none, "the RetroAchievements row opens a page");
    check(menu.choose() == quickmenu::Command::retroachievements && menu.on_ra_page(), "RetroAchievements row switches to its page");
    values.ra_enabled = true;
    values.ra_hardcore = false;
    values.ra_notifications = true;
    values.ra_username = "Player";
    values.ra_password_set = true;
    values.ra_state = "Playing";
    values.ra_account = "Player - 120 hardcore points, 80 softcore points";
    values.ra_game_title = "Sample PS2 Game";
    values.ra_game_loaded = true;
    values.ra_total = 2;
    values.ra_unlocked = 1;
    values.ra_points_available = 20;
    values.ra_points_unlocked = 10;
    values.ra_hash = "0123456789abcdef0123456789abcdef";
    values.ra_presence = "Points:42";
    values.ra_achievements = {{"First Win", "Win the race", "", 10, true}, {"Collector", "Collect 100000 points", "12,345/100,000", 10, false}};
    menu.draw(1440, 900, values, picture);
    check(picture.width > 0 && picture.height > 0 && picture.width <= 1440 && picture.height <= 900, "the RA page draws inside the window");
    check(menu.side() == quickmenu::Command::ra_enabled, "first RA row is Enabled");
    menu.move(1);
    check(menu.side() == quickmenu::Command::ra_hardcore, "second RA row is Hardcore mode");
    menu.move(1);
    check(menu.side() == quickmenu::Command::ra_notifications, "third RA row is Notifications");
    menu.move(1);
    check(menu.side() == quickmenu::Command::none && menu.choose() == quickmenu::Command::ra_username && menu.on_ra_page(),
          "fourth RA row enters the User name");
    values.ra_edit_row = 3;
    values.ra_edit_display = "Player_";
    menu.draw(1440, 900, values, picture);
    check(picture.width > 0 && picture.height > 0 && picture.width <= 1440 && picture.height <= 900, "the RA page draws while typing a user name");
    values.ra_edit_row = -1;
    values.ra_edit_display.clear();
    menu.move(1);
    check(menu.side() == quickmenu::Command::none && menu.choose() == quickmenu::Command::ra_password && menu.on_ra_page(),
          "fifth RA row enters the Password");
    values.ra_edit_row = 4;
    values.ra_edit_display = "******_";
    menu.draw(1440, 900, values, picture);
    check(picture.width > 0 && picture.height > 0 && picture.width <= 1440 && picture.height <= 900, "the RA page draws while typing a masked password");
    values.ra_edit_row = -1;
    values.ra_edit_display.clear();
    values.ra_note = "Password saved.";
    menu.draw(1440, 900, values, picture);
    check(picture.width > 0 && picture.height > 0 && picture.width <= 1440 && picture.height <= 900, "the RA page draws its saved note");
    values.ra_note.clear();
    menu.move(1);
    check(menu.side() == quickmenu::Command::none && menu.choose() == quickmenu::Command::ra_retry, "sixth RA row is Sign in again");
    menu.move(1);
    check(menu.choose() == quickmenu::Command::none && menu.on_achievements_page(), "Achievements row opens the list");
    menu.draw(1440, 900, values, picture);
    check(picture.width > 0 && picture.height > 0 && picture.width <= 1440 && picture.height <= 900, "the achievement list draws inside the window");
    menu.move(1);
    menu.draw(1440, 900, values, picture);
    check(menu.on_achievements_page(), "moving down stays on the achievement list");
    menu.move(1);  // Back row (index 2 = two achievements)
    menu.draw(1440, 900, values, picture);
    check(menu.choose() == quickmenu::Command::none && menu.on_ra_page(), "Back in the list returns to the RA page");
    check(menu.side() == quickmenu::Command::none, "the RA page keeps its highlight when coming back");
    menu.move(1);  // Back row of the RA page
    check(menu.choose() == quickmenu::Command::none && !menu.on_ra_page() && !menu.on_achievements_page() && menu.is_open(),
          "Back returns to the main page");
    menu.choose();
    check(menu.on_ra_page(), "the main page keeps the RetroAchievements highlight");
    check(menu.back() && !menu.on_ra_page(), "back() from the RA page returns to the main page");
    check(!menu.back(), "back() on the main page does nothing");
    menu.close();

    quickmenu::Picture toast;
    quickmenu::Menu::draw_toast(1440, 900, "ACHIEVEMENT UNLOCKED (HARDCORE)", "First Win", "Win the race", "10 points - Hardcore", toast);
    check(toast.width > 0 && toast.height > 0 && toast.x >= 0 && toast.x + toast.width <= 1440 && toast.y >= 0 &&
              toast.y + toast.height <= 900,
          "the toast draws at the top right inside the window");
    check(toast.x + toast.width > 1440 / 2, "the toast is on the right half");
    quickmenu::Picture hud;
    quickmenu::Menu::draw_hud(1440, 900, {"Challenge: No Damage", "Collector: 12,345/100,000", "Leaderboard: 000017"}, hud);
    check(hud.width > 0 && hud.height > 0 && hud.x < 100 && hud.y < 100 && hud.x + hud.width <= 1440, "the HUD draws at the top left");
    quickmenu::Menu::draw_hud(1440, 900, {}, hud);
    check(hud.width == 0 && hud.height == 0, "empty HUD lines draw nothing");
    std::printf("video presets: %d failed\n", failed);
    return failed ? 1 : 0;
}
