// roomview.h - part of struct Game: the test room as you see and play it. Its rules are in room.h. Included inside the struct on purpose.
    // The two men are taller here, so that their hips, shoulders and helmets are where the rules say: 0.5, 1.0 and just under 1.5.
    RoomRules rr; RoomS rc, rp; bool rOpen = false, rMenu = false; int rFrom = ST_TITLE, rm = RM_N, rWho = 0; float rT = 1, rDur = .2f, rBad = 9, rHeld = 0; bool rNo = false; RoomInfo rInfo; std::vector<RoomS> rHist; std::vector<int> rQueue; float rWalk[2] = {}, rDuck[2] = {}, rHold[2] = {}, rWob = 0, rWobV = 0;
    static constexpr float TALL = 1.22f, LIE = .036f, CARRY = .055f, RUNG = .055f;   // his size; how high the ladder is above what it lies on, or above its height in his hands; his soles above it when he stands on it
    void enterRoom() { rFrom = st; rMenu = menu; st = ST_ROOM; menu = false; fade = 1; if (!rOpen) { rOpen = true; rr.start(rc); rp = rc; } rSettle(); rBad = 9; rHeld = 0; }   // it is as you left it
    void leaveRoom() { st = rFrom; menu = rMenu; fade = 1; rSettle(); }
    void rSettle() { rT = rDur; rNo = false; rQueue.clear(); rp = rc; rm = RM_N; puff.clear(); rWob = rWobV = 0; }
    void rUndo() { if (rHist.empty()) return; rc = rHist.back(); rHist.pop_back(); rSettle(); rBad = 9; play(S_CLICK, .25f, .8f); }
    bool rAct(int m) {
        if (m == RM_N) { rc.who ^= 1; rp = rc; rT = rDur; rNo = false; rBad = 9; play(S_CLICK, .35f, rc.who ? 1.25f : 1); return true; }
        RoomS o; const int w = rc.who; const bool ok = rr.step(rc, w, m, o, &rInfo); const float px = (rr.b.x(rc.p[w]) - rr.b.w * .5f) / rr.b.w; rp = rc; rm = m; rWho = w; rT = 0;
        if (!ok) { rNo = true; rDur = .17f; rBad = 0; if (rc.held == w && (rInfo.why == RW_WALL || rInfo.why == RW_BLOCK || rInfo.why == RW_MATE || rInfo.why == RW_RESTS)) { play(S_CLONK, .55f, .9f, px); rWobV += .9f; } else play(S_NO, .4f, 1, px); return false; }
        rNo = false; rBad = 9; rHist.push_back(rc); rc = o; const bool climb = rp.f[w] != rc.f[w], under = duckAt(rp, 0) != duckAt(rc, 0) || duckAt(rp, 1) != duckAt(rc, 1); const bool turn = m == RM_LEFT || m == RM_RIGHT, mine = rp.held == w;
        rDur = m < 2 ? (under ? .32f : climb ? .26f : .19f) : turn ? (mine ? .27f : .15f) : m == RM_LADDER ? .34f : .20f;
        if (m < 2) { play(rHist.size() & 1 ? S_STEP : S_STEP2, .28f, rn.f(.95f, 1.05f), px); if (mine) rWobV += rHist.size() & 1 ? .16f : -.12f; } else if (turn) play(mine ? S_SWING : S_STEP2, mine ? .40f : .16f, 1, px); else if (m == RM_LADDER) play(rc.held >= 0 ? S_UP : S_DOWN, .5f, 1, px); else play(S_HAND, .4f, m == RM_UP ? 1.12f : .92f, px);
        if (m == RM_LADDER && rc.held < 0) for (int j = 0; j < 12; j++) { const int i = rr.tile(rc, j % RL); if (rr.h[i] == rc.z) puff.push_back({ V(rr.b.x(i) + rn.f(-.4f, .4f), rc.z * .5f + .06f, rr.b.y(i) + rn.f(-.4f, .4f)), V(rn.f(-.4f, .4f), rn.f(.2f, .4f), rn.f(-.4f, .4f)), -rDur * .9f, rn.f(.2f, .4f) }); } return true;
    }
    float duckAt(const RoomS& s, int w) const { return rr.ducks(s, w) ? 1.f : 0.f; }
    static float yawOf(int d) { return PI / 2 - d * PI / 2; }
    // ---- where everything is right now
    struct RPose { vec3 p[2]; float yaw[2]; vec3 l; float ang, g; int on; };   // l: where the ladder is held, or its blue end if nobody holds it; g: how far that is from the blue end
    float feet(const RoomS& s, int w) const { return s.f[w] * .5f + (s.held != w && rr.on(s, s.p[w]) >= 0 && s.f[w] == s.z ? LIE + RUNG : 0); }
    vec3 footAt(const RoomS& s, int w) const { return V((float)rr.b.x(s.p[w]), feet(s, w), (float)rr.b.y(s.p[w])); }
    float ladY(const RoomS& s) const { return s.z * .5f + (s.held >= 0 ? CARRY : LIE); }
    RPose rNow() const {
        const float t = clampf(rT / rDur, 0, 1); const bool walk = rm < 2, turn = rm == RM_LEFT || rm == RM_RIGHT; const int w = rWho, dy = (int)rc.f[w] - (int)rp.f[w]; float go = ease(t), up = go; RPose o;
        if (walk) { const bool low = duckAt(rp, 0) != duckAt(rc, 0) || duckAt(rp, 1) != duckAt(rc, 1); go = low ? clampf((t - .30f) / .70f, 0, 1) : dy ? ease(clampf(dy > 0 ? (t - .15f) / .85f : t / .85f, 0, 1)) : t; up = dy > 0 ? smooth(0, .55f, t) : dy < 0 ? smooth(.45f, 1, t) : go; }   // up before he is over the edge, down only behind it: neither he nor the ladder goes through a corner
        if (rNo) go = up = 1;
        const int q0 = rr.quarter(rp), q1 = rr.quarter(rc); o.ang = q0 * PI / 2 + wrapAngle((q1 - q0) * PI / 2) * go; const int who = rc.held >= 0 ? rc.held : rp.held; o.on = who; const float y = lerpf(ladY(rp), ladY(rc), up);
        for (int k = 0; k < 2; k++) { const vec3 a = footAt(rp, k), b2 = footAt(rc, k); o.p[k] = V(lerpf(a.x, b2.x, go), lerpf(a.y, b2.y, up), lerpf(a.z, b2.z, go)); o.yaw[k] = yawOf(rp.d[k]) + wrapAngle(yawOf(rc.d[k]) - yawOf(rp.d[k])) * go; }
        if (who >= 0) { const int k = who; o.g = (float)rr.grip(rc, k); o.l = V(o.p[k].x, y, o.p[k].z); } else { const int i = rc.red ? rr.tile(rc, 0) : rr.tile(rc, RL - 1); o.g = 0; o.l = V((float)rr.b.x(i), y, (float)rr.b.y(i)); }
        if (who >= 0 && rr.rides(rc, 1 - who) && rr.rides(rp, 1 - who) && (turn || rm > RM_RIGHT)) { const int e = 1 - who; if (turn && rWho == who) { const float d = rr.grip(rc, e) - o.g; o.p[e].x = o.l.x + cosf(o.ang) * d; o.p[e].z = o.l.z + sinf(o.ang) * d; } o.p[e].y = y + RUNG; }
        if (rNo) { const float s = sinf(PI * t); if (walk) { const int d = rm == RM_FWD ? rc.d[w] : (rc.d[w] + 2) & 3; o.p[w].x += DX[d] * .07f * s; o.p[w].z += DY[d] * .07f * s; if (rc.held == w) { o.l.x += DX[d] * .07f * s; o.l.z += DY[d] * .07f * s; } } else if (turn) { const float a = (rm == RM_RIGHT ? .13f : -.13f) * s; o.yaw[w] -= a; if (rc.held == w) o.ang += a; } else if (rc.held == w) o.l.y += (rm == RM_UP ? .05f : -.02f) * s; }
        return o;
    }
    void roomControl(float dt) {
        auto add = [&](int c) { if (rQueue.size() < 2) rQueue.push_back(c); }; static const int K[8][2] = { { 'W', RM_FWD }, { 'S', RM_BACK }, { 'A', RM_LEFT }, { 'D', RM_RIGHT }, { VK_UP, RM_UP }, { VK_DOWN, RM_DOWN }, { VK_SPACE, RM_LADDER }, { VK_TAB, RM_N } }; for (const auto& k : K) if (in.hit[k[0]]) { add(k[1]); if (k[1] < 2) rHeld = 0; }
        if (in.hit['Z'] || in.hit[VK_BACK]) { rUndo(); undoT = -.35f; } else if (in.key['Z'] || in.key[VK_BACK]) { undoT += dt; while (undoT > .07f) { undoT -= .07f; rUndo(); } } if (in.hit['R']) { RoomS s; rr.start(s); if (!(s == rc)) { rHist.push_back(rc); rc = s; rSettle(); rBad = 9; play(S_CLICK, .35f, .6f); } }   // can be undone too
        const int d = in.key['W'] ? RM_FWD : in.key['S'] ? RM_BACK : -1; rHeld = d >= 0 ? rHeld + dt : 0; rT += dt; for (int guard = 0; guard < 4 && rT >= rDur; guard++) { const float spare = rT - rDur; int c = -1; if (!rQueue.empty()) { c = rQueue[0]; rQueue.erase(rQueue.begin()); } else if (d >= 0 && rHeld > .17f && !rNo) c = d; if (c < 0) { rT = rDur; break; } rAct(c); if (c != RM_N) rT = tmin(spare, rDur * .5f); }
    }
    void roomFrame(float dt, float W, float H) {
        if (in.hit[VK_ESCAPE]) { play(S_CLICK, .4f); leaveRoom(); } if (st == ST_ROOM) roomControl(dt); rBad += dt;
        { float left = dt; while (left > 0) { const float h = tmin(left, .004f); left -= h; rWobV += (-rWob * 260 - rWobV * 9) * h; rWob += rWobV * h; } }
        for (int w = 0; w < 2; w++) {
            const bool mv1 = rT < rDur && !rNo && w == rWho; float& ph = rWalk[w]; if (mv1 && rm < 2) ph += dt / rDur * PI * (rm == RM_FWD ? 1 : -1); else ph += (roundf(ph / PI) * PI - ph) * tmin(1.0f, dt * 14);
            // he is down before he gets to it and comes up behind it. Under one above his head he only nods
            const bool pass = rT < rDur * .85f && !rNo && rc.held != w; float low = duckAt(rc, w); if (pass && rp.p[w] != rc.p[w]) { low = tmax(low, rr.above(rp, w) == 2 ? 1.f : 0.f); if (rr.above(rp, w) == 3 || rr.above(rc, w) == 3) low = tmax(low, .22f); } if (pass) low = tmax(low, duckAt(rp, w)); rDuck[w] += (low - rDuck[w]) * (1 - expf(-dt * 30));
            float hold = rc.held == w ? 1.f : 0.f; if (rm == RM_LADDER && rT < rDur && !rNo && (rc.held == w || rp.held == w)) hold = rc.held == w ? smooth(.0f, .35f, rT / rDur) : smooth(1.f, .55f, rT / rDur); rHold[w] = hold;
        }
        for (size_t i = 0; i < puff.size();) { Puff& p = puff[i]; p.t += dt; if (p.t > 0) p.p = p.p + p.v * dt; if (p.t > .5f) { puff[i] = puff.back(); puff.pop_back(); } else i++; }
        const Board keep = b; b = rr.b; camera(dt, W, H); town(); b = keep; roomDraw(); if (st == ST_ROOM) roomUi();
    }
    // ---- the two men, the same way as man() in draw.h but as tall as this room needs them and with hands that follow the ladder from the hip to above the head
    void roomMan(int w, vec3 at, float yaw, float ladderY) {
        const u32 OWN = suit(w); const float HIP = .513f, ph = rWalk[w], s1 = sinf(ph), go1 = tmin(1.0f, fabsf(s1) * 1.4f), hold = rHold[w], reach = (ladderY - at.y) / TALL, high = hold * smooth(.95f, 1.2f, reach), low = hold * smooth(.70f, .45f, reach), dip = rDuck[w] * .385f, br = .006f * sinf((float)time * 2.1f + w * 1.7f);
        const M34 root = mT(at.x, at.y, at.z) * mRY(yaw) * mS(TALL), B = mT(0, HIP - dip - .042f * fabsf(s1), 0) * mRX(.07f * (1 - hold) * fabsf(s1)); auto put = [&](int m, const M34& l, u32 c = ~0u) { fi.put(m, root * l, c); };
        put(M_BODY, B * mS(1, 1 + br, 1), OWN); const float gaze = .28f * sinf((float)time * .7f + w * 2) * smooth(1.5f, 3.5f, (float)fmod(time + w * 4, 9)) * (1 - hold); put(M_HEAD, B * mT(0, .392f, 0) * mRY(gaze) * mRX(-.12f * high), OWN);
        for (int k = 0; k < 2; k++) { const float x = k ? 1.f : -1.f, sw = s1 * x * .46f, lo = acosf(clampf(1 - dip / .448f, -1, 1)), th = sw + lo, kn = tmax(0.0f, sinf(ph + (k ? 0 : PI) + 1.9f)) * .9f * go1 + lo * 2.18f; const M34 t = B * mT(x * .076f, 0, 0) * mRZ(x * .035f) * mRX(-th), c = t * mT(0, -.2464f, 0) * mRX(kn), an = c * mT(0, -.2016f, 0); put(M_THIGH, t, OWN); put(M_SHIN, c); put(M_FOOT, mT(an.t.x, an.t.y, an.t.z) * mRY(x * .10f) * mRX((kn - th) * .45f * go1)); }
        for (int k = 0; k < 2; k++) {
            const float x = k ? 1.f : -1.f; const vec3 S = mpt(B, V(x * .193f, .302f + .03f * high, -.004f)), up = V(x * .24f / TALL, reach - .045f + .105f * low, .02f + .10f * smooth(.55f, .8f, reach) * (1 - high)), dn = V(x * .275f, .525f - dip, .05f - s1 * x * .15f); vec3 h = mixv(dn, up, hold), d = h - S; float l = len(d); const float s2 = tmax(1.0f, l / .328f), a1 = .17f * s2, a2 = .16f * s2; if (l < .06f) { l = .06f; d = d * (l / tmax(len(d), 1e-4f)); h = S + d; }
            const vec3 u = d * (1 / l), pole = V(x * .8f, -.6f, -.3f); const float q = (a1 * a1 - a2 * a2 + l * l) / (2 * l), e = sqrtf(tmax(0.0f, a1 * a1 - q * q)); const vec3 E = S + u * q + norm(pole - u * dot(pole, u)) * e, fz = V(0, 0, 1); put(M_ARMU, along(S, E, fz) * mS(1, s2, 1), OWN); put(M_ARMF, along(E, h, fz) * mS(1, s2, 1)); M34 Hn = mT(h.x, h.y, h.z) * mRX(PI * (1 - hold * (1 - low))); if (!k) Hn = Hn * mS(-1, 1, 1); put(M_HAND, Hn, OWN);
        }
    }
    static u32 rColor(int h) { static const u32 C[4] = { 0, 0x4fe08a, 0xffb52e, 0xff4fae }; return HEX(C[h]); }   // 0.5, 1.0, 1.5
    void roomMark(int i, int kind, u32 c, float a, float s = 1) { if (rr.wall(i)) { if (rr.b.y(i) == 0) { fi.put(M_MARK, mT((float)rr.b.x(i), .60f, .57f) * mRX(PI / 2) * mS(s, 1, s), withA(c, a), kind); return; } } fi.put(M_MARK, mT((float)rr.b.x(i), rr.wall(i) ? 1.12f : rr.h[i] * .5f + .02f, (float)rr.b.y(i)) * mS(s, 1, s), withA(c, a), kind); }
    void roomDraw() {
        const RPose o = rNow(); for (int i = 0; i < rr.b.w * rr.b.h; i++) if (const int h = rr.h[i]) { const float x = (float)rr.b.x(i), z = (float)rr.b.y(i); fi.put(M_WALL, mT(x, 0, z) * mS(1, h * .5f, 1), rColor(h)); for (int k = 0; k < h; k++) fi.put(M_MARK, mT(x + (k - (h - 1) * .5f) * .24f, h * .5f + .012f, z) * mS(1.3f, 1, 1.3f), HEX(0x10253c), KDOT); }   // as many dots as halves
        fi.put(M_LADDER + RL - 1, mT(o.l.x, o.l.y, o.l.z) * mRY(-o.ang) * mRZ(o.on >= 0 ? rWob : 0) * mT(-o.g, 0, 0), HEX(0xf6cd51)); for (int w = 0; w < 2; w++) roomMan(w, o.p[w], o.yaw[w], o.l.y);
        if (st == ST_ROOM) { const vec3 a = o.p[rc.who]; fi.put(M_MARK, mT(a.x, a.y + .016f, a.z) * mS(3.8f + .25f * sinf((float)time * 3.4f)), withA(suit(rc.who), .60f), KDOT); }
        if (rBad < .9f) { const float al = smooth(.9f, .45f, rBad); if (rm == RM_LEFT || rm == RM_RIGHT) for (int i : rInfo.sweep) if (i >= 0 && std::find(rInfo.bad.begin(), rInfo.bad.end(), i) == rInfo.bad.end()) roomMark(i, KSQUARE, HEX(0xffffff), .30f * al); for (int i : rInfo.bad) { roomMark(i, KSQUARE, HEX(0xf02c14), .75f * al, .98f); roomMark(i, KCROSS, HEX(0xffffff), al, .8f); } }
        for (const Puff& u : puff) if (u.t > 0) fi.put(M_MARK, mT(u.p.x, u.p.y + .05f, u.p.z) * mRX(PI * .15f) * mS(u.s * (1 + u.t * 1.6f)), withA(HEX(0xd8bf98), .5f * (1 - u.t / .5f)), KPUFF);
    }
    void roomUi() {
        const float W = fi.W; const int w = rc.who; const char* now1 = rr.stuck(rc, w) ? "Stuck inside the ladder" : rr.rides(rc, w) && rc.z ? "Standing on the ladder" : rc.held == w ? "Holding the ladder" : "Free hands"; ui.panel(16, 14, tmax(214.0f, ui.width(now1, 14, 2) + 32), 60); ui.text(32, 27, "Test room", 21, INK, 0, 1); ui.text(32, 51, now1, 14, rr.stuck(rc, w) ? AMB : DIMC, 0, 2);
        // how high the ladder is, in the colors of the blocks it passes over
        static const char* const N[4] = { "on the ground", "0.5  hip", "1.0  shoulder", "1.5  above the head" }; const bool held = rc.held >= 0; ui.panel(W - 206, 14, 190, 122); ui.text(W - 192, 24, held ? "Ladder held at" : "Ladder lies at", 14, DIMC, 0, 2); const int lit = held ? rc.k : tmin(3, (int)rc.z); for (int k = 3; k >= 0; k--) { const float y = 45 + (3 - k) * 21.0f; if (k == lit) ui.rr(W - 198, y - 3, 174, 20, 4, HEX(0xffffff, .14f)); ui.rect(W - 192, y + 2, 10, 10, k ? rColor(k) : HEX(0xb8ad98)); ui.text(W - 174, y, N[k], 14, k == lit ? INK : DIMC, 0, k == lit ? 1 : 2); }
        if (rBad < 2.4f && rInfo.why) { const char* t = ROOM_WHY[rInfo.why]; const float tw = ui.width(t, 17, 1); ui.panel(W / 2 - tw / 2 - 18, 624, tw + 36, 36); ui.text(W / 2, 634, t, 17, AMB, 1, 1); }
        { struct K { const char *k, *w; }; static const K KS[11] = { { "W", "" }, { "S", "walk" }, { "A", "" }, { "D", "turn" }, { "Space", "pick up, put down" }, { "Up", "" }, { "Down", "ladder height" }, { "Tab", "the other one" }, { "Z", "undo" }, { "R", "restart" }, { "Esc", "leave" } }; const float y = 676; for (int pass = 0; pass < 2; pass++) { float x = 26; for (const K& k : KS) { if (pass) ui.cap(x, y, k.k, false); x += ui.capW(k.k) + 7; if (*k.w) { if (pass) ui.text(x, y + 7.2f, k.w, 14, INK, 0, 2); x += ui.width(k.w, 14, 2) + 13; } } if (!pass) ui.panel(16, y - 8, x - 16, 40); } }
        { const RPose o = rNow(); const vec3 q = o.p[1 - w]; float x, y; if (project(V(q.x, q.y + 1.75f, q.z), x, y)) { const float cw = ui.capW("Tab"); ui.cap(clampf(x, 30, W - 30) - cw / 2, clampf(y - 14, 84, 640), "Tab"); } }
    }
