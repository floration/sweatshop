// signs.h - flat boards with lettering and pictures on them, made of triangles: road signs, billboards, shop names.
// Included by track.h, after its mesh builder.
#pragma once

static const GlyphDef* glyphOf(char c) { for (int i = 0; i < NGLYPH; i++) if (GLYPHS[i].c == c) return &GLYPHS[i]; return 0; }
static float lettersW(const char* s, float size) { float x = 0; for (; *s; s++) { const GlyphDef* g = glyphOf(*s); x += g ? g->w + 1.6f : 4.0f; } return tmax(x - 1.6f, 0.1f) * size / 10; }

static const int MSIGN = 29;   // painted sheet metal, lit up a little at night
struct Sign {   // a board seen from the front: o its middle, r to the reader's right, u up, n towards the reader
    TB& t; vec3 o, r, u, n;
    Sign(TB& tb, vec3 o_, vec3 r_, vec3 u_, vec3 n_) : t(tb), o(o_), r(r_), u(u_), n(n_) {}
    vec3 at(float x, float y, float up) const { return o + r * x + u * y + n * up; }
    void quad(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, vec3 c, float up, int m = MSIGN) { t.quad(at(ax, ay, up), at(bx, by, up), at(cx, cy, up), at(dx, dy, up), n, c, m); }
    void rect(float x, float y, float hx, float hy, vec3 c, float up = .03f, int m = MSIGN) { quad(x - hx, y - hy, x + hx, y - hy, x + hx, y + hy, x - hx, y + hy, c, up, m); }
    void line(float ax, float ay, float bx, float by, float w, vec3 c, float up = .06f, int m = MSIGN) { float dx = bx - ax, dy = by - ay, l = len2d(dx, dy); if (l < 1e-5f) return; dx *= w / l; dy *= w / l; quad(ax - dx + dy, ay - dy - dx, bx + dx + dy, by + dy - dx, bx + dx - dy, by + dy + dx, ax - dx - dy, ay - dy + dx, c, up, m); }
    void disc(float x, float y, float rx, float ry, vec3 c, float up = .05f, float a0 = 0, float a1 = 2 * PI, int k = 14, int m = MSIGN) { for (int i = 0; i < k; i += 2) { float a = lerpf(a0, a1, i / (float)k), b = lerpf(a0, a1, (i + 1) / (float)k), d = lerpf(a0, a1, (i + 2) / (float)k); quad(x, y, x + cosf(a) * rx, y + sinf(a) * ry, x + cosf(b) * rx, y + sinf(b) * ry, x + cosf(d) * rx, y + sinf(d) * ry, c, up, m); } }
    // lettering centred on x with its feet at y, made smaller if it would come out wider than maxW
    void text(float x, float y, float size, float maxW, const char* s, vec3 c, float up = .06f, int m = MSIGN) {
        float w = lettersW(s, size); if (w > maxW) { size *= maxW / w; w = maxW; } float k = size / 10, px = x - w / 2;
        for (; *s; s++) { const GlyphDef* g = glyphOf(*s); if (!g) { px += 4 * k; continue; } auto hx = [](char q) { return (float)(q <= '9' ? q - '0' : q - 'A' + 10); };
            float P[24][2]; int np = 0; bool cl = false; for (const char* q = g->s;; q++) {
                if (!*q || *q == ';') { if (cl && np) { P[np][0] = P[0][0]; P[np][1] = P[0][1]; np++; } if (np == 1) rect(px + P[0][0] * k, y + P[0][1] * k, 1.1f * k, 1.1f * k, c, up, m); for (int i = 0; i + 1 < np; i++) line(px + P[i][0] * k, y + P[i][1] * k, px + P[i + 1][0] * k, y + P[i + 1][1] * k, .82f * k, c, up, m); np = 0; cl = false; if (!*q) break; }
                else if (*q == 'c') cl = true; else if (*q != ' ' && np < 22) { P[np][0] = hx(q[0]); P[np][1] = hx(q[1]); np++; q++; } }
            px += (g->w + 1.6f) * k; } }
    void frame(float hx, float hy, float w, vec3 c, float up = .05f) { rect(0, hy - w, hx, w, c, up); rect(0, w - hy, hx, w, c, up); rect(hx - w, 0, w, hy, c, up); rect(w - hx, 0, w, hy, c, up); }
    void back(float hx, float hy, float d = .03f) { t.box(o - n * (d + .005f), r, u, n, V(hx, hy, d), V(.34f, .35f, .37f), 6); }
};

// what the county advertises. Every business here is made up
struct Ad { const char* big; const char* small_; int art; float bg[3], fg[3], ac[3]; };
static const Ad ADS[] = {
    { "BIG SAL'S", "BURGERS - NEXT EXIT", 0, { .50f,.045f,.03f }, { .92f,.84f,.62f }, { .95f,.55f,.05f } },
    { "FIZZARD", "COLD SINCE 1958", 1, { .02f,.17f,.32f }, { .90f,.92f,.92f }, { .95f,.22f,.05f } },
    { "GRIPWELL", "TIRES THAT STAY PUT", 2, { .85f,.55f,.03f }, { .03f,.03f,.035f }, { .03f,.03f,.035f } },
    { "SLEEPY OWL", "MOTEL - COLOR TV", 3, { .025f,.03f,.12f }, { .95f,.80f,.35f }, { .95f,.80f,.35f } },
    { "PALOMA COAST", "COME FOR THE CLIFFS", 4, { .05f,.38f,.42f }, { .95f,.92f,.82f }, { .95f,.62f,.20f } },
    { "LAST FUEL", "87 KM TO THE NEXT", 5, { .80f,.78f,.70f }, { .48f,.04f,.03f }, { .48f,.04f,.03f } },
    { "KESSAI", "LIGHTER IS FASTER", 6, { .75f,.76f,.78f }, { .04f,.05f,.07f }, { .55f,.03f,.03f } },
    { "OUT BY MONDAY", "BAIL BONDS - ALL NIGHT", 7, { .04f,.20f,.09f }, { .92f,.90f,.75f }, { .90f,.68f,.10f } },
    { "WE'RE FASTER", "VERANO COUNTY POLICE", 7, { .02f,.05f,.18f }, { .88f,.90f,.94f }, { .85f,.65f,.20f } },
    { "MUD & CO", "COFFEE, NOT MUD", 8, { .16f,.075f,.035f }, { .92f,.80f,.60f }, { .92f,.80f,.60f } },
    { "PRICKLY PETE'S", "CACTUS PIE - 2 KM", 9, { .62f,.32f,.12f }, { .96f,.90f,.72f }, { .06f,.28f,.09f } },
    { "BOLT & SON", "BATTERIES WHILE YOU WAIT", 5, { .05f,.05f,.06f }, { .95f,.80f,.05f }, { .95f,.80f,.05f } },
};
static const int NADS = sizeof ADS / sizeof ADS[0];

static void adArt(Sign& g, int art, float x, float y, float k, vec3 a, vec3 bg) {   // k: half its height
    vec3 bk = V(.03f, .03f, .035f), wh = V(.88f, .87f, .82f); switch (art) {
    case 0: g.disc(x, y + .05f * k, 1.1f * k, .85f * k, V(.62f, .30f, .08f), .05f, 0, PI); g.rect(x, y - .02f * k, 1.16f * k, .09f * k, V(.16f, .42f, .06f), .06f); g.rect(x, y - .20f * k, 1.08f * k, .12f * k, V(.17f, .07f, .035f), .06f); g.rect(x, y - .36f * k, 1.12f * k, .06f * k, V(.92f, .60f, .06f), .06f); g.rect(x, y - .60f * k, 1.05f * k, .18f * k, V(.62f, .30f, .08f), .06f); for (int i = 0; i < 5; i++) g.rect(x + (i - 2) * .36f * k, y + (.55f - .10f * abs(i - 2)) * k, .07f * k, .035f * k, V(.92f, .80f, .55f), .07f); break;
    case 1: g.rect(x, y - .30f * k, .42f * k, .68f * k, a); g.quad(x - .42f * k, y + .38f * k, x + .42f * k, y + .38f * k, x + .16f * k, y + .72f * k, x - .16f * k, y + .72f * k, a, .05f); g.rect(x, y + .82f * k, .15f * k, .14f * k, a); g.rect(x, y + .99f * k, .19f * k, .05f * k, wh); g.rect(x, y - .22f * k, .42f * k, .26f * k, wh, .06f); g.line(x - .2f * k, y - .34f * k, x + .2f * k, y - .10f * k, .05f * k, a, .07f); for (int i = 0; i < 6; i++) g.disc(x + (i % 2 ? .75f : -.72f) * k, y + (-.7f + i * .32f) * k, (.07f + .02f * (i % 3)) * k, (.07f + .02f * (i % 3)) * k, wh, .05f, 0, 2 * PI, 8); break;
    case 2: g.disc(x, y, k, k, bk, .05f, 0, 2 * PI, 20); g.disc(x, y, .62f * k, .62f * k, V(.55f, .56f, .58f), .06f, 0, 2 * PI, 20); g.disc(x, y, .16f * k, .16f * k, bk, .08f, 0, 2 * PI, 8); for (int i = 0; i < 5; i++) { float q = i * 2 * PI / 5 + .3f; g.line(x + cosf(q) * .28f * k, y + sinf(q) * .28f * k, x + cosf(q) * .46f * k, y + sinf(q) * .46f * k, .07f * k, bk, .08f); } for (int i = 0; i < 20; i++) { float q = i * PI / 10; g.line(x + cosf(q) * .84f * k, y + sinf(q) * .84f * k, x + cosf(q + .08f) * .96f * k, y + sinf(q + .08f) * .96f * k, .025f * k, V(.20f, .20f, .21f), .07f); } break;
    case 3: g.disc(x, y, .85f * k, .85f * k, a, .05f, 0, 2 * PI, 20); g.disc(x + .34f * k, y + .18f * k, .74f * k, .74f * k, bg, .06f, 0, 2 * PI, 20); for (int i = 0; i < 3; i++) { float sx = x + (.30f + .32f * (i % 2)) * k, sy = y + (.45f - i * .40f) * k; g.line(sx - .1f * k, sy, sx + .1f * k, sy, .025f * k, a, .07f); g.line(sx, sy - .1f * k, sx, sy + .1f * k, .025f * k, a, .07f); } break;
    case 4: { g.disc(x + .35f * k, y + .30f * k, .42f * k, .42f * k, a); g.disc(x, y - .95f * k, 1.25f * k, .55f * k, V(.80f, .66f, .42f), .06f, 0, PI); vec3 tr = V(.16f, .09f, .05f), lf = V(.05f, .26f, .10f); g.line(x - .25f * k, y - .6f * k, x - .10f * k, y + .1f * k, .06f * k, tr, .07f); g.line(x - .10f * k, y + .1f * k, x - .15f * k, y + .6f * k, .05f * k, tr, .07f); for (int i = 0; i < 6; i++) { float q = -.35f + i * .77f, cx = x - .15f * k + cosf(q) * .36f * k, cy = y + .6f * k + sinf(q) * .22f * k; g.line(x - .15f * k, y + .6f * k, cx, cy, .06f * k, lf, .08f); g.line(cx, cy, cx + cosf(q) * .28f * k, cy - .24f * k, .045f * k, lf, .08f); } } break;
    case 5: g.quad(x + .10f * k, y + k, x + .45f * k, y + k, x + .10f * k, y + .12f * k, x - .55f * k, y - .05f * k, a, .05f); g.quad(x + .55f * k, y + .15f * k, x - .20f * k, y - k, x - .02f * k, y - .05f * k, x - .02f * k, y + .15f * k, a, .055f); g.rect(x + .02f * k, y + .05f * k, .10f * k, .10f * k, a, .06f); break;
    case 6: g.quad(x - 1.2f * k, y - .30f * k, x + 1.2f * k, y - .30f * k, x + 1.15f * k, y + .02f * k, x - 1.2f * k, y + .10f * k, a, .05f); g.quad(x - .75f * k, y + .08f * k, x + .65f * k, y + .04f * k, x + .25f * k, y + .42f * k, x - .48f * k, y + .42f * k, a, .055f); g.quad(x - .62f * k, y + .10f * k, x + .48f * k, y + .08f * k, x + .20f * k, y + .35f * k, x - .42f * k, y + .35f * k, V(.10f, .12f, .15f), .06f); for (int i = -1; i <= 1; i += 2) { g.disc(x + i * .72f * k, y - .30f * k, .25f * k, .25f * k, bk, .065f); g.disc(x + i * .72f * k, y - .30f * k, .14f * k, .14f * k, V(.6f, .6f, .62f), .075f, 0, 2 * PI, 10); } for (int i = 0; i < 3; i++) g.rect(x - (1.65f - .12f * i) * k, y + (.05f - .17f * i) * k, .25f * k, .025f * k, a, .05f); break;
    case 7: for (int i = 0; i < 5; i++) { float q = PI / 2 + i * 2 * PI / 5, w = PI / 5; g.quad(x, y, x + cosf(q - w) * .42f * k, y + sinf(q - w) * .42f * k, x + cosf(q) * k, y + sinf(q) * k, x + cosf(q + w) * .42f * k, y + sinf(q + w) * .42f * k, a, .05f); g.disc(x + cosf(q) * k, y + sinf(q) * k, .09f * k, .09f * k, a, .055f, 0, 2 * PI, 8); } g.disc(x, y, .24f * k, .24f * k, bg, .06f); g.disc(x, y, .15f * k, .15f * k, a, .07f); break;
    case 8: g.quad(x - .50f * k, y - .70f * k, x + .40f * k, y - .70f * k, x + .55f * k, y + .20f * k, x - .65f * k, y + .20f * k, a, .05f); g.disc(x + .55f * k, y - .20f * k, .30f * k, .30f * k, a, .045f); g.disc(x + .55f * k, y - .20f * k, .16f * k, .16f * k, bg, .048f); g.rect(x - .05f * k, y - .80f * k, .80f * k, .05f * k, a); for (int i = -1; i <= 1; i++) { float q = x + (-.05f + i * .30f) * k; g.line(q, y + .35f * k, q + .10f * k, y + .55f * k, .035f * k, a); g.line(q + .10f * k, y + .55f * k, q, y + .75f * k, .035f * k, a); g.line(q, y + .75f * k, q + .10f * k, y + .95f * k, .035f * k, a); } break;
    default: g.rect(x, y - .05f * k, .20f * k, .85f * k, a); g.disc(x, y + .80f * k, .20f * k, .20f * k, a, .05f, 0, PI, 8); g.line(x - .20f * k, y - .15f * k, x - .60f * k, y - .15f * k, .12f * k, a); g.line(x - .60f * k, y - .10f * k, x - .60f * k, y + .35f * k, .12f * k, a); g.line(x + .20f * k, y + .10f * k, x + .55f * k, y + .10f * k, .12f * k, a); g.line(x + .55f * k, y + .14f * k, x + .55f * k, y + .55f * k, .12f * k, a); for (int i = 0; i < 7; i++) g.rect(x + (i % 2 ? .07f : -.07f) * k, y + (-.7f + i * .22f) * k, .012f * k, .05f * k, wh, .07f); break; }
}
static void adBoard(Sign& g, float hx, float hy, int which) {
    const Ad& a = ADS[which % NADS]; vec3 bg = V(a.bg[0], a.bg[1], a.bg[2]), fg = V(a.fg[0], a.fg[1], a.fg[2]), ac = V(a.ac[0], a.ac[1], a.ac[2]); bool left = which % 2 == 0; float ax = hx * (left ? -.66f : .66f), tx = hx * (left ? .24f : -.24f), tw = hx * 1.24f;
    g.back(hx + .08f, hy + .08f, .07f); g.rect(0, 0, hx, hy, bg, .01f); g.rect(0, -hy * .90f, hx, hy * .10f, ac, .03f); g.frame(hx, hy, .05f, V(.75f, .75f, .72f), .035f);
    adArt(g, a.art, ax, hy * .06f, hy * .62f, ac, bg); g.text(tx, hy * .02f, hy * .62f, tw, a.big, fg); g.text(tx, -hy * .48f, hy * .28f, tw, a.small_, fg);
}
