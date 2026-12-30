// models.cpp - the plants and machines come out of ggscapes: its generator (../ggscapes/src/grow.h) is compiled in and asked by name.
#include "grow.h"
#include "models.h"

// ggscapes' globe and picture skies are not used here, so their data stays out of the exe
const EarthMaps& earthMaps() { static EarthMaps m; return m; }
const EarthFine& earthFine() { static EarthFine m; return m; }
float ubxNight(const float*) { return 0; }
bool ubxBake(const float*, int, int, int, const std::atomic<bool>&, std::vector<float>&, UbxLight&) { return false; }

static void copy(const grow::VtxP& v, size_t from, std::vector<MV>& out) {
    out.clear();
    for (size_t k = from; k < v->size(); k++) {
        const Vtx& q = (*v)[k];
        MV m;
        for (int i = 0; i < 3; i++) { m.p[i] = q.p[i]; m.n[i] = q.n[i]; m.c[i] = q.c[i]; }
        out.push_back(m);
    }
}
void growModel(const char* name, unsigned seed, std::vector<MV>& out, bool fine) {
    const grow::Preset* p = grow::preset(name);
    if (!p) { logf_("no ggscapes model called %s", name); out.clear(); return; }
    copy(grow::growNow(grow::madeOf(*p, seed), fine), 0, out);
}
void growMachine(const char* name, unsigned seed, std::vector<MV>& base, std::vector<MV>& house) {
    const grow::Preset* p = grow::preset(name);
    if (!p) { logf_("no ggscapes machine called %s", name); return; }
    grow::Made q = grow::madeOf(*p, seed + 7);
    q.v[grow::MC_ARM] = 0; q.v[grow::MC_TOOL] = 0; q.v[grow::MC_TURN] = 0;
    grow::VtxP all = grow::growNow(q, true);
    q.v[grow::MC_HOUSE] = 0; q.v[grow::MC_RAIL] = 0;
    grow::VtxP foot = grow::growNow(q, true); // what it stands on is always made first
    copy(foot, 0, base);
    copy(all, foot->size(), house);
}
