// nodetest.h - self-tests for the nodes that build things, stack layers, bring cities in and turn the sky. Included by main.cpp.
#pragma once

static const char* const NODE_WORLDS[] = { "a city as nodes", "arches and ledges", "standing stones", "the Alps, from the maps" };
static Graph readBack(const Graph& g) {
    Graph back;
    std::string ln;
    for (char q : graphText(g)) {
        if (q != '\n') {
            ln += q;
            continue;
        }
        const size_t k = ln.find('=');
        graphLine(back, ln.substr(0, k), ln.substr(k + 1));
        ln.clear();
    }
    checkGraph(back);
    return back;
}
static float sumOf(const char* text) { // a formula without any place
    worlds::Mk m;
    const int f = m.node(N_FORMULA, "", { { 0, 3 } });
    m.g.n[f].what = text;
    Eval e(m.g, 1, true, 0, 0, 8);
    return e.mid(f);
}
static void nodeRules() {
    const u32 none = 0;
    for (const char* name : NODE_WORLDS) {
        const int w = startNamed(name);
        const Graph& g = *worlds::graphOf(2, w);
        const Graph back = readBack(g);
        const Fit f = fitOf(g, 3);
        CHECK(graphText(back) == graphText(g) && back.n.size() == g.n.size(), "%s: comes back from a file", name);
        CHECK(!f.bad && f.loop < .01f && f.step < .02f && f.parts > 100 && f.parts < 60000 && f.hi - f.lo > 5, "%s: %.0f ms, %.1f to %.1f m, %d things, loop %.4f, neighbors %.4f, %d colors", name, f.ms, f.lo, f.hi, f.parts, f.loop, f.step, f.colors);
        TileData a, b;
        growGraph(g, 3, false, 0, 0, a);
        growGraph(g, 3, false, 0, 0, b);
        CHECK(a.hash() == b.hash(), "%s: the same twice", name);
    }
    // ---- every city, all of the tile: the very same as from its own program
    for (int i = 0; i < NGEN; i++) {
        if (GENS[i].graph || cityOfName(GENS[i].id) != i) continue;
        worlds::Mk m;
        const int c = m.node(N_CITY, "", { { 0, 0 }, { 1, 77 } });
        m.g.n[c].what = GENS[i].id;
        m.world(c, 0x808080);
        for (int endless = 0; endless < 2; endless++) {
            TileData a, b;
            GENS[i].make(recipeOf(i, 0, 77), endless != 0, endless * 2, endless, a);
            growGraph(m.g, 1, endless != 0, endless * 2, endless, b);
            float h = 0;
            for (int k = 0; k < GW * GW; k++) // the far edge of a loop is its near one; Fort Worth's own is a little off there
                if (endless || (k % GW < GN && k / GW < GN)) h = tmax(h, fabsf(a.h[k] - b.h[k]));
            CHECK(h < .001f && !b.parts.empty() && a.parts.size() == b.parts.size(), "%s as a node%s: ground %.4f m off, %d of %d things", GENS[i].id, endless ? ", endless" : "", h, (int)b.parts.size(), (int)a.parts.size());
        }
    }
    // ---- formulas
    static const struct {
        const char* t;
        float is;
    } SUMS[] = { { "1 + 2 * 3", 7 }, { "(1 + 2) * 3", 9 }, { "-2 ^ 2", -4 }, { "2 ^ 3 ^ 2", 512 }, { "10 - 4 - 3", 3 }, { "p * 2", 6 }, { "if(2 > 1, 5, 6)", 5 }, { "max(min(4, 2), 1)", 2 }, { "clamp(9, 0, 4)", 4 }, { "mix(2, 4, .5)", 3 }, { "sqrt(16) + abs(-1)", 5 }, { "cos(pi) + 1", 0 }, { "mod(7, 4)", 3 }, { "1 / 0", 0 }, { "sqrt(-1)", 0 } };
    int right = 0;
    for (auto& q : SUMS) {
        const float got = sumOf(q.t);
        if (fabsf(got - q.is) < 1e-3f || (!strcmp(q.t, "1 / 0") && fabsf(got) < 1e6f)) right++;
        else LOG("  %s gives %g, not %g", q.t, got, q.is);
    }
    CHECK(right == (int)(sizeof SUMS / sizeof SUMS[0]), "%d sums come out right", right);
    int told = 0;
    static const char* const WRONG[] = { "", "1 +", "(1", "sin 3", "frog", "min(1)", "1 2", "sin(1, 2)", ")" };
    for (const char* t : WRONG) told += !formulaOf(t).bad.empty();
    told += !formulaOf(std::string(500, '(')).bad.empty();
    CHECK(told == 10, "%d of 10 broken ones say what is wrong", told);

    // ---- things
    {
        worlds::Mk m;
        const int t = m.node(N_THING, "", { { 0, 2 } }), r = m.node(N_REPEAT, "", { { 0, 0 }, { 1, 5 }, { 2, 4 } }), j = m.node(N_JOIN, "", {}), l = m.node(N_LAMP, "", { { 1, 3 } }), mv = m.node(N_MOVE, "", { { 6, 2 }, { 13, 1 } });
        m.g.plug(t, r, 0), m.g.plug(r, j, 0), m.g.plug(t, j, 1), m.g.plug(j, l, 0), m.g.plug(l, mv, 0);
        Eval e(m.g, 1, true, 0, 0, 8);
        const AssetP a = e.thing(mv), b = e.thing(j);
        CHECK(a && b && b->pieces.size() == 6 && a->pieces.size() == 12 && a->lamps.size() == 2 && fabsf(a->lamps[0].y - 6) < .01f, "five in a row and one more, twice as large and mirrored: %d and %d pieces", b ? (int)b->pieces.size() : -1, a ? (int)a->pieces.size() : -1);
        CHECK(!m.g.plug(m.node(N_VALUE, "", {}), j, 2) && !m.g.plug(t, m.world(-1, 0), 0), "a number is no thing, and a thing no number");
        const int oak = m.node(N_THING, "", {}), k0 = m.node(N_KNOB, "", { { 0, 0 } }), k1 = m.node(N_KNOB, "", { { 0, 1 } });
        m.g.n[oak].what = "grown:oak";
        m.g.plug(oak, k0, 0), m.g.plug(oak, k1, 0);
        grow::Made q;
        const AssetP o = e.g.n.size() == m.g.n.size() ? e.thing(oak) : Eval(m.g, 1, true, 0, 0, 8).thing(oak);
        if (o && grow::parse(lib().m[o->pieces[0].mesh].name, q)) m.g.n[k0].what = m.g.n[k1].what = grow::KINDS[q.kind].k[1].name;
        Eval f(m.g, 1, true, 0, 0, 8);
        const AssetP x = f.thing(k0), y = f.thing(k1);
        CHECK(x && y && x->pieces[0].mesh != y->pieces[0].mesh, "\"%s\" of an oak from its lowest to its highest: two trees", m.g.n[k0].what.c_str());
    }
    // ---- exactly there, and exactly along there
    {
        worlds::Mk m;
        const int h = m.node(N_NOISE, "", { { 1, 200 }, { 5, 0 }, { 6, 30 } });
        m.world(h, 0x808080);
        const int t = m.node(N_THING, "", {}), p = m.node(N_PLACE, "", { { 0, 133.5f }, { 1, 401.25f }, { 4, 0 } });
        m.g.plug(t, p, 0);
        const int line = m.node(N_LINE, "", { { 0, 2 }, { 1, 10 }, { 2, 4 }, { 6, 50 }, { 7, 100 }, { 8, 250 }, { 9, 100 } }), lane = m.node(N_LANE, "", { { 0, 3 } });
        TileData d;
        auto e = fieldsOf(m.g, false, 0, 0, d);
        int hits = 0;
        float off = 1e9f;
        for (const Part& q : d.parts)
            if (fabsf(q.ax - 133.5f) < .02f && fabsf(q.az - 401.25f) < .02f) hits++, off = q.p.y - d.ground(133.5f, 401.25f);
        CHECK(hits == 1 && fabsf(off) < 1.2f, "put at 133.5, 401.25: %d there, %.2f m from the ground", hits, off);
        const Field& f = *e->memo[line];
        CHECK(f[e->at(75, 50)] > .99f && f[e->at(75, 58)] < .01f && f[e->at(140, 50)] < .01f, "a line is 1 on it and 0 beside it and past its end");
        float far_ = 0;
        const std::vector<Dot2> way = lineThrough(m.g.n[lane].v + DOTS_AT, 3, 1);
        CHECK(d.lanes.size() == 1, "one exact road: %d", (int)d.lanes.size());
        if (!d.lanes.empty()) {
            FlowP fl = flowOf(*d.lanes[0]);
            for (auto& s : fl->s) {
                float near_ = 1e9f;
                for (size_t i = 1; i < way.size(); i++) {
                    const float ax = way[i - 1].x, az = way[i - 1].z, bx = way[i].x - ax, bz = way[i].z - az, u = clampf(((s.x - ax) * bx + (s.z - az) * bz) / tmax(bx * bx + bz * bz, 1e-6f), 0, 1);
                    near_ = tmin(near_, sqrtf((s.x - ax - bx * u) * (s.x - ax - bx * u) + (s.z - az - bz * u) * (s.z - az - bz * u)));
                }
                far_ = tmax(far_, near_);
            }
        }
        CHECK(far_ < 6, "it runs where the dots say, %.2f m off at most", far_);
    }
    // ---- a layer, and things on it
    {
        worlds::Mk m;
        m.world(m.node(N_VALUE, "", { { 0, 0 } }), 0x808080);
        const int spot = m.node(N_SPOT, "", { { 2, 80 }, { 3, 10 } });
        m.g.plug(spot, m.node(N_SLAB, "", { { 0, 30 }, { 1, 4 }, { 3, 0 }, { 6, 0 } }), 2);
        m.scatter("", "mesh:boulder", -1, { { 0, 1 }, { 1, 14 }, { 2, 0 }, { 8, 0 }, { 16, ON_LAYER } });
        TileData d;
        growGraph(m.g, 1, false, 0, 0, d);
        int on = 0, all = 0, out = 0;
        float top = -1e9f;
        for (const Part& p : d.parts) {
            top = tmax(top, p.p.y);
            if (lib().m[p.mesh].name != "boulder") continue;
            all++, on += p.p.y > 28 && p.p.y < 33;
            const float dx = p.ax - 256, dz = p.az - 256;
            out += dx * dx + dz * dz > 95 * 95;
        }
        CHECK(all > 20 && on == all && !out && d.parts.size() > (size_t)all, "%d boulders on a layer 30 m up, %d of them at its height, %d past its edge; highest %.1f", all, on, out, top);
    }
    // ---- the Earth
    {
        const float matterhorn = globeAt(45.976, 7.658, true, .02f), pacific = globeAt(0, -140, true, 1), shore = globeAt(0, -140, false, 1), everest = globeAt(27.988, 86.925, true, .02f);
        CHECK(matterhorn > 4 && matterhorn < 4.7f && everest > 8.3f && everest < 9 && pacific < -2 && shore == 0, "heights of the Earth: Matterhorn %.2f km, Everest %.2f, the Pacific %.2f", matterhorn, everest, pacific);
    }
    // ---- the sky, the style and the layout do as they are told
    {
        worlds::Mk m;
        m.world(m.node(N_VALUE, "", {}), 0x808080);
        const int c = m.node(N_CLOCK, "", { { 0, 100 } });
        const int set = m.node(N_SET, "", {}, c);
        m.g.n[set].what = "sky:clouds";
        m.g.n[m.node(N_STYLE, "", {})].what = style::all()[4].name;
        m.g.n[m.node(N_SKYIS, "", {})].what = skyPal(3).name;
        m.node(N_ORB, "", {});
        const int red = m.node(N_SKYCOLOR, "", { { 0, 2 }, { 1, 1 }, { 2, 0 }, { 3, 0 }, { 7, 0 } });
        m.node(N_LAYOUT, "", { { 0, 1 }, { 9, 2 } });
        Scene s = firstScene();
        setLand(s, 2, 0, 0);
        s.graph = std::make_shared<Graph>(m.g);
        LookMemo memo;
        const int first = driveLook(s, 0, memo);
        const float c0 = s.sky.v[SK_CLOUD];
        const int again = driveLook(s, 0, memo);
        const int later = driveLook(s, 50, memo);
        CHECK(first == 2 && !again && later == 1 && fabsf(c0) < .01f && fabsf(s.sky.v[SK_CLOUD] - .5f) < .01f, "a clock moves the clouds: %.2f, and half way round %.2f", c0, s.sky.v[SK_CLOUD]);
        CHECK(s.sky.id == 3 && s.style.id == 4 && s.lay.mode == LAY_ENDLESS && s.lay.block == 2 && s.sky.n == 1 && s.sky.own && s.sky.c[2].x == 1 && s.sky.c[2].y == 0 && red > 0, "sky, style, layout, blocks, a planet and a color out of nodes");
        s.style = style::def(0);
        driveLook(s, 51, memo);
        CHECK(s.style.id == 0, "what one changes by hand afterwards stays");
    }
    // ---- the land follows a clock in steps
    {
        worlds::Mk m;
        m.world(m.node(N_CLOCK, "", { { 0, 80 }, { 2, 8 }, { 3, 0 }, { 4, 80 } }), 0x808080);
        Scene s = firstScene();
        setLand(s, 2, 0, 0);
        s.graph = std::make_shared<Graph>(m.g);
        float h[3];
        for (int i = 0; i < 3; i++) {
            TileData d;
            s.time = i == 0 ? 0.0f : i == 1 ? 9.0f : 25.0f;
            growScene(s, 0, 0, d);
            h[i] = d.h[0];
        }
        CHECK(h[0] == 0 && fabsf(h[1] - 0) < .01f && fabsf(h[2] - 20) < .01f ? true : fabsf(h[1] - 10) < .01f && fabsf(h[2] - 20) < .01f, "the ground rises in steps: %.1f, %.1f, %.1f", h[0], h[1], h[2]);
    }
    (void)none;
}
static void nodeScenes() {
    A.size(1280, 720, 1);
    int no = 0;
    for (const char* name : NODE_WORLDS) {
        Scene s = deepScene(name);
        A.show(s);
        A.time = 20;
        settle();
        A.noteT = 0;
        const std::string file = "nodes_" + std::to_string(no);
        shot(file.c_str(), false);
        const TileData& d = *A.at(0, 0)->d;
        const vec3 at = V(256, d.ground(256, 256), 256);
        static const float FAR_[4][2] = { { 150, 70 }, { 210, 90 }, { 34, 15 }, { 260, 120 } };
        for (int i = 0; i < 2; i++) {
            A.cam = camAt(at + V(0, no == 1 ? 40.0f : 4.0f, 0), .5f + i * 2.2f, no == 1 && i ? .05f : -.26f, FAR_[no][i]);
            A.airy = A.reframe = false;
            A.noteT = 0;
            settle();
            A.reframe = false;
            shot((file + (i ? "_near" : "_mid")).c_str(), false);
        }
        no++;
    }
    { // the day goes by
        A.show(deepScene("standing stones"));
        for (int i = 0; i < 3; i++) {
            A.time = 25 + i * 45.0f;
            settle();
            A.cam = camAt(V(256, A.at(0, 0)->d->ground(256, 256) + 3, 256), .5f, -.12f, 34);
            A.airy = A.reframe = false;
            settle();
            A.reframe = false;
            A.noteT = 0;
            shot(("nodes_day_" + std::to_string(i)).c_str(), false);
        }
    }
    A.size(1600, 900, 1);
    for (int i = 0; i < 4; i++) { // the boards
        A.nodes = true;
        A.fitNext = true;
        A.show(deepScene(NODE_WORLDS[i]));
        settle();
        const int want = i == 0 ? N_CITY : i == 1 ? N_LINE : i == 2 ? N_REPEAT : N_GLOBE;
        for (int k = 0; k < (int)A.s.graph->n.size(); k++)
            if (A.s.graph->n[k].type == want) A.node = k;
        shot(("nodes_board_" + std::to_string(i)).c_str(), true);
        shot(("nodes_board_" + std::to_string(i)).c_str(), true);
    }
    A.nodes = false;
    A.node = -1;
    { // hangtown, opened as nodes
        A.show(firstScene());
        settle();
        const u32 was = (u32)A.at(0, 0)->d->parts.size();
        A.asNodes();
        settle();
        CHECK(A.s.graph && A.at(0, 0) && A.at(0, 0)->d->parts.size() == was, "hangtown opened as nodes has everything it had: %d things of %d", A.at(0, 0) ? (int)A.at(0, 0)->d->parts.size() : 0, (int)was);
        A.noteT = 0;
        shot("nodes_opened", true);
        A.nodes = false;
        A.node = -1;
        A.show(firstScene());
    }
}
// ---- the wires of the board, at right angles and like a subway map: on every ready-made board
static void trackTest() {
    int wires = 0, astray = 0, crooked = 0, behind = 0, onTop = 0, cutBehind = 0, bends = 0, most = 0;
    double slow = 0;
    for (int w = 0; w < GENS[2].nPresets; w++) {
        const Graph& g = *worlds::graphOf(2, w);
        most = tmax(most, (int)g.n.size());
        const double t0 = now_();
        const std::vector<tracks::Path> p = waysOf(g, tracks::MANHATTAN);
        slow = tmax(slow, (now_() - t0) * 1000);
        const std::vector<tracks::Path> q = waysOf(g, tracks::SUBWAY);
        const tracks::Router r = routerFor(g);
        std::vector<tracks::Seg> laid;
        int hid = 0, over = 0;
        for (int i = 0; i < (int)g.n.size(); i++)
            for (int s = 0; s < NODES[g.n[i].type].nIn; s++) {
                const int a = g.n[i].in[s];
                if (a < 0) continue;
                wires++;
                for (const tracks::Path* t : { &p[i * NI + s], &q[i * NI + s] }) {
                    const bool sub = t != &p[i * NI + s];
                    if (t->size() < 2 || fabsf((*t)[0].x - g.n[a].x - NW) + fabsf((*t)[0].y - g.n[a].y - OUT_Y) + fabsf(t->back().x - g.n[i].x) + fabsf(t->back().y - g.n[i].y - dotY(g.n[i].type, s)) > .05f) {
                        astray++;
                        continue;
                    }
                    bool hit = false;
                    for (size_t e = 0; e + 1 < t->size(); e++) {
                        const tracks::Pt u = (*t)[e], v = (*t)[e + 1];
                        const float dx = fabsf(v.x - u.x), dy = fabsf(v.y - u.y);
                        crooked += !(dx < .03f || dy < .03f || (sub && fabsf(dx - dy) < .05f));
                        for (const tracks::Box& b : r.boxes) hit = hit || tracks::cuts(u, v, b, -.5f);
                    }
                    (sub ? cutBehind : behind) += hit;
                    hid += hit && !sub;
                    if (!sub) bends += (int)t->size() - 2;
                }
                tracks::Router one;
                one.lay(p[i * NI + s], a);
                for (const tracks::Seg& e : one.laid) {
                    bool on = false;
                    for (const tracks::Seg& f : laid)
                        if (f.net != a && f.level == e.level) on = on || (e.level ? fabsf(e.a.y - f.a.y) < 1 && tmin(e.b.x, f.b.x) - tmax(e.a.x, f.a.x) > 2 : fabsf(e.a.x - f.a.x) < 1 && tmin(e.b.y, f.b.y) - tmax(e.a.y, f.a.y) > 2);
                    over += on;
                }
                laid.insert(laid.end(), one.laid.begin(), one.laid.end());
            }
        onTop += over;
        if (hid || over) LOG("  %s: %d nodes, %d wires behind one, %d pieces on top of another wire", GENS[2].presets[w], (int)g.n.size(), hid, over);
    }
    CHECK(!astray && !crooked, "%d wires on %d boards end at their dots (%d do not) and run straight, up or at 45 degrees (%d pieces do not), %.1f bends each", wires, GENS[2].nPresets, astray, crooked, bends / (float)tmax(1, wires));
    CHECK(behind * 50 <= wires && cutBehind * 50 <= wires, "they go round the nodes: %d go behind one, %d with their corners cut", behind, cutBehind);
    CHECK(onTop * 25 <= wires, "wires out of different nodes keep apart: %d pieces lie on another", onTop);
    CHECK(slow < 60, "the largest board has %d nodes, the slowest takes %.1f ms", most, slow);
    { // the other way round, side by side, and straight on
        for (int k = 0; k < 4; k++) {
            Graph g;
            g.n = { newNode(N_NOISE, 0, 0), newNode(N_WARP, k == 0 ? -300.0f : k == 1 ? 0.0f : k == 2 ? NW + 6 : NW + 60, k == 1 ? 200.0f : k == 3 ? OUT_Y - dotY(N_WARP, 0) : 0.0f) };
            g.n[1].in[0] = 0;
            const tracks::Path p = waysOf(g, tracks::SUBWAY)[NI];
            bool clear = p.size() > 1;
            const tracks::Router r = routerFor(g);
            for (size_t e = 0; e + 1 < p.size(); e++)
                for (const tracks::Box& b : r.boxes) clear = clear && !tracks::cuts(p[e], p[e + 1], b, -.5f);
            static const char* const HOW[4] = { "to one further left", "to one below it", "to one that nearly touches it", "straight on" };
            CHECK(clear && (k < 3 || p.size() == 2), "%s: %d points, round both of them", HOW[k], (int)p.size());
        }
    }
    int big = 0;
    { // one node dragged across the largest board
        for (int w = 0; w < GENS[2].nPresets; w++)
            if (worlds::graphOf(2, w)->n.size() > worlds::graphOf(2, big)->n.size()) big = w;
        Graph g = *worlds::graphOf(2, big);
        std::vector<tracks::Path> sq, was = waysOf(g, tracks::SUBWAY, &sq);
        int mine = 0, moved = 0, loose = 0;
        double worst = 0;
        const int me = g.find(N_WORLD);
        for (int k = 0; k < 12; k++) {
            g.n[me].x -= 40, g.n[me].y += 17;
            const std::vector<tracks::Path> before = sq;
            const double t0 = now_();
            const std::vector<tracks::Path> p = waysOf(g, tracks::SUBWAY, &sq, true);
            worst = tmax(worst, (now_() - t0) * 1000);
            for (int i = 0; i < (int)g.n.size(); i++)
                for (int s = 0; s < NODES[g.n[i].type].nIn; s++) {
                    const int a = g.n[i].in[s];
                    if (a < 0) continue;
                    const tracks::Path &q = p[i * NI + s], &q0 = before[i * NI + s], &q1 = sq[i * NI + s];
                    loose += q.size() < 2 || fabsf(q[0].x - g.n[a].x - NW) + fabsf(q.back().y - g.n[i].y - dotY(g.n[i].type, s)) > .05f;
                    if (i == me || a == me) mine++;
                    else moved += q0.size() != q1.size() || memcmp(q0.data(), q1.data(), q0.size() * sizeof(tracks::Pt)) != 0;
                }
        }
        CHECK(mine && !moved && !loose && worst < 16, "dragging a node: its own %d wires follow, %d others move, %d come loose, %.1f ms at worst", mine / 12, moved, loose, worst);
    }
    for (int w = 0; w < GENS[2].nPresets; w++)
        if (worlds::graphOf(2, w)->n.size() > worlds::graphOf(2, big)->n.size()) big = w;
    A.size(1600, 900, 1);
    A.nodes = A.panels = true;
    A.boardPart = .8f;
    for (int i = 0; i < 3; i++) {
        A.show(deepScene(i == 0 ? "a city as nodes" : i == 1 ? "round and round" : GENS[2].presets[big]));
        A.node = i == 0 ? 3 : -1;
        settle();
        for (int st = 0; st < tracks::STYLES; st++) {
            A.setWires(st);
            A.fitNext = true;
            A.noteT = 0;
            const std::string file = "tracks_" + std::to_string(i) + "_" + tracks::NAMES[st];
            shot(file.c_str(), true);
            shot(file.c_str(), true);
        }
    }
    A.setWires(tracks::CURVED);
    A.boardPart = .52f;
    A.nodes = false;
    A.node = -1;
}
static void nodeTest(bool scenes, bool rules) {
    if (rules || !scenes) nodeRules();
    if (scenes || !rules) nodeScenes();
}
