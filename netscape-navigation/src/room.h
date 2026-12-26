// room.h - Room, the window: keys, sounds, what is said, the status bar, and what comes after the exit.
// The room is in room_level.h, the rules in room_play.h, the prerendered pictures in room_art.h, the 3D engine in quad_view.h.
#pragma once
#include "room_art.h"

// Sixteen bars for something with too much distortion. Steps over the root of the bar, 99 is a rest
static const signed char RM_RIFF[4][8] = { { 0, 0, 12, 0, 0, 10, 0, 7 }, { 0, 0, 12, 0, 3, 5, 6, 5 }, { 0, 0, 7, 0, 0, 8, 7, 3 }, { 12, 10, 7, 6, 5, 3, 1, 99 } };
static const u8 RM_ROOT[16] = { 33, 33, 33, 36, 33, 33, 31, 32, 38, 38, 33, 33, 41, 40, 33, 33 }, RM_LINE[16] = { 0, 1, 0, 1, 0, 1, 2, 3, 0, 1, 0, 1, 2, 2, 0, 3 };
static const char* const RM_SKILLS[3] = { "Can I sit down?", "A normal room", "Nobody leaves" };
static const char* const RM_ADDRESS[] = { "ROOMSOFT", "c/o Dennis's mother", "2nd door after the smell", "14 Carpet Road", "Dampford, Ohio 4430 1/2" };

struct RoomWin : Win {
    // Painted on a small picture, LW x LH, and every dot of it covers DOT x DOT dots of the desktop. Only longer texts are finer
    static const int DOT = 2, PAR = 150; enum Page { TITLE, SKILL, GAME, TALLY, THANKS };
    const int LH = BagWin::viewH() / DOT, LW = LH * 4 / 3, VH = LH * DOT, VW = LW * DOT; const float k = LH / 200.f, kText = VH / 480.f;
    Dots low, old; std::shared_ptr<RmArt> art; std::unique_ptr<RoomGame> g; QuadView view; Page page = TITLE; int skill = 1, VLH = 0; bool paused = false, best = false;
    float t = 0, pageT = 0, melt = -1, sayT = 0, lookT = 0, musicAt = 0, deadT = 0, tick = 0; int looks = 1, beat = 0, shown = 0; str said, typed; Box at_ = {}, link = {};

    RoomWin() { title = "Room"; icon = "room"; w = VW + 8; h = VH + 48; skill = clampv(GS.rmSkill, 0, 2); art = rmArt(LW, LH); low.assign((size_t)LW * LH, 0); VLH = LH - art->bar; }
    ~RoomWin() { memset(HELD, 0, sizeof HELD); }
    void say(const str& s, float secs = 3.2f) { said = s; sayT = secs; }
    void turnTo(Page p) { old = low; melt = 0; page = p; pageT = 0; shown = 0; sfx(90, 30, .9f, .16f, WV_NOISE); while (keyHit(VK_RETURN) || keyHit(VK_SPACE)) {} }
    void begin() {
        g = std::make_unique<RoomGame>(&art->room, DR.next(), skill); GS.rmPlays++; GS.rmSkill = skill; saveState(); paused = best = false; deadT = 0; musicAt = 1; beat = 0; typed.clear(); turnTo(GAME); for (int q : { VK_CONTROL, VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN }) while (keyHit(q)) {}
        helperEvent("room", "start"); say(GS.rmDone ? pick("The same room again. It has been tidied.|You are back. It knew.|Room. Again.", DR) : str("This is the room. The exit is on the other side."), 5);
    }

    // ---- what is heard and said
    void events() {
        static const char* const FOUND[] = { "A box of nails", "Some staples", "A STAPLER. It is a big one", "A sandwich. Somebody has bitten it already", "Soup. It is cold", "GRANDMA'S QUILT. You feel invincible, and warm", "A key. It says ROOM 1 on the tag" };
        for (auto& e : g->ev) { const float a = e.a; switch (e.what) {
        case RE_NAIL: sfx(2600, 300, .07f, .20f, WV_NOISE); sfx(330, 90, .06f, .22f, WV_SQR); sfx(3900, 3100, .04f, .05f, WV_FM, .02f); break;
        case RE_STAPLE: sfx(900, 60, .22f, .30f, WV_NOISE); sfx(150, 45, .20f, .30f, WV_SAW); sfx(1200, 700, .06f, .12f, WV_SQR, .42f); sfx(700, 1300, .06f, .12f, WV_SQR, .56f); break;
        case RE_SWING: sfx(400, 1300, .12f, .10f, WV_NOISE); if (DR.ch(.2f)) say("You are out of everything. Hit it with the thing"); break;
        case RE_HIT: if (tick > 0) break; tick = .05f; if (e.i < 0) sfx(3200, 1800, .04f, .07f * a, WV_FM); else sfx(520, 170, .06f, .16f * a, WV_NOISE); break;
        case RE_WAKE: { const float f = e.i == RM_CHAIR ? 330.f : e.i == RM_LAMP ? 620.f : e.i == RM_SOFA ? 120.f : 62.f; sfx(f, f * 1.7f, .22f, .16f * a, WV_SAW, 0, .03f); sfx(f * 1.6f, f * .7f, .35f, .14f * a, WV_SAW, .18f, .02f); if (e.i == RM_WARDROBE) { sfx(40, 70, 1.3f, .3f, WV_SAW); say("Something large has opened", 4); } break; }
        case RE_PAIN: { const float f = e.i == RM_CHAIR ? 700.f : e.i == RM_LAMP ? 1200.f : e.i == RM_SOFA ? 260.f : 130.f; sfx(f, f * .6f, .16f, .13f * a, WV_SAW); break; }
        case RE_DEATH: sfx(700, 70, .30f, .26f * a, WV_NOISE); for (int i = 0; i < 5; i++) sfx(DR.r(180, 420), DR.r(90, 160), .07f, .16f * a, WV_TRI, .06f + i * .07f); if (e.i == RM_LAMP) sfx(5200, 2600, .3f, .12f * a, WV_FM); if (e.i == RM_WARDROBE) { sfx(90, 24, 1.6f, .32f, WV_SAW); say("The wardrobe is closed", 4); } break;
        case RE_OUCH: sfx(300, 160, .20f, .20f, WV_SAW); sfx(620, 380, .12f, .08f, WV_SQR); break;
        case RE_DEAD: sfx(420, 60, 1.1f, .22f, WV_SAW); sfx(160, 40, 1.0f, .16f, WV_NOISE); helperEvent("room", "dead"); break;
        case RE_ITEM: { const bool big = e.i == RI_STAPLER || e.i == RI_KEY || e.i == RI_QUILT; const float f = big ? 523.f : 700.f; sfx(f, f * 1.5f, .09f, .12f, WV_SQR); if (big) for (int i = 0; i < 4; i++) sfx(f * powf(1.26f, i + 1.f), f * powf(1.26f, i + 1.f), .16f, .12f, WV_FM, .08f + i * .08f); say(FOUND[e.i], big ? 4.f : 2.4f); break; }
        case RE_BULB: sfx(900, 2200, .14f, .14f * a, WV_SINE); break; case RE_HANGER: sfx(1800, 900, .18f, .16f * a, WV_FM); break; case RE_BREAK: sfx(e.i ? 2400.f : 4800.f, 1800, .12f, .12f * a, WV_FM); sfx(6000, 2500, .06f, .07f * a, WV_NOISE); break;
        case RE_BITE: sfx(210, 90, .09f, .22f, WV_SQR); break; case RE_CHARGE: sfx(70, 180, .5f, .24f * a, WV_SAW, 0, .05f); break; case RE_LAND: sfx(110, 50, .10f, .2f, WV_TRI); break;
        case RE_BOOM: sfx(240, 26, .9f, .36f * a, WV_NOISE); sfx(100, 22, .7f, .30f * a, WV_TRI); sfx(3000, 700, .8f, .12f * a, WV_NOISE, .08f); break;
        case RE_DOOR: sfx(60, 95, 1.4f, .26f, WV_SAW, 0, .1f); sfx(400, 200, 1.3f, .10f, WV_NOISE, 0, .1f); say("The door opens. There is nothing behind it", 4); break;
        case RE_LOCKED: sfx(190, 150, .10f, .18f, WV_SQR); sfx(190, 150, .10f, .18f, WV_SQR, .14f); say("Locked. You need the key with ROOM 1 on it. There is only one room", 4); break;
        case RE_SECRET: sfx(60, 90, 1.0f, .2f, WV_SAW, 0, .1f); for (int i = 0; i < 3; i++) sfx(784.f + i * 196, 784.f + i * 196, .3f, .10f, WV_FM, .2f + i * .12f); say("A closet. It is not a room. It does not count", 5); break;
        case RE_BURN: sfx(4200, 1500, .35f, .16f, WV_NOISE); if (sayT <= 0) say(pick("That is coffee. It is hot|Somebody has spilled all of it|Decaf. It still burns", DR)); break; case RE_NOTHING: sfx(170, 120, .10f, .14f, WV_TRI); break;
        case RE_EXIT: finish(); g->ev.clear(); return;
        } } g->ev.clear();
    }
    void finish() {
        const int secs = std::max(1, (int)g->clock); GS.rmDone++; best = !GS.rmBest || secs < GS.rmBest; if (best) GS.rmBest = secs; saveState(); helperEvent("room", "done"); turnTo(TALLY); for (int i = 0; i < 5; i++) for (int o : { 0, 7, 12 }) sfx(midiHz(45 + i * 3 + o), midiHz(45 + i * 3 + o), i == 4 ? 1.2f : .16f, .08f, WV_SAW, .2f + i * .15f);
    }
    void music(float dt) {
        if (!GS.music || g->st != RoomGame::PLAY) return; musicAt -= dt; if (musicAt > 0) return; musicAt = std::max(.03f, musicAt + .136f); const int bar = beat / 8 % 16, in = beat % 8; beat++; const int n = RM_RIFF[RM_LINE[bar]][in]; const float v = g->hp < 25 ? .8f : 1.f;
        if (n < 99) { const float f = midiHz(RM_ROOT[bar] + n); sfx(f, f, n ? .15f : .10f, .060f * v, WV_SAW); sfx(f * 1.498f, f * 1.498f, n ? .14f : .09f, .034f * v, WV_SAW); sfx(f * 2.01f, f * 2.01f, .12f, .020f * v, WV_SQR); }
        if (in % 4 == 0) sfx(130, 40, .10f, .16f * v, WV_TRI); if (in % 4 == 2) sfx(2400, 800, .09f, .07f * v, WV_NOISE); if (in & 1) sfx(7000, 5000, .03f, .022f * v, WV_NOISE);
    }
    void keys() {
        auto pressed = [](int q) { bool b = false; while (keyHit(q)) b = true; return b; }; auto on = [&](int a, int b) { const bool p = pressed(a), q = pressed(b); return HELD[a] || HELD[b] || p || q; };
        const bool l = on(VK_LEFT, VK_LEFT), r = on(VK_RIGHT, VK_RIGHT), alt = HELD[VK_MENU]; g->ahead = (int)on(VK_UP, 'W') - (int)on(VK_DOWN, 'S'); g->side = (int)on('D', VK_OEM_PERIOD) - (int)on('A', VK_OEM_COMMA) + (alt ? (int)r - (int)l : 0); g->side = clampv(g->side, -1, 1);
        g->steer = alt ? 0 : (int)l - (int)r; g->run_ = HELD[VK_SHIFT] != 0; const bool click = hot(at_) && IN_.my < at_.y + VLH * DOT && (IN_.press || IN_.down); g->fire = on(VK_CONTROL, VK_CONTROL) || click; if (pressed(VK_SPACE) || pressed('E')) g->use = true;
        if (pressed('1')) g->gun = 0; if (pressed('2')) { if (g->stapler) g->gun = 1; else say("There is a stapler somewhere. Follow the coffee"); }
        for (auto& c : IN_.ch) { typed += (char)toupper((int)c & 127); if (typed.size() > 12) typed.erase(0, 1); } auto cheat = [&](const char* s) { const size_t n = strlen(s); if (typed.size() < n || typed.compare(typed.size() - n, n, s)) return false; typed.clear(); sfx(880, 1760, .2f, .12f, WV_FM); return true; };   // they are on the web site
        if (cheat("SITDOWN")) { g->god = !g->god; say(g->god ? "You sit down inside. Nothing can hurt you" : "You stand up again"); } if (cheat("TOOLBOX")) { g->nails = 200; g->staples = 50; g->stapler = true; say("You brought a toolbox"); } if (cheat("LANDLORD")) { g->key = true; say("Of course you have a key. It is your room"); }
    }

    // ---- pictures. u, v: in the units of 320 x 200
    // (those dots were taller than wide, so 320 of them are as long as 267 of ours)
    int X(float u) const { return (int)roundf(u * LW / 320); } int Y(float v) const { return (int)roundf(v * k); } int TX(float u) const { return at_.x + (int)roundf(u * LW / 320 * DOT); } int TY(float v) const { return at_.y + (int)roundf(v * k * DOT); }
    static void stamp(const HvSpr& s, int x, int y, int bottom = 1 << 20, int light = 128) { for (int j = 0; j < s.n && y + j < bottom; j++) for (int i = 0; i < s.n; i++) { const u32 c = s.c[(size_t)j * s.n + i]; if (c >> 24) dot1(x + i, y + j, light == 128 ? c & 0xFFFFFF : QuadView::shade(c, light)); } }
    void big(float u, float v, const str& s, float size, u32 c, int al = 0) const {   // chunky letters, in the small picture. al: 0 in the middle, 1 ends there, 2 begins there
        Face& F = face(TF_IMPACT, std::max(9, (int)(size * k))); const int w_ = textW(F, s), x = X(u) - (al == 0 ? w_ / 2 : al == 1 ? w_ : 0), y = Y(v) - F.h / 2, d = std::max(1, (int)(k * .8f)); for (int j = -d; j <= d; j++) for (int i = -d; i <= d; i++) if (i || j) text(F, x + i, y + j, s, 0x180400); text(F, x, y + d, s, mixu(c, 0, .55f)); text(F, x, y, s, c);
    }
    static void words(Face& F, int x, int y, const str& s, u32 c) { const int d = std::max(1, F.h / 12); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) text(F, x + i * d, y + j * d, s, 0); text(F, x, y, s, c); }
    static void wordsC(Face& F, int x, int y, const str& s, u32 c) { words(F, x - textW(F, s) / 2, y, s, c); }
    void picture() const { const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) { const u32* from = &low[(size_t)((y - at_.y) / DOT) * LW]; u32* to = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) to[x] = from[(x - at_.x) / DOT]; } }

    int lightAt(float a, float b) const { const float d = hypotf(a - g->x, b - g->y); return std::max(20, (int)view.dimmed(g->L->light(a, b), d)); }
    void furniture(const RmMob& m, int r0, int r1) {
        const float S = RM_KIND[m.kind].size; int pose = 0, dir = 0; float up = 0; const bool odd = fractf(m.step * .5f) > .5f;
        switch (m.st) { case RmMob::ASLEEP: pose = RmArt::P_SLEEP; break; case RmMob::PAIN: pose = RmArt::P_PAIN; break; case RmMob::WIND: pose = RmArt::P_ACT; break; case RmMob::DEAD: pose = m.t < .10f ? RmArt::P_PAIN : m.t < .24f ? RmArt::P_DIE1 : m.t < .42f ? RmArt::P_DIE2 : RmArt::P_DIE3; break; case RmMob::CHARGE: pose = fractf(m.t * 5) < .7f ? RmArt::P_ACT : RmArt::P_WALK1; up = .06f * fabsf(sinf(m.t * 16)); break; default: pose = odd ? RmArt::P_WALK1 : RmArt::P_WALK2; if (m.kind == RM_CHAIR) up = .10f * fabsf(sinf(m.step * PI_)); }
        if (pose < RmArt::P_PAIN) dir = (int)roundf((atan2f(g->y - m.y, g->x - m.x) - m.yaw) / (PI_ / 4) + 64) & 7; const bool flip = dir > 4; if (flip) dir = 8 - dir;
        view.sprite(art->mob[m.kind][pose][dir], { m.x, m.y, m.z + up - (pose >= RmArt::P_DIE2 ? RmArt::LOW : .06f) * S }, S, r0, r1, lightAt(m.x, m.y), flip);
    }
    void puff(const RmBoom& b, int r0, int r1) {             // brown foam, everywhere
        float x, y, d; if (!view.spot({ b.x, b.y, b.z + .5f + b.t * .8f }, x, y, d)) return; const float q = b.t / .8f, R = (.4f + 1.9f * sqrtf(q)) * view.f / d, iz = 1 / std::max(.1f, d - .5f);
        for (int j = std::max(r0, (int)(y - R)); j < std::min(r1, (int)(y + R)); j++) for (int i = std::max(0, (int)(x - R)); i < std::min(view.w, (int)(x + R)); i++) { const float u = (i + .5f - x) / R, v = (j + .5f - y) / R, n = bNoise(u * 4 + b.x, v * 4 + b.t * 3, 260), e = hypotf(u, v) + (n - .5f) * .9f + q * .35f; if (e > .95f || view.z[(size_t)j * view.w + i] >= iz) continue; const float h = e + q * .6f; view.px[(size_t)j * view.w + i] = h < .35f ? 0xFFFFE8 : h < .6f ? 0xF8D890 : h < .85f ? 0xD08830 : h < 1.1f ? 0x8C4818 : 0x4C2410; }
    }
    void things(int r0, int r1) {
        for (auto& i : g->things) view.sprite(art->item[i.what], { i.x, i.y, i.z - .05f + (i.what == RI_KEY ? .30f + .05f * sinf(i.t * 3) : 0) }, i.what == RI_STAPLER ? .98f : .60f, r0, r1, i.what == RI_KEY && fractf(i.t * .8f) < .3f ? 220 : std::max(80, lightAt(i.x, i.y)));
        for (auto& q : g->kegs) if (q.t < 0) view.sprite(art->keg, { q.x, q.y, q.z - .07f }, 1.06f, r0, r1, lightAt(q.x, q.y)); for (auto& m : g->mobs) furniture(m, r0, r1);
        for (auto& s : g->shots) { if (s.hanger) view.sprite(art->hanger[(int)(s.t * 16) % 6], { s.x, s.y, s.z - .3f }, .60f, r0, r1, 140); else view.sprite(art->bulb, { s.x, s.y, s.z - .2f }, .40f, r0, r1, 150); }
        for (auto& b : g->bits) { float x, y, d; if (!view.spot({ b.x, b.y, b.z }, x, y, d)) continue; const int n = std::max(1, (int)(b.size * view.f / d)), l = lightAt(b.x, b.y); for (int j = (int)y - n / 2; j < (int)y - n / 2 + n; j++) for (int i = (int)x - n / 2; i < (int)x - n / 2 + n; i++) if (i >= 0 && i < view.w && j >= r0 && j < r1 && view.z[(size_t)j * view.w + i] < 1 / d) view.px[(size_t)j * view.w + i] = QuadView::shade(b.c, l); }
        for (auto& b : g->booms) puff(b, r0, r1);
    }
    void world() {                                           // what one sees, onto the upper part of the small picture
        RoomLevel& L = *g->L; const float walk = std::min(1.f, g->pace / 4), fall = g->st == RoomGame::DEAD ? smooth(0, .7f, deadT) : 0; for (size_t i : L.coffee) L.quads[i].tex = RT_COFFEE + (int)(g->clock * 5) % 4;
        view.size(LW, VLH, 1.28f, VLH * .5f + 1.2f * k * walk * sinf(g->bob * TAU)); view.fade.resize(80); for (int i = 0; i < 80; i++) view.fade[i] = std::min(330, (int)(268 / (1 + .0016f * i * i / 1.6f)) + (g->flash > 0 && i < 24 ? 70 : 0) + (g->booms.empty() ? 0 : 40));
        view.look(L.quads, L.tex, { { g->x, g->y, g->z + g->sink * -1 + RoomGame::EYE + .035f * walk * sinf(g->bob * TAU) - 1.0f * fall }, g->yaw + .25f * fall, false }); hvSplit(2, [&](int i) { view.surfaces(L.tex, VLH * i / 2, VLH * (i + 1) / 2); }); things(0, VLH);
        const float red = std::min(.62f, g->red * .7f), gold = g->gold * .7f; const bool dim = waits();
        for (int y = 0; y < VLH; y++) { const u32* p = &view.px[(size_t)y * LW]; u32* o = &low[(size_t)y * LW]; for (int x = 0; x < LW; x++) { u32 c = p[x]; if (red > .02f) c = mixu(c, 0xC01008, red); else if (gold > .02f) c = mixu(c, 0xF0D040, gold); o[x] = dim && (x + y) & 1 ? 0 : c; } }
    }
    void weapon() {
        if (g->st == RoomGame::DEAD && deadT > .5f) return; const HvSpr& s = art->gun[g->gun]; const float walk = std::min(1.f, g->pace / 4), down = g->st == RoomGame::DEAD ? deadT * 160 : 0; const int x = LW / 2 - s.n / 2 + X(9 * walk * sinf(g->bob * PI_)), y = VLH - s.n * 82 / 100 + Y(5 * walk * fabsf(cosf(g->bob * PI_)) + 13 * g->kick + down);
        if (g->flash > 0) {                                  // where the front of it is, in the prerendered picture
            const V3 from = g->gun ? V3{ .16f, -1, .55f } : V3{ .20f, -1, .62f }, d = norm(from) * -1, r = norm(hvCross(d, { 0, 0, 1 })), u = hvCross(r, d), p = g->gun ? V3{ 0, .86f, .12f } : V3{ 0, .82f, .12f }; const float fx = x + s.n * (.5f + dot(p, r) / 1.3f), fy = y + s.n * (.5f - dot(p, u) / 1.3f), R = (g->gun ? 34 : 21) * k;
            for (int j = (int)(fy - R); j < fy + R; j++) for (int i = (int)(fx - R); i < fx + R; i++) { const float a = (i + .5f - fx) / R, b = (j + .5f - fy) / R, e = hypotf(a, b), q = (atan2f(b, a) / TAU + .5f) * 9, w_ = .30f + (.30f + .40f * hashf((int)q, (int)(g->clock * 40), 9)) * (1 - 2 * fabsf(fractf(q) - .5f)) * 1.4f; if (e < w_ && j < VLH) dot1(i, j, e < w_ * .35f ? 0xFFFFF0 : e < w_ * .65f ? 0xFFE868 : 0xF89020); }
        }
        stamp(s, x, y, VLH, std::max(70, (int)g->L->light(g->x, g->y)) + (g->flash > 0 ? 60 : 0));
    }
    void status() {
        const float v0 = VLH / k; for (int y = 0; y < art->bar; y++) for (int x = 0; x < LW; x++) dot1(x, VLH + y, art->panel.c[(size_t)y * LW + x]); const u32 R = 0xE03018; const int n = g->gun ? g->staples : g->nails;
        big(59, v0 + 13.5f, num(n), 21, n < (g->gun ? 3 : 15) && fmodf(t, .5f) < .25f ? 0xFFC040 : R, 1); big(133, v0 + 13.5f, num(g->hp) + "%", 21, g->hp < 25 && fmodf(t, .5f) < .25f ? 0xFFC040 : R, 1); big(298, v0 + 13.5f, num(g->kills) + "/" + num(g->total), 15, R);
        lookT -= std::min(g_dt, .1f); if (lookT <= 0) { lookT = DR.r(.4f, 1.4f); looks = DR.i(3); } const int heat = clampv((100 - g->hp) / 20, 0, 4); const HvSpr& f = g->st == RoomGame::DEAD ? art->mood[4][2] : g->ouch > 0 ? art->mood[heat][0] : g->grin > 0 ? art->mood[heat][1] : art->face_[heat][looks]; stamp(f, X(160) - f.n / 2, VLH + Y(17) - f.n / 2);
        if (g->key) { static HvSpr key; static int kn = 0; const int s = (int)(25 * k); if (kn != s) { key = HooverWin::shrink(art->item[RI_KEY], s); kn = s; } stamp(key, X(263) - s / 2, VLH + Y(17) - s / 2); }
    }
    void labels() const {                                    // the small lettering of the status bar
        Face& F = face(TF_UI, 12); const float v = VLH / k; const u32 c = 0xE8C088; auto mid = [&](float u, const str& s) { text(F, TX(u) - textW(F, s) / 2, TY(v + 25.5f) - 6, s, c); }; mid(33, g->gun ? "STAPLES" : "NAILS"); mid(101, "HEALTH"); mid(298, "BROKEN"); if (!g->key) mid(263, "KEY");
        struct { const char* s; int n; bool on; } G[] = { { "1 Nails", g->nails, g->gun == 0 }, { "2 Staples", g->staples, g->gun == 1 } }; for (int i = 0; i < 2; i++) { if (i && !g->stapler) continue; const int y = TY(v + (i ? 20.f : 9.5f)) - 6; const u32 q = G[i].on ? 0xFFE060 : 0xA07040; text(F, TX(188), y, G[i].s, q); const str s = num(G[i].n); text(F, TX(243) - textW(F, s), y, s, q); }
    }

    // ---- what comes after the exit
    static u32 hexDim(u32 c, float f) { return mixu(0, c, f); }
    void paper(float f, int t_) const { const HvTex& T = art->room.tex[t_]; const int n = 1 << T.bits; for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++) dot1(x, y, hexDim(T.m[0][(size_t)(n - 1 - (int)(y / k * 1.3f) % n) * n + (int)(x / k * 1.3f) % n] & 0xFFFFFF, f)); }
    void tally() {
        for (int i = 0; i < LW * LH; i++) low[i] = hexDim(art->title.c[i], .42f); big(160, 24, "THE ROOM", 26, 0xE8A848); big(160, 48, "IS FINISHED", 18, 0xE03018); const int secs = std::max(1, (int)g->clock); static const char* const L[] = { "FURNITURE", "ITEMS", "SECRET", "TIME", "PAR", "BEST" };
        const int P[] = { g->total ? g->kills * 100 / g->total : 100, g->items ? g->got * 100 / g->items : 100, g->secretOpen ? 100 : 0 }; const int upTo = std::min(6, (int)((pageT - .9f) / .45f) + 1);
        for (int i = 0; i < upTo; i++) { const float v = 78 + i * 17.f + (i > 2) * 6; big(70, v, L[i], 14, 0xF0E0C0, 2); const float f = i + 1 == upTo ? sat((pageT - .9f - i * .45f) / .4f) : 1; big(250, v, i < 3 ? num((int)(P[i] * f)) + "%" : hvTime(i == 3 ? (float)(int)(secs * f) : i == 4 ? (float)PAR : (float)GS.rmBest), 14, i == 5 && best ? 0xFFE060 : 0xE03018, 1); }
        if (upTo > shown) { shown = upTo; if (upTo > 0) { sfx(150, 60, .14f, .26f, WV_NOISE); sfx(120, 50, .12f, .24f, WV_TRI); } }
    }
    void thanks() { paper(.34f, RT_PAPER); const HvSpr& e = art->envelope; const int x = X(243) - e.n / 2, y = Y(78) - e.n / 2 + (int)(1.6f * k * sinf(t * 1.4f)); for (int j = 0; j < e.n; j++) for (int i = 0; i < e.n; i++) if (e.c[(size_t)j * e.n + i] >> 24) dot1(x + i + X(3), y + j + Y(4), 0x100C04); stamp(e, x, y); big(160, 17, "THANK YOU FOR PLAYING ROOM", 20,0xE8A848); }
    void thanksText() {                                      // the small print, and where to find us
        Face& F = face(TF_UI, VH > 450 ? 24 : 12); const int row = F.h + (VH > 450 ? 1 : 3), x = TX(14), wide = TX(178) - x; int y = TY(33); auto put = [&](const str& s, u32 c) { for (auto& l : wrapText(F, s, wide)) { words(F, x, y, l, c); y += row; } y += row / 3; };
        put("Shareware version. It has 1 room.", 0xFFFFFF); put("The registered version has MORE ROOMS:", 0xFFE060); static const char* const MORE[] = { "KITCHEN. It has a sink", "HALLWAY. It is long", "ROOM 2. Like this one, but 2", "BATHROOM. Somebody is in it", "OUTSIDE. Not finished" }; for (auto* s : MORE) { words(F, x + row / 2, y, str("- ") + s, 0xF0D8A8); y += row; }
        y += row / 3; put("If you want more rooms, send $20 in an envelope to Roomsoft.", 0xFFFFFF); const int ax = TX(243); int ay = TY(130); for (auto* s : RM_ADDRESS) { wordsC(F, ax, ay, s, s == RM_ADDRESS[0] ? 0xFFE060 : 0xFFFFFF); ay += row; }
        words(F, x, y, "No coins. They rattle.", 0xB8A070); const str url = gameUrl("room"); Face& U = face(TF_UI, 24); const int uw = textW(U, url); link = { at_.x + (VW - uw) / 2, at_.y + VH - 34, uw, 26 }; const bool over = hot(link); words(U, link.x, link.y, url, over ? 0xFFFFFF : 0x80C8FF); fillB(link.x, link.y + 23, uw, 2, over ? 0xFFFFFF : 0x80C8FF); if (over) { g_cursor = CU_HAND; if (IN_.press) { browse(url); IN_.press = false; } }
    }
    void skillMenu() { for (int i = 0; i < LW * LH; i++) low[i] = hexDim(art->title.c[i], .45f); big(160, 52, "HOW MUCH ROOM?", 24, 0xE8A848); for (int i = 0; i < 3; i++) { const float v = 92 + i * 25.f; big(74, v, RM_SKILLS[i], 18, i == skill ? 0xFFE060 : 0xE03018, 2); if (i == skill) stamp(art->mob[RM_CHAIR][fmodf(t, .5f) < .25f ? RmArt::P_WALK1 : RmArt::P_WALK2][0], X(50) - 48, Y(v) - 48); } }
    int skillUnder() const { if (!hot(at_)) return -1; const float v = (IN_.my - at_.y) / (k * DOT); const int i = (int)floorf((v - 92 + 12.5f) / 25); return i >= 0 && i < 3 ? i : -1; }
    void melting(float dt) {                                 // the old picture runs down, and the new one was behind it all the time
        if (melt < 0) return; melt += dt; bool any_ = false; for (int x = 0; x < LW; x++) { const int c = x / 2; const float wait = .10f * hash2(c / 3, 7, (int)page) / 4294967296.f + .42f * bNoise(c * .16f + page * 31, 3, 261), q = std::max(0.f, melt - wait), y = std::min(q * q * 900, q * 260 + 20) * k; const int s = (int)y; if (s >= LH) continue; any_ = true; for (int j = s; j < LH; j++) low[(size_t)j * LW + x] = old[(size_t)(j - s) * LW + x]; } if (!any_) melt = -1;
    }
    bool front = true; bool waits() const { return paused || (!front && g && g->st == RoomGame::PLAY); }

    void paint(float dt) {
        Surf s = { low.data(), LW, LH, { 0, 0, LW, LH } }, *was = SF; SF = &s;
        switch (page) { case TITLE: low = art->title.c; break; case SKILL: skillMenu(); break; case GAME: world(); weapon(); status(); if (g->st == RoomGame::DEAD && deadT > 1) big(160, 62, "YOU LIVE HERE NOW", 22, 0xE03018); break; case TALLY: tally(); break; case THANKS: thanks(); break; }
        SF = was; melting(dt); picture(); if (melt >= 0) return; Face& F = face(TF_UI, 24); const int cx = at_.x + VW / 2; const bool blink = fmodf(t, 1.2f) < .85f;
        if (page == TITLE) { if (blink) wordsC(F, cx, at_.y + VH - 34, "Press Enter", 0xFFE060); words(face(TF_UI, 12), at_.x + 8, at_.y + VH - 18, "Shareware 1.0", 0xD0A070); if (GS.rmBest) { const str b = "Best " + hvTime((float)GS.rmBest); words(face(TF_UI, 12), at_.x + VW - 8 - textW(face(TF_UI, 12), b), at_.y + VH - 18, b, 0xD0A070); } }
        else if (page == SKILL) wordsC(face(TF_UI, 12), cx, at_.y + VH - 22, "Up and down, then Enter", 0xD0A070);
        else if (page == GAME) {
            labels(); if (sayT > 0) { int y = at_.y + 6; for (auto& l : wrapText(F, said, VW - 20)) { words(F, at_.x + 10, y, l, 0xFFE8A0); y += 25; } } if (waits()) wordsC(F, cx, TY(74), "PAUSED", 0xFFE060);
            if (g->st == RoomGame::DEAD && deadT > 1) { wordsC(F, cx, TY(78), "It was " + g->killer + ".", 0xFFFFFF); if (deadT > 1.6f && blink) wordsC(F, cx, TY(78) + 28, "Enter: try again", 0xFFE060); }
        } else if (page == TALLY) { if (pageT > 4 && blink) wordsC(F, cx, at_.y + VH - 32, "Press Enter", 0xFFE060); } else thanksText();
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); int nx; const int bar = c.y + 1; auto me = [] { return findW<RoomWin>(); }; at_ = { c.x, c.y + 20, VW, VH }; front = act;
        if (barWord(c.x + 2, bar, "Game", nx)) openMenu(c.x + 2, bar + 18, { { "New game (F2)", [me] { if (auto* m = me()) if (m->art->ok) m->turnTo(SKILL); } }, { "Pause (P)", [me] { if (auto* m = me()) if (m->page == GAME) m->paused = !m->paused; } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, bar, "room", "Room", "You are in a room. You want to be out of it.\n\nArrow keys or W and S: walk and turn. A and D: step aside. Shift: run. Ctrl or the mouse button: shoot. You only have to face it. Space: open things. 1 and 2: nails and staples. P: pause.\n\nThe door in the east needs a key. The wardrobe has it.\n\nNot everything in here is furniture. Not everything that is furniture stays that way.", nx);
        if (!art->ok) {
            fillB(c.x, at_.y, c.w, VH, 0); Face& F = face(TF_UI, 24); const float f = art->done / (float)std::max(1, art->all); const str s = f < .2f ? "Building the room" : f < .55f ? "Bringing in the furniture" : "Turning the furniture around"; text(F, c.x + (c.w - textW(F, s)) / 2, at_.y + VH / 2 - 40, s, 0xE8A848);
            const int bw = 300, x = c.x + (c.w - bw) / 2, n = (int)((bw - 8) * std::min(1.f, f)); bevel(x, at_.y + VH / 2, bw, 22, true, 0); for (int i = 0; i + 9 <= n; i += 11) fillB(x + 4 + i, at_.y + VH / 2 + 4, 9, 14, 0xB84818); if (hot(at_)) g_cursor = CU_BUSY; return;
        }
        const bool still = page == GAME && waits();
        if (act) {
            const bool click = IN_.press && hot(at_), enter = page != GAME && (keyHit(VK_RETURN) || keyHit(VK_SPACE)); if (!still) { t += dt; pageT += dt; }
            if (keyHit(VK_F2)) turnTo(SKILL); else if (page == TITLE) { if ((enter || click) && melt < 0) turnTo(SKILL); }
            else if (page == SKILL) { const int u = skillUnder(); if (keyHit(VK_UP) || keyHit('W')) { skill = (skill + 2) % 3; sfx(300, 260, .06f, .14f, WV_SQR); } if (keyHit(VK_DOWN) || keyHit('S')) { skill = (skill + 1) % 3; sfx(300, 260, .06f, .14f, WV_SQR); } if (click && u >= 0) skill = u; if ((enter || (click && u >= 0)) && melt < 0) begin(); }
            else if (page == GAME) {
                if (keyHit('P') && g->st == RoomGame::PLAY) paused = !paused;
                if (!paused) { sayT -= dt; tick -= dt; if (g->st == RoomGame::DEAD) { deadT += dt; if (deadT > 1.6f && (keyHit(VK_RETURN) || click)) begin(); } if (melt < 0 || melt > .5f) { keys(); g->step(dt); music(dt); events(); } }
            }
            else if (page == TALLY) { if ((enter || click) && pageT > 1) { if (pageT < 4) pageT = 4; else turnTo(THANKS); } }
            else if (page == THANKS) { if (enter && pageT > 1.5f) turnTo(TITLE); }
            IN_.ch.clear();
        }
        paint(act ? dt : 0);
    }
};
// a game that needs the whole screen is in front, so Binny steps aside
static bool gameFront() { for (size_t i = WINS.size(); i-- > 0;) if (!WINS[i]->mini && !WINS[i]->dead) { Win* w = WINS[i].get(); return dynamic_cast<BagWin*>(w) || dynamic_cast<HooverWin*>(w) || dynamic_cast<RoomWin*>(w); } return false; }
