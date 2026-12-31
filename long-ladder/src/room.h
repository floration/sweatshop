// room.h - the rules of the test room, and nothing but the rules. They have nothing to do with those in sim.h except the board and the sweep of a turn.
// Heights are counted in halves of a tile: 1 is hip height (0.5), 2 is shoulder height (1.0), 3 is above the head (1.5).
//   walking   tank controls: forward and back along the way he looks, a quarter turn to either side on the spot. A step goes up or down by one at most.
//   carrying  the ladder lies along the way he looks and hangs 1, 2 or 3 above his feet. It passes over every block that isn't higher than itself.
//   laying    it comes down until it rests on the highest block underneath it, or on the ground. Nothing else holds it, so one block is enough.
//   under it  a man whose feet are 1 below the ladder is stuck in it, 2 below he ducks, 3 below he just walks.
//   on it     a man can step onto a ladder that rests on something, and then he goes wherever it goes, also up.
#pragma once
#include "sim.h"
#include <functional>
#include <string>
#include <unordered_set>

enum { RM_FWD, RM_BACK, RM_LEFT, RM_RIGHT, RM_UP, RM_DOWN, RM_LADDER, RM_N };
enum { RW_NONE, RW_WALL, RW_HIGH, RW_DROP, RW_MATE, RW_STUCK, RW_BLOCK, RW_TOP, RW_HIP, RW_RESTS, RW_EMPTY, RW_FAR, RW_ONIT, RW_HIS, RW_TIPS, RW_TRAPSHIM };
static const char* const ROOM_WHY[] = { "", "The wall is in the way.", "Too high to step up.", "Too far to step down.", "The other one is in the way.", "Stuck inside the ladder. Pick it up again, or let the other one lift it.", "The ladder hits a higher block.", "Higher than that he can't reach.", "Lower than the hip it can only be laid down.", "It rests on a block.", "He isn't holding the ladder.", "Stand in the ladder to pick it up.", "He is standing on it.", "The other one is holding it.", "It isn't resting on anything, it would tip.", "It would come down on the other one." };

static const int RL = 4;   // how long the ladder is
struct RoomS {
    uint8_t p[2] = {}, f[2] = {}, d[2] = {}; bool in[2] = {};   // of each man: tile, height of his feet, where he looks (0 right, 1 down, 2 left, 3 up), and whether his head is between the rungs because the ladder came to him and not he to it
    int8_t held = -1; uint8_t k = 0, l = 0, ax = 0, red = 0, z = 0, who = 0;   // held: who carries it. k: how far above his feet. l, ax, red: as in sim.h. z: its height
    bool operator==(const RoomS& o) const { return !memcmp(p, o.p, 2) && !memcmp(f, o.f, 2) && !memcmp(d, o.d, 2) && in[0] == o.in[0] && in[1] == o.in[1] && held == o.held && k == o.k && l == o.l && ax == o.ax && red == o.red && z == o.z; }
    uint64_t key() const { uint64_t q = 0; auto a = [&](int v, int n) { q = q << n | (uint64_t)v; }; for (int w = 0; w < 2; w++) { a(p[w], 7); a(f[w], 3); a(d[w], 2); a(in[w], 1); } a(held + 1, 2); a(k, 2); a(l, 7); a(ax, 1); a(red, 1); a(z, 3); return q; }
    RoomS mirrored() const { RoomS o = *this; std::swap(o.p[0], o.p[1]); std::swap(o.f[0], o.f[1]); std::swap(o.d[0], o.d[1]); std::swap(o.in[0], o.in[1]); if (held >= 0) o.held = 1 - held; o.who ^= 1; return o; }
};
struct RoomInfo { int why = 0; std::vector<int> bad, sweep; };

struct RoomRules {
    Board b; uint8_t h[MAXT] = {};
    int tile(const RoomS& s, int j) const { return s.l + j * (s.ax ? b.w : 1); }
    int on(const RoomS& s, int i) const { int d = i - s.l; if (d < 0) return -1; if (s.ax) { if (d % b.w) return -1; d /= b.w; } return d < RL ? d : -1; }
    int quarter(const RoomS& s) const { return (s.ax + (s.red ? 0 : 2)) & 3; }   // which way it points from its blue end
    int grip(const RoomS& s, int w) const { const int k = on(s, s.p[w]); return s.red ? k : RL - 1 - k; }   // how far he is from its blue end
    bool wall(int i) const { return i < 0 || b.t[i] == T_WALL; }
    int under(const RoomS& s) const { int m = 0; for (int j = 0; j < RL; j++) m = std::max(m, (int)h[tile(s, j)]); return m; }   // the highest block below the ladder
    bool rests(const RoomS& s) const { return s.held < 0 || under(s) == s.z; }
    bool rides(const RoomS& s, int w) const { return s.held != w && on(s, s.p[w]) >= 0 && s.f[w] == s.z; }
    int above(const RoomS& s, int w) const { return s.held != w && on(s, s.p[w]) >= 0 ? s.z - s.f[w] : 9; }   // how far above his feet the ladder is that he doesn't hold himself
    bool stuck(const RoomS& s, int w) const { return above(s, w) == 1; }
    bool ducks(const RoomS& s, int w) const { return above(s, w) == 2 && !s.in[w]; }

    bool step(const RoomS& s, int w, int m, RoomS& o, RoomInfo* info = 0) const {
        RoomInfo tmp; RoomInfo& I = info ? *info : tmp; I = RoomInfo(); o = s; const int e = 1 - w; const bool mine = s.held == w, rider = rides(s, e);
        auto no = [&](int why, int i = -1) { if (!I.why) I.why = why; if (i >= 0) I.bad.push_back(i); return false; };
        // may the ladder be over this tile at this height?
        auto fits = [&](int i, int z) { if (wall(i)) return no(RW_WALL, i); if (h[i] > z) return no(RW_BLOCK, i); if (i == s.p[e] && !rider && z - s.f[e] < 2) return no(RW_MATE, i); return true; };
        if (m == RM_LEFT || m == RM_RIGHT) {
            const bool cw = m == RM_RIGHT; o.d[w] = (uint8_t)((s.d[w] + (cw ? 1 : 3)) & 3); if (!mine) return true;
            St t; t.held = t.nl = 1; t.p = s.p[w]; t.l[0] = s.l; t.ax[0] = s.ax; t.len[0] = RL; sweepTiles(b, t, cw, I.sweep); bool ok = true; for (int i : I.sweep) if (!fits(i, s.z)) ok = false; if (!ok) { o = s; return false; }
            const int k = on(s, s.p[w]); const bool flip = cw == (s.ax == 1); o.ax = !s.ax; o.l = (uint8_t)(s.p[w] - (flip ? RL - 1 - k : k) * (o.ax ? b.w : 1)); if (flip) o.red = !s.red;
            if (rider) { const int c = s.p[w], x = b.x(s.p[e]) - b.x(c), y = b.y(s.p[e]) - b.y(c); o.p[e] = (uint8_t)(c + (cw ? -y : y) + (cw ? x : -x) * b.w); o.d[e] = (uint8_t)((s.d[e] + (cw ? 1 : 3)) & 3); } o.in[e] = false; return true;
        }
        if (m == RM_FWD || m == RM_BACK) {
            const int d = m == RM_FWD ? s.d[w] : (s.d[w] + 2) & 3, j = nextTile(b, s.p[w], DX[d], DY[d]); if (!mine && stuck(s, w)) return no(RW_STUCK, s.p[w]); if (wall(j)) return no(RW_WALL, j); if (j == s.p[e] && !(mine && rider)) return no(RW_MATE, j);
            const int up = h[j] - s.f[w];
            if (mine) {
                if (up > 1) return no(RW_HIGH, j); if (up < -1) return no(RW_DROP, j); const int z = h[j] + s.k, dl = DX[d] + DY[d] * b.w; bool ok = true; for (int q = 0; q < RL; q++) if (!fits(nextTile(b, tile(s, q), DX[d], DY[d]), z)) ok = false; if (!ok) return false;
                o.p[w] = (uint8_t)j; o.f[w] = h[j]; o.l = (uint8_t)(s.l + dl); o.z = (uint8_t)z; if (rider) { o.p[e] = (uint8_t)(s.p[e] + dl); o.f[e] = o.z; } o.in[0] = o.in[1] = false; return true;
            }
            o.p[w] = (uint8_t)j; o.in[w] = false;
            if (on(s, j) >= 0) {   // onto the ladder if it is within a step, or else under it
                if (abs(s.z - s.f[w]) <= 1) { if (rides(s, w) || rests(s)) { o.f[w] = s.z; return true; } no(RW_TIPS, j); }
                if (s.z - h[j] < 2) { o = s; return no(s.z > s.f[w] ? RW_HIGH : RW_DROP, j); }
            }
            if (up > 1 || up < -1) { o = s; return no(up > 1 ? RW_HIGH : RW_DROP, j); } o.f[w] = h[j]; I = RoomInfo(); return true;
        }
        if (m == RM_LADDER && !mine) {
            if (s.held == e) return no(RW_HIS); if (on(s, s.p[w]) < 0) return no(RW_FAR); const int r = s.z - s.f[w]; if (r <= 0 && h[s.p[w]] < s.z) return no(RW_ONIT, s.p[w]); if (r > 3) return no(RW_TOP);
            o.held = (int8_t)w; o.k = (uint8_t)std::max(1, r); o.z = (uint8_t)(s.f[w] + o.k); o.in[w] = false; if (rider) o.f[e] = o.z; else o.in[e] = s.in[e] || (above(s, e) == 1 && o.z > s.z);
            if ((s.d[w] & 1) != s.ax) { const int g = on(s, s.p[w]); o.d[w] = (uint8_t)((s.ax ? 1 : 0) + (RL - 1 - g >= g ? 0 : 2)); } return true;   // he turns to look along it, toward the longer end
        }
        if (!mine) return no(RW_EMPTY);
        if (m == RM_UP) { if (s.k >= 3) return no(RW_TOP); o.k++; o.z++; if (rider) o.f[e] = o.z; else if (above(s, e) == 1) o.in[e] = true; return true; }
        if (m == RM_DOWN) { if (s.k <= 1) return no(RW_HIP); if (under(s) >= s.z) { for (int j = 0; j < RL; j++) if (h[tile(s, j)] == s.z) I.bad.push_back(tile(s, j)); return no(RW_RESTS); } if (!rider && on(s, s.p[e]) >= 0 && s.z - 1 - s.f[e] < 2) return no(RW_TRAPSHIM, s.p[e]); o.k--; o.z--; if (rider) o.f[e] = o.z; return true; }
        // lay it down
        o.z = (uint8_t)under(s); if (!rider && on(s, s.p[e]) >= 0 && o.z - s.f[e] == 1) { o = s; return no(RW_TRAPSHIM, s.p[e]); } o.held = -1; o.k = 0; if (rider) o.f[e] = o.z; o.in[w] = o.z - s.f[w] == 2; return true;
    }
    // what must hold in every position; 0 if it does
    const char* nonsense(const RoomS& s) const {
        if (s.p[0] == s.p[1]) return "two men on one tile"; for (int j = 0; j < RL; j++) { const int i = tile(s, j); if (i >= b.w * b.h || wall(i)) return "the ladder is in a wall"; if (h[i] > s.z) return "the ladder is in a block"; } if (s.held < 0 && under(s) != s.z) return "the ladder hangs in the air";
        for (int w = 0; w < 2; w++) { if (wall(s.p[w])) return "a man is in a wall"; const int r = above(s, w); if (s.held == w) { if (on(s, s.p[w]) < 0 || s.k < 1 || s.k > 3 || s.z != s.f[w] + s.k || (s.d[w] & 1) != s.ax) return "he holds it wrong"; if (s.f[w] != h[s.p[w]]) return "the one who carries stands on nothing"; } else if (r == 0 ? s.f[w] < h[s.p[w]] : s.f[w] != h[s.p[w]]) return "a man stands on nothing"; if (r < 0) return "the ladder goes through his legs"; } return 0;
    }
    // # wall, 1 2 3 blocks of that height
    void read(const char* m, RoomS& s) {
        b = Board(); memset(h, 0, sizeof h); s = RoomS(); int x = 0, y = 0; b.w = (int)strcspn(m, "|"); for (; *m; m++) { if (*m == '|') { x = 0; y++; continue; } const int i = y * b.w + x++; b.t[i] = *m == '#' ? T_WALL : T_FLOOR; if (*m >= '1' && *m <= '3') h[i] = (uint8_t)(*m - '0'); } b.h = y + 1; b.index();
    }
    void start(RoomS& s) {
        read("#############|#123..3.....#|#...........#|#.......2..2#|#...........#|#...........#|#.1..1...13.#|#...........#|#############", s);
        s.p[0] = 5 * 13 + 3; s.d[0] = 3; s.p[1] = 5 * 13 + 8; s.d[1] = 2; s.l = 4 * 13 + 2;
    }
};
static int roomMove(char c) { const char* q = strchr("wsad^v ", c); return q && c ? (int)(q - "wsad^v ") : -1; }

// ---- the proof that it does what was asked for: 0 if all is well
static int roomTest(const std::function<void(const std::string&, bool)>& want) {
    RoomRules R; RoomS s; int bad = 0; auto ok = [&](const char* t, bool c) { want(std::string("test room: ") + t, c); bad += !c; };
    // w s a d ^ v and a space as on the keyboard, / for the other man. False as soon as one is refused
    auto go = [&](const char* k) { for (; *k; k++) { if (*k == '/') { s.who ^= 1; continue; } RoomS o; if (!R.step(s, s.who, strchr("wsad^v ", *k) ? roomMove(*k) : RM_N, o)) return false; s = o; } return true; };
    auto refused = [&](const char* k, int why) { RoomS o; RoomInfo I; return !R.step(s, s.who, roomMove(*k), o, &I) && I.why == why && o == s; }; auto at = [&](int x, int y) { return y * R.b.w + x; };
    R.start(s); ok("the ladder starts on the ground", s.held < 0 && s.z == 0);
    { RoomS a = s; ok("turning doesn't move him", go("d") && s.p[0] == a.p[0] && s.d[0] == 0 && go("aa") && s.p[0] == a.p[0] && s.d[0] == 2); ok("w and s follow the way he looks", go("w") && s.p[0] == at(2, 5) && go("ss") && s.p[0] == at(4, 5)); }
    R.start(s); ok("it is picked up at hip height", go("w ") && s.held == 0 && s.k == 1 && s.z == 1 && s.d[0] == 0); ok("two levels up and no further", go("^") && s.z == 2 && go("^") && s.z == 3 && refused("^", RW_TOP)); ok("and two down and no further", go("vv") && s.z == 1 && refused("v", RW_HIP));
    // the 0.5 blocks: the one at 5,6 is swept by the turn at 3,6
    ok("at hip height it turns over a 0.5 block", go("assd") && s.p[0] == at(3, 6) && R.on(s, at(2, 6)) == 0 && R.on(s, at(5, 6)) == 3); ok("laid down on 0.5 it stays there", go(" ") && s.held < 0 && s.z == 1); ok("and he is stuck in it, forward and back", R.stuck(s, 0) && refused("w", RW_STUCK) && refused("s", RW_STUCK) && go("a") && refused("w", RW_STUCK) && refused("s", RW_STUCK) && go("d")); const RoomS trap = s; ok("until he picks it up again", go(" w") && s.p[0] == at(4, 6)); s = trap;
    ok("the other one steps onto the block, 0.5 up", go("/wwwaw") && s.p[1] == at(5, 6) && s.f[1] == 1); const RoomS both = s; ok("the one who carries lifts them both", go("/ ") && s.held == 0 && go("^") && s.z == 2 && s.f[1] == 2 && go("^") && s.z == 3 && s.f[1] == 3); ok("and lets them down again", go("vv ") && s.z == 1 && s.f[1] == 1); s = both; ok("or the one on the block lifts it off him", go(" ") && s.held == 1 && s.z == 2 && !R.stuck(s, 0) && go("/w"));
    // stepped on while the other one is holding it, and from there up onto the 1.5 block
    R.start(s); s.p[1] = (uint8_t)at(9, 5); s.d[1] = 1; ok("he steps up while the other one is holding it", go("w assdwwww/w") && s.p[1] == at(9, 6) && s.held == 0 && s.f[1] == 1); ok("  from 0.5 he can't climb 1.5", go("a") && refused("w", RW_HIGH)); ok("  lifted twice he can", go("/^^/w") && s.p[1] == at(10, 6) && s.f[1] == 3);
    // 1.0 and 1.5: turned over the blocks from the side, only when it is high enough
    R.start(s); s.held = 0; s.k = s.z = 1; s.p[0] = (uint8_t)at(9, 3); s.d[0] = 3; s.l = (uint8_t)at(9, 1); s.ax = 1; s.p[1] = (uint8_t)at(1, 7); ok("at hip height it doesn't turn over a 1.0 block", refused("d", RW_BLOCK)); ok("  at shoulder height it does, and lies there", go("^d") && refused("v", RW_RESTS) && go(" ") && s.held < 0 && s.z == 2);
    { const RoomS a = s; ok("  he walks away from under it", go("dw") && s.p[0] == at(9, 4)); s = a; ok("  along it he has to duck", go("w") && R.ducks(s, 0)); s = a; ok("  and he takes it back at shoulder height", go(" ") && s.held == 0 && s.k == 2); }
    R.start(s); s.held = 0; s.k = s.z = 2; s.p[0] = (uint8_t)at(4, 1); s.d[0] = 1; s.l = (uint8_t)at(4, 1); s.ax = 1; s.p[1] = (uint8_t)at(1, 7); ok("at shoulder height it doesn't turn over a 1.5 block", refused("a", RW_BLOCK)); ok("  above the head it does, and lies there", go("^a") && refused("v", RW_RESTS) && go(" ") && s.held < 0 && s.z == 3); ok("  he walks away from under it", go("dw") && s.p[0] == at(4, 2)); ok("  and he takes it back above his head", go("s ") && s.held == 0 && s.k == 3);
    R.start(s); s.p[0] = (uint8_t)at(1, 2); s.d[0] = 3; ok("up the stairs in steps of 0.5", go("wdww") && s.f[0] == 3 && s.p[0] == at(3, 1)); ok("  not down 1.5 at once", refused("w", RW_DROP)); ok("  and down again", go("ssdw") && s.f[0] == 0 && s.p[0] == at(1, 2)); R.start(s); s.p[0] = (uint8_t)at(3, 2); s.d[0] = 3; ok("  not up 1.5 at once", refused("w", RW_HIGH));
    R.start(s); s.held = 0; s.p[0] = (uint8_t)at(6, 4); s.l = (uint8_t)at(5, 4); s.k = s.z = 1; s.d[0] = 0; s.p[1] = (uint8_t)at(9, 4); ok("at hip height the other one is in the way", refused("w", RW_MATE)); ok("  at shoulder height he ducks", go("^w") && R.ducks(s, 1)); ok("  and it isn't let down onto him", refused("v", RW_TRAPSHIM));
    // everything that can be reached, as far as memory is worth it: never nonsense, and both men can always do exactly the same
    R.start(s); std::unordered_set<uint64_t> seen; std::vector<RoomS> q(1, s); seen.insert(s.key()); const char* why = 0; bool same = true, back = true; int trapped = 0, lifted = 0;
    for (size_t i = 0; i < q.size() && q.size() < 600000 && !why; i++) { const RoomS a = q[i]; for (int w = 0; w < 2 && !why; w++) for (int m = 0; m < RM_N; m++) { RoomS o, u; const bool r = R.step(a, w, m, o); const bool r2 = R.step(a.mirrored(), 1 - w, m, u); if (r != r2 || (r && !(u.mirrored() == o))) same = false; if (!r) { if (!(o == a)) back = false; continue; } why = R.nonsense(o); if (!why && a.held == w && (m == RM_LEFT || m == RM_RIGHT) && (R.quarter(o) != ((R.quarter(a) + (m == RM_RIGHT ? 1 : 3)) & 3) || R.grip(o, w) != R.grip(a, w))) why = "the ladder turns the wrong way"; if (why) break; trapped += R.stuck(o, 0) || R.stuck(o, 1); lifted += m == RM_UP && R.rides(o, 1 - w); if (seen.insert(o.key()).second) q.push_back(o); } }
    want(std::string("test room: ") + std::to_string(q.size()) + " positions, " + (why ? why : "none of them nonsense"), !why); bad += why != 0; ok("a refused step changes nothing", back); ok("both men can do exactly the same", same); ok("somebody was trapped and somebody was lifted on the way", trapped > 0 && lifted > 0); return bad;
}
