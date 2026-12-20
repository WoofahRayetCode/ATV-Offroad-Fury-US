// Tests controller glyph detection without hardware: the SDL controller type/name mapping, and the window's first-button-press
// switch to the detected family (and reset to PlayStation shapes when port 1's controller is unplugged). No game is needed.
//
//   ninja -C build/native-<game> ps2padglyphtest && build/native-<game>/ps2padglyphtest

#define SDL_MAIN_HANDLED
#include "pad_glyphs.hpp"
#include "ps2/system.hpp"
#include "window.hpp"

#include <SDL.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

int g_checks = 0, g_failed = 0;

void check(bool ok, const char *format, ...) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  [%s] ", ok ? "ok" : "FAIL");
    va_list args;
    va_start(args, format);
    std::vprintf(format, args);
    va_end(args);
    std::printf("\n");
}

void set_env(const char *name, const char *value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value) setenv(name, value, 1);
    else unsetenv(name);
#endif
}

struct Virtual {
    SDL_Joystick *joystick = nullptr;
    int device = -1;
};

Virtual g_virtual;

void plug(const char *name) {
    SDL_VirtualJoystickDesc desc;
    SDL_zero(desc);
    desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    desc.naxes = SDL_CONTROLLER_AXIS_MAX;
    desc.nbuttons = SDL_CONTROLLER_BUTTON_DPAD_RIGHT + 1;
    desc.name = name;
    g_virtual.device = SDL_JoystickAttachVirtualEx(&desc);
    g_virtual.joystick = g_virtual.device >= 0 ? SDL_JoystickOpen(g_virtual.device) : nullptr;
    if (!g_virtual.joystick) {
        std::printf("cannot attach virtual controller %s: %s\n", name, SDL_GetError());
        return;
    }
    SDL_JoystickSetVirtualAxis(g_virtual.joystick, SDL_CONTROLLER_AXIS_TRIGGERLEFT, SDL_JOYSTICK_AXIS_MIN);
    SDL_JoystickSetVirtualAxis(g_virtual.joystick, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, SDL_JOYSTICK_AXIS_MIN);
}

void unplug() {
    if (!g_virtual.joystick) return;
    SDL_JoystickClose(g_virtual.joystick);
    SDL_JoystickDetachVirtual(g_virtual.device);
    g_virtual = Virtual{};
}

void pump() { poll_input(); }

void press_button(SDL_GameControllerButton button) {
    if (!g_virtual.joystick) return;
    SDL_JoystickSetVirtualButton(g_virtual.joystick, button, SDL_PRESSED);
    pump();
    SDL_JoystickSetVirtualButton(g_virtual.joystick, button, SDL_RELEASED);
    pump();
}

}  // namespace

int main() {
    set_env("PS2_PAD_GLYPHS", nullptr);
    set_env("PS2_PAD_NO_HARDWARE", "1");
    ps2::set_pad_glyphs(ps2::PadGlyphs::playstation);
    padglyph::use_positional_button_labels();
    if (SDL_Init(SDL_INIT_GAMECONTROLLER) != 0) {
        std::printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    pump();
    check(std::string(SDL_GetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS)) == "0",
          "Switch pads report face buttons by position (SDL_GAMECONTROLLER_USE_BUTTON_LABELS=0)");

    std::printf("controller type and name mapping:\n");
    struct Case {
        int type;
        const char *name;
        ps2::PadGlyphs want;
    };
    const Case cases[] = {
        {SDL_CONTROLLER_TYPE_XBOX360, nullptr, ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_XBOXONE, nullptr, ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_PS3, nullptr, ps2::PadGlyphs::playstation},
        {SDL_CONTROLLER_TYPE_PS4, nullptr, ps2::PadGlyphs::playstation},
        {SDL_CONTROLLER_TYPE_PS5, nullptr, ps2::PadGlyphs::playstation},
        {SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO, nullptr, ps2::PadGlyphs::nintendo},
        {SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT, nullptr, ps2::PadGlyphs::nintendo},
        {SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT, nullptr, ps2::PadGlyphs::nintendo},
        {SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR, nullptr, ps2::PadGlyphs::nintendo},
        {SDL_CONTROLLER_TYPE_AMAZON_LUNA, nullptr, ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_GOOGLE_STADIA, nullptr, ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_NVIDIA_SHIELD, nullptr, ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "Xbox Wireless Controller", ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "Wireless Controller", ps2::PadGlyphs::playstation},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "Pro Controller", ps2::PadGlyphs::nintendo},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "Steam Controller", ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "8BitDo Pro 2", ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_UNKNOWN, nullptr, ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "Nintendo Switch Pro Controller", ps2::PadGlyphs::nintendo},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "Joy-Con (L)", ps2::PadGlyphs::nintendo},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "DualSense Wireless Controller", ps2::PadGlyphs::playstation},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "DualShock 4", ps2::PadGlyphs::playstation},
        {SDL_CONTROLLER_TYPE_UNKNOWN, "PS5 Controller", ps2::PadGlyphs::playstation},
        {SDL_CONTROLLER_TYPE_VIRTUAL, "ps2run virtual controller 0", ps2::PadGlyphs::playstation},
        {SDL_CONTROLLER_TYPE_VIRTUAL, "Xbox Wireless Controller", ps2::PadGlyphs::xbox},
        {SDL_CONTROLLER_TYPE_VIRTUAL, "Nintendo Switch Pro Controller", ps2::PadGlyphs::nintendo},
    };
    for (const Case &c : cases)
        check(padglyph::family(c.type, c.name) == c.want, "type %d \"%s\" -> %s", c.type, c.name ? c.name : "(null)",
              padglyph::family_name(c.want));
    check(padglyph::fixed_by_env("xbox") && padglyph::fixed_by_env("off") && padglyph::fixed_by_env("nintendo") &&
              padglyph::fixed_by_env("playstation") && !padglyph::fixed_by_env("auto") && !padglyph::fixed_by_env(""),
          "PS2_PAD_GLYPHS fixed modes");

    std::printf("first button press switches the glyphs:\n");
    ps2::set_pad_glyphs(ps2::PadGlyphs::playstation);
    plug("Xbox Wireless Controller");
    pump();
    pump();
    check(ps2::pad_glyphs() == ps2::PadGlyphs::playstation, "plugging a controller in does not switch the glyphs");
    press_button(SDL_CONTROLLER_BUTTON_A);
    check(ps2::pad_glyphs() == ps2::PadGlyphs::xbox, "first button press on an Xbox controller selects Xbox glyphs");
    unplug();
    pump();
    pump();
    check(ps2::pad_glyphs() == ps2::PadGlyphs::playstation, "unplugging the controller returns to PlayStation shapes");

    plug("Nintendo Switch Pro Controller");
    pump();
    pump();
    check(ps2::pad_glyphs() == ps2::PadGlyphs::playstation, "plugging the Switch controller in does not switch yet");
    press_button(SDL_CONTROLLER_BUTTON_B);
    check(ps2::pad_glyphs() == ps2::PadGlyphs::nintendo, "first button press on a Switch controller selects Nintendo glyphs");
    unplug();
    pump();
    pump();

    plug("DualSense Wireless Controller");
    pump();
    pump();
    press_button(SDL_CONTROLLER_BUTTON_X);
    check(ps2::pad_glyphs() == ps2::PadGlyphs::playstation, "first button press on a PS5 controller keeps PlayStation shapes");
    unplug();
    pump();
    pump();

    SDL_Quit();
    std::printf("pad glyph test: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
