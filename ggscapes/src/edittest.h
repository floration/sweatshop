// edittest.h - self-tests for the node worlds and the editor. Included by main.cpp, after its own.
#pragma once

template <class F> static void inParallel(int n, F f1) {
    std::atomic<int> next(0);
    std::vector<std::thread> th;
    for (int t = 0; t < 8; t++)
        th.emplace_back([&] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
            for (int i; (i = next++) < n;) f1(i);
        });
    for (auto& t : th) t.join();
}
struct Fit { // how well a graph closes in a loop and meets its neighbors
    float loop = 0, step = 0, lo = 0, hi = 0, wet = 0;
    int colors = 0, parts = 0, bad = 0, twins = 0;
    double ms = 0;
};
static Fit fitOf(const Graph& g, u32 seed) {
    Fit r;
    TileData a, b, c;
    double t0 = now_();
    growGraph(g, seed, false, 0, 0, a);
    r.ms = (now_() - t0) * 1000;
    r.lo = a.lo;
    r.hi = a.hi;
    r.parts = (int)a.parts.size();
    int wet = 0;
    for (float h : a.h) wet += h < a.water, r.bad += !(fabsf(h) < 1e6f);
    r.wet = wet * 100.0f / a.h.size();
    for (const Part& p : a.parts) r.bad += !(fabsf(p.p.y) < 1e6f) || !(p.bound < 1e4f) || !(fabsf(p.yaw) < 100);
    for (int i = 0; i < GW; i++) r.loop = tmax(r.loop, tmax(fabsf(a.h[i * GW] - a.h[i * GW + GN]), fabsf(a.h[i] - a.h[GN * GW + i])));
    growGraph(g, seed, true, 5, -3, a);
    growGraph(g, seed, true, 6, -3, b);
    growGraph(g, seed, true, 5, -2, c);
    for (int i = 0; i < GW; i++) {
        const GroundV &p = a.gpu[i * GW + GN], &q = b.gpu[i * GW], &s = a.gpu[GN * GW + i], &t = c.gpu[i];
        r.step = tmax(r.step, tmax(fabsf(p.h - q.h), fabsf(s.h - t.h)));
        r.colors += (p.color != q.color) + (s.color != t.color);
    }
    r.twins = a.hash() == b.hash();
    return r;
}
static void nodeChecks() {
    std::vector<Graph> gs(N_COUNT);
    std::vector<Fit> fs(N_COUNT);
    for (int t = 0; t < N_COUNT; t++) { // each kind of node behind a noise in meters
        worlds::Mk m;
        int a = m.node(N_NOISE, "", { { 1, 120 }, { 5, 0 }, { 6, 40 } }), b = m.node(N_CELLS, "", { { 1, 50 } });
        bool out = NODES[t].fam == F_OUT, zero = t == N_WARP || t == N_BLEND || t == N_MATH || t == N_SPREAD || t == N_CURVE || t == N_CHANGE || t == N_NEAR;
        int q = t == N_WORLD ? a : NODES[t].nIn > 1 ? m.node(t, "", {}, out ? b : a, b, b) : NODES[t].nIn ? m.node(t, "", {}, out ? b : zero ? b : a) : m.node(t, "", {});
        if (t == N_LEVELS || t == N_BAND) m.g.n[q].v[0] = 12, m.g.n[q].v[1] = 22;
        if (t == N_CITY || t == N_SLAB) for (int& i : m.g.n[q].in) i = -1; // all of the tile
        int thing = -1;
        for (int k = 0; k < NODES[t].nIn; k++) // some want a thing there, no number
            if (t != N_WORLD && wantsThing(t, k)) m.g.n[q].in[k] = thing < 0 ? thing = m.node(N_THING, "", {}) : thing;
        if (NODES[t].fam == F_THING) { // and a thing is no height: it stands somewhere
            const int p = m.node(N_PLACE, "", {});
            m.g.n[p].in[0] = q;
            out = true;
        }
        if (NODES[t].fam == F_LOOK) out = true;
        m.world(out ? a : q, 0x808080);
        gs[t] = m.g;
    }
    inParallel(N_COUNT, [&](int t) { fs[t] = fitOf(gs[t], 3); });
    int bad = 0;
    for (int t = 0; t < N_COUNT; t++) {
        const Fit& f = fs[t];
        bool ramp = t == N_RAMP;
        bool ok = !f.bad && f.step < .01f && f.loop < .001f && (f.hi - f.lo > .01f || t == N_VALUE || t == N_SKY || t == N_CLOCK);
        if (!ok) bad++;
        LOG("  %s %-16s %.0f ms, %.2f to %.2f, loop %.5f, step %.5f, %d colors differ%s", ok ? "ok  " : "BAD ", NODES[t].name, f.ms, f.lo, f.hi, f.loop, f.step, f.colors, ramp ? "" : "");
    }
    CHECK(!bad, "all %d nodes close in a loop and meet their neighbors, %d do not", (int)N_COUNT, bad);
    Graph g;
    for (int i = 0; i < 4; i++) g.n.push_back(newNode(N_MATH));
    bool ok = g.plug(0, 1, 0) && g.plug(1, 2, 0) && !g.plug(2, 0, 1) && !g.plug(1, 1, 0) && g.plug(0, 3, 1);
    g.erase(1);
    CHECK(ok && g.n.size() == 3 && g.n[1].in[0] == 0 && g.n[2].in[1] == 0, "no wire can run in a circle, and taking a node out joins its ends");
}
static void worldChecks() {
    struct One {
        int g, p;
        Fit f;
    };
    std::vector<One> all;
    for (int g = 2; g < NGEN; g++)
        for (int p = 0; p < GENS[g].nPresets && GENS[g].graph; p++) {
            One o = { g, p, Fit() };
            worlds::graphOf(g, p);
            all.push_back(o);
        }
    double t0 = now_();
    inParallel((int)all.size(), [&](int i) { all[i].f = fitOf(*worlds::graphOf(all[i].g, all[i].p), 0); });
    float loop = 0, step = 0;
    int bad = 0, colors = 0, twins = 0;
    for (const One& o : all) {
        LOG("  %-14s %-18s ground %7.1f to %6.1f  %3.0f%% under water  %5d things  %5.0f ms  loop %.4f step %.4f colors %d%s", GENS[o.g].name, GENS[o.g].presets[o.p], o.f.lo, o.f.hi, o.f.wet, o.f.parts, o.f.ms, o.f.loop, o.f.step, o.f.colors, o.f.twins ? "  TWINS" : "");
        loop = tmax(loop, o.f.loop);
        step = tmax(step, o.f.step);
        bad += o.f.bad;
        colors += o.f.colors;
        twins += o.f.twins && o.p + o.g * 100 != 200;
    }
    CHECK(!bad && loop < .01f && step < .02f, "%d worlds: loops close within %.4f m, neighbors meet within %.4f m, %d broken numbers (%.0f s)", (int)all.size(), loop, step, bad, now_() - t0);
    LOG("  %d corners differ in color over a border, %d worlds have twin tiles", colors, twins);
}
static u32 paintOf(const TileData& d) {
    u32 k = 7;
    for (const GroundV& v : d.gpu) k = k * 31 + v.color;
    return k;
}
static void editChecks() {
    // hills pushed up right on a border, from both sides
    auto e = std::make_shared<Edits>();
    for (int x = 0; x < 2; x++) {
        auto t = std::make_shared<TileEdit>();
        t->dh.assign(GN * GN, 0);
        t->paint.assign(GN * GN, 0);
        for (int j = 60; j < 120; j++)
            for (int i = 0; i < 30; i++) {
                t->dh[j * GN + (x ? i : GN - 30 + i)] = 3 + i * .1f;
                t->paint[j * GN + (x ? i : GN - 30 + i)] = 0xC02040F0;
            }
        e->t[std::make_pair(x, 0)] = t;
    }
    GraphP g = worlds::graphOf(2, 1);
    TileData a, b;
    growGraph(*g, 0, true, 0, 0, a);
    growGraph(*g, 0, true, 1, 0, b);
    size_t parts = a.parts.size();
    applyEdits(*e, true, 0, 0, a);
    applyEdits(*e, true, 1, 0, b);
    float gap = 0;
    int cd = 0, nd = 0;
    for (int i = 0; i < GW; i++) {
        const GroundV &p = a.gpu[i * GW + GN], &q = b.gpu[i * GW];
        gap = tmax(gap, fabsf(p.h - q.h));
        cd += p.color != q.color;
        nd += p.normal != q.normal;
    }
    CHECK(gap < .001f && !cd && nd < 6 && a.parts.size() == parts, "a hill made by hand over a border has no crack: %.5f m, %d colors, %d normals differ", gap, cd, nd);
    // everything at once into a file and back
    Scene s = firstScene(), q;
    setLand(s, 2, 2, 0);
    s.edits = e;
    auto gr = std::make_shared<Graph>(*s.graph);
    auto mineA = std::make_shared<Asset>(assetFromObject(0, 7, hangtown::object(0).def));
    mineA->name = "my own house";
    mineA->pieces[0].roll = 12;
    gr->own.push_back(mineA);
    Node sc = newNode(N_SCATTER, 5, 6);
    sc.what = "asset:my own house";
    sc.label = "my houses";
    sc.v[1] = 90;
    gr->n.push_back(sc);
    s.graph = gr;
    auto te = std::make_shared<TileEdit>(*e->at(0, 0));
    Placed pl = { mineA, 200, .5f, 210, 1.1f, 1.7f, V(.5f, .6f, .7f) };
    te->put.push_back(pl);
    TileData raw;
    growScene(s, 0, 0, raw);
    Gone gn = { raw.parts[10].ax, raw.parts[10].az };
    te->gone.push_back(gn);
    e->t[std::make_pair(0, 0)] = te;
    s.sky = skyDefault(12);
    s.sky.own = 1;
    s.sky.c[3] = V(.1f, .2f, .3f);
    std::string path = g_dir + "test_results\\world.scape", nm;
    TileData bake, r1, r2;
    bool ok = saveScape(path, "a world", s, 0) && loadScape(path, nm, q, bake);
    CHECK(ok && q.graph && q.edits, "a world with nodes, edits and an object of your own can be saved and read");
    if (ok && q.graph && q.edits) {
        auto w1 = std::make_shared<TileData>(), w2 = std::make_shared<TileData>();
        growScene(s, 0, 0, *w1);
        growScene(q, 0, 0, *w2);
        u32 h1 = w1->hash(), h2 = w2->hash();
        w1 = withEdits(s, w1, 0, 0);
        w2 = withEdits(q, w2, 0, 0);
        CHECK(h1 == h2 && w1->hash() == w2->hash() && w1->hash() != h1 && paintOf(*w1) == paintOf(*w2) && w1->parts.size() != raw.parts.size(), "and grows to the very same place: %d things", (int)w1->parts.size());
        CHECK(q.sky.own && q.sky.c[3].y == .2f && q.graph->own.size() == 1 && q.graph->n.back().label == "my houses", "with its sky colors, names and objects");
    }
    s.lay.mode = LAY_PIECE;
    ok = saveScape(path, "a piece", s, &raw) && loadScape(path, nm, q, bake);
    int off = 0;
    Cut cut = cutOf(s.lay);
    for (int z = 0; z < GW; z++)
        for (int x = 0; x < GW; x++) off += cut.has(x * GCELL, z * GCELL, 0) && memcmp(&raw.gpu[z * GW + x], &bake.gpu[z * GW + x], sizeof(GroundV));
    CHECK(ok && q.baked && !off && bake.water == raw.water && q.edits, "as a set piece too, stone for stone, with its water: %d off", off);
    auto bakeP = std::make_shared<TileData>(bake);
    CHECK(withEdits(q, bakeP, 0, 0)->hash() != bake.hash(), "and what was done by hand still lies on top");
    // objects taken apart look the same
    int wrong = 0;
    for (int o = 0; o < hangtown::O_COUNT; o++)
        for (int h = 0; h < 2; h++) {
            TileData x, y;
            hangtown::makeObject(o, 7, hangtown::object(o).def, false, x);
            Asset as = assetFromObject(o, 7, hangtown::object(o).def);
            std::string t = assetText(as), ln;
            Asset back;
            for (char c : t) {
                if (c != '\n') {
                    ln += c;
                    continue;
                }
                size_t k = ln.find('=');
                if (ln.compare(0, 6, "asset=")) assetLine(back, ln.substr(0, k), ln.substr(k + 1));
                ln.clear();
            }
            makeAsset(back, h != 0, y);
            vec3 l0, h0, l1, h1;
            objectBox(x, l0, h0);
            objectBox(y, l1, h1);
            if (h) l1 = V(l1.x, 64 - h1.y, 512 - h1.z), h1 = V(h1.x, 64 - l1.y, h1.z); // only the sides are compared for the hanging one
            bool same = h ? fabsf(l1.x - l0.x) < .02f : len(l1 - l0) < .02f && len(h1 - h0) < .02f;
            if (x.parts.size() != y.parts.size() || !same) wrong++, LOG("  taken apart, not the same: %s %d", hangtown::object(o).name, h);
        }
    CHECK(!wrong, "%d objects taken apart into pieces look the same", hangtown::O_COUNT);
}

// ---- the editor, by hand but without a window
static Input g_ti;
static void turn(bool draw = true) { // one frame, the way the window does it
    A.keys(g_ti);
    A.ui.begin(g_ti);
    A.draw();
    A.useTool(g_ti, !A.ui.captured, 1 / 60.0f);
    A.target();
    A.build(A.vpW / (float)A.vpH, A.r.view.h);
    A.commit();
    (void)draw;
    g_ti.pressed = g_ti.released = g_ti.rpressed = g_ti.dbl = false;
    g_ti.wheel = 0;
    g_ti.keys.clear();
    g_ti.chars.clear();
}
static void rest(float x, float y) {
    g_ti.x = x;
    g_ti.y = y;
    for (int i = 0; i < 3000; i++) {
        turn();
        if (A.settled() && i > 8) break;
        Sleep(5);
    }
}
static void press(float x, float y) {
    g_ti.x = x;
    g_ti.y = y;
    g_ti.down = g_ti.pressed = true;
    turn();
}
static void dragTo(float x, float y, int n) {
    float x0 = g_ti.x, y0 = g_ti.y;
    for (int i = 1; i <= n; i++) {
        g_ti.x = lerpf(x0, x, i / (float)n);
        g_ti.y = lerpf(y0, y, i / (float)n);
        turn();
    }
}
static void letGo() {
    g_ti.down = false;
    g_ti.released = true;
    turn();
    turn();
}
static void click(float x, float y) {
    press(x, y);
    letGo();
}
static void hitKey(int k, bool ctrl = false) {
    g_ti.keys.push_back(k);
    g_ti.ctrl = ctrl;
    turn();
    g_ti.ctrl = false;
}
static void picture(const char* name) { // with whatever is open and under the mouse
    A.r.sizeWindow(A.W, A.H);
    rest(g_ti.x, g_ti.y);
    const u8* p = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, A.look == LOOK_PIXELS);
    std::vector<u8> rgb((size_t)A.W * A.H * 3);
    for (size_t i = 0; i < (size_t)A.W * A.H; i++)
        for (int c = 0; c < 3; c++) rgb[i * 3 + c] = p[i * 4 + c];
    savePng(g_dir + "test_results\\" + name + ".png", A.W, A.H, 3, 8, rgb.data(), A.W * 3);
    LOG("shot %s", name);
}
static u32 growthOf(int) { return paintOf(*A.at(0, 0)->raw) ^ (u32)A.at(0, 0)->raw->hash(); }
static void boardChecks() { // what the hands do on the board of nodes
    Scene s = firstScene();
    setLand(s, 2, 2, 0);
    s.sky = skyDefault(0);
    A.show(s);
    A.dropAll();
    A.nodes = A.fitNext = true;
    rest(-50, -50);
    auto NX = [](float x) { return A.boardPX + (x - A.boardX) * A.boardZ * A.k; };
    auto NY = [](float y) { return A.boardPY + (y - A.boardY) * A.boardZ * A.k; };
    auto N = [](int i) -> const Node& { return A.s.graph->n[i]; };
    auto size = [] { return (int)A.s.graph->n.size(); };
    auto type = [](const char* t) {
        for (; *t; t++) {
            g_ti.chars.push_back(*t);
            turn();
        }
    };
    auto rclick = [](float x, float y) {
        g_ti.x = x, g_ti.y = y;
        g_ti.rpressed = true;
        turn();
        turn();
    };
    auto look = [](int i) { return growthOf(i); };
    const u32 plain = look(0);
    const int er = A.s.graph->find(N_EROSION), from = N(er).in[0], n0 = size();
    // Tab, a few letters, Enter
    g_ti.x = A.vpX + 20.0f, g_ti.y = A.vpY + A.vpH + 60.0f;
    hitKey(VK_TAB);
    type("terr");
    picture("board_search");
    hitKey(VK_RETURN);
    const int me = size() - 1;
    CHECK(size() == n0 + 1 && N(me).type == N_TERRACE && A.node == me && !A.pop.on, "typed four letters into the menu, got %s", NODES[N(me).type].name);
    // let go on a wire, it goes in between
    A.fitBoard();
    turn();
    g_ti.ctrl = true;
    press(NX(N(me).x + 60), NY(N(me).y + 8));
    float mx = (N(from).x + NW + N(er).x) * .5f - NW * .5f + 60, my = (N(from).y + 54 + N(er).y + 33) * .5f - NH * .5f + 8;
    dragTo(NX(mx), NY(my), 12);
    picture("board_onwire");
    letGo();
    g_ti.ctrl = false;
    CHECK(N(er).in[0] == me && N(me).in[0] == from, "a node let go on a wire goes in between (%d, %d, wanted %d, %d)", N(er).in[0], N(me).in[0], me, from);
    CHECK(N(me).x >= N(from).x + NW && N(er).x >= N(me).x + NW, "and the others make room for it");
    picture("board_between");
    hitKey(VK_DELETE);
    CHECK(size() == n0 && N(er).in[0] == from, "and out again");
    A.fitBoard();
    turn();
    // the right button pulls a wire out, and the menus
    rclick(NX(N(er).x), NY(N(er).y + 33));
    const bool out = N(er).in[0] < 0;
    hitKey('Z', true);
    CHECK(out && N(er).in[0] == from, "the right button pulls a wire out, undo puts it back");
    rclick(NX(N(er).x + 60), NY(N(er).y + 8));
    const bool menu = A.pop.on;
    picture("board_nodemenu");
    hitKey(VK_DOWN);
    hitKey(VK_DOWN);
    hitKey(VK_RETURN);
    const bool off = N(er).off;
    hitKey('M');
    CHECK(menu && off && !N(er).off, "a node is switched off from its menu, and on with a key");
    // a click on an empty dot asks what goes there
    int to = -1, slot = 1;
    for (int i = 0; i < size() && to < 0; i++)
        if (N(i).type == N_SCATTER && N(i).in[1] < 0) to = i;
    if (to >= 0) {
        click(NX(N(to).x), NY(N(to).y + 27 + 14 * slot));
        const bool asked = A.pop.on;
        type("noise");
        picture("board_fits");
        hitKey(VK_RETURN);
        CHECK(asked && size() == n0 + 1 && N(to).in[slot] == n0 && N(n0).type == N_NOISE, "a click on an empty dot lists what fits, and plugs it in");
        hitKey('Z', true);
        // and a wire pulled out of it backward
        press(NX(N(to).x), NY(N(to).y + 27 + 14 * slot));
        dragTo(NX(N(from).x + NW) + 6, NY(N(from).y + 54) + 6, 10);
        picture("board_wire");
        letGo();
        CHECK(N(to).in[slot] == from, "a wire can be drawn from the end to the start");
        hitKey('Z', true);
    }
    // several at once
    A.fitBoard();
    turn();
    g_ti.shift = true;
    press(A.vpX + 3.0f, A.vpY + A.vpH + A.boardH - 3);
    dragTo(A.vpX + A.vpW - 3.0f, A.vpY + A.vpH + 34.0f, 12);
    g_ti.shift = false;
    letGo();
    const bool all = (int)A.group.size() == n0;
    picture("board_several");
    A.fitBoard();
    turn();
    const Graph was = *A.s.graph;
    press(NX(N(er).x + 60), NY(N(er).y + 8));
    dragTo(g_ti.x + 50, g_ti.y + 30, 8);
    letGo();
    bool along = true;
    for (int i = 0; i < n0; i++) along = along && fabsf(N(i).x - was.n[i].x - (N(er).x - was.n[er].x)) < .1f && fabsf(N(i).y - was.n[i].y - (N(er).y - was.n[er].y)) < .1f;
    CHECK(all && along && N(er).x > was.n[er].x + 20 && (int)A.group.size() == n0, "a frame takes all %d nodes, and they move together", n0);
    hitKey('D', true);
    bool inner = size() == 2 * n0 - 1;
    for (int i = n0; i < size(); i++)
        for (int a : N(i).in) inner = inner && (a < 0 || a >= n0 || N(a).type == N_WORLD);
    CHECK(inner, "copied, they keep the wires among themselves (%d nodes)", size());
    hitKey(VK_DELETE);
    CHECK(size() == n0, "and all of the copies go at once");
    // what a node gives, on the land
    A.choose(er, false);
    hitKey('L');
    rest(-50, -50);
    const u32 lit = look(0);
    picture("board_shine");
    const bool on = A.lit == er;
    hitKey('L');
    rest(-50, -50);
    CHECK(on && lit != plain && A.lit < 0 && look(0) == plain, "a node is shown on the land, and the land is itself again afterward");
    // resting on one, and a taller board
    A.fitBoard();
    A.choose(-1, false);
    rest(NX(N(er).x + 60), NY(N(er).y + 50));
    Sleep(600);
    picture("board_tip");
    const float part = A.boardPart;
    press(A.vpX + 300.0f, A.vpY + A.vpH + 1.0f);
    dragTo(A.vpX + 300.0f, A.vpY + A.vpH - 100.0f, 5);
    letGo();
    CHECK(A.boardPart > part + .06f, "its upper edge can be pulled, %.2f to %.2f", part, A.boardPart);
    A.boardPart = part;
    A.nodes = false;
    A.node = -1;
    g_ti.x = g_ti.y = -50;
}
static void editorTest() {
    memset((void*)&g_ti, 0, offsetof(Input, chars));
    A.panels = true;
    A.nodes = false;
    A.size(1600, 900, 1);
    A.hist.clear();
    Scene s = firstScene();
    setLand(s, 2, 1, 0);
    s.sky = skyDefault(10);
    A.show(s);
    A.reframe = true;
    rest(-50, -50);
    float mx = A.vpX + A.vpW * .5f, my = A.vpY + A.vpH * .6f;
    auto hash = [] { return A.at(0, 0)->d->hash() ^ paintOf(*A.at(0, 0)->d); };
    u32 h0 = hash();
    size_t steps = A.hist.size();
    A.tool = T_RAISE;
    A.brushR = 40;
    A.brushPow = .8f;
    vec3 hit;
    bool on = A.pickGround(mx, my, hit);
    float y0 = 0, y1 = 0;
    A.groundAt(hit.x, hit.z, y0);
    press(mx, my);
    for (int i = 0; i < 40; i++) turn();
    letGo();
    rest(mx, my);
    A.groundAt(hit.x, hit.z, y1);
    CHECK(on && y1 > y0 + 5 && A.hist.size() == steps + 1, "the brush raises the ground from %.1f to %.1f m, as one step", y0, y1);
    A.tool = T_PAINT;
    press(mx + 60, my);
    dragTo(mx + 200, my + 30, 30);
    letGo();
    picture("edit_brush");
    u32 h1 = hash();
    hitKey('Z', true);
    hitKey('Z', true);
    rest(mx, my);
    u32 h2 = hash();
    hitKey('Y', true);
    hitKey('Y', true);
    rest(mx, my);
    CHECK(h2 == h0 && hash() == h1 && h1 != h0, "undo brings back exactly what was there, redo what came after");
    // put a house down, move it, take it away
    A.tool = T_PLACE;
    A.item = "object:house";
    A.placeSpin = false;
    A.placeSize = 2;
    click(mx - 220, my + 40);
    rest(mx - 220, my + 40);
    int put = A.s.edits->at(0, 0) ? (int)A.s.edits->at(0, 0)->put.size() : 0;
    A.tool = T_PICK;
    vec3 g;
    A.pickGround(mx - 220, my + 40, g);
    float px, py;
    A.onScreen(g + V(0, 6, 0), px, py);
    click(px, py);
    bool chose = A.chosen() != 0;
    Placed was = chose ? *A.chosen() : Placed();
    press(px, py);
    dragTo(px + 150, py + 40, 12);
    letGo();
    rest(px + 150, py + 40);
    bool moved = A.chosen() && fabsf(A.chosen()->x - was.x) + fabsf(A.chosen()->z - was.z) > 5;
    CHECK(put == 1 && chose && moved, "a house is put down (%d), picked (%d) and moved (%d)", put, chose, moved);
    picture("edit_pick");
    hitKey(VK_DELETE);
    rest(mx, my);
    CHECK(A.s.edits->at(0, 0)->put.empty(), "and taken away");
    // a natural tree
    bool tree = false;
    const TileData& d = *A.at(0, 0)->d;
    size_t n0 = d.parts.size();
    float wx = 0, wz = 0;
    for (const Part& p : d.parts) {
        vec3 c = p.p + V(0, p.bound * .5f, 0);
        float sx, sy;
        if (p.bound < 3 || len(c - A.cam.p) > 160 || !A.onScreen(c, sx, sy) || sx < A.vpX + 200 || sx > A.vpX + A.vpW - 60 || sy < A.vpY + 60 || sy > A.vpY + A.vpH - 60) continue;
        click(sx, sy);
        if (A.sel.on && A.sel.put < 0) {
            tree = true;
            wx = A.sel.x;
            wz = A.sel.z;
            press(sx, sy);
            dragTo(sx + 90, sy + 30, 8);
            letGo();
            break;
        }
    }
    rest(mx, my);
    const TileEdit* te = A.s.edits->at(0, 0);
    CHECK(tree && te && te->gone.size() == 1 && te->put.size() == 1 && A.at(0, 0)->d->parts.size() == n0 && fabsf(te->put[0].x - wx) + fabsf(te->put[0].z - wz) > 2, "a tree that grew there can be dragged somewhere else");
    A.tool = T_CLEAR;
    A.brushR = 50;
    press(mx, my);
    dragTo(mx + 100, my, 20);
    letGo();
    rest(mx, my);
    size_t n1 = A.at(0, 0)->d->parts.size();
    A.tool = T_RESTORE;
    A.brushPow = 1;
    press(mx, my);
    dragTo(mx + 100, my, 60);
    letGo();
    rest(mx, my);
    CHECK(n1 < n0 && A.at(0, 0)->d->parts.size() > n1, "Clear takes things away (%d of %d), Restore brings them back (%d)", (int)(n0 - n1), (int)n0, (int)A.at(0, 0)->d->parts.size());
    // endless: a hill over a corner where four tiles meet
    s.lay.mode = LAY_ENDLESS;
    A.show(s);
    A.dropAll();
    rest(-50, -50);
    A.reframe = false;
    A.cam = camAt(V(512, 20, 512), .55f, -.6f, 160);
    A.tool = T_RAISE;
    A.brushR = 60;
    rest(-50, -50);
    mx = A.vpX + A.vpW * .5f;
    my = A.vpY + A.vpH * .5f;
    press(mx, my);
    for (int i = 0; i < 40; i++) turn();
    letGo();
    rest(mx, my);
    float gap = 0;
    int tiles = A.s.edits ? (int)A.s.edits->t.size() : 0;
    for (auto& l : A.live) {
        Live *e1 = A.at(l->tx + 1, l->tz), *s1 = A.at(l->tx, l->tz + 1);
        for (int i = 0; i < GW; i++) {
            if (e1) gap = tmax(gap, fabsf(l->d->gpu[i * GW + GN].h - e1->d->gpu[i * GW].h));
            if (s1) gap = tmax(gap, fabsf(l->d->gpu[GN * GW + i].h - s1->d->gpu[i].h));
        }
    }
    CHECK(tiles == 4 && gap < .001f, "a hill over the corner of %d endless tiles has no crack (%.5f m)", tiles, gap);
    picture("edit_endless");
    // the same tools on hangtown, from below and from above
    for (int side = 0; side < 2; side++) {
        A.dropAll();
        s = firstScene();
        setLand(s, side, 1, 0);
        A.show(s);
        A.reframe = true;
        A.tool = T_LOOK;
        rest(-50, -50);
        mx = A.vpX + A.vpW * .5f;
        my = A.vpY + A.vpH * .5f;
        u32 before = hash();
        size_t parts = A.at(0, 0)->d->parts.size();
        A.tool = T_PICK;
        int tries = 0;
        bool got = false;
        float ax = 0, az = 0;
        for (int i = 0; i < 40 && !got; i++, tries++) { // some building, wherever there is one
            float x = mx + (i % 8 - 4) * 60.0f, y = my + (i / 8 - 2) * 50.0f;
            click(x, y);
            got = A.sel.on && A.sel.put < 0 && A.pickGround(x, y, g) && A.pickGround(x + 70, y + 20, g);
            if (!got) continue;
            ax = A.sel.x;
            az = A.sel.z;
            press(x, y);
            dragTo(x + 70, y + 20, 10);
            letGo();
        }
        rest(-50, -50);
        te = A.s.edits ? A.s.edits->at(0, 0) : 0;
        bool went = got && te && te->put.size() == 1 && fabsf(te->put[0].x - ax) + fabsf(te->put[0].z - az) > 2;
        size_t after = A.at(0, 0)->d->parts.size();
        CHECK(went && after == parts, "hangtown %s: what stood there can be dragged (%d tries), %d parts before, %d after", side ? "standing" : "hanging", tries, (int)parts, (int)after);
        A.tool = T_RAISE;
        A.brushR = 50;
        A.brushPow = .6f;
        on = A.pickGround(mx, my, hit);
        A.groundAt(hit.x, hit.z, y0);
        press(mx, my);
        for (int i = 0; i < 40; i++) turn();
        letGo();
        rest(mx, my);
        A.groundAt(hit.x, hit.z, y1);
        CHECK(on && (side ? y1 - y0 : y0 - y1) > 3, "and its ground pushed out of the rock, from %.1f to %.1f m", y0, y1);
        picture(side ? "edit_standing" : "edit_hanging");
        for (int i = 0; i < 4 && A.s.edits && !A.s.edits->t.empty(); i++) hitKey('Z', true);
        rest(-50, -50);
        CHECK(hash() == before, "and all of it undone");
    }
    // the board
    A.tool = T_LOOK;
    s = firstScene();
    setLand(s, 2, 2, 0);
    s.sky = skyDefault(0);
    A.show(s);
    A.dropAll();
    A.nodes = A.fitNext = true;
    g_ti.x = g_ti.y = -50;
    picture("nodes_rain");
    GraphP g0 = A.s.graph;
    auto NX = [](float x) { return A.vpX + A.vpW * .5f + (x - A.boardX) * A.boardZ * A.k; };
    auto NY = [](float y) { return A.vpY + A.vpH + 30 * A.k + (A.boardH - 30 * A.k) * .5f + (y - A.boardY) * A.boardZ * A.k; };
    int er = g0->find(N_EROSION);
    click(NX(g0->n[er].x + 60), NY(g0->n[er].y + 8));
    CHECK(A.node == er, "a click chooses a node (%d, wanted %d)", A.node, er);
    picture("nodes_chosen");
    int from = g0->n[er].in[0];
    press(NX(g0->n[er].x), NY(g0->n[er].y + 33)); // pull its wire off and drop it back on
    bool loose = A.s.graph->n[er].in[0] < 0;
    dragTo(NX(g0->n[er].x + 50), NY(g0->n[er].y + 60), 6);
    letGo();
    CHECK(loose && A.s.graph->n[er].in[0] == from, "a wire can be pulled off and plugged in again");
    size_t nn = A.s.graph->n.size();
    g_ti.x = NX(g0->n[er].x + 60);
    hitKey('D', true);
    hitKey(VK_DELETE);
    bool same = A.s.graph->n.size() == nn;
    hitKey('Z', true);
    CHECK(same && A.s.graph->n.size() == nn + 1, "a node can be copied, deleted, and brought back");
    // the menu that adds one
    g_ti.rpressed = true;
    g_ti.x = A.vpX + 20.0f;
    g_ti.y = A.vpY + A.vpH + A.boardH - 12;
    turn();
    bool open = A.pop.on;
    picture("nodes_menu");
    float bx = A.pop.x, by = A.pop.y;
    (void)bx;
    (void)by;
    hitKey(VK_ESCAPE);
    CHECK(open && !A.pop.on, "the menu opens and closes");
    A.nodes = false;
    boardChecks();
    A.show(s);
    A.nodes = A.fitNext = true;
    turn();
    A.mutate();
    picture("nodes_surprise");
    A.node = A.s.graph->find(N_SCATTER);
    A.look = LOOK_SMOOTH;
    picture("nodes_scatter");
    A.nodes = false;
    A.node = -1;
    A.scrollR = 0;
    picture("world_panel");
    // an object from nothing
    A.newAsset();
    A.editAsset([](Asset& a) {
        a.name = "lantern post";
        Piece q = newPiece(plants::meshOf("shape_cylinder") >= 0 ? plants::meshOf("shape_cylinder") : a.pieces[0].mesh);
        q.p = V(0, 2.5f, 0);
        q.s = V(.3f, 4, .3f);
        q.tint = V(.2f, .22f, .25f);
        a.pieces.push_back(q);
        q = newPiece(a.pieces[0].mesh);
        q.p = V(1, 4.6f, 0);
        q.s = V(.5f, .6f, .5f);
        q.mat = MAT_FLAT;
        q.tint = V(1, .8f, .4f);
        q.copies = 4;
        q.turn = 90;
        a.pieces.push_back(q);
        a.lamps.push_back(V(0, 4.6f, 0));
    });
    A.piece = 1;
    A.reframe = true;
    rest(-50, -50);
    Xf m = A.pieceFrame();
    A.onScreen(m.t + m.x * A.gizmoSize(), px, py);
    float ox, oy;
    A.onScreen(m.t, ox, oy);
    float x0 = A.s.asset->pieces[1].p.x;
    press(px, py);
    dragTo(px + (px - ox) * .5f, py + (py - oy) * .5f, 8);
    float x1 = A.s.asset->pieces[1].p.x;
    picture("asset_editor");
    letGo();
    CHECK(x1 > x0 + .1f && A.piece == 1, "a piece can be dragged along its arrow: %.2f to %.2f m", x0, x1);
    hitKey('Z', true);
    CHECK(A.s.asset->pieces[1].p.x == x0, "and undo puts it back");
    A.saveAsset();
    bool there = false;
    for (const AssetP& a : A.mine) there = there || a->name == "lantern post";
    CHECK(there && exists(g_dir + "assets\\lantern post.asset"), "an object of your own is saved and in the catalog");
    A.tab = TAB_OBJECTS;
    A.scroll[TAB_OBJECTS] = 0;
    allThumbs(TAB_OBJECTS);
    A.piece = -1;
    picture("asset_catalog");
    A.item = "asset:lantern post";
    A.backToLand();
    A.tool = T_PLACE;
    A.placeSize = 3;
    mx = A.vpX + A.vpW * .5f;
    my = A.vpY + A.vpH * .6f;
    rest(mx, my);
    click(mx - 100, my + 60);
    click(mx - 200, my + 90);
    picture("asset_placed");
    CHECK(A.s.edits && A.s.edits->at(0, 0) && A.s.edits->at(0, 0)->put.size() == 2, "and can be put down");
    DeleteFileW(wide(g_dir + "assets\\lantern post.asset").c_str());
    A.scan();
    A.tool = T_LOOK;
    A.hover = false;
    A.tab = TAB_LANDS;
}
// ---- models grown from knobs
static u32 vtxHash(const std::vector<Vtx>& v) {
    u32 k = 2166136261u;
    const u8* b = (const u8*)v.data();
    for (size_t i = 0; i < v.size() * sizeof(Vtx); i++) k = (k ^ b[i]) * 16777619u;
    return k;
}
static bool sound(const std::vector<Vtx>& v, float most = 1000) {
    for (const Vtx& q : v)
        for (float x : q.p)
            if (!(fabsf(x) < most)) return false;
    return !v.empty() && v.size() % 3 == 0;
}
static void growChecks() {
    int bad = 0;
    double slow = 0;
    for (const grow::Preset& p : grow::PRESETS) {
        if (p.kind == grow::K_EARTH) continue; // there is only one, whatever the seed: earthtest.h
        grow::Made q = grow::madeOf(p);
        double t0 = now_();
        grow::VtxP a = grow::growNow(q, true);
        double ms = (now_() - t0) * 1000;
        grow::VtxP b = grow::growNow(q, false), c = grow::growNow(q, true);
        q.seed++;
        grow::VtxP d = grow::growNow(q, true);
        vec3 lo[2] = { V(1e9f, 1e9f, 1e9f), V(1e9f, 1e9f, 1e9f) }, hi[2] = { -lo[0], -lo[0] };
        for (int k = 0; k < 2; k++)
            for (const Vtx& w : *(k ? b : a)) {
                lo[k] = V(tmin(lo[k].x, w.p[0]), tmin(lo[k].y, w.p[1]), tmin(lo[k].z, w.p[2]));
                hi[k] = V(tmax(hi[k].x, w.p[0]), tmax(hi[k].y, w.p[1]), tmax(hi[k].z, w.p[2]));
            }
        vec3 s = hi[0] - lo[0], s2 = hi[1] - lo[1];
        float off = tmax(fabsf(s2.y - s.y) / s.y, fabsf((s2.x + s2.z) - (s.x + s.z)) / (s.x + s.z));
        const bool wonder = p.kind >= grow::K_WONDER; // few stand in a land, and some are as large as a street: the limits of wondertest.h
        const int what = (int)p.v[0], most = p.kind == grow::K_STATUE ? 26000 : wonder ? 20000 : 16000;
        const int afar = !wonder ? 2600 : p.kind != grow::K_WONDER ? 3000 : what == grow::WN_WELL || what == grow::WN_MAZE || what == grow::WN_BASALT ? 4600 : 3000;
        bool ok = sound(*a) && sound(*b) && vtxHash(*a) == vtxHash(*c) && vtxHash(*a) != vtxHash(*d) && lo[0].y > -.35f * s.y - .3f && lo[0].y < (p.kind == grow::K_TOKEN ? .15f : .1f) * s.y /* stars and little planets hover */ && (int)a->size() / 3 < most && (int)b->size() / 3 < afar && off < .35f;
        LOG("  %s %-20s %5d triangles, %4d from afar, %5.1f ms, %.1f x %.1f x %.1f m, starts at %.2f, afar %.0f%% off in size", ok ? "ok  " : "BAD ", p.name, (int)a->size() / 3, (int)b->size() / 3, ms, s.x, s.y, s.z, lo[0].y, off * 100);
        bad += !ok;
        slow = tmax(slow, ms);
    }
    CHECK(!bad, "%d models to start from grow the same way twice and differently from another seed, slowest %.0f ms, %d do not", grow::NPRESET, slow, bad);
    // any mix of knobs, to the ends of what they can be
    std::atomic<int> wrong(0), names(0), most(0);
    inParallel(1600, [&](int i) {
        const grow::Kind& k = grow::KINDS[i % grow::NKIND];
        grow::Made q = grow::madeOf(grow::firstOf(i % grow::NKIND), i), back;
        grow::Rng r(i, 9);
        for (int j = 0; j < k.n; j++) {
            float a = r();
            if (i % 3 == 0) a = a < .5f ? 0.0f : 1.0f;
            q.v[j] = lerpf(k.k[j].lo, k.k[j].hi, a);
            if (k.k[j].step >= 1) q.v[j] = floorf(q.v[j] + .5f);
        }
        if (i % 5 == 0) grow::surprise(q, i);
        std::string nm = grow::nameOf(q);
        if (!grow::parse(nm, back) || grow::nameOf(back) != nm || back.kind != q.kind || nm.size() > 400) names++;
        for (int f = 0; f < 2; f++) {
            grow::VtxP v = grow::growNow(back, f != 0);
            if (!sound(*v, q.kind == grow::K_EARTH && grow::earthBig(q) ? 13500.0f : 1000.0f)) {
                wrong++;
                LOG("  broken: %s", nm.c_str());
            }
            int n = (int)v->size() / 3, was = most;
            while (n > was && !most.compare_exchange_weak(was, n)) {}
        }
    });
    CHECK(!wrong && !names, "1600 random recipes: %d broken, %d names that do not come back, the biggest has %d triangles", (int)wrong, (int)names, (int)most);
    grow::Made q;
    CHECK(!grow::parse("grow:nothing/1/2/3/4/5", q) && !grow::parse("grow:tree", q) && grow::parse("grow:tree/5/nan/1e30/-7/ffffff/0/zz", q) && q.v[0] == grow::KINDS[0].k[0].lo && q.v[1] == grow::KINDS[0].k[1].hi, "a damaged recipe is refused or mended");
    // memory: let go of everything, and it comes back
    int id = grow::meshOf(grow::madeOf(grow::PRESETS[0]));
    u32 h = vtxHash(*grow::vertsOf(id).hold);
    grow::shop().most = 1;
    for (int i = 1; i < 6; i++) grow::meshOf(grow::madeOf(grow::PRESETS[i]));
    { // those may all have been there already
        std::lock_guard<std::mutex> k(grow::shop().m);
        grow::shop().clock++;
        grow::trim();
    }
    int before = grow::shop().regrown;
    bool same = vtxHash(*grow::vertsOf(id).hold) == h;
    CHECK(same && grow::shop().regrown > before, "a model that was let go comes back the same");
    grow::shop().most = 4000000;
    std::vector<int> ids(64);
    inParallel(64, [&](int i) { ids[i] = grow::meshOf(grow::madeOf(grow::PRESETS[i % 4], 900)); });
    bool one = true;
    for (int i = 4; i < 64; i++) one = one && ids[i] == ids[i % 4];
    CHECK(one, "asked for from many threads at once, a model is still only there once");
}
static void growSheets() { // every one to start from, and what Surprise me makes of them
    const int w = 384, h = 288, across = 5, down = 4;
    A.nodes = A.panels = A.grid = false;
    A.noteT = 0;
    A.look = LOOK_SMOOTH;
    A.size(w, h, 1);
    A.r.sizeWindow(w, h);
    std::vector<u8> sheet;
    int n = 0, no = 0;
    auto flush = [&] {
        if (n) savePng(g_dir + "test_results\\grown_" + std::to_string(no++) + ".png", w * across, h * down, 3, 8, sheet.data(), w * across * 3);
        n = 0;
    };
    for (int pass = 0; pass < 3; pass++) {
        for (int i = 0; i < grow::NPRESET; i++) {
            grow::Made q = grow::madeOf(grow::PRESETS[i]);
            if (pass == 1 && i % 2) continue;
            if (pass == 1) grow::surprise(q, 40 + i);
            if (pass == 2 && i % 4) continue;
            if (!n) sheet.assign((size_t)w * h * across * down * 3, 0);
            auto a = std::make_shared<Asset>();
            a->name = grow::PRESETS[i].name;
            int id = grow::meshOf(q);
            Piece pc = newPiece(pass == 2 ? lib().m[id].far_ : id);
            pc.tint = V(1, 1, 1);
            a->pieces.push_back(pc);
            Scene s = firstScene();
            s.kind = 1;
            s.asset = a;
            s.sky = skyDefault(SKY_FIRST_OWN);
            A.show(s);
            A.dropAll();
            A.piece = -1;
            memset((void*)&A.ui.in, 0, offsetof(Input, chars));
            A.ui.in.x = A.ui.in.y = -100;
            A.ui.begin(A.ui.in);
            A.draw();
            A.ui.write(8, 18, a->name, BODY, INK);
            A.target();
            settle();
            const u8* b = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                    for (int c = 0; c < 3; c++) sheet[(((size_t)(n / across * h + y)) * w * across + n % across * w + x) * 3 + c] = b[(y * w + x) * 4 + c];
            if (++n == across * down) flush();
        }
        flush();
    }
    A.grid = true;
    A.size(1600, 900, 1);
}
static void growEditor() {
    memset((void*)&g_ti, 0, offsetof(Input, chars));
    A.panels = true;
    A.nodes = false;
    A.tool = T_LOOK;
    A.look = LOOK_SMOOTH;
    A.size(1600, 900, 1);
    A.hist.clear();
    A.histAt = 0;
    A.tab = TAB_OBJECTS;
    A.scroll[TAB_OBJECTS] = 0;
    A.scrollR = 0;
    A.openGrown("oak");
    allThumbs(TAB_OBJECTS);
    rest(-50, -50);
    picture("grow_editor");
    int id0 = A.s.asset->pieces[0].mesh;
    // drag the first slider: find it by looking for a place that changes the recipe
    bool found = false;
    float sx = A.W - 100.0f, sy = 0;
    for (float y = 392; y < 700 && !found; y += 6) { // below the seed buttons
        press(sx, y);
        found = A.s.asset->pieces[0].mesh != id0 && A.ui.editing.empty();
        sy = y;
        if (found) break;
        letGo();
        if (A.s.asset->pieces.size() != 1 || A.piece != 0) {
            A.openGrown("oak");
            rest(-50, -50);
        }
    }
    std::vector<int> seen; // by their numbers: those of roads that are gone are used again, so the list need not get longer
    for (int i = 1; i <= 50; i++) {
        dragTo(i <= 25 ? sx + 70 * i / 25.0f : sx + 70 - 120 * (i - 25) / 25.0f, sy, 1);
        int id = A.s.asset->pieces[0].mesh;
        if (std::find(seen.begin(), seen.end(), id) == seen.end()) seen.push_back(id);
    }
    int during = (int)seen.size();
    letGo();
    rest(-50, -50);
    int id1 = A.s.asset->pieces[0].mesh;
    CHECK(found && id1 != id0 && during > 10, "dragging a knob grows it over and over: %d models on the way", during);
    CHECK((int)grow::shop().gone.size() >= during - 4 && lib().m[id0].grown && grow::shop().ids.count(lib().m[id0].name) && grow::shop().ids.count(lib().m[id1].name), "those in between are handed back (%d), first and last are kept", (int)grow::shop().gone.size());
    picture("grow_dragged");
    hitKey('Z', true);
    rest(-50, -50);
    CHECK(A.s.asset->pieces[0].mesh == id0 && A.at(0, 0)->d->parts[0].mesh == id0, "undo brings the first one back");
    hitKey('Y', true);
    rest(-50, -50);
    CHECK(A.s.asset->pieces[0].mesh == id1, "redo the other");
    // a file of its own, a world with it, a set piece
    A.saveAsset();
    AssetP back = loadAssetFile(g_dir + "assets\\" + A.assetFile);
    CHECK(back && back->pieces.size() == 1 && back->pieces[0].mesh == id1, "saved and read, it is the same model");
    std::vector<u8> glb;
    u32 tris = 0;
    glb = buildGlb(*A.at(0, 0)->d, Cut(), Surface::flat(), 1, 0, 0, 64, &tris);
    CHECK(glbOk(glb) && tris == lib().m[id1].count / 3, "and as .glb: %u triangles, %.1f MB", tris, glb.size() / 1048576.0);
    std::string file = A.assetFile;
    Scene s = firstScene(), q;
    setLand(s, 2, 1, 0);
    s.sky = skyDefault(10);
    auto g = std::make_shared<Graph>(*s.graph);
    g->own.push_back(back);
    int sc = g->find(N_SCATTER);
    g->n[sc].what = "asset:" + back->name;
    s.graph = g;
    s.lay.mode = LAY_PIECE;
    TileData t, t2, bake;
    growScene(s, 0, 0, t);
    std::map<int, int> kinds;
    grow::Made mine, other;
    grow::parse(lib().m[id1].name, mine);
    for (const Part& p : t.parts) // flowers grow in that world too, and they are not meant
        if (grow::parse(lib().m[p.mesh].name, other) && other.kind == mine.kind) kinds[p.mesh]++;
    CHECK(kinds.size() == 3, "scattered, it comes in %d shapes", (int)kinds.size());
    std::string path = g_dir + "test_results\\grown.scape", nm;
    bool ok = saveScape(path, "grown", s, &t) && loadScape(path, nm, q, bake);
    Cut cut = cutOf(s.lay);
    size_t in = 0, same = 0;
    for (const Part& p : t.parts)
        if (cut.has(p.ax, p.az, p.ar * .8f)) same += in < bake.parts.size() && !memcmp((const void*)&p, (const void*)&bake.parts[in], sizeof(Part)), in++;
    CHECK(ok && q.baked && in == bake.parts.size() && same == in && in > 10, "a set piece with grown things comes back exactly: %d of %d", (int)same, (int)in);
    DeleteFileW(wide(g_dir + "assets\\" + file).c_str());
    A.scan();
    // put down by hand, each one different; then doubled
    s.lay.mode = LAY_LOOP;
    setLand(s, 2, 1, 0);
    A.show(s);
    A.dropAll();
    A.tool = T_PLACE;
    A.item = "grown:chipped granite";
    A.placeSize = 3;
    A.placeUp = 0;
    float mx = A.vpX + A.vpW * .5f, my = A.vpY + A.vpH * .6f;
    rest(mx, my);
    for (int i = 0; i < 4; i++) click(mx - 240 + i * 120, my + 60);
    const TileEdit* e = A.s.edits ? A.s.edits->at(0, 0) : 0;
    std::map<int, int> stones;
    if (e)
        for (const Placed& p : e->put) stones[p.a->pieces[0].mesh]++;
    CHECK(e && e->put.size() == 4 && stones.size() == 4, "four rocks put down are %d different ones", (int)stones.size());
    A.tool = T_PICK;
    if (e) {
        A.sel.on = true;
        A.sel.tx = A.sel.tz = 0;
        A.sel.put = 3;
        A.sel.x = e->put[3].x;
        A.sel.z = e->put[3].z;
        hitKey('D', true);
        CHECK(A.s.edits->at(0, 0)->put.size() == 5 && A.sel.put == 4, "Ctrl+D doubles a thing in a land");
    }
    picture("grow_placed");
    A.tool = T_LOOK;
    A.hover = false;
    A.placeSize = 1;
    // the worlds made of grown things
    for (int p = 0; p < GENS[2].nPresets; p += p < 8 ? 1 : 12) { // a few of them: the tests of each batch look at the rest
        bool uses = false;
        for (const Node& nd : worlds::graphOf(2, p)->n) uses = uses || !nd.what.compare(0, 6, "grown:");
        if (!uses) continue;
        s = firstScene();
        setLand(s, 2, p, 0);
        s.sky = skyDefault(worlds::skyOf(2, p));
        A.show(s);
        A.dropAll();
        A.noteT = 0;
        double t0 = now_();
        shot(("grown_world_" + std::to_string(p)).c_str(), false);
        LOG("  %s: %.1f s, %d things, %.1f M triangles, %d models sent to the card", GENS[2].presets[p], now_() - t0, (int)A.at(0, 0)->d->parts.size(), A.r.drawnTris / 1e6, (int)A.r.sent);
        vec3 a = V(256, 0, 256);
        const TileData& d = *A.at(0, 0)->d;
        for (int i = 0; i < 60 && d.ground(a.x, a.z) < d.water + 1; i++) a = V(100 + (i % 8) * 40.0f, 0, 100 + (i / 8) * 40.0f);
        a.y = d.ground(a.x, a.z) + 3;
        A.cam = camAt(a, .7f, -.05f, 22);
        shot(("grown_world_" + std::to_string(p) + "_inside").c_str(), false);
        LOG("  from inside: %.1f M triangles", A.r.drawnTris / 1e6);
    }
    A.panels = true;
}
// All worlds, small, sixteen to a picture
static void worldSheets() {
    const int w = 480, h = 270;
    std::vector<u8> sheet;
    int n = 0, no = 0;
    auto flush = [&] {
        if (!n) return;
        savePng(g_dir + "test_results\\worlds_" + std::to_string(no++) + ".png", w * 4, h * 4, 3, 8, sheet.data(), w * 4 * 3);
        n = 0;
    };
    A.nodes = false;
    A.panels = false;
    A.noteT = 0;
    A.tool = T_LOOK;
    A.hover = false;
    A.look = LOOK_SMOOTH;
    A.size(w, h, 1);
    A.r.sizeWindow(w, h);
    for (int g = 2; g < NGEN; g++)
        for (int p = 0; p < GENS[g].nPresets && GENS[g].graph; p++) {
            if (!n) sheet.assign((size_t)w * h * 16 * 3, 0);
            Scene s = firstScene();
            setLand(s, g, p, 0);
            s.sky = skyDefault(worlds::skyOf(g, p));
            A.show(s);
            A.dropAll();
            memset((void*)&A.ui.in, 0, offsetof(Input, chars));
            A.ui.in.x = A.ui.in.y = -100;
            A.ui.begin(A.ui.in);
            A.draw();
            A.ui.write(8, 18, std::string(GENS[g].name) + ", " + GENS[g].presets[p], BODY, WHITE);
            A.target();
            settle();
            const u8* b = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, false);
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                    for (int c = 0; c < 3; c++) sheet[(((size_t)(n / 4 * h + y)) * w * 4 + n % 4 * w + x) * 3 + c] = b[(y * w + x) * 4 + c];
            if (++n == 16) flush();
        }
    flush();
    LOG("%d sheets of worlds", no);
    A.size(1600, 900, 1);
}
