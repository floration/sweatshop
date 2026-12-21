// career.h - Road to Midnight: make a player, play fourteen games and the playoffs, spend points, do it again.
#pragma once
#include "sport.h"

static const u32 CAREER_MAGIC = 0x4B4D5452u; static const int CAREER_VERSION = 1, SEASON_GAMES = 14;
struct Career {
    u32 magic; int version; int season, round; int myTeam, mySlot; int xp, points; u32 seed;
    Team t[NTEAM]; int w[NTEAM], l[NTEAM], d[NTEAM], pf[NTEAM], pa[NTEAM];
    Line seasonLine, careerLine; int seasonGames, careerGames, titles; int semi[4], final_[2], champ; int lastA[4], lastH[4], lastSA[4], lastSH[4], lastN;

    Player& me() { return t[myTeam].p[mySlot]; }
    static void addLine(Line& a, const Line& b) { u16* x = (u16*)&a; const u16* y = (const u16*)&b; for (size_t i = 0; i < sizeof(Line) / 2; i++) x[i] = (u16)tmin(65535, x[i] + y[i]); }
    // circle method: every team meets every other twice, home and away
    static void pairing(int round, int g, int& away, int& home) { int r = round % 7; int a, b; if (g == 0) { a = 7; b = r; } else { a = (r + g) % 7; b = (r - g + 7) % 7; } bool sw = ((r + g) & 1) != 0; if (round >= 7) sw = !sw; away = sw ? b : a; home = sw ? a : b; }
    void newSeason() { memset(w, 0, sizeof w); memset(l, 0, sizeof l); memset(d, 0, sizeof d); memset(pf, 0, sizeof pf); memset(pa, 0, sizeof pa); memset(&seasonLine, 0, sizeof seasonLine); seasonGames = 0; round = 0; champ = -1; for (int i = 0; i < 4; i++) semi[i] = -1; final_[0] = final_[1] = -1; lastN = 0; }
    void create(const char* first, const char* last, int num, int hand, int skin, int pos, int team, u32 sd) {
        memset(this, 0, sizeof *this); magic = CAREER_MAGIC; version = CAREER_VERSION; seed = sd | 1; season = 1; myTeam = team; makeLeague(t, 20260u + sd % 7); mySlot = pos == POS_HURLER ? 0 : pos == POS_LATCH ? 1 : 4;
        u32 s = seed; Player p; makePlayer(p, s, pos, 50); for (int i = 0; i < R_COUNT; i++) { bool hurlR = i == R_VELO || i == R_CONTROL || i == R_MOVE; int base = pos == POS_HURLER ? (hurlR || i == R_STAMINA ? 52 : 45) : (hurlR ? 25 : 52); p.r[i] = (u8)(base + rndi(s, 5)); } for (int i = 0; i < 4; i++) p.grade[i] = (u8)(56 + rndi(s, 8));
        snprintf(p.first, sizeof p.first, "%s", first); snprintf(p.last, sizeof p.last, "%s", last); p.num = (u8)num; p.hand = (u8)hand; p.skin = (u8)skin; t[team].p[mySlot] = p;
        points = 6; newSeason();
    }
    void order(int* o) const { for (int i = 0; i < NTEAM; i++) o[i] = i; std::sort(o, o + NTEAM, [&](int a, int b) { int pa_ = w[a] * 2 + d[a], pb_ = w[b] * 2 + d[b]; if (pa_ != pb_) return pa_ > pb_; int da = pf[a] - pa[a], db = pf[b] - pa[b]; return da != db ? da > db : a < b; }); }
    // games on this round's card; returns how many
    int card(int* a, int* h) const {
        if (round < SEASON_GAMES) { for (int g = 0; g < 4; g++) pairing(round, g, a[g], h[g]); return 4; }
        if (round == SEASON_GAMES) { a[0] = semi[3]; h[0] = semi[0]; a[1] = semi[2]; h[1] = semi[1]; return 2; }
        if (round == SEASON_GAMES + 1) { a[0] = final_[1]; h[0] = final_[0]; return 1; } return 0;
    }
    int myGame() const { int a[4], h[4]; int n = card(a, h); for (int i = 0; i < n; i++) if (a[i] == myTeam || h[i] == myTeam) return i; return -1; }
    static void simulate(Team* a, Team* h, u32 sd, int turns, int& sa, int& sh, bool noTie) { static Match m; for (int tries = 0; tries < 4; tries++) { m.start(a, h, C_BOT, C_BOT, turns, 1, sd + tries * 977, true); for (int i = 0; i < 6000000 && m.phase != PH_OVER; i++) m.step(SIM_DT); sa = m.score[0]; sh = m.score[1]; if (!noTie || sa != sh) break; } if (noTie && sa == sh) sh++; }
    // my == index of the game already played by the person (its score given), -1 if they had none
    void finishRound(int my, int msa, int msh, int turns) {
        int a[4], h[4]; int n = card(a, h); bool po = round >= SEASON_GAMES; int win[4] = {}, lose[4] = {}; lastN = n;
        for (int g = 0; g < n; g++) { int sa = msa, sh = msh; if (g != my) simulate(&t[a[g]], &t[h[g]], seed * 31u + season * 1009u + round * 131u + g * 17u, turns, sa, sh, po); if (po && sa == sh) sh++;
            lastA[g] = a[g]; lastH[g] = h[g]; lastSA[g] = sa; lastSH[g] = sh; win[g] = sa > sh ? a[g] : h[g]; lose[g] = sa > sh ? h[g] : a[g];
            if (!po) { pf[a[g]] += sa; pa[a[g]] += sh; pf[h[g]] += sh; pa[h[g]] += sa; if (sa == sh) { d[a[g]]++; d[h[g]]++; } else { w[win[g]]++; l[lose[g]]++; } } }
        round++;
        if (round == SEASON_GAMES) { int o[NTEAM]; order(o); for (int i = 0; i < 4; i++) semi[i] = o[i]; }
        else if (round == SEASON_GAMES + 1) { final_[0] = win[0]; final_[1] = win[1]; } else if (round == SEASON_GAMES + 2) { champ = win[0]; if (champ == myTeam) titles++; }
    }
    static int xpFor(const Line& x, bool won, bool hurler) { int v = x.contacts * 8 + x.tallies * 15 + x.dials * 30 + x.snares * 10 + (won ? 50 : 15); if (hurler) v += x.locks * 3 + x.outsGot * 10; return v; }
    int award(const Line& x, bool won) { int v = xpFor(x, won, mySlot == 0); xp += v; while (xp >= 100) { xp -= 100; points++; } addLine(seasonLine, x); addLine(careerLine, x); seasonGames++; careerGames++; return v; }
    static int cost(int rating) { return rating >= 85 ? 3 : rating >= 70 ? 2 : 1; }
    // rolls the league on: everybody drifts a little, the created player keeps every point earned
    void nextSeason() { u32 s = seed * 7919u + season; for (int i = 0; i < NTEAM; i++) for (int k = 0; k < 7; k++) { if (i == myTeam && k == mySlot) continue; for (int r = 0; r < R_COUNT; r++) t[i].p[k].r[r] = (u8)clampf(t[i].p[k].r[r] + (rnd01(s) - .45f) * 8, 25, 97); } season++; points += 3; newSeason(); }
    bool valid() const { if (magic != CAREER_MAGIC || version != CAREER_VERSION || myTeam < 0 || myTeam >= NTEAM || mySlot < 0 || mySlot > 6 || round < 0 || round > SEASON_GAMES + 2) return false;
        for (int i = 0; i < NTEAM; i++) for (int k = 0; k < 7; k++) { const Player& p = t[i].p[k]; if (p.nh > 4 || t[i].order[k] > 6 || p.first[11] || p.last[13] || p.pos > 2 || p.skin > 5) return false; for (int j = 0; j < 4; j++) if (p.hurl[j] >= H_COUNT) return false; }
        for (int i = 0; i < 4; i++) if (semi[i] >= NTEAM || (round == SEASON_GAMES && semi[i] < 0)) return false; for (int i = 0; i < 2; i++) if (final_[i] >= NTEAM || (round == SEASON_GAMES + 1 && final_[i] < 0)) return false;
        for (int i = 0; i < tmin(4, lastN); i++) if (lastA[i] < 0 || lastA[i] >= NTEAM || lastH[i] < 0 || lastH[i] >= NTEAM) return false; return lastN >= 0 && lastN <= 4 && champ < NTEAM; }
    bool save(const char* path) const { char tmp[MAX_PATH + 8]; snprintf(tmp, sizeof tmp, "%s.tmp", path); FILE* f = fopen(tmp, "wb"); if (!f) return false; bool ok = fwrite(this, sizeof *this, 1, f) == 1; fclose(f); return ok && MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING); }
    bool load(const char* path) { FILE* f = fopen(path, "rb"); if (!f) return false; bool ok = fread(this, sizeof *this, 1, f) == 1; fclose(f); return ok && valid(); }
};
