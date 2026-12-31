// dragana.h - Dragana as she was picked (sketch 2): side ponytail, pink track jacket, black leggings, white fur slippers, and her phone.
// Head and hair are those of the sketches in dragana_art.h, everything below the neck is from here.
#pragma once
#include "dragana_art.h"

namespace jugo {
static const Dye TIGHT = { rgb(0x040406), rgb(0x100F14), rgb(0x34323C), rgb(0x74727E), .5f }, PLUSH = { rgb(0x8890B0), rgb(0xE4E6F0), rgb(0xFFFFFF), rgb(0xFFFFFF), 0 }, CASE = { rgb(0x105C60), rgb(0x30B8B0), rgb(0x90F0E0), rgb(0xFFFFFF), .6f }, NAIL = { rgb(0x901020), rgb(0xE02840), rgb(0xFF7080), rgb(0xFFFFFF), 0 };
static const Girl DRAGANA = { PONY, NONE, TRACKSUIT, HIP, WAVE, { rgb(0x140A08), rgb(0x3E2116), rgb(0x70442C), rgb(0xB07C54), .4f }, 0x8C5420, 0x58A0D0, 0xE05080, { 6, 5 } };

// a roll of fake fur: tufts all around, and shorter ones on it
static void plush(Canvas& c, const Limb& l, u32 seed) {
    Rng g(seed); const int n = (int)l.p.size(); struct Tuft { Pt a, b; }; std::vector<Tuft> v; for (int i = 0; i < n * 5; i++) { const int k = g.i(n); const float a = g.r(0, TAU), r = l.r[k] - 1; v.push_back({ { l.p[k].x + cosf(a) * r, l.p[k].y + sinf(a) * r }, { l.p[k].x + cosf(a + .3f) * (r + 2.2f), l.p[k].y + sinf(a + .3f) * (r + 2.2f) + .5f } }); }
    c.line(l, 2); for (auto& t : v) c.hair({ t.a, t.b, { t.b.x + (t.b.x - t.a.x) * .3f, t.b.y + (t.b.y - t.a.y) * .3f } }, 2.1f, 1.7f); for (auto& t : v) c.hair({ t.a, { (t.a.x + t.b.x) / 2, (t.a.y + t.b.y) / 2 }, t.b }, 1.2f, .7f, PLUSH.mid); c.fill(l, PLUSH);
    for (int i = 0; i < n; i++) { const int k = g.i(n); const float a = g.r(0, TAU), r = l.r[k] * g.r(.1f, .75f), x = l.p[k].x + cosf(a) * r, y = l.p[k].y + sinf(a) * r; c.hair({ { x, y }, { x + .6f, y + 1.4f }, { x + 1.2f, y + 2.8f } }, .7f, .4f, i % 2 ? rgb(0xFFFFFF) : rgb(0xB8BED4)); }
}
static void slipper(Canvas& c, float x, bool f) {           // x: the ankle. Two bands of fur, open at the toes
    auto P = [&](Path p) { for (auto& q : p) q.x = x + (f ? -q.x : q.x); return p; }; auto X = [&](float a) { return x + (f ? -a : a); };
    plush(c, Limb(P({ { -9, 543 }, { 20, 545 }, { 50, 545 } }), { 4, 4, 4.5f }), f ? 3 : 4); const Limb foot(P({ { 0, 508 }, { 1, 526 }, { 22, 531 }, { 43, 535 } }), { 9, 11, 9.5f, 7 }); c.put(foot, FAIR, 2); static const float T[][3] = { { 52, 534, 4.8f }, { 50, 538, 3.6f }, { 46, 540.5f, 3.3f }, { 41, 542, 3 } }; for (int i = 3; i >= 0; i--) { c.put(Oval(X(T[i][0]), T[i][1], T[i][2] + .8f, T[i][2]), FAIR, 1.2f); c.fill(Oval(X(T[i][0] + 2.2f), T[i][1] - .4f, T[i][2] * .5f, T[i][2] * .5f), NAIL); } c.fill(Limb(P({ { 22, 531 }, { 43, 535 } }), { 7, 5 }), FAIR);
    plush(c, Limb(P({ { 17, 520 }, { 16, 530 }, { 13, 539 } }), { 8.5f, 9, 7.5f }), f ? 5 : 6); plush(c, Limb(P({ { 38, 525 }, { 37, 533 }, { 35, 541 } }), { 7.5f, 8, 6.5f }), f ? 7 : 8);
}
static Limb legging(const Path& p, float to) { const Path q = curve(p, false, 8); const int n = (int)(q.size() * to); Path s(q.begin(), q.begin() + n); std::vector<float> r; static const float R[] = { 24, 23, 19.5f, 15, 13.5f, 14.5f, 11.5f, 8.8f, 8.4f }; for (int i = 0; i < n; i++) { const float u = i / (float)(q.size() - 1) * 7.99f; const int k = (int)u; r.push_back(R[k] + (R[k + 1] - R[k]) * (u - k)); } return Limb(s, r, 1); }

static void drawHer(Canvas& c) {
    const float down = 15; c.oy -= down; backHair(c, DRAGANA); c.oy += down;
    // she stands on one leg and rests the other
    const Path A = { { 191, 378 }, { 184, 440 }, { 188, 516 } }, B = { { 230, 378 }, { 247, 438 }, { 250, 516 } }; slipper(c, 188, true); slipper(c, 250, false); const Limb a = legging(A, .93f), b = legging(B, .93f); const Oval hips(210, 372, 43.5f, 25); c.group({ &a, &b, &hips }, TIGHT, 2.6f);
    c.hair({ { 210, 388 }, { 210, 404 } }, 1.5f, .6f, rgb(0x000000)); for (int k = 0; k < 2; k++) { c.hair(k ? Path{ { 236, 440 }, { 244, 446 }, { 255, 443 } } : Path{ { 176, 443 }, { 184, 448 }, { 193, 445 } }, 1, .4f, rgb(0x6C6478)); c.hair(k ? Path{ { 241, 499 }, { 249, 502 }, { 257, 499 } } : Path{ { 180, 499 }, { 187, 502 }, { 195, 499 } }, 1, .5f, rgb(0x6C6478)); }
    // the arms, then the jacket over them in one piece
    const Path L = { { 169, 285 }, { 126, 324 }, { 163, 357 } }, R = { { 251, 285 }, { 285, 338 }, { 303, 286 } }; const Limb la(L, { 12, 10, 7.5f }, 10), ra(R, { 12, 10, 7.5f }, 10); c.put(la, FAIR, 2); c.put(ra, FAIR, 2); auto sleeve = [](const Limb& l) { const size_t n = (size_t)(l.p.size() * .86f); std::vector<float> r; for (size_t i = 0; i < n; i++) r.push_back(l.r[i] + 3.6f); return Limb(Path(l.p.begin(), l.p.begin() + n), r, 1); }; const Limb ls = sleeve(la), rs = sleeve(ra);
    const Blob body(mirrored({ { 210, 260 }, { 234, 263 }, { 255, 275 }, { 255, 294 }, { 256, 308 }, { 247, 325 }, { 238, 345 }, { 246, 366 }, { 251, 379 }, { 210, 387 } }), 40); c.group({ &body, &ls, &rs }, PINKS, 2.6f);
    const C3 deep = PINKS.dark, soft = mix(PINKS.dark, PINKS.mid, .45f); c.air(191, 299, 20, 15, PINKS.light, .8f, body); c.air(229, 299, 20, 15, PINKS.light, .8f, body); for (int f = 0; f < 2; f++) { const bool k = f == 1; c.air(flipX(231, k), 322, 24, 10, soft, .7f, body); c.hair(flipP({ { 216, 314 }, { 228, 319 }, { 241, 316 }, { 249, 307 } }, k), 1.1f, .4f, soft); c.hair(flipP({ { 239, 307 }, { 243, 297 }, { 243, 286 } }, k), 1.5f, .5f, deep); c.hair(flipP({ { 238, 348 }, { 229, 351 }, { 219, 349 } }, k), 1.2f, .4f, deep); c.hair(flipP({ { 236, 338 }, { 228, 340 } }, k), 1, .4f, soft); }
    c.fill(Limb({ { 164, 381 }, { 210, 386 }, { 256, 381 } }, { 5.5f, 5.5f, 5.5f }), WHITE, &body); c.hair({ { 164, 375 }, { 210, 380 }, { 256, 375 } }, 1, 1, deep); c.hair({ { 210, 280 }, { 210, 330 }, { 210, 380 } }, 1.9f, 1.9f, rgb(0xFFFFFF)); c.hair({ { 212.4f, 280 }, { 212.4f, 330 }, { 212.4f, 380 } }, .9f, .9f, deep); c.put(Limb({ { 210, 289 }, { 210, 297 } }, { 2.6f, 2.6f }), GOLD, 1);
    for (int s = 0; s < 2; s++) { const Limb& l = s ? rs : ls; for (int k = 0; k < 2; k++) { Path q; for (size_t i = 1; i < l.p.size(); i += 2) { const float dx = l.p[i].x - l.p[i - 1].x, dy = l.p[i].y - l.p[i - 1].y, e = (s ? -1.f : 1.f) * (1.5f + k * 5.5f) / (hypotf(dx, dy) + .001f); q.push_back({ l.p[i].x - dy * e, l.p[i].y + dx * e }); } c.fill(Limb(q, { 1.5f, 1.5f }, 2), WHITE, &l); }
        const size_t n = l.p.size() - 1; c.put(Limb({ l.p[n - 1], l.p[n] }, { l.r[n] - .6f, l.r[n] - .6f }), WHITE, 1.6f); }
    c.hair({ { 128, 314 }, { 134, 322 }, { 131, 332 } }, 1.2f, .4f, deep); c.hair({ { 284, 324 }, { 279, 331 }, { 284, 338 } }, 1.2f, .4f, deep);
    auto F = [&](const Path& p, float r0, float r1) { c.put(Limb(p, { r0, r0, r1 }), FAIR, 1.4f); };
    // one hand on the hip: four fingers in front, the thumb is behind her
    for (int i = 3; i >= 0; i--) { const float e = i == 3 ? 4.f : i == 0 ? 2.f : 0; F({ { 164, 356.f + i * 4 }, { 176, 357.f + i * 6.2f }, { 188 - e, 361.f + i * 6.8f } }, 4.7f, 3.7f); c.fill(Oval(189 - e, 361.f + i * 6.8f, 2.7f, 2.4f), NAIL); } c.fill(Oval(164, 361, 8, 9.5f), FAIR);
    // the phone: we see its back and the back of her left hand, so the thumb is on the right
    const float turn = .14f, ct = cosf(turn), st = sinf(turn); auto P = [&](float u, float v) { return Pt{ 302 + u * ct - v * st, 250 + u * st + v * ct }; }; auto Q = [&](Path p) { for (auto& q : p) q = P(q.x, q.y); return p; };
    F(Q({ { 13, 28 }, { 19, 12 }, { 15, -3 } }), 5.2f, 4); const Blob phone(Q({ { -14, -30 }, { -11, -33 }, { 11, -33 }, { 14, -30 }, { 14, 24 }, { 11, 27 }, { -11, 27 }, { -14, 24 } }), 5, false); c.put(phone, CASE, 2.2f); const Blob cam(Q({ { -11.5f, -30 }, { 1, -30 }, { 1, -15 }, { -11.5f, -15 } }), 3, false); c.put(cam, NIGHT, 1); for (int i = 0; i < 3; i++) { const Pt q = P(i == 2 ? -2.2f : -8.2f, i == 0 ? -26.5f : i == 1 ? -18.7f : -22.6f); c.fill(Oval(q.x, q.y, 2.3f, 2.3f), i == 2 ? WHITE : NAVY); }
    const Pt m = P(6, 32); c.put(Oval(m.x, m.y, 12, 11, .3f), FAIR, 1.6f); for (int i = 3; i >= 0; i--) { const float v = -3.f + i * 7.6f, e = i == 0 ? -1.f : i == 3 ? 3.f : -2; F(Q({ { 11.f - i * .6f, 23.f + i * 2.4f }, { 4, v + 5 }, { -13 + e, v } }), 4.8f, 3.8f); const Pt t = P(-14 + e, v - .2f); c.fill(Oval(t.x, t.y, 2.8f, 2.4f), NAIL); } c.fill(Oval(m.x + 1, m.y - 1, 9.5f, 9), FAIR); c.fill(Limb({ { m.x, m.y }, { 303, 290 } }, { 7, 7 }), FAIR);
    // head and collar
    c.oy -= down; face(c, DRAGANA, 249); c.oy += down; c.put(Limb({ { 187, 263 }, { 197, 273 }, { 209, 281 } }, { 5.5f, 6, 4 }), PINKS, 1.8f); c.put(Limb({ { 233, 263 }, { 223, 273 }, { 211, 281 } }, { 5.5f, 6, 4 }), PINKS, 1.8f); c.oy -= down; frontHair(c, DRAGANA); c.oy += down;
}
static Pic dosDragana(float s) { Pic c((int)(290 * s), (int)(545 * s), s, 80, 18); c.dos = true; drawHer(c); return c; }
static Pic draganaSheet() {
    Pic p(640, 336, 1); p.dos = true; box(p, 0, 0, 640, 336, 0x5890A8); shadowOn(p, 81, 322, 58, 6); stick(p, dosDragana(.60f), 4, 5); box(p, 184, 14, 166, 150, 0xE8DCB8); { Pic c(166, 150, .66f, 98, 64); c.dos = true; drawHer(c); stick(p, c, 184, 14); } box(p, 184, 176, 166, 146, 0xE8DCB8); { Pic c(166, 146, .95f, 132, 408); c.dos = true; drawHer(c); stick(p, c, 184, 176); }
    shadowOn(p, 462, 322, 78, 6); shadowOn(p, 582, 322, 40, 5); Pose q; q.elbow = { 380, 362 }; q.hand = { 364, 296 }; stick(p, dosJugo(q, .40f), 370, 104); stick(p, dosDragana(.40f), 529, 113); return p;
}
}
