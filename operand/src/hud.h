// hud.h - what lies over a match: rings and lines on the ground, bars, the map, what is selected, the card, messages.
#pragma once
#include "app.h"

static const vec3 RING_OWN = { .45f, 1.7f, .6f }, RING_FOE = { 1.9f, .35f, .2f }, RING_ANY = { 1.3f, 1.2f, .9f };
static const Rgba C_ORE = { 1.0f, .60f, .30f, 1 }, C_GRAIN = { 1.0f, .85f, .35f, 1 }, C_FLUX = { .45f, .95f, .75f, 1 };

inline void App::worldMarks(Seat& s, View& v, int) {
    Sim& sm = m->s;
    World& w = sm.w;
    auto ring = [&](const Ent& e, vec3 c, float a, float wide) {
        vec3 p = mix(e.was, e.p, alpha);
        Scene::groundRing(v.fx, w, p, DEF[e.kind].radius + (isBuilding(e.kind) ? .5f : .25f), wide, c, a, 0, 1, .14f, sm.air(e));
    };
    int n = 0;
    for (u32 id : s.sel) {
        Ent* e = sm.get(id);
        if (!e || n++ > 150) continue;
        ring(*e, mine(s, *e) ? RING_OWN : e->owner < PLAYERS && s.player >= 0 && sm.foe(s.player, e->owner) ? RING_FOE : RING_ANY, .8f, isBuilding(e->kind) ? .28f : .14f);
    }
    if (Ent* e = sm.get(s.pointed))
        if (!s.drag) ring(*e, mine(s, *e) ? V(1.2f, 1.6f, 1.2f) : e->owner < PLAYERS && s.player >= 0 && sm.foe(s.player, e->owner) ? RING_FOE : RING_ANY, .55f, isBuilding(e->kind) ? .16f : .08f);
    for (const Marker& q : s.marks) {
        float k = q.t / .55f;
        Scene::groundRing(v.fx, w, q.p, 2.2f * (1 - k) + .15f, .16f, q.c, 1 - k * k, 0, 1, .16f, true);
        Scene::groundRing(v.fx, w, q.p, .12f, .22f, q.c, 1 - k, 0, 1, .16f, true);
    }
    // where new troops go, and what is still to be done
    n = 0;
    for (u32 id : s.sel) {
        Ent* e = sm.get(id);
        if (!e || !mine(s, *e)) continue;
        if (isBuilding(e->kind) && e->hasRally && n++ < 12 && (e->kind == B_HALL || (e->kind >= B_BARRACKS && e->kind <= B_AIRFIELD))) {
            Scene::groundLine(v.fx, w, e->p, e->rally, .09f, V(.4f, 1.0f, 1.9f), .4f);
            Scene::groundRing(v.fx, w, e->rally, .7f, .14f, V(.4f, 1.0f, 1.9f), .7f);
        }
        if (isUnit(e->kind) && (s.shift || e->nq > 1) && n++ < 24 && s.sel.size() < 60) {
            vec3 from = e->p;
            for (int i = 0; i < e->nq; i++) {
                if (e->q[i].type == O_GATHER || e->q[i].type == O_HOLD) break;
                bool red = e->q[i].type == O_AMOVE || e->q[i].type == O_ATTACK;
                Scene::groundLine(v.fx, w, from, e->q[i].p, .05f, red ? V(1.6f, .4f, .25f) : V(.5f, 1.5f, .6f), .3f);
                from = e->q[i].p;
            }
        }
        if (e->kind == U_LONGBOW && s.sel.size() <= 4) Scene::groundRing(v.fx, w, e->p, DEF[U_LONGBOW].range, .25f, V(1.4f, .8f, .3f), .28f);
        if (e->kind == B_TURRET && s.sel.size() <= 4) Scene::groundRing(v.fx, w, e->p, DEF[B_TURRET].range, .25f, V(1.4f, .8f, .3f), .28f);
    }
    // sites that somebody is on the way to
    Stage g;
    g.near_ = g.far_ = v.ghost;
    g.ghost = 1, g.paintAll = true;
    if (s.player >= 0)
        for (Ent& e : sm.e)
            if (e.kind == U_HAULER && mine(s, e))
                for (int i = 0; i < e.nq; i++)
                    if (e.q[i].type == O_BUILD) {
                        Pose p;
                        p.kind = e.q[i].k, p.id = 3, p.time = sc.time, p.grow = 0;
                        p.at = standing(e.q[i].p, w.east(e.q[i].p), w.upAt(e.q[i].p));
                        p.aim = p.at.z;
                        g.tint = V(.25f, .6f, 1.1f);
                        if (Scene::vis(v, w, e.q[i].p, 8) >= 0) pose(g, p);
                    }
    if (s.mode == MD_PLACE) {
        v.grid = true;
        v.fert = s.what == B_FARM;
        if (s.hasAt) {
            vec3 at = sm.snap(s.what, s.at);
            const bool ok = !sm.canPlace(s.what, at, s.player);
            Pose p;
            p.kind = s.what, p.id = 3, p.time = sc.time, p.grow = .6f;
            p.at = standing(at, w.east(at), w.upAt(at));
            p.aim = p.at.z;
            g.tint = ok ? V(.25f, 1.1f, .4f) : V(1.3f, .2f, .12f);
            pose(g, p);
            Scene::groundRing(v.fx, w, at, DEF[s.what].radius, .2f, ok ? RING_OWN : RING_FOE, .8f);
            if (s.what == B_TURRET) Scene::groundRing(v.fx, w, at, DEF[B_TURRET].range, .25f, V(1.4f, .8f, .3f), .4f);
            if (s.what == B_HALL) // where it would reach the ore
                for (const Spot& q : w.spots)
                    if (len(q.p - at) < 60) Scene::groundRing(v.fx, w, w.ground(q.p), DEF[B_HALL].radius + .6f, .18f, V(.4f, 1.0f, 1.9f), .6f);
        }
    }
    if (s.alt && s.hasAt && s.player >= 0) {
        Scene::groundRing(v.fx, w, s.at, POW[P_BARRAGE].radius, .15f, V(1.7f, .5f, .2f), .5f);
        Scene::groundRing(v.fx, w, s.at, POW[P_MEND].radius, .12f, V(.3f, 1.5f, .7f), .4f);
    }
    // the other commanders
    if (!attract)
        for (int i = 0; i < PLAYERS; i++) {
            const Player& P = sm.pl[i];
            if (!P.in || !P.alive || P.bot || i == s.player || dot(P.cam, P.cam) < 1) continue;
            if (s.player >= 0 && sm.foe(s.player, i)) continue;
            vec3 up = w.upAt(P.cam), p = w.surface(P.cam) + up * 11;
            if (len(p - v.cam) < 4) continue;
            Stage d;
            d.near_ = v.near_, d.far_ = v.far_, d.tint = TEAMCOL[i];
            d.put(M_DRONE, standing(p, w.east(p), up), 1.6f, 1.6f, 1.6f);
        }
}

inline void App::minimap(Seat& s, int k) {
    Sim& sm = m->s;
    const Rect r = mapRect(s);
    const MapView mv = mapView(s, r.x, r.y, r.w, r.h);
    u.panel(r.x - 7 * S, r.y - 7 * S, r.w + 14 * S, r.h + 14 * S);
    u.quad(r.x, r.y, r.w, r.h, { 1, 1, 1, 1 }, 3.0f + k, mv.cu - .5f, mv.cv - .5f, mv.cu + .5f, mv.cv + .5f);
    const float z = (s.bigMap ? 9.0f : 4.6f) * S;
    for (int pass = 0; pass < 2; pass++)
        for (Ent& e : sm.e) {
            if (!e.kind || (pass == 0) != isRes(e.kind) || !shows(s, e)) continue;
            float x, y;
            onMap(mv, e.p, x, y);
            if (isRes(e.kind)) {
                Rgba c = e.kind == R_ORE ? C_ORE : C_FLUX;
                u.quad(x - z * .22f, y - z * .22f, z * .44f, z * .44f, c * .8f);
                continue;
            }
            float q = isBuilding(e.kind) ? z * (e.kind == B_HALL ? 1.5f : 1.0f) : z * .62f;
            vec3 c = TEAMCOL[e.owner] * 1.25f + V(.08f, .08f, .08f);
            u.quad(x - q * .5f - 1, y - q * .5f - 1, q + 2, q + 2, { 0, 0, 0, .7f });
            u.quad(x - q * .5f, y - q * .5f, q, q, rgba(mine(s, e) ? mix(c, V(1, 1, 1), .35f) : c));
        }
    // you, and which way you look
    float x0, y0, x1, y1;
    onMap(mv, s.pos, x0, y0);
    onMap(mv, m->s.w.baseAt(s.pos + s.f * 9), x1, y1);
    float dx = x1 - x0, dy = y1 - y0, l = tmax(.01f, sqrtf(dx * dx + dy * dy));
    if (l < r.w * .3f) {
        dx *= 9 * S / l, dy *= 9 * S / l;
        u.tri(x0 + dx * 1.4f, y0 + dy * 1.4f, x0 - dx * .7f - dy * .8f, y0 - dy * .7f + dx * .8f, x0 - dx * .7f + dy * .8f, y0 - dy * .7f - dx * .8f, { 0, 0, 0, .8f });
        u.tri(x0 + dx, y0 + dy, x0 - dx * .5f - dy * .55f, y0 - dy * .5f + dx * .55f, x0 - dx * .5f + dy * .55f, y0 - dy * .5f - dx * .55f, INK);
    }
    if (s.hurt > 0) {
        onMap(mv, s.lastAlert, x0, y0);
        u.disc(x0, y0, (8 + 26 * s.hurt) * S, BAD * .9f, true);
    }
}

inline void App::hud(Seat& s, View& v, int k, const Keys& key) {
    Sim& sm = m->s;
    const float X = (float)s.x, Y = (float)s.y, WW = (float)s.w, HH = (float)s.h;
    const Player* P = s.player >= 0 ? &sm.pl[s.player] : 0;
    const float dtc = fmodf(now, 1.0f);
    // ---- bars over heads
    for (Ent& e : sm.e) {
        if (!e.kind || e.owner >= PLAYERS || !shows(s, e)) continue;
        const Def& D = DEF[e.kind];
        const bool b = isBuilding(e.kind);
        bool sel = e.id == s.pointed || s.alt;
        const bool hurt = e.hp < D.hp - .5f && sm.done(e), work = b && (e.nqueue || !sm.done(e)) && mine(s, e), ripe = e.kind == B_FARM && mine(s, e) && sm.done(e) && e.grow >= 1;
        if (!sel && !hurt && !work && !ripe) {
            for (u32 id : s.sel) sel |= id == e.id;
            if (!sel || (b && !hurt)) continue;
        }
        float d = len(e.p - v.cam);
        if (d > (b ? 170 : 120)) continue;
        vec3 up = sm.w.upAt(e.p);
        float x, y;
        if (!proj(v, b ? e.p + up * (TALL_OF[e.kind] + .8f) : mid(e) + up * (D.radius * .6f + (e.kind == U_STILT ? 2.0f : 1.0f)), x, y) || x < X || x > X + WW || y < Y || y > Y + HH) continue;
        if (Scene::vis(v, sm.w, e.p, 2) < 0) continue;
        const float px = HH / (2 * v.ty * d), bw = clampf(D.radius * (b ? .9f : 1.5f) * px, 14 * S, 90 * S) * 2 * .5f, bh = tmax(3.0f, 4 * S), q = clampf(e.hp / D.hp, 0, 1);
        if (sm.done(e) && (hurt || sel)) {
            u.quad(x - bw * .5f - 1, y - 1, bw + 2, bh + 2, { 0, 0, 0, .75f });
            u.quad(x - bw * .5f, y, bw * q, bh, q > .6f ? GOOD : q > .3f ? AMB : BAD);
        }
        if (work) {
            float g = sm.done(e) ? e.prog : e.build;
            u.quad(x - bw * .5f - 1, y + bh + 1, bw + 2, bh + 2, { 0, 0, 0, .75f });
            u.quad(x - bw * .5f, y + bh + 2, bw * g, bh, { .45f, .75f, 1.0f, 1 });
        }
        if (ripe) { // cut me
            float z = clampf(5.5f * px, 26 * S, 58 * S), bob = fabsf(sinf(now * 4)) * 5 * S;
            u.disc(x, y - z * .6f - bob, z * .62f, { .05f, .05f, .04f, .75f });
            u.sym(IC_CUT, x - z * .38f, y - z * .98f - bob, z * .76f, AMB);
            u.quad(x - z * .5f, y - bob + 2, z * (1 - e.ripe / RIPE_WINDOW), 3 * S, AMB);
        }
    }
    for (const Floater& q : s.floats) {
        float x, y;
        if (proj(v, q.p + sm.w.upAt(q.p) * (4 + q.t * 4), x, y)) u.text(x, y, T_BIG, q.c * (1 - q.t / 1.4f), q.text, 1);
    }
    // ---- sweeping
    float r[4];
    if (s.drag && s.dragBox && boxRect(s, v, r)) {
        for (int i = 0; i < 4; i++) r[i] = clampf(r[i], i & 1 ? Y : X, i & 1 ? Y + HH : X + WW);
        u.quad(r[0], r[1], r[2] - r[0], r[3] - r[1], { .4f, 1, .5f, .10f });
        u.frame(r[0], r[1], r[2] - r[0], r[3] - r[1], tmax(1.0f, 1.5f * S), GOOD);
    }
    // ---- crosshair
    const Ent* on = sm.get(s.pointed);
    if (!s.cursor && overAt < 0) {
        Rgba c = on && on->owner < PLAYERS && P && sm.foe(s.player, on->owner) ? BAD : on && mine(s, *on) ? GOOD : s.mode ? AMB : INK;
        const float a = 6 * S, b = 14 * S, t = tmax(1.5f, 2 * S);
        for (int i = 0; i < 2; i++) {
            float o = i ? 0.0f : 1.0f;
            Rgba q = i ? c : Rgba{ 0, 0, 0, .6f };
            u.quad(s.cx - b - o, s.cy - t * .5f - o, b - a + 2 * o, t + 2 * o, q), u.quad(s.cx + a - o, s.cy - t * .5f - o, b - a + 2 * o, t + 2 * o, q);
            u.quad(s.cx - t * .5f - o, s.cy - b - o, t + 2 * o, b - a + 2 * o, q), u.quad(s.cx - t * .5f - o, s.cy + a - o, t + 2 * o, b - a + 2 * o, q);
        }
    }
    auto cost = [&](float x, float y, int st, int ore, int grain, int flux, int food) {
        const float ic = L.line[st] * .95f;
        auto one = [&](int sym, int n, Rgba c, bool ok) {
            if (!n) return;
            u.sym(sym, x, y + L.line[st] * .02f, ic, c);
            x += ic + 3 * S;
            x += u.textf(x, y, st, ok ? INK : BAD, 0, "%d", n) + 10 * S;
        };
        one(IC_ORE, ore, C_ORE, !P || P->ore >= ore), one(IC_GRAIN, grain, C_GRAIN, !P || P->grain >= grain), one(IC_FLUX, flux, C_FLUX, !P || P->flux >= flux);
        one(IC_MEN, food, DIM, !P || P->used + food <= P->cap);
    };
    // what is under the crosshair, or what is about to happen
    const float ty = s.cy + (s.cursor ? 26 : 34) * S;
    auto tag = [&](const char* a, const char* b, float wide = 0) { // the dark plate behind one or two lines
        u.plate(s.cx, ty, tmax(wide * S, tmax(L.width(T_TEXT, a), b ? L.width(T_SMALL, b) : 0.0f)), (b ? 44 : 24) * S, 1);
    };
    if (s.mode == MD_PLACE) {
        tag(DEF[s.what].name, s.what == B_FARM ? "" : 0, 110);
        if (s.what != B_FARM) u.plate(s.cx, ty + 26 * S, 110 * S, 22 * S, 1);
        else u.plate(s.cx, ty + 46 * S, 110 * S, 24 * S, 1);
        u.text(s.cx, ty, T_TEXT, AMB, DEF[s.what].name, 1);
        cost(s.cx - 40 * S, ty + 24 * S, T_TEXT, DEF[s.what].ore, DEF[s.what].grain, DEF[s.what].flux, 0);
        if (s.what == B_FARM && s.hasAt) u.textf(s.cx, ty + 48 * S, T_SMALL, INK, 1, "Soil %d%%", (int)(sm.w.fert[sm.w.cellAt(s.at)] * 100 + .5f));
    } else if (s.mode == MD_TARGET) {
        const char* t = s.what == C_AMOVE ? "Attack towards..." : "Patrol to...";
        tag(t, 0);
        u.text(s.cx, ty, T_TEXT, AMB, t, 1);
    } else if (on && !s.drag && !s.over) {
        const bool res = isRes(on->kind), own = on->owner == s.player;
        char b[80] = "";
        Rgba bc = DIM;
        if (res) snprintf(b, sizeof b, on->kind == R_ORE ? "%d ore left" : "%d flux left", on->amount);
        else if (own && !sm.done(*on)) snprintf(b, sizeof b, "Being built: %d%%", (int)(on->build * 100));
        else if (own && on->kind == B_FARM && on->grow >= 1) snprintf(b, sizeof b, "Ripe: click to cut it"), bc = AMB;
        else if (own && on->kind == B_FARM) snprintf(b, sizeof b, "Ripe in %d s", (int)ceilf((1 - on->grow) * RIPE_TIME / (P && P->up[UP_SEED] ? 1.33f : 1)));
        else if (own && on->kind == B_HALL) { // how well its field is worked
            int at = 0, full = 0;
            for (Ent& e : sm.e) {
                if (e.kind == R_ORE && len(e.p - on->p) < 20) full += 2;
                if (e.kind == U_HAULER && mine(s, e) && e.nq && e.q[0].type == O_GATHER && len(e.q[0].p - on->p) < 20)
                    if (Ent* t = sm.get(e.q[0].t)) at += t->kind == R_ORE;
            }
            snprintf(b, sizeof b, "%d / %d haulers on ore", at, full);
            if (at < full) bc = AMB;
        } else if (own && on->kind == B_REFINERY) {
            int at = 0;
            for (Ent& e : sm.e) at += e.kind == U_HAULER && mine(s, e) && e.nq && e.q[0].type == O_GATHER && e.q[0].t == on->id;
            snprintf(b, sizeof b, "%d / 3 haulers", at);
            if (at < 3) bc = AMB;
        } else if (!own)
            snprintf(b, sizeof b, "%s", nameOf(on->owner));
        tag(DEF[on->kind].name, b[0] ? b : 0);
        u.text(s.cx, ty, T_TEXT, res ? AMB : own ? INK : rgba(TEAMCOL[on->owner & 3] * .7f + V(.3f, .3f, .3f)), DEF[on->kind].name, 1);
        if (b[0]) u.text(s.cx, ty + 22 * S, T_SMALL, bc, b, 1);
    }

    // ---- top: the time, and what you have
    const float t = sm.now();
    u.panel(X + WW * .5f - 62 * S, Y + 10 * S, 124 * S, 40 * S);
    u.textf(X + WW * .5f, Y + 16 * S, T_BIG, t > COLLAPSE_AT ? BAD : INK, 1, "%d:%02d", (int)t / 60, (int)t % 60);
    if (t > COLLAPSE_AT - 180 && t < COLLAPSE_AT) u.textf(X + WW * .5f, Y + 54 * S, T_SMALL, AMB, 1, "Collapse in %d:%02d", (int)(COLLAPSE_AT - t) / 60, (int)(COLLAPSE_AT - t) % 60);
    if (P) {
        const float w = 520 * S, x = X + WW - w - 14 * S, y = Y + 10 * S;
        u.panel(x, y, w, 40 * S);
        auto one = [&](float at, int sym, Rgba c, const char* txt, Rgba tc) {
            u.sym(sym, x + at * S, y + 8 * S, 24 * S, c);
            u.text(x + (at + 30) * S, y + 6 * S, T_BIG, tc, txt);
        };
        char b[32];
        snprintf(b, sizeof b, "%d", P->ore), one(16, IC_ORE, C_ORE, b, INK);
        snprintf(b, sizeof b, "%d", P->grain), one(142, IC_GRAIN, C_GRAIN, b, INK);
        snprintf(b, sizeof b, "%d", P->flux), one(258, IC_FLUX, C_FLUX, b, INK);
        const bool full = P->used >= P->cap;
        snprintf(b, sizeof b, "%d/%d", P->used, P->cap), one(368, IC_MEN, full ? BAD : DIM, b, full ? (dtc < .6f ? BAD : INK) : P->cap - P->used <= 3 && P->cap < SUPPLY_MAX ? AMB : INK);
        if (mapRect(s).w > 1 && s.cursor && u.in(x, y, w, 40 * S)) {
            u.panel(x, y + 46 * S, w, 64 * S);
            u.wrap(x + 14 * S, y + 54 * S, w - 28 * S, T_SMALL, INK, "Ore buys nearly everything. Grain feeds soldiers in training, flux builds machines. The last number is how many are fed: Halls and Farms raise it.");
        }
    } else { // looking on: everybody's numbers
        float y = Y + 10 * S;
        const float w = 560 * S, x = X + WW - w - 14 * S;
        for (int i = 0; i < PLAYERS; i++) {
            const Player& q = sm.pl[i];
            if (!q.in) continue;
            u.panel(x, y, w, (q.tuned ? 82 : 34) * S);
            u.quad(x + 12 * S, y + 9 * S, 16 * S, 16 * S, rgba(TEAMCOL[i]));
            if (q.tuned) { // its hands at the moment, its head, and what it is up to
                const Bot& bt = m->bot[i];
                u.textf(x + 38 * S, y + 32 * S, T_SMALL, AMB, 0, "%d APM", liveApm[i]);
                u.quad(x + 122 * S, y + 39 * S, 120 * S, 5 * S, SLOT), u.quad(x + 122 * S, y + 39 * S, 120 * S * clampf(liveApm[i] / (float)tmax(1, q.apm), 0, 1), 5 * S, AMB);
                u.textf(x + 254 * S, y + 32 * S, T_SMALL, DIM, 0, "of %d", q.apm);
                u.textf(x + w - 14 * S, y + 32 * S, T_SMALL, DIM, 2, "Intellect %d   Creativity %d", q.wit, q.craft);
                u.textf(x + 38 * S, y + 55 * S, T_SMALL, q.alive ? INK : DIM, 0, q.alive ? "%s, %s" : "Out of the match", PLAN[bt.plan].name, bt.doing());
            }
            u.text(x + 38 * S, y + 6 * S, T_TEXT, q.alive ? INK : DIM, nameOf(i));
            char b[32];
            auto one = [&](float at, int sym, Rgba c, int n, int m2) {
                u.sym(sym, x + at * S, y + 8 * S, 18 * S, c);
                snprintf(b, sizeof b, m2 ? "%d/%d" : "%d", n, m2);
                u.text(x + (at + 23) * S, y + 7 * S, T_SMALL, INK, b);
            };
            one(170, IC_ORE, C_ORE, q.ore, 0), one(260, IC_GRAIN, C_GRAIN, q.grain, 0), one(345, IC_FLUX, C_FLUX, q.flux, 0), one(425, IC_MEN, DIM, q.used, q.cap);
            y += (q.tuned ? 86 : 38) * S;
        }
        u.textf(X + WW * .5f, Y + 54 * S, T_SMALL, DIM, 1, lab ? "Speed x%d  ( - / + )   F follows the action: %s" : "Looking on   speed x%d  ( - / + )", speed, follow ? "on" : "off");
        if (s.cursor) {
            if (u.button(X + WW * .5f - 80 * S, Y + 76 * S, 74 * S, 28 * S, "Slower", false, speed > 1, T_SMALL)) speed = tmax(1, speed / 2);
            if (u.button(X + WW * .5f + 6 * S, Y + 76 * S, 74 * S, 28 * S, "Faster", false, speed < 16, T_SMALL)) speed = tmin(16, speed * 2);
        }
    }
    minimap(s, k);
    const Rect mr = mapRect(s);
    // ---- messages
    {
        float y = (s.bigMap ? Y + HH - 60 * S : mr.y - 46 * S) - 30 * S;
        const float x = X + 20 * S;
        for (int i = (int)s.alerts.size() - 1; i >= 0; i--, y -= 29 * S) {
            const Alert& a = s.alerts[i];
            const float k = clampf(a.t, 0, 1);
            char b[120];
            snprintf(b, sizeof b, a.times > 1 ? "%s  x%d" : "%s", a.text, a.times);
            u.plate(x, y, L.width(T_TEXT, b), 23 * S, 0, k);
            u.quad(x - 8 * S, y - 2 * S, 3 * S, 27 * S, a.c * k);
            u.text(x + 2 * S, y, T_TEXT, a.c * k, b);
        }
        if (k == 0) {
            int n = 0;
            for (int i = (int)net.chat.size() - 1; i >= 0 && n < 5; i--, n++, y -= 26 * S) {
                char b[220];
                snprintf(b, sizeof b, "%s: %s", nameOf(net.chat[i].slot), net.chat[i].text);
                u.plate(x, y, L.width(T_TEXT, b), 22 * S, 0, .8f);
                u.text(x, y, T_TEXT, INK * (typing ? 1.0f : .85f), b);
            }
            if (typing) {
                u.quad(x - 6 * S, y - 4 * S, 520 * S, 30 * S, PANEL);
                char b[160];
                snprintf(b, sizeof b, "Say: %s%s", say, dtc < .5f ? "_" : "");
                u.text(x, y, T_TEXT, AMB, b);
            }
        }
    }
    if (!P) return;

    // ---- buttons by the map: idle hands and ripe grain
    int idle = 0, ripe = 0, crew = 0, army = 0;
    for (Ent& e : sm.e)
        if (e.kind && mine(s, e)) {
            if (e.kind == U_HAULER) crew++, idle += !e.nq;
            else if (isUnit(e.kind)) army++;
            if (e.kind == B_FARM && sm.done(e) && e.grow >= 1) ripe++;
        }
    if (!s.bigMap) {
        const bool tight = mr.w < 350 * S;
        float bx = mr.x - 7 * S, by = mr.y - 7 * S - 34 * S;
        auto chip = [&](int sym, int n, Rgba c, const char* keyName, int where) {
            const float w = (keyName[0] && !s.pad && !tight ? 94 : 72) * S;
            int h = s.pad ? 0 : u.hot(bx, by, w, 28 * S);
            u.quad(bx, by, w, 28 * S, h ? SLOT : PANEL);
            u.sym(sym, bx + 6 * S, by + 4 * S, 20 * S, c);
            u.textf(bx + 31 * S, by + 4 * S, T_TEXT, c, 0, "%d", n);
            if (!s.pad && !tight) u.text(bx + w - 6 * S, by + 6 * S, T_SMALL, DIM * .8f, keyName, 2, false);
            if (h == 2) go(s, where);
            bx += w + 5 * S;
        };
        chip(IC_IDLE, idle, idle ? (dtc < .5f ? AMB : INK) : DIM, "F1", 0);
        chip(IC_ARMY, army, army ? INK : DIM, "F2", 1);
        chip(IC_CUT, ripe, ripe ? AMB : DIM, "", 5);
        u.quad(bx, by, 74 * S, 28 * S, PANEL); // everybody who digs and builds
        u.icon(U_HAULER, s.player, bx + 4 * S, by, 28 * S);
        u.textf(bx + 36 * S, by + 4 * S, T_TEXT, INK, 0, "%d", crew);
    }

    // ---- the card
    const Rect c = cardRect(s);
    const bool padCard = s.pad && (s.menu || s.alt);
    u.panel(c.x, c.y, c.w, c.h);
    int tip = -1;
    const float sw = 84 * S, sh = 70 * S, gap = 4 * S;
    for (int i = 0; i < 12; i++) {
        const Slot q = s.card[i];
        const float x = c.x + 9 * S + (i & 3) * (sw + gap), y = c.y + 10 * S + (i >> 2) * (sh + gap);
        if (q.act == A_NONE) {
            u.quad(x, y, sw, sh, SLOT * .35f);
            if (padCard && s.padSlot == i) u.frame(x, y, sw, sh, 2 * S, AMB);
            continue;
        }
        const int h = s.pad ? 0 : u.hot(x, y, sw, sh);
        if (h || (padCard && s.padSlot == i)) tip = i;
        if (h == 2) press(s, i, s.shift, false);
        bool rich = true;
        int ore = 0, grain = 0, flux = 0;
        float tm;
        if (q.act == A_TRAIN || q.act == A_BUILD) Sim::itemCost(*P, q.arg, ore, grain, flux, tm), rich = P->ore >= ore && P->grain >= grain && P->flux >= flux;
        const bool dn = !s.pad && !s.alt && key.down[(int)CARDKEY[i]] && !paused && !typing;
        u.quad(x, y, sw, sh, h || dn || q.lit || (padCard && s.padSlot == i) ? Rgba{ .30f, .25f, .13f, .95f } : SLOT);
        const float a = !q.ok ? .28f : rich ? 1 : .55f, z = (ore || grain || flux ? 46 : 42) * S;
        if (q.sym) u.sym(q.icon, x + (sw - z) * .5f + 4 * S, y + 3 * S, z, (q.act == A_AMOVE ? Rgba{ 1, .55f, .40f, 1 } : INK) * a);
        else u.icon(q.icon, s.player, x + (sw - z - 6 * S) * .5f + 6 * S, y + 1 * S, z + 6 * S, { a > .5f ? 1.0f : .6f, a > .5f ? 1.0f : .6f, a > .5f ? 1.0f : .6f, a });
        if (!s.pad) {
            char kn[2] = { CARDKEY[i], 0 };
            u.text(x + 5 * S, y + 2 * S, T_TEXT, q.ok ? AMB : DIM * .6f, kn);
        }
        if (q.act == A_TRAIN || q.act == A_BUILD) { // up to three numbers, each in its own color
            char b[3][8];
            int n[3] = { ore, grain, flux }, hv[3] = { P->ore, P->grain, P->flux };
            const Rgba col[3] = { C_ORE, C_GRAIN, C_FLUX };
            float w = 0;
            for (int j = 0; j < 3; j++)
                if (n[j]) snprintf(b[j], 8, "%d", n[j]), w += L.width(T_SMALL, b[j]) + 5 * S;
            float tx = x + (sw - w + 5 * S) * .5f;
            for (int j = 0; j < 3; j++)
                if (n[j]) tx += u.text(tx, y + 50 * S, T_SMALL, hv[j] >= n[j] ? col[j] * (q.ok ? 1 : .5f) : BAD * (q.ok ? 1 : .5f), b[j]) + 5 * S;
            if (q.act == A_TRAIN) { // how many are in work
                int wait = 0;
                for (u32 id : s.sel) {
                    Ent* e = sm.get(id);
                    if (e && mine(s, *e))
                        for (int j = 0; j < e->nqueue; j++) wait += e->queue[j] == q.arg;
                }
                if (wait) u.textf(x + sw - 5 * S, y + 1 * S, T_TEXT, INK, 2, "%d", wait);
            }
        } else
            u.text(x + sw * .5f, y + 50 * S, T_SMALL, DIM, q.name, 1);
    }
    // ---- charge and what it buys
    {
        const float h = 44 * S, y = c.y - h - 8 * S, w = (c.w - 9 * S) / 4;
        static const int IC[4] = { IC_CLOCK, IC_MEND, IC_SCAN, IC_BARRAGE };
        for (int i = 0; i < 4; i++) {
            const float x = c.x + i * (w + 3 * S);
            const bool ok = P->charge >= POW[i].cost;
            const int q = s.pad ? 0 : u.hot(x, y, w, h);
            u.quad(x, y, w, h, q ? SLOT : PANEL);
            u.quad(x, y + h - 4 * S, w * clampf(P->charge / POW[i].cost, 0, 1), 4 * S, ok ? AMB : DIM * .6f);
            u.sym(IC[i], x + 6 * S, y + 6 * S, 28 * S, ok ? INK : DIM * .5f);
            u.textf(x + w - 6 * S, y + 12 * S, T_SMALL, ok ? INK : DIM * .7f, 2, "%d", (int)POW[i].cost);
            if (!s.pad && s.alt) {
                char kn[2] = { CARDKEY[i], 0 };
                u.text(x + 38 * S, y + 9 * S, T_TEXT, AMB, kn);
            }
            if (q == 2) power(s, i);
            if (q) {
                u.panel(c.x - 60 * S, y - 86 * S, c.w + 60 * S, 78 * S);
                u.textf(c.x - 46 * S, y - 80 * S, T_TEXT, AMB, 0, s.pad ? "%s" : "%s  (Alt+%c)", POW[i].name, CARDKEY[i]);
                u.wrap(c.x - 46 * S, y - 56 * S, c.w + 34 * S, T_SMALL, INK, POW[i].blurb);
            }
        }
        u.quad(c.x - 57 * S, y, 54 * S, h, PANEL);
        u.quad(c.x - 57 * S, y + h - 4 * S, 54 * S * P->charge * .01f, 4 * S, AMB);
        u.sym(IC_CHARGE, c.x - 55 * S, y + 9 * S, 22 * S, AMB);
        u.textf(c.x - 7 * S, y + 10 * S, T_TEXT, AMB, 2, "%d", (int)P->charge);
        if (tip >= 0) {
            const Slot& q = s.card[tip];
            const float pw = c.w + 60 * S, px = c.x - 60 * S;
            const char* bl = q.act == A_BUILD || (q.act == A_TRAIN && q.arg < Q_UP) ? DEF[q.arg].blurb : q.act == A_TRAIN ? UPS[q.arg - Q_UP].blurb : q.act == A_AMOVE ? "Go there and shoot at everything on the way." : q.act == A_PATROL ? "Back and forth, shooting on the way." : q.act == A_HOLD ? "Stand still and shoot what comes into range." : q.act == A_STOP ? "Forget all orders." : q.act == A_DEPLOY ? "A Longbow fires only when its legs are down." : q.act == A_MENU ? "The build menu. Works from anywhere: the nearest hauler goes." : q.act == A_CANCEL ? "Takes the last one off the queue and pays it back." : "Pays back three quarters.";
            const float bh = u.wrap(0, 0, pw - 28 * S, T_SMALL, INK, bl, false);
            const bool pr = q.act == A_TRAIN || q.act == A_BUILD;
            const int need = pr && q.arg < Q_UP ? DEF[q.arg].needs : 0;
            const float ph = bh + (pr ? 62 : 38) * S + (need && !q.ok ? 22 * S : 0), py = y - ph - 8 * S;
            u.panel(px, py, pw, ph);
            float ty2 = py + 7 * S;
            u.text(px + 14 * S, ty2, T_TEXT, AMB, q.name);
            if (pr) {
                int o, g, fl;
                float tm;
                Sim::itemCost(*P, q.arg, o, g, fl, tm);
                u.textf(px + pw - 14 * S, ty2, T_SMALL, DIM, 2, "%d s", (int)(tm + .5f));
                cost(px + 14 * S, ty2 + 25 * S, T_TEXT, o, g, fl, q.arg < Q_UP ? DEF[q.arg].supply : 0);
                ty2 += 26 * S;
            }
            u.wrap(px + 14 * S, ty2 + 24 * S, pw - 28 * S, T_SMALL, INK, bl);
            if (need && !q.ok) u.textf(px + 14 * S, py + ph - 26 * S, T_SMALL, BAD, 0, "Needs a %s", DEF[need].name);
        }
    }

    // ---- groups
    const Rect q = selRect(s);
    {
        float x = q.x;
        const float y = q.y - 38 * S;
        for (int i = 1; i <= 10; i++) {
            const std::vector<u32>& G = s.group[i % 10];
            if (G.empty()) continue;
            Ent* e = sm.get(G[0]);
            if (!e) continue;
            const float w = 70 * S;
            const int h = s.pad ? 0 : u.hot(x, y, w, 32 * S);
            u.quad(x, y, w, 32 * S, h ? SLOT : PANEL);
            u.textf(x + 6 * S, y + 5 * S, T_TEXT, AMB, 0, "%d", i % 10);
            u.icon(e->kind, s.player, x + 18 * S, y + 1 * S, 30 * S);
            u.textf(x + w - 5 * S, y + 7 * S, T_SMALL, INK, 2, "%d", (int)G.size());
            if (h == 2) {
                Act a;
                group(s, i % 10, a);
            }
            x += w + 4 * S;
            if (x + w > q.x + q.w) break;
        }
    }
    // ---- what is selected
    if (!s.sel.empty()) {
        u.panel(q.x, q.y, q.w, q.h);
        Ent* e = sm.get(s.sel[0]);
        if (s.sel.size() == 1 && e) {
            const Def& D = DEF[e->kind];
            const bool own = mine(s, *e);
            u.icon(e->kind, e->owner < PLAYERS ? e->owner : 0, q.x + 12 * S, q.y + 14 * S, 116 * S);
            const float x = q.x + 142 * S;
            u.text(x, q.y + 10 * S, T_HEAD, INK, D.name);
            if (isRes(e->kind)) u.textf(x, q.y + 50 * S, T_TEXT, DIM, 0, "%d left", e->amount);
            else {
                u.textf(x, q.y + 46 * S, T_TEXT, e->hp > D.hp * .6f ? GOOD : e->hp > D.hp * .3f ? AMB : BAD, 0, "%d / %d", (int)ceilf(e->hp), (int)D.hp);
                if (!sm.done(*e)) u.textf(x, q.y + 72 * S, T_TEXT, INK, 0, "Being built: %d%%", (int)(e->build * 100));
                else if (e->nqueue && own) {
                    const float z = 46 * S;
                    for (int i = 0; i < e->nqueue; i++) {
                        const float bx = x + i * (z + 4 * S), by = q.y + 74 * S;
                        const int h = s.pad ? 0 : u.hot(bx, by, z, z);
                        u.quad(bx, by, z, z, h ? Rgba{ .4f, .12f, .08f, .95f } : SLOT);
                        static const int IC[UP_COUNT] = { IC_WEAPONS, IC_PLATING, IC_SEED, IC_MOTORS };
                        if (e->queue[i] >= Q_UP) u.sym(IC[(e->queue[i] - Q_UP) & 3], bx + 4 * S, by + 4 * S, z - 8 * S);
                        else u.icon(e->queue[i], s.player, bx, by, z);
                        if (!i) u.quad(bx, by + z - 4 * S, z * e->prog, 4 * S, { .45f, .75f, 1, 1 });
                        if (h == 2) {
                            Cmd& cc = cmd(s, C_UNQUEUE);
                            cc.k = (u8)i, cc.ids.push_back(e->id);
                        }
                    }
                    if (e->prog <= 0 && e->queue[0] < Q_UP) u.text(x, q.y + 124 * S, T_SMALL, BAD, "Waits for food: build a Farm");
                } else {
                    float y = q.y + 74 * S;
                    if (D.dmg > 0) {
                        const float dmg = D.dmg * (e->owner < PLAYERS ? 1 + .12f * sm.pl[e->owner].up[UP_WEAPONS] : 1);
                        u.textf(x, y, T_SMALL, INK, 0, "Damage %d%s   every %.1f s   range %d", (int)(dmg + .5f), D.bonus > 0 ? (D.bonusCls & A_ARMORED ? " (more on armor)" : D.bonusCls & A_STRUCT ? " (more on buildings)" : " (more on light)") : "", D.cd, (int)D.range);
                        y += 22 * S;
                    }
                    if (e->kind == B_FARM && own) u.textf(x, y, T_SMALL, INK, 0, "Soil %d%%   ripe %d%%   feeds %d", (int)(e->fert * 100 + .5f), (int)(e->grow * 100), FARM_FEEDS), y += 22 * S;
                    if (e->clock > 0) u.textf(x, y, T_SMALL, AMB, 0, "Overclocked for %d s", (int)e->clock), y += 22 * S;
                    u.wrap(x, y, q.w - 156 * S, T_SMALL, DIM, D.blurb);
                }
            }
        } else { // many: one small picture each, with its health
            const int n = (int)s.sel.size();
            float z = 58;
            int cols, rows;
            for (;; z -= 2) {
                cols = (int)((q.w / S - 20) / (z + 3)), rows = (int)((150 - 16) / (z + 3));
                if (cols * rows >= n || z <= 30) break;
            }
            for (int i = 0; i < n && i < cols * rows; i++) {
                Ent* a = sm.get(s.sel[i]);
                if (!a) continue;
                const float x = q.x + (10 + i % cols * (z + 3)) * S, y = q.y + (9 + i / cols * (z + 3)) * S, w = z * S;
                const int h = s.pad ? 0 : u.hot(x, y, w, w);
                u.quad(x, y, w, w, h ? Rgba{ .30f, .25f, .13f, .95f } : SLOT);
                u.icon(a->kind, a->owner < PLAYERS ? a->owner : 0, x, y - 1 * S, w);
                const float g = clampf(a->hp / DEF[a->kind].hp, 0, 1);
                u.quad(x + 2 * S, y + w - 4 * S, (w - 4 * S) * g, 3 * S, g > .6f ? GOOD : g > .3f ? AMB : BAD);
                if (a->nqueue) u.quad(x + 2 * S, y + 1 * S, (w - 4 * S) * a->prog, 3 * S, { .45f, .75f, 1, 1 }), u.textf(x + w - 3 * S, y + 2 * S, T_SMALL, INK, 2, "%d", a->nqueue);
                if (h == 2) {
                    const u8 kind = a->kind;
                    std::vector<u32> l;
                    if (s.shift) { // this one out
                        for (u32 id : s.sel)
                            if (id != a->id) l.push_back(id);
                    } else if (key.down[VK_CONTROL]) l = pickKind(s, s.sel, isUnit), l.erase(std::remove_if(l.begin(), l.end(), [&](u32 id) { return sm.get(id)->kind != kind; }), l.end());
                    else l.push_back(a->id);
                    if (!l.empty()) choose(s, l, false);
                    break;
                }
            }
        }
    } else if (!s.drag) { // nothing: what is in work everywhere, and who stands idle. A click picks it
        struct Job {
            Ent* e;
            int what, n;
            float done;
        };
        std::vector<Job> l;
        for (Ent& e : sm.e) {
            if (!isBuilding(e.kind) || !mine(s, e)) continue;
            if (!sm.done(e)) l.push_back({ &e, e.kind, 0, e.build });
            else if (e.nqueue) l.push_back({ &e, e.queue[0], e.nqueue, e.prog });
            else if (e.kind == B_HALL || e.kind == B_LAB || (e.kind >= B_BARRACKS && e.kind <= B_AIRFIELD)) l.push_back({ &e, 0, 0, -1 });
        }
        std::stable_sort(l.begin(), l.end(), [](const Job& a, const Job& b) { return (a.done < 0) < (b.done < 0); });
        const float z = 58 * S, g = 4 * S;
        const int cols = tmax(1, (int)((q.w - 16 * S) / (z + g))), n = tmin((int)l.size(), cols);
        if (n) {
            const float w = n * (z + g) + 16 * S - g, x0 = q.x + (q.w - w) * .5f, y0 = q.y + q.h - z - 16 * S;
            u.panel(x0, y0 - 24 * S, w, z + 40 * S);
            int off = 0;
            for (const Job& j : l) off += j.done < 0;
            if (w > 190 * S) u.textf(x0 + 14 * S, y0 - 20 * S, T_SMALL, off ? AMB : DIM, 0, off ? "In work   %d idle" : "In work", off);
            for (int i = 0; i < n; i++) {
                const Job& j = l[i];
                const float x = x0 + 8 * S + i * (z + g), y = y0 + 6 * S;
                const int h = s.pad ? 0 : u.hot(x, y, z, z);
                u.quad(x, y, z, z, h ? Rgba{ .30f, .25f, .13f, .95f } : SLOT);
                static const int IC[UP_COUNT] = { IC_WEAPONS, IC_PLATING, IC_SEED, IC_MOTORS };
                if (j.done < 0) {
                    u.icon(j.e->kind, s.player, x, y, z, { .55f, .55f, .55f, .8f });
                    u.sym(IC_IDLE, x + z - 21 * S, y + 2 * S, 19 * S, AMB);
                    if (h == 2) {
                        choose(s, { j.e->id }, false);
                        break;
                    }
                    continue;
                }
                if (j.what >= Q_UP) u.sym(IC[(j.what - Q_UP) & 3], x + 8 * S, y + 6 * S, z - 16 * S);
                else u.icon(j.what, s.player, x, y - 1 * S, z);
                if (j.n > 1) u.textf(x + z - 3 * S, y, T_SMALL, INK, 2, "%d", j.n);
                u.quad(x + 2 * S, y + z - 5 * S, (z - 4 * S) * clampf(j.done, 0, 1), 4 * S, j.n ? Rgba{ .45f, .75f, 1, 1 } : AMB);
                if (h == 2) {
                    choose(s, { j.e->id }, false);
                    break;
                }
            }
        }
    }

    // ---- first steps
    if (cfg.hints && k == 0 && !online && overAt < 0) {
        static bool did[8];
        static const Match* of = 0;
        if (of != m || sm.tick < 4) of = m, memset(did, 0, sizeof did);
        int farms = 0, bar = 0, ref = 0, rifles = 0, more = 0;
        for (Ent& e : sm.e)
            for (int i = 0; e.kind && mine(s, e) && i < e.nqueue; i++) more += e.queue[i] == U_HAULER;
        for (Ent& e : sm.e)
            if (e.kind && mine(s, e)) farms += e.kind == B_FARM, bar += e.kind == B_BARRACKS && sm.done(e), ref += e.kind == B_REFINERY, rifles += e.kind == U_RIFLE;
        const bool ok[8] = { crew + more >= 12, farms > 0, bar > 0, rifles >= 3, s.cuts > 0, ref > 0, s.moved, army >= 14 };
        static const char* H[8] = {
            "Your haulers already dig ore. Make more of them: F4 picks your Hall, then press G twice.",
            "Everybody has to be fed. Press B, then E, and click on green soil: a Farm.",
            "Press B, then T, and place a Barracks. The nearest hauler goes and builds it.",
            "F3 picks everything that trains troops. Q is a Rifleman, E a Lancer. Shift makes five.",
            "Wheat turned gold? Click the farm, or sweep over several. Cut by hand it gives half as much again.",
            "Factories need flux. B, then R, on a glowing vent: a Refinery. Then select three haulers and right click it.",
            "F2 picks the army. Look somewhere and press Q: they go there and shoot at what they meet.",
            "Get a Factory, a second Hall and an army. Whoever has no building left has lost.",
        };
        int step = 8; // the first that was never done, in whatever order they were
        for (int i = 7; i >= 0; i--) did[i] |= ok[i], step = did[i] ? step : i;
        if (step < 8) {
            const float w = 430 * S, x = X + 14 * S, y = Y + 10 * S, th = u.wrap(0, 0, w - 60 * S, T_TEXT, INK, H[step], false);
            u.panel(x, y, w, th + 18 * S);
            u.textf(x + 24 * S, y + 6 * S, T_HEAD, AMB, 1, "%d", step + 1);
            u.wrap(x + 48 * S, y + 8 * S, w - 60 * S, T_TEXT, INK, H[step]);
        }
    }
    if (!P->alive && overAt < 0) u.text(X + WW * .5f, Y + HH * .28f, T_TITLE, BAD, "Nothing is left. You look on", 1);
}
