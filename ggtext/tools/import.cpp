// import: collects the fonts and effects of the other sweatshop projects into ggtext.
// build.bat runs it before compiling. Everything it makes is committed (src/imported, assets/fonts), so ggtext also
// builds on its own: when a neighbouring folder is missing, the copy that is already here stays as it is.
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int g_changed = 0, g_kept = 0, g_bad = 0;
static bool slurp(const std::string& p, std::string& s) {
    FILE* f = fopen(p.c_str(), "rb"); if (!f) return false;
    s.clear(); char b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n);
    fclose(f); return true;
}
static void spill(const std::string& p, const std::string& s) {
    std::string old; if (slurp(p, old) && old == s) return;
    FILE* f = fopen(p.c_str(), "wb"); if (!f || fwrite(s.data(), 1, s.size(), f) != s.size()) { printf("import: cannot write %s\n", p.c_str()); g_bad++; if (f) fclose(f); return; }
    fclose(f); g_changed++;
}
static std::string unix_(std::string s) { std::string o; for (char c : s) if (c != '\r') o += c; if (o.compare(0, 3, "\xEF\xBB\xBF") == 0) o.erase(0, 3); return o; }
static bool replaceOne(std::string& s, const std::string& a, const std::string& b) { size_t p = s.find(a); if (p == std::string::npos) return false; s.replace(p, a.size(), b); return true; }

// the balanced { ... } after `marker`, minding strings, characters and comments
static bool sliceBraces(const std::string& s, const std::string& marker, std::string& out) {
    size_t m = s.find(marker); if (m == std::string::npos) return false;
    size_t i = s.find('=', m); if (i == std::string::npos) return false;
    i = s.find('{', i); if (i == std::string::npos) return false;
    size_t a = i; int depth = 0;
    for (; i < s.size(); i++) {
        char c = s[i];
        if (c == '/' && s[i + 1] == '/') { i = s.find('\n', i); if (i == std::string::npos) return false; continue; }
        if (c == '/' && s[i + 1] == '*') { i = s.find("*/", i); if (i == std::string::npos) return false; i++; continue; }
        if (c == '"' || c == '\'') { char q = c; for (i++; i < s.size() && s[i] != q; i++) if (s[i] == '\\') i++; continue; }
        if (c == '{') depth++;
        if (c == '}' && --depth == 0) { out = s.substr(a, i - a + 1); return true; }
    }
    return false;
}

struct Table { const char* ns; const char* file; const char* marker; const char* decl; };
static const Table TABLES[] = {
    { "whisker",     "claudette/src/font_whisker.h",           "WHISKER[] =",        "struct G { int c; const char* s; }; static const G T[]" },
    { "rivet",       "flie/src/font_rivet.h",                  "RIVET[] =",          "struct G { int c; const char* s; }; static const G T[]" },
    { "cinder",      "zork/src/font_cinder.h",                 "CINDER[] =",         "struct G { int c; const char* s; }; static const G T[]" },
    { "plate",       "constructor/src/font_plate.h",           "PLATE[] =",          "struct G { int c; const char* s; }; static const G T[]" },
    { "facet",       "mineitall/src/font_facet.h",             "FACET[] =",          "struct G { int c; const char* s; }; static const G T[]" },
    { "redline",     "carland/src/font_redline.h",             "REDLINE[] =",        "struct G { int c; const char* s; }; static const G T[]" },
    { "hardhat",     "expland/src/font_hardhat.h",             "HARDHAT[] =",        "struct G { int c; const char* s; }; static const G T[]" },
    { "scorebug",    "sportsball/src/font.h",                  "SKEL[] =",           "struct G { int c; const char* s; }; static const G T[]" },
    { "butterknife", "cooking-hanma/src/font_butterknife.h",   "BUTTERKNIFE[] =",    "struct G { int c; const char* s; }; static const G T[]" },
    { "chamfer",     "operation-copulation/src/font_chamfer.h", "CHAMFER_GLYPHS[] =", "struct G { int c; const char* s; }; static const G T[]" },
    { "karamati",    "karamati/src/font.h",                    "FONT[] =",           "struct G { int c; const char* s; }; static const G T[]" },
    { "waterline",   "caustica/src/font.h",                    "GLYPHS[] =",         "struct G { int c; const char* s; }; static const G T[]" },
    { "shovelhead",  "satisfy/src/art.h",                      "GLYPHS[95] =",       "static const char* const T[95]" },
    { "drtony",      "dr-tony/src/gfx.h",                      "GLYPHS[] =",         "static const char* const T[]" },
    { "highwaist1",  "funt/src/font.h",                        "kGlyphs[] =",        "struct G { int c; const char* r[9]; }; static const G T[]" },
    { "highwaist2",  "pinny/src/font.h",                       "kGlyphs[] =",        "struct G { int c; const char* r[9]; }; static const G T[]" },
    { "dropzone",    "divers/src/font.h",                      "g_font[] =",         "struct G { int c; const char* r[9]; }; static const G T[]" },
    { "kerb",        "nooper/src/font.h",                      "KERB_DEFS[] =",      "struct G { int c; const char* r[9]; }; static const G T[]" },
    { "tubeway",     "ggmusic/src/font_tubeway.h",             "TUBEWAY[] =",        "struct G { int c; const char* r[9]; }; static const G T[]" },
    { "wanted",      "shmup/src/font_wanted.h",                "WANTED[] =",         "struct G { int c; const char* r[9]; }; static const G T[]" },
    { "offal",       "johnjohn/src/font_offal.h",              "OFFAL[] =",          "struct G { int c; unsigned char r[7]; }; static const G T[]" },
    { "pevil",       "pevil/src/font.h",                       "G[][8] =",           "struct G { int c; unsigned char r[7]; }; static const G T[]" },
    { "warr",        "warr/src/mesh.h",                        "FONT[] =",           "struct G { int c; unsigned char r[7]; }; static const G T[]" },
    { "potark",      "portark/src/font.h",                     "FONT5X7[64][7] =",   "static const unsigned char T[64][7]" },
    { "hud",         "murk/src/ui.h",                          "FONT[95][5] =",      "static const unsigned char T[95][5]" },
    { "ephemeris",   "plannet/src/font.h",                     "GLYPHS[] =",         "struct G { int c; float w; const char* s; }; static const G T[]" },
    { "vine",        "timmy/src/font.h",                       "GLYPHS[] =",         "struct G { int c; const char* s; }; static const G T[]" },
    { "baguette",    "shiny/src/font_baguette.h",              "BAGUETTE[] =",       "struct G { int c; float w; const char* s; }; static const G T[]" },
    { "slipstream",  "awalk/src/ui.h",                         "GLYPHS[] =",         "struct G { int c; int w; const char* s; }; static const G T[]" },
    { "vesper",      "twilight/src/glyphs.h",                  "VESPER[95] =",       "static const char* const T[95]" },
};

struct File { const char* to; const char* from; };
static const File FONTS[] = {
    { "determination.ttf", "mindfuck-sp/assets/determination.ttf" }, { "bmcorrode.ttf", "murk/assets/BMcorrode.ttf" }, { "minecraftia.ttf", "touch-grass/assets/minecraftia.ttf" },
    { "atwriter.ttf", "re/assets/atwriter.ttf" }, { "w95.otf", "ggpaint/assets/w95font.otf" }, { "w95bold.otf", "ggpaint/assets/w95font-bold.otf" },
    { "mssans.ttf", "ggdesk/assets/ms_sans_serif.ttf" }, { "mssansbold.ttf", "ggdesk/uploads/MS_Sans_Serif_Bold.ttf" }, { "earlygameboy.ttf", "zeggle/assets/Early_GameBoy.ttf" },
    { "8bithud.ttf", "ascii/uploads/8-bit-hud.ttf" }, { "publicpixel.ttf", "ascii/uploads/PublicPixel.ttf" }, { "depixelschmal.ttf", "ascii/assets/DePixelSchmal.ttf" }, { "alkhemikal.ttf", "ascii/assets/Alkhemikal.ttf" },
    { "parklane.ttf", "carland/fonts/parklane.ttf" }, { "bigdex.ttf", "crabfox/assets/bigdex.ttf" }, { "pearsoda.ttf", "crabfox/assets/pearsoda.ttf" }, { "baksosapi.otf", "crabfox/assets/baksosapi.otf" },
    { "aerobusdotty.ttf", "duel/assets/aerobusdotty.ttf" }, { "commando.ttf", "duel/assets/commando.ttf" }, { "megalomania.ttf", "duel/assets/megalomania.ttf" }, { "megalomaniahollow.ttf", "duel/assets/megalomania_hollow.ttf" },
    { "newdropera.ttf", "duel/assets/newdropera.ttf" }, { "vasca.ttf", "duel/assets/vasca.ttf" }, { "geometrica.otf", "duel/assets/geometrica.otf" }, { "glamorous.otf", "duel/assets/glamorous.otf" },
    { "gomaoctagon.ttf", "duel/uploads/gomarice_goma_octagon.ttf" }, { "pggene.ttf", "duel/uploads/pggene__.ttf" }, { "dalmation.otf", "duel/uploads/Dalmation-FREE.otf" },
    { "doublehomicide.ttf", "multiplayer64/uploads/DoubleHomicide.ttf" }, { "mania.ttf", "multiplayer64/uploads/mania.ttf" }, { "lcd.ttf", "multiplayer64/fonts/lcd_normal.ttf" }, { "lcdbold.ttf", "multiplayer64/fonts/lcd_bold.ttf" },
};

int main() {
    const std::string up = "../", out = "src/imported/"; std::string s;
    // ---- glyph tables drawn in other games' source code, one small header each
    std::string all = "// Made by tools/import.cpp: every hand-drawn letter table from the other projects.\n#pragma once\n";
    for (const Table& t : TABLES) {
        std::string dst = out + "font_" + t.ns + ".h"; all += std::string("#include \"font_") + t.ns + ".h\"\n";
        std::string body; if (!slurp(up + t.file, s)) { g_kept++; continue; }
        if (!sliceBraces(unix_(s), t.marker, body)) { printf("import: %s has changed shape, keeping the old copy\n", t.file); g_kept++; continue; }
        spill(dst, std::string("// from ") + t.file + "\n#pragma once\nnamespace imp_" + t.ns + " { " + t.decl + " = " + body + "; }\n");
    }
    spill(out + "tables.h", all);

    // ---- the genre font maker (fonts/): the drawing code as it is, but writing to memory
    for (const char* n : { "styles.h", "styles2.h", "skeletons.h", "alternates.h", "alternates2.h", "glyphs.h", "bitmaps.h", "geom.h" }) if (slurp(up + "fonts/src/" + n, s)) spill(out + "smith/" + n, unix_(s)); else g_kept++;
    if (slurp(up + "fonts/src/ttf.h", s)) {
        s = unix_(s); size_t a = s.find("FILE* fp = fopen(path.c_str()"), b = a == std::string::npos ? a : s.find("return fclose(fp)", a), e = b == std::string::npos ? b : s.find('\n', b);
        if (e == std::string::npos || !replaceOne(s, "writeTTF(const std::string& path,", "writeTTF(std::vector<uint8_t>& out,")) { printf("import: fonts/src/ttf.h has changed shape\n"); g_kept++; }
        else { a = s.find("FILE* fp = fopen(path.c_str()"); b = s.find("return fclose(fp)", a); e = s.find('\n', b); s.replace(a, e - a, "out.swap(f.b); return true;"); spill(out + "smith/ttf.h", s); }
    } else g_kept++;
    if (slurp(up + "fonts/src/main.cpp", s)) {
        s = unix_(s); size_t e = s.find("// ------------------------------------------------------------------ driver"), a = s.find("#include \"styles.h\"");
        if (e == std::string::npos || a == std::string::npos) { printf("import: fonts/src/main.cpp has changed shape\n"); g_kept++; }
        else { s = s.substr(a, e - a); replaceOne(s, "namespace fs = std::filesystem;\n", ""); spill(out + "smith/core.h", "// from fonts/src/main.cpp\n#pragma once\n" + s); }
    } else g_kept++;

    // ---- the console font maker (thesetthatcontainsallsets/)
    if (slurp(up + "thesetthatcontainsallsets/src/fonts_data.h", s)) spill(out + "sets_data.h", unix_(s)); else g_kept++;
    if (slurp(up + "thesetthatcontainsallsets/src/font.h", s)) {
        s = unix_(s); size_t a = s.find("// A point is <x><y>"), e = s.find("struct FontOut");
        if (a == std::string::npos || e == std::string::npos) { printf("import: the console font maker has changed shape\n"); g_kept++; }
        else spill(out + "sets_core.h", "// from thesetthatcontainsallsets/src/font.h\n#pragma once\n" + s.substr(a, e - a));
    } else g_kept++;

    // ---- shaders
    std::string fx; bool all4 = true; for (const char* n : { "fx.glsl", "fx2.glsl", "fx3.glsl", "fx4.glsl" }) if (slurp(up + "fonts/src/" + n, s)) fx += (fx.empty() ? "" : "\n") + unix_(s); else all4 = false;
    if (all4) spill(out + "fx_text.glsl", fx); else g_kept++;
    if (slurp(up + "ggpaint/shaders/fx.glsl", s)) spill(out + "fx_paint.glsl", unix_(s)); else g_kept++;

    // ---- picture effects, plain C++
    for (const char* n : { "img.h", "font.h", "effects.h", "effects_more.h", "effects_original.h" }) if (slurp(up + "funt/src/" + n, s)) spill(out + "funt/" + n, unix_(s)); else g_kept++;

    // ---- font files people added to other projects
    for (const File& f : FONTS) if (slurp(up + f.from, s)) spill(std::string("assets/fonts/") + f.to, s); else g_kept++;
    printf("import: %d files updated, %d kept as they were\n", g_changed, g_kept);
    return g_bad ? 1 : 0;
}
