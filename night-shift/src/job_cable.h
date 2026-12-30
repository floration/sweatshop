// job_cable.h - the cable crew: draw cables from post to post. The rules are in cable_sim.h. Drag from an end, or from a cable that is already there;
// drag back to shorten it, drag across another one and that one is cut. Right click takes a cable away.
#pragma once
#include "job.h"
#include "cable_sim.h"

static const u32 CABLEC[4] = { HEX(0xffa838), HEX(0x4cc8ff), HEX(0xff6ab0), HEX(0x8cf06a) };
struct CableJob : Job {
    cable::Board b; cable::Lines cur; std::vector<cable::Lines> hist; int drag = -1, over = -1; float glow[4] = {}, areaLit[cable::MAXV] = {}; uint8_t id[cable::MAXV] = {}, state[cable::MAXV] = {}; int nArea = 1; static constexpr float S = 2.0f;
    bool load(const Puzzle& p) override { pz = &p; cur = cable::Lines(); hist.clear(); drag = -1; bool ok = cable::parse(p.map, p.rule("areas") ? cable::R_AREAS : 0, b); judge(); return ok; }
    void judge() { nArea = cable::areas(b, cable::cutOf(b, cur), id); cable::judge(b, id, nArea, state); }
    void extent(float& w, float& d) const override { w = (b.w - 1) * S + 1.0f; d = (b.h - 1) * S + 1.0f; } void place(vec3 c) override { size = S; org = c - V((b.w - 1) * .5f * S, 0, (b.h - 1) * .5f * S); }
    void undo() override { if (hist.empty()) return; cur = hist.back(); hist.pop_back(); drag = -1; judge(); } bool canUndo() const override { return !hist.empty(); } void restart() override { bool any = false; for (auto& p : cur.p) any |= p.size() > 0; if (!any) return; hist.push_back(cur); cur = cable::Lines(); drag = -1; judge(); } bool solved() const override { return drag < 0 && cable::solved(b, cur); }
    std::string pack() const override { std::string s; for (int k = 0; k < b.np; k++) { for (uint8_t v : cur.p[k]) s += (char)('0' + v); s += '/'; } return s; }
    void unpack(const std::string& s) override { cur = cable::Lines(); hist.clear(); int k = 0; cable::Set used = 0; for (char c : s) { if (c == '/') { if (++k >= b.np) break; continue; } int v = c - '0'; if (v < 0 || v >= b.w * b.h || (used >> v & 1) || (!cur.p[k].empty() && abs(v % b.w - cur.p[k].back() % b.w) + abs(v / b.w - cur.p[k].back() / b.w) != 1) || (cur.p[k].empty() && b.endOf(v) != k)) { cur = cable::Lines(); break; } used |= 1ull << v; cur.p[k].push_back((uint8_t)v); } judge(); }
    int lineAt(int v, int* at = 0) const { for (int k = 0; k < b.np; k++) for (size_t i = 0; i < cur.p[k].size(); i++) if (cur.p[k][i] == v) { if (at) *at = (int)i; return k; } return -1; }
    // the next post of the cable being drawn. False: it can't go there
    bool extend(int v, World& w) {
        cable::Path& p = cur.p[drag]; for (size_t i = 0; i < p.size(); i++) if (p[i] == v) { if (i + 1 < p.size()) { p.resize(i + 1); w.play(S_TICK, .2f, .9f); } return true; } if (cable::joined(b, cur, drag)) return false; bool near1 = false; for (int d = 0; d < 4; d++) near1 |= b.next(p.back(), d) == v; if (!near1) return false; int e = b.endOf(v); if (e >= 0 && e != drag) return false;
        int at, k = lineAt(v, &at); if (k >= 0) { cable::Path& q = cur.p[k]; q.resize(at); if (q.size() < 2) q.clear(); w.play(S_SNIP, .3f); } p.push_back((uint8_t)v); if (cable::joined(b, cur, drag)) { w.play(S_RING1, .35f, 1 + drag * .12f); glow[drag] = 1; } else w.play(S_TICK, .22f, 1 + tmin(20, (int)p.size()) * .025f); return true;
    }
    void input(World& w) override {
        float x, y; mouseAt(w, x, y); int tx = (int)floorf(x + .5f), ty = (int)floorf(y + .5f); const float dx = x - tx, dy = y - ty; over = !w.pointing || tx < 0 || ty < 0 || tx >= b.w || ty >= b.h || !(b.post >> (ty * b.w + tx) & 1) ? -1 : ty * b.w + tx; const bool close = dx * dx + dy * dy < .20f; Input& in = *w.in;
        if (in.rh && over >= 0 && drag < 0) { int k = lineAt(over); if (k >= 0) { hist.push_back(cur); cur.p[k].clear(); w.play(S_SNIP, .3f); judge(); } return; }
        if (in.lh && over >= 0 && close) { int at, k = lineAt(over, &at), e = b.endOf(over); if (e >= 0 || k >= 0) { hist.push_back(cur); if (e >= 0 && !(k == e && at + 1 == (int)cur.p[k].size() && !cable::joined(b, cur, e))) { drag = e; cur.p[e].assign(1, (uint8_t)over); } else { drag = k; cur.p[k].resize(at + 1); } w.play(S_TICK, .3f, .8f); judge(); } }
        if (drag >= 0 && !in.ld) { if (cur.p[drag].size() < 2) cur.p[drag].clear(); drag = -1; bool same = !hist.empty(); for (int k = 0; k < b.np && same; k++) same = hist.back().p[k] == cur.p[k]; if (same) hist.pop_back(); judge(); return; }
        if (drag >= 0 && over >= 0 && (dx * dx + dy * dy < .26f) && over != cur.p[drag].back()) {   // the mouse may have jumped: go the short way there, round what is in the way
            if (!extend(over, w) && !cable::joined(b, cur, drag)) { std::vector<int> q(1, cur.p[drag].back()), from(b.w * b.h, -1); from[q[0]] = q[0]; for (size_t i = 0; i < q.size() && from[over] < 0; i++) for (int d = 0; d < 4; d++) { int n = b.next(q[i], d); if (n < 0 || from[n] >= 0 || (n != over && (lineAt(n) >= 0 || b.endOf(n) >= 0))) continue; from[n] = q[i]; q.push_back(n); } if (from[over] >= 0) { std::vector<int> way; for (int v = over; v != q[0]; v = from[v]) way.push_back(v); if (way.size() < 5) for (size_t i = way.size(); i-- > 0;) if (!extend(way[i], w)) break; } } judge(); }
    }
    void tick(World& w) override { for (int k = 0; k < 4; k++) glow[k] = approach(glow[k], 0, w.dt * 1.6f); for (int i = 0; i < b.blocks(); i++) areaLit[i] = approach(areaLit[i], (b.rules & cable::R_AREAS) && state[id[i]] == 1 ? 1.f : 0.f, w.dt * 4); }
    void draw(World& w, float in, bool active, float lit) override {
        const float s = S; const bool ar = (b.rules & cable::R_AREAS) != 0; w.put(M_CUBE, mT(org.x + (b.w - 1) * .5f * s, org.y - .16f, org.z + (b.h - 1) * .5f * s) * mS((b.w - 1) * s + 1.5f, .155f, (b.h - 1) * s + 1.5f), HEX(0x2a323a)); int lamps = 0; const int seed = b.w * 31 + b.h * 7 + b.a[0] * 5 + b.b[0];
        for (int y = 0; y + 1 < b.h; y++) for (int x = 0; x + 1 < b.w; x++) {
            const int i = y * (b.w - 1) + x; vec3 p = spot(x + .5f, y + .5f); M34 T = mT(p.x, p.y, p.z) * mS(s); const float on = areaLit[i]; const u32 h = hash3(x, y, seed, 3); const bool full = ar && drag < 0 && state[id[i]] == 2 && nArea > 1; w.put(M_LOT, T, ar ? cmix(full ? HEX(0x4a3f40) : HEX(0x465157), HEX(0x8a7750), on * .75f) : h & 1 ? HEX(0x37474a) : HEX(0x3c4850));
            if (b.block[i] == cable::HOME) { w.put(M_HOME, T * mT(0, .04f, .02f) * mS(1.28f), ~0u, 0, on); if (on > .5f && lamps < 14) { w.lamp(p + V(0, .5f, .7f), 2.2f, V(1, .62f, .28f) * (.5f * on)); lamps++; } }
            else if (b.block[i] >= cable::EXCH) { const int n = b.block[i] - cable::EXCH; w.put(M_EXCH, T * mT(0, .04f, 0) * mS(1.12f), ~0u, 0, on); for (int k = 0; k < n; k++) { vec3 q = mpt(T, V((k - (n - 1) * .5f) * .105f * 1.12f, .04f + .425f * 1.12f, .11f * 1.12f)); w.put(M_GLOWBALL, mT(q.x, q.y, q.z) * mS(.075f), on > .5f ? HEX(0xffc060) : HEX(0xcfe6ff), 0, .55f + .8f * on); } if (in > .35f) w.number(mpt(T, V(-.06f, .54f, -.05f)), V(s, 0, 0), fmt("%d", n), withA(on > .5f ? HEX(0xffd890) : HEX(0xf0f6ff), smooth(.35f, .8f, in)), .30f); }
            else if (!ar || h % 3 == 0) { if (h % 5 < 3) w.put(M_TREE, T * mT(((h >> 8) % 9 - 4) * .05f, .04f, ((h >> 12) % 9 - 4) * .05f) * mS(.15f + (h >> 16) % 5 * .012f)); if (!ar && h % 4 == 1) w.put(M_TREE, T * mT(.2f, .04f, -.2f) * mS(.13f)); }
        }
        for (int v = 0; v < b.w * b.h; v++) if (b.post >> v & 1 && b.endOf(v) < 0) { vec3 p = spot((float)(v % b.w), (float)(v / b.w)); int k = lineAt(v); w.put(M_POST, mT(p.x, p.y, p.z) * mS(s), k >= 0 ? CABLEC[k] : HEX(0x9fb2b8), 0, k >= 0 ? .8f : .22f); }
        for (int k = 0; k < b.np; k++) {
            const bool j = cable::joined(b, cur, k); const float g = (j ? 1.0f : .55f) + glow[k] * 1.2f; for (int e = 0; e < 2; e++) { int v = e ? b.b[k] : b.a[k]; vec3 p = spot((float)(v % b.w), (float)(v / b.w)); w.put(M_ENDA + k, mT(p.x, p.y, p.z) * mS(s * (active && over == v ? 1.12f : 1.0f)), CABLEC[k], 0, j ? 1.1f : .75f); u32 c = CABLEC[k]; w.put(M_MARK, mT(p.x, p.y + .012f, p.z) * mS(1.5f), withA(c, .35f), KPOOL, 1); }
            for (size_t i = 0; i + 1 < cur.p[k].size(); i++) { int u = cur.p[k][i], v = cur.p[k][i + 1]; vec3 a = spot((float)(u % b.w), (float)(u / b.w)), d = spot((float)(v % b.w), (float)(v / b.w)) - a; float run = j ? .25f * powf(tmax(0.0f, sinf((float)w.time * 4 - i * .7f)), 6) : 0; w.put(M_CABLE, mT(a.x, a.y, a.z) * mRY(atan2f(-d.z, d.x)) * mS(s), CABLEC[k], 0, g * .75f + run); w.put(M_MARK, mT(a.x + d.x * .5f, a.y + .010f, a.z + d.z * .5f) * mRY(atan2f(-d.z, d.x)) * mS(s * 1.2f, 1, .9f), withA(CABLEC[k], .28f * g), KPOOL, 1); }
        }
        if (active && over >= 0) { vec3 p = spot((float)(over % b.w), (float)(over / b.w)); w.put(M_MARK, mT(p.x, p.y + .02f, p.z) * mS(s * .62f), HEX(0xffffff, .40f), KRING); } (void)lit;
        const float cx = (b.w - 1) * .5f, cz = (b.h - 1) * .5f; if (in > .02f) for (int k = -1; k <= 1; k += 2) { vec3 p = spot(cx + k * b.w * .27f, cz - .2f, 2.1f); w.lamp(p, 12, V(.70f, .84f, 1) * (1.10f * in)); }
    }
    void finish() override { cable::Lines l; Walkers(l); cur = l; hist.clear(); judge(); }
    int Walkers(cable::Lines& l) { if (b.rules & cable::R_AREAS) return cable::answers(b, l); cable::Walker w; int n = 0; bool ok = w.run(b, true, 40000000, [&](const cable::Lines& x) { if (!n++) l = x; return n < 2; }); return ok ? n : -1; }
    std::string prove() override {
        cable::Lines l; int n = Walkers(l); if (n < 0) return "is too big to prove"; if (n != 1) return n ? "has more than one answer" : "has no answer"; if (!cable::solved(b, l)) return "its answer is refused"; int detour = 0, len = 0; for (int k = 0; k < b.np; k++) { len += (int)l.p[k].size(); detour += (int)l.p[k].size() - 1 - abs(b.a[k] % b.w - b.b[k] % b.w) - abs(b.a[k] / b.w - b.b[k] / b.w); } uint8_t q[cable::MAXV]; int a = cable::areas(b, cable::cutOf(b, l), q);
        if (b.rules & cable::R_AREAS) { bool two = false; for (int i = 0; i < b.blocks(); i++) for (int j = 0; j < i; j++) two |= q[i] != q[j] && b.block[i] && b.block[j]; if (!two) return "never cuts anything apart"; } LOG("%-24s one answer, %d posts used, %d longer than the straight way, %d areas", pz->name.c_str(), len, detour, a); return "";
    }
    bool playThrough(World& w) override { cable::Lines l; Walkers(l); w.in->ld = false; for (int k = 0; k < b.np; k++) { for (size_t i = 0; i < l.p[k].size(); i++) frame(w, (float)(l.p[k][i] % b.w), (float)(l.p[k][i] / b.w), 1); frame(w, -5, -5, 0); if (cur.p[k] != l.p[k]) return false; } if (!solved()) return false; std::string k = pack(); while (canUndo()) undo(); for (auto& p : cur.p) if (!p.empty()) return false; unpack(k); bool ok = solved(); load(*pz); return ok; }
};
