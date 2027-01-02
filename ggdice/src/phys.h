// phys.h - rolling: rigid dice with real corners, friction and spin, on a table with towers, cups and trays to bump into
#pragma once
#include "props.h"

struct Body { vec3 p, v, w; quat q; int shape = 0; float size = 1; bool still = true, held = false, in = true; float t0 = 0, dur = 1, lift = 0; vec3 from, to; quat qf, qt;
    bool tip = false;   // an odd die that has nearly stopped and now tips over onto a foot
    bool spin = false; float mag = 0, heavy = 1; Acts acts;   // counts down in a row; how magnetic; how much heavier than resin (toned down a little, so that cork can still carry gold); how its material behaves
    float rise = 0, turn = 0, sx = 0, sz = 0, ux = 0, uz = 0, rest = 60; vec3 lv; };   // only for the eye: floating over its stand and turning there, how far the liquid inside leans and how fast, seconds since it last moved, the speed before this moment. held: carried along an arc until t0 + dur. in: has been inside the round wall, so it may not leave
static Body posed(Body b) { b.p.y += b.rise; if (b.turn != 0) b.q = qnorm(qmul(qaxis(vec3(0, 1, 0), b.turn), b.q)); return b; }   // where it is drawn
struct Hit { float x, power, size, pitch, ring, dull, loud; };
struct Floor { float bounce, grip, dull; };   // what the dice land on, next to wood
static const Floor FLOOR[MTS] = { { .80f, 1.35f, 1.f }, { 1, 1, .8f }, { 1.10f, .85f, 0 }, { 1.02f, .90f, .5f }, { .84f, 1.25f, .9f }, { 1.08f, .82f, .1f }, { .98f, 1.15f, .1f }, { 1.04f, .90f, .3f }, { 1, 1.15f, .1f }, { 1, 1.2f, .2f }, { .98f, .95f, .7f }, { 1.05f, 1.2f, .1f }, { 1.05f, .95f, .1f }, { 1.02f, .9f, .4f }, { 1.08f, .88f, 0 }, { 1.02f, .9f, .4f } };
enum { ROLL_HAND, ROLL_CUP, ROLL_TOWER, ROLLS };
struct Freed { vec3 p; float how, late; bool out; int shape; };
struct World {
    std::vector<Freed> freed; std::vector<vec3> post;   // post: x and z of what stands around, y how wide it is
    std::vector<Body> b; std::vector<Hit> hits; std::vector<Part> sol, cup; float wall = 6.4f, area = 5, big = 1.3f, G = 62, eye = -99 /* the angle the camera looks from, -99: nobody is looking */, t = 0, end = 0; int calm = 0, tick = 0, mode = 0, saved = 0; bool running = false; vec3 mid;
    vec3 cupAt, pourAt, pourDir; float cupH = 5, cupR = 2, shake = 0, cupEnd = 0; vec3 P0, P1; quat Q0, Q1; bool ghost = true;   // the cup while it is in somebody's hand
    static float mass(const Body& b) { return b.size * b.size * b.size * b.heavy; } Floor ground = FLOOR[MT_WOOD];
    void sound(const Body& b, float x, float v, float dull) { if (hits.size() < 8) hits.push_back({ x, v, b.size, b.acts.pitch, b.acts.ring, std::min(1.f, b.acts.dull + dull), b.acts.loud }); }
    static float inertia(const Body& b) { float R = g_shape[b.shape].R * b.size; return .27f * R * R * mass(b); }
    static vec3 corner(const Body& b, const vec3& v) { return qrot(b.q, v * b.size); }
    static float radius(const Body& b) { return g_shape[b.shape].R * b.size; }
    static quat randomQ(Rng& r) { quat q; float l; do { q = { r.range(-1, 1), r.range(-1, 1), r.range(-1, 1), r.range(-1, 1) }; l = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w; } while (l > 1 || l < .01f); return qnorm(q); }   // points in the ball, so that no direction is favored
    static int upFace(const Body& b, float* how = nullptr) { const Shape& s = g_shape[b.shape]; int best = 0; float m = -2; for (int f = 0; f < s.sides; f++) { float y = qrot(b.q, s.n[f]).y; if (f < s.low) y = -y; if (y > m) { m = y; best = f; } } if (how) *how = m; return best; }
    void push(Body& a, Body* o, vec3 at, vec3 n, float deep, float dt, float bounce, float mu, vec3 sv = vec3()) {   // n points into a; sv: how fast the other surface moves
        bounce = std::min(.93f, bounce * (o ? sqrtf(a.acts.bounce * o->acts.bounce) : a.acts.bounce)); mu *= o ? sqrtf(a.acts.grip * o->acts.grip) : a.acts.grip;   // rubber jumps and grips, gold drops dead, ice slides
        vec3 ra = at - a.p, rb = o ? at - o->p : vec3(), v = a.v + cross(a.w, ra) - sv; if (o) v = v - o->v - cross(o->w, rb); float vn = dot(v, n), Ia = 1 / inertia(a), Ib = o ? 1 / inertia(*o) : 0, Ma = 1 / mass(a), Mb = o ? 1 / mass(*o) : 0;
        auto k = [&](vec3 d) { vec3 c = cross(ra, d); float m = Ma + dot(c, c) * Ia; if (o) { vec3 e = cross(rb, d); m += Mb + dot(e, e) * Ib; } return m; };
        auto hit = [&](vec3 j) { a.v = a.v + j * Ma; a.w = a.w + cross(ra, j) * Ia; if (o) { o->v = o->v - j * Mb; o->w = o->w - cross(rb, j) * Ib; } };
        float want = std::max(0.f, deep - .004f) * .18f / dt; want = std::min(want, 3.f); if (vn < -2.2f) { want = std::max(want, -vn * bounce); if (vn < -4) { sound(a, at.x, -vn, o ? 0 : ground.dull * .5f); if (o && fabsf(o->acts.pitch - a.acts.pitch) > .1f) sound(*o, at.x, -vn, 0); } } float jn = (want - vn) / k(n); if (jn <= 0) return; hit(n * jn);
        v = a.v + cross(a.w, ra) - sv; if (o) v = v - o->v - cross(o->w, rb); vec3 tv = v - n * dot(v, n); float l = len(tv); if (l > 1e-4f) { vec3 d = tv * (1 / l); hit(d * -std::min(l / k(d), mu * jn)); }
    }
    int turn(int i, int n, int it, int salt) const { u32 z = hash2(tick, it, salt); int k = (i + (z >> 8) % n) % n; return z & 1 ? n - 1 - k : k; }   // corners are solved in a changing order: a fixed one quietly loads the dice (a D10 came up 60% more often on one side)
    static bool inDie(const Body& a, vec3 c, vec3& n, float& deep) { const Shape& s = g_shape[a.shape]; vec3 q = qrot(qconj(a.q), c - a.p); float m = -1e9f; int f = 0; for (int k = 0; k < (int)s.n.size(); k++) { float h = dot(q, s.n[k]) - s.dist[k] * a.size; if (h > m) { m = h; f = k; } } if (s.orb) { const float l = len(q), h = l - s.clip * a.size; if (h > m) { if (h >= 0) return false; n = qrot(a.q, q * (1 / l)); deep = -h; return true; } } if (m >= 0) return false; n = qrot(a.q, s.n[f]); deep = -m; return true; }
    vec3 moving(vec3 c, bool m, float dt) const { if (!m) return vec3(); vec3 l = qrot(qconj(Q0), c - P0); return (qrot(Q1, l) + P1 - c) * (1 / dt); }
    void vsPart(Body& a, const Part& p, bool m, int it, float dt) {
        const float R = radius(a), B = .3f, MU = p.flags & PF_SLICK ? std::min(.06f, .08f / a.acts.grip) : std::min(.3f, .36f / a.acts.grip) /* polished inside, so that rubber does not get stuck on a ramp */; vec3 c = partL(p, a.p - p.c); const Shape& s = g_shape[a.shape]; int n = (int)s.verts.size();
        if (!p.tube) {
            const float C[3] = { c.x, c.y, c.z }; float H[3] = { p.h.x, p.h.y, p.h.z }; const vec3 X[3] = { p.x, p.y, p.z }; bool rim = (p.flags & PF_RIM) && c.z < 0; if (rim) H[1] = 40; int k = 0; float m0 = -1e9f; for (int i = 0; i < 3; i++) { float e = fabsf(C[i]) - H[i]; if (e > R) return; if (e > m0) { m0 = e; k = i; } } if (rim) k = 2; float sg = C[k] < 0 ? -1.f : 1.f;
            for (int i = 0; i < n; i++) { vec3 w = a.p + corner(a, s.verts[turn(i, n, it, 78)]), l = partL(p, w - p.c); const float L[3] = { l.x, l.y, l.z }; float deep = H[k] - sg * L[k]; if (deep <= 0 || deep > 2 * R || fabsf(L[(k + 1) % 3]) > H[(k + 1) % 3] || fabsf(L[(k + 2) % 3]) > H[(k + 2) % 3]) continue; push(a, nullptr, w, X[k] * sg, deep, dt, B, MU, moving(w, m, dt)); }
            // the edges of the box against the flat sides of the die
            for (int e = 0; e < 12; e++) {
                int ax = e >> 2, u = (ax + 1) % 3, v = (ax + 2) % 3; vec3 s0 = p.c + X[u] * (e & 1 ? H[u] : -H[u]) + X[v] * (e & 2 ? H[v] : -H[v]), d = X[ax]; float mid_ = clampf(dot(a.p - s0, d), -H[ax], H[ax]); vec3 near_ = s0 + d * mid_; if (dot(near_ - a.p, near_ - a.p) > R * R) continue;
                quat iq = qconj(a.q); vec3 lo = qrot(iq, s0 - a.p), ld = qrot(iq, d); float t0 = -H[ax], t1 = H[ax]; for (size_t z = 0; z < s.n.size(); z++) { const vec3& f = s.n[z]; float h = dot(lo, f) - s.dist[z] * a.size, g = dot(ld, f); if (fabsf(g) < 1e-6f) { if (h > 0) t1 = -1e9f; continue; } float q = -h / g; if (g < 0) t0 = std::max(t0, q); else t1 = std::min(t1, q); } if (t0 >= t1) continue;
                vec3 at = s0 + d * ((t0 + t1) / 2), fn; float deep; if (inDie(a, at, fn, deep)) push(a, nullptr, at, fn * -1, deep, dt, B, MU, moving(at, m, dt));
            }
        } else {
            bool hollow = p.h.z < p.h.x - .001f, rim = (p.flags & PF_RIM) != 0; float rc = len2(c.x, c.z), hy = p.h.y; bool inside = hollow && rc < tubeR(p, c.y) - p.h.z * .5f; if (rim && inside) hy = 40; if (fabsf(c.y) > hy + R || rc > tubeR(p, clampf(c.y, -hy, hy)) + R + .1f) return; float nl = sqrtf(1 + p.slope * p.slope); bool cap = !inside && fabsf(c.y) - hy > rc - tubeR(p, clampf(c.y, -hy, hy)); float sg = c.y < 0 ? -1.f : 1.f;
            for (int i = 0; i < n; i++) {
                vec3 w = a.p + corner(a, s.verts[turn(i, n, it, 79)]), l = partL(p, w - p.c), nn; float r = len2(l.x, l.z), ro = tubeR(p, l.y), deep; if (fabsf(l.y) > hy || r < 1e-5f) { if (!cap) continue; }
                if (inside) { deep = (r - (ro - p.h.z)) / nl; nn = vec3(-l.x / r, p.slope, -l.z / r) * (1 / nl); } else if (cap) { if (r > ro || (hollow && r < ro - p.h.z)) continue; deep = hy - sg * l.y; nn = vec3(0, sg, 0); } else { deep = (ro - r) / nl; nn = vec3(l.x / r, -p.slope, l.z / r) * (1 / nl); }
                if (deep > 0 && deep < 2 * R) push(a, nullptr, w, partW(p, nn), deep, dt, B, MU, moving(w, m, dt));
            }
            float base = atan2f(c.z, c.x); for (int e = 0; e < 10; e++) { float y = e < 5 ? p.h.y : -p.h.y, rr = tubeR(p, y) - (hollow ? p.h.z * .5f : 0), g = base + (e % 5 - 2) * .35f * R / rr; vec3 at = p.c + partW(p, vec3(cosf(g) * rr, y, sinf(g) * rr)), fn; float deep; if (dot(at - a.p, at - a.p) < R * R && inDie(a, at, fn, deep)) push(a, nullptr, at, fn * -1, deep, dt, B, MU, moving(at, m, dt)); }
        }
    }
    // ---- the cup: dice in, shake, pour, back ----
    static constexpr float SHAKE = 1.15f, CARRY = .45f, TILT = .45f, HOLD = .6f, BACK = .8f;
    void cupPose(float at, vec3& p, quat& q) const {
        vec3 c0 = cupAt + vec3(0, cupH / 2, 0), off, up(0, 1, 0); float u = at - shake, tilt = 0, s = cupH / 5.6f; vec3 pour = pourAt + pourDir * -(cupH * .5f + .8f * s) + vec3(0, cupH * .92f, 0) - c0, lift(0, 1.6f * s, 0);
        if (u > 0) { float k = smooth01(u * 3) * smooth01((SHAKE - u) * 5); off = lift * smooth01(u * 3) + pourDir * (sinf(u * 21) * .75f * s * k) + up * (sinf(u * 29 + 1) * .35f * s * k); tilt = sinf(u * 21 + .8f) * .16f * k; }
        if (u > SHAKE) { float k = smooth01((u - SHAKE) / CARRY); off = mix(lift, pour, k); tilt = .35f * k; } if (u > SHAKE + CARRY) tilt = lerpf(.35f, 2.25f, smooth01((u - SHAKE - CARRY) / TILT)); float r = u - (SHAKE + CARRY + TILT + HOLD); if (r > 0) { float k = smooth01(r / BACK); off = pour * (1 - k) + up * (sinf(k * PI) * 2.2f * s); tilt = 2.25f * (1 - smooth01(r / BACK * 1.3f)); } if (r >= BACK) { off = vec3(); tilt = 0; }
        q = qaxis(cross(up, pourDir), tilt); p = c0 + off - qrot(q, c0);
    }
    void step(float dt) {
        t += dt; tick++; bool lid = false, cupOn = false; if (mode == ROLL_CUP) { cupPose(t, P0, Q0); cupPose(t + dt, P1, Q1); float u = t - shake; lid = u > 0 && u < SHAKE + CARRY; cupOn = u < SHAKE + CARRY + TILT + HOLD; } ghost = !cupOn;
        static thread_local std::vector<Part> mv; if (cupOn) { mv = cup; placeParts(mv, 0, P0, Q0); } const std::vector<Part>& cu = cupOn ? mv : cup; const bool cupHit = true;   // on its way back the cup's old place is already taken, so it never lands on a die
        for (auto& a : b) {
            if (a.held) { float u = (t - a.t0) / a.dur; if (u >= 1) { a.held = false; a.p = a.to; a.q = a.qt; a.v = vec3(0, -2, 0); } else { float k = smooth01(u); a.p = mix(a.from, a.to, k) + vec3(0, sinf(sat(u) * PI) * a.lift, 0); quat g = a.qt; if (g.x * a.qf.x + g.y * a.qf.y + g.z * a.qf.z + g.w * a.qf.w < 0) g = { -g.x, -g.y, -g.z, -g.w }; a.q = qnorm({ lerpf(a.qf.x, g.x, k), lerpf(a.qf.y, g.y, k), lerpf(a.qf.z, g.z, k), lerpf(a.qf.w, g.w, k) }); a.v = vec3(); continue; } }
            a.v.y -= G * dt; a.v = a.v * (1 - a.acts.drag * dt); a.w = a.w * (1 - .35f * dt); if (!a.in && len2(a.p.x - mid.x, a.p.z - mid.z) + radius(a) < wall * .98f) { bool inside = true; if (mode != ROLL_HAND) for (auto& p : post) if (len2(a.p.x - p.x, a.p.z - p.z) < p.y + radius(a)) inside = false; a.in = inside; }   // not while it is still in the tower: the wall would hold it on the shelf
        }
        if (mode == ROLL_HAND) for (auto& a : b) if (!a.in && !a.held) { vec3 q(mid.x - a.p.x, 0, mid.z - a.p.z); float l = len(q); if (l < .1f) continue; q = q * (1 / l); float v = dot(a.v, q), want = t < a.dur ? a.lift : 5.f; if (v < want) a.v = a.v + q * std::min(want - v, 60 * dt); }   // whoever is knocked aside on the way in still comes to the table
        const float pull = 1 - sat((t - end - (mode == ROLL_HAND ? 0 : 1.5f)) / 1.4f); if (pull > 0) for (size_t i = 0; i < b.size(); i++) for (size_t j = i + 1; j < b.size(); j++) {   // magnets look for each other while they roll, then let go so that every die can lie flat
            Body &A = b[i], &B = b[j]; if (A.mag <= 0 || B.mag <= 0 || A.held || B.held) continue; vec3 d = B.p - A.p; float l = len(d), r = radius(A) + radius(B); if (l > r * 3 || l < 1e-3f) continue; float q = r * .8f / std::max(l, r * .7f); vec3 f = d * (70 * A.mag * B.mag * pull * q * q * q / l * std::min(mass(A), mass(B)) * dt); A.v = A.v + f * (1 / mass(A)); B.v = B.v - f * (1 / mass(B)); }
        // corners on the table, deepest first: an order that does not care how the corners are numbered, so no side is favored
        static thread_local std::vector<std::vector<vec3>> low; low.resize(b.size()); for (size_t i = 0; i < b.size(); i++) { Body& a = b[i]; low[i].clear(); const Shape& s = g_shape[a.shape]; if (a.held || a.p.y > s.R * a.size + .02f) continue; for (auto& v : s.verts) { vec3 c = a.p + corner(a, v); if (c.y < .004f) low[i].push_back(c); }
                if (s.orb) {   // a ball with flats: round wherever no flat is below it, and the numbers of one with feet do not count as flats
                    const vec3 d = qrot(qconj(a.q), vec3(0, -1, 0)); bool flat = false; for (int g = s.odd ? s.sides : 0; g < (int)s.n.size() && !flat; g++) flat = s.dist[g] < dot(s.n[g], d) * s.clip; const vec3 c = a.p - vec3(0, s.clip * a.size, 0); if (!flat && c.y < .004f) low[i].push_back(c);
                } else if (s.odd) {   // lying on a numbered side of an odd die: that one is domed, so it rolls on toward a foot. Flat where the foot begins
                    vec3 d = qrot(qconj(a.q), vec3(0, -1, 0)); float tn = 1e9f, tf = 1e9f; int f = 0; for (int g = 0; g < (int)s.n.size(); g++) { float q = dot(s.n[g], d); if (q < .05f) continue; q = s.dist[g] / q; if (g >= s.sides && (s.bar || g < 2 * s.sides)) tf = std::min(tf, q); else if (q < tn) { tn = q; f = g; } }
                    if (tn < tf && s.bar) {   // the bars: a round back along the whole side, touching at both ends of it
                        vec3 e(0, d.y, d.z); e = e * (1 / std::max(.1f, len(e))); float h = 0; for (auto& v : s.verts) h = std::max(h, dot(v, e)); h += std::max(0.f, s.bulge[f] * 1.006f - h) * sat((tf / tn - 1) / (.1f * (s.bulge[f] / s.dist[f] - 1))); for (int x = -1; x < 2; x += 2) { vec3 c = a.p + corner(a, e * h + vec3(x * 1.19f * s.bulge[f], 0, 0)); if (c.y < .004f) low[i].push_back(c); }
                    } else if (tn < tf) { float h = 0; for (auto& v : s.verts) h = std::max(h, dot(v, d)); const float more = s.bulge[f] - h; h += more * sat((tf / tn - 1) / (.1f * std::max(1e-4f, s.bulge[f] / s.dist[f] - 1))); vec3 c = a.p - vec3(0, h * a.size, 0); if (more > 1e-4f && c.y < .004f) low[i].push_back(c); }
                }
                std::sort(low[i].begin(), low[i].end(), [](const vec3& x, const vec3& y) { return x.y < y.y; });
            if (!low[i].empty()) { float R = s.R * a.size, e = dot(a.v, a.v) + dot(a.w, a.w) * R * R, c = (s.like >= 48 || (a.shape != D30 && s.like >= 28) ? (2.4f + clampf((t - end - 1.5f) * .8f, 0.f, 2.f)) * (a.shape >= ST0 && styleOf(a.shape) == ST_TOP && t < end + 1.5f ? .2f : 1.f) /* a teetotum keeps spinning for a while */ : 0) + (e < 1.5f ? 3 * (1 - e / 1.5f) : 0) + a.acts.roll; if (s.odd) { float how; int f = upFace(a, &how); a.tip = e < (a.tip ? 14.f : 1.2f); if (a.tip && how < .9998f) {
                    vec3 g = cross(qrot(a.q, s.n[f]), vec3(0, 1, 0)); const float l = len(g); if (l > 1e-5f) g = g * (std::min(2.6f, l * 7) / l); a.w = a.w + (g - a.w) * std::min(1.f, 16 * dt); c = 1.5f; /* slowly, so that it does not swing past */
                    if (t > end + 1) for (auto& q : post) { vec3 o(a.p.x - q.x, 0, a.p.z - q.z); float m = len(o); if (m > 1e-3f && m < q.y + radius(a) * 1.1f) a.v = a.v + o * (.5f * G * dt / m); }
                    if (t > end) for (auto& q : b) if (&q != &a && !q.held) { vec3 o(a.p.x - q.p.x, 0, a.p.z - q.p.z); float m = len(o); if (m > 1e-3f && m < radius(a) + radius(q)) { o = o * (std::min(1.f, (t - end) * .7f) * G * dt / m); a.v = a.v + o; if (a.p.y > q.p.y) q.v = q.v - o * std::min(1.f, mass(a) / mass(q)); } } /* makes room for itself when it leans on another one */ }
                } else if (e < 1.5f && (s.like >= 28 || (a.shape >= ST0 && styleOf(a.shape) == ST_THROW))) { float how; int f = upFace(a, &how); if (how < .9995f) { const vec3 g = cross(qrot(a.q, s.n[f]), vec3(0, 1, 0)); const float l = len(g); if (s.orb && s.fx) { c = 3; if (l > 1e-5f) a.q = qnorm(qmul(qaxis(g * (1 / l), std::min(asinf(std::min(1.f, l)), (.25f + 5 * l) * dt)), a.q)); /* the weight inside turns it where it lies */ } else { const bool wt = s.sides == 2; c = wt ? 3.f : .8f; a.w = a.w + g * ((wt ? 45 : 14) * dt); } } }   /* nearly round and between two sides: no brake now, it tips onto the nearer one */ if (c > 0) { a.v = a.v * (1 - c * dt); a.w = a.w * (1 - c * dt); } } }   // the ones that are nearly balls have a brake inside, like the real ones; and what hardly moves comes to rest
        for (int it = 0; it < 6; it++) {
            for (size_t q0 = 0; q0 < b.size(); q0++) {
                Body& a = b[q0]; if (a.held) continue; const Shape& s = g_shape[a.shape]; const std::vector<vec3>& lw = low[q0]; for (size_t i = 0; i < lw.size(); i++) { const vec3& c = lw[it & 1 ? lw.size() - 1 - i : i]; push(a, nullptr, c, vec3(0, 1, 0), -c.y, dt, (mode == ROLL_HAND ? .6f : .42f) * ground.bounce, .3f * ground.grip); }
                float dx = a.p.x - mid.x, dz = a.p.z - mid.z, r = len2(dx, dz), lim = (a.in ? wall : wall * 3.2f) - s.R * a.size; if (r > lim) { vec3 q(-dx / r, 0, -dz / r); push(a, nullptr, a.p - q * (s.R * a.size), q, r - lim, dt, .5f, .2f); }
                for (auto& p : sol) vsPart(a, p, false, it, dt); if (cupHit) for (auto& p : cu) vsPart(a, p, cupOn, it, dt);
                if (lid) { vec3 ax = qrot(Q0, vec3(0, 1, 0)), top = qrot(Q0, cupAt + vec3(0, cupH * 1.05f, 0)) + P0; for (auto& v : s.verts) { vec3 c = a.p + corner(a, v); float deep = dot(c - top, ax); if (deep > 0) push(a, nullptr, c, ax * -1, deep, dt, .2f, .2f, moving(c, true, dt)); } }
            }
            for (size_t i = 0; i < b.size(); i++) for (size_t j = i + 1; j < b.size(); j++) {
                Body &A = b[i], &B = b[j]; if (A.held || B.held) continue; const Shape &sa = g_shape[A.shape], &sb = g_shape[B.shape]; vec3 d = A.p - B.p; float l = len(d), R = sa.R * A.size + sb.R * B.size; if (l >= R || l < 1e-4f) continue; vec3 n = d * (1 / l);
                float core = (sa.d * A.size + sb.d * B.size) * 1.03f; if (l < core) push(A, &B, B.p + n * (sb.d * B.size), n, core - l, dt, .4f, .15f);
                for (int side = 0; side < 2; side++) { Body &X = side ? B : A, &Y = side ? A : B; const Shape &sx = g_shape[X.shape], &sy = g_shape[Y.shape]; for (auto& v : sx.verts) { vec3 c = X.p + corner(X, v), fn, e = c - Y.p; float deep; if (dot(e, e) > sy.R * sy.R * Y.size * Y.size) continue; if (inDie(Y, c, fn, deep)) push(X, &Y, c, fn, deep, dt, .35f, .2f); } }
            }
        }
        float e = 0; for (auto& a : b) { if (a.held) { e = 9; continue; } a.p = a.p + a.v * dt; float w = len(a.w); if (w > 60) { a.w = a.w * (60 / w); w = 60; } if (w > 1e-5f) a.q = qnorm(qmul(qaxis(a.w, w * dt), a.q)); { float R = std::min(1.f, radius(a)); e = std::max(e, dot(a.v, a.v) + dot(a.w, a.w) * R * R); } if (!(a.p.y > -5 && a.p.y < 400)) { a.p = mid + vec3(0, 3, 0); a.v = a.w = vec3(); a.q = quat(); } }
        calm = e < .12f ? calm + 1 : 0;
    }
    void carry(Body& a, vec3 to, float t0, float dur, float lift, Rng& r) { a.held = true; a.in = false; a.from = a.p; a.to = to; a.qf = a.q; a.qt = randomQ(r); a.t0 = t0; a.dur = dur; a.lift = lift; a.v = vec3(); a.w = vec3(r.range(-9, 9), r.range(-9, 9), r.range(-9, 9)); }
    vec3 lo{ -9 }, hi{ 9 }; bool seen(vec3 p) const { return p.x > lo.x - 1 && p.x < hi.x + 1 && p.z > lo.z - 1 && p.z < hi.z + 2; }   // still in the picture
    // returns true once everything lies flat and still
    bool advance(float dt, Rng& r) {
        if (!running) return true; int n = std::max(1, (int)ceilf(dt * 240)); for (int i = 0; i < n; i++) step(dt / n); if (t < end) return false; float late = t - end; if (calm < 30 && late < 9) return false; if (late < 9) for (auto& a : b) if ((calm < 120 && g_shape[a.shape].like >= 28) || (g_shape[a.shape].orb && g_shape[a.shape].fx) || (calm < 120 && a.shape >= ST0 && styleOf(a.shape) == ST_THROW)) { float how; upFace(a, &how); if (how <= .995f) return false; }   /* still tipping over, slowly: let it */ bool again = false; int k = 0; const bool enough = saved > 6 + 3 * (int)b.size() || t > 90;
        for (auto& a : b) {
            float how; const int on = upFace(a, &how); bool out = (!a.in && !seen(a.p)) || (mode == ROLL_CUP && len2(a.p.x - cupAt.x, a.p.z - cupAt.z) < cupR), flat = how > .995f && a.p.y < g_shape[a.shape].rest[on] * a.size + .12f * a.size; if (flat && !out) continue; if (enough) { a.in = true; continue; } again = true;
            if (late > 5 || out) { saved++; freed.push_back({ a.p, how, late, out, a.shape }); carry(a, mid + vec3(r.range(-.3f, .3f) * area, 3.5f * big + k * 2.4f * big, r.range(-.3f, .3f) * area), t, .7f, 2 + a.p.y * .3f, r); k++; }   // stuck somewhere: picked up and dropped in the middle
            else {   // a nudge, off the dice it leans on, and inward when it is far out
                vec3 in(mid.x - a.p.x, 0, mid.z - a.p.z), go; float l = len(in); if (l > area) go = in * (1 / l); for (auto& q : b) if (&q != &a) { vec3 e(a.p.x - q.p.x, 0, a.p.z - q.p.z); float m = len(e), R = radius(a) + radius(q); if (m < R && m > 1e-3f) { go = go + e * ((1.2f - m / R) / m); if (!q.held && a.p.y > q.p.y) q.v = q.v - e * (9 * sqrtf(std::max(1.f, big)) / m); } }
                float g = len(go); if (g > 1) go = go * (1 / g); a.v = vec3(r.range(-3, 3), r.range(6, 10), r.range(-3, 3)) + go * (7 * sqrtf(std::max(1.f, big))); a.w = vec3(r.range(-9, 9), r.range(-9, 9), r.range(-9, 9)); }
        }
        if (k) end = t + .8f; if (again) { calm = 0; return false; } for (auto& a : b) settle(a); running = false; return true;
    }
    static void settle(Body& a) { const Shape& s = g_shape[a.shape]; int f = upFace(a); vec3 n = qrot(a.q, s.n[f]); a.q = qnorm(qmul(qbetween(n, vec3(0, f < s.low ? -1.f : 1.f, 0)), a.q)); a.p.y = s.rest[f] * a.size; a.v = a.w = vec3(); a.held = false; }
    void begin(int m) { mode = m; G = m == ROLL_HAND ? 34 * clampf(big / 1.32f, .5f, 1.f) : 62; freed.clear(); t = end = 0; calm = saved = 0; running = !b.empty(); for (auto& a : b) a.held = a.tip = false; }
    void toss(Rng& r) {
        // a real throw: from outside the picture in a high arc, down on the near half of the table, and tumbling on across it
        begin(ROLL_HAND); const float u = std::max(.5f, big / 1.32f), start = wall + 5 * u; float side = r.range(0, 2 * PI), best = -1e9f; for (int k = 0; k < 80 && best < 4.2f * u; k++) { float g = r.range(0, 2 * PI), room = 1e9f; if (eye > -9 && cosf(g - eye) > .2f) continue; /* not out of the camera */ for (auto& p : post) for (float e = start; e > -wall * .4f; e -= u) room = std::min(room, len2(mid.x + cosf(g) * e - p.x, mid.z + sinf(g) * e - p.z) - p.y); if (room > best) { best = room; side = g; } }   // not through a tower
        const vec3 from(cosf(side), 0, sinf(side)), across(-from.z, 0, from.x); const int n = (int)b.size(); end = 1.6f;
        for (int i = 0; i < n; i++) {
            Body& a = b[i]; const int row = i / 3, wide = std::min(n - row * 3, 3); const float R = radius(a), h = (10.5f + r.range(-1, 1.5f)) * u + row * 1.1f * u, up = r.range(1, 4.5f) * sqrtf(u), far_ = start + row * 2.6f * u, T = (up + sqrtf(up * up + 2 * G * std::max(.1f, h - R))) / G, v = (far_ - wall * r.range(.15f, .5f)) / T; a.in = false; a.p = mid + from * far_ + across * ((i % 3 - (wide - 1) * .5f) * std::min(2.5f * u, wall * .5f)) + vec3(0, h, 0);
            a.dur = T; a.lift = v * .9f; a.v = from * -v + across * r.range(-2.5f, 2.5f) + vec3(0, up, 0); a.w = cross(vec3(0, 1, 0), a.v) * (.8f / R) + vec3(r.range(-10, 10), r.range(-10, 10), r.range(-10, 10)); a.q = randomQ(r);
            if (a.shape >= ST0 && styleOf(a.shape) == ST_TOP) {   // a teetotum is not thrown: it is set on its point and spun between two fingers
                float low = 0; for (auto& c : g_shape[a.shape].verts) low = std::min(low, c.y); const float g = i * 2.4f + r.range(0, 1), e = n > 1 ? std::min(area * .55f, 1.5f * R * sqrtf((float)n)) : r.range(0, .2f) * area; a.in = true; a.dur = 0; a.q = qaxis(vec3(r.range(-1, 1), 0, r.range(-1, 1)), r.range(0, .06f)); a.p = mid + vec3(cosf(g) * e, -low * a.size + .25f * u, sinf(g) * e);
                a.v = vec3(r.range(-1.2f, 1.2f), 0, r.range(-1.2f, 1.2f)); a.w = vec3(r.range(-1.5f, 1.5f), (r.chance(.5f) ? 1.f : -1.f) * r.range(40, 55), r.range(-1.5f, 1.5f)); end = std::max(end, 2.2f);
            }
        }
    }
    void order(std::vector<int>& o, Rng& r) const { o.resize(b.size()); for (size_t i = 0; i < o.size(); i++) o[i] = (int)i; for (size_t i = o.size(); i > 1; i--) std::swap(o[i - 1], o[r.i((int)i)]); }
    void tower(vec3 drop, float room, Rng& r) { begin(ROLL_TOWER); std::vector<int> o; order(o, r); float at = 0; for (int i : o) { carry(b[i], drop + vec3(r.range(-room, room), 0, r.range(-room, room)), at, .55f, 1.5f, r); at += .3f + .4f * std::max(0.f, radius(b[i]) / 1.32f - 1); } end = at + .6f; }   // a big die needs longer to get out of the way of the next one
    void cupRoll(vec3 at, float R, float H, vec3 pour, Rng& r) {
        begin(ROLL_CUP); cupAt = at; cupR = R; cupH = H; pourAt = pour; pourDir = norm(vec3(pour.x - at.x, 0, pour.z - at.z)); if (len(pourDir) < .5f) pourDir = vec3(-1, 0, 0); std::vector<int> o; order(o, r); int n = (int)o.size(); std::sort(o.begin(), o.end(), [&](int i, int j) { return b[i].size > b[j].size; });
        for (int i = 0; i < n; i++) { Body& a = b[o[i]]; float g = i * 2.4f, e = std::max(0.f, R * .8f - radius(a)) * (i % 3 == 0 ? .25f : .9f); carry(a, at + vec3(cosf(g) * e, H + big * 1.1f, sinf(g) * e), i * .14f, .45f, 1.f, r); } shake = n * .14f + .75f; end = cupEnd = shake + SHAKE + CARRY + TILT + HOLD + BACK;
    }
    void start(const Stage& g, int how, Rng& r) {
        if (how == ROLL_TOWER && g.tower >= 0) tower(g.drop, std::max(0.f, TW_X * g.grp[g.tower].wide * g.grp[g.tower].scale - g.big) * .6f, r);
        else if (how == ROLL_CUP && g.cup >= 0) { vec3 d(g.cupAt.x - mid.x, 0, g.cupAt.z - mid.z); float l = std::max(.1f, len(d)), out = std::min(g.area * .3f, l - 2.3f * g.cupR - g.cupH * .65f); cupRoll(g.cupAt + vec3(0, g.cupY0, 0), g.cupR, g.cupH, mid + d * (out / l), r); }   // poured well away from where the cup goes back to
        else toss(r);
    }
    static void faceUp(Body& a, int f, float yaw) { const Shape& s = g_shape[a.shape]; quat q = qbetween(s.n[f], vec3(0, f < s.low ? -1.f : 1.f, 0)); vec3 up = qrot(q, s.up[f]); float a0 = atan2f(up.x, up.z); a.q = qnorm(qmul(qaxis(vec3(0, 1, 0), PI - a0 + yaw), q)); a.p.y = s.rest[f] * a.size; }
    void lineUp(const std::vector<vec3>& spot) {   // highest number up, turned toward the camera
        Rng r(5); for (size_t i = 0; i < b.size(); i++) { Body& a = b[i]; const Shape& s = g_shape[a.shape]; int f = 0; const std::vector<int>& num = a.spin ? s.spin : s.num; for (int g = 0; g < s.sides; g++) if (num[g] > num[f]) f = g; a.v = a.w = vec3(); a.held = false; a.in = true; a.p = mid + (i < spot.size() ? spot[i] : vec3()); faceUp(a, f, r.range(-.3f, .3f)); } running = false;
    }
    void use(const Stage& g) {   // bump into what is on the table
        ground = FLOOR[g.floor]; wall = g.wall; area = g.area; big = g.big; lo = g.lo; hi = g.hi; post.clear(); for (auto& q : g.grp) if (q.def != g.tray || q.def < 0) post.push_back(vec3(q.c.x, q.foot, q.c.z)); sol.clear(); cup.clear(); mid = vec3(); for (int k = 0; k < (int)g.grp.size(); k++) for (int i = g.grp[k].first; i < g.grp[k].first + g.grp[k].n; i++) if (!(g.part[i].flags & PF_DECOR)) (k == g.cup ? cup : sol).push_back(g.part[i]); if (g.tray >= 0) for (auto& q : g.grp) if (q.def == g.tray) mid = q.at;
    }
};
