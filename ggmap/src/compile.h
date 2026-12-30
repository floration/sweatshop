// compile.h - which compiler each game uses, where it is, and what it is told for each kind of compile. Nothing in here runs anything, that is
// in gamerun.h. The options were read out of the sources of NetRadiant-custom's q3map2, ericw-tools, SDHLT, Valve's SDK, Doom 3 and dieselmap
#pragma once

enum { CK_Q3, CK_ERIC, CK_HLT, CK_SRC, CK_DMAP, CK_CD };   // the kinds of compilers
enum { CM_ENTS, CM_NOLIGHT, CM_TEST, CM_FINAL, CM_OWN, CM_COUNT };   // what a compile is for
static const char* const CMN[CM_COUNT] = { "Entities only", "No light", "Basic light", "Final", "My own command" };
static const char* const CMKEY[CM_COUNT] = { "entities", "no_light", "test", "final", "own" };   // for the AI
static int kindOf(int g) { return q3Like(g) ? CK_Q3 : g == G_Q1 || g == G_Q2 ? CK_ERIC : g == G_HL ? CK_HLT : g == G_HL2 ? CK_SRC : g == G_CD ? CK_CD : CK_DMAP; }
struct CompKind { const char *name, *page, *hint; std::vector<std::vector<const char*>> exe; };   // exe: per stage the names the program can have, the best one first
static CompKind compKind(int g) {
    switch (kindOf(g)) {
    case CK_Q3: return { "q3map2", "https://github.com/Garux/netradiant-custom/releases", "q3map2.exe, for example the one of NetRadiant-custom", { { "q3map2.exe", "q3map2_x64.exe" } } };
    case CK_ERIC: return { "ericw-tools", "https://github.com/ericwa/ericw-tools/releases", g == G_Q2 ? "qbsp.exe of ericw-tools 2.0 or newer, with vis and light next to it" : "qbsp.exe of ericw-tools, with vis and light next to it", { { "qbsp.exe" }, { "vis.exe" }, { "light.exe" } } };
    case CK_HLT: return { "SDHLT", "https://github.com/seedee/SDHLT/releases", "sdHLCSG.exe or hlcsg.exe, with the BSP, VIS and RAD programs next to it", { { "sdHLCSG_x64.exe", "sdHLCSG.exe", "hlcsg_x64.exe", "hlcsg.exe" }, { "sdHLBSP_x64.exe", "sdHLBSP.exe", "hlbsp_x64.exe", "hlbsp.exe" }, { "sdHLVIS_x64.exe", "sdHLVIS.exe", "hlvis_x64.exe", "hlvis.exe" }, { "sdHLRAD_x64.exe", "sdHLRAD.exe", "hlrad_x64.exe", "hlrad.exe" } } };
    case CK_SRC: return { "Valve's vbsp", "", "vbsp.exe, with vvis and vrad next to it. Steam: Source SDK Base 2013 Singleplayer, in Tools", { { "vbsp.exe" }, { "vvis.exe" }, { "vrad.exe" } } };
    case CK_CD: return { "ggmap itself", "", "dieselmap.exe", { { "dieselmap.exe" } } };
    default: return { "the game itself", "", g == G_Q4 ? "Quake4.exe" : "Doom3.exe or dhewm3.exe", { g == G_Q4 ? std::vector<const char*>{ "Quake4.exe" } : std::vector<const char*>{ "Doom3.exe", "dhewm3.exe" } } };
    }
}
static const char* modeNote(int g, int m) {
    const int k = kindOf(g); if (m == CM_OWN) return "The command you write below"; if (k == CK_CD) return m == CM_ENTS ? "The game keeps everything in one file, so this writes all of it. It is quick" : "The whole map. The game does the light itself, so these three are the same"; if (k == CK_DMAP) return m == CM_ENTS ? "Only copies the .map, the game reads the entities from there" : m == CM_NOLIGHT ? "Without the paths for monsters. The game does the light itself" : m == CM_TEST ? "Everything. The game does the light itself, so this is the same as Final" : "Everything, with the paths for monsters";
    return m == CM_ENTS ? "A second or so. Only after moving or changing entities, not brushes" : m == CM_NOLIGHT ? "Quick, to run around in it. The game shows it fully bright" : m == CM_TEST ? "Quick light with shadows, to judge the mood" : "The best the compiler can do, for a release. Can take very long";
}

// ---- where it is ----
static void exesBelow(const std::string& dir, int deep, std::vector<std::string>& r) { r.push_back(dir); if (deep <= 0 || r.size() > 300) return; WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(widen(dir + "\\*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return; do if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY && fd.cFileName[0] != L'.') exesBelow(dir + "\\" + narrow(fd.cFileName), deep - 1, r); while (FindNextFileW(h, &fd)); FindClose(h); }
static std::vector<std::string> exesIn(int g, const std::string& dir) {   // all stages out of one folder, or nothing
    std::vector<std::string> r; for (auto& names : compKind(g).exe) { std::string f; for (const char* n : names) if (exists(dir + "\\" + n)) { f = dir + "\\" + n; break; } if (f.empty()) return {}; r.push_back(f); } return r;
}
static std::vector<std::string> findCompiler(int g) {   // the default one
    if (kindOf(g) == CK_CD) return {}; std::vector<std::string> d; exesBelow(A.dir + "\\compilers", 3, d); const std::string& gd = g_gameDir[g]; const int k = kindOf(g); if (!gd.empty()) { const std::string up = dirOf(gd); for (const char* s : { "", "\\bin", "\\bin\\x64", "\\tools", "\\compilers", "\\radiant" }) d.push_back(up + s); d.push_back(gd); if (k == CK_SRC) for (const char* s : { "\\Source SDK Base 2013 Singleplayer\\bin", "\\Source SDK Base 2013 Multiplayer\\bin", "\\Half-Life 2\\bin" }) d.push_back(dirOf(up) + s); }
    if (!A.noShell) { if (k == CK_SRC) for (const char* s : { "Source SDK Base 2013 Singleplayer", "Source SDK Base 2013 Multiplayer", "Half-Life 2" }) d.push_back(steamDir() + "\\steamapps\\common\\" + s + "\\bin"); if (k == CK_Q3) for (const char* s : { "C:\\netradiant-custom", "C:\\Program Files\\netradiant-custom", "C:\\Program Files (x86)\\netradiant-custom", "C:\\GtkRadiant", "C:\\Program Files (x86)\\GtkRadiant 1.6.6" }) d.push_back(s); }
    for (auto& s : d) { auto r = exesIn(g, s); if (!r.empty()) return r; } return {};
}
static std::vector<std::string> altCompiler(int g) {   // the one the user picked: a program, or the folder it is in
    const std::string& p = g_cmpAlt[g]; if (p.empty() || !exists(p)) return {}; const bool dir = GetFileAttributesW(widen(p).c_str()) & FILE_ATTRIBUTE_DIRECTORY; if (dir) return exesIn(g, p); if (compKind(g).exe.size() == 1) return { p }; return exesIn(g, dirOf(p));
}

// ---- what it is told ----
static std::string qt(const std::string& s) { return "\"" + s + "\""; }
static std::vector<std::string> compSteps(int g, int m, const std::vector<std::string>& x, const std::string& base, const std::string& ext) {   // the command lines, in order. x: the programs
    std::vector<std::string> r; const std::string map = " " + qt(base + ext), bsp = " " + qt(base + ".bsp"), bare = " " + qt(base), &gd = g_gameDir[g]; const std::string up = dirOf(gd), mod = baseOf(g, gd); const bool fin = m == CM_FINAL;
    switch (kindOf(g)) {
    case CK_Q3: {
        const bool q3 = g == G_Q3; const std::string e = qt(x[0]), at = std::string(" -game ") + (q3 ? "quake3" : "qfusion") + " -fs_basepath " + qt(up) + (q3 || mod.empty() ? "" : " -fs_game " + qt(leaf(mod))) + " -fs_game " + qt(leaf(gd));
        if (m == CM_ENTS) return { e + " -onlyents" + at + map }; const std::string fine = !fin ? "" : q3 ? " -samplesize 8" : " -samplesize 4"; r.push_back(e + " -meta" + fine + at + map); r.push_back(e + " -vis" + (fin ? "" : " -fast") + at + map); if (m == CM_NOLIGHT) return r;
        r.push_back(e + " -light" + (fin ? fine + " -samples 4 -samplessearchboxsize 2 -bounce 8 -bouncegrid -patchshadows -dirty" : " -fast -patchshadows") + at + map); return r;
    }
    case CK_ERIC: {
        const bool q2 = g == G_Q2; const std::string at = !q2 ? "" : " -basedir " + qt(mod.empty() ? gd : mod) + (mod.empty() ? "" : " -gamedir " + qt(gd)); const std::string B = qt(x[0]) + (q2 ? " -q2bsp" : "") + at, V = qt(x[1]), L = qt(x[2]) + at;
        if (m == CM_ENTS) return { B + " -onlyents" + map, L + " -onlyents" + bsp }; r = { B + map, V + (fin ? " -level 4" : " -fast") + bsp }; if (m == CM_NOLIGHT) return r; r.push_back(L + (!fin ? "" : q2 ? " -extra4 -bounce 8 -dirt 1 -emissivequality high" : " -extra4 -bounce 1 -dirt 1 -lit") + bsp); return r;
    }
    case CK_HLT:
        if (m == CM_ENTS) return { qt(x[0]) + " -onlyents" + bare }; r = { qt(x[0]) + bare, qt(x[1]) + bare, qt(x[2]) + (fin ? " -full" : " -fast") + bare }; if (m != CM_NOLIGHT) r.push_back(qt(x[3]) + (fin ? " -extra -bounce 16" : " -fast") + bare); return r;
    case CK_SRC: {
        const std::string at = " -game " + qt(gd); if (m == CM_ENTS) return { qt(x[0]) + " -onlyents" + at + bare }; r = { qt(x[0]) + at + bare, qt(x[1]) + (fin ? "" : " -fast") + at + bare }; if (m != CM_NOLIGHT) r.push_back(qt(x[2]) + (fin ? " -both -final -StaticPropLighting -StaticPropPolys -TextureShadows" : " -ldr -fast") + at + bare); return r;
    }
    case CK_DMAP: if (m == CM_ENTS) return {}; return { qt(x[0]) + (mod.empty() ? "" : " +set fs_game " + qt(leaf(gd))) + " +set r_fullscreen 0 +dmap" + (m == CM_NOLIGHT ? " noAAS" : "") + " " + qt("maps/" + leaf(base)) + " +quit" };
    default: if (x.empty()) return {}; return { qt(x[0]) + map };
    }
}
static std::vector<std::string> compMakes(int g) { switch (kindOf(g)) { case CK_ERIC: return { ".bsp", ".lit" }; case CK_CD: return { ".cdmap" }; case CK_DMAP: return {}; default: return { ".bsp" }; } }
