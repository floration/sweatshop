// swamp.inc - included inside struct Game: the puddles of the swamp. Who makes rings in them, the logs that float on them, and the panel on F1 that turns every knob of the water.
// The waves themselves are drawn by shaders\swamp.glsl; the same sums are down here once more, so the logs lie on exactly the water one sees.
static constexpr int RIPS = 40, LOGS = 9; enum Knobs { KN_SPEED, KN_RADIUS, KN_HIGH, KN_DAMP, KN_MIRROR, KN_BEND, KN_ROUGH, KN_WAVES, KN_MUD, KN_SHINE, KNOBS };
struct Knob { const char* name; float lo, hi, def; const char* unit; };
static const Knob& knob(int i) { static const Knob K[KNOBS] = { { "Wave speed", 0, 3, 1, "" }, { "Ripple radius", 0.5f, 8, 3.2f, " m" }, { "Ripple amplitude", 0, 3, 1, "" }, { "Ripple damping", 0.1f, 4, 1.1f, "" }, { "Reflection strength", 0, 1.5f, 0.75f, "" }, { "Refraction strength", 0, 3, 1, "" }, { "Surface distortion", 0, 3, 1, "" }, { "Wave height", 0, 3, 1, "" }, { "Muddiness", 0, 3, 1, "" }, { "Highlights", 0, 3, 1, "" } }; return K[i]; }
float knobs[KNOBS] = { 1, 3.2f, 1, 1.1f, 0.75f, 1, 1, 1, 1, 1 }; bool devOn = false; int devGrab = -1;
struct Rip { float x, z, age, k; } rips[RIPS] = {}; float poolT = 0, ripWay = 0, dropIn = 0, gasIn = 2, standIn = 1, plopIn = 0; int footSide = 0; vec3 wadeAt = { 0, 0, 0 };
struct Log { vec3 p; float yaw, vx, vz, spin, vy, pitch, roll, wait; } logs[LOGS] = {}; int logN = 0, mLog = 0; static constexpr float LOG_L = 1.12f, LOG_R = 0.17f;      // half its length without the ends, and how thick

// how deep the puddle is here, 0 where there is none
float wetAt(float x, float z) const { return placeOf(V(x, 0, z)) != P_SWAMP || P->field(x, z, 2) <= 0 ? 0.0f : tmax(0.0f, SWAMP_Y - P->ground(x, z)); }
bool wading() const { return !inside && pos.y < SWAMP_Y && wetAt(pos.x, pos.z) > 0.03f; }
// how high the water stands above its level: long waves, and every ring that passes
float waveAt(float x, float z) const {
    static const float D[5][2] = { { 0.86f, 0.51f }, { -0.42f, 0.91f }, { 0.24f, -0.97f }, { -0.95f, -0.31f }, { 0.62f, 0.78f } }, K[5][3] = { { 1.1f, 1.0f, 0.0150f }, { 1.9f, 1.45f, 0.0105f }, { 3.3f, 2.1f, 0.0062f }, { 5.2f, 2.9f, 0.0034f }, { 8.3f, 3.9f, 0.0019f } };
    const float deep = wetAt(x, z), calm = smooth(0.0f, 0.13f, deep) * knobs[KN_WAVES], R = knobs[KN_RADIUS]; float h = 0, s = 0; for (int i = 0; i < 5; i++) h += sinf((D[i][0] * x + D[i][1] * z) * K[i][0] + poolT * K[i][1] + i * 1.7f) * K[i][2] * calm;
    for (const Rip& q : rips) { if (q.k <= 0) continue; const float dx = x - q.x, dz = z - q.z, l = sqrtf(dx * dx + dz * dz + 0.02f), e = 1.15f * q.age - l; if (e < -0.55f || l > R) continue; s += q.k * 0.046f * expf(-knobs[KN_DAMP] * q.age) / sqrtf(0.35f + l) * (1 - smooth(R * 0.55f, R, l)) * smooth(0.0f, 0.10f, q.age) * (e < 0 ? expf(-e * e * 14) : expf(-e * 1.5f)) * sinf(10.5f / (1 + 0.22f * q.age) * e); }
    return h + 0.12f * tanhf(s * knobs[KN_HIGH] * (0.30f + 0.70f * smooth(0.0f, 0.09f, deep)) / 0.12f);
}
// a new ring; when all places are taken the weakest one goes
void addRip(float x, float z, float k) { if (k <= 0 || wetAt(x, z) <= 0.01f) return; int to = 0; float least = 1e9f; for (int i = 0; i < RIPS; i++) { const float e = rips[i].k * expf(-knobs[KN_DAMP] * rips[i].age); if (e < least) { least = e; to = i; } } if (least < k) rips[to] = { x, z, 0, k }; }
int ringsNow() const { int n = 0; for (const Rip& q : rips) n += q.k > 0; return n; }
static vec3 muddy() { return V(0.34f, 0.30f, 0.17f); }
void splash(vec3 p, float k) { p.y = SWAMP_Y + 0.03f; addRip(p.x, p.z, k); puff(p, muddy(), (int)(2 + 7 * k), 0.5f + 1.1f * k, 2.5f + 1.8f * k); }
void footSplash() {      // a heel lands in the water
    footSide ^= 1; const float s = footSide ? 0.11f : -0.11f, v = clampf(speed / 4.1f, 0, 1); const vec3 p = pos + dirOf(yaw) * (0.10f + 0.12f * v) + V(cosf(yaw), 0, -sinf(yaw)) * s; splash(p, 0.42f + 0.58f * v); play(S_SPLASH, 0.10f + 0.34f * v, rnd(0.88f, 1.12f)); }

// ------------------------------------------------------------------ the logs
bool floats(const vec3& p, float yaw_) const { const vec3 d = V(cosf(yaw_), 0, -sinf(yaw_)); for (float k : { -1.0f, -0.5f, 0.0f, 0.5f, 1.0f }) { const vec3 q = p + d * (k * LOG_L); if (wetAt(q.x, q.z) < 0.10f || swl::roadAt(q.x, q.z - 8000) < 1.35f) return false; } return true; }      // not through the boardwalks
bool hitsThing(const vec3& p, float yaw_) const { const vec3 d = V(cosf(yaw_), 0, -sinf(yaw_)); for (int i = P->instOf[P_SWAMP][0]; i < P->instOf[P_SWAMP][1]; i++) { const InstDef& q = P->inst[i]; if (q.rad <= 0) continue; const float a = clampf((q.x - p.x) * d.x + (q.z - p.z) * d.z, -LOG_L, LOG_L); if (hypotf(q.x - p.x - d.x * a, q.z - p.z - d.z * a) < q.rad + LOG_R + 0.05f) return true; } return false; }
void logsInit() {
    mLog = P->model("driftlog"); logN = 0; u32 r = 4242; const Grid& G = P->grids[P_SWAMP - 1]; for (int n = 0; n < 60000 && logN < LOGS; n++) { Log g = {}; g.p = V(G.x0 + rnd01(r) * (G.nx - 1) * G.step, SWAMP_Y, G.z0 + rnd01(r) * (G.nz - 1) * G.step); g.yaw = rnd01(r) * 2 * PI; if (wetAt(g.p.x, g.p.z) < 0.16f || !floats(g.p, g.yaw) || hitsThing(g.p, g.yaw)) continue; bool ok = true; for (int i = 0; i < logN; i++) ok = ok && dist2(logs[i].p, g.p) > 7; if (ok) logs[logN++] = g; }
    LOG("swamp: %d logs afloat", logN);
}
void updateLogs(float dt) {
    for (int i = 0; i < logN; i++) {
        Log& g = logs[i]; const vec3 d = V(cosf(g.yaw), 0, -sinf(g.yaw)), a = g.p + d * LOG_L, b = g.p - d * LOG_L; const float ha = waveAt(a.x, a.z), hb = waveAt(b.x, b.z), hm = waveAt(g.p.x, g.p.z), t = time * 0.11f + i * 2.1f;
        g.vy += ((SWAMP_Y + (ha + hb + hm) / 3 - g.p.y) * 60 - g.vy * 5) * dt; g.p.y += g.vy * dt; g.pitch = damp(g.pitch, clampf((ha - hb) / (2 * LOG_L), -0.15f, 0.15f), 6, dt); const vec3 s = V(-d.z, 0, d.x); g.roll = damp(g.roll, clampf((waveAt(g.p.x + s.x * 0.3f, g.p.z + s.z * 0.3f) - waveAt(g.p.x - s.x * 0.3f, g.p.z - s.z * 0.3f)) * 3, -0.3f, 0.3f) + clampf(g.vx * s.x + g.vz * s.z, -0.5f, 0.5f) * 0.5f, 4, dt);
        g.vx += 0.022f * cosf(t) * dt; g.vz += 0.022f * sinf(t * 1.3f) * dt;
        if (!inside) {      // somebody wades into it: it gives way, and when it cannot, the one who pushes has to
            const float k = clampf((pos.x - g.p.x) * d.x + (pos.z - g.p.z) * d.z, -LOG_L, LOG_L); const vec3 q = g.p + d * k; float nx = pos.x - q.x, nz = pos.z - q.z, l = hypotf(nx, nz), R = LOG_R + 0.24f; if (l < R && pos.y < SWAMP_Y + 0.4f && act != A_LEAVE) { if (l < 0.01f) { nx = s.x; nz = s.z; l = 1; } nx /= l; nz /= l; const float in = R - l; const vec3 t2 = g.p - V(nx, 0, nz) * (in * 0.75f); if (floats(t2, g.yaw) && !hitsThing(t2, g.yaw)) { g.p.x = t2.x; g.p.z = t2.z; step(pos, V(nx, 0, nz) * (in * 0.25f), false); } else step(pos, V(nx, 0, nz) * in, false); const float v = 0.45f * tmin(speed, 3.0f), was = -(g.vx * nx + g.vz * nz); if (was < v) { g.vx -= nx * (v - was); g.vz -= nz * (v - was); if (g.wait <= 0 && speed > 1) { splash(q, 0.7f); play(S_WOOD, 0.35f, 0.7f); g.wait = 0.5f; } } const float side_ = nx * s.x + nz * s.z; g.spin = clampf(g.spin + side_ * k * 2.2f * dt * tmax(speed, 0.5f), -0.8f, 0.8f); }
        }
        const float dr = expf(-0.7f * dt); g.vx *= dr; g.vz *= dr; g.spin *= expf(-0.9f * dt); const vec3 to = g.p + V(g.vx, 0, g.vz) * dt; const float ty = g.yaw + g.spin * dt; if (floats(to, ty) && !hitsThing(to, ty)) { g.p.x = to.x; g.p.z = to.z; g.yaw = ty; } else { g.vx *= -0.35f; g.vz *= -0.35f; g.spin *= -0.35f; }
        const float v = hypotf(g.vx, g.vz) + fabsf(g.spin) * 0.6f; if ((g.wait -= dt) <= 0) { const vec3 e = g.vx * d.x + g.vz * d.z > 0 ? a : b; addRip(e.x, e.z, clampf(0.10f + v * 0.7f, 0, 0.6f)); g.wait = v > 0.12f ? 0.38f : rnd(1.6f, 3.4f); }
    }
}
Mat logMat(const Log& g) const { return mT(g.p) * mY(g.yaw) * mZ(g.pitch) * mX(g.roll); }

// ------------------------------------------------------------------ every moment
void updateSwamp(float dt) {
    const float run_ = dt * knobs[KN_SPEED]; poolT += run_; for (Rip& q : rips) if (q.k > 0) { q.age += tmax(run_, dt * 0.05f); if (q.age * 1.15f > knobs[KN_RADIUS] + 4 || q.k * expf(-knobs[KN_DAMP] * q.age) < 0.004f) q.k = 0; }
    if (inside || isIsle(pos) != P_SWAMP) { for (Rip& q : rips) q.k = 0; return; } updateLogs(dt); const bool wet_ = wading() && act != A_LEAVE;
    if (wet_) { const float way = tmin(dist2(pos, wadeAt), 1.0f); if (biking) { ripWay += way; if (ripWay > 0.42f) { ripWay = 0; splash(pos + dirOf(yaw) * 0.45f, 0.8f); play(S_SPLASH, 0.22f, rnd(1.1f, 1.3f)); } } else ripWay = 0; if (speed < 0.1f && act != A_NONE && act != A_SHOW) { if ((standIn -= dt) < 0) { standIn = 0.45f; addRip(pos.x + rnd(-0.2f, 0.2f), pos.z + rnd(-0.2f, 0.2f), 0.35f); } } else if (speed < 0.1f && (standIn -= dt) < 0) { standIn = rnd(1.3f, 2.2f); addRip(pos.x + rnd(-0.1f, 0.1f), pos.z + rnd(-0.1f, 0.1f), 0.15f); } } wadeAt = pos;
    auto near_ = [&](float R, float deep, vec3& out) { for (int n = 0; n < 12; n++) { const float a = rnd(0, 2 * PI), r = R * sqrtf(rnd()); out = V(pos.x + r * cosf(a), SWAMP_Y, pos.z + r * sinf(a)); if (wetAt(out.x, out.z) > deep) return true; } return false; }; vec3 p;
    if (rainK > 0.2f && (dropIn -= dt) < 0) { dropIn = rnd(0.25f, 0.7f); if (near_(9, 0.05f, p)) addRip(p.x, p.z, rnd(0.12f, 0.24f)); }      // a fat drop off a branch. The many small ones are only painted on
    if ((gasIn -= dt) < 0) { gasIn = rnd(2.5f, 6); if (near_(8, 0.12f, p)) { addRip(p.x, p.z, 0.40f); puff(p, muddy(), 3, 0.35f, 3); playAt(S_NIBBLE, p, 0.35f, rnd(0.5f, 0.7f)); } }      // the mud breathes
}
float topAt(float x, float z) const { return wetAt(x, z) > 0.02f ? SWAMP_Y - 0.01f : P->ground(x, z); }      // what small animals sit on
void fillSwamp(FrameDesc& f) const {
    memset(f.rip, 0, sizeof f.rip); memset(f.body, 0, sizeof f.body); memset(f.pool, 0, sizeof f.pool); if (inside || isIsle(pos) != P_SWAMP) return; int n = 0, m = 0; for (const Rip& q : rips) if (q.k > 0) { f.rip[n][0] = q.x; f.rip[n][1] = q.z; f.rip[n][2] = q.age; f.rip[n++][3] = q.k; } auto body = [&](float x, float z, float r, float k) { if (m >= 8) return; f.body[m][0] = x; f.body[m][1] = z; f.body[m][2] = r; f.body[m++][3] = k; };
    if (wading()) body(pos.x, pos.z, 0.17f, 0.45f + 0.35f * tmin(speed, 4.0f)); std::vector<int> o; for (int i = 0; i < logN; i++) o.push_back(i); std::sort(o.begin(), o.end(), [&](int a, int b) { return dist2(logs[a].p, pos) < dist2(logs[b].p, pos); }); for (int i = 0; i < (int)o.size() && i < 3; i++) { const Log& g = logs[o[i]]; const float k = 0.35f + 1.2f * tmin(1.0f, hypotf(g.vx, g.vz)); for (float e : { -0.75f, 0.75f }) body(g.p.x + cosf(g.yaw) * e, g.p.z - sinf(g.yaw) * e, LOG_R, k); }
    const float P_[4][4] = { { knobs[KN_RADIUS], knobs[KN_HIGH], knobs[KN_DAMP], knobs[KN_ROUGH] }, { knobs[KN_MIRROR], knobs[KN_BEND], knobs[KN_WAVES], knobs[KN_MUD] }, { knobs[KN_SHINE], SWAMP_Y, fmodf(poolT, 10000), (float)n }, { (float)m, 0, 0, 0 } }; memcpy(f.pool, P_, sizeof P_);
}

// ------------------------------------------------------------------ the panel on F1. The game goes on behind it
static constexpr float DEV_W = 320, DEV_H = 526, DEV_Y = 76; float devX() const { return scrW - DEV_W - 24; }
bool overDev(float x, float y) const { return devOn && menu == M_NONE && act != A_PHOTO && x >= devX() && x < devX() + DEV_W && y >= DEV_Y && y < DEV_Y + DEV_H; }
void devPanel(const In& in) {
    const float x = devX(), y = DEV_Y, sx = x + 24, sw = DEV_W - 48; ui.ok = false; if (!overDev(in.px, in.py)) ui.focus = -1; ui.panel(x, y, DEV_W, DEV_H, 24); ui.text("Swamp water", x + 24, y + 38, 22, col(INK), 0, 0.04f); { const float w = ui.keyW("F1", 22); ui.key("F1", x + DEV_W - 22 - w, y + 18, 22); } if (!in.hold) devGrab = -1; char b[32];
    for (int i = 0; i < KNOBS; i++) {
        const Knob& k = knob(i); const float ky = y + 54 + i * 36.0f; if (ui.zone(7000 + i, sx - 10, ky, sw + 20, 35)) devGrab = i; if (devGrab == i) knobs[i] = k.lo + (k.hi - k.lo) * clampf((in.px - sx) / sw, 0, 1); const float u = clampf((knobs[i] - k.lo) / (k.hi - k.lo), 0, 1), r = devGrab == i || ui.on(7000 + i) ? 9.0f : 7.5f;
        ui.text(k.name, sx, ky + 14, 15, col(INK)); snprintf(b, sizeof b, "%.2f%s", knobs[i], k.unit); ui.text(b, sx + sw, ky + 14, 15, col(INK2), 1); ui.box(sx, ky + 21, sw, 6, 3, col(SOFT)); ui.box(sx, ky + 21, tmax(6.0f, sw * u), 6, 3, col(SKYB)); ui.box(sx + sw * u - r, ky + 24 - r, 2 * r, 2 * r, r, col(SKYB), 4);
    }
    const bool there = !inside && isIsle(pos) == P_SWAMP, may = act == A_NONE && !fadeTo; if (ui.button(7100, "Reset", x + 24, y + 424, sw, 38, 0x7fb4cc, true, 16)) { for (int i = 0; i < KNOBS; i++) knobs[i] = knob(i).def; play(S_PICK); } if (ui.button(7101, there ? "Back to town" : "Take me to the swamp", x + 24, y + 472, sw, 38, GREENB, may, 16) && may) { tripBy = RIDE_PUNT; fadeTo = 200 + (there ? P_TOWN : P_SWAMP); play(S_YES); }
}
