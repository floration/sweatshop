// report.inl - part of struct App: what a battle has come to, the record with its medals, and the log of every war.
    void medal(float x, float y, float r, int step) { // drawn, not written: a ribbon and a disc
        static const Rgba C[4] = { { .16f, .20f, .21f, 1 }, { .72f, .44f, .24f, 1 }, { .78f, .82f, .84f, 1 }, { 1, .78f, .30f, 1 } };
        const Rgba c = C[step], band = step ? rgba(CREWCOL[cfg.crew]) : Rgba{ .11f, .15f, .16f, 1 };
        u.tri(x - r * .62f, y - r * 1.55f, x - r * .05f, y - r * 1.55f, x + r * .28f, y - r * .3f, band), u.tri(x + r * .62f, y - r * 1.55f, x + r * .05f, y - r * 1.55f, x - r * .28f, y - r * .3f, band * .8f);
        u.disc(x, y, r, c * .55f), u.disc(x, y, r * .88f, c), u.disc(x, y, r * .62f, c * .72f);
        if (step) for (int i = 0; i < step; i++) u.disc(x + (i - (step - 1) * .5f) * r * .42f, y, r * .15f, { 1, .97f, .88f, 1 });
    }
    int bestGun() const {
        int b = -1;
        for (int i = 0; i < GUNS; i++) if (g.gunKills[i] > 0 && (b < 0 || g.gunKills[i] > g.gunKills[b])) b = i;
        return b;
    }
    void battleEnd() {
        const Fighter& q = g.f[g.me];
        const float pw = 1180, x = u.W / 2 - pw / 2, y = tmax(70.0f, u.H / 2 - 440), ph = 870;
        const bool won = g.winner == q.crew;
        char b[128];
        u.rect(0, 0, u.W, u.H, { .02f, .04f, .05f, .5f }), u.panel(x, y, pw, ph, { .03f, .06f, .07f, .95f });
        u.rect(x + 14, y, pw - 14, 7, rgba(CREWCOL[g.winner]));
        u.text(T_TITLE, x + 40, y + 24, won ? "BATTLE WON" : "BATTLE LOST", won ? GOLD : INK);
        snprintf(b, sizeof b, "%s belongs to %s", MAPDEF[w->map].name, CREW[g.winner]), u.fit(T_TEXT, x + 40, y + 92, b, rgba(CREWCOL[g.winner]), 0, 560);
        // the number everything else ends in
        snprintf(b, sizeof b, "%.1f", warScoreOf()), u.text(T_TITLE, x + pw - 40, y + 18, b, GOLD, 1, true, 1.25f);
        u.fit(T_SMALL, x + pw - 40, y + 96, "WAR SCORE: worth this many soldiers", DIM, 1, pw - 660);
        static const char* const N[8] = { "Kills", "Deaths", "Head shots", "Points turned", "Bases taken", "Revives", "Vehicles destroyed", "Accuracy" };
        const float top_ = y + 146;
        u.text(T_HEAD, x + 40, top_, "YOU", GOLD), u.text(T_HEAD, x + 420, top_, "BEST ON THE FIELD", GOLD), u.text(T_HEAD, x + 860, top_, "MEDALS", GOLD);
        for (int i = 0; i < 8; i++) {
            const float yy = top_ + 46 + i * 36;
            if (i == 7) snprintf(b, sizeof b, "%d%%", q.shots ? tmin(100, q.hits * 100 / q.shots) : 0);
            else snprintf(b, sizeof b, "%d", g.tally[i]);
            u.text(T_TEXT, x + 40, yy, N[i], INK), u.text(T_TEXT, x + 370, yy, b, INK, 1);
        }
        int top[8], n = 0;
        for (size_t i = 0; i < g.f.size(); i++) {
            int k = n < 8 ? n++ : 7;
            if (k == 7 && n == 8 && i >= 8 && g.f[i].score <= g.f[top[7]].score) continue;
            for (top[k] = (int)i; k > 0 && g.f[top[k]].score > g.f[top[k - 1]].score; k--) std::swap(top[k], top[k - 1]);
        }
        for (int i = 0; i < n; i++) {
            const float yy = top_ + 46 + i * 36;
            const Fighter& e = g.f[top[i]];
            snprintf(b, sizeof b, "%d", (int)e.score);
            u.fit(T_TEXT, x + 420, yy, g.nameOf(top[i]), rgba(CREWCOL[e.crew]), 0, 290), u.text(T_TEXT, x + 810, yy, b, INK, 1);
        }
        int m_ = 0;
        for (int i = 0; i < MEDALS; i++) {
            if (!g.got[i]) continue;
            if (m_ < 5) medal(x + 882, top_ + 80 + m_ * 60, 17, g.got[i]), u.fit(T_TEXT, x + 916, top_ + 62 + m_ * 60, MEDAL[i].name, INK, 0, 230);
            m_++;
        }
        if (!m_) u.text(T_TEXT, x + 860, top_ + 46, "None this time", DIM);
        float yy = top_ + 352;
        u.rect(x + 40, yy, pw - 80, 2, LINE), yy += 18;
        const int gun = bestGun();
        if (gun >= 0) snprintf(b, sizeof b, "Best gun: %s, %d kills", GUN[gun].name, g.gunKills[gun]), u.fit(T_TEXT, x + 40, yy, b, INK, 0, pw - 80), yy += 36;
        if (g.turning[0]) snprintf(b, sizeof b, "What turned it: %s", g.turning), u.fit(T_TEXT, x + 40, yy, b, INK, 0, pw - 80), yy += 36;
        for (int c = 0; c < CREWS; c++) {
            const float bx = x + 40 + c * 370;
            u.rect(bx, yy + 10, 350, 4, rgba(CREWCOL[c]));
            long long kills = 0;
            for (int i = c * g.per; i < (c + 1) * g.per; i++) kills += g.f[i].kills;
            snprintf(b, sizeof b, "%d bases, %s kills", g.owned(c), num((int)kills)), u.fit(T_TEXT, bx, yy + 22, b, rgba(CREWCOL[c]), 0, 350);
        }
        yy += 74;
        if (warEnd) {
            snprintf(b, sizeof b, warEnd == 1 ? "YOU HAVE WON THE WHOLE WAR.  +%s CREDITS" : "YOUR ARMY HAS NO MAP LEFT. THE WAR IS LOST.  +%s CREDITS", num(warPay));
            u.fit(T_HEAD, u.W / 2, yy, b, warEnd == 1 ? GOLD : BAD, .5f, pw - 80);
        } else {
            snprintf(b, sizeof b, "Maps in this war: Halden %d, Verdant %d, Accord %d", mapsOf(0), mapsOf(1), mapsOf(2));
            u.fit(T_TEXT, u.W / 2, yy + 4, b, DIM, .5f, pw - 80);
        }
        { // what it has brought you
            const int r0 = rankOf(xp0), r1 = rankOf(cfg.xp);
            size_t k = snprintf(b, sizeof b, "You earned %s points and %s credits.", num(tmax(0, cfg.xp - xp0)), num(paid));
            if (r1 > r0) snprintf(b + k, sizeof b - k, " Rank %d, up from %d.", r1, r0);
            else if (r1 < RANKS) snprintf(b + k, sizeof b - k, " %s points to rank %d.", num(xpFor(r1 + 1) - cfg.xp), r1 + 1);
            u.fit(T_TEXT, u.W / 2, yy + 42, b, GOLD, .5f, pw - 80);
        }
        if (u.button(u.W / 2 - 230, y + ph - 92, 460, 68, "TO THE MAP OF THE WAR", true, GOLD, true)) bank(), save = true, title();
    }
    int recordPage = 0;
    void record() { // everything you ever did, in four pages
        veil(.84f);
        const float x = u.W / 2 - 610;
        char b[128];
        static const char* const P[4] = { "NUMBERS", "MEDALS", "PRESTIGE", "WARS" };
        for (int i = 0; i < 4; i++) if (u.button(x + i * 236, 112, 224, 50, P[i], true, GOLD, recordPage == i)) recordPage = i;
        if (u.button(x + 960, 112, 260, 50, playing ? "HALL: AFTER THE BATTLE" : "TROPHY HALL", !playing, FOAM)) { leaveFor(cfg.crew, 2); return; }
        if (recordPage == 2) { prestigePage(x, 186, 1220), finalPage(x, 504, 1220); poorText(); u.fit(T_SMALL, x, 712, playing ? "The +1% can only be moved between battles." : "Click a number to give it a prestige point. With none left a click takes its points back.", DIM, 0, 1220); return; }
        if (recordPage == 1) {
            int have = 0;
            for (int i = 0; i < MEDALS; i++) have += medalStep(i, cfg.counts);
            for (int i = 0; i < MEDALS; i++) {
                const int step = medalStep(i, cfg.counts), want = MEDAL[i].step[tmin(2, step)];
                const float cw = 400, bx = x + i % 3 * (cw + 10), by = 184 + i / 3 * 76;
                u.panel(bx, by, cw, 70, SEA), medal(bx + 34, by + 42, 17, step);
                u.fit(T_TEXT, bx + 68, by + 4, MEDAL[i].name, step ? INK : DIM, 0, cw - 80);
                medalText(b, sizeof b, i, want), u.fit(T_SMALL, bx + 68, by + 31, b, DIM, 0, cw - 84);
                u.bar(bx + 68, by + 58, cw - 84, 5, (float)cfg.counts[MEDAL[i].count] / want, GOLD);
            }
            snprintf(b, sizeof b, "%d of %d steps. Bronze %d, silver %s, gold %s credits.", have, MEDALS * 3, MEDALPAY[0], num(MEDALPAY[1]), num(MEDALPAY[2])), u.fit(T_SMALL, x + 820, 184 + 9 * 76 + 24, b, DIM, 0, 400);
            return;
        }
        if (recordPage == 3) {
            snprintf(b, sizeof b, "WAR %d    battles %d    %d h %02d min", cfg.warNo, cfg.warBattles, cfg.warMinutes / 60, cfg.warMinutes % 60);
            u.panel(x, 186, 1220, 70, SEA), u.text(T_HEAD, x + 28, 200, b, GOLD);
            u.panel(x, 272, 1220, 640, SEA);
            if (!cfg.warLogN) u.text(T_TEXT, x + 28, 296, "No war is over yet. It ends when only one army still holds a map.", DIM);
            for (int i = 0; i < cfg.warLogN; i++) {
                const int* L = &cfg.warLog[i * 4];
                const int a = L[0] >> 1 & 3, f1 = (L[0] >> 3 & 3) - 1, f2 = (L[0] >> 5 & 3) - 1;
                const float yy = 292 + i * 50;
                u.text(T_HEAD, x + 28, yy, L[0] & 1 ? "WON" : "LOST", L[0] & 1 ? GOLD : BAD), u.fit(T_TEXT, x + 140, yy + 5, CREW[a], rgba(CREWCOL[a]), 0, 230);
                snprintf(b, sizeof b, "%d h %02d min, %d battles, %d kills, %d deaths, WAR score %.1f", (L[1] >> 10) / 60, (L[1] >> 10) % 60, L[1] & 1023, L[2], L[3], (L[0] >> 8) / 100.0f), u.fit(T_TEXT, x + 390, yy + 5, b, INK, 0, 600);
                if (f1 >= 0) snprintf(b, sizeof b, "Out first: %s%s%s", CREW[f1], f2 >= 0 ? ", then " : "", f2 >= 0 ? CREW[f2] : ""), u.fit(T_SMALL, x + 1192, yy + 9, b, DIM, 1, 190);
            }
            return;
        }
        u.panel(x, 186, 1220, 84, SEA), rankBar(x + 28, 204, 1164);
        static const struct { const char* n; int c; } N[16] = { { "Kills", N_KILL }, { "Deaths", N_DEATH }, { "Head shots", N_HEAD }, { "Assists", N_ASSIST }, { "Points turned", N_POINT }, { "Bases taken", N_BASE }, { "Power cut", N_CUT }, { "People revived", N_REVIVE }, { "Vehicles destroyed", N_WRECK }, { "Aircraft shot down", N_AIR }, { "Vehicles stolen", N_STEAL }, { "Giants brought down", N_GIANT }, { "Supply trips", N_SUPPLY }, { "Battles fought", N_BATTLE }, { "Battles won", N_WIN }, { "Wars won", N_WAR } };
        u.panel(x, 290, 600, 620, SEA), u.panel(x + 620, 290, 600, 620, SEA);
        for (int i = 0; i < 16; i++) u.text(T_TEXT, x + 28, 304 + i * 33, N[i].n, INK), u.text(T_TEXT, x + 572, 304 + i * 33, num(cfg.counts[N[i].c]), GOLD, 1);
        snprintf(b, sizeof b, "%d h %02d min", cfg.minutes / 60, cfg.minutes % 60);
        u.text(T_TEXT, x + 28, 304 + 16 * 33, "Time at war", INK), u.text(T_TEXT, x + 572, 304 + 16 * 33, b, GOLD, 1);
        snprintf(b, sizeof b, "%.1f", cfg.score / 100.0f), u.text(T_TEXT, x + 28, 304 + 17 * 33, "WAR score, average of 50 battles", INK), u.text(T_TEXT, x + 572, 304 + 17 * 33, b, GOLD, 1);
        u.text(T_HEAD, x + 648, 306, "WHAT OPENS NEXT", GOLD);
        float y = 362;
        auto line = [&](const char* n, int want) {
            char s[24];
            snprintf(s, sizeof s, "RANK %d", want);
            if (y < 880) u.fit(T_TEXT, x + 648, y, n, INK, 0, 420), u.text(T_TEXT, x + 1192, y, s, GOLD, 1), y += 42;
        };
        for (int want = rankOf(cfg.xp) + 1; want <= RANKS; want++) {
            auto at = [&](int level) { return opensAt(level, cfg.prestige) == want; };
            for (int j = 0; j < JOBS; j++) if (at(jobLevel(j)) && !jobOpen(j)) line(TRADE[j].name, want);
            for (int k = JOBS; k < KINDS; k++) if (at(KINDLEVEL[k])) line(KIND[k].name, want);
            for (int k = 0; k < CRAFTS + 3; k++) { const int c = k < CRAFTS ? k : giantOf(cfg.crew, k - CRAFTS); if (at(CRAFT[c].level)) line(c < CRAFTS ? CRAFTTYPE[c] : craftName(c, cfg.crew), want); }
            for (int k = 0; k < GADGETS; k++) if (at(GADGET[k].level)) line(GADGET[k].name, want);
            for (int k = 0; k < GROUPS; k++) if (GROUPLEVEL[k] == want && !cfg.prestige) { snprintf(b, sizeof b, "COMMAND OF YOUR %s", GROUPNAME[k]); line(b, want); }
            for (int k = 0; k < CALLS; k++) if (at(CALL[k].rank)) line(CALL[k].name, want);
            if (paysLevel(want)) line("1,000 credits", want);
        }
        if (y < 363) u.text(T_TEXT, x + 648, y, "Everything is open.", INK);
    }
