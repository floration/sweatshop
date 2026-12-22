// funt.cpp - the picture effects of the funt project, run on a picture of the page. Their code is copied over as it is
// by tools/import.cpp, so it gets a namespace (and this file) to itself.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>
#include <utility>
#include <map>
#include <queue>
#include <numeric>
namespace funt_ {
#include "imported/funt/effects.h"
}
#include "funt.h"

int funt::count() { return (int)(sizeof funt_::kEffects / sizeof funt_::kEffects[0]); }
const char* funt::name(int i) { return funt_::kEffects[i].name; }
const char* funt::blurb(int i) { return funt_::kEffects[i].blurb; }
bool funt::original(int i) { return funt_::kEffects[i].original; }
void funt::run(int i, unsigned long long seed, std::vector<uint32_t>& px, int& w, int& h) {
    if (w < 64 || h < 64 || px.size() != (size_t)w * h) return;
    funt_::Image im(w, h, 0xFF000000u); im.p.swap(px); for (auto& c : im.p) c |= 0xFF000000u;
    funt_::Rng R(seed); funt_::kEffects[i].fn(im, R);
    if (im.w > 0 && im.h > 0 && im.p.size() == (size_t)im.w * im.h) { w = im.w; h = im.h; } else im.p.assign((size_t)w * h, 0xFF000000u);
    px.swap(im.p);
}
