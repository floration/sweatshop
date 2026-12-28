// quarter_desk.h - the desk of After-Life in 3D: a table with one picture on it, models with few triangles, both of his hands, and the magnifying glass.
// There are two pictures of it. One is what he sees, a bit from the front. The other one is only as large as the glass, everything in it is painted again
// in more detail, and some things are only in there. Both use the same models, marks and lengths (quarter_things.h), so nothing can be in two places.
#pragma once
#include "quarter_cane.h"

static constexpr float QD_METER = 850;                       // so many units of the desk are one meter
static V3 qdAt(float x, float y, float z = 0) { return { x / QD_METER, -y / QD_METER, z / QD_METER }; }

// ------------------------------------------------------------------ models. One unit is 10 centimeters, like for the hands
struct QlSolid : QlMesh {
    int corner(V3 p, V3 n, float open) { v.push_back({ p, n, open, p }); return (int)v.size() - 1; }
    void quad(const V3 (&p)[4], const V3 (&n)[4], int m, float o0 = 1, float o1 = 1) { const int a = corner(p[0], n[0], o0), b = corner(p[1], n[1], o0), c = corner(p[2], n[2], o1), d = corner(p[3], n[3], o1); t.push_back({ a, b, c, m }); t.push_back({ a, c, d, m }); }
    void side(V3 a, V3 b, V3 c, V3 d, V3 out, int m, float o0 = 1, float o1 = 1) { V3 n = norm(hvCross(b - a, c - a)); if (dot(n, out) < 0) n = n * -1; quad({ a, b, c, d }, { n, n, n, n }, m, o0, o1); }
    // a box. h: half of its size, spin: turned on the table, slope: how much the top rises toward the back
    void box(V3 c, V3 h, int m, float spin = 0, float slope = 0, float low = .55f) {
        auto at = [&](float x, float y, float z) { V3 p = { x * h.x, y * h.y, z * h.z }; if (z > 0) p.z += slope * p.y; p = hvSpin(p, -spin); return c + p; }; auto way = [&](float x, float y) { return hvSpin(V3{ x, y, 0 }, -spin); };
        side(at(-1, -1, 1), at(1, -1, 1), at(1, 1, 1), at(-1, 1, 1), { 0, 0, 1 }, m); side(at(-1, -1, -1), at(1, -1, -1), at(1, 1, -1), at(-1, 1, -1), { 0, 0, -1 }, m, low, low);
        side(at(-1, -1, -1), at(1, -1, -1), at(1, -1, 1), at(-1, -1, 1), way(0, -1), m, low); side(at(-1, 1, -1), at(1, 1, -1), at(1, 1, 1), at(-1, 1, 1), way(0, 1), m, low); side(at(-1, -1, -1), at(-1, 1, -1), at(-1, 1, 1), at(-1, -1, 1), way(-1, 0), m, low); side(at(1, -1, -1), at(1, 1, -1), at(1, 1, 1), at(1, -1, 1), way(1, 0), m, low);
    }
    // something round, from its outline: radius, height, and how much light gets there. It is drawn on the outside, going up
    struct Turn { float r, z, open; }; void lathe(const std::vector<Turn>& P, int sides, const std::vector<int>& m, V3 c = {}) {
        for (size_t j = 0; j + 1 < P.size(); j++) { const Turn a = P[j], b = P[j + 1]; const V3 e = norm(V3{ b.z - a.z, 0, a.r - b.r }); for (int i = 0; i < sides; i++) {
            const float w0 = i * TAU / sides, w1 = (i + 1) * TAU / sides; const V3 d0 = { cosf(w0), sinf(w0), 0 }, d1 = { cosf(w1), sinf(w1), 0 }, n0 = d0 * e.x + V3{ 0, 0, e.z }, n1 = d1 * e.x + V3{ 0, 0, e.z }; quad({ c + d0 * a.r + V3{ 0, 0, a.z }, c + d1 * a.r + V3{ 0, 0, a.z }, c + d1 * b.r + V3{ 0, 0, b.z }, c + d0 * b.r + V3{ 0, 0, b.z } }, { n0, n1, n1, n0 }, m[std::min(j, m.size() - 1)], a.open, b.open); } }
    }
    void bar(V3 a, V3 b, float ra, float rb, int sides, int m) {
        const V3 d = norm(b - a), x = norm(fabsf(d.z) > .8f ? hvCross(d, { 1, 0, 0 }) : hvCross(d, { 0, 0, 1 })), y = hvCross(d, x); auto way = [&](int i) { const float w = i * TAU / sides; return x * cosf(w) + y * sinf(w); };
        for (int i = 0; i < sides; i++) { const V3 p = way(i), q = way(i + 1); quad({ a + p * ra, a + q * ra, b + q * rb, b + p * rb }, { p, q, q, p }, m); const int k = d.z < -.1f || d.z > .1f; (void)k; for (int e = 0; e < 2; e++) { const V3 o = e ? b : a, n = d * (e ? 1.f : -1.f); const float r = e ? rb : ra; quad({ o, o + p * r, o + q * r, o }, { n, n, n, n }, m); } }
    }
    void hoop(V3 c, float R, float r, int n, int sides, int m) { for (int i = 0; i < n; i++) for (int j = 0; j < sides; j++) { V3 p[4], q[4]; for (int k = 0; k < 4; k++) { const float a = (i + (k == 1 || k == 2)) * TAU / n, b = (j + (k > 1)) * TAU / sides; const V3 o = { cosf(a), sinf(a), 0 }; q[k] = o * cosf(b) + V3{ 0, 0, sinf(b) }; p[k] = c + o * R + q[k] * r; } quad(p, q, m); } }
    void scale(float s) { for (auto& c : v) { c.p = c.p * s; c.t = c.p; } }
};

enum { QD_MUG = 300, QD_MUGBASE, QD_CAP, QD_CAPSIDE, QD_PHONE, QD_KEY, QD_LEFT, QD_SHEET, QD_RECEIVER, QD_TAGYES, QD_TAGNO };
struct QlLines {                                             // some lines of small letters, one of their dots is one unit
    std::vector<HvWord> l; void set(const str& s) { l.clear(); for (auto& q : split(s, '\n')) l.push_back(rmWord(UI(), q.c_str())); }
    bool at(float u, float v) const { const float y = v + l.size() * 6.f; const int j = (int)floorf(y / 12); return j >= 0 && j < (int)l.size() && l[j].at(u + l[j].w / 2.f, y - j * 12) > 0; }
};
// what the surfaces have to know. It is set before something is painted, and not changed until that is done
static struct QlSeeing { bool close = false; int ink[QP_ALL] = {}, hand = 0; QlLines cap, base, tag[2], key[12]; HvWord stamp[2]; } QD;   // close: through the glass. tag: what is written on the stamps, key: on the telephone
static bool qdInk(int tool, float u, float v, float tilt, float size, int seed) {   // the same stamp as on the paper. u, v: from its middle, v goes down
    u /= size; v /= size; const float a = u * cosf(tilt) + v * sinf(tilt), b = v * cosf(tilt) - u * sinf(tilt); const HvWord& w = QD.stamp[tool == QH_NO]; const float W = w.w / 2.f + 5; if (fabsf(a) > W || fabsf(b) > 13) return false; return (fabsf(a) > W - 2 || fabsf(b) > 11 || w.at(a + w.w / 2.f, b + w.h / 2.f) > 0) && bNoise(u * .35f + 40, v * .35f + 40, seed) > .30f;
}
static HvSkin qdSkin(int m, V3 p, V3 n) {                    // p: on the model itself
    auto inked = [&](HvSkin k, int tool, float u, float v, float tilt, float size) { if (tool && qdInk(tool, u, v, tilt, size, 77)) { k.c = mixc(k.c, hex(tool == QH_YES ? 0x107838 : 0xB81820), .85f); k.spark *= .5f; } return k; };
    const float K = QD_METER / 10, g = bNoise(p.x * 7 + 3, p.y * 7 + p.z * 5, 500), dirt = smooth(.52f, .80f, bNoise(p.x * 3.1f + p.z * 2, p.y * 3.1f + 9, 583));
    switch (m) {
    case QD_LEFT: return inked(qlPainted(QM_PALM, p), p.y > .2f ? QD.hand : 0, p.z * -K, (p.x + .22f) * -K, .12f, .72f);
    case QD_MUG: { const float w = atan2f(p.y, p.x); C4 c = mulc(hex(0xDCD8C8), .86f + .18f * g); if (p.z > .56f && p.z < .64f) c = hex(0x28407C); const float drip = .80f - .55f * smooth(.55f, .85f, bNoise(w * 2.2f + 9, 3, 584)); if (p.z > drip) c = mixc(c, hex(0x6C4424), .42f); c = mixc(c, hex(0x9C8C6C), .35f * dirt); return inked({ c, 26, .30f, .03f }, hypotf(p.x, p.y) > .34f ? QD.ink[QP_MUG] : 0, (w < 0 ? w + PI_ / 2 : w > PI_ / 2 ? w - PI_ * 1.5f : 9.f) * .36f * K, (.36f - p.z) * K, -.06f, .62f); }
    case QD_MUGBASE: { const float r = hypotf(p.x, p.y); C4 c = mulc(hex(0xC8C0AC), .84f + .2f * g); if (r > .27f) c = mulc(c, .72f); if (QD.close) { if (QD.base.at(p.x * K, p.y * K)) c = hex(0x38281C); } else if (r < .2f && fractf(p.y * 7) < .4f) c = mulc(c, .82f); return { c, 8, .05f, .06f }; }
    case QD_CAPSIDE: return { mulc(hex(0xE4E0D4), .72f + .36f * (fractf(atan2f(p.y, p.x) * 26 / TAU + 30) < .5f)), 20, .2f, .04f };
    case QD_CAP: { C4 c = mulc(hex(0xE8E4D8), .9f + .12f * g); if (QD.close) { if (QD.cap.at(p.x * K, -p.y * K)) c = hex(0x303848); } else if (fabsf(p.x) < .2f && fabsf(fabsf(p.y) - .07f) < .035f) c = mulc(c, .80f); return inked({ c, 20, .2f, .05f }, QD.ink[QP_PILLS], p.x * K, -p.y * K, .3f, .5f); }
    case QD_TAGYES: case QD_TAGNO: { const float y = p.y - (p.y > .27f ? .345f : .181f); C4 c = mulc(hex(0xE8E2CC), .92f + .1f * g); if (QD.close ? QD.tag[m == QD_TAGNO].at(p.x * K, -y * K) : fabsf(p.x) < .30f && fabsf(y) < .018f) c = QD.close ? hex(0x202028) : mulc(c, .72f); return { c, 6, .05f, .05f }; }   // .345: in the hand, .181: on the desk, where they are smaller
    case QD_PHONE: case QD_KEY: case QD_RECEIVER: { C4 c = m == QD_KEY ? mulc(hex(0xE0DCCC), .84f + .2f * g) :mulc(mixc(hex(0xB8AC8C), hex(0xCCC0A0), g), 1 - .16f * dirt); if (m == QD_RECEIVER && n.z < -.4f) c = mulc(c, .5f); if (m == QD_KEY && QD.close && n.z > .5f) { const float u = (p.x / .8f - .02f) / .18f, v = (p.y / .8f + .36f) / .17f; const int i = clampv((int)roundf(u), 0, 2), j = clampv((int)roundf(v), 0, 3); if (QD.key[(3 - j) * 3 + i].at((u - i) * .144f * K, (j - v) * .136f * K)) c = hex(0x303038); } return inked({ c, 18, .2f, .03f }, m != QD_RECEIVER && n.z > .5f ? QD.ink[QP_PHONE] : 0, (p.x - .13f) * K, -(p.y + .04f) * K, -.25f, .62f); }
    case QD_SHEET: { C4 c = mulc(hex(0xE8E2CC), .92f + .1f * g); if (n.z > .7f && fractf(p.y * 11) < .30f && fabsf(p.x) < .38f) c = mulc(c, .74f + .2f * bNoise(p.x * 26, floorf(p.y * 11) * 3, 585)); return { c, 4, 0, .06f }; }
    case QM_RED: case QM_BLUE: case QM_GREEN: case QM_BLACK: case QM_STEEL: case QM_ORANGE: { HvSkin k = qlSkin(m, p, n); k.c = mixc(mulc(k.c, .80f + .30f * g), hex(m == QM_STEEL ? 0x6C5844 : 0x9C9484), .30f * dirt); k.spark *= .6f; return k; }   // worn plastic, and steel with a trace of rust
    default: return qlSkin(m, p, n); }
}

struct QlDeskModels {
    QlSolid prop[QP_ALL], tool[QH_FIST], coffee, receiver, glass; QlMesh hand[QH_FIST], rest, fist; V3 toolAt[QH_FIST] = {};   // tool: what the hand holds, and where that is in the coordinates of the hand
    static constexpr float MUG_R = .36f, MUG_H = .86f, CAP_R = .30f, PILL_H = .92f, PHONE = .80f;
    static QlSolid stamp(int m) {
        QlSolid s; s.box({ 0, .10f, .030f }, { .62f, .37f, .030f }, QM_BLACK); s.box({ 0, .10f, .125f }, { .64f, .39f, .070f }, m, 0, 0, .8f); s.box({ 0, .345f, .198f }, { .50f, .07f, .004f }, m == QM_RED ? QD_TAGNO : QD_TAGYES);
        s.lathe({ { .11f, .19f, .6f }, { .08f, .32f, .8f }, { .09f, .40f, .8f }, { .18f, .43f, .8f }, { .205f, .50f, 1 }, { .15f, .575f, 1 }, { 0, .60f, 1 } }, 8, { QM_WOOD }, { 0, -.02f, 0 }); return s;
    }
    static QlSolid stapler() {                               // it is open a little at the front
        QlSolid s; s.box({ 0, 0, .035f }, { .165f, .98f, .035f }, QM_BLACK); s.box({ 0, -.02f, .175f }, { .125f, .93f, .055f }, QM_STEEL, 0, -.05f, .5f); s.box({ 0, -.04f, .262f }, { .150f, .90f, .045f }, QM_BLACK, 0, -.05f, .8f); s.box({ 0, -.82f, .15f }, { .155f, .12f, .10f }, QM_BLACK); return s;
    }
    static QlSolid pen(V3 a, V3 b) { QlSolid s; const V3 d = norm(b - a); s.bar(a, a + d * .16f, .006f, .036f, 6, QM_NIB); s.bar(a + d * .15f, b, .044f, .046f, 6, QM_PEN); s.bar(b, b + d * .07f, .036f, .026f, 6, QM_BRASS); s.bar(b - d * .34f + V3{ 0, .035f, .035f }, b + V3{ 0, .035f, .035f }, .012f, .012f, 4, QM_BRASS); return s; }
    static QlSolid tray(int m, int sheets) {
        QlSolid s; s.box({ 0, 0, .02f }, { .74f, .55f, .02f }, m); for (int i = -1; i <= 1; i += 2) { s.box({ i * .72f, 0, .13f }, { .035f, .56f, .13f }, m); s.box({ 0, i * .53f, .13f }, { .75f, .035f, .13f }, m); }
        for (int i = 0; i < sheets; i++) s.box({ .02f * (i % 3 - 1), .015f * (i % 2), .055f + i * .026f }, { .60f, .43f, .010f }, QD_SHEET, .05f * ((i * 7) % 5 - 2), 0, .8f); s.scale(.76f); return s;
    }
    void make() {
        prop[QP_IN] = tray(QM_BLACK, 6); prop[QP_OUT0] = tray(QM_RED, 1); prop[QP_OUT1] = tray(QM_BLUE, 2); prop[QP_OUT2] = tray(QM_GREEN, 3); for (int i = 0; i < 2; i++) { tool[QH_YES + i] = stamp(i ? QM_RED : QM_GREEN); prop[QP_YES + i] = stamp(i ? QM_RED : QM_GREEN); for (auto& c : prop[QP_YES + i].v) c.p.y -= .10f; prop[QP_YES + i].scale(.74f); toolAt[QH_YES + i] = QL_TOUCH[QH_YES]; }
        tool[QH_STAPLE] = stapler(); toolAt[QH_STAPLE] = { -.05f, .30f, 0 }; prop[QP_STAPLER] = stapler(); prop[QP_STAPLER].scale(.86f); tool[QH_PEN] = pen({ -.53f, 1.0f, .0f }, { -.385f, -.54f, .79f }); prop[QP_PEN] = pen({ -.76f, 0, .05f }, { .70f, 0, .05f }); prop[QP_PEN].scale(.9f);
        prop[QP_PILLS].lathe({ { 0, 0, .4f }, { .26f, 0, .5f }, { .27f, .10f, .8f }, { .277f, .12f, .9f }, { .277f, .60f, 1 }, { .27f, .62f, .9f }, { .24f, .70f, .7f } }, 10, { QM_ORANGE, QM_ORANGE, QM_ORANGE, QM_LABEL, QM_ORANGE }); prop[QP_PILLS].lathe({ { .22f, .69f, .6f }, { CAP_R, .69f, .7f }, { CAP_R, PILL_H, 1 }, { 0, PILL_H, 1 } }, 12, { QD_CAPSIDE, QD_CAPSIDE, QD_CAP });
        const float R = MUG_R; QlSolid& g = prop[QP_MUG]; g.lathe({ { 0, 0, .7f }, { R - .03f, 0, .7f }, { R, .06f, .75f }, { R, MUG_H, 1 }, { R - .05f, MUG_H, 1 }, { R - .05f, .10f, .25f }, { 0, .10f, .25f } }, 14, { QD_MUGBASE, QD_MUG });
        { const V3 A[] = { { R - .02f, 0, .72f }, { R + .17f, 0, .73f }, { R + .27f, 0, .60f }, { R + .26f, 0, .40f }, { R + .14f, 0, .25f }, { R - .02f, 0, .20f } }; std::vector<QlMesh::Ring> h; for (int i = 0; i < 6; i++) { const V3 d = norm(A[std::min(5, i + 1)] - A[std::max(0, i - 1)]); h.push_back({ A[i], { 0, 1, 0 }, hvCross(d, { 0, 1, 0 }), .065f, .042f, (float)i }); } g.tube(h, QlMesh::roundForm(6), .4f, QD_MUG, false, [](float, float, float, V3 p) { return p; }); }
        coffee.lathe({ { R - .05f, 0, .7f }, { 0, 0, .9f } }, 14, { QM_COFFEE });
        QlSolid& p = prop[QP_PHONE]; p.box({ 0, 0, .145f }, { .62f, .56f, .145f }, QD_PHONE, 0, .27f); for (int j = 0; j < 4; j++) for (int i = 0; i < 3; i++) { const float y = -.36f + j * .17f; p.box({ .02f + i * .18f, y, .29f + .27f * y + .02f }, { .062f, .058f, .03f }, QD_KEY, 0, 0, .7f); } for (int i = -1; i <= 1; i += 2) p.box({ -.40f, i * .32f, .34f + .06f * i }, { .10f, .06f, .08f }, QD_PHONE); p.scale(PHONE);
        receiver.box({ 0, 0, .06f }, { .085f, .42f, .055f }, QD_RECEIVER); for (int i = -1; i <= 1; i += 2) receiver.box({ 0, i * .44f, .0f }, { .14f, .15f, .10f }, QD_RECEIVER); receiver.scale(PHONE);
        // the glass is held by the left hand, so all of this is seen in a mirror later
        glass.bar({ -.88f, QL_GRIP.y, QL_GRIP.z }, { .60f, QL_GRIP.y, QL_GRIP.z }, .090f, .098f, 8, QM_BLACK); glass.bar({ -1.14f, .10f, .06f }, { -.86f, QL_GRIP.y, QL_GRIP.z }, .048f, .064f, 8, QM_BRASS); glass.hoop(QL_LENS, QL_LENS_R, .055f, 28, 6, QM_BRASS);
        for (int i = 0; i < QH_FIST; i++) hand[i] = QlArm(i).whole(); rest = hand[QH_STAPLE]; fist = QlArm(QH_FIST).whole(); for (QlMesh* m : { &rest, &fist }) for (auto& q : m->t) if (q.m == QM_PALM) q.m = QD_LEFT;
    }
};

// ------------------------------------------------------------------ the table: one picture, a dot for every unit, and a smaller one for his own eyes
struct QlTop {
    static const int X0 = -56, Y0 = -60, W = 640, H = 322; static constexpr float EYE_X = 206, EYE_Y = -44; std::vector<u32> bare, full, half; size_t drawn = 0; int redo = 0;
    static bool mat(float x, float y) { return x > 119 && x < 409 && y > -2; }
    void make() {                                            // painted with one dot for every two units, that is as fine as it was
        const int w = W / 2, h = H / 2; std::vector<u32> s((size_t)w * h); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            const float X = i * 2.f + X0 + 1, Y = j * 2.f + Y0 + 1, k = hypotf((X - EYE_X) * .8f, (Y - EYE_Y) * 1.25f), bend = 9 * expf(-k * k / 420) * (Y < EYE_Y ? -1.f : 1.f); C4 c = hvWood((Y + bend) * .0055f + 2, X * .00227f + 1, 0x4C2C14, 0x8C5C30, 580); if (fractf((Y + 60) / 88) < .014f) c = mulc(c, .55f);
            if (k < 15) c = mixc(c, mulc(hex(0x3C200E), .8f + .4f * (fractf(k * .28f) < .5f)), smooth(15, 11, k));   // a knot
            if (mat(X, Y)) { const float e = std::min(std::min(X - 119, 409 - X), Y + 2); c = e < 5 ? hex(e < 2 ? 0x281408 : 0x5C3018) : mulc(hex(0x2C5840), .82f + .16f * hashf(i, j, 581) + .16f * pfbm(X * .02f + 9, Y * .02f + 9, 4096, 4096, 587, 3)); }
            s[(size_t)j * w + i] = bDither(satc(mulc(c, .80f + .32f * smooth(330, 40, hypotf(X - 264, Y - 90)))), i, j);
        }
        bare.resize((size_t)W * H); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const float a = std::max(0.f, x * .5f - .25f), b = std::max(0.f, y * .5f - .25f); const int i = (int)a, j = (int)b, i1 = std::min(w - 1, i + 1), j1 = std::min(h - 1, j + 1); bare[(size_t)y * W + x] = QlView::mix4(s[(size_t)j * w + i], s[(size_t)j * w + i1], s[(size_t)j1 * w + i], s[(size_t)j1 * w + i1], (u32)((a - i) * 256), (u32)((b - j) * 256)) & 0xFFFFFF; }
        half.assign((size_t)w * h, 0); clean();
    }
    void clean() { full = bare; drawn = 0; halve(0, 0, W, H); }
    void halve(int x0, int y0, int x1, int y1) { const int w = W / 2; for (int y = std::max(0, y0 / 2); y < std::min(H / 2, y1 / 2 + 1); y++) for (int x = std::max(0, x0 / 2); x < std::min(w, x1 / 2 + 1); x++) { const u32* p = &full[(size_t)y * 2 * W + x * 2]; half[(size_t)y * w + x] = QlView::mix4(p[0], p[1], p[W], p[W + 1], 128, 128) & 0xFFFFFF; } }
    void draw(const QlMark& m) {
        const int R = m.kind == QK_YES || m.kind == QK_NO ? 58 : m.kind == QK_SPILL ? 52 : m.kind == QK_RING ? 33 : 16, cx = m.x - X0, cy = m.y - Y0; auto on = [&](int x, int y, u32 c, float f) { if (x < 0 || y < 0 || x >= W || y >= H) return; u32& o = full[(size_t)y * W + x]; o = mixu(o, c, f); };
        if (m.kind == QK_LINE) { const float dx = (float)m.a - m.x, dy = (float)m.b - m.y; const int n = std::max(1, (int)(1.5f * hypotf(dx, dy))); for (int i = 0; i <= n; i++) { const int x = (int)(cx + dx * i / n), y = (int)(cy + dy * i / n); on(x, y, 0x101C50, .85f); on(x + 1, y, 0x101C50, .6f); } halve(std::min(cx, cx + (int)dx) - 2, std::min(cy, cy + (int)dy) - 2, std::max(cx, cx + (int)dx) + 3, std::max(cy, cy + (int)dy) + 3); return; }
        if (m.kind == QK_STAPLE) { for (int i = -6; i <= 6; i++) { on(cx + i + 1, cy - i / 2 + 2, 0x080404, .6f); on(cx + i, cy - i / 2 + 1, 0x686C74, 1); on(cx + i, cy - i / 2, 0xC8CCD4, 1); } }
        else for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) {
            const float r = hypotf((float)x, (float)y); if (m.kind == QK_YES || m.kind == QK_NO) { if (qdInk(m.kind == QK_YES ? QH_YES : QH_NO, (float)x, (float)y, m.a * .01f, 1, m.b)) on(cx + x, cy + y, m.kind == QK_YES ? 0x189848 : 0xD02028, .82f); }
            else if (m.kind == QK_RING) on(cx + x, cy + y, 0x201006, .55f * qlRing((float)x, (float)y, (u32)m.b)); else if (m.kind == QK_SCORCH) on(cx + x, cy + y, 0x080404, .85f * smooth(15, 3, r + 7 * bNoise(x * .3f + 9, y * .3f + 9, 586)));
            else { const float s = .55f + .45f * (m.a * .01f), q = hypotf(x * .85f, y * 1.1f) / s + 26 * (bNoise(x * .06f + m.b % 97, y * .06f + 7, 588) - .5f); if (q < 34) on(cx + x, cy + y, 0x1C0E06, q > 30.5f ? .70f : .46f); } }
        halve(cx - R, cy - R, cx + R + 2, cy + R + 2);
    }
    void follow(const QlThings& T) { if (redo != T.redo || drawn > T.marks.size()) { clean(); redo = T.redo; } while (drawn < T.marks.size()) draw(T.marks[drawn++]); }
};

struct QlBehind { const u32* px = nullptr; int w = 0, h = 0; };   // the room, or the words over the picture, larger than it is seen
struct QlTinyArt { const HvSpr *face, *run[2]; };

struct QlDeskView {
    static constexpr float TILT = .3746f, UPRIGHT = .9272f, FAR_ = .7765f, F = 400, MIDY = 120, HOVER = 48, ABOVE = 1.8f;   // ABOVE: how much larger the glass shows the room behind the desk
    const QlDeskModels* M = nullptr; QlTop top; QlLens eye; int W = 0, H = 0, back = 0; float swayX = 0, swayY = 0, R = 40; QlPainter things, arms, things2, arms2; std::vector<QlPart> parts, right, left; std::vector<u8> dark; std::vector<u32> seen; int N = 0; QlSolid cord;   // back: the row where the desk ends. seen: what is in the glass, N x N dots

    // ---- from the picture to the desk and back. Above the desk the wall goes on as if the desk did, so that the glass can go there
    void aim(int w, int h, int down, float dt, const QlGame& G, float T) {   // down: how much lower than usual the desk is, because he looks up
        W = w; H = h; const float k = std::min(1.f, dt * 3), to = clampv(((G.lens ? G.lx : G.hx) - 264) * .05f, -14.f, 14.f) + 3 * sinf(T * .7f), toY = clampv((130 - (G.lens ? G.ly : G.hy)) * .04f, -8.f, 8.f) + 2.5f * sinf(T * .53f + 1); swayX += (to - swayX) * k; swayY += (toY - swayY) * k;   // the head follows a little, and it is never quite still
        eye.fwd = { 0, TILT, -UPRIGHT }; eye.up = { 0, UPRIGHT, TILT }; eye.f = F; eye.sun = norm(V3{ -.50f, .34f, .80f }); const float sx = swayX / QD_METER, sy = swayY / QD_METER; eye.eye = qdAt(264, MIDY) - eye.fwd * FAR_ + V3{ sx, 0, 0 } + eye.up * sy; eye.cx = W * .5f + F * sx / FAR_; eye.cy = H * .6667f + down - F * sy / FAR_ + (G.shake > 0 ? 3.0f * std::min(1.f, G.shake) * sinf(G.shake * 57) : 0); back = (int)roundf(eye.at(qdAt(264, QlThings::BACK)).y);
    }
    V2 plane(float x, float y) const {                       // x, y: on the picture. Gives back the place on the desk
        const float at = std::max(y, (float)back + .01f); const V3 d = eye.ray(x, at), p = eye.eye + d * (-eye.eye.z / std::min(-.01f, d.z)); return { p.x * QD_METER, y < back ? QlThings::BACK - (back - y) * ABOVE : -p.y * QD_METER };
    }
    V2 dot2(float x, float y) const { const QlSeen s = eye.at(qdAt(x, std::max(y, QlThings::BACK))); return { s.x, y < QlThings::BACK ? s.y - (QlThings::BACK - y) / ABOVE : s.y }; }

    // ---- where the models are
    static QlFrame stand(const QlItem& q, float r, float h) {   // r, h: how thick and how high it is, for when it falls over
        const V3 X = { cosf(q.turn), sinf(q.turn), 0 }, Y = { -X.y, X.x, 0 }, Z = { 0, 0, 1 }; QlFrame o = { qdAt(q.x, q.y, q.z), X, Y, Z, {} }; if (q.lies == 2) { o.o.z += h * .1f; o.y = Y * -1; o.z = Z * -1; return o; } if (q.fall <= 0) return o;
        const float f = q.fall * q.fall; const V3 A = { cosf(q.dir), sinf(q.dir), 0 }, P = { -A.y, A.x, 0 }; o.z = norm(Z * (1 - f) + A * f); const V3 x = X * (1 - f) + P * f; o.x = norm(x - o.z * dot(x, o.z)); o.y = hvCross(o.z, o.x); o.o = o.o - A * (h * .05f * f); o.o.z += r * .1f * f; return o;
    }
    QlFrame hold(V3 at, V3 mid, float turn, bool mirror) const { const V3 X = { cosf(turn), sinf(turn), 0 }, Y = { -X.y, X.x, 0 }; return { at, mirror ? X * -1 : X, Y, { 0, 0, 1 }, mid }; }
    void place(const QlGame& G, float T) {
        parts.clear(); right.clear(); left.clear(); const QlDeskModels& D = *M; typedef QlDeskModels Q; const bool busy = G.phase == QlGame::DYING;
        for (int i = 0; i < QP_ALL; i++) { if (G.tool != QH_POINT && QlGame::toolOf(i) == G.tool) continue; QlItem q = G.desk.item[i]; if (i == QP_PHONE && G.ringing > 0 && G.reach <= 0) q.x += 2.5f * sinf(T * 70); parts.push_back({ &D.prop[i], stand(q, i == QP_MUG ? Q::MUG_R : Q::CAP_R, i == QP_MUG ? Q::MUG_H : Q::PILL_H) }); }
        const QlItem &m = G.desk.item[QP_MUG], &p = G.desk.item[QP_PHONE]; if (!m.lies && m.fall <= 0 && G.desk.coffee > .02f) { QlFrame f = stand(m, 1, 1); f.o.z += .1f * (.16f + .60f * G.desk.coffee); parts.push_back({ &D.coffee, f }); }
        // the receiver, and a cord that hangs between it and the phone
        const float rings = G.ringing > 0 && G.reach <= 0 ? 3 * fabsf(sinf(T * 70)) : 0; const bool off = G.callT >= 0 || G.offHook > 0 || (G.reach > 0 && G.reach < .5f); const float K = QD_METER / 10 * Q::PHONE; QlItem r = p; r.turn = off ? -.75f : 0; r.x = p.x + (off ? .14f : -.40f) * K; r.y = p.y + (off ? .06f : 0) * K; r.z = (off ? .60f : .46f) * K + rings; parts.push_back({ &D.receiver, stand(r, 1, 1) });
        const float c = cosf(r.turn), s = sinf(r.turn); const V3 a = V3{ r.x + s * .5f * K, r.y + c * .5f * K, r.z }, b = V3{ p.x - .60f * K, p.y + .30f * K, .10f * K }; cord.v.clear(); cord.t.clear(); V3 was = {}; for (int i = 0; i <= 14; i++) { const float t = i / 14.f, w = i * 2.4f; V3 q = a + (b - a) * t + V3{ 3 * cosf(w) - 10 * sinf(t * PI_), 14 * sinf(t * PI_), 3 * sinf(w) - 14 * sinf(t * PI_) }; q.z = std::max(2.f, q.z); const V3 u = V3{ q.x, -q.y, q.z } * (1 / (QD_METER / 10)); if (i) cord.bar(was, u, .022f, .022f, 4, QM_BLACK); was = u; } parts.push_back({ &cord, { {}, { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, {} } });
        // his right hand and what is in it. It is a bit above the desk until he presses
        const int pose = G.cramp > 0 ? QH_POINT : G.tool; const float press = G.busy > .08f ? sinf(sat((G.busy - .08f) / .24f) * PI_) : 0, up = busy && G.fallT > .5f ? 2.f : pose == QH_PEN && G.down ? 0.f : G.held >= 0 || (pose == QH_POINT && G.down) ? 3.f : 11 * (1 - press) + 1.2f * sinf(T * 1.3f); const V3 t = QL_TOUCH[pose];
        const QlFrame h = hold(qdAt(G.hx, G.hy, std::max(0.f, up) + 46 * smooth(0, .5f, G.rest) * smooth(150, 80, hypotf(G.hx - QlGame::HAND_X, G.hy - QlGame::HAND_Y))), { t.x, t.y, 0 }, clampv((330 - G.hx) * .0012f, -.24f, .40f), false); right.push_back({ &D.hand[pose], h }); if (pose != QH_POINT) { QlFrame k = h; k.mid = pose == QH_PEN ? h.mid : h.mid - D.toolAt[pose]; right.push_back({ &D.tool[pose], k }); }
        if (G.rest > .01f) { const V3 u = QL_TOUCH[QH_STAPLE]; const float in = smooth(0, 1, G.rest); right.push_back({ &D.rest, hold(qdAt(QlGame::REST_X, QlGame::REST_Y - 26 + 190 * (1 - in), -26), { u.x, u.y, 0 }, -.50f, true) }); }
        if (G.lens) { const V2 s2 = dot2(G.lx, G.ly); const V3 d = eye.ray(s2.x, s2.y), at = eye.eye + d * ((FAR_ - HOVER / QD_METER) / std::max(.2f, dot(d, eye.fwd))); R = (QL_LENS_R - .05f) * .1f * eye.per(at); const QlFrame f = hold(at, { QL_LENS.x, QL_LENS.y, QL_LENS.z }, clampv((200 - G.lx) * .0010f, -.22f, .16f), true); left.push_back({ &D.fist, f }); left.push_back({ &D.glass, f }); }
    }

    // ---- painting
    static u32 four(const std::vector<u32>& a, float u, float v, float d) { auto at = [&](float x, float y) { return a[(size_t)clampv((int)y, 0, QlSheet::H - 1) * QlSheet::W + clampv((int)x, 0, QlSheet::W - 1)]; }; return QlView::mix4(at(u - d, v - d), at(u + d, v - d), at(u - d, v + d), at(u + d, v + d), 128, 128) & 0xFFFFFF; }
    void table(u32* px, const QlGame& G) {                   // without the glass: the wood, and the form that lies on it
        const bool form = G.paper && G.slide <= 0; const std::vector<u32>* ink = form ? (G.sharp > 0 ? &G.paper->px : &G.paper->soft) : nullptr;
        for (int y = std::max(0, back); y < H; y++) {
            const V2 a = plane(.5f, y + .5f), b = plane(W - .5f, y + .5f); const float v = a.y, du = (b.x - a.x) / (W - 1); float u = a.x; const float q = v - QlGame::PY; u32* o = px + (size_t)y * W; const float fy = clampv((v - QlTop::Y0) * .5f - .5f, 0.f, QlTop::H / 2 - 1.01f); const int j = (int)fy; const u32 ey = (u32)((fy - j) * 256); const u32 *r0 = &top.half[(size_t)j * (QlTop::W / 2)], *r1 = r0 + QlTop::W / 2;
            for (int x = 0; x < W; x++, u += du) {
                const float p = u - QlGame::PX; if (form && p >= 0 && q >= 0 && p < QlSheet::W && q < QlSheet::H) { o[x] = four(*ink, p, q, du * .25f); continue; }
                const float fx = clampv((u - QlTop::X0) * .5f - .5f, 0.f, QlTop::W / 2 - 1.01f); const int i = (int)fx; u32 c = QlView::mix4(r0[i], r0[i + 1], r1[i], r1[i + 1], (u32)((fx - i) * 256), ey) & 0xFFFFFF; if (form && p >= 3 && q >= 4 && p < QlSheet::W + 3 && q < QlSheet::H + 4) c = mixu(c, 0, .45f); if (y < back + 2) c = mixu(c, y == back ? 0xC09058 : 0x583418, .7f); o[x] = c;
            }
        }
    }
    void slides(u32* px, const QlSheet& p, float cx, float cy, float size) const {   // a form on its way to or from a tray, over everything that stands there
        const float w = QlSheet::W * size / 2, h = QlSheet::H * size / 2; const V2 a = dot2(cx - w, cy - h), b = dot2(cx + w, cy + h); for (int y = std::max(0, (int)a.y - 1); y < std::min(H, (int)b.y + 5); y++) for (int x = std::max(0, (int)a.x - 3); x < std::min(W, (int)b.x + 5); x++) { const V2 q = plane(x + .5f, y + .5f); const float u = (q.x - cx + w) / size, v = (q.y - cy + h) / size; u32& o = px[(size_t)y * W + x]; if (u >= 0 && v >= 0 && u < QlSheet::W && v < QlSheet::H) o = four(p.soft, u, v, .5f / size); else if (u >= 6 / size && v >= 8 / size && u < QlSheet::W + 6 / size && v < QlSheet::H + 8 / size) o = mixu(o, 0, .40f); }
    }
    void shadows(u32* px, int w, int h, const QlLens& L, int from, std::initializer_list<const std::vector<QlPart>*> all) {   // everything that lies in the light, pressed flat on the table
        dark.assign((size_t)w * h, 0); const V3 s = L.sun * (1 / L.sun.z); std::vector<QlSeen> at; for (auto* list : all) for (auto& q : *list) {
            at.clear(); for (auto& c : q.m->v) { V3 p = q.to(c); p = p - s * std::max(0.f, p.z); p.z = 0; at.push_back(L.at(p)); }
            for (auto& T : q.m->t) { const QlSeen &a = at[T.a], &b = at[T.b], &c = at[T.c]; if (a.iz <= 0 || b.iz <= 0 || c.iz <= 0) continue; const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); if (fabsf(area) < 1e-4f) continue; const float k = 1 / area; const int y0 = std::max(from, (int)ceilf(std::min({ a.y, b.y, c.y }) - .5f)), y1 = std::min(h - 1, (int)floorf(std::max({ a.y, b.y, c.y }) - .5f)), x0 = std::max(0, (int)ceilf(std::min({ a.x, b.x, c.x }) - .5f)), x1 = std::min(w - 1, (int)floorf(std::max({ a.x, b.x, c.x }) - .5f));
                for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { if (dark[(size_t)y * w + x]) continue; const float X = x + .5f, Y = y + .5f, u = ((b.x - X) * (c.y - Y) - (b.y - Y) * (c.x - X)) * k, v = ((c.x - X) * (a.y - Y) - (c.y - Y) * (a.x - X)) * k; if (u >= 0 && v >= 0 && u + v <= 1) dark[(size_t)y * w + x] = 1; } } }
        for (int y = from; y < h; y++) for (int x = 0; x < w; x++) if (dark[(size_t)y * w + x]) { u32& o = px[(size_t)y * w + x]; o = mixu(o, 0x080404, .46f); }
    }
    static void smoke(u32* px, int w, int h, const QlLens& L, const std::vector<QlHaze>& all) {
        for (auto& q : all) { const V3 p = qdAt(q.p.x, q.p.y, q.p.z); const QlSeen s = L.at(p); if (s.iz <= 0) continue; const float a = q.t / q.life, r = q.r * (.6f + 1.3f * a) * L.per(p) / QD_METER, f = .62f * (1 - a) * smooth(0, .08f, a); for (int y = std::max(0, (int)(s.y - r)); y < std::min(h, (int)(s.y + r + 1)); y++) for (int x = std::max(0, (int)(s.x - r)); x < std::min(w, (int)(s.x + r + 1)); x++) { const float u = (x + .5f - s.x) / r, v = (y + .5f - s.y) / r, k = 1 - u * u - v * v; if (k > 0) { u32& o = px[(size_t)y * w + x]; o = mixu(o, 0xD0CCB8, f * std::min(1.f, k * 1.6f)); } } }
    }
    void wide(u32* px, const QlGame& G, float T) {           // all of it, except the glass and the hand that holds it
        top.follow(G.desk); QD.close = false; for (int i = 0; i < QP_ALL; i++) QD.ink[i] = G.desk.ink[i]; QD.hand = G.desk.handInk; if (G.paper) G.paper->blur(); if (G.leaving) G.leaving->blur(); place(G, T); table(px, G); shadows(px, W, H, eye, std::max(0, back), { &parts, &right, &left }); things.paint(px, W, H, eye, parts, { 1, 1, 1, 1 }, qdSkin); smoke(px, W, H, eye, G.desk.haze);
        const float mx = QlGame::PX + QlSheet::W / 2.f, my = QlGame::PY + QlSheet::H / 2.f; for (int i = 0; i < 2; i++) { const QlSheet* p = i ? G.leaving.get() : G.paper.get(); if (!p || G.slide <= 0) continue; const float s = i ? smooth(1, 0, G.slide) : smooth(0, 1, G.slide); slides(px, *p, mixf(mx, G.slideX, s), mixf(my, G.slideY, s), mixf(1, .28f, s)); }
        arms.paint(px, W, H, eye, right, { 1, 1, 1, 1 }, qdSkin);
    }
    // ---- the second picture
    static void carve(int x, int y, const char* s, u32 deep, u32 light) { int j = 0; const auto l = split(s, '\n'); for (auto& q : l) { const int X = x - textW(UI(), q) / 2, Y = y - (int)l.size() * 6 + 12 * j++; text(UI(), X + 1, Y + 1, q, light); text(UI(), X, Y, q, deep); } }
    void openEye(int cx, int cy, float T, V2 look) const {   // the knot. x and y are its middle, look: where to
        const float shut = fractf(T * .23f) < .04f ? 0.f : 1.f, l = std::max(1.f, hypotf(look.x, look.y)); for (int y = -9; y <= 9; y++) for (int x = -14; x <= 14; x++) { const float e = 1 - x * x / 169.f, h = 7.5f * e * shut; if (e <= 0 || fabsf((float)y) > h) continue; const float r = hypotf(x - look.x / l * 5, y - look.y / l * 2.5f); dot1(cx + x, cy + y, fabsf((float)y) > h - 1.2f ? 0x281408 : r < 2.2f ? 0x080404 : r < 4.6f ? 0x5C7C38 : hypotf(x + 6.f, y + 2.f) < 1.2f ? 0xB85040 : 0xE4D8B8); }
    }
    void bug(int x, int y, int step) const { fillB(x - 2, y - 1, 5, 3, 0x181410); dot1(x + 3, y, 0x181410); for (int i = -1; i <= 1; i++) { dot1(x + i * 2, y - 2 - ((i + step) & 1), 0x302820); dot1(x + i * 2, y + 2 + ((i + step + 1) & 1), 0x302820); } }
    void tinyMan(const QlGame& G, const QlTinyArt& A, const QlLens& L, int u0, int v0) const {   // the man in the suit. He stands upright in the picture, and whatever is in front of him hides him
        const QlTiny& t = G.tiny; if (!t.there()) return; const bool runs = t.state == QlTiny::RUNS; const HvSpr& s = runs ? *A.run[(int)(t.gone * .09f) & 1] : *A.face; if (!s.n) return; const int n = QlTiny::HIGH + 0, fx = (int)t.x - u0, fy = (int)t.y - v0; const bool flip = runs ? t.dir < 0 : t.state == QlTiny::LOOKS && t.dir < 0, tie = t.state == QlTiny::ACTS && t.t < QlTiny::DUD;
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            const int X = fx - n / 2 + x, Y = fy - n + 1 + y; if (!SF->c.in(X, Y)) continue; const float z = (n - y) / QlLens::LEAN; if (things2.near_(X, Y) > L.at(qdAt(t.x, t.y, z)).iz) continue; const int i = (flip ? n - 1 - x : x) * s.n / n, j = y * s.n / n; int hits = 0; u32 c = 0; for (int k = 0; k < 4; k++) { const u32 q = s.c[(size_t)std::min(s.n - 1, j + (k >> 1)) * s.n + std::min(s.n - 1, i + (k & 1))]; if (q >> 24) { hits++; c = q & 0xFFFFFF; } } if (hits < 2) continue;
            if (t.ink && fabsf((x - n / 2) * .3f + y - n * .42f) < 4 && abs(x - n / 2) < 8) c = mixu(c, t.ink == QH_YES ? 0x189848 : 0xE02028, .8f); SF->p[(size_t)Y * SF->w + X] = c;
        }
        if (tie && fractf(t.t * 2.2f) < .5f) { const int X = fx + 1, Y = fy - n * 60 / 100; fillB(X - 2, Y, 4, 2, 0xD8A888); }   // one hand at the tie
        for (float at : { QlTiny::DUD, QlTiny::SECOND }) { const float f = (t.t - at) / .4f; if (t.state == QlTiny::ACTS && f > 0 && f < (at == QlTiny::DUD ? 4.6f : 1)) { const float hop = f < 1 ? 26 * (1 - f * f) : 5 * fabsf(sinf(std::min(f, 2.6f) * 3)) * (f < 2.6f); fillB(fx + 9 + (int)std::min(f, 3.f), fy - 2 - (int)hop, 3, 3, 0x181820); } }
    }
    void close(const QlGame& G, float T, const QlBehind& room, const QlBehind& hud, const QlTinyArt& A, int print) {
        const int r = (int)R + 1, lx = (int)floorf(G.lx), ly = (int)floorf(G.ly), u0 = lx - r, v0 = ly - r; N = 2 * r + 1; seen.assign((size_t)N * N, 0x101010); Surf s = { seen.data(), N, N, { 0, 0, N, N } }, *was = SF; SF = &s; const V2 mid = dot2(G.lx, G.ly); const int BACK = (int)QlThings::BACK, rx = (int)(dot2(G.lx, QlThings::BACK).x * ABOVE) - r; (void)T;
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { const int u = u0 + x, v = v0 + y; u32& o = seen[(size_t)y * N + x]; if (v >= BACK) { const int i = clampv(u - QlTop::X0, 0, QlTop::W - 1), j = clampv(v - QlTop::Y0, 0, QlTop::H - 1); o = v >= BACK + 3 ? top.full[(size_t)j * QlTop::W + i] : v == BACK ? 0xC09058 : 0x583418; } else if (room.px) { const int i = clampv(rx + x, 0, room.w - 1), j = (int)(back * ABOVE) - (BACK - v); if (j >= 0 && j < room.h) o = room.px[(size_t)j * room.w + i]; } }
        for (auto& q : QL_HIDDEN) if (q.day < 0 || q.day == G.day) { const bool green = QlTop::mat(q.x, q.y); carve((int)q.x - u0, (int)q.y - v0, q.s, green ? 0x143020 : 0x1C0C04, green ? 0x4C7C5C : 0xA87848); } openEye((int)QlTop::EYE_X - u0, (int)QlTop::EYE_Y - v0, T, { G.hx - QlTop::EYE_X, G.hy - QlTop::EYE_Y });
        if (G.paper && G.slide <= 0) { const int px = (int)QlGame::PX - u0, py = (int)QlGame::PY - v0; for (int y = std::max(0, py); y < std::min(N, py + QlSheet::H + 4); y++) for (int x = std::max(0, px); x < std::min(N, px + QlSheet::W + 3); x++) { u32& o = seen[(size_t)y * N + x]; if (x < px + QlSheet::W && y < py + QlSheet::H) o = G.paper->px[(size_t)(y - py) * QlSheet::W + x - px]; else if (x >= px + 3 && y >= py + 4) o = mixu(o, 0, .45f); } const float b = fmodf((float)G.t * 11 + print * 37, 330); bug(px + 8 + (int)std::min(b, 254.f), py + 118 + (int)(4 * sinf(b * .11f)), (int)(b * .5f)); }
        QlLens L; L.flat = true; L.fwd = eye.fwd; L.up = eye.up; L.sun = eye.sun; L.f = QD_METER; L.eye = qdAt((float)lx, (float)ly); L.cx = L.cy = (float)r; QD.close = true; shadows(seen.data(), N, N, L, clampv(BACK - v0, 0, N), { &parts, &right }); things2.paint(seen.data(), N, N, L, parts, { 1, 1, 1, 1 }, qdSkin);
        if (G.tiny.state == QlTiny::GONE) { const int x = (int)G.tiny.x + 9 - u0, y = (int)G.tiny.y - v0; if (things2.near_(x, y) <= 0) { fillB(x - 5, y - 4, 11, 7, 0x20140C); fillB(x - 4, y - 3, 9, 5, 0x5C3C20); fillB(x - 1, y - 6, 3, 2, 0x20140C); dot1(x, y - 2, 0xE0B850); } }   // his briefcase
        tinyMan(G, A, L, u0, v0); smoke(seen.data(), N, N, L, G.desk.haze); arms2.paint(seen.data(), N, N, L, right, { 1, 1, 1, 1 }, qdSkin); QD.close = false;
        if (hud.px) { const int hx = (int)(mid.x * 2) - r, hy = (int)(mid.y * 2) - r; for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { const int i = hx + x, j = hy + y; if (i >= 0 && j >= 0 && i < hud.w && j < hud.h) if (const u32 c = hud.px[(size_t)j * hud.w + i]; !(c >> 24)) seen[(size_t)y * N + x] = c; } } SF = was;
    }
    void through(u32* px, const QlGame& G) {                 // puts it into the glass, and then the glass and the hand on top
        const V2 m = dot2(G.lx, G.ly); const int cx = (int)roundf(m.x), cy = (int)roundf(m.y), r = N / 2; for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { const int X = cx - r + x, Y = cy - r + y; if (X < 0 || Y < 0 || X >= W || Y >= H) continue; const float d = hypotf((float)x - r, (y - r) * 1.05f) / R; if (d > 1) continue; u32 o = seen[(size_t)y * N + x]; if (d > .90f) o = mixu(o, 0x203028, (d - .90f) * 5); const float s = (x - r) + (y - r) * 1.3f; if (s < -R * .98f && s > -R * 1.10f) o = mixu(o, 0xFFFFFF, .35f); px[(size_t)Y * W + X] = o; }
        arms.paint(px, W, H, eye, left, { 1, 1, 1, 1 }, qdSkin);
    }
    // is a secret in the middle of the glass? wall: where the scratches on the wall are, as a place on the desk
    bool finds(const QlGame& G, int id, V2 wall) const {
        auto near_ = [&](float x, float y, float r = 24) { return hypotf(G.lx - x, G.ly - y) < r; }; const QlItem &c = G.desk.item[QP_PILLS], &m = G.desk.item[QP_MUG]; const float up = QlLens::LEAN * QD_METER / 10;
        switch (id) { case QZ_CAP: return !c.lies && near_(c.x, c.y - QlDeskModels::PILL_H * up, 18); case QZ_MUG: return m.lies == 2 && near_(m.x, m.y - QlDeskModels::MUG_H * up); case QZ_WALL: return near_(wall.x, wall.y, 30); case QZ_PRINT: return G.paper && G.slide <= 0 && near_(QlGame::PX + 214, QlGame::PY + 226, 30); case QZ_EYE: return near_(QlTop::EYE_X, QlTop::EYE_Y, 18); }
        for (auto& q : QL_HIDDEN) if (q.id == id && (q.day < 0 || q.day == G.day) && near_(q.x, q.y, 28)) return !QlTop::mat(q.x, q.y) || !G.paper; return false;
    }
};
