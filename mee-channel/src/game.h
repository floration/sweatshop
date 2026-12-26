// game.h - the person in the forest: walking, swinging, sawing, what the wood does back, falling trees, money, saving.
// Drawing the world is in draw.h, words and screens in ui.h.
#pragma once
#include "limbs.h"
#include "swing.h"
#include "audio.h"
#include <future>
#include <chrono>
#include <map>

struct Input { bool key[256], hit[256]; float mdx, mdy, mx, my; bool ldown, lhit, rdown, rhit, moved; int wheel; };
enum Screen { SC_TITLE, SC_PLAY, SC_PAUSE, SC_SHOP, SC_MAP, SC_END, SC_DEV };

struct Live { // a tree somebody has laid hands on: its wood in full detail
    CutTree t; TreeMesh whole, log; IMesh up; GBuf vb[3], ib[3]; u32 cnt[3] = {}, ver = 0; int wi = -1, strokes = 0; bool split = false, touched = false, counted = false; float lying = 0, dust = 0; vec3 dustP = { 0,0,0 }; std::vector<int> around; bool hitPlayer = false, fell = false; float thudCd = 0, brushCd = 0;   // fell: its log has become a Log (logs.h), only the stump is left in here
};
struct Body { Lump b; GBuf vb, ib; u32 cnt = 0; };   // a lump of wood lying about
struct ChipP { vec3 p, v, size, ax; float ang, om, life; int sp; float heart, bk; bool rest; };
struct Puff { vec3 p, v; float r, gr, a, life, t; vec3 c; };
struct LeafP { vec3 p, v; float ph, life, s; vec3 c; };
struct Toast { std::string s; float t; u32 c; int wi = -2, kind = 0, n = 0; float amt = 0; };

struct Game {
    Input in = {}; Renderer* r = 0; Audio* a = 0; Font* fnt = 0; Assets as; World w; FrameIn fi; bool quit = false, wantFull = false, isFull = false; Screen sc = SC_TITLE, back = SC_PLAY; float time = 0, W = 1280, H = 720, S = 1; int sel = 0; char savePath[600] = "";
    // settings
    int setSens = 5, setVol = 8, setHand = 0, setHud = 1, setGfx = GFX_HIGH; bool inSet = false, sure = false, gfxSaved = false;   // setGfx: a line of QUAL in quality.h. gfxSaved: it came out of a save, nobody has to guess
    // progress
    int money = 0, earned = 0, felled = 0, cleared = 0, tool = 0, toolN[T_COUNT] = {}, did[4] = {}; /* felled: trees that are down. cleared: worked up, nothing left. did: limbs, cuts, splits, pieces of firewood */ bool own[I_COUNT] = {}; float edge[T_COUNT] = { 1,1,1,1,1,1 }, purse = 0, fireV = 0, sawV = 0, fuel = 1, playT = 0, doneT = 0; bool finished = false, dirty = false; std::vector<Toast> toasts;
    // player
    vec3 pos = { 0,0,0 }, vel = { 0,0,0 }, eye = { 0,0,0 }, lean = { 0,0,0 }; float yaw = 0, pitch = 0, bob = 0, stepD = 0, shake = 0, hurt = 0, hurtT = 0, black = 1; bool stepL = false; mat3 cam = ident(); std::vector<int> nearT;   // cam: x right, y up, z forward. nearT: trees within a few steps
    // axe
    int haftI = 0; Swing sw; bool swing = false; float blend = 0, tilt = 0.7f, lastTilt = 0.7f, fsx = 0, fsy = 0, drive = 0, mvx = 0, mvy = 0, sharp = 1, embed = 0, embedT = 0, hone = 0, honeX = 0, honeDir = 0, honeAcc = 0; vec3 aimP = { 0,0,0 }, aimF = { 0,0,1 }; int aimW = -1; mat3 axR = ident(); vec3 axO = { 0,0,0 }; bool hasAim = false;
    vec3 hoverP = { 0,0,0 }; int hover = -1; float hoverD = 0; std::string note; float noteT = 0; bool hitOnce = false, chipOnce = false; bool axClear = false, hoverBad = false; float axBack = 0, thumpT = 0;
    // saws
    SawCut cut; SawDrive drv; float slope = 0, rimA = 0, kickT = 0, dustAcc = 0, chainX = 0, pourT = 0, pushT = 0, wedgeT = 0; bool pushing = false, opened = false;
    std::vector<Body> lumps; std::vector<Live*> live; std::future<Live*> pend; int pendW = -1; std::vector<ChipP> chips; size_t chipN = 0; std::vector<Puff> puffs; std::vector<LeafP> leaves; std::vector<int> dropQ; float rushV = 0, nearLeftT = 0; int nearLeft = -1; bool glowOn = false, glowDone = false; /* H: what lies there and still needs work is lit; glowDone: what is finished and waits to be hauled */ int toWork() const { int n = 0; for (const Log* g : logs) n += !g->done; return n; } int toHaul() const { int n = (int)brush.size(); for (const Log* g : logs) n += g->done && g->val > 0 && !g->car; return n; } bool lit(const Log& g) const { return glowDone ? g.done && g.val > 0 && !g.car : !g.done; }
    vec3 sunD = { 0,1,0 }, keep = { 0,0,0 }, slP = { 0,0,0 }, slF = { 0,0,1 }; float keepYaw = 0; int slW = -1;   // keep: where you were when you went to the title. slP: where the last slanted cut started

    // wood on the ground (logs.h). h..: what you look at, a..: what you work on. down: the axe comes from overhead. lcut: the saw is in a log
    std::map<int, Fell> fells; std::vector<Log*> logs; std::vector<Brush> brush; Log *hlog = 0, *aLog = 0; int hMode = LM_NONE, aMode = LM_NONE, hLimb = -1, aLimb = -1; float hY = 0, aY = 0; vec3 hlP = { 0,0,0 }, hA = { 0,0,0 }, hB = { 0,0,0 }, hDir = { 0,0,1 }, aDir = { 0,0,1 }, nearP = { 0,0,0 }; bool down = false, lcut = false; int blows = 0;
    bool hasLimbs(const Log& g) const; float tipOf(const Log& g) const; void dropLog(size_t i); void wakeNear(vec3 p, float R); void clearLogs(); float lieAngle(const WTree& T) const; void startFell(int wi, const mat3& m, vec3 o, float s0, float mul, Live* l); void lieDown(int wi, float mul); void earn(int wi, float amt, int kind, u32 col); float shareOf(const Log& g) const; void settle(Log* g); void clearedCheck(int wi); void crewTake(int wi);
    void hoverLogs(vec3 e, vec3 az); bool logReady(); Kerf& kerfAt(Log& g, float y); void beginLog(); void landLog(); void beginSaw(); void sawLog(float dt, float can); void cutLimb(Fell& f, int g); void shedLimbs(const Fell& f, int g); void dropBrush(size_t i); void finishCut(Log* g, float y); void splitLog(Log* g, float E); void standUp(Log* g); void updateLogs(float dt); void haulLogs(float dt); float logDist(const Log& g) const; void syncLogs(); void drawWood(const std::function<bool(vec3, float)>& seen); void saveLogs(FILE* f) const; bool loadLogs(FILE* f);

    // where rounds get split (station.h). liftG: the round in your arms, on its way up there
    Station st; Log* liftG = 0; float liftT = 0; vec3 liftP = { 0,0,0 }; mat3 liftR = ident(); int stationOwned() const { return own[I_SPLITTER] ? 2 : own[I_BLOCK] ? 1 : 0; }
    Log* onStation() const; float ramDeep(const Log& g) const; bool stationNear(vec3 p) const; bool liftable(const Log& g) const; bool stationRoom(int kind, vec3 p, float yw) const; void poseStation(); void placeStation(); bool stationHit(vec3 q, vec3& n, float& pen) const; void seat(const Log& g, int on, float lx, mat3& R, vec3& p) const; void grab(Log* g); void endLift(); void updateStation(float dt); void ramSplit(Log* g); void stationSound(); void stationSolid(vec3& p) const; void drawStation(const std::function<bool(vec3, float)>& seen); Log* halve(Log* g);

    // getting it to a yard (haul.h)
    Cart car; Yard yards[NYARD]; int haulOwned() const { return own[I_DUMPER] ? 2 : own[I_BARROW] ? 1 : 0; }
    Log* bundleOf(const Brush& q) const; void tieBrush(size_t i); float haulCap() const; float haulPace() const; float waiting() const; int nearYard(vec3 p, float* dist) const; void findYards(); void stowNext(Log* g); void restow(); void poseHaul(); void takeUp(Log* g); void letGo(); void spill(); void updateHaul(float dt); void haulSolid(vec3& p) const; void haulSound(); void drawHaul(const std::function<bool(vec3, float)>& seen);

    // F1, for trying things out (dev.h). None of these switches is saved
    bool devTireless = false, devFast = false, devOpened = false; std::string devNote; void openDev(Screen from); bool stands(int i) const; void devOwn(int i, bool on); void devFell(int i); int devWorkUp(); int devClear(int n, int keepNear); void devRegrow(); void devJump(float d); void devDo(int k); void devMenu();

    float side() const { return setHand ? -1.0f : 1.0f; } bool work() const { return (swing || cut.on) && hasAim; } bool longBar() const { return own[I_LONGBAR]; } int total() const { return (int)w.trees.size(); }
    bool hasTool(int t) const { return t == T_HATCHET || (t == T_AXE && own[I_AXE]) || (t == T_MAUL && own[I_MAUL]) || (t == T_BOW && own[I_BOW]) || (t == T_CROSS && own[I_CROSS]) || (t == T_CHAIN && own[I_CHAIN]); }
    void setTool(int t) { if (!hasTool(t)) return; edge[tool] = sharp; tool = t; sharp = edge[t]; haftI = t == T_MAUL ? 3 : t == T_AXE ? 2 : 0; swing = false; sw.stuck = false; sw.haft = Assets::HAFTS[haftI]; wield(sw, t); sw.th = 0.45f; sw.om = 0; cut.on = lcut = down = false; aLog = 0; embed = 0; drv = SawDrive(); hone = pourT = 0; blend = 0; }
    void init(Renderer* R, Audio* A, Font* F) { r = R; a = A; fnt = F; as.build(); w.build(as); findYards(); setTool(0); home(); }
    void home() { float z = -9; pos = V(World::trailX(z), 0, z); pos.y = w.ground(pos.x, pos.z); yaw = atan2f(World::trailX(z + 6) - pos.x, 6); pitch = 0; vel = V(0, 0, 0); }
    void say(const char* s, float t = 2.6f) { note = s; noteT = t; }
    void snd(int id, float g, float pan = 0, float rate = 1) { if (a) a->play(id, g, pan, rate); }
    void sndAt(int id, float g, vec3 p, float rate = 1) { vec3 d = p - eye; float l = len(d); snd(id, g / (1 + l * 0.05f), dot(norm(d), cam.x) * 0.7f, rate); }

    // ---- money
    void toast(const std::string& s, u32 c) { toasts.insert(toasts.begin(), Toast{ s, 0, c }); if (toasts.size() > 7) toasts.pop_back(); }
    void count(int wi, Live* l) { // a tree is down. l: cut by hand; without it something else knocked it over. It pays once it has been worked up
        WTree& T = w.trees[wi]; if (T.down) return; felled++; dirty = true; if (!l) { lieDown(wi, 1); return; } toolN[tool]++; float mul = 1; if (T.job >= 0) { float off = stakeOff(l); if (off <= 10) { mul = 2; toast(std::string(SPEC[T.d.sp].name) + " on the stake: its wood pays double", rgba(0.98f, 0.55f, 0.18f)); snd(S_GOOD, 0.34f); } else { char b[120]; snprintf(b, sizeof b, "%.0f\x01 OFF THE STAKE. THE BONUS NEEDS 10.", off); say(b, 4); } } mat3 m; vec3 o; l->t.logFrame(m, o); startFell(wi, m, o, l->t.cutY, mul, l);
    }
    float stakeOff(const Live* l) const { const int j = w.trees[l->wi].job; return j < 0 ? 180.0f : fabsf(wrapPi(l->t.bearing() - jobs()[j].stake * DEG)) / DEG; }
    bool buy(int i) { if (own[i] || money < ITEMS[i].price || (i == I_LONGBAR && !own[I_CHAIN])) { snd(S_STUCK, 0.25f); return false; } money -= ITEMS[i].price; own[i] = true; snd(S_CASH, 0.45f); if (ITEMS[i].tool >= 0) { setTool(ITEMS[i].tool); if (i == I_CHAIN || i == I_LONGBAR) fuel = 1; sharp = 1; } if (i == I_BLOCK && !own[I_SPLITTER]) say("F SETS THE BLOCK DOWN WHERE YOU LOOK.", 7); if (i == I_SPLITTER) say("F SETS THE SPLITTER DOWN WHERE YOU LOOK. IT TAKES THE PLACE OF THE BLOCK.", 7); if (i == I_BARROW || i == I_DUMPER) say(i == I_BARROW ? "HOLD E AT FINISHED WOOD: IT GOES INTO THE WHEELBARROW." : "HOLD E AT FINISHED WOOD: IT GOES ONTO THE CARRIER, SAW LOGS TOO.", 7); save(); return true; }

    // ---- cut trees
    inline static bool quick = false;   // pictures and tests only: big trees get oversized strokes, to have one on the ground within seconds
    static Live* makeLive(const TreeDef& d, vec3 p, int wi) { Live* l = new Live(); l->wi = wi; l->t.init(d, p, quick && d.D > 0.9f); int lo[3] = {}, hi[3] = {}; l->whole.build(l->t, 0, lo, hi); upperTrunk(d, l->t.top - l->t.vy * 1.6f, l->up); return l; }
    void adopt(Live* l) { w.trees[l->wi].live = (int)live.size(); live.push_back(l); put(l, 2, l->up); sync(l); }
    void put(Live* l, int k, const IMesh& m) { if (!r) return; r->retire(l->vb[k]); r->retire(l->ib[k]); l->cnt[k] = (u32)m.i.size(); if (m.i.empty()) return; l->vb[k] = r->makeBuf(m.v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); l->ib[k] = r->makeBuf(m.i.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT); memcpy(l->vb[k].p, m.v.data(), m.v.size() * sizeof(Vtx)); memcpy(l->ib[k].p, m.i.data(), m.i.size() * 4); }
    void sync(Live* l) { // new surface after a cut, or two of them once it has parted
        CutTree& t = l->t; if (l->ver == t.version) return; l->ver = t.version; for (const Piece& c : t.pieces) addLump(l, c); t.pieces.clear(); bool sp = !t.breakH.empty(); if (sp && !l->split && l->whole.part == 0) l->log = l->whole; l->whole.build(t, sp ? 1 : 0, t.dirtyLo, t.dirtyHi); put(l, 0, l->whole.all); if (sp) { l->log.build(t, 2, t.dirtyLo, t.dirtyHi); put(l, 1, l->log.all); } l->split = sp; for (int i = 0; i < 3; i++) { t.dirtyLo[i] = 1 << 28; t.dirtyHi[i] = -(1 << 28); }
    }
    void forget(int k) { // let go of a tree's detailed wood
        Live* l = live[k]; clearLumps(l->wi); for (int i = 0; i < 3; i++) if (r) { r->retire(l->vb[i]); r->retire(l->ib[i]); } w.trees[l->wi].live = -1; if (aimW == l->wi) { cut.on = swing = hasAim = false; sw.stuck = false; aimW = -1; } live.erase(live.begin() + k); delete l; for (size_t i = 0; i < live.size(); i++) w.trees[live[i]->wi].live = (int)i;
    }
    bool inView(vec3 p, float R) const { vec3 d = p - eye; float z = dot(d, cam.z), l = len(d); return l < R || z + R > 0.55f * l; }
    void haul(float dt) { // stumps lose their fine detail once you have walked away
        haulLogs(dt); for (size_t i = 0; i < live.size(); i++) { Live* l = live[i]; CutTree& t = l->t; float d = len(t.base - pos); if (t.state == CutTree::STAND && !l->touched) { if (d > 15 + t.d.D * 5 && w.trees[l->wi].live == (int)i) { forget((int)i); return; } continue; }
            if (t.state != CutTree::DOWN || !l->counted) continue; l->lying += dt; if (l->lying > 5 && ((d > 13 + t.d.D * 2 && !inView(t.base, 1 + t.d.D)) || d > 45)) { gone((int)i); return; } }
    }
    void gone(int k) { WTree& T = w.trees[live[k]->wi]; T.stump = live[k]->t.cutY; T.st = 3; forget(k); }
    void trample(vec3 A, vec3 B, float R) { vec3 d = V(B.x - A.x, 0, B.z - A.z); float l2 = tmax(1e-6f, dot(d, d)); for (Prop& p : w.plants) { vec3 q = V(p.p.x - A.x, 0, p.p.z - A.z); float t = clampf(dot(q, d) / l2, 0, 1); q = q - d * t; if (dot(q, q) < R * R) p.s = 0; } }

    // ---- lumps: wood that lost its hold, on its way down or lying where it landed
    void dropLump(size_t i) { if (r) { r->retire(lumps[i].vb); r->retire(lumps[i].ib); } lumps.erase(lumps.begin() + i); }
    void clearLumps(int wi) { for (size_t i = lumps.size(); i-- > 0;) if (wi < 0 || lumps[i].b.wi == wi) dropLump(i); }
    void addLump(Live* l, const Piece& c) {
        if (lumps.size() >= 48) dropLump(0); Body q; q.b.init(l->t, c); q.b.wi = l->wi; if (kickT > 0 && l->wi == aimW) q.b.kick(aimF * -1.5f + V(0, 0.5f, 0), q.b.p + V(0, 0.03f, 0)); /* a sawn notch gets knocked out with the saw */ IMesh m; pieceMesh(l->t, c, m); q.cnt = (u32)m.i.size(); if (r && q.cnt) { q.vb = r->makeBuf(m.v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); q.ib = r->makeBuf(m.i.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT); memcpy(q.vb.p, m.v.data(), m.v.size() * sizeof(Vtx)); memcpy(q.ib.p, m.i.data(), m.i.size() * 4); }
        lumps.push_back(std::move(q)); sndAt(S_SNAP2, clampf(0.15f + c.vol * 30, 0, 0.7f), l->t.base + c.com, clampf(1.4f - c.vol * 8, 0.6f, 1.4f));
    }
    void updateLumps(float dt) {
        auto gr = [&](float x, float z) { return w.ground(x, z); }; for (Body& q : lumps) {
            Lump& b = q.b; vec3 d = b.p - pos; if (hypotf(d.x, d.z) < 0.42f && d.y < 1.0f && len(vel) > 0.5f && dot(vel, V(d.x, 0, d.z)) > 0) { vec3 dv = V(vel.x, 0.3f, vel.z) * (0.5f * tmin(1.0f, 5 / b.m)); if (len(b.v) < len(dv)) b.kick(dv, b.p); } /* feet push small ones aside */
            if (b.rest) continue; int wt = w.trees[b.wi].live; const CutTree* t = wt >= 0 ? &live[wt]->t : 0; int n = tmax(1, (int)(dt * 300 + 0.5f)); b.hitV = 0; for (int i = 0; i < n; i++) b.step(dt / n, t, gr);
            if (b.hitV > 0.8f) { float k = clampf(b.hitV * 0.12f * powf(b.m, 0.3f), 0.04f, 0.6f); sndAt(b.m > 6 ? S_BOOM : S_CHIPFALL, b.m > 6 ? k * 0.6f : k, b.p, clampf(1.5f - b.m * 0.02f, 0.7f, 1.5f)); }
        }
    }
    Live* liveOf(int wi) { if (wi < 0) return 0; WTree& T = w.trees[wi]; if (T.live >= 0) return live[T.live]; if (T.st) return 0; if (pendW == wi && pend.valid()) { Live* l = pend.get(); pendW = -1; adopt(l); return l; } TreeDef d = T.d; Live* l = makeLive(d, T.p, wi); adopt(l); return l; }
    void preload() { // the tree you are walking up to gets carved into voxels on another thread
        if (pend.valid() && pend.wait_for(std::chrono::seconds(0)) == std::future_status::ready) { Live* l = pend.get(); pendW = -1; if (w.trees[l->wi].live < 0 && !w.trees[l->wi].st) adopt(l); else delete l; }
        if (pend.valid() || sc != SC_PLAY) return; int best = -1; float bs = 1e9f; for (int i : nearT) { WTree& T = w.trees[i]; if (T.live >= 0 || T.st) continue; vec3 d = T.p - pos; float l = hypotf(d.x, d.z), c = l > 0.1f ? (d.x * sinf(yaw) + d.z * cosf(yaw)) / l : 1; if (i != hover && (l > 3.4f + T.d.D * 3.5f || c < 0.75f)) continue; float s = i == hover ? -1 : l * (2 - c); if (s < bs) { bs = s; best = i; } }
        if (best >= 0) { TreeDef d = w.trees[best].d; vec3 p = w.trees[best].p; int wi = best; pendW = wi; pend = std::async(std::launch::async, [d, p, wi]() { return makeLive(d, p, wi); }); }
    }

    // ---- saving
    static void wr(FILE* f, const void* p, size_t n) { fwrite(p, 1, n, f); } static bool rd(FILE* f, void* p, size_t n) { return fread(p, 1, n, f) == n; }
    void save() {
        if (!savePath[0]) return; endLift(); char tmp[620]; snprintf(tmp, sizeof tmp, "%s.new", savePath); FILE* f = fopen(tmp, "wb"); if (!f) return; wr(f, "HWD7", 4); saveT = 0; dirty = false; edge[tool] = sharp; const int N = total(); std::vector<u8> st(N); std::vector<u16> mm(N); int fe = felled; std::vector<int> late;
        for (int i = 0; i < N; i++) { const WTree& t = w.trees[i]; bool dn = t.down; float s = t.stump, mul = 1, dir = t.dir; if (t.live >= 0) { const Live* l = live[t.live]; if (l->t.state >= CutTree::GOING) { s = l->t.cutY; if (!dn) { dn = true; dir = l->t.bearing(); if (stakeOff(l) <= 10) mul = 2; late.push_back(i); } } } else if (t.st == 1 && !dn) { dn = true; s = 0.1f + t.d.D * 0.4f; late.push_back(i); }
            if (!late.empty() && late.back() == i) { /* still on its way down: it will lie there by the time you are back */ fe++; WTree q = t; q.dir = dir; Fell fl; fl.init(t.d, i, s); fl.m = rotm(V(sinf(dir), 0, -cosf(dir)), lieAngle(q)); fl.o = t.p + V(0, t.d.D * 0.3f, 0); fl.mul = mul; fells[i] = fl; Log* g = new Log(); g->wi = i; g->s0 = s; g->s1 = fl.yT; logBody(*g, t.d, fl.m, fl.o); logs.push_back(g); } st[i] = !dn ? 0 : t.cleared ? 1 : 2; mm[i] = (u16)clampf(s * 1000, 0, 60000); }
        int s[10] = { setSens, setVol, setHand, setHud | (setGfx + 1) << 1, tool, finished, money, earned, fe, cleared }; wr(f, s, sizeof s); wr(f, toolN, sizeof toolN); wr(f, own, sizeof own); wr(f, edge, sizeof edge); const bool ti = sc == SC_TITLE && dot(keep, keep) > 0.01f; float pp[9] = { ti ? keep.x : pos.x, ti ? keep.z : pos.z, ti ? keepYaw : yaw, ti ? 0.0f : pitch, fuel, playT, purse, fireV, sawV }; wr(f, pp, sizeof pp); wr(f, did, sizeof did); { float q[4] = { (float)this->st.kind, this->st.p.x, this->st.p.z, this->st.yaw }; wr(f, q, sizeof q); float c[5] = { (float)car.kind, car.on ? 1.0f : 0.0f, car.p.x, car.p.z, car.yaw }; wr(f, c, sizeof c); } wr(f, &N, 4); wr(f, st.data(), N); wr(f, mm.data(), N * 2); saveLogs(f); for (int i : late) { fells.erase(i); delete logs.back(); logs.pop_back(); }
        int n = 0; for (Live* l : live) if (l->touched && l->t.state == CutTree::STAND) n++; wr(f, &n, 4);
        for (Live* l : live) { if (!l->touched || l->t.state != CutTree::STAND) continue; CutTree& t = l->t; int h[4] = { l->wi, l->strokes, (int)t.kerfs.size(), (int)t.g.size() }; wr(f, h, sizeof h); wr(f, t.kerfs.data(), t.kerfs.size() * 4); wr(f, t.snapped.data(), t.snapped.size());
            std::vector<u8> o; for (size_t i = 0; i < t.g.size();) { size_t j = i; while (j < t.g.size() && t.g[j] == t.g[i] && j - i < 65535) j++; u16 c = (u16)(j - i); o.push_back(t.g[i]); o.push_back(c & 255); o.push_back(c >> 8); i = j; } u32 z = (u32)o.size(); wr(f, &z, 4); wr(f, o.data(), z); }
        bool good = !ferror(f); fclose(f); if (good) MoveFileExA(tmp, savePath, MOVEFILE_REPLACE_EXISTING);
    }
    float saveT = 0;   // saved soon after every tree, and every few minutes while you work on a big one
    void autosave(float dt) { saveT += dt; size_t big = 0; for (Live* l : live) if (l->touched && l->t.state == CutTree::STAND) big += l->t.g.size(); if ((dirty ? saveT > (big > 20000000 ? 90 : 12) : saveT > 180) && sc == SC_PLAY && !swing && !sw.stuck && !cut.on) save(); }
    bool load() {
        if (!savePath[0]) return false; FILE* f = fopen(savePath, "rb"); if (!f) return false; char m[4]; int s[10] = {}; float pp[9] = {}; auto keepOld = [&]() { char o[640]; snprintf(o, sizeof o, "%s.old", savePath); CopyFileA(savePath, o, TRUE); }; if (!rd(f, m, 4) || memcmp(m, "HWD", 3)) { fclose(f); return false; }
        if (m[3] == '2' || m[3] == '3') { // from when there were eight trees: the settings carry over, and the old file is kept next to the new one
            if (rd(f, s, 16)) { setSens = clampi(s[0], 1, 10); setVol = clampi(s[1], 0, 10); setHand = s[2] & 1; setHud = s[3] & 1; } fclose(f); keepOld(); return false; }
        int N = 0; bool ok; if (m[3] == '4') { // before trees had to be worked up: five tools and seven things in the catalog. What was down then counts as cleared
            static const int IT[7] = { I_AXE, I_BOOTS, I_BOW, I_WEDGES, I_CROSS, I_CHAIN, I_LONGBAR }, TL[5] = { T_HATCHET, T_AXE, T_BOW, T_CROSS, T_CHAIN }; int tn[5]; bool ow[7]; float ed[5]; ok = rd(f, s, 36) && rd(f, tn, sizeof tn) && rd(f, ow, sizeof ow) && rd(f, ed, sizeof ed) && rd(f, pp, 24); if (ok) { for (int i = 0; i < 5; i++) { toolN[TL[i]] = tn[i]; edge[TL[i]] = ed[i]; } for (int i = 0; i < 7; i++) own[IT[i]] = ow[i]; s[4] = TL[clampi(s[4], 0, 4)]; } }
        else { // '5': before there was anything to split on, nine things in the catalog. '6': before wood had to be hauled, eleven
            static const int IT6[11] = { I_AXE, I_BLOCK, I_BOOTS, I_MAUL, I_BOW, I_WEDGES, I_CROSS, I_CHAIN, I_SPLITTER, I_LONGBAR, I_CREW }; const bool was6 = m[3] == '6'; bool o6[11] = {}; float cq[5] = {};
            static const int IT[9] = { I_AXE, I_BOOTS, I_MAUL, I_BOW, I_WEDGES, I_CROSS, I_CHAIN, I_LONGBAR, I_CREW }; const bool was5 = m[3] == '5'; bool ow[9] = {}; float q[4] = {}; ok = (was5 || was6 || m[3] == '7') && rd(f, s, sizeof s) && rd(f, toolN, sizeof toolN) && (was5 ? rd(f, ow, sizeof ow) : was6 ? rd(f, o6, sizeof o6) : rd(f, own, sizeof own)) && rd(f, edge, sizeof edge) && rd(f, pp, sizeof pp) && rd(f, did, sizeof did) && (was5 || rd(f, q, sizeof q)) && (was5 || was6 || rd(f, cq, sizeof cq)); if (was5) for (int i = 0; i < 9; i++) own[IT[i]] = ow[i]; if (was6) for (int i = 0; i < 11; i++) own[IT6[i]] = o6[i]; car = Cart(); car.kind = clampi((int)cq[0], 0, 2); car.on = cq[1] > 0.5f; car.p = V(cq[2], 0, cq[3]); car.yaw = cq[4];
            this->st = Station(); if (ok && q[0] > 0.5f) { this->st.kind = q[0] > 1.5f ? 2 : 1; this->st.p = V(q[1], 0, q[2]); this->st.yaw = q[3]; poseStation(); } }
        ok = ok && rd(f, &N, 4) && N == total(); std::vector<u8> st(ok ? N : 0); std::vector<u16> mm(ok ? N : 0); ok = ok && rd(f, st.data(), N) && rd(f, mm.data(), N * 2) && (m[3] == '4' || loadLogs(f)); if (!ok) { fclose(f); keepOld(); newGame(); return false; } purse = pp[6]; fireV = pp[7]; sawV = pp[8]; cleared = 0;
        setSens = clampi(s[0], 1, 10); setVol = clampi(s[1], 0, 10); setHand = s[2] & 1; setHud = s[3] & 1; if (s[3] >> 1 > 0) { setGfx = clampi((s[3] >> 1) - 1, 0, GFX_COUNT - 1); gfxSaved = true; } /* saves from before the setting have nothing there */ finished = s[5] != 0; money = tmax(0, s[6]); earned = s[7]; felled = 0; fuel = clampf(pp[4], 0, 1); playT = pp[5]; for (int i = 0; i < N; i++) { WTree& t = w.trees[i]; t.down = st[i] != 0; if (t.down) { t.st = 3; t.stump = mm[i] / 1000.0f; felled++; t.lies = fells.count(i) > 0; t.cleared = !t.lies; cleared += t.cleared; } } sharp = edge[0]; tool = 0; setTool(clampi(s[4], 0, T_COUNT - 1));
        int n = 0; ok = rd(f, &n, 4); for (int i = 0; ok && i < n; i++) { int h[4]; if (!rd(f, h, sizeof h) || h[0] < 0 || h[0] >= N || h[2] < 0 || h[2] > 4000) break; Live* l = new Live(); WTree& T = w.trees[h[0]]; l->wi = h[0]; l->t.init(T.d, T.p); CutTree& t = l->t; u32 z = 0; t.kerfs.resize(h[2]); ok = h[3] == (int)t.g.size() && !T.st && T.live < 0 && rd(f, t.kerfs.data(), h[2] * 4) && rd(f, t.snapped.data(), t.snapped.size()) && rd(f, &z, 4) && z < 200000000; if (!ok) { delete l; break; }
            std::vector<u8> o(z); ok = rd(f, o.data(), z); size_t p = 0; for (size_t j = 0; j + 2 < o.size() && ok; j += 3) { size_t c = o[j + 1] | o[j + 2] << 8; for (size_t e = 0; e < c && p < t.g.size(); e++) t.g[p++] = o[j]; }
            l->strokes = h[1]; l->touched = true; t.reloaded(); int lo[3] = {}, hi[3] = {}; l->whole.build(t, 0, lo, hi); upperTrunk(T.d, t.top - t.vy * 1.6f, l->up); t.dirtyAll(); adopt(l); }
        fclose(f); pos = keep = V(pp[0], w.ground(pp[0], pp[1]), pp[1]); yaw = keepYaw = pp[2]; pitch = pp[3]; chipOnce = felled > 0; hitOnce = chipOnce || !live.empty(); return true;
    }
    bool begun() const { return felled > 0 || money > 0 || hitOnce; }
    void newGame() { clearLumps(-1); clearLogs(); st = Station(); cleared = 0; purse = fireV = sawV = 0; memset(did, 0, sizeof did); while (!live.empty()) forget((int)live.size() - 1); if (pend.valid()) { delete pend.get(); pendW = -1; } for (WTree& t : w.trees) { t.live = -1; t.st = 0; t.ang = t.om = 0; t.down = t.lies = t.cleared = false; t.stump = 0; } money = earned = felled = 0; finished = false; doneT = playT = 0; fuel = 1; memset(own, 0, sizeof own); memset(toolN, 0, sizeof toolN); for (float& e : edge) e = 1; sharp = 1; chips.clear(); chipN = 0; puffs.clear(); toasts.clear(); hitOnce = chipOnce = false; sw = Swing(); tool = 0; setTool(0); home(); }

    // ---- one blow lands
    void chipSpawn(const Chip& c, vec3 base, int sp, float heart) { ChipP p; p.p = base + c.p; p.v = c.v; p.size = c.size; p.ax = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))); p.ang = rnd(0, 6); p.om = rnd(-16, 16); p.life = 0; p.sp = sp; p.heart = heart; p.bk = rnd() < 0.3f; p.rest = false; if (chips.size() < 1400) chips.push_back(p); else chips[chipN++ % 1400] = p; }
    void puff(vec3 p, vec3 v, float r0, float gr, float al, float life, vec3 c) { if (puffs.size() < 400) puffs.push_back({ p, v, r0, gr, al, life, 0, c }); }
    void land() {
        if (down) { landLog(); return; } float E = sw.energy(), sp0 = sw.speed(); Live* l = liveOf(aimW); vec3 v, e; frameOf(tilt, v, e); if (!l || l->t.state >= CutTree::FREE || l->t.tilt() > 0.14f) { sw.rebound(1.0f); return; }
        if (sp0 < 1.6f) { sw.rebound(0.4f); snd(S_CHIPFALL, 0.12f); return; } CutTree& t = l->t; const Species& s = SPEC[t.d.sp]; float tired = 1 - smooth(0.0f, 0.5f, sw.wind); vec3 P = aimP - t.base + V(0, rnd(-1, 1) * 0.022f * tired, 0) + e * (rnd(-1, 1) * 0.02f * tired); t.bitW = tool == T_AXE ? 0.062f : 0.045f; Strike q = t.strike(P, v, E, sharp, false, setHand ? -1 : 1, sw.haft); l->strokes++; l->touched = hitOnce = true; if (!q.hit) { sw.rebound(0.6f); return; }
        if (q.haft) { thump(clampf(E / 70, 0.3f, 1)); if (q.depth < 0.004f) { sw.rebound(1.6f); return; } }
        for (Body& b : lumps) { float dd = len(b.b.p - (t.base + q.p)); if (b.b.wi != l->wi || dd > 2) continue; b.b.rest = false; b.b.still = b.b.age = 0; if (dd < 0.40f && len(b.b.v) < 1) { vec3 out = norm(V(-v.x, 0, -v.z) + e * rnd(-0.6f, 0.6f)); b.b.kick((out * 1.6f + V(0, 1.0f, 0)) * tmin(1.0f, 4 / b.b.m), t.base + q.p); } } // the blow shakes loose what lies in the cut
        aimP = t.base + q.p; embed = q.depth / t.scale; embedT = 0; lastTilt = tilt; float hard = s.cutP / 30, big = smooth(0.35f, 1.6f, t.d.D), g = clampf(0.22f + E / 130, 0.2f, 0.75f), rate = clampf(1.32f - t.d.D * 0.45f, 0.72f, 1.35f) * rnd(0.95f, 1.05f); sharp = tmax(0.12f, sharp - 0.0042f * hard); vec3 wp = t.base + q.p; shake = tmin(1.0f, shake + 0.10f + E * 0.0022f);
        if (q.glance) { snd(S_GLANCE, 0.32f); sw.rebound(2.2f); say("GLANCED OFF. HIT IT SQUARER."); }
        else {
            snd(rnd() < 0.5f ? S_CHOP : S_CHOP2, g * (1 - big * 0.4f), 0, rate); if (big > 0.05f) snd(S_CHOPBIG, g * big, 0, rnd(0.9f, 1.1f)); if (q.vol > 2e-5f) { snd(S_CHIP, clampf(0.18f + q.vol * 400, 0, 0.6f), 0, rnd(0.8f, 1.15f) / (1 + big * 0.4f)); chipOnce = true; }
            if (q.stuck) { sw.stick(q.depth / t.scale); snd(S_STUCK, 0.35f); if (l->strokes > 2 || felled) say("STUCK. PULL BACK TO ROCK IT LOOSE.", 1.8f); } else sw.rebound(q.vol > 1e-5f ? 0.6f : 1.3f);
        }
        if (q.ground > 0) { sharp = tmax(0.12f, sharp - 0.14f); say("HIT THE DIRT. THAT DULLS THE EDGE."); puff(wp, V(0, 0.5f, 0), 0.1f, 0.5f, 0.5f, 1.2f, V(0.4f, 0.3f, 0.2f)); } else if (q.wide && !q.stuck && l->strokes > 3) say("CUTS TOO FAR APART. MAKE THEM MEET.");
        float rel = 1 - len(V(q.p.x, 0, q.p.z)) / (t.d.D * 0.5f); for (const Chip& c : q.chips) chipSpawn(c, t.base, t.d.sp, smooth(0.15f, 0.35f, rel + rnd(-0.1f, 0.1f))); puff(wp, norm(eye - wp) * 0.5f + V(0, 0.2f, 0), 0.05f, 0.35f, 0.16f, 0.7f, V(0.85f, 0.72f, 0.52f)); dullNote();
    }
    void dullNote() { if (sharp < 0.4f && noteT <= 0) say(tool <= T_MAUL ? "THE EDGE IS DULL. HOLD R AND RUB THE MOUSE BACK AND FORTH." : "THE TEETH ARE DULL. HOLD R AND RUB THE MOUSE BACK AND FORTH.", 3.5f); }
    // the way the bit travels and which way the haft points, for a tilt
    // A right-hander's axe comes round from the right, so the bit travels forward and to the left, and the haft points back to hands that are left of the cut
    // On the ground it comes from overhead, straight down, with the haft toward you
    void frameOf(float tl, vec3& v, vec3& e) const { if (down) { v = aimF * -0.174f - V(0, 0.985f, 0); e = aimF * -0.985f + V(0, 0.174f, 0); return; } vec3 rt = cross(aimF, V(0, 1, 0)) * side(), vh = norm(aimF * 0.985f - rt * 0.174f); e = norm(rt * -0.985f - aimF * 0.174f); v = vh * cosf(tl) - V(0, 1, 0) * sinf(tl); }

    // where the axe is in a swing: the whole of it turns about a point behind the hands
    void axePose(float th, mat3& R1, vec3& O1) const { vec3 v, e; frameOf(tilt, v, e); float Lp = sw.reach(); vec3 P = aimP + v * embed, C = P + e * Lp, k = -cross(v, e); R1.x = rotv(e, k, th); R1.z = rotv(v, k, th); R1.y = cross(R1.z, R1.x); O1 = C - R1.x * Lp + V(0, 0.20f * smooth(0.1f, 2.2f, th), 0); if (down) O1 += cross(aimF, V(0, 1, 0)) * (side() * 0.30f * smooth(0.35f, 1.35f, th)); /* it goes up past the shoulder, not through your face */ }
    // Is the axe in wood? Haft against every tree in reach; the head too, except against the tree it is meant for
    bool axeInWood(const mat3& R1, vec3 O1, int target) const {
        for (int i : nearT) { const WTree& T = w.trees[i]; float dx = T.p.x - O1.x, dz = T.p.z - O1.z, far0 = T.d.D * 0.8f + sw.haft + 0.3f; if (T.st || dx * dx + dz * dz > far0 * far0) continue; const CutTree* c = T.live >= 0 ? &live[T.live]->t : 0; if (c && (c->state >= CutTree::FREE || c->tilt() > 0.14f)) continue;
            auto in = [&](vec3 q) { q = q - T.p; if (c && q.y < c->top) return q.y > c->y0 && c->solid(q); float a = atan2f(q.z, q.x); return q.y > 0 && q.y < T.d.H && q.x * q.x + q.z * q.z < powf(trunkRadius(T.d, a, q.y), 2); };
            for (float x = 0.07f; x < sw.haft; x += 0.015f) if (in(O1 + R1.x * x + R1.z * (haftZ(sw.haft, x) + 0.017f))) return true; if (i != target) for (int k = 0; k < 6; k++) if (in(O1 + R1.x * (k & 1 ? 0.035f : -0.035f) + R1.z * (-0.01f - (k / 2) * 0.075f))) return true; }
        return false;
    }
    void thump(float k) { if (thumpT > 0) return; thumpT = 0.25f; snd(S_STUCK, 0.25f + 0.30f * k, 0, rnd(0.62f, 0.72f)); snd(S_GLANCE, 0.10f * k, 0, 0.55f); shake = tmin(1.0f, shake + 0.12f + 0.25f * k); say("THE HANDLE HIT WOOD. STEP ROUND, OR OPEN THE CUT WIDER.", 2.2f); }
    void updateSwing(float dt) {
        thumpT = tmax(0.0f, thumpT - dt);
        bool press = in.lhit && sc == SC_PLAY && !in.key['R'], hold = in.ldown && sc == SC_PLAY && !in.key['R'];
        if (press && !swing && sw.stuck) { swing = true; axClear = false; fsx = fsy = 0; sw.peak = 0; }
        else if (press && !swing && hlog) { if (logReady()) { beginLog(); swing = true; sw.th = 0.45f; sw.om = 0; axClear = false; fsx = fsy = 0; sw.peak = 0; } }
        else if (press && !swing && hover >= 0 && tool == T_MAUL) say("THE MAUL ONLY SPLITS ROUNDS. TAKE THE AXE.", 2.4f);
        else if (press && !swing) { swing = true; down = false; aLog = 0; hasAim = hover >= 0; aimW = hover; aimF = V(sinf(yaw), 0, cosf(yaw)); aimP = hasAim ? hoverP : eye + cam.z * 1.2f; if (hasAim) liveOf(hover); if (!sw.stuck) { sw.th = 0.45f; sw.om = 0; } axClear = false; fsx = fsy = 0; tilt = lastTilt; sw.peak = 0; }
        if (!hold && !sw.stuck && swing && (sw.th > 0.9f || sw.om > -2 || !in.ldown)) { if (!(sw.om < -3 && sw.th < 1.6f)) swing = false; }
        float want = 0; if (swing && hold) { // the mouse says how hard the arms pull; the head decides how fast it follows
            float K = 0.00020f * (0.45f + setSens * 0.11f), back = down && fabsf(mvy) > fabsf(mvx) ? mvy : mvx * side(), sp = sqrtf(mvx * mvx + mvy * mvy); want = back > 0 ? clampf(back * K * 2.2f, 0, 1) : -clampf(tmax(-back, sp * 0.8f) * K * 1.8f, 0, 1); if (fabsf(back) < 60 && sp < 90) want = 0;
            if (down) {} else if (back < -120) { fsx += -back * dt; fsy += mvy * dt; } else if (back > 120 && sw.th < 1.0f) fsx = fsy = 0;
            if (fsx > 25) { float an = atan2f(fsy, fsx) / DEG, s = an < 0 ? -1.0f : 1.0f, m = fabsf(an), q = m < 10 ? 0 : m < 34 ? (m - 10) / 24 * 45 : tmin(58.0f, 45 + (m - 34) * 0.35f); float tt = s * q * DEG; tt = clampf(tt, -30 * DEG, 58 * DEG); tilt += (tt - tilt) * tmin(1.0f, dt * 26); }
        }
        drive += (want - drive) * tmin(1.0f, dt / 0.028f); sw.tilt = down ? 30 * DEG : tilt; /* overhead the upper hand slides up to the head and takes half the weight */ bool was = sw.stuck; int n = tmax(1, (int)(dt * 480 + 0.5f)); if (swing || sw.stuck) for (int i = 0; i < n; i++) {
            float th0 = sw.th; bool in0 = sw.step(dt / n, drive); if (in0 && hasAim) { land(); axClear = false; break; } if (in0 && sw.th < -0.7f) sw.rebound(1.0f); if (sw.stuck || embed > 0.001f) continue;
            mat3 R1; vec3 O1; axePose(sw.th, R1, O1); bool tch = axeInWood(R1, O1, aimW); if (!tch) { axClear = true; continue; } if (!axClear) continue; /* it started out in there: let it come free first */
            float sp0 = sw.speed(); sw.th = th0; if (sp0 < 1.6f) { sw.om = 0; continue; } /* wood stops the handle dead, and the blow goes into your hands */
            thump(clampf(sw.energy() / 70, 0.2f, 1)); if (sw.om < 0 && hasAim) if (Live* l = liveOf(aimW)) { l->strokes++; l->touched = true; } sw.om *= -0.22f; sw.wind = tmax(0.0f, sw.wind - 0.02f);
        }
        if (was && !sw.stuck) { snd(S_FREE, 0.30f, 0, rnd(0.9f, 1.1f)); embed = 0; fsx = fsy = 0; }
        embedT += dt; if (!sw.stuck && embedT > 0.09f) embed = approach(embed, 0, dt * 0.6f); blend = approach(blend, swing || sw.stuck ? 1.0f : 0.0f, dt * 6.0f); if (a) a->whoosh = swing ? clampf((sw.speed() - 3) / 9, 0, 1) : 0;
    }

    // ---- saws. The mouse goes back and forth, the blade follows as fast as arms can; the chainsaw only wants to be held and leaned on
    void updateSaw(float dt) {
        const bool ctl = sc == SC_PLAY && hurtT <= 0, ch = tool == T_CHAIN, hold = in.ldown && ctl && !in.key['R'] && !st.run && !liftG; kickT = tmax(0.0f, kickT - dt); if (ctl && in.hit['Q'] && !cut.on) { slope = slope > 0 ? 0 : 40 * DEG; snd(S_TICK, 0.25f); say(slope > 0 ? "SLANTED CUT, DOWN INTO THE TREE." : "LEVEL CUT.", 1.6f); }
        if (in.lhit && hold && !cut.on && hlog) { if (ch && fuel <= 0) say("OUT OF FUEL. HOLD R TO FILL IT UP."); else if (logReady()) beginSaw(); }
        else if (in.lhit && hold && !cut.on && hover >= 0) { down = lcut = false; aLog = 0;
            if (ch && fuel <= 0) say("OUT OF FUEL. HOLD R TO FILL IT UP."); else if (Live* l = liveOf(hover)) { aimW = hover; aimF = V(sinf(yaw), 0, cosf(yaw)); aimP = hoverP; hasAim = true; if (slope > 0) { if (slW == hover && len(hoverP - slP) < 0.06f && dot(aimF, slF) > 0.95f) { aimP = slP; aimF = slF; } else opened = false; slW = hover; slP = aimP; slF = aimF; } /* carry on in the slit you began */
                int hd = setHand ? -1 : 1; if (ch) { vec3 q = aimP - l->t.base; float off = dot(q, cross(aimF, V(0, 1, 0))); if (l->t.d.D > (longBar() ? 1.40f : 0.55f) && fabsf(off) > l->t.d.D * 0.12f) hd = off > 0 ? 1 : -1; } /* a bar that doesn't reach across goes in from the side you aim at */ cut.start(l->t, aimP - l->t.base, aimF, slope, tool, longBar(), hd); drv.x = drv.v = drv.run = 0; drv.lean = 0.30f; rimA = l->t.d.D * 0.4f; }
        }
        Live* l = cut.on && aimW >= 0 && w.trees[aimW].live >= 0 ? live[w.trees[aimW].live] : 0; if (!cut.on) lcut = false; if (lcut && (!hold || !aLog || (ch && fuel <= 0))) cut.on = lcut = false; if (cut.on && !lcut && (!hold || !l || l->t.state >= CutTree::FREE || l->t.tilt() > 0.14f || (ch && fuel <= 0))) { cut.on = false; l = 0; }
        float grab = l ? cut.squeeze(l->t) : 0, can = 0;
        if (ch) { bool gas = hold && fuel > 0, st = drv.stalled; can = drv.chain(dt, gas, in.key['W'] && cut.on, in.key['S'] && cut.on, l || lcut ? cut.chord : 0, grab, longBar()); if (gas) { fuel = tmax(0.0f, fuel - dt / FUEL_SECS); if (fuel <= 0) say("OUT OF FUEL. HOLD R TO FILL IT UP.", 4); } if (drv.stalled && !st) { snd(S_STUCK, 0.4f, 0, 0.7f); say("THE CHAIN STOPPED. LET GO, AND DON'T LEAN ON IT SO HARD.", 3); } chainX = fmodf(chainX + drv.c * dt * 20, 0.019f); if (cut.on) shake = tmax(shake, 0.10f + 0.10f * drv.c); }
        else { float K = 0.00080f * (0.45f + setSens * 0.11f), want = l || lcut ? clampf((lcut && fabsf(mvy) > fabsf(mvx) ? mvy : mvx * side()) * K, -1, 1) : 0; if (fabsf(want) < 0.06f) want = 0; can = drv.hand(dt, want, cut.on ? cut.k : sawKind(tool, false), l || lcut ? cut.chord : 0, sharp, sw.wind, grab); sw.wind = tmax(0.0f, sw.wind - fabsf(drv.v) * dt * sawTires(tool)); }
        if (lcut) sawLog(dt, can);
        if (l) {
            CutTree& t = l->t; const Species& s = SPEC[t.d.sp]; std::vector<int> rel; float vol = 0; int lv = l->t.state; SawCut::Why y = cut.advance(t, can * 30 / s.cutP, dt, grab, &rel, &vol); if (cut.area > 0) { l->touched = hitOnce = true; if (!ch) sharp = tmax(0.12f, sharp - cut.area * (tool == T_CROSS ? 0.10f : 0.45f)); l->dust += cut.area * 0.012f; if (l->dust < 1e-4f || dot(l->dustP, l->dustP) < 1e-6f) l->dustP = aimP - t.base - aimF * 0.12f; } if (cut.chord > 0 && cut.a1 > -9) rimA = cut.a1; if (vol > 2e-5f) { kickT = 0.3f; if (slope > 0) opened = true; }
            vec3 rim = t.base + cut.P + cut.d * cut.s + cut.e * (rimA + 0.02f); dustAcc += cut.area * (ch ? 9000 : 7000); for (int k = 0; dustAcc > 1 && k < 6; k++) { dustAcc -= 1; Chip c; c.p = rim - t.base - cut.d * rnd(0, 0.10f) + V(0, -0.01f, 0); c.v = ch ? cut.e * rnd(1.5f, 4.5f) - cut.d * rnd(0, 1.2f) + V(0, rnd(-1.5f, 0.6f), 0) : cut.e * rnd(-0.2f, 0.5f) - cut.d * rnd(0, 0.4f); float z = rnd(0.7f, 1.3f) * (ch ? 0.0075f : 0.0045f); c.size = V(z, z * 1.6f, z * 0.5f); chipSpawn(c, t.base, t.d.sp, smooth(0.10f, 0.35f, cut.s / tmax(t.d.D, 0.05f) + 0.5f)); } dustAcc = tmin(dustAcc, 4.0f); if (cut.area > 0 && rnd() < dt * (ch ? 7 : 1.5f)) puff(rim, cut.e * (ch ? 0.9f : 0.1f) + V(0, 0.1f, 0), 0.05f, 0.30f, 0.12f, 1.0f, V(0.85f, 0.72f, 0.52f));
            if (cut.reachShort && t.state == CutTree::STAND && noteT <= 0 && y == SawCut::THROUGH) say("THE BAR DOESN'T REACH ACROSS. AIM AT THE OTHER EDGE OF THE TRUNK, OR WALK ROUND.", 3); (void)lv;
            if (y == SawCut::THROUGH) { cut.on = false; if (t.state == CutTree::STAND && !cut.reachShort) say("CUT RIGHT THROUGH. GIVE IT A PUSH WITH THE RIGHT BUTTON.", 3); }
            else if (y == SawCut::MET) { cut.on = false; slope = 0; if (opened) { snd(S_CHOP2, 0.4f, 0, 0.8f); say("THE NOTCH IS OPEN. NOW THE BACK CUT, FROM THE OTHER SIDE AND A LITTLE HIGHER.", 4); } else say("THE TWO CUTS DON'T MEET YET. TAKE THE LEVEL ONE DEEPER.", 3); }
            else if (y == SawCut::SHALLOW) { if (noteT <= 0) say("THE FRAME IS IN THE WAY. SAW FROM THE OTHER SIDE.", 2.5f); } else if (y == SawCut::SHORT) { if (noteT <= 0) say("TOO THICK FOR THIS SAW.", 2.5f); }
            else if (y == SawCut::DIRT) { cut.on = false; sharp = tmax(0.12f, sharp - 0.2f); say("INTO THE DIRT. THAT DULLS THE TEETH."); } else if (y == SawCut::PINCHED && noteT <= 0) { snd(S_STUCK, 0.3f); say(own[I_WEDGES] ? "THE CUT IS CLOSING ON THE SAW. DRIVE A WEDGE IN: RIGHT BUTTON." : "THE CUT IS CLOSING ON THE SAW. PUSH WITH THE RIGHT BUTTON, OR SAW FROM THE OTHER SIDE.", 3); } if (!ch) dullNote();
        }
        blend = approach(blend, cut.on ? 1.0f : 0.0f, dt * 5.0f); embed = 0; if (a) { a->whoosh = 0; a->sawBig = tool == T_CROSS; a->sawV = ch || !cut.on ? 0.0f : clampf(fabsf(drv.v) / 1.3f, 0, 1); a->sawBite = cut.area > 0 ? 1.0f : 0.0f; a->eng = drv.c; a->engOn = ch && (fuel > 0 || drv.c > 0.05f) ? 1.0f : 0.0f; a->engLoad = cut.on && cut.area > 0 ? 1.0f : 0.0f; }
    }
    void updateTool(float dt) {
        float k = 1 / tmax(dt, 0.002f); mvx += (in.mdx * k - mvx) * tmin(1.0f, dt / 0.022f); mvy += (in.mdy * k - mvy) * tmin(1.0f, dt / 0.022f); const bool ctl = sc == SC_PLAY && hurtT <= 0; if (liftG) in.lhit = false; /* your hands are full */ updateHaul(dt); updateStation(dt);
        if (ctl && !swing && !sw.stuck && !cut.on && !liftG) { for (int i = 0; i < T_COUNT; i++) if (in.hit['1' + i]) { if (hasTool(i)) { if (i != tool) { setTool(i); snd(S_TICK, 0.25f); say(TOOLNAME[i], 1.2f); } } else say("YOU DON'T OWN THAT YET. TAB OPENS THE CATALOG.", 2); } if (in.wheel) { int t = tool; for (int i = 0; i < T_COUNT; i++) { t = (t + (in.wheel > 0 ? T_COUNT - 1 : 1)) % T_COUNT; if (hasTool(t)) break; } if (t != tool) { setTool(t); snd(S_TICK, 0.25f); say(TOOLNAME[t], 1.2f); } } }
        if (ctl && in.rhit && hlog && !liftG && (hMode == LM_STAND || (hMode == LM_SPLIT && !hlog->on)) && !swing && !sw.stuck && !cut.on) grab(hlog);
        if (tool <= T_MAUL) { updateSwing(dt); if (a) a->sawV = a->engOn = a->eng = a->engLoad = 0; } else updateSaw(dt); stationSound(); haulSound();
        // breath comes back, faster when you stand still
        sw.wind = tmin(1.0f, sw.wind + dt * (swing || cut.on ? 0.055f : 0.12f)); if (a) a->breath = clampf(1.25f - sw.wind * 1.25f, 0, 1);
        // leaning on the trunk with both hands, or hitting a wedge
        for (Live* l : live) l->t.pushN = 0; pushing = false; wedgeT = tmax(0.0f, wedgeT - dt); int on = cut.on ? aimW : hover; if (ctl && on >= 0 && !swing) { WTree& T = w.trees[on]; Live* l = T.live >= 0 ? live[T.live] : 0; vec3 q = T.p - pos; float dir = atan2f(q.z, q.x);
            if (in.rhit && own[I_WEDGES] && T.d.D > 0.25f && l && !l->t.kerfs.empty()) { if (driveWedge(l->t, dir + PI)) { wedgeT = 0.35f; l->touched = true; snd(S_WEDGE, 0.45f, 0, rnd(0.94f, 1.06f)); shake = tmin(1.0f, shake + 0.25f); sw.wind = tmax(0.0f, sw.wind - 0.03f); } else if (l->t.ratio > 0.1f) say("A WEDGE NEEDS A BACK CUT ON THIS SIDE, LEVEL WITH THE NOTCH OR A HAND HIGHER.", 3); }
            float push = 0; if (in.rdown && wedgeT <= 0) { push = 380 * (0.5f + 0.5f * sw.wind); pushing = true; sw.wind = tmax(0.0f, sw.wind - dt * 0.10f); } else if (cut.on && T.d.D < 0.30f) push = 120; /* a hand on a thin trunk while the saw goes through */ if (push > 0 && !l) { if (in.rhit) say(T.d.D < 0.3f ? "IT STANDS FIRM. CUT FIRST." : "THAT ONE WON'T MOVE.", 1.6f); } if (push > 0 && l) { l->t.pushN = push; l->t.pushDir = cut.on ? atan2f(aimF.z, aimF.x) : dir; } } pushT = approach(pushT, pushing ? 1.0f : 0.0f, dt * 6);
        // sharpening: same motion, other tool. The chainsaw drinks instead
        if (in.key['R'] && ctl && !sw.stuck && !cut.on) {
            hone = approach(hone, 1, dt * 4); if (tool == T_CHAIN) { if (fuel < 0.98f && hone > 0.9f) { if (pourT == 0) { if (money < (int)FUEL_PRICE) { if (noteT <= 0) say("NO MONEY FOR FUEL. THE OTHER SAWS RUN ON BREAKFAST.", 3); } else { snd(S_POUR, 0.35f); pourT = 0.001f; } } else { pourT += dt; if (pourT > 2.1f) { money -= (int)FUEL_PRICE; fuel = 1; pourT = 0; char b[80]; snprintf(b, sizeof b, "FULL TANK, $%d.", (int)FUEL_PRICE); say(b, 1.6f); dirty = true; } } } }
            else { float mv = in.mdx * 0.004f; honeX = clampf(honeX + mv, -1, 1); honeAcc += fabsf(mv); if (mv * honeDir < 0 || fabsf(honeX) >= 0.999f) { if (honeAcc > 0.7f && hone > 0.7f) { snd(S_HONE, 0.24f, 0, rnd(0.9f, 1.15f)); if (sharp < 1) { sharp = tmin(1.0f, sharp + 0.075f); if (sharp >= 1) say("SHARP.", 1.4f); } } if (honeAcc > 0.05f) honeAcc = 0; } if (mv != 0) honeDir = mv; }
        } else { hone = approach(hone, 0, dt * 4); pourT = 0; }
    }

    // ---- walking
    void solids(vec3& p) {
        for (int i : nearT) { WTree& t = w.trees[i]; float dx = p.x - t.p.x, dz = p.z - t.p.z, R = t.d.D * 0.62f + 0.30f, reach = R + 2.5f; if (dx * dx + dz * dz > reach * reach) continue;
            if (t.live >= 0) { // around a cut tree the body really bumps into wood, so you can step into a notch or a hollow
                CutTree& c = live[t.live]->t; vec3 q = p - c.base, push = V(0, 0, 0); int n = 0; for (int h = 0; h < 3; h++) for (int k = 0; k < 12; k++) { float an = k * PI / 6; vec3 s = q + V(cosf(an) * 0.27f, 0.35f + h * 0.55f, sinf(an) * 0.27f); bool sol = c.solid(s) && (c.state < CutTree::GOING || s.y < c.cutY); if (sol) { push -= V(cosf(an), 0, sinf(an)); n++; } } if (n > 33) push = V(q.x, 0, q.z); if (n) { float l = len(push); if (l > 1e-3f) p += push * (0.02f * tmin(3.0f, 1 + n * 0.2f) / l); } continue; }
            if ((t.st == 3 && (t.stump < 0.42f || t.d.D < 0.25f))) continue; float d = sqrtf(dx * dx + dz * dz); if (d < R && d > 1e-4f) { p.x = t.p.x + dx / d * R; p.z = t.p.z + dz / d * R; } }
        for (Prop& o : w.rocks) { float dx = p.x - o.p.x, dz = p.z - o.p.z, R = o.s * 0.85f + 0.2f, d = sqrtf(dx * dx + dz * dz); if (o.s > 0.4f && d < R && d > 1e-4f) { p.x = o.p.x + dx / d * R; p.z = o.p.z + dz / d * R; } }
        stationSolid(p); haulSolid(p); for (Log* g : logs) { if (!g->poly.empty() || g->on || g == liftG || g->car) continue; const TreeDef& t = w.trees[g->wi].d; float L = g->length(), r0 = radY(t, g->s0); if (r0 < 0.17f) continue; vec3 A = g->at(V(0, g->s0, 0)), d = g->b.R.y, q = p + V(0, 0.8f, 0) - A; if (dot(q, q) > (L + 3) * (L + 3)) continue; float s = clampf(dot(q, d), 0, L), r1 = radY(t, g->s0 + s); vec3 c = A + d * s; float R = r1 + 0.28f, dx = p.x - c.x, dz = p.z - c.z, dd = sqrtf(dx * dx + dz * dz), hh = fabsf(d.y) > 0.7f ? 0 : r1; if (r1 > 0.17f && c.y - hh < p.y + 1.7f && dd < R && dd > 1e-4f && c.y + hh > p.y + 0.35f) { p.x = c.x + dx / dd * R; p.z = c.z + dz / dd * R; } }
    }
    void updatePlayer(float dt) {
        nearT.clear(); for (size_t i = 0; i < w.trees.size(); i++) { const WTree& t = w.trees[i]; float dx = t.p.x - pos.x, dz = t.p.z - pos.z, R = 9 + t.d.D * 3; if (dx * dx + dz * dz < R * R) nearT.push_back((int)i); }
        const bool busy = swing || sw.stuck || cut.on; bool ctl = sc == SC_PLAY && !hurtT; float fs = 0.0021f * (0.45f + setSens * 0.11f); if (ctl && !busy && !(in.key['R'] && tool != T_CHAIN)) { yaw -= in.mdx * fs; pitch = clampf(pitch - in.mdy * fs, -1.45f, 1.50f); } yaw = wrapPi(yaw);
        const bool boots = own[I_BOOTS]; vec3 f = V(sinf(yaw), 0, cosf(yaw)), rt = cross(f, V(0, 1, 0)), want = V(0, 0, 0); if (ctl && !busy) { if (in.key['W']) want += f; if (in.key['S']) want -= f; if (in.key['D']) want += rt; if (in.key['A']) want -= rt; } bool run = in.key[VK_SHIFT] && sw.wind > 0.02f; if (dot(want, want) > 0) { want = norm(want) * (run ? (boots ? 7.0f : 5.6f) : boots ? 3.6f : 2.7f); if (pushing) want = want * 0.3f; want = want * haulPace(); if (devFast) want = want * 4; if (run) sw.wind = tmax(0.0f, sw.wind - dt * (boots ? 0.155f : 0.20f)); }
        vel += (want - vel) * tmin(1.0f, dt * 9); vec3 np = pos + vel * dt; np.x = clampf(np.x, -World::FX + 0.5f, World::FX - 0.5f); np.z = clampf(np.z, World::FZ0 + 0.5f, World::FZ1 - 0.5f); for (int i = 0; i < 3; i++) solids(np); float moved = hypotf(np.x - pos.x, np.z - pos.z); pos.x = np.x; pos.z = np.z; float gy = w.ground(pos.x, pos.z); pos.y += (gy - pos.y) * tmin(1.0f, dt * 14);
        stepD += moved; bob += (tmin(1.0f, moved / tmax(dt, 1e-4f) / 3) - bob) * tmin(1.0f, dt * 6); if (stepD > (run ? 1.05f : 0.78f)) { stepD = 0; stepL = !stepL; snd(stepL ? S_STEP : S_STEP2, 0.10f + 0.07f * run, stepL ? -0.15f : 0.15f, rnd(0.85f, 1.15f)); }
        // leaning in to reach the cut, following the tool with the shoulders
        const bool wk = work(); float ph = (stepD / 0.78f + (stepL ? 1 : 0)) * PI; vec3 base = pos + V(0, 1.68f + bob * 0.028f * cosf(ph * 2), 0) + rt * (bob * 0.018f * sinf(ph)); vec3 wl = V(0, 0, 0); if (wk && aimW < 0) { /* over a log: bend down to it */ vec3 to = lcut ? cut.e * (rimA + 0.50f) : aimF * -(sw.haft + 0.30f); wl = aimP + to - base; wl.y = clampf(aimP.y + (lcut ? 0.85f : 1.05f), pos.y + 0.92f, pos.y + 1.68f) - base.y; float l = hypotf(wl.x, wl.z); if (l > 1.5f) { wl.x *= 1.5f / l; wl.z *= 1.5f / l; } } else if (wk) { /* with an axe: step to the side of the cut, 25 degrees round it, to make room for the swing. With a saw: toward its handle */ vec3 q0 = base - aimP, qh = V(q0.x, 0, q0.z), side0 = cut.on ? cut.e * (tool == T_CHAIN ? 0.12f : 0.30f) : qh * (0.906f - 1) + cross(qh, V(0, 1, 0)) * (side() * 0.423f), d = aimP - (base + side0); float l = len(d), nd = cut.on ? 1.0f : 1.02f + (sw.haft - 0.42f) * 0.35f; wl = side0; if (l > nd) wl += d * ((l - nd) / l); wl.y = clampf(wl.y, -0.55f, 0.3f); Live* lv = w.trees[aimW].live >= 0 ? live[w.trees[aimW].live] : 0; for (int i = 0; i < 8 && lv; i++) { vec3 c = base + wl - lv->t.base; bool in0 = false; for (int k = 0; k < 6; k++) { static const float o[6][3] = { {.2f,0,0},{-.2f,0,0},{0,.2f,0},{0,-.2f,0},{0,0,.2f},{0,0,-.2f} }; if (lv->t.solid(c + V(o[k][0], o[k][1], o[k][2]))) in0 = true; } if (!in0) break; wl = wl * 0.85f; } }
        lean += (wl - lean) * tmin(1.0f, dt * 9); eye = base + lean; const float th = tool <= T_MAUL ? sw.th : 0; float bs = blend * smooth(0, 1, blend), sy = down ? 0.0f : -side() * th * 0.085f * bs, sp = down ? 0.05f * bs * th : -0.03f * bs * th, roll = down ? 0.0f : side() * 0.035f * bs * th; vec3 look; { float y2 = yaw + sy, p2 = pitch + sp; if (wk) { vec3 d = norm(aimP - eye); float ty = atan2f(d.x, d.z), tp = asinf(clampf(d.y, -1, 1)); y2 = yaw + wrapPi(ty - yaw) * bs * 0.9f + sy; p2 = lerpf(pitch, tp, bs * 0.85f) + sp; } if (sc == SC_TITLE) { y2 = yaw; p2 = pitch; } look = V(sinf(y2) * cosf(p2), sinf(p2), cosf(y2) * cosf(p2)); }
        shake = approach(shake, 0, dt * (1.2f + shake * 3)); float q = shake * shake * 0.035f; look = norm(look + V(sinf(time * 71) * q, sinf(time * 83 + 1) * q, sinf(time * 67 + 2) * q)); if (hurtT > 0) { roll += hurtT * 1.3f; eye.y -= tmin(1.3f, hurtT * 2.2f); } cam.z = look; cam.x = norm(cross(look, V(0, 1, 0))); cam.y = cross(cam.x, cam.z); mat3 m = cam; cam.x = m.x * cosf(roll) + m.y * sinf(roll); cam.y = m.y * cosf(roll) - m.x * sinf(roll);
        // what the eye rests on
        // aimed from where you stand, not from where the last stroke left your shoulders: a quick second blow goes where you point
        if (!swing && !cut.on) { const vec3 eye = base, az = V(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)); struct { vec3 z; } cam = { az }; hover = -1; float best = 1e9f; for (int i : nearT) { WTree& t = w.trees[i]; float dx = t.p.x - eye.x, dz = t.p.z - eye.z, R = t.d.D * 0.75f; if (dx * dx + dz * dz > (4.2f + R) * (4.2f + R) || t.st) continue; float mx = 2.35f + tmin(1.3f, t.d.D * 0.4f), d = -1; if (t.live >= 0) { CutTree& c = live[t.live]->t; if (c.state >= CutTree::FREE || c.tilt() > 0.14f) continue; d = c.raycast(eye - c.base, cam.z, mx + R); } else { float A = cam.z.x * cam.z.x + cam.z.z * cam.z.z, B = -(dx * cam.z.x + dz * cam.z.z), rr = trunkRadius(t.d, 0, 1.0f), C = dx * dx + dz * dz - rr * rr, disc = B * B - A * C; if (disc > 0 && A > 1e-4f) d = (-B - sqrtf(disc)) / A; } if (d > 0 && d < mx && d < best) { vec3 p = eye + cam.z * d; float h = p.y - t.p.y; if (h > 0.02f && h < tmin(2.45f, 1.30f + t.d.D * 0.55f)) { best = d; hover = i; hoverP = p; hoverD = d; } } } }
        if (!swing && !cut.on) { hoverLogs(base, V(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch))); if (hlog || car.on) hover = -1; if (car.on) { hlog = 0; hMode = LM_NONE; } }
        if (!swing && !cut.on && !sw.stuck) { hoverBad = false; if (tool <= T_MAUL && hover >= 0 && w.trees[hover].live >= 0) { aimF = V(sinf(yaw), 0, cosf(yaw)); vec3 v, e; down = false; frameOf(lastTilt, v, e); hoverBad = live[w.trees[hover].live]->t.haftIn(hoverP - w.trees[hover].p, v, e, sw.haft); } }   // no room for the handle there
        nearLeftT -= dt; if (nearLeftT <= 0) { nearLeftT = 0.5f; nearLeft = -1; float b = 1e18f; if (glowOn && glowDone) { /* the marker leads to finished wood */ auto at = [&](vec3 p, int wi) { vec3 q = p - pos; float d = q.x * q.x + q.z * q.z; if (d < b) { b = d; nearLeft = wi; nearP = p; } }; for (const Log* g : logs) if (lit(*g)) at(g->b.p, g->wi); for (const Brush& q : brush) at(q.c, q.wi); } const bool wood = glowOn && (glowDone ? nearLeft >= 0 : toWork() > 0); for (int i = 0; i < total() && !wood; i++) { const WTree& t = w.trees[i]; if (t.down || t.st || (t.live >= 0 && live[t.live]->t.state >= CutTree::GOING)) continue; float dx = t.p.x - pos.x, dz = t.p.z - pos.z, d = dx * dx + dz * dz; if (d < b) { b = d; nearLeft = i; nearP = t.p; } } if (nearLeft < 0) for (Log* g : logs) if (!g->done) { vec3 q = g->b.p - pos; float d = q.x * q.x + q.z * q.z; if (d < b) { b = d; nearLeft = g->wi; nearP = g->b.p; } } }
    }

    // ---- trees that are moving
    static constexpr float CROWNS = 0.06f, CROWNW = 0.32f;   // a falling crown takes trees along that weigh less than this share of its own, this far from the trunk (in crown radii)
    float pushOthers(Live* l, vec3 A, vec3 B, vec3* f, vec3* at) {
        CutTree& t = l->t; float br = 0; vec3 d = B - A; float L = len(d); d = d * (1 / L);
        for (int i : l->around) { WTree& o = w.trees[i]; if (o.st || (o.live >= 0 && live[o.live]->t.state >= CutTree::FREE)) continue; // nearest points of the falling trunk and the standing one
            vec3 up = V(0, 1, 0), q = A - o.p; float b = d.y, c = dot(d, q), e = q.y, den = 1 - b * b, s = den > 1e-4f ? clampf((b * e - c) / den, 0, L) : 0, h = clampf(e + b * s, 0, o.d.H * 0.96f); s = clampf(b * h - c, 0, L); vec3 p = A + d * s, z = o.p + up * h, g = p - z; float dist = len(g), r1 = t.radAt(s), r2 = o.d.D * 0.5f * powf(1 - h / o.d.H, 0.75f), pen = r1 + r2 + 0.03f - dist; vec3 vel2 = t.v + cross(t.w, p - t.p); float mo = o.d.D * o.d.D * o.d.H, mt = t.d.D * t.d.D * t.d.H; if (pen <= 0) { /* the crown sweeps the thin ones along */ const Species& cs = SPEC[t.d.sp]; if (mo > mt * CROWNS || s + t.cutY < t.d.H * cs.crownBase || pen < -cs.crownR * t.d.H * CROWNW || len(vel2) < 3) continue; }
            if (mo < mt * 0.30f) { o.st = 1; if (o.live >= 0) dropQ.push_back(i); vec3 k = norm(V(vel2.x, 0, vel2.z) + V(d.x, 0, d.z) * 0.3f); o.dir = atan2f(k.z, k.x); o.om = clampf(len(vel2) / tmax(2.0f, h), 0.2f, 1.6f); br += 2; sndAt(S_CRACK, 0.5f, z, clampf(1.5f - o.d.D, 0.6f, 1.5f)); continue; }
            vec3 n = dist > 1e-4f ? g * (1 / dist) : V(1, 0, 0); float fn = tmax(0.0f, t.mass * 200 * tmin(pen, 0.5f) - t.mass * 8 * dot(vel2, n)); vec3 vt2 = vel2 - n * dot(vel2, n); float vl = len(vt2); *f += n * fn; if (vl > 1e-3f) *f -= vt2 * (tmin(fn * 0.30f, t.mass * 6 * vl) / vl); *at = p; br += tmin(vl, 6.0f) * 0.02f; }
        return br;
    }
    void leafBurst(Live* l, float amt, bool low) { mat3 m; vec3 o; l->t.logFrame(m, o); const Species& s = SPEC[l->t.d.sp]; for (float k = amt; k > rnd(); k -= 1) { if (leaves.size() > 700) break; float y = l->t.d.H * rnd(s.crownBase, 1), R = s.crownR * l->t.d.H * 0.6f; vec3 p = o + m * V(rnd(-1, 1) * R, y, rnd(-1, 1) * R); if (low) p.y = w.ground(p.x, p.z) + rnd(0.2f, R); if (len(p - eye) > 90) continue; vec3 c = s.conifer ? V(0.55f, 0.62f, 0.35f) : V(1.0f, 0.95f, 0.45f); leaves.push_back({ p, V(rnd(-1, 1), rnd(-0.5f, 1.5f), rnd(-1, 1)) * (low ? 3.0f : 1.0f), rnd(0, 6), rnd(4, 9), s.conifer ? rnd(0.03f, 0.07f) : rnd(0.05f, 0.10f), c * rnd(0.6f, 1.1f) }); } }
    void updateTrees(float dt) {
        float groan = 0, rush = 0; for (Live* l : live) {
            CutTree& t = l->t; if (t.state == CutTree::DOWN) continue; t.wind = 4.5f; t.windDir = 0.6f; int before = t.state; if (t.state <= CutTree::GOING && (t.ratio > 0.22f || t.state == CutTree::GOING || t.pushN > 0 || !t.wedges.empty())) {
                int n = tmax(1, (int)(dt * 500 + 0.5f)); for (int i = 0; i < n && t.state < CutTree::FREE; i++) { t.stepHinge(dt / n, time + i * dt / n); if (t.tilt() > 0.75f || (t.tilt() > 0.45f && t.severed())) startFree(l); }
                if (t.state == CutTree::GOING && t.tilt() > 0.08f && l->around.empty()) gather(l); if (t.state == CutTree::GOING && !l->around.empty()) { mat3 m; vec3 o; t.logFrame(m, o); vec3 A = o + m.y * t.cutY, B = o + m.y * t.d.H, f = V(0, 0, 0), at = f; vec3 dr = V(t.wx, 0, t.wz); t.w = V(dr.z, 0, -dr.x); t.p = o + m.y * t.comH; t.v = cross(t.w, t.p - A); pushOthers(l, A, B, &f, &at); if (dot(f, f) > 0) startFree(l); }
                groan = tmax(groan, t.groan / (1 + len(t.base - eye) * 0.05f)); if (a) a->groanPitch = clampf(1.5f - t.d.D * 0.35f, 0.45f, 1.5f); if (t.snapEv > 0.0025f) { float k = clampf(t.snapEv * 14, 0.12f, 0.9f); sndAt(k > 0.45f ? S_CRACK : rnd() < 0.5f ? S_SNAP : S_SNAP2, k, t.base, clampf(1.35f - t.d.D * 0.3f, 0.5f, 1.4f) * rnd(0.85f, 1.15f)); shake = tmin(1.0f, shake + k * 0.25f); t.snapEv = 0; }
            }
            if (before == CutTree::STAND && t.state == CutTree::GOING) { l->touched = true; sndAt(S_CRACK, 0.95f, t.base, clampf(1.2f - t.d.D * 0.2f, 0.45f, 1.2f)); if (t.d.D > 0.3f) say("IT'S GOING. GET CLEAR.", 3); sw.stuck = false; }
            if (t.state == CutTree::GOING || t.state == CutTree::FREE) { float tipV = t.state == CutTree::FREE ? len(t.v) * 2 : sqrtf(t.wx * t.wx + t.wz * t.wz) * t.d.H; rush = tmax(rush, clampf(tipV / 26, 0, 1) * clampf(0.35f + t.d.H / 60, 0, 1) / (1 + len(t.base - eye) * 0.02f)); leafBurst(l, tipV * dt * 1.2f, false); }
            if (t.state == CutTree::FREE) {
                int n = tmax(1, (int)(dt * 1000 + 0.5f)); auto gr = [&](float x, float z) { return w.ground(x, z); }; std::function<float(CutTree&, vec3, vec3, vec3*, vec3*)> ot = [&](CutTree&, vec3 A, vec3 B, vec3* f, vec3* at) { return pushOthers(l, A, B, f, at); }; for (int i = 0; i < n && t.state == CutTree::FREE; i++) t.stepFree(dt / n, gr, ot);
                float ms = clampf(log10f(t.mass) / 5.5f, 0.25f, 1.05f); l->thudCd -= dt; l->brushCd -= dt; if (t.brush > 0.5f && l->brushCd <= 0) { l->brushCd = 1.2f; sndAt(S_BRUSH, clampf(0.25f + t.d.H * 0.012f, 0, 0.9f), t.p, clampf(1.3f - t.d.H * 0.007f, 0.6f, 1.3f)); leafBurst(l, 30 + t.d.H, true); t.brush = 0; }
                if (t.thud > 1.1f && l->thudCd <= 0) { l->thudCd = 0.45f; float k = clampf(t.thud * 0.35f, 0.2f, 1); sndAt(S_BOOM, ms * k, t.p, clampf(2.1f - ms * 1.5f, 0.55f, 1.8f)); if (t.d.D > 0.15f) sndAt(S_CRACK, 0.5f * k * ms, t.p, 0.8f); shake = tmin(1.0f, shake + ms * ms * k / (1 + len(t.p - eye) * 0.02f)); mat3 m; vec3 o; t.logFrame(m, o); int c = (int)(8 + 26 * ms); for (int i = 0; i < c; i++) { vec3 p = o + m.y * (t.cutY + (t.d.H - t.cutY) * rnd()); p.y = w.ground(p.x, p.z) + 0.2f; puff(p, V(rnd(-1, 1), rnd(0.2f, 0.9f), rnd(-1, 1)) * (0.8f + 2.2f * ms), 0.25f + ms * 0.5f, 0.5f + 1.3f * ms, 0.32f, rnd(2, 5), V(0.52f, 0.43f, 0.33f)); } }
                t.thud = 0; // did it land on you?
                if (!l->hitPlayer && sc == SC_PLAY && hurtT <= 0) { mat3 m; vec3 o; t.logFrame(m, o); vec3 A = o + m.y * t.cutY, q = pos + V(0, 1.0f, 0) - A; float s = clampf(dot(q, m.y), 0, t.d.H - t.cutY); vec3 c = A + m.y * s, vq = t.v + cross(t.w, c - t.p); float dd = len(q + A - c); if (dd < t.radAt(s) + 0.45f && len(vq) > 1.6f && t.mass > 60) { l->hitPlayer = true; hurtT = 0.01f; hurt = 1; shake = 1; swing = cut.on = false; sw.stuck = false; snd(S_BOOM, 0.9f, 0, 1.4f); } }
            }
            if (t.state == CutTree::DOWN && !l->counted) { l->counted = true; mat3 m; vec3 o; t.logFrame(m, o); trample(o, o + m.y * t.d.H, 0.25f + t.d.D); count(l->wi, l); }
        }
        for (int i : dropQ) if (w.trees[i].live >= 0) forget(w.trees[i].live); dropQ.clear(); if (a) { a->groan = groan; a->rush = rush; } rushV = rush;
        for (size_t i = 0; i < w.trees.size(); i++) { WTree& t = w.trees[i]; if (t.st != 1) continue; t.om += 1.5f * GRAV / t.d.H * sinf(t.ang + 0.02f) * dt; t.ang += t.om * dt; if (t.ang > lieAngle(t)) { t.om = 0; vec3 dr = V(cosf(t.dir), 0, sinf(t.dir)), p = t.p + dr * (t.d.H * 0.5f); sndAt(S_BRUSH, 0.6f, p); sndAt(S_BOOM, 0.4f, p, 1.5f); shake = tmin(1.0f, shake + 0.2f); for (int k = 0; k < 8; k++) { vec3 q = t.p + dr * (t.d.H * rnd()); q.y = w.ground(q.x, q.z) + 0.2f; puff(q, V(rnd(-1, 1), rnd(0.2f, 0.8f), rnd(-1, 1)) * 1.4f, 0.4f, 0.9f, 0.25f, rnd(2, 4), V(0.52f, 0.43f, 0.33f)); } trample(t.p, t.p + dr * t.d.H, 0.25f + t.d.D); count((int)i, 0); } }
    }
    void gather(Live* l) { l->around.clear(); for (size_t i = 0; i < w.trees.size(); i++) if ((int)i != l->wi && !w.trees[i].st && hypotf(w.trees[i].p.x - l->t.base.x, w.trees[i].p.z - l->t.base.z) < l->t.d.H + 3) l->around.push_back((int)i); }
    void startFree(Live* l) { if (l->around.empty()) gather(l); l->t.release(); }

    void updateBits(float dt) {
        for (ChipP& c : chips) if (!c.rest) { c.v.y -= GRAV * dt; c.p += c.v * dt; c.ang += c.om * dt; float g = w.ground(c.p.x, c.p.z) + c.size.z * 0.4f; if (c.p.y < g) { c.p.y = g; if (c.size.x > 0.009f && c.v.y < -0.7f && c.life > 0.05f && rnd() < 0.4f) snd(S_CHIPFALL, 0.03f, 0, rnd(0.7f, 1.4f)); c.v = V(c.v.x * 0.5f, -c.v.y * 0.28f, c.v.z * 0.5f); c.om *= 0.5f; if (len(c.v) < 0.35f) c.rest = true; } c.life += dt; }
        for (size_t i = 0; i < puffs.size();) { Puff& p = puffs[i]; p.t += dt; p.p += p.v * dt; p.v = p.v * (1 - 1.1f * dt); p.r += p.gr * dt; if (p.t > p.life) { puffs[i] = puffs.back(); puffs.pop_back(); } else i++; }
        for (size_t i = 0; i < leaves.size();) { LeafP& p = leaves[i]; p.life -= dt; p.ph += dt * 4; p.v.y += (-1.1f - p.v.y) * dt * 1.6f; p.v.x += (0.4f + sinf(p.ph) * 0.8f - p.v.x) * dt; p.v.z += (cosf(p.ph * 0.8f) * 0.8f - p.v.z) * dt; p.p += p.v * dt; float g = w.ground(p.p.x, p.p.z) + 0.02f; if (p.p.y < g) { p.p.y = g; p.v = V(0, 0, 0); } if (p.life < 0) { leaves[i] = leaves.back(); leaves.pop_back(); } else i++; }
        for (size_t i = 0; i < toasts.size();) { toasts[i].t += dt; if (toasts[i].t > 4.5f) toasts.erase(toasts.begin() + i); else i++; }
    }

    // ---- everything, once a frame
    void update(float dt, int iw, int ih) {
        W = (float)iw; H = (float)ih; S = H / 720; time += dt; if (a) a->vol = setVol * 0.1f; noteT = tmax(0.0f, noteT - dt); hurt = approach(hurt, 0, dt * 0.35f); bool run = sc == SC_PLAY || sc == SC_TITLE || sc == SC_END; float bl = run || sc == SC_DEV || (inSet && sel == 4) ? 0.0f : 1.0f; /* picking the graphics needs a clear view */ black = approach(black, 0, dt * 0.9f);
        if (sc == SC_PLAY && hurtT <= 0) { if (in.hit[VK_ESCAPE]) { sc = SC_PAUSE; sel = 0; inSet = sure = false; in.hit[VK_ESCAPE] = false; run = false; } else if (in.hit[VK_TAB] || in.hit['B']) { sc = SC_SHOP; sel = 0; while (sel < I_COUNT - 1 && own[sel]) sel++; in.hit[VK_TAB] = in.hit['B'] = false; run = false; back = SC_PLAY; } else if (in.hit['M']) { sc = SC_MAP; in.hit['M'] = false; run = false; back = SC_PLAY; } else if (in.hit[VK_F1]) { openDev(SC_PLAY); in.hit[VK_F1] = false; run = false; } if (sc != SC_PLAY) { if (!sw.stuck) swing = false; cut.on = false; if (a) { a->sawV = 0; a->whoosh = 0; a->eng = 0; a->engOn = 0; } } }
        if (sc == SC_PAUSE && !inSet && in.hit[VK_F1]) { openDev(SC_PAUSE); in.hit[VK_F1] = false; } if (devTireless) sw.wind = sharp = fuel = 1;
        if (sc == SC_PLAY && hurtT <= 0 && in.hit['H']) { /* first what needs work, then what needs hauling, then off */ const int n = toWork(), m = toHaul(); char b[120]; nearLeftT = 0; if ((glowOn && glowDone) || (glowOn && !m)) { glowOn = false; snd(S_TICK, 0.25f); } else if (!glowOn && n) { glowOn = true; glowDone = false; snd(S_TICK, 0.25f); snprintf(b, sizeof b, m ? "%d TO WORK UP. H AGAIN SHOWS WHAT IS READY TO HAUL." : n == 1 ? "%d LOG TO WORK UP. H TURNS THE LIGHT OFF." : "%d LOGS TO WORK UP. H TURNS THE LIGHT OFF.", n); say(b, 3); } else if (m) { glowOn = glowDone = true; snd(S_TICK, 0.25f); snprintf(b, sizeof b, m == 1 ? "%d FINISHED PIECE TO HAUL, $%.0f. H TURNS THE LIGHT OFF." : "%d FINISHED PIECES TO HAUL, $%.0f. H TURNS THE LIGHT OFF.", m, waiting()); say(b, 3); } else say("NOTHING LIES ON THE GROUND.", 2); }
        fi.glow = sc == SC_TITLE || sc == SC_END ? 0.0f : approach(fi.glow, glowOn ? 1.0f : 0.0f, dt * 4);
        if (sc == SC_TITLE) { float z = 14+ 10 * sinf(time * 0.05f); pos = V(World::trailX(z), 0, z); pos.y = w.ground(pos.x, pos.z); yaw = atan2f(World::trailX(z + 14) - pos.x, 14) + 0.12f * sinf(time * 0.11f); pitch = 0.16f + 0.05f * sinf(time * 0.13f); vel = V(0, 0, 0); }
        if (hurtT > 0) { hurtT += dt; if (hurtT > 1.2f) black = tmin(1.0f, (hurtT - 1.2f) * 1.5f); if (hurtT > 5.0f) { bool mine = false; for (Live* l : live) if (l->hitPlayer && l->t.state != CutTree::DOWN) mine = true; if (!mine) { hurtT = 0; int bill = money / 5; money -= bill; dirty = true; char b[120]; if (bill > 0) snprintf(b, sizeof b, "THE TREE CAUGHT YOU. THE DOCTOR TOOK $%d.", bill); else snprintf(b, sizeof b, "THE TREE CAUGHT YOU. KEEP AN EYE ON IT."); say(b, 5); } } }
        if (run) { if (sc == SC_PLAY && cleared < total()) playT += dt; preload(); updateTool(dt); updatePlayer(dt); if (sc != SC_TITLE) poseHaul(); updateTrees(dt); updateBits(dt); for (Live* l : live) sync(l); updateLumps(dt); updateLogs(dt); syncLogs(); if (sc != SC_TITLE) haul(dt); autosave(dt); }
        if (sc == SC_PLAY && cleared >= total() && !finished) { doneT += dt; if (doneT > 5) { finished = true; sc = SC_END; doneT = 0; snd(S_GOOD, 0.4f); swing = cut.on = false; save(); } } else if (sc == SC_END) doneT += dt;
        scene(); fi.ui.clear(); fi.blur = approach(fi.blur, bl, dt * 5); fi.black = black * black; fi.tired = clampf(0.5f - sw.wind, 0, 0.5f) * 1.4f * (sc == SC_PLAY); fi.hurt = hurt; fi.time = time; fi.w = iw; fi.h = ih; ui();
    }

    // ================= drawing the world (draw.h)
    struct Batch { Range r; int pipe; std::vector<Inst> v[3]; }; std::vector<Batch> bat; int bStump = 0, bRock = 0, bFern = 0, bGrass = 0, bPlant = 0, bChip = 0, bPost = 0;
    void one(int passes, const Range& rg, int pipe, const Inst& i, VkBuffer vb = 0, VkBuffer ib = 0, u32 cnt = 0); void scene(); void sleeve(vec3 A, vec3 B, float r0, int passes); void hands(); void particles();

    // ================= words and pictures on top (ui.h)
    void uq(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, u32 c, float k = 0, float ka = 0, float kb = 0); void rect(float x, float y, float ww, float hh, u32 c, float k = 0, float ka = 0); void shade(float x0, float x1, float al); void line(float x0, float y0, float x1, float y1, float wd, u32 c); void kerf(float x0, float y0, float x1, float y1, float wd, u32 c);
    void glyphs(float x, float y, float sz, const char* s, u32 c, float grow, float soft, float track); void text(float x, float y, float sz, const char* s, u32 c, int al = 0, float track = 0); bool project(vec3 p, float& x, float& y) const; void section(CutTree& t, float cx, float cy, float R, int jb); const char* hint(); int menu(const std::vector<std::string>& it, float x, float y, float sz, int al = 0); void settings(float x, float y); void hud(); void shop(); void map(); void ui();
    const u32 CREAM = rgba(0.96f, 0.91f, 0.80f), DIM = rgba(0.78f, 0.72f, 0.60f, 0.9f), ORANGE = rgba(0.98f, 0.55f, 0.18f), RED = rgba(0.88f, 0.25f, 0.16f), BLUE = rgba(0.45f, 0.70f, 0.98f);
};
#include "draw.h"
#include "logs.h"
#include "station.h"
#include "haul.h"
#include "ui.h"
#include "dev.h"
