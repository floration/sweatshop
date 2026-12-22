// hazard.h - what bosses do to the room. Every hazard shows where it will be before it hurts (warn), and has one clear answer:
// jump the rings and low beams, leave the marked spots, find the gap in the wall, stand in the safe circle.
#pragma once
#include "game.h"

Haz& Game::haz(int kind, int style, vec3 p, float r, float warn, float life, float dmg) {
    if (hz.size() > 180) hz.erase(hz.begin());
    Haz h; memset(&h, 0, sizeof h); h.kind = kind; h.style = style; h.p = p; h.r = r; h.warn = warn; h.life = life; h.dmg = dmg; h.r2 = 3.2f; hz.push_back(h); return hz.back();
}
void Game::updateHaz(float dt) {
    if (boss < 0 || boss >= (int)mobs.size() || mobs[boss].type < M_BOSS) { hz.clear(); return; }
    int s = mobs[boss].type - M_BOSS; vec3 A = arenaCenter(s), bc = mobs[boss].p + V(0, MD[M_BOSS + s].size * 0.5f, 0); float R = arenaR(s), fy = A.y; std::vector<Haz> add;
    bool low = pos.y > fy - 4 && pos.y < fy + 3.2f;
    for (size_t i = 0; i < hz.size();) {
        Haz& h = hz[i]; h.t += dt; float a = h.t - h.warn, dx = pos.x - h.p.x, dz = pos.z - h.p.z, dist = sqrtf(dx * dx + dz * dz); bool live = a >= 0, first = live && !h.on, dead = a > h.life; if (first) h.on = true; vec3 up = V(0, 0.6f, 0);
        auto hurt = [&](vec3 from) { float was = hp; hurtPlayer(h.dmg, from); if (hp >= was) return; if (h.style == 2 && !wears(I_COAT) && !wears(I_SUIT)) body = tmax(30.0f, body - 0.5f); if (h.style == 5 && !coolGear()) body = tmin(44.0f, body + 0.5f); };
        switch (h.kind) {
        case HZ_RING: { float r = a * h.sp; dead = r > h.r; if (live && !h.hit && fabsf(dist - r) < 0.7f && low && (ground || pos.y < fy + 0.7f)) { h.hit = true; hurt(h.p); } break; }
        case HZ_SPIKE: if (first) { sfx(h.style == 5 ? S_FIRE : h.style == 2 || h.style == 4 ? S_ICE : S_BREAK, h.p, 0.7f, 0.7f); burst(h.p + up, HB[h.style], 5, 5); if (h.r > 2.4f) shake = tmax(shake, 0.35f); } if (live && a < 0.3f && !h.hit && dist < h.r + 0.25f && pos.y < fy + h.r2 && pos.y > fy - 4) { h.hit = true; hurt(h.p); } if (live) glow(h.p + V(0, 1.6f, 0) + norm(V(dx, 0.01f, dz)) * (h.r + 1), 6, h.style == 1 ? V(0.5f, 1.3f, 0.8f) : h.style < 4 ? V(1, 0.95f, 0.9f) : V(1.2f, 0.6f, h.style == 4 ? 1.5f : 0.3f)); break;
        case HZ_FALL: if (first) { sfx(h.style == 2 ? S_ICE : S_BOOM, h.p, 0.7f, 1.2f); burst(h.p + up, HB[h.style], 8, 6); shake = tmax(shake, clampf(0.5f - dist * 0.03f, 0, 0.5f)); if (dist < h.r + 0.3f && pos.y < fy + 8) hurt(h.p); if (h.gap > 0) { Haz q = h; q.kind = HZ_POOL; q.t = 0; q.warn = 0; q.life = h.gap; q.r = h.r * 0.9f; q.dmg = h.dmg * 0.45f; q.on = false; add.push_back(q); } } break;
        case HZ_BEAM: {
            vec3 o = h.p; if (h.gap > 0.5f) { o = bc; if (h.gap > 1.5f) o.y = fy + 0.35f; } h.p = o; if (live) h.q[0].x += h.sp * dt; if (h.q[1].y > 0) h.q[0].y = (fy + 0.5f - o.y) / h.q[1].y; float an = h.q[0].x; vec3 d = norm(V(sinf(an), h.q[0].y, -cosf(an))); h.d = d; iv3 hit, pv; float t = h.len; if (h.style != 3 && !w.ray(o, d, h.len, hit, pv, t, false)) t = h.len; h.r2 = t;
            if (live && !dead) { float al = dot(pos + V(0, 0.9f, 0) - o, d); vec3 q = o + d * al; float py = clampf(q.y, pos.y, pos.y + 1.75f); if (al > 0 && al < t + 0.4f && len(V(pos.x, py, pos.z) - q) < h.r + 0.3f) hurt(o); glow(o + d * t * 0.9f, 6, V(1.2f, 0.7f, h.style == 5 ? 0.2f : 1.2f)); h.q[1].x -= dt; if (h.style == 5 && h.q[1].x <= 0) { h.q[1].x = 0.22f; vec3 e = o + d * t; if (e.y < fy + 1) { Haz q2 = h; q2.kind = HZ_POOL; q2.p = V(e.x, fy, e.z); q2.t = 0; q2.warn = 0; q2.life = 3.5f; q2.r = 1.5f; q2.dmg = h.dmg * 0.5f; q2.gap = 0; add.push_back(q2); } } } break; }
        case HZ_WALL: { if (live) h.p += h.d * h.sp * dt; dead = dot(h.p - A, h.d) > R + 1; vec3 n = V(-h.d.z, 0, h.d.x), o = pos - h.p; float al = dot(o, h.d), la = dot(o, n); if (al > -8 && al < 24) glow(h.p + n * la + h.d * 2.5f + V(0, 2.2f, 0), 13, h.style == 5 ? V(1.4f, 0.6f, 0.2f) : V(0.9f, 0.8f, 0.65f)); if (live && fabsf(al) < 0.6f && fabsf(la) < R + 2 && pos.y > fy - 4) { if (h.gap < 0 ? pos.y < fy + 0.75f : fabsf(la - h.r) > h.gap && pos.y < fy + 4.5f) hurt(pos - h.d); } break; }
        case HZ_POOL: if (dist < h.r && pos.y < fy + 0.6f && pos.y > fy - 1 && !dead) hurt(h.p); if (dist < 25) glow(h.p + up, h.r * 2.5f, h.style == 5 ? V(1.2f, 0.45f, 0.1f) : V(0.8f, 0.2f, 0.3f)); break;
        case HZ_CLOUD: { vec3 to = pos + V(0, 1, 0) - h.p; float l = len(to); if (live) h.p += to * (h.sp * dt / tmax(l, 0.5f)); if (live && !dead && l < h.r) hurt(h.p); break; }
        case HZ_MINE: if ((live && dist < 2.3f && low) || dead) { dead = false; h.kind = HZ_SPIKE; h.t = 0; h.warn = 0.55f; h.life = 0.5f; h.r = 2.7f; h.on = false; sfx(S_SQUISH, h.p, 0.8f, 1.7f); } break;
        case HZ_ROLL: if (live) { vec3 n = h.p + h.d * (h.sp * dt), e = n + h.d * h.r; float ox = e.x - A.x, oz = e.z - A.z; if (ox * ox + oz * oz > (R - 0.5f) * (R - 0.5f) || w.solid(ifloor(e.x), ifloor(fy + 0.6f), ifloor(e.z))) { vec3 t = V(pos.x - h.p.x + rnd(-5, 5), 0, pos.z - h.p.z + rnd(-5, 5)); vec3 in_ = V(A.x - h.p.x, 0, A.z - h.p.z); t = norm(t + V(0.001f, 0, 0)); if (sqrtf(ox * ox + oz * oz) > R - 1 && dot(t, in_) < 0) t = norm(in_ + V(0.001f, 0, 0)); h.d = t; sfx(S_CLINK, h.p, 0.8f, 0.5f); } else h.p = n; if (!dead && dist < h.r + 0.35f && pos.y < fy + h.r * 1.7f && pos.y > fy - 2) hurt(h.p - h.d); if (fmodf(h.t, 0.3f) < dt) sfx(h.style == 6 ? S_MACHINE : S_DIG, h.p, 0.5f, 0.5f); } break;
        case HZ_STRIP: { if (live && (h.style == 7 || h.style == 3)) glow(h.p + h.d * clampf(dx * h.d.x + dz * h.d.z, 0, h.len) + V(0, 3, 0), 10, V(1.3f, 0.6f, 0.6f)); if (first) sfx(h.style == 4 ? S_ZAP : h.style == 7 ? S_SQUISH : S_SWING, h.p + h.d * tmin(h.len * 0.5f, 12.0f), 0.9f, 0.7f); vec3 n = V(-h.d.z, 0, h.d.x), o = pos - h.p; float al = dot(o, h.d), la = dot(o, n); if (live && a < 0.18f && !h.hit && al > -0.3f && al < h.len && fabsf(la) < h.r + 0.25f && pos.y < fy + h.r2 && pos.y > fy - 4) { h.hit = true; hurt(h.p); } break; }
        case HZ_CAGE: { float r = lerpf(h.r, h.len, clampf(a / tmax(h.life, 0.1f), 0, 1)); if (live && !dead && dist > r && pos.y < fy + 9 && pos.y > fy - 4) hurt(pos + norm(V(dx, 0, dz)) * 1.0f); break; }
        case HZ_SAFE: if (first) { bool ok = false; for (auto& q : h.q) if (sqrtf((pos.x - q.x) * (pos.x - q.x) + (pos.z - q.z) * (pos.z - q.z)) < h.r + 0.2f) ok = true; sfx(S_SPLASH, pos, 1.2f, 0.5f); shake = tmax(shake, 0.6f); if (!ok && pos.y < fy + 3.2f && pos.y > fy - 4) hurt(pos); } break;
        case HZ_PUSH: if (live && !dead && hp > 0 && len(V(pos.x - A.x, 0, pos.z - A.z)) < R - 0.5f) vel += h.d * (h.sp * dt * (ground ? 1.0f : 0.25f)); break;
        }
        if (dead) hz.erase(hz.begin() + i); else i++;
    }
    for (auto& h : add) hz.push_back(h);
}
