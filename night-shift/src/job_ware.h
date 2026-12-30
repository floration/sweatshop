// job_ware.h - the warehouse: walking, pushing, sliding, beams. The rules are in ware_sim.h; here a step that is already decided is shown.
#pragma once
#include "job.h"
#include "ware_sim.h"

struct WareJob : Job {
    ware::Board b; ware::State start, cur, prev; std::vector<ware::State> hist; std::string mv; ware::Trace tr; std::vector<int> queue; float t = 9, dur = 0, bump = 9, held = 0, undoT = 0, yaw = 0, phase = 0, lean = 0, glide = 0; int dir = 1, steps = 0, grab = -1, grabAt = -1; float doorH[ware::MAXT] = {}, onMark[ware::MAXC] = {}; bool eyeOn[ware::MAXB] = {};
    static constexpr float T0 = .145f, T1 = .068f;
    bool load(const Puzzle& p) override { pz = &p; if (!ware::parse(p.map, p.beams, b, start)) return false; cur = prev = start; hist.clear(); mv.clear(); queue.clear(); tr = ware::Trace(); t = 9; dur = 0; for (int i = 0; i < b.w * b.h; i++) doorH[i] = ware::shut(b, cur, i) ? 1.f : 0.f; return true; }
    void extent(float& w, float& d) const override { w = (float)b.w; d = (float)b.h; }
    void place(vec3 c) override { size = 1; org = c - V((b.w - 1) * .5f, 0, (b.h - 1) * .5f); }
    // ---- where everything is right now, in ticks of the step being shown
    float clock() const { return t < T0 ? t / T0 : 1 + (t - T0) / T1; }
    vec3 along(const std::vector<uint8_t>& p, float u) const { u = clampf(u, 0, (float)p.size() - 1); int i = tmin((int)u, (int)p.size() - 1), j = tmin(i + 1, (int)p.size() - 1); float f = u - i; return V(lerpf((float)b.x(p[i]), (float)b.x(p[j]), f), 0, lerpf((float)b.y(p[i]), (float)b.y(p[j]), f)); }
    bool busy() const { return t < dur; } bool settled() const override { return !busy() && queue.empty(); }
    vec3 manAt() const { if (busy()) return along(tr.me, clock()); return V((float)b.x(cur.p), 0, (float)b.y(cur.p)); }
    vec3 crateAt(int k) const { if (busy() && tr.crate == k) return along(tr.it, clock()); return V((float)b.x(cur.c[k]), 0, (float)b.y(cur.c[k])); }
    ware::State shown() const { ware::State s = busy() ? prev : cur; if (busy()) { size_t i = (size_t)(clock() + .5f); s.p = tr.me[tmin(i, tr.me.size() - 1)]; if (tr.crate >= 0) s.c[tr.crate] = tr.it[tmin(i, tr.it.size() - 1)]; } return s; }
    // ---- moves
    bool act(int d, World* w) {
        dir = d; ware::State o; ware::Trace q; if (!ware::step(b, cur, d, o, 0, &q)) { bump = 0; if (w) w->play(q.why == 2 ? S_THUD : S_NO, .35f, q.why == 3 ? .8f : 1); return false; }
        hist.push_back(cur); mv += "RDLU"[d]; prev = cur; cur = o; tr = q; t = 0; int n = (int)tmax(tr.me.size(), tr.it.size()) - 1; dur = T0 + (n - 1) * T1; steps++; if (w) { w->play(steps & 1 ? S_STEP : S_STEP2, .22f, w->rn.f(.95f, 1.05f)); if (tr.crate >= 0) w->play(S_CRATE, .42f, w->rn.f(.92f, 1.08f)); if (n > 1) w->play(S_SLIDE, .30f, w->rn.f(.95f, 1.05f)); } return true;
    }
    void undo() override { if (hist.empty()) return; cur = prev = hist.back(); hist.pop_back(); mv.pop_back(); t = dur; queue.clear(); grab = -1; } bool canUndo() const override { return !hist.empty(); }
    void restart() override { if (!hist.empty() && ware::key(cur) == ware::key(start)) return; if (hist.empty()) return; hist.push_back(cur); mv += 'x'; cur = prev = start; t = dur; queue.clear(); grab = -1; }
    bool solved() const override { return ware::solved(b, cur); }
    std::string pack() const override { return mv; }
    void unpack(const std::string& s) override { cur = prev = start; hist.clear(); mv.clear(); for (char c : s) { if (c == 'x') { hist.push_back(cur); mv += c; cur = start; continue; } const char* p = strchr("RDLU", c); ware::State o; if (!p || !c || !ware::step(b, cur, (int)(p - "RDLU"), o)) break; hist.push_back(cur); mv += c; cur = o; } prev = cur; t = dur; }
    void input(World& w) override {
        Input& in = *w.in; static const int K[4][2] = { { 'D', VK_RIGHT }, { 'S', VK_DOWN }, { 'A', VK_LEFT }, { 'W', VK_UP } }; int d = -1; for (int k = 0; k < 4; k++) { if (in.hit[K[k][0]] || in.hit[K[k][1]]) { if (queue.size() > 2) queue.clear(); queue.push_back(k); held = 0; } if (in.key[K[k][0]] || in.key[K[k][1]]) d = k; }
        held = d >= 0 ? held + w.dt : 0; if (d >= 0 && held > .19f && !busy() && queue.empty() && bump > .3f) queue.push_back(d);
        // the mouse: a click on the floor walks there, a click on a crate next to him pushes it, dragging a crate walks behind it and pushes
        float x, y; mouseAt(w, x, y); int tx = (int)floorf(x + .5f), ty = (int)floorf(y + .5f), at = tx < 0 || ty < 0 || tx >= b.w || ty >= b.h ? -1 : ty * b.w + tx; if (!in.ld) grab = -1;
        if (in.lh && w.pointing && at >= 0 && !busy()) { queue.clear(); int c = cur.at(at); if (c >= 0) { grab = c; grabAt = at; for (int k = 0; k < 4; k++) if (b.next(cur.p, k) == at) queue.push_back(k); } else { std::vector<int> p; if (b.t[at] != ware::WALL && ware::walkTo(b, cur, at, p)) queue = p; else if (at != cur.p) { bump = .2f; w.play(S_NO, .25f); } } }
        else if (grab >= 0 && in.ld && !busy() && queue.empty() && at >= 0) { int c = cur.c[grab]; float dx = x - b.x(c), dy = y - b.y(c); if (c != grabAt && tmax(fabsf(dx), fabsf(dy)) > 2.2f) grab = -1; else if (tmax(fabsf(dx), fabsf(dy)) > .62f) { int k = fabsf(dx) > fabsf(dy) ? dx > 0 ? 0 : 2 : dy > 0 ? 1 : 3, back = b.next(c, (k + 2) & 3); std::vector<int> p; if (back >= 0 && b.t[back] != ware::WALL && ware::walkTo(b, cur, back, p)) { queue = p; queue.push_back(k); grabAt = c; } else grab = -1; } }
    }
    void tick(World& w) override {
        bump += w.dt; t += w.dt; for (int g = 0; g < 4 && t >= dur && !queue.empty(); g++) { float spare = dur > 0 ? tmin(t - dur, .05f) : 0; int d = queue[0]; queue.erase(queue.begin()); if (!act(d, &w)) { queue.clear(); grab = -1; break; } t = spare; }
        const ware::State s = shown(); for (int i = 0; i < b.w * b.h; i++) if (b.t[i] == ware::DOOR) { float want = ware::shut(b, s, i) ? 1.f : 0.f; if (want != doorH[i] && (doorH[i] == 0 || doorH[i] == 1)) w.play(S_DOOR, .40f, want > .5f ? .85f : 1.1f); doorH[i] = approach(doorH[i], want, w.dt * 11); }
        for (int k = 0; k < cur.n; k++) { bool on = b.mark[cur.c[k]] && !busy(); if (on && onMark[k] < .01f && t < dur + .1f && !hist.empty()) w.play(S_SET, .35f); onMark[k] = approach(onMark[k], on ? 1.f : 0.f, w.dt * 6); }
        bool push = busy() && tr.crate >= 0 && clock() < 1.15f, slide = busy() && clock() > 1; lean = approach(lean, push || (tr.crate >= 0 && !queue.empty() && t < dur + .02f) ? 1.f : 0.f, w.dt * 9); glide = approach(glide, slide ? 1.f : 0.f, w.dt * 9); if (busy() && !slide) phase += w.dt / T0 * PI; else phase += (roundf(phase / PI) * PI - phase) * tmin(1.0f, w.dt * 14); float want = PI / 2 - dir * PI / 2; yaw += wrapAngle(want - yaw) * (1 - expf(-w.dt * 22));
    }
    // ---- pictures
    static M34 bone(vec3 a, vec3 e, vec3 z) { M34 m; m.y = norm(e - a); m.x = norm(cross(m.y, z)); m.z = cross(m.x, m.y); m.t = a; return m; }
    void man(World& w) const {
        const u32 COAT = HEX(0x5f8a92); vec3 p = org + manAt(); const float HIP = .452f, L1 = .17f, L2 = .146f; float s1 = sinf(phase), go = busy() && glide < .5f ? 1.f : fabsf(s1), bmp = bump < .16f ? sinf(PI * bump / .16f) * .06f : 0, br = .004f * sinf((float)w.time * 2.0f), crouch = glide * .050f + lean * .030f; vec3 f = V(sinf(yaw), 0, cosf(yaw)); p = p + f * (lean * .225f + bmp);
        M34 root = mT(p.x, p.y, p.z) * mRY(yaw), B = root * mT(0, HIP - crouch - .022f * fabsf(s1) * go, 0) * mRX(.30f * lean + .07f * go * (1 - lean) + glide * .10f); w.put(M_BODY, B * mS(1, 1 + br, 1), COAT); w.put(M_HEAD, B * mT(0, .372f, .004f) * mRY(.25f * sinf((float)w.time * .6f) * (1 - go) * (1 - lean)) * mRX(-.22f * lean));
        for (int k = 0; k < 2; k++) {
            float x = k ? 1.f : -1.f, low = acosf(clampf(1 - crouch / .40f, -1, 1)), sw = s1 * x * .55f * go, spread = glide * x * .30f, th = sw + low + spread, kn = tmax(0.0f, sinf(phase + (k ? 0 : PI) + 1.9f)) * .9f * go + low * 2.4f + fabsf(spread) * .3f; M34 h = root * mT(x * .062f, HIP - crouch - .022f * fabsf(s1) * go, 0) * mRZ(x * .05f * (1 + glide)) * mRX(-th), s = h * mT(0, -.235f, 0) * mRX(kn), an = s * mT(0, -.165f, 0); w.put(M_THIGH, h); w.put(M_SHIN, s); w.put(M_FOOT, mT(an.t.x, tmax(an.t.y, p.y + .058f), an.t.z) * mRY(yaw + x * .12f) * mRX((kn - th) * .45f * go));
            vec3 S = mpt(B, V(x * .162f, .315f, 0)), hang = mpt(root, V(x * (.205f + glide * .16f), .50f - crouch + glide * .17f, .05f - s1 * x * .13f * go + glide * .03f)), press = mpt(root, V(x * .135f, .575f, .355f)), H = mixv(hang, press, lean), d = H - S; float l = len(d); if (l > (L1 + L2) * .995f) { H = S + d * ((L1 + L2) * .995f / l); d = H - S; l = len(d); }
            vec3 u = d * (1 / l), pole = mdir(root, V(x * .7f, -.5f, -.5f)); float q = (L1 * L1 - L2 * L2 + l * l) / (2 * l), e = sqrtf(tmax(0.0f, L1 * L1 - q * q)); vec3 E = S + u * q + norm(pole - u * dot(pole, u)) * e; w.put(M_ARMU, bone(S, E, root.z), COAT); w.put(M_ARMF, bone(E, H, root.z), COAT);
            // a hand hangs with its palm toward the leg and the thumb forward, or lies flat on the crate with the fingers up. x < 0 is his right
            M34 hd; vec3 fd = norm(mixv(norm(H - E), mdir(root, V(0, 1, 0)), lean)), pd = mixv(mdir(root, V(-x, 0, 0)), mdir(root, V(0, 0, 1)), lean); hd.y = fd; hd.z = norm(pd - fd * dot(pd, fd)); hd.x = cross(hd.y, hd.z); hd.t = H; if (k) hd.x = -hd.x; w.put(M_HAND, hd);
        }
    }
    void draw(World& w, float in, bool active, float lit) override {
        if (in < .02f && !active) return; (void)lit; auto wallAt = [&](int x, int y) { return x < 0 || y < 0 || x >= b.w || y >= b.h || b.t[y * b.w + x] == ware::WALL; }; vec3 ic = { 0, 0, 0 }; int icn = 0; auto P = [&](vec3 q, float h = 0) { return mT(org.x + q.x, org.y + h, org.z + q.z); };
        for (int i = 0; i < b.w * b.h; i++) { int x = b.x(i), y = b.y(i); M34 T = P(V((float)x, 0, (float)y)); if (b.t[i] == ware::WALL) { bool any = false; for (int a = -1; a <= 1; a++) for (int c = -1; c <= 1; c++) if (!wallAt(x + a, y + c)) any = true; if (any) w.put(M_WALL, T * mS(1, y == b.h - 1 ? .34f : .62f, 1), HEX(0x3f4d57)); continue; } if (b.ice[i]) { w.put(M_QUAD, T, HEX(0x84b4cc), KICE); ic = ic + V((float)x, 0, (float)y); icn++; } else w.put(M_QUAD, T, (x + y) & 1 ? HEX(0x6e6a64) : HEX(0x64605b), KFLOOR);
            if (b.mark[i]) { int c = cur.at(i); float on = c >= 0 ? onMark[c] : 0; w.put(M_MARK, P(V((float)x, 0, (float)y), .006f) * mS(1.10f), HEX(0xffb23c, .95f), KCORNERS, 1.0f + 1.2f * on); w.put(M_MARK, P(V((float)x, 0, (float)y), .005f) * mS(1.7f), HEX(0xff9a30, .28f + .30f * on), KPOOL, 1); }
            if (b.t[i] == ware::DOOR) { bool side = !wallAt(x - 1, y) || !wallAt(x + 1, y); M34 R = T * mRY(side ? PI / 2 : 0); bool sh = doorH[i] > .5f; w.put(M_DOORPOST, R); w.put(M_DOORSLAB, R * mT(0, -.745f * (1 - doorH[i]), 0), sh ? HEX(0xff4030) : HEX(0x86d8a0)); if (doorH[i] > .5f) w.lamp(org + V((float)x, .9f, (float)y), 2.2f, V(.9f, .12f, .06f) * .6f); } }
        const ware::State now = shown(); for (int k = 0; k < b.nb; k++) {   // each beam runs until something stands in it
            const ware::Beam& e = b.beam[k]; vec3 a = V((float)b.x(e.from), 0, (float)b.y(e.from)), d = V((float)ware::DX[e.dir], 0, (float)ware::DY[e.dir]); float far1 = e.n + .52f, end = far1; auto cut = [&](vec3 q, float half) { vec3 v = q - a; float u = dot(v, d), s = fabsf(v.x * d.z - v.z * d.x); if (s < half && u > .4f && u < far1) end = tmin(end, u - half * .9f); }; for (int c = 0; c < cur.n; c++) cut(crateAt(c), .44f); cut(manAt(), .24f); end = tmax(end, .55f);
            bool hit = end >= far1; if (active && hit != eyeOn[k]) { w.play(S_BEAM, .22f, hit ? .8f : 1.25f); } eyeOn[k] = hit; float ry = PI / 2 - e.dir * PI / 2; w.put(M_LASER, P(a) * mRY(ry), HEX(0xff3a2a)); w.put(M_EYE, P(a + d * (e.n + 1.f)) * mRY(ry + PI), hit ? HEX(0xff3a2a) : HEX(0x86d8a0));
            vec3 mid = a + d * ((end + .55f) * .5f); float l = end - .55f; w.put(M_GLOWBOX, P(mid, .38f) * mRY(ry) * mS(.028f, .028f, l), HEX(0xff5238), 0, 1.5f); w.put(M_MARK, P(mid, .012f) * mRY(ry) * mS(.55f, 1, l + .3f), HEX(0xff2a18, .5f), KPOOL, 1); for (float u = 1; u < end; u += 2) w.lamp(org + a + d * u + V(0, .45f, 0), 1.7f, V(1, .10f, .05f) * .55f); if (!hit) w.put(M_MARK, P(a + d * end, .38f) * mRY(ry) * mRX(PI / 2) * mS(.5f), HEX(0xff6a48, .9f), KPOOL, 1.6f);
        } (void)now;
        for (int k = 0; k < cur.n; k++) w.put(M_CRATE, P(crateAt(k)), cmix(HEX(0xb88a58), HEX(0xffcf82), onMark[k] * .6f)); man(w);
        // work lamps hang over the floor, a cold one over the ice
        const float cx = (b.w - 1) * .5f, cz = (b.h - 1) * .5f; for (int s = -1; s <= 1; s += 2) w.lamp(org + V(cx + s * b.w * .27f, 3.4f, cz - .4f), 9.5f, V(1, .70f, .38f) * (1.55f * in)); if (icn) w.lamp(org + ic * (1.0f / icn) + V(0, 2.2f, 0), 5.5f, V(.40f, .72f, 1) * (.42f * in)); vec3 m = manAt(); w.lamp(org + m + V(0, 1.9f, .5f), 2.6f, V(1, .80f, .55f) * (.45f * in));
        if (active && w.pointing && !busy()) { float x, y; mouseAt(w, x, y); int tx = (int)floorf(x + .5f), ty = (int)floorf(y + .5f); if (tx >= 0 && ty >= 0 && tx < b.w && ty < b.h && b.t[ty * b.w + tx] != ware::WALL) w.put(M_MARK, P(V((float)tx, 0, (float)ty), cur.at(ty * b.w + tx) >= 0 ? .83f : .010f) * mS(.96f), HEX(0xffffff, .20f), KTILE, 1); }
    }
    // ---- proofs
    void finish() override { ware::Solver S; int e = S.run(b, start, 0, 3000000); std::string p = ware::pathText(S.path(e)); unpack(p); }
    std::string prove() override {
        ware::Solver S; int e = S.run(b, start, 0, 3000000); if (e < 0) return "can't be solved"; std::vector<int> p = S.path(e); if (p.empty()) return "is solved from the start"; int push = 0; ware::State s = start, o; for (int m : p) { ware::Trace r; ware::step(b, s, m, o, 0, &r); push += r.crate >= 0; s = o; } std::string need, bad; static const char* const N[12] = { "off", "away", "cratestop", "brake", "follow", "wedge", "doorstop", "crateblock", "bodyblock", "moving", "ice", "walkice" };
        for (int f = 0; f < 12; f++) { ware::Solver T; bool can = T.run(b, start, 1 << f, 3000000) >= 0; if (T.full) return "is too big to prove"; if (!can) need += std::string(need.empty() ? "" : " ") + N[f]; for (const std::string& q : pz->needs) if (q == N[f] && can) bad += " " + q; } bool ice = false; for (int i = 0; i < b.w * b.h; i++) ice |= b.ice[i] && b.t[i] == ware::FLOOR; if (ice != pz->rule("ice") || (b.nb > 0) != pz->rule("beams")) return "its rules don't match its board"; LOG("%-24s %2d steps %2d pushes %-34s impossible without: %s", pz->name.c_str(), (int)p.size(), push, ware::pathText(p).c_str(), need.c_str()); if (!bad.empty()) return "can be done without:" + bad; return "";
    }
    bool playThrough(World& w) override {   // walking by clicks on the floor, pushing by clicks on the crate
        ware::Solver S; int e = S.run(b, start, 0, 3000000); std::vector<int> p = S.path(e); auto idle = [&]() { for (int i = 0; i < 90 && (busy() || !queue.empty() || i < 2); i++) frame(w, -5, -5, 0); }; w.in->ld = false; ware::State s = start, o;
        for (int m : p) { ware::Trace r; ware::step(b, s, m, o, 0, &r); if (r.crate >= 0) { int at = r.it[0]; frame(w, (float)b.x(at), (float)b.y(at), 1); frame(w, (float)b.x(at), (float)b.y(at), 0); } else { w.in->hit["DSAW"[m]] = true; frame(w, -5, -5, 0); } idle(); s = o; if (ware::key(cur) != ware::key(s)) return false; }
        if (!solved()) return false; std::string k = pack(); restart(); if (solved()) return false; undo(); if (!solved() || pack() != k) return false; while (canUndo()) undo(); if (ware::key(cur) != ware::key(start)) return false; unpack(k); bool ok = solved(); load(*pz); return ok;
    }
};
