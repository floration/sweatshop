// logic.h - the rules: the grid, light, pushing, and a solver. Shared by the game, verify.cpp and forge.cpp.
#pragma once
#include "base.h"
#include <algorithm>
#include <string>

// pieces slide on ice; lilies are only open (walkable) while light crosses them; sluices are only open while every plate is held down
enum Terr : u8 { T_WATER, T_GROUND, T_WALL, T_BRIDGE, T_TREE, T_ICE, T_LILY, T_PLATE, T_SLUICE };
enum ObjT : u8 { O_NONE, O_EMIT, O_TARGET, O_CRATE, O_MIRROR, O_SPLIT, O_PRISM, O_FILTER, O_TURN, O_GATE, O_SHELL, O_TOW, O_OPAL };
// colours are bit sets: red 1, green 2, blue 4
enum { C_R = 1, C_G = 2, C_B = 4, C_W = 7 };
static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };   // north east south west; north is -y (away from the camera)

struct Obj { u8 type, ori, col, pad; };   // ori: emitter direction, or 0 = '/' 1 = '\' for mirrors, or which pair a shell belongs to
static inline bool movable(u8 t) { return t == O_CRATE || t == O_MIRROR || t == O_SPLIT || t == O_PRISM || t == O_FILTER || t == O_SHELL || t == O_TOW || t == O_OPAL; }
static inline int reflect(int d, int ori) { return ori == 0 ? (d ^ 1) : (3 - d); }
static inline int opalShift(int c) { return ((c << 1) | (c >> 2)) & 7; }   // red to green to blue to red

static const int MAXC = 290 * 54;   // big enough for the hub; puzzles are tiny
struct Board {
    int w, h, px, py, pdir, n;   // n: moves made so far
    const u8* zone;              // the hub only: light made in a gate's courtyard stays inside it
    u8 terr[MAXC]; Obj obj[MAXC];
    int idx(int x, int y) const { return y * w + x; }
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    // copies only touch the cells in use: the solver makes millions of them
    Board() = default;
    Board(const Board& o) { *this = o; }
    Board& operator=(const Board& o) {
        if (this == &o) return *this;
        w = o.w; h = o.h; px = o.px; py = o.py; pdir = o.pdir; n = o.n; zone = o.zone;
        memcpy(terr, o.terr, (size_t)(w * h)); memcpy(obj, o.obj, (size_t)(w * h) * sizeof(Obj)); return *this;
    }
};
static void clearBoard(Board& b) { memset((void*)&b, 0, sizeof b); }

struct LevelDef { int region; char key; const char* name; const char* legend; const char* rows[12]; };   // key: what saves from before there were 150 called it

static inline int colorOf(char c) { switch (c) { case 'R': return 1; case 'G': return 2; case 'Y': return 3; case 'B': return 4; case 'M': return 5; case 'C': return 6; case 'W': return 7; default: return 0; } }
static inline int dirOf(char c) { switch (c) { case 'N': return 0; case 'E': return 1; case 'S': return 2; default: return 3; } }

// Map characters: ~ water  . ground  # rock  t tree  i ice  o lily  _ plate  = sluice  @ you  c crate  / \ mirrors  k K half mirrors (/ \)
// j J tow mirrors (/ \)  p prism  q opal  s S shells (two pairs)  m M turnstile mirrors (/ \, bump to turn)
// digits: see the legend, e.g. "1:eEW 2:tR 3:fG 4:t0"
// e<dir><colour> emitter, t<colour> crystal that wants exactly that light (t0 wants darkness), f<colour> coloured glass (pushable)
static bool parseLevel(const LevelDef& d, Board& b, char* err = 0) {
    clearBoard(b); b.px = b.py = -1; b.pdir = 2;
    while (d.rows[b.h]) { b.w = tmax(b.w, (int)strlen(d.rows[b.h])); b.h++; }
    if (b.w * b.h > 256) { if (err) sprintf(err, "too big"); return false; }
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
        char c = x < (int)strlen(d.rows[y]) ? d.rows[y][x] : '~'; int i = b.idx(x, y); Obj& o = b.obj[i]; b.terr[i] = T_GROUND;
        switch (c) {
        case '~': b.terr[i] = T_WATER; break; case '#': b.terr[i] = T_WALL; break; case 't': b.terr[i] = T_TREE; break; case '.': break;
        case 'i': b.terr[i] = T_ICE; break; case 'o': b.terr[i] = T_LILY; break; case '_': b.terr[i] = T_PLATE; break; case '=': b.terr[i] = T_SLUICE; break;
        case '@': b.px = x; b.py = y; break; case 'c': o.type = O_CRATE; break;
        case '/': o.type = O_MIRROR; o.ori = 0; break; case '\\': o.type = O_MIRROR; o.ori = 1; break;
        case 'k': o.type = O_SPLIT; o.ori = 0; break; case 'K': o.type = O_SPLIT; o.ori = 1; break;
        case 'm': o.type = O_TURN; o.ori = 0; break; case 'M': o.type = O_TURN; o.ori = 1; break;
        case 'j': o.type = O_TOW; o.ori = 0; break; case 'J': o.type = O_TOW; o.ori = 1; break;
        case 's': o.type = O_SHELL; o.ori = 0; break; case 'S': o.type = O_SHELL; o.ori = 1; break;
        case 'p': o.type = O_PRISM; break; case 'q': o.type = O_OPAL; break;
        default:
            if (c >= '0' && c <= '9') {
                const char* L = d.legend; bool found = false;
                while (L && *L) { if (L[0] == c && L[1] == ':') { found = true; char k = L[2];
                        if (k == 'e') { o.type = O_EMIT; o.ori = (u8)dirOf(L[3]); o.col = (u8)colorOf(L[4]); }
                        else if (k == 't') { o.type = O_TARGET; o.col = (u8)colorOf(L[3]); }
                        else if (k == 'f') { o.type = O_FILTER; o.col = (u8)colorOf(L[3]); }
                        break; }
                    while (*L && *L != ' ') L++; while (*L == ' ') L++; }
                if (!found) { if (err) sprintf(err, "digit %c not in legend", c); return false; }
            } else { if (err) sprintf(err, "bad char '%c' at %d,%d", c, x, y); return false; }
        }
    }
    if (b.px < 0) { if (err) sprintf(err, "no @"); return false; }
    return true;
}

// ---------------------------------------------------------------- plates and sluices
// A sluice opens when every plate on the board has something on it, you included. It cannot close on whatever is standing in it.
// On the hub each courtyard is its own board: only the plates in the one you are in count.
static inline bool plateHere(const Board& b, int i) { return !b.zone || b.zone[i] == b.zone[b.idx(b.px, b.py)]; }
static bool platesDown(const Board& b) {
    bool any = false; int p = b.idx(b.px, b.py);
    for (int i = 0, n = b.w * b.h; i < n; i++) if (b.terr[i] == T_PLATE && plateHere(b, i)) { any = true; if (!b.obj[i].type && i != p) return false; }
    return any;
}

// ---------------------------------------------------------------- light
struct Seg { float x0, y0, x1, y1; int col; int endKind; };   // grid units, cell centres at +0.5; endKind 0 open, 1 hit something
struct Beam { int x, y, d, c; };
struct Trace {
    std::vector<Seg> segs; u8 recv[MAXC], pass[MAXC];   // recv: colours reaching a crystal; pass: colours crossing or entering a cell
    bool solved, sluice; int lit, targets; std::vector<Beam> q; std::vector<u8> seen;   // sluice: the sluices are open
};

// draw: also collect the beam segments (the solver does not need them)
static void traceLight(const Board& b, Trace& out, bool draw = true) {
    size_t cells = (size_t)(b.w * b.h);
    out.segs.clear(); memset(out.recv, 0, cells); memset(out.pass, 0, cells); out.solved = false; out.lit = out.targets = 0;
    std::vector<Beam>& q = out.q; q.clear(); std::vector<u8>& seen = out.seen; seen.assign(cells * 4, 0);
    bool hasPlate = false, down = true; int me = b.idx(b.px, b.py);
    for (int i = 0; i < (int)cells; i++) {
        if (b.obj[i].type == O_EMIT) { Beam e = { i % b.w, i / b.w, b.obj[i].ori, b.obj[i].col }; q.push_back(e); }
        if (b.terr[i] == T_PLATE && plateHere(b, i)) { hasPlate = true; if (!b.obj[i].type && i != me) down = false; }
    }
    out.sluice = hasPlate && down;
    // seen holds colours 1..7 as bits, one byte per (cell, direction)
    auto push = [&](int x, int y, int d, int c) { if (!c) return; u8& s = seen[(size_t)(y * b.w + x) * 4 + d]; if (s & (1 << c)) return; s |= (u8)(1 << c); Beam e = { x, y, d, c }; q.push_back(e); };
    size_t qi = 0;
    while (qi < q.size()) {
        Beam e = q[qi++]; int x = e.x, y = e.y, d = e.d, c = e.c; const float sx = e.x + 0.5f, sy = e.y + 0.5f; int home = b.zone ? b.zone[b.idx(x, y)] : 0;
        auto seg = [&](float ex, float ey, int kind) { if (draw) { Seg s = { sx, sy, ex, ey, c, kind }; out.segs.push_back(s); } };
        for (int guard = 0; guard < 400; guard++) {
            int nx = x + DX[d], ny = y + DY[d];
            if (!b.in(nx, ny) || (b.zone && b.zone[b.idx(nx, ny)] != home)) { seg(nx + 0.5f + DX[d] * 2.5f, ny + 0.5f + DY[d] * 2.5f, 0); break; }
            int n = b.idx(nx, ny); u8 t = b.terr[n]; const Obj& o = b.obj[n];
            float ex = nx + 0.5f, ey = ny + 0.5f;
            if (t == T_WALL || t == T_TREE || (t == T_SLUICE && !out.sluice && !o.type && n != me)) { seg(ex - DX[d] * 0.5f, ey - DY[d] * 0.5f, 1); break; }
            out.pass[n] |= (u8)c;
            if (n == me) { seg(ex - DX[d] * 0.3f, ey - DY[d] * 0.3f, 1); break; }
            if (o.type == O_NONE) { x = nx; y = ny; continue; }
            float back = 0;
            switch (o.type) {
            case O_EMIT: case O_CRATE: case O_GATE: back = 0.42f; break;
            case O_TARGET: out.recv[n] |= (u8)c; back = 0.25f; break;
            case O_MIRROR: case O_TURN: case O_TOW: push(nx, ny, reflect(d, o.ori), c); break;
            case O_SPLIT: push(nx, ny, d, c); push(nx, ny, reflect(d, o.ori), c); break;
            case O_PRISM: push(nx, ny, (d + 3) & 3, c & C_R); push(nx, ny, d, c & C_G); push(nx, ny, (d + 1) & 3, c & C_B); break;
            case O_FILTER: push(nx, ny, d, c & o.col); break;
            case O_OPAL: push(nx, ny, d, opalShift(c)); break;
            case O_SHELL:   // out of its twin, same heading
                for (int k = 0; k < (int)cells; k++) if (k != n && b.obj[k].type == O_SHELL && b.obj[k].ori == o.ori && (!b.zone || b.zone[k] == home)) push(k % b.w, k / b.w, d, c);
                break;
            }
            seg(ex - DX[d] * back, ey - DY[d] * back, 1); break;
        }
    }
    for (int i = 0; i < (int)cells; i++) if (b.obj[i].type == O_TARGET) { out.targets++; if (out.recv[i] == b.obj[i].col) out.lit++; }
    out.solved = out.targets > 0 && out.lit == out.targets;
}
static bool isSolved(const Board& b) { static thread_local Trace t; traceLight(b, t, false); return t.solved; }
static bool lilyOpen(const Board& b, int cell) { static thread_local Trace t; traceLight(b, t, false); return t.pass[cell] != 0; }

// ---------------------------------------------------------------- moving
struct MoveFx { bool moved, pushed, sank, rotated, bumped, towed; int from, to, objFrom, objTo, rotCell, towFrom, towTo; Obj o; };
static MoveFx tryMove(Board& b, int d) {
    MoveFx f; memset(&f, 0, sizeof f); b.pdir = d; int nx = b.px + DX[d], ny = b.py + DY[d]; f.from = b.idx(b.px, b.py);
    if (!b.in(nx, ny)) return f;
    int n = b.idx(nx, ny); u8 t = b.terr[n];
    int open = -1; auto shut = [&](int c) { if (b.terr[c] != T_SLUICE || b.obj[c].type) return false; if (open < 0) open = platesDown(b); return !open; };
    if (t == T_WATER || t == T_WALL || t == T_TREE || shut(n)) { f.bumped = true; return f; }
    // a lily counts as open by the light as it stands now, with your own shadow in it. The one you stand on never closes.
    if (t == T_LILY && !lilyOpen(b, n)) { f.bumped = true; return f; }
    Obj& o = b.obj[n];
    if (o.type == O_TURN) { o.ori ^= 1; b.n++; f.rotated = true; f.rotCell = n; return f; }
    if (o.type != O_NONE && !movable(o.type)) { f.bumped = true; return f; }
    if (o.type != O_NONE) {
        int mx = nx + DX[d], my = ny + DY[d]; if (!b.in(mx, my)) { f.bumped = true; return f; }
        int m = b.idx(mx, my); u8 tm = b.terr[m];
        if (tm == T_WALL || tm == T_TREE || tm == T_LILY || b.obj[m].type != O_NONE || shut(m)) { f.bumped = true; return f; }
        while (tm == T_ICE) {   // slide until something is in the way or the ice runs out
            int kx = m % b.w + DX[d], ky = m / b.w + DY[d]; if (!b.in(kx, ky)) break;
            int k = b.idx(kx, ky); u8 tk = b.terr[k];
            if (tk == T_WALL || tk == T_TREE || tk == T_LILY || b.obj[k].type != O_NONE || (tk == T_WATER && o.type != O_CRATE) || shut(k)) break;
            m = k; tm = tk;
        }
        if (tm == T_WATER && o.type != O_CRATE) { f.bumped = true; return f; }
        f.o = o; f.objFrom = n; f.objTo = m; f.pushed = true;
        if (tm == T_WATER) { b.terr[m] = T_BRIDGE; f.sank = true; }
        else b.obj[m] = o;
        memset(&o, 0, sizeof o);
    }
    // a tow mirror right behind you comes along into the square you leave (but nothing sits on a lily)
    int bx = b.px - DX[d], by = b.py - DY[d];
    if (b.in(bx, by) && b.obj[b.idx(bx, by)].type == O_TOW && b.terr[f.from] != T_LILY) {
        int k = b.idx(bx, by); f.towed = true; f.towFrom = k; f.towTo = f.from; b.obj[f.from] = b.obj[k]; memset(&b.obj[k], 0, sizeof(Obj));
    }
    b.px = nx; b.py = ny; b.n++; f.moved = true; f.to = n; return f;
}
static inline int moveDir(char c) { return c == 'U' ? 0 : c == 'R' ? 1 : c == 'D' ? 2 : 3; }

// ---------------------------------------------------------------- solver (breadth first): build-time checks and in-game hints
// A state is packed into a fixed number of bytes: where you are, then (cell, type+ori, colour) for every piece, turnstile and sunk
// crate. Their number never changes, because a crate that sinks becomes a bridge.
static bool inKey(const Board& b, int i) { return movable(b.obj[i].type) || b.obj[i].type == O_TURN; }
static int keySize(const Board& b) { int n = 2; for (int i = 0; i < b.w * b.h; i++) n += 3 * (inKey(b, i) + (b.terr[i] == T_BRIDGE)); return n; }
static void packKey(const Board& b, u8* k) {
    *k++ = (u8)b.px; *k++ = (u8)b.py;
    for (int i = 0, n = b.w * b.h; i < n; i++) {
        if (inKey(b, i)) { *k++ = (u8)i; *k++ = (u8)(b.obj[i].type | b.obj[i].ori << 4); *k++ = b.obj[i].col; }
        if (b.terr[i] == T_BRIDGE) { *k++ = (u8)i; *k++ = 0x7f; *k++ = 0; }
    }
}
static void unpackKey(const Board& skel, const u8* k, int size, Board& b) {
    b = skel; b.px = k[0]; b.py = k[1];
    for (int p = 2; p < size; p += 3) {
        int i = k[p]; if (k[p + 1] == 0x7f) { b.terr[i] = T_BRIDGE; continue; }
        b.obj[i].type = k[p + 1] & 15; b.obj[i].ori = k[p + 1] >> 4; b.obj[i].col = k[p + 2];
    }
}
static bool sameState(const Board& a, const Board& b) { return a.px == b.px && a.py == b.py && a.w == b.w && !memcmp(a.terr, b.terr, (size_t)(a.w * a.h)) && !memcmp(a.obj, b.obj, (size_t)(a.w * a.h) * sizeof(Obj)); }

struct SolveResult { bool found; bool capped; size_t states; std::string path; };
struct AllLit { bool operator()(const Board& b) const { return isSolved(b); } };
struct CellLit { int cell; u8 col; bool operator()(const Board& b) const { static thread_local Trace t; traceLight(b, t, false); return t.recv[cell] == col; } };
template<class Goal = AllLit>
static SolveResult solve(const Board& start, size_t cap, Goal goal = Goal(), const volatile bool* stop = 0) {
    SolveResult r; r.found = r.capped = false; r.states = 0;
    static thread_local Board skel, cur, nb; skel = start; int cells = start.w * start.h; if (cells > 256) { r.capped = true; return r; }
    for (int i = 0; i < cells; i++) { if (inKey(skel, i)) memset(&skel.obj[i], 0, sizeof(Obj)); if (skel.terr[i] == T_BRIDGE) skel.terr[i] = T_WATER; }
    const int K = keySize(start); static thread_local std::vector<u8> keys; static thread_local std::vector<u32> parent; static thread_local std::vector<char> how; static thread_local std::vector<u64> table;
    keys.clear(); parent.clear(); how.clear(); table.assign(1024, 0); size_t count = 0, mask = 1023;
    auto hash = [&](const u8* k) { u64 h = 1469598103934665603ull; for (int i = 0; i < K; i++) { h ^= k[i]; h *= 1099511628211ull; } h ^= h >> 29; return h ? h : 1; };
    auto put = [&](u64 h) { size_t s = (size_t)h & mask; while (table[s]) { if (table[s] == h) return false; s = (s + 1) & mask; } table[s] = h; return true; };
    auto add = [&](const Board& b, u32 from, char c) {
        u8 k[2 + 3 * 80]; if (K > (int)sizeof k) return; packKey(b, k); if (!put(hash(k))) return;
        keys.insert(keys.end(), k, k + K); parent.push_back(from); how.push_back(c); count++;
        if (count * 2 > mask) { std::vector<u64> old; old.swap(table); mask = mask * 2 + 1; table.assign(mask + 1, 0); for (u64 h : old) if (h) put(h); }
    };
    add(start, ~0u, 0);
    for (size_t qi = 0; qi < count; qi++) {
        unpackKey(skel, &keys[qi * K], K, cur);
        if (goal(cur)) { r.found = true; size_t at = qi; while (parent[at] != ~0u) { r.path.push_back(how[at]); at = parent[at]; } std::reverse(r.path.begin(), r.path.end()); r.states = count; return r; }
        for (int d = 0; d < 4; d++) { nb = cur; MoveFx f = tryMove(nb, d); if (f.moved || f.rotated) add(nb, (u32)qi, "URDL"[d]); }
        if (count > cap || (stop && *stop)) { r.capped = true; break; }
    }
    r.states = count; return r;
}
