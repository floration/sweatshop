// boards.h - boards made in the level editor. Each one is a small text file in boards\ next to the exe, so it can be shared.
#pragma once
#include "levels.h"
#include <windows.h>
#include <memory>

static const int MAXB = 19, MAXH = 6;   // tiles a side (the mercury's height map covers 19), and floor levels
static const char* const BOARD_CHARS = ".# S^01234567rgbwfhxmackACKRGBYPTW<>nvuUlLoqeizDFj";

struct BoardData { std::string name = "New board", hint; int count = 180, need = 60, par = 20, style = 0; std::vector<std::string> map, hgt; };
struct Board : BoardData {
    std::string file; float best = 0; int medal = 0; LevelDef def = {};
    void sync() { def.name = name.c_str(); def.hint = hint.c_str(); def.count = count; def.need = need / 100.0f; def.par = (float)par; def.bot = ""; def.map.clear(); def.hgt.clear(); for (auto& r : map) def.map.push_back(r.c_str()); for (auto& r : hgt) def.hgt.push_back(r.c_str()); }
    static bool typable(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c && strchr(" .,:!?-+/%()'=", c)); }
    static void clean(std::string& s, size_t most) { std::string o; for (char c : s) if (typable((u8)c) && o.size() < most) o += c; s = o; }
    // A file may come from anywhere: force it into something the game can load
    void tidy() {
        clean(name, 24); clean(hint, 64); if (name.empty()) name = "Unnamed"; count = clampi(count, 60, 360); need = clampi(need, 5, 90); par = clampi(par, 1, 600); style = clampi(style, 0, SECTS - 1);
        if (map.size() > (size_t)MAXB) map.resize(MAXB); while (map.size() < 4) map.push_back("...."); size_t w = 4; for (auto& r : map) w = tmax(w, tmin(r.size(), (size_t)MAXB)); bool start = false; hgt.resize(map.size());
        for (size_t z = 0; z < map.size(); z++) { map[z].resize(w, ' '); hgt[z].resize(w, '0'); for (char& c : map[z]) { if (!c || !strchr(BOARD_CHARS, c)) c = '.'; if (c == 'S') { if (start) c = '.'; start = true; } } for (char& c : hgt[z]) if (c < '0' || c > '0' + MAXH) c = '0'; }
        sync();
    }
    void fresh() { name = "New board"; hint = "Made in the workshop."; map = { "#############", "#...........#", "#.S.........#", "#...........#", "#...........#", "#...........#", "#.........00#", "#.........00#", "#############" }; hgt.clear(); tidy(); }
    bool read(const std::string& path) {
        FILE* f = fopen(path.c_str(), "r"); if (!f) return false; char b[256]; int in = 0; bool ok = false; map.clear(); hgt.clear();
        while (fgets(b, sizeof b, f)) { std::string s = b; while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); if (s.compare(0, 14, "liquidus board") == 0) { ok = true; continue; }
            if (!s.empty() && s[0] == '|') { size_t e = s.rfind('|'); std::string r = e > 0 ? s.substr(1, e - 1) : s.substr(1); if (in == 1 && map.size() < (size_t)MAXB) map.push_back(r); if (in == 2 && hgt.size() < (size_t)MAXB) hgt.push_back(r); continue; }
            size_t c = s.find(':'); if (c == std::string::npos) continue; std::string k = s.substr(0, c), v = s.substr(c + 1); while (!v.empty() && v[0] == ' ') v.erase(0, 1); int n = atoi(v.c_str());
            if (k == "name") name = v; else if (k == "hint") hint = v; else if (k == "mercury") count = n; else if (k == "basin percent") need = n; else if (k == "gold seconds") par = n; else if (k == "style") style = n; else if (k == "map") in = 1; else if (k == "heights") in = 2; }
        fclose(f); if (ok && !map.empty()) { tidy(); return true; } return false;
    }
    bool write(const std::string& dir) {
        CreateDirectoryA(dir.c_str(), 0); FILE* f = fopen((dir + "\\" + file).c_str(), "w"); if (!f) return false;
        fprintf(f, "liquidus board 1\nname: %s\nhint: %s\nmercury: %d\nbasin percent: %d\ngold seconds: %d\nstyle: %d\nmap:\n", name.c_str(), hint.c_str(), count, need, par, style); for (auto& r : map) fprintf(f, "|%s|\n", r.c_str()); fprintf(f, "heights:\n"); for (auto& r : hgt) fprintf(f, "|%s|\n", r.c_str()); return fclose(f) == 0;
    }
};
typedef std::vector<std::unique_ptr<Board>> Boards;   // pointers, because a board's LevelDef points into its own strings
static Boards scanBoards(const std::string& dir) {
    Boards o; WIN32_FIND_DATAA d; HANDLE h = FindFirstFileA((dir + "\\*.txt").c_str(), &d); if (h == INVALID_HANDLE_VALUE) return o;
    do { if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue; std::unique_ptr<Board> b(new Board()); b->file = d.cFileName; if (b->read(dir + "\\" + b->file)) o.push_back(std::move(b)); } while (o.size() < 200 && FindNextFileA(h, &d)); FindClose(h);
    std::sort(o.begin(), o.end(), [](const std::unique_ptr<Board>& a, const std::unique_ptr<Board>& b) { return a->file < b->file; }); return o;
}
static std::string freeName(const std::string& dir) { char b[32]; for (int i = 1;; i++) { snprintf(b, sizeof b, "board-%02d.txt", i); if (GetFileAttributesA((dir + "\\" + b).c_str()) == INVALID_FILE_ATTRIBUTES) return b; } }
