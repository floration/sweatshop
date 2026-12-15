// custom_holes.h - holes made by players: plain text files in the holes\ folder next to the exe, using the same maps as
// holes.h. See holes\README.txt for the format. Portable C++, no Windows.
#pragma once
#include "physics.h"
#include "holes.h"

struct CustomHole { std::string name, tiles, heights, feats, tip, file; int par = 3, theme = TH_GARDEN; HoleDef def; };
static std::vector<CustomHole*> g_custom;   // never freed: they live as long as the game
static const int MAX_CUSTOM = 24;
static const HoleDef& holeDef(int i) { return i < 18 ? HOLES[i] : g_custom[i - 18]->def; }
static int holeCount() { return 18 + (int)g_custom.size(); }

// Fills `out` from a hole file. Returns "" when the hole is good, otherwise what is wrong with it.
static std::string parseHoleText(const std::string& text, CustomHole& out) {
    std::string* sect = 0; std::vector<std::string> L; { std::string cur; for (char c : text) { if (c == '\n') { L.push_back(cur); cur.clear(); } else if (c != '\r') cur += c; } L.push_back(cur); }
    auto trim = [](std::string s) { while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back(); size_t a = 0; while (a < s.size() && (s[a] == ' ' || s[a] == '\t')) a++; return s.substr(a); };
    auto clean = [](std::string s, size_t maxLen) { std::string o; for (char c : s) { unsigned char u = (unsigned char)c; if (u < 32 || u > 126) c = '?'; if (c >= 'a' && c <= 'z') c = (char)(c - 32); o += c; } if (o.size() > maxLen) o.resize(maxLen); return o; };
    bool gotPar = false;
    for (size_t n = 0; n < L.size(); n++) {
        std::string line = L[n]; if (!line.empty() && line[0] == '#') continue;
        size_t colon = line.find(':'); std::string key = colon == std::string::npos ? "" : trim(line.substr(0, colon)); for (auto& c : key) c = (char)tolower((unsigned char)c);
        bool isKey = key == "name" || key == "par" || key == "theme" || key == "tip" || key == "tiles" || key == "heights" || key == "feats" || key == "features";
        if (!isKey) { if (sect) { *sect += line; *sect += '\n'; } continue; }
        std::string val = trim(line.substr(colon + 1)); sect = 0;
        if (key == "name") out.name = clean(val, 24);
        else if (key == "tip") out.tip = clean(val, 72);
        else if (key == "par") { out.par = atoi(val.c_str()); gotPar = true; }
        else if (key == "theme") { std::string v = clean(val, 16); out.theme = v.find("SEA") == 0 ? TH_SEASIDE : v.find("MID") == 0 || v.find("NIGHT") == 0 ? TH_MIDNIGHT : TH_GARDEN; }
        else { sect = key == "tiles" ? &out.tiles : key == "heights" ? &out.heights : &out.feats; if (!val.empty()) { *sect += val; *sect += '\n'; } }
    }
    if (out.name.empty()) out.name = "CUSTOM HOLE";
    if (!gotPar || out.par < 1 || out.par > 7) return "par must be between 1 and 7";
    int tees = 0, cups = 0, rows = 0, cols = 0; { std::string cur; for (char c : out.tiles + "\n") { if (c == '\n') { while (!cur.empty() && cur.back() == ' ') cur.pop_back(); if (!cur.empty()) { rows++; cols = tmax(cols, (int)cur.size()); } cur.clear(); } else { cur += c; if (c == 'T') tees++; if (c == 'H') cups++; } } }
    if (!rows) return "no tiles: section";
    if (rows > 40 || cols > 40) return "the map is bigger than 40 x 40";
    if (tees != 1) return "the map needs exactly one tee (T)";
    if (cups != 1) return "the map needs exactly one cup (H)";
    Hole h; h.load(out.tiles.c_str(), out.heights.empty() ? 0 : out.heights.c_str(), out.feats.c_str()); if (h.cupI < 0) return "the cup is missing";
    out.def.name = out.name.c_str(); out.def.par = out.par; out.def.theme = out.theme; out.def.tiles = out.tiles.c_str(); out.def.heights = out.heights.empty() ? 0 : out.heights.c_str(); out.def.feats = out.feats.c_str(); out.def.tip = out.tip.c_str();
    return "";
}
