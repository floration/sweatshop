// shop.inl - part of struct App: what is yours besides guns: classes, vehicles, gadgets, skins of soldiers and machines, and the prestiges.
    // ---- classes. Yours for good once they have opened; the versions of the other armies cost once
    int jobRank(int j) const { return opensAt(jobLevel(j), cfg.prestige) <= rankOf(cfg.xp); } // high enough for it?
    bool jobOwned(int j, int army) const { return jobLevel(j) <= 1 || (cfg.jobArmy[j] >> army & 1); }
    bool jobOpen(int j) const { return jobOwned(j, cfg.crew); }
    static int jobByRank(int i) {
        static int o[JOBS];
        static const bool made = [] {
            for (int k = 0; k < JOBS; k++) o[k] = k;
            std::stable_sort(o, o + JOBS, [](int a, int b) { return jobLevel(a) < jobLevel(b); });
            return true;
        }();
        (void)made;
        return o[i];
    }
    bool craftRank(int k) const { return opensAt(CRAFT[k].level, cfg.prestige) <= rankOf(cfg.xp); }
    bool craftOwned(int k, int army) const { return isGiant(k) || (cfg.craftArmy[k] >> army & 1); }
    bool craftOpen(int k) const { return craftRank(k) && craftOwned(k, cfg.crew); }
    void grantMore(int crew) { // your army's version of what your rank has opened is free, unless one of the three is yours already
        for (int j = 0; j < JOBS; j++) if (jobRank(j) && !cfg.jobArmy[j]) cfg.jobArmy[j] = 1 << crew, save = true;
        for (int k = 0; k < CRAFTS; k++) if (craftRank(k) && !cfg.craftArmy[k]) cfg.craftArmy[k] = 1 << crew, save = true;
    }
    bool fitsSlot(int j, int slot, int kind) const { // which guns may hang in which of the first three slots
        if (slot == SL_CLASS) return kind < KD_ROCKET && kind % KD_TUBED == j && carries(j, kind) == SL_CLASS;
        if (slot == SL_GUN && cfg.prestige >= 5 && kind < KD_ROCKET && kind % KD_TUBED == j) return kind != chosen(j, 0); // both guns of the class
        return carries(j, kind) == slot;
    }
    int wantGad(int j, int i) const { return cfg.gad[j][i] >= 0 ? cfg.gad[j][i] : i ? cfg.gad1 : cfg.gad0; }
    int gadOf(int j, int i) const { // what this class has on its belt
        const int k = wantGad(j, i);
        const bool can = k >= 0 && k < GADGETS && opensAt(GADGET[k].level, cfg.prestige) <= rankOf(cfg.xp);
        if (i) return cfg.prestige >= 1 && can && k != gadOf(j, 0) ? k : -1;
        return can ? k : (int)GD_FRAG;
    }
    void pickGad(int j, int k) {
        if (k == gadOf(j, 0)) return;
        if (cfg.prestige >= 1) cfg.gad[j][1] = gadOf(j, 0);
        cfg.gad[j][0] = k, save = true;
    }
    // ---- support: one kind, two from the first prestige on, all three from the fifth
    bool callRank(int k) const { return opensAt(CALL[k].rank, cfg.prestige) <= rankOf(cfg.xp); }
    int callOf(int i) const { // the first and the second you picked; what is not open yet is replaced by what is
        const int want = i ? cfg.call1 : cfg.call0, not_ = i ? callOf(0) : -1;
        if (want != not_ && callRank(want)) return want;
        for (int k : { B_SCAN, B_POD, B_SHELLS }) if (k != not_ && callRank(k)) return k;
        return -1;
    }
    int callBits() const {
        const int n = callsAt(cfg.prestige);
        int bits = 0;
        for (int k = 0; k < CALLS; k++) if (callRank(k) && (n >= CALLS || k == callOf(0) || (n > 1 && k == callOf(1)))) bits |= 1 << k;
        return bits;
    }
    void pickCall(int k) { // the one you picked longest ago makes room
        if (!callRank(k) || callBits() >> k & 1) return;
        cfg.call1 = callOf(0), cfg.call0 = k, save = true;
        if (!alive()) g.calls = callBits(); // not in the middle of a life, or you would have them all
    }
    int vpartOf(int kind, int part) const {
        int v = cfg.vparts[kind];
        while (part--) v /= 6;
        return v % 6;
    }
    void armMore() { // the rest of arm()
        for (int k = 0; k < MACHINES; k++) {
            for (int i = 0; i < VPARTS; i++) g.vlvl[k][i] = (u8)vpartOf(k, i);
            for (int a = 0; a < CREWS; a++) g.vskin[a][k] = (u8)(finalWorn(a, FC_VEHICLES) ? (int)LK_FINAL : wornIn(cfg.craftLook[a * MACHINES + k]));
        }
        for (int j = 0; j < JOBS; j++) g.jobSkin[j] = (u8)wornIn(cfg.jobLook[j]);
        for (int i = 0; i < PICKS; i++) g.perk[i] = cfg.perk[i];
        for (int i = 0; i < FINALS; i++) g.final_[i] = finalWorn(cfg.crew, i);
        for (int i = 0; i < MATES; i++) g.mateJob[i] = cfg.mates[i];
        g.prestige = cfg.prestige, g.command_ = cfg.prestige ? (int)GROUPS : g.levelled(), g.gad[0] = gadOf(job, 0), g.gad[1] = gadOf(job, 1), g.second = cfg.prestige >= 9 && jobOwned(cfg.second, cfg.crew) ? cfg.second : -1;
        if (!alive()) g.calls = callBits();
        g.gore =cfg.gore != 0, g.work = cfg.work % WORKS;
        memcpy(g.count, cfg.counts, sizeof g.count);
    }
    // ---- skins. One number each: bits 0 to 19 which are yours, from 20 the one that is worn, 25 the gun itself, 26 the gold one
    static bool hasIn(int word, int k) { return !k || (k < ALLLOOKS ? word >> k & 1 : k == LK_GOLD && (word >> 26 & 1)); }
    static int wornIn(int word) { const int k = word >> 20 & 31; return k < LOOKIDS && hasIn(word, k) ? k : 0; }
    void wearIn(int& word, int k) { word = (word & ~(31 << 20)) | k << 20, save = true; }
    bool finalHas(int army, int what) const { return cfg.finals >> (army * FINALS + what) & 1; }
    bool finalWorn(int army, int what) const { return finalHas(army, what) && (cfg.finalOn >> (army * FINALS + what) & 1); }
    int skinPanel(float rx, float y, float rw, const Look* special, int& word, int army, const char* only, const char* about) { // a click only shows one; nothing is paid before the button under the model
        const int now = trying >= 0 ? trying : wornIn(word);
        const Rgba hue = rgba(CREWCOL[army]);
        auto swatch = [&](int k, float x, float yy, float w_, float h) {
            const Look& L = k < LOOKS ? LOOK[k] : k < ALLLOOKS ? special[k - LOOKS] : GOLDLOOK;
            const bool on = now == k, hot = u.in(x, yy, w_, h), have = hasIn(word, k);
            u.panel(x, yy, w_, h, on ? hue * .9f : hot ? Rgba{ .24f, .36f, .38f, .97f } : SEA);
            auto show = [](vec3 c) { return Rgba{ sqrtf(c.x), sqrtf(c.y), sqrtf(c.z), 1 }; };
            u.rect(x + 9, yy + 9, 34, h - 18, { .02f, .03f, .03f, 1 }), u.rect(x + 11, yy + 11, 30, (h - 22) * .62f, show(k ? L.a : paintCol(army))), u.rect(x + 11, yy + 11 + (h - 22) * .62f, 30, (h - 22) * .38f, show(k ? L.b : V(.06f, .06f, .065f)));
            const Rgba ink = on ? Rgba{ .04f, .06f, .07f, 1 } : INK;
            const bool gold = k == LK_GOLD;
            u.fit(T_SMALL, x + 52, yy + h / 2 - 25, L.name, ink, 0, w_ - 60, !on);
            u.fit(T_SMALL, x + 52, yy + h / 2, wornIn(word) == k ? "WORN" : have ? "YOURS" : gold ? (cfg.goldLeft ? "A PRESTIGE PAID FOR IT" : "ONE WITH EVERY PRESTIGE") : num(lookCost(k)), on ? ink : have ? FOAM : gold ? (cfg.goldLeft ? GOLD : DIM * .8f) : cfg.credits >= lookCost(k) ? GOLD : DIM * .8f, 0, w_ - 60, !on);
            u.over = u.over || (hot && !on);
            if (hot && u.click) trying = k, u.click = false, u.heard = true;
        };
        const float cw = (rw - 16) / 3;
        for (int k = 0; k < LOOKS; k++) swatch(k, rx + k % 3 * (cw + 8), y + k / 3 * 70, cw, 62);
        float yy = y + 6 * 70 + 8;
        if (special) {
            u.text(T_TEXT, rx, yy, only, GOLD), yy += 34;
            for (int k = LOOKS; k < ALLLOOKS; k++) swatch(k, rx + (k - LOOKS) * (rw + 8) / 2, yy, (rw - 8) / 2, 66);
            yy += 78;
        }
        swatch(LK_GOLD, rx, yy, rw, 62), yy += 72;
        u.wrap(T_SMALL, rx, yy, rw, about, DIM);
        return now;
    }
    void skinButton(float mid, float yy, float bw, const Look* special, int& word, int now) {
        const char* name = now < LOOKS ? LOOK[now].name : now < ALLLOOKS ? special[now - LOOKS].name : "GOLD";
        char b[96];
        if (now == wornIn(word)) u.fit(T_HEAD, mid, yy + 20, "WORN NOW", FOAM, .5f, bw);
        else if (hasIn(word, now)) { if (u.button(mid - bw / 2, yy, bw, 74, "WEAR IT", true, GOLD)) wearIn(word, now), arm(); }
        else if (now == LK_GOLD) {
            if (cfg.goldLeft > 0) { if (u.button(mid - bw / 2, yy, bw, 74, "TAKE THE GOLD ONE", true, GOLD)) cfg.goldLeft--, word |= 1 << 26, wearIn(word, now), arm(); }
            else u.fit(T_HEAD, mid, yy + 20, "A PRESTIGE BRINGS ONE", DIM, .5f, bw);
        } else {
            snprintf(b, sizeof b, "BUY FOR %s CREDITS", num(lookCost(now)));
            const bool can = cfg.credits >= lookCost(now);
            const bool hit = u.button(mid - bw / 2, yy, bw, 74, b, can, GOLD) || (!can && u.in(mid - bw / 2, yy, bw, 74) && u.click);
            if (hit && pay(lookCost(now))) word |= 1 << now, wearIn(word, now), arm();
        }
        u.fit(T_TEXT, mid, yy + 86, name, INK, .5f, bw);
    }
    bool bigBuy(float mid, float yy, float bw, const char* what, int cost) { // one big button under the model
        char b[96];
        snprintf(b, sizeof b, "%s FOR %s CREDITS", what, num(cost));
        const bool can = cfg.credits >= cost;
        const float h = tmin(74.0f, u.H - 24 - yy);
        if (u.button(mid - bw / 2, yy, bw, h, b, can, GOLD)) return pay(cost);
        if (!can && u.in(mid - bw / 2, yy, bw, h) && u.click) u.click = false, pay(cost);
        return false;
    }
    void poorText() {
        char b[96];
        if (poorT > 0) snprintf(b, sizeof b, "%s credits short of that.", num(poor)), u.text(T_TEXT, EDGE, u.H - 56, b, BAD);
    }
    int listed(float x, float y, float w_, float step, int n, int now, const std::function<void(int, char*, size_t, const char*&, bool&, Rgba&)>& row) { // names one under the other, something short at the right end
        int hit = -1;
        for (int i = 0; i < n; i++) {
            char b[40] = "";
            const char* name = "";
            bool on = true;
            Rgba c = GOLD;
            row(i, b, sizeof b, name, on, c);
            const float yy = y + i * step;
            const bool sel = now == i, hot = u.in(x, yy, w_, step - 3);
            u.rect(x, yy, w_, step - 3, sel ? GOLD * .9f : hot ? Rgba{ .16f, .26f, .28f, .95f } : SEA);
            const Rgba ink = sel ? Rgba{ .04f, .06f, .07f, 1 } : on ? INK : DIM * .75f;
            u.fit(T_SMALL, x + 12, yy + (step - 3) / 2 - 11, name, ink, 0, w_ - 124, !sel), u.text(T_SMALL, x + w_ - 12, yy + (step - 3) / 2 - 11, b, sel ? ink : c, 1, !sel);
            u.over = u.over || (hot && !sel);
            if (hot && u.click) hit = i, u.click = false, u.heard = true;
        }
        return hit;
    }
    // ---- what a class can do, in the same words everywhere: LOADOUT, the deploy screen, and for a moment after you deploy as it
    float waitOf(int j, int army) const { return TRADE[j].wait * ARMY[army].wait / ((g.ups[U_FUEL] ? 1.33f : 1) * g.pk(PK_WAIT)); }
    void powerText(int j, int army, char* s, size_t n) const { snprintf(s, n, TRADE[j].ptext, TRADE[j].last * ARMY[army].last); }
    void powerTimes(int j, int army, char* s, size_t n) const {
        if (TRADE[j].last > 0) snprintf(s, n, "Lasts %.3g s, ready %.3g s after you press it", TRADE[j].last * ARMY[army].last, waitOf(j, army));
        else snprintf(s, n, "Ready again after %.3g s", waitOf(j, army));
    }
    const char* alsoKey(int j) const { return key(j == J_JUMP ? KB_JUMP : j == J_SABO ? KB_USE : KB_GUN4); }
    float keyCap(float x, float y, float h, const char* t, Rgba c) { // a key, to be seen as one. Returns how wide it came out
        const int st = h > 40 ? T_HEAD : T_SMALL;
        const float w_ = clampf(u.width(st, t) + h * .5f, h, h * 2.4f);
        u.rect(x, y, w_, h, c), u.rect(x, y + h - 4, w_, 4, { 0, 0, 0, .35f * c.a });
        u.fit(st, x + w_ / 2, y + (h - u.l->line[st] / u.s) / 2 - 1, t, { .04f, .06f, .07f, c.a }, .5f, w_ - 8, false);
        return w_;
    }
    void powerCard(float x, float y, float w_, int j, int army, bool also) { // 100 high
        const Trade& T = TRADE[j];
        char s[240];
        u.panel(x, y, w_, 100, SEA);
        const float tx = x + 38 + tmax(52.0f, keyCap(x + 18, y + 22, 52, also ? alsoKey(j) : key(KB_POWER), also ? FOAM : GOLD)), tw = x + w_ - 18 - tx;
        const float nw = u.text(T_TEXT, tx, y + 8, also ? T.also : T.power, also ? FOAM : GOLD);
        if (also) { // two lines; what an upgrade adds to it stands beside the name
            snprintf(s, sizeof s, T.atext, key(KB_WORK)), u.wrap(T_SMALL, tx, y + 40, tw, s, INK);
            const char* more = hasTool(j) && g.ups[U_TOOL] ? "BETTER TOOL: x1.5" : j == J_JUMP && g.ups[U_FUEL] ? "SPARE CELLS: x1.33" : "";
            u.fit(T_SMALL, x + w_ - 18, y + 11, more, DIM, 1, tw - nw - 24);
            return;
        }
        powerTimes(j, army, s, sizeof s), u.fit(T_SMALL, x + w_ - 18, y + 11, s, DIM, 1, tw - nw - 24);
        powerText(j, army, s, sizeof s), u.fit(T_SMALL, tx, y + 40, s, INK, 0, tw), u.fit(T_SMALL, tx, y + 66, T.how, DIM, 0, tw);
    }
    // ---- LOADOUT: the ten classes
    int bunk = J_RIFLE, hangar = 0, hangarArmy = -1;
    void gearPanel(float rx, float y, float rw) { // what the class in `bunk` carries whenever you deploy as it. The deploy screen shows and changes the same picks
        const Rgba hue = rgba(CREWCOL[cfg.crew]);
        const float cw = (rw - 16) / 3, ch = 54;
        char b[160], about[160] = "";
        auto head = [&](const char* t, const char* more = "") { u.text(T_TEXT, rx, y, t, GOLD), u.fit(T_SMALL, rx + rw, y + 3, more, DIM, 1, rw - 210), y += 31; };
        auto tile = [&](int n, const char* name, const char* low, bool on, bool can, Rgba c) { // true when it was clicked
            const float x = rx + n % 3 * (cw + 8), yy = y + n / 3 * (ch + 8);
            const bool hot = u.in(x, yy, cw, ch);
            u.panel(x, yy, cw, ch, on ? hue * .9f : hot && can ? Rgba{ .24f, .36f, .38f, .97f } : SEA);
            const Rgba dark = { .04f, .06f, .07f, 1 };
            u.fit(T_SMALL, x + 12, yy + 5, name, on ? dark : can ? INK : DIM * .75f, 0, cw - 20, !on), u.fit(T_SMALL, x + 12, yy + 27, low, on ? dark : c, 0, cw - 20, !on);
            u.over = u.over || (hot && can && !on);
            if (!hot || !u.click) return false;
            u.click = false;
            if (can) u.heard = true;
            else g.tell(S_NO, .5f);
            return can;
        };
        auto over = [&](int n) { return u.in(rx + n % 3 * (cw + 8), y + n / 3 * (ch + 8), cw, ch); };
        static const char* const SLOT[3] = { "CLASS WEAPON", "SECOND WEAPON", "PISTOL" };
        for (int slot = 0; slot < 3; slot++) {
            head(SLOT[slot]);
            int n = 0;
            for (int i = 0; i < KINDS && n < 3; i++) {
                const int kind = byRank(i), id = kind * 3 + cfg.crew;
                if (!fitsSlot(bunk, slot, kind)) continue;
                const bool open = opened(kind), may = open && owns(id), on = chosen(bunk, slot) == kind;
                if (!open) snprintf(b, sizeof b, "RANK %d", opensAt(KINDLEVEL[kind], cfg.prestige));
                else snprintf(b, sizeof b, "%s", on ? "PICKED" : may ? "YOURS" : num(UNLOCK));
                if (over(n)) {
                    const size_t k = snprintf(about, sizeof about, "%s: ", GUN[G_KIT0 + id].name);
                    about_(about + k, sizeof about - k, G_KIT0 + id);
                }
                if (tile(n++, KIND[kind].name, b, on, open, may ? FOAM : open ? GOLD : DIM * .75f)) {
                    if (may) cfg.with[bunk][slot] = kind, save = true;
                    else { back = PG_BARRACKS, page = PG_UPGRADES, lay(kind, cfg.crew); return; } // open, but this army's own has to be bought
                }
            }
            y += ch + 10;
        }
        head("GADGET", cfg.prestige ? "Two of them" : "");
        for (int i = 0; i < GADGETS; i++) {
            const bool can = opensAt(GADGET[i].level, cfg.prestige) <= rankOf(cfg.xp), one = gadOf(bunk, 0) == i, two = gadOf(bunk, 1) == i;
            if (!can) snprintf(b, sizeof b, "RANK %d", opensAt(GADGET[i].level, cfg.prestige));
            else if (one || two) snprintf(b, sizeof b, "PICKED, KEY %s", key(one ? KB_NADE : KB_NADE2));
            else snprintf(b, sizeof b, "YOURS");
            if (over(i)) snprintf(about, sizeof about, "%s", GADGET[i].text);
            if (tile(i, GADGET[i].name, b, one || two, can, can ? FOAM : DIM * .75f)) pickGad(bunk, i);
        }
        y += 2 * ch + 18;
        const int n = callsAt(cfg.prestige), bits = callBits();
        head("SUPPORT", n == 1 ? "All classes. Pick 1" : n == 2 ? "All classes. Pick 2" : "You have all 3");
        for (int i = 0; i < CALLS; i++) {
            const int k = i == 0 ? B_SCAN : i == 1 ? B_POD : B_SHELLS; // as they open
            const bool can = callRank(k), on = bits >> k & 1;
            if (!can) snprintf(b, sizeof b, "RANK %d", opensAt(CALL[k].rank, cfg.prestige));
            else snprintf(b, sizeof b, "%s", on ? "PICKED" : "YOURS");
            if (over(i)) snprintf(about, sizeof about, "%s. %d supply", CALL[k].text, CALL[k].cost);
            if (tile(i, CALL[k].name, b, on, can, can ? FOAM : DIM * .75f)) pickCall(k);
        }
        y += ch + 14;
        u.wrap(T_SMALL, rx, y, rw, about[0] ? about : playing && alive() ? "Counts from the next time you deploy." : "You deploy with these until you pick others, here or on the deploy screen.", about[0] ? INK : DIM);
    }
    void barracks() {
        const float W = u.W, lw = 330, rw = 500, rx = W - EDGE - rw, mx = EDGE + lw + 30, mw = rx - 30 - mx, y = 116, mid = mx + mw / 2;
        grant(cfg.crew), arm();
        char b[160];
        int at = 0;
        for (int i = 0; i < JOBS; i++) if (jobByRank(i) == bunk) at = i;
        const int hit = listed(EDGE, y, lw, 44, JOBS, at, [&](int i, char* s, size_t n, const char*& name, bool& on, Rgba& c) {
            const int j = jobByRank(i);
            name = TRADE[j].name, on = jobOpen(j), c = jobRank(j) ? GOLD : DIM * .75f;
            if (on) return;
            if (jobRank(j)) snprintf(s, n, "%s", num(CLASSCOST));
            else snprintf(s, n, "RANK %d", opensAt(jobLevel(j), cfg.prestige));
        });
        if (hit >= 0) bunk = jobByRank(hit), trying = -1;
        float ly = y + JOBS * 44 + 14;
        if (cfg.prestige >= 3) { // the third prestige: who comes along
            u.text(T_TEXT, EDGE, ly, "YOUR FIRETEAM", GOLD), ly += 32;
            for (int i = 0; i < MATES; i++, ly += 34)
                if (cell(EDGE, ly, lw, 30, TRADE[cfg.mates[i]].name, false)) { do cfg.mates[i] = (cfg.mates[i] + 1) % JOBS; while (!jobOwned(cfg.mates[i], cfg.crew)); save = true; }
        }
        if (cfg.prestige >= 9) { // the ninth: an ability that is not yours
            ly += 8, u.text(T_TEXT, EDGE, ly, "SECOND ABILITY", GOLD), ly += 32;
            snprintf(b, sizeof b, "%s", TRADE[cfg.second].power);
            if (cell(EDGE, ly, lw, 30, b, false)) { int n = 0; do cfg.second = (cfg.second + 1) % JOBS; while ((!Game::lends(cfg.second) || !jobOwned(cfg.second, cfg.crew)) && ++n < JOBS); save = true; }
            ly += 34, u.wrap(T_SMALL, EDGE, ly, lw, "Press the ability key again while your own is not ready.", DIM);
        }
        poorText();
        const Trade& T = TRADE[bunk];
        const Army& A = ARMY[cfg.crew];
        u.fit(T_TITLE, mid, y, T.name, INK, .5f, mw), u.fit(T_TEXT, mid, y + 64, T.text, DIM, .5f, mw);
        snprintf(b, sizeof b, "%s: %.0f health, speed x%.3g", CREW[cfg.crew], 100 * A.hp, A.speed * (bunk == J_HEAVY || bunk == J_SHIELD ? .94f : 1)), u.fit(T_SMALL, mid, y + 96, b, DIM, .5f, mw);
        const float bw = tmin(460.0f, mw), yy = benchPage ? u.H - 250 : u.H - 82;
        if (!benchPage) { // what this class can do, under the soldier
            const float two = T.also ? 108.0f : 0;
            powerCard(mx, yy - 110 - two, mw, bunk, cfg.crew, false);
            if (T.also) powerCard(mx, yy - 110, mw, bunk, cfg.crew, true);
        }
        int& word = cfg.jobLook[bunk];
        const bool own = jobOpen(bunk);
        for (int i = 0; i < 2; i++)
            if (u.button(rx + i * (rw + 8) / 2, y, (rw - 8) / 2, 44, i ? "SKINS" : "GEAR", true, GOLD, benchPage == i)) benchPage = i, trying = -1;
        int now = 0;
        if (benchPage) now = skinPanel(rx, y + 58, rw, JOBSPECIAL[bunk], word, cfg.crew, "ONLY FOR THIS CLASS", "Your armor in any of the three armies. Skins change nothing but the looks.");
        else gearPanel(rx, y + 58, rw);
        if (!own) {
            if (!jobRank(bunk)) snprintf(b, sizeof b, "OPENS AT RANK %d", opensAt(jobLevel(bunk), cfg.prestige)), u.text(T_HEAD, mid, yy + 2, b, GOLD, .5f), u.fit(T_SMALL, mid, yy + 46,"For the army you fight for then it is free, and it stays open after a prestige.", DIM, .5f, mw);
            else if (bigBuy(mid, yy, bw, "BUY THIS CLASS", CLASSCOST)) cfg.jobArmy[bunk] |= 1 << cfg.crew, arm();
            return;
        }
        if (benchPage) skinButton(mid, yy, bw, JOBSPECIAL[bunk], word, now);
        else if (cfg.job == bunk) u.fit(T_HEAD, mid, yy + 10, "YOU START AS THIS CLASS", FOAM, .5f, bw);
        else if (u.button(mid - bw / 2, yy, bw, 58,"START AS THIS CLASS", true, GOLD)) {
            cfg.job = bunk, save = true;
            if (g.tutor < 0 && !alive()) job = bunk;
        }
    }
    // ---- GARAGE: nine vehicles and three giants, in the version of each army
    void garage() {
        const float W = u.W, lw = 330, rw = 500, rx = W - EDGE - rw, mx = EDGE + lw + 30, mw = rx - 30 - mx, y = 116, mid = mx + mw / 2;
        grant(cfg.crew), arm();
        if (hangarArmy < 0) hangarArmy = cfg.crew;
        static const char* const WHOSE[3] = { "HALDEN", "VERDANT", "ACCORD" };
        for (int a = 0; a < 3; a++)
            if (cell(EDGE + a * (lw + 6) / 3, y, (lw - 12) / 3, 36, WHOSE[a], hangarArmy == a, rgba(CREWCOL[a]))) hangarArmy = a, trying = -1;
        const int rows = CRAFTS + 3;
        const int hit = listed(EDGE, y + 46, lw, 44, rows, hangar, [&](int i, char* s, size_t n, const char*& name, bool& on, Rgba& c) {
            const int k = i < CRAFTS ? i : giantOf(hangarArmy, i - CRAFTS);
            name = k < CRAFTS ? CRAFTTYPE[k] : craftName(k, hangarArmy), on = craftRank(k) && craftOwned(k, hangarArmy), c = craftRank(k) ? GOLD : DIM * .75f;
            int sum = 0;
            for (int p = 0; p < VPARTS; p++) sum += vpartOf(k, p);
            if (!craftRank(k)) snprintf(s, n, "RANK %d", opensAt(CRAFT[k].level, cfg.prestige));
            else if (!on) snprintf(s, n, "%s", num(CRAFTCOST));
            else if (sum) snprintf(s, n, "+%d", sum), c = FOAM;
        });
        if (hit >= 0) hangar = hit, trying = -1;
        poorText();
        const int k = hangar < CRAFTS ? hangar : giantOf(hangarArmy, hangar - CRAFTS);
        const Craft& K = CRAFT[k];
        const Army& A = ARMY[hangarArmy];
        const bool open = craftRank(k), own = open && craftOwned(k, hangarArmy);
        for (int i = 0; i < 2; i++)
            if (u.button(rx + i * (rw + 8) / 2, y, (rw - 8) / 2, 44, i ? "SKINS" : "PARTS", true, GOLD, benchPage == i)) benchPage = i, trying = -1;
        char b[160];
        u.fit(T_TITLE, mid, y, craftName(k, hangarArmy), INK, .5f, mw), u.fit(T_TEXT, mid, y + 64, K.text, DIM, .5f, mw);
        snprintf(b, sizeof b, "%s health, %.0f km/h, %d seat%s. Costs a base %d supply", num((int)(K.hp * (isGiant(k) ? 1 : A.hp) * (1 + VPART[V_ARMOR].step * vpartOf(k, V_ARMOR)))), K.speed * (isGiant(k) ? 1 : A.speed) * (1 + VPART[V_ENGINE].step * vpartOf(k, V_ENGINE)) * 3.6f, K.seats, K.seats == 1 ? "" : "s", (int)K.cost);
        u.fit(T_TEXT, mid, y + 94, b, GOLD, .5f, mw);
        const float bw = tmin(460.0f, mw), yy = u.H - 250;
        if (!own) {
            if (!open) snprintf(b, sizeof b, "OPENS AT RANK %d", opensAt(K.level, cfg.prestige)), u.text(T_HEAD, mid, yy + 20, b, GOLD, .5f), u.fit(T_TEXT, mid, yy + 86, "The version of the army you fight for then is free.", DIM, .5f, mw);
            else if (bigBuy(mid, yy, bw, "BUY THIS VERSION", CRAFTCOST)) cfg.craftArmy[k] |= 1 << hangarArmy, arm();
        }
        if (benchPage) {
            const Look* special = k < CRAFTS ? CRAFTSPECIAL[k] : 0;
            int& word = cfg.craftLook[hangarArmy * MACHINES + k];
            const int now = skinPanel(rx, y + 58, rw, special, word, hangarArmy, "ONLY FOR THIS VEHICLE", "For every one of these you call or drive out yourself.");
            if (own) skinButton(mid, yy, bw, special, word, now);
            return;
        }
        for (int i = 0; i < VPARTS; i++) { // its five parts: for all three versions at once
            const int lv = vpartOf(k, i);
            const float py = y + 58 + i * 128;
            const bool can = i == V_GUN ? K.gun >= 0 : i == V_GUN2 ? K.gun2 >= 0 : true;
            u.panel(rx, py, rw, 118, SEA);
            u.text(T_HEAD, rx + 24, py + 10, i == V_OWN ? K.part : VPART[i].name, can ? INK : DIM * .6f);
            if (!can) { u.text(T_TEXT, rx + 24, py + 50, "It has none.", DIM * .7f); continue; }
            static const char* const WHAT[VPARTS] = { "Damage", "Damage", "Health", "Speed and power", "Effect" };
            snprintf(b, sizeof b, "%s x%.2f", WHAT[i], 1 + VPART[i].step * lv);
            const float tx = rx + 24 + u.text(T_SMALL, rx + 24, py + 52, b, lv ? FOAM : DIM);
            if (lv < 5) snprintf(b, sizeof b, "x%.2f", 1 + VPART[i].step * (lv + 1)), u.tri(tx + 10, py + 59, tx + 10, py + 71, tx + 19, py + 65, GOLD), u.text(T_SMALL, tx + 28, py + 52, b, GOLD);
            for (int q = 0; q < 5; q++) u.rect(rx + 24 + q * 62, py + 101, 56, 7, q < lv ? FOAM : Rgba{ .20f, .26f, .28f, 1 });
            if (lv >= 5) { u.text(T_HEAD, rx + rw - 24, py + 30, "MAX", FOAM, 1); continue; }
            const int cost_ = vpartCost(k, lv);
            if (!open) u.text(T_HEAD, rx + rw - 24, py + 30, num(cost_), DIM * .7f, 1);
            else if (price(rx + rw - 24 - 120, py + 22, 120, 52, cost_)) {
                int one = 1;
                for (int q = 0; q < i; q++) one *= 6;
                cfg.vparts[k] += one, arm();
            }
        }
    }
    void onShow(Stage& st) { // the soldier or the machine in front of the camera
        View& v = f.view;
        const bool men_ = page == PG_BARRACKS;
        const int army_ = men_ ? cfg.crew : tmax(0, hangarArmy), k = hangar < CRAFTS ? hangar : giantOf(army_, hangar - CRAFTS);
        const Craft& K = CRAFT[k];
        const float x0 = EDGE + 330 + 30, x1 = u.W - EDGE - 500 - 30, cx = (x0 + x1) / u.W - 1, cy = 2 * (men_ ? 530.0f : 500.0f) / u.H - 1;
        const float size = men_ ? 2.5f : tmax(K.half.z * 2.5f, K.half.y * 3.0f);
        v.tx = .36f, v.ty = v.tx * v.h / v.w, v.zn = men_ ? .05f : .3f, v.zf = 600;
        const float D = size * u.W / (men_ ? 620 : x1 - x0) / (2 * v.tx) * (men_ ? 1.0f : 1.28f);
        v.f = aimDir(PI + .5f + .6f * sinf(time * .35f), men_ ? -.06f : -.20f), v.r = norm(cross(v.f, V(0, 1, 0))), v.u = cross(v.r, v.f);
        const vec3 c = V(0, men_ ? .95f : isAir(k) ? 0 : K.half.y, 0);
        v.cam = c - v.f * D - v.r * (cx * v.tx * D) + v.u * (cy * v.ty * D);
        f.shape = 3, f.sun = norm(v.r * -.35f + V(0, .75f, 0) - v.f * .6f), f.sunCol = V(1.35f, 1.25f, 1.12f);
        st.list = v.hands;
        const int look_ = trying >= 0 ? trying : wornIn(men_ ? cfg.jobLook[bunk] : cfg.craftLook[army_ * MACHINES + k]);
        if (men_) {
            Fighter q;
            q.alive = true, q.crew = army_, q.job = bunk, q.hp = 100;
            st.armor = bitsOf(anyLook(JOBSPECIAL[bunk], look_, army_));
            const int gun = G_KIT0 + chosen(bunk, 0) * 3 + army_;
            st.fighter(q, V(0, 0, 0), 0, GUN[gun].mesh, 0), st.armor = 0;
        } else {
            Machine o;
            o.alive = true, o.kind = k, o.crew = o.make = army_, o.skin = (u8)look_, o.power = 1, o.driver = 0, o.hp = K.hp, o.aim = V(0, K.half.y, 200);
            for (float& p : o.part) p = 1;
            st.machine(o, V(0, 0, 0), 0);
        }
    }
    // ---- the prestige: back to rank 1, and something for good
    void prestige() {
        if (rankOf(cfg.xp) < RANKS || cfg.prestige >= PRESTIGES) return;
        cfg.prestige++, cfg.goldLeft++, cfg.xp = 0, cfg.credits = 0, cfg.ups = cfg.parts = cfg.sight = cfg.barrel = cfg.pierce = 0;
        for (int& v : cfg.arms) v = 0;
        for (int& v : cfg.vparts) v = 0;
        g.xp = 0, g.credits = 0, save = true, g.tell(S_WIN, 1);
        if (playing) title();
        arm();
    }
    int perksSpent() const { int n = 0; for (int p : cfg.perk) n += p; return n; }
    void prestigePage(float x, float y, float w_) {
        char b[128];
        u.panel(x, y, w_, 300, SEA);
        snprintf(b, sizeof b, cfg.prestige ? "PRESTIGE %d" : "PRESTIGE", cfg.prestige), u.text(T_HEAD, x + 28, y + 16, b, GOLD);
        const bool can = rankOf(cfg.xp) >= RANKS && cfg.prestige < PRESTIGES;
        const int next = tmin(PRESTIGES - 1, cfg.prestige);
        if (cfg.prestige < PRESTIGES) snprintf(b, sizeof b, "Next: %s. %s.", REWARD[next].name, REWARD[next].text);
        else snprintf(b, sizeof b, "All ten are yours.");
        u.fit(T_TEXT, x + 28, y + 62, b, INK, 0, w_ - 56);
        u.wrap(T_SMALL, x + 28, y + 98, w_ - 340, "At rank 50 you may begin again at rank 1. Rank, credits and all upgrades go. Classes, skins, command and what you paid to open stay. You get a gold skin, +1% on a number of your choice, smarter bots, and everything opens 1/8 sooner.", DIM);
        const bool on = sure == 7 && sureT > 0;
        if (u.button(x + w_ - 290, y + 96, 262, 64, on ? "SURE? CLICK AGAIN" : can ? "BEGIN AGAIN" : "FROM RANK 50 ON", can, GOLD, on)) { if (on) sureT = 0, prestige(); else sure = 7, sureT = 4; }
        const int left = cfg.prestige - perksSpent();
        snprintf(b, sizeof b, left > 0 ? "%d to give: +1%% each" : "+1%% for every prestige", left), u.text(T_SMALL, x + 28, y + 190, b, left > 0 ? GOLD : DIM);
        for (int i = 0; i < PICKS; i++) {
            const float bw = (w_ - 56 - 4 * 8) / 5, bx = x + 28 + i % 5 * (bw + 8), by = y + 216 + i / 5 * 38;
            snprintf(b, sizeof b, "%s +%d%%", PICKNAME[i], cfg.perk[i]);
            if (cell(bx, by, bw, 34, b, cfg.perk[i] > 0) && !playing) {
                if (left > 0) cfg.perk[i]++, save = true;
                else if (cfg.perk[i]) cfg.perk[i] = 0, save = true; // taken back, to be given to something else
            }
        }
    }
    void finalPage(float x, float y, float w_) { // the last thing credits are for
        char b[96];
        u.panel(x, y, w_, 190, SEA), u.text(T_HEAD, x + 28, y + 14, "FINAL SKINS", GOLD);
        snprintf(b, sizeof b, "%s credits each", num(FINALCOST)), u.text(T_SMALL, x + w_ - 28, y + 24, b, DIM, 1);
        for (int a = 0; a < CREWS; a++) {
            const float yy = y + 62 + a * 40, bw = (w_ - 56 - 210 - 24) / 4;
            u.fit(T_TEXT, x + 28, yy + 2, FINALNAME[a], rgba(CREWCOL[a]), 0, 200);
            for (int i = 0; i < FINALS; i++) {
                const bool have = finalHas(a, i), on = finalWorn(a, i);
                const int id = 20 + a * FINALS + i; // that much money asks first
                const bool asked = sure == id && sureT > 0;
                if (!cell(x + 28 + 210 + i * (bw + 8), yy, bw, 34, asked ? "SURE? CLICK AGAIN" : FINALKIND[i], on || asked, have ? FOAM : GOLD)) continue;
                if (!have && !asked && cfg.credits >= FINALCOST) { sure = id, sureT = 4; continue; }
                sureT = 0;
                const int bit = 1 << (a * FINALS + i);
                if (have) cfg.finalOn ^= bit, save = true;
                else if (pay(FINALCOST)) cfg.finals |= bit, cfg.finalOn |= bit;
                arm();
            }
        }
    }
