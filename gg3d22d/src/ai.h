// AI connector, native half. Three things live here:
//   1. a second loopback server (only while "Allow control" is on) for MCP over HTTP and the plain API. It checks
//      the key and hands every request to the page, which knows the protocol and operates the UI (web/ai.js, web/control.js).
//   2. "gg3d22d.exe --mcp": the stdio side for desktop AI programs. It answers the handshake by itself and forwards tool
//      calls to the running window, which it opens first if needed.
//   3. the proxy to language models for the built-in chat. API keys stay here, encrypted for this Windows user.
#pragma once

// ------------------------------------------------------------------ a little JSON: the raw text of one value
static size_t jsonSkip(const std::string& j, size_t i) { // i = start of a value; returns the position after it
    if (i >= j.size()) return i;
    if (j[i] == '"') { for (i++; i < j.size() && j[i] != '"'; i++) if (j[i] == '\\') i++; return std::min(i + 1, j.size()); }
    if (j[i] == '{' || j[i] == '[') {
        int d = 0;
        while (i < j.size()) { char c = j[i]; if (c == '"') { i = jsonSkip(j, i); continue; } if (c == '{' || c == '[') d++; if ((c == '}' || c == ']') && !--d) return i + 1; i++; }
        return i;
    }
    while (i < j.size() && !strchr(",}] \t\r\n", j[i])) i++;
    return i;
}
static std::string jsonGet(const std::string& j, const char* key) {
    auto ws = [&](size_t i) { while (i < j.size() && strchr(" \t\r\n,:", j[i])) i++; return i; };
    size_t i = ws(0); if (i >= j.size() || j[i] != '{') return "";
    for (i = ws(i + 1); i < j.size() && j[i] == '"'; i = ws(i)) {
        size_t e = jsonSkip(j, i); bool hit = j.compare(i, e - i, "\"" + std::string(key) + "\"") == 0;
        size_t v = ws(e), n = jsonSkip(j, v); if (hit) return j.substr(v, n - v);
        if (n <= i) break;
        i = n;
    }
    return "";
}
static std::string unquote(const std::string& s) { return s.size() > 1 && s[0] == '"' ? s.substr(1, s.size() - 2) : s; }

// ------------------------------------------------------------------ state
struct AiJob { int id = 0; std::string head, body; std::mutex m; std::condition_variable cv; std::deque<std::string> out; bool started = false, stream = false, done = false, taken = false; int code = 200; std::string type, session; };
static std::mutex g_aiMx; static std::condition_variable g_aiCv;
static std::map<int, std::shared_ptr<AiJob>> g_aiJobs; static std::deque<std::string> g_aiNews; // what the page gets from ai/next
static int g_aiId = 0, g_aiPort = 0; static bool g_aiOn = false; static SOCKET g_aiSock = INVALID_SOCKET; static std::string g_aiKey;

static std::string randomHex() { unsigned char r[16]; std::string o; if (BCryptGenRandom(nullptr, r, sizeof r, BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) return o; for (unsigned char c : r) { char h[3]; snprintf(h, 3, "%02x", c); o += h; } return o; }
static void aiSave() { writeFile(g_data + L"\\ai.txt", g_aiKey + "\n" + (g_aiOn ? "1" : "0") + "\n"); }
static void aiLoad() {
    std::string t; readFile(g_data + L"\\ai.txt", t); size_t e = t.find('\n');
    if (e == 32 && t.find_first_not_of("0123456789abcdef") == 32) { g_aiKey = t.substr(0, 32); g_aiOn = t.size() > 33 && t[33] == '1'; }
    else { g_aiKey = randomHex(); g_aiOn = false; aiSave(); }
}
static std::wstring selfExe() { wchar_t p[1024]; GetModuleFileNameW(nullptr, p, 1024); return p; }

// ------------------------------------------------------------------ the server for AI programs
static bool sendAll(SOCKET s, const std::string& d) { size_t at = 0; while (at < d.size()) { int n = send(s, d.data() + at, (int)std::min<size_t>(d.size() - at, 1u << 20), 0); if (n <= 0) return false; at += n; } return true; }
static bool hungUp(SOCKET s) { fd_set f; FD_ZERO(&f); FD_SET(s, &f); timeval t{0, 0}; if (select(0, &f, nullptr, nullptr, &t) <= 0) return false; char c; return recv(s, &c, 1, MSG_PEEK) <= 0; }
static void aiNews(const std::string& t) { std::lock_guard<std::mutex> l(g_aiMx); g_aiNews.push_back(t); g_aiCv.notify_one(); }
static void serveAi(SOCKET s, int port) {
    Request r; auto end = [&] { shutdown(s, SD_SEND); DWORD ms = 2000; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char*)&ms, sizeof ms); char t[256]; while (recv(s, t, sizeof t, 0) > 0) {} closesocket(s); };
    if (!recvAll(s, r, 64u << 20)) return end();
    std::string p = std::to_string(port), key = query(r.query, "key"), o = r.h["origin"], au = r.h["authorization"], local[] = {"127.0.0.1:" + p, "localhost:" + p};
    if (au.size() > 7 && _strnicmp(au.c_str(), "bearer ", 7) == 0) key = au.substr(7);
    if (r.host != local[0] && r.host != local[1]) { reply(s, 403, "Forbidden"); return end(); }          // DNS rebinding
    if (!o.empty() && o != "http://" + local[0] && o != "http://" + local[1]) { reply(s, 403, "Forbidden: web pages may not use this"); return end(); }
    if (r.path == "/ping") { reply(s, 200, "gg3d22d"); return end(); }
    std::string want; { std::lock_guard<std::mutex> l(g_aiMx); want = g_aiKey; }
    if (want.empty() || key != want) { reply(s, 401, "The key is missing or wrong. Copy the address again from the AI panel in gg3d22d."); return end(); }
    auto j = std::make_shared<AiJob>(); j->body = std::move(r.body);
    for (const std::string& v : {r.method, r.path, r.h["accept"], r.h["x-client"], r.h["mcp-session-id"], r.h["mcp-protocol-version"], r.h["mcp-method"], r.h["mcp-name"], r.h["x-bridge"]}) j->head += v + "\n";
    { std::lock_guard<std::mutex> l(g_aiMx); j->id = ++g_aiId; g_aiJobs[j->id] = j; }
    aiNews("job\n" + std::to_string(j->id) + "\n");
    std::unique_lock<std::mutex> l(j->m); bool gone = false; ULONGLONG t0 = GetTickCount64(), last = t0;
    while (!gone) {
        j->cv.wait_for(l, std::chrono::milliseconds(500), [&] { return !j->out.empty() || j->done; });
        if (!j->taken && GetTickCount64() - t0 > 30000) { l.unlock(); reply(s, 503, "The gg3d22d window is not ready"); l.lock(); break; }
        while (!j->out.empty() && !gone) {
            std::string d = std::move(j->out.front()); j->out.pop_front(); bool first = !j->started; j->started = true; l.unlock();
            if (first) {
                std::string h = "HTTP/1.1 " + std::to_string(j->code) + (j->code < 400 ? " OK" : " Error") + "\r\nContent-Type: " + j->type + "\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n";
                if (!j->session.empty()) h += "Mcp-Session-Id: " + j->session + "\r\n";
                h += j->stream ? "X-Accel-Buffering: no\r\n\r\n" : "Content-Length: " + std::to_string(d.size()) + "\r\n\r\n"; gone = !sendAll(s, h);
            }
            if (!gone) gone = !sendAll(s, d);
            last = GetTickCount64(); l.lock();
        }
        if (j->done && j->out.empty()) break;
        if (!gone && j->stream && j->started && GetTickCount64() - last > 15000) { l.unlock(); gone = !sendAll(s, ": still working\n\n"); last = GetTickCount64(); l.lock(); }
        if (!gone) gone = hungUp(s);
    }
    l.unlock(); { std::lock_guard<std::mutex> g(g_aiMx); g_aiJobs.erase(j->id); }
    if (gone) aiNews("cancel\n" + std::to_string(j->id) + "\n");
    end();
}
static bool aiStart() {
    std::lock_guard<std::mutex> l(g_aiMx); if (g_aiSock != INVALID_SOCKET) return true;
    for (int p = 43322; p < 43342; p++) {
        SOCKET s = socket(AF_INET, SOCK_STREAM, 0); BOOL own = TRUE; setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (char*)&own, sizeof own);
        sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons((u_short)p);
        if (bind(s, (sockaddr*)&a, sizeof a) || listen(s, SOMAXCONN)) { closesocket(s); continue; }
        g_aiSock = s; g_aiPort = p; writeFile(g_data + L"\\ai_run.txt", std::to_string(p));
        std::thread([s, p] { for (;;) { SOCKET c = accept(s, nullptr, nullptr); if (c == INVALID_SOCKET) return; std::thread(serveAi, c, p).detach(); } }).detach();
        return true;
    }
    return false;
}
static void aiStop() { std::lock_guard<std::mutex> l(g_aiMx); if (g_aiSock == INVALID_SOCKET) return; closesocket(g_aiSock); g_aiSock = INVALID_SOCKET; g_aiPort = 0; DeleteFileW((g_data + L"\\ai_run.txt").c_str()); }

// ------------------------------------------------------------------ files
static bool canOpen(const std::wstring& name) { // the only kinds of file the page may read from the disk
    size_t d = name.rfind(L'.'); if (d == std::wstring::npos) return false; std::wstring e = name.substr(d); for (wchar_t& c : e) c = towlower(c);
    for (const wchar_t* k : {L".fbx", L".glb", L".gltf", L".bin", L".png", L".jpg", L".jpeg", L".webp", L".bmp", L".tga", L".gif", L".ttf", L".otf", L".woff", L".woff2"}) if (e == k) return true;
    return false;
}
static std::wstring known(REFKNOWNFOLDERID id) { PWSTR p = nullptr; std::wstring r; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p) r = p; CoTaskMemFree(p); return r; }
static std::string fullPath(const std::string& u) { std::wstring w = wide(u); for (wchar_t& c : w) if (c == L'/') c = L'\\'; wchar_t o[2048]; if (w.size() < 3 || w[1] != L':' || w[2] != L'\\') return ""; DWORD n = GetFullPathNameW(w.c_str(), 2048, o, nullptr); return n && n < 2048 ? utf8(o) : ""; } // drives only, no network or device paths
static std::string listFolder(const std::string& path) {
    std::string dirs, files; int n = 0;
    if (path.empty()) {
        for (const std::wstring& p : {known(FOLDERID_Desktop), known(FOLDERID_Documents), known(FOLDERID_Downloads)}) if (!p.empty()) dirs += (dirs.empty() ? "" : ",") + jsonStr(utf8(p));
        for (int i = 0; i < 26; i++) if (GetLogicalDrives() >> i & 1) dirs += (dirs.empty() ? "" : ",") + jsonStr(std::string(1, (char)('A' + i)) + ":\\");
        return "{\"start_here\":[" + dirs + "]}";
    }
    std::string full = fullPath(path); if (full.empty()) return ""; std::wstring w = wide(full); if (w.back() != L'\\') w += L'\\';
    WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((w + L"*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return "";
    do {
        if (f.cFileName[0] == L'.' || (f.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM))) continue;
        bool d = (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0; if (!d && !canOpen(f.cFileName)) continue;
        if (++n > 400) continue;
        std::string& o = d ? dirs : files; o += (o.empty() ? "" : ",") + jsonStr(utf8(f.cFileName));
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return "{\"path\":" + jsonStr(utf8(w)) + ",\"folders\":[" + dirs + "],\"files\":[" + files + "]" + (n > 400 ? ",\"note\":\"only the first 400 of " + std::to_string(n) + " are listed\"" : "") + "}";
}
// Where the AI programs on this PC keep their list of MCP servers. Empty if the program is not there.
static std::wstring configPath(const std::string& app) {
    std::wstring home = g_test ? g_data + L"\\home" : known(FOLDERID_Profile), roam = g_test ? home + L"\\roaming" : known(FOLDERID_RoamingAppData), dir, file;
    if (app == "claude") {
        dir = roam + L"\\Claude"; file = L"claude_desktop_config.json";
        std::wstring pk = (g_test ? home : known(FOLDERID_LocalAppData)) + L"\\Packages\\"; WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((pk + L"Claude_*").c_str(), &f); // the Microsoft Store version
        if (h != INVALID_HANDLE_VALUE) { std::wstring d = pk + f.cFileName + L"\\LocalCache\\Roaming\\Claude"; if (PathIsDirectoryW(d.c_str())) dir = d; FindClose(h); }
    }
    else if (app == "cursor") { dir = home + L"\\.cursor"; file = L"mcp.json"; }
    else if (app == "lmstudio") { dir = home + L"\\.lmstudio"; file = L"mcp.json"; }
    else if (app == "windsurf") { dir = home + L"\\.codeium\\windsurf"; file = L"mcp_config.json"; }
    else if (app == "gemini") { dir = home + L"\\.gemini"; file = L"settings.json"; }
    else if (app == "codex") { dir = home + L"\\.codex"; file = L"config.toml"; }
    return !dir.empty() && PathIsDirectoryW(dir.c_str()) ? dir + L"\\" + file : L"";
}

// ------------------------------------------------------------------ language models
static bool goodWho(const std::string& w) { return w == "claude" || w == "openai" || w == "ollama" || w == "lmstudio" || w == "other"; }
static std::wstring keyFile(const std::string& who) { return g_data + L"\\key_" + wide(who) + L".bin"; }
static bool keySave(const std::string& who, const std::string& k) {
    if (k.empty()) { DeleteFileW(keyFile(who).c_str()); return true; }
    DATA_BLOB in{(DWORD)k.size(), (BYTE*)k.data()}, out{}; if (!CryptProtectData(&in, L"gg3d22d", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) return false;
    bool ok = writeFile(keyFile(who), std::string((char*)out.pbData, out.cbData)); LocalFree(out.pbData); return ok;
}
static std::string keyLoad(const std::string& who) {
    std::string d; if (!readFile(keyFile(who), d) || d.empty()) return ""; DATA_BLOB in{(DWORD)d.size(), (BYTE*)d.data()}, out{};
    if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) return "";
    std::string k((char*)out.pbData, out.cbData); LocalFree(out.pbData); return k;
}
static void aiModel(SOCKET s, Request& r) { // passes one request to the chosen model and streams the answer back
    std::string who = query(r.query, "who"), url = who == "claude" ? "https://api.anthropic.com/v1" : who == "openai" ? "https://api.openai.com/v1" : query(r.query, "url");
    if (!goodWho(who)) return reply(s, 400, "Unknown provider");
    if (g_test) url = "http://" + g_host + "/test/llm"; // the self test never talks to a real service
    while (!url.empty() && url.back() == '/') url.pop_back();
    std::wstring w = wide(url + query(r.query, "path")), host(256, 0), path(4096, 0); URL_COMPONENTS u{}; u.dwStructSize = sizeof u; u.lpszHostName = &host[0]; u.dwHostNameLength = 256; u.lpszUrlPath = &path[0]; u.dwUrlPathLength = 4096;
    if ((url.compare(0, 7, "http://") && url.compare(0, 8, "https://")) || !WinHttpCrackUrl(w.c_str(), 0, 0, &u)) return reply(s, 400, "The address must look like http://127.0.0.1:11434/v1");
    host.resize(u.dwHostNameLength); path.resize(u.dwUrlPathLength); bool here = host == L"127.0.0.1" || host == L"localhost";
    std::string key = keyLoad(who), head = "Content-Type: application/json\r\n";
    if (key.find_first_of("\r\n") != std::string::npos) key.clear();
    if (who == "claude") head += "x-api-key: " + key + "\r\nanthropic-version: 2026-10-21\r\n"; else if (!key.empty()) head += "Authorization: Bearer " + key + "\r\n";
    std::wstring wh = wide(head);
    HINTERNET ses = WinHttpOpen(L"gg3d22d", here ? WINHTTP_ACCESS_TYPE_NO_PROXY : WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0), con = ses ? WinHttpConnect(ses, host.c_str(), u.nPort, 0) : nullptr;
    HINTERNET q = con ? WinHttpOpenRequest(con, r.method == "GET" ? L"GET" : L"POST", path.c_str(), nullptr, nullptr, nullptr, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    DWORD never = WINHTTP_OPTION_REDIRECT_POLICY_NEVER; // a redirect could carry the key somewhere else
    if (q) { WinHttpSetOption(q, WINHTTP_OPTION_REDIRECT_POLICY, &never, sizeof never); WinHttpSetTimeouts(q, 10000, 10000, 60000, 900000); }
    if (q && WinHttpSendRequest(q, wh.c_str(), (DWORD)-1, r.body.empty() ? nullptr : &r.body[0], (DWORD)r.body.size(), (DWORD)r.body.size(), 0) && WinHttpReceiveResponse(q, nullptr)) {
        DWORD code = 0, n = sizeof code; WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &n, nullptr);
        wchar_t type[128] = L"application/json"; n = sizeof type; WinHttpQueryHeaders(q, WINHTTP_QUERY_CONTENT_TYPE, nullptr, type, &n, nullptr);
        bool on = sendAll(s, "HTTP/1.1 " + std::to_string(code) + " Answer\r\nContent-Type: " + utf8(type) + "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"); char b[16384];
        while (on && WinHttpReadData(q, b, sizeof b, &n) && n) on = sendAll(s, std::string(b, n));
    } else {
        DWORD e = GetLastError(); std::string h = utf8(host);
        reply(s, 502, e == ERROR_WINHTTP_CANNOT_CONNECT ? "Nothing answers at " + h + ":" + std::to_string(u.nPort) + (here ? ". Is the program with the model running, and its server switched on?" : "") : e == ERROR_WINHTTP_NAME_NOT_RESOLVED ? h + " could not be found. Is this PC online?" : e == ERROR_WINHTTP_TIMEOUT ? h + " took too long to answer." : "The connection to " + h + " failed (error " + std::to_string(e) + ").");
    }
    if (q) WinHttpCloseHandle(q); if (con) WinHttpCloseHandle(con); if (ses) WinHttpCloseHandle(ses);
}

// ------------------------------------------------------------------ commands from the page: /api/ai/...
static void aiApi(SOCKET s, Request& r, const std::string& cmd) {
    const char* J = "application/json"; bool post = r.method == "POST";
    if (cmd == "info") { std::lock_guard<std::mutex> l(g_aiMx); return reply(s, 200, "{\"on\":" + std::string(g_aiOn ? "true" : "false") + ",\"port\":" + std::to_string(g_aiPort) + ",\"key\":" + jsonStr(g_aiKey) + ",\"exe\":" + jsonStr(utf8(selfExe())) + "}", J); }
    if (cmd == "next") {
        std::unique_lock<std::mutex> l(g_aiMx); if (!g_aiCv.wait_for(l, std::chrono::seconds(20), [] { return !g_aiNews.empty(); })) return reply(s, 200, "");
        std::string t = g_aiNews.front(); g_aiNews.pop_front();
        if (t.compare(0, 4, "job\n") == 0) { auto it = g_aiJobs.find(atoi(t.c_str() + 4)); if (it == g_aiJobs.end()) return reply(s, 200, ""); auto j = it->second; l.unlock(); std::lock_guard<std::mutex> k(j->m); j->taken = true; t += j->head + "\n" + j->body; }
        else l.unlock();
        return reply(s, 200, t);
    }
    if (cmd == "config" || cmd == "key") {
        if (cmd == "key") {
            std::string who = query(r.query, "who"); if (!goodWho(who)) return reply(s, 400, "Unknown provider");
            if (post) return keySave(who, r.body) ? reply(s, 200, "ok") : reply(s, 500, "The key could not be saved");
            return reply(s, 200, keyLoad(who).empty() ? "0" : "1");
        }
        std::wstring p = configPath(query(r.query, "app")); if (p.empty()) return reply(s, 404, "not installed"); std::string t; bool had = readFile(p, t);
        if (!post) return reply(s, 200, t);
        if (!had && PathFileExistsW(p.c_str())) return reply(s, 500, "The settings file is in use");
        if (had) CopyFileW(p.c_str(), (p + L".before-gg3d22d").c_str(), TRUE); // the first version is kept
        std::wstring n = p + L".gg3d22d-new"; if (!writeFile(n, r.body) || !MoveFileExW(n.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) return reply(s, 500, "Could not write " + utf8(p));
        return reply(s, 200, utf8(p));
    }
    if (cmd == "llm") return aiModel(s, r);
    if (!post) return reply(s, 405, "POST only");
    if (cmd == "on") {
        bool on = query(r.query, "v") == "1"; if (on && !aiStart()) return reply(s, 500, "No free port between 43322 and 43341");
        if (!on) aiStop();
        std::lock_guard<std::mutex> l(g_aiMx); g_aiOn = on; aiSave(); return reply(s, 200, "ok");
    }
    if (cmd == "newkey") { std::lock_guard<std::mutex> l(g_aiMx); g_aiKey = randomHex(); aiSave(); return reply(s, 200, "ok"); }
    if (cmd == "out") {
        std::shared_ptr<AiJob> j; { std::lock_guard<std::mutex> l(g_aiMx); auto it = g_aiJobs.find(atoi(query(r.query, "id").c_str())); if (it != g_aiJobs.end()) j = it->second; }
        if (!j) return reply(s, 410, "gone");
        std::lock_guard<std::mutex> l(j->m); bool more = query(r.query, "more") == "1";
        if (!j->started && j->out.empty()) { j->code = atoi(query(r.query, "code").c_str()); j->type = query(r.query, "type"); j->session = query(r.query, "session"); j->stream = more; }
        j->out.push_back(std::move(r.body)); j->done = !more; j->cv.notify_all(); return reply(s, 200, "ok");
    }
    if (cmd == "read") {
        std::string p = fullPath(query(r.query, "path")), d; if (p.empty()) return reply(s, 400, "Give a full path like C:\\models\\hero.fbx");
        if (!canOpen(wide(p))) return reply(s, 400, "This app cannot open that kind of file: " + p);
        return readFile(wide(p), d) ? reply(s, 200, d, "application/octet-stream") : reply(s, 404, "File not found: " + p);
    }
    if (cmd == "list") { std::string o = listFolder(query(r.query, "path")); return o.empty() ? reply(s, 404, "Folder not found") : reply(s, 200, o, J); }
    if (cmd == "outdir") {
        std::string p = fullPath(query(r.query, "path")); if (p.empty()) return reply(s, 400, "Give a full path like C:\\sprites"); std::wstring w = wide(p);
        if (!PathIsDirectoryW(w.c_str()) && !CreateDirectoryW(w.c_str(), nullptr)) return reply(s, 404, "This folder does not exist and could not be made: " + p);
        { std::lock_guard<std::mutex> l(g_mx); g_outRoot = w; } writeFile(g_data + L"\\outdir.txt", p); return reply(s, 200, p);
    }
    if (cmd == "shot") {
        if (IsIconic(g_wnd)) return reply(s, 409, "The window is minimized. Use what=preview instead.");
        std::wstring p = g_data + L"\\shot.png"; DeleteFileW(p.c_str()); Shot* j = new Shot{p, CreateEventW(nullptr, TRUE, FALSE, nullptr)}; PostMessageW(g_wnd, WM_SHOT, 0, (LPARAM)j);
        if (WaitForSingleObject(j->done, 8000) != WAIT_OBJECT_0) return reply(s, 504, "The window did not answer"); // j stays alive for the late answer
        CloseHandle(j->done); delete j; std::string d; bool ok = readFile(p, d) && !d.empty(); DeleteFileW(p.c_str());
        return ok ? reply(s, 200, d, "image/png") : reply(s, 500, "No picture of the window. Use what=preview instead.");
    }
    reply(s, 404, "Unknown command");
}

// ------------------------------------------------------------------ gg3d22d.exe --mcp: MCP over stdin / stdout
static std::mutex g_outMx; static std::string g_client = "AI program", g_bridge;
static void say(const std::string& line) { std::lock_guard<std::mutex> l(g_outMx); std::string d = line + "\n"; size_t at = 0; DWORD n; while (at < d.size() && WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), d.data() + at, (DWORD)(d.size() - at), &n, nullptr) && n) at += n; }
static SOCKET dial() {
    std::string t; if (!readFile(g_data + L"\\ai_run.txt", t)) return INVALID_SOCKET; int port = atoi(t.c_str());
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons((u_short)port); SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    if (port && connect(s, (sockaddr*)&a, sizeof a) == 0) return s;
    closesocket(s); return INVALID_SOCKET;
}
// Sends one message to the window. Every JSON message in the answer goes to `got`. Returns "" or what went wrong.
static std::string forward(const std::string& path, const std::string& body, std::function<void(const std::string&)> got) {
    SOCKET s = dial(); if (s == INVALID_SOCKET) return "no connection";
    sockaddr_in a{}; int al = sizeof a; getpeername(s, (sockaddr*)&a, &al); std::string port = std::to_string(ntohs(a.sin_port)), key; { std::lock_guard<std::mutex> l(g_aiMx); aiLoad(); key = g_aiKey; }
    bool ok = sendAll(s, "POST " + path + " HTTP/1.1\r\nHost: 127.0.0.1:" + port + "\r\nAuthorization: Bearer " + key + "\r\nContent-Type: application/json\r\nAccept: application/json, text/event-stream\r\nX-Bridge: 1\r\nX-Client: " + g_client + "\r\nMcp-Session-Id: " + g_bridge + "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
    std::string b, err; char t[65536]; int n, code = 0; size_t head = std::string::npos; bool sse = false;
    while (ok && (n = recv(s, t, sizeof t, 0)) > 0) {
        b.append(t, n);
        if (head == std::string::npos) { head = b.find("\r\n\r\n"); if (head == std::string::npos) continue; code = atoi(b.c_str() + 9); sse = b.find("text/event-stream") < head; b.erase(0, head + 4); }
        size_t e; while (sse && (e = b.find('\n')) != std::string::npos) { if (b.compare(0, 6, "data: ") == 0) got(b.substr(6, e - 6)); b.erase(0, e + 1); }
    }
    closesocket(s); if (!code) return "The gg3d22d window closed the connection";
    if (sse) return ""; if (code >= 300 && (b.empty() || b[0] != '{')) return b.empty() ? "error " + std::to_string(code) : b;
    if (!b.empty()) got(b);
    return "";
}
static std::string openApp() { // makes sure a window with the connector switched on is there
    static std::mutex m; std::lock_guard<std::mutex> l(m); bool launched = false; ULONGLONG t0 = GetTickCount64(), seen = 0;
    for (;;) {
        SOCKET s = dial(); if (s != INVALID_SOCKET) { closesocket(s); return ""; }
        ULONGLONG now = GetTickCount64(); bool there = FindWindowW(L"gg3d22d", nullptr) != nullptr;
        if (there && !seen) seen = now;
        if (there && now - seen > (launched ? 12000u : 1500u)) return "AI control is switched off in gg3d22d. Ask the person to open the AI panel in the app and tick \"Allow control\".";
        if (!there && !launched) {
            launched = true; std::wstring cmd = L"\"" + selfExe() + L"\""; STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{};
            // break away, so closing the AI program does not close the window
            if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_BREAKAWAY_FROM_JOB, nullptr, nullptr, &si, &pi) && !CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return "gg3d22d could not be started";
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
        }
        if (now - t0 > 40000) return "gg3d22d did not start in time";
        Sleep(200);
    }
}
static std::string headerSafe(std::string s) { std::string o; for (char c : s) if ((unsigned char)c >= 32 && (unsigned char)c < 127 && c != '\\') o += c; return o.substr(0, 60); }
static int runBridge() {
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); g_bridge = randomHex();
    HRSRC h = FindResourceW(nullptr, MAKEINTRESOURCEW(139), MAKEINTRESOURCEW(10)); std::string def; if (h) def.assign((const char*)LockResource(LoadResource(nullptr, h)), SizeofResource(nullptr, h));
    std::string tools = jsonGet(def, "tools"), help = jsonGet(def, "instructions"), info = "{\"name\":\"gg3d22d\",\"version\":\"1.0.0\"}";
    tools.erase(std::remove_if(tools.begin(), tools.end(), [](char c) { return c == '\n' || c == '\r'; }), tools.end());
    const char* old[] = {"2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05"}; std::string now = "2026-07-28", all = "[\"2026-07-28\",\"2025-11-25\",\"2025-06-18\",\"2025-03-26\",\"2024-11-05\"]";
    std::string buf; char t[65536]; DWORD n;
    while (ReadFile(GetStdHandle(STD_INPUT_HANDLE), t, sizeof t, &n, nullptr) && n) {
        buf.append(t, n); size_t e;
        while ((e = buf.find('\n')) != std::string::npos) {
            std::string m = buf.substr(0, e); buf.erase(0, e + 1); if (m.find_first_not_of(" \r\t") == std::string::npos) continue;
            std::string id = jsonGet(m, "id"), method = unquote(jsonGet(m, "method")), params = jsonGet(m, "params"), meta = jsonGet(params, "_meta"), ver = unquote(jsonGet(meta, "io.modelcontextprotocol/protocolVersion"));
            std::string who = headerSafe(unquote(jsonGet(jsonGet(method == "initialize" ? params : meta, method == "initialize" ? "clientInfo" : "io.modelcontextprotocol/clientInfo"), "name"))); if (!who.empty()) g_client = who;
            auto result = [&](const std::string& r) { say("{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"result\":" + r + "}"); };
            auto error = [&](int c, const std::string& x) { say("{\"jsonrpc\":\"2.0\",\"id\":" + (id.empty() ? "null" : id) + ",\"error\":{\"code\":" + std::to_string(c) + "," + x + "}}"); };
            std::string extra = ver.empty() ? "" : ",\"resultType\":\"complete\",\"ttlMs\":3600000,\"cacheScope\":\"public\",\"_meta\":{\"io.modelcontextprotocol/serverInfo\":" + info + "}";
            auto hello = [&] { std::thread([] { forward("/hello", "{}", [](const std::string&) {}); }).detach(); }; // so the panel shows who is there
            if (method.empty()) { if (id.empty()) error(-32600, "\"message\":\"Invalid request\""); continue; }
            if (id.empty()) { if (method == "notifications/cancelled") std::thread([m] { forward("/mcp", m, [](const std::string&) {}); }).detach(); continue; }
            if (!ver.empty() && ver != now) { error(-32022, "\"message\":\"Unsupported protocol version\",\"data\":{\"supported\":" + all + ",\"requested\":" + jsonStr(ver) + "}"); continue; }
            if (method == "initialize") {
                std::string v = unquote(jsonGet(params, "protocolVersion")), use = old[0]; for (const char* o : old) if (v == o) use = o;
                result("{\"protocolVersion\":\"" + use + "\",\"capabilities\":{\"tools\":{}},\"serverInfo\":" + info + ",\"instructions\":" + help + "}"); hello();
            } else if (method == "server/discover") { result("{\"supportedVersions\":" + all + ",\"capabilities\":{\"tools\":{}},\"instructions\":" + help + (extra.empty() ? ",\"resultType\":\"complete\",\"ttlMs\":3600000,\"cacheScope\":\"public\"" : extra) + "}"); hello(); }
            else if (method == "ping") result("{}");
            else if (method == "tools/list") result("{\"tools\":" + tools + extra + "}");
            else if (method == "tools/call") std::thread([m, id] {
                std::string why = openApp(); bool answered = false;
                if (why.empty()) why = forward("/mcp", m, [&](const std::string& x) { if (jsonGet(x, "method").empty()) answered = true; say(x); });
                if (why.empty() && !answered) why = "The gg3d22d window was closed before this was finished";
                if (!why.empty()) say("{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"result\":{\"resultType\":\"complete\",\"isError\":true,\"content\":[{\"type\":\"text\",\"text\":" + jsonStr(why) + "}]}}");
            }).detach();
            else error(-32601, "\"message\":\"Method not found\"");
        }
    }
    return 0;
}
