#pragma once

// RetroAchievements game hash for the PlayStation 2 (host/ra_hash.cpp). The official rcheevos rule: MD5 of the boot
// executable's name as SYSTEM.CNF writes it, followed by the executable's bytes. From a disc image rcheevos reads
// SYSTEM.CNF and the executable itself; from a program file (ps2run game.elf) the file's name and bytes give the same
// hash. Checks the override text of the keys.ini line ra_hash too.

#include <string>

namespace rahash {

// True and a 32 character lower-case hash for a disc image (.iso) or a program file (ELF).
bool from_file(const std::string &path, std::string &hash, std::string &error);
// True when text is 32 hexadecimal digits; hash is returned in lower case.
bool normalize(const std::string &text, std::string &hash);

}  // namespace rahash
