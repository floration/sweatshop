// worldfile.h - what the world is made of: themes, zones, what stands in them, and the tunnels between them.
// The editor changes it, the game builds itself out of it, and it lives in world.txt next to the exe.
#pragma once
#include "base.h"
#include <string>

enum { WX_CLEAR, WX_RAIN, WX_SNOW, WX_N };
static const char* WX_NAME[WX_N] = { "clear", "rain", "snow" };
struct ThemeD {
    std::string name = "murk", about; int weather = WX_RAIN; float amount = 1, wind = 1, windTo = 1.9634954f; bool thunder = true;   // windTo: the way it blows, 0 is toward north, a quarter turn is toward east. thunder: far away, only light and noise
    float wire = 1, strikes = 0, hail = 0; int drones = 1;                      // the hazards, 0 is none: barbed wire (1: as much as murk has), lightning that comes down on you (1: every 4 to 10 seconds), falling rocks (1: one hits you about every second), and how many drones hunt you at once
    vec3 fog = { 116 / 255.0f, 117 / 255.0f, 112 / 255.0f }; float dist = 75, start = 0;   // dist: how far you see into it, start: clear air before it begins
};

enum { OB_BUILDING, OB_SMG, OB_RIFLE, OB_MASKED, OB_WEAPON, OB_MEDKIT, OB_SUIT, OB_NPC, OB_QUEST, OB_QITEM, OB_NOTE, OB_N };   // from OB_NPC on they are only marks on the map: nothing in the game reads them yet
static const char* OB_NAME[OB_N] = { "building", "smg enemy", "rifle enemy", "masked enemy", "weapon", "medkit", "hail suit", "npc", "quest", "quest item", "note" };
static const char* OB_WORD[OB_N] = { "building", "smg", "rifle", "masked", "weapon", "medkit", "hail_suit", "npc", "quest", "quest_item", "note" };
static const char* SIZE_NAME[3] = { "small", "medium", "large" };
struct ObD { int kind = 0; float x = 0, z = 0, yaw = 0; std::string name, about; int size = 0, guards = 4, inside = 9, gun = 2; u32 seed = 1; };   // gun: which weapon lies there, or in a building's best room. -1: none
struct ZoneD { std::string name, about; int size = 256, theme = 0; u32 seed = 1; float gx = 0, gy = 0; std::vector<ObD> obs; };   // gx, gy: where its box is on the node graph
struct LinkD { int z[2] = { 0, 0 }; float x[2] = { 0, 0 }, y[2] = { 0, 0 }, yaw[2] = { 0, 0 }; std::string name, about; u32 seed = 1; };   // a tunnel. x, y: where its hut stands in each of the two zones
struct WorldD { std::vector<ThemeD> themes; std::vector<ZoneD> zones; std::vector<LinkD> links; int startZone = 0; float sx = 0, sz = 0, syaw = 0; };

static const float RAIN_MOST = 20, HAZARD_MOST = 5; static const int DRONES_MOST = 12;
static float fogDist(const ThemeD& t, float size) { return tmin(t.dist, size * .3f); }   // only one copy of a zone is ever drawn, so the fog has to close before it ends
static float fogStart(const ThemeD& t, float size) { return clampf(t.start, 0, tmax(0.0f, size * .5f - 1.6f * fogDist(t, size))); }

static std::string fmt(const char* f, ...) { char b[600]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
static const float DEG = 180 / PI;
static const char* windWord(float yaw) { static const char* W[16] = { "north", "north northeast", "northeast", "east northeast", "east", "east southeast", "southeast", "south southeast", "south", "south southwest", "southwest", "west southwest", "west", "west northwest", "northwest", "north northwest" }; return W[(int)floorf(yaw / (PI / 8) + .5f) & 15]; }
static float cleanDeg(float yaw) { float d = floorf(wrapAngle(yaw) * DEG * 10 + .5f) / 10; if (d <= -180) d += 360; return d == 0 ? 0 : d; }

// text is kept as Windows-1252, a byte a letter, because that's what the font is indexed by. The files are UTF-8
static std::string toUtf8(const std::string& s) { std::wstring w(s.size(), 0); if (!s.empty()) MultiByteToWideChar(1252, 0, s.data(), (int)s.size(), &w[0], (int)w.size()); std::string o(w.size() * 3 + 1, 0); int n = w.empty() ? 0 : WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &o[0], (int)o.size(), 0, 0); o.resize(n); return o; }
static std::string fromWide(const wchar_t* w, int n) { std::string o(n * 2 + 1, 0); int k = n ? WideCharToMultiByte(1252, 0, w, n, &o[0], (int)o.size(), "?", 0) : 0; o.resize(k); return o; }
static std::string fromUtf8(const std::string& s) { std::wstring w(s.size() + 1, 0); int n = s.empty() ? 0 : MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size()); return fromWide(w.data(), n); }

static const char* WORLD_HEAD = "and nothing remained world 1";
static std::string worldText(const WorldD& d) {
    std::string o = WORLD_HEAD; o += "\n"; auto esc = [](const std::string& s) { std::string r; for (char c : s) { if (c == '\\') r += "\\\\"; else if (c == '\n') r += "\\n"; else if (c != '\r') r += c; } return r; };
    auto words = [&](const std::string& n, const std::string& a) { o += "name " + esc(n) + "\nabout " + esc(a) + "\n"; };
    o += fmt("[start]\nzone %d\nat %.1f %.1f\nyaw %.1f\n", d.startZone + 1, d.sx, d.sz, cleanDeg(d.syaw));
    for (auto& t : d.themes) { o += "\n[theme]\n"; words(t.name, t.about); o += fmt("weather %s\namount %.0f\nwind %.0f\nwind_direction %.1f\nthunder %d\nwire_amount %.0f\nlightning_amount %.0f\nhail_amount %.0f\ndrones %d\nfog_color %d %d %d\nfog_distance %.0f\nfog_start %.0f\n", WX_NAME[t.weather], t.amount * 100, t.wind * 100, t.windTo * DEG, t.thunder, t.wire * 100, t.strikes * 100, t.hail * 100, t.drones, (int)(t.fog.x * 255 + .5f), (int)(t.fog.y * 255 + .5f), (int)(t.fog.z * 255 + .5f), t.dist, t.start); }
    for (auto& z : d.zones) { o += "\n[zone]\n"; words(z.name, z.about); o += fmt("size %d\ntheme %d\nseed %u\nnode %.0f %.0f\n", z.size, z.theme + 1, z.seed, z.gx, z.gy);
        for (auto& b : z.obs) { o += fmt("[object]\nkind %s\n", OB_WORD[b.kind]); words(b.name, b.about); o += fmt("at %.1f %.1f\nyaw %.1f\nseed %u\n", b.x, b.z, cleanDeg(b.yaw), b.seed); if (b.kind == OB_BUILDING) o += fmt("size %d\nguards %d\ninside %d\n", b.size, b.guards, b.inside); if (b.kind == OB_BUILDING || b.kind == OB_WEAPON) o += fmt("weapon %d\n", b.gun); } }
    for (auto& l : d.links) { o += "\n[tunnel]\n"; words(l.name, l.about); o += fmt("from %d %.1f %.1f %.1f\nto %d %.1f %.1f %.1f\nseed %u\n", l.z[0] + 1, l.x[0], l.y[0], cleanDeg(l.yaw[0]), l.z[1] + 1, l.x[1], l.y[1], cleanDeg(l.yaw[1]), l.seed); }
    return o;
}
static bool readWorld(const std::string& all, WorldD& out) {   // false: there is no world in it
    size_t p = all.find(WORLD_HEAD); if (p == std::string::npos) return false; WorldD d; int sec = 0; ThemeD* t = 0; ZoneD* z = 0; ObD* b = 0; LinkD* l = 0;
    auto un = [](const std::string& s) { std::string r; for (size_t i = 0; i < s.size(); i++) { if (s[i] == '\\' && i + 1 < s.size()) { i++; r += s[i] == 'n' ? '\n' : s[i]; } else r += s[i]; } return r; };
    while (p < all.size()) {
        size_t e = all.find('\n', p); if (e == std::string::npos) e = all.size(); std::string s = all.substr(p, e - p); p = e + 1; while (!s.empty() && s.back() == '\r') s.pop_back(); if (s.empty()) continue;
        if (s == "[start]") sec = 1; else if (s == "[theme]") { sec = 2; d.themes.push_back(ThemeD()); t = &d.themes.back(); t->name.clear(); t->drones = -1; } else if (s == "[zone]") { sec = 3; d.zones.push_back(ZoneD()); z = &d.zones.back(); } else if (s == "[object]") { if (!z) return false; sec = 4; z->obs.push_back(ObD()); b = &z->obs.back(); } else if (s == "[tunnel]") { sec = 5; d.links.push_back(LinkD()); l = &d.links.back(); }
        else {
            size_t q = s.find(' '); std::string k = s.substr(0, q), v = q == std::string::npos ? "" : s.substr(q + 1); const char* c = v.c_str(); float f = (float)atof(c); int n = atoi(c); u32 sd = (u32)strtoul(c, 0, 10);
            if (sec == 1) { if (k == "zone") d.startZone = n - 1; if (k == "at") sscanf(c, "%f %f", &d.sx, &d.sz); if (k == "yaw") d.syaw = f / DEG; }
            if (sec == 2) { if (k == "name") t->name = un(v); if (k == "about") t->about = un(v); if (k == "weather") for (int i = 0; i < WX_N; i++) if (v == WX_NAME[i]) t->weather = i; if (k == "amount") t->amount = clampf(f / 100, 0, RAIN_MOST); if (k == "wind") t->wind = clampf(f / 100, 0, 3); if (k == "wind_direction" && fabsf(f) < 1e5f) t->windTo = (f - 360 * floorf(f / 360)) / DEG; if (k == "hail_amount") t->hail = clampf(f / 100, 0, HAZARD_MOST); if (k == "thunder") t->thunder = n != 0; if (k == "wire_amount") t->wire = clampf(f / 100, 0, HAZARD_MOST); if (k == "lightning_amount") t->strikes = clampf(f / 100, 0, HAZARD_MOST); if (k == "drones") t->drones = (int)clampf((float)n, 0, (float)DRONES_MOST);
                if (k == "barbed_wire") t->wire = n != 0; if (k == "lightning") t->strikes = n != 0;   // worlds from before there were amounts
                if (k == "fog_color") { int r = 116, g = 117, bl = 112; sscanf(c, "%d %d %d", &r, &g, &bl); t->fog = V(clampf(r / 255.0f, 0, 1), clampf(g / 255.0f, 0, 1), clampf(bl / 255.0f, 0, 1)); } if (k == "fog_distance") t->dist = clampf(f, 5, 300); if (k == "fog_start") t->start = clampf(f, 0, 200); }
            if (sec == 3) { if (k == "name") z->name = un(v); if (k == "about") z->about = un(v); if (k == "size") z->size = n <= 128 ? 128 : n <= 256 ? 256 : n <= 512 ? 512 : 1024; if (k == "theme") z->theme = n - 1; if (k == "seed") z->seed = sd; if (k == "node") sscanf(c, "%f %f", &z->gx, &z->gy); }
            if (sec == 4) { if (k == "kind") for (int i = 0; i < OB_N; i++) if (v == OB_WORD[i]) b->kind = i; if (k == "name") b->name = un(v); if (k == "about") b->about = un(v); if (k == "at") sscanf(c, "%f %f", &b->x, &b->z); if (k == "yaw") b->yaw = f / DEG; if (k == "seed") b->seed = sd; if (k == "size") b->size = (int)clampf((float)n, 0, 2); if (k == "guards") b->guards = (int)clampf((float)n, 0, 20); if (k == "inside") b->inside = (int)clampf((float)n, 0, 60); if (k == "weapon") b->gun = (int)clampf((float)n, -1, 8); }
            if (sec == 5) { if (k == "name") l->name = un(v); if (k == "about") l->about = un(v); if (k == "seed") l->seed = sd; for (int i = 0; i < 2; i++) if (k == (i ? "to" : "from")) { int a = 0; float yw = 0; sscanf(c, "%d %f %f %f", &a, &l->x[i], &l->y[i], &yw); l->z[i] = a - 1; l->yaw[i] = yw / DEG; } } } }
    for (auto& q : d.themes) if (q.drones < 0) q.drones = q.wire > 0 || q.strikes > 0;   // from before there were drones: they come where there were hazards already
    if (d.zones.empty()) return false; if (d.themes.empty()) d.themes.push_back(ThemeD()); int nz = (int)d.zones.size(); auto wrap = [](float& a, int size) { if (!(fabsf(a) < 1e6f)) a = 0; a -= size * floorf(a / size); };
    for (auto& q : d.zones) { if (q.theme < 0 || q.theme >= (int)d.themes.size()) q.theme = 0; for (auto& o : q.obs) { wrap(o.x, q.size); wrap(o.z, q.size); } } std::vector<LinkD> ok; for (auto& q : d.links) if (q.z[0] >= 0 && q.z[1] >= 0 && q.z[0] < nz && q.z[1] < nz && q.z[0] != q.z[1]) { for (int i = 0; i < 2; i++) { wrap(q.x[i], d.zones[q.z[i]].size); wrap(q.y[i], d.zones[q.z[i]].size); } ok.push_back(q); } d.links = ok;
    if (d.startZone < 0 || d.startZone >= nz) d.startZone = 0; wrap(d.sx, d.zones[d.startZone].size); wrap(d.sz, d.zones[d.startZone].size); out = d; return true;
}
static bool readFile(const std::string& path, std::string& s) { FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; s.clear(); char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f); return true; }
static bool writeFile(const std::string& path, const std::string& s) {   // next to the old one first, so a crash halfway can't eat the world
    std::string tmp = path + ".tmp"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false; bool ok = fwrite(s.data(), 1, s.size(), f) == s.size(); ok &= fclose(f) == 0; return ok && MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; }

// the one to read: every zone, tunnel and theme with its name and description
static std::string layoutText(const WorldD& d, const char* const* gunName) {
    auto nm = [&](int i) { return d.zones[i].name.empty() ? fmt("zone %d", i + 1) : d.zones[i].name; }; auto thn = [&](int i) { return d.themes[i].name.empty() ? fmt("theme %d", i + 1) : d.themes[i].name; };
    auto say = [](std::string& o, const std::string& s, const char* pad) { if (s.empty()) return; std::string l; for (size_t i = 0; i <= s.size(); i++) if (i == s.size() || s[i] == '\n') { o += pad + l + "\n"; l.clear(); } else l += s[i]; };
    auto face = [](float yaw) { static const char* W[8] = { "north", "north east", "east", "south east", "south", "south west", "west", "north west" }; return W[((int)floorf(yaw / (PI / 4) + .5f) % 8 + 8) % 8]; };
    std::string o = "AND NOTHING REMAINED: WORLD LAYOUT\n"; o += fmt("%d zones, %d tunnels, %d themes. Positions are meters from the zone's north west corner, east then south.\n", (int)d.zones.size(), (int)d.links.size(), (int)d.themes.size()); o += "\nZONES\n";
    for (int i = 0; i < (int)d.zones.size(); i++) { const ZoneD& z = d.zones[i]; o += fmt("\n%d. ", i + 1) + nm(i) + (d.startZone == i ? fmt("   (the player starts here, at %.0f, %.0f)", d.sx, d.sz) : "") + "\n"; o += fmt("   size: %d m   theme: ", z.size) + thn(z.theme) + fmt("   box on the graph: %.0f, %.0f\n", z.gx, z.gy);
        std::string to; for (auto& l : d.links) for (int e = 0; e < 2; e++) if (l.z[e] == i) to += (to.empty() ? "" : ", ") + nm(l.z[1 - e]) + fmt(" (hut at %.0f, %.0f)", l.x[e], l.y[e]); o += "   tunnels to: " + (to.empty() ? "nothing" : to) + "\n"; o += "   description:" + std::string(z.about.empty() ? " none\n" : "\n"); say(o, z.about, "      ");
        if (!z.obs.empty()) o += "   in it:\n"; for (auto& b : z.obs) { o += std::string("      ") + (b.kind == OB_BUILDING ? std::string(SIZE_NAME[b.size]) + " " : "") + OB_NAME[b.kind] + (b.name.empty() ? "" : " \"" + b.name + "\"") + fmt(" at %.0f, %.0f", b.x, b.z); if (b.kind <= OB_MASKED || b.kind == OB_NPC) o += std::string(" facing ") + face(b.yaw); if (b.kind == OB_BUILDING) o += fmt(", %d guards outside, %d enemies inside, best room: ", b.guards, b.inside) + (b.gun < 0 ? "nothing" : gunName[b.gun]); if (b.kind == OB_WEAPON) o += std::string(": ") + (b.gun < 0 ? "nothing" : gunName[b.gun]); o += "\n"; say(o, b.about, "         "); } }
    o += "\nTUNNELS\n"; if (d.links.empty()) o += "none\n"; for (int i = 0; i < (int)d.links.size(); i++) { const LinkD& l = d.links[i]; o += fmt("\n%d. ", i + 1) + nm(l.z[0]) + " - " + nm(l.z[1]) + (l.name.empty() ? "" : "   \"" + l.name + "\"") + "\n"; o += "   description:" + std::string(l.about.empty() ? " none\n" : "\n"); say(o, l.about, "      "); }
    o += "\nTHEMES\n"; for (int i = 0; i < (int)d.themes.size(); i++) { const ThemeD& t = d.themes[i]; std::string by; for (int k = 0; k < (int)d.zones.size(); k++) if (d.zones[k].theme == i) by += (by.empty() ? "" : ", ") + nm(k); std::string hz; if (t.wire > 0) hz = fmt("barbed wire %.0f%%", t.wire * 100); if (t.strikes > 0) hz += std::string(hz.empty() ? "" : ", ") + fmt("lightning strikes %.0f%%", t.strikes * 100); if (t.hail > 0) hz += std::string(hz.empty() ? "" : ", ") + fmt("rock hail %.0f%%", t.hail * 100); if (t.drones > 0) hz +=std::string(hz.empty() ? "" : ", ") + fmt("%d drone%s", t.drones, t.drones > 1 ? "s" : ""); o += fmt("\n%d. ", i + 1) + thn(i) + "\n   used by: " + (by.empty() ? "nothing" : by) + "\n";
        o += std::string("   weather: ") + WX_NAME[t.weather] + (t.weather ? fmt(" at %.0f%%", t.amount * 100) : "") + fmt(", wind %.0f%% toward ", t.wind * 100) + windWord(t.windTo) + (t.thunder ? ", thunder" : "") + "\n   hazards: " + (hz.empty() ? "none" : hz) + fmt("\n   fog: color %d %d %d (#%02x%02x%02x), you see %.0f m into it, it starts %.0f m away\n", (int)(t.fog.x * 255 + .5f), (int)(t.fog.y * 255 + .5f), (int)(t.fog.z * 255 + .5f), (int)(t.fog.x * 255 + .5f), (int)(t.fog.y * 255 + .5f), (int)(t.fog.z * 255 + .5f), t.dist, t.start); o += "   description:" + std::string(t.about.empty() ? " none\n" : "\n"); say(o, t.about, "      "); }
    return o;
}
