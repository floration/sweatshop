// room_play.h - the rules of Room: walking, shooting, what the furniture does about it, and a patient player for the self test.
#pragma once
#include "room_level.h"

enum { RE_NAIL, RE_STAPLE, RE_SWING, RE_EMPTY, RE_HIT, RE_WAKE, RE_PAIN, RE_DEATH, RE_OUCH, RE_DEAD, RE_ITEM, RE_BULB, RE_HANGER, RE_BREAK, RE_BITE, RE_CHARGE, RE_BOOM, RE_DOOR, RE_LOCKED, RE_SECRET, RE_BURN, RE_NOTHING, RE_EXIT, RE_LAND, RE_ALL };
struct RmEvent { int what; float a; int i; };                // a: how loud or how near, i: which one

struct RmKind { const char* name; int hp; float r, size, speed, sight; int lowBite, highBite; float pause; };
static const RmKind RM_KIND[RM_KINDS] = {
    { "a chair", 22, .36f, 1.45f, 2.7f, 11, 3, 9, .9f }, { "a floor lamp", 36, .34f, 2.05f, 1.5f, 15, 6, 11, 2.1f }, { "the sofa", 130, .80f, 2.15f, 1.9f, 12, 9, 18, 1.4f }, { "the wardrobe", 420, .74f, 2.75f, 1.35f, 14, 7, 12, 1.7f } };
struct RmMob { int kind; float x, y, z, yaw; int hp; enum St { ASLEEP, CHASE, WIND, CHARGE, PAIN, DEAD } st; float t, wait, step, vx, vy; bool hurt; };
struct RmShot { float x, y, z, vx, vy, vz; bool hanger; float t; };
struct RmBit { float x, y, z, vx, vy, vz, t, size; u32 c; };   // splinters, stuffing, sparks
struct RmThing { int what; float x, y, z, t; };
struct RmKeg { float x, y, z; int hp; float t; };            // t: how long ago it went off
struct RmBoom { float x, y, z, t; };

struct RoomGame {
    static constexpr float DT = 1 / 120.f, BODY = .32f, EYE = 1.45f;
    enum { PLAY, DEAD, AWAY }; int st = PLAY; const int skill;
    RoomLevel* L; Rng g;
    std::vector<RmMob> mobs; std::vector<RmShot> shots; std::vector<RmBit> bits; std::vector<RmThing> things; std::vector<RmKeg> kegs; std::vector<RmBoom> booms; std::vector<RmEvent> ev;
    // the player
    static constexpr float GRACE = 2.5f;                     // seconds at the start in which nothing wakes up by itself
    float x = RoomLevel::START_X,y = RoomLevel::START_Y, z = 0, vx = 0, vy = 0, vz = 0, yaw = .72f, turn = 0, bob = 0, pace = 0, sink = 0;
    int hp = 100, nails = 50, staples = 0, gun = 0; bool stapler = false, key = false, god = false; float cool = 0, kick = 0, flash = 0, red = 0, gold = 0, burn = 0, ouch = 0, grin = 0;
    // what the keys say
    int ahead = 0, side = 0, steer = 0; bool run_ = false, fire = false, use = false;
    float clock = 0, spun = 0, think = 0, door = 0, secret = 0; bool opening = false, secretOpen = false;
    int kills = 0, total = 0, got = 0, items = 0; str killer; std::vector<int> way[2];   // way: how far it is to the player from every cell, for thin and for fat furniture

    RoomGame(RoomLevel* l, u64 seed, int s) : skill(s), L(l), g(seed) {
        L->open(L->door, 0); L->open(L->secret, 0);
        for (auto& w : RM_WHO) if (w.skill <= s) { RmMob m = {}; m.kind = w.what; m.x = w.x; m.y = w.y; m.z = L->floorAt(w.x, w.y, 1.3f); m.yaw = w.deg * PI_ / 180; m.hp = RM_KIND[w.what].hp; m.st = RmMob::ASLEEP; m.step = g.r(0, 1); mobs.push_back(m); }
        for (auto& w : RM_WHAT) things.push_back({ w.what, w.x, w.y, L->floorAt(w.x, w.y, 1.3f), g.r(0, 5) });
        for (auto& k : RM_KEGS) kegs.push_back({ k.x, k.y, 0, 18, -1 }); total = (int)mobs.size(); items = (int)things.size();
    }
    void tell(int e, float a = 1, int i = 0) { if (ev.size() < 80 || e == RE_EXIT) ev.push_back({ e, a, i }); }
    float near_(float a, float b) const { return sat(1.15f - hypotf(a - x, b - y) / 20); }
    float hard() const { return skill == 0 ? .6f : skill == 1 ? 1.f : 1.35f; }

    // ---- moving somebody, who is r wide, out of whatever is in the way
    void push(float& a, float& b, float h, float r) const { for (int k = 0; k < 2; k++) for (auto& o : L->obs) { if (o.top <= h + RSTEP) continue; V2 n; const float d = hvObDist(o, a, b, n); if (d < r) { a += n.x * (r - d); b += n.y * (r - d); } } }
    bool sees(float a, float b, float h, float c, float d, float e) const { const V3 o = { a, b, h }, q = V3{ c, d, e } - o; const float l = len(q); return l < .01f || L->far_(o, q * (1 / l), l) >= l - .02f; }
    bool sees(const RmMob& m) const { return sees(x, y, z + EYE, m.x, m.y, m.z + RM_KIND[m.kind].size * .6f); }

    void walk() {
        const float speed = run_ ? 6.6f : 4.1f; turn += (steer * (run_ ? 3.4f : 2.5f) - turn) * std::min(1.f, 14 * DT); yaw += turn * DT; const float c = cosf(yaw), s = sinf(yaw), l = ahead && side ? .75f : 1;
        const float wx = (ahead * c + side * s) * speed * l, wy = (ahead * s - side * c) * speed * l, k = std::min(1.f, 11 * DT); vx += (wx - vx) * k; vy += (wy - vy) * k; x += vx * DT; y += vy * DT; push(x, y, z, BODY);
        for (auto& q : kegs) if (q.t < 0) bump(q.x, q.y, q.z, .28f); for (auto& m : mobs) if (m.st != RmMob::DEAD) bump(m.x, m.y, m.z, RM_KIND[m.kind].r * .8f);
        const float f = L->floorAt(x, y, z); if (f > z) { sink = std::max(sink, f - z); z = f; vz = 0; } else if (f < z) { vz -= 14 * DT; z += vz * DT; if (z <= f) { if (vz < -2.5f) tell(RE_LAND); z = f; vz = 0; } }
        sink -= sink * std::min(1.f, 12 * DT); pace = hypotf(vx, vy); bob += pace * DT * 1.75f;
        burn -= DT; if (z < -.2f && L->wet(x, y) && burn <= 0) { burn = .55f; hurt(skill == 0 ? 3 : 5, "hot coffee"); tell(RE_BURN); }
        if (door >= 1 && x > RX + .8f) { st = AWAY; tell(RE_EXIT); }
    }
    void bump(float a, float b, float h, float r) { if (fabsf(h - z) > 1.2f) return; const float dx = x - a, dy = y - b, d = std::max(1e-3f, hypotf(dx, dy)), k = BODY + r - d; if (k > 0) { x += dx / d * k; y += dy / d * k; push(x, y, z, BODY); } }
    void hurt(int n, const str& who) {
        if (st != PLAY || god) return; n = std::max(1, (int)(n * hard())); hp -= n; red = std::min(1.f, red + .15f + n * .025f); ouch = .5f; tell(RE_OUCH, sat(n / 20.f)); if (hp > 0) return; hp = 0; st = DEAD; killer = who; tell(RE_DEAD);
    }

    // ---- shooting. As in the old days one only has to look in the right direction, up and down is done for you
    void wake(RmMob& m) { if (m.st == RmMob::ASLEEP) { m.st = RmMob::CHASE; m.wait = g.r(.3f, .9f); tell(RE_WAKE, near_(m.x, m.y), m.kind); } }
    void noise() { for (auto& m : mobs) if (hypotf(m.x - x, m.y - y) < 8.5f) wake(m); }
    void ray(float a, int harm, float reach) {
        const float c = cosf(a), s = sinf(a); RmMob* who = nullptr; RmKeg* keg = nullptr; float best = reach, up = 0;
        for (auto& m : mobs) if (m.st != RmMob::DEAD) { const float dx = m.x - x, dy = m.y - y, t = dx * c + dy * s; if (t < 0 || t - .3f > best || fabsf(dy * c - dx * s) > RM_KIND[m.kind].r * 1.05f || !sees(m)) continue; best = t; who = &m; up = m.z + RM_KIND[m.kind].size * .4f; }
        for (auto& k : kegs) if (k.t < 0) { const float dx = k.x - x, dy = k.y - y, t = dx * c + dy * s; if (t < 0 || t > best || fabsf(dy * c - dx * s) > .32f || !sees(x, y, z + EYE, k.x, k.y, k.z + .8f)) continue; best = t; keg = &k; who = nullptr; up = k.z + .45f; }
        if (keg) { keg->hp -= harm; spray({ keg->x - c * .3f, keg->y - s * .3f, up }, 0xE8C060, 3, 1.4f); if (keg->hp <= 0) boom(*keg); return; }
        if (who) { hit(*who, harm, c, s); return; }
        if (reach < 3) return; const V3 o = { x, y, z + EYE - .1f }, d = { c, s, g.r(-.02f, .02f) }; const float t = L->far_(o, d, 60); if (t < 59) { const V3 p = o + d * (t - .04f); spray(p, 0xD8C090, 3, 1); tell(RE_HIT, near_(p.x, p.y), -1); }
    }
    void hit(RmMob& m, int harm, float c, float s) {
        static const u32 STUFF[] = { 0xB87838, 0xF8E8A0, 0xE8E4D8, 0x8C5428 }; const RmKind& K = RM_KIND[m.kind]; wake(m); m.hp -= harm; spray({ m.x - c * K.r, m.y - s * K.r, m.z + K.size * .4f }, STUFF[m.kind], 4, 1.6f);
        if (m.hp <= 0) { m.st = RmMob::DEAD; m.t = 0; kills++; spray({ m.x, m.y, m.z + K.size * .4f }, STUFF[m.kind], m.kind > 1 ? 34 : 16, 3); tell(RE_DEATH, near_(m.x, m.y), m.kind); return; }
        tell(RE_HIT, near_(m.x, m.y), m.kind); if (m.st != RmMob::CHARGE && g.f() < (m.kind == RM_WARDROBE ? .06f : m.kind == RM_SOFA ? .25f : .5f)) { m.st = RmMob::PAIN; m.t = 0; tell(RE_PAIN, near_(m.x, m.y), m.kind); }
    }
    void spray(V3 p, u32 c, int n, float v) { for (int i = 0; i < n && bits.size() < 260; i++) bits.push_back({ p.x, p.y, p.z, g.r(-v, v), g.r(-v, v), g.r(0, v * 1.3f), 0, g.r(.025f, .06f), mixu(c, g.i(2) ? 0x201008 : 0xFFFFFF, g.r(0, .3f)) }); }
    void boom(RmKeg& k) {
        if (k.t >= 0) return; k.t = 0; booms.push_back({ k.x, k.y, k.z, 0 }); spray({ k.x, k.y, k.z + .5f }, 0x9C4818, 40, 4.5f); tell(RE_BOOM, near_(k.x, k.y));
        for (auto& m : mobs) if (m.st != RmMob::DEAD) { const float d = hypotf(m.x - k.x, m.y - k.y); if (d < 3.2f) hit(m, (int)(95 * (1 - d / 3.8f)), 0, 0); } const float d = hypotf(x - k.x, y - k.y); if (d < 3) hurt((int)(48 * (1 - d / 3.4f)), "a soda that had been shaken");
        for (auto& q : kegs) if (&q != &k && q.t < 0 && hypotf(q.x - k.x, q.y - k.y) < 2.6f) q.hp = -1;   // it goes off a moment later
    }
    void shoot() {
        cool -= DT; if (!fire || cool > 0) return;
        if (gun == 1 && staples > 0) { staples--; cool = .95f; kick = 1; flash = .10f; for (int i = 0; i < 9; i++) ray(yaw + g.r(-.085f, .085f), 7 + g.i(6), 60); tell(RE_STAPLE); noise(); return; }
        if (nails > 0) { gun = 0; nails--; cool = .20f; kick = .7f; flash = .06f; ray(yaw + g.r(-.018f, .018f), 6 + g.i(7), 60); tell(RE_NAIL); noise(); return; }
        if (staples > 0) { gun = 1; return; } cool = .5f; kick = .9f; tell(RE_SWING); ray(yaw, 9 + g.i(6), 1.7f);   // nothing left, so it is a hammer now
    }
    void take() {
        for (size_t i = 0; i < things.size();) {
            RmThing& t = things[i]; t.t += DT; if (hypotf(t.x - x, t.y - y) > .62f || fabsf(t.z - z) > .7f) { i++; continue; }
            const bool full = hp >= 100 && (t.what == RI_SANDWICH || t.what == RI_SOUP); if (full) { i++; continue; }   // not hungry
            switch (t.what) { case RI_NAILS: nails = std::min(200, nails + 25); break; case RI_STAPLES: staples = std::min(50, staples + 8); break; case RI_STAPLER: stapler = true; gun = 1; staples += 8; break; case RI_SANDWICH: hp = std::min(100, hp + 12); break; case RI_SOUP: hp = std::min(100, hp + 30); break; case RI_QUILT: hp = 200; break; case RI_KEY: key = true; break; }
            got++; gold = .35f; grin = t.what == RI_STAPLER || t.what == RI_KEY || t.what == RI_QUILT ? 2.f : .6f; tell(RE_ITEM, 1, t.what); things.erase(things.begin() + i);
        }
    }
    void push_() {                                           // the use key: whatever is right in front
        if (!use) return; use = false; const float c = cosf(yaw), s = sinf(yaw); auto at = [&](float a, float b, float r) { const float dx = a - x, dy = b - y; return hypotf(dx, dy) < r && dx * c + dy * s > 0; };
        if (!opening && at(RX + .5f, 11, 2.2f)) { if (key) { opening = true; tell(RE_DOOR); } else tell(RE_LOCKED); return; }
        if (!secretOpen && at(14.8f, -.1f, 1.9f)) { secretOpen = true; tell(RE_SECRET); return; } tell(RE_NOTHING);
    }

    // ---- the furniture
    void ways() {                                            // from the player outwards, one cell after the other
        for (int f = 0; f < 2; f++) {
            const float r = f ? .62f : .36f; auto& d = way[f]; d.assign((size_t)L->GX * L->GY, -1); std::vector<int> q = { L->cell(x, y) }; d[q[0]] = 0;
            for (size_t i = 0; i < q.size(); i++) for (int s : { 1, -1, L->GX, -L->GX }) { const int c = q[i] + s; if (c < 0 || c >= (int)d.size() || d[c] >= 0 || abs(c % L->GX - q[i] % L->GX) > 1) continue; const V2 p = L->mid(c); if (p.x > RX || p.y < 0 || L->wet(p.x, p.y) || L->room[c] < r || fabsf(L->ground[c] - L->ground[q[i]]) > RSTEP) continue; d[c] = d[q[i]] + 1; q.push_back(c); }
        }
    }
    void go(RmMob& m, float dx, float dy, float speed) {
        const float l = std::max(1e-3f, hypotf(dx, dy)), k = std::min(1.f, 5 * DT), r = RM_KIND[m.kind].r; m.vx += (dx / l * speed - m.vx) * k; m.vy += (dy / l * speed - m.vy) * k; const float ox = m.x, oy = m.y; m.x += m.vx * DT; m.y += m.vy * DT;
        for (auto& q : mobs) if (&q != &m && q.st != RmMob::DEAD) { const float a = m.x - q.x, b = m.y - q.y, d = std::max(1e-3f, hypotf(a, b)), e = (r + RM_KIND[q.kind].r) * .9f - d; if (e > 0) { m.x += a / d * e; m.y += b / d * e; } } push(m.x, m.y, m.z, r);
        if (L->wet(m.x, m.y)) { m.x = ox; m.y = oy; } const float f = L->floorAt(m.x, m.y, m.z); m.z += (f - m.z) * std::min(1.f, 10 * DT); m.step += hypotf(m.x - ox, m.y - oy) * (m.kind == RM_CHAIR ? 1.6f : 1.1f);
    }
    void face_(RmMob& m, float to, float rate) { float a = to - m.yaw; while (a > PI_) a -= TAU; while (a < -PI_) a += TAU; m.yaw += clampv(a, -rate * DT, rate * DT); }
    void mob(RmMob& m) {
        const RmKind& K = RM_KIND[m.kind]; m.t += DT; if (m.st == RmMob::DEAD) return; const float dx = x - m.x, dy = y - m.y, d = hypotf(dx, dy), to = atan2f(dy, dx);
        if (m.st == RmMob::ASLEEP) { if (clock < GRACE || d > K.sight || ((int)(clock * 120) + (int)(&m - mobs.data())) % 12) return; float a = to - m.yaw; while (a > PI_) a -= TAU; while (a < -PI_) a += TAU; if ((fabsf(a) < 1.3f || d < 2) && sees(m)) wake(m); return; }
        if (m.st == RmMob::PAIN) { if (m.t > .28f) m.st = RmMob::CHASE; return; } if (st != PLAY) { m.vx = m.vy = 0; return; }
        const float reach = K.r + BODY + .45f; m.wait -= DT; auto bite = [&] { hurt(K.lowBite + g.i(K.highBite - K.lowBite + 1), K.name); tell(RE_BITE, 1, m.kind); };
        if (m.st == RmMob::CHARGE) {                         // the sofa does not turn while it runs
            const float ox = m.x, oy = m.y; go(m, cosf(m.yaw), sinf(m.yaw), 7.2f); if (!m.hurt && d < reach && fabsf(z - m.z) < 1) { m.hurt = true; bite(); vx += cosf(m.yaw) * 9; vy += sinf(m.yaw) * 9; } if (m.t > 1.5f || (m.t > .25f && hypotf(m.x - ox, m.y - oy) < 1.2f * DT)) { m.st = RmMob::CHASE; m.wait = K.pause; } return;
        }
        if (m.st == RmMob::WIND) {                           // a moment to get out of the way
            face_(m, to, m.kind == RM_SOFA ? 1.6f : 5); if (m.t < (m.kind == RM_CHAIR ? .28f : .55f)) return; m.st = RmMob::CHASE; m.wait = K.pause * g.r(.8f, 1.3f) / (skill == 2 ? 1.3f : 1.f);
            if (m.kind == RM_CHAIR) { if (d < reach + .25f && fabsf(z - m.z) < 1) bite(); } else if (m.kind == RM_SOFA) { m.st = RmMob::CHARGE; m.t = 0; m.hurt = false; m.vx = m.vy = 0; tell(RE_CHARGE, near_(m.x, m.y)); }
            else { const bool h = m.kind == RM_WARDROBE; const float up = K.size * (h ? .5f : .62f), v = h ? 6.5f : 7.5f; for (int i = h ? -1 : 0; i <= (h ? 1 : 0); i++) { const float a = to + i * .20f + g.r(-.03f, .03f); shots.push_back({ m.x + cosf(a) * K.r, m.y + sinf(a) * K.r, m.z + up, cosf(a) * v, sinf(a) * v, (z + 1.05f - m.z - up) / std::max(1.f, d) * v, h, 0 }); } tell(h ? RE_HANGER : RE_BULB, near_(m.x, m.y)); }
            return;
        }
        const bool can = m.wait <= 0 && ((int)(m.t * 120) % 8 == 0); const bool close = d < reach + .1f && fabsf(z - m.z) < 1;
        if (can && ((m.kind == RM_CHAIR && close) || (m.kind == RM_LAMP && d < 16 && sees(m)) || (m.kind == RM_WARDROBE && d < 17 && sees(m)) || (m.kind == RM_SOFA && d < 7 && fabsf(z - m.z) < .3f && sees(m)))) { m.st = RmMob::WIND; m.t = 0; m.vx = m.vy = 0; return; }
        // along the shortest way. The lamp would rather keep its distance
        const auto& W = way[K.r > .5f]; float gx = dx, gy = dy; const int here = L->cell(m.x, m.y); int best = W.empty() ? -1 : W[here];
        if (best > 3 || (best < 0 && !W.empty())) { if (best < 0) best = 1 << 20; for (int v = -2; v <= 2; v++) for (int u = -2; u <= 2; u++) { const int c = here + v * L->GX + u; if (c >= 0 && c < (int)W.size() && W[c] >= 0 && W[c] < best) { best = W[c]; const V2 p = L->mid(c); gx = p.x - m.x; gy = p.y - m.y; } } }
        const bool stay = (m.kind == RM_LAMP && d < 5.5f) || d < K.r + BODY + .12f; if (m.kind == RM_LAMP && d < 3.2f) { gx = -dx; gy = -dy; go(m, gx, gy, K.speed * .8f); } else if (!stay) go(m, gx, gy, K.speed * (skill == 2 ? 1.2f : 1.f)); face_(m, stay || d < 4 ? to : atan2f(m.vy, m.vx), 4.5f);
    }
    void fly() {
        for (size_t i = 0; i < shots.size();) {
            RmShot& s = shots[i]; s.t += DT; const V3 o = { s.x, s.y, s.z }, v = { s.vx, s.vy, s.vz }; const float l = len(v), way_ = l * DT; bool gone = s.t > 6 || L->far_(o, v * (1 / l), way_ + .05f) < way_ + .05f; s.x += v.x * DT; s.y += v.y * DT; s.z += v.z * DT;
            if (st == PLAY && hypotf(s.x - x, s.y - y) < BODY + .12f && s.z > z && s.z < z + 1.8f) { hurt((s.hanger ? 6 : 5) + g.i(7), s.hanger ? "a coat hanger" : "a light bulb"); gone = true; }
            if (!gone) { i++; continue; } spray(o, s.hanger ? 0xC0C8D0 : 0xFFF8C0, 7, 1.8f); tell(RE_BREAK, near_(s.x, s.y), s.hanger); shots[i] = shots.back(); shots.pop_back();
        }
        for (size_t i = 0; i < bits.size();) { RmBit& b = bits[i]; b.t += DT; b.vz -= 9 * DT; b.x += b.vx * DT; b.y += b.vy * DT; b.z += b.vz * DT; const float f = L->ground[L->cell(b.x, b.y)] + .02f; if (b.z < f) { b.z = f; b.vz = -b.vz * .3f; b.vx *= .5f; b.vy *= .5f; } if (b.t > 3) { bits[i] = bits.back(); bits.pop_back(); } else i++; }
        for (auto& b : booms) b.t += DT; if (!booms.empty() && booms[0].t > .8f) booms.erase(booms.begin()); for (auto& k : kegs) if (k.t < 0 && k.hp < 0 && g.f() < .06f) boom(k);
    }
    void tick() {
        clock += DT; think -= DT; if (think <= 0) { think = .3f; ways(); }
        if (st == PLAY) { walk(); push_(); shoot(); take(); } for (auto& m : mobs) mob(m); fly();
        if (opening && door < 1) { door = std::min(1.f, door + DT * .7f); L->open(L->door, door); } if (secretOpen && secret < 1) { secret = std::min(1.f, secret + DT * .6f); L->open(L->secret, secret); }
        kick = std::max(0.f, kick - DT * 6); for (float* f : { &flash, &red, &gold, &ouch, &grin }) *f = std::max(0.f, *f - DT);
    }
    void step(float dt) { spun += dt; while (spun >= DT) { spun -= DT; if (st != AWAY) tick(); } }
};

// ------------------------------------------------------------------ a patient player for the tests
struct RmBot {
    std::vector<int> from, path; float think = 0, stuck = 0, dodge = 0; int side = 1; float lx = 0, ly = 0, goalX = 0, goalY = 0;
    bool route(const RoomGame& G, float tx, float ty) {      // to a place, through whatever is open, and around the coffee
        const RoomLevel& L = *G.L; const int n = L.GX * L.GY, goal = L.cell(tx, ty); from.assign(n, -1); std::vector<int> q = { L.cell(G.x, G.y) }; from[q[0]] = q[0];
        auto keg = [&](int c) { const V2 p = L.mid(c); for (auto& k : G.kegs) if (k.t < 0 && hypotf(k.x - p.x, k.y - p.y) < .5f && hypotf(k.x - G.x, k.y - G.y) > .55f) return true; return false; };
        for (size_t i = 0; i < q.size() && from[goal] < 0; i++) for (int s : { 1, -1, L.GX, -L.GX }) { const int c = q[i] + s; if (c < 0 || c >= n || from[c] >= 0 || abs(c % L.GX - q[i] % L.GX) > 1) continue; if (c != goal && (keg(c) || (L.room[c] < RoomGame::BODY + .02f && L.room[c] <= L.room[q[i]]) || (L.ground[c] < -.1f && L.ground[q[i]] > -.1f) || L.ground[c] - L.ground[q[i]] > RSTEP)) continue; from[c] = q[i]; q.push_back(c); }
        path.clear(); if (from[goal] < 0) return false; for (int c = goal; ; c = from[c]) { path.push_back(c); if (c == from[c]) break; } return true;
    }
    static float off(float to, float yaw) { float a = to - yaw; while (a > PI_) a -= TAU; while (a < -PI_) a += TAU; return a; }
    void drive(RoomGame& G, float dt) {
        G.ahead = G.side = G.steer = 0; G.fire = G.use = false; G.run_ = false; if (G.st != RoomGame::PLAY) return;
        const RmMob* foe = nullptr; float best = G.z < -.2f ? 0.f : 15.f; for (auto& m : G.mobs) if (m.st != RmMob::DEAD && (m.st != RmMob::ASLEEP || hypotf(m.x - G.x, m.y - G.y) < 9)) { const float d = hypotf(m.x - G.x, m.y - G.y); if (d < best && G.sees(m)) { best = d; foe = &m; } }
        if (foe && !G.nails && !G.staples && best > 1.8f) foe = nullptr;   // nothing to shoot with: better look for something
        if (foe) {                                           // look at it, shoot it, and do not stand still
            const float a = off(atan2f(foe->y - G.y, foe->x - G.x), G.yaw), w = std::max(.03f, atanf(RM_KIND[foe->kind].r / best) * .7f); G.steer = a > w ? 1 : a < -w ? -1 : 0; bool keg = false; for (auto& k : G.kegs) keg |= k.t < 0 && hypotf(k.x - G.x, k.y - G.y) < 3.2f;
            G.fire = fabsf(a) < w * 1.4f && !keg; G.gun = G.stapler && G.staples > 0 && best < 6; think += dt; if (think > .8f) { think = 0; side = G.g.f() < .7f ? -side : side; }
            const float s = sinf(G.yaw), c = cosf(G.yaw), sx = G.x + s * side * .9f, sy = G.y - c * side * .9f; G.side = G.L->wet(sx, sy) ? 0 : side; const float bx = G.x - c * 1.2f, by = G.y - s * 1.2f; if ((best < 3.5f || keg) && !G.L->wet(bx, by)) G.ahead = -1; else if (best > 8 && !G.L->wet(G.x + c, G.y + s)) G.ahead = 1; path.clear(); return;
        }
        // food when hungry, nails when short, everything else on the way, then the key, then the door
        float tx = RX + 1, ty = 11, d = 1e9f; if (!G.key || G.hp < 70 || G.nails < 60) for (auto& t : G.things) { if (L_blocked(G, t)) continue; if ((t.what == RI_SANDWICH || t.what == RI_SOUP) && G.hp >= 100) continue; float e = hypotf(t.x - G.x, t.y - G.y); if (t.what == RI_KEY) e += 1000; if ((t.what == RI_SANDWICH || t.what == RI_SOUP) && G.hp < 55) e -= 100; if (e < d) { d = e; tx = t.x; ty = t.y; } }
        if (d > 1e8f && !G.opening) { tx = RX - .4f; if (hypotf(G.x - RX, G.y - 11) < 1.3f) { const float a = off(0, G.yaw); G.steer = a > .1f ? 1 : a < -.1f ? -1 : 0; G.use = !G.steer; return; } } if (G.opening && G.door < 1 && d > 1e8f) return;
        goalX = tx; goalY = ty; if (!route(G, tx, ty) || path.empty()) return; const V2 to = path.size() < 3 ? V2{ tx, ty } : G.L->mid(path[path.size() > 4 ? path.size() - 4 : 0]); const float a = off(atan2f(to.y - G.y, to.x - G.x), G.yaw); G.steer = a > .12f ? 1 : a < -.12f ? -1 : 0; if (fabsf(a) < .8f) G.ahead = 1;
        dodge -= dt; if (dodge > 0) { G.side = side; G.ahead = dodge > .5f ? -1 : 1; } stuck += dt; if (stuck > 1) { if (hypotf(G.x - lx, G.y - ly) < .2f) { side = -side; dodge = 1; } lx = G.x; ly = G.y; stuck = 0; }
    }
    static bool L_blocked(const RoomGame& G, const RmThing& t) { return (t.y < 0 && G.secret < 1); }
};
