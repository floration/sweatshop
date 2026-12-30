#pragma once
// Self-test of the AI connector: real connections from another thread (plain HTTP, both kinds of MCP, the --mcp bridge through
// pipes, and connect\ask.py against a pretend model server) while the window keeps drawing frames.
static const char* AT_FILE = "test_results/ai.txt";
static const char* AT_KEY = "selftestselftestselftest";
struct AtRes { int code = 0; std::string head, body; JV j; };
static AiSock atDial() {
    aiNetInit(); AiSock s = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in d = {}; d.sin_family = AF_INET; d.sin_port = htons((u16)g_aiSrv.port); d.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(s, (sockaddr*)&d, sizeof d) != 0) { aiCloseSock(s); return AI_NOSOCK; } aiSockTimeout(s, 60000); return s;
}
static std::string atText(const std::string& method, const std::string& path, const std::string& hdr, const std::string& body) {
    return method + " " + path + " HTTP/1.1\r\nConnection: close\r\n" + (hdr.find("Host:") == std::string::npos ? "Host: 127.0.0.1\r\n" : "") + (hdr.find("Content-Type:") == std::string::npos ? "Content-Type: application/json\r\n" : "") + hdr + fmt("Content-Length: %d\r\n\r\n", (int)body.size()) + body;
}
// one request; the window goes on (and each() is called) every frame until the answer is there
static AtRes atGo(const std::string& method, const std::string& path, const std::string& hdr, const std::string& body, std::function<void()> each = nullptr) {
    AtRes r; std::string all; std::atomic<bool> done{ false }; const std::string q = atText(method, path, hdr, body);
    std::thread th([&]() { AiSock s = atDial(); if (s != AI_NOSOCK) { aiSendAll(s, q); HttpConn c; c.s = s; while (c.more()) {} all = c.in; aiCloseSock(s); } done = true; });
    const double t0 = platTime(); while (!done && platTime() - t0 < 90) { frames(1); if (each) each(); }
    if (!done) { check(false, "AI: a request never got an answer"); aiNetStop(); }
    th.join(); size_t p = all.find("\r\n\r\n"); if (p == std::string::npos) return r;
    r.head = all.substr(0, p); r.body = all.substr(p + 4); r.code = atoi(r.head.c_str() + 9); jsonParse(r.body, r.j); return r;
}
static std::string atKey() { return std::string("Authorization: Bearer ") + AT_KEY + "\r\n"; }
static AtRes atApi(const std::string& tool, const std::string& json, std::function<void()> each = nullptr) { return atGo("POST", "/api/" + tool, atKey() + "X-GGPaint-Client: Test Model\r\n", json, each); }
static bool atOk(const std::string& tool, const std::string& json) { AtRes r = atApi(tool, json); if (r.code != 200 || !r.j["ok"].b) { LOG("ai: %s %s -> %d %s", tool.c_str(), json.substr(0, 200).c_str(), r.code, r.body.substr(0, 300).c_str()); return false; } return true; }
static bool atNo(const std::string& tool, const std::string& json, const char* why) { AtRes r = atApi(tool, json); if (r.j["ok"].b || r.j["text"].str().find(why) == std::string::npos) { LOG("ai: %s %s should be refused -> %d %s", tool.c_str(), json.c_str(), r.code, r.body.substr(0, 300).c_str()); return false; } return true; }
static u32 atPx(int x, int y) { std::vector<u32> f; flatten(g_doc, f, 0); return f[(size_t)y * g_doc.w + x]; }
static void atNew(int w = 400, int h = 300) { docNew(w, h, HEX(0xFFFFFF)); afterDocChange(); g_undo.clear(); g_redo.clear(); g_doc.modified = false; }
static std::vector<JV> atEvents(const std::string& body, const char* ev = 0) { std::vector<JV> v; size_t p = 0; while ((p = body.find("event: ", p)) != std::string::npos) { size_t e = body.find("\n\n", p), d = body.find("data: ", p); JV j; if (e == std::string::npos || d > e) break; if ((!ev || body.compare(p + 7, strlen(ev), ev) == 0) && jsonParse(body.substr(d + 6, e - d - 6), j)) v.push_back(j); p = e; } return v; }
static std::string atMeta(const char* ver, const char* more = "") { return std::string("\"_meta\":{\"io.modelcontextprotocol/protocolVersion\":\"") + ver + "\",\"io.modelcontextprotocol/clientCapabilities\":{},\"io.modelcontextprotocol/clientInfo\":{\"name\":\"Modern\",\"version\":\"1\"}" + more + "}"; }
static bool atPicture(const std::string& b64, int w, int h) { std::vector<u8> d; std::vector<u32> px; int a = 0, b = 0; std::string err; return unbase64(b64, d) && pngDecode(d, px, a, b, err) && a == w && b == h; }
static void atRealClick(int btn) { IRect r = aiPBtn(btn); int x = (int)((r.x0 + r.w() / 2 + .5f) * g_scale), y = (int)((r.y0 + r.h() / 2 + .5f) * g_scale); appRealInput(RI_MOVE, 0, x, y); appRealInput(RI_DOWN, 0, x, y); frames(1); appRealInput(RI_UP, 0, x, y); }

static void aiTestNet() {
    const std::string K = atKey(); AtRes r;
    check(atGo("POST", "/api/get_state", "", "{}").code == 401 && atGo("POST", "/api/get_state", "Authorization: Bearer nope\r\n", "{}").code == 401, "AI: no key or a wrong key gets nothing");
    check(atGo("POST", std::string("/api/get_state?key=") + AT_KEY, "", "{}").code == 200, "AI: the key also works in the address");
    check(atGo("POST", "/api/get_state", K + "Origin: https://example.com\r\n", "{}").code == 403, "AI: web pages are refused even with the key");
    check(atGo("POST", "/api/get_state", K + "Host: example.com\r\n", "{}").code == 403, "AI: a strange Host name is refused");
    check(atGo("GET", "/mcp", K, "").code == 405 && atGo("DELETE", "/mcp", K, "").code == 405, "AI: /mcp takes POST only");
    check(atGo("GET", "/nothing", K, "").code == 404 && atGo("POST", "/api/nothing", K, "{}").code == 404, "AI: unknown addresses and tools are 404");
    check(atGo("POST", "/api/draw", K, "{oops").code == 400 && atGo("POST", "/mcp", K, "{oops").j["error"]["code"].n == -32700, "AI: broken JSON is answered with an error");
    check(atGo("POST", "/api/get_state", K + "Content-Type: text/plain\r\n", "{}").code == 415, "AI: only JSON is taken");
    r = atGo("GET", "/tools", K, ""); bool good = r.j.t == JV::ARR && r.j.a.size() == aiToolDefs().size(); for (auto& t : r.j.a) good = good && t["function"]["parameters"]["type"].str() == "object" && t["function"]["description"].str().size() > 20; check(good, "AI: /tools lists every tool with its schema");
    check(atGo("GET", "/openapi.json", K, "").j["paths"].a.size() == aiToolDefs().size(), "AI: /openapi.json has them too");
    r = atGo("GET", "/canvas.png", K, ""); check(r.code == 200 && r.body.compare(1, 3, "PNG") == 0, "AI: /canvas.png is a picture");
    r = atGo("GET", "/window.png", K, ""); check(r.code == 200 && r.body.compare(1, 3, "PNG") == 0, "AI: /window.png is a picture");

    // MCP with the initialize handshake
    r = atGo("POST", "/mcp", K + "Accept: application/json, text/event-stream\r\n", R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"Old Hand","version":"1"}}})");
    size_t p = r.head.find("Mcp-Session-Id: "); std::string S = p == std::string::npos ? "" : r.head.substr(p, r.head.find("\r\n", p) - p) + "\r\n";
    check(r.j["result"]["protocolVersion"].str() == "2025-06-18" && r.j["result"]["serverInfo"]["name"].str() == "ggpaint" && !S.empty() && r.j["id"].n == 1, "AI: MCP initialize");
    check(atGo("POST", "/mcp", K, R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"1999-01-01"}})").j["result"]["protocolVersion"].str() == "2025-11-25", "AI: an unknown old version is offered the newest of them");
    check(atGo("POST", "/mcp", K + S, R"({"jsonrpc":"2.0","method":"notifications/initialized"})").code == 202, "AI: notifications are accepted");
    r = atGo("POST", "/mcp", K + S, R"({"jsonrpc":"2.0","id":"two","method":"tools/list"})"); check(r.j["result"]["tools"].a.size() == aiToolDefs().size() && r.j["id"].str() == "two" && r.j["result"]["tools"].a[0]["inputSchema"].t == JV::OBJ, "AI: MCP tools/list");
    r = atGo("POST", "/mcp", K + S, R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"get_state","arguments":{}}})"); JV st; const JV c0 = r.j["result"]["content"].a.empty() ? JV() : r.j["result"]["content"].a[0];
    check(jsonParse(c0["text"].str(), st) && st["canvas"]["width"].n == g_doc.w && !r.j["result"]["isError"].b && g_aiWho == "Old Hand", "AI: MCP tools/call, and the panel knows who it is");
    check(atGo("POST", "/mcp", K + S, R"({"jsonrpc":"2.0","id":4,"method":"nope"})").j["error"]["code"].n == -32601, "AI: an unknown method is an error");

    // the 2026-07-28 revision: no handshake, everything in the request
    const std::string M = K + "Accept: application/json, text/event-stream\r\nMCP-Protocol-Version: 2026-07-28\r\n";
    r = atGo("POST", "/mcp", M + "Mcp-Method: server/discover\r\n", R"({"jsonrpc":"2.0","id":1,"method":"server/discover","params":{)" + atMeta("2026-07-28") + "}}");
    check(r.code == 200 && r.j["result"]["resultType"].str() == "complete" && r.j["result"]["supportedVersions"].a.size() == 5, "AI: MCP 2026 server/discover");
    r = atGo("POST", "/mcp", M + "Mcp-Method: tools/list\r\n", R"({"jsonrpc":"2.0","id":1,"method":"tools/list","params":{}})"); check(r.code == 400, "AI: MCP 2026 without _meta is refused");
    r = atGo("POST", "/mcp", M + "Mcp-Method: tools/list\r\n", R"({"jsonrpc":"2.0","id":1,"method":"tools/list","params":{)" + atMeta("2031-01-01") + "}}"); check(r.code == 400 && r.j["error"]["code"].n == -32022 && r.j["error"]["data"]["requested"].str() == "2031-01-01", "AI: a version from the future is refused by name");
    r = atGo("POST", "/mcp", M + "Mcp-Method: tools/call\r\nMcp-Name: draw\r\n", R"({"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"look",)" + atMeta("2026-07-28") + "}}"); check(r.code == 400 && r.j["error"]["code"].n == -32020, "AI: headers that don't match the request are refused");
    r = atGo("POST", "/mcp", M + "Mcp-Method: nope\r\n", R"({"jsonrpc":"2.0","id":1,"method":"nope","params":{)" + atMeta("2026-07-28") + "}}"); check(r.code == 404 && r.j["error"]["code"].n == -32601, "AI: MCP 2026 unknown method is 404");
    atNew();
    r = atGo("POST", "/mcp", M + "Mcp-Method: tools/call\r\nMcp-Name: draw\r\n", R"({"jsonrpc":"2.0","id":9,"method":"tools/call","params":{"name":"draw","arguments":{"look":true,"strokes":[{"tool":"Brush","size":10,"foreground":"#ff0000","points":[[20,20],[200,20]]},{"foreground":"blue","points":[[20,60],[200,60]]}]},)" + atMeta("2026-07-28", ",\"progressToken\":\"tok\"") + "}}");
    auto ev = atEvents(r.body); good = r.head.find("text/event-stream") != std::string::npos && ev.size() >= 5; double last = 0; for (size_t i = 0; good && i + 1 < ev.size(); i++) { good = ev[i]["method"].str() == "notifications/progress" && ev[i]["params"]["progressToken"].str() == "tok" && ev[i]["params"]["progress"].n > last && !ev[i]["params"]["message"].str().empty(); last = ev[i]["params"]["progress"].n; }
    check(good, "AI: MCP tells every step while it happens");
    check(good && ev.back()["id"].n == 9 && ev.back()["result"]["resultType"].str() == "complete" && ev.back()["result"]["content"].a.size() == 2 && atPicture(ev.back()["result"]["content"].a[1]["data"].str(), 400, 300), "AI: and answers with words and a picture at the end");
    check(atPx(100, 20) == HEX(0xFF0000) && atPx(100, 60) == HEX(0x0000FF), "AI: both strokes are on the canvas");
}

static void aiTestTools() {
    atNew(); const int u0 = (int)g_undo.size();
    check(atOk("draw", R"({"strokes":[{"tool":"Rectangle","foreground":"#008000","size":1,"options":{"fill_style":2,"smooth":false},"points":[[50,50],[150,120]]}]})") && atPx(100, 90) == HEX(0x008000) && atPx(40, 90) == HEX(0xFFFFFF) && (int)g_undo.size() == u0 + 1, "AI: a filled rectangle, one undo step");
    check(atOk("draw", R"({"strokes":[{"tool":"fill","foreground":"yellow","points":[[300,200]]}]})") && atPx(300, 200) == HEX(0xFFFF00) && atPx(100, 90) == HEX(0x008000), "AI: fill");
    check(atOk("draw", R"({"strokes":[{"tool":"Polygon","foreground":"#123456","options":{"fill_style":2},"points":[[200,50],[280,50],[240,130]]}]})") && atPx(240, 70) == HEX(0x123456), "AI: polygon, a color that isn't in the palette");
    check(atOk("draw", R"({"strokes":[{"tool":"Curve","foreground":"black","size":5,"points":[[50,250],[250,250],[150,150]]}]})") && atPx(150, 250) != HEX(0x000000) && atPx(52, 249) != HEX(0xFFFF00), "AI: a curve bends");
    check(atOk("draw", R"({"strokes":[{"tool":"Line","foreground":"red","size":3,"button":"left","points":[{"x":10,"y":280},{"x":390,"y":280}]}]})") && atPx(200, 280) == HEX(0xFF0000), "AI: points may be objects");
    check(atOk("edit", R"({"action":"undo","times":2})") && atPx(200, 280) == HEX(0xFFFF00) && atOk("edit", R"({"action":"redo","times":2})") && atPx(200, 280) == HEX(0xFF0000), "AI: undo and redo");
    atNew(); auto dark = [&](int x0, int y0, int x1, int y1) { std::vector<u32> f; flatten(g_doc, f, 0); int n = 0; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) n += CR(f[(size_t)y * g_doc.w + x]) < 128; return n; };
    check(atOk("write_text", R"({"text":"HELLO\nworld","x":30,"y":40,"size":32,"foreground":"black"})") && dark(30, 40, 200, 72) > 100 && dark(30, 76, 200, 120) > 100 && !TS.textOn, "AI: two lines of text");
    atNew(); atOk("draw", R"({"strokes":[{"tool":"Rectangle","foreground":"red","background":"white","options":{"fill_style":2,"smooth":false},"points":[[20,20],[60,60]]}]})");
    check(atOk("selection", R"({"action":"rectangle","x":10,"y":10,"width":60,"height":60})") && g_sel.on && g_sel.w == 60 && g_sel.h == 60, "AI: selects");
    check(atOk("selection", R"({"action":"move","dx":100,"dy":50})") && atOk("selection", R"({"action":"none"})") && atPx(140, 90) == HEX(0xFF0000) && CA(atPx(40, 40)) == 0, "AI: moves the selection");
    check(atOk("selection", R"({"action":"rectangle","x":110,"y":60,"width":60,"height":60})") && atOk("selection", R"({"action":"move","dx":100,"dy":0,"duplicate":true})") && atOk("selection", R"({"action":"rotate","angle":45})") && atOk("selection", R"({"action":"none"})") && atPx(140, 90) == HEX(0xFF0000) && atPx(240, 90) == HEX(0xFF0000) && atPx(240, 66) == HEX(0xFF0000), "AI: drags out a copy and turns it");
    check(atOk("selection", R"({"action":"polygon","points":[[100,50],[180,50],[180,130],[100,130]]})") && atOk("selection", R"({"action":"delete"})") && atOk("selection", R"({"action":"none"})") && atPx(140, 90) != HEX(0xFF0000), "AI: freehand select and delete");
    check(atNo("selection", R"({"action":"rotate","angle":45})", "Nothing is selected"), "AI: turning nothing is refused");
    atNew(); check(atOk("layers", R"({"action":"add"})") && g_doc.layers.size() == 2 && g_doc.active == 1 && atOk("draw", R"({"strokes":[{"tool":"Brush","size":20,"foreground":"red","points":[[50,50],[90,50]]}]})") && g_doc.layers[0]->col[50 * 400 + 70] == HEX(0xFFFFFF) && g_doc.layers[1]->col[50 * 400 + 70] == HEX(0xFF0000), "AI: paints on a new layer");
    check(atOk("layers", R"({"action":"hide","layer":2})") && atPx(70, 50) == HEX(0xFFFFFF) && atOk("layers", R"({"action":"show","layer":2})") && atOk("layers", R"({"action":"opacity","layer":2,"opacity":50})") && fabsf(g_doc.layers[1]->opacity - .5f) < .01f && atOk("layers", R"({"action":"down","layer":2})") && g_doc.active == 0 && atOk("layers", R"({"action":"up"})") && atOk("layers", R"({"action":"select","layer":1})") && g_doc.active == 0 && atOk("layers", R"({"action":"merge_down","layer":2})") && g_doc.layers.size() == 1, "AI: hides, shows, fades, moves and merges layers");
    check(atNo("layers", R"({"action":"delete"})", "last layer") && atNo("layers", R"({"action":"select","layer":7})", "between"), "AI: impossible layer wishes are refused");
    check(atOk("canvas", R"({"action":"resize","width":500,"height":350})") && g_doc.w == 500 && atOk("canvas", R"({"action":"scale","width":250,"height":175})") && g_doc.h == 175 && atOk("edit", R"({"action":"rotate_right"})") && g_doc.w == 175 && atOk("edit", R"({"action":"flip_horizontal"})"), "AI: canvas size, scale, rotate, flip");
    check(atNo("canvas", R"({"action":"new"})", "unsaved") && g_doc.w == 175, "AI: never throws unsaved work away by itself");
    remove("test_results/ai_saved.ggp"); char cwd[1024]; GetCurrentDirectoryA(sizeof cwd, cwd); std::string path = std::string(cwd) + "\\test_results\\ai_saved.ggp"; JV pj = JV::obj().set("path", path);
    check(atOk("save_file", pj.dump()) && atOk("canvas", R"({"action":"new","width":64,"height":48,"background":"navy"})") && atPx(5, 5) == HEX(0x000080) && atNo("save_file", pj.dump(), "exists already") && atOk("open_file", pj.dump()) && g_doc.w == 175, "AI: saves, won't overwrite unasked, opens");
    check(atNo("save_file", R"({"path":"C:\\x\\evil.exe"})", "must end in") && atNo("open_file", R"({"path":"\\\\server\\share\\a.png"})", "Only files on this PC") && atNo("open_file", R"({"path":"missing_file_123.png"})", ""), "AI: only pictures, only on this PC");
    atNew();
    AtRes r = atApi("ui_elements", "{}"); const std::string L = r.j["text"].str(); check(L.find("menu:Options") != std::string::npos && L.find("tool:Brush") != std::string::npos && L.find("tool:Lava") != std::string::npos && L.find("layerbutton:New layer") != std::string::npos && L.find("shader:") != std::string::npos, "AI: lists what's on screen");
    check(atOk("click_ui", R"({"target":"menu:Options"})") && topDialog(), "AI: opens a window from the menu"); r = atApi("ui_elements", "{}"); LOG("ai: options window: %s", r.j["text"].str().substr(0, 900).c_str());
    check(atNo("draw", R"({"strokes":[{"points":[[1,1],[9,9]]}]})", "is open"), "AI: doesn't paint under an open window"); r = atApi("look", R"({"what":"window"})"); check(r.j["ok"].b && atPicture(r.j["image"]["base64"].str(), g_shotW, g_shotH), "AI: sees the window");
    check(atOk("keyboard", R"({"keys":["esc"]})") && !topDialog(), "AI: keyboard closes it");
    check(atOk("click_ui", R"({"target":"New layer"})") && g_doc.layers.size() == 2 && atOk("keyboard", R"({"keys":["ctrl+z"]})") && g_doc.layers.size() == 1, "AI: clicks a button, Ctrl+Z");
    check(atOk("set_paint", R"({"tool":"Brush","size":12,"foreground":"red","background":"transparent","pattern":0,"shader":"none"})") && g_tool == T_BRUSH && g_brushSize == 12 && g_bg == 0 && atOk("mouse", R"({"action":"drag","space":"canvas","points":[[100,200],[300,200]]})") && atPx(200, 200) == HEX(0xFF0000), "AI: the plain mouse draws too");
    const float z = g_zoom; check(atOk("mouse", R"({"action":"wheel","space":"canvas","x":200,"y":150,"wheel":2,"modifiers":["ctrl"]})") && atOk("view", R"({"zoom":4,"center_x":50,"center_y":50})") && g_zoom == 4 && atOk("view", R"({"fit":true})") && fabsf(g_zoom - z) < 0.01f, "AI: wheel, zoom, scroll, fit");
    check(atNo("draw", R"({"strokes":[{"tool":"Chainsaw","points":[[1,1]]}]})", "no tool called") && atNo("draw", R"({"strokes":[{"tool":"Brush","size":99999,"points":[[1,1]]}]})", "size for") && atNo("draw", R"({"strokes":[{"points":"abc"}]})", "needs points") && atNo("draw", "{}", "needs points") && atNo("set_paint", R"({"options":{"wibble":1}})", "no option") && atNo("set_paint", R"({"foreground":"blurple"})", "isn't a color"), "AI: mistakes are explained");
    std::string off; for (auto& b : toolButtons()) {   // strokes that begin or stay off the canvas (a shape used to crash there)
        if (b.tool == T_TEXT || b.tool == T_CURVE) continue; atNew(); const std::string n = aiToolName(b.tool, b.mode); if (!atApi("draw", "{\"strokes\":[{\"tool\":\"" + n + "\",\"points\":[[-150,-90],[-20,-10],[-60,330]]},{\"points\":[[900,-50],[950,700],[500,150]]}]}").j["ok"].b) off += " " + n;
        for (int i = 0; i < 400 && g_act.on; i++) finishPending(); if (g_act.on) actCancel(); g_bombs.clear();
    }
    if (!off.empty()) LOG("ai: off the canvas:%s", off.c_str()); check(off.empty(), "AI: every tool survives strokes off the canvas");
    // every tool in the toolbox and every option
    std::string bad; for (auto& b : toolButtons()) {
        const std::string n = aiToolName(b.tool, b.mode); if (b.tool == T_TEXT) continue; atNew(); const bool two = b.tool == T_CURVE;
        AtRes q = atApi("draw", "{\"strokes\":[{\"tool\":\"" + n + "\",\"foreground\":\"red\",\"background\":\"blue\",\"modifiers\":" + (b.tool == T_STAMP ? "[\"alt\"]" : "[]") + ",\"points\":[[150,150],[220,190]" + (two ? "" : ",[180,220]") + "]}]}");
        if (!q.j["ok"].b) bad += " " + n + " (" + q.j["text"].str() + ")"; if (!atOk("wait", R"({"until_settled":true,"ms":3000})")) bad += " " + n;
        for (int i = 0; i < 400 && g_act.on; i++) finishPending(); if (g_act.on) actCancel(); g_bombs.clear();
    }
    if (!bad.empty()) LOG("ai: tools that failed:%s", bad.c_str()); check(bad.empty(), "AI: every tool in the toolbox can be used");
    atNew(); bad.clear(); for (auto& o : aiOpts()) { const double v = aiOptGet(o); if (!atOk("set_paint", fmt("{\"options\":{\"%s\":%g}}", o.n, v)) || fabs(aiOptGet(o) - v) > 1e-4) bad += std::string(" ") + o.n; } if (!bad.empty()) LOG("ai: options that failed:%s", bad.c_str()); check(bad.empty(), "AI: every option can be set");
    for (const char* t : { "tools", "options", "shaders", "patterns", "palette", "fonts", "dither", "keys" }) if (!atOk("reference", fmt("{\"topic\":\"%s\"}", t))) bad += t; check(bad.empty(), "AI: every reference page opens");
    r = atApi("reference", R"({"topic":"patterns"})"); std::vector<u8> png; if (unbase64(r.j["image"]["base64"].str(), png)) writeFileSafe("test_results/ai_patterns.png", png);
    check(atGo("POST", "/api/call", atKey(), R"({"function":{"name":"set_paint","arguments":"{\"size\":7}"}})").j["ok"].b, "AI: takes a function call the way a local model writes it");
}

static void aiTestLive() {   // what you see, and pause / stop
    atNew(640, 480); g_aiLog.clear(); const int keep = g_aiPace; g_aiPace = 1; int n = 0; bool shot = false, half = false;
    atOk("say", R"({"text":"A little house on a hill: first the sky, then the hill, then the house."})");
    const char* house = R"({"strokes":[
        {"tool":"Rectangle","foreground":"skyblue","size":1,"options":{"fill_style":2},"points":[[0,0],[639,479]]},
        {"tool":"Ellipse","foreground":"#4CAF50","points":[[-150,300],[790,800]]},
        {"tool":"Rectangle","foreground":"#D2691E","points":[[230,200],[400,340]]},
        {"tool":"Polygon","foreground":"maroon","points":[[210,200],[420,200],[315,110]]},
        {"tool":"Brush","foreground":"white","size":26,"smooth":true,"points":[[60,90],[90,70],[130,85],[160,70],[190,92]]},
        {"tool":"Brush","foreground":"#FFD700","size":14,"smooth":true,"points":[[470,90],[520,50],[570,90],[520,135],[470,90]]}]})";
    AtRes r = atApi("draw", house, [&]() { n++; if (!shot && g_ar.shown > 12 && g_ar.holding && g_ar.frac > 0.5f) { shot = true; half = atPx(60, 90) == HEX(0xFFFFFF) && atPx(520, 135) != HEX(0xFFD700); shotPng("ai_live.png"); } });
    check(r.j["ok"].b && shot && half && n > 60, "AI: you see the strokes grow"); shotPng("ai_done.png");
    // pause in the middle: the canvas is yours, then it goes on
    atNew(640, 480); int st = 0, at = 0; bool frozen = false, mine = false, blockedMouse = false; const std::string lines = R"({"strokes":[{"tool":"Brush","foreground":"red","size":8,"points":[[20,100],[620,100]]},{"points":[[20,200],[620,200]]},{"points":[[20,300],[620,300]]},{"points":[[20,400],[620,400]]}]})";
    r = atApi("draw", lines, [&]() {
        if (st == 0 && g_ar.holding) { blockedMouse = appRealInput(RI_DOWN, 0, (int)aiCX(300), (int)aiCY(300)); atRealClick(2); st = 1; }
        else if (st == 1 && !g_ar.holding) { st = 2; at = (int)g_ar.at; n = 0; }
        else if (st == 2 && ++n == 30) { frozen = at == (int)g_ar.at && g_aiPaused; mine = !appRealInput(RI_DOWN, 0, (int)aiCX(300), (int)aiCY(470)); appRealInput(RI_UP, 0, (int)aiCX(300), (int)aiCY(470)); shotPng("ai_paused.png"); atRealClick(2); st = 3; }
    });
    check(blockedMouse && frozen && mine && r.j["ok"].b && atPx(300, 400) == HEX(0xFF0000), "AI: Pause gives you the canvas, Resume goes on");
    // stop with Esc
    atNew(640, 480); st = 0; r = atApi("draw", lines, [&]() { if (!st && g_ar.holding && g_ar.frac > 0.3f) { st = 1; appRealInput(RI_KEY, K_ESC, 0, 0); } }); shotPng("ai_stopped.png");
    check(!r.j["ok"].b && r.j["text"].str().find("pressed Stop") != std::string::npos && atPx(300, 400) == HEX(0xFFFFFF) && atPx(60, 100) == HEX(0xFF0000) && g_undo.size() == 1, "AI: Esc stops it at once, what's drawn is one undo step");
    check(atNo("draw", lines, "hasn't allowed") && atOk("get_state", "{}"), "AI: after Stop it can only look"); atRealClick(3); check(!g_aiBlocked && atOk("set_paint", R"({"size":5})"), "AI: Allow lets it go on");
    // the caller hangs up half way
    atNew(640, 480); { AiSock s = atDial(); aiSendAll(s, atText("POST", "/api/draw", atKey(), lines)); for (int i = 0; i < 2000 && !(g_ar.job && g_ar.holding && g_ar.frac > 0.2f); i++) frames(1); aiCloseSock(s); double t0 = platTime(); while (g_ar.job && platTime() - t0 < 5) frames(1); check(!g_ar.job && atPx(300, 400) == HEX(0xFFFFFF) && g_cap == CAP_NONE, "AI: a program that hangs up stops drawing"); }
    // a call that would take forever is sped up, and one stroke is still one stroke
    atNew(640, 480); std::string zz = "{\"strokes\":[{\"tool\":\"Pencil\",\"foreground\":\"black\",\"points\":["; for (int i = 0; i < 2000; i++) zz += fmt("%s[%d,%d]", i ? "," : "", i % 2 ? 620 : 20, 10 + i * 460 / 2000); g_aiPace = 0; double t0 = platTime(); r = atApi("draw", zz + "]}]}"); double took = platTime() - t0; LOG("ai: long scribble took %.1f s", took); check(r.j["ok"].b && took < 30, "AI: a very long scribble doesn't take minutes");
    g_aiPace = keep;
    AiDialog* d = new AiDialog(); pushDialog(d); frames(2); shotPng("ai_dialog.png"); check(d->text(1, false).find(AT_KEY) == std::string::npos && d->text(1, true).find(AT_KEY) != std::string::npos, "AI: the key is copied but not shown"); g_dialogs.pop_back(); frames(1);
}

#ifdef _WIN32
// runs a program with pipes on its stdin / stdout while the window goes on; feed gives it lines, and what it printed comes back
static bool atRun(const std::string& cmd, const std::string& in, std::string& out, size_t lines, double timeout, bool closeIn, const wchar_t* env = 0) {
    SECURITY_ATTRIBUTES sa = { sizeof sa, 0, TRUE }; HANDLE ir, iw, or_, ow; CreatePipe(&ir, &iw, &sa, 0); CreatePipe(&or_, &ow, &sa, 0); SetHandleInformation(iw, HANDLE_FLAG_INHERIT, 0); SetHandleInformation(or_, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si = { sizeof si }; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = ir; si.hStdOutput = ow; si.hStdError = ow; PROCESS_INFORMATION pi = {}; std::wstring w = widen(cmd); (void)env;
    if (!CreateProcessW(0, &w[0], 0, 0, TRUE, CREATE_NO_WINDOW, 0, 0, &si, &pi)) { CloseHandle(ir); CloseHandle(iw); CloseHandle(or_); CloseHandle(ow); return false; }
    CloseHandle(ir); CloseHandle(ow); DWORD n; WriteFile(iw, in.data(), (DWORD)in.size(), &n, 0); if (closeIn) { CloseHandle(iw); iw = 0; }
    std::mutex m; std::string got; std::atomic<bool> end{ false }; std::thread th([&]() { char b[4096]; DWORD k; while (ReadFile(or_, b, sizeof b, &k, 0) && k) { std::lock_guard<std::mutex> l(m); got.append(b, k); } end = true; });
    double t0 = platTime(); while (!end && platTime() - t0 < timeout) { frames(1); if (iw) { std::lock_guard<std::mutex> l(m); if ((size_t)std::count(got.begin(), got.end(), '\n') >= lines) { CloseHandle(iw); iw = 0; } } }
    if (iw) CloseHandle(iw); if (!end) TerminateProcess(pi.hProcess, 1); th.join(); WaitForSingleObject(pi.hProcess, 5000); DWORD code = 1; GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseHandle(or_); out = got; return code == 0;
}
static void aiTestBridge() {
    atNew(); std::string out; const std::string cmd = "\"" + aiExePath() + "\" --mcp-test " + AT_FILE;
    const std::string hello = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-11-25\",\"clientInfo\":{\"name\":\"Desk App\",\"version\":\"1\"}}}\n{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n";
    const std::string draw = "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"draw\",\"_meta\":{\"progressToken\":7},\"arguments\":{\"look\":true,\"strokes\":[{\"tool\":\"Brush\",\"size\":9,\"foreground\":\"red\",\"points\":[[30,30],[200,30]]}]}}}\n";
    bool ok = atRun(cmd, hello + "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\"}\n" + draw, out, 6, 30, true); std::vector<JV> v; size_t p = 0, e; while ((e = out.find('\n', p)) != std::string::npos) { JV j; if (jsonParse(out.substr(p, e - p), j)) v.push_back(j); p = e + 1; }
    int prog = 0; const JV *a = 0, *b = 0, *c = 0; for (auto& j : v) { if (j["method"].str() == "notifications/progress" && j["params"]["progressToken"].n == 7) prog++; if (j["id"].n == 1) a = &j; if (j["id"].n == 2) b = &j; if (j["id"].n == 3) c = &j; }
    check(ok && a && (*a)["result"]["protocolVersion"].str() == "2025-11-25" && b && (*b)["result"]["tools"].a.size() == aiToolDefs().size(), "AI: --mcp bridge answers a desktop program");
    check(c && !(*c)["result"]["isError"].b && (*c)["result"]["content"].a.size() == 2 && prog >= 2 && atPx(100, 30) == HEX(0xFF0000) && g_aiWho == "Desk App", "AI: and draws through it, with every step");
    if (!c) LOG("ai: bridge said %s", out.substr(0, 600).c_str());
    ok = atRun("\"" + aiExePath() + "\" --mcp-test test_results/no_such_file.txt", hello + draw, out, 2, 30, true); check(ok && out.find("\"isError\":true") != std::string::npos && out.find("GGPaint is") != std::string::npos, "AI: the bridge says so when nobody's home");
    // connect\ask.py with a pretend model: it asks for the state, then a stroke and a look, then it's happy
    if (!atRun("python --version", "", out, 1, 20, true)) { LOG("ai: no python here, connect\\ask.py not tested"); return; }
    for (int k = 0; k < 2; k++) {
        const bool claude = k == 1; int turn = 0; bool sawTools = false, sawPicture = false, sawResult = false; atNew(); std::mutex tm;
        g_aiTestRoute = [&](const HttpReq& r, std::string& o) {
            if (r.path == "/fake/v1/models") { o = "{\"data\":[{\"id\":\"pretend\"}]}"; return true; } if (r.path != (claude ? "/fake/v1/messages" : "/fake/v1/chat/completions")) return false;
            std::lock_guard<std::mutex> l(tm); JV q; jsonParse(r.body, q); turn++; if (q["tools"].a.size() == aiToolDefs().size()) sawTools = true; const std::string all = q["messages"].dump();
            if (all.find(claude ? "\"media_type\":\"image/png\"" : "data:image/png;base64,") != std::string::npos) sawPicture = true; if (all.find(claude ? "\"tool_use_id\":\"c1\"" : "\"tool_call_id\":\"c1\"") != std::string::npos && all.find("canvas") != std::string::npos) sawResult = true;
            const char* args = "{\"look\":true,\"strokes\":[{\"tool\":\"Brush\",\"size\":9,\"foreground\":\"lime\",\"points\":[[30,60],[200,60]]}]}"; const bool dr = turn == 2; const char* nm = dr ? "draw" : "get_state"; JV in; jsonParse(dr ? args : "{}", in); const std::string id = fmt("c%d", turn);
            if (claude) {
                if (turn > 2) o = "{\"content\":[{\"type\":\"text\",\"text\":\"All done.\"}],\"stop_reason\":\"end_turn\"}";
                else o = JV::obj().set("content", JV::arr().push(JV::obj().set("type", "tool_use").set("id", id).set("name", nm).set("input", in))).set("stop_reason", "tool_use").dump();
            } else if (turn > 2) o = "{\"choices\":[{\"message\":{\"role\":\"assistant\",\"content\":\"All done.\"}}]}";
            else o = JV::obj().set("choices", JV::arr().push(JV::obj().set("message", JV::obj().set("role", "assistant").set("content", JV()).set("tool_calls", JV::arr().push(JV::obj().set("id", id).set("type", "function").set("function", JV::obj().set("name", nm).set("arguments", in.dump()))))))).dump();
            return true;
        };
        if (claude) SetEnvironmentVariableA("ANTHROPIC_API_KEY", "pretend"); else SetEnvironmentVariableA("AI_API_KEY", 0);
        ok = atRun(fmt("python connect/ask.py --info %s --base-url http://127.0.0.1:%d/fake%s %s \"draw a line\"", AT_FILE, g_aiSrv.port, claude ? "" : "/v1", claude ? "--anthropic" : ""), "", out, 1000, 40, true); g_aiTestRoute = nullptr;
        if (claude) SetEnvironmentVariableA("ANTHROPIC_API_KEY", 0);
        const bool good = ok && sawTools && sawPicture && sawResult && out.find("All done.") != std::string::npos && out.find("Brush, 30, 60 to 200, 60") != std::string::npos && atPx(100, 60) == HEX(0x00FF00); if (!good) LOG("ai: ask.py (%d %d %d %d) said: %s", ok, sawTools, sawPicture, sawResult, out.substr(0, 1500).c_str());
        check(good, claude ? "AI: connect\\ask.py with a pretend Claude API" : "AI: connect\\ask.py with a pretend local model");
    }
}
#endif

static void aiTests() {
    const int port = g_aiPort, pace = g_aiPace; const std::string key = g_aiKey; const auto a0 = g_achS; g_achTrack = true; deselect(); finishPending(); g_dialogs.clear(); g_cap = CAP_NONE; g_m.down[0] = g_m.down[1] = g_m.down[2] = false;
    const u32 fg = g_fg, bg = g_bg; const int fx = g_fx, pat = g_pattern, tool = g_tool; frames(3);
    check(!g_aiOn && aiLamp() == 0 && g_aiSrv.ls == AI_NOSOCK, "AI: off until you switch it on");
    g_aiPort = 47990; g_aiKey = AT_KEY; g_aiPace = 3; aiSwitch(true, AT_FILE); check(g_aiOn && aiReadFile(AT_FILE).port == g_aiSrv.port && aiReadFile(AT_FILE).key == AT_KEY, "AI: switched on"); if (!g_aiOn) return;
    aiTestLive(); aiTestNet(); aiTestTools();
#ifdef _WIN32
    g_aiPace = 3; aiTestBridge();
#endif
    std::string more; for (auto& k : g_achS.n) { auto i = a0.n.find(k.first); if (i == a0.n.end() || i->second != k.second) more += " " + k.first; } if (g_achS.tools != a0.tools) more += " tools"; if (g_achS.cols != a0.cols) more += " colors"; if (g_achS.fxs != a0.fxs) more += " shaders"; if (g_achS.got != a0.got) more += " unlocked"; if (!more.empty()) LOG("ai: achievements moved:%s", more.c_str());
    check(more.empty(), "AI: what it does earns you no achievements");
    aiSwitch(false); check(!g_aiOn && atDial() == AI_NOSOCK && aiReadFile(AT_FILE).port == 0, "AI: switched off, nothing listens any more");
    g_aiPort = port; g_aiPace = pace; g_aiKey = key; g_achS = a0; g_fg = fg; g_bg = bg; g_fx = fx; g_pattern = pat; setTool(tool); g_aiLastBusy = -100; g_aiLog.clear(); g_aiSay.clear(); atNew(800, 600); frames(2);
}
