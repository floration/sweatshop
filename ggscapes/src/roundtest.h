// roundtest.h - self-tests for what goes round in a circle. Included by main.cpp after linktest.h.
#pragma once

static void roundTest() {
    { // a sum that can be checked by hand: 10, and 3 more every time round
        for (int endless = 0; endless < 2; endless++)
            for (int times = 1; times <= 12; times += 11) {
                worlds::Mk m;
                const int a = m.node(N_AGAIN, "", { { 0, (float)times } }, m.node(N_VALUE, "", { { 0, 10 } }));
                m.g.n[a].in[1] = m.node(N_MATH, "", { { 0, 0 }, { 1, 3 } }, a);
                m.world(a, 0x808080);
                TileData t;
                growGraph(m.g, 1, endless != 0, 0, 0, t);
                CHECK(fabsf(t.lo - (10 + 3 * times)) < .001f && t.hi == t.lo, "%s, %d times round: %.1f m, %d wanted", endless ? "endless" : "in a loop", times, t.lo, 10 + 3 * times);
            }
        static const float WANT[5] = { 4, 14, 10, 4, 40 };
        for (int k = 0; k < 5; k++) {
            worlds::Mk m;
            m.world(m.node(N_AGAIN, "", { { 0, 2 }, { 1, (float)k } }, m.node(N_VALUE, "", { { 0, 10 } }), m.node(N_VALUE, "", { { 0, 4 } })), 0x808080);
            TileData t;
            growGraph(m.g, 1, false, 0, 0, t);
            if (fabsf(t.lo - WANT[k]) > .001f) CHECK(false, "\"%s\" gives %.1f", AGAIN_KINDS[k], t.lo);
        }
    }
    { // closing a circle by hand
        worlds::Mk m;
        const int h = m.node(N_NOISE, "", { { 1, 200 }, { 5, 0 }, { 6, 30 } }), sum = m.node(N_MATH, "", {}, h), w = m.world(sum, 0x808080);
        const int trees = m.scatter("", "grown:oak", -1, { { 0, .5f }, { 1, 24 } }), near_ = m.node(N_NEAR, "", { { 1, 4 }, { 2, 10 } }, trees), up = m.node(N_LEVELS, "", { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 3, 6 } }, near_);
        Graph g = m.g;
        const bool no = !g.plug(up, sum, 1);
        const int at = g.weave(up, sum, 1);
        CHECK(no && at == (int)m.g.n.size() && g.n[at].in[1] == up && g.n[sum].in[1] == at, "a wire that closes a circle gets a Round again node");
        Graph g2 = m.g; // the other way in: the things are the last to be plugged in
        g2.n[near_].in[0] = -1;
        bool ok = g2.plug(up, sum, 1) && !g2.plug(trees, near_, 0);
        const int b = g2.weave(trees, near_, 0);
        CHECK(ok && b >= 0 && g2.n[near_].in[0] == trees && g2.n[up].in[0] == b && !g2.uses(trees, near_), "and so does one from the things themselves");
        TileData flat, a1, a2;
        growGraph(m.g, 3, false, 0, 0, flat);
        growGraph(g, 3, false, 0, 0, a1);
        growGraph(g2, 3, false, 0, 0, a2);
        CHECK(a1.hi > flat.hi + 1 && a2.hi > flat.hi + 1, "the ground rises under the trees: %.1f m, %.1f and %.1f with it", flat.hi, a1.hi, a2.hi);
        Graph back;
        const std::string t = graphText(g);
        std::string ln;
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
        CHECK(graphText(back) == t, "a circle comes back from a file");
        g.tidy();
        float far_ = 0;
        for (const Node& q : g.n) far_ = tmax(far_, fabsf(q.x));
        CHECK(far_ < 4000, "and can be tidied up: %.0f wide", far_);
        for (int i = (int)g.n.size() - 1; i >= 0; i--) { // whatever is taken out, what is left still grows
            Graph q = g;
            q.erase(i);
            TileData d;
            growGraph(q, 3, false, 0, 0, d);
        }
        CHECK(true, "any one of its nodes can be taken out (World is number %d)", w);
    }
    { // roads in it, over the border
        Graph g = *worlds::graphOf(2, startNamed("a village"));
        for (int i = 0; i < links::NLINK; i++)
            if (links::LINKS[i].id == links::L_TOWN) links::add(g, i, 0, 30);
        Eval e(g, 3, false, 0, 0, GN);
        const Fit f = fitOf(g, 3);
        CHECK(e.rounds_ == 3 && e.calm > 0 && f.step < .02f && f.loop < .01f, "houses and streets: %d times round, %d m from a border nothing comes back, neighbors meet within %.4f m", e.rounds_, e.calm * 2, f.step);
    }
    { // the ready-made world
        const Graph& g = *worlds::graphOf(2, startNamed("round and round"));
        Eval lp(g, 3, true, 0, 0, GN), en(g, 3, false, 0, 0, GN);
        const Fit f = fitOf(g, 3);
        CHECK(lp.rounds_ == 4 && en.rounds_ >= 1 && !en.calm, "round and round: %d times in a loop, %d times when endless (it looks %d m around itself), %.0f ms", lp.rounds_, en.rounds_, en.mg * 2, f.ms);
        CHECK(!f.bad && f.loop < .001f && f.step < .01f, "it closes within %.5f m, neighbors meet within %.5f m, %d colors differ", f.loop, f.step, f.colors);
        std::string line;
        TileData d;
        int was = 0, last = 0;
        Graph q = g;
        for (int r = 0; r <= 4; r++) { // the trees, round by round
            for (Node& k : q.n)
                if (k.type == N_AGAIN) k.off = !r, k.v[0] = (float)tmax(1, r);
            growGraph(q, 3, false, 0, 0, d);
            int trees = 0;
            for (const Part& p : d.parts) trees += lib().m[p.mesh].name.find("grow:tree") == 0;
            line += (r ? ", " : "") + std::to_string(trees);
            if (!r) was = trees;
            last = trees;
        }
        CHECK(last > 60 && last < was * .9f, "trees left after 0 to 4 rounds: %s", line.c_str());
    }
    Scene s = firstScene();
    const int one = startNamed("round and round");
    setLand(s, 2, one, 0);
    s.sky = skyDefault(worlds::skyOf(2, one));
    Graph plain = *s.graph;
    for (Node& k : plain.n)
        if (k.type == N_AGAIN) k.off = true;
    A.look = LOOK_SMOOTH;
    A.show(s);
    settle();
    const Cam c = A.cam;
    shot("round_world", false);
    Scene q = s;
    q.graph = std::make_shared<Graph>(plain);
    A.show(q);
    settle();
    A.cam = c;
    shot("round_world_without", false);
    A.nodes = A.fitNext = true;
    A.show(s);
    settle();
    shot("round_board", true);
    for (int i = 0; i < (int)A.s.graph->n.size(); i++)
        if (A.s.graph->n[i].type == N_AGAIN) A.node = i;
    shot("round_node", true);
    A.nodes = false;
    A.node = -1;
    s.lay.mode = LAY_ENDLESS;
    A.show(s);
    A.dropAll();
    settle();
    settle();
    A.cam = camAt(V(512, 30, 512), .7f, -.5f, 330);
    shot("round_endless", false);
    A.show(firstScene());
}
