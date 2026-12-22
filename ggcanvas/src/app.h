// app.h - the studio: what is on the brush, how a stroke is walked, how time passes, undo, saving.
#pragma once
#include "hairs.h"
#include "render.h"

// opt: which kind of the tool; one: the only pigment it lays down, or -1 for the mix; R: its radius in units; full: ink left on a nib
struct Step { float x, y, ang, P, travel, dx, dy, speed; int region, tool, seed; bool land; Pose pose; int opt, one; float R, full; };
struct Op { enum K { WIPE, DIP, RINSE, INIT, SNAP, UNDO, REDO, STEP, TURN, CRAFT, LAY } k; Step s; float f; };
// Canvas and palette in units: a number of blocks, whose size depends on the grid (see base.h)
struct Blocks { float k[3]; float units(int i, float z, int b) const { return k[i] * b / z; } int cells(int i, int b) const { return (int)(k[i] * b + .5f); } float operator[](int i) const { return units(i, g_Z, g_B); } };
static const Blocks SHAPEW = { { 24, 18, 13.5f } }, SHAPEH = { { 18, 18, 18 } }, PALETTE_ = { { 24, 8, 10 } }; static const char* SHAPENAME[3] = { "Landscape", "Square", "Portrait" };
#define PALX (PALETTE_[0])
#define PALW (PALETTE_[1])
#define PALH (PALETTE_[2])
// the cell sizes on offer, in millimeters
static const float CELLMM[] = { .5f, .4f, .3f, .2f, .15f, .1f, .075f, .05f, .04f, .03f, .02f, .015f, .01f }; static const int NCELLMM = 13;

struct App {
    Renderer vk; Glob G = {};
    // materials in hand
    int type = OIL, tool = T_FLAT, support = 0, shapeId = 0, lamp = 0; float parts[NPIG] = {}; float thin = 0, med = 0, load = .7f, press = .55f, size[NTOOL]; bool redip = true, follow = true, dampView = false;
    float tilt = 0, tiltDir = 90, lightAng = 225, lightHt = 42; // tiltDir: which way is down, 90 is toward you, 0 to the right
    int opt[NTOOL] = {}; float ink = 1; int poured = 0;
    // A straightedge on the canvas. Strokes that start near it slide along it.
    bool ruler = false; v2 rulA = { 200, 600 }, rulB = { 1300, 600 }, rulD = {}, rulO = {}; bool ruled = false;
    v2 guide(v2 c) const { if (!ruled) return c; v2 e = c - rulO; return rulO + rulD * (e.x * rulD.x + e.y * rulD.y); }
    // What a pen says about how it is held: lean in x and y from -1 to 1, and its twist in radians, or -1 when it cannot tell
    v2 penTilt = {}; float penTwist = -1;
    // time
    double studio = 0, timeScale = 1, skip = 0, skipDone = 0; u32 frameNo = 0; float dtAcc = 0; double sims[8] = {};
    // tiles that need work
    double t = 0; std::vector<double> wake; std::vector<u8> wet, water, touch; bool all = true;
    // How many cells may be moved in one frame. When more are wet, tiles take turns, each making up for the time it missed.
    // This follows what the graphics card can do: down when frames come late, up when there is time to spare.
    double budget = 12e6; int turns = 1; int use = 0; // use: groups of 4 pigments seen so far, a bit each
    struct Slot { std::vector<int> dried; bool valid = false, weighed = false; } slot[2];
    std::vector<Op> ops; std::vector<int> hist, snapUse, snapSup; int histPos = 0; std::vector<int> freeSnaps; bool modified = false;
    // brush
    float brushSum[NPIG + 5] = {}; float angle = 0, contentAng = 0; int seed = 1;
    struct { bool on = false; int region = 0; v2 last, prev, mid; float dist = 0, P = 0, left = 0, hold = 0; bool moved = false, land = false; v2 dir = {}; float turn = 0, roll = 0, phase = 0, spd = 0; } st; Hairs hairs; int stamp = 0;
    // Who holds the brush. 0: a script, even pressure. 1: a mouse, which has no pressure of its own, so the arm supplies it:
    // it settles down, eases off when quick and lifts away at the end. 2: a pen, which brings its own pressure.
    int hand = 0;
    // 0: dripping full, 1: nothing on the hairs
    float dryness() { float tot = 0; for (float q : brushSum) tot += q; const Tool& T = TOOL[tool]; float area = 3.14159f * radius() * radius() * (T.aspect < 1 ? T.aspect * 1.8f : 1.2f); return clampv(1 - tot / (area * (T.tip + T.belly) * .55f + 1), 0.0f, 1.0f); }
    bool testing = false, noUndo = false;

    int regionAt(v2 c) { if (c.x >= 0 && c.y >= 0 && c.x < SHAPEW[shapeId] && c.y < SHAPEH[shapeId]) return 0; if (c.x >= PALX && c.y >= 0 && c.x < PALX + PALW && c.y < PALH) return 1; return -1; }
    // Finer grids can draw finer brushes, but the patch of cells that stands for the brush has its limits.
    static float nudge() { return tmin(1.0f, 2 / g_Z); } // on fine grids, small distances count too
    static float mmMin() { return g_Z > 3.5f ? .3f : 1.0f; }
    static float mmMax() { float half = BRUSH / 2 / g_Z; return half > 125 ? 49.0f : floorf((half - 4) / 1.15f * .4f * 2) / 2; }
    float radius() { return clampv(size[tool] * 2.5f, 2.0f * (g_Z > 3.5f ? .375f : 1.0f), tmin(124.0f, mmMax() * 2.5f + .01f)); }

    // ---- the second 16 pigments ------------------------------------------------------------------------------------
    bool noRoom = false; // a color was refused; the interface says so
    int dipping() const { int m = 0; for (int i = 0; i < NPIG; i++) if (parts[i] > 0) m |= 1 << (i >> 2); return m; }
    static int layersFor(int m) { return m >> 8 & 3 ? NMOST : m >> 4 & 15 ? NMORE : 0; }
    // The first time one of them is picked, the painting gets its second image. Older steps of undo stay valid, as far as they fit.
    void moreColors(int layers) {
        if (vk.addExtra(layers)) { trimSnaps(); return; } noRoom = true; const bool some = vk.extraOn; use &= (some ? 255 : 15) | USE_TECH; float left = 0; for (int i = some ? 32 : NBASE; i < NPIG; i++) parts[i] = 0; for (float p : parts) left += p; if (left <= 0) parts[10] = 1;
    }
    // The special tools, metals, glowing paint and the marbling bath need the technique image. If there is no room, they do nothing.
    void special() {
        if (vk.techOn > 1) return; bool want = support == BATH || (use | dipping()) >> 8 & 3; for (const Op& o : ops) want = want || ((o.k == Op::STEP || o.k == Op::CRAFT) && crafty(o.s.tool)); if (!want) return;
        if (vk.addTech(2)) { trimSnaps(); all = true; return; }
        noRoom = true; ops.erase(std::remove_if(ops.begin(), ops.end(), [](const Op& o) { return (o.k == Op::STEP || o.k == Op::CRAFT) && crafty(o.s.tool); }), ops.end()); for (int i = 32; i < NPIG; i++) parts[i] = 0; use &= 255 | USE_TECH; if (!dipping()) parts[10] = 1; if (support == BATH) { support = 0; Op o = {}; o.k = Op::INIT; ops.push_back(o); }
    }
    void trimSnaps() {
        const int most = tmax(1, vk.maxSnaps); while ((int)hist.size() > most) { if (histPos) { hist.erase(hist.begin()); histPos--; } else hist.pop_back(); } if ((int)vk.snaps.size() <= most) return;
        VKC(vkDeviceWaitIdle(vk.dev)); std::vector<Renderer::Img> s, x, q; std::vector<int> u, v; for (int& h : hist) { s.push_back(vk.snaps[h]); x.push_back(vk.snapsX[h]); q.push_back(vk.snapsT[h]); u.push_back(snapUse[h]); v.push_back(snapSup[h]); vk.snaps[h] = vk.snapsX[h] = vk.snapsT[h] = {}; h = (int)s.size() - 1; }
        for (auto* l : { &vk.snaps, &vk.snapsX, &vk.snapsT }) for (auto& m : *l) vk.freeImg(m); vk.snaps = s; vk.snapsX = x; vk.snapsT = q; snapUse = u; snapSup = v; freeSnaps.clear();
    }

    // ---- the grid --------------------------------------------------------------------------------------------------
    void tilesReset() { wake.assign(NTILE, 0); wet.assign(NTILE, 0); water.assign(NTILE, 0); touch.assign(NTILE, 0); slot[0].valid = slot[1].valid = false; all = true; }
    void forget() { hist.clear(); histPos = 0; freeSnaps.clear(); for (size_t i = 0; i < vk.snaps.size(); i++) freeSnaps.push_back((int)i); }
    // Would the painting on the easel still have the same size in millimeters?
    bool sameSheet(float z) { float f = vk.blockFor(z) / z, g = g_B / g_Z; return fabsf(f / g - 1) < .04f; }
    // Changes the size of the cells. keep: the painting moves over to the new grid; otherwise the easel gets a blank canvas.
    // False if the card had no room for it after all; a painting that was to be kept is then back on its old grid.
    bool setGrid(float z, int block, bool keep) {
        st.on = false; if (keep) while (!ops.empty()) frame(1 / 60.0f, {}, false);
        vkDeviceWaitIdle(vk.dev); const int b0 = g_B; const float z0 = g_Z; bool made = true; std::vector<std::vector<u8>> ls(NALL); const bool mod = modified; const double clock = studio; const float easel = tilt;
        // whichever of the two versions is smaller is the one that waits in memory
        if (!keep) use = 0; else for (int l = 0; l < NALL; l++) if (!Renderer::idle(l, use)) { vk.paintIO(l, ls[l], false); if (block < b0) regrid(ls[l], b0, block, shapeId); }
        const int more = layersFor(use), lev = keep ? vk.techOn : 0; auto room = [&]() { return (!more || vk.addExtra(more)) && (lev < 2 || vk.addTech(2)); };
        vk.makeGrid(z, block); if (g_B != block || !room()) { made = false; if (keep) { block = b0; vk.makeGrid(z0, b0); if (g_B != b0 || !room()) fatal("The graphics card ran out of memory"); } }
        // the memory of older coats is a luxury, and the first thing to go
        if (vk.techOn < 2 && (!vk.roomy() || !vk.addTech(1))) { use &= ~USE_TECH; for (int l = FTECH; l < NALL; l++) ls[l] = {}; } const int techIs = vk.techOn; hairs.tool = -1; memset(brushSum, 0, sizeof brushSum); tilesReset(); for (float& s : size) s = clampv(s, mmMin(), mmMax()); ops.clear(); newCanvas(support, shapeId);
        if (!keep) { Op o = {}; o.k = Op::INIT; o.s.region = 1; ops.push_back(o); reload(true); return made; }
        vk.techOn = techIs; vk.passes(); ops.clear(); modified = mod; studio = clock; tilt = easel; for (int l = 0; l < NALL; l++) if (!ls[l].empty()) { if (block > b0) regrid(ls[l], b0, block, shapeId); vk.paintIO(l, ls[l], true); ls[l] = {}; }
        for (int i = 0; i < NTILE; i++) wet[i] = water[i] = 1; wakeAll(); reload(true); return made;
    }

    void start() {
        tilesReset(); for (int i = 0; i < NTOOL; i++) size[i] = clampv((float)TOOL[i].mm, mmMin(), mmMax()); memset(parts, 0, sizeof parts); parts[10] = 1; setLamp(0); memcpy(g_WD65, g_W, sizeof g_W);
        opt[T_PENCIL] = opt[T_PASTE] = 1; if (vk.roomy()) vk.addTech(1); fillStatic(); for (int i = 0; i < 2; i++) vk.waitFrame(); newCanvas(0, 0); Op o = {}; o.k = Op::INIT; o.s.region = 1; ops.push_back(o); reload(true);
    }
    void setType(int n) { type = n; thin = TYPE[n].thin; med = 0; reload(true); }
    void newCanvas(int s, int sh) { if (vk.techOn > 1) { vk.techOn = 1; vk.passes(); } slot[0].valid = slot[1].valid = false; support = s; shapeId = sh; tilt = 0; Op o = {}; o.k = Op::INIT; o.s.region = 0; ops.push_back(o); forget(); studio = 0; skip = 0; all = true; modified = false; wet.assign(NTILE, 0); water.assign(NTILE, 0); }

    // One micrometre of the paint being dipped into: tube, then medium, then thinner
    void recipe(float P[NPIG], float F0[4], float F1[4]) {
        const PaintType& T = TYPE[type]; float tot = 0, fill = 0; for (int i = 0; i < NPIG; i++) { tot += parts[i]; fill += parts[i] * PIG[i].fill; } if (tot <= 0) { fill = tot = 1; }
        float pig = T.tube.pig * fill / tot, rest = (1 - pig) / (1 - T.tube.pig), m = med, vol = (1 + m) / (1 - thin), th = vol * thin, k = 1 / vol;
        for (int i = 0; i < NPIG; i++) P[i] = fill > 0 ? pig * parts[i] * PIG[i].fill / fill * k : 0;
        F0[0] = (T.tube.water * rest + T.medium.water * m + (T.turps ? 0 : th)) * k; F0[1] = (T.tube.solv * rest + T.medium.solv * m + (T.turps ? th : 0)) * k; F0[2] = (T.tube.oil * rest + T.medium.oil * m) * k; F0[3] = (T.tube.poly * rest + T.medium.poly * m) * k;
        F1[0] = (T.tube.gum * rest + T.medium.gum * m) * k; F1[1] = 0; F1[2] = 0; for (int i = 0; i < NPIG; i++) F1[2] += P[i]; F1[3] = 0;
    }
    void reload(bool wipe) { ink = 1; Op o = {}; if (wipe) { o.k = Op::WIPE; ops.push_back(o); } if (dips(tool)) { o.k = Op::DIP; ops.push_back(o); } }
    void wash(bool turps) { Op o = {}; o.k = Op::RINSE; o.f = turps ? 1.0f : 0.0f; ops.push_back(o); }

    void fillStatic() {
        for (int i = 0; i < NPIG; i++) { for (int b = 0; b < 8; b++) G.K[i * 2 + b / 4][b & 3] = PIG[i].K[b]; G.pg[i][0] = PIG[i].s; G.pg[i][1] = PIG[i].n; G.pg[i][2] = settleSpeed(PIG[i]); G.pg[i][3] = PIG[i].stain; G.drier[i / 4][i & 3] = PIG[i].drier; G.dens[i / 4][i & 3] = PIG[i].dens; }
    }
    void fillGlob() {
        for (int j = 0; j < 3; j++) for (int b = 0; b < 8; b++) G.W[j * 2 + b / 4][b & 3] = g_W[j][b];
        for (int r = 0; r < 2; r++) { const Support& s = r ? PALETTE : SUPPORT[support]; float a[4] = { s.cap, s.soak, s.pin, s.relief }, b[4] = { s.kind, s.pitch, s.oilCap, s.wick }; memcpy(G.sup[r * 2], a, 16); memcpy(G.sup[r * 2 + 1], b, 16); memcpy(G.supR[r * 2], s.R, 32); }
        int rg[2][4] = { { 0, 0, SHAPEW.cells(shapeId, g_B), SHAPEH.cells(shapeId, g_B) }, { 24 * g_B, 0, 32 * g_B, 10 * g_B } }; memcpy(G.reg, rg, sizeof rg); G.scr[3] = g_Z;
        float gr[4] = { (float)BRUSH, (float)TC, (float)vk.canvas.w, (float)vk.canvas.h }; memcpy(G.grid, gr, 16); use |= dipping() | (vk.techOn ? USE_TECH : 0); G.use[0] = use; G.use[1] = TX; G.use[2] = vk.surfI.mips > 1;
        float ta = tilt * 3.14159265f / 180; auto tidy = [](float v) { return fabsf(v) < 1e-5f ? 0.0f : v; }; float tl[4] = { tidy(sinf(ta) * cosf(tiltDir * 3.14159265f / 180)), tidy(sinf(ta) * sinf(tiltDir * 3.14159265f / 180)), cosf(ta), LAMPUV[lamp] }; memcpy(G.tl, tl, 16); G.ex[0] = support == BATH ? 1.0f : 0.0f; G.sim[0] = sinf(ta); G.sim[1] = cosf(ta); G.sim[2] = (float)studio; G.sim[3] = (float)(frameNo & 0xffff);
        float P[NPIG], F0[4], F1[4]; recipe(P, F0, F1); memcpy(G.loadP, P, sizeof G.loadP); memcpy(G.loadF0, F0, 16); memcpy(G.loadF1, F1, 16);
        const Tool& T = TOOL[tool]; float b0[4] = { radius() * g_Z, T.aspect, T.stiff, T.hair }, b1[4] = { T.contrast, T.tip, T.belly, T.film }, b2[4] = { load, T.scoop, T.mix, TYPE[type].turps ? 1.0f : 0.0f }; memcpy(G.br0, b0, 16); memcpy(G.br1, b1, 16); memcpy(G.br2, b2, 16);
        float a = lightAng * 3.14159265f / 180, e = lightHt * 3.14159265f / 180; G.light[0] = cosf(a) * cosf(e); G.light[1] = sinf(a) * cosf(e); G.light[2] = sinf(e); G.light[3] = lamp == BLACKLIGHT ? .12f : 1.0f; G.scr[2] = dampView ? 1.0f : 0.0f;
    }

    // ---- strokes ---------------------------------------------------------------------------------------------------
    void setTool(int n) { if (tool == n) return; tool = n; contentAng = angle; if (n < T_RAG) reload(true); }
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
        if (hand == 2 && penTwist >= 0) angle = penTwist; else if (follow && st.moved && TOOL[tool].aspect < 1) { float want = atan2f(-dir.x, dir.y), d = want - angle; while (d > 3.14159265f) d -= 6.2831853f; while (d < -3.14159265f) d += 6.2831853f; if (d > 1.5708f) d -= 3.14159265f; if (d < -1.5708f) d += 3.14159265f; angle += d * tmin(1.0f, travel / (radius() * (hand ? 1.5f : .5f))); }
        if (tool < T_RAG && fabsf(angle - contentAng) > .06f) { Op o = {}; o.k = Op::TURN; o.f = angle - contentAng; contentAng = angle; ops.push_back(o); }
        Op o = {}; o.k = Op::STEP; o.s = { p.x, p.y, angle, clampv(P, .02f, 1.0f), travel, dir.x, dir.y, speed, st.region, tool, seed++, st.land, pose(dir, travel, speed) }; outfit(o.s); st.land = false; ops.push_back(o); modified = true;
    }
    // Fills in what only the special tools need
    void outfit(Step& s) {
        const float lean = hand == 2 ? tmin(1.0f, len(penTilt)) : 0; s.opt = opt[tool]; s.one = -1; s.R = radius(); s.full = 1;
        if (tool == T_PENCIL) { if (s.opt < 3) s.one = 15; s.R *= 1 + 5 * lean; s.P /= 1 + 1.5f * lean; } if (tool == T_CHARCOAL) { s.one = s.opt == 2 ? 0 : 15; s.R *= 1 + 2 * lean; s.P /= 1 + .7f * lean; }
        if (tool == T_PASTE && s.opt) s.one = 0; if (tool == T_NIB) { s.full = ink; ink = tmax(0.0f, ink - s.travel * s.R * (.4f + .6f * s.P) / 5200); }
        // a cup filled in layers lets its colors out one after the other
        if (tool == T_POUR && !s.opt) { float tot = 0; for (float p : parts) tot += p; float at = fmodf(poured++ / 9.0f, tmax(tot, .01f)); for (int i = 0; i < NPIG; i++) { if (parts[i] > 0 && at < parts[i]) { s.one = i; break; } at -= parts[i]; } }
        if (s.one >= 0) use |= 1 << (s.one >> 2);
    }
    void craftOp(v2 at, v2 to, float ang, int region, bool whole = false) { Op o = {}; o.k = Op::CRAFT; o.s.x = at.x; o.s.y = at.y; o.s.dx = to.x; o.s.dy = to.y; o.s.ang = ang; o.s.P = press; o.s.travel = whole ? 1.0f : 0.0f; o.s.region = region; o.s.tool = tool; o.s.seed = seed++; outfit(o.s); ops.push_back(o); modified = true; }
    void peelAll() { int t = tool; if (!noUndo) queue(Op::SNAP); tool = T_PEEL; craftOp({}, {}, 0, 0, true); tool = t; }
    // Takes the marbled paint off the bath with a sheet of paper, which becomes the canvas
    void layPaper(int s) { if (support != BATH) return; if (!noUndo) queue(Op::SNAP); Op o = {}; o.k = Op::LAY; o.s.opt = s; ops.push_back(o); modified = true; }
    // A stroke may start a little off the edge of the canvas, as real ones do
    void strokeBegin(v2 c, float P, int r) {
        ruled = false; if (ruler && r == 0 && !oneShot(tool)) { v2 d = rulB - rulA; float l = len(d); if (l > 5) { d = d * (1 / l); v2 e = c - rulA; float along = e.x * d.x + e.y * d.y, off = fabsf(e.x * d.y - e.y * d.x); if (off < 100 && along > -60 && along < l + 60) { ruled = true; rulD = d; rulO = c; } } }
        st.on = st.land = true; st.region = r; st.last = st.prev = st.mid = c; st.dist = st.left = st.hold = 0; st.P = P * (crafty(tool) ? 1.0f : hand == 1 ? .06f : .5f); st.moved = false; st.dir = {}; st.turn = st.spd = 0; u32 k = (u32)seed * 2654435761u; st.roll = ((k >> 8 & 0xff) / 255.0f - .5f) * 1.1f; st.phase = (k >> 16 & 0xff) / 40.0f; Op o = {}; if (r == 0 && !noUndo) { o.k = Op::SNAP; ops.push_back(o); }
        if (oneShot(tool)) return; if (tool == T_NIB && redip) ink = 1; if (tool == T_COMB) reload(true); if (redip && r == 0 && dips(tool)) reload(false); if (TOOL[tool].aspect >= 1) addStep(c, st.P, 1, { 0, 1 }, 0);
    }
    float spacing() { float R = radius(); return clampv(R * TOOL[tool].aspect * .22f, tmin(1.0f, R * .5f), 3.5f); }
    void walk(v2 a, v2 b, float P, float dt) {
        float L = len(b - a); if (L < 1e-3f) return; v2 d = (b - a) * (1 / L); float R = radius(), sp = spacing(), speed = L * .2f / tmax(dt, .001f);
        while (st.left + L >= sp) { float g = sp - st.left; a = a + d * g; L -= g; st.left = 0; st.dist += sp; float want = hand == 1 ? P * (1.15f - .60f * clampv(st.spd / 450, 0.0f, 1.0f) + .16f * Hairs::wave(st.dist / R * .7f + st.phase * 1.7f)) : P; st.P += (want - st.P) * tmin(1.0f, sp / (hand == 1 ? tmax(18.0f, R * (1.0f + .5f * sinf(st.phase))) : 18.0f)); addStep(a, st.P * (1 - .2f * clampv(speed / 600, 0.0f, 1.0f)), sp, d, speed); } st.left += L;
    }
    void strokeMove(v2 c, float P, float dt) {
        c = guide(c); if (!st.on || len(c - st.prev) < .75f * nudge()) return; if (oneShot(tool)) { st.prev = c; st.moved = st.moved || len(c - st.last) > 8; return; } st.hold = 0; if (!st.moved) { v2 d = c - st.last; if (len(d) < 2 * nudge()) return; st.moved = true; if (follow && TOOL[tool].aspect < 1) { float e = atan2f(-d.x, d.y) - angle; while (e > 1.5708f) e -= 3.14159265f; while (e < -1.5708f) e += 3.14159265f; angle += e; e = angle - contentAng; if (tool < T_RAG) { Op o = {}; o.k = Op::TURN; o.f = e; ops.push_back(o); } contentAng = angle; } }
        // quadratic smoothing through the midpoints of the pointer samples
        v2 m = (st.prev + c) * .5f, p0 = st.mid; int n = clampv((int)(len(m - p0) / 6), 1, 24); for (int i = 1; i <= n; i++) { float t2 = (float)i / n, u = 1 - t2; v2 q = p0 * (u * u) + st.prev * (2 * u * t2) + m * (t2 * t2); walk(st.last, q, P, dt / n); st.last = q; } st.mid = m; st.prev = c;
    }
    float pressAngle() const { v2 d = st.prev - st.last; return st.moved && tool != T_TAPE ? atan2f(d.x, -d.y) : 0.0f; }
    // idle: seconds since the pointer last moved. A quick stroke leaves the canvas while still moving, so it thins out.
    void strokeEnd(float P, float idle = 0) {
        if (!st.on) return; ruled = false;
        if (oneShot(tool)) {
            // dragging lays tape from end to end, and turns everything else
            st.on = false; v2 d = st.prev - st.last; if (tool == T_TAPE && !st.moved) d = { 0, 0 }; if (tool == T_TAPE && len(d) < 20) return; if ((tool == T_PRINT || tool == T_FOLD) && st.region) return;
            craftOp(st.last, st.prev, pressAngle(), st.region); return;
        }
        if (hand == 1) {
            const float R = radius(), sp = spacing(); float keep = angle;
            if (st.moved) {
                walk(st.last, st.prev, P, .05f + idle); v2 p = st.prev, d = st.dir; float away = st.spd * expf(-idle * 14), L = tmin(R * (.15f + 1.9f * clampv(away / 350, 0.0f, 1.0f)), 110.0f), P0 = st.P; int n = tmax(3, (int)(L / sp));
                for (int i = 1; i <= n; i++) { float g = (float)i / n; p = p + d * (L / n); st.dist += L / n; addStep(p, P0 * powf(1 - g, .8f), L / n, d, st.spd); }
            } else {
                // a dab: down, a short pull, up
                bool flat = TOOL[tool].aspect < 1; if (flat && follow) angle += st.roll * .8f; v2 d = { -sinf(angle), cosf(angle) }; if (d.y < 0) d = d * -1.0f; float L = R * (flat ? .55f : .4f) * (1 + .5f * sinf(st.phase * 3)); int n = clampv((int)(L / sp), 6, 24);
                for (int i = 0; i <= n; i++) { float g = (float)i / n; addStep(st.last + d * (L * g), P * 1.1f * powf(sinf(3.14159f * (.12f + .86f * g)), .7f), L / n, d, 60); st.dist += L / n; } angle = keep;
            }
            st.on = false; return;
        } if (!st.moved) { for (int i = 0; i < 4; i++) addStep(st.last, P, 2, { 0, 1 }, 0); } else walk(st.last, st.prev, st.P, .05f); st.on = false; }

    // ---- undo ------------------------------------------------------------------------------------------------------
    int snapSlot() { if (!freeSnaps.empty()) { int i = freeSnaps.back(); freeSnaps.pop_back(); return i; } if ((int)vk.snaps.size() < vk.maxSnaps) { Renderer::Img m; if (vk.tryImg(m, vk.canvas.w, vk.canvas.h, NLAYER, Renderer::HF, VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, false)) { vk.snaps.push_back(m); vk.snapsX.push_back({}); vk.snapsT.push_back({}); fresh.push_back(m.i); return (int)vk.snaps.size() - 1; } vk.maxSnaps = (int)vk.snaps.size(); } return -1; }
    std::vector<VkImage> fresh;
    void ready(VkCommandBuffer c) { for (VkImage i : fresh) Renderer::layout(c, i, VK_IMAGE_LAYOUT_UNDEFINED, Renderer::GEN); fresh.clear(); }
    // False if there was no room for it. Rather than leave a hole in the history, all of it is dropped then.
    bool keepIn(VkCommandBuffer c, int s) {
        const bool more = (use >> 4 & 63) != 0;
        auto also = [&](Renderer::Img& m, const Renderer::Img& of) { if (m.i && m.layers != of.layers) { vkDeviceWaitIdle(vk.dev); vk.freeImg(m); } if (m.i) return true; if (!vk.tryImg(m, vk.canvas.w, vk.canvas.h, of.layers, Renderer::HF, VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, false)) { ready(c); forget(); return false; } fresh.push_back(m.i); return true; };
        if (more && !also(vk.snapsX[s], vk.extra)) return false; if (vk.techOn && !also(vk.snapsT[s], vk.tech)) return false;
        ready(c); vk.copyAll(c, vk.canvas, vk.snaps[s], use); if (more) vk.copyAll(c, vk.extra, vk.snapsX[s], use, NLAYER); if (vk.techOn) vk.copyAll(c, vk.tech, vk.snapsT[s], use, FTECH); if ((int)snapUse.size() <= s) { snapUse.resize(s + 1); snapSup.resize(s + 1); } snapUse[s] = use; snapSup[s] = support; hist.push_back(s); return true;
    }
    void snapshot(VkCommandBuffer c) {
        while ((int)hist.size() > histPos) { freeSnaps.push_back(hist.back()); hist.pop_back(); } int s = (int)hist.size() < tmax(1, vk.maxSnaps - 1) ? snapSlot() : -1; if (s < 0) { if (hist.empty()) return; s = hist[0]; hist.erase(hist.begin()); } keepIn(c, s); histPos = (int)hist.size();
    }
    void restore(VkCommandBuffer c, int s) { vk.copyAll(c, vk.snaps[s], vk.canvas, snapUse[s]); vk.clearIdle(c, vk.canvas, snapUse[s], use); if (vk.extraOn) { if (snapUse[s] >> 4 & 63) vk.copyAll(c, vk.snapsX[s], vk.extra, snapUse[s], NLAYER); vk.clearIdle(c, vk.extra, snapUse[s], use, NLAYER); }
        if (vk.techOn) { if (snapUse[s] & USE_TECH) vk.copyAll(c, vk.snapsT[s], vk.tech, snapUse[s], FTECH); vk.clearIdle(c, vk.tech, snapUse[s], use, FTECH); } support = snapSup[s]; all = true; for (int i = 0; i < NTILE; i++) wake[i] = t + 1; }
    void undo(VkCommandBuffer c) { if (!histPos) return; if (histPos == (int)hist.size()) { int s = snapSlot(); if (s >= 0) { if (!keepIn(c, s)) return; Renderer::sync(c); } } restore(c, hist[--histPos]); }
    void redo(VkCommandBuffer c) { if (histPos + 1 >= (int)hist.size()) return; restore(c, hist[++histPos]); }
    void queue(Op::K k) { Op o = {}; o.k = k; ops.push_back(o); }

    // ---- one frame -------------------------------------------------------------------------------------------------
    void touchRect(float x0, float y0, float x1, float y1) { auto T = [](float q) { return (int)floorf(q * g_Z / TC); }; for (int j = tmax(0, T(y0)); j <= tmin(TY - 1, T(y1)); j++) for (int i = tmax(0, T(x0)); i <= tmin(TX - 1, T(x1)); i++) { int k = j * TX + i; touch[k] = true; wet[k] = true; wake[k] = t + 1.5; } }
    void touchBox(float x, float y, float r) { touchRect(x - r, y - r, x + r, y + r); }
    // A box in units, cut to a region and turned into cells and groups of 8
    struct Box { int x, y, w, h; int gx() const { return (w + 7) / 8; } int gy() const { return (h + 7) / 8; } };
    Box cells(float x0, float y0, float x1, float y1, int r) const { const int* g = G.reg[r]; int a = clampv((int)floorf(x0 * g_Z), g[0], g[2]), b = clampv((int)floorf(y0 * g_Z), g[1], g[3]), c = clampv((int)ceilf(x1 * g_Z), g[0], g[2]), d = clampv((int)ceilf(y1 * g_Z), g[1], g[3]); return { a, b, c - a, d - b }; }
    // One pass of a special tool over such a box
    void craft(VkCommandBuffer c, const Step& s, float x0, float y0, float x1, float y1) {
        Box b = cells(x0, y0, x1, y1, s.region); if (b.w <= 0 || b.h <= 0 || !vk.pCraft) return; Push u = {}; const bool two = s.tool == T_TAPE; float a[4] = { s.x * g_Z, s.y * g_Z, s.ang, s.P }, e[4] = { two ? s.dx * g_Z : s.dx, two ? s.dy * g_Z : s.dy, s.travel, s.R * g_Z }; memcpy(u.a, a, 16); memcpy(u.b, e, 16);
        u.i[0] = s.opt; if (s.tool == T_NIB) memcpy(&u.i[1], &s.full, 4); else u.i[1] = s.tool == T_PEEL ? s.R > 5000 : s.land; u.i[2] = s.region; u.i[3] = s.tool; u.j[0] = b.x; u.j[1] = b.y; u.j[2] = s.seed; u.j[3] = s.one; vk.bind(c, vk.pCraft); vk.push(c, u); vkCmdDispatch(c, b.gx(), b.gy(), 1); Renderer::syncCS(c); touchRect(x0, y0, x1, y1);
    }
    void pressOn(VkCommandBuffer c, Step s) {
        const float W = SHAPEW[shapeId], H = SHAPEH[shapeId]; switch (s.tool) {
        case T_TAPE: craft(c, s, tmin(s.x, s.dx) - s.R, tmin(s.y, s.dy) - s.R, tmax(s.x, s.dx) + s.R, tmax(s.y, s.dy) + s.R); break; case T_FOLD: craft(c, s, 0, 0, W, H); break;
        case T_PRINT: craft(c, s, s.x - PALW / 2 - 1, s.y - PALH / 2 - 1, s.x + PALW / 2 + 1, s.y + PALH / 2 + 1); touchRect(PALX, 0, PALX + PALW - 1, PALH - 1); break;
        case T_PEEL: s.R = 9999; craft(c, s, 0, 0, W, H); break; default: { float r = s.R * 1.45f + 2; craft(c, s, s.x - r, s.y - r, s.x + r, s.y + r); } }
    }
    // Shifts whole films of paint about (see warp.comp), one layer after the other. x0..y1: the part of the canvas that moves.
    void warp(VkCommandBuffer c, Push u, float x0, float y0, float x1, float y1, float reach, bool clear) {
        if (!vk.techOn) return; Box b = cells(x0, y0, x1, y1, 0), q = cells(x0 - reach, y0 - reach, x1 + reach, y1 + reach, 0); if (b.w <= 0 || b.h <= 0) return; u.j[0] = b.x; u.j[1] = b.y;
        auto layer = [&](const Renderer::Img& m, int img, int l, int what) { Renderer::sync(c); VkImageCopy r = {}; r.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (u32)l, 1 }; r.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; r.srcOffset = r.dstOffset = { q.x, q.y, 0 }; r.extent = { (u32)q.w, (u32)q.h, 1 }; vkCmdCopyImage(c, m.i, Renderer::GEN, vk.scratch.i, Renderer::GEN, 1, &r); Renderer::sync(c); u.i[1] = l; u.i[2] = img; u.j[2] = clear ? -1 : what; vk.bind(c, vk.pWarp); vk.push(c, u); vkCmdDispatch(c, b.gx(), b.gy(), 1); };
        for (int k = 0; k < 10; k++) if (use >> k & 1) { if (k < 4) layer(vk.canvas, 0, k, k); else if (vk.extraOn && (k < 8 || vk.extra.layers > NMORE)) layer(vk.extra, 1, k < 8 ? k - 4 : k, k); } layer(vk.canvas, 0, 4, 100); layer(vk.canvas, 0, 5, 101); Renderer::sync(c); touchRect(x0, y0, x1, y1);
    }
    float dropAt = 0;
    // On the marbling bath brushes and cups let drops fall, and everything pointed stirs
    void float_(VkCommandBuffer c, const Step& s) {
        const float W = SHAPEW[shapeId], H = SHAPEH[shapeId]; Push u = {}; auto drop = [&](float x, float y, float R, bool clear) { float a[4] = { x * g_Z, y * g_Z, R * g_Z, clampv(2.4f / tmax(G.loadF1[2], .02f), 4.0f, 60.0f) }; memcpy(u.a, a, 16); u.i[0] = 0; warp(c, u, 0, 0, W, H, 0, clear); };
        const bool brush = s.tool <= T_KNIFE || s.tool == T_SPONGE || s.tool == T_TUBE || s.tool == T_POUR, clear = s.tool == T_ALCOHOL || s.tool == T_SPRAY;
        if (brush || clear) { dropAt = s.land ? 0 : dropAt - s.travel; if (dropAt > 0) return; dropAt = s.R * 1.7f; drop(s.x, s.y, s.R * (.45f + .7f * s.P), clear); return; }
        if (s.tool == T_SPATTER || s.tool == T_AIRBRUSH) { if (s.seed % 3) return; auto rnd = [&](int k) { u32 v = (u32)(s.seed * 3 + k) * 2654435761u; v ^= v >> 15; v *= 2246822519u; return (v >> 12 & 0xfff) / 4096.0f; }; float g = rnd(0) * 6.283f, d = sqrtf(rnd(1)) * s.R, z = rnd(2); drop(s.x + cosf(g) * d, s.y + sinf(g) * d, 2.5f + 13 * z * z * z, false); return; }
        if (s.tool == T_STYLUS || s.tool == T_COMB || s.tool == T_FINGER || s.tool == T_NIB || s.tool == T_PENCIL || s.tool == T_SCRAPER || s.tool == T_SQUEEGEE) stir(c, s);
    }
    void stir(VkCommandBuffer c, const Step& s) {
        if (s.land) return; const bool rake = s.tool == T_COMB || s.tool == T_SQUEEGEE; const float R = rake ? s.R : clampv(s.R, 6.0f, 60.0f), sp = rake ? clampv(s.R / 4, 14.0f, 60.0f) : 0, r = R * (rake ? 1.2f : 1.75f) + 4; Push u = {}; float a[4] = { s.x * g_Z, s.y * g_Z, R * g_Z, 0 }, b[4] = { s.dx * s.travel * g_Z, s.dy * s.travel * g_Z, sp * g_Z, s.ang }; memcpy(u.a, a, 16); memcpy(u.b, b, 16); u.i[0] = 1; warp(c, u, s.x - r, s.y - r, s.x + r, s.y + r, s.travel + 2, false);
    }
    int without = 0; // timing test only: 1 leaves out the flow, 2 the drying, 4 the colors
    void tileGroup(VkCommandBuffer c, VkPipeline p, int off, int n, Push u, int y, int z) { if (!n || (without && ((p == vk.pFlow && (without & 1)) || (p == vk.pDry && (without & 2)) || (p == vk.pResolve && (without & 4))))) return; u.i[0] = off; vk.bind(c, p); vk.push(c, u); vkCmdDispatch(c, n, y, z); }
    int runOps(VkCommandBuffer c) {
        // big brushes on fine grids cover many cells a step, so fewer of their steps fit in a frame
        size_t k = 0; int steps = 0; const float dry = dryness(), wide = tmax(1.0f, 2 * radius() * g_Z); const int most = testing ? Renderer::HSTEPS : clampv((int)(5e7f / (wide * wide)), 16, 220);
        for (; k < ops.size() && steps < most; k++) {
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
                Step& s = o.s; float r = R + 2; bool hairy = Hairs::has(s.tool); if (hairy) r = tmin(R * 1.35f + 10, BRUSH / 2 / g_Z - 1);
                if (hairy) {
                    hairs.make(s.tool, R); hairs.pose = s.pose; int base = steps * Renderer::HMAX, n = hairs.step({ s.x, s.y }, s.ang, s.P, s.travel, s.land, dry, (HairSeg*)vk.hairB[vk.fr].p + base); if (!n) { steps++; continue; }
                    if (++stamp > 65535) { stamp = 1; Renderer::sync(c); vkCmdFillBuffer(c, vk.hairMap.b, 0, VK_WHOLE_SIZE, 0); Renderer::sync(c); } Push q = {}; q.i[0] = base; q.i[1] = n; q.i[2] = stamp; vk.bind(c, vk.pHair); vk.push(c, q); vkCmdDispatch(c, (n + 31) / 32, 1, 1); Renderer::syncCS(c); u.j[3] = stamp;
                }
                // from here on in cells
                const float cx = s.x * g_Z, cy = s.y * g_Z, rc = r * g_Z; int x0 = (int)floorf(cx - rc), y0 = (int)floorf(cy - rc), n = ((int)(rc * 2) + 2) / 8 + 1; float a[4] = { cx, cy, s.ang, s.P }, b[4] = { s.dx, s.dy, s.travel, s.speed }; memcpy(u.a, a, 16); memcpy(u.b, b, 16); u.i[0] = (int)floorf(cx); u.i[1] = (int)floorf(cy); u.i[2] = s.region; u.i[3] = s.tool; u.j[0] = x0; u.j[1] = y0; u.j[2] = s.seed; if (s.tool == T_RAG) u.j[3] = s.opt; else if (!hairy) memcpy(&u.j[3], &s.pose.lean, 4);
                vk.bind(c, vk.pStroke); vk.push(c, u); vkCmdDispatch(c, n, n, 1); Renderer::syncCS(c); touchBox(s.x, s.y, r); if (++steps % 6 == 0 && s.tool < T_RAG) capillary(c); continue;
            }
            if (o.k == Op::DIP && !dips(tool)) continue; Renderer::sync(c);
            switch (o.k) {
            case Op::WIPE: case Op::DIP: case Op::RINSE: case Op::TURN: {
                u.i[0] = o.k == Op::WIPE ? 0 : o.k == Op::DIP ? 1 : o.k == Op::RINSE ? 2 : 3; u.i[3] = tmin(tool, (int)T_FINGER); u.a[0] = o.k == Op::DIP ? contentAng : o.f; u.a[1] = o.f; vk.bind(c, vk.pBrush); vk.push(c, u); vkCmdDispatch(c, BRUSH / 8, BRUSH / 8, 1);
                if (o.k == Op::TURN) { Renderer::syncCS(c); u.i[0] = 4; vk.push(c, u); vkCmdDispatch(c, BRUSH / 8, BRUSH / 8, 1); } break; }
            case Op::INIT: { int r = o.s.region; u.i[0] = o.f > 0; if (o.f > 0) { touchRect(0, 0, SHAPEW[shapeId], SHAPEH[shapeId]); } u.i[2] = r; u.j[0] = G.reg[r][0]; u.j[1] = G.reg[r][1]; vk.bind(c, vk.pInit); vk.push(c, u); vkCmdDispatch(c, (G.reg[r][2] - G.reg[r][0] + 7) / 8, (G.reg[r][3] - G.reg[r][1] + 7) / 8, 1); all = true; break; }
            case Op::SNAP: snapshot(c); break; case Op::UNDO: undo(c); break; case Op::REDO: redo(c); break; default: break; }
            Renderer::sync(c);
        }
        ops.erase(ops.begin(), ops.begin() + k); return steps;
    }
    void capillary(VkCommandBuffer c) { Push u = {}; u.i[0] = 5; vk.bind(c, vk.pBrush); for (int sd = g_stride(); sd > 0; sd >>= 1) { u.i[1] = seed & 1; u.i[2] = seed >> 1 & 1; u.j[0] = seed + sd * 7; u.j[1] = sd; vk.push(c, u); vkCmdDispatch(c, BRUSH / 8, BRUSH / 8, 1); Renderer::syncCS(c); } }

    // dt: seconds of real time since the last frame. ui may be empty.
    void frame(float dt, const std::vector<UiV>& ui, bool present) {
        if (layersFor(dipping() | use) > vk.moreLayers()) moreColors(layersFor(dipping() | use)); special(); vk.waitFrame(); int f = vk.fr; readStats(f); fillGlob(); G.scr[0] = (float)vk.scr.w; G.scr[1] = (float)vk.scr.h; memcpy(vk.ubo[f].p, &G, sizeof G); t += dt; frameNo++;
        double sim = dt * timeScale; if (skip > 0) { double s = tmin(skip, tmax(1.0, skipDone * .22)); skip -= s; skipDone += s; sim = s; if (skip < 1e-6) skip = 0; } else skipDone = 0; studio += sim; dtAcc += (float)sim;
        VkCommandBuffer c = vk.cb[f]; vk.begin(f); Renderer::sync(c); vkCmdFillBuffer(c, vk.stat.b, 0, VK_WHOLE_SIZE, 0); Renderer::sync(c); const bool brushed = !ops.empty(); runOps(c); Renderer::sync(c);
        bool fast = timeScale > 1.5 || skip > 0, slowTurn = frameNo % 16 == 0 || fast; u32* L = (u32*)vk.tileB[f].p; std::vector<int> flow, dryW, dryO, res; std::vector<u8> act(NTILE, 0);
        for (int i = 0; i < NTILE; i++) if (wet[i] && (water[i] || wake[i] > t || fast)) { int x = i % TX, y = i / TX; for (int b = tmax(0, y - 1); b <= tmin(TY - 1, y + 1); b++) for (int a = tmax(0, x - 1); a <= tmin(TX - 1, x + 1); a++) act[b * TX + a] = 1; }
        // Too much wet paint for one frame: tiles take turns. On finer grids drying, and the colors of tiles no tool is touching,
        // are always done for half the tiles at a time. Whoever waited gets the time of all the frames since its last turn.
        if (!testing) budget = clampv(budget * (dt > .021f ? .93 : dt < .0178f ? 1.03 : 1.0), 2e6, 8e7);
        double busy = 0; for (u8 q : act) busy += q; busy *= (double)TC * TC; turns = testing || fast ? 1 : clampv((int)ceil(busy / budget), 1, 8); const int turns2 = fast ? 1 : tmax(turns, g_Z > 1.2f ? 2 : 1);
        for (int i = 7; i > 0; i--) sims[i] = sims[i - 1]; sims[0] = sim; auto since = [&](int n) { double s = 0; for (int i = 0; i < n; i++) s += sims[i]; return s; };
        for (int i = 0; i < NTILE; i++) { const int id = i % TX + i / TX + (int)(frameNo & 0xffffff); const bool now2 = id % turns2 == 0; if (act[i] && id % turns == 0) flow.push_back(i); if (water[i] || act[i]) { if (now2) dryW.push_back(i); } else if (wet[i] && slowTurn) dryO.push_back(i); if (all || touch[i] || ((act[i] || water[i]) && now2) || (wet[i] && slowTurn)) res.push_back(i); touch[i] = 0; } all = false;
        auto put = [&](const std::vector<int>& v, int off) { for (size_t i = 0; i < v.size(); i++) L[off + i] = (u32)(v[i] % TX) | (u32)(v[i] / TX) << 16; }; put(flow, 0); put(dryW, NTILE); put(dryO, NTILE * 2); put(res, NTILE * 3);
        // On finer grids every third round is followed by some between ever closer neighbours (see flow.comp). Those short steps would
        // carry a run further than it should go, so a.y shortens all of them to make up for it. It also evens out strides that are not
        // quite one unit long.
        const double flowT = since(turns), dryT = since(turns2); if (fast) for (double& s : sims) s = 0; // nobody waited in a fast frame
        const int G8 = TC / 8, S = g_stride(); int it = fast ? 6 : 4, near_ = 0, turn = 0; for (int q = S; q > 1; q >>= 1) near_ += it / 3; Push u = {}; u.a[0] = (float)tmin(flowT, 30.0) / (it + near_); u.a[1] = it / (it + it / 3 * (1 - 1.0f / S)) * g_Z / S;
        for (int k = 0; k < it && !flow.empty(); k++) for (int sd = S; sd > 0; sd >>= 1) { if (sd < S && k % 3 != 2) continue; u.j[0] = sd; for (int p = 0; p < 4; p++) { int q = (k & 1) ? 3 - p : p; u.i[1] = (q >> 1) ^ (k >> 1 & 1); u.i[2] = q & 1; u.i[3] = (int)(frameNo * 64 + turn++); tileGroup(c, vk.pFlow, 0, (int)flow.size(), u, G8, G8 / 2); Renderer::syncCS(c); } }
        u.i[3] = (int)frameNo; u.a[0] = (float)dryT; tileGroup(c, vk.pDry, NTILE, (int)dryW.size(), u, G8, G8); if (slowTurn) { u.a[0] = dtAcc; tileGroup(c, vk.pDry, NTILE * 2, (int)dryO.size(), u, G8, G8); dtAcc = 0; } Renderer::syncCS(c);
        tileGroup(c, vk.pResolve, NTILE * 3, (int)res.size(), u, G8, G8); if (brushed) { Push b = {}; b.i[0] = 6; b.i[1] = (int)frameNo; vk.bind(c, vk.pBrush); vk.push(c, b); vkCmdDispatch(c, BRUSH / 8, BRUSH / 8, 1); } Renderer::sync(c); vk.shrink(c, res); slot[f].weighed = brushed;
        slot[f].dried = dryW; if (slowTurn) slot[f].dried.insert(slot[f].dried.end(), dryO.begin(), dryO.end()); slot[f].valid = true; VkBufferCopy bc = { 0, 0, vk.stat.size }; vkCmdCopyBuffer(c, vk.stat.b, vk.statR[f].b, 1, &bc);
        if (present || !ui.empty()) vk.draw(c, vk.scr, ui, false); Renderer::sync(c); vk.finish(present);
    }
    void readStats(int f) {
        // the first 64 numbers are what the brush holds, then one for each tile
        if (!slot[f].valid) return; const u32* w = (const u32*)vk.statR[f].p, *s = w + STAT0;
        for (int i : slot[f].dried) if (wake[i] < t + 1.4) { wet[i] = (s[i] & 1) != 0; water[i] = (s[i] & 4) != 0; } else if (s[i] & 4) water[i] = true;
        for (int i = 0; i < NTILE; i++) if (s[i] & 2) { int x = i % TX, y = i / TX; for (int b = tmax(0, y - 1); b <= tmin(TY - 1, y + 1); b++) for (int a = tmax(0, x - 1); a <= tmin(TX - 1, x + 1); a++) { int k = b * TX + a; wake[k] = tmax(wake[k], t + .3); if (!wet[k]) wet[k] = true; } }
        if (slot[f].weighed) for (int i = 0; i < NPIG + 5; i++) brushSum[i] = w[i] * .25f; slot[f].valid = false;
    }
    void wakeAll() { for (int i = 0; i < NTILE; i++) wake[i] = t + 4; }
    void relight() { all = true; }

    // ---- files -----------------------------------------------------------------------------------------------------
    bool exportPng(const char* path, int shrink = 1) {
        Renderer::Img m = vk.makeImg(SHAPEW.cells(shapeId, g_B), SHAPEH.cells(shapeId, g_B), 1, Renderer::CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT); VKC(vkDeviceWaitIdle(vk.dev)); fillGlob(); G.scr[2] = 0; memcpy(vk.ubo[vk.fr].p, &G, sizeof G);
        vk.now([&](VkCommandBuffer c) { Renderer::layout(c, m.i, VK_IMAGE_LAYOUT_UNDEFINED, Renderer::GEN); vk.draw(c, m, {}, true); }); bool ok = vk.grab(path, m, shrink); vk.freeImg(m); return ok;
    }
    struct Head { char tag[8]; int ver, w, h, layers, support, shape, type; float tilt; double studio; };
    // When the computer runs out of memory halfway, saving leaves the old file as it was, and opening the painting on the easel
    bool save(const char* path) { try { return write(path); } catch (const std::bad_alloc&) { LOG("       out of memory while saving"); return false; } }
    bool open(const char* path) { try { return load_(path); } catch (const std::bad_alloc&) { LOG("       out of memory while opening"); return false; } }
    bool write(const char* path) {
        // each layer is split into its 8 byte planes, which pack better, and side by side. (Version 1 packed all 8 as one.)
        // Version 3 adds the size of the cells, as cells per unit. Version 4 has 8 more layers, and is used only when a painting
        // has pigments 16 to 31 in it. Version 5 has them all, and says up front which are in use.
        const bool full = vk.techOn || use >> 8 & 3; const int nl = full ? NALL : use >> 4 & 15 && vk.extraOn ? NLAYER + NMORE : NLAYER; const int inUse[2] = { use, vk.techOn }; Head h = { "GGCANV", full ? 5 : nl > NLAYER ? 4 : 3, vk.canvas.w, vk.canvas.h, nl, support, shapeId, type, tilt, studio }; std::string tmp = std::string(path) + ".tmp"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false; fwrite(&h, sizeof h, 1, f); fwrite(&g_Z, 4, 1, f); if (full) fwrite(inUse, 4, 2, f); std::vector<u8> px;
        std::vector<u8> none; for (int l = 0; l < nl; l++) { size_t n = (size_t)h.w * h.h; if (Renderer::idle(l, use)) { if (none.empty()) { std::vector<u8> o(n, 0); none = pack(o.data(), n); } u32 sz = (u32)none.size(); for (int k = 0; k < 8; k++) { fwrite(&sz, 4, 1, f); fwrite(none.data(), 1, sz, f); } continue; }
            vk.paintIO(l, px, false); std::vector<u8> z[8]; parFor(8, [&](int k) { std::vector<u8> pl(n); for (size_t i = 0; i < n; i++) pl[i] = px[i * 8 + k]; z[k] = pack(pl.data(), n); }); for (auto& q : z) { u32 sz = (u32)q.size(); fwrite(&sz, 4, 1, f); fwrite(q.data(), 1, sz, f); } }
        bool ok = !ferror(f); ok = fclose(f) == 0 && ok; if (ok) ok = MoveFileExA(tmp.c_str(), path, MOVEFILE_REPLACE_EXISTING) != 0; if (!ok) DeleteFileA(tmp.c_str()); else modified = false; return ok;
    }
    static bool blank(const std::vector<u8>& px) { const u64* q = (const u64*)px.data(); for (size_t i = 0; i < px.size() / 8; i++) if (q[i]) return false; return true; }
    // Brings a layer from one grid to another; from and to are cells per block. Thicknesses stay what they are, so the painting
    // holds as much paint as before. Canvas and palette lie side by side in the image and must not bleed into each other.
    static void regrid(std::vector<u8>& px, int from, int to, int shape) {
        const int w = BLKX * from, W = BLKX * to; std::vector<u8> out((size_t)W * BLKY * to * 8); if (blank(px)) { px.swap(out); return; } const u16* s = (const u16*)px.data(); u16* d = (u16*)out.data();
        // for every cell of the new grid, the cells of the old one it takes from, and how much of each: the two nearest when
        // going finer, all that it covers when going coarser
        struct Mix { int at, n; std::vector<float> k; }; const double q = (double)from / to; auto mixes = [&](int first, int count, int newCount) { std::vector<Mix> m(newCount); for (int i = 0; i < newCount; i++) {
            Mix& e = m[i]; if (from <= to) { double f = (i + .5) * q - .5; int j = (int)floor(f); float g = (float)(f - j); int a = clampv(j, 0, count - 1), b = clampv(j + 1, 0, count - 1); e.at = a; e.k = a == b ? std::vector<float>{ 1 } : std::vector<float>{ 1 - g, g }; }
            else { double lo = i * q, hi = lo + q; int a = clampv((int)floor(lo + 1e-6), 0, count - 1), b = clampv((int)ceil(hi - 1e-6), a + 1, count); e.at = a; float sum = 0; for (int j = a; j < b; j++) { float k = (float)(tmin(hi, j + 1.0) - tmax(lo, (double)j)); e.k.push_back(k); sum += k; } for (float& k : e.k) k /= sum; }
            e.at += first; e.n = (int)e.k.size(); } return m; };
        for (int r = 0; r < 2; r++) {
            auto cells = [&](int b, int& x0, int& cw, int& ch) { x0 = r ? 24 * b : 0; cw = r ? 8 * b : SHAPEW.cells(shape, b); ch = r ? 10 * b : SHAPEH.cells(shape, b); }; int x0, cw, ch, X0, CW, CH; cells(from, x0, cw, ch); cells(to, X0, CW, CH); std::vector<Mix> mx = mixes(x0, cw, CW), my = mixes(0, ch, CH);
            parFor(CH, [&](int y) { std::vector<float> row((size_t)cw * 4, 0.0f); const Mix& v = my[y]; for (int j = 0; j < v.n; j++) { const u16* p = s + ((size_t)(v.at + j) * w + x0) * 4; for (int i = 0; i < cw * 4; i++) if (p[i]) row[i] += v.k[j] * halfToFloat(p[i]); }
                u16* o = d + ((size_t)y * W + X0) * 4; for (int x = 0; x < CW; x++) { const Mix& h = mx[x]; const float* p = &row[(size_t)(h.at - x0) * 4]; for (int c = 0; c < 4; c++) { float t = 0; for (int j = 0; j < h.n; j++) t += h.k[j] * p[j * 4 + c]; o[x * 4 + c] = floatToHalf(t); } } });
        }
        px.swap(out);
    }
    bool load_(const char* path) {
        FILE* f = fopen(path, "rb"); if (!f) return false; Head h; bool ok = fread(&h, sizeof h, 1, f) == 1 && !memcmp(h.tag, "GGCANV", 7) && h.ver >= 1 && h.ver <= 5 && h.w >= BLKX * 16 && h.w <= BLKX * 512 && h.w % BLKX == 0 && h.h == h.w / BLKX * BLKY && h.layers == (h.ver == 5 ? NALL : h.ver == 4 ? NLAYER + NMORE : NLAYER) && h.support >= 0 && h.support < NSUPPORT && h.shape >= 0 && h.shape < 3 && h.type >= 0 && h.type < NTYPE;
        float fz = ok ? (float)h.w / UW : 1; if (ok && h.ver >= 3) ok = fread(&fz, 4, 1, f) == 1 && fz > .3f && fz < 25;
        int had[2] = { h.ver == 4 ? 255 : 15, 0 }; if (ok && h.ver == 5) ok = fread(had, 4, 2, f) == 2 && had[0] >= 0 && had[0] < USE_TECH * 2 && had[1] >= 0 && had[1] <= 2;
        // everything is read and checked before the painting on the easel is touched
        const int nl = ok ? h.layers : 0; const size_t N = ok ? (size_t)h.w * h.h : 0; const int parts_ = ok && h.ver >= 2 ? 8 : 1; const size_t M = N * 8 / parts_; std::vector<std::vector<u8>> z(nl * parts_); for (auto& q : z) { if (!ok) break; u32 sz; ok = fread(&sz, 4, 1, f) == 1 && sz < M + M / 8 + 64; if (ok) { q.resize(sz); ok = fread(q.data(), 1, sz, f) == sz; } } fclose(f); if (!ok) return false;
        // Unpacked, a very fine painting can be bigger than the memory at hand. Such a one is checked first and unpacked again, layer by layer.
        std::vector<std::vector<u8>> ls(nl); std::atomic<bool> good(true); const bool huge = N * 8 * nl > 1200000000ull;
        auto layers = [&](int a, int b) { for (int l = a; l < b; l++) ls[l].resize(N * 8); parFor((b - a) * parts_, [&](int q) { const int i = a * parts_ + q; std::vector<u8> pl(M); if (!unpack(z[i], pl.data(), M)) { good = false; return; } u8* d = ls[i / parts_].data(); int k0 = i % parts_, n = parts_ == 8 ? 1 : 8; for (int k = 0; k < n; k++) for (size_t j = 0; j < N; j++) d[j * 8 + k0 + k] = pl[k * N + j]; }); };
        if (huge) for (int l = 0; l < nl && good; l++) { layers(l, l + 1); ls[l] = {}; } else layers(0, nl); if (!good) return false;
        // A sheet of the same size goes on the grid in use. Otherwise the grid is changed to the painting's own, or as near as the card can go.
        const int b0 = h.w / BLKX; const float sheet = b0 / fz; shapeId = h.shape; if (fabsf(sheet / (g_B / g_Z) - 1) > .04f) { int b = tmin(b0, vk.blockMax()); setGrid(fz * b / b0, b, false); }
        if (vk.extraOn) vk.now([&](VkCommandBuffer c) { Renderer::clear(c, vk.extra); }); const int more = layersFor(had[0]); if (more || had[1] > 1) while ((more && !vk.addExtra(more)) || (had[1] > 1 && !vk.addTech(2))) { int b = g_B - (g_B > 64 ? 32 : 8); if (b < 24) fatal("Not enough graphics memory for this painting"); setGrid(fz * b / b0, b, false); }
        if (had[1] == 1 && !vk.techOn && vk.roomy()) vk.addTech(1); if (vk.techOn) vk.now([&](VkCommandBuffer c) { Renderer::clear(c, vk.tech); }); trimSnaps();
        ops.clear(); newCanvas(h.support, h.shape); if (had[1] > 1) vk.addTech(2); ops.clear(); use = h.ver == 5 ? had[0] & 1023 : 0; type = h.type; thin = TYPE[type].thin; med = 0; tilt = h.tilt; studio = h.studio;
        for (int l = 0; l < nl; l++) { if (l >= NLAYER && (l < FTECH ? l - NLAYER >= vk.moreLayers() : !vk.techOn)) { ls[l] = {}; continue; } if (huge) layers(l, l + 1); const bool none = blank(ls[l]); if (!none) for (int k = 0; k < 8; k++) if (Renderer::idle(l, ~(1 << k))) use |= 1 << k; if (b0 != g_B) regrid(ls[l], b0, g_B, h.shape); vk.paintIO(l, ls[l], true); ls[l] = {}; }
        for (int i = 0; i < NTILE; i++) wet[i] = water[i] = true; slot[0].valid = slot[1].valid = false; wakeAll(); reload(true); return true;
    }
};
