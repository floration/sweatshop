// cutdata.h - what a cutscene is made of: when it plays, who is in it, and the clips on its timeline.
// Everything is a clip with a start and a length. What the scene looks like at any second follows from the clips alone (cuts.h), which is why the editor can wind it back and forth.
#pragma once
#include <string>
#include <vector>

enum { CW_START, CW_ZONE, CW_SPOT, CW_HAND, CW_N }; static const char* CW_NAME[CW_N + 1] = { "a new game starts", "you get into the zone", "you come near a spot", "never by itself", 0 };
enum { CL_PLACE, CL_LOOK, CL_MOVE, CL_TEXT, CL_APPEAR, CL_WALK, CL_FACE, CL_STANCE, CL_END, CL_SHAKE, CL_BLACK, CL_VISION, CL_BANG, CL_BOLT, CL_SOUND, CL_HATCH, CL_SCREEN, CL_N };
static const char* CL_NAME[CL_N] = { "place", "you look", "you move", "text", "appears", "walks", "faces", "stance", "is gone", "shaking", "black", "vision", "explosion", "lightning", "sound", "hatch", "screen" };
static const char* CL_WORD[CL_N] = { "place", "look", "move", "text", "appear", "walk", "face", "stance", "gone", "shake", "black", "vision", "explosion", "lightning", "sound", "hatch", "screen" };
enum { PLC_ZONE, PLC_FLIGHT, PLC_LANDED, PLC_N }; static const char* PLC_NAME[PLC_N + 1] = { "a spot in a zone", "the capsule, falling", "the capsule, landed", 0 };
enum { AT_SPOT, AT_YOU, AT_WHO, AT_WAY, AT_SCREEN, AT_EYE, AT_N }; static const char* AT_NAME[AT_N + 1] = { "a spot", "you", "a character", "a direction", "the nearest screen", "the capsule's eye", 0 };
enum { SAY_NOBODY, SAY_CRT, SAY_RADIO, SAY_VISION, SAY_YOU, SAY_WHO, SAY_N }; static const char* SAY_NAME[SAY_N + 1] = { "nobody", "\"it\", on the screens", "\"it\", over the radio", "\"it\", in a vision", "you", "a character", 0 };
enum { GO_VANISH, GO_FADE, GO_FALL, GO_TORN, GO_DRONE, GO_BOLT, GO_N }; static const char* GO_NAME[GO_N + 1] = { "just not there any more", "fades away", "drops dead", "is torn apart", "a drone kills them", "lightning kills them", 0 };
enum { PG_OFF_, PG_BIO, PG_DESCENT, PG_ZONE, PG_HEX, PG_IT, PG_NOISE, PG_STATUS, PG_N_ }; static const char* PAGE_NAME[PG_N_ + 1] = { "off", "biometrics", "the descent", "the zone", "code", "\"it\"", "no signal", "systems", 0 };
enum { SL_LEFT, SL_MID, SL_RIGHT, SL_ALL, SL_N }; static const char* SLOT_NAME[SL_N + 1] = { "the left one", "the big one", "the right one", "all of them", 0 };
enum { SN_BOOM, SN_IMPACT, SN_THUNDER, SN_ALARM, SN_HATCH, SN_RADIO, SN_GLITCH, SN_ROAR, SN_DRONE, SN_N }; static const char* SN_NAME[SN_N + 1] = { "explosion", "impact", "thunder", "alarm", "hatch", "radio static", "glitch", "roar", "drone", 0 };
static const char* BLACK_NAME[4] = { "starts black and clears", "turns black", "there and back", 0 }; static const char* ST_NAME[4] = { "stands", "crouches", "lies down", 0 };

struct ClipD { int kind = CL_TEXT; float t = 0, len = 3; int who = -1;   // who: which character it is about, or who says it
    int opt = 0, at = AT_SPOT, on = -1, zone = -1; float x = 0, z = 0, up = 0, yaw = 0, pitch = 0, much = 1; std::string text; };   // opt: one of the lists above, which one depends on the kind. at, on: what is looked at, and which character that is. zone: a place's zone. much: how hard it shakes, how close you lean in, how big the bang is
struct ActorD { std::string name; int type = 0; bool armed = false; };   // type: which kind of enemy they look like
struct CutD { std::string name, about; int when = CW_HAND, zone = 0; float x = 0, z = 0, rad = 6; bool again = false, skip = true, back = false; std::vector<ActorD> who; std::vector<ClipD> clips;   // x, z, rad: the spot that sets it off. again: every time, not only once. back: afterwards you're where you were before
    float len() const { float m = 0; for (auto& c : clips) m = tmax(m, c.t + c.len); return m; } };

static bool aboutWho(int kind) { return kind >= CL_APPEAR && kind <= CL_END; }   // these need a character
static bool hasSpot(const ClipD& c) { return c.kind == CL_PLACE ? c.opt != PLC_FLIGHT : c.kind == CL_MOVE || c.kind == CL_APPEAR || c.kind == CL_WALK || c.kind == CL_BANG || c.kind == CL_BOLT || ((c.kind == CL_LOOK || c.kind == CL_FACE) && c.at == AT_SPOT); }

static std::string cutsText(const std::vector<CutD>& v, std::string (*esc)(const std::string&)) {
    std::string o; char b[400]; auto f = [&](const char* k, auto... a) { snprintf(b, sizeof b, k, a...); o += b; };
    for (auto& c : v) { o += "\n[cutscene]\nname " + esc(c.name) + "\nabout " + esc(c.about) + "\n"; f("plays_when %d\nzone %d\nat %.1f %.1f\nnear %.1f\nagain %d\nskip %d\nback %d\n", c.when, c.zone + 1, c.x, c.z, c.rad, c.again, c.skip, c.back);
        for (auto& a : c.who) { o += "[character]\nname " + esc(a.name) + "\n"; f("looks_like %d\narmed %d\n", a.type + 1, a.armed); }
        for (auto& k : c.clips) { o += std::string("[clip]\nkind ") + CL_WORD[k.kind] + "\n"; f("time %.2f %.2f\n", k.t, k.len); if (k.who >= 0) f("character %d\n", k.who + 1); if (k.opt) f("option %d\n", k.opt); if (k.at || k.on >= 0) f("toward %d %d\n", k.at, k.on + 1); if (k.zone >= 0) f("zone %d\n", k.zone + 1); if (k.x != 0 || k.z != 0 || k.up != 0) f("at %.2f %.2f %.2f\n", k.x, k.z, k.up); if (k.yaw != 0 || k.pitch != 0) f("way %.1f %.1f\n", k.yaw * 57.29578f, k.pitch * 57.29578f); if (k.much != 1) f("much %.2f\n", k.much); if (!k.text.empty()) o += "text " + esc(k.text) + "\n"; } }
    return o; }
static void cutLine(CutD& c, const std::string& k, const char* v, const std::string& s) { int n = atoi(v); if (k == "name") c.name = s; if (k == "about") c.about = s; if (k == "plays_when") c.when = (int)clampf((float)n, 0, CW_N - 1); if (k == "zone") c.zone = n - 1; if (k == "at") sscanf(v, "%f %f", &c.x, &c.z); if (k == "near") c.rad = clampf((float)atof(v), 1, 60); if (k == "again") c.again = n != 0; if (k == "skip") c.skip = n != 0; if (k == "back") c.back = n != 0; }
static void actorLine(ActorD& a, const std::string& k, const char* v, const std::string& s) { if (k == "name") a.name = s; if (k == "looks_like") a.type = atoi(v) - 1; if (k == "armed") a.armed = atoi(v) != 0; }
static void clipLine(ClipD& c, const std::string& k, const char* v, const std::string& s) { int n = atoi(v); if (k == "kind") for (int i = 0; i < CL_N; i++) if (s == CL_WORD[i]) c.kind = i; if (k == "time") sscanf(v, "%f %f", &c.t, &c.len); if (k == "character") c.who = n - 1; if (k == "option") c.opt = n; if (k == "toward") { sscanf(v, "%d %d", &c.at, &c.on); c.on--; } if (k == "zone") c.zone = n - 1; if (k == "at") sscanf(v, "%f %f %f", &c.x, &c.z, &c.up); if (k == "way") { sscanf(v, "%f %f", &c.yaw, &c.pitch); c.yaw /= 57.29578f; c.pitch /= 57.29578f; } if (k == "much") c.much = (float)atof(v); if (k == "text") c.text = s; }
static int optsOf(int kind) { return kind == CL_PLACE ? PLC_N : kind == CL_TEXT ? SAY_N : kind == CL_STANCE || kind == CL_BLACK ? 3 : kind == CL_END ? GO_N : kind == CL_SOUND ? SN_N : kind == CL_SCREEN ? PG_N_ : 1; }
static void fixCut(CutD& c, int zones, int kinds) {   // nothing in it may point at something that isn't there
    auto num = [](float& v, float lo, float hi) { if (!(v >= lo)) v = lo; if (v > hi) v = hi; }; if (c.zone < 0 || c.zone >= zones) c.zone = 0; for (auto& a : c.who) if (a.type < 0 || a.type >= kinds) a.type = 0; const int nw = (int)c.who.size();
    for (size_t i = c.clips.size(); i-- > 0;) { ClipD& k = c.clips[i]; num(k.t, 0, 3600); num(k.len, .05f, 600); num(k.much, 0, k.kind == CL_MOVE ? 300.0f : 10.0f); num(k.x, -1e5f, 1e5f); num(k.z, -1e5f, 1e5f); num(k.up, -100, 300); num(k.yaw, -7, 7); num(k.pitch, -1.5f, 1.5f); if (k.opt < 0 || k.opt >= optsOf(k.kind)) k.opt = 0; if (k.at < 0 || k.at >= AT_N) k.at = AT_SPOT; if (k.zone >= zones) k.zone = -1; if (k.on >= nw) k.on = -1; if (k.at == AT_WHO && k.on < 0) { if (nw) k.on = 0; else k.at = AT_WAY; }
        if (k.kind == CL_SCREEN) { if (k.who < 0 || k.who >= SL_N) k.who = SL_ALL; } else if (k.who >= nw) k.who = -1; if (k.kind == CL_TEXT && k.opt == SAY_WHO && k.who < 0) k.opt = SAY_NOBODY; if (aboutWho(k.kind) && k.who < 0) c.clips.erase(c.clips.begin() + i); } }
static void dropActor(CutD& c, int who) { for (size_t i = c.clips.size(); i-- > 0;) { ClipD& k = c.clips[i]; if (k.kind == CL_SCREEN) continue; if (k.who == who && aboutWho(k.kind)) { c.clips.erase(c.clips.begin() + i); continue; } if (k.who == who) { k.who = -1; if (k.opt == SAY_WHO) k.opt = SAY_NOBODY; } else if (k.who > who) k.who--; if (k.on == who) { k.on = -1; if (k.at == AT_WHO) k.at = AT_WAY; } else if (k.on > who) k.on--; } c.who.erase(c.who.begin() + who); }

// The way into the game: shot out of orbit in a capsule, and "it" has a word with you. {zone}, {climate} and {hazards} are filled in when it's said, from the zone it lands in
static CutD introCut(int zone, float x, float z, float yaw) {
    CutD c; c.name = "the drop"; c.about = "Shot from orbit toward the first zone. \"It\" tells you what is waiting down there."; c.when = CW_START; c.zone = zone; c.x = x; c.z = z;
    auto add = [&](int kind, float t, float len) -> ClipD& { c.clips.push_back(ClipD()); ClipD& k = c.clips.back(); k.kind = kind; k.t = t; k.len = len; return k; };
    auto look = [&](float t, float len, int at, float yawD, float pitchD, float lean) { ClipD& k = add(CL_LOOK, t, len); k.at = at; k.yaw = yawD / 57.29578f; k.pitch = pitchD / 57.29578f; k.much = lean; };
    auto say = [&](float t, float len, const char* s, int by = SAY_CRT) { ClipD& k = add(CL_TEXT, t, len); k.opt = by; k.text = s; }; auto shake = [&](float t, float len, float m) { add(CL_SHAKE, t, len).much = m; };
    auto snd = [&](float t, int what, float m = 1) { ClipD& k = add(CL_SOUND, t, .5f); k.opt = what; k.much = m; }; auto scr = [&](float t, float len, int slot, int page) { ClipD& k = add(CL_SCREEN, t, len); k.who = slot; k.opt = page; };
    { ClipD& k = add(CL_PLACE, 0, 47); k.opt = PLC_FLIGHT; k.zone = zone; } { ClipD& k = add(CL_PLACE, 47, 14); k.opt = PLC_LANDED; k.zone = zone; k.x = x; k.z = z; k.yaw = yaw; }
    { ClipD& k = add(CL_BLACK, 0, 2.5f); k.opt = 0; k.much = 1; } shake(0, 9, .25f); shake(9, 14, .8f); shake(23, 15, 1.6f); shake(38, 9, 2.6f);
    look(0, 4, AT_WAY, 12, 3, 1); look(4, 5, AT_SCREEN, 0, 0, 1.15f); look(9, 3.4f, AT_EYE, 0, 0, 1); look(12.4f, 8.6f, AT_SCREEN, 0, 0, 1.3f); look(21, 3.5f, AT_WAY, 15, 3, 1.25f); look(24.5f, 8, AT_SCREEN, 0, 0, 1.3f); look(32.5f, 5, AT_WAY, 44, -12, 1.2f); look(37.5f, 5, AT_EYE, 0, 0, 1.3f); look(42.5f, 4.5f, AT_WAY, 12, 2, 1);
    say(3.5f, 4, "You are awake. Good."); say(8.5f, 4, "I have been reading you since they closed the hatch."); say(13, 3.8f, "You are falling toward {zone}."); say(17, 6.5f, "{climate}"); say(24.5f, 7.5f, "{hazards}"); say(32.8f, 4.4f, "Your heart is at one hundred and sixty. It will not help."); say(38, 4, "The ones before you screamed here."); say(42.6f, 3.6f, "Hold on to something.");
    scr(0, 13, SL_MID, PG_DESCENT); scr(13, 19.5f, SL_MID, PG_ZONE); scr(32.5f, 10, SL_MID, PG_DESCENT); scr(0, 47, SL_LEFT, PG_BIO); scr(0, 24, SL_RIGHT, PG_HEX); scr(24, 23, SL_RIGHT, PG_STATUS); scr(42.5f, 4.5f, SL_MID, PG_NOISE); snd(20, SN_ROAR); snd(38, SN_ALARM); snd(41, SN_ALARM); snd(44, SN_ALARM); snd(47, SN_IMPACT);
    { ClipD& k = add(CL_BLACK, 47, 3.4f); k.much = 1; k.opt = 0; } shake(47, 2.2f, 3); scr(47, 14, SL_ALL, PG_NOISE); look(47, 4.5f, AT_WAY, -20, -34, 1); look(51.5f, 9.5f, AT_WAY, 0, -3, 1); say(50.5f, 3, "Still alive. Noted."); add(CL_HATCH, 53.5f, 1.8f); { ClipD& k = add(CL_MOVE, 56.5f, 3.5f); k.at = AT_WAY; k.much = 4; } say(57, 4, "Walk. I will be watching.", SAY_RADIO);
    return c; }
