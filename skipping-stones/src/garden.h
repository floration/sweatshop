// garden.h - what the game takes from ggscapes
#pragma once
#include <vector>
struct GardenVert { float p[3], n[3]; unsigned char c[4]; };
bool gardenGrow(const char* preset, unsigned seed, bool fine, std::vector<GardenVert>& out);   // three corners to a triangle, meters, y up
float gardenRidges(double x, double z, unsigned seed, int octaves);   // 0 to 1, sharp crests
float gardenHills(double x, double z, unsigned seed, int octaves);    // 0 to 1, soft
