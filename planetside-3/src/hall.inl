// hall.inl - part of struct App: the trophy hall, high up in your home fortress. Nine plinths for the giants you helped bring down, a wall for the tags of
// commanders, one for gold guns, one for medals, a stele with the wars, and yourself by the window. You walk through it; whatever you look at says what it is.
    struct Exhibit {
        vec3 p;      // in the hall: x to the left when you come in, z toward the window
        float r;     // from how far off it speaks
        std::string name, text;
    };
    std::vector<Exhibit> exhibit;
    float hallCame = 0;
    Xf hallX = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), V(0, 0, 0) };
    static vec3 plinthAt(int k) { return V(k / 3 * 6.2f - 6.2f, 0, k % 3 * 8.5f - 8.0f); }
    static vec3 tagAt(int i) { return V(-12.82f, 2.95f - i / 8 * .78f, (i % 8 - 3.5f) * 1.05f); }
    static vec3 goldAt(int i) { return V(12.72f, 3.0f - i / 4 * .80f, (i % 4 - 1.5f) * 2.15f); }
    static vec3 medalAt(int i) { return V(6.3f - i % 10 * 1.4f, 3.25f - i / 10 * .85f, -21.86f); }
    void hallStand() {
        g.rise(g.me, mul(hallX, V(0, .05f, -18.5f)), g.rangeYaw, J_RIFLE);
        yaw = g.rangeYaw, pitch = 0, climb = drift = camD = 0, held = Hold1(), slotWas = 0, aimOn = runOn = lowOn = false;
    }
    void openHall() {
        g.quiet = false, g.range = g.peace = true, g.rangeShoot = false, g.tutor = -1, hall = true;
        if (blocks) w->cut(blocks);
        blocks = w->box.size();
        g.start(*w, 4243, 24, cfg.crew);
        vec3 at = g.rangeAt;
        for (float x = -60; x <= 60; x += 20) for (float z = -60; z <= 60; z += 20) at.y = tmax(at.y, w->heightAt(at.x + x, at.z + z));
        at.y += 46;
        hallX = aimXf(at, g.rangeYaw);
        auto block = [&](vec3 c, vec3 s) { w->addBox({ mul(hallX, c), s * .5f, g.rangeYaw, cosf(g.rangeYaw), sinf(g.rangeYaw), false }); };
        block(V(0, -.5f, 0), V(28, 1, 46)), block(V(13.3f, 4, 0), V(.6f, 9, 46)), block(V(-13.3f, 4, 0), V(.6f, 9, 46)), block(V(0, 4, -22.3f), V(28, 9, .6f)), block(V(0, 4, 22.3f), V(28, 9, .6f));
        for (int k = 0; k < 9; k++) block(plinthAt(k) + V(0, .45f, 0), V(3.0f, .9f, 4.2f));
        block(V(5.2f, .2f, 18), V(2.2f, .4f, 2.2f)), block(V(-5.2f, 1.2f, 18), V(1.7f, 2.4f, .7f));
        // what there is to read
        exhibit.clear();
        char b[400];
        for (int k = 0; k < 9; k++) {
            const int kind = C_GIANT + k;
            if (cfg.wrecks[k]) snprintf(b, sizeof b, "%s. Brought down with your help: %d.", CREW[k / 3], cfg.wrecks[k]);
            else snprintf(b, sizeof b, "%s. This place is empty. Help bring one down.", CREW[k / 3]);
            exhibit.push_back({ plinthAt(k) + V(0, 1.6f, 0), 7, craftName(kind, k / 3), b });
        }
        const int tags = tmin(24, cfg.tagCount);
        for (int i = 0; i < 24; i++) {
            if (i >= tags || !cfg.tagN[i]) { if (!i) exhibit.push_back({ V(-12.8f, 2.2f, 0), 7, "TAGS", "Take out a commander or a general, and their tags hang here." }); break; }
            const int t = cfg.tagN[i] - 1;
            snprintf(b, sizeof b, "%s, commander. Your battle number %d.", CREW[t % 4 % 3], cfg.tagT[i]);
            exhibit.push_back({ tagAt(i), 4.5f, Game::nameFrom(t / 4), b });
        }
        int n = 0;
        for (int i = 0; i < KITS && n < 12; i++)
            if (cfg.looks[i] >> 26 & 1) exhibit.push_back({ goldAt(n++), 4.5f, GUN[G_KIT0 + i].name, "In gold. One for every prestige." });
        if (!n) exhibit.push_back({ V(12.8f, 2.2f, 0), 7, "GOLD", "Every prestige pays a gold skin. Guns that wear one hang here." });
        for (int i = 0; i < MEDALS; i++) {
            const int step = medalStep(i, cfg.counts);
            static const char* const S[4] = { "Not yet", "Bronze", "Silver", "Gold" };
            char c[120];
            medalText(c, sizeof c, i, MEDAL[i].step[tmin(2, step)]);
            snprintf(b, sizeof b, step == 3 ? "%s. %s. Done %d times." : "%s. Next: %s. So far %d.", S[step], c, cfg.counts[MEDAL[i].count]);
            exhibit.push_back({ medalAt(i), 4.5f, MEDAL[i].name, b });
        }
        int won = 0;
        for (int i = 0; i < cfg.warLogN; i++) won += cfg.warLog[i * 4] & 1;
        if (cfg.warLogN) snprintf(b, sizeof b, "Of the last %d wars you won %d. This is war %d: %d battles so far, %d h %02d min, %d kills, %d deaths.", cfg.warLogN, won, cfg.warNo, cfg.warBattles, cfg.warMinutes / 60, cfg.warMinutes % 60, cfg.warKills, cfg.warDeaths);
        else snprintf(b, sizeof b, "This is war %d, and none is over yet: %d battles so far, %d h %02d min, %d kills, %d deaths.", cfg.warNo, cfg.warBattles, cfg.warMinutes / 60, cfg.warMinutes % 60, cfg.warKills, cfg.warDeaths);
        exhibit.push_back({ V(-5.2f, 1.5f, 18), 6, "THE WARS", b });
        snprintf(b, sizeof b, "Rank %d, prestige %d. %s kills, %d battles won.", rankOf(cfg.xp), cfg.prestige, num(cfg.counts[N_KILL]), cfg.counts[N_WIN]);
        exhibit.push_back({ V(5.2f, 1.5f, 18), 6, "YOU", b });
        arm(), page = PG_PLAY, paused = mapOpen = panel = false, playing = true, watch = false, newMap = true, lives = 1, my = Ctl();
        hallStand(), hallCame = warm;
    }
    void hallDraw(Stage& st) {
        using namespace models;
        static const float LONG_[9] = { 50, 36, 58, 42, 34, 34, 60, 24, 34 }, LIFT[9] = { 0, 0, 0, 0, 0, 7, 6, 2, 17 };
        View& v = f.view;
        const vec3 own = paintCol(cfg.crew);
        st.list = v.lod[0];
        auto put = [&](int mesh, vec3 p, float turn, vec3 tint, float s = 1) { st.put(mesh, mul(hallX, aimXf(p, turn)), tint, s); };
        put(M_HALL0, V(0, 0, 0), 0, own);
        for (int k = 0; k < 9; k++) {
            const vec3 p = plinthAt(k), t = paintCol(k / 3);
            put(M_HALL0 + 1, p, 0, t);
            if (!cfg.wrecks[k]) continue;
            const float s = 3.5f / LONG_[k], turn = .5f;
            const vec3 at = p + V(0, .92f + LIFT[k] * s, 0);
            const Xf x = mul(hallX, aimXf(at, turn));
            const int base = M_GIANT0 + k * (GPARTS + 1);
            auto piece = [&](int mesh, const Xf& m) { Xf y = m; y.t = mul(x, m.t * s), y.x = rot(x, m.x), y.y = rot(x, m.y), y.z = rot(x, m.z), st.put(mesh, y, t, s); };
            piece(base, aimXf(V(0, 0, 0), 0));
            for (int j = 0; j < GPARTS; j++) if (PIECE[k][j].name) piece(base + 1 + j, aimXf(PIECE[k][j].c, k == 0 && j == 2 ? PI : 0));
            if (k == 4) for (int i = 0; i < 6; i++) { // its legs
                const int q = i & 1 ? 1 : -1, r = i / 2;
                const vec3 h = V(q * 5.9f, 15.5f, (1 - r) * 6.5f), foot = V(q * 14.0f, 0, (1 - r) * 9.5f + ((r + (q > 0)) & 1 ? 2.0f : -2.0f)), a = V(foot.x - h.x, 0, foot.z - h.z);
                const vec3 kn = joint(h, foot, STILT_A, STILT_B, norm(a) + V(0, 1.4f, 0));
                piece(M_STILT0, hang(h, kn, V(0, 0, 1))), piece(M_STILT0 + 1, hang(kn, foot, V(0, 0, 1)));
            }
            if (LIFT[k] > 0) put(M_HALL0 + 4, at - V(0, 1.2f, 0), 0, t);
        }
        for (int i = 0; i < 24 && cfg.tagN[i]; i++) put(M_HALL0 + 2, tagAt(i), PI / 2, paintCol((cfg.tagN[i] - 1) % 4 % 3) * 1.4f);
        st.skin = bitsOf(GOLDLOOK);
        for (int i = 0, n = 0; i < KITS && n < 12; i++) if (cfg.looks[i] >> 26 & 1) put(GUN[G_KIT0 + i].mesh, goldAt(n++) - V(0, 0, .12f), 0, paintCol(i % 3), 1.5f);
        st.skin = 0;
        static const vec3 METALS[4] = { { .035f, .037f, .04f }, { .42f, .20f, .09f }, { .62f, .64f, .66f }, { .95f, .62f, .16f } };
        for (int i = 0; i < MEDALS; i++) put(M_HALL0 + 3, medalAt(i), 0, METALS[medalStep(i, cfg.counts)]);
        Fighter q; // yourself
        q.alive = true, q.crew = cfg.crew, q.job = jobOpen(cfg.job) ? cfg.job : J_RIFLE, q.hp = 100;
        st.armor = bitsOf(anyLook(JOBSPECIAL[q.job], wornIn(cfg.jobLook[q.job]), q.crew));
        st.fighter(q, mul(hallX, V(5.2f, .42f, 18)), g.rangeYaw + PI - .35f, GUN[G_KIT0 + chosen(q.job, 0) * 3 + q.crew].mesh, 0), st.armor = 0;
        v.lights.clear();
        for (int i = 0; i < 4; i++) for (int s = -1; s <= 1; s++) if (v.lights.size() < 14) v.lights.push_back({ mul(hallX, V(s * 8.0f, 6.2f, -16.5f + i * 10.5f)), 15, V(1, .88f, .72f) * 3.6f });
    }
    void hallMarks() {
        const Fighter& q = g.f[g.me];
        const vec3 e = f.view.cam;
        const Exhibit* best = 0;
        float b = .86f;
        for (const Exhibit& o : exhibit) {
            const vec3 d = mul(hallX, o.p) - e;
            const float l = len(d), c = dot(d, f.view.f) / tmax(.01f, l);
            if (l < o.r && c > b) b = c, best = &o;
        }
        (void)q;
        u.disc(u.W / 2, u.H / 2, 2.5f, INK * .7f);
        char s[96];
        if (warm - hallCame < 7)snprintf(s, sizeof s, "THE TROPHY HALL OF %s", CREW[cfg.crew]), u.text(T_HEAD, u.W / 2, 60, s, GOLD, .5f), u.text(T_SMALL, u.W / 2, 104, "Walk up to something and look at it. ESC lets you leave.", INK, .5f);
        if (!best) return;
        const float w_ = 820, x = u.W / 2 - w_ / 2, y = u.H - 190;
        u.panel(x, y, w_, 120, SEA), u.fit(T_HEAD, u.W / 2, y + 12, best->name.c_str(), GOLD, .5f, w_ - 50);
        u.wrap(T_TEXT, x + 32, y + 54, w_ - 64, best->text.c_str(), INK);
    }
