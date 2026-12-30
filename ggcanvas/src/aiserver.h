// aiserver.h - the ways in for AI programs: MCP over HTTP and a plain web API inside the program, and MCP over stdin/stdout for programs
// that start their servers themselves (ggcanvas.exe --mcp), which passes everything on to the open window. Only this PC can connect.
#pragma once
#include "ai.h"
#include <mutex>
#include <condition_variable>
#include <deque>
#include <thread>
#include <memory>

static double nowMs() { return nowSec() * 1000; }
static int aiToolN() { return (int)aiTools().size(); }
static struct { bool on = false, pics = true; int port = 7430; int prov = 0; } g_ai;   // kept in ggcanvas_ai.cfg. pics: the chat may send pictures
static const char* const AI_VERSION = "1.0";

// ---- from the threads of the connections to the main thread and back ----
struct AiJob { std::string tool, who; Js args; bool taken = false, done = false, dead = false, err = false; Js out; std::string pic; double t0 = 0; };
struct AiLog { std::string who, tool, note; bool err = false; double ms = 0; };
static std::mutex g_aiM; static std::condition_variable g_aiCv; static std::deque<std::shared_ptr<AiJob>> g_aiQ; static std::deque<AiLog> g_aiLog; static int g_aiCalls = 0; static std::atomic<bool> g_aiEnd{ false }; static double g_aiLast = -1e9;

static std::shared_ptr<AiJob> aiAsk(const std::string& tool, const Js& args, const std::string& who, const std::atomic<bool>* stop = nullptr) {   // from any other thread: waits until the main thread has done it
    if (tool == "stop") { const int b = drive::busy; if (b == 1) drive::stop = true; if (b == 2) drive::stop = drive::halt = true; }   // at once, whatever is running
    auto j = std::make_shared<AiJob>(); j->tool = tool; j->args = args; j->who = who; j->t0 = nowMs(); { std::lock_guard<std::mutex> l(g_aiM); if (g_aiEnd) { j->err = true; j->out = "ggcanvas is closing"; return j; } g_aiQ.push_back(j); }
    std::unique_lock<std::mutex> l(g_aiM); while (!j->done) { g_aiCv.wait_for(l, std::chrono::milliseconds(100)); const bool late = nowMs() - j->t0 > (drive::busy == 1 ? 180000 : 60000); if (j->done || j->taken) continue; if (g_aiEnd || late || (stop && *stop)) { j->dead = j->done = j->err = true; j->out = g_aiEnd ? "ggcanvas is closing" : late ? "ggcanvas is busy: another AI is at work, or the user has a file window open or a brush on the canvas. Try again in a moment" : "Stopped by the user"; } } return j;
}
static bool aiBusy() { return U->down || A->st.on || g_pan || g_busy || U->live || sculpt::handBusy(); }   // the user has something in the hand
static void (*g_aiStopped)() = 0;   // the user pressed Esc: the chat should not simply go on with the next step
static void aiFinish(const std::shared_ptr<AiJob>& j, const Js& out, bool err, const std::string& pic, double ms) { { std::lock_guard<std::mutex> l(g_aiM); j->out = out; j->err = err; j->pic = pic; j->done = true; g_aiCalls++; g_aiLast = nowMs(); g_aiLog.push_back({ j->who, j->tool, err ? out.s : "", err, ms }); if (g_aiLog.size() > 200) g_aiLog.pop_front(); } g_aiCv.notify_all(); }
static void aiRun(const std::shared_ptr<AiJob>& j) {
    const double a = nowMs(); Js out; bool err = false; std::string pic; try { out = aiCall(j->tool, j->args, j->who); pic = g_aiPic; } catch (AiErr& e) { err = true; out = Js(e.s); } catch (std::exception& e) { err = true; out = Js(std::string("Something went wrong inside: ") + e.what()); } g_aiPic.clear();
    if (err) { drive::note(2, aiPlain(out.s).substr(0, 400)); if (out.s.find("Stopped by the user") != std::string::npos && g_aiStopped && j->who == "Chat") g_aiStopped(); } aiFinish(j, out, err, pic, nowMs() - a); }
// While a long job runs, somebody may look at it, talk about it or stop it. Everything else has to wait until it is over.
static void aiLive() {
    static bool in = false; if (in || drive::busy != 2) return; in = true; for (int i = 0; i < 4; i++) { std::shared_ptr<AiJob> j; { std::lock_guard<std::mutex> l(g_aiM); while (!g_aiQ.empty() && g_aiQ.front()->dead) g_aiQ.pop_front(); if (g_aiQ.empty()) break; j = g_aiQ.front(); g_aiQ.pop_front(); j->taken = true; } const AiTool* t = aiTool(j->tool); if (t && (t->flags & AI_LIVE)) aiRun(j); else aiFinish(j, Js("A long job is running, like a video or an example being made. state tells how far it is, look shows it, stop ends it"), true, "", 0); } in = false; }
static void aiPoll() {   // main thread, every turn of the loop
    const double t = nowMs(); for (;;) {
        std::shared_ptr<AiJob> j; { std::lock_guard<std::mutex> l(g_aiM); while (!g_aiQ.empty() && g_aiQ.front()->dead) g_aiQ.pop_front(); if (g_aiQ.empty()) return; j = g_aiQ.front(); if (aiBusy()) return; /* never in the middle of what the user is doing */ g_aiQ.pop_front(); j->taken = true; }
        aiRun(j); if (nowMs() - t > 40 || !g_run) return;
    }
}

// ---- MCP ----
typedef std::function<Js(const std::string&, const Js&, const std::string&)> AiForward;   // runs tools/call and gives back its result
static const char* const MCP_NOW = "2026-07-28"; static const char* const MCP_OLD[] = { "2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05" };
static bool mcpOld(const std::string& v) { for (auto q : MCP_OLD) if (v == q) return true; return false; }
static Js mcpTools() {
    Js l = jArr(); for (int i = 0; i <= aiToolN(); i++) { const AiTool* t = i < aiToolN() ? &aiTools()[i] : nullptr; Js q = jObj(); q.set("name", t ? t->name : "batch").set("title", t ? t->title : "Several at once").set("description", t ? t->about : BATCH_ABOUT).set("inputSchema", t ? aiSchema(*t) : aiBatchSchema()); Js a = jObj(); const bool ro = t && (t->flags & AI_READ); a.set("readOnlyHint", ro).set("destructiveHint", !ro && (!t || (t->flags & AI_KILL))).set("openWorldHint", false); q.set("annotations", a); l.add(q); } return l;
}
static Js mcpResult(const AiJob& j) { Js c = jArr(); c.add(jObj().set("type", "text").set("text", j.out.is(Js::STR) ? j.out.s : jText(j.out))); if (!j.pic.empty()) c.add(jObj().set("type", "image").set("data", j.pic).set("mimeType", "image/jpeg")); return jObj().set("content", c).set("isError", j.err); }
static Js mcpError(const Js& id, int code, const std::string& s) { return jObj().set("jsonrpc", "2.0").set("id", id).set("error", jObj().set("code", code).set("message", s)); }
static Js mcpServer() { return jObj().set("name", "ggcanvas").set("title", "ggcanvas, painting and sculpting").set("version", AI_VERSION); }
static std::string clientName(const Js& c) { std::string s = c.at("title").str(c.at("name").str()); return s.substr(0, 40); }
// One message. False: nothing to answer. The newest MCP has no handshake, everything older starts with initialize; both work
static bool mcpOne(const Js& m, std::string& who, const AiForward& run, Js& out) {
    const Js id = m.at("id"); if (!m.is(Js::OBJ)) { out = mcpError(Js(), -32600, "Not a JSON-RPC message"); return true; } if (!m.at("method").is(Js::STR)) { if (m.find("result") || m.find("error")) return false; out = mcpError(id, -32600, "The method is missing"); return true; } const std::string& f = m.at("method").s; if (!m.find("id")) return false; const Js& p = m.at("params"); const Js& meta = p.at("_meta"); const std::string v = meta.at("io.modelcontextprotocol/protocolVersion").str(); const bool now = !v.empty() || f == "server/discover"; if (const Js* c = meta.find("io.modelcontextprotocol/clientInfo")) { const std::string n = clientName(*c); if (!n.empty()) who = n; }
    if (!v.empty() && v != MCP_NOW && !mcpOld(v)) { Js s = jArr(); s.add(MCP_NOW); for (auto q : MCP_OLD) s.add(q); out = mcpError(id, -32022, "Unsupported protocol version"); Js e = out.at("error"); e.set("data", jObj().set("supported", s).set("requested", v)); out.set("error", e); return true; }
    Js r = jObj(); auto done = [&](bool cache) { if (now) { r.set("resultType", "complete"); if (cache) r.set("ttlMs", 3600000).set("cacheScope", "public"); r.set("_meta", jObj().set("io.modelcontextprotocol/serverInfo", mcpServer())); } out = jObj().set("jsonrpc", "2.0").set("id", id).set("result", r); return true; };
    if (f == "initialize") { const std::string want = p.at("protocolVersion").str(); const std::string n = clientName(p.at("clientInfo")); if (!n.empty()) who = n; r.set("protocolVersion", mcpOld(want) ? want : MCP_OLD[0]).set("capabilities", jObj().set("tools", jObj())).set("serverInfo", mcpServer()).set("instructions", AI_HELP); return done(false); }
    if (f == "server/discover") { Js s = jArr(); s.add(MCP_NOW); for (auto q : MCP_OLD) s.add(q); r.set("supportedVersions", s).set("capabilities", jObj().set("tools", jObj())).set("instructions", AI_HELP); return done(true); }
    if (f == "ping") return done(false); if (f == "tools/list") { r.set("tools", mcpTools()); return done(true); }
    if (f == "tools/call") { const std::string t = p.at("name").str(); if (!aiTool(t) && t != "batch") { out = mcpError(id, -32602, "Unknown tool: " + t); return true; } r = run(t, p.at("arguments"), who); return done(false); }
    out = mcpError(id, -32601, "Method not found: " + f); return true;
}
static std::string mcpText(const std::string& in, std::string& who, const AiForward& run) {   // a whole message or a list of them. Empty: no answer
    Js m, o; if (!jParse(in, m)) return jText(mcpError(Js(), -32700, "This is not valid JSON")); if (!m.is(Js::ARR)) return mcpOne(m, who, run, o) ? jText(o) : ""; if (m.a.empty() || m.size() > 100) return jText(mcpError(Js(), -32600, "Empty or too long")); Js l = jArr(); for (auto& q : m.a) if (mcpOne(q, who, run, o)) l.add(o); return l.size() ? jText(l) : "";
}

// ---- HTTP ----
struct Http { std::string method, path, body; std::vector<std::pair<std::string, std::string>> head; std::string get(const char* k) const { for (auto& h : head) if (h.first == k) return h.second; return ""; } bool has(const char* k) const { for (auto& h : head) if (h.first == k) return true; return false; } };
static std::string trimS(const std::string& s) { size_t a = 0, b = s.size(); while (a < b && (u8)s[a] <= 32) a++; while (b > a && (u8)s[b - 1] <= 32) b--; return s.substr(a, b - a); }
static bool sendAll(SOCKET s, const std::string& d) { for (size_t i = 0; i < d.size();) { const int n = send(s, d.data() + i, (int)std::min<size_t>(d.size() - i, 1 << 20), 0); if (n <= 0) return false; i += n; } return true; }
static int readHttp(SOCKET s, Http& h, bool answer = false) {   // 0 or the status of an error. answer: we are the client here, and path becomes the status
    std::string b; char t[16384]; size_t e; const size_t MOST = 32u << 20; auto more = [&]() { const int n = recv(s, t, sizeof t, 0); if (n <= 0) return false; b.append(t, n); return true; }; while ((e = b.find("\r\n\r\n")) == std::string::npos) { if (b.size() > 65536) return 431; if (!more()) return -1; }
    const std::string hd = b.substr(0, e); b.erase(0, e + 4); size_t p = hd.find("\r\n"); const std::string first = hd.substr(0, p); { const size_t x = first.find(' '), y = first.find(' ', x + 1); if (x == std::string::npos) return 400; h.method = first.substr(0, x); h.path = first.substr(x + 1, y == std::string::npos ? y : y - x - 1); } while (p != std::string::npos) { const size_t q = hd.find("\r\n", p + 2); const std::string l = hd.substr(p + 2, q == std::string::npos ? q : q - p - 2); const size_t c = l.find(':'); if (c != std::string::npos) h.head.push_back({ aiLow(trimS(l.substr(0, c))), trimS(l.substr(c + 1)) }); p = q; }
    if (!answer && aiLow(h.get("expect")).find("100-continue") != std::string::npos) sendAll(s, "HTTP/1.1 100 Continue\r\n\r\n");
    if (aiLow(h.get("transfer-encoding")).find("chunked") != std::string::npos) { for (;;) { size_t l; while ((l = b.find("\r\n")) == std::string::npos) { if (b.size() > 100) return 400; if (!more()) return -1; } char* end; const unsigned long n = strtoul(b.c_str(), &end, 16); if (end == b.c_str()) return 400; b.erase(0, l + 2); if (!n) return 0; if (n > MOST || h.body.size() + n > MOST) return 413; while (b.size() < n + 2) if (!more()) return -1; h.body.append(b, 0, n); b.erase(0, n + 2); } }
    if (!h.has("content-length")) { if (answer) { while (b.size() < MOST && more()) {} h.body = b; } return 0; } const std::string cl = h.get("content-length"); if (cl.empty() || cl.size() > 9 || cl.find_first_not_of("0123456789") != std::string::npos) return 400; const size_t n = (size_t)atol(cl.c_str()); if (n > MOST) return 413; while (b.size() < n) if (!more()) return -1; h.body = b.substr(0, n); return 0;
}
static bool localHost(std::string h) { h = aiLow(h); if (!h.empty() && h[0] == '[') return h.compare(0, 5, "[::1]") == 0 && (h.size() == 5 || h[5] == ':'); h = h.substr(0, h.find(':')); return h == "127.0.0.1" || h == "localhost"; }
static bool localOrigin(const std::string& o) { for (const char* p : { "http://", "https://" }) if (o.compare(0, strlen(p), p) == 0) return localHost(o.substr(strlen(p))); return false; }
static const char* const API_ABOUT = "ggcanvas\n\nMCP: POST /mcp\nPlain JSON: GET /api/tools lists the tools, POST /api/<tool> with the arguments as a JSON object runs one.\nGET /api/openai-tools is the same list the way chat/completions wants it, GET /api/guide tells how to paint and sculpt with them.\n";
static Js openaiTools(bool pics) { Js l = jArr(); for (int i = 0; i <= aiToolN(); i++) { const AiTool* t = i < aiToolN() ? &aiTools()[i] : nullptr; if (!pics && t && (t->flags & AI_PIC)) continue; l.add(jObj().set("type", "function").set("function", jObj().set("name", t ? t->name : "batch").set("description", t ? t->about : BATCH_ABOUT).set("parameters", t ? aiSchema(*t) : aiBatchSchema()))); } return l; }
static std::string httpAnswer(const Http& h) {   // the whole answer. Runs on the thread of the connection
    std::string cors; const std::string from = h.get("origin"); auto put = [&](int code, const std::string& body, const char* type = "application/json") { const char* w = code == 200 ? "OK" : code == 202 ? "Accepted" : code == 204 ? "No Content" : code == 400 ? "Bad Request" : code == 403 ? "Forbidden" : code == 404 ? "Not Found" : code == 405 ? "Method Not Allowed" : "Error"; return "HTTP/1.1 " + std::to_string(code) + " " + w + "\r\n" + cors + (code == 405 ? "Allow: POST\r\n" : "") + "Content-Type: " + type + "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n" + body; }; auto bad = [&](int code, const std::string& s) { return put(code, jText(jObj().set("error", s))); };
    if (!localHost(h.get("host"))) return bad(403, "Only programs on this PC may connect"); if (h.has("origin")) { if (!localOrigin(from)) return bad(403, "Websites may not connect"); cors = "Access-Control-Allow-Origin: " + from + "\r\nVary: Origin\r\n"; }   // a page in the browser can reach this PC too, so it has to be turned away
    const std::string path = h.path.substr(0, h.path.find('?')); if (h.method == "OPTIONS") { cors += "Access-Control-Allow-Methods: GET, POST\r\nAccess-Control-Allow-Headers: Content-Type, Accept, Authorization, MCP-Protocol-Version, Mcp-Method, Mcp-Name, Mcp-Session-Id\r\n"; return put(204, ""); }
    std::string who = h.get("x-ggcanvas-client").substr(0, 40); const AiForward run = [](const std::string& t, const Js& a, const std::string& w) { return mcpResult(*aiAsk(t, a, w)); };
    if (path == "/mcp") {
        if (h.method != "POST") return bad(405, "MCP takes POST here"); if (who.empty()) { who = h.get("user-agent"); who = who.substr(0, std::min<size_t>(40, who.find_first_of("/ "))); if (who.empty()) who = "MCP"; } const std::string v = h.get("mcp-protocol-version"); if (!v.empty() && v != MCP_NOW && !mcpOld(v)) { Js id, m; if (jParse(h.body, m)) id = m.at("id"); Js s = jArr(); s.add(MCP_NOW); for (auto q : MCP_OLD) s.add(q); return put(400, jText(jObj().set("jsonrpc", "2.0").set("id", id).set("error", jObj().set("code", -32022).set("message", "Unsupported protocol version").set("data", jObj().set("supported", s).set("requested", v))))); }
        Js m; if (!jParse(h.body, m)) return put(400, jText(mcpError(Js(), -32700, "This is not valid JSON"))); if (v == MCP_NOW && m.is(Js::OBJ)) { const std::string f = m.at("method").str(), n = m.at("params").at("name").str(); if (h.get("mcp-method") != f || (f == "tools/call" && h.get("mcp-name") != n)) return put(400, jText(mcpError(m.at("id"), -32020, "The Mcp-Method and Mcp-Name headers have to match the message"))); }
        const std::string r = mcpText(h.body, who, run); if (r.empty()) return put(202, ""); if (v == MCP_NOW && r.find("\"code\":-32601") != std::string::npos && m.is(Js::OBJ) && !m.at("method").str().empty() && r.size() < 600) return put(404, r); return put(200, r);
    }
    if (path == "/" || path == "/api") return put(200, API_ABOUT, "text/plain; charset=utf-8"); if (path == "/api/guide") return put(200, AI_HELP, "text/plain; charset=utf-8"); if (path == "/api/tools") return put(200, jText(jObj().set("tools", mcpTools()))); if (path == "/api/openai-tools") return put(200, jText(openaiTools(true)));
    if (path.compare(0, 5, "/api/") == 0) { const std::string t = path.substr(5); if (!aiTool(t) && t != "batch") return bad(404, "There is no tool \"" + t + "\". GET /api/tools lists them"); if (h.method != "POST") return bad(405, "Tools take POST"); Js a; if (!trimS(h.body).empty() && !jParse(h.body, a)) return bad(400, "The body is not valid JSON"); const auto j = aiAsk(t, a, who.empty() ? "API" : who); if (j->err) return bad(400, j->out.str()); Js r = j->out; if (!j->pic.empty()) r.set("jpeg_base64", j->pic); return put(200, jText(r)); }
    return bad(404, "Nothing here. GET / tells what there is");
}

static SOCKET g_aiSock = INVALID_SOCKET; static std::thread g_aiThread; static std::atomic<int> g_aiConns{ 0 }; static std::atomic<bool> g_aiRun{ false }; static std::string g_aiErr;
static bool wsaUp() { static const bool ok = [] { WSADATA d; return WSAStartup(MAKEWORD(2, 2), &d) == 0; }(); return ok; }
static void aiConn(SOCKET s) {
    DWORD ms = 20000; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&ms, sizeof ms); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char*)&ms, sizeof ms); try { Http h; const int e = readHttp(s, h); if (e >= 0) sendAll(s, e ? "HTTP/1.1 " + std::to_string(e) + " Error\r\nContent-Length: 0\r\nConnection: close\r\n\r\n" : httpAnswer(h)); } catch (...) {}
    shutdown(s, SD_SEND); ms = 500; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&ms, sizeof ms); char t[512]; for (int i = 0; i < 20 && recv(s, t, sizeof t, 0) > 0; i++) {} closesocket(s); g_aiConns--;
}
static bool aiServe() {   // starts listening. False: see g_aiErr
    if (g_aiRun) return true; g_aiErr.clear(); if (!wsaUp()) { g_aiErr = "Windows has no network"; return false; } const SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (s == INVALID_SOCKET) { g_aiErr = "Windows gave no socket"; return false; } BOOL one = TRUE; setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&one, sizeof one); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons((u16)g_ai.port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // this PC only, never the network
    if (bind(s, (sockaddr*)&a, sizeof a) || listen(s, 16)) { closesocket(s); g_aiErr = "Port " + std::to_string(g_ai.port) + " is taken, by another ggcanvas or another program"; return false; } SetHandleInformation((HANDLE)s, HANDLE_FLAG_INHERIT, 0); g_aiSock = s; g_aiRun = true;
    g_aiThread = std::thread([s] { while (g_aiRun) { const SOCKET c = accept(s, 0, 0); if (c == INVALID_SOCKET) { if (!g_aiRun) break; Sleep(20); continue; } if (g_aiConns >= 24) { closesocket(c); continue; } SetHandleInformation((HANDLE)c, HANDLE_FLAG_INHERIT, 0); g_aiConns++; std::thread(aiConn, c).detach(); } }); return true;
}
static void aiUnserve() { if (!g_aiRun) return; g_aiRun = false; closesocket(g_aiSock); g_aiSock = INVALID_SOCKET; if (g_aiThread.joinable()) g_aiThread.join(); }
static void aiStop() { { std::lock_guard<std::mutex> l(g_aiM); g_aiEnd = true; } g_aiCv.notify_all(); drive::stop = drive::halt = true; aiUnserve(); for (int i = 0; i < 100 && g_aiConns > 0; i++) Sleep(10); }

// ---- MCP over a pipe: started by the AI program itself ----
static int askLocal(int port, const std::string& path, const std::string& body, const std::string& who, Http& out) {   // 0: nobody there, otherwise the status
    if (!wsaUp()) return 0; const SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (s == INVALID_SOCKET) return 0; sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons((u16)port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); if (connect(s, (sockaddr*)&a, sizeof a)) { closesocket(s); return 0; } DWORD ms = 900000; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&ms, sizeof ms); std::string w; for (char c : who) if (c >= 32 && c < 127) w += c;
    const bool ok = sendAll(s, "POST " + path + " HTTP/1.1\r\nHost: 127.0.0.1:" + std::to_string(port) + "\r\nContent-Type: application/json\r\nX-Ggcanvas-Client: " + w + "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body); const int e = ok ? readHttp(s, out, true) : -1; closesocket(s); return e ? 0 : std::max(1, atoi(out.path.c_str()));
}
static std::string exePath() { wchar_t b[2048]; const DWORD n = GetModuleFileNameW(0, b, 2048); return narrow(std::wstring(b, n)); }
static Js bridgeCall(int port, const std::string& tool, const Js& args, const std::string& who) {
    auto fail = [](const std::string& s) { return jObj().set("content", jArr().add(jObj().set("type", "text").set("text", s))).set("isError", true); }; const std::string body = jText(jObj().set("jsonrpc", "2.0").set("id", 1).set("method", "tools/call").set("params", jObj().set("name", tool).set("arguments", args))); Http h; int st = askLocal(port, "/mcp", body, who, h);
    if (!st) {   // nobody answers: open the program, unless one is open and does not want visitors
        if (FindWindowW(L"ggcanvas", 0)) return fail("ggcanvas is open, but it does not let AI programs connect. Ask the user to press the AI button at the top and switch \"Let AI programs connect\" on."); const std::string x = exePath(); std::wstring c = widen("\"" + x + "\" --ai --port=" + std::to_string(port)); STARTUPINFOW si = { sizeof si }; PROCESS_INFORMATION pi = {}; if (!CreateProcessW(0, &c[0], 0, 0, FALSE, DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, 0, widen(x.substr(0, x.find_last_of('\\'))).c_str(), &si, &pi)) return fail("ggcanvas could not be started"); CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
        for (int i = 0; i < 100 && !st; i++) { Sleep(300); h = Http(); st = askLocal(port, "/mcp", body, who, h); } if (!st) return fail("ggcanvas was started but does not answer yet. Try again in a moment.");
    }
    Js r; if (!jParse(h.body, r)) return fail("The port " + std::to_string(port) + " belongs to another program, not to ggcanvas"); if (const Js* q = r.find("result")) return *q; return fail(r.at("error").at("message").str("ggcanvas gave no answer"));
}
static int runMcp(int port) {   // reads one message per line until the program closes the pipe
    const HANDLE in = GetStdHandle(STD_INPUT_HANDLE), out = GetStdHandle(STD_OUTPUT_HANDLE); if (!in || in == INVALID_HANDLE_VALUE || !out || out == INVALID_HANDLE_VALUE) { MessageBoxA(0, "--mcp is for AI programs, they start ggcanvas this way by themselves.\n\nThe AI button in ggcanvas shows how to set them up.", "ggcanvas", MB_ICONINFORMATION); return 1; } std::string b, who = "MCP"; char t[65536]; DWORD n; const AiForward run = [port](const std::string& tool, const Js& a, const std::string& w) { return bridgeCall(port, tool, a, w); };
    while (ReadFile(in, t, sizeof t, &n, 0) && n) { b.append(t, n); if (b.size() > (64u << 20)) return 1; size_t p = 0, e; while ((e = b.find('\n', p)) != std::string::npos) { const std::string l = trimS(b.substr(p, e - p)); p = e + 1; if (l.empty()) continue; std::string r = mcpText(l, who, run); if (r.empty()) continue; r += '\n'; for (size_t i = 0; i < r.size();) { DWORD w = 0; if (!WriteFile(out, r.data() + i, (DWORD)std::min<size_t>(r.size() - i, 65536), &w, 0) || !w) return 0; i += w; } } b.erase(0, p); } return 0;
}
