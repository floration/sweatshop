// entdefs.h - entity lists of the games: Radiant .def and .ent, Hammer and TrenchBroom .fgd, and the .def files of Doom 3 and Quake 4
#pragma once

static std::string trim(const std::string& s) { size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
static bool isModelFile(const std::string& p) { static const std::set<std::string> E = { "md3", "mdc", "md2", "mdl", "md5mesh", "ase", "obj", "lwo", "iqm", "glb", "bsp" }; return E.count(extOf(p)) != 0; }
static void firstKeys(EntClass& c) {   // what a freshly placed entity gets
    if (!c.point || !c.def.empty()) return; auto has = [&](const char* k) { for (auto& q : c.keys) if (q.key == k) return true; return false; }; auto def = [&](const char* k, const char* v) { for (auto& q : c.keys) if (q.key == k && !q.def.empty()) return q.def; return std::string(v); }; bool start = c.name.compare(0, 11, "info_player") == 0 || c.name.compare(0, 8, "team_CTF") == 0 || c.name.compare(0, 8, "monster_") == 0 || c.name.compare(0, 4, "npc_") == 0;
    if (has("angles")) c.def.push_back({ "angles", def("angles", "0 0 0") }); else if (start || has("angle")) c.def.push_back({ "angle", def("angle", "0") }); if (c.name.compare(0, 5, "light") == 0) for (const char* k : { "light", "_light", "light_radius", "pitch", "_cone", "_cone2", "_inner_cone" }) if (has(k)) { std::string v = def(k, !strcmp(k, "light") ? "300" : !strcmp(k, "_light") ? "255 255 230 200" : !strcmp(k, "light_radius") ? "300 300 300" : ""); if (!v.empty()) c.def.push_back({ k, v }); } if (c.name == "light" && c.def.empty()) c.def.push_back({ "light", "300" });
}

// ---- Radiant .def: comments that start with QUAKED ----
static std::vector<EntClass> parseDef(const std::string& s) {
    std::vector<EntClass> out; for (size_t p = 0; (p = s.find("/*QUAKED", p)) != std::string::npos;) {
        size_t e = s.find("*/", p); if (e == std::string::npos) break; std::string t = s.substr(p + 8, e - p - 8); p = e; size_t nl = t.find('\n'); std::string h = trim(t.substr(0, nl)), body = nl == std::string::npos ? "" : t.substr(nl + 1); EntClass c; size_t a = h.find_first_of(" \t("); c.name = h.substr(0, a); if (c.name.empty()) continue; h = a == std::string::npos ? "" : h.substr(a); c.point = false; c.col = 0xB48AD8;
        std::vector<std::array<double, 3>> v; size_t q = 0; while (v.size() < 3 && (q = h.find('(', q)) != std::string::npos) { std::array<double, 3> k; size_t z = h.find(')', q); if (z == std::string::npos || sscanf(h.c_str() + q + 1, "%lf %lf %lf", &k[0], &k[1], &k[2]) != 3) break; v.push_back(k); h = h.substr(0, q) + " " + h.substr(z + 1); }
        if (!v.empty()) { c.col = 0; for (double x : v[0]) c.col = c.col << 8 | (u32)(std::max(0., std::min(1., x)) * 255 + .5); } if (v.size() == 3) { c.point = true; c.mn = V3(v[1][0], v[1][1], v[1][2]); c.mx = V3(v[2][0], v[2][1], v[2][2]); }
        std::vector<EntKey> flags; { int bit = 0; std::string w; for (char ch : h + " ") if ((u8)ch <= 32) { if (w == "?" || w.empty()) { w.clear(); continue; } if (w != "-" && w != "x" && w != "X" && bit < 32) { EntKey k; k.key = k.label = w; k.bit = bit; flags.push_back(k); } bit++; w.clear(); } else w += ch; }
        int sec = 0; size_t b = 0; while (b < body.size()) {   // sec: 0 description, 1 keys, 2 flags, 3 notes and the rest
            size_t z = body.find('\n', b); if (z == std::string::npos) z = body.size(); std::string l = trim(body.substr(b, z - b)); b = z + 1; if (l.empty()) continue; std::string lo = lower(l); if (lo.compare(0, 3, "---") == 0) { sec = lo.find("flag") != std::string::npos ? 2 : lo.find("key") != std::string::npos && lo.find("do not set") == std::string::npos ? 1 : 3; continue; }
            { size_t m = lo.find("model=\""); if (m == std::string::npos) m = lo.find("defaultmdl=\""); if (m != std::string::npos) { size_t x = l.find('"', m), y = l.find('"', x + 1); if (y != std::string::npos) c.model = slashes(l.substr(x + 1, y - x - 1)); continue; } }
            std::string k, d; if (l[0] == '"') { size_t y = l.find('"', 1); if (y == std::string::npos) continue; k = l.substr(1, y - 1); d = trim(l.substr(y + 1)); if (!d.empty() && (d[0] == ':' || d[0] == '-')) d = trim(d.substr(1)); } else if (sec == 1 || sec == 2) { size_t y = l.find(':'); if (y != std::string::npos) { k = trim(l.substr(0, y)); d = trim(l.substr(y + 1)); } if (k.find(' ') != std::string::npos) k.clear(); }
            if (!k.empty()) { bool fl = false; for (auto& f : flags) if (lower(f.key) == lower(k)) { f.desc = d; fl = true; } bool dup = k == "classname" || k == "origin" || k == "spawnflags"; for (auto& x : c.keys) dup |= x.key == k; if (fl || dup || sec == 2) continue; EntKey n; n.key = k; n.desc = d; c.keys.push_back(n); continue; }
            if (sec == 0) c.desc += (c.desc.empty() ? "" : " ") + l;
        }
        if (c.desc.size() > 300) c.desc.resize(300); c.keys.insert(c.keys.end(), flags.begin(), flags.end()); firstKeys(c); if (c.name != "worldspawn" || !c.keys.empty()) out.push_back(c);
    } return out;
}

// ---- .fgd ----
struct FgdBox { std::vector<EntClass> all; std::map<std::string, size_t> ix; std::set<std::string> base, sized, colored; };
static void parseFgd(const std::string& s, const std::string& dir, FgdBox& o, int depth) {
    Tok t(s, "@=:[](),+{}"); bool have = t.next(); auto str = [&]() { std::string r = t.s; bool q = t.quoted; have = t.next(); while (q && have && t.is("+")) { have = t.next(); if (have && t.quoted) { r += t.s; have = t.next(); } } return r; };
    while (have) {
        if (!t.is("@")) { have = t.next(); continue; } if (!(have = t.next())) break; std::string kind = lower(t.s); have = t.next();
        if (kind == "include") { if (have && t.quoted && depth < 8) { std::vector<u8> d; if (readFile(dir + "\\" + t.s, d)) parseFgd(std::string((const char*)d.data(), d.size()), dir, o, depth + 1); } continue; }
        if (kind.size() < 6 || kind.compare(kind.size() - 5, 5, "class")) continue; EntClass c; c.col = 0xB48AD8; c.point = kind != "solidclass"; bool sized = false, colored = false;
        auto inherit = [&](const std::string& n) { auto it = o.ix.find(lower(n)); if (it == o.ix.end()) return; const EntClass& b = o.all[it->second]; for (auto& k : b.keys) { bool dup = false; for (auto& q : c.keys) dup |= q.key == k.key && q.bit == k.bit; if (!dup) c.keys.push_back(k); } if (!sized && o.sized.count(lower(n))) { c.mn = b.mn; c.mx = b.mx; sized = true; } if (!colored && o.colored.count(lower(n))) { c.col = b.col; colored = true; } if (c.model.empty()) c.model = b.model; };
        std::vector<std::string> bases; while (have && !t.is("=") && !t.is("@")) { std::string mod = lower(t.s); have = t.next(); if (!have || !t.is("(")) continue; std::vector<std::string> arg; std::string mdl; int d = 1; while (d && (have = t.next())) { if (t.is("(")) d++; else if (t.is(")")) d--; else { if (mdl.empty() && isModelFile(t.s)) mdl = slashes(t.s); if (!t.is(",")) arg.push_back(t.s); } } have = t.next();
            if (mod == "base") bases = arg; else if (mod == "size" && arg.size() >= 3) { double v[6] = {}; for (size_t i = 0; i < 6 && i < arg.size(); i++) v[i] = atof(arg[i].c_str()); if (arg.size() >= 6) { c.mn = V3(v[0], v[1], v[2]); c.mx = V3(v[3], v[4], v[5]); } else { c.mx = V3(v[0] / 2, v[1] / 2, v[2] / 2); c.mn = -c.mx; } sized = true; } else if (mod == "color" && arg.size() >= 3) { c.col = 0; for (int i = 0; i < 3; i++) c.col = c.col << 8 | (u32)std::max(0, std::min(255, atoi(arg[i].c_str()))); colored = true; } else if (!mdl.empty() && c.model.empty()) c.model = mdl; }
        if (!have || !t.is("=")) continue; have = t.next(); if (!have) break; c.name = t.s; have = t.next(); if (have && t.is(":")) { have = t.next(); if (have && t.quoted) c.desc = str(); } while (have && !t.is("[") && !t.is("@")) have = t.next();
        if (have && t.is("[")) { have = t.next(); while (have && !t.is("]") && !t.is("@")) {
            bool io = false; std::string k = t.s; have = t.next(); if ((lower(k) == "input" || lower(k) == "output") && have && !t.is("(")) { io = true; k = t.s; have = t.next(); } if (!have || !t.is("(")) continue; have = t.next(); std::string ty = lower(t.s); while (have && !t.is(")")) have = t.next(); if (have) have = t.next(); while (have && !t.quoted && (lower(t.s) == "readonly" || lower(t.s) == "report")) have = t.next(); EntKey q; q.key = k;
            for (int f = 0; f < 3 && have && t.is(":"); f++) { have = t.next(); if (have && t.is(":")) { f++; have = t.next(); } if (!have || t.is("=") || t.is("]")) break; std::string v = str(); (f == 0 ? q.label : f == 1 ? q.def : q.desc) = v; }
            if (have && t.is("=")) { have = t.next(); if (have && t.is("[")) { have = t.next(); while (have && !t.is("]")) { std::string v = str(), lab; if (have && t.is(":")) { have = t.next(); if (have) lab = str(); } while (have && t.is(":")) { have = t.next(); if (have) str(); } if (ty == "flags") { u32 n = (u32)atoll(v.c_str()); EntKey fl; fl.key = fl.label = lab; fl.bit = 0; while (n > 1) { n >>= 1; fl.bit++; } if (!lab.empty()) c.keys.push_back(fl); } else if (!lab.empty() && q.desc.size() < 160) q.desc += (q.desc.empty() ? "" : ", ") + v + " " + lab; } if (have) have = t.next(); } }
            if (!io && ty != "flags" && !k.empty() && k != "origin") c.keys.push_back(q); } if (have && t.is("]")) have = t.next(); }
        for (auto& b : bases) inherit(b); if (c.name.empty()) continue; std::string n = lower(c.name); if (kind == "baseclass") o.base.insert(n); else o.base.erase(n); if (sized) o.sized.insert(n); if (colored) o.colored.insert(n); auto it = o.ix.find(n); if (it != o.ix.end()) o.all[it->second] = c; else { o.ix[n] = o.all.size(); o.all.push_back(c); }
    }
}

// ---- Doom 3 and Quake 4: entityDef blocks, and model blocks that say which mesh an animated thing has ----
struct DoomDefs { std::map<std::string, std::map<std::string, std::string>> ent, mdl; };
static void parseDoom(const std::string& s, DoomDefs& o) {
    Tok t(s, "{}"); while (t.next()) { std::string kind = lower(t.s); if (t.is("{")) { t.skipBlock(); continue; } if (kind != "entitydef" && kind != "model") continue; if (!t.next()) break; std::string n = t.s; if (!t.next() || !t.is("{")) continue;
        if (kind == "entitydef") { auto& m = o.ent[n]; while (t.next() && !t.is("}")) { if (t.is("{")) { t.skipBlock(); continue; } std::string k = lower(t.s); if (!t.next() || t.is("}")) break; m[k] = t.s; } }
        else { auto& m = o.mdl[lower(n)]; while (t.next() && !t.is("}")) { std::string k = lower(t.s); if (t.is("{")) t.skipBlock(); else if ((k == "mesh" || k == "inherit") && t.next()) m[k] = t.s; } } }
}
static std::vector<EntClass> doomClasses(DoomDefs& o) {
    std::vector<EntClass> r; auto val = [&](std::string n, const std::string& k) { for (int i = 0; i < 16; i++) { auto it = o.ent.find(n); if (it == o.ent.end()) return std::string(); auto v = it->second.find(k); if (v != it->second.end()) return v->second; auto in = it->second.find("inherit"); if (in == it->second.end()) return std::string(); n = in->second; } return std::string(); };
    for (auto& e : o.ent) {
        std::string mn = val(e.first, "editor_mins"), mx = val(e.first, "editor_maxs"), col = val(e.first, "editor_color"); if (mn.empty() && col.empty()) continue; EntClass c; c.name = e.first; c.point = mn.empty() || mn[0] != '?'; c.col = 0xB48AD8; double v[3]; if (sscanf(col.c_str(), "%lf %lf %lf", v, v + 1, v + 2) == 3) { c.col = 0; for (double x : v) c.col = c.col << 8 | (u32)(std::max(0., std::min(1., x)) * 255 + .5); }
        if (sscanf(mn.c_str(), "%lf %lf %lf", v, v + 1, v + 2) == 3) c.mn = V3(v[0], v[1], v[2]); if (sscanf(mx.c_str(), "%lf %lf %lf", v, v + 1, v + 2) == 3) c.mx = V3(v[0], v[1], v[2]); c.desc = val(e.first, "editor_usage"); std::string at = e.first; std::set<std::string> seen;
        for (int i = 0; i < 16; i++) { auto it = o.ent.find(at); if (it == o.ent.end()) break; for (auto& k : it->second) if (k.first.compare(0, 7, "editor_") == 0) { size_t sp = k.first.find(' '); if (sp == std::string::npos) continue; EntKey q; q.key = trim(k.first.substr(sp + 1)); q.desc = k.second; if (seen.insert(q.key).second) c.keys.push_back(q); } auto in = it->second.find("inherit"); if (in == it->second.end()) break; at = in->second; }
        std::string m = val(e.first, "model"); for (int i = 0; i < 16 && !m.empty() && !isModelFile(m); i++) { auto it = o.mdl.find(lower(m)); if (it == o.mdl.end()) { m.clear(); break; } auto q = it->second.find("mesh"); if (q != it->second.end()) m = q->second; else { q = it->second.find("inherit"); m = q == it->second.end() ? "" : q->second; } } if (isModelFile(m)) c.model = slashes(m); if (c.point) c.def.push_back(c.name == "light" ? std::make_pair(std::string("light_radius"), std::string("300 300 300")) : std::make_pair(std::string("angle"), std::string("0"))); r.push_back(c);
    } return r;
}

static std::vector<EntClass> readClasses(const std::string& path) {   // "game:..." reads out of the archives
    std::vector<u8> d; std::vector<EntClass> out; if (!fileData(path, d)) return out; std::string s((const char*)d.data(), d.size()), e = extOf(path); if (e == "ent" || e == "xml") out = parseEnt(s); else if (e == "fgd") { FgdBox b; parseFgd(s, dirOf(path), b, 0); for (auto& c : b.all) if (!b.base.count(lower(c.name))) { firstKeys(c); out.push_back(c); } } else if (s.find("QUAKED") != std::string::npos) out = parseDef(s); else { DoomDefs o; parseDoom(s, o); out = doomClasses(o); }
    std::stable_sort(out.begin(), out.end(), [](const EntClass& a, const EntClass& b) { return a.name < b.name; }); return out;
}
