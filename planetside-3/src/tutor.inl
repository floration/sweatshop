// tutor.inl - part of struct App: the first mission. A small battle with one thing to do at a time: a truck ride, the power, the points, a counterattack,
// a supply truck, a tank. It can be left at any time, and it ends with what the station says every night.
    int tutorSite = 0, tutorRide = -1;
    float tutorT = 0;
    void beginTutor() {
        const int crew = cfg.crew;
        g.range = g.peace = false, hall = false;
        if (blocks) w->cut(blocks), blocks = 0;
        g.xp = cfg.xp, grant(crew), arm(), g.command_ = tmax(1, g.command_);
        for (int& k : g.kit) k = -1;
        // the nearest base with lights that can be cut
        const int camp_ = w->bases + crew;
        float b = 1e9f;
        for (int i = 0; i < w->bases; i++) {
            bool linked = false;
            for (int k : w->site[i].link) linked = linked || k == camp_;
            const float d = flat(w->site[i].p - w->site[camp_].p);
            if (linked && w->site[i].lit && w->site[i].kind != K_PLUG && d < b) b = d, tutorSite = i;
        }
        g.dealt = true;
        for (int i = 0; i < SITES; i++) g.given[i] = -1;
        g.given[tutorSite] = (signed char)((crew + 1) % 3);
        for (int c = 0; c < CREWS; c++) g.out[c] = g.noHome[c] = false;
        g.dayClock = 9.5 * 60, g.weather = W_PUFFS, g.tutor = 0, g.tutorAt = tutorSite, g.tutorCrew = crew;
        begin(90, crew);
        job = J_RIFLE, pick = camp_, lives = 1, tutorT = 0, tutorRide = -1;
        const vec3 p = w->site[camp_].spawn[0];
        g.rise(g.me, p, aimYaw(w->site[camp_].pad[0] - p), J_RIFLE);
        yaw = g.f[g.me].yaw, pitch = 0, my.yaw = yaw, held = Hold1();
    }
    int tutorCraft(int kind, int crew, int site, vec3 near_, bool yours) {
        const int o = g.buildAt(kind, crew, site, near_, yours);
        if (o >= 0 && kind == C_TRUCK) g.m[o].back_ = BK_TROOPS;
        return o;
    }
    void tutorStep(float dt) {
        if (g.tutor < 0 || g.range) return;
        const Fighter& q = g.f[g.me];
        const int crew = q.crew, foe = (crew + 1) % 3, camp_ = w->bases + crew;
        const Site& s = w->site[tutorSite];
        Hold& h = g.hold[tutorSite];
        const bool first = tutorT == 0;
        tutorT += dt;
        auto next = [&] { g.tutor++, tutorT = 0, tutorRide = -1, g.tell(S_TAKEN, .6f, 1.3f); };
        g.aim_[crew][0] = tutorSite, g.aimAge[crew] = 0;
        switch (g.tutor) {
        case 0:
            if (tutorRide < 0 || !g.m[tutorRide].alive) tutorRide = tutorCraft(C_TRUCK, crew, camp_, q.p, true);
            if (q.ride >= 0 || (tutorRide < 0 && tutorT > 15)) next(); // no room for one: then on foot
            break;
        case 1:
            if (flat(q.p - s.p) < 150) next();
            break;
        case 2:
            if (h.cut >= 1 || h.owner == crew) next();
            break;
        case 3:
            if (h.owner == crew) next();
            break;
        case 4:
            if (first) { // they want it back
                int n = 0;
                const vec3 from = g.landingAt(tutorSite, w->site[w->bases + foe].p);
                for (int i = foe * g.per; i < (foe + 1) * g.per && n < 24; i++) {
                    vec3 p = from + V((n % 6 - 2.5f) * 2.2f, 0, (n / 6 - 1.5f) * 2.2f);
                    p.y = w->heightAt(p.x, p.z), n++;
                    if (g.f[i].ride >= 0) g.unseat(i);
                    g.rise(i, p, aimYaw(s.p - p), i % 7 == 0 ? J_HEAVY : J_RIFLE), g.f[i].goal = s.beacon0 + i % tmax(1, s.beacons);
                }
                g.announce(foe, "THEY WANT IT BACK");
            }
            if ((h.owner == crew && tutorT > 75) || tutorT > 300) next(); // lost for good: the lesson goes on all the same
            break;
        case 5: {
            bool out_ = false;
            for (const Machine& o : g.m) out_ = out_ || (o.alive && o.crew == crew && o.back_ == BK_SUPPLY && o.run == 1);
            if (first) h.store = 200;
            if (!out_ && h.store < 500) g.hold[camp_].store = tmax(g.hold[camp_].store, 1000.0f), g.sendTruck(crew);
            if (h.store > 500 || tutorT > 180) next();
            break;
        }
        case 6:
            if (tutorRide < 0 || !g.m[tutorRide].alive) tutorRide = tutorCraft(C_TANK, crew, tutorSite, q.p, true);
            if ((q.ride >= 0 && g.m[q.ride].kind == C_TANK) || (tutorRide < 0 && tutorT > 15)) next();
            break;
        case 7:
            if (first) {
                const int o = g.buildAt(C_TRUCK, foe, tutorSite, q.p, false);
                if (o >= 0) {
                    vec3 p = g.landingAt(tutorSite, w->site[w->bases + foe].p);
                    p.y = w->heightAt(p.x, p.z) + .1f, g.m[o].p = g.m[o].old = p, g.m[o].empty = 0, tutorRide = o;
                }
            }
            if (tutorRide >= 0 && g.m[tutorRide].alive) g.m[tutorRide].empty = 0; // it stays there until you get it
            if ((tutorT > 1 && (tutorRide < 0 || !g.m[tutorRide].alive)) || tutorT > 150) next();
            break;
        default:
            g.dayClock = 23.2 * 60;
            if (tutorT > 13) {
                if (cfg.taught < 5) cfg.credits += 500;
                cfg.taught = 5, save = true, bank(), title(), page = PG_TITLE;
            }
        }
    }
    void tutorPanel(float mid, float y) {
        char b[2][160];
        const char* name = w->site[tutorSite].name;
        b[0][0] = b[1][0] = 0;
        switch (g.tutor) {
        case 0: snprintf(b[0], 160, "GET IN THE TRUCK"), snprintf(b[1], 160, "%s %s %s %s to walk, %s to run. Next to the truck press %s. Whoever gets in first drives.", key(KB_FWD), key(KB_LEFT), key(KB_BACK), key(KB_RIGHT), key(KB_RUN), key(KB_USE)); break;
        case 1: snprintf(b[0], 160, "DRIVE TO %s", name), snprintf(b[1], 160, "Follow the gold mark along the road. Your fireteam rides in the back."); break;
        case 2: snprintf(b[0], 160, "CUT THE POWER"), snprintf(b[1], 160, "%s lets you out. Find the power room and stand by the switch for 10 seconds. Without light nobody deploys here.", key(KB_USE)); break;
        case 3: snprintf(b[0], 160, "TAKE THE BASE"), snprintf(b[1], 160, "Stand within 10 m of a control point to turn it. With more than half of them yours, the base falls."); break;
        case 4: if (g.hold[tutorSite].owner != g.f[g.me].crew) snprintf(b[0], 160, "TAKE IT BACK"); else snprintf(b[0], 160, "HOLD IT FOR %d SECONDS", tmax(0, 75 - (int)tutorT)); snprintf(b[1], 160, "%s is your ability, %s. %s throws a grenade, %s and %s change weapons, %s marks an enemy.", key(KB_POWER), TRADE[g.f[g.me].job].power, key(KB_NADE), key(KB_GUN1), key(KB_GUN2), key(KB_SPOT)); break;
        case 5: snprintf(b[0], 160, "WAIT FOR THE SUPPLY TRUCK"), snprintf(b[1], 160, "Everything a base builds comes out of its store, and the store is filled by trucks. Here: %d", (int)g.hold[tutorSite].store); break;
        case 6: snprintf(b[0], 160, "GET IN THE TANK"), snprintf(b[1], 160, "It stands on a landing pad of this base. Later you choose a vehicle on the map before you deploy."); break;
        case 7: snprintf(b[0], 160, "SHOOT THEIR TRUCK"), snprintf(b[1], 160, "It stands outside the base. Left mouse fires the cannon; shells fall, so aim a little over far targets."); break;
        default: {
            const float a = smooth(0, 2, tutorT) * smooth(13, 11.5f, tutorT);
            u.rect(0, 0, u.W, u.H, { .01f, .015f, .03f, .72f * a });
            u.text(T_TEXT, mid, u.H * .40f, "The station at the top of the tower sends the same four words every night.", INK * a, .5f);
            u.text(T_TITLE, mid, u.H * .46f, "DO NOT COME UP.", GOLD * (a * smooth(3, 4.5f, tutorT)), .5f, true, 1.7f);
            return;
        }
        }
        const float w_ = 860;
        u.panel(mid - w_ / 2, y, w_, 96, SEA);
        u.fit(T_HEAD, mid, y + 10, b[0], GOLD, .5f, w_ - 40), u.fit(T_TEXT, mid, y + 54, b[1], INK, .5f, w_ - 40);
        u.fit(T_SMALL, mid, y + 100, "First mission. ESC lets you leave it.", DIM, .5f, w_);
    }
