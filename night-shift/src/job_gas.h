// job_gas.h - the gas company: mark where the leaks are. The rules are in gas_sim.h. Left click a leak, right click "nothing here", both can be painted.
#pragma once
#include "job.h"
#include "gas_sim.h"

struct GasJob : Job {
    gas::Board b; gas::Marks cur; std::vector<gas::Marks> hist; gas::Set bad = 0; int brush = -1, over = -1; float pop[gas::MAXT] = {}; static constexpr float S = 1.42f;
    bool load(const Puzzle& p) override { pz = &p; int r = (p.rule("pairs") ? gas::R_PAIRS : 0) | (p.rule("sight") ? gas::R_SIGHT : 0); cur = gas::Marks(); hist.clear(); bad = 0; return gas::parse(p.map, r, b); }
    void extent(float& w, float& d) const override { w = b.w * S; d = b.h * S; } void place(vec3 c) override { size = S; org = c - V((b.w - 1) * .5f * S, 0, (b.h - 1) * .5f * S); }
    void undo() override { if (hist.empty()) return; cur = hist.back(); hist.pop_back(); bad = gas::wrongNow(b, cur); } bool canUndo() const override { return !hist.empty(); } void restart() override { if (!(cur.leak | cur.clear)) return; hist.push_back(cur); cur = gas::Marks(); bad = 0; } bool solved() const override { return gas::check(b, cur.leak); }
    std::string pack() const override { return fmt("%llx %llx", (unsigned long long)cur.leak, (unsigned long long)cur.clear); }
    void unpack(const std::string& s) override { unsigned long long a = 0, c = 0; if (sscanf(s.c_str(), "%llx %llx", &a, &c) == 2) { cur.leak = a & b.open; cur.clear = c & b.open & ~cur.leak; } hist.clear(); bad = gas::wrongNow(b, cur); }
    void input(World& w) override {
        float x, y; mouseAt(w, x, y); int tx = (int)floorf(x + .5f), ty = (int)floorf(y + .5f); over = !w.pointing || tx < 0 || ty < 0 || tx >= b.w || ty >= b.h ? -1 : ty * b.w + tx; Input& in = *w.in; if (!in.ld && !in.rd) brush = -1; if (over < 0 || !(b.open >> over & 1)) return; const int now = cur.at(over);
        if (in.lh || in.rh) { const int want = in.lh ? gas::LEAK : gas::CLEAR; brush = now == want ? gas::UNK : want; hist.push_back(cur); } else if (brush < 0 || now == brush || (now != gas::UNK && brush != gas::UNK)) return;
        const gas::Set m = 1ull << over; cur.leak &= ~m; cur.clear &= ~m; if (brush == gas::LEAK) cur.leak |= m; if (brush == gas::CLEAR) cur.clear |= m; pop[over] = 1; w.play(brush == gas::LEAK ? S_HISS : S_TICK, brush == gas::LEAK ? .30f : .25f, w.rn.f(.95f, 1.06f)); gas::Set q = gas::wrongNow(b, cur); if (q & ~bad) w.play(S_NO, .28f, 1.2f); bad = q;
    }
    void tick(World& w) override { for (float& p : pop) p = approach(p, 0, w.dt * 5); }
    void draw(World& w, float in, bool active, float lit) override {
        const float s = S; w.put(M_CUBE, mT(org.x + (b.w - 1) * .5f * s, org.y - .16f, org.z + (b.h - 1) * .5f * s) * mS(b.w * s + .5f, .15f, b.h * s + .5f), HEX(0x2b343a)); int lampN = 0;
        for (int i = 0; i < b.w * b.h; i++) {
            const int x = i % b.w, y = i / b.w; vec3 p = spot((float)x, (float)y); M34 T = mT(p.x, p.y, p.z) * mS(s); const u32 h = hash3(x, y, (int)pz->name.size() + b.w * 7 + b.h, 5); const bool isBad = bad >> i & 1; const int m = cur.at(i);
            w.put(M_QUAD, T, b.t[i] == gas::OPEN ? m == gas::CLEAR ? HEX(0x4b5357) : (x + y) & 1 ? HEX(0x6e7a7c) : HEX(0x667275) : HEX(0x59646a), KFLOOR);
            if (b.t[i] == gas::HOUSE) w.put(M_HOUSEA + h % 3, T * mT(0, 0, .03f) * mS(.96f, .52f, .92f), ~0u, 0, .15f + .7f * lit);
            else if (b.t[i] == gas::GAUGE) { const int n = gas::count(b.sees[i] & cur.leak); const bool full = n == b.num[i] && !(b.sees[i] & ~cur.leak & ~cur.clear); u32 c = isBad ? HEX(0xff5038) : full ? HEX(0x3f8a5a) : HEX(0x6cf09a); w.put(M_GAUGE, T, c, 0, isBad ? 1.2f : full ? .7f : 1.0f); if (in > .35f) w.number(p + V(0, .14f * s, 0), V(s, 0, 0), fmt("%d", b.num[i]), withA(isBad ? HEX(0xff8a70) : full ? HEX(0x74a888) : HEX(0xd6ffe2), smooth(.35f, .8f, in)), .60f); if (lampN < 10 && in > .5f && ((x + y) & 1)) { w.lamp(p + V(0, .5f, 0), 1.9f, V(.25f, 1, .5f) * .22f); lampN++; } }
            else if (m == gas::LEAK) { const float k = 1 + pop[i] * .35f, u = (float)w.time * .5f + h % 97; w.put(M_LEAK, T * mS(k), isBad ? HEX(0xff6a30) : HEX(0xc8f03a), 0, 1.3f + .3f * sinf((float)w.time * 5 + h % 7)); for (int j = 0; j < 3; j++) { float f = u + j / 3.f; f -= floorf(f); w.put(M_MARK, T * mT(.10f * sinf(u * 3 + j * 2), .10f + f * .55f, .06f * cosf(u * 2 + j)) * mRX(.45f) * mS(.45f + f * .65f), isBad ? HEX(0xff7a3a, .30f * (1 - f)) : HEX(0xb8e23a, .34f * (1 - f)), KPOOL, 1); } if (in > .3f) w.lamp(p + V(0, .5f, 0), 2.6f, isBad ? V(1, .3f, .1f) * .7f : V(.62f, .95f, .15f) * .7f); }
            else if (m == gas::CLEAR) w.put(M_MARK, T * mT(0, .008f, 0) * mS(.62f + pop[i] * .2f), HEX(0xdfe8e4, .75f), KCROSS, 1);
        }
        // what a gauge can see, when the mouse is on it: the rule, shown instead of told
        if (active && over >= 0) { vec3 p = spot((float)(over % b.w), (float)(over / b.w), .012f); w.put(M_MARK, mT(p.x, p.y, p.z) * mS(s * .96f), HEX(0xffffff, .28f), KTILE); if (b.t[over] == gas::GAUGE) for (int i = 0; i < b.w * b.h; i++) if (b.sees[over] >> i & 1) { vec3 q = spot((float)(i % b.w), (float)(i / b.w), .014f); w.put(M_MARK, mT(q.x, q.y, q.z) * mS(s * .96f), HEX(0x6cf09a, .55f), KTILE); } }
        const float cx = (b.w - 1) * .5f, cz = (b.h - 1) * .5f; if (in > .02f) for (int k = -1; k <= 1; k += 2) { vec3 p = spot(cx + k * b.w * .27f, cz - .3f, 2.6f); w.lamp(p, 11, V(.72f, .95f, .82f) * (1.15f * in)); }
    }
    gas::Set answer() { gas::Logic L; gas::Marks m; L.solve(b, m, 4); return m.leak; } void finish() override { cur.leak = answer(); cur.clear = b.open & ~cur.leak; hist.clear(); bad = 0; }
    std::string prove() override {
        gas::Logic L; gas::Marks m; if (!L.solve(b, m, 4)) return "needs a guess, or has no answer"; if (!gas::check(b, m.leak)) return "the reasoning came to a wrong answer"; if (L.answers(b, gas::Marks(), 2) != 1) return "has more than one answer"; std::string s; if (b.rules & gas::R_PAIRS) { gas::Board o = b; o.rules &= ~gas::R_PAIRS; if (L.answers(o, gas::Marks(), 2) < 2) return "never needs the rule about pairs"; } if (b.rules & gas::R_SIGHT) { gas::Board o = b; o.rules &= ~gas::R_SIGHT; o.index(); gas::Marks z; if (gas::check(o, m.leak)) return "the old way of counting works too"; }
        gas::Logic Q; gas::Marks z; Q.solve(b, z, 4); LOG("%-24s %d leaks, hardest reason %d, %d tiles had to be tried out", pz->name.c_str(), gas::count(m.leak), Q.hard, Q.deep); return "";
    }
    bool playThrough(World& w) override { gas::Set a = answer(); w.in->ld = w.in->rd = false; for (int i = 0; i < b.w * b.h; i++) if (b.open >> i & 1) { float x = (float)(i % b.w), y = (float)(i / b.w); bool l = a >> i & 1; frame(w, x, y, l, !l); frame(w, x, y, 0, 0); if (cur.at(i) != (l ? gas::LEAK : gas::CLEAR)) return false; } if (!solved() || bad) return false; std::string k = pack(); while (canUndo()) undo(); if (cur.leak | cur.clear) return false; unpack(k); bool ok = solved(); load(*pz); return ok; }
};
