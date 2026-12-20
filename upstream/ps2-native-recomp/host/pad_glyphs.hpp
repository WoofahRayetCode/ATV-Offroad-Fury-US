#pragma once

#include "ps2/system.hpp"

#include <SDL.h>

#include <cctype>
#include <string>

// The button glyph family a controller asks for, from SDL's controller type and, for unknown or virtual pads, its name.
namespace padglyph {

inline bool contains_ci(const std::string &text, const char *word) {
    const std::string w = word;
    if (w.empty() || text.size() < w.size()) return false;
    for (std::size_t i = 0; i + w.size() <= text.size(); ++i) {
        bool same = true;
        for (std::size_t k = 0; k < w.size() && same; ++k)
            same = std::tolower(static_cast<unsigned char>(text[i + k])) == std::tolower(static_cast<unsigned char>(w[k]));
        if (same) return true;
    }
    return false;
}

inline ps2::PadGlyphs family(int sdl_type, const char *name) {
    switch (sdl_type) {
    case SDL_CONTROLLER_TYPE_PS3:
    case SDL_CONTROLLER_TYPE_PS4:
    case SDL_CONTROLLER_TYPE_PS5: return ps2::PadGlyphs::playstation;
    case SDL_CONTROLLER_TYPE_XBOX360:
    case SDL_CONTROLLER_TYPE_XBOXONE:
    case SDL_CONTROLLER_TYPE_AMAZON_LUNA:
    case SDL_CONTROLLER_TYPE_GOOGLE_STADIA:
    case SDL_CONTROLLER_TYPE_NVIDIA_SHIELD: return ps2::PadGlyphs::xbox;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return ps2::PadGlyphs::nintendo;
    default: break;
    }
    const std::string n = name ? name : "";
    if (contains_ci(n, "xbox") || contains_ci(n, "xinput") || contains_ci(n, "stadia") || contains_ci(n, "luna") ||
        contains_ci(n, "shield") || contains_ci(n, "steam"))
        return ps2::PadGlyphs::xbox;
    if (contains_ci(n, "nintendo") || contains_ci(n, "switch") || contains_ci(n, "joy-con") || contains_ci(n, "joycon") ||
        contains_ci(n, "pro controller"))
        return ps2::PadGlyphs::nintendo;
    if (contains_ci(n, "playstation") || contains_ci(n, "dualsense") || contains_ci(n, "dualshock") || contains_ci(n, "sony") ||
        contains_ci(n, "ps3") || contains_ci(n, "ps4") || contains_ci(n, "ps5") || contains_ci(n, "vita") ||
        contains_ci(n, "wireless controller"))
        return ps2::PadGlyphs::playstation;
    if (sdl_type == SDL_CONTROLLER_TYPE_VIRTUAL && n.rfind("ps2run virtual controller", 0) == 0) return ps2::PadGlyphs::playstation;
    return ps2::PadGlyphs::xbox;  // generic PC pads, Steam Controller/Deck and anything else with an ABXY layout
}

inline const char *family_name(ps2::PadGlyphs glyphs) {
    switch (glyphs) {
    case ps2::PadGlyphs::xbox: return "Xbox ABXY";
    case ps2::PadGlyphs::nintendo: return "Nintendo Switch";
    default: return "PlayStation shapes";
    }
}

inline bool fixed_by_env(const std::string &value) {
    return value == "off" || value == "0" || value == "xbox" || value == "1" || value == "nintendo" || value == "switch" ||
           value == "2" || value == "playstation" || value == "ps" || value == "ps2" || value == "3";
}

// SDL2 reports Switch face buttons by label by default (A right, B bottom), which would disagree with both the positional PS2
// pad mapping (A bottom -> Cross) and the Switch glyph labels drawn at those positions. Keep SDL positional.
inline void use_positional_button_labels() { SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0"); }

}  // namespace padglyph
