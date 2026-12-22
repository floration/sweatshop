// logic.h - the rules: the grid, light, pushing, and a solver. Shared by the game, verify.cpp and forge.cpp.
#pragma once
#include "base.h"
#include <unordered_set>
#include <unordered_map>
#include <algorithm>

// pieces slide on ice; lilies are only open (walkable) while light crosses them
enum Terr : u8 { T_WATER, T_GROUND, T_WALL, T_BRIDGE, T_TREE, T_ICE, T_LILY };
enum ObjT : u8 { O_NONE, O_EMIT, O_TARGET, O_CRATE, O_MIRROR, O_SPLIT, O_PRISM, O_FILTER, O_TURN, O_GATE, O_SHELL };
// colours are bit sets: red 1, green 2, blue 4
enum { C_R = 1, C_G = 2, C_B = 4, C_W = 7 };
static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };   // north east south west; north is -y (away from the camera)

struct Obj { u8 type, ori, col, pad; };   // ori: emitter direction, or 0 = '/' 1 = '\' for mirrors, or which pair a shell belongs to
static inline bool movable(u8 t) { return t == O_CRATE || t == O_MIRROR || t == O_SPLIT || t == O_PRISM || t == O_FILTER || t == O_SHELL; }
static inline int reflect(int d, int ori) { return ori == 0 ? (d ^ 1) : (3 - d); }

static const int MAXW = 64, MAXC = 64 * 46;
struct Board {
    int w, h, px, py, pdir, n;   // n: moves made so far
    u8 terr[MAXC]; Obj obj[MAXC];
    int idx(int x, int y) const { return y * w + x; }
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    // copies only touch the cells in use: the solver makes millions of them
    Board() = default;
    Board(const Board& o) { *this = o; }
    Board& operator=(const Board& o) {
        if (this == &o) return *this;
        w = o.w; h = o.h; px = o.px; py = o.py; pdir = o.pdir; n = o.n;
        memcpy(terr, o.terr, (size_t)(w * h)); memcpy(obj, o.obj, (size_t)(w * h) * sizeof(Obj)); return *this;
    }
};
static void clearBoard(Board& b) { memset((void*)&b, 0, sizeof b); }

struct LevelDef { char key; const char* name; const char* legend; const char* rows[18]; };

static inline int colorOf(char c) { switch (c) { case 'R': return 1; case 'G': return 2; case 'Y': return 3; case 'B': return 4; case 'M': return 5; case 'C': return 6; case 'W': return 7; default: return 0; } }
static inline int dirOf(char c) { switch (c) { case 'N': return 0; case 'E': return 1; case 'S': return 2; default: return 3; } }

// Map characters: ~ water  . ground  # rock  t tree  i ice  o lily  @ you  c crate  / \ mirrors  k K half mirrors (/ \)
// p prism  s S shells (two pairs)  m M turnstile mirrors (/ \, bump to turn)  digits: see the legend, e.g. "1:eEW 2:tR 3:fG 4:t0"
// e<dir><colour> emitter, t<colour> crystal that wants exactly that light (t0 wants darkness), f<colour> coloured glass (pushable)
static bool parseLevel(const LevelDef& d, Board& b, char* err = 0) {
    clearBoard(b); b.px = b.py = -1; b.pdir = 2;
    while (d.rows[b.h]) { b.w = tmax(b.w, (int)strlen(d.rows[b.h])); b.h++; }
    if (b.w > MAXW || b.w * b.h > MAXC) { if (err) sprintf(err, "too big"); return false; }
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
        char c = x < (int)strlen(d.rows[y]) ? d.rows[y][x] : '~'; int i = b.idx(x, y); Obj& o = b.obj[i]; b.terr[i] = T_GROUND;
        switch (c) {
        case '~': b.terr[i] = T_WATER; break; case '#': b.terr[i] = T_WALL; break; case 't': b.terr[i] = T_TREE; break; case '.': case ',': break;
        case 'i': b.terr[i] = T_ICE; break; case 'o': b.terr[i] = T_LILY; break;
        case '@': b.px = x; b.py = y; break; case 'c': o.type = O_CRATE; break;
        case '/': o.type = O_MIRROR; o.ori = 0; break; case '\\': o.type = O_MIRROR; o.ori = 1; break;
        case 'k': o.type = O_SPLIT; o.ori = 0; break; case 'K': o.type = O_SPLIT; o.ori = 1; break;
        case 'm': o.type = O_TURN; o.ori = 0; break; case 'M': o.type = O_TURN; o.ori = 1; break;
        case 's': o.type = O_SHELL; o.ori = 0; break; case 'S': o.type = O_SHELL; o.ori = 1; break;
        case 'p': o.type = O_PRISM; break;
        default:
            if (c >= '0' && c <= '9') {
                const char* L = d.legend; bool found = false;
                while (L && *L) { if (L[0] == c && L[1] == ':') { found = true; char k = L[2];
                        if (k == 'e') { o.type = O_EMIT; o.ori = dirOf(L[3]); o.col = colorOf(L[4]); }
                        else if (k == 't') { o.type = O_TARGET; o.col = colorOf(L[3]); }
                        else if (k == 'f') { o.type = O_FILTER; o.col = colorOf(L[3]); }
                        break; }
                    while (*L && *L != ' ') L++; while (*L == ' ') L++; }
                if (!found) { if (err) sprintf(err, "digit %c not in legend", c); return false; }
            } else { if (err) sprintf(err, "bad char '%c' at %d,%d", c, x, y); return false; }
        }
    }
    if (b.px < 0) { if (err) sprintf(err, "no @"); return false; }
    return true;
}

// ---------------------------------------------------------------- light
struct Seg { float x0, y0, x1, y1; int col; int endKind; };   // grid units, cell centres at +0.5; endKind 0 open, 1 hit something
struct Beam { int x, y, d, c; };
struct Trace {
    std::vector<Seg> segs; u8 recv[MAXC], pass[MAXC];   // recv: colours reaching a crystal; pass: colours crossing or entering a cell
    bool solved; int lit, targets; std::vector<Beam> q; std::vector<u8> seen;
};

static void traceLight(const Board& b, Trace& out) {
    size_t cells = (size_t)(b.w * b.h);
    out.segs.clear(); memset(out.recv, 0, cells); memset(out.pass, 0, cells); out.solved = false; out.lit = out.targets = 0;
    std::vector<Beam>& q = out.q; q.clear(); std::vector<u8>& seen = out.seen; seen.assign(cells * 4, 0);
    for (int i = 0; i < b.w * b.h; i++) if (b.obj[i].type == O_EMIT) { Beam e = { i % b.w, i / b.w, b.obj[i].ori, b.obj[i].col }; q.push_back(e); }
    // seen holds colours 1..7 as bits, one byte per (cell, direction)
    auto push = [&](int x, int y, int d, int c) { if (!c) return; u8& s = seen[(size_t)(y * b.w + x) * 4 + d]; if (s & (1 << c)) return; s |= (u8)(1 << c); Beam e = { x, y, d, c }; q.push_back(e); };
    size_t qi = 0;
    while (qi < q.size()) {
        Beam e = q[qi++]; float sx = e.x + 0.5f, sy = e.y + 0.5f; int x = e.x, y = e.y, d = e.d, c = e.c;
        for (int guard = 0; guard < 200; guard++) {
            int nx = x + DX[d], ny = y + DY[d]; Seg s = { sx, sy, 0, 0, c, 1 };
            if (!b.in(nx, ny)) { s.x1 = nx + 0.5f - DX[d] * 0.5f; s.y1 = ny + 0.5f - DY[d] * 0.5f; s.x1 += DX[d] * 3; s.y1 += DY[d] * 3; s.endKind = 0; out.segs.push_back(s); break; }
            int n = b.idx(nx, ny); u8 t = b.terr[n];
            float ex = nx + 0.5f, ey = ny + 0.5f;
            if (t == T_WALL || t == T_TREE) { s.x1 = ex - DX[d] * 0.5f; s.y1 = ey - DY[d] * 0.5f; out.segs.push_back(s); break; }
            out.pass[n] |= (u8)c;
            if (nx == b.px && ny == b.py) { s.x1 = ex - DX[d] * 0.3f; s.y1 = ey - DY[d] * 0.3f; out.segs.push_back(s); break; }
            const Obj& o = b.obj[n];
            if (o.type == O_NONE) { x = nx; y = ny; continue; }
            s.x1 = ex; s.y1 = ey;
            switch (o.type) {
            case O_EMIT: case O_CRATE: case O_GATE: s.x1 = ex - DX[d] * 0.42f; s.y1 = ey - DY[d] * 0.42f; break;
            case O_TARGET: out.recv[n] |= (u8)c; s.x1 = ex - DX[d] * 0.25f; s.y1 = ey - DY[d] * 0.25f; break;
            case O_MIRROR: case O_TURN: push(nx, ny, reflect(d, o.ori), c); break;
            case O_SPLIT: push(nx, ny, d, c); push(nx, ny, reflect(d, o.ori), c); break;
            case O_PRISM: push(nx, ny, (d + 3) & 3, c & C_R); push(nx, ny, d, c & C_G); push(nx, ny, (d + 1) & 3, c & C_B); break;
            case O_FILTER: push(nx, ny, d, c & o.col); break;
            case O_SHELL:   // out of its twin, same heading
                for (int k = 0; k < b.w * b.h; k++) if (k != n && b.obj[k].type == O_SHELL && b.obj[k].ori == o.ori) push(k % b.w, k / b.w, d, c);
                break;
            }
            out.segs.push_back(s); break;
        }
    }
    for (int i = 0; i < b.w * b.h; i++) if (b.obj[i].type == O_TARGET) { out.targets++; if (out.recv[i] == b.obj[i].col) out.lit++; }
    out.solved = out.targets > 0 && out.lit == out.targets;
}
static bool isSolved(const Board& b) { static thread_local Trace t; traceLight(b, t); return t.solved; }
static bool lilyOpen(const Board& b, int cell) { static thread_local Trace t; traceLight(b, t); return t.pass[cell] != 0; }

// ---------------------------------------------------------------- moving
struct MoveFx { bool moved, pushed, sank, rotated, bumped; int from, to, objFrom, objTo, rotCell; Obj o; };
static MoveFx tryMove(Board& b, int d) {
    MoveFx f; memset(&f, 0, sizeof f); b.pdir = d; int nx = b.px + DX[d], ny = b.py + DY[d]; f.from = b.idx(b.px, b.py);
    if (!b.in(nx, ny)) return f;
    int n = b.idx(nx, ny); u8 t = b.terr[n];
    if (t == T_WATER || t == T_WALL || t == T_TREE) { f.bumped = true; return f; }
    // a lily counts as open by the light as it stands now, with your own shadow in it. The one you stand on never closes.
    if (t == T_LILY && !lilyOpen(b, n)) { f.bumped = true; return f; }
    Obj& o = b.obj[n];
    if (o.type == O_TURN) { o.ori ^= 1; b.n++; f.rotated = true; f.rotCell = n; return f; }
    if (o.type != O_NONE && !movable(o.type)) { f.bumped = true; return f; }
    if (o.type != O_NONE) {
        int mx = nx + DX[d], my = ny + DY[d]; if (!b.in(mx, my)) { f.bumped = true; return f; }
        int m = b.idx(mx, my); u8 tm = b.terr[m];
        if (tm == T_WALL || tm == T_TREE || tm == T_LILY || b.obj[m].type != O_NONE) { f.bumped = true; return f; }
        while (tm == T_ICE) {   // slide until something is in the way or the ice runs out
            int kx = m % b.w + DX[d], ky = m / b.w + DY[d]; if (!b.in(kx, ky)) break;
            int k = b.idx(kx, ky); u8 tk = b.terr[k];
            if (tk == T_WALL || tk == T_TREE || tk == T_LILY || b.obj[k].type != O_NONE || (tk == T_WATER && o.type != O_CRATE)) break;
            m = k; tm = tk;
        }
        if (tm == T_WATER && o.type != O_CRATE) { f.bumped = true; return f; }
        f.o = o; f.objFrom = n; f.objTo = m; f.pushed = true;
        if (tm == T_WATER) { b.terr[m] = T_BRIDGE; f.sank = true; }
        else b.obj[m] = o;
        memset(&o, 0, sizeof o);
    }
    b.px = nx; b.py = ny; b.n++; f.moved = true; f.to = n; return f;
}

// ---------------------------------------------------------------- solver (breadth first): build-time checks and in-game hints
static std::string stateKey(const Board& b) {
    std::string k; k.push_back((char)(b.px)); k.push_back((char)(b.py));
    for (int i = 0; i < b.w * b.h; i++) {
        const Obj& o = b.obj[i];
        if (movable(o.type) || o.type == O_TURN) { k.push_back((char)(i & 255)); k.push_back((char)(i >> 8)); k.push_back((char)(o.type | o.ori << 4)); k.push_back((char)o.col); }
        if (b.terr[i] == T_BRIDGE) { k.push_back((char)(i & 255)); k.push_back((char)(i >> 8)); k.push_back((char)0x7f); k.push_back(0); }
    }
    return k;
}
static void applyKey(const Board& skel, const std::string& k, Board& b) {
    b = skel; b.px = (u8)k[0]; b.py = (u8)k[1];
    for (size_t p = 2; p + 4 <= k.size(); p += 4) {
        int i = (u8)k[p] | (u8)k[p + 1] << 8; u8 code = (u8)k[p + 2];
        if (code == 0x7f) { b.terr[i] = T_BRIDGE; continue; }
        b.obj[i].type = code & 15; b.obj[i].ori = code >> 4; b.obj[i].col = (u8)k[p + 3];
    }
}
static u64 fnv(const std::string& s) { u64 h = 1469598103934665603ull; for (char c : s) { h ^= (u8)c; h *= 1099511628211ull; } return h; }

struct SolveResult { bool found; bool capped; size_t states; std::string path; };
struct AllLit { bool operator()(const Board& b) const { return isSolved(b); } };
struct CellLit { int cell; u8 col; bool operator()(const Board& b) const { static thread_local Trace t; traceLight(b, t); return t.recv[cell] == col; } };
template<class Goal = AllLit>
static SolveResult solve(const Board& start, size_t cap, Goal goal = Goal(), const volatile bool* stop = 0) {
    SolveResult r; r.found = r.capped = false; r.states = 0;
    static thread_local Board skel, cur, nb; skel = start; for (int i = 0; i < skel.w * skel.h; i++) if (movable(skel.obj[i].type) || skel.obj[i].type == O_TURN) memset(&skel.obj[i], 0, sizeof(Obj));
    std::vector<std::string> keys; std::vector<u32> parent; std::vector<char> how; std::unordered_set<u64> seen;
    keys.push_back(stateKey(start)); parent.push_back(~0u); how.push_back(0); seen.insert(fnv(keys[0]));
    const char* L = "URDL";
    for (size_t qi = 0; qi < keys.size(); qi++) {
        applyKey(skel, keys[qi], cur);
        if (goal(cur)) { r.found = true; size_t at = qi; while (parent[at] != ~0u) { r.path.push_back(how[at]); at = parent[at]; } std::reverse(r.path.begin(), r.path.end()); r.states = keys.size(); return r; }
        for (int d = 0; d < 4; d++) {
            nb = cur; MoveFx f = tryMove(nb, d); if (!f.moved && !f.rotated) continue;
            std::string k = stateKey(nb); u64 h = fnv(k); if (!seen.insert(h).second) continue;
            keys.push_back(k); parent.push_back((u32)qi); how.push_back(L[d]);
        }
        if (keys.size() > cap || (stop && *stop)) { r.capped = true; break; }
    }
    r.states = keys.size(); return r;
}
static inline int moveDir(char c) { return c == 'U' ? 0 : c == 'R' ? 1 : c == 'D' ? 2 : 3; }
