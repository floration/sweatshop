// dev.h - F1: money, tools, breath, whole trees and the forest itself, for trying things out. Part of Game (game.h).
#pragma once

enum Dev { D_100, D_1K, D_10K, D_100K, D_BROKE, D_FRESH, D_TIRELESS, D_FAST, D_FELL, D_FELLALL, D_WORKUP, D_CLEAR, D_LAST, D_REGROW, D_AHEAD, D_BACK, D_COUNT };   // left column. The right one: everything, nothing, then the catalog

inline void Game::openDev(Screen from) {
    endLift(); sc = SC_DEV; back = from; sel = 0; if (!devOpened && savePath[0]) { char o[640]; snprintf(o, sizeof o, "%s.before_dev", savePath); save(); CopyFileA(savePath, o, FALSE); } devOpened = true; // the way it was before anybody meddled with it
}
inline bool Game::stands(int i) const { const WTree& t = w.trees[i]; return !t.down && !t.st && (t.live < 0 || live[t.live]->t.state == CutTree::STAND); }
inline void Game::devOwn(int i, bool on) {
    own[i] = on; if (i == I_LONGBAR && on) own[I_CHAIN] = true; if (i == I_CHAIN && !on) own[I_LONGBAR] = false; setTool(hasTool(tool) ? tool : (int)T_HATCHET);
    if (st.kind && !own[st.kind == 2 ? I_SPLITTER : I_BLOCK]) { const vec3 was = st.p; while (Log* g = onStation()) { g->on = 0; g->up = false; g->b.kick(V(0, 0, 0), g->b.p); } st = Station(); wakeNear(was, 1.6f); }
}
inline void Game::devFell(int i) { WTree& T = w.trees[i]; if (!stands(i)) return; if (T.live >= 0) forget(T.live); T.dir = atan2f(T.p.z - pos.z, T.p.x - pos.x); count(i, 0); }   // away from you
inline int Game::devWorkUp() { // everything on the ground, paid in full
    std::vector<int> all; for (auto& f : fells) all.push_back(f.first); Audio* quiet = a; a = 0; float sum = 0; for (int wi : all) { Fell& f = fells[wi]; float s = 0; for (Log* g : logs) if (g->wi == wi && !g->done) s += shareOf(*g); sum += treePay(w.trees[wi].d) * f.mul * s * PAYK * FIREK; f.limbs = 0; for (size_t k = logs.size(); k-- > 0;) if (logs[k]->wi == wi && !logs[k]->done) dropLog(k); clearedCheck(wi); }
    sum += waiting(); car = Cart(); for (size_t k = logs.size(); k-- > 0;) if (logs[k]->done) { logs[k]->car = false; dropLog(k); } while (!brush.empty()) dropBrush(brush.size() - 1); a = quiet; purse += sum; const int whole = (int)purse; purse -= whole; money += whole; earned += whole; return (int)all.size();
}
inline int Game::devClear(int n, int keepNear) { // the nearest ones are gone, only their stumps are left
    std::vector<std::pair<float, int>> v; for (int i = 0; i < total(); i++) if (stands(i)) v.push_back({ hypotf(w.trees[i].p.x - pos.x, w.trees[i].p.z - pos.z), i }); std::sort(v.begin(), v.end()); int k = 0;
    for (size_t j = keepNear; j < v.size() && k < n; j++, k++) { WTree& T = w.trees[v[j].second]; if (T.live >= 0) forget(T.live); T.st = 3; T.ang = T.om = 0; T.stump = 0.10f + T.d.D * 0.4f; T.down = T.cleared = true; T.lies = false; felled++; cleared++; } return k;
}
inline void Game::devRegrow() { clearLumps(-1); clearLogs(); st = Station(); while (!live.empty()) forget((int)live.size() - 1); for (WTree& t : w.trees) { t.st = 0; t.ang = t.om = t.stump = 0; t.down = t.lies = t.cleared = false; } felled = cleared = 0; finished = false; doneT = 0; }
inline void Game::devJump(float d) { const float z = clampf(pos.z + d, World::FZ0 + 3, World::FZ1 - 3); pos = V(World::trailX(z), w.ground(World::trailX(z), z), z); vel = V(0, 0, 0); hover = -1; hlog = 0; }

inline void Game::devDo(int k) {
    char b[120] = ""; switch (k) {
    case D_100: money += 100; break; case D_1K: money += 1000; break; case D_10K: money += 10000; break; case D_100K: money = tmin(money + 100000, 999999999); break; case D_BROKE: money = 0; break;
    case D_FRESH: for (float& e : edge) e = 1; sharp = fuel = sw.wind = 1; snprintf(b, sizeof b, "Sharp, full and rested."); break;
    case D_TIRELESS: devTireless = !devTireless; break; case D_FAST: devFast = !devFast; break;
    case D_FELL: { int i = hover >= 0 && stands(hover) ? hover : -1; float m = 1e9f; if (i < 0) for (int j = 0; j < total(); j++) { const float d = hypotf(w.trees[j].p.x - pos.x, w.trees[j].p.z - pos.z); if (d < m && stands(j)) { m = d; i = j; } } if (i >= 0) { devFell(i); snprintf(b, sizeof b, "Felled: %s, %.0f cm.", SPEC[w.trees[i].d.sp].name, w.trees[i].d.D * 100); } else snprintf(b, sizeof b, "Nothing stands any more."); break; }
    case D_FELLALL: { int n = 0; for (int j = 0; j < total(); j++) if (stands(j) && hypotf(w.trees[j].p.x - pos.x, w.trees[j].p.z - pos.z) < 15) { devFell(j); n++; } snprintf(b, sizeof b, "%d felled.", n); break; }
    case D_WORKUP: { const int m = money, n = devWorkUp(); snprintf(b, sizeof b, "%d worked up, $%s.", n, num(money - m).c_str()); break; }
    case D_CLEAR: snprintf(b, sizeof b, "%d gone.", devClear(300, 0)); break;
    case D_LAST: { devWorkUp(); snprintf(b, sizeof b, "%d gone.", devClear(total(), 1)); break; }
    case D_REGROW: devRegrow(); snprintf(b, sizeof b, "All %s stand again.", num(total()).c_str()); break;
    case D_AHEAD: devJump(100); break; case D_BACK: devJump(-100); break;
    case D_COUNT: case D_COUNT + 1: for (int i = 0; i < I_COUNT; i++) devOwn(i, k == D_COUNT); break;
    default: devOwn(k - D_COUNT - 2, !own[k - D_COUNT - 2]); }
    devNote = b; dirty = true; nearLeftT = 0; toasts.clear(); noteT = 0; snd(S_TICK, 0.3f);
}

inline void Game::devMenu() {
    static const char* const L[D_COUNT] = { "Add $100", "Add $1,000", "Add $10,000", "Add $100,000", "Take all the money", "Sharpen, refuel, rest", "Never tire, dull or run dry", "Walk four times as fast", "Fell the nearest tree", "Fell all within 15 m", "Work up and sell all that lies", "Clear the 300 nearest trees", "Clear all but one tree", "Grow the forest back", "Jump 100 m up the trail", "Jump 100 m back" };
    const int N = D_COUNT + 2 + I_COUNT; rect(0, 0, W, H, rgba(0.02f, 0.018f, 0.012f, 0.55f)); const float x = 92 * S, x2 = W * 0.56f, y = H * 0.07f, y0 = y + 84 * S, rh = 32 * S, sz = 18 * S; text(x, y, 44 * S, "Dev menu", CREAM); kerf(x - 4 * S, y + 60 * S, x + 300 * S, y + 60 * S, 5 * S, ORANGE); std::string s = "$" + num(money); text(W - x, y + 6 * S, 34 * S, s.c_str(), CREAM, 2);
    sel = clampi(sel, 0, N - 1); const bool rightCol = sel >= D_COUNT; const int c0 = rightCol ? D_COUNT : 0, cn = rightCol ? N - D_COUNT : (int)D_COUNT; const int was = sel; if (in.hit[VK_DOWN] || in.hit['S']) sel = c0 + (sel - c0 + 1) % cn; if (in.hit[VK_UP] || in.hit['W']) sel = c0 + (sel - c0 + cn - 1) % cn; if (!rightCol && (in.hit[VK_RIGHT] || in.hit['D'])) sel = tmin(D_COUNT + sel, N - 1); if (rightCol && (in.hit[VK_LEFT] || in.hit['A'])) sel = tmin(sel - D_COUNT, D_COUNT - 1); int go = -1;
    for (int i = 0; i < N; i++) {
        const bool rt = i >= D_COUNT; const float cx = rt ? x2 : x, end = rt ? W - x : x2 - 70 * S, yy = y0 + (rt ? i - D_COUNT : i) * rh; const bool over = in.mx > cx - 30 * S && in.mx < end + 14 * S && in.my > yy - 6 * S && in.my <= yy - 6 * S + rh; if (over && in.moved) sel = i; if (over && in.lhit) { sel = go = i; in.lhit = false; }
        const bool on = sel == i; if (on) kerf(cx - 34 * S, yy + sz * 0.5f, cx - 9 * S, yy + sz * 0.5f, 8 * S, ORANGE); const int it = i - D_COUNT - 2; const char* n = !rt ? L[i] : it == -2 ? "Own everything" : it == -1 ? "Own nothing" : ITEMS[it].name; text(cx, yy, sz, n, on ? CREAM : DIM); int v = it >= 0 ? own[it] : i == D_TIRELESS ? devTireless : i == D_FAST ? devFast : -1; if (v >= 0) text(end, yy, sz, it >= 0 ? (v ? "yours" : "no") : v ? "on" : "off", v ? ORANGE : withA(DIM, 0.6f), 2); }
    if (sel != was) snd(S_TICK, 0.15f); if (in.hit[VK_RETURN] || in.hit[VK_SPACE]) { go = sel; in.hit[VK_RETURN] = in.hit[VK_SPACE] = false; } if (go >= 0) devDo(go);
    text(W * 0.5f, H - 40 * S, 14 * S, devNote.empty() ? "Enter or click. The arrow keys move between the two lists. F1 goes back." : devNote.c_str(), devNote.empty() ? DIM : CREAM, 1);
    if (in.hit[VK_F1] || in.hit[VK_ESCAPE]) { in.hit[VK_F1] = in.hit[VK_ESCAPE] = false; sc = back; sel = 0; devNote.clear(); if (dirty) save(); }
}
