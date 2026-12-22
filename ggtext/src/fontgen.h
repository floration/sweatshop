// fontgen: every font from the other sweatshop projects, rebuilt as TrueType in memory when it is asked for.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace fontgen {
enum Kind { SMITH, SETS, DRAWN, VESPER_, VESPER_PIX, FILE_, FON };
struct Entry { std::string name, group; int kind, a, b; };   // a, b: which one, by kind
struct Group { std::string name; int first, count; };
const std::vector<Entry>& list();                            // everything except the installed fonts
const std::vector<Group>& groups();
extern const char* const CUTS[5];                            // Regular, Bold, Light, Condensed, Loose (genre fonts only)
// Builds the font as TrueType. `only`: just these characters (for a preview), or null for all of them.
// File fonts take their bytes from `file`; they only get their name changed so they can't clash with installed ones.
std::vector<uint8_t> build(int index, int cut, const wchar_t* only, const std::string& family, const uint8_t* file = nullptr, size_t fileSize = 0);
}
