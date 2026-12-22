#pragma once
// Items: the bag (6x4), the three slots on the screen, and what each item does.
// A new item is one line in ITEMS, its effect in useItem (active) or an equipped() check (passive),
// and a room for it in devmap.h (it gets an empty one there until then).
struct ItemDef { const char* name; const char* what; const char* icon; bool active; };
enum { IT_PLANK, IT_SHOES, IT_RAFT, IT_CLOUD, IT_WINGS, IT_N };
static const ItemDef ITEMS[IT_N] = {
    { "PLANK", "Covers a hole's first tile.", "IconPlank", false },
    { "HOP SHOES", "Jump 1.5 tiles. Even up a ledge.", "IconShoe", true },
    { "RAFT", "Carries you over water.", "IconRaft", false },
    { "CLOUD", "Float over holes & water for 1 second.", "IconCloud", true },
    { "WATER WINGS", "Swim without drowning.", "IconWings", false },
};
static const int INV_W = 6, INV_H = 4, INV_N = INV_W * INV_H, SLOT_N = 3, SLOT_W = 18, SLOT_X = GW - SLOT_N * SLOT_W, TILE = 16;   // no button names anywhere on the screen: goochie doesn't want them
// the bag's other page: what you attack with, one at a time
struct WeaponDef { const char* name; const char* what; const char* icon; };
enum { WP_SWORD, WP_BALL, WP_N };
static const WeaponDef WEAPONS[WP_N] = {
    { "SWORD", "Swings at what's in front of you.", "IconSword" },
    { "BALL", "Shoot one way, walk another.", "IconBall" },
};
static const int PAGE_N = 2, PAGE_T = 10;   // items, weapons; how many steps a page takes to scroll in
struct Inventory { int item[INV_N], slot[SLOT_N], cur = 0, flash[SLOT_N] = {}, rep = 0, page = 0, weapon = WP_SWORD, wcur = 0, scroll = 0, from = 1; Inventory() { for (int& i : item) i = -1; for (int& i : slot) i = -1; } };
static Inventory g_inv;                 // apart from G: dying or starting over keeps it
static int slotOf(int id) { for (int i = 0; i < SLOT_N; i++) if (id >= 0 && g_inv.slot[i] == id) return i; return -1; }
static bool equipped(int id) { return slotOf(id) >= 0; }

// ---- the plank ----
// a run of pit through px,py along one axis: at most a tile of it, with ground at both ends
static bool gapAt(int px, int py, bool ns, int& a, int& b) {
    auto at = [&](int k) { return colAt(G.R, ns ? px : px + k, ns ? py + k : py); }; if (at(0) != C_PIT) return false;
    a = b = 0; while (b - a < TILE && at(a - 1) == C_PIT) a--; while (b - a < TILE && at(b + 1) == C_PIT) b++;
    auto ground = [&](int c) { return !blocks(c, WHO_PLAYER) && c != C_WATER && c != C_PIT; };
    if (b - a >= TILE || !ground(at(a - 1)) || !ground(at(b + 1))) return false;
    a += ns ? py : px; b += ns ? py : px; return true;
}
// where trenches meet neither run ends at ground: there each way has to reach ground or a plain stretch of trench within the tile
static bool bendAt(int px, int py, bool ns, int& a, int& b) {
    int lo[2], hi[2]; if (colAt(G.R, px, py) != C_PIT) return false;
    for (int q = 0; q < 2; q++) {
        auto ends = [&](int k) { int x = q ? px : px + k, y = q ? py + k : py, u, v, c = colAt(G.R, x, y); return c == C_PIT ? gapAt(x, y, !q, u, v) : !blocks(c, WHO_PLAYER) && c != C_WATER; };
        lo[q] = hi[q] = 0; while (hi[q] - lo[q] < TILE && !ends(lo[q] - 1)) lo[q]--; while (hi[q] - lo[q] < TILE && !ends(hi[q] + 1)) hi[q]++;
        if (hi[q] - lo[q] >= TILE) return false;
    }
    a = lo[ns] + (ns ? py : px); b = hi[ns] + (ns ? py : px); return true;
}
// can a plank carry px,py? ns: the way to try first, and on return the way it lies
static bool plankAt(int px, int py, bool& ns, int& a, int& b) {
    if (gapAt(px, py, ns, a, b)) return true; if (gapAt(px, py, !ns, a, b)) { ns = !ns; return true; } return bendAt(px, py, ns, a, b);
}
// a wider hole, walked into: the first tile of it, from the nearest edge with ground. ns as above
static bool edgeAt(int px, int py, bool& ns, int& a, int& b) {
    if (colAt(G.R, px, py) != C_PIT) return false;
    for (int q = 0; q < 2; q++) {
        bool v = q ? !ns : ns; auto at = [&](int k) { return colAt(G.R, v ? px : px + k, v ? py + k : py); }; bool open[2] = { true, true };
        for (int k = 1; k <= TILE; k++) for (int i = 0; i < 2; i++) {
            int s = i ? 1 : -1, c = at(k * s); if (!open[i] || c == C_PIT) continue; open[i] = false; if (blocks(c, WHO_PLAYER) || c == C_WATER) continue;
            int e = (k - 1) * s, f = e; while (abs(f - e) < TILE - 1 && at(f - s) == C_PIT) f -= s;
            a = tmin(e, f) + (v ? py : px); b = tmax(e, f) + (v ? py : px); ns = v; return true;
        }
    }
    return false;
}
static const int PLANK_T = 6;
static Plank* curPlank() { for (auto& k : G.planks) if (k.on) return &k; return 0; }
static bool covers(const Plank& k, int px, int py) { int l = k.ns ? py : px, s = (k.ns ? px : py) - k.at; return l >= k.a && l <= k.b && s >= -TILE / 2 && s < TILE / 2; }
static bool onPlank(int px, int py) { Plank* k = curPlank(); return k && equipped(IT_PLANK) && covers(*k, px, py); }
// does the pit go on past the side of the plank (s: -1 or 1) next to px,py?
static bool openSide(const Plank& k, int px, int py, int s) { int e = k.at + (s > 0 ? TILE / 2 : -TILE / 2 - 1); return colAt(G.R, k.ns ? e : px, k.ns ? py : e) == C_PIT; }
// would a step to x,y take you off the plank and over the pit? It only leads across: the open sides hold you
static bool offPlank(int x, int y) {
    Player& p = G.p; Plank* k = curPlank(); if (!k || colAt(G.R, p.x, p.y - 3) != C_PIT || !onPlank(p.x, p.y - 3) || colAt(G.R, x, y - 3) != C_PIT) return false;
    if (!covers(*k, x, y - 3)) return true; int was = (k->ns ? p.x : p.y - 3) - k->at, now = (k->ns ? x : y - 3) - k->at;
    return abs(now) > 4 && abs(now) > abs(was) && openSide(*k, x, y - 3, now > 0 ? 1 : -1);
}
static bool walkFits(int x, int y) { return playerFits(G.R, x, y) && !offPlank(x, y); }
// stepping on near its edge eases you onto the middle, a pixel at a time
static void plankEase() {
    Player& p = G.p; Plank* k = curPlank(); if (!k || colAt(G.R, p.x, p.y - 3) != C_PIT || !onPlank(p.x, p.y - 3)) return;
    int o = (k->ns ? p.x : p.y - 3) - k->at, s = o > 0 ? 1 : -1; if (abs(o) <= 4 || !openSide(*k, p.x, p.y - 3, s)) return;
    int x = p.x - (k->ns ? s : 0), y = p.y - (k->ns ? 0 : s); if (walkFits(x, y)) { p.x = x; p.y = y; }
}
// Lays a plank a few steps before you get there. It takes one tile of the gap, counted from the gap's end, and stays
// on that tile until you are back on the ground; then it is pulled in and can go somewhere else.
static void plankTick() {
    Player& p = G.p; int x = p.x, y = p.y - 3, a = 0, b = 0, qx = x, qy = y; bool lay = false, keep = false, ns = p.dir <= DIR_N, up = p.air || p.hop || p.hover; Plank* cur = curPlank();
    if (up) G.walked = false; else if (colAt(G.R, x, y) != C_PIT) G.walked = true;   // coming down in a hole from a jump or a cloud isn't walking into it
    if (equipped(IT_PLANK)) {
        if (!up && colAt(G.R, x, y) != C_PIT) {
            if (cur) cur->held = false;
            for (int s = 1; s <= 11; s++) if (colAt(G.R, x + DX[p.dir] * s, y + DY[p.dir] * s) == C_PIT) { qx = x + DX[p.dir] * s; qy = y + DY[p.dir] * s; if (cur && covers(*cur, qx, qy)) keep = true; else lay = plankAt(qx, qy, ns, a, b) || edgeAt(qx, qy, ns, a, b); break; }
            if (cur && !lay && !keep) { int l = cur->ns ? y : x, o = (cur->ns ? x : y) - cur->at; keep = l >= cur->a - 7 && l <= cur->b + 7 && abs(o) <= TILE / 2; }
        }
        else if (cur && cur->held && !p.hover) keep = true;   // also while you jump off it: there is only the one
        else if (!up && G.walked) { if (cur && covers(*cur, x, y)) keep = cur->held = true; else lay = plankAt(x, y, ns, a, b) || edgeAt(x, y, ns, a, b); }
    }
    int me = ns ? y : x;
    if (cur && !keep) { int l = cur->ns ? y : x; cur->on = false; cur->from = l * 2 <= cur->a + cur->b ? -1 : 1; cur = 0; }
    if (lay) {
        int l = ns ? qx : qy, lo = l, hi = l; auto pit = [&](int k) { return colAt(G.R, ns ? k : qx, ns ? qy : k) == C_PIT; }; while (pit(lo - 1)) lo--; while (pit(hi + 1)) hi++;
        int at = hi - lo < TILE ? (lo + hi + 1) / 2 : tmin(lo + (l - lo) / TILE * TILE + TILE / 2, hi + 1 - TILE / 2); bool in = colAt(G.R, x, y) == C_PIT;
        for (auto& k : G.planks) if (k.ns == ns && k.a == a && k.b == b && k.at == at) cur = &k;
        if (!cur) { G.planks.push_back({ a, b, at, me * 2 <= a + b ? -1 : 1, in ? PLANK_T : 0, ns, true, false }); cur = &G.planks.back(); sfx(SFX_PLANK); }
        cur->on = true; cur->held = in;
    }
    for (auto& k : G.planks) { if (k.on) { if (k.t < PLANK_T) k.t++; } else k.t--; }
    G.planks.erase(std::remove_if(G.planks.begin(), G.planks.end(), [](const Plank& k) { return !k.on && k.t <= 0; }), G.planks.end());
}
static void drawPlanks(int ox, int oy) {
    for (auto& k : G.planks) {
        int m = (k.a + k.b + 1) / 2, n = 24 * k.t / PLANK_T, s = m - 12 + (k.from > 0 ? 24 - n : 0);
        if (k.ns) { Clip c(ox + k.at - 8, oy + s, 16, n); drawSprite(spr("PlankDown"), 0, ox + k.at, oy + m); }
        else { Clip c(ox + s, oy + k.at - 9, n, 18); drawSprite(spr("PlankAcross"), 0, ox + m, oy + k.at + 5); }
    }
}

// ---- the raft ----
static const int RAFT_T = 8;
static bool stepPx(int dx, int dy);
static bool inRaft(int px, int py) { const Raft& r = G.raft; return r.on && px >= r.x && px < r.x + TILE && py >= r.y && py < r.y + TILE; }
static bool onRaft(int px, int py) { return equipped(IT_RAFT) && inRaft(px, py); }
// how much of your body is over it, 0 to 1
static float raftCover() {
    const Raft& r = G.raft; int w = (int)P.set.boxW, h = (int)P.set.boxH, x0 = G.p.x - w / 2, y0 = G.p.y - h;
    int a = tmin(x0 + w, r.x + TILE) - tmax(x0, r.x), b = tmin(y0 + h, r.y + TILE) - tmax(y0, r.y); return r.on && a > 0 && b > 0 ? a * b / (float)(w * h) : 0;
}
// collision at a pixel of this room, or of the room next door
static int colNear(int px, int py) {
    int cx = px >> 3, cy = py >> 3; if (G.R.in(cx, cy)) return G.R.col[(size_t)cy * G.R.w + cx];
    int n = P.roomAt(G.R.map, cx + G.R.x, cy + G.R.y); if (n < 0) return C_SOLID; const Room& q = P.rooms[n]; return colAt(q, px + (G.R.x - q.x) * 8, py + (G.R.y - q.y) * 8);
}
static bool afloat(int x, int y) { for (int k = 0; k < 16; k++) if (colNear(x + k % 4 * 5, y + k / 4 * 5) != C_WATER) return false; return true; }
// Walking on doesn't walk you straight off the front: that edge holds until you let go of the way you boarded.
static bool raftEdge(int dx, int dy) {
    const Raft& r = G.raft; int x = G.p.x, y = G.p.y - 3;
    return r.on && r.held && r.grip && dx == DX[r.dir] && dy == DY[r.dir] && onRaft(x, y) && !inRaft(x + dx, y + dy) && colNear(x + dx, y + dy) == C_WATER;
}
// puts it on the tile of water at px,py that lies nearest to you; false when there isn't a whole tile of it
static bool layRaft(int px, int py) {
    int best = 9999, bx = 0, by = 0, my = G.p.y - (int)P.set.boxH / 2;
    for (int j = -1; j <= 0; j++) for (int i = -1; i <= 0; i++) {
        int x = ((px >> 3) + i) * 8, y = ((py >> 3) + j) * 8, d = abs(x + 8 - G.p.x) + abs(y + 8 - my); bool ok = d < best;
        for (int k = 0; k < 4 && ok; k++) ok = colAt(G.R, x + (k & 1) * 8, y + (k >> 1) * 8) == C_WATER; if (ok) { best = d; bx = x; by = y; }
    }
    if (best == 9999) return false; Raft r; r.x = bx; r.y = by; r.dir = G.p.dir; r.on = true; G.raft = r; sfx(SFX_PLANK); return true;
}
// Lays the raft on the first tile of water you walk up to. With 80% of you on it, it leaves the way you were looking
// when it was laid, and goes on until something other than water is in front. It's gone once you are off it.
static void raftTick() {
    Player& p = G.p; Raft& r = G.raft; int x = p.x, y = p.y - 3, c = colAt(G.R, x, y); bool up = p.air || p.hop || p.hover, aboard = false;
    if (!equipped(IT_RAFT)) { r.on = false; G.dry = c != C_WATER && !up; }
    else if (up) { G.dry = false; if (!r.held || p.hover) r.on = false; }
    else if (c == C_WATER && inRaft(x, y)) { aboard = r.held = true; G.dry = false; if (!r.go && raftCover() >= .8f) r.go = true; }
    else if (c == C_WATER) { r.on = false; if (G.dry) aboard = r.held = layRaft(x, y); G.dry = false; }
    else {
        G.dry = true; if (r.held) r.on = r.held = false; bool keep = raftCover() > 0;
        for (int s = 1; s <= 11; s++) { int qx = x + DX[p.dir] * s, qy = y + DY[p.dir] * s, q = colAt(G.R, qx, qy); if (q == C_WATER) { keep = inRaft(qx, qy) || layRaft(qx, qy) || keep; break; } if (blocks(q, WHO_PLAYER)) break; }
        if (!keep) r.on = false;
    }
    if (aboard && !(r.dir == DIR_S ? g_pad.down : r.dir == DIR_N ? g_pad.up : r.dir == DIR_E ? g_pad.right : g_pad.left)) r.grip = false;
    if (r.on) { if (r.t < RAFT_T) r.t++; } else { if (r.t > 0) r.t--; return; }
    if (!r.go || r.done || p.kb || p.bonk) return;
    int dx = DX[r.dir], dy = DY[r.dir], room = G.room; r.acc += P.set.raftSpeed; int n = (int)r.acc; r.acc -= n;
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < TILE; k += 5) if (colNear(dx ? r.x + (dx > 0 ? TILE : -1) : r.x + k, dy ? r.y + (dy > 0 ? TILE : -1) : r.y + k) != C_WATER) { r.done = true; sfx(SFX_PLANK); return; }
        if (aboard) { stepPx(dx, dy); if (G.mode != M_PLAY || G.room != room) return; }
        r.x += dx; r.y += dy;
    }
}
static void drawRaft(int ox, int oy) {
    const Raft& r = G.raft; if (r.t <= 0) return; int x = ox + r.x, y = oy + r.y, k = RAFT_T - r.t, n = 16 * k / RAFT_T; Clip c(x, y, TILE, TILE);
    if (r.on) drawSprite(spr("Raft"), 0, x + 8 - DX[r.dir] * n, y + 8 - DY[r.dir] * n); else drawSprite(spr("Raft"), 0, x + 8, y + 8 + n);   // slides out from the shore, sinks when it's left
}

// ---- the jump ----
// can you stand k px along the jump? Asked from the takeoff spot, so someone in the way there counts
static bool airFits(int k, int who = WHO_PLAYER) {
    Player& p = G.p; int x = p.x, y = p.y; p.x = p.airX; p.y = p.airY; bool ok = playerFits(G.R, p.airX + p.airDx * k, p.airY + p.airDy * k, true, who); p.x = x; p.y = y; return ok;
}
// k px along the jump: is there ground right under you? Then x,y is the nearest spot on it with room for all of you
static bool settle(int k, int& x, int& y) {
    Player& p = G.p; int ax = p.airX + p.airDx * k, ay = p.airY + p.airDy * k, kx = p.x, ky = p.y, best = 999; auto ground = [&](int a, int b) { int cx = a >> 3, cy = (b - 3) >> 3; if (!G.R.in(cx, cy) || !firm(a, b) || blocks(colAt(G.R, a, b - 3), WHO_PLAYER)) return false; size_t c = (size_t)cy * G.R.w + cx; return G.R.L[0][c].t || G.R.L[1][c].t; };
    if (!ground(ax, ay)) return false; int w = (int)P.set.boxW, h = (int)P.set.boxH; p.x = p.airX; p.y = p.airY;
    for (int j = -8; j <= 8; j++) for (int i = -8; i <= 8; i++) { int a = ax + i, b = ay + j, d = i * i + j * j; if (d < best && a >= w / 2 && a - w / 2 + w <= G.R.w * 8 && b >= h && b <= G.R.h * 8 && ground(a, b) && playerFits(G.R, a, b)) { best = d; x = a; y = b; } }
    p.x = kx; p.y = ky; return best < 999;
}
// Coming down in something at n: the step where you'd be past it, when it is one tile thick (a rock, a sign, a bush) and
// you took off close enough, half a tile away or less. Else -1. People are not for jumping over.
static int pastRock(int n, bool diag) {
    Player& p = G.p; int w = (int)P.set.boxW, h = (int)P.set.boxH, lim = diag ? tmax(w, h) + TILE : (int)P.set.jumpDist + 12;
    auto person = [&](int k) { int x = p.airX + p.airDx * k, y = p.airY + p.airDy * k; for (auto& e : G.ents) if (!e.dead && e.kind == K_NPC) { const Actor& a = P.actors[e.def]; if (x - w / 2 < e.x - a.bw / 2 + a.bw && x - w / 2 + w > e.x - a.bw / 2 && y - h < e.y && y > e.y - a.bh) return true; } return false; };
    int a = n, b = n; while (a > 0 && !airFits(a - 1)) a--; while (b <= lim && !airFits(b)) b++;
    if (b > lim || b - a >= TILE + (p.airDx ? w : h)) return -1;
    for (int k = 0; k <= b; k++) if (person(k)) return -1;
    int x = p.airX + p.airDx * b, y = p.airY + p.airDy * b; if (x < w / 2 || x - w / 2 + w > G.R.w * 8 || y < h || y > G.R.h * 8) return -1;
    size_t c = (size_t)((y - 3) >> 3) * G.R.w + (x >> 3); return G.R.L[0][c].t || G.R.L[1][c].t ? b : -1;   // never out to where nothing is drawn
}
// always the full length, over anything; only the edge of the room cuts it short. Coming down on the rim of a ledge or
// on a rock carries you a little further. What you land in decides the rest: see airTick
static void startJump(int ix, int iy) {
    Player& p = G.p; const Settings& S = P.set; if (!ix && !iy) { ix = DX[p.dir]; iy = DY[p.dir]; }
    float one = ix && iy ? .7071f : 1; int w = (int)S.boxW, h = (int)S.boxH, full = (int)roundf(S.jumpDist * one), lim = (int)roundf((S.jumpDist + 12) * one), n = 0;
    auto inside = [&](int k) { int x = p.x + ix * k - w / 2, y = p.y + iy * k; return x >= 0 && x + w <= G.R.w * 8 && y - h >= 0 && y <= G.R.h * 8; };
    while (n < full && inside(n + 1)) n++;
    p.airX = p.x; p.airY = p.y; p.airDx = ix; p.airDy = iy; p.bounce = p.drop = false;
    if (!airFits(n)) { int k = n; while (k <= lim && inside(k) && airFits(k, WHO_AIR) && !airFits(k)) k++; if (k <= lim && inside(k) && airFits(k)) n = k; else {
        int a, b; bool drop = ix && iy && settle(n, a, b); if (!firm(p.x, p.y)) for (int j = n; j > 0 && !drop; j--) drop = settle(j, a, b);   // from a plank or a raft the first ground will do
        if (!drop && (k = pastRock(n, ix && iy)) > 0) n = k; } }
    if (!((DX[p.dir] && DX[p.dir] == ix) || (DY[p.dir] && DY[p.dir] == iy))) p.dir = iy > 0 ? DIR_S : iy < 0 ? DIR_N : ix > 0 ? DIR_E : DIR_W;
    p.air = 1; p.airLen = tmax(1, (int)roundf((int)S.jumpTime * tmax(n, full) / tmax(1, full) / S.jumpSpeed)); p.airN = n; p.dash = p.charge = p.swing = p.ledge = 0; p.moving = false; p.lastIn = -1; sfx(SFX_HOP);
}
static void airTick() {
    Player& p = G.p; float t = tmin(1.f, p.air / (float)p.airLen); int n = (int)roundf(p.airN * t); p.x = p.airX + p.airDx * n; p.y = p.airY + p.airDy * n; if (p.drop) { p.x = p.airX + (int)roundf((p.dropX - p.airX) * t); p.y = p.airY + (int)roundf((p.dropY - p.airY) * t); } p.z = sinf(t * 3.14159f) * P.set.jumpHigh * (p.bounce ? .5f : 1);
    if (++p.air <= p.airLen) return;
    p.air = 0; p.z = 0; p.slx = p.drop ? 0 : p.airDx; p.sly = p.drop ? 0 : p.airDy; if (p.bounce) { p.bounce = p.drop = false; return; }   // on the ground: holes, water and ice take over from here
    // inside something solid: bounce back the way you came to the first spot with room, 8 px at least. Ground you pass over
    // on the way there catches you
    int m = p.airN; if (airFits(m)) return;
    while (m > 0 && !airFits(m)) m--; m = tmax(0, tmin(m, p.airN - 8)); while (m > 0 && !airFits(m)) m--;
    for (int k = p.airN; k > m; k--) if (settle(k, p.dropX, p.dropY)) { int d = tmax(abs(p.dropX - p.x), abs(p.dropY - p.y)); p.airX = p.x; p.airY = p.y; p.airLen = tmax(6, d * 2 / 3); p.air = 1; p.bounce = p.drop = true; sfx(SFX_BONK); return; }
    p.airX = p.x; p.airY = p.y; p.airDx = -p.airDx; p.airDy = -p.airDy; p.airN -= m; p.airLen = tmax(8, p.airN * 2 / 3); p.air = 1; p.bounce = true; sfx(SFX_BONK);
}

// ---- the cloud ----
// it needs something under you to start from; out over a hole or water it can't be renewed
static bool footing() { int x = G.p.x, y = G.p.y - 3, c = colAt(G.R, x, y); return c == C_PIT ? onPlank(x, y) : c == C_WATER ? onRaft(x, y) : true; }

// a press on slot i; true when it used the step up
static bool useItem(int i, int ix, int iy) {
    int id = g_inv.slot[i]; if (id < 0 || !ITEMS[id].active || (id == IT_CLOUD && !footing())) return false;
    G.p.buf[i] = 0; g_inv.flash[i] = 8;
    switch (id) { case IT_SHOES: startJump(ix, iy); return true; case IT_CLOUD: G.p.hover = (int)P.set.hoverTime; sfx(SFX_HOVER); return false; }
    return false;
}

// ---- the bag ----
static void openInv() { G.mode = M_INV; G.t = 0; g_inv.rep = g_inv.scroll = 0; g_inv.wcur = g_inv.weapon; sfx(SFX_PAGE); }
// past the left or right end is the next page, round and round. The cursor comes in at the near end
static void turnPage(int d) { Inventory& v = g_inv; v.page = (v.page + d + PAGE_N) % PAGE_N; v.from = d; v.scroll = PAGE_T; v.rep = 1; v.cur = v.cur / INV_W * INV_W + (d > 0 ? 0 : INV_W - 1); sfx(SFX_PAGE); }
static void equip(int i) {   // the item under the cursor goes to slot i, or comes off if it is there already
    int id = g_inv.item[g_inv.cur]; if (id < 0) { if (g_inv.slot[i] >= 0) { g_inv.slot[i] = -1; sfx(SFX_CLICK); } return; }
    int was = slotOf(id); if (was == i) { g_inv.slot[i] = -1; sfx(SFX_CLICK); return; }
    if (was >= 0) g_inv.slot[was] = g_inv.slot[i]; g_inv.slot[i] = id; g_inv.flash[i] = 8; sfx(SFX_EQUIP);   // two items on two slots trade places
}
static void invTick() {
    Inventory& v = g_inv; if (g_pad.inv || g_pad.bp) { G.mode = M_PLAY; G.p.lastIn = -1; memset(G.p.buf, 0, sizeof G.p.buf); g_pad.ap = g_pad.bp = false; sfx(SFX_CLICK); return; }
    int dx = (int)g_pad.right - (int)g_pad.left, dy = (int)g_pad.down - (int)g_pad.up; if (v.scroll > 0) v.scroll--; if (!dx && !dy) v.rep = 0;
    else if (v.rep++ == 0 || (v.rep > 16 && v.rep % 6 == 0)) {
        int cx = v.cur % INV_W + dx; if (dx && (v.page || cx < 0 || cx >= INV_W)) turnPage(dx); else if (v.page) { v.wcur = (v.wcur + dy + WP_N) % WP_N; sfx(SFX_CLICK); }
        else { int cy = (v.cur / INV_W + dy + INV_H) % INV_H; v.cur = cy * INV_W + cx; sfx(SFX_CLICK); }
    }
    if (v.page) { if (g_pad.ap && v.weapon != v.wcur) { v.weapon = v.wcur; sfx(SFX_EQUIP); } return; }
    for (int i = 0; i < SLOT_N; i++) if (g_pad.sp[i]) equip(i);
    if (g_pad.ap && v.item[v.cur] >= 0) { int s = slotOf(v.item[v.cur]); for (int i = 0; i < SLOT_N && s < 0; i++) if (v.slot[i] < 0) s = i; if (s >= 0) equip(s); else sfx(SFX_BONK); }
}
// a slot is a flat oval shadow, 14 x 6 in the middle of 18, with the item standing on it
static void slotShade(int x, int y, u32 c) { static const int CUT[6] = { 5, 3, 2, 2, 3, 5 }; for (int j = 0; j < 6; j++) fill(x + CUT[j], y + j, 18 - CUT[j] * 2, 1, c); }
static void icon(const char* name, int x, int y, int k = 1) { int s = spr(name); if (s < 0) return; const Sprite& q = P.sprites[s]; drawSprite(s, 0, x + (8 - q.fw * 4 + q.ox) * k, y + (8 - q.fh * 4 + q.oy) * k, k); }
static void drawSlots() {
    for (int i = 0; i < SLOT_N; i++) {
        int x = SLOT_X + i * SLOT_W + 2, id = g_inv.slot[i]; u32 c = 0x666666; if (g_inv.flash[i] > 0) { g_inv.flash[i]--; c = 0xFFD866; }
        slotShade(x - 1, 10, c); if (id >= 0) icon(ITEMS[id].icon, x, -1);
    }
}
static const int INV_BH = 96;
static void bagCursor(int x, int y, int w) { u32 c = g_tick >> 3 & 1 ? 0xE02840 : 0xFF8090; box(x - 1, y - 1, w + 2, 22, c); box(x, y, w, 20, c); }
static void bagNote(int tx, int gy, const BoxInk& bi, const char* art, const char* a, const char* b, const char* name, const char* what) {
    icon(art, tx, gy, 2); text8(tx + 38, gy + 6, a, bi.fg); text8(tx + 38, gy + 16, b, bi.fg); text8(tx, gy + 36, name, bi.dark ? 0xFF8090 : 0xC02038); std::vector<std::string> l = wrap(what, 13); for (size_t i = 0; i < l.size() && i < 4; i++) text8(tx, gy + 47 + (int)i * 10, l[i], bi.fg);
}
static void bagPage(int page, int gx, int gy, const BoxInk& bi) {
    const Inventory& v = g_inv; u32 pa = bi.bg, ink = bi.fg; int tx = gx + 120, id = v.item[v.cur];
    if (page == 1) {
        for (int i = 0; i < WP_N; i++) { int cy = gy + i * 19; slotShade(gx, cy + 12, v.weapon == i ? 0xFFD866 : mix(ink, pa, 180)); icon(WEAPONS[i].icon, gx + 1, cy); text8(gx + 26, cy + 6, WEAPONS[i].name, v.weapon == i ? ink : mix(ink, pa, 110)); }   // yellow: it's the one in your hand
        const WeaponDef& w = WEAPONS[v.wcur]; bagCursor(gx - 1, gy + v.wcur * 19 - 1, 115); bagNote(tx, gy, bi, w.icon, "IN", v.weapon == v.wcur ? "HAND" : "BAG", w.name, w.what); return;
    }
    for (int i = 0; i < INV_N; i++) { int cx = gx + i % INV_W * 19, cy = gy + i / INV_W * 19; int id = v.item[i]; slotShade(cx, cy + 12, equipped(id) ? 0xFFD866 : mix(ink, pa, 180)); if (id >= 0) icon(ITEMS[id].icon, cx + 1, cy); }   // yellow: it's on a slot
    bagCursor(gx + v.cur % INV_W * 19 - 1, gy + v.cur / INV_W * 19 - 1, 20);
    if (id >= 0) { const ItemDef& d = ITEMS[id]; bagNote(tx, gy, bi, d.icon, d.active ? "PRESS" : "ALWAYS", d.active ? "TO USE" : "ON", d.name, d.what); }
    else text8(tx, gy + 36, "EMPTY", mix(ink, pa, 110));
}
static void drawInv(int x, int y, int frame) {
    const Inventory& v = g_inv; const int w = GW - 16; BoxInk bi = frameBox(x, y, w, INV_BH, frame); u32 dim = mix(bi.fg, bi.bg, 180);
    { Clip c(x + 6, y + 6, w - 12, INV_BH - 12); int off = w * v.scroll * v.scroll / (PAGE_T * PAGE_T) * v.from; bagPage(v.page, x + 9 + off, y + 10, bi); if (v.scroll) bagPage((v.page - v.from + PAGE_N) % PAGE_N, x + 9 + off - w * v.from, y + 10, bi); }
    // the pages: an arrow to either side and a dot for each
    int rx = x + w - 10, ry = y + 8, n = PAGE_N * 6; for (int j = 0; j < 3; j++) { fill(rx - 2 + j, ry + j, 1, 5 - j * 2, bi.fg); fill(rx - n - 5 - j, ry + j, 1, 5 - j * 2, bi.fg); }
    for (int i = 0; i < PAGE_N; i++) fill(rx - n + i * 6 - 1, ry + 1, 3, 3, i == v.page ? 0xFFD866 : dim);
}
