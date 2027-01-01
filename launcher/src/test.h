// Building a private copy with channel links in it, and the self-test (--selftest), which works offline.
#pragma once
#include "note.h"
#include <typeinfo>

static int stampExe(const Str& links, const Str& out) {
  Str me, t; std::map<Str, Str> v; if (!readFile(exePath(), me) || !readFile(wide(links), t)) return 1;
  Settings::parse(t, v); Str keep; for (auto& k : v) if (isHook(k.second)) keep += k.first + "=" + k.second + "\n"; if (keep.empty()) return 2;
  me.resize(payload(me, 0)); uint32_t n = (uint32_t)keep.size(); me += keep; me.append((char*)&n, 4); me.append(MAGIC, 8);
  return writeFile(wide(out), me) ? 0 : 3;
}
static int selfTest() {
  Str log; int bad = 0; auto is = [&](const char* what, bool ok) { log += Str(ok ? "ok    " : "FAIL  ") + what + "\n"; bad += !ok; };
  is("git hash matches git's", gitSha("hello\n", 6) == "ce013625030ba8dba906f756967f9e9ca394464a");
  Json j; is("json reads escapes and nesting", parseJson("{\"a\":[1,{\"b\":\"x\\\"\\u00e9\\n\"}],\"c\":true}", j) && j["a"].a[1]["b"].s == "x\"\xC3\xA9\n" && j["c"].n == 1);
  is("json rejects a cut-off file", !parseJson("{\"tree\":[{\"path\":\"a", j)); is("json escaping survives a round trip", parseJson("\"" + jsonEsc("q \"\\ \n\x01 \xC3\xA9") + "\"", j) && j.s == "q \"\\ \n\x01 \xC3\xA9");
  is("paths can't leave the folder", !safePath("../x") && !safePath("a/../../x") && !safePath("C:/x") && !safePath("/x") && !safePath("a//b") && safePath("a/b c/d.png"));
  is("links are added to an exe and read back", [] { Str e = "MZprogram", h = "*=x\n", t; uint32_t n = 4; Str f = e + h; f.append((char*)&n, 4); f.append(MAGIC, 8); return payload(f, &t) == e.size() && t == h && payload(e, 0) == e.size(); }());
  is("only Discord links are accepted", isHook("https://discord.com/api/webhooks/1/a") && !isHook("https://example.com/api/webhooks/1/a") && !isHook("https://discord.com/api/webhooks/1/a b"));
  std::vector<RepoFile> f = {{"aa/aa_prebuilt.exe", "1", 10}, {"bb/index.html", "2", 5}, {"bb/art/x.png", "3", 5}, {"bb/tools/t.js", "4", 5}, {"cc/one_prebuilt.exe", "5", 1}, {"cc/two_prebuilt.exe", "6", 1}, {"launcher/launcher_prebuilt.exe", "7", 1}, {"dd/notes.md", "8", 1}};
  buildGames(f, "| [aa](aa/) | GRIM **AA**: a [thing](x) that `goes` |\n", "c");
  is("the list has each exe and web page once, and not the launcher", g_cat.games.size() == 4);
  bool aa = false, bb = false; for (auto& g : g_cat.games) { aa |= g->title == "GRIM AA" && g->about == "A thing that goes"; bb |= g->web && g->needs.size() == 2 && g->size == 10; }
  is("titles and descriptions come from the README", aa); is("web games bring their files but not their tools", bb);
  { std::map<Str, Str> was = g_set.v; Str h = "https://discord.com/api/webhooks/"; g_set.v = {{"chan.old", h + "1/a"}, {"hook.mine", h + "2/b"}}; bool ok = readDirectory("aa=" + h + "3/c\nname.aa=alpha\nbad=https://example.com/x\n") && hookFor("aa") == h + "3/c" && whereTo("aa") == "#alpha" && hookFor("old").empty() && hookFor("mine") == h + "2/b" && hookFor("bad").empty() && !readDirectory("nothing"); is("new channels are learned, gone ones dropped, your own links kept", ok && !hookFor("aa").empty()); g_set.v = was; g_set.save(); }
  Image im; im.w = 200; im.h = 100; im.px.assign(20000, 0xFF203040); for (int y = 30; y < 60; y++) for (int x = 50; x < 90; x++) im.px[y * 200 + x] = 0xFFE0C020;
  Picker p; p.load(im); std::vector<uint8_t> m; int a; RECT r = p.grow(60, 40, p.best(60, 40), m, a); is("clicking picks the whole shape and only it", r.left == 50 && r.top == 30 && r.right == 90 && r.bottom == 60 && a == 1200);
  { auto b = asBitmap(im); Str png = encode(*b, false), jpg = encode(*b, true); auto d = decode(png); is("pictures save and load", d && d->GetWidth() == 200 && jpg.size() > 100 && (uint8_t)jpg[0] == 0xFF); }
  { Types t; t.addSource("a.h", "enum Kind { K_A, K_B = 4, K_C };\nstatic const int N = 3; // three\nstruct vec3 { float x, y, z; };\nstruct Foe { struct Leg { short a; double b; }; Kind kind; bool up; vec3 pos; Leg legs[N * 2]; std::string name; Foe* next = nullptr; std::vector<int> bits; int hp() const { return 3; } char tag[5]; };\nstatic std::vector<Foe> g_foes;"); t.finish(); auto* f = t.find("Foe");
    is("structs are laid out as the compiler does it", f && f->size == 192 && f->f.size() == 8 && f->f[2].off == 8 && f->f[3].off == 24 && f->f[4].off == 120 && f->f[7].off == 184 && t.globals.size() == 1 && t.done["Kind"]->names[5] == "K_C");
    struct Leg { short a; double b; }; struct Foe { int kind; bool up; float pos[3]; Leg legs[6]; std::string name; Foe* next; std::vector<int> bits; char tag[5]; }; static std::vector<Foe> foes(5); for (int i = 0; i < 5; i++) { Foe& o = foes[i]; o = Foe(); o.kind = 4; o.pos[0] = 811.5f + i * 40; o.pos[1] = 3; o.pos[2] = -97.25f; o.name = "gnasher " + std::to_string(i); o.bits = {i, 7}; }
    t.gnu = Str(typeid(int).name()) == "i"; Memory m; m.gnu = t.gnu; std::vector<Pt> pt = {{{891.4, 3.1, -97.2}, 1, "the shape", false}}; if (sizeof(Foe) == 192 && m.open(GetCurrentProcessId())) { auto r = findObjects(m, t, pt, {}); bool ok = false; Str b; if (!r.empty()) { b = describeObject(m, t, r[0], 0); ok = r[0].at == (uint64_t)&foes[2] && r[0].index == 2 && r[0].count == 5 && b.find("kind = K_B (4)") != Str::npos && b.find("name = \"gnasher 2\"") != Str::npos && b.find("g_foes") != Str::npos; } is("an object is found in memory by where it stands, and named", ok); if (!ok) log += b + "\n"; } }
  { Ideas d = parseIdeas("# memo\n\n- **#0 Example** (x) [open]\n\n## aa\n- **#2 Big** thing** (goochie, 2026, out of \"b\" (#1)) [liked]\r\n  \"make it **big**\"\n  - Add-on: bigger\n    - A. nested\n\n- **#3 Bare**\nstray line\n  not part of it\n## bb (Title)\n- **#4 Other** (x) [open]\n");
    auto& a = d["aa"]; is("the memo list is read by project", d.size() == 2 && a.size() == 2 && a[0].n == 2 && a[0].name == "Big" && a[0].state == "liked" && a[0].lines.size() == 3 && a[0].lines[0].text == "\"make it big\"" && a[0].lines[1].dot && a[0].lines[2].depth == 1 && a[1].name == "Bare" && a[1].lines.empty() && d["bb"][0].who == "x");
    is("an idea that got listed is recognized", ideaListed("Make it BIG!", flat("x \"make it big\" y")) && !ideaListed("make it small", flat("make it big")) && !ideaListed(" ", "x")); }
  { Str about = aboutNote("aa", MEMO, "T", "now", false); std::map<Str, Str> v; Settings::parse(about, v); is("an idea remembers its project and that it goes to the memo channel", v["folder"] == "aa" && v["to"] == "memo" && v["sent"] == "0"); }
  is("the update button says what it found", checkAnswer(true, "", 0, 0, false) == "Everything is up to date" && checkAnswer(true, "", 2, 2, false) == "Updating 2 games" && checkAnswer(true, "", 0, 1, false) == "1 game has an update" && checkAnswer(false, "no internet", 0, 0, false) == "Couldn't check: no internet");
  is("the probe is packed in", probeDll().size() > 50000);
  log += bad ? "SOME FAILED\n" : "ALL OK\n"; writeFile(homePath("selftest.txt"), log); return bad;
}
