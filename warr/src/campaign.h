// campaign.h - the story of a nation: a world of provinces, rival powers that grow, and many fronts at once.
// Start as a stone-age tribe, take land, and research your way up to the future. Become the superpower.
#pragma once
#include "sim.h"

static const int NPROV = 26, NNAT = 5, CGW = 128, CGH = 84;
struct Province { char name[20]; float x, y; int owner, fort, kind, biome; int adj[12], nadj; bool capital; };
struct Nation { char name[20]; vec3 col; int era; float research; bool alive; int capital; int wins; };
struct Front { int from, to, att, def; int result; bool mine; float odds; };   // result: -1 pending, 0 attacker won, 1 defender won

static void makeName(char* out, int n, u32& rs) {
    static const char* A[] = { "AR", "BEL", "COR", "DRA", "EL", "FAR", "GOR", "HAL", "IS", "KAR", "LUM", "MOR", "NAR", "OS", "PEL", "QUA", "RAV", "SOL", "TAR", "UL", "VAL", "WEN", "XAN", "YR", "ZEL", "THRA", "KHE", "SAR", "MER", "DUN" };
    static const char* B[] = { "AN", "EM", "OR", "AV", "ID", "UN", "ES", "AL", "IR", "ON", "ATH", "EG", "OL", "AR", "IM" };
    static const char* C[] = { "IA", "OS", "AND", "ETH", "UM", "AR", "IS", "ONE", "ICA", "MARK", "HOLD", "MOOR", "DALE", "STAN", "ORA" };
    snprintf(out, n, "%s%s%s", A[rnd32(rs) % 30], (rnd32(rs) & 1) ? B[rnd32(rs) % 15] : "", C[rnd32(rs) % 15]);
}

struct Campaign {
    Province prov[NPROV]; Nation nat[NNAT]; int turn; u32 rng, seed; u8 owner[CGW * CGH]; int selFrom, selTo; bool over; int won; int curFront;
    char news[8][96]; int nnews; int difficulty;
    std::vector<Front> fronts;   // last: everything before it is saved as raw bytes

    void addNews(const char* fmt, ...) { if (nnews == 8) { for (int i = 1; i < 8; i++) memcpy(news[i - 1], news[i], 96); nnews = 7; } va_list ap; va_start(ap, fmt); vsnprintf(news[nnews++], 96, fmt, ap); va_end(ap); }
    int provAt(float x, float y) const { int i = (int)(x * CGW), j = (int)(y / 0.66f * CGH); if (i < 0 || j < 0 || i >= CGW || j >= CGH) return -1; u8 o = owner[i * CGH + j]; return o == 255 ? -1 : o; }
    int count(int n) const { int c = 0; for (int i = 0; i < NPROV; i++) if (prov[i].owner == n) c++; return c; }
    bool adjacent(int a, int b) const { for (int k = 0; k < prov[a].nadj; k++) if (prov[a].adj[k] == b) return true; return false; }
    void generate(u32 s, int diff) {
        memset(this, 0, offsetof(Campaign, fronts)); fronts.clear(); seed = s; rng = s * 2654435761u + 1; if (!rng) rng = 1; turn = 1; selFrom = selTo = -1; over = false; won = 0; curFront = -1; nnews = 0; difficulty = diff;
        // land: a noisy blob; provinces are Voronoi cells of points scattered over it
        auto land = [&](float x, float y) { float dx = (x - 0.5f) / 0.48f, dy = (y - 0.33f) / 0.31f; return dx * dx + dy * dy + (fbm(x * 5, y * 5, s, 3) - 0.5f) * 0.9f < 1.0f; };
        for (int i = 0; i < NPROV; i++) { float x, y; int tries = 0; do { x = rnd01(rng); y = rnd01(rng) * 0.66f; tries++; bool ok = land(x, y); for (int j = 0; j < i && ok; j++) { float dx = prov[j].x - x, dy = prov[j].y - y; if (dx * dx + dy * dy < 0.0085f) ok = false; } if (ok) break; } while (tries < 4000);
            Province& p = prov[i]; p.x = x; p.y = y; makeName(p.name, sizeof p.name, rng); p.owner = -1; p.fort = 0; p.kind = 1 + rnd32(rng) % (NMK - 1); p.biome = y < 0.16f ? B_WINTER : y > 0.5f ? B_ARID : (rnd32(rng) % 3 == 0 ? B_AUTUMN : rnd32(rng) % 2 ? B_STEPPE : B_TEMPERATE); p.nadj = 0; p.capital = false; }
        for (int i = 0; i < CGW; i++) for (int j = 0; j < CGH; j++) { float x = (i + 0.5f) / CGW, y = (j + 0.5f) / CGH * 0.66f; if (!land(x, y)) { owner[i * CGH + j] = 255; continue; } int best = 0; float bd = 9; for (int k = 0; k < NPROV; k++) { float dx = prov[k].x - x, dy = prov[k].y - y, d = dx * dx + dy * dy; if (d < bd) { bd = d; best = k; } } owner[i * CGH + j] = (u8)best; }
        for (int i = 0; i < CGW; i++) for (int j = 0; j < CGH; j++) { int a = owner[i * CGH + j]; if (a == 255) continue; for (int d = 0; d < 2; d++) { int ii = i + (d == 0), jj = j + (d == 1); if (ii >= CGW || jj >= CGH) continue; int b = owner[ii * CGH + jj]; if (b == 255 || b == a) continue; if (!adjacent(a, b) && prov[a].nadj < 12 && prov[b].nadj < 12) { prov[a].adj[prov[a].nadj++] = b; prov[b].adj[prov[b].nadj++] = a; } } }
        // nations: you and four rivals, each with a capital and its neighbours; the rest are free tribes
        static const u32 COL[NNAT] = { 0x2a5ad0, 0xc03030, 0x30a040, 0xd0a020, 0x9040b0 };
        int caps[NNAT]; for (int n = 0; n < NNAT; n++) {
            Nation& N_ = nat[n]; makeName(N_.name, sizeof N_.name, rng); N_.col = hex(COL[n]); N_.era = E_STONE; N_.research = n ? rnd01(rng) * 6 : 0; N_.alive = true; N_.wins = 0;
            int best = -1; float bs = -1; for (int i = 0; i < NPROV; i++) { if (prov[i].owner >= 0 || prov[i].nadj == 0) continue; float md = 9; for (int m = 0; m < n; m++) { float dx = prov[caps[m]].x - prov[i].x, dy = prov[caps[m]].y - prov[i].y; md = tmin(md, dx * dx + dy * dy); } if (n == 0) md = 1 - fabsf(prov[i].x - 0.5f) + rnd01(rng) * 0.2f; if (md > bs) { bs = md; best = i; } }
            caps[n] = best; N_.capital = best; prov[best].owner = n; prov[best].capital = true; prov[best].fort = 1;
        }
        for (int round = 0; round < 2; round++) for (int n = 0; n < NNAT; n++) { Province& c = prov[caps[n]]; for (int k = 0; k < c.nadj; k++) { int a = c.adj[k]; if (prov[a].owner < 0) { prov[a].owner = n; break; } } }
        addNews("THE TRIBE OF %s GATHERS AROUND ITS FIRES.", nat[0].name);
        addNews("FOUR RIVAL PEOPLES SHARE THE LAND. FREE TRIBES HOLD THE REST.");
    }
    float eraPower(int e) const { return powf(1.55f, (float)e); }
    int budgetFor(int n, bool defending, int prv) const {
        int b = 1000 + 40 * tmin(12, n >= 0 ? count(n) : 1); if (n > 0) b = (int)(b * (1 + 0.012f * turn * (0.6f + 0.4f * difficulty))); if (n < 0) b = 800;
        if (defending && prv >= 0) b = (int)(b * (1.05f + 0.1f * prov[prv].fort)); return b;
    }
    int eraOf(int n) const { if (n >= 0) return nat[n].era; int lo = 8; for (int k = 0; k < NNAT; k++) if (nat[k].alive) lo = tmin(lo, nat[k].era); return tmax(0, lo - 1); }
    float odds(int att, int def, int to) const {
        float a = budgetFor(att, false, -1) * eraPower(eraOf(att)), d = budgetFor(def, true, to) * eraPower(eraOf(def)) * 1.12f; return a * a / (a * a + d * d);
    }
    // the rivals decide where to strike this season
    void planFronts() {
        fronts.clear();
        if (selTo >= 0 && selFrom >= 0) { Front f = { selFrom, selTo, 0, prov[selTo].owner, -1, true, odds(0, prov[selTo].owner, selTo) }; fronts.push_back(f); }
        for (int n = 1; n < NNAT; n++) {
            if (!nat[n].alive) continue; float aggro = 0.45f + 0.08f * difficulty + 0.01f * turn;
            if (rnd01(rng) > aggro) continue;
            int bf = -1, bt = -1; float bs = -1;
            for (int i = 0; i < NPROV; i++) { if (prov[i].owner != n) continue; for (int k = 0; k < prov[i].nadj; k++) { int t = prov[i].adj[k]; int o = prov[t].owner; if (o == n) continue; bool taken = false; for (auto& f : fronts) if (f.to == t) taken = true; if (taken) continue;
                float sc = odds(n, o, t) + rnd01(rng) * 0.3f + (o == 0 ? 0.12f + 0.05f * difficulty : 0) + (prov[t].capital ? 0.1f : 0); if (sc > bs) { bs = sc; bf = i; bt = t; } } }
            if (bt >= 0) { Front f = { bf, bt, n, prov[bt].owner, -1, prov[bt].owner == 0, odds(n, prov[bt].owner, bt) }; fronts.push_back(f); }
        }
        curFront = -1;
    }
    void resolveAuto(Front& f) { f.result = rnd01(rng) < f.odds ? 0 : 1; }
    void applyFronts() {
        for (auto& f : fronts) {
            if (f.result < 0) resolveAuto(f);
            Province& p = prov[f.to]; const char* an = f.att >= 0 ? nat[f.att].name : "TRIBES"; const char* dn = f.def >= 0 ? nat[f.def].name : "THE FREE TRIBES";
            if (f.result == 0) {
                if (p.owner != f.def) continue;   // already changed hands this season
                bool wasCap = p.capital; p.owner = f.att; p.fort = tmax(0, p.fort - 1); if (f.att >= 0) nat[f.att].wins++;
                addNews("%s TAKE %s FROM %s.", an, p.name, dn);
                if (wasCap && f.def >= 0) { p.capital = false; if (f.def == 0) { over = true; won = 0; addNews("OUR CAPITAL HAS FALLEN."); } else { addNews("THE CAPITAL OF %s FALLS!", dn); nat[f.def].capital = -1; } }
            } else addNews("%s HOLD %s AGAINST %s.", dn, p.name, an);
        }
        for (int n = 1; n < NNAT; n++) if (nat[n].alive && count(n) == 0) { nat[n].alive = false; addNews("%s IS NO MORE.", nat[n].name); }
        // research: land feeds scholars
        for (int n = 0; n < NNAT; n++) { if (!nat[n].alive || nat[n].era >= E_FUTURE) continue; nat[n].research += 4 + 1.2f * count(n) + (n ? 0.4f * difficulty : 0); float need = 18 + nat[n].era * 7.0f;
            if (nat[n].research >= need) { nat[n].research -= need; nat[n].era++; if (n == 0) addNews("A NEW AGE: WE ENTER THE %s.", ERAS[nat[0].era].name); else addNews("%s ENTERS THE %s.", nat[n].name, ERAS[nat[n].era].name); } }
        int mine = count(0); bool capsTaken = true; for (int n = 1; n < NNAT; n++) if (nat[n].alive && nat[n].capital >= 0 && prov[nat[n].capital].owner == n) capsTaken = false;
        if (!over && (mine >= NPROV * 0.7f || capsTaken)) { over = true; won = 1; addNews("%s IS THE SUPERPOWER OF THE WORLD.", nat[0].name); }
        if (!over && mine == 0) { over = true; won = 0; }
        turn++; selFrom = selTo = -1; fronts.clear();
    }
    bool save(const char* path) const { FILE* f = fopen(path, "wb"); if (!f) return false; u32 v = 0x57415231; fwrite(&v, 4, 1, f); fwrite(this, offsetof(Campaign, fronts), 1, f); fclose(f); return true; }
    bool load(const char* path) { FILE* f = fopen(path, "rb"); if (!f) return false; u32 v = 0; fread(&v, 4, 1, f); bool ok = v == 0x57415231 && fread(this, offsetof(Campaign, fronts), 1, f) == 1; fclose(f); fronts.clear(); curFront = -1; return ok; }
};
