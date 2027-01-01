// campaign.inl - part of struct App: the war over all ten maps. The one you are on runs in full; the others are numbers, and every ten seconds their
// fights are worked out from who holds what. cfg.warHold: two bits for every base (0 nobody, else the army plus 1), bits 26 and 27 whose map it is, 28 it is fought over.
    World plans[MAPS]; // only where the bases lie and which are neighbors
    bool planned = false;
    const World& sketch(int m) {
        if (!planned) {
            for (int k = 0; k < MAPS; k++) plans[k].map = k, plans[k].plan();
            planned = true;
        }
        return plans[m];
    }
    u32 warDice = 20261231;
    float warT = 0;            // since the other maps were worked out
    int target = MAP_1;        // the map that is picked on the page of the war
    bool counted = false, hall = false;
    int warEnd = 0, warPay = 0;           // for the report: 1 this battle won the war, 2 lost it
    int warNote = 0;                      // the same for the title, when the war was decided on the other maps and you left
    int baseOf(int m, int i) const { return (cfg.warHold[m] >> i * 2 & 3) - 1; }
    void setBase(int m, int i, int c) { cfg.warHold[m] = (cfg.warHold[m] & ~(3 << i * 2)) | (c + 1) << i * 2; }
    int ownerOf(int m) const { return (cfg.warHold[m] >> 26 & 3) - 1; }
    bool fought(int m) const { return cfg.warHold[m] >> 28 & 1; }
    int mapsOf(int c) const {
        int n = 0;
        for (int m = 0; m < MAPS; m++) n += ownerOf(m) == c;
        return n;
    }
    bool outOf(int c) const { return mapsOf(c) == 0; }
    bool canAttack(int c, int m) const { // a map next to one of yours. A strange home needs both maps of the ring beside it
        const int own = ownerOf(m);
        if (own == c || outOf(c)) return false;
        if (own < 0) return true;
        int near_ = 0, mine = 0;
        for (const auto& l : MAPLINK) {
            const int o = l[0] == m ? l[1] : l[1] == m ? l[0] : -1;
            if (o >= 0) near_++, mine += ownerOf(o) == c;
        }
        return m < 3 && m != c ? mine == near_ : mine > 0;
    }
    bool canFight(int c, int m) const { return ownerOf(m) == c ? fought(m) : canAttack(c, m); }
    void settle(int m, int c) { // the whole map is theirs, and it is quiet there for a while
        cfg.warHold[m] = (c + 1) << 26;
        for (int i = 0; i < basesOn(m); i++) setBase(m, i, c);
    }
    void openUp(int m) { // a battle begins: what lies near the landings belongs to those who came
        const World& p = sketch(m);
        const int own = ownerOf(m), n = p.bases;
        cfg.warHold[m] |= 1 << 28;
        if (m < 3) return; // at home everything is held, and has to be taken base by base
        int left = own < 0 ? 9 : n - 6;
        for (int turn = 0, idle = 0; left > 0 && idle < 3; turn = (turn + 1) % 3) {
            if (turn == own || !canAttack(turn, m)) { idle++; continue; }
            int best = -1;
            const vec3 from = p.site[p.bases + turn].p;
            for (int i = 0; i < n; i++)
                if (baseOf(m, i) == own && p.site[i].kind != K_PLUG && (best < 0 || flat(p.site[i].p - from) < flat(p.site[best].p - from))) best = i;
            if (best < 0) break;
            setBase(m, best, turn), left--, idle = 0;
        }
    }
    void newWar() {
        for (int m = 0; m < MAPS; m++) cfg.warHold[m] = 0;
        for (int c = 0; c < CREWS; c++) settle(c, c);
        for (int m = 3; m < MAPS; m++) openUp(m);
        cfg.started = 1, cfg.warScore = cfg.warBattles = cfg.warMinutes = cfg.warKills = cfg.warDeaths = cfg.warFell = 0, save = true;
    }
    bool reaches(int m, int c, int i) const { // as Game::reach, on paper
        const World& p = plans[m];
        const int keep = m < 3 ? ownerOf(m) : -1;
        if (p.site[i].kind == K_HOME)
            for (int k = 1; k < p.bases; k++) if (baseOf(m, k) == keep && c != keep) return false;
        if (p.site[i].kind == K_PLUG) {
            int n = 0;
            for (int k = 1; k <= 6; k++) n += baseOf(m, k) == c;
            return n >= 3;
        }
        if (keep >= 0 && c == m && keep != c) for (int k : p.site[0].link) if (k == i) return true;
        for (int k : p.site[i].link) if (k < p.bases ? baseOf(m, k) == c : k - p.bases == c) return true;
        return false;
    }
    int armies() const {
        int n = 0;
        for (int c = 0; c < CREWS; c++) n += !outOf(c);
        return n;
    }
    float power(int c, int m) const { // how hard an army pushes here. While all three live the weaker two go after the leader; of two, the stronger gets stronger
        int held = 0;
        for (int i = 0; i < basesOn(m); i++) held += baseOf(m, i) == c;
        const int maps = mapsOf(c);
        const float late = tmin(1.7f, cfg.warScore / 3500.0f); // the longer a war lasts, the more it tips toward whoever is ahead
        const float k = (1 + .09f * maps + .05f * held) * (ownerOf(c) == c ? 1 : .6f) * (m < 3 && ownerOf(m) == c ? 1.30f - .25f * late : 1) * expf(late * late * .17f * (maps - 10.0f / tmax(1, armies())));
        return armies() > 2 ? k * (maps > 4 && late < .7f ? .85f : 1) : k * (.7f + .09f * maps);
    }
    void warStep(int skip) { // ten seconds on every other map
        cfg.warScore++;
        for (int m = 0; m < MAPS; m++) {
            if (m == skip) continue;
            const World& p = sketch(m);
            const int own = ownerOf(m);
            if (!fought(m)) {
                for (int c = 0; c < CREWS; c++)
                    if (c != own && canAttack(c, m) && rnd01(warDice) < 1 / 70.0f) {
                        openUp(m);
                        if (playing && own == cfg.crew) g.announce(c, "%s IS UNDER ATTACK", MAPDEF[m].name);
                        break;
                    }
                continue;
            }
            if (rnd01(warDice) > .14f) continue; // a base falls about every 70 seconds
            struct { int i, c; float k; } way[64];
            int n = 0;
            float all = 0;
            for (int i = 0; i < p.bases; i++)
                for (int c = 0; c < CREWS; c++) {
                    const int had = baseOf(m, i);
                    if (had == c || n >= 64 || outOf(c) || !(c == own || canAttack(c, m)) || !reaches(m, c, i)) continue;
                    const float k = had < 0 ? 1.4f : powf(power(c, m) / power(had, m), 2.5f);
                    way[n++] = { i, c, k }, all += k;
                }
            if (!n) {
                if (own >= 0) settle(m, own);
                continue;
            }
            float x = rnd01(warDice) * all;
            int at = 0;
            while (at < n - 1 && (x -= way[at].k) > 0) at++;
            setBase(m, way[at].i, way[at].c);
            const int c = way[at].c, design = MAPDEF[m].design;
            int held = 0;
            for (int i = 0; i < p.bases; i++) held += baseOf(m, i) == c;
            bool won = design == D_HOME ? c != own && way[at].i == 0 : design == D_CORE ? baseOf(m, 0) == c && held >= 5 && rnd01(warDice) < .4f : held >= WIN;
            if (design == D_HOME && c == own && held == p.bases) won = true;
            if (!won) continue;
            settle(m, c);
            if (playing && c != own) g.announce(c, "%s HAS TAKEN %s", CREW[c], MAPDEF[m].name);
            fallen();
        }
    }
    void fallen() { // who is out, in the order they went: two bits each
        for (int c = 0; c < CREWS; c++) {
            if (!outOf(c)) continue;
            bool known = false;
            for (int k = 0; k < 2; k++) known = known || (cfg.warFell >> k * 2 & 3) == c + 1;
            if (known) continue;
            cfg.warFell |= (c + 1) << (cfg.warFell & 3 ? 2 : 0);
            if (playing && c == cfg.crew) g.announce(c, "YOUR ARMY HAS NO OTHER MAP. WIN HERE, OR THE WAR IS LOST"), g.tell(S_LOST, .8f);
            else if (playing) g.announce(c, "%s HAS NO MAP LEFT", CREW[c]);
        }
    }
    void endWar() { // somebody is left alone, or your own army has nothing left
        const bool lost = outOf(cfg.crew), won = !lost && armies() == 1;
        if (!lost && !won) return;
        warEnd = won ? 1 : 2, warPay = won ? 10000 : 3000, cfg.credits += warPay;
        if (won) { // through the medals, so that this one pays as well
            memcpy(g.count, cfg.counts, sizeof g.count), g.tally_(N_WAR), memcpy(cfg.counts, g.count, sizeof cfg.counts);
            const int n = (int)g.credits;
            cfg.credits += n, g.credits -= n;
        }
        for (int i = 47; i >= 4; i--) cfg.warLog[i] = cfg.warLog[i - 4];
        cfg.warLog[0] = (int)won | cfg.crew << 1 | cfg.warFell << 3 | tmin(9999, cfg.score) << 8, cfg.warLog[1] = cfg.warMinutes << 10 | tmin(1023, cfg.warBattles), cfg.warLog[2] = cfg.warKills, cfg.warLog[3] = cfg.warDeaths;
        cfg.warLogN = tmin(12, cfg.warLogN + 1), cfg.warNo++;
        newWar();
    }
    void shape(bool real) { // gives the battle the map as it stands. Not real: only looked at behind the menus, and nothing of it is kept
        const int m = w->map;
        if (!cfg.started) newWar();
        const int keep = cfg.warHold[m];
        sketch(m);
        if (!fought(m)) openUp(m);
        g.dealt = true;
        for (int i = 0; i < w->bases; i++) g.given[i] = (signed char)baseOf(m, i);
        for (int c = 0; c < CREWS; c++) g.noHome[c] = ownerOf(c) != c, g.out[c] = outOf(c);
        g.dayClock = cfg.warClock, counted = false, warEnd = 0;
        if (!real) cfg.warHold[m] = keep;
    }
    float warScoreOf() const { // how many average bots of your class and army you were worth in this battle
        const Fighter& q = g.f[g.me];
        double sum = 0;
        int n = 0;
        for (int i = q.crew * g.per; i < (q.crew + 1) * g.per; i++)
            if (i != g.me) sum += g.f[i].score, n++;
        return n ? q.score / tmax(20.0f, (float)(sum / n)) : 0;
    }
    void keepWar() { // what this battle has changed, into the save
        if (g.range || g.me < 0 || g.tutor >= 0 || !playing || counted) return;
        const int m = w->map;
        for (int i = 0; i < w->bases; i++) setBase(m, i, g.hold[i].owner);
        if (g.winner < 0) return;
        counted = true, save = true;
        settle(m, g.winner), fallen();
        const int s = (int)(tmin(99.0f, warScoreOf()) * 100);
        cfg.score = (int)(((long long)cfg.score * cfg.scoreN + s) / (cfg.scoreN + 1)), cfg.scoreN = tmin(50, cfg.scoreN + 1);
        cfg.warBattles++, cfg.warKills += g.tally[0], cfg.warDeaths += g.tally[1], cfg.warMinutes += (int)(g.clock / 60 + .5f);
        endWar();
    }
    void keepTrophies() {
        for (int t : g.tags) {
            for (int i = 23; i > 0; i--) cfg.tagN[i] = cfg.tagN[i - 1], cfg.tagT[i] = cfg.tagT[i - 1];
            cfg.tagN[0] = t + 1, cfg.tagT[0] = cfg.counts[N_BATTLE] + 1, cfg.tagCount++, save = true;
        }
        for (int k : g.wrecks) cfg.wrecks[k - C_GIANT]++, save = true;
        g.tags.clear(), g.wrecks.clear();
    }
    // ---- the page: ten maps in a triangle, what is known about the one you point at, and the way there
    int go = -1;      // a map that is being built; one picture says so first
    int goStep = 0, goWhat = 0; // goWhat: 0 a battle, 1 the first mission, 2 the trophy hall
    void aimTarget() { // never leaves the page of the war on a map you cannot fight for while there is one you can
        if (canFight(cfg.crew, target)) return;
        for (int pass = 0; pass < 2; pass++)
            for (int m = 0; m < MAPS; m++) if (canFight(cfg.crew, m) && (pass || fought(m))) { target = m; return; }
    }
    void leaveFor(int map, int what = 0) { go = map, goStep = 0, goWhat = what; }
    bool traveling() { // shown while the next map is made
        if (go < 0) return false;
        u.rect(0, 0, u.W, u.H, { .02f, .04f, .05f, 1 });
        u.text(T_SMALL, u.W / 2, u.H / 2 - 92, goWhat == 2 ? "ON THE WAY HOME" : goWhat ? "YOUR FIRST DAY" : "THE DROPSHIP IS ON ITS WAY", GOLD, .5f);
        u.text(T_TITLE, u.W / 2, u.H / 2 - 50, MAPDEF[go].name, INK, .5f, true, 1.7f),u.text(T_TEXT, u.W / 2, u.H / 2 + 110, MAPDEF[go].text, DIM, .5f);
        if (++goStep < 3) return true;
        const int to = go;
        go = -1;
        cfg.warMap = to < 3 && goWhat ? cfg.warMap : to, save = true;
        travel(to);
        if (goWhat == 1) beginTutor();
        else if (goWhat == 2) openHall();
        else play(cfg.crew);
        return true;
    }
    void warMap(float x, float y, float s) {
        auto X = [&](int m) { return x + MAPDEF[m].u * s; };
        auto Y = [&](int m) { return y + (.02f + MAPDEF[m].v * .94f) * s * .86f; };
        for (const auto& l : MAPLINK) {
            const int a = ownerOf(l[0]), b = ownerOf(l[1]);
            u.line(X(l[0]), Y(l[0]), X(l[1]), Y(l[1]), a == b && a >= 0 ? 6.0f : 3.0f, a == b && a >= 0 ? rgba(CREWCOL[a], .8f) : Rgba{ 1, .97f, .9f, .25f });
        }
        for (int m = 0; m < MAPS; m++) {
            const float px = X(m), py = Y(m), r = s * (m == MAP_CORE ? .072f : .058f);
            const bool hot = u.in(px - r, py - r, 2 * r, 2 * r), mine = canFight(cfg.crew, m);
            const int own = ownerOf(m), n = basesOn(m);
            u.disc(px, py, r + 5, target == m ? GOLD : hot ? INK : Rgba{ .02f, .04f, .05f, .9f });
            u.disc(px, py, r, { .05f, .085f, .10f, 1 });
            int held[CREWS] = {};
            for (int i = 0; i < n; i++) if (baseOf(m, i) >= 0) held[baseOf(m, i)]++;
            float a = -PI / 2;
            for (int c = 0; c < CREWS; c++) { // a ring of bases
                const float d = 2 * PI * held[c] / n;
                if (held[c]) u.arc(px, py, r - 8, 9, a + .02f, a + d - .02f, rgba(CREWCOL[c]));
                a += d;
            }
            if (own >= 0) u.disc(px, py, r - 19, rgba(CREWCOL[own], .55f));
            if (m < 3) u.tri(px - 11, py + 9, px + 11, py + 9, px, py - 12, INK); // a home
            else if (m == MAP_CORE) u.ring(px, py, 12, INK), u.disc(px, py, 4, INK);
            if (fought(m)) { const float k = .5f + .5f * sinf(time * 3 + m); u.ring(px, py, r + 9 + 5 * k, { 1, .55f, .25f, .85f - .6f * k }); }
            u.text(T_SMALL, px, py + r + 10, MAPDEF[m].name, target == m ? GOLD : mine ? INK : DIM, .5f);
            u.over = u.over || hot;
            if (hot && u.click) target = m, u.click = false, u.heard = true;
        }
    }
