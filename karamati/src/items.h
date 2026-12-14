// items.h - the big catalogue: a few thousand more things for the story levels (and endless mode), mostly made by
// little generators. A generator takes a body plan (a fish, a microbe, a house, a cereal box...) plus a name, a
// couple of colours and a seed, and builds it from primitives. Everything is deterministic, so names stay stable
// between runs and the Thingopedia save keeps working.
#pragma once
#include "catalog.h"

static std::deque<std::string> g_nameStore;
static const char* NM(const std::string& s) { g_nameStore.push_back(s); return g_nameStore.back().c_str(); }
static u32 strHash(const char* s) { u32 h = 2166136261u; while (*s) { h ^= (u8)*s++; h *= 16777619u; } return h; }
struct HR { mutable u32 s; explicit HR(u32 seed) { s = hashu(seed * 2654435761u + 0x9E3779B9u) | 1u; } float f() const { return rnd01(s); } float r(float a, float b) const { return a + (b - a) * f(); } int i(int n) const { return (int)(f() * n) % n; } bool p(float c) const { return f() < c; } };
static HR hr(const std::string& n, u32 salt = 0) { return HR(strHash(n.c_str()) ^ salt); }

static const char* CN[12] = { "red", "orange", "yellow", "lime", "green", "teal", "blue", "purple", "pink", "white", "black", "brown" };
static const u32 CV[12] = { 0xFF4A4A, 0xFF9A3D, 0xFFE14D, 0xB4E85A, 0x4CC060, 0x3DD6C9, 0x5A8BFF, 0xA86CFF, 0xFF7FC0, 0xF4F4FA, 0x3A3448, 0xA0663A };
static u32 shade(u32 c, float k) { vec3 v = rgb(c) * k; auto q = [](float x) { return (u32)clampf(x * 255, 0, 255); }; return (q(v.x) << 16) | (q(v.y) << 8) | q(v.z); }
static u32 mixc(u32 a, u32 b, float t) { vec3 v = mix(rgb(a), rgb(b), t); auto q = [](float x) { return (u32)clampf(x * 255, 0, 255); }; return (q(v.x) << 16) | (q(v.y) << 8) | q(v.z); }
static u32 pal(HR& h) { return PALETTE[h.i(NPAL)]; }
static std::string cap(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = s[0] - 'a' + 'A'; return s; }
static void with(u32 th, int tg, float taper = 1) { g_th = th; g_tg = tg; g_taper = taper; }

// ------------------------------------------------------------------ body plans
// four legs, facing +x
struct Quad { u32 body, head, snout, ear; int ears = 0; float len = 1, leg = 0.45f, neck = 0, headS = 1; int spots = 0; u32 spotC = WHITE; int tail = 1; int horns = 0; float fluff = 0; };
static void quadruped(const Quad& q) {
    float L = q.len, h = q.leg;
    S(0, h + 0.33f, 0, L, 0.68f + q.fluff, 0.6f + q.fluff, q.body);
    for (int i = 0; i < 4; i++) C((i & 1) ? L * 0.3f : -L * 0.3f, h * 0.5f, (i & 2) ? 0.17f : -0.17f, 0.15f, h + 0.12f, 0.15f, q.body);
    for (int i = 0; i < 4; i++) C((i & 1) ? L * 0.3f : -L * 0.3f, 0.03f, (i & 2) ? 0.17f : -0.17f, 0.17f, 0.06f, 0.17f, shade(q.body, 0.55f));
    float hs = q.headS, hx = L * 0.48f + 0.12f + q.neck * 0.3f, hy = h + 0.55f + q.neck;
    if (q.neck > 0.05f) C(L * 0.4f + q.neck * 0.15f, h + 0.45f + q.neck * 0.5f, 0, 0.24f, q.neck + 0.35f, 0.24f, q.body, 0, 0, -22);
    S(hx, hy, 0, 0.5f * hs, 0.45f * hs, 0.44f * hs, q.head);
    S(hx + 0.24f * hs, hy - 0.08f * hs, 0, 0.28f * hs, 0.22f * hs, 0.3f * hs, q.snout);
    S(hx + 0.37f * hs, hy - 0.04f * hs, 0, 0.07f * hs, 0.06f * hs, 0.12f * hs, INK);
    eye(hx + 0.12f * hs, hy + 0.1f * hs, 0.13f * hs, 0.12f * hs); eye(hx + 0.12f * hs, hy + 0.1f * hs, -0.13f * hs, 0.12f * hs);
    for (int s = -1; s <= 1; s += 2) {
        float ez = s * 0.17f * hs, ey = hy + 0.2f * hs, ex = hx - 0.06f * hs;
        switch (q.ears) {
        case 0: S(ex, ey, ez, 0.14f * hs, 0.14f * hs, 0.06f * hs, q.ear); break;
        case 1: K(ex, ey + 0.05f * hs, ez, 0.14f * hs, 0.2f * hs, 0.08f * hs, q.ear); break;
        case 2: S(ex - 0.03f, ey + 0.2f * hs, ez * 0.7f, 0.1f * hs, 0.45f * hs, 0.06f * hs, q.ear, s * 8.0f); break;
        case 3: S(ex, hy - 0.05f * hs, s * 0.24f * hs, 0.14f * hs, 0.35f * hs, 0.06f * hs, q.ear, s * 15.0f); break;
        default: break;
        }
        if (q.horns == 1) K(ex + 0.04f, ey + 0.1f * hs, ez * 0.7f, 0.06f * hs, 0.2f * hs, 0.06f * hs, 0xFFF4DC, s * -20.0f);
        if (q.horns == 2) T(ex, ey + 0.05f * hs, ez, 0.22f * hs, 0.3f * hs, 0.22f * hs, 0xE8DCC0, 90, 0, 0);
    }
    for (int i = 0; i < q.spots; i++) { float a = i * 2.4f; S(cosf(a) * L * 0.3f, h + 0.42f + sinf(a * 1.7f) * 0.12f, (i & 1) ? 0.28f : -0.28f, 0.28f, 0.22f, 0.1f, q.spotC); }
    if (q.tail == 1) C(-L * 0.52f, h + 0.4f, 0, 0.06f, 0.4f, 0.06f, q.body, 0, 0, 40);
    if (q.tail == 2) S(-L * 0.52f, h + 0.5f, 0, 0.3f, 0.3f, 0.3f, q.ear);
    if (q.tail == 3) T(-L * 0.52f, h + 0.5f, 0, 0.18f, 0.25f, 0.18f, q.body, 90);
}
// two legs, facing +z
struct Pers { u32 skin = SKIN, shirt = 0x5A8BFF, pants = 0x3A3A58, hair = 0x6A4020, hatC = 0xFF4A4A; int hat = 0, extra = 0, hairK = 0; u32 exC = 0xFF4A4A; float tall = 1, headS = 1, girth = 1; };
static void person(const Pers& p) {
    float t = p.tall, hs = p.headS, g = p.girth;
    C(-0.09f * g, 0.22f * t, 0, 0.13f, 0.44f * t, 0.13f, p.pants); C(0.09f * g, 0.22f * t, 0, 0.13f, 0.44f * t, 0.13f, p.pants);
    B(-0.09f * g, 0.025f, 0.04f, 0.14f, 0.07f, 0.22f, INK); B(0.09f * g, 0.025f, 0.04f, 0.14f, 0.07f, 0.22f, INK);
    C(0, 0.62f * t, 0, 0.4f * g, 0.42f * t, 0.3f * g, p.shirt);
    S(0, 0.83f * t, 0, 0.4f * g, 0.12f, 0.3f * g, p.shirt);
    for (int s = -1; s <= 1; s += 2) { C(s * 0.25f * g, 0.64f * t, 0, 0.1f, 0.36f * t, 0.1f, p.shirt, 0, 0, s * 14.0f); S(s * 0.29f * g, 0.45f * t, 0, 0.11f, 0.11f, 0.11f, p.skin); }
    float hy = 0.86f * t + 0.2f * hs;
    S(0, hy, 0, 0.38f * hs, 0.38f * hs, 0.36f * hs, p.skin);
    if (p.hairK == 0) S(0, hy + 0.06f * hs, -0.03f * hs, 0.4f * hs, 0.32f * hs, 0.38f * hs, p.hair);
    if (p.hairK == 1) { S(0, hy + 0.06f * hs, -0.03f * hs, 0.4f * hs, 0.32f * hs, 0.38f * hs, p.hair); S(0, hy + 0.2f * hs, -0.12f * hs, 0.2f * hs, 0.2f * hs, 0.2f * hs, p.hair); }
    if (p.hairK == 2) { S(0, hy + 0.06f * hs, -0.03f * hs, 0.4f * hs, 0.32f * hs, 0.38f * hs, p.hair); S(0, hy - 0.12f * hs, -0.12f * hs, 0.42f * hs, 0.4f * hs, 0.2f * hs, p.hair); }
    eye(-0.075f * hs, hy + 0.01f * hs, 0.15f * hs, 0.08f * hs); eye(0.075f * hs, hy + 0.01f * hs, 0.15f * hs, 0.08f * hs);
    S(0, hy - 0.09f * hs, 0.16f * hs, 0.1f * hs, 0.04f * hs, 0.04f * hs, 0xC04050);
    float top = hy + 0.18f * hs;
    switch (p.hat) {
    case 1: S(0, top - 0.02f, 0, 0.4f * hs, 0.16f * hs, 0.4f * hs, p.hatC); B(0, top - 0.06f, 0.18f * hs, 0.3f * hs, 0.03f, 0.2f * hs, p.hatC); break;
    case 2: C(0, top, 0, 0.5f * hs, 0.03f, 0.5f * hs, p.hatC); C(0, top + 0.13f * hs, 0, 0.3f * hs, 0.26f * hs, 0.3f * hs, p.hatC); break;
    case 3: K(0, top + 0.15f * hs, 0, 0.34f * hs, 0.42f * hs, 0.34f * hs, p.hatC); S(0, top + 0.36f * hs, 0, 0.08f, 0.08f, 0.08f, 0xFFE14D); break;
    case 4: S(0, hy + 0.02f, 0, 0.46f * hs, 0.46f * hs, 0.46f * hs, p.hatC); B(0, hy, 0.19f * hs, 0.3f * hs, 0.14f * hs, 0.06f * hs, 0x9AD8FF); break;
    case 5: for (int i = 0; i < 5; i++) K(-0.14f * hs + i * 0.07f * hs, top + 0.04f, 0, 0.07f * hs, 0.14f * hs, 0.07f * hs, GOLD); C(0, top - 0.02f, 0, 0.36f * hs, 0.06f, 0.36f * hs, GOLD); break;
    case 6: for (int s = -1; s <= 1; s += 2) S(s * 0.15f * hs, top + 0.03f, 0, 0.15f * hs, 0.15f * hs, 0.08f * hs, p.hatC); break;
    case 7: for (int s = -1; s <= 1; s += 2) { C(s * 0.1f * hs, top + 0.08f, 0, 0.02f, 0.2f * hs, 0.02f, INK, 0, 0, s * -15.0f); S(s * 0.13f * hs, top + 0.18f * hs, 0, 0.07f, 0.07f, 0.07f, p.hatC); } break;
    case 8: for (int s = -1; s <= 1; s += 2) K(s * 0.14f * hs, top + 0.04f, 0, 0.12f * hs, 0.18f * hs, 0.08f * hs, p.hatC, 0, 0, s * -18.0f); break;
    case 9: C(0, top + 0.03f, 0, 0.36f * hs, 0.14f * hs, 0.36f * hs, 0xFFFFFF); S(0, top + 0.12f, 0, 0.42f * hs, 0.2f * hs, 0.42f * hs, 0xFFFFFF); break;
    default: break;
    }
    switch (p.extra) {
    case 1: B(0, 0.55f * t, -0.2f, 0.5f * g, 0.65f * t, 0.03f, p.exC, 8); break;
    case 2: B(0, 0.65f * t, -0.2f, 0.3f, 0.32f * t, 0.16f, p.exC); break;
    case 3: C(0, 0.42f * t, 0, 0.62f * g, 0.08f, 0.55f * g, p.exC); break;
    case 4: C(0, 0.4f * t, -0.2f, 0.06f, 0.4f, 0.06f, p.exC, 50); break;
    case 5: B(0, hy + 0.04f * hs, 0.16f * hs, 0.36f * hs, 0.1f * hs, 0.04f, p.exC); break;
    case 6: B(0.32f * g, 0.65f * t, 0.12f, 0.05f, 0.6f * t, 0.05f, p.exC, 30); break;
    case 7: for (int s = -1; s <= 1; s += 2) S(s * 0.25f, 0.7f * t, -0.2f, 0.38f, 0.5f * t, 0.05f, p.exC, 0, s * 20.0f, s * 20.0f); break;
    case 8: B(0, 0.52f * t, 0.155f * g, 0.3f * g, 0.3f * t, 0.02f, p.exC); break;   // apron / logo
    default: break;
    }
}
static void box3(float w, float h, float d, u32 c, u32 lab, u32 band, bool face) {
    B(0, h * 0.5f, 0, w, h, d, c); B(0, h * 0.55f, d * 0.5f + 0.005f, w * 0.78f, h * 0.42f, 0.01f, lab); B(0, h * 0.92f, 0, w * 1.01f, h * 0.08f, d * 1.01f, band);
    if (face) { eye(-w * 0.16f, h * 0.6f, d * 0.5f + 0.01f, tmin(w, h) * 0.13f); eye(w * 0.16f, h * 0.6f, d * 0.5f + 0.01f, tmin(w, h) * 0.14f); S(0, h * 0.44f, d * 0.5f + 0.01f, w * 0.2f, h * 0.05f, 0.02f, INK); }
}
static void can3(float dia, float h, u32 c, u32 lab, bool face) {
    C(0, h * 0.5f, 0, dia, h, dia, GREY); C(0, h * 0.5f, 0, dia * 1.01f, h * 0.78f, dia * 1.01f, c); C(0, h * 0.5f, 0, dia * 1.02f, h * 0.3f, dia * 1.02f, lab);
    T(0, h, 0, dia * 0.95f, 0.2f, dia * 0.95f, GREY);
    if (face) { eye(-dia * 0.17f, h * 0.55f, dia * 0.48f, dia * 0.14f); eye(dia * 0.17f, h * 0.55f, dia * 0.48f, dia * 0.15f); }
}
static void bottle3(float dia, float h, u32 c, u32 cap, u32 lab, bool face) {
    C(0, h * 0.33f, 0, dia, h * 0.66f, dia, c); S(0, h * 0.66f, 0, dia, dia * 0.6f, dia, c); C(0, h * 0.8f, 0, dia * 0.38f, h * 0.25f, dia * 0.38f, c); C(0, h * 0.95f, 0, dia * 0.44f, h * 0.08f, dia * 0.44f, cap);
    C(0, h * 0.35f, 0, dia * 1.02f, h * 0.28f, dia * 1.02f, lab);
    if (face) { eye(-dia * 0.17f, h * 0.36f, dia * 0.48f, dia * 0.14f); eye(dia * 0.17f, h * 0.36f, dia * 0.48f, dia * 0.15f); }
}
static void jar3(float dia, float h, u32 c, u32 lid, u32 lab, bool face) {
    C(0, h * 0.45f, 0, dia, h * 0.9f, dia, c); C(0, h * 0.95f, 0, dia * 0.86f, h * 0.12f, dia * 0.86f, lid); C(0, h * 0.45f, 0, dia * 1.02f, h * 0.36f, dia * 1.02f, lab);
    if (face) { eye(-dia * 0.17f, h * 0.48f, dia * 0.48f, dia * 0.14f); eye(dia * 0.17f, h * 0.48f, dia * 0.48f, dia * 0.15f); }
}
static void bag3(float w, float h, u32 c, u32 lab, bool face) {
    S(0, h * 0.5f, 0, w, h, w * 0.4f, c); B(0, h * 0.98f, 0, w * 0.95f, h * 0.06f, w * 0.12f, shade(c, 0.8f)); B(0, h * 0.04f, 0, w * 0.95f, h * 0.06f, w * 0.12f, shade(c, 0.8f));
    S(0, h * 0.52f, w * 0.17f, w * 0.5f, h * 0.4f, w * 0.1f, lab);
    if (face) { eye(-w * 0.12f, h * 0.6f, w * 0.2f, w * 0.1f); eye(w * 0.12f, h * 0.6f, w * 0.2f, w * 0.11f); }
}
static void carton3(float w, float h, u32 c, u32 lab, bool face) {
    B(0, h * 0.4f, 0, w, h * 0.8f, w, c); B(0, h * 0.85f, w * 0.22f, w, w * 0.08f, w * 0.65f, c, 45); B(0, h * 0.85f, -w * 0.22f, w, w * 0.08f, w * 0.65f, c, -45); B(0, h * 0.97f, 0, w, h * 0.08f, 0.03f, c);
    B(0, h * 0.4f, w * 0.5f + 0.005f, w * 0.8f, h * 0.4f, 0.01f, lab);
    if (face) { eye(-w * 0.17f, h * 0.45f, w * 0.5f + 0.01f, w * 0.14f); eye(w * 0.17f, h * 0.45f, w * 0.5f + 0.01f, w * 0.15f); }
}
static void bar3(float l, u32 c, u32 lab) { B(0, 0.07f, 0, l, 0.14f, l * 0.35f, c); B(0, 0.072f, 0, l * 0.55f, 0.15f, l * 0.36f, lab); B(l * 0.48f, 0.07f, 0, l * 0.06f, 0.1f, l * 0.37f, shade(c, 0.8f)); B(-l * 0.48f, 0.07f, 0, l * 0.06f, 0.1f, l * 0.37f, shade(c, 0.8f)); }

// ------------------------------------------------------------------ food and the market
static void genProduce() {
    with(TH_MARKET | TH_KITCHEN | TH_PICNIC | TH_FARM, T_FOOD);
    struct PR { const char* n; int sh; u32 c, c2; float sz; };
    static const PR L[] = {
        {"green apple",0,0x8CE04A,0x6A4020,0.08f},{"golden apple",0,0xFFD84A,0x6A4020,0.08f},{"peach",0,0xFFB38A,0x6A4020,0.075f},{"nectarine",0,0xFF7A5A,0x6A4020,0.07f},
        {"orange",0,0xFF9A3D,0x4CC060,0.08f},{"tangerine",0,0xFFA040,0x4CC060,0.06f},{"grapefruit",0,0xFFB070,0x4CC060,0.11f},{"coconut",0,0x8A5A30,0x6A4020,0.14f},
        {"pomegranate",0,0xC02040,0xC02040,0.1f},{"cherry tomato",0,0xFF3A3A,0x4CC060,0.025f},{"tomato",0,0xFF3A3A,0x4CC060,0.08f},{"plum",1,0x8A3AA0,0x6A4020,0.05f},
        {"lemon",1,0xFFE84A,0x4CC060,0.08f},{"lime",1,0x8CE04A,0x4CC060,0.06f},{"apricot",1,0xFFB050,0x6A4020,0.05f},{"kiwi",1,0x9A7040,0x9A7040,0.07f},
        {"mango",1,0xFF9A3D,0x4CC060,0.12f},{"papaya",1,0xFFB050,0x4CC060,0.18f},{"fig",1,0x7A4A8A,0x6A4020,0.05f},{"date",1,0x8A5020,0x8A5020,0.04f},
        {"cucumber",2,0x3A9A40,0x3A9A40,0.2f},{"zucchini",2,0x4AAA50,0x6A4020,0.22f},{"eggplant",2,0x6A3AA0,0x4CC060,0.2f},{"pickle",2,0x7AAA3A,0x7AAA3A,0.1f},
        {"green bean",2,0x5ACA4A,0x5ACA4A,0.12f},{"okra",2,0x6ABA4A,0x6ABA4A,0.08f},{"leek",2,0xD8F0C0,0x4CC060,0.35f},{"baguette",2,0xE8B070,0xE8B070,0.6f},
        {"green grapes",3,0xB4E85A,0x6A4020,0.15f},{"red grapes",3,0x9A3A6A,0x6A4020,0.15f},{"blueberries",3,0x4A5AC0,0x4A5AC0,0.05f},{"blackberry",3,0x3A2A4A,0x4CC060,0.025f},
        {"raspberry",3,0xFF4A6A,0x4CC060,0.02f},{"red currants",3,0xFF2A3A,0x4CC060,0.06f},{"lettuce",4,0x8CE04A,0x6ACA4A,0.2f},{"cabbage",4,0x9AD88A,0x7AC07A,0.2f},
        {"red cabbage",4,0x8A3A8A,0x6A2A7A,0.2f},{"bok choy",4,0x6ACA4A,0xF0F8E0,0.25f},{"brussels sprout",4,0x6ACA4A,0x5ABA3A,0.035f},{"carrot",5,0xFF8A20,0x4CC060,0.18f},
        {"parsnip",5,0xF4E8C0,0x4CC060,0.2f},{"chili pepper",5,0xFF2A2A,0x4CC060,0.07f},{"jalapeno",5,0x3AAA3A,0x4CC060,0.07f},{"watermelon",6,0x3AAA3A,0x2A7A2A,0.35f},
        {"cantaloupe",6,0xE8C890,0xC8A870,0.18f},{"honeydew",6,0xD8F0A0,0xC0E090,0.18f},{"pineapple",7,0xE8B040,0x4CC060,0.3f},{"pear",8,0xC8E05A,0x6A4020,0.1f},
        {"avocado",8,0x3A6A2A,0x6A4020,0.1f},{"butternut squash",8,0xF0C080,0x6A4020,0.25f},{"red bell pepper",9,0xFF3A3A,0x4CC060,0.1f},{"yellow bell pepper",9,0xFFD84A,0x4CC060,0.1f},
        {"green bell pepper",9,0x4AB040,0x4CC060,0.1f},{"corn",10,0xFFE04A,0x8CD060,0.22f},{"broccoli",11,0x3AA040,0x8CD060,0.15f},{"cauliflower",11,0xFFFCEC,0x8CD060,0.15f},
        {"pumpkin",12,0xFF8A20,0x4A8A30,0.35f},{"gourd",12,0xFFD84A,0x4A8A30,0.18f},{"button mushroom",13,0xF4E8D8,0xF4E8D8,0.04f},{"portobello",13,0x8A6A4A,0xE8D8C0,0.1f},
        {"toadstool",13,0xFF3A3A,0xFFFFFF,0.08f},{"plantain",14,0x8AAA3A,0x6A4020,0.25f},{"radish",15,0xFF3A6A,0x4CC060,0.04f},{"beet",15,0x8A2A5A,0x4CC060,0.08f},
        {"turnip",15,0xF0E0F0,0x4CC060,0.09f},{"onion",15,0xE8C090,0xE8C090,0.08f},{"red onion",15,0x9A3A6A,0x9A3A6A,0.08f},{"garlic",15,0xFFF8F0,0xFFF8F0,0.05f},
        {"potato",16,0xC89A60,0xC89A60,0.1f},{"sweet potato",16,0xD86A3A,0xD86A3A,0.15f},{"ginger root",16,0xE0C080,0xE0C080,0.08f},{"walnut",16,0xC8A070,0xC8A070,0.03f} };
    for (const PR& p : L) {
        HR h = hr(p.n); bool face = h.p(0.55f); float ex = h.r(0.9f, 1.1f);
        def(p.n, p.sz, 0, S_POP, [=] {
            switch (p.sh) {
            case 0: S(0, 0.48f, 0, ex, 0.95f, 1, p.c); C(0, 1.0f, 0, 0.06f, 0.22f, 0.06f, WOOD); B(0.1f, 1.04f, 0, 0.22f, 0.04f, 0.12f, p.c2, 0, 0, 20); break;
            case 1: S(0, 0.4f, 0, 1.25f, 0.8f, 0.8f, p.c); S(0.62f, 0.4f, 0, 0.12f, 0.12f, 0.12f, shade(p.c, 0.8f)); break;
            case 2: S(0, 0.2f, 0, 1, 0.38f, 0.38f, p.c); C(-0.5f, 0.22f, 0, 0.08f, 0.12f, 0.08f, p.c2, 0, 0, 90); for (int i = 0; i < 5; i++) S(-0.3f + i * 0.15f, 0.36f, 0.05f, 0.05f, 0.03f, 0.05f, shade(p.c, 1.2f)); break;
            case 3: for (int i = 0; i < 12; i++) { float a = i * 2.4f, y = 0.2f + (i % 4) * 0.2f, rr = 0.25f - (i % 4) * 0.04f; S(cosf(a) * rr, 1 - y, sinf(a) * rr, 0.28f, 0.28f, 0.28f, i & 1 ? p.c : shade(p.c, 0.85f)); } C(0, 1.0f, 0, 0.04f, 0.2f, 0.04f, p.c2); break;
            case 4: S(0, 0.45f, 0, 1, 0.85f, 1, p.c); for (int i = 0; i < 5; i++) S(cosf(i * 1.25f) * 0.25f, 0.55f, sinf(i * 1.25f) * 0.25f, 0.7f, 0.55f, 0.35f, i & 1 ? p.c2 : p.c, 0, i * 72.0f, 25); break;
            case 5: K(0, 0.15f, 0, 0.3f, 1, 0.3f, p.c, 0, 0, 90); for (int i = 0; i < 3; i++) B(-0.55f, 0.15f, (i - 1) * 0.06f, 0.35f, 0.04f, 0.06f, p.c2, 0, (i - 1) * 20.0f, 20); break;
            case 6: S(0, 0.42f, 0, 1, 0.85f, 0.85f, p.c); for (int i = 0; i < 6; i++) S(0, 0.42f, 0, 1.01f, 0.86f, 0.1f, p.c2, 0, i * 30.0f, 0); break;
            case 7: S(0, 0.32f, 0, 0.5f, 0.65f, 0.5f, p.c); for (int i = 0; i < 6; i++) K(cosf(i * 1.05f) * 0.06f, 0.78f, sinf(i * 1.05f) * 0.06f, 0.1f, 0.45f, 0.04f, p.c2, sinf(i * 1.05f) * 25, 0, -cosf(i * 1.05f) * 25); break;
            case 8: S(0, 0.3f, 0, 0.75f, 0.6f, 0.75f, p.c); S(0, 0.7f, 0, 0.45f, 0.5f, 0.45f, p.c); C(0, 1.0f, 0, 0.05f, 0.15f, 0.05f, p.c2); break;
            case 9: for (int i = 0; i < 4; i++) S(cosf(i * 1.57f) * 0.15f, 0.42f, sinf(i * 1.57f) * 0.15f, 0.6f, 0.85f, 0.6f, p.c); C(0, 0.9f, 0, 0.08f, 0.15f, 0.08f, p.c2); break;
            case 10: S(0, 0.15f, 0, 1, 0.3f, 0.3f, p.c); for (int s = -1; s <= 1; s += 2) S(-0.1f, 0.15f, s * 0.08f, 0.9f, 0.12f, 0.2f, p.c2, 0, s * 10.0f, 0); break;
            case 11: C(0, 0.25f, 0, 0.25f, 0.5f, 0.25f, 0x8CD060); for (int i = 0; i < 7; i++) S(cosf(i * 0.9f) * 0.22f * (i > 0), 0.68f + (i == 0) * 0.08f, sinf(i * 0.9f) * 0.22f * (i > 0), 0.45f, 0.4f, 0.45f, p.c); break;
            case 12: for (int i = 0; i < 6; i++) S(cosf(i * 1.05f) * 0.14f, 0.35f, sinf(i * 1.05f) * 0.14f, 0.55f, 0.7f, 0.55f, i & 1 ? p.c : shade(p.c, 0.9f)); C(0, 0.75f, 0, 0.1f, 0.2f, 0.1f, p.c2); break;
            case 13: C(0, 0.25f, 0, 0.35f, 0.5f, 0.35f, p.c2); S(0, 0.55f, 0, 1, 0.55f, 1, p.c); if (p.c2 == 0xFFFFFF) for (int i = 0; i < 4; i++) S(cosf(i * 1.6f) * 0.25f, 0.78f, sinf(i * 1.6f) * 0.25f, 0.15f, 0.08f, 0.15f, WHITE); break;
            case 14: C(-0.3f, 0.12f, 0, 0.2f, 0.4f, 0.2f, p.c, 0, 0, 60); C(0, 0.07f, 0, 0.22f, 0.35f, 0.22f, p.c, 0, 0, 90); C(0.3f, 0.12f, 0, 0.2f, 0.4f, 0.2f, p.c, 0, 0, 120); break;
            case 15: S(0, 0.38f, 0, 0.8f, 0.75f, 0.8f, p.c); K(0, 0.05f, 0, 0.15f, 0.25f, 0.15f, p.c, 180); if (p.c2 != p.c) for (int i = 0; i < 3; i++) B(0, 0.95f, 0, 0.06f, 0.5f, 0.15f, p.c2, 0, i * 60.0f, (i - 1) * 15.0f); else K(0, 0.85f, 0, 0.15f, 0.25f, 0.15f, p.c); break;
            default: S(0, 0.3f, 0, 1, 0.6f, 0.7f, p.c); S(0.3f, 0.35f, 0.1f, 0.5f, 0.45f, 0.5f, shade(p.c, 0.95f)); for (int i = 0; i < 4; i++) S(cosf(i * 1.6f) * 0.3f, 0.5f, sinf(i * 1.6f) * 0.25f, 0.05f, 0.03f, 0.05f, shade(p.c, 0.7f)); break;
            }
            if (face) eyes(p.sh == 2 || p.sh == 10 || p.sh == 14 ? 0.25f : 0.5f, p.sh == 2 || p.sh == 10 ? 0.18f : 0.42f, 0.12f, 0.12f);
        });
    }
}
static void genPackaged() {
    with(TH_MARKET, T_FOOD);
    static const char* BR[] = { "Quackers", "Wobble", "Grandma Gloop's", "Snorkel", "Bloop", "Mega Munch", "Tiny Tim's", "Crunchwell", "Fizzwhistle", "Captain Yum", "Dr. Bonk's",
        "Puddleby", "Honk Brand", "Sir Chompsalot", "Happy Hippo", "Jolly Jelly", "Noodle Ninja", "Space Spud", "Super Duper", "Mister Mustard", "Big Bob's", "Wiggly", "Zippy", "Moo-Moo",
        "Breakfast Bros", "Lazy Llama", "Sneezy", "Bubble", "Kooky", "Tasty Tess's", "Goose Gourmet", "Uncle Ugg's" };
    struct PD { const char* n; int kind; float sz; int snd; };   // kind: 0 tall box 1 wide box 2 small box 3 can 4 slim can 5 bottle 6 jar 7 bag 8 bar 9 carton 10 jug 11 cup
    static const PD PDS[] = { {"cereal",0,0.3f,S_CRINKLE},{"crackers",1,0.22f,S_CRINKLE},{"cookies",1,0.2f,S_CRINKLE},{"tea",2,0.12f,S_CRINKLE},{"soup",3,0.11f,S_CLANG},{"baked beans",3,0.11f,S_CLANG},
        {"soda",4,0.12f,S_CLANG},{"lemonade",5,0.3f,S_PLINK},{"ketchup",5,0.2f,S_SPLAT},{"hot sauce",5,0.15f,S_PLINK},{"jam",6,0.1f,S_PLINK},{"pickles",6,0.16f,S_PLINK},{"peanut butter",6,0.12f,S_PLINK},
        {"potato chips",7,0.28f,S_CRINKLE},{"cheese puffs",7,0.28f,S_CRINKLE},{"candy bar",8,0.12f,S_CRINKLE},{"orange juice",9,0.24f,S_POP},{"milk",10,0.26f,S_POP},{"instant noodles",11,0.1f,S_POP},{"cocoa",3,0.15f,S_CLANG} };
    int nb = sizeof BR / sizeof BR[0];
    for (const PD& d : PDS) for (int b = 0; b < nb; b++) {
        std::string nm = std::string(BR[b]) + " " + d.n; HR h = hr(nm);
        u32 c = pal(h), lab = h.p(0.5f) ? WHITE : pal(h), band = CV[h.i(12)]; bool face = h.p(0.45f); float sz = d.sz * h.r(0.9f, 1.15f);
        int kind = d.kind;
        def(NM(nm), sz, 0, d.snd, [=] {
            switch (kind) {
            case 0: box3(0.7f, 1, 0.25f, c, lab, band, face); break;
            case 1: box3(1, 0.55f, 0.3f, c, lab, band, face); break;
            case 2: box3(0.8f, 0.6f, 0.6f, c, lab, band, face); break;
            case 3: can3(0.7f, 1, c, lab, face); break;
            case 4: can3(0.5f, 1, c, lab, face); break;
            case 5: bottle3(0.35f, 1, c, band, lab, face); break;
            case 6: jar3(0.8f, 1, lab, c, band, face); break;
            case 7: bag3(0.8f, 1, c, lab, face); break;
            case 8: bar3(1, c, lab); break;
            case 9: carton3(0.45f, 1, c, lab, face); break;
            case 10: C(0, 0.4f, 0, 0.6f, 0.8f, 0.5f, WHITE); C(0, 0.88f, 0, 0.2f, 0.14f, 0.2f, c); T(0.25f, 0.6f, 0, 0.3f, 0.35f, 0.3f, WHITE, 90); C(0, 0.4f, 0, 0.62f, 0.3f, 0.52f, lab); if (face) eyes(0.45f, 0.26f, 0.1f, 0.09f); break;
            default: C(0, 0.4f, 0, 0.9f, 0.8f, 0.9f, c); C(0, 0.82f, 0, 0.95f, 0.05f, 0.95f, WHITE); C(0, 0.4f, 0, 0.92f, 0.3f, 0.92f, lab); if (face) eyes(0.45f, 0.45f, 0.14f, 0.12f); break;
            }
        });
    }
}
static void genTreats() {
    with(TH_MARKET | TH_KITCHEN | TH_PICNIC | TH_PARK, T_FOOD);
    struct FL { const char* n; u32 c; };
    static const FL F[] = { {"strawberry",0xFF7FA0},{"chocolate",0x8A5030},{"vanilla",0xFFF4D8},{"mint",0x9AF0C8},{"bubblegum",0xFF9BD8},{"lemon",0xFFF07A},{"blueberry",0x7A8AFF},
        {"pistachio",0xB8E08A},{"mango",0xFFB040},{"cookie dough",0xE8C8A0},{"rocky road",0x7A5040},{"cotton candy",0xC8B0FF},{"banana",0xFFE88A},{"raspberry",0xFF4A7A},{"caramel",0xD89A50},{"grape",0xA060C0} };
    for (const FL& f : F) {
        std::string n = f.n; u32 c = f.c; HR h = hr(n);
        def(NM("scoop of " + n + " ice cream"), 0.16f, 0, S_POP, [=] { K(0, 0.3f, 0, 0.45f, 0.6f, 0.45f, 0xE8B070, 180); S(0, 0.72f, 0, 0.55f, 0.5f, 0.55f, c); S(0, 0.98f, 0, 0.12f, 0.12f, 0.12f, 0xFF2A40); eyes(0.75f, 0.25f, 0.1f, 0.09f); });
        def(NM(n + " cake"), 0.3f, 0, S_POP, [=] { C(0, 0.25f, 0, 1, 0.5f, 1, c); C(0, 0.52f, 0, 1.02f, 0.06f, 1.02f, WHITE); C(0, 0.72f, 0, 0.7f, 0.4f, 0.7f, c); for (int i = 0; i < 8; i++) S(cosf(i * 0.785f) * 0.42f, 0.55f, sinf(i * 0.785f) * 0.42f, 0.1f, 0.1f, 0.1f, 0xFF2A40); C(0, 1.0f, 0, 0.04f, 0.2f, 0.04f, pal(*const_cast<HR*>(&h))); eyes(0.3f, 0.5f, 0.15f, 0.12f); });
        def(NM(n + " donut"), 0.09f, 0, S_POP, [=] { T(0, 0.15f, 0, 1, 1, 1, 0xE8B070); T(0, 0.2f, 0, 0.98f, 0.8f, 0.98f, c); for (int i = 0; i < 6; i++) B(cosf(i * 1.05f) * 0.36f, 0.3f, sinf(i * 1.05f) * 0.36f, 0.12f, 0.03f, 0.03f, PALETTE[i % NPAL], 0, i * 40.0f, 0); });
        def(NM(n + " cupcake"), 0.07f, 0, S_POP, [=] { C(0, 0.3f, 0, 0.8f, 0.6f, 0.8f, shade(c, 0.8f)); S(0, 0.72f, 0, 1, 0.6f, 1, c); S(0, 1.0f, 0, 0.6f, 0.4f, 0.6f, c); S(0, 1.25f, 0, 0.22f, 0.22f, 0.22f, 0xFF2A40); eyes(0.42f, 0.4f, 0.14f, 0.14f); });
        def(NM(n + " lollipop"), 0.15f, 0, S_PLINK, [=] { C(0, 0.35f, 0, 0.05f, 0.7f, 0.05f, WHITE); C(0, 0.82f, 0, 0.55f, 0.12f, 0.55f, c, 90); T(0, 0.82f, 0.01f, 0.4f, 0.4f, 0.4f, WHITE, 90); });
        def(NM(n + " milkshake"), 0.2f, 0, S_SLURP, [=] { C(0, 0.35f, 0, 0.5f, 0.7f, 0.5f, c); S(0, 0.75f, 0, 0.55f, 0.3f, 0.55f, WHITE); C(0.1f, 0.95f, 0, 0.05f, 0.5f, 0.05f, 0xFF4A6A, 0, 0, -15); S(-0.05f, 0.92f, 0, 0.12f, 0.12f, 0.12f, 0xFF2A40); eyes(0.4f, 0.25f, 0.1f, 0.09f); });
    }
    static const char* PIE[] = { "apple", "cherry", "pumpkin", "blueberry", "lemon meringue", "pecan", "key lime", "rhubarb", "peach", "mud" };
    static const u32 PIEC[] = { 0xE8C070, 0xC02040, 0xFF9A3D, 0x5A5AC0, 0xFFF4A0, 0x8A5030, 0xC0F080, 0xE06080, 0xFFB070, 0x6A4030 };
    for (int i = 0; i < 10; i++) { u32 c = PIEC[i]; def(NM(std::string(PIE[i]) + " pie"), 0.25f, 0, S_SPLAT, [=] { C(0, 0.15f, 0, 1, 0.3f, 1, 0xE8B070); C(0, 0.3f, 0, 0.9f, 0.05f, 0.9f, c); T(0, 0.3f, 0, 1.05f, 0.4f, 1.05f, 0xF0C080); for (int k = 0; k < 4; k++) B(0, 0.33f, 0, 0.9f, 0.03f, 0.06f, 0xF0C080, 0, k * 45.0f, 0); }); }
    static const char* SW[] = { "ham", "cheese", "jelly", "tuna", "egg salad", "veggie", "club", "pickle", "banana", "cucumber" };
    for (int i = 0; i < 10; i++) { HR h = hr(SW[i]); u32 c = pal(h); def(NM(std::string(SW[i]) + " sandwich"), 0.12f, 0, S_POP, [=] { B(0, 0.1f, 0, 1, 0.2f, 1, 0xF4E0B0); B(0, 0.23f, 0, 1.05f, 0.08f, 1.05f, c); B(0, 0.3f, 0, 1.04f, 0.05f, 1.04f, LEAF); B(0, 0.42f, 0, 1, 0.2f, 1, 0xF4E0B0); C(0, 0.6f, 0, 0.03f, 0.3f, 0.03f, WOOD); S(0, 0.78f, 0, 0.1f, 0.1f, 0.1f, 0xFF4A4A); eyes(0.42f, 0.5f, 0.15f, 0.12f); }); }
    static const char* PZ[] = { "pepperoni", "cheese", "mushroom", "pineapple", "veggie", "olive", "meatball", "anchovy" };
    for (int i = 0; i < 8; i++) { HR h = hr(PZ[i]); u32 c = pal(h); def(NM(std::string(PZ[i]) + " pizza"), 0.35f, 0, S_SPLAT, [=] { C(0, 0.04f, 0, 1, 0.08f, 1, 0xE8B070); C(0, 0.085f, 0, 0.9f, 0.02f, 0.9f, 0xFFD060); for (int k = 0; k < 9; k++) C(cosf(k * 2.4f) * 0.3f * (k > 0), 0.1f, sinf(k * 2.4f) * 0.3f * (k > 0), 0.14f, 0.02f, 0.14f, c); }); }
    static const char* CH[] = { "swiss cheese", "cheddar", "brie", "blue cheese", "gouda", "parmesan", "mozzarella", "stinky cheese" };
    static const u32 CHC[] = { 0xFFE07A, 0xFFB040, 0xFFF8E0, 0xE8F0F8, 0xFFC850, 0xFFF0B0, 0xFFFFFF, 0xE0E080 };
    for (int i = 0; i < 8; i++) { u32 c = CHC[i]; bool wedge = i % 2 == 0; def(CH[i], 0.12f, 0, S_SQUISH, [=] { if (wedge) { K(0, 0.25f, 0, 1, 0.5f, 0.9f, c, 0, 45, 0); B(0, 0.25f, 0, 0.5f, 0.5f, 0.5f, c, 0, 45, 0); for (int k = 0; k < 4; k++) S(-0.2f + k * 0.13f, 0.3f, 0.3f, 0.1f, 0.1f, 0.1f, shade(c, 0.8f)); } else { C(0, 0.25f, 0, 1, 0.5f, 1, c); C(0, 0.25f, 0, 1.02f, 0.4f, 1.02f, shade(c, 0.92f)); } eyes(0.32f, 0.45f, 0.12f, 0.1f); }); }
    static const char* BRD[] = { "loaf of bread", "bagel", "croissant", "pretzel", "muffin", "cinnamon roll", "hot dog", "hamburger", "taco", "burrito", "dumpling", "spring roll", "waffle", "pancake stack", "french fries", "fried egg", "drumstick", "sausage", "steak", "fish stick" };
    for (int i = 0; i < 20; i++) { int k = i; def(BRD[i], 0.06f + (i % 5) * 0.03f, 0, S_POP, [=] {
        switch (k) {
        case 0: S(0, 0.35f, 0, 1, 0.7f, 0.55f, 0xD89A50); B(0, 0.22f, 0, 0.98f, 0.44f, 0.53f, 0xE8B070); break;
        case 1: T(0, 0.2f, 0, 1, 0.9f, 1, 0xD8A060); for (int j = 0; j < 8; j++) S(cosf(j * 0.8f) * 0.35f, 0.33f, sinf(j * 0.8f) * 0.35f, 0.04f, 0.02f, 0.04f, WHITE); break;
        case 2: for (int j = 0; j < 5; j++) S(-0.4f + j * 0.2f, 0.25f - fabsf(j - 2.0f) * 0.04f, fabsf(j - 2.0f) * 0.08f, 0.3f, 0.45f - fabsf(j - 2.0f) * 0.08f, 0.4f, 0xE8A040); break;
        case 3: T(-0.2f, 0.1f, 0, 0.6f, 0.4f, 0.6f, 0x9A5A20); T(0.2f, 0.1f, 0, 0.6f, 0.4f, 0.6f, 0x9A5A20); break;
        case 4: C(0, 0.3f, 0, 0.7f, 0.6f, 0.7f, 0xF0F0F0); S(0, 0.7f, 0, 1, 0.55f, 1, 0xC88A50); break;
        case 5: for (int j = 0; j < 3; j++) T(0, 0.15f, 0, 1 - j * 0.3f, 1.3f, 1 - j * 0.3f, 0xE8B070); C(0, 0.32f, 0, 0.9f, 0.02f, 0.9f, WHITE); break;
        case 6: S(0, 0.2f, 0, 1, 0.3f, 0.35f, 0xF0C080); S(0, 0.27f, 0, 1.1f, 0.18f, 0.18f, 0xC04030); B(0, 0.37f, 0, 0.8f, 0.03f, 0.04f, 0xFFE04A); break;
        case 7: C(0, 0.12f, 0, 1, 0.24f, 1, 0xE8B070); C(0, 0.28f, 0, 1.05f, 0.12f, 1.05f, 0x6A3A20); C(0, 0.36f, 0, 1.1f, 0.04f, 1.1f, LEAF); C(0, 0.4f, 0, 1.02f, 0.05f, 1.02f, 0xFFD040); S(0, 0.52f, 0, 1, 0.35f, 1, 0xE8B070); eyes(0.62f, 0.4f, 0.15f, 0.12f); break;
        case 8: B(0, 0.3f, 0, 1, 0.05f, 0.5f, 0xFFD070, 90, 0, 0); S(0, 0.4f, 0, 0.9f, 0.3f, 0.3f, 0x8A5030); S(0, 0.5f, 0, 0.8f, 0.15f, 0.3f, LEAF); break;
        case 9: S(0, 0.25f, 0, 1, 0.5f, 0.5f, 0xF4E0B0); break;
        case 10: S(0, 0.3f, 0, 1, 0.6f, 1, 0xFFF8F0); K(0, 0.7f, 0, 0.3f, 0.3f, 0.3f, 0xFFF8F0); eyes(0.35f, 0.45f, 0.14f, 0.12f); break;
        case 11: C(0, 0.15f, 0, 0.3f, 1, 0.3f, 0xE8A040, 0, 0, 90); break;
        case 12: B(0, 0.08f, 0, 1, 0.16f, 1, 0xE8B050); for (int j = 0; j < 9; j++) B((j % 3 - 1) * 0.3f, 0.17f, (j / 3 - 1) * 0.3f, 0.2f, 0.04f, 0.2f, 0xC88A30); S(0, 0.2f, 0, 0.2f, 0.06f, 0.2f, 0xFFF4D0); break;
        case 13: for (int j = 0; j < 5; j++) C(0, 0.08f + j * 0.12f, 0, 1, 0.1f, 1, 0xE8B050); B(0, 0.7f, 0, 0.2f, 0.06f, 0.2f, 0xFFF4D0); S(0.1f, 0.62f, 0.2f, 0.4f, 0.05f, 0.3f, 0xB0701A); break;
        case 14: B(0, 0.3f, 0, 0.6f, 0.6f, 0.35f, 0xFF3A3A); for (int j = 0; j < 7; j++) B(-0.22f + j * 0.07f, 0.65f + (j & 1) * 0.08f, 0, 0.06f, 0.4f, 0.06f, 0xFFD050); eyes(0.32f, 0.18f, 0.1f, 0.09f); break;
        case 15: C(0, 0.04f, 0, 1, 0.08f, 0.85f, WHITE); S(0.05f, 0.1f, 0, 0.4f, 0.2f, 0.4f, 0xFFC020); eyes(0.13f, 0.18f, 0.08f, 0.08f); break;
        case 16: S(0.15f, 0.3f, 0, 0.7f, 0.55f, 0.55f, 0xC87A30); C(-0.35f, 0.2f, 0, 0.12f, 0.5f, 0.12f, 0xFFF4E8, 0, 0, 70); break;
        case 17: S(0, 0.15f, 0, 1, 0.3f, 0.3f, 0xB0503A); break;
        case 18: S(0, 0.1f, 0, 1, 0.2f, 0.7f, 0x9A3A2A); for (int j = 0; j < 3; j++) B(-0.2f + j * 0.2f, 0.2f, 0, 0.04f, 0.02f, 0.6f, 0x5A2010, 0, 30, 0); break;
        default: B(0, 0.1f, 0, 1, 0.2f, 0.3f, 0xE8A040); break;
        }
    }); }
    // candy
    for (int i = 0; i < 12; i++) { std::string n = std::string(CN[i]) + " gumball"; u32 c = CV[i]; def(NM(n), 0.02f, 0, S_PLINK, [=] { S(0, 0.5f, 0, 1, 1, 1, c); S(-0.2f, 0.7f, 0.25f, 0.25f, 0.2f, 0.1f, WHITE); }); }
    for (int i = 0; i < 12; i++) { std::string n = std::string(CN[i]) + " wrapped candy"; u32 c = CV[i]; def(NM(n), 0.025f, 0, S_CRINKLE, [=] { S(0, 0.5f, 0, 1, 1, 1, c); K(-0.8f, 0.5f, 0, 0.7f, 0.6f, 0.7f, c, 0, 0, -90); K(0.8f, 0.5f, 0, 0.7f, 0.6f, 0.7f, c, 0, 0, 90); B(0, 0.5f, 0, 0.2f, 1.02f, 1.02f, WHITE); }); }
    for (int i = 0; i < 12; i++) { std::string n = std::string(CN[i]) + " gummy bear"; u32 c = CV[i]; def(NM(n), 0.02f, 0, S_SQUISH, [=] { S(0, 0.35f, 0, 0.8f, 0.7f, 0.6f, c); S(0, 0.85f, 0, 0.6f, 0.5f, 0.5f, c); S(-0.22f, 1.05f, 0, 0.2f, 0.2f, 0.15f, c); S(0.22f, 1.05f, 0, 0.2f, 0.2f, 0.15f, c); for (int s = -1; s <= 1; s += 2) { S(s * 0.35f, 0.5f, 0.1f, 0.25f, 0.2f, 0.2f, c); S(s * 0.2f, 0.08f, 0.1f, 0.25f, 0.2f, 0.25f, c); } eyes(0.9f, 0.22f, 0.1f, 0.09f); }); }
}

// ------------------------------------------------------------------ the petri dish: tiny wigglers
static void microbe(u32 seed, u32 c1, u32 c2, int plan) {
    HR h(seed);
    int nEyes = 1 + h.i(3);
    switch (plan) {
    case 0: S(0, 0.5f, 0, 1, 1, 1, c1); break;
    case 1: S(0, 0.3f, 0, 1.2f, 0.55f, 0.55f, c1); break;
    case 2: for (int i = 0; i < 9; i++) S(-0.6f + i * 0.15f, 0.25f + sinf(i * 1.1f) * 0.12f, cosf(i * 1.1f) * 0.12f, 0.24f, 0.24f, 0.24f, i & 1 ? c1 : shade(c1, 0.9f)); break;
    case 3: S(0, 0.5f, 0, 0.7f, 0.7f, 0.7f, c1); for (int i = 0; i < 7; i++) { float a = i * 0.9f; K(cosf(a) * 0.45f, 0.5f + sinf(a * 2) * 0.2f, sinf(a) * 0.45f, 0.18f, 0.35f, 0.18f, c2, sinf(a) * 90, 0, -cosf(a) * 90); } break;
    case 4: for (int i = 0; i < 5; i++) S(cosf(i * 1.25f) * 0.3f * (i > 0), 0.45f + (i == 0) * 0.15f, sinf(i * 1.25f) * 0.3f * (i > 0), 0.55f, 0.55f, 0.55f, i & 1 ? c1 : c2); break;
    case 5: S(0, 0.3f, 0, 1, 0.5f, 0.9f, c1); S(0.25f, 0.42f, 0.1f, 0.3f, 0.2f, 0.3f, c2); for (int i = 0; i < 4; i++) S(cosf(i * 1.57f) * 0.55f, 0.25f, sinf(i * 1.57f) * 0.45f, 0.35f, 0.3f, 0.3f, c1); break;
    default: C(0, 0.4f, 0, 0.5f, 0.8f, 0.5f, c1); S(0, 0.85f, 0, 0.5f, 0.3f, 0.5f, c1); S(0, 0.0f, 0, 0.5f, 0.3f, 0.5f, c1); break;
    }
    int cil = h.i(3);
    if (cil == 1) for (int i = 0; i < 12; i++) { float a = i * 0.524f; C(cosf(a) * 0.52f, 0.5f, sinf(a) * 0.52f, 0.03f, 0.22f, 0.03f, c2, sinf(a) * 90, 0, -cosf(a) * 90); }
    if (cil == 2) for (int i = 0; i < 6; i++) S(-0.6f - i * 0.12f, 0.35f + sinf(i * 1.3f) * 0.1f, 0, 0.1f, 0.1f, 0.1f, c2);
    if (h.p(0.5f)) for (int i = 0; i < 4; i++) S(h.r(-0.3f, 0.3f), h.r(0.4f, 0.7f), h.r(-0.3f, 0.3f), 0.15f, 0.15f, 0.15f, shade(c1, 0.75f));
    float ey = plan == 1 || plan == 5 ? 0.45f : 0.65f, ez = plan == 1 || plan == 5 ? 0.25f : 0.42f;
    if (nEyes == 1) eye(0, ey, ez, 0.25f); else if (nEyes == 2) eyes(ey, ez, 0.13f, 0.17f); else { eyes(ey, ez, 0.17f, 0.14f); eye(0, ey + 0.18f, ez - 0.05f, 0.12f); }
}
static void genMicro() {
    with(TH_MICRO, T_CRITTER);
    static const char* PRE[] = { "Wiggl", "Squigg", "Blorp", "Fizz", "Gloop", "Zoop", "Snarg", "Wobbl", "Plink", "Doodl", "Squish", "Bloob", "Frizz", "Mumbl", "Tickl", "Grumbl",
        "Sniffl", "Jiggl", "Bonk", "Spudd", "Quibbl", "Noodl", "Puddl", "Zigg", "Fuzz", "Burbl", "Gigl", "Hiccup", "Sneez", "Wumb" };
    static const char* SUF[] = { "ococcus", "obacter", "onella", "omonas", "ospora", "oplasm", "ozoa", "ovirus", "obug", "ozilla" };
    for (int a = 0; a < 30; a++) for (int b = 0; b < 10; b++) {
        std::string n = std::string(PRE[a]) + SUF[b]; for (char& ch : n) if (ch >= 'A' && ch <= 'Z') ch = ch - 'A' + 'a';
        HR h = hr(n); u32 c1 = mixc(pal(h), WHITE, 0.25f), c2 = pal(h); int plan = h.i(7); float sz = expf(h.r(logf(0.00003f), logf(0.0025f)));
        int fl = h.p(0.4f) ? F_WALK : (h.p(0.3f) ? F_BOB : 0); u32 seed = strHash(n.c_str());
        def(NM(n), sz, fl, h.p(0.5f) ? S_SQUISH : S_BOOP, [=] { microbe(seed, c1, c2, plan); });
    }
    with(TH_MICRO, T_NATURE);
    for (int i = 0; i < 6; i++) { u32 c = CV[(i * 5) % 12]; def(NM(std::string(CN[(i * 5) % 12]) + " water bear"), 0.0008f, F_WALK, S_SQUISH, [=] { S(0, 0.35f, 0, 1, 0.55f, 0.5f, mixc(c, WHITE, 0.4f)); for (int k = 0; k < 4; k++) for (int s = -1; s <= 1; s += 2) C(-0.3f + k * 0.2f, 0.1f, s * 0.2f, 0.1f, 0.2f, 0.1f, mixc(c, WHITE, 0.4f)); S(0.5f, 0.4f, 0, 0.15f, 0.15f, 0.15f, 0xFF9BC0); eye(0.4f, 0.55f, 0.08f, 0.1f); eye(0.4f, 0.55f, -0.08f, 0.1f); }); }
    static const char* POL[] = { "dandelion pollen", "sunflower pollen", "pine pollen", "lily pollen", "daisy pollen", "rose pollen" };
    for (int i = 0; i < 6; i++) { HR h = hr(POL[i]); u32 c = mixc(0xFFE14D, pal(h), 0.3f); def(POL[i], 0.00006f, F_BOB, S_POP, [=] { S(0, 0.5f, 0, 1, 1, 1, c); for (int k = 0; k < 14; k++) { float a = k * 2.4f, y = 0.5f + cosf(k * 0.9f) * 0.45f; float rr = sqrtf(tmax(0.0f, 0.25f - (y - 0.5f) * (y - 0.5f))) + 0.02f; K(cosf(a) * rr, y, sinf(a) * rr, 0.12f, 0.2f, 0.12f, shade(c, 0.9f), sinf(a) * 90, 0, -cosf(a) * 90); } eyes(0.55f, 0.48f, 0.12f, 0.14f); }); }
    static const char* MISC[] = { "salt crystal", "sugar crystal", "bread crumb", "dust bunny", "hair strand", "cotton fiber", "glitter speck", "water droplet", "yeast bud", "diatom", "amoeba", "paramecium", "spore", "rotifer", "dust mite", "flea" };
    for (int i = 0; i < 16; i++) { int k = i; HR h = hr(MISC[i]); u32 c = pal(h); float sz = k < 8 ? 0.0004f + k * 0.0002f : 0.0001f + (k - 8) * 0.00015f; if (k == 4) sz = 0.004f; if (k == 15) sz = 0.002f;
        def(MISC[i], sz, (k >= 13) ? F_WALK : 0, S_POP, [=] {
            switch (k) {
            case 0: B(0, 0.5f, 0, 1, 1, 1, 0xF4F8FF); break;
            case 1: B(0, 0.5f, 0, 1, 1, 1, 0xFFFFFF, 15, 20, 0); break;
            case 2: S(0, 0.4f, 0, 1, 0.8f, 0.9f, 0xE8B070); S(0.2f, 0.6f, 0.2f, 0.4f, 0.4f, 0.4f, 0xD89A50); break;
            case 3: for (int j = 0; j < 7; j++) S(cosf(j) * 0.3f, 0.5f + sinf(j * 2.0f) * 0.2f, sinf(j) * 0.3f, 0.5f, 0.5f, 0.5f, 0xC8C0D0); eyes(0.6f, 0.45f, 0.12f, 0.15f); break;
            case 4: for (int j = 0; j < 10; j++) C(-0.45f + j * 0.1f, 0.05f + sinf(j * 0.8f) * 0.03f, cosf(j * 0.6f) * 0.05f, 0.02f, 0.11f, 0.02f, 0x6A4020, 0, 0, 90); break;
            case 5: for (int j = 0; j < 8; j++) C(-0.4f + j * 0.11f, 0.05f, sinf(j * 0.9f) * 0.08f, 0.04f, 0.12f, 0.04f, WHITE, 0, j * 20.0f, 90); break;
            case 6: C(0, 0.05f, 0, 1, 0.1f, 1, c, 0, 30, 0); break;
            case 7: S(0, 0.45f, 0, 1, 0.9f, 1, 0xBDEBFF); S(-0.2f, 0.65f, 0.25f, 0.25f, 0.2f, 0.1f, WHITE); eyes(0.5f, 0.45f, 0.15f, 0.16f); break;
            case 8: S(0, 0.4f, 0, 0.8f, 0.8f, 0.8f, 0xF4E8C8); S(0.45f, 0.5f, 0, 0.4f, 0.4f, 0.4f, 0xF4E8C8); eyes(0.5f, 0.35f, 0.1f, 0.12f); break;
            case 9: C(0, 0.1f, 0, 1, 0.2f, 1, 0x9AF0D8); for (int j = 0; j < 8; j++) B(0, 0.21f, 0, 0.95f, 0.02f, 0.04f, 0x5AC0A8, 0, j * 22.5f, 0); break;
            case 10: for (int j = 0; j < 6; j++) S(cosf(j * 1.05f) * 0.3f, 0.3f, sinf(j * 1.05f) * 0.3f, 0.5f, 0.45f, 0.5f, 0xC0E8C8); S(0, 0.4f, 0, 0.6f, 0.6f, 0.6f, 0xC0E8C8); S(0.1f, 0.5f, 0, 0.25f, 0.25f, 0.25f, 0x7AC09A); eyes(0.62f, 0.3f, 0.12f, 0.14f); break;
            case 11: S(0, 0.3f, 0, 1.2f, 0.5f, 0.5f, 0xB0E0FF); for (int j = 0; j < 14; j++) C(-0.55f + j * 0.085f, 0.3f, 0.26f, 0.02f, 0.15f, 0.02f, 0x7AB0E0, 90); eyes(0.45f, 0.25f, 0.1f, 0.1f); break;
            case 12: S(0, 0.5f, 0, 1, 1, 1, 0x9A8A60); for (int j = 0; j < 6; j++) S(cosf(j) * 0.35f, 0.5f + sinf(j * 2) * 0.35f, sinf(j) * 0.35f, 0.25f, 0.25f, 0.25f, 0x7A6A40); break;
            case 13: C(0, 0.4f, 0, 0.4f, 0.8f, 0.4f, 0xF0D8FF); for (int s = -1; s <= 1; s += 2) T(s * 0.15f, 0.85f, 0, 0.3f, 0.3f, 0.3f, 0xD0B8F0); eyes(0.6f, 0.18f, 0.08f, 0.1f); break;
            case 14: S(0, 0.35f, 0, 1, 0.6f, 0.8f, 0xF0E0C0); for (int j = 0; j < 4; j++) for (int s = -1; s <= 1; s += 2) C(-0.3f + j * 0.2f, 0.15f, s * 0.4f, 0.06f, 0.4f, 0.06f, 0xD8C8A0, s * 40.0f); eye(0.5f, 0.45f, 0.1f, 0.12f); break;
            default: S(0, 0.4f, 0, 1, 0.7f, 0.5f, 0x8A5030); C(-0.2f, 0.25f, 0.2f, 0.06f, 0.6f, 0.06f, 0x6A4020, 0, 0, 30); C(-0.2f, 0.25f, -0.2f, 0.06f, 0.6f, 0.06f, 0x6A4020, 0, 0, 30); eye(0.45f, 0.5f, 0.1f, 0.1f); break;
            }
        }); }
}

// ------------------------------------------------------------------ the mayor's desk: office supplies
static void genOffice() {
    with(TH_DESK, T_STUFF);
    for (int i = 0; i < 12; i++) { u32 c = CV[i]; std::string cn = CN[i];
        def(NM(cn + " pen"), 0.14f, 0, S_PLINK, [=] { C(0, 0.05f, 0, 0.08f, 0.85f, 0.08f, WHITE, 0, 0, 90); C(0.35f, 0.05f, 0, 0.09f, 0.2f, 0.09f, c, 0, 0, 90); K(-0.47f, 0.05f, 0, 0.06f, 0.08f, 0.06f, c, 0, 0, 90); B(0.3f, 0.1f, 0, 0.25f, 0.02f, 0.02f, c); });
        def(NM(cn + " highlighter"), 0.12f, 0, S_PLINK, [=] { C(0, 0.07f, 0, 0.14f, 0.7f, 0.14f, c, 0, 0, 90); C(0.4f, 0.07f, 0, 0.15f, 0.25f, 0.15f, shade(c, 0.85f), 0, 0, 90); });
        def(NM(cn + " sticky notes"), 0.076f, 0, S_CRINKLE, [=] { B(0, 0.1f, 0, 1, 0.2f, 1, mixc(c, WHITE, 0.35f)); B(0.1f, 0.22f, 0.1f, 0.95f, 0.02f, 0.95f, mixc(c, WHITE, 0.5f), 0, 8, 0); eyes(0.12f, 0.52f, 0.15f, 0.12f); });
        def(NM(cn + " paperclip"), 0.03f, 0, S_PLINK, [=] { T(0, 0.03f, 0, 1, 0.3f, 0.4f, c); T(0.1f, 0.03f, 0, 0.7f, 0.3f, 0.25f, c); });
        def(NM(cn + " push pin"), 0.02f, 0, S_PLINK, [=] { C(0, 0.85f, 0, 0.6f, 0.3f, 0.6f, c); C(0, 0.6f, 0, 0.35f, 0.3f, 0.35f, c); K(0, 0.2f, 0, 0.08f, 0.5f, 0.08f, GREY, 180); });
        def(NM(cn + " folder"), 0.3f, 0, S_CRINKLE, [=] { B(0, 0.03f, 0, 1, 0.05f, 0.75f, c); B(-0.3f, 0.03f, -0.4f, 0.3f, 0.05f, 0.08f, c); B(0, 0.06f, 0.02f, 0.95f, 0.02f, 0.7f, WHITE); });
        def(NM(cn + " rubber band"), 0.05f, 0, S_BOING, [=] { T(0, 0.02f, 0, 1, 0.12f, 0.7f, c); });
        def(NM(cn + " binder clip"), 0.04f, 0, S_CLANG, [=] { K(0, 0.3f, 0, 1, 0.6f, 0.5f, c, 0, 0, 0); T(0, 0.75f, 0.2f, 0.4f, 0.3f, 0.4f, GREY); T(0, 0.75f, -0.2f, 0.4f, 0.3f, 0.4f, GREY); });
        def(NM(cn + " stapler"), 0.18f, 0, S_CLANG, [=] { B(0, 0.08f, 0, 1, 0.16f, 0.3f, INK); B(0.03f, 0.25f, 0, 0.95f, 0.18f, 0.28f, c); S(0.45f, 0.25f, 0, 0.15f, 0.18f, 0.28f, c); eyes(0.32f, 0.15f, 0.08f, 0.08f); });
        def(NM(cn + " mouse"), 0.11f, 0, S_BEEP, [=] { S(0, 0.2f, 0, 1, 0.4f, 0.65f, c); B(0.25f, 0.37f, 0, 0.3f, 0.02f, 0.02f, INK); C(0.7f, 0.05f, 0, 0.03f, 0.5f, 0.03f, INK, 0, 0, 90); eyes(0.3f, 0.2f, 0.08f, 0.08f); });
    }
    static const char* SLO[] = { "WORLD'S BEST DUCK", "VOTE DUCK", "I HATE MONDAYS", "HONK IF TIRED", "BOSS", "QUACK", "COFFEE TIME", "#1 INTERN", "NO TALKING", "OOPS", "MAYOR OF FUN",
        "TOO EARLY", "BIG ROLLER", "SPLASH", "WAKE ME UP", "MOOD: SOUP", "STICKY", "HELLO", "ROLL ON", "GOOSE STINKS" };
    for (int i = 0; i < 20; i++) { HR h = hr(SLO[i]); u32 c = pal(h), b = pal(h); def(NM(std::string("\"") + SLO[i] + "\" mug"), 0.1f, 0, S_PLINK, [=] { C(0, 0.5f, 0, 0.8f, 1, 0.8f, c); C(0, 0.98f, 0, 0.7f, 0.04f, 0.7f, 0x6A3A20); T(0.45f, 0.5f, 0, 0.55f, 0.6f, 0.55f, c, 90); C(0, 0.5f, 0, 0.82f, 0.3f, 0.82f, b); eyes(0.72f, 0.41f, 0.12f, 0.1f); }); }
    static const char* STM[] = { "APPROVED", "DENIED", "QUACK", "URGENT", "TOP SECRET", "VOTE DUCK", "PAID", "OOPS", "FRAGILE", "YUMMY", "LOST", "FOUND" };
    for (int i = 0; i < 12; i++) { HR h = hr(STM[i]); u32 c = pal(h); def(NM(std::string(STM[i]) + " stamp"), 0.08f, 0, S_THUD, [=] { B(0, 0.1f, 0, 1, 0.2f, 0.6f, c); C(0, 0.35f, 0, 0.3f, 0.3f, 0.3f, WOOD); S(0, 0.65f, 0, 0.55f, 0.45f, 0.55f, WOOD); eyes(0.62f, 0.25f, 0.1f, 0.1f); }); }
    struct OI { const char* n; float sz; int k; };
    static const OI O[] = { {"tape dispenser",0.15f,0},{"scissors",0.18f,1},{"ruler",0.3f,2},{"calculator",0.15f,3},{"desk lamp",0.45f,4},{"desk phone",0.2f,5},{"keyboard",0.45f,6},{"computer monitor",0.5f,7},
        {"desk plant",0.25f,8},{"trophy",0.25f,9},{"nameplate",0.2f,10},{"globe",0.35f,11},{"snow globe",0.1f,12},{"paper ball",0.06f,13},{"envelope",0.22f,14},{"usb stick",0.05f,15},
        {"coffee cup",0.15f,16},{"hole punch",0.15f,17},{"pencil sharpener",0.06f,18},{"office chair",1.0f,19},{"office desk",1.5f,20},{"filing cabinet",1.3f,21},{"water cooler",1.2f,22},{"printer",0.5f,23},
        {"desk fan",0.35f,24},{"in tray",0.3f,25},{"sticky tape roll",0.05f,26},{"glue stick",0.09f,27},{"thumb drive",0.04f,28},{"clipboard",0.32f,29},{"stack of papers",0.3f,30},{"cactus pen holder",0.12f,31} };
    for (const OI& o : O) { int k = o.k; HR h = hr(o.n); u32 c = pal(h), c2 = pal(h);
        def(o.n, o.sz, 0, o.sz > 0.4f ? S_THUD : S_CLANG, [=] {
            switch (k) {
            case 0: B(0, 0.25f, 0, 1, 0.5f, 0.4f, c); C(0.1f, 0.5f, 0, 0.5f, 0.3f, 0.5f, 0xE0F0FF, 90); eyes(0.3f, 0.2f, 0.12f, 0.1f); break;
            case 1: T(-0.35f, 0.04f, 0.12f, 0.35f, 0.3f, 0.35f, c); T(-0.35f, 0.04f, -0.12f, 0.35f, 0.3f, 0.35f, c); B(0.25f, 0.04f, 0.04f, 0.6f, 0.04f, 0.08f, GREY, 0, 10, 0); B(0.25f, 0.06f, -0.04f, 0.6f, 0.04f, 0.08f, GREY, 0, -10, 0); break;
            case 2: B(0, 0.02f, 0, 1, 0.04f, 0.12f, 0xF0E0A0); for (int j = 0; j < 12; j++) B(-0.45f + j * 0.08f, 0.045f, -0.04f, 0.01f, 0.01f, 0.04f, INK); break;
            case 3: B(0, 0.08f, 0, 0.7f, 0.16f, 1, INK); B(0, 0.17f, -0.3f, 0.55f, 0.02f, 0.25f, 0xB0E0A0); for (int j = 0; j < 12; j++) B(-0.2f + (j % 3) * 0.2f, 0.17f, -0.05f + (j / 3) * 0.12f, 0.12f, 0.03f, 0.08f, PALETTE[j % NPAL]); break;
            case 4: C(0, 0.04f, 0, 0.5f, 0.08f, 0.5f, c); C(0, 0.4f, 0, 0.05f, 0.7f, 0.05f, GREY, 0, 0, 15); K(0.15f, 0.85f, 0, 0.45f, 0.35f, 0.45f, c, 0, 0, -30); S(0.2f, 0.75f, 0, 0.15f, 0.15f, 0.15f, 0xFFF4A0); eyes(0.92f, 0.15f, 0.08f, 0.08f); break;
            case 5: B(0, 0.15f, 0, 1, 0.3f, 0.7f, c); C(0, 0.38f, 0, 0.2f, 0.9f, 0.2f, c, 0, 0, 90); for (int j = 0; j < 9; j++) B(-0.2f + (j % 3) * 0.2f, 0.31f, 0.05f + (j / 3) * 0.08f, 0.1f, 0.02f, 0.05f, WHITE); break;
            case 6: B(0, 0.03f, 0, 1, 0.06f, 0.35f, 0xE8E8F0); for (int j = 0; j < 40; j++) B(-0.45f + (j % 13) * 0.075f, 0.07f, -0.12f + (j / 13) * 0.08f, 0.06f, 0.03f, 0.06f, j == 20 ? 0xFF4A4A : WHITE); break;
            case 7: B(0, 0.55f, 0, 1, 0.65f, 0.08f, INK); B(0, 0.55f, 0.045f, 0.9f, 0.55f, 0.01f, 0x5AC8FF); C(0, 0.15f, 0, 0.1f, 0.3f, 0.1f, INK); B(0, 0.02f, 0, 0.4f, 0.04f, 0.25f, INK); eye(-0.15f, 0.6f, 0.06f, 0.12f); eye(0.15f, 0.6f, 0.06f, 0.13f); break;
            case 8: C(0, 0.15f, 0, 0.45f, 0.3f, 0.45f, c); for (int j = 0; j < 7; j++) S(cosf(j * 0.9f) * 0.15f, 0.5f + (j % 3) * 0.12f, sinf(j * 0.9f) * 0.15f, 0.25f, 0.4f, 0.12f, LEAF, 0, j * 51.0f, 20); eyes(0.15f, 0.23f, 0.08f, 0.07f); break;
            case 9: C(0, 0.06f, 0, 0.6f, 0.12f, 0.6f, WOOD); C(0, 0.25f, 0, 0.12f, 0.3f, 0.12f, GOLD); K(0, 0.6f, 0, 0.55f, 0.45f, 0.55f, GOLD, 180); T(0.3f, 0.65f, 0, 0.25f, 0.4f, 0.25f, GOLD, 90); T(-0.3f, 0.65f, 0, 0.25f, 0.4f, 0.25f, GOLD, 90); break;
            case 10: B(0, 0.15f, 0, 1, 0.3f, 0.2f, WOOD, -20); B(0, 0.16f, 0.06f, 0.85f, 0.15f, 0.02f, GOLD, -20); break;
            case 11: C(0, 0.03f, 0, 0.4f, 0.06f, 0.4f, WOOD); C(0, 0.2f, 0, 0.05f, 0.3f, 0.05f, GOLD); S(0, 0.6f, 0, 0.75f, 0.75f, 0.75f, 0x5AA8FF); S(0.15f, 0.7f, 0.25f, 0.35f, 0.25f, 0.2f, LEAF); S(-0.2f, 0.45f, 0.2f, 0.25f, 0.2f, 0.2f, LEAF); T(0, 0.6f, 0, 0.9f, 0.2f, 0.9f, GOLD, 90, 30, 0); break;
            case 12: C(0, 0.12f, 0, 0.8f, 0.24f, 0.8f, c); S(0, 0.6f, 0, 0.8f, 0.8f, 0.8f, 0xE0F4FF); S(0, 0.5f, 0, 0.3f, 0.3f, 0.3f, WHITE); S(0, 0.7f, 0, 0.2f, 0.2f, 0.2f, WHITE); break;
            case 13: for (int j = 0; j < 8; j++) S(cosf(j * 0.8f) * 0.15f, 0.5f + sinf(j * 1.6f) * 0.15f, sinf(j * 0.8f) * 0.15f, 0.6f, 0.55f, 0.6f, 0xF4F4F8, j * 30.0f, j * 20.0f, 0); eyes(0.6f, 0.38f, 0.12f, 0.12f); break;
            case 14: B(0, 0.01f, 0, 1, 0.02f, 0.6f, 0xFFF4E0); B(0, 0.02f, -0.15f, 1, 0.02f, 0.45f, 0xF0E4D0, 0, 0, 0); B(0.35f, 0.025f, 0.15f, 0.15f, 0.01f, 0.15f, 0xFF4A4A); break;
            case 15: case 28: B(0, 0.1f, 0, 1, 0.2f, 0.35f, c); B(0.55f, 0.1f, 0, 0.25f, 0.12f, 0.25f, GREY); break;
            case 16: C(0, 0.4f, 0, 0.6f, 0.8f, 0.6f, WHITE); C(0, 0.85f, 0, 0.66f, 0.1f, 0.66f, c); C(0, 0.4f, 0, 0.62f, 0.25f, 0.62f, 0xB07848); eyes(0.62f, 0.31f, 0.1f, 0.09f); break;
            case 17: B(0, 0.15f, 0, 1, 0.3f, 0.6f, c); B(0.1f, 0.4f, 0, 0.7f, 0.1f, 0.5f, GREY, 0, 0, 10); break;
            case 18: B(0, 0.4f, 0, 1, 0.8f, 0.7f, c); C(0.5f, 0.5f, 0, 0.3f, 0.1f, 0.3f, INK, 0, 0, 90); eyes(0.62f, 0.36f, 0.15f, 0.14f); break;
            case 19: C(0, 0.05f, 0, 0.7f, 0.06f, 0.7f, INK); C(0, 0.25f, 0, 0.08f, 0.4f, 0.08f, GREY); B(0, 0.5f, 0, 0.55f, 0.12f, 0.55f, c); B(0, 0.85f, -0.25f, 0.5f, 0.6f, 0.1f, c); for (int j = 0; j < 5; j++) S(cosf(j * 1.257f) * 0.35f, 0.04f, sinf(j * 1.257f) * 0.35f, 0.08f, 0.08f, 0.08f, INK); eyes(0.95f, -0.19f, 0.1f, 0.08f); break;
            case 20: B(0, 0.73f, 0, 1.5f, 0.06f, 0.75f, WOOD); for (int j = 0; j < 4; j++) B((j & 1) ? 0.7f : -0.7f, 0.36f, (j & 2) ? 0.33f : -0.33f, 0.06f, 0.72f, 0.06f, shade(WOOD, 0.8f)); B(0.5f, 0.45f, 0, 0.45f, 0.5f, 0.7f, shade(WOOD, 0.9f)); break;
            case 21: B(0, 0.65f, 0, 0.5f, 1.3f, 0.6f, GREY); for (int j = 0; j < 4; j++) { B(0, 0.18f + j * 0.31f, 0.305f, 0.44f, 0.27f, 0.01f, shade(GREY, 1.1f)); B(0, 0.25f + j * 0.31f, 0.315f, 0.15f, 0.03f, 0.02f, INK); } eyes(1.0f, 0.32f, 0.1f, 0.08f); break;
            case 22: B(0, 0.45f, 0, 0.35f, 0.9f, 0.35f, WHITE); C(0, 1.05f, 0, 0.32f, 0.35f, 0.32f, 0x9AD8FF); B(0, 0.6f, 0.18f, 0.06f, 0.05f, 0.05f, 0x5A8BFF); eyes(0.75f, 0.18f, 0.08f, 0.06f); break;
            case 23: B(0, 0.2f, 0, 1, 0.4f, 0.8f, 0xE8E8F0); B(0, 0.42f, -0.25f, 0.8f, 0.05f, 0.3f, WHITE, -20); B(0, 0.2f, 0.42f, 0.7f, 0.04f, 0.2f, WHITE); eyes(0.3f, 0.41f, 0.2f, 0.1f); break;
            case 24: C(0, 0.04f, 0, 0.5f, 0.08f, 0.5f, c); C(0, 0.3f, 0, 0.06f, 0.5f, 0.06f, c); T(0, 0.75f, 0, 0.8f, 0.2f, 0.8f, GREY, 90); for (int j = 0; j < 3; j++) B(0, 0.75f, 0.02f, 0.15f, 0.35f, 0.02f, c2, 0, 0, j * 120.0f); break;
            case 25: B(0, 0.05f, 0, 1, 0.04f, 0.75f, c); B(0, 0.12f, 0.36f, 1, 0.2f, 0.03f, c); B(0, 0.12f, -0.36f, 1, 0.2f, 0.03f, c); B(0, 0.12f, 0, 0.9f, 0.1f, 0.65f, WHITE); break;
            case 26: T(0, 0.2f, 0, 1, 1.3f, 1, 0xF0E8C0); break;
            case 27: C(0, 0.45f, 0, 0.3f, 0.9f, 0.3f, c); C(0, 0.92f, 0, 0.32f, 0.12f, 0.32f, WHITE); break;
            case 29: B(0, 0.01f, 0, 0.75f, 0.02f, 1, WOOD); B(0, 0.02f, 0.05f, 0.65f, 0.02f, 0.85f, WHITE); B(0, 0.04f, -0.45f, 0.3f, 0.04f, 0.1f, GREY); break;
            case 30: for (int j = 0; j < 8; j++) B(0, 0.02f + j * 0.04f, 0, 0.75f, 0.03f, 1, j & 1 ? WHITE : 0xF8F4E8, 0, j * 4.0f, 0); break;
            default: C(0, 0.25f, 0, 0.6f, 0.5f, 0.6f, c); S(0, 0.7f, 0, 0.4f, 0.6f, 0.4f, LEAF); for (int j = 0; j < 4; j++) C(-0.1f + j * 0.07f, 0.8f, 0, 0.04f, 0.5f, 0.04f, PALETTE[j]); break;
            }
        }); }
}

// ------------------------------------------------------------------ kitchen
static void genKitchen() {
    with(TH_KITCHEN, T_STUFF);
    static const char* MAT[] = { "shiny", "wooden", "pink", "teal" }; static const u32 MC[] = { 0xD0D4E0, WOOD, 0xFF8AC0, 0x3DD6C9 };
    static const char* UT[] = { "spoon", "fork", "butter knife", "whisk", "ladle", "spatula", "tongs", "peeler", "rolling pin", "pizza cutter", "cheese grater", "potato masher" };
    for (int m = 0; m < 4; m++) for (int u = 0; u < 12; u++) { u32 c = MC[m]; int k = u; def(NM(std::string(MAT[m]) + " " + UT[u]), 0.22f + (u == 8) * 0.15f, 0, m == 1 ? S_THUD : S_CLANG, [=] {
        switch (k) {
        case 0: C(-0.15f, 0.03f, 0, 0.08f, 0.7f, 0.04f, c, 0, 0, 90); S(0.33f, 0.05f, 0, 0.35f, 0.1f, 0.25f, c); break;
        case 1: C(-0.15f, 0.03f, 0, 0.08f, 0.7f, 0.04f, c, 0, 0, 90); for (int j = 0; j < 4; j++) B(0.35f, 0.03f, -0.06f + j * 0.04f, 0.25f, 0.03f, 0.02f, c); break;
        case 2: C(-0.2f, 0.03f, 0, 0.1f, 0.55f, 0.05f, c, 0, 0, 90); B(0.3f, 0.03f, 0, 0.45f, 0.03f, 0.1f, c); break;
        case 3: C(-0.3f, 0.06f, 0, 0.1f, 0.4f, 0.1f, c, 0, 0, 90); for (int j = 0; j < 4; j++) S(0.2f, 0.06f, 0, 0.6f, 0.2f, 0.02f, c, j * 45.0f, 0, 0); break;
        case 4: C(-0.15f, 0.1f, 0, 0.06f, 0.8f, 0.06f, c, 0, 0, 75); S(0.35f, 0.1f, 0, 0.3f, 0.2f, 0.3f, c); break;
        case 5: C(-0.2f, 0.03f, 0, 0.08f, 0.6f, 0.05f, c, 0, 0, 90); B(0.3f, 0.03f, 0, 0.3f, 0.02f, 0.25f, c); break;
        case 6: B(0, 0.04f, 0.04f, 1, 0.04f, 0.06f, c, 0, 3, 0); B(0, 0.04f, -0.04f, 1, 0.04f, 0.06f, c, 0, -3, 0); break;
        case 7: C(-0.2f, 0.03f, 0, 0.1f, 0.5f, 0.06f, c, 0, 0, 90); T(0.25f, 0.03f, 0, 0.3f, 0.3f, 0.2f, c); break;
        case 8: C(0, 0.1f, 0, 0.2f, 0.7f, 0.2f, c, 0, 0, 90); C(0.45f, 0.1f, 0, 0.1f, 0.2f, 0.1f, c, 0, 0, 90); C(-0.45f, 0.1f, 0, 0.1f, 0.2f, 0.1f, c, 0, 0, 90); break;
        case 9: C(-0.2f, 0.04f, 0, 0.1f, 0.5f, 0.08f, c, 0, 0, 90); C(0.25f, 0.15f, 0, 0.35f, 0.04f, 0.35f, GREY, 90); break;
        case 10: B(0, 0.4f, 0, 0.4f, 0.8f, 0.3f, c); for (int j = 0; j < 8; j++) S(0, 0.15f + j * 0.08f, 0.16f, 0.06f, 0.03f, 0.02f, INK); break;
        default: C(0, 0.35f, 0, 0.06f, 0.7f, 0.06f, c); C(0, 0.04f, 0, 0.35f, 0.06f, 0.35f, c); break;
        }
    }); }
    static const char* POT[] = { "saucepan", "frying pan", "stock pot", "kettle", "teapot", "casserole dish", "wok", "colander" };
    for (int p = 0; p < 8; p++) for (int ci = 0; ci < 6; ci++) { int k = p; u32 c = CV[ci * 2]; def(NM(std::string(CN[ci * 2]) + " " + POT[p]), 0.3f, 0, S_CLANG, [=] {
        switch (k) {
        case 0: C(0, 0.25f, 0, 0.6f, 0.5f, 0.6f, c); C(0.6f, 0.4f, 0, 0.08f, 0.6f, 0.08f, INK, 0, 0, 80); break;
        case 1: C(0, 0.06f, 0, 0.7f, 0.12f, 0.7f, c); C(0.65f, 0.1f, 0, 0.08f, 0.6f, 0.08f, INK, 0, 0, 85); break;
        case 2: C(0, 0.4f, 0, 0.8f, 0.8f, 0.8f, c); T(0.45f, 0.7f, 0, 0.2f, 0.3f, 0.2f, INK, 90); T(-0.45f, 0.7f, 0, 0.2f, 0.3f, 0.2f, INK, 90); C(0, 0.82f, 0, 0.82f, 0.04f, 0.82f, shade(c, 0.85f)); break;
        case 3: S(0, 0.4f, 0, 0.8f, 0.75f, 0.8f, c); C(0.45f, 0.5f, 0, 0.1f, 0.4f, 0.1f, c, 0, 0, -50); T(0, 0.85f, 0, 0.4f, 0.4f, 0.4f, INK, 90); eyes(0.45f, 0.36f, 0.12f, 0.1f); break;
        case 4: S(0, 0.35f, 0, 0.8f, 0.65f, 0.8f, c); C(0.45f, 0.4f, 0, 0.08f, 0.4f, 0.08f, c, 0, 0, -55); T(-0.4f, 0.4f, 0, 0.3f, 0.4f, 0.3f, c, 90); S(0, 0.72f, 0, 0.15f, 0.12f, 0.15f, WHITE); eyes(0.45f, 0.36f, 0.12f, 0.1f); break;
        case 5: C(0, 0.15f, 0, 0.9f, 0.3f, 0.6f, c); S(0, 0.32f, 0, 0.85f, 0.15f, 0.55f, c); S(0, 0.4f, 0, 0.12f, 0.08f, 0.12f, INK); break;
        case 6: S(0, 0.2f, 0, 0.9f, 0.4f, 0.9f, c); C(0.6f, 0.3f, 0, 0.08f, 0.5f, 0.08f, WOOD, 0, 0, 75); break;
        default: S(0, 0.3f, 0, 0.8f, 0.6f, 0.8f, c); for (int j = 0; j < 8; j++) S(cosf(j * 0.785f) * 0.38f, 0.35f, sinf(j * 0.785f) * 0.38f, 0.06f, 0.06f, 0.04f, INK); break;
        }
    }); }
    static const char* APP[] = { "toaster", "blender", "microwave", "stand mixer", "coffee maker", "fridge", "oven", "waffle iron", "slow cooker", "rice cooker" };
    for (int a = 0; a < 10; a++) for (int ci = 0; ci < 4; ci++) { int k = a; u32 c = CV[(ci * 3 + a) % 12]; float sz = (a == 5 || a == 6) ? 1.7f : 0.35f;
        def(NM(std::string(CN[(ci * 3 + a) % 12]) + " " + APP[a]), sz, 0, S_CLANG, [=] {
            switch (k) {
            case 0: B(0, 0.35f, 0, 1, 0.7f, 0.6f, c); B(-0.15f, 0.71f, 0, 0.12f, 0.02f, 0.4f, INK); B(0.15f, 0.71f, 0, 0.12f, 0.02f, 0.4f, INK); B(-0.15f, 0.82f, 0, 0.1f, 0.25f, 0.35f, 0xE8B070); break;
            case 1: B(0, 0.12f, 0, 0.5f, 0.25f, 0.5f, c); C(0, 0.55f, 0, 0.42f, 0.7f, 0.42f, 0xC8F0FF); C(0, 0.92f, 0, 0.45f, 0.06f, 0.45f, c); break;
            case 2: B(0, 0.3f, 0, 1, 0.6f, 0.7f, c); B(-0.12f, 0.3f, 0.355f, 0.6f, 0.45f, 0.01f, INK); B(0.38f, 0.3f, 0.355f, 0.15f, 0.45f, 0.01f, GREY); break;
            case 3: B(0, 0.05f, 0, 0.8f, 0.1f, 0.5f, c); B(-0.3f, 0.45f, 0, 0.2f, 0.8f, 0.3f, c); S(0, 0.85f, 0, 0.75f, 0.3f, 0.35f, c); C(0.1f, 0.3f, 0, 0.5f, 0.4f, 0.5f, GREY); break;
            case 4: B(0, 0.45f, -0.1f, 0.6f, 0.9f, 0.4f, c); B(0, 0.85f, 0.1f, 0.6f, 0.15f, 0.5f, c); C(0, 0.25f, 0.15f, 0.35f, 0.35f, 0.35f, 0xC8F0FF); break;
            case 5: B(0, 0.85f, 0, 0.9f, 1.7f, 0.8f, c); B(0, 1.2f, 0.405f, 0.86f, 0.01f, 0.01f, shade(c, 0.7f)); B(0.35f, 1.0f, 0.42f, 0.05f, 0.4f, 0.04f, GREY); eyes(1.4f, 0.42f, 0.15f, 0.12f); break;
            case 6: B(0, 0.5f, 0, 0.9f, 1.0f, 0.75f, c); B(0, 0.45f, 0.38f, 0.7f, 0.5f, 0.01f, INK); for (int j = 0; j < 4; j++) C(-0.3f + j * 0.2f, 0.88f, 0.38f, 0.08f, 0.04f, 0.08f, GREY, 90); break;
            case 7: B(0, 0.08f, 0, 0.8f, 0.15f, 0.8f, c); B(0, 0.25f, -0.1f, 0.8f, 0.15f, 0.8f, c, -30); break;
            case 8: C(0, 0.3f, 0, 1, 0.6f, 0.7f, c); C(0, 0.62f, 0, 0.95f, 0.06f, 0.65f, 0xC8F0FF); S(0, 0.68f, 0, 0.15f, 0.08f, 0.15f, INK); break;
            default: C(0, 0.35f, 0, 0.8f, 0.7f, 0.8f, c); S(0, 0.7f, 0, 0.78f, 0.25f, 0.78f, c); B(0, 0.3f, 0.4f, 0.2f, 0.1f, 0.02f, INK); eyes(0.5f, 0.4f, 0.12f, 0.1f); break;
            }
        }); }
    static const char* SPICE[] = { "paprika", "cinnamon", "oregano", "pepper", "salt", "turmeric", "curry powder", "basil", "chili flakes", "nutmeg", "garlic powder", "cumin", "thyme", "ginger", "sprinkles", "glitter sugar" };
    for (int i = 0; i < 16; i++) { HR h = hr(SPICE[i]); u32 c = pal(h); def(NM(std::string("jar of ") + SPICE[i]), 0.1f, 0, S_PLINK, [=] { C(0, 0.4f, 0, 0.5f, 0.8f, 0.5f, 0xE0F4FF); C(0, 0.3f, 0, 0.48f, 0.55f, 0.48f, c); C(0, 0.88f, 0, 0.52f, 0.16f, 0.52f, INK); C(0, 0.45f, 0, 0.52f, 0.2f, 0.52f, WHITE); }); }
    for (int i = 0; i < 12; i++) { u32 c = CV[i]; std::string cn = CN[i];
        def(NM(cn + " plate"), 0.25f, 0, S_PLINK, [=] { C(0, 0.03f, 0, 1, 0.06f, 1, WHITE); T(0, 0.05f, 0, 1, 0.2f, 1, c); });
        def(NM(cn + " bowl"), 0.16f, 0, S_PLINK, [=] { S(0, 0.45f, 0, 1, 0.9f, 1, c); C(0, 0.05f, 0, 0.5f, 0.1f, 0.5f, c); C(0, 0.88f, 0, 0.85f, 0.03f, 0.85f, WHITE); });
        def(NM(cn + " oven mitt"), 0.28f, 0, S_SQUISH, [=] { S(0, 0.15f, 0, 1, 0.3f, 0.6f, c); S(0.2f, 0.15f, 0.35f, 0.35f, 0.25f, 0.3f, c); C(-0.5f, 0.15f, 0, 0.32f, 0.2f, 0.62f, WHITE, 0, 0, 90); eyes(0.3f, 0.32f, 0.1f, 0.08f); });
        def(NM(cn + " egg timer"), 0.08f, 0, S_DING, [=] { S(0, 0.4f, 0, 1, 0.8f, 1, c); C(0, 0.82f, 0, 0.2f, 0.1f, 0.2f, WHITE); B(0, 0.6f, 0.45f, 0.06f, 0.2f, 0.02f, INK); eyes(0.45f, 0.45f, 0.15f, 0.13f); });
    }
    static const char* CJ[] = { "pig cookie jar", "cat cookie jar", "bear cookie jar", "owl cookie jar", "frog cookie jar", "duck cookie jar" };
    static const u32 CJC[] = { 0xFFA8C0, 0xFFB050, 0xA0663A, 0xC0A080, 0x5EE07A, 0xFFE14D };
    for (int i = 0; i < 6; i++) { u32 c = CJC[i]; def(CJ[i], 0.3f, 0, S_PLINK, [=] { S(0, 0.4f, 0, 1, 0.85f, 1, c); C(0, 0.85f, 0, 0.6f, 0.12f, 0.6f, c); S(0, 0.95f, 0, 0.2f, 0.15f, 0.2f, shade(c, 0.8f)); S(-0.3f, 0.75f, 0, 0.2f, 0.25f, 0.12f, c); S(0.3f, 0.75f, 0, 0.2f, 0.25f, 0.12f, c); eyes(0.55f, 0.45f, 0.15f, 0.13f); S(0, 0.42f, 0.48f, 0.2f, 0.12f, 0.08f, shade(c, 0.8f)); }); }
}

// ------------------------------------------------------------------ toy box
static void robot(HR& h, u32 c, u32 c2) {
    int head = h.i(3), legs = h.i(3); bool ant = h.p(0.7f);
    float bh = h.r(0.5f, 0.8f), bw = h.r(0.5f, 0.8f);
    float by = legs == 1 ? 0.35f : 0.45f;
    B(0, by + bh * 0.5f, 0, bw, bh, 0.45f, c); B(0, by + bh * 0.5f, 0.23f, bw * 0.6f, bh * 0.5f, 0.02f, c2);
    for (int i = 0; i < 3; i++) S(-0.12f + i * 0.12f, by + bh * 0.55f, 0.25f, 0.07f, 0.07f, 0.04f, PALETTE[(i * 3 + h.i(5)) % NPAL]);
    float hy = by + bh + 0.22f;
    if (head == 0) B(0, hy, 0, 0.45f, 0.4f, 0.4f, c); else if (head == 1) S(0, hy, 0, 0.48f, 0.44f, 0.44f, c); else C(0, hy, 0, 0.42f, 0.4f, 0.42f, c);
    B(0, hy, 0.2f, 0.34f, 0.18f, 0.03f, INK); eye(-0.08f, hy, 0.22f, 0.09f); eye(0.08f, hy, 0.22f, 0.1f);
    if (ant) { C(0, hy + 0.3f, 0, 0.03f, 0.2f, 0.03f, GREY); S(0, hy + 0.42f, 0, 0.09f, 0.09f, 0.09f, 0xFF4A4A); }
    for (int s = -1; s <= 1; s += 2) { C(s * (bw * 0.5f + 0.08f), by + bh * 0.55f, 0, 0.1f, bh * 0.8f, 0.1f, GREY, 0, 0, s * 10.0f); T(s * (bw * 0.5f + 0.1f), by + bh * 0.1f, 0, 0.16f, 0.3f, 0.16f, c2, 90); }
    if (legs == 0) for (int s = -1; s <= 1; s += 2) { C(s * 0.14f, by * 0.5f, 0, 0.12f, by, 0.12f, GREY); B(s * 0.14f, 0.04f, 0.04f, 0.18f, 0.08f, 0.24f, c2); }
    else if (legs == 1) { wheel(0, 0.17f, 0.18f, 0.17f, 0.1f); wheel(0, 0.17f, -0.18f, 0.17f, 0.1f); C(0, 0.25f, 0, 0.12f, 0.2f, 0.12f, GREY); }
    else { B(0, 0.12f, 0, 0.6f, 0.24f, 0.5f, INK); for (int i = 0; i < 3; i++) C(-0.2f + i * 0.2f, 0.12f, 0, 0.18f, 0.52f, 0.18f, GREY, 90); }
}
static void plush(u32 c, u32 c2, int ears, bool tail) {
    S(0, 0.32f, 0, 0.7f, 0.65f, 0.6f, c); S(0, 0.8f, 0, 0.62f, 0.58f, 0.55f, c); S(0, 0.73f, 0.22f, 0.26f, 0.2f, 0.16f, c2); S(0, 0.76f, 0.3f, 0.08f, 0.06f, 0.05f, INK);
    eye(-0.12f, 0.88f, 0.22f, 0.1f); eye(0.12f, 0.88f, 0.22f, 0.11f);
    for (int s = -1; s <= 1; s += 2) {
        if (ears == 0) S(s * 0.22f, 1.08f, 0, 0.18f, 0.18f, 0.08f, c);
        if (ears == 1) K(s * 0.18f, 1.12f, 0, 0.16f, 0.22f, 0.1f, c, 0, 0, s * -15.0f);
        if (ears == 2) S(s * 0.12f, 1.25f, 0, 0.12f, 0.45f, 0.08f, c, 0, 0, s * -8.0f);
        if (ears == 3) S(s * 0.3f, 0.82f, 0, 0.12f, 0.32f, 0.12f, c, 0, 0, s * 20.0f);
        S(s * 0.3f, 0.4f, 0.1f, 0.2f, 0.32f, 0.2f, c); S(s * 0.18f, 0.06f, 0.15f, 0.22f, 0.14f, 0.3f, c);
    }
    S(0, 0.35f, 0.2f, 0.4f, 0.35f, 0.2f, c2);
    if (tail) S(0, 0.3f, -0.32f, 0.16f, 0.16f, 0.16f, c2);
}
static void genToys() {
    with(TH_TOY, T_TOY);
    for (int L = 0; L < 26; L++) { char ln[2] = { (char)('A' + L), 0 }; u32 c = PALETTE[L % NPAL]; std::string n = std::string(ln) + " block";
        def(NM(n), 0.05f, 0, S_THUD, [=] { B(0, 0.5f, 0, 1, 1, 1, c); B(0, 0.5f, 0.5f, 0.6f, 0.6f, 0.02f, WHITE); B(0, 0.5f, 0.51f, 0.12f, 0.5f, 0.02f, shade(c, 0.6f), 0, 0, (float)(L * 37 % 90)); }); }
    static const char* RB[] = { "Beep", "Boop", "Clank", "Whirr", "Bleep", "Zap", "Gizmo", "Sprocket", "Bolt", "Rusty", "Widget", "Doodad" };
    static const char* RN[] = { "-Bot 3000", "-Bot Jr.", "-Tron", "-Bot XL" };
    for (int a = 0; a < 12; a++) for (int b = 0; b < 4; b++) { std::string n = std::string(RB[a]) + RN[b]; HR h = hr(n); u32 c = pal(h), c2 = pal(h); u32 seed = strHash(n.c_str()); int fl = h.p(0.5f) ? F_WALK | F_FACEZ : F_FACEZ;
        def(NM(n), 0.15f * (b == 3 ? 2.0f : b == 1 ? 0.6f : 1.0f), fl, S_BEEP, [=] { HR hh(seed); robot(hh, c, c2); }); }
    static const char* AN[] = { "bunny", "bear", "cat", "dog", "panda", "elephant", "lion", "monkey", "piggy", "frog", "duckling", "unicorn", "dinosaur", "octopus", "penguin", "koala", "fox", "owl", "hippo", "giraffe", "sloth", "shark", "whale", "llama" };
    static const int AE[] = { 2, 0, 1, 3, 0, 3, 0, 0, 1, 4, 4, 1, 4, 4, 4, 0, 1, 1, 0, 1, 4, 4, 4, 2 };
    for (int i = 0; i < 24; i++) for (int v = 0; v < 2; v++) { HR h = hr(std::string(AN[i]) + (char)('0' + v)); u32 c = v ? pal(h) : PALETTE[(i * 7) % NPAL], c2 = mixc(c, WHITE, 0.6f); int e = AE[i];
        def(NM(std::string(v ? "fuzzy " : "plush ") + AN[i]), v ? 0.4f : 0.2f, F_FACEZ, S_SQUISH, [=] { plush(c, c2, e, i % 3 == 0); }); }
    static const char* HERO[] = { "Captain Cosmos", "Laser Lad", "Mega Moth", "Professor Pickle", "Turbo Gran", "Night Possum", "Wonder Waffle", "Spud Knight", "Galaxy Gal", "The Mighty Meatball",
        "Agent Noodle", "Bubble Bandit", "Sir Sprinkles", "Thunder Toad", "Lady Lasagna", "Robo Rooster", "Space Cadet Sue", "Count Cuddles", "Doctor Disco", "Ninja Nana",
        "Cap'n Corndog", "Pixel Pete", "Kid Kaboom", "Madam Meteor", "The Purple Puffin", "Ultra Otter", "Super Sloth", "Captain Kazoo", "Baron Von Bubbles", "The Honkinator" };
    for (int i = 0; i < 30; i++) { std::string n = std::string(HERO[i]) + " action figure"; HR h = hr(HERO[i]); Pers p; p.shirt = pal(h); p.pants = pal(h); p.hatC = pal(h); p.exC = pal(h); p.hat = h.i(10); p.extra = 1 + h.i(7); p.hair = CV[h.i(12)]; p.skin = h.p(0.2f) ? pal(h) : SKIN;
        def(NM(n), 0.15f, F_FACEZ, S_YELP, [=] { person(p); C(0, 0.01f, 0, 0.5f, 0.02f, 0.5f, INK); }); }
    struct TV { const char* n; int k; float sz; };
    static const TV TVS[] = { {"toy train",0,0.25f},{"toy dump truck",1,0.25f},{"toy plane",2,0.25f},{"toy boat",3,0.2f},{"toy rocket",4,0.25f},{"toy helicopter",5,0.25f},{"toy fire engine",6,0.3f},{"toy race car",7,0.18f},{"toy tractor",8,0.2f},{"toy submarine",9,0.2f} };
    for (const TV& t : TVS) for (int ci = 0; ci < 4; ci++) { u32 c = CV[(ci * 4 + t.k) % 12]; int k = t.k; def(NM(std::string(CN[(ci * 4 + t.k) % 12]) + " " + t.n), t.sz, 0, S_BEEP, [=] {
        switch (k) {
        case 0: B(0, 0.35f, 0, 0.6f, 0.4f, 0.35f, c); B(-0.2f, 0.65f, 0, 0.25f, 0.3f, 0.35f, c); C(0.15f, 0.7f, 0, 0.12f, 0.25f, 0.12f, INK); for (int j = 0; j < 3; j++) { wheel(-0.22f + j * 0.22f, 0.12f, 0.18f, 0.1f, 0.05f); wheel(-0.22f + j * 0.22f, 0.12f, -0.18f, 0.1f, 0.05f); } eye(0.31f, 0.4f, 0.08f, 0.07f); eye(0.31f, 0.4f, -0.08f, 0.07f); break;
        case 1: B(0.25f, 0.3f, 0, 0.3f, 0.3f, 0.4f, c); B(-0.15f, 0.35f, 0, 0.5f, 0.2f, 0.42f, 0xFFE14D, 0, 0, 10); wheel(0.25f, 0.12f, 0.2f, 0.12f, 0.06f); wheel(0.25f, 0.12f, -0.2f, 0.12f, 0.06f); wheel(-0.25f, 0.12f, 0.2f, 0.12f, 0.06f); wheel(-0.25f, 0.12f, -0.2f, 0.12f, 0.06f); break;
        case 2: C(0, 0.3f, 0, 0.18f, 0.9f, 0.18f, c, 0, 0, 90); B(0, 0.3f, 0, 0.2f, 0.03f, 0.9f, c); B(-0.4f, 0.4f, 0, 0.12f, 0.2f, 0.03f, c); S(0.45f, 0.3f, 0, 0.08f, 0.2f, 0.02f, GREY); break;
        case 3: B(0, 0.12f, 0, 0.7f, 0.2f, 0.3f, c); K(0.4f, 0.12f, 0, 0.2f, 0.2f, 0.3f, c, 0, 0, -90); B(-0.1f, 0.3f, 0, 0.25f, 0.18f, 0.2f, WHITE); C(-0.05f, 0.5f, 0, 0.08f, 0.2f, 0.08f, 0xFF4A4A); break;
        case 4: C(0, 0.45f, 0, 0.22f, 0.7f, 0.22f, c); K(0, 0.9f, 0, 0.22f, 0.25f, 0.22f, 0xFF4A4A); for (int j = 0; j < 3; j++) B(cosf(j * 2.1f) * 0.13f, 0.15f, sinf(j * 2.1f) * 0.13f, 0.03f, 0.25f, 0.12f, 0xFF4A4A, 0, -j * 120.0f, 0); eyes(0.55f, 0.11f, 0.05f, 0.05f); break;
        case 5: S(0, 0.3f, 0, 0.5f, 0.35f, 0.35f, c); C(-0.35f, 0.32f, 0, 0.08f, 0.4f, 0.08f, c, 0, 0, 90); B(0, 0.55f, 0, 0.9f, 0.02f, 0.06f, INK); C(0, 0.5f, 0, 0.04f, 0.1f, 0.04f, INK); B(0, 0.08f, 0, 0.5f, 0.03f, 0.3f, INK); break;
        case 6: B(0, 0.25f, 0, 0.9f, 0.3f, 0.35f, 0xFF3A3A); B(0.3f, 0.45f, 0, 0.25f, 0.2f, 0.34f, 0xFF3A3A); B(-0.1f, 0.45f, 0, 0.6f, 0.05f, 0.1f, WHITE, 0, 0, 8); for (int j = 0; j < 2; j++) { wheel(-0.3f + j * 0.55f, 0.1f, 0.18f, 0.1f, 0.05f); wheel(-0.3f + j * 0.55f, 0.1f, -0.18f, 0.1f, 0.05f); } S(0.3f, 0.58f, 0, 0.08f, 0.06f, 0.08f, c); break;
        case 7: B(0, 0.12f, 0, 0.9f, 0.12f, 0.35f, c); B(-0.05f, 0.22f, 0, 0.25f, 0.1f, 0.25f, INK); B(-0.42f, 0.28f, 0, 0.1f, 0.05f, 0.4f, c); for (int j = 0; j < 2; j++) { wheel(-0.3f + j * 0.6f, 0.08f, 0.18f, 0.08f, 0.06f); wheel(-0.3f + j * 0.6f, 0.08f, -0.18f, 0.08f, 0.06f); } break;
        case 8: B(0.1f, 0.3f, 0, 0.5f, 0.25f, 0.3f, c); B(-0.15f, 0.5f, 0, 0.25f, 0.3f, 0.3f, c); wheel(-0.2f, 0.2f, 0.18f, 0.2f, 0.08f); wheel(-0.2f, 0.2f, -0.18f, 0.2f, 0.08f); wheel(0.25f, 0.1f, 0.15f, 0.1f, 0.06f); wheel(0.25f, 0.1f, -0.15f, 0.1f, 0.06f); break;
        default: S(0, 0.25f, 0, 1, 0.4f, 0.4f, c); B(-0.05f, 0.5f, 0, 0.25f, 0.15f, 0.12f, c); C(0, 0.65f, 0, 0.04f, 0.15f, 0.04f, GREY); for (int j = 0; j < 3; j++) S(0.1f + j * 0.15f, 0.3f, 0.18f, 0.08f, 0.08f, 0.03f, 0x9AD8FF); break;
        }
    }); }
    for (int i = 0; i < 12; i++) { u32 c = CV[i]; std::string cn = CN[i];
        def(NM(cn + " bouncy ball"), 0.05f, F_BOB, S_BOING, [=] { S(0, 0.5f, 0, 1, 1, 1, c); T(0, 0.5f, 0, 1.01f, 0.4f, 1.01f, mixc(c, WHITE, 0.5f), 90, 30, 0); });
        def(NM(cn + " yo-yo"), 0.06f, 0, S_BOING, [=] { C(0, 0.5f, 0.2f, 1, 0.3f, 1, c, 90); C(0, 0.5f, -0.2f, 1, 0.3f, 1, c, 90); C(0, 0.5f, 0, 0.3f, 0.2f, 0.3f, WHITE, 90); });
        def(NM(cn + " spinning top"), 0.07f, 0, S_WHOOSH, [=] { K(0, 0.25f, 0, 1, 0.5f, 1, c, 180); C(0, 0.55f, 0, 1, 0.12f, 1, mixc(c, WHITE, 0.5f)); C(0, 0.75f, 0, 0.12f, 0.35f, 0.12f, WOOD); });
        def(NM(cn + " puzzle piece"), 0.05f, 0, S_POP, [=] { B(0, 0.08f, 0, 1, 0.16f, 1, c); C(0.6f, 0.08f, 0, 0.38f, 0.16f, 0.38f, c); C(0, 0.08f, 0.6f, 0.38f, 0.16f, 0.38f, c); });
        def(NM(cn + " rubber duck"), 0.08f, F_BOB, S_QUACK, [=] { S(0, 0.35f, 0, 1, 0.7f, 0.8f, c); S(0.3f, 0.85f, 0, 0.55f, 0.55f, 0.55f, c); B(0.65f, 0.8f, 0, 0.3f, 0.1f, 0.25f, 0xFF8A20); eye(0.45f, 0.95f, 0.2f, 0.14f); eye(0.45f, 0.95f, -0.2f, 0.14f); S(-0.5f, 0.5f, 0, 0.3f, 0.3f, 0.3f, c); });
        def(NM(cn + " slinky"), 0.07f, 0, S_BOING, [=] { for (int j = 0; j < 8; j++) T(0, 0.1f + j * 0.1f, 0, 1, 0.5f, 1, j & 1 ? c : mixc(c, WHITE, 0.3f)); });
        def(NM(cn + " beanbag chair"), 0.9f, 0, S_SQUISH, [=] { S(0, 0.35f, 0, 1, 0.7f, 1, c); S(0, 0.65f, -0.25f, 0.9f, 0.6f, 0.5f, c); eyes(0.7f, 0.02f, 0.18f, 0.12f); });
        def(NM(cn + " kite"), 0.6f, F_FLY, S_WHOOSH, [=] { B(0, 1.0f, 0, 0.7f, 0.7f, 0.02f, c, 0, 0, 45); B(0, 1.0f, 0.01f, 0.03f, 1, 0.01f, WOOD); B(0, 1.0f, 0.01f, 0.7f, 0.03f, 0.01f, WOOD); for (int j = 0; j < 4; j++) B(0, 0.45f - j * 0.12f, 0, 0.1f, 0.05f, 0.02f, PALETTE[j], 0, 0, 30); eyes(1.05f, 0.03f, 0.1f, 0.07f); });
    }
    struct TM { const char* n; int k; float sz; };
    static const TM TMS[] = { {"jack-in-the-box",0,0.2f},{"rocking horse",1,0.8f},{"dollhouse",2,0.8f},{"toy drum",3,0.25f},{"xylophone",4,0.4f},{"toy piano",5,0.4f},{"toy chest",6,0.8f},{"bunk bed",7,1.8f},
        {"night light",8,0.12f},{"wind-up mouse",9,0.08f},{"toy soldier",10,0.12f},{"rag doll",11,0.35f},{"magic 8 ball",12,0.1f},{"kazoo",13,0.12f},{"whoopee cushion",14,0.2f},{"bubble wand",15,0.25f} };
    for (const TM& t : TMS) { int k = t.k; HR h = hr(t.n); u32 c = pal(h), c2 = pal(h); def(t.n, t.sz, k == 9 ? F_WALK : 0, k == 14 ? S_SPLAT : k == 13 ? S_HONK : S_BOING, [=] {
        switch (k) {
        case 0: B(0, 0.25f, 0, 0.5f, 0.5f, 0.5f, c); C(0, 0.62f, 0, 0.2f, 0.3f, 0.2f, GREY); S(0, 0.9f, 0, 0.35f, 0.35f, 0.35f, WHITE); K(0, 1.15f, 0, 0.3f, 0.25f, 0.3f, c2); S(0, 0.86f, 0.18f, 0.08f, 0.08f, 0.08f, 0xFF4A4A); eyes(0.95f, 0.15f, 0.07f, 0.07f); C(0.28f, 0.3f, 0, 0.04f, 0.2f, 0.04f, GOLD, 0, 0, 90); break;
        case 1: T(0, 0.05f, 0.25f, 1.2f, 0.2f, 0.5f, WOOD, 90); T(0, 0.05f, -0.25f, 1.2f, 0.2f, 0.5f, WOOD, 90); S(0, 0.55f, 0, 0.8f, 0.4f, 0.35f, c); S(0.4f, 0.85f, 0, 0.35f, 0.4f, 0.25f, c); for (int j = 0; j < 4; j++) C((j & 1) ? 0.25f : -0.25f, 0.25f, (j & 2) ? 0.12f : -0.12f, 0.06f, 0.4f, 0.06f, c); eye(0.5f, 0.95f, 0.1f, 0.06f); eye(0.5f, 0.95f, -0.1f, 0.06f); B(0.3f, 0.95f, 0, 0.3f, 0.2f, 0.05f, c2); break;
        case 2: B(0, 0.4f, 0, 0.8f, 0.8f, 0.5f, c); B(0, 0.95f, 0.12f, 0.9f, 0.05f, 0.45f, c2, -35); B(0, 0.95f, -0.12f, 0.9f, 0.05f, 0.45f, c2, 35); for (int j = 0; j < 4; j++) B(-0.2f + (j & 1) * 0.4f, 0.25f + (j / 2) * 0.35f, 0.25f, 0.15f, 0.15f, 0.01f, 0x9AD8FF); break;
        case 3: C(0, 0.3f, 0, 1, 0.6f, 1, c); C(0, 0.6f, 0, 0.95f, 0.02f, 0.95f, WHITE); for (int j = 0; j < 6; j++) B(cosf(j * 1.05f) * 0.5f, 0.3f, sinf(j * 1.05f) * 0.5f, 0.03f, 0.55f, 0.03f, GOLD, 25, -j * 60.0f, 0); C(0.2f, 0.75f, 0, 0.04f, 0.5f, 0.04f, WOOD, 0, 0, 30); break;
        case 4: for (int j = 0; j < 8; j++) B(-0.4f + j * 0.115f, 0.1f, 0, 0.1f, 0.05f, 0.6f - j * 0.04f, PALETTE[j % NPAL]); B(0, 0.04f, 0.2f, 1, 0.06f, 0.04f, WOOD); B(0, 0.04f, -0.2f, 1, 0.06f, 0.04f, WOOD); break;
        case 5: B(0, 0.3f, 0, 1, 0.5f, 0.5f, c); for (int j = 0; j < 8; j++) B(-0.42f + j * 0.12f, 0.56f, 0.12f, 0.1f, 0.04f, 0.2f, WHITE); for (int j = 0; j < 5; j++) B(-0.36f + j * 0.18f, 0.6f, 0.06f, 0.06f, 0.04f, 0.1f, INK); eyes(0.4f, 0.26f, 0.15f, 0.08f); break;
        case 6: B(0, 0.25f, 0, 1, 0.5f, 0.55f, c); S(0, 0.5f, 0, 1, 0.3f, 0.55f, c2); B(0, 0.45f, 0.28f, 0.12f, 0.15f, 0.03f, GOLD); eyes(0.3f, 0.28f, 0.2f, 0.1f); break;
        case 7: for (int j = 0; j < 2; j++) { B(0, 0.25f + j * 0.75f, 0, 1, 0.12f, 0.5f, WOOD); B(0, 0.35f + j * 0.75f, 0, 0.95f, 0.1f, 0.45f, j ? c : c2); } for (int j = 0; j < 4; j++) B((j & 1) ? 0.48f : -0.48f, 0.6f, (j & 2) ? 0.23f : -0.23f, 0.05f, 1.2f, 0.05f, WOOD); break;
        case 8: C(0, 0.1f, 0, 0.6f, 0.2f, 0.6f, WHITE); S(0, 0.5f, 0, 0.7f, 0.65f, 0.7f, 0xFFF4A0); K(-0.2f, 0.9f, 0, 0.2f, 0.25f, 0.2f, 0xFFF4A0); eyes(0.55f, 0.32f, 0.12f, 0.1f); break;
        case 9: S(0, 0.3f, 0, 1, 0.55f, 0.55f, GREY); S(0.45f, 0.35f, 0, 0.3f, 0.3f, 0.3f, GREY); S(0.3f, 0.6f, 0.15f, 0.2f, 0.2f, 0.06f, 0xFFA8C0); S(0.3f, 0.6f, -0.15f, 0.2f, 0.2f, 0.06f, 0xFFA8C0); C(-0.6f, 0.2f, 0, 0.04f, 0.5f, 0.04f, 0xFFA8C0, 0, 0, 70); C(-0.1f, 0.5f, 0, 0.06f, 0.3f, 0.06f, GOLD, 90); eye(0.5f, 0.45f, 0.08f, 0.08f); eye(0.5f, 0.45f, -0.08f, 0.08f); break;
        case 10: { Pers p; p.shirt = 0xFF3A3A; p.pants = 0x3A3A58; p.hat = 2; p.hatC = INK; p.extra = 6; p.exC = WOOD; person(p); C(0, 0.01f, 0, 0.4f, 0.02f, 0.4f, 0x4CC060); break; }
        case 11: { Pers p; p.shirt = c; p.pants = c2; p.hair = 0xFF7A30; p.hairK = 2; p.headS = 1.3f; person(p); break; }
        case 12: S(0, 0.5f, 0, 1, 1, 1, INK); C(0, 0.5f, 0.45f, 0.5f, 0.12f, 0.5f, WHITE, 90); B(0, 0.5f, 0.52f, 0.12f, 0.2f, 0.02f, INK); break;
        case 13: C(0, 0.1f, 0, 0.15f, 1, 0.15f, c, 0, 0, 90); K(0.4f, 0.1f, 0, 0.25f, 0.3f, 0.25f, c, 0, 0, -90); C(0, 0.2f, 0, 0.1f, 0.06f, 0.1f, GOLD); break;
        case 14: S(0, 0.15f, 0, 1, 0.3f, 1, 0xFF6FA8); C(0.6f, 0.1f, 0, 0.12f, 0.3f, 0.12f, 0xFF6FA8, 0, 0, 90); eyes(0.25f, 0.42f, 0.15f, 0.12f); break;
        default: C(0, 0.4f, 0, 0.06f, 0.8f, 0.06f, c); T(0, 0.88f, 0, 0.25f, 0.25f, 0.25f, c, 90); S(0.25f, 1.0f, 0.1f, 0.18f, 0.18f, 0.18f, 0xE0F8FF); S(0.4f, 1.15f, 0, 0.12f, 0.12f, 0.12f, 0xF0E0FF); break;
        }
    }); }
}

// ------------------------------------------------------------------ under the sea
static void fishBody(int shape, u32 c1, u32 c2, int pat, float fin) {
    float bl = shape == 1 ? 1.6f : shape == 2 ? 0.75f : 1.0f, bh = shape == 2 ? 0.95f : shape == 1 ? 0.35f : 0.62f;
    if (shape == 3) { S(0, 0.5f, 0, 1, 1, 1, c1); for (int i = 0; i < 16; i++) { float a = i * 2.4f, y = 0.5f + cosf(i * 0.9f) * 0.4f; float rr = sqrtf(tmax(0.0f, 0.25f - (y - 0.5f) * (y - 0.5f))) + 0.03f; K(cosf(a) * rr, y, sinf(a) * rr, 0.08f, 0.15f, 0.08f, c2, sinf(a) * 90, 0, -cosf(a) * 90); } bl = 1; bh = 1; }
    else S(0, 0.5f, 0, bl, bh, bh * 0.5f, c1);
    K(-bl * 0.5f - 0.16f, 0.5f, 0, bh * 0.9f * fin, 0.4f, 0.08f, c2, 0, 0, -90);
    K(-0.05f, 0.5f + bh * 0.48f, 0, 0.4f, 0.22f * fin, 0.05f, c2);
    if (pat == 1) for (int i = 0; i < 3; i++) B(-bl * 0.25f + i * bl * 0.22f, 0.5f, 0, 0.07f, bh * 0.92f, bh * 0.52f, i & 1 ? WHITE : c2);
    if (pat == 2) for (int i = 0; i < 6; i++) S(-bl * 0.3f + (i % 3) * bl * 0.2f, 0.5f + (i / 3 - 0.5f) * bh * 0.35f, bh * 0.23f, 0.1f, 0.1f, 0.03f, c2);
    if (pat == 3) S(0, 0.5f - bh * 0.15f, 0, bl * 0.9f, bh * 0.6f, bh * 0.52f, mixc(c1, WHITE, 0.6f));
    eye(bl * 0.28f, 0.58f, bh * 0.2f, 0.12f * tmax(bh, 0.6f)); eye(bl * 0.28f, 0.58f, -bh * 0.2f, 0.12f * tmax(bh, 0.6f));
    S(bl * 0.5f, 0.46f, 0, 0.12f, 0.08f, 0.12f, shade(c1, 0.6f));
}
static void genSea() {
    with(TH_SEA, T_CRITTER);
    static const char* AD[] = { "grumpy", "sleepy", "zippy", "fancy", "spotted", "striped", "shy", "bubbly", "wiggly", "pouty", "sparkly", "chunky" };
    static const char* FW[] = { "guppy", "tetra", "cod", "trout", "goby", "minnow", "snapper", "wrasse", "pufferfish", "tang", "clownfish", "angelfish" };
    for (int a = 0; a < 12; a++) for (int f = 0; f < 12; f++) { std::string n = std::string(AD[a]) + " " + FW[f]; HR h = hr(n); u32 c1 = pal(h), c2 = pal(h); int sh = f == 8 ? 3 : f == 11 ? 2 : h.i(3); int pat = a == 4 ? 2 : a == 5 ? 1 : h.i(4); float fin = h.r(0.7f, 1.4f);
        float sz = expf(h.r(logf(0.03f), logf(0.5f))); def(NM(n), sz, F_FLY, S_BLUB, [=] { fishBody(sh, c1, c2, pat, fin); }); }
    static const char* CT[] = { "brain coral", "fan coral", "staghorn coral", "tube coral" };
    for (int t = 0; t < 4; t++) for (int ci = 0; ci < 5; ci++) { u32 c = CV[(ci * 2 + t) % 9]; int k = t; def(NM(std::string(CN[(ci * 2 + t) % 9]) + " " + CT[t]), 0.4f, 0, S_SQUISH, [=] {
        if (k == 0) { S(0, 0.4f, 0, 1, 0.8f, 1, c); for (int j = 0; j < 5; j++) T(0, 0.55f, 0, 0.9f - j * 0.15f, 0.4f, 0.9f - j * 0.15f, shade(c, 0.85f)); }
        else if (k == 1) { C(0, 0.15f, 0, 0.08f, 0.3f, 0.08f, c); S(0, 0.65f, 0, 1, 0.8f, 0.08f, c); for (int j = 0; j < 5; j++) C(-0.3f + j * 0.15f, 0.6f, 0.02f, 0.02f, 0.6f, 0.02f, shade(c, 0.7f)); }
        else if (k == 2) { for (int j = 0; j < 7; j++) C(cosf(j) * 0.2f, 0.4f, sinf(j) * 0.2f, 0.1f, 0.8f, 0.1f, c, cosf(j * 2) * 30, 0, sinf(j * 2) * 30); }
        else { for (int j = 0; j < 6; j++) { C(cosf(j * 1.05f) * 0.25f * (j > 0), 0.3f + (j & 1) * 0.15f, sinf(j * 1.05f) * 0.25f * (j > 0), 0.22f, 0.6f + (j & 1) * 0.3f, 0.22f, c); C(cosf(j * 1.05f) * 0.25f * (j > 0), 0.62f + (j & 1) * 0.3f, sinf(j * 1.05f) * 0.25f * (j > 0), 0.16f, 0.03f, 0.16f, INK); } }
    }); }
    static const char* SH[] = { "scallop shell", "conch shell", "clam", "snail shell", "nautilus" };
    for (int s = 0; s < 5; s++) for (int ci = 0; ci < 3; ci++) { u32 c = mixc(CV[(s + ci * 4) % 12], WHITE, 0.45f); int k = s; def(NM(std::string(CN[(s + ci * 4) % 12]) + " " + SH[s]), 0.08f, 0, S_PLINK, [=] {
        if (k == 0) { for (int j = 0; j < 7; j++) S(0, 0.15f, 0, 0.25f, 0.3f, 1, c, 0, -60 + j * 20.0f, 0); C(0, 0.1f, -0.45f, 0.3f, 0.2f, 0.2f, c); }
        else if (k == 1) { K(0, 0.3f, 0, 0.6f, 1, 0.6f, c, 0, 0, -70); for (int j = 0; j < 4; j++) T(-0.1f + j * 0.15f, 0.32f, 0, 0.5f - j * 0.1f, 0.3f, 0.5f - j * 0.1f, shade(c, 0.85f), 0, 0, 20); }
        else if (k == 2) { S(0, 0.25f, 0, 1, 0.35f, 0.8f, c); S(0, 0.35f, -0.05f, 1, 0.3f, 0.8f, shade(c, 0.9f), -10); eyes(0.3f, 0.3f, 0.15f, 0.12f); }
        else { for (int j = 0; j < 5; j++) T(0, 0.15f + j * 0.12f, 0, 1 - j * 0.18f, 0.6f, 1 - j * 0.18f, j & 1 ? c : shade(c, 0.85f)); }
    }); }
    struct SC2 { const char* n; int k; float sz; int fl; int snd; };
    static const SC2 SCS[] = { {"starfish",0,0.2f,F_WALK,S_SQUISH},{"sea urchin",1,0.1f,0,S_POP},{"crab",2,0.2f,F_WALK,S_CLANG},{"lobster",3,0.4f,F_WALK,S_CLANG},{"shrimp",4,0.08f,F_FLY,S_BLUB},{"jellyfish",5,0.4f,F_FLY,S_BLUB},
        {"octopus",6,0.6f,F_WALK,S_SQUISH},{"squid",7,0.6f,F_FLY,S_BLUB},{"seahorse",8,0.15f,F_FLY,S_BLUB},{"sea turtle",9,1.0f,F_FLY,S_BLUB},{"stingray",10,1.5f,F_FLY,S_BLUB},{"eel",11,1.2f,F_FLY,S_BLUB},
        {"hammerhead shark",12,4,F_FLY,S_ROAR},{"tiger shark",13,4.5f,F_FLY,S_ROAR},{"blue whale",14,28,F_FLY,S_MOO},{"humpback whale",15,15,F_FLY,S_MOO},{"orca",16,8,F_FLY,S_MOO},{"narwhal",17,5,F_FLY,S_MOO},
        {"dolphin",18,2.5f,F_FLY,S_BOOP},{"seal",19,1.6f,F_WALK,S_BARK},{"sea anemone",20,0.25f,F_BOB,S_SQUISH},{"kelp",21,3,F_BOB,S_SQUISH},{"anchor",22,1.5f,0,S_CLANG},{"treasure chest",23,1,0,S_SPARKLE},
        {"diver",24,1.8f,F_FLY | F_FACEZ,S_BLUB},{"yellow submarine",25,12,F_FLY,S_BEEP},{"shipwreck",26,30,0,S_THUD},{"sunken statue",27,6,0,S_THUD},{"buoy",28,1.5f,F_BOB,S_DING},{"rowboat",29,3,F_BOB,S_THUD},
        {"sailboat",30,8,F_BOB,S_THUD},{"pirate ship",31,35,F_BOB,S_THUD},{"giant clam",32,1.2f,0,S_SQUISH},{"sea cucumber",33,0.3f,F_WALK,S_SQUISH},{"manta ray",10,5,F_FLY,S_BLUB},{"pufferfish king",3,1.5f,F_FLY,S_BLUB} };
    for (const SC2& s : SCS) { int k = s.k; HR h = hr(s.n); u32 c = pal(h), c2 = pal(h); for (int v = 0; v < (k < 12 ? 3 : 1); v++) {
        u32 cc = v == 0 ? c : CV[(v * 5 + k) % 12]; std::string n = v == 0 ? std::string(s.n) : std::string(CN[(v * 5 + k) % 12]) + " " + s.n;
        def(NM(n), s.sz, s.fl, s.snd, [=] {
            switch (k) {
            case 0: for (int j = 0; j < 5; j++) K(cosf(j * 1.257f) * 0.25f, 0.08f, sinf(j * 1.257f) * 0.25f, 0.25f, 0.55f, 0.12f, cc, sinf(j * 1.257f) * 90, 0, -cosf(j * 1.257f) * 90); S(0, 0.1f, 0, 0.35f, 0.18f, 0.35f, cc); eyes(0.2f, 0.12f, 0.06f, 0.07f); break;
            case 1: S(0, 0.4f, 0, 1, 0.8f, 1, cc); for (int j = 0; j < 20; j++) { float a = j * 2.4f, y = 0.4f + cosf(j * 0.7f) * 0.35f; K(cosf(a) * 0.45f, y, sinf(a) * 0.45f, 0.06f, 0.35f, 0.06f, shade(cc, 0.7f), sinf(a) * 80, 0, -cosf(a) * 80); } break;
            case 2: S(0, 0.25f, 0, 0.8f, 0.35f, 0.6f, cc); for (int sd = -1; sd <= 1; sd += 2) { S(0.35f, 0.3f, sd * 0.4f, 0.3f, 0.2f, 0.25f, cc); for (int j = 0; j < 3; j++) C(-0.2f + j * 0.2f, 0.1f, sd * 0.35f, 0.05f, 0.3f, 0.05f, cc, sd * 50.0f); C(0.05f, 0.5f, sd * 0.1f, 0.03f, 0.2f, 0.03f, cc); eye(0.05f, 0.62f, sd * 0.1f, 0.08f); } break;
            case 3: S(0, 0.2f, 0, 1, 0.3f, 0.3f, cc); K(-0.65f, 0.2f, 0, 0.3f, 0.3f, 0.1f, cc, 0, 0, 90); for (int sd = -1; sd <= 1; sd += 2) { C(0.55f, 0.22f, sd * 0.2f, 0.06f, 0.3f, 0.06f, cc, 0, sd * 30.0f, 90); S(0.75f, 0.22f, sd * 0.3f, 0.3f, 0.15f, 0.18f, cc); eye(0.45f, 0.38f, sd * 0.06f, 0.06f); } break;
            case 4: for (int j = 0; j < 5; j++) S(-0.3f + j * 0.15f, 0.3f + sinf(j * 0.7f) * 0.15f, 0, 0.25f, 0.25f, 0.2f, mixc(cc, 0xFFA080, 0.6f)); eye(0.35f, 0.5f, 0.05f, 0.08f); break;
            case 5: S(0, 0.8f, 0, 1, 0.6f, 1, mixc(cc, WHITE, 0.4f)); for (int j = 0; j < 8; j++) C(cosf(j * 0.785f) * 0.3f, 0.35f, sinf(j * 0.785f) * 0.3f, 0.04f, 0.7f, 0.04f, cc, sinf(j * 2.0f) * 10, 0, 0); eyes(0.8f, 0.45f, 0.15f, 0.12f); break;
            case 6: S(0, 0.6f, 0, 0.8f, 0.8f, 0.8f, cc); for (int j = 0; j < 8; j++) { float a = j * 0.785f; C(cosf(a) * 0.5f, 0.12f, sinf(a) * 0.5f, 0.1f, 0.6f, 0.1f, cc, sinf(a) * 70, 0, -cosf(a) * 70); } eyes(0.6f, 0.36f, 0.15f, 0.15f); break;
            case 7: K(0, 0.3f, 0, 0.35f, 0.6f, 0.35f, cc, 0, 0, -90); S(-0.1f, 0.3f, 0, 0.5f, 0.3f, 0.3f, cc); for (int j = 0; j < 6; j++) C(-0.45f, 0.3f + (j % 3 - 1) * 0.06f, (j / 3 - 0.5f) * 0.1f, 0.03f, 0.4f, 0.03f, cc, 0, 0, 90); eye(0, 0.38f, 0.1f, 0.08f); break;
            case 8: S(0, 0.8f, 0, 0.3f, 0.3f, 0.3f, cc); K(0.15f, 0.8f, 0, 0.1f, 0.2f, 0.1f, cc, 0, 0, -80); S(0, 0.5f, 0, 0.28f, 0.45f, 0.25f, cc); T(-0.05f, 0.18f, 0, 0.25f, 0.3f, 0.25f, cc, 90); eye(0.05f, 0.85f, 0.12f, 0.08f); break;
            case 9: S(0, 0.3f, 0, 1, 0.45f, 0.8f, 0x4A9A5A); S(0, 0.38f, 0, 0.85f, 0.4f, 0.7f, cc); S(0.6f, 0.32f, 0, 0.3f, 0.25f, 0.25f, 0x8AC08A); for (int j = 0; j < 4; j++) S((j & 1) ? 0.35f : -0.35f, 0.25f, (j & 2) ? 0.45f : -0.45f, 0.35f, 0.06f, 0.2f, 0x8AC08A); eye(0.68f, 0.38f, 0.08f, 0.07f); eye(0.68f, 0.38f, -0.08f, 0.07f); break;
            case 10: S(0, 0.15f, 0, 0.8f, 0.15f, 1, cc); C(-0.6f, 0.15f, 0, 0.03f, 0.6f, 0.03f, cc, 0, 0, 90); eyes(0.25f, 0.2f, 0.12f, 0.08f); break;
            case 11: for (int j = 0; j < 10; j++) S(-0.45f + j * 0.1f, 0.15f + sinf(j * 0.8f) * 0.06f, cosf(j * 0.6f) * 0.08f, 0.14f, 0.14f, 0.14f, cc); eye(0.48f, 0.22f, 0.06f, 0.05f); break;
            case 12: case 13: S(0, 0.35f, 0, 1, 0.32f, 0.3f, k == 13 ? 0x8A9AB0 : 0x7A8AA0); S(0, 0.28f, 0, 0.9f, 0.18f, 0.25f, WHITE); K(-0.6f, 0.35f, 0, 0.4f, 0.35f, 0.06f, 0x7A8AA0, 0, 0, -90); K(0, 0.62f, 0, 0.25f, 0.3f, 0.05f, 0x7A8AA0); if (k == 12) B(0.5f, 0.38f, 0, 0.12f, 0.08f, 0.45f, 0x7A8AA0); for (int j = 0; j < 4; j++) K(0.42f, 0.26f, -0.06f + j * 0.04f, 0.02f, 0.04f, 0.02f, WHITE, 180); eyes(0.42f, 0.12f, 0.08f, 0.05f); break;
            case 14: case 15: case 16: case 17: { u32 wc = k == 16 ? INK : k == 17 ? 0xC0D0E0 : 0x5A7AB0; S(0, 0.35f, 0, 1, 0.35f, 0.35f, wc); S(0, 0.28f, 0, 0.9f, 0.2f, 0.3f, k == 16 ? WHITE : mixc(wc, WHITE, 0.4f)); B(-0.6f, 0.38f, 0, 0.1f, 0.04f, 0.4f, wc); if (k == 17) K(0.7f, 0.4f, 0, 0.03f, 0.5f, 0.03f, 0xF4F0E0, 0, 0, -90); if (k == 16) S(0.25f, 0.42f, 0.15f, 0.12f, 0.06f, 0.05f, WHITE); C(0.1f, 0.55f, 0, 0.02f, 0.1f, 0.02f, 0x9AD8FF); eyes(0.42f, 0.14f, 0.1f, 0.06f); break; }
            case 18: S(0, 0.35f, 0, 1, 0.3f, 0.3f, 0x8AB0D0); K(0.55f, 0.32f, 0, 0.1f, 0.2f, 0.1f, 0x8AB0D0, 0, 0, -90); K(-0.6f, 0.38f, 0, 0.35f, 0.25f, 0.05f, 0x8AB0D0, 0, 0, -90); K(0, 0.55f, 0, 0.2f, 0.25f, 0.04f, 0x8AB0D0); eyes(0.42f, 0.14f, 0.08f, 0.06f); break;
            case 19: S(0, 0.25f, 0, 1, 0.45f, 0.5f, 0x8A8A9A); S(0.45f, 0.4f, 0, 0.4f, 0.38f, 0.38f, 0x8A8A9A); B(-0.55f, 0.1f, 0, 0.2f, 0.05f, 0.4f, 0x7A7A8A); for (int sd = -1; sd <= 1; sd += 2) C(0.62f, 0.38f, sd * 0.08f, 0.01f, 0.2f, 0.01f, WHITE, 0, sd * 70.0f, 90); eye(0.55f, 0.5f, 0.1f, 0.08f); eye(0.55f, 0.5f, -0.1f, 0.08f); break;
            case 20: C(0, 0.2f, 0, 0.6f, 0.4f, 0.6f, cc); for (int j = 0; j < 12; j++) C(cosf(j * 0.52f) * 0.22f, 0.6f, sinf(j * 0.52f) * 0.22f, 0.06f, 0.5f, 0.06f, mixc(cc, WHITE, 0.3f), sinf(j * 0.52f) * 25, 0, -cosf(j * 0.52f) * 25); break;
            case 21: for (int j = 0; j < 3; j++) { C(j * 0.1f - 0.1f, 0.5f, 0, 0.06f, 1, 0.06f, 0x4A9A3A, 0, 0, (j - 1) * 6.0f); for (int q = 0; q < 4; q++) S(j * 0.1f - 0.1f + 0.06f, 0.2f + q * 0.22f, 0, 0.12f, 0.2f, 0.04f, 0x5ABA4A, 0, 0, 30); } break;
            case 22: C(0, 0.6f, 0, 0.12f, 1, 0.12f, 0x5A5A6A); T(0, 1.15f, 0, 0.25f, 0.3f, 0.25f, 0x5A5A6A, 90); B(0, 0.85f, 0, 0.6f, 0.08f, 0.08f, 0x5A5A6A); T(0, 0.25f, 0, 0.9f, 0.8f, 0.4f, 0x5A5A6A, 90); break;
            case 23: B(0, 0.25f, 0, 1, 0.5f, 0.6f, WOOD); C(0, 0.5f, 0, 0.6f, 1, 0.6f, WOOD, 0, 0, 90); for (int j = 0; j < 3; j++) B(-0.4f + j * 0.4f, 0.4f, 0, 0.06f, 0.82f, 0.62f, GOLD); for (int j = 0; j < 6; j++) S(-0.3f + j * 0.12f, 0.82f, (j & 1) * 0.1f, 0.14f, 0.06f, 0.14f, GOLD); eyes(0.35f, 0.31f, 0.15f, 0.1f); break;
            case 24: { Pers p; p.shirt = 0x2A2A3A; p.pants = 0x2A2A3A; p.hat = 4; p.hatC = 0xFFE14D; p.extra = 2; p.exC = 0xFFE14D; person(p); B(-0.09f, 0.0f, 0.18f, 0.16f, 0.03f, 0.35f, cc); B(0.09f, 0.0f, 0.18f, 0.16f, 0.03f, 0.35f, cc); break; }
            case 25: S(0, 0.35f, 0, 1, 0.35f, 0.35f, 0xFFE14D); B(0, 0.6f, 0, 0.25f, 0.2f, 0.15f, 0xFFE14D); C(0.05f, 0.78f, 0, 0.03f, 0.15f, 0.03f, GREY); for (int j = 0; j < 4; j++) C(-0.25f + j * 0.15f, 0.35f, 0.17f, 0.08f, 0.02f, 0.08f, 0x9AD8FF, 90); K(-0.55f, 0.35f, 0, 0.15f, 0.08f, 0.15f, GREY, 0, 0, 90); break;
            case 26: B(0, 0.15f, 0, 1, 0.3f, 0.3f, 0x7A5A3A, 0, 0, 12); B(0.1f, 0.35f, 0, 0.3f, 0.3f, 0.25f, 0x6A4A2A, 0, 0, 12); C(0, 0.5f, 0, 0.03f, 0.7f, 0.03f, 0x6A4A2A, 0, 0, 30); for (int j = 0; j < 5; j++) S(-0.4f + j * 0.2f, 0.05f, 0.18f, 0.15f, 0.1f, 0.05f, 0x4A9A5A); eyes(0.2f, 0.16f, 0.06f, 0.04f); break;
            case 27: B(0, 0.25f, 0, 0.8f, 0.5f, 0.7f, 0x9A9AB0, 0, 0, 15); S(0, 0.6f, 0, 0.5f, 0.6f, 0.45f, 0x9A9AB0); eyes(0.65f, 0.22f, 0.1f, 0.1f); S(0.1f, 0.85f, 0.1f, 0.3f, 0.1f, 0.3f, 0x5ABA4A); break;
            case 28: C(0, 0.3f, 0, 0.5f, 0.6f, 0.5f, 0xFF4A4A); C(0, 0.45f, 0, 0.52f, 0.12f, 0.52f, WHITE); C(0, 0.8f, 0, 0.1f, 0.4f, 0.1f, GREY); S(0, 1.0f, 0, 0.12f, 0.12f, 0.12f, 0xFFE14D); eyes(0.32f, 0.24f, 0.08f, 0.07f); break;
            case 29: S(0, 0.2f, 0, 1, 0.35f, 0.4f, WOOD); B(0, 0.3f, 0, 0.9f, 0.04f, 0.35f, shade(WOOD, 1.2f)); for (int sd = -1; sd <= 1; sd += 2) C(0, 0.35f, sd * 0.3f, 0.03f, 0.6f, 0.03f, WOOD, sd * 60.0f, 0, 0); break;
            case 30: S(0, 0.12f, 0, 1, 0.22f, 0.3f, WHITE); C(0, 0.6f, 0, 0.03f, 1, 0.03f, WOOD); B(-0.15f, 0.65f, 0, 0.3f, 0.8f, 0.01f, cc); B(0.15f, 0.5f, 0, 0.25f, 0.6f, 0.01f, mixc(cc, WHITE, 0.5f)); break;
            case 31: S(0, 0.15f, 0, 1, 0.3f, 0.35f, 0x6A4A2A); B(-0.35f, 0.3f, 0, 0.25f, 0.15f, 0.3f, 0x6A4A2A); for (int j = 0; j < 3; j++) { C(-0.2f + j * 0.25f, 0.6f, 0, 0.03f, 0.8f, 0.03f, WOOD); B(-0.2f + j * 0.25f, 0.65f, 0, 0.02f, 0.45f, 0.3f, WHITE); } B(0, 1.02f, 0, 0.02f, 0.08f, 0.12f, INK); eyes(0.25f, 0.18f, 0.1f, 0.06f); break;
            case 32: S(0, 0.25f, 0, 1, 0.35f, 0.9f, cc); S(0, 0.45f, -0.1f, 1, 0.35f, 0.9f, cc, -25); S(0, 0.35f, 0.1f, 0.25f, 0.25f, 0.25f, WHITE); eyes(0.42f, 0.38f, 0.15f, 0.12f); break;
            default: S(0, 0.2f, 0, 1, 0.35f, 0.35f, cc); for (int j = 0; j < 8; j++) S(-0.4f + j * 0.11f, 0.35f, 0, 0.06f, 0.1f, 0.06f, shade(cc, 0.8f)); eye(0.42f, 0.3f, 0.08f, 0.07f); break;
            }
        }); } }
}

// ------------------------------------------------------------------ the convention center
static void genCon() {
    with(TH_CON, T_TOY);
    static const char* HERO[] = { "Captain Cosmos", "Laser Lad", "Mega Moth", "Professor Pickle", "Turbo Gran", "Night Possum", "Wonder Waffle", "Spud Knight", "Galaxy Gal", "The Mighty Meatball",
        "Agent Noodle", "Bubble Bandit", "Sir Sprinkles", "Thunder Toad", "Lady Lasagna", "Robo Rooster", "Space Cadet Sue", "Count Cuddles", "Doctor Disco", "Ninja Nana",
        "Cap'n Corndog", "Pixel Pete", "Kid Kaboom", "Madam Meteor", "The Purple Puffin", "Ultra Otter", "Super Sloth", "Captain Kazoo", "Baron Von Bubbles", "The Honkinator" };
    for (int i = 0; i < 30; i++) {
        HR h = hr(HERO[i]); Pers p; p.shirt = pal(h); p.pants = pal(h); p.hatC = pal(h); p.exC = pal(h); p.hat = h.i(10); p.extra = 1 + h.i(7); p.hair = CV[h.i(12)]; p.skin = h.p(0.2f) ? pal(h) : SKIN;
        std::string hero = HERO[i];
        with(TH_CON, T_CRITTER); def(NM("cosplayer as " + hero), 1.75f, F_WALK | F_FACEZ, S_CHEER, [=] { person(p); });
        with(TH_CON | TH_CITY | TH_PARK, T_BUILDING); def(NM("giant statue of " + hero), 12, F_FACEZ, S_THUD, [=] { B(0, 0.06f, 0, 0.8f, 0.12f, 0.8f, GREY); Pers q = p; q.tall = 1; person(q); });
        with(TH_CON, T_TOY);
        def(NM(hero + " cardboard cutout"), 1.8f, F_FACEZ, S_CRINKLE, [=] { Pers q = p; q.girth = 1; person(q); B(0, 0.5f, -0.18f, 0.7f, 1.0f, 0.02f, WHITE); });
        u32 c1 = p.shirt, c2 = p.exC;
        def(NM(hero + " comic book"), 0.26f, 0, S_CRINKLE, [=] { B(0, 0.01f, 0, 0.7f, 0.02f, 1, WHITE); B(0, 0.022f, 0, 0.65f, 0.01f, 0.95f, c1); B(0, 0.025f, -0.3f, 0.6f, 0.01f, 0.2f, c2); S(0, 0.03f, 0.1f, 0.3f, 0.02f, 0.3f, SKIN); });
        def(NM(hero + " lunchbox"), 0.25f, 0, S_CLANG, [=] { B(0, 0.35f, 0, 1, 0.7f, 0.45f, c1); B(0, 0.4f, 0.23f, 0.7f, 0.45f, 0.01f, c2); T(0, 0.75f, 0, 0.25f, 0.3f, 0.1f, INK, 90); eyes(0.4f, 0.24f, 0.1f, 0.08f); });
        def(NM(hero + " bobblehead"), 0.18f, F_BOB | F_FACEZ, S_BOING, [=] { Pers q = p; q.headS = 2.2f; q.tall = 0.6f; person(q); });
    }
    for (int s = 0; s < 6; s++) for (int ci = 0; ci < 6; ci++) { static const int SD[6] = { 4, 6, 8, 10, 12, 20 }; u32 c = CV[(ci * 2 + s) % 12]; int sides = SD[s]; std::string n = std::string(CN[(ci * 2 + s) % 12]) + " d" + std::to_string(sides);
        def(NM(n), 0.02f + sides * 0.0005f, 0, S_PLINK, [=] { if (sides == 6) B(0, 0.5f, 0, 1, 1, 1, c); else if (sides == 4) K(0, 0.4f, 0, 1, 0.9f, 1, c); else { S(0, 0.5f, 0, 1, 1, 1, c); for (int j = 0; j < sides / 2; j++) B(0, 0.5f, 0, 1.0f, 0.02f, 0.3f, shade(c, 0.8f), j * 37.0f, j * 53.0f, 0); } S(0, 1.0f, 0, 0.2f, 0.03f, 0.2f, WHITE); }); }
    static const char* GEAR[] = { "foam sword", "wizard hat", "game controller", "handheld console", "trading card pack", "plastic lightsword", "superhero cape", "cat ear headband", "lanyard", "convention badge",
        "poster tube", "tote bag", "keychain", "enamel pin", "sticker sheet", "art print", "plush pillow", "vinyl figure", "model kit", "retro cartridge" };
    for (int g = 0; g < 20; g++) for (int ci = 0; ci < 3; ci++) { u32 c = CV[(g * 5 + ci * 3) % 12]; int k = g; std::string n = std::string(CN[(g * 5 + ci * 3) % 12]) + " " + GEAR[g];
        def(NM(n), k == 0 || k == 5 ? 0.8f : k == 6 ? 1.0f : k == 10 ? 0.8f : 0.15f, 0, S_POP, [=] {
            switch (k) {
            case 0: case 5: C(0, 0.04f, 0, 0.08f, 0.8f, 0.08f, c, 0, 0, 90); C(-0.45f, 0.04f, 0, 0.1f, 0.2f, 0.1f, INK, 0, 0, 90); B(-0.33f, 0.04f, 0, 0.04f, 0.06f, 0.25f, GREY); break;
            case 1: K(0, 0.5f, 0, 0.6f, 1, 0.6f, c); C(0, 0.04f, 0, 1, 0.06f, 1, c); for (int j = 0; j < 4; j++) S(cosf(j * 1.6f) * 0.2f, 0.3f + j * 0.12f, sinf(j * 1.6f) * 0.2f, 0.07f, 0.07f, 0.07f, 0xFFE14D); break;
            case 2: S(0, 0.15f, 0, 1, 0.3f, 0.6f, c); S(-0.35f, 0.12f, 0.2f, 0.35f, 0.25f, 0.35f, c); S(0.35f, 0.12f, 0.2f, 0.35f, 0.25f, 0.35f, c); for (int j = 0; j < 4; j++) S(0.25f + (j & 1) * 0.1f, 0.3f, -0.05f + (j / 2) * 0.1f, 0.06f, 0.04f, 0.06f, PALETTE[j]); B(-0.25f, 0.3f, 0, 0.18f, 0.03f, 0.06f, INK); B(-0.25f, 0.3f, 0, 0.06f, 0.03f, 0.18f, INK); break;
            case 3: B(0, 0.08f, 0, 1, 0.15f, 0.5f, c); B(0, 0.16f, 0, 0.45f, 0.02f, 0.38f, 0x5AC8FF); eyes(0.18f, 0.05f, 0.08f, 0.06f); break;
            case 4: B(0, 0.05f, 0, 0.7f, 0.1f, 1, c); B(0, 0.11f, 0, 0.5f, 0.02f, 0.6f, WHITE); S(0, 0.12f, 0, 0.2f, 0.02f, 0.2f, 0xFFE14D); break;
            case 6: B(0, 0.02f, 0, 1, 0.04f, 0.8f, c); C(0, 0.04f, -0.4f, 0.3f, 0.05f, 0.1f, GOLD); break;
            case 7: T(0, 0.5f, 0, 1, 0.4f, 1, INK, 90); for (int s = -1; s <= 1; s += 2) K(s * 0.3f, 0.95f, 0, 0.25f, 0.3f, 0.06f, c, 0, 0, s * -20.0f); break;
            case 8: T(0, 0.5f, 0, 0.6f, 2, 0.3f, c, 90); B(0, 0.05f, 0, 0.3f, 0.4f, 0.02f, WHITE); break;
            case 9: B(0, 0.5f, 0, 0.7f, 1, 0.03f, WHITE); B(0, 0.85f, 0.02f, 0.7f, 0.25f, 0.01f, c); S(0, 0.5f, 0.02f, 0.3f, 0.3f, 0.01f, 0xFFE14D); break;
            case 10: C(0, 0.05f, 0, 0.1f, 1, 0.1f, c, 0, 0, 90); break;
            case 11: B(0, 0.4f, 0, 0.8f, 0.8f, 0.1f, c); T(0, 0.85f, 0, 0.5f, 0.6f, 0.1f, c, 90); S(0, 0.4f, 0.06f, 0.3f, 0.3f, 0.02f, WHITE); break;
            case 12: T(0, 0.5f, 0, 0.4f, 0.3f, 0.4f, GREY, 90); S(0, 0.25f, 0, 0.35f, 0.35f, 0.2f, c); eyes(0.3f, 0.1f, 0.06f, 0.06f); break;
            case 13: C(0, 0.05f, 0, 1, 0.1f, 1, c, 0, 0, 0); S(0, 0.1f, 0, 0.5f, 0.05f, 0.5f, WHITE); eyes(0.12f, 0.1f, 0.15f, 0.12f); break;
            case 14: B(0, 0.01f, 0, 0.75f, 0.02f, 1, WHITE); for (int j = 0; j < 6; j++) C(-0.2f + (j & 1) * 0.4f, 0.025f, -0.3f + (j / 2) * 0.3f, 0.25f, 0.01f, 0.25f, PALETTE[(j + k) % NPAL]); break;
            case 15: B(0, 0.5f, 0, 0.8f, 1, 0.02f, WHITE); B(0, 0.5f, 0.015f, 0.65f, 0.85f, 0.01f, c); S(0, 0.55f, 0.02f, 0.3f, 0.3f, 0.01f, 0xFFE14D); break;
            case 16: S(0, 0.25f, 0, 1, 0.5f, 0.8f, c); eyes(0.35f, 0.3f, 0.15f, 0.15f); break;
            case 17: C(0, 0.35f, 0, 0.6f, 0.7f, 0.5f, c); S(0, 0.95f, 0, 0.9f, 0.7f, 0.8f, c); eye(-0.2f, 0.95f, 0.38f, 0.2f); eye(0.2f, 0.95f, 0.38f, 0.22f); break;
            case 18: B(0, 0.03f, 0, 1, 0.06f, 0.7f, GREY); for (int j = 0; j < 8; j++) B(-0.35f + (j % 4) * 0.23f, 0.08f, -0.15f + (j / 4) * 0.3f, 0.15f, 0.04f, 0.2f, c); break;
            default: B(0, 0.25f, 0, 1, 0.5f, 0.15f, c); B(0, 0.55f, 0, 0.9f, 0.1f, 0.12f, GREY); B(0, 0.3f, 0.08f, 0.7f, 0.3f, 0.01f, WHITE); break;
            }
        }); }
    with(TH_CON, T_BUILDING);
    for (int i = 0; i < 12; i++) { u32 c = CV[i]; def(NM(std::string(CN[i]) + " merch booth"), 4, 0, S_THUD, [=] { B(0, 0.5f, 0, 3, 1, 1, c); B(0, 1.02f, 0, 3.05f, 0.05f, 1.05f, WHITE); for (int j = 0; j < 4; j++) B(-1.5f + j * 1.0f, 1.25f, -0.45f, 0.06f, 2.5f, 0.06f, GREY); B(0, 2.6f, -0.45f, 3.1f, 0.6f, 0.08f, c); B(0, 2.6f, -0.4f, 2.4f, 0.35f, 0.02f, WHITE); for (int j = 0; j < 6; j++) S(-1.2f + j * 0.48f, 1.15f, 0.1f, 0.2f, 0.25f, 0.2f, PALETTE[(j + i) % NPAL]); eyes(2.6f, -0.35f, 0.6f, 0.2f); }); }
    static const char* MS[] = { "giant mech", "mascot bear suit", "arcade cabinet", "claw machine", "vending machine", "photo booth", "stage", "jumbo screen" };
    for (int m = 0; m < 8; m++) for (int ci = 0; ci < 3; ci++) { int k = m; u32 c = CV[(m * 3 + ci * 4) % 12]; float sz = k == 0 ? 15 : k == 6 ? 12 : k == 7 ? 8 : k == 1 ? 2.2f : 2;
        def(NM(std::string(CN[(m * 3 + ci * 4) % 12]) + " " + MS[m]), sz, k == 1 ? F_WALK | F_FACEZ : 0, k == 0 ? S_BEEP : S_THUD, [=] {
            switch (k) {
            case 0: { HR hh(strHash("mech") + ci); robot(hh, c, GREY); break; }
            case 1: { Pers p; p.skin = c; p.shirt = c; p.pants = c; p.hair = c; p.hat = 6; p.hatC = c; p.headS = 1.8f; p.girth = 1.4f; person(p); break; }
            case 2: B(0, 0.9f, 0, 0.7f, 1.8f, 0.7f, c); B(0, 1.35f, 0.33f, 0.55f, 0.45f, 0.06f, INK); B(0, 1.35f, 0.37f, 0.48f, 0.38f, 0.01f, 0x5AE0A0); B(0, 0.95f, 0.4f, 0.65f, 0.08f, 0.3f, c); C(-0.1f, 1.05f, 0.42f, 0.04f, 0.12f, 0.04f, INK); S(-0.1f, 1.12f, 0.42f, 0.07f, 0.07f, 0.07f, 0xFF4A4A); eyes(1.35f, 0.38f, 0.1f, 0.08f); break;
            case 3: B(0, 0.4f, 0, 0.8f, 0.8f, 0.8f, c); B(0, 1.25f, 0, 0.78f, 0.9f, 0.78f, 0xD0F0FF); B(0, 1.75f, 0, 0.82f, 0.1f, 0.82f, c); C(0, 1.55f, 0, 0.02f, 0.3f, 0.02f, GREY); for (int j = 0; j < 6; j++) S(-0.25f + (j % 3) * 0.25f, 0.92f, -0.15f + (j / 3) * 0.3f, 0.2f, 0.2f, 0.2f, PALETTE[j]); break;
            case 4: B(0, 0.9f, 0, 0.9f, 1.8f, 0.7f, c); B(-0.1f, 1.0f, 0.35f, 0.6f, 1.3f, 0.02f, 0xD0F0FF); for (int j = 0; j < 12; j++) B(-0.32f + (j % 4) * 0.15f, 0.55f + (j / 4) * 0.4f, 0.25f, 0.1f, 0.2f, 0.1f, PALETTE[j % NPAL]); eyes(1.5f, 0.37f, 0.2f, 0.08f); break;
            case 5: B(0, 1.0f, 0, 1.2f, 2, 1.2f, c); B(0.3f, 0.9f, 0.6f, 0.5f, 1.6f, 0.02f, 0xFF4A4A); B(-0.3f, 1.6f, 0.6f, 0.4f, 0.3f, 0.02f, WHITE); break;
            case 6: B(0, 0.6f, 0, 12, 1.2f, 6, 0x5A4A6A); B(0, 4, -3, 12, 6, 0.3f, c); for (int j = 0; j < 6; j++) C(-5 + j * 2.0f, 1.3f, 2.5f, 0.6f, 0.2f, 0.6f, PALETTE[j], 30, 0, 0); break;
            default: B(0, 4, 0, 8, 4.5f, 0.4f, INK); B(0, 4, 0.21f, 7.4f, 4, 0.05f, 0x5AC8FF); C(0, 1, 0, 0.5f, 2, 0.5f, GREY); eye(-1.5f, 4.5f, 0.3f, 0.9f); eye(1.5f, 4.5f, 0.3f, 1.0f); break;
            }
        }); }
}

// ------------------------------------------------------------------ farm
static void genFarm() {
    with(TH_FARM, T_CRITTER);
    struct FA { const char* n; u32 body, head, snout, ear; int ears; float len, leg, neck, hs; int spots; u32 spotC; int tail, horns; float sz; int snd; int fl; };
    static const FA A[] = {
        {"holstein cow",WHITE,WHITE,0xFFA8C0,WHITE,0,1.3f,0.5f,0,1,6,INK,1,1,2.2f,S_MOO,F_WALK},{"brown cow",0xA0663A,0xA0663A,0xFFC0A0,0xA0663A,0,1.3f,0.5f,0,1,2,WHITE,1,1,2.2f,S_MOO,F_WALK},
        {"highland cow",0xD07A30,0xD07A30,0xFFC0A0,0xD07A30,0,1.2f,0.4f,0,1.1f,0,0,1,2,2.0f,S_MOO,F_WALK},{"spotted pig",0xFFC0D0,0xFFC0D0,0xFF9AB0,0xFF9AB0,1,1.1f,0.3f,0,1,4,INK,3,0,1.0f,S_OINK,F_WALK},
        {"mud pig",0xC09070,0xFFA8C0,0xFF9AB0,0xFF9AB0,1,1.1f,0.3f,0,1,3,0x7A5030,3,0,1.0f,S_OINK,F_WALK},{"black sheep",0x3A3448,INK,0x3A3448,INK,3,1,0.35f,0,0.8f,0,0,0,0,1.2f,S_BAA,F_WALK},
        {"fluffy sheep",WHITE,INK,INK,INK,3,1,0.35f,0,0.8f,0,0,0,0,1.2f,S_BAA,F_WALK},{"billy goat",0xE8E0D0,0xE8E0D0,0xE8E0D0,0xE8E0D0,3,1,0.5f,0.15f,0.9f,0,0,1,1,1.2f,S_BAA,F_WALK},
        {"pygmy goat",0x8A6A4A,0x8A6A4A,WHITE,0x8A6A4A,3,0.9f,0.35f,0.1f,0.9f,2,WHITE,1,1,0.8f,S_BAA,F_WALK},{"chestnut horse",0xA0582A,0xA0582A,0xA0582A,0x6A3010,1,1.4f,0.8f,0.4f,0.9f,0,0,2,0,2.4f,S_YELP,F_WALK},
        {"white horse",WHITE,WHITE,WHITE,0xE0E0E8,1,1.4f,0.8f,0.4f,0.9f,0,0,2,0,2.4f,S_YELP,F_WALK},{"pony",0xD8B080,0xD8B080,0xD8B080,0xFFF0D0,1,1.1f,0.5f,0.3f,1,0,0,2,0,1.3f,S_YELP,F_WALK},
        {"donkey",0x9A9AA8,0x9A9AA8,WHITE,0x9A9AA8,2,1.2f,0.6f,0.2f,1,0,0,1,0,1.6f,S_YELP,F_WALK},{"llama",0xF0E0C0,0xF0E0C0,0xF0E0C0,0xF0E0C0,1,1,0.7f,0.9f,0.8f,0,0,2,0,2.0f,S_BAA,F_WALK},
        {"alpaca",0xFFE8F0,0xFFE8F0,0xFFE8F0,0xFFE8F0,1,0.9f,0.5f,0.6f,0.9f,0,0,2,0,1.6f,S_BAA,F_WALK},{"barn cat",0xFF9A3D,0xFF9A3D,WHITE,0xFF9A3D,1,1,0.3f,0,1.1f,3,WHITE,1,0,0.5f,S_MEOW,F_WALK},
        {"farm dog",0xA0663A,0xA0663A,WHITE,0x6A3A1A,3,1.1f,0.4f,0,1.1f,2,WHITE,1,0,0.8f,S_BARK,F_WALK},{"bunny",WHITE,WHITE,0xFFA8C0,WHITE,2,0.8f,0.15f,0,1.2f,0,0,2,0,0.3f,S_POP,F_WALK | F_HOP},
        {"brown bunny",0xA0663A,0xA0663A,0xFFC0A0,0xA0663A,2,0.8f,0.15f,0,1.2f,0,0,2,0,0.3f,S_POP,F_WALK | F_HOP},{"field mouse",0xA08A70,0xA08A70,0xFFA8C0,0xFFA8C0,0,0.8f,0.1f,0,1.1f,0,0,1,0,0.1f,S_POP,F_WALK} };
    for (const FA& a : A) { Quad q; q.body = a.body; q.head = a.head; q.snout = a.snout; q.ear = a.ear; q.ears = a.ears; q.len = a.len; q.leg = a.leg; q.neck = a.neck; q.headS = a.hs; q.spots = a.spots; q.spotC = a.spotC; q.tail = a.tail; q.horns = a.horns; q.fluff = (strstr(a.n, "sheep") || strstr(a.n, "alpaca") || strstr(a.n, "highland")) ? 0.25f : 0;
        def(a.n, a.sz, a.fl, a.snd, [=] { quadruped(q); if (q.fluff > 0) for (int j = 0; j < 8; j++) S(cosf(j * 0.785f) * q.len * 0.35f, q.leg + 0.4f + sinf(j * 1.6f) * 0.1f, sinf(j * 0.785f) * 0.3f, 0.35f, 0.35f, 0.35f, q.body); }); }
    struct BD { const char* n; u32 c; float sz; int crest; };
    static const BD BDS[] = { {"hen",0xFFFFFF,0.4f,0},{"brown hen",0xB0703A,0.4f,0},{"rooster",0xFF7A30,0.6f,1},{"farm duck",WHITE,0.5f,2},{"mallard",0x3A8A4A,0.5f,2},{"honking goose",0xF4F4F4,0.8f,3},{"turkey",0x8A5A3A,0.9f,4},{"chick",0xFFE14D,0.1f,0} };
    for (const BD& b : BDS) { BD bb = b; def(b.n, b.sz, F_WALK, b.crest == 3 ? S_HONK : b.crest == 2 ? S_QUACK : S_QUACK, [=] {
        S(0, 0.45f, 0, 0.6f, 0.5f, 0.45f, bb.c); float nk = bb.crest == 3 ? 0.35f : 0; if (nk > 0) C(0.25f, 0.75f, 0, 0.12f, 0.5f, 0.12f, bb.c, 0, 0, -15);
        S(0.25f, 0.8f + nk, 0, 0.3f, 0.3f, 0.28f, bb.crest == 2 && bb.c != WHITE ? 0x2A7A3A : bb.c);
        if (bb.crest == 2 || bb.crest == 3) B(0.45f, 0.78f + nk, 0, 0.2f, 0.06f, 0.14f, 0xFF9A3D); else K(0.42f, 0.8f + nk, 0, 0.07f, 0.12f, 0.07f, 0xFF9A3D, 0, 0, -90);
        if (bb.crest <= 1) B(0.25f, 0.98f + nk, 0, 0.15f, 0.12f, 0.04f, 0xFF3A3A);
        if (bb.crest == 1) for (int j = 0; j < 4; j++) S(-0.35f, 0.7f + j * 0.05f, 0, 0.12f, 0.45f, 0.06f, PALETTE[(j * 3) % NPAL], 0, 0, 20 + j * 12.0f);
        if (bb.crest == 4) for (int j = 0; j < 7; j++) S(-0.3f, 0.75f, 0, 0.15f, 0.7f, 0.06f, j & 1 ? 0x6A3A1A : 0xC08A4A, 0, 0, -60 + j * 20.0f);
        eye(0.35f, 0.86f + nk, 0.1f, 0.07f); eye(0.35f, 0.86f + nk, -0.1f, 0.07f);
        C(0.05f, 0.1f, 0.08f, 0.04f, 0.25f, 0.04f, 0xFF9A3D); C(0.05f, 0.1f, -0.08f, 0.04f, 0.25f, 0.04f, 0xFF9A3D); S(-0.3f, 0.55f, 0, 0.2f, 0.3f, 0.12f, bb.c, 0, 0, 30);
    }); }
    with(TH_FARM, T_STUFF);
    struct FT { const char* n; int k; float sz; };
    static const FT FTS[] = { {"pitchfork",0,1.4f},{"shovel",1,1.3f},{"rake",2,1.5f},{"wheelbarrow",3,1.4f},{"milk can",4,0.6f},{"hay bale",5,1.2f},{"round hay bale",6,1.6f},{"egg basket",7,0.35f},{"apple crate",8,0.6f},{"grain sack",9,0.8f},
        {"water trough",10,2},{"scarecrow",11,2},{"farm gate",12,3},{"chicken coop",13,3},{"grain silo",14,12},{"farmhouse",15,10},{"greenhouse",16,6},{"water tower",17,15},{"combine harvester",18,8},{"hay wagon",19,5},{"pickup truck",20,5},{"duck pond sign",21,1.5f} };
    for (const FT& f : FTS) for (int v = 0; v < (f.k >= 11 ? 3 : 1); v++) { int k = f.k; u32 c = v == 0 ? (k == 14 ? 0xC8C8D8 : k == 18 ? 0x4CC060 : 0xE04A40) : CV[(v * 4 + k) % 12]; std::string n = v == 0 ? f.n : std::string(CN[(v * 4 + k) % 12]) + " " + f.n;
        if (k >= 13) with(TH_FARM, k >= 18 || k == 20 ? T_VEHICLE : T_BUILDING);
        def(NM(n), f.sz, 0, k >= 13 ? S_THUD : S_CLANG, [=] {
            switch (k) {
            case 0: C(0, 0.06f, 0, 0.06f, 1, 0.06f, WOOD, 0, 0, 90); for (int j = 0; j < 3; j++) C(0.55f, 0.06f, -0.06f + j * 0.06f, 0.02f, 0.2f, 0.02f, GREY, 0, 0, 90); break;
            case 1: C(0, 0.06f, 0, 0.06f, 0.9f, 0.06f, WOOD, 0, 0, 90); B(0.55f, 0.06f, 0, 0.25f, 0.03f, 0.2f, GREY); break;
            case 2: C(0, 0.06f, 0, 0.05f, 1, 0.05f, WOOD, 0, 0, 90); B(0.52f, 0.06f, 0, 0.04f, 0.04f, 0.4f, GREY); for (int j = 0; j < 8; j++) B(0.56f, 0.04f, -0.18f + j * 0.05f, 0.08f, 0.02f, 0.01f, GREY); break;
            case 3: B(0.1f, 0.45f, 0, 0.8f, 0.35f, 0.55f, c, 0, 0, -8); wheel(0.5f, 0.15f, 0, 0.15f, 0.08f); C(-0.4f, 0.4f, 0.2f, 0.04f, 0.6f, 0.04f, WOOD, 0, 0, 70); C(-0.4f, 0.4f, -0.2f, 0.04f, 0.6f, 0.04f, WOOD, 0, 0, 70); eyes(0.5f, 0.28f, 0.1f, 0.08f); break;
            case 4: C(0, 0.35f, 0, 0.5f, 0.7f, 0.5f, GREY); C(0, 0.75f, 0, 0.3f, 0.15f, 0.3f, GREY); C(0, 0.85f, 0, 0.35f, 0.06f, 0.35f, shade(GREY, 0.8f)); eyes(0.45f, 0.25f, 0.1f, 0.08f); break;
            case 5: B(0, 0.3f, 0, 1, 0.6f, 0.6f, 0xF0D060); B(0, 0.3f, 0, 1.01f, 0.05f, 0.61f, 0xC0A040); eyes(0.35f, 0.31f, 0.15f, 0.1f); break;
            case 6: C(0, 0.5f, 0, 1, 1, 1, 0xF0D060, 90); T(0, 0.5f, 0, 0.8f, 1.2f, 0.8f, 0xD8B850, 90); eyes(0.55f, 0.52f, 0.15f, 0.12f); break;
            case 7: C(0, 0.2f, 0, 1, 0.4f, 1, WOOD); T(0, 0.6f, 0, 0.9f, 0.6f, 0.15f, WOOD, 90); for (int j = 0; j < 5; j++) S(cosf(j * 1.25f) * 0.25f, 0.42f, sinf(j * 1.25f) * 0.25f, 0.2f, 0.28f, 0.2f, 0xFFF4DC); break;
            case 8: B(0, 0.25f, 0, 1, 0.5f, 0.7f, WOOD); for (int j = 0; j < 8; j++) S(-0.3f + (j % 4) * 0.2f, 0.5f, -0.15f + (j / 4) * 0.3f, 0.22f, 0.22f, 0.22f, 0xFF3A4A); break;
            case 9: S(0, 0.35f, 0, 0.7f, 0.7f, 0.5f, 0xE8D8B0); C(0, 0.75f, 0, 0.3f, 0.15f, 0.25f, 0xE8D8B0); B(0, 0.4f, 0.24f, 0.3f, 0.2f, 0.02f, 0x8A5A30); break;
            case 10: B(0, 0.2f, 0, 1, 0.4f, 0.4f, GREY); B(0, 0.38f, 0, 0.92f, 0.02f, 0.32f, 0x5AC8FF); break;
            case 11: { Pers p; p.shirt = c; p.pants = 0x5A7BFF; p.hat = 1; p.hatC = 0xE8C060; p.skin = 0xF0D8A0; p.hair = 0xF0D060; person(p); C(0, 0.5f, -0.05f, 0.05f, 1, 0.05f, WOOD); B(0, 0.75f, -0.06f, 0.9f, 0.05f, 0.05f, WOOD); break; }
            case 12: for (int j = 0; j < 5; j++) B(0, 0.15f + j * 0.18f, 0, 1, 0.08f, 0.04f, c == 0xE04A40 ? WOOD : c); B(-0.5f, 0.5f, 0, 0.08f, 1, 0.08f, WOOD); B(0.5f, 0.5f, 0, 0.08f, 1, 0.08f, WOOD); B(0, 0.5f, 0, 1.1f, 0.06f, 0.04f, WOOD, 0, 0, 30); break;
            case 13: B(0, 0.45f, 0, 1, 0.6f, 0.7f, c); B(0, 0.85f, 0.2f, 1.05f, 0.05f, 0.45f, WOOD, -30); B(0, 0.85f, -0.2f, 1.05f, 0.05f, 0.45f, WOOD, 30); for (int j = 0; j < 4; j++) C((j & 1) ? 0.4f : -0.4f, 0.08f, (j & 2) ? 0.3f : -0.3f, 0.06f, 0.16f, 0.06f, WOOD); B(0.2f, 0.45f, 0.36f, 0.2f, 0.25f, 0.01f, INK); break;
            case 14: C(0, 0.45f, 0, 0.35f, 0.9f, 0.35f, c); S(0, 0.9f, 0, 0.36f, 0.25f, 0.36f, shade(c, 0.9f)); for (int j = 0; j < 5; j++) T(0, 0.1f + j * 0.18f, 0, 0.36f, 0.1f, 0.36f, shade(c, 0.85f)); eyes(0.7f, 0.17f, 0.05f, 0.04f); break;
            case 15: B(0, 0.25f, 0, 1, 0.5f, 0.6f, c == 0xE04A40 ? 0xFFF4DC : c); B(0, 0.6f, 0.17f, 1.05f, 0.05f, 0.42f, 0x8A3A3A, -40); B(0, 0.6f, -0.17f, 1.05f, 0.05f, 0.42f, 0x8A3A3A, 40); B(0.3f, 0.8f, 0, 0.1f, 0.25f, 0.1f, 0x9A6A5A); for (int j = 0; j < 4; j++) B(-0.35f + j * 0.23f, 0.3f, 0.305f, 0.12f, 0.12f, 0.01f, 0x9AD8FF); B(0, 0.12f, 0.305f, 0.12f, 0.22f, 0.01f, WOOD); eyes(0.3f, 0.31f, 0.12f, 0.06f); break;
            case 16: B(0, 0.25f, 0, 1, 0.5f, 0.5f, 0xD0F4E0); B(0, 0.55f, 0.13f, 1.02f, 0.02f, 0.3f, 0xC0F0E0, -30); B(0, 0.55f, -0.13f, 1.02f, 0.02f, 0.3f, 0xC0F0E0, 30); for (int j = 0; j < 6; j++) S(-0.4f + j * 0.16f, 0.12f, 0, 0.12f, 0.2f, 0.12f, LEAF); break;
            case 17: for (int j = 0; j < 4; j++) C((j & 1) ? 0.2f : -0.2f, 0.35f, (j & 2) ? 0.2f : -0.2f, 0.04f, 0.7f, 0.04f, GREY); C(0, 0.8f, 0, 0.6f, 0.3f, 0.6f, c); K(0, 1.0f, 0, 0.65f, 0.15f, 0.65f, shade(c, 0.85f)); eyes(0.82f, 0.3f, 0.1f, 0.07f); break;
            case 18: B(0, 0.35f, 0, 0.7f, 0.45f, 0.45f, c); B(-0.1f, 0.68f, 0, 0.3f, 0.25f, 0.3f, 0x9AD8FF); C(0.45f, 0.2f, 0, 0.3f, 0.8f, 0.3f, 0xFFE14D, 90); wheel(-0.2f, 0.18f, 0.22f, 0.18f, 0.08f); wheel(-0.2f, 0.18f, -0.22f, 0.18f, 0.08f); eyes(0.68f, 0.18f, 0.08f, 0.06f); break;
            case 19: B(0, 0.3f, 0, 1, 0.12f, 0.5f, WOOD); for (int j = 0; j < 4; j++) B(-0.3f + (j & 1) * 0.55f, 0.5f + (j / 2) * 0.28f, 0, 0.45f, 0.28f, 0.45f, 0xF0D060); for (int j = 0; j < 2; j++) { wheel(-0.35f + j * 0.7f, 0.15f, 0.25f, 0.15f, 0.05f); wheel(-0.35f + j * 0.7f, 0.15f, -0.25f, 0.15f, 0.05f); } break;
            case 20: B(0.15f, 0.28f, 0, 0.75f, 0.22f, 0.38f, c); B(0.1f, 0.48f, 0, 0.3f, 0.2f, 0.36f, 0x9AD8FF); B(-0.3f, 0.35f, 0, 0.35f, 0.1f, 0.38f, c); for (int j = 0; j < 2; j++) { wheel(-0.25f + j * 0.55f, 0.12f, 0.2f, 0.12f, 0.06f); wheel(-0.25f + j * 0.55f, 0.12f, -0.2f, 0.12f, 0.06f); } eye(0.53f, 0.32f, 0.1f, 0.06f); eye(0.53f, 0.32f, -0.1f, 0.06f); break;
            default: C(0, 0.4f, 0, 0.06f, 0.8f, 0.06f, WOOD); B(0, 0.85f, 0, 0.7f, 0.35f, 0.04f, c); eyes(0.88f, 0.03f, 0.12f, 0.08f); break;
            }
        }); }
}

// ------------------------------------------------------------------ the neighborhood
static const char* GNOMES[12] = { "Gary", "Gertrude", "Gus", "Glenda", "Gilbert", "Gwen", "Grumbles", "Giggles", "Gordo", "Ginny", "Gaston", "Goober" };
static void house(HR& h, u32 wall, u32 roof, int style) {
    float w = 1, d = 0.75f, hh = style == 2 ? 0.95f : style == 4 ? 1.3f : 0.55f;
    B(0, hh * 0.5f, 0, w, hh, d, wall);
    if (style == 3) { B(0, hh + 0.3f, 0.2f, w * 1.05f, 0.05f, d * 0.75f, roof, -55); B(0, hh + 0.3f, -0.2f, w * 1.05f, 0.05f, d * 0.75f, roof, 55); }
    else if (style == 4) { B(0, hh + 0.03f, 0, w * 1.05f, 0.06f, d * 1.05f, roof); }
    else { B(0, hh + 0.17f, d * 0.24f, w * 1.08f, 0.05f, d * 0.62f, roof, -32); B(0, hh + 0.17f, -d * 0.24f, w * 1.08f, 0.05f, d * 0.62f, roof, 32); B(0, hh + 0.12f, 0, w * 0.98f, 0.25f, 0.02f, wall); }
    if (style == 5) { B(0.6f, 0.3f, 0, 0.35f, 0.6f, 0.6f, wall); B(0.6f, 0.62f, 0, 0.4f, 0.04f, 0.65f, roof); }
    int floors = style == 2 ? 2 : style == 4 ? 3 : 1;
    for (int f = 0; f < floors; f++) for (int i = 0; i < 3; i++) { if (f == 0 && i == 1) continue; B(-0.32f + i * 0.32f, 0.3f + f * 0.4f, d * 0.5f + 0.005f, 0.16f, 0.16f, 0.01f, 0x9AD8FF); B(-0.32f + i * 0.32f, 0.3f + f * 0.4f, d * 0.5f + 0.01f, 0.18f, 0.02f, 0.01f, WHITE); }
    B(0, 0.14f, d * 0.5f + 0.005f, 0.16f, 0.28f, 0.01f, shade(roof, 0.8f)); S(0.05f, 0.14f, d * 0.5f + 0.015f, 0.025f, 0.025f, 0.01f, GOLD);
    if (h.p(0.6f)) B(0.3f, hh + 0.35f, -0.1f, 0.1f, 0.3f, 0.1f, 0x9A6A5A);
    if (h.p(0.4f)) for (int i = 0; i < 4; i++) S(-0.45f + i * 0.3f, 0.06f, d * 0.55f, 0.18f, 0.12f, 0.1f, LEAF);
    eye(-0.32f, 0.3f + (floors - 1) * 0.4f, d * 0.5f + 0.02f, 0.06f); eye(0.32f, 0.3f + (floors - 1) * 0.4f, d * 0.5f + 0.02f, 0.06f);
}
static void car(int type, u32 c) {
    float L = type == 2 ? 1.1f : type == 5 ? 1.15f : 1, cabL = type == 1 ? 0.45f : type == 2 ? 0.8f : type == 3 ? 0.3f : type == 4 ? 0.4f : 0.5f, cabX = type == 3 ? 0.1f : type == 7 ? 0 : -0.05f;
    B(0, 0.22f, 0, L, 0.2f, 0.45f, c);
    if (type == 4) { B(-0.05f, 0.36f, 0, 0.35f, 0.08f, 0.42f, 0x9AD8FF); }
    else if (type == 7) { S(0, 0.32f, 0, 0.9f, 0.45f, 0.45f, c); S(0, 0.45f, 0, 0.45f, 0.25f, 0.42f, 0x9AD8FF); }
    else { B(cabX, 0.4f, 0, cabL, 0.18f, 0.42f, c); B(cabX, 0.41f, 0, cabL + 0.01f, 0.12f, 0.43f, 0x9AD8FF); }
    if (type == 3) B(-0.3f, 0.36f, 0, 0.35f, 0.08f, 0.43f, shade(c, 0.85f));
    if (type == 6) { B(0, 0.52f, 0, 0.5f, 0.04f, 0.4f, INK); B(0, 0.4f, 0, 0.3f, 0.3f, 0.02f, c); }
    for (int i = 0; i < 2; i++) { wheel(-L * 0.32f + i * L * 0.64f, 0.11f, 0.2f, 0.11f, 0.08f); wheel(-L * 0.32f + i * L * 0.64f, 0.11f, -0.2f, 0.11f, 0.08f); }
    eye(L * 0.5f, 0.25f, 0.13f, 0.07f); eye(L * 0.5f, 0.25f, -0.13f, 0.075f);
    B(L * 0.5f + 0.01f, 0.16f, 0, 0.02f, 0.04f, 0.3f, GREY);
}
static void genHood() {
    with(TH_HOOD, T_BUILDING);
    static const char* HS[] = { "cottage", "bungalow", "two-storey house", "a-frame house", "townhouse", "ranch house" };
    for (int s = 0; s < 6; s++) for (int ci = 0; ci < 12; ci++) { std::string n = std::string(CN[ci]) + " " + HS[s]; HR h = hr(n); u32 wall = mixc(CV[ci], WHITE, 0.35f), roof = h.p(0.5f) ? 0x8A3A3A : pal(h); int st = s; u32 seed = strHash(n.c_str());
        def(NM(n), s == 4 ? 12 : 9, 0, S_THUD, [=] { HR hh(seed); house(hh, wall, roof, st); }); }
    with(TH_HOOD | TH_CITY, T_VEHICLE);
    static const char* CT[] = { "hatchback", "sedan", "minivan", "station wagon", "convertible", "stretch car", "jeep", "bubble car" };
    for (int t = 0; t < 8; t++) for (int ci = 0; ci < 12; ci++) { u32 c = CV[ci]; int ty = t; def(NM(std::string(CN[ci]) + " " + CT[t]), t == 5 ? 6 : 4.2f, 0, S_HONK, [=] { car(ty, c); }); }
    with(TH_HOOD, T_STUFF);
    for (int i = 0; i < 12; i++) { const char* const* GN = GNOMES; HR h = hr(GN[i]); Pers p; p.shirt = pal(h); p.pants = pal(h); p.hat = 3; p.hatC = pal(h); p.hair = WHITE; p.hairK = 2; p.headS = 1.4f; p.girth = 1.3f; p.tall = 0.7f;
        def(NM(std::string(GN[i]) + " the garden gnome"), 0.4f, F_FACEZ, S_YELP, [=] { person(p); }); }
    struct LI { const char* n; int k; float sz; };
    static const LI LIS[] = { {"pink flamingo",0,0.8f},{"mailbox",1,1.2f},{"lawn sprinkler",2,0.2f},{"birdbath",3,0.9f},{"bird feeder",4,0.5f},{"bbq grill",5,1.1f},{"kiddie pool",6,1.8f},{"trampoline",7,3},{"swing set",8,2.5f},{"playground slide",9,2.5f},
        {"doghouse",10,1.2f},{"bicycle",11,1.7f},{"scooter",12,0.9f},{"skateboard",13,0.8f},{"red wagon",14,1},{"lawnmower",15,1},{"garden hose",16,0.6f},{"trash bin",17,1.1f},{"treehouse",18,6},{"picnic table",19,2},
        {"hammock",20,3},{"basketball hoop",21,3},{"lemonade stand",22,1.5f},{"tire swing",23,2.5f},{"sandbox",24,2},{"leaf pile",25,1.2f},{"snow shovel",26,1.3f},{"porch rocking chair",27,1} };
    for (const LI& l : LIS) for (int v = 0; v < (l.sz < 2 ? 4 : 2); v++) { int k = l.k; u32 c = CV[(v * 5 + k * 3) % 12]; std::string n = v == 0 ? l.n : std::string(CN[(v * 5 + k * 3) % 12]) + " " + l.n;
        def(NM(n), l.sz, 0, S_THUD, [=] {
            switch (k) {
            case 0: S(0, 0.6f, 0, 0.5f, 0.3f, 0.25f, v ? c : 0xFF7FB0); C(0.2f, 0.85f, 0, 0.06f, 0.5f, 0.06f, v ? c : 0xFF7FB0, 0, 0, -20); S(0.3f, 1.1f, 0, 0.15f, 0.12f, 0.12f, v ? c : 0xFF7FB0); K(0.42f, 1.05f, 0, 0.06f, 0.15f, 0.06f, INK, 0, 0, -120); C(0, 0.25f, 0.05f, 0.02f, 0.5f, 0.02f, INK); C(0, 0.25f, -0.05f, 0.02f, 0.5f, 0.02f, INK); eye(0.33f, 1.13f, 0.05f, 0.05f); break;
            case 1: C(0, 0.4f, 0, 0.08f, 0.8f, 0.08f, WOOD); B(0, 0.9f, 0, 0.45f, 0.25f, 0.25f, c); C(0, 1.02f, 0, 0.25f, 0.45f, 0.25f, c, 0, 0, 90); B(0.05f, 1.1f, 0.14f, 0.03f, 0.2f, 0.03f, 0xFF3A3A); eyes(0.95f, 0.13f, 0.07f, 0.05f); break;
            case 2: C(0, 0.1f, 0, 0.6f, 0.2f, 0.6f, c); C(0, 0.25f, 0, 0.1f, 0.15f, 0.1f, GREY); for (int j = 0; j < 6; j++) S(cosf(j) * 0.6f, 0.5f + j * 0.03f, sinf(j) * 0.6f, 0.08f, 0.08f, 0.08f, 0x9AD8FF); break;
            case 3: C(0, 0.35f, 0, 0.2f, 0.7f, 0.2f, 0xD0D0E0); C(0, 0.75f, 0, 0.8f, 0.1f, 0.8f, 0xD0D0E0); C(0, 0.8f, 0, 0.7f, 0.02f, 0.7f, 0x9AD8FF); break;
            case 4: C(0, 0.5f, 0, 0.3f, 0.5f, 0.3f, 0xD0F0FF); K(0, 0.85f, 0, 0.5f, 0.2f, 0.5f, c); C(0, 0.25f, 0, 0.45f, 0.04f, 0.45f, c); break;
            case 5: S(0, 0.75f, 0, 0.6f, 0.35f, 0.6f, INK); for (int j = 0; j < 3; j++) C(cosf(j * 2.1f) * 0.2f, 0.35f, sinf(j * 2.1f) * 0.2f, 0.04f, 0.7f, 0.04f, INK); S(0, 0.92f, 0, 0.1f, 0.06f, 0.1f, GREY); for (int j = 0; j < 3; j++) S(-0.1f + j * 0.1f, 0.88f, 0, 0.08f, 0.05f, 0.2f, 0x9A3A2A); break;
            case 6: C(0, 0.12f, 0, 1, 0.25f, 1, c); C(0, 0.2f, 0, 0.9f, 0.02f, 0.9f, 0x6EC8FF); S(0.2f, 0.24f, 0.1f, 0.08f, 0.06f, 0.08f, 0xFFD83A); break;
            case 7: C(0, 0.3f, 0, 1, 0.06f, 1, INK); T(0, 0.3f, 0, 1.05f, 0.25f, 1.05f, c); for (int j = 0; j < 6; j++) C(cosf(j * 1.05f) * 0.45f, 0.15f, sinf(j * 1.05f) * 0.45f, 0.04f, 0.3f, 0.04f, GREY); break;
            case 8: for (int s = -1; s <= 1; s += 2) { C(s * 0.5f, 0.4f, 0.15f, 0.04f, 0.9f, 0.04f, c, -15); C(s * 0.5f, 0.4f, -0.15f, 0.04f, 0.9f, 0.04f, c, 15); } C(0, 0.85f, 0, 0.04f, 1, 0.04f, c, 0, 0, 90); for (int j = 0; j < 2; j++) { B(-0.2f + j * 0.4f, 0.3f, 0, 0.18f, 0.03f, 0.12f, PALETTE[j]); C(-0.2f + j * 0.4f, 0.58f, 0, 0.01f, 0.52f, 0.01f, GREY); } break;
            case 9: B(-0.3f, 0.45f, 0, 0.3f, 0.9f, 0.3f, c); B(0.15f, 0.45f, 0, 0.9f, 0.04f, 0.3f, PALETTE[(k + 3) % NPAL], 0, 0, -40); for (int j = 0; j < 4; j++) B(-0.42f, 0.1f + j * 0.2f, 0, 0.05f, 0.03f, 0.3f, GREY); break;
            case 10: B(0, 0.3f, 0, 0.9f, 0.6f, 0.7f, c); B(0, 0.68f, 0.18f, 0.95f, 0.05f, 0.45f, 0x8A3A3A, -38); B(0, 0.68f, -0.18f, 0.95f, 0.05f, 0.45f, 0x8A3A3A, 38); S(0.45f, 0.22f, 0, 0.02f, 0.36f, 0.3f, INK); B(0.46f, 0.55f, 0, 0.02f, 0.1f, 0.3f, WHITE); break;
            case 11: wheel(-0.35f, 0.2f, 0, 0.2f, 0.04f); wheel(0.35f, 0.2f, 0, 0.2f, 0.04f); C(0, 0.3f, 0, 0.05f, 0.6f, 0.05f, c, 0, 0, 90); C(-0.1f, 0.4f, 0, 0.05f, 0.4f, 0.05f, c, 0, 0, 40); C(0.25f, 0.4f, 0, 0.05f, 0.35f, 0.05f, c, 0, 0, -20); B(-0.2f, 0.58f, 0, 0.18f, 0.04f, 0.08f, INK); C(0.3f, 0.6f, 0, 0.03f, 0.3f, 0.03f, INK, 90); break;
            case 12: wheel(-0.3f, 0.08f, 0, 0.08f, 0.04f); wheel(0.3f, 0.08f, 0, 0.08f, 0.04f); B(0, 0.1f, 0, 0.7f, 0.04f, 0.15f, c); C(0.3f, 0.45f, 0, 0.04f, 0.8f, 0.04f, GREY); C(0.3f, 0.85f, 0, 0.03f, 0.35f, 0.03f, INK, 90); break;
            case 13: B(0, 0.12f, 0, 1, 0.03f, 0.25f, c); for (int j = 0; j < 2; j++) { wheel(-0.32f + j * 0.64f, 0.04f, 0.09f, 0.04f, 0.04f); wheel(-0.32f + j * 0.64f, 0.04f, -0.09f, 0.04f, 0.04f); } break;
            case 14: B(0, 0.25f, 0, 0.8f, 0.2f, 0.45f, v ? c : 0xFF3A3A); for (int j = 0; j < 2; j++) { wheel(-0.3f + j * 0.6f, 0.1f, 0.22f, 0.1f, 0.04f); wheel(-0.3f + j * 0.6f, 0.1f, -0.22f, 0.1f, 0.04f); } C(0.55f, 0.35f, 0, 0.03f, 0.5f, 0.03f, INK, 0, 0, -60); break;
            case 15: B(0, 0.2f, 0, 0.5f, 0.25f, 0.45f, c); C(0, 0.4f, 0, 0.2f, 0.2f, 0.2f, INK); C(-0.45f, 0.5f, 0, 0.04f, 0.9f, 0.04f, GREY, 0, 0, 55); for (int j = 0; j < 2; j++) { wheel(-0.2f + j * 0.4f, 0.08f, 0.22f, 0.08f, 0.04f); wheel(-0.2f + j * 0.4f, 0.08f, -0.22f, 0.08f, 0.04f); } eyes(0.25f, 0.23f, 0.1f, 0.06f); break;
            case 16: for (int j = 0; j < 4; j++) T(0, 0.04f + j * 0.06f, 0, 1 - j * 0.05f, 0.4f, 1 - j * 0.05f, c); break;
            case 17: B(0, 0.45f, 0, 0.6f, 0.9f, 0.6f, c); B(0, 0.92f, 0.02f, 0.64f, 0.06f, 0.66f, shade(c, 0.8f)); wheel(-0.2f, 0.06f, -0.32f, 0.06f, 0.04f); wheel(0.2f, 0.06f, -0.32f, 0.06f, 0.04f); eyes(0.6f, 0.31f, 0.1f, 0.08f); break;
            case 18: C(0, 0.3f, 0, 0.18f, 0.6f, 0.18f, WOOD); for (int j = 0; j < 5; j++) S(cosf(j * 1.25f) * 0.3f, 0.75f + (j & 1) * 0.1f, sinf(j * 1.25f) * 0.3f, 0.45f, 0.4f, 0.45f, LEAF); B(0, 0.6f, 0, 0.45f, 0.3f, 0.4f, c); B(0, 0.8f, 0, 0.5f, 0.05f, 0.45f, 0x8A3A3A); B(0.22f, 0.6f, 0, 0.01f, 0.15f, 0.1f, INK); break;
            case 19: B(0, 0.4f, 0, 1, 0.05f, 0.45f, WOOD); for (int s = -1; s <= 1; s += 2) { B(0, 0.25f, s * 0.35f, 1, 0.04f, 0.15f, WOOD); B(s * 0.35f, 0.2f, 0, 0.05f, 0.4f, 0.8f, WOOD, s * 20.0f); } B(0, 0.43f, 0, 0.6f, 0.01f, 0.35f, 0xFF4A5A); break;
            case 20: for (int s = -1; s <= 1; s += 2) C(s * 0.45f, 0.4f, 0, 0.06f, 0.8f, 0.06f, WOOD); S(0, 0.35f, 0, 0.8f, 0.15f, 0.3f, c); break;
            case 21: C(0, 0.5f, 0, 0.04f, 1, 0.04f, GREY); B(0, 0.95f, 0, 0.3f, 0.2f, 0.02f, WHITE); T(0, 0.88f, 0.08f, 0.15f, 0.2f, 0.15f, 0xFF7A30); S(0.15f, 0.05f, 0.1f, 0.1f, 0.1f, 0.1f, 0xFF7A30); break;
            case 22: B(0, 0.35f, 0, 0.8f, 0.7f, 0.4f, WOOD); B(0, 0.72f, 0, 0.85f, 0.04f, 0.45f, c); for (int s = -1; s <= 1; s += 2) C(s * 0.38f, 0.95f, 0.18f, 0.03f, 0.5f, 0.03f, WOOD); B(0, 1.2f, 0.18f, 0.85f, 0.15f, 0.04f, WHITE); C(-0.2f, 0.82f, 0, 0.15f, 0.2f, 0.15f, 0xFFF07A); break;
            case 23: C(0, 0.6f, 0, 0.02f, 1, 0.02f, INK); T(0, 0.15f, 0, 0.5f, 0.6f, 0.5f, INK, 90); break;
            case 24: B(0, 0.08f, 0, 1, 0.16f, 1, WOOD); B(0, 0.12f, 0, 0.92f, 0.04f, 0.92f, 0xF4DCA0); S(0.2f, 0.18f, 0.2f, 0.2f, 0.15f, 0.2f, 0xF4DCA0); C(-0.2f, 0.18f, -0.1f, 0.12f, 0.12f, 0.12f, PALETTE[k % NPAL]); break;
            case 25: for (int j = 0; j < 9; j++) S(cosf(j * 0.7f) * 0.25f * (j > 0), 0.25f + (j == 0) * 0.15f, sinf(j * 0.7f) * 0.25f * (j > 0), 0.4f, 0.3f, 0.4f, PALETTE[(j * 5) % 3 + 5]); eyes(0.3f, 0.38f, 0.1f, 0.08f); break;
            case 26: C(0, 0.06f, 0, 0.05f, 1, 0.05f, WOOD, 0, 0, 90); B(0.55f, 0.06f, 0, 0.1f, 0.05f, 0.4f, c); break;
            default: B(0, 0.4f, 0, 0.5f, 0.05f, 0.5f, WOOD); B(0, 0.7f, -0.22f, 0.5f, 0.6f, 0.05f, WOOD); for (int s = -1; s <= 1; s += 2) C(s * 0.22f, 0.2f, 0, 0.04f, 0.4f, 0.04f, WOOD); T(0, 0.02f, 0, 0.6f, 0.1f, 1.2f, WOOD, 0, 90, 0); B(0, 0.42f, 0, 0.45f, 0.06f, 0.45f, c); break;
            }
        }); }
    with(TH_HOOD | TH_PARK | TH_CITY, T_CRITTER);
    struct DG { const char* n; u32 c, c2; int ears; float len, leg, hs; int spots; int tail; float sz; float fluff; };
    static const DG DGS[] = { {"corgi",0xFFA040,WHITE,1,1.3f,0.15f,1.1f,0,2,0.5f,0},{"poodle",0xFFE8F0,0xFFE8F0,3,1,0.5f,0.9f,0,2,0.6f,0.2f},{"dachshund",0x9A5020,0x9A5020,3,1.6f,0.15f,1,0,1,0.6f,0},
        {"dalmatian",WHITE,WHITE,3,1.2f,0.5f,1,8,1,0.8f,0},{"pug",0xE8C890,0xE8C890,0,0.9f,0.25f,1.2f,0,3,0.4f,0},{"husky",0xA0A8C0,WHITE,1,1.2f,0.45f,1,0,2,0.8f,0.1f},{"beagle",0xC08040,WHITE,3,1.1f,0.3f,1,2,1,0.5f,0},
        {"labrador",0xFFD890,0xFFD890,3,1.2f,0.45f,1,0,1,0.8f,0},{"chihuahua",0xE8C890,0xE8C890,1,0.8f,0.2f,1.3f,0,1,0.25f,0},{"great dane",0x7A7A8A,0x7A7A8A,3,1.3f,0.8f,0.9f,0,1,1.2f,0},
        {"bulldog",0xE8D0B0,WHITE,0,1,0.2f,1.3f,2,3,0.5f,0},{"shiba",0xFF9A3D,WHITE,1,1.1f,0.35f,1.1f,0,3,0.5f,0},{"sheepdog",0xE0E0E8,0x9A9AB0,4,1.1f,0.35f,1,3,2,0.7f,0.3f},{"terrier",0xC8B090,0xC8B090,1,1,0.3f,1,0,1,0.4f,0.1f},
        {"golden retriever",0xFFC060,0xFFC060,3,1.2f,0.45f,1,0,2,0.8f,0.1f},{"tabby cat",0xE0A060,0xE0A060,1,1,0.3f,1.1f,4,1,0.5f,0},{"tuxedo cat",INK,WHITE,1,1,0.3f,1.1f,0,1,0.5f,0},{"ginger cat",0xFF8A30,0xFF8A30,1,1,0.3f,1.1f,0,1,0.5f,0},
        {"siamese cat",0xF4E8D8,0x6A4A3A,1,1,0.3f,1.1f,0,1,0.5f,0},{"calico cat",WHITE,WHITE,1,1,0.3f,1.1f,5,1,0.5f,0},{"fluffy cat",0xC0C0D0,0xC0C0D0,1,1,0.3f,1.1f,0,2,0.5f,0.25f},{"squirrel",0xB0703A,0xB0703A,1,0.8f,0.15f,1,0,2,0.35f,0},
        {"raccoon",0x8A8A9A,WHITE,1,1,0.25f,1.1f,0,3,0.6f,0.1f},{"hedgehog",0x8A6A4A,0xE8D0B0,0,0.9f,0.1f,0.9f,0,0,0.25f,0.2f},{"skunk",INK,WHITE,0,1,0.2f,1,0,2,0.6f,0.1f} };
    for (const DG& g : DGS) { Quad q; q.body = g.c; q.head = g.c; q.snout = g.c2; q.ear = g.c == WHITE ? INK : shade(g.c, 0.8f); q.ears = g.ears; q.len = g.len; q.leg = g.leg; q.headS = g.hs; q.spots = g.spots; q.spotC = g.spots == 5 ? 0xFF9A3D : INK; q.tail = g.tail; q.fluff = g.fluff;
        bool cat = strstr(g.n, "cat") != 0; def(g.n, g.sz, F_WALK, cat ? S_MEOW : (strstr(g.n, "squirrel") || strstr(g.n, "hedgehog") || strstr(g.n, "raccoon") || strstr(g.n, "skunk")) ? S_POP : S_BARK, [=] { quadruped(q); }); }
    struct KD { const char* n; int hat, extra; float tall; };
    static const KD KDS[] = { {"kid with a balloon",1,0,0.75f},{"kid in a cape",0,1,0.75f},{"kid on a pogo stick",1,0,0.75f},{"toddler",0,0,0.55f},{"mail carrier",1,2,1},{"jogger",0,0,1},{"dog walker",1,0,1},{"gardener",9,8,1},
        {"grandpa",2,0,0.95f},{"grandma",0,8,0.9f},{"ice cream truck driver",9,8,1},{"paper delivery kid",1,2,0.8f},{"neighbor with a leaf blower",4,2,1},{"mom with a stroller",0,0,1},{"dad at the grill",9,8,1},{"birthday kid",3,0,0.75f} };
    for (const KD& k : KDS) { HR h = hr(k.n); Pers p; p.shirt = pal(h); p.pants = pal(h); p.hat = k.hat; p.hatC = pal(h); p.extra = k.extra; p.exC = pal(h); p.tall = k.tall; p.hair = CV[h.i(12)]; p.hairK = h.i(3); p.headS = k.tall < 0.8f ? 1.2f : 1;
        def(k.n, 1.7f * k.tall, F_WALK | F_FACEZ, S_CHEER, [=] { person(p); }); }
}

// ------------------------------------------------------------------ dinosaur museum
static void dino(int plan, u32 c, u32 c2, bool bones) {
    u32 b = bones ? 0xF4EEDC : c;
    auto blob = [&](float x, float y, float z, float sx, float sy, float sz, float rz) { if (bones) { S(x, y, z, sx * 0.25f, sy * 0.25f, sz * 0.25f, b, 0, 0, rz); } else S(x, y, z, sx, sy, sz, b, 0, 0, rz); };
    switch (plan) {
    case 0: // long-neck
        blob(0, 1.0f, 0, 1.4f, 0.8f, 0.7f, 0); for (int i = 0; i < 6; i++) blob(0.6f + i * 0.15f, 1.2f + i * 0.22f, 0, 0.25f, 0.25f, 0.25f, 0); blob(1.5f, 2.55f, 0, 0.4f, 0.25f, 0.25f, 0);
        for (int i = 0; i < 6; i++) blob(-0.7f - i * 0.2f, 0.95f - i * 0.1f, 0, 0.3f - i * 0.03f, 0.3f - i * 0.03f, 0.3f - i * 0.03f, 0); for (int i = 0; i < 4; i++) C((i & 1) ? 0.45f : -0.45f, 0.4f, (i & 2) ? 0.22f : -0.22f, bones ? 0.06f : 0.25f, 0.8f, bones ? 0.06f : 0.25f, b); break;
    case 1: // two legs, big head
        blob(0, 1.1f, 0, 1.0f, 0.75f, 0.6f, -15); blob(0.6f, 1.55f, 0, 0.7f, 0.5f, 0.45f, 0); for (int i = 0; i < 6; i++) blob(-0.6f - i * 0.2f, 1.0f - i * 0.08f, 0, 0.3f - i * 0.04f, 0.3f - i * 0.04f, 0.3f - i * 0.04f, 0);
        for (int s = -1; s <= 1; s += 2) { C(0, 0.5f, s * 0.2f, bones ? 0.06f : 0.25f, 1, bones ? 0.06f : 0.25f, b); B(0.1f, 0.05f, s * 0.2f, 0.35f, 0.1f, 0.2f, b); C(0.4f, 1.0f, s * 0.2f, 0.05f, 0.3f, 0.05f, b, 0, 0, 40); }
        if (!bones) for (int i = 0; i < 4; i++) K(0.75f + i * 0.06f, 1.38f, 0.15f, 0.04f, 0.08f, 0.04f, WHITE, 180); break;
    case 2: // frill and horns
        blob(0, 0.75f, 0, 1.3f, 0.75f, 0.75f, 0); blob(0.75f, 0.8f, 0, 0.5f, 0.45f, 0.45f, 0); C(0.55f, 1.0f, 0, 0.9f, 0.08f, 0.9f, bones ? b : c2, 0, 0, 70);
        K(0.95f, 1.05f, 0.12f, 0.08f, 0.35f, 0.08f, WHITE, 0, 0, -50); K(0.95f, 1.05f, -0.12f, 0.08f, 0.35f, 0.08f, WHITE, 0, 0, -50); K(1.0f, 0.85f, 0, 0.08f, 0.2f, 0.08f, WHITE, 0, 0, -80);
        for (int i = 0; i < 4; i++) C((i & 1) ? 0.4f : -0.4f, 0.25f, (i & 2) ? 0.28f : -0.28f, bones ? 0.06f : 0.25f, 0.5f, bones ? 0.06f : 0.25f, b); blob(-0.8f, 0.7f, 0, 0.6f, 0.25f, 0.25f, 0); break;
    case 3: // back plates
        blob(0, 0.75f, 0, 1.4f, 0.7f, 0.65f, 0); blob(0.85f, 0.55f, 0, 0.35f, 0.25f, 0.25f, 0); for (int i = 0; i < 6; i++) K(-0.5f + i * 0.2f, 1.15f, 0, 0.3f, 0.35f, 0.06f, bones ? b : c2);
        for (int i = 0; i < 4; i++) blob(-0.8f - i * 0.18f, 0.7f - i * 0.05f, 0, 0.3f, 0.25f, 0.25f, 0); for (int i = 0; i < 4; i++) K(-1.4f, 0.75f, (i & 1) ? 0.1f : -0.1f, 0.05f, 0.25f, 0.05f, WHITE, (i & 1) ? -40.0f : 40.0f);
        for (int i = 0; i < 4; i++) C((i & 1) ? 0.45f : -0.45f, 0.25f, (i & 2) ? 0.25f : -0.25f, bones ? 0.06f : 0.22f, 0.5f, bones ? 0.06f : 0.22f, b); break;
    case 4: // armour and club
        blob(0, 0.55f, 0, 1.4f, 0.55f, 0.9f, 0); for (int i = 0; i < 8; i++) K(-0.5f + (i % 4) * 0.33f, 0.82f, (i / 4 - 0.5f) * 0.4f, 0.12f, 0.15f, 0.12f, bones ? b : c2); blob(0.8f, 0.5f, 0, 0.35f, 0.3f, 0.35f, 0);
        for (int i = 0; i < 4; i++) blob(-0.8f - i * 0.18f, 0.5f, 0, 0.18f, 0.18f, 0.18f, 0); S(-1.55f, 0.5f, 0, 0.35f, 0.25f, 0.35f, bones ? b : c2);
        for (int i = 0; i < 4; i++) C((i & 1) ? 0.45f : -0.45f, 0.2f, (i & 2) ? 0.3f : -0.3f, bones ? 0.06f : 0.22f, 0.4f, bones ? 0.06f : 0.22f, b); break;
    case 5: // crested duckbill
        blob(0, 1.0f, 0, 1.1f, 0.7f, 0.6f, -10); blob(0.65f, 1.6f, 0, 0.45f, 0.35f, 0.35f, 0); K(0.5f, 1.9f, 0, 0.12f, 0.6f, 0.12f, bones ? b : c2, 0, 0, 60); S(0.9f, 1.55f, 0, 0.3f, 0.12f, 0.25f, bones ? b : c2);
        blob(0.4f, 1.3f, 0, 0.25f, 0.4f, 0.25f, -30); for (int i = 0; i < 5; i++) blob(-0.6f - i * 0.2f, 0.95f - i * 0.08f, 0, 0.28f, 0.28f, 0.28f, 0);
        for (int s = -1; s <= 1; s += 2) C(0, 0.45f, s * 0.2f, bones ? 0.06f : 0.22f, 0.9f, bones ? 0.06f : 0.22f, b); break;
    default: // flyer
        blob(0, 0.6f, 0, 0.6f, 0.35f, 0.3f, 0); blob(0.45f, 0.75f, 0, 0.4f, 0.22f, 0.2f, 0); K(0.75f, 0.75f, 0, 0.12f, 0.5f, 0.08f, bones ? b : c2, 0, 0, -90); K(0.3f, 0.9f, 0, 0.08f, 0.3f, 0.05f, bones ? b : c2, 0, 0, 60);
        for (int s = -1; s <= 1; s += 2) B(0, 0.65f, s * 0.7f, 0.5f, 0.03f, 1.2f, bones ? b : c2, s * -10.0f, 0, 0); break;
    }
    if (bones) { for (int i = 0; i < 4; i++) T(-0.2f + i * 0.15f, plan == 4 ? 0.5f : plan == 2 || plan == 3 ? 0.7f : 0.95f, 0, 0.35f, 0.6f, 0.5f, b, 0, 90, 0); C(0, 0.04f, 0, 1.6f, 0.08f, 0.8f, 0x5A4A6A); }
    float ex = plan == 0 ? 1.55f : plan == 1 ? 0.75f : plan == 2 ? 0.85f : plan == 3 ? 0.9f : plan == 4 ? 0.9f : plan == 5 ? 0.75f : 0.5f, ey = plan == 0 ? 2.62f : plan == 1 ? 1.65f : plan == 2 ? 0.9f : plan == 3 ? 0.6f : plan == 4 ? 0.58f : plan == 5 ? 1.68f : 0.8f;
    eye(ex, ey, 0.14f, 0.11f); eye(ex, ey, -0.14f, 0.11f);
}
static void genDino() {
    with(TH_DINO, T_CRITTER);
    struct DN { const char* n; int plan; u32 c, c2; float sz; };
    static const DN DNS[] = { {"tyrannosaurus",1,0x5AA060,0x3A7A40,12},{"triceratops",2,0x8A9AC0,0xC0A0E0,9},{"stegosaurus",3,0x7AB060,0xFF8A50,9},{"brachiosaurus",0,0x8AB0D0,0x5A80A0,25},{"velociraptor",1,0xC09060,0x8A5A30,2},
        {"ankylosaurus",4,0xA08A6A,0x6A5A4A,7},{"parasaurolophus",5,0x6AB0A0,0xFF7A5A,10},{"pterodactyl",6,0xB08AC0,0x8A6AA0,6},{"spinosaurus",1,0x9A7A5A,0xFF6A3A,15},{"diplodocus",0,0xA0C080,0x7A9A60,26},
        {"iguanodon",5,0x7AA070,0x5A8050,10},{"pachycephalosaurus",1,0xD0A070,0x9A6A3A,4.5f},{"allosaurus",1,0xC07A50,0x8A4A30,9},{"dilophosaurus",1,0x9AC070,0xFF5A8A,6},{"compsognathus",1,0x9AD08A,0x5A9A4A,1},
        {"apatosaurus",0,0x9A9AC0,0x7A7AA0,22},{"styracosaurus",2,0xD09A70,0xFF9A3D,5.5f},{"protoceratops",2,0xE0C090,0xC0A070,2},{"gallimimus",1,0xE0B080,0xA07A50,6},{"carnotaurus",1,0xC05A4A,0x8A3A2A,8},
        {"therizinosaurus",1,0xC0A0D0,0x8A6AA0,10},{"edmontosaurus",5,0x8AA0B0,0x6A8090,12},{"kentrosaurus",3,0xD0B060,0x8A6A30,4.5f},{"quetzalcoatlus",6,0x8AB0E0,0xFF5A5A,11},{"maiasaura",5,0x9AC0A0,0x6A9A70,9} };
    for (const DN& d : DNS) { DN dd = d; std::string nm = d.n;
        with(TH_DINO, T_BUILDING); def(NM(nm + " skeleton"), d.sz, 0, S_CLANG, [=] { dino(dd.plan, dd.c, dd.c2, true); });
        with(TH_DINO | TH_PARK, T_BUILDING); def(NM(nm + " statue"), d.sz * 0.6f, 0, S_ROAR, [=] { dino(dd.plan, dd.c, dd.c2, false); C(0, 0.03f, 0, 2.2f, 0.06f, 1.2f, GREY); });
        with(TH_DINO | TH_TOY, T_TOY); def(NM(nm + " plush"), 0.3f, 0, S_SQUISH, [=] { dino(dd.plan, mixc(dd.c, WHITE, 0.3f), dd.c2, false); });
        with(TH_DINO, T_CRITTER); def(NM("baby " + nm), d.sz * 0.08f, F_WALK, S_ROAR, [=] { dino(dd.plan, mixc(dd.c, 0xFFE0A0, 0.3f), dd.c2, false); });
        with(TH_DINO, T_STUFF); def(NM(nm + " egg"), 0.2f + d.sz * 0.01f, 0, S_POP, [=] { S(0, 0.6f, 0, 0.8f, 1.2f, 0.8f, mixc(dd.c, WHITE, 0.5f)); for (int j = 0; j < 6; j++) S(cosf(j * 1.05f) * 0.35f, 0.4f + (j & 1) * 0.4f, sinf(j * 1.05f) * 0.35f, 0.15f, 0.15f, 0.05f, dd.c2); eyes(0.75f, 0.36f, 0.12f, 0.12f); });
    }
    with(TH_DINO, T_STUFF);
    struct MI { const char* n; int k; float sz; int fl; };
    static const MI MIS[] = { {"woolly mammoth",0,4,F_WALK},{"sabertooth cat",1,2,F_WALK},{"giant sloth",2,4,F_WALK},{"dodo",3,0.8f,F_WALK},{"ammonite fossil",4,0.3f,0},{"trilobite fossil",5,0.1f,0},{"big bone",6,1,0},
        {"meteorite",7,1.5f,0},{"cave painting",8,3,0},{"amber with a bug",9,0.08f,0},{"display case",10,2,0},{"museum guard",11,1.8f,F_WALK | F_FACEZ},{"museum bench",12,2,0},{"info plaque",13,1.2f,0},
        {"velvet rope",14,2,0},{"tour group leader",15,1.8f,F_WALK | F_FACEZ},{"school kid",16,1.2f,F_WALK | F_FACEZ},{"paleontologist",17,1.8f,F_WALK | F_FACEZ},{"dino snow globe",18,0.12f,0},{"volcano diorama",19,2,0},
        {"moon rock",20,0.3f,0},{"knight armor",21,1.9f,F_FACEZ},{"mummy case",22,2,F_FACEZ},{"totem of ducks",23,5,0},{"giant geode",24,1.5f,0} };
    for (const MI& m : MIS) { int k = m.k; HR h = hr(m.n); u32 c = pal(h); if (k <= 3 || k == 11 || (k >= 15 && k <= 17)) with(TH_DINO, T_CRITTER); else with(TH_DINO, T_STUFF);
        def(m.n, m.sz, m.fl, k <= 2 ? S_ROAR : k == 3 ? S_HONK : k >= 15 && k <= 17 ? S_CHEER : S_CLANG, [=] {
            switch (k) {
            case 0: { Quad q; q.body = 0x9A6A4A; q.head = 0x9A6A4A; q.snout = 0x9A6A4A; q.ear = 0x8A5A3A; q.ears = 3; q.len = 1.3f; q.leg = 0.55f; q.headS = 1.2f; q.fluff = 0.25f; quadruped(q); C(1.15f, 0.6f, 0, 0.12f, 0.8f, 0.12f, 0x9A6A4A, 0, 0, -10); T(1.1f, 0.9f, 0.2f, 0.5f, 0.6f, 0.5f, WHITE, 90); T(1.1f, 0.9f, -0.2f, 0.5f, 0.6f, 0.5f, WHITE, 90); break; }
            case 1: { Quad q; q.body = 0xE0A050; q.head = 0xE0A050; q.snout = 0xF4E0C0; q.ear = 0xC08030; q.ears = 0; q.len = 1.2f; q.leg = 0.45f; quadruped(q); K(0.98f, 0.82f, 0.08f, 0.05f, 0.35f, 0.05f, WHITE, 180); K(0.98f, 0.82f, -0.08f, 0.05f, 0.35f, 0.05f, WHITE, 180); break; }
            case 2: { Quad q; q.body = 0x8A6A4A; q.head = 0x9A7A5A; q.snout = 0xC0A080; q.ear = 0x8A6A4A; q.ears = 4; q.len = 1.2f; q.leg = 0.6f; q.headS = 0.9f; q.fluff = 0.3f; q.tail = 1; quadruped(q); break; }
            case 3: S(0, 0.4f, 0, 0.7f, 0.6f, 0.55f, 0x8A8AB0); C(0.25f, 0.7f, 0, 0.15f, 0.4f, 0.15f, 0x8A8AB0, 0, 0, -20); S(0.35f, 0.95f, 0, 0.3f, 0.28f, 0.25f, 0x8A8AB0); K(0.55f, 0.92f, 0, 0.12f, 0.25f, 0.14f, 0xE0C080, 0, 0, -100); eye(0.4f, 1.0f, 0.08f, 0.07f); eye(0.4f, 1.0f, -0.08f, 0.07f); for (int s = -1; s <= 1; s += 2) C(0, 0.1f, s * 0.1f, 0.06f, 0.25f, 0.06f, 0xFFD040); S(-0.35f, 0.55f, 0, 0.2f, 0.2f, 0.2f, WHITE); break;
            case 4: for (int j = 0; j < 5; j++) T(0, 0.15f, 0, 1 - j * 0.18f, 0.6f, 1 - j * 0.18f, j & 1 ? 0xC0A080 : 0xA08060); break;
            case 5: S(0, 0.15f, 0, 0.6f, 0.25f, 1, 0x8A7A6A); for (int j = 0; j < 7; j++) B(0, 0.25f, -0.35f + j * 0.12f, 0.62f, 0.04f, 0.04f, 0x6A5A4A); eyes(0.25f, 0.45f, 0.12f, 0.08f); break;
            case 6: C(0, 0.12f, 0, 0.12f, 0.8f, 0.12f, 0xF4EEDC, 0, 0, 90); for (int s = -1; s <= 1; s += 2) { S(s * 0.45f, 0.12f, 0.08f, 0.2f, 0.2f, 0.2f, 0xF4EEDC); S(s * 0.45f, 0.12f, -0.08f, 0.2f, 0.2f, 0.2f, 0xF4EEDC); } break;
            case 7: S(0, 0.4f, 0, 1, 0.8f, 0.9f, 0x5A5060); for (int j = 0; j < 6; j++) S(cosf(j) * 0.35f, 0.5f + sinf(j * 2) * 0.2f, sinf(j) * 0.35f, 0.25f, 0.2f, 0.25f, 0x4A4050); eyes(0.55f, 0.42f, 0.12f, 0.12f); break;
            case 8: B(0, 0.5f, 0, 1, 1, 0.1f, 0xE0C8A0); for (int j = 0; j < 5; j++) { Quad q; (void)q; S(-0.3f + j * 0.15f, 0.4f + (j & 1) * 0.15f, 0.06f, 0.12f, 0.06f, 0.01f, 0x9A3A2A); } S(0.2f, 0.75f, 0.06f, 0.15f, 0.15f, 0.01f, 0xFF9A3D); break;
            case 9: S(0, 0.4f, 0, 1, 0.8f, 0.7f, 0xFFB030); S(0, 0.4f, 0, 0.4f, 0.2f, 0.2f, INK); break;
            case 10: B(0, 0.4f, 0, 1, 0.8f, 0.6f, WOOD); B(0, 1.0f, 0, 0.95f, 0.5f, 0.55f, 0xD0F0FF); S(0, 0.95f, 0, 0.3f, 0.3f, 0.3f, c); break;
            case 11: case 15: case 16: case 17: { Pers p; p.shirt = k == 11 ? 0x3A4A7A : k == 17 ? 0xC0A070 : c; p.pants = k == 17 ? 0x8A7A5A : 0x3A3A58; p.hat = k == 11 ? 1 : k == 17 ? 9 : 0; p.hatC = k == 11 ? 0x3A4A7A : 0xE8D8A0; p.extra = k == 15 ? 6 : k == 16 ? 2 : 0; p.exC = pal(*const_cast<HR*>(&h)); p.tall = k == 16 ? 0.7f : 1; p.headS = k == 16 ? 1.2f : 1; person(p); break; }
            case 12: B(0, 0.4f, 0, 1, 0.08f, 0.3f, WOOD); for (int s = -1; s <= 1; s += 2) B(s * 0.4f, 0.2f, 0, 0.06f, 0.4f, 0.3f, INK); break;
            case 13: C(0, 0.4f, 0, 0.06f, 0.8f, 0.06f, GOLD); B(0, 0.85f, 0, 0.6f, 0.35f, 0.04f, 0x3A4A5A, -20); for (int j = 0; j < 3; j++) B(0, 0.8f + j * 0.08f, 0.03f, 0.45f, 0.02f, 0.01f, WHITE, -20); break;
            case 14: for (int s = -1; s <= 1; s += 2) { C(s * 0.45f, 0.4f, 0, 0.08f, 0.8f, 0.08f, GOLD); S(s * 0.45f, 0.82f, 0, 0.1f, 0.1f, 0.1f, GOLD); } C(0, 0.7f, 0, 0.06f, 0.9f, 0.06f, 0xC02040, 0, 0, 90); break;
            case 18: C(0, 0.12f, 0, 0.8f, 0.24f, 0.8f, WOOD); S(0, 0.6f, 0, 0.8f, 0.8f, 0.8f, 0xE0F4FF); S(0, 0.55f, 0, 0.3f, 0.35f, 0.2f, 0x5AA060); break;
            case 19: B(0, 0.4f, 0, 1, 0.8f, 0.7f, WOOD); K(0, 1.1f, 0, 0.7f, 0.6f, 0.5f, 0x8A6A5A); C(0, 1.42f, 0, 0.15f, 0.06f, 0.15f, 0xFF5A2A); for (int j = 0; j < 4; j++) S(-0.3f + j * 0.2f, 0.85f, 0.1f, 0.08f, 0.08f, 0.08f, LEAF); break;
            case 20: S(0, 0.4f, 0, 1, 0.75f, 0.85f, 0x9A9AA8); for (int j = 0; j < 4; j++) S(cosf(j) * 0.3f, 0.6f, sinf(j) * 0.3f, 0.2f, 0.06f, 0.2f, 0x7A7A88); eyes(0.45f, 0.38f, 0.12f, 0.1f); break;
            case 21: { Pers p; p.skin = 0xC8C8D8; p.shirt = 0xC8C8D8; p.pants = 0xA8A8B8; p.hair = 0xC8C8D8; p.hat = 4; p.hatC = 0xC8C8D8; p.extra = 6; p.exC = GREY; person(p); break; }
            case 22: S(0, 0.5f, 0, 0.5f, 1, 0.3f, GOLD); S(0, 0.82f, 0.05f, 0.35f, 0.3f, 0.25f, 0x3A6AC0); B(0, 0.5f, 0.15f, 0.25f, 0.05f, 0.02f, 0x3A6AC0); eyes(0.83f, 0.18f, 0.07f, 0.06f); break;
            case 23: for (int j = 0; j < 4; j++) { C(0, 0.12f + j * 0.25f, 0, 0.3f, 0.25f, 0.3f, PALETTE[j * 3 % NPAL]); B(0.17f, 0.12f + j * 0.25f, 0, 0.12f, 0.05f, 0.1f, 0xFF9A3D); eye(0.1f, 0.17f + j * 0.25f, 0.08f, 0.05f); eye(0.1f, 0.17f + j * 0.25f, -0.08f, 0.05f); } break;
            default: S(0, 0.4f, 0, 1, 0.8f, 1, 0x8A7A9A); for (int j = 0; j < 8; j++) K(cosf(j * 0.785f) * 0.2f, 0.5f, sinf(j * 0.785f) * 0.2f, 0.12f, 0.3f, 0.12f, 0xC080FF, sinf(j * 0.785f) * 50, 0, -cosf(j * 0.785f) * 50); break;
            }
        }); }
}

// ------------------------------------------------------------------ beach
static void genBeach() {
    with(TH_BEACH, T_STUFF);
    struct BI { const char* n; int k; float sz; };
    static const BI BIS[] = { {"beach chair",0,1},{"sand bucket",1,0.25f},{"sand spade",2,0.3f},{"sandcastle",3,0.5f},{"surfboard",4,2.2f},{"bodyboard",5,1},{"cooler",6,0.6f},{"flip flop",7,0.28f},{"sunglasses",8,0.15f},{"sun hat",9,0.4f},
        {"sunscreen",10,0.18f},{"swim ring",11,0.9f},{"inflatable flamingo",12,1.5f},{"inflatable crocodile",13,1.8f},{"beach hut",14,3},{"lifeguard tower",15,4},{"jet ski",16,3},{"ice cream cart",17,2},{"palm tree",18,8},{"seagull",19,0.5f},
        {"message in a bottle",20,0.3f},{"snorkel mask",21,0.25f},{"beach towel",22,1.6f},{"giant sandcastle",23,6},{"banana boat",24,5} };
    for (const BI& b : BIS) for (int v = 0; v < (b.k == 18 || b.k == 19 || b.k == 23 ? 1 : 5); v++) { int k = b.k; u32 c = CV[(v * 7 + k * 3) % 12]; std::string n = v == 0 ? b.n : std::string(CN[(v * 7 + k * 3) % 12]) + " " + b.n;
        if (k == 19) with(TH_BEACH | TH_SEA | TH_CITY, T_CRITTER); else if (k == 18) with(TH_BEACH, T_NATURE); else if (k == 16 || k == 24) with(TH_BEACH, T_VEHICLE); else with(TH_BEACH, k == 14 || k == 15 || k == 23 ? T_BUILDING : T_STUFF);
        def(NM(n), b.sz, k == 19 ? F_FLY : (k == 11 || k == 12 || k == 13 || k == 20) ? F_BOB : 0, k == 19 ? S_HONK : k == 11 || k == 12 || k == 13 ? S_SQUISH : S_THUD, [=] {
            switch (k) {
            case 0: B(0, 0.25f, 0, 0.5f, 0.04f, 0.6f, c, 0, 0, 0); B(-0.3f, 0.55f, 0, 0.04f, 0.6f, 0.6f, c, 0, 0, 25); for (int s = -1; s <= 1; s += 2) { C(0.1f, 0.12f, s * 0.3f, 0.03f, 0.3f, 0.03f, WOOD, 0, 0, 20); C(-0.2f, 0.12f, s * 0.3f, 0.03f, 0.3f, 0.03f, WOOD, 0, 0, -20); } for (int j = 0; j < 3; j++) B(-0.3f, 0.55f, -0.2f + j * 0.2f, 0.05f, 0.58f, 0.06f, WHITE, 0, 0, 25); break;
            case 1: K(0, 0.4f, 0, 0.9f, 0.8f, 0.9f, c, 180); C(0, 0.82f, 0, 0.95f, 0.06f, 0.95f, shade(c, 0.85f)); T(0, 0.85f, 0, 0.9f, 0.1f, 0.9f, INK, 90); eyes(0.45f, 0.45f, 0.13f, 0.11f); break;
            case 2: C(0, 0.06f, 0, 0.06f, 0.7f, 0.06f, c, 0, 0, 90); B(0.45f, 0.05f, 0, 0.3f, 0.04f, 0.25f, c); break;
            case 3: for (int j = 0; j < 4; j++) { C((j & 1) ? 0.3f : -0.3f, 0.3f, (j & 2) ? 0.3f : -0.3f, 0.25f, 0.6f, 0.25f, 0xF4DCA0); K((j & 1) ? 0.3f : -0.3f, 0.7f, (j & 2) ? 0.3f : -0.3f, 0.28f, 0.2f, 0.28f, 0xE8C890); } B(0, 0.2f, 0, 0.6f, 0.4f, 0.6f, 0xF4DCA0); B(0, 0.85f, 0, 0.02f, 0.3f, 0.02f, WOOD); B(0.06f, 0.95f, 0, 0.12f, 0.08f, 0.01f, c); eyes(0.25f, 0.31f, 0.1f, 0.07f); break;
            case 4: S(0, 0.05f, 0, 1, 0.06f, 0.26f, c); S(0, 0.06f, 0, 0.9f, 0.06f, 0.03f, WHITE); K(-0.4f, 0, 0, 0.05f, 0.08f, 0.05f, c, 180); break;
            case 5: B(0, 0.04f, 0, 1, 0.06f, 0.5f, c); B(0.3f, 0.06f, 0, 0.3f, 0.02f, 0.5f, WHITE); break;
            case 6: B(0, 0.25f, 0, 1, 0.5f, 0.6f, c); B(0, 0.55f, 0, 1.02f, 0.1f, 0.62f, WHITE); T(0, 0.62f, 0, 0.4f, 0.3f, 0.2f, WHITE, 90); eyes(0.3f, 0.31f, 0.15f, 0.1f); break;
            case 7: S(0, 0.03f, 0, 1, 0.06f, 0.4f, c); for (int s = -1; s <= 1; s += 2) C(0.15f, 0.08f, s * 0.08f, 0.03f, 0.25f, 0.03f, shade(c, 0.7f), s * 60.0f, 0, 50); break;
            case 8: for (int s = -1; s <= 1; s += 2) C(s * 0.22f, 0.15f, 0, 0.38f, 0.05f, 0.3f, INK, 90); B(0, 0.18f, 0, 0.1f, 0.04f, 0.03f, c); for (int s = -1; s <= 1; s += 2) B(s * 0.45f, 0.18f, -0.3f, 0.03f, 0.04f, 0.6f, c); break;
            case 9: C(0, 0.05f, 0, 1, 0.04f, 1, c); S(0, 0.15f, 0, 0.5f, 0.35f, 0.5f, c); C(0, 0.12f, 0, 0.52f, 0.06f, 0.52f, WHITE); break;
            case 10: bottle3(0.5f, 1, c, WHITE, 0xFFE14D, true); break;
            case 11: T(0, 0.15f, 0, 1, 1.4f, 1, c); for (int j = 0; j < 4; j++) B(cosf(j * 1.57f) * 0.36f, 0.15f, sinf(j * 1.57f) * 0.36f, 0.12f, 0.31f, 0.3f, WHITE, 0, -j * 90.0f, 0); break;
            case 12: case 13: { u32 cc = k == 12 ? (v ? c : 0xFF8AC0) : (v ? c : 0x5ACA5A); if (k == 12) { T(0, 0.2f, 0, 1, 1.3f, 0.8f, cc); C(0.35f, 0.6f, 0, 0.12f, 0.8f, 0.12f, cc, 0, 0, -10); S(0.4f, 1.0f, 0, 0.25f, 0.2f, 0.2f, cc); K(0.55f, 0.95f, 0, 0.08f, 0.2f, 0.08f, INK, 0, 0, -110); eye(0.45f, 1.05f, 0.08f, 0.07f); } else { S(0, 0.15f, 0, 1, 0.3f, 0.3f, cc); S(0.55f, 0.15f, 0, 0.35f, 0.15f, 0.2f, cc); for (int j = 0; j < 6; j++) K(-0.3f + j * 0.12f, 0.3f, 0, 0.06f, 0.08f, 0.06f, shade(cc, 0.8f)); eye(0.4f, 0.3f, 0.08f, 0.07f); eye(0.4f, 0.3f, -0.08f, 0.07f); for (int j = 0; j < 4; j++) K(0.62f, 0.13f, -0.06f + j * 0.04f, 0.02f, 0.04f, 0.02f, WHITE, 180); } break; }
            case 14: B(0, 0.4f, 0, 0.8f, 0.8f, 0.7f, WHITE); for (int j = 0; j < 4; j++) B(-0.3f + j * 0.2f, 0.4f, 0.355f, 0.1f, 0.8f, 0.01f, c); B(0, 0.95f, 0.15f, 0.9f, 0.04f, 0.45f, c, -30); B(0, 0.95f, -0.15f, 0.9f, 0.04f, 0.45f, c, 30); B(0, 0.3f, 0.36f, 0.2f, 0.4f, 0.01f, WOOD); eyes(0.6f, 0.37f, 0.15f, 0.07f); break;
            case 15: for (int j = 0; j < 4; j++) C((j & 1) ? 0.2f : -0.2f, 0.35f, (j & 2) ? 0.2f : -0.2f, 0.05f, 0.7f, 0.05f, WOOD); B(0, 0.72f, 0, 0.5f, 0.05f, 0.5f, WOOD); B(0, 0.85f, 0, 0.5f, 0.25f, 0.5f, c); B(0, 1.05f, 0, 0.6f, 0.04f, 0.6f, WHITE); C(0.2f, 1.2f, 0.2f, 0.02f, 0.3f, 0.02f, WOOD); B(0.25f, 1.32f, 0.2f, 0.1f, 0.06f, 0.01f, 0xFF4A4A); for (int j = 0; j < 4; j++) B(0, 0.12f + j * 0.15f, 0.28f, 0.2f, 0.03f, 0.05f, WOOD); break;
            case 16: S(0, 0.2f, 0, 1, 0.3f, 0.4f, c); B(-0.1f, 0.35f, 0, 0.35f, 0.12f, 0.2f, INK); C(0.15f, 0.45f, 0, 0.03f, 0.3f, 0.03f, GREY, 90); eye(0.45f, 0.3f, 0.1f, 0.06f); eye(0.45f, 0.3f, -0.1f, 0.06f); break;
            case 17: B(0, 0.4f, 0, 0.8f, 0.5f, 0.45f, WHITE); C(0, 1.0f, 0, 0.04f, 0.8f, 0.04f, GREY); K(0, 1.35f, 0, 1, 0.25f, 1, c); wheel(-0.25f, 0.12f, 0.22f, 0.12f, 0.04f); wheel(-0.25f, 0.12f, -0.22f, 0.12f, 0.04f); K(0.3f, 0.75f, 0, 0.12f, 0.25f, 0.12f, 0xE8B070, 180); S(0.3f, 0.92f, 0, 0.14f, 0.12f, 0.14f, 0xFF8AC0); eyes(0.45f, 0.23f, 0.12f, 0.08f); break;
            case 18: for (int j = 0; j < 6; j++) C(0.05f * j, 0.1f + j * 0.16f, 0, 0.12f - j * 0.008f, 0.17f, 0.12f - j * 0.008f, j & 1 ? WOOD : shade(WOOD, 0.85f), 0, 0, -5); for (int j = 0; j < 6; j++) S(0.3f + cosf(j * 1.05f) * 0.3f, 1.0f, sinf(j * 1.05f) * 0.3f, 0.6f, 0.06f, 0.2f, LEAF, 0, -j * 60.0f, -20); for (int j = 0; j < 3; j++) S(0.28f + cosf(j * 2.1f) * 0.06f, 0.94f, sinf(j * 2.1f) * 0.06f, 0.1f, 0.1f, 0.1f, 0x8A5A30); eyes(0.92f, 0.1f, 0.05f, 0.05f); break;
            case 19: S(0, 0.35f, 0, 0.6f, 0.3f, 0.3f, WHITE); S(0.28f, 0.45f, 0, 0.22f, 0.2f, 0.2f, WHITE); K(0.42f, 0.44f, 0, 0.06f, 0.15f, 0.06f, 0xFFD040, 0, 0, -90); for (int s = -1; s <= 1; s += 2) B(-0.05f, 0.45f, s * 0.35f, 0.35f, 0.02f, 0.5f, GREY, s * 15.0f, 0, 0); eye(0.32f, 0.5f, 0.08f, 0.05f); eye(0.32f, 0.5f, -0.08f, 0.05f); break;
            case 20: bottle3(0.4f, 1, 0xC8F0D0, 0x8A5A30, 0xFFF4DC, false); B(0, 0.4f, 0, 0.15f, 0.3f, 0.02f, 0xFFF4DC); break;
            case 21: for (int s = -1; s <= 1; s += 2) C(s * 0.2f, 0.2f, 0.1f, 0.35f, 0.1f, 0.3f, 0x9AD8FF, 90); B(0, 0.2f, 0, 0.8f, 0.4f, 0.12f, c); C(0.4f, 0.5f, 0, 0.06f, 0.6f, 0.06f, 0xFF9A3D); break;
            case 22: B(0, 0.01f, 0, 1, 0.02f, 0.55f, c); for (int j = 0; j < 4; j++) B(-0.3f + j * 0.2f, 0.022f, 0, 0.08f, 0.01f, 0.55f, WHITE); break;
            case 23: for (int j = 0; j < 4; j++) { C((j & 1) ? 0.3f : -0.3f, 0.4f, (j & 2) ? 0.3f : -0.3f, 0.25f, 0.8f, 0.25f, 0xF4DCA0); K((j & 1) ? 0.3f : -0.3f, 0.9f, (j & 2) ? 0.3f : -0.3f, 0.3f, 0.25f, 0.3f, 0xE8C890); } B(0, 0.35f, 0, 0.6f, 0.7f, 0.6f, 0xF4DCA0); C(0, 0.9f, 0, 0.3f, 0.5f, 0.3f, 0xF4DCA0); K(0, 1.25f, 0, 0.35f, 0.2f, 0.35f, 0xE8C890); B(0, 0.2f, 0.305f, 0.15f, 0.25f, 0.01f, 0x8A6A4A); eyes(0.95f, 0.15f, 0.06f, 0.05f); break;
            default: for (int j = 0; j < 3; j++) S(-0.6f + j * 0.6f, 0.2f, 0, 0.6f, 0.35f, 0.35f, v ? c : 0xFFE14D); S(0.8f, 0.3f, 0, 0.3f, 0.3f, 0.3f, v ? c : 0xFFE14D); eye(0.9f, 0.4f, 0.08f, 0.07f); eye(0.9f, 0.4f, -0.08f, 0.07f); break;
            }
        }); }
}

// ------------------------------------------------------------------ theme park
static void genPark() {
    with(TH_PARK, T_BUILDING);
    struct RI { const char* n; int k; float sz; };
    static const RI RIS[] = { {"carousel",0,12},{"roller coaster loop",1,30},{"teacup ride",2,10},{"bumper car",3,2},{"drop tower",4,50},{"swing ride",5,15},{"pirate ship ride",6,20},{"log flume log",7,4},{"haunted house",8,15},
        {"fun house",9,12},{"giant slide",10,15},{"ticket booth",11,3},{"cotton candy stand",12,3},{"popcorn cart",13,2},{"corn dog stand",14,3},{"snow cone cart",15,2},{"lemonade stand",16,2.5f},{"churro cart",17,2},
        {"ring toss game",18,4},{"whack-a-mole",19,2},{"strength tester",20,4},{"prize wall",21,4},{"park trash can",22,1},{"park map sign",23,2.5f},{"water fountain",24,4} };
    for (const RI& r : RIS) for (int v = 0; v < (r.sz < 5 ? 4 : 2); v++) { int k = r.k; u32 c = CV[(v * 3 + k * 5) % 12], c2 = CV[(v * 7 + k * 5 + 4) % 12]; std::string n = v == 0 ? r.n : std::string(CN[(v * 3 + k * 5) % 12]) + " " + r.n;
        if (k == 3 || k == 7) with(TH_PARK, T_VEHICLE); else if (k >= 12) with(TH_PARK, T_STUFF); else with(TH_PARK, T_BUILDING);
        def(NM(n), r.sz, 0, k <= 10 ? S_CHEER : S_THUD, [=] {
            switch (k) {
            case 0: C(0, 0.06f, 0, 1, 0.12f, 1, c); C(0, 0.5f, 0, 0.1f, 1, 0.1f, GOLD); K(0, 1.05f, 0, 1.1f, 0.35f, 1.1f, c2); for (int j = 0; j < 8; j++) K(0, 1.0f, 0, 1.12f, 0.36f, 0.08f, WHITE, 0, j * 22.5f, 0); for (int j = 0; j < 6; j++) { float a = j * 1.047f; C(cosf(a) * 0.38f, 0.5f, sinf(a) * 0.38f, 0.02f, 0.9f, 0.02f, GOLD); S(cosf(a) * 0.38f, 0.35f + (j & 1) * 0.1f, sinf(a) * 0.38f, 0.18f, 0.12f, 0.08f, PALETTE[j]); } eyes(0.9f, 0.5f, 0.12f, 0.07f); break;
            case 1: T(0, 0.5f, 0, 1, 1, 0.15f, c, 90); for (int j = 0; j < 6; j++) C(-0.4f + j * 0.16f, 0.2f, 0, 0.03f, 0.4f, 0.03f, GREY); B(0, 0.03f, 0, 1.2f, 0.04f, 0.12f, c); break;
            case 2: C(0, 0.05f, 0, 1, 0.1f, 1, c); for (int j = 0; j < 5; j++) { float a = j * 1.257f; C(cosf(a) * 0.32f, 0.2f, sinf(a) * 0.32f, 0.25f, 0.2f, 0.25f, PALETTE[(j + v) % NPAL]); T(cosf(a) * 0.32f + 0.14f, 0.22f, sinf(a) * 0.32f, 0.08f, 0.1f, 0.08f, PALETTE[(j + v) % NPAL], 90, 0, 0); } C(0, 0.35f, 0, 0.3f, 0.5f, 0.3f, c2); break;
            case 3: S(0, 0.25f, 0, 1, 0.4f, 0.7f, c); B(0, 0.15f, 0, 1.1f, 0.1f, 0.8f, INK); C(-0.3f, 0.7f, 0, 0.03f, 0.8f, 0.03f, GREY); B(0.1f, 0.4f, 0, 0.2f, 0.15f, 0.4f, INK); eye(0.42f, 0.32f, 0.15f, 0.08f); eye(0.42f, 0.32f, -0.15f, 0.08f); break;
            case 4: B(0, 0.5f, 0, 0.12f, 1, 0.12f, c); C(0, 0.45f, 0, 0.25f, 0.08f, 0.25f, c2); S(0, 1.02f, 0, 0.12f, 0.08f, 0.12f, 0xFF4A4A); eyes(0.9f, 0.065f, 0.025f, 0.02f); break;
            case 5: C(0, 0.4f, 0, 0.08f, 0.8f, 0.08f, c); K(0, 0.85f, 0, 0.6f, 0.15f, 0.6f, c2); for (int j = 0; j < 8; j++) { float a = j * 0.785f; C(cosf(a) * 0.4f, 0.55f, sinf(a) * 0.4f, 0.01f, 0.4f, 0.01f, GREY, sinf(a) * 25, 0, -cosf(a) * 25); B(cosf(a) * 0.48f, 0.36f, sinf(a) * 0.48f, 0.06f, 0.04f, 0.06f, PALETTE[j % NPAL]); } break;
            case 6: for (int s = -1; s <= 1; s += 2) { B(0, 0.4f, s * 0.2f, 0.06f, 0.8f, 0.06f, GREY, 0, 0, 20); B(0, 0.4f, s * 0.2f, 0.06f, 0.8f, 0.06f, GREY, 0, 0, -20); } S(0, 0.25f, 0, 1, 0.3f, 0.3f, c, 0, 0, 20); C(0, 0.4f, 0, 0.03f, 0.4f, 0.03f, WOOD, 0, 0, 20); B(0, 0.6f, 0, 0.02f, 0.2f, 0.25f, WHITE, 0, 0, 20); break;
            case 7: C(0, 0.2f, 0, 0.4f, 1, 0.4f, WOOD, 0, 0, 90); B(0, 0.35f, 0, 0.8f, 0.05f, 0.3f, shade(WOOD, 0.8f)); eye(0.5f, 0.3f, 0.1f, 0.08f); eye(0.5f, 0.3f, -0.1f, 0.08f); break;
            case 8: B(0, 0.35f, 0, 0.8f, 0.7f, 0.6f, 0x6A5A7A); B(0, 0.85f, 0.15f, 0.85f, 0.05f, 0.4f, 0x3A2A4A, -40); B(0, 0.85f, -0.15f, 0.85f, 0.05f, 0.4f, 0x3A2A4A, 40); C(0.35f, 0.9f, 0, 0.18f, 0.5f, 0.18f, 0x6A5A7A); K(0.35f, 1.25f, 0, 0.25f, 0.25f, 0.25f, 0x3A2A4A); B(0, 0.4f, 0.305f, 0.15f, 0.25f, 0.01f, INK); eye(-0.2f, 0.5f, 0.31f, 0.08f); eye(0.2f, 0.5f, 0.31f, 0.09f); for (int j = 0; j < 3; j++) S(-0.3f + j * 0.3f, 1.1f + j * 0.05f, 0.3f, 0.12f, 0.16f, 0.05f, WHITE); break;
            case 9: B(0, 0.4f, 0, 0.8f, 0.8f, 0.6f, c); for (int j = 0; j < 5; j++) B(-0.32f + j * 0.16f, 0.4f, 0.305f, 0.08f, 0.8f, 0.01f, c2); S(0, 0.95f, 0, 0.6f, 0.4f, 0.4f, 0xFFE14D); eye(-0.12f, 1.0f, 0.18f, 0.12f); eye(0.12f, 1.0f, 0.18f, 0.13f); S(0, 0.88f, 0.2f, 0.3f, 0.06f, 0.05f, 0xFF4A4A); break;
            case 10: B(-0.3f, 0.5f, 0, 0.25f, 1, 0.25f, c); for (int j = 0; j < 6; j++) B(0.15f, 0.9f - j * 0.15f, 0, 0.4f, 0.03f, 0.3f, PALETTE[(j + k) % NPAL], 0, j * 30.0f, -15); break;
            case 11: B(0, 0.4f, 0, 0.6f, 0.8f, 0.6f, c); K(0, 0.95f, 0, 0.75f, 0.3f, 0.75f, c2); B(0, 0.5f, 0.31f, 0.35f, 0.2f, 0.01f, 0x9AD8FF); eyes(0.62f, 0.31f, 0.1f, 0.06f); break;
            default: { B(0, 0.3f, 0, 1, 0.6f, 0.5f, c); for (int s = -1; s <= 1; s += 2) C(s * 0.45f, 0.75f, 0.2f, 0.03f, 0.9f, 0.03f, GREY); B(0, 1.2f, 0, 1.1f, 0.05f, 0.6f, c2); for (int j = 0; j < 6; j++) B(-0.45f + j * 0.18f, 1.17f, 0.3f, 0.18f, 0.1f, 0.02f, j & 1 ? WHITE : c2);
                if (k == 12) for (int j = 0; j < 4; j++) S(-0.3f + j * 0.2f, 0.75f, 0, 0.2f, 0.25f, 0.2f, 0xFFB0E0); if (k == 13) S(0, 0.75f, 0, 0.5f, 0.3f, 0.3f, 0xFFF4A0); if (k == 15) for (int j = 0; j < 4; j++) K(-0.3f + j * 0.2f, 0.75f, 0, 0.12f, 0.25f, 0.12f, PALETTE[j], 180);
                if (k == 18) for (int j = 0; j < 6; j++) C(-0.3f + (j % 3) * 0.3f, 0.65f, -0.1f + (j / 3) * 0.2f, 0.04f, 0.15f, 0.04f, WHITE); if (k == 22) { B(0, 0.4f, 0, 0.5f, 0.8f, 0.5f, 0x4CC060); }
                eyes(0.38f, 0.26f, 0.2f, 0.1f); break; }
            }
        }); }
    with(TH_PARK, T_TOY);
    for (int i = 0; i < 12; i++) { u32 c = CV[i]; def(NM(std::string(CN[i]) + " party balloon"), 0.35f, F_FLY, S_PLINK, [=] { S(0, 1.55f, 0, 0.8f, 0.95f, 0.8f, c); K(0, 1.04f, 0, 0.12f, 0.1f, 0.12f, c); C(0, 0.5f, 0, 0.015f, 1, 0.015f, WHITE); S(-0.18f, 1.75f, 0.25f, 0.15f, 0.22f, 0.1f, WHITE); eyes(1.55f, 0.38f, 0.12f, 0.13f); });
        def(NM(std::string(CN[i]) + " goldfish in a bag"), 0.25f, 0, S_BLUB, [=] { S(0, 0.45f, 0, 0.8f, 0.9f, 0.8f, 0xD8F4FF); C(0, 0.95f, 0, 0.1f, 0.15f, 0.1f, c); fishBody(0, 0xFF9A3D, 0xFFE14D, 0, 1); }); }
    static const char* MASC[] = { "Chompy the Hot Dog", "Mister Fizz the Soda", "Twirly the Cotton Candy", "Sir Loopy the Coaster", "Princess Popcorn", "Captain Churro", "Benny the Bumper Car", "Dizzy the Teacup" };
    for (int i = 0; i < 8; i++) { HR h = hr(MASC[i]); Pers p; p.skin = pal(h); p.shirt = p.skin; p.pants = pal(h); p.hat = 6 + h.i(3); p.hatC = pal(h); p.headS = 2.0f; p.girth = 1.3f;
        with(TH_PARK, T_CRITTER); def(MASC[i], 2.2f, F_WALK | F_FACEZ, S_CHEER, [=] { person(p); }); }
    struct VS { const char* n; int hat, extra; };
    static const VS VSS[] = { {"tourist with a camera",1,2},{"kid with cotton candy",0,0},{"teen on a phone",0,0},{"park sweeper",1,8},{"face-painted kid",8,0},{"dad with a giant plush",1,0},{"grandma on a scooter",0,0},{"queue person",9,0} };
    for (const VS& v : VSS) { HR h = hr(v.n); Pers p; p.shirt = pal(h); p.pants = pal(h); p.hat = v.hat; p.hatC = pal(h); p.extra = v.extra; p.exC = pal(h); p.hair = CV[h.i(12)]; p.hairK = h.i(3);
        with(TH_PARK | TH_CITY | TH_BEACH, T_CRITTER); def(v.n, 1.7f, F_WALK | F_FACEZ, S_CHEER, [=] { person(p); }); }
}

// ------------------------------------------------------------------ city
static void tower(HR& h, u32 c, u32 win, int style) {
    float hgt = h.r(2, 5);
    switch (style) {
    case 0: B(0, hgt * 0.5f, 0, 1, hgt, 1, c); for (int i = 0; i < (int)(hgt * 4); i++) B(0, 0.15f + i * 0.25f, 0.505f, 0.9f, 0.1f, 0.01f, win); break;
    case 1: B(0, hgt * 0.3f, 0, 1, hgt * 0.6f, 1, c); B(0, hgt * 0.75f, 0, 0.7f, hgt * 0.3f, 0.7f, c); B(0, hgt * 0.95f, 0, 0.4f, hgt * 0.1f, 0.4f, c); for (int i = 0; i < (int)(hgt * 2.4f); i++) B(0, 0.15f + i * 0.25f, 0.505f, 0.9f, 0.1f, 0.01f, win); break;
    case 2: C(0, hgt * 0.5f, 0, 1, hgt, 1, c); for (int i = 0; i < (int)(hgt * 4); i++) T(0, 0.15f + i * 0.25f, 0, 1.0f, 0.08f, 1.0f, win); break;
    case 3: B(0, hgt * 0.5f, 0, 1, hgt, 1, c); K(0, hgt + 0.4f, 0, 0.9f, 0.8f, 0.9f, c); C(0, hgt + 1.0f, 0, 0.04f, 0.6f, 0.04f, GREY); for (int i = 0; i < (int)(hgt * 4); i++) B(0, 0.15f + i * 0.25f, 0.505f, 0.9f, 0.1f, 0.01f, win); break;
    default: for (int i = 0; i < 6; i++) B(0, hgt * (i + 0.5f) / 6, 0, 1 - i * 0.08f, hgt / 6 * 0.95f, 1 - i * 0.08f, c, 0, i * 12.0f, 0); break;
    }
    eye(-0.2f, hgt * 0.85f, 0.52f, 0.14f); eye(0.2f, hgt * 0.85f, 0.52f, 0.15f);
}
static void genCity() {
    with(TH_CITY, T_BUILDING);
    static const char* TN[] = { "Quackmore", "Bigbill", "Featherby", "Puddlestone", "Honkington", "Waddle", "Mallard", "Pondview", "Ducksworth", "Splashley", "Gooseneck", "Flapjack", "Beakman", "Drakewood", "Paddleford", "Webfoot", "Bubbleton", "Plume", "Downy", "Billington" };
    static const char* TS[] = { " Tower", " Building", " Plaza" };
    for (int a = 0; a < 20; a++) for (int b = 0; b < 3; b++) { std::string n = std::string(TN[a]) + TS[b]; HR h = hr(n); u32 c = mixc(pal(h), 0xD0E0F0, 0.5f), w = h.p(0.5f) ? 0x9AD8FF : 0xFFF4A0; int st = h.i(5); u32 seed = strHash(n.c_str());
        def(NM(n), h.r(60, 300), 0, S_THUD, [=] { HR hh(seed); tower(hh, c, w, st); }); }
    static const char* SN[] = { "Pat's", "Lou's", "Mo's", "Dot's", "Gus's", "Bea's", "Hal's", "Viv's", "Ed's", "Flo's" };
    static const char* SK[] = { "Pizza", "Donuts", "Hats", "Laundromat", "Books", "Tacos", "Bakery", "Barber", "Toys", "Noodles", "Ice Cream", "Pet Shop" };
    for (int a = 0; a < 10; a++) for (int b = 0; b < 12; b++) { if ((a + b) % 3) continue; std::string n = std::string(SN[a]) + " " + SK[b]; HR h = hr(n); u32 c = mixc(pal(h), WHITE, 0.3f), aw = pal(h);
        def(NM(n), 10, 0, S_THUD, [=] { B(0, 0.5f, 0, 1, 1, 0.8f, c); B(0, 1.02f, 0, 1.04f, 0.05f, 0.84f, shade(c, 0.8f)); B(0, 0.35f, 0.42f, 0.8f, 0.04f, 0.2f, aw, -25); for (int j = 0; j < 5; j++) B(-0.4f + j * 0.2f, 0.35f, 0.5f, 0.1f, 0.05f, 0.04f, j & 1 ? WHITE : aw, -25); B(-0.2f, 0.17f, 0.405f, 0.4f, 0.25f, 0.01f, 0x9AD8FF); B(0.3f, 0.15f, 0.405f, 0.18f, 0.3f, 0.01f, WOOD); B(0, 0.75f, 0.405f, 0.7f, 0.18f, 0.01f, WHITE); eyes(0.62f, 0.41f, 0.2f, 0.06f); }); }
    with(TH_CITY, T_VEHICLE);
    struct CV2 { const char* n; int k; u32 c; float sz; };
    static const CV2 CVS[] = { {"taxi",0,0xFFD040,4.5f},{"police car",1,WHITE,4.8f},{"fire truck",2,0xFF3A3A,9},{"ambulance",3,WHITE,6},{"garbage truck",4,0x4CC060,8},{"delivery van",5,0xA0663A,5.5f},{"city bus",6,0x3A8AFF,12},
        {"double-decker bus",7,0xFF3A3A,11},{"tram",8,0xFFB030,14},{"limo",9,INK,7},{"motorbike",10,0xFF3A3A,2},{"helicopter",11,0x3A8AFF,12},{"hot dog truck",12,0xFFD040,6},{"taco truck",12,0x4CC060,6},
        {"pizza truck",12,0xFF6A3A,6},{"donut truck",12,0xFF8AC0,6},{"noodle truck",12,0xFFF0C0,6},{"cupcake truck",12,0xB58CFF,6},{"burger truck",12,0xA0663A,6},{"smoothie truck",12,0x3DD6C9,6},{"cement mixer",13,0xFF9A3D,8},{"crane truck",14,0xFFD040,12} };
    for (const CV2& v : CVS) { int k = v.k; u32 c = v.c; def(v.n, v.sz, k == 11 ? F_FLY : 0, k == 1 || k == 2 || k == 3 ? S_HONK : S_HONK, [=] {
        switch (k) {
        case 0: car(1, c); B(-0.05f, 0.53f, 0, 0.15f, 0.06f, 0.2f, INK); break;
        case 1: car(1, c); B(-0.05f, 0.53f, 0.06f, 0.08f, 0.05f, 0.1f, 0xFF3A3A); B(-0.05f, 0.53f, -0.06f, 0.08f, 0.05f, 0.1f, 0x3A6AFF); B(0, 0.25f, 0.23f, 0.5f, 0.08f, 0.01f, INK); break;
        case 2: case 4: case 5: case 13: case 14: { B(0.35f, 0.3f, 0, 0.3f, 0.35f, 0.42f, c); B(0.36f, 0.38f, 0, 0.31f, 0.14f, 0.43f, 0x9AD8FF); if (k == 13) { C(-0.2f, 0.4f, 0, 0.45f, 0.65f, 0.45f, GREY, 0, 0, 80); } else if (k == 14) { B(-0.2f, 0.25f, 0, 0.7f, 0.12f, 0.42f, c); B(0, 0.6f, 0, 0.08f, 0.9f, 0.08f, c, 0, 0, -50); } else B(-0.2f, 0.38f, 0, 0.75f, 0.5f, 0.44f, k == 2 ? c : k == 4 ? shade(c, 0.85f) : c); if (k == 2) { B(-0.2f, 0.68f, 0, 0.8f, 0.04f, 0.1f, GREY, 0, 0, 5); for (int j = 0; j < 6; j++) B(-0.5f + j * 0.12f, 0.7f, 0, 0.02f, 0.04f, 0.12f, GREY); }
            for (int j = 0; j < 3; j++) { wheel(-0.4f + j * 0.35f, 0.1f, 0.2f, 0.1f, 0.07f); wheel(-0.4f + j * 0.35f, 0.1f, -0.2f, 0.1f, 0.07f); } eye(0.51f, 0.3f, 0.12f, 0.06f); eye(0.51f, 0.3f, -0.12f, 0.06f); break; }
        case 3: car(2, c); B(0, 0.36f, 0.23f, 0.15f, 0.04f, 0.01f, 0xFF3A3A); B(0, 0.36f, 0.23f, 0.04f, 0.15f, 0.01f, 0xFF3A3A); B(0, 0.53f, 0, 0.1f, 0.05f, 0.3f, 0xFF3A3A); break;
        case 6: case 7: case 8: { int fl = k == 7 ? 2 : 1; for (int f = 0; f < fl; f++) { B(0, 0.25f + f * 0.25f, 0, 1, 0.25f, 0.3f, c); for (int j = 0; j < 7; j++) B(-0.4f + j * 0.13f, 0.3f + f * 0.25f, 0.151f, 0.1f, 0.1f, 0.01f, 0x9AD8FF); } if (k == 8) { C(0, 0.6f, 0, 0.01f, 0.2f, 0.01f, INK); B(0, 0.7f, 0, 0.3f, 0.02f, 0.02f, INK); } for (int j = 0; j < 2; j++) { wheel(-0.35f + j * 0.7f, 0.08f, 0.14f, 0.08f, 0.04f); wheel(-0.35f + j * 0.7f, 0.08f, -0.14f, 0.08f, 0.04f); } eye(0.5f, 0.35f, 0.08f, 0.05f); eye(0.5f, 0.35f, -0.08f, 0.05f); break; }
        case 9: car(5, c); break;
        case 10: wheel(-0.35f, 0.2f, 0, 0.2f, 0.08f); wheel(0.35f, 0.2f, 0, 0.2f, 0.08f); S(0, 0.4f, 0, 0.6f, 0.2f, 0.2f, c); B(-0.1f, 0.5f, 0, 0.3f, 0.06f, 0.15f, INK); C(0.3f, 0.6f, 0, 0.03f, 0.35f, 0.03f, GREY, 90); eye(0.32f, 0.45f, 0.05f, 0.05f); break;
        case 11: S(0, 0.35f, 0, 0.6f, 0.35f, 0.35f, c); S(0.15f, 0.38f, 0, 0.35f, 0.28f, 0.3f, 0x9AD8FF); C(-0.45f, 0.38f, 0, 0.06f, 0.5f, 0.06f, c, 0, 0, 90); B(0, 0.6f, 0, 1.3f, 0.02f, 0.06f, INK); C(0, 0.56f, 0, 0.04f, 0.1f, 0.04f, INK); B(0, 0.1f, 0.15f, 0.6f, 0.03f, 0.03f, INK); B(0, 0.1f, -0.15f, 0.6f, 0.03f, 0.03f, INK); eye(0.3f, 0.42f, 0.08f, 0.06f); eye(0.3f, 0.42f, -0.08f, 0.06f); break;
        case 12: car(2, c); B(-0.1f, 0.55f, 0, 0.4f, 0.12f, 0.06f, WHITE); S(-0.1f, 0.7f, 0, 0.3f, 0.2f, 0.1f, mixc(c, WHITE, 0.4f)); B(0, 0.3f, 0.231f, 0.3f, 0.12f, 0.01f, INK); break;
        }
    }); }
    with(TH_CITY, T_STUFF);
    struct ST { const char* n; int k; float sz; };
    static const ST STS[] = { {"traffic light",0,4},{"stop sign",1,2.5f},{"phone booth",2,2.4f},{"newsstand",3,3},{"parking meter",4,1.4f},{"city fountain",5,6},{"billboard",6,10},{"construction crane",7,60},{"excavator",8,7},
        {"hot dog cart",9,2},{"pigeon",10,0.3f},{"street rat",11,0.25f},{"business person",12,1.8f},{"street musician",13,1.7f},{"mime",14,1.7f},{"traffic cop",15,1.8f},{"subway entrance",16,5},{"bus stop",17,3},
        {"manhole cover",18,0.8f},{"street lamp",19,5},{"food cart umbrella",20,2.5f},{"bike rack",21,2},{"vending kiosk",22,2},{"suspension bridge",23,300},{"city park statue",24,8} };
    for (const ST& s : STS) for (int v = 0; v < (s.k == 12 ? 6 : 1); v++) { int k = s.k; HR h = hr(std::string(s.n) + (char)('0' + v)); u32 c = pal(h), c2 = pal(h);
        if (k >= 10 && k <= 15) with(TH_CITY, T_CRITTER); else with(TH_CITY, T_STUFF);
        def(NM(v ? std::string(CN[(v * 5) % 12]) + " " + s.n : std::string(s.n)), s.sz, (k >= 10 && k <= 15) ? F_WALK | ((k >= 12) ? F_FACEZ : 0) : 0, k == 10 ? S_QUACK : k >= 12 && k <= 15 ? S_CHEER : S_CLANG, [=] {
            switch (k) {
            case 0: C(0, 0.4f, 0, 0.06f, 0.8f, 0.06f, 0x3A3A58); B(0, 0.95f, 0, 0.2f, 0.4f, 0.15f, 0x3A3A58); for (int j = 0; j < 3; j++) S(0, 1.08f - j * 0.12f, 0.08f, 0.09f, 0.09f, 0.03f, j == 0 ? 0xFF3A3A : j == 1 ? 0xFFD040 : 0x4CC060); break;
            case 1: C(0, 0.4f, 0, 0.05f, 0.8f, 0.05f, GREY); C(0, 0.95f, 0, 0.4f, 0.04f, 0.4f, 0xFF3A3A, 90); eyes(0.98f, 0.03f, 0.08f, 0.07f); break;
            case 2: B(0, 0.5f, 0, 0.4f, 1, 0.4f, 0xFF3A3A); for (int j = 0; j < 4; j++) B(0, 0.25f + j * 0.18f, 0.201f, 0.32f, 0.14f, 0.01f, 0x9AD8FF); B(0, 0.95f, 0.201f, 0.3f, 0.06f, 0.01f, WHITE); break;
            case 3: B(0, 0.35f, 0, 1, 0.7f, 0.5f, 0x4CC060); B(0, 0.75f, 0.1f, 1.1f, 0.06f, 0.7f, 0x3A9A4A); for (int j = 0; j < 6; j++) B(-0.4f + j * 0.16f, 0.45f, 0.26f, 0.12f, 0.16f, 0.01f, PALETTE[j]); break;
            case 4: C(0, 0.35f, 0, 0.06f, 0.7f, 0.06f, GREY); S(0, 0.8f, 0, 0.2f, 0.25f, 0.15f, GREY); B(0, 0.82f, 0.07f, 0.12f, 0.08f, 0.01f, 0x9AD8FF); eyes(0.85f, 0.08f, 0.04f, 0.03f); break;
            case 5: C(0, 0.1f, 0, 1, 0.2f, 1, 0xD0D0E0); C(0, 0.18f, 0, 0.9f, 0.02f, 0.9f, 0x6EC8FF); C(0, 0.4f, 0, 0.12f, 0.5f, 0.12f, 0xD0D0E0); C(0, 0.6f, 0, 0.4f, 0.06f, 0.4f, 0xD0D0E0); for (int j = 0; j < 6; j++) S(cosf(j * 1.05f) * 0.2f, 0.75f, sinf(j * 1.05f) * 0.2f, 0.06f, 0.15f, 0.06f, 0x9AD8FF); break;
            case 6: for (int s2 = -1; s2 <= 1; s2 += 2) C(s2 * 0.3f, 0.3f, 0, 0.04f, 0.6f, 0.04f, GREY); B(0, 0.75f, 0, 1, 0.45f, 0.04f, c); B(0, 0.75f, 0.025f, 0.9f, 0.35f, 0.01f, c2); eye(-0.2f, 0.78f, 0.03f, 0.1f); eye(0.2f, 0.78f, 0.03f, 0.11f); break;
            case 7: B(0, 0.5f, 0, 0.05f, 1, 0.05f, 0xFFD040); B(0.2f, 0.98f, 0, 0.6f, 0.04f, 0.04f, 0xFFD040); B(-0.1f, 0.98f, 0, 0.12f, 0.06f, 0.06f, GREY); C(0.4f, 0.75f, 0, 0.005f, 0.45f, 0.005f, INK); B(0.4f, 0.52f, 0, 0.06f, 0.03f, 0.06f, c); break;
            case 8: B(0, 0.15f, 0, 0.7f, 0.2f, 0.5f, INK); B(0, 0.4f, 0, 0.5f, 0.35f, 0.45f, 0xFFD040); B(0.15f, 0.5f, 0, 0.25f, 0.25f, 0.4f, 0x9AD8FF); B(0.5f, 0.6f, 0, 0.6f, 0.08f, 0.08f, 0xFFD040, 0, 0, 30); B(0.8f, 0.5f, 0, 0.2f, 0.15f, 0.25f, GREY); eyes(0.5f, 0.23f, 0.08f, 0.06f); break;
            case 9: B(0, 0.4f, 0, 0.8f, 0.4f, 0.45f, GREY); wheel(-0.25f, 0.12f, 0.24f, 0.12f, 0.04f); wheel(0.25f, 0.12f, 0.24f, 0.12f, 0.04f); C(0, 1.0f, 0, 0.03f, 0.8f, 0.03f, GREY); K(0, 1.35f, 0, 1, 0.25f, 1, c); S(0.1f, 0.65f, 0, 0.4f, 0.1f, 0.12f, 0xF0C080); S(0.1f, 0.68f, 0, 0.45f, 0.06f, 0.06f, 0xC04030); break;
            case 10: S(0, 0.35f, 0, 0.6f, 0.45f, 0.4f, 0x8A8AA8); S(0.25f, 0.65f, 0, 0.25f, 0.25f, 0.22f, 0x7A7A98); S(0.2f, 0.52f, 0, 0.2f, 0.12f, 0.24f, 0x5ACA9A); K(0.4f, 0.63f, 0, 0.05f, 0.1f, 0.05f, 0xFFB050, 0, 0, -90); C(0, 0.08f, 0.06f, 0.03f, 0.18f, 0.03f, 0xFF8AA0); C(0, 0.08f, -0.06f, 0.03f, 0.18f, 0.03f, 0xFF8AA0); eye(0.32f, 0.7f, 0.08f, 0.06f); eye(0.32f, 0.7f, -0.08f, 0.06f); break;
            case 11: { Quad q; q.body = 0x8A8A9A; q.head = 0x8A8A9A; q.snout = 0xFFA8C0; q.ear = 0xFFA8C0; q.ears = 0; q.len = 1.1f; q.leg = 0.1f; q.tail = 1; quadruped(q); break; }
            case 12: { Pers p; p.shirt = v ? CV[(v * 5) % 12] : 0x3A3A58; p.pants = 0x3A3A58; p.extra = 2; p.exC = 0x6A4A3A; p.hair = CV[h.i(12)]; p.hairK = h.i(3); person(p); break; }
            case 13: { Pers p; p.shirt = c; p.pants = 0x5A7BFF; p.hat = 1; p.hatC = c2; p.extra = 6; p.exC = WOOD; person(p); S(0.25f, 0.6f, 0.2f, 0.3f, 0.35f, 0.12f, WOOD); break; }
            case 14: { Pers p; p.shirt = WHITE; p.pants = INK; p.skin = WHITE; p.hat = 2; p.hatC = INK; p.hair = INK; person(p); for (int j = 0; j < 4; j++) B(0, 0.5f + j * 0.1f, 0.155f, 0.3f, 0.04f, 0.01f, INK); break; }
            case 15: { Pers p; p.shirt = 0x3A4A9A; p.pants = 0x3A4A9A; p.hat = 1; p.hatC = 0x3A4A9A; p.extra = 0; person(p); C(0.3f, 0.95f, 0.1f, 0.12f, 0.02f, 0.12f, WHITE, 90); break; }
            case 16: B(0, 0.25f, 0, 1, 0.5f, 0.6f, 0x3A4A5A); B(0, 0.55f, 0, 1.05f, 0.1f, 0.65f, 0x4CC060); S(0, 0.75f, 0, 0.3f, 0.3f, 0.05f, 0x4CC060); B(0, 0.2f, 0.301f, 0.6f, 0.4f, 0.01f, INK); eyes(0.75f, 0.04f, 0.06f, 0.05f); break;
            case 17: B(0, 0.5f, -0.2f, 1, 0.8f, 0.03f, 0x9AD8FF); B(0, 0.92f, 0, 1.05f, 0.04f, 0.5f, c); B(0, 0.3f, -0.05f, 0.8f, 0.04f, 0.25f, GREY); for (int s2 = -1; s2 <= 1; s2 += 2) C(s2 * 0.5f, 0.45f, -0.2f, 0.04f, 0.9f, 0.04f, GREY); B(0.4f, 0.6f, -0.18f, 0.15f, 0.4f, 0.02f, c2); break;
            case 18: C(0, 0.02f, 0, 1, 0.04f, 1, 0x5A5A6A); for (int j = 0; j < 5; j++) B(0, 0.045f, -0.3f + j * 0.15f, 0.8f, 0.01f, 0.04f, 0x4A4A5A); break;
            case 19: C(0, 0.45f, 0, 0.05f, 0.9f, 0.05f, 0x3A3A58); C(0.15f, 0.92f, 0, 0.03f, 0.3f, 0.03f, 0x3A3A58, 0, 0, 90); S(0.28f, 0.88f, 0, 0.12f, 0.08f, 0.12f, 0xFFF4A0); break;
            case 20: C(0, 0.4f, 0, 0.04f, 0.8f, 0.04f, GREY); K(0, 0.85f, 0, 1, 0.2f, 1, c); for (int j = 0; j < 8; j++) K(0, 0.85f, 0, 1.01f, 0.2f, 0.06f, WHITE, 0, j * 22.5f, 0); break;
            case 21: for (int j = 0; j < 5; j++) T(-0.4f + j * 0.2f, 0.25f, 0, 0.35f, 0.15f, 0.35f, GREY, 90, 90, 0); break;
            case 22: B(0, 0.5f, 0, 0.5f, 1, 0.5f, c); B(0, 0.6f, 0.251f, 0.35f, 0.4f, 0.01f, 0x9AD8FF); K(0, 1.1f, 0, 0.6f, 0.2f, 0.6f, c2); break;
            case 23: B(0, 0.12f, 0, 1, 0.02f, 0.06f, 0x8A8AA0); for (int s2 = -1; s2 <= 1; s2 += 2) { B(s2 * 0.25f, 0.2f, 0, 0.02f, 0.4f, 0.07f, 0xFF5A3A); C(s2 * 0.375f, 0.27f, 0, 0.005f, 0.32f, 0.005f, 0xFF5A3A, 0, 0, s2 * 55.0f); C(s2 * 0.125f, 0.27f, 0, 0.005f, 0.32f, 0.005f, 0xFF5A3A, 0, 0, -s2 * 55.0f); } eyes(0.35f, 0.04f, 0.01f, 0.01f); break;
            default: B(0, 0.1f, 0, 0.5f, 0.2f, 0.5f, GREY); { Pers p; p.skin = 0x6AB0A0; p.shirt = 0x6AB0A0; p.pants = 0x6AB0A0; p.hair = 0x6AB0A0; p.hat = 2; p.hatC = 0x6AB0A0; Xf t; (void)t; person(p); } break;
            }
        }); }
}

// ------------------------------------------------------------------ space
static void genSpace() {
    with(TH_SPACE, T_SPACE);
    static const char* SY1[] = { "Zor", "Blim", "Kwa", "Flu", "Gaz", "Nib", "Plo", "Quo", "Ruf", "Splo", "Tem", "Vug", "Wib", "Xan", "Yop", "Zub" };
    static const char* SY2[] = { "bo", "nax", "tron", "pix", "ulon", "ee", "dorf" };
    for (int a = 0; a < 16; a++) for (int b = 0; b < 7; b++) { std::string n = std::string("planet ") + SY1[a] + SY2[b]; HR h = hr(n); u32 c1 = pal(h), c2 = pal(h), c3 = pal(h); bool ring = h.p(0.4f); int bands = h.i(4); bool face = h.p(0.7f);
        def(NM(n), expf(h.r(logf(3e6f), logf(1.4e8f))), F_FLOAT | F_SPIN, S_ZAP, [=] { S(0, 0.5f, 0, 1, 1, 1, c1); for (int j = 0; j < bands; j++) S(0, 0.5f, 0, 1.01f, 0.12f, 1.01f, j & 1 ? c2 : c3, 0, 0, 0), (void)0; for (int j = 0; j < bands; j++) S(0, 0.3f + j * 0.15f, 0, 0.98f - fabsf(j - 1.5f) * 0.1f, 0.08f, 0.98f - fabsf(j - 1.5f) * 0.1f, j & 1 ? c2 : c3);
            if (ring) T(0, 0.5f, 0, 2.0f, 0.2f, 2.0f, c3, 15); if (face) eyes(0.6f, 0.45f, 0.15f, 0.15f); }); }
    static const char* MOO[] = { "Moonbo", "Craterface", "Little Luna", "Cheesy", "Dusty", "Snoozer", "Pockmark", "Silverbell", "Glowball", "Pebbles", "Roundabout", "Nightlight" };
    for (int i = 0; i < 12; i++) { HR h = hr(MOO[i]); u32 c = mixc(pal(h), 0xD0D0E0, 0.7f); def(NM(std::string(MOO[i]) + " the moon"), expf(h.r(logf(5e5f), logf(5e6f))), F_FLOAT | F_SPIN, S_ZAP, [=] { S(0, 0.5f, 0, 1, 1, 1, c); for (int j = 0; j < 6; j++) S(cosf(j * 1.3f) * 0.35f, 0.5f + sinf(j * 2.1f) * 0.3f, sinf(j * 1.3f) * 0.35f + 0.1f, 0.2f, 0.2f, 0.08f, shade(c, 0.8f)); eyes(0.6f, 0.45f, 0.14f, 0.14f); }); }
    static const char* AL[] = { "Zibble", "Gorp", "Mxyl", "Blip", "Quorx", "Snee", "Floob", "Wuzz", "Krang", "Plib", "Yibbit", "Oog", "Zazz", "Nurp", "Glim", "Tooba", "Vex", "Ploon", "Squee", "Bort" };
    for (int i = 0; i < 20; i++) for (int v = 0; v < 2; v++) { std::string n = std::string(AL[i]) + (v ? " the giant alien" : " the alien"); HR h = hr(n); u32 c = pal(h), c2 = pal(h); int ne = 1 + h.i(5); int legs = 2 + h.i(4); bool ant = h.p(0.6f);
        def(NM(n), v ? 25.0f : 1.2f, F_WALK | F_FACEZ, S_ZAP, [=] { S(0, 0.55f, 0, 0.7f, 0.75f, 0.6f, c); for (int j = 0; j < legs; j++) { float a = j * 2 * PI / legs; C(cosf(a) * 0.2f, 0.15f, sinf(a) * 0.2f, 0.1f, 0.35f, 0.1f, c2, sinf(a) * 20, 0, -cosf(a) * 20); }
            for (int j = 0; j < ne; j++) { float x = (j - (ne - 1) * 0.5f) * 0.16f; C(x, 0.98f, 0.05f, 0.03f, 0.2f, 0.03f, c); eye(x, 1.1f, 0.05f, 0.1f); } if (ant) for (int s = -1; s <= 1; s += 2) { C(s * 0.15f, 1.0f, -0.1f, 0.02f, 0.25f, 0.02f, c2, 0, 0, s * -20.0f); S(s * 0.2f, 1.12f, -0.1f, 0.06f, 0.06f, 0.06f, 0xFFE14D); }
            S(0, 0.45f, 0.28f, 0.2f, 0.06f, 0.05f, INK); for (int s = -1; s <= 1; s += 2) C(s * 0.38f, 0.6f, 0, 0.08f, 0.4f, 0.08f, c, 0, 0, s * 30.0f); }); }
    struct SI { const char* n; int k; float sz; int fl; };
    static const SI SIS[] = { {"satellite",0,8,F_FLOAT | F_SPIN},{"space station",1,100,F_FLOAT | F_SPIN},{"astronaut",2,1.8f,F_FLOAT | F_FACEZ},{"space rocket",3,60,F_FLOAT},{"flying saucer",4,20,F_FLY},{"comet",5,5e4f,F_FLY},
        {"space toilet",6,1.2f,F_FLOAT | F_SPIN},{"lost space glove",7,0.3f,F_FLOAT | F_SPIN},{"star",8,1.4e9f,F_FLOAT},{"black hole",9,3e9f,F_FLOAT | F_SPIN},{"nebula",10,5e15f,F_FLOAT},{"space whale",11,500,F_FLY},
        {"lunar lander",12,7,0},{"moon buggy",13,3,0},{"telescope dish",14,70,0},{"space dog",15,0.8f,F_FLOAT},{"rubber duck nebula",16,8e15f,F_FLOAT},{"asteroid potato",17,2e4f,F_FLOAT | F_SPIN} };
    for (const SI& s : SIS) for (int v = 0; v < 4; v++) { int k = s.k; u32 c = CV[(v * 5 + k * 3) % 12]; std::string n = v == 0 ? s.n : std::string(CN[(v * 5 + k * 3) % 12]) + " " + s.n;
        def(NM(n), s.sz, s.fl, k == 11 ? S_MOO : k == 15 ? S_BARK : S_ZAP, [=] {
            switch (k) {
            case 0: B(0, 0.5f, 0, 0.3f, 0.3f, 0.3f, GOLD); for (int sd = -1; sd <= 1; sd += 2) B(sd * 0.5f, 0.5f, 0, 0.6f, 0.02f, 0.25f, 0x3A5AC8); C(0, 0.75f, 0, 0.3f, 0.06f, 0.3f, WHITE, 30); eyes(0.52f, 0.16f, 0.06f, 0.05f); break;
            case 1: C(0, 0.5f, 0, 0.2f, 1, 0.2f, 0xD0D0E0, 0, 0, 90); for (int j = 0; j < 4; j++) B(-0.4f + j * 0.27f, 0.5f, 0, 0.06f, 0.02f, 0.9f, 0x3A5AC8); T(0, 0.5f, 0, 0.6f, 0.4f, 0.6f, c, 90, 0, 0); eyes(0.55f, 0.11f, 0.05f, 0.05f); break;
            case 2: { Pers p; p.shirt = WHITE; p.pants = WHITE; p.hat = 4; p.hatC = WHITE; p.extra = 2; p.exC = 0xD0D0E0; person(p); B(0, 0.62f, 0.16f, 0.15f, 0.1f, 0.02f, c); break; }
            case 3: C(0, 0.4f, 0, 0.2f, 0.7f, 0.2f, WHITE); K(0, 0.85f, 0, 0.2f, 0.2f, 0.2f, c); for (int j = 0; j < 3; j++) K(cosf(j * 2.1f) * 0.12f, 0.12f, sinf(j * 2.1f) * 0.12f, 0.08f, 0.25f, 0.08f, c); C(0, 0.6f, 0.1f, 0.08f, 0.01f, 0.08f, 0x9AD8FF, 90); K(0, -0.05f, 0, 0.12f, 0.15f, 0.12f, 0xFF9A3D, 180); eyes(0.55f, 0.1f, 0.04f, 0.035f); break;
            case 4: S(0, 0.25f, 0, 1, 0.2f, 1, c); S(0, 0.38f, 0, 0.4f, 0.28f, 0.4f, 0x9AF0D8); for (int j = 0; j < 8; j++) S(cosf(j * 0.785f) * 0.43f, 0.22f, sinf(j * 0.785f) * 0.43f, 0.06f, 0.06f, 0.06f, PALETTE[j % NPAL]); eyes(0.42f, 0.18f, 0.07f, 0.07f); break;
            case 5: S(0.6f, 0.5f, 0, 0.5f, 0.5f, 0.5f, mixc(c, WHITE, 0.6f)); K(-0.1f, 0.5f, 0, 0.5f, 1.3f, 0.5f, mixc(c, WHITE, 0.3f), 0, 0, 90); eye(0.8f, 0.55f, 0.1f, 0.12f); eye(0.8f, 0.55f, -0.1f, 0.12f); break;
            case 6: C(0, 0.25f, 0, 0.5f, 0.5f, 0.45f, WHITE); C(0, 0.52f, 0, 0.55f, 0.06f, 0.5f, c); B(0, 0.7f, -0.22f, 0.45f, 0.4f, 0.15f, WHITE); eyes(0.72f, -0.14f, 0.1f, 0.07f); break;
            case 7: S(0, 0.2f, 0, 0.6f, 0.4f, 0.4f, WHITE); for (int j = 0; j < 4; j++) C(0.3f, 0.25f, -0.15f + j * 0.1f, 0.08f, 0.3f, 0.08f, WHITE, 0, 0, -70); C(-0.4f, 0.2f, 0, 0.45f, 0.2f, 0.45f, c, 0, 0, 90); break;
            case 8: S(0, 0.5f, 0, 1, 1, 1, v ? mixc(c, WHITE, 0.5f) : 0xFFF07A); for (int j = 0; j < 5; j++) K(cosf(j * 1.257f) * 0.55f, 0.5f + sinf(j * 1.257f) * 0.55f, 0, 0.3f, 0.4f, 0.3f, v ? mixc(c, WHITE, 0.5f) : 0xFFE14D, 0, 0, j * 72.0f - 90); eyes(0.55f, 0.45f, 0.15f, 0.14f); break;
            case 9: S(0, 0.5f, 0, 0.6f, 0.6f, 0.6f, INK); T(0, 0.5f, 0, 1.4f, 0.4f, 1.4f, v ? c : 0xB58CFF, 10); T(0, 0.5f, 0, 1.0f, 0.3f, 1.0f, 0xFF9A3D, 10); eyes(0.55f, 0.3f, 0.1f, 0.1f); break;
            case 10: for (int j = 0; j < 9; j++) S(cosf(j * 1.7f) * 0.35f, 0.5f + sinf(j * 2.3f) * 0.25f, sinf(j * 1.7f) * 0.35f, 0.5f, 0.4f, 0.5f, PALETTE[(j + v * 3) % NPAL]); eyes(0.6f, 0.4f, 0.15f, 0.12f); break;
            case 11: S(0, 0.35f, 0, 1, 0.4f, 0.45f, mixc(c, 0x5A7AB0, 0.5f)); K(-0.6f, 0.38f, 0, 0.3f, 0.3f, 0.06f, mixc(c, 0x5A7AB0, 0.5f), 0, 0, -90); for (int sd = -1; sd <= 1; sd += 2) B(0, 0.25f, sd * 0.35f, 0.3f, 0.03f, 0.5f, mixc(c, 0x5A7AB0, 0.5f), sd * 20.0f, 0, 0); for (int j = 0; j < 5; j++) S(cosf(j) * 0.3f, 0.55f, sinf(j) * 0.15f, 0.04f, 0.04f, 0.04f, 0xFFF07A); eyes(0.42f, 0.18f, 0.1f, 0.06f); break;
            case 12: B(0, 0.5f, 0, 0.5f, 0.4f, 0.5f, GOLD); for (int j = 0; j < 4; j++) C(cosf(j * 1.57f + 0.785f) * 0.35f, 0.2f, sinf(j * 1.57f + 0.785f) * 0.35f, 0.04f, 0.5f, 0.04f, GREY, sinf(j * 1.57f + 0.785f) * 25, 0, -cosf(j * 1.57f + 0.785f) * 25); C(0, 0.85f, 0, 0.35f, 0.3f, 0.35f, WHITE); C(0, 0.85f, 0.15f, 0.12f, 0.02f, 0.12f, 0x9AD8FF, 90); break;
            case 13: B(0, 0.3f, 0, 1, 0.1f, 0.5f, GREY); for (int j = 0; j < 2; j++) { wheel(-0.35f + j * 0.7f, 0.15f, 0.28f, 0.15f, 0.1f); wheel(-0.35f + j * 0.7f, 0.15f, -0.28f, 0.15f, 0.1f); } C(0.3f, 0.6f, 0, 0.3f, 0.02f, 0.3f, WHITE, 0, 0, 40); B(-0.1f, 0.42f, 0, 0.2f, 0.15f, 0.4f, c); break;
            case 14: C(0, 0.25f, 0, 0.2f, 0.5f, 0.2f, WHITE); S(0, 0.65f, 0, 1, 0.3f, 1, WHITE, -30); C(0.1f, 0.85f, 0, 0.02f, 0.3f, 0.02f, GREY, 0, 0, -30); eyes(0.62f, 0.3f, 0.12f, 0.1f); break;
            case 15: { Quad q; q.body = mixc(c, WHITE, 0.5f); q.head = q.body; q.snout = WHITE; q.ear = c; q.ears = 1; quadruped(q); S(0.62f, 1.0f, 0, 0.75f, 0.7f, 0.7f, 0xE0F4FF); break; }
            case 16: S(0, 0.35f, 0, 1, 0.7f, 0.8f, mixc(c, 0xFFD83A, 0.5f)); S(0.3f, 0.85f, 0, 0.55f, 0.55f, 0.55f, mixc(c, 0xFFD83A, 0.5f)); B(0.65f, 0.8f, 0, 0.3f, 0.1f, 0.25f, 0xFF8A20); eye(0.45f, 0.95f, 0.2f, 0.14f); eye(0.45f, 0.95f, -0.2f, 0.14f); for (int j = 0; j < 6; j++) S(cosf(j) * 0.8f, 0.5f + sinf(j * 2) * 0.5f, sinf(j) * 0.5f, 0.06f, 0.06f, 0.06f, WHITE); break;
            default: S(0, 0.4f, 0, 1, 0.65f, 0.7f, 0xC09A60); for (int j = 0; j < 6; j++) S(cosf(j) * 0.35f, 0.5f + sinf(j * 2) * 0.2f, sinf(j) * 0.25f + 0.05f, 0.08f, 0.06f, 0.08f, 0x8A6A3A); eyes(0.5f, 0.32f, 0.12f, 0.12f); break;
            }
        }); }
}

// ------------------------------------------------------------------ picnic / park extras
static void genPicnic() {
    with(TH_PICNIC, T_CRITTER);
    struct BG { const char* n; u32 c, c2; int k; float sz; };
    static const BG BGS[] = { {"bumblebee",0xFFD040,INK,0,0.02f},{"honeybee",0xFFB030,INK,0,0.015f},{"dragonfly",0x3DD6C9,0x9AD8FF,1,0.08f},{"grasshopper",0x8CD04A,0x5A9A3A,2,0.05f},{"caterpillar",0x8CE04A,0xFFE14D,3,0.05f},
        {"beetle",0x3A6A4A,0x2A4A3A,4,0.02f},{"firefly",0x5A4A3A,0xFFF07A,4,0.015f},{"worm",0xFFA8A0,0xFF8A80,3,0.08f},{"spider",INK,0xFF4A4A,5,0.02f},{"moth",0xD0C0A0,0xB0A080,1,0.04f},{"cricket",0x6A5A3A,0x4A3A2A,2,0.03f},{"slug",0xD0B080,0xB09060,6,0.05f} };
    for (const BG& b : BGS) for (int v = 0; v < 3; v++) { BG bb = b; u32 c = v ? mixc(b.c, CV[(v * 4 + b.k) % 12], 0.5f) : b.c; std::string n = v == 0 ? b.n : std::string(v == 1 ? "fancy " : "chubby ") + b.n;
        def(NM(n), b.sz * (v == 2 ? 1.6f : 1), bb.k == 0 || bb.k == 1 ? F_FLY : F_WALK, S_POP, [=] {
            switch (bb.k) {
            case 0: S(0, 0.4f, 0, 1, 0.7f, 0.7f, c); for (int j = 0; j < 3; j++) B(-0.2f + j * 0.2f, 0.4f, 0, 0.08f, 0.72f, 0.72f, bb.c2); for (int s = -1; s <= 1; s += 2) S(0, 0.8f, s * 0.3f, 0.5f, 0.06f, 0.4f, 0xE0F4FF, s * 20.0f); eye(0.45f, 0.5f, 0.12f, 0.12f); eye(0.45f, 0.5f, -0.12f, 0.12f); break;
            case 1: C(0, 0.2f, 0, 0.1f, 1, 0.1f, c, 0, 0, 90); S(0.5f, 0.2f, 0, 0.15f, 0.15f, 0.15f, c); for (int s = -1; s <= 1; s += 2) { S(0.1f, 0.25f, s * 0.3f, 0.25f, 0.03f, 0.55f, bb.c2); S(-0.1f, 0.25f, s * 0.28f, 0.22f, 0.03f, 0.5f, bb.c2); } eye(0.55f, 0.28f, 0.05f, 0.06f); eye(0.55f, 0.28f, -0.05f, 0.06f); break;
            case 2: S(0, 0.25f, 0, 1, 0.3f, 0.3f, c); for (int s = -1; s <= 1; s += 2) C(-0.2f, 0.3f, s * 0.15f, 0.05f, 0.6f, 0.05f, bb.c2, s * 20.0f, 0, 50); eye(0.45f, 0.35f, 0.06f, 0.08f); eye(0.45f, 0.35f, -0.06f, 0.08f); break;
            case 3: for (int j = 0; j < 6; j++) S(-0.4f + j * 0.16f, 0.12f + (j == 5) * 0.05f, 0, 0.2f, 0.2f, 0.2f, j & 1 ? c : bb.c2); eye(0.45f, 0.22f, 0.04f, 0.06f); eye(0.45f, 0.22f, -0.04f, 0.06f); break;
            case 4: S(0, 0.3f, 0, 1, 0.55f, 0.75f, c); B(0, 0.5f, 0, 0.9f, 0.02f, 0.03f, bb.c2); S(0.45f, 0.25f, 0, 0.3f, 0.25f, 0.3f, bb.c2); eye(0.55f, 0.35f, 0.08f, 0.08f); eye(0.55f, 0.35f, -0.08f, 0.08f); break;
            case 5: S(0, 0.35f, 0, 0.6f, 0.5f, 0.5f, c); S(0.3f, 0.32f, 0, 0.3f, 0.3f, 0.3f, c); for (int j = 0; j < 4; j++) for (int s = -1; s <= 1; s += 2) C(-0.1f + j * 0.12f, 0.2f, s * 0.3f, 0.03f, 0.5f, 0.03f, c, s * 60.0f); S(-0.1f, 0.55f, 0, 0.2f, 0.1f, 0.2f, bb.c2); for (int j = 0; j < 4; j++) eye(0.42f, 0.38f + (j / 2) * 0.06f, -0.06f + (j & 1) * 0.12f, 0.04f); break;
            default: S(0, 0.15f, 0, 1, 0.3f, 0.35f, c); for (int s = -1; s <= 1; s += 2) { C(0.4f, 0.35f, s * 0.06f, 0.02f, 0.2f, 0.02f, c); eye(0.4f, 0.45f, s * 0.06f, 0.05f); } break;
            }
        }); }
    with(TH_PICNIC, T_STUFF);
    struct PI { const char* n; int k; float sz; };
    static const PI PIS[] = { {"picnic basket",0,0.5f},{"thermos",1,0.3f},{"juice box",2,0.1f},{"paper plate",3,0.22f},{"plastic cup",4,0.1f},{"napkin",5,0.2f},{"frisbee",6,0.27f},{"ketchup packet",7,0.05f},{"sun cream bottle",8,0.15f},{"badminton racket",9,0.65f},
        {"shuttlecock",10,0.08f},{"wicker hamper",11,0.6f},{"lemonade jug",12,0.3f},{"watermelon slice",13,0.2f},{"corn on the cob",14,0.2f},{"devilled egg",15,0.05f},{"pigs in blankets",16,0.08f},{"cheese cube on a stick",17,0.06f} };
    for (const PI& p : PIS) for (int v = 0; v < 3; v++) { int k = p.k; u32 c = CV[(v * 4 + k) % 12]; std::string n = v == 0 ? p.n : std::string(CN[(v * 4 + k) % 12]) + " " + p.n;
        if (k >= 13) with(TH_PICNIC | TH_MARKET, T_FOOD); else with(TH_PICNIC, T_STUFF);
        def(NM(n), p.sz, k == 6 ? F_BOB : 0, k == 6 ? S_WHOOSH : S_POP, [=] {
            switch (k) {
            case 0: case 11: B(0, 0.3f, 0, 1, 0.6f, 0.6f, 0xD8A060); for (int j = 0; j < 5; j++) B(0, 0.1f + j * 0.12f, 0, 1.01f, 0.03f, 0.61f, 0xB08040); B(0, 0.62f, 0, 1.02f, 0.06f, 0.62f, c); T(0, 0.65f, 0, 0.6f, 0.6f, 0.15f, 0xB08040, 90); eyes(0.35f, 0.31f, 0.18f, 0.1f); break;
            case 1: C(0, 0.4f, 0, 0.4f, 0.8f, 0.4f, c); C(0, 0.88f, 0, 0.42f, 0.18f, 0.42f, GREY); eyes(0.55f, 0.21f, 0.08f, 0.07f); break;
            case 2: B(0, 0.4f, 0, 0.6f, 0.8f, 0.4f, c); C(0.15f, 0.9f, 0, 0.04f, 0.3f, 0.04f, WHITE, 0, 0, -20); B(0, 0.45f, 0.205f, 0.4f, 0.3f, 0.01f, WHITE); eyes(0.5f, 0.21f, 0.1f, 0.08f); break;
            case 3: C(0, 0.02f, 0, 1, 0.04f, 1, WHITE); T(0, 0.04f, 0, 1, 0.2f, 1, mixc(c, WHITE, 0.6f)); break;
            case 4: K(0, 0.5f, 0, 0.8f, 1, 0.8f, c, 180); C(0, 0.98f, 0, 0.82f, 0.04f, 0.82f, shade(c, 0.85f)); break;
            case 5: B(0, 0.02f, 0, 1, 0.04f, 1, WHITE, 0, 20, 0); B(0, 0.04f, 0, 0.9f, 0.01f, 0.06f, c, 0, 20, 0); break;
            case 6: C(0, 0.04f, 0, 1, 0.08f, 1, c); T(0, 0.06f, 0, 1, 0.3f, 1, shade(c, 0.85f)); eyes(0.1f, 0.25f, 0.12f, 0.1f); break;
            case 7: B(0, 0.05f, 0, 1, 0.1f, 0.6f, 0xFF3A3A); B(0, 0.11f, 0, 0.5f, 0.02f, 0.3f, WHITE); break;
            case 8: bottle3(0.5f, 1, c, WHITE, 0xFFE14D, true); break;
            case 9: C(-0.3f, 0.03f, 0, 0.05f, 0.5f, 0.05f, c, 0, 0, 90); T(0.25f, 0.03f, 0, 0.5f, 0.4f, 0.4f, c); B(0.25f, 0.03f, 0, 0.35f, 0.01f, 0.28f, 0xF4F4FA); break;
            case 10: S(0, 0.15f, 0, 0.3f, 0.3f, 0.3f, c); K(0, 0.55f, 0, 0.7f, 0.7f, 0.7f, WHITE); break;
            case 12: C(0, 0.4f, 0, 0.6f, 0.8f, 0.6f, 0xFFF07A); C(0, 0.85f, 0, 0.4f, 0.1f, 0.4f, c); T(0.35f, 0.5f, 0, 0.35f, 0.4f, 0.35f, 0xE0F4FF, 90); for (int j = 0; j < 3; j++) C(-0.1f + j * 0.1f, 0.6f, 0.15f, 0.12f, 0.02f, 0.12f, 0xFFE14D, 90); eyes(0.5f, 0.3f, 0.12f, 0.1f); break;
            case 13: K(0, 0.1f, 0, 1, 0.2f, 0.7f, 0x4CC060, 0, 0, 0); K(0, 0.12f, 0, 0.9f, 0.2f, 0.6f, 0xFF4A6A); for (int j = 0; j < 5; j++) S(-0.25f + j * 0.12f, 0.18f, 0.1f, 0.04f, 0.06f, 0.02f, INK); eyes(0.2f, 0.22f, 0.12f, 0.08f); break;
            case 14: S(0, 0.15f, 0, 1, 0.3f, 0.3f, 0xFFE04A); for (int j = 0; j < 8; j++) B(-0.35f + j * 0.1f, 0.15f, 0, 0.02f, 0.31f, 0.31f, 0xE8C83A); C(0.55f, 0.15f, 0, 0.1f, 0.15f, 0.1f, 0x8CD060, 0, 0, 90); break;
            case 15: S(0, 0.2f, 0, 1, 0.4f, 0.7f, WHITE); S(0, 0.35f, 0, 0.6f, 0.25f, 0.45f, 0xFFD040); S(0, 0.45f, 0, 0.1f, 0.06f, 0.1f, 0xFF5A3A); break;
            case 16: S(0, 0.15f, 0, 1, 0.25f, 0.25f, 0xB0503A); B(0, 0.17f, 0, 0.5f, 0.32f, 0.32f, 0xE8C080); eyes(0.25f, 0.13f, 0.08f, 0.08f); break;
            default: B(0, 0.6f, 0, 0.6f, 0.6f, 0.6f, 0xFFD040); C(0, 0.3f, 0, 0.04f, 0.7f, 0.04f, WOOD); S(0, 1.0f, 0, 0.2f, 0.2f, 0.2f, 0xFF3A3A); eyes(0.65f, 0.31f, 0.12f, 0.1f); break;
            }
        }); }
}

// ------------------------------------------------------------------ furniture the story levels are built from.
// Their shapes are known exactly (length 1 along x), so the level builder can stand things on their shelves.
static const float SHELF_Y[4] = { 0.035f, 0.285f, 0.535f, 0.785f }, SHELF_D = 0.3f;
static void genFixtures() {
    with(TH_MARKET, T_STUFF);
    for (int ci = 0; ci < 4; ci++) { u32 c = CV[ci * 3 + 1]; def(NM(std::string(CN[ci * 3 + 1]) + " grocery shelf"), 2.2f, 0, S_CLANG, [=] {
        for (int s = -1; s <= 1; s += 2) B(s * 0.49f, 0.4f, 0, 0.02f, 0.8f, SHELF_D, c); B(0, 0.4f, 0, 1, 0.8f, 0.02f, mixc(c, WHITE, 0.5f));
        for (int i = 0; i < 4; i++) { B(0, SHELF_Y[i] - 0.015f, 0, 0.98f, 0.03f, SHELF_D, i == 0 ? c : 0xE8E8F0); B(0, SHELF_Y[i] + 0.02f, SHELF_D * 0.5f, 0.98f, 0.04f, 0.01f, c); B(0, SHELF_Y[i] + 0.02f, -SHELF_D * 0.5f, 0.98f, 0.04f, 0.01f, c); }
        B(0, 0.84f, 0, 0.5f, 0.08f, 0.02f, c); eyes(0.84f, 0.012f, 0.08f, 0.03f); }); }
    def("produce stand", 2.4f, 0, S_THUD, [] { B(0, 0.2f, 0, 1, 0.4f, 0.45f, WOOD); B(0, 0.405f, 0, 0.98f, 0.01f, 0.44f, 0x5A9A4A); for (int s = -1; s <= 1; s += 2) C(s * 0.47f, 0.6f, -0.2f, 0.02f, 0.4f, 0.02f, WOOD); B(0, 0.82f, -0.2f, 1.02f, 0.05f, 0.3f, 0xFF5A5A, 20); for (int j = 0; j < 5; j++) B(-0.4f + j * 0.2f, 0.83f, -0.1f, 0.2f, 0.04f, 0.02f, j & 1 ? WHITE : 0xFF5A5A); eyes(0.25f, 0.23f, 0.2f, 0.05f); });
    def("freezer case", 2.4f, 0, S_CLANG, [] { B(0, 0.18f, 0, 1, 0.36f, 0.4f, 0xE8F0FF); B(0, 0.365f, 0, 0.96f, 0.01f, 0.36f, 0xC8F0FF); B(0, 0.25f, 0.205f, 0.9f, 0.05f, 0.01f, 0x5AA8FF); eyes(0.2f, 0.21f, 0.2f, 0.06f); });
    def("checkout counter", 2.2f, 0, S_BEEP, [] { B(0, 0.2f, 0, 1, 0.4f, 0.35f, 0xD0D0E0); B(-0.1f, 0.405f, 0, 0.7f, 0.01f, 0.3f, INK); B(0.38f, 0.5f, 0, 0.18f, 0.2f, 0.2f, GREY); B(0.38f, 0.62f, 0.05f, 0.12f, 0.06f, 0.02f, 0x5AE0A0); C(0.4f, 0.75f, 0, 0.01f, 0.3f, 0.01f, GREY); S(0.4f, 0.92f, 0, 0.05f, 0.05f, 0.05f, 0xFF3A3A); eyes(0.25f, 0.18f, 0.15f, 0.05f); });
    for (int ci = 0; ci < 4; ci++) { u32 c = CV[ci * 2 + 5]; def(NM(std::string(CN[ci * 2 + 5]) + " shopping cart"), 1.0f, 0, S_CLANG, [=] { B(0.05f, 0.5f, 0, 0.75f, 0.35f, 0.45f, mixc(c, WHITE, 0.6f)); for (int j = 0; j < 6; j++) B(-0.3f + j * 0.14f, 0.5f, 0.226f, 0.01f, 0.35f, 0.01f, c); for (int j = 0; j < 3; j++) B(0.05f, 0.35f + j * 0.12f, 0.226f, 0.75f, 0.01f, 0.01f, c); C(-0.4f, 0.75f, 0, 0.03f, 0.5f, 0.03f, c, 90); for (int j = 0; j < 4; j++) wheel((j & 1) ? 0.3f : -0.25f, 0.05f, (j & 2) ? 0.2f : -0.2f, 0.05f, 0.03f); C(-0.1f, 0.2f, 0, 0.6f, 0.01f, 0.4f, c, 0, 0, 90); eyes(0.62f, 0.43f, 0.1f, 0.06f); }); }
    for (int ci = 0; ci < 3; ci++) { u32 c = CV[ci * 4]; def(NM(std::string(CN[ci * 4]) + " shopping basket"), 0.45f, 0, S_CLANG, [=] { B(0, 0.25f, 0, 1, 0.5f, 0.6f, c); B(0, 0.27f, 0, 0.94f, 0.48f, 0.54f, mixc(c, WHITE, 0.4f)); T(0, 0.55f, 0, 0.6f, 0.8f, 0.2f, c, 90); eyes(0.3f, 0.31f, 0.15f, 0.08f); }); }
    def("price sign", 1.2f, 0, S_CRINKLE, [] { C(0, 0.4f, 0, 0.03f, 0.8f, 0.03f, GREY); B(0, 0.9f, 0, 0.7f, 0.35f, 0.03f, 0xFFE14D); B(0, 0.9f, 0.02f, 0.5f, 0.15f, 0.01f, 0xFF3A3A); });
    with(TH_KITCHEN, T_STUFF);
    def("kitchen counter", 2.4f, 0, S_THUD, [] { B(0, 0.21f, 0, 1, 0.42f, 0.3f, 0xFFF4E0); B(0, 0.43f, 0, 1.01f, 0.025f, 0.31f, 0x9AB8D0); for (int j = 0; j < 4; j++) { B(-0.375f + j * 0.25f, 0.2f, 0.151f, 0.23f, 0.36f, 0.01f, 0xF8ECD4); S(-0.3f + j * 0.25f, 0.33f, 0.16f, 0.02f, 0.02f, 0.02f, GOLD); } eyes(0.28f, 0.16f, 0.2f, 0.05f); });
    def("kitchen table", 1.8f, 0, S_THUD, [] { B(0, 0.53f, 0, 1, 0.04f, 0.6f, WOOD); for (int j = 0; j < 4; j++) B((j & 1) ? 0.45f : -0.45f, 0.26f, (j & 2) ? 0.25f : -0.25f, 0.05f, 0.52f, 0.05f, shade(WOOD, 0.8f)); B(0, 0.556f, 0, 0.7f, 0.01f, 0.45f, 0xFF7A8A); });
    for (int ci = 0; ci < 3; ci++) { u32 c = CV[ci * 4 + 1]; def(NM(std::string(CN[ci * 4 + 1]) + " kitchen chair"), 0.95f, 0, S_THUD, [=] { B(0, 0.47f, 0, 0.45f, 0.05f, 0.45f, c); for (int j = 0; j < 4; j++) B((j & 1) ? 0.2f : -0.2f, 0.23f, (j & 2) ? 0.2f : -0.2f, 0.04f, 0.46f, 0.04f, c); B(0, 0.75f, -0.2f, 0.45f, 0.5f, 0.04f, c); eyes(0.8f, -0.17f, 0.1f, 0.06f); }); }
    with(TH_TOY, T_STUFF);
    for (int ci = 0; ci < 4; ci++) { u32 c = CV[ci * 3 + 2]; def(NM(std::string(CN[ci * 3 + 2]) + " toy shelf"), 1.4f, 0, S_THUD, [=] {
        for (int s = -1; s <= 1; s += 2) B(s * 0.49f, 0.4f, 0, 0.02f, 0.8f, SHELF_D, c); B(0, 0.4f, -SHELF_D * 0.5f, 1, 0.8f, 0.02f, mixc(c, WHITE, 0.5f));
        for (int i = 0; i < 4; i++) B(0, SHELF_Y[i] - 0.015f, 0, 0.98f, 0.03f, SHELF_D, c); eyes(0.84f, 0.012f, 0.1f, 0.03f); }); }
    with(TH_CON | TH_PICNIC, T_STUFF);
    for (int ci = 0; ci < 4; ci++) { u32 c = CV[ci * 3]; def(NM(std::string(CN[ci * 3]) + " folding table"), 1.8f, 0, S_CLANG, [=] { B(0, 0.38f, 0, 1, 0.02f, 0.4f, WHITE); B(0, 0.3f, 0.2f, 1.0f, 0.16f, 0.005f, c); for (int j = 0; j < 4; j++) B((j & 1) ? 0.45f : -0.45f, 0.19f, (j & 2) ? 0.17f : -0.17f, 0.02f, 0.38f, 0.02f, GREY); }); }
    // election stuff: both campaigns have been very busy
    auto goose = [](u32 body, u32 trim) { S(-0.1f, 0.3f, 0, 0.9f, 0.55f, 0.6f, body); C(0.25f, 0.75f, 0, 0.16f, 0.6f, 0.16f, body, 0, 0, -12); S(0.33f, 1.1f, 0, 0.32f, 0.28f, 0.28f, body); K(0.58f, 1.06f, 0, 0.12f, 0.3f, 0.1f, trim, 0, 0, -90);
        eye(0.42f, 1.16f, 0.1f, 0.09f); eye(0.42f, 1.16f, -0.1f, 0.09f); T(0.2f, 0.58f, 0, 0.35f, 0.18f, 0.35f, trim, 0, 0, 25); C(0, 0.02f, 0, 0.9f, 0.04f, 0.7f, trim); };
    with(TH_SPACE, T_BUILDING); def("gold statue of Councillor Goose", 2.5e6f, 0, S_HONK, [=] { goose(GOLD, 0xFFB020); B(0, -0.1f, 0, 1, 0.2f, 0.8f, 0xC8C8D8); });
    with(TH_PARK | TH_CITY | TH_HOOD, T_BUILDING); def("gold statue of Councillor Goose (small)", 6, 0, S_HONK, [=] { goose(GOLD, 0xFFB020); B(0, -0.1f, 0, 1, 0.2f, 0.8f, 0xC8C8D8); });
    with(TH_HOOD | TH_CITY | TH_PARK | TH_CON, T_STUFF);
    def("VOTE DUCK yard sign", 1.0f, 0, S_CRINKLE, [] { C(0, 0.3f, 0, 0.03f, 0.6f, 0.03f, WOOD); B(0, 0.75f, 0, 0.8f, 0.5f, 0.03f, 0xFFE14D); S(-0.2f, 0.75f, 0.02f, 0.2f, 0.2f, 0.01f, 0xFFD83A); B(0.15f, 0.8f, 0.02f, 0.3f, 0.06f, 0.01f, INK); B(0.15f, 0.68f, 0.02f, 0.3f, 0.06f, 0.01f, INK); });
    def("VOTE GOOSE yard sign", 1.0f, 0, S_HONK, [] { C(0, 0.3f, 0, 0.03f, 0.6f, 0.03f, WOOD); B(0, 0.75f, 0, 0.8f, 0.5f, 0.03f, 0xC02040); S(-0.2f, 0.75f, 0.02f, 0.2f, 0.2f, 0.01f, WHITE); B(0.15f, 0.8f, 0.02f, 0.3f, 0.06f, 0.01f, GOLD); B(0.15f, 0.68f, 0.02f, 0.3f, 0.06f, 0.01f, GOLD); });
    def("Mayor Duck campaign badge", 0.05f, 0, S_PLINK, [] { C(0, 0.05f, 0, 1, 0.1f, 1, 0xFFE14D); S(0, 0.1f, 0, 0.5f, 0.05f, 0.5f, 0xFFD83A); eyes(0.12f, 0.1f, 0.12f, 0.1f); });
    def("Councillor Goose campaign badge", 0.05f, 0, S_PLINK, [] { C(0, 0.05f, 0, 1, 0.1f, 1, 0xC02040); S(0, 0.1f, 0, 0.5f, 0.05f, 0.5f, WHITE); eyes(0.12f, 0.1f, 0.12f, 0.1f); });
    with(TH_TOY | TH_CON | TH_PARK, T_TOY);
    def("Goose plushie", 0.3f, 0, S_HONK, [=] { goose(0xF6F6FA, 0xFF8A20); });
    def("Duck plushie", 0.3f, 0, S_QUACK, [] { S(0, 0.35f, 0, 1, 0.7f, 0.8f, 0xFFD83A); S(0.3f, 0.85f, 0, 0.55f, 0.55f, 0.55f, 0xFFD83A); B(0.65f, 0.8f, 0, 0.3f, 0.1f, 0.25f, 0xFF8A20); eye(0.45f, 0.95f, 0.2f, 0.14f); eye(0.45f, 0.95f, -0.2f, 0.14f); C(0.3f, 1.15f, 0, 0.5f, 0.05f, 0.5f, INK); C(0.3f, 1.3f, 0, 0.3f, 0.3f, 0.3f, INK); });
    with(TH_DINO, T_STUFF);
    def("museum plinth", 3.0f, 0, S_THUD, [] { B(0, 0.15f, 0, 1, 0.3f, 1, 0xE8E0D0); B(0, 0.31f, 0, 1.02f, 0.02f, 1.02f, 0xC8B8A0); B(0, 0.15f, 0.505f, 0.4f, 0.12f, 0.01f, GOLD); });
}
// which story level the original things show up in
static void themeBase() {
    struct BT { const char* n; u32 th; }; static const BT L[] = {
        {"thumbtack",TH_DESK},{"button",TH_DESK|TH_TOY},{"pea",TH_KITCHEN|TH_MARKET},{"jellybean",TH_MARKET|TH_CON},{"candy",TH_MARKET|TH_PARK},{"die",TH_TOY|TH_CON},{"coin",TH_DESK|TH_MARKET|TH_PARK},{"eraser",TH_DESK},
        {"strawberry",TH_PICNIC|TH_MARKET},{"battery",TH_DESK|TH_TOY},{"egg",TH_KITCHEN|TH_FARM|TH_MARKET},{"mushroom",TH_PICNIC|TH_FARM},{"sushi",TH_MARKET|TH_CON},{"cupcake",TH_PICNIC|TH_KITCHEN},{"rubber duck",TH_TOY|TH_BEACH},
        {"teacup",TH_KITCHEN|TH_PICNIC},{"apple",TH_PICNIC|TH_MARKET|TH_FARM},{"donut",TH_KITCHEN|TH_DESK},{"crayon",TH_DESK|TH_TOY},{"snail",TH_PICNIC|TH_HOOD},{"frog",TH_PICNIC|TH_PARK},{"toy car",TH_TOY},{"alarm clock",TH_DESK|TH_TOY},
        {"book",TH_DESK|TH_TOY},{"potted cactus",TH_DESK|TH_HOOD},{"sneaker",TH_HOOD|TH_BEACH},{"cake",TH_KITCHEN|TH_PICNIC},{"teddy bear",TH_TOY},{"fishbowl",TH_KITCHEN|TH_SEA},{"cat",TH_HOOD|TH_FARM},{"dog",TH_HOOD|TH_PARK},
        {"traffic cone",TH_CITY|TH_HOOD},{"fire hydrant",TH_CITY|TH_HOOD},{"chair",TH_KITCHEN|TH_CON},{"trash can",TH_CITY|TH_PARK},{"mailbox",TH_HOOD},{"sheep",TH_FARM},{"person",TH_HOOD|TH_CITY|TH_PARK|TH_BEACH|TH_CON},
        {"bicycle",TH_HOOD|TH_CITY},{"cow",TH_FARM},{"car",TH_HOOD|TH_CITY},{"tree",TH_HOOD|TH_PARK|TH_FARM|TH_PICNIC},{"house",TH_HOOD},{"bus",TH_CITY},{"windmill",TH_FARM},{"lighthouse",TH_BEACH|TH_SEA},{"ferris wheel",TH_PARK},
        {"rocket",TH_SPACE|TH_PARK},{"tower block",TH_CITY},{"castle",TH_PARK},{"hill",TH_FARM|TH_SPACE},{"cloud",TH_SPACE},{"mountain",TH_SPACE},{"volcano",TH_SPACE|TH_DINO},{"moon",TH_SPACE},{"planet",TH_SPACE},{"sun",TH_SPACE},{"galaxy",TH_SPACE},
        {"flower",TH_PICNIC|TH_HOOD},{"tulip",TH_PICNIC|TH_HOOD},{"ladybug",TH_PICNIC},{"ant",TH_PICNIC|TH_KITCHEN},{"acorn",TH_PICNIC|TH_PARK},{"marble",TH_TOY|TH_DESK},{"paperclip",TH_DESK},{"lego brick",TH_TOY},{"cherry",TH_MARKET|TH_PICNIC},
        {"gumdrop",TH_MARKET|TH_TOY},{"banana",TH_MARKET|TH_KITCHEN},{"ice cream",TH_PARK|TH_BEACH},{"pizza slice",TH_CON|TH_PARK},{"mug",TH_DESK|TH_KITCHEN},{"pencil",TH_DESK},{"rubik cube",TH_TOY|TH_DESK|TH_CON},{"watering can",TH_HOOD},
        {"garden gnome",TH_HOOD},{"beach ball",TH_BEACH|TH_TOY},{"butterfly",TH_PICNIC|TH_PARK},{"balloon",TH_PARK|TH_TOY},{"paper plane",TH_DESK|TH_TOY},{"chicken",TH_FARM},{"pig",TH_FARM},{"penguin",TH_SEA},{"snowman",TH_HOOD},
        {"bench",TH_PARK|TH_CITY},{"lamp post",TH_CITY|TH_PARK|TH_HOOD},{"fence",TH_FARM|TH_HOOD},{"beach umbrella",TH_BEACH},{"tent",TH_PARK|TH_CON},{"haystack",TH_FARM},{"barn",TH_FARM},{"tractor",TH_FARM},{"giraffe",TH_PARK|TH_DINO},
        {"elephant",TH_PARK|TH_DINO},{"hot air balloon",TH_PARK|TH_FARM},{"blimp",TH_CITY|TH_PARK},{"ufo",TH_SPACE},{"pyramid",TH_DINO|TH_SPACE},{"stone head",TH_DINO},{"train",TH_PARK|TH_CITY},{"skyscraper",TH_CITY},{"stadium",TH_CITY},
        {"desert island",TH_SEA|TH_SPACE},{"asteroid",TH_SPACE},{"comet",TH_SPACE},{"space station",TH_SPACE} };
    for (const BT& b : L) for (ObjType& t : g_types) if (!strcmp(t.name, b.n)) { t.th |= b.th; break; }
}

static void buildItems() {
    themeBase(); genFixtures();
    genProduce(); genPackaged(); genTreats(); genMicro(); genOffice(); genKitchen(); genToys(); genSea(); genCon(); genFarm(); genHood(); genDino(); genBeach(); genPark(); genCity(); genSpace(); genPicnic();
    with(0, 0, 1);
}
