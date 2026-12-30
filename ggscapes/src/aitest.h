// aitest.h - the self-test for ai.h: a program that connects over the real network interface of this PC and works everything, and a made-up
// server for models that talks the two ways the real ones do. Frames run on this thread as they do in the window.
#pragma once

struct AiProbe { // the other side, on a thread of its own
    std::string base;
    int id = 0;
    std::string post(const std::string& path, const std::string& body, int& status, const std::string& more = "") {
        wire::Call c;
        std::string got, why;
        status = wire::fetch("POST", base + path, "Content-Type: application/json\r\nX-Client: the test\r\n" + more, body, [&](const char* d, size_t n) { got.append(d, n); }, c, why, 120000);
        return got;
    }
    Json rpc(const std::string& method, const Json& params) {
        int st;
        Json o;
        Json::parse(post("/mcp", Json::obj().set("jsonrpc", "2.0").set("id", ++id).set("method", method).set("params", params).dump(), st), o);
        return o;
    }
    bool bad = false;
    std::string image;
    std::string tool(const std::string& name, const char* args = "{}") {
        Json a;
        if (!Json::parse(args, a)) LOG("FAIL the test's own JSON: %s", args), g_bad++;
        const Json r = rpc("tools/call", Json::obj().set("name", name).set("arguments", a))["result"];
        bad = r["isError"].flag(true);
        image.clear();
        if (r["content"].a.size() > 1) image = r["content"].at(1)["data"].str();
        return r["content"].at(0)["text"].str();
    }
};
static std::string g_aiFake; // what was asked of the made-up model last
static int g_aiFakeN;
static void aiFakeModel(const wire::Request& q, wire::Conn& c) {
    if (q.method == "GET") return c.reply(200, "application/json", "{\"object\":\"list\",\"data\":[{\"id\":\"made-up\"},{\"id\":\"another\"}]}");
    g_aiFake = q.body;
    const int n = g_aiFakeN++;
    c.stream();
    auto say = [&](const char* s) {
        c.send(std::string("data: ") + s + "\n\n");
        Sleep(15);
    };
    if (q.path.find("/messages") != std::string::npos) {
        say("{\"type\":\"message_start\",\"message\":{\"id\":\"m\",\"role\":\"assistant\",\"content\":[]}}");
        if (!n) {
            say("{\"type\":\"content_block_start\",\"index\":0,\"content_block\":{\"type\":\"thinking\",\"thinking\":\"\",\"signature\":\"\"}}");
            say("{\"type\":\"content_block_delta\",\"index\":0,\"delta\":{\"type\":\"thinking_delta\",\"thinking\":\"A night would suit it.\"}}");
            say("{\"type\":\"content_block_delta\",\"index\":0,\"delta\":{\"type\":\"signature_delta\",\"signature\":\"abc123\"}}");
            say("{\"type\":\"content_block_stop\",\"index\":0}");
            say("{\"type\":\"content_block_start\",\"index\":1,\"content_block\":{\"type\":\"text\",\"text\":\"\"}}");
            say("{\"type\":\"content_block_delta\",\"index\":1,\"delta\":{\"type\":\"text_delta\",\"text\":\"I look at it first.\"}}");
            say("{\"type\":\"content_block_start\",\"index\":2,\"content_block\":{\"type\":\"tool_use\",\"id\":\"tu_1\",\"name\":\"screenshot\",\"input\":{}}}");
            say("{\"type\":\"content_block_start\",\"index\":3,\"content_block\":{\"type\":\"tool_use\",\"id\":\"tu_2\",\"name\":\"camera\",\"input\":{}}}");
            say("{\"type\":\"content_block_delta\",\"index\":3,\"delta\":{\"type\":\"input_json_delta\",\"partial_json\":\"{\\\"yaw\\\":\"}}");
            say("{\"type\":\"content_block_delta\",\"index\":3,\"delta\":{\"type\":\"input_json_delta\",\"partial_json\":\" 45}\"}}");
        } else {
            say("{\"type\":\"content_block_start\",\"index\":0,\"content_block\":{\"type\":\"text\",\"text\":\"\"}}");
            say("{\"type\":\"content_block_delta\",\"index\":0,\"delta\":{\"type\":\"text_delta\",\"text\":\"It looks north-east now.\"}}");
        }
        say("{\"type\":\"message_stop\"}");
        return;
    }
    if (!n) {
        say("{\"choices\":[{\"index\":0,\"delta\":{\"role\":\"assistant\",\"content\":\"\",\"tool_calls\":[{\"index\":0,\"id\":\"c1\",\"type\":\"function\",\"function\":{\"name\":\"camera\",\"arguments\":\"{\\\"yaw\\\": 2\"}}]}}]}");
        say("{\"choices\":[{\"index\":0,\"delta\":{\"tool_calls\":[{\"index\":0,\"function\":{\"arguments\":\"70}\"}}]}}]}");
        say("{\"choices\":[{\"index\":0,\"delta\":{\"tool_calls\":[{\"index\":1,\"id\":\"c2\",\"type\":\"function\",\"function\":{\"name\":\"screenshot\",\"arguments\":\"{}\"}}]}}]}");
    } else
        for (const char* w : { "It ", "looks ", "west now." }) say(Json::obj().set("choices", Json::arr().add(Json::obj().set("index", 0).set("delta", Json::obj().set("content", w)))).dump().c_str());
    say("[DONE]");
}

static void aiTest(bool readsOnly) {
    { // the words it is all said in
        Json j, k;
        const std::string t = "{\"a\":[1,-2.5,true,null,\"x\\n\\\"\\u00e9\\ud83d\\ude00\"],\"b\":{\"c\":{}},\"d\":1e3}";
        CHECK(Json::parse(t, j) && Json::parse(j.dump(), k) && j.dump() == k.dump() && j["a"].a.size() == 5 && j["d"].num() == 1000 && j["a"].at(1).num() == -2.5, "JSON comes back as it was: %s", j.dump().c_str());
        int wrong = 0;
        for (const char* b : { "", "{", "[1,]", "{\"a\"}", "\"\\u12\"", "nul", "[1] 2", "{\"a\":1,}", "-", "\"" }) wrong += Json::parse(b, j);
        std::string deep(5000, '[');
        CHECK(!wrong && !Json::parse(deep, j), "broken JSON is refused: %d let through", wrong);
        CHECK(base64("Man") == "TWFu" && base64("Ma") == "TWE=" && base64("M") == "TQ==", "base64");
        const std::string s = wire::lock("sk-not-a-key");
        CHECK(!s.empty() && s.find("sk-not") == std::string::npos && wire::unlock(s) == "sk-not-a-key" && wire::unlock("00ff").empty(), "a key is locked away, %d letters", (int)s.size());
        int n = 0;
        for (const AiTool& d : AI_TOOLS) {
            const Json q = aiSchema(d);
            for (const Json& m : q["required"].a) n += !q["properties"].has(m.s.c_str());
            for (const Json& p : q["properties"].a) n += p["type"].str().empty();
        }
        CHECK(!n, "%d tools, all properly described", AI_N);
        wire::Request q;
        auto from = [&](const char* host, const char* origin) {
            q.head = { { "host", host } };
            if (*origin) q.head.push_back({ "origin", origin });
            return wire::strange(q);
        };
        CHECK(!from("127.0.0.1:47800", "") && !from("localhost:47800", "http://localhost:3000") && from("evil.example:47800", "") && from("127.0.0.1:47800", "https://evil.example") && from("127.0.0.1", "null") && from("127.0.0.1", "http://127.0.0.1.evil.example"), "web pages are turned away");
    }
    A.scan();
    Scene s = firstScene();
    setLand(s, 2, 4, 0);
    A.show(s);
    A.panels = true;
    A.size(1600, 900, 1);
    A.r.sizeWindow(A.W, A.H);
    A.aic.pace = 2;
    g_ai.port = wire::serve(AI_PORT + 100, 20, [](const wire::Request& q, wire::Conn& c) {
        if (!q.path.compare(0, 5, "/fake")) aiFakeModel(q, c);
        else g_ai.answer(q, c);
    });
    CHECK(g_ai.port != 0, "the server runs on port %d", g_ai.port);
    if (!g_ai.port) return;
    AiProbe p;
    p.base = "http://127.0.0.1:" + std::to_string(g_ai.port);
    std::atomic<bool> over{ false };
    std::atomic<int> want{ 0 };
    std::string wantName;
    Input person = {};
    person.x = person.y = -100;
    auto run = [&](std::function<void()> f) { // it on its thread, the frames here
        over = false;
        std::thread t([&] {
            f();
            over = true;
        });
        const double t0 = now_();
        while (!over) {
            const std::vector<UiV>& v = frame(person, 0, 0, 1 / 60.0f, false, false, false);
            person.pressed = person.released = false;
            person.chars.clear();
            person.keys.clear();
            if (want) {
                A.r.sizeWindow(A.W, A.H);
                const u8* b = A.r.grab(&A.f, v, A.vpX, A.vpY, A.vpW, A.vpH, false);
                std::vector<u8> rgb((size_t)A.W * A.H * 3);
                for (size_t i = 0; i < rgb.size() / 3; i++)
                    for (int c = 0; c < 3; c++) rgb[i * 3 + c] = b[i * 4 + c];
                savePng(g_dir + "test_results\\" + wantName + ".png", A.W, A.H, 3, 8, rgb.data(), A.W * 3);
                want = 0;
            }
            if (now_() - t0 > 400) {
                CHECK(false, "it got stuck: %s", g_ai.job ? g_ai.job->tool.c_str() : "no job");
                g_quit = true;
            }
            Sleep(1);
        }
        t.join();
    };
    auto snap = [&](const char* name) {
        wantName = name;
        if (!g_ai.job) Sleep(200); // what was just changed has to be drawn once
        want = 1;
        while (want && !g_quit) Sleep(5);
    };
    auto ok = [&](const char* name, const char* args, const char* expect = "") {
        const std::string t = p.tool(name, args);
        CHECK(!p.bad && t.find(expect) != std::string::npos, "%s %.120s: %.260s", name, args, t.c_str());
        return t;
    };
    auto no = [&](const char* name, const char* args, const char* expect) {
        const std::string t = p.tool(name, args);
        CHECK(p.bad && t.find(expect) != std::string::npos, "refused, %s %.120s: %.200s", name, args, t.c_str());
    };
    run([&] {
        int st;
        const Json i = p.rpc("initialize", Json::obj().set("protocolVersion", "2025-06-18").set("clientInfo", Json::obj().set("name", "test")));
        CHECK(i["result"]["protocolVersion"].str() == "2025-06-18" && i["result"]["serverInfo"]["name"].str() == "ggscapes", "MCP: initialize");
        p.post("/mcp", "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}", st);
        CHECK(st == 202, "a notification gets %d", st);
        CHECK((int)p.rpc("tools/list", Json::obj())["result"]["tools"].a.size() == AI_N, "tools/list");
        CHECK(p.rpc("nonsense", Json::obj())["error"]["code"].num() == -32601, "an unknown method is an error");
        CHECK(p.rpc("tools/call", Json::obj().set("name", "nonsense"))["error"]["code"].num() == -32602, "so is an unknown tool");
        p.post("/mcp", "{", st);
        CHECK(st == 400, "broken JSON gets %d", st);
        p.post("/mcp", "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\"}", st, "Origin: https://evil.example\r\n");
        CHECK(st == 403, "a web page gets %d", st);
        { // the web page of a llama-server on this PC, the way its browser does it
            const std::string o = "Origin: http://127.0.0.1:8080\r\n", yes = "Access-Control-Allow-Origin: http://127.0.0.1:8080\r\n";
            std::string why, got;
            auto take = [&](const char* d, size_t n) { got.append(d, n); };
            wire::Call a, b, c, d;
            st = wire::fetch("OPTIONS", p.base + "/mcp", o + "Access-Control-Request-Method: POST\r\nAccess-Control-Request-Headers: content-type,mcp-protocol-version,mcp-session-id\r\n", "", take, a, why, 10000);
            CHECK(st == 200 && a.head.find(yes) != std::string::npos && a.head.find("Allow-Headers: content-type,mcp-protocol-version,mcp-session-id") != std::string::npos && a.head.find("Allow-Methods: GET, POST") != std::string::npos, "a browser that asks first is let in: %d", st);
            got.clear();
            st = wire::fetch("POST", p.base + "/mcp", o + "Content-Type: application/json\r\nAccept: application/json, text/event-stream\r\n", "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\",\"clientInfo\":{\"name\":\"llama page\"}}}", take, b, why, 10000);
            const size_t s0 = b.head.find("Mcp-Session-Id: ");
            CHECK(st == 200 && got.find("serverInfo") != std::string::npos && b.head.find(yes) != std::string::npos && b.head.find("Expose-Headers: Mcp-Session-Id") != std::string::npos && s0 != std::string::npos, "and connects");
            const std::string ses = s0 == std::string::npos ? "" : b.head.substr(s0, b.head.find("\r\n", s0) - s0 + 2);
            got.clear();
            st = wire::fetch("POST", p.base + "/mcp", o + ses + "Content-Type: application/json\r\nAccept: application/json, text/event-stream\r\n", "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"state\",\"arguments\":{},\"_meta\":{\"progressToken\":1}}}", take, c, why, 60000);
            CHECK(st == 200 && c.head.find(yes) != std::string::npos && got.find("camera") != std::string::npos && g_ai.lastWho == "llama page", "and uses a tool, live, as %s", g_ai.lastWho.c_str());
            st = wire::fetch("OPTIONS", p.base + "/mcp", "Origin: https://evil.example\r\nAccess-Control-Request-Method: POST\r\n", "", take, d, why, 10000);
            CHECK(st == 403 && d.head.find("Access-Control") == std::string::npos, "a page from elsewhere is not: %d", st);
        }
        const std::string r = p.post("/api/state", "", st);
        CHECK(st == 200 && r.find("\"ok\":true") != std::string::npos, "plain HTTP: %.300s", r.c_str());
        ok("wait", "{}", "grown");
        ok("state", "{}", "\"camera\"");
        const std::string c = ok("controls", "{\"words\":true}", "[undo]");
        CHECK(c.find("[tabSkies]") != std::string::npos && c.find("slider") != std::string::npos, "controls has %d letters", (int)c.size());
        ok("screenshot", "{\"why\":\"see where we are\"}", "1280 x 720");
        CHECK(p.image.size() > 20000 && !p.image.compare(0, 4, "/9j/"), "a .jpg of %d KB", (int)(p.image.size() * 3 / 4 / 1024));
        no("click", "{\"target\":\"no such thing\"}", "no control");
        no("set", "{\"target\":\"undo\"}", "needs value");
        no("show", "{\"what\":\"lands\",\"name\":\"zzz\"}", "nothing called");
        ok("node_types", "{\"type\":\"noise, scatter\"}", "inputs");
        ok("nodes", "{}", "world");
        ok("catalog", "{\"what\":\"objects\",\"find\":\"pine\"}", "ine");
    });
    if (readsOnly) {
        wire::unserve();
        return;
    }
    // every kind of control, and whether what it says is so
    run([&] {
        ok("set", "{\"target\":\"blocks\",\"value\":\"2 m\"}");
        CHECK(A.s.lay.block == 2, "in blocks of %.0f m", A.s.lay.block);
        ok("undo", "{}", "1 taken back");
        CHECK(A.s.lay.block == 0, "and back");
        ok("undo", "{\"steps\":-1}", "1 done again");
        CHECK(A.s.lay.block == 2, "and again");
        ok("undo", "{}");
        const std::string l = p.tool("controls", "{\"kind\":\"slider\"}");
        int n = 0, good = 0;
        for (size_t at = 0; (at = l.find("\n[", at)) != std::string::npos && n < 8; at++) { // some sliders, each to somewhere in its range
            const std::string id = l.substr(at + 2, l.find(']', at) - at - 2), row = l.substr(at + 1, l.find('\n', at + 1) - at - 1);
            double lo, hi;
            const size_t q = row.rfind(" to "), o = row.rfind('(', q);
            if (q == std::string::npos || o == std::string::npos || sscanf(row.c_str() + o, "(%lf to %lf)", &lo, &hi) != 2) continue;
            n++;
            const std::string v = numText(floor(lo + (hi - lo) * .4));
            const std::string t = p.tool("set", Json::obj().set("target", id).set("value", v).dump().c_str());
            const size_t is = t.find(" is now ");
            const bool fine = !p.bad && is != std::string::npos && fabs(atof(t.c_str() + is + 8) - atof(v.c_str())) < (hi - lo) * .02 + .01;
            if (!fine) LOG("  %s to %s: %s", id.c_str(), v.c_str(), t.c_str());
            good += fine;
        }
        CHECK(n > 3 && good == n, "%d of %d sliders went where they were sent", good, n);
        ok("click", "{\"target\":\"tabSkies\"}");
        CHECK(A.tab == TAB_SKIES, "the tab changed");
        ok("show", "{\"what\":\"styles\",\"name\":\"Halo\"}");
        ok("show", ("{\"what\":\"skies\",\"name\":\"" + App::skyName(4) + "\"}").c_str());
        CHECK(A.s.sky.id == 4, "the sky is %s", App::skyName(A.s.sky.id).c_str());
        ok("show", Json::obj().set("what", "lands").set("name", std::string(GENS[1].name) + ": " + GENS[1].presets[2]).dump().c_str());
        CHECK(A.s.land.gen == 1 && A.s.land.preset == 2, "the land is %s", GENS[A.s.land.gen].presets[A.s.land.preset]);
        ok("show", Json::obj().set("what", "lands").set("name", GENS[2].presets[4]).dump().c_str());
        CHECK(A.s.land.gen == 2 && A.s.land.preset == 4, "the land is %s", GENS[A.s.land.gen].presets[A.s.land.preset]);
        ok("wait", "{\"seconds\":120}");
        ok("camera", "{\"x\":256,\"z\":256,\"yaw\":90,\"pitch\":-25,\"distance\":300}", "looking at 256");
        CHECK(fabsf(A.cam.yaw - PI / 2) < .02f && fabsf(A.cam.dist - 300) < 1, "the camera looks east from %.0f m", A.cam.dist);
        const float yaw = A.cam.yaw;
        ok("drag", "{\"points\":[[600,300],[700,310]]}");
        CHECK(fabsf(A.cam.yaw - yaw) > .02f, "dragging turned it by %.2f", A.cam.yaw - yaw);
        const float dist = A.cam.dist;
        ok("scroll", "{\"amount\":3}");
        CHECK(A.cam.dist < dist, "the wheel went from %.0f to %.0f m", dist, A.cam.dist);
        const vec3 at = A.cam.p;
        ok("key", "{\"keys\":\"w\",\"seconds\":0.4}");
        CHECK(len(A.cam.p - at) > .5f, "w flew %.1f m", len(A.cam.p - at));
        ok("ground", "{\"x\":256,\"z\":256}", "ground_m");
    });
    run([&] { // the land itself
        ok("camera", "{\"frame\":true}");
        ok("place", "{\"item\":\"mesh:tree_green\",\"at\":[[250,250],[262,256],[256,268]],\"size\":2}", "placed 3");
        int put = 0;
        if (A.s.edits)
            for (auto& t : A.s.edits->t) put += (int)t.second->put.size();
        CHECK(put == 3, "%d things stand there", put);
        ok("undo", "{}", "1 taken back");
        float y0 = 0, y1 = 0;
        A.groundAt(240, 240, y0);
        ok("brush", "{\"tool\":\"raise\",\"path\":[[240,240]],\"radius\":30,\"strength\":1,\"seconds\":2}", "brushed");
        ok("wait", "{}");
        A.groundAt(240, 240, y1);
        CHECK(y1 > y0 + 1, "the ground rose from %.1f to %.1f m", y0, y1);
        no("brush", "{\"tool\":\"melt\",\"path\":[[1,1]]}", "tool is one of");
        ok("road", "{\"points\":[[180,250],[256,262],[330,256]]}", "m long");
        CHECK(A.s.edits && A.s.edits->roads.size() == 1, "there is a road");
        ok("wait", "{\"seconds\":120}");
        ok("save", "{\"name\":\"made by a robot\"}");
        ok("catalog", "{\"what\":\"saved\"}", "made by a robot");
        ok("export", "{\"what\":\"picture\"}", "wrote exports");
        no("drop", "{\"path\":\"C:/nowhere/x.hdr\"}", "no file");
        std::vector<float> px(64 * 32 * 3, .5f);
        saveHdr(g_dir + "test_results\\dropped.hdr", 64, 32, px.data());
        ok("drop", Json::obj().set("path", g_dir + "test_results\\dropped.hdr").dump().c_str(), "in the catalog");
        CHECK(A.s.sky.id >= SKY_PIC, "the sky is the picture");
        ok("undo", "{}");
    });
    run([&] { // nodes
        ok("node_add", "{\"type\":\"noise\",\"label\":\"mine\"}", "this is node");
        const int me = (int)A.s.graph->n.size() - 1;
        CHECK(A.s.graph->n[me].label == "mine", "the node is there");
        ok("node_add", ("{\"type\":\"math\",\"in\":{\"a\":" + std::to_string(me) + "}}").c_str());
        CHECK(A.s.graph->n[me + 1].in[0] == me, "wired up at once");
        ok("node_set", ("{\"node\":" + std::to_string(me + 1) + ",\"params\":{\"b\":12}}").c_str(), "12");
        no("node_set", ("{\"node\":" + std::to_string(me + 1) + ",\"params\":{\"wobble\":12}}").c_str(), "has no parameter");
        no("node_connect", ("{\"from\":" + std::to_string(me + 1) + ",\"to\":" + std::to_string(me) + "}").c_str(), "");
        ok("node_remove", ("{\"node\":" + std::to_string(me + 1) + ",\"input\":\"a\"}").c_str(), "pulled out");
        ok("node_connect", ("{\"from\":" + std::to_string(me) + ",\"to\":" + std::to_string(me + 1) + "}").c_str(), "feeds");
        ok("drag", ("{\"from\":\"node:" + std::to_string(me) + "\",\"points\":[[700,640]]}").c_str());
        ok("node_remove", ("{\"node\":" + std::to_string(me + 1) + "}").c_str(), "deleted");
        no("graph_write", "{\"nodes\":[{\"type\":\"noise\"}]}", "world is missing");
        A.aic.pace = 1;
        A.aiOpen = true;
        std::atomic<bool> built{ false };
        std::thread watch([&] {
            while (A.s.graph->n.size() != 5 && !g_quit) Sleep(1);
            snap("robot_page");
            built = true;
        });
        ok("graph_write", "{\"why\":\"green hills with a stand of trees\",\"nodes\":[{\"type\":\"noise\",\"label\":\"hills\"},{\"type\":\"levels\",\"in\":[0]},{\"type\":\"erosion\",\"in\":{\"height\":1}},{\"type\":\"slope\",\"in\":{\"height\":2},\"label\":\"cliffs\"},{\"type\":\"world\",\"in\":{\"height\":2}},{\"type\":\"paint\",\"in\":{\"mask\":3}},{\"type\":\"scatter\",\"what\":\"mesh:tree_green\"}]}", "built 7 nodes");
        watch.join();
        CHECK(A.s.graph->n.size() == 7 && A.s.graph->n[4].in[0] == 2 && A.s.graph->n[5].in[0] == 3 && !A.oneStep, "the graph is what was asked for");
        ok("undo", "{}", "1 taken back");
        CHECK(A.s.graph->n.size() != 7, "and it goes back in one step");
        A.aic.pace = 2;
        ok("say", "{\"text\":\"That is the whole tour. The old land is back.\"}");
        ok("screenshot", "{}");
        snap("robot_live");
    });
    run([&] { // told while it happens, called off, stopped by the person
        int st;
        const std::string l = p.post("/mcp", "{\"jsonrpc\":\"2.0\",\"id\":77,\"method\":\"tools/call\",\"params\":{\"name\":\"brush\",\"arguments\":{\"tool\":\"smooth\",\"path\":[[200,200],[300,300]],\"seconds\":2},\"_meta\":{\"progressToken\":\"t\"}}}", st, "Accept: application/json, text/event-stream\r\n");
        int n = 0;
        for (size_t at = 0; (at = l.find("notifications/progress", at)) != std::string::npos; at++) n++;
        CHECK(n > 3 && l.find("\"id\":77") != std::string::npos, "%d reports on the way, and the answer", n);
        A.aic.pace = 0;
        std::thread stop([&] {
            Sleep(500);
            person.keys.push_back(VK_ESCAPE);
        });
        const double t0 = now_();
        no("drag", "{\"points\":[[600,300],[700,300]],\"seconds\":20}", "Stop");
        stop.join();
        CHECK(now_() - t0 < 5 && !g_hands.on && !g_hands.in.down, "Esc stopped it after %.1f s, and the button is up", now_() - t0);
        no("state", "{}", "Stop");
        g_ai.goOn();
        ok("state", "{}");
        A.aic.pace = 2;
    });
    for (int kind = 0; kind < 2; kind++) { // a model asked from the window
        A.aic.who = kind ? 3 : 4;
        A.aic.url[A.aic.who] = p.base + "/fake/v1";
        A.aic.model[A.aic.who] = kind ? "claude-test" : "";
        A.aic.key[A.aic.who] = "sk-test";
        A.aic.sees = true;
        g_ai.turns.clear();
        g_aiFakeN = 0;
        run([&] {
            g_ai.think(kind ? "Look north-east" : "Look west");
            for (int i = 0; i < 3000 && g_ai.brainBusy; i++) Sleep(10);
        });
        float yaw = A.cam.yaw * 180 / PI;
        yaw -= 360 * floorf(yaw / 360);
        Json q;
        const bool read = Json::parse(g_aiFake, q);
        CHECK(!g_ai.brainBusy && g_aiFakeN == 2 && fabsf(yaw - (kind ? 45 : 270)) < 1.5f, "%s: it turned the camera to %.0f in %d rounds", kind ? "Claude's way" : "OpenAI's way", yaw, g_aiFakeN);
        const Json& m = q["messages"];
        if (kind) {
            const Json &a = m.at(1)["content"], &b = m.at(2)["content"];
            CHECK(read && m.a.size() == 3 && a.a.size() == 4 && a.at(0)["signature"].str() == "abc123" && a.at(0)["thinking"].str() == "A night would suit it." && a.at(3)["input"]["yaw"].num() == 45 && b.a.size() == 2 && b.at(0)["type"].str() == "tool_result" && b.at(0)["tool_use_id"].str() == "tu_1" && b.at(0)["content"].at(1)["type"].str() == "image" && b.at(1)["tool_use_id"].str() == "tu_2", "  its own words, both answers and the picture go back");
        } else
            CHECK(read && q["model"].str() == "made-up" && m.a.size() == 6 && m.at(2)["tool_calls"].a.size() == 2 && m.at(3)["role"].str() == "tool" && m.at(3)["tool_call_id"].str() == "c1" && m.at(4)["tool_call_id"].str() == "c2" && m.at(5)["content"].at(1)["type"].str() == "image_url", "  its own words, both answers and the picture go back, %d messages", (int)m.a.size());
        CHECK((int)q["tools"].a.size() == AI_N && !g_ai.steps.empty() && g_ai.steps.back().line.find("now.") != std::string::npos, "  and it said: %s", g_ai.steps.back().line.c_str());
    }
    run([&] { // the page itself
        A.aiOpen = true;
        g_ai.page_ = 1;
        snap("robot_connect");
        g_ai.page_ = 2;
        g_ai.list();
        while (g_ai.listing) Sleep(10);
        snap("robot_model");
        CHECK(g_ai.models.size() == 2, "its models are listed");
        g_ai.page_ = 0;
        A.aiOpen = false;
    });
    { // the bridge that desktop programs start: lines in, lines out
        HANDLE r0, w0, r1, w1;
        CreatePipe(&r0, &w0, 0, 1 << 16);
        CreatePipe(&r1, &w1, 0, 1 << 20);
        g_aiTestPort = g_ai.port;
        std::string got;
        run([&] {
            std::thread b([&] {
                aiBridge(r0, w1);
                CloseHandle(w1);
            });
            const std::string in = "{\"jsonrpc\":\"2.0\",\"id\":0,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\",\"clientInfo\":{\"name\":\"desk\"}}}\n{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\"}\r\n{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"state\",\"arguments\":{},\"_meta\":{\"progressToken\":5}}}\n";
            DWORD n;
            WriteFile(w0, in.data(), (DWORD)in.size(), &n, 0);
            CloseHandle(w0);
            char d[4096];
            while (ReadFile(r1, d, sizeof d, &n, 0) && n) got.append(d, n);
            b.join();
        });
        g_quit = false;
        g_aiTestPort = 0;
        int lines = 0, fine = 0;
        bool state = false;
        for (const std::string& l : aiSplit(got, '\n')) {
            Json j;
            if (l.empty()) continue;
            lines++;
            fine += Json::parse(l, j) && j["jsonrpc"].str() == "2.0";
            state = state || (j["id"].num(-1) == 2 && j["result"]["content"].at(0)["text"].str().find("camera") != std::string::npos);
        }
        CHECK(lines == 3 && fine == 3 && state && g_ai.lastWho == "desk", "the bridge: %d lines, all JSON, and the state came through for %s", lines, g_ai.lastWho.c_str());
        CloseHandle(r0);
        CloseHandle(r1);
    }
    wire::unserve();
    g_ai.port = 0;
    A.panels = false;
}
