// baguette.h - Face Baguette, the window: keys, sounds, the panel on the right, and the picture of the table put together dot by dot.
// The table itself is in bag_table.h, the rules are in bag_play.h.
#pragma once
#include "bag_play.h"

// a small waltz for an accordion that nobody asked for: 16 bars, six steps each, 0 is nothing
static const u8 WALTZ[16][6] = { { 76, 0, 0, 0, 72, 76 }, { 81 }, { 80, 81, 77, 0, 74, 0 }, { 77 }, { 76, 77, 74, 0, 71, 0 }, { 68, 0, 71, 0, 76, 0 }, { 72, 74, 72, 0, 69, 0 }, { 0 },
    { 81, 0, 0, 0, 77, 81 }, { 84 }, { 83, 84, 79, 0, 76, 0 }, { 79 }, { 77, 0, 74, 0, 77, 0 }, { 76, 0, 74, 71, 68, 0 }, { 69, 0, 0, 0, 64, 0 }, { 69 } };
static const u8 WALTZ_BASS[16] = { 45, 45, 50, 50, 40, 40, 45, 45, 41, 41, 48, 48, 50, 40, 45, 45 };
static const bool WALTZ_MAJOR[16] = { 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 1, 0, 1, 0, 0 };
static float midiHz(int n) { return 440 * powf(2, (n - 69) / 12.f); }
typedef std::vector<u32> Dots;

struct BagWin : Win {
    static int viewH() { return std::min(SH - BAR - 54, 650); }
    const int VH = viewH(), VW = VH * 43 / 50, PW = 284 + (VH - 396) / 7, TH = VH * 38 / 100;   // the table, and the panel with its title picture
    std::shared_ptr<BagArt> art; BagGame b{ DR.next() }; Dots px; std::vector<float> zb; Dots sign; bool loading = true, paused = false, best = false, held[2] = {}, ready = false; float tap[2] = {}, t = 0, musicAt = 0, sayT = 0; int beat = 0; str said;
    struct Puff { float x, y, z, t, turn; }; std::vector<Puff> puffs; float puffAt = 0;

    BagWin() { title = "3D Pinball Face Baguette"; icon = "baguette"; w = VW + PW + 8; h = VH + 48; art = bagArt(VW, VH, PW - 20, TH); }
    ~BagWin() { memset(HELD, 0, sizeof HELD); }
    void say(const str& s, float secs = 3.5f) { said = s; sayT = secs; }
    void fresh() { b = BagGame(DR.next()); b.start(); best = paused = false; GS.bagPlays++; say("Hold Space, pull the cork, let go", 6); sfx(300, 900, .12f, .18f, WV_SINE); sfx(1200, 500, .05f, .15f, WV_NOISE); beat = 0; musicAt = 0; }

    // ---- what is heard and said
    void events() {
        for (auto& e : b.ev) switch (e.what) {
        case E_EYE: sfx(620, 210, .10f, .26f, WV_TRI); sfx(1500, 500, .04f, .16f, WV_NOISE); if (DR.ch(.12f)) say(pick("Ow. My eye.|I need that one for reading.|He saw that coming.|Please use the other eye.|He can still see you.", DR)); break;
        case E_NOSE: sfx(150, 90, .22f, .30f, WV_SAW); sfx(330, 220, .14f, .16f, WV_SQR); if (DR.ch(.16f)) say(pick("Honk.|That is his good nose.|It was red before you came.|He smells rubber.|It runs in the family.", DR)); break;
        case E_STACHE: sfx(1300, 1900, .09f, .11f, WV_TRI); sfx(1307, 1880, .09f, .08f, WV_TRI, .02f); if (DR.ch(.10f)) say(pick("Boing. That is wax.|It took him a year.|Left side is longer now.|He will need a mirror.", DR)); break;
        case E_SLING: sfx(260, 120, .07f, .24f, WV_SQR); sfx(900, 300, .04f, .16f, WV_NOISE); break;
        case E_WALL: sfx(240, 150, .04f, .05f + .13f * e.power, WV_NOISE); sfx(170, 120, .05f, .10f * e.power, WV_TRI); break;
        case E_POST: sfx(1800, 1700, .10f, .05f + .08f * e.power, WV_FM); break;
        case E_CHEESE: sfx(180, 80, .14f, .28f, WV_NOISE); sfx(420, 380, .10f, .14f, WV_SQR); say(pick("The cheese is on the floor.|Five seconds. Pick it up.|That one was from 1983.|It did not bounce.", DR)); break;
        case E_CHEESES: say("Cheese is served! Hit the mouth", 5); for (int i = 0; i < 4; i++) sfx(523.f + i * 131, 523.f + i * 131, .16f, .13f, WV_FM, i * .08f); break;
        case E_FEED: for (int i = 0; i < 4; i++) { sfx(300, 140, .10f, .22f, WV_NOISE, .15f + i * .33f); sfx(120, 90, .08f, .16f, WV_SAW, .15f + i * .33f); } say(e.power > .5f ? pick("With cheese. He is crying a little.|JACKPOT. He has asked for the recipe.", DR) : pick("He is chewing. It is not bread.|Mmm. Steel.|He thinks it is an olive.|He would like some wine with that.", DR), 4); break;
        case E_SPIT: sfx(500, 1500, .10f, .22f, WV_NOISE); sfx(200, 700, .12f, .18f, WV_SINE); say(pick("In one end, out the other ear.|He did not taste it.|There is nothing in the way in there.|That ear has been open since 1971.", DR)); break;
        case E_TOOFAST: sfx(2100, 1900, .08f, .16f, WV_FM); say("Too fast. That was a tooth."); break;
        case E_LANE: sfx(988, 988, .10f, .13f, WV_FM); sfx(1319, 1319, .18f, .13f, WV_FM, .07f); break;
        case E_OUI: say(b.mult < 5 ? "Oui. Bonus x" + num(b.mult) : str("Oui oui oui. Bonus x5"), 4); for (int i = 0; i < 6; i++) sfx(659.f * powf(1.122f, (float)i), 659.f * powf(1.122f, (float)i), .12f, .13f, WV_FM, i * .06f); break;
        case E_TABAC: sfx(700, 640, .12f, .18f, WV_SQR); say(pick("He still has one.|Closed on Mondays.", DR)); break;
        case E_SMOKE: sfx(2400, 5200, .35f, .16f, WV_NOISE); sfx(440, 660, .3f, .12f, WV_FM, .2f); say("A new cigarette. He forgives you. 25000", 4); break;
        case E_NOCIG: sfx(400, 180, .5f, .16f, WV_SAW); say("Only the filter is left! Hit the TABAC sign", 6); break;
        case E_LAUNCH: sfx(180, 900, .09f, .34f, WV_SINE); sfx(2600, 700, .14f, .22f, WV_NOISE); say(e.power > .98f ? pick("A good year.|The neighbors heard that.", DR) : "Pop."); break;
        case E_DRAIN: sfx(420, 60, .9f, .22f, WV_SAW); say(b.tilt ? "Nothing. You pushed him." : "Bonus " + num(b.lastBonus) + ". " + pick("He had already forgotten you.|The ball is in his trousers.|C'est la vie. That is French for oops.|It went where the crumbs go.", DR), 4); break;
        case E_SAVED: sfx(523, 784, .25f, .16f, WV_FM); say("That one did not count. Again", 4); break;
        case E_JOB: for (int i = 0; i < 5; i++) { static const float N[] = { 523, 659, 784, 1046, 1318 }; sfx(N[i], N[i], .22f, .13f, WV_FM, i * .09f); } say(str("You are now: ") + BAG_RANKS[b.rank], 5); break;
        case E_EXTRA: sfx(1046, 1046, .5f, .14f, WV_FM, .5f); say(str("You are now: ") + BAG_RANKS[b.rank] + ". Extra ball!", 5); break;
        case E_TILT: sErr(); say("TILT. He has noticed.", 6); break;
        case E_DECK: sfx(260, 520, .30f, .14f, WV_NOISE); sfx(784, 1046, .16f, .13f, WV_FM, .1f); say(pick("You are on the beret. Wipe your ball.|It is warm up here.|Now O U I. He is easily convinced.", DR)); break;
        case E_WIRE: sfx(1500, 2300, 1.1f, .10f, WV_NOISE); for (int i = 0; i < 6; i++) sfx(2100.f + i * 90, 2050.f + i * 90, .05f, .07f, WV_FM, .08f + i * .16f); say(e.power > 1 ? "Again! " + num((int)(5000 * e.power)) : pick("Over the forehead.|He felt that go by.|That wire holds his thoughts together.", DR)); break;
        case E_WIREEND: sfx(1900, 900, .06f, .14f, WV_FM); sfx(240, 140, .07f, .18f, WV_NOISE); break;
        case E_WHIP: for (int i = 0; i < 5; i++) sfx(i & 1 ? 420.f : 230.f + i * 50, i & 1 ? 260.f : 520.f, .07f, .20f - i * .03f, WV_TRI, i * .06f); sfx(900, 2600, .12f, .12f, WV_NOISE); if (DR.ch(.3f)) say(pick("Sproing.|He keeps it under tension.|Forty minutes of rolling, gone.|It does that at weddings, too.|Do not stand on the mustache.", DR)); break;
        case E_DROP: sfx(170, 80, .07f, .08f + .16f * e.power, WV_TRI); sfx(500, 200, .04f, .12f * e.power, WV_NOISE); break;
        case E_ROLL: sfx(1175, 1175, .07f, .10f, WV_FM); break;
        case E_OVER:
            best = b.score > GS.bagTop; GS.bagTop = std::max(GS.bagTop, b.score); GS.bagRank = std::max(GS.bagRank, b.rank); saveState(); helperEvent("baguette", num(b.rank));
            for (int i = 0; i < 4; i++) { static const float N[] = { 440, 415, 392, 330 }; sfx(N[i], N[i] * .98f, i == 3 ? .9f : .3f, .14f, WV_SAW, i * .3f); } break;
        }
        b.ev.clear();
    }
    void music(float dt) {
        if (!GS.music || b.st == BagGame::WAIT || b.st == BagGame::OVER) return;
        musicAt -= dt; if (musicAt > 0) return; musicAt = std::max(.05f, musicAt + .172f); const int bar = beat / 6 % 16, in = beat % 6, v = WALTZ[bar][in]; beat++;
        if (v) { int len = 1; while (in + len < 6 && !WALTZ[bar][in + len]) len++; const float s = .17f * len + .12f; for (float d : { .996f, 1.005f }) sfx(midiHz(v) * d, midiHz(v) * d, s, .045f, WV_SAW, 0, .02f); sfx(midiHz(v + 12), midiHz(v + 12), s, .02f, WV_SQR, 0, .02f); }
        const int r = WALTZ_BASS[bar]; if (in == 0) sfx(midiHz(r), midiHz(r), .32f, .13f, WV_TRI, 0, .008f);
        if (in == 2 || in == 4) for (int n : { 12, WALTZ_MAJOR[bar] ? 16 : 15, 19 }) sfx(midiHz(r + n), midiHz(r + n), .13f, .028f, WV_SAW, 0, .01f);
    }
    // ---- the keys
    void keys(float dt) {
        const bool now[2] = { HELD[VK_LEFT] || HELD['Z'] || HELD['Y'] || HELD['A'], HELD[VK_RIGHT] || HELD[VK_OEM_2] || HELD[VK_OEM_MINUS] || HELD['D'] };
        for (int k : { VK_LEFT, (int)'Z', (int)'Y', (int)'A' }) while (keyHit(k)) if (!held[0]) tap[0] = .07f;   // a tap shorter than one picture counts, too
        for (int k : { VK_RIGHT, (int)VK_OEM_2, (int)VK_OEM_MINUS, (int)'D' }) while (keyHit(k)) if (!held[1]) tap[1] = .07f;
        for (int s = 0; s < 2; s++) {
            held[s] = now[s]; tap[s] -= dt; const bool f = now[s] || tap[s] > 0; if (f && !b.flip[s] && !b.tilt) { b.shift(s); sfx(150, 95, .05f, .22f, WV_SQR); sfx(700, 250, .03f, .12f, WV_NOISE); } b.flip[s] = f;
        }
        const bool pull = HELD[VK_SPACE] || HELD[VK_DOWN]; bool quick = false; while (keyHit(VK_SPACE) || keyHit(VK_DOWN)) quick = true;
        if (b.plungerHolds()) { if (pull || (quick && b.pull <= 0)) { const float was = b.pull; b.pull = std::min(1.f, b.pull + dt * .95f + (quick && !pull ? .15f : 0)); if ((int)(was * 9) != (int)(b.pull * 9)) sfx(300 + 240 * b.pull, 340 + 240 * b.pull, .04f, .08f, WV_SAW); } if (!pull && b.pull > 0) b.letGo(); }
        while (keyHit('X') || keyHit(VK_UP)) { b.nudge(DR.r(-3, 3), -5.5f); sfx(90, 50, .10f, .25f, WV_TRI); }
    }
    // ---- the picture
    void put(int x, int y, u32 c, float z) { if (x < 0 || y < 0 || x >= VW || y >= VH) return; const size_t i = (size_t)y * VW + x; if (z <= zb[i]) px[i] = c; }
    void ball(float bx, float by, float bz) {
        const float low = std::min(bz, b.floorAt(bx, by)), up = bz - low;   // the higher it is, the further away its shadow
        float sx, sy, z, X, Y, Z; art->cam.at({ bx + .30f + up * .55f, by + .26f + up * .53f, low }, sx, sy, Z); const float r = BALL_R * art->cam.f / Z;
        for (int j = -(int)r - 1; j <= r + 1; j++) for (int i = -(int)r - 1; i <= r + 1; i++) { const float u = i / r, v = j / (r * .85f); if (u * u + v * v > 1) continue; const int a = (int)sx + i, c = (int)sy + j; if (a < 0 || c < 0 || a >= VW || c >= VH) continue; const size_t q = (size_t)c * VW + a; if (zb[q] > Z - 1.0f && zb[q] < 1e8f) px[q] = mixu(px[q], 0x100810, .55f); }
        art->cam.at({ bx, by, bz + BALL_R }, X, Y, z); const float R = BALL_R * art->cam.f / z + .35f;
        for (int j = (int)(Y - R) - 1; j <= Y + R + 1; j++) for (int i = (int)(X - R) - 1; i <= X + R + 1; i++) {
            const float u = (i + .5f - X) / R, v = (j + .5f - Y) / R, q = u * u + v * v; if (q > 1) continue; const float n = sqrtf(1 - q), up = -v * .85f + n * .53f;   // polished steel: a bright room above, a table below
            const u32 below = mixu(0x3A2A28, 0xB08C78, sat(q * 1.1f)), above = mixu(0x9098A8, 0xF4F8FF, sat(up * 1.5f)); u32 c = up > .12f ? above : up > -.02f ? 0x181820 : below; const float s = hypotf(u + .36f, v + .42f); if (s < .24f) c = 0xFFFFFF; if (q > .84f) c = mixu(c, 0x101018, .55f);
            put(i, j, c, z - n * BALL_R);
        }
    }
    int state(int g) const {
        switch (g) {
        case G_CHEESE: return (int)b.down[0] + 2 * b.down[1] + 4 * b.down[2]; case G_CIG: return b.cig; case G_PLUNGER: return clampv((int)(b.pull * 5 + .5f), 0, 5);
        case G_FLIPL: case G_FLIPR: return clampv((int)((b.ang[g - G_FLIPL] - FLIP_REST) / (FLIP_UP - FLIP_REST) * (FLIPS - 1) + .5f), 0, FLIPS - 1);
        case G_STACHEL: case G_STACHER: return b.stachePic(g - G_STACHEL);
        case G_MOUTH: return b.st == BagGame::EATEN && fmodf(b.wait, .33f) < .24f; default: return b.lit[g] > 0;
        }
    }
    void gaze(const std::vector<BEyeDot>& v, int eye) {      // he follows the ball, without moving his head
        const float ex = eye ? bMir(EYE_AT.x) : EYE_AT.x; float gx = b.x - ex, gy = b.y - EYE_AT.y; if (b.st == BagGame::WAIT || b.st == BagGame::OVER) { gx = 9 * sinf(t * .7f); gy = 6 + 5 * sinf(t * .43f); } if (b.st == BagGame::EATEN) { gx = eye ? -4.f : 4.f; gy = 6; }
        const float l = std::max(.01f, hypotf(gx, gy)), k = .52f * std::min(1.f, l / 5); const V3 to = norm({ gx / l * k, .60f + (gy > 0 ? .30f : .22f) * gy / l * std::min(1.f, l / 5), .80f });
        for (auto& e : v) if (e.eye == eye) { const float a = dot(e.dir, to); if (a > .945f) px[e.at] = 0x0A0A10; else if (a > .83f) px[e.at] = toU(mulc(hex(a > .86f ? 0x6C98B8 : 0x2C4458), std::min(1.f, .3f + e.shade))); }
    }
    void smoke(float dt) {
        const V3 tip = cigTip(b.cig); puffAt -= dt; if (puffAt <= 0 && !b.noCig && b.st != BagGame::EATEN) { puffAt = .16f; puffs.push_back({ tip.x, tip.y, tip.z + .2f, 0, DR.r(0, 6) }); }
        for (size_t i = 0; i < puffs.size();) { Puff& p = puffs[i]; p.t += dt; p.y -= dt * 1.5f; p.z += dt * .5f; p.x += dt * .55f * sinf(p.t * 2.2f + p.turn * .25f + t * .4f); if (p.t > 3.2f) puffs.erase(puffs.begin() + i); else i++; }
        for (auto& p : puffs) {
            float X, Y, Z; art->cam.at({ p.x, p.y, p.z }, X, Y, Z); const float k = p.t / 3.2f, R = (.20f + .75f * k) * art->cam.f / Z, a = .34f * (1 - k) * std::min(1.f, p.t * 6);
            for (int j = (int)(Y - R); j <= Y + R; j++) for (int i = (int)(X - R); i <= X + R; i++) { if (i < 0 || j < 0 || i >= VW || j >= VH) continue; const float q = hypotf(i - X, j - Y) / R; if (q < 1) { u32& c = px[(size_t)j * VW + i]; c = mixu(c, 0xE8E8F0, a * (1 - q * q)); } }
        }
    }
    void table(Box c, float dt) {
        px = art->base.c; zb = art->base.z;
        for (int i = 0; i < LAMPS; i++) if (b.lampOn(i)) for (auto& d : art->base.lamps[i]) px[d.at] = d.c;
        const std::vector<BEyeDot>* eyes[2] = { &art->base.eyes, &art->base.eyes };
        for (int g = 0; g < G_ALL; g++) if (const int s = state(g)) { const BPatch& p = art->patch[g][s - 1]; for (auto& d : p.dots) { px[d.at] = d.c; zb[d.at] = d.z; } if (g <= G_EYER) eyes[g] = &p.eyes; }
        for (int e = 0; e < 2; e++) gaze(*eyes[e], e);
        if (b.st == BagGame::LANE || b.st == BagGame::PLAY || b.st == BagGame::WIRE) ball(b.x, b.y, b.z);
        smoke(dt);
        int ox = 0, oy = 0; if (b.shook > .75f) { ox = (int)(2 * sinf(t * 70)); oy = 1; }   // a push moves the table a little
        const Box k = meet({ c.x, c.y, VW, VH }, SF->c); for (int y = k.y; y < k.y + k.h; y++) for (int x = k.x; x < k.x + k.w; x++) { const int u = x - c.x - ox, v = y - c.y - oy; SF->p[(size_t)y * SF->w + x] = u >= 0 && v >= 0 && u < VW && v < VH ? px[(size_t)v * VW + u] : 0; }
    }
    // ---- the panel
    static int led(int x, int y, const str& s, u32 col) {    // a display with little round dots
        Face& F = face(TF_UI, 24); const u32 dim = mixu(0, col, .55f);
        for (char q : s) { if (q < 32 || q >= 127) continue; const Gly& g = F.g[(int)q]; for (int j = 0; j < g.h; j++) for (int i = 0; i < g.w; i++) if (g.b[(size_t)j * g.w + i]) dot1(x + g.ox + i, y + j, (i | j) & 1 ? dim : col); x += g.adv; }
        return x;
    }
    static void frame(Box q) { bevel(q.x - 3, q.y - 3, q.w + 6, q.h + 6, true, 0); fillB(q.x, q.y, q.w, q.h, 0); }
    static void loaf(Dots& o, int W, int H, const str& s, int cx, int y, int size) {   // letters with a crust
        Face& F = face(TF_IMPACT, size); const int tw = textW(F, s), pad = 6, w = tw + pad * 2, h = F.h + pad * 2; Dots m((size_t)w * h, 0); { Surf q = { m.data(), w, h, { 0, 0, w, h } }, *was = SF; SF = &q; text(F, pad, pad, s, 1); SF = was; }
        auto on = [&](int a, int e) { return a >= 0 && e >= 0 && a < w && e < h && m[(size_t)e * w + a]; };
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            const int X = cx - w / 2 + i, Yp = y + j; if (X < 0 || Yp < 0 || X >= W || Yp >= H) continue; u32 c;
            if (on(i, j)) { const float v = (j - pad) / (float)F.h, cut = fractf((i + j * .8f) / (size * .42f)); c = mixu(0xFFD884, 0xC06C1C, sat(v * 1.3f - .2f)); if (cut < .20f) c = mixu(c, 0xFFF0C8, .8f); if (!on(i - 1, j - 1)) c = 0xFFF4D8; else if (!on(i + 1, j + 1)) c = 0x7A3A0C; }
            else { bool near_ = false; for (int e = -2; e <= 2 && !near_; e++) for (int a = -2; a <= 2 && !near_; a++) near_ = on(i + a, j + e); if (near_) c = 0x2A1008; else if (on(i - 3, j - 3) || on(i - 4, j - 4)) c = 0x100404; else continue; }
            o[(size_t)Yp * W + X] = c;
        }
    }
    void panel(Box p) {
        bevel(p.x, p.y, p.w, p.h, false); const int X = p.x + 10, W = p.w - 20; int y = p.y + 9; const u32 INKC = 0xA4A8FF;
        frame({ X, y, W, TH }); { const Box k = meet({ X, y, W, TH }, SF->c); for (int j = k.y; j < k.y + k.h; j++) for (int i = k.x; i < k.x + k.w; i++) SF->p[(size_t)j * SF->w + i] = sign[(size_t)(j - y) * art->tw + i - X]; } y += TH + 11;
        frame({ X, y, 30, 28 }); led(X + 9, y + 3, b.st == BagGame::WAIT || b.st == BagGame::OVER ? "-" : num(4 - clampv(b.balls, 1, 3)), 0xFF6050); frame({ X + 38, y, W - 38, 28 }); { const str s = num(b.score); led(X + W - 6 - textW(face(TF_UI, 24), s), y + 3, s, INKC); } y += 39;
        const int left = p.y + p.h - 9 - y, h1 = 82, h2 = left - h1 - 11; auto words = [&](Box q, const str& s, u32 c) { frame(q); ClipTo k(q); int Y = q.y + 3; for (auto& l : wrapText(face(TF_UI, 24), s, q.w - 10)) { led(q.x + 6, Y, l, c); Y += 25; } return Y; };
        str msg_, order; const bool idle = b.st == BagGame::WAIT, over = b.st == BagGame::OVER;
        if (idle || over) { static const char* const HELP[] = { "Enter starts", "Left and right: baguettes", "Hold Space: the cork", "Up: push him a little" }; const int k = (int)(t / 2.6f) % 4; msg_ = over && t < 9 ? (best ? "The best one yet, " : "You were ") + str(BAG_RANKS[b.rank]) : str(HELP[k]); order = "Best " + num(GS.bagTop); }
        else { msg_ = sayT > 0 ? said : b.noCig ? "He needs a cigarette. TABAC" : b.feed ? "Hit the mouth" : str(BAG_RANKS[b.rank]) + (b.mult > 1 ? "  x" + num(b.mult) : ""); order = b.want().say + (b.want().n > 1 ? " " + num(b.did) + "/" + num(b.want().n) : str()); }
        words({ X, y, W, h1 }, msg_, INKC); y += h1 + 11; words({ X, y, W, h2 }, order, 0xFFC860);
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); int nx; const int bar = c.y + 1; auto me = [] { return findW<BagWin>(); };
        if (barWord(c.x + 2, bar, "Game", nx)) openMenu(c.x + 2, bar + 18, { { "New game (F2)", [me] { if (auto* m = me()) if (m->ready) m->fresh(); } }, { "Pause (P)", [me] { if (auto* m = me()) m->paused = !m->paused; } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        const int hx = nx; if (barWord(hx, bar, "Help", nx)) openMenu(hx, bar + 18, { { "How to play", [] { msg("3D Pinball Face Baguette", "This is Jean-Something. You have three balls and two baguettes.\n\nLeft and right arrow (or Z and /): the baguettes. Hold Space and let go: the cork. Up arrow: push the table, not too often.\n\nDo what he wants and you are promoted. The left ramp goes up on his beret, the right one over his forehead. Three cheeses, then the mouth, is a lot of points. When his cigarette is down to the filter, hit the TABAC sign.", "baguette"); } } });
        const Box v = { c.x, c.y + 20, VW, VH };
        if (!art->ok) {
            fillB(c.x, v.y, c.w, VH, 0); const str s = "Waking up the Frenchman"; led(c.x + (c.w - textW(face(TF_UI, 24), s)) / 2, v.y + VH / 2 - 40, s, 0xFFC860);
            const int bw = 300, x = c.x + (c.w - bw) / 2, n = (int)((bw - 8) * std::min(1.f, art->done / (float)std::max(1, (int)art->all))); bevel(x, v.y + VH / 2, bw, 22, true, 0); for (int i = 0; i + 9 <= n; i += 11) fillB(x + 4 + i, v.y + VH / 2 + 4, 9, 14, 0xD88C30); if (hot(v)) g_cursor = CU_BUSY; return;
        }
        if (loading) { loading = false; sign = art->title.c; { const V3 to = norm({ -.20f, .30f, .92f }); for (auto& e : art->title.eyes) { const float a = dot(e.dir, to); if (a > .93f) sign[e.at] = 0x0A0A10; else if (a > .80f) sign[e.at] = toU(mulc(hex(0x6C98B8), std::min(1.f, .3f + e.shade))); } } const int W = art->tw, H = art->th; loaf(sign, W, H, "3D PINBALL", W * 25 / 100, -4, std::max(18, H * 12 / 100)); loaf(sign, W, H, "FACE", W * 25 / 100, H * 13 / 100, H * 25 / 100); int z = W * 27 / 100; while (z > 12 && textW(face(TF_IMPACT, z), "BAGUETTE") > W - 14) z--; loaf(sign, W, H, "BAGUETTE", W / 2, H - face(TF_IMPACT, z).h - 9, z); }
        ready = true;
        if (act) {
            const bool idle = b.st == BagGame::WAIT || b.st == BagGame::OVER; if (keyHit(VK_F2) || (idle && (keyHit(VK_RETURN) || (IN_.press && hot(v))))) { fresh(); t = 0; }
            if (keyHit('P') && !idle) paused = !paused; if (!paused) { t += dt; sayT -= dt; const int was = b.st; keys(dt); b.step(dt); if (b.st == BagGame::OVER && was != b.st) t = 0; events(); music(dt); } IN_.ch.clear();
        } else { b.pull = 0; b.flip[0] = b.flip[1] = false; }
        fillB(c.x, v.y, c.w, VH, 0); table(v, act && !paused ? dt : 0); panel({ v.x + VW, v.y, PW, VH });
        if (paused || (!act && b.st != BagGame::WAIT && b.st != BagGame::OVER)) { ditherB(v.x, v.y, VW, VH, 0); const str s = "PAUSED"; const int tw = textW(face(TF_UI, 24), s); fillB(v.x + VW / 2 - tw / 2 - 10, v.y + VH / 2 - 6, tw + 20, 34, 0); led(v.x + (VW - tw) / 2, v.y + VH / 2, s, 0xFFC860); }
    }
};
static bool bagFront() { for (size_t i = WINS.size(); i-- > 0;) if (!WINS[i]->mini && !WINS[i]->dead) return dynamic_cast<BagWin*>(WINS[i].get()) != nullptr; return false; }   // it needs the whole screen, so Binny steps aside
