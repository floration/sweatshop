// maker.h - the board you are making, the solver that checks it, and the threads that think up fresh boards.
#pragma once
#include <windows.h>
#include "search.h"

// The board being made is kept as level text (see levels.h), so what you see is always something that can be saved, copied and played.
struct Grid {
    std::string g; int n = 5;
    static char join(int tile, char item) { static const char* K = ".#xE><m_w", * I = "ocbPSl", * F = "ocbPSl", * G = "*CBQZL", * E = "eqfAzy"; const char* p = item ? strchr(I, item) : 0; return p ? (tile == T_GOAL ? G : tile == T_PAD ? E : F)[p - I] : K[tile]; }
    static int tileOf(char c) { switch (c) { case '#': return T_WALL; case 'x': case '*': case 'B': case 'Q': case 'Z': case 'C': case 'L': return T_GOAL; case 'E': case 'e': case 'f': case 'A': case 'z': case 'q': case 'y': return T_PAD; case '>': return T_CW; case '<': return T_CCW; case 'm': return T_MIRROR; case '_': return T_BUTTON; case 'w': return T_BED; } return T_FLOOR; }
    static char itemOf(char c) { switch (c) { case 'o': case '*': case 'e': return 'o'; case 'b': case 'B': case 'f': return 'b'; case 'P': case 'Q': case 'A': return 'P'; case 'S': case 'Z': case 'z': return 'S'; case 'c': case 'C': case 'q': return 'c'; case 'l': case 'L': case 'y': return 'l'; } return 0; }
    bool two() const { return g.find('|') != std::string::npos; }
    char& at(int x, int y, int f = 0) { const int w = n + 2; return g[(size_t)(f * (w * w + w) + (y + 1) * (w + 1) + x + 1)]; }
    int cell(int x, int y, int f) const { return f * n * n + y * n + x; }
    bool high(int c) const { const size_t p = g.find('^'); if (p != std::string::npos) for (size_t i = p + 1; i + 1 < g.size(); i += 2) if ((g[i] - '0') * 10 + g[i + 1] - '0' == c) return true; return false; }
    void raise(int c, bool on) { if (high(c) == on) return; if (on) { if (g.find('^') == std::string::npos) g += '^'; g += (char)('0' + c / 10); g += (char)('0' + c % 10); return; } for (size_t i = g.find('^') + 1; i + 1 < g.size(); i += 2) if ((g[i] - '0') * 10 + g[i + 1] - '0' == c) { g.erase(i, 2); return; } }
    int pieces() { int k = 0; for (char c : g) { char i = itemOf(c); k += i && i != 'P'; } return k; }
    void blank(int size, bool back = false) { n = size; g.clear(); for (int f = 0; f < 1 + back; f++) { if (f) g += '|'; for (int y = -1; y <= n; y++) { if (y >= 0) g += '/'; for (int x = -1; x <= n; x++) g += x < 0 || y < 0 || x >= n || y >= n ? '#' : '.'; } } }
    void keepYou() { for (char c : g) if (itemOf(c) == 'P') return; for (int k = 0; k < 2; k++) for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) if (k || at(x, y) == '.') { at(x, y) = 'P'; return; } }
    void drop(char item) { for (char& c : g) if (itemOf(c) == item) c = join(tileOf(c), 0); }
    void mend() { Level L; State s; if (!parseLevel(g.c_str(), L, s)) return; cleanLevel(L); g = levelText(L, s); }
    // text from outside: reject what can't be a board, quietly mend the rest
    bool set(const std::string& in) { if (in.size() > 400) return false; for (char c : in) if (!strchr(".#xE><mo*ebBfPQASZzcCq_wlLy:~/|^0123456789", c)) return false; Level L; State s; if (!parseLevel(in.c_str(), L, s)) return false; cleanLevel(L); g = levelText(L, s); n = L.n; return true; }
    void rebuild(int size, bool back) {   // another size, or with or without a second side
        if (back) size = tmin(size, MAXN2); if (size < 3 || size > MAXN) return; Grid o = *this; const bool had = two(); blank(size, back); const int m = tmin(n, o.n);
        for (int f = 0; f < 1 + (back && had); f++) { for (int y = 0; y < m; y++) for (int x = 0; x < m; x++) { at(x, y, f) = o.at(x, y, f); if (o.high(o.cell(x, y, f))) raise(cell(x, y, f), true); } for (int k = 0; k < m; k++) { at(k, -1, f) = o.at(k, -1, f); at(k, n, f) = o.at(k, o.n, f); at(-1, k, f) = o.at(-1, k, f); at(n, k, f) = o.at(o.n, k, f); } }
        keepYou(); if (back && !had) { at(n, n / 2) = '~'; if (at(n - 1, n / 2) == '#') at(n - 1, n / 2) = '.'; } mend();
    }
    // b: a character of the level format, or ^ for raised floor. Returns 0 if nothing changed, 1 if it did, 2 if there are too many pieces
    int paint(int x, int y, int f, char b) {
        const bool ex = x < 0 || x >= n, ey = y < 0 || y >= n, back = two(); if (ex && ey) return 0; const std::string old = g;
        if (ex || ey) { // the rim: wall, door, shutter, rolled edge if there is a side to roll to, wall
            const char was = at(x, y, f); const char to = b == '#' ? '#' : was == '#' ? '.' : was == '.' ? ':' : was == ':' && ex && back ? '~' : '#'; if (to == '.' || to == ':') for (int k = 0; k < n; k++) { char& c = at(ex ? x : k, ex ? k : y, f); if (c != '~') c = '#'; }
            at(x, y, f) = to; if (ex && back) at(x < 0 ? n : -1, y, 1 - f) = to == '~' ? '~' : at(x < 0 ? n : -1, y, 1 - f) == '~' ? '#' : at(x < 0 ? n : -1, y, 1 - f);
            if (to != '#') { const int ix = tmax(0, tmin(n - 1, x)), iy = tmax(0, tmin(n - 1, y)); if (at(ix, iy, f) == '#') at(ix, iy, f) = '.'; if (to != '~') raise(cell(ix, iy, f), false); else if (at(n - 1 - ix, iy, 1 - f) == '#') at(n - 1 - ix, iy, 1 - f) = '.'; } mend(); return g != old; }
        const int cl = cell(x, y, f); char& c = at(x, y, f); const char it = itemOf(c); int tl = tileOf(c);
        if (b == '^') { if (tl == T_WALL) return 0; raise(cl, !high(cl)); }
        else if (b == '.') { c = it == 'P' ? 'P' : '.'; raise(cl, false); }
        else if (b == '#') { if (it == 'P') return 0; c = '#'; }
        else if (b == 'x') c = join(T_GOAL, it);
        else if (b == 'E') { for (char& q : g) if (tileOf(q) == T_PAD) q = join(T_FLOOR, itemOf(q)); c = join(T_PAD, it); }
        else if (strchr("><m_w", b)) { if (it == 'P') return 0; c = b; }
        else { if (it == 'P') return 0; if (tl != T_GOAL && tl != T_PAD) tl = T_FLOOR; if (b == 'P' || b == 'S') { drop(b); } else if (!it && pieces() >= MAXO) return 2; if (b == 'S' && !it && pieces() >= MAXO) { g = old; return 2; } c = join(tl, b); }
        mend(); return g != old;
    }
};

// ---- solves the board in the background while you edit
struct Checker {
    enum { IDLE, WORKING, SOLVED, STUCK, HUGE_ }; HANDLE th = 0; volatile bool stop = false; volatile int state = IDLE; volatile int moves = 0; Level L; State s; Search S;
    static DWORD WINAPI run(LPVOID p) { Checker& c = *(Checker*)p; SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); int e = c.S.run(c.L, c.s, 0, 1500000, false, &c.stop); if (c.stop) return 0; if (e >= 0) c.moves = (int)c.S.dist[e]; c.state = e >= 0 ? SOLVED : c.S.full ? HUGE_ : STUCK; return 0; }
    void end() { if (!th) return; stop = true; WaitForSingleObject(th, INFINITE); CloseHandle(th); th = 0; stop = false; state = IDLE; }
    void begin(const Level& l, const State& st) { end(); L = l; s = st; moves = 0; state = WORKING; th = CreateThread(0, 0, run, this, 0, 0); if (!th) state = HUGE_; }
};

// ---- thinks up fresh boards, one ahead of you
static Spec freshSpec(int ch, int size) { Spec P = SPECS[setOf(ch, false)]; static const int LO[3] = { 8, 21, 41 }, HI[3] = { 20, 40, 120 }; P.lo = LO[size]; P.hi = HI[size]; if (size) { if (!P.two) { P.n0 = tmax(P.n0, 5); P.n1 = tmax(P.n1, 6); } P.c1 = tmax(P.c1, ch == 0 ? 3 : 2); } else { P.minSw = tmin(P.minSw, 1); P.b1 = tmin(P.b1, 2); P.bt1 = tmin(P.bt1, 1); } if (size == 2) P.c0 = tmax(P.c0, 1); return P; }
struct Fresh {
    static const int NT = 3; HANDLE th[NT] = {}; volatile bool stop = false; volatile bool have = false; int mask = 0, size = 0; Cand got; int gotCh = 0; CRITICAL_SECTION cs; bool made = false; u32 seed = 0; struct Arg { Fresh* f; int id; } arg[NT];
    static DWORD WINAPI run(LPVOID p) {
        Arg& a = *(Arg*)p; Fresh& f = *a.f; SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); Hunter h; h.stop = &f.stop; h.r = (f.seed + a.id * 7919) * 2654435761u | 1; for (int i = 0; i < 9; i++) rnd32(h.r); std::vector<int> ch; for (int i = 0; i < KINDS; i++) if (f.mask >> i & 1) ch.push_back(i);
        while (!f.stop) { int k = ch[h.ri(0, (int)ch.size() - 1)]; Spec P = freshSpec(k, f.size); P.goal = h.ri(0, 2) == 0; Cand c; if (!h.climb(P, 25, c) || f.stop) continue; EnterCriticalSection(&f.cs); if (!f.have) { f.got = c; f.gotCh = k; f.have = true; f.stop = true; } LeaveCriticalSection(&f.cs); }
        return 0;
    }
    void end() { stop = true; for (HANDLE& h : th) if (h) { WaitForSingleObject(h, INFINITE); CloseHandle(h); h = 0; } stop = false; }
    // ask for a board. Asking again for the same kind changes nothing
    void want(int m, int sz) { if (!made) { InitializeCriticalSection(&cs); made = true; } if (m == mask && sz == size && (have || th[0])) return; end(); have = false; mask = m; size = sz; LARGE_INTEGER q; QueryPerformanceCounter(&q); seed = (u32)q.QuadPart ^ GetTickCount() * 31; for (int i = 0; i < NT; i++) { arg[i].f = this; arg[i].id = i; th[i] = CreateThread(0, 0, run, &arg[i], 0, 0); } }
    bool take(Cand& c, int& ch) { if (!have) return false; end(); c = got; ch = gotCh; have = false; return true; }
};
static std::string freshName(u32 r) { static const char* A[16] = { "Inner", "Outer", "Second", "Borrowed", "Hollow", "Folded", "Former", "Spare", "Other", "Whole", "Nested", "Loose", "Quiet", "Backwards", "Average", "Future" }, * B[16] = { "self", "head", "ego", "stomach", "box", "shoes", "thoughts", "face", "pocket", "echo", "me", "attic", "elbow", "company", "mirror", "problem" }; for (int i = 0; i < 5; i++) rnd32(r); std::string s = A[rnd32(r) >> 7 & 15]; return s + " " + B[rnd32(r) >> 9 & 15]; }
