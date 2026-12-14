// game.h - the survey: days, readings, the field book, Hollis, the other survey, endings
#pragma once
#include "world.h"
#include "ui.h"
#include "audio.h"
#include "render.h"

enum Mode { M_TITLE, M_LETTER, M_PLAY, M_SLEEP, M_ENDING };
enum Ending { E_NONE, E_FIXED, E_UNMEASURED, E_LEFT };
enum BookMode { B_NONE, B_MINE, B_HIS, B_TAG };

struct Input {
    bool down[256] = {}, hit[256] = {};
    float mdx = 0, mdy = 0;
    bool lmb = false, rmb = false, lmbHit = false;
};

static const char* DEG = "\xC2\xB0";
static std::string dms(double deg, bool sign = false) {
    bool neg = deg < 0; double a = fabs(deg);
    int d = (int)a; double mf = (a - d) * 60; int m = (int)mf; int s = (int)((mf - m) * 60 + 0.5);
    if (s == 60) { s = 0; m++; } if (m == 60) { m = 0; d++; }
    return fmt("%s%d%s%02d'%02d\"", neg ? "-" : (sign ? "+" : ""), d, DEG, m, s);
}
static double wrap180(double a) { while (a > 180) a -= 360; while (a <= -180) a += 360; return a; }
static double brgOf(float dx, float dz) { double b = atan2((double)dx, (double)dz) * 180.0 / 3.14159265358979; if (b < 0) b += 360; return b; }

struct Reading { int from, to; double brg; float dist, depth, delta = 0; };
struct Stake { float x, z; int num; float tagBrg, tagDist; bool seen; };
struct Line { std::string s; bool other; bool red; };

static const int TRI[4][3] = { { 0, 1, 2 }, { 2, 3, 4 }, { 0, 1, 2 }, { -1, -1, -1 } };
static const float DAY_FLOOR[5] = { 0, 0.0f, 0.25f, 0.6f, 1.0f };
static const char* DATES[5] = { "", "Tues. 8 Dec. 1931", "Wed. 9 Dec.", "Thurs. 10 Dec.", "Fri. 11 Dec." };
static const char* WEATHER[5] = { "", "Clear. Hard frost.", "Overcast, very still.", "Bright noon.", "Bright noon." };

struct Game {
    Renderer* R = 0; Canvas* C = 0; Audio* A = 0;
    Mode mode = M_TITLE; float modeT = 0; Ending ending = E_NONE;
    float time = 0;
    // player
    float px = 0, pz = 150, py = 0, yaw = PI, pitch = -0.08f, eyeH = 1.62f, bob = 0, stepAcc = 0;
    bool crouch = false, carrying = true; float instX = 0, instZ = 0;
    float scopeT = 0; bool scoped = false;
    // survey
    int day = 1; float S = 0;
    std::vector<Reading> rd[5];       // all readings per day in order
    int slot[5][6];                   // index into rd[day] of latest reading for each required pair, -1 if none
    std::vector<Line> ledger[5];      // other-hand + notes per day
    std::string prefilled;            // day 3: the sum already written in
    bool toleranceNoted[5] = {};
    // Hollis
    float hx = 0, hz = 0, hyaw = 0; int hStation = 1; bool hVisible = true;
    // the other survey
    std::vector<Stake> stakes; int stakeNum = 41;
    // ledger stats
    int lookBehind = 0, bookOpens = 0, crouches = 0, stakesRead = 0, readingsTotal = 0;
    float stillT = 0, maxStill = 0, doorT = 0, minHollis = 1e9f, lookHollisT = 0, noInstrT = 0, yawHist[64] = {}; int yawHistI = 0; float lookCool = 0;
    std::vector<int> usedLedger;
    // ui
    BookMode book = B_NONE; int bookDay = 1, hisPage = 0; int tagIdx = -1;
    std::string toast; float toastT = 0; std::string banner; float bannerT = 0;
    std::string uiKey; float uiRedrawT = 0;
    float fadeBlack = 1, fadeWhite = 0; float endT = 0; bool paused = false; bool quitReq = false;
    bool wrapped = false; float sleepT = 0;
    float finalT = -1;
    // paces: you count your steps; the world gives you less ground for each one as it deepens
    int paces = 0, legFrom = -1, legPaces = 0; float legPath = 0; float dayWalked = 0;
    // scripted beats
    bool otherInst = false; float oiX = 0, oiZ = 0; bool oiSeen = false;
    int echoState = 0; float echoT = 0; int echoSteps = 0; std::vector<float> echoQ; bool echoTail = false;
    bool atDoorBeat = false;
    // FIXED ending: the view through someone else's instrument
    bool camOverride = false; V3 camP = { 0, 0, 0 }, camD = { 0, 0, 1 }; float obsX = 0, obsZ = 0, obsYaw = 0, obsHead = 0; bool clampHeard = false;
    // Hollis' head, watched through the scope
    float hHead = 0, hTilt = 0, watchT = 0;
    // silence: wind and water stop on the same sample
    float silenceT = 0; bool silencedToday = false;
    // he is behind you
    int followN = 0; bool followSeen = false; float followT = 0, followCool = 0; float dayT = 0;
    // paced legs between stations
    struct LegRec { int a, b, n, day; };
    std::vector<LegRec> legs; int lastAt = -1;
    float oiYaw = 0;
    float strideK() const { return 1.0f / (1.0f + 0.55f * Sv * Sv); }   // ground given per step

    // ---------- memory between runs ----------
    struct PrevRun { bool have = false; int runs = 0, ending = 0, dayReached = 0; std::string sums[4]; float floors[5] = {}; std::vector<std::string> lines; std::string user; int lookBehind = 0; };
    PrevRun prev; bool noSave = false, saved = false; std::string savePath;
    std::string userName() const {
        char b[128] = {}; DWORD n = GetEnvironmentVariableA("USERNAME", b, sizeof b);
        std::string s = (n > 0 && n < sizeof b) ? std::string(b) : std::string("the observer");
        for (auto& ch : s) if ((unsigned char)ch < 32) ch = ' ';
        return s;
    }
    void loadSave() {
        prev = PrevRun();
        if (noSave) return;
        FILE* f = fopen(savePath.c_str(), "r"); if (!f) return;
        char line[512];
        while (fgets(line, sizeof line, f)) {
            std::string s(line); while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
            size_t eq = s.find('='); if (eq == std::string::npos) continue;
            std::string k = s.substr(0, eq), v = s.substr(eq + 1);
            if (k == "runs") prev.runs = atoi(v.c_str());
            else if (k == "ending") prev.ending = atoi(v.c_str());
            else if (k == "day") prev.dayReached = atoi(v.c_str());
            else if (k == "look") prev.lookBehind = atoi(v.c_str());
            else if (k == "user") prev.user = v;
            else if (k.size() == 4 && k.compare(0, 3, "sum") == 0) { int d = k[3] - '0'; if (d >= 1 && d <= 3) prev.sums[d] = v; }
            else if (k.size() == 6 && k.compare(0, 5, "floor") == 0) { int d = k[5] - '0'; if (d >= 1 && d <= 4) prev.floors[d] = (float)atof(v.c_str()); }
            else if (k == "line") prev.lines.push_back(v);
        }
        fclose(f);
        prev.have = prev.runs > 0;
    }
    // ending: 0 = stopped mid-survey, else Ending
    void saveRun(int endingCode) {
        if (noSave || saved || mode == M_TITLE || mode == M_LETTER) return;
        saved = true;
        FILE* f = fopen(savePath.c_str(), "w"); if (!f) return;
        fprintf(f, "runs=%d\nending=%d\nday=%d\nlook=%d\nuser=%s\n", prev.runs + 1, endingCode, day, lookBehind, userName().c_str());
        for (int d = 1; d <= 3; d++) { double s = triSum(d); if (s > 0) fprintf(f, "sum%d=%s\n", d, dms(s).c_str()); }
        for (int d = 1; d <= 4; d++) if (!rd[d].empty()) fprintf(f, "floor%d=%.2f\n", d, rd[d].back().depth);
        int n = 0;
        for (int d = 1; d <= 4; d++) for (auto& l : ledger[d]) if (l.other && n < 14) { fprintf(f, "line=%s\n", l.s.c_str()); n++; }
        fclose(f);
    }

    // ---------- helpers ----------
    // S jumps on a reading; Sv (what the land shows) follows it over a few seconds, so you watch the floor sink
    float Sv = 0, day3S0 = 0, dayS0 = 0;
    float depthAt(float s) const { return 28.0f + 30.0f * s * s; }
    float depth() const { return depthAt(Sv); }
    float curvK() const { float t = clampf((Sv - 0.15f) / 0.85f, 0, 1.4f); return 0.0032f * t * t; }
    double excess(float s) const { float t = clampf(s - 0.3f, 0, 1.2f); return 125.0 * pow(t, 1.6); }
    float ground(float x, float z) const { return terrain(x, z, depth()); }
    V3 eye() const { return v3(px, py + eyeH + bob, pz); }
    V3 fwd() const { return v3(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)); }
    int atStation() const { for (int i = 0; i < 5; i++) if (len2(px - STATIONS[i].x, pz - STATIONS[i].z) < 3.0f) return i; return -1; }
    float fovY() const { return lerpf(62.0f, 5.5f, scopeT * scopeT * (3 - 2 * scopeT)) * PI / 180.0f; }
    bool onScreen(float x, float y, float z, float margin = 12, bool unscoped = false) const {
        V3 d = norm(v3(x, y, z) - eye()); float a = acosf(clampf(dot(d, fwd()), -1, 1)) * 180 / PI;
        float fy = unscoped ? 62.0f * PI / 180.0f : fovY();
        float hf = atanf(tanf(fy / 2) * 16.0f / 9.0f) * 180 / PI;
        return a < hf + margin;
    }
    void say(const std::string& s, float t = 3.5f) { toast = s; toastT = t; }
    void note(int d, const std::string& s, bool other, bool red = false) { Line l = { s, other, red }; ledger[d].push_back(l); }
    int pairIndex(int d, int from, int to) const {
        if (d < 1 || d > 3) return -1;
        const int* t = TRI[d - 1]; int k = 0;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) if (i != j) { if (t[i] == from && t[j] == to) return k; k++; }
        return -1;
    }
    void pairOf(int d, int k, int& from, int& to) const {
        const int* t = TRI[d - 1]; int c = 0;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) if (i != j) { if (c == k) { from = t[i]; to = t[j]; return; } c++; }
    }
    int doneCount(int d) const { int n = 0; for (int k = 0; k < 6; k++) if (slot[d][k] >= 0) n++; return n; }
    bool dayDone() const { return day >= 4 || doneCount(day) == 6; }
    double trueBrg(int i, int j) const { return brgOf(STATIONS[j].x - STATIONS[i].x, STATIONS[j].z - STATIONS[i].z); }
    double readingNoise(int d, int from, int to) const { return (hash2(d * 31 + from, to * 17 + 3) - 0.5) * 2.0 * (9.0 / 3600.0); }
    double observedBrg(int d, int from, int to, float s) const {
        const int* t = TRI[d - 1]; int other = -1;
        for (int i = 0; i < 3; i++) if (t[i] != from && t[i] != to) other = t[i];
        double dd = wrap180(trueBrg(from, to) - trueBrg(from, other));
        if (d == 3) { int k = pairIndex(3, from, to); if (k >= 0) s = day3S0 + 0.035f * (k + 1); }  // day 3: already decided
        double b = trueBrg(from, to) + (dd >= 0 ? 1 : -1) * excess(s) / 6.0 + readingNoise(d, from, to);
        while (b < 0) b += 360; while (b >= 360) b -= 360;
        return b;
    }
    // sum of angles from the latest readings, or <0 if incomplete
    double triSum(int d) const {
        if (d < 1 || d > 3 || doneCount(d) < 6) return -1;
        const int* t = TRI[d - 1]; double sum = 0;
        for (int v = 0; v < 3; v++) {
            int a = t[(v + 1) % 3], b = t[(v + 2) % 3];
            const Reading& ra = rd[d][slot[d][pairIndex(d, t[v], a)]];
            const Reading& rb = rd[d][slot[d][pairIndex(d, t[v], b)]];
            sum += fabs(wrap180(ra.brg - rb.brg));
        }
        return sum;
    }
    double predictSum(int d, float s0) const { // what six clean readings starting at s0 will give
        double sum = 180;
        for (int k = 0; k < 6; k++) { int f, t; pairOf(d, k, f, t); sum += excess(s0 + 0.035f * (k + 1)) / 6.0; (void)f; (void)t; }
        // noise terms, signed as observedBrg applies them, cancel per vertex differently; include them exactly
        const int* tr = TRI[d - 1];
        for (int v = 0; v < 3; v++) {
            int a = tr[(v + 1) % 3], b = tr[(v + 2) % 3];
            double ang = fabs(wrap180(trueBrg(tr[v], a) - trueBrg(tr[v], b)));
            double ba = trueBrg(tr[v], a) + readingNoise(d, tr[v], a), bb = trueBrg(tr[v], b) + readingNoise(d, tr[v], b);
            sum += fabs(wrap180(ba - bb)) - ang;
        }
        return sum;
    }

    // ---------- setup ----------
    void reset() {
        mode = M_TITLE; modeT = 0; ending = E_NONE; time = 0;
        px = 0; pz = 121; yaw = PI; pitch = -0.2f; crouch = false; carrying = true; scopeT = 0;
        loadSave(); saved = false;
        paces = 0; legFrom = -1; legPaces = 0; legPath = 0; dayWalked = 0; otherInst = false; oiSeen = false;
        echoState = 0; echoT = 0; echoSteps = 0; echoQ.clear(); echoTail = false; atDoorBeat = false; camOverride = false; clampHeard = false;
        hHead = hTilt = watchT = 0; silenceT = 0; silencedToday = false; followN = 0; followSeen = false; followT = 0; followCool = 0; dayT = 0;
        legs.clear(); lastAt = -1;
        day = 1; S = 0; Sv = 0; day3S0 = 0; pencilT = 60; for (int d = 0; d < 5; d++) { rd[d].clear(); ledger[d].clear(); for (int k = 0; k < 6; k++) slot[d][k] = -1; toleranceNoted[d] = false; }
        prefilled.clear(); stakes.clear(); stakeNum = 41;
        lookBehind = bookOpens = crouches = stakesRead = readingsTotal = 0; stillT = maxStill = doorT = lookHollisT = noInstrT = 0; minHollis = 1e9f; usedLedger.clear();
        book = B_NONE; fadeBlack = 1; fadeWhite = 0; endT = 0; paused = false; wrapped = false; finalT = -1;
        hStation = 1; placeHollisAt(1); hVisible = true; hyaw = -(float)atan2(px - hx, pz - hz);
        // one stake on the way down, already there when you arrive
        Stake s = { -3.5f, 112.0f, 41, 0, 0, false }; stakes.push_back(s); stakeNum = 40;
        py = ground(px, pz);
    }
    void placeHollisAt(int st) {
        hStation = st;
        if (st < 0) { hx = 0; hz = streamZ(0) + 0.0f; return; }
        // stand just beside the pole, on the side facing the hollow's centre
        float dx = -STATIONS[st].x, dz = -STATIONS[st].z, l = len2(dx, dz); if (l < 1) { dx = 1; dz = 0; l = 1; }
        float ox = -dz / l, oz = dx / l;
        hx = STATIONS[st].x + ox * 1.3f + dx / l * 0.4f; hz = STATIONS[st].z + oz * 1.3f + dz / l * 0.4f;
    }
    int wantedHollisStation() const {
        if (day >= 4) return -1;
        int at = atStation();
        int best = -1; float bd = 1e9f;
        for (int k = 0; k < 6; k++) {
            if (slot[day][k] >= 0) continue;
            int f, t; pairOf(day, k, f, t);
            float d = len2(px - STATIONS[f].x, pz - STATIONS[f].z);
            if (at >= 0 && f == at) d -= 1000;
            if (d < bd) { bd = d; best = t; }
        }
        return best;
    }
    void startDay(int d) {
        day = d; S = fmaxf(S, DAY_FLOOR[d]);
        wasInside = insideHut(px, pz) || d > 1;   // you wake inside; no door sound for that
        bookDay = d; dayT = 0; silencedToday = false; legFrom = -1; lastAt = -1; legPaces = 0; followCool = 40;
        if (d == 1 && prev.have) {
            note(1, "Observer returned.", true);
            if (prev.runs >= 2) note(1, fmt("Job 31/112, observation %d.", prev.runs + 1), true);
        }
        if (d > 1) {
            // wake in the bed, facing the door
            px = HUT_X - HUT_HX + WALL + 0.55f; pz = HUT_Z - HUT_HZ + WALL + 2.4f; yaw = 0.35f; pitch = -0.05f;
            py = ground(px, pz);
            int wanted = wantedHollisStation(); if (d >= 4) placeHollisAt(-1); else if (wanted >= 0) placeHollisAt(wanted);
            hVisible = carrying;
            // the other survey advanced in the night
            if (carrying) spawnStakes(4 + d * 3, true);
            // night entries
            note(d, fmt("Observer slept 0 h 00 min."), true);
            ledgerLine(d); ledgerLine(d);
        }
        Sv = S; dayS0 = S;
        if (d == 3) { day3S0 = S; prefilled = dms(predictSum(3, S)); }
        if (d == 4) {
            note(4, "Close on Stn 1.", true);
            // the other survey has reached the door
            const float off[4][2] = { { -1.6f, 1.2f }, { 1.5f, 1.6f }, { -0.4f, 2.6f }, { 2.4f, 0.5f } };
            const int num[4] = { 3, 2, 2, 2 };
            for (int i = 0; i < 4; i++) { Stake s = { HUT_X + off[i][0], HUT_Z + HUT_HZ + off[i][1], num[i], 0, 0, false }; stakes.push_back(s); }
        }
        const char* tasks[5] = { "", "Observe the triangle S1 - S2 - S3.", "Observe the triangle S3 - S4 - S5.", "Re-observe S1 - S2 - S3.", "Close on Station 1, at the stream." };
        banner = fmt("Day %d.  %s", d, tasks[d]); bannerT = 9;
    }
    void spawnStakes(int n, bool anywhere) {
        for (int i = 0; i < n && stakes.size() < 52; i++) {
            for (int tries = 0; tries < 40; tries++) {
                float a = frand() * 2 * PI, r = anywhere ? 6 + frand() * 70 : 10 + frand() * 45;
                float cx = anywhere ? (frand() < 0.5f ? HUT_X : STATIONS[rnd() % 5].x) : px, cz = anywhere ? (frand() < 0.5f ? HUT_Z : STATIONS[rnd() % 5].z) : pz;
                if (anywhere && frand() < 0.4f) { cx = px; cz = pz; }
                float x = cx + cosf(a) * r, z = cz + sinf(a) * r;
                if (len2(x, z) > 140) continue;
                if (fabsf(x - HUT_X) < HUT_HX + 1.5f && fabsf(z - HUT_Z) < HUT_HZ + 1.5f) continue;
                if (fabsf(z - streamZ(x)) < 2.0f && len2(x, z) < 80) continue;
                bool bad = false; for (int s = 0; s < 5; s++) if (len2(x - STATIONS[s].x, z - STATIONS[s].z) < 3) bad = true;
                if (bad) continue;
                float gy = ground(x, z);
                if (!anywhere && onScreen(x, gy + 0.5f, z, 20, true)) continue;
                if (len2(x - px, z - pz) < 6) continue;
                Stake s; s.x = x; s.z = z; s.num = stakeNum; s.seen = false; s.tagBrg = (float)brgOf(px - x, pz - z); s.tagDist = len2(px - x, pz - z);
                stakes.push_back(s);
                // numbers mostly fall, sometimes repeat, sometimes skip
                float r2 = frand(); if (r2 < 0.2f) {} else if (r2 < 0.85f) stakeNum--; else stakeNum -= 2;
                if (stakeNum < 2) stakeNum = 2 + (int)(rnd() % 3);
                break;
            }
        }
    }
    void ledgerLine(int d) {
        // candidates: each returns empty if it has nothing true to say
        for (int tries = 0; tries < 14; tries++) {
            int k = (int)(rnd() % 10);
            bool used = false; for (int u_ : usedLedger) if (u_ == k * 10 + d) used = true;
            if (used) continue;
            std::string s;
            switch (k) {
            case 0: if (lookBehind >= 2) s = fmt("Observer turned to look behind: %d times.", lookBehind); break;
            case 1: if (maxStill > 25) s = fmt("Observer stood still %d min %02d s.", (int)maxStill / 60, (int)maxStill % 60); break;
            case 2: if (bookOpens >= 2) s = fmt("Observer opened book: %d times.", bookOpens); break;
            case 3: if (doorT > 20) s = fmt("Observer at hut door %d min %02d s.", (int)doorT / 60, (int)doorT % 60); break;
            case 4: if (minHollis < 30) s = fmt("Observer approached staff to %.1f m.", minHollis); break;
            case 5: if (lookHollisT > 4) s = fmt("Observer looked at staff %d s.", (int)lookHollisT); break;
            case 6: s = fmt("Height of instrument %.2f m.", eyeH); break;
            case 7: if (crouches >= 1) s = fmt("Observer crouched: %d times.", crouches); break;
            case 8: if (stakesRead >= 1) s = fmt("Observer read stakes: %d.", stakesRead); break;
            case 9: if (noInstrT > 20) s = fmt("Observer without instrument %d min. No reading.", (int)(noInstrT / 60) + 1); break;
            }
            if (s.empty()) continue;
            usedLedger.push_back(k * 10 + d); note(d, s, true); return;
        }
    }

    // ---------- readings ----------
    // is the straight line from the eye to (x,y,z) free of ground and hut walls? (unwarped world)
    bool losClear(V3 e, float x, float y, float z) const {
        float hutTop = terrainRaw(HUT_X, HUT_Z, depth()) + HUT_H + 0.3f;
        for (int i = 1; i < 32; i++) {
            float t = i / 32.0f; float sx = lerpf(e.x, x, t), sy = lerpf(e.y, y, t), sz = lerpf(e.z, z, t);
            if (ground(sx, sz) > sy + 0.15f) return false;
            if (fabsf(sx - HUT_X) < HUT_HX && fabsf(sz - HUT_Z) < HUT_HZ && sy < hutTop) return false;
        }
        return true;
    }
    // what the crosshair is on: 0..4 pole, 10 = Hollis, -1 nothing
    int aimTarget(float* distOut) const {
        V3 e = eye(), f = fwd(); float K = curvK(); int best = -1; float bestA = 1e9f;
        for (int i = 0; i < 6; i++) {
            float x, z, y0, y1;
            if (i < 5 && day >= 4) continue;  // the poles are gone
            if (i < 5) { x = STATIONS[i].x; z = STATIONS[i].z; float g = ground(x, z); y0 = g + 0.3f; y1 = g + 0.3f + POLE_H; }
            else { if (!hVisible) continue; x = hx; z = hz; float g = ground(x, z); y0 = g; y1 = g + 3.0f; }
            float d2 = (x - e.x) * (x - e.x) + (z - e.z) * (z - e.z); float bend = K * d2; y0 += bend; y1 += bend;
            V3 to = v3(x - e.x, 0, z - e.z); float hd = len(to); if (hd < 2.5f) continue;
            // horizontal angle
            float ha = fabsf((float)wrap180(brgOf(to.x, to.z) - brgOf(f.x, f.z)));
            float aimY = e.y + f.y / len2(f.x, f.z) * hd;
            float tol = 0.5f + 40.0f / hd * 0.05f;
            if (ha < tol && aimY > y0 - 0.3f && aimY < y1 + 0.3f && ha < bestA && losClear(e, x, clampf(aimY, y0, y1) - bend, z)) { bestA = ha; best = i < 5 ? i : 10; if (distOut) *distOut = hd; }
        }
        return best;
    }
    void takeReading() {
        float dist = 0; int tgt = aimTarget(&dist);
        if (day >= 4 && tgt == 10) { finalReading(); return; }
        int at = atStation();
        if (tgt == 10) { say(fmt("Staff: %.2f m.", eyeH)); A->play(SFX_CLICK, 0.6f); return; }
        if (tgt < 0) { say(day >= 4 ? "The poles are gone. Station 1 is at the stream." : "Nothing in the crosshair to read (it must be in plain sight)."); return; }
        if (at < 0) { say("You are not set up over a station."); return; }
        if (tgt == at) return;
        A->play(SFX_CLICK, 0.8f); A->play(SFX_PENCIL, 0.9f, 0.3f);
        float before = depthAt(S);
        S += 0.035f; readingsTotal++;
        Reading r; r.from = at; r.to = tgt;
        int k = day <= 3 ? pairIndex(day, at, tgt) : -1;
        if (k >= 0) r.brg = observedBrg(day, at, tgt, S);
        else r.brg = trueBrg(at, tgt) + (frand() - 0.5f) * excess(S) / 3.0;
        float td = len2(STATIONS[tgt].x - STATIONS[at].x, STATIONS[tgt].z - STATIONS[at].z);
        r.dist = td * (1.0f + 0.12f * S * S) + (hash2(day * 7 + at, tgt) - 0.5f) * 0.02f;
        r.depth = depthAt(S); r.delta = r.depth - before;
        rd[day].push_back(r);
        bool repeat = false;
        if (k >= 0) { repeat = slot[day][k] >= 0; slot[day][k] = (int)rd[day].size() - 1; }
        say(fmt("%s to %s:  %s   %.2f m", STATIONS[at].name, STATIONS[tgt].name, dms(r.brg).c_str(), r.dist));
        if (carrying && day >= 2 && frand() < 0.85f) spawnStakes(1 + (int)(rnd() % 2), false);
        if (day == 1 && readingsTotal == 3) spawnStakes(1, false);
        if (day == 2 && !otherInst && doneCount(2) >= 2) {
            // a second theodolite, set up and levelled, where there was none
            const float cand[4][2] = { { -62, 44 }, { 70, -30 }, { -20, -70 }, { 60, 62 } };
            for (auto& c2 : cand) {
                float gy2 = ground(c2[0], c2[1]);
                if (!onScreen(c2[0], gy2 + 1, c2[1], 25, true) && len2(px - c2[0], pz - c2[1]) > 25) { otherInst = true; oiX = c2[0]; oiZ = c2[1]; oiYaw = (float)atan2(px - oiX, pz - oiZ); break; }
            }
        }
        if (frand() < (day == 1 ? 0.25f : 0.65f)) ledgerLine(day);
        if (doneCount(day) == 6 && day <= 3) {
            double s = triSum(day), err = s - 180.0;
            if (!repeat) {
                if (fabs(err) <= 1.0 / 60.0) { note(day, "Closed within tolerance. Return to hut.", false); say("Triangle closed. Return to the hut to sleep.", 5); }
                else if (!toleranceNoted[day]) { toleranceNoted[day] = true; note(day, "Exceeds tolerance. Re-observe?", false, true); say("The triangle does not close. (Tab: field book)", 5); }
            } else note(day, fmt("Re-observed: %s", dms(s).c_str()), false, true);
            if (day == 3 && !repeat) note(3, fabs(s - predictSum(3, day3S0)) < 1.0 / 3600 ? "As entered." : "Not as entered. Observer re-observed.", true);
        }
    }
    void finalReading() {
        A->play(SFX_CLICK, 0.8f); A->play(SFX_PENCIL, 1.0f);
        Reading r; r.from = -1; r.to = -1; r.brg = 0; r.dist = 0; r.depth = depthAt(S); rd[4].push_back(r);
        note(4, fmt("Staff %.2f.  Height of instrument %.2f.", eyeH, eyeH), true);
        note(4, "Closed. Misclosure nil.", true);
        note(4, "Station 1 = Observer.", true);
        ending = E_FIXED; finalT = 0;
        book = B_NONE;
    }

    // ---------- update ----------
    void update(float dt, Input& in) {
        time += dt; modeT += dt;
        if (toastT > 0) toastT -= dt; if (bannerT > 0) bannerT -= dt;
        A->master = 1;
        switch (mode) {
        case M_TITLE:
            fadeBlack = fmaxf(0, fadeBlack - dt * 0.5f);
            if ((in.lmbHit || in.hit[VK_RETURN] || in.hit[VK_SPACE]) && modeT > 0.8f) { mode = M_LETTER; modeT = 0; A->play(SFX_PAGE); }
            A->windVol = 0.35f; A->streamVol = 0;
            return;
        case M_LETTER:
            if ((in.lmbHit || in.hit[VK_RETURN] || in.hit[VK_SPACE]) && modeT > 1.0f) { mode = M_PLAY; modeT = 0; fadeBlack = 1; startDay(1); bannerT = 9; A->play(SFX_PAGE); }
            return;
        case M_SLEEP:
            sleepT += dt;
            fadeBlack = clampf(sleepT < 5.5f ? sleepT / 1.5f : 1 - (sleepT - 5.5f) / 2.0f, 0, 1);
            A->windVol = 0.1f;
            if (sleepT > 3.0f && day == sleepFrom) { startDay(day + 1); }
            if (sleepT > 7.5f) { mode = M_PLAY; fadeBlack = 0; }
            return;
        case M_ENDING:
            endT += dt;
            if (endT > 4 && (in.hit[VK_RETURN] || in.lmbHit)) { reset(); }
            return;
        default: break;
        }
        // ---- play ----
        fadeBlack = fmaxf(0, fadeBlack - dt * 0.6f);
        if (finalT >= 0) { // the last reading has been taken: now somebody else is looking through an instrument
            finalT += dt;
            A->windVol = 0; A->streamVol = 0;
            if (finalT < 2.2f) { scoped = true; scopeT = clampf(scopeT + dt * 3, 0, 1); fadeBlack = clampf((finalT - 1.5f) / 0.5f, 0, 1); }
            else {
                if (!camOverride) setupFinalCam();
                scopeT = 1;
                fadeBlack = clampf(1 - (finalT - 2.8f) / 1.5f, 0, 1);
                float ht = clampf((finalT - 8.0f) / 4.0f, 0, 1); obsHead = ht * ht * (3 - 2 * ht) * obsHeadTarget;
                if (finalT > 12.3f && !clampHeard) { clampHeard = true; A->play(SFX_CLICK, 1.3f, 0, 0.92f); }   // closer than any click before it
                A->slapGain = 0; A->indoor = 0;
                if (finalT > 13.6f) fadeWhite = 1;   // cut, not fade
            }
            if (finalT > 15.0f) { saveRun(E_FIXED); mode = M_ENDING; endT = 0; }
            return;
        }
        if (in.hit[VK_ESCAPE]) { if (book != B_NONE) book = B_NONE; else paused = !paused; in.hit[VK_ESCAPE] = false; }
        if (paused) { if (in.hit['Q']) quitReq = true; A->master = 0.25f; return; }
        // the land catches up with the figures
        Sv += (S - Sv) * (1 - expf(-dt * 0.8f)); if (fabsf(S - Sv) < 1e-4f) Sv = S;
        // books / tags
        if (in.hit[VK_TAB]) {
            if (book == B_NONE) { book = B_MINE; bookDay = day; bookOpens++; A->play(SFX_PAGE, 0.7f); }
            else { book = B_NONE; A->play(SFX_PAGE, 0.5f); }
        }
        if (book == B_MINE) {
            if (in.hit['A'] && bookDay > 1) { bookDay--; A->play(SFX_PAGE, 0.6f); }
            if (in.hit['D'] && bookDay < day) { bookDay++; A->play(SFX_PAGE, 0.6f); }
        } else if (book == B_HIS) {
            if (in.hit['A'] && hisPage > 0) { hisPage--; A->play(SFX_PAGE, 0.6f); }
            if (in.hit['D'] && hisPage < 1) { hisPage++; A->play(SFX_PAGE, 0.6f); }
            if (in.hit['E']) { book = B_NONE; in.hit['E'] = false; }
        } else if (book == B_TAG) {
            if (in.hit['E'] || len2(px - stakes[tagIdx].x, pz - stakes[tagIdx].z) > 3) { book = B_NONE; in.hit['E'] = false; }
        }
        bool reading = book != B_NONE;
        // look
        float sens = 0.0022f * lerpf(1.0f, 0.1f, scopeT);
        if (!reading) { yaw += in.mdx * sens; pitch = clampf(pitch - in.mdy * sens, -1.45f, 1.45f); }
        if (yaw > PI) yaw -= 2 * PI; if (yaw < -PI) yaw += 2 * PI;
        // scope
        scoped = in.rmb && carrying && !reading;
        scopeT = clampf(scopeT + (scoped ? dt : -dt) * 3.0f, 0, 1);
        if (scoped && scopeT > 0.9f && in.lmbHit) takeReading();
        if (finalT >= 0) return;
        // watching him through the glass
        if (scopeT > 0.9f && hVisible && aimTarget(0) == 10) {
            if (day >= 2 && !silencedToday) { silencedToday = true; A->cut = true; silenceT = 7; }
            watchT += dt;
            if (day >= 2 && watchT > 2.5f) hTilt = fminf(0.38f, (watchT - 2.5f) * 0.09f);   // the head goes over to one side, slowly
        }
        // crouch
        bool wantCrouch = in.down[VK_CONTROL] || in.down['C'];
        if (wantCrouch && !crouch) crouches++;
        crouch = wantCrouch;
        eyeH = lerpf(eyeH, crouch ? 1.0f : 1.62f, 1 - expf(-dt * 10));
        // move
        float mx = 0, mz = 0;
        if (!reading && scopeT < 0.05f) {
            if (in.down['W']) mz += 1; if (in.down['S']) mz -= 1; if (in.down['D']) mx += 1; if (in.down['A']) mx -= 1;
        }
        float ml = len2(mx, mz);
        float speed = (in.down[VK_SHIFT] ? 1.4f : (crouch ? 1.2f : 2.9f)) * strideK();
        float ox = px, oz = pz;
        if (ml > 0) {
            mx /= ml; mz /= ml;
            float fx = sinf(yaw), fz = cosf(yaw), rx = cosf(yaw), rz = -sinf(yaw);
            float vx = (fx * mz + rx * mx) * speed, vz = (fz * mz + rz * mx) * speed;
            // slope: harder going uphill
            float g0 = ground(px, pz), g1 = ground(px + vx * 0.2f, pz + vz * 0.2f);
            float up = (g1 - g0) / (speed * 0.2f); vx *= clampf(1 - up * 0.8f, 0.45f, 1.1f); vz *= clampf(1 - up * 0.8f, 0.45f, 1.1f);
            px += vx * dt; pz += vz * dt;
            if (len2(px - hx, pz - hz) < 0.6f && hVisible) { float dx = px - hx, dz = pz - hz, d = len2(dx, dz); if (d > 1e-3f) { px = hx + dx / d * 0.6f; pz = hz + dz / d * 0.6f; } }
            if (!carrying) { float dx = px - instX, dz = pz - instZ, d = len2(dx, dz); if (d < 0.35f && d > 1e-3f) { px = instX + dx / d * 0.35f; pz = instZ + dz / d * 0.35f; } }
            if (otherInst) { float dx = px - oiX, dz = pz - oiZ, d = len2(dx, dz); if (d < 0.45f && d > 1e-3f) { px = oiX + dx / d * 0.45f; pz = oiZ + dz / d * 0.45f; } }
            collide(px, pz, 0.35f);
        }
        float moved = len2(px - ox, pz - oz);
        // a pace is a pace: the same stride and rhythm, but each one buys less ground as the hollow deepens
        float stride = 1.05f * strideK();
        stepAcc += moved; bob = sinf(stepAcc / stride * PI) * 0.025f * clampf(moved / dt / (2.8f * strideK()), 0, 1);
        if (stepAcc > stride) {
            stepAcc -= stride; paces++; legPaces++;
            stepSide = -stepSide;   // left foot, right foot
            bool flags = insideHut(px, pz);
            A->play(flags ? SFX_STEP_IN : SFX_STEP, (crouch ? 0.45f : 0.75f) * (0.8f + 0.4f * frand()), stepSide * 0.06f, 0.95f + frand() * 0.1f);
            float interval = clampf(time - lastStepTime, 0.25f, 0.8f); lastStepTime = time;
            // the other walker keeps its own, slightly slower stride: it starts on your off-beat, drifts, and locks onto your step
            if (echoState == 1) {
                if (echoSteps == 0) echoOff = interval * 0.5f;
                echoQ.push_back(time + echoOff); echoOff += interval * 0.03f;
                if (++echoSteps >= 18) echoState = 2;
            }
        }
        dayT += dt;
        // day 2: for a stretch, there is a second set of steps a beat behind yours. When you stop, it takes one more.
        if (day == 2 && echoState == 0 && dayT > 25 && legPaces > 20 && atStation() < 0 && !insideHut(px, pz) && moved > 0.001f) { echoState = 1; echoSteps = 0; echoSide = frand() < 0.5f ? -1.0f : 1.0f; }
        if (echoState == 2 && moved < 0.0005f) { echoQ.push_back(time + 0.8f); echoState = 3; echoT = time + 4.0f; }
        if (echoState == 3 && time > echoT) { echoState = 4; note(2, fmt("Paces, observer: %d.   Paces, other: %d.", paces, paces + 1), true); A->playEx(SFX_PENCIL, 0.45f, 0.5f, 1, 900); }
        for (size_t i = 0; i < echoQ.size();) {
            // a few metres behind, a little off to one side: duller, quieter, no near high end
            if (time >= echoQ[i]) { A->playEx(SFX_STEP, 0.33f, echoSide * 0.28f, 0.97f, 2400); echoQ[i] = echoQ.back(); echoQ.pop_back(); }
            else i++;
        }
        // legs between stations, counted in paces
        {
            int atS = atStation();
            if (atS != lastAt) {
                if (atS >= 0 && legFrom >= 0 && atS != legFrom && legPaces > 5) recordLeg(legFrom, atS, legPaces);
                if (atS < 0 && lastAt >= 0) { legFrom = lastAt; legPaces = 0; }
                lastAt = atS;
            }
        }
        float gy = ground(px, pz);
        py = gy;
        // the rim
        float r = len2(px, pz);
        bool wrapRim = carrying && S > 0.3f;
        if (r > 172) { px *= 172 / r; pz *= 172 / r; r = 172; }
        if (wrapRim && r > 150.0f) {
            float k = 132.0f / r; px = -px * k; pz = -pz * k; py = ground(px, pz); r = 132; wrapped = true;
            note(day, "Observer left by the north path. Observer returned by the south. Instrument returned with him.", true);
            A->playEx(SFX_PENCIL, 0.5f, 0.4f, 1, 900);
        }
        if (!wrapRim && r > 165.0f) { endGame(carrying ? E_LEFT : (S > 0.3f ? E_UNMEASURED : E_LEFT)); return; }
        // instrument
        if (in.hit['G'] && !reading) {
            if (carrying) {
                carrying = false; instX = px + sinf(yaw) * 0.6f; instZ = pz + cosf(yaw) * 0.6f; collide(instX, instZ, 0.25f);
                A->play(SFX_THUD, 0.7f); say("You set the theodolite down.");
            }
            else if (len2(px - instX, pz - instZ) < 2.5f) { carrying = true; A->play(SFX_LIFT, 0.7f); say("You pick up the theodolite."); }
            else say("The theodolite is where you left it.");
        }
        // interact
        if (in.hit['E'] && !reading) interact();
        // Hollis
        updateHollis(dt);
        // the second instrument is always sighted on you; it only moves while it is out of sight
        if (otherInst && !onScreen(oiX, ground(oiX, oiZ) + 1.4f, oiZ, 10)) oiYaw = (float)atan2(px - oiX, pz - oiZ);
        // stakes: tags point at where you were while the stake was out of sight
        for (auto& s : stakes) {
            float gy2 = ground(s.x, s.z);
            if (!onScreen(s.x, gy2 + 0.5f, s.z, 5) || len2(px - s.x, pz - s.z) > 160) { s.tagBrg = (float)brgOf(px - s.x, pz - s.z); s.tagDist = len2(px - s.x, pz - s.z); }
        }
        // ledger stats (yaw sampled every 50 ms, compared with 0.6 s ago)
        yawSampleT += dt;
        if (yawSampleT >= 0.05f) { yawSampleT = 0; yawHist[yawHistI] = yaw; yawHistI = (yawHistI + 1) % 64; }
        float yawOld = yawHist[(yawHistI + 64 - 12) % 64];
        lookCool -= dt;
        // now and then the other hand writes while you walk; you can hear it if the book is in your pocket
        pencilT -= dt;
        if (pencilT <= 0) { pencilT = 70 + frand() * 60; if (carrying && day >= 2) { size_t n = ledger[day].size(); ledgerLine(day); if (ledger[day].size() > n) A->playEx(SFX_PENCIL, 0.45f, 0.55f, 1, 900); } }   // in your coat pocket: easy to doubt
        if (lookCool <= 0 && fabsf((float)wrap180((yaw - yawOld) * 180 / PI)) > 120) { lookBehind++; lookCool = 1.5f; }
        if (moved < 0.001f && !reading) { stillT += dt; if (stillT > maxStill) maxStill = stillT; } else stillT = 0;
        if (len2(px - HUT_X, pz - (HUT_Z + HUT_HZ)) < 2.5f) doorT += dt;
        if (!carrying) noInstrT += dt;
        if (hVisible) {
            float dh = len2(px - hx, pz - hz); if (dh < minHollis) minHollis = dh;
            V3 d = norm(v3(hx, ground(hx, hz) + 1.5f, hz) - eye());
            if (dot(d, fwd()) > cosf(8 * PI / 180)) lookHollisT += dt;
        }
        // sound
        bool inside = insideHut(px, pz);
        if (inside != wasInside) { wasInside = inside; A->play(SFX_DOOR, 0.6f, 0.0f, 1.0f); }   // through the doorway
        // carrying, the air goes still as the hollow deepens, but never quite dead: the silence needs something to take away
        float wind = carrying ? fmaxf(0.16f, 0.5f * (1 - S)) : 0.6f;
        A->indoor = inside ? 1.0f : 0.0f;
        {   // a faint slap off the hollow's wall, timed by the real distance to it. As it deepens, it comes back late.
            float rr = len2(px, pz), wallD = fmaxf(8.0f, 135.0f - rr);
            A->slapDelay = clampf(2 * wallD / 343.0f * (1 + 0.9f * fmaxf(0.0f, S - 0.5f)), 0.05f, 0.9f);
            A->slapGain = (silenceT > 0 || finalT >= 0) ? 0.0f : 0.09f;
        }
        // breathing, only when you have stood still a while; you hear it most in the silences
        if (stillT > 8 && !reading) { breathT -= dt; if (breathT <= 0) { breathT = 3.4f + frand() * 1.2f; A->play(SFX_BREATH, 0.5f); } } else breathT = 1.0f;
        // a far crow on the first day, rarer on the second, then nothing. Hollis never makes a sound.
        crowT -= dt;
        if (crowT <= 0) { crowT = (day == 1 ? 60 : 150) + frand() * (day == 1 ? 120 : 150); if (day <= 2 && silenceT <= 0 && !inside) A->playEx(SFX_CROW, 0.14f, frand() * 1.4f - 0.7f, 1, 1600); }
        float sd = fabsf(pz - streamZ(px));
        float stream = clampf(1 - sd / 35.0f, 0, 1) * clampf(1 - (len2(px, pz) - 60) / 40, 0, 1) * (S < 0.68f ? 0.8f : 0.0f) * (inside ? 0.3f : 1);
        if (silenceT > 0) { silenceT -= dt; wind = 0; stream = 0; }
        A->windVol = wind; A->streamVol = stream;
        float sdx = 0, sdz = streamZ(px) - pz; float brs = (float)brgOf(sdx, sdz) * PI / 180; A->streamPan = clampf(sinf(brs - yaw) * 0.7f, -0.7f, 0.7f);
    }
    float yawSampleT = 0, pencilT = 60, breathT = 1, crowT = 40, lastStepTime = 0, echoOff = 0, stepSide = 1, echoSide = 1; bool wasInside = false;
    int sleepFrom = 0;
    void interact() {
        float bedX = HUT_X - HUT_HX + WALL + 0.5f, bedZ = HUT_Z - HUT_HZ + WALL + 1.0f;
        float tabX = HUT_X + HUT_HX - WALL - 0.45f, tabZ = HUT_Z - HUT_HZ + WALL + 0.95f;
        if (!carrying && len2(px - instX, pz - instZ) < 2.2f) { carrying = true; A->play(SFX_LIFT, 0.7f); say("You pick up the theodolite."); return; }
        if (otherInst && len2(px - oiX, pz - oiZ) < 2.2f) {
            if (!oiSeen) { oiSeen = true; note(day, "Second instrument. Sighted on observer.", true); A->play(SFX_PENCIL, 0.3f, 0.4f); }
            say("Another theodolite, levelled and clamped. The number on its plate is the number on yours. It is sighted on where you are standing.", 7);
            A->play(SFX_CLICK, 0.5f); return;
        }
        for (size_t i = 0; i < stakes.size(); i++) if (len2(px - stakes[i].x, pz - stakes[i].z) < 2.2f) {
            stakes[i].tagBrg = (float)brgOf(px - stakes[i].x, pz - stakes[i].z); stakes[i].tagDist = len2(px - stakes[i].x, pz - stakes[i].z);
            book = B_TAG; tagIdx = (int)i; stakesRead++; A->play(SFX_PAGE, 0.3f); return;
        }
        if (len2(px - tabX, pz - tabZ) < 1.9f) { book = B_HIS; hisPage = 0; A->play(SFX_PAGE, 0.7f); return; }
        if (len2(px - bedX, pz - bedZ) < 1.9f) {
            if (day >= 4) { say("You cannot sleep."); return; }
            if (!dayDone()) { say(fmt("The day's readings are not done (%d of 6).", doneCount(day))); return; }
            mode = M_SLEEP; sleepT = 0; sleepFrom = day; book = B_NONE; A->play(SFX_CLOTH, 0.8f); return;
        }
    }
    void updateHollis(float dt) {
        (void)dt;
        bool want = carrying;
        int ws = wantedHollisStation();
        if (ws < 0 && day < 4) ws = hStation;   // day's work done: he stays where he is
        float gy = ground(hx, hz);
        bool hereSeen = hVisible && onScreen(hx, gy + 1.2f, hz, 15);
        if (!want) { if (!hereSeen) hVisible = false; return; }
        // what the head does: tilt resets only while nobody is looking. From day 3 it keeps its face on you, whatever the body does.
        if (!hereSeen) { watchT = 0; hTilt = 0; }
        if (day >= 3 && hVisible) {
            float want2 = (float)wrap180((-(float)atan2(px - hx, pz - hz) - hyaw) * 180 / PI) * PI / 180;
            hHead += clampf(want2 - hHead, -0.35f * dt, 0.35f * dt);
        } else if (!hereSeen) hHead = 0;
        // he is behind you
        followCool -= dt;
        if (hStation == -3) {
            followT += dt;
            bool really = hVisible && onScreen(hx, gy + 1.4f, hz, -4);
            if (really && !followSeen) {
                followSeen = true; A->cut = true; silenceT = fmaxf(silenceT, 6);
                note(day, fmt("Staff held %.1f m behind observer.", len2(px - hx, pz - hz)), true);
            }
            if ((followSeen && !hereSeen) || (!followSeen && followT > 45)) { hVisible = false; hStation = day >= 4 ? -1 : 1; followCool = 90; }
            return;
        }
        int maxFollow = day == 3 ? 1 : (day >= 4 ? 2 : 0);
        if (followN < maxFollow && followCool <= 0 && dayT > 45 && hVisible && !hereSeen && atStation() < 0 && !insideHut(px, pz) && finalT < 0) {
            followCool = 3;
            float D = day == 3 ? 21.0f : (followN == 0 ? 15.0f : 8.0f);
            V3 f = fwd(); float fl = len2(f.x, f.z);
            for (int k = 0; k < 6 && fl > 0.2f; k++) {
                float ang = (float)(k % 3 - 1) * 0.4f, DD = D * (k < 3 ? 1.0f : 0.6f);
                float dx = -f.x / fl, dz = -f.z / fl, ca2 = cosf(ang), sa2 = sinf(ang);
                float rx = dx * ca2 - dz * sa2, rz = dx * sa2 + dz * ca2;
                float bx = px + rx * DD, bz = pz + rz * DD, by = ground(bx, bz);
                bool ok = len2(bx, bz) < 135 && !onScreen(bx, by + 1.2f, bz, 25, true) && losClear(eye(), bx, by + 1.6f, bz)
                          && !(fabsf(bx - HUT_X) < HUT_HX + 1.5f && fabsf(bz - HUT_Z) < HUT_HZ + 1.5f) && fabsf(bz - streamZ(bx)) > 2.0f;
                if (ok) {
                    hx = bx; hz = bz; hStation = -3; followSeen = false; followT = 0; followN++;
                    hyaw = -(float)atan2(px - hx, pz - hz); hHead = 0; hTilt = 0;
                    if (day >= 4) echoQ.push_back(time + 1.2f);   // one step that is not yours
                    return;
                }
            }
        }
        if (!hVisible) { // reappear only out of sight
            float nx, nz; int st = day >= 4 ? -1 : ws;
            float sx = hx, sz = hz; placeHollisAt(st); nx = hx; nz = hz; hx = sx; hz = sz;
            if (!onScreen(nx, ground(nx, nz) + 1.2f, nz, 15) && len2(px - nx, pz - nz) > 12) { placeHollisAt(st); hVisible = true; }
            return;
        }
        if (ws != hStation && day < 4) {
            float sx = hx, sz = hz; int old = hStation;
            placeHollisAt(ws); float nx = hx, nz = hz; hx = sx; hz = sz; hStation = old;
            bool newSeen = onScreen(nx, ground(nx, nz) + 1.2f, nz, 15);
            if (!hereSeen && !newSeen && len2(px - nx, pz - nz) > 15 && len2(px - hx, pz - hz) > 8) placeHollisAt(ws);
        }
        // he never lets you stand next to him for long: once you are close and look away, he is at another station
        if (day < 4 && !hereSeen && len2(px - hx, pz - hz) < 8) {
            const int* t = TRI[day - 1]; int best = -1; float bd = 0;
            for (int i = 0; i < 3; i++) {
                int st = t[i]; if (st == hStation) continue;
                float sx = hx, sz = hz; int old = hStation; placeHollisAt(st); float nx = hx, nz = hz; hx = sx; hz = sz; hStation = old;
                float d = len2(px - nx, pz - nz);
                if (d > 15 && d > bd && !onScreen(nx, ground(nx, nz) + 1.2f, nz, 15)) { bd = d; best = st; }
            }
            if (best >= 0) placeHollisAt(best);
        }
        if (!hereSeen) hyaw = -(float)atan2(px - hx, pz - hz);
    }
    void endGame(Ending e) { ending = e; mode = M_ENDING; endT = 0; book = B_NONE; saveRun((int)e); }
    float obsHeadTarget = 0;
    void recordLeg(int a, int b, int n) {
        int first = -1;
        for (auto& l : legs) if ((l.a == a && l.b == b) || (l.a == b && l.b == a)) { first = l.n; break; }
        LegRec r = { a, b, n, day }; legs.push_back(r);
        note(day, fmt("Paced %s - %s: %d.", STATIONS[a].name, STATIONS[b].name, n), false);
        if (first > 0 && n > first * 1.06f) note(day, fmt("Was %d.", first), true);
        say(fmt("%s.   %d paces from %s.", STATIONS[b].name, n, STATIONS[a].name), 4);
    }
    // the closing shot: from behind and some way off, through a scope, a figure at an instrument
    void setupFinalCam() {
        camOverride = true; hVisible = false;
        obsX = px; obsZ = pz;
        float tx = hx, tz = hz;
        obsYaw = -(float)atan2(tx - obsX, tz - obsZ);
        float bx = obsX - tx, bz = obsZ - tz, bl = len2(bx, bz); if (bl < 1e-3f) { bx = 0; bz = 1; bl = 1; }
        bx /= bl; bz /= bl;
        const float Ds[6] = { 48, 38, 30, 22, 15, 9 };
        float oy = ground(obsX, obsZ) + 1.35f;
        camP = v3(obsX + bx * 9, ground(obsX + bx * 9, obsZ + bz * 9) + 1.5f, obsZ + bz * 9);
        // prefer a near-level sightline (so you see a back, not the top of a hat); try a few angles off straight behind
        bool found = false;
        for (int pass = 0; pass < 2 && !found; pass++)
            for (float side : { 0.12f, -0.35f, 0.45f, -0.7f, 0.8f, -1.3f, 1.4f, -2.4f, 2.6f })
                for (float D : Ds) {
                    if (found) break;
                    float cx = obsX + bx * D + bz * D * side, cz = obsZ + bz * D - bx * D * side;
                    if (len2(cx, cz) > 140) continue;
                    if (fabsf(cx - HUT_X) < HUT_HX + 1 && fabsf(cz - HUT_Z) < HUT_HZ + 1) continue;
                    V3 c = v3(cx, ground(cx, cz) + 1.5f, cz);
                    float hd = len2(cx - obsX, cz - obsZ);
                    if (pass == 0 && fabsf(c.y - oy) > hd * 0.3f) continue;
                    if (losClear(c, obsX, oy, obsZ) && losClear(c, obsX, oy - 0.9f, obsZ)) { camP = c; found = true; }
                }
        float hd = len2(obsX - camP.x, obsZ - camP.z);
        camD = norm(v3(obsX - camP.x, oy - 0.1f + curvK() * hd * hd - camP.y, obsZ - camP.z));
        float toCam = -(float)atan2(camP.x - obsX, camP.z - obsZ);
        obsHeadTarget = (float)wrap180((toCam - obsYaw) * 180 / PI) * PI / 180 * 0.93f;
    }

    // ---------- frame data ----------
    void fillUniforms(Uniforms* U, float aspect) {
        memset(U, 0, sizeof(Uniforms));
        V3 e = camOverride ? camP : eye(), f = camOverride ? camD : fwd(), rgt = norm(cross(v3(0, 1, 0), f)), up = cross(f, rgt);   // +x is screen-right when facing north, as on the map
        float th = tanf(fovY() / 2);
        U->cam[0] = e.x; U->cam[1] = e.y; U->cam[2] = e.z; U->cam[3] = time;
        U->right[0] = rgt.x; U->right[1] = rgt.y; U->right[2] = rgt.z; U->right[3] = th * aspect;
        U->up[0] = up.x; U->up[1] = up.y; U->up[2] = up.z; U->up[3] = th;
        U->fwd[0] = f.x; U->fwd[1] = f.y; U->fwd[2] = f.z;
        U->res[0] = (float)R->sw; U->res[1] = (float)R->sh; U->res[2] = (float)R->ext.width; U->res[3] = (float)R->ext.height;
        float K = curvK();
        U->world[0] = K; U->world[1] = depth();
        V3 sun; float overcast, fog, bright, frost, shadow; float tint[3];
        int d = mode == M_TITLE || mode == M_LETTER ? 1 : day;
        if (d == 1) { sun = v3(0.55f, 0.34f, -0.76f); overcast = 0.0f; fog = 0.0017f; bright = 1.0f; frost = 1; shadow = 1; tint[0] = 0.96f; tint[1] = 0.99f; tint[2] = 1.04f; }
        else if (d == 2) { sun = v3(0.25f, 0.75f, -0.5f); overcast = 0.9f; fog = 0.0032f; bright = 0.95f; frost = 0.15f; shadow = 0.25f; tint[0] = 0.96f; tint[1] = 0.98f; tint[2] = 1.0f; }
        else if (d == 3) { sun = v3(0.02f, 1.0f, 0.03f); overcast = 0.12f; fog = 0.0016f; bright = 1.1f; frost = 0; shadow = 0; tint[0] = 1.02f; tint[1] = 1.0f; tint[2] = 0.96f; }
        else { sun = v3(0.0f, 1.0f, 0.0f); overcast = 0.08f; fog = 0.0021f; bright = 1.15f; frost = 0; shadow = 0; tint[0] = 1.0f; tint[1] = 1.01f; tint[2] = 0.97f; }
        sun = norm(sun);
        U->world[2] = fog; U->world[3] = bright;
        U->sun[0] = sun.x; U->sun[1] = sun.y; U->sun[2] = sun.z;
        U->tint[0] = tint[0]; U->tint[1] = tint[1]; U->tint[2] = tint[2]; U->tint[3] = overcast;
        U->fx[0] = scopeT; U->fx[1] = fadeBlack; U->fx[2] = fadeWhite; U->fx[3] = 0.055f;
        float rimFog = (carrying && S > 0.3f) ? smooth01(118.0f, 149.0f, len2(px, pz)) : 0.0f;
        U->fx2[0] = 1; U->fx2[1] = frost; U->fx2[2] = shadow; U->fx2[3] = rimFog;
        // props
        int n = 0; float fovScale = th / tanf(31.0f * PI / 180);
        // cull props well outside the horizontal view (every pixel tests every prop). Hut boxes stay: they cast shadows.
        float fh = len2(f.x, f.z), cullCos = cosf(fminf(1.55f, atanf(th * aspect) + 0.35f));
        bool cull = fh > 0.6f && !camOverride;
        auto add = [&](float x, float y, float z, float type, float a, float b, float c, float w) {
            if (n >= MAXPROP) return;
            float d2 = (x - e.x) * (x - e.x) + (z - e.z) * (z - e.z);
            if (cull && type != 3 && d2 > 36) { float dl = sqrtf(d2); if (((x - e.x) * f.x + (z - e.z) * f.z) / (dl * fh) < cullCos) return; }
            U->prop[n][0] = x; U->prop[n][1] = y + K * d2; U->prop[n][2] = z; U->prop[n][3] = type;
            U->prop2[n][0] = a; U->prop2[n][1] = b; U->prop2[n][2] = c; U->prop2[n][3] = w; n++;
        };
        float hutY = terrainRaw(HUT_X, HUT_Z, depth()) - 0.05f;
        // hut
        {
            float x0 = HUT_X - HUT_HX, x1 = HUT_X + HUT_HX, z0 = HUT_Z - HUT_HZ, z1 = HUT_Z + HUT_HZ, yb = hutY - 0.6f, yt = hutY + HUT_H;
            float hy = (yt - yb) / 2, cy = (yt + yb) / 2;
            add(HUT_X, cy, z0 + WALL / 2, 3, HUT_HX, hy, WALL / 2, 0);
            add(x0 + WALL / 2, cy, HUT_Z, 3, WALL / 2, hy, HUT_HZ, 0);
            add(x1 - WALL / 2, cy, HUT_Z, 3, WALL / 2, hy, HUT_HZ, 0);
            float lw = (HUT_X - DOOR_HW - x0) / 2; add(x0 + lw, cy, z1 - WALL / 2, 3, lw, hy, WALL / 2, 0);
            float rw = (x1 - HUT_X - DOOR_HW) / 2; add(x1 - rw, cy, z1 - WALL / 2, 3, rw, hy, WALL / 2, 0);
            add(HUT_X, hutY + 2.15f, z1 - WALL / 2, 3, DOOR_HW, 0.35f, WALL / 2, 0);                       // lintel
            add(HUT_X, yt + 0.15f, HUT_Z, 3, HUT_HX + 0.35f, 0.15f, HUT_HZ + 0.35f, 1);                     // turf roof
            float bx = x0 + WALL + 0.5f, bz = z0 + WALL + 1.0f;
            add(bx, hutY + 0.22f, bz, 3, 0.48f, 0.22f, 0.98f, 2);                                           // bed
            add(bx, hutY + 0.47f, bz + 0.1f, 3, 0.44f, 0.04f, 0.85f, 3);                                    // blanket
            float tx = x1 - WALL - 0.45f, tz = z0 + WALL + 0.95f;
            add(tx, hutY + 0.72f, tz, 3, 0.43f, 0.03f, 0.63f, 2);                                           // table top
            add(tx, hutY + 0.35f, tz, 3, 0.05f, 0.35f, 0.05f, 2);                                           // leg
            add(tx - 0.05f, hutY + 0.765f, tz - 0.15f, 3, 0.11f, 0.015f, 0.15f, 11);                        // his field book
        }
        for (int i = 0; i < 5; i++) {
            float x = STATIONS[i].x, z = STATIONS[i].z, g = ground(x, z);
            float dd = len2(x - e.x, z - e.z);
            add(x, g, z, 0, 0.75f, 0, 0, 0);
            if (day < 4 || mode == M_TITLE) add(x, g + 0.3f, z, 1, POLE_H, fmaxf(0.03f, dd * 0.0011f * fovScale), (float)i, 0);
        }
        for (auto& s : stakes) {
            float g = ground(s.x, s.z), dd = len2(s.x - e.x, s.z - e.z);
            if (dd > 260) continue;
            add(s.x, g - 0.05f, s.z, 2, 0.9f, fmaxf(0.025f, dd * 0.0007f * fovScale), 0, 0);
        }
        if (!carrying) add(instX, ground(instX, instZ), instZ, 8, 0, 0, 0, 0);
        if (otherInst) add(oiX, ground(oiX, oiZ), oiZ, 8, oiYaw, 0, 0, 0);
        if (hVisible) add(hx, ground(hx, hz), hz, 7, hyaw, day >= 2 ? eyeH : 0.0f, hHead, hTilt);
        if (camOverride) {
            // the observer at Station 1, from behind; the staff stands where he stood, on its own
            add(obsX, ground(obsX, obsZ), obsZ, 7, obsYaw, 0, obsHead, 1.0f);
            float fx = -sinf(obsYaw), fz = cosf(obsYaw);   // local +z in world
            float ix = obsX + fx * 0.48f, iz = obsZ + fz * 0.48f;
            add(ix, ground(ix, iz) - 0.15f, iz, 8, (float)atan2(hx - ix, hz - iz), 0, 0, 0);
            add(hx, ground(hx, hz), hz, 7, hyaw, 1.62f, 0, 2.0f);
        }
        U->counts[0] = (float)n;
    }

    // ---------- UI ----------
    Col ink() const { return col(0.20f, 0.20f, 0.24f, 0.92f); }
    Col inkOther() const { return col(0.07f, 0.07f, 0.09f, 0.97f); }
    Col red() const { return col(0.62f, 0.10f, 0.07f, 0.92f); }
    Col printed() const { return col(0.16f, 0.16f, 0.20f, 0.9f); }

    void drawMap(int ox, int oy, int day_) {
        Canvas& c = *C;
        float cx = ox + 330.0f, cy = oy + 300.0f, sc = 270.0f / 150.0f;
        auto M = [&](float x, float z, float& sx, float& sy) { sx = cx + x * sc; sy = cy - z * sc; };
        c.text(F_PRINT_SMALL, ox + 80, oy + 28, "SKETCH  (not to scale)", printed());
        for (int k = 1; k <= 4; k++) c.circle(cx, cy, k * 32.0f * sc * 0.5f + 20, 1.0f, col(0.3f, 0.3f, 0.35f, 0.18f));
        c.circle(cx, cy, 150 * sc, 1.6f, col(0.25f, 0.25f, 0.3f, 0.5f));
        float lx = 0, ly = 0; for (int i = 0; i <= 40; i++) { float x = -80 + i * 4.0f, sx, sy; M(x, streamZ(x), sx, sy); if (i) c.line(lx, ly, sx, sy, 1.6f, col(0.25f, 0.32f, 0.5f, 0.6f)); lx = sx; ly = sy; }
        float a, b, a2, b2; M(0, 150, a, b); M(0, 70, a2, b2); for (int i = 0; i < 12; i++) { float t0 = i / 12.0f, t1 = (i + 0.5f) / 12.0f; c.line(lerpf(a, a2, t0), lerpf(b, b2, t0), lerpf(a, a2, t1), lerpf(b, b2, t1), 1.2f, ink()); }
        c.text(F_HAND_SMALL, (int)a + 8, (int)b + 4, "path", ink());
        M(HUT_X - HUT_HX, HUT_Z + HUT_HZ, a, b); M(HUT_X + HUT_HX, HUT_Z - HUT_HZ, a2, b2);
        c.line(a, b, a2, b, 1.5f, ink()); c.line(a2, b, a2, b2, 1.5f, ink()); c.line(a2, b2, a, b2, 1.5f, ink()); c.line(a, b2, a, b, 1.5f, ink());
        c.text(F_HAND_SMALL, (int)a2 + 6, (int)b - 4, "hut", ink());
        // readings drawn as lines
        for (auto& r : rd[day_]) if (r.from >= 0) { float x0, y0, x1, y1; M(STATIONS[r.from].x, STATIONS[r.from].z, x0, y0); M(STATIONS[r.to].x, STATIONS[r.to].z, x1, y1); c.line(x0, y0, x1, y1, 1.1f, col(0.2f, 0.2f, 0.25f, 0.55f)); }
        for (int i = 0; i < 5; i++) {
            float sx, sy; M(STATIONS[i].x, STATIONS[i].z, sx, sy);
            c.line(sx - 7, sy + 5, sx + 7, sy + 5, 1.6f, ink()); c.line(sx - 7, sy + 5, sx, sy - 7, 1.6f, ink()); c.line(sx + 7, sy + 5, sx, sy - 7, 1.6f, ink());
            c.text(F_HAND, (int)sx + 10, (int)sy - 30, STATIONS[i].name, ink());
        }
        // stakes of the other survey, in the other hand
        if (day_ >= 2) for (auto& s : stakes) {
            float sx, sy; M(s.x, s.z, sx, sy); c.circle(sx, sy, 2.0f, 1, inkOther(), true);
            bool crowded = false;
            for (int i = 0; i < 5; i++) if (len2(s.x - STATIONS[i].x, s.z - STATIONS[i].z) < 14) crowded = true;
            if (len2(s.x - HUT_X, s.z - HUT_Z) < 14) crowded = true;
            if (!crowded) c.text(F_PRINT_SMALL, (int)sx + 4, (int)sy - 14, fmt("%d", s.num), col(0.07f, 0.07f, 0.09f, 0.45f));
        }
        if (day_ == 4) { float sx, sy; M(0, streamZ(0), sx, sy); c.circle(sx, sy, 16, 2.0f, inkOther()); c.text(F_HAND, (int)sx + 20, (int)sy - 12, "Stn 1", inkOther(), 0, 0, 0.15f); }
        if (day_ == day && !carrying) { float sx, sy; M(instX, instZ, sx, sy); c.circle(sx, sy, 5, 1.5f, ink()); c.text(F_HAND_SMALL, (int)sx + 8, (int)sy - 10, "instr.", ink()); }
        if (day_ == day) { float sx, sy; M(px, pz, sx, sy); c.line(sx - 6, sy - 6, sx + 6, sy + 6, 2, red()); c.line(sx - 6, sy + 6, sx + 6, sy - 6, 2, red()); }
        float nx, ny; M(130, 130, nx, ny); c.line(nx, ny, nx, ny - 40, 1.5f, ink()); c.text(F_HAND, (int)nx - 6, (int)ny - 75, "N", ink());
    }
    void drawMyBook() {
        Canvas& c = *C; int d = bookDay;
        c.rect(110, 40, 1380, 820, col(0.16f, 0.11f, 0.08f, 0.97f));
        c.page(130, 60, 1); c.page(810, 60, 0.98f);
        c.line(800, 60, 800, 840, 3, col(0, 0, 0, 0.35f));
        int x = 210, y = 82;
        c.text(F_PRINT_SMALL, x, y, "ORDNANCE FIELD BOOK  -  FORM 7 (TRAVERSE)", printed()); c.text(F_PRINT_SMALL, 760, y, "Job 31/112", printed(), 2);
        y += 32;
        c.text(F_HAND_BIG, x, y, fmt("Day %d   %s", d, DATES[d]), ink()); y += 44;
        c.text(F_HAND, x, y, WEATHER[d], ink()); y += 44;
        c.text(F_PRINT_SMALL, x, y, "AT", printed()); c.text(F_PRINT_SMALL, x + 60, y, "TO", printed()); c.text(F_PRINT_SMALL, x + 130, y, "BEARING", printed());
        c.text(F_PRINT_SMALL, x + (d == 3 ? 290 : 300), y, d == 3 ? "YOUR OBS." : "DIST. (m)", printed()); c.text(F_PRINT_SMALL, x + 420, y, "FLOOR* (m)", printed());
        c.text(F_PRINT_SMALL, x, 532, "* depth of the hollow's floor below the rim, by level, at the time of reading.", printed());
        y += 20; c.line((float)x, (float)y, 770, (float)y, 1, printed()); y += 6;
        if (d == 3) {
            // day 3: the bearings were already entered, in the other hand. Yours go beside them.
            for (int k = 0; k < 6; k++) {
                int f, t2; pairOf(3, k, f, t2);
                c.text(F_HAND, x, y, STATIONS[f].name, inkOther(), 0, 0, 0.15f); c.text(F_HAND, x + 60, y, STATIONS[t2].name, inkOther(), 0, 0, 0.15f);
                c.text(F_HAND_SMALL, x + 130, y + 4, dms(observedBrg(3, f, t2, 0)), inkOther(), 0, 0, 0.15f);
                if (slot[3][k] >= 0) {
                    const Reading& r = rd[3][slot[3][k]];
                    c.text(F_HAND_SMALL, x + 290, y + 4, dms(r.brg), ink());
                    c.text(F_HAND_SMALL, x + 420, y + 4, fmt("%.2f", r.depth), ink());
                    c.text(F_HAND_SMALL, x + 490, y + 4, fmt("+%.2f", r.delta), inkOther(), 0, 0, 0.15f);
                }
                y += 34;
            }
            goto closure;
        }
        {
        size_t first = rd[d].size() > 8 ? rd[d].size() - 8 : 0;
        for (size_t i = first; i < rd[d].size(); i++) {
            const Reading& r = rd[d][i];
            if (r.from < 0) { c.text(F_HAND, x, y, "Stn 1", inkOther(), 0, 0, 0.15f); c.text(F_HAND, x + 60, y, "Stn 1", inkOther(), 0, 0, 0.15f); c.text(F_HAND, x + 130, y, "-", inkOther()); c.text(F_HAND, x + 300, y, "0.00", inkOther(), 0, 0, 0.15f); c.text(F_HAND, x + 420, y, "-", inkOther()); y += 34; continue; }
            c.text(F_HAND, x, y, STATIONS[r.from].name, ink()); c.text(F_HAND, x + 60, y, STATIONS[r.to].name, ink());
            c.text(F_HAND, x + 130, y, dms(r.brg), ink()); c.text(F_HAND, x + 300, y, fmt("%.2f", r.dist), ink());
            c.text(F_HAND, x + 420, y, fmt("%.2f", r.depth), ink());
            if (r.delta > 0.005f) c.text(F_HAND_SMALL, x + 500, y + 6, fmt("+%.2f", r.delta), inkOther(), 0, 0, 0.15f);
            y += 34;
        }
        }
        closure:
        // the printed closure box
        int by = 560;
        c.line((float)x, (float)by, 770, (float)by, 1.2f, printed()); c.line((float)x, (float)by + 150, 770, (float)by + 150, 1.2f, printed());
        c.line((float)x, (float)by, (float)x, (float)by + 150, 1.2f, printed()); c.line(770, (float)by, 770, (float)by + 150, 1.2f, printed());
        if (d <= 3) {
            const int* t = TRI[d - 1];
            c.text(F_PRINT_SMALL, x + 12, by + 10, fmt("CLOSURE OF TRIANGLE   %s - %s - %s", STATIONS[t[0]].name, STATIONS[t[1]].name, STATIONS[t[2]].name), printed());
            c.text(F_PRINT_SMALL, x + 12, by + 34, "The three angles of a plane triangle sum to 180\xC2\xB0" "00'00\".   Tolerance \xC2\xB1" "0\xC2\xB0" "01'00\".", printed());
            c.text(F_PRINT, x + 12, by + 68, "Observed  \xCE\xA3 =", printed());
            double s = triSum(d);
            if (d == 3 && !prefilled.empty()) {
                c.text(F_HAND_BIG, x + 170, by + 60, prefilled, inkOther(), 0, 0, 0.15f);
                if (s > 0) c.text(F_HAND_SMALL, x + 395, by + 70, fmt("obs. %s", dms(s).c_str()), ink());
                if (s > 0) c.text(F_HAND, x + 12, by + 108, fmt("Misclosure  %s", dms(s - 180, true).c_str()), red());
            } else if (s > 0) {
                c.text(F_HAND_BIG, x + 170, by + 60, dms(s), ink());
                double err = s - 180;
                if (fabs(err) <= 1.0 / 60) { c.line((float)x + 420, (float)by + 85, (float)x + 432, (float)by + 98, 3, ink()); c.line((float)x + 432, (float)by + 98, (float)x + 458, (float)by + 64, 3, ink()); }
                else c.text(F_HAND, x + 12, by + 108, fmt("Misclosure  %s", dms(err, true).c_str()), red());
            } else if (d == 3 && !prefilled.empty()) {
                c.text(F_HAND_BIG, x + 170, by + 60, prefilled, inkOther(), 0, 0, 0.15f);
            }
        } else {
            c.text(F_PRINT_SMALL, x + 12, by + 10, "CLOSURE OF TRAVERSE", printed());
            c.text(F_PRINT, x + 12, by + 68, "Close on", printed());
            c.text(F_HAND_BIG, x + 110, by + 60, "Station 1", inkOther(), 0, 0, 0.15f);
        }
        // task checklist
        int ty = by + 165;
        if (d <= 3) {
            c.text(F_PRINT_SMALL, x, ty, "TO OBSERVE", printed());
            for (int k = 0; k < 6; k++) {
                int f, t2; pairOf(d, k, f, t2); int xx = x + 100 + k * 78;
                c.text(F_PRINT_SMALL, xx, ty, fmt("%s-%s", STATIONS[f].name, STATIONS[t2].name), printed());
                if (slot[d][k] >= 0) { c.line((float)xx + 14, (float)ty + 26, (float)xx + 20, (float)ty + 32, 2, ink()); c.line((float)xx + 20, (float)ty + 32, (float)xx + 32, (float)ty + 18, 2, ink()); }
            }
        }
        // right page
        drawMap(810, 60, d);
        int ly = 640;
        size_t lf = ledger[d].size() > 5 ? ledger[d].size() - 5 : 0;
        for (size_t i = lf; i < ledger[d].size(); i++) {
            const Line& l = ledger[d][i];
            ly += c.text(F_HAND, 880, ly, l.s, l.red ? red() : (l.other ? inkOther() : ink()), 0, 560, l.other ? 0.15f : 0) + 2;
        }
        c.rect(110, 860, 1380, 36, col(0.16f, 0.11f, 0.08f, 0.97f));
        c.text(F_PRINT, 800, 864, fmt("Day %d of %d      A / D  turn pages      Tab  close", d, day), col(0.95f, 0.93f, 0.88f, 0.95f), 1);
    }
    void drawHisBook() {
        Canvas& c = *C;
        c.rect(110, 40, 1380, 820, col(0.12f, 0.10f, 0.08f, 0.97f));
        c.page(130, 60, 0.93f); c.page(810, 60, 0.91f);
        c.line(800, 60, 800, 840, 3, col(0, 0, 0, 0.35f));
        Col hk = col(0.25f, 0.24f, 0.22f, 0.9f);
        if (hisPage == 0) {
            int x = 210, y = 82;
            c.text(F_PRINT_SMALL, x, y, "ORDNANCE FIELD BOOK  -  FORM 7 (TRAVERSE)", printed());
            static const char* SD[5] = { "", "8 Dec.", "9 Dec.", "10 Dec.", "11 Dec." };
            if (prev.have) {
                // the book on the table is yours, from before: your name, your figures, your hand
                c.text(F_HAND_BIG, x, y + 30, fmt("%s, observer.  Job 31/112", prev.user.empty() ? "?" : prev.user.c_str()), ink()); y += 100;
                const char* tri[4] = { "", "S1 S2 S3", "S3 S4 S5", "re-obs.  " };
                for (int d = 1; d <= 3; d++) {
                    if (prev.sums[d].empty() && prev.floors[d] <= 0) continue;
                    std::string sm = prev.sums[d].empty() ? std::string("-") : prev.sums[d];
                    c.text(F_HAND, x, y, fmt("%s   %s   \xCE\xA3 %s   floor %.2f", SD[d], tri[d], sm.c_str(), prev.floors[d]), ink()); y += 40;
                }
                if (prev.ending == E_FIXED) { c.text(F_HAND, x, y, "11 Dec.   Stn 1 = Observer.", inkOther(), 0, 0, 0.15f); y += 40; }
                else { c.text(F_HAND, x, y, fmt("%s   (no further entry)", SD[prev.dayReached < 1 ? 1 : (prev.dayReached > 4 ? 4 : prev.dayReached)]), ink()); y += 40; }
                int ry = 140;
                for (size_t i = 0; i < prev.lines.size() && i < 9; i++) ry += c.text(F_HAND, 880, ry, prev.lines[i], col(0.07f, 0.07f, 0.09f, 0.95f), 0, 560, 0.15f) + 16;
                if (prev.lines.empty()) c.text(F_HAND, 880, ry, "Observer returned.", col(0.07f, 0.07f, 0.09f, 0.95f), 0, 560, 0.15f);
            } else {
            c.text(F_HAND_BIG, x, y + 30, "E. Hollis, observer.  Job 31/112", hk); y += 100;
            const char* L[] = {
                "17 Nov.  S1 S2 S3   \xCE\xA3 180\xC2\xB0" "00'08\"   floor 28.02",
                "18 Nov.  S3 S4 S5   \xCE\xA3 180\xC2\xB0" "02'41\"   floor 28.61",
                "19 Nov.  re-obs.     \xCE\xA3 183\xC2\xB0" "10'55\"   floor 30.94",
                "            re-obs.     \xCE\xA3 186\xC2\xB0" "40'12\"   floor 32.20",
                "            re-obs.     \xCE\xA3 191\xC2\xB0" "02'37\"   floor 33.91",
                "20 Nov.  S1 S2 S3   \xCE\xA3 214\xC2\xB0" "18'00\"   floor 38.70",
                "            re-obs.     \xCE\xA3 229\xC2\xB0" "51'03\"   floor 41.15",
                "21 Nov.                    \xCE\xA3 252\xC2\xB0" "                floor 47",
                "22 Nov.                    \xCE\xA3 270\xC2\xB0" "00'00\"",
                0 };
            for (int i = 0; L[i]; i++) { c.text(F_HAND, x, y, L[i], hk); y += 40; }
            c.text(F_HAND_SMALL, x, y + 20, "floor  =  floor below rim, m.", hk);
            int ry = 140;
            const char* O[] = { "Observer turned to look behind: 31 times.", "Observer stood still 2 h 10 min.", "Observer opened book: 140 times.",
                                "Height of instrument 1.71 m.", "Observer approached staff to 0.4 m.", "Observer without instrument 0 min.", 0 };
            for (int i = 0; O[i]; i++) ry += c.text(F_HAND, 880, ry, O[i], col(0.07f, 0.07f, 0.09f, 0.95f), 0, 560, 0.15f) + 26;
            y += 20;
            }
            // and today's line is already there, in the other hand. Do the day's six readings cleanly and it will be right.
            if (day <= 3) c.text(F_HAND, x, y + 10, fmt("%s   floor %.2f", SD[day], depthAt(dayS0 + 0.035f * 6)), inkOther(), 0, 0, 0.15f);
            else c.text(F_HAND, x, y + 10, fmt("%s   Stn 1 = Observer.", SD[4]), inkOther(), 0, 0, 0.15f);
        } else {
            std::string nums; int n = 41; uint32_t seed = g_rng; g_rng = 777;
            while (n > 1) { nums += fmt("%d  ", n); float r = frand(); if (r > 0.25f) n--; if (r > 0.9f) n--; }
            for (int i = 0; i < 30; i++) nums += "2  ";
            g_rng = seed;
            c.text(F_HAND, 210, 120, nums, hk, 0, 560);
            c.text(F_HAND_BIG, 1140, 420, "Stn 1.", hk, 1);
        }
        c.rect(110, 860, 1380, 36, col(0.12f, 0.10f, 0.08f, 0.97f));
        c.text(F_PRINT, 800, 864, fmt("A field book left on the table   %d / 2      A / D  turn pages      E  close", hisPage + 1), col(0.95f, 0.93f, 0.88f, 0.95f), 1);
    }
    void drawTag() {
        Canvas& c = *C; const Stake& s = stakes[tagIdx];
        int x = 640, y = 300;
        c.rect(x, y, 320, 200, col(0.86f, 0.84f, 0.76f, 0.97f));
        c.rect(x + 14, y + 90, 10, 10, col(0.3f, 0.28f, 0.25f, 1));
        c.text(F_HAND_BIG, x + 160, y + 20, fmt("STN %d", s.num), inkOther(), 1, 0, 0.12f);
        c.text(F_HAND, x + 40, y + 82, fmt("Observer  %s", dms(s.tagBrg).c_str()), inkOther(), 0, 0, 0.12f);
        c.text(F_HAND, x + 40, y + 120, fmt("Dist.  %.2f m", s.tagDist), inkOther(), 0, 0, 0.12f);
        c.rect(560, 520, 480, 36, col(0, 0, 0, 0.55f));
        c.text(F_PRINT, 800, 524, "A tag wired to a survey stake.    E  close", col(0.95f, 0.95f, 0.93f, 0.95f), 1);
    }
    void drawLetter() {
        Canvas& c = *C;
        c.page(470, 60, 1);
        int x = 560, y = 110; Col tk = col(0.12f, 0.12f, 0.14f, 0.92f);
        c.text(F_PRINT, x, y, "CARROW  RESERVOIR  BOARD", tk); y += 28;
        c.text(F_PRINT_SMALL, x, y, "Engineer's Office   -   Job 31/112", tk); y += 60;
        const char* L =
            "Sir,\n\n"
            "You are to survey the hollow known locally as the Dingle, below Carrow Moor, for the proposed impounding reservoir.\n\n"
            "Observe the triangles between the five marked stations, S1 to S5, and close each within tolerance. Enter all observations in the field book.\n\n"
            "Mr. Hollis will hold the staff. He knows the stations.\n\n"
            "The bothy on the south slope is provisioned. The car will call for you on the fourth day.\n\n"
            "R. Garrow, Engineer";
        int h = c.text(F_PRINT, x, y, L, tk, 0, 500);
        if (prev.have) {
            // a postscript, not in Garrow's hand
            Col pk = col(0.07f, 0.07f, 0.09f, 0.95f); int py2 = y + h + 26;
            std::string ps;
            if (prev.ending == E_FIXED) ps = "P.S.  The previous observer's book is enclosed. It is complete.";
            else if (prev.ending == E_UNMEASURED) ps = "P.S.  The instrument has been recovered. It was standing at Station 1, levelled.";
            else if (prev.ending == E_LEFT) ps = "P.S.  Your figures were checked. They will be observed again.";
            else ps = fmt("P.S.  You stopped on day %d. Mr. Hollis waited.", prev.dayReached > 0 ? prev.dayReached : 1);
            py2 += c.text(F_HAND, x, py2, ps, pk, 0, 500, 0.15f) + 8;
            if (prev.lookBehind >= 3) c.text(F_HAND, x, py2, fmt("He asks that you not look behind so often.  (%d times.)", prev.lookBehind), pk, 0, 500, 0.15f);
        }
        c.text(F_PRINT_SMALL, 800, 860, "click to continue", col(0.8f, 0.8f, 0.78f, 0.7f), 1);
    }
    void drawEnding() {
        Canvas& c = *C;
        float a = clampf(endT / 2.0f, 0, 1);
        c.rect(0, 0, 1600, 900, col(0.93f, 0.93f, 0.92f, 1));
        Col tk = col(0.1f, 0.1f, 0.12f, a);
        int y = 230;
        if (ending == E_FIXED) {
            c.text(F_HAND_BIG, 800, y, "Closed.  Misclosure nil.", col(0.07f, 0.07f, 0.09f, a), 1, 0, 0.15f); y += 70;
            c.text(F_HAND_BIG, 800, y, "Station 1 = Observer.", col(0.07f, 0.07f, 0.09f, a), 1, 0, 0.15f); y += 140;
            c.text(F_PRINT, 800, y, "The car called on the fourth day. The driver found the bothy provisioned and the field book on the table, complete.", tk, 1, 900); y += 70;
            c.text(F_PRINT, 800, y, "Garrow sent it on to the Board. A new observer was engaged in the spring. Mr. Hollis will hold the staff.", tk, 1, 900); y += 70;
            if (prev.have) { c.text(F_PRINT, 800, y, fmt("Job 31/112 has now been observed %d times.", prev.runs + 1), tk, 1, 900); }
            y += 50;
            c.text(F_TITLE, 800, y, "FIXED", tk, 1);
        } else if (ending == E_UNMEASURED) {
            c.text(F_PRINT, 800, y, day >= 4 ? "You came up onto the moor with nothing in your hands. The wind was blowing. Behind you the ground was only ground." :
                   "You came up onto the moor with nothing in your hands. The wind was blowing.", tk, 1, 900); y += 70;
            c.text(F_PRINT, 800, y, "When the car came you told the driver the instrument had been lost. The field book was left in the bothy. The last entry is not in your hand:", tk, 1, 900); y += 110;
            c.text(F_HAND_BIG, 800, y, "Stn 1.  Observer  -  no reading.", col(0.07f, 0.07f, 0.09f, a), 1, 0, 0.15f); y += 60;
            c.text(F_HAND_BIG, 800, y, "Depth: unknown.", col(0.07f, 0.07f, 0.09f, a), 1, 0, 0.15f); y += 110;
            c.text(F_TITLE, 800, y, "UNMEASURED", tk, 1);
        } else {
            c.text(F_PRINT, 800, y, "You walked back up to the road and waited for the car.", tk, 1, 900); y += 60;
            c.text(F_PRINT, 800, y, rd[1].empty() ? "Garrow sent another man in the spring. You never learned whether he finished." :
                   "Your figures were filed with the Board. Nobody checked them.", tk, 1, 900); y += 100;
            c.text(F_TITLE, 800, y, "JOB UNFINISHED", tk, 1);
        }
        if (endT > 4) c.text(F_PRINT_SMALL, 800, 820, "Enter to begin again      Esc to quit", col(0.2f, 0.2f, 0.2f, 0.7f), 1);
    }
    void drawTitle() {
        Canvas& c = *C;
        float a = clampf(modeT / 2.0f, 0, 1);
        for (int y = 0; y < 900; y += 4) c.rect(0, y, 1600, 4, col(0, 0, 0, 0.55f * a * (0.35f + 0.65f * fabsf(y - 450) / 450.0f)));
        c.text(F_TITLE, 800, 300, "THE  DINGLE", col(0.94f, 0.94f, 0.92f, a), 1);
        c.text(F_PRINT_BIG, 800, 390, prev.have ? "a re-survey" : "a survey", col(0.88f, 0.88f, 0.86f, a * 0.85f), 1);
        c.text(F_PRINT, 800, 630, "WASD walk     mouse look     Ctrl crouch     Shift slow     Tab field book     E use", col(0.9f, 0.9f, 0.88f, a * 0.85f), 1);
        c.text(F_PRINT, 800, 662, "Hold right mouse to sight the theodolite.  Left click while sighting to take a reading.", col(0.9f, 0.9f, 0.88f, a * 0.85f), 1);
        c.text(F_PRINT, 800, 694, "G  set the instrument down / pick it up        F11  fullscreen        Esc  pause", col(0.9f, 0.9f, 0.88f, a * 0.85f), 1);
        c.text(F_PRINT_BIG, 800, 770, "click to begin", col(0.95f, 0.95f, 0.93f, a * (0.55f + 0.3f * sinf(time * 2))), 1);
    }
    void drawSleep() {
        Canvas& c = *C;
        float a = clampf((sleepT - 1.5f) / 1.0f, 0, 1) * clampf((6.0f - sleepT) / 1.0f, 0, 1);
        int d = sleepT > 3.0f ? day : sleepFrom + 1;
        c.text(F_HAND_BIG, 800, 400, fmt("Day %d", d), col(0.85f, 0.85f, 0.83f, a), 1);
        c.text(F_HAND, 800, 460, DATES[d], col(0.75f, 0.75f, 0.73f, a), 1);
    }
    void drawCamLabel() {
        // not your instrument: its readout names what it is sighted on
        Canvas& c = *C; float dd = len2(obsX - camP.x, obsZ - camP.z);
        c.text(F_PRINT, 800, 862, fmt("H %s    V %s", dms(brgOf(camD.x, camD.z)).c_str(), dms(-asinf(camD.y) * 180 / PI + 90).c_str()), col(0.85f, 0.85f, 0.8f, 0.85f), 1);
        c.text(F_PRINT, 1215, 438, fmt("Stn 1   %.1f m", dd), col(0.85f, 0.85f, 0.8f, 0.85f));
    }
    std::string hudPrompt() {
        if (book != B_NONE) return "";
        float bedX = HUT_X - HUT_HX + WALL + 0.5f, bedZ = HUT_Z - HUT_HZ + WALL + 1.0f;
        float tabX = HUT_X + HUT_HX - WALL - 0.45f, tabZ = HUT_Z - HUT_HZ + WALL + 0.95f;
        if (!carrying && len2(px - instX, pz - instZ) < 2.2f) return "E  pick up the theodolite";
        if (otherInst && len2(px - oiX, pz - oiZ) < 2.2f) return "E  look at the other theodolite";
        for (auto& s : stakes) if (len2(px - s.x, pz - s.z) < 2.2f) return "E  read the stake's tag";
        if (len2(px - tabX, pz - tabZ) < 1.9f) return "E  a field book on the table";
        if (len2(px - bedX, pz - bedZ) < 1.9f) return day >= 4 ? "" : "E  sleep";
        int at = atStation();
        if (at >= 0 && carrying && scopeT < 0.5f) return fmt("Over %s.  Hold right mouse to sight.", STATIONS[at].name);
        return "";
    }
    void drawUI(float dt) {
        uiRedrawT -= dt;
        // build a key describing what the UI shows; redraw only if it changed (scope readout throttled)
        std::string key = fmt("%d|%d|%d|%d|%d|%d|%d|%d|", (int)mode, (int)book, bookDay, hisPage, tagIdx, (int)ending, (int)paused, (int)camOverride);
        if (camOverride) { if (key == uiKey) return; uiKey = key; C->clear(); toastT = 0; bannerT = 0; drawCamLabel(); C->upload(); R->uiDirty = true; return; }
        if (mode == M_TITLE) key += fmt("%d", (int)(modeT * 20) < 60 ? (int)(modeT * 20) : 60 + (int)(time * 4) % 20);
        if (mode == M_ENDING) key += fmt("%d", (int)fminf(endT * 20, 100));
        if (mode == M_SLEEP) key += fmt("%d", (int)(sleepT * 20));
        if (mode == M_PLAY) {
            if (book == B_NONE) key += hudPrompt() + "|" + (toastT > 0 ? toast + fmt("%d", (int)fminf(toastT * 10, 10)) : "") + "|" + (bannerT > 0 ? banner + fmt("%d", (int)fminf(bannerT * 10, 10)) : "");
            if (book == B_MINE) key += fmt("%d|%d|%d|%d", (int)rd[day].size(), (int)ledger[day].size(), (int)(px / 3), (int)(pz / 3));
            if (scopeT > 0.6f) { float dd = 0; int t = aimTarget(&dd); key += fmt("S%d|%d|%.0f", (int)(yaw * 2000), t, dd); }
        }
        if (key == uiKey) return;
        if (scopeT > 0.6f && uiRedrawT > 0 && key.substr(0, 20) == uiKey.substr(0, 20)) return;
        uiRedrawT = 0.07f;
        uiKey = key;
        Canvas& c = *C; c.clear();
        if (mode == M_TITLE) drawTitle();
        else if (mode == M_LETTER) drawLetter();
        else if (mode == M_SLEEP) drawSleep();
        else if (mode == M_ENDING) drawEnding();
        else {
            if (paused) {
                c.rect(0, 0, 1600, 900, col(0, 0, 0, 0.6f));
                c.text(F_TITLE, 800, 330, "paused", col(0.9f, 0.9f, 0.88f, 0.9f), 1);
                c.text(F_PRINT, 800, 440, "Esc  resume          Q  quit", col(0.85f, 0.85f, 0.83f, 0.8f), 1);
                C->upload(); R->uiDirty = true; return;
            }
            if (book == B_MINE) drawMyBook(); else if (book == B_HIS) drawHisBook(); else if (book == B_TAG) drawTag();
            std::string p = hudPrompt();
            if (!p.empty()) c.text(F_HUD, 800, 780, p, col(0.92f, 0.92f, 0.9f, 0.8f), 1);
            if (toastT > 0 && book == B_NONE) c.text(F_HUD, 800, 820, toast, col(0.95f, 0.95f, 0.93f, 0.9f * clampf(toastT, 0, 1)), 1);
            if (bannerT > 0 && book == B_NONE) c.text(F_HAND_BIG, 800, 70, banner, col(0.95f, 0.95f, 0.93f, 0.85f * clampf(bannerT / 2, 0, 1)), 1);
            if (scopeT > 0.6f && book == B_NONE) {
                double b = brgOf(sinf(yaw), cosf(yaw));
                c.text(F_PRINT, 800, 862, fmt("H %s    V %s", dms(b).c_str(), dms(-pitch * 180 / PI + 90).c_str()), col(0.85f, 0.85f, 0.8f, 0.85f), 1);
                float dd = 0; int t = aimTarget(&dd);
                if (t >= 0 && t < 5) c.text(F_PRINT, 1215, 438, fmt("%s   %.1f m", STATIONS[t].name, dd), col(0.85f, 0.85f, 0.8f, 0.85f));
                if (t == 10) c.text(F_PRINT, 1215, 438, fmt("staff reads %.2f m", eyeH), col(0.85f, 0.85f, 0.8f, 0.85f));
            }
        }
        C->upload(); R->uiDirty = true;
    }
};
