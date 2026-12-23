// linktest.h - self-tests for what one kind of generator tells another. Included by main.cpp.
#pragma once

static std::shared_ptr<Eval> fieldsOf(const Graph& g, bool endless, int tx, int tz, TileData& o, const SkyIn& sky = SkyIn()) { // every node's numbers, at full size
    auto e = std::make_shared<Eval>(g, 5, !endless, tx, tz, GN);
    growGraph(g, 5, endless, tx, tz, o, sky, e.get());
    return e;
}
static void linkTest() {
    bool same = NWEATHER == sizeof WEATHER_KINDS / sizeof WEATHER_KINDS[0];
    for (int i = 0; same && i < NWEATHER; i++) same = !strcmp(WEATHERS[i].name, WEATHER_KINDS[i]);
    CHECK(same, "the Weather node knows the same %d kinds as the buttons", NWEATHER);

    // ---- near: compared with measuring from every thing
    worlds::Mk m;
    int h = m.node(N_NOISE, "", { { 1, 200 }, { 5, -8 }, { 6, 24 } }), w = m.world(h, 0x808080, 0, 0x4080a0);
    int rocks = m.scatter("", "mesh:boulder", -1, { { 0, .5f }, { 1, 40 }, { 5, 0 }, { 4, 0 }, { 3, 90 } });
    int road = m.roads("", "grown:country road", -1, { { 0, 4 } });
    const int n[4] = { m.node(N_NEAR, "", { { 1, 6 }, { 2, 10 } }, rocks), m.node(N_NEAR, "", { { 1, 3 }, { 2, 9 } }, road), m.node(N_NEAR, "", { { 1, 4 }, { 2, 12 } }, w), m.node(N_SUN, "", {}, h) };
    TileData a, b, c;
    auto e = fieldsOf(m.g, false, 0, 0, a);
    float worst = 0;
    int things = 0, on = 0, dots = 0, wrong = 0;
    for (const Part& p : a.parts) things += p.mesh == a.parts[0].mesh;
    for (int z = 0; z < GN; z += 3)
        for (int x = 0; x < GN; x += 3) {
            float d = 1e9f;
            for (const Part& p : a.parts)
                for (int k = 0; k < 9; k++) {
                    const float dx = p.ax + (k % 3 - 1) * TILE - x * GCELL, dz = p.az + (k / 3 - 1) * TILE - z * GCELL;
                    d = tmin(d, sqrtf(dx * dx + dz * dz));
                }
            worst = tmax(worst, fabsf((*e->memo[n[0]])[e->at(x, z)] - (1 - smooth(6, 16, d))));
            const bool wet = a.h[z * GW + x] < a.water;
            wrong += wet && (*e->memo[n[2]])[e->at(x, z)] < .999f;
        }
    CHECK(things > 20 && worst < .02f, "near things: right to %.4f around %d boulders", worst, things);
    CHECK(!wrong, "near water: 1 everywhere on it, %d wrong", wrong);
    for (const RoadP& r : a.lanes) {
        FlowP f = flowOf(*r);
        for (size_t i = 0; i < f->s.size(); i += 9) {
            const int x = (int)(wrapF(f->s[i].x) / GCELL + .5f), z = (int)(wrapF(f->s[i].z) / GCELL + .5f);
            dots++;
            on += (*e->memo[n[1]])[e->at(x, z)] > .999f;
        }
    }
    float mean = 0;
    for (int i = 0; i < GN * GN; i++) mean += (*e->memo[n[1]])[e->at(i % GN, i / GN)] / (GN * GN);
    CHECK(dots > 50 && on == dots && mean > .01f && mean < .6f, "near roads: 1 at %d of %d places on them, %.2f on average", on, dots, mean);
    // and the same from both sides of a border
    static const char* const WHAT[4] = { "things", "roads", "water", "the sun" };
    auto e0 = fieldsOf(m.g, true, 5, -3, a), e1 = fieldsOf(m.g, true, 6, -3, b), e2 = fieldsOf(m.g, true, 5, -2, c);
    for (int k = 0; k < 4; k++) {
        float gap = 0;
        for (int i = 0; i <= GN; i++) gap = tmax(gap, tmax(fabsf((*e0->memo[n[k]])[e0->at(GN, i)] - (*e1->memo[n[k]])[e1->at(0, i)]), fabsf((*e0->memo[n[k]])[e0->at(i, GN)] - (*e2->memo[n[k]])[e2->at(i, 0)])));
        CHECK(gap < .02f, "  neighbors agree about %s: %.4f apart", WHAT[k], gap);
    }

    // ---- who may follow whom
    {
        Graph g = m.g;
        const int s2 = (int)g.n.size();
        g.n.push_back(newNode(N_SCATTER));
        g.n.push_back(newNode(N_ROADS));
        bool ok = !g.plug(n[0], rocks, 0) && !g.plug(n[2], h, 0) && !g.plug(n[0], w, 0) && !g.plug(rocks, s2, 0) && !g.plug(n[1], road, 0) && g.plug(n[0], s2, 0) && g.plug(n[1], s2 + 1, 0);
        CHECK(ok, "nothing can follow itself, and only Near listens to things and roads");
        g.n[s2].into = "grown:oak";
        Graph back;
        std::string t = graphText(g), ln;
        for (char q : t) {
            if (q != '\n') {
                ln += q;
                continue;
            }
            const size_t k = ln.find('=');
            graphLine(back, ln.substr(0, k), ln.substr(k + 1));
            ln.clear();
        }
        checkGraph(back);
        CHECK(graphText(back) == t && back.n[s2].into == "grown:oak" && back.n[n[0]].in[0] == rocks, "wires from things and what they turn into come back from a file");
    }

    // ---- the ready-made ones, each on a village
    const Graph& village = *worlds::graphOf(2, startNamed("a village"));
    SkyR snowy = skyDefault(10);
    setWeather(snowy, 9);
    const SkyIn plain = skyInOf(skyDefault(10)), snow = skyInOf(snowy);
    SkyR rainy = skyDefault(10);
    setWeather(rainy, 6);
    TileData before[3];
    const SkyIn skies[3] = { plain, snow, skyInOf(rainy) };
    for (int i = 0; i < 3; i++) growGraph(village, 3, false, 0, 0, before[i], skies[i]);
    std::vector<std::string> err(links::NLINK);
    std::vector<Fit> fit(links::NLINK);
    std::vector<int> did(links::NLINK, 0);
    inParallel(links::NLINK, [&](int i) {
        Graph g = village;
        err[i] = links::add(g, i, before[0].lo, before[0].hi);
        if (!err[i].empty()) return;
        fit[i] = fitOf(g, 3);
        for (int k = 0; k < 3; k++) {
            TileData t;
            growGraph(g, 3, false, 0, 0, t, skies[k]);
            did[i] |= (t.hash() != before[k].hash() || t.lanes.size() != before[k].lanes.size() || paintOf(t) != paintOf(before[k]) || !t.air.empty()) << k;
        }
    });
    int bad = 0;
    for (int i = 0; i < links::NLINK; i++) {
        const Fit& f = fit[i];
        const int id = links::LINKS[i].id;
        const bool asks = id == links::L_DRIFTS || id == links::L_BARE || id == links::L_LUSH;
        const bool ok = err[i].empty() && !f.bad && f.loop < .01f && f.step < .02f && f.colors < 60 && did[i] && (!asks || !(did[i] & 1)); // what asks for snow or rain leaves the land alone without it
        bad += !ok;
        LOG("  %s %-28s %5.0f ms, loop %.4f, step %.4f, %d colors, shows under%s%s%s  %s", ok ? "ok  " : "BAD ", links::LINKS[i].name, f.ms, f.loop, f.step, f.colors, did[i] & 1 ? " plain" : "", did[i] & 2 ? " snow" : "", did[i] & 4 ? " rain" : "", err[i].c_str());
    }
    CHECK(!bad, "%d ready-made links work, %d do not", links::NLINK - bad, bad);
    Graph bare = *worlds::graphOf(2, 0);
    int told = 0;
    for (int i = 0; i < links::NLINK; i++) {
        Graph g = bare;
        told += !links::add(g, i, 0, 0).empty();
    }
    CHECK(told >= 7, "on a blank sheet %d of them say what is missing", told);

    // ---- things in between two things
    AssetP oak = assetFor("grown:oak", 0, 0), maple = assetFor("grown:maple in autumn", 0, 0), stone = assetFor("mesh:boulder", 0, 0), half = between(oak, maple, .5f);
    grow::Made mk;
    CHECK(half && grow::parse(lib().m[half->pieces[0].mesh].name, mk) && fabsf(mk.v[0] - 13.5f) < .11f && !between(oak, stone, .5f), "half way from an oak to a maple is a tree of its own");

    // ---- weather that comes and goes
    float jump = 0;
    int off = 0;
    for (int from = 0; from < NWEATHER; from++)
        for (int to = 0; to < NWEATHER; to++) {
            SkyR s0 = skyDefault(10);
            setWeather(s0, from);
            SkyR was = s0;
            for (int i = 0; i <= 200; i++) {
                SkyR q = s0;
                mixWeather(q, to, i / 200.0f);
                if (!i) off += memcmp(q.v, s0.v, sizeof q.v) != 0;
                for (int k : { (int)SK_CLOUD, (int)SK_GLOOM, (int)SK_FOG, (int)SK_WET, (int)SK_BOLT }) jump = tmax(jump, fabsf(q.v[k] - was.v[k]));
                const float m0 = was.v[SK_FALL] > .5f ? was.v[SK_MUCH] : 0, m1 = q.v[SK_FALL] > .5f ? q.v[SK_MUCH] : 0;
                jump = tmax(jump, was.v[SK_FALL] == q.v[SK_FALL] ? fabsf(m1 - m0) : tmax(m0, m1));
                if (was.v[SK_KIND] != q.v[SK_KIND]) jump = tmax(jump, tmin(was.v[SK_CLOUD], q.v[SK_CLOUD]));
                for (int k = 0; k < SK_N; k++) off += !(q.v[k] >= skyLo(k) && q.v[k] <= skyHi(k));
                was = q;
            }
            SkyR full = s0;
            setWeather(full, to);
            off += fabsf(was.v[SK_CLOUD] - full.v[SK_CLOUD]) > .001f || (full.v[SK_FALL] > .5f && was.v[SK_FALL] != full.v[SK_FALL]) || was.v[SK_WIND] != s0.v[SK_WIND];
        }
    CHECK(jump < .03f && !off, "every weather comes over every other without a jump: %.4f at most in a 200th of the way, %d wrong", jump, off);

    // ---- in the window: the land grows again only for what it looks at
    Scene s = firstScene();
    const int one = startNamed("one leads to another");
    setLand(s, 2, one, 0);
    s.sky = skyDefault(worlds::skyOf(2, one));
    A.show(s);
    settle();
    int v0 = A.version;
    A.s.sky.v[SK_GLOOM] = .4f;
    settle();
    const bool stays = A.version == v0;
    A.s.sky.v[SK_LIES] = .8f;
    settle();
    const bool grows = A.version > v0 && A.at(0, 0) && A.at(0, 0)->version == A.version;
    v0 = A.version;
    A.s.sky.v[SK_AZ] += 60;
    settle();
    CHECK(stays && grows && A.version > v0, "more gloom changes nothing on the ground, snow and another sun do");
    {
        std::string path = g_dir + "test_results\\linked.scape", nm;
        Scene q;
        TileData bake;
        s.lay.mode = LAY_PIECE;
        growScene(s, 0, 0, a);
        const bool ok = saveScape(path, "linked", s, &a) && loadScape(path, nm, q, bake) && bake.air.size() == a.air.size() && a.air.size() == 2;
        float d = 0;
        for (size_t i = 0; ok && i < a.air.size(); i++)
            for (size_t k = 0; k < a.air[i].f.size(); k++) d = tmax(d, fabsf(a.air[i].f[k] - bake.air[i].f[k]));
        CHECK(ok && d < .002f, "a set piece keeps the weather it makes");
        s.lay.mode = LAY_LOOP;
    }

    // ---- pictures
    A.look = LOOK_SMOOTH;
    A.show(s);
    settle();
    shot("link_world", false);
    const TileData& d = *A.at(0, 0)->d;
    vec3 top = V(256, -1e9f, 256), home = V(256, 0, 256), low = V(256, 1e9f, 256), oakAt = home;
    for (int i = 0; i < GW * GW; i++) {
        const vec3 p = V(i % GW * GCELL, d.h[i], i / GW * GCELL);
        if (p.y > top.y) top = p;
        if (p.y < low.y) low = p;
    }
    for (const Part& p : d.parts) {
        const std::string& nm = lib().m[p.mesh].name;
        grow::Made q;
        if (!grow::parse(nm, q)) continue;
        if (q.kind == 8) home = p.p;
        if (q.kind == 0) oakAt = p.p;
    }
    A.cam = camAt(home + V(0, 3, 0), .6f, -.32f, 46);
    shot("link_village", false);
    A.cam = camAt(oakAt + V(0, 2, 0), .9f, -.25f, 24);
    shot("link_oaks", false);
    A.cam = camAt(top + V(0, 4, 0), 2.2f, -.2f, 40);
    shot("link_top", false);
    CHECK(A.underSky().sky.v[SK_FALL] == FALL_SNOW, "it snows at the top");
    A.cam = camAt(low + V(0, 5, 0), .6f, -.16f, 40);
    shot("link_water", false);
    CHECK(A.underSky().sky.v[SK_FOG] > .2f, "and there is fog by the water: %.2f", A.underSky().sky.v[SK_FOG]);
    Scene q = s;
    setWeather(q.sky, 9);
    A.show(q);
    settle();
    shot("link_world_snow", false);
    A.nodes = true;
    A.fitNext = true;
    A.show(s);
    settle();
    shot("link_board", true);
    shot("link_board", true);
    A.linkMenu(420, 380);
    shot("link_menu", true);
    A.pop.on = false;
    for (int i = 0; i < (int)A.s.graph->n.size(); i++)
        if (A.s.graph->n[i].label == "oaks, in autumn higher up") A.node = i;
    shot("link_node", true);
    A.nodes = false;
    A.node = -1;
    q = s;
    q.lay.mode = LAY_ENDLESS;
    A.show(q);
    A.dropAll();
    settle();
    settle();
    A.cam = camAt(V(512, 30, 512), .7f, -.5f, 330);
    shot("link_endless", false);
}
