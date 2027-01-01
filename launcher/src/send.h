// Notes: saved on this PC first, then posted to Discord through a channel webhook, and retried if that fails.
#pragma once
#include "play.h"

static bool isHook(const Str& u) {
  for (const char* p : {"https://discord.com/api/webhooks/", "https://discordapp.com/api/webhooks/", "https://ptb.discord.com/api/webhooks/", "https://canary.discord.com/api/webhooks/"})
    if (startsWith(u, p) && u.size() < 400 && u.find_first_of(" \"\r\n") == Str::npos) return true;
  const char* t = getenv("SWEATSHOP_TEST_HOOK"); return t && startsWith(u, t);     // the self-test's stand-in for Discord
}
// A game's own channel if there's a link for it, otherwise the one link that takes everything.
static Str hookFor(const Str& folder, bool* own = nullptr) {
  Str u = g_set.get("chan." + folder); if (u.empty()) u = g_set.get("hook." + folder); if (own) *own = !u.empty();
  return u.empty() ? g_set.get("hook.*") : u;
}
static Str channelName(const Str& folder) { return "#" + g_set.get("name." + folder, folder); }      // a channel isn't always called what its folder is
static Str whereTo(const Str& folder) { bool own; Str u = hookFor(folder, &own); return u.empty() ? "" : own ? channelName(folder) : "Discord"; }
static int importHooks(const Str& text) {
  std::map<Str, Str> v; Settings::parse(text, v); int n = 0;
  for (auto& k : v) if (isHook(k.second) && k.first == "directory") { { Lock l(g_set.m); g_set.v["directory"] = k.second; } n++; }
    else if (isHook(k.second)) { { Lock l(g_set.m); g_set.v["hook." + k.first] = k.second; } n++; }
  if (n) g_set.save();
  return n;
}

// New channels get their links after a launcher was handed out, and the repo is public, so the list of links lives in one Discord
// message that a webhook posted. "directory" is that message's address: <webhook link>/messages/<id>. Its links.txt has the
// same lines as hooks.txt, plus name.folder=channel where the two differ. Whoever adds a channel edits the message.
static bool readDirectory(const Str& text) {
  std::map<Str, Str> v, keep; Settings::parse(text, v); int n = 0;
  for (auto& k : v) { if (startsWith(k.first, "name.")) { if (k.second.size() < 100) keep[k.first] = k.second; } else if (isHook(k.second) && k.first != "directory") { keep[k.first == "*" ? Str("hook.*") : "chan." + k.first] = k.second; n++; } }
  if (!n) return false; bool same = true;
  { Lock l(g_set.m); for (auto i = g_set.v.begin(); i != g_set.v.end();) { bool ours = startsWith(i->first, "chan.") || startsWith(i->first, "name."); if (ours && !keep.count(i->first)) { i = g_set.v.erase(i); same = false; } else ++i; } for (auto& k : keep) { Str& s = g_set.v[k.first]; same &= s == k.second; s = k.second; } }
  if (!same) g_set.save(); return true;
}
static bool updateDirectory() {
  Str d = g_set.get("directory"); if (!isHook(d)) return false; Reply r = http("GET", d); Json j; if (!r.ok() || !parseJson(r.body, j)) return false;
  for (auto& a : j["attachments"].a) { Str u = a["url"].s; const char* t = getenv("SWEATSHOP_TEST_HOOK"); if (a["filename"].s != "links.txt" || a["size"].n > 1000000 || !(startsWith(u, "https://cdn.discordapp.com/") || startsWith(u, "https://media.discordapp.net/") || (t && startsWith(u, t)))) continue; Reply f = http("GET", u); return f.ok() && readDirectory(f.body); }
  return readDirectory(j["content"].s);
}

struct NoteFile { Str name, data; };
// folder is the project a note is about, to the one whose channel gets it: the project itself, or memo for ideas
struct Note { WStr dir; Str folder, to, title, when, text; bool sent = false; };
static std::mutex g_sendLock; static std::atomic<int> g_notesRev{1};      // goes up whenever a saved note changes
static const char* MEMO = "memo";
static Str aboutNote(const Str& folder, const Str& to, const Str& title, const Str& when, bool sent) { return "folder=" + folder + "\nto=" + to + "\ntitle=" + title + "\nwhen=" + when + "\nsent=" + (sent ? "1" : "0") + "\n"; }

static Str stamp() { SYSTEMTIME t; GetLocalTime(&t); char b[64]; snprintf(b, 64, "%04d-%02d-%02d %02d.%02d.%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); return b; }
static WStr saveNote(const Str& folder, const Str& to, const Str& title, const Str& text, const std::vector<NoteFile>& files) {
  Str when = stamp(); WStr d = homePath("notes/" + when + " " + folder); for (int i = 2; exists(d); i++) d = homePath("notes/" + when + " " + folder + " " + std::to_string(i));
  bool ok = true; for (auto& f : files) ok &= writeFile(d + L"\\" + wide(f.name), f.data);
  ok &= writeFile(d + L"\\note.txt", text);
  ok = ok && writeFile(d + L"\\about.txt", aboutNote(folder, to, title, when, false)); g_notesRev++; return ok ? d : L"";
}
static std::vector<Note> listNotes() {
  std::vector<Note> o; WIN32_FIND_DATAW f; WStr root = homePath("notes"); HANDLE h = FindFirstFileW((root + L"\\*").c_str(), &f);
  if (h == INVALID_HANDLE_VALUE) return o;
  do {
    Note n; n.dir = root + L"\\" + f.cFileName; Str a; if (f.cFileName[0] == '.' || !readFile(n.dir + L"\\about.txt", a)) continue;
    std::map<Str, Str> v; Settings::parse(a, v); n.folder = v["folder"]; n.to = v["to"].empty() ? n.folder : v["to"]; n.title = v["title"]; n.when = v["when"]; n.sent = v["sent"] == "1";
    readFile(n.dir + L"\\note.txt", n.text); o.push_back(n);
  } while (FindNextFileW(h, &f));
  FindClose(h);
  std::sort(o.begin(), o.end(), [](const Note& a, const Note& b) { return a.when > b.when; });
  return o;
}

static size_t utf8Len(const Str& s) { size_t n = 0; for (unsigned char c : s) n += c >= 0xF0 ? 2 : (c & 0xC0) != 0x80; return n; }
// Returns "" when it went through.
static Str postNote(const Note& n) {
  Str url = hookFor(n.to); if (url.empty() && updateDirectory()) url = hookFor(n.to); if (url.empty()) return "No Discord link set up for #" + n.to;
  std::vector<NoteFile> files; size_t total = 0;
  for (const char* f : {"screen.jpg", "1.png", "2.png", "3.png", "4.png", "5.png", "6.png", "7.png", "8.png", "context.txt"}) {
    NoteFile x; x.name = f; if (readFile(n.dir + L"\\" + wide(f), x.data) && !x.data.empty() && total + x.data.size() < 7500000) { total += x.data.size(); files.push_back(x); }
  }
  Str text = n.text; if (utf8Len(text) > 1950) { files.push_back({"note.txt", text}); text = "**" + n.title + "**: long note, see note.txt"; }
  Str who = g_set.get("name"); Str bound = "sweatshop" + std::to_string(GetTickCount64()) + "x" + std::to_string(rand());
  Str js = "{\"content\":\"" + jsonEsc(text) + "\",\"username\":\"" + jsonEsc((who.empty() ? Str("someone") : who) + " (launcher)") + "\",\"allowed_mentions\":{\"parse\":[]}}";
  Str b = "--" + bound + "\r\nContent-Disposition: form-data; name=\"payload_json\"\r\nContent-Type: application/json\r\n\r\n" + js + "\r\n";
  for (size_t i = 0; i < files.size(); i++)
    b += "--" + bound + "\r\nContent-Disposition: form-data; name=\"files[" + std::to_string(i) + "]\"; filename=\"" + files[i].name + "\"\r\nContent-Type: application/octet-stream\r\n\r\n" + files[i].data + "\r\n";
  b += "--" + bound + "--\r\n";
  for (int tries = 0;; tries++) {
    Reply r = http("POST", url + (url.find('?') == Str::npos ? "?wait=true" : "&wait=true"), "Content-Type: multipart/form-data; boundary=" + bound + "\r\n", b);
    if (r.ok()) return "";
    if (r.status == 429 && tries < 3) { double s = atof(r.retryAfter.c_str()); Sleep((DWORD)(min(20.0, max(1.0, s)) * 1000)); continue; }
    if ((r.status == 404 || r.status == 401) && !tries && updateDirectory() && hookFor(n.to) != url) { url = hookFor(n.to); continue; }
    if (r.status == 404 || r.status == 401) return "That Discord link was deleted. Put a new one in Settings";
    if (r.status == 413) return "The pictures are too big for Discord";
    return r.error.empty() ? "Discord answered " + std::to_string(r.status) : r.error;
  }
}
// Everything not sent yet goes out, oldest first. A note counts as sent only once Discord has said so.
static void sendWaiting(bool quiet) {
  push([quiet] {
    Lock l(g_sendLock); updateDirectory(); auto notes = listNotes(); int ok = 0; Str err, last;
    for (size_t i = notes.size(); i-- > 0;) {
      Note& n = notes[i]; if (n.sent || hookFor(n.to).empty()) continue;
      Str e = postNote(n); if (!e.empty()) { err = e; continue; }
      writeFile(n.dir + L"\\about.txt", aboutNote(n.folder, n.to, n.title, n.when, true)); g_notesRev++; ok++; last = whereTo(n.to);
    }
    if (!err.empty() && !quiet) toast("Not sent, but the note is saved. " + err);
    else if (ok) toast(ok == 1 ? "Sent to " + last : "Sent " + std::to_string(ok) + " notes");
    refresh();
  });
}
