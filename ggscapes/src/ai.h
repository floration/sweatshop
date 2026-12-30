// ai.h - lets an AI use the program the way a person does, in plain sight. Programs like Claude Desktop connect by MCP, scripts and other
// software by plain HTTP, and a model on this PC or behind a key can be asked right in the window. Whatever they want is put into one
// line and done by the frame loop, one small step per frame, with a pointer that can be watched. Included by main.cpp after App.
#pragma once
#include <condition_variable>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include "aitools.h"

static const int AI_PORT = 47800, AI_PORTS = 10;
static const wchar_t* const AI_PROP = L"ggscapes_ai_port"; // on the window: where the server is, for the bridge
static const UINT AI_KNOCK = WM_APP + 7;                   // the bridge would like the server to be switched on
static std::atomic<bool> g_quit{ false };

struct AiJob { // one thing that was asked for
    std::string tool, who;
    Json args;
    std::string text, image; // the answer, and a .jpg
    bool bad = false, done = false, cut = false;
    std::vector<std::string> news;
    std::mutex m;
    std::condition_variable cv;
};
typedef std::shared_ptr<AiJob> AiJobP;
enum { AI_GOING, AI_DONE, AI_WRONG, AI_SAID, AI_THINKS };
struct AiStep {
    int id;
    std::string who, line, sub;
    double t0, t1;
    int state;
};
static std::string plain(const std::string& t) { // what the font has: no curly quotes, no emoji
    std::string o;
    for (size_t i = 0; i < t.size(); i++) {
        const u8 c = (u8)t[i];
        if (c == '\n' || c == '\r' || c == '\t') o += o.empty() || o.back() == ' ' ? "" : " ";
        else if (c >= 32 && c < 127) o += (char)c;
        else if (c == 0xE2 && i + 2 < t.size() && (u8)t[i + 1] == 0x80) {
            const u8 e = (u8)t[i + 2];
            o += e == 0x98 || e == 0x99 ? "'" : e == 0x9C || e == 0x9D ? "\"" : e == 0xA6 ? "..." : e >= 0x90 && e <= 0x95 ? "-" : "";
            i += 2;
        }
    }
    return o;
}
static std::string shortly(const std::string& t, size_t n) { return t.size() <= n ? t : t.substr(0, n - 3) + "..."; }
static std::string numText(double v) {
    char b[40];
    snprintf(b, sizeof b, "%.4f", v);
    std::string s = b;
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
    return s == "-0" ? "0" : s;
}
static bool colorOf(const Json& j, float* c) { // "#rrggbb" or [r, g, b]
    if (j.t == Json::ARR && j.a.size() == 3) {
        for (int i = 0; i < 3; i++) c[i] = (float)j.a[i].num();
        return true;
    }
    std::string t = j.str();
    if (!t.empty() && t[0] == '#') t.erase(0, 1);
    char* e = 0;
    const u32 q = (u32)strtoul(t.c_str(), &e, 16);
    if (t.size() != 6 || *e) return false;
    const Col k = hex(q);
    c[0] = k.r, c[1] = k.g, c[2] = k.b;
    return true;
}
static std::vector<vec3> pointsOf(const Json& j0) { // [[a, b], ...], also as text, or flat, or as {x, z}
    std::vector<vec3> o;
    Json j = j0;
    if (j.t == Json::STR) Json::parse(j0.s, j);
    if (j.t != Json::ARR) return o;
    if (!j.a.empty() && j.a[0].isNum()) {
        for (size_t i = 0; i + 1 < j.a.size(); i += 2) o.push_back(V((float)j.a[i].num(), 0, (float)j.a[i + 1].num()));
        return o;
    }
    for (const Json& p : j.a)
        if (p.t == Json::ARR && p.a.size() >= 2) o.push_back(V((float)p.a[0].num(), 0, (float)p.a[p.a.size() > 2 ? 2 : 1].num()));
        else if (p.t == Json::OBJ && p.has("x")) o.push_back(V((float)p["x"].num(), 0, (float)(p.has("z") ? p["z"] : p["y"]).num()));
    return o;
}
static void toClipboard(HWND w, const std::string& t) {
    if (!OpenClipboard(w)) return;
    EmptyClipboard();
    const std::wstring s = wide(t);
    if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * 2)) {
        memcpy(GlobalLock(g), s.c_str(), (s.size() + 1) * 2);
        GlobalUnlock(g);
        SetClipboardData(CF_UNICODETEXT, g);
    }
    CloseClipboard();
}
static std::string fromClipboard(HWND w) {
    std::string o;
    if (!OpenClipboard(w)) return o;
    if (HANDLE h = GetClipboardData(CF_UNICODETEXT))
        if (const wchar_t* p = (const wchar_t*)GlobalLock(h)) {
            for (int i = 0; p[i] && i < 2000; i++)
                if (p[i] >= 32 && p[i] < 127) o += (char)p[i];
            GlobalUnlock(h);
        }
    CloseClipboard();
    return o;
}

struct Ai {
    typedef Ui::Ctl Ctl;
    // ---- what the threads share, under mx
    std::mutex mx;
    std::condition_variable evCv;
    std::deque<AiJobP> queue;
    std::deque<AiStep> steps;
    std::deque<std::pair<int, std::string>> events;
    std::map<std::string, std::string> sessions; // MCP: who is who
    std::map<std::string, AiJobP> calls;         // to call one off
    std::string lastWho;
    int stepN = 0, evN = 0, count = 0;
    bool paused = false, halted = false, greet = false;
    // ---- the frame loop's
    HWND wnd = 0;
    int port = 0;
    bool asking = false; // a program knocked
    AiJobP job;
    int step_ = -1; // the line that shows the job
    std::deque<std::function<bool()>> todo;
    std::vector<std::function<bool()>> fresh;
    bool handy = false, failed = false, begun = false;
    std::string out, img, noteWas;
    float noteTWas = 0, dt = 0, aimA = 0;
    double typedT = -10, lastT = -100;
    Ctl aimAt = {};

    // ---- the lines that show what goes on, and the same as events for whoever listens
    void event_(const AiStep& s) {
        static const char* const N[] = { "running", "done", "failed", "said", "thinking" };
        events.push_back({ evN++, Json::obj().set("step", s.id).set("who", s.who).set("state", N[s.state]).set("text", s.line).set("detail", s.sub).set("seconds", (s.t1 > 0 ? s.t1 : now_()) - s.t0).dump() });
        if (events.size() > 500) events.pop_front();
        evCv.notify_all();
    }
    int note(const std::string& who, const std::string& line, int state) {
        std::lock_guard<std::mutex> l(mx);
        steps.push_back({ stepN++, plain(who), plain(line), "", now_(), state == AI_SAID ? now_() : 0, state });
        if (steps.size() > 300) steps.pop_front();
        event_(steps.back());
        return steps.back().id;
    }
    void change(int id, const std::string& sub, int state = -1, const std::string& line = "") {
        std::lock_guard<std::mutex> l(mx);
        for (AiStep& s : steps)
            if (s.id == id) {
                s.sub = plain(sub);
                if (state >= 0) s.state = state, s.t1 = now_();
                if (!line.empty()) s.line = plain(line);
                event_(s);
            }
    }
    void tell(const std::string& t) { // where the job is right now
        if (!job) return;
        change(step_, t);
        std::lock_guard<std::mutex> l(job->m);
        job->news.push_back(t);
        job->cv.notify_all();
    }

    // ---- asked from any thread: waits until it is done
    void carry(const AiJobP& j, const std::function<void(const std::string&)>& news) {
        {
            std::lock_guard<std::mutex> l(mx);
            if (halted || queue.size() > 40) {
                j->bad = j->done = true;
                j->text = halted ? "The person at the program pressed Stop. Nothing more is done until they press Go on: ask them." : "too many things were asked for at once";
                return;
            }
            queue.push_back(j);
            lastWho = j->who;
            greet = true;
        }
        std::unique_lock<std::mutex> l(j->m);
        for (;;) {
            j->cv.wait_for(l, std::chrono::milliseconds(250));
            while (!j->news.empty()) {
                const std::string t = j->news.front();
                j->news.erase(j->news.begin());
                l.unlock();
                if (news) news(t);
                l.lock();
            }
            if (j->done) return;
            if (g_quit) {
                j->bad = true, j->text = "the program was closed";
                return;
            }
        }
    }
    static void over(const AiJobP& j, const std::string& text, bool bad) {
        std::lock_guard<std::mutex> l(j->m);
        j->text = text, j->bad = bad, j->done = true;
        j->cv.notify_all();
    }
    void stop() {
        std::deque<AiJobP> q;
        {
            std::lock_guard<std::mutex> l(mx);
            halted = true;
            paused = false;
            q.swap(queue);
        }
        for (const AiJobP& j : q) over(j, "The person at the program pressed Stop.", true);
        if (job) {
            std::lock_guard<std::mutex> l(job->m);
            job->cut = true;
        }
        brainStop = true;
        call.cut();
    }
    void goOn() {
        std::lock_guard<std::mutex> l(mx);
        halted = paused = false;
    }

    // ---- the web server
    void answer(const wire::Request& q, wire::Conn& c) {
        if (wire::strange(q)) return c.reply(403, "text/plain", "only programs on this PC may use this\n");
        std::string path = q.path.substr(0, q.path.find('?'));
        while (path.size() > 1 && path.back() == '/') path.pop_back();
        const std::string name = shortly(plain(q.get("x-client")), 40);
        if (path == "/mcp") return mcp(q, c, name);
        if (path == "/events" && q.method == "GET") return listen(c);
        if (path == "/api/tools" && q.method == "GET") return c.reply(200, "application/json", aiFunctions().dump());
        if (!path.compare(0, 5, "/api/") && q.method == "POST") {
            auto j = std::make_shared<AiJob>();
            j->tool = path.substr(5);
            j->who = name.empty() ? "a script" : name;
            if (!aiTool(j->tool)) return c.reply(404, "application/json", Json::obj().set("ok", false).set("text", "there is no tool called " + j->tool).dump());
            if (!q.body.empty() && (!Json::parse(q.body, j->args) || j->args.t != Json::OBJ)) return c.reply(400, "application/json", "{\"ok\":false,\"text\":\"the body has to be a JSON object\"}");
            carry(j, nullptr);
            Json o = Json::obj().set("ok", !j->bad).set("text", j->text);
            if (!j->image.empty()) o.set("image", "data:image/jpeg;base64," + base64(j->image));
            return c.reply(200, "application/json", o.dump());
        }
        if (path == "/" && q.method == "GET") return c.reply(200, "text/plain", "ggscapes for AI\n\nPOST /mcp          Model Context Protocol, Streamable HTTP\nGET  /api/tools    the tools, as OpenAI functions\nPOST /api/<tool>   does one of them: a JSON object with its parameters\nGET  /events       every step while it happens, as server-sent events\n");
        c.reply(path == "/api/tools" || path == "/events" || path == "/" ? 405 : 404, "text/plain", "not here\n");
    }
    void listen(wire::Conn& c) {
        if (!c.stream()) return;
        std::unique_lock<std::mutex> l(mx);
        int at = evN;
        double beat = now_();
        while (!g_quit) {
            evCv.wait_for(l, std::chrono::milliseconds(500));
            std::string d;
            for (const auto& e : events)
                if (e.first >= at) d += "data: " + e.second + "\n\n";
            at = evN;
            if (d.empty() && now_() - beat > 10) d = ": still here\n\n";
            if (d.empty()) continue;
            beat = now_();
            l.unlock();
            const bool ok = !c.gone() && c.send(d);
            l.lock();
            if (!ok) return;
        }
    }
    static Json resultOf(const AiJob& j) {
        Json r = mcpText(j.text, j.bad);
        if (!j.image.empty()) r.get("content")->add(Json::obj().set("type", "image").set("data", base64(j.image)).set("mimeType", "image/jpeg"));
        return r;
    }
    void mcp(const wire::Request& q, wire::Conn& c, const std::string& name) {
        if (q.method == "DELETE") return c.reply(200, "", "");
        if (q.method != "POST") return c.reply(405, "text/plain", "POST only\n", "Allow: POST, DELETE\r\n");
        Json m;
        if (!Json::parse(q.body, m)) return c.reply(400, "application/json", rpcError(Json(), -32700, "that is not JSON").dump());
        const std::string ses = q.get("mcp-session-id");
        std::string who = name, more;
        {
            std::lock_guard<std::mutex> l(mx);
            auto it = sessions.find(ses);
            if (who.empty() && it != sessions.end()) who = it->second;
        }
        if (who.empty()) who = "an MCP program";
        std::vector<Json> all = m.t == Json::ARR ? m.a : std::vector<Json>(1, m);
        std::vector<Json> back;
        for (const Json& one : all) {
            Json o;
            if (one["method"].str() == "initialize") {
                const Json& i = one["params"]["clientInfo"];
                who = shortly(plain(i.has("title") ? i["title"].str() : i["name"].str("an MCP program")), 40);
                LARGE_INTEGER t;
                QueryPerformanceCounter(&t);
                char id[40];
                snprintf(id, sizeof id, "%08x%08x", hash2((int)t.LowPart, (int)GetTickCount(), 71), hash2((int)t.LowPart, (int)t.HighPart, 72));
                more = std::string("Mcp-Session-Id: ") + id + "\r\n";
                std::lock_guard<std::mutex> l(mx);
                if (sessions.size() > 200) sessions.clear();
                sessions[id] = who;
                lastWho = who;
            }
            if (one["method"].str() == "notifications/cancelled") {
                std::lock_guard<std::mutex> l(mx);
                auto it = calls.find(who + one["params"]["requestId"].dump());
                if (it != calls.end()) {
                    std::lock_guard<std::mutex> l2(it->second->m);
                    it->second->cut = true;
                }
            }
            if (mcpAnswer(one, o)) {
                if (o.t != Json::NUL) back.push_back(o);
                continue;
            }
            auto j = std::make_shared<AiJob>();
            j->tool = one["params"]["name"].str();
            j->args = one["params"]["arguments"];
            j->who = who;
            const std::string key = who + one["id"].dump();
            {
                std::lock_guard<std::mutex> l(mx);
                calls[key] = j;
            }
            const Json tok = one["params"]["_meta"]["progressToken"];
            const bool live = tok.t != Json::NUL && all.size() == 1 && q.get("accept").find("text/event-stream") != std::string::npos;
            if (live) c.stream();
            int n = 0;
            carry(j, live ? std::function<void(const std::string&)>([&](const std::string& t) {
                c.send("event: message\ndata: " + Json::obj().set("jsonrpc", "2.0").set("method", "notifications/progress").set("params", Json::obj().set("progressToken", tok).set("progress", ++n).set("message", t)).dump() + "\n\n");
            }) : nullptr);
            {
                std::lock_guard<std::mutex> l(mx);
                calls.erase(key);
            }
            const Json r = rpcAnswer(one["id"], resultOf(*j));
            if (live) {
                c.send("event: message\ndata: " + r.dump() + "\n\n");
                return;
            }
            back.push_back(r);
        }
        if (back.empty()) return c.reply(202, "", "", more);
        Json o = Json::arr();
        for (const Json& b : back) o.add(b);
        c.reply(200, "application/json", m.t == Json::ARR ? o.dump() : back[0].dump(), more);
    }
    void serve(bool on) {
        if (on && !port) {
            port = wire::serve(AI_PORT, AI_PORTS, [this](const wire::Request& q, wire::Conn& c) { answer(q, c); });
            if (!port) A.say("the server for AI programs could not be started");
        } else if (!on && port) {
            wire::unserve();
            port = 0;
        }
        if (wnd) SetPropW(wnd, AI_PROP, (HANDLE)(size_t)port);
        asking = false;
    }

    // ---- small steps, one a frame
    void then(std::function<bool()> f) { fresh.push_back(f); }
    void once(std::function<void()> f) {
        then([f] { return f(), true; });
    }
    void frames(int n) {
        then([n]() mutable { return n-- <= 0; });
    }
    void fail(const std::string& why) {
        failed = true;
        out = why;
    }
    float q() const { return tmin(1.0f, 1280.0f / tmax(A.W, A.H)); } // positions are given in a picture at most 1280 wide
    float slow() const { return A.aic.pace == 0 ? 2.2f : A.aic.pace == 1 ? 1.0f : 0.0f; }
    void hands() {
        if (!handy) {
            handy = true;
            Input& in = g_hands.in;
            if (in.x < 1 || in.y < 1 || in.x > A.W || in.y > A.H) in.x = A.vpX + A.vpW * .5f, in.y = A.vpY + A.vpH * .5f;
        }
    }
    void glide(float x, float y, float secs = -1) {
        float t = 0, x0 = 0, y0 = 0;
        bool first = true;
        then([=]() mutable {
            hands();
            Input& in = g_hands.in;
            if (first) {
                first = false, x0 = in.x, y0 = in.y;
                const float far_ = sqrtf((x - x0) * (x - x0) + (y - y0) * (y - y0));
                if (secs < 0) secs = far_ < 2 ? 0 : (.12f + .38f * tmin(1.0f, far_ / tmax(A.W, 1))) * slow();
            }
            t += dt;
            const float u = secs <= 0 ? 1 : tmin(1.0f, t / secs), e = u * u * (3 - 2 * u);
            in.x = lerpf(x0, x, e), in.y = lerpf(y0, y, e);
            return u >= 1;
        });
    }
    void press(int b = 0, bool dbl = false) {
        once([=] {
            hands();
            Input& in = g_hands.in;
            if (b == 0) in.down = in.pressed = true, in.dbl = dbl;
            else if (b == 1) in.rdown = in.rpressed = true;
            else g_hands.mid = true;
        });
    }
    void letGo(int b = 0) {
        once([=] {
            Input& in = g_hands.in;
            if (b == 0) in.down = false, in.released = true;
            else if (b == 1) in.rdown = false;
            else g_hands.mid = false;
        });
    }
    void mods(bool shift, bool ctrl) {
        once([=] {
            g_hands.in.shift = shift, g_hands.in.ctrl = ctrl;
            g_hands.held[VK_SHIFT] = shift, g_hands.held[VK_CONTROL] = ctrl;
        });
    }
    void hold(float secs) {
        float t = 0;
        then([=]() mutable { return (t += dt) >= secs * slow(); });
    }
    void click(int b = 0) {
        press(b);
        hold(.05f);
        letGo(b);
        frames(2);
    }
    static int buttonOf(const Json& j) { return j.str() == "right" ? 1 : j.str() == "middle" ? 2 : 0; }

    // ---- finding a control
    std::string labelOf(const Ctl& c) const {
        if (!c.label.empty()) return c.label;
        std::string o;
        for (const Ui::Word& w : A.ui.words)
            if (w.layer == c.layer && w.x >= c.x && w.x <= c.x + c.w && w.y >= c.y && w.y <= c.y + c.h + 2) o += (o.empty() ? "" : " ") + w.t;
        return o;
    }
    static int topLayer() { return A.pop.on ? 1 : 0; }
    std::string nameThem(const std::vector<const Ctl*>& v) const {
        std::string o;
        for (size_t i = 0; i < v.size() && i < 10; i++) o += (i ? ", " : "") + v[i]->id + " (" + (v[i]->section.empty() ? "" : v[i]->section + ": ") + labelOf(*v[i]) + ")";
        return o;
    }
    bool find(const std::string& t, Ctl& o, std::string& why, const char* kind = 0) const {
        const std::string w = small_(t);
        std::vector<const Ctl*> hit[4];
        for (const Ctl& c : A.ui.ctl) {
            if (c.layer != topLayer() || (kind && c.kind != kind)) continue;
            if (c.id == t && !kind) {
                o = c;
                return true;
            }
            const std::string l = small_(labelOf(c)), s = small_(c.section);
            if (small_(c.id) == w) hit[0].push_back(&c);
            else if (l == w) hit[1].push_back(&c);
            else if (!s.empty() && (s + ": " + l == w || s + "/" + l == w || s + ", " + l == w)) hit[1].push_back(&c);
            else if (w.size() > 1 && l.find(w) != std::string::npos) hit[2].push_back(&c);
        }
        for (const auto& h : hit) {
            if (h.empty()) continue;
            if (h.size() > 1) {
                why = "several are called that: " + nameThem(h) + ". Use the id, or section: name";
                return false;
            }
            o = *h[0];
            return true;
        }
        why = "there is no control called '" + t + "' right now" + (A.pop.on ? ": a list is open, only its items can be chosen, or press escape" : ". Look with controls: every tab, tool and node has its own");
        return false;
    }
    static void middle(const Ctl& c, float& x, float& y) { x = c.x + c.w * .5f, y = c.kind == "node" ? c.y + tmin(c.h * .5f, 10 * A.k) : c.y + c.h * .5f; }
    void reach(const std::string& target, std::function<void(Ctl)> go, const char* kind = 0) { // scrolls it into sight and goes there
        std::string id = target;
        bool known = false, there = false;
        int n = 0;
        then([=]() mutable {
            Ctl c;
            std::string why;
            hands();
            if (!find(id, c, why, known ? 0 : kind)) {
                if (n++ < 4) return false; // it may be on its way
                return fail(why), true;
            }
            id = c.id, known = true;
            float x, y;
            middle(c, x, y);
            const bool seen = x >= tmax(c.x0, 0.0f) && y >= tmax(c.y0, 0.0f) + 1 && x < tmin(c.x1, (float)A.W) && y < tmin(c.y1, (float)A.H) - 1;
            if (seen) {
                aimAt = c;
                aimA = 1;
                glide(x, y);
                hold(.08f);
                then([=] { // is it still there? A panel that has just been scrolled, or grew longer, takes it along
                    Ctl e;
                    std::string gone;
                    if (find(c.id, e, gone) && fabsf(e.x - c.x) + fabsf(e.y - c.y) > 2) reach(c.id, go);
                    else go(c);
                    return true;
                });
                return true;
            }
            if (c.region == 3 && n++ < 12) {
                A.fitNext = true;
                frames(1);
                return false;
            }
            if ((c.region == 1 || c.region == 2) && n++ < 900) {
                const float K = A.k, px = c.region == 1 ? 150 * K : A.W - 150 * K, py = c.region == 1 ? (88 * K + A.H) * .5f : (A.H - 136 * K) * .5f;
                if (!there) {
                    there = true;
                    glide(px, py);
                    tell("scrolling to " + labelOf(c));
                    return false;
                }
                const float need = (y - py) / (60 * K), most = A.aic.pace == 2 ? 1e6f : tmax(3.0f, fabsf(need) * .3f);
                g_hands.in.wheel = -clampf(need, -most, most);
                frames(1); // where things lie is known a frame after the wheel
                return false;
            }
            return fail("'" + labelOf(c) + "' could not be brought into sight"), true;
        });
    }
    void typeOver(const std::string& t, bool enter = true, bool over_ = true) {
        int n = 0;
        then([=]() mutable {
            if (!A.ui.editing.empty() || (!over_ && A.pop.on)) return true;
            if (n++ > 12) return fail("no text line opened to type into"), true;
            return false;
        });
        once([=] {
            tell("typing " + t);
            if (over_) g_hands.in.chars.assign(A.ui.text.size(), 8);
        });
        size_t i = 0;
        int wait_ = 0;
        then([=]() mutable {
            if (A.aic.pace == 2) {
                for (char c : t) g_hands.in.chars.push_back((u8)c);
                return true;
            }
            if (i < t.size() && --wait_ <= 0) g_hands.in.chars.push_back((u8)t[i++]), wait_ = A.aic.pace == 0 ? 5 : 1;
            return i >= t.size();
        });
        frames(1);
        if (enter) once([] { g_hands.in.chars.push_back(13), g_hands.in.keys.push_back(VK_RETURN); });
        frames(2);
    }
    static int choiceOf(const Ctl& c, const std::string& v) { // of a slider that has words
        const std::string w = small_(v);
        const int n = (int)c.hi;
        for (int i = (int)c.lo; i <= n; i++)
            if (small_(c.names[i]) == w) return i;
        for (int i = (int)c.lo; i <= n; i++)
            if (w.size() > 1 && small_(c.names[i]).find(w) != std::string::npos) return i;
        return -1;
    }
    void set(const std::string& target, const std::string& value) {
        frames(0);
        then([=] {
            std::string t = target;
            for (const Ctl& c : A.ui.ctl) // one of several buttons side by side
                if (c.layer == topLayer() && (c.id == target + value || small_(c.id) == small_(target + value))) t = c.id;
            reach(t, [=](Ctl c) { setHere(c, value); });
            return true;
        });
    }
    void setHere(const Ctl& c, const std::string& value) {
        const std::string low = small_(value), id = c.id;
        auto after = [=] {
            frames(1);
            once([=] {
                Ctl e;
                std::string why;
                out = (c.label.empty() ? c.id : c.label) + " is now " + (find(id, e, why) ? e.value : value);
            });
        };
        if (c.kind == "slider") {
            if (low == "default") press(1), letGo(1), frames(1);
            else {
                char* e = 0;
                double v = strtod(value.c_str(), &e);
                if (c.names && e == value.c_str()) {
                    const int k = choiceOf(c, value);
                    if (k < 0) {
                        std::string all;
                        for (int i = (int)c.lo; i <= (int)c.hi; i++) all += (all.empty() ? "" : ", ") + std::string(c.names[i]);
                        return fail(c.label + " can be: " + all);
                    }
                    v = k;
                } else if (e == value.c_str()) return fail(c.label + " takes a number from " + numText(c.lo) + " to " + numText(c.hi));
                press(0, true);
                letGo();
                frames(1);
                typeOver(numText(v));
            }
            after();
        } else if (c.kind == "text") {
            click();
            typeOver(value);
            after();
        } else if (c.kind == "switch") {
            const bool on = low == "on" || low == "true" || low == "yes" || low == "1";
            if (!on && low != "off" && low != "false" && low != "no" && low != "0") return fail(c.label + " is a switch: on or off");
            if (on != c.on) click();
            after();
        } else if (c.kind == "color") {
            float rgb[3];
            if (low == "default") press(1), letGo(1), frames(1);
            else if (!colorOf(value, rgb)) return fail("a color is given as #rrggbb");
            else {
                if (!c.on) click();
                char b[16];
                snprintf(b, sizeof b, "%02x%02x%02x", (int)(rgb[0] * 255 + .5f), (int)(rgb[1] * 255 + .5f), (int)(rgb[2] * 255 + .5f));
                const std::string hexed = b;
                reach(id + "hex", [=](Ctl) {
                    click();
                    typeOver(hexed);
                });
                reach(id, [=](Ctl) { click(); });
            }
            after();
        } else { // a button: if a list opens, the value is one of its items
            click();
            frames(1);
            then([=] {
                if (A.pop.on) pick(value);
                else out = "pressed " + labelOf(c);
                return true;
            });
        }
    }
    void pick(const std::string& value) {
        frames(1);
        then([=] {
            Ctl e;
            std::string why;
            if (!find(value, e, why)) {
                std::string all;
                int n = 0;
                for (const Ctl& c : A.ui.ctl)
                    if (c.layer == 1 && c.kind == "item" && n++ < 80) all += (all.empty() ? "" : ", ") + c.label;
                once([] { g_hands.in.keys.push_back(VK_ESCAPE); });
                frames(1);
                once([=] { fail("the list has no '" + value + "' (" + why + "). It has: " + all); });
                return true;
            }
            reach(e.id, [=](Ctl c) {
                click();
                out = "chose " + c.label;
            });
            return true;
        });
    }

    // ---- things by name
    struct Entry {
        std::string name, section, what;
    };
    static std::vector<Entry> catalog(int tab) {
        std::vector<Entry> o;
        if (tab == TAB_LANDS)
            for (int g = 0; g < NGEN; g++)
                for (int p = 0; p < GENS[g].nPresets; p++) o.push_back({ GENS[g].presets[p], GENS[g].name, "" });
        else if (tab == TAB_SKIES) {
            for (int i = 0; i < SKY_COUNT; i++) o.push_back({ App::skyName(i), "", "" });
            for (size_t i = 0; i < g_pics.size(); i++)
                if (!g_pics[i].bad) o.push_back({ g_pics[i].name, (int)i < NUBX ? "UniverseBox" : "set skies", "" });
        } else if (tab == TAB_OBJECTS) {
            for (const AssetP& a : A.mine) o.push_back({ a->name, "yours", "asset:" + a->name });
            for (const grow::Preset& p : grow::PRESETS) o.push_back({ p.name, "grown from knobs", std::string("grown:") + p.name });
            static const char* const G[3] = { "shapes", "plants", "stones and things" };
            for (const plants::Info& i : plants::INFO) o.push_back({ i.name, G[i.group], std::string("mesh:") + i.mesh });
            for (int i = 0; i < hangtown::O_COUNT; i++) o.push_back({ hangtown::object(i).name, "hangtown", std::string("object:") + hangtown::object(i).name });
        } else if (tab == TAB_STYLES)
            for (int i = 0; i < style::count(); i++) o.push_back({ style::all()[i].name, "", "" });
        else
            for (const Keep& k : A.saved) o.push_back({ k.name, "", "" });
        return o;
    }
    static std::string thingNamed(const std::string& v, std::string& why) { // "mesh:pine" for "pine"
        const size_t c = v.find(':');
        if (c != std::string::npos) {
            const std::string k = v.substr(0, c);
            if ((k == "mesh" || k == "grown" || k == "object" || k == "asset") && assetFor(v, &A.mine, 0)) return v;
        }
        const std::string w = small_(c == std::string::npos ? v : v.substr(c + 1));
        std::string part, near_;
        int n = 0;
        for (const Entry& e : catalog(TAB_OBJECTS)) {
            const std::string l = small_(e.name);
            if (l == w) return e.what;
            if (w.size() < 3 || l.find(w) == std::string::npos) continue;
            if (n++ < 12) near_ += (near_.empty() ? "" : ", ") + e.name;
            part = e.what;
        }
        if (n == 1) return part;
        why = "there is no object called '" + v + "'" + (n ? ". Do you mean " + near_ + "?" : ". catalog lists them, with find for a part of the name");
        return "";
    }
    static int tabOf(const std::string& w) {
        static const char* const T[TAB_N] = { "lands", "skies", "objects", "styles", "saved" };
        for (int i = 0; i < TAB_N; i++)
            if (small_(w) == T[i] || small_(w) + "s" == T[i]) return i;
        return small_(w) == "sky" ? (int)TAB_SKIES : -1;
    }

    // ---- nodes
    static bool setWhat(Node& n, const std::string& v, std::string& why) {
        if (isStand(n.type) || n.type == N_PRINT || n.type == N_THING) {
            const std::string w = thingNamed(v, why);
            if (w.empty()) return false;
            n.what = w;
        } else if (::isLane(n.type)) {
            const std::string w = v.compare(0, 6, "grown:") ? v : v.substr(6);
            const grow::Preset* p = grow::preset(w);
            if (!p || (p->kind != grow::K_ROAD && p->kind != grow::K_LINE)) return why = "there is no road called '" + v + "'. There are: " + roads(), false;
            n.what = "grown:" + w;
        } else if (n.type == N_CITY) {
            std::string all;
            for (int i = 0; i < NGEN; i++)
                if (!GENS[i].graph) {
                    if (small_(v) == GENS[i].id || small_(v) == small_(GENS[i].name)) return n.what = GENS[i].id, true;
                    all += (all.empty() ? "" : ", ") + std::string(GENS[i].id);
                }
            return why = "the cities are: " + all, false;
        } else if (n.type == N_SKYIS) {
            for (int i = 0; i < SKY_COUNT; i++)
                if (small_(App::skyName(i)) == small_(v)) return n.what = nameOfSky(i), true;
            if (skyNamed(v) < 0) return why = "there is no sky called '" + v + "', see catalog", false;
            n.what = v;
        } else if (n.type == N_STYLE) {
            for (int i = 0; i < style::count(); i++)
                if (small_(style::all()[i].name) == small_(v)) return n.what = style::all()[i].name, true;
            return why = "there is no style called '" + v + "', see catalog", false;
        } else if (n.type == N_FORMULA) {
            const Formula f = formulaOf(v);
            if (!f.bad.empty()) return why = "the formula: " + f.bad, false;
            n.what = v;
        } else n.what = v;
        return true;
    }
    static bool setInto(Node& n, const std::string& v, std::string& why) { // what is put down turns into another thing; a city has its knobs there
        n.into = v.empty() || !isStand(n.type) ? v : thingNamed(v, why);
        return v.empty() || !n.into.empty();
    }
    static std::string roads() {
        std::string o;
        for (const grow::Preset& p : grow::PRESETS)
            if (p.kind == grow::K_ROAD || p.kind == grow::K_LINE) o += (o.empty() ? "" : ", ") + std::string(p.name);
        return o;
    }
    static std::string parName(const NodeDef& d, int i) { return d.p[i].name[0] == '#' ? d.p[i].name + 1 : d.p[i].name; }
    static bool setParams(Node& n, const Json& j0, std::string& why) {
        const NodeDef& d = NODES[n.type];
        Json j = j0;
        if (j.t == Json::STR) Json::parse(j0.s, j);
        for (size_t a = 0; a < j.k.size(); a++) {
            const std::string w = small_(j.k[a]);
            const Json& v = j.a[a];
            if (w == "dots" && dotsOf(n.type, n.v)) {
                const std::vector<vec3> p = pointsOf(v);
                const bool one = dotsOf(n.type, n.v) == 1;
                if (p.empty() || (!one && (p.size() < 2 || p.size() > 8))) return why = one ? "dots takes one point [x, z]" : "dots takes two to eight points [x, z]", false;
                if (!one) n.v[0] = (float)p.size();
                float* to = n.v + dotAt(n.type);
                for (size_t i = 0; i < (one ? 1 : p.size()); i++) to[i * 2] = clampf(p[i].x, -4096, 4096), to[i * 2 + 1] = clampf(p[i].z, -4096, 4096);
                continue;
            }
            int i = 0;
            while (i < d.nPar && (d.p[i].name[0] == '-' || !d.p[i].name[0] || small_(parName(d, i)) != w)) i++;
            if (i == d.nPar) {
                std::string all;
                for (int q = 0; q < d.nPar; q++)
                    if (d.p[q].name[0] && d.p[q].name[0] != '-') all += (all.empty() ? "" : ", ") + parName(d, q);
                return why = std::string(d.id) + " has no parameter '" + j.k[a] + "'. It has: " + (all.empty() ? "none" : all), false;
            }
            const ParamDef& p = d.p[i];
            if (p.name[0] == '#') {
                float c[3];
                if (!colorOf(v, c)) return why = parName(d, i) + " takes a color, #rrggbb", false;
                for (int q = 0; q < 3; q++) n.v[i + q] = clampf(c[q], p.lo, p.hi);
                continue;
            }
            float f = 0;
            char* e = 0;
            if (v.t == Json::STR) f = strtof(v.s.c_str(), &e);
            else f = (float)v.num();
            if (e && e == v.s.c_str()) {
                int k = -1;
                std::string all;
                for (int q = (int)p.lo; d.names[i] && q <= (int)p.hi; q++) {
                    if (small_(d.names[i][q]) == small_(v.s)) k = q;
                    all += (all.empty() ? "" : ", ") + std::string(d.names[i][q]);
                }
                if (k < 0) return why = std::string(p.name) + (d.names[i] ? " can be: " + all : " takes a number"), false;
                f = (float)k;
            }
            n.v[i] = clampf(f, p.lo, p.hi);
        }
        return true;
    }
    static int slotOf(int type, const std::string& w) { // name or number of an input, or -1
        const NodeDef& d = NODES[type];
        for (int i = 0; i < d.nIn; i++)
            if (small_(d.in[i]) == small_(w)) return i;
        char* e = 0;
        const long v = strtol(w.c_str(), &e, 10);
        return !w.empty() && !*e && v >= 0 && v < d.nIn ? (int)v : -1;
    }
    static std::string inputs(int type) {
        std::string o;
        for (int i = 0; i < NODES[type].nIn; i++) o += (i ? ", " : "") + std::string(NODES[type].in[i]);
        return o.empty() ? "none" : o;
    }
    static void takeOwn(Graph& g, const Node& n) { // an object of yours goes along with the graph
        for (const std::string* w : { &n.what, &n.into })
            for (const AssetP& a : A.mine) {
                bool has = w->compare(0, 6, "asset:") || w->substr(6) != a->name;
                for (const AssetP& b : g.own) has = has || b->name == a->name;
                if (!has) g.own.push_back(a);
            }
    }
    bool nodeOk(int i) {
        if (A.s.graph && !A.s.kind && i >= 0 && i < (int)A.s.graph->n.size()) return true;
        fail(!A.s.graph || A.s.kind ? "there is no graph on show: open a land first, or build one with graph_write" : "there is no node " + std::to_string(i) + ", the last one is " + std::to_string(A.s.graph->n.size() - 1));
        return false;
    }
    void needBoard() { // the graph, on show
        once([=] {
            if (A.s.baked) return fail("this piece is set, it was drawn from a file and not grown. Click regrow first");
            if (A.s.kind) A.backToLand();
            if (!A.s.graph) A.asNodes();
            if (!A.s.graph) return fail("this land cannot be opened as nodes");
            if (!A.nodes || !A.panels) A.nodes = A.panels = A.fitNext = true;
        });
        frames(1);
    }
    void toNode(int i) { // the pointer goes to it, if it is in sight
        once([=] {
            for (const Ctl& c : A.ui.ctl)
                if (c.id == "node:" + std::to_string(i) && c.x >= c.x0 && c.x + c.w < c.x1 && c.y >= c.y0 && c.y + 20 < c.y1) {
                    float x, y;
                    middle(c, x, y);
                    aimAt = c, aimA = 1;
                    glide(x, y);
                }
        });
    }
    static std::string nodeText(const Graph& g, int i) {
        const Node& n = g.n[i];
        const NodeDef& d = NODES[n.type];
        Json o = Json::obj().set("node", i).set("type", d.id), p = Json::obj(), in = Json::obj();
        if (!n.label.empty()) o.set("label", n.label);
        for (int k = 0; k < d.nPar; k++) {
            const bool col = d.p[k].name[0] == '#';
            if (d.p[k].name[0] == '-' || !d.p[k].name[0] || !memcmp(n.v + k, d.def + k, col ? 12 : 4)) continue;
            if (col) p.set(parName(d, k), Json::arr().add(n.v[k]).add(n.v[k + 1]).add(n.v[k + 2]));
            else if (d.names[k]) p.set(parName(d, k), d.names[k][(int)n.v[k]]);
            else p.set(parName(d, k), n.v[k]);
        }
        if (const int c = dotsOf(n.type, n.v)) {
            Json l = Json::arr();
            for (int k = 0; k < c; k++) l.add(Json::arr().add(n.v[dotAt(n.type) + k * 2]).add(n.v[dotAt(n.type) + k * 2 + 1]));
            p.set("dots", l);
        }
        if (!p.a.empty()) o.set("params", p);
        for (int k = 0; k < d.nIn; k++)
            if (n.in[k] >= 0) in.set(d.in[k], n.in[k]);
        if (!in.a.empty()) o.set("in", in);
        if (!n.what.empty()) o.set("what", n.what);
        if (!n.into.empty()) o.set("into", n.into);
        if (n.off) o.set("on", false);
        return o.dump();
    }
    static std::string typeText(int i) {
        const NodeDef& d = NODES[i];
        std::string o = std::string(d.id) + " (" + d.name + "): " + d.about + "\n  inputs: " + inputs(i) + "\n";
        Node n = newNode(i);
        for (int k = 0; k < d.nPar; k++) {
            const ParamDef& p = d.p[k];
            if (p.name[0] == '-' || !p.name[0]) continue;
            o += "  " + parName(d, k) + ": ";
            if (p.name[0] == '#') o += "a color";
            else if (d.names[k]) {
                for (int q = (int)p.lo; q <= (int)p.hi && q < 70; q++) o += (q > (int)p.lo ? ", " : "") + std::string(d.names[k][q]);
                o += "; default " + std::string(d.names[k][(int)d.def[k]]);
            } else o += numText(p.lo) + " to " + numText(p.hi) + "; default " + numText(d.def[k]);
            o += "\n";
        }
        if (dotsOf(i, n.v)) o += "  dots: [[x, z], ...] in meters\n";
        if (!n.what.empty()) o += "  what: for example " + n.what + "\n";
        return o;
    }

    // ---- what is on show, in words
    static Json state() {
        const Scene& s = A.s;
        static const char* const L[4] = { "loop", "endless", "surface", "set piece" };
        static const char* const T[TAB_N] = { "lands", "skies", "objects", "styles", "saved" };
        Json o = Json::obj();
        o.set("showing", s.kind ? "an object" : "a land").set("name", A.title());
        if (!s.kind) {
            o.set("land", GENS[s.land.gen].presets[s.land.preset]).set("group", GENS[s.land.gen].name).set("seed", s.land.seed).set("layout", L[s.lay.mode]).set("blocks_m", s.lay.block);
            o.set("grown_from", s.baked ? "a file, it is set" : s.graph ? "nodes" : "a program of its own");
            if (s.graph) o.set("nodes", (int)s.graph->n.size());
            float y = 0;
            if (A.groundAt(256, 256, y)) o.set("ground_in_the_middle_m", y);
            if (Live* l = A.at(s.lay.mode == LAY_ENDLESS ? A.cam.tx : 0, s.lay.mode == LAY_ENDLESS ? A.cam.tz : 0)) {
                o.set("things", (int)l->d->parts.size()).set("ground_from_m", l->d->lo).set("ground_to_m", l->d->hi);
                if (l->d->water > NO_WATER * .5f) o.set("water_at_m", l->d->water);
            }
            if (s.edits) {
                int put = 0;
                for (auto& t : s.edits->t) put += (int)t.second->put.size();
                o.set("placed_by_hand", put).set("roads_by_hand", (int)s.edits->roads.size());
            }
        }
        o.set("sky", App::skyName(s.sky.id)).set("style", style::all()[s.style.id].name);
        const vec3 a = A.cam.aim();
        float yaw = A.cam.yaw * 180 / PI;
        yaw -= 360 * floorf(yaw / 360);
        o.set("camera", Json::obj().set("x", a.x).set("y", a.y).set("z", a.z).set("yaw", yaw).set("pitch", A.cam.pitch * 180 / PI).set("distance", A.cam.dist).set("on_foot", A.walk));
        o.set("growing", !A.grown()).set("tab", T[A.tab]).set("tool", TOOLS[A.tool]).set("node_board_open", A.nodes);
        if (A.node >= 0) o.set("chosen_node", A.node);
        if (A.tool == T_PLACE) o.set("placing", A.item);
        if (A.pop.on) o.set("open_list", true);
        o.set("undo_steps", A.histAt).set("fps", (int)A.fps);
        const float q1 = tmin(1.0f, 1280.0f / tmax(A.W, A.H));
        o.set("window", Json::arr().add((int)(A.W * q1)).add((int)(A.H * q1))).set("view", Json::arr().add((int)(A.vpX * q1)).add((int)(A.vpY * q1)).add((int)(A.vpW * q1)).add((int)(A.vpH * q1)));
        if (A.noteT > 0 && !A.note.empty()) o.set("message", A.note);
        return o;
    }
    std::string picture(bool panels, int& w, int& h) {
        static const std::vector<UiV> none;
        const u8* p = A.r.grab(&A.f, panels ? A.ui.v : none, A.vpX, A.vpY, A.vpW, A.vpH, A.look == LOOK_PIXELS);
        const int x0 = panels ? 0 : A.vpX, y0 = panels ? 0 : A.vpY, W = panels ? A.W : A.vpW, H = panels ? A.H : A.vpH;
        const float s = tmin(1.0f, 1280.0f / tmax(W, H));
        w = tmax(1, (int)(W * s)), h = tmax(1, (int)(H * s));
        std::vector<u8> o((size_t)w * h * 3);
        for (int y = 0; y < h; y++) {
            const int b0 = (int)((long long)y * H / h), b1 = tmax(b0 + 1, (int)((long long)(y + 1) * H / h));
            for (int x = 0; x < w; x++) {
                const int a0 = (int)((long long)x * W / w), a1 = tmax(a0 + 1, (int)((long long)(x + 1) * W / w));
                int sum[3] = {};
                for (int b = b0; b < b1; b++)
                    for (int a = a0; a < a1; a++)
                        for (int c = 0; c < 3; c++) sum[c] += p[((size_t)(y0 + b) * A.W + x0 + a) * 4 + c];
                for (int c = 0; c < 3; c++) o[((size_t)y * w + x) * 3 + c] = (u8)(sum[c] / ((b1 - b0) * (a1 - a0)));
            }
        }
        return wire::jpeg(o.data(), w, h, .85f);
    }
    void untilGrown(float most, bool must = false) {
        const double t0 = now_();
        int said = -1;
        then([=]() mutable {
            if (A.grown()) return true;
            const int s = (int)(now_() - t0);
            if (s != said && s > 0) said = s, tell("growing, " + std::to_string(s) + " s");
            if (now_() - t0 < most) return false;
            if (must) fail("it is still growing after " + std::to_string((int)most) + " s");
            return true;
        });
    }
    std::string aftermath() {
        std::string o;
        if (!A.note.empty() && A.note != "shot" && (A.noteT > noteTWas + .001f || A.note != noteWas)) o += "\nThe program says: " + A.note;
        if (A.pop.on) {
            int n = 0;
            std::string all;
            for (const Ctl& c : A.ui.ctl)
                if (c.layer == 1 && c.kind == "item" && n++ < 60) all += (all.empty() ? "" : ", ") + c.label;
            o += "\nA list is open, click or set one of: " + all + (n > 60 ? " and " + std::to_string(n - 60) + " more" : "");
        }
        if (!A.grown()) o += "\nThe land is still growing.";
        return o;
    }
    void pointAt(vec3 p) { // the pointer goes along with what is done on the land
        float x, y;
        hands();
        if (A.onScreen(p, x, y) && x > A.vpX && y > A.vpY && x < A.vpX + A.vpW && y < A.vpY + A.vpH) g_hands.in.x = x, g_hands.in.y = y;
    }
    bool flat() {
        if (A.canEdit() && A.at(A.s.lay.mode == LAY_ENDLESS ? A.cam.tx : 0, A.s.lay.mode == LAY_ENDLESS ? A.cam.tz : 0)) return true;
        fail(A.s.kind ? "an object is on show, not a land. Click toLand first" : A.canEdit() ? "nothing has grown yet, wait first" : "this works on a land that lies flat: click Loop, Endless or Set piece first");
        return false;
    }

    // ---- what each tool does
    std::string describe() const {
        const Json& a = job->args;
        const std::string& t = job->tool;
        auto n = [&](const char* k) { return std::to_string(pointsOf(a[k]).size()); };
        if (t == "state") return "See what is on show";
        if (t == "screenshot") return "Take a look";
        if (t == "controls") return a.has("find") ? "Find controls: " + a["find"].str() : "Read the controls";
        if (t == "click") return (a["button"].str() == "right" ? "Right click " : a["double"].flag() ? "Double click " : "Click ") + (a.has("target") ? a["target"].str() : "at " + a["x"].str() + ", " + a["y"].str());
        if (t == "set") return "Set " + a["target"].str() + " to " + a["value"].str();
        if (t == "drag") return a.has("from") ? "Drag " + a["from"].str() + (a.has("to") ? " to " + a["to"].str() : "") : "Drag the mouse";
        if (t == "scroll") return a["amount"].num() > 0 ? "Scroll up" : "Scroll down";
        if (t == "key") return (a.has("seconds") ? "Hold " : "Press ") + a["keys"].str();
        if (t == "type") return "Type " + a["text"].str();
        if (t == "catalog") return "Look through the " + a["what"].str() + (a.has("find") ? " for " + a["find"].str() : "");
        if (t == "show") return "Open " + a["name"].str();
        if (t == "camera") return a["frame"].flag() ? "Frame it" : "Move the camera";
        if (t == "ground") return "Feel the ground";
        if (t == "nodes") return "Read the nodes";
        if (t == "node_types") return a.has("type") ? "Look up " + a["type"].str() : "Look up node types";
        if (t == "node_add") return "Add a node: " + a["type"].str();
        if (t == "node_set") return "Change node " + a["node"].str();
        if (t == "node_connect") return "Wire node " + a["from"].str() + " to node " + a["to"].str();
        if (t == "node_remove") return a.has("input") ? "Pull a wire off node " + a["node"].str() : "Delete node " + a["node"].str();
        if (t == "graph_write") return "Build a graph of " + std::to_string(a["nodes"].a.size()) + " nodes";
        if (t == "place") return "Place " + n("at") + " x " + a["item"].str();
        if (t == "brush") return "Brush the ground: " + a["tool"].str();
        if (t == "road") return "Build a " + a["kind"].str("road");
        if (t == "undo") return a["steps"].num(1) < 0 ? "Redo" : "Undo";
        if (t == "save") return "Save it" + (a.has("name") ? " as " + a["name"].str() : "");
        if (t == "export") return "Export: " + a["what"].str();
        if (t == "drop") return "Drop in " + a["path"].str().substr(a["path"].str().find_last_of("\\/") + 1);
        if (t == "wait") return "Wait until it has grown";
        return t;
    }
    void begin() {
        const Json a = job->args;
        const std::string t = job->tool;
        const float Q = q();
        const Input& in = g_hands.in;
        if (const AiTool* d = aiTool(t)) {
            const Json q1 = aiSchema(*d);
            for (const Json& m : q1["required"].a)
                if (!a.has(m.s.c_str())) return fail(t + " needs " + m.s);
        }
        auto place_ = [=](std::function<void()> go) { // at a control or a place
            if (a.has("target")) return reach(a["target"].str(), [go](Ctl) { go(); });
            if (!a.has("x") || !a.has("y")) return fail("say where: a target, or x and y");
            glide((float)a["x"].num() / Q, (float)a["y"].num() / Q);
            once(go);
        };
        if (t == "state") out = state().dump();
        else if (t == "say") {
            out = "shown";
            change(step_, "", AI_SAID, a["text"].str());
        } else if (t == "screenshot") {
            if (!a.has("wait") || a["wait"].flag(true)) untilGrown(25);
            frames(1);
            once([=] {
                int w, h;
                const bool panels = a["panels"].flag(true), done = A.grown();
                img = picture(panels, w, h);
                if (img.empty()) return fail("the picture could not be made");
                out = std::to_string(w) + " x " + std::to_string(h) + (panels ? ", positions in it can be clicked" : ", only the view") + (done ? "" : ". The land is still growing");
            });
        } else if (t == "controls") frames(1), once([=] { out = controls(a); });
        else if (t == "click")
            place_([=] {
                const int b = buttonOf(a["button"]);
                if (a["shift"].flag() || a["ctrl"].flag()) mods(a["shift"].flag(), a["ctrl"].flag());
                if (a["double"].flag()) press(b), letGo(b), press(b, true), letGo(b), frames(2);
                else click(b);
                mods(false, false);
                frames(1);
                out = "clicked";
            });
        else if (t == "set") set(a["target"].str(), a["value"].str());
        else if (t == "drag") {
            const int b = buttonOf(a["button"]);
            const float secs = clampf((float)a["seconds"].num(.7), 0, 30) * (A.aic.pace == 2 && !a.has("seconds") ? .1f : 1);
            std::vector<vec3> p = pointsOf(a["points"]);
            if (p.size() < (a.has("from") ? 1u : 2u) && !a.has("to")) return fail("say from where to where: from and to, or two or more points");
            if (!a.has("from") && p.empty()) return fail("say where it begins: from, or points");
            auto on = [=]() mutable {
                if (a["shift"].flag() || a["ctrl"].flag()) mods(a["shift"].flag(), a["ctrl"].flag());
                press(b);
                frames(1);
                if (a.has("to"))
                    then([=] {
                        Ctl c;
                        std::string why;
                        if (!find(a["to"].str(), c, why)) return fail(why), true;
                        float x, y;
                        middle(c, x, y);
                        if (x < c.x0 || y < c.y0 || x > c.x1 || y > c.y1) return fail("the end of it is not in sight"), true;
                        glide(x, y, secs);
                        return true;
                    });
                else
                    for (size_t i = a.has("from") ? 0 : 1; i < p.size(); i++) glide(p[i].x / Q, p[i].z / Q, secs / p.size());
                frames(2);
                letGo(b);
                frames(2);
                mods(false, false);
                out = "dragged";
            };
            if (a.has("from")) reach(a["from"].str(), [on](Ctl) mutable { on(); });
            else {
                glide(p[0].x / Q, p[0].z / Q);
                once([on]() mutable { on(); });
            }
        } else if (t == "scroll") {
            if (!a.has("target") && !a.has("x")) glide(A.vpX + A.vpW * .5f, A.vpY + A.vpH * .5f), once([=] { wheel((float)a["amount"].num()); });
            else place_([=] { wheel((float)a["amount"].num()); });
        } else if (t == "key") keys_(a);
        else if (t == "type") {
            if (A.ui.editing.empty() && !A.pop.on) return fail("nothing is open to type into. Click a text line first, or use set");
            hands();
            typeOver(a["text"].str(), a["enter"].flag(), false);
            out = "typed";
        } else if (t == "catalog") {
            const int tab = tabOf(a["what"].str());
            if (tab < 0) return fail("what is one of lands, skies, objects, styles, saved");
            const std::string w = small_(a["find"].str());
            std::string sec;
            int n = 0;
            for (const Entry& e : catalog(tab)) {
                if (!w.empty() && small_(e.name).find(w) == std::string::npos && small_(e.section).find(w) == std::string::npos) continue;
                if (e.section != sec) sec = e.section, out += (out.empty() ? "" : "\n") + sec + ": " + e.name;
                else out += (out.empty() ? "" : ", ") + e.name;
                n++;
            }
            if (!n) out = tab == TAB_SAVED && w.empty() ? "nothing has been saved yet" : "nothing with that in its name";
        } else if (t == "show") show(a);
        else if (t == "camera") camera(a);
        else if (t == "ground") {
            vec3 p = V((float)a["x"].num(256), 0, (float)a["z"].num(256));
            if (!flat()) return;
            if (a.has("px") && !A.pickGround((float)a["px"].num() / Q, (float)a["py"].num() / Q, p)) return fail("no ground there, only sky");
            if (!A.groundAt(p.x, p.z, p.y)) return fail("there is no ground at " + numText(p.x) + ", " + numText(p.z));
            Json o = Json::obj().set("x", p.x).set("z", p.z).set("ground_m", p.y);
            float lx, lz;
            int tx, tz;
            if (Live* l = A.tileAt(p.x, p.z, lx, lz, tx, tz))
                if (l->d->water > NO_WATER * .5f && !l->d->hang) o.set("water_at_m", l->d->water).set("under_water", l->d->water > p.y);
            out = o.dump();
        } else if (t == "nodes") {
            if (!A.s.graph || A.s.kind) return fail(A.s.kind ? "an object is on show, not a land" : "this land is grown by a program of its own. Click asnodes to open it as nodes");
            for (int i = 0; i < (int)A.s.graph->n.size(); i++) out += nodeText(*A.s.graph, i) + "\n";
        } else if (t == "node_types") {
            const std::string w = small_(a["find"].str());
            if (a.has("type"))
                for (std::string id : aiSplit(a["type"].str(), ',')) {
                    while (!id.empty() && id[0] == ' ') id.erase(0, 1);
                    const int i = nodeType(id);
                    out += i < 0 ? id + ": there is no such type\n" : typeText(i);
                }
            else
                for (int i = 0; i < N_COUNT; i++)
                    if (w.empty() || small_(NODES[i].name).find(w) != std::string::npos || small_(NODES[i].about).find(w) != std::string::npos || !small_(NODES[i].id).find(w)) out += std::string(NODES[i].id) + " (" + NODES[i].name + "): " + NODES[i].about + " In: " + inputs(i) + "\n";
            if (out.empty()) out = "nothing with that in it";
        } else if (t == "node_add") nodeAdd(a);
        else if (t == "node_set") nodeSet(a);
        else if (t == "node_connect") {
            needBoard();
            const int from = (int)a["from"].num(-1), to = (int)a["to"].num(-1);
            toNode(from);
            toNode(to);
            once([=] {
                if (!nodeOk(from) || !nodeOk(to)) return;
                const int type = A.s.graph->n[to].type, slot = a.has("input") ? slotOf(type, a["input"].str()) : A.s.graph->slotFor(from, to);
                if (slot < 0) return fail(a.has("input") ? std::string(NODES[type].id) + " has these inputs: " + inputs(type) : "nothing of node " + std::to_string(from) + " fits into node " + std::to_string(to));
                if (!A.join(from, to, slot)) return fail(A.note);
                out = "node " + std::to_string(from) + " feeds '" + NODES[type].in[slot] + "' of node " + std::to_string(to);
            });
            frames(1);
        } else if (t == "node_remove") {
            needBoard();
            const int i = (int)a["node"].num(-1);
            toNode(i);
            once([=] {
                if (!nodeOk(i)) return;
                if (!a.has("input")) {
                    A.choose(i, false);
                    A.deleteNode();
                    out = "deleted. There are " + std::to_string(A.s.graph->n.size()) + " nodes now, those after it have one less as their number";
                    return;
                }
                const int slot = slotOf(A.s.graph->n[i].type, a["input"].str());
                if (slot < 0) return fail("its inputs are: " + inputs(A.s.graph->n[i].type));
                A.editGraph([&](Graph& g) { g.n[i].in[slot] = -1; });
                out = "pulled out";
            });
            frames(1);
        } else if (t == "graph_write") graphWrite(a);
        else if (t == "place") placeThem(a);
        else if (t == "brush") brushIt(a);
        else if (t == "road") roadIt(a);
        else if (t == "undo") {
            const int n = tmax(-60, tmin(60, (int)a["steps"].num(1)));
            needPanels();
            auto did = std::make_shared<int>(0);
            for (int i = 0; i < abs(n); i++)
                then([=] {
                    if (n > 0 ? A.histAt <= 0 : A.histAt + 1 >= (int)A.hist.size()) return true;
                    ++*did;
                    reach(n > 0 ? "undo" : "redo", [=](Ctl) { click(); });
                    return true;
                });
            once([=] { out = std::to_string(*did) + (n > 0 ? " taken back" : " done again"); });
        } else if (t == "save") {
            needPanels();
            untilGrown(60, true);
            const bool own = A.s.kind && A.s.asset;
            if (a.has("name")) set(own ? "aname" : "fname", a["name"].str());
            once([=] { reach("save", [=](Ctl) { click(); out = "saved"; }); });
        } else if (t == "export") {
            static const char* const W[8][2] = { { "model", "glb" }, { "blocks", "evox" }, { "sky", "esky" }, { "set sky", "keep" }, { "cubemap", "cube" }, { "height maps", "maps" }, { "picture", "" } };
            std::string id = "?";
            for (auto& w : W)
                if (w[0] && small_(a["what"].str()) == w[0]) id = w[1];
            if (id == "?") return fail("what is one of model, blocks, sky, set sky, cubemap, height maps, picture");
            if (id == "evox" && A.s.lay.block <= 0) return fail("it is not in blocks: set blocks to 1 m, 2 m, 4 m or 8 m first");
            needPanels();
            untilGrown(90, true);
            if (id.empty()) once([] { A.note = "shot"; });
            else once([=] { reach(id, [=](Ctl) { click(); }); });
            frames(2);
            const double t0 = now_();
            then([=] {
                if (A.outState != 0) return now_() - t0 > 300;
                out = A.note.find("wrote") != std::string::npos || A.note.find("kept") != std::string::npos ? "done" : "";
                if (out.empty()) fail(A.note.empty() ? "nothing was written" : A.note);
                return true;
            });
        } else if (t == "drop") {
            const std::string f = a["path"].str();
            if (GetFileAttributesW(wide(f).c_str()) & FILE_ATTRIBUTE_DIRECTORY) return fail("there is no file " + f); // also when it is not there at all
            const size_t was = g_pics.size();
            A.dropFile(f);
            if (g_pics.size() > was) out = A.note;
            else fail(A.note);
        } else if (t == "wait") {
            untilGrown(clampf((float)a["seconds"].num(60), .1f, 600), true);
            once([=] { out = "everything has grown"; });
        } else fail("there is no tool called " + t);
    }
    void needPanels() {
        once([=] {
            if (!A.panels) A.panels = true;
            if (A.pop.on) g_hands.in.keys.push_back(VK_ESCAPE), hands();
        });
        frames(2);
    }
    void wheel(float n) {
        float left = clampf(n, -200, 200);
        then([=]() mutable {
            const float s = A.aic.pace == 2 ? left : clampf(left, -.5f, .5f);
            g_hands.in.wheel = s;
            left -= s;
            return fabsf(left) < 1e-3f;
        });
        frames(1);
        out = "scrolled";
    }
    void keys_(const Json& a) {
        static const struct {
            const char* n;
            int vk;
        } N[] = { { "escape", VK_ESCAPE }, { "esc", VK_ESCAPE }, { "enter", VK_RETURN }, { "return", VK_RETURN }, { "delete", VK_DELETE }, { "del", VK_DELETE }, { "backspace", VK_BACK }, { "tab", VK_TAB }, { "up", VK_UP }, { "down", VK_DOWN }, { "left", VK_LEFT }, { "right", VK_RIGHT }, { "space", VK_SPACE }, { "f2", VK_F2 }, { "f12", VK_F12 }, { "[", VK_OEM_4 }, { "]", VK_OEM_6 } };
        bool ctrl = false, shift = false;
        std::vector<int> held;
        for (std::string w : aiSplit(small_(a["keys"].str()), '+')) {
            while (!w.empty() && w[0] == ' ') w.erase(0, 1);
            while (!w.empty() && w.back() == ' ') w.pop_back();
            int vk = 0;
            for (auto& q1 : N)
                if (w == q1.n) vk = q1.vk;
            if (w == "ctrl" || w == "control") ctrl = true;
            else if (w == "shift") shift = true;
            else if (w.size() == 1 && ((w[0] >= 'a' && w[0] <= 'z') || (w[0] >= '0' && w[0] <= '9'))) held.push_back(toupper(w[0]));
            else if (vk) held.push_back(vk);
            else return fail("there is no key called '" + w + "'");
        }
        if (held.empty()) return fail("say which key");
        bool moves = !ctrl;
        for (int k : held) moves = moves && strchr("WASDQE", k) && k < 128;
        const float secs = a.has("seconds") ? clampf((float)a["seconds"].num(), 0, 60) : moves ? .5f : 0;
        hands();
        if (ctrl || shift) mods(shift, ctrl), frames(0);
        if (secs > 0) {
            float t = 0;
            then([=]() mutable {
                for (int k : held) g_hands.held[k & 255] = t < secs;
                if (t == 0)
                    for (int k : held)
                        if (!moves) g_hands.in.keys.push_back(k);
                t += dt;
                return t > secs + dt;
            });
        } else
            once([=] {
                for (int k : held) {
                    g_hands.in.keys.push_back(k);
                    if (k == VK_RETURN || k == VK_ESCAPE || k == VK_BACK || k == VK_TAB) g_hands.in.chars.push_back(k);
                    else if (!ctrl && k < 128 && isalnum(k)) g_hands.in.chars.push_back(shift ? k : tolower(k));
                    if (k == VK_F12) A.note = "shot";
                }
            });
        frames(2);
        mods(false, false);
        out = "pressed";
    }
    std::string controls(const Json& a) const {
        const std::string w = small_(a["find"].str()), kind = small_(a["kind"].str());
        std::string o, sec = "\1";
        int n = 0, skip = tmax(0, (int)a["from"].num(0)), more = 0, cards = 0;
        const float Q = q();
        for (const Ctl& c : A.ui.ctl) {
            if (c.layer != topLayer() || (!kind.empty() && c.kind != kind)) continue;
            if (c.kind == "card" && kind.empty() && w.empty()) { // hundreds of them, and catalog has their names
                cards++;
                continue;
            }
            const std::string l = labelOf(c);
            if (!w.empty() && small_(c.id).find(w) == std::string::npos && small_(l).find(w) == std::string::npos && small_(c.section).find(w) == std::string::npos && small_(c.value).find(w) == std::string::npos) continue;
            if (n++ < skip) continue;
            if (n > skip + 140) {
                more++;
                continue;
            }
            if (c.section != sec) sec = c.section, o += "-- " + (sec.empty() ? "always there" : sec) + "\n";
            float x, y;
            middle(c, x, y);
            const bool seen = x >= c.x0 && y >= c.y0 && x < c.x1 && y < c.y1 && x >= 0 && y >= 0 && x < A.W && y < A.H;
            o += "[" + c.id + "] " + c.kind + " \"" + l + "\"";
            if (!c.value.empty()) o += " = " + c.value;
            else if (c.on) o += " (on)";
            if (c.kind == "slider") {
                if (c.names) {
                    o += " (";
                    for (int i = (int)c.lo; i <= (int)c.hi; i++) o += (i > (int)c.lo ? ", " : "") + std::string(c.names[i]);
                    o += ")";
                } else o += " (" + numText(c.lo) + " to " + numText(c.hi) + ")";
            }
            o += seen ? " at " + std::to_string((int)(x * Q)) + ", " + std::to_string((int)(y * Q)) + "\n" : " (scrolled away)\n";
        }
        if (more) o += "and " + std::to_string(more) + " more: use from " + std::to_string(skip + 140) + ", or find\n";
        if (cards) o += "and " + std::to_string(cards) + " cards of the catalog: catalog has their names and show opens them, or use kind card\n";
        if (!n && !cards) o = A.panels ? "no control like that right now\n" : "the panels are hidden: press h\n";
        if (a["words"].flag()) {
            o += "-- other text\n";
            for (const Ui::Word& t : A.ui.words) {
                bool in_ = t.layer != topLayer();
                for (const Ctl& c : A.ui.ctl) in_ = in_ || (t.x >= c.x && t.x <= c.x + c.w && t.y >= c.y && t.y <= c.y + c.h);
                if (!in_) o += t.t + "\n";
            }
        }
        return o;
    }
    void show(const Json& a) {
        const int tab = tabOf(a["what"].str());
        if (tab < 0) return fail("what is one of lands, skies, objects, styles, saved");
        static const char* const T[TAB_N] = { "Lands", "Skies", "Objects", "Styles", "Saved" };
        needPanels();
        once([=] {
            if (tab == TAB_OBJECTS && !A.s.kind && A.tool == T_PLACE) A.setTool(T_LOOK); // else the card says what to place
            if (A.tab != tab) reach(std::string("tab") + T[tab], [=](Ctl) { click(); });
        });
        frames(1);
        then([=] {
            Ctl c;
            std::string why;
            if (!find(a["name"].str(), c, why, "card")) {
                const std::string w = small_(a["name"].str());
                std::string near_;
                int n = 0;
                for (const Entry& e : catalog(tab))
                    if (w.size() > 2 && small_(e.name).find(w.substr(0, tmin((size_t)4, w.size()))) != std::string::npos && n++ < 12) near_ += (near_.empty() ? "" : ", ") + e.name;
                return fail(!why.compare(0, 7, "several") ? why : "there is nothing called '" + a["name"].str() + "' under " + T[tab] + (near_.empty() ? ". catalog lists what there is" : ". There is " + near_)), true;
            }
            reach(c.id, [=](Ctl) {
                click();
                frames(1);
                once([=] { out = "on show: " + A.title() + ", under the sky " + App::skyName(A.s.sky.id) + ", in the style " + style::all()[A.s.style.id].name; });
            });
            return true;
        });
    }
    void camera(const Json& a) {
        if (A.ball().on) return fail("this is the Earth, 12.7 km across: type a place into eplace and click it, click eup for space, or use drag, scroll and key");
        if (a["frame"].flag()) {
            once([=] { A.frameIt(); });
            frames(2);
            once([=] { out = "framed"; });
            return;
        }
        const Cam c0 = A.cam;
        vec3 aim = c0.aim();
        const bool moved = a.has("x") || a.has("z");
        if (a.has("x")) aim.x = (float)a["x"].num();
        if (a.has("z")) aim.z = (float)a["z"].num();
        if (a.has("y")) aim.y = (float)a["y"].num();
        else if (moved && !A.s.kind) A.groundAt(aim.x, aim.z, aim.y);
        const float yaw = a.has("yaw") ? (float)a["yaw"].num() * PI / 180 : c0.yaw, pitch = a.has("pitch") ? clampf((float)a["pitch"].num(), -88, 88) * PI / 180 : c0.pitch, dist = a.has("distance") ? clampf((float)a["distance"].num(), .6f, 4000) : c0.dist;
        float t = 0;
        then([=]() mutable {
            A.walk = false;
            t += dt;
            const float T = .9f * slow(), u = T <= 0 ? 1 : tmin(1.0f, t / T), e = u * u * (3 - 2 * u);
            float turn = yaw - c0.yaw;
            turn -= 2 * PI * floorf(turn / (2 * PI) + .5f);
            A.cam = camAt(mix(c0.aim(), aim, e), c0.yaw + turn * e, lerpf(c0.pitch, pitch, e), expf(lerpf(logf(c0.dist), logf(dist), e)));
            A.cam.tx = c0.tx, A.cam.tz = c0.tz;
            A.reframe = A.airy = false;
            return u >= 1;
        });
        frames(1);
        once([=] { out = "looking at " + numText(floorf(aim.x)) + ", " + numText(floorf(aim.y)) + ", " + numText(floorf(aim.z)) + " from " + numText(floorf(dist)) + " m"; });
    }
    void nodeAdd(const Json& a) {
        const int type = nodeType(a["type"].str());
        if (type < 0) return fail("there is no node type '" + a["type"].str() + "', see node_types");
        Node n = newNode(type);
        std::string why;
        if (!setParams(n, a["params"], why) || (a.has("what") && !setWhat(n, a["what"].str(), why))) return fail(why);
        if (a.has("into") && !setInto(n, a["into"].str(), why)) return fail(why);
        n.label = plain(a["label"].str());
        needBoard();
        once([=] {
            if (type == N_WORLD && A.s.graph->find(N_WORLD) >= 0) return fail("there is a world node already, there can only be one");
            Node m = n;
            m.x = A.boardX - NW * .5f, m.y = A.boardY - NH * .5f;
            const Json& w = a["in"];
            for (size_t i = 0; i < w.k.size(); i++) // next to what feeds it
                if (nodeOk((int)w.a[i].num(-1))) {
                    const Node& f = A.s.graph->n[(int)w.a[i].num()];
                    m.x = f.x + NW + 60, m.y = f.y;
                }
            if (failed) return;
            A.editGraph([&](Graph& g) {
                takeOwn(g, m);
                g.n.push_back(m);
                settleIn(g, g.n.size() - 1);
            });
            const int me = (int)A.s.graph->n.size() - 1;
            for (size_t i = 0; i < w.k.size(); i++) {
                const int slot = slotOf(type, w.k[i]);
                if (slot < 0) return fail("node " + std::to_string(me) + " is there, but it has no input '" + w.k[i] + "', only: " + inputs(type));
                if (!A.join((int)w.a[i].num(), me, slot)) return fail("node " + std::to_string(me) + " is there, but: " + A.note);
            }
            A.choose(me, false);
            out = "this is node " + std::to_string(me);
        });
        frames(1);
        once([=] { toNode((int)A.s.graph->n.size() - 1); });
    }
    void nodeSet(const Json& a) {
        const int i = (int)a["node"].num(-1);
        needBoard();
        once([=] {
            if (nodeOk(i)) A.choose(i, false), toNode(i);
        });
        once([=] {
            if (!nodeOk(i)) return;
            Node n = A.s.graph->n[i];
            std::string why;
            if (!setParams(n, a["params"], why) || (a.has("what") && !setWhat(n, a["what"].str(), why))) return fail(why);
            if (a.has("into") && !setInto(n, a["into"].str(), why)) return fail(why);
            if (a.has("label")) n.label = plain(a["label"].str());
            if (a.has("on")) n.off = !a["on"].flag(true);
            A.editGraph([&](Graph& g) {
                takeOwn(g, n);
                g.n[i] = n;
            });
            out = nodeText(*A.s.graph, i);
        });
        frames(1);
    }
    void graphWrite(const Json& a) {
        Json list = a["nodes"];
        if (list.t == Json::STR) Json::parse(std::string(list.s), list);
        if (list.t != Json::ARR || list.a.empty() || list.a.size() > 250) return fail("nodes has to be a list of 1 to 250 nodes");
        struct Wire {
            int from, to, slot;
        };
        auto all = std::make_shared<std::vector<Node>>();
        auto wires = std::make_shared<std::vector<Wire>>();
        int world = -1;
        std::string why;
        for (size_t i = 0; i < list.a.size(); i++) {
            const Json& q1 = list.a[i];
            const std::string at_ = "node " + std::to_string(i) + ": ";
            const int type = nodeType(q1["type"].str());
            if (type < 0) return fail(at_ + "there is no type '" + q1["type"].str() + "', see node_types");
            Node n = newNode(type);
            if (!setParams(n, q1["params"], why) || (q1.has("what") && !setWhat(n, q1["what"].str(), why))) return fail(at_ + why);
            if (q1.has("into") && !setInto(n, q1["into"].str(), why)) return fail(at_ + why);
            n.label = plain(q1["label"].str());
            n.off = q1.has("on") && !q1["on"].flag(true);
            if (type == N_WORLD && world >= 0) return fail("there can only be one world node");
            if (type == N_WORLD) world = (int)i;
            const Json& in_ = q1["in"];
            for (size_t k = 0; k < in_.a.size(); k++) {
                const int from = (int)in_.a[k].num(-1), slot = in_.t == Json::ARR ? (int)k : slotOf(type, in_.k[k]);
                if (in_.a[k].t == Json::NUL) continue;
                if (slot < 0 || slot >= NODES[type].nIn) return fail(at_ + "its inputs are: " + inputs(type));
                if (from < 0 || from >= (int)list.a.size()) return fail(at_ + "there is no node " + in_.a[k].dump() + " in the list");
                wires->push_back({ from, (int)i, slot });
            }
            all->push_back(n);
        }
        if (world < 0) return fail("a node of type world is missing: its first input is the height of the ground");
        needBoard();
        once([=] {
            A.oneStep = true;
            A.choose(-1, false);
        });
        size_t i = 0;
        float t = 0;
        then([=]() mutable {
            t -= dt;
            if (t > 0) return false;
            t = .22f * slow() * tmin(1.0f, 30.0f / all->size());
            const int me = (int)i;
            const Node n = (*all)[i];
            tell("node " + std::to_string(i) + " of " + std::to_string(all->size() - 1) + ": " + n.title());
            A.editGraph([&](Graph& g) {
                if (!me) g.n.clear(), g.own.clear();
                takeOwn(g, n);
                g.n.push_back(n);
                for (const Wire& w : *wires)
                    if (tmax(w.from, w.to) == me) g.plug(w.from, w.to, w.slot);
                g.tidy();
            }, A.aic.pace < 2 ? me >= world : i + 1 == all->size());
            A.choose(me, false);
            A.fitNext = true;
            toNode(me);
            return ++i == all->size();
        });
        frames(1);
        once([=] {
            std::string lost;
            for (const Wire& w : *wires)
                if (A.s.graph->n[w.to].in[w.slot] != w.from && !A.join(w.from, w.to, w.slot)) lost += "\nThe wire from " + std::to_string(w.from) + " to " + std::to_string(w.to) + " was left out: " + A.note;
            A.choose(-1, false);
            A.oneStep = false;
            out = "built " + std::to_string(all->size()) + " nodes" + lost;
        });
    }
    void placeThem(const Json& a) {
        std::string why;
        const std::string what = thingNamed(a["item"].str(), why);
        if (what.empty()) return fail(why);
        auto at_ = std::make_shared<std::vector<vec3>>(pointsOf(a["at"]));
        if (at_->empty() || at_->size() > 2000) return fail("at takes 1 to 2000 points [x, z]");
        if (!flat()) return;
        struct Was {
            std::string item;
            int tool;
            bool spin;
            float turn, size, vary, up;
        };
        const Was was = { A.item, A.tool, A.placeSpin, A.placeTurn, A.placeSize, A.placeVary, A.placeUp };
        once([=] {
            A.setTool(T_PLACE);
            A.item = what;
            A.placeSpin = !a.has("turn");
            A.placeTurn = (float)a["turn"].num(0);
            A.placeSize = clampf((float)a["size"].num(1), .1f, 10);
            A.placeVary = clampf((float)a["vary"].num(a.has("size") ? 0 : .15), 0, .9f);
            A.placeUp = 0;
            A.oneStep = true;
        });
        size_t i = 0;
        int lost = 0;
        float t = 0;
        then([=]() mutable {
            t -= dt;
            if (t > 0) return false;
            t = .16f * slow() * tmin(1.0f, 25.0f / at_->size());
            const size_t some = A.aic.pace == 2 ? 50 : 1 + at_->size() / 150;
            for (size_t q1 = 0; q1 < some && i < at_->size(); q1++, i++) {
                vec3 p = (*at_)[i];
                if (!A.groundAt(p.x, p.z, p.y)) {
                    lost++;
                    continue;
                }
                pointAt(p);
                A.placeOne(p);
            }
            tell(std::to_string(i) + " of " + std::to_string(at_->size()));
            if (i < at_->size()) return false;
            A.endTouch();
            A.setTool(was.tool);
            A.item = was.item, A.placeSpin = was.spin, A.placeTurn = was.turn, A.placeSize = was.size, A.placeVary = was.vary, A.placeUp = was.up;
            A.oneStep = false;
            out = "placed " + std::to_string(at_->size() - lost) + " x " + whatName(what) + (lost ? ", " + std::to_string(lost) + " lay where there is no ground" : "");
            if (lost == (int)at_->size()) fail("there is no ground at those points: x and z go from 0 to 512");
            return true;
        });
        frames(1);
    }
    void brushIt(const Json& a) {
        static const char* const N[7] = { "raise", "lower", "smooth", "flatten", "paint", "clear", "restore" };
        int tool = -1;
        for (int i = 0; i < 7; i++)
            if (small_(a["tool"].str()) == N[i]) tool = T_RAISE + i;
        if (tool < 0) return fail("tool is one of raise, lower, smooth, flatten, paint, clear, restore");
        auto path = std::make_shared<std::vector<vec3>>(pointsOf(a["path"]));
        if (path->empty()) return fail("path takes points [x, z]");
        float c[3];
        if (a.has("color") && !colorOf(a["color"], c)) return fail("a color is given as #rrggbb");
        if (!flat()) return;
        const float R0 = A.brushR, p0 = A.brushPow, s0 = A.brushSoft, R = clampf((float)a["radius"].num(R0), 2, 120);
        const int was = A.tool;
        float L = 0;
        for (size_t i = 1; i < path->size(); i++) L += len((*path)[i] - (*path)[i - 1]);
        const float secs = clampf((float)a["seconds"].num(tmax(1.0f, L / (R * 1.5f))), .05f, 60);
        once([=] {
            A.setTool(tool);
            A.brushR = R;
            A.brushPow = clampf((float)a["strength"].num(p0), 0, 1);
            A.brushSoft = clampf((float)a["soft"].num(s0), 0, 1);
            if (a.has("color")) memcpy(A.paintC, c, 12);
            A.oneStep = true;
            vec3 p = (*path)[0];
            if (!A.groundAt(p.x, p.z, p.y)) return fail("there is no ground at the start of the path");
            A.flatY = p.y;
        });
        float t = 0;
        int said = -1;
        then([=]() mutable {
            for (int go = A.aic.pace == 2 ? 8 : 1; go-- > 0 && t < secs;) {
                const float step = tmin(A.aic.pace == 2 ? .05f : tmin(dt, .05f), secs - t);
                float at_ = L * (t + step * .5f) / secs;
                vec3 p = path->back();
                for (size_t i = 1; i < path->size(); i++) {
                    const float l = len((*path)[i] - (*path)[i - 1]);
                    if (at_ <= l) {
                        p = mix((*path)[i - 1], (*path)[i], l > 0 ? at_ / l : 0);
                        break;
                    }
                    at_ -= l;
                }
                t += tmax(step, 1e-4f);
                if (!A.groundAt(p.x, p.z, p.y)) continue;
                pointAt(p);
                A.brush(p, step);
            }
            const int pc = (int)(100 * t / secs) / 10 * 10;
            if (pc != said) said = pc, tell(std::to_string(tmin(100, pc)) + " %");
            if (t < secs - 1e-4f) return false;
            A.endTouch();
            A.setTool(was);
            A.brushR = R0, A.brushPow = p0, A.brushSoft = s0;
            A.oneStep = false;
            out = "brushed " + numText(floorf(L)) + " m in " + numText(secs) + " s";
            return true;
        });
        frames(1);
    }
    void roadIt(const Json& a) {
        auto p = std::make_shared<std::vector<vec3>>(pointsOf(a["points"]));
        if (p->size() < 2 || p->size() > 60) return fail("points takes 2 to 60 points [x, z]");
        const grow::Preset* kind = 0;
        if (a.has("kind")) {
            for (const grow::Preset& q1 : grow::PRESETS)
                if ((q1.kind == grow::K_ROAD || q1.kind == grow::K_LINE) && small_(a["kind"].str()) == small_(q1.name)) kind = &q1;
            if (!kind) return fail("there is no road called '" + a["kind"].str() + "'. There are: " + roads());
        }
        if (!flat()) return;
        const int was = A.tool;
        once([=] {
            A.setTool(T_ROAD);
            A.newRoad();
            if (kind) A.roadStyleQ = grow::madeOf(*kind, A.roadStyleQ.seed);
            A.oneStep = true;
        });
        size_t i = 0;
        float t = 0;
        then([=]() mutable {
            t -= dt;
            if (t > 0) return false;
            t = .4f * slow();
            vec3 q1 = (*p)[i];
            if (!A.groundAt(q1.x, q1.z, q1.y)) return fail("there is no ground at " + numText(q1.x) + ", " + numText(q1.z)), true;
            pointAt(q1);
            A.addDot(q1);
            A.endTouch();
            tell("point " + std::to_string(i + 1) + " of " + std::to_string(p->size()));
            return ++i == p->size();
        });
        frames(1);
        once([=] {
            A.endRoad();
            A.endTouch();
            const Road* r = A.theRoad();
            if (!r) return fail("the points lie too close together");
            out = "built, " + numText(floorf(flowOf(*r)->len)) + " m long";
            A.setTool(was);
            A.oneStep = false;
        });
        frames(1);
    }

    // ---- every frame
    void tick(const Input& real, float dt_) {
        dt = dt_;
        Input& in = g_hands.in;
        in.pressed = in.released = in.rpressed = in.dbl = false;
        in.wheel = 0;
        in.chars.clear();
        in.keys.clear();
        const float ox = in.x, oy = in.y;
        aimA = tmax(0.0f, aimA - dt * 1.2f);
        if (!real.chars.empty()) typedT = now_();
        if (job && handy && real.key(VK_ESCAPE)) stop();
        bool wait_;
        {
            std::lock_guard<std::mutex> l(mx);
            wait_ = paused;
        }
        if (!job) next(real, wait_);
        else {
            bool cut;
            {
                std::lock_guard<std::mutex> l(job->m);
                cut = job->cut;
            }
            if (cut) fail(halted ? "The person at the program pressed Stop." : "it was called off");
            else if (begun || !wait_ || in.down || in.rdown) {
                if (!begun) { // the controls have been listed by now
                    begun = true;
                    fresh.clear();
                    begin();
                    todo.assign(fresh.begin(), fresh.end());
                    fresh.clear();
                } else if (!todo.empty() && (!wait_ || in.down || in.rdown)) {
                    std::function<bool()> f = std::move(todo.front());
                    todo.pop_front();
                    fresh.clear();
                    if (!f()) todo.push_front(std::move(f));
                    todo.insert(todo.begin(), fresh.begin(), fresh.end());
                    fresh.clear();
                }
            }
            if (failed || (begun && todo.empty())) finish();
        }
        g_hands.on = job && handy && !(wait_ && !in.down && !in.rdown);
        g_hands.dx = in.x - ox, g_hands.dy = in.y - oy;
        A.ui.record = job != nullptr;
        if (job) lastT = now_();
    }
    void next(const Input& real, bool wait_) {
        if (wait_ || real.down || real.rdown || (!A.ui.editing.empty() && now_() - typedT < 3)) return; // the person is in the middle of something
        {
            std::lock_guard<std::mutex> l(mx);
            if (queue.empty()) return;
            job = queue.front();
            queue.pop_front();
            count++;
        }
        todo.clear();
        out.clear(), img.clear();
        handy = failed = begun = false;
        noteWas = A.note, noteTWas = A.noteT;
        const std::string why = job->args["why"].str(), line = describe();
        step_ = note(job->who, why.empty() ? line : why, AI_GOING);
        if (!why.empty()) change(step_, line);
    }
    void finish() {
        const AiTool* d = aiTool(job->tool);
        const std::string brief = out;
        if (!failed && d && !d->looks) out += aftermath();
        A.oneStep = false;
        if (failed && A.we) A.endTouch();
        Input& in = g_hands.in;
        in.down = in.rdown = in.pressed = in.rpressed = in.shift = in.ctrl = g_hands.mid = false;
        memset(g_hands.held, 0, sizeof g_hands.held);
        todo.clear();
        const bool say_ = job->tool == "say";
        if (!say_) {
            const std::string first = d && d->looks && !failed ? job->tool == "screenshot" ? brief : "" : shortly(brief, 220);
            change(step_, first, failed ? AI_WRONG : AI_DONE);
        }
        job->image = img;
        over(job, out, failed);
        job.reset();
        handy = false;
    }

    // ---- a model of one's own: on this PC, or behind a key
    struct Ask {
        std::string id, name, args;
    };
    struct Turn {
        int role; // 0 the person, 1 the model, 2 what a tool answered
        std::string text, image, id;
        bool bad = false;
        Json raw; // Claude: exactly what it sent, it wants that back
        std::vector<Ask> calls;
    };
    struct Setup {
        std::string url, model, key;
        bool claude, sees, local;
    };
    std::vector<Turn> turns;
    std::vector<std::string> asks; // under mx
    std::thread brain;
    wire::Call call;
    std::atomic<bool> brainBusy{ false }, brainStop{ false };
    std::string line; // what is typed for it
    std::vector<std::string> models; // under mx: what its server has
    std::string modelsNote;
    std::atomic<bool> listing{ false };
    static const char* const* whoNames() {
        static const char* const N[AI_WHO] = { "Ollama", "LM Studio", "OpenAI", "Claude", "Other" };
        return N;
    }
    static const char* usual(int i) {
        static const char* const U[AI_WHO] = { "http://127.0.0.1:11434/v1", "http://127.0.0.1:1234/v1", "https://api.openai.com/v1", "https://api.anthropic.com/v1", "http://127.0.0.1:8080/v1" };
        return U[i];
    }
    static Setup setup() {
        const AiCfg& c = A.aic;
        Setup s;
        s.url = c.url[c.who].empty() ? usual(c.who) : c.url[c.who];
        while (!s.url.empty() && s.url.back() == '/') s.url.pop_back();
        s.model = c.model[c.who];
        s.key = c.key[c.who];
        s.claude = c.who == 3;
        s.sees = c.sees;
        s.local = c.who < 2 || c.who == 4;
        if (s.model.empty() && s.claude) s.model = "claude-opus-5-6";
        return s;
    }
    static std::string heads(const Setup& s) {
        std::string h = "Content-Type: application/json\r\n";
        std::string key;
        for (char c : s.key)
            if (c > 32 && c < 127) key += c;
        if (s.claude) h += "anthropic-version: 2023-06-01\r\n" + (key.empty() ? "" : "x-api-key: " + key + "\r\n");
        else if (!key.empty()) h += "Authorization: Bearer " + key + "\r\n";
        return h;
    }
    static std::string whyNot(int status, const std::string& body, const std::string& why) {
        if (!status) return why;
        Json j;
        std::string t;
        if (Json::parse(body, j)) t = j["error"].t == Json::STR ? j["error"].s : j["error"]["message"].str(j["message"].str());
        if (status == 401 || status == 403) return "the key was not accepted" + (t.empty() ? "" : ": " + t);
        return "it answered " + std::to_string(status) + (t.empty() ? "" : ": " + t);
    }
    static std::vector<std::string> ask4models(const Setup& s, wire::Call& c, std::string& why) {
        std::vector<std::string> o;
        std::string body;
        const int st = wire::fetch("GET", s.url + "/models", heads(s), "", [&](const char* d, size_t n) { if (body.size() < 4u << 20) body.append(d, n); }, c, why, 15000);
        Json j;
        if (st != 200 || !Json::parse(body, j)) {
            why = whyNot(st, body, why);
            if (why.empty()) why = "that is not a server for models";
            return o;
        }
        for (const Json& m : j["data"].a) o.push_back(m["id"].str());
        why = o.empty() ? "it has no models yet" : "";
        return o;
    }
    static Json request(const Setup& s, const std::vector<Turn>& t) {
        Json o = Json::obj().set("model", s.model).set("stream", true), msg = Json::arr(), tools = Json::arr();
        int pics = 0;
        std::vector<char> pic(t.size(), 0), old(t.size(), 0);
        size_t n = 0;
        for (size_t i = t.size(); i-- > 0;) { // only the last two pictures go along, and old answers in short
            if (!t[i].image.empty() && s.sees && pics++ < 2) pic[i] = 1;
            if (t[i].role == 2 && n++ > 14) old[i] = 1;
        }
        auto textOf = [&](size_t i) { return old[i] ? shortly(t[i].text, 300) : t[i].text; };
        if (s.claude) {
            for (size_t i = 0; i < t.size(); i++) {
                if (t[i].role == 1) {
                    msg.add(Json::obj().set("role", "assistant").set("content", t[i].raw));
                    continue;
                }
                Json c = Json::arr();
                for (; i < t.size() && t[i].role != 1; i++) {
                    Json in = Json::arr().add(Json::obj().set("type", "text").set("text", textOf(i).empty() ? "done" : textOf(i)));
                    if (pic[i]) in.add(Json::obj().set("type", "image").set("source", Json::obj().set("type", "base64").set("media_type", "image/jpeg").set("data", base64(t[i].image))));
                    if (t[i].role == 2) c.add(Json::obj().set("type", "tool_result").set("tool_use_id", t[i].id).set("content", in).set("is_error", t[i].bad));
                    else
                        for (const Json& b : in.a) c.add(b);
                }
                i--;
                msg.add(Json::obj().set("role", "user").set("content", c));
            }
            for (const AiTool& d : AI_TOOLS)
                if (s.sees || strcmp(d.name, "screenshot")) tools.add(Json::obj().set("name", d.name).set("description", d.about).set("input_schema", aiSchema(d)));
            const Json keep = Json::obj().set("type", "ephemeral");
            if (!msg.a.empty() && !msg.a.back().get("content")->a.empty() && msg.a.back()["role"].str() == "user") msg.a.back().get("content")->a.back().set("cache_control", keep);
            o.set("max_tokens", 16000).set("system", Json::arr().add(Json::obj().set("type", "text").set("text", AI_HOW).set("cache_control", keep)));
        } else {
            msg.add(Json::obj().set("role", "system").set("content", AI_HOW));
            Json seen = Json::arr();
            for (size_t i = 0; i <= t.size(); i++) {
                if ((i == t.size() || t[i].role != 2) && !seen.a.empty()) { // a tool can only answer in words here
                    msg.add(Json::obj().set("role", "user").set("content", seen));
                    seen = Json::arr();
                }
                if (i == t.size()) break;
                if (t[i].role == 0) msg.add(Json::obj().set("role", "user").set("content", t[i].text));
                else if (t[i].role == 1) {
                    Json m = Json::obj().set("role", "assistant").set("content", t[i].text), c = Json::arr();
                    for (const Ask& q1 : t[i].calls) c.add(Json::obj().set("id", q1.id).set("type", "function").set("function", Json::obj().set("name", q1.name).set("arguments", q1.args)));
                    if (!c.a.empty()) m.set("tool_calls", c);
                    msg.add(m);
                } else {
                    msg.add(Json::obj().set("role", "tool").set("tool_call_id", t[i].id).set("content", textOf(i).empty() ? "done" : textOf(i)));
                    if (pic[i]) seen.add(Json::obj().set("type", "text").set("text", "The screenshot:")).add(Json::obj().set("type", "image_url").set("image_url", Json::obj().set("url", "data:image/jpeg;base64," + base64(t[i].image))));
                }
            }
            for (const Json& f : aiFunctions().a)
                if (s.sees || f["function"]["name"].str() != "screenshot") tools.add(f);
        }
        return o.set("messages", msg).set("tools", tools);
    }
    struct Reply { // put together from the pieces it comes in
        bool claude = false;
        std::string text, thought, bad, buf, whole;
        std::vector<Ask> calls;
        std::vector<Json> blocks;
        std::vector<std::string> parts;
        bool any = false;
        void piece(const Json& j) {
            any = true;
            if (j.has("error")) bad = j["error"].t == Json::STR ? j["error"].s : j["error"]["message"].str("it went wrong");
            if (claude) {
                const std::string ty = j["type"].str();
                const size_t i = (size_t)tmax(0.0, tmin(500.0, j["index"].num()));
                if (!ty.compare(0, 13, "content_block") && blocks.size() <= i) blocks.resize(i + 1), parts.resize(i + 1);
                if (ty == "content_block_start") {
                    blocks[i] = j["content_block"];
                    text += blocks[i]["type"].str() == "text" ? blocks[i]["text"].str() : "";
                } else if (ty == "content_block_delta") {
                    const Json& d = j["delta"];
                    const std::string k = d["type"].str(), f = k == "text_delta" ? "text" : k == "thinking_delta" ? "thinking" : k == "signature_delta" ? "signature" : "";
                    if (k == "input_json_delta") parts[i] += d["partial_json"].str();
                    else if (!f.empty()) {
                        blocks[i].set(f, blocks[i][f.c_str()].str() + d[f.c_str()].str());
                        if (f == "text") text += d["text"].str();
                        if (f == "thinking") thought += d["thinking"].str();
                    }
                }
                return;
            }
            const Json& c = j["choices"].at(0);
            const Json& d = c.has("delta") ? c["delta"] : c["message"];
            text += d["content"].t == Json::STR ? d["content"].s : "";
            thought += d["reasoning_content"].str(d["reasoning"].t == Json::STR ? d["reasoning"].s : "");
            for (size_t n = 0; n < d["tool_calls"].a.size(); n++) {
                const Json& q = d["tool_calls"].a[n];
                const size_t i = q.has("index") ? (size_t)tmax(0.0, tmin(200.0, q["index"].num())) : c.has("delta") ? calls.size() : n;
                if (calls.size() <= i) calls.resize(i + 1);
                if (q.has("id") && !q["id"].str().empty()) calls[i].id = q["id"].str();
                calls[i].name += q["function"]["name"].str();
                calls[i].args += q["function"]["arguments"].str();
            }
        }
        void feed(const char* d, size_t n) {
            if (whole.size() < 8u << 20) whole.append(d, n);
            buf.append(d, n);
            size_t e;
            while ((e = buf.find('\n')) != std::string::npos) {
                std::string l = buf.substr(0, e);
                buf.erase(0, e + 1);
                if (!l.empty() && l.back() == '\r') l.pop_back();
                Json j;
                if (!l.compare(0, 5, "data:") && Json::parse(l.substr(5), j) && j.t == Json::OBJ) piece(j);
            }
        }
        void end() {
            Json j;
            if (!any && Json::parse(whole, j)) { // it does not stream
                if (claude) {
                    blocks = j["content"].a, parts.assign(blocks.size(), "");
                    for (const Json& b : blocks) text += b["type"].str() == "text" ? b["text"].str() : "";
                } else piece(j);
            }
            std::vector<Json> keep;
            for (size_t i = 0; i < blocks.size(); i++) {
                Json b = blocks[i];
                const std::string ty = b["type"].str();
                if (ty.empty() || (ty == "text" && b["text"].str().empty())) continue;
                if (ty == "tool_use") {
                    Json in;
                    if (!parts[i].empty()) b.set("input", Json::parse(parts[i], in) && in.t == Json::OBJ ? in : Json::obj());
                    calls.push_back({ b["id"].str(), b["name"].str(), b["input"].dump() });
                }
                keep.push_back(b);
            }
            blocks = keep;
            std::vector<Ask> good;
            for (Ask& a : calls)
                if (!a.name.empty()) {
                    if (a.id.empty()) a.id = "call_" + std::to_string(good.size());
                    if (a.args.empty()) a.args = "{}";
                    good.push_back(a);
                }
            calls = good;
        }
    };
    void think(const std::string& what) { // the person asked for something
        note("you", what, AI_SAID);
        {
            std::lock_guard<std::mutex> l(mx);
            asks.push_back(what);
            halted = paused = false;
        }
        if (brainBusy && !brainStop) return; // it is told in its next round
        if (brain.joinable()) brain.join();
        brainStop = false;
        call.stop = false;
        brainBusy = true;
        const Setup s = setup();
        brain = std::thread([this, s] {
            run(s);
            brainBusy = false;
        });
    }
    void run(Setup s) {
        std::string who = s.model;
        if (s.model.empty()) {
            std::string why;
            const std::vector<std::string> m = ask4models(s, call, why);
            if (m.empty() || !s.local) {
                note("ggscapes", m.empty() ? "No model answered: " + why : "Choose a model first, under Model", AI_WRONG);
                std::lock_guard<std::mutex> l(mx);
                asks.clear();
                return;
            }
            s.model = who = m[0];
        }
        who = shortly(who.substr(who.rfind('/') + 1), 28);
        for (int round_ = 0; round_ < 120 && !brainStop && !g_quit; round_++) {
            {
                std::lock_guard<std::mutex> l(mx);
                for (const std::string& q1 : asks) {
                    Turn t;
                    t.role = 0, t.text = q1;
                    turns.push_back(t);
                }
                asks.clear();
            }
            const int st = note(who, "Thinking", AI_THINKS);
            Reply r;
            r.claude = s.claude;
            std::string why;
            double last = 0;
            const int code = wire::fetch("POST", s.url + (s.claude ? "/messages" : "/chat/completions"), heads(s), request(s, turns).dump(), [&](const char* d, size_t n) {
                r.feed(d, n);
                if (now_() - last < .08) return;
                last = now_();
                const std::string& t = r.text.empty() ? r.thought : r.text;
                std::string now = !r.calls.empty() ? "preparing " + r.calls.back().name : t.size() > 170 ? "..." + t.substr(t.size() - 170) : t;
                for (const Json& b : r.blocks)
                    if (b["type"].str() == "tool_use") now = "preparing " + b["name"].str();
                change(st, now);
            }, call, why);
            r.end();
            if (code != 200 || !r.bad.empty()) {
                change(st, r.bad.empty() ? whyNot(code, r.whole, why) : r.bad, AI_WRONG, "No answer");
                break;
            }
            Turn t;
            t.role = 1, t.text = r.text, t.calls = r.calls;
            t.raw = Json::arr();
            for (const Json& b : r.blocks) t.raw.add(b);
            if (t.text.empty() && t.calls.empty()) {
                change(st, "it said nothing", AI_WRONG, "No answer");
                break;
            }
            turns.push_back(t);
            if (t.text.empty()) change(st, "", AI_DONE);
            else change(st, "", AI_SAID, shortly(t.text, 1200));
            for (const Ask& c : t.calls) {
                auto j = std::make_shared<AiJob>();
                j->tool = c.name, j->who = who;
                Turn a;
                a.role = 2, a.id = c.id;
                if (brainStop) a.text = "The person pressed Stop.", a.bad = true;
                else if (!Json::parse(c.args, j->args)) a.text = "the parameters were not JSON", a.bad = true;
                else {
                    carry(j, nullptr);
                    a.text = j->text, a.image = j->image, a.bad = j->bad;
                    if (!a.image.empty() && !s.sees) a.image.clear();
                }
                turns.push_back(a);
            }
            std::lock_guard<std::mutex> l(mx);
            if (t.calls.empty() && asks.empty()) break;
        }
        if (brainStop) note("ggscapes", "Stopped", AI_SAID);
    }
    void list() { // the models its server has
        if (listing) return;
        listing = true;
        const Setup s = setup();
        {
            std::lock_guard<std::mutex> l(mx);
            models.clear();
            modelsNote = "asking " + s.url;
        }
        std::thread([this, s] {
            wire::Call c;
            std::string why;
            const std::vector<std::string> m = ask4models(s, c, why);
            {
                std::lock_guard<std::mutex> l(mx);
                models = m;
                modelsNote = m.empty() ? why : std::to_string(m.size()) + " there. Click one";
            }
            listing = false;
        }).detach();
    }

    // ---- the page in the window
    Ui P;
    int page_ = 0;
    float back_ = 0, modelScroll = 0;
    bool held_ = false, greeted = false;
    bool wanted() { // there is something to do, so the window may not sleep
        std::lock_guard<std::mutex> l(mx);
        return job || (!queue.empty() && !paused);
    }
    bool typing() const { return !P.editing.empty() || !P.next.empty(); }
    void stepRow(const AiStep& s, float x, float& y, float w, bool draw) { // y: its lower end, goes up
        const float K = A.k, in = 13 * K;
        const bool said = s.state == AI_SAID;
        float h = said ? 0 : 16 * K, sub = 0;
        const std::string text = said ? shortly(s.line, 600) : shortly(s.sub, 240);
        if (!text.empty()) P.wrap(0, sub, w - in, text, SMALL, INK, 13 * K, false);
        h += sub + 13 * K;
        y -= h;
        if (!draw) return;
        float ty = y + 11 * K;
        const bool live = s.state == AI_GOING || s.state == AI_THINKS;
        const float on = live ? .5f + .5f * sinf((float)now_() * 7) : 1, sq = 7 * K;
        P.rect(x, y + 5 * K, sq, sq, s.state == AI_WRONG || live ? MARK : said ? LAND : INK, live ? .35f + .65f * on : 1);
        if (said) P.frame(x, y + 5 * K, sq, sq, K, INK);
        if (!said) {
            char b[24];
            const double t = (s.t1 > 0 ? s.t1 : now_()) - s.t0;
            snprintf(b, sizeof b, t < 10 ? "%.1f s" : "%.0f s", t);
            P.write(x + w, ty, b, SMALL, SOFT, 2);
            P.write(x + in, ty, s.line, BODY, s.state == AI_WRONG ? MARK : INK, 0, w - in - 44 * K);
            ty += 14 * K;
        }
        if (!text.empty()) P.wrap(x + in, ty, w - in, text, SMALL, said ? INK : SOFT, 13 * K);
    }
    bool page(const Input& real) { // true: the mouse is on it, and not for what is under it
        const float K = A.k;
        if (P.k != K || P.font.px.empty()) P.font = A.ui.font, P.k = K;
        std::deque<AiStep> all;
        std::string who, mnote;
        std::vector<std::string> ms;
        bool pause_, halt_, greet_;
        int waits, n;
        {
            std::lock_guard<std::mutex> l(mx);
            all = steps;
            who = lastWho, pause_ = paused, halt_ = halted, greet_ = greet, waits = (int)queue.size(), n = count;
            ms = models, mnote = modelsNote;
        }
        if ((greet_ || asking) && !greeted) greeted = true, A.aiOpen = true; // the first time it opens by itself
        const bool busy = job || waits || brainBusy, bar = !A.aiOpen && (busy || pause_ || halt_ || now_() - lastT < 4);
        Input in = real;
        const float w = tmin(330 * K, A.vpW - 90 * K), x = A.vpX + A.vpW - w - 8 * K, y = A.vpY + 8 * K, h = bar ? 30 * K : tmin(A.vpH - 16 * K, 470 * K);
        const bool shown = A.aiOpen || bar, here = shown && real.x >= x && real.y >= y && real.x < x + w && real.y < y + h;
        if (real.pressed || real.rpressed) held_ = here;
        const bool mine = held_ || (here && !real.down && !real.rdown);
        if (!mine) in.x = in.y = -1e5f, in.wheel = 0;
        if (!real.down && !real.rdown && !real.released) held_ = false;
        if (real.pressed && !here && typing()) P.editing.clear();
        P.begin(in);
        if (!shown) return false;
        P.rect(x + 3 * K, y + 3 * K, w, h, INK, .22f);
        P.rect(x, y, w, h, PANEL);
        P.frame(x, y, w, h, K, INK);
        if (bar) {
            const bool stop1 = P.button("bstop", x + w - 48 * K, y + 4 * K, 44 * K, 22 * K, halt_ ? "Go on" : "Stop", false, !halt_);
            if (P.hit("bopen", x, y, w - 52 * K, h)) A.aiOpen = true;
            std::string t = halt_ ? "Stopped" : pause_ ? "Paused" : "";
            for (size_t i = all.size(); i-- > 0 && t.empty();)
                if (all[i].state != AI_SAID) t = all[i].line;
            P.rect(x + 9 * K, y + 11 * K, 8 * K, 8 * K, MARK, busy ? .4f + .6f * (.5f + .5f * sinf((float)now_() * 7)) : .3f);
            P.write(x + 24 * K, P.mid(y, h, BODY), t.empty() ? who : t, BODY, INK, 0, w - 84 * K);
            if (stop1) halt_ ? goOn() : stop();
            return mine;
        }
        const float M = 12 * K, w1 = w - 2 * M, X = x + M;
        static const char* const T[3] = { "Live", "Connect", "Model" };
        const int t = P.segments("aitab", X, y + 9 * K, w1 - 34 * K, 24 * K, T, 3, page_);
        if (t >= 0) page_ = t;
        if (P.button("aix", x + w - M - 26 * K, y + 9 * K, 26 * K, 24 * K, "x")) A.aiOpen = false;
        float ty = y + 42 * K;
        const float foot = y + h;
        if (asking) {
            ty += 10 * K;
            P.wrap(X, ty, w1, "An AI program on this PC would like to use ggscapes.", BODY, INK, 17 * K);
            const float bw = (w1 - 6 * K) / 2;
            if (P.button("ayes", X, ty - 6 * K, bw, 24 * K, "Let it", false, true)) A.aic.serve = true, serve(true), A.saveCfg();
            if (P.button("ano", X + bw + 6 * K, ty - 6 * K, bw, 24 * K, "No")) asking = false;
            ty += 26 * K;
        }
        if (page_ == 0) live(X, ty, w1, foot, all, who, busy, pause_, halt_, waits, n, here ? in.wheel : 0);
        else if (page_ == 1) connect(X, ty, w1);
        else model(X, ty, w1, foot, ms, mnote, here ? in.wheel : 0);
        return mine;
    }
    void live(float X, float ty, float w1, float foot, const std::deque<AiStep>& all, const std::string& who, bool busy, bool pause_, bool halt_, int waits, int n, float wheel_) {
        const float K = A.k, bh = 24 * K;
        std::string s = halt_ ? "Stopped. Nothing is done until you let it." : pause_ ? "Paused" : brainBusy ? "Your model is at work" : who.empty() ? (port ? "Ready, nobody has connected yet" : "Ask your own model below, or see Connect") : who + (busy ? " is at work" : " is connected");
        if (n) s += ", " + std::to_string(n) + (n == 1 ? " step" : " steps") + (waits ? ", " + std::to_string(waits) + " waiting" : "");
        P.write(X, ty + 12 * K, s, SMALL, SOFT, 0, w1);
        ty += 20 * K;
        const float bw = 62 * K;
        if (halt_) {
            if (P.button("ago", X, ty, bw * 2 + 5 * K, bh, "Go on", false, true)) goOn();
        } else {
            if (P.button("apause", X, ty, bw, bh, pause_ ? "Go on" : "Pause", pause_)) {
                std::lock_guard<std::mutex> l(mx);
                paused = !paused;
            }
            if (P.button("astop", X + bw + 5 * K, ty, bw, bh, "Stop", false, busy)) stop();
        }
        static const char* const S[3] = { "Slow", "Normal", "Fast" };
        const int q1 = P.segments("apace", X + bw * 2 + 14 * K, ty, w1 - bw * 2 - 14 * K, bh, S, 3, A.aic.pace);
        if (q1 >= 0) A.aic.pace = q1, A.saveCfg();
        ty += bh + 7 * K;
        P.rect(X, ty, w1, K, RULE);
        const float ask = foot - 36 * K, low = ask - 7 * K;
        P.rect(X, low, w1, K, RULE);
        P.clip(X, ty + K, w1 + 4 * K, low - ty - K);
        back_ = tmax(0.0f, back_ + wheel_ * 40 * K);
        float y = low - 6 * K + back_, all_ = 0;
        for (size_t i = all.size(); i-- > 0;) {
            const bool draw = y > ty;
            const float was = y;
            stepRow(all[i], X, y, w1, draw && y - 200 * K < low);
            all_ += was - y;
        }
        back_ = clampf(back_, 0, tmax(0.0f, all_ - (low - ty) + 12 * K));
        if (all.empty()) {
            float hy = ty + 24 * K;
            P.wrap(X, hy, w1, "Every step an AI takes shows up here while it happens, and its pointer moves over the window. Your own mouse goes first; Esc stops it.", BODY, SOFT, 17 * K);
        }
        P.noClip();
        const float sw = 50 * K;
        const bool go = P.button("asend", X + w1 - sw, ask, sw, 26 * K, "Ask", false, !line.empty() || P.editing == "aline");
        const bool ed = P.editing == "aline";
        std::string typed = ed ? P.text : line;
        if (P.field("aline", X, ask, w1 - sw - 5 * K, 26 * K, line, "ask your model to do something", 600)) {
            if (P.in.pressed) return; // only clicked elsewhere: it stays there to be sent
            typed = line;
            line.clear();
            if (!typed.empty()) back_ = 0, think(typed);
        } else if (go && !typed.empty()) {
            line.clear();
            P.editing.clear();
            back_ = 0;
            think(typed);
        }
    }
    static std::string exe() {
        wchar_t me[MAX_PATH];
        GetModuleFileNameW(0, me, MAX_PATH);
        return utf8(me);
    }
    void connect(float X, float ty, float w1) {
        const float K = A.k;
        bool on = port != 0;
        if (P.toggle("aserve", X, ty, w1, "let AI programs on this PC connect", on)) {
            A.aic.serve = on;
            serve(on);
            A.saveCfg();
        }
        ty += 12 * K;
        const std::string url = "http://127.0.0.1:" + std::to_string(port ? port : AI_PORT) + "/mcp";
        P.wrap(X, ty, w1, on ? "MCP is at " + url + ". Only programs on this PC can reach it." : "Off. Nothing can connect.", SMALL, SOFT, 14 * K);
        ty += 2 * K;
        P.heading(X, ty, w1, "Claude Desktop, LM Studio, Cursor");
        ty += 13 * K;
        P.wrap(X, ty, w1, "Copy this into the program's MCP settings file and start it again. It opens ggscapes by itself when it is needed.", SMALL, SOFT, 14 * K);
        if (P.button("acfg", X, ty - 4 * K, w1, 25 * K, "Copy the setup")) {
            const Json o = Json::obj().set("command", exe()).set("args", Json::arr().add("--mcp"));
            toClipboard(wnd, Json::obj().set("mcpServers", Json::obj().set("ggscapes", o)).dump());
            A.say("copied");
        }
        ty += 30 * K;
        P.heading(X, ty, w1, "Claude Code and others by address");
        ty += 6 * K;
        const float bw = (w1 - 6 * K) / 2;
        if (P.button("acc", X, ty, bw, 25 * K, "Copy the command")) toClipboard(wnd, "claude mcp add --transport http ggscapes " + url), A.say("copied");
        if (P.button("aurl", X + bw + 6 * K, ty, bw, 25 * K, "Copy the address")) toClipboard(wnd, url), A.say("copied");
        ty += 30 * K;
        P.heading(X, ty, w1, "scripts and other software");
        ty += 13 * K;
        P.wrap(X, ty, w1, "GET /api/tools lists what can be done, POST /api/click and the others do it, GET /events tells every step live. README.txt has examples.", SMALL, SOFT, 14 * K);
    }
    void model(float X, float ty, float w1, float foot, const std::vector<std::string>& ms, const std::string& mnote, float wheel_) {
        const float K = A.k;
        AiCfg& c = A.aic;
        ty += 4 * K;
        const int q1 = P.segments("awho", X, ty, w1, 24 * K, whoNames(), AI_WHO, c.who);
        if (q1 >= 0) {
            c.who = q1;
            P.editing.clear();
            modelScroll = 0;
            std::lock_guard<std::mutex> l(mx);
            models.clear();
            modelsNote.clear();
            A.saveCfg();
        }
        ty += 32 * K;
        auto row = [&](const char* id, const char* name, std::string& v, const char* empty) {
            P.write(X, P.mid(ty, 25 * K, BODY), name, BODY, INK);
            const bool r = P.field(id + std::to_string(c.who), X + 58 * K, ty, w1 - 58 * K, 25 * K, v, empty, 400);
            ty += 30 * K;
            if (r) A.saveCfg();
            return r;
        };
        row("aurl", "address", c.url[c.who], usual(c.who));
        row("amodel", "model", c.model[c.who], c.who == 3 ? "claude-opus-5-6" : c.who < 2 || c.who == 4 ? "the first one it has" : "choose one below");
        std::string key; // it is not shown again
        if (row("akey", "key", key, !c.key[c.who].empty() ? "kept, only for this Windows user" : c.who < 2 || c.who == 4 ? "none needed" : "paste your key")) c.key[c.who] = key, A.saveCfg();
        if (P.toggle("asees", X, ty, w1, "it can look at pictures", c.sees)) A.saveCfg();
        ty += 5 * K;
        const float bw = (w1 - 6 * K) / 2;
        if (P.button("alist", X, ty, bw, 24 * K, listing ? "asking..." : "Find its models")) list();
        if (P.button("anew", X + bw + 6 * K, ty, bw, 24 * K, "Forget the talk") && !brainBusy) turns.clear(), A.say("your model starts over with the next thing you ask");
        ty += 38 * K;
        if (!mnote.empty()) P.write(X, ty, mnote, SMALL, SOFT, 0, w1), ty += 8 * K;
        const float rh = 21 * K, low = foot - 8 * K;
        modelScroll = clampf(modelScroll - wheel_ * 40 * K, 0, tmax(0.0f, ms.size() * rh - (low - ty)));
        P.clip(X, ty, w1, low - ty);
        for (size_t i = 0; i < ms.size(); i++) {
            const float y = ty + i * rh - modelScroll;
            if (y + rh < ty || y > low) continue;
            const bool on = ms[i] == c.model[c.who], o = P.over(X, y, w1, rh);
            if (on || o) P.rect(X, y, w1, rh, on ? INK : WHITE);
            P.write(X + 6 * K, P.mid(y, rh, BODY), ms[i], BODY, on ? WHITE : INK, 0, w1 - 12 * K);
            if (P.hit("m" + std::to_string(i), X, y, w1, rh)) c.model[c.who] = ms[i], A.saveCfg();
        }
        P.noClip();
    }
    void pointer() { // over everything: where it is, and what it is about to touch
        const float K = A.k;
        P.noClip();
        if (aimA > 0 && job && handy) {
            for (const Ctl& c : A.ui.ctl)
                if (c.id == aimAt.id && c.layer == aimAt.layer) {
                    const float x0 = tmax(c.x - 3 * K, c.x0), y0 = tmax(c.y - 3 * K, c.y0), x1 = tmin(c.x + c.w + 3 * K, c.x1), y1 = tmin(c.y + c.h + 3 * K, c.y1);
                    if (x1 > x0 && y1 > y0) P.frame(x0, y0, x1 - x0, y1 - y0, 2 * K, MARK);
                }
        }
        if (!g_hands.on) return;
        const float x = g_hands.in.x, y = g_hands.in.y, s = g_hands.in.down || g_hands.in.rdown ? .85f : 1;
        auto arrow = [&](float g, Col c) { // rows of a pointer, like a cursor
            const int N = (int)(20 * K * s);
            for (int i = -(int)g; i < N + (int)g; i++) {
                const float t = clampf(i / (float)N, 0, 1), r = t < .72f ? t * 15 * K * s : (1 - (t - .72f) / .28f) * 6 * K * s;
                P.rect(x - g, y + i, r + 2 * g, 1, c);
            }
        };
        arrow(2 * K, WHITE);
        arrow(0, MARK);
        if (g_hands.in.down) P.frame(x - 9 * K, y - 9 * K, 18 * K, 18 * K, 2 * K, MARK);
        const std::string t = shortly(job ? job->who : "", 28);
        if (t.empty()) return;
        const float w = P.font.width(t.c_str(), SMALL) + 10 * K, tx = tmin(x + 14 * K, A.W - w), ty = tmin(y + 18 * K, A.H - 17 * K);
        P.rect(tx, ty, w, 17 * K, MARK);
        P.write(tx + 5 * K, P.mid(ty, 17 * K, SMALL), t, SMALL, WHITE);
    }
    void quit() {
        g_quit = true;
        if (wnd) RemovePropW(wnd, AI_PROP);
        wire::unserve();
        stop();
        evCv.notify_all();
        if (brain.joinable()) brain.join();
    }
};
static Ai g_ai;

// ---- "ggscapes.exe --mcp": started by Claude Desktop and the like, speaks MCP over its standard input and output, and hands what is to
// be done to the program itself, which it opens if it is not open yet. Without a window
static HWND aiWindow(int& port) {
    HWND any = 0;
    port = 0;
    for (HWND w = 0; (w = FindWindowExW(0, w, L"ggscapes", 0)) != 0;) {
        any = w;
        if ((port = (int)(size_t)GetPropW(w, AI_PROP)) != 0) return w;
    }
    return any;
}
static int g_aiTestPort; // the self-test has no window to find
static int aiFindServer(std::string& why) { // its port, or 0
    if (g_aiTestPort) return g_aiTestPort;
    static std::mutex one;
    std::lock_guard<std::mutex> l(one);
    int port;
    HWND w = aiWindow(port);
    if (port) return port;
    if (w) PostMessageW(w, AI_KNOCK, 0, 0);
    else {
        std::wstring line = L"\"" + wide(Ai::exe()) + L"\" --ai", dir = wide(g_dir);
        STARTUPINFOW si = {};
        PROCESS_INFORMATION pi = {};
        si.cb = sizeof si;
        if (!CreateProcessW(0, &line[0], 0, 0, FALSE, CREATE_BREAKAWAY_FROM_JOB, 0, dir.c_str(), &si, &pi) && !CreateProcessW(0, &line[0], 0, 0, FALSE, 0, 0, dir.c_str(), &si, &pi)) {
            why = "ggscapes could not be started";
            return 0;
        }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    for (int i = 0; i < 450 && !g_quit; i++) {
        Sleep(100);
        aiWindow(port);
        if (port) return port;
    }
    why = w ? "ggscapes is open, but AI programs may not connect to it yet. Ask the person to press Let it in its window (or AI, then Connect), and try again" : "ggscapes did not come up";
    return 0;
}
static int aiBridge(HANDLE in, HANDLE out) {
    std::mutex mx;
    std::atomic<int> busy{ 0 };
    std::string who = "an MCP program", d;
    auto put = [&](const std::string& s) {
        const std::string l = s + "\n";
        std::lock_guard<std::mutex> g(mx);
        DWORD n;
        for (size_t at = 0; at < l.size(); at += n)
            if (!WriteFile(out, l.data() + at, (DWORD)(l.size() - at), &n, 0) || !n) return;
    };
    auto pass = [&](const Json& m, const std::string& name) { // to the program, and what it says back
        std::string why, body, buf;
        bool said = false;
        const int port = aiFindServer(why);
        const std::string id = m["id"].dump();
        if (port) {
            wire::Call c;
            auto got = [&](const char* p, size_t n) {
                body.append(p, n);
                buf.append(p, n);
                for (size_t e; (e = buf.find('\n')) != std::string::npos; buf.erase(0, e + 1))
                    if (!buf.compare(0, 6, "data: ")) said = true, put(buf.substr(6, e - 6));
            };
            const int st = wire::fetch("POST", "http://127.0.0.1:" + std::to_string(port) + "/mcp", "Content-Type: application/json\r\nAccept: application/json, text/event-stream\r\nX-Client: " + name + "\r\n", m.dump(), got, c, why, 1800000);
            Json j;
            if (said || st == 202) return;
            if (st == 200 && Json::parse(body, j)) return put(j.dump());
            if (why.empty()) why = "ggscapes answered " + std::to_string(st);
        }
        if (m.has("id")) put(rpcAnswer(m["id"], mcpText(why, true)).dump());
    };
    char b[8192];
    DWORD n;
    while (ReadFile(in, b, sizeof b, &n, 0) && n) {
        d.append(b, n);
        for (size_t e; (e = d.find('\n')) != std::string::npos;) {
            const std::string l = d.substr(0, e);
            d.erase(0, e + 1);
            if (l.find_first_not_of(" \r\t") == std::string::npos) continue;
            Json m, o;
            if (!Json::parse(l.back() == '\r' ? l.substr(0, l.size() - 1) : l, m)) {
                put(rpcError(Json(), -32700, "that is not JSON").dump());
                continue;
            }
            for (const Json& one : m.t == Json::ARR ? m.a : std::vector<Json>(1, m)) {
                if (one["method"].str() == "initialize") {
                    const Json& i = one["params"]["clientInfo"];
                    who = shortly(plain(i.has("title") ? i["title"].str() : i["name"].str(who)), 40);
                }
                int port;
                const bool call_ = !mcpAnswer(one, o), off = one["method"].str() == "notifications/cancelled" && aiWindow(port) && port;
                if (!call_ && o.t != Json::NUL) put(o.dump());
                if (!call_ && !off) continue;
                busy++;
                const std::string name = who;
                std::thread([&, one, name] {
                    pass(one, name);
                    busy--;
                }).detach();
            }
        }
    }
    for (int i = 0; i < 6000 && busy; i++) Sleep(50); // what was begun is still answered
    g_quit = true;
    return 0;
}
