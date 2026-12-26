// times.inc - included inside struct Game: the clock, the weather, the seasons, and the light they make.
// One real second is one minute in the game, so a day takes 24 minutes. A season has three days.
static const int SEASON_DAYS = 3, SLOT = 360 /* the weather can change every six hours */, SLOTS = SEASON_DAYS * 4; enum Skies { SK_SUN, SK_CLOUDS, SK_RAIN, SK_FOG, SK_STORM };
double clock = 480; u32 seed = 1; int force = -1 /* tests and pictures pick their own weather */; bool frozen = false; float restWait = 0; double restTo = 0; std::vector<int> benches;
// the air changes slowly from one kind of weather to the next
float cover = 0, rainK = 0, snowK = 0, fogK = 0, wet = 0, wind = 0.2f, stormK = 0, flash = 0, flashWait = 6, thunder = -1, seas[4] = { 1, 0, 0, 0 };

float hour() const { return (float)fmod(clock / 60, 24.0); }
int day() const { return (int)(clock / 1440); }
int seasonAt(double t) const { return (int)(t / 1440) / SEASON_DAYS % 4; }
int season() const { return seasonAt(clock); }
u32 dice(u32 n) const { u32 h = (n + 1) * 2654435761u ^ seed * 0x9E3779B9u; h ^= h >> 15; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; return h ^ h >> 16; }
// Every season has one storm and one day of rain at least; the rest is luck. The same save always gets the same weather, so it can be told in advance.
int skyAt(double t) const {
    if (force >= 0) return force; const int slot = (int)(t / SLOT), sn = slot / SLOTS, k = slot % SLOTS, st = 4 + (int)(dice(sn * 7 + 3) % 7), ra = 3 + (st - 3 + 4) % 8; if (slot < 3) return SK_SUN; if (k == st) return SK_STORM; if (k == st + 1) return SK_SUN; if (k == ra) return SK_RAIN;
    static const float P[4][3] = { { 0.20f, 0.18f, 0.14f }, { 0.14f, 0.10f, 0.08f }, { 0.24f, 0.16f, 0.22f }, { 0.22f, 0.26f, 0.10f } }; const float* p = P[sn % 4]; const float x = (dice(slot * 13 + 5) >> 8) / 16777216.0f; if (x < p[0]) return SK_CLOUDS; if (x < p[0] + p[1]) return SK_RAIN; if (x < p[0] + p[1] + p[2] && slot % 4 != 2) return SK_FOG; return SK_SUN;
}
int sky() const { return skyAt(clock); }
bool raining() const { const int s = sky(); return s == SK_RAIN || s == SK_STORM; }
bool clearSky() const { const int s = sky(); return s == SK_SUN || s == SK_CLOUDS; }
static const char* skyName(int s, int sn) { static const char* N[5] = { "Clear", "Cloudy", "Rain", "Fog", "Storm" }; return sn == 3 && s == SK_RAIN ? "Snow" : sn == 3 && s == SK_STORM ? "Snowstorm" : N[s]; }
// Is it the right time for this find? The island is warm all year.
bool on(int item, bool isle = false) const { const WhenDef w = whenOf(item); const float h = hour(); if (w.from < w.to ? h < w.from || h >= w.to : h < w.from && h >= w.to) return false; if (!isle && !(w.seasons >> season() & 1)) return false; return w.sky == ANY_SKY || (w.sky == IN_RAIN && raining()) || (w.sky == CLEAR_SKY && clearSky()); }
bool goodLight(int item) const { const float h = hour(); switch (whenOf(item).light) { case MOONLIGHT: return clearSky() && (h >= 20.5f || h < 4.5f); case RAINLIGHT: return raining(); default: return clearSky() && ((h >= 5.5f && h < 9) || (h >= 16.5f && h < 20)); } }
static const char* lightHint(int item) { switch (whenOf(item).light) { case MOONLIGHT: return "Moonlight under a clear sky suits this one"; case RAINLIGHT: return "This one looks best in the rain"; default: return "Low sun is better: early morning or evening, clear sky"; } }
bool fruitless(const Tree& t) const { const u32 k = P->inst[t.inst].kind; return (k == K_APPLE || k == K_PEAR) && season() == 3; }

// the sea leaves things behind once a storm is over
void washUp() {
    for (size_t k = 0; k < items.size();) { if (whenOf(items[k].item).sky == AFTER_STORM && items[k].wild && act != A_GRAB) items.erase(items.begin() + k); else k++; }
    auto put = [&](int item, bool isle, int n) { for (int i = 0; i < n; i++) { vec3 p; if (spot(1, isle, p, time > 1 ? 6.0f : 0.0f)) addItem(item, p, 0, true, isle, p.y); } }; put(BOTTLE, false, 1); put(AMBER, false, 2); put(AMBER, true, 1); put(SCALLOP, false, 3); put(STARFISH, false, 2); put(CONCH, true, 2); toast("The storm left things on the beaches", BOTTLE);
}
void newSeason() { static const char* S[4] = { "Spring is here. The meadows are blooming", "Summer is here. Watch the meadows at night", "Autumn is here. The leaves are turning", "Winter is here. Everything is white" }; toast(S[season()]); for (auto& t : trees) if (fruitless(t)) t.left = 0, t.wait = rnd(5, 30); }
void advance(double minutes) {
    const int s0 = (int)(clock / SLOT), sn = season(); clock += minutes; roomsAdvance((float)minutes); const int s1 = (int)(clock / SLOT); bool wash = false; for (int s = s0 + 1; s <= s1; s++) wash = wash || (skyAt((s - 1.0) * SLOT) == SK_STORM && skyAt((double)s * SLOT) != SK_STORM); if (season() != sn) newSeason(); if (wash) washUp();
}
void updateAir(float dt, bool now = false) {
    const int s = sky(); const bool cold = season() == 3 && !isIsle(pos), wetSky = s == SK_RAIN || s == SK_STORM; static const float C[5] = { 0.06f, 0.55f, 0.88f, 0.55f, 1.0f }, W[5] = { 0.2f, 0.35f, 0.5f, 0.05f, 1.6f }; auto to = [&](float& v, float t, float k) { v = now ? t : damp(v, t, k, dt); };
    const float r = !wetSky ? 0 : s == SK_STORM ? 1.0f : 0.55f; to(cover, C[s], 0.25f); to(rainK, cold ? 0 : r, 0.35f); to(snowK, cold ? r : 0, 0.35f); to(fogK, s == SK_FOG ? 1 : s == SK_STORM ? 0.35f : wetSky ? 0.18f : 0, 0.2f); to(wind, W[s], 0.4f); to(stormK, s == SK_STORM ? 1.0f : 0.0f, 0.3f); to(wet, cold ? 0 : r > 0 ? 1.0f : 0, r > 0 ? 0.12f : 0.02f); for (int i = 0; i < 4; i++) to(seas[i], season() == i ? 1.0f : 0.0f, 0.5f);
    flash = now ? 0 : damp(flash, 0, 7, dt); if (now) { thunder = -1; return; } if (s == SK_STORM && !cold && (flashWait -= dt) < 0) { flashWait = rnd() < 0.3f ? 0.18f : rnd(5, 16); flash = rnd(0.6f, 1.0f); if (thunder < 0) thunder = rnd(0.4f, 2.4f); } if (thunder >= 0 && (thunder -= dt) < 0) { thunder = -1; play(S_THUNDER, inside ? 0.35f : 0.8f, rnd(0.75f, 1.1f)); }
}
// Resting on a bench skips to a later hour. Not twice in a row, or one could sleep from storm to storm for what they wash up.
double nextAt(float h) const { double t = floor(clock / 1440) * 1440 + h * 60; if (t < clock + 30) t += 1440; return t; }
void rest(double t) { menu = M_NONE; restTo = t; fadeTo = 100; }
void wake() { advance(restTo - clock); updateAir(0, true); restWait = 180; for (auto& b : bugs) placeBug(b); for (auto& f : fish) if (!on(f.item, isIsle(f.p))) placeFish(f); for (size_t k = 0; k < items.size();) { if (items[k].wild && whenOf(items[k].item).sky != AFTER_STORM && !on(items[k].item, items[k].isle)) items.erase(items.begin() + k); else k++; } for (auto& a : patches) if (a.want > 1) grow(a, 6); /* what grows quickly is back */ for (auto& t : trees) t.wait = 0; for (auto& o : ores) o.wait = 0; const float h = hour(); toast(h < 11 ? "Good morning" : h < 16 ? "Good day" : h < 21 ? "Good evening" : "It is dark now"); saveWait = tmin(saveWait, 1.0f); }

// ------------------------------------------------------------------ what the light looks like right now
std::vector<vec3> lampAt; std::vector<float> lampK;
void atmosphere(FrameDesc& f) const {
    auto put = [](float* o, vec3 v, float w) { o[0] = v.x; o[1] = v.y; o[2] = v.z; o[3] = w; }; auto lum = [](vec3 c) { return dot(c, V(0.3f, 0.59f, 0.11f)); }; Air& a = f.air; memset(&a, 0, sizeof a); const float h = hour(), hh = h < 12 ? h + 24 : h;
    const float night = 1 - smooth(5.0f, 6.6f, h) * smooth(21.0f, 19.3f, h), dusk = tmax(smooth(4.9f, 6.1f, h) * smooth(9.6f, 6.9f, h), smooth(15.8f, 18.4f, h) * smooth(21.0f, 19.7f, h)), up = smooth(5.6f, 6.8f, h) * smooth(20.3f, 19.0f, h), moonUp = smooth(20.5f, 21.8f, hh) * smooth(29.5f, 28.2f, hh);
    if (!inside) { const float k = clampf((h - 5.6f) / 14.7f, 0, 1) * PI, m = (hh - 20.3f) / 9.3f * PI; f.sun = h > 5.6f && h < 20.3f ? norm(V(cosf(k) * 0.85f, 0.20f + 0.86f * sinf(k), 0.55f)) : norm(V(cosf(m) * 0.5f, 0.75f + 0.3f * sinf(m), 0.45f)); }
    const float c = cover, open = 1 - 0.85f * powf(c, 1.4f); vec3 sun = mix(V(1.40f, 1.302f, 1.092f), V(1.60f, 0.84f, 0.38f), dusk) * up + V(0.20f, 0.29f, 0.50f) * moonUp; sun = sun * open;
    vec3 amb = mix(V(0.561f, 0.697f, 0.85f), V(0.135f, 0.185f, 0.345f), night); amb = mix(amb, V(0.60f, 0.49f, 0.56f) * (1 - 0.6f * night), dusk * 0.7f); amb = mix(amb, V(0.95f, 1.0f, 1.06f) * (lum(amb) * (1.18f - 0.38f * stormK)), clampf(c * 0.9f, 0, 1)); amb += V(0.55f, 0.65f, 0.90f) * flash;
    vec3 far_ = mix(V(0.50f, 0.76f, 0.92f), V(0.045f, 0.075f, 0.16f), night); far_ = mix(far_, V(0.90f, 0.60f, 0.46f) * (1 - 0.75f * night), dusk * 0.8f); far_ = mix(far_, V(0.70f, 0.78f, 0.82f) * tmax(0.09f, (1 - 0.90f * night) * (1 - 0.42f * stormK)), clampf(c * 0.95f, 0, 1)); far_ += V(0.25f, 0.3f, 0.4f) * flash;
    vec3 hor = mix(V(0.769f, 0.922f, 0.969f), V(0.095f, 0.15f, 0.29f), night), zen = mix(V(0.247f, 0.576f, 0.867f), V(0.020f, 0.040f, 0.115f), night); hor = mix(hor, V(0.99f, 0.73f, 0.50f), dusk * (1 - 0.6f * night)); zen = mix(zen, V(0.36f, 0.42f, 0.68f), dusk * 0.75f * (1 - 0.7f * night)); const float g = (1 - 0.87f * night) * (1 - 0.36f * stormK); hor = mix(hor, V(0.74f, 0.80f, 0.84f) * g, clampf(c * 1.05f - 0.05f, 0, 1)); zen = mix(zen, V(0.50f, 0.58f, 0.66f) * g, clampf(c * 1.05f - 0.05f, 0, 1)); hor += V(0.35f, 0.38f, 0.42f) * flash; zen += V(0.25f, 0.28f, 0.34f) * flash;
    const float lamps = tmax(smooth(0.12f, 0.65f, night), 0.55f * stormK); put(a.sunC, sun, lamps); put(a.skyC, amb, clampf(lum(amb) / 0.671f, 0.20f, 1.15f)); put(a.hazeC, far_, fogK); put(a.skyA, hor, c); put(a.skyB, zen, night * clampf(1 - c * 1.2f, 0, 1)); for (int i = 0; i < 4; i++) a.seas[i] = seas[i]; put(a.wx, V(rainK, snowK, wet), wind); put(a.misc, V(dusk, flash, night), 0);
    const float mm = (hh - 20.3f) / 9.3f; put(a.moon, norm(V(0.75f - 1.5f * mm, 0.24f + 0.10f * sinf(mm * PI), -1)), moonUp);
    int n = 0; for (size_t i = 0; i < lampAt.size() && n < 11; i++) put(a.lamp[n++], lampAt[i], lampK[i]); if (menu != M_TITLE) put(a.lamp[n++], pos + V(0, 1.9f, 0), 0.30f); for (auto& b : bugs) if (b.item == FIREFLY && b.wait <= 0 && n < 16) put(a.lamp[n++], b.p, -1.1f * (0.35f + 0.65f * blink(b)));
}
static float blink(const Bug& b) { return smooth(-0.2f, 0.7f, sinf(b.t * 2.1f + b.home.x * 3)); }

// ------------------------------------------------------------------ on the screen
// drawn from circles and lines: sun, moon, clouds, drops, flakes, fog, a bolt. Fits into s by s
void skyIcon(float x, float y, float s, int k, bool dark, bool cold, u32 back = PANEL) {
    auto dot_ = [&](float a, float b, float r, u32 c) { ui.box(x + a * s - r * s, y + b * s - r * s, 2 * r * s, 2 * r * s, r * s, col(c)); }; auto ln = [&](float a, float b, float c, float d, float w, u32 q) { ui.line(x + a * s, y + b * s, x + c * s, y + d * s, w * s, col(q)); };
    auto cloud = [&](float dx, float dy, u32 c) { dot_(0.30f + dx, 0.52f + dy, 0.15f, c); dot_(0.50f + dx, 0.42f + dy, 0.20f, c); dot_(0.70f + dx, 0.53f + dy, 0.14f, c); ui.box(x + (0.17f + dx) * s, y + (0.50f + dy) * s, 0.66f * s, 0.17f * s, 0.08f * s, col(c)); };
    auto orb = [&](float cx, float cy_, float r) { if (dark) { dot_(cx, cy_, r, 0xf0c64c); dot_(cx + r * 0.52f, cy_ - r * 0.26f, r * 0.86f, back); } else { for (int i = 0; i < 8; i++) { const float a = i * PI / 4 + 0.2f; ln(cx + cosf(a) * r * 1.32f, cy_ + sinf(a) * r * 1.32f, cx + cosf(a) * r * 1.72f, cy_ + sinf(a) * r * 1.72f, 0.065f, 0xf2a93a); } dot_(cx, cy_, r, 0xf6b93f); } };
    if (k == SK_SUN) orb(0.5f, 0.5f, dark ? 0.34f : 0.25f); if (k == SK_CLOUDS) { orb(0.66f, 0.34f, dark ? 0.22f : 0.17f); cloud(-0.06f, 0.10f, 0x9fb6c4); } if (k == SK_FOG) for (int i = 0; i < 4; i++) ln(i & 1 ? 0.24f : 0.12f, 0.24f + i * 0.17f, i & 1 ? 0.90f : 0.76f, 0.24f + i * 0.17f, 0.085f, 0x9fb6c4);
    if (k == SK_RAIN || k == SK_STORM) { cloud(0, -0.12f, k == SK_STORM ? 0x5f7584 : 0x8fa8b7); for (int i = 0; i < 3; i++) { const float a = 0.30f + i * 0.20f; if (cold) dot_(a, 0.76f + (i & 1) * 0.11f, 0.05f, 0x7fb6d6); else if (k == SK_RAIN || i != 1) ln(a, 0.68f, a - 0.07f, 0.88f, 0.065f, 0x3f9fd8); } if (k == SK_STORM && !cold) { ln(0.55f, 0.54f, 0.44f, 0.74f, 0.08f, 0xf2b233); ln(0.44f, 0.74f, 0.57f, 0.73f, 0.08f, 0xf2b233); ln(0.57f, 0.73f, 0.47f, 0.95f, 0.08f, 0xf2b233); } }
}
bool darkAt(double t) const { const float h = (float)fmod(t / 60, 24.0); return h < 5.8f || h >= 20.2f; }
void timePill(float x, float y) { char b[40]; const int q = (int)(clock / 10) * 10; const std::string t = clockText((q % 1440) / 60.0f, true); snprintf(b, sizeof b, "%s %d", SEASON[season()], day() % SEASON_DAYS + 1); const float wt = ui.f->width("12:00 PM", 16), wd = ui.f->width(b, 15); ui.pill(x, y, 58 + wt + wd + 16, 38); skyIcon(x + 9, y + 3, 32, sky(), darkAt(clock), season() == 3 && !isIsle(pos)); ui.text(t.c_str(), x + 48, y + 25, 16, col(INK), 0, 0.03f); ui.text(b, x + 58 + wt, y + 25, 15, col(INK2)); }
// a small sun next to a photo's stars: taken in the right light
void sunMark(float x, float y, float s, bool on_) { const float cx = x + s / 2, cy_ = y + s / 2; const Col c = on_ ? col(0xf39c2d) : col(0xc6d6de); for (int i = 0; i < 8; i++) { const float a = i * PI / 4; ui.line(cx + cosf(a) * s * 0.32f, cy_ + sinf(a) * s * 0.32f, cx + cosf(a) * s * 0.44f, cy_ + sinf(a) * s * 0.44f, s * 0.09f, c); } ui.box(cx - s * 0.23f, cy_ - s * 0.23f, s * 0.46f, s * 0.46f, s * 0.23f, c); }
// the hours of a day as a strip, and the four seasons
void whenStrip(int item, float x, float y, float w) {
    const WhenDef q = whenOf(item); ui.box(x, y, w, 16, 8, col(SOFT)); auto part = [&](float a, float b) { if (b > a) ui.box(x + w * a / 24, y, tmax(16.0f, w * (b - a) / 24), 16, 8, col(0x63b7e0)); }; if (q.from < q.to) part(q.from, q.to); else { part(q.from, 24); part(0, q.to); } for (int h = 0; h <= 24; h += 6) { ui.text(h == 24 ? "" : clockText((float)h).c_str(), x + w * h / 24, y + 32, 12, col(INK2), h ? 0.5f : 0.0f); if (h && h < 24) ui.line(x + w * h / 24, y + 3, x + w * h / 24, y + 13, 1.2f, col(0xffffff, 0.8f)); } const float n = x + w * hour() / 24; ui.line(n, y - 4, n, y + 20, 3, col(REDB));
    float sx = x + w + 26; static const u32 SC[4] = { 0xe98fb4, 0x58b45c, 0xe0893a, 0x6aa9d8 }; for (int i = 0; i < 4; i++) { const bool yes = q.seasons >> i & 1; const float sw = ui.f->width(SEASON[i], 13) + 22; ui.box(sx, y - 4, sw, 24, 12, col(yes ? SC[i] : 0xe6eef2)); ui.text(SEASON[i], sx + sw / 2, y + 12.5f, 13, yes ? col(0xffffff) : col(0xb3c4cd), 0.5f, 0.04f); if (i == season()) ui.box(sx - 2, y - 6, sw + 4, 28, 14, col(INK), 5); sx += sw + 8; } if (q.sky) ui.text(q.sky == IN_RAIN ? "In the rain" : q.sky == CLEAR_SKY ? "Clear sky" : "After a storm", sx + 6, y + 13, 14, col(INK2), 0, 0.03f);
}
void restMenu() {
    static const struct { const char* n; float h; } O[4] = { { "Morning", 6.5f }, { "Midday", 12 }, { "Evening", 18 }, { "Night", 22 } }; const float w = 620, h = 420, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.panel(x, y, w, h, 28); ui.text("Rest a while", x + 32, y + 50, 28, col(INK), 0, 0.04f); if (closer(x + w - 58, y + 18)) return; ui.text(inside ? "Sleep on the cot until:" : "Sleep on the bench until:", x + 32, y + 84, 17, col(INK2)); int order[4] = { 0, 1, 2, 3 }; std::sort(order, order + 4, [&](int a, int b) { return nextAt(O[a].h) < nextAt(O[b].h); });
    for (int k = 0; k < 4; k++) { const int i = order[k]; const double t = nextAt(O[i].h); const float cy_ = y + 104 + k * 74; if (ui.zone(1200 + i, x + 32, cy_, w - 64, 66)) { rest(t); play(S_YES); return; } ui.box(x + 32, cy_, w - 64, 66, 18, col(0xffffff)); ui.box(x + 32, cy_, w - 64, 66, 18, col(SOFT), 5); const int s = skyAt(t), sn = seasonAt(t); skyIcon(x + 44, cy_ + 9, 48, s, darkAt(t), sn == 3, 0xffffff); ui.text(O[i].n, x + 108, cy_ + 30, 20, col(INK), 0, 0.04f); std::string d = clockText(O[i].h, true) + ((int)(t / 1440) > day() ? ", tomorrow" : ", today"); ui.text(d.c_str(), x + 108, cy_ + 53, 15, col(INK2)); ui.text(skyName(s, sn), x + w - 56, cy_ + (sn != season() ? 30 : 40), 18, col(INK), 1, 0.03f); if (sn != season()) ui.text(SEASON[sn], x + w - 56, cy_ + 53, 15, col(GREENB), 1, 0.04f); if (ui.on(1200 + i)) ui.frame(x + 32, cy_, w - 64, 66, 18); }
}
