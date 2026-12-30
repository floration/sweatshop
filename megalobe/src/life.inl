// life.inl - part of struct Scene: what people do with their day. Every act has its place in the city (City::act); what it looks like
// right now is only a sum of the time, so nothing has to be remembered, except which pigeons were frightened, and when.
struct Cue { int e; float g, rate; }; std::vector<Cue> cue; // what is to be heard of it
std::vector<std::pair<u32, float>> scared; float lifeT = 0, lifeWas = 0;

static u32 cloth(u32 h) { static const u32 C[] = { 0x8a2f2a, 0x2f4f7a, 0xd8d2c4, 0x2a2d33, 0x5a6b4a, 0xc89a3a, 0x6a4a6a, 0x3a7a80, 0x9a6a4a, 0x7a8088, 0xb85a3a, 0x40506a }; return C[h % 12]; }
static int crew(int who, int pose) { return M_CREW + who * 8 + pose; }
static vec3 to(const Act& a, float right, float ahead, float up = 0) { return a.p + dirFrom(a.yaw, 0) * ahead + cross(dirFrom(a.yaw, 0), UP) * right + UP * up; }
bool beat(float T, float phase) const { return floorf((lifeT + phase) / T) != floorf((lifeWas + phase) / T); }
void hear(int e, vec3 p, float g, float R, float rate = 1) { const float q = 1 - len(p - eye) / R; if (q > 0 && cue.size() < 8) { Cue c = { e, g * q * q, rate }; cue.push_back(c); } }
void body(int who, int pose, vec3 p, float yaw, u32 h) { add(crew(who, pose), p, yaw, rgb(cloth(h)), .5f); }
static float bit(u32 h, int k) { return hf(h & 0xffff, k, 71); }
static int anyone(u32 h) { return (h >> 5) & 3; }
void stride(int who, vec3 p, float yaw, float way, u32 h) { body(who, 1 + (ifloor(way / .62f) & 1), p, yaw, h); }

// back and forth along the sidewalk, or only a few steps where there is none
void pace(const Act& a, float v, float t, vec3& p, float& yaw, float& way) const {
    const float x = a.p.x - floorf(a.p.x / CELL) * CELL, z = a.p.z - floorf(a.p.z / CELL) * CELL; const bool alongZ = x < 10 || x > 86, side = alongZ || z < 10 || z > 86; const float L = side ? 32.f : 4.f; way = t * v + bit(a.h, 1) * 200; const float u = fmodf(way, 4 * L), s = u < 2 * L ? u - L : 3 * L - u, d = u < 2 * L ? 1.f : -1.f; vec3 dir = alongZ ? V(0, 0, 1) : V(1, 0, 0);
    if (side) { p = a.p; const float in = 8.15f; if (alongZ) p.x += x < 10 ? in - x : 96 - in - x; else p.z += z < 10 ? in - z : 96 - in - z; } else p = a.p; p += dir * s; yaw = yawOf(dir * d);
}
void ballGame(const Act& a, float t) { // the hoops are 13.9 m from the middle, 3 m up
    const float T = 7, w = t / T + bit(a.h, 1) * 50; const int n = ifloor(w); const float u = (w - n) * T; const int men = 4 + (a.h >> 3) % 3; const vec3 ax = V(1, 0, 0), az = V(0, 0, 1);
    auto side = [&](int k) { return (k / 3) & 1 ? 1.f : -1.f; }; auto who = [&](int k) { return (int)(hf(k, a.h & 1023, 72) * (men - .01f)); };
    auto spot = [&](int i, int k) { const u32 h = hs3(a.h, i, k); const float s = side(k), r = i == who(k) ? 4.2f + 3.2f * bit(h, 1) : 2.2f + 6.5f * bit(h, 1), c = (i - (men - 1) * .5f) * 2.4f / men + .3f * bit(h, 2); return a.p + ax * (s * (13.9f - r * cosf(c * .95f))) + az * clampf(r * sinf(c * .95f) * 1.25f, -6.8f, 6.8f); };
    const vec3 rim = a.p + ax * (side(n) * 13.9f) + UP * 3.05f; const int s0 = who(n), s1 = who(n + 1); const bool in = bit(hs3(a.h, n, 3), 1) < .6f; vec3 ball;
    for (int i = 0; i < men; i++) {
        const vec3 A = spot(i, n), B = spot(i, n + 1); const float g0 = 2.3f + .5f * i / men, k = clampf((u - g0) / (6.7f - g0), 0, 1); vec3 p = mix(A, B, k); const bool go = k > 0 && k < 1 && len(B - A) > .4f; const vec3 look_ = go ? B - A : rim - p; const float yaw = yawOf(flat(look_)); int pose = Q_STAND_; if (go) pose = 1 + (ifloor(k * len(B - A) / .62f) & 1); else if (i == s0 && u > .95f && u < 1.8f) pose = Q_CHEER_, p.y += .35f * sinf(PI * clampf((u - .95f) / .6f, 0, 1)); else if (i != s0 && (i + n) % 3 == 0 && u > 1.1f && u < 2) pose = Q_CHEER_;
        body(i == 0 ? 2 : i & 1, pose, p, yaw, i & 1 ? 0 : 1 + i);
    }
    const vec3 A = spot(s0, n), f = norm(flat(rim - A)); const float hop = fabsf(sinf(u * 5.2f));
    if (u < .95f) ball = A + f * .5f + cross(f, UP) * .32f + UP * (.05f + .8f * hop); else if (u < 1.2f) ball = A + f * .1f + UP * (.95f + 1.0f * (u - .95f) / .25f + .12f); else if (u < 2.3f) { const float k = (u - 1.2f) / 1.1f; const vec3 e = in ? rim : rim + az * .32f + UP * .1f; ball = mix(A + UP * 2.05f + f * .1f, e, k) + UP * (4 * k * (1 - k) * 1.7f); }
    else { const vec3 e = in ? rim : rim + az * .32f, B = spot(s1, n + 1), g = norm(flat(a.p + ax * (side(n + 1) * 13.9f) - B)), hand = B + g * .5f + cross(g, UP) * .32f; const float q = clampf((u - 2.9f) / 4.1f, 0, 1); if (u < 2.9f) { const float k = (u - 2.3f) / .6f; ball = e; ball.y = lerpf(e.y, a.p.y + .02f, k * k); } else { ball = mix(V(e.x, a.p.y, e.z), hand, q); ball.y = a.p.y + .02f + fabsf(sinf(q * PI * 6)) * lerpf(1.5f, .75f, q); } }
    add(M_BALL, ball, t * 3, V(1, 1, 1), .5f); if (u > 2.9f ? beat(.68f, 0) : u < .95f && beat(.6f, 0)) hear(E_BOUNCE, a.p, .5f, 75, .95f + .1f * bit(n, 4));
}
void music(const Act& a, float t) { // chords one can live with, picked one string after the other
    static const int CH[4][4] = { { 0, 7, 12, 16 }, { -3, 4, 12, 16 }, { -7, 0, 9, 12 }, { -5, 2, 7, 14 } }; body(a.h >> 7 & 1 ? 0 : 3, Q_GUITAR_, a.p, a.yaw + .07f * sinf(t * 1.6f), a.h >> 8);
    if (beat(.27f, 0)) { const int n = ifloor(lifeT / .27f), k = n / 8 % 4; static const int UP_[8] = { 0, 2, 3, 2, 1, 2, 3, 1 }; if (n % 32 != 31) hear(E_PLUCK, a.p, .34f, 60, powf(2, (CH[k][UP_[n % 8]] + (int)(a.h % 5) - 2) / 12.f)); }
    const int n = 2 + (a.h >> 11) % 4; for (int k = 0; k < n; k++) { const u32 h = hs3(a.h, k, 5); const float b = (k - (n - 1) * .5f) * .55f, R = 2.0f + .5f * (k & 1); const vec3 p = to(a, sinf(b) * R * 1.3f, cosf(b) * R); body(anyone(h), hf(ifloor(t / 6 + k * .37f), k, 74) < .12f ? Q_CHEER_ : Q_STAND_, p, yawOf(a.p - p) + .05f * sinf(t * 2.1f + k), h >> 8); }
}
void dance(const Act& a, float t) {
    add(M_BOOMBOX, a.p, a.yaw, V(1, 1, 1), .5f); const float B = .52f; if (beat(B, 0)) hear(E_KICK, a.p, .40f, 65); if (beat(B, B * .5f)) hear(E_HAT, a.p, .16f, 45);
    for (int k = 0; k < 2; k++) { const int n = ifloor(t / B + k * 4), m = n / 8 % 3; const float f = t / B - floorf(t / B); static const int P[3][4] = { { 1, 0, 2, 0 }, { 4, 0, 4, 1 }, { 1, 2, 5, 4 } }; const vec3 p = to(a, k ? .9f : -.9f, 1.6f + .3f * sinf(t * .9f + k * 2), .06f * fabsf(sinf(PI * f))); body(2 - k, P[m][n & 3], p, a.yaw + PI + (m == 2 ? t * 4.f : .5f * sinf(t * 3 + k)), a.h >> (6 + k * 4)); }
    for (int k = 0; k < 3; k++) { const float b = (k - 1) * .9f; const vec3 p = to(a, sinf(b) * 3.2f, 1.2f + cosf(b) * 2.4f); body((a.h >> (k * 2)) & 3, Q_STAND_, p, yawOf(a.p - p), a.h >> (k * 3)); }
}
void pigeons(const Act& a, float t) {
    float since = 1e9f; for (auto& s : scared) if (s.first == a.h) since = t - s.second; if (since > 26 && page == PG_PLAY && len(a.p - eye) < 5.5f) { scared.erase(std::remove_if(scared.begin(), scared.end(), [&](const std::pair<u32, float>& s) { return s.first == a.h || t - s.second > 60; }), scared.end()); scared.push_back({ a.h, t }); since = 0; hear(E_WINGS, a.p, .7f, 30); }
    const int n = 6 + a.h % 6; for (int k = 0; k < n; k++) { const float b = 6.28f * bit(a.h, k * 3 + 1), r = .25f + 1.2f * bit(a.h, k * 3 + 2), w = t * .22f + bit(a.h, k * 3 + 3) * 9; const vec3 home = a.p + V(cosf(b), 0, sinf(b)) * r + V(sinf(w), 0, cosf(w * 1.3f)) * .22f; const float yaw = b * 3 + 1.2f * sinf(w * 1.7f);
        const float up = since < 5 ? since : since < 26 ? tmax(0.f, 26 - since) : 0; if (up > 5) continue; // away over the roofs
        if (up > 0) { const float o = b + .4f * sinf((float)k); const vec3 d = V(cosf(o), 0, sinf(o)); add((int)(t * 11 + k) & 1 ? M_BIRD : M_BIRD_B, home + d * (up * up * 1.1f) + UP * (up * 2.2f + up * up * .5f), yawOf(d * (since < 6 ? 1.f : -1.f)), V(.42f, .44f, .52f), .5f, 0, 0, .55f); }
        else add(M_PIGEON + (fmodf(t * 1.6f + k * .37f, 3) < 1.5f ? (int)(t * 5 + k) & 1 : 0), home, yaw, V(1, 1, 1), .5f); }
}
void act(const Act& a, float t) {
    const u32 h = a.h; const float ph = bit(h, 9) * 40, tt = t + ph;
    switch (a.kind) {
    case A_TALK: { const int n = 2 + (h >> 4) % 3 / 2; for (int k = 0; k < n; k++) { const float b = a.yaw + k * 2 * PI / n; const vec3 p = a.p + dirFrom(b, 0) * .68f; const bool says = ifloor(tt / 3.7f) % n == k; body((h >> (k * 2 + 7)) & 3, says && fmodf(tt, 1.9f) < .8f ? Q_POINT_ : Q_STAND_, p, wrapAngle(b + PI) + .09f * sinf(tt * 1.3f + k * 2), h >> (k * 4)); } break; }
    case A_SIT: body(anyone(h), Q_SIT_, a.p, a.yaw, h >> 9); break;
    case A_BALL: ballGame(a, t); break;
    case A_KIDS: for (int k = 0; k < 3 + (int)(h % 2); k++) { const float w = tt * .85f - k * .55f + .12f * sinf(tt * 1.7f + k); const vec3 p = a.p + V(cosf(w) * 2.6f, 0, sinf(w * 2) * 1.35f), d = V(-sinf(w) * 2.6f, 0, 2.7f * cosf(w * 2)); add(M_KID_A + (ifloor(tt * 5 + k) & 1), p + UP * (.05f * fabsf(sinf(tt * 8 + k))), yawOf(d), rgb(cloth((h >> 5) + k * 5)), .5f); } break;
    case A_FIRE: { const float f = 1 + .15f * sinf(tt * 13) * sinf(tt * 7.3f); add(M_FIRE + (ifloor(tt * 8) & 1), a.p + UP * .8f, ifloor(tt * 8) * 1.57f, V(1, .34f, .06f) * (1.5f * f), 0, 0, 0, f); if (len(a.p - eye) < 130) for (int k = 0; k < 5; k++) { const float u = fmodf(tt / 4 + k / 5.f, 1); add(M_PUFF, a.p + V(u * u * 1.1f, 1.7f + 3.6f * u, u * .4f), k * 2.4f, V(.24f, .23f, .22f), .5f, 0, 0, (.05f + .16f * u) * (1 - smooth(.7f, 1, u))); } const int n = 2 + h % 3; for (int k = 0; k < n; k++) { const float b = a.yaw + k * 6.283f / n + bit(h, k); const vec3 p = a.p + dirFrom(b, 0) * 1.22f; body(k == 0 ? 2 : (h >> (k * 3)) & 3, fmodf(tt + k * 5, 11) < 8 ? Q_POINT_ : Q_STAND_, p, wrapAngle(b + PI), h >> (k * 4 + 2)); } break; }
    case A_MUSIC: music(a, t); break;
    case A_DANCE: dance(a, t); break;
    case A_SPRAY: { const float x = .9f * sinf(tt * .21f) + .25f * sinf(tt * .9f); const bool on = fmodf(tt, 2.6f) < 1.7f; body(2, Q_SPRAY_, to(a, x, .12f), a.yaw, 3); if (on) add(M_PUFF, to(a, x + .3f, .98f, 1.36f), tt, rgb(0xe03878), .5f, 0, 0, .025f + .012f * sinf(tt * 30)); if (beat(2.6f, ph)) hear(E_SPRAY, a.p, .35f, 30); body(2, Q_STAND_, to(a, 2.2f, -.7f), a.yaw + PI + 1.1f * sinf(tt * .4f), 7); break; }
    case A_DOORMAN: add(crew(3, fmodf(tt, 19) < 2.2f ? Q_POINT_ : Q_STAND_), a.p, a.yaw + .1f * sinf(tt * .3f), rgb(0x7a1c24), .5f); break;
    case A_DOG: { vec3 p; float yaw, way; pace(a, 1.15f, tt, p, yaw, way); stride(anyone(h), p, yaw, way, h >> 6); const vec3 f = dirFrom(yaw, 0), r = cross(f, UP), q = p + f * (1.15f + .12f * sinf(tt * 1.1f)) + r * (.42f + .1f * sinf(tt * .7f)); static const u32 FUR[] = { 0x7a5230, 0xd8c8a8, 0x26221f, 0xa8a29a }; add(M_DOG + (ifloor(way / .3f) & 1), q, yaw + .15f * sinf(tt * .8f), rgb(FUR[h >> 12 & 3]), .5f); const vec3 A = p + r * .31f + UP * .82f, D = q - f * .32f + UP * .62f - A; add(M_WEB, A, yawOf(D), V(1, 1, 1), .5f, asinf(clampf(D.y / tmax(.1f, len(D)), -1, 1)), 0, len(D) / .96f); if (beat(19 + h % 13, ph)) hear(E_BARK, q, .5f, 90, .8f + .5f * bit(h, 6)); break; }
    case A_JOG: { vec3 p; float yaw, way; const float x = fmodf(a.p.x, CELL), z = fmodf(a.p.z, CELL); if (x > 10 && x < 86 && z > 10 && z < 86) { const float R = 6.2f, w = tt * 2.8f / R; way = tt * 2.8f; p = a.p + V(cosf(w), 0, sinf(w)) * R; yaw = yawOf(V(-sinf(w), 0, cosf(w))); } else pace(a, 2.9f, tt, p, yaw, way); body(h >> 4 & 1, 1 + (ifloor(way / .95f) & 1), p + UP * (.06f * fabsf(sinf(way / .95f * PI))), yaw, h >> 6); break; }
    case A_SKATE: for (int k = 0; k < 2; k++) { const float w = tt * .42f + k * PI; const vec3 d = V(6.f * .42f * cosf(w), 0, 2 * 4.f * .42f * cosf(2 * w)); vec3 p = a.p + V(6.f * sinf(w), 0, 4.f * sinf(2 * w)); const float j = fmodf(tt + k * 3.1f, 6.3f), up = j < .7f ? 1.6f * j * (.7f - j) * 4 * .5f : 0; p.y += up; const float yaw = yawOf(d); add(M_DECK, p, yaw, V(1, 1, 1), .5f, j < .35f ? .3f * sinf(j / .35f * PI) : 0); body(2, up > .05f ? Q_CHEER_ : Q_STAND_, p + UP * .18f, yaw + PI / 2, h >> (k * 5)); if (beat(6.3f, ph + k * 3.1f)) hear(E_LAND, p, .25f, 40, 1.6f); } break;
    case A_SUN: add(M_SUNNED, a.p, a.yaw, rgb(cloth(h >> 6)), .5f); break;
    case A_SWIM: { const float L = 6, v = .8f, u = fmodf(tt * v, 4 * L), s = u < 2 * L ? u - L : 3 * L - u; add(M_SWIMMER + (ifloor(tt * 1.7f) & 1), a.p + V(s, .09f + .02f * sinf(tt * 3), 0), u < 2 * L ? PI / 2 : -PI / 2, rgb(cloth(h >> 6)), .5f); break; }
    case A_VEND: { body(h >> 9 & 1, fmodf(tt, 7) < 1.2f ? Q_POINT_ : Q_STAND_, to(a, 0, -.95f), a.yaw, h >> 4); const float u = fmodf(tt, 23); if (u < 15) body((h >> 5) & 3, u > 11 ? Q_POINT_ : Q_STAND_, to(a, .3f, 1.2f), a.yaw + PI, h >> 10); break; }
    case A_PIGEONS: pigeons(a, t); break;
    case A_WAIT: { const int n = 1 + h % 3; for (int k = 0; k < n; k++) { const float x = (k - (n - 1) * .5f) * .95f; body((h >> (k * 2)) & 3, Q_STAND_, to(a, x, .25f), a.yaw + .5f * sinf(tt * .23f + k * 2), h >> (k * 3 + 6)); } break; }
    }
}
void cyclist(int i, int j, float t) { // four blocks down on the right, and back up again
    if (C.wj(j) % 4 || i <= 0 || j + 4 > GZ) return; const u32 h = hs3(C.wi(i), C.wj(j), 81); if (h % 3 == 0) return; for (int k = 0; k < 4; k++) if (!C.open(true, i, j + k)) return;
    const float L = 4 * CELL - 40, R = 3.35f, turn = PI * R, all = 2 * (L + turn), v = 5.2f + 1.6f * bit(h, 1); const float s = fmodf(t * v + bit(h, 2) * all, all), x0 = i * CELL, z0 = j * CELL + 20.f; vec3 p; float yaw;
    if (s < L) p = V(x0 - R, 0, z0 + s), yaw = PI; else if (s < L + turn) { const float a = (s - L) / R; p = V(x0 - cosf(a) * R, 0, z0 + L + sinf(a) * R); yaw = yawOf(V(sinf(a), 0, cosf(a))); } else if (s < 2 * L + turn) p = V(x0 + R, 0, z0 + L - (s - L - turn)), yaw = 0; else { const float a = (s - 2 * L - turn) / R; p = V(x0 + cosf(a) * R, 0, z0 - sinf(a) * R); yaw = yawOf(V(-sinf(a), 0, -cosf(a))); }
    if (len(p - eye) < 220) { static const u32 K[] = { 0xe87020, 0x20a878, 0xd03050, 0x2878c8 }; add(M_CYCLIST + (ifloor(t * 2.6f) & 1), p, yaw, rgb(K[h >> 8 & 3]), .5f); }
}
void living(float t) {
    lifeWas = lifeT; lifeT = t; if (lifeT - lifeWas > .5f || lifeT < lifeWas) lifeWas = lifeT; if (eye.y > 260) return; const int ci = ifloor(eye.x / CELL), cj = ifloor(eye.z / CELL);
    for (int j = tmax(0, cj - 3); j <= tmin(GZ - 1, cj + 3); j++) for (int i = tmax(0, ci - 3); i <= tmin(GX - 1, ci + 3); i++) {
        for (const Act& a : C.act[j][i]) if (len(a.p - eye) < 210) act(a, t);
        for (int k = 0; k < 3; k++) { const u32 h = hs3(C.wi(i), C.wj(j) * 3 + k, 83); if (h % 100 >= 13 || !C.open(true, i, j)) continue; const vec3 p = V(i * CELL + 2.f, .1f, j * CELL + 16 + 32.f * k); if (len(p - eye) > 260) continue; for (int q = 0; q < 8; q++) { const float u = fmodf(t / 5 + q / 8.f, 1); add(M_PUFF, p + V(u * u * 2.2f + .2f * sinf(q * 2.f), 4.6f * u * (1.6f - .6f * u), .8f * u * sinf(q * 4.f)), q * 2.4f + t * .1f, V(.80f, .80f, .78f), .5f, 0, 0, (.05f + .30f * u) * (1 - smooth(.6f, 1, u))); } }
    }
    for (int j = tmax(0, cj - 6); j <= tmin(GZ - 1, cj + 3); j++) for (int i = tmax(0, ci - 2); i <= tmin(GX - 1, ci + 3); i++) cyclist(i, j, t);
    const int n = ifloor(t / 1.7f); if (beat(1.7f, 0) && eye.x > 0 && eye.z > 0 && eye.x < CITY_X && eye.z < CITY_Z) { const float q = hf(n, 3, 84), far_ = expf(-eye.y / 90) * (.4f + .6f * hf(n, 4, 84)); const int z = C.quarterOf(tmin(GX - 1, ci), tmin(GZ - 1, cj)); if (q < .16f && z < 3) { Cue c = { E_HORN, .055f * far_, .72f + .5f * hf(n, 5, 84) }; cue.push_back(c); } else if (q > .93f && z >= 0) { Cue c = { E_BARK, .10f * far_, .7f + .6f * hf(n, 6, 84) }; cue.push_back(c); } } // somebody, somewhere
}
