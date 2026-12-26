// test_wagon_score.h - can the Gravyland Top Ten be beaten? The word "record" in obj\autotest. Two players: the sensible one of
// test_wagon.h, who only wants to get there, and an expert who wants points.
#pragma once

// He knows the chances behind every answer, but not how the dice will fall: before he chooses, he imagines the rest of the trip many times
struct WgExpert {
    WgTrip t; int stop = -1;                                 // stop: the last one where he got out
    static const int DREAMS = 48;

    // Everything one can do at a stop, in the order that makes sense. The buffet and the robbery count as well played, not as perfect
    static void visit(WgTrip& t, int here) {
        const WgStop& s = WG_STOPS[here];
        if (here == t.robAt) { t.robAt = -1; t.does("h1 m6 s6", 0); }
        t.mood(2);                                           // a look around
        if (here == 7) t.does("m13", 0);                     // the photo, one foot away
        if (s.buffet && t.cash >= WgBuffet::PRICE && t.snacks < 60) { t.cash -= WgBuffet::PRICE; t.snacks += 20; t.pass(1); }
        if (s.price) shop(t);
    }
    static void shop(WgTrip& t) {
        const float togo = (float)WG_ALL - t.miles;
        auto fill = [&](int ware, float want, int keep) { while (t.owned(ware) < want && t.cash - t.price(ware) >= keep && t.buy(ware)) {} };
        const int later = std::max(0, (int)((togo / 14 - 60) * 1.6f));   // money for the gas that does not fit now
        fill(WS_GAS, std::min(56.f, togo / 14 + 3), 0);
        fill(WS_SNACKS, std::min(25.f, togo / 50), later + 30);
        fill(WS_PATIENCE, std::min(70.f, togo / 36), later + 30);
        fill(WS_UNDERWEAR, std::min(20.f, togo / 100 + 4), later + 30);
        if (t.miles < 1700) fill(WS_TIRES, 1, later + 30);
        fill(WS_UNDERWEAR, 60, later + (togo > 300 ? 70 : 14));   // a pair costs $3 to $4.35 and counts 5 points: better than money
    }
    static bool wantsRest(const WgTrip& t) {
        if (t.hour >= 17 || t.snacks < 8) return false;
        float weak = 0; bool danger = false; for (int i = 1; i < WG_FAMILY; i++) if (t.who[i].alive) { weak += 100 - t.who[i].hp; danger |= t.who[i].hp < 40; }
        return danger || (t.miles > 1700 && t.day <= 5 && (weak > 60 || t.morale < 80));
    }
    static int guess(WgTrip& t, const WgNote& n) {           // an answer without much thinking
        int best = 0; float top = -1e9f;
        for (int i = 0; i < (int)n.ev->opts.size(); i++) {
            const WgOpt& o = n.ev->opts[i]; if (!t.can(o)) continue;
            float v = t.g.r(0, 3); for (auto& r : o.out) v += r.chance / 100.f * (WgBot::worth(t, r) - (strchr(r.does, '!') ? 6 : 0));
            if (o.out[0].chance == 0) v = -(t.feet - 1.6f) / 3.4f * 30 + 3;
            if (v > top) { top = v; best = i; }
        }
        return best;
    }
    // Everything that needs no decision. True: there is one now
    static bool untilChoice(WgTrip& t, int& stop) {
        while (!t.over) {
            if (t.notes.empty()) { if (t.here < 0) return true; if (stop != t.here) { stop = t.here; if (t.here) visit(t, t.here); continue; } t.leave(); continue; }
            if (t.notes.front().kind == WgNote::ASK) return true;
            t.notes.pop_front();
        }
        return false;
    }
    static void act(WgTrip& t, int what) {                   // what: an answer, or on the road 0 drives and 1 rests
        if (!t.notes.empty()) { t.answer(what); return; }
        t.eat = t.snacks > 24 ? 0 : 1; if (what) t.rest(); else t.drive();
    }
    static float dream(WgTrip t, int stop, int what, u64 seed) {
        t.g = Rng(seed); act(t, what);
        for (int cap = 0; cap < 1500 && untilChoice(t, stop); cap++) act(t, t.notes.empty() ? wantsRest(t) : guess(t, WgNote(t.notes.front())));
        return t.won ? (float)t.score() : 0;
    }
    int play(int job, u64 seed) {
        t.start(job, { "A", "B", "C", "D" }, {}, seed); shop(t); Rng mind(seed * 77 + 5); stop = 0;
        for (int cap = 0; cap < 1500 && untilChoice(t, stop); cap++) {
            const bool road = t.notes.empty(); const int n = road ? (t.hour < 20 && t.snacks > 4 ? 2 : 1) : (int)t.notes.front().ev->opts.size();
            int best = -1; float top = -1; const u64 night = mind.next();
            for (int i = 0; i < n; i++) {
                if (!road && !t.can(t.notes.front().ev->opts[i])) continue;
                float sum = 0; for (int k = 0; k < DREAMS; k++) sum += dream(t, stop, i, night + k * 7919);
                if (sum > top) { top = sum; best = i; }
            }
            act(t, best);
        }
        return t.won ? t.score() : 0;
    }
};
static void wagonScores() {
    const int first = WG_TOP[0].points;
    auto tell = [&](const char* who, int job, std::vector<int>& v, double t0) {
        std::sort(v.begin(), v.end()); const int n = (int)v.size(); int won = 0, beat = 0; double sum = 0;
        for (int q : v) { won += q > 0; beat += q > first; sum += q; }
        LOGT("RECORD %s, %s: %d trips, %.1f%% arrive, those get %.0f on average, median of all %d, best %d; %d (%.2f%%) beat %d [%.0f s]", who, WG_JOBS[job].name, n, won * 100. / n, sum / std::max(1, won), v[n / 2], v[n - 1], beat, beat * 100. / n, first, (nowMs() - t0) / 1000);
        str p; for (float q : { .1f, .25f, .5f, .75f, .9f, .95f, .99f }) { const int lost = n - won; p += "  " + num((int)(q * 100)) + "%: " + num(v[std::min(n - 1, lost + (int)(won * q))]); } LOGT("   of those who arrive, this many percent stay below:%s", p.c_str());
        str s; for (auto& q : WG_TOP) s +=str(" ") + q.name + " " + num((int)(v.end() - std::upper_bound(v.begin(), v.end(), q.points))); LOGT("   trips above each:%s", s.c_str());
    };
    for (int job = 0; job < WG_NJOB; job++) {
        { const double t0 = nowMs(); std::vector<int> v(200000); pRows((int)v.size(), [&](int i) { WgTrip t; WgBot b; b.go(job, 9000000 + i); v[i] = b.t.won ? b.t.score() : 0; }); tell("sensible", job, v, t0); }
        const double t0 = nowMs(); std::vector<WgExpert> e(600); std::vector<int> v(e.size()); pRows((int)v.size(), [&](int i) { v[i] = e[i].play(job, 4000 + i); });
        const int top = (int)(std::max_element(v.begin(), v.end()) - v.begin()); str s; for (auto& l : e[top].t.points()) s += "  " + l.what + " " + num(l.points); LOGT("   the best trip:%s", s.c_str());
        tell("expert", job, v, t0);
    }
}
