// meshes.h - every model is built from code at startup: the bowl, the dial, people, paddles, the crowd.
// Vertex colour conventions read by mesh.frag: white takes the instance tint, pure magenta takes the instance's
// second colour (team trim), anything else is used as it is.
#pragma once
#include "base.h"
#include "font.h"
#include "sport.h"

enum MeshId { M_CUBE, M_SPHERE, M_GROUND, M_STANDS, M_ROOF, M_RIM, M_NUMERALS, M_SLATE, M_TOE, M_FRAME, M_FRAMEGLOW, M_LAMP, M_LAMPHEAD, M_TOWER, M_LIGHTBANK,
    M_TORSO, M_PELVIS, M_HEAD, M_CAP, M_UARM, M_FARM, M_THIGH, M_SHIN, M_PADDLE, M_MITT, M_FAN, M_BOARD, M_BULB, M_BALL, M_COUNT };
struct Vtx { float p[3]; int8_t n[4]; u8 c[4]; };
struct MeshRange { u32 first, count; };

struct MeshBuilder {
    std::vector<Vtx> v; MeshRange range[M_COUNT]; u8 col[4] = { 255, 255, 255, 255 }; vec3 ref = { 0, 0, 0 }; u32 seed = 1234;
    void color(float r, float g, float b) { col[0] = (u8)(clampf(r, 0, 1) * 255); col[1] = (u8)(clampf(g, 0, 1) * 255); col[2] = (u8)(clampf(b, 0, 1) * 255); col[3] = 255; }
    void magenta() { col[0] = 255; col[1] = 0; col[2] = 255; }
    void vert(vec3 p, vec3 n) { Vtx x; x.p[0] = p.x; x.p[1] = p.y; x.p[2] = p.z; n = norm(n); x.n[0] = (int8_t)(n.x * 127); x.n[1] = (int8_t)(n.y * 127); x.n[2] = (int8_t)(n.z * 127); x.n[3] = 0; memcpy(x.c, col, 4); v.push_back(x); }
    void tri(vec3 a, vec3 b, vec3 c) { vec3 n = cross(b - a, c - a); if (dot(n, (a + b + c) * (1 / 3.0f) - ref) < 0) { n = -n; vec3 t = b; b = c; c = t; } vert(a, n); vert(b, n); vert(c, n); }
    void triN(vec3 a, vec3 b, vec3 c, vec3 n) { vert(a, n); vert(b, n); vert(c, n); }
    void triS(vec3 a, vec3 b, vec3 c, vec3 na, vec3 nb, vec3 nc) { vert(a, na); vert(b, nb); vert(c, nc); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d) { tri(a, b, c); tri(a, c, d); }
    void quadN(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n) { triN(a, b, c, n); triN(a, c, d, n); }
    void box(vec3 lo, vec3 hi) { vec3 o = ref; ref = (lo + hi) * .5f; vec3 p[8] = { V(lo.x,lo.y,lo.z),V(hi.x,lo.y,lo.z),V(hi.x,lo.y,hi.z),V(lo.x,lo.y,hi.z),V(lo.x,hi.y,lo.z),V(hi.x,hi.y,lo.z),V(hi.x,hi.y,hi.z),V(lo.x,hi.y,hi.z) };
        quad(p[0], p[1], p[2], p[3]); quad(p[4], p[5], p[6], p[7]); quad(p[0], p[1], p[5], p[4]); quad(p[2], p[3], p[7], p[6]); quad(p[1], p[2], p[6], p[5]); quad(p[3], p[0], p[4], p[7]); ref = o; }
    // a box with a tapered top: bottom half-sizes (bx, bz), top half-sizes (tx, tz)
    void taper(float y0, float y1, float bx, float bz, float tx, float tz, float zoff = 0) { vec3 o = ref; ref = V(0, (y0 + y1) * .5f, zoff);
        vec3 p[8] = { V(-bx,y0,-bz + zoff),V(bx,y0,-bz + zoff),V(bx,y0,bz + zoff),V(-bx,y0,bz + zoff),V(-tx,y1,-tz + zoff),V(tx,y1,-tz + zoff),V(tx,y1,tz + zoff),V(-tx,y1,tz + zoff) };
        quad(p[0], p[1], p[2], p[3]); quad(p[4], p[5], p[6], p[7]); quad(p[0], p[1], p[5], p[4]); quad(p[2], p[3], p[7], p[6]); quad(p[1], p[2], p[6], p[5]); quad(p[3], p[0], p[4], p[7]); ref = o; }
    void sphere(vec3 c, vec3 r, int lat, int lon) {
        std::vector<vec3> P((lat + 1) * (lon + 1)); for (int i = 0; i <= lat; i++) for (int j = 0; j <= lon; j++) { float th = PI * i / lat, ph = 2 * PI * (j % lon) / lon; vec3 d = V(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)); P[i * (lon + 1) + j] = c + hmul(d, r); }
        auto N = [&](vec3 q) { return norm(hmul(q - c, V(1 / (r.x * r.x), 1 / (r.y * r.y), 1 / (r.z * r.z)))); };
        for (int i = 0; i < lat; i++) for (int j = 0; j < lon; j++) { vec3 a = P[i * (lon + 1) + j], b = P[i * (lon + 1) + j + 1], cc = P[(i + 1) * (lon + 1) + j + 1], d = P[(i + 1) * (lon + 1) + j];
            vec3 o = ref; ref = c; if (i > 0) { vec3 n = cross(b - a, cc - a); if (dot(n, a - c) < 0) triS(a, cc, b, N(a), N(cc), N(b)); else triS(a, b, cc, N(a), N(b), N(cc)); }
            if (i < lat - 1) { vec3 n = cross(cc - a, d - a); if (dot(n, a - c) < 0) triS(a, d, cc, N(a), N(d), N(cc)); else triS(a, cc, d, N(a), N(cc), N(d)); } ref = o; }
    }
    // smooth-sided frustum along y (from y0 radius r0 to y1 radius r1)
    void tube(vec3 c, float r0, float r1, float y0, float y1, int sides, bool caps = true) {
        for (int i = 0; i < sides; i++) { float a = 2 * PI * i / sides, b = 2 * PI * (i + 1) / sides; vec3 na = V(cosf(a), 0, sinf(a)), nb = V(cosf(b), 0, sinf(b));
            vec3 p0 = c + V(na.x * r0, y0, na.z * r0), p1 = c + V(nb.x * r0, y0, nb.z * r0), q0 = c + V(na.x * r1, y1, na.z * r1), q1 = c + V(nb.x * r1, y1, nb.z * r1);
            float sl = (r0 - r1) / fabsf(y1 - y0 + 1e-6f); vec3 ma = norm(na + V(0, sl, 0)), mb = norm(nb + V(0, sl, 0));
            triS(p0, q0, p1, ma, ma, mb); triS(p1, q0, q1, mb, ma, mb);
            if (caps) { vec3 o = ref; ref = c + V(0, (y0 + y1) * .5f, 0); tri(c + V(0, y0, 0), p0, p1); tri(c + V(0, y1, 0), q0, q1); ref = o; } }
    }
    void begin(int m) { range[m].first = (u32)v.size(); } void end(int m) { range[m].count = (u32)v.size() - range[m].first; }
    // ring sector piece between radii, at a height: horizontal (top) face
    void ringTop(float r0, float r1, float y, float a0, float a1, vec3 n = V(0, 1, 0)) { vec3 d0 = V(sinf(a0), 0, cosf(a0)), d1 = V(sinf(a1), 0, cosf(a1)); quadN(d0 * r0 + V(0, y, 0), d1 * r0 + V(0, y, 0), d1 * r1 + V(0, y, 0), d0 * r1 + V(0, y, 0), n); }
    void ringWall(float r, float y0, float y1, float a0, float a1, bool inward) { vec3 d0 = V(sinf(a0), 0, cosf(a0)), d1 = V(sinf(a1), 0, cosf(a1)); vec3 n0 = inward ? -d0 : d0, n1 = inward ? -d1 : d1;
        triS(d0 * r + V(0, y0, 0), d1 * r + V(0, y0, 0), d1 * r + V(0, y1, 0), n0, n1, n1); triS(d0 * r + V(0, y0, 0), d1 * r + V(0, y1, 0), d0 * r + V(0, y1, 0), n0, n1, n0); }

    void build() {
        begin(M_CUBE); color(1, 1, 1); box(V(-.5f, -.5f, -.5f), V(.5f, .5f, .5f)); end(M_CUBE);
        begin(M_SPHERE); color(1, 1, 1); sphere(V(0, 0, 0), V(1, 1, 1), 8, 12); end(M_SPHERE);
        begin(M_BALL); color(1, 1, 1); sphere(V(0, 0, 0), V(1, 1, 1), 10, 16); end(M_BALL);
        // the field: one big disc, textured entirely in the shader from world position
        begin(M_GROUND); color(1, 1, 1); { const float R[] = { 0, 1.5f, 4, 10, 20, 35, 50, 58, 62, 66, 130 }; int nr = 11, S = 120;
            for (int k = 0; k + 1 < nr; k++) for (int i = 0; i < S; i++) { float a0 = 2 * PI * i / S, a1 = 2 * PI * (i + 1) / S; if (k == 0) { vec3 d0 = V(sinf(a0), 0, cosf(a0)) * R[1], d1 = V(sinf(a1), 0, cosf(a1)) * R[1]; triN(V(0, 0, 0), d1, d0, V(0, 1, 0)); } else ringTop(R[k], R[k + 1], 0, a0, a1); } }
        end(M_GROUND);
        // the bowl: 19 stepped rows of seats rising away from the rim, aisles every 24 degrees
        begin(M_STANDS); { int S = 150; for (int j = 0; j < 19; j++) { float r0 = 66 + j * 2.2f, r1 = r0 + 2.2f, y = 2 + j * 1.6f; for (int i = 0; i < S; i++) { float a0 = 2 * PI * i / S, a1 = 2 * PI * (i + 1) / S; bool aisle = i % 10 == 0;
                    float sh = (j & 1) ? .30f : .27f; if (aisle) color(.42f, .42f, .44f); else color(sh * .55f, sh * .62f, sh * 1.15f); ringTop(r0, r1, y, a0, a1);
                    color(.22f, .22f, .25f); ringWall(r0, j == 0 ? 0.0f : y - 1.6f, y, a0, a1, true); } }
            color(.18f, .18f, .2f); for (int i = 0; i < S; i++) { float a0 = 2 * PI * i / S, a1 = 2 * PI * (i + 1) / S; ringWall(107.8f, 30.8f, 35, a0, a1, true); ringTop(107.8f, 109, 35, a0, a1); ringWall(109, 0, 35, a0, a1, false); } }
        end(M_STANDS);
        begin(M_ROOF); { int S = 96; for (int i = 0; i < S; i++) { float a0 = 2 * PI * i / S, a1 = 2 * PI * (i + 1) / S; color(.12f, .12f, .14f); ringTop(94, 112, 44, a0, a1, V(0, -1, 0)); color(.3f, .3f, .33f); ringTop(94, 112, 45.2f, a0, a1); ringWall(94, 44, 45.2f, a0, a1, true); }
            color(.25f, .25f, .28f); for (int i = 0; i < 24; i++) { float a = 2 * PI * i / 24; vec3 d = V(sinf(a), 0, cosf(a)); vec3 c = d * 108.4f; box(c + V(-.4f, 35, -.4f), c + V(.4f, 44, .4f)); } }
        end(M_ROOF);
        // the rim wall: padded, 1.4 m tall
        begin(M_RIM); { int S = 192; for (int i = 0; i < S; i++) { float a0 = 2 * PI * i / S, a1 = 2 * PI * (i + 1) / S; color(1, 1, 1); ringWall(RIM_R, 0, RIM_H, a0, a1, true); ringWall(RIM_R + .4f, 0, RIM_H + .05f, a0, a1, false); color(.85f, .85f, .85f); ringTop(RIM_R, RIM_R + .4f, RIM_H, a0, a1); } }
        end(M_RIM);
        // the twelve hour numerals painted on the inside of the rim, built from the scoreboard skeleton font
        begin(M_NUMERALS); color(1, 1, 1); for (int h = 1; h <= 12; h++) { char s[4]; snprintf(s, sizeof s, "%d", h); float a = (h - 6) * (PI / 6); vec3 d = V(sinf(a), 0, cosf(a)), rt = V(-cosf(a), 0, sinf(a)); float cs = .15f;
            int tw = 0; for (const char* c = s; *c; c++) tw += g_font.get(*c).skW + 1; tw -= 1; float x0 = -tw * cs * .5f;
            for (const char* c = s; *c; c++) { const FontGlyph& g = g_font.get(*c); for (int cy = 0; cy < 7; cy++) for (int cx = 0; cx < g.skW; cx++) if (g.sk[cy] >> cx & 1) { vec3 o = d * (RIM_R - .02f) + rt * (x0 + cx * cs + cs * .5f) + V(0, 1.22f - cy * cs, 0);
                        vec3 hx = rt * (cs * .46f), hy = V(0, cs * .46f, 0); vec3 o2 = o - d * .04f; quadN(o2 - hx - hy, o2 + hx - hy, o2 + hx + hy, o2 - hx + hy, -d); } x0 += (g.skW + 1) * cs; } }
        end(M_NUMERALS);
        begin(M_SLATE); color(1, 1, 1); box(V(-SLATE_HW, -.02f, SLATE_Z0), V(SLATE_HW, .025f, SLATE_Z1)); end(M_SLATE);
        begin(M_TOE); color(.55f, .38f, .24f); tube(V(0, 0, 0), 2.4f, 1.7f, -.02f, .16f, 24); end(M_TOE);
        begin(M_FRAME); color(.55f, .57f, .62f); { float x = FRAME_HW + .04f; box(V(-x - .03f, 0, -.03f), V(-x + .03f, FRAME_Y1 + .1f, .03f)); box(V(x - .03f, 0, -.03f), V(x + .03f, FRAME_Y1 + .1f, .03f)); box(V(-x - .2f, 0, -.2f), V(-x + .2f, .04f, .2f)); box(V(x - .2f, 0, -.2f), V(x + .2f, .04f, .2f)); } end(M_FRAME);
        begin(M_FRAMEGLOW); color(1, 1, 1); { float x = FRAME_HW, t = .018f; box(V(-x - t, FRAME_Y0 - t, -t), V(x + t, FRAME_Y0 + t, t)); box(V(-x - t, FRAME_Y1 - t, -t), V(x + t, FRAME_Y1 + t, t)); box(V(-x - t, FRAME_Y0, -t), V(-x + t, FRAME_Y1, t)); box(V(x - t, FRAME_Y0, -t), V(x + t, FRAME_Y1, t)); } end(M_FRAMEGLOW);
        begin(M_LAMP); color(.2f, .2f, .22f); tube(V(0, 0, 0), .35f, .3f, 0, .12f, 12); color(.62f, .6f, .55f); tube(V(0, 0, 0), .06f, .05f, .1f, 2.3f, 10); color(.2f, .2f, .22f); tube(V(0, 0, 0), .2f, .22f, 2.3f, 2.38f, 10); end(M_LAMP);
        begin(M_LAMPHEAD); color(1, 1, 1); sphere(V(0, 2.55f, 0), V(.2f, .2f, .2f), 6, 10); end(M_LAMPHEAD);
        begin(M_TOWER); color(.3f, .3f, .33f); box(V(-.5f, 0, -.5f), V(.5f, 18, .5f)); box(V(-5, 17, -.6f), V(5, 18, .6f)); box(V(-5, 21.5f, -.6f), V(5, 22.2f, .6f)); color(.16f, .16f, .18f); box(V(-5, 18, -.5f), V(5, 21.5f, .3f)); end(M_TOWER);
        begin(M_LIGHTBANK); color(1, 1, 1); for (int y = 0; y < 2; y++) for (int x = 0; x < 6; x++) { float cx = -4.1f + x * 1.64f, cy = 18.95f + y * 1.65f; quadN(V(cx - .7f, cy - .7f, -.52f), V(cx + .7f, cy - .7f, -.52f), V(cx + .7f, cy + .7f, -.52f), V(cx - .7f, cy + .7f, -.52f), V(0, 0, -1)); } end(M_LIGHTBANK);
        // a person, in parts. Torso origin at the waist, limbs hang down -y from their joint, forward is +z.
        begin(M_TORSO); color(1, 1, 1); taper(0, .52f, .155f, .105f, .215f, .125f); magenta(); box(V(-.08f, .5f, -.1f), V(.08f, .545f, .12f)); box(V(.205f, .1f, -.06f), V(.222f, .48f, .06f)); box(V(-.222f, .1f, -.06f), V(-.205f, .48f, .06f));
            box(V(-.16f, -.01f, -.112f), V(.16f, .035f, .112f)); end(M_TORSO);
        begin(M_PELVIS); color(1, 1, 1); taper(-.14f, .02f, .17f, .11f, .16f, .105f); end(M_PELVIS);
        begin(M_HEAD); color(1, 1, 1); tube(V(0, 0, 0), .05f, .05f, -.02f, .08f, 8, false); sphere(V(0, .16f, .01f), V(.105f, .125f, .115f), 7, 10); color(.15f, .1f, .08f); box(V(-.055f, .17f, .1f), V(-.02f, .19f, .125f)); box(V(.02f, .17f, .1f), V(.055f, .19f, .125f)); end(M_HEAD);
        begin(M_CAP); color(1, 1, 1); { std::vector<Vtx> keep; sphere(V(0, .2f, .01f), V(.115f, .1f, .125f), 6, 10); } magenta(); taper(.205f, .215f, .1f, .07f, .1f, .07f, .16f); end(M_CAP);
        begin(M_UARM); color(1, 1, 1); tube(V(0, 0, 0), .058f, .05f, 0, -.29f, 8); sphere(V(0, 0, 0), V(.065f, .065f, .065f), 4, 8); end(M_UARM);
        begin(M_FARM); color(1, 1, 1); tube(V(0, 0, 0), .045f, .036f, 0, -.26f, 8); sphere(V(0, -.3f, 0), V(.045f, .055f, .04f), 4, 8); end(M_FARM);
        begin(M_THIGH); color(1, 1, 1); tube(V(0, 0, 0), .085f, .062f, 0, -.44f, 8); end(M_THIGH);
        begin(M_SHIN); color(1, 1, 1); tube(V(0, 0, 0), .06f, .045f, 0, -.4f, 8); color(.06f, .06f, .07f); box(V(-.05f, -.47f, -.07f), V(.05f, -.39f, .15f)); magenta(); box(V(-.052f, -.44f, .0f), V(.052f, -.425f, .1f)); end(M_SHIN);
        begin(M_PADDLE); color(.12f, .1f, .09f); tube(V(0, 0, 0), .02f, .018f, -.05f, .32f, 6); color(.86f, .66f, .42f); box(V(-.055f, .32f, -.017f), V(.055f, 1.12f, .017f)); color(.7f, .5f, .3f); box(V(-.058f, .32f, -.02f), V(.058f, .36f, .02f)); end(M_PADDLE);
        begin(M_MITT); color(.42f, .24f, .1f); sphere(V(0, -.02f, .02f), V(.075f, .1f, .05f), 5, 8); end(M_MITT);
        begin(M_FAN); color(1, 1, 1); taper(0, .5f, .17f, .1f, .2f, .11f); color(.78f, .58f, .44f); sphere(V(0, .63f, 0), V(.1f, .12f, .1f), 4, 6); end(M_FAN);
        begin(M_BOARD); color(.07f, .07f, .08f); box(V(-24, -10, -1), V(24, 10, 1)); color(.3f, .3f, .33f); box(V(-25, -11, -.6f), V(25, -10, .6f)); box(V(-25, 10, -.6f), V(25, 11, .6f)); box(V(-25, -10, -.6f), V(-24, 10, .6f)); box(V(24, -10, -.6f), V(25, 10, .6f)); color(.25f, .25f, .27f); box(V(-14, -26, -1), V(-12, -10, 1)); box(V(12, -26, -1), V(14, -10, 1)); end(M_BOARD);
        begin(M_BULB); color(1, 1, 1); box(V(-.5f, -.5f, -.5f), V(.5f, .5f, .5f)); end(M_BULB);
    }
};
