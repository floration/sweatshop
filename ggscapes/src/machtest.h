// machtest.h - self-tests for vehicles and machines, and for who is on the road. Included by main.cpp after wiretest.h.
#pragma once

struct RideFacts {
    int count = 0, astray = 0, wrongSide = 0, touching = 0, kinds = 0;
    float off = 0; // how far the middle of one is from the surface of its road
};
static RideFacts ridesOf(const TileData& d, float wrap) {
    RideFacts r;
    struct One {
        vec3 p, to;
        float half;
    };
    std::vector<One> all;
    std::vector<std::string> kinds;
    const float up = d.hang ? -1.0f : 1.0f;
    for (const FlowP& f : d.flows) {
        plants::Mold none;
        grow::Bed bed(*f, none, false);
        bed.up = up;
        for (const grow::Ride& q : grow::ridesOn(*f)) {
            vec3 at, to, over;
            grow::rideAt(bed, q, at, to, over);
            float x = at.x, z = at.z;
            if (wrap > 0) x = wrapF(x), z = wrapF(z);
            bool there = false; // one that would stand in a crossing was left out
            for (const Part& p : d.parts) there = there || (fabsf(p.p.x - x) < .01f && fabsf(p.p.z - z) < .01f && fabsf(p.p.y - at.y) < .01f && !lib().m[p.mesh].name.compare(0, 9, "grow:vehi"));
            if (!there) continue;
            r.count++;
            if (std::find(kinds.begin(), kinds.end(), q.what) == kinds.end()) kinds.push_back(q.what);
            float s = 0, of = 0;
            r.astray += f->nearest(at.x, at.z, wrap, f->half, s, of) > f->half - .5f;
            if (f->half > 2.2f && (int)(f->q.v[grow::RD_OF] + .5f) != grow::OF_RAILS) { // drives on the right, whichever way up
                auto k = f->at(q.s);
                vec3 right = V(-to.z, 0, to.x);
                r.wrongSide += dot(right, V(at.x - k.x, 0, at.z - k.z)) < 0;
            }
            r.off = tmax(r.off, fabsf(at.y - bed.sur(q.s, q.off).y));
            One o = { V(x, at.y, z), to, q.len * .5f };
            for (const One& e : all) { // two boxes a car wide
                for (int k = 0; k < 7; k++) {
                    vec3 c = o.p + to * (o.half * (k / 3.0f - 1) * .98f) - e.p;
                    if (wrap > 0) c.x -= wrap * floorf(c.x / wrap + .5f), c.z -= wrap * floorf(c.z / wrap + .5f);
                    if (fabsf(c.y) < 2 && fabsf(dot(c, e.to)) < e.half * .98f && fabsf(dot(c, V(-e.to.z, 0, e.to.x))) < 1.5f) {
                        r.touching++;
                        break;
                    }
                }
            }
            all.push_back(o);
        }
    }
    r.kinds = (int)kinds.size();
    return r;
}
static void machTest() {
    // ---- who is on the road
    for (int which = 11; which < 16; which++) {
        if (which == 12) continue;
        for (int mode = 0; mode < 2; mode++) {
            Scene s = firstScene();
            setLand(s, 2, which, 0);
            if (mode) s.lay.mode = LAY_ENDLESS;
            auto raw = std::make_shared<TileData>();
            growScene(s, mode * 5, mode * -3, *raw);
            auto d = withEdits(s, raw, mode * 5, mode * -3);
            RideFacts f = ridesOf(*d, mode ? 0 : TILE);
            if (f.count != d->nRide) LOG("  found %d of %d again", f.count, d->nRide);
            CHECK((f.count > 1 || which == 13) && f.count == d->nRide && !f.astray && !f.wrongSide && !f.touching && f.off < .5f, "%s, %s: %d vehicles of %d kinds, the middle of each within %.2f m of the road, %d off it, %d on the wrong side, %d in each other's way", GENS[2].presets[which], mode ? "endless" : "in a loop", d->nRide, f.kinds, f.off,
                  f.astray, f.wrongSide, f.touching);
        }
    }
    auto drawn = [&](const char* style, float traffic, bool hang) {
        Scene s = firstScene();
        if (!hang) setLand(s, 2, 1, 0);
        auto e = std::make_shared<Edits>();
        auto r = std::make_shared<Road>(*someRoad(style, { { 60, 0, 90 }, { 180, 0, 140 }, { 300, 0, 120 }, { 430, 0, 210 } }));
        r->q.v[grow::RD_TRAFFIC] = traffic;
        e->roads.push_back(r);
        s.edits = e;
        return s;
    };
    int was = -1;
    bool more = true;
    std::string how;
    for (float t : { 0.0f, .2f, .6f, 1.0f }) {
        Scene s = drawn("highway", t, false);
        auto raw = std::make_shared<TileData>();
        growScene(s, 0, 0, *raw);
        auto d = withEdits(s, raw, 0, 0);
        RideFacts f = ridesOf(*d, TILE);
        more = more && d->nRide > was && !f.touching && !f.astray && !f.wrongSide && (t > 0 || !d->nRide);
        was = d->nRide;
        how += (how.empty() ? "" : ", ") + std::to_string(was);
    }
    CHECK(more, "more traffic, more of them on a highway drawn by hand: %s", how.c_str());
    {
        Scene s = drawn("country road", .8f, true);
        A.show(s);
        A.dropAll();
        A.noteT = 0;
        settle();
        const TileData& d = *A.at(0, 0)->d;
        RideFacts f = ridesOf(d, TILE);
        CHECK(d.hang && f.count > 2 && !f.astray && !f.wrongSide && f.off < .5f, "%d drive along a road under hangtown's ceiling, %d on the wrong side", f.count, f.wrongSide);
        A.reframe = false;
        for (const Part& p : d.parts)
            if (!lib().m[p.mesh].name.compare(0, 9, "grow:vehi")) {
                A.cam = camAt(p.p, p.yaw + .7f, .2f, 14);
                shot("mach_hanging", false);
                break;
            }
    }
    const char* const ROADS[] = { "highway", "city street", "railway", "forest track" };
    for (int i = 0; i < 4; i++) {
        A.show(drawn(ROADS[i], i == 2 ? 1 : .8f, false));
        A.dropAll();
        A.noteT = 0;
        settle();
        A.reframe = false;
        const auto& f = A.at(0, 0)->d->flows[0];
        std::vector<grow::Ride> all = grow::ridesOn(*f);
        CHECK(all.size() > 1, "%d on the %s", (int)all.size(), ROADS[i]);
        const auto m = f->at(all.empty() ? 90 : all[all.size() / 2].s);
        A.cam = camAt(V(m.x, m.y + 1.5f, m.z), yawOf(V(m.dx, 0, m.dz)) + .45f, -.24f, i == 2 ? 34.0f : 22.0f);
        shot(("mach_road_" + std::to_string(i)).c_str(), false);
    }
    // ---- pictures: every one of them standing on the ground, from the front
    const int w = 640, h = 440, across = 4, down = 4;
    A.size(w, h, 1);
    A.r.sizeWindow(w, h);
    std::vector<u8> sheet;
    int n = 0, no = 0;
    auto flush = [&] {
        if (n) savePng(g_dir + "test_results\\mach_" + std::to_string(no++) + ".png", w * across, h * down, 3, 8, sheet.data(), w * across * 3);
        n = 0;
    };
    for (const grow::Preset& p : grow::PRESETS) {
        if (p.kind != grow::K_VEHICLE && p.kind != grow::K_MACHINE) continue;
        Scene s = firstScene();
        setLand(s, 2, 0, 0);
        s.sky = skyDefault(10);
        auto e = std::make_shared<Edits>();
        Placed k = { assetFor(std::string("grown:") + p.name, 0, 0), 200, 0, 140, 0, 1, V(1, 1, 1) };
        auto te = std::make_shared<TileEdit>();
        te->put.push_back(k);
        e->t[std::make_pair(0, 0)] = te;
        s.edits = e;
        A.show(s);
        A.dropAll();
        A.noteT = 0;
        settle();
        A.reframe = false;
        vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
        grow::VtxP all = grow::growNow(grow::madeOf(p), false);
        for (const Vtx& q : *all) lo = V(tmin(lo.x, q.p[0]), tmin(lo.y, q.p[1]), tmin(lo.z, q.p[2])), hi = V(tmax(hi.x, q.p[0]), tmax(hi.y, q.p[1]), tmax(hi.z, q.p[2]));
        A.cam = camAt(V(200, 0, 140) + (lo + hi) * .5f, PI + .7f, -.18f, len(hi - lo) * .95f + .5f);
        memset((void*)&A.ui.in, 0, offsetof(Input, chars));
        A.ui.in.x = A.ui.in.y = -100;
        A.ui.begin(A.ui.in);
        A.draw();
        A.ui.write(8, 18, p.name, BODY, INK);
        A.target();
        settle();
        if (!n) sheet.assign((size_t)w * h * across * down * 3, 0);
        const u8* b = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                for (int c = 0; c < 3; c++) sheet[(((size_t)(n / across * h + j)) * w * across + n % across * w + i) * 3 + c] = b[(j * w + i) * 4 + c];
        if (++n == across * down) flush();
    }
    flush();
    A.size(1600, 900, 1);
    // ---- the worlds they are in
    for (int which : { 15, 11, 14 }) {
        Scene s = firstScene();
        setLand(s, 2, which, 0);
        s.sky = skyDefault(worlds::skyOf(2, which));
        A.show(s);
        A.dropAll();
        A.noteT = 0;
        const std::string nm = "mach_world_" + std::to_string(which);
        shot(nm.c_str(), false);
        A.reframe = false;
        const TileData& d = *A.at(0, 0)->d;
        int pic = 0;
        size_t last = 0;
        for (size_t i = 0; i < d.parts.size() && pic < (which == 15 ? 6 : 2); i++) {
            const Part& p = d.parts[i];
            const std::string& q = lib().m[p.mesh].name;
            const bool mach = !q.compare(0, 9, "grow:mach"), ride = !q.compare(0, 9, "grow:vehi");
            if ((pic & 1 ? !ride : !mach) && !(which != 15 && ride)) continue;
            if (pic && i < last + 9) continue;
            last = i;
            float reach = tmin(p.bound, 16.0f);
            A.cam = camAt(p.p + V(0, reach * .3f, 0), p.yaw + PI + .8f, -.16f, reach * 1.6f + 12);
            shot((nm + "_" + std::to_string(pic++)).c_str(), false);
        }
    }
    A.show(firstScene());
}
