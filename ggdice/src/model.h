// model.h - shapes, numbering, the look of a die, a whole set, ready-made looks, and the save format
#pragma once
#include "base.h"

struct quat { float x = 0, y = 0, z = 0, w = 1; };
static vec3 cross(vec3 a, vec3 b) { return vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static float len(vec3 a) { return sqrtf(dot(a, a)); }
static quat qmul(quat a, quat b) { return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }; }
static quat qnorm(quat q) { float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); if (l < 1e-9f) return quat(); l = 1 / l; return { q.x * l, q.y * l, q.z * l, q.w * l }; }
static quat qaxis(vec3 a, float t) { a = norm(a); float s = sinf(t / 2); return { a.x * s, a.y * s, a.z * s, cosf(t / 2) }; }
static vec3 qrot(quat q, vec3 v) { vec3 u(q.x, q.y, q.z), t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
static quat qconj(quat q) { return { -q.x, -q.y, -q.z, q.w }; }
static quat qbetween(vec3 a, vec3 b) { float d = dot(a, b); if (d < -.9999f) { vec3 s = fabsf(a.x) < .8f ? vec3(1, 0, 0) : vec3(0, 0, 1); return qaxis(cross(a, s), PI); } vec3 c = cross(a, b); return qnorm({ c.x, c.y, c.z, 1 + d }); }

// ---- shapes ----
enum { D4, D6, D8, D10, D100, D12, D20, D30, SHAPES };
static const char* SHAPE_NAME[SHAPES] = { "D4", "D6", "D8", "D10", "D%", "D12", "D20", "D30" };
struct Shape { std::vector<vec3> n, c, up, verts; std::vector<std::vector<int>> fv; std::vector<int> num, opp; float d = 1, half = 1, R = 1; };   // unit scale: R is the distance to the furthest corner
static Shape g_shape[SHAPES];
static void numberFaces(Shape& s, bool zero) {   // opposite sides add up to the same total, and corners are kept as even as possible
    int n = (int)s.n.size(); s.num.assign(n, 0); s.opp.assign(n, -1); for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (dot(s.n[i], s.n[j]) < -.999f) s.opp[i] = j;
    int base = zero ? 0 : 1; if (s.opp[0] < 0) { for (int i = 0; i < n; i++) s.num[i] = i + base; return; }
    std::vector<int> pr; for (int i = 0; i < n; i++) if (s.opp[i] > i) pr.push_back(i); int m = (int)pr.size(); std::vector<int> val(m); for (int i = 0; i < m; i++) val[i] = i;
    auto put = [&]() { for (int i = 0; i < m; i++) { s.num[pr[i]] = val[i] + base; s.num[s.opp[pr[i]]] = n - 1 - val[i] + base; } };
    auto cost = [&]() { put(); float mean = (n - 1) * .5f + base, c = 0; for (size_t v = 0; v < s.verts.size(); v++) { float t = 0; int k = 0; for (int f = 0; f < n; f++) for (int q : s.fv[f]) if (q == (int)v) t += s.num[f] - mean, k++; c += t * t / std::max(1, k); } return c; };
    Rng r(n * 17 + 3); float best = cost(); for (int it = 0; it < 6000; it++) { int a = r.i(m), b = r.i(m); std::vector<int> o = val; if (a == b) val[a] = n - 1 - val[a]; else std::swap(val[a], val[b]); float c = cost(); if (c <= best) best = c; else val = o; } put();
}
static void makeShapes() {
    const float P = 1.6180339887f; auto cyc = [](std::vector<vec3>& v, float a, float b, float c) { for (int i = 0; i < 8; i++) { float x = i & 1 ? -a : a, y = i & 2 ? -b : b, z = i & 4 ? -c : c; if ((a == 0 && (i & 1)) || (b == 0 && (i & 2)) || (c == 0 && (i & 4))) continue; v.push_back(vec3(x, y, z)); v.push_back(vec3(z, x, y)); v.push_back(vec3(y, z, x)); } };
    static const float SIZE[SHAPES] = { 1.32f, 1.28f, 1.18f, 1.2f, 1.2f, 1.14f, 1.2f, 1.26f };
    for (int k = 0; k < SHAPES; k++) {
        Shape& s = g_shape[k]; std::vector<vec3>& n = s.n;
        if (k == D4) n = { vec3(1, 1, 1), vec3(1, -1, -1), vec3(-1, 1, -1), vec3(-1, -1, 1) };
        if (k == D6) cyc(n, 1, 0, 0);
        if (k == D8) for (int i = 0; i < 8; i++) n.push_back(vec3(i & 1 ? -1.f : 1.f, i & 2 ? -1.f : 1.f, i & 4 ? -1.f : 1.f));
        if (k == D10 || k == D100) for (int i = 0; i < 10; i++) { float a = i * PI / 5, e = .73f; n.push_back(vec3(cosf(a) * cosf(e), (i & 1 ? -1.f : 1.f) * sinf(e), sinf(a) * cosf(e))); }
        if (k == D12) cyc(n, 0, 1, P);
        if (k == D20) { for (int i = 0; i < 8; i++) n.push_back(vec3(i & 1 ? -1.f : 1.f, i & 2 ? -1.f : 1.f, i & 4 ? -1.f : 1.f)); cyc(n, 0, 1 / P, P); }
        if (k == D30) { cyc(n, 1, 0, 0); cyc(n, .5f, P / 2, P * P / 2); }
        for (auto& v : n) v = norm(v); int N = (int)n.size(); s.fv.assign(N, {});
        for (int a = 0; a < N; a++) for (int b = a + 1; b < N; b++) for (int c = b + 1; c < N; c++) {
            vec3 bc = cross(n[b], n[c]); float det = dot(n[a], bc); if (fabsf(det) < 1e-4f) continue; vec3 v = (bc + cross(n[c], n[a]) + cross(n[a], n[b])) * (1 / det); bool in = true; for (auto& q : n) if (dot(q, v) > 1.0001f) in = false; if (!in) continue;
            bool dup = false; for (auto& w : s.verts) if (len(w - v) < 1e-3f) dup = true; if (!dup) s.verts.push_back(v);
        }
        for (auto& v : s.verts) s.R = std::max(s.R, len(v)); float sc = SIZE[k] / s.R; s.R = SIZE[k]; s.d = sc; for (auto& v : s.verts) v = v * sc; s.half = 1e9f;
        for (int f = 0; f < N; f++) {
            vec3 c; for (int i = 0; i < (int)s.verts.size(); i++) if (dot(s.verts[i], n[f]) > s.d - 1e-3f) { s.fv[f].push_back(i); c = c + s.verts[i]; } c = c * (1.f / s.fv[f].size());
            vec3 up; float best = -1; for (int i : s.fv[f]) { float w = len(s.verts[i] - c); if (k == D10 || k == D100) w = fabsf(s.verts[i].y); if (w > best + 1e-3f) { best = w; up = s.verts[i] - c; } }
            if (k == D6) up = fabsf(n[f].y) > .9f ? vec3(0, 0, -1) : vec3(0, 1, 0); if (k == D10 || k == D100) c = c - norm(up) * (s.R * .04f);
            s.c.push_back(c); s.up.push_back(norm(up - n[f] * dot(up, n[f]))); float in = 1e9f; for (int g = 0; g < N; g++) if (g != f) { float q = dot(n[f], n[g]); if (q > -.99f) in = std::min(in, (s.d - dot(c, n[g])) / sqrtf(std::max(1e-6f, 1 - q * q))); }
            s.half = std::min(s.half, k == D4 ? best * 1.0f : in);
        }
        numberFaces(s, k == D10 || k == D100);
    }
}

// ---- the look of a die ----
enum { F_OPA_A, F_OPA_B, F_PATTERN, F_PSCALE, F_SWIRL, F_CONTRAST, F_TINT, F_IOR, F_GLIT, F_GLITSZ, F_HOLO, F_FOIL, F_FOILSZ, F_ROUGH, F_IRID, F_DISP, F_METAL, F_ROUND, F_CORE, F_CORESZ, F_INKMETAL, F_INKGLOW, F_TRIM, F_NUMSZ, NF };
enum { K_A, K_B, K_GLIT, K_FOIL, K_CORE, K_INK, NK };
static const char* PATTERNS[8] = { "Solid", "Swirl", "Marble", "Fade", "Layers", "Smoke", "Speckle", "Ribbons" };
static const char* CORES[6] = { "Nothing", "Pearl", "Eyeball", "Planet", "Ember", "Liquid metal" };
struct Look {
    float f[NF] = { .05f, .5f, 0, 3, .5f, .5f, .5f, 1.56f, 0, .4f, 0, 0, .5f, 0, 0, 0, 0, .25f, 0, .5f, 1, 0, 0, .8f }; u32 c[NK] = { 0x8A2BE2, 0xF4F0FF, 0xFFE9B0, 0xFFC24A, 0xF6EEE6, 0xFFD27A };
};
static const float LO[NF] = { 0, 0, 0, 1, 0, 0, 0, 1.3f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, .15f, 0, 0, 0, .4f }, HI[NF] = { 1, 1, 7, 9, 1, 1, 1, 2.4f, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 5, 1, 1, 1, 1, 1.1f };

enum { FK_NUMBER, FK_PIPS, FK_TEXT, FK_SYMBOL, FK_DRAWN, FK_BLANK, FKS };
static const char* FACE_KIND[FKS] = { "Number", "Pips", "Text", "Symbol", "Drawn", "Blank" };
static const int DRAW = 96;   // hand-drawn faces are DRAW x DRAW
struct FaceArt { int kind = FK_NUMBER, sym = 0; std::string text; std::vector<u8> px; };
struct DieDef { int shape = D20; float size = 1; Look look; std::string font = "Georgia"; bool bold = true; std::vector<FaceArt> face; };
struct SceneDef { int light = 0, table = 1; float turn = 0, bright = 1, lens = .25f, glare = .5f, gloss = .5f; u32 col = 0x5A3A24; };
struct SetDef { std::vector<DieDef> d; SceneDef s; };
static DieDef newDie(int shape, const DieDef* like = nullptr) { DieDef d; if (like) { d.look = like->look; d.font = like->font; d.bold = like->bold; } d.shape = shape; d.face.assign(g_shape[shape].n.size(), FaceArt()); if (shape == D6 && !like) for (auto& f : d.face) f.kind = FK_PIPS; return d; }
static int faceTotal(const SetDef& s) { int n = 0; for (auto& d : s.d) n += (int)d.face.size(); return n; }
static std::string faceName(const DieDef& d, int f) { const FaceArt& a = d.face[f]; extern const char* SYM_NAME[]; int v = g_shape[d.shape].num[f]; if (a.kind == FK_TEXT) return a.text.empty() ? "blank" : a.text; if (a.kind == FK_SYMBOL) return SYM_NAME[a.sym]; if (a.kind == FK_DRAWN) return "drawing"; if (a.kind == FK_BLANK) return "blank"; if (d.shape == D100) return v ? std::to_string(v * 10) : "00"; return std::to_string(v); }
static bool faceCounts(const DieDef& d, int f) { return d.face[f].kind <= FK_PIPS; }

// ---- ready-made looks ----
struct Preset { const char* name; Look k; std::string font; };
static std::vector<Preset> g_presets;
static void makePresets() {
    auto add = [](const char* n, const char* font, u32 a, u32 b, u32 ink, std::initializer_list<std::pair<int, float>> fs, std::initializer_list<std::pair<int, u32>> cs = {}) { Preset p; p.name = n; p.font = font; p.k.c[K_A] = a; p.k.c[K_B] = b; p.k.c[K_INK] = ink; for (auto& f : fs) p.k.f[f.first] = f.second; for (auto& c : cs) p.k.c[c.first] = c.second; g_presets.push_back(p); };
    add("Amethyst", "Georgia", 0x9A3CF0, 0xE9C8FF, 0xFFD27A, { {F_PATTERN,5},{F_OPA_A,.04f},{F_OPA_B,.42f},{F_PSCALE,3},{F_TINT,.55f} });
    add("Dragon hoard", "Georgia", 0xB01020, 0xFF7A20, 0xFFD88A, { {F_PATTERN,1},{F_OPA_A,.05f},{F_OPA_B,.3f},{F_FOIL,.62f},{F_FOILSZ,.45f},{F_TINT,.6f} }, { {K_FOIL,0xFFC040} });
    add("Mermaid", "Georgia", 0x18C8C0, 0x7A50FF, 0xF4F8FF, { {F_PATTERN,3},{F_OPA_A,.08f},{F_OPA_B,.12f},{F_GLIT,.75f},{F_GLITSZ,.35f},{F_HOLO,.7f},{F_SWIRL,.8f},{F_TINT,.45f} }, { {K_GLIT,0xC8FFF4} });
    add("Diamond", "Times New Roman", 0xF6FBFF, 0xFFFFFF, 0x30343C, { {F_OPA_A,0},{F_TINT,.1f},{F_IOR,2.2f},{F_DISP,.8f},{F_ROUND,.06f},{F_INKMETAL,1} });
    add("Black gold", "Georgia", 0x08080A, 0xD8A030, 0xFFD070, { {F_PATTERN,2},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,3.4f},{F_CONTRAST,.8f},{F_TRIM,.5f} });
    add("Watcher", "Times New Roman", 0xF8E8D8, 0xC02020, 0xB01818, { {F_OPA_A,.02f},{F_TINT,.15f},{F_CORE,2},{F_CORESZ,.95f},{F_INKMETAL,0} }, { {K_CORE,0x3CA050} });
    add("Galaxy", "Georgia", 0x101040, 0xB040E0, 0xE8F0FF, { {F_PATTERN,5},{F_OPA_A,.2f},{F_OPA_B,.45f},{F_GLIT,.55f},{F_GLITSZ,.2f},{F_HOLO,.35f},{F_PSCALE,3.6f},{F_TINT,.5f} }, { {K_GLIT,0xFFFFFF} });
    add("Rose gold", "Georgia", 0xF0A890, 0xF8D0C0, 0x4A1A20, { {F_METAL,1},{F_INKMETAL,0},{F_ROUND,.35f} });
    add("Sea glass", "Palatino Linotype", 0x7AE0C0, 0xFFFFFF, 0xFFFFFF, { {F_OPA_A,.1f},{F_ROUGH,.55f},{F_ROUND,.7f},{F_INKMETAL,0},{F_TINT,.5f} });
    add("Bubblegum", "Arial Black", 0xFF6AB4, 0xFFFFFF, 0xFFFFFF, { {F_PATTERN,1},{F_OPA_A,.75f},{F_OPA_B,.95f},{F_CONTRAST,.75f},{F_ROUND,.55f},{F_INKMETAL,0},{F_IRID,.25f} });
    add("Oil slick", "Impact", 0x9AA0B4, 0x505060, 0xF0F0F8, { {F_METAL,1},{F_IRID,1},{F_ROUND,.2f},{F_INKMETAL,0} });
    add("Ember heart", "Georgia", 0x301008, 0xFF5010, 0xFF9030, { {F_PATTERN,5},{F_OPA_A,.12f},{F_OPA_B,.2f},{F_CORE,4},{F_CORESZ,.75f},{F_INKGLOW,.5f},{F_TINT,.3f} }, { {K_CORE,0xFF4A10} });
    add("Emerald", "Times New Roman", 0x08A050, 0x80FFB0, 0xFFE08A, { {F_OPA_A,.03f},{F_TINT,.75f},{F_IOR,1.75f},{F_ROUND,.08f},{F_DISP,.25f},{F_TRIM,.35f} });
    add("Pearl", "Palatino Linotype", 0xFBF4EC, 0xF0DCE8, 0xC89850, { {F_PATTERN,1},{F_OPA_A,1},{F_OPA_B,1},{F_IRID,.65f},{F_CONTRAST,.2f},{F_ROUND,.5f} });
    add("Nebula core", "Georgia", 0xE8F0FF, 0x3050FF, 0xFFFFFF, { {F_PATTERN,5},{F_OPA_A,0},{F_OPA_B,.3f},{F_CORE,3},{F_CORESZ,.8f},{F_TINT,.25f},{F_GLIT,.35f},{F_GLITSZ,.1f} }, { {K_CORE,0xE07030},{K_GLIT,0xFFFFFF} });
    add("Honey", "Georgia", 0xFFA818, 0xFFD870, 0x5A2A08, { {F_PATTERN,5},{F_OPA_A,.05f},{F_OPA_B,.22f},{F_TINT,.65f},{F_ROUND,.6f},{F_INKMETAL,0},{F_FOIL,.18f},{F_FOILSZ,.1f} }, { {K_FOIL,0xFFE8A0} });
    add("Casino red", "Arial", 0xE01020, 0xFF8080, 0xFFFFFF, { {F_OPA_A,.02f},{F_TINT,.7f},{F_ROUND,.05f},{F_INKMETAL,0} });
    add("Jade", "Palatino Linotype", 0x50B080, 0xD8F0D8, 0xFFE0A0, { {F_PATTERN,2},{F_OPA_A,.5f},{F_OPA_B,.7f},{F_CONTRAST,.2f},{F_PSCALE,2.6f},{F_ROUND,.4f} });
    add("Unicorn", "Georgia", 0xFFA0E0, 0x90D8FF, 0xFFFFFF, { {F_PATTERN,4},{F_OPA_A,.22f},{F_OPA_B,.3f},{F_GLIT,.6f},{F_HOLO,1},{F_IRID,.4f},{F_SWIRL,.7f},{F_PSCALE,2},{F_TINT,.4f} });
    add("Gunmetal", "Impact", 0x70747C, 0xC0C4CC, 0xFF5020, { {F_METAL,1},{F_PATTERN,4},{F_PSCALE,6},{F_SWIRL,1},{F_ROUND,.12f},{F_INKMETAL,0},{F_CONTRAST,.6f} });
    add("Toxic", "Impact", 0x90FF10, 0x103008, 0xE8FF60, { {F_PATTERN,1},{F_OPA_A,.12f},{F_OPA_B,.8f},{F_CONTRAST,.85f},{F_INKGLOW,.6f},{F_INKMETAL,0},{F_TINT,.5f} });
    add("Mercury drop", "Times New Roman", 0xEAF2FF, 0xFFFFFF, 0x9AB0D0, { {F_OPA_A,0},{F_TINT,.12f},{F_CORE,5},{F_CORESZ,.7f},{F_DISP,.4f},{F_IOR,1.6f} }, { {K_CORE,0xD8E0F0} });
    add("Bone", "Palatino Linotype", 0xE8D8B8, 0x8A6A48, 0x2A1A10, { {F_PATTERN,6},{F_OPA_A,1},{F_OPA_B,1},{F_PSCALE,6},{F_ROUGH,.35f},{F_ROUND,.65f},{F_INKMETAL,0},{F_CONTRAST,.1f} });
    add("Night glitter", "Georgia", 0x06060C, 0x202040, 0xE0E8FF, { {F_OPA_A,.3f},{F_GLIT,1},{F_GLITSZ,.5f},{F_HOLO,.8f},{F_TINT,.35f} }, { {K_GLIT,0xD0E0FF} });
}
static Look randomLook(Rng& r) {
    Look k; auto hsv = [](float h, float s, float v) { h = fractf(h) * 6; auto q = [&](float n) { float t = fmodf(n + h, 6.f); return v - v * s * std::max(0.f, std::min(std::min(t, 4 - t), 1.f)); }; return (u32)(q(5) * 255) << 16 | (u32)(q(3) * 255) << 8 | (u32)(q(1) * 255); };
    float h = r.f(), h2 = h + (r.chance(.5f) ? r.range(.05f, .2f) : r.range(.35f, .65f)); k.c[K_A] = hsv(h, r.range(.55f, 1), r.range(.35f, 1)); k.c[K_B] = hsv(h2, r.range(.1f, .95f), r.range(.6f, 1)); k.c[K_GLIT] = r.chance(.5f) ? 0xFFFFFF : hsv(h2, .35f, 1); k.c[K_FOIL] = r.chance(.6f) ? 0xFFC24A : r.chance(.5f) ? 0xE8ECF4 : 0xF0A088; k.c[K_CORE] = hsv(h2 + .1f, .7f, 1);
    static const u32 inks[6] = { 0xFFD27A, 0xF2F4FA, 0xFFFFFF, 0xF0A890, 0x101014, 0xE8F8FF }; k.c[K_INK] = inks[r.i(6)]; k.f[F_INKMETAL] = r.chance(.65f) ? 1.f : 0.f; k.f[F_PATTERN] = (float)r.i(8);
    k.f[F_OPA_A] = r.chance(.7f) ? r.range(0, .15f) : r.range(.6f, 1); k.f[F_OPA_B] = r.range(.1f, r.chance(.5f) ? .4f : 1); k.f[F_PSCALE] = r.range(1.8f, 5); k.f[F_SWIRL] = r.f(); k.f[F_CONTRAST] = r.range(.2f, .9f); k.f[F_TINT] = r.range(.2f, .7f);
    if (r.chance(.4f)) { k.f[F_GLIT] = r.range(.35f, .95f); k.f[F_GLITSZ] = r.f() * .7f; k.f[F_HOLO] = r.chance(.5f) ? r.f() : 0; } if (r.chance(.25f)) { k.f[F_FOIL] = r.range(.25f, .75f); k.f[F_FOILSZ] = r.f(); } if (r.chance(.3f)) k.f[F_IRID] = r.f(); if (r.chance(.25f)) { k.f[F_DISP] = r.range(.3f, 1); k.f[F_IOR] = r.range(1.5f, 2.2f); }
    if (r.chance(.08f)) k.f[F_METAL] = 1; if (r.chance(.2f)) { k.f[F_CORE] = 1.f + r.i(5); k.f[F_CORESZ] = r.range(.5f, .95f); k.f[F_OPA_A] *= .3f; k.f[F_OPA_B] = std::min(k.f[F_OPA_B], .25f); } if (r.chance(.12f)) k.f[F_ROUGH] = r.range(.2f, .7f); if (r.chance(.2f)) k.f[F_TRIM] = r.range(.2f, .8f); if (r.chance(.12f)) k.f[F_INKGLOW] = r.f(); k.f[F_ROUND] = r.chance(.5f) ? .1f : r.range(.2f, .7f); return k;
}

// ---- files: plain text ----
static std::string saveText(const SetDef& s) {
    std::string o = "ggdice 1\n"; char b[256]; snprintf(b, sizeof b, "scene %d %d %g %g %g %g %g %06X\n", s.s.light, s.s.table, s.s.turn, s.s.bright, s.s.lens, s.s.glare, s.s.gloss, s.s.col); o += b;
    for (auto& d : s.d) {
        snprintf(b, sizeof b, "die %d %g %d ", d.shape, d.size, d.bold); o += b + d.font + "\nlook"; for (float f : d.look.f) { snprintf(b, sizeof b, " %g", f); o += b; } for (u32 c : d.look.c) { snprintf(b, sizeof b, " %06X", c); o += b; } o += "\n";
        for (size_t i = 0; i < d.face.size(); i++) { const FaceArt& a = d.face[i]; if (a.kind == FK_NUMBER && a.text.empty() && a.px.empty()) continue; snprintf(b, sizeof b, "face %d %d %d ", (int)i, a.kind, a.sym); o += b + a.text + "\n"; if (!a.px.empty()) { o += "draw "; for (size_t k = 0; k + 3 < a.px.size(); k += 4) o += "0123456789ABCDEF"[a.px[k] * 8 + a.px[k + 1] * 4 + a.px[k + 2] * 2 + a.px[k + 3]]; o += "\n"; } }
    }
    return o;
}
static float okf(float v, float a, float b, float def) { return v >= a && v <= b ? v : def; }   // also refuses NaN
static bool loadText(const std::string& t, SetDef& out) {
    if (t.compare(0, 8, "ggdice 1")) return false; SetDef s; size_t p = 0; FaceArt* last = nullptr;
    while (p < t.size()) {
        size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); std::string l = t.substr(p, e - p); p = e + 1; if (!l.empty() && l.back() == '\r') l.pop_back(); int n = 0;
        if (!l.compare(0, 6, "scene ")) { SceneDef q; unsigned c = 0; if (sscanf(l.c_str(), "scene %d %d %f %f %f %f %f %x", &q.light, &q.table, &q.turn, &q.bright, &q.lens, &q.glare, &q.gloss, &c) != 8) return false; q.light = std::max(0, std::min(5, q.light)); q.table = std::max(0, std::min(4, q.table)); q.turn = okf(q.turn, -1, 1, 0); q.bright = okf(q.bright, .2f, 3, 1); q.lens = okf(q.lens, 0, 1, 0); q.glare = okf(q.glare, 0, 1, .5f); q.gloss = okf(q.gloss, 0, 1, .5f); q.col = c & 0xFFFFFF; s.s = q; }
        else if (!l.compare(0, 4, "die ")) { int sh = 0, bo = 0; float sz = 1; if (sscanf(l.c_str(), "die %d %f %d %n", &sh, &sz, &bo, &n) < 3 || sh < 0 || sh >= SHAPES || s.d.size() >= 12) return false; DieDef d = newDie(sh); for (auto& f : d.face) f = FaceArt(); d.size = okf(sz, .6f, 1.5f, 1); d.bold = bo != 0; d.font = n > 0 && n < (int)l.size() ? l.substr(n, 60) : "Georgia"; s.d.push_back(d); last = nullptr; }
        else if (!l.compare(0, 4, "look") && !s.d.empty()) { const char* q = l.c_str() + 4; char* z; Look k; for (int i = 0; i < NF; i++) { float v = strtof(q, &z); if (z == q) return false; q = z; k.f[i] = okf(v, LO[i], HI[i], k.f[i]); } for (int i = 0; i < NK; i++) { u32 v = strtoul(q, &z, 16); if (z == q) return false; q = z; k.c[i] = v & 0xFFFFFF; } s.d.back().look = k; }
        else if (!l.compare(0, 5, "face ") && !s.d.empty()) { int i, k, y; if (sscanf(l.c_str(), "face %d %d %d%n", &i, &k, &y, &n) < 3 || i < 0 || i >= (int)s.d.back().face.size() || k < 0 || k >= FKS || y < 0) return false; last = &s.d.back().face[i]; last->kind = k; last->sym = y % 24; last->text = n + 1 < (int)l.size() ? l.substr(n + 1, 12) : ""; }
        else if (!l.compare(0, 5, "draw ") && last) { if (l.size() != 5 + DRAW * DRAW / 4) return false; last->px.assign(DRAW * DRAW, 0); for (int i = 0; i < DRAW * DRAW / 4; i++) { char c = l[5 + i]; int v = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0; for (int b = 0; b < 4; b++) last->px[i * 4 + b] = v >> (3 - b) & 1; } }
    }
    if (s.d.empty() || faceTotal(s) > 256) return false; out = s; return true;
}
static SetDef starterSet(int preset) {
    SetDef s; static const int order[7] = { D4, D6, D8, D10, D100, D12, D20 }; for (int k : order) { DieDef d = newDie(k); d.look = g_presets[preset].k; d.font = g_presets[preset].font; for (auto& f : d.face) f.kind = FK_NUMBER; s.d.push_back(d); } return s;
}
