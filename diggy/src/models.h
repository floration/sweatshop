// models.h - what comes out of ggscapes' generator
#pragma once
#include <vector>
struct MV { float p[3]; signed char n[3]; unsigned char c[3]; };
void growModel(const char* name, unsigned seed, std::vector<MV>& out, bool fine = false);
// a digger without its arm, which the game moves itself: what it stands on, and the house on top of that
void growMachine(const char* name, unsigned seed, std::vector<MV>& base, std::vector<MV>& house);
