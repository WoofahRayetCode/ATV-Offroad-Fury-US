#include "ra_hash.hpp"

#include "ps2/os.hpp"
#include "../third_party/rcheevos/include/rc_consoles.h"
#include "../third_party/rcheevos/include/rc_hash.h"
#include "../third_party/rcheevos/src/util/md5.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <vector>

namespace rahash {
namespace {

std::string g_hash_error;

void RC_CCONV note_hash_error(const char *message) {
    if (message && *message) g_hash_error = message;
}

std::string hex(const unsigned char digest[16]) {
    static const char kDigits[] = "0123456789abcdef";
    std::string out;
    out.reserve(32);
    for (int i = 0; i < 16; ++i) {
        out += kDigits[digest[i] >> 4];
        out += kDigits[digest[i] & 0x0F];
    }
    return out;
}

std::string boot_name(const std::string &path) {
    std::string name = path.substr(path.find_last_of("/\\:") + 1);
    const std::size_t semicolon = name.find(';');
    if (semicolon != std::string::npos) name.resize(semicolon);
    return name;
}

}  // namespace

bool normalize(const std::string &text, std::string &hash) {
    std::string out;
    out.reserve(text.size());
    for (unsigned char c : text) {
        if (std::isspace(c)) continue;
        if (!std::isxdigit(c)) return false;
        out += static_cast<char>(std::tolower(c));
    }
    if (out.size() != 32) return false;
    hash = out;
    return true;
}

bool from_file(const std::string &path, std::string &hash, std::string &error) {
    hash.clear();
    error.clear();
    if (path.empty()) {
        error = "no disc image or program file";
        return false;
    }
    // A plain ELF file: MD5(boot executable name + file bytes).
    std::FILE *file = ps2::os::open(path, "rb");
    if (!file) {
        error = "cannot open " + path;
        return false;
    }
    const std::string name = boot_name(path);
    if (name.empty()) {
        std::fclose(file);
        error = "the program file has no name";
        return false;
    }
    char head[4] = {};
    const std::size_t got = std::fread(head, 1, sizeof(head), file);
    std::rewind(file);
    const bool is_elf = got == 4 && std::memcmp(head, "\x7f" "ELF", 4) == 0;
    if (is_elf) {
        md5_state_t md5;
        md5_init(&md5);
        md5_append(&md5, reinterpret_cast<const md5_byte_t *>(name.data()), static_cast<int>(name.size()));
        std::vector<unsigned char> buffer(1u << 16);
        std::size_t n;
        while ((n = std::fread(buffer.data(), 1, buffer.size(), file)) > 0)
            md5_append(&md5, buffer.data(), static_cast<int>(n));
        const bool read_error = std::ferror(file) != 0;
        std::fclose(file);
        if (read_error) {
            error = "cannot read " + path;
            return false;
        }
        md5_byte_t digest[16];
        md5_finish(&md5, digest);
        hash = hex(digest);
        return true;
    }
    std::fclose(file);

    // A disc image: rcheevos' PlayStation 2 hash (SYSTEM.CNF's BOOT2 executable name + its bytes).
    g_hash_error.clear();
    rc_hash_init_error_message_callback(note_hash_error);
    char result[33] = {};
    const int ok = rc_hash_generate_from_file(result, RC_CONSOLE_PLAYSTATION_2, path.c_str());
    rc_hash_init_error_message_callback(nullptr);
    if (!ok || std::strlen(result) != 32) {
        error = g_hash_error.empty() ? "cannot identify the game on the disc image" : g_hash_error;
        return false;
    }
    hash = result;
    return true;
}

}  // namespace rahash
