// roadtest.h - self-tests for paths and roads. Included by main.cpp after edittest.h.
#pragma once

struct RoadFacts {
    float steep = 0, poke = 0, bridge = 0, length = 0, gap = 0, turn = 0;
    int bad = 0, parts = 0;
};
static RoadFacts factsOf(const TileData& d) { // how well the roads on a tile lie on its ground
    RoadFacts r;
    float up = d.hang ? -1.0f : 1.0f;
    for (const FlowP& f : d.flows) {
        r.length += f->len;
        for (auto& s : f->spans) r.bridge += s.second - s.first;
        for (size_t i = 0; i < f->s.size(); i++) {
            const auto& s = f->s[i];
            r.bad += !(fabsf(s.y) < 1e5f) || !(fabsf(s.tilt) < 2);
            if (i && s.on < .5f && f->s[i - 1].on < .5f) r.steep = tmax(r.steep, fabsf(s.y - f->s[i - 1].y) / f->step / (f->q.v[grow::RD_CLIMB] / 100));
            if (s.on > .5f || s.x < 0 || s.z < 0 || s.x > TILE || s.z > TILE) continue;
            if (i > 3 && i + 4 < f->s.size() && f->s[i - 3].on < .5f && f->s[i + 3].on < .5f) r.poke = tmax(r.poke, fabsf(d.ground(s.x, s.z) * up - s.y));
        }
    }
    for (size_t i = 0; i < d.parts.size(); i++)
        if (i < d.owner.size() && d.owner[i] < -1) {
            r.parts++;
            grow::Verts v = grow::vertsOf(d.parts[i].mesh);
            r.bad += !v.n;
            for (u32 k = 0; k < v.n; k++) { // nothing far off to the side
                float x = v.p[k].p[0] + d.parts[i].p.x, z = v.p[k].p[2] + d.parts[i].p.z, off = v.p[k].n[3] < 0 ? 0 : 1e9f; // wires beside it cut corners
                r.bad += !(fabsf(v.p[k].p[1]) < 400);
                for (const FlowP& f : d.flows) {
                    float a = 0, o = 0;
                    if (off > 0 && flowNear(*f, x, z, f->all + 4.5f, TILE)) off = tmin(off, f->nearest(x, z, TILE, f->all + 4.5f, a, o) - f->all);
                }
                r.bad += off > 4.4f;
            }
        }
    return r;
}
static u32 sum(const TileData& d) { // like hash(), but by what the road pieces are called: their numbers are used again
    TileData q = d;
    u32 k = 0;
    for (Part& p : q.parts)
        if (!lib().m[p.mesh].name.compare(0, 5, "laid:")) {
            for (char c : lib().m[p.mesh].name) k = (k ^ (u8)c) * 16777619u;
            p.mesh = 0;
        }
    return q.hash() ^ k;
}
static float seam(const TileData& a, const TileData& b, bool east, int& normals) { // how far two neighbors are apart along their border
    float g = 0;
    for (int i = 0; i < GW; i++) {
        const GroundV &p = east ? a.gpu[i * GW + GN] : a.gpu[GN * GW + i], &q = east ? b.gpu[i * GW] : b.gpu[i];
        g = tmax(g, fabsf(p.h - q.h));
        int dx = abs((int16_t)(p.normal & 65535) - (int16_t)(q.normal & 65535)), dz = abs((int16_t)(p.normal >> 16) - (int16_t)(q.normal >> 16));
        normals += dx + dz > 3000;
    }
    return g;
}
static RoadP someRoad(const char* style, std::initializer_list<vec3> dots) {
    auto r = std::make_shared<Road>();
    r->q = grow::madeOf(*grow::preset(style));
    for (vec3 d : dots) r->dots.push_back(V(d.x, 0, d.z));
    return r;
}
static bool overView(float x, float z, float& sx, float& sy) {
    float y = 0;
    if (A.s.lay.mode == LAY_ENDLESS) x -= A.cam.tx * TILE, z -= A.cam.tz * TILE;
    return A.groundAt(x, z, y) && A.onScreen(V(x, y, z), sx, sy) && sx > A.vpX + 160 && sx < A.vpX + A.vpW - 20 && sy > A.vpY + 20 && sy < A.vpY + A.vpH - 20;
}
static void roadTest() {
    // ---- the nodes' own, in a loop and without end
    const int village = 11, passes = 13;
    int which[2] = { village, passes };
    for (int w : which) {
        Scene s = firstScene();
        setLand(s, 2, w, 0);
        std::shared_ptr<TileData> t[4], raw[4];
        double t0 = now_();
        inParallel(4, [&](int i) {
            Scene q = s;
            if (i) q.lay.mode = LAY_ENDLESS;
            raw[i] = std::make_shared<TileData>();
            int tx = i == 2 ? 6 : 5, tz = i == 3 ? -2 : -3;
            if (!i) tx = tz = 0;
            growScene(q, tx, tz, *raw[i]);
            t[i] = withEdits(q, raw[i], tx, tz);
        });
        double grown = now_() - t0;
        t0 = now_();
        layNow(s, *raw[0], 0, 0);
        double lay = now_() - t0;
        RoadFacts f = factsOf(*t[0]), e = factsOf(*t[1]);
        float loop = 0;
        for (int i = 0; i < GW; i++) loop = tmax(loop, tmax(fabsf(t[0]->h[i * GW] - t[0]->h[i * GW + GN]), fabsf(t[0]->h[i] - t[0]->h[GN * GW + i])));
        int nn = 0;
        float g1 = seam(*t[1], *t[2], true, nn), g2 = seam(*t[1], *t[3], false, nn);
        CHECK(t[0]->flows.size() > 3 && !f.bad && !e.bad && f.parts > 20, "%s: %d roads, %.0f m, %.0f m of it bridge, %d pieces (%.1f s for four, laying one %.0f ms)", GENS[2].presets[w], (int)t[0]->flows.size(), f.length, f.bridge, f.parts, grown, lay * 1000);
        LOG("  climbs %.2f of what it may, the ground is within %.2f m of the road; endless: %d roads, %.2f, %.2f m", f.steep, f.poke, (int)t[1]->flows.size(), e.steep, e.poke);
        CHECK(loop < .01f && g1 < .02f && g2 < .02f && nn < 8, "  it closes in a loop within %.4f m, neighbors meet within %.4f and %.4f m, %d edges of light", loop, g1, g2, nn);
        int ends = 0, met = 0;
        for (const FlowP& a : t[1]->flows)
            for (int b = 0; b < 2; b++) {
                const auto& p = b ? a->s.back() : a->s.front();
                if (!(b ? a->borderB : a->borderA) || fabsf(p.x - TILE) > .1f) continue;
                ends++;
                for (const FlowP& c : t[2]->flows)
                    for (int d = 0; d < 2; d++) {
                        const auto& q = d ? c->s.back() : c->s.front();
                        met += (d ? c->borderB : c->borderA) && fabsf(q.x) < .1f && fabsf(q.z - p.z) < .01f && fabsf(q.y - p.y) < .01f;
                    }
            }
        CHECK(ends > 0 && met == ends, "  %d of %d roads go on in the next tile, at the same height", met, ends);
        std::shared_ptr<TileData> again = std::make_shared<TileData>();
        growScene(s, 0, 0, *again);
        CHECK(sum(*withEdits(s, again, 0, 0)) == sum(*t[0]) && again->laid->parts.size() == t[0]->parts.size(), "  and grows the same way twice");
    }
    // ---- by hand: across hills and a lake
    Scene s = firstScene();
    setLand(s, 2, 1, 0);
    s.sky = skyDefault(10);
    auto e = std::make_shared<Edits>();
    e->roads.push_back(someRoad("country road", { { 60, 0, 90 }, { 180, 0, 140 }, { 300, 0, 120 }, { 430, 0, 210 } }));
    e->roads.push_back(someRoad("forest track", { { 300, 0, 120 }, { 290, 0, 220 }, { 200, 0, 320 }, { 90, 0, 400 } }));
    e->roads.push_back(someRoad("cobbled street", { { 470, 0, 300 }, { 540, 0, 330 }, { 590, 0, 420 } }));
    s.edits = e;
    auto raw = std::make_shared<TileData>();
    growScene(s, 0, 0, *raw);
    double t0 = now_();
    auto d = withEdits(s, raw, 0, 0);
    double ms = (now_() - t0) * 1000;
    RoadFacts f = factsOf(*d);
    CHECK(!f.bad && f.parts > 40 && f.poke < .5f, "three roads drawn over hills: %.0f m, %.0f m of bridge, %d pieces, %.0f ms; climbs %.2f of what it may, the ground is within %.2f m", f.length, f.bridge, f.parts, ms, f.steep, f.poke);
    t0 = now_();
    auto d2 = withEdits(s, raw, 0, 0);
    CHECK(d2->hash() == d->hash(), "laid again it is the same, pieces and all (%.0f ms)", (now_() - t0) * 1000);
    float loop = 0;
    for (int i = 0; i < GW; i++) loop = tmax(loop, tmax(fabsf(d->h[i * GW] - d->h[i * GW + GN]), fabsf(d->h[i] - d->h[GN * GW + i])));
    CHECK(loop < .001f, "a road over the border of a loop leaves no crack: %.5f m", loop);
    { // a junction lies at one height
        const grow::Flow &a = *d->flows[0], &b = *d->flows[1];
        float al = 0, of = 0;
        a.nearest(b.s[0].x, b.s[0].z, TILE, 20, al, of);
        CHECK(fabsf(a.at(al).y - b.s[0].y) < .12f && b.rank > a.rank, "where one road leaves another they are %.3f m apart", fabsf(a.at(al).y - b.s[0].y));
    }
    int stand = 0;
    for (size_t i = 0; i < d->parts.size(); i++) {
        const Part& p = d->parts[i];
        if (d->owner[i] == -1)
            for (const FlowP& q : d->flows) stand += onRoad(*q, p.ax, p.az, -.05f, TILE);
    }
    CHECK(!stand, "%d things stand on a road", stand);
    std::string path = g_dir + "test_results\\roads.scape", nm;
    Scene q;
    TileData bake;
    bool ok = saveScape(path, "roads", s, 0) && loadScape(path, nm, q, bake) && q.edits && q.edits->roads.size() == 3;
    auto raw2 = std::make_shared<TileData>();
    if (ok) growScene(q, 0, 0, *raw2);
    CHECK(ok && withEdits(q, raw2, 0, 0)->hash() == d->hash(), "roads can be saved and read");
    // a set piece: nothing sticks out, and from the file it is the same
    s.lay.mode = LAY_PIECE;
    s.lay.size = 150;
    s.lay.cx = 230;
    s.lay.cz = 170;
    for (int round = 0; round < 2; round++) {
        s.lay.round = round != 0;
        auto p = withEdits(s, raw, 0, 0);
        Cut cut = cutOf(s.lay);
        int out = 0, pieces = 0, hid = 0;
        float reach = 0;
        for (size_t i = 0; i < p->parts.size(); i++) {
            if (p->owner[i] >= -1) continue;
            pieces++;
            hid += !cut.has(p->parts[i].ax, p->parts[i].az, 0);
            grow::Verts v = grow::vertsOf(p->parts[i].mesh);
            for (u32 k = 0; k < v.n; k++) {
                float x = v.p[k].p[0] + p->parts[i].p.x, z = v.p[k].p[2] + p->parts[i].p.z;
                out += !cut.has(x, z, -.01f);
                reach = tmax(reach, round ? sqrtf((x - cut.x) * (x - cut.x) + (z - cut.z) * (z - cut.z)) : tmax(fabsf(x - cut.x), fabsf(z - cut.z)));
            }
        }
        ok = saveScape(path, "roads", s, raw.get()) && loadScape(path, nm, q, bake) && q.baked;
        auto b = ok ? withEdits(q, std::make_shared<TileData>(bake), 0, 0) : p;
        float off = 0;
        for (const FlowP& a : p->flows)
            for (const FlowP& c : b->flows)
                if (a->s.size() == c->s.size() && fabsf(a->s[0].x - c->s[0].x) < .01f)
                    for (size_t k = 0; k < a->s.size(); k++)
                        if (cut.has(a->s[k].x, a->s[k].z, 0)) off = tmax(off, fabsf(a->s[k].y - c->s[k].y));
        CHECK(pieces > 5 && !out && !hid && reach > cut.half - .6f && ok && off < .02f, "a %s piece ends its roads at the edge: %d pieces, %d corners outside, up to %.2f of %.0f m; read back they are %.3f m off", round ? "round" : "square", pieces, out, reach, cut.half, off);
        u32 tris = 0;
        std::vector<u8> glb = buildGlb(*p, cut, Surface::flat(), 1, s.lay.thick, 0, 256, &tris);
        CHECK(glbOk(glb), "and as .glb: %u triangles, %.1f MB", tris, glb.size() / 1048576.0);
    }
    s.lay = Layout();
    // ---- with the tool
    memset((void*)&g_ti, 0, offsetof(Input, chars));
    A.panels = true;
    A.nodes = false;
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
    A.roadStyleQ = grow::madeOf(*grow::preset("cobbled street"));
    rest(-50, -50);
    u32 h0 = sum(*A.at(0, 0)->d);
    vec3 at[4] = { { 190, 0, 300 }, { 250, 0, 250 }, { 300, 0, 215 }, { 330, 0, 270 } };
    int seen = 0;
    float x = 0, y = 0;
    for (int i = 0; i < 4; i++) {
        seen += overView(at[i].x, at[i].z, x, y);
        rest(x, y);
        click(x, y);
        rest(x, y);
    }
    picture("road_drawing");
    int hands = 0;
    if (A.theRoad())
        for (vec3 p : A.theRoad()->dots) hands += p.y < .5f;
    CHECK(seen == 4 && A.theRoad() && hands == 4 && A.drawing, "four clicks make a road with %d dots of yours and %d it found itself", hands, A.theRoad() ? (int)A.theRoad()->dots.size() - hands : -1);
    hitKey(VK_RETURN);
    rest(-50, -50);
    u32 h1 = sum(*A.at(0, 0)->d);
    size_t steps = A.hist.size();
    CHECK(!A.drawing && A.road == 0 && h1 != h0, "Enter ends it");
    // a click on it chooses it, a dot can be dragged
    hitKey(VK_ESCAPE);
    CHECK(A.road < 0, "Esc lets go of it");
    overView(250, 250, x, y);
    click(x, y);
    CHECK(A.road == 0 && !A.drawing, "a click on it chooses it again");
    overView(250, 250, x, y);
    float x2 = 0, y2 = 0;
    overView(235, 225, x2, y2);
    press(x, y);
    dragTo(x2, y2, 14);
    letGo();
    rest(-50, -50);
    u32 h2 = sum(*A.at(0, 0)->d);
    float nearest = 1e9f;
    if (A.theRoad())
        for (vec3 p : A.theRoad()->dots)
            if (p.y < .5f) nearest = tmin(nearest, len(V(p.x - 235, 0, p.z - 225)));
    CHECK(h2 != h1 && nearest < 4 && A.hist.size() == steps + 1, "a dot is dragged to within %.1f m of where it should go, as %d step", nearest, (int)(A.hist.size() - steps));
    picture("road_chosen");
    hitKey('Z', true);
    rest(-50, -50);
    CHECK(sum(*A.at(0, 0)->d) == h1, "undo puts it back");
    for (int i = 0; i < 12 && A.s.edits && !A.s.edits->empty(); i++) hitKey('Z', true);
    rest(-50, -50);
    CHECK(sum(*A.at(0, 0)->d) == h0, "and further back there is no road and no trace of one");
    for (int i = 0; i < 12; i++) hitKey('Y', true);
    rest(-50, -50);
    CHECK(sum(*A.at(0, 0)->d) == h2, "redo brings it all again");
    A.road = 0;
    A.roadDot = -1;
    A.drawing = false;
    hitKey(VK_DELETE);
    rest(-50, -50);
    CHECK(A.s.edits && A.s.edits->roads.empty() && sum(*A.at(0, 0)->d) == h0, "Del takes it away");
    // ---- without end: over the corner of four tiles, and past a hill pushed up on the way
    s.lay.mode = LAY_ENDLESS;
    A.show(s);
    A.dropAll();
    A.tool = T_LOOK;
    rest(-50, -50);
    A.reframe = false;
    A.cam = camAt(V(505, 20, 505), .5f, -.7f, 260);
    rest(-50, -50);
    A.setRoad(0, someRoad("country road", { { 420, 0, 440 }, { 500, 0, 500 }, { 530, 0, 560 }, { 640, 0, 600 } }));
    A.setRoad(1, someRoad("gravel drive", { { 500, 0, 500 }, { 560, 0, 470 }, { 600, 0, 400 } }));
    A.endTouch();
    rest(-50, -50);
    auto cracks = [&](int& nn) {
        float g = 0;
        for (auto& l : A.live) {
            if (Live* o = A.at(l->tx + 1, l->tz)) g = tmax(g, seam(*l->d, *o->d, true, nn));
            if (Live* o = A.at(l->tx, l->tz + 1)) g = tmax(g, seam(*l->d, *o->d, false, nn));
        }
        return g;
    };
    int nn = 0;
    float g = cracks(nn);
    size_t known = A.s.edits->roads[0]->g.size();
    CHECK(known > 100 && g < .001f && nn < 8, "a road over a corner of four endless tiles knows its ground (%d steps) and leaves no crack: %.5f m, %d edges of light", (int)known, g, nn);
    picture("road_endless");
    float mid0 = A.s.edits->roads[0]->g[known / 2].m;
    A.tool = T_RAISE;
    A.brushR = 40;
    A.brushPow = .7f;
    if (overView(515, 530, x, y)) {
        press(x, y);
        for (int i = 0; i < 30; i++) turn();
        letGo();
    }
    rest(-50, -50);
    nn = 0;
    g = cracks(nn);
    CHECK(A.s.edits->roads[0]->g[known / 2].m > mid0 + 2 && g < .001f, "ground pushed up under it takes the road along, from %.1f to %.1f m, still without a crack: %.5f m", mid0, A.s.edits->roads[0]->g[known / 2].m, g);
    A.tool = T_LOOK;
    // ---- on a ceiling
    s = firstScene();
    setLand(s, 0, 2, 11);
    e = std::make_shared<Edits>();
    e->roads.push_back(someRoad("roman road", { { 150, 0, 150 }, { 250, 0, 220 }, { 360, 0, 250 } }));
    s.edits = e;
    A.show(s);
    A.dropAll();
    A.noteT = 0;
    settle();
    f = factsOf(*A.at(0, 0)->d);
    CHECK(!f.bad && f.parts > 10 && f.poke < .5f, "a road hangs from hangtown's ceiling: %d pieces, the ground within %.2f m", f.parts, f.poke);
    {
        const auto& m = A.at(0, 0)->d->flows[0]->at(120);
        A.cam = camAt(V(m.x, -m.y - 2, m.z), yawOf(V(m.dx, 0, m.dz)) + .5f, .30f, 34);
        shot("road_hanging", false);
    }
    // ---- pictures of every style on a hillside, and of the worlds that have them
    A.look = LOOK_SMOOTH;
    const int w = 512, h = 320, across = 4;
    std::vector<u8> sheet;
    int n = 0;
    A.size(w, h, 1);
    A.r.sizeWindow(w, h);
    A.panels = false;
    std::vector<const grow::Preset*> styles;
    for (const grow::Preset& p : grow::PRESETS)
        if (p.kind == grow::K_ROAD) styles.push_back(&p);
    sheet.assign((size_t)w * h * across * 4 * 3, 0);
    for (const grow::Preset* p : styles) {
        s = firstScene();
        setLand(s, 2, 1, 0);
        s.sky = skyDefault(10);
        e = std::make_shared<Edits>();
        e->roads.push_back(someRoad(p->name, { { 60, 0, 90 }, { 180, 0, 140 }, { 300, 0, 120 }, { 430, 0, 210 } }));
        s.edits = e;
        A.show(s);
        A.dropAll();
        A.noteT = 0;
        settle();
        A.reframe = false;
        const auto m = A.at(0, 0)->d->flows[0]->at(95);
        float wide = p->v[grow::RD_WIDE];
        A.cam = camAt(V(m.x, m.y + 1, m.z), yawOf(V(m.dx, 0, m.dz)) + .45f, -.32f, 11 + wide * 2.2f);
        memset((void*)&A.ui.in, 0, offsetof(Input, chars));
        A.ui.in.x = A.ui.in.y = -100;
        A.ui.begin(A.ui.in);
        A.draw();
        A.ui.write(8, 18, p->name, BODY, WHITE);
        A.target();
        settle();
        const u8* b = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
        if (n < across * 4)
            for (int j = 0; j < h; j++)
                for (int i = 0; i < w; i++)
                    for (int c = 0; c < 3; c++) sheet[(((size_t)(n / across * h + j)) * w * across + n % across * w + i) * 3 + c] = b[(j * w + i) * 4 + c];
        n++;
    }
    savePng(g_dir + "test_results\\road_styles.png", w * across, h * 4, 3, 8, sheet.data(), w * across * 3);
    A.size(1600, 900, 1);
    for (int w1 : which) {
        s = firstScene();
        setLand(s, 2, w1, 0);
        s.sky = skyDefault(worlds::skyOf(2, w1));
        A.show(s);
        A.dropAll();
        A.noteT = 0;
        shot((std::string("road_world_") + std::to_string(w1)).c_str(), false);
        Cam c = A.cam;
        A.cam = camAt(V(256, 10, 256), 0, -1.5f, 480);
        shot((std::string("road_world_") + std::to_string(w1) + "_map").c_str(), false);
        A.cam = c;
        const TileData& t = *A.at(0, 0)->d;
        int pic = 0;
        for (const FlowP& q1 : t.flows) { // along the road, at a bridge if there is one
            float at1 = q1->spans.empty() ? q1->len * .5f : (q1->spans[0].first + q1->spans[0].second) * .5f;
            if (pic > 3 || q1->len < 60 || (q1->spans.empty() && pic > 1)) continue;
            auto m = q1->at(at1);
            m.x = wrapF(m.x);
            m.z = wrapF(m.z);
            A.cam = camAt(V(m.x, m.y + 1.5f, m.z), yawOf(V(m.dx, 0, m.dz)) + (q1->spans.empty() ? .35f : 1.0f), -.22f, q1->spans.empty() ? 26 : 34);
            shot((std::string("road_world_") + std::to_string(w1) + "_" + std::to_string(pic++)).c_str(), false);
        }
    }
    // the panel, and the node's
    s = firstScene();
    setLand(s, 2, village, 0);
    s.sky = skyDefault(worlds::skyOf(2, village));
    A.panels = true;
    A.show(s);
    A.dropAll();
    A.nodes = A.fitNext = true;
    A.node = A.s.graph->find(N_ROADS);
    rest(-50, -50);
    picture("road_node");
    std::string was = A.s.graph->n[A.node].what;
    CHECK(was == "grown:village street" && A.at(0, 0)->d->flows.size() > 3, "the Roads node is there to be changed");
    A.nodes = false;
    A.node = -1;
    A.show(firstScene());
}
