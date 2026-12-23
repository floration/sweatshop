// app.h - the program itself: the catalog on the left, the picture, the board with the nodes, and the settings on the right.
#pragma once
#include "export.h"
#include "ui.h"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

// ---- things done on other threads
struct Workers {
    struct Job {
        ProgramP p;
        Graph g;
    };
    std::vector<std::thread> t;
    std::mutex m;
    std::condition_variable cv, idle;
    std::deque<Job> q;
    int busy = 0;
    bool stopping = false;
    void start(Renderer* r, int n) {
        for (int i = 0; i < n; i++)
            t.emplace_back([this, r] {
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
                std::unique_lock<std::mutex> l(m);
                for (;;) {
                    cv.wait(l, [&] { return stopping || !q.empty(); });
                    if (stopping) return;
                    Job j = std::move(q.front());
                    q.pop_front();
                    if (j.p.use_count() == 1) { // nobody waits for it any more
                        if (q.empty() && !busy) idle.notify_all();
                        continue;
                    }
                    busy++;
                    l.unlock();
                    r->build(*j.p, j.g);
                    if (j.p.use_count() == 1)
                        for (VkPipeline k : j.p->pipe) vkDestroyPipeline(r->dev, k, 0);
                    j = Job();
                    l.lock();
                    busy--;
                    if (q.empty() && !busy) idle.notify_all();
                }
            });
    }
    void add(const ProgramP& p, const Graph& g, bool first) {
        std::lock_guard<std::mutex> l(m);
        if (first) q.push_front({ p, g });
        else q.push_back({ p, g });
        cv.notify_one();
    }
    void drain() {
        std::unique_lock<std::mutex> l(m);
        idle.wait(l, [&] { return q.empty() && !busy; });
    }
    void stop() {
        {
            std::lock_guard<std::mutex> l(m);
            stopping = true;
            q.clear();
        }
        cv.notify_all();
        for (std::thread& k : t) k.join();
        t.clear();
    }
};
struct Photo {
    int w = 0, h = 0;
    std::vector<u8> px;
    bool sent = false;
};
static std::mutex g_photoLock;
static std::map<std::string, Photo> g_photo;
static Photo& photo(const std::string& n) { // with g_photoLock held
    auto it = g_photo.find(n);
    if (it != g_photo.end()) return it->second;
    Photo& p = g_photo[n];
    if (!loadPicture(picPath(n), p.w, p.h, p.px)) p.w = p.h = 0;
    return p;
}
static float photoAspect(const std::string& n) {
    std::lock_guard<std::mutex> l(g_photoLock);
    Photo& p = photo(n);
    return p.h ? p.w / (float)p.h : 1;
}
static std::string shapeOf(const Graph& g) { // all that decides the text of the shaders; the values of the settings do not
    std::string o;
    for (const Node& n : g.n) {
        o += std::to_string(n.id) + n.key + "|" + n.text + "|";
        for (const Link& l : n.from) o += std::to_string(l.node) + "." + std::to_string(l.out) + ",";
    }
    return o;
}

static const char* const STAGE_NAME[] = { "None", "Table", "Street", "Valley", "Studio", "Photo" };
struct Eye {
    float yaw = .6f, pitch = .22f, zoom = 1;
};
static Eye eyeFor(int stage, bool sky) {
    Eye e;
    if (stage == ST_TABLE) e.yaw = .45f, e.pitch = .3f;
    if (stage == ST_STREET) e.yaw = .1f, e.pitch = .02f;
    if (stage == ST_VALLEY) e.yaw = .6f, e.pitch = .04f;
    if (sky) e.pitch = -.2f;
    return e;
}
static Camera cameraFor(int stage, bool sky, const Eye& e) {
    Camera c;
    c.yaw = e.yaw;
    c.pitch = e.pitch;
    c.far_ = 3.4f * e.zoom;
    if (stage == ST_TABLE) c.at = V(0, .45f, 0), c.far_ = 4 * e.zoom;
    if (stage == ST_STREET) c.at = V(0, 1.7f, 0), c.far_ = 4 * e.zoom, c.fov = 52;
    if (stage == ST_VALLEY) c.at = V(0, 4, 0), c.far_ = 4 * e.zoom, c.fov = 52;
    if (sky) c.fov = 56;
    return c;
}

struct Thumb {
    std::string key, shape;
    Graph g;
    ProgramP p;
    Buffers b;
    int drawn = 0;
    u64 used = 0, last = 0;
    float t = 0;
    bool live = false, bad = false;
};
struct Item {
    int kind; // 0 ready-made, 1 a node shown as an effect, 2 a node, 3 saved
    std::string key, name, group, about, from;
};
enum { TAB_FX, TAB_NODES, TAB_SAVED };
enum { XP_VULKAN, XP_PNG, XP_FRAMES, XP_SHEET, XP_MAPS, XP_N };

struct App {
    static const int TW = 160, TH = 100, COLS = Renderer::ATLAS_W / TW, CELLS = COLS * (Renderer::ATLAS_H / TH);
    Renderer r;
    Ui ui;
    Workers w;
    Graph g;
    int W = 0, H = 0;
    float k = 1, fps = 0, fx = 3, dt = 0;
    double now = 0;
    u64 fno = 1;
    bool play = true, dirty = false;
    // the big picture
    ProgramP prog, next;
    std::string shape;
    Buffers buf;
    View view = {}, small_ = {};
    int& stage = g.stage; // -1: chosen by the effect
    int stageWas = -1;
    bool skyWas = false, half = false, code = false, again = false;
    Eye eye;
    float sunYaw = 0, sunHigh = 0; // moved by the right button, on top of what suits the stage
    std::string photoName, error;
    int errorNode = 0, peek = 0, codePass = 0;
    float vx = 0, vy = 0, vw = 1, vh = 1, codeY = 0;
    // the board
    float bx = 0, by = 0, z = 1, ax = 0, ay = 0, aw = 1, ah = 1, split_ = .44f;
    std::set<int> sel;
    int wireNode = 0, wireOut = -1, wireIn = -1; // a wire in the hand: from an output, or backward from an input
    float boxX = 0, boxY = 0, lastX = 0, lastY = 0;
    bool panning = false, moved = false;
    std::string clipText;
    std::vector<std::string> undo, redo;
    std::string state;
    // the menu for adding a node
    bool menu = false;
    float menuX = 0, menuY = 0, putX = 0, putY = 0, menuScroll = 0;
    std::string menuFind;
    int menuNode = 0, menuOut = -1, menuIn = -1;
    // the catalog
    int tab = TAB_FX;
    std::string find_, dragging;
    std::vector<Item> items[3];
    std::set<std::string> shut;
    float scroll[3] = {}, knobY = 0, knobH = 0;
    Thumb th[CELLS];
    std::map<std::string, int> cell;
    // export
    bool xport = false;
    int xk = XP_VULKAN, xsize = 2, xcols = 1, xasked = -1;
    float xsec = 2;
    std::string xdir, say_, saved;
    double sayT = -99;
    // files
    u64 watch = 0;
    double watchT = 0;
    std::vector<std::string> own; // files of the user's own nodes
    std::string libText[LIB_N], docs, effects, example;
    std::mutex pickLock;
    std::string picked;
    bool picking = false;

    void say(const std::string& s) {
        say_ = s;
        sayT = now;
    }

    // ---- the library
    u64 stamp() {
        u64 h = 7;
        for (const Found& f : list(g_dir + "nodes", ".glsl")) h = hashOf(f.name, h ^ f.when * 31);
        return h;
    }
    void readLibrary() {
        g_lib = Library();
        for (int i = 0; i < LIB_N; i++) addLibFile(i, libText[i]);
        own.clear();
        for (const Found& f : list(g_dir + "nodes", ".glsl")) {
            std::string t;
            if (!readFile(g_dir + "nodes\\" + f.name, t)) continue;
            replaceAll(t, "\r", "");
            g_lib.add(f.name, t);
            own.push_back(f.name);
        }
        watch = stamp();
        std::string t;
        readPresets(readFile(g_dir + "nodes\\effects.txt", t) ? t : effects);
        for (auto& l : items) l.clear();
        for (const Preset& p : g_presets) items[TAB_FX].push_back({ 0, p.name, p.name, p.group, p.about, "" });
        std::map<std::string, std::vector<const NodeDef*>> by;
        std::vector<std::string> order;
        for (int mine = 1; mine >= 0; mine--) // one's own nodes come first
            for (auto& d : g_lib.defs) {
                if ((d->mod >= LIB_N) != (mine == 1)) continue;
                if (by[d->group].empty()) order.push_back(d->group);
                by[d->group].push_back(d.get());
            }
        for (const std::string& n : order)
            for (const NodeDef* d : by[n]) {
                items[TAB_NODES].push_back({ 2, d->key, d->name, n, d->about, d->from });
                if (!d->special && d->mod > 0 && d->out[0].kind == K_COL) items[TAB_FX].push_back({ 1, d->key, d->name, n, d->about, d->from });
            }
        scanSaved();
    }
    void scanSaved() {
        items[TAB_SAVED].clear();
        for (const Found& f : list(g_dir + "saved", ".ggs")) {
            std::string n = f.name.substr(0, f.name.size() - 4);
            items[TAB_SAVED].push_back({ 3, n + "*" + std::to_string(f.when), n, "Saved", "", "" });
        }
    }
    void closeGroups() { // to begin with, only the ready-made effects lie open
        for (const Item& i : items[TAB_FX])
            if (i.kind == 1) shut.insert("0" + i.group);
        bool first = true;
        std::string f;
        for (const Item& i : items[TAB_NODES]) {
            if (first) f = i.group;
            first = false;
            if (i.group != f) shut.insert("1" + i.group);
        }
    }
    void forget() { // all shaders, because the library changed
        w.drain();
        for (Thumb& t : th) drop(t);
        cell.clear();
        next.reset();
        r.bury(prog);
        r.bury(buf);
        shape.clear();
    }
    void reload() {
        forget();
        std::string t = g.write();
        readLibrary();
        g.read(t);
        say("Read your nodes again: " + std::to_string(own.size()) + (own.size() == 1 ? " file" : " files"));
    }
    void drop(Thumb& t) {
        r.bury(t.p);
        r.bury(t.b);
        t = Thumb();
    }
    void start(Renderer* = 0) {
        wic();
        g_imageAspect = photoAspect;
        r.picture = [this](const std::string& n) -> const Picture* {
            auto it = r.pics.find(n);
            return it == r.pics.end() ? 0 : &it->second;
        };
        readLibrary();
        closeGroups();
        r.sizeView(small_, TW, TH);
    }
    void size(int w_, int h_, float k_) {
        if (k_ != k || !ui.k || ui.font.px.empty()) {
            ui.font.build(k_);
            r.setFont(ui.font.W, ui.font.H, ui.font.px.data());
        }
        W = w_;
        H = h_;
        k = ui.k = k_;
    }
    // The pictures a graph shows have to be on the graphics card before any drawing starts
    void bring(const std::string& n) {
        if (n.empty()) return;
        std::lock_guard<std::mutex> l(g_photoLock);
        Photo& p = photo(n);
        if (p.sent || !p.w) return;
        r.addPicture(n, p.w, p.h, p.px.data());
        p.sent = true;
        p.px = std::vector<u8>();
    }
    void bring(const Graph& q) {
        for (const Node& n : q.n)
            if (n.def && n.def->special == S_IMAGE) bring(n.text);
    }

    // ---- changing the graph
    void note() { // remember the state for undo
        std::string t = g.write();
        if (t == state) return;
        if (!state.empty()) undo.push_back(state);
        if (undo.size() > 300) undo.erase(undo.begin());
        redo.clear();
        state = t;
    }
    void back(std::vector<std::string>& from, std::vector<std::string>& to) {
        if (from.empty()) return;
        to.push_back(state);
        state = from.back();
        from.pop_back();
        g.read(state);
        tidy();
    }
    void tidy() {
        for (auto i = sel.begin(); i != sel.end();) i = g.find(*i) ? std::next(i) : sel.erase(i);
        if (peek && !g.find(peek)) peek = 0;
    }
    void open(const Graph& n) {
        note();
        g = n;
        sel.clear();
        peek = 0;
        stageWas = -2;
        again = true;
        frame();
    }
    static Graph blank() {
        Graph n;
        n.name = "untitled";
        int a = n.add("core.clouds", 0, 0), b = n.add("core.ramp", 0, 0), c = n.add("core.out_screen", 0, 0);
        n.wire(a, b, "v");
        n.wire(b, c, "color");
        layout(n);
        return n;
    }
    void frame() { // all nodes on the board
        if (g.n.empty()) {
            bx = by = 0;
            z = 1;
            return;
        }
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (const Node& n : g.n) {
            x0 = tmin(x0, n.x);
            y0 = tmin(y0, n.y);
            x1 = tmax(x1, n.x + NODE_W);
            y1 = tmax(y1, n.y + nodeH(n.def));
        }
        bx = (x0 + x1) * .5f;
        by = (y0 + y1) * .5f;
        z = clampf(tmin(aw / k / (x1 - x0 + 60), ah / k / (y1 - y0 + 60)), .3f, 1.1f);
    }
    Graph graphOf(const Item& i) {
        Graph q;
        if (i.kind == 0)
            for (const Preset& p : g_presets)
                if (p.name == i.key) makePreset(p, q);
        if (i.kind == 1 || i.kind == 2)
            if (const NodeDef* d = g_lib.find(i.key)) q = demo(*d);
        if (i.kind == 3) {
            std::string t;
            if (readFile(g_dir + "saved\\" + i.name + ".ggs", t)) q.read(t);
        }
        return q;
    }
    static int bestIn(const NodeDef* d, int kind) {
        for (size_t i = 0; i < d->in.size(); i++)
            if (d->in[i].kind == kind) return (int)i;
        return d->in.empty() ? -1 : 0;
    }
    int addNode(const std::string& key, float x, float y) {
        int id = g.add(key, floorf(x), floorf(y));
        sel = { id };
        return id;
    }
    void copy() {
        clipText.clear();
        for (int i : sel)
            if (const Node* n = g.find(i)) clipText += Graph::writeNode(*n);
    }
    void paste(float dx, float dy) {
        Graph q;
        if (clipText.empty() || !q.read("ggshaders 1\n" + clipText)) return;
        std::map<int, int> to;
        for (Node& n : q.n) to[n.id] = g.next++;
        sel.clear();
        for (Node& n : q.n) {
            n.id = to[n.id];
            n.x += dx;
            n.y += dy;
            for (Link& l : n.from)
                if (l.node) l.node = to[l.node];
            sel.insert(n.id);
            g.n.push_back(n);
        }
    }
    void save() {
        folder(g_dir + "saved");
        std::string n = fileName(g.name);
        say(writeFile(g_dir + "saved\\" + n + ".ggs", g.write()) ? "Saved as saved\\" + n + ".ggs" : "Could not write to the saved folder");
        scanSaved();
    }
    void dropFile(const std::string& p) {
        std::string e = lower(p.substr(tmin(p.size(), p.find_last_of('.')))), n = p.substr(p.find_last_of("\\/") + 1), t;
        if (e == ".ggs") {
            Graph q;
            if (readFile(p, t) && q.read(t)) open(q);
            else say("That file could not be read");
        } else if (e == ".glsl") {
            folder(g_dir + "nodes");
            CopyFileW(wide(p).c_str(), wide(g_dir + "nodes\\" + n).c_str(), FALSE);
        } else {
            std::string in = import(p);
            if (in.empty()) return;
            int id = addNode("core.image", bx - NODE_W / 2, by - 50);
            g.find(id)->text = in;
        }
    }
    std::string import(const std::string& p) { // a picture, copied next to the program. The name it goes by from now on
        std::string n = p.substr(p.find_last_of("\\/") + 1);
        folder(g_dir + "pictures");
        std::string to = g_dir + "pictures\\" + n;
        if (lower(to) != lower(p)) CopyFileW(wide(p).c_str(), wide(to).c_str(), TRUE);
        std::lock_guard<std::mutex> l(g_photoLock);
        if (photo(n).w) return n;
        g_photo.erase(n);
        say("That picture could not be read");
        return "";
    }
    void askPicture() { // the file dialog of Windows, on a thread of its own
        if (picking) return;
        picking = true;
        std::thread([this] {
            CoInitializeEx(0, COINIT_APARTMENTTHREADED);
            IFileOpenDialog* d = 0;
            std::string got = "*";
            if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) {
                COMDLG_FILTERSPEC f = { L"Pictures", L"*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif" };
                d->SetFileTypes(1, &f);
                IShellItem* it = 0;
                wchar_t* s = 0;
                if (SUCCEEDED(d->Show(0)) && SUCCEEDED(d->GetResult(&it)) && SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &s))) {
                    got = utf8(s);
                    CoTaskMemFree(s);
                }
                letGo(it);
                letGo(d);
            }
            CoUninitialize();
            std::lock_guard<std::mutex> l(pickLock);
            picked = got;
        }).detach();
    }

    // ---- small pictures
    int thumb(const std::string& key, bool live, const std::function<Graph()>& make) { // which cell, or -1 while there is none
        auto it = cell.find(key);
        int c = it == cell.end() ? -1 : it->second;
        if (c < 0) {
            u64 old = fno - 1;
            for (int i = 0; i < CELLS && old; i++)
                if (th[i].used < old) {
                    old = th[i].used;
                    c = i;
                }
            if (c < 0) return -1;
            if (!th[c].key.empty()) cell.erase(th[c].key);
            drop(th[c]);
            th[c].key = key;
            th[c].g = make();
            th[c].shape = shapeOf(th[c].g);
            th[c].p = std::make_shared<Program>();
            w.add(th[c].p, th[c].g, false);
            cell[key] = c;
        }
        th[c].used = fno;
        th[c].live = live;
        return th[c].drawn ? c : th[c].bad ? -2 : -1;
    }
    int nodeThumb(int id) { // follows every change of the graph
        std::string key = "n" + std::to_string(id);
        Graph q = showNode(g, id);
        auto it = cell.find(key);
        if (it != cell.end()) {
            Thumb& t = th[it->second];
            std::string s = shapeOf(q);
            if (s != t.shape) {
                int had = t.drawn;
                r.bury(t.p);
                r.bury(t.b);
                t.shape = s;
                t.p = std::make_shared<Program>();
                w.add(t.p, q, true);
                t.drawn = had ? 1 : 0;
                t.bad = false;
            }
            t.g = q;
        }
        return thumb(key, true, [&] { return q; });
    }
    void drawPic(int c, float x, float y, float wd, float hg) {
        if (c < 0) {
            ui.rect(x, y, wd, hg, DARK);
            if (c == -2) ui.write(x + wd * .5f, ui.mid(y, hg, SMALL), "does not work", SMALL, RED, 1, wd);
            else
                for (int i = 0; i < 3; i++) ui.rect(x + wd * .5f + (i - 1) * 7 * k - k, y + hg * .5f - k, 2 * k, 2 * k, (int)(now * 4) % 3 == i ? SOFT : EDGE);
            return;
        }
        float u = c % COLS * TW, v = c / COLS * TH;
        ui.quad(Ui::R(x), Ui::R(y), Ui::R(x + wd), Ui::R(y + hg), (u + .5f) / Renderer::ATLAS_W, (v + .5f) / Renderer::ATLAS_H, (u + TW - .5f) / Renderer::ATLAS_W, (v + TH - .5f) / Renderer::ATLAS_H, 2, { 1, 1, 1 }, 1);
    }
    Shot shotOf(const Graph& q, const ProgramP& p, float t, int st, const Eye* e) {
        Shot s;
        const bool sky = p->sh.find(PS_SKY) >= 0;
        s.p = p;
        s.g = &q;
        s.stage = st >= 0 ? st : q.stage >= 0 ? q.stage : stageFor(q, p->sh.scene);
        s.photo = photoName;
        s.cam = cameraFor(s.stage, sky, e ? *e : eyeFor(s.stage, sky));
        s.time = t;
        s.turn = t * .35f;
        const bool room = !sky && (s.stage == ST_NONE || s.stage == ST_STUDIO); // light from the front there; a low sun in view for skies
        s.sunYaw = sunYaw + (sky ? -2.75f : room ? 1.5f : -2.2f);
        s.sunHigh = sunHigh + (sky ? .4f : .75f);
        return s;
    }
    std::vector<int> due; // thumbs that get drawn in this frame
    void choose(int budget) {
        due.clear();
        std::vector<std::pair<u64, int>> o;
        for (int i = 0; i < CELLS; i++) {
            Thumb& t = th[i];
            if (t.used != fno || !t.p || t.p->state == PG_WAIT) continue;
            if (t.p->state == PG_BAD) {
                t.bad = true;
                if (t.key[0] == 'n') t.drawn = 0;
                continue;
            }
            bool old = t.b.of != t.p.get(); // never drawn since it was built
            if (old || !t.drawn || t.live) o.push_back({ old ? 0 : t.last, i });
        }
        std::sort(o.begin(), o.end());
        for (size_t i = 0; i < o.size() && (int)i < budget; i++) due.push_back(o[i].second);
    }
    void prepare(int budget = 4) { // before drawing
        choose(budget);
        for (int i : due) bring(th[i].g);
        bring(g);
        if (stage == ST_PHOTO) bring(photoName);
        if (next && next->state != PG_WAIT) {
            if (next->state == PG_READY) {
                r.bury(prog);
                r.bury(buf);
                prog = next;
                error.clear();
                errorNode = 0;
            } else {
                error = next->sh.error;
                errorNode = next->sh.errorNode;
            }
            next.reset();
        }
        r.sizeView(view, tmax(16, (int)vw / (half ? 2 : 1)), tmax(16, (int)vh / (half ? 2 : 1)));
    }
    Graph shown() const { return peek ? showNode(g, peek) : g; }
    VkImageView draw(VkCommandBuffer c, int res) {
        for (int i : due) {
            Thumb& t = th[i];
            bool fresh = t.b.of != t.p.get(), mem = remembers(t.p->sh), nodes = t.key[0] == 'n';
            int steps = mem && fresh ? 12 : mem ? 2 : 1;
            if (t.live || mem) t.t = t.last ? t.t + tmin(.2f, (float)(fno - t.last) / 60) : 0;
            for (int s = 0; s < steps; s++) {
                Shot h = shotOf(t.g, t.p, nodes ? fx : 2.85f + t.t + s / 30.0f, -1, 0);
                h.tile = 128;
                r.effect(c, res, h, t.b, small_);
            }
            r.toAtlas(c, small_, i % COLS * TW, i / COLS * TH, TW, TH);
            t.last = fno;
            t.drawn += steps;
            if (mem && t.drawn < 70) t.drawn = tmin(t.drawn, 69);
        }
        if (!prog || prog->state != PG_READY) return 0;
        if (again) r.restart(c, buf);
        again = false;
        if (play || !remembers(prog->sh) || buf.of != prog.get() || buf.w != view.w || buf.h != view.h) {
            Graph q = shown();
            Shot s = shotOf(q, prog, fx, stage, &eye);
            r.effect(c, res, s, buf, view);
        }
        return view.out.v;
    }
    void build() { // new shaders, if the graph needs them
        std::string s;
        Graph q = shown();
        s = shapeOf(q);
        if (s == shape) return;
        shape = s;
        next = std::make_shared<Program>();
        w.add(next, q, true);
    }

    // ---- the board
    float sx(float x) const { return ax + aw * .5f + (x - bx) * z * k; }
    float sy(float y) const { return ay + ah * .5f + (y - by) * z * k; }
    float wx(float x) const { return (x - ax - aw * .5f) / (z * k) + bx; }
    float wy(float y) const { return (y - ay - ah * .5f) / (z * k) + by; }
    static void inAt(const Node& n, int i, float& x, float& y) {
        x = n.x;
        y = n.y + NODE_T + 4 + (i + .5f) * NODE_R;
    }
    static void outAt(const Node& n, int i, float& x, float& y) {
        x = n.x + NODE_W;
        y = n.y + NODE_T + 4 + (n.def->out.size() > 1 ? NODE_PIC + (i + .5f) * NODE_R : NODE_PIC * .5f);
    }
    void trace(float x0, float y0, float x1, float y1, Col c, float wd, float a = 1) { // a copper run: straight, 45 degrees, straight
        float s = 14 * z * k, dx = x1 - x0 - 2 * s, dy = y1 - y0, d = tmin(fabsf(dy), tmax(0.0f, dx)), sg = dy < 0 ? -1.0f : 1.0f;
        if (dx >= fabsf(dy)) {
            float m = x1 - s - fabsf(dy);
            ui.line(x0, y0, m, y0, wd, c, a);
            ui.line(m, y0, x1 - s, y1, wd, c, a);
            ui.line(x1 - s, y1, x1, y1, wd, c, a);
        } else if (dx > 0) { // steep: 45, straight down, 45
            float h = d * .5f, mx = x0 + s + h;
            ui.line(x0, y0, x0 + s, y0, wd, c, a);
            ui.line(x0 + s, y0, mx, y0 + sg * h, wd, c, a);
            ui.line(mx, y0 + sg * h, mx, y1 - sg * h, wd, c, a);
            ui.line(mx, y1 - sg * h, x1 - s, y1, wd, c, a);
            ui.line(x1 - s, y1, x1, y1, wd, c, a);
        } else { // the other end lies behind: around it
            float my = (y0 + y1) * .5f;
            ui.line(x0, y0, x0 + s, y0, wd, c, a);
            ui.line(x0 + s, y0, x0 + s, my, wd, c, a);
            ui.line(x0 + s, my, x1 - s, my, wd, c, a);
            ui.line(x1 - s, my, x1 - s, y1, wd, c, a);
            ui.line(x1 - s, y1, x1, y1, wd, c, a);
        }
    }
    void askMenu(float x, float y, int node = 0, int out = -1, int in = -1) {
        menu = true;
        menuX = x;
        menuY = y;
        putX = wx(x);
        putY = wy(y);
        menuNode = node;
        menuOut = out;
        menuIn = in;
        menuFind.clear();
        menuScroll = 0;
        ui.type("menu", "");
    }
    void takeFromMenu(const std::string& key) {
        menu = false;
        ui.editing.clear();
        int id = addNode(key, menuIn >= 0 ? putX - NODE_W : putX, putY - 30);
        const NodeDef* d = g.find(id)->def;
        const Node* o = g.find(menuNode);
        if (!d || !o || !o->def) return;
        if (menuOut >= 0) g.connect(menuNode, menuOut, id, bestIn(d, o->def->out[menuOut].kind));
        if (menuIn >= 0) g.connect(id, 0, menuNode, menuIn);
    }
    void board() {
        ui.clip(ax, ay, aw, ah);
        ui.rect(ax, ay, aw, ah, BOARD);
        const float zk = z * k;
        float step = 24 * zk;
        while (step < 14 * k) step *= 2;
        for (float x = ax + fmodf(aw * .5f - bx * zk, step) - step; x < ax + aw; x += step) // solder pads in rows
            for (float y = ay + fmodf(ah * .5f - by * zk, step) - step; y < ay + ah; y += step) ui.rect(x, y, tmax(1.0f, k), tmax(1.0f, k), PANEL2);
        const bool in = ui.over(ax, ay, aw, ah);
        const Input& i = ui.in;
        const float R = 5 * zk;
        if (in && i.wheel) {
            float mx = wx(i.x), my = wy(i.y);
            z = clampf(z * powf(1.15f, i.wheel), .25f, 1.6f);
            bx += mx - wx(i.x);
            by += my - wy(i.y);
        }
        // what lies under the mouse
        int hn = 0, hin = -1, hout = -1;
        for (const Node& n : g.n) {
            if (!in) break;
            float h = nodeH(n.def);
            if (i.x >= sx(n.x) && i.x < sx(n.x + NODE_W) && i.y >= sy(n.y) && i.y < sy(n.y + h)) hn = n.id, hin = hout = -1;
            if (!n.def) continue;
            float x, y, r2 = 10 * zk;
            for (size_t q = 0; q < n.def->in.size(); q++) {
                inAt(n, (int)q, x, y);
                if (fabsf(i.x - sx(x)) < r2 && fabsf(i.y - sy(y)) < 8 * zk) hn = n.id, hin = (int)q, hout = -1;
            }
            if (!isResult(n.def))
                for (size_t q = 0; q < n.def->out.size(); q++) {
                    outAt(n, (int)q, x, y);
                    if (fabsf(i.x - sx(x)) < r2 && fabsf(i.y - sy(y)) < 8 * zk) hn = n.id, hout = (int)q, hin = -1;
                }
        }
        if (i.pressed && in) {
            moved = false;
            ui.active = "board";
            if (hout >= 0) wireNode = hn, wireOut = hout, wireIn = -1;
            else if (hin >= 0) {
                Link& l = g.find(hn)->from[hin];
                if (l.node) { // take the plug out
                    wireNode = l.node;
                    wireOut = l.out;
                    wireIn = -1;
                    l = Link();
                } else
                    wireNode = hn, wireIn = hin, wireOut = -1;
            } else if (hn) {
                if (i.dbl) peek = peek == hn || isResult(g.find(hn)->def) ? 0 : hn;
                if (i.shift || i.ctrl) {
                    if (!sel.insert(hn).second) sel.erase(hn);
                } else if (!sel.count(hn))
                    sel = { hn };
                ui.active = "nodes";
                for (size_t q = 0; q + 1 < g.n.size(); q++) // the one that is touched lies on top
                    if (g.n[q].id == hn) std::rotate(g.n.begin() + q, g.n.begin() + q + 1, g.n.end());
            } else if (i.shift) {
                ui.active = "box";
                boxX = wx(i.x);
                boxY = wy(i.y);
            } else
                ui.active = "pan";
        }
        float dx = (i.x - lastX) / zk, dy = (i.y - lastY) / zk;
        if (i.down && (fabsf(dx) > 0 || fabsf(dy) > 0) && !i.pressed) {
            if (ui.active == "nodes")
                for (int s : sel)
                    if (Node* n = g.find(s)) n->x += dx, n->y += dy;
            if (ui.active == "pan") bx -= dx, by -= dy;
            moved = true;
        }
        if (ui.active == "pan" && i.released && !moved) sel.clear();
        if (i.rpressed && in) panning = true, moved = false;
        if (i.mpressed && in) panning = true, moved = true;
        if (panning && (i.rdown || i.mdown)) {
            if (!i.rpressed && !i.mpressed) {
                bx -= dx, by -= dy;
                if (fabsf(dx) + fabsf(dy) > 0) moved = true;
            }
        } else if (panning) {
            panning = false;
            if (!moved && in) askMenu(i.x, i.y);
        }
        // wires, below the nodes
        const float wd = tmax(1.5f, 3 * zk);
        for (const Node& n : g.n)
            for (size_t q = 0; q < n.from.size(); q++) {
                const Node* a = n.from[q].node ? g.find(n.from[q].node) : 0;
                if (!a || !a->def || !n.def) continue;
                float x0, y0, x1, y1;
                outAt(*a, n.from[q].out, x0, y0);
                inAt(n, (int)q, x1, y1);
                bool hot = sel.count(n.id) || sel.count(a->id);
                Col c = KINDC[a->def->out[n.from[q].out].kind];
                trace(sx(x0), sy(y0), sx(x1), sy(y1), DARK, wd + 3 * zk);
                trace(sx(x0), sy(y0), sx(x1), sy(y1), hot ? c : mixc(c, BOARD, .35f), wd);
            }
        for (Node& n : g.n) node(n, hn == n.id && hin < 0 && hout < 0, R, hn == n.id ? hin : -1, hn == n.id ? hout : -1);
        if (ui.active == "box" && i.down) {
            float x0 = tmin(boxX, wx(i.x)), x1 = tmax(boxX, wx(i.x)), y0 = tmin(boxY, wy(i.y)), y1 = tmax(boxY, wy(i.y));
            sel.clear();
            for (const Node& n : g.n)
                if (n.x < x1 && n.x + NODE_W > x0 && n.y < y1 && n.y + nodeH(n.def) > y0) sel.insert(n.id);
            for (float t : { y0, y1 }) ui.line(sx(x0), sy(t), sx(x1), sy(t), 1.5f * k, GOLD);
            for (float t : { x0, x1 }) ui.line(sx(t), sy(y0), sx(t), sy(y1), 1.5f * k, GOLD);
        }
        if (wireNode) {
            const Node* a = g.find(wireNode);
            if (!a || !a->def) wireNode = 0;
            else {
                float x, y;
                if (wireOut >= 0) outAt(*a, wireOut, x, y);
                else inAt(*a, wireIn, x, y);
                Col c = KINDC[wireOut >= 0 ? a->def->out[wireOut].kind : a->def->in[wireIn].kind];
                if (wireOut >= 0) trace(sx(x), sy(y), i.x, i.y, c, wd);
                else trace(i.x, i.y, sx(x), sy(y), c, wd);
                ui.dot_(i.x, i.y, R, c);
                if (!i.down) {
                    Node* t = g.find(hn);
                    bool did = false, far_ = moved;
                    if (t && t->def && hn != wireNode) {
                        if (wireOut >= 0) {
                            int kind = a->def->out[wireOut].kind, to = hin;
                            for (size_t q = 0; to < 0 && q < t->def->in.size(); q++) // anywhere on the node: the first free one that fits
                                if (t->def->in[q].kind == kind && !t->from[q].node) to = (int)q;
                            if (to < 0) to = bestIn(t->def, kind);
                            did = to >= 0 && g.connect(wireNode, wireOut, hn, to);
                        } else
                            did = g.connect(hn, tmax(0, hout), wireNode, wireIn);
                        if (!did) say("That does not go there: it would run in a circle. \"Last frame\" makes that possible");
                    } else if (!t && in && far_)
                        askMenu(i.x, i.y, wireNode, wireOut, wireIn);
                    wireNode = 0;
                    wireOut = wireIn = -1;
                }
            }
        }
        if (!dragging.empty() && i.released && in) {
            int id = addNode(dragging, wx(i.x) - NODE_W / 2, wy(i.y) - 20);
            (void)id;
        }
        // a line of help, and what is wrong with one's own nodes
        ui.write(ax + 10 * k, ay + ah - 10 * k, "Right click: add a node    Double click: look at one    Shift + drag: select    Del: remove    F: show all", SMALL, SOFT, 0, aw - 20 * k);
        for (size_t e = 0; e < g_lib.errors.size() && e < 3; e++) ui.write(ax + 10 * k, ay + 18 * k + e * 15 * k, g_lib.errors[e], SMALL, RED, 0, aw - 20 * k);
        ui.noClip();
    }
    void node(Node& n, bool hot, float R, int hin, int hout) {
        const float zk = z * k, x = sx(n.x), y = sy(n.y), wd = NODE_W * zk, h = nodeH(n.def) * zk;
        if (x > ax + aw || y > ay + ah || x + wd < ax || y + h < ay) return;
        const bool on = sel.count(n.id) != 0, bad = errorNode == n.id || !n.def, res = isResult(n.def);
        ui.plate(x + 3 * zk, y + 4 * zk, wd, h, DARK, 6 * z, .6f);
        ui.outlined(x, y, wd, h, PANEL, bad ? RED : on ? GOLD : hot ? SOFT : EDGE, 6 * z);
        float t = tmax(1.0f, Ui::R(k));
        ui.plate(x + t, y + t, wd - 2 * t, NODE_T * zk, peek == n.id ? GOLD : res ? COPPER : RAISED, 6 * z - .4f);
        ui.rect(x + t, y + NODE_T * zk * .5f, wd - 2 * t, NODE_T * zk * .5f + t, peek == n.id ? GOLD : res ? COPPER : RAISED);
        const int f = z > .8f ? BODY : SMALL;
        const bool idle = res && n.def->special != S_PARTICLES && g.result(n.def->special) != n.id; // only the first one counts
        if (z > .4f) ui.write(x + 8 * zk, ui.mid(y, NODE_T * zk, f), n.def ? n.def->name + (idle ? " (there is one)" : "") : "? " + n.key, f, res || peek == n.id ? DARK : INK, 0, wd - 14 * zk);
        if (!n.def) return;
        const float pw = NODE_PIC * 1.6f * zk, px = x + wd - pw - 8 * zk, py = y + (NODE_T + 4) * zk;
        drawPic(nodeThumb(n.id), px, py, pw, NODE_PIC * zk);
        for (size_t i = 0; i < n.def->in.size(); i++) {
            float qx, qy;
            inAt(n, (int)i, qx, qy);
            Col c = KINDC[n.def->in[i].kind];
            pad(sx(qx), sy(qy), R, c, n.from[i].node != 0, hin == (int)i);
            if (z > .6f) ui.write(sx(qx) + 9 * zk, ui.mid(sy(qy) - 8 * k, 16 * k, SMALL), n.def->in[i].label, SMALL, n.from[i].node ? INK : SOFT, 0, wd - pw - 24 * zk);
        }
        if (!res)
            for (size_t i = 0; i < n.def->out.size(); i++) {
                float qx, qy;
                outAt(n, (int)i, qx, qy);
                pad(sx(qx), sy(qy), R, KINDC[n.def->out[i].kind], true, hout == (int)i);
                if (z > .6f && n.def->out.size() > 1) ui.write(sx(qx) - 9 * zk, ui.mid(sy(qy) - 8 * k, 16 * k, SMALL), i ? n.def->out[i].label : "Result", SMALL, SOFT, 2, pw);
            }
    }
    void pad(float x, float y, float r2, Col c, bool full, bool hot) {
        ui.dot_(x, y, r2 * (hot ? 1.7f : 1.25f), hot ? GOLD : DARK);
        ui.dot_(x, y, r2, c, !full);
    }
    static bool fits(const std::string& f, const std::string& hay) {
        for (const std::string& s : words(f))
            if (hay.find(s) == std::string::npos) return false;
        return true;
    }
    void addMenu() {
        const float wd = 290 * k, row = 24 * k, hh = 44 * k;
        const int most = 11;
        std::vector<const NodeDef*> o;
        std::string f = lower(menuFind);
        for (int pass = 0; pass < 2; pass++) // names first, then what is only mentioned
            for (auto& d : g_lib.defs) {
                if (menuOut >= 0 && d->in.empty()) continue;
                if (menuIn >= 0 && isResult(d.get())) continue;
                bool a = fits(f, lower(d->name)), b = fits(f, lower(d->name + " " + d->group + " " + d->about + " " + d->from));
                if (pass ? b && !a : a) o.push_back(d.get());
            }
        float h = hh + most * row + 8 * k, x = clampf(menuX, 4, W - wd - 4), y = clampf(menuY, 4, H - h - 4);
        ui.plate(x + 4 * k, y + 5 * k, wd, h, DARK, 6, .7f);
        ui.outlined(x, y, wd, h, PANEL, GOLD, 6);
        ui.field("menu", x + 8 * k, y + 8 * k, wd - 16 * k, 28 * k, menuFind, "Which node?", 40, true);
        if (ui.over(x, y, wd, h)) menuScroll -= ui.in.wheel * 3;
        menuScroll = clampf(menuScroll, 0, tmax(0.0f, (float)o.size() - most));
        std::string got;
        for (int i = 0; i < most && i + (int)menuScroll < (int)o.size(); i++) {
            const NodeDef* d = o[i + (int)menuScroll];
            float ry = y + hh + i * row;
            bool hot = ui.over(x + 4 * k, ry, wd - 8 * k, row);
            if (hot) ui.rect(x + 4 * k, ry, wd - 8 * k, row, RAISED);
            ui.dot_(x + 16 * k, ry + row * .5f, 4 * k, isResult(d) ? GOLD : KINDC[d->out[0].kind]);
            float gw = 96 * k;
            ui.write(x + 28 * k, ui.mid(ry, row, BODY), d->name, BODY, INK, 0, wd - 44 * k - gw);
            ui.write(x + wd - 10 * k, ui.mid(ry, row, SMALL), d->group, SMALL, SOFT, 2, gw);
            if (hot && ui.in.pressed) got = d->key;
        }
        if (o.empty()) ui.write(x + 16 * k, y + hh + 18 * k, "Nothing is called that", BODY, SOFT);
        if (ui.in.key(VK_RETURN) && !o.empty()) got = o[(int)menuScroll]->key;
        if (!got.empty()) takeFromMenu(got);
        else if (ui.in.key(VK_ESCAPE) || ((ui.in.pressed || ui.in.rpressed) && !ui.over(x, y, wd, h))) menu = false;
    }

    // ---- left: the catalog
    void catalog(float x, float y, float wd, float h) {
        ui.rect(x, y, wd, h, PANEL);
        float m = 8 * k, cy = y + m;
        int t = ui.segments("tab", x + m, cy, wd - 2 * m, 26 * k, { "Effects", "Nodes", "Saved" }, tab);
        if (t >= 0) tab = t;
        cy += 32 * k;
        ui.field("find", x + m, cy, wd - 2 * m, 26 * k, find_, "Search", 40, true);
        cy += 33 * k;
        const float foot = 74 * k, top = cy, ph = y + h - foot - top;
        const std::string f = lower(find_);
        const float cw = (wd - 3 * m) * .5f, pic = cw * TH / TW, ch = pic + 24 * k, gh = 25 * k;
        float at = top - scroll[tab];
        const Item* hot = 0;
        ui.clip(x, top, wd, ph);
        const std::vector<Item>& l = items[tab];
        int shownN = 0;
        for (size_t a = 0; a < l.size();) {
            size_t e = a;
            while (e < l.size() && l[e].group == l[a].group && l[e].kind == l[a].kind) e++;
            std::vector<const Item*> v;
            for (size_t i = a; i < e; i++)
                if (f.empty() || fits(f, lower(l[i].name + " " + l[i].group + " " + l[i].about + " " + l[i].from))) v.push_back(&l[i]);
            const std::string id = std::to_string(tab) + l[a].group;
            a = e;
            if (v.empty()) continue;
            if (tab == TAB_FX && !shownN && v[0]->kind == 0) {
                ui.write(x + m, at + 17 * k, "READY-MADE", SMALL, COPPER);
                at += 24 * k;
            }
            if (tab == TAB_FX && v[0]->kind == 1 && shownN < 100000) {
                ui.write(x + m, at + 19 * k, "FROM OUR OTHER PROJECTS", SMALL, COPPER);
                at += 26 * k;
                shownN = 100000;
            }
            shownN++;
            bool closed = f.empty() && shut.count(id);
            if (at + gh > top && at < top + ph) {
                bool o = ui.over(x, at, wd, gh);
                if (o) ui.rect(x, at, wd, gh, PANEL2);
                ui.write(x + m + 14 * k, ui.mid(at, gh, BODY), v[0]->group, BODY, o ? GOLD : INK, 0, wd - 70 * k);
                ui.write(x + wd - m, ui.mid(at, gh, SMALL), std::to_string(v.size()), SMALL, SOFT, 2);
                float qx = x + m + 4 * k, qy = at + gh * .5f;
                ui.rect(qx - 4 * k, qy - k, 9 * k, 2 * k, COPPER);
                if (closed) ui.rect(qx - k + .5f * k, qy - 4.5f * k, 2 * k, 9 * k, COPPER);
                if (ui.hit("group" + id, x, at, wd, gh) && f.empty()) {
                    if (closed) shut.erase(id);
                    else shut.insert(id);
                }
            }
            at += gh;
            if (closed) continue;
            for (size_t i = 0; i < v.size(); i++) {
                const Item& it = *v[i];
                float px = x + m + (i % 2) * (cw + m), py = at + (i / 2) * (ch + 6 * k);
                if (py + ch < top || py > top + ph) continue;
                bool o = ui.over(px, py, cw, ch);
                if (o) hot = &it;
                int c = thumb((it.kind == 0 ? "p" : it.kind == 3 ? "s" : "d") + it.key, o, [&] { return graphOf(it); });
                ui.outlined(px, py, cw, ch, PANEL2, o ? GOLD : EDGE, 3);
                drawPic(c, px + 2 * k, py + 2 * k, cw - 4 * k, pic - 2 * k);
                float nx = px + 6 * k;
                if (it.kind == 2)
                    if (const NodeDef* d = g_lib.find(it.key)) {
                        ui.dot_(nx + 3 * k, py + ch - 11 * k, 3.5f * k, isResult(d) ? GOLD : KINDC[d->out[0].kind]);
                        nx += 11 * k;
                    }
                ui.write(nx, py + ch - 7 * k, it.name, SMALL, INK, 0, px + cw - nx - 4 * k);
                std::string hid = "card" + std::to_string(it.kind) + it.key;
                bool hit = ui.hit(hid, px, py, cw, ch);
                if (it.kind == 2 && ui.active == hid && ui.in.down && !ui.over(px, py, cw, ch)) dragging = it.key;
                if (hit) {
                    if (it.kind == 2) {
                        int s = sel.size() == 1 ? *sel.begin() : 0;
                        const Node* n = g.find(s);
                        const bool chain = n && n->def && !isResult(n->def) && ui.in.shift; // Shift: plugged in behind the selected node
                        int id2 = addNode(it.key, chain ? n->x + NODE_W + 58 : bx - NODE_W / 2 + g.n.size() % 5 * 14, chain ? n->y : by - 40 + g.n.size() % 5 * 14);
                        if (chain) g.connect(s, 0, id2, bestIn(g.find(id2)->def, g.find(s)->def->out[0].kind));
                    } else
                        open(graphOf(it));
                }
            }
            at += ((v.size() + 1) / 2) * (ch + 6 * k) + 4 * k;
        }
        if (!shownN) {
            float ty = top + 24 * k;
            ui.wrap(x + m, ty, wd - 2 * m, tab == TAB_SAVED ? "Nothing saved yet. Save writes the effect on the board to the folder saved." : "Nothing is called that.", BODY, SOFT, 18 * k);
        }
        ui.noClip();
        float all = at + scroll[tab] - top;
        if (ui.over(x, top, wd, ph)) scroll[tab] -= ui.in.wheel * 90 * k;
        scroll[tab] = clampf(scroll[tab], 0, tmax(0.0f, all - ph));
        bar(x + wd - 4 * k, top, ph, all, scroll[tab]);
        float ty = y + h - foot;
        ui.rect(x, ty, wd, foot, PANEL2);
        ty += 17 * k;
        if (hot) {
            ui.write(x + m, ty, hot->name + (hot->from.empty() || hot->from == "core" ? "" : "  -  " + hot->from), SMALL, GOLD, 0, wd - 2 * m);
            ty += 15 * k;
            ui.clip(x, ty - 14 * k, wd, y + h - ty + 14 * k);
            ui.wrap(x + m, ty, wd - 2 * m, hot->about, SMALL, INK, 13.5f * k);
            ui.noClip();
        } else if (tab == TAB_NODES) {
            ui.wrap(x + m, ty, wd - 2 * m, "Click adds a node, or drag it onto the board.", SMALL, SOFT, 14 * k);
            if (ui.button("own", x + m, y + h - 32 * k, wd - 2 * m, 24 * k, "Write your own")) ownNodes();
        } else
            ui.wrap(x + m, ty, wd - 2 * m, tab == TAB_FX ? "Click one to open it. Undo brings back what was there before." : "Click one to open it.", SMALL, SOFT, 14 * k);
    }
    void bar(float x, float y, float h, float all, float s) {
        if (all > h) ui.rect(x, y + h * s / all, 3 * k, tmax(12 * k, h * h / all), EDGE);
    }
    void ownNodes() {
        folder(g_dir + "nodes");
        if (!there(g_dir + "nodes\\NODES.txt")) writeFile(g_dir + "nodes\\NODES.txt", docs);
        if (own.empty()) writeFile(g_dir + "nodes\\mine.glsl", example);
        ShellExecuteW(0, L"open", wide(g_dir + "nodes").c_str(), 0, 0, SW_SHOWNORMAL);
        say("Edit nodes\\mine.glsl. It is read again as soon as you save it");
    }

    // ---- right: the settings
    static void rangeOf(const Port& p, float& lo, float& hi) {
        float d = p.def[0];
        hi = tmax(1.0f, ceilf(fabsf(d) * 2));
        lo = d < 0 ? -hi : 0;
    }
    void knobs(Node& n, float x, float& y, float w_) {
        const std::string id = "k" + std::to_string(n.id) + "_";
        const NodeDef& d = *n.def;
        if (d.special == S_WORD) {
            ui.write(x, y + 14 * k, "The word", BODY, INK);
            y += 20 * k;
            ui.field(id + "text", x, y, w_, 26 * k, n.text, "type here", 24, true);
            y += 34 * k;
        }
        if (d.special == S_IMAGE) {
            if (ui.button(id + "pick", x, y, w_, 26 * k, n.text.empty() ? "Choose a picture" : n.text)) askPicture();
            y += 34 * k;
        }
        for (size_t i = 0; i < d.in.size(); i++) {
            const Port& p = d.in[i];
            const std::string pid = id + "i" + p.id;
            if (n.from[i].node) {
                const Node* a = g.find(n.from[i].node);
                float h = 25 * k;
                ui.dot_(x + 5 * k, y + h * .5f, 4 * k, KINDC[p.kind]);
                float lw = ui.write(x + 15 * k, ui.mid(y, h, BODY), p.label, BODY, INK, 0, w_ * .45f);
                ui.write(x + w_ - 24 * k, ui.mid(y, h, SMALL), a && a->def ? a->def->name : "?", SMALL, SOFT, 2, w_ - lw - 46 * k);
                if (ui.button(pid + "x", x + w_ - 18 * k, y + 4 * k, 18 * k, 17 * k, "x")) n.from[i] = Link();
                y += h;
                continue;
            }
            if (p.kind == K_POS || p.how == IN_PIC || p.disc || Gen::isScene(p) || d.special == S_BACK) continue; // nothing to set as long as nothing is plugged in
            if (p.kind == K_NUM) {
                float lo, hi;
                rangeOf(p, lo, hi);
                ui.slider(pid, x, y, w_, p.label, n.in[i][0], lo, hi, .01f, p.def[0]);
            } else
                ui.color(pid, x, y, w_, p.label, n.in[i].data(), p.def);
        }
        for (size_t i = 0; i < d.kn.size(); i++) {
            const Knob& q = d.kn[i];
            const std::string qid = id + q.id;
            float* v = n.kn[i].data();
            if (q.type == KN_SLIDER) ui.slider(qid, x, y, w_, q.label, v[0], q.lo, q.hi, q.step, q.def[0]);
            if (q.type == KN_COLOR) ui.color(qid, x, y, w_, q.label, v, q.def);
            if (q.type == KN_TOGGLE) {
                bool on = v[0] > .5f;
                if (ui.toggle(qid, x, y, w_, q.label, on)) v[0] = on;
            }
            if (q.type == KN_CHOICE) {
                ui.write(x, y + 15 * k, q.label, BODY, INK);
                y += 21 * k;
                float rowW = 0;
                std::vector<std::string> row;
                int from = 0;
                for (size_t o = 0; o <= q.opts.size(); o++) { // as many beside each other as fit
                    float ow = o < q.opts.size() ? ui.font.width(q.opts[o].c_str(), BODY) + 14 * k : 1e9f;
                    if (rowW + ow > w_ && !row.empty()) {
                        int c = ui.segments(qid, x, y, w_, 23 * k, row, (int)(v[0] + .5f) - from);
                        if (c >= 0) v[0] = (float)(from + c);
                        y += 25 * k;
                        from = (int)o;
                        row.clear();
                        rowW = 0;
                    }
                    if (o < q.opts.size()) row.push_back(q.opts[o]);
                    rowW += ow;
                }
                y += 5 * k;
            }
        }
    }
    void settings(float x, float y, float wd, float h) {
        ui.rect(x, y, wd, h, PANEL);
        ui.clip(x, y, wd, h);
        if (ui.over(x, y, wd, h)) knobY -= ui.in.wheel * 60 * k;
        knobY = clampf(knobY, 0, tmax(0.0f, knobH - h));
        const float m = 12 * k, w_ = wd - 2 * m;
        float at = y + m - knobY;
        const float from = at;
        Node* n = sel.size() == 1 ? g.find(*sel.begin()) : 0;
        if (n) {
            ui.write(x + m, at + 15 * k, n->def ? n->def->name : n->key, HEAD, INK, 0, w_);
            at += 27 * k;
            if (n->def) {
                ui.write(x + m, at + 8 * k, n->def->group + (n->def->from.empty() || n->def->from == "core" ? "" : "  -  from " + n->def->from), SMALL, COPPER, 0, w_);
                at += 24 * k;
                ui.wrap(x + m, at, w_, n->def->about, SMALL, SOFT, 15 * k);
                at += 4 * k;
                knobs(*n, x + m, at, w_);
                at += 12 * k;
                if (!isResult(n->def)) {
                    if (ui.button("peek", x + m, at, w_ * .5f - 3 * k, 26 * k, peek == n->id ? "Show result" : "Look at it", peek == n->id)) peek = peek == n->id ? 0 : n->id;
                    if (ui.button("reset", x + m + w_ * .5f + 3 * k, at, w_ * .5f - 3 * k, 26 * k, "Defaults")) {
                        std::vector<Link> f = n->from;
                        std::string t = n->text;
                        Graph::reset(*n);
                        n->from = f;
                        n->text = t;
                    }
                    at += 34 * k;
                }
            } else {
                at += 14 * k;
                ui.wrap(x + m, at, w_, "This library has no such node. It may come from a file in the nodes folder of another PC.", BODY, RED, 18 * k);
            }
        } else if (sel.size() > 1) {
            ui.write(x + m, at + 15 * k, std::to_string(sel.size()) + " nodes", HEAD, INK);
            at += 36 * k;
            if (ui.button("dup", x + m, at, w_, 26 * k, "Copy them")) {
                copy();
                paste(30, 30);
            }
            at += 32 * k;
            if (ui.button("del", x + m, at, w_, 26 * k, "Remove them")) removeSel();
        } else { // nothing chosen: the settings of all nodes, one below the other
            ui.write(x + m, at + 15 * k, "All settings", HEAD, INK);
            at += 34 * k;
            for (size_t i = 0; i < g.n.size(); i++) {
                Node& q = g.n[i];
                if (!q.def || (q.def->kn.empty() && q.def->special != S_WORD)) continue;
                float hh = 24 * k;
                bool o = ui.over(x, at, wd, hh);
                ui.rect(x + 6 * k, at, wd - 12 * k, hh, o ? RAISED : PANEL2);
                ui.write(x + m, ui.mid(at, hh, BODY), q.def->name, BODY, isResult(q.def) ? COPPER : GOLD, 0, w_);
                if (ui.hit("head" + std::to_string(q.id), x, at, wd, hh)) sel = { q.id };
                at += hh + 4 * k;
                knobs(q, x + m, at, w_);
                at += 10 * k;
            }
        }
        knobH = at - from + 2 * m;
        ui.noClip();
        bar(x + wd - 4 * k, y, h, knobH, knobY);
    }
    void removeSel() {
        for (int i : sel) g.remove(i);
        sel.clear();
        tidy();
    }

    // ---- the middle: the picture
    void picture(float x, float y, float wd, float h) {
        const float bh = 34 * k, m = 6 * k;
        ui.rect(x, y, wd, h, DARK);
        vx = x;
        vy = y;
        vw = floorf(wd);
        vh = floorf(h - bh);
        const Input& i = ui.in;
        if (code) codeView();
        else {
            ui.quad(vx, vy, vx + vw, vy + vh, 0, 0, 1, 1, prog ? 4.0f : 0.0f, prog ? Col{ 1, 1, 1 } : DARK, 1);
            bool o = ui.over(vx, vy, vw, vh);
            if (o && i.pressed) ui.active = "eye";
            if (o && i.rpressed) sunning = true;
            if (!i.rdown) sunning = false;
            if (ui.active == "eye" && i.down && !i.pressed) {
                eye.yaw -= (i.x - lastX) * .006f / k;
                eye.pitch = clampf(eye.pitch + (i.y - lastY) * .006f / k, -1.4f, 1.4f);
            }
            if (sunning && !i.rpressed) {
                sunYaw += (i.x - lastX) * .008f / k;
                sunHigh = clampf(sunHigh - (i.y - lastY) * .006f / k, -1, 1);
            }
            if (o && i.wheel) eye.zoom = clampf(eye.zoom * powf(.9f, i.wheel), .25f, 5);
        }
        if (!g.anyResult() && !peek) ui.write(vx + vw * .5f, vy + vh * .5f, "Add a result: Screen, Surface, Sky or Particles", HEAD, INK, 1, vw - 20 * k);
        float ty = vy + 12 * k;
        if (peek && g.find(peek) && g.find(peek)->def) {
            std::string t = "Only this node: " + g.find(peek)->def->name;
            float tw = ui.font.width(t.c_str(), BODY) + 40 * k;
            ui.plate(vx + m, vy + m, tw, 25 * k, GOLD);
            ui.write(vx + m + 8 * k, ui.mid(vy + m, 25 * k, BODY), t, BODY, DARK);
            if (ui.button("unpeek", vx + m + tw - 24 * k, vy + m + 3 * k, 20 * k, 19 * k, "x")) peek = 0;
            ty += 32 * k;
        }
        if (!error.empty()) {
            float ey = 0;
            ui.wrap(0, ey, vw - 40 * k, error, SMALL, RED, 15 * k, false);
            ui.plate(vx + m, ty, vw - 2 * m, ey + 14 * k, DARK, 4, .9f);
            ty += 18 * k;
            ui.wrap(vx + 16 * k, ty, vw - 40 * k, error, SMALL, RED, 15 * k);
        }
        // below it
        const float by_ = y + h - bh + 4 * k, b = 26 * k;
        float cx = x + m;
        if (ui.button("play", cx, by_, 56 * k, b, play ? "Pause" : "Play", !play)) play = !play;
        cx += 60 * k;
        if (ui.button("again", cx, by_, 62 * k, b, "Restart")) fx = 0, again = true;
        cx += 72 * k;
        std::vector<std::string> v = { "Auto" };
        for (const char* s : STAGE_NAME) v.push_back(s);
        const float right = 118 * k;
        int s = ui.segments("stage", cx, by_, tmin(420 * k, x + wd - right - cx - 8 * k), b, v, stage + 1);
        if (s >= 0) {
            if (s - 1 == ST_PHOTO && photoName.empty()) askPicture();
            stage = s - 1;
        }
        s = ui.segments("code", x + wd - right, by_, right - m, b, { "Picture", "GLSL" }, code);
        if (s >= 0) code = s != 0;
    }
    bool sunning = false;
    u64 codeOf = 0;
    std::vector<std::string> lines;
    void codeView() {
        ui.rect(vx, vy, vw, vh, DARK);
        if (!prog || prog->sh.pass.empty()) return;
        const std::vector<Pass>& p = prog->sh.pass;
        const int n = (int)p.size() * 2;
        codePass = ((codePass % n) + n) % n;
        const Pass& q = p[codePass / 2];
        const std::string& src = codePass & 1 ? q.vert : q.frag;
        u64 h = hashOf(src) + codePass;
        if (h != codeOf) {
            lines = split(forExport(src), '\n');
            codeOf = h;
            codeY = 0;
        }
        float hd = 32 * k, lh = 15 * k;
        if (ui.button("cp", vx + 6 * k, vy + 4 * k, 26 * k, 24 * k, "<")) codePass--;
        if (ui.button("cn", vx + 35 * k, vy + 4 * k, 26 * k, 24 * k, ">")) codePass++;
        ui.write(vx + 72 * k, ui.mid(vy + 4 * k, 24 * k, BODY), q.name + (codePass & 1 ? ".vert" : ".frag") + "   " + std::to_string(lines.size()) + " lines, " + std::to_string((codePass & 1 ? q.cv : q.cf).size() * 4) + " bytes of SPIR-V", BODY, SOFT, 0, vw - 90 * k);
        ui.clip(vx, vy + hd, vw, vh - hd);
        if (ui.over(vx, vy + hd, vw, vh - hd)) codeY -= ui.in.wheel * 5;
        int rows = (int)((vh - hd) / lh);
        codeY = clampf(codeY, 0, tmax(0.0f, (float)lines.size() - rows + 1));
        for (int i = 0; i <= rows && i + (int)codeY < (int)lines.size(); i++) {
            const std::string& l = lines[i + (int)codeY];
            size_t in = l.find_first_not_of(' ');
            if (in == std::string::npos) continue;
            float y = vy + hd + (i + 1) * lh;
            ui.write(vx + 38 * k, y, std::to_string(i + (int)codeY + 1), SMALL, EDGE, 2);
            ui.write(vx + 48 * k + in * 6 * k, y, l.substr(in), SMALL, l[in] == '/' || l[in] == '#' ? COPPER : INK, 0, vw - 60 * k - in * 6 * k);
        }
        ui.noClip();
        bar(vx + vw - 4 * k, vy + hd, vh - hd, lines.size() * lh, codeY * lh);
    }

    // ---- export
    void exportWindow() {
        const float wd = 540 * k, h = 330 * k, x = floorf((W - wd) * .5f), y = floorf((H - h) * .5f), m = 18 * k;
        ui.rect(0, 0, (float)W, (float)H, DARK, .55f);
        ui.outlined(x, y, wd, h, PANEL, COPPER, 8);
        ui.write(x + m, y + 33 * k, "Export \"" + g.name + "\"", HEAD, INK, 0, wd - 80 * k);
        if (ui.button("xclose", x + wd - 40 * k, y + 14 * k, 26 * k, 24 * k, "x") || ui.in.key(VK_ESCAPE)) xport = false;
        float at = y + 52 * k;
        int s = ui.segments("xk", x + m, at, wd - 2 * m, 28 * k, { "Vulkan effect", "Picture", "Frames", "Sprite sheet", "Texture maps" }, xk);
        if (s >= 0) xk = s;
        at += 50 * k;
        static const char* const T[] = {
            "The shaders as GLSL and as SPIR-V, a C++ header with all settings in it, and ggfx.h, one file that runs the effect in any Vulkan 1.3 program. No other libraries.",
            "One PNG of what the picture shows right now. With no stage behind it the background is transparent.",
            "A folder of PNGs, 30 a second, that repeat without a jump.",
            "One PNG with all frames in rows, ready for a game. It repeats without a jump.",
            "Square PNGs that repeat on all sides: color, and height, normal, roughness, metal and glow if they are plugged in.",
        };
        ui.wrap(x + m, at, wd - 2 * m, T[xk], BODY, SOFT, 19 * k);
        at = y + 176 * k;
        if (xk != XP_VULKAN) {
            std::vector<std::string> v;
            for (int q = 0; q < 4; q++) v.push_back(std::to_string(edge(q)));
            ui.write(x + m, at + 17 * k, xk == XP_SHEET ? "Size of a frame" : xk == XP_MAPS ? "Size" : "Height", BODY, INK);
            s = ui.segments("xs", x + 160 * k, at, wd - 160 * k - m, 26 * k, v, xsize);
            if (s >= 0) xsize = s;
            at += 34 * k;
        }
        if (xk == XP_SHEET) {
            ui.write(x + m, at + 17 * k, "Frames", BODY, INK);
            s = ui.segments("xc", x + 160 * k, at, wd - 160 * k - m, 26 * k, { "4 x 4", "6 x 6", "8 x 8" }, xcols);
            if (s >= 0) xcols = s;
            at += 32 * k;
        }
        if (xk == XP_FRAMES || xk == XP_SHEET) ui.slider("xsec", x + m, at, wd - 2 * m, "Seconds until it repeats", xsec, .5f, 8, .1f, 2);
        const float by_ = y + h - 46 * k;
        if (ui.button("xgo", x + m, by_, 150 * k, 30 * k, "Export", false, true)) xasked = xk;
        if (!xdir.empty() && ui.button("xopen", x + m + 158 * k, by_, 130 * k, 30 * k, "Open folder")) ShellExecuteW(0, L"open", wide(xdir).c_str(), 0, 0, SW_SHOWNORMAL);
        if (now - sayT < 8) ui.write(x + m, by_ - 14 * k, say_, SMALL, GOLD, 0, wd - 2 * m);
        if (ui.in.pressed && !ui.over(x, y, wd, h)) xport = false;
    }
    int edge(int i) const {
        static const int P[4] = { 512, 1080, 1440, 2160 }, S[4] = { 64, 128, 256, 512 }, M[4] = { 256, 512, 1024, 2048 };
        return xk == XP_SHEET ? S[i] : xk == XP_MAPS ? M[i] : P[i];
    }
    bool doExport(int kind) { // draws with the graphics card, so only between two frames
        xdir = g_dir + "exports\\";
        if (kind == XP_VULKAN) return exportEffect(g, xdir, say_), sayT = now, true;
        folder(g_dir + "exports");
        const std::string id = identName(g.name);
        if (peek) peek = 0;
        bring(g);
        if (kind == XP_MAPS) {
            int n = exportMaps(r, g, xdir + id, edge(xsize), fx);
            say(n ? "Wrote " + std::to_string(n) + " maps to exports\\" + id + "_*.png" : "Only Surface and Screen effects can become texture maps");
            return n > 0;
        }
        ProgramP p = programOf(r, g);
        if (p->state != PG_READY || p->sh.pass.empty()) {
            say(p->sh.error.empty() ? "Nothing to export: plug something into a result first" : p->sh.error);
            r.bury(p);
            return false;
        }
        Shot s = shotOf(g, p, fx, kind == XP_SHEET && stage < 0 ? 0 : stage, &eye);
        if (s.stage == ST_STUDIO && stage < 0) s.stage = ST_NONE; // the gray room is only there to look at
        if (s.stage == ST_PHOTO) bring(photoName);
        const bool opaque = s.stage != ST_NONE || p->sh.find(PS_SKY) >= 0;
        int h = edge(xsize), wd = kind == XP_SHEET ? h : (int)(h * tmax(.2f, vw / tmax(1.0f, vh)) + .5f);
        bool ok = false;
        if (kind == XP_PNG) {
            Pixels px;
            {
                Film f(r, s, wd, h);
                f.take(fx, remembers(p->sh) ? 180 : 0, 1 / 60.0f, px);
            }
            ok = savePng(xdir + id + ".png", wd, h, bytes(px, opaque).data(), !opaque);
            say(ok ? "Wrote exports\\" + id + ".png" : "Could not write the picture");
        } else {
            static const int C[3] = { 4, 6, 8 };
            const int cols = C[xcols];
            int n = kind == XP_SHEET ? cols * cols : tmax(2, (int)(xsec * 30 + .5f));
            if (kind == XP_FRAMES) { // keep all of them in memory at once: not too large
                n = tmin(n, 240);
                while ((double)wd * h * 16 * n * 1.35 > 3e9 && h > 256) h = h * 3 / 4, wd = wd * 3 / 4;
            }
            std::vector<Pixels> fr;
            {
                Film f(r, s, wd, h);
                loopFrames(f, fx, xsec, n, fr);
            }
            if (kind == XP_SHEET) {
                Pixels px;
                int SW, SH;
                sheet(fr, wd, h, cols, px, SW, SH);
                std::string name = id + "_" + std::to_string(cols) + "x" + std::to_string(cols) + ".png";
                ok = savePng(xdir + name, SW, SH, bytes(px, opaque).data(), !opaque);
                say(ok ? "Wrote exports\\" + name : "Could not write the picture");
            } else {
                xdir += id + "_frames\\";
                folder(xdir);
                ok = true;
                for (int i = 0; i < n; i++) {
                    char b[32];
                    snprintf(b, sizeof b, "%04d.png", i);
                    ok = ok && savePng(xdir + b, wd, h, bytes(fr[i], opaque).data(), !opaque);
                }
                say(ok ? "Wrote " + std::to_string(n) + " pictures to exports\\" + id + "_frames" : "Could not write the pictures");
            }
        }
        r.bury(p);
        return ok;
    }

    // ---- everything
    void keys(const Input& i) {
        if (!ui.editing.empty() || menu || xport) return;
        if (i.ctrl) {
            if (i.key('Z')) i.shift ? back(redo, undo) : back(undo, redo);
            if (i.key('Y')) back(redo, undo);
            if (i.key('S')) save();
            if (i.key('E')) xport = true;
            if (i.key('A'))
                for (const Node& n : g.n) sel.insert(n.id);
            if (i.key('C') || i.key('X')) copy();
            if (i.key('X')) removeSel();
            if (i.key('V')) paste(40, 40);
            if (i.key('D')) {
                std::string was = clipText;
                copy();
                paste(30, 30);
                clipText = was;
            }
            return;
        }
        if (i.key(VK_DELETE) || i.key(VK_BACK)) removeSel();
        if (i.key(VK_SPACE)) play = !play;
        if (i.key('F')) frame();
        if (i.key(VK_ESCAPE)) peek = 0, sel.clear();
    }
    void step(const Input& i, float dt_) { // one frame of the interface
        dt = dt_;
        now += dt;
        fno++;
        if (play) fx += dt;
        if (now - watchT > 1) {
            watchT = now;
            if (stamp() != watch) reload();
        }
        {
            std::lock_guard<std::mutex> l(pickLock);
            if (!picked.empty()) {
                picking = false;
                std::string n = picked == "*" ? "" : import(picked);
                picked.clear();
                Node* q = sel.size() == 1 ? g.find(*sel.begin()) : 0;
                if (!n.empty() && q && q->def && q->def->special == S_IMAGE) q->text = n;
                else if (!n.empty()) photoName = n, stage = ST_PHOTO;
            }
        }
        keys(i);
        ui.begin(i);
        const float top = 40 * k, lw = 262 * k, rw = 276 * k;
        ui.blocked = menu || xport;
        const bool wasMenu = menu, wasX = xport;
        ax = lw;
        aw = W - lw - rw;
        ah = floorf((H - top) * split_);
        ay = H - ah;
        if (stageWas == -2 && !g.n.empty()) frame();
        board();
        picture(lw, top, aw, H - top - ah - 5 * k);
        const float sy_ = ay - 5 * k; // the bar between picture and board
        bool o = ui.over(lw, sy_ - 2 * k, aw, 9 * k);
        if (o && i.pressed) ui.active = "split";
        if (ui.active == "split" && i.down) split_ = clampf((H - i.y) / (H - top), .2f, .75f);
        ui.rect(lw, sy_, aw, 5 * k, o || ui.active == "split" ? COPPER : EDGE);
        catalog(0, top, lw, H - top);
        settings(W - rw, top, rw, H - top);
        ui.rect(lw - k, top, k, H - top, EDGE);
        ui.rect(W - rw, top, k, H - top, EDGE);
        head(top);
        if (!dragging.empty()) {
            const NodeDef* d = g_lib.find(dragging);
            float wd = 130 * k;
            ui.outlined(i.x - wd * .5f, i.y - 12 * k, wd, 24 * k, RAISED, GOLD);
            if (d) ui.write(i.x, ui.mid(i.y - 12 * k, 24 * k, BODY), d->name, BODY, INK, 1, wd - 10 * k);
            if (!i.down) dragging.clear();
        }
        ui.blocked = false;
        if (wasMenu && menu) addMenu();
        if (wasX && xport) exportWindow();
        lastX = i.x;
        lastY = i.y;
        if (ui.editing.empty() && !i.down) note();
        tidy();
        build();
        int st = stage >= 0 ? stage : prog ? stageFor(shown(), prog->sh.scene) : -1;
        bool sky = prog && prog->sh.find(PS_SKY) >= 0;
        if (!next && prog && (st != stageWas || sky != skyWas)) {
            eye = eyeFor(st, sky);
            stageWas = st;
            skyWas = sky;
        }
    }
    void head(float h) {
        ui.rect(0, 0, (float)W, h, PANEL2);
        ui.rect(0, h - k, (float)W, k, COPPER);
        const float m = 8 * k, b = h - 13 * k, y = 6 * k;
        ui.write(m + 2 * k, ui.mid(-2 * k, h, HEAD), "ggshaders", HEAD, COPPER);
        float x = 262 * k + m;
        ui.field("name", x, y, 190 * k, b, g.name, "Name", 40);
        x += 198 * k;
        if (ui.button("new", x, y, 48 * k, b, "New")) open(blank());
        x += 52 * k;
        if (ui.button("save", x, y, 52 * k, b, "Save")) save();
        x += 64 * k;
        if (ui.button("undo", x, y, 54 * k, b, "Undo")) back(undo, redo);
        x += 58 * k;
        if (ui.button("redo", x, y, 54 * k, b, "Redo")) back(redo, undo);
        x += 66 * k;
        if (ui.button("export", x, y, 84 * k, b, "Export", false, true)) xport = true;
        x += 96 * k;
        std::string t;
        Col c = SOFT;
        if (now - sayT < 6) t = say_, c = GOLD;
        else if (next) t = "building";
        else if (prog) {
            char s[120];
            snprintf(s, sizeof s, "%d %s, built in %.0f ms, %.0f fps", (int)prog->sh.pass.size(), prog->sh.pass.size() == 1 ? "shader pass" : "shader passes", prog->ms, fps);
            t = s;
        }
        ui.write(W - m, ui.mid(0, h, BODY), t, BODY, c, 2, W - x - m);
    }
};
static App A;
