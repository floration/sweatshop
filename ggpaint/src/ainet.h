#pragma once
// The AI connector's network side (usbTypeF: "an mcp ai server connector ... desktop frontier programs, local models, and api").
//   http://127.0.0.1:PORT/mcp        MCP over Streamable HTTP: the 2026-07-28 revision and the older initialize ones
//   http://127.0.0.1:PORT/api/TOOL   the same tools as plain JSON POSTs, for local models and scripts
//   ggpaint.exe --mcp                MCP over stdin / stdout for desktop programs: a bridge to the open window
// Only this PC can reach it (127.0.0.1), every request needs the key, and web pages (anything with an Origin) are refused.
// Requests become AiJobs; ai.h carries them out on the main thread, step by step, where you can watch.
#include "json.h"
#include "platform.h"
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET AiSock;
static const AiSock AI_NOSOCK = INVALID_SOCKET;
static void aiCloseSock(AiSock s) { closesocket(s); }
static void aiNetInit() { static bool done = false; if (!done) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); done = true; } }
static void aiSockTimeout(AiSock s, int ms) { DWORD t = (DWORD)ms; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&t, sizeof t); t = 20000; setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char*)&t, sizeof t); }
#else
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>
typedef int AiSock;
static const AiSock AI_NOSOCK = -1;
static void aiCloseSock(AiSock s) { close(s); }
static void aiNetInit() { signal(SIGPIPE, SIG_IGN); }
static void aiSockTimeout(AiSock s, int ms) { timeval t = { ms / 1000, (ms % 1000) * 1000 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t); t.tv_sec = 20; t.tv_usec = 0; setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t); }
#endif

static const char* AI_VERSION = "1.0.0";
static const char* AI_MCP_NEW = "2026-07-28";                                                                   // per-request _meta, no handshake
static const char* const AI_MCP_OLD[] = { "2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05" };             // the initialize handshake

// ---------------------------------------------------------------- jobs ----------------------------------------------------------------
struct AiEvent { int step = 0, total = 0; std::string msg; };
struct AiResult { bool err = false; std::string text; std::vector<u8> png; };
struct AiJob {
    std::string tool, client, reqId; JV args;
    std::mutex m; std::condition_variable cv; std::vector<AiEvent> ev; bool done = false; AiResult res;   // guarded by m
    std::atomic<bool> cancel{ false };
};
typedef std::shared_ptr<AiJob> AiJobP;
static std::mutex g_aiQm; static std::deque<AiJobP> g_aiQ; static std::vector<AiJobP> g_aiLive;   // waiting for the main thread; every one not answered yet
static std::atomic<bool> g_aiStopNet{ false }; static std::atomic<int> g_aiConns{ 0 };

static void aiFinishJob(const AiJobP& j, const AiResult& r) { { std::lock_guard<std::mutex> l(j->m); if (j->done) return; j->res = r; j->done = true; } j->cv.notify_all(); }
static void aiJobEvent(const AiJobP& j, int step, int total, const std::string& msg) { { std::lock_guard<std::mutex> l(j->m); AiEvent e; e.step = step; e.total = total; e.msg = msg; j->ev.push_back(e); } j->cv.notify_all(); }
// from a network thread: hand the job to the main thread and wait, passing its steps on as they happen
static AiResult aiRunJob(const AiJobP& j, const std::function<void(const AiEvent&)>& onStep, const std::function<bool()>& gone) {
    { std::lock_guard<std::mutex> l(g_aiQm); g_aiQ.push_back(j); g_aiLive.push_back(j); }
    size_t sent = 0; AiResult r;
    for (;;) {
        std::vector<AiEvent> news; bool done;
        {
            std::unique_lock<std::mutex> l(j->m);
            j->cv.wait_for(l, std::chrono::milliseconds(200), [&]() { return j->done || j->ev.size() > sent; });
            news.assign(j->ev.begin() + sent, j->ev.end()); sent = j->ev.size(); done = j->done; if (done) r = j->res;
        }
        if (onStep) for (auto& e : news) onStep(e);
        if (done) break;
        if (g_aiStopNet) { j->cancel = true; r.err = true; r.text = "GGPaint's AI connector was switched off."; break; }
        if (gone && gone()) j->cancel = true;   // the caller hung up: the main thread stops it at the next frame and answers
    }
    std::lock_guard<std::mutex> l(g_aiQm); g_aiLive.erase(std::remove(g_aiLive.begin(), g_aiLive.end(), j), g_aiLive.end());
    return r;
}
static void aiCancelRequest(const std::string& client, const std::string& reqId) {
    std::lock_guard<std::mutex> l(g_aiQm); for (auto& j : g_aiLive) if (j->reqId == reqId && j->client == client) j->cancel = true;
}

// ---------------------------------------------------------------- the tools' descriptions (carried out in ai.h) ----------------------------------------------------------------
struct AiToolDef { const char *name, *title, *desc, *schema; bool readOnly; };
static const std::vector<AiToolDef>& aiToolDefs();   // ai.h
static const char* AI_INSTRUCTIONS =
    "GGPaint is a paint program that is open on the user's screen: they watch every step you take. Canvas coordinates are pixels, "
    "(0,0) is the top left corner, x goes right and y goes down. Start with get_state, look at the picture with look, and work in small batches: "
    "draw takes many strokes at once and each stroke can bring its own tool, colors, size, pattern and shader. Look again after every few calls and fix what is off. "
    "Shaders are animated paints (fire, waves, rainbow...) that stay alive in the picture. Use reference to learn the tools, options, patterns, shaders and fonts. "
    "Prefer a new layer over painting on the user's work, and undo your own mistakes. Anything without its own tool can be done with ui_elements + click_ui, mouse and keyboard, "
    "the way a person would. Use say to tell the user what you are doing. If the user presses Stop, stop and ask them.";
static JV aiToolSchema(const AiToolDef& d) { JV s; if (!jsonParse(d.schema, s)) LOG("ai: bad schema for %s", d.name); return s; }
static const AiToolDef* aiFindTool(const std::string& n) { for (auto& d : aiToolDefs()) if (n == d.name) return &d; return 0; }
static JV aiServerInfo() { return JV::obj().set("name", "ggpaint").set("title", "GGPaint").set("version", AI_VERSION); }

// ---------------------------------------------------------------- MCP: one JSON-RPC message in, at most one out ----------------------------------------------------------------
struct HttpReq { std::string method, path, query, body; std::map<std::string, std::string> h; std::string head(const char* k) const { auto i = h.find(k); return i == h.end() ? std::string() : i->second; } };
struct McpCtx {
    std::string client = "AI program";
    const HttpReq* rq = 0;                     // over HTTP: the headers to check
    std::function<AiResult(const std::string& tool, const JV& args, const JV& token, const std::string& reqId)> call;
    std::function<void(const std::string&)> named;       // initialize told us who it is
    std::function<void(const std::string&)> cancelled;   // notifications/cancelled for this request id
};
static JV mcpErr(const JV& id, int code, const std::string& msg, const JV& data = JV()) {
    JV e = JV::obj().set("code", code).set("message", msg); if (data.t != JV::NUL) e.set("data", data);
    return JV::obj().set("jsonrpc", "2.0").set("id", id).set("error", e);
}
static JV mcpVersions() { JV v = JV::arr(); v.push(AI_MCP_NEW); for (auto s : AI_MCP_OLD) v.push(s); return v; }
// header values that aren't plain ASCII come as =?base64?...?=
static std::string mcpHeadVal(const std::string& v) {
    if (v.size() > 11 && v.compare(0, 9, "=?base64?") == 0 && v.compare(v.size() - 2, 2, "?=") == 0) { std::vector<u8> d; if (unbase64(v.substr(9, v.size() - 11), d)) return std::string(d.begin(), d.end()); }
    return v;
}
static std::string aiCleanName(const std::string& s) { std::string o; for (char c : s) if ((u8)c >= 32 && (u8)c < 127) o += c; if (o.size() > 32) o.resize(32); return o; }
// false: it was a notification, nothing to answer. http: the status that goes with the answer
static bool mcpHandle(const JV& q, McpCtx& c, JV& out, int& http) {
    http = 200; const JV& id = q["id"]; const std::string method = q["method"].str(); const JV& P = q["params"]; const JV& meta = P["_meta"];
    if (q.t != JV::OBJ || q["jsonrpc"].str() != "2.0" || (method.empty() && !q.has("result") && !q.has("error"))) { http = 400; out = mcpErr(JV(), -32600, "Not a JSON-RPC 2.0 request"); return true; }
    if (!q.has("id") || method.empty()) {
        if (method == "notifications/cancelled" && c.cancelled) c.cancelled(P["requestId"].dump());
        return false;
    }
    const JV& ver = meta["io.modelcontextprotocol/protocolVersion"];
    const bool modern = ver.t != JV::NUL || method == "server/discover" || (c.rq && c.rq->head("mcp-protocol-version") == AI_MCP_NEW);
    if (modern) {
        if (!ver.isStr()) { http = 400; out = mcpErr(id, -32602, "Missing _meta field io.modelcontextprotocol/protocolVersion"); return true; }
        if (ver.s != AI_MCP_NEW) { http = 400; out = mcpErr(id, -32022, "Unsupported protocol version", JV::obj().set("supported", mcpVersions()).set("requested", ver.s)); return true; }
        if (meta["io.modelcontextprotocol/clientCapabilities"].t != JV::OBJ) { http = 400; out = mcpErr(id, -32602, "Missing _meta field io.modelcontextprotocol/clientCapabilities"); return true; }
        if (c.rq) {
            std::string bad;
            if (c.rq->head("mcp-protocol-version") != ver.s) bad = "MCP-Protocol-Version"; else if (c.rq->head("mcp-method") != method) bad = "Mcp-Method";
            else if (method == "tools/call" && mcpHeadVal(c.rq->head("mcp-name")) != P["name"].str()) bad = "Mcp-Name";
            if (!bad.empty()) { http = 400; out = mcpErr(id, -32020, "The " + bad + " header is missing or doesn't match the request"); return true; }
        }
        std::string n = aiCleanName(meta["io.modelcontextprotocol/clientInfo"]["name"].str()); if (!n.empty()) c.client = n;
    }
    JV r = JV::obj();
    if (method == "initialize") {
        std::string n = aiCleanName(P["clientInfo"]["title"].str()); if (n.empty()) n = aiCleanName(P["clientInfo"]["name"].str()); if (!n.empty()) { c.client = n; if (c.named) c.named(n); }
        std::string v = AI_MCP_OLD[0]; for (auto s : AI_MCP_OLD) if (P["protocolVersion"].str() == s) v = s;
        r.set("protocolVersion", v).set("capabilities", JV::obj().set("tools", JV::obj())).set("serverInfo", aiServerInfo()).set("instructions", AI_INSTRUCTIONS);
    } else if (method == "server/discover") {
        r.set("supportedVersions", mcpVersions()).set("capabilities", JV::obj().set("tools", JV::obj())).set("instructions", AI_INSTRUCTIONS).set("ttlMs", 3600000).set("cacheScope", "public");
    } else if (method == "ping") {
    } else if (method == "tools/list") {
        JV L = JV::arr();
        for (auto& d : aiToolDefs()) L.push(JV::obj().set("name", d.name).set("title", d.title).set("description", d.desc).set("inputSchema", aiToolSchema(d))
            .set("annotations", JV::obj().set("title", d.title).set("readOnlyHint", d.readOnly).set("openWorldHint", false)));
        r.set("tools", L); if (modern) r.set("ttlMs", 3600000).set("cacheScope", "public");
    } else if (method == "tools/call") {
        const std::string name = P["name"].str();
        if (!aiFindTool(name)) { http = modern ? 400 : 200; out = mcpErr(id, -32602, "Unknown tool: " + name); return true; }
        const JV& args = P["arguments"];
        if (args.t != JV::NUL && args.t != JV::OBJ) { http = modern ? 400 : 200; out = mcpErr(id, -32602, "arguments must be an object"); return true; }
        AiResult a = c.call(name, args.t == JV::OBJ ? args : JV::obj(), meta["progressToken"], id.dump());
        JV content = JV::arr(); content.push(JV::obj().set("type", "text").set("text", a.text));
        if (!a.png.empty()) content.push(JV::obj().set("type", "image").set("data", base64(a.png.data(), a.png.size())).set("mimeType", "image/png"));
        r.set("content", content).set("isError", a.err);
    } else { http = modern ? 404 : 200; out = mcpErr(id, -32601, "Method not found: " + method); return true; }
    if (modern) { r.set("resultType", "complete"); r.set("_meta", JV::obj().set("io.modelcontextprotocol/serverInfo", aiServerInfo())); }
    out = JV::obj().set("jsonrpc", "2.0").set("id", id).set("result", r);
    return true;
}
static JV mcpProgress(const JV& token, const AiEvent& e, int n) {
    JV p = JV::obj().set("progressToken", token).set("progress", n); if (e.total >= n) p.set("total", e.total);
    return JV::obj().set("jsonrpc", "2.0").set("method", "notifications/progress").set("params", p.set("message", e.msg));
}

// ---------------------------------------------------------------- HTTP ----------------------------------------------------------------
static bool aiSendAll(AiSock s, const std::string& d) { size_t i = 0; while (i < d.size()) { int n = (int)send(s, d.data() + i, (int)tmin(d.size() - i, (size_t)1 << 20), 0); if (n <= 0) return false; i += (size_t)n; } return true; }
static bool aiHungUp(AiSock s) {   // the other end closed the connection
    fd_set f; FD_ZERO(&f); FD_SET(s, &f); timeval t = { 0, 0 };
    if (select((int)s + 1, &f, 0, 0, &t) <= 0) return false;
    char c; return recv(s, &c, 1, MSG_PEEK) <= 0;
}
struct HttpConn {
    AiSock s; std::string in;
    bool more() { char b[16384]; int n = (int)recv(s, b, sizeof b, 0); if (n <= 0) return false; in.append(b, (size_t)n); return true; }
    bool line(std::string& l) { size_t p; while ((p = in.find("\r\n")) == std::string::npos) if (in.size() > 65536 || !more()) return false; l = in.substr(0, p); in.erase(0, p + 2); return true; }
    bool take(size_t n, std::string& o) { while (in.size() < n) if (!more()) return false; o.append(in, 0, n); in.erase(0, n); return true; }
};
static const size_t AI_MAX_BODY = (size_t)16 << 20;
// bad: an HTTP status to answer with before hanging up (0 = just hang up)
static bool httpRead(HttpConn& c, HttpReq& r, int& bad) {
    std::string l; bad = 0; if (!c.line(l)) return false;
    size_t a = l.find(' '), b = l.rfind(' '); if (a == std::string::npos || b <= a) { bad = 400; return false; }
    r.method = l.substr(0, a); r.path = l.substr(a + 1, b - a - 1);
    size_t q = r.path.find('?'); if (q != std::string::npos) { r.query = r.path.substr(q + 1); r.path.resize(q); }
    for (int n = 0;; n++) {
        if (n > 100) { bad = 431; return false; }
        if (!c.line(l)) return false;
        if (l.empty()) break;
        size_t k = l.find(':'); if (k == std::string::npos) { bad = 400; return false; }
        std::string v = l.substr(k + 1); while (!v.empty() && (v[0] == ' ' || v[0] == '\t')) v.erase(0, 1); while (!v.empty() && (v.back() == ' ' || v.back() == '\t')) v.pop_back();
        r.h[lowerStr(l.substr(0, k))] = v;
    }
    if (lowerStr(r.head("expect")) == "100-continue") aiSendAll(c.s, "HTTP/1.1 100 Continue\r\n\r\n");
    if (lowerStr(r.head("transfer-encoding")).find("chunked") != std::string::npos) {
        for (;;) {
            if (!c.line(l)) return false;
            size_t n = (size_t)strtoul(l.c_str(), 0, 16); if (n > AI_MAX_BODY || r.body.size() + n > AI_MAX_BODY) { bad = 413; return false; }
            if (!n) { while (c.line(l) && !l.empty()) {} break; }
            std::string crlf; if (!c.take(n, r.body) || !c.take(2, crlf)) return false;
        }
        return true;
    }
    std::string cl = r.head("content-length"); if (cl.empty()) return true;
    if (cl.find_first_not_of("0123456789") != std::string::npos || cl.size() > 9 || (size_t)atol(cl.c_str()) > AI_MAX_BODY) { bad = 413; return false; }
    return c.take((size_t)atol(cl.c_str()), r.body);
}
static std::string httpHead(int code, const std::string& type, const std::string& extra = "") {
    const char* w = code == 200 ? "OK" : code == 202 ? "Accepted" : code == 400 ? "Bad Request" : code == 401 ? "Unauthorized" : code == 403 ? "Forbidden" : code == 404 ? "Not Found" : code == 405 ? "Method Not Allowed" : code == 413 ? "Payload Too Large" : code == 415 ? "Unsupported Media Type" : code == 503 ? "Service Unavailable" : "Error";
    return fmt("HTTP/1.1 %d %s\r\n", code, w) + (type.empty() ? "" : "Content-Type: " + type + "\r\n") + "X-Content-Type-Options: nosniff\r\n" + extra;
}
static bool httpSend(AiSock s, int code, const std::string& type, const std::string& body, const std::string& extra = "") {
    return aiSendAll(s, httpHead(code, type, extra) + fmt("Content-Length: %d\r\n\r\n", (int)body.size()) + body);
}
static const char* AI_SSE = "text/event-stream";
static bool httpSse(AiSock s) { return aiSendAll(s, httpHead(200, AI_SSE, "Cache-Control: no-cache\r\nX-Accel-Buffering: no\r\nConnection: close\r\n") + "\r\n"); }
static bool sseSend(AiSock s, const char* event, const JV& v) { return aiSendAll(s, std::string("event: ") + event + "\ndata: " + v.dump() + "\n\n"); }

// ---------------------------------------------------------------- the server ----------------------------------------------------------------
struct AiServer { AiSock ls = AI_NOSOCK; int port = 0; std::string key, err, file; std::thread th; };
static AiServer g_aiSrv;
static std::mutex g_aiSm; static std::map<std::string, std::string> g_aiSess; static std::vector<AiSock> g_aiSocks;   // older MCP over HTTP: session id -> the program's name; open connections
static std::function<bool(const HttpReq&, std::string&)> g_aiTestRoute;   // the self test's pretend model server

static std::string aiRandomKey(int n = 32) { std::random_device rd; std::string k; for (int i = 0; i < n; i++) k += "0123456789abcdefghijklmnopqrstuvwxyz"[rd() % 36]; return k; }
static bool aiKeyOk(const std::string& got) { const std::string& k = g_aiSrv.key; if (got.size() != k.size() || k.empty()) return false; int d = 0; for (size_t i = 0; i < k.size(); i++) d |= got[i] ^ k[i]; return d == 0; }
static std::string aiRequestKey(const HttpReq& r) {
    std::string a = r.head("authorization"); if (lowerStr(a.substr(0, 7)) == "bearer ") return a.substr(7);
    a = r.head("x-api-key"); if (!a.empty()) return a;
    size_t p = 0; while (p < r.query.size()) { size_t e = r.query.find('&', p); if (e == std::string::npos) e = r.query.size(); if (r.query.compare(p, 4, "key=") == 0) return r.query.substr(p + 4, e - p - 4); p = e + 1; }
    return "";
}
static JV aiApiResult(const AiResult& a) {
    JV r = JV::obj().set("ok", !a.err).set("text", a.text);
    if (!a.png.empty()) r.set("image", JV::obj().set("mime_type", "image/png").set("base64", base64(a.png.data(), a.png.size())));
    return r;
}
static JV aiFunctionList() {   // the OpenAI function calling format, which local model servers use too
    JV L = JV::arr();
    for (auto& d : aiToolDefs()) L.push(JV::obj().set("type", "function").set("function", JV::obj().set("name", d.name).set("description", d.desc).set("parameters", aiToolSchema(d))));
    return L;
}
static JV aiOpenApi() {
    JV paths = JV::obj();
    for (auto& d : aiToolDefs()) {
        JV body = JV::obj().set("required", true).set("content", JV::obj().set("application/json", JV::obj().set("schema", aiToolSchema(d))));
        JV post = JV::obj().set("operationId", d.name).set("summary", d.title).set("description", d.desc).set("requestBody", body)
            .set("responses", JV::obj().set("200", JV::obj().set("description", "ok, text and sometimes image {mime_type, base64}")));
        paths.set(std::string("/api/") + d.name, JV::obj().set("post", post));
    }
    JV bearer = JV::obj().set("type", "http").set("scheme", "bearer"); JV need = JV::obj().set("key", JV::arr());
    return JV::obj().set("openapi", "3.1.0").set("info", JV::obj().set("title", "GGPaint").set("version", AI_VERSION).set("description", AI_INSTRUCTIONS))
        .set("servers", JV::arr().push(JV::obj().set("url", fmt("http://127.0.0.1:%d", g_aiSrv.port)))).set("paths", paths)
        .set("components", JV::obj().set("securitySchemes", JV::obj().set("key", bearer))).set("security", JV::arr().push(need));
}
// answers one request; false = hang up after it
static bool aiRoute(HttpConn& c, const HttpReq& r) {
    const AiSock s = c.s; const std::string port = std::to_string(g_aiSrv.port);
    std::string host = lowerStr(r.head("host")); size_t col = host.rfind(':'); if (col != std::string::npos && host.back() != ']') host.resize(col);
    if (host != "127.0.0.1" && host != "localhost" && host != "[::1]") return httpSend(s, 403, "text/plain", "Only this PC can use GGPaint's connector.\n"), false;
    std::string org = r.head("origin");   // browsers add it: a web page must never be able to drive the app
    if (!org.empty() && org != "http://127.0.0.1:" + port && org != "http://localhost:" + port) return httpSend(s, 403, "text/plain", "Web pages can't use GGPaint's connector.\n"), false;
    std::string test; if (g_aiTestRoute && g_aiTestRoute(r, test)) return httpSend(s, 200, "application/json", test);
    if (!aiKeyOk(aiRequestKey(r))) return httpSend(s, 401, "application/json", "{\"ok\":false,\"text\":\"The key is missing or wrong. Copy the address (it has the key in it) from AI in GGPaint's menu bar.\"}", "WWW-Authenticate: Bearer\r\n"), false;
    std::string who = aiCleanName(r.head("x-ggpaint-client")); if (who.empty()) { who = aiCleanName(r.head("user-agent")); who = who.substr(0, who.find_first_of("/ ")); } if (who.empty()) who = "AI program";
    const bool sseOk = r.head("accept").find(AI_SSE) != std::string::npos; const char* js = "application/json";
    if (r.method == "POST" && r.head("content-type").compare(0, 16, "application/json") != 0) return httpSend(s, 415, "text/plain", "Send Content-Type: application/json\n");
    if (r.path == "/mcp" || r.path == "/mcp/") {
        if (r.method != "POST") return httpSend(s, 405, "text/plain", "POST only\n", "Allow: POST\r\n");
        JV q; if (!jsonParse(r.body, q)) return httpSend(s, 400, js, mcpErr(JV(), -32700, "That isn't valid JSON").dump());
        bool sse = false, lost = false; std::string extra; McpCtx x; x.rq = &r; x.client = who;
        { std::lock_guard<std::mutex> l(g_aiSm); auto i = g_aiSess.find(r.head("mcp-session-id")); if (i != g_aiSess.end()) x.client = i->second; }
        x.named = [&](const std::string& n) { std::string id = aiRandomKey(24); std::lock_guard<std::mutex> l(g_aiSm); if (g_aiSess.size() > 500) g_aiSess.clear(); g_aiSess[id] = n; extra = "Mcp-Session-Id: " + id + "\r\n"; };
        x.cancelled = [&](const std::string& id) { aiCancelRequest(x.client, id); };
        x.call = [&](const std::string& tool, const JV& args, const JV& token, const std::string& id) {
            AiJobP j = std::make_shared<AiJob>(); j->tool = tool; j->args = args; j->client = x.client; j->reqId = id; int n = 0;
            const bool prog = token.t != JV::NUL && sseOk && q.t == JV::OBJ;
            return aiRunJob(j, [&](const AiEvent& e) { if (!prog || lost) return; if (!sse) { sse = true; lost = !httpSse(s); } if (!lost) lost = !sseSend(s, "message", mcpProgress(token, e, ++n)); }, [&]() { return lost || aiHungUp(s); });
        };
        JV out; int code = 200;
        if (q.t == JV::ARR) {   // the 2025-03-26 revision allowed batches
            JV all = JV::arr(); for (size_t i = 0; i < q.a.size() && i < 50; i++) if (mcpHandle(q.a[i], x, out, code)) all.push(out);
            return all.a.empty() ? httpSend(s, 202, "", "") : httpSend(s, 200, js, all.dump(), extra);
        }
        if (!mcpHandle(q, x, out, code)) return httpSend(s, 202, "", "");
        if (sse) { if (!lost) sseSend(s, "message", out); return false; }
        return httpSend(s, code, js, out.dump(), extra);
    }
    if (r.method == "GET" && r.path == "/tools") return httpSend(s, 200, js, aiFunctionList().dump());
    if (r.method == "GET" && r.path == "/openapi.json") return httpSend(s, 200, js, aiOpenApi().dump());
    if (r.method == "GET" && (r.path == "/canvas.png" || r.path == "/window.png")) {
        AiJobP j = std::make_shared<AiJob>(); j->tool = "look"; j->client = who; j->args = JV::obj().set("what", r.path == "/canvas.png" ? "canvas" : "window").set("max_size", 4096);
        AiResult a = aiRunJob(j, nullptr, [&]() { return aiHungUp(s); });
        return a.png.empty() ? httpSend(s, 503, "text/plain", a.text + "\n") : httpSend(s, 200, "image/png", std::string(a.png.begin(), a.png.end()));
    }
    if (r.path == "/" || r.path == "/api" || r.path == "/api/") {
        std::string t = "GGPaint's AI connector.\n\nPOST /mcp            MCP (Streamable HTTP)\nGET  /tools          the tools as OpenAI-style functions\nGET  /openapi.json   the same as OpenAPI\nGET  /canvas.png     the picture\nGET  /window.png     the whole window\nPOST /api/call       {\"name\": \"draw\", \"arguments\": {...}}\nPOST /api/TOOL       the arguments as JSON; Accept: text/event-stream streams every step\n\nTools:";
        for (auto& d : aiToolDefs()) t += std::string(" ") + d.name; return httpSend(s, 200, "text/plain", t + "\n");
    }
    if (r.path.compare(0, 5, "/api/") == 0) {
        if (r.method != "POST") return httpSend(s, 405, "text/plain", "POST only\n", "Allow: POST\r\n");
        std::string tool = r.path.substr(5); JV args; auto bad = [&](int code, const std::string& m) { AiResult a; a.err = true; a.text = m; return httpSend(s, code, js, aiApiResult(a).dump()); };
        if (r.body.empty()) args = JV::obj(); else if (!jsonParse(r.body, args) || args.t != JV::OBJ) return bad(400, "The body must be a JSON object");
        if (tool == "call") {   // a function call just as the model made it (arguments may be a string of JSON)
            const JV q = args["function"].t == JV::OBJ ? args["function"] : args; tool = q["name"].str(); JV a = q["arguments"];
            if (a.isStr()) { JV p; if (!jsonParse(a.s.empty() ? std::string("{}") : a.s, p)) return bad(400, "arguments isn't valid JSON"); a = p; }
            args = a.t == JV::OBJ ? a : JV::obj();
        }
        if (!aiFindTool(tool)) return bad(404, "There is no tool called " + tool + ". GET /tools lists them.");
        AiJobP j = std::make_shared<AiJob>(); j->tool = tool; j->args = args; j->client = who; bool lost = false;
        if (sseOk) {
            if (!httpSse(s)) return false;
            AiResult a = aiRunJob(j, [&](const AiEvent& e) { if (!lost) lost = !sseSend(s, "step", JV::obj().set("step", e.step).set("total", e.total).set("message", e.msg)); }, [&]() { return lost || aiHungUp(s); });
            if (!lost) sseSend(s, "result", aiApiResult(a));
            return false;
        }
        AiResult a = aiRunJob(j, nullptr, [&]() { return aiHungUp(s); });
        return httpSend(s, 200, js, aiApiResult(a).dump());
    }
    return httpSend(s, 404, "text/plain", "Nothing here. GET / explains.\n");
}
static void aiServe(AiSock s) {
    int one = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof one); aiSockTimeout(s, 60000);
    HttpConn c; c.s = s;
    while (!g_aiStopNet) {
        HttpReq r; int bad = 0;
        if (!httpRead(c, r, bad)) { if (bad) httpSend(s, bad, "text/plain", "Bad request\n", "Connection: close\r\n"); break; }
        if (!aiRoute(c, r) || lowerStr(r.head("connection")) == "close") break;
    }
    { std::lock_guard<std::mutex> l(g_aiSm); g_aiSocks.erase(std::remove(g_aiSocks.begin(), g_aiSocks.end(), s), g_aiSocks.end()); }
    aiCloseSock(s); g_aiConns--;
}
static void aiAccept() {
    while (!g_aiStopNet) {
        AiSock s = accept(g_aiSrv.ls, 0, 0);
        if (s == AI_NOSOCK) { if (g_aiStopNet) break; platSleep(20); continue; }
        if (g_aiConns >= 32) { httpSend(s, 503, "text/plain", "Too many connections\n"); aiCloseSock(s); continue; }
        { std::lock_guard<std::mutex> l(g_aiSm); g_aiSocks.push_back(s); }
        g_aiConns++; std::thread(aiServe, s).detach();
    }
}
static bool aiListen(int port) {
    AiSock s = socket(AF_INET, SOCK_STREAM, 0); if (s == AI_NOSOCK) return false;
    int one = 1;
#ifdef _WIN32
    setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&one, sizeof one);   // no other program can listen in on the same port
#else
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof one);
#endif
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons((u16)port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(s, (sockaddr*)&a, sizeof a) != 0 || listen(s, 16) != 0) { aiCloseSock(s); return false; }
    g_aiSrv.ls = s; g_aiSrv.port = port; return true;
}
// file: where the bridge finds the port and the key
static bool aiNetStart(int port, const std::string& key, const std::string& file) {
    aiNetInit(); g_aiSrv.err.clear(); g_aiStopNet = false; g_aiSrv.key = key; g_aiSrv.file = file;
    bool ok = false; for (int i = 0; i < 10 && !ok; i++) ok = aiListen(port + i);   // taken (a second GGPaint): the next one
    if (!ok) { g_aiSrv.err = fmt("Ports %d to %d are all taken", port, port + 9); return false; }
    if (FILE* f = platFopen(file, "wb")) { fprintf(f, "%d\n%s\n", g_aiSrv.port, key.c_str()); fclose(f); }
    g_aiSrv.th = std::thread(aiAccept); return true;
}
struct AiAddr { int port = 0; std::string key; };
static AiAddr aiReadFile(const std::string& file) {
    AiAddr a; FILE* f = platFopen(file, "rb"); if (!f) return a; char l[256];
    if (fgets(l, sizeof l, f)) a.port = atoi(l); if (fgets(l, sizeof l, f)) { a.key = l; while (!a.key.empty() && (u8)a.key.back() <= 32) a.key.pop_back(); }
    fclose(f); return a;
}
static void aiNetStop() {
    if (g_aiSrv.ls == AI_NOSOCK) return;
    g_aiStopNet = true;
#ifndef _WIN32
    shutdown(g_aiSrv.ls, 2);
#endif
    aiCloseSock(g_aiSrv.ls); if (g_aiSrv.th.joinable()) g_aiSrv.th.join(); g_aiSrv.ls = AI_NOSOCK;
    { std::lock_guard<std::mutex> l(g_aiSm); for (AiSock s : g_aiSocks) shutdown(s, 2); g_aiSess.clear(); }
    for (int i = 0; i < 300 && g_aiConns > 0; i++) platSleep(10);
    if (aiReadFile(g_aiSrv.file).port == g_aiSrv.port) { if (FILE* f = platFopen(g_aiSrv.file, "wb")) fclose(f); }   // only our own entry
    std::lock_guard<std::mutex> l(g_aiQm); g_aiQ.clear();
}

// ---------------------------------------------------------------- ggpaint.exe --mcp ----------------------------------------------------------------
// Desktop programs start this and talk MCP over its stdin / stdout. It has no window of its own: the protocol is answered here
// (so listing the tools doesn't open anything) and tool calls go to the GGPaint window, which it opens when there is none.
#ifdef _WIN32
struct AiBridge {
    std::string file, client = "AI program"; bool canStart = true; HANDLE out = 0;
    std::mutex om, sm; std::map<std::string, AiSock> socks; std::set<std::string> dropped; std::atomic<int> busy{ 0 };
    void write(const JV& v) { std::string l = v.dump() + "\n"; std::lock_guard<std::mutex> g(om); size_t i = 0; while (i < l.size()) { DWORD n = 0; if (!WriteFile(out, l.data() + i, (DWORD)(l.size() - i), &n, 0) || !n) return; i += n; } }
    AiSock dial() {
        AiAddr a = aiReadFile(file); if (!a.port) return AI_NOSOCK;
        AiSock s = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in d = {}; d.sin_family = AF_INET; d.sin_port = htons((u16)a.port); d.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (connect(s, (sockaddr*)&d, sizeof d) != 0) { aiCloseSock(s); return AI_NOSOCK; }
        return s;
    }
    static bool appOpen() { HANDLE h = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\ggpaint-window"); if (h) CloseHandle(h); return h != 0; }
    AiSock reach(std::string& err) {
        std::lock_guard<std::mutex> g(startLock); AiSock s = dial(); if (s != AI_NOSOCK) return s;
        if (appOpen()) { platSleep(1500); s = dial(); if (s == AI_NOSOCK) err = "GGPaint is open, but its AI connector is off. Ask the user to click AI in GGPaint's menu bar and tick \"Let AI programs use GGPaint\"."; return s; }
        if (!canStart) { err = "GGPaint isn't running."; return s; }
        wchar_t exe[MAX_PATH * 2]; GetModuleFileNameW(0, exe, MAX_PATH * 2); std::wstring cmd = L"\"" + std::wstring(exe) + L"\" --ai";
        STARTUPINFOW si = { sizeof si }; PROCESS_INFORMATION pi = {};
        DWORD fl = DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP;   // out of the caller's job if it allows it, so your picture stays open when it closes
        if (!CreateProcessW(0, &cmd[0], 0, 0, FALSE, fl | CREATE_BREAKAWAY_FROM_JOB, 0, 0, &si, &pi) && !CreateProcessW(0, &cmd[0], 0, 0, FALSE, fl, 0, 0, &si, &pi)) { err = "GGPaint could not be started."; return s; }
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
        for (int i = 0; i < 100 && s == AI_NOSOCK; i++) { platSleep(200); s = dial(); }
        if (s == AI_NOSOCK) err = "GGPaint was started but didn't answer within 20 seconds.";
        return s;
    }
    std::mutex startLock;
    AiResult call(const std::string& tool, const JV& args, const JV& token, const std::string& id) {
        AiResult r; r.err = true; AiSock s = reach(r.text); if (s == AI_NOSOCK) return r;
        { std::lock_guard<std::mutex> g(sm); if (dropped.count(id)) { aiCloseSock(s); return r; } socks[id] = s; }
        const AiAddr a = aiReadFile(file); const std::string body = args.dump(); int n = 0;
        aiSendAll(s, "POST /api/" + tool + " HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/json\r\nAccept: text/event-stream\r\nAuthorization: Bearer " + a.key + "\r\nX-GGPaint-Client: " + client + fmt("\r\nContent-Length: %d\r\n\r\n", (int)body.size()) + body);
        HttpConn c; c.s = s; r.text = "GGPaint was closed or stopped answering.";
        size_t p = std::string::npos;
        while ((p = c.in.find("\r\n\r\n")) == std::string::npos && c.more()) {}
        if (p != std::string::npos) {
            const bool ok = c.in.compare(9, 3, "200") == 0; c.in.erase(0, p + 4);
            if (!ok) r.text = "GGPaint refused the request (is another copy open with a different key?).";
            else for (bool done = false; !done;) {
                while ((p = c.in.find("\n\n")) == std::string::npos) if (!c.more()) { done = true; break; }
                if (done) break;
                std::string ev = c.in.substr(0, p); c.in.erase(0, p + 2); size_t d = ev.find("data: "); JV v; if (d == std::string::npos || !jsonParse(ev.substr(d + 6), v)) continue;
                if (ev.compare(0, 11, "event: step") == 0) { AiEvent e; e.total = (int)v["total"].n; e.msg = v["message"].str(); if (token.t != JV::NUL) write(mcpProgress(token, e, ++n)); }
                else { r.err = !v["ok"].b; r.text = v["text"].str(); unbase64(v["image"]["base64"].str(), r.png); done = true; }
            }
        }
        std::lock_guard<std::mutex> g(sm); socks.erase(id); aiCloseSock(s); return r;
    }
    void message(const std::string& line) {
        JV q; if (!jsonParse(line, q)) { write(mcpErr(JV(), -32700, "That isn't valid JSON")); return; }
        auto work = [this, q]() {
            McpCtx x; { std::lock_guard<std::mutex> g(sm); x.client = client; }
            x.named = [this](const std::string& n) { std::lock_guard<std::mutex> g(sm); client = n; };
            x.cancelled = [this](const std::string& id) { std::lock_guard<std::mutex> g(sm); dropped.insert(id); auto i = socks.find(id); if (i != socks.end()) shutdown(i->second, 2); };
            x.call = [this, &x](const std::string& t, const JV& a, const JV& k, const std::string& id) { { std::lock_guard<std::mutex> g(sm); client = x.client; } return call(t, a, k, id); };
            JV o; int code; if (!mcpHandle(q, x, o, code)) return;
            { std::lock_guard<std::mutex> g(sm); if (dropped.erase(q["id"].dump())) return; }   // cancelled: no answer
            write(o);
        };
        if (q["method"].str() == "tools/call") { busy++; std::thread([this, work]() { work(); busy--; }).detach(); } else work();
    }
    int run() {
        aiNetInit(); out = GetStdHandle(STD_OUTPUT_HANDLE); HANDLE in = GetStdHandle(STD_INPUT_HANDLE); std::string buf; char b[16384]; DWORD n = 0;
        while (ReadFile(in, b, sizeof b, &n, 0) && n) {
            buf.append(b, n); size_t p;
            while ((p = buf.find('\n')) != std::string::npos) { std::string l = buf.substr(0, p); buf.erase(0, p + 1); if (l.find_first_not_of(" \t\r") != std::string::npos) message(l); }
        }
        if (buf.find_first_not_of(" \t\r\n") != std::string::npos) message(buf);
        for (int i = 0; i < 300 && busy > 0; i++) platSleep(100);   // the program has gone: finish what it asked for (30 s at most)
        { std::lock_guard<std::mutex> g(sm); for (auto& k : socks) shutdown(k.second, 2); }
        for (int i = 0; i < 20 && busy > 0; i++) platSleep(50);
        ExitProcess(0);
    }
};
static int aiBridgeMain(const std::string& file, bool canStart) { static AiBridge b; aiToolDefs(); b.file = file; b.canStart = canStart; return b.run(); }
#else
static int aiBridgeMain(const std::string&, bool) { fprintf(stderr, "ggpaint --mcp only works on Windows; use the /mcp address instead\n"); return 1; }
#endif
