// selftest.h - only for the developer (megalobe.exe --test): bots that try every lift, drive, fly and fall, and pictures to look at.
#pragma once

static int g_bad = 0;
static void check(bool ok, const char* f, ...) { char b[400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG("%s %s", ok ? "ok   " : "WRONG", b); if (!ok) g_bad++; }
static void rules(Game& G, Scene& S) {
    City& C = G.C; const float dt = 1 / 60.f;
    for (u32 seed = 1; seed <= 4; seed++) {
        double t = now(); C.build(seed); t = now() - t; int wrong = 0;
        for (const Mass& m : C.mass) for (int k = 0; k < 6; k++) wrong += m.kind != K_EARTH && (&m.x1)[k % 3] <= (&m.x0)[k % 3];
        check(C.count[3] == 3 && C.count[2] == 5 && C.count[1] == 8 && C.count[4] == 2 && !wrong, "city %u: %d ultra, %d mega, %d huge, %d fabs, %d others, %d boxes, built in %.0f ms", seed, C.count[3], C.count[2], C.count[1], C.count[4], C.count[0], (int)C.box.size(), t * 1000);
        G.begin(); check(!G.blocked(G.pos) && G.offer.size() == 3, "      start is free, %d jobs", (int)G.offer.size());
        int shut = 0, n = 0; for (const Spot& s : C.spot) { n++; const vec3 p = G.spotAt(s) + V(0, .05f, 0); if (s.kind < 2 && G.blocked(p)) { if (shut++ < 5) LOG("      blocked: kind %d at %.0f %.0f %.0f, building %d floor %d", s.kind, s.p.x, s.p.y, s.p.z, s.bld, s.floor); } }
        check(shut < n / 50, "      %d places, %d blocked", n, shut);
        int bad = 0; for (const Spot& s : C.spot) if (s.kind) { const vec3 p = G.spotAt(s); const float y = C.floorAt(p.x, p.z, p.y + 1, 2.5f); if (fabsf(y - s.p.y) > .3f) { if (bad++ < 5) LOG("      no floor under: kind %d building %d (%s) floor %d, %.1f instead of %.1f", s.kind, s.bld, C.bld[s.bld].name.c_str(), s.floor, y, s.p.y); } }
        check(!bad, "      %d places up high without a floor", bad);
        int stuck = 0, rides = 0; for (size_t i = 0; i < C.lift.size(); i++) { // every lift, every stop: in, up, out
            G.begin(); G.T.car.clear(); Lift& l = C.lift[i];
            for (size_t k = 0; k + 1 < l.stop.size(); k++) {
                rides++; G.mode = FOOT; G.pos = G.cab((int)i) + V(0, .02f, k ? -l.dir * 0.f : l.dir * 3.4f); G.vel = V(0, 0, 0); G.yaw = l.dir > 0 ? 0 : PI; Input in; std::string why; float side = 0;
                if (k) l.y = l.stop[k], l.to = (int)k, l.v = 0; for (int q = 0; q < 200 && fabsf(G.pos.z - G.cab((int)i).z) > .4f; q++) in.z = 1, G.tick(dt, in); in.z = 0; G.tick(dt, in); if (G.inLift != (int)i) why = "cannot get in";
                else { in.use = true; G.tick(dt, in); in.use = false; int q = 0; while (G.atStop(l) != (int)k + 1 && q++ < 60 * 150) G.tick(dt, in); if (G.atStop(l) != (int)k + 1) why = "never arrives"; else if (G.inLift != (int)i) why = "fell out"; else { in.z = 1; for (q = 0; q < 150; q++) G.tick(dt, in); side = -(G.pos.z - G.cab((int)i).z) * l.dir; const float want = l.stop[k + 1] - 1.25f; if (side < 5.5f || fabsf(G.pos.y - want) > .8f) why = "cannot get out"; } }
                if (!why.empty() && stuck++ < 12) LOG("      lift %d (%s) stop %d at %.1f: %s; at %.1f %.1f %.1f, %.1f in, ground %d", (int)i, C.bld[l.bld].name.c_str(), (int)k + 1, l.stop[k + 1], why.c_str(), G.pos.x, G.pos.y, G.pos.z, side, G.ground);
            }
        }
        check(!stuck, "      %d lift rides, %d went wrong", rides, stuck); if (seed > 1) continue;

        G.begin(); Input in; in.z = 1; G.yaw = 0; vec3 a = G.pos; double w = 0; for (int i = 0; i < 600; i++) { double q = now(); G.tick(dt, in); w = tmax(w, now() - q); } check(len(G.pos - a) > 30, "walked %.0f m in 10 s, slowest tick %.1f ms", len(G.pos - a), w * 1000);
        auto seat = [&](int mesh, vec3 p, float yaw) { G.begin(); Veh v; v.mesh = mesh; v.pos = p; v.yaw = yaw; G.cur = G.addVeh(v); G.mode = mesh == M_HELI ? FLY : DRIVE; G.hp = 1; };
        seat(M_SPORT, V(HWY_X + 23, 0, 24 * CELL + 88), 0); G.T.car.clear(); for (auto& q : G.T.fast) q.clear(); in = Input(); in.z = .6f; for (int i = 0; i < 700 && G.me().z > 24 * CELL - 30; i++) G.tick(dt, in); check(fabsf(G.me().y - DECK) < .4f, "up the ramp: %.1f m high at z %.0f, damage %.2f", G.me().y, G.me().z, 1 - G.hp);
        seat(M_SPORT, V(HWY_X + 8, DECK, 2400), 0); for (auto& q : G.T.fast) q.clear(); in = Input(); in.z = 1; for (int i = 0; i < 60 * 40 && G.me().z > 1500; i++) G.tick(dt, in); check(G.me().z < 1510 && G.hp > .99f, "through the big one: z %.0f, damage %.2f, %.0f mph", G.me().z, 1 - G.hp, len(G.veh[G.cur].vel) * 2.237f);
        { const Pad* top = 0; for (const Pad& p : C.pad) if (!top || p.p.y > top->p.y) top = &p; // up there, and stay for a while
          const vec3 p0 = top->p; seat(M_HELI, p0 + C.off(top->bld, p0.y) + V(0, 14, 0), 0); G.veh[G.cur].down = false; G.veh[G.cur].spin = 1; in = Input(); int i = 0; for (; i < 3000 && !G.veh[G.cur].down; i++) { const vec3 d = p0 + C.off(top->bld, p0.y) - G.me(); in.x = clampf(d.x * .15f - G.veh[G.cur].vel.x * .12f, -1, 1); in.z = clampf(-d.z * .15f + G.veh[G.cur].vel.z * .12f, -1, 1); in.down = G.veh[G.cur].vel.y > -4; G.tick(dt, in); }
          check(G.veh[G.cur].down && G.hp > .9f, "landed on floor %d after %.0f s, damage %.2f", (int)(G.me().y / 4), i * dt, 1 - G.hp); in = Input(); in.use = true; G.tick(dt, in); check(G.mode == FOOT, "got out"); in = Input(); for (i = 0; i < 60; i++) G.tick(dt, in); vec3 rel = G.pos - C.off(top->bld, G.pos.y); float most = 0, move = 0; vec3 s0 = C.off(top->bld, G.pos.y); for (i = 0; i < 60 * 90; i++) { G.tick(dt, in); most = tmax(most, len(flat(G.pos - C.off(top->bld, G.pos.y) - rel))); move = tmax(move, len(C.off(top->bld, G.pos.y) - s0)); } check(most < .3f && G.ground, "stood on a floor that moved %.1f m, slid %.2f m", move, most);
          vec3 rv = G.veh[0].pos; (void)rv; in.z = 1; in.run = true; for (i = 0; i < 60 * 60 && G.pos.y > p0.y - 5; i++) G.tick(dt, in), in.jump = i % 40 == 0; in.jump = false; for (i = 0; i < 60; i++) G.tick(dt, in); in.jump = true; G.tick(dt, in); in.jump = false; check(G.chute, "parachute opens at %.0f m", G.pos.y); in = Input(); in.z = 1; for (i = 0; i < 60 * 1400 && !G.ground; i++) G.tick(dt, in); check(G.ground && G.money >= 0, "came down at %.0f %.0f %.0f after %.0f s", G.pos.x, G.pos.y, G.pos.z, i * dt); }
        G.begin(); G.money = 100; G.pos.y = 90; G.pos.x = 13 * CELL; in = Input(); for (int i = 0; i < 900; i++) G.tick(dt, in); check(G.money == 75 && G.ground, "without one: bill paid, $%d left", G.money);
        G.begin(); int made = 0; for (int i = 0; i < 40; i++) { G.offers(); if (G.offer.empty()) continue; const Job j = G.offer[i % G.offer.size()]; G.mode = FOOT; G.pos = G.spotAt(j.a) + V(0, .05f, 0); G.vel = V(0, 0, 0); G.who = 0; in = Input(); G.tick(dt, in); if (!G.have) continue; G.pos = G.spotAt(G.job.b) + V(0, .05f, 0); G.tick(dt, in); if (!G.have) made++; } check(made == 40, "%d of 40 jobs can be picked up and delivered, $%d", made, G.money);
        { G.begin(); double q = now(); float worst = 0; for (int i = 0; i < 60 * 120; i++) { G.T.tick(dt, V(0, 0, 0), 0, false); } float v = 0; int still = 0; for (auto& c : G.T.car) v += c.v, still += c.v < .1f; float f = 0; int n2 = 0; for (auto& l : G.T.fast) for (auto& c : l) f += c.v, n2++; (void)worst; check(v / G.T.car.size() > 4 && f / n2 > 15, "traffic after 2 min: %d cars at %.1f m/s, %d waiting; interstate %d at %.1f m/s; %.2f ms a tick", (int)G.T.car.size(), v / G.T.car.size(), still, n2, f / n2, (now() - q) * 1000 / 7200); }
        G.begin(); in = Input(); in.callHeli = true; G.tick(dt, in); LOG("      heli: %s", G.msg.c_str()); in = Input(); in.callCar = true; G.tick(dt, in); LOG("      car: %s", G.msg.c_str());
    }
    for (int e : { 0, 1 }) (void)e; G.ev.clear(); (void)S; LOG(g_bad ? "%d CHECKS FAILED" : "all checks passed", g_bad); G.money = 0; G.done = 0;
}
static void liveSounds(Audio& A) { int bad = 0; for (int i = 0; i < E_N; i++) { bool ok = A.snd[i].size() > 1000; for (float f : A.snd[i]) ok &= f >= -1.01f && f <= 1.01f; bad += !ok; } check(!bad, "live: %d sounds made, %d of them broken", (int)E_N, bad); }
// the real loop, from the title on: every page, on foot, car, helicopter, a second city, back to the title, quit
static bool liveKeys(int f, Game& G, Scene& S) {
    struct Key { int at, k, hold; }; static const Key K[] = {
        { 60, VK_DOWN, 1 }, { 64, VK_DOWN, 1 }, { 68, VK_RETURN, 1 }, { 80, VK_RIGHT, 1 }, { 84, VK_LEFT, 1 }, { 88, VK_DOWN, 1 }, { 92, VK_DOWN, 1 }, { 96, VK_LEFT, 1 }, { 130, VK_RIGHT, 1 }, { 160, VK_ESCAPE, 1 },
        { 200, VK_RETURN, 1 }, { 220, 'W', 500 }, { 500, VK_SHIFT, 200 }, { 600, VK_SPACE, 1 }, { 800, 'C', 1 }, { 1000, 'E', 1 }, { 1020, 'W', 700 }, { 1200, 'D', 100 }, { 1400, 'V', 1 }, { 1750, 'S', 300 }, { 2200, 'M', 1 }, { 2300, 'M', 1 },
        { 2400, VK_ESCAPE, 1 }, { 2420, VK_DOWN, 1 }, { 2424, VK_RETURN, 1 }, { 2440, VK_RETURN, 1 }, { 2460, VK_ESCAPE, 1 }, { 2480, VK_DOWN, 1 }, { 2484, VK_DOWN, 1 }, { 2488, VK_DOWN, 1 }, { 2492, VK_RETURN, 1 }, { 2520, VK_ESCAPE, 1 }, { 2540, VK_UP, 1 }, { 2544, VK_RETURN, 1 },
        { 2600, VK_DOWN, 1 }, { 2604, VK_RETURN, 1 }, { 2700, VK_UP, 1 }, { 2704, VK_RETURN, 1 }, { 2900, 'H', 1 }, { 3100, 'W', 60 }, { 3200, 'E', 1 }, { 3300, VK_SPACE, 1500 }, { 4000, 'W', 800 }, { 4900, VK_ESCAPE, 1 } };
    for (const Key& k : K) { if (f == k.at) g_keys[k.k] = true; if (f == k.at + k.hold) g_keys[k.k] = false; }
    if (f == 995 || f == 3195) for (const Veh& v : G.veh) if (v.mesh == (f == 995 ? M_SPORT : M_HELI)) { for (int k = 0; k < 8; k++) { const vec3 p = v.pos + V(cosf(k * .785f) * 2.8f, .3f, sinf(k * .785f) * 2.8f); if (!G.blocked(p)) { G.pos = p; break; } } } // walk up to it
    static int page = -1, mode = -1; static u32 seed = 0, first = G.C.seed; static unsigned pages = 0, modes = 0; pages |= 1u << S.page; modes |= 1u << G.mode;
    if (page != S.page || mode != G.mode || seed != G.C.seed) { page = S.page; mode = G.mode; seed = G.C.seed; static const char* const P[] = { "play", "title", "pause", "settings", "upgrades", "controls", "map" }; static const char* const M_[] = { "on foot", "driving", "flying" }; LOG("      live frame %d: %s, %s, city %u, height %.0f m", f, P[page], M_[mode], seed, G.me().y); }
    if (f < 5000) return true;
    check(pages == 127, "live: every page was shown (%02x)", pages); check((modes & 3) == 3, "live: walked and drove"); check((modes & 4) != 0 && G.highest > 20, "live: flew, up to %.0f m", G.highest); check(seed != first, "live: a second city was built"); return false;
}
static void pictures(Game& G, Scene& S, Renderer& R, const std::string& what) {
    City& C = G.C; static FrameDesc fd; int n = 0; float t = 40; const float dt = 1 / 60.f;
    auto want = [&](const char* name) { size_t p = what.find("only"); return p == std::string::npos || what.find(name, p) != std::string::npos; };
    auto shoot = [&](const char* name, bool hud, bool cam) { for (int i = 0; i < 14; i++) { t += dt; if (cam) S.camera(dt, t); S.render(fd, R.W, R.H, t, !hud); if (i == 13) { char p[MAX_PATH]; snprintf(p, sizeof p, "%stest_results\\%s.png", g_dir, name); R.shotPath = p; } pump(); R.draw(fd); } LOG("%2d %-12s %d boxes %d models  gpu %.1f = shadow %.1f scene %.1f clouds %.1f taa %.1f bloom %.1f end %.1f", n++, name, R.drawn, (int)fd.draw.size(), R.gpu[0] + R.gpu[1] + R.gpu[2] + R.gpu[3] + R.gpu[4] + R.gpu[5], R.gpu[0], R.gpu[1], R.gpu[2], R.gpu[3], R.gpu[4], R.gpu[5]); };
    auto look = [&](const char* name, float tod, vec3 p, vec3 at) { if (!want(name)) return; G.tod = tod; S.page = PG_PLAY; S.back = PG_PAUSE; S.eye = p; const vec3 d = at - p; S.ey = yawOf(d); S.ep = atan2f(d.y, len(flat(d))); S.er = 0; S.cut = true; shoot(name, false, false); };
    auto play = [&](const char* name, float tod, int ticks, Input in) { G.tod = tod; S.page = PG_PLAY; S.back = PG_PAUSE; for (int i = 0; i < ticks; i++) G.tick(dt, in); S.cut = true; if (want(name)) shoot(name, true, true); };
    G.T.start(C, 2600); for (int i = 0; i < 600; i++) G.T.tick(dt, V(0, 0, 0), 0, false);
    const Bld *ul[3] = {}, *fab = 0, *mg[5] = {}; int nu = 0, nm = 0; for (const Bld& b : C.bld) { if (b.size == 3 && nu < 3) ul[nu++] = &b; if (b.size == 4 && !fab) fab = &b; if (b.size == 2 && nm < 5) mg[nm++] = &b; }
    const vec3 st = V(HWY_X, 0, (C.strad0 + 2.5f) * CELL);
    S.go(PG_TITLE); S.back = PG_TITLE; if (want("title")) shoot("title", true, true);
    play("start", 9.2f, 20, Input());
    look("street", 10, V(8 * CELL + 8.5f, 1.9f, 25 * CELL + 30), V(8 * CELL + 2, 9, 24 * CELL)); look("up", 11, V(HWY_X + 62, 1.9f, st.z + 330), V(HWY_X, 900, st.z)); look("facade", 10, V(5 * CELL - 5, 1.9f, 26 * CELL + 14), V(5 * CELL + 22, 7, 26 * CELL + 40));
    look("highway", 16, V(HWY_X + 8, DECK + 3, st.z + 420), V(HWY_X, DECK + 14, st.z)); look("tunnel", 16, V(HWY_X + 6, DECK + 2.2f, st.z + 90), V(HWY_X, DECK + 5, st.z - 200)); look("skyline", 17.2f, V(-500, 500, CITY_Z + 500), V(1200, 1100, 1900)); look("over", 13, V(1500, 700, 3000), V(1150, 200, 1900));
    look("clouds", 8.2f, V(st.x + 900, 3300, st.z + 1500), V(st.x, 2700, st.z)); look("top", 17.6f, V(st.x + 60, 5390, st.z + 90), V(st.x - 20, 5240, st.z)); look("down", 12, V(st.x + 46, 5245, st.z + 46), V(st.x + 260, 0, st.z + 320));
    look("ninefold", 15, V(ul[1]->cx + 700, 260, ul[1]->cz + 800), V(ul[1]->cx, 1500, ul[1]->cz)); look("shelves", 9, V(ul[2]->cx - 650, 300, ul[2]->cz + 420), V(ul[2]->cx, 1200, ul[2]->cz)); look("shelfpark", 10, V(ul[2]->cx + 30, 401.9f, ul[2]->cz + 150), V(ul[2]->cx - 30, 404, ul[2]->cz - 100));
    { const int keep = S.set.fov; S.set.fov = 12; look("zoom", 17.2f, V(-500, 500, CITY_Z + 500), V(ul[2]->cx, 1900, ul[2]->cz)); S.set.fov = keep; }
    look("terafab", 14, V(fab->cx - fab->hx - 260, 330, fab->cz + fab->hz + 420), V(fab->cx, 40, fab->cz)); look("fabside", 14, V(fab->cx - fab->hx - 12, 1.9f, fab->cz + 200), V(fab->cx - fab->hx, 22, fab->cz - 100));
    for (int i = 0; i < nm; i++) { char b[16]; snprintf(b, sizeof b, "mega%d", i); look(b, 10 + i, V(mg[i]->cx + 420, 330, mg[i]->cz + 620), V(mg[i]->cx, mg[i]->H * .42f, mg[i]->cz)); }
    look("night", 22, V(1500, 420, 3100), V(1180, 420, 1900)); look("nightstreet", 22, V(8 * CELL + 8.5f, 1.9f, 25 * CELL + 30), V(8 * CELL + 2, 9, 24 * CELL)); look("dusk", 18.6f, V(400, 620, 3300), V(1250, 800, 1900));
    G.begin(); { Input in; in.use = true; G.pos = G.veh[0].pos + V(2, .25f, 0); G.tick(dt, in); in = Input(); in.z = 1; play("car", 9.5f, 150, in); }
    G.begin(); { Input in; in.use = true; G.pos = G.veh[1].pos + V(2, .05f, 0); G.tick(dt, in); in = Input(); in.up = true; for (int i = 0; i < 420; i++) G.tick(dt, in); in.up = false; in.z = 1; play("heli", 10, 150, in); G.first = true; play("cockpit", 10, 1, in); G.first = false; }
    G.begin(); for (size_t i = 0; i < C.lift.size(); i++) if (C.lift[i].bld == (int)(ul[0] - &C.bld[0]) && C.lift[i].stop[0] > 4000) { Lift& l = C.lift[i]; G.pos = G.cab((int)i); G.yaw = l.dir > 0 ? PI + .5f : .5f; G.pitch = -.35f; Input in; in.use = true; G.tick(dt, in); play("lift", 16.5f, 60 * 9, Input()); break; }
    G.begin(); G.have = G.carry = true; G.job = G.offer.back(); play("job", 14, 10, Input());
    S.go(PG_MAP); if (want("map")) shoot("map", true, true); S.go(PG_PAUSE); if (want("pause")) shoot("pause", true, true); S.go(PG_SET); if (want("settings")) shoot("settings", true, true); S.go(PG_SHOP); if (want("shop")) shoot("shop", true, true); S.go(PG_KEYS); if (want("keys")) shoot("keys", true, true);
}
