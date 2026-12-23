#pragma once
#include "art.h"
#include "audio.h"
// Screens, sidebar, input and the save file.
struct Input { float mx = 0, my = 0; bool click = false, up = false, rclick = false, shift = false, key[256] = {}; };
static Input IN;
enum { SC_TITLE, SC_MAPS, SC_PLAY, SC_BOOK, SC_MISSIONS, SC_VOWS, SC_ALTAR };
static int g_wonBones = 0;  // what the game that just ended paid
static float g_popIn = 0;   // an announcement on its way in
static bool g_focusPause = true;  // pause when the window loses focus
static int g_kept[NVOW] = {};  // the hardest setting each vow was ever kept on, plus one. 0: never
static int g_misBest[NMIS] = {}, g_bookTower = 0; static bool g_fresh = false;  // fresh: the mission just won unlocked something new
static int g_scr = SC_TITLE, g_back = SC_TITLE; static bool g_pause = false, g_quitReq = false, g_fsReq = false; static float g_t = 0;
static int g_sel = -1, g_place = -1, g_speed = 1, g_pickMap = 0, g_pickDiff = 0, g_bookTab = 0; static bool g_auto = false, g_dragging = false; static float g_msgT = 0; static std::string g_msg; static int g_sellAsk = -1; static bool g_goAsk = false;
static int g_best[NMAPS][NDIFF] = {}; static bool g_medal[NMAPS][NDIFF] = {}; static bool g_hasSave = false; static std::string g_dir;
static const Col CREAM = 0xFF6A9EC4, BROWN = 0xFF0A1018, FAINT = 0xFF1C3450;  // parchment, ink, faded ink (0xAABBGGRR)
static const int C_GO = 0x3C5C24, C_BLUE = 0x2C4460, C_ORANGE = 0x7C4818, C_RED = 0x8C1C1C, C_OFF = 0x34282C, C_MOSS = 0x1C4C18;  // what the stone of a button is stained with
static const int GILT = 0xE8D070, BLOOD = 0x9C1414;

// ---------------------------------------------------------------- saving
static void saveSettings() {
    if (g_dir.empty()) return; FILE* f = fopen((g_dir + "grimtroop.cfg").c_str(), "w"); if (!f) return;
    fprintf(f, "v1 %f %f %d\n", (float)g_volSfx, (float)g_volMus, (int)g_auto); for (int m = 0; m < OLDMAPS; m++) for (int d = 0; d < 3; d++) fprintf(f, "%d %d ", g_best[m][d], (int)g_medal[m][d]); for (int d = 3; d < NDIFF; d++) for (int m = 0; m < OLDMAPS; m++) fprintf(f, "%d %d ", g_best[m][d], (int)g_medal[m][d]); fprintf(f, "%u ", g_unl); for (int m = 0; m < OLDMIS; m++) fprintf(f, "%d ", g_misBest[m]); fprintf(f, "%d ", g_bones); for (int m = OLDMAPS; m < MIDMAPS; m++) for (int d = 0; d < NDIFF; d++) fprintf(f, "%d %d ", g_best[m][d], (int)g_medal[m][d]); fprintf(f, "%d ", g_heroPick); fprintf(f, "%u ", g_vows); for (int v = 0; v < NVOW; v++) fprintf(f, "%d ", g_kept[v]);
    fprintf(f, "xp %u %.2f %d ", g_own, g_troop, (int)T_COUNT); for (double x : g_txp) fprintf(f, "%.2f ", x); fprintf(f, "%d ", (int)NRELIC); for (int r : g_relic) fprintf(f, "%d ", r); fprintf(f, "focus %d ", (int)g_focusPause); fprintf(f, "mis %d ", NMIS - OLDMIS); for (int m = OLDMIS; m < NMIS; m++) fprintf(f, "%d ", g_misBest[m]); fprintf(f, "maps %d ", NMAPS - MIDMAPS); for (int m = MIDMAPS; m < NMAPS; m++) for (int d = 0; d < NDIFF; d++) fprintf(f, "%d %d ", g_best[m][d], (int)g_medal[m][d]); fclose(f);  // whatever comes later goes last, in the order it came, so older files still load
}
static int mapBones(int map, int diff) { return (MAP_BONES[diff] * gradePct(MD[map].grade[0]) + 50) / 100; }
static int againBones(int map, int diff) { return tmax(1, mapBones(map, diff) / 5); }
// Settings from when bones only added up. Whoever had something keeps it, and gets the bones their wins would have paid.
static void carryOver(int old) {
    g_own = STARTERS; g_troop = 0; memset(g_txp, 0, sizeof g_txp); memset(g_relic, 0, sizeof g_relic); int lv = old >= OLD_MISSION_BONES || g_unl ? MISSION_LEVEL : 1;
    if (old > 0 || g_unl) for (int t = 0; t < T_COUNT; t++) if (t != T_HERO) g_txp[t] = RANK_XP[2];  // third upgrades were free
    for (auto& s : STEP) if (old >= s.bones) {
        if (s.hero || s.towers == 1u << T_HERO) lv = tmax(lv, HE[s.hero].level); else g_own |= s.towers;
        for (int t = 0; t < T_COUNT; t++) if (s.fourths >> t & 1) g_txp[t] = RANK_XP[unlocked(UN_HORROR) ? 5 : 4];
    }
    g_troop = troopNeed(lv); g_bones = 0; for (int m = 0; m < NMAPS; m++) for (int d = 0; d < NDIFF; d++) if (g_medal[m][d]) g_bones += mapBones(m, d);
    for (int i = 0; i < NMIS; i++) if (unlocked(i)) g_bones += misBones(i); for (int v = 0; v < NVOW; v++) g_bones += STAR_BONES * g_kept[v];
}
static void loadSettings() {
    FILE* f = fopen((g_dir + "grimtroop.cfg").c_str(), "r"); if (!f) return; float a, b; int c;
    if (fscanf(f, "v1 %f %f %d", &a, &b, &c) == 3) { g_volSfx = tclamp(a, 0.f, 1.f); g_volMus = tclamp(b, 0.f, 1.f); g_auto = c != 0; for (int m = 0; m < OLDMAPS; m++) for (int d = 0; d < 3; d++) { int x, y; if (fscanf(f, "%d %d", &x, &y) == 2) { g_best[m][d] = x; g_medal[m][d] = y != 0; } }
        for (int d = 3; d < NDIFF; d++) for (int m = 0; m < OLDMAPS; m++) { int x, y; if (fscanf(f, "%d %d", &x, &y) == 2) { g_best[m][d] = x; g_medal[m][d] = y != 0; } }
        unsigned u; if (fscanf(f, "%u", &u) == 1) g_unl = u & ((1u << NMIS) - 1); for (int m = 0; m < OLDMIS; m++) { int x; if (fscanf(f, "%d", &x) == 1) g_misBest[m] = x; } int x; if (fscanf(f, "%d", &x) == 1) g_bones = tmax(0, x); else g_bones = 0;
        for (int m = OLDMAPS; m < MIDMAPS; m++) for (int d = 0; d < NDIFF; d++) { int p, q; if (fscanf(f, "%d %d", &p, &q) == 2) { g_best[m][d] = p; g_medal[m][d] = q != 0; } }
        if (fscanf(f, "%d", &x) == 1) g_heroPick = tclamp(x, 0, NHERO - 1);
        if (fscanf(f, "%u", &u) == 1) g_vows = u & ((1u << NVOW) - 1); for (int v = 0; v < NVOW; v++) if (fscanf(f, "%d", &x) == 1) g_kept[v] = tclamp(x, 0, NDIFF);
        double tx; int n = 0; if (fscanf(f, " xp %u %lf %d", &u, &tx, &n) != 3) carryOver(g_bones);
        else { g_own = STARTERS | u; g_troop = tclamp(tx, 0., 1e9); for (int t = 0; t < n; t++) if (fscanf(f, "%lf", &tx) == 1 && t < T_COUNT) g_txp[t] = tclamp(tx, 0., 1e9); if (fscanf(f, "%d", &n) == 1) for (int r = 0; r < n; r++) if (fscanf(f, "%d", &x) == 1 && r < NRELIC) g_relic[r] = tclamp(x, 0, 3); if (fscanf(f, " focus %d", &x) == 1) g_focusPause = x != 0; if (fscanf(f, " mis %d", &n) == 1) for (int m = 0; m < n; m++) if (fscanf(f, "%d", &x) == 1 && m + OLDMIS < NMIS) g_misBest[m + OLDMIS] = x;
            if (fscanf(f, " maps %d", &n) == 1) for (int m = MIDMAPS; m < MIDMAPS + n; m++) for (int d = 0; d < NDIFF; d++) { int p, q; if (fscanf(f, "%d %d", &p, &q) == 2 && m < NMAPS) { g_best[m][d] = p; g_medal[m][d] = q != 0; } } } }
    fclose(f);
}
static void saveGame() {  // only ever called between rounds
    if (g_dir.empty() || G.mission >= 0) return;  // missions are short and never touch the saved game
    FILE* f = fopen((g_dir + "grimtroop.sav").c_str(), "w"); if (!f) return; int n = 0; for (auto& t : G.tw) n += t.alive;
    fprintf(f, "v2 %d %d %d %f %d %d %lld %f %f %d\n", G.map, G.diff, G.round, G.cash, G.lives, (int)G.won, G.pops, G.cdCry, G.cdRally, n);
    for (auto& t : G.tw) if (t.alive) fprintf(f, "%d %f %f %d %d %d %d %f %lld %d %d %d %d\n", t.type, t.x, t.y, t.up[0], t.up[1], t.tgt + (t.legend ? 8 : 0), t.lv, t.xp, t.pops, t.spent, t.up[2], (int)t.horror, t.fed);  // the last three are new in v2. 8 on top of the aim marks a legend
    fprintf(f, "hero %d\nvows %u %u\n", G.hero, G.vows, G.draw); fclose(f); g_hasSave = true;  // after the towers, where older versions stop reading
}
static bool loadGame() {
    FILE* f = fopen((g_dir + "grimtroop.sav").c_str(), "r"); if (!f) return false; int m, d, r, lv, w, n, ver = 0; double cash; long long pops; float c1, c2; bool ok = false;
    if (fscanf(f, "v%d", &ver) == 1 && (ver == 1 || ver == 2) && fscanf(f, "%d %d %d %lf %d %d %lld %f %f %d", &m, &d, &r, &cash, &lv, &w, &pops, &c1, &c2, &n) == 10 && m >= 0 && m < NMAPS && d >= 0 && d < NDIFF && r >= 0 && lv > 0 && n >= 0 && n < 2000) {
        { const uint32_t keep = g_vows; g_vows = 0; startGame(m, d); g_vows = keep; } G.round = r; G.cash = cash; G.lives = tmin(lv, G.livesMax); G.won = G.wonShown = w != 0; G.pops = pops; G.cdCry = c1; G.cdRally = c2; ok = true;
        for (int i = 0; i < n; i++) { Tower t; if (fscanf(f, "%d %f %f %d %d %d %d %f %lld %d", &t.type, &t.x, &t.y, &t.up[0], &t.up[1], &t.tgt, &t.lv, &t.xp, &t.pops, &t.spent) != 10 || t.type < 0 || t.type >= T_COUNT) { ok = false; break; } int hr = 0; if (ver >= 2 && fscanf(f, "%d %d %d", &t.up[2], &hr, &t.fed) != 3) { ok = false; break; } t.horror = hr != 0 && t.type != T_HERO; for (int k = 0; k < 3; k++) t.up[k] = tclamp(t.up[k], 0, 5); t.lv = tclamp(t.lv, 1, 10); t.legend = t.tgt >= 8; t.tgt = tclamp(t.legend ? t.tgt - 8 : t.tgt, 0, 3); if (t.legend) { t.legend = false; t.legend = canLegend(t) && !legendTaken(t.type); } if (facesYou(t.type)) t.ang = PI / 2; G.tw.push_back(t); }
        int h; if (ok && fscanf(f, " hero %d", &h) == 1 && h >= 0 && h < NHERO) G.hero = h; else if (hero()) G.hero = H_MARROW;  // a save from when there was only the captain
        unsigned vs, dr; if (ok && fscanf(f, " vows %u %u", &vs, &dr) == 2) { G.vows = vs & ((1u << NVOW) - 1); G.draw = dr; if (vow(V_GLASS)) G.lives = G.livesMax = 1; }
        refreshStats();
    }
    fclose(f); return ok;
}
static void dropSave() { if (!g_dir.empty()) { DeleteFileA((g_dir + "grimtroop.sav").c_str()); DeleteFileA((g_dir + "poptroop.sav").c_str()); DeleteFileA((g_dir + "timmy.sav").c_str()); }  // the last two are from before the renames: they must not come back to life
 g_hasSave = false; }
static void noteBest() {
    const bool now = G.won && !G.wonShown; g_wonBones = 0;  // bones are paid once, at the moment of winning
    if (G.mission >= 0) { g_misBest[G.mission] = tmax(g_misBest[G.mission], G.round); if (G.won) { g_fresh = !unlocked(G.mission); g_unl |= 1u << G.mission; if (g_fresh) snd(SFX_UNLOCK); if (now) g_bones += g_wonBones = g_fresh ? misBones(G.mission) : MIS_AGAIN; } saveSettings(); return; }
    if (vowMercy(G.vows)) { saveSettings(); return; }  // made easier: XP still counts, records, medals and bones don't
    if (now) { g_wonBones = g_medal[G.map][G.diff] ? againBones(G.map, G.diff) : mapBones(G.map, G.diff); for (int v = 0; v < NVOW; v++) if (vow(v)) g_wonBones += STAR_BONES * tmax(0, G.diff + 1 - g_kept[v]); g_bones += g_wonBones; }
    if (G.won) for (int v = 0; v < NVOW; v++) if (vow(v)) g_kept[v] = tmax(g_kept[v], G.diff + 1);
    g_best[G.map][G.diff] = tmax(g_best[G.map][G.diff], G.round); if (G.won) g_medal[G.map][G.diff] = true; saveSettings(); }

// ---------------------------------------------------------------- widgets
static bool over(float x, float y, float w, float h) { return IN.mx >= x && IN.my >= y && IN.mx < x + w && IN.my < y + h; }
static void panel(float x, float y, float w, float h, Col a = CREAM, float out = 4) {  // burnt parchment on a slab in a braided stone frame; the frame reaches this far outside the given box
    float cx = x + w / 2, cy = y + h / 2, hw = w / 2 + out, hh = h / 2 + out, fw = out + 4; boxShadow(cx + 3, cy + 6, hw, hh, 2, 0.6f, 7);
    Prim& f = box(cx, cy, hw, hh, 0, rgb(0x6C5C64), rgb(0xCB9551), M_FRAME, 1.5f); f.p[1] = fw * X.k; box(cx, cy, hw - fw, hh - fw, 0, rgb(0x2B2223), rgb(0x161314), M_SLAB);
    box(cx, cy, hw - fw, hh - fw, 0, a, dark(a, 0.10f), M_PAPER).ex = tmin(w, h) > 320 ? 1.f : 0.30f;  /* small panels need their edges for text */
}
static bool button(float x, float y, float w, float h, const char* s, int col, float size = 14, bool on = true) {
    bool hv = on && over(x, y, w, h), off = !on || col == C_OFF; Col c = rgb(on ? col : C_OFF); if (hv) c = mixc(c, rgb(0xC27638), 0.30f);
    box(x + w / 2, y + h / 2, w / 2, h / 2, 1, c, rgb(off && !hv ? 0x5A402F : hv ? 0xD1A36D : 0x986131), M_BUTTON, 2);
    if (s && *s) { float tw = textW(s, size, 1.1f), room = w - 20; if (tw > room) size *= room / tw; text(x + w / 2, y + h / 2 - size / 2, s, size, rgb(hv ? 0xEDF5F4 : off ? 0xC8BC94 : 0xF0E8A8), 0, 1.1f, 1.6f); }  // a long label shrinks to fit
    if (hv && IN.click) { IN.click = false; snd(SFX_CLICK); return true; } return false;
}
static void coin(float x, float y, float r) { for (int i = 0; i < 4; i++) { static const float q[4][2] = {{-0.55f, 0.35f}, {0.55f, 0.42f}, {-0.1f, 0.05f}, {0.15f, -0.45f}}; ell(x + q[i][0] * r, y + q[i][1] * r, r * 0.72f, r * 0.48f, rgb(0xD3B56A), rgb(0x9A7D2D), M_METAL, 1.2f).seed = i * 0.3f; } }  // a little heap
static void say(const std::string& s) { g_msg = s; g_msgT = 2.2f; snd(SFX_NO); }
static bool slider(float x, float y, float w, const char* name, volatile float& v) {
    text(x, y, name, 12, BROWN, -1, 1.15f); float bx = x + 90, bw = w - 90; box(bx + bw / 2, y + 6, bw / 2 + 2, 5, 4, rgb(0x161314), rgb(0x382A21), 0, 1.5f); if (v > 0.02f) box(bx + bw * v / 2, y + 6, bw * v / 2, 3.4f, 3, rgb(0xBC4042), rgb(0x5B2C2D), M_RUBBER); skull(bx + bw * v, y + 5, 10);
    static const void* held = 0; if (over(bx - 10, y - 8, bw + 20, 28) && IN.click) held = (const void*)&v; if (IN.up && held == (const void*)&v) { held = 0; snd(SFX_POP); saveSettings(); } if (held == (const void*)&v) v = tclamp((IN.mx - bx) / bw, 0.f, 1.f); return held == (const void*)&v;
}
static bool g_choose = false;  // the hero picker is open. The game waits.
static void playMapMusic() { const MapDef& m = MD[G.map]; music(m.tune, m.bpm, m.key, m.lead); }
static void enterGame() { g_scr = SC_PLAY; g_pause = g_choose = false; g_sel = g_place = -1; g_speed = 1; g_sellAsk = -1; g_dragging = false; playMapMusic(); }

// ---------------------------------------------------------------- heroes
static void heroPic(int k, int lv, float time) { g_heroArt = k; drawTower(T_HERO, 0, 0, -PI / 2, 0, time, lv, 0, true); g_heroArt = -1; }
// Everything there is to know about one hero. In the picker and in the handbook.
static bool heroCard(int k, float x, float y, float w, float h, bool pick) {
    const HeroDef& d = HE[k]; const bool open = heroOpen(k), hv = pick && over(x, y, w, h), rich = !pick || G.cash >= costOf(d.cost, -999, -999); if (hv && open) glow(x + w / 2, y + h / 2, w * 0.8f, rgb(0xD3B56A, 0.5f));
    panel(x, y, w, h, open ? hv ? rgb(0xD8B868) : CREAM : rgb(0x8C7C68)); box(x + 50, y + 58, 42, 48, 2, rgb(0x382028), rgb(0x614C4F), M_NICHE, 1.6f); { Push p(at(x + 50, y + 66, 0, 1.45f, open ? 1.f : 0.35f)); heroPic(k, hv ? 10 : 1, hv || !pick ? g_t : 0.4f); }
    text(x + 104, y + 12, d.name, 15, BROWN, -1, 1.35f); text(x + w - 14, y + 14, money(pick ? costOf(d.cost, -999, -999) : d.cost).c_str(), 12, rich ? K(0x945C08) : K(0x9C1414), 1, 1.25f); text(x + 104, y + 34, d.job, 11, K(0x7C1010), -1, 1.25f);
    float q = y + 54; q += textBox(x + 104, q, w - 118, d.desc, 10.5f, BROWN, 1.5f) + 3; q += textBox(x + 104, q, w - 118, d.tip, 10.5f, K(C_MOSS), 1.5f); q = tmax(q + 8, y + 118);
    if (!open) { textBox(x + 14, q, w - 28, fmt("Joins at troop level %d. You are level %d.", d.level, troopLevel()).c_str(), 12, K(0x7C1010), 1.5f, 1.2f); q += 24; }
    for (int i = 0; i < 2; i++) { const char* s = d.lv[i ? 6 : 3]; const char* c = strchr(s, ':'); std::string t = c ? c + 2 : s; size_t e = t.rfind(" (key"); if (e != std::string::npos) t = t.substr(0, e) + "."; if (!t.empty() && t[0] >= 'a') t[0] -= 32; text(x + 14, q, fmt("Level %d: %s", i ? 6 : 3, d.ab[i]).c_str(), 11.5f, BROWN, -1, 1.25f); q += 17; q += textBox(x + 14, q, w - 28, t.c_str(), 10.5f, BROWN, 1.5f) + 6; }
    { std::string t = std::string("Level 10: ") + d.lv[10]; size_t e = t.find(" Abilities"); if (e != std::string::npos) t = t.substr(0, e); textBox(x + 14, q, w - 28, t.c_str(), 10.5f, K(C_MOSS), 1.5f); }
    if (hv && IN.click) { IN.click = false; if (!open) say(fmt("Joins at troop level %d", d.level)); else if (!rich) say("Not enough money yet"); else { snd(SFX_CLICK); return true; } } return false;
}
static void openChooser() { g_choose = true; g_place = g_sel = -1; IN.key[(int)TD[T_HERO].key] = false; IN.key[VK_ESCAPE] = false; snd(SFX_CLICK); }
static void screenChoose() {
    box(640, 360, 640, 360, 0, rgb(0x05040A, 0.80f), rgb(0x05040A, 0.80f)); text(640, 14, "Pick your hero", 28, rgb(0xDCD483), 0, 1.4f, 3, rgb(0xC27638), 0, M_METAL); text(640, 52, "One for this whole game. Once placed, there is no changing your mind.", 12, rgb(0xCBAD91), 0, 1.15f, 1.6f);
    for (int k = 0; k < NHERO; k++) if (heroCard(k, 52 + (k % 3) * 396.f, 82 + (k / 3) * 306.f, 384, 292, true)) { g_heroPick = k; saveSettings(); g_choose = false; g_place = T_HERO; g_dragging = false; IN.up = false; return; }
    if (button(1112, 16, 124, 38, "Not yet", C_RED, 13) || IN.rclick || IN.key[VK_ESCAPE] || IN.key[(int)TD[T_HERO].key]) { g_choose = false; IN.rclick = false; }
}

// ---------------------------------------------------------------- progress: troop level, bones, and what was just learned
static void fitText(float x, float y, const char* s, float size, Col c, float w, float wt = 1.15f) { float tw = textW(s, size, wt); text(x, y, s, tw > w ? size * w / tw : size, c, -1, wt); }
static void fitBox(float x, float y, float w, float room, const char* s, float size, Col c, float ld) {  // a text that gets smaller until it fits
    for (const size_t n = g_pr.size();; size -= 0.4f) { const float h = textBox(x, y, w, s, size, c, ld); if (h <= room || size < 7.5f) return; g_pr.resize(n); }
}
static void xpBar(float x, float y, float w, float f, float h = 5) { box(x + w / 2, y, w / 2, h, h - 1, rgb(0x161314), rgb(0x382A21), 0, 1.5f); if (f > 0.03f) box(x + w * f / 2, y, w * f / 2, h - 1.4f, h - 2, rgb(0xEBDCB0), rgb(0xA8996B), M_BONE); }
static float rankPart(int t) { const int r = towerRank(t); return r >= NRANK ? 1.f : (float)tclamp((g_txp[t] - RANK_XP[r - 1]) / (RANK_XP[r] - RANK_XP[r - 1]), 0., 1.); }  // how far to the next rank
static int xpLeft(int t, int rank) { return (int)ceil(tmax(0., RANK_XP[rank - 1] - g_txp[t])); }
static std::string levelBrings(int lv) {
    if (lv == MISSION_LEVEL) return "missions and vows"; for (auto& h : HE) if (h.level == lv) return h.name; for (int i = 1; i < 3; i++) if (RELIC_LEVEL[i] == lv) return i == 1 ? "relics two deep" : "relics three deep"; return "";
}
static void troopPanel(float x, float y, float w, bool gain) {  // 80 high
    panel(x, y, w, 80); const int lv = troopLevel(); text(x + 14, y + 12, fmt("Level %d", lv).c_str(), 14, BROWN, -1, 1.3f);
    const std::string side = gain && G.xpGain >= 1 ? fmt("+%s XP", money(G.xpGain).c_str() + 1) : std::string(TITLE[lv / 5]); const float room = w - 80 - textW(fmt("Level %d", lv).c_str(), 14, 1.3f) - textW(gain && g_wonBones && G.won ? fmt("+%d", g_wonBones).c_str() : money(g_bones).c_str() + 1, 14, 1.3f);
    if (textW(side.c_str(), 11, 1.15f) < room * 1.5f) fitText(x + 24 + textW(fmt("Level %d", lv).c_str(), 14, 1.3f), y + 14, side.c_str(), 11, K(0x7C1010), room);  // left out when it would shrink to a speck
    const std::string b = gain && g_wonBones && G.won ? fmt("+%d", g_wonBones) : money(g_bones).substr(1); text(x + w - 14, y + 12, b.c_str(), 14, gain && g_wonBones && G.won ? K(C_MOSS) : BROWN, 1, 1.3f); bones(x + w - 30 - textW(b.c_str(), 14, 1.3f), y + 19, 9, 0);
    if (lv >= MAXLEVEL) { text(x + 14, y + 40, "Nobody has buried more.", 11, K(C_MOSS), -1, 1.15f); xpBar(x + 14, y + 63, w - 28, 1); return; }
    int nx = lv + 1; while (nx < MAXLEVEL && levelBrings(nx).empty()) nx++; const std::string s = levelBrings(nx).empty() ? fmt("%d XP to level %d", (int)ceil(troopNeed(lv + 1) - g_troop), lv + 1) : fmt("Level %d: %s", nx, levelBrings(nx).c_str());
    fitText(x + 14, y + 38, s.c_str(), 11, K(C_MOSS), w - 28); xpBar(x + 14, y + 63, w - 28, (float)tclamp((g_troop - troopNeed(lv)) / (troopNeed(lv + 1) - troopNeed(lv)), 0., 1.));
}
static float g_newT = 0; static News g_new = {-1, 0};  // what is being announced, and how much longer it stays up
static const char* rankGives(int t, int n) {
    static const char* const g[] = {"", "", "Knows its second upgrades now.", "Knows its third upgrades now.", "Fourth upgrades: the big ones.", "It can become a legend.", "Two of these can become a horror."}; return n == 5 && fullTier(t) == 5 ? "Fifth upgrades, and its legend." : g[n];
}
static void announce(float dt) {
    if (g_newT > 0) g_newT -= dt; if (g_newT <= 0 && !g_news.empty()) { g_new = g_news.front(); g_news.erase(g_news.begin()); g_newT = g_news.size() > 2 ? 2.5f : 4; g_popIn = 0.3f; snd(g_new.tower < 0 || g_new.n >= 4 ? SFX_UNLOCK : SFX_LEVEL); } if (g_newT <= 0) return;
    g_popIn = tmax(0.f, g_popIn - dt); const int t = g_new.tower, n = g_new.n; const float x = 340, y = 62 - 150 * g_popIn / 0.3f; int hk = -1; if (t < 0) for (int k = 0; k < NHERO; k++) if (HE[k].level == n) hk = k;
    panel(x, y, 320, 78, rgb(0xD8B868)); glow(x + 46, y + 40, 60, rgb(0xE8B040, 0.7f));
    if (t >= 0) { const int up[3] = {tmin(n, 5), tmin(n, 2), 0}; Push p(at(x + 46, y + 42, 0, t == T_TITAN ? 0.9f : 1.2f)); drawFull(t, up, -PI / 2, 0, g_t, 1, 0, true, false, false); if (t == T_PLANE) drawPlane(up[0], up[1], -PI / 2, g_t); }
    else if (hk >= 0) { Push p(at(x + 46, y + 46, 0, 1.15f)); heroPic(hk, 1, g_t); } else skull(x + 46, y + 38, 22);
    text(x + 92, y + 13, t >= 0 ? fmt("Rank %s", ROMAN[n]).c_str() : fmt("Troop level %d", n).c_str(), 11, K(0x7C1010), -1, 1.2f); fitText(x + 92, y + 31, t >= 0 ? TD[t].name : hk >= 0 ? fmt("%s joins you", HE[hk].name).c_str() : TITLE[n / 5], 16, BROWN, 216, 1.3f);
    const std::string s = t >= 0 ? rankGives(t, n) : n == MISSION_LEVEL ? "Missions and vows are open." : hk >= 0 ? "Press T to pick a hero." : n == RELIC_LEVEL[1] || n == RELIC_LEVEL[2] ? "Relics go deeper now." : "Towers learn a little faster."; fitText(x + 92, y + 56, s.c_str(), 10.5f, K(C_MOSS), 216);
}

// ---------------------------------------------------------------- title, map picker, handbook
static void bgJungle() {
    // a swamp at night: fire somewhere behind the ruins, smoke across the sky, nothing moving but the leaves
    box(640, 360, 640, 360, 0, rgb(0x0A0A12), rgb(0x4B2A2A)); glow(640, 520, 760, rgb(0x986131, 0.55f)); glow(640, 540, 380, rgb(0xC27638, 0.45f));
    for (int i = 0; i < 9; i++) { float x = fmodf(i * 211.f + g_t * (4 + i % 3 * 2), 1700) - 200, y = 60 + (i * 97 % 260); Prim& p = put(S_ELL, M_SMOKE, x, y, 260, 90, rgb(i & 1 ? 0x362A30 : 0x4B3B40, 0.55f), 0); p.seed = i * 0.61f; }
    for (int i = 0; i < 8; i++) { float x = i * 178.f + 10, h = 60.f + (i * 67 % 90); box(x, 500 - h * 0.4f, 34 + i % 3 * 9, h + 40, 3, rgb(0x2B2223), rgb(0x161314), M_ROCK, 2); if (i % 2 == 0) for (int k = -1; k <= 1; k++) box(x + k * 26.f, 500 - h * 1.4f - 44, 8, 12, 1, rgb(0x2B2223), rgb(0x161314), M_ROCK); }  // broken towers
    for (int i = 0; i < 9; i++) ell(i * 170.f + 10, 612 + (i * 47 % 50), 130, 130, rgb(0x283C3D), rgb(0x161314), M_LEAF);
    ell(640, 900, 1150, 420, K(0x4C6034), K(0x5C6C3C), M_GRASS, 2);
    for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i < 7; i++) { Push p(at(640 + sd * 640, i < 4 ? 0.f : 720.f, 0)); float an = i < 4 ? 0.12f + i * 0.42f : -0.2f - (i - 4) * 0.42f; an += sinf(g_t * 0.7f + i) * 0.03f; Push q(at(0, 0, sd > 0 ? PI - an : an)); ell(110, 0, 120, 30, rgb(i & 1 ? 0x445D3E : 0x324B38), rgb(i & 1 ? 0x2B561D : 0x0C2E0E), M_LEAF, 2.2f); line(10, 0, 215, 0, 2.4f, rgb(0x576E44, 0.8f)); }
    for (int i = 0; i < 26; i++) { float t = fmodf(g_t * (0.05f + i % 4 * 0.012f) + i * 0.137f, 1.f); glow(fmodf(i * 331.3f, 1280) + sinf(t * 9 + i) * 26, 720 - t * 620, 5, rgb(0xCB9551, 0.9f * sinf(t * PI))); }
}
static void bgWall() {  // behind the map picker and the handbook
    box(640, 360, 640, 360, 0, rgb(0x4B3B40), rgb(0x362A30), M_SLAB); for (int i = -1; i <= 1; i += 2) { glow(640 + i * 640.f, 360, 460 + sinf(g_t * 7 + i) * 8, rgb(0x986131, 0.40f)); }
    box(640, 360, 640, 360, 0, rgb(0x05040A, 0.8f), 0, M_VIGN);
}
static void focusLost() { if (g_focusPause && g_scr == SC_PLAY && !G.over && (G.active || (g_auto && G.round > 0))) g_pause = true; }  // the window calls this
static void focusButton(float x, float y, float w, float h) { if (button(x, y, w, h, g_focusPause ? "Pause on focus lost: on" : "Pause on focus lost: off", g_focusPause ? C_GO : C_OFF, 12)) { g_focusPause = !g_focusPause; saveSettings(); } }
static bool relicOpen(int r) { return g_relic[r] < 3 && troopLevel() >= RELIC_LEVEL[g_relic[r]]; }
static bool altarCalls() { for (int t = 0; t < T_COUNT; t++) if (BONE_COST[t] && !(g_own >> t & 1) && g_bones >= BONE_COST[t]) return true; for (int r = 0; r < NRELIC; r++) if (relicOpen(r) && g_bones >= RELIC_COST[g_relic[r]]) return true; return false; }  // is there anything to spend on?
static bool buyTroop(int t) { if (!BONE_COST[t] || (g_own >> t & 1) || g_bones < BONE_COST[t]) return false; g_bones -= BONE_COST[t]; g_own |= 1u << t; snd(SFX_UNLOCK); saveSettings(); return true; }
static bool buyRelic(int r) { if (!relicOpen(r) || g_bones < RELIC_COST[g_relic[r]]) return false; g_bones -= RELIC_COST[g_relic[r]++]; snd(SFX_FIFTH); saveSettings(); return true; }
static void relicArt(int r, float time) {  // about 44 across
    const Col bone = K(0xE8DCC0);
    switch (r) {
    case R_PURSE: ell(0, 8, 15, 12, K(0x6C4C30), K(0x2C1C10), M_FUR, 1.4f); ell(0, -5, 9, 3.6f, INK, INK); ring(0, -5, 9, 2, K(0xA8804C)); gold(-3, -9, 4); gold(5, -7, 3.4f); gold(16, 16, 3.4f); break;
    case R_COFFINS: for (int i = 0; i < 3; i++) { const float y = 14.f - i * 13, x = i == 1 ? 3.f : i == 2 ? -2.f : 0; trap(x, y, 6, 19, 0.6f, K(0x8C6034), K(0x4C301C), M_WOOD, 1.5f, PI / 2); line(x - 6, y, x + 4, y, 1.6f, bone, M_BONE, 0.6f); } break;
    case R_STONE: box(-2, 9, 19, 7, 2, K(0x8C8478), K(0x4C4640), M_ROCK, 1.5f); { Push p(at(3, -5, 0.35f)); tri(9, 0, 5, 11, K(0xE0E4EC), K(0x7C8698), M_METAL, 1.4f, PI / 2); box(-6, 0, 5, 5, 0, K(0xC8D0DC), K(0x7C8698), M_METAL, 1.4f); box(-15, 0, 6, 3, 1, K(0x6C4828), K(0x38241C), M_WOOD, 1.2f); } break;
    case R_EYE: ell(0, 0, 20, 13, K(0x2C2A34), K(0x100E14), M_FUR, 1.5f); ell(0, 0, 11, 10.5f, K(0xE8B030), K(0x8C4C10), M_RUBBER, 1.4f); ell(0, 0, 5, 6.5f, INK, INK); ell(-3.4f, -4, 2.2f, 1.8f, K(0xFFFFFF), K(0xFFFFFF)); for (int i = -2; i <= 2; i++) line(i * 7.f, -11.f + fabsf((float)i), i * 9.f, -18.f + abs(i) * 2.f, 3, K(0x24222C), M_FUR, 1); break;
    case R_PLATE: ell(0, 7, 21, 9, K(0xC8A050), K(0x5C3C18), M_METAL, 1.5f); ell(0, 6, 15, 5.6f, K(0x4C3014), K(0x7C5820)); for (int i = 0; i < 4; i++) gold(-8.f + i * 5.4f, 3.f - (i & 1) * 4, 4); gold(0, -14, 3.6f); break;
    case R_SCALES: line(0, -16, 0, 14, 3, K(0xB88840), M_METAL, 1.2f); box(0, 17, 10, 3, 1, K(0xB88840), K(0x5C3C18), M_METAL, 1.3f); line(-16, -8, 16, -16, 2.6f, K(0xB88840), M_METAL, 1.2f); for (int i = -1; i <= 1; i += 2) { const float y = i < 0 ? 7.f : -2.f, t0 = i < 0 ? -8.f : -16.f; line(i * 16.f, t0, i * 16.f - 6, y, 1, bone); line(i * 16.f, t0, i * 16.f + 6, y, 1, bone); ell(i * 16.f, y, 8, 3.6f, K(0xC89848), K(0x6C4418), M_METAL, 1.2f); } gold(-16, 3, 3.4f); break;
    case R_STORIES: { Push p(at(0, 4, 0, 1.05f)); heroPic(H_MARROW, 5, time); } break;
    default: for (int i = 0; i < 3; i++) { static const int c[] = {0x7C2420, 0x2C4C38, 0x3C3058}; const float y = 14.f - i * 9, x = i == 1 ? 2.f : i == 2 ? -3.f : 0; box(x, y, 18, 4.4f, 1, K(c[i]), dark(K(c[i]), 0.5f), M_FUR, 1.4f); box(x + 12, y, 5, 2.8f, 0, K(0xE0D0A8), K(0xA89468), M_PAPER); } candle(-6, -9, 7, 3, time); break;
    }
}
static void screenAltar() {
    bgWall(); text(640, 14, "Bone Altar", 32, rgb(0xDCD483), 0, 1.4f, 3, rgb(0xC27638), 0, M_METAL); text(640, 54, "Bones come from winning maps and missions, and from keeping vows. A first win pays best.", 12, rgb(0xCBAD91), 0, 1.15f, 1.6f);
    if (button(24, 22, 110, 38, "Back", C_ORANGE, 14) || IN.key[VK_ESCAPE]) { g_scr = g_back == SC_MAPS ? SC_MAPS : SC_TITLE; return; } panel(1096, 18, 160, 46); bones(1122, 41, 12, 0); text(1238, 33, money(g_bones).c_str() + 1, 17, BROWN, 1, 1.35f); const int lv = troopLevel();
    text(24, 80, "New faces", 15, rgb(0xDCD483), -1, 1.35f, 2); text(1256, 82, "They come with their first upgrades and learn the rest by being used.", 11, rgb(0xCBAD91), 1, 1.15f, 1.6f);
    static const int order[] = {T_RANG, T_SAP, T_SNIPER, T_BOAT, T_MAGE, T_MAW, T_OMEN, T_PLANE, T_MILL, T_FRUIT, T_DRUMS, T_TITAN}; int k = 0; for (int t : order) {  // by price
        const float x = 24 + (k % 6) * 206.6f, y = 104 + (k / 6) * 137.f, w = 199, h = 129; k++; const bool have = g_own >> t & 1, can = g_bones >= BONE_COST[t], hv = over(x, y, w, h); panel(x, y, w, h, have ? rgb(0xB4A060) : hv ? rgb(0xD0B080) : rgb(0xB0946C));
        box(x + 37, y + 58, 26, 31, 2, rgb(have ? 0x4C4A22 : 0x382028), rgb(0x614C4F), M_NICHE, 1.6f); { Push p(at(x + 37, y + 60, 0, t == T_TITAN ? 0.86f : 1.1f)); drawTower(t, 0, 0, -PI / 2, 0, hv ? g_t : 0.4f, 1, 0, true); if (t == T_PLANE) drawPlane(0, 0, -PI / 2, g_t); }
        fitText(x + 12, y + 9, TD[t].name, 13, BROWN, w - 24, 1.3f); fitBox(x + 70, y + 27, w - 80, 66, TD[t].desc, 9.5f, BROWN, 1.4f);
        if (have) text(x + w / 2, y + 103, "In the troop", 12, K(C_MOSS), 0, 1.25f); else if (button(x + 12, y + 95, w - 24, 26, fmt("%d bones", BONE_COST[t]).c_str(), can ? C_GO : C_OFF, 12)) { if (!buyTroop(t)) say(fmt("%d bones short", BONE_COST[t] - g_bones)); }
    }
    text(24, 383, "Relics", 15, rgb(0xDCD483), -1, 1.35f, 2); text(1256, 385, "Small, but for good. They do nothing on Oblivion and in missions.", 11, rgb(0xCBAD91), 1, 1.15f, 1.6f);
    for (int r = 0; r < NRELIC; r++) {
        const float x = 24 + (r % 4) * 310.f, y = 407 + (r / 4) * 153.f, w = 302, h = 146; const int n = g_relic[r]; const bool hv = over(x, y, w, h), max = n >= 3, open = relicOpen(r); if (n) glow(x + 40, y + 50, 60, rgb(0xE8B040, 0.2f * n)); panel(x, y, w, h, max ? rgb(0xB4A060) : hv ? rgb(0xD0B080) : rgb(0xB0946C));
        box(x + 44, y + 50, 32, 37, 2, rgb(n ? 0x4C4A22 : 0x382028), rgb(0x614C4F), M_NICHE, 1.6f); glow(x + 44, y + 50, 40, rgb(0xE8A860, 0.55f)); { Push p(at(x + 44, y + 50, 0, 1.4f)); relicArt(r, hv ? g_t : 0.4f); }
        text(x + 88, y + 13, RELIC[r].name, 14, BROWN, -1, 1.35f); textBox(x + 88, y + 34, w - 100, RELIC[r].desc, 10.5f, BROWN, 1.45f);
        for (int i = 0; i < 3; i++) { const float px = x + 96 + i * 66.f; ell(px, y + 85, 6, 6, i < n ? K(0xE8DCC0) : rgb(0x382A21), i < n ? K(0x98805C) : rgb(0x161314), i < n ? M_BONE : M_FLAT, 1.4f); text(px + 11, y + 80, ("+" + fmt(RELIC[r].unit, RELIC[r].by * (i + 1))).c_str(), 10.5f, i < n ? K(C_MOSS) : FAINT, -1, 1.2f); }
        if (max) text(x + w / 2, y + 118, "Whole", 13, K(C_MOSS), 0, 1.3f); else if (!open) { if (button(x + 12, y + 107, w - 24, 30, fmt("At troop level %d", RELIC_LEVEL[n]).c_str(), C_OFF, 12)) say(fmt("You are level %d", lv)); }
        else if (button(x + 12, y + 107, w - 24, 30, fmt("%d bones", RELIC_COST[n]).c_str(), g_bones >= RELIC_COST[n] ? C_GO : C_OFF, 12)) { if (!buyRelic(r)) say(fmt("%d bones short", RELIC_COST[n] - g_bones)); }
    }
}
static void screenTitle() {
    bgJungle(); music(4, 72, 0, 1);
    for (int i = 0; i < 22; i++) { float sp = 14 + (i * 7 % 11) * 3.f, y = 800 - fmodf(g_t * sp + i * 137.f, 940), x = fmodf(i * 211.7f + 60, 640) + sinf(g_t * 0.6f + i) * 16; if (x > 320) x += 640; Push p(at(x, y, 0, 1.3f + (i % 3) * 0.35f)); int bt = i * 5 % B_MINNOW; drawBalloon(bt, i % 9 == 7 ? MOD_REGROW : i % 9 == 4 ? MOD_CAMO : 0, BD[bt].r, (float)i, g_t); }
    { Push p(at(640, 500, 0, 2.4f)); drawCamp(0, 0, 1, g_t, 0); }
    static const int row[9][3] = {{T_SAP, 455, 478}, {T_SNOW, 825, 478}, {T_MAGE, 318, 482}, {T_RANG, 950, 505}, {T_DART, 435, 602}, {T_SNIPER, 845, 602}, {T_CANNON, 318, 628}, {T_TITAN, 975, 628}, {T_HERO, 640, 642}};  // back row first
    for (int i = 0; i < 9; i++) { Push p(at((float)row[i][1], (float)row[i][2], 0, row[i][0] == T_TITAN ? 1.8f : 2.15f)); drawTower(row[i][0], i % 3, (i + 1) % 3, -PI / 2 + sinf(g_t * 0.8f + i) * 0.22f, 0, g_t, 5, (float)i, true); }
    glow(640, 130, 520, rgb(0x05040A, 0.75f)); text(646, 86, "GRIM TROOP", 100, INK, 0, 2.0f, 9); text(640, 76, "GRIM TROOP", 100, rgb(0xDCD483), 0, 2.0f, 5, rgb(0x986131), 0, M_METAL); text(640, 226, "Something breathed into them. Let it out.", 18, rgb(0xCBAD91), 0, 1.15f, 2.4f);
    for (int sd = -1; sd <= 1; sd += 2) skull(640 + sd * 560.f, 128, 38);
    if (g_hasSave) { if (button(500, 274, 280, 52, "Continue", C_GO, 20)) { if (loadGame()) enterGame(); else { dropSave(); say("That save could not be read"); } } }
    else if (button(500, 274, 280, 52, "Play", C_GO, 20)) g_scr = SC_MAPS;
    if (g_hasSave && button(64, 274, 200, 44, "New game", C_BLUE, 15)) g_scr = SC_MAPS;
    if (button(64, g_hasSave ? 330.f : 274.f, 200, 44, doneIn(0, NMIS) < NMIS ? fmt("Missions %d/%d", doneIn(0, NMIS), (int)NMIS).c_str() : "Missions", C_RED, 15)) g_scr = SC_MISSIONS;
    if (button(64, g_hasSave ? 386.f : 330.f, 200, 44, "How to play", C_ORANGE, 15)) { g_scr = SC_BOOK; g_back = SC_TITLE; g_bookTab = 4; }
    if (altarCalls()) glow(1116, 352, 130, rgb(0xE8B040, 0.55f)); if (button(1016, 274, 200, 44, "Fullscreen", C_BLUE, 15)) g_fsReq = true; if (button(1016, 386, 200, 44, "Quit", C_RED, 15)) g_quitReq = true;
    if (button(1016, 330, 200, 44, "Bone Altar", C_GO, 15)) { g_scr = SC_ALTAR; g_back = SC_TITLE; }
    troopPanel(1016, 624, 244, false); panel(20, 580, 244, 124); focusButton(34, 592, 216, 30); slider(36, 640, 208, "Sound", g_volSfx); slider(36, 672, 208, "Music", g_volMus);
}
static const int MEDAL[NDIFF][2] = {{0xD89058, 0xA86030}, {0xD8E0F0, 0x98A4C0}, {0xFFD040, 0xF0A020}, {0xE02828, 0x8C1010}, {0x50D8B8, 0x1C7868}, {0xB868FF, 0x5820A0}};  // a star's two colors for each setting
// ---------------------------------------------------------------- vows
static void cross(float r) { line(-r, r, r, -r, 5, K(0xD02018), 0, 1.6f); }
static void vowArt(int v, float time) {  // about 44 across, on black
    static const int none[3] = {0, 0, 0}; const Col bone = K(0xE8DCC0), red = K(0xD02018);
    switch (v) {
    case V_INFLATE: for (int i = 0; i < 3; i++) for (int k = 0; k <= i; k++) ell(-13.f + i * 13, 15.f - k * 7, 6.5f, 4, K(0xD8B850), K(0x7C5818), M_METAL, 1.2f); line(-15, 2, 8, -15, 3, red, 0, 1.2f); tri(12, -17, 5, 5, red, red, 0, 1.2f, 0.9f); break;
    case V_TAX: coin(4, 9, 15); line(16, -18, 5, 0, 5, bone, M_BONE, 1.2f); for (int i = -1; i <= 1; i++) line(5.f, 0, 1.f + i * 7, 9, 2.6f, bone, M_BONE, 1); break;
    case V_NOSELL: gold(0, 0, 14); ring(0, 0, 9, 1.6f, K(0x8C5C10)); cross(16); break;
    case V_POOR: ell(0, 8, 15, 12, K(0x6C4C30), K(0x2C1C10), M_FUR, 1.4f); ell(0, -5, 9, 3.6f, INK, INK); ring(0, -5, 9, 2, K(0xA8804C)); gold(16, 16, 3.4f); break;
    case V_RICH: trap(0, 2, 11, 19, 0.25f, K(0x6C4828), K(0x38241C), M_WOOD, 1.6f); box(0, 2, 7, 13, 1, INK, INK); coin(0, 5, 9); break;
    case V_FLESH: { Push p(at(2, 3, 0, 0.95f)); drawFull(T_RANG, none, -PI / 2, 0, time, 1, 0, true, false, false); } break;
    case V_IRON: { Push p(at(0, 1, 0, 1.1f)); drawFull(T_CANNON, none, -PI / 2, 0, time, 1, 0, true, false, false); } break;
    case V_LOTS: for (int i = 0; i < 5; i++) { static const float h[] = {15, 19, 7, 17, 13}; float a = (i - 2) * 0.16f; line(i * 4.f - 8, 14, i * 4.f - 8 + sinf(a) * 30, 14 - h[i] * 1.6f, 3, i == 2 ? red : K(0xD8B868), M_WOOD, 1.1f); } ell(0, 14, 13, 7, K(0x7C5030), K(0x3C2418), M_FUR, 1.4f); break;
    case V_ONE: { Push p(at(-7, 4, 0, 0.95f)); drawFull(T_DART, none, -PI / 2, 0, time, 1, 0, true, false, false); } text(13, -16, "1", 24, K(0xDCD483), 0, 1.5f, 2); break;
    case V_STUNT: for (int i = 0; i < 4; i++) ell(-15.f + i * 10, 9.f - i * 5, 5, 5, i < 3 ? K(0xE04040) : K(0x382A21), i < 3 ? K(0x8C1418) : K(0x161314), i < 3 ? M_RUBBER : M_FLAT, 1.3f); { Push p(at(15, -6)); cross(8); } break;
    case V_ALONE: { Push p(at(0, 4, 0, 1.05f, 0.45f)); heroPic(H_MARROW, 1, time); } cross(16); break;
    case V_SMALL: { Push p(at(0, 1, 0, 0.42f)); drawCamp(0, 0, 1, time, 0); } break;
    case V_SHORT: ell(-2, 0, 15, 15, K(0xE8E0C0), K(0x98907C), M_ROCK, 1.2f); ell(5, -4, 13, 13, K(0x0C0810), K(0x0C0810)); for (int i = 0; i < 3; i++) star(10.f + i * 4 - (i & 1) * 12, -10.f + i * 9, 2.4f, 4, 2.4f, bone, bone); break;
    case V_GLASS: candle(0, 17, 15, 6, time); break;
    case V_TOLL: skull(0, -1, 14); ring(0, 0, 19, 2.6f, red); break;
    case V_FAST: for (int i = 0; i < 3; i++) line(-20, -9.f + i * 9, -8.f - (i & 1) * 3, -9.f + i * 9, 2.4f, bone, 0, 1); { Push p(at(5, -2, 0.35f, 1.15f)); drawBalloon(B_RED, 0, BD[B_RED].r, 1, time); } break;
    case V_HIDE: { Push p(at(2, 0, 0, 0.27f)); drawBalloon(B_WHALE, MOD_ARMOR, BD[B_WHALE].r, 1, time); } break;
    case V_PLAGUE: { Push p(at(-7, 12, 0, 0.72f)); drawBalloon(B_GREEN, MOD_REGROW, BD[B_GREEN].r, 1, time); } { Push p(at(6, -8, 0, 0.72f)); drawBalloon(B_PINK, MOD_CURSE, BD[B_PINK].r, 2, time); } break;
    case V_RUSH: trap(0, 0, 14, 13, 0.45f, K(0xC89848), K(0x5C3C18), M_METAL, 1.6f); ell(0, 14, 5, 4, K(0x8C6830), K(0x3C2810), M_METAL, 1.2f); line(3, -13, -3, -4, 2, INK); line(-3, -4, 5, 3, 2, INK); line(5, 3, 0, 12, 2, INK); break;
    default: { Push p(at(0, -7, 0, 0.95f)); drawBalloon(B_BLUE, 0, BD[B_BLUE].r, 1, time); } line(0, 6, 0, 12, 2, bone); box(0, 15, 9, 5, 1.5f, K(0x8C8C98), K(0x3C3C48), M_METAL, 1.4f); break;
    }
}
static std::string vowNames(uint32_t m) { std::string s; for (int v = 0; v < NVOW; v++) if (m >> v & 1) s += (s.empty() ? "" : ", ") + std::string(VOW[v].name); return s; }
static std::string vowBones(uint32_t m) { int p = vowPct(m); return p < 0 ? fmt("%d%% less XP", -p) : p ? fmt("%d%% more XP", p) : std::string("the usual XP"); }
static bool blindTroop(uint32_t vows) {  // could anyone left ever see a shrouded balloon?
    static const int eyes[] = {T_DART, T_SNIPER, T_BOAT, T_PLANE, T_MAGE, T_DRUMS, T_JAR, T_HERO, T_OMEN, T_BELL, T_MAW}; for (int t : eyes) if (towerOpen(t) && !kindBanned(vows, t) && !(swims(t) && MD[g_pickMap].water.empty())) return false; return true;
}
static void swearVow(int v) { g_vows ^= 1u << v; if (g_vows >> v & 1) { if (VOW[v].clash >= 0) g_vows &= ~(1u << VOW[v].clash); snd(SFX_CURSE); } else snd(SFX_CLICK); g_goAsk = false; }
static void surpriseVows() { static Rng r = {}; if (!r.s) r.s = GetTickCount() | 1; g_vows = 0; for (int guard = 0; vowCount(g_vows) < 3 && guard < 99; guard++) { int v = (int)((r.u() >> 8) % NVOW); if (VOW[v].pct < 0 || (g_vows >> v & 1) || (VOW[v].clash >= 0 && (g_vows >> VOW[v].clash & 1))) continue; g_vows |= 1u << v; if (blindTroop(g_vows)) g_vows &= ~(1u << v); } g_goAsk = false; snd(SFX_CURSE); }
static void screenVows() {
    bgWall(); text(640, 16, "Vows", 32, rgb(0xDCD483), 0, 1.4f, 3, rgb(0xC27638), 0, M_METAL); text(640, 56, "Swear as many as you like before a game. Hard ones earn more XP, a mercy costs some.", 12, rgb(0xCBAD91), 0, 1.15f, 1.6f);
    if (button(24, 22, 110, 38, "Back", C_ORANGE, 14) || IN.key[VK_ESCAPE]) { g_scr = SC_MAPS; saveSettings(); return; }
    static const char* head[] = {"Money", "Troop", "Camp", "Balloons"}; for (int c = 0; c < 4; c++) text(24 + c * 310.f + 151, 82, head[c], 15, rgb(0xDCD483), 0, 1.35f, 2);
    for (int v = 0; v < NVOW; v++) {
        const VowDef& d = VOW[v]; const float x = 24 + (v / 5) * 310.f, y = 106 + (v % 5) * 102.f, w = 302, h = 95; const bool on = g_vows >> v & 1, hv = over(x, y, w, h), mercy = d.pct < 0; if (on) glow(x + w / 2, y + h / 2, 190, rgb(0xD3B56A, 0.6f));
        panel(x, y, w, h, on ? rgb(0xE0BC68) : hv ? rgb(0xC8A878) : rgb(0xA08860)); box(x + 38, y + h / 2, 27, 36, 2, rgb(0x382028), rgb(0x614C4F), M_NICHE, 1.6f); { Push p(at(x + 38, y + h / 2)); vowArt(v, on || hv ? g_t : 0.4f); }
        text(x + 74, y + 13, d.name, 14, on ? K(0x7C1010) : BROWN, -1, 1.35f); text(x + w - 13, y + 14, fmt("%+d%%", d.pct).c_str(), 12, mercy ? K(0x7C1010) : K(C_MOSS), 1, 1.3f); textBox(x + 74, y + 34, w - 86, d.desc, 10, BROWN, 1.45f);
        if (g_kept[v]) star(x + w - 20, y + h - 18, 8.5f, 5, 2.6f, K(MEDAL[g_kept[v] - 1][0]), K(MEDAL[g_kept[v] - 1][1]), M_PLASTIC, 1.4f);
        if (on) { ell(x + 60, y + h - 16, 12, 11.5f, K(0xB01818), K(0x5C0808), M_RUBBER, 1.6f); ring(x + 60, y + h - 16, 7.5f, 1.4f, K(0x5C0808)); skull(x + 60, y + h - 17, 5); }  // sealed
        if (hv && IN.click) { IN.click = false; swearVow(v); }
    }
    panel(24, 620, 1232, 84); const int n = vowCount(g_vows); text(44, 636, n ? fmt("%d %s: %s a round", n, n == 1 ? "vow" : "vows", vowBones(g_vows).c_str()).c_str() : "Nothing sworn", 15, BROWN, -1, 1.3f);
    const bool blind = blindTroop(g_vows); textBox(44, 662, 720, blind ? "Careful: nobody left to you has true sight, and shrouded balloons are coming." : vowMercy(g_vows) ? "With a mercy, a win gives no medal, no record and no bones." : n ? "Win and each of them gets a star in the color of the setting: 3 bones for every color it climbs." : "The stars show the hardest setting you kept a vow on.", 11.5f, blind ? K(0xA01010) : K(C_MOSS), 1.5f);
    if (button(790, 640, 130, 44, "Forget all", C_RED, 13, n > 0)) { g_vows = 0; g_goAsk = false; } if (button(930, 640, 150, 44, "Three at random", C_BLUE, 13)) surpriseVows(); if (button(1090, 640, 146, 44, "Done", C_GO, 17) || IN.key[VK_RETURN]) { g_scr = SC_MAPS; saveSettings(); IN.key[VK_RETURN] = false; }
}
static void screenMaps() {
    bgWall(); glow(252 + g_pickMap % 3 * 388.f, 207 + g_pickMap % 6 / 3 * 262.f, 300, rgb(0xD3B56A, 0.6f)); if (altarCalls()) glow(838, 41, 120, rgb(0xE8B040, 0.55f)); if (missionsOpen() && vowCount(g_vows)) glow(1010, 41, 150, rgb(0xC01818, 0.6f)); /* lights go behind every button */ text(640, 24, "Pick a map", 32, rgb(0xDCD483), 0, 1.4f, 3, rgb(0xC27638), 0, M_METAL); if (button(24, 22, 110, 38, "Back", C_ORANGE, 14) || IN.key[VK_ESCAPE]) { g_scr = SC_TITLE; g_goAsk = false; return; }
    if (button(1112, 22, 144, 38, "Missions", C_RED, 14)) { g_scr = SC_MISSIONS; g_goAsk = false; return; }
    if (button(768, 22, 140, 38, "Bone Altar", C_GO, 13)) { g_scr = SC_ALTAR; g_back = SC_MAPS; g_goAsk = false; return; }
    if (!missionsOpen()) { if (button(918, 22, 184, 38, fmt("Vows: level %d", (int)MISSION_LEVEL).c_str(), C_OFF, 13)) say(fmt("Vows open at troop level %d", (int)MISSION_LEVEL)); g_vows = 0; }
    else { const int n = vowCount(g_vows); if (button(918, 22, 184, 38, n ? fmt("%d %s, %+d%% XP", n, n == 1 ? "vow" : "vows", vowPct(g_vows)).c_str() : "Vows", n ? C_ORANGE : C_BLUE, 14)) { g_scr = SC_VOWS; g_goAsk = false; return; } }
    int page = g_pickMap / 6; for (int k = 0; k < NMAPS / 6; k++) if (button(150 + k * 122.f, 22, 114, 38, fmt("Maps %d-%d", k * 6 + 1, k * 6 + 6).c_str(), k == page ? C_GO : C_OFF, 13) && k != page) { g_pickMap = k * 6 + g_pickMap % 6; g_goAsk = false; }
    if ((IN.key[VK_LEFT] && page > 0) || (IN.key[VK_RIGHT] && page < NMAPS / 6 - 1)) { g_pickMap += IN.key[VK_LEFT] ? -6 : 6; g_goAsk = false; snd(SFX_CLICK); } page = g_pickMap / 6;
    Game keep; std::swap(keep, G);
    for (int i = page * 6; i < page * 6 + 6; i++) {
        float x = 70 + (i % 3) * 388.f, y = 82 + (i % 6 / 3) * 262.f, w = 364, h = 250; bool hv = over(x, y, w, h), on = g_pickMap == i; Col pc = on ? rgb(0xD8B868) : hv ? rgb(0xD0B080) : rgb(0xA88C60); panel(x, y, w, h, pc);
        G.map = i; G.lives = G.livesMax = 100; buildPaths(); { Push p(at(x + 44, y + 10, 0, 0.276f)); g_thumb = true; drawMapGround(g_t); g_thumb = false; drawCamp(MD[i].baseX, MD[i].baseY, 1, g_t, 0); drawMapOver(); }
        { box(x + 26.5f, y + 109.4f, 17.5f, 99.4f, 0, pc, pc, M_PAPER); box(x + 337.5f, y + 109.4f, 17.5f, 99.4f, 0, pc, pc, M_PAPER); }  // the path starts outside the picture: tuck the ends away
        for (int k = -1; k <= 1; k += 2) { box(x + 182 + k * 139.5f, y + 109.4f, 2, 101, 0, INK, INK); box(x + 182, y + 109.4f + k * 100.5f, 141, 2, 0, INK, INK); }
        text(x + 14, y + 217, MD[i].name, 15, BROWN, -1, 1.3f); const char gr = MD[i].grade[0]; text(x + w - 14, y + 218, MD[i].grade, 12, K(gr == 'M' ? 0x6C3808 : gr == 'T' ? 0x7C2408 : gr == 'E' ? 0x8C0C0C : 0x1C4C18), 1, 1.3f);
        for (int d = 0; d < NDIFF; d++) { float sx = x + w - 20, sy = y + 24 + d * 24; if (g_medal[i][d]) star(sx, sy, 10, 5, 2.6f, K(MEDAL[d][0]), K(MEDAL[d][1]), M_PLASTIC, 1.5f); else { ring(sx, sy, 9, 1.6f, FAINT); text(sx, sy - 4, std::string(1, DD[d].name[0]).c_str(), 8, FAINT, 0, 1.2f); } }
        if (hv && IN.click) { IN.click = false; g_pickMap = i; g_goAsk = false; snd(SFX_CLICK); }
    }
    std::swap(keep, G);
    panel(70, 614, 1140, 92); text(92, 630, MD[g_pickMap].idea, 13, BROWN, -1, 1.15f);
    for (int d = 0; d < NDIFF; d++) { float x = 92 + d * 114.f; bool on = g_pickDiff == d; if (button(x, 656, 108, 38, DD[d].name, on ? (d >= 3 ? C_RED : C_ORANGE) : C_OFF, 14)) g_pickDiff = d; }
    if (DD[g_pickDiff].rule) text(782, 632, DD[g_pickDiff].rule, 10.5f, K(0x7C1010), -1, 1.1f);
    fitText(782, 654, vowMercy(g_vows) ? fmt("%s. A mercy pays no bones", DD[g_pickDiff].note).c_str() : fmt("%s. A win pays %d bones", DD[g_pickDiff].note, g_medal[g_pickMap][g_pickDiff] ? againBones(g_pickMap, g_pickDiff) : mapBones(g_pickMap, g_pickDiff)).c_str(), 11, BROWN, 240, 1.1f); int bs = g_best[g_pickMap][g_pickDiff]; text(782, 676, bs ? fmt("%d lives. Best: round %d", DD[g_pickDiff].lives, bs).c_str() : fmt("%d lives. Not played yet", DD[g_pickDiff].lives).c_str(), 11, BROWN, -1, 1.1f);
    if (g_goAsk) text(1110, 620, "This replaces your saved game", 9.5f, K(0xC02020), 0, 1.2f);
    if (button(1030, 636, 160, 54, g_goAsk ? "Sure?" : "Go!", g_goAsk ? C_RED : C_GO, 22) || IN.key[VK_RETURN]) { if (g_hasSave && !g_goAsk) g_goAsk = true; else { g_goAsk = false; g_drawSeed = GetTickCount(); startGame(g_pickMap, g_pickDiff); enterGame(); saveGame(); } }
}
// The Lost Causes give nothing, so theirs is a picture of the trouble.
static void causeArt(int m) {
    auto bal =[](int t, float x, float y, float r, float tilt = 0) { Push p(at(x, y, tilt, r / BD[t].r)); drawBalloon(t, 0, BD[t].r, x * 0.1f, g_t); };
    switch (m) {
    case LC_NAILS: for (int i = 0; i < 3; i++) { Push p(at(-17.f + i * 17, i == 1 ? -3.f : 3.f, (i - 1) * 0.2f)); tri(0, 23, 3.6f, 8, K(0x8C8478), K(0x3C3430), M_METAL, 1.2f, PI); box(0, 0, 3.4f, 19, 1, K(0xA8A094), K(0x4C4038), M_METAL, 1.4f); box(0, -20, 8, 3.4f, 1.5f, K(0xB0A494), K(0x54402C), M_METAL, 1.4f); } break;
    case LC_CANDLE: { Push p(at(0, 6, 0, 1.55f)); vowArt(V_GLASS, g_t); } break;
    case LC_BLUNT: { Push p(at(0, 0, 0.7f)); box(0, -10, 6.5f, 17, 1, K(0xA8A8A4), K(0x504C4C), M_METAL, 1.5f); for (int i = 0; i < 3; i++) ell(6.5f - (i & 1) * 13, -20.f + i * 9, 3.2f, 3, INK, INK); tri(3, -27, 7, 5, INK, INK, 0, 0, 0.5f); box(0, 9, 13, 3, 1.5f, K(0xB08C48), K(0x54381C), M_METAL, 1.4f); box(0, 20, 4, 9, 2, K(0x6C4828), K(0x2C1C10), M_WOOD, 1.4f); ell(0, 30, 5, 4, K(0xB08C48), K(0x54381C), M_METAL, 1.3f); } break;
    case LC_STAMPEDE: for (int i = 0; i < 6; i++) line(-34.f + (i * 7) % 11, -25.f + i * 10, -20.f + (i * 5) % 9, -25.f + i * 10, 2.4f, K(0xE8DCC0), 0, 1); bal(B_GREEN, -8, 15, 11, 0.35f); bal(B_YELLOW, -2, -15, 12, 0.35f); bal(B_RED, 17, 1, 14, 0.35f); break;
    case LC_TWICE: bal(B_FOGHORN, 10, -11, 21); bal(B_FOGHORN, -9, 11, 23); break;
    case LC_FAST: { Push p(at(-13, 11, 0, 1.1f)); vowArt(V_POOR, g_t); } { Push p(at(14, -13, 0, 1.0f)); vowArt(V_RUSH, g_t); } break;
    case LC_COURT: for (int i = 1; i < 7; i++) { const float a = i * TAU / 6 - PI / 2; bal(B_FOGHORN + i, cosf(a) * 25, sinf(a) * 25, 12); } bal(B_FOGHORN, 0, 0, 13); break;
    default: skull(0, -2, 29); eyes(0, -1, 10.2f, 6); break;
    }
}
// A picture of what a mission gives, about 60 pixels across.
static void prizeArt(int m) {
    if (m >= UNMIS) { causeArt(m); return; }
    static const int ty[NMIS] = {T_HOUND, T_DART, T_JAR, T_MAGE, T_HOOK, T_RANG, T_BOAT, T_TITAN, T_GATE, T_DART, T_BELL, T_SNOW}; static const int up[NMIS][3] = {{0, 0, 0}, {0, 2, 4}, {0, 0, 0}, {0, 2, 4}, {0, 0, 0}, {2, 5, 0}, {5, 2, 0}, {5, 5, 5}, {0, 0, 0}, {4, 2, 0}, {0, 0, 0}, {5, 5, 5}};
    if (m == UN_LEGENDS) { for (int i = 1; i >= 0; i--) { Push p(at(i ? 11.f : -9.f, i ? -14.f : 10.f, 0, 0.88f)); drawFull(ty[m], up[m], -PI / 2, 0, g_t + i, 1, 0, true, true, false); } return; }
    if (m == UN_HORRORS) { for (int i = 1; i >= 0; i--) { Push p(at(i ? 13.f : -10.f, i ? -17.f : 14.f, 0, 0.66f)); drawFull(i ? T_CANNON : T_SNOW, up[m], -PI / 2, 0, g_t + i, 1, 0, true, false, true); } return; }
    Push p(at(0, 0, 0, m == UN_HORROR ? 0.92f : 1.5f)); drawFull(ty[m], up[m], -PI / 2, 0, g_t, 1, 0, true, false, m == UN_HORROR);
}
static int g_misPage = 0;
static void screenMissions() {
    bgWall(); music(0, 66, -5, 1); text(810, 24, g_misPage == 2 ? "Lost Causes" : "Missions", 32, rgb(0xDCD483), 0, 1.4f, 3, rgb(0xC27638), 0, M_METAL); if (button(24, 22, 110, 38, "Back", C_ORANGE, 14) || IN.key[VK_ESCAPE]) { g_scr = SC_TITLE; return; } if (button(1112, 22, 144, 38, "Pick a map", C_BLUE, 14)) { g_scr = SC_MAPS; return; }
    static const int first[] = {0, 8, UNMIS, NMIS}; const int pages = 3; for (int k = 0; k < pages; k++) { const int a = first[k] + 1, b = first[k + 1]; bool news = false, tried = false; for (int i = a - 1; i < b; i++) { news |= misOpen(i) && !unlocked(i); tried |= unlocked(i) || g_misBest[i] > 0; } if (k == 2) news &= !tried; /* the Lost Causes only call until the first try */ if (news && k != g_misPage) glow(207 + k * 122.f, 41, 62, rgb(0xE8B040, 0.55f)); if (button(150 + k * 122.f, 22, 114, 38, k == 2 ? "Lost Causes" : fmt("%d to %d", a, b).c_str(), k == g_misPage ? C_GO : C_OFF, k == 2 ? 11.5f : 13.f)) g_misPage = k; }
    if (IN.key[VK_LEFT] && g_misPage > 0) { g_misPage--; snd(SFX_CLICK); } else if (IN.key[VK_RIGHT] && g_misPage < pages - 1) { g_misPage++; snd(SFX_CLICK); }
    const int from = first[g_misPage], to = first[g_misPage + 1]; for (int i = from; i < to; i++) {
        const MisDef& m = MI[i]; float x = 30 + (i % 4) * 308.f, y = to - from <= 4 ? 190.f : 80 + (i - from) / 4 * 316.f, w = 296, h = to - from <= 4 ? 344.f : 304.f; bool open = misOpen(i), done = unlocked(i); panel(x, y, w, h, open ? done ? rgb(0xB4A060) : CREAM : rgb(0x9C8878));
        box(x + 56, y + 58, 46, 48, 2, rgb(done ? 0x4C4A22 : 0x382028), rgb(0x614C4F), M_NICHE, 1.6f); { Push p(at(x + 56, y + 60, 0, 1, open ? 1.f : 0.35f)); prizeArt(i); }
        float th = textBox(x + 112, y + 12, w - 124, m.name, 14, BROWN, 1.4f, 1.3f); text(x + 112, y + 16 + th, MD[m.map].name, 10, FAINT, -1, 1.15f); text(x + 112, y + 48 + th, fmt("%s to start, %d bones", money(m.cash).c_str(), done ? MIS_AGAIN : misBones(i)).c_str(), 10, FAINT, -1, 1.15f); text(x + 112, y + 32 + th, fmt("%d rounds, %d %s", m.rounds, m.lives, m.lives == 1 ? "life" : "lives").c_str(), 10, FAINT, -1, 1.15f); if (done) { star(x + 119, y + 74 + th, 9, 5, 2.6f, K(0xFFD040), K(0xF0A020), M_PLASTIC, 1.4f); text(x + 133, y + 69 + th, "Done", 11, K(C_MOSS), -1, 1.25f); } else if (g_misBest[i]) text(x + 112, y + 68 + th, fmt("Best: round %d", g_misBest[i]).c_str(), 10, FAINT, -1, 1.15f);
        float yy = y + 114; yy += textBox(x + 14, yy, w - 28, m.rule, 11, K(0x7C1010), 1.55f, 1.15f) + 6; if (!done) yy += textBox(x + 14, yy, w - 28, m.story, 10, BROWN, 1.5f) + 6; if (i >= UNMIS) { text(x + 14, yy, "Unlocks nothing", 12, FAINT, -1, 1.25f); if (done) textBox(x + 14, yy + 18, w - 28, m.gives, 10, FAINT, 1.5f); } else { text(x + 14, yy, m.prize, 12, K(C_MOSS), -1, 1.25f); textBox(x + 14, yy + 18, w - 28, m.gives, 10, K(C_MOSS), 1.5f); }
        if (open) { if (button(x + 78, y + h - 42, 140, 34, done ? "Play again" : "Go!", done ? C_BLUE : C_GO, 15)) { startGame(0, 0, i); enterGame(); return; } }
        else text(x + w / 2, y + h - 30, (!missionsOpen() && (i < 2 || i >= UNMIS) ? fmt("Opens at troop level %d. You are %d.", (int)MISSION_LEVEL, troopLevel()) : fmt("Finish %d more to open this", i - 1 - misDone())).c_str(), 11, K(0x3C1010), 0, 1.2f);
    }
}
static std::string lockNote(int t) { return towerMission(t) >= 0 ? fmt("Locked. Finish the mission \"%s\".", MI[towerMission(t)].name) : t == T_HERO ? fmt("Locked. The first one joins at troop level %d.", HE[H_MARROW].level) : fmt("Locked. %d bones at the Bone Altar.", BONE_COST[t]); }
static int g_bookPage = 0;  // towers and legends take two pages
static void bookPager() { for (int k = 0; k < 2; k++) if (button(548 + k * 96.f, 658, 88, 30, fmt("Page %d", k + 1).c_str(), k == g_bookPage ? C_GO : C_OFF, 12)) g_bookPage = k; if (IN.key[VK_LEFT] || IN.key[VK_RIGHT]) { g_bookPage = IN.key[VK_RIGHT]; snd(SFX_CLICK); } }
static void screenBook() {
    bgWall(); if (button(24, 22, 110, 38, "Back", C_ORANGE, 14) || IN.key[VK_ESCAPE]) { g_scr = g_back; return; }
    static const char* tabs[] = {"Balloons", "Specials", "Beasts, bosses", "Towers", "How to play", "Legends", "From missions", "Heroes", "Modifiers"}; static const int ord[] = {0, 8, 1, 2, 3, 4, 5, 6, 7}; for (int k = 0; k < 9; k++) { const int i = ord[k]; if (button(142 + k * 123.f, 22, 119, 38, tabs[i], g_bookTab == i ? C_GO : C_OFF, 11)) g_bookTab = i; }
    if (g_bookTab == 7) { for (int k = 0; k < NHERO; k++) heroCard(k, 52 + (k % 3) * 396.f, 82 + (k / 3) * 306.f, 384, 292, false); return; }
    panel(40, 78, 1200, 620, CREAM, 12);
    if (g_bookTab == 0) {
        for (int k = 0; k < NPLAIN; k++) { const int i = PLAIN[k], n = layersLeft(i, BD[i].hp); const bool lad = k < NRUNG; float x = lad ? 62.f : 652.f, y = lad ? 90 + k * 54.f : 90 + (k - NRUNG) * 59.5f; { Push p(at(x + 32, y + 27, 0, 20.0f / BD[i].r)); drawBalloon(i, 0, BD[i].r, (float)k, g_t); } text(x + 72, y + 5, BD[i].name, 13.5f, BROWN, -1, 1.3f); text(x + 562, y + 7, n == 1 ? "1 hit" : fmt("%d hits in all", n).c_str(), 10.5f, K(0x945C08), 1, 1.2f); textBox(x + 72, y + 24, 492, BD[i].note, 10.5f, BROWN, 1.5f); }  // left the ladder, one color inside the next; right everything else
    } else if (g_bookTab == 8) {
        static const int on[NMODS] = {B_RED, B_GREEN, B_METAL, B_GREEN, B_PINK, B_YELLOW, B_CLAY, B_WHITE};
        for (int i = 0; i < NMODS; i++) { float x = 66 + (i % 2) * 590.f, y = 122 + (i / 2) * 142.f; { Push p(at(x + 66, y + 62, 0, 2.6f)); drawBalloon(on[i], 1 << i, i == 6 ? 17 : 16, (float)i, g_t); } text(x + 142, y + 16, MOD[i].name, 16, BROWN, -1, 1.3f); float h = textBox(x + 142, y + 42, 410, MOD[i].note, 11.5f, BROWN); textBox(x + 142, y + 48 + h, 410, MOD[i].tip, 11.5f, K(C_MOSS)); }
        text(640, 102, "Any balloon can come with something extra, or with several of these at once.", 13, BROWN, 0, 1.2f);
    } else if (g_bookTab == 1) {
        for (int i = 0; i < 8; i++) { int t = B_SLICK + i; float x = 66 + (i % 2) * 590.f, y = 94 + (i / 2) * 150.f; { Push p(at(x + 66, y + 66, 0, 46.0f / BD[t].r)); drawBalloon(t, 0, BD[t].r, (float)i, g_t); } text(x + 142, y + 20, BD[t].name, 16, BROWN, -1, 1.3f); float h = textBox(x + 142, y + 46, 410, BD[t].note, 11.5f, BROWN); textBox(x + 142, y + 52 + h, 410, SPECIAL_TIP[i], 11.5f, K(C_MOSS)); }
    } else if (g_bookTab == 2) {
        for (int i = 0; i < 15; i++) { int t = B_MINNOW + i; float x = 66 + (i % 2) * 590.f, y = 91 + (i / 2) * 75.f; { Push p(at(x + 66, y + (t == B_KING ? 43 : 36), 0, t == B_STINGRAY ? 1.0f : t == B_KING ? 0.37f : 30.0f / BD[t].r)); drawBalloon(t, t == B_STINGRAY ? MOD_CAMO : 0, BD[t].r, (float)i, g_t, 1, t == B_KING ? 4 - ((int)(g_t * 0.7f) & 3) : t == B_TURTLE && fmodf(g_t, 6.5f) > 4 ? 0 : 4); } text(x + 138, y + 1, BD[t].name, 14, BROWN, -1, 1.3f); float h = textBox(x + 138, y + 20, 412, BD[t].note, 10.5f, BROWN, 1.5f); text(x + 138, y + 21 + h, isBoss(t) ? fmt("Boss, round %d. Ends the game if it reaches the camp.", t == B_KNOT ? 150 : (t - B_FOGHORN + 1) * 15).c_str() : fmt("%s health", money(BD[t].hp).c_str() + 1).c_str(), 10.5f, K(0xB02818), -1, 1.2f); }
        text(794, 617, "And again, in pairs", 14, BROWN, -1, 1.3f); textBox(794, 636, 412, "The first six bosses return two at a time, at rounds 105, 120 and 135, and much stronger.", 10.5f, BROWN, 1.5f);
    } else if (g_bookTab == 3) {
        bookPager(); for (int i = g_bookPage * 12; i < tmin((int)T_COUNT, g_bookPage * 12 + 12); i++) { float x = 60 + (i % 3) * 392.f, y = 96 + (i % 12 / 3) * 139.f; if (i == T_HERO && towerOpen(i)) { int n = 0; for (int k = 0; k < NHERO; k++) n += heroOpen(k); { Push p(at(x + 40, y + 46, 0, 1.45f)); heroPic(heroKind(), 1, g_t); } text(x + 86, y + 6, "A hero", 14, BROWN, -1, 1.3f); text(x + 372, y + 7, "$500 and up", 11, K(0x945C08), 1, 1.2f); float h = textBox(x + 86, y + 26, 290, "One per game, and you choose which. Levels up without cash and has two abilities.", 10, BROWN, 1.5f); textBox(x + 86, y + 28 + h, 290, fmt("%d of %d have joined you. See Heroes.", n, (int)NHERO).c_str(), 10, K(C_MOSS), 1.5f); continue; } { Push p(at(x + 40, y + 46, 0, i == T_TITAN ? 1.2f : 1.45f, towerOpen(i) ? 1.f : 0.5f)); drawTower(i, 0, 0, -PI / 2, 0, g_t, 1, 0, true); if (i == T_PLANE) drawPlane(0, 0, -PI / 2, g_t); } if (i != T_HERO && towerOpen(i)) { text(x + 362 - textW(money(TD[i].cost).c_str(), 11, 1.2f), y + 7, fmt("Rank %s", ROMAN[towerRank(i)]).c_str(), 11, K(0x7C1010), 1, 1.2f); xpBar(x + 12, y + 92, 56, rankPart(i), 3); } text(x + 86, y + 6, TD[i].name, 14, BROWN, -1, 1.3f); text(x + 372, y + 7, money(TD[i].cost).c_str(), 11, K(0x945C08), 1, 1.2f); float h = textBox(x + 86, y + 26, 290, TD[i].desc, 10, BROWN, 1.5f); textBox(x + 86, y + 28 + h, 290, towerOpen(i) ? TD[i].tip : lockNote(i).c_str(), 10, towerOpen(i) ? K(C_MOSS) : K(0x7C1010), 1.5f); }
    } else if (g_bookTab == 6) {  // one tower at a time: its third path, its fifth upgrades and what it can turn into
        for (int k = 0, i = 0; i < T_COUNT; i++) if (i != T_HERO) {
            float x = 58 + (k % 3) * 76.f, y = 92 + (k / 3) * 85.f; k++; bool on = g_bookTower == i, hv = over(x, y, 72, 80); box(x + 36, y + 40, 36, 40, 1, on ? rgb(0xD3B56A) : rgb(0x497D2D), rgb(hv || on ? 0xCB9551 : 0x614C4F), M_NICHE, 1.6f); { Push p(at(x + 36, y + 42, 0, i == T_TITAN ? 0.9f : 1.12f)); drawTower(i, 0, 0, -PI / 2, 0, hv ? g_t : 0.4f, 1, 0, true); } if (hv && IN.click) { IN.click = false; g_bookTower = i; snd(SFX_CLICK); }
        }
        const int t = g_bookTower; const float x0 = 306; text(x0, 96, TD[t].name, 20, BROWN, -1, 1.35f); { bool l3 = !thirdOpen(t); text(x0, 130, fmt("Third path: %s", X3[t].path).c_str(), 14, K(C_MOSS), -1, 1.25f); if (l3) text(1214, 132, fmt("from \"%s\"", MI[t <= T_SNIPER ? UN_THIRD_A : UN_THIRD_B].name).c_str(), 11, K(0x7C1010), 1, 1.15f); }
        auto card = [&](float x, float y, float w, const Up& u, const int* up, bool horror) { box(x + 32, y + 46, 32, 46, 2, rgb(0x382028), rgb(0x614C4F), M_NICHE, 1.5f); { Push p(at(x + 32, y + 50, 0, (horror ? 0.55f : 0.95f) * (t == T_TITAN ? 0.8f : 1))); drawFull(t, up, -PI / 2, 0, g_t, 1, 0, true, false, horror); if (t == T_PLANE && !horror) drawPlane(up[0], up[1], -PI / 2, g_t); } text(x + 72, y + 4, u.name, 12.5f, BROWN, -1, 1.25f); text(x + 72, y + 22, money(u.cost).c_str(), 11, K(0x945C08), -1, 1.2f); textBox(x + 72, y + 40, w - 74, u.desc, 10.5f, BROWN, 1.5f); };
        for (int i = 0; i < 4; i++) { const int up[3] = {0, 0, i + 1}; card(x0 + (i & 1) * 460.f, 154 + (i / 2) * 104.f, 446, X3[t].up[i], up, false); }
        text(x0, 372, "Fifth upgrades: one of each on the map", 14, K(C_MOSS), -1, 1.25f); if (fullTier(t) < 5) text(1214, 374, fmt("from \"%s\"", MI[t <= T_SNIPER ? UN_FIVE_A : UN_FIVE_B].name).c_str(), 11, K(0x7C1010), 1, 1.15f);
        for (int i = 0; i < 3; i++) { int up[3] = {0, 0, 0}; up[i] = 5; card(x0 + i * 306.f, 396, 298, X3[t].five[i], up, false); }
        box(760, 506, 454, 1, 1, K(0xC8B484), K(0xC8B484)); { Push p(at(x0 + 92, 610, 0, t == T_TITAN ? 1.0f : 1.35f)); static const int up[3] = {5, 5, 5}; drawFull(t, up, -PI / 2, 0, g_t, 1, 0, true, true, true); }
        text(x0 + 200, 520, HR[t].name, 18, K(0x7C1010), -1, 1.35f); text(1214, 522, money(HR[t].cost).c_str(), 13, K(0x945C08), 1, 1.2f); float y = 548; y += textBox(x0 + 200, y, 700, HR[t].line, 12, BROWN, 1.6f, 1.1f) + 6; y += textBox(x0 + 200, y, 700, fmt("Two of these with different fifth upgrades can become a horror. It eats every other tower of its kind and has all their upgrades at once. The more money went into them, the stronger it gets. %s", unlocked(UN_HORRORS) ? "Two on a map, of different kinds." : "One on the whole map.").c_str(), 11, BROWN, 1.6f) + 6; if (!unlocked(UN_HORROR)) text(x0 + 200, y, fmt("From the mission \"%s\".", MI[UN_HORROR].name).c_str(), 11, K(0x7C1010), -1, 1.15f);
    } else if (g_bookTab == 5) {
        textBox(66, 96, 1140, unlocked(UN_LEGENDS) ? "A tower with a finished path can become a legend. There can be two of each kind on a map, so choose the ones standing in the best spots. Selling one frees its title." : "A tower with a finished path can become a legend. There is only ever one of each kind, so choose the one standing in the best spot. Selling it frees the title.", 12, BROWN, 1.6f, 1.1f);
        bookPager(); for (int n = 0, i = 0; i < T_COUNT; i++) if (i != T_HERO) { const int k = n++ - g_bookPage * 12; if (k < 0 || k >= 12) continue; float x = 60 + (k % 3) * 392.f, y = 146 + (k / 3) * 126.f; { Push p(at(x + 42, y + 46, 0, i == T_TITAN ? 0.95f : 1.2f)); legendBack(TD[i].r, g_t); drawTower(i, i & 1 ? 2 : 4, i & 1 ? 4 : 2, -PI / 2, 0, g_t, 1, 0, true); if (i == T_PLANE) drawPlane(2, 4, -PI / 2, g_t); legendFront(TD[i].r, g_t); } text(x + 92, y + 6, LG[i].name, 13, BROWN, -1, 1.3f); text(x + 372, y + 24, money(LG[i].cost).c_str(), 11, K(0x945C08), 1, 1.2f); text(x + 92, y + 25, TD[i].name, 10, K(C_MOSS), -1, 1.15f); textBox(x + 92, y + 43, 280, LG[i].desc, 10.5f, BROWN, 1.6f); }
    } else {
        static const char* L[] = {"Balloons follow the path to the camp. Every layer that gets there costs a life, at most 20 for a balloon and 50 for a beast.", "Click a tower in the sidebar, then click the map. Right click cancels. Hold Shift to place several.", "Click a placed tower to upgrade it, sell it, or change what it aims at. Only two paths can be used on a tower, and only one of them goes past the second upgrade. Missions unlock more: towers, third paths, fifth upgrades and worse.", "Sharp things bounce off iron. Blasts do nothing to black. Fire does nothing to white. Neither one gets through old leather. Shrouded balloons need a tower with true sight.", "If you hear a dry tink and see a white spark, that shot did nothing.", "Beasts are the big ones with a health bar. Some upgrades hit them extra hard. A boss comes every 15 rounds.", "Money: one dollar for every layer popped (less after round 45), plus a bonus after each round. Late in the game, buy legends with it.", "Every game has room for one hero, and once placed there is no other. Heroes level up without cash. The first ability comes at level 3, the second at level 6.", "Every finished round earns XP. Each kind of tower learns deeper upgrades from its share, and the troop's level brings heroes, missions and vows. Winning earns bones, to spend on towers and relics at the Bone Altar.",
                                  "Keys: Space starts the round and changes speed. Letters pick a tower. Comma, period and slash buy upgrades, L makes a legend, K a horror. Tab changes aim. Backspace sells. 1 and 2 are your hero's abilities. Esc pauses. F11 is fullscreen."}; float y = 104; for (auto s : L) { skull(76, y + 6, 8); y += textBox(96, y, 1110, s, 13, BROWN, 1.75f, 1.1f) + 10; }
        // what stops what, in pictures
        static const char* W[] = {"Sharp and cold", "Blasts", "Fire", "Towers without true sight"}; static const int wb[] = {B_METAL, B_BLACK, B_WHITE, B_GREEN}; box(640, 578, 574, 1, 1, K(0xC8B484), K(0xC8B484)); text(76, 592, "Balloons that shrug things off", 14, BROWN, -1, 1.3f);
        for (int i = 0; i < 4; i++) { float x = 76 + i * 270.f; { Push p(at(x + 24, 648, 0, 1.4f)); drawBalloon(wb[i], i == 3 ? MOD_CAMO : 0, BD[wb[i]].r, (float)i, g_t); } text(x + 58, 634, W[i], 12, BROWN, -1, 1.25f); text(x + 58, 654, i == 3 ? "can't aim at the shrouded" : fmt("do nothing to %s", i == 0 ? "iron" : i == 1 ? "black" : "white").c_str(), 11, K(0xB02818), -1, 1.15f); }
    }
}

// ---------------------------------------------------------------- playing
static void tooltip(int ty) {
    TowerDef T = TD[ty]; if (ty == T_HERO && towerOpen(ty)) { const HeroDef& d = HE[heroKind()]; if (G.hero < 0) { T.name = "Your hero"; T.desc = "Pick one of the heroes who have joined you. Only one per game."; T.tip = "Levels up without cash, and learns two abilities."; } else { T.name = d.name; T.desc = d.desc; T.tip = d.tip; } }
    float w = 290, x = 700, y = tclamp(IN.my - 60, 60.f, 500.f), h0 = textBox(x + 14, y, w - 28, T.desc, 11, BROWN) + textBox(x + 14, y, w - 28, T.tip, 11, BROWN); panel(x, y, w, h0 + 56);  // measured first, then the panel covers it
    text(x + 14, y + 12, T.name, 15, BROWN, -1, 1.3f); text(x + w - 14, y + 13, fmt("key %c", TD[ty].key).c_str(), 10, FAINT, 1, 1.1f);
    float h = textBox(x + 14, y + 38, w - 28, T.desc, 11, BROWN); if (!towerOpen(ty)) textBox(x + 14, y + 44 + h, w - 28, lockNote(ty).c_str(), 11, K(0x7C1010)); else textBox(x + 14, y + 44 + h, w - 28, T.tip, 11, K(C_MOSS));
}
static void note(float y, const char* title, const char* body, Col c) { float w = 290, x = 700, h = textBox(x + 14, y, w - 28, body, 11, BROWN); panel(x, y, w, h + 52); text(x + 14, y + 12, title, 14, c, -1, 1.3f); textBox(x + 14, y + 36, w - 28, body, 11, BROWN); }
static const char* cantPlace(int i) { if (!towerOpen(i) && towerMission(i) < 0) return i == T_HERO ? "Heroes join as the troop levels up" : "The Bone Altar has this one"; return !towerOpen(i) ? "A mission unlocks this one" : !towerAllowed(i) ? G.mission >= 0 ? "Not in this mission" : kindBanned(G.vows, i) ? "You swore not to" : "The lots left this one out" : oneTaken(i) && i != T_HERO ? "You swore to one of each" : i == T_HERO && hero() ? "Only one hero per game" : swims(i) && MD[G.map].water.empty() ? "No water on this map" : !roomLeft() ? "No room for another one here" : 0; }
static float cheapest() { if (G.bulk < 0.88f) return G.bulk; for (auto& t : G.tw) if (t.alive && t.type == T_DRUMS && lvl(t, 1, 2)) return 0.88f; return G.bulk; }  // a Merch Table somewhere on the map
static void sideShop() {
    int tip = -1; float deal = cheapest();
    for (int i = 0; i < T_COUNT; i++) {
        float x = 1009 + (i % 4) * 66.f, y = 92 + (i / 4) * 76.f, w = 63, h = 72; const bool open = i == T_HERO && G.hero < 0; int c = (int)((open ? HE[H_MARROW].cost : baseCost(i)) * costMul() / 5 + 0.5f) * 5; const char* why = cantPlace(i); bool gone = (i == T_HERO && hero()) || oneTaken(i), can = G.cash >= c * deal && !why, wet = swims(i) && MD[G.map].water.empty(), locked = !towerOpen(i), banned = !locked && !towerAllowed(i); bool hv = over(x, y, w, h);
        static const int cloth[] = {0x6D3E70, 0x497D2D, 0x314780, 0x8C3638, 0x7E652A}; box(x + w / 2, y + h / 2, w / 2, h / 2, 1, g_place == i ? rgb(0xD3B56A) : can ? rgb(cloth[i % 5]) : rgb(0x30282C), rgb(hv || g_place == i ? 0xCB9551 : 0x614C4F), M_NICHE, 1.6f);
        { Push p(at(x + w / 2, y + 31, 0, i == T_TITAN ? 0.74f : i >= T_GATE && i != T_OMEN ? 0.9f : 0.98f, locked || banned ? 0.2f : can ? 1 : 0.45f)); drawTower(i, 0, 0, -PI / 2, 0, hv ? g_t : 0.4f, 1, 0, true); if (i == T_PLANE) drawPlane(0, 0, -PI / 2, g_t); }
        if (locked) { ring(x + w / 2, y + 23, 6.5f, 3, rgb(0xA8996B), PI / 2, 0, 1.3f, M_METAL); box(x + w / 2, y + 33, 10, 8, 2, rgb(0xA8996B), rgb(0x5C4A30), M_METAL, 1.5f); ell(x + w / 2, y + 32, 2, 2.4f, INK, INK); }  // a padlock
        { const std::string lb = locked ? towerMission(i) >= 0 ? "mission" : i == T_HERO ? fmt("level %d", HE[H_MARROW].level) : fmt("%d bones", BONE_COST[i]) : banned ? G.mission >= 0 ? "not here" : kindBanned(G.vows, i) ? "forsworn" : "not drawn" : gone ? "placed" : wet ? "no water" : open ? "pick one" : money(c); const float tw = textW(lb.c_str(), 11, 1.2f), sz = tw > w - 8 ? 11 * (w - 8) / tw : 11; text(x + w / 2, y + 67 - sz, lb.c_str(), sz, rgb(can ? 0xDCD483 : 0x8B6D4C), 0, 1.2f, 1.8f); } text(x + 7, y + 7, std::string(1, TD[i].key).c_str(), 10, rgb(can ? 0xFFF4D0 : 0x9C8890), -1, 1.2f, 1.8f);
        if (hv) { tip = i; if (IN.click) { IN.click = false; if (why) say(why); else if (open) openChooser(); else if (!can) say("Not enough money yet"); else { g_place = i; g_dragging = true; snd(SFX_CLICK); } } }
    }
    if (tip >= 0) tooltip(tip);
}
static void sideTower() {
    Tower& t = G.tw[g_sel]; const TowerDef& d = TD[t.type]; panel(1008, 92, 264, 452); { Push p(at(1046, 134, 0, t.horror ? 31 / (d.r * 2.2f) : t.legend ? 31 / (d.r + 19) : t.up[0] + t.up[1] + t.up[2] >= 5 ? 1.05f : t.type == T_TITAN ? 1.1f : 1.4f)); drawFull(t.type, t.up, -PI / 2, 0, g_t, t.lv, 0, true, t.legend, t.horror); if (t.type == T_PLANE) drawPlane(t.up[0], t.up[1], -PI / 2, g_t); } text(1084, 104, t.horror ? HR[t.type].name : t.type == T_HERO ? HE[heroKind()].name : d.name, 14, BROWN, -1, 1.25f); text(1084, 126, fmt("%s pops", money((double)t.pops).c_str() + 1).c_str(), 11, K(C_MOSS), -1, 1.15f);
    std::string tag = t.type == T_FRUIT ? "Money" : t.type == T_DRUMS ? "Support" : t.type == T_GATE ? t.s.stops > 1 ? "Holds up everything" : t.s.stops ? "Holds up all but bosses" : "Holds up small ones" : t.type == T_MAW ? t.s.sight ? "Swallows, true sight" : "Swallows" : t.type == T_BELL ? "Any kind, the whole map" : fmt("%s%s", t.s.dmg <= 0 ? t.s.dot > 0 ? "Slows and burns" : t.type == T_HERO ? "No damage" : "Slows, no damage" : DT_NAME[t.type == T_MAGE && t.up[0] == 3 && !t.s.any ? DT_HEAT : t.s.dt], t.s.sight ? ", true sight" : ""); fitText(1084, 143, tag.c_str(), 10, BROWN, 178, 1.1f);
    if (t.type != T_HERO) { text(1262, 127, fmt("Rank %s", ROMAN[towerRank(t.type)]).c_str(), 10, K(0x7C1010), 1, 1.2f); xpBar(1084, 160, 178, rankPart(t.type), 3); }
    float y = 170; static const char* tg[] = {"First", "Last", "Close", "Strong"}; bool aims = !(t.type == T_FRUIT || t.type == T_DRUMS || t.type == T_SNOW || t.type == T_TACK || t.type == T_MILL || t.type == T_PLANE || t.type == T_HOUND || t.type == T_JAR || t.type == T_GATE || t.type == T_BELL || (t.type == T_HERO && G.hero == H_NANA) || (t.type == T_RANG && t.up[0] >= 3));
    if (aims) { for (int i = 0; i < 4; i++) if (button(1018 + i * 62.f, y, 58, 26, tg[i], t.tgt == i ? C_ORANGE : C_OFF, 10)) t.tgt = i; if (IN.key[VK_TAB]) { t.tgt = (t.tgt + 1) & 3; snd(SFX_CLICK); } } y += 36;
    if (t.type == T_HERO) {
        text(1022, y, fmt("Level %d", t.lv).c_str(), 18, BROWN, -1, 1.3f); y += 30; if (t.lv < 10) { float lo = (float)levelNeed(t.lv - 1), hi = (float)levelNeed(t.lv), f = tclamp((t.xp - lo) / (hi - lo), 0.f, 1.f); box(1140, y + 5, 118, 6, 5, rgb(0x161314), rgb(0x382A21), 0, 1.5f); if (f > 0.03f) box(1022 + 118 * f, y + 5, 118 * f, 4.6f, 4, rgb(0xDCD483), rgb(0x986131), M_RUBBER); y += 24; }
        for (int i = tmax(1, t.lv - 2); i <= tmin(10, t.lv + 3); i++) { text(1022, y, fmt("%d", i).c_str(), 11, i <= t.lv ? K(C_MOSS) : FAINT, -1, 1.3f); y += textBox(1046, y, 214, HE[heroKind()].lv[i], 10.5f, i <= t.lv ? BROWN : FAINT) + 6; }
    } else if (t.horror) {
        text(1022, y + 4, "A horror", 18, K(0x7C1010), -1, 1.35f); float q = y + 34; q += textBox(1022, q, 236, HR[t.type].line, 11, BROWN, 1.65f) + 10; q += textBox(1022, q, 236, "Every upgrade of all three paths, a legend as well, and more on top.", 11, BROWN, 1.65f) + 10; q += textBox(1022, q, 236, fmt("Fed with %s. That makes it %.1f times as strong.", money(t.fed).c_str(), hungerOf(t)).c_str(), 11, K(C_MOSS), 1.65f);
    } else for (int p = 0, np = thirdOpen(t.type) || t.up[2] > 0 ? 3 : 2; p < np; p++) {  // two cards, or three smaller ones once a mission has opened the third path
        const bool slim = np == 3; const int cap = tierCap(t.type), top = fullTier(t.type); const bool shut = t.up[p] >= cap && t.up[p] < top && pathFree(t, p), sworn = vow(V_STUNT) && t.up[p] >= 3; float x = 1018, w = 244, h = slim ? 82.f : 124.f; bool okp = upAllowed(t, p), maxed = t.up[p] >= top, taken = okp && t.up[p] == 4 && fifthTaken(t.type, p); int c = okp ? upCost(t, p) : 0; bool can = okp && !taken && G.cash >= c, hv = over(x, y, w, h);
        box(x + w / 2, y + h / 2, w / 2, h / 2, 2, rgb(hv && can ? 0xCB9551 : can ? 0x7C573C : 0x5A402F), rgb(can ? 0x986131 : 0x453624), M_PLASTIC, 1.6f); Col pp = can ? rgb(t.up[p] == 4 ? (hv ? 0xE89868 : 0xD07C50) : hv ? 0xE0C088 : 0xC8A468) : rgb(0x8C7050); box(x + w / 2, y + h / 2, w / 2 - 3, h / 2 - 3, 0, pp, dark(pp, 0.1f), M_PAPER);
        const float y1 = y + (slim ? 6 : 9), y2 = y + (slim ? 19 : 30), y3 = y + (slim ? 35 : 51), fs = slim ? 9.5f : 10.5f, ld = slim ? 1.5f : 1.65f; text(x + 10, y1, pathName(t.type, p), slim ? 9 : 10, FAINT, -1, 1.15f); static const char* kc[] = {",", ".", "/"}; box(x + w - 16, y1 + 6, 8.5f, 8, 3, rgb(0xEBBECF), rgb(0xA8996B), M_BONE, 1.3f); text(x + w - 16, y1 - (p == 2 ? 1 : 9), kc[p], p == 2 ? 12 : 16, BROWN, 0, 1.8f);  // a little keycap
        for (int i = 0; i < top; i++) { const bool on = i < t.up[p]; ell(x + (top == 5 ? 140 : 150) + i * 14.f, y1 + 5, 5, 5, rgb(on ? (i == 4 ? 0xFFD040 : 0xE04040) : 0x382A21), rgb(on ? (i == 4 ? 0xB07010 : 0x8C1418) : 0x161314), on ? M_RUBBER : M_FLAT, 1.3f); }
        const Up* u = okp || shut ? &upDef(t.type, p, t.up[p]) : maxed ? &upDef(t.type, p, top - 1) : 0; text(x + 10, y2, u ? u->name : "Closed", slim ? 12 : 13, BROWN, -1, 1.25f);
        textBox(x + 10, y3, w - 20, shut && misFlag(MF_BLUNT) ? "Too blunt. Nothing goes past the second here." : shut && sworn ? "You swore to stop at the third." : shut ? fmt("Learned at rank %s: %s more XP with this kind of tower.", ROMAN[t.up[p] + 1], money(xpLeft(t.type, t.up[p] + 1)).c_str() + 1).c_str() : taken ? "There is one on the map already. Only one of each." : okp ? u->desc : maxed ? "Finished. Nothing left to add." : t.up[p] == 0 ? "Only two of the three paths can be used." : "Only one path can go past the second upgrade.", fs, BROWN, ld);
        if (okp && !taken) text(x + w - 10, slim ? y + h - 17 : y + h - 20, money(c).c_str(), slim ? 12 : 14, rgb(can ? 0x0C3C0C : 0x7C1010), 1, 1.3f);
        const bool key = IN.key[p == 0 ? VK_OEM_COMMA : p == 1 ? VK_OEM_PERIOD : VK_OEM_2]; if ((hv && IN.click) || key) { IN.click = false; if (taken) say("Only one of each fifth upgrade"); else if (okp && !buyUp(g_sel, p)) say("Not enough money yet"); else if (!okp) snd(SFX_NO); } y += h + 4;
    }
    if (t.type != T_HERO && !t.horror) {  // the row under the paths: what the tower could become
        const bool leg = canLegend(t), hor = canHorror(t); const float by = 465, bh = 36; int n = leg + hor;
        for (int k = 0; k < 2; k++) {
            if (!(k ? hor : leg)) continue; float w = n == 2 ? 120.f : 244.f, x = 1018 + (k && leg ? 124.f : 0.f); int c = k ? horrorCost(t) : legendCost(t); const bool two = unlocked(k ? UN_HORRORS : UN_LEGENDS); bool taken = k ? horrorOut(t.type) : legendTaken(t.type), rich = G.cash >= c && !taken, hv = over(x, by, w, bh); const char* nm = k ? HR[t.type].name : LG[t.type].name;
            box(x + w / 2, by + bh / 2, w / 2, bh / 2, 1, rgb(k ? (rich ? hv ? 0xB02020 : 0x8C1414 : 0x4C2020) : rich ? hv ? 0xF0D070 : 0xD0A440 : 0x7C6440), rgb(k ? 0x200808 : 0x7C5818), M_BUTTON, 2); Col ink = rgb(0xF4D8B0); float tw = textW(nm, 12, 1.25f), sz = tw > w - 16 ? 12 * (w - 16) / tw : 12; text(x + w / 2, by + 5, nm, sz, ink, 0, 1.25f, 1.6f); text(x + w / 2, by + 20, taken ? two ? "two are enough" : "one is enough" : fmt("%s %s", k ? "horror" : "legend", money(c).c_str()).c_str(), 10.5f, ink, 0, 1.2f, 1.6f);
            if (hv) { if (k) note(330, HR[t.type].name, fmt("%s It eats every other tower of its kind on the map (%s in all) and gets every upgrade of all three paths.", HR[t.type].line, money(horrorFeed(t)).c_str()).c_str(), K(0x7C1010)); else note(400, LG[t.type].name, fmt("%s %s of each kind.", LG[t.type].desc, two ? "Two" : "Only one").c_str(), BROWN); }
            if ((hv && IN.click) || IN.key[k ? 'K' : 'L']) { IN.click = false; if (taken) say(k ? two ? "Two horrors on a map, no more, and never two alike" : "One horror is enough for any map" : two ? "There are only two of each legend" : "There is only one of each legend"); else if (!(k ? buyHorror(g_sel) : buyLegend(g_sel))) say("Not enough money yet"); if (k && t.horror) return; }
        }
        if (!n) { const char* s = t.legend ? LG[t.type].name : 0; std::string m; if (!s && finished(t)) m = fmt("Its legend: rank V, %s more XP", money(xpLeft(t.type, 5)).c_str() + 1); if (fifthPath(t) >= 0 && unlocked(UN_HORROR)) m = rankAtLeast(t.type, 6) ? std::string("One more with another fifth upgrade...") : fmt("Its horror: rank VI, %s more XP", money(xpLeft(t.type, 6)).c_str() + 1); if (!s && !m.empty()) s = m.c_str(); if (s) text(1140, 476, s, t.legend ? 13 : 10, t.legend ? rgb(0x4C2808) : FAINT, 0, 1.25f); }
    }
    if (g_sellAsk != g_sel) g_sellAsk = -1;  // the captain's levels and anything expensive need a second press
    if (button(1018, 508, 118, 28, g_sellAsk == g_sel ? "Really sell?" : fmt("Sell %s", money(sellValue(t)).c_str()).c_str(), C_RED, 11) || IN.key[VK_BACK] || IN.key[VK_DELETE]) { if ((t.type == T_HERO || t.spent >= 2000) && g_sellAsk != g_sel) g_sellAsk = g_sel; else { sellTower(g_sel); g_sel = g_sellAsk = -1; return; } }
    if (button(1144, 508, 118, 28, "Done", C_BLUE, 11)) g_sel = g_sellAsk = -1;
}
static void abilityIcon(int hk, int key) {  // white, about 30 wide
    const Col w = K(0xFFFFFF), v = K(0xFFE8C0);
    switch (hk * 2 + key - 1) {
    case 0: trap(-3, 0, 9, 11, 0.35f, w, v, 0, 1.6f, PI / 2); for (int i = 0; i < 2; i++) ring(8, 0, 10.f + i * 7, 3, w, 0.7f, 0, 1.2f); break;
    case 1: line(-8, 16, -8, -16, 3.4f, w, 0, 1.4f); box(4, -9, 11, 7, 1, w, K(0xFFF0C0), 0, 1.6f); star(4, -9, 5, 5, 2.6f, K(C_ORANGE), K(C_ORANGE)); break;
    case 2: for (int i = 0; i < 3; i++) flame(-9.f + i * 9, -8.f + (i & 1) * 12, 8, g_t + i, 0.3f); break;
    case 3: for (int i = 0; i < 3; i++) flame(-10.f + i * 10, 0, 10, g_t + i); line(-15, 13, 15, 13, 3, w, 0, 1.2f); break;
    case 4: candle(0, 15, 18, 4.5f, g_t); break;
    case 5: for (int i = -1; i <= 1; i++) candle(i * 10.f, 15, i ? 12.f : 18.f, 3.6f, g_t + i); break;
    case 6: skull(0, -3, 11); gold(8, 9, 6); break;
    case 7: for (int i = 0; i < 4; i++) ell(0, 10.f - i * 7, 11, 5, K(0xFFE060), K(0xC88818), M_METAL, 1.3f); break;
    case 8: { Push p(at(0, 7, PI, 1)); Push q(at(0, 12)); axe(19, true, false); } break;
    case 9: skull(0, -1, 14); ring(0, 0, 18, 2.6f, K(0xE04030)); break;
    case 10: clockFace(16, 0, true); break;
    default: clockFace(12, 0, true); ring(0, 0, 17, 3, w, 2.4f, 0.6f, 1.2f); tri(-15, -11, 5, 5, w, w, 0, 1.2f, -0.8f); break;
    }
}
static void abilityBtn(float x, int key) {
    const int need = key == 1 ? 3 : 6, hk = heroKind(); const char* name = HE[hk].ab[key - 1]; const float cd = key == 1 ? G.cdCry : G.cdRally, full = heroCd(key - 1); const int col = key == 1 ? C_RED : C_ORANGE;
    // sits in the sidebar: over the map it hid the path on two maps and blocked placing
    Tower* t = hero(); if (!t) return; bool have = t->lv >= need, ready = have && cd <= 0; const float y = 661, w = 126, h = 34; bool hv = over(x, y, w, h); Col c = rgb(have ? col : C_OFF); if (hv && ready) c = mixc(c, rgb(0xC27638), 0.3f);
    box(x + w / 2, y + h / 2, w / 2, h / 2, 1, c, rgb(ready ? 0xC27638 : 0x5A402F), M_BUTTON, 2);
    if (have && cd > 0) { float f = tclamp(cd / full, 0.05f, 1.f); box(x + w - w * f / 2, y + h / 2, w * f / 2, h / 2, 1, K(0x101810, 0.5f), K(0x101810, 0.5f)); }
    { Push p(at(x + 17, y + h / 2 - 1, 0, 0.6f)); abilityIcon(hk, key); }
    { std::string s = !have ? fmt("Level %d", need) : cd > 0 ? fmt("%d s", (int)ceilf(cd)) : std::string(name); float tw = textW(s.c_str(), 10.5f, 1.2f), sz = tw > 88 ? 10.5f * 88 / tw : 10.5f; text(x + 76, y + h / 2 - 6, s.c_str(), sz, K(0xFFFFFF), 0, 1.2f, 1.5f); }
    if (hv) { const char* s = HE[hk].lv[need]; const char* c = strchr(s, ':'); std::string b = c ? c + 2 : s; if (b[0] >= 'a') b[0] -= 32; note(560, name, b.c_str(), K(0x7C1010)); }
    if ((hv && IN.click) || IN.key['0' + key]) { if (hv) IN.click = false; if (!have) say(fmt("%s learns this at level %d", HE[hk].name, need)); else if (!(key == 1 ? useCry() : useRally())) say(cd > 0 ? "Not ready yet" : G.active ? "Nothing there to hit" : "Start a round first"); }
}
static void screenPlay(float dt) {
    if (G.over) g_place = g_sel = -1; if (G.over || G.hero >= 0) g_choose = false; bool frozen = g_pause || G.over || (G.won && !G.wonShown) || g_choose;
    int before = G.round; bool wasActive = G.active;
    if (!frozen) for (int i = 0; i < g_speed; i++) { static float acc = 0; if (i == 0) acc += dt; float take = acc; int n = tmin((int)(take / DT), 4); for (int k = 0; k < n; k++) step(); if (i == g_speed - 1) acc -= n * DT; if (acc > 0.1f) acc = 0; }
    if (wasActive && !G.active) { if (!G.over) { noteBest(); saveGame(); } else { G.round = before - 1; noteBest(); G.round = before; if (G.mission < 0) dropSave(); } }
    const Balloon *boss = 0, *boss2 = 0; for (auto& b : G.b) if (isBoss(b.type)) { if (!boss) boss = &b; else if (!boss2) boss2 = &b; } g_busy = G.active; if (!boss) playMapMusic(); else if (boss->type == B_KNOT) music(3, 158, -3, 2); else music(3, 146, 0, 2);  // the last boss: the same gallop, lower and faster
    if (g_auto && !frozen && !G.active && G.round > 0 && G.round != finalRound()) { static float w = 0; w += dt; if (w > 0.6f) { w = 0; saveGame(); startRound(); } }
    if (g_sel >= (int)G.tw.size() || (g_sel >= 0 && !G.tw[g_sel].alive)) g_sel = -1; if (g_sel < 0) g_sellAsk = -1;
    drawWorld(G.time, g_sel, true); bool inMap = IN.mx < 1000 && IN.my >= 0 && IN.my < 720 && IN.mx >= 0;
    if (g_place >= 0 && inMap && !frozen) {
        St s; { Tower q; q.type = g_place; s = baseStats(q); if (s.range < 1000) s.range *= reachMul(); } bool ok = canPlace(g_place, IN.mx, IN.my); Col c = ok ? K(0xFFFFFF, 0.2f) : K(0xFF3040, 0.3f); if (s.range < 1000) { ell(IN.mx, IN.my, s.range, s.range, c, c); ring(IN.mx, IN.my, s.range, 2, fade(c, 1) | 0xB0000000); } else ell(IN.mx, IN.my, TD[g_place].r + 5, TD[g_place].r + 5, c, c);
        { Push p(at(IN.mx, IN.my, 0, 1, ok ? 0.95f : 0.6f)); drawTower(g_place, 0, 0, -PI / 2, 0, g_t, 1, 0, true); if (g_place == T_PLANE) drawPlane(0, 0, -PI / 2, g_t); }
        if (IN.click || (IN.up && g_dragging)) { bool drag = !IN.click; IN.click = false; int i = placeTower(g_place, IN.mx, IN.my); if (i >= 0) { if (!IN.shift || g_place == T_HERO || G.cash < costOf(baseCost(g_place), IN.mx, IN.my)) { g_place = -1; g_sel = -1; } } else if (!drag) say(G.cash < costOf(baseCost(g_place), IN.mx, IN.my) ? "Not enough money" : g_place == T_BOAT ? "The Ferryman needs water" : g_place == T_MAW ? "The Marsh Maw needs water" : "Can't put that there"); }
    }
    if (IN.up) g_dragging = false; if (IN.rclick) { g_place = -1; g_sel = -1; }
    // top strip over the map
    for (int n = 0; n < (boss2 ? 2 : boss ? 1 : 0); n++) { const Balloon* q = n ? boss2 : boss; float f = q->hp / q->maxHp, cx = !boss2 ? 500.f : n ? 720.f : 280.f; text(cx, 9, BD[q->type].name, 16, K(0xFFFFFF), 0, 1.35f, 2); box(cx, 44, 200, 8, 6, INK, INK, 0, 2.2f); box(cx - 198 * (1 - f), 44, 198 * f, 6, 4, K(0xFF7050), K(0xC82018), M_PLASTIC); for (int i = 1; i < 4; i++) line(cx - 200 + i * 100.f, 38, cx - 200 + i * 100.f, 50, 2, K(0xFFFFFF, 0.8f)); }
    const char* hint = 0; if (G.mission >= 0) { if (!G.active && !G.over) hint = G.round == 0 ? MI[G.mission].rule : misFlag(MF_TOLL) && (G.round + 1) % 2 == 0 && G.round + 1 < finalRound() ? "after this round, the dark takes the marked tower." : misFlag(MF_ROT) && G.round + 1 < finalRound() && [] { for (auto& t : G.tw) if (t.alive && t.type != T_HERO && t.age == ROT_ROUNDS - 1) return true; return false; }() ? "whatever leans over falls after this round." : 0; } else if (G.active && G.bannerT > 0 && G.round <= NROUNDS) hint = RD[G.round - 1].hint; else if (!G.active && !G.over && vow(V_TOLL) && tollAfter(G.round + 1) && (G.round + 1) % 15) hint = "after this round, the dark takes the marked tower."; else if (!G.active && !G.over && G.round < NROUNDS) hint = RD[G.round].hint;
    if (hint && !boss) { std::string h = G.mission >= 0 && G.round == 0 ? hint : G.round == 0 && G.tw.empty() ? g_place >= 0 ? "Now click beside the path. Right click cancels." : "Click a tower on the right, then click the map." : G.round == 0 ? "Press Start when you are ready." : G.active ? hint : fmt("Next: %s", hint); float w = textW(h.c_str(), 13, 1.15f) / 2 + 18; float a = G.active ? tmin(1.f, G.bannerT) : 1; Push p(at(500, 0, 0, 1, a)); box(0, 28, w + 6, 19, 1, fade(rgb(0x2B2223), a), fade(rgb(0x765D5F), a), M_BUTTON, 2); text(0, 21, h.c_str(), 13, rgb(0xCBAD91), 0, 1.1f, 1.4f); }
    // sidebar
    box(1140, 360, 140, 360, 0, rgb(0x5C4A50), rgb(0x3A2E34), M_SLAB); box(1001, 360, 2, 360, 0, INK, INK);
    panel(1008, 6, 264, 78); skull(1032 + (G.leakT > 0 ? sinf(g_t * 60) * 2 : 0), 28, 16, (float)G.lives / tmax(1, G.livesMax)); text(1056, 20, fmt("%d", G.lives).c_str(), 17, G.leakT > 0 ? rgb(BLOOD) : BROWN, -1, 1.35f); coin(1032, 62, 12); text(1056, 53, money(G.cash).c_str(), 17, rgb(0x4C2808), -1, 1.35f);
    text(1262, 18, "Round", 11, FAINT, 1, 1.15f); text(1262, 36, G.round > finalRound() ? fmt("%d", G.round).c_str() : fmt("%d/%d", G.round, finalRound()).c_str(), 17, BROWN, 1, 1.35f); if (!G.active && fabs(G.lastIncome) >= 1) text(1262, 62, fmt("%s%s", G.lastIncome < 0 ? "-" : "+", money(fabs(G.lastIncome)).c_str()).c_str(), 11, G.lastIncome < 0 ? K(0x9C1414) : K(C_MOSS), 1, 1.2f);
    if (frozen) { Input old = IN; IN.click = false; IN.mx = -99; memset(IN.key, 0, sizeof IN.key); if (g_sel >= 0) sideTower(); else sideShop(); IN = old; } else if (g_sel >= 0) sideTower(); else { sideShop(); }
    if (!frozen) for (int i = 0; i < T_COUNT; i++) if (IN.key[(int)TD[i].key]) { if (const char* why = cantPlace(i)) say(why); else if (i == T_HERO && G.hero < 0 && g_place != T_HERO) openChooser(); else if (G.cash < (int)(baseCost(i) * costMul() * cheapest())) say("Not enough money yet"); else { g_place = g_place == i ? -1 : i; g_sel = -1; } }
    bool go = !frozen && IN.key[VK_SPACE];
    if (!G.active) { bool hot = G.round == 0 && !G.tw.empty() && fmodf(g_t, 1) < 0.5f; if (button(1010, 556, 260, 52, G.round == 0 ? "Start" : "Next round", hot ? 0x68A53C : C_GO, 19, !frozen) || go) { saveGame(); startRound(); } }
    else { static const int sc[] = {0, C_BLUE, 0x50295D, C_RED}; if (button(1010, 556, 260, 52, fmt("Speed x%d", g_speed).c_str(), sc[g_speed], 19, !frozen) || go) g_speed = g_speed % 3 + 1; }
    if (button(1010, 618, 126, 36, g_auto ? "Auto-start: on" : "Auto-start: off", g_auto ? C_GO : C_OFF, 10, !frozen)) { g_auto = !g_auto; saveSettings(); }
    if (button(1144, 618, 126, 36, "Pause", C_ORANGE, 12, !frozen) || (!frozen && IN.key[VK_ESCAPE])) { if (IN.key[VK_ESCAPE] && (g_place >= 0 || g_sel >= 0)) g_place = g_sel = -1; else { g_pause = true; IN.key[VK_ESCAPE] = false; if (!G.active && !G.over) saveGame(); } }
    { Input old = IN; if (frozen) { IN.click = false; IN.mx = -99; memset(IN.key, 0, sizeof IN.key); } abilityBtn(1010, 1); abilityBtn(1144, 2); if (frozen) IN = old; }
    { const int n = vowCount(G.vows); std::string s = G.mission >= 0 ? fmt("Mission: %s", MI[G.mission].name) : fmt("%s, %s", MD[G.map].name, DD[G.diff].name); if (n) s += fmt(", %d %s", n, n == 1 ? "vow" : "vows"); const float ty = hero() ? 705.f : 680.f; float sz = hero() ? 9.f : 11.f, tw = textW(s.c_str(), sz, 1.15f); if (tw > 262) sz *= 262 / tw;
        text(1140, ty, s.c_str(), sz, n ? K(0xFFC890) : K(0xFFF4D0), 0, 1.15f, 1.6f); if (n && !frozen && over(1004, ty - 7, 272, 24)) note(500, "Your vows", fmt("%s. They earn %s.", vowNames(G.vows).c_str(), vowBones(G.vows).c_str()).c_str(), K(0x7C1010)); }
    // clicks on towers come last so buttons above the map win
    if (!frozen && IN.click && inMap && g_place < 0) { int hit = -1; for (int i = 0; i < (int)G.tw.size(); i++) if (G.tw[i].alive && len2(G.tw[i].x - IN.mx, G.tw[i].y - IN.my) < 24 * 24) hit = i; g_sel = hit; if (hit >= 0) snd(SFX_CLICK); }
    announce(dt); if (g_choose && !g_pause) screenChoose();
    // overlays
    if (G.over || (G.won && !G.wonShown) || g_pause) {
        box(640, 360, 640, 360, 0, rgb(0x05040A, 0.72f), rgb(0x05040A, 0.72f)); panel(420, 170, 440, G.over || !g_pause ? 330.f : 426.f, CREAM, 14); for (int sd = -1; sd <= 1; sd += 2) for (int k = 0; k < 4; k++) { float an = 0.10f + k * 0.17f; Push q(at(640 + sd * 22.f, 158, sd > 0 ? -an : PI + an)); tri(40.f - k * 4, 0, 5, 38.f - k * 5, rgb(0xCED4DA), rgb(0x5B6073), M_METAL, 1.6f, PI / 2); } skull(640, 156, 30);  // a skull on a fan of blades

        if (!g_pause) troopPanel(480, 530, 320, true);
        if (G.over) {
            text(640, 200, "The camp has fallen", 26, rgb(BLOOD), 0, 1.4f); { Push p(at(640, 316, 0, 1.3f)); drawCamp(0, 0, 0, g_t, 0); } text(640, 398, fmt("You reached round %d and popped %s.", G.round, money((double)G.pops).c_str() + 1).c_str(), 12, BROWN, 0, 1.15f);
            if (button(446, 430, 190, 46, "Try again", C_GO, 16)) { if (G.mission < 0) g_vows = G.vows; g_drawSeed = GetTickCount(); startGame(G.map, G.diff, G.mission); enterGame(); saveGame(); } if (button(646, 430, 190, 46, G.mission >= 0 ? "Missions" : "Pick a map", C_BLUE, 16)) { g_scr = G.mission >= 0 ? SC_MISSIONS : SC_MAPS; G = Game(); }
        } else if (g_pause) {
            text(640, 198, "Paused", 30, BROWN, 0, 1.4f); slider(470, 258, 340, "Sound", g_volSfx); slider(470, 292, 340, "Music", g_volMus); if (button(470, 326, 340, 42, "Resume", C_GO, 15) || IN.key[VK_ESCAPE]) g_pause = false; if (button(470, 376, 165, 38, "Handbook", C_ORANGE, 12)) { g_back = SC_PLAY; g_scr = SC_BOOK; } if (button(645, 376, 165, 38, "Fullscreen", C_BLUE, 12)) g_fsReq = true; focusButton(470, 422, 340, 38);
            if (G.mission >= 0) { if (button(470, 470, 340, 42, "Give up", C_RED, 15)) { G = Game(); g_scr = SC_MISSIONS; g_pause = false; return; } text(640, 528, "Missions are short and are not saved.", 11, BROWN, 0, 1.1f); text(640, 550, "Your other game is safe.", 11, BROWN, 0, 1.1f); }
            else { if (button(470, 470, 340, 42, "Leave", C_RED, 15)) { if (!G.active) saveGame(); g_hasSave = !g_dir.empty(); G = Game(); g_scr = SC_TITLE; g_pause = false; return; } text(640, 528, G.active ? vow(V_RUSH) ? "Leaving now goes back to the last time the bell rang." : "Leaving now goes back to the start of this round." : "The game is saved.", 11, BROWN, 0, 1.1f); text(640, 550, "You can continue from the title screen.", 11, BROWN, 0, 1.1f); }
        } else if (G.mission >= 0) {
            const MisDef& m = MI[G.mission]; text(640, 198, m.name, 24, K(C_MOSS), 0, 1.4f); text(640, 234, !g_fresh ? "Done again." : G.mission >= UNMIS ? "Done. It unlocks nothing. You did it anyway." : "Done. This is yours now, in every game:", 12, BROWN, 0, 1.15f); glow(640, 302, 150, rgb(0xE8B040, 0.6f)); { Push p(at(640, 306, 0, 1.15f)); prizeArt(G.mission); }
            text(640, 362, m.prize, 15, K(0x7C1010), 0, 1.3f); { float w = 380; textBox(640 - w / 2, 386, w, m.gives, 10.5f, BROWN, 1.6f); } if (button(446, 436, 190, 46, "Missions", C_GO, 15)) { G = Game(); g_scr = SC_MISSIONS; } if (button(646, 436, 190, 46, "Pick a map", C_BLUE, 15)) { G = Game(); g_scr = SC_MAPS; }
        } else {
            text(640, 200, G.diff == NDIFF - 1 ? "Nothing left to breathe" : "The camp is safe!", 26, K(C_MOSS), 0, 1.4f); { Push p(at(640, 322, 0, 1.25f)); drawCamp(0, 0, (float)G.lives / G.livesMax, g_t, 0); } for (int i = 0; i < 14; i++) { float a = i * TAU / 14 + g_t * 0.4f; star(640 + cosf(a) * 130, 316 + sinf(a) * 72, 7, 5, 2.6f, K(BCOL[i % 5]), K(BCOL[i % 5]), 0, 1.2f, g_t); } text(640, G.vows ? 393.f : 402.f, fmt("%s on %s, %d lives left.", MD[G.map].name, DD[G.diff].name, G.lives).c_str(), 12, BROWN, 0, 1.15f);
            if (G.vows) { const int n = vowCount(G.vows); text(640, 411, vowMercy(G.vows) ? "With a mercy, so no medal and no bones." : fmt("%d %s kept, for %s.", n, n == 1 ? "vow" : "vows", vowBones(G.vows).c_str()).c_str(), 11, K(0x7C1010), 0, 1.2f); }
            if (button(446, 430, 190, 46, "Keep playing", C_GO, 15)) G.wonShown = true; if (button(646, 430, 190, 46, "Pick a map", C_BLUE, 15)) { dropSave(); G = Game(); g_scr = SC_MAPS; }
        }
    }
}
static void appFrame(float dt) {
    g_pr.clear(); X = Xf(); g_t += dt;
    if (g_scr == SC_TITLE) screenTitle(); else if (g_scr == SC_MAPS) screenMaps(); else if (g_scr == SC_BOOK) screenBook(); else if (g_scr == SC_MISSIONS) screenMissions(); else if (g_scr == SC_VOWS) screenVows(); else if (g_scr == SC_ALTAR) screenAltar(); else screenPlay(dt);
    if (g_msgT > 0) { g_msgT -= dt; float a = tmin(1.f, g_msgT * 2), w = textW(g_msg.c_str(), 14, 1.2f) / 2 + 20; Push p(at(500, 0, 0, 1, a)); box(0, 580, w + 6, 21, 1, fade(rgb(C_RED), a), fade(rgb(0xC27638), a), M_BUTTON, 2.2f); text(0, 572, g_msg.c_str(), 14, rgb(0xEDF5F4), 0, 1.15f, 1.6f); }
    IN.click = IN.up = IN.rclick = false; memset(IN.key, 0, sizeof IN.key);
}
