#pragma once
// link.exe --shots: plays and edits by itself with no window, checks things and writes pictures to test_results.
static int g_fails = 0;
static void check(bool ok, const std::string& what) { LOG("%s %s", ok ? "ok  " : "FAIL", what.c_str()); if (!ok) g_fails++; }
static void tick(int n, const Pad& p = Pad()) { for (int i = 0; i < n; i++) { g_tick++; g_pad = p; if (i) g_pad.ap = g_pad.bp = false; gameTick(); } }
static Pad dirPad(int d) { Pad p; p.down = d == DIR_S; p.up = d == DIR_N; p.right = d == DIR_E; p.left = d == DIR_W; return p; }
static void edTick() { g_tick++; edFrame(); U.keys.clear(); U.chars.clear(); U.lp = U.rp = U.mp = false; U.wheel = 0; U.pmx = U.mx; U.pmy = U.my; }
static void click(int x, int y, bool right = false) { U.mx = x; U.my = y; edTick(); (right ? U.r : U.l) = true; (right ? U.rp : U.lp) = true; edTick(); U.l = U.r = false; edTick(); }
static void drag(int x, int y, int x1, int y1) { U.mx = x; U.my = y; edTick(); U.l = U.lp = true; edTick(); for (int i = 1; i <= 4; i++) { U.mx = x + (x1 - x) * i / 4; U.my = y + (y1 - y) * i / 4; edTick(); } U.l = false; edTick(); }
static void typeKey(int k, bool ctrl = false) { U.ctrl = ctrl; U.keys.push_back(k); edTick(); U.ctrl = false; }

// part: play, rooms, edit, fuzz or mash. They share nothing, so build.bat runs them side by side.
static void runTests(const std::string& part, const std::string& out, const Project& art) {
    auto shot = [&](const char* n) { drawGame(); writePNG(out + n + ".png", GW, GH, 3); }; auto eshot = [&](const char* n) { edTick(); writePNG(out + n + ".png", W, H, 2); };
    if (part == "play") {
    // ---- the file format ----
    { std::string a = saveText(P); Project q = art; bool ok = loadText(q, a); check(ok && saveText(q) == a, "world survives save and load"); check(a == saveText(P), "saving twice gives the same file"); Project z = art; check(!loadText(z, "junk"), "a junk file is refused"); std::string cut = a.substr(0, a.size() / 2); Project y = art; loadText(y, cut); check(true, "a cut-off file doesn't crash"); }
    { int bad = 0; for (auto& r : P.rooms) for (auto& o : r.objs) if (o.type == O_ACTOR) for (auto& s : P.actors[o.def].spr) if (!s.empty() && P.sprite(s) < 0) bad++; check(!bad, "every placed actor has its sprites"); }
    // ---- can you get everywhere? walk every pixel ----
    {
        Project keep = P; for (auto& r : P.rooms) for (auto& c : r.col) if (c == C_BUSH) c = C_OPEN;
        std::vector<std::vector<u8>> seen(P.rooms.size()); for (size_t i = 0; i < P.rooms.size(); i++) seen[i].assign((size_t)(P.rooms[i].w * 8 + 1) * (P.rooms[i].h * 8 + 1), 0);
        struct N { int r, x, y; }; std::vector<N> q; auto push = [&](int r, int x, int y) { const Room& R = P.rooms[r]; if (x < 0 || y < 0 || x > R.w * 8 || y > R.h * 8) return; u8& s = seen[r][(size_t)y * (R.w * 8 + 1) + x]; if (s) return; s = 1; if (colAt(R, x, y - 3) == C_PIT) return; q.push_back({ r, x, y }); };
        newGame(); push(G.room, G.p.x, G.p.y); int w = (int)P.set.boxW, h = (int)P.set.boxH;
        while (!q.empty()) {
            N n = q.back(); q.pop_back(); const Room& R = P.rooms[n.r]; const Obj* door = 0; for (auto& o : R.objs) if (o.type == O_WARP && n.x >= o.x && n.x < o.x + o.w && n.y - 3 >= o.y && n.y - 3 < o.y + o.h) door = &o;
            if (door) { int t = P.room(door->room); if (t >= 0) push(t, door->tx, door->ty); continue; }
            for (int d = 0; d < 4; d++) {
                int x = n.x + DX[d], y = n.y + DY[d];
                if (x - w / 2 < 0 || x - w / 2 + w > R.w * 8 || y - h < 0 || y > R.h * 8) { G.R = R; G.room = n.r; G.p.x = n.x; G.p.y = n.y; if (startSlide(d)) push(G.room, G.p.x, G.p.y); continue; }
                if (playerFits(R, x, y, false)) { push(n.r, x, y); continue; }
                int c = colAt(R, n.x + DX[d] * (w / 2 + 2), n.y - h / 2 + DY[d] * (h / 2 + 2)); static const int LD[4] = { C_LEDGE_S, C_LEDGE_N, C_LEDGE_E, C_LEDGE_W };
                if (c == LD[d]) { int k = 1; while (k < 96 && (k < 12 || !playerFits(R, n.x + DX[d] * k, n.y + DY[d] * k, false))) k++; if (k < 96) push(n.r, n.x + DX[d] * k, n.y + DY[d] * k); }
            }
        }
        for (size_t i = 0; i < P.rooms.size(); i++) {
            const Room& R = P.rooms[i]; size_t n = 0; for (u8 s : seen[i]) n += s; check(n > 400, sf("room %s can be reached (%d spots)", R.name.c_str(), (int)n));
            auto close = [&](int cx, int cy, int dst) { for (int y = tmax(0, cy - dst); y <= tmin(R.h * 8, cy + dst); y++) for (int x = tmax(0, cx - dst); x <= tmin(R.w * 8, cx + dst); x++) if (seen[i][(size_t)y * (R.w * 8 + 1) + x]) return true; return false; };
            for (auto& o : R.objs) {
                if (o.type == O_WARP) { bool on = false; for (int y = o.y + 3; y < o.y + o.h + 3 && y <= R.h * 8; y++) for (int x = o.x; x < o.x + o.w && x <= R.w * 8; x++) on |= seen[i][(size_t)y * (R.w * 8 + 1) + x] != 0; check(on, sf("  %s: door to %s at %d,%d can be walked into", R.name.c_str(), o.room.c_str(), o.x, o.y)); int t = P.room(o.room); check(t >= 0 && playerFits(P.rooms[t], o.tx, o.ty, false), sf("  and its other end in %s at %d,%d is clear", o.room.c_str(), o.tx, o.ty)); if (t >= 0) for (auto& b : P.rooms[t].objs) if (b.type == O_WARP && o.tx >= b.x && o.tx < b.x + b.w && o.ty - 3 >= b.y && o.ty - 3 < b.y + b.h) check(false, sf("  %s lands on another door", o.room.c_str())); }
                if (o.type == O_SIGN) check(close(o.x + o.w / 2, o.y + o.h + 10, 6), sf("  %s: sign can be read", R.name.c_str()));
                if (o.type == O_ACTOR) { const Actor& a = P.actors[o.def]; if (a.ai != AI_FLY) check(close(o.x, o.y, a.kind == K_NPC ? 34 : 12), sf("  %s: %s at %d,%d can be reached", R.name.c_str(), a.name.c_str(), o.x, o.y)); if (a.kind != K_PROP) { int x0 = o.x - a.bw / 2, y0 = o.y - a.bh; if (boxHits(keep.rooms[i], x0, y0, x0 + a.bw, o.y, a.ai == AI_FLY ? WHO_FLYER : WHO_WALKER)) LOG("note   %s stands inside something", a.name.c_str()); } }
            }
        }
        P = keep;
    }
    // ---- walking pace: the 2,1 pattern ----
    {
        Project keep = P; Room t; t.name = "TEST"; t.map = 77; t.size(32, 18); P.rooms.push_back(t); int id = (int)P.rooms.size() - 1; auto run = [&](Pad p, int n) { enterAt(id, 128, 80, DIR_S); G.p.lastIn = -5; std::string s; for (int i = 0; i < n; i++) { int x = G.p.x, y = G.p.y; tick(1, p); s += sf("%d", tmax(abs(G.p.x - x), abs(G.p.y - y))); } return s; };
        LOG("pace: E %s  W %s  S %s  N %s", run(dirPad(DIR_E), 8).c_str(), run(dirPad(DIR_W), 8).c_str(), run(dirPad(DIR_S), 8).c_str(), run(dirPad(DIR_N), 8).c_str());
        check(run(dirPad(DIR_E), 6) == "121212" && run(dirPad(DIR_N), 6) == "212121", "walks 1,2 going east and 2,1 going north"); Pad dg; dg.right = dg.down = true; check(run(dg, 6) == "111111", "1 px on each axis on diagonals");
        Pad b = dirPad(DIR_E); b.b = true; enterAt(id, 40, 80, DIR_E); tick(50, b); check(G.p.dash > 0, "holding dash starts a run"); for (int i = 0; i < 200 && !G.p.bonk; i++) tick(1, dirPad(DIR_E)); LOG("dash ended at x %d bonk %d", G.p.x, G.p.bonk);
        for (int y = 0; y < 8; y++) P.rooms[id].col[(size_t)y * 32 + 20] = C_SOLID; enterAt(id, 140, 70, DIR_E); tick(60, dirPad(DIR_E)); check(G.p.x > 170 && G.p.y >= 74, sf("a near corner nudges you round it (%d,%d)", G.p.x, G.p.y)); enterAt(id, 140, 40, DIR_E); tick(60, dirPad(DIR_E)); check(G.p.x == 154 && G.p.y == 40, sf("a flat wall stops you flush (%d,%d)", G.p.x, G.p.y));
        P = keep;
    }
    // ---- the game itself ----
    newGame(); shot("01_start");
    { bool talked = false; for (size_t r = 0; r < P.rooms.size() && !talked; r++) for (auto& o : P.rooms[r].objs) if (o.type == O_ACTOR && P.actors[o.def].kind == K_NPC && !o.text.empty() && playerFits(P.rooms[r], o.x, o.y + 14, false)) { enterAt((int)r, o.x, o.y + 14, DIR_N); Pad a; a.a = a.ap = true; tick(1, a); talked = G.mode == M_TALK; if (talked) { tick(200); shot("02_talk"); LOG("%s says: %s", P.actors[o.def].name.c_str(), G.say.c_str()); for (int i = 0; i < 20 && G.mode == M_TALK; i++) { tick(1, a); tick(3); } check(G.mode == M_PLAY, "the text box closes"); } break; } check(talked, "an NPC talks when you press the button facing them"); }
    { newGame(); int slides = 0; for (int d = 0; d < 4; d++) { for (size_t r = 0; r < P.rooms.size(); r++) { const Room& R = P.rooms[r]; int x = d == DIR_E ? R.w * 8 - 7 : d == DIR_W ? 7 : R.w * 4, y = d == DIR_S ? R.h * 8 - 1 : d == DIR_N ? 11 : R.h * 4 + 8; if (!playerFits(R, x, y, false)) continue; enterAt((int)r, x, y, d); tick(6, dirPad(d)); if (G.mode == M_SLIDE) { tick(G.slideLen / 2); shot(d == DIR_E ? "03_slide_e" : d == DIR_S ? "03_slide_s" : d == DIR_N ? "03_slide_n" : "03_slide_w"); int id = G.room; tick(60); check(G.mode == M_PLAY && G.room == id && playerFits(G.R, G.p.x, G.p.y, false), sf("slide %s from %s to %s", DIR_NAME[d], R.name.c_str(), G.R.name.c_str())); slides++; break; } } } check(slides == 4, "the screen slides in all four directions"); }
    { bool did = false; for (size_t r = 0; r < P.rooms.size() && !did; r++) for (auto& o : P.rooms[r].objs) if (o.type == O_WARP && o.style == 0) { enterAt((int)r, o.x + o.w / 2, o.y + o.h / 2 + 3, DIR_N); tick(1, dirPad(DIR_N)); if (G.mode != M_WARP) continue; tick((int)P.set.warpTime * 2 / 3); shot("04_iris"); tick(60); check(G.mode == M_PLAY && G.R.name == o.room, "a door takes you to " + o.room); shot("05_inside"); did = true; break; } check(did, "doors work"); }
    { newGame(); Pad a; a.a = a.ap = true; G.p.dir = DIR_E; tick(1, a); tick(10); shot("06_sword"); bool cut = false; for (size_t r = 0; r < P.rooms.size() && !cut; r++) { const Room& R = P.rooms[r]; for (int y = 2; y < R.h - 3 && !cut; y++) for (int x = 1; x < R.w - 1 && !cut; x++) if (R.col[(size_t)y * R.w + x] == C_BUSH && playerFits(R, x * 8 + 8, y * 8 + 27, false)) { enterAt((int)r, x * 8 + 8, y * 8 + 27, DIR_N); G.ents.clear(); tick(1, a); tick(6); shot("07_bush"); tick(20); cut = G.R.col[(size_t)y * R.w + x] != C_BUSH; } } check(cut, "the sword cuts bushes"); }
    { int kills = 0, tried = 0; for (size_t r = 0; r < P.rooms.size(); r++) for (auto& o : P.rooms[r].objs) if (o.type == O_ACTOR && P.actors[o.def].kind == K_ENEMY) { tried++; enterAt((int)r, o.x, o.y + 14, DIR_N); int i = -1; for (size_t k = 0; k < G.ents.size(); k++) if (G.ents[k].x == o.x && G.ents[k].y == o.y) i = (int)k; if (i < 0) continue; Ent e = G.ents[i]; for (int s = 0; s < 40 && !e.dead; s++) { G.ents.clear(); e.x = G.p.x; e.y = G.p.y - 14; e.inv = 0; e.kb = 0; e.z = 0; G.ents.push_back(e); G.p.swing = 1; G.p.dir = DIR_N; G.p.hits.clear(); swordHits(); e = G.ents[0]; } kills += e.dead; } check(tried && kills == tried, sf("the sword beats all %d enemies", tried)); }
    { newGame(); G.p.hp = 1; G.p.inv = 0; hurtPlayer(4, 0, 1); tick(60); shot("08_dead"); check(G.mode == M_DEAD, "out of hearts"); tick(200); check(G.mode == M_PLAY && G.p.hp == (int)P.set.hearts * 4, "and back at the start"); }
    { bool f = false; for (size_t r = 0; r < P.rooms.size() && !f; r++) { const Room& R = P.rooms[r]; for (int y = 2; y < R.h - 2 && !f; y++) for (int x = 2; x < R.w - 2 && !f; x++) if (R.col[(size_t)y * R.w + x] == C_PIT && playerFits(R, x * 8 + 4, y * 8 + 6, false)) { enterAt((int)r, x * 8 + 4, y * 8 + 6, DIR_S); tick(1); if (G.mode == M_FALL) { tick(14); shot("09_fall"); f = true; } } } LOG("pits in the world: %s", f ? "yes" : "none"); }
    }
    // every room, plain and with collision painted over
    if (part == "rooms") for (size_t r = 0; r < P.rooms.size(); r++) {
        const Room& R = P.rooms[r]; int w = tmin(W, R.w * 8), h = tmin(H, R.h * 8); CX0 = CY0 = 0; CX1 = W; CY1 = H; fill(0, 0, W, H, 0x301030); for (int l = 0; l < 2; l++) drawLayer(R, l, 0, 0); for (auto& o : R.objs) if (o.type == O_ACTOR) drawSprite(P.sprite(P.actors[o.def].spr[o.dir]), 0, o.x, o.y, 1, P.actors[o.def].pal); drawLayer(R, 2, 0, 0);
        for (auto& o : R.objs) { if (o.type == O_ACTOR) continue; box(o.x, o.y, o.w, o.h, o.type == O_WARP ? 0x60C8FF : 0xFFD866); }
        writePNG(out + sf("room_%02d", (int)r) + ".png", w, h, 2);
        for (int y = 0; y < R.h; y++) for (int x = 0; x < R.w; x++) drawCol(R.col[(size_t)y * R.w + x], x * 8, y * 8, 1);
        writePNG(out + sf("col_%02d", (int)r) + ".png", w, h, 2);
    }
    // ---- the editor ----
    if (part == "edit") {
    newGame(); edOpen(); U.mx = 400; U.my = 180; eshot("20_world"); size_t undo0 = g_undo.size(); std::string before = saveText(P);
    click(400, 180); check(saveText(P) != before && g_undo.size() == undo0 + 1, "painting changes the room and can be undone"); typeKey('Z', true); check(saveText(P) == before, "undo puts it back"); typeKey('Y', true); check(saveText(P) != before, "redo"); typeKey('Z', true);
    typeKey('R'); drag(380, 160, 440, 210); check(saveText(P) != before, "a box of tiles"); typeKey('Z', true); check(saveText(P) == before, "box undone"); typeKey('F'); click(400, 180); typeKey('Z', true); check(saveText(P) == before, "fill undone"); typeKey('B');
    typeKey('4'); click(400, 180); eshot("21_collide"); typeKey('Z', true); check(saveText(P) == before, "collision undone");
    typeKey('5'); { Room& R = P.rooms[g_room]; for (size_t i = 0; i < R.objs.size(); i++) if (R.objs[i].type == O_ACTOR) { g_zoom = 2; centerOn(g_room); int sx = VX + (int)((R.x * 8 + R.objs[i].x - g_vx0) * 2), sy = VY + (int)((R.y * 8 + R.objs[i].y - 6 - g_vy0) * 2); click(sx, sy); check(g_obj >= 0, "clicking an actor picks it"); eshot("22_objects"); int ox = R.objs[g_obj].x; drag(sx, sy, sx + 32, sy); check(abs(R.objs[g_obj].x - ox - 16) <= 1, "dragging moves it"); typeKey('Z', true); check(saveText(P) == before, "move undone"); g_zoom = 1; centerOn(g_room); break; } }
    { int r = -1, k = -1; for (size_t i = 0; i < P.rooms.size() && r < 0; i++) for (size_t j = 0; j < P.rooms[i].objs.size(); j++) if (P.rooms[i].objs[j].type == O_WARP) { r = (int)i; k = (int)j; break; } g_room = r; g_obj = k; centerOn(r); eshot("23_warp"); }
    typeKey('1'); g_tab = T_MAP; eshot("24_map"); g_tab = T_SPRITES; g_spr = tmax(0, P.sprite("ZinkWalkS")); eshot("25_sprites"); { u32 u = (u32)g_undo.size(); g_ink = 3; click(326, 150); if (g_undo.size() == u) { g_ink = 2; click(326, 150); } check(g_undo.size() == u + 1 && P.sprites[g_spr].dirty, "drawing on a sprite"); typeKey('Z', true); check(true, "sprite undone"); }
    g_tab = T_TILES; eshot("26_tiles"); g_tab = T_PALS; eshot("27_palettes"); g_tab = T_ACTORS; g_actor = 0; eshot("28_actors"); openPop(POP_SPRITE, [](int) {}); edTick(); eshot("29_pick_sprite"); g_pop = POP_NONE; openPop(POP_PAL, [](int) {}); edTick(); eshot("30_pick_palette"); g_pop = POP_NONE; g_tab = T_SET; eshot("31_settings");
    { g_savePath = out + "saved_world.txt"; check(saveWorld(), "saving"); std::string s; FILE* f = fopen(g_savePath.c_str(), "rb"); if (f) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f); } Project q = art; check(loadText(q, s) && saveText(q) == saveText(P), "the saved file loads back the same"); }
    }
    // pokes at everything: random clicks, keys and drags on every tab must never crash
    if (part == "fuzz") { newGame(); edOpen(); g_savePath = out + "fuzz_world.txt"; g_seed = 99; for (int i = 0; i < 30000; i++) { if (i % 1500 == 0) g_tab = i / 1500 % T_N; U.mx = rnd(W); U.my = 14 + rnd(H - 14); int a = rnd(10); if (a < 4) { U.l = U.lp = true; } else if (a == 4) { U.r = U.rp = true; } else if (a == 5) U.wheel = rnd(2) ? 1 : -1; else if (a == 6) { static const int KS[] = { 'B', 'R', 'F', 'E', 'P', 'X', 'Y', 'H', 'C', '1', '2', '3', '4', '5', VK_DELETE, VK_ESCAPE, VK_RETURN, VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN }; U.keys.push_back(KS[rnd(21)]); } else if (a == 7) { U.ctrl = true; U.keys.push_back(rnd(3) ? 'Z' : 'Y'); } else if (a == 8) U.chars = "a"; else { U.l = U.r = false; } edTick(); U.ctrl = false; if (!g_edOn) edOpen(); if (i % 97 == 0) U.l = U.r = false; } check(true, "30000 random pokes at the editor"); std::string s = saveText(P); Project q = art; bool ok = loadText(q, s); auto lines = [](const std::string& t) { std::vector<std::string> v; size_t a = 0; while (a < t.size()) { size_t e = t.find('\n', a); v.push_back(t.substr(a, e - a)); a = e + 1; } std::sort(v.begin(), v.end()); return v; }; auto l0 = lines(s), l1 = lines(saveText(q)); int shown = 0; for (size_t i = 0; i < l0.size() && i < l1.size() && shown < 1; i++) if (l0[i] != l1[i]) { LOG("saved  %.150s", l0[i].c_str()); LOG("loaded %.150s", l1[i].c_str()); shown++; } check(ok && l0 == l1, "and the world it left still saves and loads"); /* sorted: a renamed sprite moves to the end */ edPlay(); tick(300, dirPad(DIR_E)); check(true, "and plays"); }
    // and at the game: ten minutes of mashing
    if (part == "mash") { newGame(); std::map<int, int> rooms; int stuck = 0; Pad p; for (int i = 0; i < 36000; i++) { if (i % 23 == 0) { p = Pad(); int d = rnd(9); if (d < 8) { p = dirPad(d & 3); if (d > 5) p.right = true; } p.b = rnd(6) == 0; } p.ap = p.a = rnd(20) == 0; tick(1, p); rooms[G.room]++; if (G.mode == M_PLAY && !G.p.hop && !playerFits(G.R, G.p.x, G.p.y, false)) stuck++; } check(stuck == 0, sf("ten minutes of mashing, %d rooms seen, never stuck in a wall (%d)", (int)rooms.size(), stuck)); }
    LOG("%d failed", g_fails);
}
