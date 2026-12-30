// main.cpp - ggscapes: a catalog of landscapes, skies and world objects, and the generators that grow them.
#include "scene.h"
#include "air.h"
#include "deep.h"
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast
#pragma optimize("gs", on)
#endif
#include "cubemap.h"
#include "links.h"
#include "tracks.h"
#include "ui.h"
#include "json.h"
#include "wire.h"
#include <future>
#include <shellapi.h>
#include <windowsx.h>
#ifdef HAVE_ORIG
#include <queue>
namespace orig {
#include "../obj/orig/land.h"
#include "../obj/orig/dress.h"
}
#endif

#ifdef _MSC_VER
#pragma optimize("st", off) // buttons and menus from here on: small rather than fast
#pragma optimize("gs", on)
#endif
static std::string g_dir; // where the exe is, with a backslash
static FILE* g_log;
static bool g_test;
void logf_(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    if (g_log) {
        fprintf(g_log, "%s\n", b);
        fflush(g_log);
    }
}
void fatal(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    LOG("FATAL: %s", b);
    if (!g_test) MessageBoxA(0, b, "ggscapes", MB_ICONERROR);
    ExitProcess(1);
}
static double now_() {
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / f.QuadPart;
}
static std::string utf8(const wchar_t* w) {
    char b[2048];
    WideCharToMultiByte(CP_UTF8, 0, w, -1, b, sizeof b, 0, 0);
    return b;
}
static std::wstring wide(const std::string& s) {
    wchar_t w[2048];
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w, 2048);
    return w;
}
static void folder(const char* name) { CreateDirectoryW(wide(g_dir + name).c_str(), 0); }
static bool exists(const std::string& p) { return GetFileAttributesW(wide(p).c_str()) != INVALID_FILE_ATTRIBUTES; }
static std::vector<std::string> list(const std::string& pattern) {
    std::vector<std::string> o;
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW(wide(pattern).c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return o;
    do o.push_back(utf8(d.cFileName));
    while (FindNextFileW(h, &d));
    FindClose(h);
    std::sort(o.begin(), o.end());
    return o;
}
static std::string stem(const std::string& f) { return f.substr(0, f.rfind('.')); }
static std::string freeName(const std::string& dir, const std::string& base, const std::string& ext) {
    std::string n = base;
    for (int i = 2; exists(g_dir + dir + "\\" + n + ext); i++) n = base + " " + std::to_string(i);
    return n;
}

// The hands of an AI: while they are on, the program feels these instead of the mouse and the keyboard. See ai.h
struct Hands {
    bool on = false, mid = false;
    bool held[256] = {};
    Input in = {};
    float dx = 0, dy = 0;
};
static Hands g_hands;
static bool g_focus = true;
static bool keyDown(int c) { return g_hands.on ? g_hands.held[c & 255] : !g_test && g_focus && (GetAsyncKeyState(c) & 0x8000) != 0; }
static const int AI_WHO = 5; // where a model can come from
struct AiCfg {
    bool serve = false, sees = true;
    int pace = 1, who = 0;
    std::string url[AI_WHO], model[AI_WHO], key[AI_WHO];
};

static std::string cleanName(const std::string& n);
static AssetP loadAssetFile(const std::string& path);
static std::string whatName(const std::string& w);

enum { T_LOOK, T_PICK, T_PLACE, T_RAISE, T_LOWER, T_SMOOTH, T_FLATTEN, T_PAINT, T_CLEAR, T_RESTORE, T_ROAD, T_COUNT };
struct Snap { // one step to go back to
    Scene s;
    std::shared_ptr<TileData> baked;
};
struct Sel { // a thing that was picked: where it stands, and which of the placed ones it is
    bool on = false;
    int tx = 0, tz = 0, put = -1;
    float x = 0, z = 0, r = 1;
};
struct PopCol {
    std::string name;
    std::vector<std::pair<std::string, int>> items;
    int fam = -1;          // a family of nodes, for its color
    std::vector<int> fams; // or one for each: what a search found
};
struct Pop {
    bool on = false, fresh = false;
    float x = 0, y = 0, wide = 128, mx = 0, my = 0;
    std::vector<PopCol> cols;
    std::function<void(int)> pick;
    std::function<std::string(int)> tell; // what one of them is, to read before taking it
    std::string find;                     // what was typed to find one
    int at = -1, atCol = 0;               // the one the arrows are on
};
struct Lift { // nodes that were copied, with the wires between them
    std::vector<Node> n;
    std::vector<int> from, kinds; // where they were on their board, and what else was there
    std::vector<AssetP> own;
};
enum { TAB_LANDS, TAB_SKIES, TAB_OBJECTS, TAB_STYLES, TAB_SAVED, TAB_N };
enum { LOOK_SMOOTH, LOOK_CRISP, LOOK_PIXELS };
struct Keep { // a file in saved\.
    std::string file, name;
};

struct App {
    Renderer r;
    Ui ui;
    Workers w;
    Scene s;
    Cam cam;
    FrameDesc f;
    int W, H, tab, look, version, vpX, vpY, vpW, vpH, hdrShown;
    float k, scroll[TAB_N],scrollR, contentL, contentR, time, fps;
    bool panels, edges, reframe, grid;
    std::vector<std::unique_ptr<Live>> live;
    std::shared_ptr<TileData> baked; // the exact geometry a saved piece came with
    std::vector<std::pair<int, int>> asked;
    unsigned long long tick;
    std::string note, sure, savedName;
    float noteT;
    std::vector<Keep> saved;
    std::map<std::string, int> cell; // thumbnail -> place on the sheet
    std::map<std::string, bool> drawn;
    std::thread out;
    std::atomic<int> outState; // 1 busy, 2 done
    std::string outNote;
    std::vector<Vtx> plinthV;
    std::string plinthKey, fileName;
    bool autoSky = true; // the sky still follows the land
    bool inSpace = false; // the Earth is on show, and brought its own sky
    SkyR skyBefore = {};  // the one from before that
    int cubeSide = -1, cubeSize = 2, cubeAs = CUBE_SIDES; // the side being drawn right now; 256 << cubeSize points wide; what kind of file
    bool cubeLand = true, cubeFlipped = false;

    bool aiOpen = false;  // the page that shows what an AI is doing: ai.h
    bool oneStep = false; // what goes on now is one step to undo, however many frames it takes
    AiCfg aic;

    // ---- editing: all of this is in editor.h
    int tool = T_LOOK, histAt = 0, axis = -1, placeN = 0;
    std::vector<Snap> hist;
    std::shared_ptr<Edits> we; // what is being changed right now
    std::map<std::pair<int, int>, std::shared_ptr<TileEdit>> wt;
    bool holding = false, hover = false, placeSpin = true, placeDrag = true, snap = false;
    vec3 hoverP = {}, dragOff = {}, lastPut = {};
    float pressX = 0, pressY = 0, flatY = 0, brushR = 20, brushPow = .4f, brushSoft = .7f, placeUp = 0, placeTurn = 0, placeSize = 1, placeVary = .2f, placeGap = 6;
    float paintC[3] = { .72f, .30f, .22f }, placeC[3] = { 1, 1, 1 };
    std::string item = "mesh:tree_green", assetFile;
    AssetP tuned;
    std::vector<AssetP> mine;
    std::vector<std::string> mineFile;
    Sel sel;
    Cam landCam = {};
    int piece = -1, gizmo = 0;
    Piece grabbed = {};
    bool nodes = false, fitNext = true, sketched = false, sketching = false;
    bool boardHot = false, boardMoved = false, shine = false; // the mouse is over the board; it went somewhere since it was pressed; the chosen node is shown on the land
    float boardPart = .52f, boardPX = 0, boardPY = 0, downX = 0, downY = 0, litLo = 0, litHi = 1;
    int lit = -1, groupOf = -1, wireTo = -1, wireSlot = 0; // lit: the node the land is colored by right now
    size_t groupN = 0;
    std::vector<int> group; // all that are chosen, node among them
    GraphP litOf;
    long long restKey = -1; // what the mouse rests on, and since when
    double restSince = 0;
    int node = -1, wireFrom = -1, sketchMode = 0, sketchX = 0, sketchZ = 0;
    u32 sketchSeed = 0;
    std::vector<float> sketchSky;
    float boardX = 0, boardY = 0, boardZ = 1, boardW = 800, boardH = 300, dragX = 0, dragY = 0;
    GraphP sketchOf;
    std::vector<vec3> ranges;
    int wires = tracks::CURVED;      // how they run on the board
    bool waysRough = false;          // a node was dragged past them since
    std::vector<tracks::Path> ways, square; // by node and place it goes into, unless they are curved. square: before their corners were cut
    std::vector<float> waysFor;      // what they were worked out for
    void setWires(int i);
    void loadWires();
    void saveCfg();
    Looks lk, lkWas;        // the knobs under "picture": looks.h. Off in the self-test unless it asks
    bool curveList = false; // the list of curves is open
    float pictureY = 0;     // how far down they begin
    void wiresMenu(float mx, float my);
    void layWires(const Graph& g);
    Lift clip;
    Pop pop;
    static const int SKETCH_Y = 14960, ACROSS = 18, CARDS = 88 * ACROSS; // 88 rows of 18 pictures, then the nodes' own
    void commit();
    void step(int d);
    bool canEdit() const;
    Live* tileAt(float x, float z, float& lx, float& lz, int& tx, int& tz);
    bool groundAt(float x, float z, float& y, bool smooth_ = false); // smooth_: the ground itself, even while it is shown in blocks
    vec3 ray(float mx, float my) const;
    bool onScreen(vec3 p, float& x, float& y) const;
    bool pickGround(float mx, float my, vec3& hit);
    TileEdit& touch(int tx, int tz);
    void touched();
    void endTouch();
    void brush(vec3 c, float dt);
    AssetP itemAsset();
    void placeOne(vec3 p);
    const Placed* chosen() const;
    bool pickThing(float mx, float my, vec3* where);
    void makeMovable();
    void removeChosen();
    void moveChosen(vec3 p);
    bool useTool(const Input& in, bool inside, float dt);
    bool shapeTool(const Input& in, bool inside);
    Xf pieceFrame() const;
    float gizmoSize() const;
    template <class F> void editAsset(F f);
    template <class F> void editGraph(F f, bool grows = true);
    void marks();
    void openPop(float x, float y, std::vector<PopCol> cols, std::function<void(int)> f1);
    void drawPop();
    void choosePiece(float x, float y, std::function<void(std::string)> f1, bool meshesOnly = false);
    void sketches();
    void fitBoard(bool chosen = false);
    void addNodeMenu(float mx, float my, float gx, float gy, int from, int to = -1, int slot = 0);
    void nodeMenu(float mx, float my);
    void wireMenu(float mx, float my, int to, int slot);
    void regroup();
    bool inGroup(int i) const;
    void choose(int i, bool more);
    void chooseAll();
    void chooseAlong(bool up);
    void switchGroup();
    void rename();
    Lift lift();
    void putDown(const Lift& c, float dx, float dy);
    bool join(int from, int to, int slot);
    int shineNode(int i) const;
    GraphP shineGraph() const;
    void shineTick();
    void tipBox(float x, float top, float bottom, const std::string& head, const std::string& text);
    void linkMenu(float mx, float my);
    void mutate();
    void board(float x, float y, float w1, float h1);
    void nodeRows(int i, float x, float& y, float w1);
    void nodeWords(int i, Node& q, float x, float& y, float w1);
    bool dotMap(int i, Node& q, float x, float& y, float w1);
    AssetP thingOf(int i);
    void asNodes();
    void nodePanel(float x, float& y, float w1);
    void copyNodes();
    void deleteNode();
    void toolRows(float x, float& y, float w1);
    void worldRows(float x, float& y, float w1);
    void skyRows(float x, float& y, float w1);
    // more suns and planets
    static const int ORB_OWN = 100; // the sky's own sun
    int orb = -1, orbHeld = -1;     // the one whose knobs are open, and the one being dragged
    float orbAz = 0, orbEl = 0;
    void addOrb(const Orb& q);
    void removeOrb(int i);
    void swapOrbs(int i, int j);
    void lookAtOrb(int i);
    int orbAt(vec3 d) const;
    bool orbTool(const Input& in, bool inside);
    void orbMarks();
    void orbRows(float x, float& y, float w1);
    void openAsset(AssetP a, const std::string& file);
    void newAsset();
    void openGrown(const std::string& name);
    bool growRows(float x, float& y, float w1, Piece& q);
    void copyChosen();
    std::vector<int> drafts; // grown models that came up since the button went down
    bool placeAlike = false;
    // paths and roads: roadtool.h
    int road = -1, roadDot = -1; // the chosen one, and which of its dots
    bool drawing = false, roadFinds = true, roadMoved = false;
    grow::Made roadStyleQ = grow::madeOf(*grow::preset("country road"));
    std::vector<RoadP> roadDirty; // changed, and the tiles do not know yet
    std::vector<u64> roadKeys;
    double roadLast = 0, roadWait = .2;
    vec3 fromRoad(const Road& r, vec3 d) const;
    vec3 toRoad(const Road& r, vec3 p) const;
    const Road* theRoad() const;
    void roadStale(const Road& r);
    void setRoad(int i, RoadP r);
    template <class F> void editRoad(F f1);
    void settleRoads();
    static bool isLane(const TileData& d, const void* from);
    bool snapToRoad(vec3& p, int except);
    int roadUnder(vec3 p);
    std::vector<vec3> wayTo(vec3 a, vec3 b);
    void refind(int k);
    void endRoad();
    void newRoad();
    void dropRoad();
    void addDot(vec3 p);
    bool roadTool(const Input& in, bool inside);
    void roadMarks();
    void roadDots();
    void chooseRoad(float x, float y, std::function<void(std::string)> f1);
    void useStyle(const grow::Made& q);
    void roadRows(float x, float& y, float w1);
    bool knobRows(float x, float& y, float w1, grow::Made& g, bool land);
    void setTool(int t);
    void saveAsset();
    void shapeRows(float x, float& y, float w1);
    void copyPiece();
    void deletePiece();
    void backToLand();
    bool overlay();
    void keys(const Input& in);
    // the Earth, 1 to 1,000: flight.h
    planet::Trip trip;
    bool names = true;      // of cities, over the view
    std::string placeWord;  // what is typed to find one
    planet::Ball ball();    // the one that is on show
    ViewDesc look_() const; // where the eye looks, with down where it is
    void fly(const planet::Ball& b, const Input& in, bool lmb, bool rmb, bool mmb, float dx, float dy, float dt, bool typing);
    void standOn(const planet::Ball& b, planet::D3 dir, float over, float yaw, float pitch);
    void goTo(int i, bool now);
    void goUp(bool now);
    void sunOver(const planet::Ball& b, float lat, float lon);
    void earthRows(float x, float& y, float w1);
    void placeNames();

    void start() {
        W = 1600;
        H = 900;
        tab = TAB_LANDS;
        look = LOOK_SMOOTH;
        version = 1;
        hdrShown = -1;
        k = 1;
        scrollR = contentL = contentR = time = fps = noteT = 0;
        memset(scroll, 0, sizeof scroll);
        panels = grid = true;
        edges = false;
        reframe = true;
        tick = 1;
        outState = 0;
        s = firstScene();
        cam = landCam = camFor(s, 0);
        memset((void*)&ui.in, 0, offsetof(Input, chars));
        ui.captured = false;
    }
    void say(const std::string& t) {
        note = t;
        noteT = 7;
    }
    void scan() {
        saved.clear();
        for (const std::string& f1 : list(g_dir + "saved\\*.scape")) {
            Keep q = { f1, stem(f1) };
            saved.push_back(q);
        }
        mine.clear();
        mineFile.clear();
        for (const std::string& f1 : list(g_dir + "assets\\*.asset"))
            if (AssetP a = loadAssetFile(g_dir + "assets\\" + f1)) {
                if (a->name != stem(f1)) { // the file was renamed
                    auto b = std::make_shared<Asset>(*a);
                    b->name = stem(f1);
                    a = b;
                }
                mine.push_back(a);
                mineFile.push_back(f1);
            }
        for (const std::string& f1 : list(g_dir + "hdri\\*.hdr")) {
            bool have = false;
            for (const Picture& p : g_pics) have = have || p.file == f1;
            if (have) continue;
            Picture p;
            p.file = f1;
            p.name = stem(f1);
            g_pics.push_back(p);
        }
    }
    bool loadPic(int i) {
        Picture& p = g_pics[i];
        if (p.ready) return true;
        if (p.bad || i < NUBX) return false;
        if (!loadHdr(g_dir + "hdri\\" + p.file, p.w, p.h, p.rgb)) {
            p.bad = true;
            say(p.file + " could not be read. It has to be a Radiance .hdr");
            return false;
        }
        while (p.w > 4096 || p.h > 2048) halve(p.w, p.h, p.rgb);
        readSky(p.w, p.h, p.rgb, p.pal, p.yaw, p.pitch);
        p.ready = true;
        return true;
    }
    void showPic(int id) { // make sure the picture this sky needs is the one on the graphics card
        if (id < SKY_PIC || id == hdrShown || id - SKY_PIC >= (int)g_pics.size() || !loadPic(id - SKY_PIC)) return;
        const Picture& p = g_pics[id - SKY_PIC];
        if (isUbx(id)) r.setHdr(p.chain);
        else r.setHdr(p.w, p.h, p.rgb.data());
        hdrShown = id;
    }
    // ---- UniverseBox: a small one at once while a knob moves, the big one on the side as soon as it rests
    static const int UBX_SMALL = 768, UBX_BIG = 4096;
    struct UbxJob {
        std::atomic<bool> stop{ false };
        int id = 0, w = 0;
        float u[UX_N] = {};
        std::future<std::shared_ptr<Picture>> f;
        ~UbxJob() { stop = true; }
    } ubx;
    static int ubxThreads() { return tmax(1, tmin(10, (int)std::thread::hardware_concurrency() / 2)); }
    bool ubxDone() const {
        if (!isUbx(s.sky.id)) return true;
        const Picture& p = g_pics[s.sky.id - SKY_PIC];
        return p.ready && p.w == UBX_BIG && !memcmp(p.u, s.sky.u, sizeof p.u);
    }
    void ubxTick() {
        if (ubx.f.valid() && ubx.f.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            std::shared_ptr<Picture> q = ubx.f.get();
            Picture& p = g_pics[ubx.id - SKY_PIC];
            if (q && ubx.id == s.sky.id && (ubx.w == UBX_SMALL || !memcmp(ubx.u, s.sky.u, sizeof ubx.u))) {
                q->file = p.file;
                q->name = p.name;
                p = std::move(*q);
                hdrShown = -1;
            }
        }
        for (int i = 0; i < NUBX; i++) // they are big: only the one on show stays
            if (g_pics[i].ready && s.sky.id != SKY_PIC + i) {
                g_pics[i].ready = false;
                g_pics[i].chain = HdrChain();
                if (hdrShown == SKY_PIC + i) hdrShown = -1;
            }
        if (!isUbx(s.sky.id) || ubxDone()) {
            if (ubx.f.valid()) ubx.stop = true;
            return;
        }
        Picture& p = g_pics[s.sky.id - SKY_PIC];
        const bool mine_ = p.ready && !memcmp(p.u, s.sky.u, sizeof p.u);
        if (!p.ready) { // nothing to show at all
            std::atomic<bool> go{ false };
            ubxPicture(s.sky.u, UBX_SMALL / 2, ubxThreads(), go, p);
            hdrShown = -1;
        }
        if (ubx.f.valid()) {
            if (ubx.id != s.sky.id || (ubx.w == UBX_BIG && memcmp(ubx.u, s.sky.u, sizeof ubx.u))) ubx.stop = true;
            return;
        }
        ubx.stop = false;
        ubx.id = s.sky.id;
        ubx.w = mine_ ? UBX_BIG : UBX_SMALL;
        memcpy(ubx.u, s.sky.u, sizeof ubx.u);
        UbxJob* j = &ubx;
        ubx.f = std::async(std::launch::async, [j] {
            auto q = std::make_shared<Picture>();
            return ubxPicture(j->u, j->w, ubxThreads(), j->stop, *q) ? q : std::shared_ptr<Picture>();
        });
    }
    void ubxFinish() { // for whatever goes into a file
        while (!ubxDone()) {
            ubxTick();
            if (ubx.f.valid()) ubx.f.wait();
        }
    }

    // ---- growing
    void changed() { // a knob moved: grow it again, and keep showing the old one until the new one is there
        version++;
        w.drop();
        asked.clear();
        baked.reset();
        s.baked = false;
        grownFor = skyUse(s);
    }
    std::vector<float> grownFor; // what the land saw of the sky
    LookMemo lookMemo;           // and what the nodes made of the sky
    Scene underSky() { // the scene with the weather there is where you stand
        Scene q = s;
        q.sky = skyAt(s, cam.p, [&](int x, int z) -> const TileData* {
            Live* l = s.lay.mode == LAY_ENDLESS ? at(cam.tx + x, cam.tz + z) : at(0, 0);
            return l ? l->d.get() : 0;
        });
        return q;
    }
    void dropAll() {
        for (size_t i = live.size(); i-- > 0;) drop(i);
    }
    void show(const Scene& q) {
        s = q;
        changed();
        sel.on = false;
        road = roadDot = -1;
        drawing = false;
        node = piece = -1;
        fitNext = true;
        airy = false;
        cam = camFor(s, 0);
        reframe = true;
    }
    Live* at(int tx, int tz) {
        Live* b = 0;
        for (auto& l : live)
            if (l->tx == tx && l->tz == tz && (!b || l->version > b->version)) b = l.get();
        return b;
    }
    void reapply() { // lay what was done by hand over the tiles again
        int left = 6;
        double t0 = grow::secs();
        bool mine_ = !roadDirty.empty() && (!ui.in.down || t0 - roadLast > roadWait); // not at every move of the mouse
        if (mine_) {
            for (const RoadP& q : roadDirty) roadStale(*q);
            roadDirty.clear();
        }
        float lk[6];
        layingKey(s, lk);
        if (!s.kind && memcmp(lk, laidKey, sizeof lk) && t0 - roadLast > roadWait) { // a road ends where a set piece ends
            memcpy(laidKey, lk, sizeof lk);
            for (auto& l : live)
                if (!l->raw->lanes.empty() || (s.edits && !s.edits->roads.empty())) l->stale = true, mine_ = true;
        }
        for (size_t i = 0; i < live.size() && left; i++) {
            Live& l = *live[i];
            if (!l.stale) continue;
            std::shared_ptr<TileData> d = withEdits(s, l.raw, l.tx, l.tz);
            int slot = -1;
            if (!d->gpu.empty() && (slot = freeSlot(false)) < 0) return;
            l.d = d;
            l.serial = ++serials;
            ready(l, s);
            if (slot >= 0) {
                if (l.slot >= 0) slotAge[l.slot] = tick;
                l.slot = slot;
                r.setSlot(slot, *l.see);
            }
            l.stale = l.recast = false;
            plinthKey.clear();
            left--;
            if (grow::secs() - t0 > .06) left = 0; // the rest a frame later
        }
        settleRoads();
        if (mine_) {
            roadLast = grow::secs();
            roadWait = clampf((float)(roadLast - t0) * 4, .15f, 1.5f);
        }
    }
    // Other blocks for what is there already, made on the side: until they are done the land stays as it was
    struct Cast {
        std::future<std::shared_ptr<TileData>> f;
        std::shared_ptr<TileData> from;
    };
    Cast casts[3];
    void recasts() {
        const float B = s.lay.block;
        const u32 want_ = styleKey(s);
        auto put = [&](Live& l, const std::shared_ptr<TileData>& have) {
            int slot = -1;
            if (!l.d->gpu.empty() && (slot = freeSlot(false)) < 0) return;
            ready(l, s, have);
            if (slot >= 0) {
                if (l.slot >= 0) slotAge[l.slot] = tick;
                l.slot = slot;
                r.setSlot(slot, *l.see);
            }
            l.recast = false;
            plinthKey.clear();
        };
        for (Cast& c : casts) {
            if (!c.f.valid() || c.f.wait_for(std::chrono::seconds(0)) != std::future_status::ready) continue;
            std::shared_ptr<TileData> t = c.f.get();
            if (t->block == B && t->dressed == want_)
                for (auto& l : live)
                    if (l->recast && !l->stale && l->d == c.from) put(*l, t);
            c.from.reset();
        }
        if ((B <= 0 && !want_) || bigEarth(s)) {
            for (auto& l : live)
                if (l->recast && !l->stale) put(*l, std::shared_ptr<TileData>());
            return;
        }
        for (Cast& c : casts) {
            if (c.f.valid()) continue;
            Live* best = 0;
            int near_ = 1 << 30;
            for (auto& l : live) {
                bool busy = !l->recast || l->stale;
                for (const Cast& o : casts) busy = busy || (o.f.valid() && o.from == l->d);
                const int far_ = abs(l->tx - cam.tx) + abs(l->tz - cam.tz);
                if (!busy && far_ < near_) near_ = far_, best = l.get();
            }
            if (!best) break;
            std::shared_ptr<TileData> d = best->d;
            c.from = d;
            const Scene q = s;
            const int tx = best->tx, tz = best->tz;
            c.f = std::async(std::launch::async, [d, q, tx, tz] {
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
                auto t = shownOf(q, d, tx, tz);
                return t == d ? std::make_shared<TileData>(*d) : t;
            });
        }
    }
    float laidKey[6] = {};
    int serials = 0;
    int freeSlot(bool evict = true) {
        const int n = Renderer::SLOTS - 1; // the last one is for thumbnails
        std::vector<bool> used(n, false);
        for (auto& l : live)
            if (l->slot >= 0) used[l->slot] = true;
        for (int i = 0; i < n; i++)
            if (!used[i] && slotAge[i] + 4 < tick) return i;
        if (!evict) return -1;
        int best = -1;
        for (size_t i = 0; i < live.size(); i++)
            if (live[i]->slot >= 0 && live[i]->used + 4 < tick && (best < 0 || live[i]->used < live[best]->used)) best = (int)i;
        if (best < 0) return -1;
        int q = live[best]->slot;
        live.erase(live.begin() + best);
        return q;
    }
    unsigned long long slotAge[Renderer::SLOTS] = {};
    void drop(size_t i) {
        if (live[i]->slot >= 0) slotAge[live[i]->slot] = tick;
        live.erase(live.begin() + i);
    }
    std::deque<Job> late; // grown, but no place on the card yet
    void accept() {
        Job j;
        while (w.take(j, 0)) late.push_back(std::move(j));
        while (!late.empty()) {
            Job& q = late.front();
            Live* have = at(q.tx, q.tz);
            bool wanted = q.version == version || (s.kind == q.s.kind && s.lay.mode == q.s.lay.mode && s.land.gen == q.s.land.gen && s.obj == q.s.obj);
            if (!wanted || (have && have->version >= q.version)) {
                late.pop_front();
                continue;
            }
            int slot = -1;
            if (!q.out->gpu.empty() && (slot = freeSlot()) < 0) return;
            std::shared_ptr<TileData> d = withEdits(s, q.out, q.tx, q.tz);
            std::unique_ptr<Live> l(new Live);
            l->tx = q.tx;
            l->tz = q.tz;
            l->version = q.version;
            l->slot = slot;
            l->used = tick;
            l->raw = q.out;
            l->d = d;
            l->serial = ++serials;
            ready(*l, s, d == q.out || d == q.out->laid ? q.blocks : std::shared_ptr<TileData>());
            if (slot >= 0) r.setSlot(slot, *l->see);
            for (size_t i = live.size(); i-- > 0;)
                if (live[i]->tx == q.tx && live[i]->tz == q.tz) drop(i);
            live.push_back(std::move(l));
            if (reframe && q.version == version && q.tx == cam.tx && q.tz == cam.tz) {
                if (s.kind || GENS[s.land.gen].graph || isCity(s.land.gen)) frameOn(d.get());
                reframe = false;
            }
            late.pop_front();
        }
    }
    void want(int tx, int tz) {
        Live* l = at(tx, tz);
        if (l && l->version == version) return;
        for (auto& a : asked)
            if (a.first == tx && a.second == tz) return;
        if (asked.size() > 400) asked.erase(asked.begin(), asked.begin() + 200);
        Job j;
        j.kind = 0;
        j.version = version;
        j.tx = tx;
        j.tz = tz;
        j.slot = -1;
        j.s = s;
        if (lit >= 0) j.s.graph = shineGraph();
        asked.push_back(std::make_pair(tx, tz));
        if (baked) {
            j.out = baked;
            late.push_back(j);
        } else
            w.add(j);
    }
    bool grown() { // what is on show is what was asked for. The pictures for the cards do not count
        const int far_ = s.lay.mode == LAY_ENDLESS && !s.kind ? 1 : 0;
        for (int z = -far_; z <= far_; z++)
            for (int x = -far_; x <= far_; x++) {
                Live* l = far_ ? at(cam.tx + x, cam.tz + z) : at(0, 0);
                if (!l || l->version != version || l->stale || l->recast) return false;
            }
        return roadDirty.empty() && ubxDone() && !dim && !reframe;
    }
    bool settled() {
        for (auto& l : live)
            if (l->stale || l->recast) return false;
        return roadDirty.empty() && late.empty() && w.idle() && ubxDone() && !dim;
    }
    bool dim = false; // the light of some cave or sea is not up to date yet
    const Live* beside(const Live& l, int x, int z) { // for the light: what stands next to a tile
        if (!x && !z) return &l;
        if (s.kind || s.lay.mode == LAY_PIECE) return 0;
        return s.lay.mode == LAY_ENDLESS ? at(l.tx + x, l.tz + z) : &l;
    }
    void lights() { // of caves, and under water: two tiles a frame, the nearest first
        dim = false;
        for (int go = 0; go < 3; go++) {
            Live* best = 0;
            int near_ = 1 << 30;
            for (auto& l : live) {
                if (l->info.empty() || l->slot < 0 || at(l->tx, l->tz) != l.get()) continue;
                const int far_ = abs(l->tx - cam.tx) + abs(l->tz - cam.tz);
                if (far_ >= near_ || !stale_(*l)) continue;
                near_ = far_, best = l.get();
            }
            if (!best) return;
            if (go == 2) break;
            if (relight(*best, [&](int x, int z) { return beside(*best, x, z); })) r.setCave(best->slot, best->info);
        }
        dim = true;
    }
    bool stale_(const Live& l) {
        return litKey([&](int x, int z) { return beside(l, x, z); }) != l.lit;
    }
    // Walking into solid rock is not possible, only along it
    vec3 airP = {};
    int airX = 0, airZ = 0;
    bool airy = false, airSky = false; // in there, and last seen below a hole
    static float roomAt(const TileData& d, float x, float z) {
        x -= TILE * floorf(x / TILE), z -= TILE * floorf(z / TILE);
        return tmin(d.roofAt(x, z), NO_ROOF) - d.ground(x, z);
    }
    void keepOut(const Live& l) {
        const TileData &d = *l.see, *now = &d;
        const float NEED = 1.5f;
        const Live* side[3][3];
        for (int z = 0; z < 3; z++)
            for (int x = 0; x < 3; x++) side[z][x] = beside(l, x - 1, z - 1);
        auto room = [&](float x, float z) {
            const Live* o = side[1 + (int)floorf(z / TILE)][1 + (int)floorf(x / TILE)];
            return !o || o->see->roof.empty() ? NO_ROOF : roomAt(*o->see, x, z);
        };
        if (d.roof.empty()) {
            airy = false;
            return;
        }
        if (cam.p.y > d.roofAt(cam.p.x, cam.p.z) + 1 && !airy) return; // above it all
        const vec3 was = V(airP.x + (airX - cam.tx) * TILE, airP.y, airP.z + (airZ - cam.tz) * TILE);
        const float dx = cam.p.x - was.x, dz = cam.p.z - was.z, far_ = sqrtf(dx * dx + dz * dz);
        const bool walked = airy && far_ < 60 && was.x > -TILE && was.z > -TILE && was.x < 2 * TILE && was.z < 2 * TILE;
        if (walked && far_ > 1e-4f) {
            const int n = tmax(1, (int)ceilf(far_ / .5f));
            vec3 p = was;
            for (int i = 0; i < n; i++) {
                const vec3 q = V(p.x + dx / n, 0, p.z + dz / n);
                auto ok = [&](float x, float z) { return x > -TILE && z > -TILE && x < 2 * TILE && z < 2 * TILE && room(x, z) > NEED; };
                if (ok(q.x, q.z)) p.x = q.x, p.z = q.z;
                else if (ok(q.x, p.z)) p.x = q.x;
                else if (ok(p.x, q.z)) p.z = q.z;
                else break;
            }
            const int ix = tmax(-1, tmin(1, (int)floorf(p.x / TILE))), iz = tmax(-1, tmin(1, (int)floorf(p.z / TILE))); // stopped by a wall in the tile it came from
            cam.p.x = clampf(p.x - ix * TILE, 0, TILE - .001f), cam.p.z = clampf(p.z - iz * TILE, 0, TILE - .001f);
            cam.tx += ix, cam.tz += iz;
            if ((ix || iz) && side[1 + iz][1 + ix]) now = side[1 + iz][1 + ix]->see.get();
        }
        const float up = now->roofAt(cam.p.x, cam.p.z), low = now->ground(cam.p.x, cam.p.z);
        airy = up - low > 0 && cam.p.y < up + (!walked ? 1.0f : airSky ? 6.0f : 1e4f); // the only way out leads by a hole
        const bool sky_ = airSky = now->hole[(size_t)(cam.p.z / GCELL) * GW + (size_t)(cam.p.x / GCELL)] > .5f; // out by a hole
        if (airy && sky_) cam.p.y = tmax(cam.p.y, low + .6f);
        else if (airy) cam.p.y = up - low > 1.2f ? clampf(cam.p.y, low + .6f, up - .5f) : (up + low) * .5f;
        airP = cam.p, airX = cam.tx, airZ = cam.tz;
    }
    // ---- on foot
    bool walk = false;
    float walkDt = 1; // since the last picture. 1: at once
    bool canWalk() { return !s.kind && (s.lay.mode == LAY_LOOP || s.lay.mode == LAY_ENDLESS) && !s.hang() && !ball().on; }
    float bridgeAt(const TileData& d, vec3 p, float g) const; // what one can stand on over the ground there
    void setWalk(bool on) {
        if (on && !canWalk()) return say("There is no ground to walk on here");
        walk = on, walkDt = 1;
        if (on) cam.dist = 6, cam.pitch = clampf(cam.pitch, -.35f, .5f);
        say(on ? "On foot: W A S D to walk, Shift runs, drag to look around. G lifts you off" : "Flying again");
    }
    void frameOn(const TileData* d) {
        int tx = cam.tx, tz = cam.tz;
        airy = false;
        cam = camFor(s, d);
        const bool eyes = d && !d->h.empty() && eyesOf(s);
        if (eyes && !walk) say("You are on foot: W A S D to walk, drag to look around. G lifts you off");
        walk = eyes;
        walkDt = 1;
        if (!s.kind && isCity(s.land.gen)) return; // each part of it is where it is
        cam.tx = tx;
        cam.tz = tz;
    }

    // ---- pictures for the cards
    int place(const std::string& key) {
        auto it = cell.find(key);
        if (it != cell.end()) return it->second;
        int n = (int)cell.size();
        if (n >= CARDS) return -1;
        cell[key] = n;
        return n;
    }
    std::vector<std::string> thumbAsked;
    static std::string landKey(int g, int p) { return "land" + std::to_string(g) + "_" + std::to_string(p); }
    static std::string skyKey(int id) { return id >= SKY_PIC ? "pic" + g_pics[id - SKY_PIC].file : "sky" + std::to_string(id); }
    static std::string objKey(int o) { return "obj" + std::to_string(o); }
    static std::string saveKey(const std::string& file) { return "saved" + file; }
    static std::string mineKey(const std::string& file) { return "mine" + file; }
    static std::string meshKey(int i) { return std::string("mesh") + plants::INFO[i].mesh; }
    void forgetThumb(const std::string& key) {
        drawn[key] = false;
        for (size_t i = thumbAsked.size(); i-- > 0;)
            if (thumbAsked[i] == key) thumbAsked.erase(thumbAsked.begin() + i);
    }
    bool askThumb(const std::string& key) {
        for (auto& a : thumbAsked)
            if (a == key) return false;
        if (place(key) < 0) return false;
        thumbAsked.push_back(key);
        return true;
    }
    std::map<int, std::string> thumbOf;
    void needThumb(const std::string& key, const Scene& q) {
        if (!askThumb(key)) return;
        Job j;
        j.kind = 1;
        j.version = 0;
        j.tx = j.tz = 0;
        j.slot = place(key);
        j.s = q;
        thumbOf[j.slot] = key;
        w.add(j);
    }
    static Cam styleCam(const TileData& d) { // by the water, with some trees in front of it
        Cam best = camAt(V(256, d.ground(256, 256) + 3, 256), .5f, -.24f, 60);
        float most = -1e9f;
        for (int i = 0; i < 1600; i++) {
            const u32 q = hash2(i, 5, 881);
            const vec3 at = V(110 + (q & 255) / 255.0f * 292, 0, 110 + (q >> 8 & 255) / 255.0f * 292);
            const float g = d.ground(at.x, at.z);
            if (d.water > g) continue;
            const Cam c = camAt(V(at.x, g + 3, at.z), (q >> 16 & 63) / 64.0f * 2 * PI, -.2f, 52);
            const float over = c.p.y - tmax(d.ground(c.p.x, c.p.z), d.water);
            if (over < 5) continue;
            const vec3 f = norm(V(at.x - c.p.x, 0, at.z - c.p.z));
            float score = 0;
            for (int k = 0; k < 24; k++) { // a lake further on
                const float far_ = 55 + (k % 6) * 14.0f, side = (k / 6 - 1.5f) * .3f * far_, x = c.p.x + f.x * far_ - f.z * side, z = c.p.z + f.z * far_ + f.x * side;
                score += d.ground(x - TILE * floorf(x / TILE), z - TILE * floorf(z / TILE)) < d.water ? 1.2f : 0;
            }
            score = tmin(score, 14.0f);
            float trees = 0;
            for (const Part& p : d.parts) {
                const float dx = p.ax - c.p.x, dz = p.az - c.p.z, a = dx * f.x + dz * f.z, b = fabsf(dz * f.x - dx * f.z);
                if (a < 0 || a > 110 || b > a * .8f + 4) continue;
                if (style::classOf(p.mesh) != style::C_TREE) continue;
                if (a < 20 && b < 9) score -= 8; // in the way
                trees += a < 70 ? 1 : .3f;
            }
            score += tmin(trees, 16.0f);
            if (score > most) most = score, best = c;
        }
        return best;
    }
    static std::string styleCard(int i) { return "style" + std::to_string(i); }
    // All styles are shown on one land. It is grown once, by the first of them; the others are put on it on the side, one after the other
    std::shared_ptr<TileData> styleLand;
    std::future<std::shared_ptr<TileData>> styleCast;
    int styleNow = 0;
    Cam styleFrom;
    Scene styleScene(int i) {
        Scene q = firstScene();
        int p = 0;
        for (int j = 0; j < worlds::NSTART; j++)
            if (!strcmp(worlds::startOf(j).name, "rolling hills")) p = j;
        setLand(q, 2, p, 4242);
        q.sky = skyDefault(worlds::skyOf(2, p));
        q.style = style::def(i);
        q.lay.block = style::all()[i].block;
        return q;
    }
    void styleThumbs() {
        if (!styleLand) return needThumb(styleCard(0), styleScene(0));
        if (styleCast.valid()) {
            if (styleCast.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
            auto t = styleCast.get();
            drawThumbOf(place(styleCard(styleNow)), styleScene(styleNow), styleLand.get(), t, &styleFrom);
            drawn[styleCard(styleNow)] = true;
            return;
        }
        for (int i = 1; i < style::count(); i++) {
            if (drawn[styleCard(i)] || place(styleCard(i)) < 0) continue;
            styleNow = i;
            auto d = styleLand;
            const Scene q = styleScene(i);
            styleCast = std::async(std::launch::async, [d, q] {
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
                return shownOf(q, d, 0, 0);
            });
            return;
        }
    }
    void drawThumbOf(int slot, const Scene& of, const TileData* d, const std::shared_ptr<TileData>& have = std::shared_ptr<TileData>(), const Cam* from = 0) {
        FrameDesc t;
        int cx = slot % ACROSS * 292 + 2, cy = slot / ACROSS * 170 + 2;
        Picture mine_; // the one in the window makes room for a moment
        const bool uni = isUbx(of.sky.id);
        if (uni) {
            Picture& p = g_pics[of.sky.id - SKY_PIC];
            mine_ = std::move(p);
            p = Picture();
            p.file = mine_.file;
            p.name = mine_.name;
            std::atomic<bool> go{ false };
            ubxPicture(of.sky.u, UBX_SMALL, ubxThreads(), go, p);
            hdrShown = -1;
        }
        showPic(of.sky.id);
        Cam c = camFor(of, d);
        if (!of.kind && isCity(of.land.gen) && of.lay.mode != LAY_PIECE && of.lay.mode != LAY_SURFACE) { // there is only the one tile here
            const fw::Look& l = fw::LOOKS[tmax(0, tmin(4, of.land.preset))];
            c = camAt(V(l.x, l.y, l.z), l.yaw, l.pitch, l.dist * .7f);
        }
        Scene q = of;
        q.sky = skyAt(of, c.p, [&](int, int) { return d; });
        if (d && !q.kind && !GENS[q.land.gen].graph && !isCity(q.land.gen) && q.lay.mode != LAY_PIECE && q.lay.mode != LAY_SURFACE) c = camAt(V(256, q.hang() ? 44.0f : 10.0f, 256), .55f, q.hang() ? .26f : -.34f, 185);
        if (!d) c = camAt(V(0, 40, 0), q.sky.n ? .26f : q.sky.v[SK_AZ] * PI / 180 - .28f, q.sky.n ? .2f : .10f, 1);
        if (from) c = *from;
        setFrame(t, q, c, 288 / 166.0f, 55, 20, d);
        if (!d) {
            t.above = q.sky.v[SK_CLOUD] > 0;
            t.below = false;
        }
        Live l;
        if (d) {
            l.slot = Renderer::SLOTS - 1;
            l.d = std::make_shared<TileData>(*d);
            l.tx = l.tz = 0;
            ready(l, q, have);
            r.now([](VkCommandBuffer) {});
            if (!d->gpu.empty()) r.setSlot(l.slot, *l.see);
            const bool alone = q.kind || q.lay.mode == LAY_PIECE;
            if (relight(l, [&](int x, int z) { return !alone || (!x && !z) ? &l : (const Live*)0; })) r.setCave(l.slot, l.info);
            Cut cut = q.kind ? Cut() : cutOf(q.lay);
            if (q.kind) cut.on = false;
            if (!q.kind && q.lay.mode == LAY_PIECE) {
                std::vector<Vtx> pv;
                plinth(*l.see, cut, q.lay.thick, pv);
                r.setExtra(pv);
                plinthKey.clear();
                addPlinth(t, q.lay.block);
            }
            bool around = !q.kind && q.lay.mode != LAY_PIECE && q.lay.mode != LAY_SURFACE;
            for (int z = around ? -1 : 0; z <= (around ? 1 : 0); z++)
                for (int x = around ? -1 : 0; x <= (around ? 1 : 0); x++) addTile(t, l, x * TILE, z * TILE, cut, 900, 332);
        }
        auto same = [&](int, int) { return d ? &l : (const Live*)0; };
        addDeep(t, q, 900, 332, same);
        addAir(t, q, d ? 900.0f : 2000.0f, 332, same);
        r.drawThumb(t, cx, cy, 288, 166);
        if (uni) {
            g_pics[of.sky.id - SKY_PIC] = std::move(mine_);
            hdrShown = -1;
        }
    }
    void thumbs() { // at most one a frame
        Job j;
        if (w.take(j, 1)) {
            const bool first = thumbOf[j.slot] == styleCard(0);
            if (first) styleLand = j.out, styleFrom = styleCam(*j.out);
            drawThumbOf(j.slot, j.s, j.out.get(), std::shared_ptr<TileData>(), first ? &styleFrom : 0);
            drawn[thumbOf[j.slot]] = true;
            return;
        }
        if (tab == TAB_STYLES) return styleThumbs();
        Scene q = firstScene();
        if (tab == TAB_SKIES)
            for (int i = 0; i < SKY_COUNT + (int)g_pics.size(); i++) {
                int id = i < SKY_COUNT ? i : SKY_PIC + i - SKY_COUNT;
                if (drawn[skyKey(id)] || (id >= SKY_PIC && !isUbx(id) && !loadPic(id - SKY_PIC)) || place(skyKey(id)) < 0) continue;
                q.sky = skyDefault(id);
                q.land = recipeOf(1, 0, 1);
                if (id == SKY_DRIFT) q.sky.v[SK_POS] = 3.8f;
                drawThumbOf(place(skyKey(id)), q, 0);
                drawn[skyKey(id)] = true;
                return;
            }
        if (tab == TAB_SAVED)
            for (const Keep& kp : saved) {
                std::string key = saveKey(kp.file), nm;
                TileData b;
                if (drawn[key] || !askThumb(key)) continue;
                thumbOf[place(key)] = key;
                if (!loadScape(g_dir + "saved\\" + kp.file, nm, q, b)) continue;
                if (q.baked) {
                    drawThumbOf(place(key), q, withEdits(q, std::make_shared<TileData>(b), 0, 0).get());
                    drawn[key] = true;
                } else {
                    j.kind = 1;
                    j.version = j.tx = j.tz = 0;
                    j.slot = place(key);
                    j.s = q;
                    w.add(j);
                }
                return;
            }
        if (tab == TAB_LANDS)
            for (int g = 0; g < NGEN; g++)
                for (int p = 0; p < GENS[g].nPresets; p++) {
                    setLand(q, g, p, 4242);
                    q.sky = skyDefault(GENS[g].graph ? worlds::skyOf(g, p) : p < 9 ? (p == 8 ? 6 : p) : 8);
                    if (!GENS[g].graph) q.sky.v[SK_HAZE] = 460;
                    if (isCity(g)) q.sky = citySky();
                    needThumb(landKey(g, p), q);
                }
        if (tab == TAB_OBJECTS) {
            q.kind = 1;
            q.sky = skyDefault(SKY_FIRST_OWN); // plain daylight
            for (size_t i = 0; i < mine.size(); i++) {
                q.asset = mine[i];
                needThumb(mineKey(mineFile[i]), q);
            }
            for (const grow::Preset& p : grow::PRESETS)
                if (!drawn[std::string("grown") + p.name] && place(std::string("grown") + p.name) >= 0) {
                    bool asked1 = false; // growing one takes a moment: one a frame
                    for (auto& a : thumbAsked) asked1 = asked1 || a == std::string("grown") + p.name;
                    if (asked1) continue;
                    q.asset = assetFor(std::string("grown:") + p.name, 0, 0);
                    if (p.kind == grow::K_EARTH && p.v[grow::EA_STAND] < .5f) q.sky = earthSky();
                    if (q.asset) needThumb(std::string("grown") + p.name, q);
                    return;
                }
            for (int i = 0; i < plants::NINFO; i++)
                if (!drawn[meshKey(i)]) {
                    q.asset = assetFor(std::string("mesh:") + plants::INFO[i].mesh, 0, 0);
                    if (q.asset) needThumb(meshKey(i), q);
                }
            q.asset.reset();
        }
        if (tab == TAB_OBJECTS)
            for (int o = 0; o < hangtown::O_COUNT; o++) {
                q.kind = 1;
                q.objHang = false;
                q.sky = skyDefault(1);
                setObject(q, o);
                needThumb(objKey(o), q);
            }
    }

    // ---- a frame
    float edgeGround(int side) const { return side ? .6f : -.6f; }
    void build(float aspect, int lines) {
        const float FOV = 60;
        bool land = !s.kind, wide_ = land && (s.lay.mode == LAY_LOOP || s.lay.mode == LAY_ENDLESS);
        if (!wide_) cam.tx = cam.tz = 0;
        if (wide_) { // stay near the middle of the numbers, however far you walk
            while (cam.p.x < 0) cam.p.x += TILE, cam.tx--;
            while (cam.p.x >= TILE) cam.p.x -= TILE, cam.tx++;
            while (cam.p.z < 0) cam.p.z += TILE, cam.tz--;
            while (cam.p.z >= TILE) cam.p.z -= TILE, cam.tz++;
        }
        bool cube = cubeSide >= 0;
        if (!cube) {
            if (const int d = driveLook(s, time, lookMemo); d > 1) { // the nodes laid it out another way
                changed();
                dropAll();
                reframe = true;
                cam = camFor(s, 0);
            }
            ubxTick();
            if (land && settled()) s.time = time;
            if (land && !s.baked && s.graph && skyUse(s) != grownFor) changed(); // the sky is another one, and the land looks at it
            if (blockWas != s.lay.block || styleWas != styleKey(s)) { // by a button, by undo or by a file
                blockWas = s.lay.block;
                styleWas = styleKey(s);
                if (blockWas > 0) lastBlock = blockWas;
                for (auto& l : live) l->recast = true;
            }
            accept();
            reapply();
            recasts();
            sketches();
            lights();
        }
        if (land) landCam = cam;
        Live* here = land && s.lay.mode == LAY_ENDLESS ? at(cam.tx, cam.tz) : at(0, 0);
        if (wide_) {
            Live* l = here;
            if (l) {
                if (!cube) keepOut(*l); // this can put you back into the tile you came from
                if (s.lay.mode == LAY_ENDLESS)
                    if (Live* o = at(cam.tx, cam.tz)) l = here = o;
                float g = l->see->ground(cam.p.x, cam.p.z);
                if (l->see->see <= 0) g = tmax(g, l->see->water); // in clear water one may dive
                if (!airy || cube) cam.p.y = l->d->hang ? tmin(cam.p.y, g - .6f) : tmax(cam.p.y, g + .6f); // in a cave keepOut() has seen to it
                else if (g + 1.2f < l->see->roofAt(cam.p.x, cam.p.z)) cam.p.y = tmax(cam.p.y, g + .6f); // but not to its lava
                if (l->see->see > 0 && fabsf(cam.p.y - l->see->water) < .12f) cam.p.y = l->see->water + (cam.p.y < l->see->water ? -.12f : .12f); // half in and half out does not work
                if (walk && !cube && l->d->hang) walk = false;
                if (walk && !cube) { // in deep water one swims
                    const float to = tmax(bridgeAt(*l->see, cam.p, g), l->see->water - .9f) + STANDING, top_ = airy ? l->see->roofAt(cam.p.x, cam.p.z) - .3f : 1e6f;
                    cam.p.y = walkDt >= 1 ? tmin(to, top_) : tmin(lerpf(cam.p.y, to, 1 - expf(-walkDt * 14)), top_);
                    walkDt = 0;
                }
                airP.y = cam.p.y;
            }
        }
        showPic(s.sky.id);
        const Scene seen = underSky();
        setFrame(f, seen, cam, aspect, FOV, time, here ? here->d.get() : 0);
        if (cube) {
            cubeView(f.view, cubeSide);
            f.sunPower = 4;
            style::fill(f, seen.style, seen.sky.id >= SKY_PIC, false);
        }
        if (!cube && lk.on && f.st[2][1] < .5f) { // a style has a light of its own
            f.lk = lk;
            f.lk.taa = lk.taa && look == LOOK_SMOOTH;
            const float up = f.surf.shape >= 0 || s.kind ? 1 : f.sun.y * -f.side;
            f.shade = lk.v[LK_SHADOW] * smooth(.02f, .10f, up);
            float far_ = 1; // how far the sun's maps reach: with how far off one looks at things
            if (wide_ && here) far_ = fabsf(cam.p.y - tmax(here->see->ground(cam.p.x, cam.p.z), here->see->water)) / 14;
            else if (!wide_) far_ = cam.dist / 16;
            f.shadeSize = powf(2, floorf(log2f(clampf(far_, wide_ ? 1.0f : .01f, 32.0f)) * 2 + .5f) / 2);
            size_t key = 77; // when something else stands there all four maps are drawn again
            for (auto& l : live) key = key * 31 + (size_t)l->see.get() / 16 + l->in.size();
            if (f.casts()) r.aimSun(f, key);
            if (f.lk.taa) lines = lines * 3 / 2; // models a little finer than one frame could show them
        }
        bool lines_ = edges && !cube;
        Cut cut = land ? cutOf(s.lay) : Cut();
        if (!land) cut.on = false;
        float reach = wide_ ? f.haze * 1.7f : 1e5f;
        if (s.lay.mode == LAY_ENDLESS && land) {
            for (int ring = 0; ring <= 2; ring++)
                for (int z = -ring; z <= ring; z++)
                    for (int x = -ring; x <= ring; x++) {
                        if (tmax(abs(x), abs(z)) != ring) continue;
                        want(cam.tx + x, cam.tz + z);
                        Live* l = at(cam.tx + x, cam.tz + z);
                        if (!l) continue;
                        l->used = tick;
                        addTile(f, *l, x * TILE, z * TILE, cut, reach, lines);
                        if (lines_) border(*l, x * TILE, z * TILE);
                    }
        } else {
            want(0, 0);
            Live* l = at(0, 0);
            if (l) {
                l->used = tick;
                int n = wide_ ? 2 : 0, wr = land && s.lay.mode == LAY_SURFACE ? s.lay.wraps - 1 : 0;
                for (int z = -n; z <= n + wr; z++)
                    for (int x = -n; x <= n + wr; x++) {
                        addTile(f, *l, x * TILE, z * TILE, cut, reach, lines);
                        if (lines_ && !cut.on && land) border(*l, x * TILE, z * TILE);
                    }
                if (land && s.lay.mode == LAY_PIECE) {
                    char key[200];
                    snprintf(key, sizeof key, "%d %d %g %g %g %g %g", l->version, s.lay.round, s.lay.cx, s.lay.cz, s.lay.size, s.lay.thick, l->see->block);
                    if (plinthKey != key) {
                        plinth(*l->see, cut, s.lay.thick, plinthV);
                        r.setExtra(plinthV);
                        plinthKey = key;
                    }
                    addPlinth(f, l->see->block);
                }
                if (!land && grid && !f.globe.on) {
                    vec3 lo, hi;
                    objectBox(*l->see, lo, hi);
                    addGrid(f, l->d->base, tmax(hi.x - lo.x, hi.z - lo.z));
                }
            }
        }
        auto next = [&](int x, int z) -> const Live* { return s.lay.mode == LAY_ENDLESS ? at(cam.tx + x, cam.tz + z) : at(0, 0); };
        addDeep(f, seen, reach, lines, next);
        addAir(f, seen, reach, lines, next);
        if (cube) return;
        if (f.globe.on) f.lk = Looks(), f.cast.clear(), f.landCast.clear(); // the Earth is worked out in real light already
        marks();
        size_t total = 0; // never more than the card has room for: thin out from the far side of the list
        for (auto& i : f.inst) total += i.size();
        if (total > Renderer::MAX_INST) f.haze = tmin(f.haze, 400.0f);
        tick++;
    }
    void border(const Live& l, float ox, float oz) {
        if (l.d->h.empty()) return;
        float up = l.d->hang ? -.7f : .7f;
        for (int e = 0; e < 2; e++)
            for (int i = 0; i < 64; i++) {
                float a = i * 8.0f, b = a + 8;
                vec3 p = e ? V(0, 0, a) : V(a, 0, 0), q = e ? V(0, 0, b) : V(b, 0, 0);
                p.y = l.see->ground(p.x, p.z) + up;
                q.y = l.see->ground(q.x, q.z) + up;
                p = f.surf.point(V(p.x + ox, p.y, p.z + oz)) - f.view.cam;
                q = f.surf.point(V(q.x + ox, q.y, q.z + oz)) - f.view.cam;
                float z = tmax(dot(p, f.view.f), dot(q, f.view.f));
                if (z > .3f) fxLine(f.fx, p, q, tmax(.12f, z * f.view.ty * .0025f), V(MARK.r, MARK.g, MARK.b), 1);
            }
    }

    // ---- moving about
    void move(const Input& in, bool lmb, bool rmb, bool mmb, float dx, float dy, float dt, bool typing) {
        bool land = !s.kind, wide_ = land && (s.lay.mode == LAY_LOOP || s.lay.mode == LAY_ENDLESS);
        if (const planet::Ball b = ball(); b.on) return fly(b, in, lmb, rmb, mmb, dx, dy, dt, typing);
        if (walk && land && wide_) {
            if (lmb || rmb) cam.yaw += dx * .0035f, cam.pitch = clampf(cam.pitch - dy * .0035f, -1.45f, 1.45f);
            walkDt = tmin(walkDt + dt, 1.0f);
            auto key = [&](int c) { return !typing && keyDown(c); };
            if (in.wheel == 0 && !mmb && !key('E') && !key('Q')) {
                const vec3 f = dirFrom(cam.yaw, 0), r_ = V(-f.z, 0, f.x);
                const vec3 g = f * ((float)key('W') - (float)key('S')) + r_ * ((float)key('D') - (float)key('A'));
                if (dot(g, g) > 0 && !key(VK_CONTROL)) cam.p += norm(g) * ((key(VK_SHIFT) ? 9.0f : 3.2f) * dt);
                return;
            }
            setWalk(false);
            lmb = rmb = false;
        }
        if (lmb) {
            vec3 a = cam.aim();
            cam.yaw += dx * .0055f;
            cam.pitch = clampf(cam.pitch - dy * .0055f, -1.55f, 1.55f);
            cam.p = a - dirFrom(cam.yaw, cam.pitch) * cam.dist;
        }
        if (rmb) {
            cam.yaw += dx * .0035f;
            cam.pitch = clampf(cam.pitch - dy * .0035f, -1.55f, 1.55f);
        }
        ViewDesc v = viewOf(cam.p, cam.yaw, cam.pitch, 60, 1);
        if (mmb) cam.p = cam.p - (v.r * dx - v.u * dy) * (cam.dist * 1.15f / tmax(vpH, 1));
        if (in.wheel != 0) {
            vec3 a = cam.aim();
            cam.dist = clampf(cam.dist * powf(.86f, in.wheel), .6f, wide_ ? 700.0f : 4000.0f);
            cam.p = a - dirFrom(cam.yaw, cam.pitch) * cam.dist;
        }
        if (typing) return;
        auto key = [](int c) { return keyDown(c); };
        vec3 g = V(0, 0, 0);
        if (key('W')) g += v.f;
        if (key('S')) g += -v.f;
        if (key('D')) g += v.r;
        if (key('A')) g += -v.r;
        if (key('E')) g += V(0, 1, 0);
        if (key('Q')) g += V(0, -1, 0);
        if (dot(g, g) > 0 && !key(VK_CONTROL)) cam.p += norm(g) * (clampf(cam.dist * .55f, 3, 260) * (key(VK_SHIFT) ? 4.0f : 1.0f) * dt);
    }

    // ---- out into files
    std::string title() const {
        if (s.kind) return s.asset ? s.asset->name : std::string(hangtown::object(s.obj).name) + " " + std::to_string(s.objSeed);
        if (GENS[s.land.gen].graph) {
            std::string n = GENS[s.land.gen].presets[s.land.preset];
            if (!worlds::isStart(s.land.gen)) n = std::string(GENS[s.land.gen].name) + " " + n;
            return s.land.seed ? n + " " + std::to_string(s.land.seed) : n;
        }
        if (isCity(s.land.gen)) return std::string("Fort Worth, ") + GENS[s.land.gen].presets[s.land.preset];
        return std::string(GENS[s.land.gen].presets[s.land.preset]) + (GENS[s.land.gen].hang ? " hanging " : " standing ") + std::to_string(s.land.seed);
    }
    void save() {
        if (s.kind && s.asset) {
            saveAsset();
            return;
        }
        folder("saved");
        Live* l = at(0, 0);
        bool piece = !s.kind && s.lay.mode == LAY_PIECE;
        if (piece && lit >= 0) { // it keeps its own colors, not those that show a node
            shine = false;
            shineTick();
        }
        if (piece && (!l || l->version != version)) {
            say("still growing, try again in a moment");
            return;
        }
        std::string n = cleanName(fileName);
        if (n.empty()) n = title();
        bool again = n + ".scape" == savedName && exists(g_dir + "saved\\" + savedName);
        if (!again) n = freeName("saved", n, ".scape");
        if (!saveScape(g_dir + "saved\\" + n + ".scape", n, s, piece ? l->raw.get() : 0)) {
            say("could not write to the saved folder");
            return;
        }
        say((again ? "saved over " : "saved as ") + n);
        savedName = n + ".scape";
        fileName = n;
        forgetThumb(saveKey(savedName));
        scan();
    }
    void open(const std::string& file) {
        Scene q;
        TileData b;
        std::string n;
        if (!loadScape(g_dir + "saved\\" + file, n, q, b)) {
            say(file + " could not be read");
            return;
        }
        show(q);
        dropAll();
        if (q.baked) {
            s.baked = true;
            baked = std::make_shared<TileData>(b);
        }
        savedName = file;
        fileName = stem(file);
        assetFile.clear();
        autoSky = false;
    }
    void exportModel() {
        Live* l = s.lay.mode == LAY_ENDLESS && !s.kind ? at(cam.tx, cam.tz) : at(0, 0);
        if (outState == 1 || !l || l->version != version) {
            say(outState == 1 ? "still writing the last one" : "still growing, try again in a moment");
            return;
        }
        if (out.joinable()) out.join();
        folder("exports");
        std::string n = freeName("exports", title(), ".glb");
        std::shared_ptr<TileData> d = l->see;
        Cut cut = s.kind ? Cut() : cutOf(s.lay);
        if (s.kind) cut.on = false;
        Surface sf = s.kind ? Surface::flat() : Surface::of(s.lay, groundLevel(s, d.get()), d->hang);
        int wr = s.lay.wraps;
        float th = s.lay.thick, nt = s.sky.v[SK_NIGHT];
        std::string path = g_dir + "exports\\" + n + ".glb";
        outState = 1;
        say("writing " + n + ".glb");
        out = std::thread([=] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
            u32 tris = 0;
            std::vector<u8> b = buildGlb(*d, cut, sf, wr, th, nt, 2048, &tris);
            bool ok = save_(path, b.data(), b.size());
            char t[200];
            snprintf(t, sizeof t, ".glb, %.1f MB, %u triangles", b.size() / 1048576.0, tris);
            outNote = ok ? "wrote exports\\" + n + t : "could not write to the exports folder";
            outState = 2;
        });
    }
    void exportVox() { // the same blocks for MagicaVoxel and whatever else reads .vox
        Live* l = s.lay.mode == LAY_ENDLESS && !s.kind ? at(cam.tx, cam.tz) : at(0, 0);
        if (outState == 1 || !l || l->version != version || l->stale || l->recast || l->see->block <= 0) {
            say(outState == 1 ? "still writing the last one" : "still growing, try again in a moment");
            return;
        }
        if (out.joinable()) out.join();
        folder("exports");
        std::string n = freeName("exports", title(), ".vox");
        std::shared_ptr<TileData> d = l->see;
        Cut cut = s.kind ? Cut() : cutOf(s.lay);
        if (s.kind) cut.on = false;
        float th = s.lay.thick;
        std::string path = g_dir + "exports\\" + n + ".vox";
        outState = 1;
        say("writing " + n + ".vox");
        out = std::thread([=] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
            float unit = 1;
            size_t count = 0;
            int models = 0;
            std::vector<u8> b = vox::build(*d, cut, th, &unit, &count, &models);
            bool ok = save_(path, b.data(), b.size());
            char t[200];
            snprintf(t, sizeof t, ".vox, %.1f MB, %d blocks of %g m in %d model%s", b.size() / 1048576.0, (int)count, unit, models, models == 1 ? "" : "s");
            outNote = ok ? "wrote exports\\" + n + t : "could not write to the exports folder";
            outState = 2;
        });
    }
    void exportMaps() {
        Live* l = s.lay.mode == LAY_ENDLESS ? at(cam.tx, cam.tz) : at(0, 0);
        if (!l || l->d->h.empty()) return;
        folder("exports");
        std::string n = freeName("exports", title(), "_height16.png");
        say(saveMaps(g_dir + "exports\\" + n, *l->see) ? "wrote exports\\" + n + ", 16 bit heights and masks" : "could not write to the exports folder");
    }
    // The sky by itself, as linear light with a sun that is bright enough to cast shadows.
    void skyPicture(int sw, int sh, std::vector<float>& rgb) {
        Scene q = underSky();
        q.kind = 0;
        q.lay.mode = LAY_LOOP;
        Cam c = camAt(V(256, s.hang() ? 30.0f : 12.0f, 256), 0, 0, 1);
        FrameDesc t;
        showPic(s.sky.id);
        setFrame(t, q, c, 2, 60, time);
        t.equirect = true;
        t.sunPower = 4;
        style::fill(t, q.style, q.sky.id >= SKY_PIC, false);
        r.drawFloat(t, sw, sh, rgb);
        if (!t.hdr)
            for (float& x : rgb) x = powf(tmax(x, 0.0f), 2.2f);
    }
    void exportSky(bool keep) {
        folder(keep ? "hdri" : "exports");
        ubxFinish();
        std::vector<float> rgb;
        skyPicture(2048, 1024, rgb);
        std::string base = s.sky.id >= SKY_PIC ? g_pics[s.sky.id - SKY_PIC].name : skyName(s.sky.id), dir = keep ? "hdri" : "exports", n = freeName(dir, base, ".hdr");
        bool ok = saveHdr(g_dir + dir + "\\" + n + ".hdr", 2048, 1024, rgb.data());
        if (ok && !keep) { // and the six sides of a box
            static const char* const SIDE[6] = { "px", "nx", "py", "ny", "pz", "nz" };
            const int N = 512;
            std::vector<u8> px(N * N * 3);
            for (int f1 = 0; f1 < 6 && ok; f1++) {
                for (int y = 0; y < N; y++)
                    for (int x = 0; x < N; x++) {
                        float a = 2 * (x + .5f) / N - 1, b = 1 - 2 * (y + .5f) / N;
                        vec3 d = f1 == 0 ? V(1, b, -a) : f1 == 1 ? V(-1, b, a) : f1 == 2 ? V(a, 1, -b) : f1 == 3 ? V(a, -1, b) : f1 == 4 ? V(a, b, 1) : V(-a, b, -1);
                        d = norm(d);
                        float u = (atan2f(d.x, -d.z) / (2 * PI) + .5f) * 2048 - .5f, v = acosf(clampf(d.y, -1, 1)) / PI * 1024 - .5f;
                        int ix = (int)floorf(u), iy = (int)floorf(v);
                        float fx = u - ix, fy = v - iy;
                        for (int c = 0; c < 3; c++) {
                            auto g = [&](int i, int j) { return rgb[((size_t)tmax(0, tmin(j, 1023)) * 2048 + ((i + 2048) & 2047)) * 3 + c]; };
                            float q = lerpf(lerpf(g(ix, iy), g(ix + 1, iy), fx), lerpf(g(ix, iy + 1), g(ix + 1, iy + 1), fx), fy);
                            px[(y * N + x) * 3 + c] = (u8)(powf(clampf(q, 0, 1), 1 / 2.2f) * 255 + .5f);
                        }
                    }
                ok = savePng(g_dir + "exports\\" + n + "_" + SIDE[f1] + ".png", N, N, 3, 8, px.data(), N * 3);
            }
        }
        say(!ok ? "could not write the sky" : keep ? "kept as a set sky: " + n : "wrote exports\\" + n + ".hdr and six cube sides");
        if (ok && keep) {
            scan();
            for (size_t i = 0; i < g_pics.size(); i++)
                if (g_pics[i].file == n + ".hdr") s.sky = skyDefault(SKY_PIC + (int)i);
        }
    }
    // All six sides, from where the camera is with the land in them, or the sky by itself.
    bool drawCube(int n, bool withLand, Cube& c) {
        c.n = n;
        if (withLand) {
            if (s.kind || reframe) return false;
            int far_ = s.lay.mode == LAY_ENDLESS ? 2 : 0;
            for (int z = -far_; z <= far_; z++)
                for (int x = -far_; x <= far_; x++) {
                    Live* l = far_ ? at(cam.tx + x, cam.tz + z) : at(0, 0);
                    if (!l || l->version != version || l->stale || l->recast) return false;
                }
        }
        ubxFinish();
        FrameDesc keep;
        std::swap(keep, f);
        for (int i = 0; i < 6; i++) {
            if (withLand) {
                cubeSide = i;
                build(1, n * 2);
                cubeSide = -1;
            } else {
                Scene q = underSky();
                q.kind = 0;
                q.lay.mode = LAY_LOOP;
                showPic(s.sky.id);
                setFrame(f, q, camAt(V(256, s.hang() ? 30.0f : 12.0f, 256), 0, 0, 1), 1, 90, time);
                cubeView(f.view, i);
                f.bright = true;
                f.sunPower = 4;
                style::fill(f, q.style, q.sky.id >= SKY_PIC, false);
            }
            bool bent = f.hdr && f.bright;
            r.drawHalf(f, n * 2, n * 2, [&](const u16* p) { cubeTake(c, i, p, bent); });
        }
        std::swap(keep, f);
        return true;
    }
    void exportCube() {
        if (outState == 1) {
            say("still writing the last one");
            return;
        }
        bool withLand = cubeLand && !s.kind;
        auto c = std::make_shared<Cube>();
        if (!drawCube(256 << cubeSize, withLand, *c)) {
            say("still growing, try again in a moment");
            return;
        }
        if (cubeFlipped) cubeFlip(*c);
        if (out.joinable()) out.join();
        folder("exports");
        static const char* const END[3] = { "_px.png", "_cross.png", ".dds" };
        int as = cubeAs;
        std::string n = freeName("exports", (withLand ? title() : skyName(s.sky.id)) + " cube", END[as]), path = g_dir + "exports\\" + n;
        outState = 1;
        say("writing " + n);
        out = std::thread([=] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
            bool ok;
            if (as == CUBE_SIDES) ok = saveCubeSides(path, *c);
            else if (as == CUBE_CROSS) ok = savePng(path + "_cross.png", c->n * 4, c->n * 3, 3, 8, cubeCross(*c).data(), c->n * 12);
            else {
                std::vector<u8> b = cubeDds(*c);
                ok = save_(path + ".dds", b.data(), b.size());
            }
            outNote = !ok ? "could not write to the exports folder" : "wrote exports\\" + n + (as == CUBE_SIDES ? ", six sides" : as == CUBE_CROSS ? "_cross.png" : ".dds");
            outState = 2;
        });
    }
    static std::string skyName(int id) { return id >= SKY_PIC ? g_pics[id - SKY_PIC].name : id == SKY_DRIFT ? "the long drift" : skyPal(id).name; }
    void dropFile(const std::string& path) {
        size_t sl = path.find_last_of("\\/");
        std::string file = path.substr(sl + 1), ext = file.size() > 4 ? file.substr(file.size() - 4) : "";
        for (char& c : ext) c = (char)tolower(c);
        if (ext != ".hdr") {
            say("only .hdr pictures can be dropped in");
            return;
        }
        folder("hdri");
        std::string n = freeName("hdri", stem(file), ".hdr") + ".hdr";
        if (!CopyFileW(wide(path).c_str(), wide(g_dir + "hdri\\" + n).c_str(), TRUE)) {
            say("could not copy " + file);
            return;
        }
        scan();
        tab = TAB_SKIES;
        for (size_t i = 0; i < g_pics.size(); i++)
            if (g_pics[i].file == n && loadPic((int)i)) {
                s.sky = skyDefault(SKY_PIC + (int)i);
                say(n + " is in the catalog");
            }
    }

    // ---- the interface
    void draw() {
        const float K = k, LW = panels ? floorf(300 * K) : 0, RW = panels ? floorf(300 * K) : 0, TH = panels ? floorf(40 * K) : 0, BH = panels ? floorf(26 * K) : 0;
        vpX = (int)LW;
        vpY = (int)TH;
        vpW = tmax(16, W - (int)(LW + RW));
        int below = panels && nodes ? (int)((H - TH - BH) * boardPart) : 0;
        if (!below) boardHot = false;
        vpH = tmax(16, H - (int)(TH + BH) - below);
        Input real = ui.in;
        if (pop.on) { // a list is open: nothing under it feels the mouse
            ui.in.x = ui.in.y = -1e5f;
            ui.in.wheel = 0;
            ui.in.pressed = ui.in.released = ui.in.rpressed = ui.in.dbl = false;
        }
        bool onTool = false;
        if (panels) {
            onTool = overlay();
            left(LW);
            right((float)W - RW, RW);
            top(LW, (float)vpW, TH);
            if (below) board(LW, (float)(vpY + vpH), (float)vpW, (float)below);
            ui.noClip();
            status(LW, (float)H - BH, (float)vpW, BH);
        }
        bool wasPop = pop.on;
        ui.in = real;
        placeNames();
        if (noteT > 0 && !note.empty()) {
            float w1 = ui.font.width(note.c_str(), BODY) + 24 * K, x = vpX + (vpW - w1) * .5f, y = vpY + vpH - 48 * K;
            ui.rect(x, y, w1, 28 * K, INK);
            ui.write(x + w1 * .5f, ui.mid(y, 28 * K, BODY), note, BODY, WHITE, 1);
        }
        bool in = ui.in.x >= vpX && ui.in.y >= vpY && ui.in.x < vpX + vpW && ui.in.y < vpY + vpH;
        ui.layer = 1;
        ui.section.clear();
        if (pop.on) drawPop();
        ui.layer = 0;
        shineTick();
        ui.captured = !in || !ui.active.empty() || onTool || wasPop || pop.on;
    }
    // One card: a picture, a name, and whether it is the one on show. Returns 1 for a click, 2 for its cross.
    int card(const std::string& id, float x, float y, float w1, const std::string& key, const std::string& name, bool on, bool cross) {
        const float K = k, ph = floorf(w1 * 166 / 288), h = ph + 21 * K;
        bool o = ui.over(x, y, w1, h);
        int res = 0;
        auto it = cell.find(key);
        if (it != cell.end() && drawn[key]) {
            float cx = it->second % ACROSS * 292 + 2.0f, cy = it->second / ACROSS * 170 + 2.0f;
            ui.quad(x, y, x + w1, y + ph, cx / Renderer::ATLAS_W, cy / Renderer::ATLAS_H, (cx + 288) / Renderer::ATLAS_W, (cy + 166) / Renderer::ATLAS_H, 2, WHITE, 1);
        } else {
            ui.rect(x, y, w1, ph, WATER);
            ui.write(x + w1 * .5f, ui.mid(y, ph, SMALL), cell.size() >= CARDS && it == cell.end() ? "no picture" : "growing", SMALL, SOFT, 1);
        }
        ui.rect(x, y + ph, w1, h - ph, on ? INK : o ? WHITE : PANEL2);
        ui.write(x + 6 * K, ui.mid(y + ph, h - ph, BODY), name, BODY, on ? WHITE : INK, 0, w1 - (cross ? 28 : 10) * K);
        ui.frame(x, y, w1, h, on ? 2 * K : K, on ? INK : o ? SOFT : RULE);
        if (cross) {
            float cs = 18 * K, qx = x + w1 - cs - K, qy = y + ph + 2 * K;
            bool oc = ui.over(qx, qy, cs, cs);
            Col c = oc ? MARK : on ? WHITE : SOFT;
            if (qy > ui.cy0 && qy + cs < ui.cy1) {
                ui.line(qx + 5 * K, qy + 5 * K, qx + cs - 5 * K, qy + cs - 5 * K, 1.3f * K, c);
                ui.line(qx + cs - 5 * K, qy + 5 * K, qx + 5 * K, qy + cs - 5 * K, 1.3f * K, c);
            }
            const bool gone = ui.hit(id + "x", qx, qy, cs, cs);
            ui.name("button", "delete " + name);
            if (gone) return 2;
            if (oc) return 0;
        }
        if (ui.hit(id, x, y, w1, h)) res = 1;
        ui.name("card", name, "", on);
        return res;
    }
    void scrollBar(float x, float y, float h, float& sc, float content) {
        float lim = tmax(0.0f, content - h);
        sc = clampf(sc, 0, lim);
        if (lim <= 0) return;
        float bh = tmax(24 * k, h * h / content), by = y + (h - bh) * sc / lim;
        ui.rect(x, y, 5 * k, h, PANEL2);
        bool o = ui.over(x - 4 * k, y, 12 * k, h);
        ui.mark("bar" + std::to_string((int)x), "area", "scroll bar", "", x - 4 * k, y, 12 * k, h);
        if (o && ui.in.pressed) ui.active = "bar" + std::to_string((int)x);
        bool held = ui.active == "bar" + std::to_string((int)x);
        if (held) sc = clampf((ui.in.y - y - bh * .5f) / (h - bh), 0, 1) * lim;
        ui.rect(x, by, 5 * k, bh, held ? MARK : o ? SOFT : RULE);
    }
    void left(float LW) {
        const float K = k, M = 14 * K;
        ui.noClip();
        ui.rect(0, 0, LW, (float)H, PANEL);
        ui.write(M, 36 * K, "ggscapes", TITLE, INK);
        static const char* const T[TAB_N] = { "Lands", "Skies", "Objects", "Styles", "Saved" };
        int t = ui.segments("tab", M, 52 * K, LW - 2 * M, 26 * K, T, TAB_N, tab);
        if (t >= 0) {
            tab = t;
            sure.clear();
        }
        float y0 = floorf(88 * K), h = H - y0, cw = floorf((LW - 2 * M - 14 * K) / 2), ch = floorf(cw * 166 / 288) + 21 * K, y = y0 - floorf(scroll[tab]) + 2 * K, top0 = y;
        if (ui.over(0, y0, LW, h)) scroll[tab] -= ui.in.wheel * 60 * K;
        ui.rect(0, y0 - K, LW, K, RULE);
        ui.clip(0, y0, LW, h);
        ui.region = 1;
        int col = 0;
        auto pos = [&](float& x) {
            x = M + col * (cw + 6 * K);
        };
        auto next = [&] {
            if (++col == 2) {
                col = 0;
                y += ch + 8 * K;
            }
        };
        auto done = [&] {
            if (col) {
                col = 0;
                y += ch + 8 * K;
            }
        };
        float x;
        if (tab == TAB_LANDS) {
            for (int i = 0; i < NGEN; i++) {
                int g = i == 0 ? 2 : i == 1 ? cityGen() : i < 4 ? i - 2 : i - 1; // what to start from comes first, then the city
                ui.heading(M, y, LW - 2 * M - 8 * K, GENS[g].name);
                y += 13 * K;
                if (GENS[g].about[0]) ui.wrap(M, y, LW - 2 * M - 10 * K, GENS[g].about, SMALL, SOFT, 14 * K);
                else y -= 8 * K;
                for (int p = 0; p < GENS[g].nPresets; p++) {
                    pos(x);
                    bool on = !s.kind && s.land.gen == g && s.land.preset == p;
                    if (card(landKey(g, p), x, y, cw, landKey(g, p), GENS[g].presets[p], on, false) == 1) {
                        Scene q = s;
                        q.kind = 0;
                        setLand(q, g, p, s.land.seed ? s.land.seed : 4242);
                        bool same = !s.kind && !s.baked && GENS[s.land.gen].hang == GENS[g].hang && !GENS[g].graph && !GENS[s.land.gen].graph && !isCity(g) && !isCity(s.land.gen);
                        if (isCity(g)) q.lay.mode = LAY_ENDLESS; // there is more of it than one tile
                        if (autoSky && isCity(g)) q.sky = citySky();
                        else if (autoSky && GENS[g].graph) q.sky = keepSky(worlds::skyOf(g, p));
                        else if (autoSky && s.sky.id >= SKY_FIRST_OWN) q.sky = skyDefault(0);
                        Cam c = cam;
                        show(q);
                        if (same) cam = c, reframe = false;
                        fileName.clear();
                        savedName.clear();
                    }
                    next();
                }
                done();
            }
        } else if (tab == TAB_SKIES) {
            for (int i = 0; i < SKY_COUNT; i++) {
                if (i == 0 || i == SKY_FIRST_OWN || i == SKY_FIRST_ORBS || i == SKY_FIRST_WEATHER || i == SKY_FIRST_SPACE) {
                    done();
                    ui.heading(M, y, LW - 2 * M - 8 * K, i == SKY_FIRST_SPACE ? "outer space" : i == SKY_FIRST_WEATHER ? "weather" : i == SKY_FIRST_ORBS ? "more suns and planets" : i ? "from the other projects" : "hangtown");
                    y += 5 * K;
                }
                pos(x);
                if (card(skyKey(i), x, y, cw, skyKey(i), skyName(i), s.sky.id == i, false) == 1) {
                    s.sky = keepSky(i);
                    autoSky = false;
                }
                next();
            }
            done();
            ui.heading(M, y, LW - 2 * M - 8 * K, "UniverseBox");
            y += 13 * K;
            ui.wrap(M, y, LW - 2 * M - 10 * K, "Real physics: air, sunlight, stars and the galaxy, from the ground up to deep space.", SMALL, SOFT, 14 * K);
            for (int i = 0; i < NUBX; i++) {
                pos(x);
                const int id = SKY_PIC + i;
                if (card(skyKey(id), x, y, cw, skyKey(id), g_pics[i].name, s.sky.id == id, false) == 1) s.sky = keepSky(id), autoSky = false;
                next();
            }
            done();
            ui.heading(M, y, LW - 2 * M - 8 * K, "set skies");
            y += 13 * K;
            ui.wrap(M, y, LW - 2 * M - 10 * K, "Drop any .hdr on the window to add it, or keep one of the skies above as a picture.", SMALL, SOFT, 14 * K);
            for (int i = NUBX; i < (int)g_pics.size(); i++) {
                pos(x);
                int id = SKY_PIC + i;
                if (!g_pics[i].bad && card(skyKey(id), x, y, cw, skyKey(id), g_pics[i].name, s.sky.id == id, false) == 1 && loadPic(i)) s.sky = keepSky(id), autoSky = false;
                if (!g_pics[i].bad) next();
            }
            done();
        } else if (tab == TAB_OBJECTS) {
            const float hw = LW - 2 * M - 8 * K;
            bool put = !s.kind && tool == T_PLACE; // then a card says what to put down
            y += 8 * K;
            if (ui.button("anew", M, y, hw, 26 * K, "New object", false, true)) newAsset();
            y += 32 * K;
            if (put) {
                y += 10 * K;
                ui.wrap(M, y, hw, "Click a card, then click the ground to put one down.", SMALL, SOFT, 14 * K);
                y -= 8 * K;
            }
            if (!mine.empty()) ui.heading(M, y, hw, "yours"), y += 5 * K;
            for (size_t i = 0; i < mine.size(); i++) {
                pos(x);
                std::string file = mineFile[i], key = mineKey(file), what = "asset:" + mine[i]->name;
                int c = card(key, x, y, cw, key, sure == key ? "again to delete" : mine[i]->name, put ? item == what : s.kind && s.asset && assetFile == file, true);
                next();
                if (c == 1) {
                    sure.clear();
                    if (put) item = what;
                    else openAsset(mine[i], file);
                }
                if (c == 2 && sure != key) sure = key;
                else if (c == 2) {
                    DeleteFileW(wide(g_dir + "assets\\" + file).c_str());
                    forgetThumb(key);
                    if (assetFile == file) assetFile.clear();
                    sure.clear();
                    scan();
                    break;
                }
            }
            done();
            ui.heading(M, y, hw, "grown from knobs");
            y += 13 * K;
            ui.wrap(M, y, hw, "Open one and change how it grows.", SMALL, SOFT, 14 * K);
            y -= 4 * K;
            for (const grow::Preset& p : grow::PRESETS) {
                for (auto& w : grow::WAVES)
                    if (!strcmp(w[0], p.name)) {
                        done();
                        ui.heading(M, y, hw, w[1]);
                        y += 5 * K;
                    }
                pos(x);
                std::string key = std::string("grown") + p.name, what = std::string("grown:") + p.name;
                if (card(key, x, y, cw, key, p.name, put ? item == what : s.kind && s.asset && s.asset->from == what && assetFile.empty(), false) == 1) {
                    if (put) item = what;
                    else if (!s.kind && tool == T_ROAD && (p.kind == grow::K_ROAD || p.kind == grow::K_LINE)) useStyle(grow::madeOf(p, roadStyleQ.seed)), endTouch();
                    else openGrown(p.name);
                }
                next();
            }
            done();
            static const char* const G[3] = { "shapes", "plants", "stones and things" };
            for (int g = 0; g < 3; g++) {
                ui.heading(M, y, hw, G[g]);
                y += 5 * K;
                for (int i = 0; i < plants::NINFO; i++) {
                    if (plants::INFO[i].group != g) continue;
                    pos(x);
                    std::string what = std::string("mesh:") + plants::INFO[i].mesh;
                    if (card(meshKey(i), x, y, cw, meshKey(i), plants::INFO[i].name, put ? item == what : s.kind && s.asset && s.asset->from == what && assetFile.empty(), false) == 1) {
                        if (put) item = what;
                        else if (AssetP a = assetFor(what, 0, 0)) openAsset(a, "");
                    }
                    next();
                }
                done();
            }
            ui.heading(M, y, hw, "hangtown");
            y += 5 * K;
            for (int i = 0; i < hangtown::O_COUNT; i++) {
                pos(x);
                std::string what = std::string("object:") + hangtown::object(i).name;
                if (card(objKey(i), x, y, cw, objKey(i), hangtown::object(i).name, put ? item == what : s.kind && !s.asset && s.obj == i, false) == 1) {
                    if (put) {
                        item = what;
                        next();
                        continue;
                    }
                    Scene q = s;
                    q.kind = 1;
                    q.asset.reset();
                    assetFile.clear();
                    setObject(q, i);
                    show(q);
                }
                next();
            }
            done();
        } else if (tab == TAB_STYLES) {
            y += 14 * K;
            ui.wrap(M, y, LW - 2 * M - 10 * K, "Turns whatever is on show into another style after it has grown. Its knobs are on the right.", SMALL, SOFT, 14 * K);
            y -= 4 * K;
            for (int i = 0; i < style::count(); i++) {
                const std::string nm = style::all()[i].name, key = styleCard(i);
                const char* head = i == 1 ? "games" : nm == "moles" ? "from the other projects" : nm == "low poly" ? "made of something else" : 0;
                if (head) {
                    done();
                    ui.heading(M, y, LW - 2 * M - 8 * K, head);
                    y += 5 * K;
                }
                pos(x);
                if (card(key, x, y, cw, key, nm, s.style.id == i, false) == 1) setStyle(i);
                next();
            }
            done();
        } else {
            y += 14 * K;
            if (saved.empty()) ui.wrap(M, y, LW - 2 * M - 10 * K, "Nothing here yet. Save keeps whatever is on show. A set piece is kept stone for stone, so it stays the same even when its generator changes.", BODY, SOFT, 17 * K);
            for (const Keep& kp : saved) {
                pos(x);
                int c = card(saveKey(kp.file), x, y, cw, saveKey(kp.file), sure == kp.file ? "again to delete" : kp.name, savedName == kp.file, true);
                if (c == 1) {
                    sure.clear();
                    open(kp.file);
                    break;
                }
                if (c == 2) {
                    if (sure != kp.file) {
                        sure = kp.file;
                        next();
                        continue;
                    }
                    DeleteFileW(wide(g_dir + "saved\\" + kp.file).c_str());
                    forgetThumb(saveKey(kp.file));
                    sure.clear();
                    scan();
                    break;
                }
                next();
            }
            done();
        }
        contentL = y - top0 + 12 * K;
        ui.noClip();
        ui.region = 0;
        ui.section.clear();
        scrollBar(LW - 9 * K, y0, h, scroll[tab], contentL);
        ui.rect(LW - K, 0, K, (float)H, INK);
    }
    SkyR keepSky(int id) const { // a new palette under the same sun and clouds
        SkyR q = skyDefault(id), had = skyDefault(s.sky.id);
        const bool comes = id >= SKY_FIRST_WEATHER && id < SKY_COUNT, left = s.sky.id >= SKY_FIRST_WEATHER && s.sky.id < SKY_COUNT; // these come with weather, and it goes when they go
        bool tuned_ = false;
        for (int i = 0; i < SK_N; i++) {
            if (isWeatherKnob(i) && s.sky.v[i] != had.v[i]) tuned_ = true;
            if (isAirKnob(i) && s.sky.v[i] != had.v[i]) q.v[i] = s.sky.v[i];
        }
        if (tuned_ && !comes) { // weather somebody made stays
            for (int i = 0; i < SK_N; i++)
                if (isWeatherKnob(i)) q.v[i] = s.sky.v[i];
            if (id < SKY_PIC && s.sky.id < SKY_PIC)
                for (int i : { (int)SK_CLOUD, (int)SK_LEVEL, (int)SK_WIND, (int)SK_WHERE, (int)SK_HAZE }) q.v[i] = s.sky.v[i];
            else q.v[SK_WIND] = s.sky.v[SK_WIND];
        }
        if (q.n) return q; // it comes with its own
        bool mine_ = s.sky.n && (s.sky.n != had.n || memcmp((const void*)s.sky.orb, (const void*)had.orb, sizeof had.orb)); // planets somebody put there stay
        if (mine_) {
            q.n = s.sky.n;
            memcpy((void*)q.orb, (const void*)s.sky.orb, sizeof q.orb);
            if (s.sky.id < SKY_PIC && id < SKY_PIC)
                for (int i : { (int)SK_AZ, (int)SK_EL, (int)SK_SIZE, (int)SK_POWER }) q.v[i] = s.sky.v[i];
        }
        if ((had.n && !mine_) || comes || left) return q;
        if (id < SKY_PIC && s.sky.id < SKY_PIC && (s.sky.id < SKY_FIRST_OWN) == (id < SKY_FIRST_OWN) && s.sky.v[SK_CLOUD] > 0 && q.v[SK_CLOUD] > 0)
            for (int i : { (int)SK_AZ, (int)SK_EL, (int)SK_WARM, (int)SK_CLOUD, (int)SK_LEVEL, (int)SK_WIND, (int)SK_WHERE, (int)SK_HAZE, (int)SK_SIZE, (int)SK_POWER }) q.v[i] = s.sky.v[i];
        return q;
    }
    void top(float x, float w1, float h) {
        const float K = k;
        ui.rect(x, 0, w1, h, PANEL);
        ui.rect(x, h - K, w1, K, INK);
        float bh = 26 * K, y = (h - bh) * .5f;
        static const char* const L[4] = { "Loop", "Endless", "Surface", "Set piece" };
        static const char* const Q[3] = { "Smooth", "Crisp", "Pixels" };
        bool tight = w1 < 604 * K; // no room for the button: the F key does the same
        if (!s.kind) {
            int m = ui.segments("mode", x + 10 * K, y, (tight ? 276 : 290) * K, bh, L, 4, s.lay.mode);
            if (m >= 0) {
                if (m == LAY_PIECE && s.lay.mode == LAY_LOOP) { // cut where you are looking
                    vec3 a = cam.aim();
                    float half = s.lay.size * .5f;
                    s.lay.cx = floorf(clampf(a.x - TILE * floorf(a.x / TILE), half, TILE - half));
                    s.lay.cz = floorf(clampf(a.z - TILE * floorf(a.z / TILE), half, TILE - half));
                }
                bool regrow = m == LAY_ENDLESS || s.lay.mode == LAY_ENDLESS || s.baked;
                s.lay.mode = m;
                Live* l = at(0, 0);
                std::shared_ptr<TileData> d = l ? l->d : std::shared_ptr<TileData>();
                if (regrow) {
                    changed();
                    dropAll();
                    reframe = true;
                }
                sel.on = false;
                cam = camFor(s, d.get());
            }
        } else
            ui.write(x + 12 * K, ui.mid(0, h, HEAD), s.asset ? s.asset->name : hangtown::object(s.obj).name, HEAD, INK, 0, 280 * K);
        int q = ui.segments("look", x + w1 - (tight ? 200 : 298) * K, y, 190 * K, bh, Q, 3, look);
        if (q >= 0) look = q;
        if (!tight && ui.button("frame", x + w1 - 100 * K, y, 90 * K, bh, "Frame it")) frameIt();
    }
    void frameIt() {
        Live* l = s.lay.mode == LAY_ENDLESS && !s.kind ? at(cam.tx, cam.tz) : at(0, 0);
        frameOn(l ? l->d.get() : 0);
    }
    void status(float x, float y, float w1, float h) {
        ui.rect(x, y, w1, h, PANEL);
        ui.rect(x, y, w1, k, INK);
        Live* l = s.kind || s.lay.mode != LAY_ENDLESS ? at(0, 0) : at(cam.tx, cam.tz);
        char a[300] = "growing", b[200];
        if (l && !s.kind && GENS[s.land.gen].graph) snprintf(a, sizeof a, "%d things   ground from %.1f to %.1f m%s", (int)l->d->parts.size(), l->d->lo, l->d->hi, l->version != version ? "   growing" : "");
        else if (l && !s.kind) snprintf(a, sizeof a, "%d buildings   %d roads   %d trees   %d things%s", l->d->nBuild, l->d->nRoad, l->d->nTree, (int)l->d->parts.size(), l->version != version ? "   growing" : "");
        if (l && s.kind) {
            vec3 lo, hi;
            objectBox(*l->see, lo, hi);
            u32 n = 0;
            for (const Part& p : l->see->parts) n += lib().m[p.mesh].count / 3;
            snprintf(a, sizeof a, "%.1f x %.1f x %.1f m   %u triangles   %d parts", hi.x - lo.x, hi.y - lo.y, hi.z - lo.z, n, (int)l->d->parts.size());
        }
        if (!s.kind && s.lay.mode == LAY_ENDLESS) snprintf(a + strlen(a), sizeof a - strlen(a), "   tile %d, %d", cam.tx, cam.tz);
        ui.write(x + 12 * k, ui.mid(y, h, BODY), a, BODY, INK, 0, w1 - 330 * k);
        snprintf(b, sizeof b, "%u drawn   %.1f M triangles   %.1f ms on the card   %.0f fps", r.drawnInst, r.drawnTris / 1e6, r.gpuMs[4], fps);
        ui.write(x + w1 - 12 * k, ui.mid(y, h, BODY), b, BODY, SOFT, 2);
    }
    void right(float x0, float RW) {
        const float K = k, M = 14 * K, w1 = RW - 2 * M - 6 * K;
        ui.noClip();
        ui.rect(x0, 0, RW, (float)H, PANEL);
        bool own = s.kind && s.asset;
        float x = x0 + M, foot = (own ? 105 : 136) * K, h = H - foot, y = -floorf(scrollR), top0 = y;
        if (ui.over(x0, 0, RW, h)) scrollR -= ui.in.wheel * 60 * K;
        ui.clip(x0, 0, RW, h);
        ui.region = 2;
        bool re = false;
        if (s.kind) {
            y += 10 * K;
            if (ui.button("toLand", x, y, w1, 24 * K, "Back to the land")) backToLand();
            y += 24 * K;
        }
        if (own && s.kind)
            shapeRows(x, y, w1);
        else if (s.kind) {
            const hangtown::ObjDef& d = hangtown::object(s.obj);
            ui.heading(x, y, w1, d.name);
            y += 13 * K;
            ui.wrap(x, y, w1, d.about, SMALL, SOFT, 14 * K);
            seedRow(x, y, w1, s.objSeed, re);
            for (int i = 0; i < d.n; i++) re |= ui.slider(std::string("o") + d.p[i].name, x, y, w1, d.p[i].name, s.objV[i], d.p[i].lo, d.p[i].hi, d.p[i].step, d.def[i]);
            bool was = s.objHang;
            if (ui.toggle("hangs", x, y, w1, "hangs", s.objHang)) {
                re = true;
                reframe = true;
            }
            (void)was;
            ui.toggle("grid", x, y, w1, "grid in meters", grid);
            blockRows(x, y, w1);
            y += 6 * K;
            bool apart = ui.button("apart", x, y, w1, 24 * K, "Take it apart and change it");
            y += 29 * K;
            bool putIt = ui.button("putit", x, y, w1, 24 * K, "Put it into the land");
            y += 30 * K;
            if (apart || putIt) {
                auto a = std::make_shared<Asset>(assetFromObject(s.obj, s.objSeed, s.objV));
                if (apart) {
                    openAsset(a, "");
                    re = false;
                } else {
                    tuned = a;
                    item = "tuned:" + a->name;
                    backToLand();
                    tool = T_PLACE;
                }
            }
        } else if (s.graph && node >= 0 && node < (int)s.graph->n.size() && nodes && !s.baked)
            nodePanel(x, y, w1);
        else {
            const GenDef& g = GENS[s.land.gen];
            toolRows(x, y, w1);
            ui.heading(x, y, w1, g.graph && !worlds::isStart(s.land.gen) ? std::string(g.name) + ", " + g.presets[s.land.preset] : g.presets[s.land.preset]);
            if (s.baked) {
                y += 14 * K;
                ui.wrap(x, y, w1, "This piece is set: it is drawn from the file, stone for stone, not grown. Growing it again gives you the knobs back.", BODY, SOFT, 17 * K);
                if (ui.button("regrow", x, y - 6 * K, w1, 26 * K, "Grow it again")) re = true;
                y += 28 * K;
                blockRows(x, y, w1);
            } else {
                seedRow(x, y, w1, s.land.seed, re);
                blockRows(x, y, w1);
                layoutRows(x, y, w1);
                if (s.graph) worldRows(x, y, w1);
                else {
                    y += 4 * K;
                    if (ui.button("asnodes", x, y, w1, 24 * K, "Open as nodes")) {
                        asNodes();
                        return;
                    }
                    y += 28 * K;
                }
                float def[MAXP];
                if (g.preset) g.preset(s.land.preset, def);
                for (int i = 0; i < g.nPar; i++) {
                    if (g.par[i].group) ui.heading(x, y, w1, g.par[i].group);
                    re |= ui.slider(std::string("k") + g.par[i].name, x, y, w1, g.par[i].name, s.land.v[i], g.par[i].lo, g.par[i].hi, g.par[i].step, def[i]);
                }
            }
            if (s.edits) {
                int put = 0, gone = 0;
                for (auto& t : s.edits->t) put += (int)t.second->put.size(), gone += (int)t.second->gone.size();
                ui.heading(x, y, w1, "done by hand");
                char b[120];
                int nr = (int)s.edits->roads.size();
                snprintf(b, sizeof b, "%d put down, %d taken away, %d road%s, ground on %d tiles", put, gone, nr, nr == 1 ? "" : "s", (int)s.edits->t.size());
                ui.write(x, y + 13 * K, b, SMALL, SOFT);
                y += 20 * K;
                if (ui.button("noedits", x, y, w1, 24 * K, "Undo everything done by hand") && !we) {
                    s.edits.reset();
                    road = roadDot = -1;
                    sel.on = false;
                    for (auto& l : live) l->stale = true;
                }
                y += 28 * K;
            }
        }
        if (s.style.id) styleRows(x, y, w1);
        else pictureRows(x, y, w1);
        ui.heading(x, y, w1, "sky");
        ui.write(x, y + 14 * K, skyName(s.sky.id), BODY, SOFT);
        y += 22 * K;
        bool pic = s.sky.id >= SKY_PIC;
        const bool uni = isUbx(s.sky.id);
        SkyR sd = skyDefault(s.sky.id);
        if (uni) universeRows(x, y, w1, sd);
        static const char* const WHERE[5] = { "by itself", "below", "above", "both", "none" };
        for (int i : { (int)SK_AZ, (int)SK_EL, (int)SK_SIZE, (int)SK_POWER, (int)SK_NIGHT, (int)SK_WARM, (int)SK_CLOUD, (int)SK_KIND, (int)SK_LEVEL, (int)SK_THICK, (int)SK_WIND, (int)SK_WHERE, (int)SK_HAZE, (int)SK_POS }) {
            if (i == SK_THICK && s.sky.v[SK_KIND] != CLOUD_PUFFS && s.sky.v[SK_KIND] != CLOUD_TOWERS) continue;
            if (i == SK_POS && s.sky.id != SKY_DRIFT) continue;
            if (pic && i != SK_AZ && i != SK_EL && i != SK_HAZE && i != SK_POWER) continue;
            if (uni && (i == SK_AZ || (i == SK_HAZE && !ubxAir(s.sky.u)))) continue;
            float lo = skyLo(i), hi = skyHi(i), st = i == SK_SIZE ? .1f : i == SK_POWER || i == SK_NIGHT || i == SK_WARM || i == SK_CLOUD || i == SK_POS ? .01f : i == SK_WIND ? .1f : i == SK_EL || i == SK_AZ ? .5f : 1;
            const char* nm = SKY_KNOB[i];
            if (pic && i == SK_AZ) nm = "turn";
            if (pic && i == SK_EL) {
                nm = "exposure";
                lo = -20;
                hi = 20;
            }
            ui.slider(std::string("s") + SKY_KNOB[i], x, y, w1, nm, s.sky.v[i], lo, hi, st, sd.v[i], i == SK_WHERE ? WHERE : i == SK_KIND ? CLOUDS_ : 0);
        }
        weatherRows(x, y, w1, sd);
        skyRows(x, y, w1);
        orbRows(x, y, w1);
        y += 6 * K;
        if ((!pic || uni) && ui.button("keep", x, y, w1, 24 * K, "Keep as a set sky")) exportSky(true);
        if (!pic || uni) y += 34 * K;
        ui.heading(x, y, w1, "cubemap");
        y += 14 * K;
        static const char* const SIZES[4] = { "256", "512", "1024", "2048" };
        static const char* const KINDS[3] = { "Six sides", "Cross", ".dds, HDR" };
        int pick = ui.segments("cubesize", x, y, w1, 24 * K, SIZES, 4, cubeSize);
        if (pick >= 0) cubeSize = pick;
        y += 30 * K;
        pick = ui.segments("cubeas", x, y, w1, 24 * K, KINDS, 3, cubeAs);
        if (pick >= 0) cubeAs = pick;
        y += 28 * K;
        if (!s.kind) ui.toggle("cubeland", x, y, w1, "with the land, from where you are", cubeLand);
        ui.toggle("cubeflip", x, y, w1, "flipped, for Unity and three.js", cubeFlipped);
        y += 6 * K;
        contentR = y - top0 + 10 * K;
        ui.noClip();
        ui.region = 0;
        ui.section.clear();
        scrollBar(x0 + RW - 9 * K, 0, h, scrollR, contentR);
        // what to do with it
        ui.rect(x0, h, RW, foot, PANEL);
        ui.rect(x0, h, RW, K, RULE);
        float bw = (RW - 2 * M - 6 * K) / 2, by = h + 9 * K, bh = 26 * K;
        if (!own) {
            std::string nm = fileName;
            if (ui.field("fname", x, by, bw * 2 + 6 * K, bh, nm, "a name to save it under")) fileName = cleanName(nm);
            by += bh + 5 * K;
        }
        if (ui.button("save", x, by, bw, bh, "Save", false, true)) save();
        if (ui.button("glb", x + bw + 6 * K, by, bw, bh, "Export model")) exportModel();
        by += bh + 5 * K;
        if (s.kind) {
            if (ui.button("esky", x, by, bw * 2 + 6 * K, bh, "Export sky")) exportSky(false);
        } else {
            if (ui.button("esky", x, by, bw, bh, "Export sky")) exportSky(false);
            if (ui.button("maps", x + bw + 6 * K, by, bw, bh, "Height maps")) exportMaps();
        }
        by += bh + 5 * K;
        if (ui.button("cube", x, by, bw * 2 + 6 * K, bh, "Export cubemap")) exportCube();
        ui.rect(x0, 0, K, (float)H, INK);
        if (re) changed();
    }
    void universeRows(float x, float& y, float w1, const SkyR& sd) {
        const float K = k;
        const SkyR was = s.sky;
        y += 9 * K;
        ui.wrap(x, y, w1, ubxDone() ? "worked out by UniverseBox" : "sharpening...", SMALL, SOFT, 14 * K);
        for (int i = 0; i < UX_N; i++) {
            const UbxKnob& q = UBX_KNOB[i];
            float* u = s.sky.u;
            const bool planet = u[UX_ALT] < 8.99f, air = planet && u[UX_AIR] >= .005f;
            if (!planet && i > UX_ALT && i <= UX_GROUND) continue; // nothing left of it out there
            if (!air && (i == UX_HUE || i == UX_DUST || i == UX_GLOW)) continue;
            if (q.group) ui.heading(x, y, w1, q.group);
            char b[60];
            const float m = powf(10, u[UX_ALT]);
            if (!planet) snprintf(b, sizeof b, "out in space");
            else if (m < 1000) snprintf(b, sizeof b, "%.0f m", m);
            else snprintf(b, sizeof b, m < 10000 ? "%.1f km" : "%.0f km", m / 1000);
            ui.slider(std::string("ux") + q.name, x, y, w1, q.name, u[i], q.lo, q.hi, q.step, sd.u[i], 0, i == UX_ALT ? b : 0);
        }
        y += 4 * K;
        if (ui.button("uxseed", x, y, w1, 24 * K, "Other stars")) s.sky.u[UX_SEED] = (float)(1 + newSeed() % 999);
        y += 30 * K;
        ui.heading(x, y, w1, "how it is shown");
        if (memcmp(was.u, s.sky.u, sizeof was.u)) autoSky = false;
    }
    void weatherRows(float x, float& y, float w1, const SkyR& sd) {
        const float K = k;
        const int across = 3;
        const float gap = 5 * K, bw = (w1 - gap * (across - 1)) / across, bh = 23 * K;
        const SkyR was = s.sky;
        ui.heading(x, y, w1, "weather");
        y += 13 * K;
        for (int i = 0; i < NWEATHER; i++) {
            SkyR q = s.sky;
            setWeather(q, i);
            const bool on = !memcmp(q.v, s.sky.v, sizeof q.v);
            if (ui.button(std::string("w") + WEATHERS[i].name, x + i % across * (bw + gap), y + i / across * (bh + gap), bw, bh, WEATHERS[i].name, on)) s.sky = q;
        }
        y += (NWEATHER + across - 1) / across * (bh + gap) + 4 * K;
        for (int i : { (int)SK_GLOOM, (int)SK_FALL, (int)SK_MUCH, (int)SK_FOG, (int)SK_FOGH, (int)SK_BOLT, (int)SK_WET, (int)SK_LIES, (int)SK_BOW, (int)SK_AURORA }) {
            if (i == SK_MUCH && s.sky.v[SK_FALL] < .5f) continue; // nothing to have much of
            if (i == SK_FOGH && s.sky.v[SK_FOG] < .005f) continue;
            ui.slider(std::string("s") + SKY_KNOB[i], x, y, w1, SKY_KNOB[i], s.sky.v[i], skyLo(i), skyHi(i), i == SK_FALL || i == SK_FOGH ? 1 : .01f, sd.v[i], i == SK_FALL ? FALLS : 0);
        }
        ui.heading(x, y, w1, "far away in space");
        y += 8 * K;
        for (int i : { (int)SK_NEBULA, (int)SK_NEBHUE, (int)SK_METEORS, (int)SK_GALAXY, (int)SK_SHINE })
            if (i != SK_NEBHUE || s.sky.v[SK_NEBULA] > .005f) ui.slider(std::string("s") + SKY_KNOB[i], x, y, w1, SKY_KNOB[i], s.sky.v[i], skyLo(i), skyHi(i), .01f, sd.v[i]);
        if (!s.kind) {
            ui.heading(x, y, w1, "in the air");
            y += 8 * K;
            for (int i : { (int)SK_PLANES, (int)SK_BALLOONS, (int)SK_BIRDS, (int)SK_FLYH }) ui.slider(std::string("s") + SKY_KNOB[i], x, y, w1, SKY_KNOB[i], s.sky.v[i], skyLo(i), skyHi(i), 1, sd.v[i]);
        }
        if (memcmp(was.v, s.sky.v, sizeof was.v)) autoSky = false;
    }
    void seedRow(float x, float& y, float w1, u32& seed, bool& re) {
        const float K = k;
        y += 4 * K;
        bool ed = ui.editing == "seed", o = ui.over(x, y, w1 * .56f, 26 * K);
        if (ed) {
            for (int c : ui.in.chars) {
                if (c == 8 && !ui.text.empty()) ui.text.pop_back();
                if (c >= '0' && c <= '9' && ui.text.size() < 9) ui.text += (char)c;
                if (c == 13) {
                    if (!ui.text.empty()) seed = (u32)strtoul(ui.text.c_str(), 0, 10);
                    re = true;
                }
                if (c == 13 || c == 27) {
                    ui.editing.clear();
                    break;
                }
            }
            if (ui.in.pressed && !o) ui.editing.clear();
        } else if (o && ui.in.pressed) {
            ui.editing = "seed";
            ui.text.clear();
        }
        ed = ui.editing == "seed";
        ui.seen = ui.seen || ed;
        ui.mark("seed", "text", "seed", std::to_string(seed), x, y, w1 * .56f, 26 * K);
        ui.rect(x, y, w1 * .56f, 26 * K, WHITE);
        ui.frame(x, y, w1 * .56f, 26 * K, K, ed ? MARK : o ? SOFT : RULE);
        ui.write(x + 8 * K, ui.mid(y, 26 * K, BODY), "seed " + (ed ? ui.text + "_" : std::to_string(seed)), BODY, INK);
        if (ui.button("newseed", x + w1 * .56f + 6 * K, y, w1 * .44f - 6 * K, 26 * K, "New seed")) {
            seed = newSeed();
            re = true;
        }
        y += 34 * K;
    }
    float blockWas = 0, lastBlock = 2; // what the tiles were put in, and what V switches on
    u32 styleWas = 0;
    void setBlocks(float b) {
        s.lay.block = b;
        if (b > 0) lastBlock = b;
    }
    void setStyle(int i) {
        const float had = style::all()[s.style.id].block, b = style::all()[i].block;
        s.style = style::def(i);
        if (b > 0) setBlocks(b);
        else if (had > 0 && s.lay.block == had) setBlocks(0); // the blocks came with the style that goes
    }
    void styleRows(float x, float& y, float w1) {
        const float K = k;
        const style::Def& d = style::all()[s.style.id];
        const StyleR def = style::def(s.style.id);
        ui.heading(x, y, w1, d.name);
        y += 13 * K;
        ui.wrap(x, y, w1, d.about, SMALL, SOFT, 14 * K);
        const float bw = floorf((w1 - 6 * K) / 2);
        if (ui.button("stylereset", x, y - 6 * K, bw, 24 * K, "Reset knobs")) s.style = def;
        if (ui.button("styleoff", x + bw + 6 * K, y - 6 * K, w1 - bw - 6 * K, 24 * K, "Style off")) return setStyle(0);
        y += 24 * K;
        for (int i = 0; i < ST_N; i++) {
            const style::KnobS& q = style::knob(i);
            if (q.group) ui.heading(x, y, w1, q.group);
            ui.slider(std::string("st") + q.name, x, y, w1, q.name, s.style.v[i], q.lo, q.hi, q.step, def.v[i], q.words);
        }
    }
    void pictureRows(float x, float& y, float w1) { // looks.h
        const float K = k, bh = 24 * K, gap = 4 * K;
        pictureY = y + floorf(scrollR);
        ui.heading(x, y, w1, "picture");
        y += 5 * K;
        static const char* const N[2] = { "Before", "After" };
        const int q = ui.segments("lookon", x, y, w1, bh, N, 2, lk.on);
        if (q >= 0) lk.on = q == 1;
        y += bh + 8 * K;
        if (lk.on) {
            const Looks def = Looks::def();
            if (ui.button("curve", x, y, w1, bh, std::string("Curve: ") + CURVES[lk.curve], curveList)) curveList = !curveList;
            y += bh + gap;
            if (curveList) {
                const float bw = floorf((w1 - gap) / 2);
                for (int i = 0; i < CURVE_N; i++)
                    if (ui.button("curve" + std::to_string(i), x + (i & 1) * (bw + gap), y + i / 2 * (bh + gap), i & 1 ? w1 - bw - gap : bw, bh, CURVES[i], i == lk.curve)) lk.curve = i;
                y += (CURVE_N + 1) / 2 * (bh + gap) + gap;
            }
            for (int i = 0; i < LK_N; i++) ui.slider(std::string("lk") + LOOK_KNOBS[i].key, x, y, w1, LOOK_KNOBS[i].name, lk.v[i], LOOK_KNOBS[i].lo, LOOK_KNOBS[i].hi, LOOK_KNOBS[i].step, def.v[i]);
            ui.toggle("lktaa", x, y, w1, "smooth edges over time", lk.taa);
            char b[120];
            snprintf(b, sizeof b, "shadows %.1f   scene %.1f   effects %.1f ms", r.gpuMs[0], r.gpuMs[1], r.gpuMs[2]);
            ui.write(x, y + 12 * K, b, SMALL, SOFT);
            y += 20 * K;
            if (ui.button("lkreset", x, y, w1, bh, "Reset picture")) lk = def;
            y += bh + 8 * K;
        }
        if (!ui.in.down && (lk.on != lkWas.on || lk.taa != lkWas.taa || lk.curve != lkWas.curve || memcmp(lk.v, lkWas.v, sizeof lk.v))) lkWas = lk, saveCfg();
    }
    void blockRows(float x, float& y, float w1) {
        const float K = k;
        static const char* const N[5] = { "Off", "1 m", "2 m", "4 m", "8 m" };
        static const float M[5] = { 0, 1, 2, 4, 8 };
        int now = 0;
        for (int i = 1; i < 5; i++)
            if (s.lay.block == M[i]) now = i;
        ui.heading(x, y, w1, "voxels");
        y += 5 * K;
        const int q = ui.segments("blocks", x, y, w1, 25 * K, N, 5, now);
        if (q >= 0) setBlocks(M[q]);
        y += 31 * K;
        if (s.lay.block <= 0) return;
        if (ui.button("evox", x, y, w1, 24 * K, "Export .vox for MagicaVoxel")) exportVox();
        y += 32 * K;
    }
    static u32 newSeed() {
        LARGE_INTEGER c;
        QueryPerformanceCounter(&c);
        return 1 + hash2((int)c.LowPart, (int)c.HighPart, 77) % 999999;
    }
    void layoutRows(float x, float& y, float w1) {
        const float K = k;
        Layout& l = s.lay;
        if (l.mode == LAY_SURFACE) {
            ui.heading(x, y, w1, "surface");
            y += 5 * K;
            static const char* const S[3] = { "Cylinder", "Sphere", "Torus" };
            int q = ui.segments("shape", x, y, w1, 25 * K, S, 3, l.shape);
            if (q >= 0) {
                l.shape = q;
                if (q == SURF_TORUS) l.wraps = tmax(l.wraps, 2); // one tile makes a ring too tight for the houses
                cam = camFor(s, 0);
            }
            y += 31 * K;
            float wr = (float)l.wraps;
            if (ui.slider("wraps", x, y, w1, "tiles around", wr, 1, 4, 1, 1)) {
                l.wraps = (int)wr;
                cam = camFor(s, 0);
            }
            if (l.shape != SURF_TORUS && ui.toggle("inside", x, y, w1, "on the inside", l.inside)) {
                if (l.inside) l.wraps = tmax(l.wraps, 2);
                cam = camFor(s, 0);
            }
            char b[80];
            float rho = TILE * l.wraps / (2 * PI);
            snprintf(b, sizeof b, "radius %.0f m%s", rho, l.shape == SURF_TORUS ? " and 0.7 of that" : "");
            ui.write(x, y + 14 * K, b, SMALL, SOFT);
            y += 20 * K;
        } else if (l.mode == LAY_PIECE) {
            ui.heading(x, y, w1, "piece");
            y += 5 * K;
            static const char* const S[2] = { "Square", "Round" };
            int q = ui.segments("cut", x, y, w1, 25 * K, S, 2, l.round);
            if (q >= 0) l.round = q == 1;
            y += 31 * K;
            // where on the tile it is cut from
            float ms = w1, sc = ms / TILE;
            Live* lv = at(0, 0);
            ui.rect(x, y, ms, ms, LAND);
            if (lv && !lv->d->h.empty()) {
                const TileData& d = *lv->d;
                const int N = 64;
                for (int j = 0; j < N; j++)
                    for (int i = 0; i < N; i++) {
                        int c = (j * 4 + 2) * GW + i * 4 + 2;
                        float town = d.town[c], wood = d.wood[c], road = d.road[c];
                        Col a = road < 4.5f ? INK : town > .5f ? hex(0xD9A98A) : wood > .5f ? hex(0x8FB08A) : LAND;
                        if (GENS[s.land.gen].graph) a = !d.roof.empty() && d.roof[c] < d.h[c] + 1 ? INK : d.h[c] < d.water && d.see <= 0 ? WATER : Ui::col(unCol(d.gpu[c].color));
                        float xa = floorf(x + i * ms / N), xb = floorf(x + (i + 1) * ms / N), ya = floorf(y + j * ms / N), yb = floorf(y + (j + 1) * ms / N);
                        if (a.r != LAND.r) ui.quad(xa, ya, xb, yb, 0, 0, 0, 0, 0, a, 1);
                    }
            }
            float hs = l.size * .5f * sc;
            ui.mark("map", "area", "map of the tile: drag to where the piece is cut from", "", x, y, ms, ms);
            if (ui.over(x, y, ms, ms) && ui.in.pressed) ui.active = "map";
            if (ui.active == "map" && ui.in.down) {
                l.cx = floorf(clampf((ui.in.x - x) / sc, l.size * .5f, TILE - l.size * .5f));
                l.cz = floorf(clampf((ui.in.y - y) / sc, l.size * .5f, TILE - l.size * .5f));
                recenter();
            }
            ui.frame(x, y, ms, ms, K, SOFT);
            if (l.round)
                for (int i = 0; i < 40; i++) {
                    float a = 2 * PI * i / 40, b = 2 * PI * (i + 1) / 40, px = x + l.cx * sc, py = y + l.cz * sc;
                    if (py + hs < ui.cy1 && py - hs > ui.cy0) ui.line(px + cosf(a) * hs, py + sinf(a) * hs, px + cosf(b) * hs, py + sinf(b) * hs, 2 * K, MARK);
                }
            else
                ui.frame(x + l.cx * sc - hs, y + l.cz * sc - hs, hs * 2, hs * 2, 2 * K, MARK);
            y += ms + 8 * K;
            bool m = ui.slider("psize", x, y, w1, "size, m", l.size, 16, 512, 1, 128);
            float a = l.size * .5f;
            m |= ui.slider("px", x, y, w1, "east", l.cx, 0, TILE, 1, 256);
            m |= ui.slider("pz", x, y, w1, "south", l.cz, 0, TILE, 1, 256);
            l.cx = clampf(l.cx, a, TILE - a);
            l.cz = clampf(l.cz, a, TILE - a);
            if (m) recenter();
            ui.slider("pthick", x, y, w1, "earth under it, m", l.thick, 0, 200, 1, 14);
        }
        if (l.mode != LAY_PIECE) ui.toggle("edges", x, y, w1, "show tile edges", edges);
    }
    void recenter() {
        cam = camAt(V(s.lay.cx, cam.aim().y, s.lay.cz), cam.yaw, cam.pitch, cam.dist);
    }
    void size(int w1, int h1, float scale) {
        W = w1;
        H = h1;
        if (scale != k || ui.font.px.empty()) {
            k = scale;
            ui.k = k;
            ui.font.build(k);
            r.setFont(ui.font.W, ui.font.H, ui.font.px.data());
        }
    }
    void target() {
        int tw = vpW, th = vpH;
        if (look == LOOK_SMOOTH && !(f.lk.on && f.lk.taa)) { // smoothed over time it does not have to be drawn four times as large
            tw *= 2;
            th *= 2;
        } else if (look == LOOK_PIXELS) {
            int d = tmax(1, (int)(vpH / 360.0f + .5f));
            tw = (vpW + d - 1) / d;
            th = (vpH + d - 1) / d;
        }
        r.sizeTarget(r.view, tw, th);
    }
};
#include "editor.h"
#include "roadtool.h"
#include "flight.h"
static App A;
#include "ai.h"

static void screenshot() {
    folder("exports");
    std::string n = freeName("exports", "picture", ".png");
    const u8* b = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, A.look == LOOK_PIXELS);
    std::vector<u8> rgb((size_t)A.W * A.H * 3);
    for (size_t i = 0; i < (size_t)A.W * A.H; i++)
        for (int c = 0; c < 3; c++) rgb[i * 3 + c] = b[i * 4 + c];
    A.say(savePng(g_dir + "exports\\" + n + ".png", A.W, A.H, 3, 8, rgb.data(), A.W * 3) ? "wrote exports\\" + n + ".png" : "could not write to the exports folder");
}
// One frame of everything, with the hands of the person or those of an AI. Gives the interface, ready to be drawn
static int g_hold; // 0 nothing, 1 left, 2 right, 3 middle
static const std::vector<UiV>& frame(const Input& real, float dx, float dy, float dt, bool mid, bool onWindow, bool cards) {
    static std::vector<UiV> all;
    A.time += dt;
    A.noteT -= dt;
    if (A.outState == 2) {
        A.outState = 0;
        A.say(A.outNote);
    }
    const bool mine = g_ai.page(real);
    g_ai.tick(real, dt);
    const bool pic = A.note == "shot";
    if (pic) A.note.clear();
    Input in = real;
    if (g_hands.on) {
        in = g_hands.in;
        dx = g_hands.dx, dy = g_hands.dy;
        mid = g_hands.mid;
        onWindow = true;
    } else {
        if (mine) { // what the page took is not for what lies under it
            in.x = in.y = -1e5f, in.wheel = 0, dx = dy = 0;
            in.down = in.pressed = in.released = in.dbl = in.rdown = in.rpressed = mid = false;
        }
        if (g_ai.typing()) in.chars.clear(), in.keys.clear();
    }
    A.keys(in);
    A.ui.begin(in);
    A.draw();
    const bool inside = !A.ui.captured && onWindow && !(mine && !g_hands.on);
    const bool tooled = A.useTool(in, inside, dt);
    if (in.pressed && inside) {
        if (!tooled) g_hold = 1;
        A.ui.editing.clear();
    }
    if (in.rpressed && inside) g_hold = 2;
    if (mid && inside && !g_hold) g_hold = 3;
    if ((g_hold == 1 && !in.down) || (g_hold == 2 && !in.rdown) || (g_hold == 3 && !mid)) g_hold = 0;
    if (!inside) in.wheel = 0;
    if (g_focus || g_hands.on) A.move(in, g_hold == 1, g_hold == 2, g_hold == 3, dx, dy, dt, !A.ui.editing.empty() || A.pop.on || (g_ai.typing() && !g_hands.on));
    if (cards) A.thumbs();
    A.target();
    A.build(A.vpW / (float)A.vpH, A.r.view.h ? A.r.view.h : 900);
    A.commit();
    if (pic) screenshot();
    g_ai.pointer();
    all = A.ui.v;
    all.insert(all.end(), g_ai.P.v.begin(), g_ai.P.v.end());
    return all;
}

// ---- the self-test: no window, nothing on the desktop. What it finds goes to test_results\.
static int g_bad;
#define CHECK(ok, ...)                      \
    do {                                    \
        bool ok_ = (ok);                    \
        char t_[600];                       \
        snprintf(t_, sizeof t_, __VA_ARGS__); \
        LOG("%s %s", ok_ ? "ok  " : "FAIL", t_); \
        if (!ok_) g_bad++;                  \
    } while (0)

static void settle() {
    for (int i = 0; i < 4000; i++) {
        A.build(A.vpW / (float)A.vpH, A.r.view.h ? A.r.view.h : 900);
        if (A.settled() && i > 6) break;
        Sleep(10);
    }
}
static void shot(const char* name, bool panels) {
    A.panels = panels;
    memset((void*)&A.ui.in, 0, offsetof(Input, chars));
    A.ui.in.x = A.ui.in.y = -100;
    A.r.sizeWindow(A.W, A.H);
    for (int i = 0; i < 2; i++) {
        A.ui.begin(A.ui.in);
        A.draw();
        A.target();
        settle();
    }
    const u8* p = A.r.grab(&A.f, A.ui.v, A.vpX, A.vpY, A.vpW, A.vpH, A.look == LOOK_PIXELS);
    std::vector<u8> rgb((size_t)A.W * A.H * 3);
    for (size_t i = 0; i < (size_t)A.W * A.H; i++)
        for (int c = 0; c < 3; c++) rgb[i * 3 + c] = p[i * 4 + c];
    savePng(g_dir + "test_results\\" + name + ".png", A.W, A.H, 3, 8, rgb.data(), A.W * 3);
    LOG("shot %s: %u drawn, %.2f M triangles", name, A.r.drawnInst, A.r.drawnTris / 1e6);
}
static void allThumbs(int tab) {
    A.tab = tab;
    for (int i = 0, rest = 0; i < 20000 && rest < 12; i++) { // the worker also rests a moment between two pictures
        A.thumbs();
        rest = A.w.idle() && i > 60 ? rest + 1 : 0;
        Sleep(5);
    }
}
static u32 le32(const std::vector<u8>& b, size_t at) { return b[at] | b[at + 1] << 8 | b[at + 2] << 16 | (u32)b[at + 3] << 24; }
static bool glbOk(const std::vector<u8>& b) {
    if (b.size() < 20 || le32(b, 0) != 0x46546C67 || le32(b, 8) != b.size()) return false;
    size_t j = le32(b, 12), bin = 20 + j;
    if (bin + 8 > b.size() || bin + 8 + le32(b, bin) != b.size()) return false;
    int depth = 0;
    bool str = false;
    for (size_t i = 20; i < bin; i++) {
        char c = (char)b[i];
        if (c == '"') str = !str;
        if (str) continue;
        if (c == '{' || c == '[') depth++;
        if (c == '}' || c == ']') depth--;
        if (depth < 0) return false;
    }
    std::string js(b.begin() + 20, b.begin() + bin);
    return !depth && !str && js.find("nan") == std::string::npos && js.find("inf") == std::string::npos;
}
static void checks() {
    TileData a, b, c;
    double t0 = now_();
    for (int p = 0; p < 10; p++) {
        GENS[0].make(recipeOf(0, p, 4242 + p), false, 0, 0, a);
        LOG("  %s: %d buildings, %d roads, %d trees, %d things", GENS[0].presets[p], a.nBuild, a.nRoad, a.nTree, (int)a.parts.size());
    }
    LOG("  growing a tile takes %.0f ms", (now_() - t0) * 100);
#ifdef HAVE_ORIG
    int diff = 0, things = 0;
    for (int p = 0; p < 10; p++) {
        std::unique_ptr<orig::Land> o(new orig::Land);
        o->generate(900 + p, p);
        std::unique_ptr<hangtown::Land> l(new hangtown::Land);
        Recipe q = recipeOf(0, p, 900 + p);
        hangtown::knobs(q.v, p, *l);
        l->keepClear = o->start;
        l->generate(900 + p, p);
        if (l->things.size() != o->things.size()) diff += 1000000;
        for (size_t i = 0; i < tmin(l->things.size(), o->things.size()); i++) {
            const hangtown::Thing& x = l->things[i];
            const orig::Thing& y = o->things[i];
            things++;
            if (x.mesh != y.mesh || x.mat != y.mat || memcmp(&x.p, &y.p, 12) || x.yaw != y.yaw || x.pitch != y.pitch || memcmp(&x.s, &y.s, 12) || memcmp(&x.tint, &y.tint, 12) || x.seed != y.seed || x.flip != y.flip) diff++;
        }
        for (int z = 0; z < 256; z++)
            for (int x = 0; x < 256; x++)
                if (l->h[l->I(x, z)] != o->h[z * 256 + x] || l->road[l->I(x, z)] != o->road[z * 256 + x]) diff++;
    }
    CHECK(!diff, "all ten districts are hangtown's own, bit for bit: %d things compared, %d differ", things, diff);
#else
    LOG("  (not compared with the game's own generator: its source was not there)");
#endif
    if (FILE* f = fopen("obj\\bryce_ref.txt", "r")) { // heights the game itself gave, kept from when its generator was brought over
        int ox = 0, oz = 0, n = 0, off = 0;
        float x, z, h, far_ = 0;
        const grounds::Ground& gr = grounds::ALL[grounds::find("bryce")];
        if (fscanf(f, "%d %d", &ox, &oz) != 2) off++;
        while (fscanf(f, "%f %f %f", &x, &z, &h) == 3) {
            float d = fabsf(gr.f(x, z, gr.seed) - h);
            far_ = tmax(far_, d);
            off += d > 0;
            n++;
        }
        fclose(f);
        CHECK(n > 5000 && !off && ox == grounds::BRYCE_X && oz == grounds::BRYCE_Z, "Bryce's ground is the game's own: %d heights compared, %d differ, %.4f m at most", n, off, far_);
    }
    // the same recipe twice; and the standing one is the hanging one turned over
    Recipe q = recipeOf(0, 4, 77), q2 = recipeOf(1, 4, 77);
    GENS[0].make(q, false, 0, 0, a);
    GENS[0].make(q, false, 0, 0, b);
    CHECK(a.hash() == b.hash(), "the same seed grows the same place");
    GENS[1].make(q2, false, 0, 0, b);
    float worst = 0;
    for (int z = 0; z < GW; z++)
        for (int x = 0; x < GW; x++) worst = tmax(worst, fabsf(b.h[z * GW + x] - (64 - a.h[(GN - z) * GW + x])));
    CHECK(worst < 1e-4f && a.nBuild == b.nBuild && a.nRoad == b.nRoad, "standing has the same hills and %d buildings as hanging", b.nBuild);
    int deep = 0, checked = 0;
    for (const Part& p : b.parts) { // trees and cars stand on the ground, the right way up
        const std::string& n = lib().m[p.mesh].name;
        if (n != "car" && n != "lamp" && n != "van" && n != "bench") continue;
        checked++;
        if (partXf(p).y.y < .5f || fabsf(p.p.y - b.ground(p.p.x, p.p.z)) > .6f) deep++;
    }
    CHECK(checked > 100 && !deep, "%d cars, vans, lamps and benches stand on the ground, %d do not", checked, deep);
    // a loop closes
    worst = 0;
    for (int i = 0; i < GW; i++) worst = tmax(worst, tmax(fabsf(a.h[i * GW] - a.h[i * GW + GN]), fabsf(a.h[i] - a.h[GN * GW + i])));
    CHECK(worst == 0, "a loop tile meets itself exactly");
    // endless tiles meet their neighbors
    for (int g = 0; g < 2; g++) {
        float gapH = 0, gapR = 0;
        int over = 0, same = 0, n = 0;
        for (int p = 0; p < 10; p += 3) {
            Recipe e = recipeOf(g, p, 31 + p);
            GENS[g].make(e, true, 5, -3, a);
            GENS[g].make(e, true, 6, -3, b);
            GENS[g].make(e, true, 5, -2, c);
            for (int i = 0; i < GW; i++) {
                gapH = tmax(gapH, tmax(fabsf(a.h[i * GW + GN] - b.h[i * GW]), fabsf(a.h[GN * GW + i] - c.h[i])));
                float r0 = a.road[i * GW + GN], r1 = b.road[i * GW], r2 = a.road[GN * GW + i], r3 = c.road[i];
                if (tmin(r0, r1) < 4) gapR = tmax(gapR, fabsf(r0 - r1));
                if (tmin(r2, r3) < 4) gapR = tmax(gapR, fabsf(r2 - r3));
            }
            if (a.hash() == b.hash()) same++;
            for (const Part& t : a.parts) {
                n++;
                const std::string& nm = lib().m[t.mesh].name;
                if (nm != "block" && nm != "lanterns" && nm != "wire" && nm != "laundry" && nm != "catwalk_rail") continue;
                Xf m = partXf(t);
                const MeshDef& d = lib().m[t.mesh];
                bool out = false;
                for (u32 i = 0; i < d.count && !out; i++) {
                    const Vtx& v = lib().v[d.first + i];
                    vec3 w = mul(m, V(v.p[0], v.p[1], v.p[2]));
                    out = w.x < -1 || w.z < -1 || w.x > TILE + 1 || w.z > TILE + 1;
                }
                over += out;
            }
        }
        CHECK(gapH < .002f && gapR < .3f && !same, "%s: endless neighbors meet, largest step %.4f m, roads within %.2f m, no two alike", GENS[g].name, gapH, gapR);
        CHECK(!over, "%s: of %d things none reaches over a border (%d do)", GENS[g].name, n, over);
    }
    // saved pieces
    folder("test_results");
    std::string path = g_dir + "test_results\\piece.scape", nm;
    Scene s = firstScene(), s2;
    s.land = recipeOf(1, 1, 555);
    s.land.v[3] = 1.37f;
    s.lay.mode = LAY_PIECE;
    s.lay.cx = 200;
    s.lay.cz = 300;
    s.lay.size = 90;
    s.lay.round = true;
    s.sky = skyDefault(5);
    growScene(s, 0, 0, a);
    bool ok = saveScape(path, "a piece", s, &a) && loadScape(path, nm, s2, b);
    Cut cut = cutOf(s.lay);
    int bad = 0, kept = 0;
    size_t j = 0;
    for (const Part& p : a.parts)
        if (cut.has(p.ax, p.az, p.ar * .8f)) {
            kept++;
            if (j >= b.parts.size() || memcmp((const void*)&p, (const void*)&b.parts[j++], sizeof(Part))) bad++;
        }
    for (int z = 0; z < GW; z++)
        for (int x = 0; x < GW; x++)
            if (cut.has(x * GCELL, z * GCELL, 0) && memcmp(&a.gpu[z * GW + x], &b.gpu[z * GW + x], sizeof(GroundV))) bad++;
    CHECK(ok && !bad && kept > 20 && j == b.parts.size() && nm == "a piece" && !memcmp(&s.land, &s2.land, sizeof s.land) && s2.sky.id == 5 && s2.baked, "a set piece comes back exactly: %d things, %d wrong", kept, bad);
    std::vector<u8> file;
    load_(path, file);
    file.resize(file.size() * 2 / 3);
    save_(path, file.data(), file.size());
    CHECK(!loadScape(path, nm, s2, b), "a damaged file is refused");
    // models
    u32 tris = 0;
    Cut none = cutOf(Layout());
    GENS[1].make(recipeOf(1, 1, 5), false, 0, 0, a);
    std::vector<u8> g = buildGlb(a, none, Surface::flat(), 1, 0, 0, 1024, &tris);
    save_(g_dir + "test_results\\land.glb", g.data(), g.size());
    CHECK(glbOk(g) && tris > 100000, "a whole tile as .glb: %.1f MB, %u triangles", g.size() / 1048576.0, tris);
    g = buildGlb(a, cut, Surface::flat(), 1, 14, 0, 512, &tris);
    save_(g_dir + "test_results\\piece.glb", g.data(), g.size());
    CHECK(glbOk(g) && tris > 1000, "a round piece as .glb: %.1f MB, %u triangles", g.size() / 1048576.0, tris);
    Layout ls;
    ls.mode = LAY_SURFACE;
    g = buildGlb(a, none, Surface::of(ls, a.base, a.hang), 1, 0, 0, 1024, &tris);
    CHECK(glbOk(g), "a sphere as .glb: %.1f MB, %u triangles", g.size() / 1048576.0, tris);
    int badObj = 0;
    for (int o = 0; o < hangtown::O_COUNT; o++)
        for (int h = 0; h < 2; h++) {
            hangtown::makeObject(o, 7, hangtown::object(o).def, h != 0, a);
            vec3 lo, hi;
            objectBox(a, lo, hi);
            g = buildGlb(a, none, Surface::flat(), 1, 0, 0, 64, &tris);
            float gap = h ? 64 - hi.y : lo.y;
            if (a.parts.empty() || !glbOk(g) || !(len(hi - lo) > .1f)) {
                badObj++;
                LOG("  bad object: %s", hangtown::object(o).name);
            }
            if (!h) LOG("  %-18s %5.1f x %5.1f x %5.1f m, %6u triangles, starts %.2f m off the ground", hangtown::object(o).name, hi.x - lo.x, hi.y - lo.y, hi.z - lo.z, tris, gap);
        }
    CHECK(!badObj, "%d objects, hanging and standing, all make a model", hangtown::O_COUNT);
    // pictures of skies there and back
    std::vector<float> px(64 * 32 * 3), back;
    for (size_t i = 0; i < px.size(); i++) px[i] = powf(2, (float)(i % 23) - 8) * (1 + (i % 7) * .1f);
    int w, h;
    ok = saveHdr(g_dir + "test_results\\t.hdr", 64, 32, px.data()) && loadHdr(g_dir + "test_results\\t.hdr", w, h, back) && w == 64 && h == 32;
    float err = 0;
    for (size_t i = 0; ok && i < px.size(); i += 3) {
        float m = tmax(px[i], tmax(px[i + 1], px[i + 2]));
        for (int c1 = 0; c1 < 3; c1++) err = tmax(err, fabsf(px[i + c1] - back[i + c1]) / m);
    }
    CHECK(ok && err < .01f, "an .hdr comes back within %.2f%%", err * 100);
}
#include "edittest.h"
#include "roadtest.h"
#include "wiretest.h"
#include "machtest.h"
#include "orbtest.h"
#include "airtest.h"
#include "linktest.h"
#include "roundtest.h"
#include "voxtest.h"
#include "ubxtest.h"
#include "wavetest.h"
#include "deeptest.h"
#include "floratest.h"
#include "spacetest.h"
#include "workstest.h"
#include "wondertest.h"
#include "looktest.h"
#include "cowtowntest.h"
#include "earthtest.h"
#include "styletest.h"
#include "nodetest.h"
#include "aitest.h"
// Do the six sides close, and does looking up a direction give what lies there?
static void cubeTest() {
    A.look = LOOK_SMOOTH;
    int pics = (int)g_pics.size();
    for (int t = 0; t < 5; t++) { // the sky, a set sky, the city from below, a node world, an endless one
        Scene q = firstScene();
        if (t == 1) {
            if (!pics) continue;
            q.sky = skyDefault(SKY_PIC + pics - 1);
        }
        if (t == 2) q.land = recipeOf(0, 4, 4242);
        if (t >= 3) {
            setLand(q, 2, t == 3 ? 4 : 2, 0);
            q.sky = skyDefault(worlds::skyOf(2, t == 3 ? 4 : 2));
        }
        if (t == 4) q.lay.mode = LAY_ENDLESS;
        static const char* const NAME[5] = { "sky", "picture", "city", "island", "endless" };
        A.show(q);
        A.dropAll();
        settle();
        settle();
        if (t >= 2) A.cam.p = t == 2 ? V(256, 30, 256) : A.cam.aim() + V(0, 25, 0);
        settle();
        u32 before = (u32)A.f.tiles.size();
        double t0 = now_();
        Cube c;
        bool ok = A.drawCube(512, t >= 2, c);
        CHECK(ok && A.f.tiles.size() == before && A.cubeSide < 0, "cubemap, %s: six sides in %.2f s", NAME[t], now_() - t0);
        if (!ok) continue;
        const int n = c.n;
        double over = 0, along = 0;
        int cnt = 0;
        for (int s = 0; s < 6; s++)
            for (int e = 0; e < 4; e++)
                for (int i = 4; i < n - 4; i++) {
                    float w = (i + .5f) * 2 / n - 1, out = 1 + 1.0f / n, in = 1 - 1.0f / n, in2 = 1 - 3.0f / n;
                    auto px = [&](float o1) {
                        int s2;
                        float a, b;
                        cubeAt(cubeDir(s, e < 2 ? (e ? o1 : -o1) : w, e < 2 ? w : (e == 3 ? o1 : -o1)), s2, a, b);
                        int x = tmax(0, tmin(n - 1, (int)((a + 1) * .5f * n))), y = tmax(0, tmin(n - 1, (int)((1 - b) * .5f * n)));
                        return &c.px[s2][((size_t)y * n + x) * 3];
                    };
                    const u8 *p0 = px(out), *p1 = px(in), *p2 = px(in2);
                    for (int k = 0; k < 3; k++) over += abs(p0[k] - p1[k]), along += abs(p1[k] - p2[k]), cnt++;
                }
        over /= cnt;
        along /= cnt;
        CHECK(over < along * 1.35 + .6, "  the sides meet: %.2f of 255 over an edge, %.2f from one point to the next beside it", over, along);
        if (t < 2) { // the same sky as the panorama, direction for direction
            std::vector<float> rgb;
            A.skyPicture(2048, 1024, rgb);
            double err = 0, wrong = 0;
            u32 r = 77;
            const int M = 20000;
            for (int i = 0; i < M; i++) {
                vec3 d = norm(V(rnd01(r) * 2 - 1, rnd01(r) * 2 - 1, rnd01(r) * 2 - 1));
                auto diff = [&](vec3 g) {
                    int s;
                    float a, b;
                    cubeAt(g, s, a, b);
                    const float* p = &c.light[s][((size_t)tmin(n - 1, (int)((1 - b) * .5f * n)) * n + tmin(n - 1, (int)((a + 1) * .5f * n))) * 3];
                    int x = (int)((atan2f(d.x, -d.z) / (2 * PI) + .5f) * 2048) & 2047, y = tmin(1023, (int)(acosf(clampf(d.y, -1, 1)) / PI * 1024));
                    const float* h = &rgb[((size_t)y * 2048 + x) * 3];
                    float e = 0;
                    for (int k = 0; k < 3; k++) e += fabsf(powf(clampf(p[k], 0, 1), .4545f) - powf(clampf(h[k], 0, 1), .4545f)) / 3;
                    return e;
                };
                err += diff(d) / M;
                wrong += diff(V(-d.x, d.y, d.z)) / M;
            }
            float top = 0;
            for (auto& l : c.light)
                for (float v : l) top = tmax(top, v);
            CHECK(err < .02 && wrong > err * 3 && top > 5, "  and show what the panorama shows: off by %.4f, %.4f if it were mirrored, sun %.1f", err, wrong, top);
        }
        Cube m = c;
        cubeFlip(m);
        u32 rf = 5;
        int bad = 0;
        for (int i = 0; i < 5000; i++) { // a flipped one holds at (-x y z) what the other has at (x y z)
            vec3 d = V(rnd01(rf) * 2 - 1, rnd01(rf) * 2 - 1, rnd01(rf) * 2 - 1);
            const u8* p[2];
            for (int j = 0; j < 2; j++) {
                int s;
                float a, b;
                cubeAt(V(j ? -d.x : d.x, d.y, d.z), s, a, b);
                p[j] = &(j ? m : c).px[s][((size_t)tmin(n - 1, (int)((1 - b) * .5f * n)) * n + tmin(n - 1, (int)((a + 1) * .5f * n))) * 3];
            }
            bad += abs(p[0][0] - p[1][0]) + abs(p[0][1] - p[1][1]) + abs(p[0][2] - p[1][2]) > 0;
        }
        CHECK(bad < 25, "  flipped, east is west: %d of 5000 differ", bad); // right on the line between two points it may land on either
        if (t == 2) {
            c = m; // to look at with signs that can be read
            Cube big;
            double t1 = now_();
            bool fine = A.drawCube(2048, true, big);
            CHECK(fine && big.px[5].size() == (size_t)2048 * 2048 * 3, "  2048 wide in %.2f s", now_() - t1);
        }
        std::vector<u8> x = cubeCross(c);
        savePng(g_dir + "test_results\\cube_" + NAME[t] + ".png", n * 4, n * 3, 3, 8, x.data(), n * 12);
        if (t) continue;
        std::vector<u8> d = cubeDds(c);
        size_t want = 148;
        for (int m = n; m; m /= 2) want += (size_t)m * m * 8 * 6;
        u16 h0 = (u16)(d[148] | d[149] << 8);
        CHECK(d.size() == want && le32(d, 4) == 124 && le32(d, 28) == 10 && le32(d, 84) == 0x30315844 && le32(d, 112) == 0xFE00 && le32(d, 128) == 10 && fabsf(fromHalf(h0) - c.light[0][0]) < .01f, "  .dds: %.1f MB, every size down to one point", d.size() / 1048576.0);
        for (int as = 0; as < 3; as++) { // through the button's own path
            A.cubeAs = as;
            A.cubeSize = 0;
            A.cubeLand = false;
            A.exportCube();
            if (A.out.joinable()) A.out.join();
            CHECK(A.outState == 2 && !A.outNote.compare(0, 5, "wrote"), "  %s", A.outNote.c_str());
            A.outState = 0;
        }
        A.cubeAs = CUBE_SIDES;
        A.cubeSize = 2;
        A.cubeLand = true;
        for (const std::string& f1 : list(g_dir + "exports\\" + App::skyName(q.sky.id) + " cube*")) DeleteFileW(wide(g_dir + "exports\\" + f1).c_str());
    }
}
static LONG CALLBACK crashed(EXCEPTION_POINTERS* e) { // where it was: to be looked up in obj\test.map
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) return EXCEPTION_CONTINUE_SEARCH;
    static bool once;
    if (once) return EXCEPTION_CONTINUE_SEARCH;
    once = true;
    const u8* base = (const u8*)GetModuleHandleW(0);
    void* at[24] = {};
    const int n = RtlCaptureStackBackTrace(0, 24, at, 0);
    LOG("CRASHED at %llx, address %llx; exe + %llx", (unsigned long long)e->ExceptionRecord->ExceptionAddress, (unsigned long long)e->ExceptionRecord->ExceptionInformation[1], (unsigned long long)((const u8*)e->ExceptionRecord->ExceptionAddress - base));
    for (int i = 0; i < n; i++) LOG("  exe + %llx", (unsigned long long)((const u8*)at[i] - base));
    return EXCEPTION_CONTINUE_SEARCH;
}
static int selfTest(HINSTANCE hi, const std::string& what) {
    AddVectoredExceptionHandler(1, crashed);
    folder("test_results");
    auto has = [&](const char* w) { return what.find(w) != std::string::npos; };
    if (has("check")) checks();
    if (has("graphs")) {
        nodeChecks();
        worldChecks();
        editChecks();
    }
    if (has("grown")) growChecks();
    A.start();
    A.r.init(0, hi, true);
    A.size(1600, 900, 1);
    A.vpX = A.vpY = 0;
    A.vpW = 1600;
    A.vpH = 900;
    A.w.start(4);
    if (has("lands"))
        for (int g = 0; g < 2; g++)
            for (int p = 0; p < 10; p += has("all") ? 1 : 3) {
                Scene s = firstScene();
                s.land = recipeOf(g, p, 4242 + p);
                s.sky = skyDefault(p < 9 ? (p == 8 ? 6 : p) : 8);
                A.show(s);
                shot(("land_" + std::string(g ? "stand_" : "hang_") + std::to_string(p)).c_str(), false);
            }
    if (has("street"))
        for (int g = 0; g < 2; g++) {
            Scene s = firstScene();
            s.land = recipeOf(g, 1, 4242);
            A.show(s);
            settle();
            const TileData& d = *A.at(0, 0)->d;
            int n = 0;
            for (const Part& p : d.parts)
                if (lib().m[p.mesh].name == "van" && n < 2) {
                    vec3 f = dirFrom(p.yaw, 0), q = p.p - f * 9 + V(0, g ? 2.2f : -2.2f, 0);
                    A.cam = camAt(q + f * 8, p.yaw + .12f, 0, 8);
                    shot(("street_" + std::string(g ? "stand_" : "hang_") + std::to_string(n++)).c_str(), false);
                }
        }
    if (has("layouts")) {
        Scene s = firstScene();
        s.land = recipeOf(1, 6, 4242);
        s.lay.mode = LAY_ENDLESS;
        A.edges = true;
        A.show(s);
        A.cam = camAt(V(512, 10, 512), .7f, -.5f, 420);
        shot("endless_edges", false);
        A.edges = false;
        s.land.gen = 0;
        A.show(s);
        shot("endless_hang", false);
        for (int sh = 0; sh < 3; sh++)
            for (int q = 0; q < 4; q++) {
                s = firstScene();
                s.land = recipeOf(q & 1, 6, 4242);
                s.lay.mode = LAY_SURFACE;
                s.lay.shape = sh;
                s.lay.inside = (q & 2) != 0;
                s.lay.wraps = (q & 2) || sh == SURF_TORUS ? 2 : 1;
                s.sky = skyDefault(q & 1 ? 0 : 4);
                if (sh == SURF_TORUS && (q & 2)) continue;
                A.show(s);
                static const char* const SN[3] = { "cylinder", "sphere", "torus" };
                shot((std::string(SN[sh]) + (q & 2 ? "_in" : "_out") + (q & 1 ? "_stand" : "_hang")).c_str(), false);
            }
        for (int q = 0; q < 2; q++) {
            s = firstScene();
            s.land = recipeOf(q, q ? 1 : 4, 4242);
            s.lay.mode = LAY_PIECE;
            s.lay.round = q != 0;
            A.show(s);
            shot(q ? "piece_stand" : "piece_hang", false);
        }
    }
    if (has("objects"))
        for (int o = 0; o < hangtown::O_COUNT; o++) {
            if (!has("all") && o > 3 && o != hangtown::O_ISLE && o != hangtown::O_CRANE && o != hangtown::O_LANTERNS) continue;
            Scene s = firstScene();
            s.kind = 1;
            setObject(s, o);
            A.show(s);
            settle();
            shot(("object_" + std::to_string(o)).c_str(), false);
        }
    if (has("skies"))
        for (int i = 0; i < SKY_COUNT; i += has("all") ? 1 : 4) {
            Scene s = firstScene();
            s.land = recipeOf(1, 2, 4242);
            s.sky = skyDefault(i);
            A.show(s);
            A.cam = camAt(V(256, 60, 256), .2f, .08f, 60);
            shot(("sky_" + std::to_string(i)).c_str(), false);
        }
    if (has("ui")) {
        A.scan();
        Scene s = firstScene();
        A.show(s);
        for (int t = 0; t < TAB_N; t++) allThumbs(t);
        CHECK(A.cell.size() < App::CARDS, "room for %d cards, %d of them taken", (int)App::CARDS, (int)A.cell.size());
        A.tab = TAB_LANDS;
        shot("ui_lands", true);
        A.scroll[TAB_LANDS] = 2200;
        shot("ui_city", true);
        A.scroll[TAB_LANDS] = 0;
        A.scrollR = 1e6f;
        shot("ui_cubemap", true);
        A.scrollR = 0;
        A.tab = TAB_SKIES;
        s.land = recipeOf(1, 1, 4242);
        s.lay.mode = LAY_SURFACE;
        A.show(s);
        shot("ui_skies", true);
        A.tab = TAB_OBJECTS;
        s.kind = 1;
        A.show(s);
        shot("ui_objects", true);
        A.scroll[TAB_OBJECTS] = 1200;
        A.scrollR = 0;
        A.tab = TAB_OBJECTS;
        s.kind = 0;
        s.lay.mode = LAY_PIECE;
        A.show(s);
        A.size(1920, 1080, 1.25f);
        shot("ui_piece", true);
        A.scrollR = 400;
        A.size(1100, 640, 1);
        A.look = LOOK_PIXELS;
        shot("ui_small", true);
        A.look = LOOK_SMOOTH;
        A.size(1600, 900, 1);
    }
    if (has("files")) {
        Scene s = firstScene();
        s.land = recipeOf(1, 1, 4242);
        A.show(s);
        settle();
        std::vector<float> rgb;
        A.skyPicture(1024, 512, rgb);
        float top = 0, low = 1e9f;
        for (float v : rgb) {
            top = tmax(top, v);
            low = tmin(low, v);
        }
        CHECK(top > 5 && low >= 0, "the sky as light: sun %.1f, darkest %.3f", top, low);
        saveHdr(g_dir + "test_results\\sky.hdr", 1024, 512, rgb.data());
        std::vector<u8> px(rgb.size());
        for (size_t i = 0; i < rgb.size(); i++) px[i] = (u8)(powf(clampf(rgb[i], 0, 1), 1 / 2.2f) * 255);
        savePng(g_dir + "test_results\\sky.png", 1024, 512, 3, 8, px.data(), 1024 * 3);
        Picture p;
        p.file = "test";
        p.name = "test";
        p.w = 1024;
        p.h = 512;
        p.rgb = rgb;
        readSky(p.w, p.h, p.rgb, p.pal, p.yaw, p.pitch);
        CHECK(fabsf(p.yaw * 180 / PI - 25.1f) < 2 && fabsf(p.pitch * 180 / PI - 5.2f) < 2, "a picture's sun is found where it was put: %.1f, %.1f", p.yaw * 180 / PI, p.pitch * 180 / PI);
        p.ready = true;
        g_pics.push_back(p);
        s.sky = skyDefault(SKY_PIC + (int)g_pics.size() - 1);
        s.sky.v[SK_HAZE] = 560;
        A.show(s);
        shot("picture_sky", false);
        cubeTest();
    }
    if (has("cube") && !has("files")) cubeTest();
    if (has("grown") && !has("quick")) {
        growSheets();
        growEditor();
    }
    if (has("roads")) roadTest();
    if (has("wires")) wireTest();
    if (has("machines")) machTest();
    if (has("orbs")) orbTest();
    if (has("air")) airTest();
    if (has("links")) linkTest();
    if (has("circles")) roundTest();
    if (has("voxels")) voxTest();
    if (has("universe")) ubxTest();
    if (has("waves")) waveTest();
    if (has("deep")) deepTest(has("models"), has("scenes"), has("rules"), has("walls"));
    if (has("flora")) floraTest(has("models"), has("scenes"), has("rules"));
    if (has("space")) spaceTest(has("models"), has("scenes"), has("rules"));
    if (has("works")) worksTest(has("models"), has("scenes"), has("rules"));
    if (has("wonder")) wonderTest(has("models"), has("scenes"), has("rules"), has("lowhalf") ? 0 : has("highhalf") ? 1 : has("newest") ? 2 : -1);
    if (has("bores")) boreTest();
    if (has("marvel")) marvelTest();
    if (has("home")) homeTest();
    if (has("look")) lookTest(has("lookat"), has("curves"), has("parts"), has("moving"));
    if (has("cowtown")) cowtownTest(has("models"), has("scenes"), has("rules"));
    if (has("earth")) earthTest(has("models"), has("scenes"), has("rules"));
    if (has("style")) styleTest(has("scenes"), has("rules"), has("ui"));
    if (has("nodes")) nodeTest(has("scenes"), has("rules"));
    if (has("tracks")) trackTest();
    if (has("editor")) editorTest();
    if (has("worlds")) worldSheets();
    if (has("robot")) aiTest(has("reads"));
    CHECK(!g_vkErrors, "validation errors: %d", g_vkErrors);
    A.w.stop();
    LOG("%s", g_bad ? "THERE ARE FAILURES" : "ALL GOOD");
    return g_bad;
}

// ---- the window
static HWND g_wnd;
static Input g_in;
static bool g_sized = true;
static float g_dx, g_dy;
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_SIZE: g_sized = true; return 0;
    case WM_ACTIVATE:
        g_focus = LOWORD(wp) != WA_INACTIVE;
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* i = (MINMAXINFO*)lp;
        i->ptMinTrackSize.x = tmin((int)(1116 * A.k), GetSystemMetrics(SM_CXSCREEN));
        i->ptMinTrackSize.y = tmin((int)(680 * A.k), GetSystemMetrics(SM_CYSCREEN));
        return 0;
    }
    case WM_DPICHANGED: {
        RECT* r = (RECT*)lp;
        SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        g_sized = true;
        return 0;
    }
    case WM_MOUSEMOVE: {
        float x = (float)GET_X_LPARAM(lp), y = (float)GET_Y_LPARAM(lp);
        g_dx += x - g_in.x;
        g_dy += y - g_in.y;
        g_in.x = x;
        g_in.y = y;
        return 0;
    }
    case WM_LBUTTONDBLCLK: g_in.dbl = true;
    case WM_LBUTTONDOWN:
        g_in.down = g_in.pressed = true;
        SetCapture(h);
        return 0;
    case WM_LBUTTONUP:
        g_in.down = false;
        g_in.released = true;
        if (!g_in.rdown) ReleaseCapture();
        return 0;
    case WM_RBUTTONDOWN:
        g_in.rdown = g_in.rpressed = true;
        SetCapture(h);
        return 0;
    case WM_RBUTTONUP:
        g_in.rdown = false;
        if (!g_in.down) ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        if ((HWND)lp != h) g_hold = 0;
        return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / 120.0f; return 0;
    case WM_CHAR:
        if (wp == 22 && (g_ai.typing() || !A.ui.editing.empty())) // Ctrl+V
            for (char c : fromClipboard(h)) g_in.chars.push_back((u8)c);
        else g_in.chars.push_back((int)wp);
        return 0;
    case AI_KNOCK:
        if (!g_ai.port) g_ai.asking = true, g_ai.greeted = false;
        return 0;
    case WM_DROPFILES: {
        HDROP d = (HDROP)wp;
        wchar_t p[2048];
        UINT n = DragQueryFileW(d, 0xffffffff, 0, 0);
        for (UINT i = 0; i < n; i++)
            if (DragQueryFileW(d, i, p, 2048)) A.dropFile(utf8(p));
        DragFinish(d);
        return 0;
    }
    case WM_KEYDOWN:
        if ((lp & 0x40000000) && wp != 'Z' && wp != 'Y' && wp != VK_OEM_4 && wp != VK_OEM_6 && (wp < VK_LEFT || wp > VK_DOWN)) return 0;
        if (wp == VK_F12) A.note = "shot";
        g_in.keys.push_back((int)wp);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    wchar_t me[MAX_PATH];
    GetModuleFileNameW(0, me, MAX_PATH);
    g_dir = utf8(me);
    g_dir.resize(g_dir.find_last_of('\\') + 1);
    std::string args = cmd ? cmd : "";
    if (args.find("--mcp") != std::string::npos) ExitProcess(aiBridge(GetStdHandle(STD_INPUT_HANDLE), GetStdHandle(STD_OUTPUT_HANDLE)));
    hangtown::addMeshes();
    plants::addMeshes();
    grow::open();
    worlds::addAll();
    fw::add();
    size_t ta = args.find("--test");
    if (ta != std::string::npos) {
        g_test = true;
        folder("test_results");
        g_log = open_(g_dir + "test_results\\ggscapes.log", "w");
        int bad = selfTest(hi, args.substr(ta + 6));
        if (g_log) fclose(g_log);
        g_log = 0;
        ExitProcess(bad ? 1 : 0);
    }
    bool validate = args.find("--validate") != std::string::npos;
    if (validate) g_log = open_(g_dir + "ggscapes.log", "w");
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc = {};
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = proc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    wc.lpszClassName = L"ggscapes";
    RegisterClassW(&wc);
    A.start();
    float dpi = GetDpiForSystem() / 96.0f;
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int ww = tmin((int)(1600 * dpi), (int)(wa.right - wa.left)), wh = tmin((int)(940 * dpi), (int)(wa.bottom - wa.top));
    g_wnd = CreateWindowExW(WS_EX_ACCEPTFILES, L"ggscapes", L"ggscapes", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - ww) / 2, wa.top + (wa.bottom - wa.top - wh) / 2, ww, wh, 0, 0, hi, 0);
    if (!g_wnd) fatal("Could not open a window");
    A.r.init(g_wnd, hi, validate);
    ShowWindow(g_wnd, SW_SHOW);
    A.scan();
    A.lk = A.lkWas = Looks::def();
    A.loadWires();
    g_ai.wnd = g_wnd;
    if (A.aic.serve || args.find("--ai") != std::string::npos) g_ai.serve(true);
    A.w.start(tmax(1, tmin(3, (int)std::thread::hardware_concurrency() / 4)));
    double last = now_(), fpsT = last;
    int frames = 0;
    for (;;) {
        g_in.pressed = g_in.released = g_in.rpressed = g_in.dbl = false;
        g_in.wheel = 0;
        g_in.chars.clear();
        g_in.keys.clear();
        g_dx = g_dy = 0;
        MSG m;
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) goto quit;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (g_sized || A.r.dirty) {
            RECT rc;
            GetClientRect(g_wnd, &rc);
            if (rc.right < 16 || rc.bottom < 16 || !A.r.makeSwap()) {
                if (IsIconic(g_wnd) && g_ai.wanted()) ShowWindow(g_wnd, SW_SHOWNOACTIVATE); // what an AI does is done in sight
                Sleep(60);
                continue;
            }
            g_sized = false;
            float sc = tmax(1.0f, floorf(GetDpiForWindow(g_wnd) / 96.0f * 4 + .5f) / 4);
            A.size(A.r.W, A.r.H, sc);
        }
        double t = now_();
        float dt = tmin((float)(t - last), .1f);
        last = t;
        if (++frames && t - fpsT > .5) {
            A.fps = (float)(frames / (t - fpsT));
            frames = 0;
            fpsT = t;
        }
        g_in.ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        g_in.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        POINT cp;
        const bool onWindow = GetCursorPos(&cp) && WindowFromPoint(cp) == g_wnd;
        A.r.draw(&A.f, frame(g_in, g_dx, g_dy, dt, g_focus && (GetAsyncKeyState(VK_MBUTTON) & 0x8000), onWindow, true), A.vpX, A.vpY, A.vpW, A.vpH, A.look == LOOK_PIXELS);
        if (!g_focus && !g_ai.wanted()) Sleep(60);
    }
quit:
    g_ai.quit();
    A.w.stop();
    if (A.out.joinable()) A.out.join();
    vkDeviceWaitIdle(A.r.dev);
    if (g_log) {
        LOG("validation errors: %d", g_vkErrors);
        fclose(g_log);
        g_log = 0;
    }
    ExitProcess(0);
}
