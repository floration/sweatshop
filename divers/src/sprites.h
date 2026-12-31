// sprites.h - the prerendered clay diver: 8 poses from the box position to the track, 7 from standing on the edge to the box and the aerials with everything in between, each seen from 12 around by 7 high, picked by where the camera is.
// The pictures come from tools/clay_diver.py (sprites pack). To the renderer a sprite is a flat card in the world, the
// nearest view on it, turned so the diver's up stays up on screen.
#pragma once
#include "poses.h"
#include "sprites_box.inc"
#include "sprcodec.h"
#include <atomic>
#include <thread>
#ifndef SPR_SPUN
static const int SPR_SHEETS = SPR_FRAMES;
#endif
#define SPR_RES 200      // sprites.bin inside the exe, see divers.rc

// everything the sprite shader reads: 256 colors, then every view at 128, 64 and 32 pixels, one byte a pixel, 0 = see through
static std::vector<u32> buildSpriteData() {
    const int P = SPR_PX, N = SPR_N * SPR_SHEETS; std::vector<u32> out(256 + (N * P * P + N * P * P / 4 + N * P * P / 16) / 4, 0); u8* px = (u8*)(out.data() + 256);
    out[0] = N;   // color 0 is never drawn, so its place tells the shader how many views there are
    for (int i = 1; i < 256; i++) out[i] = SPR_PAL[i][0] | SPR_PAL[i][1] << 8 | (u32)SPR_PAL[i][2] << 16;
    HRSRC h = FindResourceA(0, MAKEINTRESOURCEA(SPR_RES), MAKEINTRESOURCEA(10)); HGLOBAL g = h ? LoadResource(0, h) : 0; const u8* bin = g ? (const u8*)LockResource(g) : 0; if (!bin || !sprUnpack(bin, SizeofResource(0, h), px, SPR_N, P, SPR_SHEETS, SPR_PAL)) out[0] = 0;
    // smaller copies for when he is far away: average four pixels, then the closest color of the palette
    std::vector<u8> lut(32768); for (int c = 0; c < 32768; c++) { int r = (c >> 10) * 8 + 4, g = (c >> 5 & 31) * 8 + 4, b = (c & 31) * 8 + 4, bd = 1 << 30; for (int i = 1; i < 256; i++) { int dr = r - SPR_PAL[i][0], dg = g - SPR_PAL[i][1], db = b - SPR_PAL[i][2], d = dr * dr + dg * dg + db * db; if (d < bd) { bd = d; lut[c] = (u8)i; } } }
    u8* src = px; int S = P;
    for (int lod = 0; lod < 2; lod++) { u8* dst = src + (size_t)N * S * S; int H = S / 2;
        std::atomic<int> todo{ 0 }; std::vector<std::thread> T; for (int k = 0; k < 6; k++) T.emplace_back([&] { for (int f; (f = todo++) < N;) for (int y = 0; y < H; y++) for (int x = 0; x < H; x++) { int r = 0, g = 0, b = 0, n = 0;
            for (int k = 0; k < 4; k++) { u8 v = src[((size_t)f * S + y * 2 + (k >> 1)) * S + x * 2 + (k & 1)]; if (v) { r += SPR_PAL[v][0]; g += SPR_PAL[v][1]; b += SPR_PAL[v][2]; n++; } }
            dst[((size_t)f * H + y) * H + x] = n >= 2 ? lut[(r / n >> 3) << 10 | (g / n >> 3) << 5 | (b / n >> 3)] : 0; } }); for (auto& t : T) t.join();
        src = dst; S = H; }
    return out;
}

// which way view i was rendered from, in the diver's own space: x his left, y up (his back), z where his head points
static vec3 sprDir(int i) { float e = SPR_VIEW[i][0] * PI / 180, a = SPR_VIEW[i][1] * PI / 180; return V(cosf(e) * sinf(a), sinf(e), cosf(e) * cosf(a)); }
static vec3 sprUp(int i) { float e = SPR_VIEW[i][0] * PI / 180, a = SPR_VIEW[i][1] * PI / 180; return V(-sinf(e) * sinf(a), cosf(e), -sinf(e) * cosf(a)); }
static int sprPick(vec3 d, const bool* use = 0) { int b = 0; float bd = -2; for (int i = 0; i < SPR_N; i++) { if (use && !use[i]) continue; float k = dot(d, sprDir(i)); if (k > bd) { bd = k; b = i; } } return b; }

// fewer angles from the views there are: v rows spread over the height, both ends included, and h views around each (straight up
// and straight down are one view). The first of a row, seen from the front, always stays. Returns how many are left.
static int sprRow(int i, int v, int rows) {
    if (v == 1) return rows / 2; if (v == 2) return i ? rows - 1 - rows / 3 : rows / 3;
    if (i * 2 > v - 1) return rows - 1 - sprRow(v - 1 - i, v, rows); return (int)(i * (rows - 1) / (float)(v - 1) + 0.5f);
}
static int sprThin(int h, int v, bool* use) {
    int start[SPR_ROWS + 1], rows = 0, total = 0; for (int i = 0; i < SPR_N; i++) { use[i] = false; if ((i == 0 || SPR_VIEW[i][0] != SPR_VIEW[i - 1][0]) && rows < SPR_ROWS) start[rows++] = i; } start[rows] = SPR_N;
    for (int i = 0; i < v; i++) { int r = sprRow(i, v, rows), c = start[r + 1] - start[r], k = tmin(c, tmax(1, (int)(h * c / (float)SPR_AROUND + 0.5f)));
        for (int j = 0; j < k; j++) { use[start[r] + (int)(j * c / (float)k + 0.5f) % c] = true; total++; } }
    return total;
}
// the farthest a camera can be from the nearest view in use, in degrees
static float sprWorst(const bool* use) {
    float w = 1; for (int i = 0; i < 4000; i++) { float y = 1 - 2 * (i + 0.5f) / 4000, a = i * 2.3999632f, r = sqrtf(1 - y * y); vec3 d = V(r * cosf(a), y, r * sinf(a)); w = tmin(w, dot(d, sprDir(sprPick(d, use)))); }
    return acosf(clampf(w, -1, 1)) * 180 / PI;
}

// which pose of the change from box (0) to track (1)
static int sprFrame(float pose) { return (int)(clampf(pose, 0, 1) * (SPR_MOVE - 1) + 0.5f); }
// the picture for where he is between two positions. Neighbors on the way are neighbors in the pictures too
static int sprKey(int k) { return k == K_BOX ? 0 : k == K_TRACK ? SPR_MOVE - 1 : k == K_PUSH ? SPR_MOVE + 4 :
#ifdef SPR_AERIALS
    k < (int)(sizeof SPR_KEYS / sizeof SPR_KEYS[0]) ? SPR_KEYS[k] : 0;
#else
    0;
#endif
}
static int sprBetween(int a, int b, int& first) {   // how many pictures lie between them and the first one, counted from the lower key
    if (a > b) { int t = a; a = b; b = t; } if (a == K_BOX && b == K_TRACK) { first = 1; return SPR_MOVE - 2; }
#ifdef SPR_AERIALS
    for (const auto& l : SPR_LINKS) if (l[0] == a && l[1] == b) { first = l[2]; return l[3]; } else if (l[0] == b && l[1] == a) { first = l[2] + l[3] - 1; return -l[3]; }
#endif
    first = 0; return 0;
}
static int sprWalk(const Walk& w) {
    if (w.a == w.b) return sprKey(w.a); int first, n = sprBetween(w.a, w.b, first), m = n < 0 ? -n : n, d = n < 0 ? -1 : 1; float t = w.a < w.b ? w.t : 1 - w.t; int i = (int)(t * (m + 1) + 0.5f), lo = tmin(w.a, w.b), hi = tmax(w.a, w.b);
    return i <= 0 ? sprKey(lo) : i > m ? sprKey(hi) : first + d * (i - 1);
}
// all poses in the order they happen: the exit, the box, the track. They are stored with the exit last
static int sprInOrder(int k) { return k < SPR_EXIT ? SPR_MOVE + k : k - SPR_EXIT; }
// how he is turned in exit pose n when he faces h, and where his belly is when he stands on the point toe
static vec3 sprStand(int n, vec3 toe, vec3 h, vec3& F, vec3& U) { float l = SPR_STEP[n][0] * PI / 180; F = V(0, cosf(l), 0) + h * sinf(l); U = V(0, sinf(l), 0) - h * cosf(l); return toe - U * SPR_STEP[n][1] - F * SPR_STEP[n][2]; }

// which view a camera is showing. It stays with it until another one is closer by HOLD degrees, so on the border between two it doesn't flicker
// Going right back to the one it just left takes more, for a moment
struct SprHold { int view = -1, raw = -1, left = -1, row = -1, spin = -1; float now = 0, since = -9; };      // raw: the closest one, for the self test. left: the view before this one, since: when it changed
static const float SPR_HOLD = 10, SPR_BACK = 20, SPR_BACK_T = 0.5f;
static int sprHeld(int best, vec3 d, SprHold& h) {
    h.raw = best; auto off = [&](int i) { return acosf(clampf(dot(d, sprDir(i)), -1, 1)) * 180 / PI; };
    bool back = best == h.left && fabsf(h.now - h.since) < SPR_BACK_T;
    if (best != h.view && (h.view < 0 || off(h.view) > off(best) + (back ? SPR_BACK : SPR_HOLD))) { h.left = h.view; h.view = best; h.since = h.now; } return h.view;
}

// adds the diver's card to the frame. c: his belly, F: where his head points, Up: where his back faces, frame: which pose. pxPerM: screen pixels a meter covers there.
static const int SPR_SPIN_SKIP = 4;      // of the many small steps around only every fourth is shown: 30 degrees from one to the next, the same as when he rolls onto his back in a track
// the twist pose is bent, hips back and feet forward, so the line through the middle of him leans against the one from his hips to his head. AXIS is that line and MID a point on it, from the middle of
// the picture (his left, his back, his head), measured on the 240 pictures of the twist themselves. He turns around it, so nothing of him swings out to one side
static const vec3 TWIST_AXIS = { 0.004f, -0.060f, 1.0f }, TWIST_MID = { -0.032f, -0.056f, 0.183f };
static int drawDiverSprite(std::vector<Vtx>& out, vec3 c, vec3 F, vec3 Up, int frame, vec3 cam, vec3 camU, float pxPerM, const bool* use = 0, float lift = 0, SprHold* hold = 0) {
    const vec3 pivot = c; int spun = -1; vec3 Lf = cross(Up, F); c = c + Lf * SPR_OFF[frame][0] + Up * SPR_OFF[frame][1] + F * SPR_OFF[frame][2]; vec3 w = norm(cam - c); float wy = dot(w, Up), wz = dot(w, F), cl = cosf(lift), sl = sinf(lift); const vec3 seen = V(dot(w, Lf), wy * cl + wz * sl, wz * cl - wy * sl); int i = sprPick(seen, use); if (hold) i = sprHeld(i, seen, *hold);      // lift: take the picture as if the camera hung that much lower behind him
    vec3 a = sprDir(i), b = sprUp(i); int pic = frame * SPR_N + i;
#ifdef SPR_SPUN
    // the standing twist has pictures of its own, many small steps around his length. From right over his head or under his feet the usual one turns by itself
    // The same for the gainer and the curl, around the line through his hips: that is what every flip turns around
    int set = frame == sprKey(K_TWIST) ? 0 : -1;
#ifdef SPR_FLIPS
    if (frame == sprKey(K_LAY)) set = 1; else if (frame == sprKey(K_TUCK)) set = 2;
#endif
    if (!use && set >= 0) { const float th = acosf(clampf((set ? seen.x : seen.z) / tmax(len(seen), 1e-3f), -1, 1)) * 180 / PI; if (th > 15 && th < 165) { int row = (int)clampf(floorf(th / 30 - 0.5f), 0, SPR_SPIN_ROWS - 1.0f); if (hold) { if (hold->row >= 0 && fabsf(th - 30 * (hold->row + 1)) < 20) row = hold->row; hold->row = row; }
        const int NK = SPR_SPIN_STEPS / SPR_SPIN_SKIP; const float turn = (set ? atan2f(seen.z, seen.y) : atan2f(seen.x, seen.y)) / (2 * PI) * NK; int ks = ((int)floorf(turn + 0.5f) + NK) % NK; if (hold) { if (hold->spin >= 0) { float d = turn - hold->spin; d -= NK * floorf(d / NK + 0.5f); if (fabsf(d) < 0.7f) ks = hold->spin; } hold->spin = ks; } const int k = ks * SPR_SPIN_SKIP; const float t = 30 * (row + 1) * PI / 180, p = k * 2 * PI / SPR_SPIN_STEPS; a = V(sinf(t) * sinf(p), sinf(t) * cosf(p), cosf(t)); b = V(-cosf(t) * sinf(p), -cosf(t) * cosf(p), sinf(t)); if (set) { a = V(cosf(t), sinf(t) * cosf(p), sinf(t) * sinf(p)); b = V(0, -sinf(p), cosf(p)); } pic = SPR_SPIN * SPR_N + (set * SPR_SPIN_ROWS + row) * SPR_SPIN_STEPS + k; spun = set; } }
    else if (hold) hold->row = hold->spin = -1;
#endif
    vec3 ds = Lf * a.x + Up * a.y + F * a.z, u = Lf * b.x + Up * b.y + F * b.z;
    u = norm(u - (ds + w) * (dot(u, w) / tmax(1 + dot(ds, w), 1e-3f))); if (spun >= 0) {   // the line he spins around stays where it is on the screen, whichever picture is up. Just bringing its up along tips him over by up to 25 degrees until the next picture, and he jerks back with it
        const vec3 ln = spun ? -Lf : F, on = norm(ln - w * dot(ln, w)); u = spun ? cross(w, on) : on; if (!spun) { const float g = dot(TWIST_AXIS, cross(b, a)) / tmax(dot(TWIST_AXIS, b), 0.1f); u = norm(on - cross(on, w) * g); } }
    if (spun != 0 && dot(u, camU) > 0.9994f) u = camU;      // bring its up along to the real direction. Within 2 degrees stay upright, so the pixels line up
    vec3 r = cross(u, w); if (spun >= 0) { const vec3 o = spun ? V(SPR_OFF[frame][0], SPR_OFF[frame][1], SPR_OFF[frame][2]) : -TWIST_MID; c = pivot + r * dot(o, cross(b, a)) + u * dot(o, b) + w * dot(o, a); }      // and the point he turns about stays on the same spot of the picture
    float h = SPR_COVER[frame] * 0.5f; float k = pxPerM * SPR_COVER[frame] / SPR_PX; int lod = k > 0.7f ? 0 : k > 0.35f ? 1 : 2;
    const vec3 p[4] = { c - r * h + u * h, c + r * h + u * h, c + r * h - u * h, c - r * h - u * h }; const float uv[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } }; const int id[6] = { 0, 1, 2, 0, 2, 3 };
    for (int q : id) { Vtx v; memset(&v, 0, sizeof v); v.x = p[q].x; v.y = p[q].y; v.z = p[q].z; v.u = uv[q][0]; v.v = uv[q][1]; v.r = (u8)(pic & 255); v.g = (u8)(pic >> 8); v.b = (u8)lod; out.push_back(v); }
    return i;
}
