// Building a private copy with channel links in it, and the self-test (--selftest), which works offline.
#pragma once
#include "note.h"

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
  Image im; im.w = 200; im.h = 100; im.px.assign(20000, 0xFF203040); for (int y = 30; y < 60; y++) for (int x = 50; x < 90; x++) im.px[y * 200 + x] = 0xFFE0C020;
  Picker p; p.load(im); std::vector<uint8_t> m; int a; RECT r = p.grow(60, 40, p.best(60, 40), m, a); is("clicking picks the whole shape and only it", r.left == 50 && r.top == 30 && r.right == 90 && r.bottom == 60 && a == 1200);
  { auto b = asBitmap(im); Str png = encode(*b, false), jpg = encode(*b, true); auto d = decode(png); is("pictures save and load", d && d->GetWidth() == 200 && jpg.size() > 100 && (uint8_t)jpg[0] == 0xFF); }
  log += bad ? "SOME FAILED\n" : "ALL OK\n"; writeFile(homePath("selftest.txt"), log); return bad;
}
