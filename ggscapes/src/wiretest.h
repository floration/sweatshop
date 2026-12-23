// wiretest.h - self-tests for power lines, phone lines and masts. Included by main.cpp after roadtest.h.
#pragma once

struct WireFacts {
    int poles = 0, lines = 0, wet = 0, trees = 0, parts = 0, onRoads = 0;
    float off = 0, low = 1e9f, loose = 0; // how far feet are from the ground, how low a wire hangs over it, how far wire ends are from their hooks
};
static WireFacts wiresOf(const TileData& d, float wrap) {
    WireFacts r;
    const float up = d.hang ? -1.0f : 1.0f;
    for (const FlowP& f : d.wires) {
        r.lines++;
        for (const grow::Post& p : f->posts) {
            float x = p.p.x, z = p.p.z;
            if (wrap > 0) x = wrapF(x), z = wrapF(z);
            else if (x < 0 || z < 0 || x > TILE || z > TILE) continue;
            r.poles++;
            r.off = tmax(r.off, fabsf(d.ground(x, z) - p.p.y));
            for (const FlowP& q : d.flows)
                if (onRoad(*q, x, z, 0, wrap)) r.onRoads++, LOG("  a %s stands on the %s at %.0f %.0f%s", grow::label(grow::nameOf(f->q)).c_str(), grow::label(grow::nameOf(q->q)).c_str(), x, z, p.keep ? ", where it was put" : "");
        }
        for (size_t i = 0; i + 1 < f->posts.size(); i++) {
            const grow::Post &a = f->posts[i], &b = f->posts[i + 1];
            plants::Mold m;
            grow::strings(f->q, m, true, a, b, V(0, 0, 0), up);
            grow::Rig g(f->q);
            const bool fa = a.dx * (b.p.x - a.p.x) + a.dz * (b.p.z - a.p.z) < 0;
            for (int w = 0; w < g.count(); w++) { // something of the wires is right at every hook
                vec3 h = g.hook(a, up, w, fa);
                float best = 1e9f;
                for (const Vtx& v : m.v) best = tmin(best, len(V(v.p[0], v.p[1], v.p[2]) - h));
                r.loose = tmax(r.loose, best);
            }
            for (const Vtx& v : m.v) {
                float x = v.p[0], z = v.p[2];
                if (wrap > 0) x = wrapF(x), z = wrapF(z);
                else if (x < 0 || z < 0 || x > TILE || z > TILE) continue;
                if (f->q.v[grow::LN_WORN] < .01f) r.low = tmin(r.low, (v.p[1] - d.ground(x, z)) * up);
            }
        }
        for (size_t i = 0; i < d.parts.size(); i++) {
            const Part& p = d.parts[i];
            if (d.owner[i] < -1 || p.ar < 1.3f || bulky(p) || !lib().m[p.mesh].name.compare(0, 9, "grow:vehi")) continue; // cars may pass under a line
            float al = 0, of = 0;
            r.trees += flowNear(*f, p.ax, p.az, 1, wrap) && f->nearest(p.ax, p.az, wrap, 1, al, of) < 1;
        }
    }
    for (size_t i = 0; i < d.parts.size(); i++) r.parts += i < d.owner.size() && d.owner[i] < -1;
    return r;
}
static void wireTest() {
    // ---- as they grow by themselves
    const int world = 14;
    Scene s = firstScene();
    setLand(s, 2, world, 0);
    std::shared_ptr<TileData> t[4];
    inParallel(4, [&](int i) {
        Scene q = s;
        if (i) q.lay.mode = LAY_ENDLESS;
        auto raw = std::make_shared<TileData>();
        int tx = i == 2 ? 6 : 5, tz = i == 3 ? -2 : -3;
        if (!i) tx = tz = 0;
        growScene(q, tx, tz, *raw);
        t[i] = withEdits(q, raw, tx, tz);
    });
    for (int i = 0; i < 2; i++) {
        WireFacts f = wiresOf(*t[i], i ? 0 : TILE);
        CHECK(f.lines > 1 && f.poles > 8 && f.off < .02f && f.loose < .2f && f.low > 1.5f && !f.trees && !f.onRoads, "%s, %s: %d lines, %d poles within %.3f m of the ground, wires end within %.2f m of their hooks and hang %.1f m up or more, %d trees below, %d poles on a road", GENS[2].presets[world],
              i ? "endless" : "in a loop", f.lines, f.poles, f.off, f.loose, f.low, f.trees, f.onRoads);
    }
    for (int dir = 0; dir < 2; dir++) {
        int ends = 0, met = 0;
        for (const FlowP& a : t[1]->wires)
            for (int b = 0; b < 2; b++) {
                const grow::Post& p = b ? a->posts.back() : a->posts.front();
                if (!(b ? a->borderB : a->borderA) || fabsf((dir ? p.p.z : p.p.x) - TILE) > .1f) continue;
                ends++;
                bool ok = false;
                for (const FlowP& c : t[2 + dir]->wires)
                    for (int e = 0; e < 2; e++) {
                        const grow::Post& q = e ? c->posts.back() : c->posts.front();
                        ok = ok || ((e ? c->borderB : c->borderA) && len(q.p - p.p + V(dir ? 0 : TILE, 0, dir ? TILE : 0)) < .01f && q.dx == p.dx && q.dz == p.dz && q.id == p.id);
                    }
                met += ok;
            }
        CHECK(ends > 0 && met == ends, "  %d of %d lines go on in the tile to the %s, from the same pole", met, ends, dir ? "south" : "east");
    }
    CHECK(t[0]->beacons.size() > 0, "  the masts have %d warning lights", (int)t[0]->beacons.size());
    // ---- by hand, over hills and a lake, one of them across the border of the loop, two sharing a pole
    s = firstScene();
    setLand(s, 2, 1, 0);
    s.sky = skyDefault(10);
    auto e = std::make_shared<Edits>();
    e->roads.push_back(someRoad("high voltage pylons", { { 60, 0, 90 }, { 300, 0, 120 }, { 430, 0, 260 } }));
    e->roads.push_back(someRoad("country road", { { 90, 0, 200 }, { 200, 0, 160 }, { 330, 0, 60 } }));
    e->roads.push_back(someRoad("telephone poles", { { 470, 0, 300 }, { 560, 0, 330 }, { 600, 0, 420 } }));
    e->roads.push_back(someRoad("telephone poles", { { 560, 0, 330 }, { 480, 0, 400 } }));
    e->roads.push_back(someRoad("old highway", { { 80, 0, 330 }, { 200, 0, 360 }, { 330, 0, 340 } }));
    s.edits = e;
    auto raw = std::make_shared<TileData>();
    growScene(s, 0, 0, *raw);
    double t0 = now_();
    auto d = withEdits(s, raw, 0, 0);
    WireFacts f = wiresOf(*d, TILE);
    CHECK(d->wires.size() == 3 && d->flows.size() == 2 && f.off < .06f && f.loose < .2f && !f.trees, "three lines by hand: %d poles within %.3f m of the ground, %d trees left below, %.0f ms", f.poles, f.off, f.trees, (now_() - t0) * 1000);
    int own = 0;
    for (const grow::Post& p : d->wires[2]->posts) own += p.own;
    CHECK(own == (int)d->wires[2]->posts.size() - 1, "where two lines meet there is one pole");
    int beside = 0;
    for (size_t i = 0; i < d->parts.size(); i++)
        if (d->owner[i] == -2 - 4) {
            grow::Verts v = grow::vertsOf(d->parts[i].mesh);
            float top = -1e9f;
            for (u32 k = 0; k < v.n; k++) top = tmax(top, v.p[k].p[1]);
            beside += top > 7;
        }
    CHECK(beside >= 8, "the old highway has %d telephone poles beside it", beside);
    CHECK(withEdits(s, raw, 0, 0)->hash() == d->hash(), "laid again they are the same");
    std::string path = g_dir + "test_results\\wires.scape", nm;
    Scene q;
    TileData bake;
    bool ok = saveScape(path, "wires", s, 0) && loadScape(path, nm, q, bake) && q.edits && q.edits->roads.size() == 5;
    auto raw2 = std::make_shared<TileData>();
    if (ok) growScene(q, 0, 0, *raw2);
    CHECK(ok && withEdits(q, raw2, 0, 0)->hash() == d->hash(), "they can be saved and read");
    s.lay.mode = LAY_PIECE;
    s.lay.size = 150;
    s.lay.cx = 230;
    s.lay.cz = 170;
    for (int round = 0; round < 2; round++) {
        s.lay.round = round != 0;
        auto p = withEdits(s, raw, 0, 0);
        Cut cut = cutOf(s.lay);
        auto count = [&](const TileData& a, int& out, int& hid) {
            int n = 0;
            for (size_t i = 0; i < a.parts.size(); i++) {
                if (a.owner[i] >= -1) continue;
                n++;
                hid += !cut.has(a.parts[i].ax, a.parts[i].az, 0);
                grow::Verts v = grow::vertsOf(a.parts[i].mesh);
                for (u32 k = 0; k < v.n; k++) out += !cut.has(v.p[k].p[0] + a.parts[i].p.x, v.p[k].p[2] + a.parts[i].p.z, -.01f);
            }
            return n;
        };
        int out = 0, hid = 0, n = count(*p, out, hid);
        ok = saveScape(path, "wires", s, raw.get()) && loadScape(path, nm, q, bake) && q.baked;
        auto b = ok ? withEdits(q, std::make_shared<TileData>(bake), 0, 0) : p;
        float off = 0;
        for (size_t k = 0; k < p->wires.size() && k < b->wires.size(); k++)
            for (size_t i = 0; i < p->wires[k]->posts.size() && i < b->wires[k]->posts.size(); i++) off = tmax(off, len(p->wires[k]->posts[i].p - b->wires[k]->posts[i].p));
        CHECK(n > 5 && !out && !hid && ok && off < .02f, "a %s piece ends its wires at the edge: %d pieces, %d corners outside, %d hidden; read back they are %.3f m off", round ? "round" : "square", n, out, hid, off);
        u32 tris = 0;
        std::vector<u8> glb = buildGlb(*p, cut, Surface::flat(), 1, s.lay.thick, 0, 256, &tris);
        CHECK(glbOk(glb), "and as .glb: %u triangles", tris);
    }
    s.lay = Layout();
    // ---- with the tool
    memset((void*)&g_ti, 0, offsetof(Input, chars));
    A.panels = true;
    A.nodes = false;
    A.look = LOOK_SMOOTH;
    A.size(1600, 900, 1);
    A.hist.clear();
    A.histAt = 0;
    s.edits.reset();
    A.show(s);
    A.dropAll();
    A.tool = T_LOOK;
    rest(-50, -50);
    A.reframe = false;
    A.cam = camAt(V(256, 10, 256), .5f, -.62f, 230);
    hitKey('P');
    A.roadStyleQ = grow::madeOf(*grow::preset("telephone poles"));
    rest(-50, -50);
    u32 h0 = sum(*A.at(0, 0)->d);
    vec3 at[3] = { { 190, 0, 300 }, { 250, 0, 250 }, { 330, 0, 270 } };
    float x = 0, y = 0;
    int seen = 0;
    for (vec3 p : at) {
        seen += overView(p.x, p.z, x, y);
        rest(x, y);
        click(x, y);
        rest(x, y);
    }
    CHECK(seen == 3 && A.theRoad() && A.theRoad()->dots.size() == 3 && A.drawing, "three clicks string a line, straight from one to the next");
    hitKey(VK_RETURN);
    rest(-50, -50);
    u32 h1 = sum(*A.at(0, 0)->d);
    CHECK(h1 != h0 && A.at(0, 0)->d->wires.size() == 1, "Enter ends it");
    hitKey(VK_ESCAPE);
    overView(220, 275, x, y);
    click(x, y);
    CHECK(A.road == 0 && !A.drawing, "a click below the wires chooses it");
    picture("wire_chosen");
    A.useStyle(grow::madeOf(*grow::preset("two-pole line")));
    A.endTouch();
    rest(-50, -50);
    CHECK(sum(*A.at(0, 0)->d) != h1, "another kind of pole can be chosen for it");
    A.useStyle(grow::madeOf(*grow::preset("country road")));
    A.endTouch();
    rest(-50, -50);
    CHECK(A.at(0, 0)->d->wires.empty() && A.at(0, 0)->d->flows.size() == 1, "it can even become a road");
    hitKey('Z', true);
    hitKey('Z', true);
    rest(-50, -50);
    CHECK(sum(*A.at(0, 0)->d) == h1, "undo brings the poles back");
    A.road = 0;
    A.roadDot = -1;
    A.drawing = false;
    hitKey(VK_DELETE);
    rest(-50, -50);
    CHECK(sum(*A.at(0, 0)->d) == h0, "Del takes the line away, without a trace");
    // ---- without end, over a corner of four tiles
    s.lay.mode = LAY_ENDLESS;
    A.show(s);
    A.dropAll();
    A.tool = T_LOOK;
    rest(-50, -50);
    A.reframe = false;
    A.cam = camAt(V(505, 20, 505), .5f, -.5f, 260);
    rest(-50, -50);
    A.setRoad(0, someRoad("high voltage pylons", { { 380, 0, 420 }, { 530, 0, 540 }, { 760, 0, 580 } }));
    A.setRoad(1, someRoad("old highway", { { 420, 0, 560 }, { 500, 0, 500 }, { 600, 0, 440 } }));
    A.endTouch();
    rest(-50, -50);
    std::vector<vec3> first;
    float apart = 0, off = 0;
    int tiles = 0;
    for (auto& l : A.live)
        for (const FlowP& w : l->d->wires) {
            tiles++;
            for (size_t i = 0; i < w->posts.size(); i++) {
                vec3 p = w->posts[i].p;
                if (p.x >= 0 && p.z >= 0 && p.x <= TILE && p.z <= TILE) off = tmax(off, fabsf(l->d->ground(p.x, p.z) - p.y));
                p = p + V(l->tx * TILE, 0, l->tz * TILE);
                if (first.size() <= i) first.push_back(p);
                else apart = tmax(apart, len(first[i] - p));
            }
        }
    CHECK(tiles >= 4 && first.size() > 3 && apart < .01f && off < .05f, "a line over a corner of four endless tiles: %d tiles know its %d pylons, %.3f m apart, %.3f m off the ground", tiles, (int)first.size(), apart, off);
    picture("wire_endless");
    // ---- from a ceiling
    s = firstScene();
    setLand(s, 0, 2, 11);
    e = std::make_shared<Edits>();
    e->roads.push_back(someRoad("telephone poles", { { 150, 0, 150 }, { 250, 0, 220 }, { 360, 0, 250 } }));
    s.edits = e;
    A.show(s);
    A.dropAll();
    A.noteT = 0;
    settle();
    f = wiresOf(*A.at(0, 0)->d, TILE);
    CHECK(f.poles > 5 && f.off < .02f && f.loose < .2f, "and one hangs from hangtown's ceiling: %d poles, %.3f m off", f.poles, f.off);
    A.panels = false;
    {
        const grow::Post p = A.at(0, 0)->d->wires[0]->posts[3];
        A.cam = camAt(p.p - V(0, 5, 0), yawOf(V(p.dx, 0, p.dz)) + .5f, .15f, 30);
        shot("wire_hanging", false);
    }
    // ---- pictures: every kind of mast and line standing in a land
    const int w = 512, h = 384, across = 5, down = 4;
    std::vector<u8> sheet((size_t)w * h * across * down * 3, 0);
    int n = 0;
    A.size(w, h, 1);
    A.r.sizeWindow(w, h);
    for (const grow::Preset& p : grow::PRESETS) {
        if (p.kind != grow::K_MAST && p.kind != grow::K_LINE) continue;
        const bool isMast = p.kind == grow::K_MAST;
        s = firstScene();
        setLand(s, 2, 1, 0);
        s.sky = skyDefault(10);
        e = std::make_shared<Edits>();
        if (isMast) {
            Placed k = { assetFor(std::string("grown:") + p.name, 0, 0), 200, 0, 140, 0, 1, V(1, 1, 1) };
            auto te = std::make_shared<TileEdit>();
            te->put.push_back(k);
            e->t[std::make_pair(0, 0)] = te;
        } else e->roads.push_back(someRoad(p.name, { { 60, 0, 90 }, { 200, 0, 140 }, { 430, 0, 170 } }));
        s.edits = e;
        A.show(s);
        A.dropAll();
        A.noteT = 0;
        settle();
        A.reframe = false;
        const float H = p.v[0] + (isMast ? p.v[grow::MA_SPIKE] + p.v[grow::MA_BIG] * .8f : 0);
        A.cam = camAt(V(200, A.at(0, 0)->d->ground(200, 140) + H * .5f, 140), 1.1f, -.06f, isMast ? H * 1.5f + 2 : H * 1.7f + 8);
        memset((void*)&A.ui.in, 0, offsetof(Input, chars));
        A.ui.in.x = A.ui.in.y = -100;
        A.ui.begin(A.ui.in);
        A.draw();
        A.ui.write(8, 18, p.name, BODY, INK);
        A.target();
        settle();
        const u8* b = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
        if (n < across * down)
            for (int j = 0; j < h; j++)
                for (int i = 0; i < w; i++)
                    for (int c = 0; c < 3; c++) sheet[(((size_t)(n / across * h + j)) * w * across + n % across * w + i) * 3 + c] = b[(j * w + i) * 4 + c];
        n++;
    }
    savePng(g_dir + "test_results\\wire_styles.png", w * across, h * down, 3, 8, sheet.data(), w * across * 3);
    A.size(1600, 900, 1);
    s = firstScene();
    setLand(s, 2, world, 0);
    s.sky = skyDefault(worlds::skyOf(2, world));
    A.show(s);
    A.dropAll();
    A.noteT = 0;
    shot("wire_world", false);
    const TileData& l = *A.at(0, 0)->d;
    int pic = 0;
    A.cam = camAt(V(256, 10, 256), 0, -1.5f, 480);
    shot("wire_world_map", false);
    int short_ = 0;
    for (int which = 11; which < 15; which++) { // no road stops just before another
        if (which == 12) continue;
        for (int mode = 0; mode < 2; mode++)
            for (int seed = 0; seed < 4; seed++) {
                Scene z = firstScene();
                setLand(z, 2, which, 0);
                z.land.seed = seed;
                z.lay.mode = mode ? LAY_ENDLESS : LAY_LOOP;
                TileData o;
                growScene(z, mode * 3, mode * 5, o);
                for (const RoadP& a : o.lanes)
                    for (int c = 0; c < 2 && a->q.kind == grow::K_ROAD; c++) {
                        vec3 p = c ? a->dots.back() : a->dots.front();
                        if (c ? a->borderB : a->borderA) continue;
                        bool joined = false;
                        for (const RoadP& b : o.lanes) {
                            float al = 0, of = 0;
                            FlowP w1 = flowOf(*b);
                            joined = joined || (a != b && b->q.kind == grow::K_ROAD && w1->nearest(p.x, p.z, mode ? 0 : TILE, w1->half + 1, al, of) < w1->half + 1);
                        }
                        for (const RoadP& b : o.lanes) {
                            if (joined) break;
                            FlowP w1 = flowOf(*b);
                            float al = 0, of = 0;
                            if (a == b || b->q.kind != grow::K_ROAD || w1->closed) continue;
                            float far_ = w1->nearest(p.x, p.z, mode ? 0 : TILE, 11, al, of);
                            if (far_ < 11 && far_ > w1->half + 1 && (al < .1f || al > w1->len - .1f)) short_++, LOG("  %s, seed %d%s: %.1f m short at %.0f %.0f", GENS[2].presets[which], seed, mode ? ", endless" : "", far_, p.x, p.z);
                        }
                    }
            }
    }
    CHECK(short_ < 1, "roads that lead to the end of another reach it, %d do not", short_);
    for (const FlowP& a : l.flows) {
        LOG("  %s, %.0f m, from %.0f %.0f to %.0f %.0f, rank %d", grow::label(grow::nameOf(a->q)).c_str(), a->len, a->s.front().x, a->s.front().z, a->s.back().x, a->s.back().z, a->rank);
        for (auto& sp : a->spans) {
            auto m = a->at((sp.first + sp.second) * .5f);
            LOG("    a bridge from %.0f to %.0f m at %.0f %.0f, %.1f m over the ground", sp.first, sp.second, m.x, m.z, m.y - m.g);
            if (pic) continue;
            A.cam = camAt(V(wrapF(m.x), m.y, wrapF(m.z)), yawOf(V(m.dx, 0, m.dz)) + .8f, -.4f, 40);
            shot("wire_bridge", false);
            pic = 1;
        }
    }
    pic = 0;
    for (const FlowP& a : l.wires) { // along the lines
        if (pic > 3 || a->posts.size() < 3) continue;
        const grow::Post& p = a->posts[1];
        float H = a->q.v[0];
        A.cam = camAt(V(wrapF(p.p.x), p.p.y + H * .6f, wrapF(p.p.z)), yawOf(V(p.dx, 0, p.dz)) + .35f, -.08f, H * 1.5f + 6);
        shot(("wire_world_" + std::to_string(pic++)).c_str(), false);
    }
    for (const FlowP& a : l.flows) // the highway
        if ((int)(a->q.v[grow::RD_BESIDE] + .5f) == grow::BY_WIRES && a->len > 80) {
            auto m = a->at(a->len * .4f);
            A.cam = camAt(V(wrapF(m.x), m.y + 3, wrapF(m.z)), yawOf(V(m.dx, 0, m.dz)) + .15f, -.10f, 24);
            shot("wire_highway", false);
            break;
        }
    A.show(firstScene());
}
