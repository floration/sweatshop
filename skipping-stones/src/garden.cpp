// garden.cpp - the door to ggscapes (ggs\): its plants, boulders and the noise its mountains are made of. It has its own vec3 and Vtx, so it
// is compiled apart and only plain numbers come out. See garden.h.
#include "../ggs/grow.h"
#include "../ggs/grounds.h"
#include "garden.h"

bool gardenGrow(const char* preset, unsigned seed, bool fine, std::vector<GardenVert>& out) {
    out.clear();
    const grow::Preset* p = grow::preset(preset);
    if (!p) return false;
    grow::VtxP v = grow::growNow(grow::madeOf(*p, seed), fine);
    for (const Vtx& q : *v) {
        GardenVert g;
        for (int i = 0; i < 3; i++) g.p[i] = q.p[i], g.n[i] = q.n[i] / 127.0f;
        for (int i = 0; i < 4; i++) g.c[i] = q.c[i];
        out.push_back(g);
    }
    return true;
}
float gardenRidges(double x, double z, unsigned seed, int octaves) { return grounds::ridgedD(x, z, seed, octaves); }
float gardenHills(double x, double z, unsigned seed, int octaves) { return grounds::fbmD(x, z, seed, octaves); }
