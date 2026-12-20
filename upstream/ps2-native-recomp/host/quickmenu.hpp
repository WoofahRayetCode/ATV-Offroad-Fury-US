#pragma once

// The quick menu (F1, or Select then Start / Guide on a controller): a panel drawn over the game picture in the window, while the game
// waits. This file only knows the entries, the highlight and how the panel looks; host/window.cpp opens it, holds the game, feeds it the
// keys and does what an entry asks for. The panel is a picture made here on the CPU (a built-in 5 x 8 pixel font, our own), which the
// window lays over the game's picture: the WebGPU present pass (runtime/src/gs/gpu/overlay.hpp) or the SDL renderer. The game itself,
// its saved pictures and its save states never see it.

#include <cstdint>
#include <string>
#include <vector>

namespace quickmenu {

enum class Command {
    none, resume, save, load, look, window_size, game_res, sharp_2d, overscan, widescreen, stretch, fullscreen, keys, quit,
    change_keys,   // the main menu's entry that opens the keys page (the menu switches page by itself)
    key_edit,      // keys page: the highlighted line waits for a key (capturing() is true from now on)
    key_defaults,  // keys page: put back the default keys (asked once, like Quit)
    retroachievements,  // the main menu's entry that opens the RetroAchievements page (the menu switches page itself)
    ra_enabled,         // RetroAchievements page: on/off switch (left/right or Enter)
    ra_hardcore,        // RetroAchievements page: hardcore mode on/off
    ra_notifications,   // RetroAchievements page: unlock and leaderboard notifications on/off
    ra_username,        // RetroAchievements page: enter the user name on the keyboard
    ra_password,        // RetroAchievements page: enter the password on the keyboard
    ra_retry            // RetroAchievements page: sign in again
};

// What the entries show; the window fills it in before each drawing.
struct Values {
    std::string look;       // "Sharp + smooth edges"
    int window_width = 960, window_height = 720;  // the game window's client size
    int scale_now = 1;      // the inner resolution the game runs at
    int scale_next = 1;     // the one written in keys.ini for the next start
    bool scale_locked = false;  // PS2_SCALE is set: keys.ini does not count
    int sharp_now = 1, sharp_next = 1;  // the 2D art filter (0 soft, 1 sharp, 2 sharpest): this run's, and keys.ini's for the next start
    bool sharp_locked = false;  // PS2_SHARP_2D is set
    int overscan = 0;           // overscan crop preset (0 off, 1 3%, 2 5%, 3 7%, 4 10%)
    bool widescreen = false;    // 16:9 picture (and the game's widescreen patch words, when the run has them)
    bool widescreen_built = false;  // the 16:9 picture is built into the game (its patch): the row cannot switch it
    bool stretch = true;        // fill the whole window at any shape (no black bars)
    bool fullscreen = false;
    // the keys page: one row per button (label and its keys, in the order of keys.ini) and a message line (what the last change did)
    struct KeyRow {
        std::string label, keys;
    };
    std::vector<KeyRow> key_rows;
    std::string key_note;
    // RetroAchievements pages and overlay panels (host/retroachievements.hpp has the same data; the window copies it in)
    struct RaAchievement {
        std::string title, description, progress;
        unsigned points = 0;
        bool unlocked = false;
    };
    bool ra_enabled = true, ra_hardcore = false, ra_notifications = true, ra_hardcore_pending = false, ra_game_loaded = false;
    std::string ra_username, ra_state, ra_account, ra_game_title, ra_hash, ra_presence, ra_error, ra_note;
    bool ra_password_set = false, ra_token_set = false;
    int ra_edit_row = -1;         // RetroAchievements page row being typed on (3 user name, 4 password)
    std::string ra_edit_display;  // its right-hand text (the password is masked before it gets here)
    unsigned ra_unlocked = 0, ra_total = 0, ra_points_unlocked = 0, ra_points_available = 0;
    std::vector<RaAchievement> ra_achievements;
};

// The panel: straight (not premultiplied) RGBA, one std::uint32_t per pixel with red in the low byte, placed at x, y in window pixels.
struct Picture {
    std::vector<std::uint32_t> rgba;
    int width = 0, height = 0, x = 0, y = 0;
};

class Menu {
public:
    bool is_open() const { return open_; }
    void open();
    void close() { open_ = false; }
    void move(int delta);                      // up (-1) and down (+1), round at the ends
    Command choose();                          // Enter, Cross, a click: what the highlighted entry does (Quit asks once: the first time it only arms itself)
    Command side() const;                      // left and right: the entries that go through values (look, window size, game resolution, RA switches), else none
    bool quit_armed() const { return quit_armed_; }
    bool select_at(int x, int y);
    bool on_ra_page() const { return page_ == Page::ra; }
    bool on_achievements_page() const { return page_ == Page::achievements; }
    // --- the keys page (Change keys): the same panel, one line per button ---
    bool on_keys_page() const { return page_ == Page::keys; }
    void set_key_rows(int count) { key_rows_ = count; }  // how many lines the page has (the window knows)
    bool capturing() const { return capturing_; }        // a line waits for the next key or mouse button
    int key_row() const { return selected_; }            // the highlighted line (a button of the controller, in the order of keys.ini)
    void stop_capture() { capturing_ = false; }
    bool back();                                         // one page back (keys, RetroAchievements, achievements list); false on the main page
    void draw(int window_width, int window_height, const Values &values, Picture &out);
    // A small panel with one line of text at the top of the window (for a few seconds after the menu is closed: "Saved", "Loaded")
    static void draw_note(int window_width, int window_height, const std::string &text, Picture &out);
    // RetroAchievements overlays: an unlock/leaderboard notification at the top right and the tracker lines at the top left.
    static void draw_toast(int window_width, int window_height, const std::string &header, const std::string &title,
                           const std::string &detail, const std::string &footer, Picture &out);
    static void draw_hud(int window_width, int window_height, const std::vector<std::string> &lines, Picture &out);

private:
    bool open_ = false;
    int selected_ = 0;
    bool quit_armed_ = false;  // Quit was chosen once; the next Enter ends the game, anything else takes it back
    enum class Page { main, keys, ra, achievements } page_ = Page::main;
    int main_selected_ = 0;    // the main page's highlight while another page is shown
    int key_rows_ = 0, top_ = 0;  // keys and achievements pages: number of lines, first line shown
    int keys_shown_ = 0;       // lines the last drawing showed
    int ra_selected_ = 0;      // RetroAchievements page highlight while the achievements list is shown
    int ach_rows_ = 0;         // achievements list: number of achievements
    bool capturing_ = false;
    bool defaults_armed_ = false;  // "Put back the default keys" was chosen once
    void fit();                // scrolls the keys page so that the highlighted line is shown
    void fit_achievements();   // the same for the achievements list
    int count() const;         // lines that can be highlighted on the current page
    void draw_keys(int window_width, int window_height, const Values &values, Picture &out);
    void draw_ra(int window_width, int window_height, const Values &values, Picture &out);
    void draw_achievements(int window_width, int window_height, const Values &values, Picture &out);
    int rows_y_ = 0, footer_y_ = 0;
    // where the last drawing put the entries, for the mouse
    int entry_x_ = 0, entry_y_ = 0, entry_w_ = 0, entry_h_ = 0;
};

}  // namespace quickmenu
