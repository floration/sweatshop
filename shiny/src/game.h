// game.h - the shop: commissions, money, upgrades, the save file, and the shared state every tool works on.
#pragma once
#include "piece.h"
#include "audio.h"
#include "tune.h"

static Renderer R; static Audio A; static FrameDesc F; static Ui U; static MB M; static FX fx;
struct Input { float x, y, dx, dy; bool l, lh, lu, r, rh, ru; int wh; bool any; };   // virtual pixels; h = just pressed, u = just released
static Input I; static float DT, GT; static bool g_uiHot, g_uiPress;   // g_uiHot: the pointer is on a button. g_uiPress: the button now held went down on one, so tools ignore it

// ---------------------------------------------------------------- upgrades
enum { U_SAW, U_TORCH, U_LAP, U_MALLET, U_FILES, U_BUFF, U_LASER, U_STEAM, U_SETTER, U_METAL, U_GEM, U_CUTS, U_SHOW, NUP };
struct UpDef { const char* name; int max; int cost[3]; const char* desc[3]; };
static const UpDef UPS[NUP] = {
    { "Saw frame", 2, { 90, 260 }, { "Stiffer frame: blades survive much faster strokes.", "Spiral blades: never snap, cut half again as fast." } },
    { "Torch", 2, { 120, 380 }, { "Pyrometer: reads the temperature under the flame.", "Smart valve: backs off by itself before the metal slumps." } },
    { "Faceting machine", 3, { 150, 340, 620 }, { "Diamond lap: bites much faster until the facet is close.", "Auto-indexer: turns to the next facet for you.", "Hard stop: the quill will not go past the meet point." } },
    { "Mallet", 1, { 80 }, { "Dead-blow mallet: moves a wider stretch of the band per hit." } },
    { "Files", 1, { 80 }, { "Swiss files: cut faster and forgive a few strokes too many." } },
    { "Polishing motor", 2, { 110, 300 }, { "Bigger felt: covers half again as much per pass.", "Two-horse motor: polishes twice as fast." } },
    { "Laser", 2, { 160, 420 }, { "Beam steadier: the spot settles onto the line.", "Shutter: only fires when it is over the work." } },
    { "Cleaning", 2, { 90, 240 }, { "Ultrasonic tank: shakes half the grime loose first.", "Wide steam nozzle." } },
    { "Setting tools", 2, { 110, 320 }, { "Bench microscope: shows how level the stone sits.", "Pneumatic pusher: stops when the claw is home." } },
    { "Metal supplier", 2, { 220, 700 }, { "Yellow and rose gold. Customers start asking for it.", "White gold and platinum." } },
    { "Gem dealer", 3, { 180, 560, 1400 }, { "Peridot, aquamarine, pink tourmaline.", "Emerald, sapphires, ruby, tanzanite.", "Diamond." } },
    { "Cutting diagrams", 3, { 140, 280, 640 }, { "The step cut.", "The trilliant.", "The round brilliant, all fifty-seven facets." } },
    { "Showroom", 3, { 200, 500, 1100 }, { "A lit window. Commissions pay 12% more.", "A velvet counter. Another 12%.", "Your name in gold leaf. Another 12%." } },
};
// ---------------------------------------------------------------- the work
enum { ST_SIZE, ST_DESIGN, ST_MELT, ST_SAW, ST_FORM, ST_SOLDER, ST_FILE, ST_CUT, ST_UNSET, ST_SET, ST_ENGRAVE, ST_WELD, ST_POLISH, ST_CLEAN, NST };
static const char* ST_NAME[NST] = { "Measure", "Design", "Melt and pour", "Saw", "Form", "Solder", "File", "Cut the stone", "Remove the stone", "Set the stone", "Laser engrave", "Laser weld", "Polish", "Clean" };
enum { T_CLEAN, T_RESIZE, T_PRONG, T_REPLACE, T_NEW, T_OWN, NTYPE };
static const char* T_NAME[NTYPE] = { "Clean and polish", "Resize", "Claw repair", "Stone replacement", "New commission", "Your own design" };
struct Order { int type, pendant, fam, tone, cut, setting; float size, size0, chosen; char eng[12], who[24], note[320]; int pay, cost, seed; int steps[14], n, cur; float score[14]; };
struct Shop { u32 ver; int money, rep, jobs; int up[NUP]; Order board[3]; Order o; Piece p; int active; Piece port[8]; char pname[8][24]; int nport; float best; };
static Shop SV; static Order& O = SV.o; static Piece& P = SV.p;
static const u32 SAVEVER = 0x53480003u;
static int cutsKnown() { return CUT_SINGLE + SV.up[U_CUTS]; }   // highest cut index available
static const char* repTitle(int r) { return r < 30 ? "New in town" : r < 90 ? "Known on the block" : r < 200 ? "Worth the trip" : r < 380 ? "Talked about" : r < 650 ? "Waiting list" : "Living treasure"; }

static const char* WHO[] = { "Odalys", "Bram", "Wren Tolliver", "Mrs. Achterberg", "Dezi", "Ife", "Captain Lund", "Pilar", "Tomasz", "Nana Quist", "June", "Old Haskell", "Priya", "Marguerite", "Sol", "Yuki", "Benedikt", "Roz", "Theo", "Imani", "Fitch", "Lucasta", "Abel", "Coco" };
static const char* ENGS[] = { "MARA", "EVER", "J + K", "HOME", "YES", "LUCKY", "1987", "STAY", "OURS", "NONNA", "ZUZU", "4EVER", "BE BOLD", "MOON" };
static const char* FAM_LINE[FAM_N] = { "The stone should be purple, like the sky just after the streetlights come on.", "Something golden for the stone. Late afternoon, bottled.", "Red. Properly red. If it could blush it would be too pale.", "A clear stone, please. No color, all sparkle.", "Green, like the pond behind my grandmother's house.", "I want a blue one. Deep water or shallow, you choose.", "Pink. I have waited my whole life to say that out loud." };
static const char* TONE_LINE[3] = { "White metal only.", "It has to be yellow gold.", "Rose gold, to match the other one." };
static const char* CUT_LINE[NCUT] = { "An old rose cut, like in the portraits.", "", "Long clean steps on the stone, nothing fussy.", "A three-sided stone. I like corners.", "A round brilliant, and I will be counting facets." };

static int pick(int n) { return rndi(n); }
static bool famOk(int fam) { for (int g = 0; g < NGEM; g++) if (GEMS[g].fam == fam && GEMS[g].tier <= SV.up[U_GEM]) return true; return false; }
static int toneTier(int t) { return t == 0 ? 0 : 1; }
static void setSteps(Order& o) {
    static const int S[NTYPE][13] = { { ST_CLEAN, ST_POLISH, -1 }, { ST_SIZE, ST_SAW, ST_FORM, ST_SOLDER, ST_FILE, ST_POLISH, ST_CLEAN, -1 }, { ST_CLEAN, ST_WELD, ST_POLISH, -1 }, { ST_UNSET, ST_DESIGN, ST_CUT, ST_SET, ST_CLEAN, -1 }, { ST_SIZE, ST_DESIGN, ST_MELT, ST_SAW, ST_FORM, ST_SOLDER, ST_FILE, ST_CUT, ST_SET, ST_ENGRAVE, ST_POLISH, ST_CLEAN, -1 }, { ST_DESIGN, ST_MELT, ST_SAW, ST_FORM, ST_SOLDER, ST_FILE, ST_CUT, ST_SET, ST_POLISH, ST_CLEAN, -1 } };
    o.n = o.cur = 0; memset(o.score, 0, sizeof o.score); for (int i = 0; S[o.type][i] >= 0; i++) { int s = S[o.type][i]; if (s == ST_ENGRAVE && !o.eng[0]) continue; if (s == ST_SIZE && o.pendant) continue; o.steps[o.n++] = s; }
}
static Order makeOrder(int type) {
    Order o; memset(&o, 0, sizeof o); o.type = type; o.seed = (int)(rnd32(g_rng) & 0xffffff); o.fam = o.tone = o.cut = o.setting = -1; snprintf(o.who, sizeof o.who, "%s", WHO[pick(sizeof WHO / sizeof WHO[0])]); o.size = 4.5f + pick(13) * .5f; o.chosen = o.size0 = o.size; std::string n; int lift = 10 * SV.up[U_METAL] + 12 * SV.up[U_GEM];
    if (type == T_CLEAN) { static const char* L[] = { "Found this at the bottom of a tackle box. Can it be saved?", "It was my aunt's. She gardened in it. For forty years.", "My roommate says it is supposed to be shiny. News to me.", "Wedding on Saturday. Please. I am begging you.", "The dog had it for a while. Do not ask for details." }; n = L[pick(5)]; o.pay = 48 + pick(16) + lift; }
    if (type == T_RESIZE) { static const char* L[] = { "It spins around like a hula hoop. Make it fit?", "It fit before the holidays. We will not discuss the holidays.", "My great-grandfather's. He had hands like shovels.", "Bought it online, guessed the size, guessed wrong.", "It is for my other hand now. Long story." }; n = L[pick(5)]; do { o.size0 = o.size + (pick(2) ? 1 : -1) * (.5f + pick(4) * .5f); } while (o.size0 < 4 || o.size0 > 12); o.pay = 78 + pick(22) + lift; }
    if (type == T_PRONG) { static const char* L[] = { "It catches on every sweater I own.", "The jeweler across town said 'worn claws' and then a number I will not repeat.", "The stone rattles when I talk with my hands. I talk with my hands a lot." }; n = L[pick(3)]; o.pay = 84 + pick(20) + lift; }
    if (type == T_REPLACE) { static const char* L[] = { "I cracked the stone on a doorframe. The doorframe is fine.", "The old stone is glass. My ex was also a fake.", "It has gone cloudy. So have I, but the stone we can fix." }; n = L[pick(3)]; do o.fam = pick(FAM_N); while (!famOk(o.fam)); n += std::string(" ") + FAM_LINE[o.fam]; o.pay = 120 + pick(25) + lift; }
    if (type == T_NEW) {
        static const char* L[] = { "It is for someone who says they do not want anything.", "Thirty years married. I should have done this at ten.", "I got the job. I want to look at my hand and remember.", "Proposal. Next week. My voice shakes even writing this.", "For my daughter, who is braver than I am.", "I am buying this for myself, and I feel great about it.", "My band goes on tour and I need to look like money." };
        n = L[pick(7)]; o.pendant = SV.jobs > 2 && pick(3) == 0; do o.fam = pick(FAM_N); while (!famOk(o.fam)); n += std::string(" ") + FAM_LINE[o.fam]; o.tone = pick(3); if (toneTier(o.tone) > SV.up[U_METAL]) o.tone = pick(2) ? 0 : -1; if (o.tone >= 0) n += std::string(" ") + TONE_LINE[o.tone];
        if (pick(5) < 2) { int c = pick(cutsKnown() + 1); if (c != CUT_SINGLE) { o.cut = c; n += std::string(" ") + CUT_LINE[c]; } } if (pick(3) == 0) { o.setting = pick(NSET); n += o.setting == SET_BEZEL ? " A smooth rim around the stone, no claws, I work with my hands." : o.setting == SET_6 ? " Six claws. I am a worrier." : " Four claws, let the light in."; }
        if (!o.pendant && pick(2)) { snprintf(o.eng, sizeof o.eng, "%s", ENGS[pick(sizeof ENGS / sizeof ENGS[0])]); n += std::string(" And engrave it: ") + o.eng + "."; }
        o.pay = 210 + pick(50) + lift + (o.eng[0] ? 35 : 0) + (o.cut > CUT_SINGLE ? 60 : 0);
    }
    if (type == T_OWN) { snprintf(o.who, sizeof o.who, "The window"); n = "No customer, no brief. Make whatever you like and sell it in the window for what it is worth."; o.size = o.size0 = o.chosen = 7; }
    o.pay = (int)(o.pay * (1 + .12f * SV.up[U_SHOW]) * (1 + tmin(SV.rep, 650) * .0006f)); snprintf(o.note, sizeof o.note, "%s", n.c_str()); setSteps(o); return o;
}
static void fillBoard() {
    if (SV.jobs == 0) { SV.board[0] = makeOrder(T_CLEAN); SV.board[1] = makeOrder(T_RESIZE); SV.board[2] = makeOrder(T_NEW); return; }
    int t[3] = { pick(2) ? T_RESIZE : T_CLEAN, pick(2) ? T_REPLACE : T_PRONG, T_NEW }; for (int i = 0; i < 3; i++) SV.board[i] = makeOrder(t[i]);
}
static Piece secondHand(const Order& o) {   // the piece a repair customer brings in
    u32 sd = (u32)o.seed | 1u; g_rng ^= sd * 7919u; Piece p = blankPiece(); p.size = o.size0; p.metal = pick(SV.up[U_METAL] == 0 ? 2 : SV.up[U_METAL] == 1 ? 3 : 5); p.profile = pick(NPROF); p.setting = pick(NSET); p.cut = pick(cutsKnown() + 1); if (p.cut == CUT_TRILL && p.setting == SET_6) p.setting = SET_4; if (o.type == T_PRONG) p.setting = pick(2);
    int g; do g = pick(NGEM); while (GEMS[g].tier > SV.up[U_GEM] || (o.type == T_REPLACE && GEMS[g].fam == o.fam)); p.gem = g; p.stone = idealStone(p.cut, g); p.hasGem = p.hasHead = true; for (int k = 0; k < 8; k++) p.bend[k] = .92f;
    float ro = .22f, gr = .05f; if (o.type == T_CLEAN) { ro = .75f; gr = 1.0f; p.dirtGem = .9f; } if (o.type == T_PRONG) { ro = .55f; gr = .7f; p.dirtGem = .55f; for (int k = 0; k < 8; k++) p.worn[k] = .55f + .3f * rnd(); } if (o.type == T_REPLACE) { gr = .45f; p.dirtGem = .75f; for (int i = 0; i < p.stone.n; i++) p.stone.rough[i] = rnd() < .5f ? .35f : .1f; } if (o.type == T_RESIZE) ro = .45f;
    setAll(p, ro, gr, sd); return p;
}
static void beginJob(const Order& o) { SV.o = o; SV.active = 1; if (o.type == T_NEW || o.type == T_OWN) { P = blankPiece(); P.pendant = o.pendant; } else P = secondHand(o); snprintf(P.eng, sizeof P.eng, "%s", ""); }
// what the brief asked for against what was designed: returns 0..1 and optionally the lines of the checklist
struct Want { char s[48]; bool ok; };
static float designMatch(const Order& o, const Piece& p, std::vector<Want>* w = 0) {
    int n = 0, ok = 0; auto add = [&](bool good, const char* f, const char* a) { n++; ok += good; if (w) { Want q; snprintf(q.s, sizeof q.s, f, a); q.ok = good; w->push_back(q); } };
    if (o.fam >= 0) add(GEMS[p.gem].fam == o.fam, "%s stone", FAM_NAME[o.fam]); if (o.type == T_NEW) { if (o.tone >= 0) add(METALS[p.metal].tone == o.tone, "%s metal", TONE_NAME[o.tone]); if (o.cut >= 0) add(p.cut == o.cut, "%s", CUT_NAME[o.cut]); if (o.setting >= 0) add(p.setting == o.setting, "%s setting", SET_NAME[o.setting]); if (o.eng[0]) add(p.profile <= PR_FLAT, "%s", "band flat enough to engrave"); }
    return n ? ok / (float)n : 1;
}
static float gemScale(const Piece& p) { float k = p.rg / .36f; return k * k; }
static int gemCost(const Piece& p) { return (int)(GEMS[p.gem].price * gemScale(p)); }
static int workCost(const Order& o, const Piece& p) { return gemCost(p) + ((o.type == T_NEW || o.type == T_OWN) ? METALS[p.metal].price : 0); }
static int fullPay(const Order& o, const Piece& p) { if (o.type == T_REPLACE) return o.pay + (int)(gemCost(p) * 1.6f); if (o.type == T_NEW) return o.pay + (int)(gemCost(p) * CUT_MUL[p.cut] * 1.3f + METALS[p.metal].price * 1.5f); if (o.type == T_OWN) return (int)((110 + METALS[p.metal].price * 1.7f + gemCost(p) * CUT_MUL[p.cut] * 2.0f + (p.profile == PR_TWIST ? 25 : 0)) * (1 + .12f * SV.up[U_SHOW])); return o.pay; }
static float jobQuality() { float s = 0, w = 0; for (int i = 0; i < O.n; i++) { float k = O.steps[i] == ST_CUT || O.steps[i] == ST_DESIGN ? 1.8f : O.steps[i] == ST_POLISH || O.steps[i] == ST_SET ? 1.3f : 1; s += O.score[i] * k; w += k; } return w > 0 ? s / w : 0; }

// ---------------------------------------------------------------- shared drawing helpers
static vec3 g_eye = { 0, 3, 7 }, g_tgt = { 0, .5f, 0 }, g_eyeT = { 0, 3, 7 }, g_tgtT = { 0, .5f, 0 }; static float g_fov = 32, g_fovT = 32; static bool g_camSnap = true;
static vec3 g_up = { 0, 1, 0 }, g_upT = { 0, 1, 0 };   // which way is up in the picture
static void setCam(vec3 e, vec3 t, float fov) { g_eyeT = e; g_tgtT = t; g_fovT = fov; g_upT = V(0, 1, 0); }
static vec2 proj(vec3 p) { vec3 d = p - F.cam; float z = tmax(dot(d, F.f), .01f); return V2((dot(d, F.r) / (z * F.tx) + 1) * .5f * U.W, (1 - dot(d, F.u) / (z * F.ty)) * .5f * U.H); }
static vec3 mouseRay() { float x = I.x / U.W * 2 - 1, y = 1 - I.y / U.H * 2; return norm(F.f + F.r * (x * F.tx) + F.u * (y * F.ty)); }
static vec3 mouseOn(vec3 p, vec3 n) { vec3 d = mouseRay(); float k = dot(d, n); if (fabsf(k) < 1e-4f) return p; float t = clampf(dot(p - F.cam, n) / k, 0, 40); return F.cam + d * t; }
static float dist2D(vec2 a, vec2 b) { return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }

struct Spark { vec3 p, v, c; float life, max, size; int kind; };   // 0 spark, 1 steam, 2 water/dust, 3 twinkle
static std::vector<Spark> g_sp;
static void spawn(int kind, vec3 p, vec3 v, vec3 c, float life, float size) { if (g_sp.size() < 700) { Spark s = { p, v, c, life, life, size, kind }; g_sp.push_back(s); } }
static void burst(vec3 p, int n, vec3 c, float sp, float size = .02f) { for (int i = 0; i < n; i++) spawn(0, p, V(rnd(-1, 1), rnd(-.2f, 1.2f), rnd(-1, 1)) * sp, c, rnd(.15f, .5f), size); }
static void updateSparks() {
    for (size_t i = 0; i < g_sp.size();) { Spark& s = g_sp[i]; s.life -= DT; if (s.life <= 0) { s = g_sp.back(); g_sp.pop_back(); continue; } float k = s.life / s.max; s.p += s.v * DT;
        if (s.kind == 0) { s.v.y -= 6 * DT; fx.beam(s.p, s.p - s.v * .025f, s.size, s.c, k, .6f); } else if (s.kind == 1) { s.v = s.v * expf(-2.2f * DT); s.v.y += .6f * DT; fx.puff(s.p, s.size * (1.6f - k), s.c, k * .22f, 0, .5f); } else if (s.kind == 2) { s.v.y -= 7 * DT; if (s.p.y < .02f) s.life = 0; fx.puff(s.p, s.size, s.c, k * .8f, 0, .4f); } else { float q = sinf(k * PI); fx.beam(s.p - F.r * s.size * q, s.p + F.r * s.size * q, s.size * .10f, s.c, q, .9f); fx.beam(s.p - F.u * s.size * q, s.p + F.u * s.size * q, s.size * .10f, s.c, q, .9f); }
        i++; }
}
static void bench() {   // the bench top, leather mat, and the clutter round the edges. None of it moves, so it is built once and copied
    static std::vector<Vtx> kept; static int worn = -2; const int wear = g_themed ? g_st * 2 + (g_dark ? 1 : 0) : -1; if (wear != worn) { worn = wear; kept.clear(); } size_t from = F.world.size(); if (!kept.empty()) { F.world.insert(F.world.end(), kept.begin(), kept.end()); M.at(xid()); return; }
    if (g_themed) {   // a plain top in the theme's color that runs into its wall, and a mat in the color of its stands
        M.at(xid()); M.use(mat(V(1, 1, 1), .5f, 0, K_THEME)); auto G = [&](float x, float z) { return M.mk(V(x, 0, z), V(0, 1, 0), x, z); }; for (int i = 0; i < 8; i++) for (int j = 0; j < 6; j++) { const float x = -24 + i * 6.f, z = -20 + j * 6.f; M.quad(G(x, z), G(x + 6, z), G(x + 6, z + 6), G(x, z + 6)); }
        M.use(mat(linOf(skinNow().stand), .6f, 1, K_THEME)); M.box(V(0, .03f, 0), V(3.6f, .03f, 2.3f), .02f); { const float X = 3.58f, Z = 2.28f; auto Q = [&](float x, float z) { return M.mk(V(x, .061f, z), V(0, 1, 0), x, z); }; M.quad(Q(-X, -Z), Q(X, -Z), Q(X, Z), Q(-X, Z)); }
        M.use(mat(linOf(skinNow().line), .5f, 1, K_THEME)); for (int s = -1; s <= 1; s += 2) { M.box(V(0, .063f, s * 2.2f), V(3.5f, .002f, .008f), .001f); M.box(V(s * 3.5f, .063f, 0), V(.008f, .002f, 2.2f), .001f); }
    } else {
    M.at(xid()); M.use(WOODM); for (int i = -5; i < 5; i++) { float z = i * 1.5f, u = i * 7.3f; auto Q = [&](float x, float zz) { return M.mk(V(x, 0, zz), V(0, 1, 0), x + u, zz + u); }; M.quad(Q(-15, z), Q(15, z), Q(15, z + 1.47f), Q(-15, z + 1.47f)); M.t.c = M.t.c * .25f; auto G = [&](float x, float zz) { return M.mk(V(x, -.02f, zz), V(0, 1, 0), 0, 0); }; M.quad(G(-15, z + 1.46f), G(15, z + 1.46f), G(15, z + 1.51f), G(-15, z + 1.51f)); M.t = WOODM; }
    M.use(mat(V(.045f, .10f, .085f), .6f, 0, K_LEATHER)); { float X = 3.6f, Z = 2.3f; M.box(V(0, .03f, 0), V(X, .03f, Z), .02f); auto Q = [&](float x, float z) { return M.mk(V(x, .061f, z), V(0, 1, 0), x, z); }; M.quad(Q(-X + .02f, -Z + .02f), Q(X - .02f, -Z + .02f), Q(X - .02f, Z - .02f), Q(-X + .02f, Z - .02f)); }
    M.use(mat(V(.55f, .40f, .20f), .5f)); for (int s = -1; s <= 1; s += 2) M.box(V(0, .063f, s * 2.2f), V(3.45f, .002f, .008f), .001f);
    }
    // back row: jars, a tool roll, a loupe, spools of wire
    static const vec3 JC[4] = { { .30f, .12f, .06f }, { .08f, .20f, .22f }, { .32f, .26f, .12f }, { .16f, .10f, .20f } };
    for (int i = 0; i < 4; i++) { M.at(xat(V(-4.6f + i * .95f, 0, -3.3f - (i & 1) * .3f))); M.use(mat(JC[i], .08f)); float h = .8f + .25f * (i % 3); vec2 p[6] = { V2(0, 0), V2(.34f, 0), V2(.36f, .05f), V2(.36f, h), V2(.28f, h + .08f), V2(.28f, h + .16f) }; M.lathe(p, 6, 28); M.use(BRASSM); X3 k = M.m; M.m.p.y += h + .14f; M.cyl(.31f, 0, .13f); M.m = k; }
    M.at(xid()); for (int i = 0; i < 6; i++) { float x = 1.3f + i * .38f; M.use(GRIP); M.rod(V(x, .16f, -2.9f), V(x + .05f, .16f, -3.7f), .10f, .075f); M.use(STEEL); M.rod(V(x, .15f, -2.9f), V(x - .02f, .12f, -2.95f + .75f * (.6f + .4f * sinf(i * 2.f))), .035f, .02f, 8); }
    for (int i = 0; i < 2; i++) { M.at(xat(V(4.35f + i * .1f, .001f, -1.5f + i * 1.35f))); M.use(mat(METALS[i * 2].c, .22f, 1, K_METAL)); for (int k = 0; k < 6; k++) M.torus(V(0, .06f + k * .085f, 0), V(0, 1, 0), .40f + .015f * (k & 1), .045f, 28); }
    M.at(xat(V(-4.5f, .08f, .9f))); M.use(BRASSM); M.torus(V(0, .02f, 0), V(0, 1, 0), .42f, .07f, 36); M.use(mat(V(.03f, .05f, .06f), .03f)); M.cyl(.40f, 0, .03f); M.use(RUBBER); M.rod(V(.45f, .02f, .1f), V(1.05f, .0f, .35f), .07f, .09f);
    M.at(xid()); kept.assign(F.world.begin() + from, F.world.end());
}
static void clampPost(vec3 top) { M.at(xid()); M.use(DARKSTEEL); M.at(xat(V(top.x, 0, top.z))); M.cyl(.62f, .06f, .16f, 36); M.use(STEEL); M.cyl(.09f, .16f, top.y - .22f, 20); M.use(BRASSM); M.cyl(.15f, top.y - .30f, top.y - .22f, 24); M.at(xid()); M.use(GRIP); for (int s = -1; s <= 1; s += 2) M.box(top + V(s * .16f, -.06f, 0), V(.05f, .18f, .20f), .02f); }
static void loadTorch(vec3 tip, vec3 dir, float power, float size) {   // the torch in hand: nozzle just above the work, flame running down to it
    vec3 d = norm(dir), a = tip - d * (.55f + .75f * size); M.at(xid()); M.use(BRASSM); M.rod(a - d * .55f, a, .06f, .045f); M.rod(a - d * .1f, a, .07f, .06f); M.use(DARKSTEEL); vec3 b = a - d * .55f, c = b + V(.55f, .75f, .85f); M.rod(b, c, .05f, .06f); M.use(RUBBER); M.rod(c, c + V(.45f, .7f, .9f), .12f, .13f);
    if (power <= .01f) return; for (int i = 0; i < 16; i++) { float k = i / 15.f, L = (.55f + .75f * size) * 1.12f; vec3 j = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * (.018f * k * (1 + size)); fx.puff(a + d * (L * k) + j, (.055f + .15f * size * sinf(PI * tmin(1.f, k * .85f + .12f))), V(.16f, .34f, 1.0f), .34f * power * (1 - k * .55f), .22f); if (k < .5f) fx.puff(a + d * (L * k * .75f), .045f * (1 - k), V(.65f, .85f, 1), .8f * power, .4f); } fx.puff(tip, .20f + .2f * size, V(1, .5f, .15f), .30f * power, .1f);
}

// ---------------------------------------------------------------- widgets
static bool button(float x, float y, float w, float h, const char* t, bool on = true, int kind = KEY_ACT) {   // kind: left out for a plain one that does something; true or false for one of several choices, taken or not. A tall one with true is the main one of its screen
    bool in = I.x >= x && I.x < x + w && I.y >= y && I.y < y + h; if (in) g_uiHot = true; bool hit = in && on && I.lh;
    mark(kind == KEY_ACT || kind == KEY_MAIN || (kind == KEY_ON && h >= 40) ? MK_BUTTON : MK_CHOICE, t[0] == '<' && !t[1] ? "previous" : t[0] == '>' && !t[1] ? "next" : t, x, y, w, h, on, kind == KEY_ON && h < 40);
    if ((t[0] == '<' || t[0] == '>') && !t[1]) U.chevron(x, y, w, h, t[0] == '<' ? -1 : 1, in && on); else U.key(x, y, w, h, t, kind == KEY_ON && h >= 40 ? KEY_MAIN : kind, on, in && on); if (hit) A.play(S_CLICK, .3f); return hit;
}
static int stepper(float x, float y, float w, const char* label, const char* val, Col vc = CREAM) { mark(MK_STEPPER, label, x, y + 19, w, 30, true, false, val); const Muted hush; U.textf(x, y + 3, 10, 0, DIM, "%s", label); int r = 0; if (button(x, y + 19, 30, 30, "<")) r = -1; if (button(x + w - 30, y + 19, 30, 30, ">")) r = 1; U.field(x + 34, y + 19, w - 68, 30, false); float sz = 12.5f; while (Ui::width(val, sz) > w - 76) sz -= .5f; U.textf(x + w / 2, y + 34 - sz / 2, sz, 1, vc, "%s", val); return r; }
// A chooser is a stepper whose middle can be clicked: every option then stands in a list beside it. The list stays open so options can
// be tried one after another, until a click elsewhere, Esc, or its row disappearing closes it. It gets the pointer before anything under it.
struct Opt { const char* n; Col c; Opt(const char* s) : n(s), c(C(0, 0, 0, 0)) {} Opt(const char* s, vec3 v) : n(s), c(C(v.x, v.y, v.z)) {} };   // a name, null for one that is not on offer, and perhaps a color to show with it
template<class N> static Opt optName(const N& f, int i) { if constexpr (std::is_invocable_v<N, int>) return f(i); else return Opt(f[i]); }
static struct { bool open, seen, over, down; std::string id, shut; std::vector<std::string> name; std::vector<Col> c; std::vector<int> ix; int cur, pick = -1, hot = -1, rows = 1; float x, y, w, h, cw; } LIST; static bool g_picked;   // g_picked: the last chooser answered with a pick from the list
static const float LISTROW = 25;
static void listInput() {
    LIST.pick = LIST.hot = -1; LIST.over = LIST.seen = false; LIST.shut = "\x01"; /* no list is called that; one is called nothing at all */ if (!I.l) LIST.down = false; if (!LIST.open) return; const bool in = I.x >= LIST.x && I.x < LIST.x + LIST.w && I.y >= LIST.y && I.y < LIST.y + LIST.h;
    if (!in) { if (I.lh) { LIST.open = false; LIST.shut = LIST.id; } return; } if (I.l && !I.lh && !LIST.down) return; LIST.over = true; if (I.lh) LIST.down = true;
    const float fx2 = I.x - LIST.x - 10, fy = I.y - LIST.y - 10; if (fx2 >= 0 && fy >= 0) { const int col = (int)(fx2 / LIST.cw), row = (int)(fy / LISTROW), k = col * LIST.rows + row; if (row < LIST.rows && fx2 < LIST.w - 20 && k < (int)LIST.name.size()) LIST.hot = k; } if (I.lh && LIST.hot >= 0) { LIST.pick = LIST.ix[LIST.hot]; A.play(S_CLICK, .3f); }
    const int none = -9999; I = Input(); I.x = I.y = (float)none;
}
static void listDraw() {
    if (!LIST.open) return; if (!LIST.seen) { LIST.open = false; return; } if (LIST.over) g_uiHot = true; U.panel(LIST.x, LIST.y, LIST.w, LIST.h, 1);
    for (int k = 0; k < (int)LIST.name.size(); k++) { const float x = LIST.x + 10 + (k / LIST.rows) * LIST.cw, y = LIST.y + 10 + (k % LIST.rows) * LISTROW; const bool on = LIST.ix[k] == LIST.cur, dot = LIST.c[k].a > 0; mark(MK_OPTION, LIST.name[k].c_str(), x + 1, y + 1, LIST.cw - 2, LISTROW - 2, true, on); if (on || k == LIST.hot) U.pick(x + 1, y + 1, LIST.cw - 2, LISTROW - 2, on); if (dot) U.swatch(x + 14, y + LISTROW / 2, 5.5f, LIST.c[k]); U.textf(x + (dot ? 28 : 10), y + (LISTROW - 12) / 2, 12, 0, on ? g_look.selText : CREAM, "%s", LIST.name[k].c_str()); }
}
template<class N> static int chooser(float x, float y, float w, const char* label, const char* val, int cur, int n, const N& name, Col vc = CREAM) {   // like stepper, but may answer with a jump of any size: from cur to the option picked
    const float bx = x + 34, by = y + 19, bw = w - 68; const bool in = I.x >= bx && I.x < bx + bw && I.y >= by && I.y < by + 30, was = LIST.open && LIST.id == label; if (in) g_uiHot = true; int r = 0; g_picked = false;
    if (Mark* m = mark(MK_LIST, label[0] ? label : "shown", x, by, w, 30, true, was, val)) for (int i = 0; i < n; i++) { const Opt o = optName(name, i); if (o.n && o.n[0]) m->opts.push_back(o.n); } const Muted hush;
    U.textf(x, y + 3, 10, 0, DIM, "%s", label); if (button(x, by, 30, 30, "<")) r = -1; if (button(x + w - 30, by, 30, 30, ">")) r = 1; U.field(bx, by, bw, 30, in, was); float sz = 12.5f; while (Ui::width(val, sz) > w - 104 && sz > 7) sz -= .5f; U.textf(x + w / 2, y + 34 - sz / 2, sz, 1, vc, "%s", val);
    const float cx = bx + bw - 10, cy = by + 15; const Col cc = fade(BRASS, in || was ? 1.f : .6f); U.line(cx - 3.5f, cy - 2, cx, cy + 2, 1.5f, cc); U.line(cx, cy + 2, cx + 3.5f, cy - 2, 1.5f, cc);
    if (in && I.lh && LIST.shut != label) { LIST.open = true; LIST.id = label; LIST.pick = LIST.hot = -1; A.play(S_CLICK, .3f); } if (!LIST.open || LIST.id != label) return r;
    LIST.seen = true; LIST.cur = cur; if (LIST.pick >= 0) { r = LIST.pick - cur; LIST.cur = LIST.pick; LIST.pick = -1; g_picked = true; } LIST.name.clear(); LIST.c.clear(); LIST.ix.clear(); float tw = 60; bool dots = false; for (int i = 0; i < n; i++) { const Opt o = optName(name, i); if (!o.n || !o.n[0]) continue; LIST.name.push_back(o.n); LIST.c.push_back(o.c); LIST.ix.push_back(i); dots |= o.c.a > 0; tw = tmax(tw, Ui::width(o.n, 12)); }
    const int k = (int)LIST.name.size(), cols = tmax(1, (k + 26) / 27); LIST.rows = tmax(1, (k + cols - 1) / cols); LIST.cw = tw + (dots ? 40 : 22); LIST.w = cols * LIST.cw + 20; LIST.h = LIST.rows * LISTROW + 20; LIST.x = x + w + 22; if (LIST.x + LIST.w > U.W - 8) LIST.x = tmax(8.f, U.W - 8 - LIST.w); LIST.y = clampf(by + 15 - LIST.h / 2, 16, tmax(16.f, 730 - LIST.h)); return r;
}
static void meter(float x, float y, float w, float h, float v, float lo, float hi, const char* label, Col c = BRASS) {   // lo..hi is the sweet spot, all 0..1
    U.box(x - 3, y - 3, w + 6, h + 6, (h + 6) / 2, fade(Ui::solid(), .85f)); U.frame(x - 3, y - 3, w + 6, h + 6, (h + 6) / 2, 1, fade(LINE, .45f)); if (hi > lo) U.box(x + w * lo, y, w * (hi - lo), h, 3, fade(GOOD, .55f)); float q = clampf(v, 0, 1); U.box(x, y + h * .28f, tmax(w * q, h * .44f), h * .44f, h * .22f, c); U.box(x + w * q - 2, y - 4, 4, h + 8, 2, CREAM); if (label) { if (g_themed) U.tag(x - 8, y - 26, Ui::width(label, 11) + 16, 21); U.textf(x, y - 21, 11, 0, CREAM, "%s", label); }
}
