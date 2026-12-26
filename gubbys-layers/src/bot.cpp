// bot.cpp - plays the whole game by the real rules and prints when things happen. Not part of the game; build.bat runs it when there is a bot.req.
#include "sim.h"
void logf_(const char*, ...) {}
void fatal(const char* f, ...) { puts(f); exit(1); }

int main(int argc, char** argv) {
    const double hours = argc > 1 ? atof(argv[1]) : 80; Sim s; double t = 0; int tierSeen = 0, layerSeen = 0, eats = 0, lastEat = 0; double lastNews = 0, worst = 0, worstAt = 0, organT = 0; u32 autoSeen = 0; bool firstFire = false; u32 rng = 7; int fails = 0; double nextTry[ORGANS] = {};
    auto say = [&](const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); const double gap = t - lastNews; if (gap > worst) { worst = gap; worstAt = t; } lastNews = t; printf("%-9s %s\n", fmtT(t).c_str(), b); };
    while (t < hours * 3600 && !s.ended) {
        const double dt = t < 1800 ? 0.1 : t < 4 * 3600 ? 0.25 : 1.0; s.step(dt); t += dt; const int n = (int)s.w.size(); const double hands = t < 7200 ? 6 : 1.5;    // tufts a second: keen at first, then only now and then
        for (int i = 0; i < n; i++) {
            World& q = s.w[i]; Rates r; s.rates(i, r); if (i == 0 && !(q.organ == 0 && q.dug > 1.2)) s.earn(q, s.tuft(q, r) + lg(hands * dt));
            for (int k = TIERS - 1; k >= 0; k--) s.buyTier(i, k, true, r); for (int l = 0; l < LAYERS; l++) while (s.buyCol(i, l)) {} for (int k = 0; k < TREES; k++) if (s.buyTree(i, k)) { s.bestShelf(q); if (s.planets == 1 && s.totEats == 0) say("shards: %s", TREE[k].name); }
            if (i == 0 && s.planets == 1 && !s.totEats) { while (tierSeen < TIERS && q.b[tierSeen]) say("first %s", T_NAME[tierSeen++]); if (q.layer > layerSeen) { layerSeen = q.layer; say("cleared layer %d, dug %s, %d fires, pots %s", layerSeen, fmt(q.dug).c_str(), q.fires, fmt(q.pots).c_str()); } }
            const Lg g = s.fireGain(i, r); if (!s.automat(4) && g >= 0 && q.tFire > 20) { const double rt = g - lg(q.tFire + 20); const bool peak = rt < q.pkF - 0.02 && q.pkF != 0; if (rt > q.pkF || q.pkF == 0) q.pkF = rt; if (g > q.pots + 0.1 || (peak && g > q.pots - 0.6)) { const bool all = q.tree == (1u << TREES) - 1; s.fire(i, all ? 0 : 1, -1, -1, r); s.bestShelf(q); if (!firstFire) { firstFire = true; say("first fire: %s pots", fmt(q.pots).c_str()); } continue; } }
            if (s.canEat(i) && (q.organ >= 0 || s.totEats < 6 || s.wantEat(i, r))) { const int o = q.organ; const double tk = q.tEat; const Lg b = s.biteGain(i, r); s.eat(i, r); eats++; if (o >= 0) say("organ done: %s, took %s", O_NAME[o], fmtT(tk).c_str()); else if (eats <= 6 || t - lastEat > 3600 * 2) { lastEat = (int)t; say("meal %d on %s: %s bites, took %s, %s in all", eats, K_NAME[q.kind], fmt(b).c_str(), fmtT(tk).c_str(), fmt(s.bitTot).c_str()); } }
        }
        for (int a = 0; a < AUTOS; a++) if (s.buyAuto(a)) { autoSeen |= 1u << a; say("bites: %s", AUTO[a].name); } if (autoSeen > 0xf || s.planets > 1) for (int i = REPS - 1; i >= 0; i--) while (s.buyRep(i)) {}
        World& q = s.w[0]; if (q.organ < 0 && q.tEat < 2 && s.totEats > 3) for (int o = 0; o < ORGANS; o++) if (!s.org(o) && s.organOpen(o) && t > nextTry[o] && s.bitEver > lg(O_OPEN[o] * 1.5)) { s.startOrgan(0, o); organT = t; break; }
        if (q.organ >= 0 && t - organT > 2400) { fails++; nextTry[q.organ] = t + 5400; say("gave up on %s at %s", O_NAME[q.organ], fmt(q.dug).c_str()); s.quitOrgan(0); }
        static const double AT[KINDS] = { 10, 6, 7, 8, 9, 10 }; static int hr = 0; const bool byTime = argc > 2;                  // second argument: hang planets at these hours, to see which prices would fit
        if (byTime && (int)(s.tOrbit / 3600) != hr) { hr = (int)(s.tOrbit / 3600); printf("          %dh on %d planets: %s bites\n", hr, s.planets, fmt(s.bitTot).c_str()); }
        if (byTime && s.tOrbit > AT[s.planets - 1] * 3600 && s.planets <= KINDS) { say("planet %d would cost %s", s.planets + 1, fmt(s.bitTot).c_str()); s.bitTot = tmax(s.bitTot, lg(ORBIT[s.planets - 1])); hr = 0; }
        if (byTime ? s.tOrbit > AT[s.planets - 1] * 3600 : s.canOrbit()) { const int p = s.planets; const double to = s.tOrbit; s.orbit(); if (s.ended) say("THE BIG SQUASH after %s", fmtT(to).c_str()); else say("---- planet %d: %s, after %s", s.planets, K_NAME[p], fmtT(to).c_str()); }
        // saving and loading must not change anything
        if (rnd32(rng) % 200000 == 0) { FILE* f = fopen("obj/bot.sav", "w"); s.write(f); fclose(f); Sim z; size_t at = 0; char b[4096]; f = fopen("obj/bot.sav", "r"); while (fgets(b, sizeof b, f)) z.readLine(b, at); fclose(f); if (z.w.size() != s.w.size() || z.w[0].clay != s.w[0].clay || z.bites != s.bites || z.w.back().cl[3] != s.w.back().cl[3] || z.w[0].b[7] != s.w[0].b[7]) { puts("SAVE BROKEN"); return 1; } }
    }
    World& q = s.w[0]; printf("end: %s, planets %d, bites %s, home dug %s layer %d pots %s, organs %x, %d meals, %d organ runs given up\nlongest time without anything new: %s, at %s\n", s.ended ? "finished" : "NOT finished", s.planets, fmt(s.bitTot).c_str(), fmt(q.best).c_str(), q.layer, fmt(q.pots).c_str(), s.organs, eats, fails, fmtT(worst).c_str(), fmtT(worstAt).c_str()); return 0;
}
