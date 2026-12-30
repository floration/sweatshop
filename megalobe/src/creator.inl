// creator.inl - the city creator: a few pages of numbers on the left (they are a Recipe, see recipe.h), and what they come to on the right.
// The plan is a sketch: the same blocks and the same number of giants, but the real places are only found when the city is built.
Recipe draft; u32 draftSeed = 1; int tab = 0, drag = -1; std::string note; // drag: the number whose slider the mouse holds; note: shown on the title page
enum { TAB_ALL, TAB_DOWN, TAB_W, TAB_E, TAB_N, TAB_S, TAB_TALL, TAB_REST };
enum { SLIDE_X = 912, SLIDE_W = 200 };
struct Blot { int i, j, w, d, size; }; std::vector<Blot> sketch; Recipe sketched; u32 sketchedSeed = 0; int leftOut[7] = {};

static const char* kindWord(int k) { static const char* const N[] = { "", "HOMES", "WORKS", "SHOPS", "OFFICES" }; return N[k]; }
static const char* sideWord(int z) { static const char* const N[] = { "DOWNTOWN", "WEST", "EAST", "NORTH", "SOUTH" }; return N[z]; }
std::string dialName(int k) const {
    if (k == RK_W) return "BLOCKS WEST TO EAST"; if (k == RK_L) return "BLOCKS NORTH TO SOUTH"; if (k < RK_KIND) return "HOW DEEP"; if (k < RK_ULTRA) return "MADE OF";
    if (k == RK_ULTRA) return "ULTRASCRAPERS"; if (k < RK_HUGE) return "MEGASCRAPERS"; if (k < RK_WIDE) return "HUGE TOWERS"; if (k < RK_LARGE) { const int z = k - RK_WIDE; return !z || draft.kind[z - 1] == 2 ? "TERAFABS" : "SUPER WIDE BUILDINGS"; } if (k < RK_FULTRA) return "LARGE TOWERS";
    if (k == RK_FULTRA) return "TALLEST ULTRA"; if (k == RK_FMEGA) return "TALLEST MEGA"; if (k == RK_FHUGE) return "TALLEST HUGE"; if (k == RK_FLARGE) return "TALLEST LARGE"; if (k < RK_POOR) return std::string("THE REST, ") + sideWord(k - RK_TALL);
    if (k == RK_POOR) return "POOR QUARTERS"; if (k == RK_RICH) return "RICH QUARTERS"; if (k == RK_PARKS) return "PARKS"; if (k == RK_CARS) return "TRAFFIC"; if (k == RK_PEOPLE) return "PEOPLE ON FOOT"; return "SKYPORT";
}
std::string dialValue(int k) {
    const int v = dial(draft, k); const std::string n = std::to_string(v); if (k >= RK_DEEP && k < RK_KIND) return v ? n + " BLOCKS" : "NOT THERE"; if (k >= RK_KIND && k < RK_ULTRA) return kindWord(v);
    if (k >= RK_FULTRA && k < RK_TALL) return n + " FLOORS"; if ((k >= RK_TALL && k < RK_POOR) || (k >= RK_PARKS && k < RK_SKYPORT)) return n + "%"; if (k == RK_SKYPORT) return !v ? "NO" : trioFits(draft) ? "YES" : "NO ROOM"; return n;
}
void setDial(int k, int v) {
    const RecipeRange q = rangeOf(k); int& d = dial(draft, k); v = q.lo + (v - q.lo + q.step / 2) / q.step * q.step; v = tmax(q.lo, tmin(q.hi, v)); if (k >= RK_DEEP && k < RK_KIND && v && v < 4) v = d >= 4 && v < d ? 0 : 4; d = v; // a zone is at least four blocks deep, or not there
}
static bool wide_(int k) { const RecipeRange q = rangeOf(k); return q.hi - q.lo > 60; } // such a slider is finer at its lower end, where the ordinary cities are
void slide(int k, float x) { const RecipeRange q = rangeOf(k); float u = clampf((x - SLIDE_X) / SLIDE_W, 0, 1); if (wide_(k)) u *= u; const int v = q.lo + (int)(u * (q.hi - q.lo) + .5f); if (k >= RK_DEEP && k < RK_KIND && v < 4) dial(draft, k) = v < 2 ? 0 : 4; else setDial(k, v); }
int typed = 0, typedAt = -1; // a number being typed, and into which row
void type(int k, int digit) { if (rangeOf(k).hi < 10) return; if (typedAt != k) typed = 0, typedAt = k; typed = digit < 0 ? typed / 10 : tmin(99999, typed * 10 + digit); setDial(k, typed); } // digit -1: takes one back
void openCreator() { typedAt = -1; draft = C.rc; draftSeed = C.seed; go(PG_MAKE); tab = TAB_ALL; drag = -1; }
void creatorBack() { if (tab) { sel = tab - 1; tab = TAB_ALL; drag = -1; } else go(PG_TITLE), sel = 2; }
std::string zoneSays(int z) const { return draft.deep[z - 1] ? std::string(kindWord(draft.kind[z - 1])) + ", " + std::to_string(draft.deep[z - 1]) + " BLOCKS DEEP" : "NOT THERE"; }
void creatorItems(std::vector<Item>& m) const {
    auto put = [&](std::string n, int id, std::string v = "") { Item i = { n, v, id }; m.push_back(i); }; auto num = [&](int k) { put(dialName(k), I_DIAL + k, const_cast<Scene*>(this)->dialValue(k)); };
    if (tab == TAB_ALL) {
        put("DOWNTOWN", I_TAB + TAB_DOWN, std::to_string(draft.w) + " X " + std::to_string(draft.l) + " BLOCKS"); for (int z = 1; z < 5; z++) put(std::string(sideWord(z)) + "ERN ZONE", I_TAB + TAB_DOWN + z, zoneSays(z));
        put("HEIGHTS", I_TAB + TAB_TALL, "UP TO " + std::to_string(tmax(draft.ultra ? draft.fUltra : 0, tmax(draft.fMega, draft.fHuge))) + " FLOORS"); put("EVERYTHING ELSE", I_TAB + TAB_REST, "QUARTERS, PARKS, TRAFFIC"); put("CITY NUMBER", I_SEED, std::to_string(draftSeed)); put("SURPRISE ME", I_ANY); put("BACK TO THE STANDARD CITY", I_PLAIN); put("BUILD THIS CITY", I_BUILD);
    }
    if (tab == TAB_DOWN) for (int k : { (int)RK_W, (int)RK_L, (int)RK_ULTRA, (int)RK_MEGA, (int)RK_HUGE, (int)RK_WIDE, (int)RK_LARGE }) num(k);
    if (tab >= TAB_W && tab <= TAB_S) { const int z = tab - TAB_DOWN; num(RK_DEEP + z - 1); if (draft.deep[z - 1]) for (int k : { RK_KIND + z - 1, RK_MEGA + z, RK_HUGE + z, RK_WIDE + z, RK_LARGE + z, RK_TALL + z }) num(k); }
    if (tab == TAB_TALL) { for (int k : { (int)RK_FULTRA, (int)RK_FMEGA, (int)RK_FHUGE, (int)RK_FLARGE }) num(k); for (int z = 0; z < 5; z++) if (!z || draft.deep[z - 1]) num(RK_TALL + z); }
    if (tab == TAB_REST) for (int k : { (int)RK_SKYPORT, (int)RK_POOR, (int)RK_RICH, (int)RK_PARKS, (int)RK_CARS, (int)RK_PEOPLE }) num(k);
    put("BACK", I_BACK);
}
static float ringOf(const Recipe& r, int z, int* a) { // the blocks of a part of town: x, z, width, depth
    const int gz = r.deep[2] + r.l + r.deep[3]; const int A[5][4] = { { r.deep[0], r.deep[2], r.w, r.l }, { 0, 0, r.deep[0], gz }, { r.deep[0] + r.w, 0, r.deep[1], gz }, { r.deep[0], 0, r.w, r.deep[2] }, { r.deep[0], r.deep[2] + r.l, r.w, r.deep[3] } }; for (int k = 0; k < 4; k++) a[k] = A[z][k]; return (float)a[2] * a[3];
}
void plot() { // where everything might go
    if (sketchedSeed == draftSeed + 1 && alike(sketched, draft)) return; sketched = draft; sketchedSeed = draftSeed + 1; sketch.clear(); memset(leftOut, 0, sizeof leftOut); const Recipe& r = draft; const int gx = r.deep[0] + r.w + r.deep[1], gz = r.deep[2] + r.l + r.deep[3], hc = r.deep[0] + r.w / 2, jx = r.deep[2] + r.l * 3 / 5; std::vector<u8> own(gx * gz, 0); for (int j = 0; j < gz; j++) own[j * gx + hc] = 1; u32 s = draftSeed * 31 + 7;
    auto lay_ = [&](int i, int j, int w, int d, int size) { for (int b = j; b < j + d; b++) for (int a = i; a < i + w; a++) own[b * gx + a] = 1; const Blot o = { i, j, w, d, size }; sketch.push_back(o); };
    auto some = [&](int z, int w, int d, int size) { int a[4]; ringOf(r, z, a); if (a[2] >= w && a[3] >= d) for (int n = 0, most = sketch.size() > 600 ? 120 : 1500; n < most; n++) { const int i = a[0] + (int)(rnd01(s) * (a[2] - w + .999f)), j = a[1] + (int)(rnd01(s) * (a[3] - d + .999f)); bool ok = true; for (int y = j; y < j + d && ok; y++) for (int x = i; x < i + w && ok; x++) ok = !own[y * gx + x]; if (ok) { lay_(i, j, w, d, size); return; } } leftOut[size]++; };
    if (r.ultra) lay_(hc - 2, jx - 7, 5, 5, 3); const bool trio = trioFits(r); if (trio) lay_(hc - 9, jx - 18, 4, 4, 3), lay_(hc + 6, jx + 8, 3, 4, 3); for (int k = trio ? 3 : 1; k < r.ultra; k++) some(0, k & 1 ? 4 : 3, 4, 3);
    static const int WS[6][2] = { { 6, 10 }, { 7, 5 }, { 5, 6 }, { 4, 6 }, { 6, 4 }, { 4, 4 } }, MS[5][2] = { { 3, 3 }, { 4, 2 }, { 4, 4 }, { 2, 3 }, { 3, 3 } }, HS[8][2] = { { 2, 2 }, { 1, 1 }, { 1, 2 }, { 2, 1 }, { 2, 2 }, { 1, 1 }, { 1, 2 }, { 1, 1 } };
    for (int z = 0; z < 5; z++) { if (z && !r.deep[z - 1]) continue; for (int k = 0; k < r.wide[z]; k++) some(z, z ? 4 + k % 2 : WS[k % 6][0], z ? 5 - k % 2 : WS[k % 6][1], !z || r.kind[z - 1] == 2 ? 4 : 6); for (int k = 0; k < r.mega[z]; k++) some(z, MS[k % 5][0], MS[k % 5][1], 2); for (int k = 0; k < r.huge[z]; k++) some(z, HS[k % 8][0], HS[k % 8][1], 1); for (int k = 0; k < r.large[z]; k++) some(z, 1, 1, 5); }
}
void creatorPlan() {
    plot(); const Recipe& r = draft; const float W = ui.W, x0 = 1150, wide = W - 50 - x0; if (wide < 200) return; const int gx = r.deep[0] + r.w + r.deep[1], gz = r.deep[2] + r.l + r.deep[3], hc = r.deep[0] + r.w / 2, jx = r.deep[2] + r.l * 3 / 5;
    const int a0 = tmin(0, jx - 18), a1 = tmax(gz, jx + 18); const float s = tmin(wide / (gx + 16.3f), 600.f / (a1 - a0)), ox = x0 + (wide - s * (gx + 16.3f)) / 2, oy = 118 - a0 * s; auto X = [&](float x) { return ox + x * s; }; auto Y = [&](float y) { return oy + y * s; };
    ui.textf(x0 + wide / 2, 66, 3, hexC(U_PAPER), 1, "%d X %d BLOCKS, %.1f X %.1f KM", gx, gz, gx * CELL / 1000.f, gz * CELL / 1000.f);
    static const u32 Z[5] = { 0x3c4552, 0x4a5a3c, 0x57483c, 0x5a3f57, 0x3a5560 }; for (int z = 0; z < 5; z++) { int a[4]; if (ringOf(r, z, a) > 0) ui.rect(X((float)a[0]), Y((float)a[1]), a[2] * s, a[3] * s, hexC(Z[z ? r.kind[z - 1] : 0])); }
    if (s > 4) for (int i = 1; i < gx; i++) ui.rect(X((float)i) - .5f, Y(0), 1, gz * s, hexC(U_INK, .35f)); if (s > 4) for (int j = 1; j < gz; j++) ui.rect(X(0), Y((float)j) - .5f, gx * s, 1, hexC(U_INK, .35f));
    ui.rect(X(hc + .5f) - 2.5f, Y((float)a0), 5, (a1 - a0) * s, hexC(0xc9c4b4)); ui.rect(X(gx + 3.1f), Y(jx - 18.f), 13 * s, 36 * s, hexC(0x343b38)); for (int k = 0; k < 2; k++) ui.rect(X(gx + 10.7f + 4.4f * k), Y(jx - 18.f), tmax(2.f, .6f * s), 36 * s, hexC(0x7a828a)); ui.text(X(gx + 6.9f), Y((float)jx) - 9, "AIR", 2, hexC(U_PAPER, .9f), 1);
    static const u32 K[7] = { 0, 0x8fb0b8, 0xe0a050, 0xff7a3c, 0x8a6a6a, 0x7490a0, 0x6a7a8a }; for (const Blot& b : sketch) ui.rect(X(b.i + .12f), Y(b.j + .12f), (b.w - .24f) * s, (b.d - .24f) * s, hexC(K[b.size]));
    if (r.skyport && trioFits(r)) ui.line(X(hc - 3.f), Y(jx - 16.f), X(hc - 3.f), Y(jx - 2.f), tmax(3.f, .8f * s), hexC(0xf4f0e4)), ui.line(X(hc + 4.f), Y(jx - 6.f), X(hc + 4.f), Y(jx + 10.f), tmax(3.f, .8f * s), hexC(0xf4f0e4));
    for (int z = 0; z < 5; z++) { int a[4]; if (ringOf(r, z, a) <= 0) continue; const bool on = tab == TAB_DOWN + z || (tab == TAB_ALL && sel == z); const float l = X((float)a[0]), t = Y((float)a[1]), w = a[2] * s, h = a[3] * s; if (on) for (int e = 0; e < 4; e++) ui.rect(e == 1 ? l + w - 2 : l - 2, e == 3 ? t + h - 2 : t - 2, e < 2 ? 4 : w + 4, e < 2 ? h + 4 : 4, hexC(U_AMBER)); const char* n = z ? kindWord(r.kind[z - 1]) : "DOWNTOWN"; const float tw = textW(n) * 2.f + 10; if (tw < w + 30) ui.rect(l + w / 2 - tw / 2, t + h * (z ? .5f : .08f) - 12, tw, 24, hexC(U_INK, .8f)), ui.text(l + w / 2, t + h * (z ? .5f : .08f) - 9, n, 2, hexC(on ? U_AMBER : U_PAPER), 1); }
    std::string full; static const char* const N[7] = { "", "HUGE", "MEGA", "ULTRA", "TERAFAB", "LARGE", "WIDE" }; for (int k : { 3, 2, 1, 5, 4, 6 }) if (leftOut[k]) full += (full.empty() ? "" : ", ") + std::to_string(leftOut[k]) + " " + N[k];
    float y = 738; if (!full.empty()) ui.text(x0 + wide / 2, y, ("GETTING FULL: MAY LEAVE OUT " + full).c_str(), 2, hexC(U_AMBER), 1), y += 24; if (r.skyport && !trioFits(r)) ui.text(x0 + wide / 2, y, "A SKYPORT NEEDS 3 ULTRAS AND A DOWNTOWN OF 21 X 34", 2, hexC(U_AMBER), 1);
    // how tall, next to the tallest there is today
    struct { const char* n; int f; u32 c; } B[] = { { "BURJ", 163, 0x59626c }, { "LARGE", r.fLarge, K[5] }, { "HUGE", r.fHuge, K[1] }, { "MEGA", r.fMega, K[2] }, { "ULTRA", r.ultra ? r.fUltra : 0, K[3] } }; int most = 2000; for (auto& b : B) most = tmax(most, b.f); const float k_ = 180.f / most, step = wide / 5; ui.rect(x0, 990, wide, 2, hexC(U_PAPER, .5f)); for (int i = 0; i < 5; i++) { const float x = x0 + step * (i + .5f), h = B[i].f * k_; ui.rect(x - 13, 990 - h, 26, h, hexC(B[i].c)); ui.text(x, 1000, B[i].n, 2, hexC(U_PAPER, .9f), 1); ui.textf(x, 1024, 2, hexC(U_PAPER, .9f), 1, "%d", B[i].f); }
}
void creatorRow(const Item& it, float y, bool on) { // the slider of a number
    const int k = it.id - I_DIAL; if (k < 0 || k >= RECIPE_KEYS) return; const RecipeRange q = rangeOf(k); float u = (dial(draft, k) - q.lo) / (float)(q.hi - q.lo); if (wide_(k)) u = sqrtf(tmax(0.f, u)); ui.rect(SLIDE_X, y + 11, SLIDE_W, 5, hexC(U_PAPER, .28f)); ui.rect(SLIDE_X, y + 11, SLIDE_W * u, 5, hexC(on ? U_AMBER : U_BLUE)); ui.diamond(SLIDE_X + SLIDE_W * u, y + 13.5f, on ? 11.f : 8.f, hexC(on ? U_AMBER : U_BLUE));
}
void built() { // after the real thing: did everything find a place?
    std::string s; static const char* const N[7] = { "", "HUGE", "MEGA", "ULTRA", "TERAFAB", "LARGE", "WIDE" }; for (int k : { 3, 2, 1, 5, 4, 6 }) if (C.asked[k] > C.count[k]) s += (s.empty() ? "" : ", ") + std::to_string(C.asked[k] - C.count[k]) + " " + N[k]; note = s.empty() ? "" : "NO ROOM WAS LEFT FOR " + s;
}
