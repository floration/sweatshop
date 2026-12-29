// models.h - what comes out of ggscapes' generator
#pragma once
#include <vector>
struct MV { float p[3]; signed char n[3]; unsigned char c[3]; };
void growModel(const char* name, unsigned seed, std::vector<MV>& out);
