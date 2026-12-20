// No game data, no window: the 'widescreen' and 'stretch' lines of keys.ini (host/keymap.cpp). The quick menu's rows write them the
// moment they switch, and the next start reads them. Checks the words that mean on and off, a bad word (a problem is reported and the
// default stays), the commented examples of the first-start file, and that a rewrite of a line keeps the other lines and never doubles itself.
#include "keymap.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace {
int failed = 0;
void check(bool ok, const char *what) {
    if (!ok) {
        ++failed;
        std::printf("FAIL: %s\n", what);
    }
}

int widescreen_of(const std::string &text, std::size_t *problem_count = nullptr) {
    keymap::Config config = keymap::defaults();
    std::vector<std::string> problems;
    keymap::parse(text, config, problems);
    if (problem_count) *problem_count = problems.size();
    return config.widescreen;
}

int stretch_of(const std::string &text, std::size_t *problem_count = nullptr) {
    keymap::Config config = keymap::defaults();
    std::vector<std::string> problems;
    keymap::parse(text, config, problems);
    if (problem_count) *problem_count = problems.size();
    return config.stretch ? 1 : 0;
}

void window_of(const std::string &text, int &width, int &height, std::size_t *problem_count = nullptr) {
    keymap::Config config = keymap::defaults();
    std::vector<std::string> problems;
    keymap::parse(text, config, problems);
    width = config.window_w;
    height = config.window_h;
    if (problem_count) *problem_count = problems.size();
}

std::size_t count_lines(const std::string &text, const std::string &start) {
    std::size_t n = 0, at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        if (text.compare(at, start.size(), start) == 0) ++n;
        at = end + 1;
    }
    return n;
}
}  // namespace

int main() {
    check(widescreen_of(keymap::default_file_text()) == -1, "the first-start file has no widescreen line (the example is a comment)");
    check(widescreen_of("widescreen = on\n") == 1, "on");
    check(widescreen_of("widescreen = off\n") == 0, "off");
    check(widescreen_of("widescreen = 169\n") == 1, "169 is on");
    check(widescreen_of("widescreen = 43\n") == 0, "43 is off");
    check(widescreen_of("widescreen = 1\n") == 1 && widescreen_of("widescreen = 0\n") == 0, "1 and 0");
    check(widescreen_of("  Widescreen =  ON \n") == 1, "case and spaces");
    std::size_t problems = 0;
    check(widescreen_of("widescreen = maybe\n", &problems) == -1 && problems == 1, "a bad word is a problem and leaves the choice open");
    std::string text = keymap::default_file_text();
    text = keymap::with_scale(text, 3);
    text = keymap::with_widescreen(text, true);
    check(widescreen_of(text) == 1, "with_widescreen(true) is read back as on");
    check(count_lines(text, "widescreen =") == 1, "one widescreen line");
    text = keymap::with_widescreen(text, false);
    check(widescreen_of(text) == 0, "with_widescreen(false) is read back as off");
    check(count_lines(text, "widescreen =") == 1, "still one widescreen line after the second write");
    keymap::Config config = keymap::defaults();
    std::vector<std::string> p;
    keymap::parse(text, config, p);
    check(config.scale == 3 && p.empty(), "the scale line and the rest of the file survive");
    check(widescreen_of(keymap::with_widescreen("", true)) == 1, "an empty file gets the line");
    check(keymap::defaults().stretch && stretch_of(keymap::default_file_text()) == 1,
          "stretch is on by default and in the first-start file (the example is a comment)");
    check(stretch_of("stretch = on\n") == 1 && stretch_of("stretch = 1\n") == 1, "stretch on and 1");
    check(stretch_of("stretch = off\n") == 0 && stretch_of("stretch = 0\n") == 0, "stretch off and 0");
    check(stretch_of("  Stretch =  OFF \n") == 0, "stretch case and spaces");
    problems = 0;
    check(stretch_of("stretch = maybe\n", &problems) == 1 && problems == 1, "a bad stretch word is a problem and keeps stretch on");
    text = keymap::with_stretch(text, false);
    check(stretch_of(text) == 0 && count_lines(text, "stretch =") == 1, "with_stretch(false) is read back as off, one line");
    text = keymap::with_stretch(text, true);
    check(stretch_of(text) == 1 && count_lines(text, "stretch =") == 1 && widescreen_of(text) == 0 && count_lines(text, "widescreen =") == 1,
          "with_stretch(true) replaces the line and keeps the others");
    check(stretch_of(keymap::with_stretch("", false)) == 0, "an empty file gets the stretch line");
    int ww = 0, wh = 0;
    window_of(keymap::default_file_text(), ww, wh);
    check(ww == 0 && wh == 0, "the first-start file has no window line (the example is a comment)");
    window_of("window = 1440x900\n", ww, wh);
    check(ww == 1440 && wh == 900, "window WxH");
    window_of("  Window = 1440 X 900 \n", ww, wh);
    check(ww == 1440 && wh == 900, "window case and spaces");
    std::size_t window_problems = 0;
    window_of("window = 1440\n", ww, wh, &window_problems);
    check(ww == 0 && wh == 0 && window_problems == 1, "a window without a height is a problem");
    window_of("window = 100x100\n", ww, wh, &window_problems);
    check(ww == 0 && wh == 0 && window_problems == 1, "a too small window is a problem");
    window_of("window = 1440x900oops\n", ww, wh, &window_problems);
    check(ww == 0 && wh == 0 && window_problems == 1, "trailing junk after the window size is a problem");
    text = keymap::with_window(text, 1440, 900);
    window_of(text, ww, wh);
    check(ww == 1440 && wh == 900, "with_window is read back");
    check(count_lines(text, "window =") == 1, "one window line");
    text = keymap::with_window(text, 1920, 1080);
    window_of(text, ww, wh);
    check(ww == 1920 && wh == 1080, "with_window replaces the line");
    check(count_lines(text, "window =") == 1, "still one window line after the second write");
    keymap::Config window_config = keymap::defaults();
    std::vector<std::string> window_parse_problems;
    keymap::parse(text, window_config, window_parse_problems);
    check(window_config.scale == 3 && window_config.widescreen == 0 && window_parse_problems.empty(), "scale, widescreen and window lines live together");

    // RetroAchievements lines: switches, credentials, token and hash (shown in lower case), problems and rewrites.
    {
        keymap::Config ra = keymap::defaults();
        std::vector<std::string> ra_problems;
        keymap::parse(keymap::default_file_text(), ra, ra_problems);
        check(ra.ra_enabled && !ra.ra_hardcore && ra.ra_notifications, "default RA switches are on, softcore and notifications on");
        check(ra.ra_username.empty() && ra.ra_password.empty() && ra.ra_token.empty() && ra.ra_hash.empty(),
              "the first-start file has no active RA account lines");
        check(ra_problems.empty(), "the first-start file has no problems");
        ra = keymap::defaults();
        ra_problems.clear();
        keymap::parse("ra_enabled = off\nra_username = Player One\nra_password = secret pass\nra_token = ABC123\n"
                      "ra_hardcore = yes\nra_notifications = 0\nra_hash = 0123456789ABCDEF0123456789ABCDEF\n",
                      ra, ra_problems);
        check(!ra.ra_enabled, "ra_enabled = off");
        check(ra.ra_username == "Player One", "ra_username keeps its text");
        check(ra.ra_password == "secret pass", "ra_password keeps its text");
        check(ra.ra_token == "ABC123", "ra_token is read");
        check(ra.ra_hardcore, "ra_hardcore = yes");
        check(!ra.ra_notifications, "ra_notifications = 0");
        check(ra.ra_hash == "0123456789abcdef0123456789abcdef", "ra_hash is checked and lowered");
        check(ra_problems.empty(), "all RA lines read without problems");
        ra = keymap::defaults();
        keymap::parse("ra_enabled = maybe\nra_hardcore = 2\nra_notifications = sure\nra_hash = xyz\n", ra, ra_problems);
        check(ra.ra_enabled && !ra.ra_hardcore && ra.ra_notifications && ra.ra_hash.empty() && ra_problems.size() == 4,
              "bad RA values are reported and ignored");
        std::string file = keymap::default_file_text();
        file = keymap::with_ra_enabled(file, false);
        file = keymap::with_ra_hardcore(file, true);
        file = keymap::with_ra_notifications(file, false);
        keymap::Config rewritten = keymap::defaults();
        ra_problems.clear();
        keymap::parse(file, rewritten, ra_problems);
        check(!rewritten.ra_enabled && rewritten.ra_hardcore && !rewritten.ra_notifications && ra_problems.empty(),
              "with_ra_* values read back");
        check(count_lines(file, "ra_enabled =") == 1 && count_lines(file, "ra_hardcore =") == 1 &&
                  count_lines(file, "ra_notifications =") == 1,
              "one line of each RA switch after rewriting");
        file = keymap::with_ra_enabled(file, true);
        keymap::parse(file, rewritten, ra_problems);
        check(rewritten.ra_enabled, "with_ra_enabled replaces the line");
        file = keymap::with_ra_username(file, "Player One");
        file = keymap::with_ra_password(file, "secret # pass");
        keymap::parse(file, rewritten, ra_problems);
        check(rewritten.ra_username == "Player One" && rewritten.ra_password == "secret # pass" && ra_problems.empty(),
              "with_ra_username and with_ra_password are read back, even with ' #' in the password");
        check(count_lines(file, "ra_username =") == 1 && count_lines(file, "ra_password =") == 1,
              "one line of each RA credential after rewriting");
        file = keymap::with_ra_username(file, "Other");
        file = keymap::with_ra_password(file, "changed");
        keymap::parse(file, rewritten, ra_problems);
        check(rewritten.ra_username == "Other" && rewritten.ra_password == "changed", "a second RA credential write replaces the lines");
        check(count_lines(file, "ra_username =") == 1 && count_lines(file, "ra_password =") == 1,
              "still one line of each RA credential");
        file = keymap::with_ra_token(file, "");
        keymap::parse(file, rewritten, ra_problems);
        check(rewritten.ra_token.empty(), "with_ra_token empty clears the token");
        keymap::parse("ra_username = Bob # note\nra_password = pass #1\n", rewritten, ra_problems);
        check(rewritten.ra_username == "Bob # note" && rewritten.ra_password == "pass #1" && ra_problems.empty(),
              "credential lines keep '#' text instead of cutting a comment");
    }
    std::printf("keymap widescreen: %d failed\n", failed);
    return failed ? 1 : 0;
}
