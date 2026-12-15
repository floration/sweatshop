// career.h - money, research points, the tech tree state, missions and charter contracts, saved designs,
// and the save file (plain text, next to the exe or in %APPDATA%\Flie).
#pragma once
#include "parts.h"
#include "world.h"

enum MType { M_HOP, M_RINGS, M_LAND, M_ALT, M_SPEED, M_TOUR, M_MACH };
struct Mission { const char* name; const char* brief; int type; int start, target; float value, payload; int reward, rp, req; bool air; float airAlt, airKmh; };
static const Mission MISSIONS[] = {
    { "FIRST HOP", "Take off from Home Field, climb to 60 m above the ground, and land back on Home Field without breaking anything.", M_HOP, 0, 0, 60, 0, 1500, 10, -1 },
    { "BARNSTORMING", "The county fair wants a show. Fly through all six rings around Home Field, in order.", M_RINGS, 0, -1, 0, 0, 2000, 15, 0 },
    { "MAIL TO RIDGEWAY", "Carry a 30 kg mail sack to the grass strip at Ridgeway, up in the eastern hills, and land there.", M_LAND, 0, 1, 0, 30, 2800, 20, 0 },
    { "CLOUD HOPPER", "Climb above 2000 m. Watch the engine lose its breath as the air thins.", M_ALT, 0, -1, 2000, 0, 3000, 25, 1 },
    { "LAKESIDE PICNIC", "Fly an 80 kg hamper to the meadow strip at Lakeside, in the north.", M_LAND, 0, 4, 0, 80, 3500, 25, 2 },
    { "CROSS THE CHANNEL", "Fly west across 13 km of open sea and land at Port Isle. Bleriot did it in 1909 with 25 hp.", M_LAND, 0, 3, 0, 0, 5000, 35, 2 },
    { "THE TWO-FIFTY", "Reach 250 km/h true airspeed in level flight (no diving: pitch within 10 degrees).", M_SPEED, 0, -1, 250, 0, 6000, 40, 3 },
    { "MOUNTAIN SUPPLY", "Deliver 300 kg to Summit Strip: 560 m of gravel at 1350 m altitude. You will need a cargo hold.", M_LAND, 0, 2, 0, 300, 9000, 60, 5 },
    { "HIGH FLIGHT", "Climb above 6000 m. Only a supercharged engine still has power up there.", M_ALT, 0, -1, 6000, 0, 10000, 70, 6 },
    { "RING CANYON", "Thread seven rings through the mountain valleys east of Home Field.", M_RINGS, 0, -1, 1, 0, 12000, 80, 8 },
    { "RACER", "Reach 550 km/h in level flight.", M_SPEED, 0, -1, 550, 0, 18000, 100, 8 },
    { "GRAND TOUR", "Touch down on all six airfields in a single flight. A touch-and-go counts.", M_TOUR, 0, -1, 0, 0, 22000, 110, 7 },
    { "ISLAND AIRLINE", "Fly 2500 kg of passengers and luggage to Port Isle.", M_LAND, 0, 3, 0, 2500, 30000, 130, 7 },
    { "JET AGE", "Reach 850 km/h in level flight.", M_SPEED, 0, -1, 850, 0, 40000, 180, 10 },
    { "STRATOSPHERE", "Climb above 12000 m.", M_ALT, 0, -1, 12000, 0, 45000, 200, 13 },
    { "THE SOUND BARRIER", "Dropped from a mothership at 7000 m: go faster than sound (Mach 1.0), then land anywhere.", M_MACH, 5, -1, 1.0f, 0, 120000, 400, 14, true, 7000, 420 },
};
static const int NMISSIONS = (int)(sizeof MISSIONS / sizeof MISSIONS[0]);

struct Ring { vec3 p, d; float r; };
static std::vector<Ring> ringsFor(int mi, const World& w) {
    std::vector<Ring> v;
    if (MISSIONS[mi].value < 0.5f) {   // a loop around Home Field
        for (int i = 0; i < 6; i++) { float a = i * 2 * PI / 6 + 0.4f; vec3 p = V(sinf(a) * 1700, 0, -cosf(a) * 1700 - 600); p.y = tmax(w.height(p.x, p.z), 0.0f) + 110 + 40 * (i & 1); vec3 d = V(cosf(a), 0, sinf(a)); Ring r = { p, d, 32 }; v.push_back(r); }
    } else {   // valleys towards the mountains
        vec3 pts[7] = { V(2500, 0, 2000), V(4800, 0, 3600), V(6600, 0, 3000), V(8200, 0, 4200), V(9000, 0, 5800), V(7600, 0, 7400), V(5600, 0, 8200) };
        for (int i = 0; i < 7; i++) { vec3 p = pts[i]; float h = 0; for (int k = -2; k <= 2; k++) for (int l = -2; l <= 2; l++) h = tmax(h, w.height(p.x + k * 60, p.z + l * 60)); p.y = h + 90; vec3 nx = i < 6 ? pts[i + 1] - pts[i] : pts[i] - pts[i - 1]; nx.y = 0; Ring r = { p, norm(nx), 30 }; v.push_back(r); }
    }
    return v;
}

struct Contract { int target; float payload; int reward, rp; bool valid; };
static const int NSLOTS = 8;
struct Career {
    int money, rp; u32 tech; u64 done; u32 visited; int flights, crashes, active; bool sandbox; u32 seed;
    Contract con[3]; Craft cur; Craft slots[NSLOTS]; bool used[NSLOTS];
    bool has(int t) const { return sandbox || (tech >> t & 1); }
    bool partOk(int def) const { return has(DEFS[def].tech); }
    bool missionDone(int i) const { return (done >> i & 1) != 0; }
    bool missionOpen(int i) const { if (sandbox) return true; int r = MISSIONS[i].req; return r < 0 || missionDone(r); }
    bool techOpen(int t) const { for (int k = 0; k < 2; k++) if (TECHS[t].req[k] >= 0 && !has(TECHS[t].req[k])) return false; return true; }
    float maxCargo() const { if (has(5)) return 2500; if (has(4)) return 400; return 60; }
    void makeContract(int k) {
        Contract& c = con[k]; c.valid = true; int t; do { t = 1 + (int)(rnd01(seed) * (NFIELDS - 1)); } while (t == 2 && !has(4) && rnd01(seed) < 0.7f); c.target = t;
        static const float PL[6] = { 20, 50, 120, 300, 900, 2000 }; int top = 1; for (int i = 0; i < 6; i++) if (PL[i] <= maxCargo()) top = i; int pi = (int)(rnd01(seed) * (top + 1)); if (pi > top) pi = top; c.payload = PL[pi] * (0.8f + 0.4f * rnd01(seed)); c.payload = floorf(c.payload / 5) * 5;
        float km = len(fieldPos(FIELDS[t]) - fieldPos(FIELDS[0])) / 1000; c.reward = (int)(400 + km * 110 + c.payload * 1.6f) / 50 * 50; c.rp = (int)(4 + km * 0.5f + c.payload / 120);
    }
    void fresh(bool sb) {
        money = sb ? 0 : 6000; rp = 0; tech = 1; done = 0; visited = 1; flights = crashes = 0; active = -1; sandbox = sb; seed = 0x1234567u + (u32)GetTickCount(); cur = starterCraft();
        for (int i = 0; i < NSLOTS; i++) used[i] = false; slots[0] = cur; used[0] = true; for (int k = 0; k < 3; k++) makeContract(k);
    }
    // ---------------------------------------------------------------- save file
    static void writeCraft(FILE* f, const char* tag, const Craft& c) {
        char nm[40]; snprintf(nm, sizeof nm, "%s", c.name); for (char* p = nm; *p; p++) if (*p == ' ') *p = '_'; if (!nm[0]) snprintf(nm, sizeof nm, "UNNAMED");
        fprintf(f, "craft %s %s %d %.2f %d\n", tag, nm, c.paint, c.fuel, (int)c.parts.size());
        for (const Part& p : c.parts) fprintf(f, "part %s|%.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f\n", DEFS[p.def].name, p.pos.x, p.pos.y, p.pos.z, p.a, p.b, p.c, p.d, p.e, p.f);
    }
    void save(const char* path) {
        char tmp[MAX_PATH]; snprintf(tmp, MAX_PATH, "%s.tmp", path); FILE* f = fopen(tmp, "w"); if (!f) return;
        fprintf(f, "flie 1\nmoney %d\nrp %d\ntech %u\ndone %llu\nvisited %u\nflights %d\ncrashes %d\nactive %d\nseed %u\n", money, rp, tech, (unsigned long long)done, visited, flights, crashes, active, seed);
        for (int k = 0; k < 3; k++) fprintf(f, "contract %d %d %.0f %d %d\n", k, con[k].target, con[k].payload, con[k].reward, con[k].rp);
        writeCraft(f, "cur", cur); for (int i = 0; i < NSLOTS; i++) if (used[i]) { char t[8]; snprintf(t, 8, "s%d", i); writeCraft(f, t, slots[i]); }
        bool ok = fflush(f) == 0 && !ferror(f); fclose(f); if (ok) MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH); else DeleteFileA(tmp);
    }
    bool load(const char* path, bool sb) {
        FILE* f = fopen(path, "r"); if (!f) return false; fresh(sb); char line[512]; Craft* into = 0;
        while (fgets(line, sizeof line, f)) {
            char k[32] = { 0 }; if (sscanf(line, "%31s", k) != 1) continue; const char* rest = line + strlen(k);
            if (!strcmp(k, "money")) money = atoi(rest); else if (!strcmp(k, "rp")) rp = atoi(rest); else if (!strcmp(k, "tech")) tech = (u32)strtoul(rest, 0, 10) | 1; else if (!strcmp(k, "done")) done = strtoull(rest, 0, 10);
            else if (!strcmp(k, "visited")) visited = (u32)strtoul(rest, 0, 10) | 1; else if (!strcmp(k, "flights")) flights = atoi(rest); else if (!strcmp(k, "crashes")) crashes = atoi(rest); else if (!strcmp(k, "active")) active = atoi(rest); else if (!strcmp(k, "seed")) seed = (u32)strtoul(rest, 0, 10);
            else if (!strcmp(k, "contract")) { int i, t, r2, p2; float pl; if (sscanf(rest, "%d %d %f %d %d", &i, &t, &pl, &r2, &p2) == 5 && i >= 0 && i < 3 && t > 0 && t < NFIELDS) { con[i].target = t; con[i].payload = pl; con[i].reward = r2; con[i].rp = p2; con[i].valid = true; } }
            else if (!strcmp(k, "craft")) { char tag[16], nm[40]; int pt, n; float fu; if (sscanf(rest, "%15s %39s %d %f %d", tag, nm, &pt, &fu, &n) == 5) { into = 0; if (!strcmp(tag, "cur")) into = &cur; else if (tag[0] == 's') { int s = atoi(tag + 1); if (s >= 0 && s < NSLOTS) { into = &slots[s]; used[s] = true; } }
                    if (into) { into->parts.clear(); for (char* p = nm; *p; p++) if (*p == '_') *p = ' '; snprintf(into->name, sizeof into->name, "%s", nm); into->paint = pt % NPAINT; into->fuel = clampf(fu, 0.1f, 1); } } }
            else if (!strcmp(k, "part") && into) { const char* bar = strchr(rest, '|'); if (!bar) continue; std::string nm(rest + 1, bar); while (!nm.empty() && nm[0] == ' ') nm.erase(0, 1); int d = defByName(nm.c_str()); if (d < 0) continue; Part p = makePart(d, V(0, 0, 0));
                if (sscanf(bar + 1, "%f %f %f %f %f %f %f %f %f", &p.pos.x, &p.pos.y, &p.pos.z, &p.a, &p.b, &p.c, &p.d, &p.e, &p.f) == 9) into->parts.push_back(p); }
        }
        fclose(f); if (active >= NMISSIONS + 3) active = -1; return true;
    }
};
