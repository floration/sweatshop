// Your changes. Every item has a default recipe in themes.h / fonts_data.h / audio_data.h; edits.txt holds only what differs.
// The editor writes edits.txt and the generator reads it, so a rebuild keeps everything. All input is checked here, once.
#pragma once
#include "tiles.h"
#include "font.h"
#include "audio.h"
#include "palettes.h"
#include <memory>

enum { K_TILE, K_FONT, K_PAL, K_SFX, K_INST, K_SONG, K_LEVEL, NK };          // everything before K_SONG comes in sixteens, K_SFX to K_SONG make noise
static const char* K_ID[NK] = { "tile", "font", "palette", "sfx", "inst", "song", "level" };
struct Paint { std::map<int, u32> px; int id = 0; };          // pixels laid over a generated sheet
typedef std::shared_ptr<Paint> PaintP;
static std::atomic<int> g_paintId{ 1 };
struct ItemState {
    string rec; PaintP paint; std::map<int, string> gl;
    bool operator==(const ItemState& o) const { return rec == o.rec && gl == o.gl && (paint == o.paint || (paint && o.paint && paint->px == o.paint->px) || (!paint && o.paint->px.empty()) || (!o.paint && paint->px.empty())); }
    bool operator!=(const ItemState& o) const { return !(*this == o); }
};
typedef ItemState Store[NK][NCON][16];
static Store DEF, IT;
static int slots(int k, int c) { return k < K_SONG ? 16 : k == K_SONG ? 1 : is2D(c) ? 1 : 0; }

static const vector<string> MATS = { "brick","block","tile","panel","plank","girder","corrugated","pipe","tech","grid","hex","dirt","rock","cobble","crystal","ice","sand","scale","leaf","cloud","candy","bone","concrete","damask","flesh" };
static const vector<string> CAPS = { "none","grass","snow","moss","slime","ember","frosting","sand","rim","tile" };
static const vector<string> DECORS = { "roundtree","pine","palm","deadtree","mushroom","crystal","pillar","lamp","cactus","machine","tomb","statue" };
static const vector<string> FXPIX = { "","shadow","gloss","outline","inline","double","scan","stencil","chip","notch","spike","check","dots" };
static const vector<string> FXVEC = { "","gloss","outline","inline","double","bubble","extrude","split","cut","scan","stencil","shift","glitch","wobble","rough","brush","drip","chisel","taper","heavy","stitch","dots","spur" };
static const vector<string> PENS = { "round","square","cham","diam","nib" };
static const vector<string> TYPES = { "pu","sa","si","tr","wt","nz","nl","ns","fm","pk","pn","bl","vx" };
static bool hasS(const vector<string>& v, const string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
static string joinS(const vector<string>& v, char c) { string r; for (size_t i = 0; i < v.size(); i++) { if (i) r += c; r += v[i]; } return r; }
static string numS(float v) { if (!(v == v) || fabsf(v) > 1e9f) v = 0; char b[32]; snprintf(b, 32, "%.5g", v); if (strchr(b, 'e')) snprintf(b, 32, "%.0f", v); return b; }
static string cleanName(const string& s, int maxn = 30) { string r; for (char c : s) if (c >= 32 && c < 127 && !strchr("|\"\\<>", c)) r += c; while (r.size() && r[0] == ' ') r.erase(0, 1); if ((int)r.size() > maxn) r.resize(maxn); while (r.size() && r.back() == ' ') r.pop_back(); return slug(r).empty() ? "Untitled" : r; }

static string cleanTile(const string& rec, int c) {
    auto f = split(rec, '|'); auto d = split(THEMES[c][0], '|'); f.resize(6); f[0] = cleanName(f[0]); if (!hasS(MATS, f[1])) f[1] = d[1]; if (!hasS(MATS, f[2])) f[2] = d[2];
    if (is2D(c)) { if (!hasS(CAPS, f[3])) f[3] = "grass"; auto p = split(f[4], ','); p.resize(3); for (int i = 0; i < 3; i++) if (!hasS(DECORS, p[i])) p[i] = DECORS[i * 3]; f[4] = joinS(p, ','); } else f[3] = f[4] = "x";
    auto h = words(f[5]); h.resize(6); for (auto& s : h) { char b[8]; snprintf(b, 8, "%06x", (u32)strtoul(s.c_str(), 0, 16) & 0xffffff); s = b; } f[5] = joinS(h, ' '); return joinS(f, '|');
}
struct Range { const char* k; float lo, hi; };
static const Range FR_PIX[] = { { "w",2,16 },{ "h",4,18 },{ "x",3,14 },{ "d",0,5 },{ "s",1,5 },{ "t",1,5 },{ "r",0,4 },{ "sl",0,3 },{ "sf",0,2 },{ "mono",0,20 },{ "k",0,3 } };
static const Range FR_VEC[] = { { "w",.35f,1.4f },{ "x",.5f,.95f },{ "wx",12,130 },{ "wy",12,110 },{ "r",0,.5f },{ "sl",0,.5f },{ "sf",0,.2f },{ "k",0,3 } };
static string cleanFont(const string& rec, int c) {
    auto f = split(rec, '|'); f.resize(2); bool pix = is2D(c); string out = cleanName(f[0]) + "|"; bool first = true;
    for (auto& w : words(f[1])) {
        size_t e = w.find('='); if (e == string::npos) continue; string k = w.substr(0, e), v = w.substr(e + 1); bool ok = false;
        if (k == "c1" || k == "c2" || k == "co") { char b[8]; u32 h = (u32)strtoul(v.c_str(), 0, 16) & 0xffffff; if (mono4(c)) snprintf(b, 8, "%u", h & 3); else snprintf(b, 8, "%06x", h); v = b; ok = true; }
        else if (k == "alt") { string q; for (char ch : v) if (strchr("pfuszi", ch) && q.find(ch) == string::npos) q += ch; v = q; ok = q.size() > 0; }
        else if (k == "fx") ok = v.size() && hasS(pix ? FXPIX : FXVEC, v); else if (k == "pen") ok = !pix && hasS(PENS, v);
        else for (auto& r : pix ? vector<Range>(FR_PIX, std::end(FR_PIX)) : vector<Range>(FR_VEC, std::end(FR_VEC))) if (k == r.k) { ok = true; float n = (float)atof(v.c_str()); if (!(n >= r.lo && n <= r.hi)) v = numS(n > r.hi ? r.hi : r.lo); }
        if (ok) { if (!first) out += ' '; out += k + "=" + v; first = false; }
    }
    return out;
}

// ---- sound recipes as editable layers
struct LayerE { string type = "si"; float t0 = 0, dur = .3f, f0 = 440, f1 = 440, amp = .7f; vector<std::pair<string, string>> kv;
    string get(const string& k, const string& d = "") const { for (auto& p : kv) if (p.first == k) return p.second; return d; }
    float num(const string& k, float d) const { string s = get(k); return s.empty() ? d : (float)atof(s.c_str()); }
    void set(const string& k, const string& v) { for (size_t i = 0; i < kv.size(); i++) if (kv[i].first == k) { if (v.empty()) kv.erase(kv.begin() + i); else kv[i].second = v; return; } if (v.size()) kv.push_back({ k,v }); } };
static const Range LR[] = { { "a",0,2 },{ "c",0,4 },{ "d",0,3 },{ "s",0,1 },{ "g",.005f,4 },{ "v",0,12 },{ "vr",0,100 },{ "tm",0,1 },{ "tr",0,120 },{ "lp",0,16000 },{ "lp2",0,16000 },{ "lt",.005f,3 },{ "q",.2f,12 },{ "dr",0,16 },{ "ar",.5f,60 },{ "u",1,8 },{ "dt",0,100 },
    { "p",3,97 },{ "r",.1f,16 },{ "i",0,10 },{ "id",0,2 },{ "fb",0,1 },{ "n",0,3 },{ "w",0,4 },{ "b",0,1 },{ "dm",.03f,3 },{ "rv",0,1 } };
static vector<string> typesFor(int c) { if (c == PCC) return { "pu","nl" }; if (c == PCE) return { "fm","nl","ns" }; if (c == A26 || c == SMS) return { "pu","nl","ns" }; if (c == VB) return { "wt","nl","ns" }; return c == NES ? vector<string>{ "pu","tr","nl","ns" } : c == GB ? vector<string>{ "pu","wt","nl","ns" } : TYPES; }
static vector<LayerE> layersOf(const string& body, bool inst) {
    vector<LayerE> r; for (auto& part : split(body, ';')) {
        auto w = words(part); size_t need = inst ? 3 : 5; if (w.size() < need || !hasS(TYPES, w[0]) || r.size() >= 8) continue; LayerE l; l.type = w[0];
        auto fr = [&](const string& q, float lo, float hi) { size_t g = q.find('>'); float a = (float)atof(q.c_str()), b = g == string::npos ? a : (float)atof(q.c_str() + g + 1); l.f0 = clampf(a == a ? a : lo, lo, hi); l.f1 = clampf(b == b ? b : lo, lo, hi); };
        if (inst) { fr(w[1], .125f, 16); l.f1 = l.f0; l.amp = (float)atof(w[2].c_str()); } else { l.t0 = clampf((float)atof(w[1].c_str()), 0, 3); l.dur = clampf((float)atof(w[2].c_str()), .01f, 3); fr(w[3], 10, 20000); l.amp = (float)atof(w[4].c_str()); }
        l.amp = clampf(l.amp == l.amp ? l.amp : .5f, 0, 1);
        for (size_t i = need; i < w.size(); i++) { size_t e = w[i].find('='); if (e == string::npos) continue; string k = w[i].substr(0, e), v = w[i].substr(e + 1);
            if (k == "arp") { vector<string> st; for (auto& q : split(v, ',')) if (q.size() && st.size() < 24) st.push_back(numS(clampf((float)atof(q.c_str()), -36, 36))); if (st.size()) l.set(k, joinS(st, ',')); continue; }
            for (auto& g : LR) if (k == g.k) { float n = (float)atof(v.c_str()); l.set(k, n >= g.lo && n <= g.hi ? v : numS(n > g.hi ? g.hi : g.lo)); } }
        r.push_back(l); }
    return r;
}
static string layersText(const vector<LayerE>& v, bool inst) {
    string r; for (auto& l : v) { if (r.size()) r += ';'; r += l.type + " "; if (inst) r += numS(l.f0) + " " + numS(l.amp); else r += numS(l.t0) + " " + numS(l.dur) + " " + numS(l.f0) + ">" + numS(l.f1) + " " + numS(l.amp); for (auto& p : l.kv) r += " " + p.first + "=" + p.second; } return r;
}
static string cleanSound(const string& rec, int c, bool inst) {
    size_t b = rec.find('|'); string n = cleanName(rec.substr(0, b)); auto l = layersOf(b == string::npos ? "" : rec.substr(b + 1), inst); auto ty = typesFor(c); for (auto& x : l) if (!hasS(ty, x.type)) x.type = x.type == "nz" ? "nl" : ty[0]; if (c == A26 || c == SMS || c == PCC) for (auto& x : l) if (x.get("p").size()) x.set("p", "50");      // square waves only
    if (l.empty()) { LayerE d; d.type = ty[0]; if (inst) d.f0 = d.f1 = 1; l.push_back(d); } return n + "|" + layersText(l, inst);
}
static bool noteOk(const string& s) { if (s == "." || s == "-") return true; if (s.size() < 2 || s.size() > 3 || s[0] < 'a' || s[0] > 'g') return false; if (s.size() == 3 && s[1] != '#' && s[1] != 'b') return false; return s.back() >= '2' && s.back() <= '7'; }
static string cleanSong(const string& rec, int c) {
    auto f = split(rec, '|'), d = split(SONGS[c], '|'); if (f.size() != 7) return SONGS[c]; f[0] = numS(roundf(clampf((float)atof(f[0].c_str()), 40, 220)));
    auto ch = words(f[1]), dc = words(d[1]); ch.resize(4); for (int i = 0; i < 4; i++) { const string& s = ch[i]; size_t p = 1; bool ok = s.size() && s[0] >= 'A' && s[0] <= 'G'; if (ok && p < s.size() && (s[p] == '#' || s[p] == 'b')) p++; if (ok && p < s.size() && s[p] == 'm') p++; if (!ok || p != s.size()) ch[i] = dc[i]; } f[1] = joinS(ch, ' ');
    auto m = words(f[2]); m.resize(32, "-"); for (auto& s : m) if (!noteOk(s)) s = "-"; f[2] = joinS(m, ' ');
    for (int i = 3; i < 7; i++) { f[i].resize(16, '.'); for (char& q : f[i]) if (i == 3 ? !strchr("ro5", q) || !q : q != 'x') q = '.'; } return joinS(f, '|');
}
static const char* LV_OK = ".ABwW[-]P/HoGgtcbskpqnfSVRNLEX?123DTUF~=^";
static string cleanLevel(string s) { s.resize(360, '.'); for (char& c : s) if (!c || !strchr(LV_OK, c)) c = '.'; return s; }
static bool pathOk(const string& s) { int pts = 0; auto w = words(s); if (w.empty() || w.size() > 60) return false; for (auto& t : w) { if (t == "/") { if (!pts) return false; pts = 0; continue; } if (t.size() < 2 || t.size() > 3 || t[0] < '0' || t[0] > '8' || !strchr("012345678abcdefghiyz", t[1]) || (t.size() == 3 && t[2] != '~')) return false; pts++; } return pts > 0; }
static bool glyphOk(const string& s, int c) { if (is2D(c)) { Bits b; return bitsParse(s, b); } size_t b = s.find('|'); if (b == string::npos) return false; float w = (float)atof(s.c_str()); return w >= 0 && w <= 1.8f && pathOk(s.substr(b + 1)); }
static string cleanPal(const string& rec, int c) { auto p = palColors(rec); if (rec.find('|') == string::npos) p.clear(); if ((int)p.size() > palMax(c)) p.resize(palMax(c)); while ((int)p.size() < (mono4(c) ? 4 : 2)) p.push_back(0); for (u32& q : p) q = palSnap(c, q); return palText(cleanName(rec.substr(0, rec.find('|'))), p); }
static string cleanRec(int k, int c, int i, const string& r) { switch (k) { case K_PAL: return cleanPal(r, c); case K_TILE: return cleanTile(r, c); case K_FONT: return cleanFont(r, c); case K_SFX: return cleanSound(r, c, false); case K_INST: return cleanSound(r, c, !isDrum(i)); case K_SONG: return cleanSong(r, c); default: return cleanLevel(r); } }

static int sheetPixels(int c) { if (is2D(c)) return 256 * 192; int R = texStyle(c).size; return R * 8 * R * 4; }
static void initStore() { for (int c = 0; c < NCON; c++) { for (int i = 0; i < 16; i++) { DEF[K_TILE][c][i].rec = THEMES[c][i]; DEF[K_FONT][c][i].rec = FONTS[c][i]; DEF[K_PAL][c][i].rec = palDefault(c, i); DEF[K_SFX][c][i].rec = SFX[c][i]; DEF[K_INST][c][i].rec = INSTR[c][i]; } DEF[K_SONG][c][0].rec = SONGS[c]; DEF[K_LEVEL][c][0].rec = defaultLevel(); for (int k = 0; k < NK; k++) for (int i = 0; i < slots(k, c); i++) DEF[k][c][i].rec = cleanRec(k, c, i, DEF[k][c][i].rec); } for (int k = 0; k < NK; k++) for (int c = 0; c < NCON; c++) for (int i = 0; i < 16; i++) IT[k][c][i] = DEF[k][c][i]; }
static string editsText(const Store& s) {
    string o = "# Changes made in the editor, on top of the built-in recipes. One line per change: kind console number what value\n";
    for (int k = 0; k < NK; k++) for (int c = 0; c < NCON; c++) for (int i = 0; i < slots(k, c); i++) {
        const ItemState& a = s[k][c][i]; string h = string(K_ID[k]) + " " + CON_DIR[c] + " " + std::to_string(i + 1) + " "; if (a.rec != DEF[k][c][i].rec) o += h + "rec " + a.rec + "\n";
        for (auto& g : a.gl) o += h + "glyph " + std::to_string(g.first) + " " + g.second + "\n";
        if (a.paint && a.paint->px.size()) { string ln; char b[40]; auto it = a.paint->px.begin(); while (it != a.paint->px.end()) { int st = it->first, n = 0; u32 col = it->second; while (it != a.paint->px.end() && it->first == st + n && it->second == col) { ++it; n++; } snprintf(b, 40, " %d %d %08x", st, n, col); ln += b; if (ln.size() > 4000) { o += h + "paint" + ln + "\n"; ln.clear(); } } if (ln.size()) o += h + "paint" + ln + "\n"; } }
    return o;
}
static int parseEdits(const string& txt, Store& s) {                       // returns how many lines were understood
    int n = 0; for (auto ln : split(txt, '\n')) {
        while (ln.size() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back(); if (ln.empty() || ln[0] == '#') continue; size_t p[4], q = 0; bool ok = true; for (int j = 0; j < 4 && ok; j++) { p[j] = ln.find(' ', q); if (p[j] == string::npos) { ok = false; break; } q = p[j] + 1; } if (!ok) continue;
        string ks = ln.substr(0, p[0]), cs = ln.substr(p[0] + 1, p[1] - p[0] - 1), is = ln.substr(p[1] + 1, p[2] - p[1] - 1), w = ln.substr(p[2] + 1, p[3] - p[2] - 1), v = ln.substr(p[3] + 1);
        int k = -1, c = -1, i = atoi(is.c_str()) - 1; for (int j = 0; j < NK; j++) if (ks == K_ID[j]) k = j; for (int j = 0; j < NCON; j++) if (cs == CON_DIR[j]) c = j; if (k < 0 || c < 0 || i < 0 || i >= slots(k, c)) continue; ItemState& a = s[k][c][i];
        if (w == "rec") { a.rec = cleanRec(k, c, i, v); n++; }
        else if (w == "glyph" && k == K_FONT) { size_t e = v.find(' '); int ch = atoi(v.c_str()); if (e != string::npos && ch > 32 && ch < 127 && glyphOk(v.substr(e + 1), c)) { a.gl[ch] = v.substr(e + 1); n++; } }
        else if (w == "paint" && k == K_TILE) { auto t = words(v); int lim = sheetPixels(c); if (!a.paint) { a.paint = std::make_shared<Paint>(); a.paint->id = g_paintId++; } for (size_t j = 0; j + 2 < t.size(); j += 3) { int st = atoi(t[j].c_str()), m = atoi(t[j + 1].c_str()); u32 col = (u32)strtoul(t[j + 2].c_str(), 0, 16); if (st < 0 || m < 1 || st >= lim || m > lim - st) continue; for (int z = 0; z < m; z++) a.paint->px[st + z] = col; } n++; }
    } return n;
}
static void applyPaint(Img& im, const PaintP& p) { if (p) for (auto& q : p->px) if (q.first >= 0 && q.first < (int)im.p.size()) im.p[q.first] = q.second; }
static bool isEdited(int k, int c, int i) { return IT[k][c][i] != DEF[k][c][i]; }
// Point the generator's tables at the edited recipes
static int applyEditsFile(const string& path) {
    initStore(); auto d = readFile(path); int n = d.empty() ? 0 : parseEdits(string(d.begin(), d.end()), IT);
    for (int c = 0; c < NCON; c++) { for (int i = 0; i < 16; i++) { THEMES[c][i] = _strdup(IT[K_TILE][c][i].rec.c_str()); FONTS[c][i] = _strdup(IT[K_FONT][c][i].rec.c_str()); G_GLYPH[c][i] = IT[K_FONT][c][i].gl; SFX[c][i] = _strdup(IT[K_SFX][c][i].rec.c_str()); INSTR[c][i] = _strdup(IT[K_INST][c][i].rec.c_str()); } SONGS[c] = _strdup(IT[K_SONG][c][0].rec.c_str()); }
    return n;
}

// ---- writing one item's files, exactly as the full build does
static string itemName(const ItemState& s) { return s.rec.substr(0, s.rec.find('|')); }
static string itemFile(const ItemState& s, int i) { return num2(i + 1) + "_" + slug(itemName(s)); }
static Img halfImg(const Img& a) { Img b(a.w / 2, a.h / 2); for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) { C3 c{ 0,0,0 }; for (int k = 0; k < 4; k++) c = c + unpack(a.get(x * 2 + (k & 1), y * 2 + k / 2)); b.at(x, y) = pack(c * .25f); } return b; }
static Img emitTile(const string& root, int c, int i, const ItemState& st, const string& level) {      // returns the example scene
    Theme th = parseTheme(st.rec, c, i); string d = root + CON_DIR[c] + "/tilesets/", b = itemFile(st, i); Img sc;
    if (is2D(c)) { Img s = tileset2D(th); applyPaint(s, st.paint); savePNG(d + b + ".png", s); sc = scene2D(th, s, level); }
    else { TexSet s = tileset3D(th); applyPaint(s.albedo, st.paint); savePNG(d + b + ".png", s.albedo); if (hasMaps(c)) { savePNG(d + b + "_normal.png", s.normal); savePNG(d + b + map2(c) + ".png", s.gloss); } sc = scene3D(th, s); if (sc.w > 400) sc = halfImg(sc); }
    savePNG(d + "scenes/" + b + ".png", sc); return sc;
}
static void emitFont(const string& root, int c, int i, const ItemState& st) { FontSpec f = parseFont(st.rec, c, i); f.gl = st.gl; writeFont(f, root + CON_DIR[c] + "/fonts/" + itemFile(st, i)); }
static void emitPal(const string& root, int c, int i, const ItemState& st) { auto p = palColors(st.rec); string b = root + CON_DIR[c] + "/palettes/" + itemFile(st, i), g = palGpl(itemName(st), p), h = palHex(p); writeFile(b + ".gpl", g.data(), g.size()); writeFile(b + ".hex", h.data(), h.size()); savePNG(b + ".png", palImage(p)); }
static void emitSfx(const string& root, int c, int i, const ItemState& st) { Snd r, l = renderShot(c, split(st.rec, '|')[1], i + 1, conStereo(c) ? &r : 0); saveWav(root + CON_DIR[c] + "/sfx/" + itemFile(st, i) + ".wav", l, conStereo(c) ? &r : 0, conRate(c)); }
static Snd instWav(const Sample& s, int c) { Snd w = s.x; trimEnd(w, 0); if (s.loop) { size_t f = (size_t)(conRate(c) * .12f); for (size_t k = 0; k < f && k < w.size(); k++) w[w.size() - 1 - k] *= (float)k / f; } return w; }
static void emitInstruments(const string& root, int c, const ItemState* st, const ItemState& song) {  // all 16, the SoundFont and the demo
    vector<vector<Sample>> bank(16); pfor(16, [&](int i) { if (isDrum(i)) bank[i].push_back(renderNoteR(c, i, st[i].rec, 60, true)); else for (int m : { 45, 60, 75 }) bank[i].push_back(renderNoteR(c, i, st[i].rec, m, true)); saveWav(root + CON_DIR[c] + "/instruments/" + itemFile(st[i], i) + ".wav", instWav(bank[i][isDrum(i) ? 0 : 1], c), 0, conRate(c)); });
    saveSF2(root + CON_DIR[c] + "/instruments/" + CON_DIR[c] + ".sf2", c, bank); vector<string> r; for (int i = 0; i < 16; i++) r.push_back(st[i].rec); Snd L, R; songPCM(c, song.rec, r, L, R); saveWav(root + CON_DIR[c] + "/demo.wav", L, songStereo(c) ? &R : 0, conRate(c));
}
static string jsS(const string& s) { string r = "\""; for (char c : s) { if (c == '"' || c == '\\') r += '\\'; r += c; } return r + "\""; }
static string manifestText(const Store& s) {
    string m = "const SETS=[\n"; for (int c = 0; c < NCON; c++) {
        m += string("{dir:") + jsS(CON_DIR[c]) + ",name:" + jsS(CON_NAME[c]) + ",flat:" + (is2D(c) ? "1" : "0") + ",maps:" + (hasMaps(c) ? jsS(map2(c)) : string("0")) + ",tile:" + std::to_string(is2D(c) ? 16 : texStyle(c).size) + ",rate:" + std::to_string(conRate(c));
        m += ",\n colors:["; for (int i = 0; i < 16; i++) { const string& r = s[K_PAL][c][i].rec; m += jsS(r.substr(r.find('|') + 1)) + ","; } m += "]"; static const char* nm[5] = { "tiles","fonts","pals","sfx","inst" }; for (int k = 0; k < K_SONG; k++) { m += string(",\n ") + nm[k] + ":["; for (int i = 0; i < 16; i++) m += "[" + jsS(itemName(s[k][c][i])) + "," + jsS(itemFile(s[k][c][i], i)) + "],"; m += "]"; }
        m += ",\n px:["; for (int i = 0; i < 16; i++) m += std::to_string(fontPx(parseFont(s[K_FONT][c][i].rec, c, i))) + ","; m += "]},\n"; }
    m += "];\nconst TEX=["; for (auto t : TEX_NAMES) m += jsS(t) + ","; return m + "];\n";
}
