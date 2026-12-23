// voxtest.h - self-tests for lands and things in blocks. Included by main.cpp.
#pragma once

static bool voxOk(const std::vector<u8>& b, size_t blocks, int models) { // walk every chunk of a .vox
    if (b.size() < 20 || memcmp(b.data(), "VOX ", 4) || memcmp(&b[8], "MAIN", 4) || le32(b, 16) != b.size() - 20) return false;
    size_t at = 20, sum = 0;
    int sizes = 0, shapes = 0, colors = 0;
    u32 dim[3] = {};
    while (at + 12 <= b.size()) {
        const std::string id((const char*)&b[at], 4);
        const size_t n = le32(b, at + 4), d = at + 12;
        if (d + n > b.size()) return false;
        if (id == "SIZE") {
            sizes++;
            for (int k = 0; k < 3; k++) {
                dim[k] = le32(b, d + k * 4);
                if (!dim[k] || dim[k] > 256) return false;
            }
        }
        if (id == "XYZI") {
            const size_t m = le32(b, d);
            if (n != 4 + m * 4) return false;
            sum += m;
            for (size_t i = 0; i < m; i++) {
                const u8* p = &b[d + 4 + i * 4];
                if (p[0] >= dim[0] || p[1] >= dim[1] || p[2] >= dim[2] || !p[3]) return false;
            }
        }
        if (id == "nSHP") shapes++;
        if (id == "RGBA") colors += n == 1024;
        at = d + n;
    }
    return at == b.size() && sum == blocks && sizes == models && shapes == models && colors == 1;
}
static void voxTest() {
    static const float SIZES[4] = { 1, 2, 4, 8 };
    // ---- the numbers, without a window
    struct Land {
        const char* name;
        int gen, preset;
    };
    std::vector<Land> lands = { { "hanging city", 0, 4 }, { "standing city", 1, 1 }, { "village", 2, startNamed("a village") } };
    for (int g = 3; g < NGEN; g += 9) if (GENS[g].graph) lands.push_back({ GENS[g].name, g, 0 });
    for (const Land& l : lands) {
        Scene s = firstScene();
        setLand(s, l.gen, l.preset, 4242);
        TileData t;
        growScene(s, 0, 0, t);
        const u64 was = t.hash();
        for (float B : SIZES) {
            const double t0 = now_();
            auto v = vox::tile(t, B);
            const double ms = (now_() - t0) * 1000, t1 = now_();
            vox::tile(t, B);
            const double again = (now_() - t1) * 1000; // as with every move of a brush: the things are there already
            const int n = (int)(TILE / B + .5f);
            float off = 0;
            int bad = 0, gone = 0, blocks = 0;
            for (int z = 0; z < n; z++)
                for (int x = 0; x < n; x++) off = tmax(off, fabsf(v->ground((x + .5f) * B, (z + .5f) * B) - t.ground((x + .5f) * B, (z + .5f) * B)));
            for (size_t i = 0; i < v->parts.size(); i++) {
                const Part &p = v->parts[i], &q = t.parts[i];
                bad += p.mesh >= lib().m.size() || !(p.bound >= 0) || !(fabsf(p.p.x) < 5000) || p.ax != q.ax || p.az != q.az;
                blocks += p.mat == MAT_VOX;
                gone += p.bound > 0 && p.mat == MAT_VOX && !lib().m[p.mesh].count;
            }
            CHECK((int)v->col.size() == n * n && off <= B * .5f + .01f && v->parts.size() == t.parts.size() && v->src.size() == t.parts.size() && !bad && !gone, "%s in %g m: %.2f m off at most, %d of %d things in blocks, %d wrong, %d empty, %.0f ms, %.0f ms again", l.name, B, off, blocks, (int)t.parts.size(), bad, gone, ms, again);
        }
        CHECK(t.hash() == was, "  and the land it is made of stays as it was");
    }

    // ---- into a file and back
    {
        Scene s = firstScene(), q;
        s.lay.block = 4;
        TileData b;
        std::string nm;
        const std::string path = g_dir + "test_results\\blocks.scape";
        const bool ok = saveScape(path, "blocks", s, 0) && loadScape(path, nm, q, b);
        CHECK(ok && q.lay.block == 4, "a saved scape remembers its blocks");
    }

    // ---- in the window: on, off, picking and files
    A.look = LOOK_SMOOTH;
    Scene s = firstScene();
    setLand(s, 1, 1, 4242);
    A.show(s);
    settle();
    const int version = A.version;
    CHECK(A.at(0, 0)->see == A.at(0, 0)->d, "without blocks the land is drawn as it is");
    A.setBlocks(2);
    settle();
    Live* l = A.at(0, 0);
    CHECK(l && l->see != l->d && l->see->block == 2 && A.version == version, "blocks go on without growing anything again");
    for (int k = 0; k < 2; k++) {
        const Cut cut = [&] {
            Layout y = s.lay;
            y.mode = k ? LAY_PIECE : LAY_LOOP;
            return cutOf(y);
        }();
        u32 tris = 0;
        std::vector<u8> glb = buildGlb(*l->see, cut, Surface::flat(), 1, s.lay.thick, 0, 512, &tris);
        CHECK(glbOk(glb) && tris > 1000, "%s as .glb: %.1f MB, %u triangles", k ? "a piece" : "the tile", glb.size() / 1048576.0, tris);
        float unit = 0;
        size_t count = 0;
        int models = 0;
        const double t0 = now_();
        std::vector<u8> v = vox::build(*l->see, cut, s.lay.thick, &unit, &count, &models);
        CHECK(voxOk(v, count, models) && count > 1000, "  as .vox: %d blocks of %g m in %d models, %.1f MB, %.1f s", (int)count, unit, models, v.size() / 1048576.0, now_() - t0);
    }
    int tried = 0, hit = 0;
    A.panels = true;
    turn();
    A.tool = T_PICK;
    for (int i = 0; i < 40; i++) {
        A.sel.on = false;
        click(A.vpX + A.vpW * (.2f + i % 8 * .09f), A.vpY + A.vpH * (.4f + i / 8 * .11f));
        tried++;
        hit += A.sel.on;
    }
    CHECK(hit > 5, "things in blocks can be picked: %d of %d clicks", hit, tried);
    A.sel.on = false;
    A.tool = T_LOOK;
    A.setBlocks(0);
    settle();
    CHECK(A.at(0, 0)->see == A.at(0, 0)->d && A.version == version, "and off again");

    // ---- pictures
    auto picture = [&](const std::string& name, Scene q, float block) {
        q.lay.block = block;
        A.show(q);
        A.dropAll();
        settle();
        settle();
        const double t0 = now_();
        shot(("vox_" + name).c_str(), false);
        size_t inst = 0;
        for (auto& i : A.f.inst) inst += i.size();
        LOG("  vox_%s: %d things on show, %.0f ms with writing the picture", name.c_str(), (int)inst, (now_() - t0) * 1000);
    };
    for (int k = 0; k < 2; k++) {
        Scene q = firstScene();
        q.land = recipeOf(k, k ? 1 : 4, 4242);
        picture(k ? "stand" : "hang", q, 2);
        for (const Part& p : A.at(0, 0)->d->parts)
            if (k && lib().m[p.mesh].name == "van") {
                A.cam = camAt(p.p - dirFrom(p.yaw, 0) * 6 + V(0, 5, 0), p.yaw + .3f, -.05f, 14);
                shot("vox_street", false);
                break;
            }
    }
    {
        Scene q = firstScene();
        setLand(q, 2, startNamed("a village"), 0);
        q.sky = skyDefault(worlds::skyOf(2, startNamed("a village")));
        for (float B : SIZES) picture("village_" + std::to_string((int)B), q, B);
        A.show(q);
        A.setBlocks(1);
        settle();
        for (const Part& p : A.at(0, 0)->d->parts) {
            grow::Made m;
            if (!grow::parse(lib().m[p.mesh].name, m) || m.kind != 8) continue;
            A.cam = camAt(p.p + V(0, 3, 0), .6f, -.32f, 46);
            break;
        }
        shot("vox_village_close", false);
        q.lay.mode = LAY_ENDLESS;
        picture("endless", q, 1);
        A.cam = camAt(V(110, 14, 330), .3f, -.3f, 60);
        settle();
        shot("vox_wires", false);
        q.lay.mode = LAY_SURFACE;
        q.lay.shape = 1;
        picture("sphere", q, 2);
        q.lay.mode = LAY_PIECE;
        for (int k = 0; k < 2; k++) {
            q.lay.round = k != 0;
            picture(k ? "piece_round" : "piece_square", q, 1);
        }
    }
    for (size_t i = 3; i < lands.size(); i++) {
        Scene q = firstScene();
        setLand(q, lands[i].gen, 0, 0);
        q.sky = skyDefault(worlds::skyOf(lands[i].gen, 0));
        picture("world_" + std::to_string(i), q, 2);
    }
    {
        Scene q = firstScene();
        q.kind = 1;
        setObject(q, 1);
        picture("object", q, 1);
        q.asset = assetFor("grown:oak", 0, 0);
        picture("oak", q, 1);
        std::vector<u8> v;
        float unit = 0;
        size_t count = 0;
        int models = 0;
        Cut none;
        none.on = false;
        v = vox::build(*A.at(0, 0)->see, none, 0, &unit, &count, &models);
        CHECK(voxOk(v, count, models) && count > 100, "an oak as .vox: %d blocks of %g m", (int)count, unit);
    }
    Scene q = firstScene();
    q.land = recipeOf(1, 1, 4242);
    q.lay.block = 2;
    A.show(q);
    settle();
    shot("vox_ui", true);
    A.setBlocks(0);
    settle();
}
