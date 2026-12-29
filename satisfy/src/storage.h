// storage.h - shared storage: a powered Storage Core turns every chest on its power network into one big store.
// Nothing is kept here. Items stay in the chests, so breaking a core or losing power never loses anything.
#pragma once
#include "game.h"

// Called at the end of powerNets: which networks have a working core, and which chests are on them.
void Game::storageNets() {
    bool core[64] = {}; for (auto& c : netChest) c.clear();
    for (size_t i = 0; i < ms.size(); i++) { Mach& m = ms[i]; if (!m.alive || m.net < 0 || m.net > 63) continue; if (m.type == CHEST) netChest[m.net].push_back((int)i); else if (m.type == STORECORE) core[m.net] = true; }
    for (int n = 0; n < 64; n++) netOn[n] = core[n] && netSup[n] > 0 && netSup[n] >= netDem[n] * 0.3f;
}
int Game::openNet() const { if (screen != SC_MACH || openM < 0 || openM >= (int)ms.size()) return -1; const Mach& m = ms[openM]; return m.alive && m.type >= STORECORE && m.type <= EXPORTER ? storeNet(m) : -1; }
// The list is up to half a second old, so every chest is checked again before it is touched.
template<class F> static void eachChest(Game& g, int net, F f) { if (net < 0 || net > 63 || !g.netOn[net]) return; for (int i : g.netChest[net]) { if (i >= (int)g.ms.size()) continue; Mach& m = g.ms[i]; if (m.alive && m.type == CHEST && m.net == net && !f(m)) return; } }
int Game::netCount(int net, int id) { int n = 0; eachChest(*this, net, [&](Mach& m) { for (auto& s : m.s) if (s.n && s.id == id) n += s.n; return true; }); return n; }
// Both return a number of items: what did not fit, and what was taken out.
int Game::netAdd(int net, int id, int n) {
    if (id <= 0 || id >= I_COUNT || !ID[id].stack) return n; int mx = ID[id].stack;
    eachChest(*this, net, [&](Mach& m) { for (auto& s : m.s) if (n > 0 && s.n && s.id == id && s.n < mx) { int k = tmin(n, mx - s.n); s.n += (u16)k; n -= k; } return n > 0; });
    if (n > 0) eachChest(*this, net, [&](Mach& m) { n = addTo(m.s, 30, id, n); return n > 0; }); return n;
}
int Game::netTake(int net, int id, int n) { int got = 0; eachChest(*this, net, [&](Mach& m) { for (int i = 29; i >= 0 && got < n; i--) { Stack& s = m.s[i]; if (!s.n || s.id != id) continue; int k = tmin(n - got, (int)s.n); s.n -= (u16)k; got += k; if (!s.n) s.id = 0; } return got < n; }); return got; }

// What the open terminal (or port) can see, counted fresh.
void Game::tally() {
    int net = openNet(); if (net < 0) { if (stockOn) memset(stock, 0, sizeof stock); stockOn = false; return; } stockOn = true; memset(stock, 0, sizeof stock); netSlots = netUsed = netChests = 0;
    eachChest(*this, net, [&](Mach& m) { netChests++; for (auto& s : m.s) { netSlots++; if (s.n && s.id < I_COUNT) { netUsed++; stock[s.id] += s.n; ever[s.id] = true; } } return true; });
}
int Game::netPut(int id, int n) { int net = openNet(); if (net >= 0) n = netAdd(net, id, n); tally(); return n; }
// Empties the bag into storage, hotbar aside: everything, or only what storage already has some of. Returns how many moved.
int Game::netStash(bool all) { int net = openNet(), moved = 0; if (net < 0) return 0; tally(); for (int i = 10; i < NINV; i++) { Stack& s = inv[i]; if (!s.n || (!all && !stock[s.id])) continue; int left = netAdd(net, s.id, s.n); moved += s.n - left; s.n = (u16)left; if (!left) s.id = 0; } tally(); return moved; }
const char* Game::whyOff(const Mach& m) { if (m.net < 0) return "No power pylon within 8 blocks."; if (netOn[m.net]) return "Online."; for (auto& o : ms) if (o.alive && o.type == STORECORE && o.net == m.net) return "Offline. Not enough power."; return "Offline. No Storage Core on this network."; }

void Game::openRemote() {
    if (charge < 1) { toast("The remote is flat. Stand by a powered terminal to charge it.", 0xff5090ff, I_REMOTE); sui(S_DENY); return; }
    Mach* m = machAt(linkPos.x, linkPos.y, linkPos.z); if (!m || m->type != TERMINAL) { m = 0; for (auto& o : ms) if (o.alive && o.type == TERMINAL) { m = &o; break; } }
    if (!m) { toast("The remote needs a Terminal to talk to.", 0xffffffff, TERMINAL); sui(S_DENY); return; } if (storeNet(*m) < 0) { toast("Your storage is offline. Check its power.", 0xff5090ff, STORECORE); sui(S_DENY); return; }
    openM = (int)(m - ms.data()); screen = SC_MACH; viaRemote = true; termT = 0; storageTick(0); sui(S_UI);
}
// The remote's battery, and which benches stand near the open terminal so it can craft with them.
void Game::storageTick(float dt) {
    bool open = screen == SC_MACH && openM >= 0 && openM < (int)ms.size() && ms[openM].alive && ms[openM].type == TERMINAL; if (!open) viaRemote = false;
    if (open) { Mach& m = ms[openM]; linkPos = { m.x, m.y, m.z }; termT -= dt; if (termT <= 0) { termT = 0.5f; memset(termSt, 0, sizeof termSt); for (int k = -4; k <= 4; k++) for (int j = -3; j <= 4; j++) for (int i = -4; i <= 4; i++) termSt[w.get(m.x + i, m.y + j, m.z + k)] = true; } }
    if (viaRemote) { charge -= dt; if (charge <= 0) { charge = 0; viaRemote = false; screen = SC_NONE; toast("The remote ran out of charge.", 0xff5090ff, I_REMOTE); } }
    else if (charge < 100 && hasItem(I_REMOTE)) for (auto& m : ms) if (m.alive && m.type == TERMINAL && storeNet(m) >= 0 && len(V(m.x + 0.5f, m.y + 0.5f, m.z + 0.5f) - pos) < 10) { charge = tmin(100.0f, charge + dt * 5); break; }
    tally();
}
// An export port hands its item to each machine or belt touching it, four times a second, and never stuffs a machine with more than 20.
void Game::exportTick(Mach& m, float dt) {
    int net = storeNet(m); if (net < 0 || !m.recipe || m.recipe >= I_COUNT) return; m.t += dt * 4; if (m.t < 1) return; m.t = 0;
    for (int d = 0; d < 6; d++) { int x, y, z; dirv(d, x, y, z); Mach* t = machAt(m.x + x, m.y + y, m.z + z); if (!t) continue;
        if (t->type == BELT) { int bx, by, bz; dirv(t->dir, bx, by, bz); if (bx == -x && by == -y && bz == -z) continue; }
        else if (t->type != SMELTER && t->type != GENERATOR && t->type != ASSEMBLER && t->type != CONDENSER && t->type != FARMER && t->type != FORESTER) continue; else { if (t->type == SMELTER && !isOre(m.recipe)) continue; int has = 0; for (auto& s : t->s) if (s.id == m.recipe) has += s.n; if (has >= 20) continue; }
        if (!netCount(net, m.recipe)) return; if (accept(*t, m.recipe, -1)) netTake(net, m.recipe, 1); }
}

// ---------------------------------------------------------------- buckets
// The first liquid you are looking at, or with source set, the first still block of it.
bool Game::liquidAhead(iv3& o, bool source) { vec3 e = eye(), f = look(); for (float t = 0; t < 5.4f; t += 0.05f) { iv3 c = ::fl(e + f * t); int k = w.fl(c.x, c.y, c.z); if ((k & F_LIQ) && (!source || w.get(c) == liqOf(w.get(c)))) { o = c; return true; } if (w.solidAt(e + f * t)) return false; } return false; }
void Game::useBucket() {
    if (!in->rmbHit) return; Stack& s = inv[sel]; iv3 p; bool liq = liquidAhead(p); auto become = [&](int id) { if (s.n <= 1) { s.id = (u16)id; s.n = 1; ever[id] = true; } else { useHeld(); giveOrSpill(id, 1); } swingT = 1; };
    if (s.id == I_BUCKET) { if (!liquidAhead(p, true)) { toast(liq ? "That's running. Scoop it up where it starts." : "Look at water or lava to scoop it up."); return; } bool hot = w.get(p) == LAVA; w.set(p, AIR); become(hot ? I_LAVABUCKET : I_WATERBUCKET); sfx(hot ? S_FIRE : S_SPLASH, ctr(p), 0.5f, hot ? 0.6f : 1.3f); return; }
    u8 b = s.id == I_LAVABUCKET ? LAVA : WATER;
    if (liq && liqOf(w.get(p)) != b) { if (overlapsPlayer(p)) return; w.set(p, BASALT); become(I_BUCKET); sfx(S_ICE, ctr(p), 0.6f, 0.6f); puff(ctr(p), 0xffd0d0d0, 14, 1.5f, 0.2f, false, -2, 1); return; }
    if (!hasTgt) return; p = tprev; u8 at = w.get(p); if ((BD[at].fl & F_CROSS) && !(BD[at].fl & F_SOLID)) { breakBlock(p.x, p.y, p.z); at = w.get(p); }
    if (!(at == AIR || (liqOf(at) == b && at != b)) || (unsigned)p.x > 255 || (unsigned)p.z > 255 || p.y < 1 || p.y >= WTOP - 2) { toast("No room to pour it there."); return; } w.set(p, b); become(I_BUCKET); sfx(b == LAVA ? S_FIRE : S_SPLASH, ctr(p), 0.6f, b == LAVA ? 0.6f : 1);
}
