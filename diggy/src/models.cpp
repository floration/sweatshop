// models.cpp - the plants, stones and machines come out of ggscapes: its generator (../ggscapes/src/grow.h) is compiled in and asked by name.
#include "grow.h"
#include "models.h"

// ggscapes' globe and picture skies are not used here, so their data stays out of the exe
const EarthMaps& earthMaps() { static EarthMaps m; return m; }
const EarthFine& earthFine() { static EarthFine m; return m; }
float ubxNight(const float*) { return 0; }
bool ubxBake(const float*, int, int, int, const std::atomic<bool>&, std::vector<float>&, UbxLight&) { return false; }

void growModel(const char* name, unsigned seed, std::vector<MV>& out) {
    out.clear();
    const grow::Preset* p = grow::preset(name);
    if (!p) { logf_("no ggscapes model called %s", name); return; }
    auto v = grow::growNow(grow::madeOf(*p, seed), false);
    out.reserve(v->size());
    for (const Vtx& q : *v) {
        MV m;
        for (int i = 0; i < 3; i++) { m.p[i] = q.p[i]; m.n[i] = q.n[i]; m.c[i] = q.c[i]; }
        out.push_back(m);
    }
}
