#include "quickmenu.hpp"

#include "video_presets.hpp"

#include <algorithm>
#include <cstring>

namespace quickmenu {
namespace {

// The font: 5 x 8 pixels per letter, printable ASCII (32 to 126), drawn for this project (no font file, no licence to carry). One letter a
// line, its 8 rows from the top separated by spaces, '#' a lit pixel. Capitals and digits use rows 0 to 6; row 7 is for the tails of
// g, j, p, q, y and the comma.
constexpr const char *kFont[95] = {
    "..... ..... ..... ..... ..... ..... ..... .....",  // space
    "..#.. ..#.. ..#.. ..#.. ..#.. ..... ..#.. .....",  // !
    ".#.#. .#.#. ..... ..... ..... ..... ..... .....",  // "
    ".#.#. .#.#. ##### .#.#. ##### .#.#. .#.#. .....",  // #
    "..#.. .#### #.#.. .###. ..#.# ####. ..#.. .....",  // $
    "##... ##..# ...#. ..#.. .#... #..## ...## .....",  // %
    ".##.. #..#. #.#.. .#... #.#.# #..#. .##.# .....",  // &
    "..#.. ..#.. ..... ..... ..... ..... ..... .....",  // '
    "...#. ..#.. .#... .#... .#... ..#.. ...#. .....",  // (
    ".#... ..#.. ...#. ...#. ...#. ..#.. .#... .....",  // )
    "..... ..#.. #.#.# .###. #.#.# ..#.. ..... .....",  // *
    "..... ..#.. ..#.. ##### ..#.. ..#.. ..... .....",  // +
    "..... ..... ..... ..... ..... .##.. ..#.. .#...",  // ,
    "..... ..... ..... ##### ..... ..... ..... .....",  // -
    "..... ..... ..... ..... ..... .##.. .##.. .....",  // .
    "..... ....# ...#. ..#.. .#... #.... ..... .....",  // /
    ".###. #...# #..## #.#.# ##..# #...# .###. .....",  // 0
    "..#.. .##.. ..#.. ..#.. ..#.. ..#.. .###. .....",  // 1
    ".###. #...# ....# ...#. ..#.. .#... ##### .....",  // 2
    "##### ...#. ..#.. ...#. ....# #...# .###. .....",  // 3
    "...#. ..##. .#.#. #..#. ##### ...#. ...#. .....",  // 4
    "##### #.... ####. ....# ....# #...# .###. .....",  // 5
    "..##. .#... #.... ####. #...# #...# .###. .....",  // 6
    "##### ....# ...#. ..#.. .#... .#... .#... .....",  // 7
    ".###. #...# #...# .###. #...# #...# .###. .....",  // 8
    ".###. #...# #...# .#### ....# ...#. .##.. .....",  // 9
    "..... .##.. .##.. ..... .##.. .##.. ..... .....",  // :
    "..... .##.. .##.. ..... .##.. ..#.. .#... .....",  // ;
    "...#. ..#.. .#... #.... .#... ..#.. ...#. .....",  // <
    "..... ..... ##### ..... ##### ..... ..... .....",  // =
    ".#... ..#.. ...#. ....# ...#. ..#.. .#... .....",  // >
    ".###. #...# ....# ...#. ..#.. ..... ..#.. .....",  // ?
    ".###. #...# ....# .##.# #.#.# #.#.# .###. .....",  // @
    ".###. #...# #...# ##### #...# #...# #...# .....",  // A
    "####. #...# #...# ####. #...# #...# ####. .....",  // B
    ".###. #...# #.... #.... #.... #...# .###. .....",  // C
    "####. #...# #...# #...# #...# #...# ####. .....",  // D
    "##### #.... #.... ####. #.... #.... ##### .....",  // E
    "##### #.... #.... ####. #.... #.... #.... .....",  // F
    ".###. #...# #.... #.### #...# #...# .#### .....",  // G
    "#...# #...# #...# ##### #...# #...# #...# .....",  // H
    ".###. ..#.. ..#.. ..#.. ..#.. ..#.. .###. .....",  // I
    "..### ...#. ...#. ...#. ...#. #..#. .##.. .....",  // J
    "#...# #..#. #.#.. ##... #.#.. #..#. #...# .....",  // K
    "#.... #.... #.... #.... #.... #.... ##### .....",  // L
    "#...# ##.## #.#.# #.#.# #...# #...# #...# .....",  // M
    "#...# #...# ##..# #.#.# #..## #...# #...# .....",  // N
    ".###. #...# #...# #...# #...# #...# .###. .....",  // O
    "####. #...# #...# ####. #.... #.... #.... .....",  // P
    ".###. #...# #...# #...# #.#.# #..#. .##.# .....",  // Q
    "####. #...# #...# ####. #.#.. #..#. #...# .....",  // R
    ".#### #.... #.... .###. ....# ....# ####. .....",  // S
    "##### ..#.. ..#.. ..#.. ..#.. ..#.. ..#.. .....",  // T
    "#...# #...# #...# #...# #...# #...# .###. .....",  // U
    "#...# #...# #...# #...# #...# .#.#. ..#.. .....",  // V
    "#...# #...# #...# #.#.# #.#.# #.#.# .#.#. .....",  // W
    "#...# #...# .#.#. ..#.. .#.#. #...# #...# .....",  // X
    "#...# #...# .#.#. ..#.. ..#.. ..#.. ..#.. .....",  // Y
    "##### ....# ...#. ..#.. .#... #.... ##### .....",  // Z
    ".###. .#... .#... .#... .#... .#... .###. .....",  // [
    "..... #.... .#... ..#.. ...#. ....# ..... .....",  // backslash
    ".###. ...#. ...#. ...#. ...#. ...#. .###. .....",  // ]
    "..#.. .#.#. #...# ..... ..... ..... ..... .....",  // ^
    "..... ..... ..... ..... ..... ..... ##### .....",  // _
    ".#... ..#.. ..... ..... ..... ..... ..... .....",  // `
    "..... ..... .###. ....# .#### #...# .#### .....",  // a
    "#.... #.... #.##. ##..# #...# #...# ####. .....",  // b
    "..... ..... .###. #.... #.... #...# .###. .....",  // c
    "....# ....# .##.# #..## #...# #...# .#### .....",  // d
    "..... ..... .###. #...# ##### #.... .###. .....",  // e
    "..##. .#..# .#... ###.. .#... .#... .#... .....",  // f
    "..... ..... .#### #...# #...# .#### ....# .###.",  // g
    "#.... #.... #.##. ##..# #...# #...# #...# .....",  // h
    "..#.. ..... .##.. ..#.. ..#.. ..#.. .###. .....",  // i
    "...#. ..... ..##. ...#. ...#. ...#. #..#. .##..",  // j
    "#.... #.... #..#. #.#.. ##... #.#.. #..#. .....",  // k
    ".##.. ..#.. ..#.. ..#.. ..#.. ..#.. .###. .....",  // l
    "..... ..... ##.#. #.#.# #.#.# #.#.# #.#.# .....",  // m
    "..... ..... #.##. ##..# #...# #...# #...# .....",  // n
    "..... ..... .###. #...# #...# #...# .###. .....",  // o
    "..... ..... ####. #...# #...# ####. #.... #....",  // p
    "..... ..... .#### #...# #...# .#### ....# ....#",  // q
    "..... ..... #.##. ##..# #.... #.... #.... .....",  // r
    "..... ..... .###. #.... .###. ....# ####. .....",  // s
    ".#... .#... ###.. .#... .#... .#..# ..##. .....",  // t
    "..... ..... #...# #...# #...# #..## .##.# .....",  // u
    "..... ..... #...# #...# #...# .#.#. ..#.. .....",  // v
    "..... ..... #...# #...# #.#.# #.#.# .#.#. .....",  // w
    "..... ..... #...# .#.#. ..#.. .#.#. #...# .....",  // x
    "..... ..... #...# #...# #...# .#### ....# .###.",  // y
    "..... ..... ##### ...#. ..#.. .#... ##### .....",  // z
    "...#. ..#.. ..#.. .#... ..#.. ..#.. ...#. .....",  // {
    "..#.. ..#.. ..#.. ..#.. ..#.. ..#.. ..#.. .....",  // |
    ".#... ..#.. ..#.. ...#. ..#.. ..#.. .#... .....",  // }
    "..... ..... .#... #.#.# ...#. ..... ..... .....",  // ~
};

constexpr int kEntries = 15;
constexpr Command kCommands[kEntries] = {Command::resume,    Command::save,        Command::load,        Command::look,       Command::window_size,
                                         Command::game_res,  Command::sharp_2d,    Command::overscan,    Command::widescreen, Command::stretch,
                                         Command::fullscreen, Command::keys,       Command::retroachievements, Command::change_keys, Command::quit};
// the program's key for the same thing, shown dim at the right end of the entry
constexpr const char *kKeys[kEntries] = {"F1", "F5", "F8", "F2", "", "", "", "", "", "", "F11", "", "", "", ""};
constexpr int kVisibleRows = 11;  // lines of the keys and achievements pages shown at once; the pages scroll
constexpr int kKeysPageChars = 58;
constexpr int kRaEntries = 8;     // Enabled, Hardcore mode, Notifications, User name, Password, Sign in again, Achievements, Back
constexpr int kRaPageChars = 58;
constexpr int kAchPageChars = 58;

constexpr std::uint32_t rgba(int r, int g, int b, int a) {
    return static_cast<std::uint32_t>(r) | static_cast<std::uint32_t>(g) << 8 | static_cast<std::uint32_t>(b) << 16 | static_cast<std::uint32_t>(a) << 24;
}
constexpr std::uint32_t kPanel = rgba(12, 14, 20, 215), kFrame = rgba(96, 104, 124, 255), kTitle = rgba(240, 200, 110, 255),
                        kText = rgba(226, 229, 236, 255), kBar = rgba(236, 190, 88, 248), kBarText = rgba(16, 16, 20, 255),
                        kDim = rgba(140, 146, 162, 255), kBarDim = rgba(84, 62, 24, 255);

struct Canvas {
    Picture &p;
    void fill(int x, int y, int w, int h, std::uint32_t color) {
        const int x0 = std::max(0, x), y0 = std::max(0, y), x1 = std::min(p.width, x + w), y1 = std::min(p.height, y + h);
        for (int j = y0; j < y1; ++j) std::fill(p.rgba.begin() + j * p.width + x0, p.rgba.begin() + j * p.width + x1, color);
    }
    // one letter is 5 x 8 pixels of the font, each `s` x `s` screen pixels; a letter is 6 font pixels wide with its gap
    void text(int x, int y, int s, const std::string &line, std::uint32_t color) {
        for (unsigned char c : line) {
            const char *glyph = kFont[(c >= 32 && c <= 126 ? c : '?') - 32];
            for (int row = 0; row < 8; ++row)
                for (int col = 0; col < 5; ++col)
                    if (glyph[row * 6 + col] == '#') fill(x + col * s, y + row * s, s, s, color);
            x += 6 * s;
        }
    }
};

std::string fit_text(const std::string &t, std::size_t max) { return t.size() <= max ? t : t.substr(0, max > 3 ? max - 3 : 0) + "..."; }
// The end of the text, so the cursor stays visible while typing a long value.
std::string fit_text_tail(const std::string &t, std::size_t max) {
    return t.size() <= max ? t : "..." + t.substr(max > 3 ? t.size() - (max - 3) : t.size());
}

// Breaks text into lines of at most `width` letters. Words longer than a line are cut. At most `max_lines` lines;
// text after the limit is dropped.
std::vector<std::string> wrap_text(const std::string &text, std::size_t width, std::size_t max_lines) {
    std::vector<std::string> lines;
    if (width == 0 || max_lines == 0) return lines;
    std::string word;
    const auto flush_word = [&] {
        if (word.empty()) return;
        while (word.size() > width) {
            if (lines.size() == max_lines) return;
            lines.push_back(word.substr(0, width));
            word.erase(0, width);
            if (lines.size() == max_lines) return;
        }
        if (lines.size() >= max_lines) return;
        if (lines.empty()) lines.push_back(std::string());
        if (lines.back().size() + (lines.back().empty() ? 0 : 1) + word.size() <= width) {
            if (!lines.back().empty()) lines.back() += ' ';
            lines.back() += word;
        } else {
            lines.push_back(word);
        }
        word.clear();
    };
    for (unsigned char c : text) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            flush_word();
        } else if (c >= 32 && c <= 126) {
            word += static_cast<char>(c);
        } else {
            word += '?';
        }
    }
    flush_word();
    if (lines.empty()) lines.push_back(std::string());
    return lines;
}

std::string ra_summary(const Values &v) {
    if (!v.ra_enabled) return "off";
    if (v.ra_game_loaded) return std::to_string(v.ra_unlocked) + "/" + std::to_string(v.ra_total) + " unlocked";
    if (!v.ra_state.empty()) return v.ra_state;
    return "not signed in";
}

std::string entry_text(int i, const Values &v, bool quit_armed) {
    switch (kCommands[i]) {
    case Command::resume: return "Resume";
    case Command::save: return "Quick save";
    case Command::load: return "Quick load";
    case Command::look: return "Picture look:  < " + v.look + " >";
    case Command::window_size:
        return "Window size:  < " + std::to_string(v.window_width) + " x " + std::to_string(v.window_height) + " >";
    case Command::game_res: return std::string("Game res:  < ") + videopreset::game_res_label(v.scale_next) + " >";
    case Command::sharp_2d: {
        static const char *const kNames[] = {"soft", "sharp", "sharpest"};
        const auto name = [](int n) { return kNames[n >= 0 && n <= 2 ? n : 1]; };
        if (v.sharp_locked) return std::string("Text and menus: ") + name(v.sharp_now) + " (set by PS2_SHARP_2D)";
        return std::string("Text and menus:  < ") + name(v.sharp_next) + " >" + (v.sharp_next != v.sharp_now ? "  at the next start" : "");
    }
    case Command::overscan: {
        static const char *const kCrop[] = {"off", "3%", "5%", "7%", "10%"};
        return std::string("Overscan crop:  < ") + kCrop[v.overscan >= 0 && v.overscan <= 4 ? v.overscan : 0] + " >";
    }
    case Command::widescreen:
        if (v.widescreen_built) return "Widescreen: 16:9 (built into this game)";
        return std::string("Widescreen:  < ") + (v.widescreen ? "16:9" : "4:3") + " >";
    case Command::stretch: return std::string("Stretch to window:  < ") + (v.stretch ? "on" : "off") + " >";
    case Command::fullscreen: return std::string("Full screen: ") + (v.fullscreen ? "on" : "off");
    case Command::keys: return "Show keys";
    case Command::change_keys: return "Change keys";
    case Command::retroachievements: return "RetroAchievements:  < " + fit_text(ra_summary(v), 28) + " >";
    case Command::quit: return quit_armed ? "Really quit?  Enter / Cross again" : "Quit the game";
    default: return "";
    }
}

}  // namespace

int Menu::count() const {
    switch (page_) {
    case Page::keys: return key_rows_ + 2;
    case Page::ra: return kRaEntries;
    case Page::achievements: return ach_rows_ + 1;
    default: return kEntries;
    }
}

void Menu::fit() {
    const int shown = std::min(key_rows_, kVisibleRows);
    if (selected_ < key_rows_) {
        if (selected_ < top_) top_ = selected_;
        if (selected_ >= top_ + shown) top_ = selected_ - shown + 1;
    }
    top_ = std::clamp(top_, 0, std::max(0, key_rows_ - shown));
}

void Menu::fit_achievements() {
    const int shown = std::min(std::max(ach_rows_, 1), kVisibleRows);
    if (selected_ < ach_rows_) {
        if (selected_ < top_) top_ = selected_;
        if (selected_ >= top_ + shown) top_ = selected_ - shown + 1;
    }
    top_ = std::clamp(top_, 0, std::max(0, ach_rows_ - shown));
}

bool Menu::back() {
    if (page_ == Page::keys) {
        page_ = Page::main;
        selected_ = main_selected_;
        capturing_ = false;
        defaults_armed_ = false;
        return true;
    }
    if (page_ == Page::achievements) {
        page_ = Page::ra;
        selected_ = ra_selected_;
        top_ = 0;
        return true;
    }
    if (page_ == Page::ra) {
        page_ = Page::main;
        selected_ = main_selected_;
        top_ = 0;
        return true;
    }
    return false;
}

void Menu::open() {
    open_ = true;
    quit_armed_ = false;
    page_ = Page::main;
    capturing_ = false;
    defaults_armed_ = false;
    top_ = 0;
    ra_selected_ = 0;
    selected_ = 0;  // always starts on Resume, so a second press of the key that opened it gives the game back
}

void Menu::move(int delta) {
    quit_armed_ = false;
    defaults_armed_ = false;
    const int n = count();
    selected_ = (selected_ + delta % n + n) % n;
    if (page_ == Page::keys) fit();
    else if (page_ == Page::achievements) fit_achievements();
}

Command Menu::choose() {
    if (page_ == Page::keys) {
        if (selected_ < key_rows_) {
            capturing_ = true;
            return Command::key_edit;
        }
        if (selected_ == key_rows_) {
            if (!defaults_armed_) {
                defaults_armed_ = true;  // asks once
                return Command::none;
            }
            defaults_armed_ = false;
            return Command::key_defaults;
        }
        back();
        return Command::none;
    }
    if (page_ == Page::ra) {
        switch (selected_) {
        case 0: return Command::ra_enabled;
        case 1: return Command::ra_hardcore;
        case 2: return Command::ra_notifications;
        case 3: return Command::ra_username;
        case 4: return Command::ra_password;
        case 5: return Command::ra_retry;
        case 6:
            ra_selected_ = selected_;
            page_ = Page::achievements;
            selected_ = 0;
            top_ = 0;
            return Command::none;
        default:
            back();
            return Command::none;
        }
    }
    if (page_ == Page::achievements) {
        if (selected_ < ach_rows_) return Command::none;  // the description below the list follows the highlight
        back();
        return Command::none;
    }
    const Command c = kCommands[selected_];
    if (c == Command::change_keys) {
        main_selected_ = selected_;
        page_ = Page::keys;
        selected_ = 0;
        top_ = 0;
        capturing_ = false;
        defaults_armed_ = false;
        return c;
    }
    if (c == Command::retroachievements) {
        main_selected_ = selected_;
        page_ = Page::ra;
        selected_ = 0;
        top_ = 0;
        ra_selected_ = 0;
        return c;
    }
    if (c != Command::quit) return c;
    if (quit_armed_) return c;
    quit_armed_ = true;  // asks once
    return Command::none;
}

Command Menu::side() const {
    if (page_ == Page::ra) {
        if (selected_ == 0) return Command::ra_enabled;
        if (selected_ == 1) return Command::ra_hardcore;
        if (selected_ == 2) return Command::ra_notifications;
        return Command::none;
    }
    if (page_ != Page::main) return Command::none;
    const Command c = kCommands[selected_];
    return c == Command::look || c == Command::window_size || c == Command::game_res || c == Command::sharp_2d || c == Command::overscan ||
                   c == Command::widescreen || c == Command::stretch || c == Command::fullscreen
               ? c
               : Command::none;
}

bool Menu::select_at(int x, int y) {
    if (page_ == Page::keys) {
        if (capturing_ || entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_) return false;
        int now = -1;
        if (y >= rows_y_ && y < rows_y_ + keys_shown_ * entry_h_) now = top_ + (y - rows_y_) / entry_h_;
        else if (y >= footer_y_ && y < footer_y_ + 2 * entry_h_) now = key_rows_ + (y - footer_y_) / entry_h_;
        if (now < 0) return false;
        if (now != selected_) defaults_armed_ = false;
        selected_ = now;
        return true;
    }
    if (page_ == Page::ra) {
        if (entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_ || y < rows_y_ || y >= rows_y_ + kRaEntries * entry_h_) return false;
        selected_ = (y - rows_y_) / entry_h_;
        return true;
    }
    if (page_ == Page::achievements) {
        if (entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_) return false;
        int now = -1;
        if (y >= rows_y_ && y < rows_y_ + keys_shown_ * entry_h_) {
            const int row = top_ + (y - rows_y_) / entry_h_;
            if (row < ach_rows_) now = row;
        } else if (y >= footer_y_ && y < footer_y_ + entry_h_) {
            now = ach_rows_;
        }
        if (now < 0) return false;
        selected_ = now;
        fit_achievements();
        return true;
    }
    if (entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_ || y < entry_y_ || y >= entry_y_ + kEntries * entry_h_) return false;
    const int now = (y - entry_y_) / entry_h_;
    if (now != selected_) quit_armed_ = false;
    selected_ = now;
    return true;
}

void Menu::draw_keys(int window_width, int window_height, const Values &values, Picture &out) {
    static const std::string kTitleText = "Change keys - the game waits", kHint = "Enter / click: change a key     Esc / Circle: back",
                             kFixed = "Not usable: F1 F2 F5 F8 F9 F11 (the program's)", kCapture = "Press a key or mouse button... (Esc: cancel)";
    key_rows_ = static_cast<int>(values.key_rows.size());
    fit();
    const int n = key_rows_, shown = std::min(n, kVisibleRows);
    keys_shown_ = shown;
    const int pad = 8, bar_h = 12, bar_pad = 5, label_chars = 18, keys_chars = 30;
    const int units_w = 2 * pad + 2 * bar_pad + kKeysPageChars * 6;
    const int units_h = pad + 8 + 12 + shown * bar_h + 3 + 2 * bar_h + 11 + 12 + 12 + 8 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    const auto fit_text = [](const std::string &t, std::size_t max) { return t.size() <= max ? t : t.substr(0, max - 3) + "..."; };
    const int text_x = (pad + bar_pad) * s, inner_w = out.width - 2 * pad * s;
    int y = pad * s;
    c.text(text_x, y, s, kTitleText, kTitle);
    if (n > shown) {
        const std::string where = std::to_string(top_ + 1) + "-" + std::to_string(top_ + shown) + " of " + std::to_string(n);
        c.text(out.width - text_x - static_cast<int>(where.size()) * 6 * s + s, y, s, where, kDim);
    }
    y += 8 * s + 6 * s;
    c.fill(pad * s, y, inner_w, std::max(1, s / 2), kFrame);
    y += 6 * s;
    entry_x_ = out.x + pad * s;
    entry_w_ = inner_w;
    entry_h_ = bar_h * s;
    rows_y_ = out.y + y;
    const auto line = [&](int index, const std::string &left, const std::string &right) {
        const bool lit = index == selected_;
        if (lit) c.fill(pad * s, y, inner_w, bar_h * s, kBar);
        const std::uint32_t color = lit ? kBarText : kText;
        c.text(text_x, y + 2 * s, s, left, color);
        if (!right.empty()) c.text(text_x + (label_chars + 1) * 6 * s, y + 2 * s, s, fit_text(right, keys_chars), color);
        y += bar_h * s;
    };
    for (int r = 0; r < shown; ++r) {
        const int index = top_ + r;
        const Values::KeyRow &row = values.key_rows[index];
        if (index == selected_ && capturing_) line(index, kCapture, "");
        else line(index, row.label, row.keys);
    }
    y += 3 * s;
    footer_y_ = out.y + y;
    line(n, defaults_armed_ ? "Really put back the default keys?  Enter / Cross again" : "Put back the default keys", "");
    line(n + 1, "Back", "");
    y += 5 * s;
    c.fill(pad * s, y, inner_w, std::max(1, s / 2), kFrame);
    y += 6 * s;
    c.text(text_x, y, s, fit_text(values.key_note, kKeysPageChars), kTitle);
    y += 12 * s;
    c.text(text_x, y, s, kHint, kDim);
    y += 12 * s;
    c.text(text_x, y, s, kFixed, kDim);
}

void Menu::draw(int window_width, int window_height, const Values &values, Picture &out) {
    if (page_ == Page::keys) {
        draw_keys(window_width, window_height, values, out);
        return;
    }
    if (page_ == Page::ra) {
        draw_ra(window_width, window_height, values, out);
        return;
    }
    if (page_ == Page::achievements) {
        draw_achievements(window_width, window_height, values, out);
        return;
    }
    static const std::string kTitleText = "Quick menu - the game waits", kHint = "Enter / Cross: OK     F1 / Esc / Circle: back";
    std::string lines[kEntries];
    std::size_t chars = std::max(kTitleText.size(), kHint.size());
    for (int i = 0; i < kEntries; ++i) {
        lines[i] = entry_text(i, values, quit_armed_);
        chars = std::max(chars, lines[i].size() + 5);  // room for the dim key at the right end
    }
    // everything in font pixels first; one font pixel is `s` window pixels, as big as fits in about 80 % of the window
    const int pad = 8, bar_h = 14, bar_pad = 5;
    const int units_w = 2 * pad + 2 * bar_pad + static_cast<int>(chars) * 6;
    const int units_h = pad + 8 + 12 + kEntries * bar_h + 11 + 8 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    int y = pad * s;
    c.text((pad + bar_pad) * s, y, s, kTitleText, kTitle);
    y += 8 * s + 6 * s;
    c.fill(pad * s, y, out.width - 2 * pad * s, std::max(1, s / 2), kFrame);
    y += 6 * s;
    entry_x_ = out.x + pad * s;
    entry_y_ = out.y + y;
    entry_w_ = out.width - 2 * pad * s;
    entry_h_ = bar_h * s;
    for (int i = 0; i < kEntries; ++i) {
        const bool lit = i == selected_;
        if (lit) c.fill(pad * s, y, out.width - 2 * pad * s, bar_h * s, kBar);
        c.text((pad + bar_pad) * s, y + 3 * s, s, lines[i], lit ? kBarText : kText);
        const std::string key = kKeys[i];
        c.text(out.width - (pad + bar_pad) * s - static_cast<int>(key.size()) * 6 * s + s, y + 3 * s, s, key, lit ? kBarDim : kDim);
        y += bar_h * s;
    }
    y += 5 * s;
    c.fill(pad * s, y, out.width - 2 * pad * s, std::max(1, s / 2), kFrame);
    y += 6 * s;
    c.text((pad + bar_pad) * s, y, s, kHint, kDim);
}

void Menu::draw_ra(int window_width, int window_height, const Values &values, Picture &out) {
    static const std::string kTitleText = "RetroAchievements - the game waits", kHint = "Enter / click: change     Esc / Circle: back",
                             kEditHint = "Type text. Enter: save  Esc: cancel  Backspace: delete";
    std::string left[kRaEntries], right[kRaEntries];
    left[0] = "Enabled";
    right[0] = values.ra_enabled ? "on" : "off";
    left[1] = "Hardcore mode";
    right[1] = values.ra_hardcore ? (values.ra_hardcore_pending ? "on (next start)" : "on") : "off";
    left[2] = "Notifications";
    right[2] = values.ra_notifications ? "on" : "off";
    left[3] = "User name";
    right[3] = values.ra_edit_row == 3 ? values.ra_edit_display : (values.ra_username.empty() ? "not set" : values.ra_username);
    left[4] = "Password";
    right[4] = values.ra_edit_row == 4 ? values.ra_edit_display
              : values.ra_password_set ? "set (hidden)"
              : values.ra_token_set     ? "token set"
                                         : "not set";
    left[5] = "Sign in again";
    right[5] = "";
    left[6] = "Achievements";
    right[6] = values.ra_achievements.empty() ? "" : std::to_string(values.ra_achievements.size());
    left[7] = "Back";
    right[7] = "";

    std::vector<std::string> info;
    const auto add_wrapped = [&](const std::string &label, const std::string &text, std::size_t max_lines) {
        if (text.empty()) return;
        const std::string prefix = label.empty() ? "" : label + ": ";
        for (const std::string &line : wrap_text(prefix + text, kRaPageChars, max_lines))
            if (!line.empty()) info.push_back(line);
    };
    if (!values.ra_account.empty()) add_wrapped("Account", values.ra_account, 2);
    if (!values.ra_state.empty()) {
        std::string state_line = values.ra_state;
        if (values.ra_game_loaded && !values.ra_game_title.empty()) state_line += " - " + values.ra_game_title;
        add_wrapped("Status", state_line, 2);
    }
    if (values.ra_game_loaded) {
        std::string progress = std::to_string(values.ra_unlocked) + " of " + std::to_string(values.ra_total) + " achievements";
        if (values.ra_points_available > 0)
            progress += ", " + std::to_string(values.ra_points_unlocked) + " of " + std::to_string(values.ra_points_available) + " points";
        add_wrapped("Progress", progress, 1);
    }
    if (!values.ra_presence.empty()) add_wrapped("Rich presence", values.ra_presence, 2);
    if (values.ra_hardcore_pending && values.ra_hardcore) info.push_back("Hardcore mode is used when the game starts again.");
    if (values.ra_game_loaded && !values.ra_hardcore) info.push_back("Leaderboards need Hardcore mode.");
    if (!values.ra_error.empty()) add_wrapped("Error", values.ra_error, 2);
    if (!values.ra_hash.empty()) info.push_back(fit_text("Hash: " + values.ra_hash, kRaPageChars));
    if (info.empty()) info.push_back("No account set. Choose User name and Password above.");
    if (info.size() > 7) info.resize(7);
    const int note_lines = values.ra_note.empty() ? 0 : 1;

    const int pad = 8, bar_h = 12, bar_pad = 5;
    const int units_w = 2 * pad + 2 * bar_pad + kRaPageChars * 6;
    const int units_h = pad + 8 + 12 + kRaEntries * bar_h + 3 + static_cast<int>(info.size()) * 10 + note_lines * 10 + 4 + 12 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    const int text_x = (pad + bar_pad) * s, inner_w = out.width - 2 * pad * s;
    int y = pad * s;
    c.text(text_x, y, s, kTitleText, kTitle);
    y += 8 * s + 6 * s;
    c.fill(pad * s, y, inner_w, std::max(1, s / 2), kFrame);
    y += 6 * s;
    entry_x_ = out.x + pad * s;
    entry_w_ = inner_w;
    entry_h_ = bar_h * s;
    entry_y_ = out.y + y;
    rows_y_ = out.y + y;
    for (int i = 0; i < kRaEntries; ++i) {
        const bool lit = i == selected_;
        if (lit) c.fill(pad * s, y, inner_w, bar_h * s, kBar);
        const std::uint32_t color = lit ? kBarText : kText;
        c.text(text_x, y + 2 * s, s, left[i], color);
        if (!right[i].empty()) {
            const std::string value = i == values.ra_edit_row ? fit_text_tail(right[i], 18) : fit_text(right[i], 18);
            c.text(out.width - text_x - static_cast<int>(value.size()) * 6 * s + s, y + 2 * s, s, value, lit ? kBarDim : kDim);
        }
        y += bar_h * s;
    }
    y += 3 * s;
    for (const std::string &line : info) {
        c.text(text_x, y, s, fit_text(line, kRaPageChars), kText);
        y += 10 * s;
    }
    if (!values.ra_note.empty()) {
        c.text(text_x, y, s, fit_text(values.ra_note, kRaPageChars), kTitle);
        y += 10 * s;
    }
    y += 4 * s;
    c.text(text_x, y, s, values.ra_edit_row >= 0 ? kEditHint : kHint, kDim);
}

void Menu::draw_achievements(int window_width, int window_height, const Values &values, Picture &out) {
    static const std::string kTitleText = "Achievements - the game waits", kHint = "Up / Down: choose     Esc / Circle: back";
    ach_rows_ = static_cast<int>(values.ra_achievements.size());
    if (selected_ > ach_rows_) selected_ = ach_rows_;
    fit_achievements();
    const int shown = std::min(std::max(ach_rows_, 1), kVisibleRows);
    keys_shown_ = shown;
    const int pad = 8, bar_h = 12, bar_pad = 5, info_lines = 3;
    const int units_w = 2 * pad + 2 * bar_pad + kAchPageChars * 6;
    const int units_h = pad + 8 + 12 + shown * bar_h + 3 + bar_h + 5 + 6 + info_lines * 10 + 8 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    const int text_x = (pad + bar_pad) * s, inner_w = out.width - 2 * pad * s;
    int y = pad * s;
    c.text(text_x, y, s, kTitleText, kTitle);
    std::string top_right;
    if (values.ra_total > 0 || values.ra_game_loaded)
        top_right = std::to_string(values.ra_unlocked) + " of " + std::to_string(values.ra_total) + " unlocked";
    else if (!values.ra_game_title.empty())
        top_right = values.ra_game_title;
    if (!top_right.empty()) {
        top_right = fit_text(top_right, 26);
        c.text(out.width - text_x - static_cast<int>(top_right.size()) * 6 * s + s, y, s, top_right, kDim);
    }
    y += 8 * s + 6 * s;
    c.fill(pad * s, y, inner_w, std::max(1, s / 2), kFrame);
    y += 6 * s;
    entry_x_ = out.x + pad * s;
    entry_w_ = inner_w;
    entry_h_ = bar_h * s;
    rows_y_ = out.y + y;
    for (int r = 0; r < shown; ++r) {
        if (ach_rows_ == 0) {
            c.text(text_x, y + 2 * s, s, "No achievements loaded.", kDim);
            y += bar_h * s;
            continue;
        }
        const int index = top_ + r;
        const Values::RaAchievement &row = values.ra_achievements[index];
        const bool lit = index == selected_;
        if (lit) c.fill(pad * s, y, inner_w, bar_h * s, kBar);
        const std::uint32_t color = lit ? kBarText : kText;
        const std::string mark = row.unlocked ? "[x] " : "[ ] ";
        c.text(text_x, y + 2 * s, s, mark + fit_text(row.title, kAchPageChars - 4 - 20), color);
        std::string right_txt;
        if (!row.progress.empty()) right_txt = row.progress;
        if (row.points > 0) right_txt += (right_txt.empty() ? "" : "  ") + std::to_string(row.points) + " pts";
        if (!right_txt.empty()) {
            right_txt = fit_text(right_txt, 19);
            c.text(out.width - text_x - static_cast<int>(right_txt.size()) * 6 * s + s, y + 2 * s, s, right_txt, lit ? kBarDim : kDim);
        }
        y += bar_h * s;
    }
    y += 3 * s;
    footer_y_ = out.y + y;
    const bool back_lit = selected_ == ach_rows_;
    if (back_lit) c.fill(pad * s, y, inner_w, bar_h * s, kBar);
    c.text(text_x, y + 2 * s, s, "Back", back_lit ? kBarText : kText);
    y += bar_h * s;
    y += 5 * s;
    c.fill(pad * s, y, inner_w, std::max(1, s / 2), kFrame);
    y += 6 * s;
    std::vector<std::string> info;
    if (ach_rows_ == 0) {
        info.push_back("No achievements loaded.");
        if (!values.ra_state.empty()) info.push_back(fit_text("Status: " + values.ra_state, kAchPageChars));
        info.push_back("Sign in and start a game with RetroAchievements support.");
    } else if (selected_ < ach_rows_) {
        const Values::RaAchievement &row = values.ra_achievements[selected_];
        const std::string description = row.description.empty() ? "No description." : row.description;
        for (const std::string &line : wrap_text(description, kAchPageChars, 2))
            if (!line.empty()) info.push_back(line);
        std::string third = row.unlocked ? "Unlocked" : "Locked";
        if (!row.progress.empty()) third += " - Progress " + row.progress;
        if (row.points > 0) third += " - " + std::to_string(row.points) + " points";
        info.push_back(fit_text(third, kAchPageChars));
    } else {
        if (!values.ra_presence.empty()) {
            for (const std::string &line : wrap_text("Rich presence: " + values.ra_presence, kAchPageChars, 2))
                if (!line.empty()) info.push_back(line);
        } else if (!values.ra_game_title.empty()) {
            info.push_back(fit_text("Game: " + values.ra_game_title, kAchPageChars));
        }
        info.push_back("Choose an achievement to read its description.");
    }
    while (static_cast<int>(info.size()) < info_lines) info.push_back("");
    if (static_cast<int>(info.size()) > info_lines) info.resize(info_lines);
    for (int i = 0; i < info_lines; ++i) {
        c.text(text_x, y, s, fit_text(info[i], kAchPageChars), i == info_lines - 1 && selected_ < ach_rows_ ? kTitle : kText);
        y += 10 * s;
    }
    c.text(text_x, y, s, kHint, kDim);
}

void Menu::draw_toast(int window_width, int window_height, const std::string &header, const std::string &title,
                      const std::string &detail, const std::string &footer, Picture &out) {
    const int pad = 6, text_chars = 36, line_h = 10;
    std::vector<std::pair<std::string, std::uint32_t>> lines;
    const auto add = [&](const std::string &text, std::uint32_t color, std::size_t max_lines) {
        if (text.empty()) return;
        for (const std::string &line : wrap_text(text, text_chars, max_lines))
            if (!line.empty()) lines.push_back({line, color});
    };
    add(header, kTitle, 2);
    add(title, kText, 2);
    add(detail, kDim, 2);
    add(footer, kTitle, 1);
    if (lines.empty()) {
        out = Picture{};
        return;
    }
    const int units_w = 2 * pad + text_chars * 6;
    const int units_h = 2 * pad + static_cast<int>(lines.size()) * line_h - 2;
    const int margin = std::max(8, std::min(window_width, window_height) / 36);
    const int s = std::clamp(std::min((window_height * 4 / 5) / units_h, (window_width * 9 / 10) / units_w), 1, 4);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, window_width - out.width - margin);
    out.y = margin;
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    int y = pad * s;
    for (const auto &entry : lines) {
        c.text(pad * s, y, s, fit_text(entry.first, text_chars), entry.second);
        y += line_h * s;
    }
}

void Menu::draw_hud(int window_width, int window_height, const std::vector<std::string> &lines, Picture &out) {
    const int pad = 5, text_chars = 34, line_h = 10;
    std::vector<std::string> shown;
    for (const std::string &line : lines) {
        if (shown.size() >= 8) break;
        const std::size_t max_lines = std::min<std::size_t>(2, 8 - shown.size());
        for (const std::string &part : wrap_text(line, text_chars, max_lines))
            if (!part.empty()) shown.push_back(part);
    }
    if (shown.empty()) {
        out = Picture{};
        return;
    }
    const int units_w = 2 * pad + text_chars * 6;
    const int units_h = 2 * pad + static_cast<int>(shown.size()) * line_h - 2;
    const int margin = std::max(8, std::min(window_width, window_height) / 36);
    const int s = std::clamp(std::min((window_height * 4 / 5) / units_h, (window_width * 9 / 10) / units_w), 1, 3);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = margin;
    out.y = margin;
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    int y = pad * s;
    for (const std::string &line : shown) {
        c.text(pad * s, y, s, fit_text(line, text_chars), kText);
        y += line_h * s;
    }
}

void Menu::draw_note(int window_width, int window_height, const std::string &text, Picture &out) {
    const int pad = 5;
    const int units_w = 2 * pad + static_cast<int>(text.size()) * 6, units_h = 2 * pad + 8;
    const int s = std::clamp(std::min(window_height / 240, window_width * 9 / 10 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, window_height / 20);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    c.text(pad * s, pad * s, s, text, kTitle);
}

}  // namespace quickmenu
