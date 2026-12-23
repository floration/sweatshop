// app.h - the studio: what is on the brush, how a stroke is walked, how time passes, saving. There is no undo: what is on the canvas is on the canvas.
#pragma once
#include "hairs.h"
#include "render.h"
#include "finish.h"
#include "scene.h"
#include "stretch.h"
#include "record.h"
#include <functional>

// opt: which kind of the tool; one: the only pigment it lays down, or -1 for the mix; R: its radius in units; full: ink left on a nib
struct Step { float x, y, ang, P, travel, dx, dy, speed; int region, tool, seed; bool land; Pose pose; int opt, one; float R, full; bool lift; }; // lift: the tool is pulled off the paint here
struct Op { enum K { WIPE, DIP, RINSE, INIT, STEP, TURN, CRAFT, LAY } k; Step s; float f; };
// Canvas and palette in units: a number of blocks, whose size depends on the grid (see base.h)
struct Blocks { float k[3]; float units(int i, float z, int b) const { return k[i] * b / z; } int cells(int i, int b) const { return (int)(k[i] * b + .5f); } float operator[](int i) const { return units(i, g_Z, g_B); } };
static const Blocks SHAPEW = { { 24, 18, 13.5f } }, SHAPEH = { { 18, 18, 18 } }; static const char* SHAPENAME[3] = { "Landscape", "Square", "Portrait" };
// The palette's place in the picture, in units. It keeps its size when the canvas is larger.
#define PALX (g_L.px / g_Z)
#define PALY (g_L.py / g_Z)
#define PALW (8 * g_L.P / g_Z)
#define PALH (10 * g_L.P / g_Z)
// canvas sizes on offer, as multiples of the normal one, which is 307 mm wide
static const float SHEETS[] = { .5f, 1, 1.5f, 2, 3, 4 }; static const int NSHEET = 6;
// the cell sizes on offer, in millimeters
static const float CELLMM[] = { .5f, .4f, .3f, .2f, .15f, .1f, .075f, .05f, .04f, .03f, .02f, .015f, .01f }; static const int NCELLMM = 13;

struct App {
    typedef Renderer::Chunk Chunk_; Renderer vk; Glob G = {};
    // materials in hand
    int type = OIL, tool = T_FLAT, support = 0, shapeId = 0, lamp = 0; float parts[NPIG] = {}; float thin = 0, med = 0, load = .7f, body = .45f, press = .55f, size[NTOOL]; bool redip = true, follow = true, dampView = false;
    float tilt = 0, tiltDir = 90; // tiltDir: which way is down, 90 is toward you, 0 to the right
    Scene scene; float &lightAng = scene.l[0].ang, &lightHt = scene.l[0].ht; // the first light, which the lamp sliders move
    // The stretcher the canvas is on, and how the cloth lies on it (stretch.h). That takes a moment to work out, so while a setting is
    // moved it happens on the side and the cloth follows when it is ready. dent: how deep the brush pushes it in, in units.
    Stretcher bars; Cloth cloth, clothNew; std::thread clothJob; std::atomic<bool> clothReady{ false }; float dent = 0; v2 dentAt = {};
    ~App() { if (clothJob.joinable()) clothJob.join(); }
    Cloth::Key clothKey() const { Cloth::Key k; k.s = bars; k.s.tidy(); k.W = SHAPEW[shapeId]; k.H = SHAPEH[shapeId]; k.back = backing(support); return k; }
    void tendCloth() {
        const bool down = st.on && !st.region && !still && !cloth.flat() && cloth.key.back == ON_BARS && presses(); if (down) dentAt = st.last; const float want = down ? clampv(st.P, 0.0f, 1.0f) * lerpf(9.0f, 1.6f, bars.tension) * (tool == T_KNIFE || tool == T_ROLLER || tool == T_SQUEEGEE ? 1.4f : 1.0f) : 0; dent += (want - dent) * .3f; if (dent < .02f) dent = 0;
        const Cloth::Key k = clothKey(); auto take = [&]() { vk.giveCloth(cloth.v); shotDue = true; }; if (clothJob.joinable()) { if (!clothReady && k.W == cloth.key.W && k.H == cloth.key.H && k.back == cloth.key.back) return; clothJob.join(); clothReady = false; cloth = std::move(clothNew); take(); }
        if (k.same(cloth.key)) return; if (!k.s.on || k.back == ON_NOTHING) { cloth.key = k; cloth.v.clear(); shotDue = true; return; }
        if (testing || cloth.v.empty() || k.W != cloth.key.W || k.H != cloth.key.H || k.back != cloth.key.back) { cloth.solve(k); take(); return; }
        clothReady = false; clothJob = std::thread([this, k]() { clothNew.solve(k); clothReady = true; });
    }
    // Does this tool lean on the canvas?
    bool presses() const { switch (tool) { case T_SPRAY: case T_AIRBRUSH: case T_CAN: case T_DRYER: case T_SPATTER: case T_POUR: case T_SALT: case T_HEAT: case T_ALCOHOL: case T_HAIR: return false; default: return true; } }
    void fillStretcher() {
        const bool on = !cloth.flat(), wood = cloth.key.back == ON_BARS; const Stretcher& s = cloth.key.s; const float depth = wood ? s.depth : cloth.key.back == ON_BOARD ? 3.0f : .4f, edge = wood ? s.round : cloth.key.back == ON_BOARD ? .5f : .12f;
        const float v[4][4] = { { on ? 1.0f : 0.0f, (float)cloth.nx, (float)cloth.ny, (float)cloth.key.back }, { edge * 5, depth * 5, wood ? s.folds : 0, wood ? 2 + edge * 2.5f : 1.0f }, { s.staple * 5, wood ? .15f + 1.1f * s.tension * tmin(1.5f, s.staple / 38) : 0, (float)s.seed, (s.painted ? 1.0f : 0.0f) + (s.staples ? 2.0f : 0.0f) }, { dentAt.x, dentAt.y, dent, 120 } }; memcpy(G.fr, v, sizeof v);
    }
    // The 3D view of the scene, and its size in pixels while something shows it (0: nobody does)
    RoomCam room; int roomW = 0, roomH = 0;
    // The capture screen. still: time stands still. see: the window of the picture it shows, w x h pixels from x0, y0 on, of a picture pw
    // pixels wide. shotDue: it has to be made again.
    bool still = false, shotOn = false, shotDue = true; Shot shot; struct See { float x0, y0, pw; int w, h; } see = {}; struct { Shot s; Scene c; See v; int lamp; } made = {}; int shotNo = 0;
    int opt[NTOOL] = {}; float ink = 1; int poured = 0;
    // A straightedge on the canvas. Strokes that start near it slide along it.
    bool ruler = false; v2 rulA = { 200, 600 }, rulB = { 1300, 600 }, rulD = {}, rulO = {}; bool ruled = false;
    v2 guide(v2 c) const { if (!ruled) return c; v2 e = c - rulO; return rulO + rulD * (e.x * rulD.x + e.y * rulD.y); }
    // What a pen says about how it is held: lean in x and y from -1 to 1, and its twist in radians, or -1 when it cannot tell
    v2 penTilt = {}; float penTwist = -1;
    // time
    double studio = 0, timeScale = 1, skip = 0, skipDone = 0; u32 frameNo = 0; float dtAcc = 0; double sims[8] = {};
    // tiles that need work
    double t = 0; std::vector<double> wake; std::vector<u8> wet, water, touch, stale; // stale: the picture of it has to be made again, when there is time
    // Chunks of the painting (see chunks.h). mk: marked for this frame; due: waits in the computer's memory and has to be drawn again;
    // back: came to the card since the last frame.
    std::vector<u8> mk, due; std::vector<int> back;
    // How many cells may be moved in one frame. When more are wet, tiles take turns, each making up for the time it missed.
    // This follows what the graphics card can do: down when frames come late, up when there is time to spare.
    double budget = 12e6, budgetTop = 8e7; int turns = 1; int use = 0; // use: groups of 4 pigments seen so far, a bit each
    struct Slot { std::vector<int> dried; bool valid = false, weighed = false; } slot[2];
    std::vector<Op> ops; bool modified = false;
    // brush
    float brushSum[NPIG + 5] = {}; float angle = 0, contentAng = 0; int seed = 1;
    struct { bool on = false; int region = 0; v2 last, prev, mid; float dist = 0, P = 0, left = 0, hold = 0; bool moved = false, land = false; v2 dir = {}, way = {}; float turn = 0, roll = 0, phase = 0, spd = 0; } st; Hairs hairs; int stamp = 0;
    // Who holds the brush. 0: a script, even pressure. 1: a mouse, which has no pressure of its own, so the arm supplies it:
    // it settles down, eases off when quick and lifts away at the end. 2: a pen, which brings its own pressure.
    int hand = 0;
    // The make of each brush: how many bristles (0: the usual number for its kind and size) and how stiff they are, 0 to 1
    int bristles[NTOOL] = {}; float stiff[NTOOL], thick[NTOOL] = {}; // thick: mm across one bristle, 0 for the usual
    // Impasto: 0 lays a thin even film, 1 heaps the paint on. Only paint that is stiff enough to stand can be heaped; firm() says how
    // much of that the paint on the bench is, by the same yield stress as rheo() in shaders\common.glsl.
    static bool heaps(int t) { return t <= T_KNIFE || t == T_SQUEEGEE || t == T_SPONGE; }
    static bool flies(int t) { return t == T_AIRBRUSH || t == T_SPATTER || t == T_CAN; } // paint through the air, which lands on wet paint and covers it
    float firm() { float P[NPIG], F0[4], F1[4]; recipe(P, F0, F1); const float phi = F1[2], q = F0[3] / .35f, tau = 900 * phi * phi * phi / tmax(1 - phi / .62f, .06f) + 70 * q * q * q; return tau / (tau + 15); }
    float heap() { return body > 0 && heaps(tool) && !holds(K_SCRAPE) ? body * firm() : 0; }
    // How several tubes go on the tool. 0: stirred together, 1: side by side, 2: hardly stirred, in streaks, 3: nearly stirred, a little of each still shows
    int mixHow = 0;
    // How the knife is held, and the comb turned round to the blunt end of its handle
    bool holds(int k) const { return tool == T_KNIFE && opt[tool] == k; } bool handleEnd() const { return tool == T_COMB && opt[tool] == 1; }
    // Tapping: straight down and up again, over and over along the way. The tufts are loaded thicker for it, as they must leave whole dabs.
    bool taps() const { return Hairs::has(tool) && opt[tool] == K_TAP; }
    void setKind(int k) { if (opt[tool] == k) return; opt[tool] = k; if (tool == T_COMB) size[tool] = clampv(k ? 2.5f : TOOL[tool].mm, mmMin(), mmMax()); if (tool == T_KNIFE) reload(true); if (Hairs::has(tool) && redip) reload(false); }
    // Another cap on the can. Each brings its own width; the slit is held at an angle, as for lettering.
    void setCap(int k) { setKind(k); size[T_CAN] = clampv(CAP[k].mm, mmMin(), mmMax()); if (k == CAP_SLIT && turn[T_CAN] == 0) turnBy(-.7854f); }
    // um of enamel that land in the middle of the cone in one second. The can gives the same amount whatever the distance, so close up,
    // where the cone is small, it lies thicker.
    float sprayRate(const Step& s) { const Cap& c = CAP[clampv(s.opt, 0, (int)NCAP - 1)]; const float near_ = c.mm / tmax(s.R * .4f, .3f); return c.rate * clampv(near_ * near_, .2f, 4.0f) * (.3f + 1.27f * s.P) * load / .7f; }
    // Spray paint is for walls: the first time it is used on a canvas that lies flat, the easel stands up, so that the paint can run. It
    // lies down again for the next other tool. Whoever sets the easel by hand is left alone. 1: stood up, -1: laid down.
    bool raised = false, setByHand = false;
    int stand(int region) {
        if (region || support == BATH) return 0; if (tool == T_CAN) { if (tilt >= 1 || setByHand) return 0; tilt = 80; tiltDir = 90; raised = true; wakeAll(); return 1; }
        if (!raised) return 0; tilt = 0; raised = false; wakeAll(); return -1;
    }
    // Length across the stroke against length along it. The edge of a knife is about 0.7 mm thick, or what the grid can show.
    float aspect() { return holds(K_EDGE) ? tmin(TOOL[tool].aspect, tmax(1.75f, 1.3f / g_Z) / radius()) : handleEnd() ? 1.0f : TOOL[tool].aspect; }
    bool dipsNow() const { return dips(tool) && !holds(K_SCRAPE); }
    float tip() { return holds(K_SCRAPE) ? 30000.0f : (taps() ? tmax(TOOL[tool].tip, 260.0f) : TOOL[tool].tip) * (1 + 3 * heap()); }
    // Paint is held between the hairs, so a sparse head holds less of it and a dense one more
    float belly() { if (holds(K_SCRAPE)) return 0; const float k = heap(), own = taps() ? tmax(TOOL[tool].belly, 1600.0f) : TOOL[tool].belly, b = k > 0 ? tmax(own, tmin(own * (1 + 2.5f * k), 20000.0f)) : own; return !Hairs::has(tool) || !bristles[tool] ? b : b * clampv(powf((float)bristles[tool] / Hairs::natural(tool, radius()), .4f), .35f, 1.4f); }
    // 0: dripping full, 1: nothing on the hairs
    float dryness() { float tot = 0; for (float q : brushSum) tot += q; const float as = aspect(); float area = 3.14159f * radius() * radius() * (as < 1 ? as * 1.8f : 1.2f); return clampv(1 - tot / (area * (tip() + belly()) * .55f + 1), 0.0f, 1.0f); }
    bool testing = false;

    int regionAt(v2 c) { if (c.x >= 0 && c.y >= 0 && c.x < SHAPEW[shapeId] && c.y < SHAPEH[shapeId]) return 0; if (c.x >= PALX && c.y >= PALY && c.x < PALX + PALW && c.y < PALY + PALH) return 1; return -1; }
    // Finer grids can draw finer brushes, but the patch of cells that stands for the brush has its limits.
    static float nudge() { return tmin(1.0f, 2 / g_Z); } // on fine grids, small distances count too
    // The size of the single hair is its thickness, from one cell up. What holds its paint is always the same small bead around it.
    static float mmMin(int t = T_FLAT) { return t == T_HAIR ? tmax(.05f, .2f / g_Z) : g_Z > 3.5f ? .3f : 1.0f; }
    static float mmMax(int t = T_FLAT) { if (t == T_HAIR) return 1; float half = BRUSH / 2 / g_Z; return half > 125 ? 49.0f : floorf((half - 4) / 1.15f * .4f * 2) / 2; }
    float hairMm() const { return tool == T_HAIR ? size[tool] : thick[tool]; } // how thick each hair is, 0 for the usual
    float radius() { return tool == T_HAIR ? 2.5f : clampv(size[tool] * 2.5f, 2.0f * (g_Z > 3.5f ? .375f : 1.0f), tmin(124.0f, mmMax() * 2.5f + .01f)); }

    // ---- the second 16 pigments ------------------------------------------------------------------------------------
    int noRoom = 0; // something was refused, and the interface says so. 1: a color or tool, 2: a stroke or press, 3: the marbling bath
    int dipping() const { int m = 0; for (int i = 0; i < NPIG; i++) if (parts[i] > 0) m |= 1 << (i >> 2); return m; }
    static int layersFor(int m) { return m >> 8 & 3 ? NMOST : m >> 4 & 15 ? NMORE : 0; }
    // The first time one of them is picked, the painting gets its second image.
    void moreColors(int layers) {
        if (vk.addExtra(layers)) return; noRoom = 1; const bool some = vk.extraOn; use &= (some ? 255 : 15) | USE_TECH; float left = 0; for (int i = some ? 32 : NBASE; i < NPIG; i++) parts[i] = 0; for (float p : parts) left += p; if (left <= 0) parts[10] = 1;
    }
    // The special tools, metals, glowing paint and the marbling bath need the technique image. If there is no room, they do nothing.
    void special() {
        if (!vk.underOn && !vk.noUnder && support != BATH) { const bool heaped = heap() >= .02f; for (const Op& o : ops) if (o.k == Op::STEP && o.s.region == 0 && (heaped || flies(o.s.tool))) { vk.addUnder(); break; } }
        if (vk.techOn > 1) return; bool want = support == BATH || (use | dipping()) >> 8 & 3; for (const Op& o : ops) want = want || ((o.k == Op::STEP || o.k == Op::CRAFT) && crafty(o.s.tool)); if (!want) return;
        if (vk.addTech(2)) { relight(); return; }
        noRoom = 1; ops.erase(std::remove_if(ops.begin(), ops.end(), [](const Op& o) { return (o.k == Op::STEP || o.k == Op::CRAFT) && crafty(o.s.tool); }), ops.end()); for (int i = 32; i < NPIG; i++) parts[i] = 0; use &= 255 | USE_TECH; if (!dipping()) parts[10] = 1; if (support == BATH) { support = 0; Op o = {}; o.k = Op::INIT; ops.push_back(o); }
    }

    // ---- the grid --------------------------------------------------------------------------------------------------
    void tilesReset() { wake.assign(NTILE, 0); wet.assign(NTILE, 0); water.assign(NTILE, 0); touch.assign(NTILE, 0); stale.assign(NTILE, 1); due.assign(vk.ck.size(), 0); mk.assign(vk.ck.size(), 0); back.clear(); slot[0].valid = slot[1].valid = false; }
    int chunkOf(int tile) const { const int n = Renderer::CH / TC; return tile / TX / n * vk.CX + tile % TX / n; }
    bool here(int k) const { return !vk.ck[k].parked && vk.haveOf(vk.ck[k]) != 0; }
    template <class F> void tilesOf(int k, F f) const { const int n = Renderer::CH / TC; for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) f((k / vk.CX * n + y) * TX + k % vk.CX * n + x); }
    // Would the painting on the easel still have the same size in millimeters?
    bool sameSheet(float z) { float f = vk.blockFor(z) / z, g = g_B / g_Z; return fabsf(f / g - 1) < .04f; }
    // On the marbling bath one drop moves the film everywhere, so all of it has to be on the card at once
    bool bathFits(int b, int shape) const { return !vk.sparse || (size_t)(Renderer::up(SHAPEW.cells(shape, b)) / Renderer::CH) * (Renderer::up(18 * b) / Renderer::CH) * (FUND + 3) < vk.capU * 9 / 10; }

    // A painting outside the graphics card: how it is laid out, and its chunks
    struct Sheet { Lay L = {}; std::vector<Renderer::Held> h; int cx() const { return Renderer::up(L.w) / Renderer::CH; } int cy() const { return Renderer::up(L.h) / Renderer::CH; } };
    struct Cells { int x, y, w, h; };
    static Cells place(const Lay& l, int r, int shape) { return r ? Cells{ l.px, l.py, 8 * l.P, 10 * l.P } : Cells{ 0, 0, SHAPEW.cells(shape, l.B), SHAPEH.cells(shape, l.B) }; }
    // The globals as the next commands will see them, for work done between frames
    void globals() { VKC(vkDeviceWaitIdle(vk.dev)); fillGlob(); memcpy(vk.ubo[vk.fr].p, &G, sizeof G); vk.clock = studio; }
    // Copies the painting off the card. move: what waits in the computer's memory is taken, not copied; the grid is about to go.
    void sheetOf(Sheet& s, bool move) {
        globals(); s.L = g_L; s.h.clear(); s.h.resize(vk.ck.size()); std::vector<int> ks; for (int k = 0; k < (int)vk.ck.size(); k++) if (vk.ck[k].region >= 0 && here(k)) ks.push_back(k); std::vector<Renderer::Held> o; vk.pull(ks, o); for (size_t i = 0; i < ks.size(); i++) s.h[ks[i]] = std::move(o[i]);
        for (size_t k = 0; k < vk.ck.size(); k++) if (vk.ck[k].parked) { if (move) { s.h[k] = std::move(vk.ck[k].held); vk.ck[k].parked = false; vk.ck[k].held = {}; } else s.h[k] = vk.ck[k].held; }
    }
    // Brings chunk k of a new grid over from an old one. Thicknesses stay what they are, so the painting holds as much paint as before.
    // Where the old painting has no chunk there is bare canvas: no paint, and a height of 0, which is filled in on the card.
    static void recast(const Sheet& s, const Lay& to, int shape, int k, Renderer::Held& out) {
        const int C = Renderer::CH, cx = s.cx(), nx = Renderer::up(to.w) / C, tx = k % nx * C, ty = k / nx * C; const size_t U = (size_t)C * C * 8;
        for (int r = 0; r < 2; r++) {
            const Cells A = place(s.L, r, shape), B = place(to, r, shape); const int x0 = tmax(tx, B.x), x1 = tmin(tx + C, B.x + B.w), y0 = tmax(ty, B.y), y1 = tmin(ty + C, B.y + B.h); if (x0 >= x1 || y0 >= y1) continue;
            // for every cell of the new grid, the cells of the old one it takes from, and how much of each: the two nearest when
            // going finer, all that it covers when going coarser
            struct Mix { int at, n; std::vector<float> k; }; const int from = r ? s.L.P : s.L.B, into = r ? to.P : to.B; const double q = (double)from / into; auto mixes = [&](int a0, int a1, int first, int origin, int count) { std::vector<Mix> m(a1 - a0); for (int i = a0; i < a1; i++) {
                Mix& e = m[i - a0]; const int c = i - origin; if (from <= into) { double f = (c + .5) * q - .5; int j = (int)floor(f); float g = (float)(f - j); int a = clampv(j, 0, count - 1), b = clampv(j + 1, 0, count - 1); e.at = a; e.k = a == b || g == 0 ? std::vector<float>{ 1 } : std::vector<float>{ 1 - g, g }; }
                else { double lo = c * q, hi = lo + q; int a = clampv((int)floor(lo + 1e-6), 0, count - 1), b = clampv((int)ceil(hi - 1e-6), a + 1, count); e.at = a; float sum = 0; for (int j = a; j < b; j++) { float w = (float)(tmin(hi, j + 1.0) - tmax(lo, (double)j)); e.k.push_back(w); sum += w; } for (float& w : e.k) w /= sum; }
                e.at += first; e.n = (int)e.k.size(); } return m; };
            const std::vector<Mix> mx = mixes(x0, x1, A.x, B.x, A.w), my = mixes(y0, y1, A.y, B.y, A.h); const int sx0 = mx.front().at, sx1 = mx.back().at + mx.back().n, sy0 = my.front().at, sy1 = my.back().at + my.back().n, w = sx1 - sx0;
            u64 any = 0; for (int j = sy0 / C; j <= (sy1 - 1) / C; j++) for (int i = sx0 / C; i <= (sx1 - 1) / C; i++) { const Renderer::Held& h = s.h[(size_t)j * cx + i]; any |= h.mask; if (h.mask) out.since = tmax(out.since, h.since); } if (!any) continue;
            std::vector<float> row((size_t)w * 4), pres(w);
            // covered wet paint cannot be averaged with cells that have none, so on another grid it counts as set
            for (int l = 0; l < FUND; l++) {
                if (!(any >> l & 1)) continue; const bool ground = l >= 11 && l < 14; std::vector<u8> px(U, 0); bool some = false; // ground: height and color of the surface
                for (int y = y0; y < y1; y++) {
                    std::fill(row.begin(), row.end(), 0.0f); if (ground) std::fill(pres.begin(), pres.end(), 0.0f); const Mix& v = my[y - y0];
                    for (int j = 0; j < v.n; j++) { const int sy = v.at + j; for (int i = sx0 / C; i <= (sx1 - 1) / C; i++) { const Renderer::Held& h = s.h[(size_t)(sy / C) * cx + i]; const u16* p = (const u16*)h.layer(l); if (!p) continue; const int a = tmax(sx0, i * C), b = tmin(sx1, (i + 1) * C); p += ((size_t)(sy % C) * C + a - i * C) * 4; float* o = &row[(size_t)(a - sx0) * 4]; for (int c = 0; c < (b - a) * 4; c++) if (p[c]) o[c] += v.k[j] * halfToFloat(p[c]); if (ground) for (int c = a; c < b; c++) pres[c - sx0] += v.k[j]; } }
                    u16* d = (u16*)px.data() + ((size_t)(y - ty) * C + x0 - tx) * 4; for (int x = x0; x < x1; x++, d += 4) { const Mix& h = mx[x - x0]; const float* p = &row[(size_t)(h.at - sx0) * 4]; float f = 1; if (ground) { float there = 0; for (int j = 0; j < h.n; j++) there += h.k[j] * pres[h.at - sx0 + j]; if (there < .5f) continue; if (there < .9999f) f = 1 / there; } for (int c = 0; c < 4; c++) { float t = 0; for (int j = 0; j < h.n; j++) t += h.k[j] * p[j * 4 + c]; if (t > 0) { d[c] = floatToHalf(t * f); some = true; } } }
                }
                if (some) { out.mask |= 1ull << l; out.z.insert(out.z.end(), px.begin(), px.end()); }
            }
        }
    }
    // Nothing but untouched support: no paint, no technique, nothing sealed or cured into the surface
    static bool isBare(const Renderer::Held& e) { if (e.mask & ~(7ull << 11)) return false; const u16* p = (const u16*)e.layer(11); if (p) for (int i = 0; i < Renderer::CH * Renderer::CH; i++) { const float w = halfToFloat(p[i * 4 + 3]); if (p[i * 4 + 1] || p[i * 4 + 2] || (w > 0 && fabsf(w - .75f) > .001f && fabsf(w - .15f) > .001f)) return false; } return true; }
    // Puts a painting on the easel, whatever grid it was made on. What does not fit on the card waits in the computer's memory.
    void adopt(Sheet& s) {
        globals(); vk.tick++; const bool same = !memcmp(&s.L, &g_L, sizeof(Lay)) && s.h.size() == vk.ck.size(); const int n = (int)vk.ck.size(); if (same) for (auto& e : s.h) if (e.mask >> FUND) { vk.addUnder(); break; }
        for (int a = 0, e = 0; a < n; a = e) {
            for (e = tmin(a + 128, n); e < n && vk.ck[e].g != e;) e++; // groups stay whole
            std::vector<Renderer::Held> h(e - a); parFor((int)h.size(), [&](int i) { if (vk.ck[a + i].region < 0) return; if (same) h[i] = std::move(s.h[a + i]); else { recast(s, g_L, shapeId, a + i, h[i]); if (isBare(h[i])) h[i] = {}; } });
            std::vector<int> ks; for (int i = 0; i < (int)h.size(); i++) if (h[i].mask) { vk.ck[a + i].held = std::move(h[i]); vk.ck[a + i].parked = true; ks.push_back(a + i); } if (ks.empty()) continue; if (!vk.sparse || vk.usedMB() * 8 + (double)vk.groups(ks).size() * vk.grp * vk.chunkUnits() <= vk.capU * .8) vk.need(ks, back);
            for (int k : ks) tilesOf(k, [&](int i) { wet[i] = water[i] = 1; wake[i] = t + 1.3; }); // no longer: readStats believes a tile that says it is dry only then
        }
        relight();
    }
    // Megabytes the painting takes, on the card and beside it
    void weigh(double& on, double& beside) const { on = beside = 0; for (auto& c : vk.ck) { if (c.region < 0) continue; if (c.parked) beside += c.held.z.size() / 1048576.0; else on += Renderer::unitsIn(vk.haveOf(c)) / 8.0; } }
    // Changes the size of the cells. keep: the painting moves over to the new grid; otherwise the easel gets a blank canvas.
    // False if the card had no room for it after all; a painting that was to be kept is then back on its old grid.
    bool setGrid(float z, int block, bool keep) {
        st.on = false; if (keep) while (!ops.empty()) frame(1 / 60.0f, {}, false);
        vkDeviceWaitIdle(vk.dev); const int b0 = g_B; const float z0 = g_Z; bool made = true; Sheet old; const bool mod = modified; const double clock = studio; const float easel = tilt;
        if (keep) {
            // both versions are in memory for a moment, and of the new one whatever does not fit on the card stays there
            double on, beside; weigh(on, beside); const double grown = (on + beside) * (z / z0) * (z / z0), over = vk.sparse ? tmax(0.0, grown - vk.capU / 8.0 * .8) : grown; const double left = Renderer::freeRamMB(); if (left < on + over + 2000) LOG("       no room to change the resolution: takes %.0f MB of the computer's memory, %.0f left", on + over + 2000, left); if (left < on + over + 2000 || (support == BATH && !bathFits(block, shapeId))) return false;
            sheetOf(old, true);
        } else use = 0;
        const int more = layersFor(use), lev = keep ? vk.techOn : 0; auto room = [&]() { return (!more || vk.addExtra(more)) && (lev < 2 || vk.addTech(2)); };
        // a painting that only changes its grid goes on being the same one; a blank canvas starts a new recording
        struct Calm { Rec* r; ~Calm() { if (r) r->off--; } } calm{ keep ? &rec : 0 }; if (keep) rec.off++;
        vk.makeGrid(z, block); if (g_B != block || !room()) { made = false; if (keep) { block = b0; vk.makeGrid(z0, b0); if (g_B != b0 || !room()) fatal("The graphics card ran out of memory"); } } if (g_B < 64 * g_Z * vk.sheetS * .94f) vk.sheetS = g_B / g_Z / 64; // as large as it came out
        // the memory of older coats is a luxury, and the first thing to go
        if (vk.techOn < 2 && (!vk.roomy() || !vk.addTech(1))) use &= ~USE_TECH; const int techIs = vk.techOn; hairs.tool = -1; memset(brushSum, 0, sizeof brushSum); tilesReset(); for (int i = 0; i < NTOOL; i++) size[i] = clampv(size[i], mmMin(i), mmMax(i)); ops.clear(); newCanvas(support, shapeId);
        if (!keep) { Op o = {}; o.k = Op::INIT; o.s.region = 1; ops.push_back(o); reload(true); return made; }
        vk.techOn = techIs; vk.passes(); ops.clear(); modified = mod; studio = clock; tilt = easel; adopt(old); rec.off--; calm.r = 0; reload(true); return made;
    }

    // ---- the recording (record.h) ------------------------------------------------------------------------------------
    // Every way the hand can change the painting goes through one of the functions below that open a Note. The outermost one is written
    // down, with whatever setting is different from the last time, and what it does in turn is not.
    Rec rec; Sheet recStart; // recStart: what lay on the glass palette when the canvas was new
    static const int LOUD = 55, TOOLSET = 7; // settings below LOUD are read while paint already on its way lands; 1 to TOOLSET belong to the tool
    template <class F> void eachSet(F f) {
        f(tool); f(opt[tool]); f(size[tool]); f(stiff[tool]); f(thick[tool]); f(bristles[tool]); f(turn[tool]); f(type); f(thin); f(med); f(load); f(body); f(mixHow); for (float& p : parts) f(p); f(tilt); f(tiltDir);
        f(press); f(redip); f(follow); f(angle); f(contentAng); f(hand); f(penTilt.x); f(penTilt.y); f(penTwist); f(ruler); f(rulA.x); f(rulA.y); f(rulB.x); f(rulB.y); f(ink); f(poured); f(seed);
    }
    std::vector<u32> settings() { std::vector<u32> w; eachSet([&](auto& v) { u32 k = 0; memcpy(&k, &v, sizeof v); w.push_back(k); }); return w; }
    void giveSettings(const std::vector<std::pair<int, u32>>& s) {
        int i = 0; size_t at = 0; eachSet([&](auto& v) {
            typedef typename std::remove_reference<decltype(v)>::type T; if (at < s.size() && s[at].first == i) { const u32 k = s[at++].second; if constexpr (std::is_same<T, bool>::value) v = k != 0; else { memcpy(&v, &k, 4); if constexpr (std::is_same<T, float>::value) if (!(fabsf(v) < 1e9f)) v = 0; } }
            // the first one says which tool the next few belong to, so it has to be a real one before they are looked at
            if (!i) tool = clampv(tool, 0, (int)NTOOL - 1); i++; }); type = clampv(type, 0, (int)NTYPE - 1); opt[tool] = clampv(opt[tool], 0, 7); hand = clampv(hand, 0, 2); size[tool] = clampv(size[tool], .05f, 60.0f); bristles[tool] = clampv(bristles[tool], 0, (int)Hairs::MAXN); body = clampv(body, 0.0f, 1.0f); mixHow = clampv(mixHow, 0, 3);
    }
    void noteSet() { rec.set(settings(), 1, TOOLSET); rec.tilt = tilt; rec.dir = tiltDir; }
    struct Note { App& a; bool top; Note(App& x) : a(x), top(x.rec.live() && x.rec.depth == 0) { a.rec.depth++; if (top) a.noteSet(); } ~Note() { a.rec.depth--; if (top) a.rec.last = a.settings(); } Note(const Note&) = delete; };
    // Places are kept in steps of 1/128 unit on a sheet of the normal size, canvas and palette each from its own corner, and strokes
    // only ever use such places. So the replay on the same grid gets exactly what the hand did.
    float fine(int r) const { return r ? 65536 / PALW : 8192 * g_Z / g_B; } int snapX(float x, int r) const { return (int)lroundf((x - (r ? PALX : 0)) * fine(r)); } int snapY(float y, int r) const { return (int)lroundf((y - (r ? PALY : 0)) * fine(r)); } static int snapP(float p) { return clampv((int)lroundf(p * 4096), 0, 8192); }
    v2 snapped(int X, int Y, int r) const { return { X / fine(r) + (r ? PALX : 0), Y / fine(r) + (r ? PALY : 0) }; }
    // The palette is not cleaned when a new canvas is stretched, so it goes into the recording as it was, on cells of 0.4 mm
    void keepPalette() {
        recStart = {}; std::vector<int> all; for (int k = 0; k < (int)vk.ck.size(); k++) if (vk.ck[k].region == 1 && vk.painted(k)) all.push_back(k); if (all.empty()) return; const Lay to = vk.layFor(.5f, vk.blockFor(.5f)); if (!to.B) return; const int C = Renderer::CH;
        globals(); Sheet s, o; s.L = g_L; s.h.resize(vk.ck.size()); o.L = to; o.h.resize((size_t)o.cx() * o.cy()); const Cells A = place(g_L, 1, shapeId), B = place(to, 1, shapeId); const float q = (float)A.w / B.w; bool some = false;
        // only so much at a time as goes into one chunk of the copy
        for (int j = B.y / C; j <= (B.y + B.h - 1) / C; j++) for (int i = B.x / C; i <= (B.x + B.w - 1) / C; i++) {
            const float x0 = A.x + (i * C - B.x) * q - 2, y0 = A.y + (j * C - B.y) * q - 2, x1 = x0 + C * q + 4, y1 = y0 + C * q + 4; std::vector<int> ks, card; for (int k : all) { const float x = (float)(k % vk.CX * C), y = (float)(k / vk.CX * C); if (x < x1 && y < y1 && x + C > x0 && y + C > y0) { ks.push_back(k); if (!vk.ck[k].parked) card.push_back(k); } } if (ks.empty()) continue;
            if (Renderer::freeRamMB() < ks.size() * (double)vk.chunkUnits() / 8 + 1000) { recStart = {}; return; } std::vector<Renderer::Held> h; vk.pull(card, h); for (size_t n = 0; n < card.size(); n++) s.h[card[n]] = std::move(h[n]); for (int k : ks) if (vk.ck[k].parked) s.h[k] = vk.ck[k].held;
            Renderer::Held& e = o.h[(size_t)j * o.cx() + i]; recast(s, to, shapeId, j * o.cx() + i, e); if (isBare(e)) e = {}; else { e.since = 0; some = true; } for (int k : ks) s.h[k] = {};
        }
        if (some) recStart = std::move(o);
    }
    // Which groups of pigments are in there
    static int usedIn(const Sheet& s) { u64 any = 0; for (auto& e : s.h) any |= e.mask; int u = 0; for (int l = 0; l < NALL; l++) if (any >> l & 1) for (int k = 0; k < 10; k++) if (Renderer::idle(l, ~(1 << k))) u |= 1 << k; return u; }
    // Everything on the bench, as bytes, to put it back after the program has painted something by itself
    template <class F> void bench(F f) {
        f(type); f(tool); f(support); f(shapeId); f(parts); f(thin); f(med); f(load); f(body); f(mixHow); f(press); f(size); f(redip); f(follow); f(tilt); f(tiltDir); f(opt); f(ink); f(poured); f(ruler); f(rulA); f(rulB); f(rulD); f(rulO); f(ruled); f(penTilt); f(penTwist); f(studio); f(timeScale); f(skip); f(skipDone); f(dtAcc); f(sims);
        f(budget); f(turns); f(use); f(modified); f(angle); f(contentAng); f(seed); f(st); f(hand); f(bristles); f(stiff); f(thick); f(turn); f(testing); f(noRoom); f(dropAt); f(still); f(shotOn); f(see); f(roomW); f(roomH);
    }
    std::vector<u8> takeBench() { std::vector<u8> o; bench([&](auto& v) { o.insert(o.end(), (const u8*)&v, (const u8*)&v + sizeof v); }); return o; }
    void giveBench(const std::vector<u8>& b) { size_t at = 0; bench([&](auto& v) { memcpy((void*)&v, &b[at], sizeof v); at += sizeof v; }); }

    void start() {
        tilesReset(); for (int i = 0; i < NTOOL; i++) stiff[i] = TOOL[i].stiff; for (int i = 0; i < NTOOL; i++) size[i] = clampv((float)TOOL[i].mm, mmMin(i), mmMax(i)); memset(parts, 0, sizeof parts); parts[10] = 1; setLamp(0); memcpy(g_WD65, g_W, sizeof g_W);
        opt[T_PENCIL] = opt[T_PASTE] = 1; if (vk.roomy()) vk.addTech(1); fillStatic(); for (int i = 0; i < 2; i++) vk.waitFrame(); newCanvas(0, 0); Op o = {}; o.k = Op::INIT; o.s.region = 1; ops.push_back(o); reload(true);
    }
    void setType(int n) { type = n; thin = TYPE[n].thin; med = 0; reload(true); }
    void newCanvas(int s, int sh) { if (s == BATH && !bathFits(g_B, sh)) { s = 0; noRoom = 3; } if (!rec.off) { try { keepPalette(); } catch (const std::bad_alloc&) { recStart = {}; } rec.start(s, sh); } if (vk.techOn > 1) { vk.techOn = 1; vk.passes(); } slot[0].valid = slot[1].valid = false; support = s; shapeId = sh; tilt = 0; raised = setByHand = false; Op o = {}; o.k = Op::INIT; o.s.region = 0; ops.push_back(o); studio = 0; skip = 0; relight(); modified = false; wet.assign(NTILE, 0); water.assign(NTILE, 0); }

    // One micrometre of the paint being dipped into: tube, then medium, then thinner
    void recipe(float P[NPIG], float F0[4], float F1[4]) {
        const PaintType& T = TYPE[type]; float tot = 0, fill = 0; for (int i = 0; i < NPIG; i++) { tot += parts[i]; fill += parts[i] * PIG[i].fill; } if (tot <= 0) { fill = tot = 1; }
        // the can is filled with its own enamel, resin dissolved in quick solvent, whatever paint is on the bench
        if (tool == T_CAN) { const float pig = fill > 0 ? .12f : 0; for (int i = 0; i < NPIG; i++) P[i] = pig > 0 ? pig * parts[i] * PIG[i].fill / fill : 0; F0[0] = F0[2] = F1[0] = F1[1] = F1[3] = 0; F0[1] = .615f; F0[3] = .385f - pig; F1[2] = pig; return; }
        float pig = T.tube.pig * fill / tot, rest = (1 - pig) / (1 - T.tube.pig), m = med, vol = (1 + m) / (1 - thin), th = vol * thin, k = 1 / vol;
        for (int i = 0; i < NPIG; i++) P[i] = fill > 0 ? pig * parts[i] * PIG[i].fill / fill * k : 0;
        F0[0] = (T.tube.water * rest + T.medium.water * m + (T.turps ? 0 : th)) * k; F0[1] = (T.tube.solv * rest + T.medium.solv * m + (T.turps ? th : 0)) * k; F0[2] = (T.tube.oil * rest + T.medium.oil * m) * k; F0[3] = (T.tube.poly * rest + T.medium.poly * m) * k;
        F1[0] = (T.tube.gum * rest + T.medium.gum * m) * k; F1[1] = 0; F1[2] = 0; for (int i = 0; i < NPIG; i++) F1[2] += P[i]; F1[3] = 0;
    }
    void reload(bool wipe) { Note n(*this); if (n.top) rec.one(Rec::RELOAD, wipe); ink = 1; Op o = {}; if (wipe) { o.k = Op::WIPE; ops.push_back(o); } if (dipsNow()) { o.k = Op::DIP; o.f = contentAng; ops.push_back(o); } } // a dip keeps the angle of its moment: by the time it runs, a stroke may have turned the brush
    // Clears the glass
    void scrape() { Note n(*this); if (n.top) rec.ev(Rec::SCRAPE); Op o = {}; o.k = Op::INIT; o.s.region = 1; ops.push_back(o); }
    // 0: in water, 1: in turpentine, 2: only wiped on a rag, which leaves the tool nearly empty but not clean
    void wash(int how) { Note n(*this); if (n.top) rec.one(Rec::WASH, how); Op o = {}; o.k = Op::RINSE; o.f = (float)how; ops.push_back(o); }

    void fillStatic() {
        for (int i = 0; i < NPIG; i++) { for (int b = 0; b < 8; b++) G.K[i * 2 + b / 4][b & 3] = PIG[i].K[b]; G.pg[i][0] = PIG[i].s; G.pg[i][1] = PIG[i].n; G.pg[i][2] = settleSpeed(PIG[i]); G.pg[i][3] = PIG[i].stain; G.drier[i / 4][i & 3] = PIG[i].drier; G.dens[i / 4][i & 3] = PIG[i].dens; }
    }
    void fillGlob() {
        fillStretcher();
        for (int j = 0; j < 3; j++) for (int b = 0; b < 8; b++) G.W[j * 2 + b / 4][b & 3] = g_W[j][b];
        for (int r = 0; r < 2; r++) { const Support& s = r ? PALETTE : SUPPORT[support]; float a[4] = { s.cap, s.soak, s.pin, s.relief }, b[4] = { s.kind, s.pitch, s.oilCap, s.wick }; memcpy(G.sup[r * 2], a, 16); memcpy(G.sup[r * 2 + 1], b, 16); memcpy(G.supR[r * 2], s.R, 32); }
        int rg[2][4] = { { 0, 0, SHAPEW.cells(shapeId, g_B), SHAPEH.cells(shapeId, g_B) }, { g_L.px, g_L.py, g_L.px + 8 * g_L.P, g_L.py + 10 * g_L.P } }; memcpy(G.reg, rg, sizeof rg); G.scr[3] = g_Z;
        float gr[4] = { (float)BRUSH, (float)TC, (float)vk.canvas.w, (float)vk.canvas.h }; memcpy(G.grid, gr, 16); use |= dipping() | (vk.techOn ? USE_TECH : 0); G.use[0] = use; G.use[1] = TX; G.use[2] = vk.surfM.mips > 1; G.use[3] = vk.CX;
        float ta = tilt * 3.14159265f / 180; auto tidy = [](float v) { return fabsf(v) < 1e-5f ? 0.0f : v; }; float tl[4] = { tidy(sinf(ta) * cosf(tiltDir * 3.14159265f / 180)), tidy(sinf(ta) * sinf(tiltDir * 3.14159265f / 180)), cosf(ta), LAMPUV[lamp] }; memcpy(G.tl, tl, 16); G.ex[0] = support == BATH ? 1.0f : 0.0f; G.ex[1] = heaps(tool) && !holds(K_SCRAPE) ? body : 0; G.sim[0] = sinf(ta); G.sim[1] = cosf(ta); G.sim[2] = (float)studio; G.sim[3] = (float)(frameNo & 0xffff);
        float P[NPIG], F0[4], F1[4]; recipe(P, F0, F1); memcpy(G.loadP, P, sizeof G.loadP); memcpy(G.loadF0, F0, 16); memcpy(G.loadF1, F1, 16);
        // bristles stiffer than usual also cut deeper furrows and push more wet paint off, softer ones glide over it
        const Tool& T = TOOL[tool]; const float ds = stiff[tool] - T.stiff, furrow = ds == 0 ? T.contrast : clampv(T.contrast + .6f * ds, .05f, 1.0f), scoop = ds == 0 ? T.scoop : clampv(T.scoop + .35f * ds, .1f, 1.0f);
        float b0[4] = { radius() * g_Z, aspect(), stiff[tool], T.hair }, b1[4] = { furrow, tip(), belly(), taps() ? tmax(T.film, 80.0f) : T.film * (holds(K_EDGE) ? 1.5f : 1.0f) }, b2[4] = { load, scoop, T.mix, TYPE[type].turps ? 1.0f : 0.0f }; memcpy(G.br0, b0, 16); memcpy(G.br1, b1, 16); memcpy(G.br2, b2, 16);
        float a = lightAng * 3.14159265f / 180, e = lightHt * 3.14159265f / 180; G.light[0] = cosf(a) * cosf(e); G.light[1] = sinf(a) * cosf(e); G.light[2] = sinf(e); G.light[3] = lamp == BLACKLIGHT ? .12f : 1.0f; G.scr[2] = dampView && !still ? 1.0f : 0.0f;
        int n = 0; const float S = sheetW(); for (int i = 0; i < scene.n; i++) {
            const Light& l = scene.l[i]; if (!l.on) continue; float (*q)[4] = &G.lt[n++ * 3]; const RGB c = colorOf(l); const v3 p = l.kind ? placeOf(l, S) : toward(l); const bool aims = l.kind == SPOT; const float B = l.beam * 3.14159265f / 180;
            // a light in the room is as strong as the far lamp when it stands where a new one does: 1.1 sheets off, 42 degrees up
            const float v[3][4] = { { p.x, p.y, p.z, (float)l.kind }, { c.r, c.g, c.b, l.kind == FARLIGHT ? tanf(l.haze * 3.14159265f / 360) : (l.kind == SPOT ? .012f : l.size) * S }, { aims ? l.aimX * S : 0, aims ? l.aimY * S : 0, cosf(B), 1.21f * S * S * 1.4945f } }; memcpy(q, v, sizeof v);
        }
        // Eyes get used to more light than usual, nearly all of it, going by the brightest part of the canvas. (See fromLight in shaders\look.glsl.)
        float gain = 1; if (scene.adapt) {
            float most = 0; const float W = SHAPEW[shapeId], H = SHAPEH[shapeId]; for (int j = 0; j < 49; j++) {
                const v3 at = { (j % 7 / 6.0f - .5f) * W, (j / 7 / 6.0f - .5f) * H, 0 }; float E = .5f * scene.room; for (int i = 0; i < n; i++) {
                    const float (*q)[4] = &G.lt[i * 3]; const v3 p = { q[0][0], q[0][1], q[0][2] }; float k = 1; if (q[0][3] > .5f) { const v3 d = p - at; const float dd = tmax(dot(d, d), 1.0f); const v3 L = d * (1 / sqrtf(dd)); const float c = dot(L, unit(p - v3{ q[2][0], q[2][1], 0 })); k = q[2][3] / (dd + q[1][3] * q[1][3]) * tmax(L.z, 0.0f); if (q[0][3] > 2.5f) { const float x = clampv((c - q[2][2]) / tmax(1e-6f, .45f * (1 - q[2][2])), 0.0f, 1.0f); k *= x * x * (3 - 2 * x); } else if (q[0][3] > 1.5f) k *= tmax(c, 0.0f); }
                    E += .5f * k * (.2126f * q[1][0] + .7152f * q[1][1] + .0722f * q[1][2]); }
                most = tmax(most, E); }
            if (most > 1.001f) gain = powf(most, -.92f); }
        for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++) G.lt[i * 3 + 1][k] *= gain; G.rm[0] = G.rm[1] = G.rm[2] = scene.room * gain; G.rm[3] = (float)n;
    }
    static float sheetW() { return 24 * g_B / g_Z; }

    // ---- strokes ---------------------------------------------------------------------------------------------------
    void setTool(int n) { if (tool == n) return; tool = n; contentAng = angle = turn[n]; if (holdsPaint(n)) reload(true); }
    // How far each tool is turned in the hand, clockwise. Flat tools that follow the stroke are turned by this much from square to it;
    // everything else simply stands at this angle. Works during a stroke too.
    float turn[NTOOL] = {};
    void turnBy(float d) { float& t = turn[tool]; t += d; if (t > 3.1417f) t -= 6.2831853f; if (t < -3.1417f) t += 6.2831853f; angle += d; }
    void setFollow(bool on) { follow = on; if (!on && !st.on) angle = turn[tool]; }
    // The shortest way from the angle now to one square to the stroke. Hair tools look the same from both sides, so no wrist turns them right round.
    float toSquare(v2 dir) const { float d = atan2f(-dir.x, dir.y) + turn[tool] + (holds(K_EDGE) ? 1.5708f : 0.0f) - angle; while (d > 1.5708f) d -= 3.14159265f; while (d < -1.5708f) d += 3.14159265f; return d; }
    // What this bit of the stroke does to the head: a curve throws weight on the outer side, drag gathers it, no wrist is level
    Pose pose(v2 dir, float travel, float speed) {
        const float R = radius(); float ca = cosf(angle), sa = sinf(angle); Pose q;
        if (st.moved) { if (len(st.dir) > .5f) { float bend = atan2f(st.dir.x * dir.y - st.dir.y * dir.x, st.dir.x * dir.x + st.dir.y * dir.y) * R / tmax(travel, .5f); st.turn += (clampv(bend, -2.0f, 2.0f) - st.turn) * tmin(1.0f, travel / (R * .5f)); } st.dir = dir; st.spd += (speed - st.spd) * tmin(1.0f, travel / 25); }
        float gone = tmin(1.0f, st.dist / (R * 1.5f)), quick = clampv(st.spd / 350, 0.0f, 1.0f), w = st.dist / R;
        q.lean = clampv(st.roll * (hand ? 1.0f : .35f) + .22f * Hairs::wave(w * .9f + st.phase) + .8f * st.turn * (ca * dir.y - sa * dir.x), -1.0f, 1.0f);
        // a leaning pen lays the hairs over, and puts the weight on the side it leans to
        if (hand == 2) { q.tilt = penTilt; q.lean = clampv(q.lean + .8f * (ca * penTilt.x + sa * penTilt.y), -1.0f, 1.0f); }
        q.bow = (sa * dir.x - ca * dir.y) * gone * (.08f + .10f * quick); q.gather = clampv(gone * (.18f + .55f * quick) + .14f * Hairs::wave(w * .55f + st.phase * 2.3f), 0.0f, 1.0f); return q;
    }
    void addStep(v2 p, float P, float travel, v2 dir, float speed) {
        if (hand == 2 && penTwist >= 0) angle = penTwist + turn[tool]; else if (follow && st.moved && aspect() < 1 && !taps()) { angle += toSquare(dir) * tmin(1.0f, travel / (radius() * (hand ? 1.5f : .5f))); }
        // the paint on the tool turns with it as soon as that shifts the outermost of it by a cell
        if (holdsPaint(tool) && fabsf(angle - contentAng) > (heap() < .02f ? .06f : clampv(1.2f / (radius() * g_Z), .02f, .06f))) { Op o = {}; o.k = Op::TURN; o.f = angle - contentAng; contentAng = angle; ops.push_back(o); }
        Op o = {}; o.k = Op::STEP; o.s = { p.x, p.y, angle, clampv(P, .02f, 1.0f), travel, dir.x, dir.y, speed, st.region, tool, seed++, st.land, pose(dir, travel, speed) }; outfit(o.s); st.land = false; ops.push_back(o); modified = true;
    }
    // One tap of a brush: down, a moment of contact, straight off. No two are alike: the wrist turns a little, the weight shifts.
    void tapAt(v2 p, float P) {
        const u32 k = (u32)seed * 2654435761u; auto r = [&](int s) { return (k >> s & 0xff) / 255.0f; }; const float keep = angle, way = tmin(1.0f, radius() * .05f); Pose q; q.tap = .01f + .99f * r(3); q.lean = (r(11) - .5f) * .7f; if (hand == 2) q.tilt = penTilt; if (taps()) angle = turn[tool]; angle += (r(19) - .5f) * .5f; P *= .8f + .35f * r(23);
        static const float press_[4] = { .7f, 1, 1, .8f }; const v2 d = { -sinf(angle), cosf(angle) }; st.land = true; auto pose_ = [&]() { ops.back().s.pose = q; }; const bool moved = st.moved; st.moved = false;
        for (int i = 0; i < 4; i++) { addStep(p + d * (way * i / 4), P * press_[i], 3, d, 30); pose_(); } if (heap() >= .02f) { liftOff(p + d * way, P * .9f, d); pose_(); } st.moved = moved; angle = keep;
    }
    // Along the way of the pointer, a tap every now and then, not quite in line
    void tapAlong(v2 c, float P) {
        for (int i = 0; i < 400; i++) { const float R = radius(), as = aspect(); const u32 k = (u32)seed * 2246822519u; auto r = [&](int s) { return (k >> s & 0xff) / 255.0f; }; const v2 e = c - st.last; const float L = len(e), gap = tmax(R * (as < 1 ? 1.1f : 1.3f) * (.7f + .6f * r(5)), spacing()); if (L < gap) break; st.last = st.last + e * (gap / L); st.dist += gap; const float a = r(13) * 6.2832f, m = R * .28f * r(21); tapAt(st.last + v2{ cosf(a) * m, sinf(a) * m }, P); }
    }
    // Fills in what only the special tools need
    void outfit(Step& s) {
        const float lean = hand == 2 ? tmin(1.0f, len(penTilt)) : 0; s.opt = opt[tool]; s.one = -1; s.R = radius(); s.full = 1;
        if (tool == T_PENCIL) { if (s.opt < 3) s.one = 15; s.R *= 1 + 5 * lean; s.P /= 1 + 1.5f * lean; } if (tool == T_CHARCOAL) { s.one = s.opt == 2 ? 0 : 15; s.R *= 1 + 2 * lean; s.P /= 1 + .7f * lean; }
        // How far along its stroke a stick is, for its streaks. No hand draws a line of even width: the point wears, and rolls a little.
        if (tool == T_PENCIL || tool == T_CHARCOAL) { s.full = st.phase * 977 + st.dist; if (hand) s.R *= 1 + .10f * Hairs::wave(st.dist * .021f + st.phase) + .05f * Hairs::wave(st.dist * .067f + st.phase * 2.3f); }
        // a can sprays by the clock. Holding still counts as a sixtieth of a second a step.
        if (tool == T_CAN) s.full = s.speed > 0 ? tmin(s.travel * .2f / s.speed, .5f) : 1 / 60.0f;
        if (tool == T_PASTE && s.opt) s.one = 0; if (tool == T_NIB) { s.full = ink; ink = tmax(0.0f, ink - s.travel * s.R * (.4f + .6f * s.P) / 5200); }
        // a cup filled in layers lets its colors out one after the other
        if (tool == T_POUR && !s.opt) { float tot = 0; for (float p : parts) tot += p; float at = fmodf(poured++ / 9.0f, tmax(tot, .01f)); for (int i = 0; i < NPIG; i++) { if (parts[i] > 0 && at < parts[i]) { s.one = i; break; } at -= parts[i]; } }
        if (s.one >= 0) use |= 1 << (s.one >> 2);
    }
    void craftOp(v2 at, v2 to, float ang, int region, bool whole = false) { Op o = {}; o.k = Op::CRAFT; o.s.x = at.x; o.s.y = at.y; o.s.dx = to.x; o.s.dy = to.y; o.s.ang = ang; o.s.P = press; o.s.travel = whole ? 1.0f : 0.0f; o.s.region = region; o.s.tool = tool; o.s.seed = seed++; outfit(o.s); ops.push_back(o); modified = true; }
    void peelAll() { Note n(*this); if (n.top) rec.ev(Rec::PEEL); int t = tool; tool = T_PEEL; craftOp({}, {}, 0, 0, true); tool = t; }
    // Takes the marbled paint off the bath with a sheet of paper, which becomes the canvas
    void layPaper(int s) { if (support != BATH) return; Note n(*this); if (n.top) rec.one(Rec::PAPER, s); Op o = {}; o.k = Op::LAY; o.s.opt = s; ops.push_back(o); modified = true; }
    // A stroke may start a little off the edge of the canvas, as real ones do
    void strokeBegin(v2 c, float P, int r) {
        const int X = snapX(c.x, r), Y = snapY(c.y, r), Q = snapP(P); c = snapped(X, Y, r); P = Q / 4096.0f; Note n(*this); if (n.top) rec.begin(r, X, Y, Q); ruled = false; if (ruler && r == 0 && !oneShot(tool)) { v2 d = rulB - rulA; float l = len(d); if (l > 5) { d = d * (1 / l); v2 e = c - rulA; float along = e.x * d.x + e.y * d.y, off = fabsf(e.x * d.y - e.y * d.x); if (off < 100 && along > -60 && along < l + 60) { ruled = true; rulD = d; rulO = c; } } }
        st.on = st.land = true; st.region = r; st.last = st.prev = st.mid = c; st.dist = st.left = st.hold = 0; st.P = P * ((tool == T_PENCIL || tool == T_CHARCOAL) && hand == 1 ? .45f : crafty(tool) || tool == T_CAN ? 1.0f : hand == 1 ? .06f : .5f); st.moved = false; st.dir = st.way = {}; st.turn = st.spd = 0; u32 k = (u32)seed * 2654435761u; st.roll = ((k >> 8 & 0xff) / 255.0f - .5f) * 1.1f; st.phase = (k >> 16 & 0xff) / 40.0f;
        if (!follow || aspect() >= 1) angle = turn[tool];
        if (oneShot(tool)) return; if (tool == T_NIB && redip) ink = 1; if (tool == T_COMB || holds(K_SCRAPE)) reload(true); if (redip && r == 0 && dipsNow()) reload(false); if (taps()) { angle = turn[tool]; tapAt(c, P); return; } if (aspect() >= 1) addStep(c, st.P, 1, { 0, 1 }, 0);
    }
    float spacing() { float R = radius(); if (tool == T_HAIR) return clampv(hairMm() * 2.5f, .35f, 1.0f); const float sp = clampv(R * aspect() * .22f, tmin(1.0f, R * .5f), 3.5f); return heap() < .02f ? sp : tmax(sp * .45f, .5f); } // thick paint would keep a rib from every step, so they lie closer
    // The way a stroke goes, evened out over about half a brush width: pointer samples sit on whole pixels, so from one to the next it
    // twitches, and every furrow and ridge laid out along it would twitch too.
    bool steadyWay = true;
    v2 wayOn(v2 d, float travel) { v2& w = st.way; if (len(w) < .5f) w = d; else { w = w + (d - w) * tmin(1.0f, travel / clampv(radius() * .8f, 5.0f, 24.0f)); const float l = len(w); w = l > .05f ? w * (1 / l) : d; } return w; }
    void walk(v2 a, v2 b, float P, float dt) {
        float L = len(b - a); if (L < 1e-3f) return; v2 d = (b - a) * (1 / L); float R = radius(), sp = spacing(), speed = L * .2f / tmax(dt, .001f);
        while (st.left + L >= sp) { float g = sp - st.left; a = a + d * g; L -= g; st.left = 0; st.dist += sp; float want = hand == 1 && tool != T_CAN ? P * (1.15f - .60f * clampv(st.spd / 450, 0.0f, 1.0f) + .16f * Hairs::wave(st.dist / R * .7f + st.phase * 1.7f)) : P; st.P += (want - st.P) * tmin(1.0f, sp / (hand == 1 ? tmax(18.0f, R * (1.0f + .5f * sinf(st.phase))) : 18.0f)); addStep(a, st.P * (1 - .2f * clampv(speed / 600, 0.0f, 1.0f)), sp, steadyWay ? wayOn(d, sp) : d, speed); } st.left += L;
    }
    void strokeMove(v2 c, float P, float dt) {
        // for a can creeping along, the time of moves too small to count is not lost
        if (tool == T_CAN) { if (st.on && len(guide(snapped(snapX(c.x, st.region), snapY(c.y, st.region), st.region)) - st.prev) < 1.5f * nudge()) { st.hold += dt; return; } dt += st.hold; st.hold = 0; }
        if (!st.on) return; const int r = st.region, X = snapX(c.x, r), Y = snapY(c.y, r), Q = snapP(P), D = clampv((int)lroundf(dt * 1e4f), 0, 100000); c = guide(snapped(X, Y, r)); P = Q / 4096.0f; dt = D * 1e-4f; if (len(c - st.prev) < .75f * nudge()) return; Note note(*this); if (note.top) rec.move(X, Y, Q, D); if (oneShot(tool)) { st.prev = c; st.moved = st.moved || len(c - st.last) > 8; return; } if (taps()) { st.prev = c; st.moved = true; tapAlong(c, P); return; } st.hold = 0; if (!st.moved) { v2 d = c - st.last; if (len(d) < 2 * nudge()) return; st.moved = true; if (follow && aspect() < 1) { angle += toSquare(d); float e = angle - contentAng; if (holdsPaint(tool)) { Op o = {}; o.k = Op::TURN; o.f = e; ops.push_back(o); } contentAng = angle; } }
        // quadratic smoothing through the midpoints of the pointer samples
        v2 m = (st.prev + c) * .5f, p0 = st.mid; int n = clampv((int)(len(m - p0) / 6), 1, 24); for (int i = 1; i <= n; i++) { float t2 = (float)i / n, u = 1 - t2; v2 q = p0 * (u * u) + st.prev * (2 * u * t2) + m * (t2 * t2); walk(st.last, q, P, dt / n); st.last = q; } st.mid = m; st.prev = c;
    }
    // Stamps, stencils and sheets: as turned, or pointing the way they are dragged
    float pressAngle() const { if (tool == T_TAPE || tool == T_PRINT || tool == T_FOLD) return 0; v2 d = st.prev - st.last; return st.on && st.moved ? atan2f(d.x, -d.y) : turn[tool]; }
    // idle: seconds since the pointer last moved. A quick stroke leaves the canvas while still moving, so it thins out.
    // Stiff paint sticks to the tool as it comes off, and is left standing as a lip at the end of the stroke
    void liftOff(v2 p, float P, v2 d) { if (heap() < .02f) return; if (len(d) < .5f) d = { 0, 1 }; addStep(p, tmax(P, .12f), 2, d, 60); ops.back().s.lift = true; }
    void strokeEnd(float P, float idle = 0) {
        if (!st.on) return; const int Q = snapP(P), D = clampv((int)lroundf(idle * 1e4f), 0, 100000); P = Q / 4096.0f; idle = D * 1e-4f; Note note(*this); if (note.top) rec.end(Q, D); ruled = false;
        if (oneShot(tool)) {
            // dragging lays tape from end to end, and turns everything else
            const float ang = pressAngle(); st.on = false; v2 d = st.prev - st.last; if (tool == T_TAPE && !st.moved) d = { 0, 0 }; if (tool == T_TAPE && len(d) < 20) return; if ((tool == T_PRINT || tool == T_FOLD) && st.region) return;
            craftOp(st.last, st.prev, ang, st.region); return;
        }
        if (taps() || (tool == T_FAN && !st.moved)) { if (!taps()) tapAt(st.last, P); st.on = false; return; } // a click with the fan is a tap
        // the finger comes off the cap: a last bit of the way, or for a click a short puff
        if (tool == T_CAN) { if (st.moved) walk(st.last, st.prev, P, .016f); else for (int i = 0; i < 3; i++) addStep(st.last, st.P, .3f, { 0, 1 }, 0); st.on = false; return; }
        if (hand == 1) {
            const float R = radius(), sp = spacing(); float keep = angle;
            if (st.moved) {
                walk(st.last, st.prev, P, .05f + idle); v2 p = st.prev, d = st.dir; float away = st.spd * expf(-idle * 14), L = tmin(R * (.15f + 1.9f * clampv(away / 350, 0.0f, 1.0f)), 110.0f) * (1 - .55f * heap()), P0 = st.P; int n = tmax(3, (int)(L / sp));
                for (int i = 1; i <= n; i++) { float g = (float)i / n; p = p + d * (L / n); st.dist += L / n; addStep(p, P0 * powf(1 - g, .8f), L / n, d, st.spd); } liftOff(p, P0 * .6f, d);
            } else {
                // a dab: down, a short pull, up
                bool flat = aspect() < 1; const bool still_ = holds(K_EDGE) || holds(K_PAT); if (flat && follow && !still_) angle += st.roll * .8f; v2 d = { -sinf(angle), cosf(angle) }; if (d.y < 0) d = d * -1.0f; float L = still_ ? 1.0f : R * (flat ? .55f : .4f) * (1 + .5f * sinf(st.phase * 3)); int n = clampv((int)(L / sp), 6, 24);
                for (int i = 0; i <= n; i++) { float g = (float)i / n; addStep(st.last + d * (L * g), P * 1.1f * powf(sinf(3.14159f * (.12f + .86f * g)), .7f), L / n, d, 60); st.dist += L / n; } liftOff(st.last + d * L, P * .7f, d); angle = keep;
            }
            st.on = false; return;
        } if (!st.moved) { for (int i = 0; i < 4; i++) addStep(st.last, P, 2, { 0, 1 }, 0); liftOff(st.last, P, { 0, 1 }); } else { walk(st.last, st.prev, st.P, .05f); liftOff(st.prev, st.P, st.dir); } st.on = false; }

    // The tool rests on the canvas while the button is held
    void dwell() { if (!st.on || taps() || (tool == T_FAN && !st.moved)) return; Note n(*this); if (n.top) rec.ev(Rec::DWELL); addStep(st.last, st.P, .3f, { 0, 1 }, 0); }

    // ---- one frame -------------------------------------------------------------------------------------------------
    void touchRect(float x0, float y0, float x1, float y1) { auto T = [](float q) { return (int)floorf(q * g_Z / TC); }; for (int j = tmax(0, T(y0)); j <= tmin(TY - 1, T(y1)); j++) for (int i = tmax(0, T(x0)); i <= tmin(TX - 1, T(x1)); i++) { int k = j * TX + i; if (!here(chunkOf(k))) continue; touch[k] = true; wet[k] = true; wake[k] = t + 1.5; } }
    void touchBox(float x, float y, float r) { touchRect(x - r, y - r, x + r, y + r); }
    // A box in units, cut to a region and turned into cells and groups of 8
    struct Box { int x, y, w, h; int gx() const { return (w + 7) / 8; } int gy() const { return (h + 7) / 8; } };
    Box cells(float x0, float y0, float x1, float y1, int r) const { const int* g = G.reg[r]; int a = clampv((int)floorf(x0 * g_Z), g[0], g[2]), b = clampv((int)floorf(y0 * g_Z), g[1], g[3]), c = clampv((int)ceilf(x1 * g_Z), g[0], g[2]), d = clampv((int)ceilf(y1 * g_Z), g[1], g[3]); return { a, b, c - a, d - b }; }
    // ---- which chunks of the painting a frame needs on the card
    void mark(int k, std::vector<int>& ks) { if (mk[k] || vk.ck[k].region < 0) return; const int g = vk.ck[k].g; for (int i = g; i < g + vk.ck[g].gn; i++) if (!mk[i]) { mk[i] = 1; ks.push_back(i); } }
    void markBox(float x0, float y0, float x1, float y1, int r, std::vector<int>& ks) { const float m = 7; const Box b = cells(x0 - m, y0 - m, x1 + m, y1 + m, r); if (b.w <= 0 || b.h <= 0) return; const int C = Renderer::CH; for (int j = b.y / C; j <= (b.y + b.h - 1) / C; j++) for (int i = b.x / C; i <= (b.x + b.w - 1) / C; i++) mark(j * vk.CX + i, ks); }
    void markPainted(std::vector<int>& ks) { for (int k = 0; k < (int)vk.ck.size(); k++) if (vk.ck[k].region == 0 && vk.painted(k)) mark(k, ks); }
    // What one op reaches; the same sizes as in runOps and what it calls
    void reach(const Op& o, std::vector<int>& ks) {
        // heaped strokes need room for what they cover
        struct Deep { App& a; std::vector<int>& ks; size_t n; bool on; ~Deep() { if (on) for (size_t i = n; i < ks.size(); i++) a.vk.ck[ks[i]].deep = true; } } deep_{ *this, ks, 0, vk.underOn && o.k == Op::STEP && o.s.region == 0 && support != BATH && (heap() >= .02f || flies(o.s.tool)) };
        const Step& s = o.s; const float W = SHAPEW[shapeId], H = SHAPEH[shapeId]; auto disc = [&](float r) { markBox(s.x - r, s.y - r, s.x + r, s.y + r, s.region, ks); };
        if (o.k == Op::STEP) { if (support == BATH && s.region == 0) markBox(0, 0, W, H, 0, ks); else if (s.region >= 0) disc(s.tool == T_STYLUS ? clampv(s.R, 6.0f, 60.0f) * 1.75f + 6 + s.travel : crafty(s.tool) ? s.R + 2 : Hairs::has(s.tool) ? radius() * 1.35f + 10 : handleEnd() ? radius() * 2.2f + 4 : s.tool == T_CAN ? s.R * 1.5f + 4 : radius() + 2); }
        else if (o.k == Op::LAY) markBox(0, 0, W, H, 0, ks); else if (o.k == Op::INIT) markPainted(ks);
        else if (o.k == Op::CRAFT) switch (s.tool) {
        case T_TAPE: markBox(tmin(s.x, s.dx) - s.R, tmin(s.y, s.dy) - s.R, tmax(s.x, s.dx) + s.R, tmax(s.y, s.dy) + s.R, s.region, ks); break;
        case T_FOLD: { std::vector<int> p; markPainted(p); for (int k : p) mk[k] = 0; for (int k : p) mark(k, ks); const float C = Renderer::CH / g_Z; for (int k : p) { const float x = k % vk.CX * C, y = k / vk.CX * C; if (s.opt == 0) markBox(W - x - C, y, W - x, y + C, 0, ks); else markBox(x, H - y - C, x + C, H - y, 0, ks); } break; }
        case T_PRINT: markBox(s.x - PALW / 2 - 1, s.y - PALH / 2 - 1, s.x + PALW / 2 + 1, s.y + PALH / 2 + 1, 0, ks); markBox(PALX, PALY, PALX + PALW, PALY + PALH, 1, ks); break;
        case T_PEEL: markPainted(ks); break; default: disc(s.R * 1.45f + 2); }
    }
    // How many of the waiting ops this frame can run, and the chunks they need. What could never fit is dropped.
    size_t plan(std::vector<int>& ks, int most) {
        const size_t room = vk.roomFor(); size_t n = 0; int steps = 0;
        while (n < ops.size() && steps < most) {
            const Op& o = ops[n]; if (o.k == Op::INIT && o.f <= 0) break; const size_t had = ks.size(); reach(o, ks); if (o.k == Op::STEP || o.k == Op::CRAFT) steps++;
            if (vk.sparse && ks.size() > had && ks.size() > room * 7 / 10) { const bool alone = ks.size() - had > room * 95 / 100; if (alone || had) { while (ks.size() > had) { mk[ks.back()] = 0; ks.pop_back(); } } if (alone) { if (noRoom != 2) LOG("       a step is too large for the card, which has room for %d chunks", (int)room); noRoom = 2; ops.erase(ops.begin() + n); continue; } if (had) break; }
            n++; if (o.k == Op::LAY) break;
        }
        return n;
    }
    // The chunks on screen, when the view is close enough to show single cells, and a margin (m), as a smooth close-up looks 3 cells further
    void inView(std::vector<int>& ks) {
        if (shotOn && see.w) { const float px = 1 / (see.pw / picW()) / tmax(1.0f, shot.zoom); if (px <= 2.5f) shotBox(see.x0, see.y0, see.x0 + see.w, see.y0 + see.h, see.pw, ks); return; }
        for (int r = 0; r < 2; r++) { const float* v = r ? G.pv : G.cv; if (v[0] <= 0 || g_Z / v[0] > 2.5f) continue; const float ox = r ? PALX : 0, oy = r ? PALY : 0; const float m = 4 / g_Z; const Box b = cells(ox - v[1] / v[0] - m, oy - v[2] / v[0] - m, ox + (vk.scr.w - v[1]) / v[0] + m, oy + (vk.scr.h - v[2]) / v[0] + m, r); if (b.w <= 0 || b.h <= 0) continue; const int C = Renderer::CH; for (int j = b.y / C; j <= (b.y + b.h - 1) / C; j++) for (int i = b.x / C; i <= (b.x + b.w - 1) / C; i++) ks.push_back(j * vk.CX + i); }
    }
    void blankRegion(int r) { vk.wipe(r); for (int i = 0; i < NTILE; i++) { const int k = chunkOf(i); if (vk.ck[k].region != r) continue; wet[i] = water[i] = touch[i] = 0; wake[i] = 0; stale[i] = 1; due[k] = 0; } }
    // Brings what this frame works on to the card. Returns how many ops can run.
    size_t gather(bool fast, bool drawn) {
        std::fill(mk.begin(), mk.end(), 0); std::vector<int> ks, more; const size_t n0 = vk.roomFor(); size_t n = plan(ks, mostSteps()); for (auto& c : vk.ck) c.hot = false; for (int i = 0; i < NTILE; i++) if (wet[i] && water[i]) vk.ck[chunkOf(i)].hot = true;
        if (!vk.need(ks, back)) { LOG("       no room for %d steps on %d chunks: room for %d on the card, %.0f MB free there, %.0f left on the computer", (int)n, (int)ks.size(), (int)vk.roomFor(), vk.freeCardMB(), Renderer::freeRamMB()); noRoom = 2; ops.erase(ops.begin(), ops.begin() + n); n = 0; st.on = false; }
        // wet paint that may move, and its neighbours. What is on the card already comes first.
        auto ring = [&](int i, auto f) { const int x = i % TX, y = i / TX; for (int b = tmax(0, y - 1); b <= tmin(TY - 1, y + 1); b++) for (int a = tmax(0, x - 1); a <= tmin(TX - 1, x + 1); a++) f(chunkOf(b * TX + a)); }; std::vector<int> live; for (int i = 0; i < NTILE; i++) if (wet[i] && (water[i] || wake[i] > t || fast)) live.push_back(i);
        for (int i : live) ring(i, [&](int k) { if (here(k)) mark(k, more); }); auto room = [&]() { return !vk.sparse || ks.size() + more.size() < n0 * 9 / 10; }; for (int i : live) ring(i, [&](int k) { if (!mk[k] && room()) mark(k, more); });
        std::vector<int> see; if (drawn && vk.sparse && vk.surfM.mips > 1) { inView(see); if (see.size() * 6 > vk.capU) see.clear(); for (int k : see) if (vk.ck[k].parked && room()) mark(k, more); }
        // parked chunks whose picture is out of date take turns while nobody paints
        if (ops.empty() && !st.on) { int q = 0; for (int k = 0; k < (int)due.size() && q < 48; k++) if (due[k]) { if (!vk.ck[k].parked) due[k] = 0; else if (ks.size() + more.size() + 48 < n0 && !mk[k]) { mark(k, more); q++; } } }
        vk.need(more, back); if (!see.empty()) { int fresh = 0; std::vector<int> s; for (int k : see) if (!vk.ck[k].parked && (vk.ck[k].look || ++fresh <= 256)) s.push_back(k); vk.needLook(s, back); } vk.gone.clear(); return n;
    }
    // One pass of a special tool over such a box
    void craft(VkCommandBuffer c, const Step& s, float x0, float y0, float x1, float y1) {
        Box b = cells(x0, y0, x1, y1, s.region); if (b.w <= 0 || b.h <= 0 || !vk.pCraft) return; Push u = {}; const bool two = s.tool == T_TAPE; float a[4] = { s.x * g_Z, s.y * g_Z, s.ang, s.P }, e[4] = { two ? s.dx * g_Z : s.dx, two ? s.dy * g_Z : s.dy, s.travel, s.R * g_Z }; memcpy(u.a, a, 16); memcpy(u.b, e, 16);
        u.i[0] = s.opt; if (s.tool == T_NIB || s.tool == T_PENCIL || s.tool == T_CHARCOAL) memcpy(&u.i[1], &s.full, 4); else u.i[1] = s.tool == T_PEEL ? s.R > 5000 : s.land; u.i[2] = s.region; u.i[3] = s.tool; u.j[0] = b.x; u.j[1] = b.y; u.j[2] = s.seed; u.j[3] = s.one; vk.bind(c, vk.pCraft); vk.push(c, u); vkCmdDispatch(c, b.gx(), b.gy(), 1); Renderer::syncCS(c); touchRect(x0, y0, x1, y1);
    }
    void pressOn(VkCommandBuffer c, Step s) {
        const float W = SHAPEW[shapeId], H = SHAPEH[shapeId]; switch (s.tool) {
        case T_TAPE: craft(c, s, tmin(s.x, s.dx) - s.R, tmin(s.y, s.dy) - s.R, tmax(s.x, s.dx) + s.R, tmax(s.y, s.dy) + s.R); break; case T_FOLD: craft(c, s, 0, 0, W, H); break;
        case T_PRINT: craft(c, s, s.x - PALW / 2 - 1, s.y - PALH / 2 - 1, s.x + PALW / 2 + 1, s.y + PALH / 2 + 1); touchRect(PALX, PALY, PALX + PALW - 1, PALY + PALH - 1); break;
        case T_PEEL: s.R = 9999; craft(c, s, 0, 0, W, H); break; default: { float r = s.R * 1.45f + 2; craft(c, s, s.x - r, s.y - r, s.x + r, s.y + r); } }
    }
    // Shifts whole films of paint about (see warp.comp), one layer after the other. x0..y1: the part of the canvas that moves.
    void warp(VkCommandBuffer c, Push u, float x0, float y0, float x1, float y1, float reach, bool clear) {
        if (!vk.techOn) return; Box b = cells(x0, y0, x1, y1, 0), q = cells(x0 - reach, y0 - reach, x1 + reach, y1 + reach, 0); if (b.w <= 0 || b.h <= 0) return; u.j[0] = b.x; u.j[1] = b.y;
        auto layer = [&](const Renderer::Img& m, int img, int l, int what) { Renderer::sync(c); VkImageCopy r = {}; r.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (u32)l, 1 }; r.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; r.srcOffset = r.dstOffset = { q.x, q.y, 0 }; r.extent = { (u32)q.w, (u32)q.h, 1 }; vkCmdCopyImage(c, m.i, Renderer::GEN, vk.scratch.i, Renderer::GEN, 1, &r); Renderer::sync(c); u.i[1] = l; u.i[2] = img; u.j[2] = clear ? -1 : what; vk.bind(c, vk.pWarp); vk.push(c, u); vkCmdDispatch(c, b.gx(), b.gy(), 1); };
        for (int k = 0; k < 10; k++) if (use >> k & 1) { if (k < 4) layer(vk.canvas, 0, k, k); else if (vk.extraOn && (k < 8 || vk.xLayers > NMORE)) layer(vk.extra, 1, k < 8 ? k - 4 : k, k); } layer(vk.canvas, 0, 4, 100); layer(vk.canvas, 0, 5, 101); Renderer::sync(c); touchRect(x0, y0, x1, y1);
    }
    float dropAt = 0;
    // On the marbling bath brushes and cups let drops fall, and everything pointed stirs
    void float_(VkCommandBuffer c, const Step& s) {
        const float W = SHAPEW[shapeId], H = SHAPEH[shapeId]; Push u = {}; auto drop = [&](float x, float y, float R, bool clear) { float a[4] = { x * g_Z, y * g_Z, R * g_Z, clampv(2.4f / tmax(G.loadF1[2], .02f), 4.0f, 60.0f) }; memcpy(u.a, a, 16); u.i[0] = 0; warp(c, u, 0, 0, W, H, 0, clear); };
        const bool brush = s.tool <= T_KNIFE || s.tool == T_HAIR || s.tool == T_SPONGE || s.tool == T_TUBE || s.tool == T_POUR, clear = s.tool == T_ALCOHOL || s.tool == T_SPRAY;
        if (brush || clear) { dropAt = s.land ? 0 : dropAt - s.travel; if (dropAt > 0) return; dropAt = s.R * 1.7f; drop(s.x, s.y, s.R * (.45f + .7f * s.P), clear); return; }
        if (flies(s.tool)) { if (s.seed % 3) return; auto rnd = [&](int k) { u32 v = (u32)(s.seed * 3 + k) * 2654435761u; v ^= v >> 15; v *= 2246822519u; return (v >> 12 & 0xfff) / 4096.0f; }; float g = rnd(0) * 6.283f, d = sqrtf(rnd(1)) * s.R, z = rnd(2); drop(s.x + cosf(g) * d, s.y + sinf(g) * d, 2.5f + 13 * z * z * z, false); return; }
        if (s.tool == T_STYLUS || s.tool == T_COMB || s.tool == T_FINGER || s.tool == T_NIB || s.tool == T_PENCIL || s.tool == T_SCRAPER || s.tool == T_SQUEEGEE) stir(c, s);
    }
    void stir(VkCommandBuffer c, const Step& s) {
        if (s.land) return; const bool rake = s.tool == T_COMB || s.tool == T_SQUEEGEE; const float R = rake ? s.R : clampv(s.R, 6.0f, 60.0f), sp = rake ? clampv(s.R / 4, 14.0f, 60.0f) : 0, r = R * (rake ? 1.2f : 1.75f) + 4; Push u = {}; float a[4] = { s.x * g_Z, s.y * g_Z, R * g_Z, 0 }, b[4] = { s.dx * s.travel * g_Z, s.dy * s.travel * g_Z, sp * g_Z, s.ang }; memcpy(u.a, a, 16); memcpy(u.b, b, 16); u.i[0] = 1; warp(c, u, s.x - r, s.y - r, s.x + r, s.y + r, s.travel + 2, false);
    }
    int without = 0; // timing test only: 1 leaves out the flow, 2 the drying, 4 the colors
    void tileGroup(VkCommandBuffer c, VkPipeline p, int off, int n, Push u, int y, int z) { if (!n || (without && ((p == vk.pFlow && (without & 1)) || (p == vk.pDry && (without & 2)) || (p == vk.pResolve && (without & 4))))) return; u.i[0] = off; vk.bind(c, p); vk.push(c, u); vkCmdDispatch(c, n, y, z); }
    // big brushes on fine grids cover many cells a step, so fewer of their steps fit in a frame
    int mostSteps() { const float wide = tmax(1.0f, 2 * radius() * g_Z); const int hairy = Hairs::has(tool) ? tmax(bristles[tool], (int)Hairs::USUAL) : (int)Hairs::USUAL; return testing ? Renderer::HSTEPS : clampv((int)(5e7f / (wide * wide)), 16, 220 * Hairs::USUAL / hairy); }
    int strokeId = 0; // 15 bits that tell one stroke from the next, for its furrows
    // Runs up to n of the waiting ops
    int runOps(VkCommandBuffer c, size_t n) {
        size_t k = 0; int steps = 0; const float dry = dryness(); const int most = mostSteps();
        for (; k < n && steps < most; k++) {
            Op& o = ops[k]; Push u = {}; const float R = radius();
            if (o.k == Op::STEP && support == BATH && o.s.region == 0) { float_(c, o.s); steps += 3; continue; }
            if (o.k == Op::STEP && o.s.tool == T_STYLUS) { if (o.s.region == 0) stir(c, o.s); steps += 3; continue; }
            if (o.k == Op::STEP && crafty(o.s.tool)) { const float r = o.s.R + 2; craft(c, o.s, o.s.x - r, o.s.y - r, o.s.x + r, o.s.y + r); steps++; continue; }
            if (o.k == Op::CRAFT) { Renderer::sync(c); if (support != BATH || o.s.region) pressOn(c, o.s); steps += 4; continue; }
            if (o.k == Op::LAY) {
                // The print is lifted now. The paper itself is stretched in the next frame, once the card knows what it is made of.
                u.i[0] = 2; warp(c, u, 0, 0, SHAPEW[shapeId], SHAPEH[shapeId], 0, false); support = o.s.opt; Op n = {}; n.k = Op::INIT; n.f = 1; ops.erase(ops.begin(), ops.begin() + k + 1); ops.insert(ops.begin(), n); return steps;
            }
            if (o.k == Op::STEP) {
                Step& s = o.s; float r = handleEnd() ? R * 2.2f + 4 : s.tool == T_CAN ? s.R * 1.5f + 4 : R + 2; bool hairy = Hairs::has(s.tool); if (hairy) r = tmin(R * 1.35f + 10, BRUSH / 2 / g_Z - 1);
                if (hairy) {
                    hairs.make(s.tool, R, bristles[s.tool], stiff[s.tool], hairMm()); hairs.pose = s.pose; int base = steps * Renderer::HMAX, n = hairs.step({ s.x, s.y }, s.ang, s.P, s.travel, s.land, dry, (HairSeg*)vk.hairB[vk.fr].p + base); if (!n) { steps++; continue; }
                    if (++stamp > 65535) { stamp = 1; Renderer::sync(c); vkCmdFillBuffer(c, vk.hairMap.b, 0, VK_WHOLE_SIZE, 0); Renderer::sync(c); } Push q = {}; q.i[0] = base; q.i[1] = n; q.i[2] = stamp; vk.bind(c, vk.pHair); vk.push(c, q); vkCmdDispatch(c, (n + 31) / 32, 1, 1); Renderer::syncCS(c); u.j[3] = stamp;
                }
                // from here on in cells
                const float cx = s.x * g_Z, cy = s.y * g_Z, rc = r * g_Z; int x0 = (int)floorf(cx - rc), y0 = (int)floorf(cy - rc), n = ((int)(rc * 2) + 2) / 8 + 1; float a[4] = { cx, cy, s.ang, s.P }, b[4] = { s.dx, s.dy, s.tool == T_CAN ? sprayRate(s) * s.full : s.travel, s.speed }; memcpy(u.a, a, 16); memcpy(u.b, b, 16); u.i[0] = (int)floorf(cx); u.i[1] = (int)floorf(cy); u.i[2] = s.region; u.i[3] = kin(s.tool) | (s.lift ? 64 : 0) | (s.land ? 128 : 0) | (s.tool == T_KNIFE || s.tool == T_COMB || s.tool == T_CAN ? s.opt << 8 : 0); if (s.land) strokeId = (int)((u32)s.seed * 2654435761u >> 17); u.i[3] |= strokeId << 16; u.j[0] = x0; u.j[1] = y0; u.j[2] = s.seed; if (s.tool == T_RAG) u.j[3] = s.opt; else if (!hairy) memcpy(&u.j[3], &s.pose.lean, 4);
                vk.bind(c, vk.pStroke); vk.push(c, u); vkCmdDispatch(c, n, n, 1); Renderer::syncCS(c); touchBox(s.x, s.y, r); if (++steps % 6 == 0 && holdsPaint(s.tool)) capillary(c); continue;
            }
            if (o.k == Op::DIP && !dipsNow()) continue; Renderer::sync(c);
            switch (o.k) {
            case Op::WIPE: case Op::DIP: case Op::RINSE: case Op::TURN: {
                u.i[0] = o.k == Op::WIPE ? 0 : o.k == Op::DIP ? 1 : o.k == Op::RINSE ? 2 : 3; u.i[3] = tmin(kin(tool), (int)T_FINGER); u.a[0] = u.a[1] = o.f; if (o.k == Op::DIP) u.i[1] = mixHow; vk.bind(c, vk.pBrush); vk.push(c, u); vkCmdDispatch(c, BRUSH / 8, BRUSH / 8, 1);
                if (o.k == Op::TURN) { Renderer::syncCS(c); u.i[0] = 4; vk.push(c, u); vkCmdDispatch(c, BRUSH / 8, BRUSH / 8, 1); } break; }
            case Op::INIT: { // new paper under the paint of a marbled print; blank canvases are made in frame()
                touchRect(0, 0, SHAPEW[shapeId], SHAPEH[shapeId]); u.i[0] = 1; vk.bind(c, vk.pInit); const int C = Renderer::CH; for (int i = 0; i < (int)vk.ck.size(); i++) if (vk.ck[i].region == 0 && here(i)) { u.j[0] = i % vk.CX * C; u.j[1] = i / vk.CX * C; vk.push(c, u); vkCmdDispatch(c, C / 8, C / 8, 1); } relight(); break; }
            default: break; }
            Renderer::sync(c);
        }
        ops.erase(ops.begin(), ops.begin() + k); return steps;
    }
    void capillary(VkCommandBuffer c) { Push u = {}; u.i[0] = 5; vk.bind(c, vk.pBrush); for (int sd = g_stride(); sd > 0; sd >>= 1) { u.i[1] = seed & 1; u.i[2] = seed >> 1 & 1; u.j[0] = seed + sd * 7; u.j[1] = sd; vk.push(c, u); vkCmdDispatch(c, BRUSH / 8, BRUSH / 8, 1); Renderer::syncCS(c); } }

    // dt: seconds of real time since the last frame. ui may be empty.
    void frame(float dt, const std::vector<UiV>& ui, bool present) {
        tendCloth();
        if (layersFor(dipping() | use) > vk.moreLayers()) moreColors(layersFor(dipping() | use)); special(); vk.waitFrame(); int f = vk.fr; readStats(f); fillGlob(); G.scr[0] = (float)vk.scr.w; G.scr[1] = (float)vk.scr.h; memcpy(vk.ubo[f].p, &G, sizeof G); t += dt; frameNo++; vk.tick++; vk.clock = studio;
        while (!ops.empty() && ops[0].k == Op::INIT && ops[0].f <= 0) { blankRegion(ops[0].s.region); ops.erase(ops.begin()); }
        if (still) { stillFrame(f, dt, ui, present); return; } if (rec.live() && !rec.depth && (tilt != rec.tilt || tiltDir != rec.dir)) noteSet();
        const double before = studio; double sim = dt * timeScale; const bool skips = skip > 0; if (skips) { double s = tmin(skip, tmax(1.0, skipDone * .22)); skip -= s; skipDone += s; sim = s; if (skip < 1e-6) { skip = 0; for (int i = 0; i < NTILE; i++) if (wet[i] && vk.ck[chunkOf(i)].parked) due[chunkOf(i)] = 1; } } else skipDone = 0; studio += sim; dtAcc += (float)sim; if (rec.live()) rec.gap += sim;
        // The last step of a wait is a long one too: were tiles to take turns in it, a wait that follows at once would swallow what is owed to the others
        bool fast = timeScale > 1.5 || skips, slowTurn = frameNo % 16 == 0 || fast; u32* L = (u32*)vk.tileB[f].p; std::vector<int> flow, dryW, dryO, res, ret; std::vector<u8> act(NTILE, 0); const size_t nOps = gather(fast, present || !ui.empty());
        auto put = [&](const std::vector<int>& v, int off) { for (size_t i = 0; i < v.size(); i++) L[off + i] = (u32)(v[i] % TX) | (u32)(v[i] / TX) << 16; };
        // Chunks that came back missed some drying; owed says how much, for tiles a to a + n of ret
        struct Owed { int a, n; double s; }; std::vector<Owed> owed; std::sort(back.begin(), back.end(), [&](int p, int q) { const double x = vk.ck[p].held.since, y = vk.ck[q].held.since; return x != y ? x < y : p < q; }); back.erase(std::unique(back.begin(), back.end()), back.end());
        for (int k : back) { Chunk_& q = vk.ck[k]; if (q.parked) continue; const double s = q.held.since >= 0 ? tmax(0.0, before - q.held.since) : 0; q.held.since = -1; const int a = (int)ret.size(); tilesOf(k, [&](int i) { ret.push_back(i); touch[i] = 1; if (s > 0) { wet[i] = 1; wake[i] = tmax(wake[i], t + .3); } }); if (s <= 0) continue; if (!owed.empty() && owed.back().s == s) owed.back().n += (int)ret.size() - a; else owed.push_back({ a, (int)ret.size() - a, s }); } back.clear();
        prepare(); VkCommandBuffer c = vk.cb[f]; vk.begin(f); Renderer::sync(c); vkCmdFillBuffer(c, vk.stat.b, 0, VK_WHOLE_SIZE, 0); Renderer::sync(c); const bool brushed = nOps > 0;
        if (!ret.empty()) {
            // heights first: how fast paint dries depends on where its edge is
            put(ret, NTILE * 4); Push u = {}; const int G8 = TC / 8; tileGroup(c, vk.pResolve, NTILE * 4, (int)ret.size(), u, G8, G8); Renderer::syncCS(c); int n = 0; for (const Owed& o : owed) for (double left = o.s, done = 0; left > 1e-3;) { const double d = tmin(left, tmax(2.0, done * .3)); left -= d; done += d; u.a[0] = (float)d; u.i[3] = (int)(frameNo * 64 + n++); tileGroup(c, vk.pDry, NTILE * 4 + o.a, o.n, u, G8, G8); Renderer::syncCS(c); }
        }
        runOps(c, nOps); Renderer::sync(c);
        for (int i = 0; i < NTILE; i++) if (wet[i] && here(chunkOf(i)) && (water[i] || wake[i] > t || fast)) { int x = i % TX, y = i / TX; for (int b = tmax(0, y - 1); b <= tmin(TY - 1, y + 1); b++) for (int a = tmax(0, x - 1); a <= tmin(TX - 1, x + 1); a++) { const int k = b * TX + a; act[k] = here(chunkOf(k)); } }
        // Too much wet paint for one frame: tiles take turns. On finer grids drying, and the colors of tiles no tool is touching,
        // are always done for half the tiles at a time. Whoever waited gets the time of all the frames since its last turn.
        if (!testing) budget = clampv(budget * (dt > .021f ? .93 : dt < .0178f ? 1.03 : 1.0), 2e6, budgetTop);
        double busy = 0; for (u8 q : act) busy += q; busy *= (double)TC * TC; turns = testing || fast ? 1 : clampv((int)ceil(busy / budget), 1, 8); const int turns2 = fast ? 1 : tmax(turns, g_Z > 1.2f ? 2 : 1);
        for (int i = 7; i > 0; i--) sims[i] = sims[i - 1]; sims[0] = sim; auto since = [&](int n) { double s = 0; for (int i = 0; i < n; i++) s += sims[i]; return s; };
        int spare = (int)((testing ? 268435456.0 : 24e6) / ((double)TC * TC)); // on a very large sheet a change of light takes a few frames to reach all of it
        for (int i = 0; i < NTILE; i++) {
            const int k = chunkOf(i), id = i % TX + i / TX + (int)(frameNo & 0xffffff); const Chunk_& q = vk.ck[k]; if (q.region < 0) continue; const bool now2 = id % turns2 == 0, on = here(k); if (act[i] && id % turns == 0) flow.push_back(i); if (on && (water[i] || act[i])) { if (now2) dryW.push_back(i); } else if (on && wet[i] && slowTurn) dryO.push_back(i);
            bool r = touch[i] || (on && (((act[i] || water[i]) && now2) || (wet[i] && slowTurn))); if (!r && stale[i] && spare > 0) { r = true; spare--; } touch[i] = 0; if (!r) continue; stale[i] = 0; if (q.parked) due[k] = 1; else res.push_back(i);
        }
        put(flow, 0); put(dryW, NTILE); put(dryO, NTILE * 2); put(res, NTILE * 3);
        // On finer grids every third round is followed by some between ever closer neighbours (see flow.comp). Those short steps would
        // carry a run further than it should go, so a.y shortens all of them to make up for it. It also evens out strides that are not
        // quite one unit long.
        const double flowT = since(turns), dryT = since(turns2); if (fast) for (double& s : sims) s = 0; // nobody waited in a fast frame
        const int G8 = TC / 8, S = g_stride(); int it = fast ? 6 : 4, near_ = 0, turn = 0; for (int q = S; q > 1; q >>= 1) near_ += it / 3; Push u = {}; u.a[0] = (float)tmin(flowT, 30.0) / (it + near_); u.a[1] = it / (it + it / 3 * (1 - 1.0f / S)) * g_Z / S;
        for (int k = 0; k < it && !flow.empty(); k++) for (int sd = S; sd > 0; sd >>= 1) { if (sd < S && k % 3 != 2) continue; u.j[0] = sd; for (int p = 0; p < 4; p++) { int q = (k & 1) ? 3 - p : p; u.i[1] = (q >> 1) ^ (k >> 1 & 1); u.i[2] = q & 1; u.i[3] = (int)(frameNo * 64 + turn++); tileGroup(c, vk.pFlow, 0, (int)flow.size(), u, G8, G8 / 2); Renderer::syncCS(c); } }
        u.i[3] = (int)frameNo; u.a[0] = (float)dryT; tileGroup(c, vk.pDry, NTILE, (int)dryW.size(), u, G8, G8); if (slowTurn) { u.a[0] = dtAcc; tileGroup(c, vk.pDry, NTILE * 2, (int)dryO.size(), u, G8, G8); dtAcc = 0; } Renderer::syncCS(c);
        tileGroup(c, vk.pResolve, NTILE * 3, (int)res.size(), u, G8, G8); if (brushed) { Push b = {}; b.i[0] = 6; b.i[1] = (int)frameNo; vk.bind(c, vk.pBrush); vk.push(c, b); vkCmdDispatch(c, BRUSH / 8, BRUSH / 8, 1); } Renderer::sync(c); vk.shrink(c, res); slot[f].weighed = brushed;
        slot[f].dried = dryW; if (!owed.empty()) slot[f].dried.insert(slot[f].dried.end(), ret.begin(), ret.end()); if (slowTurn) slot[f].dried.insert(slot[f].dried.end(), dryO.begin(), dryO.end()); slot[f].valid = true; VkBufferCopy bc = { 0, 0, vk.stat.size }; vkCmdCopyBuffer(c, vk.stat.b, vk.statR[f].b, 1, &bc);
        if (present || !ui.empty()) { roomPass(c); vk.draw(c, vk.scr, ui, false); } Renderer::sync(c); vk.finish(present);
        // While the program paints by itself, this keeps the window alive in between
        if (pulse && !inPulse) { inPulse = true; struct Out { bool& b; ~Out() { b = false; } } out{ inPulse }; pulse(); }
    }
    // A frame in which no time passes: nothing flows, dries or moves, only the picture is made. What was about to happen waits.
    void stillFrame(int f, float dt, const std::vector<UiV>& ui, bool present) {
        for (double& w : wake) w += dt; std::vector<int> see_, res; inView(see_); if (see_.size() * 4 > vk.roomFor()) see_.clear(); bring(see_, res, true); prepare(); globalsAt(f); u32* L = (u32*)vk.tileB[f].p; int n = 0;
        for (int i = 0; i < NTILE; i++) { const int k = chunkOf(i); if (vk.ck[k].region >= 0 && touch[i] && here(k)) res.push_back(i); } const int spare = (int)(24e6 / ((double)TC * TC)); for (int i = 0; i < NTILE && (int)res.size() < spare; i++) if (stale[i] && !touch[i] && vk.ck[chunkOf(i)].region >= 0 && here(chunkOf(i))) res.push_back(i);
        for (int i : res) { stale[i] = 0; touch[i] = 0; L[n++] = (u32)(i % TX) | (u32)(i / TX) << 16; } if (n) shotDue = true; vk.gone.clear();
        VkCommandBuffer c = vk.cb[f]; vk.begin(f); Renderer::sync(c); Push u = {}; tileGroup(c, vk.pResolve, 0, n, u, TC / 8, TC / 8); Renderer::sync(c); vk.shrink(c, res);
        if (present || !ui.empty()) { roomPass(c); shotPass(c); vk.draw(c, vk.scr, ui, false); } Renderer::sync(c); vk.finish(present);
    }
    // the camera in use, or while comparing the untouched one
    bool bare = false; Shot none; const Shot& cam() const { return bare ? none : shot; }
    void globalsAt(int f) { fillGlob(); G.scr[0] = (float)vk.scr.w; G.scr[1] = (float)vk.scr.h; memcpy(vk.ubo[f].p, &G, sizeof G); }
    // Everything on its way to the canvas lands, and then time stops, or goes on
    void freeze(bool on) { if (on == still) return; if (on) { st.on = false; while (!ops.empty()) frame(1 / 60.0f, {}, false); frame(1 / 60.0f, {}, false); relight(); shotDue = true; } still = on; shotOn = on; if (!on) see = {}; }

    // ---- the room and the camera (scene.h, photo.h) -----------------------------------------------------------------
    // Pictures change their size here, before the frame's commands are written
    void prepare() { if (roomW > 0) vk.target(vk.roomI, 21, roomW, roomH, Renderer::CF); if (!shotOn || see.w <= 0) return; const Camera k(cam(), SHAPEW[shapeId], SHAPEH[shapeId]); const int m = Camera::margin(cam(), k, see.pw); vk.target(vk.shotI, 25, see.w, see.h, Renderer::CF); if (!vk.window(see.w + 2 * m, see.h + 2 * m)) LOG("       no room for the preview"); smallOne(); }
    void smallOne() { const float w = SHAPEW[shapeId], h = SHAPEH[shapeId]; vk.tiny(256, tmax(16, (int)(256 * h / w))); }
    void roomPass(VkCommandBuffer c) {
        if (roomW <= 0) return; const float S = sheetW(); const Looker k = room.look(S, (float)roomW, (float)roomH); Push u = {}; const float v[4][4] = { { k.eye.x, k.eye.y, k.eye.z, S }, { k.ax.x, k.ax.y, k.ax.z, k.tx }, { k.ay.x, k.ay.y, k.ay.z, k.ty }, { k.az.x, k.az.y, k.az.z, (float)roomH } }; memcpy(&u, v, sizeof v); vk.tellHere(); vk.pass(c, vk.pRoom, vk.roomI, u);
    }
    void photoBlock() { const Camera k(cam(), SHAPEW[shapeId], SHAPEH[shapeId]); k.fill(cam(), (float (*)[4])vk.photoB[vk.fr].p); }
    float shotH(float pw) const { return pw * picH() / picW(); }
    void shotPass(VkCommandBuffer c) {
        if (!shotOn || see.w <= 0) return; photoBlock(); if (!shotDue && !memcmp(&made.s, &cam(), sizeof shot) && made.c.same(scene) && !memcmp(&made.v, &see, sizeof see) && made.lamp == lamp) return; made.s = cam(); made.c = scene; made.v = see; made.lamp = lamp; shotDue = false; shotNo++;
        vk.tellHere(); const Camera k(cam(), SHAPEW[shapeId], SHAPEH[shapeId]); if (cam().glow > 0) vk.glowOf(c); vk.develop(c, vk.shotI, see.x0, see.y0, see.pw, shotH(see.pw), Camera::margin(cam(), k, see.pw));
    }
    // The chunks a window of the picture looks at, x0..y1 in pixels of a picture pw wide
    void shotBox(float x0, float y0, float x1, float y1, float pw, std::vector<int>& ks) {
        const float W = SHAPEW[shapeId], H = SHAPEH[shapeId], ph = shotH(pw); const Camera k(cam(), W, H); float a = 1e9f, b = 1e9f, c = -1e9f, d = -1e9f; const int N = 8;
        for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) { v2 q; const float x = clampv((x0 + (x1 - x0) * i / N) / pw, 0.0f, 1.0f), y = clampv((y0 + (y1 - y0) * j / N) / ph, 0.0f, 1.0f); if (!k.toCanvas(x * 2 - 1, y * 2 - 1, q)) continue; a = tmin(a, q.x); b = tmin(b, q.y); c = tmax(c, q.x); d = tmax(d, q.y); }
        const float* w = cam().wear; const float m = 8 / g_Z + (c - a) * .02f + (w[W_DOUBLE] + w[W_GHOST] + w[W_BLEND] + w[W_SMEAR] > 0 ? 50 : 0); if (a > c) return; // some accidents move color over up to a centimeter
 const Box e = cells(a + W / 2 - m, b + H / 2 - m, c + W / 2 + m, d + H / 2 + m, 0); if (e.w <= 0 || e.h <= 0) return; const int C = Renderer::CH; for (int j = e.y / C; j <= (e.y + e.h - 1) / C; j++) for (int i = e.x / C; i <= (e.x + e.w - 1) / C; i++) ks.push_back(j * vk.CX + i);
    }
    // Makes sure these chunks can be looked at from close by. tiles: those whose picture has to be made for that; fresh: only of chunks
    // that were not there yet.
    bool bring(const std::vector<int>& ks, std::vector<int>& tiles, bool fresh) {
        vk.tick++; vk.clock = studio; if (ks.empty()) return true; std::vector<int> there, look, came; for (int k : ks) if (vk.painted(k)) there.push_back(k); const bool all = vk.need(there, came); for (int k : ks) if (!vk.ck[k].parked) look.push_back(k); vk.needLook(look, came);
        std::sort(came.begin(), came.end()); came.erase(std::unique(came.begin(), came.end()), came.end()); back.insert(back.end(), came.begin(), came.end()); for (int k : fresh ? came : look) if (!vk.ck[k].parked) tilesOf(k, [&](int i) { tiles.push_back(i); touch[i] = 0; }); return all;
    }
    // Takes the picture. An untouched camera is the plain export, dot for dot.
    bool capture(const char* path, int per) { try { return canPic(per) && (shot.plain() ? drawPng(path, per) : drawShot(path, per)); } catch (const std::bad_alloc&) { LOG("       out of memory while capturing"); return false; } }
    bool drawShot(const char* path, int per) {
        // pieces and margins are multiples of 64 pixels, so the smaller copies made of each piece fit together without a seam
        bare = false; const int w = picW() * per, h = picH() * per; const Camera k(shot, SHAPEW[shapeId], SHAPEH[shapeId]); const int m = Camera::margin(shot, k, (float)w), T = m > 512 && w <= 32768 ? 2048 : 1024; PicOut out(path, w, h); if (!out.f) return false; shotDue = true; globals(); smallOne(); std::vector<u8> rgb((size_t)w * T * 3), px; bool ok = vk.window(T + 2 * m, T + 2 * m);
        Renderer::Img to = vk.makeImg(T, T, 1, Renderer::CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT); vk.now([&](VkCommandBuffer c) { Renderer::layout(c, to.i, VK_IMAGE_LAYOUT_UNDEFINED, Renderer::GEN); }); photoBlock(); vk.tellHere(); if (shot.glow > 0) vk.now([&](VkCommandBuffer c) { vk.glowOf(c); });
        for (int y0 = 0; y0 < h && ok; y0 += T) {
            const int n1 = tmin(T, h - y0); for (int x0 = 0; x0 < w; x0 += T) {
                globals(); G.scr[2] = 0; memcpy(vk.ubo[vk.fr].p, &G, sizeof G); photoBlock(); std::vector<int> ks, res; shotBox((float)x0 - m, (float)y0 - m, (float)x0 + T + m, (float)y0 + T + m, (float)w, ks); if (!bring(ks, res, false)) { ks.clear(); res.clear(); shotBox((float)x0, (float)y0, (float)x0 + T, (float)y0 + T, (float)w, ks); bring(ks, res, false); } u32* L = (u32*)vk.tileB[vk.fr].p; int n = 0; for (int i : res) L[n++] = (u32)(i % TX) | (u32)(i / TX) << 16; vk.tellHere();
                vk.now([&](VkCommandBuffer c) { if (n) { Push u = {}; vk.bind(c, vk.pResolve); vk.push(c, u); vkCmdDispatch(c, n, TC / 8, TC / 8); Renderer::sync(c); } vk.develop(c, to, (float)x0, (float)y0, (float)w, (float)h, m); }); vk.layerIO(to, 0, px, false, 4);
                const int w1 = tmin(T, w - x0); parFor(n1, [&](int y) { u8* o = &rgb[((size_t)y * w + x0) * 3]; const u8* p = &px[(size_t)y * T * 4]; for (int x = 0; x < w1; x++, o += 3, p += 4) { o[0] = p[0]; o[1] = p[1]; o[2] = p[2]; } });
                if (told && !told(((float)y0 + (float)n1 * (x0 + w1) / w) / h * .9999f)) { ok = false; break; }
            }
            ok = ok && out.rows(rgb.data(), n1);
        }
        vk.freeImg(to); if (ok && told) told(1); return ok && out.done();
    }
    std::function<void()> pulse; bool inPulse = false;
    void readStats(int f) {
        // the first 64 numbers are what the brush holds, then one for each tile
        if (!slot[f].valid) return; const u32* w = (const u32*)vk.statR[f].p, *s = w + STAT0;
        for (int i : slot[f].dried) if (wake[i] < t + 1.4) { wet[i] = (s[i] & 1) != 0; water[i] = (s[i] & 4) != 0; } else if (s[i] & 4) water[i] = true;
        for (int i = 0; i < NTILE; i++) if (s[i] & 2) { int x = i % TX, y = i / TX; for (int b = tmax(0, y - 1); b <= tmin(TY - 1, y + 1); b++) for (int a = tmax(0, x - 1); a <= tmin(TX - 1, x + 1); a++) { int k = b * TX + a; wake[k] = tmax(wake[k], t + .3); if (!wet[k]) wet[k] = true; } }
        if (slot[f].weighed) for (int i = 0; i < NPIG + 5; i++) brushSum[i] = w[i] * .25f; slot[f].valid = false;
    }
    void wakeAll() { for (int i = 0; i < NTILE; i++) wake[i] = t + 4; }
    void relight() { std::fill(stale.begin(), stale.end(), (u8)1); }

    // ---- files -----------------------------------------------------------------------------------------------------
    // The canvas as a picture, never less than one pixel for each cell, however large. It is drawn and written in strips, with the
    // chunks of each brought to the card in turn. A name that ends in .jpg gives a JPEG, any other a PNG. per: 2, 4 or 8 pixels to a
    // cell each way, filled in between the cells as in the close view. No side gets longer than 65535 pixels, which is what a JPEG can
    // hold. told hears how far it is, from 0 to 1, and answers false to break it off.
    std::function<bool(float)> told; bool canPic(int per) const { return per == 1 || (picW() * per <= 65535 && picH() * per <= 65535); }
    int picW() const { return SHAPEW.cells(shapeId, g_B); } int picH() const { return SHAPEH.cells(shapeId, g_B); }
    bool exportPng(const char* path, int per = 1) { try { return canPic(per) && drawPng(path, per); } catch (const std::bad_alloc&) { LOG("       out of memory while exporting: %.0f MB left on the computer, %.0f on the card", Renderer::freeRamMB(), vk.freeCardMB()); return false; } }
    bool drawPng(const char* path, int per) {
        const int C = Renderer::CH, w = picW() * per, h = picH() * per, rows = vk.roomFor() > (size_t)vk.CX * 6 ? 4 : 1, S = rows * C * per; PicOut out(path, w, h); if (!out.f) return false;
        // Each strip is drawn in pieces of up to TW x TH pixels, so enlarged pictures take little memory as well. TH is a multiple of 8.
        // When the card cannot hold the whole painting, a strip may have to be drawn part by part, and then all of its height at once,
        // or the same chunks would come and go for every piece. part: how many chunks wide.
        size_t all = 0; for (int k = 0; k < (int)vk.ck.size(); k++) all += vk.ck[k].region == 0 && vk.painted(k); const bool tight = all * 10 > vk.roomFor() * 8; const int wide = (w + C * per - 1) / (C * per); int part = wide;
        const int TW = per > 1 ? tmin(w, 4096) : w, TH = tmin(per > 1 && !tight ? clampv((96 << 20) / (w * 3), 64, 1024) & ~7 : S, h); std::vector<u8> rgb((size_t)w * TH * 3), px; bool ok = true;
        Renderer::Img m = vk.makeImg(TW, TH, 1, Renderer::CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT); vk.now([&](VkCommandBuffer c) { Renderer::layout(c, m.i, VK_IMAGE_LAYOUT_UNDEFINED, Renderer::GEN); });
        for (int y0 = 0; y0 < h && ok; y0 += S) {
            globals(); G.scr[2] = 0; memcpy(vk.ubo[vk.fr].p, &G, sizeof G); const int r0 = y0 / per / C; int ca = 0, cb = 0; // chunks ca to cb across are ready
            // Brings the chunks of columns a to b. The slope of the paint, shadows and filling in between cells also look at the chunks
            // around them. Only when there is no room for even one with its neighbours, the rough copy has to do, which leaves a faint line.
            auto load = [&](int a) {
                std::vector<int> there, look; int b, more = 1; auto each = [&](auto f) { for (int j = tmax(0, r0 - more); j < tmin(vk.CY, r0 + rows + more); j++) for (int i = tmax(0, a - more); i < tmin(vk.CX, b + more); i++) { const int k = j * vk.CX + i; if (vk.ck[k].region == 0) f(k); } };
                for (;;) { vk.tick++; b = tmin(wide, a + part); there.clear(); each([&](int k) { if (vk.painted(k)) there.push_back(k); }); if (vk.need(there, back) || !more) break; if (part > 1) part = (part + 1) / 2; else more = 0; }
                each([&](int k) { if (!vk.ck[k].parked) look.push_back(k); }); vk.needLook(look, back); u32* L = (u32*)vk.tileB[vk.fr].p; int n = 0; for (int k : look) tilesOf(k, [&](int i) { L[n++] = (u32)(i % TX) | (u32)(i / TX) << 16; });
                vk.now([&](VkCommandBuffer c) { Push u = {}; if (n) { vk.bind(c, vk.pResolve); vk.push(c, u); vkCmdDispatch(c, n, TC / 8, TC / 8); } Renderer::sync(c); }); ca = a; cb = b;
            };
            for (int y1 = y0; y1 < tmin(h, y0 + S) && ok; y1 += TH) {
                const int n1 = tmin(TH, tmin(h, y0 + S) - y1); for (int x0 = 0, w1 = 0; x0 < w; x0 += w1) {
                    const int at = x0 / (C * per); if (at < ca || at >= cb) load(at); w1 = tmin(tmin(TW, w - x0), cb * C * per - x0);
                    vk.now([&](VkCommandBuffer c) { vk.draw(c, m, {}, true, x0, y1, per); Renderer::sync(c); }); vk.layerIO(m, 0, px, false, 4);
                    parFor(n1, [&](int y) { u8* o = &rgb[((size_t)y * w + x0) * 3]; const u8* p = &px[(size_t)y * TW * 4]; for (int x = 0; x < w1; x++, o += 3, p += 4) { o[0] = p[0]; o[1] = p[1]; o[2] = p[2]; } });
                }
                ok = out.rows(rgb.data(), n1) && (!told || told((float)(y1 + n1) / h));
            }
        }
        vk.freeImg(m); return ok && out.done();
    }
    struct Head { char tag[8]; int ver, w, h, layers, support, shape, type; float tilt; double studio; };
    // When the computer runs out of memory halfway, saving leaves the old file as it was, and opening the painting on the easel
    bool save(const char* path) { try { return write(path); } catch (const std::bad_alloc&) { LOG("       out of memory while saving"); DeleteFileA((std::string(path) + ".tmp").c_str()); return false; } }
    bool open(const char* path) { try { return load_(path); } catch (const std::bad_alloc&) { LOG("       out of memory while opening"); return false; } }
    bool write(const char* path) {
        // Since version 6 only the painted chunks are in the file. For each: where it is, which layers hold anything (a bit each), until
        // when it has dried, and those layers, split into their 8 byte planes, which pack better.
        // Versions 1 to 5 had whole layers of canvas and palette. (1 packed all 8 bytes as one, 3 added the size of the cells as cells
        // per unit, 4 had 8 more layers, 5 has them all and says up front which are in use.)
        globals(); const int inUse[2] = { use, vk.techOn }; Head h = { "GGCANV", 6, g_L.w, g_L.h, NALL, support, shapeId, type, tilt, studio }; std::string tmp = std::string(path) + ".tmp"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false; struct Shut { FILE*& f; ~Shut() { if (f) fclose(f); } } shut{ f }; fwrite(&h, sizeof h, 1, f); fwrite(inUse, 4, 2, f); fwrite(&g_L, sizeof g_L, 1, f);
        std::vector<int> all; for (int k = 0; k < (int)vk.ck.size(); k++) if (vk.ck[k].region >= 0 && vk.painted(k)) all.push_back(k); const size_t batch = 64;
        for (size_t a = 0; a < all.size(); a += batch) {
            const std::vector<int> ks(all.begin() + a, all.begin() + tmin(all.size(), a + batch)); std::vector<int> card; vk.clock = studio; for (int k : ks) if (!vk.ck[k].parked) card.push_back(k); std::vector<Renderer::Held> got; vk.pull(card, got); std::vector<const Renderer::Held*> hs; for (size_t i = 0, j = 0; i < ks.size(); i++) hs.push_back(vk.ck[ks[i]].parked ? &vk.ck[ks[i]].held : &got[j++]);
            std::vector<std::vector<u8>> z(ks.size() * 8); parFor((int)z.size(), [&](int q) { const Renderer::Held& e = *hs[q / 8]; const size_t n = e.z.size() / 8; if (!n) return; std::vector<u8> pl(n); for (size_t i = 0; i < n; i++) pl[i] = e.z[i * 8 + (q & 7)]; z[q] = pack(pl.data(), n); });
            for (size_t i = 0; i < ks.size(); i++) { if (!hs[i]->mask) continue; const u32 at = (u32)ks[i]; fwrite(&at, 4, 1, f); fwrite(&hs[i]->mask, 8, 1, f); fwrite(&hs[i]->since, 8, 1, f); for (int k = 0; k < 8; k++) { const std::vector<u8>& q = z[i * 8 + k]; u32 sz = (u32)q.size(); fwrite(&sz, 4, 1, f); fwrite(q.data(), 1, sz, f); } }
        }
        // the lights come after the end, where versions that do not know them stop reading
        const u32 end = ~0u, lights[2] = { 0x4e454353, sizeof(Scene) }; fwrite(&end, 4, 1, f); fwrite(lights, 4, 2, f); fwrite(&scene, sizeof scene, 1, f); if (rec.on) writeRec(f); { const u32 last[2] = { sizeof(Stretcher), BARTAG }; fwrite(&bars, sizeof bars, 1, f); fwrite(last, 4, 2, f); } bool ok = !ferror(f); ok = fclose(f) == 0 && ok; f = 0; if (ok) ok = MoveFileExA(tmp.c_str(), path, MOVEFILE_REPLACE_EXISTING) != 0; if (!ok) DeleteFileA(tmp.c_str()); else modified = false; return ok;
    }
    // After the lights: how it was painted. The palette it started with, if there was any paint on it, looks like a small file of its own.
    static const u32 RECTAG = 0x43455247, BARTAG = 0x53524142; // the last thing in the file is the stretcher, found from the end; older files have none
    void readBars(FILE* f) { u32 last[2] = {}; Stretcher s; const long n = (long)sizeof s; if (!_fseeki64(f, -8, SEEK_END) && fread(last, 4, 2, f) == 2 && last[1] == BARTAG && last[0] == sizeof s && !_fseeki64(f, -8 - n, SEEK_END) && fread(&s, sizeof s, 1, f) == 1) { s.tidy(); bars = s; } }
    void writeRec(FILE* f) {
        const std::vector<u8> all = rec.whole(), z = pack(all.data(), all.size()); const u32 h[7] = { RECTAG, 1, (u32)rec.support, (u32)rec.shape, !recStart.h.empty(), (u32)all.size(), (u32)z.size() }; fwrite(h, 4, 7, f); fwrite(z.data(), 1, z.size(), f); if (recStart.h.empty()) return;
        fwrite(&recStart.L, sizeof(Lay), 1, f); for (u32 k = 0; k < recStart.h.size(); k++) { const Renderer::Held& e = recStart.h[k]; if (!e.mask) continue; fwrite(&k, 4, 1, f); fwrite(&e.mask, 8, 1, f); fwrite(&e.since, 8, 1, f); const size_t n = e.z.size() / 8; std::vector<u8> pl(n); for (int q = 0; q < 8; q++) { for (size_t i = 0; i < n; i++) pl[i] = e.z[i * 8 + q]; const std::vector<u8> p = pack(pl.data(), n); const u32 sz = (u32)p.size(); fwrite(&sz, 4, 1, f); fwrite(p.data(), 1, sz, f); } } const u32 end = ~0u; fwrite(&end, 4, 1, f);
    }
    // A painting without a recording, or with a damaged one, opens all the same
    bool readRec(FILE* f, const Head& h, Rec& r, Sheet& s) {
        u32 t[7]; if (fread(t, 4, 7, f) != 7 || t[0] != RECTAG || t[1] != 1 || t[2] >= (u32)NSUPPORT || t[3] >= 3 || (int)t[3] != h.shape || t[5] > 1u << 30 || t[6] > t[5] + t[5] / 8 + 64) return false; std::vector<u8> z(t[6]); if (fread(z.data(), 1, z.size(), f) != z.size()) return false;
        r.start((int)t[2], (int)t[3]); r.log.resize(t[5]); if (!unpack(z, r.log.data(), r.log.size()) || !r.check()) return false; if (t[4]) { Head q = h; q.studio = 0; if (!readChunks(f, q, s)) return false; } return true;
    }
    // Version 7, for a painting that has dried through and will not be worked into: only its surface, on cells of mm (see finish.h).
    // It opens like any other and can be painted over, but the coats under the surface are gone.
    bool finish(const char* path, float mm) {
        Sheet s; sheetOf(s, false); const int C = Renderer::CH; const size_t U = Renderer::UNIT; const u64 SKIN3 = 7ull << 11;
        parFor((int)s.h.size(), [&](int k) { Renderer::Held& e = s.h[k]; Renderer::Held n; n.since = e.since; if (e.mask & SKIN3) { n.mask = SKIN3; n.z.assign(U * 3, 0); for (int l = 0; l < 3; l++) if (const u8* p = e.layer(11 + l)) memcpy(&n.z[l * U], p, U); } e = std::move(n); });
        const float z = .2f / mm; const Lay to = fabsf(z / g_Z - 1) < .02f ? g_L : vk.layFor(z, vk.blockFor(z)); if (!to.B) return false; if (memcmp(&to, &s.L, sizeof to)) { Sheet o; o.L = to; o.h.resize((size_t)o.cx() * o.cy()); parFor((int)o.h.size(), [&](int k) { recast(s, to, shapeId, k, o.h[k]); }); s = std::move(o); }
        const Cells R = place(to, 0, shapeId); std::vector<short> px((size_t)R.w * R.h * fin::NCH, 0); parFor(R.h, [&](int y) { for (int x = 0; x < R.w; x++) { const Renderer::Held& e = s.h[(size_t)(y / C) * s.cx() + x / C]; for (int l = 0; l < 3; l++) if (const u8* q = e.layer(11 + l)) { const u16* v = (const u16*)q + ((size_t)(y % C) * C + x % C) * 4; for (int k = 0; k < 4; k++) px[((size_t)y * R.w + x) * fin::NCH + l * 4 + k] = fin::keep(l * 4 + k, halfToFloat(v[k])); } } });
        const int n = (R.h + fin::ROWS - 1) / fin::ROWS; std::vector<std::vector<u8>> z_(n); parFor(n, [&](int i) { fin::Coder c; fin::walk(c, &px[(size_t)i * fin::ROWS * R.w * fin::NCH], R.w, tmin((int)fin::ROWS, R.h - i * fin::ROWS)); c.end(); z_[i] = std::move(c.out); });
        const Head h = { "GGCANV", 7, to.w, to.h, NALL, support, shapeId, type, 0, studio }; const int inUse[2] = { 15, 0 }; FILE* f = fopen(path, "wb"); if (!f) return false; fwrite(&h, sizeof h, 1, f); fwrite(inUse, 4, 2, f); fwrite(&to, sizeof to, 1, f);
        // a small picture for the gallery page
        Thumb t; t.h = 72; t.w = 72 * R.w / R.h; t.c.resize(t.w * t.h); for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) { float sum[3] = {}; int m = 0; for (int j = R.h * y / t.h; j < R.h * (y + 1) / t.h; j += 3) for (int i = R.w * x / t.w; i < R.w * (x + 1) / t.w; i += 3, m++) for (int b = 0; b < 8; b++) { const float v = fin::back(4 + b, px[((size_t)j * R.w + i) * fin::NCH + 4 + b]); for (int k = 0; k < 3; k++) sum[k] += g_WD65[k][b] * v; } t.c[y * t.w + x] = packRGB({ sum[0] / m, sum[1] / m, sum[2] / m }); }
        fwrite(&t.w, 4, 2, f); fwrite(t.c.data(), 4, t.c.size(), f); for (auto& q : z_) { const u32 sz = (u32)q.size(); fwrite(&sz, 4, 1, f); fwrite(q.data(), 1, sz, f); } if (rec.on) writeRec(f); const bool ok = !ferror(f); return fclose(f) == 0 && ok;
    }
    struct Thumb { int w = 0, h = 0; std::vector<u32> c; };
    static bool readThumb(FILE* f, Thumb& t) { if (fread(&t.w, 4, 2, f) != 2 || t.w < 1 || t.h < 1 || t.w > 256 || t.h > 256) { t = {}; return false; } t.c.resize((size_t)t.w * t.h); return fread(t.c.data(), 4, t.c.size(), f) == t.c.size(); }
    static bool thumbOf(const char* path, Thumb& t) { FILE* f = fopen(path, "rb"); if (!f) return false; Head h; const bool ok = fread(&h, sizeof h, 1, f) == 1 && !memcmp(h.tag, "GGCANV", 7) && h.ver == 7 && !fseek(f, 8 + (long)sizeof(Lay), SEEK_CUR) && readThumb(f, t); fclose(f); return ok; }
    static bool layOk(const Lay& l) { const int C = Renderer::CH; return l.z > .3f && l.z < 25 && l.B >= 8 && l.P >= 8 && l.B <= 4096 && l.P <= 4096 && l.px >= 0 && l.py >= 0 && l.w <= 32768 && l.h <= 32768 && l.w % C == 0 && l.h % C == 0 && l.w >= 24 * l.B && l.h >= 18 * l.B && l.px + 8 * l.P <= l.w && l.py + 10 * l.P <= l.h; }
    bool readFinished(FILE* f, const Head& h, Sheet& s) {
        Thumb t; if (fread(&s.L, sizeof s.L, 1, f) != 1 || !layOk(s.L) || !readThumb(f, t)) return false; const int C = Renderer::CH; const size_t U = Renderer::UNIT; const Cells R = place(s.L, 0, h.shape); const int n = (R.h + fin::ROWS - 1) / fin::ROWS; std::vector<std::vector<u8>> z(n); for (auto& q : z) { u32 sz; if (fread(&sz, 4, 1, f) != 1 || sz > 64u << 20) return false; q.resize(sz); if (fread(q.data(), 1, sz, f) != sz) return false; }
        std::vector<short> px((size_t)R.w * R.h * fin::NCH, 0); std::atomic<bool> good(true); parFor(n, [&](int i) { fin::Coder c(z[i].data(), z[i].size()); fin::walk(c, &px[(size_t)i * fin::ROWS * R.w * fin::NCH], R.w, tmin((int)fin::ROWS, R.h - i * fin::ROWS)); if (c.ranOut()) good = false; }); if (!good) return false;
        s.h.resize((size_t)s.cx() * s.cy()); parFor((int)s.h.size(), [&](int k) { const int x0 = k % s.cx() * C, y0 = k / s.cx() * C, w = tmin(C, R.w - x0), m = tmin(C, R.h - y0); if (w <= 0 || m <= 0) return; Renderer::Held& e = s.h[k]; e.mask = 7ull << 11; e.since = h.studio; e.z.assign(U * 3, 0); u16* o = (u16*)e.z.data(); for (int y = 0; y < m; y++) for (int x = 0; x < w; x++) { const short* p = &px[((size_t)(y0 + y) * R.w + x0 + x) * fin::NCH]; for (int q = 0; q < fin::NCH; q++) o[((size_t)(q / 4) * C * C + (size_t)y * C + x) * 4 + q % 4] = floatToHalf(fin::back(q, p[q])); } }); return true;
    }
    // Everything is read and checked before the painting on the easel is touched.
    bool load_(const char* path) {
        FILE* f = fopen(path, "rb"); if (!f) return false; struct Shut { FILE* f; ~Shut() { fclose(f); } } shut{ f }; Head h; bool ok = fread(&h, sizeof h, 1, f) == 1 && !memcmp(h.tag, "GGCANV", 7) && h.ver >= 1 && h.ver <= 7 && h.support >= 0 && h.support < NSUPPORT && h.shape >= 0 && h.shape < 3 && h.type >= 0 && h.type < NTYPE; if (!ok) return false;
        int had[2] = { h.ver == 4 ? 255 : 15, 0 }; auto inUse = [&]() { return fread(had, 4, 2, f) == 2 && had[0] >= 0 && had[0] < USE_TECH * 2 && had[1] >= 0 && had[1] <= 2; }; Sheet s; if (h.ver >= 6 ? !inUse() || !(h.ver == 7 ? readFinished(f, h, s) : readChunks(f, h, s)) : !readLayers(f, h, inUse, s)) return false; Rec was; Sheet start; Rec::Hush hush(rec);
        if (h.ver == 6) { u32 lights[2] = {}; Scene c; if (fread(lights, 4, 2, f) == 2 && lights[0] == 0x4e454353 && lights[1] == sizeof c && fread(&c, sizeof c, 1, f) == 1) { c.tidy(); scene = c; Rec r; Sheet q; if (readRec(f, h, r, q)) { was = std::move(r); start = std::move(q); } } readBars(f); }
        if (h.ver == 7) { Rec r; Sheet q; if (readRec(f, h, r, q)) { was = std::move(r); start = std::move(q); } }
        const Lay L = s.L; u64 any = 0; for (auto& e : s.h) any |= e.mask;
        // A sheet of the same size goes on the grid in use. Otherwise the grid is changed to the painting's own, or as near as the card can go.
        const float sheet = L.B / L.z; float size_ = sheet / 64; for (float q : SHEETS) if (fabsf(size_ / q - 1) < .05f) size_ = q; shapeId = h.shape; if (fabsf(sheet / (g_B / g_Z) - 1) > .04f) { vk.sheetS = size_; const int b = tmin(L.B, vk.blockFor(L.z)); setGrid(L.z * b / L.B, b, false); }
        const int more = layersFor(had[0]); if (more || had[1] > 1) while ((more && !vk.addExtra(more)) || (had[1] > 1 && !vk.addTech(2))) { int b = g_B - (g_B > 64 ? 32 : 8); if (b < 24) fatal("Not enough graphics memory for this painting"); setGrid(L.z * b / L.B, b, false); }
        if (had[1] == 1 && !vk.techOn && vk.roomy()) vk.addTech(1); st.on = false; ops.clear(); newCanvas(h.support, h.shape); if (had[1] > 1) vk.addTech(2); ops.clear(); blankRegion(0); blankRegion(1); use = h.ver >= 5 ? had[0] & 1023 : 0; for (int l = 0; l < NALL; l++) if (any >> l & 1) for (int k = 0; k < 10; k++) if (Renderer::idle(l, ~(1 << k))) use |= 1 << k;
        type = h.type; thin = TYPE[type].thin; med = 0; tilt = h.tilt; raised = setByHand = false; studio = h.studio; adopt(s);
        // from here on it is recorded further, if it was from the start
        was.off = rec.off; rec = std::move(was); recStart = std::move(start); if (!rec.on) rec.log.clear(); struct Loud { Rec& r; ~Loud() { r.off++; } } loud{ rec }; rec.off--; reload(true); return true;
    }
    // Version 6: chunk by chunk
    bool readChunks(FILE* f, const Head& h, Sheet& s) {
        if (fread(&s.L, sizeof s.L, 1, f) != 1 || !layOk(s.L)) return false;
        s.h.resize((size_t)s.cx() * s.cy()); struct Packed { u32 at; std::vector<u8> z[8]; }; std::vector<Packed> ps; std::atomic<bool> good(true);
        // so much at a time that all processor cores have something to unpack
        auto unpackAll = [&]() { parFor((int)ps.size(), [&](int i) { Renderer::Held& e = s.h[ps[i].at]; const size_t n = e.z.size() / 8; std::vector<u8> pl(n); for (int k = 0; k < 8; k++) { if (!unpack(ps[i].z[k], pl.data(), n)) { good = false; return; } for (size_t j = 0; j < n; j++) e.z[j * 8 + k] = pl[j]; } }); ps.clear(); return (bool)good; };
        for (;;) {
            u32 at; if (fread(&at, 4, 1, f) != 1) return false; if (at == ~0u) break; if (at >= s.h.size() || s.h[at].mask) return false; Renderer::Held& e = s.h[at]; if (fread(&e.mask, 8, 1, f) != 1 || fread(&e.since, 8, 1, f) != 1 || !e.mask || e.mask >> NALL) return false; if (!(e.since >= 0 && e.since <= h.studio)) e.since = h.studio;
            size_t n = 0; for (u64 m = e.mask; m; m &= m - 1) n++; e.z.resize(n * Renderer::UNIT); const size_t M = e.z.size() / 8; ps.push_back({}); ps.back().at = at; for (auto& q : ps.back().z) { u32 sz; if (fread(&sz, 4, 1, f) != 1 || sz > M + M / 8 + 64) return false; q.resize(sz); if (fread(q.data(), 1, sz, f) != sz) return false; } if (ps.size() == 256 && !unpackAll()) return false;
        }
        return unpackAll();
    }
    // Versions 1 to 5: whole layers, with the palette beside the canvas. Chunks that hold nothing but bare support are left out.
    template <class F> bool readLayers(FILE* f, const Head& h, F inUse, Sheet& s) {
        bool ok = h.w >= BLKX * 16 && h.w <= BLKX * 512 && h.w % BLKX == 0 && h.h == h.w / BLKX * BLKY && h.layers == (h.ver == 5 ? FUND : h.ver == 4 ? NLAYER + NMORE : NLAYER); float fz = ok ? (float)h.w / UW : 1; if (ok && h.ver >= 3) ok = fread(&fz, 4, 1, f) == 1 && fz > .3f && fz < 25; if (ok && h.ver == 5) ok = inUse(); if (!ok) return false;
        const int b = h.w / BLKX, C = Renderer::CH, parts_ = h.ver >= 2 ? 8 : 1; s.L = { fz, b, b, 24 * b, 0, h.w, h.h }; const int cx = s.cx(), cy = s.cy(); s.h.resize((size_t)cx * cy); const size_t N = (size_t)h.w * h.h, M = N * 8 / parts_, U = Renderer::UNIT; std::vector<u8> px(N * 8);
        for (int l = 0; l < h.layers; l++) {
            std::vector<u8> z[8]; for (int k = 0; k < parts_; k++) { u32 sz; if (fread(&sz, 4, 1, f) != 1 || sz >= M + M / 8 + 64) return false; z[k].resize(sz); if (fread(z[k].data(), 1, sz, f) != sz) return false; }
            std::atomic<bool> good(true); parFor(parts_, [&](int q) { std::vector<u8> pl(M); if (!unpack(z[q], pl.data(), M)) { good = false; return; } const int n = parts_ == 8 ? 1 : 8; for (int k = 0; k < n; k++) for (size_t j = 0; j < N; j++) px[j * 8 + q + k] = pl[k * N + j]; }); if (!good) return false;
            parFor(cx * cy, [&](int k) { const int x0 = k % cx * C, y0 = k / cx * C, w = tmin(C, h.w - x0), n = tmin(C, h.h - y0); std::vector<u8> u(U, 0); for (int y = 0; y < n; y++) memcpy(&u[(size_t)y * C * 8], &px[((size_t)(y0 + y) * h.w + x0) * 8], (size_t)w * 8); if (Renderer::zero(u.data())) return; Renderer::Held& e = s.h[k]; e.mask |= 1ull << l; e.z.insert(e.z.end(), u.begin(), u.end()); e.since = h.studio; });
        }
        parFor(cx * cy, [&](int k) { if (isBare(s.h[k])) s.h[k] = {}; }); return true;
    }
};
