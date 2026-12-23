// editor.h - the Workshop's level editor. This file is included inside struct Game, so everything here is a member of it.
// Tools on the left, the board's settings on the right, the board itself in between: left button paints, right button erases.

    struct Tool { char k; const char* name; const char* tip; };
    static const int TOOLS = 52;
    static const Tool& toolAt(int i) {
        static const Tool T[TOOLS] = {
            { '.', "Floor", "Plain tile." }, { ' ', "Nothing", "A hole. Mercury falls off here." }, { '#', "Wall", "Solid all the way up." }, { 'S', "Start", "Where the mercury is poured. One per board." },
            { '+', "Raise", "Lifts a tile one step." }, { '-', "Lower", "Drops a tile one step." }, { 'u', "Ramp, up to the north", "Climbs one step. Its own height is the low end." }, { 'U', "Ramp, up to the south", "Climbs one step. Its own height is the low end." },
            { 'l', "Ramp, up to the west", "Climbs one step. Its own height is the low end." }, { 'L', "Ramp, up to the east", "Climbs one step. Its own height is the low end." }, { '^', "Splitter", "A wedge that points away from the wall behind it." }, { 'j', "Spring", "Throws a blob that is mostly on it. Two by two works best." },
            { '0', "Silver basin", "Wants mercury with no dye." }, { '1', "Red basin", "Wants red." }, { '2', "Green basin", "Wants green." }, { '4', "Blue basin", "Wants blue." }, { '3', "Yellow basin", "Wants red and green." }, { '5', "Magenta basin", "Wants red and blue." }, { '6', "Cyan basin", "Wants green and blue." }, { '7', "White basin", "Wants all three dyes." },
            { 'r', "Red dye", "Colors liquid. Ice rolls over it clean." }, { 'g', "Green dye", "Colors liquid. Ice rolls over it clean." }, { 'b', "Blue dye", "Colors liquid. Ice rolls over it clean." }, { 'w', "Rinse", "Takes every color back off." },
            { 'f', "Freezer", "Turns a blob solid once it is mostly on it." }, { 'h', "Heater", "Melts ice." }, { 'x', "Grate", "Ice slides over. Liquid falls through." }, { 'm', "Comb", "Liquid runs through. Ice can't." },
            { 'R', "Red gate", "Only red gets through." }, { 'G', "Green gate", "Only green gets through." }, { 'B', "Blue gate", "Only blue gets through." }, { 'Y', "Yellow gate", "Only yellow gets through." }, { 'P', "Magenta gate", "Only magenta gets through." }, { 'T', "Cyan gate", "Only cyan gets through." }, { 'W', "White gate", "Only white gets through." }, { 'z', "Crumbling floor", "Falls a moment after it is touched." },
            { 'o', "Violet portal", "Make two patches. In one, out the other." }, { 'q', "Orange portal", "Make two patches. In one, out the other." }, { 'e', "Pull magnet", "Drags liquid in. Ice doesn't feel it." }, { 'i', "Push magnet", "Shoves liquid away. Ice doesn't feel it." },
            { 'n', "Belt north", "Pushes harder than you can tilt." }, { '>', "Belt east", "Pushes harder than you can tilt." }, { 'v', "Belt south", "Pushes harder than you can tilt." }, { '<', "Belt west", "Pushes harder than you can tilt." },
            { 'a', "Amber pad", "Opens amber doors while it is held down." }, { 'c', "Violet pad", "Opens violet doors while it is held down." }, { 'k', "Green pad", "Opens green doors for good." }, { 'A', "Amber door", "Opened by the amber pad." }, { 'C', "Violet door", "Opened by the violet pad." }, { 'K', "Green door", "Opened by the green pad." }, { 'D', "Blue shutter", "Open for two seconds, shut for two. Starts open." }, { 'F', "Red shutter", "Open while the blue ones are shut." } };
        return T[i];
    }
    int edIx = -1, tool = 0, hx = -1, hz = -1, field = 0, stroke = 0, lastX = 0, lastZ = 0, boxX = 0, boxZ = 0, heldId = -1, bumpRow = -1; bool testing = false, strokeBox = false, strokeHit = false, rWas = false, saveBad = false; float edZoom = 1, heldT = 0, bumpT = 0, savedT = -9, nagT = -9;
    std::vector<BoardData> undoL, redoL; std::vector<char> seen;
    Board& E() { return *boards[edIx]; }

    void openEditor(int i) { edIx = i; level = CUSTOM + i; testing = false; undoL.clear(); redoL.clear(); field = stroke = 0; hx = hz = -1; edZoom = 1; bumpRow = -1; savedT = nagT = -9; fx.clear(); reload(); loaded = level; snapCam = true; setScreen(SC_EDIT); }
    void reload() { sim.load(E().def); acc = 0; bool s = false; for (auto& r : E().map) s |= r.find('S') != std::string::npos; if (!s) { for (Particle& a : sim.p) a.state = 0; sim.comps.clear(); } }   // no start yet: nothing to pour
    void touched() { Board& b = E(); b.sync(); b.best = 0; b.medal = 0; reload(); }   // old times don't count on a changed board
    void snapshot() { undoL.push_back(E()); if (undoL.size() > 200) undoL.erase(undoL.begin()); redoL.clear(); }
    void stepBack(std::vector<BoardData>& from, std::vector<BoardData>& to) { if (from.empty()) { snd(S_FAIL, 0.15f); return; } to.push_back(E()); static_cast<BoardData&>(E()) = from.back(); from.pop_back(); bumpRow = -1; touched(); snd(S_BACK, 0.25f); }
    bool saveEdit() { if (edIx < 0 || edIx >= (int)boards.size()) return true; saveBad = !E().write(boardDir); savedT = t; save(); return !saveBad; }
    // What is wrong with the board. hard: it can't be played at all
    const char* problem(bool& hard) {
        const Board& b = E(); bool s = false; for (auto& r : b.map) s |= r.find('S') != std::string::npos; hard = true; if (!s) return "Place the start first."; if (sim.goals.empty()) return "It needs a basin."; if ((int)sim.goals.size() * b.need > 95) return "The basins want more mercury than there is.";
        hard = false; for (const Portal& p : sim.ports) if (p.twin < 0) return "A portal is missing its partner."; return 0;
    }
    void testRun() { bool hard; if (problem(hard) && hard) { nagT = t; snd(S_FAIL, 0.25f); return; } saveEdit(); testing = true; level = CUSTOM + edIx; loadBoard(level); setScreen(SC_PLAY); mstX = mstZ = 0; fade = 0.6f; snd(S_START, 0.3f); }

    bool put(int x, int z, char k) {   // one tile. True if that changed anything
        Board& b = E(); if (x < 0 || z < 0 || z >= (int)b.map.size() || x >= (int)b.map[z].size()) return false; size_t id = (size_t)z * MAXB + x; if (seen.size() > id) { if (seen[id]) return false; seen[id] = 1; } char &m = b.map[z][x], &h = b.hgt[z][x];
        if (k == '+' || k == '-') { char q = (char)clampi(h + (k == '+' ? 1 : -1), '0', '0' + MAXH); bool ch = q != h; h = q; if (m == ' ') { m = '.'; ch = true; } return ch; }
        if (m == k && !(k == ' ' && h != '0')) return false; if (k == 'S') for (auto& r : b.map) for (char& c : r) if (c == 'S') c = '.'; m = k; if (k == ' ') h = '0'; return true;
    }
    void paint(int x0, int z0, int x1, int z1, bool box) {
        char k = stroke == 2 ? ' ' : toolAt(tool).k; bool ch = false; if (box) { if (k == 'S') ch = put(x1, z1, k); else for (int z = tmin(z0, z1); z <= tmax(z0, z1); z++) for (int x = tmin(x0, x1); x <= tmax(x0, x1); x++) ch |= put(x, z, k); }
        else { int n = tmax(abs(x1 - x0), abs(z1 - z0)); for (int i = 0; i <= n; i++) ch |= put(n ? x0 + (int)lroundf((x1 - x0) * i / (float)n) : x1, n ? z0 + (int)lroundf((z1 - z0) * i / (float)n) : z1, k); } if (ch) { strokeHit = true; touched(); snd(S_MOVE, 0.18f); }
    }
    // Which tile is under the mouse: of all the tops the ray goes through, the nearest one
    bool pick(float mx, float my, int& ox, int& oz) const {
        float nx = mx / UW * 2 - 1, ny = my / UH * 2 - 1; vec3 d = camF + camR * ((nx - camSh) / camPx) + camU * (ny / camPy); float bt = 1e9f; for (int z = 0; z < sim.D; z++) for (int x = 0; x < sim.W; x++) { const Tile& c = sim.t[(size_t)z * sim.W + x]; float y = c.type == T_VOID ? 0 : c.h; if (fabsf(d.y) < 1e-5f) continue; float q = (y - camE.y) / d.y; if (q <= 0 || q >= bt) continue; vec3 p = camE + d * q; if (p.x >= x && p.x < x + 1 && p.z >= z && p.z < z + 1) { bt = q; ox = x; oz = z; } } return bt < 1e8f;
    }
    void project(vec3 p, float& mx, float& my) const { const float* m = fi.u.vp; float c[4]; for (int i = 0; i < 4; i++) c[i] = m[i] * p.x + m[4 + i] * p.y + m[8 + i] * p.z + m[12 + i]; mx = (c[0] / c[3] + 1) * 0.5f * UW; my = (c[1] / c[3] + 1) * 0.5f * UH; }

    // ---- the settings on the right
    void bump(int r, int d) {
        Board& b = E(); int w = (int)b.map[0].size(), h = (int)b.map.size(); if ((r == 1 && (w + d < 4 || w + d > MAXB)) || (r == 2 && (h + d < 4 || h + d > MAXB))) return; if (r != bumpRow || t - bumpT > 1.2f) snapshot(); bumpRow = r; bumpT = t; bool big = in.key[VK_SHIFT];
        if (r == 0) { b.style = (b.style + d + SECTS) % SECTS; snd(S_MOVE, 0.25f); return; }
        if (r == 1) { for (int q = 0; q < 2; q++) for (auto& s : q ? b.hgt : b.map) { if (d > 0) { char c = s[w - 2]; s.insert(s.begin() + (w - 1), c == 'S' ? '.' : c); } else s.erase(s.begin() + (w - 2)); } }
        if (r == 2) { for (int q = 0; q < 2; q++) { auto& m = q ? b.hgt : b.map; if (d > 0) { std::string s = m[h - 2]; for (char& c : s) if (c == 'S') c = '.'; m.insert(m.begin() + (h - 1), s); } else m.erase(m.begin() + (h - 2)); } }
        if (r == 3) b.count = clampi(b.count + d * (big ? 50 : 10), 60, 360); if (r == 4) b.need = clampi(b.need + d * (big ? 20 : 5), 5, 90); if (r == 5) b.par = clampi(b.par + d * (big ? 10 : 1), 1, 600); touched(); snd(S_MOVE, 0.25f);
    }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, u32 c) { float s = S; UiV q[3] = { { x0 * s, y0 * s, 0, 0, c, 0, 0, 0 }, { x1 * s, y1 * s, 0, 0, c, 0, 0, 0 }, { x2 * s, y2 * s, 0, 0, c, 0, 0, 0 } }; for (auto& v : q) fi.ui.push_back(v); }
    void arrow(float x, float y, float r, int dir, u32 c) { static const float X[4] = { 0, 1, 0, -1 }, Y[4] = { -1, 0, 1, 0 }; float a = X[dir] * r, b = Y[dir] * r; tri(x + a, y + b, x - a * 0.6f - b, y - b * 0.6f + a, x - a * 0.6f + b, y - b * 0.6f - a, c); }
    static u32 doorUi(int id, float a) { static const float C[5][3] = { { 1, .77f, .26f }, { .85f, .58f, 1 }, { .48f, 1, .73f }, { .53f, .82f, 1 }, { 1, .56f, .67f } }; return rgba(C[id][0], C[id][1], C[id][2], a); }
    void swatch(float x, float y, float s, char k, float a) {   // a small picture of the tile
        float cx = x + s / 2, cy = y + s / 2, e = s * 0.16f; u32 fl = rgba(.62f, .65f, .70f, a), dk = rgba(.10f, .11f, .14f, a), wh = rgba(1, 1, 1, a), ac = rgba(powf(th.c.x, 0.45f), powf(th.c.y, 0.45f), powf(th.c.z, 0.45f), a); auto pl = [&](u32 c) { round(x, y, s, s, s * 0.16f, c, c); };
        auto in1 = [&](u32 c) { round(x + e, y + e, s - 2 * e, s - 2 * e, s * 0.10f, c, c); }; if (k >= '0' && k <= '7') { pl(dk); u32 c = k == '0' ? rgba(.60f, .65f, .72f, a) : maskUi(k - '0', a); disc(cx, cy, s * 0.40f, c, 0.74f); disc(cx, cy, s * 0.16f, c); return; } const char* gt = strchr("RGBYPTW", k);
        if (k && gt) { static const int M[7] = { 1, 2, 4, 3, 5, 6, 7 }; pl(fl); u32 c = maskUi(M[gt - "RGBYPTW"], a); rect(cx - s * 0.10f, y + 2, s * 0.20f, s - 4, c); glow(cx, cy, s * 0.45f, s * 0.5f, withA(c, 0.8f)); return; }
        switch (k) {
        case '.': pl(fl); break; case ' ': pl(rgba(1, 1, 1, 0.20f * a)); round(x + 1.5f, y + 1.5f, s - 3, s - 3, s * 0.14f, rgba(.03f, .035f, .05f, a), rgba(.03f, .035f, .05f, a)); break; case '#': pl(ac); round(x + 2, y + 2, s - 4, s - 4, s * 0.12f, dk, rgba(.03f, .03f, .04f, a)); break;
        case 'S': pl(fl); disc(cx, cy, s * 0.33f, rgba(.35f, .39f, .46f, a)); disc(cx, cy, s * 0.29f, rgba(.93f, .96f, 1, a)); glow(cx - s * 0.1f, cy - s * 0.12f, s * 0.2f, s * 0.16f, wh); break;
        case '+': case '-': pl(rgba(.30f, .34f, .42f, a)); rect(cx - s * 0.25f, cy - s * 0.05f, s * 0.5f, s * 0.10f, wh); if (k == '+') rect(cx - s * 0.05f, cy - s * 0.25f, s * 0.10f, s * 0.5f, wh); break;
        case 'u': pl(fl); arrow(cx, cy, s * 0.26f, 0, dk); break; case 'U': pl(fl); arrow(cx, cy, s * 0.26f, 2, dk); break; case 'l': pl(fl); arrow(cx, cy, s * 0.26f, 3, dk); break; case 'L': pl(fl); arrow(cx, cy, s * 0.26f, 1, dk); break;
        case '^': pl(fl); tri(cx, y + s * 0.15f, x + s * 0.12f, y + s * 0.9f, x + s * 0.88f, y + s * 0.9f, dk); break; case 'j': pl(dk); for (int i = 0; i < 3; i++) { float q = s * (0.10f + 0.13f * i); u32 c = rgba(1, .86f, .35f, a); round(x + q, y + q, s - 2 * q, s - 2 * q, s * 0.08f, c, c); q += s * 0.055f; round(x + q, y + q, s - 2 * q, s - 2 * q, s * 0.06f, dk, dk); } break;
        case 'r': pl(maskUi(1, a)); break; case 'g': pl(maskUi(2, a)); break; case 'b': pl(maskUi(4, a)); break; case 'w': pl(rgba(.88f, .95f, 1, a)); disc(cx, cy, s * 0.33f, rgba(.45f, .62f, .75f, a), 0.8f); disc(cx, cy, s * 0.17f, rgba(.45f, .62f, .75f, a), 0.7f); break;
        case 'f': pl(rgba(.62f, .87f, .97f, a)); icon(cx, cy, s * 0.72f, IC_SNOW, rgba(.05f, .30f, .48f, a), 0.55f); break; case 'h': pl(rgba(.22f, .10f, .07f, a)); icon(cx, cy, s * 0.72f, IC_FLAME, rgba(1, .52f, .18f, a), 0.8f); break;
        case 'x': pl(rgba(.05f, .06f, .08f, a)); for (int i = 0; i < 4; i++) rect(x + 2, y + s * (0.16f + 0.2f * i), s - 4, s * 0.08f, fl); break; case 'm': pl(rgba(.36f, .38f, .42f, a)); for (int i = 0; i < 9; i++) disc(x + s * (0.22f + 0.28f * (i % 3)), y + s * (0.22f + 0.28f * (i / 3)), s * 0.075f, wh); break;
        case 'z': pl(rgba(.72f, .60f, .44f, a)); icon(cx, cy, s * 0.7f, IC_CRACK, rgba(.25f, .15f, .07f, a), 0.5f); break; case 'o': case 'q': pl(rgba(.05f, .05f, .09f, a)); icon(cx, cy, s * 0.8f, IC_WARP, k == 'o' ? rgba(.75f, .64f, 1, a) : rgba(1, .72f, .38f, a), 0.8f); break;
        case 'e': case 'i': { u32 c = k == 'e' ? rgba(.70f, .90f, 1, a) : rgba(1, .58f, .38f, a); pl(fl); disc(cx, cy, s * 0.42f, dk); disc(cx, cy, s * 0.42f, c, 0.86f); rect(cx - s * 0.16f, cy - s * 0.04f, s * 0.32f, s * 0.08f, c); if (k == 'i') rect(cx - s * 0.04f, cy - s * 0.16f, s * 0.08f, s * 0.32f, c); break; }
        case 'n': case '>': case 'v': case '<': { int d = k == 'n' ? 0 : k == '>' ? 1 : k == 'v' ? 2 : 3; static const float X[4] = { 0, 1, 0, -1 }, Y[4] = { -1, 0, 1, 0 }; pl(dk); for (int i = -1; i <= 1; i += 2) arrow(cx + X[d] * i * s * 0.17f, cy + Y[d] * i * s * 0.17f, s * 0.17f, d, ac); break; }
        case 'a': case 'c': case 'k': { u32 c = doorUi(k == 'a' ? 0 : k == 'c' ? 1 : 2, a); pl(fl); in1(c); round(x + e * 1.5f, y + e * 1.5f, s - 3 * e, s - 3 * e, s * 0.08f, dk, dk); break; }
        case 'A': case 'C': case 'K': case 'D': case 'F': { u32 c = doorUi(k == 'A' ? 0 : k == 'C' ? 1 : k == 'K' ? 2 : k == 'D' ? 3 : 4, a); pl(c); for (int i = 0; i < 3; i++) rect(x + s * (0.10f + 0.30f * i), y + 2, s * 0.13f, s - 4, dk); if (k == 'D' || k == 'F') { disc(cx, cy, s * 0.30f, dk); icon(cx, cy, s * 0.48f, IC_CLOCK, c, 0.8f); } break; }
        }
    }

    void editor(float dt) {
        enum { H_TOOL = 20000, H_NAME = 21000, H_HINT, H_STEP = 21100, H_TEST = 21200, H_UNDO, H_REDO, H_EXIT, H_PANEL };
        Board& b = E(); const float w = UW / S, a = smooth(0, 0.3f, scT), px = w - 250; const bool ctrl = in.key[VK_CONTROL], shf = in.key[VK_SHIFT], lock = pending != -1; int hv = hover(); if (lock) hv = -1;
        // typing a name or a hint
        if (field && !lock) { std::string& s = field == 1 ? b.name : b.hint; size_t most = field == 1 ? 24 : 64; bool ch = false; for (int i = 0; i < in.nt; i++) { int c = (u8)in.typed[i]; if (c == 8) { if (!s.empty()) s.pop_back(); ch = true; } else if (c == 13 || c == 27 || c == 9) { field = 0; break; } else if (Board::typable(c) && s.size() < most) { s += (char)c; ch = true; } } if (!field && b.name.empty()) b.name = "Unnamed"; if (ch) b.sync(); }
        else if (!lock) {
            if (ctrl && in.hit['Z']) stepBack(undoL, redoL); if (ctrl && in.hit['Y']) stepBack(redoL, undoL); if (ctrl && in.hit['S']) { saveEdit(); snd(S_OK, 0.25f); }
            if (in.hit[VK_F5] || in.hit[VK_TAB]) { testRun(); return; } if (in.hit[VK_ESCAPE] || in.pBack) { saveEdit(); go(-2); return; } }
        // buttons
        if (in.lhit && field) { field = 0; if (b.name.empty()) b.name = "Unnamed"; b.sync(); }
        if (in.lhit && hv >= 0) {
            heldId = hv; heldT = 0; if (hv >= H_TOOL && hv < H_TOOL + TOOLS) { tool = hv - H_TOOL; snd(S_MOVE, 0.25f); } else if (hv == H_NAME || hv == H_HINT) { field = hv - H_NAME + 1; in.nt = 0; snd(S_MOVE, 0.25f); }
            else if (hv >= H_STEP && hv < H_STEP + 12) bump((hv - H_STEP) / 2, hv & 1 ? 1 : -1); else if (hv == H_TEST) { testRun(); return; } else if (hv == H_UNDO) stepBack(undoL, redoL); else if (hv == H_REDO) stepBack(redoL, undoL); else if (hv == H_EXIT) { saveEdit(); snd(S_BACK, 0.3f); go(-2); return; } }
        if (!in.ldown) heldId = -1; if (heldId >= H_STEP && heldId < H_STEP + 12 && hv == heldId) { heldT += dt; if (heldT > 0.45f) { heldT -= 0.07f; bump((heldId - H_STEP) / 2, heldId & 1 ? 1 : -1); } }
        if (in.wheel && !lock) { if (hv >= H_STEP && hv < H_STEP + 12) bump((hv - H_STEP) / 2, in.wheel > 0 ? 1 : -1); else if (hv < 0) edZoom = clampf(edZoom * powf(0.9f, (float)in.wheel), 0.5f, 1.3f); }
        // painting on the board
        hx = hz = -1; if (hv < 0 && !lock) { int x, z; if (pick(in.mx, in.my, x, z)) { hx = x; hz = z; } }
        auto begin = [&](int kind) { snapshot(); stroke = kind; strokeHit = false; strokeBox = shf; lastX = boxX = hx; lastZ = boxZ = hz; seen.assign(MAXB * MAXB, 0); bumpRow = -1; if (!strokeBox) paint(hx, hz, hx, hz, false); };
        if (!stroke && hx >= 0) { if (in.lhit) { if (ctrl) { char k = b.map[hz][hx]; for (int i = 0; i < TOOLS; i++) if (toolAt(i).k == k) tool = i; snd(S_MOVE, 0.25f); } else begin(1); } else if (in.rdown && !rWas) begin(2); } rWas = in.rdown;
        if (stroke) { if (hx >= 0 && (hx != lastX || hz != lastZ)) { if (!strokeBox) paint(lastX, lastZ, hx, hz, false); lastX = hx; lastZ = hz; } if (!(stroke == 1 ? in.ldown : in.rdown)) { if (strokeBox) paint(boxX, boxZ, lastX, lastZ, true); if (!strokeHit) undoL.pop_back(); stroke = 0; strokeBox = false; seen.clear(); } }

        // ---- the tools
        hots.clear(); auto hot = [&](float x, float y, float W, float H, int id) { Hot h = { x, y, W, H, id }; hots.push_back(h); }; glass(14, 14, 180, 553, 14, a); hot(14, 14, 180, 553, H_PANEL);
        for (int i = 0; i < TOOLS; i++) { float x = 23 + (i % 4) * 41.0f, y = 23 + (i / 4) * 41.0f; bool on = i == tool, over = hv == H_TOOL + i; if (on || over) { u32 c = rgba(1, 1, 1, a * (on ? 0.95f : 0.35f)); round(x - 1, y - 1, 38, 38, 8, c, c); } swatch(x + 2, y + 2, 32, toolAt(i).k, a); hot(x - 2, y - 2, 41, 41, H_TOOL + i); }
        int show = hv >= H_TOOL && hv < H_TOOL + TOOLS ? hv - H_TOOL : tool; { const Tool& q = toolAt(show); glass(14, 577, 180, 40, 12, a); swatch(22, 583, 28, q.k, a); float z = 12.5f; while (font->width(q.name, z) > 128 && z > 7) z -= 0.5f; text(58, 597 - z / 2, z, q.name, rgba(1, 1, 1, a), 0, 0.55f); }
        { const char* tip = toolAt(show).tip; float tw = font->width(tip, 13), cx = (194 + px) / 2; glass(cx - tw / 2 - 18, 646, tw + 36, 32, 11, a * 0.9f); text(cx, 655, 13, tip, rgba(1, 1, 1, a), 1, 0.55f); text(cx, 690, 11, "Left paints   Right erases   Shift drags a box   Ctrl picks a tile up   Wheel zooms", rgba(1, 1, 1, 0.55f * a), 1, 0.56f); }

        // ---- the board's settings
        glass(px, 14, 236, 532, 14, a); hot(px, 14, 236, 532, H_PANEL); float y = 28; const float x0 = px + 16, bw = 204; const u32 lab = rgba(.78f, .86f, 1, a * 0.85f), wh = rgba(1, 1, 1, a); char s[80];
        for (int i = 0; i < 2; i++) { const std::string& v = i ? b.hint : b.name; bool on = field == i + 1; float z = i ? 11.5f : 14; text(x0, y, 11, i ? "Hint" : "Name", lab, 0, 0.56f); round(x0, y + 17, bw, 28, 7, rgba(1, 1, 1, a * (on ? 0.55f : 0.20f)), rgba(1, 1, 1, a * (on ? 0.40f : 0.12f))); round(x0 + 1, y + 18, bw - 2, 26, 6, rgba(.02f, .025f, .04f, a * 0.92f), rgba(.02f, .025f, .04f, a * 0.92f));
            std::string o = v; bool cut = false; while (font->width(o.c_str(), z) > bw - 22 && !o.empty()) { if (on) o.erase(0, 1); else { o.pop_back(); cut = true; } } if (cut && o.size() > 2) { o.resize(o.size() - 2); o += "..."; } if (on && fmodf(t, 1) < 0.55f) { float cw = font->width(o.c_str(), z); rect(x0 + 11 + cw, y + 23, 1.5f, 16, wh); } text(x0 + 9, y + 31 - z / 2, z, o.c_str(), wh, 0, 0.55f); hot(x0, y + 15, bw, 32, H_NAME + i); y += 58; }
        y += 4; static const char* RN[6] = { "Style", "Width", "Length", "Mercury", "Each basin takes", "Gold time" };
        for (int i = 0; i < 6; i++) { if (i == 0) snprintf(s, sizeof s, "%s", WORLD_NAME[b.style]); else if (i == 4) snprintf(s, sizeof s, "%d%%", b.need); else if (i == 5) snprintf(s, sizeof s, "%d s", b.par); else snprintf(s, sizeof s, "%d", i == 1 ? (int)b.map[0].size() : i == 2 ? (int)b.map.size() : b.count);
            text(x0, y, 11, RN[i], lab, 0, 0.56f); for (int k = 0; k < 2; k++) { float bx = k ? x0 + bw - 26 : x0; int id = H_STEP + i * 2 + k; bool ov = hv == id; round(bx, y + 16, 26, 24, 7, rgba(1, 1, 1, a * (ov ? 0.42f : 0.18f)), rgba(1, 1, 1, a * (ov ? 0.28f : 0.09f))); arrow(bx + 13, y + 28, 5, k ? 1 : 3, wh); hot(bx - 2, y + 14, 30, 28, id); } text(x0 + bw / 2, y + 21, 14, s, wh, 1, 0.54f); y += 47; }
        y += 2; auto button = [&](float x, float W, const char* n, int id, bool dim, bool main) { bool ov = hv == id && !dim; vec3 c = th.c; round(x, y, W, 30, 9, main ? withA(rgba(c.x, c.y, c.z, ov ? 0.65f : 0.42f), a) : rgba(1, 1, 1, a * (ov ? 0.34f : 0.15f)), main ? withA(rgba(c.x, c.y, c.z, ov ? 0.35f : 0.18f), a) : rgba(1, 1, 1, a * (ov ? 0.20f : 0.07f))); text(x + W / 2, y + 8.5f, 13.5f, n, rgba(1, 1, 1, a * (dim ? 0.35f : 1)), 1, 0.54f); hot(x, y, W, 30, id); };
        button(x0, bw, "Test it", H_TEST, false, true); y += 36; button(x0, bw / 2 - 3, "Undo", H_UNDO, undoL.empty(), false); button(x0 + bw / 2 + 3, bw / 2 - 3, "Redo", H_REDO, redoL.empty(), false); y += 36; button(x0, bw, "Save and exit", H_EXIT, false, false);
        // what is still missing, or that it was saved
        bool hard = false; const char* pr = problem(hard); if (saveBad && t - savedT < 6) { pr = "Could not write the file."; hard = true; } const char* msg = pr ? pr : t - savedT < 2.5f ? "Saved." : "Ready to play."; float nag = clampf(1 - (t - nagT) * 2, 0, 1), z = 11.5f, tw = font->width(msg, z); while (tw > 214 && z > 8) { z -= 0.5f; tw = font->width(msg, z); } glass(px, 556, 236, 32, 11, a); text(px + 118 + sinf(nag * 25) * 6 * nag, 572 - z / 2, z, msg, pr ? (hard ? rgba(1, .74f, .55f, a) : rgba(1, .90f, .62f, a)) : rgba(.70f, 1, .82f, a), 1, 0.56f);
    }
