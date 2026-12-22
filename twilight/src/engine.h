// engine.h - what a project is made of (materials, images, models, clips, UI screens, scenes), saving and loading it,
// the primitive meshes, and turning models into vertices.
#pragma once
#include "base.h"
#include "render.h"
#include "glyphs.h"

// ------------------------------------------------------------------ names
enum Prim { P_BOX, P_SPHERE, P_CYL, P_CONE, P_TORUS, P_WEDGE, P_CAPSULE, P_PLANE, P_PYRAMID, P_TUBE, P_STAIRS, P_ARCH, P_DOME, P_HEX, P_ROCK, P_ROUNDBOX, P_COUNT };
static const char* PRIM_N[] = { "Box", "Sphere", "Cylinder", "Cone", "Torus", "Wedge", "Capsule", "Plane", "Pyramid", "Tube", "Stairs", "Arch", "Dome", "Hex prism", "Rock", "Soft box" };
enum { SH_LIT, SH_UNLIT, SH_TOON, SH_GHOST, SH_CHROME, SH_GLASS, SH_NEON, SH_HOLO, SH_WATER, SH_STATIC, SH_SHEEN, SH_CLAY, SH_COUNT };
static const char* SHADE_N[] = { "Lit", "Unlit", "Toon", "Ghost", "Chrome", "Glass", "Neon", "Hologram", "Water", "TV static", "Sheen", "Clay" };
enum Beh { B_STATIC, B_PLAYER, B_SPIN, B_BOB, B_PICKUP, B_ENEMY, B_LIGHT, B_GOAL, B_PARTICLES, B_TALK, B_DOOR, B_HAZARD, B_MOVER, B_CHECKPOINT, B_SPRING, B_PHYSICS, B_TURRET, B_BREAK, B_TRIGGER, B_COUNT };
static const char* BEH_N[] = { "Static", "Player", "Spin", "Bob", "Pickup", "Enemy", "Light", "Goal", "Particles", "Talk", "Door", "Hazard", "Mover", "Checkpoint", "Spring", "Physics", "Turret", "Breakable", "Trigger" };
static const char* BEH_P[B_COUNT][4] = {
    {0,0,0,0}, {"Speed","Jump","Health",0}, {"Deg/sec","Tilt",0,0}, {"Height","Rate",0,0}, {"Kind","Value","Respawn s",0}, {"Speed","Sight","Health","Damage"}, {"Radius","Power","Flicker",0}, {"Next scene","Pickups",0,0},
    {"Kind","Rate","Size","Life"}, {"Range",0,0,0}, {"Rise","Range","Needs key",0}, {"Damage",0,0,0}, {"Move X","Move Y","Move Z","Seconds"}, {"Order",0,0,0}, {"Power",0,0,0}, {"Bounce","Friction",0,0}, {"Shots/sec","Range","Damage","Health"}, {"Health","Drops",0,0}, {"Range","Action","Target tag","Once"} };
static const float BEH_D[B_COUNT][4] = { {0,0,0,0},{6,8,100,0},{90,0,0,0},{0.25f,1,0,0},{0,1,0,0},{2.5f,12,2,10},{8,2,0,0},{-1,0,0,0},{0,20,0.3f,1.5f},{2.5f,0,0,0},{3,3,0,0},{25,0,0,0},{0,2,0,3},{0,0,0,0},{14,0,0,0},{0.3f,3,0,0},{1,14,10,3},{1,0,0,0},{2,0,1,1} };
static const char* PICK_N[] = { "Score", "Health", "Ammo", "Key" };
static const char* PART_N[] = { "Smoke", "Fire", "Sparks", "Dust", "Bubbles", "Magic", "Snowfall", "Fireflies", "Falling leaves", "Confetti", "Steam", "Drips", "Fountain", "Electric", "Portal", "Ash" };
static const int PARTS = 16;
static const char* TRIG_N[] = { "Show text", "Toggle tag", "Teleport", "Load scene" };
enum { CAM_THIRD, CAM_FIRST, CAM_TOP, CAM_SIDE, CAM_RACE, CAM_SPACE, CAM_COUNT };
static const char* CAM_N[] = { "Third person", "First person", "Top down", "Side scroller", "Racing", "Space flight" };
static const char* WEATHER_N[] = { "Clear", "Rain", "Snow", "Dust motes", "Embers" };
static const char* MUSIC_N[] = { "Silence", "Uneasy", "Noir jazz", "Chase", "Deep space", "Music box", "Quest" };
static const char* GENRE_N[] = { "Basics", "Surreal", "Horror", "Platformer", "Shooter", "Racing", "RPG", "Space", "Detective", "Small town", "Home", "Western", "Underwater", "Carnival", "Winter", "Nature", "Laboratory", "Dusk theater", "Lost temple", "Neon city", "Pirate cove", "Grand hotel", "Dinosaur valley", "Clockwork town", "My models" };
enum { G_BASIC, G_SURREAL, G_HORROR, G_PLATFORM, G_SHOOTER, G_RACING, G_RPG, G_SPACE, G_NOIR, G_TOWN, G_HOME, G_WEST, G_SEA, G_FAIR, G_WINTER, G_NATURE, G_LAB, G_DUSK, G_TEMPLE, G_NEON, G_COVE, G_HOTEL, G_DINO, G_CLOCK, G_MINE, G_COUNT };

enum { W_PANEL, W_LABEL, W_BUTTON, W_ICON, W_IMAGE, W_BAR, W_SLIDER, W_TOGGLE, W_COUNTER, W_MINIMAP, W_DIALOG, W_COUNT };
static const char* WID_N[] = { "Panel", "Label", "Button", "Icon", "Image", "Bar", "Slider", "Toggle", "Counter", "Minimap", "Dialog" };
static const char* ANCH_N[] = { "Top left", "Top", "Top right", "Left", "Center", "Right", "Bottom left", "Bottom", "Bottom right" };
enum { FR_NONE, FR_FLAT, FR_ROUND, FR_GLOSS, FR_BEVEL, FR_DOUBLE, FR_FILM, FR_BRACKET, FR_COUNT };
static const char* FRAME_N[] = { "None", "Flat", "Rounded", "Glossy", "Bevel", "Double line", "Film strip", "Brackets" };
static const char* BIND_N[] = { "None", "Health", "Ammo", "Score", "Pickups", "Speed", "Time", "Lap", "Music vol", "Film grain" };
static const char* ACT_N[] = { "None", "Resume", "Restart", "Next scene", "Quit to editor", "Toggle color" };

// ------------------------------------------------------------------ the project
struct TextStyle {
    int font = 4; float size = 16, weight = 0, italic = 0, spacing = 0, outline = 0, shadow = 0, glow = 0, wave = 0, shake = 0; bool grad = false, underline = false, upper = false; int align = 0;
    u8 col[4] = { 240, 240, 236, 255 }, col2[4] = { 110, 110, 116, 255 }, outCol[4] = { 0, 0, 0, 255 };
};
struct Material { std::string name; int model = 0; float tint[4] = { 1,1,1,1 }; float spec = 0.3f, gloss = 24, emis = 0, rim = 0, su = 0, sv = 0, wob = 0, uvs = 1, dissolve = 0, steps = 3, refl = 0; };
struct Image { std::string name; u8 px[64 * 64 * 4]; };
struct Part { std::string name; int prim = 0, parent = -1, mat = 0, tex = -1; vec3 pos = {0,0,0}, rot = {0,0,0}, scl = {1,1,1}, piv = {0,0,0}; u8 col[4] = { 200,200,200,255 }; bool hide = false; };
struct Key { float t; vec3 pos, rot, scl; };
struct Track { int part = 0; std::vector<Key> keys; };
struct Clip { std::string name; float len = 1; bool loop = true; std::vector<Track> tracks; };
struct Model { std::string name; int genre = 0; std::vector<Part> parts; std::vector<Clip> clips; };
struct Entity { std::string name, text; int model = -1, beh = 0, clip = -1, tag = 0; vec3 pos = {0,0,0}, rot = {0,0,0}, scl = {1,1,1}; float p[4] = { 0,0,0,0 }; u8 col[4] = { 255,240,210,255 }; bool solid = true, hide = false; };
struct Env {   // floats only: saved as an array
    float top[3] = { .10f,.11f,.15f }, hor[3] = { .42f,.42f,.46f }, fog[3] = { .32f,.32f,.35f }, fogD = 0.012f, fogFall = 0.15f, sun[3] = { 1,.96f,.9f }, sunI = 1.5f, yaw = 40, pitch = 38, amb[3] = { .5f,.52f,.6f }, ambI = 0.8f;
    float stars = 1, moon = 1, clouds = 0.5f, cloudCol[3] = { .5f,.5f,.54f }, shadow = 0.85f, gravity = 22, killY = -20, fov = 62, flash = 0, weather = 0, weatherAmt = 0.5f, music = 1, camDist = 6, camH = 2;
};
struct Post {  // floats only
    float exposure = 1, contrast = 1.15f, color = 0, sepia = 0, grain = 0.25f, vig = 0.7f, flicker = 0.3f, scratch = 0.25f, bloom = 0.8f, thresh = 0.9f, ao = 0.7f, dof = 0, focus = 8, chroma = 0, curve = 0, scan = 0, weave = 0.25f, letter = 0, tint[3] = { 1,1,1 }, dither = 0, outline = 0, sharpen = 0, pixel = 0;
};
struct Widget { int type = W_LABEL; std::string text; float x = 0, y = 0, w = 100, h = 20; int anchor = 0, icon = 0, image = 0, frame = 0, action = 0, bind = 0; float round = 6, border = 1; u8 bg[4] = { 20,20,24,200 }, line[4] = { 200,200,200,255 }; TextStyle st; bool hide = false; };
struct Screen { std::string name; std::vector<Widget> w; };
struct Scene { std::string name; int genre = 0, cam = 0, hud = -1; std::vector<Entity> ents; Env env; Post post; };
static const int MATS = 64, IMGS = 96;
struct Project {
    std::vector<Material> mats; std::vector<Image> imgs; std::vector<Model> models; std::vector<Screen> screens; std::vector<Scene> scenes; int start = 0;
    u8 pix[2][95][12]; std::string pixName[2]; std::string vec[2][95]; std::string vecName[2]; std::vector<std::string> icons;
};
static Project P;

// ------------------------------------------------------------------ archive: one function reads and writes, so the two can't drift apart
struct Ar {
    bool w; std::string s; size_t at = 0; bool bad = false;
    explicit Ar(bool write) : w(write) {}
    void ws() { while (at < s.size() && (s[at] == ' ' || s[at] == '\n' || s[at] == '\r')) at++; }
    void nl() { if (w) s += '\n'; }
    void io(int& v) { if (w) { char b[24]; snprintf(b, 24, "%d ", v); s += b; } else { ws(); if (at >= s.size()) { bad = true; v = 0; return; } char* e; v = (int)strtol(s.c_str() + at, &e, 10); size_t n = e - s.c_str(); if (n == at) { bad = true; at = s.size(); } else at = n; } }
    void io(float& v) { if (w) { char b[40]; snprintf(b, 40, "%.6g ", v); s += b; } else { ws(); if (at >= s.size()) { bad = true; return; } char* e; float x = strtof(s.c_str() + at, &e); size_t n = e - s.c_str(); if (n == at) { bad = true; at = s.size(); } else { at = n; v = x == x && fabsf(x) < 1e9f ? x : 0; } } }
    void io(bool& v) { int i = v; io(i); v = i != 0; }
    void io(std::string& v) { int n = (int)v.size(); io(n); if (w) { s += v; s += ' '; } else { at++; if (bad || n < 0 || at > s.size() || (size_t)n > s.size() - at) { bad = true; at = s.size(); v.clear(); return; } v = s.substr(at, n); at += n; } }
    void io(vec3& v) { io(v.x); io(v.y); io(v.z); }
    void fl(float* f, int n) { for (int i = 0; i < n; i++) io(f[i]); }
    void by(u8* b, int n) { for (int i = 0; i < n; i++) { int v = b[i]; io(v); b[i] = (u8)v; } }
    void img(u8* px) {   // run-length: count + rgba
        u32* q = (u32*)px; int n = 64 * 64, i = 0;
        while (i < n) { int run = 1; if (w) while (i + run < n && q[i + run] == q[i]) run++; int c = w ? (int)q[i] : 0; io(run); io2(c); if (bad || run < 1) { bad = true; return; } if (!w) for (int k = 0; k < run && i + k < n; k++) q[i + k] = (u32)c; i += run; }
    }
    void io2(int& v) { if (w) io(v); else { ws(); char* e; if (at >= s.size()) { bad = true; return; } long long x = strtoll(s.c_str() + at, &e, 10); at = e - s.c_str(); v = (int)(u32)x; } }
    template<class T, class F> void vecOf(std::vector<T>& v, F f) { int n = (int)v.size(); io(n); if (!w) { if (bad || n < 0 || n > 100000) { bad = true; v.clear(); return; } v.clear(); v.resize(n); } for (int i = 0; i < n && !bad; i++) { f(v[i]); nl(); } }
};
static void ioStyle(Ar& a, TextStyle& t) { a.io(t.font); a.fl(&t.size, 9); a.io(t.grad); a.io(t.underline); a.io(t.upper); a.io(t.align); a.by(t.col, 4); a.by(t.col2, 4); a.by(t.outCol, 4); }
static void ioMat(Ar& a, Material& m) { a.io(m.name); a.io(m.model); a.fl(m.tint, 4); a.fl(&m.spec, 11); }
static void ioModel(Ar& a, Model& m) {
    a.io(m.name); a.io(m.genre);
    a.vecOf(m.parts, [&](Part& p) { a.io(p.name); a.io(p.prim); a.io(p.parent); a.io(p.mat); a.io(p.tex); a.io(p.pos); a.io(p.rot); a.io(p.scl); a.io(p.piv); a.by(p.col, 4); a.io(p.hide); });
    a.vecOf(m.clips, [&](Clip& c) { a.io(c.name); a.io(c.len); a.io(c.loop); a.vecOf(c.tracks, [&](Track& t) { a.io(t.part); a.vecOf(t.keys, [&](Key& k) { a.io(k.t); a.io(k.pos); a.io(k.rot); a.io(k.scl); }); }); });
}
static void ioScene(Ar& a, Scene& s) {
    a.io(s.name); a.io(s.genre); a.io(s.cam); a.io(s.hud); a.fl((float*)&s.env, sizeof(Env) / 4); a.fl((float*)&s.post, sizeof(Post) / 4);
    a.vecOf(s.ents, [&](Entity& e) { a.io(e.name); a.io(e.text); a.io(e.model); a.io(e.beh); a.io(e.clip); a.io(e.tag); a.io(e.pos); a.io(e.rot); a.io(e.scl); a.fl(e.p, 4); a.by(e.col, 4); a.io(e.solid); a.io(e.hide); });
}
static void ioScreen(Ar& a, Screen& s) {
    a.io(s.name); a.vecOf(s.w, [&](Widget& w) { a.io(w.type); a.io(w.text); a.fl(&w.x, 4); a.io(w.anchor); a.io(w.icon); a.io(w.image); a.io(w.frame); a.io(w.action); a.io(w.bind); a.io(w.round); a.io(w.border); a.by(w.bg, 4); a.by(w.line, 4); ioStyle(a, w.st); a.io(w.hide); });
}
static void ioProject(Ar& a, Project& p) {
    int ver = 5; a.io(ver); if (ver < 1 || ver > 5) { a.bad = true; return; }
    a.vecOf(p.mats, [&](Material& m) { ioMat(a, m); }); a.vecOf(p.imgs, [&](Image& m) { a.io(m.name); a.img(m.px); });
    a.vecOf(p.models, [&](Model& m) { ioModel(a, m); }); a.vecOf(p.screens, [&](Screen& s) { ioScreen(a, s); }); a.vecOf(p.scenes, [&](Scene& s) { ioScene(a, s); }); a.io(p.start);
    for (int f = 0; f < 2; f++) { a.io(p.pixName[f]); a.by(&p.pix[f][0][0], 95 * 12); a.io(p.vecName[f]); for (int i = 0; i < 95; i++) a.io(p.vec[f][i]); a.nl(); }
    a.vecOf(p.icons, [&](std::string& s) { a.io(s); });
    if (ver < 5) { static const int HAD[] = { 0, 9, 17, 18, 21 }; int mine = HAD[ver]; for (Model& m : p.models) if (m.genre >= mine) m.genre = G_MINE; for (Scene& s : p.scenes) if (s.genre >= mine) s.genre = G_MINE; }   // version 1 had nine packs, version 2 seventeen, version 3 eighteen, version 4 twenty-one
}
static void stockMaterials(Project& p); static void stockImages(Project& p);
static Project& stockBits() { static Project s; if (s.mats.empty()) { stockMaterials(s); stockImages(s); } return s; }   // the untouched default materials and images
static void sanitize(Project& p);
static std::string saveString() { Ar a(true); a.s.reserve(1 << 20); a.s = "TWILIGHT\n"; ioProject(a, P); return a.s; }
static bool loadString(const std::string& s) {   // leaves P alone when the data is bad
    if (s.compare(0, 9, "TWILIGHT\n")) return false; Ar a(false); a.s = s; a.at = 9; Project* q = new Project; ioProject(a, *q);
    bool ok = !a.bad && q->scenes.size() && q->models.size(); if (ok) { sanitize(*q); P = *q; } delete q; return ok;
}
static void sanitize(Project& p) {
    if (p.mats.size() < (size_t)MATS || p.imgs.size() < (size_t)IMGS) { Project& d = stockBits(); while (p.mats.size() < (size_t)MATS) p.mats.push_back(d.mats[p.mats.size()]); while (p.imgs.size() < (size_t)IMGS) p.imgs.push_back(d.imgs[p.imgs.size()]); }   // older projects gain the newer slots
    p.mats.resize(MATS); p.imgs.resize(IMGS); int nm = (int)p.models.size(), ns = (int)p.screens.size();
    auto idx = [](int& v, int n, int dflt) { if (v < 0 || v >= n) v = dflt; };
    for (Material& m : p.mats) idx(m.model, SH_COUNT, 0);
    for (Model& m : p.models) {
        idx(m.genre, G_COUNT, G_MINE); int n = (int)m.parts.size();
        for (int i = 0; i < n; i++) { Part& q = m.parts[i]; idx(q.prim, P_COUNT, 0); idx(q.mat, MATS, 0); idx(q.tex, IMGS, -1); idx(q.parent, i, -1); }   // parents always come first
        for (Clip& c : m.clips) { c.len = clampf(c.len, 0.05f, 60); for (size_t t = 0; t < c.tracks.size();) if (c.tracks[t].part < 0 || c.tracks[t].part >= n || c.tracks[t].keys.empty()) c.tracks.erase(c.tracks.begin() + t); else t++; }
    }
    for (Screen& s : p.screens) for (Widget& w : s.w) { idx(w.type, W_COUNT, W_LABEL); idx(w.anchor, 9, 0); idx(w.icon, ICON_COUNT, 0); idx(w.image, IMGS, 0); idx(w.frame, FR_COUNT, 0); idx(w.action, 6, 0); idx(w.bind, 10, 0); w.st.size = clampf(w.st.size, 4, 200); }
    for (Scene& s : p.scenes) { idx(s.cam, CAM_COUNT, 0); idx(s.hud, ns, -1); s.env.fov = clampf(s.env.fov, 20, 120); for (Entity& e : s.ents) { idx(e.model, nm, -1); idx(e.beh, B_COUNT, 0); idx(e.clip, e.model >= 0 ? (int)p.models[e.model].clips.size() : 0, -1); } }
    idx(p.start, (int)p.scenes.size(), 0);
    p.icons.resize(tmin((int)p.icons.size(), ICON_COUNT)); while ((int)p.icons.size() < ICON_COUNT) p.icons.push_back(ICONS[p.icons.size()].s);   // new icons go on the end, so redrawn ones survive
}

// ------------------------------------------------------------------ primitive meshes, all inside a 1x1x1 box around the origin
struct MV { vec3 p, n; float u, v; };
static std::vector<MV> g_prim[P_COUNT];
static void tri(std::vector<MV>& o, MV a, MV b, MV c) { o.push_back(a); o.push_back(b); o.push_back(c); }
static void quad(std::vector<MV>& o, vec3 a, vec3 b, vec3 c, vec3 d, float u = 1, float v = 1) {   // flat, a b c d around the edge; the normal follows the winding
    vec3 n = norm(cross(b - a, c - a)); if (len(cross(b - a, c - a)) < 1e-9f) n = norm(cross(c - a, d - a));
    MV A = { a, n, 0, v }, B = { b, n, u, v }, C = { c, n, u, 0 }, D = { d, n, 0, 0 }; tri(o, A, B, C); tri(o, A, C, D);
}
static void boxTo(std::vector<MV>& o, vec3 lo, vec3 hi) {
    vec3 p[8]; for (int i = 0; i < 8; i++) p[i] = V(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z);
    quad(o, p[4], p[5], p[7], p[6]); quad(o, p[1], p[0], p[2], p[3]); quad(o, p[5], p[1], p[3], p[7]); quad(o, p[0], p[4], p[6], p[2]); quad(o, p[6], p[7], p[3], p[2]); quad(o, p[0], p[1], p[5], p[4]);
}
// a profile of (radius, y) points spun round the y axis with smooth normals
static void lathe(std::vector<MV>& o, const std::vector<std::pair<float, float>>& pr, int seg, bool flat = false) {
    for (size_t i = 0; i + 1 < pr.size(); i++) for (int s = 0; s < seg; s++) {
        float r0 = pr[i].first, y0 = pr[i].second, r1 = pr[i + 1].first, y1 = pr[i + 1].second; MV q[4]; float ny = r0 - r1, nr = y1 - y0;
        for (int k = 0; k < 4; k++) { float a = (s + ((k == 1 || k == 2) ? 1 : 0)) * 2 * PI / seg, am = flat ? (s + 0.5f) * 2 * PI / seg : a; float r = k < 2 ? r0 : r1, y = k < 2 ? y0 : y1; q[k].p = V(cosf(a) * r, y, sinf(a) * r); q[k].n = norm(V(cosf(am) * nr, ny, sinf(am) * nr)); q[k].u = 1 - (s + ((k == 1 || k == 2) ? 1 : 0)) / (float)seg; q[k].v = 0.5f - y; }
        if (r0 > 1e-5f) tri(o, q[0], q[1], q[2]); if (r1 > 1e-5f) tri(o, q[0], q[2], q[3]);
    }
}
static void ballNormals(std::vector<MV>& o, size_t from, vec3 c, vec3 inv) { for (size_t i = from; i < o.size(); i++) o[i].n = norm((o[i].p - c) * inv * inv); }
static void buildPrims() {
    boxTo(g_prim[P_BOX], V(-.5f, -.5f, -.5f), V(.5f, .5f, .5f));
    { std::vector<std::pair<float, float>> p; for (int i = 0; i <= 12; i++) { float a = PI * i / 12; p.push_back({ sinf(a) * .5f, -cosf(a) * .5f }); } lathe(g_prim[P_SPHERE], p, 18); ballNormals(g_prim[P_SPHERE], 0, V(0, 0, 0), V(1, 1, 1)); }
    lathe(g_prim[P_CYL], { {.5f,-.5f},{.5f,.5f} }, 18); lathe(g_prim[P_CYL], { {0,-.5f},{.5f,-.5f} }, 18); lathe(g_prim[P_CYL], { {.5f,.5f},{0,.5f} }, 18);
    lathe(g_prim[P_CONE], { {.5f,-.5f},{0,.5f} }, 18); lathe(g_prim[P_CONE], { {0,-.5f},{.5f,-.5f} }, 18);
    for (int i = 0; i < 20; i++) for (int j = 0; j < 10; j++) { MV q[4]; for (int k = 0; k < 4; k++) { float a = (i + ((k == 1 || k == 2) ? 1 : 0)) * 2 * PI / 20, b = (j + (k > 1 ? 1 : 0)) * 2 * PI / 10; vec3 c = V(cosf(a) * .37f, 0, sinf(a) * .37f), n = V(cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b)); q[k].p = c + n * .13f; q[k].n = n; q[k].u = a / PI; q[k].v = b / (2 * PI); } tri(g_prim[P_TORUS], q[0], q[1], q[2]); tri(g_prim[P_TORUS], q[0], q[2], q[3]); }
    { auto& o = g_prim[P_WEDGE]; vec3 a = V(-.5f, -.5f, .5f), b = V(.5f, -.5f, .5f), c = V(.5f, -.5f, -.5f), d = V(-.5f, -.5f, -.5f), e = V(-.5f, .5f, -.5f), f = V(.5f, .5f, -.5f); quad(o, a, b, f, e); quad(o, c, d, e, f); quad(o, d, c, b, a); quad(o, d, a, e, e); quad(o, b, c, f, f); }
    { std::vector<std::pair<float, float>> p; for (int i = 0; i <= 6; i++) { float a = PI / 2 * i / 6; p.push_back({ sinf(a) * .5f, -.25f - cosf(a) * .25f }); } for (int i = 0; i <= 6; i++) { float a = PI / 2 * i / 6; p.push_back({ cosf(a) * .5f, .25f + sinf(a) * .25f }); } auto& o = g_prim[P_CAPSULE]; lathe(o, p, 16);
      for (MV& m : o) { float y = m.p.y > .25f ? .25f : m.p.y < -.25f ? -.25f : m.p.y; m.n = norm(V(m.p.x * 4, (m.p.y - y) * 16, m.p.z * 4)); } }
    quad(g_prim[P_PLANE], V(-.5f, 0, .5f), V(.5f, 0, .5f), V(.5f, 0, -.5f), V(-.5f, 0, -.5f));
    { auto& o = g_prim[P_PYRAMID]; vec3 t = V(0, .5f, 0), c[4] = { V(-.5f,-.5f,.5f), V(.5f,-.5f,.5f), V(.5f,-.5f,-.5f), V(-.5f,-.5f,-.5f) }; for (int i = 0; i < 4; i++) quad(o, c[i], c[(i + 1) % 4], t, t); quad(o, c[3], c[2], c[1], c[0]); }
    lathe(g_prim[P_TUBE], { {.5f,-.5f},{.5f,.5f} }, 20); lathe(g_prim[P_TUBE], { {.5f,.5f},{.38f,.5f} }, 20); lathe(g_prim[P_TUBE], { {.38f,.5f},{.38f,-.5f} }, 20); lathe(g_prim[P_TUBE], { {.38f,-.5f},{.5f,-.5f} }, 20);
    for (int i = 0; i < 5; i++) boxTo(g_prim[P_STAIRS], V(-.5f, -.5f, .3f - i * .2f), V(.5f, -.3f + i * .2f, .5f - i * .2f));
    { auto& o = g_prim[P_ARCH]; const int N = 14; for (int i = 0; i < N; i++) { float a = PI * i / N, b = PI * (i + 1) / N; auto pt = [](float t, float r, float z) { return V(cosf(t) * r, sinf(t) * r * 2 - .5f, z); };
        vec3 A = pt(a, .5f, .5f), B = pt(b, .5f, .5f), C = pt(b, .36f, .5f), D = pt(a, .36f, .5f), A2 = pt(a, .5f, -.5f), B2 = pt(b, .5f, -.5f), C2 = pt(b, .36f, -.5f), D2 = pt(a, .36f, -.5f); quad(o, D, A, B, C, .2f, .2f); quad(o, A2, D2, C2, B2, .2f, .2f); quad(o, A, A2, B2, B, 1, .2f); quad(o, D2, D, C, C2, 1, .2f); } }
    { std::vector<std::pair<float, float>> p; for (int i = 0; i <= 8; i++) { float a = PI / 2 * i / 8; p.push_back({ cosf(a) * .5f, -.5f + sinf(a) }); } auto& o = g_prim[P_DOME]; lathe(o, p, 18); ballNormals(o, 0, V(0, -.5f, 0), V(1, .5f, 1)); lathe(o, { {0,-.5f},{.5f,-.5f} }, 18); }
    lathe(g_prim[P_HEX], { {.5f,-.5f},{.5f,.5f} }, 6, true); lathe(g_prim[P_HEX], { {0,-.5f},{.5f,-.5f} }, 6); lathe(g_prim[P_HEX], { {.5f,.5f},{0,.5f} }, 6);
    { std::vector<MV> s; std::vector<std::pair<float, float>> p; for (int i = 0; i <= 6; i++) { float a = PI * i / 6; p.push_back({ sinf(a) * .5f, -cosf(a) * .5f }); } lathe(s, p, 9);
      auto bump = [](vec3 q) { int a = (int)floorf(q.x * 20 + 99.5f), b = (int)floorf(q.y * 20 + 99.5f) * 1000 + (int)floorf(q.z * 20 + 99.5f); return q * (0.74f + 0.26f * hashf(a, b, 5)); };
      for (size_t i = 0; i + 2 < s.size(); i += 3) { vec3 a = bump(s[i].p), b = bump(s[i + 1].p), c = bump(s[i + 2].p), n = norm(cross(b - a, c - a)); if (dot(n, a + b + c) < 0) n = -n; s[i].p = a; s[i + 1].p = b; s[i + 2].p = c; s[i].n = s[i + 1].n = s[i + 2].n = n; } g_prim[P_ROCK] = s; }
    { auto& o = g_prim[P_ROUNDBOX]; const int N = 6; const float r = .12f, G[N + 1] = { -.5f, -.46f, -.38f, 0, .38f, .46f, .5f };   // each face as a grid, corners pulled onto a rounded shell
      for (int f = 0; f < 6; f++) { int ax = f / 2, b = (ax + 1) % 3, c = (ax + 2) % 3; float sg = f & 1 ? 1.0f : -1.0f; for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { MV q[4]; for (int k = 0; k < 4; k++) { vec3 p; p[ax] = sg * .5f; p[b] = G[i + ((k == 1 || k == 2) ? 1 : 0)]; p[c] = G[j + (k > 1 ? 1 : 0)]; q[k].u = p[b] + .5f; q[k].v = .5f - p[c]; vec3 in = V(clampf(p.x, -.5f + r, .5f - r), clampf(p.y, -.5f + r, .5f - r), clampf(p.z, -.5f + r, .5f - r)); q[k].n = norm(p - in); q[k].p = in + q[k].n * r; } tri(o, q[0], q[1], q[2]); tri(o, q[0], q[2], q[3]); } } }
}

// ------------------------------------------------------------------ posing and drawing models
static const Track* findTrack(const Clip& c, int part) { for (const Track& t : c.tracks) if (t.part == part) return &t; return 0; }
// slope through a key: flat at turning points, even through steady motion, so spins do not pulse. Full turns wrap around.
static float keySlope(const std::vector<Key>& k, size_t i, int c, int a) {
    auto g = [&](size_t j) { return c == 0 ? k[j].pos[a] : c == 1 ? k[j].rot[a] : k[j].scl[a]; }; size_t n = k.size(); if (n < 2) return 0; auto d = [&](size_t j) { return (g(j + 1) - g(j)) / tmax(1e-4f, k[j + 1].t - k[j].t); };
    float turn = fabsf(g(n - 1) - g(0)); bool wrap = c == 1 && turn > 300 && fabsf(turn - floorf(turn / 360 + .5f) * 360) < .5f; if (!wrap && (i == 0 || i == n - 1)) return 0; float p = d(i ? i - 1 : n - 2), q = d(i < n - 1 ? i : 0); return p * q <= 0 ? 0 : 2 * p * q / (p + q);
}
static Key sampleTrack(const Track* t, float time) {
    Key r = { time, V(0,0,0), V(0,0,0), V(1,1,1) }; if (!t || t->keys.empty()) return r; const std::vector<Key>& k = t->keys;
    if (time <= k[0].t) { r = k[0]; return r; } for (size_t i = 0; i + 1 < k.size(); i++) if (time < k[i + 1].t) {
        float h = tmax(1e-4f, k[i + 1].t - k[i].t), f = clampf((time - k[i].t) / h, 0, 1), f2 = f * f, f3 = f2 * f, w = 3 * f2 - 2 * f3, m0 = (f3 - 2 * f2 + f) * h, m1 = (f3 - f2) * h;
        for (int c = 0; c < 3; c++) { const vec3& p = c == 0 ? k[i].pos : c == 1 ? k[i].rot : k[i].scl; const vec3& q = c == 0 ? k[i + 1].pos : c == 1 ? k[i + 1].rot : k[i + 1].scl; vec3& o = c == 0 ? r.pos : c == 1 ? r.rot : r.scl; for (int a = 0; a < 3; a++) { o[a] = lerpf(p[a], q[a], w); if (p[a] != q[a]) o[a] += keySlope(k, i, c, a) * m0 + keySlope(k, i + 1, c, a) * m1; } } return r; }
    r = k.back(); return r;
}
static float clipTime(const Clip& c, float t) { return c.loop ? fmodf(fmodf(t, c.len) + c.len, c.len) : clampf(t, 0, c.len); }
// joints pass position and rotation down to children; a part's scale only shapes its own mesh
static void poseModel(const Model& m, const Clip* c, float t, std::vector<Xf>& joint, std::vector<Xf>& mesh) {
    size_t n = m.parts.size(); joint.resize(n); mesh.resize(n); if (c) t = clipTime(*c, t);
    for (size_t i = 0; i < n; i++) {
        const Part& p = m.parts[i]; Key k = sampleTrack(c ? findTrack(*c, (int)i) : 0, t); mat3 r = eulerDeg(p.rot + k.rot); Xf l = { r, p.pos + k.pos + p.piv - r * p.piv };
        joint[i] = p.parent >= 0 && p.parent < (int)i ? joint[p.parent] * l : l; mesh[i] = joint[i]; mesh[i].m = scaled(joint[i].m, p.scl * k.scl);
    }
}
struct Bounds { vec3 lo, hi; };
static Bounds modelBounds(const Model& m) {
    static std::vector<Xf> j, x; poseModel(m, 0, 0, j, x); Bounds b = { V(1e9f,1e9f,1e9f), V(-1e9f,-1e9f,-1e9f) };
    for (size_t i = 0; i < x.size(); i++) if (!m.parts[i].hide) for (int k = 0; k < 8; k++) { float hy = m.parts[i].prim == P_PLANE ? 0.02f : 0.5f; vec3 p = x[i] * V(k & 1 ? .5f : -.5f, k & 2 ? hy : -hy, k & 4 ? .5f : -.5f); for (int a = 0; a < 3; a++) { b.lo[a] = tmin(b.lo[a], p[a]); b.hi[a] = tmax(b.hi[a], p[a]); } }
    if (b.lo.x > b.hi.x) { b.lo = V(-.25f, -.25f, -.25f); b.hi = V(.25f, .25f, .25f); } return b;
}
static Bounds worldBounds(const Bounds& b, const Xf& x) { Bounds r = { V(1e9f,1e9f,1e9f), V(-1e9f,-1e9f,-1e9f) }; for (int k = 0; k < 8; k++) { vec3 p = x * V(k & 1 ? b.hi.x : b.lo.x, k & 2 ? b.hi.y : b.lo.y, k & 4 ? b.hi.z : b.lo.z); for (int a = 0; a < 3; a++) { r.lo[a] = tmin(r.lo[a], p[a]); r.hi[a] = tmax(r.hi[a], p[a]); } } return r; }
// ray against a box given in a transform's local space; returns distance or -1
static float rayBox(vec3 o, vec3 d, const Xf& x, vec3 lo, vec3 hi) {
    mat3 inv = inverse(x.m); vec3 lo2 = inv * (o - x.t), ld = inv * d; float t0 = 0, t1 = 1e9f;
    for (int a = 0; a < 3; a++) { if (fabsf(ld[a]) < 1e-9f) { if (lo2[a] < lo[a] || lo2[a] > hi[a]) return -1; continue; } float u = (lo[a] - lo2[a]) / ld[a], v = (hi[a] - lo2[a]) / ld[a]; if (u > v) std::swap(u, v); t0 = tmax(t0, u); t1 = tmin(t1, v); } return t0 <= t1 ? t0 : -1;
}

static const int M_FX = MATS, M_FXGLOW = MATS + 1, M_GRID = MATS + 2;   // materials the engine keeps for itself
static bool matTransparent(int i) { if (i >= MATS) return i != M_GRID; const Material& m = P.mats[i]; return m.model == SH_GHOST || m.model == SH_GLASS || m.model == SH_HOLO || m.model == SH_WATER || m.tint[3] < 0.99f; }
struct TransChunk { float d; u32 at, n; };
static std::vector<TransChunk> g_chunks; static std::vector<Vtx> g_transTmp;
static void emitMesh(Frame& f, const std::vector<MV>& mesh, const Xf& x, const u8* col, int mat, int tex, bool tile = false) {   // tile: flat faces repeat their texture about every 2.5 m
    bool tr = matTransparent(mat) || col[3] < 250; std::vector<Vtx>& out = tr ? g_transTmp : f.opaque; mat3 nm = normalMat(x.m); size_t at = out.size(); out.resize(at + mesh.size()); Vtx* o = out.data() + at;
    vec3 rep = V(1, 1, 1); if (tile && tex >= 0 && !(mat < MATS && P.mats[mat].uvs < 0)) rep = V(tmax(1.f, floorf(len(x.m.a) / 2.5f + .5f)), tmax(1.f, floorf(len(x.m.b) / 2.5f + .5f)), tmax(1.f, floorf(len(x.m.c) / 2.5f + .5f)));
    for (size_t i = 0; i < mesh.size(); i++, o++) {
        const MV& m = mesh[i]; vec3 p = x * m.p, n = norm(nm * m.n); o->x = p.x; o->y = p.y; o->z = p.z; o->nx = (i8)(n.x * 127); o->ny = (i8)(n.y * 127); o->nz = (i8)(n.z * 127); o->pad = 0;
        o->r = col[0]; o->g = col[1]; o->b = col[2]; o->a = col[3]; float ax = fabsf(m.n.x), ay = fabsf(m.n.y), az = fabsf(m.n.z); o->u = m.u * (ax > ay && ax > az ? rep.z : rep.x); o->v = m.v * (ay >= ax && ay >= az ? rep.z : rep.y); o->mat = (u8)mat; o->tex = (u8)(tex + 1); o->flags = tr ? 1 : 0; o->pad2 = 0;
    }
    if (tr) { TransChunk c = { len(x.t - f.cam), (u32)at, (u32)mesh.size() }; g_chunks.push_back(c); }
}
static void emitModel(Frame& f, const Model& m, const Xf& root, int clip, float t, int matOverride = -1, const u8* tint = 0) {
    static std::vector<Xf> j, x; poseModel(m, clip >= 0 && clip < (int)m.clips.size() ? &m.clips[clip] : 0, t, j, x);
    for (size_t i = 0; i < m.parts.size(); i++) { const Part& p = m.parts[i]; if (p.hide) continue; u8 c[4]; for (int k = 0; k < 4; k++) c[k] = tint ? (u8)(p.col[k] * tint[k] / 255) : p.col[k]; emitMesh(f, g_prim[p.prim], root * x[i], c, matOverride >= 0 ? matOverride : p.mat, p.tex, p.prim == P_PLANE || p.prim == P_BOX || p.prim == P_ROUNDBOX || p.prim == P_WEDGE); }
}
static void emitBillboard(Frame& f, vec3 p, float size, const u8* col, int mat, float roll = 0, int tex = -1) {
    vec3 r = f.r * cosf(roll) + f.up * sinf(roll), u = f.up * cosf(roll) - f.r * sinf(roll); size_t at = g_transTmp.size(); vec3 q[4] = { p - r * size - u * size, p + r * size - u * size, p + r * size + u * size, p - r * size + u * size }; static const int I[6] = { 0,1,2,0,2,3 };
    for (int k = 0; k < 6; k++) { Vtx v = {}; vec3 w = q[I[k]]; v.x = w.x; v.y = w.y; v.z = w.z; vec3 n = -f.f; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); v.r = col[0]; v.g = col[1]; v.b = col[2]; v.a = col[3]; v.u = I[k] == 1 || I[k] == 2 ? 1.0f : 0.0f; v.v = I[k] < 2 ? 1.0f : 0.0f; v.mat = (u8)mat; v.tex = (u8)(tex + 1); v.flags = 1; g_transTmp.push_back(v); }
    TransChunk c = { len(p - f.cam), (u32)at, 6 }; g_chunks.push_back(c);
}
static void emitLine(Frame& f, vec3 a, vec3 b, float w, const u8* col, int mat = M_GRID) {   // a thin box
    vec3 d = b - a; float l = len(d); if (l < 1e-5f) return; d = d * (1 / l); vec3 s = norm(cross(d, fabsf(d.y) > .9f ? V(1, 0, 0) : V(0, 1, 0))), u = cross(s, d); Xf x = { { s * w, u * w, d * l }, (a + b) * .5f }; emitMesh(f, g_prim[P_BOX], x, col, mat, -1);
}
static void finishTransparent(Frame& f) { std::sort(g_chunks.begin(), g_chunks.end(), [](const TransChunk& a, const TransChunk& b) { return a.d > b.d; }); f.trans.clear(); f.trans.reserve(g_transTmp.size()); for (const TransChunk& c : g_chunks) f.trans.insert(f.trans.end(), g_transTmp.begin() + c.at, g_transTmp.begin() + c.at + c.n); }
static void beginGeometry(Frame& f) { f.opaque.clear(); f.trans.clear(); g_transTmp.clear(); g_chunks.clear(); memset(f.u.lp, 0, sizeof f.u.lp); memset(f.u.lc, 0, sizeof f.u.lc); memset(f.u.spotCol, 0, sizeof f.u.spotCol); }

static void setCamera(Frame& f, vec3 pos, vec3 dir, float fov, float roll = 0) {
    f.cam = pos; f.f = norm(dir); f.r = norm(cross(f.f, V(0, 1, 0))); if (fabsf(f.f.y) > 0.999f) f.r = V(1, 0, 0); f.up = cross(f.r, f.f);
    if (roll != 0) { vec3 r = f.r * cosf(roll) + f.up * sinf(roll); f.up = f.up * cosf(roll) - f.r * sinf(roll); f.r = r; } f.ty = tanf(fov * DEG * .5f); f.tx = f.ty * R.W / (float)R.H;
}
static bool project(const Frame& f, vec3 p, float& sx, float& sy) { vec3 d = p - f.cam; float w = dot(d, f.f); if (w < 0.05f) return false; sx = (dot(d, f.r) / (f.tx * w) * .5f + .5f) * R.W; sy = (-dot(d, f.up) / (f.ty * w) * .5f + .5f) * R.H; return true; }
static vec3 screenRay(const Frame& f, float mx, float my) { return norm(f.f + f.r * ((mx / R.W * 2 - 1) * f.tx) - f.up * ((my / R.H * 2 - 1) * f.ty)); }
struct PLight { vec3 pos; float radius; vec3 col; };
static std::vector<PLight> g_lights;
static void fillGlobals(Frame& f, const Env& e, const Post& p, float time) {
    ViewUbo& u = f.u; auto c4 = [](float* d, const float* s, float k, float w) { for (int i = 0; i < 3; i++) d[i] = s[i] * k; d[3] = w; };
    u.cam[3] = time; c4(u.fogCol, e.fog, 1, e.fogD); u.fogP[0] = 0; u.fogP[1] = e.fogFall; c4(u.skyTop, e.top, 1, e.stars); c4(u.skyHor, e.hor, 1, e.moon); vec3 s = -dirFrom(e.yaw * DEG, -e.pitch * DEG); u.sun[0] = s.x; u.sun[1] = s.y; u.sun[2] = s.z; u.sun[3] = e.ambI; c4(u.sunCol, e.sun, e.sunI, e.shadow); c4(u.ambCol, e.amb, 1, 0); u.clouds[0] = e.clouds; for (int i = 0; i < 3; i++) u.clouds[i + 1] = e.cloudCol[i];
    std::sort(g_lights.begin(), g_lights.end(), [&](const PLight& a, const PLight& b) { return len(a.pos - f.cam) - a.radius < len(b.pos - f.cam) - b.radius; });
    for (size_t i = 0; i < g_lights.size() && i < 16; i++) { vec3 r = g_lights[i].pos - f.cam; for (int k = 0; k < 3; k++) { u.lp[i][k] = r[k]; u.lc[i][k] = g_lights[i].col[k]; } u.lp[i][3] = g_lights[i].radius; }
    for (int i = 0; i < MAT_TOTAL; i++) { Material m; if (i < MATS) m = P.mats[i]; else { m.spec = 0; m.model = SH_UNLIT; if (i == M_FXGLOW) { m.model = SH_NEON; m.emis = 1.2f; } } float v[4][4] = { { m.tint[0], m.tint[1], m.tint[2], m.tint[3] }, { m.spec, m.gloss, m.emis, m.rim }, { (float)m.model, m.su, m.sv, m.wob }, { fabsf(m.uvs), m.dissolve, m.steps, m.refl } }; memcpy(u.mat[i * 4], v, 64); }
    float q[7][4] = { { p.exposure, p.contrast, p.color, p.sepia }, { p.grain, p.vig, p.flicker, p.scratch }, { p.bloom, p.thresh, p.ao, p.dof }, { p.focus, p.chroma, p.curve, p.scan }, { p.weave, p.letter, 0, 0 }, { p.tint[0], p.tint[1], p.tint[2], p.dither }, { p.outline, p.sharpen, time, p.pixel } }; memcpy(u.post, q, sizeof q); u.post[7][2] = u.post[7][3] = 0;
}

// ------------------------------------------------------------------ image generators
enum { IG_CLEAR, IG_NOISE, IG_CHECKER, IG_BRICK, IG_WOOD, IG_STONE, IG_STATIC, IG_GRADIENT, IG_STRIPES, IG_TILES, IG_SPIRAL, IG_GRASS, IG_METAL, IG_DOTS, IG_ROAD, IG_WALLPAPER, IG_BARK, IG_EYE, IG_HEX, IG_SCALES, IG_WAVES, IG_CLOUDS, IG_CAMO, IG_MARBLE, IG_CIRCUIT, IG_STARS, IG_CRACKS, IG_RUST, IG_PLAID, IG_ZIGZAG, IG_SHINGLE, IG_PARQUET, IG_LEAVES, IG_FLOWERS, IG_TARGET, IG_WEAVE, IG_BOOKS, IG_MOSAIC, IG_COUNT };
static const char* IGEN_N[] = { "Clear", "Noise", "Checker", "Brick", "Wood", "Stone", "Static", "Gradient", "Stripes", "Tiles", "Spiral", "Grass", "Metal", "Dots", "Road", "Wallpaper", "Bark", "Eye", "Honeycomb", "Scales", "Waves", "Clouds", "Camouflage", "Marble", "Circuit", "Stars", "Cracks", "Rust", "Plaid", "Zigzag", "Shingles", "Parquet", "Leaves", "Flowers", "Target", "Basket weave", "Books", "Mosaic" };
static float genMore(int kind, int x, int y, float n, float w, float r, u32 seed);
static void genImage(Image& im, int kind, const u8* A, const u8* B, u32 seed) {   // blends from color A to color B
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        float n = tnoise(x / 8.f, y / 8.f, 8, seed) * .5f + tnoise(x / 4.f, y / 4.f, 16, seed + 1) * .3f + tnoise(x / 2.f, y / 2.f, 32, seed + 2) * .2f, w = hashf(x, y, seed), k = 0; float dx = x - 31.5f, dy = y - 31.5f, r = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx) / (2 * PI) + .5f;
        switch (kind) {
        case IG_NOISE: k = n; break;
        case IG_CHECKER: k = ((x / 16 + y / 16) & 1) ? 1.f : 0.f; break;
        case IG_BRICK: { int row = y / 16, xx = (x + (row & 1) * 16) % 64; bool m = y % 16 < 2 || xx % 32 < 2; k = m ? 1 : .1f + .35f * hashf(xx / 32, row, seed) + .25f * n; if (!m && y % 16 == 2) k += .15f; break; }
        case IG_WOOD: { int pl = x / 16; k = .25f + .4f * tnoise(x / 2.f, y / 32.f, 32, seed) + .2f * hashf(pl, 3, seed) + .1f * w; if (x % 16 == 0) k = 1; break; }
        case IG_STONE: { float d1 = 9, d2 = 9; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int cx = x / 16 + i, cy = y / 16 + j, mx = (cx + 4) % 4, my = (cy + 4) % 4; float qx = (cx + .15f + .7f * hashf(mx, my, seed)) - x / 16.f, qy = (cy + .15f + .7f * hashf(mx, my, seed + 7)) - y / 16.f, d = sqrtf(qx * qx + qy * qy); if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d; } k = d2 - d1 < .09f ? 1 : .15f + .5f * n; break; }
        case IG_STATIC: k = w; break;
        case IG_GRADIENT: k = y / 63.f; break;
        case IG_STRIPES: k = (x / 8) & 1 ? 1.f : 0.f; break;
        case IG_TILES: k = x % 32 < 2 || y % 32 < 2 ? 1 : .12f * n + (((x / 32 + y / 32) & 1) ? .45f : 0); break;
        case IG_SPIRAL: { float s = a + logf(r + 1) * .9f; k = s - floorf(s) < .5f ? 0.f : 1.f; break; }
        case IG_GRASS: k = clampf(n * .7f + w * .45f - .1f, 0, 1); break;
        case IG_METAL: k = .3f + .25f * tnoise(x / 16.f, (float)y, 64, seed) + .15f * n; if (x % 32 == 0 || y % 32 == 0) k = 1; if ((x % 32 == 4 || x % 32 == 28) && (y % 32 == 4 || y % 32 == 28)) k = 0; break;
        case IG_DOTS: { int u = x % 16 - 8, v = y % 16 - 8; k = u * u + v * v < 22 ? 1.f : 0.f; break; }
        case IG_ROAD: k = .15f * w + .15f * n; if (x >= 30 && x < 34 && y % 32 < 18) k = 1; if (x < 3 || x > 60) k = .85f; break;
        case IG_WALLPAPER: { int u = x % 16; float yy = fabsf((float)(y % 32) - 16), c = fabsf((float)u - 8); k = u == 0 ? .7f : (yy + c * 1.6f < 9 && yy + c * 1.6f > 6) || (yy < 2 && c < 2) ? 1.f : .1f * n; break; }
        case IG_BARK: k = tnoise(x / 4.f, y / 16.f, 16, seed) * .7f + w * .3f; k = k < .35f ? 0 : k; break;
        case IG_EYE: k = r < 7 ? 0 : r < 17 ? .35f + .25f * hashf((int)(a * 40), 1, seed) : r < 18.5f ? .1f : 1 - .1f * n; if (r < 7 && dx < -1 && dy < -1 && r < 5) k = 1; break;
        default: k = genMore(kind, x, y, n, w, r, seed); break; }
        k = clampf(k, 0, 1); u8* p = im.px + (y * 64 + x) * 4; for (int c = 0; c < 4; c++) p[c] = (u8)(A[c] + (B[c] - A[c]) * k + .5f);
    }
}
static float genMore(int kind, int x, int y, float n, float w, float r, u32 seed) {   // the second batch of patterns; all but Target tile
    auto worley = [&](int per, float& d1, float& d2) { d1 = d2 = 9; float gx = x * per / 64.f, gy = y * per / 64.f; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int cx = (int)gx + i, cy = (int)gy + j, mx = (cx + per) % per, my = (cy + per) % per; float qx = cx + hashf(mx, my, seed) - gx, qy = cy + hashf(mx, my, seed + 7) - gy, d = sqrtf(qx * qx + qy * qy); if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d; } };
    switch (kind) {
    case IG_HEX: { float d1 = 99, d2 = 99; int id = 0; for (int cy = y / 16 - 1; cy <= y / 16 + 1; cy++) for (int cx = x / 16 - 1; cx <= x / 16 + 2; cx++) { float qx = cx * 16 + ((cy & 1) ? 0.f : 8.f) - x, qy = cy * 16 + 8.f - y, d = sqrtf(qx * qx + qy * qy); if (d < d1) { d2 = d1; d1 = d; id = (cx & 3) + (cy & 3) * 4; } else if (d < d2) d2 = d; } return d2 - d1 < 1.8f ? 1 : .1f + .35f * hashf(id, 2, seed); }
    case IG_SCALES: { int row = y / 8; float u = (x + (row & 1) * 8) % 16 - 7.5f, v = y % 8 + .5f, q = sqrtf(u * u + v * v); return fabsf(q - 7.6f) < 1 ? 1 : q < 7.6f ? .1f + v * .05f : .5f; }
    case IG_WAVES: { float k = .5f + .5f * sinf((y + 2.5f * sinf(x * 2 * PI / 32)) * 2 * PI / 16); return k * k * (.8f + .2f * w); }
    case IG_CLOUDS: return smooth(.38f, .68f, tnoise(x / 16.f, y / 16.f, 4, seed) * .55f + tnoise(x / 8.f, y / 8.f, 8, seed + 1) * .3f + tnoise(x / 4.f, y / 4.f, 16, seed + 2) * .15f);
    case IG_CAMO: { float q = tnoise(x / 12.8f, y / 12.8f, 5, seed) * .7f + n * .3f; return q < .4f ? 0 : q < .56f ? .45f : 1; }
    case IG_MARBLE: { float s = 1 - fabsf(sinf((x + y) * PI / 32 + tnoise(x / 16.f, y / 16.f, 4, seed) * 7 + n * 3)); return s * s * s * .9f + .12f * n; }
    case IG_CIRCUIT: { int u = x % 8, v = y % 8; float h = hashf(x / 8, y / 8, seed); bool on = h < .4f ? v == 3 : h < .75f ? u == 3 : h < .9f ? (u == 3 && v < 4) || (v == 3 && u > 2) : (u - 3) * (u - 3) + (v - 3) * (v - 3) < 6; return on ? 1 : .1f * n; }
    case IG_STARS: return w > .985f ? 1 : w > .97f ? .45f : .12f * n;
    case IG_CRACKS: { float a, b; worley(5, a, b); return tmax(1 - smooth(.02f, .13f, b - a + (n - .5f) * .06f), .25f * n); }
    case IG_RUST: return smooth(.42f, .62f, n) * .85f + .15f * w;
    case IG_PLAID: return (x % 32 < 12 ? .4f : 0) + (y % 32 < 12 ? .4f : 0) + (x % 32 == 22 || y % 32 == 22 ? .35f : 0) + ((x + y) & 1) * .06f;
    case IG_ZIGZAG: return ((y + abs(x % 16 - 8)) / 8) & 1 ? 1.f : 0.f;
    case IG_SHINGLE: { int row = y / 8, xx = (x + (row & 1) * 8) % 64; return xx % 16 == 0 || y % 8 == 7 ? 1 : .1f + .35f * hashf(xx / 16, row, seed) + .15f * w; }
    case IG_PARQUET: { int cx = x / 8, cy = y / 8, u = x % 8, v = y % 8, d = ((cx - cy) % 4 + 4) % 4; bool m = (d != 2 && v == 0) || (d != 1 && u == 0); if (d == 1) cx--; if (d == 2) cy--; return m ? 1 : .08f + .45f * hashf(cx & 7, cy & 7, seed) + .12f * (d < 2 ? hashf(x / 3, y, seed) : hashf(x, y / 3, seed)); }
    case IG_LEAVES: { float k = .1f * n; for (int i = 0; i < 16; i++) { float a = hashf(i, 3, seed) * 6.28f, qx = x - hashf(i, 1, seed) * 64, qy = y - hashf(i, 2, seed) * 64; qx -= 64 * floorf(qx / 64 + .5f); qy -= 64 * floorf(qy / 64 + .5f); float u = qx * cosf(a) + qy * sinf(a), v = -qx * sinf(a) + qy * cosf(a); if (u * u / 64 + v * v / 11 < 1) k = fabsf(v) < .6f ? .35f : .55f + .45f * hashf(i, 4, seed); } return k; }
    case IG_FLOWERS: { float u = (x + y / 32 * 16) % 32 - 15.5f, v = y % 32 - 15.5f, q = sqrtf(u * u + v * v); return q < 2.6f ? .45f : q < 6.5f + 3 * cosf(5 * atan2f(v, u)) ? 1 : .08f * n; }
    case IG_TARGET: return r > 31 ? 0.f : ((int)(r / 6.3f) & 1) ? 1.f : 0.f;
    case IG_WEAVE: return .1f + .75f * sinf(((((x / 8 + y / 8) & 1) ? y : x) % 8 + .5f) / 8 * PI) + .1f * w;
    case IG_BOOKS: { int sh = y / 32, u = x / 5 + sh * 20, v = y % 32; float k = v < 3 ? .05f : v < 4 + 9 * hashf(u, 1, seed) ? 0 : x % 5 == 0 ? .1f : .3f + .7f * hashf(u, 2, seed); return v > 14 && v < 17 && k > .25f ? k * .6f : k; }
    case IG_MOSAIC: return x % 8 == 0 || y % 8 == 0 ? 0 : .25f + .75f * hashf(x / 8, y / 8, seed);
    default: return 0; }
}
static void slotXY(int i, int& x, int& y) { if (i < 32) { x = i % 16 * 64; y = i / 16 * 64; } else { x = i % 32 * 64; y = 1856 + (i / 32 - 1) * 64; } }   // two rows on top, the rest under the icons
static void imageToAtlas(int i) { int ox, oy; slotXY(i, ox, oy); for (int y = 0; y < 64; y++) memcpy(&R.atlasPx[((size_t)(oy + y) * ATLAS_W + ox) * 4], P.imgs[i].px + y * 256, 256); R.touchAtlas(oy, oy + 64); }
