// trade.h - what goes on at the garages, dealerships, repair shops and junkyards: fixing parts, setting the car up, buying
// wrecks to restore, selling, and owning the place itself. Included by main.cpp just before the garage screen, which draws
// the first three tabs (cars, upgrades, paint) itself and hands the rest to garTab().
#pragma once
enum GarTab { GT_CARS, GT_UPG, GT_PAINT, GT_SETUP, GT_REPAIR, GT_SALV, GT_SELL, GT_BIZ, GT_COUNT };
static const char* GT_NAME[GT_COUNT] = { "CARS", "UPGRADES", "PAINT", "SETUP", "REPAIR", "WRECKS", "SELL", "THIS PLACE" };
static bool tabAt(int kind, int t) {   // which counter each kind of place has
    static const u32 M[4] = { 1 << GT_CARS | 1 << GT_UPG | 1 << GT_PAINT | 1 << GT_SETUP | 1 << GT_REPAIR | 1 << GT_BIZ, 1 << GT_CARS | 1 << GT_SELL | 1 << GT_PAINT | 1 << GT_BIZ, 1 << GT_REPAIR | 1 << GT_SETUP | 1 << GT_BIZ, 1 << GT_SALV | 1 << GT_REPAIR | 1 << GT_SELL | 1 << GT_BIZ };
    return (M[kind] >> t & 1) != 0 && !(g_cruise && (t == GT_BIZ || t == GT_SELL)) && !(g_guest && t == GT_BIZ); }   // no buying land in somebody else's world
static int listPrice(int id, int kind) { return kind == GK_DEALER ? CARS[id].price * 9 / 10 / 50 * 50 : CARS[id].price; }

// ------------------------------------------------------------------ repairs
static bool ownsPlace(const Poi& p) { return SV.biz.count(poiKey(p.ci, p.cj)) != 0; }
static float shopRate(const Poi& p) { static const float R[4] = { 1, 1.2f, 0.8f, 0.5f }; return g_cruise ? 0.0f : R[garKind(p)] * (ownsPlace(p) ? 0.5f : 1.0f); }
static float bestPart(int kind) { return kind == GK_JUNK ? 0.75f : 1.0f; }   // the junkyard only has second-hand ones
static int partFix(int id, const Cond& c, int i, float rate, float upTo) { float need = tmax(0.0f, upTo - c.part[i]); return need < 0.02f ? 0 : tmax(rate > 0 ? 10 : 0, (int)(tmax(6000, CARS[id].price) * PART_COST[i] * need * rate) / 10 * 10); }
static int bodyFix(int id, const Cond& c, float rate) { return c.hp >= 99.5f && !c.nd ? 0 : tmax(rate > 0 ? 20 : 0, (int)((tmax(6000, CARS[id].price) * 0.10f * (100 - c.hp) / 100 + c.nd * 30) * rate) / 10 * 10); }
static int allFix(int id, const Cond& c, float rate, float upTo) { int s = bodyFix(id, c, rate); for (int i = 0; i < PT_COUNT; i++) s += partFix(id, c, i, rate, upTo); return s; }
static int worthOf(int id) { const Owned& o = SV.cars[id]; float v = (float)CARS[id].price; for (int u = 0; u < UP_COUNT; u++) for (int l = 1; l <= o.t.up[u]; l++) v += upgCost(id, u, l) * 0.5f; return (int)(v * 0.6f * (0.12f + 0.88f * o.c.shape()) * (1 - 0.25f * clampf((float)(o.c.km / 5000), 0, 1))) / 50 * 50; }
static void restoredCheck(int id) {   // a wreck brought all the way back
    Cond& c = SV.cars[id].c; if (!c.salv || c.shape() < 0.985f || c.nd) return; c.salv = false; SV.restored++; toast("RESTORED", CARS[id].name, GOLD, 1, 3.2f); A.ui(S_WIN, 0.5f); addRep(200, "brought a wreck back to life"); }
static bool pay(long long cost, const char* what) {
    if (SV.money < cost) { A.ui(S_LOSE, 0.3f); toast("NOT ENOUGH MONEY", money(cost - SV.money).insert(0, "you need ").c_str(), RED, 0, 1.8f); return false; }
    SV.money -= cost; A.ui(S_CASH, 0.5f); toast(what, "", GOLD, 0, 1.6f); return true; }

// ------------------------------------------------------------------ the junkyard's stock: three wrecks that change every day
struct Wreck { int id, price; Cond c; u64 key; bool gone; };
static Wreck wreckAt(const Poi& p, int slot) {
    int day = (int)(SV.hours / 24); u32 h = hash2(p.ci * 31 + slot, p.cj * 17 + day, g_seed + 7100); Wreck w; static const int POOL[3][4] = { { 1, 4, 7, 10 }, { 2, 5, 8, 2 }, { 3, 6, 9, 3 } }; w.id = POOL[slot % 3][(h >> 13) & 3];   /* each slot has its own, so never two the same */ w.c.fresh(); w.c.salv = true;
    for (int i = 0; i < PT_COUNT; i++) w.c.part[i] = 0.02f + 0.55f * ((hash2(i, slot, h) >> 8) / 16777216.0f); w.c.hp = 18.0f + (h >> 5) % 40; w.c.km = 900 + (h >> 9) % 7000; w.c.pull = h & 1 ? 1.0f : -1.0f; w.c.nd = 7 + (h >> 3) % 2;
    const CarSpec& s = CARS[w.id]; for (int i = 0; i < w.c.nd; i++) { u32 q = hash2(i, 91, h); float a = q % 628 * 0.01f, x = cosf(a), z = sinf(a), k = 1 / tmax(fabsf(x), fabsf(z)); w.c.dentP[i] = V(x * k * s.wid * 0.5f, 0.5f + (q >> 10) % 40 * 0.01f, z * k * s.len * 0.5f); w.c.dentK[i] = 0.22f + (q >> 16) % 16 * 0.01f; }
    w.price = (int)(s.price * (0.14f + 0.22f * w.c.shape())) / 50 * 50; w.key = (u64)h << 8 | (u64)slot << 4 | 1; w.gone = SV.bought.count(w.key) != 0; return w; }

// ------------------------------------------------------------------ owning a place
static int bizPrice(const Poi& p) { static const int B[4] = { 24000, 45000, 18000, 12000 }; return (B[garKind(p)] + (int)(hash2(p.ci, p.cj, g_seed + 55) % 40) * 500); }
static double bizTill(const Poi& p) { auto it = SV.biz.find(poiKey(p.ci, p.cj)); if (it == SV.biz.end()) return 0; double h = SV.hours - it->second.from; h = h < 0 ? 0 : h > 48 ? 48 : h; return bizPrice(p) * 0.011 * it->second.level * h; }

// the car in the shop is g_pc: these work on its stored condition, then put it back in the car
static void condBack() { bool f = g_condLive; loadCond(g_pc, SV.cars[SV.car].c); g_condLive = f; }
static void fixAll(const Poi& p) { storeCond(); Cond& c = SV.cars[SV.car].c; float rate = shopRate(p), to = bestPart(garKind(p)); int cost = allFix(SV.car, c, rate, to); if (cost <= 0 && rate > 0) return; if (!pay(cost, "REPAIRED")) return;
    for (int i = 0; i < PT_COUNT; i++) c.part[i] = tmax(c.part[i], to); c.hp = 100; c.nd = 0; c.pull = 0; condBack(); g_pc.temp = 84; restoredCheck(SV.car); writeSave(); }

// one of the tabs from SETUP on. Returns true when the car on the turntable has to be rebuilt
static int menu(const char* const* items, const std::string* vals, int n, int& sel, float x, float y, float w, float rowH, bool keys, int k, int rows, int* top);
static bool garTab(int tab, const Poi& p, int& sel, float x, float y, float w) {
    int cur = SV.car, kind = garKind(p), ts = S1 + (S1 + 1) / 2; float rh = 26.0f * S1; Owned& me = SV.cars[cur]; char b[96]; const char* names[24]; std::string vals[24];
    auto pct = [&](float v) { snprintf(b, sizeof b, "%d%%", (int)(v * 100 + 0.5f)); return std::string(b); };
    if (tab == GT_SETUP) {
        for (int i = 0; i < ST_COUNT; i++) { names[i] = SETUP_NAME[i]; vals[i] = SETUP_OPT[i][setOf(me.t, i)]; }
        static int stop_; int rows = (int)clampf((U.H - 84.0f * S1 - y) / rh, 4, ST_COUNT), c = menu(names, vals, ST_COUNT, sel, x, y, w, rh, true, ts, rows, &stop_); float dy = y + rows * rh + 5.0f * S1; U.para(x, dy + 14.0f * S1, w, SETUP_DESC[sel], GREY, S1, 14.0f * S1); int cost = g_cruise ? 0 : setupCost(cur, sel);
        U.textf(x, dy, WHITE, S1, 0, "%s A CHANGE    BACK TO FACTORY IS FREE", money(cost).c_str()); int d = menuRight() || c >= 0 ? 1 : menuLeft() ? -1 : 0;
        if (d) { if (c >= 0) sel = c; if (CARS[cur].style == BS_BIKE && (sel == ST_DIFF || sel == ST_TRAIN)) { A.ui(S_LOSE, 0.3f); toast("NOT ON A BIKE", "", GREY, 0, 1.4f); return false; }
            int to = (setOf(me.t, sel) + d + SETUP_N[sel]) % SETUP_N[sel]; if (to && !pay(cost, SETUP_OPT[sel][to])) return false; me.t.set[sel] = to; if (!to) A.ui(S_UI, 0.3f); setPlayerCar(); writeSave(); return true; }
    } else if (tab == GT_REPAIR) {
        storeCond(); Cond& c = me.c; float rate = shopRate(p), to = bestPart(kind); int all = allFix(cur, c, rate, to), body = bodyFix(cur, c, rate); names[0] = "FIX EVERYTHING"; vals[0] = all ? money(all) : "NOTHING TO DO"; names[1] = "BODYWORK"; vals[1] = pct(c.hp / 100) + (body ? "  " + money(body) : "");
        for (int i = 0; i < PT_COUNT; i++) { int f = partFix(cur, c, i, rate, to); names[i + 2] = PART_NAME[i]; vals[i + 2] = pct(c.part[i]) + (f ? "  " + money(f) : ""); }
        static int top; int rows = tmax(5, (int)((U.H - 80.0f * S1 - y) / rh)), k = menu(names, vals, PT_COUNT + 2, sel, x, y, w, rh, true, ts, rows, &top); float dy = y + tmin(rows, PT_COUNT + 2) * rh + 6.0f * S1;
        U.textf(x, dy, GREY, S1, 0, "%s   %d KM ON THE CLOCK%s", kind == GK_JUNK ? "USED PARTS: GOOD FOR 75% AT MOST" : ownsPlace(p) ? "YOUR PLACE: HALF PRICE" : "NEW PARTS", (int)c.km, c.salv ? "   RESTORATION" : "");
        if (k == 0) { fixAll(p); return true; }
        if (k == 1 && body && pay(body, "BODY STRAIGHTENED")) { c.hp = 100; c.nd = 0; condBack(); restoredCheck(cur); writeSave(); return true; }
        if (k > 1) { int f = partFix(cur, c, k - 2, rate, to); if (f && pay(f, PART_NAME[k - 2])) { c.part[k - 2] = to; if (k - 2 == PT_STEER) c.pull = 0; condBack(); if (k - 2 == PT_RADIATOR) g_pc.temp = 84; restoredCheck(cur); writeSave(); } }
    } else if (tab == GT_SALV) {
        Wreck W[3]; for (int i = 0; i < 3; i++) { W[i] = wreckAt(p, i); names[i] = CARS[W[i].id].name; vals[i] = W[i].gone ? "SOLD" : SV.cars[W[i].id].own ? "YOU HAVE ONE" : money(W[i].price); }
        int c = menu(names, vals, 3, sel, x, y, w, 30.0f * S1, true, ts, 0, 0); const Wreck& s = W[sel]; float dy = y + 100.0f * S1; int full = allFix(s.id, s.c, 0.8f, 1);
        U.textf(x, dy, WHITE, S1, 0, "CONDITION %d%%   %d KM", (int)(s.c.shape() * 100), (int)s.c.km); U.textf(x, dy + 16.0f * S1, GREY, S1, 0, "%s TO RESTORE   %s NEW", money(full).c_str(), money(CARS[s.id].price).c_str()); U.para(x, dy + 38.0f * S1, w, "no rank needed. New stock every day", GREY, S1, 14.0f * S1);
        for (int i = 0; i < PT_COUNT; i++) { float px = x + (i % 2) * w * 0.5f, py = dy + 60.0f * S1 + (i / 2) * 15.0f * S1; static const char* SH[4] = { "TYRE F L", "TYRE F R", "TYRE R L", "TYRE R R" }; U.text(px, py, i < PT_TYRE ? PART_NAME[i] : SH[i - PT_TYRE], GREY, S1); U.textf(px + w * 0.46f, py, s.c.part[i] < 0.3f ? RED : WHITE, S1, 2, "%d%%", (int)(s.c.part[i] * 100)); }
        if (c >= 0) { const Wreck& q = W[c]; if (q.gone || SV.cars[q.id].own) A.ui(S_LOSE, 0.3f); else if (pay(q.price, "YOURS NOW")) { storeCond(); SV.bought.insert(q.key); Owned& o = SV.cars[q.id]; o.own = true; o.t = Tune(); o.paint = -1; o.c = q.c; g_condLive = false; SV.car = q.id; setPlayerCar(); writeSave(); return true; } }
    } else if (tab == GT_SELL) {
        storeCond(); std::vector<int> ids; for (int i = 1; i < NCARS; i++) if (SV.cars[i].own) ids.push_back(i); if (ids.empty()) { U.para(x, y, w, "you only have the car you started with, and nobody wants to buy that", GREY, S1, 14.0f * S1); return false; }
        int n = tmin(24, (int)ids.size()); for (int i = 0; i < n; i++) { names[i] = CARS[ids[i]].name; vals[i] = money(worthOf(ids[i]) * (kind == GK_JUNK ? 0.6f : 1.0f)); } sel = tmin(sel, n - 1); static int top, sure = -1; int rows = tmax(4, (int)((U.H - 90.0f * S1 - y) / rh)), c = menu(names, vals, n, sel, x, y, w, rh, true, ts, rows, &top); if (sure != sel) sure = -1;
        U.textf(x, y + tmin(rows, n) * rh + 8.0f * S1, sure == sel ? RED : GREY, S1, 0, "%s", sure == sel ? "ENTER AGAIN TO SELL IT" : "THE BETTER ITS CONDITION, THE MORE IT FETCHES");
        if (c >= 0) { sel = c; if (sure != c) { sure = c; return false; } sure = -1; int id = ids[c]; long long v = (long long)(worthOf(id) * (kind == GK_JUNK ? 0.6f : 1.0f)); SV.cars[id].own = false; SV.cars[id].t = Tune(); SV.cars[id].paint = -1; SV.cars[id].c.fresh(); if (SV.car == id) { g_condLive = false; SV.car = 0; setPlayerCar(); } earn(v, CARS[id].name); writeSave(); return true; }
    } else if (tab == GT_BIZ) {
        GraphCache gc; u64 key = poiKey(p.ci, p.cj); auto it = SV.biz.find(key); bool mine = it != SV.biz.end(); int price = bizPrice(p), lv = mine ? it->second.level : 0, up = price * 6 / 10; double till = bizTill(p); int n = 0; if (!mine) { names[n] = "BUY THIS PLACE"; vals[n++] = money(price); } else { names[n] = "EMPTY THE TILL"; vals[n++] = money((long long)till); names[n] = "BUILD IT UP"; vals[n++] = lv >= 3 ? "FULL SIZE" : money(up); }
        int c = menu(names, vals, n, sel, x, y, w, 30.0f * S1, true, ts, 0, 0); float dy = y + n * 30.0f * S1 + 10.0f * S1; U.textf(x, dy, WHITE, S1, 0, "%s  %s%s", regionName(p.x, p.z).c_str(), GAR_NAME[kind], mine ? lv == 3 ? "   LEVEL 3" : lv == 2 ? "   LEVEL 2" : "   LEVEL 1" : ""); U.textf(x, dy + 16.0f * S1, GREY, S1, 0, "TAKES %s A DAY", money((long long)(price * 0.011 * 24 * tmax(1, lv))).c_str());
        U.para(x, dy + 38.0f * S1, w, "the till holds two days of takings, so come back for it. Repairs at your own place are half price", GREY, S1, 14.0f * S1); double all = 0; int cnt = 0; for (auto& kv : SV.biz) { Poi q; if (poiAt(ckx(kv.first), ckz(kv.first), q)) { all += bizPrice(q) * 0.011 * 24 * kv.second.level; cnt++; } } if (cnt) U.textf(x, dy + 84.0f * S1, GOLD, S1, 0, "YOU OWN %d PLACE%s: %s A DAY", cnt, cnt == 1 ? "" : "S", money((long long)all).c_str());
        if (c == 0 && !mine) { if (pay(price, "IT'S YOURS")) { Biz q = { 1, SV.hours }; SV.biz[key] = q; addRep(150, "a business of your own"); writeSave(); } }
        else if (c == 0 && till >= 1) { it->second.from = SV.hours; earn((long long)till, "takings"); writeSave(); } else if (c == 1 && lv < 3) { if (pay(up, "BUILT UP")) { double keep = till; it->second.level++; it->second.from = SV.hours; if (keep >= 1) SV.money += (long long)keep; writeSave(); } }
    }
    return false;
}
