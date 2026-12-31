// leveldef.h - a level made in the editor: things that happen at moments on a timeline (goochie: "like keyframing stuff").
// Saved as plain text in levels\<file>.lvl next to the exe, one event a line, so they can be read and hand-edited too.
#pragma once
#include <vector>
#include <string>
#include <algorithm>
#include "base.h"

// what can go on the timeline
enum EvType { EV_ENEMY, EV_BOSS, EV_JELLY, EV_CHEST, EV_PILLARS, EV_TALK, EV_BANNER, EV_SPAWN, EV_GOLEM, EV_END, EV_N };   // SPAWN: one of the things in hazards.h, GOLEM: the volcano's boss
static const char* EV_NAME[EV_N] = { "ENEMY GROUP", "BIG PUFFDAR", "JELLYFISH", "TREASURE CHEST", "PILLAR ROW", "SQUAD TALK", "BANNER", "LANE THING", "MAGMA GOLEM", "END LEVEL" };
static const char* EV_KEY[EV_N] = { "enemy", "boss", "jelly", "chest", "pillars", "talk", "banner", "spawn", "golem", "end" };   // in the file
// the timeline's lanes, top to bottom
static int evTrack(int type) { switch (type) { case EV_ENEMY: return 0; case EV_BOSS: case EV_GOLEM: return 0; case EV_JELLY: return 1; case EV_CHEST: return 2; case EV_PILLARS: case EV_SPAWN: return 3; case EV_TALK: case EV_BANNER: return 4; default: return 5; } }
static const int EV_TRACKS = 6;
static const char* TRACK_NAME[EV_TRACKS] = { "ENEMIES", "JELLYFISH", "TREASURE", "PILLARS", "TALK", "END" };
// the enemy kinds is game.h's ET (enemyKindName / stepKind). Each island's own creatures, easiest first (by the world's biome order:
// sea, jungle, desert, snow, city, cloud, space)
static const int FOES_N = 7;   // the most any island has; BIOME_FOE_N says how many each really has
static const int BIOME_FOE_N[7] = { 6, 7, 6, 6, 6, 7, 6 };
static const int BIOME_FOES[7][FOES_N] = {
    { E_PIRANHA, E_URCHIN, E_MANTIS, E_EEL, E_HERMIT, E_ANGLER }, { E_FROG, E_MONKEY, E_WASP, E_TOUCAN, E_TOAD, E_SNAPPER, E_BEETLE },
    { E_SCORP, E_LOCUST, E_TUMBLE, E_CACTUS, E_VULTURE, E_SCARAB }, { E_FOX, E_BAT, E_PENGUIN, E_SPIDER, E_ICICLE, E_YETI },
    { E_RAT, E_PIGEON, E_COPTER, E_LIGHT, E_BOOMBOX, E_TAXI }, { E_SPRITE, E_FLYMONKEY, E_MOTH, E_PUFFBALL, E_KITE, E_CROW, E_HARPY },
    { E_MITE, E_COMET, E_DRONE, E_UFO, E_NEBULA, E_ROCKCRAB } };
static const char* FORM_KIND[8] = { "LINE", "V", "ARC", "GRID", "RING", "COLUMN", "DIAMOND", "WAVE" };
static const char* ENTRY_KIND[5] = { "FROM FAR", "FROM LEFT", "FROM RIGHT", "FROM ABOVE", "FROM THE SEA" };
static const char* JELLY_SHAPE[4] = { "ONE", "LINE", "RING", "CLUSTER" };
// goochie: 2..8 are the jungle island's looks (jungle.h, the 0j* mockups made real)
// 9.. are the other islands', one per level, in the order of ISL in islands.h
static const int THEME_N = 31;
static const char* THEME_NAME[THEME_N] = { "CORAL DEEP", "DARK CANYON", "LAGOON", "RIVER GORGE", "CANOPY", "TEMPLE", "LAVA FLOW", "CRYSTAL CAVE", "NIGHT CANOPY",
    "DUNE SHORE", "CACTUS RUN", "OASIS", "SUN TEMPLE", "SAND WYRM", "ICE FLOE", "FROST PASS", "IGLOO TOWN", "AURORA PEAK", "GLACIER",
    "DOCKS", "NEON STREET", "SUBWAY", "ROOFTOPS", "MIST GATE", "RAINBOW RISE", "THUNDERHEAD", "STORM CASTLE", "LAUNCH PAD", "MOON CRATERS", "STAR FIELD", "COSMIC RINGS" };

// one keyframe. x, y: where it shows up across the lane (world units, the crab flies in x -8.5..8.5, y -4.2..5.2)
// ENEMY: a kind, b how many, c formation, d entry      JELLY: a shape, b how many      CHEST: x (0 = either side)
// PILLARS: a = 2 bits a slot (0 open, 1 stone, 2 breakable), left slot lowest      TALK: a who, text      BANNER: text
struct LvEvent { float t = 0; int type = EV_ENEMY; float x = 0, y = 3; int a = 0, b = 5, c = 0, d = 0; char text[120] = {}; };
struct LevelDef {
    char name[48] = "NEW LEVEL"; int theme = 0; float length = 90;
    std::vector<LvEvent> ev;
    void sort() { std::stable_sort(ev.begin(), ev.end(), [](const LvEvent& a, const LvEvent& b) { return a.t < b.t; }); }
    int jellyCount() const { int n = 0; for (const LvEvent& e : ev) if (e.type == EV_JELLY) n += e.a == 0 ? 1 : tmax(1, e.b); return n; }
};
static int pillarSlot(int mask, int k) { return (mask >> (k * 2)) & 3; }
static int setPillarSlot(int mask, int k, int v) { return (mask & ~(3 << (k * 2))) | ((v & 3) << (k * 2)); }

// defaults for a fresh keyframe of a type
static LvEvent makeEvent(int type, float t) {
    LvEvent e; e.type = type; e.t = t;
    switch (type) {
    case EV_ENEMY: e.a = 0; e.b = 5; e.c = 0; e.d = 0; e.x = 0; e.y = 3; break;
    case EV_BOSS: e.x = 0; e.y = 3; break;
    case EV_JELLY: e.a = 1; e.b = 6; e.x = 0; e.y = 1; break;
    case EV_CHEST: case EV_SPAWN: e.x = 0; e.y = 0; break;
    case EV_PILLARS: e.a = setPillarSlot(setPillarSlot(0, 0, 1), 3, 1); e.y = 0; break;
    case EV_TALK: e.a = 0; snprintf(e.text, sizeof e.text, "Steady, Crabfox."); break;
    case EV_BANNER: snprintf(e.text, sizeof e.text, "HERE THEY COME"); break;
    default: break;
    }
    return e;
}

// ---- files
static std::string g_dataDir;   // the exe's folder, set by main at startup
static std::string lvDir() { return g_dataDir + "levels\\"; }
static std::string lvPath(const char* file) { return lvDir() + file + ".lvl"; }
// whether levels\<file>.lvl exists; asked every frame by the map, so remembered for a second at a time
static std::vector<std::pair<std::string, std::pair<bool, unsigned>>> g_lvSeen;
static bool lvExists(const char* file) {
    unsigned now = GetTickCount();
    for (auto& s : g_lvSeen) if (s.first == file) { if (now - s.second.second < 1000) return s.second.first; DWORD a = GetFileAttributesA(lvPath(file).c_str()); s.second = { a != INVALID_FILE_ATTRIBUTES, now }; return s.second.first; }
    DWORD a = GetFileAttributesA(lvPath(file).c_str()); g_lvSeen.push_back({ file, { a != INVALID_FILE_ATTRIBUTES, now } }); return a != INVALID_FILE_ATTRIBUTES;
}
static bool saveLevel(const LevelDef& L, const char* file) {
    CreateDirectoryA(lvDir().c_str(), 0); FILE* f = fopen(lvPath(file).c_str(), "w"); if (!f) return false;
    fprintf(f, "# crabfox level. Every line after the header: ev <seconds> <kind> <x> <y> <a> <b> <c> <d> <text>\n");
    fprintf(f, "name %s\ntheme %d\nlength %.2f\n", L.name, L.theme, L.length);
    for (const LvEvent& e : L.ev) { std::string tx = e.text; for (char& ch : tx) if (ch == '\n' || ch == '\r') ch = ' ';
        fprintf(f, "ev %.2f %s %.2f %.2f %d %d %d %d %s\n", e.t, EV_KEY[e.type], e.x, e.y, e.a, e.b, e.c, e.d, tx.c_str()); }
    fclose(f); g_lvSeen.clear(); return true;
}
static bool loadLevel(LevelDef& L, const char* file) {
    FILE* f = fopen(lvPath(file).c_str(), "r"); if (!f) return false; L = LevelDef(); char line[400];
    while (fgets(line, sizeof line, f)) {
        size_t n = strlen(line); while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (!strncmp(line, "name ", 5)) { snprintf(L.name, sizeof L.name, "%s", line + 5); continue; }
        if (!strncmp(line, "theme ", 6)) { L.theme = clampi(atoi(line + 6), 0, THEME_N - 1); continue; }
        if (!strncmp(line, "length ", 7)) { L.length = clampf((float)atof(line + 7), 10, 900); continue; }
        if (strncmp(line, "ev ", 3)) continue;
        LvEvent e; char key[32] = {}; int used = 0;
        if (sscanf(line + 3, "%f %31s %f %f %d %d %d %d %n", &e.t, key, &e.x, &e.y, &e.a, &e.b, &e.c, &e.d, &used) < 8) continue;
        e.type = -1; for (int k = 0; k < EV_N; k++) if (!strcmp(key, EV_KEY[k])) e.type = k; if (e.type < 0) continue;
        if (used > 0) snprintf(e.text, sizeof e.text, "%s", line + 3 + used);
        L.ev.push_back(e);
    }
    fclose(f); L.sort(); return true;
}

// a playable first draft for a level nobody's made yet (goochie: placeholder nodes), the same every time for the same name:
// waves of enemies every few seconds that get tougher, jellyfish formations in between, three chests, and the end
static LevelDef starterLevel(const char* name, int theme, int seed, bool boss, int biome = 0) {
    int bi = biome < 0 ? 0 : biome > 6 ? 6 : biome; const int* foes = BIOME_FOES[bi]; const int nf = BIOME_FOE_N[bi];
    LevelDef L; snprintf(L.name, sizeof L.name, "%s", name); L.theme = theme; L.length = boss ? 95.0f : 80.0f;
    u32 s = 0x9E3779B9u ^ (u32)seed * 2654435761u; auto R = [&](float a, float b) { return a + (b - a) * rnd01(s); }; auto RI = [&](int n) { return (int)(rnd01(s) * n) % n; };
    L.ev.push_back(makeEvent(EV_BANNER, 0.5f)); snprintf(L.ev.back().text, sizeof L.ev.back().text, "%s", name);
    for (float t = 3; t < L.length - (boss ? 30 : 10); t += R(7, 10)) {
        LvEvent e = makeEvent(EV_ENEMY, t); e.a = foes[t < 15 ? RI(2) : RI(t < 35 ? 4 : nf)]; e.b = ETI[e.a].n0 + RI(ETI[e.a].nr);
        e.c = RI(8); e.d = RI(5); e.x = R(-5, 5); e.y = R(1, 5); L.ev.push_back(e);
    }
    for (int k = 0; k < 6; k++) { LvEvent e = makeEvent(EV_JELLY, 6 + k * (L.length - 20) / 6 + R(0, 4)); e.a = 1 + RI(3); e.b = e.a == 2 ? 8 : 6; e.x = R(-5, 5); e.y = R(-1.5f, 2.5f); L.ev.push_back(e); }
    for (int k = 0; k < 3; k++) { LvEvent e = makeEvent(EV_CHEST, 12 + k * (L.length - 25) / 3 + R(0, 6)); e.x = (RI(2) ? 1 : -1) * R(15, 22); L.ev.push_back(e); }
    if (theme == 1) for (int k = 0; k < 4; k++) { LvEvent e = makeEvent(EV_PILLARS, 15 + k * 12); int gap = RI(4); int m = 0; for (int q = 0; q < 4; q++) if (q != gap && RI(3) > 0) m = setPillarSlot(m, q, RI(4) == 0 ? 2 : 1); e.a = m; L.ev.push_back(e); }
    if (boss) L.ev.push_back(makeEvent(EV_BOSS, L.length - 28));
    L.ev.push_back(makeEvent(EV_END, L.length));
    L.sort(); return L;
}
