// What's in the repository, what's on this PC, and the workers that bring the second in line with the first.
#pragma once
#include "base.h"

static const char* REPO = "floration/sweatshop";
static const char* SELF_PATH = "launcher/launcher_prebuilt.exe";
enum { WM_APP_REFRESH = WM_APP + 1, WM_APP_READY, WM_APP_RESTART, WM_APP_TOAST, WM_APP_LOOK };
static HWND g_main;
static void refresh() { if (g_main) PostMessageW(g_main, WM_APP_REFRESH, 0, 0); }
static void toast(const Str& s) { if (g_main) PostMessageW(g_main, WM_APP_TOAST, 0, (LPARAM) new Str(s)); }

struct RepoFile { Str path, sha; size_t size = 0; };
struct Game {
  Str id;                 // path of the exe or index.html in the repo, also the key everywhere
  Str folder, title, about;
  bool web = false;       // opens in the browser
  Str sha, have;          // online and local hash of the main file ("" = not installed)
  size_t size = 0;        // everything it needs, in bytes
  std::vector<RepoFile> needs;
  int job = 0;            // 0 idle, 1 waiting, 2 downloading
  float progress = 0; bool playAfter = false;
  Str error;
  bool installed() const { return !have.empty(); }
  bool stale() const { return installed() && !sha.empty() && have != sha; }
};
struct Change { Str text, when; };
struct IdeaLine { int depth = 0; bool dot = false; Str text; };
struct Idea { int n = 0; Str name, who, state; std::vector<IdeaLine> lines; };
typedef std::map<Str, std::vector<Idea>> Ideas;      // by folder
static const char* IDEAS_PATH = "memo/IDEAS.md";     // the list the memo channel keeps

struct Catalog {
  std::mutex m;
  std::vector<RepoFile> files; Str commit;
  std::vector<std::shared_ptr<Game>> games;
  std::map<Str, std::vector<Change>> changes;    // by folder; an empty list while it loads
  std::deque<std::function<void()>> work; std::condition_variable_any cv;
  bool checking = false, byHand = false; Str status = "Looking for games"; ULONGLONG lastCheck = 0; bool online = false;
  std::set<Str> asked;
  Ideas ideas; Str ideasSha, ideasFlat;
} g_cat;
typedef std::lock_guard<std::mutex> Lock;

static Str rawUrl(const Str& commit, const Str& path) { return Str("https://raw.githubusercontent.com/") + REPO + "/" + (commit.empty() ? "main" : commit) + "/" + urlPath(path); }
static WStr gameFile(const Str& repoPath) { return homePath("games/" + repoPath); }

static void push(std::function<void()> f) { { Lock l(g_cat.m); g_cat.work.push_back(f); } g_cat.cv.notify_one(); }
static void workerLoop() {
  for (;;) {
    std::function<void()> f;
    { std::unique_lock<std::mutex> l(g_cat.m); g_cat.cv.wait(l, [] { return !g_cat.work.empty(); }); f = g_cat.work.front(); g_cat.work.pop_front(); }
    f();
  }
}

// Paths come from the network and end up on disk, so anything that could climb out of the folder is dropped.
static bool safePath(const Str& p) {
  if (p.empty() || p[0] == '/' || p.find_first_of(":\\<>|?*\"") != Str::npos) return false;
  size_t i = 0;
  while (i <= p.size()) {
    size_t e = p.find('/', i); if (e == Str::npos) e = p.size();
    Str part = p.substr(i, e - i); if (part.empty() || part.back() == '.' || part.back() == ' ') return false;
    i = e + 1;
  }
  return true;
}

static Str stripMd(const Str& s) {        // [text](link) -> text, and no ** or `
  Str o;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '[') {
      size_t a = s.find("](", i), b = a == Str::npos ? a : s.find(')', a);
      if (b != Str::npos) { o += s.substr(i + 1, a - i - 1); i = b; continue; }
    }
    if (s[i] == '`') continue;
    if (s[i] == '*' && i + 1 < s.size() && s[i + 1] == '*') { i++; continue; }
    o += s[i];
  }
  return o;
}
// memo/IDEAS.md: "## folder", under it "- **#3 Name** (who, date) [state]", under that indented lines, some of them "- " points.
static Ideas parseIdeas(const Str& t) {
  Ideas o; Str folder; bool in = false;
  for (size_t i = 0; i < t.size();) {
    size_t e = t.find('\n', i); if (e == Str::npos) e = t.size();
    Str l = t.substr(i, e - i); i = e + 1; while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
    if (l.empty()) continue;
    if (startsWith(l, "## ")) { folder = l.substr(3); folder = folder.substr(0, folder.find(' ')); in = false; continue; }
    if (startsWith(l, "- **#") && !folder.empty()) {
      Idea d; d.n = atoi(l.c_str() + 5); size_t a = l.find(' ', 5), b = l.find("**", 5); in = b != Str::npos && a < b; if (!in) continue;
      d.name = stripMd(l.substr(a + 1, b - a - 1)); Str rest = trim(l.substr(b + 2)); size_t s = rest.rfind('[');
      if (s != Str::npos && rest.back() == ']') { d.state = rest.substr(s + 1, rest.size() - s - 2); rest = trim(rest.substr(0, s)); }
      if (rest.size() > 1 && rest[0] == '(' && rest.back() == ')') rest = rest.substr(1, rest.size() - 2);
      d.who = stripMd(rest); o[folder].push_back(d); continue;
    }
    if (l[0] != ' ') { in = false; continue; }
    if (!in) continue;
    size_t k = l.find_first_not_of(' '); IdeaLine x; x.depth = max(0, min(4, (int)k / 2 - 1)); x.text = l.substr(k);
    if (startsWith(x.text, "- ")) { x.dot = true; x.text = x.text.substr(2); }
    x.text = stripMd(x.text); o[folder].back().lines.push_back(x);
  }
  return o;
}
static Str flat(const Str& s) { Str o; for (unsigned char c : s) if (isalnum(c) || c >= 0x80) o += (char)tolower(c); return o; }      // for finding somebody's words again whatever happened to spaces and quotes
static bool ideaListed(const Str& text, const Str& flatList) { Str f = flat(text); return !f.empty() && flatList.find(f.substr(0, 60)) != Str::npos; }
static void setIdeas(const Str& text) {
  Ideas n = parseIdeas(text); Str f = flat(text), sha = gitSha(text.data(), text.size());
  Lock l(g_cat.m); g_cat.ideas.swap(n); g_cat.ideasFlat = f; g_cat.ideasSha = sha;
}
static void freshIdeas() {
  Str sha, commit; { Lock l(g_cat.m); commit = g_cat.commit; for (auto& f : g_cat.files) if (f.path == IDEAS_PATH) sha = f.sha; if (sha.empty() || sha == g_cat.ideasSha) return; }
  Reply r = http("GET", rawUrl(commit, IDEAS_PATH)); if (!r.ok() || gitSha(r.body.data(), r.body.size()) != sha) return;
  writeFile(homePath("cache/ideas.md"), r.body); setIdeas(r.body);
}
static Str stem(const Str& exe) { Str b = baseName(exe); return b.substr(0, b.size() - strlen("_prebuilt.exe")); }

static Str localSha(const Str& id) { Str d; return readFile(gameFile(id), d) ? gitSha(d.data(), d.size()) : ""; }

// Rebuilds the list from the file listing and the table in the repo's README.
static void buildGames(const std::vector<RepoFile>& files, const Str& readme, const Str& commit) {
  std::map<Str, Str> about;
  for (size_t i = 0; i < readme.size();) {
    size_t e = readme.find('\n', i); if (e == Str::npos) e = readme.size();
    Str l = readme.substr(i, e - i); i = e + 1;
    if (!startsWith(l, "| [")) continue;
    size_t a = l.find("](", 0), b = l.find(") |", a); if (a == Str::npos || b == Str::npos) continue;
    Str f = l.substr(3, a - 3), t = trim(l.substr(b + 3)); if (!t.empty() && t.back() == '|') t.pop_back();
    f = f.substr(0, f.find('/')); about[f] = trim(stripMd(t));
  }
  std::map<Str, int> exes; std::map<Str, std::vector<const RepoFile*>> under; std::set<Str> hasExe;
  for (auto& f : files) {
    Str top = f.path.substr(0, f.path.find('/')); under[top].push_back(&f);
    if (endsWith(f.path, "_prebuilt.exe")) { exes[top]++; hasExe.insert(top); }
  }
  std::vector<std::shared_ptr<Game>> out;
  for (auto& f : files) {
    Str top = f.path.substr(0, f.path.find('/')), rest = f.path.size() > top.size() ? f.path.substr(top.size() + 1) : "";
    bool exe = endsWith(rest, "_prebuilt.exe") && rest.find('/') == Str::npos, web = rest == "index.html" && !hasExe.count(top);
    if ((!exe && !web) || f.path == SELF_PATH || top == "fonts" || top == "q") continue;   // fonts and q hold build tools that need the whole repo
    auto g = std::make_shared<Game>();
    g->id = f.path; g->folder = top; g->sha = f.sha; g->web = web; g->needs.push_back(f); g->size = f.size;
    if (web) for (auto* o : under[top]) {      // a page needs what sits beside it, but not the tools that made it
      Str r = o->path.substr(top.size() + 1), x = extOf(r);
      if (r == "index.html" || startsWith(r, "tools/") || startsWith(r, "test") || x == "bat" || x == "py" || x == "md" || x == "txt" || x == "ps1" || r[0] == '.') continue;
      g->needs.push_back(*o); g->size += o->size;
    }
    g->about = about.count(top) ? about[top] : "";
    g->title = top;
    size_t c = g->about.find(':');
    if (exe && exes[top] > 1) g->title = replaceAll(stem(f.path), "_", " ");
    else if (c != Str::npos && c <= 34 && g->about.substr(0, c).find('.') == Str::npos) {
      Str t = g->about.substr(0, c), rest2 = trim(g->about.substr(c + 1));
      g->title = t; if (!rest2.empty()) { rest2[0] = (char)toupper((unsigned char)rest2[0]); g->about = rest2; }
    }
    out.push_back(g);
  }
  std::sort(out.begin(), out.end(), [](const std::shared_ptr<Game>& a, const std::shared_ptr<Game>& b) { return lower(a->title) < lower(b->title); });
  std::set<Str> known; { Lock l(g_cat.m); for (auto& g : g_cat.games) known.insert(g->id); }
  if (!known.empty()) { std::vector<Str> fresh; for (auto& g : out) if (!known.count(g->id)) fresh.push_back(g->title); if (fresh.size() == 1) toast("New: " + fresh[0]); else if (!fresh.empty()) toast(std::to_string(fresh.size()) + " new projects, starting with " + fresh[0]); }
  // hashing reads whole files, so it happens before the lock is taken
  std::map<Str, Str> have; for (auto& g : out) have[g->id] = localSha(g->id);
  Lock l(g_cat.m);
  for (auto& g : out) {
    g->have = have[g->id];
    for (auto& o : g_cat.games) if (o->id == g->id) {   // keep the same object so running games and downloads stay attached
      if (o->job) { g->have = o->have; }
      Game old = *o; *o = *g; o->job = old.job; o->progress = old.progress; o->playAfter = old.playAfter; o->error = old.error; g = o; break;
    }
  }
  g_cat.games = out; g_cat.files = files; g_cat.commit = commit;
}

static bool parseTree(const Str& body, std::vector<RepoFile>& files) {
  Json j; if (!parseJson(body, j) || j["tree"].t != Json::Arr) return false;
  for (auto& f : j["tree"].a) if (f["type"].s == "blob" && safePath(f["path"].s)) files.push_back({f["path"].s, f["sha"].s, (size_t)f["size"].n});
  return !files.empty();
}
// The listing is kept as "sha size path" lines, so the launcher starts instantly and works offline.
static bool loadCache() {
  Str t, readme; std::vector<RepoFile> files; if (!readFile(homePath("cache/files.txt"), t)) return false;
  readFile(homePath("cache/readme.md"), readme);
  size_t i = t.find('\n'); if (i == Str::npos) return false;
  Str commit = t.substr(0, i++);
  while (i < t.size()) {
    size_t e = t.find('\n', i); if (e == Str::npos) break;
    size_t a = t.find(' ', i), b = a == Str::npos ? a : t.find(' ', a + 1);
    if (b < e) { RepoFile f; f.sha = t.substr(i, a - i); f.size = (size_t)atoll(t.c_str() + a); f.path = t.substr(b + 1, e - b - 1); if (safePath(f.path)) files.push_back(f); }
    i = e + 1;
  }
  if (files.empty()) return false;
  Str ideas; if (readFile(homePath("cache/ideas.md"), ideas)) setIdeas(ideas);
  buildGames(files, readme, commit); return true;
}

static bool g_noSelfUpdate;
static void installNow(std::shared_ptr<Game> g);
static void enqueue(std::shared_ptr<Game> g, bool play) {
  { Lock l(g_cat.m); g->playAfter |= play; if (g->job) return; g->job = 1; g->progress = 0; g->error.clear(); }
  push([g] { installNow(g); }); refresh();
}

static const char MAGIC[] = "SWSHOOK1";
// Channel links can be stuck onto the end of a private copy of the exe; the launcher's own hash leaves them out.
static size_t payload(const Str& exe, Str* text) {
  if (exe.size() < 12 || memcmp(exe.data() + exe.size() - 8, MAGIC, 8)) return exe.size();
  uint32_t n; memcpy(&n, exe.data() + exe.size() - 12, 4); if (n > exe.size() - 12) return exe.size();
  if (text) *text = exe.substr(exe.size() - 12 - n, n);
  return exe.size() - 12 - n;
}
// 0: this one is current, 1: a new one is in place, -1: there is a new one, but it couldn't be put in place
static int selfUpdate(const std::vector<RepoFile>& files, const Str& commit) {
  if (g_noSelfUpdate) return 0;
  for (auto& f : files) if (f.path == SELF_PATH) {
    Str me; WStr path = exePath(); if (!readFile(path, me)) return -1;
    if (gitSha(me.data(), payload(me, 0)) == f.sha) return 0;
    Reply r = http("GET", rawUrl(commit, f.path));
    if (!r.ok() || gitSha(r.body.data(), r.body.size()) != f.sha) return -1;
    WStr old = path + L".old"; DeleteFileW(old.c_str());
    if (!MoveFileExW(path.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING)) return -1;
    me.erase(0, payload(me, 0)); r.body += me;      // links stamped onto this copy move to the new one
    if (!writeFile(path, r.body)) { MoveFileExW(old.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING); return -1; }
    PostMessageW(g_main, WM_APP_RESTART, 0, 0); return 1;
  }
  return 0;
}

static Str checkAnswer(bool good, const Str& error, int updating, int waiting, bool selfFailed) {
  auto n = [](int c) { return std::to_string(c) + (c == 1 ? " game" : " games"); };
  if (!good) return "Couldn't check: " + error;
  if (selfFailed) return "There's a new launcher, but it couldn't be installed. Try again in a moment";
  if (updating) return "Updating " + n(updating);
  if (waiting) return n(waiting) + (waiting == 1 ? " has" : " have") + " an update";
  return "Everything is up to date";
}
// byHand: somebody pressed the button, so the answer is shown even when nothing is new.
static void check(bool byHand = false) {
  { Lock l(g_cat.m); g_cat.byHand |= byHand; if (g_cat.checking) return; g_cat.checking = true; g_cat.status = "Checking for updates"; }
  refresh();
  push([] {
    Str say; bool good = false;
    Reply c = http("GET", Str("https://api.github.com/repos/") + REPO + "/commits/main", "Accept: application/vnd.github.sha\r\n");
    Str was; { Lock l(g_cat.m); was = g_cat.commit; }
    if (c.ok() && c.body.size() == 40) {
      good = true;
      if (c.body != was) {
        Reply t = http("GET", Str("https://api.github.com/repos/") + REPO + "/git/trees/" + c.body + "?recursive=1");
        Reply d = http("GET", rawUrl(c.body, "README.md"));
        std::vector<RepoFile> files;
        if (t.ok() && d.ok() && parseTree(t.body, files)) {
          Str s = c.body + "\n"; for (auto& f : files) s += f.sha + " " + std::to_string(f.size) + " " + f.path + "\n";
          writeFile(homePath("cache/files.txt"), s); writeFile(homePath("cache/readme.md"), d.body);
          buildGames(files, d.body, c.body);
          { Lock l(g_cat.m); g_cat.changes.clear(); g_cat.asked.clear(); }
        } else { good = false; say = t.ok() ? d.error : t.error; c = t.ok() ? d : t; }
      }
    } else say = c.error;
    if (good) freshIdeas();
    if (!good && say.empty()) say = c.status == 403 || c.status == 429 ? "GitHub is limiting checks, trying again later" : "GitHub answered " + std::to_string(c.status);
    std::vector<std::shared_ptr<Game>> stale; std::vector<RepoFile> files; Str commit; int waiting = 0;
    {
      Lock l(g_cat.m); g_cat.online = good;
      for (auto& g : g_cat.games) waiting += g->stale() && !g->job && g_set.get("hide." + g->id).empty();
      if (good && g_set.get("auto_update", "1") == "1") for (auto& g : g_cat.games) if (g->stale() && !g->job) stale.push_back(g);
      files = g_cat.files; commit = g_cat.commit;
    }
    for (auto& g : stale) enqueue(g, false);
    int self = good ? selfUpdate(files, commit) : 0; bool tell;
    { Lock l(g_cat.m); g_cat.checking = false; g_cat.lastCheck = GetTickCount64(); g_cat.status = say; tell = g_cat.byHand; g_cat.byHand = false; }
    refresh();
    if (tell && self != 1) toast(checkAnswer(good, say, (int)stale.size(), waiting, self < 0));      // after 1 the launcher restarts, or says why not
  });
}

// A running exe can't be overwritten, but Windows lets it be renamed out of the way.
static bool replaceFile(const WStr& p, const Str& d) {
  if (writeFile(p, d)) return true;
  WStr old = p + L"." + std::to_wstring(GetTickCount64()) + L".old";
  return MoveFileW(p.c_str(), old.c_str()) && writeFile(p, d);
}
static void sweepOld(const WStr& dir) {
  WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((dir + L"\\*.old").c_str(), &f);
  if (h == INVALID_HANDLE_VALUE) return;
  do DeleteFileW((dir + L"\\" + f.cFileName).c_str()); while (FindNextFileW(h, &f));
  FindClose(h);
}

static void installNow(std::shared_ptr<Game> g) {
  std::vector<RepoFile> needs; Str commit, id; size_t total = 0, done = 0;
  { Lock l(g_cat.m); g->job = 2; needs = g->needs; commit = g_cat.commit; id = g->id; total = g->size; }
  refresh();
  Str err; ULONGLONG last = 0;
  // the main file goes last: it's the one that says "installed"
  std::rotate(needs.begin(), needs.begin() + 1, needs.end());
  sweepOld(dirOf(gameFile(id)));
  for (auto& f : needs) {
    Str cur; if (readFile(gameFile(f.path), cur) && gitSha(cur.data(), cur.size()) == f.sha) { done += f.size; continue; }
    Reply r;
    for (int tries = 0; tries < 3; tries++) {
      if (tries) Sleep(700 * tries);
      r = http("GET", rawUrl(commit, f.path), "", "", [&](size_t n) {
        ULONGLONG t = GetTickCount64(); { Lock l(g_cat.m); g->progress = total ? (float)(done + n) / total : 0; }
        if (t - last > 60) { last = t; refresh(); } return true; });
      if (r.ok() && gitSha(r.body.data(), r.body.size()) != f.sha) { r.status = 0; r.error = "The download came out damaged"; }
      if (r.ok()) break;
    }
    if (!r.ok()) { err = r.error.empty() ? "GitHub answered " + std::to_string(r.status) : r.error; break; }
    if (!replaceFile(gameFile(f.path), r.body)) { err = "Couldn't write to " + utf8(gameFile(f.path)); break; }
    done += f.size;
  }
  Str have = localSha(id); bool play;
  { Lock l(g_cat.m); g->have = have; g->job = 0; g->error = err; play = g->playAfter && !have.empty(); g->playAfter = false; }
  refresh();
  if (play) PostMessageW(g_main, WM_APP_READY, 0, (LPARAM) new Str(id));
}

// The last commits that touched a folder. This feed doesn't count against GitHub's hourly limit.
static void wantChanges(const Str& folder) {
  { Lock l(g_cat.m); if (!g_cat.asked.insert(folder).second) return; }
  push([folder] {
    Reply r = http("GET", Str("https://github.com/") + REPO + "/commits/main/" + urlPath(folder) + ".atom");
    std::vector<Change> out; auto un = [](Str s) {
      s = replaceAll(replaceAll(replaceAll(s, "&lt;", "<"), "&gt;", ">"), "&quot;", "\"");
      return replaceAll(replaceAll(s, "&#39;", "'"), "&amp;", "&"); };
    for (size_t i = 0; r.ok() && out.size() < 12 && (i = r.body.find("<entry>", i)) != Str::npos; i++) {
      size_t a = r.body.find("<title>", i), b = r.body.find("</title>", a), u = r.body.find("<updated>", i); if (b == Str::npos || u == Str::npos) break;
      Str t = trim(un(r.body.substr(a + 7, b - a - 7))); if (startsWith(t, folder + ": ")) t = t.substr(folder.size() + 2);
      out.push_back({t, r.body.substr(u + 9, 10)});
    }
    { Lock l(g_cat.m); if (r.ok()) g_cat.changes[folder] = out; else g_cat.asked.erase(folder); }
    if (r.ok()) refresh();
  });
}

static void startWorkers() { for (int i = 0; i < 5; i++) std::thread(workerLoop).detach(); }
